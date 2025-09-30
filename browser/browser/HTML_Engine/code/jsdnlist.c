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
*  Task/Module Name    :  JavaScript DOM Node List interface
*  File Name           :  jsdnlist.c
*  Author              :  Will Gibson
*
*  Description         :  JavaScript interface for the DOM Node List object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:02  $
*
******************************************************************************/

#include "brow_cfg.h"

#ifdef JSDOM_SUPPORTED

#include <string.h>

#include "type.h"
#include "apitype.h"
#include "api_ieng.h"
#include "apigui.h"
#include "apiofs.h"
#include "jsapi.h"
#include "frame.h"
#include "browser.h"
#include "brow_lib.h"
#include "javascr.h"
#include "jsdom.h"
#include "jsdnode.h"
#include "jsdnlist.h"


static JSObject *f_jsDOMNodeListProto = NULL;

static JSBool JSDOMNodeListConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void JSDOMNodeListFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSDOMGetNodeListLength(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSDOMNodeListItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);


/* Properties */
enum JSDOMNodeListTinyId
{
    JSDOM_PROP_NODELISTLENGTH = -1
};

/* Private data stored for each JS Node object */
typedef struct jsdom_nodelist_private
{
    JSDOM_CONTEXT *jsContext;   /* JS DOM context wrapper with text buffer */
    DOM_NODELIST *nodelist;     /* Underlying DOM Nodelist object */
} JSDOM_NODELIST_PRIVATE;

static JSPropertySpec f_jsDOMNodeListProps[] =
{
    {"length", JSDOM_PROP_NODELISTLENGTH, JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeListLength, NULL},
    {0}
};

/* Methods */
static JSFunctionSpec f_jsDOMNodeListMethods[] = {
    {"item", JSDOMNodeListItem, 1, 0, 0},
    {0}
};

/* Class */
static JSClass f_jsDOMNodeListClass =
{
    "NDSDOMNODELIST",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSDOMNodeListFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name : InitJSDOMNodeListClass
* Description   : Initialises the JS DOM Nodelist class
*
* Parameters    : JSContext *, JSObject *
* Changes       : 
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSDOMNodeListClass(JSContext *cx, JSObject *obj)
{
    f_jsDOMNodeListProto = JS_InitClass(cx,
                                        obj, /* Object to create under within heirarchy */
                                        NULL,
                                        &f_jsDOMNodeListClass,
                                        JSDOMNodeListConstruct, /* Constructor */
                                        0,
                                        f_jsDOMNodeListProps,
                                        f_jsDOMNodeListMethods,
                                        NULL,
                                        NULL);
    return f_jsDOMNodeListProto;
}

/*****************************************************************************
*
* Function Name : JSDOMNodeListConstruct
* Description   : Constructor for the JS DOM NodeList object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_FALSE
*
*****************************************************************************/
static JSBool JSDOMNodeListConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("JS DOM NodeList objects cannot be created using the \"new xxx()\" construct\n");
#endif
    return JS_FALSE;
}

/*****************************************************************************
*
* Function Name : CreateJSDOMNode
* Description   : Creates a JS DOM node object
*
* Parameters    : JSContext *, JSDOM_CONTEXT *, DOM_NODELIST *
* Changes       :
* Returns       : JS object
*
*****************************************************************************/
JSObject *CreateJSDOMNodeListObject(JSContext *cx, JSDOM_CONTEXT *jsDomCx, DOM_NODELIST *nodelist)
{
    JSObject *jsNodelist = NULL;
    JSDOM_NODELIST_PRIVATE *pdata = NULL;

    /* We need an initiliased JS Nodelist class and a DOM context */
    if (f_jsDOMNodeListProto && jsDomCx)
    {
        jsNodelist = JS_NewObject(cx, &f_jsDOMNodeListClass, f_jsDOMNodeListProto, NULL);

        /* If we have successfully created the JS Nodelist object */
        if (jsNodelist)
        {
            /* Allocate memory for private data */
            pdata = BROWSER_malloc(sizeof(JSDOM_NODELIST_PRIVATE));

            if (pdata)
            {
                pdata->jsContext = jsDomCx;
                pdata->nodelist = nodelist;

                /* Increment our context wrapper reference count */
                pdata->jsContext->refCount++;

                /* Store the private data with the Nodelist object */
                JS_SetPrivate(cx, jsNodelist, pdata);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSDOMNodeListObject: pdata");
            }
        }
    }
    return jsNodelist;
}

/*****************************************************************************
*
* Function Name : JSDOMNodeListFinalizer
* Description   : Finalizer for the JS DOM Nodelist object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : 
*
*****************************************************************************/
static void JSDOMNodeListFinalizer(JSContext *cx, JSObject *obj)
{
    JSDOM_NODELIST_PRIVATE *pdata = JS_GetPrivate(cx, obj);

    if (pdata != NULL)
    {
        if (pdata->jsContext != NULL)
        {
            if (pdata->nodelist != NULL)
            {
                if (APIDomReleaseNodeList(pdata->jsContext->context, pdata->nodelist) != OK)
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("Failed to release DOM NodeList\n");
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
* Function Name : JSDOMGetNodeListLength
* Description   : Gets the length of a DOM Nodelist object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMGetNodeListLength(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbSuccess = JS_FALSE;
    JSDOM_NODELIST_PRIVATE *pdata = NULL;
    ULONG length = 0;

    /* Get the private data */
    pdata = JS_GetPrivate(cx, obj);

    if (pdata && pdata->jsContext && pdata->nodelist)
    {
        /* We don't need to check the status of this
           request as length should not be modified on failure */
        APIDomNodeListLength(pdata->jsContext->context, pdata->nodelist, &length);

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
* Function Name : JSDOMNodeListItem
* Description   : item() method of the nodelist object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMNodeListItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
    JSDOM_NODELIST_PRIVATE *pdata = NULL;
    DOM_NODE *node = NULL;
    JSObject *jsNode = NULL;

    /* Initialise the return value */
    *rval = JSVAL_NULL;

    /* Check for a single index argument */
    if ((argc == 1) && (JSVAL_IS_INT(argv[0])))
    {
        /* Get the private data for this object */
        pdata = JS_GetPrivate(cx, obj);

        /* If we have a context and a nodelist */
        if (pdata && pdata->jsContext->context && pdata->nodelist)
        {
              jsint domIndex = JSVAL_TO_INT(argv[0]);
            /* Attempt to get the nodelist item */
            if (APIDomNodeListItem(pdata->jsContext->context, pdata->nodelist,
                (ULONG)domIndex, &node) == OK)
            {
                /* Create a JS Node object using the node reference */
                jsNode = CreateJSDOMNodeObject(cx, pdata->jsContext, node);

                if (jsNode)
                {
                    /* Return the JS Node object */
                    *rval = OBJECT_TO_JSVAL(jsNode);
                }
            }
            jsbSuccess = JS_TRUE;
        }
    }
	return jsbSuccess;
}

#else /* JSDOM_SUPPORTED */

/* Keep the build machine happy */
int jsdnlist_dummy = 0;

#endif /* JSDOM_SUPPORTED */
