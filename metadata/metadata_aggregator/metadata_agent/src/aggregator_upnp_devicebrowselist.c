/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include "aggregator_upnp_device_browselist.h"
#include "aggregator_memory_helper.h"
#include "aggregator_debug.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

#define MAXIMUM_SUPPORTED_DIRECTORY_DEPTH (10000)

void initBrowseItem(UPNP_DEVICE_BROWSE_ENTITY *item_to_initialize)
{
    init_upnp_data_util(&item_to_initialize->data_util_handle);
    item_to_initialize->device_id = 0;
    item_to_initialize->start_index = 0;
    item_to_initialize->object_id = SYSTEMSTRING_NULL_HANDLE;
    item_to_initialize->device_udn = NULL;
    item_to_initialize->friendly_name = NULL;
    item_to_initialize->total_count = 0;
    item_to_initialize->num_returned = 0;
    item_to_initialize->requested_count = 0;
    item_to_initialize->browse_pbag = PARAMBAG_INVALID_HANDLE;
    item_to_initialize->browse_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
}

void freeBrowseItem(UPNP_DEVICE_BROWSE_ENTITY *item_to_free)
{
    if(SYSTEMSTRING_NULL_HANDLE != item_to_free->object_id)
    {
        SYSTEMSTRING_Destroy(item_to_free->object_id);
        item_to_free->object_id = SYSTEMSTRING_NULL_HANDLE;
    }
    if(PARAMBAG_INVALID_HANDLE != item_to_free->browse_pbag)
    {
        if(item_to_free->search_sort_criteria)
        {
            AggregatorMgrFreeMemory(item_to_free->search_sort_criteria->sort_by);
            AggregatorMgrFreeMemory(item_to_free->search_sort_criteria->sort_order);
            AggregatorMgrFreeMemory(item_to_free->search_sort_criteria);
            item_to_free->search_sort_criteria = NULL;
        }
        if(item_to_free->filter_criteria)
        {
            AggregatorMgrFreeMemory(item_to_free->filter_criteria->filter_type);
            AggregatorMgrFreeMemory(item_to_free->filter_criteria);
            item_to_free->filter_criteria = NULL;
        }
        if(item_to_free->search_criteria)
        {
            MAG_USHORT loop_count = 0;
            AggregatorMgrFreeMemory(item_to_free->search_criteria->group_count);
            AggregatorMgrFreeMemory(item_to_free->search_criteria->group_start);
            AggregatorMgrFreeMemory(item_to_free->search_criteria->group_end);
            AggregatorMgrFreeMemory(item_to_free->search_criteria->search_by);
            AggregatorMgrFreeMemory(item_to_free->search_criteria->operator);
            for(loop_count = 0; loop_count < item_to_free->search_criteria->no_of_values; loop_count++)
            {
                AggregatorMgrFreeMemory(item_to_free->search_criteria->value[loop_count]);
            }
            AggregatorMgrFreeMemory(item_to_free->search_criteria->value);
            AggregatorMgrFreeMemory(item_to_free->search_criteria->logical_operator);
            AggregatorMgrFreeMemory(item_to_free->search_criteria);
            item_to_free->search_criteria = NULL;
        }
        (void)PARAMBAG_API_ParameterBagDestroy(item_to_free->browse_pbag);
        item_to_free->browse_pbag = PARAMBAG_INVALID_HANDLE;
    }
}

MAG_STATUS CreateBrowseList(SYSTEMUTIL_DLIST_List_t *browse_list)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;

    MAG_DECLARE_FN();

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Create(browse_list,
                                GetAggregatorHelperContext(),
                                (uint32_t)GetMaxDirectoryDepthOfDevice()))
    {
        ret_status = MAG_STATUS_OK;
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_STATUS DestroyBrowseList(SYSTEMUTIL_DLIST_List_t browse_list)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_Count_t result_count = 0;
    MAG_ULONG indx = 0;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    UPNP_DEVICE_BROWSE_ENTITY *browse_item = NULL;

    MAG_DECLARE_FN();

    if(browse_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        do
        {
            sys_status = SYSTEMUTIL_DLIST_Count(browse_list, &result_count);
            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Count failed status = %d", sys_status));
                break;
            }

            for(indx = 0U; indx < result_count ; indx++)
            {
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(browse_list, &lnode);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_RemoveFirst failed status = %d", sys_status));
                    break;
                }

                browse_item = (UPNP_DEVICE_BROWSE_ENTITY *)SYSTEMUTIL_DLIST_NodeGet(lnode);
                freeBrowseItem(browse_item);
                AggregatorMgrFreeMemory(browse_item);

                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(lnode);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed status = %d", sys_status));
                    break;
                }

                lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            }
        }while(false);

        sys_status = SYSTEMUTIL_DLIST_Destroy(browse_list);

        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed status = %d", sys_status));
        }
        else
        {
            ret_status = MAG_STATUS_OK;
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_ULONG GetMaxDirectoryDepthOfDevice(void)
{
    MAG_ULONG max_supported_director_depth = MAXIMUM_SUPPORTED_DIRECTORY_DEPTH;

    return max_supported_director_depth;
}


MAG_STATUS AddFrontUpnpBrowsableItemToDlist(SYSTEMUTIL_DLIST_List_t *browse_list,
                                            UPNP_DEVICE_BROWSE_ENTITY *item_to_insert)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    SYSTEMUTIL_DLIST_ListNode_t node_to_insert;
    UPNP_DEVICE_BROWSE_ENTITY *item_to_insertable = NULL;
    SYSTEM_STATUS  system_status = SYSTEMUTIL_STATUS_OK;

    MAG_DECLARE_FN();

    item_to_insertable = (UPNP_DEVICE_BROWSE_ENTITY *)AggregatorMgrAllocMemory(sizeof(UPNP_DEVICE_BROWSE_ENTITY));

    memcpy(item_to_insertable,item_to_insert, sizeof(UPNP_DEVICE_BROWSE_ENTITY));

    system_status = SYSTEMUTIL_DLIST_NodeCreate((&node_to_insert),
                                                GetAggregatorHelperContext(),
                                                item_to_insertable);

    if(system_status == SYSTEMUTIL_STATUS_OK)
    {
        system_status = SYSTEMUTIL_DLIST_Prepend(*browse_list,
                                                 node_to_insert);

        if(system_status == SYSTEMUTIL_STATUS_OK)
        {
            ret_status = MAG_STATUS_OK;
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_STATUS AddToBackUpnpBrowsableItemToDlist(SYSTEMUTIL_DLIST_List_t *browse_list,UPNP_DEVICE_BROWSE_ENTITY *item_to_insert)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    SYSTEMUTIL_DLIST_ListNode_t node_to_insert;
    UPNP_DEVICE_BROWSE_ENTITY *item_to_insertable = NULL;
    SYSTEM_STATUS  system_status = SYSTEMUTIL_STATUS_OK;

    MAG_DECLARE_FN();

    item_to_insertable = (UPNP_DEVICE_BROWSE_ENTITY *)AggregatorMgrAllocMemory(sizeof(UPNP_DEVICE_BROWSE_ENTITY));

    memcpy(item_to_insertable, item_to_insert, sizeof(UPNP_DEVICE_BROWSE_ENTITY));

    system_status = SYSTEMUTIL_DLIST_NodeCreate((SYSTEMUTIL_DLIST_ListNode_t*)(&node_to_insert),
                                                                    GetAggregatorHelperContext(), item_to_insertable);

    if(system_status == SYSTEMUTIL_STATUS_OK)
    {
        system_status = SYSTEMUTIL_DLIST_Append(*browse_list,
                                                 node_to_insert);

        if(system_status == SYSTEMUTIL_STATUS_OK)
        {
            ret_status = MAG_STATUS_OK;
        }
    }

    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS AggregatorMGRGetCountInList(SYSTEMUTIL_DLIST_List_t *browse_list,
                                       MAG_ULONG *count)
{
    SYSTEM_STATUS   system_ret_status = SYSTEMUTIL_STATUS_OK;
    MAG_STATUS mag_ret_status = MAG_STATUS_ERR;

    system_ret_status = SYSTEMUTIL_DLIST_Count(*browse_list,
                                               (SYSTEMUTIL_DLIST_Count_t *)count);

    if(SYSTEMUTIL_STATUS_OK == system_ret_status)
        mag_ret_status = MAG_STATUS_OK;

    return mag_ret_status;

}

MAG_STATUS RemoveFirstItemFromBrowseList(SYSTEMUTIL_DLIST_List_t list)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    SYSTEMUTIL_DLIST_ListNode_t node;
    SYSTEM_STATUS sys_status;
    void *node_data = NULL;

    MAG_DECLARE_FN();

    sys_status = SYSTEMUTIL_DLIST_RemoveFirst(list, &node);
    if(SYSTEMUTIL_STATUS_OK == sys_status)
    {
        node_data = SYSTEMUTIL_DLIST_NodeGet(node);
        AggregatorMgrFreeMemory(node_data);

        sys_status = SYSTEMUTIL_DLIST_NodeDestroy(node);
        if (SYSTEMUTIL_STATUS_OK == sys_status)
        {
            ret_status = MAG_STATUS_OK;
        }
        else
        {
            ret_status = MAG_STATUS_ERR;
            MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed status = %d", sys_status));
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

void *RetreiveFirstBrowsableItem(SYSTEMUTIL_DLIST_List_t browse_list)
{
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    void *node_data = NULL;

    node = SYSTEMUTIL_DLIST_First(browse_list);
    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != node)
    {
        node_data = SYSTEMUTIL_DLIST_NodeGet(node);
    }

    return node_data;
}

