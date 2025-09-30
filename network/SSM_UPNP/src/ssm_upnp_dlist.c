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
    This file contains the functionality for string operation.

*************************************************************************/

#include <stdint.h>
#include <string.h>
#include "ssm_upnp_debug_private.h"
#include "ssm_upnp_common.h"
#include "ssm_upnp_private.h"
#include "ssm_upnp_dlist_private.h"
#include "systemutil_dlist.h"
#include "systemutil_xml.h"


SYSTEM_STATUS SSM_UPNP_RemoveListNode(SYSTEMUTIL_DLIST_List_t dlist, SYSTEMUTIL_DLIST_ListNode_t list_node)
{
    SSM_UPNP_DListNode *list_node_data = NULL;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_RemoveListNode");

    /* Get node data */
    list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
    if (list_node_data != NULL)
    {
        if(SYSTEMUTIL_DLIST_Remove(dlist, list_node) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Could not remove the node from dlist"));
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Removed the node successfully"));

            if (SSM_UPNP_DestroyListNode(list_node_data) != SSM_UPNP_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to free the node"));
            }
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Failed to get data for list node"));
    }

    /* We are done with freeing memory and removing node. Destroy the node now */
    if (SYSTEMUTIL_DLIST_NodeDestroy(list_node) == SYSTEMUTIL_STATUS_OK)
    {
        status = SSM_UPNP_STATUS_OK;
        SSM_UPNP_DBG_INFO(("Successfully destroyed dlist node"));
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Unable to destroy the dlist node"));
    }

    return status;

}

SYSTEM_STATUS SSM_UPNP_RemoveListNodes(SYSTEMUTIL_DLIST_List_t dlist)
{
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t next_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_RemoveListNodes");

    if (dlist != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        SSM_UPNP_DBG_INFO(("Removing the dlist"));
        next_node = SYSTEMUTIL_DLIST_First(dlist);

        while(next_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            list_node = next_node;
            next_node = SYSTEMUTIL_DLIST_Next(dlist, list_node);

            status = SSM_UPNP_RemoveListNode(dlist, list_node);
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}
/**@brief Remove the Dlist
   @param[in] dlist List to be removed
*/
SYSTEM_STATUS SSM_UPNP_DestroyList(SYSTEMUTIL_DLIST_List_t dlist)
{
    bool list_empty = false;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DestroyList");

    /*Destroy action list*/
    if (dlist != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        if (SYSTEM_STATUS_IS_OK(SSM_UPNP_RemoveListNodes(dlist)))
        {
            if (SYSTEMUTIL_DLIST_IsEmpty(dlist, &list_empty) == SYSTEMUTIL_STATUS_OK)
            {
                if (list_empty == true)
                {
                    /* Destroy the list */
                    SSM_UPNP_DBG_INFO(("Destroy the dlist"));
                    if(SYSTEMUTIL_DLIST_Destroy(dlist) != SYSTEMUTIL_STATUS_OK)
                    {
                        SSM_UPNP_DBG_WARN(("Unable to destroy the list!"));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("Destroyed the list successfully"));
                    }
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to determine if service list empty"));
                status = SSM_UPNP_STATUS_ERROR;
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}



/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search XML information in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function : XML document pointer.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_XMLByDoc(const void *data, const void *key)
{
    int32_t ret = -1;
    SSM_UPNP_ClientXMLInfo * p_xmlinfo = (SSM_UPNP_ClientXMLInfo *)(((const SSM_UPNP_DListNode *)data)->node_data);
    SYSTEMUTIL_XML_Document_t xml_doc = p_xmlinfo->xml;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_FindListNode_XMLByDoc");

    if (xml_doc != NULL)
    {
        if (xml_doc == (SYSTEMUTIL_XML_Document_t)key)
        {
            ret = 0;
        }
    }

    SSM_UPNP_DBG_FN_EXIT(0);
    return ret;
}

/**@brief Release the copy of XML document. Internal wrapper function of SYSTEMUTIL_XML_Documen_Free.
   The XML document will be freed if no client is using it.
   @param[in] xml_list xml XML document information list
   @param[in] xml XML document to be freed
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR if client/service handle is invalid or service is not known to client.
*/
SYSTEM_STATUS SSM_UPNP_FreeXML(SYSTEMUTIL_DLIST_List_t xml_list,
                                      SYSTEMUTIL_XML_Document_t xml)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_ClientXMLInfo * node_data = NULL;
    SSM_UPNP_DListNode * list_node_data = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_FreeXML");

    if (xml == SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        SSM_UPNP_DBG_ERROR(("Invalid XML document"));
    }
    else
    {
        /*Find XML information node*/
        node = SYSTEMUTIL_DLIST_Find(xml_list,
                                     (const void *)xml,
                                     SSM_UPNP_FindListNode_XMLByDoc);

        if (node == SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            SSM_UPNP_DBG_INFO(("Can not find XML information(0x%x)", xml));
        }
        else if ((list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
        {
             SSM_UPNP_DBG_ERROR(("Failed to get node data"));
        }
        else
        {
            node_data = (SSM_UPNP_ClientXMLInfo *)list_node_data->node_data;
            status = SSM_UPNP_STATUS_OK;

            SSM_UPNP_DBG_INFO(("XML usage is %d, for document 0x%x",node_data->usage_count, node_data->xml));

            if (node_data->usage_count != 0U)
            {
                node_data->usage_count--;
            }

            if (node_data->usage_count == 0U)
            {
                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_RemoveListNode(xml_list, node)))
                {
                    SSM_UPNP_DBG_ERROR(("Could not remove the node from dlist"));
                    status = SSM_UPNP_STATUS_ERROR;
                }
            }
        }
    }

    xml = xml;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


