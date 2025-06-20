/************************************************************************

 Copyright (c) 2000-2003 Intel Corporation
 All rights reserved.

 Redistribution and use in source and binary forms, with or without
 modification, are permitted provided that the following conditions are met:

 * Redistributions of source code must retain the above copyright notice,
 this list of conditions and the following disclaimer.
 * Redistributions in binary form must reproduce the above copyright notice,
 this list of conditions and the following disclaimer in the documentation
 and/or other materials provided with the distribution.
 * Neither name of Intel Corporation nor the names of its contributors
 may be used to endorse or promote products derived from this software
 without specific prior written permission.

 THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL INTEL OR
 CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

************************************************************************/

#ifndef _IXMLPARSER_H
#define _IXMLPARSER_H

#include "ixml.h"
#include "ixmlmembuf.h"

/* Parser definitions*/
#define QUOT        "&quot;"
#define LT          "&lt;"
#define GT          "&gt;"
#define APOS        "&apos;"
#define AMP         "&amp;"
#define ESC_HEX     "&#x"
#define ESC_DEC     "&#"

typedef struct _IXML_NamespaceURI
{
    char                        *nsURI;
    char                        *prefix;
    struct _IXML_NamespaceURI   *nextNsURI;
} IXML_NamespaceURI;


typedef struct _IXML_ElementStack
{
    char                    *element;
    char                    *prefix;
    char                    *namespaceUri;
    IXML_NamespaceURI            *pNsURI;
    struct _IXML_ElementStack    *nextElement;
} IXML_ElementStack;


typedef enum
{
    eELEMENT,
    eATTRIBUTE,
    eCONTENT
} PARSER_STATE;

typedef struct _Parser
{
    char            *dataBuffer;	/*data buffer*/
    char            *curPtr;		/*ptr to the token parsed*/
    char            *savePtr;		/*Saves for backup*/
    ixml_membuf     lastElem;
    ixml_membuf     tokenBuf;

    IXML_Node           *pNeedPrefixNode;
    IXML_ElementStack   *pCurElement;
    IXML_Node           *currentNodePtr;
    PARSER_STATE        state;

    BOOL                bHasTopLevel;

} Parser;


char *  iengine_Parser_strdup(const char *s);
int     iengine_Parser_LoadDocument( IXML_Document **retDoc, const char * xmlFile, BOOL file);
BOOL    iengine_Parser_isValidXmlName( const DOMString name);
int     iengine_Parser_setNodePrefixAndLocalName(IXML_Node *newIXML_NodeIXML_Attr);
void    iengine_Parser_freeNodeContent( IXML_Node *IXML_Nodeptr);

void    iengine_Parser_setErrorChar( char c );

void    iengine_ixmlAttr_free(IXML_Attr *attrNode);
void    iengine_ixmlAttr_init(IXML_Attr *attrNode);

int     iengine_ixmlElement_setTagName(IXML_Element *element, const char *tagName);

void    iengine_ixmlNamedNodeMap_init(IXML_NamedNodeMap *nnMap);
int     iengine_ixmlNamedNodeMap_addToNamedNodeMap(IXML_NamedNodeMap **nnMap, IXML_Node *add);

void    iengine_ixmlNode_init(IXML_Node *IXML_Nodeptr);
BOOL    iengine_ixmlNode_compare(IXML_Node *srcIXML_Node, IXML_Node *destIXML_Node);

void    iengine_ixmlNode_getElementsByTagName( IXML_Node *n, const char *tagname, IXML_NodeList **list);
void    iengine_ixmlNode_getElementsByTagNameNS( IXML_Node *IXML_Node, const char *namespaceURI,
                const char *localName, IXML_NodeList **list);

int     iengine_ixmlNode_setNodeProperties(IXML_Node* node, IXML_Node *src);
int     iengine_ixmlNode_setNodeName( IXML_Node* node, const DOMString qualifiedName);

void    iengine_ixmlNodeList_init(IXML_NodeList *nList);
int     iengine_ixmlNodeList_addToNodeList(IXML_NodeList **nList, IXML_Node *add);

#ifdef ENABLE_LP64_SUPPORT
void iengine_ixmlDocument_setOwnerDocument( IN IXML_Document * doc,
                               IN IXML_Node * nodeptr );
IXML_Node * iengine_ixmlElement_findAttributeNode( IN IXML_Element * element,
                               IN IXML_Attr * oldAttr );
void	iengine_ixmlPrintDomTreeRecursive( IN IXML_Node * nodeptr,
                           IN ixml_membuf * buf );	
void	iengine_ixmlPrintDomTree( IN IXML_Node * nodeptr,
                  IN ixml_membuf * buf );	  
void	iengine_ixmlDomTreetoString( IN IXML_Node * nodeptr,
                     IN ixml_membuf * buf );
unsigned long iengine_ixmlNamedNodeMap_getItemNumber( IN IXML_NamedNodeMap * nnMap,
                                IN const char *name );
void iengine_ixmlNode_freeSingleNode( IN IXML_Node * nodeptr );
int iengine_ixmlNode_setNamespaceURI( IN IXML_Node * nodeptr,
                          IN const char *namespaceURI );
int iengine_ixmlNode_setPrefix( IN IXML_Node * nodeptr,
                    IN const char *prefix );
int iengine_ixmlNode_setLocalName( IN IXML_Node * nodeptr,
                       IN const char *localName );
BOOL iengine_ixmlNode_isAncestor( IXML_Node * ancestorNode,
                     IXML_Node * toFind );
BOOL iengine_ixmlNode_isParent( IXML_Node * nodeptr,
                   IXML_Node * toFind );
BOOL iengine_ixmlNode_allowChildren( IXML_Node * nodeptr,
                        IXML_Node * newChild );
IXML_Node * iengine_ixmlNode_cloneTextNode( IN IXML_Node * nodeptr );
IXML_CDATASection * iengine_ixmlNode_cloneCDATASect( IN IXML_CDATASection * nodeptr );
IXML_Element * iengine_ixmlNode_cloneElement( IN IXML_Element * nodeptr );
IXML_Document * iengine_ixmlNode_cloneDoc( IN IXML_Document * nodeptr );
IXML_Attr * iengine_ixmlNode_cloneAttr( IN IXML_Attr * nodeptr );
IXML_Attr * iengine_ixmlNode_cloneAttrDirect( IN IXML_Attr * nodeptr );
void iengine_ixmlNode_setSiblingNodesParent( IXML_Node * nodeptr );
IXML_Node * iengine_ixmlNode_cloneNodeTreeRecursive( IN IXML_Node * nodeptr,
                                 IN BOOL deep );
IXML_Node * iengine_ixmlNode_cloneNodeTree( IN IXML_Node * nodeptr,
                        IN BOOL deep );
void iengine_ixmlNode_getElementsByTagNameRecursive( IN IXML_Node * n,
                                        IN const char *tagname,
                                        OUT IXML_NodeList ** list );
void iengine_ixmlNode_getElementsByTagNameNSRecursive( IN IXML_Node * n,
                                          IN const char *namespaceURI,
                                          IN const char *localName,
                                          OUT IXML_NodeList ** list );
#endif
#endif  /* _IXMLPARSER_H*/

