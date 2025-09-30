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
 * pppd api
 * This file API definations exposed to pppd clients.
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author
 * @version
 * @date
 */

#include <stdbool.h>
#include <pppd_api.h>
#include <pppd_client.h>
#include <string.h>
#include <pppd_log.h>
#include <pppd_memman.h>

/******************************************************************************************/
/**  @brief PPPD_AddListNode function
  *
  *  This function does the addition of a node to the PPPD_CLIENT_DeviceInterface linked list
  *
  *  @param[in]  list_head	a pointer to a pointer of PPPD_CLIENT_DeviceInterface stucture
  *  @param[in]  node		a pointer to PPPD_CLIENT_DeviceInterface stucture
  *  @param[out] Node is getting added to the list
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_AddListNode(PPPD_CLIENT_DeviceInterface** list_head, PPPD_CLIENT_DeviceInterface* node)
{
	PPPD_CLIENT_DeviceInterface* temp_node;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if(node == NULL) 
	{
		PPPD_LOG_ERROR(("node is NULL \n"));
		return PPPD_STATUS_FAILURE;
	}

	temp_node = PPPD_CLIENT_ALLOC(sizeof(PPPD_CLIENT_DeviceInterface));
	if(temp_node == NULL) 
	{
		PPPD_LOG_ERROR(("Failed to allocate memory for temp_node of size = %d \n", sizeof(PPPD_CLIENT_DeviceInterface)));
		return PPPD_STATUS_FAILURE;
	}
	PPPD_LOG_INFO((" Node Interface Name = %s\n",node->interface_name));
	memcpy(temp_node, node, sizeof(PPPD_CLIENT_DeviceInterface));
	temp_node->next = NULL;
	temp_node->prev = NULL;

	if(*list_head != NULL)
	{
		PPPD_LOG_INFO(("List is not NULL \n"));
		PPPD_CLIENT_DeviceInterface* head = *list_head;
		temp_node->next = head;
		head->prev = temp_node;
	}
	else {
		PPPD_LOG_INFO(("List is Empty \n"));
	}
	*list_head = temp_node;
	PPPD_LOG_INFO(("List head Pointer = %p \n",*list_head));
	return PPPD_STATUS_OK;
}
/******************************************************************************************/
/**  @brief PPPD_DelListNode function
  *
  *  This function does the removal of a node to the PPPD_CLIENT_DeviceInterface linked list
  *  with given interface name
  *
  *  @param[in]  list_head	a pointer to a poiner of PPPD_CLIENT_DeviceInterface
  *  @param[in]  if_name	interface name to be deleted
  *  @param[out] Node is getting removed from the list
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/
SYSTEM_STATUS PPPD_DelListNode(PPPD_CLIENT_DeviceInterface** list_head, PPPD_IfName if_name)
{
	PPPD_CLIENT_DeviceInterface* node;
	SYSTEM_STATUS lret;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	PPPD_LOG_INFO(("Interface Name sent = %s \n",if_name));

	if(*list_head == NULL)
	{
		PPPD_LOG_ERROR(("List is empty..so deletion cannot be done \n"));
		return PPPD_STATUS_FAILURE;
	}

	lret = PPPD_GetNode_ifname(*list_head, if_name, &node);
	if((lret != PPPD_STATUS_OK) || (node == NULL))
	{
		PPPD_LOG_ERROR(("PPPD_GetNode_ifname failed...Could not find the node with ifname = %s\n",if_name));
		return PPPD_STATUS_FAILURE;
	}
	if(node->progress_info)
		PPPD_CLIENT_FREE(node->progress_info);
	if(node == *list_head)
	{
		PPPD_LOG_INFO(("List Head Node to be deleted, Interface name = %s\n",node->interface_name));
		if(node->next == NULL) /* This is th last element */
		{
		*list_head = NULL;
	}
		else
		{
			*list_head = node->next;	
		}
		PPPD_CLIENT_FREE(node);
	}
	else if((node->next == NULL) && (node->prev != NULL))
	{
		PPPD_LOG_INFO(("Last node to be deleted, Interface name = %s\n",node->interface_name));
		node->prev->next = NULL;
		PPPD_CLIENT_FREE(node);
	}
	else
	{
		PPPD_LOG_INFO(("Intermediate node to be deleted, Interface name = %s\n",node->interface_name));
		node->prev->next = node->next;
		node->next->prev = node->prev;
		PPPD_CLIENT_FREE(node);
	}
	return PPPD_STATUS_OK;
}
/******************************************************************************************/
/**  @brief PPPD_GetNode_ifname function
  *
  *  This function does the search on PPPD_GetNode_ifname linked list with a given interface name
  *
  *  @param[in]  list_head	a pointer to PPPD_CLIENT_DeviceInterface
  *  @param[in]  if_name	interface name to be searched
  *  @param[in]  node		a pointer to a pointer of PPPD_CLIENT_DeviceInterface structure.
  *  @param[out] If the node is present in the list that address will be returned
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  */
/******************************************************************************************/

SYSTEM_STATUS PPPD_GetNode_ifname(PPPD_CLIENT_DeviceInterface* list_head,
		PPPD_IfName if_name, PPPD_CLIENT_DeviceInterface** node)
{

	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	if(list_head == NULL)
	{
		PPPD_LOG_ERROR(("Device list is Empty, So cannot locate the requested the node \n"));
		return PPPD_STATUS_FAILURE;
	}

	PPPD_CLIENT_DeviceInterface* temp = list_head;
	for(;temp;temp = temp->next)
	{
		PPPD_LOG_INFO(("Searching: Node = %p, Interface name = %s\n",temp, temp->interface_name));
		if(strcmp(temp->interface_name, if_name) == 0)
		{
			PPPD_LOG_INFO(("Located the node: Node = %p, Interface name = %s\n",temp, temp->interface_name));
			*node = temp;
			return PPPD_STATUS_OK;
		}
	}
	PPPD_LOG_ERROR(("Requested Interface name: %s failed to be available in the List \n", if_name));
	return PPPD_STATUS_FAILURE;
}


