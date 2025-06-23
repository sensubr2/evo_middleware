/*****************************************************************************
*  Copyright (c) 2007  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XML DOM
*  Task/Module Name    :  XML DOM
*  File Name           :  api_xmldom.h
*  Author              :  Mazahir Andaleeb
*
*  Description         :  xmldom related interfaces and error codes.
*
******************************************************************************
*
*
******************************************************************************/
#ifndef _API_XMLDOM_H_
#define _API_XMLDOM_H_

#ifdef FEATURE_XMLDOM_PARSER

typedef enum
{
	ERR_XMLDOM_DATA_NOT_AVAILABLE = 3000,
	ERR_XMLDOM_STRING_TOO_BIG,
	ERR_XMLDOM_BAD_CONTEXT
} XMLDOM_ERRORCODE;

extern STATUS APIXMLDomLoadData( IXML_Document **doc, UBYTE *srcURL );
extern STATUS APIXMLDomUnLoadData( IXML_Document *doc );
extern STATUS APIXMLDomDocumentElement( IXML_Document* doc, IXML_Node **docElement );
extern STATUS APIXMLDomGetElementByTagName( IXML_Document *doc, const UBYTE *tagId, IXML_NodeList **nodeList );
extern STATUS APIXMLDomMemoryUsage( IXML_Document *doc, ULONG *memInternals);
extern STATUS APIXMLDomNodeName( IXML_Node * node, UBYTE *buffer, ULONG *bufferMaxLen );
extern STATUS APIXMLDomNodeValue( IXML_Node * node, UBYTE *buffer, ULONG *bufferMaxLen );
extern STATUS APIXMLDomNodeNextSibling( IXML_Node * node, IXML_Node **next );
extern STATUS APIXMLDomTextLength( IXML_Node * node, ULONG *length );
extern STATUS APIXMLDomNodeLastChild( IXML_Node * node, IXML_Node ** lastChild );
extern STATUS APIXMLDomNodeFirstChild( IXML_Node * node, IXML_Node ** firstChild );
extern STATUS APIXMLDomNodeChildren( IXML_Node * node, IXML_NodeList** nodeList );
extern STATUS APIXMLDomNodeAttributes( IXML_Node * node, IXML_NamedNodeMap** nodeMap );
extern STATUS APIXMLDomNodeType( IXML_Node * node, IXML_NODE_TYPE *type );
extern STATUS APIXMLDomNodeParent( IXML_Node * node, IXML_Node ** sibling );
extern STATUS APIXMLDomNodePrevSibling( IXML_Node * node, IXML_Node ** sibling );
extern STATUS APIXMLDomNodeHasChildren( IXML_Node * node, BOOLEAN *bHasChildren );
extern STATUS APIXMLDomNodeListItem( IXML_NodeList * nList, ULONG item_index, IXML_Node**item );
extern STATUS APIXMLDomNodeListLength( IXML_NodeList* nList, ULONG *length );
extern STATUS APIXMLDomReleaseNodeList( IXML_NodeList* nList );
extern STATUS APIXMLDomNamedNodeMapLength( IXML_NamedNodeMap* nnMap, ULONG *length );
extern STATUS APIXMLDomNamedNodeMapNamedItem( IXML_NamedNodeMap* nnMap, const UBYTE *name, IXML_Node**item );
extern STATUS APIXMLDomNamedNodeMapItem( IXML_NamedNodeMap* nnMap, ULONG item_index, IXML_Node**item );
extern STATUS APIXMLDomReleaseNamedNodeMap( IXML_NamedNodeMap* nnMap );
extern STATUS APIXMLDomElementAttributeNode( IXML_Node * node, const UBYTE *att_name, IXML_Node ** result );

#endif      /* FEATURE_XMLDOM_PARSER */

#endif
