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
#include "systemalarm.h"
#include "aggregator_task.h"
#include "aggregator_context_helper.h"
#include "aggregator_device_mgr.h"
#include "aggregator_memory_helper.h"
#include "aggregator_debug.h"
#include "aggregator_upnp_device_browselist.h"
#include "aggregator_upnp_device_mgr.h"
#include "aggregator_device_cache.h"
#include "ma_db_api.h"
#include "ma_db_write_api.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/


static SYSTEMUTIL_DLIST_List_t f_dev_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
static MAG_BOOL f_is_aggregation_in_progress = MAG_FALSE;

static MAG_AGGREGATE_INFO f_aggregate_info;

static MAG_STATUS CovertMagDataToDbData(MAG_PROPERTY_INFO   *property,
                                        MA_DB_FILTER_PARAMS *db_filter);

static MAG_BOOL IsStringProperty(DATA_PROPERTY_ID prop_id);

static void DeleteCompleteCb(MA_DB_DELETE_INFO *delete_info, MA_DB_STATUS status);

static void GetDeviceUDNFromPropertyList(MAG_PROPERTY_INFO  *property,
                                        MAG_ULONG           num_of_property,
                                        MAG_UBYTE           **device_udn);

extern DATA_UTIL_STATUS Convert_Util_Prop_To_Ma_Db_Prop(
                DATA_PROPERTY_ID data_util_prop_id, MA_DB_PROPERTY_ID *ma_db_prop_id);

MAG_ULONG GetMaxDevicesSupported(void)
{
    return ((MAG_ULONG)MAXIMUM_DEVICES_SUPPORTED);
}

MAG_STATUS CreateDeviceList(SYSTEMUTIL_DLIST_List_t *device_list)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;

    MAG_DECLARE_FN();

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Create(device_list,
                                GetAggregatorHelperContext(),
                                (uint32_t)GetMaxDevicesSupported()))
    {
        ret_status = MAG_STATUS_OK;
    }

    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS DestroyDeviceList(SYSTEMUTIL_DLIST_List_t device_list)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_Count_t result_count = 0;
    MAG_ULONG indx = 0;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    AGGR_DEV_MGR_DEVICE *device = NULL;

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("device_list = %lu",device_list));

    if(device_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        do
        {
            sys_status = SYSTEMUTIL_DLIST_Count(device_list, &result_count);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Count failed status = %d", sys_status));
                break;
            }

            for(indx = 0U; indx < result_count ; indx++)
            {
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(device_list, &lnode);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_RemoveFirst failed status = %d", sys_status));
                    break;
                }

                device = (AGGR_DEV_MGR_DEVICE *)SYSTEMUTIL_DLIST_NodeGet(lnode);
                device->methods.free_device_data(device->device_data);
                AggregatorMgrFreeMemory(device);

                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(lnode);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed status = %d", sys_status));
                    break;
                }

                lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            }
        }while(false);

        sys_status = SYSTEMUTIL_DLIST_Destroy(device_list);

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

MAG_STATUS Mag_InitDeviceList(void)
{
    MAG_STATUS ret_status;

    ret_status  = CreateDeviceList(&f_dev_list);

    return ret_status;
}

MAG_STATUS Mag_TermDeviceList(void)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;

    if(f_dev_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        ret_status = DestroyDeviceList(f_dev_list);
        f_dev_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    }

    return ret_status;
}

SYSTEMUTIL_DLIST_List_t *GetDevList(void)
{
    return &f_dev_list;
}

MAG_ULONG GetDeviceListCount(void)
{
    SYSTEMUTIL_DLIST_Count_t count = 0;

    MAG_DECLARE_FN();

    (void)SYSTEMUTIL_DLIST_Count(f_dev_list, &count);

    MAG_LOG_INFO(("Device List Count = %lu",count));

    return (MAG_ULONG)count;
}


MAG_BOOL IsAggregationInProgress(void)
{
    return (f_is_aggregation_in_progress);
}

void SetAggregationStatus(MAG_BOOL status)
{
    f_is_aggregation_in_progress = status;
}

AGGR_DEV_MGR_DEVICE *retreiveDeviceInFront()
{
    SYSTEMUTIL_DLIST_ListNode_t first_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    AGGR_DEV_MGR_DEVICE *device = NULL;

    first_node = SYSTEMUTIL_DLIST_First(f_dev_list);

    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != first_node)
    {
        device = (AGGR_DEV_MGR_DEVICE *)SYSTEMUTIL_DLIST_NodeGet(first_node);
    }

    return device;
}

SYSTEMUTIL_DLIST_ListNode_t CreateNewDeviceNode(AGGR_DEV_MGR_DEVICE* newly_added_device)
{
    SYSTEMUTIL_DLIST_ListNode_t node_to_insert = NULL;
    AGGR_DEV_MGR_DEVICE *item_to_insertable = NULL;
    SYSTEM_STATUS  system_status = SYSTEMUTIL_STATUS_OK;

    MAG_DECLARE_FN();

    item_to_insertable = (AGGR_DEV_MGR_DEVICE *)AggregatorMgrAllocMemory(sizeof(AGGR_DEV_MGR_DEVICE));
    if(item_to_insertable)
    {
        memcpy(item_to_insertable, newly_added_device, sizeof(AGGR_DEV_MGR_DEVICE));

        system_status = SYSTEMUTIL_DLIST_NodeCreate((&node_to_insert),
                                                    GetAggregatorHelperContext(),
                                                    item_to_insertable);

        if(system_status != SYSTEMUTIL_STATUS_OK)
        {
            MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed status = 0x%x",system_status));
            AggregatorMgrFreeMemory(item_to_insertable);
        }
    }
    else
    {
        MAG_LOG_ERROR(("failed to allocate memory "));
    }

    return node_to_insert;
}

MAG_STATUS appendDeviceToQueue(AGGR_DEV_MGR_DEVICE* newly_added_device)
{
    SYSTEMUTIL_DLIST_ListNode_t node_to_insert = NULL;
    SYSTEMUTIL_DLIST_List_t *dev_list = NULL;
    SYSTEM_STATUS  system_status = SYSTEMUTIL_STATUS_OK;
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    void *node_data = NULL;

    MAG_DECLARE_FN();
    node_to_insert = CreateNewDeviceNode(newly_added_device);

    if(node_to_insert)
    {
        dev_list = GetDevList();
        if(NULL != *dev_list)
        {
            system_status = SYSTEMUTIL_DLIST_Append(*dev_list,
                                                    node_to_insert);

            if(system_status == SYSTEMUTIL_STATUS_OK)
            {
                ret_status = MAG_STATUS_OK;
            }
            else
            {
                MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed !!! system_status = 0x%x",system_status));
                node_data = SYSTEMUTIL_DLIST_NodeGet(node_to_insert);
                AggregatorMgrFreeMemory(node_data);
            }
        }
    }

    return ret_status;
}

MAG_STATUS prependDeviceToQueue(AGGR_DEV_MGR_DEVICE* newly_added_device)
{
   SYSTEMUTIL_DLIST_ListNode_t node_to_insert = NULL;
    SYSTEMUTIL_DLIST_List_t *dev_list = NULL;
    SYSTEM_STATUS  system_status = SYSTEMUTIL_STATUS_OK;
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    void *node_data = NULL;

    MAG_DECLARE_FN();

    node_to_insert = CreateNewDeviceNode(newly_added_device);

    if(node_to_insert)
    {
        dev_list = GetDevList();
        if(NULL != *dev_list)
        {
            system_status = SYSTEMUTIL_DLIST_Prepend(*dev_list,
                                                     node_to_insert);

            if(system_status == SYSTEMUTIL_STATUS_OK)
            {
                ret_status = MAG_STATUS_OK;
            }
            else
            {
                MAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed !!! system_status = 0x%x",system_status));
                node_data = SYSTEMUTIL_DLIST_NodeGet(node_to_insert);
                AggregatorMgrFreeMemory(node_data);
            }
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

void HandleStartAggregateEvent(uint32_t event_id, void *payload)
{
    AGGR_DEV_MGR_DEVICE *device = NULL;

    MAG_FN_ENTRY();

    if (IsAggregationInProgress() == MAG_FALSE)
    {
        device = (AGGR_DEV_MGR_DEVICE *)retreiveDeviceInFront();

        if(device)
        {
            if(device->methods.start_aggregate(device) == MAG_STATUS_OK)
            {
                SetAggregationStatus(MAG_TRUE);
            }
        }
    }
    else
    {
        MAG_LOG_INFO(("Aggregation is already in progress so ignoring the the event "));
    }

    return;
}

MAG_STATUS PostAggregateEvent(void)
{
    MAG_MESSAGE msg;
    MAG_STATUS status = MAG_STATUS_ERR;

    MAG_DECLARE_FN();
    MAG_FN_ENTRY();

    memset(&msg, 0 , sizeof(msg));

    msg.event = MAG_EV_START_AGGREGATE;
    msg.handler = HandleStartAggregateEvent;
    msg.msg_size  = sizeof(msg);
    msg.payload = NULL;

    status = Mag_Execute_Async(&msg);

    MAG_FN_EXIT(status);
    return status;
}

MAG_STATUS removeDeviceFromQueue(void *device_data,
                      SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_ompare_fn)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    SYSTEMUTIL_DLIST_List_t *dev_list = NULL;
    SYSTEM_STATUS  system_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t node_to_delete =  NULL;
    AGGR_DEV_MGR_DEVICE *node_data = NULL;

    MAG_DECLARE_FN();

    dev_list = GetDevList();
    if(NULL != *dev_list)
    {
        node_to_delete = SYSTEMUTIL_DLIST_Find(*dev_list, (void *)device_data,
                                               device_ompare_fn);
        if(NULL != node_to_delete)
        {
            node_data = (AGGR_DEV_MGR_DEVICE *)SYSTEMUTIL_DLIST_NodeGet(node_to_delete);
            node_data->methods.free_device_data(node_data->device_data);

            AggregatorMgrFreeMemory((void *)node_data);

            system_status = SYSTEMUTIL_DLIST_Remove(*dev_list, node_to_delete);
            if (SYSTEMUTIL_STATUS_OK == system_status)
            {
                system_status = SYSTEMUTIL_DLIST_NodeDestroy(node_to_delete);
                if (SYSTEMUTIL_STATUS_OK == system_status)
                {
                    ret_status = MAG_STATUS_OK;
                }
            }
        }
    }

    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_BOOL IsDeviceInQueue(void *device_data,
                         SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_ompare_fn)
{
    SYSTEMUTIL_DLIST_List_t *dev_list = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node_to_delete =  NULL;
    MAG_BOOL ret_status = MAG_FALSE;

    MAG_DECLARE_FN();

    dev_list = GetDevList();
    if(NULL != *dev_list)
    {
        node_to_delete = SYSTEMUTIL_DLIST_Find(*dev_list, (void *)device_data,
                                               device_ompare_fn);
        if(NULL != node_to_delete)
        {
            ret_status = MAG_TRUE;
        }
    }

    return ret_status;
}

MAG_STATUS ProcessNextDevice()
{
    AGGR_DEV_MGR_DEVICE *device = NULL;
    MAG_STATUS ret_status = MAG_STATUS_ERR;

    device = retreiveDeviceInFront();

    if(device)
    {
        ret_status = device->methods.start_aggregate(device);
    }

    return ret_status;
}

void HandleAggregateItem(uint32_t event_id, void *payload)
{
    MAG_STATUS              ret_status = MAG_STATUS_ERR;
    MAG_AGGREGATE_INFO_PLD  *populate_payload = (MAG_AGGREGATE_INFO_PLD *)payload;
    MAG_UBYTE               *device_udn = NULL;
    MAG_ULONG               device_id = 0;
    MA_DB_FILTER_PARAMS     *filter_params = NULL;
    MA_DB_DELETE_INFO       db_delete_info = {0};
    MAG_UBYTE               property_index = 0;

    MAG_FN_ENTRY();

    ret_status = CacheAggregateInfo(&populate_payload->aggregate_info);

    MAG_LOG_INFO(("aggregate_type[%d] num_of_property[%d]",
            populate_payload->aggregate_info.aggregate_type,
            populate_payload->aggregate_info.num_of_property));
    if (MAG_AGGREGATE_TYPE_INSERT == populate_payload->aggregate_info.aggregate_type)
    {
        GetDeviceUDNFromPropertyList(populate_payload->aggregate_info.property,
                            populate_payload->aggregate_info.num_of_property,
                            &device_udn);
        MAG_LOG_INFO(("MAG_AGGREGATE_TYPE_INSERT device_udn[%s]", device_udn));
        if (NULL != device_udn)
        {
            GetDeviceIDForDeviceUDN(device_udn, &device_id);
            MAG_LOG_INFO(("device_id[%d]", device_id));
        
            ret_status = HandleNewDevice(device_id,
                                &populate_payload->aggregate_info);
            MAG_LOG_INFO(("HandleNewDevice: ret_status[%X] device_id[%d]",
                ret_status, device_id));
        }
    }
    else if (MAG_AGGREGATE_TYPE_DELETE == populate_payload->aggregate_info.aggregate_type)
    {
        MAG_LOG_INFO(("MAG_AGGREGATE_TYPE_DELETE"));

        filter_params = (MA_DB_FILTER_PARAMS *)AggregatorMgrAllocMemory(
                populate_payload->aggregate_info.num_of_property * sizeof(MA_DB_FILTER_PARAMS));
        if (NULL != filter_params)
        {
            for (property_index = 0;
                 property_index < populate_payload->aggregate_info.num_of_property;
                 property_index ++)
            {
                CovertMagDataToDbData(&populate_payload->aggregate_info.property[property_index],
                            &filter_params[property_index]);
                MAG_LOG_INFO(("property_index[%d] data_prop_id[%d] ma_db_prop_id[%d]",
                        property_index, populate_payload->aggregate_info.property[property_index].property_id,
                        filter_params[property_index].property));
            }

            db_delete_info.num_of_filter_params = populate_payload->aggregate_info.num_of_property;
            db_delete_info.filter_params = filter_params;
            db_delete_info.delete_complete_cb = DeleteCompleteCb;

            ret_status = MA_DB_Delete(&db_delete_info);
            ret_status = (ret_status == MA_DB_STATUS_OK) ? MAG_STATUS_OK: MAG_STATUS_ERR;
            
            MAG_LOG_INFO(("MA_DB_Delete: status[%X]", ret_status));

            AggregatorMgrFreeMemory(filter_params);
        }
        MAG_LOG_INFO(("MA_DB_Delete: status[%d]", ret_status));
    }

    FreePropertyInfo(populate_payload->aggregate_info.property,
                    populate_payload->aggregate_info.num_of_property);
    AggregatorMgrFreeMemory(populate_payload->aggregate_info.property);
    AggregatorMgrFreeMemory(populate_payload);

    if (MAG_STATUS_OK != ret_status)
    {
        MAG_LOG_INFO(("Posting Aggregation completed callback as FAILED, status[%d]", ret_status));

        PostAggregateItemCb(MAG_AGGREGATE_STATUS_FAILED);
    }

    MAG_FN_EXIT(ret_status);
    return;
}

static MAG_STATUS CovertMagDataToDbData(MAG_PROPERTY_INFO   *property,
                                        MA_DB_FILTER_PARAMS *db_filter)
{
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;

    MAG_DECLARE_FN();

    Convert_Util_Prop_To_Ma_Db_Prop(property->property_id, &db_filter->property);

    switch(db_filter->property)
    {
        case MA_DB_PROPERTY_OBJ_ID:                          /*@id*/
        case MA_DB_PROPERTY_PARENT_ID:                       /*@parentId*/
        case MA_DB_PROPERTY_TITLE:                           /* dc:title */
        case MA_DB_PROPERTY_CLASS:                           /* upnp:class */
        case MA_DB_PROPERTY_DESCRIPTION:                     /* dc:description */
        case MA_DB_PROPERTY_LONG_DESCRIPTION:                /* upnp:longDescription */
        case MA_DB_PROPERTY_RES:                             /* res */
        case MA_DB_PROPERTY_UPNP_GENRE:                      /* upnp:genre */
        case MA_DB_PROPERTY_PUBLISHER:                       /* dc:publisher */
        case MA_DB_PROPERTY_LANGUAGE:                        /* dc:language */
        case MA_DB_PROPERTY_RELATION:                        /* dc:relation */
        case MA_DB_PROPERTY_RIGHTS:                          /* upnp:rights */
        case MA_DB_PROPERTY_PRODUCER:                        /* upnp:producer */
        case MA_DB_PROPERTY_ACTOR:                           /* upnp:actor */
        case MA_DB_PROPERTY_RES_PROTOCOL_INFO:               /* res@protocolInfo */
        case MA_DB_PROPERTY_RATING:                          /* upnp:rating */
        case MA_DB_PROPERTY_ALBUM_ART_URI:
        case MA_DB_PROPERTY_FRIENDLY_NAME:
        case MA_DB_PROPERTY_EVENT_REF:
        case MA_DB_PROPERTY_OBJ_UDN:
        {
            db_filter->request_value.string.string_type = property->property_value.string.string_type;
            if (MAG_STRING_TYPE_SYSTEM_STRING == property->property_value.string.string_type)
            {
                db_filter->request_value.string.string_data.system_string =
                        property->property_value.string.string_data.system_string;
            }
            else
            {
                db_filter->request_value.string.string_data.plain_string.string_len =
                        property->property_value.string.string_data.plain_string.string_len;
                db_filter->request_value.string.string_data.plain_string.pString =
                        property->property_value.string.string_data.plain_string.pString;
            }
        }
        break;

        case MA_DB_PROPERTY_RES_DURATION:                    /*res@duration*/
        case MA_DB_PROPERTY_RES_BITRATE:                     /*res@bitrate*/
        case MA_DB_PROPERTY_OBJECT_TYPE:                     /* MA_DB_OBJECT_TYPE */
        case MA_DB_PROPERTY_CHILD_COUNT:                     /* @childcount */
        case MA_DB_PROPERTY_RECORD_STATUS:
        case MA_DB_PROPERTY_CONTENT_STATUS:
        case MA_DB_PROPERTY_BOOKING_TYPE:
        case MA_DB_PROPERTY_BASE_TYPE:
        case MA_DB_PROPERTY_SERIES_ID:
        case MA_DB_PROPERTY_BOOKING_SOURCE:
        {
            db_filter->request_value.ulong_value = property->property_value.ulong_value;
        }
        break;

        case MA_DB_PROPERTY_VIEWED_FLAG:
        {
            db_filter->request_value.bool_value = property->property_value.bool_value;
        }
        break;

        default:
            MAG_LOG_WARN(("DB property[%d] not mapped", db_filter->property));
            break;
    }
    return status;
}

static MAG_BOOL IsStringProperty(DATA_PROPERTY_ID prop_id)
{
    MA_DB_PROPERTY_ID ma_db_prop_id = MA_DB_PROPERTY_UNDEF;

    Convert_Util_Prop_To_Ma_Db_Prop(prop_id, &ma_db_prop_id);
    return Ma_Db_IsStringProperty(ma_db_prop_id);
}

MAG_STATUS CopyPropertyInfo(MAG_PROPERTY_INFO    *property_dest,
                            MAG_PROPERTY_INFO    *property_src,
                            MAG_ULONG            num_of_property)
{
    MAG_STATUS status = MAG_STATUS_OK;
    MAG_STRING_DATA *string_dest = NULL;
    MAG_STRING_DATA *string_src = NULL;
    MAG_UBYTE property_index;

    MAG_DECLARE_FN();
    
    for (property_index = 0; property_index < num_of_property; property_index ++)
    {
        property_dest[property_index].property_id = property_src[property_index].property_id;
        if (MAG_TRUE == IsStringProperty(property_src[property_index].property_id))
        {
            string_dest = &property_dest[property_index].property_value.string;
            string_src = &property_src[property_index].property_value.string;
            if (MAG_STRING_TYPE_PLAIN_STRING == string_src->string_type)
            {
                string_dest->string_type = string_src->string_type;
                string_dest->string_data.plain_string.string_len = 
                    string_src->string_data.plain_string.string_len;
                string_dest->string_data.plain_string.pString = 
                    AggregatorMgrAllocMemory(
                        string_src->string_data.plain_string.string_len + 1);
                if (NULL == string_dest->string_data.plain_string.pString)
                {
                    MAG_LOG_ERROR(("CopyPropertyInfo: failed to allocate memory[%d]",
                        string_src->string_data.plain_string.string_len + 1));

                    status = MAG_STATUS_ERR;
                    break;
                }
                memcpy(string_dest->string_data.plain_string.pString,
                    string_src->string_data.plain_string.pString,
                    string_dest->string_data.plain_string.string_len);
                string_dest->string_data.plain_string.pString[
                    string_dest->string_data.plain_string.string_len] = '\0';
            }
            else if (MAG_STRING_TYPE_SYSTEM_STRING == string_src->string_type)
            {
                MAG_LOG_ERROR(("CopyPropertyInfo: type[%d] not supported",
                    string_src->string_type));

                /* Not supported */
                status = MAG_STATUS_ERR;
                break;
            }
            else
            {
                MAG_LOG_ERROR(("CopyPropertyInfo: type[%d] unknown",
                    string_src->string_type));

                status = MAG_STATUS_ERR;
                break;
            }
        }
        else
        {
            property_dest[property_index] = property_src[property_index];
        }
    }
    return status;
}

void FreePropertyInfo(MAG_PROPERTY_INFO  *property,
                      MAG_ULONG          num_of_property)
{
    MAG_UBYTE property_index;
    MAG_STRING_DATA *string;

    for (property_index = 0; property_index < num_of_property; property_index ++)
    {
        if (IsStringProperty(property[property_index].property_id))
        {
            string = &property[property_index].property_value.string;
            if ((MAG_STRING_TYPE_PLAIN_STRING == string->string_type) &&
                (NULL != string->string_data.plain_string.pString))
            {
                AggregatorMgrFreeMemory(string->string_data.plain_string.pString);
                string->string_data.plain_string.pString = NULL;
            }
        }
    }
}

void PostAggregateItemCb(MAG_AGGREGATE_STATUS aggregate_status)
{
    MAG_AGGREGATE_INFO *aggregate_info = NULL;

    MAG_DECLARE_FN();

    aggregate_info = GetAggregateCacheInfo();
    if (NULL != aggregate_info->aggregation_complete_cb)
    {
        MAG_LOG_INFO(("Calling aggregation completed cb with status %d",
                aggregate_status));
        aggregate_info->aggregation_complete_cb(aggregate_info, aggregate_status);
    }
    FreeAggregateCacheInfo();
    return;
}

void FreeAggregateCacheInfo(void)
{
    if (NULL != f_aggregate_info.property)
    {
        FreePropertyInfo(f_aggregate_info.property,
                        f_aggregate_info.num_of_property);
                        
        AggregatorMgrFreeMemory(f_aggregate_info.property);
        f_aggregate_info.property = NULL;
    }
}

MAG_AGGREGATE_INFO *GetAggregateCacheInfo(void)
{
    return &f_aggregate_info;
}

MAG_STATUS CacheAggregateInfo(MAG_AGGREGATE_INFO *aggregate_info)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;

    /* Free the existing cache */
    FreeAggregateCacheInfo();

    f_aggregate_info = *aggregate_info;

    /* Allocate and copy the property info */
    f_aggregate_info.property = (MAG_PROPERTY_INFO *)
            AggregatorMgrAllocMemory(f_aggregate_info.num_of_property *
                sizeof(MAG_PROPERTY_INFO));
    if (NULL != f_aggregate_info.property)
    {
        memset(f_aggregate_info.property,
               0x00,
               f_aggregate_info.num_of_property * sizeof(MAG_PROPERTY_INFO));

        ret_status = CopyPropertyInfo(f_aggregate_info.property,
                        aggregate_info->property,
                        f_aggregate_info.num_of_property);
        if (MAG_STATUS_OK != ret_status)
        {
            FreeAggregateCacheInfo();
        }
    }
    else
    {
        ret_status = MAG_STATUS_ERR;
    }
    return ret_status;
}

static void DeleteCompleteCb(MA_DB_DELETE_INFO *delete_info,
                      MA_DB_STATUS      status)
{
    MAG_AGGREGATE_STATUS populate_status = MAG_AGGREGATE_STATUS_UNDEF;

    populate_status = (MA_DB_STATUS_OK == status) ? MAG_AGGREGATE_STATUS_SUCCESS :
            MAG_AGGREGATE_STATUS_FAILED;

    MAG_LOG_INFO(("Posting Aggregation completed callback: [%d] for deletion", populate_status));

    PostAggregateItemCb(populate_status);

    return;
}

static void GetDeviceUDNFromPropertyList(MAG_PROPERTY_INFO  *property,
                                        MAG_ULONG           num_of_property,
                                        MAG_UBYTE           **device_udn)
{
    MAG_UBYTE   property_index;

    for (property_index = 0;
         property_index < num_of_property;
         property_index ++)
    {
        if (DATA_UTIL_PROPERTY_UDN == property[property_index].property_id)
        {
            if (MAG_STRING_TYPE_PLAIN_STRING ==
                    property[property_index].property_value.string.string_type)
            {
                *device_udn = (MAG_UBYTE *)property[property_index].property_value.string.string_data.plain_string.pString;
            }
            break;
        }
    }
}

