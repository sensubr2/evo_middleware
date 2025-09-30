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
*  Task/Module Name    :  JavaScript DOM Node interface
*  File Name           :  jsdnode.c
*  Author              :  Will Gibson
*
*  Description         :  JavaScript interface for the DOM Node object.
*                         Covers Element, Attribute and Text Nodes.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:02  $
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
#include "jsdnlist.h"
#include "jsdnmap.h"
#include "jsdnode.h"


static JSObject *f_jsDOMNodeProto = NULL;

static JSBool JSDOMNodeConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void JSDOMNodeFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSDOMGetNodeProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSDOMHasChildNodes(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSDOMSubstringData(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSDOMGetAttribute(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSDOMGetAttributeNode(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSDOMNodeGetElementsByTagName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);


/* Properties */
enum JSDOMNodeTinyId
{
    JSDOM_PROP_NODENAME       = -1,
    JSDOM_PROP_NODEVALUE      = -2,
    JSDOM_PROP_NODETYPE       = -3,
	JSDOM_PROP_PARENTNODE     = -4,
    JSDOM_PROP_CHILDNODES     = -5,
    JSDOM_PROP_FIRSTCHILD     = -6,
	JSDOM_PROP_LASTCHILD      = -7,
    JSDOM_PROP_PREVSIBLING    = -8,
    JSDOM_PROP_NEXTSIBLING    = -9,
	JSDOM_PROP_ATTRIBUTES     = -10,
    JSDOM_PROP_TEXTDATA       = -11,
    JSDOM_PROP_TEXTDATALENGTH = -12,
    JSDOM_PROP_ATTRIBUTENAME  = -13,
    JSDOM_PROP_ATTRIBUTEVALUE = -14,
    JSDOM_PROP_TAGNAME        = -15
};

/* Private data stored for each JS Node object */
typedef struct
{
    JSDOM_CONTEXT *jsContext;   /* JS DOM context wrapper with text buffer */
    DOM_NODE *node;             /* Underlying DOM Node object */
} JSDOM_NODE_PRIVATE;

static JSPropertySpec f_jsDOMNodeProps[] =
{
    {"nodeName",        JSDOM_PROP_NODENAME,       JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"nodeValue",       JSDOM_PROP_NODEVALUE,      JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"nodeType",        JSDOM_PROP_NODETYPE,       JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"parentNode",      JSDOM_PROP_PARENTNODE,     JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"childNodes",      JSDOM_PROP_CHILDNODES,     JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"firstChild",      JSDOM_PROP_FIRSTCHILD,     JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"lastChild",       JSDOM_PROP_LASTCHILD,      JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"previousSibling", JSDOM_PROP_PREVSIBLING,    JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"nextSibling",     JSDOM_PROP_NEXTSIBLING,    JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"attributes",      JSDOM_PROP_ATTRIBUTES,     JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"data",            JSDOM_PROP_TEXTDATA,       JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"length",          JSDOM_PROP_TEXTDATALENGTH, JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"name",            JSDOM_PROP_ATTRIBUTENAME,  JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"value",           JSDOM_PROP_ATTRIBUTEVALUE, JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {"tagName",         JSDOM_PROP_TAGNAME,        JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetNodeProperty, NULL},
    {0}
};

/* Methods */
static JSFunctionSpec f_jsDOMNodeMethods[] = {
    {"hasChildNodes",        JSDOMHasChildNodes,            0, 0, 0},
    {"substringData",        JSDOMSubstringData,            2, 0, 0},
    {"getAttribute",         JSDOMGetAttribute,             1, 0, 0},
    {"getAttributeNode",     JSDOMGetAttributeNode,         1, 0, 0},
    {"getElementsByTagName", JSDOMNodeGetElementsByTagName, 1, 0, 0},
    {0}
};

/* Class */
static JSClass f_jsDOMNodeClass =
{
    "NDSDOMNODE",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSDOMNodeFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name : InitJSDOMNodeClass
* Description   : Initialises the JS DOM Node class
*
* Parameters    : JSContext *, JSObject *
* Changes       : 
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSDOMNodeClass(JSContext *cx, JSObject *obj)
{
    f_jsDOMNodeProto = JS_InitClass(cx,
                                    obj, /* Object to create under within heirarchy */
                                    NULL,
                                    &f_jsDOMNodeClass,
                                    JSDOMNodeConstruct, /* Constructor */
                                    0,
                                    f_jsDOMNodeProps,
                                    f_jsDOMNodeMethods,
                                    NULL,
                                    NULL);
    return f_jsDOMNodeProto;
}

/*****************************************************************************
*
* Function Name : JSDOMNodeConstruct
* Description   : Constructor for the JS DOM Node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_FALSE
*
*****************************************************************************/
static JSBool JSDOMNodeConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("JS DOM Node objects cannot be created using the \"new xxx()\" construct\n");
#endif
    return JS_FALSE;
}

/*****************************************************************************
*
* Function Name : CreateJSDOMNode
* Description   : Creates a JS DOM node object
*
* Parameters    : JSContext *, JSDOM_CONTEXT *, DOM_NODE *
* Changes       :
* Returns       : JS object
*
*****************************************************************************/
JSObject *CreateJSDOMNodeObject(JSContext *cx, JSDOM_CONTEXT *jsDomCx, DOM_NODE *node)
{
    JSObject *jsNode = NULL;
    JSDOM_NODE_PRIVATE *pdata = NULL;

    /* We need an initiliased JS Node class and a DOM context */
    if (f_jsDOMNodeProto && jsDomCx)
    {
		if ( node != NULL )		/* A NULL DOM_NODE should end up being a NULL JavaScript Object */
		{
			jsNode = JS_NewObject(cx, &f_jsDOMNodeClass, f_jsDOMNodeProto, NULL);

			/* If we have successfully created the JS Node object */
			if (jsNode)
			{
				/* Allocate memory for private data */
				pdata = BROWSER_malloc(sizeof(JSDOM_NODE_PRIVATE));

				if (pdata)
				{
					pdata->jsContext = jsDomCx;
					pdata->node = node;

                    /* Increment our context wrapper reference count */
                    pdata->jsContext->refCount++;

					/* Store the private data with the Node object */
					JS_SetPrivate(cx, jsNode, pdata);
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSDOMNodeObject: pdata");
				}
			}
        }
    }
    return jsNode;
}

/*****************************************************************************
*
* Function Name : JSDOMNodeFinalizer
* Description   : Finalizer for the JS DOM Node object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : 
*
*****************************************************************************/
static void JSDOMNodeFinalizer(JSContext *cx, JSObject *obj)
{
    JSDOM_NODE_PRIVATE *pdata = JS_GetPrivate(cx, obj);

    if (pdata != NULL)
    {
        if (pdata->jsContext != NULL)
        {
            if (pdata->node != NULL)
            {
                if (APIDomReleaseNode(pdata->jsContext->context, pdata->node) != OK)
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("Failed to release DOM Node\n");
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
* Function Name : JSDOMGetNodeProperty
* Description   : Gets a property of the DOM Node object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMGetNodeProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    STATUS status = ERROR;
    JSBool jsbSuccess = JS_TRUE;
    JSDOM_NODE_PRIVATE *pdata = NULL;
    DOM_NODE_TYPE type;
    DOM_NODE *node = NULL;
    DOM_NODELIST *nodelist = NULL;
    DOM_NAMEDNODEMAP *namednodemap = NULL;
    JSObject *jsObject = NULL;
    ULONG length = 0;

    /* Initialise the return value */
    *vp = JSVAL_NULL;

    /* Check for a property ID */
    if (JSVAL_IS_INT(id))
    {
        /* Get the private data */
        pdata = JS_GetPrivate(cx, obj);

        /* We must have a context and a node */
        if (pdata && pdata->jsContext && pdata->node)
        {
            /* Get the required property */
            switch(JSVAL_TO_INT(id))
            {
                case JSDOM_PROP_NODENAME:

                    /* Get the node name */
					length = pdata->jsContext->bufferMaxLen;
                    status = APIDomNodeName(pdata->jsContext->context, pdata->node, pdata->jsContext->buffer, &length);

                    if (status == OK)
                    {
                        *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(pdata->jsContext->buffer)));
                    }
#ifdef REPORT_WARNINGS
                    else if (status == ERR_DOM_STRING_TOO_BIG)
                    {
                        Browser_ReportWarning("Node name too big for JS DOM text buffer\n");
                    }
#endif
                    break;

                case JSDOM_PROP_NODEVALUE:

                    /* If we can get the node value */
					length = pdata->jsContext->bufferMaxLen;
                    status  = APIDomNodeValue(pdata->jsContext->context, pdata->node, pdata->jsContext->buffer, &length);

                    if (status == OK)
                    {
                        *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(pdata->jsContext->buffer)));
                    }
#ifdef REPORT_WARNINGS
                    else if (status == ERR_DOM_STRING_TOO_BIG)
                    {
                        Browser_ReportWarning("Node value too big for JS DOM text buffer\n");
                    }
#endif
                    break;

                case JSDOM_PROP_NODETYPE:

                    if (APIDomNodeType(pdata->jsContext->context, pdata->node, &type) == OK)
                    {
                        *vp = INT_TO_JSVAL((int)type);
                    }
                    else
                    {
                        *vp = INT_TO_JSVAL((int)DOM_INVALID_NODE);
                    }
                    break;

                case JSDOM_PROP_PARENTNODE:

                    status = APIDomNodeParent(pdata->jsContext->context, pdata->node, &node);

                    if (status != ERR_DOM_INVALID_NODE_TYPE)
                    {
                        if (status == ERROR)
                        {
                            node = NULL;
                        }

                        jsObject = CreateJSDOMNodeObject(cx, pdata->jsContext, node);

                        if (jsObject)
                        {
                            *vp = OBJECT_TO_JSVAL(jsObject);
                        }
                    }
                    break;

                case JSDOM_PROP_CHILDNODES:

                    status = APIDomNodeChildren(pdata->jsContext->context, pdata->node, &nodelist);

                    if (status != ERR_DOM_INVALID_NODE_TYPE)
                    {
                        if (status == ERROR)
                        {
                            nodelist = NULL;
                        }

                        jsObject = CreateJSDOMNodeListObject(cx, pdata->jsContext, nodelist);

                        if (jsObject)
                        {
                            *vp = OBJECT_TO_JSVAL(jsObject);
                        }
                    }
                    break;

                case JSDOM_PROP_FIRSTCHILD:

                    status = APIDomNodeFirstChild(pdata->jsContext->context, pdata->node, &node);

                    if (status != ERR_DOM_INVALID_NODE_TYPE)
                    {
                        if (status == ERROR)
                        {
                            node = NULL;
                        }

                        jsObject = CreateJSDOMNodeObject(cx, pdata->jsContext, node);

                        if (jsObject)
                        {
                            *vp = OBJECT_TO_JSVAL(jsObject);
                        }
                    }
                    break;

                case JSDOM_PROP_LASTCHILD:

                    status = APIDomNodeLastChild(pdata->jsContext->context, pdata->node, &node);

                    if (status != ERR_DOM_INVALID_NODE_TYPE)
                    {
                        if (status == ERROR)
                        {
                            node = NULL;
                        }

                        jsObject = CreateJSDOMNodeObject(cx, pdata->jsContext, node);

                        if (jsObject)
                        {
                            *vp = OBJECT_TO_JSVAL(jsObject);
                        }
                    }
                    break;

                case JSDOM_PROP_PREVSIBLING:

                    status = APIDomNodePrevSibling(pdata->jsContext->context, pdata->node, &node);

                    if (status != ERR_DOM_INVALID_NODE_TYPE)
                    {
                        if (status == ERROR)
                        {
                            node = NULL;
                        }

                        jsObject = CreateJSDOMNodeObject(cx, pdata->jsContext, node);

                        if (jsObject)
                        {
                            *vp = OBJECT_TO_JSVAL(jsObject);
                        }
                    }
                    break;

                case JSDOM_PROP_NEXTSIBLING:

                    status = APIDomNodeNextSibling(pdata->jsContext->context, pdata->node, &node);

                    if (status != ERR_DOM_INVALID_NODE_TYPE)
                    {
                        if (status == ERROR)
                        {
                            node = NULL;
                        }

                        jsObject = CreateJSDOMNodeObject(cx, pdata->jsContext, node);

                        if (jsObject)
                        {
                            *vp = OBJECT_TO_JSVAL(jsObject);
                        }
                    }
                    break;

                case JSDOM_PROP_ATTRIBUTES:

                    status = APIDomNodeAttributes(pdata->jsContext->context, pdata->node, &namednodemap);

                    if (status != ERR_DOM_INVALID_NODE_TYPE)
                    {
                        if (status == ERROR)
                        {
                            namednodemap = NULL;
                        }

                        jsObject = CreateJSDOMNamedNodeMapObject(cx, pdata->jsContext, namednodemap);

                        if (jsObject)
                        {
                            *vp = OBJECT_TO_JSVAL(jsObject);
                        }
                    }
                    break;

                /* Text node - data */
                case JSDOM_PROP_TEXTDATA:

                    length = pdata->jsContext->bufferMaxLen;
					status = APIDomTextData(pdata->jsContext->context, pdata->node, pdata->jsContext->buffer, &length);

                    if (status == OK)
                    {
                        *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(pdata->jsContext->buffer)));
                    }
#ifdef REPORT_WARNINGS
                    else if (status == ERR_DOM_STRING_TOO_BIG)
                    {
                        Browser_ReportWarning("Text node data too big for JS DOM text buffer\n");
                    }
#endif
                    break;

                /* Text node - data length */
                case JSDOM_PROP_TEXTDATALENGTH:

                    if (APIDomTextLength(pdata->jsContext->context, pdata->node, &length) == OK)
                    {
                        *vp = INT_TO_JSVAL((int)length);
                    }
                    else
                    {
                        *vp = INT_TO_JSVAL(0);
                    }
                    break;

                /* Attribute node - name */
                case JSDOM_PROP_ATTRIBUTENAME:

					length = pdata->jsContext->bufferMaxLen;
                    status = APIDomAttributeName(pdata->jsContext->context, pdata->node, pdata->jsContext->buffer, &length);

                    if (status == OK)
                    {
                        *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(pdata->jsContext->buffer)));
                    }
#ifdef REPORT_WARNINGS
                    else if (status == ERR_DOM_STRING_TOO_BIG)
                    {
                        Browser_ReportWarning("Attribute name too big for JS DOM text buffer\n");
                    }
#endif
                    break;

                /* Attribute node - value */
                case JSDOM_PROP_ATTRIBUTEVALUE:

					length = pdata->jsContext->bufferMaxLen;
                    status = APIDomAttributeValue(pdata->jsContext->context, pdata->node, pdata->jsContext->buffer, &length);

                    if (status == OK)
                    {
                        *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(pdata->jsContext->buffer)));
                    }
#ifdef REPORT_WARNINGS
                    else if (status == ERR_DOM_STRING_TOO_BIG)
                    {
                        Browser_ReportWarning("Attribute value too big for JS DOM text buffer\n");
                    }
#endif
                    break;

                /* Element node - tag name */
                case JSDOM_PROP_TAGNAME:

					length = pdata->jsContext->bufferMaxLen;
                    status = APIDomElementTagName(pdata->jsContext->context, pdata->node, pdata->jsContext->buffer, &length);

                    if (status == OK)
                    {
                        *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(pdata->jsContext->buffer)));
                    }
#ifdef REPORT_WARNINGS
                    else if (status == ERR_DOM_STRING_TOO_BIG)
                    {
                        Browser_ReportWarning("Element tag name too big for JS DOM text buffer\n");
                    }
#endif
                    break;

                default:

                    jsbSuccess = JS_FALSE;
                    break;
            }
        }
    }

    return jsbSuccess;
}


/*****************************************************************************
*********************               Methods                *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : JSDOMHasChildNodes
* Description   : hasChildNodes() method of the node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMHasChildNodes(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    JSDOM_NODE_PRIVATE *pdata = NULL;
    BOOLEAN bHasChildren = FALSE;

    /* No arguments required */
    if (argc == 0)
    {
        /* Get the private data for this object */
        pdata = JS_GetPrivate(cx, obj);

        if (pdata && pdata->jsContext && pdata->node)
        {
            /* NOTE: bHasChildren should not be modified on failure */
            APIDomNodeHasChildren(pdata->jsContext->context, pdata->node, &bHasChildren);

            jsbSuccess = JS_TRUE;
        }
    }

    /* Always return a value */
    *rval = BOOLEAN_TO_JSVAL(bHasChildren);

    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSDOMSubstringData
* Description   : substringData() method of the text node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMSubstringData(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    STATUS status = ERROR;
    JSDOM_NODE_PRIVATE *pdata = NULL;
	ULONG length = 0;

    /* Initialise the return value */
    *rval = JSVAL_NULL;

    /* Must be passed two integer arguments */
    if ((argc == 2) && JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]))
    {
        /* Get the private data */
        pdata = JS_GetPrivate(cx, obj);

        /* If we have a JS DOM context and a node */
        if (pdata && pdata->jsContext && pdata->node)
        {
            jsint subStrLength =JSVAL_TO_INT(argv[1]) ;
            jsint subStrOffset = JSVAL_TO_INT(argv[0]) ;
			/* Setup the buffer length */
			length = pdata->jsContext->bufferMaxLen;

            /* Request the substring */
            status = APIDomTextDataSubstr(pdata->jsContext->context, pdata->node,
                (ULONG)subStrOffset, (ULONG)subStrLength, pdata->jsContext->buffer, &length);

            if (status == OK)
            {
                /* Convert the substring to a JS value */
                *rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(pdata->jsContext->buffer)));
            }
#ifdef REPORT_WARNINGS
            else if (status == ERR_DOM_STRING_TOO_BIG)
            {
                Browser_ReportWarning("Text node substring too big for JS DOM text buffer\n");
            }
#endif
            jsbSuccess = JS_TRUE;
        }
    }
    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSDOMGetAttribute
* Description   : getAttribute() method of the element node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMGetAttribute(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    STATUS status = ERROR;
    JSDOM_NODE_PRIVATE *pdata = NULL;
	ULONG length = 0;

    /* Initialise the return value */
    *rval = JSVAL_NULL;

    /* Must have a single attribute name string argument */
    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        /* Get the private data */
        pdata = JS_GetPrivate(cx, obj);

        /* If we have a JS DOM context and node */
        if (pdata && pdata->jsContext && pdata->node)
        {
			/* Setup the buffer length */
			length = pdata->jsContext->bufferMaxLen;

            /* Request the attribute value */
            status = APIDomElementAttribute(pdata->jsContext->context, pdata->node, (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0])),
                pdata->jsContext->buffer, &length);

            if (status == OK)
            {
                /* Convert the attribute value to a JS value */
                *rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)pdata->jsContext->buffer));
            }
#ifdef REPORT_WARNINGS
            else if (status == ERR_DOM_STRING_TOO_BIG)
            {
                Browser_ReportWarning("Attribute value too big for JS DOM text buffer\n");
            }
#endif
            jsbSuccess = JS_TRUE;
        }
    }

    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSDOMGetAttributeNode
* Description   : getAttributeNode() method of the element node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMGetAttributeNode(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    JSDOM_NODE_PRIVATE *pdata = NULL;
    DOM_NODE *attribute = NULL;
    JSObject *jsAttributeNode = NULL;

    /* Initialise the return value */
    *rval = JSVAL_NULL;

    /* Must have a single attribute name string argument */
    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        pdata = JS_GetPrivate(cx, obj);

        /* If we have a JS DOM context and a node */
        if (pdata && pdata->jsContext && pdata->node)
        {   
            if (APIDomElementAttributeNode(pdata->jsContext->context, pdata->node,
                (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0])), &attribute) == OK)
            {
                /* Create and return a JS Node object */
                jsAttributeNode = CreateJSDOMNodeObject(cx, pdata->jsContext, attribute);

                if (jsAttributeNode)
                {
                    *rval = OBJECT_TO_JSVAL(jsAttributeNode);
                }
            }
            jsbSuccess = JS_TRUE;
        }
    }

    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSDOMNodeGetElementsByTagName
* Description   : getAttributeNode() method of the element node object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval*
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMNodeGetElementsByTagName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    JSDOM_NODE_PRIVATE *pdata = NULL;
    DOM_NODELIST *elements = NULL;
    JSObject *jsNodelist = NULL;

    /* Initialise the return value */
    *rval = JSVAL_NULL;

    /* Must have a single tag name string argument */
    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        /* Get the private data for this object */
        pdata = JS_GetPrivate(cx, obj);

        /* If we have a JS DOM context and node */
        if (pdata && pdata->jsContext && pdata->node)
        {
            if (APIDomElementGetElementsByTagName(pdata->jsContext->context, pdata->node,
                (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0])), &elements) == OK)
            {
                jsNodelist = CreateJSDOMNodeListObject(cx, pdata->jsContext, elements);

                if (jsNodelist)
                {
                    *rval = OBJECT_TO_JSVAL(jsNodelist);
                }
            }
            jsbSuccess = JS_TRUE;
        }
    }
    return jsbSuccess;
}

#else /* JSDOM_SUPPORTED */

/* Keep the build machine happy */
int jsdnode_dummy = 0;

#endif /* JSDOM_SUPPORTED */
