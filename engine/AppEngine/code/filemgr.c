/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  File manager                                        *
*  File Name           :  filemanager.c                                       *
*  Author              :  Akash R                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of file manager    *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
******************************************************************************/

#include "type.h"
#include <string.h>
#include <stdlib.h>
#include "apievent.h"
#include "apitype.h"
#include "apiofs.h"

#include "ofs.h"
#include "appeng_mutex.h"
#include "filemgr.h"

#if (defined _DEBUG || defined WIN32)
#define EPGE_DBG(params)
#else
#define EPGE_DBG(params)
#endif


#define MAX_OPEN_NODES	(100)
#define DSMCC_SCHEME_LENGTH (6)
#define DSMCC_SCHEME_NAME "dsmcc:"

/* all struct definitions */
typedef struct _file_node
{
    OBJ_TAG obj_tag;
    UBYTE* obj_ptr;
    ULONG obj_size;
    ULONG offset;
    struct _file_node *next;
}FILE_NODE;

typedef struct _obj_node
{
    OBJ_TAG obj_tag;
    struct _obj_node *next;
}OBJ_NODE;

static FILE_NODE free_nodes[MAX_OPEN_NODES];
static FILE_NODE* f_list_free_nodes_head = NULL;
static FILE_NODE* f_list_active_nodes_head = NULL;
static OBJ_NODE* f_list_obj_node_head = NULL;

static void AddObjectNode(OBJ_TAG obj_tag)
{
    OBJ_NODE *objNode;
    objNode = (OBJ_NODE*)malloc(sizeof(OBJ_NODE));
    if(objNode != NULL)
    {
        objNode->obj_tag = obj_tag;
        objNode->next= f_list_obj_node_head;
        f_list_obj_node_head =objNode;
    }
    return;
}

static void DeleteObjectNode(OBJ_TAG obj_tag)
{
    OBJ_NODE *curr, *prev;
    curr=f_list_obj_node_head;
    while(curr != NULL)
    {
        if(curr->obj_tag == obj_tag)
        {
            if(curr==f_list_obj_node_head)
            {
                f_list_obj_node_head = curr->next;
            }
            else
            {
                prev->next=curr->next;
            }
            free(curr);
            return;
        }
        else
        {
            prev=curr;
            curr= curr->next;
        }
    }
    return;
}

static BOOLEAN IsObjectNodeValid(OBJ_TAG obj_tag)
{
    BOOLEAN status = FALSE;
    OBJ_NODE *curr = f_list_obj_node_head;
    while(curr != NULL)
    {
        if(curr->obj_tag == obj_tag)
        {
            status = TRUE;
            break;
        }
        curr = curr->next;
    }
    return status;
}

static FILE_NODE* GetNodeFromFreeList()
{
	static UBYTE i = 0;
	FILE_NODE* node = NULL;
	if (f_list_free_nodes_head != NULL)
	{
		node = f_list_free_nodes_head;
		f_list_free_nodes_head = f_list_free_nodes_head->next;
	}
	else
	{
		if ( i < MAX_OPEN_NODES )
		{
			node = &free_nodes[i];
			i++;
		}
	}

	return node;
}

static void AddNodeToActiveList(FILE_NODE* node )
{
	node->next = f_list_active_nodes_head;
	f_list_active_nodes_head = node;
}

static FILE_NODE* RemoveNodeFromActiveList(OBJ_TAG tag)
{
	FILE_NODE *prev_node = NULL, *node = NULL;

	node = f_list_active_nodes_head;
	prev_node = f_list_active_nodes_head;

	while ( node != NULL )
	{
		if (node->obj_tag == tag )
		{
			prev_node->next = node->next;
			break;
		}

		prev_node = node;
		node = node->next;
	}

	return node;
}

static void AddNodeToFreeList(FILE_NODE* node)
{
	node->next = f_list_free_nodes_head;
	f_list_free_nodes_head = node;
}

static FILE_NODE* FindNodeInActiveList(OBJ_TAG tag)
{
	FILE_NODE* node = NULL;

	node = f_list_active_nodes_head;

	while ( node != NULL )
	{
		if (node->obj_tag == tag )
		{
			break;
		}

		node = node->next;
	}

	return node;
}

static void CreateFileNode(void* payload)
{
	FILE_NODE* node;

	FM_MODULE_LOCK;

	node = GetNodeFromFreeList();

	node->obj_ptr  = ((PL_OFS_OBJECT_ACQUIRED*)payload)->obj_ptr;
	node->obj_tag  = ((PL_OFS_OBJECT_ACQUIRED*)payload)->object_tag;
	node->obj_size = ((PL_OFS_OBJECT_ACQUIRED*)payload)->object_size;
	node->offset = 0;

	AddNodeToActiveList(node);

	FM_MODULE_UNLOCK;
}

static BOOLEAN IsObjTypeDSMCC(UBYTE *object_name)
{
	UBYTE i;
	BOOLEAN ret_value = TRUE;
	for (i=0;i<DSMCC_SCHEME_LENGTH;i++)
	{
		if ( tolower (object_name[i]) != DSMCC_SCHEME_NAME[i])
	    {
	    	ret_value = FALSE;
			break;
		}
	}

	return ret_value;
}

/*****************************************************************************
*
* Function Name :   FM_Open
*
* Description   :   Open the Requested File
*
* Parameters    :   [in] object_name
*                   [in] mode
*                   [in] size - Size of the file to read
*                   [out] object_tag - handler
*
* Returns       :  SUCCESS - File closed successfully.
                        ERROR - Error on File Close
*****************************************************************************/
STATUS FM_Open(const UBYTE *object_name, UBYTE *open_mode, ULONG size, OBJ_TAG *object_tag)
{
	STATUS status = ERROR;

	status = APIOfsObjectOpen(object_name, open_mode, size, object_tag);

	if (status == OK)
	{
		if(FALSE == IsObjectNodeValid(*object_tag))
		{
			AddObjectNode(*object_tag);
		}

		if (IsObjTypeDSMCC(object_name) == TRUE)
		{	/* For DSMCC objects open, there are 2 cases:
		     * 1. Open an already downloaded object
		     * 2. Try to open an object which has to be downloaded.
		     * In either case, core response is via an event posting mechanism,
		     * i.e., it is async in nature. So, it is better to post appropriate
		     * response to the caller. */
			status = STATUS_ASYNCHRONOUS;
		}
	}

	return status;
}

/*****************************************************************************
*
* Function Name :   FM_Read
*
* Description   :   Read the file according to mask_id
*
* Parameters    :   [in]   mask_id   - the file handler returned from ENGAPIDownloadRemoteFile
*                         [out] buffer    - output buffer
*                         [in]   bytes_to_read - size of the bytes to read from the file
*                         [out] bytes_read - size read from the file
*
* Returns       :   STATUS - OK for success,
*                                      ERROR for Failure
*****************************************************************************/

STATUS FM_Read(OBJ_TAG object_tag, UBYTE *buffer, ULONG bytes_to_read, ULONG *bytes_read)
{

    STATUS status = ERROR;
    FILE_NODE *node = NULL;

    FM_MODULE_LOCK;

    if( (buffer != NULL)&&
        (bytes_to_read>0) )
    {
        node = FindNodeInActiveList(object_tag);

        if(node)
        {
            if(node->obj_size <= (node->offset + bytes_to_read))
            {
                *bytes_read = node->obj_size - node->offset;
            }
            else
            {
                *bytes_read = bytes_to_read;
            }

            memcpy(buffer, (node->obj_ptr + node->offset), *bytes_read);
            node->offset += *bytes_read;
            status = OK;
        }
    }

    FM_MODULE_UNLOCK;

    return status;
}

/*****************************************************************************
*
* Function Name :   FM_Close
*
* Description   :   Close the file and Delete the reference node according to the mask_id
*
* Parameters    :   [in] mask_id - the file handler
*
* Returns       :   N/A
*****************************************************************************/
STATUS FM_Close(OBJ_TAG object_tag)
{
    STATUS status = ERROR;
    FILE_NODE *node = NULL;

    EPGE_DBG(("FM_Close"));

    FM_MODULE_LOCK;

    DeleteObjectNode(object_tag);

    node = RemoveNodeFromActiveList(object_tag);

    if(node)
    {
		node->obj_ptr = NULL;
		node->obj_size = 0;
		node->obj_tag = (OBJ_TAG)NULL;
		node->offset = 0;

		AddNodeToFreeList(node);
    }

    FM_MODULE_UNLOCK;

    return status;
}

STATUS FM_EventHandler( ULONG event, void *payload)
{
    STATUS status = STATUS_CONTINUE;
    OFS_FILE_ACQUIRED_STATUS pld = {0};

    if (payload != NULL)
    {
        switch(event)
        {
            case EV_OFS_OBJECT_ACQUIRED:
            {
				if(TRUE == IsObjectNodeValid(((PL_OFS_OBJECT_ACQUIRED*)payload)->object_tag))
				{
					CreateFileNode(payload);
					pld.status = OFS_FILE_OBJECT_ACQUIRED;
					pld.object_tag = ((PL_OFS_OBJECT_ACQUIRED*)payload)->object_tag;
					pld.size = ((PL_OFS_OBJECT_ACQUIRED*)payload)->object_size;
				}
                break;
            }

            case EV_OFS_OBJECT_NOT_ACQUIRED:
            {
				if(TRUE == IsObjectNodeValid(((PL_OFS_OBJECT_ACQUIRED*)payload)->object_tag))
				{
					pld.status = OFS_FILE_OBJECT_NOT_ACQUIRED;
					pld.object_tag = ((PL_OFS_OBJECT_ACQUIRED*)payload)->object_tag;
					pld.size = (ULONG)NULL;
				}
                break;
            }

            default:
                break;
        }
#ifdef ENABLE_OFS
        OFS_NotifyToClient(pld);
#endif
    }
    else
    {
        EPGE_DBG(("FM_EventHandler : invalid payload!!!!"));
    }


    EPGE_DBG(("FM_EventHandler, status is [0x%08X]", status));

    return status;
}

