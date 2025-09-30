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

#include <string.h>
#include "aggregator_upnp_searchsession_helper.h"
#include "aggregator_pbag_helper.h"
#include "aggregator_memory_helper.h"
#include "aggregator_device_mgr.h"
#include "aggregator_upnp_device_browselist.h"
#include "aggregator_upnp_device_mgr.h"
#include "aggregator_util.h"
#include "aggregator_task.h"
#include "aggregator_debug.h"

#include "ma_db_api.h"
#include "ma_db_write_api.h"
#include "magif.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

static NAV_OPERATION_HANDLE f_search_session_handle;


MAG_STATUS GetSearchContainerCount(NAV_SEARCH_RESPONSE *resp, MAG_ULONG *cont_count);
MAG_STATUS GetSearchItemCount(NAV_SEARCH_RESPONSE *resp, MAG_ULONG *item_count);
MAG_STATUS GetSearchTotalCount(NAV_SEARCH_RESPONSE *resp, MAG_ULONG *total_count);
MAG_STATUS GetSearchNumreturned(NAV_SEARCH_RESPONSE *resp, MAG_ULONG *num_returned);
static MAG_STATUS GetObjectIdFromResp(MAG_ULONG resp_handle, MAG_ULONG resp_indx, SYSTEMSTRING_Handle *obj_id);
static MAG_STATUS AddContainersToBrowseList(MAG_ULONG resp_handle,
                                     MAG_ULONG cont_count,
                                     UPNP_DEVICE_BROWSE_ENTITY *item_browsed);
void UpdateSearchableItemCount(UPNP_DEVICE_BROWSE_ENTITY *item,
                              MAG_ULONG total_count,
                              MAG_ULONG num_returned);
MAG_STATUS HandleSearchSuccess(MAG_PAYLOAD_UPNP_SEARCH_RESP *resp_payload);
MAG_STATUS HandleSearchError(MAG_PAYLOAD_UPNP_SEARCH_RESP *resp_payload);
MAG_STATUS HandleSearchEmpty(MAG_PAYLOAD_UPNP_SEARCH_RESP *resp_payload);
void HandleSearchResponseEvent(uint32_t event_id, void *payload);
static void UpdateDBEntriesInvalid(UPNP_DEVICE_BROWSE_ENTITY *item_browsed);


MAG_STATUS GetSearchContainerCount(NAV_SEARCH_RESPONSE *resp, MAG_ULONG *cont_count)

{
    MAG_STATUS ret_status = MAG_STATUS_OK;
    MAG_DECLARE_FN();

    *cont_count = resp->containers_returned;

    MAG_LOG_INFO(("Container Count = %lu",*cont_count));
    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS GetSearchItemCount(NAV_SEARCH_RESPONSE *resp, MAG_ULONG *item_count)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;

    MAG_DECLARE_FN();

    *item_count = resp->items_returned;

    MAG_LOG_INFO(("Item Count = %lu",*item_count));
    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS GetSearchTotalCount(NAV_SEARCH_RESPONSE *resp, MAG_ULONG *total_count)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;

    MAG_DECLARE_FN();
    *total_count = resp->total_count;
    MAG_LOG_INFO(("total_count = %lu",*total_count));
    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS GetSearchNumreturned(NAV_SEARCH_RESPONSE *resp, MAG_ULONG *num_returned)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;

    MAG_DECLARE_FN();

    *num_returned = resp->number_returned;
    MAG_LOG_INFO(("num_returned = %lu",*num_returned));
    MAG_FN_EXIT(ret_status);

    return ret_status;
}

static MAG_STATUS GetObjectIdFromResp(MAG_ULONG resp_handle, MAG_ULONG resp_indx, SYSTEMSTRING_Handle *obj_id)
{
    NAVT_STATUS nav_status = NAVT_STATUS_NOT_OK;
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    NAVT_REQUESTED_DATA_TYPES nav_data;

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("resp_handle  = %lu, resp_indx = %lu obj_id = %p",resp_handle, resp_indx, obj_id));

    memset(&nav_data, 0 , sizeof(nav_data));
    nav_status = NAVTOOLS_API_GetParameter_AtIndex(resp_handle, resp_indx, 1, PARAM_TYPE_OBJECT_ID, DATATYPE_SYSTEM_STRING,
                                                   &nav_data);
    if(nav_status == NAVT_STATUS_OK)
    {
        ret_status = MAG_STATUS_OK;
        *obj_id = nav_data.sys_string;
    }
    else
    {
        MAG_LOG_ERROR(("NAVTOOLS_API_GetParameter_AtIndex failed !! nav_status = %lu",nav_status));
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

static MAG_STATUS AddContainersToBrowseList(MAG_ULONG resp_handle,
                                     MAG_ULONG cont_count,
                                     UPNP_DEVICE_BROWSE_ENTITY *item_browsed)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;
    MAG_ULONG cont_indx = 0;
    UPNP_DEVICE_BROWSE_ENTITY new_item;

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("resp_handle  = %lu, cont_count = %lu item_browsed = %p",resp_handle, cont_count, item_browsed));

    for(cont_indx = 0 ;((cont_indx <cont_count) && (ret_status == MAG_STATUS_OK));
        cont_indx++)
    {
        memset(&new_item, 0 , sizeof(new_item));
        initBrowseItem(&new_item);
        new_item.device_id = item_browsed->device_id;
        new_item.device_udn = item_browsed->device_udn;
        new_item.friendly_name = item_browsed->friendly_name;
        new_item.browse_list = item_browsed->browse_list;
        new_item.requested_count = MAX_NUM_OF_ITEMS_REQUESTED_AT_ONCE;

        ret_status = GetObjectIdFromResp(resp_handle, cont_indx, &new_item.object_id);

        if(ret_status == MAG_STATUS_OK)
            ret_status = AddToBackUpnpBrowsableItemToDlist(&new_item.browse_list ,
                                                           &new_item);
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

void UpdateSearchableItemCount(UPNP_DEVICE_BROWSE_ENTITY *item,
                              MAG_ULONG total_count,
                              MAG_ULONG num_returned)
{
    item->total_count = total_count;
    item->start_index += num_returned; /* Update the start index for the next browse query */
	MAG_LOG_PARAMS(( " UpdateSearchableItemCount item->start_index = %d item->total_count =%d \n",item->start_index , item->total_count ));
}

MAG_STATUS HandleSearchSuccess(MAG_PAYLOAD_UPNP_SEARCH_RESP *resp_payload)
{
    NAV_SEARCH_RESPONSE *resp = (NAV_SEARCH_RESPONSE *)resp_payload->response;
    UPNP_DEVICE_BROWSE_ENTITY *item_browsed =  (UPNP_DEVICE_BROWSE_ENTITY *)resp_payload->user_ctx;
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    MAG_ULONG container_count = 0;
    MAG_ULONG item_count = 0;
    MAG_ULONG num_returned = 0;
    MAG_ULONG total_count = 0;
    MA_DB_STATUS db_status;

    MAG_FN_ENTRY();

    ret_status = GetSearchTotalCount(resp, &total_count);

    if(ret_status == MAG_STATUS_OK)
        ret_status = GetSearchNumreturned(resp, &num_returned);

    if(ret_status == MAG_STATUS_OK)
        ret_status = GetSearchContainerCount(resp, &container_count);

    if(ret_status == MAG_STATUS_OK)
        ret_status = GetSearchItemCount(resp, &item_count);

    if((container_count) && (ret_status == MAG_STATUS_OK))
         ret_status = AddContainersToBrowseList(resp->mrdvr_resp_handle,
                                                container_count, item_browsed);

    if(ret_status == MAG_STATUS_OK)
    {
        if ((item_browsed->start_index == 0) &&
            (item_browsed->aggregate_info == NULL))
        {
            /* Invalidate the cache data for the first set of response */
            UpdateDBEntriesInvalid(item_browsed);
        }
        UpdateSearchableItemCount(item_browsed, total_count, num_returned);
    }

    MAG_LOG_PARAMS(("HandleSearchSuccess resp->p_dlna_object = %d \n",resp->p_dlna_object));

    if(item_count)
    {
        item_browsed->data_util_handle.num_of_items = item_count;
        item_browsed->data_util_handle.nav_tool_resp_handle = resp->mrdvr_resp_handle;
        /* retreival offset is set to container count because navtools gives containers first and then items */
        item_browsed->data_util_handle.retrieval_offset = container_count;
        item_browsed->data_util_handle.browse_entity = (void *)item_browsed;

        load_upnp_data_util_with_handlers(&(item_browsed->data_util_handle));

        /* Issue a write call */
        db_status = MA_DB_Write((DATA_UTIL_RESPONSE*)(&(item_browsed->data_util_handle)),
                                 item_count);

        ret_status = (db_status == MA_DB_STATUS_OK)? MAG_STATUS_OK : MAG_STATUS_ERR;
    }
    else
    {
        MAG_LOG_INFO(("No Items to write hence fetch next set of objects "));

        /* Release navigator resp handle here as we have nothing more to query */
        NAVTOOLS_API_DestroyRespHandle(resp->mrdvr_resp_handle);

        /* Reset the aggregation flag */
        SetAggregationStatus(MAG_FALSE);

        /* There are no items so process next browse request */
        ret_status = PostAggregateEvent();
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


static void UpdateDBEntriesInvalid(UPNP_DEVICE_BROWSE_ENTITY *item_browsed)
{
    MAG_ULONG fliter_count = 0, update_count = 0;
    MA_DB_UPDATE_INFO update_info = {0};
    MA_DB_FILTER_PARAMS filter_params[1] = {0};
    MA_DB_FILTER_PARAMS update_filter_params[1] = {0};

    MAG_DECLARE_FN();

    /* Invalidate the cache data for the first set of response */
    MAG_LOG_INFO(("INVALIDATE THE CACHE of UDN[%s]", item_browsed->device_udn));

    filter_params[fliter_count].property = MA_DB_PROPERTY_OBJ_UDN;
    filter_params[fliter_count].request_value.string.string_type =
                            MA_DB_STRING_TYPE_PLAIN_STRING;
    filter_params[fliter_count].request_value.string.string_data.plain_string.pString =
                            (char *)item_browsed->device_udn;
    filter_params[fliter_count].request_value.string.string_data.plain_string.string_len =
                            MAG_MAX_UDN_LEN;
    fliter_count++;

    update_filter_params[update_count].property = MA_DB_PROPERTY_VALID_ENTRY;
    update_filter_params[update_count].request_value.string.string_type =
                            MA_DB_STRING_TYPE_PLAIN_STRING;
    update_filter_params[update_count].request_value.string.string_data.plain_string.pString =
                            MA_DB_PROPERTY_VALID_ENTRY_VALUE_INVALID;
    update_filter_params[update_count].request_value.string.string_data.plain_string.string_len =
                            MA_DB_PROPERTY_VALID_ENTRY_MAX_LEN;
    update_count++;

    update_info.filter_params = &filter_params;
    update_info.num_of_filter_params = fliter_count;

    update_info.update_params = &update_filter_params;
    update_info.num_of_update_params = update_count;
    update_info.update_complete_cb = NULL;

    MA_DB_Update(&update_info);
}


MAG_STATUS HandleSearchError(MAG_PAYLOAD_UPNP_SEARCH_RESP *resp_payload)
{
    UPNP_DEVICE_BROWSE_ENTITY *item_browsed =  (UPNP_DEVICE_BROWSE_ENTITY *)resp_payload->user_ctx;
    MAG_STATUS ret_status;

    MAG_FN_ENTRY();

    /* Notify aggregation completed callback if registered */
    if (NULL != item_browsed->aggregate_info)
    {
        MAG_LOG_INFO(("Posting Aggregation completed callback: Search Error"));

        PostAggregateItemCb(MAG_AGGREGATE_STATUS_FAILED);
    }

    /*If we get a search Error we try to search next device */
    ret_status = RemoveUpnpDeviceFromQueue(item_browsed->device_id);

    /* Reset the aggregation flag */
    SetAggregationStatus(MAG_FALSE);

    ret_status = PostAggregateEvent();

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_STATUS HandleSearchEmpty(MAG_PAYLOAD_UPNP_SEARCH_RESP *resp_payload)
{
    MAG_STATUS ret_status;
    NAV_SEARCH_RESPONSE *resp = (NAV_SEARCH_RESPONSE *)resp_payload->response;
    UPNP_DEVICE_BROWSE_ENTITY *item_browsed =  (UPNP_DEVICE_BROWSE_ENTITY *)resp_payload->user_ctx;

    MAG_FN_ENTRY();

    /* Notify aggregation completed callback if registered */
    if (NULL != item_browsed->aggregate_info)
    {
        MAG_LOG_INFO(("Posting Aggregation completed callback: Search Empty"));

        PostAggregateItemCb(MAG_AGGREGATE_STATUS_FAILED);
    }

    /* Release navigator resp handle here as we have nothing more to query */
    NAVTOOLS_API_DestroyRespHandle(resp->mrdvr_resp_handle);

    /*If we get a search Empty we try to search next container */
    freeBrowseItem(item_browsed);

    /* remove the searchable item from the list */
    (void)RemoveFirstItemFromBrowseList(item_browsed->browse_list);

    /* Reset the aggregation flag */
    SetAggregationStatus(MAG_FALSE);

    /* There are no items so process next search request */
    ret_status = PostAggregateEvent();

    MAG_FN_EXIT(ret_status);

    return ret_status;
}


void HandleSearchResponseEvent(uint32_t event_id, void *payload)
{
    MAG_PAYLOAD_UPNP_SEARCH_RESP *resp_payload = (MAG_PAYLOAD_UPNP_SEARCH_RESP *)payload;

    MAG_FN_ENTRY();
    MAG_LOG_PARAMS(("event_id = %lu payload = %p ",event_id, payload));

    MAG_LOG_INFO(("resp_payload->ntfy_type = %u",resp_payload->ntfy_type));

    switch(resp_payload->ntfy_type)
    {
        case NAV_SEARCH_OK:
        {
            HandleSearchSuccess(resp_payload);
        }
        break;

        case NAV_SEARCH_NOT_OK:
        {
            HandleSearchError(resp_payload);
        }
        break;

        case NAV_SEARCH_EMPTY:
        {
            HandleSearchEmpty(resp_payload);
        }
        break;

        default:
            break;
    }

    AggregatorMgrFreeMemory(resp_payload->response);
    AggregatorMgrFreeMemory(resp_payload);
    return;
}

NAV_API_STATUS SearchCallBackFun(
                         NAV_OPERATION_HANDLE       search_session_hdl,
                         void *                     search_response,
                         NAV_SEARCH_NOTIFY_TYPE     ntfy_type,
                         NAV_API_TYPE               api_type,
                         NAV_INT32                  upnp_error_code,
                         NAV_USER_COOKIE            user_ctx)
{
    MAG_PAYLOAD_UPNP_SEARCH_RESP *payload = NULL;
    MAG_MESSAGE msg;

    MAG_FN_ENTRY();
    MAG_LOG_INFO(("search_session_hdl = %lu search_response  = %p ntfy_type = %lu api_type = %lu upnp_error_code = %d user_ctx = %p",
                   search_session_hdl,search_response,ntfy_type,api_type,upnp_error_code,user_ctx));

    memset(&msg, 0 , sizeof(msg));
    payload = (MAG_PAYLOAD_UPNP_SEARCH_RESP *)AggregatorMgrAllocMemory(sizeof(*payload));
    if(payload)
    {
        payload->response = (NAV_SEARCH_RESPONSE *)AggregatorMgrAllocMemory(sizeof(NAV_SEARCH_RESPONSE));
        if(payload->response)
        {
            memcpy(payload->response, search_response,
                   sizeof(NAV_BROWSE_RESPONSE));
            payload->ntfy_type = ntfy_type;
            payload->user_ctx = user_ctx;

            msg.event = MAG_EV_UPNP_BROWSE_RESP;
            msg.handler = HandleSearchResponseEvent;
            msg.msg_size = sizeof(msg);
            msg.payload = payload;

            if(Mag_Execute_Async(&msg) != MAG_STATUS_OK)
            {
                MAG_LOG_ERROR(("Failed to post MAG_EV_UPNP_BROWSE_RESP event "));
                AggregatorMgrFreeMemory(payload->response);
                AggregatorMgrFreeMemory(payload);
            }
        }
        else
        {
            AggregatorMgrFreeMemory(payload);
            MAG_LOG_ERROR(("Memory Allocation failed !!!"));
        }
    }
    else
    {
        MAG_LOG_ERROR(("Memory Allocation failed !!!"));
    }

    MAG_FN_EXIT(NAV_STATUS_OK);
    return NAV_STATUS_OK;
}

MAG_STATUS Mag_SearchUPNPDevice(UPNP_DEVICE_BROWSE_ENTITY *browsable_item,
                                MAG_COOKIE cookie)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    NAV_USER_COOKIE nav_usr_tag = (NAV_USER_COOKIE)cookie;
    NAV_API_STATUS  navigator_status = NAV_STATUS_NOT_OK;
    NAV_SEARCH_REQUEST          search_request;

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("browsable_item = %p cookie = %p ", browsable_item,cookie));

    memset(&search_request, 0, sizeof(NAV_SEARCH_REQUEST));
    MAG_LOG_PARAMS(("Prepare search request  "));
    search_request.starting_index = browsable_item->start_index;
    search_request.requested_count = browsable_item->requested_count;
    search_request.param_bag = PARAMBAG_INVALID_HANDLE;

    search_request.application_mem.allocated_memory = NULL;
    search_request.application_mem.allocate_size = 0;

    navigator_status = NAVIGATOR_API_Search(
                             f_search_session_handle,
                             browsable_item->browse_pbag,
                             &search_request,
                             nav_usr_tag);
     if(navigator_status == NAV_STATUS_OK)
     {
         ret_status = MAG_STATUS_OK;
         MAG_LOG_PARAMS(( " NAVIGATOR_API_Search navigator_status = %d \n",navigator_status));
     }
     else if (navigator_status == NAV_STATUS_ASYNC)
     {
         MAG_LOG_PARAMS(("NAVIGATOR_API_Search NAV_STATUS_ASYNC navigator_status = %d \n",navigator_status));
         ret_status = MAG_STATUS_OK;
     }
     else
     {
         MAG_LOG_ERROR(("NAVIGATOR_API_Search failed status= %lu ",
                        navigator_status));
     }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_STATUS Mag_InitSearchHelper(void)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    NAV_API_STATUS  navigator_status = NAV_STATUS_NOT_OK;

    MAG_DECLARE_FN();
    MAG_FN_ENTRY();

    ret_status = createSearchSessionPBAG();

    if(ret_status == MAG_STATUS_OK)
    {
        navigator_status = NAVIGATOR_API_CreateSearchSession(&f_search_session_handle,
                                                             getSearchPbagAsRet(),
                                                             SearchCallBackFun);

        ret_status = (navigator_status == NAV_STATUS_OK)? MAG_STATUS_OK : MAG_STATUS_ERR;

        MAG_LOG_INFO(("NAVIGATOR_API_CreateSearchSession returns status = %lu",navigator_status));
    }
    else
    {
        MAG_LOG_ERROR(( "createSearchSessionPBAG failed \n"));
    }

    MAG_FN_EXIT(ret_status);

    return ret_status;
}




