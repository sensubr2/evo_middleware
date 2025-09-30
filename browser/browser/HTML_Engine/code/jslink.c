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
*  Task/Module Name    :  Javascript Link object
*  File Name           :  jslink.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript link object
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   gibsonw  $$Date:   Sep 18 2002 15:19:12  $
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
#include "actobj.h"
#include "link.h"

#include "javascr.h"

/*jscript include:*/
#include "jsobj.h"

enum link_tinyid 
{
	link_PROP_HREF		= -1
};

static JSBool link_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool link_toString(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool link_focus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool link_blur(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSPropertySpec jsLinkStaticProperties[] = {
    {"href",		link_PROP_HREF,	    JSPROP_ENUMERATE | JSPROP_READONLY, link_getProperty, NULL},
    {0}
};

static JSFunctionSpec jsLinkStaticMethods[] = {    
    {"toString", link_toString, 0, 0, 0},	
    {"focus",    link_focus,    0, 0, 0},
    {"blur",     link_blur,     0, 0, 0},
    {0}
};

static JSClass jsLinkClass = {
    "LINK", 
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   link_getProperty
* Description   :   Called when the javascript interpreter gets a property
*					of the link object
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool link_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	JSBool jsbRetVal=JS_TRUE;

    if (JSVAL_IS_INT(id))
    {
	    jsint slot = JSVAL_TO_INT(id);
        LINK *link = JS_GetPrivate(cx, obj);

        if (link && link->szHref)
        {
            switch (slot) 
            {
			    case link_PROP_HREF:
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)link->szHref));
                    jsbRetVal=JS_TRUE;
				    break;
			    default:
				    jsbRetVal = JS_TRUE;
				    break;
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
* Function Name :   link_toString
* Description   :   Called when the javascript interpreter tries to eval 'link'
*					on its own without a property - must return the href value
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool link_toString(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal=JS_TRUE;
    JSString *str=NULL;
    LINK *link = JS_GetPrivate(cx, obj);

    if (link && link->szHref)
    {
        str = JS_NewStringCopyZ(cx, (char *)link->szHref);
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
* Function Name :   link_focus
* Description   :   Set the focus to the link
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool link_focus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    LINK *link = JS_GetPrivate(cx, obj);

    if (link)
    {
        FocusActObj(link);
    }

    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   link_blur
* Description   :   Remove the focus from the link
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool link_blur(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    LINK *link = JS_GetPrivate(cx, obj);

    if (link)
    {
        BlurActObj(link);
    }

    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   CreateJSLinkObject
* Description   :   Create a JS link object
*
* Parameters    :   
* Changes       :
* Returns       :   JS link object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSLinkObject(JSContext *cx, FRAME *frame, TAG tlink)
{
    JSObject *jsLinkObj;
    LINK *link = (LINK *)tlink;

    if (!frame->jsobjWindow)
    {
        /* Create the window object first */
        CreateJSWindowObject(cx, frame);
    }
    if (!frame->jsobjWindow)
    {
        return NULL;
    }

    /* Create a new Link object... */
    jsLinkObj = JS_NewObject(cx, &jsLinkClass, NULL, frame->jsobjWindow);
    if (jsLinkObj)
    {
        if (link)
        {
            /* Save a pointer to the link data in the private data of the object */
            JS_SetPrivate(cx, jsLinkObj, link);

            JS_DefineProperties(cx, jsLinkObj, jsLinkStaticProperties);
            JS_DefineFunctions(cx, jsLinkObj, jsLinkStaticMethods);

            if (link->szId)
            {
                /* Add the named link to the window object */
                JS_DefineProperty( cx, frame->jsobjWindow, (char *)link->szId, OBJECT_TO_JSVAL(jsLinkObj), NULL, NULL, JSPROP_PERMANENT);
            }
        }
    }

    return(jsLinkObj);
}

