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
*  File Name            	:  jsxmldomnode.c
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
#include "api_ieng.h"

#include "apiofs.h"
#include "apigui.h"
#include "frame.h"
#include "browser.h"
#include "brow_lib.h"
#include "javascr.h"
#include "page.h"


#include "contobj.h"
#include "ixml.h"
#include "api_xmldom.h"
#include "jsxmldom.h"


static JSObject *f_jsXMLDOMNodeProto = NULL;

static JSBool JSXMLDOMNodeConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void     JSXMLDOMNodeFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSXMLDOMGetNodeProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSXMLDOMHasChildNodes(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXMLDOMGetAttributeNode(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXMLDOMGetAttributeNodeValue(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXMLDOMNodeDispose(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSBool JSXMLDOMNodeGetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);


/* Properties */
enum JSXMLDOMNodeTinyId
{
	JSXMLDOM_PROP_NODENAME       = -1,
	JSXMLDOM_PROP_NODEVALUE      = -2,
	JSXMLDOM_PROP_NODETYPE       = -3,
	JSXMLDOM_PROP_PARENTNODE     = -4,
	JSXMLDOM_PROP_CHILDNODES     = -5,
	JSXMLDOM_PROP_FIRSTCHILD     = -6,
	JSXMLDOM_PROP_LASTCHILD      = -7,
	JSXMLDOM_PROP_PREVSIBLING    = -8,
	JSXMLDOM_PROP_NEXTSIBLING    = -9,
	JSXMLDOM_PROP_ATTRIBUTES     = -10
};

/* Static properties */
enum JSXMLDOMNodeStaticPropTinyId
{
	JSXMLDOMNODE_STATIC_ELEMENT       					= -1,
	JSXMLDOMNODE_STATIC_ATTRIBUTE       				= -2,
	JSXMLDOMNODE_STATIC_TEXT       					= -3,
	JSXMLDOMNODE_STATIC_CDATA_SECTION       			= -4,
	JSXMLDOMNODE_STATIC_ENTITY_REFERENCE       		= -5,
	JSXMLDOMNODE_STATIC_ENTITY       					= -6,
	JSXMLDOMNODE_STATIC_PROCESSING_INSTRUCTION	= -7,
	JSXMLDOMNODE_STATIC_COMMENT       				= -8,
	JSXMLDOMNODE_STATIC_DOCUMENT       				= -9,
	JSXMLDOMNODE_STATIC_DOCUMENT_TYPE       			= -10,
	JSXMLDOMNODE_STATIC_DOCUMENT_FRAGMENT       	= -11,
	JSXMLDOMNODE_STATIC_NOTATION       				= -12
};

/* Private data stored for each JS XML DOM Node object */
typedef struct
{
	JSXMLDomContext		*jsxmldomcntx;
	IXML_Node 			*node;
} JSXMLDOM_NODE_PRIVATE;

static JSPropertySpec f_jsXMLDOMNodeProps[] =
{
	{"nodeName",        JSXMLDOM_PROP_NODENAME,       	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeProperty, NULL},
	{"nodeValue",       	JSXMLDOM_PROP_NODEVALUE,     	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeProperty, NULL},
	{"nodeType",        	JSXMLDOM_PROP_NODETYPE,       	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeProperty, NULL},
	{"parentNode",      	JSXMLDOM_PROP_PARENTNODE,     	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeProperty, NULL},
	{"childNodes",      	JSXMLDOM_PROP_CHILDNODES,     	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeProperty, NULL},
	{"firstChild",      	JSXMLDOM_PROP_FIRSTCHILD,     	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeProperty, NULL},
	{"lastChild",       	JSXMLDOM_PROP_LASTCHILD,      	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeProperty, NULL},
	{"previousSibling", JSXMLDOM_PROP_PREVSIBLING,    	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeProperty, NULL},
	{"nextSibling",     	JSXMLDOM_PROP_NEXTSIBLING,    	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeProperty, NULL},
	{"attributes",      	JSXMLDOM_PROP_ATTRIBUTES,     	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetNodeProperty, NULL},
	{0}
};

/* Static properties */
static JSPropertySpec f_jsXMLDOMNodeStaticProperties[] = {
    {"ELEMENT_NODE",               			JSXMLDOMNODE_STATIC_ELEMENT,               			JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"ATTRIBUTE_NODE",            			JSXMLDOMNODE_STATIC_ATTRIBUTE,           			JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"TEXT_NODE",       					JSXMLDOMNODE_STATIC_TEXT,         					JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"CDATA_SECTION_NODE",            	JSXMLDOMNODE_STATIC_CDATA_SECTION, 			JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"ENTITY_REFERENCE_NODE",      		JSXMLDOMNODE_STATIC_ENTITY_REFERENCE,			JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"ENTITY_NODE",              			JSXMLDOMNODE_STATIC_ENTITY,               			JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"PROCESSING_INSTRUCTION_NODE",  JSXMLDOMNODE_STATIC_PROCESSING_INSTRUCTION,   JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"COMMENT_NODE", 					JSXMLDOMNODE_STATIC_COMMENT, 		 			JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"DOCUMENT_NODE",            			JSXMLDOMNODE_STATIC_DOCUMENT,         	 		JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"DOCUMENT_TYPE_NODE",       		JSXMLDOMNODE_STATIC_DOCUMENT_TYPE,         		JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"DOCUMENT_FRAGMENT_NODE",          JSXMLDOMNODE_STATIC_DOCUMENT_FRAGMENT,       	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {"NOTATION_NODE",       				JSXMLDOMNODE_STATIC_NOTATION,        				JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMNodeGetStaticProperty, NULL},
    {0}
};

/* Methods */
static JSFunctionSpec f_jsXMLDOMNodeMethods[] =
{
	{"hasChildNodes",        	JSXMLDOMHasChildNodes,            		0, 0, 0},
	{"getAttributeNode",     	JSXMLDOMGetAttributeNode,         		1, 0, 0},
	{"getAttribute",     		JSXMLDOMGetAttributeNodeValue,       	1, 0, 0},
	{"dispose",              	JSXMLDOMNodeDispose,         			0, 0, 0},
	{0}
};

/* Class */
static JSClass f_jsXMLDOMNodeClass =
{
	"XMLDOMNode",
	JSCLASS_HAS_PRIVATE,
	JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
	JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSXMLDOMNodeFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name : InitJSXMLDOMNodeClass
* Description   : Initialises the JS DOM Node class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSXMLDOMNodeClass(JSContext *cx, JSObject *obj)
{
	f_jsXMLDOMNodeProto = JS_InitClass(cx,
	                                obj, /* Object to create under within hierarchy */
	                                NULL,
	                                &f_jsXMLDOMNodeClass,
	                                JSXMLDOMNodeConstruct, /* Constructor */
	                                0,
	                                f_jsXMLDOMNodeProps,
	                                f_jsXMLDOMNodeMethods,
	                                f_jsXMLDOMNodeStaticProperties,
	                                NULL);
	return f_jsXMLDOMNodeProto;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMNodeConstruct
* Description   : Constructor for the JS DOM Node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_FALSE
*
*****************************************************************************/
static JSBool JSXMLDOMNodeConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef REPORT_WARNINGS
	Browser_ReportWarning("JS XML DOM Node objects cannot be created using the \"new xxx()\" construct\n");
#endif
	return JS_FALSE;
}


/*****************************************************************************
*
* Function Name : CreateJSXMLDOMNodeObject
* Description   : Creates a JS XML DOM node object
*
* Parameters    : JSContext *, JSXMLDOM_PRIVATE *, IXML_Node *
* Changes       :
* Returns       : JS object
*
*****************************************************************************/
JSObject *CreateJSXMLDOMNodeObject(JSContext *cx, JSXMLDomContext *jsXMLDomdoccntx, IXML_Node *node)
{
	JSObject *jsNode = NULL;
	JSXMLDOM_NODE_PRIVATE *pdata = NULL;

	/* JS Node class and a DOM context are already initialized*/
	if (f_jsXMLDOMNodeProto && jsXMLDomdoccntx)
	{
		if ( node != NULL )
		{
			jsNode = JS_NewObject(cx, &f_jsXMLDOMNodeClass, f_jsXMLDOMNodeProto, NULL);
			/* If we have successfully created the JS XML DOM Node object */
			if (jsNode != NULL)
			{
				pdata = BROWSER_malloc(sizeof(JSXMLDOM_NODE_PRIVATE));
				if (pdata!= NULL)
				{
					pdata->jsxmldomcntx = jsXMLDomdoccntx;
					pdata->node = node;

					/* Increment our XML Document reference count */
					pdata->jsxmldomcntx->docRefCount++;
					JS_SetPrivate(cx, jsNode, pdata);
				}
#ifdef REPORT_WARNINGS
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSXMLDOMNodeObject: pdata");
				}
#endif
			}
#ifdef REPORT_WARNINGS
			else
			{
    				Browser_ReportWarning("CreateJSXMLDOMNodeObject-> Failed to allocate XML NODE object \n");
			}
#endif
		}
#ifdef REPORT_WARNINGS
		else
		{
    			Browser_ReportWarning("CreateJSXMLDOMNodeObject-> NULL node value passed \n");
		}
#endif

	}
#ifdef REPORT_WARNINGS
	else
	{
    		Browser_ReportWarning("CreateJSXMLDOMNodeObject-> Invalid doc reference or node prototype\n");
	}
#endif
	return jsNode;
}


/*****************************************************************************
*
* Function Name : JSXMLDOMNodeFinalizer
* Description   : Finalizer for the JS DOM Node object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSXMLDOMNodeFinalizer(JSContext *cx, JSObject *obj)
{
	JSXMLDOM_NODE_PRIVATE *pdata = JS_GetPrivate(cx, obj);
	if (pdata != NULL)
	{
		if(pdata->node != NULL)
		{
		    if (pdata->jsxmldomcntx != NULL)
		    {
    			FreeJSXMLDomContextWrapper(&(pdata->jsxmldomcntx));
    			pdata->jsxmldomcntx = NULL;
    		}
		}
		BROWSER_free(pdata);
		pdata = NULL;
	}

}


/*****************************************************************************
*********************              Properties              *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : JSXMLDOMGetNodeProperty
* Description   : Gets a property of the DOM Node object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMGetNodeProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	STATUS status = ERROR;
	JSBool jsbSuccess = JS_TRUE;
	JSXMLDOM_NODE_PRIVATE *pdata = NULL;
	IXML_NODE_TYPE type;
	IXML_Node *node = NULL;
	IXML_NodeList *nodelist = NULL;
	IXML_NamedNodeMap *namednodemap = NULL;
	JSObject *jsObject = NULL;
	ULONG length = 0;
	UBYTE*	buffer = NULL;
	*vp = JSVAL_NULL;

	if (JSVAL_IS_INT(id))
	{
		pdata = JS_GetPrivate(cx, obj);
		/* We must have a context and a node */
		if (pdata && pdata->jsxmldomcntx && pdata->node)
		{
			/* Get the required property */
			switch(JSVAL_TO_INT(id))
			{
				case JSXMLDOM_PROP_NODENAME:
					buffer = BROWSER_malloc(XMLDOM_STRING_MAX_LENGTH + 2);
					if(buffer != NULL)
					{
						memset( buffer, 0 , XMLDOM_STRING_MAX_LENGTH + 2);
						length = XMLDOM_STRING_MAX_LENGTH;
						status = APIXMLDomNodeName( pdata->node, buffer, &length );
						if (status == OK)
						{
							*vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(buffer)));
						}
#ifdef REPORT_WARNINGS
						else if (status == ERR_XMLDOM_STRING_TOO_BIG)
						{
							Browser_ReportWarning("JSXMLDOMGetNodeProperty->Node name too big for JS XML DOM text buffer\n");
						}
#endif
					}
					else
					{
#ifdef REPORT_WARNINGS
						Browser_ReportWarning("JSXMLDOMGetNodeProperty->failed to allocate memory for node name \n");
#endif
					}
				break;

				case JSXMLDOM_PROP_NODEVALUE:

					buffer = BROWSER_malloc(XMLDOM_STRING_MAX_LENGTH + 2);
					if(buffer != NULL)
					{
						memset( buffer, 0 , XMLDOM_STRING_MAX_LENGTH +2);
						length = XMLDOM_STRING_MAX_LENGTH;
						status  = APIXMLDomNodeValue( pdata->node, buffer, &length );
						if (status == OK)
						{
							*vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(buffer)));
						}
#ifdef REPORT_WARNINGS
						else if (status == ERR_XMLDOM_STRING_TOO_BIG)
						{
							Browser_ReportWarning("JSXMLDOMGetNodeProperty->Node value too big for JS XML DOM text buffer\n");
						}
#endif
					}
#ifdef REPORT_WARNINGS
					else
					{
						Browser_ReportWarning("JSXMLDOMGetNodeProperty->unable to allocate memory for node value  \n");
					}
#endif
				break;

				case JSXMLDOM_PROP_NODETYPE:

					if (APIXMLDomNodeType( pdata->node, (IXML_NODE_TYPE *)&type ) == OK)
					{
						*vp = INT_TO_JSVAL((int)type);
					}
					else
					{
						*vp = INT_TO_JSVAL((int)eINVALID_NODE);
#ifdef REPORT_WARNINGS
						Browser_ReportWarning("JSXMLDOMGetNodeProperty->Node is invalid\n");
#endif
					}
				break;

				case JSXMLDOM_PROP_PARENTNODE:

					status = APIXMLDomNodeParent( pdata->node, &node );
					if (status == ERROR)
					{
						node = NULL;
					}

					jsObject = CreateJSXMLDOMNodeObject(cx, pdata->jsxmldomcntx, node);

					if (jsObject != NULL)
					{
					      *vp = OBJECT_TO_JSVAL(jsObject);
					}
#ifdef REPORT_WARNINGS
					else
					{
						Browser_ReportWarning("JSXMLDOMGetNodeProperty->Could not create java script node object \n");
					}
#endif
				break;

				case JSXMLDOM_PROP_CHILDNODES:

					status = APIXMLDomNodeChildren( pdata->node, &nodelist );

					if (status == ERROR)
					{
					 	nodelist = NULL;
					}

					jsObject = CreateJSXMLDOMNodeListObject(cx, pdata->jsxmldomcntx, nodelist);
					if (jsObject != NULL)
					{
					      *vp = OBJECT_TO_JSVAL(jsObject);
					}
#ifdef REPORT_WARNINGS
					else
					{
						Browser_ReportWarning("JSXMLDOMGetNodeProperty->Could not create java script nodelist object \n");
					}
#endif

				break;

				case JSXMLDOM_PROP_FIRSTCHILD:

					status = APIXMLDomNodeFirstChild( pdata->node, &node );

					if (status == ERROR)
					{
					 	node = NULL;
					}
					jsObject = CreateJSXMLDOMNodeObject(cx, pdata->jsxmldomcntx, node);

					if (jsObject != NULL)
					{
					 	*vp = OBJECT_TO_JSVAL(jsObject);
					}
#ifdef REPORT_WARNINGS
					else
				       {
						Browser_ReportWarning("JSXMLDOMGetNodeProperty->Could not create java script node object \n");
					}
#endif
				break;

				case JSXMLDOM_PROP_LASTCHILD:

					status = APIXMLDomNodeLastChild( pdata->node, &node );

					if (status == ERROR)
					{
					 	node = NULL;
					}
					jsObject = CreateJSXMLDOMNodeObject(cx, pdata->jsxmldomcntx, node);
					if (jsObject != NULL)
					{
					 	*vp = OBJECT_TO_JSVAL(jsObject);
					}
#ifdef REPORT_WARNINGS
					else
					{
						Browser_ReportWarning("JSXMLDOMGetNodeProperty->Could not create java script node object \n");
					}
#endif
				break;

				case JSXMLDOM_PROP_PREVSIBLING:

					status = APIXMLDomNodePrevSibling( pdata->node, &node );
					if (status == ERROR)
					{
					 	node = NULL;
					}

					jsObject = CreateJSXMLDOMNodeObject(cx, pdata->jsxmldomcntx, node);

					if (jsObject != NULL)
					{
					 	*vp = OBJECT_TO_JSVAL(jsObject);
					}
#ifdef REPORT_WARNINGS
					else
					{
						Browser_ReportWarning("JSXMLDOMGetNodeProperty->Could not create java script node object \n");
					}
#endif
				break;

				case JSXMLDOM_PROP_NEXTSIBLING:

					status = APIXMLDomNodeNextSibling( pdata->node, &node );

					if (status == ERROR)
					{
					 	node = NULL;
					}
					jsObject = CreateJSXMLDOMNodeObject(cx, pdata->jsxmldomcntx, node);
					if (jsObject != NULL)
					{
					 	*vp = OBJECT_TO_JSVAL(jsObject);
					}
#ifdef REPORT_WARNINGS
					else
					{
						Browser_ReportWarning("JSXMLDOMGetNodeProperty->Could not create java script node object \n");
					}
#endif
				break;

				case JSXMLDOM_PROP_ATTRIBUTES:

					status = APIXMLDomNodeAttributes( pdata->node, &namednodemap );
					if (status == ERROR)
					{
					 	namednodemap = NULL;
					}
					jsObject = CreateJSXMLDOMNamedNodeMapObject(cx, pdata->jsxmldomcntx, namednodemap);
					if (jsObject != NULL)
					{
					 	*vp = OBJECT_TO_JSVAL(jsObject);
					}
#ifdef REPORT_WARNINGS
					else
					{
						Browser_ReportWarning("JSXMLDOMGetNodeProperty->Could not create java script namednodemap object \n");
					}
#endif
				break;

				default:
					jsbSuccess = JS_FALSE;
#ifdef REPORT_WARNINGS
					Browser_ReportWarning("JSXMLDOMGetNodeProperty->Invalid property \n");
#endif
			}

			if(buffer != NULL)
			{
				BROWSER_free(buffer);
				buffer = NULL;
			}
		}
#ifdef REPORT_WARNINGS
		else
		{
			Browser_ReportWarning("JSXMLDOMGetNodeProperty-> private data/one of its elements are NULL \n");
		}
#endif

	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("JSXMLDOMGetNodeProperty-> SWITCH CASE IS NOT INT \n");
	}
#endif

	return jsbSuccess;
}


/*****************************************************************************
*
* Function Name :   JSXMLDOMNodeGetStaticProperty
* Description   :   Called when the application wants to read the static variable of XMLDOM node object.
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                 IN:  obj - Pointer to JavaScript ApplicationManager object
*                 IN:  id  - id of the property to be set
*                 OUT: vp  - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSXMLDOMNodeGetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    jsint slot;
    *vp = JSVAL_NULL;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSXMLDOMNodeGetStaticProperty \n");
#endif

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch (slot)
        {
            case JSXMLDOMNODE_STATIC_ELEMENT:
                *vp = INT_TO_JSVAL(eELEMENT_NODE);
                break;

            case JSXMLDOMNODE_STATIC_ATTRIBUTE:
                *vp = INT_TO_JSVAL(eATTRIBUTE_NODE);
                break;

            case JSXMLDOMNODE_STATIC_TEXT:
                *vp = INT_TO_JSVAL(eTEXT_NODE);
                break;

            case JSXMLDOMNODE_STATIC_CDATA_SECTION:
                *vp = INT_TO_JSVAL(eCDATA_SECTION_NODE);
                break;

            case JSXMLDOMNODE_STATIC_ENTITY_REFERENCE:
                *vp = INT_TO_JSVAL(eENTITY_REFERENCE_NODE);
                break;

            case JSXMLDOMNODE_STATIC_ENTITY:
                *vp = INT_TO_JSVAL(eENTITY_NODE);
                break;

            case JSXMLDOMNODE_STATIC_PROCESSING_INSTRUCTION:
                *vp = INT_TO_JSVAL(ePROCESSING_INSTRUCTION_NODE);
                break;

            case JSXMLDOMNODE_STATIC_COMMENT:
                *vp = INT_TO_JSVAL(eCOMMENT_NODE);
                break;

            case JSXMLDOMNODE_STATIC_DOCUMENT:
                *vp = INT_TO_JSVAL(eDOCUMENT_NODE);
                break;

            case JSXMLDOMNODE_STATIC_DOCUMENT_TYPE:
                *vp = INT_TO_JSVAL(eDOCUMENT_TYPE_NODE);
                break;

            case JSXMLDOMNODE_STATIC_DOCUMENT_FRAGMENT:
                *vp = INT_TO_JSVAL(eDOCUMENT_FRAGMENT_NODE);
                break;

            case JSXMLDOMNODE_STATIC_NOTATION:
                *vp = INT_TO_JSVAL(eNOTATION_NODE);
                break;

            default:
                *vp = JSVAL_VOID;
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("JSXMLDOMNodeGetStaticProperty: invalid static property");
#endif

                break;
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
    }

    return jsbRetVal;
}



/*****************************************************************************
*********************               Methods                *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : JSXMLDOMHasChildNodes
* Description   : hasChildNodes() method of the node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMHasChildNodes(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSXMLDOM_NODE_PRIVATE *pdata = NULL;
	BOOLEAN bHasChildren = FALSE;

	/* No arguments required */
	if (argc == 0)
	{
		/* Get the private data for this object */
		pdata = JS_GetPrivate(cx, obj);

		if((pdata!=NULL) && (pdata->jsxmldomcntx != NULL)&& (pdata->node != NULL))
		{
			/* NOTE: bHasChildren should not be modified on failure */
			APIXMLDomNodeHasChildren( pdata->node, &bHasChildren);
			jsbSuccess = JS_TRUE;
		}
	}

	/* Always return a value */
	*rval = BOOLEAN_TO_JSVAL(bHasChildren);

	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMGetAttributeNode
* Description   : getAttributeNode() method of the element node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMGetAttributeNode(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSXMLDOM_NODE_PRIVATE *pdata = NULL;
	IXML_Node *attribute = NULL;
	JSObject *jsAttributeNode = NULL;

	*rval = JSVAL_NULL;
	if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
	{
		pdata = JS_GetPrivate(cx, obj);
		if((pdata!=NULL) && (pdata->jsxmldomcntx != NULL)&& (pdata->node != NULL))
		{
			if (APIXMLDomElementAttributeNode( pdata->node, (const UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0])), &attribute ) == OK)
			{

				jsAttributeNode = CreateJSXMLDOMNodeObject(cx, pdata->jsxmldomcntx, attribute);
				if (jsAttributeNode)
				{
				 	*rval = OBJECT_TO_JSVAL(jsAttributeNode);
				}
			}
			jsbSuccess = JS_TRUE;
		}
	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("JSXMLDOMGetNodeProperty-> Invalid arguments  \n");
	}
#endif


	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMGetAttributeNodeValue
* Description   : getAttribute() method of the element node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMGetAttributeNodeValue(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSXMLDOM_NODE_PRIVATE *pdata = NULL;
	IXML_Node *attribute = NULL;

	*rval = JSVAL_NULL;
	if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
	{
		pdata = JS_GetPrivate(cx, obj);
		if((pdata!=NULL) && (pdata->jsxmldomcntx != NULL)&& (pdata->node != NULL))
		{
			if (APIXMLDomElementAttributeNode( pdata->node, (const UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0])), &attribute ) == OK)
			{
				*rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(attribute->nodeValue)));
			}
#ifdef REPORT_WARNINGS
			else
			{
				Browser_ReportWarning("JSXMLDOMGetNodeProperty-> no such attribute node exists/failed to get attribute node \n");
			}
#endif
			jsbSuccess = JS_TRUE;
		}
	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("JSXMLDOMGetNodeProperty-> Invalid arguments  \n");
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
static JSBool JSXMLDOMNodeDispose(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_TRUE;
	JSXMLDOM_NODE_PRIVATE *pdata = JS_GetPrivate(cx, obj);
	if (pdata != NULL)
	{
		if (pdata->jsxmldomcntx != NULL)
		{
			FreeJSXMLDomContextWrapper(&(pdata->jsxmldomcntx));
			pdata->jsxmldomcntx = NULL;
		}
		pdata->node = NULL;
	}

	return jsbSuccess;
}

#else /* FEATURE_XMLDOM_PARSER */

/* Keep the build machine happy */
int jsdnode_dummy = 0;

#endif /* FEATURE_XMLDOM_PARSER */

