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
*  File Name            	:  jsxmldom.h
*  Author				:  Vinay M
*  Description			:  This module implements the Javascript XML DOM NODE object.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifdef FEATURE_XMLDOM_PARSER

#ifndef _JSDOM_H
#define _JSDOM_H



typedef enum
{
	FILE_ACQUIRED = 0,
	FILE_NOT_ACQUIRED,
	FILE_LOADING_FAILED
}FILE_ACQUIRE_STATUS;

typedef struct _JSXMLDomContext
{
	IXML_Document *docRef;
	int docRefCount;
}JSXMLDomContext;

typedef struct jsxmldom_private
{
	JSXMLDomContext			*jsxmldomcntx;
	CONTENT_OBJ     			*content_obj;
	JSObject					*onloadobj;
	FRAME					*onloadFrame;
	int             				XML_load_status;
} JSXMLDOM_PRIVATE;

/* Maximum size of a XMLDOM string */
#define 	 XMLDOM_STRING_MAX_LENGTH (4096)


JSObject *CreateJSXMLDOMNodeListObject(JSContext *cx, JSXMLDomContext *jsXMLDomCx, IXML_NodeList *nodelist);
JSObject *CreateJSXMLDOMNamedNodeMapObject(JSContext *cx, JSXMLDomContext *jsXMLDomCx, IXML_NamedNodeMap *namednodemap);
JSObject *CreateJSXMLDOMNodeObject(JSContext *cx, JSXMLDomContext *jsXMLDomCx, IXML_Node *node);
 STATUS FreeJSXMLDomContextWrapper(JSXMLDomContext **wrapper);

#endif

#endif /* FEATURE_XMLDOM_PARSER */

