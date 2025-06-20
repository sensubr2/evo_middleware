/* ***************************************************************************
*  Copyright (c) 2001-2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XMLParser Engine
*  Task/Module Name    :  iEngine wrapper for iXML XMLParser.
*  File Name           :  xmldom.c
*  Author              :  Mazahir Andaleeb
*  Originated          :  Mazahir Andaleeb
*
*  Description         :  iEngine wrapper for iXML XMLParser.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.27  $$Author:     $$Date:    $
*
**************************************************************************** */

/* ****************************************************************************

  Includes

**************************************************************************** */

#include "type.h"
#ifdef FEATURE_XMLDOM_PARSER
#include "apitype.h"
#include "apiofs.h"
#include "api_cmm.h"

#include "applog.h"
#include "ixml.h"
#include "api_xmldom.h"
#include "ieng_cfg.h"


#if (defined _DEBUG  || defined WIN32)
    #define IENG_DBG(params)  IENG_XMLDOM_DBG(params)
#else
    #define IENG_DBG(params)
#endif


STATUS APIXMLDomLoadData( IXML_Document **doc, UBYTE *buffer )
{
    STATUS rc = IXML_FAILED;
	IENG_ENTRY_DBG((" APIXMLDomLoad "));

	iengine_ixmlRelaxParser ( XMLPARSER_RELAX_LEVEL );

	rc = iengine_ixmlParseBufferEx( (const char *)buffer, doc );

	IENG_EXIT_DBG((" APIXMLDomLoad "));
    return rc;
}

extern int mem_status;
STATUS APIXMLDomUnLoadData( IXML_Document *doc )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomLoad "));

	iengine_ixmlDocument_free( doc );

	IENG_EXIT_DBG((" APIXMLDomLoad "));
    return rc;
}

STATUS APIXMLDomDocumentElement( IXML_Document* doc, IXML_Node **node )
{
    STATUS rc = ERR_XMLDOM_DATA_NOT_AVAILABLE;
	IXML_NodeList *nodeList = NULL;
	IXML_Node *tmpNode = NULL;

	IENG_ENTRY_DBG((" APIXMLDomDocumentElement "));

	nodeList = iengine_ixmlDocument_getElementsByTagName( doc, ( char * )"*" );

	if( nodeList != NULL )
	{
		tmpNode = iengine_ixmlNodeList_item( nodeList, 0 );
		if( tmpNode )
	 	{
            *node = tmpNode;
			rc = IXML_SUCCESS;
        }
		else
		{
			*node = NULL;
		}
		iengine_ixmlNodeList_free( nodeList );
    }

	IENG_EXIT_DBG((" APIXMLDomDocumentElement "));
    return rc;
}

STATUS APIXMLDomGetElementByTagName( IXML_Document *doc, const UBYTE *tagId, IXML_NodeList **nodeList )
{
    STATUS rc = ERR_XMLDOM_DATA_NOT_AVAILABLE;
	IXML_NodeList *tmpNode = NULL;
	IENG_ENTRY_DBG((" APIXMLDomGetElementByTagName "));

	tmpNode = iengine_ixmlDocument_getElementsByTagName( doc, (const char *)tagId );
	if( tmpNode )
	{
		*nodeList = tmpNode;
		rc = IXML_SUCCESS;
	}
	else
	{
		*nodeList = NULL;
	}

	IENG_EXIT_DBG((" APIXMLDomGetElementByTagName "));
	return rc;
}

static ULONG XMLDomMemoryUsage( IN IXML_Node * nodeptr )
{
	IXML_Element *element = NULL;
	ULONG internal_memory = 0;

	IENG_ENTRY_DBG((" XMLDomMemoryUsage "));

	if( nodeptr != NULL )
	{
		if(nodeptr->firstChild != NULL)
		{
			internal_memory += XMLDomMemoryUsage( nodeptr->firstChild );
		}
		if(nodeptr->nextSibling != NULL)
		{
			internal_memory += XMLDomMemoryUsage( nodeptr->nextSibling );
		}
		if(nodeptr->firstAttr != NULL)
		{
			internal_memory += XMLDomMemoryUsage( nodeptr->firstAttr );
		}

		{
			internal_memory+=sizeof(IXML_Node);
			if ( nodeptr->nodeName != NULL )
			{
				internal_memory+=strlen( (const char *)nodeptr->nodeName );
				internal_memory++;
			}
			if ( nodeptr->nodeValue != NULL )
			{
				internal_memory+=strlen( (const char *)nodeptr->nodeValue );
				internal_memory++;
			}
			if ( nodeptr->namespaceURI != NULL )
			{
				internal_memory+=strlen( (const char *)nodeptr->namespaceURI );
				internal_memory++;
			}
			if ( nodeptr->prefix != NULL )
			{
				internal_memory+=strlen( (const char *)nodeptr->prefix );
				internal_memory++;
			}
			if ( nodeptr->localName != NULL )
			{
				internal_memory+=strlen( (const char *)nodeptr->localName );
				internal_memory++;
			}
			if( nodeptr->nodeType == eELEMENT_NODE )
			{
				element = ( IXML_Element * ) nodeptr;
				internal_memory+=strlen( (const char *)element->tagName );
				internal_memory++;
			}
		}

	}
	IENG_EXIT_DBG((" XMLDomMemoryUsage "));
	return internal_memory;
}

STATUS APIXMLDomMemoryUsage( IXML_Document *doc, ULONG *memInternals)
{
	STATUS rc = ERR_XMLDOM_DATA_NOT_AVAILABLE;
	ULONG   internal = 0;
	IENG_ENTRY_DBG((" APIXMLDomMemoryUsage "));

	internal = XMLDomMemoryUsage((IXML_Node *) doc);
	if(internal != 0)
	{
		*memInternals = internal;
		rc = IXML_SUCCESS;
	}

	IENG_EXIT_DBG((" APIXMLDomMemoryUsage "));
	return rc;
}

STATUS APIXMLDomNodeName( IXML_Node * node, UBYTE *buffer, ULONG *bufferMaxLen )
{
    STATUS rc = ERR_XMLDOM_DATA_NOT_AVAILABLE;
	const UBYTE *string = NULL;
	ULONG sourceLen = 0;
	IENG_ENTRY_DBG((" APIXMLDomNodeName "));

	string = (const UBYTE *)iengine_ixmlNode_getNodeName( node );
	if( string != NULL )
	{
		sourceLen = strlen( (const char *)string );

		if( sourceLen <= *bufferMaxLen )
		{
			strcpy( (char *)buffer, (const char *)string );
			rc = IXML_SUCCESS;
		}
		else
		{
			rc = ERR_XMLDOM_STRING_TOO_BIG;
		}
	}

	IENG_EXIT_DBG((" APIXMLDomNodeName "));
    return rc;
}

STATUS APIXMLDomNodeValue( IXML_Node * node, UBYTE *buffer, ULONG *bufferMaxLen )
{
    STATUS rc = ERR_XMLDOM_DATA_NOT_AVAILABLE;
	const UBYTE *string = NULL;
	ULONG sourceLen = 0;

	IENG_ENTRY_DBG((" APIXMLDomNodeValue "));

	string = (const UBYTE *)iengine_ixmlNode_getNodeValue( node );

	if( string != NULL )
	{
		sourceLen = strlen( (const char *)string );

		if( sourceLen <= *bufferMaxLen )
		{
			strcpy((char *)buffer, (const char *)string);
			rc = IXML_SUCCESS;
		}
		else
		{
			rc = ERR_XMLDOM_STRING_TOO_BIG;
		}
	}

	IENG_EXIT_DBG((" APIXMLDomNodeValue "));

    return rc;
}

STATUS APIXMLDomNodeNextSibling( IXML_Node * node, IXML_Node **next )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodeNextSibling "));

	*next = iengine_ixmlNode_getNextSibling( node );

	IENG_EXIT_DBG((" APIXMLDomNodeNextSibling "));
    return rc;
}

STATUS APIXMLDomNodeLastChild( IXML_Node * node, IXML_Node ** lastChild )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodeLastChild "));

	*lastChild = iengine_ixmlNode_getLastChild( node );

	IENG_EXIT_DBG((" APIXMLDomNodeLastChild "));
    return rc;
}

STATUS APIXMLDomNodeFirstChild( IXML_Node * node, IXML_Node ** firstChild )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodeFirstChild "));

	*firstChild = iengine_ixmlNode_getFirstChild( node );

	IENG_EXIT_DBG((" APIXMLDomNodeFirstChild "));
    return rc;
}

STATUS APIXMLDomNodeChildren( IXML_Node * node, IXML_NodeList** nodeList )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodeChildren "));

	*nodeList = iengine_ixmlNode_getChildNodes( node );

	IENG_EXIT_DBG((" APIXMLDomNodeChildren "));
    return rc;
}

STATUS APIXMLDomNodeAttributes( IXML_Node * node, IXML_NamedNodeMap** nodeMap )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodeAttributes "));

	*nodeMap = iengine_ixmlNode_getAttributes( node );

	IENG_EXIT_DBG((" APIXMLDomNodeAttributes "));
    return rc;
}

STATUS APIXMLDomNodeType( IXML_Node * node, IXML_NODE_TYPE *type )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodeType "));

	*type = iengine_ixmlNode_getNodeType( node );

	IENG_EXIT_DBG((" APIXMLDomNodeType "));
    return rc;
}

STATUS APIXMLDomNodeParent( IXML_Node * node, IXML_Node ** parent )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodeParent "));

	*parent = iengine_ixmlNode_getParentNode( node );

	IENG_EXIT_DBG((" APIXMLDomNodeParent "));
    return rc;
}

STATUS APIXMLDomNodePrevSibling( IXML_Node * node, IXML_Node ** sibling )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodePrevSibling "));

	*sibling = iengine_ixmlNode_getPreviousSibling( node );

	IENG_EXIT_DBG((" APIXMLDomNodePrevSibling "));
    return rc;
}

STATUS APIXMLDomNodeHasChildren( IXML_Node * node, BOOLEAN *bHasChildren )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodeHasChildren "));

	*bHasChildren = iengine_ixmlNode_hasChildNodes( node );

	IENG_EXIT_DBG((" APIXMLDomNodeHasChildren "));
    return rc;
}

STATUS APIXMLDomNodeListItem( IXML_NodeList * nList, ULONG item_index, IXML_Node**item )
{
    STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodeListItem "));

	*item = iengine_ixmlNodeList_item( nList, item_index );

	IENG_EXIT_DBG((" APIXMLDomNodeListItem "));
    return rc;
}


STATUS APIXMLDomNodeListLength( IXML_NodeList* nList, ULONG *length )
{
	STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNodeListLength "));

	*length = iengine_ixmlNodeList_length ( nList );

	IENG_EXIT_DBG((" APIXMLDomNodeListLength "));
	return rc;
}

STATUS APIXMLDomReleaseNodeList( IXML_NodeList* nList )
{
	STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomReleaseNodeList "));

	iengine_ixmlNodeList_free( nList );

	IENG_EXIT_DBG((" APIXMLDomReleaseNodeList "));
	return rc;
}


STATUS APIXMLDomNamedNodeMapLength( IXML_NamedNodeMap* nnMap, ULONG *length )
{
	STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNamedNodeMapLength "));

	*length = iengine_ixmlNamedNodeMap_getLength ( nnMap );

	IENG_EXIT_DBG((" APIXMLDomNamedNodeMapLength "));
	return rc;
}

STATUS APIXMLDomNamedNodeMapNamedItem( IXML_NamedNodeMap* nnMap, const UBYTE *name, IXML_Node**item )
{
	STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNamedNodeMapNamedItem "));

	*item = iengine_ixmlNamedNodeMap_getNamedItem( nnMap, (const char *)name );

	IENG_EXIT_DBG((" APIXMLDomNamedNodeMapNamedItem "));
	return rc;
}

STATUS APIXMLDomNamedNodeMapItem( IXML_NamedNodeMap* nnMap, ULONG item_index, IXML_Node**item )
{
	STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomNamedNodeMapItem "));

	*item = iengine_ixmlNamedNodeMap_item( nnMap, item_index );

	IENG_EXIT_DBG((" APIXMLDomNamedNodeMapItem "));
	return rc;
}

STATUS APIXMLDomReleaseNamedNodeMap( IXML_NamedNodeMap* nnMap )
{
	STATUS rc = IXML_SUCCESS;
	IENG_ENTRY_DBG((" APIXMLDomReleaseNamedNodeMap "));

	iengine_ixmlNamedNodeMap_free( nnMap );

	IENG_EXIT_DBG((" APIXMLDomReleaseNamedNodeMap "));
	return rc;
}

STATUS APIXMLDomElementAttributeNode( IXML_Node * node, const UBYTE *att_name, IXML_Node ** result )
{
	STATUS rc = ERR_XMLDOM_DATA_NOT_AVAILABLE;
	IXML_NamedNodeMap *att =   NULL;
	IXML_Node *att_node		=	NULL;
	ULONG nm_len = 0, nmt = 0;

	IENG_ENTRY_DBG((" APIXMLDomElementAttributeNode "));

	rc = APIXMLDomNodeAttributes( node, &att );
	rc |= APIXMLDomNamedNodeMapLength( att, &nm_len );

	if( rc == IXML_SUCCESS )
	{
		rc = ERR_XMLDOM_DATA_NOT_AVAILABLE;
		for(nmt = 0; nmt < nm_len; nmt++)
		{
			rc = APIXMLDomNamedNodeMapItem( att, (ULONG)nmt, &att_node );

			if( att_node )
			{
				const char* name = (const char*)iengine_ixmlNode_getNodeName( att_node );
				if( strncmp((const char*)name, (const char*)att_name, strlen( (const char*)att_name ) ) == 0 )
				{
					*result = att_node;
					rc = IXML_SUCCESS;
					break;
				}
			}
		}
	}

	if( att != NULL )
	{
		APIXMLDomReleaseNamedNodeMap( att );
	}

	IENG_EXIT_DBG((" APIXMLDomElementAttributeNode "));
	return rc;
}


/* ****************************************************************************
**************************************************************************** */

#endif      /* FEATURE_XMLDOM_PARSER */

/* ****************************************************************************

  E N D   O F   S O U R C E

**************************************************************************** */
