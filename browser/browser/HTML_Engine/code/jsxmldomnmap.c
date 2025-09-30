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
*  File Name            	:  jsxmldomnmap.c
*  Author				:  Vinay M
*
*  Description			:  This module implements the Javascript XML DOM NODE object.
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

#include "jsapi.h"
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "api_ieng.h"
#include "frame.h"
#include "browser.h"
#include "brow_lib.h"
#include "javascr.h"

#include "contobj.h"
#include "ixml.h"
#include "api_xmldom.h"
#include "jsxmldom.h"



static JSObject *f_jsXMLDOMNamedNodeMapProto = NULL;

static JSBool JSXMLDOMNamedNodeMapConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void     JSXMLDOMNamedNodeMapFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSXMLDOMGetNamedNodeMapLength(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSXMLDOMNamedNodeMapNamedItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXMLDOMNamedNodeMapIndexedItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXMLDOMNamedNodeMapDispose(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

/* Properties */
enum JSDOMNodeTinyId
{
	JSXMLDOM_PROP_NAMEDNODEMAPLENGTH = -1
};

typedef struct
{
	JSXMLDomContext 		*jsxmldomcntx;
	IXML_NamedNodeMap 		*namednodemap;
} JSXMLDOM_NAMEDNODEMAP_PRIVATE;


static JSPropertySpec f_jsXMLDOMNamedNodeMapProps[] =
{
	{"length", JSXMLDOM_PROP_NAMEDNODEMAPLENGTH, JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNamedNodeMapLength, NULL},
	{0}
};

/* Methods */
static JSFunctionSpec f_jsXMLDOMNamedNodeMapMethods[] =
{
	{"getNamedItem", 		JSXMLDOMNamedNodeMapNamedItem,   1, 0, 0},
	{"item",         			JSXMLDOMNamedNodeMapIndexedItem, 1, 0, 0},
	{"dispose",         	JSXMLDOMNamedNodeMapDispose, 0, 0, 0},
	{0}
};

/* Class */
static JSClass f_jsXMLDOMNamedNodeMapClass =
{
	"XMLDOMNamedNodeMap",
	JSCLASS_HAS_PRIVATE,
	JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
	JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSXMLDOMNamedNodeMapFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name : InitJSXMLDOMNamedNodeMapClass
* Description   : Initialises the JS XMLDOM Named Node Map class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSXMLDOMNamedNodeMapClass(JSContext *cx, JSObject *obj)
{
	f_jsXMLDOMNamedNodeMapProto = JS_InitClass(cx,
	                                        obj,
	                                        NULL,
	                                        &f_jsXMLDOMNamedNodeMapClass,
	                                        JSXMLDOMNamedNodeMapConstruct,
	                                        0,
	                                        f_jsXMLDOMNamedNodeMapProps,
	                                        f_jsXMLDOMNamedNodeMapMethods,
	                                        NULL,
	                                        NULL);
	return f_jsXMLDOMNamedNodeMapProto;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMNamedNodeMapConstruct
* Description   : Constructor for the JS DOM NamedNodeMap object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_FALSE
*
*****************************************************************************/
static JSBool JSXMLDOMNamedNodeMapConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef REPORT_WARNINGS
	Browser_ReportWarning("JS XML DOM NamedNodeMap objects cannot be created using the \"new xxx()\" construct\n");
#endif
	return JS_FALSE;
}

/*****************************************************************************
*
* Function Name : CreateJSXMLDOMNamedNodeMap
* Description   : Creates a JS XMLDOM Named Node Map object
*
* Parameters    : JSContext *, JSXMLDOM_PRIVATE *, IXML_NamedNodeMap *
* Changes       :
* Returns       : JS Object
*
*****************************************************************************/
JSObject *CreateJSXMLDOMNamedNodeMapObject(JSContext *cx, JSXMLDomContext *jsXMLDomdoccntx, IXML_NamedNodeMap *namednodemap)
{
	JSObject *jsNodemap = NULL;
	JSXMLDOM_NAMEDNODEMAP_PRIVATE *pdata = NULL;

	/* We need an initiliased JS Nodelist class and a DOM context */
	if ((f_jsXMLDOMNamedNodeMapProto !=NULL)&& (jsXMLDomdoccntx != NULL))
	{
		jsNodemap = JS_NewObject(cx, &f_jsXMLDOMNamedNodeMapClass, f_jsXMLDOMNamedNodeMapProto, NULL);
		if (jsNodemap != NULL)
		{
			pdata = BROWSER_malloc(sizeof(JSXMLDOM_NAMEDNODEMAP_PRIVATE));
			if (pdata != NULL)
			{
				pdata->jsxmldomcntx = jsXMLDomdoccntx;
				pdata->namednodemap = namednodemap;
				pdata->jsxmldomcntx->docRefCount++;
				JS_SetPrivate(cx, jsNodemap, pdata);
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSXMLDOMNamedNodeMapObject: pdata");
			}
		}
#ifdef REPORT_WARNINGS
		else
		{
    			Browser_ReportWarning("CreateJSXMLDOMNamedNodeMapObject-> failed to create node map object\n");
		}
#endif
	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("CreateJSXMLDOMNamedNodeMapObject-> node map initialization or doc ref is NULL\n");
	}
#endif

	return jsNodemap;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMNamedNodeMapFinalizer
* Description   : Finalizer for the JS DOM Named Node Map object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSXMLDOMNamedNodeMapFinalizer(JSContext *cx, JSObject *obj)
{
	JSXMLDOM_NAMEDNODEMAP_PRIVATE *pdata = JS_GetPrivate(cx, obj);
	if (pdata != NULL)
	{
		if (pdata->jsxmldomcntx != NULL)
		{
			if (pdata->namednodemap != NULL)
			{
				if (APIXMLDomReleaseNamedNodeMap(pdata->namednodemap) == OK)
				{
					pdata->namednodemap = NULL;
				}
#ifdef REPORT_WARNINGS
				else
				{
					Browser_ReportWarning("JSXMLDOMNamedNodeMapFinalizer-> Failed to release DOM NamedNodeMap\n");
				}
#endif

				FreeJSXMLDomContextWrapper(&(pdata->jsxmldomcntx));
			}
		}
#ifdef REPORT_WARNINGS
		else
		{
			Browser_ReportWarning("JSXMLDOMNamedNodeMapFinalizer-> xml doc reference is NULL\n");
		}
#endif

		BROWSER_free(pdata);
		pdata = NULL;
	}

}


/*****************************************************************************
*********************              Properties              *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : JSXMLDOMGetNamedNodeMapLength
* Description   : Gets the length property of the namednodemap object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMGetNamedNodeMapLength(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	JSBool jsbSuccess = JS_FALSE;
	JSXMLDOM_NAMEDNODEMAP_PRIVATE *pdata = NULL;
	ULONG length = 0;

	/* Get the private data */
	pdata = JS_GetPrivate(cx, obj);

	if ((pdata!=NULL) && (pdata->jsxmldomcntx !=NULL)&& (pdata->namednodemap != NULL))
	{
		APIXMLDomNamedNodeMapLength( pdata->namednodemap, &length );
		jsbSuccess = JS_TRUE;
	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("JSXMLDOMGetNamedNodeMapLength-> private data or some of its members are NULL\n");
	}
#endif

	*vp = INT_TO_JSVAL((int)length);

	return jsbSuccess;
}


/*****************************************************************************
*********************               Methods                *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : JSXMLDOMNamedNodeMapNamedItem
* Description   : getNamedItem() method of the namednodemap object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMNamedNodeMapNamedItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSXMLDOM_NAMEDNODEMAP_PRIVATE *pdata = NULL;
	IXML_Node *namednode = NULL;
	JSObject *jsNamedNode = NULL;

	*rval = JSVAL_NULL;

	if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
	{
		pdata = JS_GetPrivate(cx, obj);

		if((pdata!=NULL) && (pdata->jsxmldomcntx !=NULL)&& (pdata->namednodemap != NULL))
		{
			if (APIXMLDomNamedNodeMapNamedItem(pdata->namednodemap,
			(UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0])), &namednode) == OK)
			{
				/* Create and return the JS XML DOM Node object */
				jsNamedNode = CreateJSXMLDOMNodeObject(cx, pdata->jsxmldomcntx, namednode);

				if (jsNamedNode)
				{
					*rval = OBJECT_TO_JSVAL(jsNamedNode);
				}
#ifdef REPORT_WARNINGS
				else
				{
					Browser_ReportWarning("JSXMLDOMNamedNodeMapNamedItem-> failed to get the node \n");
				}
#endif

			}
			jsbSuccess = JS_TRUE;
		}
#ifdef REPORT_WARNINGS
		else
		{
			Browser_ReportWarning("JSXMLDOMNamedNodeMapNamedItem-> private data or some of its members are NULL \n");
		}
#endif

	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("JSXMLDOMNamedNodeMapNamedItem-> Invalid arguments passed \n");
	}
#endif

	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMNamedNodeMapIndexedItem
* Description   : item() method of the namednodemap object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMNamedNodeMapIndexedItem(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSXMLDOM_NAMEDNODEMAP_PRIVATE *pdata = NULL;
	IXML_Node *node = NULL;
	JSObject *jsNode = NULL;

	*rval = JSVAL_NULL;

	if ((argc == 1) && JSVAL_IS_INT(argv[0]))
	{
		pdata = JS_GetPrivate(cx, obj);
		if ((pdata!=NULL) && (pdata->jsxmldomcntx !=NULL)&& (pdata->namednodemap != NULL))
		{
			jsint XMLdomIndex = JSVAL_TO_INT(argv[0]);
			if (APIXMLDomNamedNodeMapItem(pdata->namednodemap,(ULONG) XMLdomIndex, &node) != OK)
			{
				node = NULL;
			}
			jsNode = CreateJSXMLDOMNodeObject(cx, pdata->jsxmldomcntx, node);
			if (jsNode)
			{
				*rval = OBJECT_TO_JSVAL(jsNode);
			}
#ifdef REPORT_WARNINGS
			else
			{
				Browser_ReportWarning("JSXMLDOMNamedNodeMapIndexedItem-> failed to get the node  \n");
			}
#endif
			jsbSuccess = JS_TRUE;
		}
#ifdef REPORT_WARNINGS
		else
		{
			Browser_ReportWarning("JSXMLDOMNamedNodeMapIndexedItem-> private data or some of its members are NULL \n");
		}
#endif
	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("JSXMLDOMNamedNodeMapIndexedItem-> Invalid arguments passed \n");
	}
#endif

	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMNamedNodeMapDispose
* Description   : JSXMLDOMNamedNodeMapDispose() method of the element node map object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXMLDOMNamedNodeMapDispose(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_TRUE;
	JSXMLDOM_NAMEDNODEMAP_PRIVATE *pdata = JS_GetPrivate(cx, obj);
	if (pdata != NULL)
	{

		if (pdata->namednodemap != NULL)
		{
			if (APIXMLDomReleaseNamedNodeMap(pdata->namednodemap) == OK)
			{
				pdata->namednodemap = NULL;
			}
#ifdef REPORT_WARNINGS
			else
			{
				Browser_ReportWarning("JSXMLDOMNamedNodeMapFinalizer-> Failed to release DOM NamedNodeMap\n");
			}
#endif
		}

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
int jsdnmap_dummy = 0;

#endif /* JSDOM_SUPPORTED */

