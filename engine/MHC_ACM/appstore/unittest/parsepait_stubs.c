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
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  Catalog management unit test
*  File Name           :  appcatalog_stubs.c
*  Author              :  Anil Chatty, Anusha Raykar
*  Originated          :
*
*  Description         :  stubs to functions accessed by appcatalog.c.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>

#include "type.h"
#include "apitype.h"
#include "appinfo.h"
#include "string.h"

#include "api_ffs.h"
#include "ixml.h"
#include "datasource.h"
#include "appcatalog.h"
#include "apiofs.h"

/* These are the flags used to cover different scenarios of the API */
int malloc_flag	= 0;
int node_flag = 0;
int nodeName_flag = 0;
int parse_flag = 0;
int child_flag = 0;
int common_flag = 0;

/* reason to keep as global : To free the memory from test file*/
IXML_NamedNodeMap *gp_xmlnode = NULL;
UBYTE *gp_str = NULL;
IXML_NodeList *gp_list = NULL;
AppInfoList* gp_applist = NULL;


/* ---------------------- Stubbed methods ------------------ */

void* APIMalloc(size_t size);
void APIFree(void *ptr);


void* APIMalloc(size_t size)
{
	void *ptr = NULL;
	
	if(malloc_flag == 0)
	{
		ptr = malloc(size);
		printf("\nstub:: allocated 0x%x\n",ptr);
		return ptr;
	}
	else
	{
		return NULL;
	}	
}

void APIFree(void *ptr)
{
	printf("\nstub:: freeing 0x%x\n",ptr);
	free(ptr);
}

void CloneString(char** dst,char* src)
{
	return;
}

FFS_ERROR APIFFS_CreateDirectory(UBYTE *dir_name)
{
	return 0;
}
FFS_ERROR APIFFS_Delete(const UBYTE *filename)
{
	return 0;
}
FFS_ERROR APIFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                          const BOOLEAN create,  ULONG *file_id, const ULONG open_flag)
{
	return FFS_ERR_OK;
}
FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset,const UBYTE *data, const ULONG length,const ULONG write_flag)
{
	return 0;
}
FFS_ERROR APIFFS_Close(const ULONG file_id)
{
	return 0;
}


FFS_ERROR APIFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id, ULONG *file_size)
{
	*file_size = 10;
	
	return FFS_ERR_OK;
}

FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset,UBYTE *data,  ULONG * length)
{
	return FFS_ERR_OK;
}

IXML_NamedNodeMap *iengine_ixmlNode_getAttributes(  IXML_Node * nodeptr )
{
	if(common_flag == 2)
	{	
		gp_xmlnode = (IXML_NamedNodeMap *)APIMalloc(sizeof(IXML_NamedNodeMap));
		return gp_xmlnode;
	}
	else
	{
		return NULL;
	}
}

IXML_Node * iengine_ixmlNamedNodeMap_getNamedItem( IN IXML_NamedNodeMap * nnMap, IN const char *name )
{
	return 0;
}
void iengine_ixmlNamedNodeMap_free( IXML_NamedNodeMap * nnMap )
{
	return;
}

const DOMString
iengine_ixmlNode_getNodeValue( IN IXML_Node * nodeptr )
{
	gp_str = (UBYTE*)APIMalloc(sizeof(char) * 10);

	if(node_flag != 0)
	{
		switch(node_flag)
		{
			case 1:				
				strcpy((char *)gp_str, "23x4567");
				return (DOMString)gp_str;

			case 2:
				strcpy((char *)gp_str, "Flash");
				return (DOMString)gp_str;
			case 3:
				strcpy((char *)gp_str, "HTTP");
				return (DOMString)gp_str;		
			case 4:
				strcpy((char *)gp_str, "DSMCC");
				return (DOMString)gp_str;	
			case 5:
				strcpy((char *)gp_str, "234567");
				return (DOMString)gp_str;
			case 6:
				strcpy((char *)gp_str, "23");
				return (DOMString)gp_str;

		}

	}	

	return NULL;
}

IXML_Node *
iengine_ixmlNode_getFirstChild( IN IXML_Node * nodeptr )
{
	IXML_Node *child;

	switch((int)nodeptr)
		{
		case 0X10:
			child = (IXML_Node *)0X11;			
			return child;
		case 0X12:
			child = (IXML_Node *)0X12;			
			return child;		
		case 0X13:
			child = (IXML_Node *)0X16;
			return child;
		case 0X16:
			if(child_flag == 1)
			{
				return NULL;
			}
			else
			{
				child = (IXML_Node *)0X17;
				return child;
			}
		default:
			return NULL;
		}
}

IXML_Node *
iengine_ixmlNode_getNextSibling( IN IXML_Node * nodeptr )
{
	IXML_Node *child;
	
	switch((int)nodeptr)
		{
		case 0X12:
			child = (IXML_Node *)0X13;			
			return child;
		case 0X13:
			child = (IXML_Node *)0X14;			
			return child;		
		case 0X14:
			child = (IXML_Node *)0X15;			
			return child;	
		}
	return NULL;
}

const DOMString
iengine_ixmlNode_getNodeName( IN IXML_Node * nodeptr )
{
	gp_str = (UBYTE*)APIMalloc(sizeof(char) * 15);

	if(nodeName_flag != 0)
	{
		switch(nodeName_flag)
		{
			case 1:
				return strcpy((char *)gp_str, "INVALID_PAIT");
			case 2:
				return strcpy((char *)gp_str, "start_object");
			case 3:
				return strcpy((char *)gp_str, "root_directory");
			case 4:
				return strcpy((char *)gp_str, "URI");
			case 5:
				return strcpy((char *)gp_str, "filelist");		
			case 6:
				return strcpy((char *)gp_str, "transport");			
			case 7:
				return strcpy((char *)gp_str, "default_param");
			case 8:
				return strcpy((char *)gp_str, "servicelist");
			case 9:
				return strcpy((char *)gp_str, "private_data");
			case 10:
				return strcpy((char *)gp_str, "name");
			case 11:
				return strcpy((char *)gp_str, "description");
			case 12:
				return strcpy((char *)gp_str, "icon");
			case 13:
				return strcpy((char *)gp_str, "file");
				
		}
	}
	else
	{
		switch((int)nodeptr)
		{
			case 0X10:			
				strcpy((char *)gp_str, "applications");
				return (DOMString)gp_str;
			case 0X11:
				strcpy((char *)gp_str, "application");
				return (DOMString)gp_str;
			case 0X12:
				strcpy((char *)gp_str, "editorial");
				return (DOMString)gp_str;		
			case 0X13:			
				strcpy((char *)gp_str, "signaling");
				return (DOMString)gp_str;
			case 0X14:
				strcpy((char *)gp_str, "storage");
				return (DOMString)gp_str;
			case 0X15:
				strcpy((char *)gp_str, "profile");
				return (DOMString)gp_str;	
			case 0X16:
				strcpy((char *)gp_str, "PAIT");
				return (DOMString)gp_str;	
		}
	}
	return NULL;
	
}

IXML_Node * iengine_ixmlNodeList_item( IXML_NodeList * nList,
                   unsigned long indexx )
{
	return NULL;
}

unsigned long iengine_ixmlNodeList_length( IN IXML_NodeList * nList )
{
	return 1;
}


IXML_NodeList * iengine_ixmlNode_getChildNodes( IN IXML_Node * nodeptr )
{
	if(child_flag == 2)
	{
		gp_list = (IXML_NodeList *)APIMalloc(sizeof(IXML_NodeList));
		gp_list->nodeItem = (IXML_Node *)APIMalloc(sizeof(IXML_Node));
		return gp_list;
	}
	return NULL;
}

void iengine_ixmlNodeList_free( IN IXML_NodeList * nList )
{
	return;
}

STATUS LocalDataSource_Open()
{
	return OK;
}

STATUS LocalDataSource_DeleteOrphanFiles()
{
	return OK;
}

STATUS LocalDataSource_Close()
{
	return OK;
}

ListError AppInfoList_Create(AppInfoList** list)
{
	gp_applist = APIMalloc(sizeof(AppInfoList));
	if(gp_applist == NULL || common_flag == 1 || malloc_flag == 1)
	{
		*list = NULL;
		return LIST_NULL;
	}

	*list = gp_applist;
	return LIST_OK;
	
}

ListError AppInfoList_AddElement(AppInfoList* list,ApplicationInfo* appInfo)
{
	return 0;
}

void iengine_ixmlRelaxParser(char errorChar)
{
	return;
}

int iengine_ixmlParseBufferEx( IN const char *buffer, IXML_Document ** retDoc )
{
	if(parse_flag == 1)
	{
		return 1;	
	}
	else if(parse_flag == 2)
	{
		return 0;	
	}
	else if(parse_flag == 3)
	{
		*retDoc = (IXML_Document *)0X200;
		return 0;	
	}
	else
	{			
		*retDoc = (IXML_Document *)0X13;
		return 0;
	}
}

void iengine_ixmlDocument_free( IN IXML_Document * doc )
{
	return;
}

STATUS APISendSelfEvent(unsigned long event, void *payload, int payload_length)
{
	return OK;
}