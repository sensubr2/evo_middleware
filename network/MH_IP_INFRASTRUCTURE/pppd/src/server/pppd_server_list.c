/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd server list
 * This file API definations related to linked list management on server side
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author Harisha N V
 * @version
 * @date
 */
#include <stdbool.h>
#include <pppd_api.h>
#include <pppd_server.h>
#include <pppd_log.h>
#include <pppd_memman.h>
#include <string.h>

static PPPD_SERVER_ProcessList** processListHead;

/******************************************************************************************/
/**  @brief PPPD_SERVER_processListInit function
  *
  *  This function does the initailization of process list datastructure on server side
  *
  *  @param[in]  listHead		a pointer to a pointer of PPPD_SERVER_ProcessList stucture
  */
/******************************************************************************************/
void PPPD_SERVER_processListInit(PPPD_SERVER_ProcessList** listHead)
{
    	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	processListHead = listHead;
	PPPD_LOG_INFO(("processlistHead %p\n",processListHead));

}
/******************************************************************************************/
/**  @brief PPPD_SERVER_AddListNode function
  *
  *  This function does the addition of a node to the PPPD_SERVER_DeviceInterface linked list
  *
  *  @param[in]  node			a pointer to PPPD_SERVER_DeviceInterface stucture
  *  @param[in]  connection_handle	IPC connection handle
  *  @param[out] 			Node is getting added to the list
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_SERVER_AddListNode(PPPD_SERVER_DeviceInterface* node, IPC_ConnectionHandle connection_handle)
{
    	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO((" connHandle %d\n",connection_handle));
		if(node == NULL) {
		PPPD_LOG_ERROR(("node is NULL "));
			return PPPD_STATUS_FAILURE;
		}

	PPPD_SERVER_ProcessList* processlist = *processListHead;
	if(*processListHead == NULL)
	{
		PPPD_LOG_ERROR(("list head null "));
		return PPPD_STATUS_FAILURE;
	}

	for(;processlist;processlist=processlist->next)
	{
	PPPD_LOG_INFO(("listhead %p lConnHandle %d gchandle %d\n",processlist,processlist->ipcConnHandle, connection_handle));
		if(processlist->ipcConnHandle == connection_handle)
		{
			PPPD_LOG_INFO(("processlist found\n"));
			break;
		}
	}
	if(!processlist)
	{
		PPPD_LOG_ERROR(("could not find the ipc connection\n"));
		return PPPD_STATUS_FAILURE;
	}
	PPPD_SERVER_DeviceInterface* temp_node;
	temp_node = (PPPD_SERVER_DeviceInterface* ) PPPD_SERVER_ALLOC(sizeof(PPPD_SERVER_DeviceInterface));
	if(temp_node == NULL)
	{
		PPPD_LOG_ERROR(("Memory Allocation Failed"));
		return PPPD_STATUS_FAILURE;
	}

	memcpy(temp_node, node, sizeof(PPPD_SERVER_DeviceInterface));
	PPPD_LOG_INFO(("tempifname %s nodeifname %s \n",temp_node->interface_name,node->interface_name));
	temp_node->next = NULL;
	temp_node->prev = NULL;
    temp_node->ptProcessList = processlist;
	if(processlist->sessionListHead != NULL)
	{
		temp_node->next = processlist->sessionListHead;
		processlist->sessionListHead->prev = temp_node;
	}
	processlist->sessionListHead = temp_node;
	PPPD_LOG_INFO(("list head %p>\n", temp_node));
	return PPPD_STATUS_OK;
}
/******************************************************************************************/
/**  @brief PPPD_SERVER_removeListNode function
  *
  *  This function does the removal of a node to the PPPD_SERVER_DeviceInterface linked list
  *
  *  @param[in]  node			a pointer to PPPD_SERVER_DeviceInterface
  *  @param[out] 			Node is getting removed from the list
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_SERVER_removeListNode(PPPD_SERVER_DeviceInterface* node)
{

    	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	if(node == NULL)
	{
		PPPD_LOG_INFO(("List is empty NULL param passed\n"));
		return PPPD_STATUS_FAILURE;
	}
	if(node->prev != NULL)
	{
		node->prev->next = node->next;

	}
	if(node->next != NULL)
	{
		node->next->prev = node->prev;
	}
	if(node->ptProcessList->sessionListHead == node)
	{
		node->ptProcessList->sessionListHead = node->next;
	}
	if((PPPD_SERVER_FREE(node))!= MEMMAN_API_STATUS_OK)
	{
		PPPD_LOG_ERROR(("<Memory Free Failed"));
		return PPPD_STATUS_FAILURE;
	}
	return PPPD_STATUS_OK;
}

/******************************************************************************************/
/**  @brief PPPD_SERVER_GetNode_ifname function
  *
  *  This function does the search on PPPD_SERVER_DeviceInterface linked list with a given interface name
  *
  *  @param[in]  node			a pointer to a pointer of PPPD_SERVER_DeviceInterface structure
  *  @param[in]  if_name		pppd_interface name
  *  @param[out] 			If the node is present in the list that address will be returned
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_SERVER_GetNode_ifname(PPPD_IfName if_name, PPPD_SERVER_DeviceInterface** node)
{

   	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO(("requested interface name = %s\n", if_name));
	PPPD_SERVER_ProcessList* processlist = *processListHead;
	for(;processlist;processlist = processlist->next)
	{
		PPPD_SERVER_DeviceInterface* temp = processlist->sessionListHead;
		for(;temp;temp = temp->next)
		{
				PPPD_LOG_INFO(("Node Addr = %p, Node if name = %s\n",temp, temp->interface_name));
				if(strcmp(temp->interface_name, if_name) == 0)
				{
						PPPD_LOG_INFO(("Found the reqd node addr = %p name=%s\n",temp, if_name));
						*node = temp;
						return PPPD_STATUS_OK;
				}
		}
	}
	PPPD_LOG_ERROR(("Node could not be found for requested interface name = %s\n", if_name));
	return PPPD_STATUS_FAILURE;
}
/******************************************************************************************/
/**  @brief PPPD_SERVER_GetNode_bundle function
  *
  *  This function does the search on PPPD_SERVER_DeviceInterface linked list with a given bundle address
  *
  *  @param[in]  node			a pointer to a pointer of PPPD_SERVER_DeviceInterface structure
  *  @param[in]  bundle_info		bundle address
  *  @param[out] 			If the node is present in the list that address will be returned
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_SERVER_GetNode_bundle(struct bundle* bundle_info, PPPD_SERVER_DeviceInterface** node)
{

   	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_SERVER_ProcessList* processlist = *processListHead;
	for(;processlist;processlist = processlist->next)
	{
		PPPD_SERVER_DeviceInterface* temp = processlist->sessionListHead;
		for(;temp;temp = temp->next)
		{
				PPPD_LOG_INFO(("%p if name %s\n",temp, temp->interface_name));
				if(temp->bundle_info == bundle_info)
				{
						PPPD_LOG_INFO(("Found the node addr %p dname %s\n",temp, temp->interface_name));
						*node = temp;
						return PPPD_STATUS_OK;
				}
		}
	}
	return PPPD_STATUS_FAILURE;
}
/******************************************************************************************/
/**  @brief PPPD_SERVER_AddProcessNode function
  *
  *  This function does the addition of a node to the PPPD_SERVER_ProcessList linked list
  *
  *  @param[in]  node			a pointer to PPPD_SERVER_ProcessList stucture
  *  @param[out] 			Node is getting added to the list
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_SERVER_AddProcessNode(PPPD_SERVER_ProcessList* node)
{
    	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_SERVER_ProcessList* plisthead = *processListHead;
	if(node == NULL) 
	{
		PPPD_LOG_ERROR(("Input node is NULL \n"));
		return PPPD_STATUS_FAILURE;
	}
	if(*processListHead != NULL)
	{
		PPPD_LOG_INFO(("ProcessListHead is not NULL\n"));
		plisthead->prev = node;
		node->next = plisthead;
	}
	PPPD_LOG_INFO(("ProcessListHead is getting changed now\n"));
	*processListHead = node;
	PPPD_LOG_INFO(("ProcessListHead created head %p connHandle %d\n",*processListHead,node->ipcConnHandle));
	return PPPD_STATUS_OK;
}
/******************************************************************************************/
/**  @brief PPPD_SERVER_DelProcessNode function
  *
  *  This function does the removal of a node to the PPPD_SERVER_ProcessList linked list
  *
  *  @param[in]  node			a pointer to PPPD_SERVER_ProcessList stucture
  *  @param[out]			Node is getting removed from the list
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_SERVER_DelProcessNode(PPPD_SERVER_ProcessList* node)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	if(node == NULL) 
	{
		PPPD_LOG_ERROR(("Input node is NULL \n"));
			return PPPD_STATUS_FAILURE;
	}
	if(node->next != NULL)
	{
		node->next->prev = node->prev;
	}

	if(node->prev != NULL)
	{
		node->prev->next = node->next;
	}


	if(*processListHead == node)
	{
		PPPD_LOG_INFO(("plist head is removing %p\n",*processListHead));
		*processListHead = node->next;;
	}

	if((PPPD_SERVER_FREE(node))!= MEMMAN_API_STATUS_OK)
	{
		PPPD_LOG_ERROR(("Memory Free Failed"));
		return (PPPD_STATUS_FAILURE);
	}
	return PPPD_STATUS_OK;
}
