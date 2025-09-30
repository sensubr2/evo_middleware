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

    Description:
    Private macros, structs and functions for SSM only.

*************************************************************************/

#ifndef SSM_UPNP_DLIST_PRIVATE_H
#define SSM_UPNP_DLIST_PRIVATE_H

#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "systemutil_handle.h"
#include "systemutil_dlist.h"
#include "systemutil_xml.h"
#include "ssm_upnp.h"
#include "ssm_upnp_client.h"

/** @brief This enum describes the various node types used in lists
  */
typedef enum SSM_UPNP_ListNodeType_Tag
{
    SSM_UPNP_ListNodeTypeUndefined = 0,
    SSM_UPNP_ListNodeTypeAction,
    SSM_UPNP_ListNodeTypeStateVar,
    SSM_UPNP_ListNodeTypeService,
    SSM_UPNP_ListNodeTypeDevice,
    SSM_UPNP_ListNodeTypeXML,    
    SSM_UPNP_ListNodeTypeDeviceProperty,    
    SSM_UPNP_ListNodeTypeClientDeviceProperty,
    SSM_UPNP_ListNodeType_LastValue
}   SSM_UPNP_ListNodeType;

/** @brief SSM UPNP Dlist node
  */
typedef struct SSM_UPNP_DListNode_Tag
{
    SSM_UPNP_ListNodeType node_type;
    void * node_data; /* Can be either pointing to SSM_UPNP_Service_Action or SSM_UPNP_StateVar_Info */
} SSM_UPNP_DListNode;


/** @brief Structure to hold the XML information
 */
typedef struct SSM_UPNP_ClientXMLInfo_Tag
{
    SYSTEMUTIL_XML_Document_t  xml;     /*!< @brief XML*/
    uint32_t usage_count;               /*!< @brief XML doc usage count */
    SSM_UPNP_ServiceHdl service_handle; /*!< @brief Service handle*/
} SSM_UPNP_ClientXMLInfo;


/**@brief Append new node to the list
   @param[in] list List to be added on
   @param[in] data Node data
*/
SYSTEM_STATUS SSM_UPNP_DlistNodeAppend(SYSTEMUTIL_DLIST_List_t list, void *data);

SYSTEM_STATUS SSM_UPNP_CreateListNode(uint32_t node_size, SSM_UPNP_ListNodeType node_type, SSM_UPNP_DListNode ** p_node);

/**@brief Remove an specific node from the list
   @param[in] list List to be removed from
   @param[in] data_node Node to be deleted
*/
SYSTEM_STATUS SSM_UPNP_DestroyListNode(SSM_UPNP_DListNode *list_node_data);


SYSTEM_STATUS SSM_UPNP_RemoveListNode(SYSTEMUTIL_DLIST_List_t dlist, SYSTEMUTIL_DLIST_ListNode_t list_node);

SYSTEM_STATUS SSM_UPNP_RemoveListNodes(SYSTEMUTIL_DLIST_List_t dlist);

/**@brief Remove the Dlist
   @param[in] dlist List to be removed
*/
SYSTEM_STATUS SSM_UPNP_DestroyList(SYSTEMUTIL_DLIST_List_t dlist);

/**@brief Release the copy of XML document. Internal wrapper function of SYSTEMUTIL_XML_Documen_Free.
   The XML document will be freed if no client is using it.
   @param[in] xml_list xml XML document information list
   @param[in] xml XML document to be freed
   @param[in] context Context to free node data
   @param[in] dlist_find XML dlist node find function
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR if client/service handle is invalid or service is not known to client.
*/
SYSTEM_STATUS SSM_UPNP_FreeXML(SYSTEMUTIL_DLIST_List_t xml_list,
                                      SYSTEMUTIL_XML_Document_t xml);
/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search XML information in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function : XML document pointer.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_XMLByDoc(const void *data, const void *key);


#endif /* SSM_UPNP_DLIST_PRIVATE_H */
