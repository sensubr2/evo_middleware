/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>
#include <sys/mman.h>
#include "ipc_wrapper_private.h"
#include "ipc_wrapper.h"
#include "ipc_tl_client.h"
#include "memman_api.h"
#include "systemutil_dlist.h"

/** @brief Global variables */
extern MEMMAN_API_MemoryPoolHandle *g_IPC_WRAPPER_mempool;
extern DIAG_LOG_uiSegmentId_t g_IPC_WRAPPER_segment;
extern SYSTEMUTIL_CTX_Context g_IPC_WRAPPER_context;

/**
 * @link IPC_DlistNodeAppend() IPC_DlistNodeAppend() @endlink
 */
SYSTEM_STATUS IPC_DlistNodeAppend(SYSTEMUTIL_DLIST_List_t list, void *data)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    IPC_WRAPPER_DBG_DECLARE("IPC_DlistNodeAppend");

    /*Create new node*/
    if (SYSTEMUTIL_DLIST_NodeCreate(&node,
                                    g_IPC_WRAPPER_context,
                                    data) == SYSTEMUTIL_STATUS_OK)
    {
        /* Append new node */
        if (SYSTEMUTIL_DLIST_Append(list, node) == SYSTEMUTIL_STATUS_OK)
        {
            status = IPC_WRAPPER_STATUS_OK;
            IPC_WRAPPER_DBG_INFO(("Successfully appended new node to the list"));
        }
        else
        {
            /* Destroy the node as we failed to append */
            (void)SYSTEMUTIL_DLIST_NodeDestroy(node);
            IPC_WRAPPER_DBG_ERROR(("Failed to append new node"));
        }
    }

    return status;
}

/**
 * @link IPC_DList_NodeDataDel() IPC_DList_NodeDataDel() @endlink
 */
SYSTEM_STATUS IPC_DList_NodeDataDel(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t data_node)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_OK;
    IPC_WrapperListNode_struct *list_node_data = NULL;

    IPC_WRAPPER_DBG_DECLARE("IPC_DList_NodeDataDel");

    /* Get node data */
    list_node_data = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(data_node);
    if (list_node_data != NULL)
    {
        if(SYSTEMUTIL_DLIST_Remove(list, data_node) != SYSTEMUTIL_STATUS_OK)
        {
            IPC_WRAPPER_DBG_ERROR(("Could not remove the node from dlist"));
            status = IPC_WRAPPER_STATUS_ERROR;
        }
        else
        {
            IPC_WRAPPER_DBG_INFO(("Removed the node successfully. Now clean up the data."));

            /* Free node data */
            switch(list_node_data->node_type)
            {
                case IPC_WrapperListNodeTypeServer:
                {
                    IPC_WrapperComponent_struct* comp_ref = (IPC_WrapperComponent_struct *)list_node_data->node_data;

                    IPC_WRAPPER_DBG_INFO(("Freeing the server node"));

                    status = IPC_WRAPPER_ServerCloseConnection(comp_ref);
                }
                break;

                case IPC_WrapperListNodeTypeServerInterface:
                {
                    IPC_WrapperInterface_struct* comp_if_ref = (IPC_WrapperInterface_struct *)list_node_data->node_data;

                    IPC_WRAPPER_DBG_INFO(("Freeing the server interface node"));

                    /* Free the memory */
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool,
                                                 comp_if_ref->interfaceName);
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, comp_if_ref);
                }
                break;

                case IPC_WrapperListNodeTypeClientCompRef:
                {
                    IPC_WrapperClientCompRef_struct* client_comp_ref = (IPC_WrapperClientCompRef_struct *)list_node_data->node_data;
                    IPC_WrapperClientComponentInterfaceRef_struct* client_comp_if_ref = NULL;
                    SYSTEMUTIL_DLIST_ListNode_t list_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                    SYSTEMUTIL_DLIST_ListNode_t next_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                    IPC_WrapperListNode_struct *node = NULL;

                    IPC_WRAPPER_DBG_INFO(("Freeing the client component reference node"));

                    /* Go through the interface list and close the active connections */
                    if (client_comp_ref->interfaces != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                    {
                        next_node = SYSTEMUTIL_DLIST_First(client_comp_ref->interfaces);

                        while(next_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                        {
                            list_node = next_node;
                            next_node = SYSTEMUTIL_DLIST_Next(client_comp_ref->interfaces, list_node);

                            /* Get node data */
                            node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                            client_comp_if_ref = (IPC_WrapperClientComponentInterfaceRef_struct *)(node->node_data);

                            if(IPC_WRAPPER_ClientCloseConnection(client_comp_ref, client_comp_if_ref, true) != IPC_WRAPPER_STATUS_OK)
                            {
                                IPC_WRAPPER_DBG_ERROR(("Unable to close the connection with comp idx %x and interface idx %x", client_comp_ref->index, client_comp_if_ref->index ));
                                status = IPC_WRAPPER_STATUS_ERROR;
                            }
                            else
                            {
                                IPC_WRAPPER_DBG_INFO(("Closed the connection with comp idx %x and interface idx %x", client_comp_ref->index, client_comp_if_ref->index ));
                            }
                        }
                    }
                    /* Unmap the shared memory area and free the memory */
                    (void)munmap((void*)client_comp_ref->comp_mutex, sizeof(SYSTEMUTIL_THR_Mutex_t));
                    (void)SYSTEMUTIL_THR_MutexDestroy(&(client_comp_ref->read_mutex));
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, client_comp_ref);
                }
                break;

                case IPC_WrapperListNodeTypeClientCompRefInterface:
                {
                    IPC_WrapperClientComponentInterfaceRef_struct *client_comp_if_ref = (IPC_WrapperClientComponentInterfaceRef_struct *)list_node_data->node_data;

                    IPC_WRAPPER_DBG_INFO(("Freeing the client component reference interface node"));

                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, client_comp_if_ref);
                }
                break;

                case IPC_WrapperListNodeTypeClientServerRef:
                {
                    IPC_WrapperClientServerRef_struct *client_server_ref = (IPC_WrapperClientServerRef_struct *)list_node_data->node_data;

                    IPC_WRAPPER_DBG_INFO(("Freeing the client server reference node"));

                    /* No more references so close connection and free memory */
                    if (IPC_TL_STATUS_OK != IPC_TL_CLIENT_SendToSelf(client_server_ref->handle,
                                                                     IPC_WRAPPER_SHUTDOWN_THREAD,
                                                                     NULL,
                                                                     0U))
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to signal client control thread to shutdown"));
                        status = IPC_WRAPPER_STATUS_ERROR;
                    }
                    else
                    {
                        void * l_ret;
                        (void)SYSTEMUTIL_THR_Join(&(client_server_ref->thread), &l_ret);
                    }

                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, client_server_ref->serverName);
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, client_server_ref);

                }
                break;

                case IPC_WrapperListNodeTypeServerCompId:
                {
                    IPC_WrapperServerCompId_struct *server_comp_id_instance = list_node_data->node_data;

                    IPC_WRAPPER_DBG_INFO(("Server Comp ID node"));

                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, server_comp_id_instance);
                }
                break;

                case IPC_WrapperListNodeTypeQueueEvent:
                {
                    IPC_WrapperEventQueue_struct *event_instance = list_node_data->node_data;
                    IPC_WRAPPER_DBG_INFO(("Queue event node type"));
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, event_instance);
                }
                break;

                default:
                {
                    IPC_WRAPPER_DBG_WARN(("Unknown data type %x", list_node_data->node_type));
                    status = IPC_WRAPPER_STATUS_ERROR;
                }
                break;
            }

            /* Free the node itself */
            if (MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, list_node_data) != MEMMAN_API_STATUS_OK)
            {
                IPC_WRAPPER_DBG_ERROR(("Error occured while freeing the node"));
                status = IPC_WRAPPER_STATUS_ERROR;
            }
        }
    }

    /* Destroy node */
    if(status == IPC_WRAPPER_STATUS_OK)
    {
        /* We are done with freeing memory and removing node. Destory the node now */
        if (SYSTEMUTIL_DLIST_NodeDestroy(data_node) == SYSTEMUTIL_STATUS_OK)
        {
            IPC_WRAPPER_DBG_INFO(("Successfully destroyed dlist node"));
        }
        else
        {
            status = IPC_WRAPPER_STATUS_ERROR;
            IPC_WRAPPER_DBG_ERROR(("Unable to destroy the dlist node"));
        }
    }

    return status;
}

/**
 * @link IPC_DList_Remove() IPC_DList_Remove() @endlink
 */
SYSTEM_STATUS IPC_DList_Remove(SYSTEMUTIL_DLIST_List_t dlist)
{
    SYSTEMUTIL_DLIST_ListNode_t list_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t next_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool list_empty = false;
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_OK;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_DList_Remove");

    /*Destroy action list*/
    if (dlist != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        IPC_WRAPPER_DBG_INFO(("Removing the dlist"));
        next_node = SYSTEMUTIL_DLIST_First(dlist);

        while(next_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            list_node = next_node;
            next_node = SYSTEMUTIL_DLIST_Next(dlist, list_node);
            if (IPC_DList_NodeDataDel(dlist, list_node) != IPC_WRAPPER_STATUS_OK)
            {
                IPC_WRAPPER_DBG_ERROR(("Failed to free the node. Continue to free rest of list."));
                status = IPC_WRAPPER_STATUS_ERROR;
            }
        }

        if (SYSTEMUTIL_DLIST_IsEmpty(dlist, &list_empty) == SYSTEMUTIL_STATUS_OK)
        {
            if (list_empty == true)
            {
                /* Destroy the list */
                IPC_WRAPPER_DBG_INFO(("Destroy the dlist"));
                if(SYSTEMUTIL_DLIST_Destroy(dlist) != SYSTEMUTIL_STATUS_OK)
                {
                    IPC_WRAPPER_DBG_ERROR(("Unable to destroy the list!"));
                    status = IPC_WRAPPER_STATUS_OK;
                }
                else
                {
                    IPC_WRAPPER_DBG_INFO(("Destroyed the list successfully"));
                }
            }
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);
    return status;
}



/**
 * @link IPC_DList_FindListNode() IPC_DList_FindListNode() @endlink
 */
int32_t IPC_DList_FindListNode(const void *data, const void *key)
{
    int32_t ret = -1;
    IPC_WrapperListNode_struct *list_node = (IPC_WrapperListNode_struct *)data;

    DIAG_DECLARE_FUNCTION("IPC_DList_FindListNode");

    if((data == NULL) || (key == NULL))
    {
        IPC_WRAPPER_DBG_ERROR(("NULL pointer passed as parameter: data 0x%x, key 0x%x", data, key));
    }
    else
    {
        /* Check the node type */
        switch (list_node->node_type)
        {
            case IPC_WrapperListNodeTypeServer:
            {
                IPC_WrapperComponent_struct *server_comp = (IPC_WrapperComponent_struct *)(list_node->node_data);
                IPC_WrapperListSearchKey_struct *server_comp_key = (IPC_WrapperListSearchKey_struct *)key;

                if(server_comp_key->search_key_type == IPC_WrapperList_SearchKeyTypeIdx)
                {
                    if(server_comp_key->key_data.comp_idx == server_comp->comp_idx)
                    {
                        IPC_WRAPPER_DBG_INFO(("Found a match for index 0x%x", server_comp_key->key_data.comp_idx));
                        ret = 0;
                    }
                }
                else if (server_comp_key->search_key_type == IPC_WrapperList_SearchKeyTypeName)
                {
                    if (server_comp->name != NULL)
                    {
                        if (strcmp((const char*)server_comp->name, (const char*)server_comp_key->key_data.name) == 0)
                        {
                            ret = 0;
                            IPC_WRAPPER_DBG_INFO(("Found %s node in the server list", server_comp_key->key_data.name));
                        }
                    }
                }
                else
                {
                    IPC_WRAPPER_DBG_ERROR(("Unknown search key for server type"));
                }
            }
            break;

            case IPC_WrapperListNodeTypeServerInterface:
            {
                IPC_WrapperInterface_struct *server_interface = (IPC_WrapperInterface_struct *)(list_node->node_data);
                IPC_WrapperListSearchKey_struct *server_interface_key = (IPC_WrapperListSearchKey_struct *)key;

                if(server_interface_key->search_key_type == IPC_WrapperList_SearchKeyTypeIdx)
                {
                    if(server_interface_key->key_data.comp_idx == server_interface->interfaceIndex)
                    {
                        IPC_WRAPPER_DBG_INFO(("Found a match for index 0x%x", server_interface_key->key_data.comp_idx));
                        ret = 0;
                    }
                }
                else if (server_interface_key->search_key_type == IPC_WrapperList_SearchKeyTypeName)
                {
                    if (server_interface->interfaceName != NULL)
                    {
                        if (strcmp((const char*)server_interface->interfaceName, (const char*)server_interface_key->key_data.name) == 0)
                        {
                            ret = 0;
                            IPC_WRAPPER_DBG_INFO(("Found %s node in the server interface list", server_interface_key->key_data.name));
                        }
                    }
                }
                else
                {
                    IPC_WRAPPER_DBG_ERROR(("Unknown search key for server interface type"));
                }
            }
            break;

            case IPC_WrapperListNodeTypeClientCompRef:
            {
                IPC_WrapperClientCompRef_struct *client_comp_ref =
                                        (IPC_WrapperClientCompRef_struct *)(list_node->node_data);
                IPC_WrapperClientCompRefListSearchKey_struct *client_comp_ref_key =
                                        (IPC_WrapperClientCompRefListSearchKey_struct *)key;

                if(client_comp_ref_key->search_key_type == IPC_WrapperList_CompRefSearchKeyTypeLocal)
                {
                    if(client_comp_ref_key->comp_index == client_comp_ref->index)
                    {
                        IPC_WRAPPER_DBG_INFO(("Found a match in client component reference list for local key"));
                        ret = 0;
                    }
                }
                else if(client_comp_ref_key->search_key_type == IPC_WrapperList_CompRefSearchKeyTypeRemote)
                {
                    if((client_comp_ref->local_server_index == client_comp_ref_key->local_server_index) &&
                        (client_comp_ref->remote_component_index == client_comp_ref_key->comp_index))
                    {
                        IPC_WRAPPER_DBG_INFO(("Found a match in client component reference list for remote key type"));
                        ret = 0;
                    }
                }
                else
                {
                    IPC_WRAPPER_DBG_ERROR(("Unknown search key for client comp ref type"));
                }
            }
            break;

            case IPC_WrapperListNodeTypeClientCompRefInterface:
            {
                IPC_WrapperClientComponentInterfaceRef_struct *client_comp_if_ref =
                                        (IPC_WrapperClientComponentInterfaceRef_struct *)(list_node->node_data);

                if((client_comp_if_ref->index == *((uint8_t *)key)))
                {
                    IPC_WRAPPER_DBG_INFO(("Found a match in client component interface reference list"));
                    ret = 0;
                }
            }
            break;

            case IPC_WrapperListNodeTypeClientServerRef:
            {
                IPC_WrapperClientServerRef_struct *client_server_ref = (IPC_WrapperClientServerRef_struct *)(list_node->node_data);
                IPC_WrapperListSearchKey_struct *search_key = (IPC_WrapperListSearchKey_struct *)key;

                if(search_key->search_key_type == IPC_WrapperList_SearchKeyTypeIdx)
                {
                    if(search_key->key_data.comp_idx == client_server_ref->index)
                    {
                        IPC_WRAPPER_DBG_INFO(("Found a match for index 0x%x", search_key->key_data.comp_idx));
                        ret = 0;
                    }
                }
                else if (search_key->search_key_type == IPC_WrapperList_SearchKeyTypeName)
                {
                    if (strcmp((const char*)client_server_ref->serverName, (const char*)search_key->key_data.name) == 0)
                    {
                        ret = 0;
                        IPC_WRAPPER_DBG_INFO(("Found %s node in the server list", search_key->key_data.name));
                    }
                }
                else
                {
                    IPC_WRAPPER_DBG_ERROR(("Unknown search key for client server ref type"));
                }
            }
            break;

            case IPC_WrapperListNodeTypeServerCompId:
            {
                IPC_WrapperServerCompId_struct *server_comp_id = (IPC_WrapperServerCompId_struct *)(list_node->node_data);
                IPC_WrapperListSearchKey_struct *search_key = (IPC_WrapperListSearchKey_struct *)key;

                if(search_key->search_key_type == IPC_WrapperList_SearchKeyTypeIdx)
                {
                    if(search_key->key_data.comp_idx == server_comp_id->index)
                    {
                        IPC_WRAPPER_DBG_INFO(("Found a match for index 0x%x", search_key->key_data.comp_idx));
                        ret = 0;
                    }
                }
                else
                {
                    IPC_WRAPPER_DBG_ERROR(("Unknown search key for server comp id type"));
                }
            }
            break;

            case IPC_WrapperListNodeTypeQueueEvent:
            {
                IPC_WrapperEventQueue_struct    *event_data = (IPC_WrapperEventQueue_struct *)(list_node->node_data);

                /* Check if this is a server event */
                if(event_data->is_server == true)
                {
                    IPC_WrapperServerCompId_struct *server_comp_id = event_data->conn_data.serv_comp_id;

                    /* Try mutex lock */
                    if(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexTrylock(&(server_comp_id->component->read_mutex))))
                    {
                        IPC_WRAPPER_DBG_INFO(("Found a match and successfully locked server %s", server_comp_id->component->name));
                        ret = 0;
                    }
                }
                else
                {
                    IPC_WrapperClientComponentInterfaceRef_struct  *client_if = event_data->conn_data.client_conn.client_if;
                    IPC_WrapperClientCompRef_struct                *client_comp_ref = event_data->conn_data.client_conn.client_comp_ref;

                    client_if = client_if;

                    /* Try mutex lock for this client */
                    if(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexTrylock(&(client_comp_ref->read_mutex))))
                    {
                        IPC_WRAPPER_DBG_INFO(("Found a match and successfully locked client %d and interface %d", client_comp_ref->index, client_if->index));
                        ret = 0;
                    }
                }
            }
            break;

            default:
            {
                IPC_WRAPPER_DBG_ERROR(("Unknown node type %x", ((const IPC_WrapperListNode_struct *)data)->node_type));
            }
            break;
        }
    }

    return ret;

}

/**
 * @link IPC_Dlist_GetFreeIndex() IPC_Dlist_GetFreeIndex() @endlink
 */
int32_t IPC_Dlist_GetFreeIndex (SYSTEMUTIL_DLIST_List_t dlist, uint32_t max_index)
{
    uint8_t l_index = 0;
    IPC_WrapperListSearchKey_struct search_key;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;

    search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;

    if (dlist != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        for (l_index=0; l_index <= max_index; l_index++)
        {
            search_key.key_data.comp_idx = l_index;

            list_node = SYSTEMUTIL_DLIST_Find(dlist,
                                              (const void *)&search_key,
                                              IPC_DList_FindListNode);
            if(list_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                return (int32_t) l_index;
            }
        }
    }
    return -1;
}

