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
*  Task/Module Name    :  JavaScript DOM Named Node Map interface
*  File Name           :  jsdnmap.c
*  Author              :  Will Gibson
*
*  Description         :  JavaScript interface for the DOM Named Node Map
*                         object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:02  $
*
******************************************************************************/

#include "brow_cfg.h"

#ifdef JSDOM_SUPPORTED

#include <string.h>

#include "jsapi.h"
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "brow_lib.h"
#include "api_ieng.h"
#include "frame.h"
#include "browser.h"
#include "javascr.h"
#include "jsdom.h"
#include "jsdnode.h"
#include "jsdnmap.h"


static JSObject *f_jsDOMNamedNodeMapProto = NULL;

static JSBool JSDOMNamedNodeMapConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void JSDOMNamedNodeMapFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSDOMGetNamedNodeMapLength(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSDOMNamedNodeMapNamedItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSDOMNamedNodeMapIndexedItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);


/* Properties */
enum JSDOMNodeTinyId
{
    JSDOM_PROP_NAMEDNODEMAPLENGTH = -1
};

/* Private data stored for each JS Named Node Map object */
typedef struct
{
    JSDOM_CONTEXT *jsContext;         /* JS DOM context wrapper with text buffer */
    DOM_NAMEDNODEMAP *namednodemap;   /* Underlying DOM Named Node Map object */
} JSDOM_NAMEDNODEMAP_PRIVATE;

static JSPropertySpec f_jsDOMNamedNodeMapProps[] =
{
    {"length", JSDOM_PROP_NAMEDNODEMAPLENGTH, JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNamedNodeMapLength, NULL},
    {0}
};

/* Methods */
static JSFunctionSpec f_jsDOMNamedNodeMapMethods[] = {
    {"getNamedItem", JSDOMNamedNodeMapNamedItem,   1, 0, 0},
    {"item",         JSDOMNamedNodeMapIndexedItem, 1, 0, 0},
    {0}
};

/* Class */
static JSClass f_jsDOMNamedNodeMapClass =
{
    "NDSDOMNAMEDNODEMAP",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSDOMNamedNodeMapFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name : InitJSDOMNamedNodeMapClass
* Description   : Initialises the JS DOM Named Node Map class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSDOMNamedNodeMapClass(JSContext *cx, JSObject *obj)
{
    f_jsDOMNamedNodeMapProto = JS_InitClass(cx,
                                            obj, /* Object to create under within heirarchy */
                                            NULL,
                                            &f_jsDOMNamedNodeMapClass,
                                            JSDOMNamedNodeMapConstruct, /* Constructor */
                                            0,
                                            f_jsDOMNamedNodeMapProps,
                                            f_jsDOMNamedNodeMapMethods,
                                            NULL,
                                            NULL);
    return f_jsDOMNamedNodeMapProto;
}

/*****************************************************************************
*
* Function Name : JSDOMNamedNodeMapConstruct
* Description   : Constructor for the JS DOM NamedNodeMap object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_FALSE
*
*****************************************************************************/
static JSBool JSDOMNamedNodeMapConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("JS DOM NamedNodeMap objects cannot be created using the \"new xxx()\" construct\n");
#endif
    return JS_FALSE;
}

/*****************************************************************************
*
* Function Name : CreateJSDOMNamedNodeMap
* Description   : Creates a JS DOM Named Node Map object
*
* Parameters    : JSContext *, JSDOM_CONTEXT *, DOM_NAMEDNODEMAP *
* Changes       :
* Returns       : JS Object
*
*****************************************************************************/
JSObject *CreateJSDOMNamedNodeMapObject(JSContext *cx, JSDOM_CONTEXT *jsDomCx, DOM_NAMEDNODEMAP *namednodemap)
{
    JSObject *jsNodemap = NULL;
    JSDOM_NAMEDNODEMAP_PRIVATE *pdata = NULL;

    /* We need an initiliased JS Nodelist class and a DOM context */
    if (f_jsDOMNamedNodeMapProto && jsDomCx)
    {
        jsNodemap = JS_NewObject(cx, &f_jsDOMNamedNodeMapClass, f_jsDOMNamedNodeMapProto, NULL);

        /* If we have successfully created the JS Named Node map object */
        if (jsNodemap)
        {
            /* Allocate memory for private data */
            pdata = BROWSER_malloc(sizeof(JSDOM_NAMEDNODEMAP_PRIVATE));

            if (pdata)
            {
                pdata->jsContext = jsDomCx;
                pdata->namednodemap = namednodemap;

                /* Increment our context wrapper reference count */
                pdata->jsContext->refCount++;

                /* Store the private data with the Named Node map object */
                JS_SetPrivate(cx, jsNodemap, pdata);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSDOMNamedNodeMapObject: pdata");
            }
        }
    }
    return jsNodemap;
}

/*****************************************************************************
*
* Function Name : JSDOMNamedNodeMapFinalizer
* Description   : Finalizer for the JS DOM Named Node Map object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSDOMNamedNodeMapFinalizer(JSContext *cx, JSObject *obj)
{
    JSDOM_NAMEDNODEMAP_PRIVATE *pdata = JS_GetPrivate(cx, obj);

    if (pdata != NULL)
    {
        if (pdata->jsContext != NULL)
        {
            if (pdata->namednodemap != NULL)
            {
                if (APIDomReleaseNamedNodeMap(pdata->jsContext->context, pdata->namednodemap) != OK)
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("Failed to release DOM NamedNodeMap\n");
#endif
                }
            }
            /* Free our context wrapper structure */
            FreeJSDomContextWrapper(pdata->jsContext);
        }
        BROWSER_free(pdata);
    }
}


/*****************************************************************************
*********************              Properties              *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : JSDOMGetNamedNodeMapLength
* Description   : Gets the length property of the namednodemap object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMGetNamedNodeMapLength(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbSuccess = JS_FALSE;
    JSDOM_NAMEDNODEMAP_PRIVATE *pdata = NULL;
    ULONG length = 0;

    /* Get the private data */
    pdata = JS_GetPrivate(cx, obj);

    if (pdata && pdata->jsContext && pdata->namednodemap)
    {
        /* We don't need to check the status of this
           request as length should not be modified on failure */
        APIDomNamedNodeMapLength(pdata->jsContext->context, pdata->namednodemap, &length);

        jsbSuccess = JS_TRUE;
    }

    /* Always return a number */
    *vp = INT_TO_JSVAL((int)length);

    return jsbSuccess;
}


/*****************************************************************************
*********************               Methods                *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : JSDOMNamedNodeMapNamedItem
* Description   : getNamedItem() method of the namednodemap object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMNamedNodeMapNamedItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    JSDOM_NAMEDNODEMAP_PRIVATE *pdata = NULL;
    DOM_NODE *namednode = NULL;
    JSObject *jsNamedNode = NULL;

    /* Initialise the return value */
    *rval = JSVAL_NULL;

    /* We require a single node name string argument */
    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        pdata = JS_GetPrivate(cx, obj);

        /* If we have a DOM context and named node map */
        if (pdata && pdata->jsContext && pdata->namednodemap)
        {
            /* Attempt to get the named node */
            if (APIDomNamedNodeMapNamedItem(pdata->jsContext->context, pdata->namednodemap,
                (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0])), &namednode) == OK)
            {
                /* Create and return the JS Node object */
                jsNamedNode = CreateJSDOMNodeObject(cx, pdata->jsContext, namednode);

                if (jsNamedNode)
                {
                    *rval = OBJECT_TO_JSVAL(jsNamedNode);
                }
            }
            jsbSuccess = JS_TRUE;
        }
    }
    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSDOMNamedNodeMapIndexedItem
* Description   : item() method of the namednodemap object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMNamedNodeMapIndexedItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    JSDOM_NAMEDNODEMAP_PRIVATE *pdata = NULL;
    DOM_NODE *node = NULL;
    JSObject *jsNode = NULL;

    /* Initialise the return value */
    *rval = JSVAL_NULL;

    /* We require a single index argument */
    if ((argc == 1) && JSVAL_IS_INT(argv[0]))
    {
        /* Get the private data */
        pdata = JS_GetPrivate(cx, obj);

        /* If we have a DOM context and named node map */
        if (pdata && pdata->jsContext && pdata->namednodemap)
        {
            jsint domIndex = JSVAL_TO_INT(argv[0]);
            /* If we successfully get the indexed item */
            if (APIDomNamedNodeMapItem(pdata->jsContext->context, pdata->namednodemap,
                (ULONG) domIndex, &node) != OK)
            {
                node = NULL;
            }

            /* Create a JS Node object with the node */
            jsNode = CreateJSDOMNodeObject(cx, pdata->jsContext, node);

            /* Return the object */
            if (jsNode)
            {
                *rval = OBJECT_TO_JSVAL(jsNode);
            }
            jsbSuccess = JS_TRUE;
        }
    }
    return jsbSuccess;
}

#else /* JSDOM_SUPPORTED */

/* Keep the build machine happy */
int jsdnmap_dummy = 0;

#endif /* JSDOM_SUPPORTED */
