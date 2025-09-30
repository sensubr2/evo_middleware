///////////////////////////////////////////////////////////////////////////
//
// Copyright (c) 2000-2003 Intel Corporation 
// All rights reserved. 
//
// Redistribution and use in source and binary forms, with or without 
// modification, are permitted provided that the following conditions are met: 
//
// * Redistributions of source code must retain the above copyright notice, 
// this list of conditions and the following disclaimer. 
// * Redistributions in binary form must reproduce the above copyright notice, 
// this list of conditions and the following disclaimer in the documentation 
// and/or other materials provided with the distribution. 
// * Neither name of Intel Corporation nor the names of its contributors 
// may be used to endorse or promote products derived from this software 
// without specific prior written permission.
// 
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS 
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT 
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR 
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL INTEL OR 
// CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, 
// EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, 
// PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR 
// PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY 
// OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
// NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS 
// SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//
///////////////////////////////////////////////////////////////////////////

/**
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 */

#ifndef _IXML_H_
#define _IXML_H_

#include "systemutil_xml_private.h" /* CQ983184 */

#ifdef __cplusplus
extern "C" {
#endif

#ifdef WIN32_OLD
 #ifndef UPNP_STATIC_LIB
  #ifdef LIBUPNP_EXPORTS
  /* set up declspec for dll export to make functions visible to library users */
   #define EXPORT_SPEC __declspec(dllexport)
  #else
   #define EXPORT_SPEC __declspec(dllimport)
  #endif
 #else
  #define EXPORT_SPEC
 #endif
#else
 #define EXPORT_SPEC
#endif

#ifndef IN
#define IN
#endif

#ifndef OUT
#define OUT
#endif

#ifndef INOUT
#define INOUT
#endif


#define DOCUMENTNODENAME    "#document"
#define TEXTNODENAME        "#text"
#define CDATANODENAME       "#cdata-section"

/*================================================================
*
*   DOM data structures
*
*
*=================================================================*/
typedef struct _SYSTEMUTIL_XML_Node IXML_Node;
typedef struct _SYSTEMUTIL_XML_Document IXML_Document;
typedef struct _SYSTEMUTIL_XML_CDATASection IXML_CDATASection;
typedef struct _SYSTEMUTIL_XML_Element IXML_Element;
typedef struct _SYSTEMUTIL_XML_Attr IXML_Attr;
typedef struct _SYSTEMUTIL_XML_Text IXML_Text;
typedef struct _SYSTEMUTIL_XML_NodeList IXML_NodeList;
typedef struct _SYSTEMUTIL_XML_NamedNodeMap IXML_NamedNodeMap;


/*================================================================
 * 
 *     Public functions 
 * 
 ================================================================*/

DOMString
ixmlPrintDocument(IXML_Document *doc);

DOMString
ixmlPrintNode( IN IXML_Node * node );

DOMString
ixmlDocumenttoString(IXML_Document *doc,
                     SYSTEMUTIL_CTX_Context ctx);

DOMString
ixmlNodetoString( IN IXML_Node * node,
                  SYSTEMUTIL_CTX_Context ctx );

void
ixmlRelaxParser(char errorChar);

IXML_Document *
ixmlParseBuffer( IN const char *buffer,
                 SYSTEMUTIL_CTX_Context ctx);

int
ixmlParseBufferEx( IN const char *buffer,
                   IXML_Document ** retDoc,
                   SYSTEMUTIL_CTX_Context ctx);

IXML_Document *
ixmlLoadDocument( IN const char *xmlFile,
                  SYSTEMUTIL_CTX_Context ctx);

int
ixmlLoadDocumentEx( IN const char *xmlFile,
                    IXML_Document ** doc,
                    SYSTEMUTIL_CTX_Context ctx);

DOMString
ixmlCloneDOMString( IN const DOMString src,
                    SYSTEMUTIL_CTX_Context ctx );

void
ixmlFreeDOMString( IN DOMString buf,
                   SYSTEMUTIL_CTX_Context ctx );

void
ixmlAttr_free( IN IXML_Attr * attr );

/*
 * Alternative API using a fixed buffer
 */

int
ixmlDocumentToStringFixedBuffer(IXML_Document* doc,
        void* buffer, int buffer_length);

int
ixmlNodeToStringFixedBuffer(IXML_Node* node,
        void* buffer, int buffer_length);


/* ************************************ Attr.c ************************************ */
void
ixmlAttr_free( IN IXML_Attr * attr );
/* ******************************************************************************** */

/* *********************************** document.c ************************************ */
void
ixmlDocument_init( IN IXML_Document * doc,
                   SYSTEMUTIL_CTX_Context ctx );

IXML_Document *
ixmlDocument_createDocument( SYSTEMUTIL_CTX_Context ctx );

int
ixmlDocument_createDocumentEx( OUT IXML_Document ** rtDoc,
                               SYSTEMUTIL_CTX_Context ctx );

IXML_Element *
ixmlDocument_createElement( IN IXML_Document * doc,
                            IN const DOMString tagName );

int
ixmlDocument_createElementEx( IN IXML_Document * doc,
                              IN const DOMString tagName,
                              OUT IXML_Element ** rtElement );

IXML_Node *
ixmlDocument_createTextNode( IN IXML_Document * doc,
                             IN const char *data );

int
ixmlDocument_createTextNodeEx( IN IXML_Document * doc,
                               IN const char *data,
                               OUT IXML_Node ** textNode );

IXML_CDATASection *
ixmlDocument_createCDATASection( IN IXML_Document * doc,
                                 IN const DOMString data );

int
ixmlDocument_createCDATASectionEx( IN IXML_Document * doc,
                                   IN const DOMString data,
                                   OUT IXML_CDATASection ** rtCD );

IXML_Attr *
ixmlDocument_createAttribute( IN IXML_Document * doc,
                              IN const char *name );

int
ixmlDocument_createAttributeEx( IN IXML_Document * doc,
                                IN const char *name,
                                OUT IXML_Attr ** rtAttr );

IXML_NodeList *
ixmlDocument_getElementsByTagName( IN IXML_Document * doc,
                                   IN const char *tagName );

IXML_Element *
ixmlDocument_createElementNS( IN IXML_Document * doc,
                              IN const DOMString namespaceURI,
                              IN const DOMString qualifiedName );

int
ixmlDocument_createElementNSEx( IN IXML_Document * doc,
                                IN const DOMString namespaceURI,
                                IN const DOMString qualifiedName,
                                OUT IXML_Element ** rtElement );

IXML_Attr *
ixmlDocument_createAttributeNS( IN IXML_Document * doc,
                                IN const DOMString namespaceURI,
                                IN const DOMString qualifiedName );

int
ixmlDocument_createAttributeNSEx( IN IXML_Document * doc,
                                  IN const DOMString namespaceURI,
                                  IN const DOMString qualifiedName,
                                  OUT IXML_Attr ** rtAttr );

IXML_NodeList *
ixmlDocument_getElementsByTagNameNS( IN IXML_Document * doc,
                                     IN const DOMString namespaceURI,
                                     IN const DOMString localName );

IXML_Element *
ixmlDocument_getElementById( IN IXML_Document * doc,
                             IN const DOMString tagName );

void
ixmlDocument_free( IN IXML_Document * doc );

void
ixmlDocument_setOwnerDocument( IN IXML_Document * doc,
                               IN IXML_Node * nodeptr );
int
ixmlDocument_importNode( IN IXML_Document * doc,
                         IN IXML_Node * importNode,
                         IN BOOL deep,
                         OUT IXML_Node ** rtNode );
/* *********************************************************************************** */

/* ************************************ element.c ********************************** */

void
ixmlElement_init( IN IXML_Element * element,
                  SYSTEMUTIL_CTX_Context ctx );

const DOMString
ixmlElement_getTagName( IN IXML_Element * element );

const DOMString
ixmlElement_getAttribute( IN IXML_Element * element,
                          IN const DOMString name );

int
ixmlElement_setAttribute( IN IXML_Element * element,
                          IN const char *name,
                          IN const char *value );

int
ixmlElement_removeAttribute( IN IXML_Element * element,
                             IN const char *name );

IXML_Attr *
ixmlElement_getAttributeNode( IN IXML_Element * element,
                              IN const char *name );

int
ixmlElement_setAttributeNode( IN IXML_Element * element,
                              IN IXML_Attr * newAttr,
                              OUT IXML_Attr ** rtAttr );
IXML_Node *
ixmlElement_findAttributeNode( IN IXML_Element * element,
                               IN IXML_Attr * oldAttr );
int
ixmlElement_removeAttributeNode( IN IXML_Element * element,
                                 IN IXML_Attr * oldAttr,
                                 OUT IXML_Attr ** rtAttr );

IXML_NodeList *
ixmlElement_getElementsByTagName( IN IXML_Element * element,
                                  IN const char *tagName );

const DOMString
ixmlElement_getAttributeNS( IN IXML_Element * element,
                            IN const DOMString namespaceURI,
                            IN const DOMString localName );

int
ixmlElement_setAttributeNS( IN IXML_Element * element,
                            IN const DOMString namespaceURI,
                            IN const DOMString qualifiedName,
                            IN const DOMString value );

int
ixmlElement_removeAttributeNS( IN IXML_Element * element,
                               IN const DOMString namespaceURI,
                               IN const DOMString localName );

IXML_Attr *
ixmlElement_getAttributeNodeNS( IN IXML_Element * element,
                                IN const DOMString namespaceURI,
                                IN const DOMString localName );

int
ixmlElement_setAttributeNodeNS( IN IXML_Element * element,
                                IN IXML_Attr * newAttr,
                                OUT IXML_Attr ** rtAttr );

IXML_NodeList *
ixmlElement_getElementsByTagNameNS( IN IXML_Element * element,
                                    IN const DOMString namespaceURI,
                                    IN const DOMString localName );

BOOL
ixmlElement_hasAttribute( IN IXML_Element * element,
                          IN const DOMString name );

BOOL
ixmlElement_hasAttributeNS( IN IXML_Element * element,
                            IN const DOMString namespaceURI,
                            IN const DOMString localName );

void
ixmlElement_free( IN IXML_Element * element );
/* *********************************************************************************** */

/* ************************************ namedNodeMap.c ******************************* */

unsigned long
ixmlNamedNodeMap_getLength( IN IXML_NamedNodeMap * nnMap );

IXML_Node *
ixmlNamedNodeMap_getNamedItem( IN IXML_NamedNodeMap * nnMap,
                               IN const char *name );

IXML_Node *
ixmlNamedNodeMap_item( IN IXML_NamedNodeMap * nnMap,
                       IN unsigned long index );


/* NOT IMPLEMENTED */

IXML_Node * ixmlNamedNodeMap_setNamedItem(IXML_NamedNodeMap *nnMap,IXML_Node *arg);

IXML_Node * ixmlNamedNodeMap_removeNamedItem(IXML_NamedNodeMap *nnMap,const DOMString name);

IXML_Node * ixmlNamedNodeMap_getNamedItemNS(IXML_NamedNodeMap *nnMap,
                                                        const DOMString *namespaceURI,
                                                        const DOMString localName);

IXML_Node * ixmlNamedNodeMap_setNamedItemNS(IXML_NamedNodeMap *nnMap,
                                                        IXML_Node *arg);

IXML_Node * ixmlNamedNodeMap_removeNamedItemNS(IXML_NamedNodeMap *nnMap,
                                                           const DOMString namespaceURI,
                                                           const DOMString localName);

void ixmlNamedNodeMap_free( IXML_NamedNodeMap * nnMap );

unsigned long
ixmlNamedNodeMap_getItemNumber( IN IXML_NamedNodeMap * nnMap,
                                IN const char *name );

/* *********************************************************************************** */

/* ****************************************** node.c ****************************** */
const DOMString
ixmlNode_getNodeName( IN IXML_Node * nodeptr );

const DOMString
ixmlNode_getNodeValue( IN IXML_Node * nodeptr );

int
ixmlNode_setNodeValue( IN IXML_Node * nodeptr,
                       IN const char *newNodeValue );

unsigned short
ixmlNode_getNodeType( IN IXML_Node * nodeptr );

IXML_Node *
ixmlNode_getParentNode( IN IXML_Node * nodeptr );

IXML_NodeList *
ixmlNode_getChildNodes( IN IXML_Node * nodeptr );

IXML_Node *
ixmlNode_getFirstChild( IN IXML_Node * nodeptr );

IXML_Node *
ixmlNode_getLastChild( IN IXML_Node * nodeptr );

IXML_Node *
ixmlNode_getPreviousSibling( IN IXML_Node * nodeptr );

IXML_Node *
ixmlNode_getNextSibling( IN IXML_Node * nodeptr );

IXML_NamedNodeMap *
ixmlNode_getAttributes( IN IXML_Node * nodeptr );

IXML_Document *
ixmlNode_getOwnerDocument( IN IXML_Node * nodeptr );

const DOMString
ixmlNode_getNamespaceURI( IN IXML_Node * nodeptr );

const DOMString
ixmlNode_getPrefix( IN IXML_Node * nodeptr );

const DOMString
ixmlNode_getLocalName( IN IXML_Node * nodeptr );

int
ixmlNode_insertBefore( IN IXML_Node * nodeptr,
                       IN IXML_Node * newChild,
                       IN IXML_Node * refChild );

int
ixmlNode_replaceChild( IN IXML_Node * nodeptr,
                       IN IXML_Node * newChild,
                       IN IXML_Node * oldChild,
                       OUT IXML_Node ** returnNode );

int
ixmlNode_removeChild( IN IXML_Node * nodeptr,
                      IN IXML_Node * oldChild,
                      OUT IXML_Node ** returnNode );

int
ixmlNode_appendChild( IN IXML_Node * nodeptr,
                      IN IXML_Node * newChild );

BOOL
ixmlNode_hasChildNodes( IXML_Node * nodeptr );

IXML_Node *
ixmlNode_cloneNode( IN IXML_Node * nodeptr,
                    IN BOOL deep,
                    SYSTEMUTIL_CTX_Context ctx );

BOOL
ixmlNode_hasAttributes( IXML_Node * nodeptr );

void
ixmlNode_free( IN IXML_Node * nodeptr );

void
ixmlCDATASection_init( IN IXML_CDATASection * nodeptr,
                       SYSTEMUTIL_CTX_Context ctx );

void
ixmlCDATASection_free( IN IXML_CDATASection * nodeptr );

void
ixmlNode_freeSingleNode( IN IXML_Node * nodeptr );

int
ixmlNode_setLocalName( IN IXML_Node * nodeptr,
                       IN const char *localName );

BOOL
ixmlNode_isAncestor( IXML_Node * ancestorNode,
                     IXML_Node * toFind );

BOOL
ixmlNode_isParent( IXML_Node * nodeptr,
                   IXML_Node * toFind );

BOOL
ixmlNode_allowChildren( IXML_Node * nodeptr,
                        IXML_Node * newChild );

IXML_Node *
ixmlNode_cloneTextNode( IN IXML_Node * nodeptr,
                        SYSTEMUTIL_CTX_Context ctx );

IXML_CDATASection *
ixmlNode_cloneCDATASect( IN IXML_CDATASection * nodeptr,
                         SYSTEMUTIL_CTX_Context ctx );

IXML_Element *
ixmlNode_cloneElement( IN IXML_Element * nodeptr,
                       SYSTEMUTIL_CTX_Context ctx );

IXML_Document *
ixmlNode_cloneDoc( IN IXML_Document * nodeptr,
                   SYSTEMUTIL_CTX_Context ctx );

IXML_Attr *
ixmlNode_cloneAttrDirect( IN IXML_Attr * nodeptr,
                          SYSTEMUTIL_CTX_Context ctx );

IXML_Node *
ixmlNode_cloneNodeTreeRecursive( IN IXML_Node * nodeptr,
                                 IN BOOL deep,
                                 SYSTEMUTIL_CTX_Context ctx );

void
ixmlNode_getElementsByTagNameRecursive( IN IXML_Node * n,
                                        IN const char *tagname,
                                        OUT IXML_NodeList ** list );

int
ixmlNode_setNamespaceURI( IN IXML_Node * nodeptr,
                          IN const char *namespaceURI );

int
ixmlNode_setPrefix( IN IXML_Node * nodeptr,
                    IN const char *prefix );

IXML_Attr *
ixmlNode_cloneAttr( IN IXML_Attr * nodeptr,
                    SYSTEMUTIL_CTX_Context ctx );

void
ixmlNode_setSiblingNodesParent( IXML_Node * nodeptr );


IXML_Node *
ixmlNode_cloneNodeTree( IN IXML_Node * nodeptr,
                        IN BOOL deep,
                        SYSTEMUTIL_CTX_Context ctx );

void
ixmlNode_getElementsByTagNameNSRecursive( IN IXML_Node * n,
                                          IN const char *namespaceURI,
                                          IN const char *localName,
                                          OUT IXML_NodeList ** list );

/* *********************************************************************************** */

/* ************************************ nodeList.c *********************************** */
IXML_Node *
ixmlNodeList_item( IXML_NodeList * nList,
                   unsigned long index );

unsigned long
ixmlNodeList_length( IN IXML_NodeList * nList );

void
ixmlNodeList_free( IN IXML_NodeList * nList );

/* *********************************************************************************** */

#ifdef __cplusplus
}
#endif

#endif  /* _IXML_H_ */
