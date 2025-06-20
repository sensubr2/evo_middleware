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

#include "api_util.h"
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
                iengine_ixml_membuf_append_str( buf, "&lt;" );
                break;

            case '>':
                iengine_ixml_membuf_append_str( buf, "&gt;" );
                break;

            case '&':
                iengine_ixml_membuf_append_str( buf, "&amp;" );
                break;

            case '\'':
                iengine_ixml_membuf_append_str( buf, "&apos;" );
                break;

            case '\"':
                iengine_ixml_membuf_append_str( buf, "&quot;" );
                break;

            default:
                iengine_ixml_membuf_append( buf, &p[i] );
        }
    }
}

/*================================================================
*	iengine_ixmlPrintDomTreeRecursive
*       It is a recursive function to print all the node in a tree.
*       Internal to parser only.
*
*=================================================================*/
void
iengine_ixmlPrintDomTreeRecursive( IN IXML_Node * nodeptr,
                           IN ixml_membuf * buf )
{
    const char *nodeName = NULL;
    const char *nodeValue = NULL;
    IXML_Node *child = NULL,
     *sibling = NULL;

    if( nodeptr != NULL ) {
        nodeName = ( const char * )iengine_ixmlNode_getNodeName( nodeptr );
        nodeValue = iengine_ixmlNode_getNodeValue( nodeptr );

        switch ( iengine_ixmlNode_getNodeType( nodeptr ) ) {

            case eTEXT_NODE:
                copy_with_escape( buf, nodeValue );
                break;

            case eCDATA_SECTION_NODE:
                iengine_ixml_membuf_append_str( buf, "<![CDATA[" );
                iengine_ixml_membuf_append_str( buf, nodeValue );
                iengine_ixml_membuf_append_str( buf, "]]>" );
                break;

            case ePROCESSING_INSTRUCTION_NODE:
                iengine_ixml_membuf_append_str( buf, "<?" );
                iengine_ixml_membuf_append_str( buf, nodeName );
                iengine_ixml_membuf_append_str( buf, " " );
                copy_with_escape( buf, nodeValue );
                iengine_ixml_membuf_append_str( buf, "?>\n" );
                break;

            case eDOCUMENT_NODE:
                iengine_ixmlPrintDomTreeRecursive( iengine_ixmlNode_getFirstChild
                                           ( nodeptr ), buf );
                break;

            case eATTRIBUTE_NODE:
                iengine_ixml_membuf_append_str( buf, nodeName );
                iengine_ixml_membuf_append_str( buf, "=\"" );
                copy_with_escape( buf, nodeValue );
                iengine_ixml_membuf_append_str( buf, "\"" );

                if( nodeptr->nextSibling != NULL ) {
                    iengine_ixml_membuf_append_str( buf, " " );
                    iengine_ixmlPrintDomTreeRecursive( nodeptr->nextSibling, buf );
                }
                break;

            case eELEMENT_NODE:
                iengine_ixml_membuf_append_str( buf, "<" );
                iengine_ixml_membuf_append_str( buf, nodeName );

                if( nodeptr->firstAttr != NULL ) {
                    iengine_ixml_membuf_append_str( buf, " " );
                    iengine_ixmlPrintDomTreeRecursive( nodeptr->firstAttr, buf );
                }

                child = iengine_ixmlNode_getFirstChild( nodeptr );
                if( ( child != NULL )
                    && ( iengine_ixmlNode_getNodeType( child ) ==
                         eELEMENT_NODE ) ) {
                    iengine_ixml_membuf_append_str( buf, ">\r\n" );
                } else {
                    iengine_ixml_membuf_append_str( buf, ">" );
                }

                /*  output the children*/
                iengine_ixmlPrintDomTreeRecursive( iengine_ixmlNode_getFirstChild
                                           ( nodeptr ), buf );

                /* Done with children.  Output the end tag.*/
                iengine_ixml_membuf_append_str( buf, "</" );
                iengine_ixml_membuf_append_str( buf, nodeName );

                sibling = iengine_ixmlNode_getNextSibling( nodeptr );
                if( sibling != NULL
                    && iengine_ixmlNode_getNodeType( sibling ) == eTEXT_NODE ) {
                    iengine_ixml_membuf_append_str( buf, ">" );
                } else {
                    iengine_ixml_membuf_append_str( buf, ">\r\n" );
                }
                iengine_ixmlPrintDomTreeRecursive( iengine_ixmlNode_getNextSibling
                                           ( nodeptr ), buf );
                break;

            default:
                break;
        }
    }
}

/*================================================================
*   iengine_ixmlPrintDomTree
*       Print a DOM tree.
*       Element, and Attribute nodes are handled differently.
*       We don't want to print the Element and Attribute nodes' sibling.
*       External function.
*
*=================================================================*/
void
iengine_ixmlPrintDomTree( IN IXML_Node * nodeptr,
                  IN ixml_membuf * buf )
{
    const char *nodeName = NULL;
    const char *nodeValue = NULL;
    IXML_Node *child = NULL;

    if( ( nodeptr == NULL ) || ( buf == NULL ) ) {
        return;
    }

    nodeName = ( const char * )iengine_ixmlNode_getNodeName( nodeptr );
    nodeValue = iengine_ixmlNode_getNodeValue( nodeptr );

    switch ( iengine_ixmlNode_getNodeType( nodeptr ) ) {

        case eTEXT_NODE:
        case eCDATA_SECTION_NODE:
        case ePROCESSING_INSTRUCTION_NODE:
        case eDOCUMENT_NODE:
            iengine_ixmlPrintDomTreeRecursive( nodeptr, buf );
            break;

        case eATTRIBUTE_NODE:
            iengine_ixml_membuf_append_str( buf, nodeName );
            iengine_ixml_membuf_append_str( buf, "=\"" );
            copy_with_escape( buf, nodeValue );
            iengine_ixml_membuf_append_str( buf, "\"" );
            break;

        case eELEMENT_NODE:
            iengine_ixml_membuf_append_str( buf, "<" );
            iengine_ixml_membuf_append_str( buf, nodeName );

            if( nodeptr->firstAttr != NULL ) {
                iengine_ixml_membuf_append_str( buf, " " );
                iengine_ixmlPrintDomTreeRecursive( nodeptr->firstAttr, buf );
            }

            child = iengine_ixmlNode_getFirstChild( nodeptr );
            if( ( child != NULL )
                && ( iengine_ixmlNode_getNodeType( child ) == eELEMENT_NODE ) ) {
                iengine_ixml_membuf_append_str( buf, ">\r\n" );
            } else {
                iengine_ixml_membuf_append_str( buf, ">" );
            }

            /*  output the children*/
            iengine_ixmlPrintDomTreeRecursive( iengine_ixmlNode_getFirstChild( nodeptr ),
                                       buf );

            /* Done with children.  Output the end tag.*/
            iengine_ixml_membuf_append_str( buf, "</" );
            iengine_ixml_membuf_append_str( buf, nodeName );
            iengine_ixml_membuf_append_str( buf, ">\r\n" );
            break;

        default:
            break;
    }
}

/*================================================================
*   iengine_ixmlDomTreetoString
*       Converts a DOM tree into a text string
*       Element, and Attribute nodes are handled differently.
*       We don't want to print the Element and Attribute nodes' sibling.
*       External function.
*
*=================================================================*/
void
iengine_ixmlDomTreetoString( IN IXML_Node * nodeptr,
                     IN ixml_membuf * buf )
{
    const char *nodeName = NULL;
    const char *nodeValue = NULL;
    IXML_Node *child = NULL;

    if( ( nodeptr == NULL ) || ( buf == NULL ) ) {
        return;
    }

    nodeName = ( const char * )iengine_ixmlNode_getNodeName( nodeptr );
    nodeValue = iengine_ixmlNode_getNodeValue( nodeptr );

    switch ( iengine_ixmlNode_getNodeType( nodeptr ) ) {

        case eTEXT_NODE:
        case eCDATA_SECTION_NODE:
        case ePROCESSING_INSTRUCTION_NODE:
        case eDOCUMENT_NODE:
            iengine_ixmlPrintDomTreeRecursive( nodeptr, buf );
            break;

        case eATTRIBUTE_NODE:
            iengine_ixml_membuf_append_str( buf, nodeName );
            iengine_ixml_membuf_append_str( buf, "=\"" );
            copy_with_escape( buf, nodeValue );
            iengine_ixml_membuf_append_str( buf, "\"" );
            break;

        case eELEMENT_NODE:
            iengine_ixml_membuf_append_str( buf, "<" );
            iengine_ixml_membuf_append_str( buf, nodeName );

            if( nodeptr->firstAttr != NULL ) {
                iengine_ixml_membuf_append_str( buf, " " );
                iengine_ixmlPrintDomTreeRecursive( nodeptr->firstAttr, buf );
            }

            child = iengine_ixmlNode_getFirstChild( nodeptr );
            if( ( child != NULL )
                && ( iengine_ixmlNode_getNodeType( child ) == eELEMENT_NODE ) ) {
                iengine_ixml_membuf_append_str( buf, ">" );
            } else {
                iengine_ixml_membuf_append_str( buf, ">" );
            }

            /*  output the children*/
            iengine_ixmlPrintDomTreeRecursive( iengine_ixmlNode_getFirstChild( nodeptr ),
                                       buf );

            /* Done with children.  Output the end tag.*/
            iengine_ixml_membuf_append_str( buf, "</" );
            iengine_ixml_membuf_append_str( buf, nodeName );
            iengine_ixml_membuf_append_str( buf, ">" );
            break;

        default:
            break;
    }
}

/*================================================================
*   iengine_ixmlLoadDocumentEx
*       Parses the given file, and returns the DOM tree from it.
*       External function.
*
*=================================================================*/
int
iengine_ixmlLoadDocumentEx( IN const char *xmlFile,
                    IXML_Document ** doc )
{

    if( ( xmlFile == NULL ) || ( doc == NULL ) ) {
        return IXML_INVALID_PARAMETER;
    }

    return iengine_Parser_LoadDocument( doc, xmlFile, TRUE );
}

/*================================================================
*   iengine_ixmlLoadDocument
*       Parses the given file, and returns the DOM tree from it.
*       External function.
*
*=================================================================*/
IXML_Document *
iengine_ixmlLoadDocument( IN const char *xmlFile )
{

    IXML_Document *doc = NULL;

    iengine_ixmlLoadDocumentEx( xmlFile, &doc );
    return doc;
}

/*================================================================
*   iengine_ixmlPrintDocument
*       Prints entire document, prepending XML prolog first.
*       Puts lots of white spaces.
*       External function.
*
*=================================================================*/

DOMString
iengine_ixmlPrintDocument(IXML_Document *doc)
{
    IXML_Node* rootNode = ( IXML_Node * )doc;
    ixml_membuf memBuf;
    ixml_membuf *buf = &memBuf;

    if( rootNode == NULL ) {
        return NULL;
    }

    iengine_ixml_membuf_init( buf );
    iengine_ixml_membuf_append_str( buf, "<?xml version=\"1.0\"?>\r\n" );
    iengine_ixmlPrintDomTree( rootNode, buf );
    return buf->buf;

}

/*================================================================
*   iengine_ixmlPrintNode
*       Print DOM tree under node. Puts lots of white spaces
*       External function.
*
*=================================================================*/
DOMString
iengine_ixmlPrintNode( IN IXML_Node * node )
{

    ixml_membuf memBuf;
    ixml_membuf *buf = &memBuf;

    if( node == NULL ) {
        return NULL;
    }

    iengine_ixml_membuf_init( buf );
    iengine_ixmlPrintDomTree( node, buf );
    return buf->buf;

}

/*================================================================
*   iengine_ixmlDocumenttoString
*       converts DOM tree under node to text string,
*       prepending XML prolog first.
*       External function.
*
*=================================================================*/

DOMString
iengine_ixmlDocumenttoString(IXML_Document *doc)
{
    IXML_Node* rootNode = ( IXML_Node * )doc;
    ixml_membuf memBuf;
    ixml_membuf *buf = &memBuf;

    if( rootNode == NULL ) {
        return NULL;
    }

    iengine_ixml_membuf_init( buf );
    iengine_ixml_membuf_append_str( buf, "<?xml version=\"1.0\"?>\r\n" );
    iengine_ixmlDomTreetoString( rootNode, buf );
    return buf->buf;

}

/*================================================================
*   iengine_ixmlNodetoString
*       converts DOM tree under node to text string
*       External function.
*
*=================================================================*/
DOMString
iengine_ixmlNodetoString( IN IXML_Node * node )
{

    ixml_membuf memBuf;
    ixml_membuf *buf = &memBuf;

    if( node == NULL ) {
        return NULL;
    }

    iengine_ixml_membuf_init( buf );
    iengine_ixmlDomTreetoString( node, buf );
    return buf->buf;

}

/*================================================================
*   iengine_ixmlRelaxParser
*       Makes the XML parser more tolerant to malformed text.
*       External function.
*
*=================================================================*/
void
iengine_ixmlRelaxParser(char errorChar)
{
    iengine_Parser_setErrorChar( errorChar );
}


/*================================================================
*   iengine_ixmlParseBufferEx
*       Parse xml file stored in buffer.
*       External function.
*
*=================================================================*/
int
iengine_ixmlParseBufferEx( IN const char *buffer,
                   IXML_Document ** retDoc )
{

    if( ( buffer == NULL ) || ( retDoc == NULL ) ) {
        return IXML_INVALID_PARAMETER;
    }

    if( buffer[0] == '\0' ) {
        return IXML_INVALID_PARAMETER;
    }

    return iengine_Parser_LoadDocument( retDoc, buffer, FALSE );
}

/*================================================================
*   iengine_ixmlParseBuffer
*       Parse xml file stored in buffer.
*       External function.
*
*=================================================================*/
IXML_Document *
iengine_ixmlParseBuffer( IN const char *buffer )
{
    IXML_Document *doc = NULL;

    iengine_ixmlParseBufferEx( buffer, &doc );
    return doc;
}

/*================================================================
*   iengine_ixmlCloneDOMString
*       Clones a DOM String.
*       External function.
*
*=================================================================*/
DOMString
iengine_ixmlCloneDOMString( IN const DOMString src )
{
    if( src == NULL ) {
        return NULL;
    }

    return ( iengine_Parser_strdup( src ) );
}

/*================================================================
*   iengine_ixmlFreeDOMString
*       Frees a DOM String.
*       External function.
*
*=================================================================*/
void
iengine_ixmlFreeDOMString( IN DOMString buf )
{
    if( buf != NULL ) {
        IENG_FREE( buf );
    }
}
