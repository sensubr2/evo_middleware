/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name		:  NDS Browser
*  Task/Module Name	:  Javascript Application Manager
*  File Name            	:  jsxmldomnlist.c
*  Author				:  Vinay M
*
*  Description			:  This module implements the Javascript XML DOM NODE LIST object.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#include "brow_cfg.h"

#ifdef FEATURE_XMLDOM_PARSER

#include <string.h>

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "api_ieng.h"
#include "apiofs.h"
#include "jsapi.h"
#include "frame.h"
#include "browser.h"
#include "brow_lib.h"
#include "javascr.h"

#include "contobj.h"
#include "ixml.h"
#include "api_xmldom.h"
#include "jsxmldom.h"



static JSObject *f_jsXMLDOMNodeListProto = NULL;
static JSBool JSXMLDOMNodeListConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void JSXMLDOMNodeListFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSXMLDOMGetNodeListLength(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSXMLDOMNodeListItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXMLDOMNodeListDispose(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);


/* Properties */
enum JSXMLDOMNodeListTinyId
{
	JSXMLDOM_PROP_NODELISTLENGTH = -1
};

/* Private data stored for each JS Node object */
typedef struct jsdom_nodelist_private
{
	JSXMLDomContext 		*jsxmldomcntx;
	IXML_NodeList 			*nodelist;
} JSXMLDOM_NODELIST_PRIVATE;


static JSPropertySpec f_jsXMLDOMNodeListProps[] =
{
	{"length", JSXMLDOM_PROP_NODELISTLENGTH, JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeListLength, NULL},
	{0}
};

/* Methods */
static JSFunctionSpec f_jsXMLDOMNodeListMethods[] =
{
	{"item", JSXMLDOMNodeListItem, 1, 0, 0},
	{"dispose", JSXMLDOMNodeListDispose, 0, 0, 0},
	{0}
};

/* Class */
static JSClass f_jsXMLDOMNodeListClass =
{
	"XMLDOMNodeList",
	JSCLASS_HAS_PRIVATE,
	JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
	JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSXMLDOMNodeListFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name : InitJSXMLDOMNodeListClass
* Description   : Initialises the JS DOM Nodelist class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject * InitJSXMLDOMNodeListClass(JSContext *cx, JSObject *obj)
{
	f_jsXMLDOMNodeListProto = JS_InitClass(cx,
	                                    obj,
	                                    NULL,
	                                    &f_jsXMLDOMNodeListClass,
	                                    JSXMLDOMNodeListConstruct,
	                                    0,
	                                    f_jsXMLDOMNodeListProps,
	                                    f_jsXMLDOMNodeListMethods,
	                                    NULL,
	                                    NULL);
	return f_jsXMLDOMNodeListProto;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMNodeListConstruct
* Description   : Constructor for the JS DOM NodeList object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_FALSE
*
*****************************************************************************/
static JSBool JSXMLDOMNodeListConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef REPORT_WARNINGS
	Browser_ReportWarning("JS XML DOM NodeList objects cannot be created using the \"new xxx()\" construct\n");
#endif
	return JS_FALSE;
}

/*****************************************************************************
*
* Function Name : CreateJSDOMNodelist
* Description   : Creates a JS DOM node object
*
* Parameters    : JSContext *, JSXMLDOM_PRIVATE *, IXML_NodeList *
* Changes       :
* Returns       : JS object
*
*****************************************************************************/
JSObject *CreateJSXMLDOMNodeListObject(JSContext *cx, JSXMLDomContext *jsXMLDomdoccntx, IXML_NodeList *nodelist)
{
	JSObject *jsNodelist = NULL;
	JSXMLDOM_NODELIST_PRIVATE *pdata = NULL;

	/*  JS XML Nodelist  and a Doc are already initialized*/
	if (f_jsXMLDOMNodeListProto && jsXMLDomdoccntx)
	{
		jsNodelist = JS_NewObject(cx, &f_jsXMLDOMNodeListClass, f_jsXMLDOMNodeListProto, NULL);

		if (jsNodelist)
		{

			pdata = BROWSER_malloc(sizeof(JSXMLDOM_NODELIST_PRIVATE));

			if (pdata)
			{
				pdata->jsxmldomcntx 	= jsXMLDomdoccntx;
				pdata->nodelist 	= nodelist;
				pdata->jsxmldomcntx->docRefCount++;
				/* Store the private data with the Nodelist object */
				JS_SetPrivate(cx, jsNodelist, pdata);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSXMLDOMNodeListObject: pdata");
			}
		}
#ifdef REPORT_WARNINGS
		else
		{
                    Browser_ReportWarning("CreateJSXMLDOMNodeListObject-> Failed to create node list object\n");
		}
#endif
	}
	return jsNodelist;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMNodeListFinalizer
* Description   : Finalizer for the JS DOM Nodelist object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSXMLDOMNodeListFinalizer(JSContext *cx, JSObject *obj)
{
	JSXMLDOM_NODELIST_PRIVATE *pdata = JS_GetPrivate(cx, obj);
	if (pdata != NULL)
	{
		if (pdata->nodelist != NULL)
		{
			if (APIXMLDomReleaseNodeList(pdata->nodelist) == OK)
			{
				pdata->nodelist = NULL;
			}
#ifdef REPORT_WARNINGS
			else
			{
				Browser_ReportWarning("JSXMLDOMNodeListFinalizer-> Failed to release DOM NodeList\n");
			}
#endif
			/* check for freeing the xml doc  */
			if (pdata->jsxmldomcntx != NULL)
			{
			    FreeJSXMLDomContextWrapper(&(pdata->jsxmldomcntx));
			    pdata->jsxmldomcntx = NULL;
			}
		}
#ifdef REPORT_WARNINGS
		else
		{
			Browser_ReportWarning("JSXMLDOMNodeListFinalizer-> XML Doc ref is NULL \n");
		}
#endif

		BROWSER_free(pdata);
		pdata = NULL;
	}
}



/*****************************************************************************
*
* Function Name : JSXMLDOMGetNodeListLength
* Description   : Gets the length of a DOM Nodelist object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMGetNodeListLength(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	JSBool jsbSuccess = JS_FALSE;
	JSXMLDOM_NODELIST_PRIVATE *pdata = NULL;
	ULONG length = 0;

	/* Get the private data */
	pdata = JS_GetPrivate(cx, obj);

	if ((pdata!=NULL) && (pdata->jsxmldomcntx !=NULL)&& (pdata->nodelist !=NULL))
	{
		APIXMLDomNodeListLength(pdata->nodelist,&length);
		jsbSuccess = JS_TRUE;
	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("JSXMLDOMGetNodeListLength-> private data or some of its members are NULL \n");
	}
#endif


	/* Always return a number */
	*vp = INT_TO_JSVAL((int)length);

	return jsbSuccess;
}


/*****************************************************************************
*********************               Methods                *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : JSXMLDOMNodeListItem
* Description   : item() method of the nodelist object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMNodeListItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSXMLDOM_NODELIST_PRIVATE *pdata = NULL;
	IXML_Node *node = NULL;
	JSObject *jsNode = NULL;
	jsint XMLdomIndex = 0;
	*rval = JSVAL_NULL;

	if ((argc == 1) && (JSVAL_IS_INT(argv[0])))
	{
		pdata = JS_GetPrivate(cx, obj);
		if ((pdata!=NULL) && (pdata->jsxmldomcntx !=NULL)&& (pdata->nodelist !=NULL))
		{
			XMLdomIndex = JSVAL_TO_INT(argv[0]);
			if (APIXMLDomNodeListItem(pdata->nodelist,(ULONG)XMLdomIndex, &node) == OK)
			{
				/* Create a JS XML DOM Node object using the node reference */
				jsNode = CreateJSXMLDOMNodeObject(cx, pdata->jsxmldomcntx, node);

				if (jsNode)
				{
					*rval = OBJECT_TO_JSVAL(jsNode);
				}
			}
#ifdef REPORT_WARNINGS
			else
			{
				Browser_ReportWarning("JSXMLDOMNodeListItem-> failed to get the required node  \n");
			}
#endif

			jsbSuccess = JS_TRUE;
		}
#ifdef REPORT_WARNINGS
		else
		{
			Browser_ReportWarning("JSXMLDOMNodeListItem-> private data or some of its members are NULL \n");
		}
#endif

	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("JSXMLDOMNodeListItem-> Invalid arguments passed \n");
	}
#endif

	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMNodeDispose
* Description   : JSXMLDOMNodeDispose() method of the element node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXMLDOMNodeListDispose(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_TRUE;
	JSXMLDOM_NODELIST_PRIVATE *pdata = JS_GetPrivate(cx, obj);
	*rval = JSVAL_NULL;
	if (pdata != NULL)
	{
		if (pdata->nodelist != NULL)
		{
			if (APIXMLDomReleaseNodeList(pdata->nodelist) == OK)
			{
				pdata->nodelist = NULL;
			}
#ifdef REPORT_WARNINGS
			else
			{
				Browser_ReportWarning("JSXMLDOMNodeListFinalizer-> Failed to release DOM NodeList\n");
			}
#endif
		}
#ifdef REPORT_WARNINGS
		else
		{
			Browser_ReportWarning("JSXMLDOMNodeListFinalizer-> NodeList is NULL \n");
		}
#endif

        if (pdata->jsxmldomcntx != NULL)
        {
		    FreeJSXMLDomContextWrapper(&(pdata->jsxmldomcntx));
		    pdata->jsxmldomcntx = NULL;
		}
	}

	return jsbSuccess;
}


#else /* JSDOM_SUPPORTED */

/* Keep the build machine happy */
int jsdnlist_dummy = 0;

#endif /* JSDOM_SUPPORTED */




