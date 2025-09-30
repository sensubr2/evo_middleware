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
*  Task/Module Name    :  Javascript Location object
*  File Name           :  jslocatn.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript location object
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.37  $$Author:   gibsonw  $$Date:   Aug 02 2005 13:43:08  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "api_ieng.h"

#include "jsapi.h"

#include "contobj.h"
#include "frame.h"
#include "browser.h"
#include "page.h"
#include "history.h"
#include "javascr.h"

/*jscript include:*/
#include "jsapi.h"
#include "jsobj.h"

enum location_tinyid 
{
	location_PROP_HASH		= -1,
	location_PROP_HOST		= -2,
	location_PROP_HOSTNAME	= -3,
	location_PROP_HREF		= -4,
	location_PROP_PATHNAME	= -5,
	location_PROP_PORT		= -6,
	location_PROP_PROTOCOL	= -7,
	location_PROP_SEARCH	= -8
};

static JSObject *jsLocationProto=NULL;

static JSBool Location(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSBool location_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool location_toString(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool location_replace(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool location_reload(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool location_setHref(JSContext *cx, JSObject *obj, jsval id, jsval *vp);

static JSPropertySpec jsLocationStaticProperties[] = {
    {"hash",		location_PROP_HASH,	    JSPROP_PERMANENT | JSPROP_READONLY, location_getProperty, NULL},
    {"host",		location_PROP_HOST,	    JSPROP_PERMANENT | JSPROP_READONLY, location_getProperty, NULL},
    {"hostname",	location_PROP_HOSTNAME,	JSPROP_PERMANENT | JSPROP_READONLY, location_getProperty, NULL},
    {"href",		location_PROP_HREF,	    JSPROP_PERMANENT,                   location_getProperty, location_setHref},
    {"pathname",	location_PROP_PATHNAME,	JSPROP_PERMANENT | JSPROP_READONLY, location_getProperty, NULL},
    {"port",		location_PROP_PORT,	    JSPROP_PERMANENT | JSPROP_READONLY, location_getProperty, NULL},
    {"protocol",	location_PROP_PROTOCOL,	JSPROP_PERMANENT | JSPROP_READONLY, location_getProperty, NULL},
    {"search",		location_PROP_SEARCH,	JSPROP_PERMANENT | JSPROP_READONLY, location_getProperty, NULL},
    {0}
};

static JSFunctionSpec jsLocationStaticMethods[] = {    
    {"toString",	location_toString, 0, 0, 0},	
    {"replace",     location_replace,  1, 0, 0},
    {"reload",      location_reload,   0, 0, 0},
    {0}
};

static JSClass jsLocationClass = {
    "LOCATION", 
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   location_getProperty
* Description   :   Called when the javascript interpreter gets a property
*					of the location object
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool location_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	JSBool jsbRetVal=JS_TRUE;

    if (JSVAL_IS_INT(id))
    {
	    jsint slot = JSVAL_TO_INT(id);
        FRAME *frame = JS_GetPrivate(cx, obj);
        UBYTE *pStoredSrc=NULL;

        if (frame && frame->szSrc)
        {
            pStoredSrc = frame->szSrc;
        }
        if (pStoredSrc)
        {
            UBYTE *szScheme=NULL, *szHostname=NULL, *szPort=NULL, *szPathname=NULL, *szSearch=NULL, *szHash=NULL;

            switch (slot) 
            {
			    case location_PROP_HASH:
                    SplitURL(pStoredSrc, NULL, NULL, NULL, NULL, NULL, NULL, &szHash);
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (szHash ? (char *)szHash : "")));
                    jsbRetVal=JS_TRUE;
				    break;
			    case location_PROP_HOST:
                    SplitURL(pStoredSrc, NULL, NULL, &szHostname, &szPort, NULL, NULL, NULL);
                    if (szHostname && *szHostname && szPort && *szPort)
                    {
                        strcat((char *)szHostname, (char *)szPort);
                    }
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (szHostname ? (char *)szHostname : "")));
                    jsbRetVal=JS_TRUE;
				    break;
			    case location_PROP_HOSTNAME:
                    SplitURL(pStoredSrc, NULL, NULL, &szHostname, NULL, NULL, NULL, NULL);
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (szHostname ? (char *)szHostname : "")));
                    jsbRetVal=JS_TRUE;
				    break;
			    case location_PROP_HREF:
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)pStoredSrc));
                    jsbRetVal=JS_TRUE;
				    break;
			    case location_PROP_PATHNAME:
                    SplitURL(pStoredSrc, NULL, NULL, NULL, NULL, &szPathname, NULL, NULL);
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (szPathname ? (char *)szPathname : "")));
                    jsbRetVal=JS_TRUE;
				    break;
			    case location_PROP_PORT:
                    SplitURL(pStoredSrc, NULL, NULL, NULL, &szPort, NULL, NULL, NULL);
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (szPort ? (char *)szPort : "")));
                    jsbRetVal=JS_TRUE;
				    break;
			    case location_PROP_PROTOCOL:
                    SplitURL(pStoredSrc, NULL, &szScheme, NULL, NULL, NULL, NULL, NULL);
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (szScheme ? (char *)szScheme : "")));
                    jsbRetVal=JS_TRUE;
				    break;
			    case location_PROP_SEARCH:
                    SplitURL(pStoredSrc, NULL, NULL, NULL, NULL, NULL, &szSearch, NULL);
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (szSearch ? (char *)szSearch : "")));
                    jsbRetVal=JS_TRUE;
				    break;
			    default:
				    jsbRetVal = JS_TRUE;
				    break;
            }
            if (szScheme)
            {
                BROWSER_free(szScheme);
                szScheme = NULL;
            }
            if (szPort)
            {
                BROWSER_free(szPort);
                szPort = NULL;
            }
            if (szPathname)
            {
                BROWSER_free(szPathname);
                szPathname = NULL;
            }
            if (szHostname)
            {
                BROWSER_free(szHostname);
                szHostname = NULL;
            }
            if (szSearch)
            {
                BROWSER_free(szSearch);
                szSearch = NULL;
            }
            if (szHash)
            {
                BROWSER_free(szHash);
                szHash = NULL;
            }
        }
        else
        {
            jsbRetVal = JS_FALSE;
        }
    }
    
    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   location_toString
* Description   :   Called when the javascript interpreter tries to eval 'location'
*					on its own without a property - must return the href value
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool location_toString(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal=JS_TRUE;
    JSString *str=NULL;
    UBYTE *pStoredSrc=NULL;
    FRAME *frame = JS_GetPrivate(cx, obj);
    
    if (frame && frame->szSrc)
    {
        pStoredSrc = frame->szSrc;
    }
    if (pStoredSrc)
    {
        str = JS_NewStringCopyZ(cx, (char *)pStoredSrc);
    }
    else
    {
        str = JS_NewStringCopyZ(cx, "");
    }

    if (!str)
    {
        jsbRetVal=JS_FALSE;
    }
    else
    {
        *rval = STRING_TO_JSVAL(str);
        jsbRetVal=JS_TRUE;
    }

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name :   Location
* Description   :   Creates a new Location object
*                   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool Location(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbRetVal=JS_TRUE;

    if (!JS_InstanceOf(cx, obj, &jsLocationClass, argv))
    {
        /* constructor call should follow 'new', but this one didn't */
        jsbRetVal=JS_FALSE;
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   CreateJSLocationObject
* Description   :   Create a JS location object
*
* Parameters    :   
* Changes       :
* Returns       :   JS location object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSLocationObject(JSContext *cx, FRAME *frame)
{
    JSObject *jsLocationObj=NULL;

    if (frame)
    {
        /* Create a new Location object... */
        jsLocationObj = JS_NewObject(cx, &jsLocationClass, jsLocationProto, frame->jsobjWindow);
        if (jsLocationObj)
        {
            /* Save a pointer to the frame in the private data of the object */
            JS_SetPrivate(cx, jsLocationObj, frame);
        }
    }

    return jsLocationObj;
}

/*****************************************************************************
*
* Function Name :   InitJSLocationClass
* Description   :   Initialise the JS location class
*
* Parameters    :   
* Changes       :
* Returns       :   JS location prototype object or NULL on error
*
*****************************************************************************/
JSObject *InitJSLocationClass(JSContext *cx, JSObject *obj)
{
    jsLocationProto = JS_InitClass(cx, obj, NULL, &jsLocationClass, Location, 0,
		                        jsLocationStaticProperties, jsLocationStaticMethods, NULL, NULL);

    return jsLocationProto;
}


/*****************************************************************************
*
* Function Name : location_replace
* Description   : load a new page, without writing a history list entry.
*					
* Parameters    :   
* Changes       :
* Returns       : JS_TRUE (never calls the Javascript Error Handler)
*                 rval (return value to the Javascript application) -
*
*                   JS_TRUE on success;
*                   JS_FALSE if the new URL was too long
*
*                 Note that a return value is a (non-standard) NDS Extension
*
*****************************************************************************/
static JSBool location_replace(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

    if ((argc==1) && (JSVAL_IS_STRING(argv[0]))) 
    {
        UBYTE newURL[MAX_HREF+1];
        FRAME *frame=NULL;
        JSObject *WindowObj = NULL;
		URL_SCHEME_TYPE url_type;
        
        UBYTE *szString = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));

        if (strlen((char *)szString) > MAX_HREF)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("*** ERROR *** Cannot change location as new URL is too long! New_url='%s'\n", szString);
#endif
            *rval = BOOLEAN_TO_JSVAL(JS_FALSE);
        }
        else
        {
	        strncpy((char *)newURL, (char *)szString, MAX_HREF);
			newURL[strlen((char *)szString)] = '\0';
				        
	        WindowObj = JS_GetParent(cx, obj);
	
	        if (WindowObj)
	        {
	            frame = JS_GetPrivate(cx, WindowObj);
				/* Condition (strlen((char *)newURL) < (MAX_HREF-1)) is used to fix the Kolcwork warning */
	           if ((frame) && (strlen((char *)newURL) < (MAX_HREF-1)))
	            {
	                ResolveURL(frame, szString, newURL);
	
	                /* Don't replace URL if it is the same URL */
	                if (strcmp((char *)frame->szSrc, (char *)newURL))
	                {
						APIGetURLSchemeType(newURL, &url_type);
	                    /* tv: and dvb: URLs are special cases - handle these separately */
	                    if((url_type != URL_SCHEME_TV)
#ifndef DIRECTV
	                         && (url_type != URL_SCHEME_DVB)
#else /*DIRECTV*/
	                         && (url_type != URL_SCHEME_EID) /* Not supporting applications via eid: URL for now */
#endif /*DIRECTV*/
	                      )
	                    {
	                        History_Replace();
	                    }

	                    GoToNewPage(newURL, frame, NULL, TRUE);
	                }
	            }
	        }
        } /* end if newURL is small enough */
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   location_reload
* Description   :   reload current page, without writing a history list entry.
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool location_reload(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    FRAME *frame=NULL;
    JSObject *WindowObj = NULL;
    
    WindowObj = JS_GetParent(cx, obj);

    if (WindowObj)
    {
        frame = JS_GetPrivate(cx, WindowObj);

        if (frame)
        {
            History_Replace();
            GoToNewPage(frame->szSrc, frame, NULL, TRUE);
        }
    }

    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   location_setHref
* Description   :   Called when the javascript interpreter sets the href property
*                   of the location object
*              
*
* Parameters    :   
* Changes       :
* Returns       :   
*
*****************************************************************************/
static JSBool location_setHref(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    FRAME *frame = JS_GetPrivate(cx, obj);
    if (frame && frame->jsobjLocation)
    {
        /* Only allow setting this property if this the window.location object */
        if (frame->jsobjLocation == obj)
        {
            win_doc_setLocation(cx, obj, id, vp);
        }
    }
    return (JS_TRUE);
}

