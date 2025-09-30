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
*  Task/Module Name    :  Javascript Document object
*  File Name           :  jsdoc.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript document object
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.53.1.1  $$Author:   sreenathr  $$Date:   Jun 22 2007 14:27:58  $
*
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"
#include "api_ieng.h"

#include "jsapi.h"

#include "frame.h"
#include "browser.h"
#include "contobj.h"
#include "bpalette.h"
#include "htmltag.h"
#include "css.h"
#include "actobj.h"
#include "link.h"
#include "page.h"
#include "bg_image.h"

#include "form.h"
#include "table.h"
#include "video.h"

#include "javascr.h"

enum document_tinyid 
{
	DOC_PROP_ALINKCOLOR	= -1,
	DOC_PROP_BGCOLOR	= -2,
	DOC_PROP_FGCOLOR	= -3,
	DOC_PROP_LINKCOLOR	= -4,
    DOC_PROP_LOCATION   = -5,
    DOC_PROP_URL        = -6,
    DOC_PROP_LINKS      = -7,
	DOC_PROP_BACKGROUND	= -8,
    DOC_PROP_COOKIE     = -9
};

#define MAX_COLOUR_STR_LEN	10

static JSObject *jsDocumentProto=NULL;

static JSBool Document(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSBool doc_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool doc_getColourProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool doc_setColourProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
#ifdef COOKIES_SUPPORTED
static JSBool doc_getCookie(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool doc_setCookie(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
#endif
#ifdef STILLPLANE_SUPPORTED
static JSBool doc_getBackground(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool doc_setBackground(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
#endif
static JSBool DocWrite(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool DocWriteLn(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSFunctionSpec jsDocumentStaticMethods[] = {    
    {"write",	DocWrite, 1, 0, 0},
    {"writeln", DocWriteLn, 1, 0, 0},
    {"captureEvents",   captureEvents,  1, 0, 0},
    {"routeEvent",      routeEvent,     1, 0, 0},
    {"releaseEvents",   releaseEvents,  1, 0, 0},
    {0}
};

static JSPropertySpec jsDocumentStaticProperties[] = {
    {"alinkColor",	    DOC_PROP_ALINKCOLOR,	JSPROP_ENUMERATE,                   doc_getColourProperty,    doc_setColourProperty},
    {"bgColor",		    DOC_PROP_BGCOLOR,		JSPROP_ENUMERATE,                   doc_getColourProperty,    doc_setColourProperty},
    {"fgColor",		    DOC_PROP_FGCOLOR,		JSPROP_ENUMERATE,                   doc_getColourProperty,    doc_setColourProperty},
    {"linkColor",		DOC_PROP_LINKCOLOR,	    JSPROP_ENUMERATE,                   doc_getColourProperty,    doc_setColourProperty},
#ifdef COOKIES_SUPPORTED
    {"cookie",		    DOC_PROP_COOKIE,	    JSPROP_ENUMERATE,                   doc_getCookie,            doc_setCookie},
#endif
#ifdef STILLPLANE_SUPPORTED
    {"background",		DOC_PROP_BACKGROUND,	JSPROP_ENUMERATE,                   doc_getBackground,        doc_setBackground},
#endif
    {"location",		DOC_PROP_LOCATION,	    JSPROP_ENUMERATE,                   doc_getProperty,          win_doc_setLocation},
    {"URL",		        DOC_PROP_URL,	        JSPROP_ENUMERATE | JSPROP_READONLY, doc_getProperty,          NULL},
    {"links",           DOC_PROP_LINKS,         JSPROP_ENUMERATE | JSPROP_READONLY, doc_getProperty,          NULL},
    {0}
};

static JSClass document_class = {
    "DOCUMENT", 
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   doc_getProperty
* Description   :   Called when the javascript interpreter gets a property
*					of the document object
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool doc_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    FRAME *frame;
    JSBool jsbRetVal=JS_TRUE;
    
    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            switch (slot) 
            {
                case DOC_PROP_LOCATION:
                    if (frame->jsobjWindow)
                    {
                        jsbRetVal = JS_GetProperty(cx, frame->jsobjWindow, "location", vp);
                    }
                    break;
                case DOC_PROP_URL:
                    if (frame->szSrc && *frame->szSrc)
                    {
                        *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)frame->szSrc));
                        jsbRetVal = JS_TRUE;
                    }
                    break;
                case DOC_PROP_LINKS:
                    if (frame->jsobjLinksArray)
                    {
                        *vp = OBJECT_TO_JSVAL(frame->jsobjLinksArray);
                    }
                    else
                    {
                        frame->jsobjLinksArray = JS_NewArrayObject(cx, 0, NULL);
                        if (frame->jsobjLinksArray)
                        {
                            ACTOBJ *actobj = GetFirstActiveObj();
                            USHORT count=0;
                            /* From the Mozilla spidermonkey reference:
                                It is often better to call JS_NewArrayObject(cx, 0, NULL), 
                                store the returned object in a GC root, and then populate 
                                its elements with JS_SetElement or JS_DefineElement.  
                                This avoids unrooted jsvals in vector from being subject 
                                to garbage collection until the new object has been populated. 
                            */
                            JS_AddRoot(cx, &frame->jsobjLinksArray);
                            while (actobj)
                            {
                                if ((actobj->frame == frame)
                                    && (actobj->bIsLink)
                                    && (actobj->flags != AOFLAG_DISABLED)
                                    && (actobj->widget)
                                    )
                                {
                                    if (!actobj->jsObject)
                                    {
                                        LINK *link = (LINK *)(actobj->widget);

                                        /* Create the link jsobj first */
                                        actobj->jsObject = CreateJSLinkObject(g_JavascriptContext, link->frame, link);
                                        if (actobj->jsObject)
                                        {
                                            JS_AddRoot(g_JavascriptContext, &actobj->jsObject);
                                        }
                                    }
                                    if (actobj->jsObject)
                                    {
                                        LINK *link = NULL;

                                        JS_DefineElement(cx, frame->jsobjLinksArray, (jsint)count, 
                                                        OBJECT_TO_JSVAL(actobj->jsObject), 
                                                        JS_PropertyStub, JS_PropertyStub, 
                                                        JSPROP_ENUMERATE | JSPROP_READONLY);

                                        /* Get the private data for this link object */
                                        link = JS_GetPrivate(cx, actobj->jsObject);

                                        if (link->szId != NULL)
                                        {
                                            JS_DefineProperty(cx, frame->jsobjLinksArray, (char *)link->szId,
                                                OBJECT_TO_JSVAL(actobj->jsObject),
                                                JS_PropertyStub, JS_PropertyStub,
                                                JSPROP_READONLY);
                                        }

                                        count++;
                                    }
                                }
                                actobj = actobj->next;
                            }
                            *vp = OBJECT_TO_JSVAL(frame->jsobjLinksArray);
                        }
                    }
                    break;
                default:
                    break;
            }
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   doc_getColourProperty
* Description   :   Called when the javascript interpreter gets a colour property
*                   of the document object
*					
*
* Parameters    :   
* Changes       :
* Returns       :   
*
*****************************************************************************/
static JSBool doc_getColourProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    jsint slot;
    JSString *str;
    JSBool jsbRetVal=JS_TRUE;
    ULONG bg, text, link, alink;
    ULONG *colourInd = NULL;
    UBYTE red,green,blue;
    UBYTE colourStr[MAX_COLOUR_STR_LEN+1];
    FRAME *frame=NULL;
    
    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);
        
        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            switch (slot) 
            {
                case DOC_PROP_ALINKCOLOR:
                    colourInd = &alink;
                    break;
                case DOC_PROP_BGCOLOR:
                    colourInd = &bg;
                    break;
                case DOC_PROP_FGCOLOR:
                    colourInd = &text;
                    break;
                case DOC_PROP_LINKCOLOR:
                    colourInd = &link;
                    break;
                default:
                    break;
            }
            
            if( jsbRetVal == JS_TRUE && colourInd != NULL )
            {
                GetFrameColours( frame, &bg, &text, &link, &alink );

			
		  /*PaletteIndexToRGB( *colourInd, &red, &green, &blue );*/
		  red = (UBYTE)(*colourInd) >> 16;
		  green = (UBYTE)(*colourInd) >> 8;
		  blue = (UBYTE)(*colourInd) ;	
		  
		  sprintf( (char *)colourStr, "#%02x%02x%02x", red, green, blue );
                str = JS_NewStringCopyZ(cx, (char *)colourStr);
                if (str)
                {
                    *vp = STRING_TO_JSVAL(str);
                }
                else
                {
                    jsbRetVal=JS_FALSE;
                }
            }
        }
    }
    
    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   doc_setColourProperty
* Description   :   Called when the javascript interpreter sets a colour property
*                   of the document object
*					
*
* Parameters    :   
* Changes       :
* Returns       :   
*
*****************************************************************************/
static JSBool doc_setColourProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    jsint slot;
    JSBool jsbRetVal = JS_TRUE;
    JSString *str;
    ULONG bg,text,link,alink;
    ULONG *colourInd = NULL;
    FRAME *frame=NULL;

    str = JS_ValueToString(cx, *vp);
    slot = JSVAL_TO_INT(id);

    if (str && slot)
    {
        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            switch (slot) 
            {
                case DOC_PROP_ALINKCOLOR:
                    colourInd = &alink;
                    break;
                case DOC_PROP_BGCOLOR:
                    colourInd = &bg;
                    break;
                case DOC_PROP_FGCOLOR:
                    colourInd = &text;
                    break;
                case DOC_PROP_LINKCOLOR:
                    colourInd = &link;
                    break;
                default:
                    break;
            }

            if( jsbRetVal==JS_TRUE && colourInd != NULL ) /* Any of the colour settings */
            {
                /* CQ25366 WG : Frame colours will only be set if we are inside the HTML
                   body. Use the HTML style stack if we are outside of the HTML body. */
                if (g_bInBody)
                {
                    GetFrameColours(frame, &bg, &text, &link, &alink);
                }
                else
                {
                    GetTextColours(&text, &link, &alink, &bg);
                }

		
		  /* *colourInd = ColourStringToPaletteIndex( (UBYTE *)JS_GetStringBytes(str) );*/
		  *colourInd = ColourStringToTrueColour( (UBYTE *)JS_GetStringBytes(str) );	
                SetTextColours(text, link, alink, bg);
                SetFrameColours(frame, bg, text, link, alink);
            }
        }
    }
    return (jsbRetVal);
}


#ifdef COOKIES_SUPPORTED
/*****************************************************************************
*
* Function Name :   doc_getCookie
* Description   :   Called when the javascript interpreter gets the cookie property
*                   of the document object
*					
*
* Parameters    :   
* Changes       :
* Returns       :   
*
*****************************************************************************/
#define MAX_UNICODE_COOKIE_FILE_SIZE (4*1024)
static JSBool doc_getCookie(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	jsint slot;
    FRAME *frame=NULL;

    *vp = JSVAL_VOID;

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);
        if (slot==DOC_PROP_COOKIE)
        {
            frame = JS_GetPrivate(cx, obj);
            if (frame && frame->szSrc)
            {
                UBYTE *szCookie=NULL;
                UBYTE *szCookie_UniCode=NULL;
                UBYTE *cookieFile = NULL;
#ifdef IGNORE_SCHEMA_TYPE_FOR_COOKIES
				if ((APIGetAllCookies(frame->szSrc, &szCookie, TRUE, FALSE)==OK) && szCookie)
#else
				if ((APIGetAllCookies(frame->szSrc, &szCookie, FALSE, FALSE)==OK) && szCookie)
#endif
                {
                        cookieFile = APIMalloc(MAX_UNICODE_COOKIE_FILE_SIZE);
                        if(cookieFile != NULL)
                        {
							memset(cookieFile, 0, MAX_UNICODE_COOKIE_FILE_SIZE);
                            APIStrCpy(cookieFile, szCookie);
                            APIReleaseCookieString( szCookie );
                            szCookie = NULL;
#ifdef IGNORE_SCHEMA_TYPE_FOR_COOKIES
                            if ((APIGetAllCookies(frame->szSrc, &szCookie_UniCode, TRUE, TRUE)==OK) && szCookie_UniCode)
#else
                            if ((APIGetAllCookies(frame->szSrc, &szCookie_UniCode, FALSE, TRUE)==OK) && szCookie_UniCode)
#endif
                            {
                                USHORT i = 0;
                                USHORT cookieFileLen = 0;
                                APIStrLen(cookieFile, &cookieFileLen);
								cookieFileLen = cookieFileLen -1;
                                while( !((szCookie_UniCode[i] == '\0') && (szCookie_UniCode[i+1] == '\0')) )
                                {
                                    cookieFile[cookieFileLen] = szCookie_UniCode[i+1];
                                    cookieFileLen++;
                                    i = i+2;
                                }
                                cookieFile[cookieFileLen] = '\0';
                            }
                            *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)cookieFile));
        					APIReleaseCookieString( szCookie_UniCode );
                            szCookie_UniCode = NULL;
                        }
                        else
                        {
#ifdef REPORT_WARNINGS
                            Browser_ReportWarning(" doc_getCookie -> buffer allocation failed for reading unicode cookie file... giving cookies from non-unicode file only... \n");
#endif
                            *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)szCookie));
                            APIReleaseCookieString(szCookie);
                            szCookie = NULL;
                        }
                }
                else
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning(" doc_getCookie -> no non-unicode cookie.. looking in unicode file now. \n");
#endif
#ifdef IGNORE_SCHEMA_TYPE_FOR_COOKIES
                    if ((APIGetAllCookies(frame->szSrc, &szCookie_UniCode, TRUE, TRUE)==OK) && szCookie_UniCode)
#else
                    if ((APIGetAllCookies(frame->szSrc, &szCookie_UniCode, FALSE, TRUE)==OK) && szCookie_UniCode)
#endif
                    {
                        cookieFile = APIMalloc(MAX_UNICODE_COOKIE_FILE_SIZE);
                        if(cookieFile != NULL)
                        {
                            USHORT i = 0, j = 0;
                            memset(cookieFile, 0, MAX_UNICODE_COOKIE_FILE_SIZE);
                            while( !((szCookie_UniCode[i] == '\0') && (szCookie_UniCode[i+1] == '\0')) )
                            {
                                cookieFile[j] = szCookie_UniCode[i+1];
                                j++;
                                i = i+2;
                            }
                            cookieFile[j] = '\0';
                            *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)cookieFile));
                        }
                        else
                        {
#ifdef REPORT_WARNINGS
                            Browser_ReportWarning(" doc_getCookie -> buffer allocation failed for reading unicode cookie file... \n");
#endif
                            *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, ""));
                        }
                        APIReleaseCookieString( szCookie_UniCode );
                        szCookie_UniCode = NULL;
                    }
                    else
                    {
#ifdef REPORT_WARNINGS
                        Browser_ReportWarning(" doc_getCookie -> no cookie in any file.. \n");
#endif
                        *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, ""));
                    }
                }
                if(cookieFile != NULL)
                {
                    APIFree(cookieFile);
                }
            }
        }
    }

    return(JS_TRUE);
}


/*****************************************************************************
*
* Function Name :   doc_setCookie
* Description   :   Called when the javascript interpreter sets the cookie property
*                   of the document object
*					
*
* Parameters    :   
* Changes       :
* Returns       :   
*
*****************************************************************************/
static JSBool doc_setCookie(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	jsint slot;
    FRAME *frame=NULL;

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);
        if (slot==DOC_PROP_COOKIE)
        {
            frame = JS_GetPrivate(cx, obj);
            if (frame && frame->szSrc)
            {
                APISetCookie(frame->szSrc, (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, *vp)), COOKIE_LIFESPAN_TRANSIENT, FALSE, FALSE );
            }
        }
    }
    
    return(JS_TRUE);
}

#endif /* COOKIES_SUPPORTED */

/*****************************************************************************
*
* Function Name :   DocWrite
* Description   :   Write the text into the current document
*					
*
* Parameters    :   
* Changes       :
* Returns       :   
*
*****************************************************************************/
static JSBool DocWrite(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	uintN i;
	JSString *str;
	JSBool jsbRetVal=JS_TRUE;
    FRAME *frame=NULL;

    /* CQ9010 WG : Ensure we use a reference to the current frame to avoid
       problems executing JS code that was specified in a function defined
       in a parent frame */
    frame = GetCurrentFrame();
    if (!frame)
    {
        jsbRetVal=JS_FALSE;
    }
    else
    {
	    for (i = 0; i < argc; i++) 
	    {
		    str = JS_ValueToString(cx, argv[i]);		
		    if (!str) 
		    {
			    jsbRetVal=JS_FALSE;
			    break;
		    }
	        argv[i] = STRING_TO_JSVAL(str);

		    WriteTempHTMLBuffer(frame, (UBYTE *)JS_GetStringBytes(str));
	    }
    }
	return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   DocWriteLn
* Description   :   Write the text into the current document, followed by a newline
*					
*
* Parameters    :   
* Changes       :
* Returns       :   
*
*****************************************************************************/
static JSBool DocWriteLn(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbRetVal=JS_TRUE;
    FRAME *frame=NULL;

    /* CQ9010 WG : Ensure we use a reference to the current frame to avoid
       problems executing JS code that was specified in a function defined
       in a parent frame */
    frame = GetCurrentFrame();
    if (!frame)
    {
        jsbRetVal=JS_FALSE;
    }
    else
    {
        jsbRetVal = DocWrite(cx, obj, argc, argv, rval);

        /* Write a final carriage return */
        WriteTempHTMLBuffer(frame, (UBYTE *)"\n");
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   CreateJSDocumentObject
* Description   :   Creates the Javascript document object in the JS window object
*
* Parameters    :   
* Changes       :
* Returns       :   Javascript document object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSDocumentObject(JSContext *cx, FRAME *frame)
{
    if (!frame)
    {
        return NULL;
    }

    if (!frame->jsobjWindow)
    {
        if (!CreateJSWindowObject(g_JavascriptContext, frame))
        {
            return NULL;
        }
    }

    /* Create a new Document object... */
    frame->jsobjDocument = JS_NewObject(cx, &document_class, jsDocumentProto, frame->jsobjWindow);
    if (frame->jsobjDocument)
    {
        /* Save a pointer to the related frame in the private data of the object */
        JS_SetPrivate(cx, frame->jsobjDocument, frame);

        /* Root the frame document pointer in the JS GC tree */
        JS_AddRoot(cx, &frame->jsobjDocument);
    }

    return (frame->jsobjDocument);
}

/*****************************************************************************
*
* Function Name :   Document
* Description   :   Creates a new Document object
*                   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool Document(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbRetVal=JS_TRUE;

    if (!JS_InstanceOf(cx, obj, &document_class, argv))
    {
        /* constructor call should follow 'new', but this one didn't */
        jsbRetVal=JS_FALSE;
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   InitJSDocumentClass
* Description   :   Initialise the JS document class
*
* Parameters    :   
* Changes       :
* Returns       :   JS document prototype object or NULL on error
*
*****************************************************************************/
JSObject *InitJSDocumentClass(JSContext *cx, JSObject *obj)
{
    jsDocumentProto = JS_InitClass(cx, obj, NULL, &document_class, Document, 0,
		                        jsDocumentStaticProperties, jsDocumentStaticMethods, NULL, NULL);

    return jsDocumentProto;
}



#ifdef STILLPLANE_SUPPORTED
/*****************************************************************************
*
* Function Name :   doc_getBackground
* Description   :   
* Parameters    :   
* Changes       :
* Returns       :   
*
*****************************************************************************/
static JSBool doc_getBackground(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    FRAME *frame = JS_GetPrivate(cx, obj);

    *vp = JSVAL_VOID;

    if (frame != NULL)
    {
        switch(frame->background)
        {
            case (UBYTE)TT_VIDEO:
                 *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, "tv:"));
        	    break;
            case (UBYTE)TT_IFRAMEIMAGE:
                 *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)BgImage_GetBackgroundImageSrc()));
                break;
            default:
                break;
        }

    }
    return(JS_TRUE);
}


/*****************************************************************************
*
* Function Name :   doc_setBackground
* Description   :   
* Parameters    :   
* Changes       :
* Returns       :   
*
*****************************************************************************/
static JSBool doc_setBackground(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    FRAME *frame=NULL;
	UBYTE *bg_image_src;
	URL_SCHEME_TYPE url_type;

	frame = JS_GetPrivate(cx, obj);

    if ( frame != NULL )
	{
		bg_image_src = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, *vp));

		APIGetURLSchemeType(bg_image_src, &url_type);

		if (url_type == URL_SCHEME_TV)
		{
            BgImage_SetTvBackground(frame, bg_image_src, FALSE);
		}
		else
		{
			BgImage_ReLoadBackgroundImage(frame, bg_image_src);
		}
	}

    return(JS_TRUE);
}

#endif /* COOKIES_SUPPORTED */


