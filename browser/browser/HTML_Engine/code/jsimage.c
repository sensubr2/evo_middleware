/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript Image object
*  File Name           :  jsimage.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript Image object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.20  $$Author:   nishanthcv  $$Date:   Feb 01 2007 22:18:22  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "device.h"
#include "apiofs.h"
#include "api_ieng.h"
#include "apigui.h"
#include "api_dvci.h"
#include "brow_lib.h"

#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"


#include "jsapi.h"

#include "frame.h"
#include "browser.h"
#include "image.h"
#include "page.h"
#include "contobj.h"

#include "javascr.h"
#include "bpalette.h"

/*jscript include:*/
#include "jsapi.h"
#include "jsobj.h"

#include "frame.h"
#include "browser.h"
#include "htmltag.h"

#include "htmltext.h"

#include "css.h"
#include "actobj.h"
#include "form.h"
#include "table.h"


#define MSG_FAILED_TO_CREATE_DYNAMIC_IMG_CANVAS     "Failed to create canvas for dynamic image"
/* Private data structure for image objects */
typedef struct jsimage_private
{
    FRAME *frame;          /* Pointer to frame for normal images */
    DavinciCanvas *canvas; /* Pointer to drawing canvas for all images */
    DavinciFont *font;     /* Pointer to current font */
} JSIMAGE_PRIVATE;

static JSObject *jsImageProto=NULL;

static JSBool Image(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSBool image_setSrc(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static void ImageFinalizer(JSContext *cx, JSObject *obj);

static JSBool JSImage_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSImage_Blit(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSImage_FillRect(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSImage_DrawRect(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSImage_ClearRect(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSImage_DrawLine(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSImage_SetColor(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSImage_SetFont(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSImage_DrawText(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSImage_setFontRenderMode(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSImage_setFontBGColor(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSIMAGE_PRIVATE *JSImage_GetPrivateDataWithCanvas(JSObject *obj);
static BOOLEAN JSImage_RunDavinci(void);

enum jsimage_static_prop_ids
{
    JSIMAGE_SPROP_IMAGE_TYPE_DYNAMIC        = -1,
    JSIMAGE_SPROP_BLITMODE_HAS_BACKGROUND   = -2,
    JSIMAGE_SPROP_BLITMODE_MASK             = -3
};

/* Static properties */
static JSPropertySpec f_jsImageStaticProperties[] = {
    {"IMAGE_TYPE_DYNAMIC",      JSIMAGE_SPROP_IMAGE_TYPE_DYNAMIC,      JSPROP_PERMANENT | JSPROP_READONLY, JSImage_GetStaticProperty, NULL},
    {"BLITMODE_HAS_BACKGROUND", JSIMAGE_SPROP_BLITMODE_HAS_BACKGROUND, JSPROP_PERMANENT | JSPROP_READONLY, JSImage_GetStaticProperty, NULL},
    {"BLITMODE_MASK",           JSIMAGE_SPROP_BLITMODE_MASK,           JSPROP_PERMANENT | JSPROP_READONLY, JSImage_GetStaticProperty, NULL},
    {0}
};

/* Instance methods */
static JSFunctionSpec f_jsImageInstanceMethods[] = {
    {"blit",      JSImage_Blit,      5, 0, 0}, /* Image object, x, y, blit mode, blit param */
    {"setColor",  JSImage_SetColor,  4, 0, 0}, /* red, green, blue, alpha */
    {"fillRect",  JSImage_FillRect,  4, 0, 0}, /* x, y, width, height */
    {"drawRect",  JSImage_DrawRect,  4, 0, 0}, /* x, y, width, height */
    {"clearRect", JSImage_ClearRect, 4, 0, 0}, /* x, y, width, height */
    {"drawLine",  JSImage_DrawLine,  4, 0, 0}, /* x1, y1, x2, y2 */
    {"setFont",   JSImage_SetFont,   2, 0, 0}, /* font name, point size */
    {"drawText",  JSImage_DrawText,  3, 0, 0}, /* string, x, y */

    {"setFontRenderMode",  JSImage_setFontRenderMode,  1, 0, 0}, /* Specific for Sino type font */
    {"setFontBGColor",     JSImage_setFontBGColor,     4, 0, 0}, /* red, green, blue, alpha (Specific for) */
    {0}
};

static JSClass jsImageClass = {
    "Image",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   ImageFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/* Flags whether daVinci is running */
static BOOLEAN f_bDavinciRunning = FALSE;


/*****************************************************************************
*
* Function Name :   image_setSrc
* Description   :   Called when the javascript interpreter sets the src property
*					of the image object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool image_setSrc(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSIMAGE_PRIVATE *pdata = JS_GetPrivate(cx, obj);

    /* We do not support changing the source URL of a dynamic image */
    if ((pdata != NULL) && (pdata->frame != NULL) && JSVAL_IS_STRING(*vp))
    {
        JSString *str = JS_ValueToString(cx, *vp);

        if (str != NULL)
        {
            UBYTE newURL[MAX_HREF + 1];
            ResolveURL(pdata->frame, (UBYTE *)JS_GetStringBytes(str), newURL);

            if (newURL[0] != '\0')
            {
                /* Change the source of this image to the new source */
                Image_ChangeNamedImageObjectSrc(pdata->frame, obj, newURL);
            }
        }
    }
    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name :   Image
* Description   :   Creates a new Image object
*
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool Image(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if (JS_InstanceOf(cx, obj, &jsImageClass, argv) &&
        ((argc == 0) ||
         ((argc == 2) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1])) ||
         ((argc == 3) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_INT(argv[2]))))
    {
        LONG width = 0;
        LONG height = 0;
        JSIMAGE_PRIVATE *pdata = NULL;
        if (argc >= 2)
        {
            width  = (LONG)JSVAL_TO_INT(argv[0]);
            height = (LONG)JSVAL_TO_INT(argv[1]);
        }
        if((width >= 0) && (height >= 0))
        {
        	/* Allocate memory for the private data */
            pdata = BROWSER_malloc(sizeof(JSIMAGE_PRIVATE));
            if (pdata != NULL)
            {
                /* Initialise the private data */
                memset(pdata, 0, sizeof(JSIMAGE_PRIVATE));
                    /* If we are creating a dynamic image */
                    if ((argc == 3) && (JSVAL_TO_INT(argv[2]) == JSIMAGE_SPROP_IMAGE_TYPE_DYNAMIC))
                    {
                        if (JSImage_RunDavinci())
                        {
                            /* Create the memory canvas */
                            STATUS status = APIDavinci_CreateCanvas((UBYTE *)"DYNAMIC_MEMORY", 0, 0, width, height, &pdata->canvas);

                            if (status == ERR_DAVINCI_NOMEM)
                            {
                                /* Call the error handler but report the error as non fatal */
                                Browser_ReportErrorEx(GetCurrentFrame(),
                                                      ERROR_NO_MEMORY_LEFT,
                                                      (UBYTE *)MSG_FAILED_TO_CREATE_DYNAMIC_IMG_CANVAS,
                                                      FALSE);
                            }
        #ifdef REPORT_WARNINGS
                            if (status != OK)
                            {
                                Browser_ReportWarning("%s (width = %d, height = %d)\n",
                                                      MSG_FAILED_TO_CREATE_DYNAMIC_IMG_CANVAS,
                                                      width,
                                                      height);
                            }
        #endif /* REPORT_WARNINGS */
                        }
                    }
                    else
                    {
                        pdata->frame = GetCurrentFrame();

                        /* CQ67136 WG : If we do not have a current frame (i.e. no frame is
                           currently being decoded) then get a pointer to the frame where
                           the JS code is running in. */
                        if (pdata->frame == NULL)
                        {
                            pdata->frame = GetCurrentJSFrame();
                        }
                        /* add a new property to the image object named 'src' */
                        JS_DefineProperty( cx, obj, "src", JSVAL_VOID, NULL, image_setSrc, JSPROP_PERMANENT);

                        /* add the named image object to the browser list of objects */
                        Image_CreateNewNamedImage((USHORT)width, (USHORT)height, pdata->frame, obj, NULL);
                    }

                /* Save a pointer to the private data for the object */
                JS_SetPrivate(cx, obj, pdata);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"Image: pdata");
            }
        }
        else
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("%s :: Invalid (width = %d, height = %d)\n",
                                  (UBYTE *)MSG_FAILED_TO_CREATE_DYNAMIC_IMG_CANVAS,
                                  width,
                                  height);
#endif /* REPORT_WARNINGS */
            rc = JS_FALSE;
        }
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name :   CreateJSImageObject
* Description   :   Create a JS image object
*
* Parameters    :
* Changes       :
* Returns       :   JS image object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSImageObject(JSContext *cx, FRAME *frame, UBYTE *szName, UBYTE *szSrc)
{
    JSObject *jsImageObj=NULL;

    if (!frame->jsobjDocument)
    {
        /* Create the document object first */
        CreateJSDocumentObject(cx, frame);
    }
    if (!frame->jsobjDocument)
    {
        return NULL;
    }

    /* Create a new Image object... */
    jsImageObj = JS_NewObject(cx, &jsImageClass, jsImageProto, frame->jsobjDocument);
    if (jsImageObj)
    {
        JSIMAGE_PRIVATE *pdata = BROWSER_malloc(sizeof(JSIMAGE_PRIVATE));

        if (pdata != NULL)
        {
            memset(pdata, 0, sizeof(JSIMAGE_PRIVATE));
            pdata->frame = frame;

            /* Save a pointer to the related frame in the private data of the object */
            JS_SetPrivate(cx, jsImageObj, pdata);

            if (szName && *szName && szSrc && *szSrc)
            {
                jsuint length;

                /* add a new property to the image object named 'src' */
                JS_DefineProperty( cx, jsImageObj, "src", STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)szSrc)), NULL, image_setSrc, JSPROP_PERMANENT);

                /* add a new property to the document object named 'szName' */
                JS_DefineProperty( cx, frame->jsobjDocument, (char *)szName, OBJECT_TO_JSVAL(jsImageObj), NULL, NULL, JSPROP_PERMANENT);

                if (!frame->jsobjImagesArray)
                {
                    /* Create the document.images array */
                    frame->jsobjImagesArray = JS_NewArrayObject( cx, 0, NULL);
                    if (frame->jsobjImagesArray)
                    {
                        /* From the Mozilla spidermonkey reference:
                            It is often better to call JS_NewArrayObject(cx, 0, NULL),
                            store the returned object in a GC root, and then populate
                            its elements with JS_SetElement or JS_DefineElement.
                            This avoids unrooted jsvals in vector from being subject
                            to garbage collection until the new object has been populated.
                        */
                        JS_AddRoot(cx, &frame->jsobjImagesArray);
                        JS_DefineProperty( cx, frame->jsobjDocument, "images",
                                            OBJECT_TO_JSVAL(frame->jsobjImagesArray),
                                            NULL, NULL, JSPROP_PERMANENT);
                    }
                }

                /* add the image object to the document.images array */
                if (frame->jsobjImagesArray)
                {
                    if (JS_GetArrayLength( cx, frame->jsobjImagesArray, &length))
                    {
                        JS_DefineElement( cx, frame->jsobjImagesArray, (jsint)length,
                                            OBJECT_TO_JSVAL(jsImageObj), NULL, NULL, 0);
                    }

                    /* CQ-3097: Define the image as a named property of the document
                                images array.  This will allow the image to be referenced
                                by name rather than just the image array index

                       NOTE: Ensure the name is not numeric otherwise this will overlap
                             objects defined as elements in the document.images[] array */
                    if (!IsStringNumeric(szName))
                    {
                        JS_DefineProperty( cx, frame->jsobjImagesArray, (char *)szName,
                            OBJECT_TO_JSVAL(jsImageObj), NULL, NULL, JSPROP_PERMANENT);
                    }
#ifdef REPORT_WARNINGS
                    else
                    {
                        Browser_ReportWarning("Numeric name not supported for Javascript image (name: %s)\n", szName);
                    }
#endif
                }
            }
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSImageObject: pdata");
        }
    }

    return(jsImageObj);
}

/*****************************************************************************
*
* Function Name :   InitJSImageClass
* Description   :   Initialise the JS location class
*
* Parameters    :
* Changes       :
* Returns       :   JS image prototype object or NULL on error
*
*****************************************************************************/
JSObject *InitJSImageClass(JSContext *cx, JSObject *obj)
{
    jsImageProto = JS_InitClass(cx,
                                obj,
                                NULL,
                                &jsImageClass,
                                Image,                     /* Constructor */
                                0,
		                        NULL,
                                f_jsImageInstanceMethods,  /* Instance methods */
                                f_jsImageStaticProperties, /* Static properties */
                                NULL);

    return jsImageProto;
}

/*****************************************************************************
*
* Function Name : JSImage_ShutdownDavinci
* Description   : Shuts down use of the daVinci graphics library if it has
*                 been used for the purposes of dynamic images.
*
* Arguments     :
* Modifies      : f_bDavinciRunning
* Returns       :
*
*****************************************************************************/
void JSImage_ShutdownDavinci(void)
{
#ifdef FEATURE_OVERLAY_APP
    if (Browser_IsOverlayApplication() == TRUE)
    {
        return;
    }
#endif /* FEATURE_OVERLAY_APP */

    if (f_bDavinciRunning)
    {
        APIDavinci_CloseDownEngine();
        f_bDavinciRunning = FALSE;
    }
}

/*****************************************************************************
*
* Function Name : JSImage_IsDavinciInUse
* Description   : Determines whether Davinci is currently in use by the JS
*                 Image class
*
* Arguments     :
* Modifies      :
* Returns       : TRUE if Davinci is in use or FALSE otherwise
*
*****************************************************************************/
BOOLEAN JSImage_IsDavinciInUse(void)
{
    return f_bDavinciRunning;
}

/*****************************************************************************
*
* Function Name : ImageFinalizer
* Description   : Finalizer (destructor) for JS image objects.  Called
*                 when the JS engine destroys an image object.
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void ImageFinalizer(JSContext *cx, JSObject *obj)
{
    JSIMAGE_PRIVATE *pdata = JS_GetPrivate(cx, obj);

    if (pdata != NULL)
    {
        if (pdata->frame != NULL)
        {
	        /* Remove it from the browser list of named images (if the image was created by javascript) */
	        Image_ClearNamedImage(pdata->frame, obj);
        }
        if (pdata->font != NULL)
        {
            APIDavinci_DestroyFont(&pdata->font);
        }
        /* Free any memory canvas */
        if (pdata->canvas != NULL)
        {

                APIDavinci_DestroyCanvas(&pdata->canvas);

        }
        BROWSER_free(pdata);
    }
}

/*****************************************************************************
*
* Function Name : JSImage_GetStaticProperty
* Description   : Gets the value of a static property
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE always
*
*****************************************************************************/
static JSBool JSImage_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    if (JSVAL_IS_INT(id))
    {
        int slot = JSVAL_TO_INT(id);

        switch (slot)
        {
            case JSIMAGE_SPROP_BLITMODE_HAS_BACKGROUND:
                *vp = INT_TO_JSVAL(BLITMODE_HAS_BACKGROUND);
                break;

            case JSIMAGE_SPROP_BLITMODE_MASK:
                *vp = INT_TO_JSVAL(BLITMODE_MASK);
                break;

            default:
                /* Simply return the negative static property enum value */
                *vp = id;
                break;
        }
    }
    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name : JSImage_Blit
* Description   : Blits a given source image
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSImage_Blit(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_FALSE;
	*rval = JSVAL_FALSE;

    if (((argc == 1) && JSVAL_IS_OBJECT(argv[0])) ||
        ((argc == 3) && JSVAL_IS_OBJECT(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_INT(argv[2])) ||
        ((argc == 5) && JSVAL_IS_OBJECT(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_INT(argv[2]) && JSVAL_IS_INT(argv[3]) && (JSVAL_IS_INT(argv[4]) || JSVAL_IS_DOUBLE(argv[4]))))
    {
        JSObject *srcObj = JSVAL_TO_OBJECT(argv[0]);

        /* If we have been passed an image object */
        if (JS_InstanceOf(cx, srcObj, &jsImageClass, NULL))
        {
            JSIMAGE_PRIVATE *srcPdata = JSImage_GetPrivateDataWithCanvas(srcObj);
            JSIMAGE_PRIVATE *dstPdata = JSImage_GetPrivateDataWithCanvas(obj);

            if ((srcPdata != NULL) && (dstPdata != NULL))
            {
                STATUS status;
                int x = 0;
                int y = 0;
                int blitMode  = 0;
                int blitParam = 0;
                LONG width;
                LONG height;

                /* Use any optional x and y arguments */
                if (argc >= 3)
                {
                    x = JSVAL_TO_INT(argv[1]);
                    y = JSVAL_TO_INT(argv[2]);
                }

                /* Use any optional blit mode and blit param arguments */
                if (argc == 5)
                {
                    blitMode  = JSVAL_TO_INT(argv[3]);
                    blitParam = JSVAL_IS_DOUBLE(argv[4]) ? (int)*JSVAL_TO_DOUBLE(argv[4]) : JSVAL_TO_INT(argv[4]);
                }

                /* Get the dimensions of the source image */
                status = APIDavinci_GetRealCanvasDimensions(srcPdata->canvas, &width, &height);

                if (status == OK)
                {
                    /* Perform the blit */
                    status = APIDavinci_Blit(dstPdata->canvas,
                                             x,
                                             y,
                                             ((x + width ) - 1),
                                             ((y + height) - 1),
                                             srcPdata->canvas,
                                             0,
                                             0,
                                             (width - 1),
                                             (height - 1),
                                             blitParam,
                                             blitMode);
                }
                *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
            }
            rc = JS_TRUE;
        }
    }
    return rc;
}








/*****************************************************************************
*
* Function Name : JSImage_FillRect
* Description   : Draws a filled rectangle
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSImage_FillRect(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc == 4) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]) &&
        JSVAL_IS_INT(argv[2]) && JSVAL_IS_INT(argv[3]))
    {
        JSIMAGE_PRIVATE *pdata = JSImage_GetPrivateDataWithCanvas(obj);

        if (pdata != NULL)
        {
            int x      = JSVAL_TO_INT(argv[0]);
            int y      = JSVAL_TO_INT(argv[1]);
            int width  = JSVAL_TO_INT(argv[2]);
            int height = JSVAL_TO_INT(argv[3]);

            STATUS status = APIDavinci_FillRect(pdata->canvas, x, y, width, height);

            *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
        }
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSImage_DrawRect
* Description   : Draws a rectangle
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSImage_DrawRect(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc == 4) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]) &&
        JSVAL_IS_INT(argv[2]) && JSVAL_IS_INT(argv[3]))
    {
        JSIMAGE_PRIVATE *pdata = JSImage_GetPrivateDataWithCanvas(obj);

        if (pdata != NULL)
        {
            int x      = JSVAL_TO_INT(argv[0]);
            int y      = JSVAL_TO_INT(argv[1]);
            int width  = JSVAL_TO_INT(argv[2]);
            int height = JSVAL_TO_INT(argv[3]);

            STATUS status = APIDavinci_DrawRect(pdata->canvas, x, y, width, height);

            *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
        }
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSImage_ClearRect
* Description   : Clears a rectangle
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments arra y
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSImage_ClearRect(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc == 4) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]) &&
        JSVAL_IS_INT(argv[2]) && JSVAL_IS_INT(argv[3]))
    {
        JSIMAGE_PRIVATE *pdata = JSImage_GetPrivateDataWithCanvas(obj);

        if (pdata != NULL)
        {
            int x      = JSVAL_TO_INT(argv[0]);
            int y      = JSVAL_TO_INT(argv[1]);
            int width  = JSVAL_TO_INT(argv[2]);
            int height = JSVAL_TO_INT(argv[3]);

            STATUS status = APIDavinci_ClearRect(pdata->canvas, x, y, width, height);

            *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
        }
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSImage_DrawLine
* Description   : Draws a line
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSImage_DrawLine(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc == 4) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]) &&
        JSVAL_IS_INT(argv[2]) && JSVAL_IS_INT(argv[3]))
    {
        JSIMAGE_PRIVATE *pdata = JSImage_GetPrivateDataWithCanvas(obj);

        if (pdata != NULL)
        {
            int x1 = JSVAL_TO_INT(argv[0]);
            int y1 = JSVAL_TO_INT(argv[1]);
            int x2 = JSVAL_TO_INT(argv[2]);
            int y2 = JSVAL_TO_INT(argv[3]);

            STATUS status = APIDavinci_DrawLine(pdata->canvas, x1, y1, x2, y2);

            *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
        }
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSImage_SetColor
* Description   : Sets the current graphic colour
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSImage_SetColor(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if (((argc == 3) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_INT(argv[2])) ||
        ((argc == 4) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_INT(argv[2]) && JSVAL_IS_INT(argv[3])))
    {
        JSIMAGE_PRIVATE *pdata = JSImage_GetPrivateDataWithCanvas(obj);

        if (pdata != NULL)
        {
            STATUS status;
            ULONG rgba;

            int r = JSVAL_TO_INT(argv[0]);
            int g = JSVAL_TO_INT(argv[1]);
            int b = JSVAL_TO_INT(argv[2]);

            if (argc == 4)
            {
                int a = JSVAL_TO_INT(argv[3]);
                rgba = (ULONG)a << 24;
            }
            /* Set fully opaque colour if no alpha specified */
            else
            {
                rgba = (ULONG)0xFF << 24;
            }
            rgba |= (ULONG)r << 16;
            rgba |= (ULONG)g << 8;
            rgba |= (ULONG)b;

            status  = APIDavinci_SetGraphicColorRGBA(pdata->canvas, rgba);
            status |= APIDavinci_SetBrushColorRGBA(pdata->canvas, rgba);
            status |= APIDavinci_SetTextColorRGBA(pdata->canvas, rgba);

            *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
        }
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSImage_SetFont
* Description   : Sets the current font
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSImage_SetFont(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc == 2) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1]))
    {
        STATUS status = ERROR;
        JSIMAGE_PRIVATE *pdata = JSImage_GetPrivateDataWithCanvas(obj);

        if (pdata != NULL)
        {
            UBYTE *name = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
            int size = JSVAL_TO_INT(argv[1]);

            /* Destroy any previously set font */
            if (pdata->font != NULL)
            {
                APIDavinci_DestroyFont(&pdata->font);
            }

            /* Create the new font */
            status = APIDavinci_CreateFont(name, (LONG)size, &pdata->font);

            if (status == OK)
            {
                status = APIDavinci_SetFont(pdata->canvas, pdata->font);
            }
        }
        *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSImage_DrawText
* Description   : Draws a given text string
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSImage_DrawText(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc == 3) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_INT(argv[2]))
    {
        STATUS status = ERROR;

        JSIMAGE_PRIVATE *pdata = JSImage_GetPrivateDataWithCanvas(obj);

        if (pdata != NULL)
        {

            BROWSER_MODIFY_TEXT_BUFFER_FN PostModifyTextBufferFn = NULL;
	        BROWSER_MODIFY_TEXT_BUFFER_FN PreModifyTextBufferFn = NULL;
            UBYTE *pAllocPreProcessedText=NULL;

            UBYTE *ptext = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
            int x = JSVAL_TO_INT(argv[1]);
            int y = JSVAL_TO_INT(argv[2]);

        	APPMGRGetTextModifiers(GetCurrentCharset(), &PreModifyTextBufferFn, &PostModifyTextBufferFn);

            if (PreModifyTextBufferFn)
	        {
		        USHORT process_len=0;

		        if (APIStrLen(ptext, &process_len)==OK)
		        {
			        process_len = (USHORT)((process_len * 2) + 2); /* just in case it turns into Unicode... */
			        pAllocPreProcessedText = BROWSER_malloc(process_len);
			        if (pAllocPreProcessedText)
			        {
				        PreModifyTextBufferFn(ptext, pAllocPreProcessedText, process_len, GetCurrentRTLText());
				        ptext = pAllocPreProcessedText;
			        }
		        }
            }


            status = APIDavinci_DrawText(pdata->canvas, ptext, (LONG)x, (LONG)y);


          	if (pAllocPreProcessedText)
        	{
		        BROWSER_free(pAllocPreProcessedText);
	        }
        }

        *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSImage_setFontRenderMode
* Description   : Set the render mode for font.(Specific for Sino type fonts)
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSImage_setFontRenderMode(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
     JSBool rc = JS_TRUE;

     UBYTE font_rendermode = SINO_RENDER_OPTION_NORMAL;

    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        STATUS status = ERROR;
        JSIMAGE_PRIVATE *pdata = JSImage_GetPrivateDataWithCanvas(obj);

        if (pdata != NULL)
        {
            UBYTE *text = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));

            status = OK;

            if(!strcmp((char *)text, "NORMAL"))
            {
                font_rendermode = SINO_RENDER_OPTION_NORMAL;
            }
            else if(!strcmp((char *)text, "VIDEO"))
            {
                font_rendermode = SINO_RENDER_OPTION_STROKE;
            }
            else if(!strcmp((char *)text, "IFRAME"))
            {
                font_rendermode = SINO_RENDER_OPTION_MULTIPLE_TRANSP;
            }
            else if(!strcmp((char *)text, "PLAIN"))
            {
                font_rendermode = SINO_RENDER_MODE_OPAQUE;
            }
			else if(!strcmp((char *)text, "TRANSLUCENT"))
			{
				font_rendermode = SINO_RENDER_OPTION_MULTIPLE_TRANSP | SINO_RENDER_MODE_OPAQUE;
			}
            else
            {
                status = ERROR;

#ifdef REPORT_WARNINGS
                if (status != OK)
                {
                    Browser_ReportWarning("Invalid Rendering mode");
                }
#endif /* REPORT_WARNINGS */

            }

            if(status == OK)
            {
                pdata->canvas->textMode = font_rendermode;
            }

       }

        *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}
/*****************************************************************************
*
* Function Name : JSImage_setFontBGColor
* Description   : Set the background color for font.(Specific for Sino type fonts)
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Image object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSImage_setFontBGColor(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if (((argc == 3) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_INT(argv[2])) ||
        ((argc == 4) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_INT(argv[2]) && JSVAL_IS_INT(argv[3])))
    {
        JSIMAGE_PRIVATE *pdata = JSImage_GetPrivateDataWithCanvas(obj);

        if (pdata != NULL)
        {
            STATUS status;
            ULONG rgba;

            int r = JSVAL_TO_INT(argv[0]);
            int g = JSVAL_TO_INT(argv[1]);
            int b = JSVAL_TO_INT(argv[2]);

            if (argc == 4)
            {
                int a = JSVAL_TO_INT(argv[3]);
                rgba = (ULONG)a << 24;
            }
            /* Set fully opaque colour if no alpha specified */
            else
            {
                rgba = (ULONG)0xFF << 24;
            }
            rgba |= (ULONG)r << 16;
            rgba |= (ULONG)g << 8;
            rgba |= (ULONG)b;

            status  = APIDavinci_SetTextBackColorRGBA(pdata->canvas, rgba);

            *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
        }
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSImage_GetPrivateDataWithCanvas
* Description   : Gets the private data for a given image object and checks
*                 whether a daVinci canvas has been created for the image. If
*                 no such canvas exists then one will be created.
*
* Arguments     : IN: obj - JS Image object
* Modifies      :
* Returns       : Pointer to private data that includes a pointer to a daVinci
*                 canvas or NULL otherwise (e.g. if no canvas could be
*                 created)
*
*****************************************************************************/
static JSIMAGE_PRIVATE *JSImage_GetPrivateDataWithCanvas(JSObject *obj)
{
    JSIMAGE_PRIVATE *rval = NULL;

    /* DaVinci must be running */
    if (JSImage_RunDavinci())
    {
        JSIMAGE_PRIVATE *pdata = JS_GetPrivate(g_JavascriptContext, obj);

        if (pdata != NULL)
        {
            /* If this object does not currently have a canvas */
            if (pdata->canvas == NULL)
            {
                /* Assume this is a named image object and attempt to
                   get the image information */
                NAMEDIMAGELIST *namedImage = GetNamedImageForJsObject(obj);

                if (namedImage != NULL)
                {
#ifdef FEATURE_OVERLAY_APP
                    if (Browser_IsOverlayApplication() == TRUE)
                    {
                        APIDavinci_CreateCanvas((UBYTE *)((namedImage->area == tarea) ? "VIRTUAL_ONSCREEN": "VIRTUAL_OFFSCREEN"),
                                                namedImage->x,
                                                namedImage->y,
                                                namedImage->width,
                                                namedImage->height,
                                                &pdata->canvas);
                    }
                    else
#endif /* FEATURE_OVERLAY_APP */
                    {
                        /* Now attempt to create a canvas */
                        APIDavinci_CreateCanvas((UBYTE *)((namedImage->area == tarea) ? "VISIBLE_SCREEN" : "OFF_SCREEN"),
                                                namedImage->x,
                                                namedImage->y,
                                                namedImage->width,
                                                namedImage->height,
                                                &pdata->canvas);
                    }
                }
            }
            if (pdata->canvas != NULL)
            {
                rval = pdata;
            }
        }
    }
    return rval;
}

/*****************************************************************************
*
* Function Name : JSImage_RunDavinci
* Description   : Starts the daVinci graphics library if it is not already
*                 running
*
* Arguments     :
* Modifies      : f_bDavinciRunning
* Returns       : TRUE if the daVinci graphics library is now running or
*                 FALSE otherwise
*
*****************************************************************************/
static BOOLEAN JSImage_RunDavinci(void)
{
#ifdef FEATURE_OVERLAY_APP
    if (Browser_IsOverlayApplication() == TRUE)
    {
        return TRUE;
    }
#endif /* FEATURE_OVERLAY_APP */

    if (!f_bDavinciRunning)
    {
        /* Disable daVinci's control over the OSD areas */
        STATUS status = APIDavinci_SetConfigParam(CONFIGPARAM_NO_OSD_CONTROL);

        if (status == OK)
        {
            /* Now startup daVinci */
            status = APIDavinci_StartEngine(tarea, bg_area);

            if (status == OK)
            {
                /* Set a copy of our palette in daVinci */
                Browser_SetupDavinciPalette();

                /* Flag that daVinci is now running */
                f_bDavinciRunning = TRUE;
            }
        }
    }
    return f_bDavinciRunning;
}

