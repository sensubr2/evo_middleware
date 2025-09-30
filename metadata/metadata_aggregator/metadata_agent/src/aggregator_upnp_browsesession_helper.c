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
#include "aggregator_upnp_browsesession_helper.h"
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

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

static NAV_OPERATION_HANDLE f_browse_session_handle;

MAG_STATUS GetContainerCount(NAV_BROWSE_RESPONSE *resp, MAG_ULONG *cont_count);
MAG_STATUS GetItemCount(NAV_BROWSE_RESPONSE *resp, MAG_ULONG *item_count);
MAG_STATUS GetTotalCount(NAV_BROWSE_RESPONSE *resp, MAG_ULONG *total_count);
MAG_STATUS GetNumreturned(NAV_BROWSE_RESPONSE *resp, MAG_ULONG *num_returned);
static MAG_STATUS GetObjectIdFromResp(MAG_ULONG resp_handle, MAG_ULONG resp_indx, SYSTEMSTRING_Handle *obj_id);
static MAG_STATUS AddContainersToBrowseList(MAG_ULONG resp_handle,
                                     MAG_ULONG cont_count,
                                     UPNP_DEVICE_BROWSE_ENTITY *item_browsed);
void UpdateBrowsableItemCount(UPNP_DEVICE_BROWSE_ENTITY *item,
                              MAG_ULONG total_count,
                              MAG_ULONG num_returned);
MAG_STATUS HandleBrowseSuccess(MAG_PAYLOAD_UPNP_BROWSE_RESP *resp_payload);
MAG_STATUS HandleBrowseError(MAG_PAYLOAD_UPNP_BROWSE_RESP *resp_payload);
MAG_STATUS HandleBrowseEmpty(MAG_PAYLOAD_UPNP_BROWSE_RESP *resp_payload);
void HandleEvBrowseResponse(uint32_t event_id, void *payload);

MAG_STATUS GetContainerCount(NAV_BROWSE_RESPONSE *resp, MAG_ULONG *cont_count)
{
    /*NAVT_STATUS nav_status = NAVT_STATUS_NOT_OK;*/
    MAG_STATUS ret_status = MAG_STATUS_OK;

    MAG_DECLARE_FN();
/*
    nav_status = NAVTOOLS_API_GetResponse_count(resp->mrdvr_resp_handle, RESP_COUNT_CONTAINER, cont_count);
    ret_status = (nav_status == NAVT_STATUS_OK) ? MAG_STATUS_OK : MAG_STATUS_ERR;
*/

    *cont_count = resp->containers_returned;

    MAG_LOG_INFO(("Container Count = %lu",*cont_count));
    MAG_FN_EXIT(ret_status);

    return ret_status;
}


MAG_STATUS GetItemCount(NAV_BROWSE_RESPONSE *resp, MAG_ULONG *item_count)
{
    /*NAVT_STATUS nav_status = NAVT_STATUS_OK;*/
    MAG_STATUS ret_status = MAG_STATUS_OK;

    MAG_DECLARE_FN();

/*
    nav_status = NAVTOOLS_API_GetResponse_count(resp->mrdvr_resp_handle, RESP_COUNT_ITEM, item_count);
    ret_status = (nav_status == NAVT_STATUS_OK) ? MAG_STATUS_OK : MAG_STATUS_ERR;
*/
    *item_count = resp->items_returned;
    MAG_LOG_INFO(("Item Count = %lu",*item_count));
    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS GetTotalCount(NAV_BROWSE_RESPONSE *resp, MAG_ULONG *total_count)
{
    /*NAVT_STATUS nav_status = NAVT_STATUS_OK;*/
    MAG_STATUS ret_status = MAG_STATUS_OK;

    MAG_DECLARE_FN();

/*
    nav_status = NAVTOOLS_API_GetResponse_count(resp->mrdvr_resp_handle, RESP_COUNT_TOTAL,
                                                total_count);
    ret_status = (nav_status == NAVT_STATUS_OK) ? MAG_STATUS_OK : MAG_STATUS_ERR;
*/

    *total_count = resp->total_count;
    MAG_LOG_INFO(("total_count = %lu",*total_count));
    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS GetNumreturned(NAV_BROWSE_RESPONSE *resp, MAG_ULONG *num_returned)
{
    /*NAVT_STATUS nav_status  =NAVT_STATUS_NOT_OK;*/
    MAG_STATUS ret_status = MAG_STATUS_OK;

    MAG_DECLARE_FN();

/*
    nav_status = NAVTOOLS_API_GetResponse_count(resp->mrdvr_resp_handle, RESP_COUNT_NUM_RETURNED, num_returned);
    ret_status = (nav_status == NAVT_STATUS_OK) ? MAG_STATUS_OK : MAG_STATUS_ERR;
*/

    *num_returned = resp->number_returned;
    MAG_LOG_INFO(("num_returned = %lu",*num_returned));
    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS GetObjectIdFromResp(MAG_ULONG resp_handle, MAG_ULONG resp_indx, SYSTEMSTRING_Handle *obj_id)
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

MAG_STATUS AddContainersToBrowseList(MAG_ULONG resp_handle,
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

void UpdateBrowsableItemCount(UPNP_DEVICE_BROWSE_ENTITY *item,
                              MAG_ULONG total_count,
                              MAG_ULONG num_returned)
{
    item->total_count = total_count;
    item->start_index += num_returned; /* Update the start index for the next browse query */
}

MAG_STATUS HandleBrowseSuccess(MAG_PAYLOAD_UPNP_BROWSE_RESP *resp_payload)
{
    NAV_BROWSE_RESPONSE *resp = (NAV_BROWSE_RESPONSE *)resp_payload->response;
    UPNP_DEVICE_BROWSE_ENTITY *item_browsed =  (UPNP_DEVICE_BROWSE_ENTITY *)resp_payload->user_ctx;
    MA_DB_FILTER_PARAMS filter_params = {0};
    MA_DB_DELETE_INFO db_delete_info = {0};
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    MAG_ULONG container_count = 0;
    MAG_ULONG item_count = 0;
    MAG_ULONG num_returned = 0;
    MAG_ULONG total_count = 0;
    MA_DB_STATUS db_status;

    MAG_FN_ENTRY();

    ret_status = GetTotalCount(resp, &total_count);

    if(ret_status == MAG_STATUS_OK)
        ret_status = GetNumreturned(resp, &num_returned);

    if(ret_status == MAG_STATUS_OK)
        ret_status = GetContainerCount(resp, &container_count);

    if(ret_status == MAG_STATUS_OK)
        ret_status = GetItemCount(resp, &item_count);

    if((container_count) && (ret_status == MAG_STATUS_OK))
         ret_status = AddContainersToBrowseList(resp->mrdvr_resp_handle,
                                                container_count, item_browsed);

    if(ret_status == MAG_STATUS_OK)
    {
        if((item_browsed->start_index == 0) &&
            (item_browsed->aggregate_info == NULL))
        {
            /* Delete the cache data for the first set of response */
            MAG_LOG_INFO(("CLEARING THE CACHE of UDN[%s]", item_browsed->device_udn));

            filter_params.property = MA_DB_PROPERTY_OBJ_UDN;
            filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
            filter_params.request_value.string.string_data.plain_string.pString = item_browsed->device_udn;
            filter_params.request_value.string.string_data.plain_string.string_len = MAG_MAX_UDN_LEN;
            db_delete_info.filter_params = &filter_params;
            db_delete_info.num_of_filter_params = 1;

            /* Delete the cache */
            MA_DB_Delete(&db_delete_info);
        }
        UpdateBrowsableItemCount(item_browsed, total_count, num_returned);
    }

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

MAG_STATUS HandleBrowseError(MAG_PAYLOAD_UPNP_BROWSE_RESP *resp_payload)
{
    UPNP_DEVICE_BROWSE_ENTITY *item_browsed =  (UPNP_DEVICE_BROWSE_ENTITY *)resp_payload->user_ctx;
    MAG_STATUS ret_status;

    MAG_FN_ENTRY();

    /*If we get a Browse Error we try to browse next device */
    ret_status = RemoveUpnpDeviceFromQueue(item_browsed->device_id);

    /* Reset the aggregation flag */
    SetAggregationStatus(MAG_FALSE);

    ret_status = PostAggregateEvent();

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_STATUS HandleBrowseEmpty(MAG_PAYLOAD_UPNP_BROWSE_RESP *resp_payload)
{
    MAG_STATUS ret_status;
    NAV_BROWSE_RESPONSE *resp = (NAV_BROWSE_RESPONSE *)resp_payload->response;
    UPNP_DEVICE_BROWSE_ENTITY *item_browsed =  (UPNP_DEVICE_BROWSE_ENTITY *)resp_payload->user_ctx;

    MAG_FN_ENTRY();

    /* Release navigator resp handle here as we have nothing more to query */
    NAVTOOLS_API_DestroyRespHandle(resp->mrdvr_resp_handle);

    /*If we get a Browse Empty we try to browse next container */
    freeBrowseItem(item_browsed);

    /* remove the browsable item from the list */
    (void)RemoveFirstItemFromBrowseList(item_browsed->browse_list);

    /* Reset the aggregation flag */
    SetAggregationStatus(MAG_FALSE);

    /* There are no items so process next browse request */
    ret_status = PostAggregateEvent();

    MAG_FN_EXIT(ret_status);

    return ret_status;
}


void HandleEvBrowseResponse(uint32_t event_id, void *payload)
{
    MAG_PAYLOAD_UPNP_BROWSE_RESP *resp_payload = (MAG_PAYLOAD_UPNP_BROWSE_RESP *)payload;

    MAG_FN_ENTRY();
    MAG_LOG_PARAMS(("event_id = %lu payload = %p ",event_id, payload));

    MAG_LOG_INFO(("resp_payload->ntfy_type = %u",resp_payload->ntfy_type));

    switch(resp_payload->ntfy_type)
    {
        case NAV_BROWSE_OK:
        {
            HandleBrowseSuccess(resp_payload);
        }
        break;

        case NAV_BROWSE_NOT_OK:
        {
            HandleBrowseError(resp_payload);
        }
        break;

        case NAV_BROWSE_EMPTY:
        {
            HandleBrowseEmpty(resp_payload);
        }
        break;

        default:
            break;
    }

    AggregatorMgrFreeMemory(resp_payload->response);
    AggregatorMgrFreeMemory(resp_payload);
    return;
}

NAV_API_STATUS BrowseCallBackFun(
                         NAV_OPERATION_HANDLE       browse_session_hdl,
                         void *                     browse_response,
                         NAV_BROWSE_NOTIFY_TYPE     ntfy_type,
                         NAV_API_TYPE               api_type,
                         NAV_INT32                  upnp_error_code,
                         NAV_USER_COOKIE            user_ctx)
{
    MAG_PAYLOAD_UPNP_BROWSE_RESP *payload = NULL;
    MAG_MESSAGE msg;

    MAG_FN_ENTRY();
    MAG_LOG_INFO(("browse_session_hdl = %lu browse_response  = %p ntfy_type = %lu api_type = %lu upnp_error_code = %d user_ctx = %p",
                   browse_session_hdl,browse_response,ntfy_type,api_type,upnp_error_code,user_ctx));

    memset(&msg, 0 , sizeof(msg));

    payload = (MAG_PAYLOAD_UPNP_BROWSE_RESP *)AggregatorMgrAllocMemory(sizeof(*payload));
    if(payload)
    {
        payload->response = (NAV_BROWSE_RESPONSE *)AggregatorMgrAllocMemory(sizeof(NAV_BROWSE_RESPONSE));
        if(payload->response)
        {
            memcpy(payload->response, browse_response,
                   sizeof(NAV_BROWSE_RESPONSE));
            payload->ntfy_type = ntfy_type;
            payload->user_ctx = user_ctx;

            msg.event = MAG_EV_UPNP_BROWSE_RESP;
            msg.handler = HandleEvBrowseResponse;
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



MAG_STATUS Mag_BrowseUPNPDevice(UPNP_DEVICE_BROWSE_ENTITY *browsable_item,
                                MAG_COOKIE cookie)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    NAV_BROWSE_REQUEST  browse_request;
    NAV_USER_COOKIE nav_usr_tag = (NAV_USER_COOKIE)cookie;
    NAV_API_STATUS  navigator_status = NAV_STATUS_NOT_OK;

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("browsable_item = %p cookie = %p ", browsable_item,cookie));

    memset(&browse_request, 0, sizeof(NAV_BROWSE_REQUEST));

    browse_request.object_id = Util_Get_String_From_SysString(browsable_item->object_id);
    if(NULL != browse_request.object_id)
    {
        MAG_LOG_INFO(("Object ID = %s",browse_request.object_id));

        browse_request.starting_index  = browsable_item->start_index;
        browse_request.requested_count = browsable_item->requested_count;
        browse_request.browse_flag  = NAV_BROWSE_DIRETCHILDREN;

        /* Fill Navigator Request Filter struct */
        browse_request.property_filters.filter_type     = NULL;
        browse_request.property_filters.no_of_values    = (uint8_t)0;
        browse_request.property_filters.param_bag       = PARAMBAG_INVALID_HANDLE;

        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;

        navigator_status = NAVIGATOR_API_Browse(
                                f_browse_session_handle,
                                browsable_item->browse_pbag,
                                &browse_request,
                                nav_usr_tag);

        if((navigator_status == NAV_STATUS_OK) ||
            (navigator_status == NAV_STATUS_ASYNC))
        {
            ret_status = MAG_STATUS_OK;
        }
        else
        {
            MAG_LOG_ERROR(("NAVIGATOR_API_Browse failed status= %lu ",
                           navigator_status));
        }

        AggregatorMgrFreeMemory(browse_request.object_id);
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

NAV_OPERATION_HANDLE GetBrowseSessionHandle(void)
{
    return f_browse_session_handle;
}

char *GetDeviceUDNFromBrowseEntity(void *browse_entity)
{
    UPNP_DEVICE_BROWSE_ENTITY *browse_item = (UPNP_DEVICE_BROWSE_ENTITY *)browse_entity;

    return ((char *)browse_item->device_udn);
}

char *GetFriendlyNameFromBrowseEntity(void *browse_entity)
{
    UPNP_DEVICE_BROWSE_ENTITY *browse_item = (UPNP_DEVICE_BROWSE_ENTITY *)browse_entity;

    return ((char *)browse_item->friendly_name);
}

#ifdef MAG_BROWSE
MAG_STATUS Mag_InitBrowseHelper(void)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    NAV_API_STATUS  navigator_status = NAV_STATUS_NOT_OK;

    MAG_DECLARE_FN();
    MAG_FN_ENTRY();

    ret_status = createBrowseSessionPBAG();

    if(ret_status == MAG_STATUS_OK)
    {
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&f_browse_session_handle,
                                                             getBrowsePbagAsRet(),
                                                             (NAV_BrowseCallBackFn)BrowseCallBackFun);

        ret_status = (navigator_status == NAV_STATUS_OK)? MAG_STATUS_OK : MAG_STATUS_ERR;

        MAG_LOG_INFO(("NAVIGATOR_API_BrowseCreateSession returns status = %lu",navigator_status));
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}
#endif

