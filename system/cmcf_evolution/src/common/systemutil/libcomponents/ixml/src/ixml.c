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

#include <string.h>

#include "ixmlmembuf.h"
#include "ixmlparser.h"

/*================================================================
*   copy_with_escape
*
*
*=================================================================*/
static void
copy_with_escape( INOUT ixml_membuf * buf,
                  IN const char *p )
{
    int i;
    int plen;

    if( p == NULL )
        return;

    plen = strlen( p );

    for( i = 0; i < plen; i++ ) {
        switch ( p[i] ) {
            case '<':
                ixml_membuf_append_str( buf, "&lt;" );
                break;

            case '>':
                ixml_membuf_append_str( buf, "&gt;" );
                break;

            case '&':
                ixml_membuf_append_str( buf, "&amp;" );
                break;

            case '\'':
                ixml_membuf_append_str( buf, "&apos;" );
                break;

            case '\"':
                ixml_membuf_append_str( buf, "&quot;" );
                break;

            default:
                ixml_membuf_append( buf, &p[i] );
        }
    }
}

/*================================================================
*	ixmlPrintDomTreeRecursive
*       It is a recursive function to print all the node in a tree.
*       Internal to parser only.
*
*=================================================================*/
static void
ixmlPrintDomTreeRecursive( IN IXML_Node * nodeptr,
                           IN ixml_membuf * buf )
{
    const char *nodeName = NULL;
    const char *nodeValue = NULL;
    IXML_Node *child = NULL,
     *sibling = NULL;

    if( nodeptr != NULL ) {
        nodeName = ( const char * )ixmlNode_getNodeName( nodeptr );
        nodeValue = (const char *)ixmlNode_getNodeValue( nodeptr );

        switch ( ixmlNode_getNodeType( nodeptr ) ) {

            case eTEXT_NODE:
                copy_with_escape( buf, nodeValue );
                break;

            case eCDATA_SECTION_NODE:
                ixml_membuf_append_str( buf, "<![CDATA[" );
                ixml_membuf_append_str( buf, nodeValue );
                ixml_membuf_append_str( buf, "]]>" );
                break;

            case ePROCESSING_INSTRUCTION_NODE:
                ixml_membuf_append_str( buf, "<?" );
                ixml_membuf_append_str( buf, nodeName );
                ixml_membuf_append_str( buf, " " );
                copy_with_escape( buf, nodeValue );
                ixml_membuf_append_str( buf, "?>\n" );
                break;

            case eDOCUMENT_NODE:
                ixmlPrintDomTreeRecursive( ixmlNode_getFirstChild
                                           ( nodeptr ), buf );
                break;

            case eATTRIBUTE_NODE:
                ixml_membuf_append_str( buf, nodeName );
                ixml_membuf_append_str( buf, "=\"" );
                copy_with_escape( buf, nodeValue );
                ixml_membuf_append_str( buf, "\"" );

                if( nodeptr->nextSibling != NULL ) {
                    ixml_membuf_append_str( buf, " " );
                    ixmlPrintDomTreeRecursive( nodeptr->nextSibling, buf );
                }
                break;

            case eELEMENT_NODE:
                ixml_membuf_append_str( buf, "<" );
                ixml_membuf_append_str( buf, nodeName );

                if( nodeptr->firstAttr != NULL ) {
                    ixml_membuf_append_str( buf, " " );
                    ixmlPrintDomTreeRecursive( nodeptr->firstAttr, buf );
                }

                child = ixmlNode_getFirstChild( nodeptr );
                if( ( child != NULL )
                    && ( ixmlNode_getNodeType( child ) ==
                         eELEMENT_NODE ) ) {
                    ixml_membuf_append_str( buf, ">\r\n" );
                } else {
                    ixml_membuf_append_str( buf, ">" );
                }

                //  output the children
                ixmlPrintDomTreeRecursive( ixmlNode_getFirstChild
                                           ( nodeptr ), buf );

                // Done with children.  Output the end tag.
                ixml_membuf_append_str( buf, "</" );
                ixml_membuf_append_str( buf, nodeName );

                sibling = ixmlNode_getNextSibling( nodeptr );
                if( sibling != NULL
                    && ixmlNode_getNodeType( sibling ) == eTEXT_NODE ) {
                    ixml_membuf_append_str( buf, ">" );
                } else {
                    ixml_membuf_append_str( buf, ">\r\n" );
                }
                ixmlPrintDomTreeRecursive( ixmlNode_getNextSibling
                                           ( nodeptr ), buf );
                break;

            default:
                break;
        }
    }
}

/*================================================================
*   ixmlPrintDomTree
*       Print a DOM tree.
*       Element, and Attribute nodes are handled differently.
*       We don't want to print the Element and Attribute nodes' sibling.
*       External function.
*
*=================================================================*/
void
ixmlPrintDomTree( IN IXML_Node * nodeptr,
                  IN ixml_membuf * buf )
{
    const char *nodeName = NULL;
    const char *nodeValue = NULL;
    IXML_Node *child = NULL;

    if( ( nodeptr == NULL ) || ( buf == NULL ) ) {
        return;
    }

    nodeName = ( const char * )ixmlNode_getNodeName( nodeptr );
    nodeValue = (const char *)ixmlNode_getNodeValue( nodeptr );

    switch ( ixmlNode_getNodeType( nodeptr ) ) {

        case eTEXT_NODE:
        case eCDATA_SECTION_NODE:
        case ePROCESSING_INSTRUCTION_NODE:
        case eDOCUMENT_NODE:
            ixmlPrintDomTreeRecursive( nodeptr, buf );
            break;

        case eATTRIBUTE_NODE:
            ixml_membuf_append_str( buf, nodeName );
            ixml_membuf_append_str( buf, "=\"" );
            copy_with_escape( buf, nodeValue );
            ixml_membuf_append_str( buf, "\"" );
            break;

        case eELEMENT_NODE:
            ixml_membuf_append_str( buf, "<" );
            ixml_membuf_append_str( buf, nodeName );

            if( nodeptr->firstAttr != NULL ) {
                ixml_membuf_append_str( buf, " " );
                ixmlPrintDomTreeRecursive( nodeptr->firstAttr, buf );
            }

            child = ixmlNode_getFirstChild( nodeptr );
            if( ( child != NULL )
                && ( ixmlNode_getNodeType( child ) == eELEMENT_NODE ) ) {
                ixml_membuf_append_str( buf, ">\r\n" );
            } else {
                ixml_membuf_append_str( buf, ">" );
            }

            //  output the children
            ixmlPrintDomTreeRecursive( ixmlNode_getFirstChild( nodeptr ),
                                       buf );

            // Done with children.  Output the end tag.
            ixml_membuf_append_str( buf, "</" );
            ixml_membuf_append_str( buf, nodeName );
            ixml_membuf_append_str( buf, ">\r\n" );
            break;

        default:
            break;
    }
}

/*================================================================
*   ixmlDomTreetoString
*       Converts a DOM tree into a text string
*       Element, and Attribute nodes are handled differently.
*       We don't want to print the Element and Attribute nodes' sibling.
*       External function.
*
*=================================================================*/
void
ixmlDomTreetoString( IN IXML_Node * nodeptr,
                     IN ixml_membuf * buf )
{
    const char *nodeName = NULL;
    const char *nodeValue = NULL;
    IXML_Node *child = NULL;

    if( ( nodeptr == NULL ) || ( buf == NULL ) ) {
        return;
    }

    nodeName = ( const char * )ixmlNode_getNodeName( nodeptr );
    nodeValue = (const char *)ixmlNode_getNodeValue( nodeptr );

    switch ( ixmlNode_getNodeType( nodeptr ) ) {

        case eTEXT_NODE:
        case eCDATA_SECTION_NODE:
        case ePROCESSING_INSTRUCTION_NODE:
        case eDOCUMENT_NODE:
            ixmlPrintDomTreeRecursive( nodeptr, buf );
            break;

        case eATTRIBUTE_NODE:
            ixml_membuf_append_str( buf, nodeName );
            ixml_membuf_append_str( buf, "=\"" );
            copy_with_escape( buf, nodeValue );
            ixml_membuf_append_str( buf, "\"" );
            break;

        case eELEMENT_NODE:
            ixml_membuf_append_str( buf, "<" );
            ixml_membuf_append_str( buf, nodeName );

            if( nodeptr->firstAttr != NULL ) {
                ixml_membuf_append_str( buf, " " );
                ixmlPrintDomTreeRecursive( nodeptr->firstAttr, buf );
            }

            child = ixmlNode_getFirstChild( nodeptr );
            if( ( child != NULL )
                && ( ixmlNode_getNodeType( child ) == eELEMENT_NODE ) ) {
                ixml_membuf_append_str( buf, ">" );
            } else {
                ixml_membuf_append_str( buf, ">" );
            }

            //  output the children
            ixmlPrintDomTreeRecursive( ixmlNode_getFirstChild( nodeptr ),
                                       buf );

            // Done with children.  Output the end tag.
            ixml_membuf_append_str( buf, "</" );
            ixml_membuf_append_str( buf, nodeName );
            ixml_membuf_append_str( buf, ">" );
            break;

        default:
            break;
    }
}

/*
 * Alternative API using a fixed buffer
 */

static int
ixml_fixed_buffer_copy_with_escape( ixml_fixed_buffer* buffer,
        IN const char *p )
{
    int i;
    int plen;
    int ret = IXML_SUCCESS;

    if( p == NULL )
        return IXML_INVALID_PARAMETER;

    plen = strlen( p );

    for( i = 0; i < plen; i++ ) {
        switch ( p[i] ) {
            case '<':
                ret = ixml_fixed_buffer_append( buffer, "&lt;" );
                break;

            case '>':
                ret = ixml_fixed_buffer_append( buffer, "&gt;" );
                break;

            case '&':
                ret = ixml_fixed_buffer_append( buffer, "&amp;" );
                break;

            case '\'':
                ret = ixml_fixed_buffer_append( buffer, "&apos;" );
                break;

            case '\"':
                ret = ixml_fixed_buffer_append( buffer, "&quot;" );
                break;

            default:
                ret = ixml_fixed_buffer_append_char( buffer, p[i] );
        }
    }

    return ret;
}

/*================================================================
 * ixml_fixed_buffer_domToStringRecursive
 *       Recursive function used to render all nodes to a fixed
 *       buffer.
 *       Internal to parser only.
 *================================================================*/
static int
ixml_fixed_buffer_domToStringRecursive( ixml_fixed_buffer* buffer,
        IN IXML_Node * nodeptr )
{
    int ret = IXML_SUCCESS;
    const char *nodeName = NULL;
    const char *nodeValue = NULL;
    IXML_Node *child = NULL,
     *sibling = NULL;

    if( nodeptr != NULL ) {
        nodeName = ( const char * )ixmlNode_getNodeName( nodeptr );
        nodeValue = (const char *)ixmlNode_getNodeValue( nodeptr );

        switch ( ixmlNode_getNodeType( nodeptr ) ) {

            case eTEXT_NODE:
                ret = ixml_fixed_buffer_copy_with_escape( buffer, nodeValue );
                break;

            case eCDATA_SECTION_NODE:
                (void) ixml_fixed_buffer_append( buffer, "<![CDATA[" );
                (void) ixml_fixed_buffer_append( buffer, nodeValue );
                ret = ixml_fixed_buffer_append( buffer, "]]>" );
                break;

            case ePROCESSING_INSTRUCTION_NODE:
                (void) ixml_fixed_buffer_append( buffer, "<?" );
                (void) ixml_fixed_buffer_append( buffer, nodeName );
                (void) ixml_fixed_buffer_append( buffer, " " );
                (void) ixml_fixed_buffer_copy_with_escape( buffer, nodeValue );
                ret = ixml_fixed_buffer_append( buffer, "?>\n" );
                break;

            case eDOCUMENT_NODE:
                ret = ixml_fixed_buffer_domToStringRecursive( buffer,
                        ixmlNode_getFirstChild( nodeptr ) );
                break;

            case eATTRIBUTE_NODE:
                (void) ixml_fixed_buffer_append( buffer, nodeName );
                (void) ixml_fixed_buffer_append( buffer, "=\"" );
                (void) ixml_fixed_buffer_copy_with_escape( buffer, nodeValue );
                ret = ixml_fixed_buffer_append( buffer, "\"" );

                if( nodeptr->nextSibling != NULL ) {
                    (void) ixml_fixed_buffer_append( buffer, " " );
                    ret = ixml_fixed_buffer_domToStringRecursive( buffer,
                            nodeptr->nextSibling );
                }
                break;

            case eELEMENT_NODE:
                (void) ixml_fixed_buffer_append( buffer, "<" );
                (void) ixml_fixed_buffer_append( buffer, nodeName );

                if( nodeptr->firstAttr != NULL ) {
                    (void) ixml_fixed_buffer_append( buffer, " " );
                    (void) ixml_fixed_buffer_domToStringRecursive( buffer,
                            nodeptr->firstAttr );
                }

                child = ixmlNode_getFirstChild( nodeptr );
                if( ( child != NULL )
                    && ( ixmlNode_getNodeType( child ) ==
                         eELEMENT_NODE ) ) {
                  ret = ixml_fixed_buffer_append( buffer, ">\r\n" );
                } else {
                  ret = ixml_fixed_buffer_append( buffer, ">" );
                }
                if ( ret != IXML_SUCCESS )
                  break;


                //  output the children
                ret = ixml_fixed_buffer_domToStringRecursive( buffer,
                        ixmlNode_getFirstChild( nodeptr ) );

                if ( ret != IXML_SUCCESS )
                    break;

                // Done with children.  Output the end tag.
                (void) ixml_fixed_buffer_append( buffer, "</" );
                (void) ixml_fixed_buffer_append( buffer, nodeName );

                sibling = ixmlNode_getNextSibling( nodeptr );
                if( sibling != NULL
                    && ixmlNode_getNodeType( sibling ) == eTEXT_NODE ) {
                  ret = ixml_fixed_buffer_append( buffer, ">" );
                } else {
                  ret = ixml_fixed_buffer_append( buffer, ">\r\n" );
                }
                if ( ret != IXML_SUCCESS )
                    break;

                ret = ixml_fixed_buffer_domToStringRecursive( buffer,
                        ixmlNode_getNextSibling( nodeptr ) );
                break;

            default:
                break;
        }
    }

    return ret;
}

/*================================================================
 *   ixmlDomTreetoString
 *       Converts a DOM tree into a text string using a fixed
 *       buffer.
 *       Internal function.
 *================================================================*/
static int
ixml_fixed_buffer_treeToString( ixml_fixed_buffer* buffer,
        IN IXML_Node * nodeptr )
{
    int return_code = IXML_SUCCESS;

    const char *nodeName = NULL;
    const char *nodeValue = NULL;
    IXML_Node *child = NULL;

    if( ( nodeptr == NULL ) || ( buffer == NULL ) ) {
        return IXML_INVALID_PARAMETER;
    }

    nodeName = (const char *)ixmlNode_getNodeName( nodeptr );
    nodeValue = (const char *)ixmlNode_getNodeValue( nodeptr );

    switch ( ixmlNode_getNodeType( nodeptr ) ) {

        case eTEXT_NODE:
        case eCDATA_SECTION_NODE:
        case ePROCESSING_INSTRUCTION_NODE:
        case eDOCUMENT_NODE:
            return_code = ixml_fixed_buffer_domToStringRecursive( buffer, nodeptr );
            break;

        case eATTRIBUTE_NODE:
            (void) ixml_fixed_buffer_append( buffer, nodeName );
            (void) ixml_fixed_buffer_append( buffer, "=\"" );
            (void) ixml_fixed_buffer_copy_with_escape( buffer, nodeValue );
            return_code = ixml_fixed_buffer_append( buffer, "\"" );
            break;

        case eELEMENT_NODE:
            (void) ixml_fixed_buffer_append( buffer, "<" );
            (void) ixml_fixed_buffer_append( buffer, nodeName );

            if( nodeptr->firstAttr != NULL ) {
                (void) ixml_fixed_buffer_append( buffer, " " );
                (void) ixml_fixed_buffer_domToStringRecursive( buffer, nodeptr->firstAttr );
            }

            child = ixmlNode_getFirstChild( nodeptr );
            if( ( child != NULL )
                && ( ixmlNode_getNodeType( child ) == eELEMENT_NODE ) ) {
                (void) ixml_fixed_buffer_append( buffer, ">" );
            } else {
                (void) ixml_fixed_buffer_append( buffer, ">" );
            }

            //  output the children
            return_code = ixml_fixed_buffer_domToStringRecursive( buffer,
                    ixmlNode_getFirstChild( nodeptr ) );

            if ( return_code == IXML_SUCCESS ) {
                // Done with children.  Output the end tag.
                (void) ixml_fixed_buffer_append( buffer, "</" );
                (void) ixml_fixed_buffer_append( buffer, nodeName );
                return_code = ixml_fixed_buffer_append( buffer, ">" );
            }
            break;

        default:
            break;
    }

    return return_code;
}

/*================================================================
*   ixmlLoadDocumentEx
*       Parses the given file, and returns the DOM tree from it.
*       External function.
*
*=================================================================*/
int
ixmlLoadDocumentEx( IN const char *xmlFile,
                    IXML_Document ** doc,
                    SYSTEMUTIL_CTX_Context ctx)
{

    if( ( xmlFile == NULL ) || ( doc == NULL ) ) {
        return IXML_INVALID_PARAMETER;
    }

    return Parser_LoadDocument( doc, xmlFile, TRUE, ctx);
}

/*================================================================
*   ixmlLoadDocument
*       Parses the given file, and returns the DOM tree from it.
*       External function.
*
*=================================================================*/
IXML_Document *
ixmlLoadDocument( IN const char *xmlFile,
                  SYSTEMUTIL_CTX_Context ctx)
{

    IXML_Document *doc = NULL;

    ixmlLoadDocumentEx( xmlFile, &doc, ctx );
    return doc;
}

/*================================================================
*   ixmlPrintDocument
*       Prints entire document, prepending XML prolog first.
*       Puts lots of white spaces.
*       External function.
*
*=================================================================*/

DOMString
ixmlPrintDocument(IXML_Document *doc)
{
    IXML_Node* rootNode = ( IXML_Node * )doc;
    ixml_membuf memBuf;
    ixml_membuf *buf = &memBuf;

    if( rootNode == NULL ) {
        return NULL;
    }

    ixml_membuf_init( buf, rootNode->ctx );
    ixml_membuf_append_str( buf, "<?xml version=\"1.0\"?>\r\n" );
    ixmlPrintDomTree( rootNode, buf );
    return (DOMString)(buf->buf);

}

/*================================================================
*   ixmlPrintNode
*       Print DOM tree under node. Puts lots of white spaces
*       External function.
*
*=================================================================*/
DOMString
ixmlPrintNode( IN IXML_Node * node )
{

    ixml_membuf memBuf;
    ixml_membuf *buf = &memBuf;

    if( node == NULL ) {
        return NULL;
    }

    ixml_membuf_init( buf, node->ctx );
    ixmlPrintDomTree( node, buf );
    return (DOMString)(buf->buf);

}

/*================================================================
*   ixmlDocumenttoString
*       converts DOM tree under node to text string,
*       prepending XML prolog first.
*       External function.
*
*=================================================================*/

DOMString
ixmlDocumenttoString(IXML_Document *doc,
                     SYSTEMUTIL_CTX_Context ctx)
{
    IXML_Node* rootNode = ( IXML_Node * )doc;
    ixml_membuf memBuf;
    ixml_membuf *buf = &memBuf;

    if( rootNode == NULL ) {
        return NULL;
    }

    ixml_membuf_init( buf, ctx );
    ixml_membuf_append_str( buf, "<?xml version=\"1.0\"?>\r\n" );
    ixmlDomTreetoString( rootNode, buf );
    return (DOMString)(buf->buf);

}

/*================================================================
 *   ixmlNodeToStringFixedBuffer
 *       converts DOM tree under node to text string using a
 *       fixed buffer, prepending XML prolog first.
 *       External function.
 *================================================================*/
int
ixmlDocumentToStringFixedBuffer(IXML_Document* doc,
        void* buffer, int buffer_length)
{
    int status;
    IXML_Node* root_node = ( IXML_Node* )doc;
    ixml_fixed_buffer fixed_buffer;

    memset( buffer, 0, buffer_length );

    fixed_buffer.buffer = buffer;
    fixed_buffer.length = buffer_length - 1; // We reserve one byte for the final \0

    status = ixml_fixed_buffer_append( &fixed_buffer, "<?xml version=\"1.0\"?>\r\n" );
    if ( status == IXML_SUCCESS )
    {
        status = ixml_fixed_buffer_treeToString( &fixed_buffer, root_node );
    }

    return status;
}

/*================================================================
*   ixmlNodetoString
*       converts DOM tree under node to text string
*       External function.
*
*=================================================================*/
DOMString
ixmlNodetoString( IN IXML_Node * node,
                  SYSTEMUTIL_CTX_Context ctx )
{

    ixml_membuf memBuf;
    ixml_membuf *buf = &memBuf;

    if( node == NULL ) {
        return NULL;
    }

    ixml_membuf_init( buf, ctx );
    ixmlDomTreetoString( node, buf );
    return (DOMString)(buf->buf);

}

/*================================================================
 *   ixmlNodeToStringFixedBuffer
 *       converts DOM tree under node to text string using a
 *       fixed buffer.
 *       External function.
 *================================================================*/
int
ixmlNodeToStringFixedBuffer(IXML_Node* node,
        void* buffer, int buffer_length)
{
    int status;
    ixml_fixed_buffer fixed_buffer;

    memset( buffer, 0, buffer_length );

    fixed_buffer.buffer = buffer;
    fixed_buffer.length = buffer_length - 1; // We reserve one byte for the final \0

    status = ixml_fixed_buffer_treeToString( &fixed_buffer, node );

    return status;
}

/*================================================================
*   ixmlRelaxParser
*       Makes the XML parser more tolerant to malformed text.
*       External function.
*
*=================================================================*/
void
ixmlRelaxParser(char errorChar)
{
    Parser_setErrorChar( errorChar );
}


/*================================================================
*   ixmlParseBufferEx
*       Parse xml file stored in buffer.
*       External function.
*
*=================================================================*/
int
ixmlParseBufferEx( IN const char *buffer,
                   IXML_Document ** retDoc,
                   SYSTEMUTIL_CTX_Context ctx)
{

    if( ( buffer == NULL ) || ( retDoc == NULL ) ) {
        return IXML_INVALID_PARAMETER;
    }

    if( buffer[0] == '\0' ) {
        return IXML_INVALID_PARAMETER;
    }

    return Parser_LoadDocument( retDoc, buffer, FALSE, ctx);
}

/*================================================================
*   ixmlParseBuffer
*       Parse xml file stored in buffer.
*       External function.
*
*=================================================================*/
IXML_Document *
ixmlParseBuffer( IN const char *buffer,
                 SYSTEMUTIL_CTX_Context ctx)
{
    IXML_Document *doc = NULL;

    ixmlParseBufferEx( buffer, &doc, ctx);
    return doc;
}

/*================================================================
*   ixmlCloneDOMString
*       Clones a DOM String.
*       External function.
*
*=================================================================*/
DOMString
ixmlCloneDOMString( IN const DOMString src,
                    SYSTEMUTIL_CTX_Context ctx )
{
    if( src == NULL ) {
        return NULL;
    }

    return ( ixml_strdup( src, ctx ) );
}

/*================================================================
*   ixmlFreeDOMString
*       Frees a DOM String.
*       External function.
*
*=================================================================*/
void
ixmlFreeDOMString( IN DOMString buf,
                   SYSTEMUTIL_CTX_Context ctx )
{
    if( buf != NULL ) {
        ctx->freeFn( buf );
    }
}

/**********************************************************************************************************
 *
 * ********************************************************************************************************/

/***********  WARNING: the following methods are not defined by ixml!              ****************
 *
/***********************************************************************************************************
 *
 **********************************************************************************************************/

/* fake definition */

IXML_Node * ixmlNamedNodeMap_getNamedItemNS(IXML_NamedNodeMap *nnMap,
                                                        const DOMString *namespaceURI,
                                                        const DOMString localName)
{
	return NULL;
}

/* fake definition */

IXML_Node * ixmlNamedNodeMap_setNamedItemNS(IXML_NamedNodeMap *nnMap,
                                                        IXML_Node *arg)
{
	return NULL;
}

/* fake definition */

IXML_Node * ixmlNamedNodeMap_removeNamedItemNS(IXML_NamedNodeMap *nnMap,
                                                           const DOMString namespaceURI,
                                                           const DOMString localName)
{
	return NULL;
}

/* fake definition */

IXML_Node * ixmlNamedNodeMap_setNamedItem(IXML_NamedNodeMap *nnMap,IXML_Node *arg)
{
	return NULL;
}

/* fake definition */

IXML_Node * ixmlNamedNodeMap_removeNamedItem(IXML_NamedNodeMap *nnMap,const DOMString name)
{
	return NULL;
}
