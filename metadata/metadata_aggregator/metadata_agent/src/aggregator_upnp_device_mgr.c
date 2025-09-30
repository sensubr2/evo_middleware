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

#include "systemalarm.h"
#include "ucos.h"
#include "aggregator_device_mgr.h"
#include "aggregator_upnp_device_browselist.h"
#include "aggregator_upnp_device_mgr.h"
#include "aggregator_memory_helper.h"
#include "aggregator_upnp_browsesession_helper.h"
#include "aggregator_upnp_searchsession_helper.h"
#include "aggregator_util.h"
#include "aggregator_debug.h"
#include "aggregator_pbag_helper.h"
#include "magif.h"
#include "aggregator_device_cache.h"
#include "ma_db_api.h"
#include "ma_db_write_api.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

typedef struct
{
    UPNP_DEVICE_TYPE device_type;
    MAG_UBYTE *root_cont_id;
}UPNP_DEV_ROOT_CONT_MAP;

static NAV_OPERATION_HANDLE f_agg_upnp_discovery_handle = 0;

MAG_STATUS initBrowseListwithRootContainer(UPNP_DEVICE_BROWSE_ENTITY* item_to_initialize,
                                           UPNP_DEVICE *newly_added_device);
MAG_STATUS CreateAndInitDeviceBrowseList(UPNP_DEVICE *device, MAG_AGGREGATE_INFO *aggregate_info);
void HandleDeviceList(uint32_t event, void *payload);
MAG_STATUS HandleEvRetreiveList(void);
void HandleEvNewDeviceAdded(NAV_ULONG device_number);
void HandleEvDeviceRemoved(NAV_ULONG device_number);

NAV_API_STATUS DeviceDiscoveryStatusCB(NAV_OPERATION_HANDLE  discovery_session_handle,
                             NAV_ULONG device_number,
                             NAV_DEVICE_NOTIFY_TYPE ntfy_type,
                             NAV_API_TYPE api_type,
                             NAV_USHORT upnp_error_code);

void HandleDeviceAdded(uint32_t event, void *payload);
void HandleDeviceRemoved(uint32_t event, void *payload);

UPNP_DEVICE_BROWSE_ENTITY *retreiveBrowsableItemInFront(UPNP_DEVICE *device);
MAG_STATUS PerformBrowse(UPNP_DEVICE_BROWSE_ENTITY *browse_item);
MAG_INT32 upnpDeviceCompareByUDN(const void *data, const void *key);
MAG_INT32 upnpDeviceCompareById(const void *data, const void *key);
MAG_STATUS GetdeviceTypeFromManufacturer(MAG_UBYTE *manufacturer_name,
                                         UPNP_DEVICE_TYPE* device_type);
MAG_BOOL IsDeviceAlreadyInQueue(MAG_ULONG device_id);

static void MAG_AlarmCallback(
                SYSTEMALARM_ALARM_HANDLE    handle,
                uint32_t                    user_data_handle);
static void RemoveInvalidEntriesFromDB(UPNP_DEVICE_BROWSE_ENTITY *item_browsed);


MAG_STATUS upnpStartAggregation(struct aggr_mgr_device *device)
{
    MAG_STATUS ret_status;

    ret_status = CheckAndProcessNextBrowse(device);

    return ret_status;
}

MAG_STATUS upnpFreeDeviceData(void *device_data)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    UPNP_DEVICE *upnp_device = (UPNP_DEVICE *)device_data;

    if(upnp_device)
    {
        ret_status = DestroyBrowseList(upnp_device->browse_list);
        AggregatorMgrFreeMemory(upnp_device);
    }

    return ret_status;
}

void InitDeviceCallbacks(AGGR_DEV_MGR_DEVICE *device)
{
    device->methods.start_aggregate = upnpStartAggregation;
    device->methods.free_device_data = upnpFreeDeviceData;
}

MAG_STATUS GetdeviceTypeFromManufacturer(MAG_UBYTE *manufacturer_name,
                                         UPNP_DEVICE_TYPE* device_type)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;

    if(strcasecmp((const char *)manufacturer_name,
                  (const char *)AGRR_UPNP_NDS_DEV_MANUFACTURER_NAME) == 0)
    {
        *device_type = UPNP_DEVICE_TYPE_NDS_STB;
    }
    else
    {
        *device_type = UPNP_DEVICE_TYPE_OTHER;
    }

    return ret_status;
}

NAV_API_STATUS  DummySessionPropertyCB(NAV_SESSION_TYPE session_type,
                                       NAV_OPERATION_HANDLE  session_handle,
                                       NAV_SESSION_PROPERTY *properties,
                                       NAV_USHORT num_properties_requested)
{
    return NAV_STATUS_OK;
}

MAG_STATUS FormAndSendSessionPropertyQuery(MAG_UPNP_VAL_TYPE result_type,
                                           NAV_SESSION_TYPE session_type,
                                           NAV_SESSION_PROPERTY_TYPE session_prop_type,
                                           void*    query_result,
                                           uint32_t query_result_len)
{
    MAG_STATUS    ret_status = MAG_STATUS_ERR;
    NAV_SESSION_PROPERTY  session_properties;
    NAV_API_STATUS        nav_status = NAV_STATUS_NOT_OK;

    MAG_DECLARE_FN();
    MAG_LOG_PARAMS(("result_type = %lu session_type = %lu session_prop_type = %lu query_result = %p query_result_len = %lu",
                     result_type, session_type, session_prop_type, query_result, query_result_len));

    memset(&session_properties, 0 ,sizeof(session_properties));

    session_properties.type = session_prop_type;

    if(result_type == AGGR_MGR_VAL_AGGR)
    {
        session_properties.data.aggr_data.data         =   query_result;
        session_properties.data.aggr_data.data_len     =   query_result_len;
    }

    if(session_type == NAV_SESSION_TYPE_DISCOVERY_SESSION)
    {
        /* get device information for discovery handle */
        nav_status = NAVIGATOR_API_GetSessionProperties(
                                                    (NAV_SESSION_TYPE)session_type,
                                                    f_agg_upnp_discovery_handle,
                                                    &session_properties,
                                                    1,
                                                    DummySessionPropertyCB);

         if(((nav_status == NAV_STATUS_OK) || (nav_status == NAV_STATUS_ASYNC)) &&
            (session_properties.status == NAV_QUERY_STATUS_OK))
         {
            if(result_type == AGGR_MGR_VAL_INT)
            {
                (*(NAV_ULONG*)query_result)  = session_properties.data.int_value;
            }

            ret_status = MAG_STATUS_OK;
         }
         else
         {
             MAG_LOG_ERROR(("NAVIGATOR_API_GetSessionProperties failed status= %lu", nav_status));
         }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_STATUS GetPartialDeviceInfo(NAV_DEVICE_INFO_REQUEST* pDevice_Info_Request,
                                NAV_ULONG device_id)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    NAV_APPLICATION_ALLOCATED_MEMORY*   application_mem = NULL;

    MAG_DECLARE_FN();

    application_mem = &pDevice_Info_Request->application_mem;
    pDevice_Info_Request->device_number      = (NAV_USHORT)device_id;
            pDevice_Info_Request->type_of_request    = NAV_DEVICE_INFO_PARTIAL;

    application_mem->allocated_memory =
        (NAV_PARTIAL_DEVICE_INFO*) AggregatorMgrAllocMemory(sizeof(NAV_PARTIAL_DEVICE_INFO));

    if(application_mem->allocated_memory != NULL)
    {
        application_mem->allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);
        memset(application_mem->allocated_memory, 0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));

        ret_status = FormAndSendSessionPropertyQuery(
                                        AGGR_MGR_VAL_AGGR,
                                        NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                        NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST,
                                        pDevice_Info_Request,
                                        sizeof(NAV_DEVICE_INFO_REQUEST));

        if(ret_status != MAG_STATUS_OK)
        {
            AggregatorMgrFreeMemory(application_mem->allocated_memory);
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_STATUS GetDeviceInfoForDeviceId(UPNP_DEVICE *upnp_device,
                                    NAV_ULONG device_id)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    NAV_DEVICE_INFO_REQUEST device_info_req = {0};
    NAV_PARTIAL_DEVICE_INFO* pPartial_dev_info = NULL;

    MAG_DECLARE_FN();

    ret_status = GetPartialDeviceInfo(&device_info_req,
                                      device_id);

    if(ret_status == MAG_STATUS_OK)
    {
        pPartial_dev_info = (NAV_PARTIAL_DEVICE_INFO *)device_info_req.application_mem.allocated_memory;
        strncpy((char *)upnp_device->udn_string, (char *)pPartial_dev_info->udn,
               sizeof(upnp_device->udn_string)-1);
        upnp_device->udn_string[NAV_MAX_UDN_LEN-1] = '\0';

        strncpy((char *)upnp_device->friendly_name, (char *)pPartial_dev_info->friendly_name,
                sizeof(upnp_device->friendly_name)-1);
        upnp_device->friendly_name[NAV_MAX_STR_LEN-1] = '\0';

        ret_status = GetdeviceTypeFromManufacturer(pPartial_dev_info->manufacturer_name,
                                                   &upnp_device->device_type);

        MAG_LOG_INFO(("UDN of the device = %s Friendly Name of the device = %s manufacturer_name = %s upnp_device->device_type =%lu",
                      upnp_device->udn_string, upnp_device->friendly_name, pPartial_dev_info->manufacturer_name, upnp_device->device_type));


        AggregatorMgrFreeMemory((void *)pPartial_dev_info);
    }

    return ret_status;
}

MAG_STATUS initBrowseListwithRootContainer(UPNP_DEVICE_BROWSE_ENTITY* item_to_initialize,
                                           UPNP_DEVICE *newly_added_device)
{
    MAG_STATUS ret_status;
    MAG_UBYTE *root_cont_id = NULL;
    const UPNP_DEV_ROOT_CONT_MAP root_cont_id_map[] =
    {
        {UPNP_DEVICE_TYPE_UNDEF, NULL},
        {UPNP_DEVICE_TYPE_NDS_STB, (MAG_UBYTE *)"1"},
        {UPNP_DEVICE_TYPE_NDS_SPECIFIC, (MAG_UBYTE *)"0"},
        {UPNP_DEVICE_TYPE_OTHER, (MAG_UBYTE *)"0"},
    };

    initBrowseItem(item_to_initialize);

    item_to_initialize->start_index = 0;
    item_to_initialize->device_id = newly_added_device->device_id;
    /* Just store the pointer to the UDN and friendly name in the browse item */
    item_to_initialize->device_udn = newly_added_device->udn_string;
    item_to_initialize->friendly_name = newly_added_device->friendly_name;
    item_to_initialize->browse_list = newly_added_device->browse_list;
    item_to_initialize->requested_count = MAX_NUM_OF_ITEMS_REQUESTED_AT_ONCE;
    item_to_initialize->aggregate_info = NULL;

    root_cont_id = root_cont_id_map[newly_added_device->device_type].root_cont_id;

    ret_status = Util_CreateDefaultSystemString((uint8_t *)root_cont_id,
                                                strlen((const char*)root_cont_id),
                                                &(item_to_initialize->object_id));

    return ret_status;
}

MAG_BOOL IsDeviceAlreadyInQueue(MAG_ULONG device_id)
{
    MAG_STATUS status;
    NAV_DEVICE_INFO_REQUEST device_info_req = {0};
    NAV_PARTIAL_DEVICE_INFO* pPartial_dev_info = NULL;
    MAG_BOOL ret_val = MAG_FALSE;

    MAG_DECLARE_FN();

    status = GetPartialDeviceInfo(&device_info_req,
                                  device_id);

    if(status == MAG_STATUS_OK)
    {
        pPartial_dev_info = (NAV_PARTIAL_DEVICE_INFO *)device_info_req.application_mem.allocated_memory;

        ret_val = IsDeviceInQueue((void *)pPartial_dev_info->udn,
                                     upnpDeviceCompareByUDN);

        AggregatorMgrFreeMemory((void *)pPartial_dev_info);
    }
    else
    {
        MAG_LOG_ERROR(("Failed to Get Partial Device Info for device id = %lu",device_id));
    }

    MAG_FN_EXIT(ret_val);
    return ret_val;
}

static void GetDeviceLocatorFromPropertyList(MAG_PROPERTY_INFO  *property,
                                             MAG_ULONG           num_of_property,
                                             MAG_STRING_DATA    *locator_event)
{
    MAG_UBYTE   property_index;

    for (property_index = 0;
         property_index < num_of_property;
         property_index ++)
    {
        if (DATA_UTIL_PROPERTY_LOCATOR_EVENT == property[property_index].property_id)
        {
            if (MAG_STRING_TYPE_PLAIN_STRING ==
                    property[property_index].property_value.string.string_type)
            {
                *locator_event = property[property_index].property_value.string;
            }
            break;
        }
    }
}


MAG_STATUS CreateAndInitDeviceBrowseList(UPNP_DEVICE *device, MAG_AGGREGATE_INFO *aggregate_info)
{
    UPNP_DEVICE_BROWSE_ENTITY browsable_item = {{{0}}};
    MAG_STRING_DATA locator_event = {0};
    MAG_STATUS ret_val;

    MAG_FN_ENTRY();

    ret_val = CreateBrowseList(&(device->browse_list));

    if(ret_val == MAG_STATUS_OK)
    {
        ret_val = initBrowseListwithRootContainer(&browsable_item, device);
        if (NULL != aggregate_info)
        {
            browsable_item.requested_count = 1;
            browsable_item.aggregate_info = aggregate_info;

            GetDeviceLocatorFromPropertyList(aggregate_info->property,
                                    aggregate_info->num_of_property,
                                    &locator_event);

            MAG_LOG_INFO(("locator[%s]", locator_event.string_data.plain_string.pString));
            ApplySearchCriteriaForLocatorEvent(&browsable_item, locator_event);
        }
    }

    if(ret_val == MAG_STATUS_OK)
    {
        ret_val = AddFrontUpnpBrowsableItemToDlist(&(device->browse_list),
                                                   &browsable_item);
    }

    MAG_FN_EXIT(ret_val);
    return ret_val;
}

MAG_STATUS HandleNewDevice(MAG_ULONG device_id, MAG_AGGREGATE_INFO *aggregate_info)
{
    MAG_STATUS                  ret_val = MAG_STATUS_ERR;
    AGGR_DEV_MGR_DEVICE *       new_device = NULL;
    UPNP_DEVICE *               upnp_device = NULL;
    SYSTEMALARM_ALARM_INFO      info = {{{0}}};
    SYSTEM_STATUS               system_status;
    SYSTEMALARM_ALARM_HANDLE    alarm_handle = SYSTEMALARM_INVALID_HANDLE;

    MAG_FN_ENTRY();
    MAG_LOG_PARAMS(("device_id = %lu",device_id));

    new_device = (AGGR_DEV_MGR_DEVICE*)AggregatorMgrAllocMemory(sizeof(AGGR_DEV_MGR_DEVICE));

    if(new_device)
    {
        memset(new_device,0,sizeof(AGGR_DEV_MGR_DEVICE));

        upnp_device = (UPNP_DEVICE*)AggregatorMgrAllocMemory(sizeof(*upnp_device));

        if(upnp_device)
        {
            memset(upnp_device, 0 , sizeof(*upnp_device));
            upnp_device->device_id = device_id;

            InitDeviceCallbacks(new_device);
            new_device->device_data = (void *)upnp_device;
            new_device->device_type = AGGR_DEV_TYPE_UPNP_MEDIA_SERVER;

            ret_val = GetDeviceInfoForDeviceId(upnp_device,
                                               device_id);
            if(ret_val == MAG_STATUS_OK)
            {
                if(MAG_TRUE == IsDeviceAlreadyInCacheList((void *)upnp_device->udn_string, CompareDeviceByUDN))
                {
                    /* update device id and state */
                    UpdateDeviceIDForDevice((void *)upnp_device->udn_string, upnp_device->device_id, CompareDeviceByUDN);
                    UpdateDeviceStateForDevice((void *)upnp_device->udn_string, DEVICE_ACTIVE, CompareDeviceByUDN);
                    ret_val = MAG_STATUS_OK;
                }
                else
                {
                    MAG_LOG_ERROR(("device_id[%d] not in cache list", device_id));
                    ret_val = MAG_STATUS_ERR;
                }
            }

            if(ret_val == MAG_STATUS_OK)
                ret_val = CreateAndInitDeviceBrowseList(upnp_device, aggregate_info);
/* Removed setting of timer as it causes delay of 5 secs for caching */
#if 0 /* Temporary Fix */

            if(ret_val == MAG_STATUS_OK)
                ret_val = appendDeviceToQueue(new_device);

            if(ret_val == MAG_STATUS_OK)
            {
                ret_val = PostAggregateEvent();
            }
#else
            /* Append the device immediately incase of aggregate item usecase */
            if ((ret_val == MAG_STATUS_OK) && (NULL != aggregate_info))
            {
                ret_val = prependDeviceToQueue(new_device);
                if(ret_val == MAG_STATUS_OK)
                {
                    ret_val = PostAggregateEvent();
                }
            }
            else if (ret_val == MAG_STATUS_OK)
            {
                /* Fill Timer Parameters */
                info.is_absolute                        = false;
                info.alarm_data.rel_info.callback       = (SYSTEMALARM_Callback)MAG_AlarmCallback;
                info.alarm_data.rel_info.timeout        = MAG_FIRST_SEARCH_TIMEOUT;
                info.alarm_data.rel_info.is_repeating   = false;
                info.alarm_data.rel_info.user_data      = (int32_t)new_device;

                /* Set Timer so that Server Box should be ready for Data Sharing */
                system_status = SYSTEMALARM_Set(
                                   &info,
                                   &alarm_handle);

                MAG_LOG_INFO(("alarm_handle: 0x%X new_device: 0x%X user_data: 0x%X", alarm_handle, new_device,
                            info.alarm_data.rel_info.user_data));

                if (SYSTEMALARM_STATUS_OK != system_status)
                {
                   ret_val = MAG_STATUS_ERR;
                }
                /* Trigger the cache refresh timer if not done on boot up when no */
                /* device was added by application */
                if(MAG_FALSE == IsCacheRefreshTimerRunning())
                {
                    UpdateCacheRefreshTimerRunning(MAG_TRUE);
                    HandleCacheRefresh(MAG_EV_CACHE_REFRESH, NULL);
                }
             }
#endif
        }
    }

    /* Free the Allocated Memory */
    if(ret_val != MAG_STATUS_OK)
    {
        if(NULL != new_device)
        {
            AggregatorMgrFreeMemory(new_device);
            new_device = NULL;
        }
        if(NULL != upnp_device)
        {
            AggregatorMgrFreeMemory(upnp_device);
            upnp_device = NULL;
        }
    }

    MAG_FN_EXIT(ret_val);
    return ret_val;
}

MAG_STATUS RemoveUpnpDeviceFromQueue(MAG_ULONG device_id)
{
    MAG_STATUS ret_val;

    ret_val =  removeDeviceFromQueue((void *)device_id,
                                    upnpDeviceCompareById);

    return ret_val;
}

void HandleDeviceList(uint32_t event, void *payload)
{
    MAG_STATUS status = MAG_STATUS_ERR;
    MAG_ULONG device_count = 0;
    MAG_ULONG count = 0;
    NAV_DEVICE_LIST_REQUEST device_list_req = {0,};
    AGGR_DEV_MGR_DEVICE new_device;
    UPNP_DEVICE *upnp_device;
    NAV_PARTIAL_DEVICE_INFO *device_info = NULL;

    MAG_FN_ENTRY();

    status = FormAndSendSessionPropertyQuery(AGGR_MGR_VAL_INT,
                                        NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                        NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT,
                                        (void *)&device_count,
                                        sizeof(device_count));

    MAG_LOG_INFO(("Device Count = %lu ", device_count));

    /* NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT is a synchronous property. */
    if ((MAG_STATUS_OK == status) && (device_count))
    {
        device_list_req.starting_index = 0;
        device_list_req.requested_count = (NAV_USHORT)device_count;
        device_list_req.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        device_list_req.application_mem.allocated_memory =
            AggregatorMgrAllocMemory(sizeof(NAV_PARTIAL_DEVICE_INFO) * device_count);

        device_list_req.application_mem.allocate_size =
            sizeof(NAV_PARTIAL_DEVICE_INFO) * device_count;

        if (NULL != device_list_req.application_mem.allocated_memory)
        {
            status = FormAndSendSessionPropertyQuery(AGGR_MGR_VAL_AGGR,
                            NAV_SESSION_TYPE_DISCOVERY_SESSION,
                            NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC,
                            (void *)&device_list_req,
                            sizeof(NAV_DEVICE_LIST_REQUEST));

            /* NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC is a synchronous
               request and hence should return the device list synchronously. */
            if (MAG_STATUS_OK == status)
            {
                for (count = 0; ((count < device_count) && (status == MAG_STATUS_OK)
                    ); count++)
                {
                    memset(&new_device, 0 , sizeof(new_device));
                    upnp_device = (UPNP_DEVICE *)AggregatorMgrAllocMemory(sizeof(*upnp_device));

                    if(upnp_device)
                    {
                        new_device.device_data = (void *)upnp_device;
                        new_device.device_type = AGGR_DEV_TYPE_UPNP_MEDIA_SERVER;

                        InitDeviceCallbacks(&new_device);

                        device_info = (NAV_PARTIAL_DEVICE_INFO *)(device_list_req.application_mem.allocated_memory);
                        upnp_device->device_id = device_info[count].device_number;

                        status = GetdeviceTypeFromManufacturer(device_info->manufacturer_name,
                                                   &upnp_device->device_type);
                        MAG_LOG_INFO(("GetdeviceTypeFromManufacturer: status = %d manufacturer_name = %s upnp_device->device_type =%lu",
                                      status, device_info->manufacturer_name, upnp_device->device_type));

                        strncpy((char *)upnp_device->udn_string,
                                (char *)device_info[count].udn,
                                 sizeof(upnp_device->udn_string)-1);
                        upnp_device->udn_string[NAV_MAX_UDN_LEN-1] = '\0';

                        strncpy((char *)upnp_device->friendly_name,
                                (char *)device_info[count].friendly_name,
                                 sizeof(upnp_device->friendly_name)-1);
                        upnp_device->friendly_name[NAV_MAX_STR_LEN-1] = '\0';

                        status = CreateAndInitDeviceBrowseList(upnp_device, NULL);

                        if(status == MAG_STATUS_OK)
                            status = appendDeviceToQueue(&new_device);

                        if(status == MAG_STATUS_OK)
                        {
                            PostAggregateEvent();
                        }

                        if(status != MAG_STATUS_OK)
                        {
                            AggregatorMgrFreeMemory(upnp_device);
                            upnp_device = NULL;
                        }
                    }
                    else
                    {
                        MAG_LOG_ERROR(("\n Memory allocation failed !!\n"));
                        status = MAG_STATUS_ERR;
                    }
                }
            }
            else
            {
                MAG_LOG_ERROR(("NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC property.failed"));
            }

            /* Free the memory allocated for the partial device info list. */
            AggregatorMgrFreeMemory(device_list_req.application_mem.allocated_memory);
            device_list_req.application_mem.allocated_memory = NULL;
        }
        else
        {
            MAG_LOG_ERROR(("ProcessDeviceRetrieveList: APIMalloc() Failed."));
            status = MAG_STATUS_ERR;
        }
    }
    else if ((MAG_STATUS_OK == status) && (0 == device_count))
    {
        /* Ignore this notification */
    }
    else
    {
        MAG_LOG_ERROR(("FAILED to get property NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT"));
    }
    return;
}


void HandleDeviceAdded(uint32_t event, void *payload)
{
    MAG_PAYLOAD_DEV_ADDED *req_payload = (MAG_PAYLOAD_DEV_ADDED *)payload;

    if(MAG_FALSE == IsDeviceAlreadyInQueue(req_payload->device_id))
    {
        HandleNewDevice(req_payload->device_id, NULL);
    }

    AggregatorMgrFreeMemory(payload);
}


void HandleDeviceRemoved(uint32_t event, void *payload)
{
    AGGR_DEV_MGR_DEVICE *device = NULL;
    UPNP_DEVICE *upnp_device = NULL;
    MAG_PAYLOAD_DEV_REMOVED *req_payload = (MAG_PAYLOAD_DEV_REMOVED *)payload;

    device = (AGGR_DEV_MGR_DEVICE *)retreiveDeviceInFront();
    if(device != NULL)
    {
        upnp_device = (UPNP_DEVICE *)device->device_data;
        if ((upnp_device->device_id) == (req_payload->device_id))
        {
            /* Reset the aggregation flag */
            SetAggregationStatus(MAG_FALSE);
            (void)PostAggregateEvent();
        }
    }
    /* If we get a device removed notification remove device from queue */
    (void)RemoveUpnpDeviceFromQueue(req_payload->device_id);
     /* Update the device state in the cache device list */
    UpdateDeviceStateForDevice((void *)req_payload->device_id, DEVICE_INACTIVE, CompareDeviceByDeviceID);

    AggregatorMgrFreeMemory(payload);
}


MAG_STATUS HandleEvRetreiveList(void)
{
    MAG_MESSAGE msg;
    MAG_STATUS status;

    MAG_DECLARE_FN();

    memset(&msg, 0, sizeof(msg));

    msg.event = MAG_EV_DEVICE_LIST_RETREIVE;
    msg.handler = HandleDeviceList;
    msg.msg_size = sizeof(msg);
    msg.payload = NULL;

    status = Mag_Execute_Async(&msg);
    if(status != MAG_STATUS_OK)
    {
        MAG_LOG_ERROR(("Mag_Execute_Async failed to post  MAG_EV_DEVICE_LIST_RETREIVE "));
    }

    return status;
}

void HandleEvNewDeviceAdded(NAV_ULONG device_number)
{
    MAG_MESSAGE msg;
    MAG_PAYLOAD_DEV_ADDED *payload;
    MAG_STATUS status;

    MAG_DECLARE_FN();

    memset(&msg, 0, sizeof(msg));

    payload  = (MAG_PAYLOAD_DEV_ADDED*)AggregatorMgrAllocMemory(sizeof(MAG_PAYLOAD_DEV_ADDED));
    if(payload)
    {
        payload->device_id = device_number;

        msg.event = MAG_EV_DEVICE_ADDED;
        msg.handler = HandleDeviceAdded;
        msg.msg_size = sizeof(msg);
        msg.payload = payload;

        status = Mag_Execute_Async(&msg);
        if(status != MAG_STATUS_OK)
        {
            MAG_LOG_ERROR(("Mag_Execute_Async failed to post  MAG_EV_DEVICE_ADDED "));
            AggregatorMgrFreeMemory(payload);
        }
    }
}


void HandleEvDeviceRemoved(NAV_ULONG device_number)
{
    MAG_MESSAGE msg;
    MAG_PAYLOAD_DEV_REMOVED *payload;
    MAG_STATUS status;

    MAG_DECLARE_FN();

    memset(&msg, 0, sizeof(msg));

    payload  = (MAG_PAYLOAD_DEV_REMOVED*)AggregatorMgrAllocMemory(sizeof(MAG_PAYLOAD_DEV_REMOVED));
    if(payload)
    {
        payload->device_id = device_number;

        msg.event = MAG_EV_DEVICE_REMOVED;
        msg.handler = HandleDeviceRemoved;
        msg.msg_size = sizeof(msg);
        msg.payload = payload;

        status = Mag_Execute_Async(&msg);
        if(status != MAG_STATUS_OK)
        {
            MAG_LOG_ERROR(("Mag_Execute_Async failed to post  MAG_EV_DEV_REMOVED "));
            AggregatorMgrFreeMemory(payload);
        }
    }
}


NAV_API_STATUS DeviceDiscoveryStatusCB(NAV_OPERATION_HANDLE  discovery_session_handle,
                             NAV_ULONG device_number,
                             NAV_DEVICE_NOTIFY_TYPE ntfy_type,
                             NAV_API_TYPE api_type,
                             NAV_USHORT upnp_error_code)
{
    MAG_DECLARE_FN();
    MAG_LOG_INFO(("discovery_session_handle = %lu, device_number = %lu, ntfy_type = %lu , api_type = %lu ,upnp_error_code = %d",
                     discovery_session_handle, device_number, ntfy_type, api_type, upnp_error_code));

    switch(ntfy_type)
    {
        case NAV_DEV_RETRIEVE_LIST:
        {
            HandleEvRetreiveList();
        }
        break;
        case NAV_DEV_ADDED_COMPATIBLE:
        {
            MAG_LOG_INFO(("NAV_DEV_ADDED_COMPATIBLE: dev no %x \n", device_number));
            HandleEvNewDeviceAdded(device_number);

        }
        break;
        case NAV_DEV_REMOVED:
        {
            MAG_LOG_INFO(("NAV_DEV_REMOVED: dev no %x \n", device_number));
            HandleEvDeviceRemoved(device_number);
        }
        break;
        case NAV_DEV_UPDATE:
        case NAV_DEV_DISCOVERY_TIMEOUT:
        case NAV_DEV_DISCOVERY_FAILED:
        case NAV_DEV_DISCOVERY_STOPPED:
        default:
            break;
    }

    MAG_FN_EXIT(NAV_STATUS_OK);
    return NAV_STATUS_OK;
}


NAV_API_STATUS NAV_agg_mgr_Observer_CB(NAV_OPERATION_HANDLE discovery_session_handle,
                                       NAV_DEVICE_MONITORED device_type_monitored,
                                       NAV_DISC_SESSION_STATUS disc_session_status)
{
    NAV_API_STATUS status;

    MAG_FN_ENTRY();
    MAG_LOG_PARAMS(("discovery_session_handle = %lu device_type_monitored = %lu disc_session_status = %lu",
                    discovery_session_handle,device_type_monitored,disc_session_status));

    if(disc_session_status == NAV_DISC_SESSION_ADDED)
    {
        status = NAVIGATOR_API_DeviceDiscoveryGetCloneHandle(discovery_session_handle,
                                                             &f_agg_upnp_discovery_handle,
                                                             DeviceDiscoveryStatusCB);
        MAG_LOG_INFO(("NAVIGATOR_API_DeviceDiscoveryGetCloneHandle status = %lu, clone_handle = %lu",status,f_agg_upnp_discovery_handle));
    }
    else if(disc_session_status == NAV_DISC_SESSION_REMOVED)
    {
        status = NAVIGATOR_API_DeviceDiscoveryDestroyCloneHandle(f_agg_upnp_discovery_handle);
        f_agg_upnp_discovery_handle = 0;
    }

    return NAV_STATUS_OK;
}

MAG_STATUS Mag_InitUpnpDeviceMgr(void)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    NAV_API_STATUS navigator_ret_status = NAV_STATUS_NOT_OK;

    MAG_DECLARE_FN();

    navigator_ret_status =  NAVIGATOR_API_DeviceDiscoverySetObserver(NAV_agg_mgr_Observer_CB,
                                                                     PARAMBAG_INVALID_HANDLE);

    if((navigator_ret_status == NAV_STATUS_ASYNC )|| (navigator_ret_status == NAV_STATUS_OK ))
        ret_status = MAG_STATUS_OK;


    MAG_FN_EXIT(ret_status);
    return ret_status;
}


MAG_INT32 upnpDeviceCompareById(const void *data, const void *key)
{
    AGGR_DEV_MGR_DEVICE *current_device = (AGGR_DEV_MGR_DEVICE *)data;
    UPNP_DEVICE *upnp_device = NULL;
    MAG_INT32 ret = -1;

    if(current_device->device_type == AGGR_DEV_TYPE_UPNP_MEDIA_SERVER)
    {
        upnp_device = (UPNP_DEVICE *)current_device->device_data;
        if(upnp_device->device_id == (MAG_ULONG)key)
        {
            ret = 0;
        }
    }

    return ret;
}

MAG_INT32 upnpDeviceCompareByUDN(const void *data, const void *key)
{
    AGGR_DEV_MGR_DEVICE *current_device = (AGGR_DEV_MGR_DEVICE *)data;
    UPNP_DEVICE *upnp_device = NULL;
    MAG_INT32 ret = -1;

    if(current_device->device_type == AGGR_DEV_TYPE_UPNP_MEDIA_SERVER)
    {
        upnp_device = (UPNP_DEVICE *)current_device->device_data;
        if(strcmp((char *)upnp_device->udn_string, (char *)key) == 0)
        {
            ret = 0;
        }
    }

    return ret;
}

UPNP_DEVICE_BROWSE_ENTITY *retreiveBrowsableItemInFront(UPNP_DEVICE *device)
{
    UPNP_DEVICE_BROWSE_ENTITY *browsable_item = NULL;

    browsable_item = (UPNP_DEVICE_BROWSE_ENTITY *)RetreiveFirstBrowsableItem(device->browse_list);

    return browsable_item;
}

MAG_STATUS PerformBrowse(UPNP_DEVICE_BROWSE_ENTITY *browse_item)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    MAG_STRING_DATA locator_event = {0};

    MAG_FN_ENTRY();

    if(PARAMBAG_INVALID_HANDLE == browse_item->browse_pbag)
    {
#ifdef MAG_BROWSE
        browse_item->browse_pbag = createPbagForBrowse(browse_item->device_udn);
#else
        if (NULL != browse_item->aggregate_info)
        {
            GetDeviceLocatorFromPropertyList(browse_item->aggregate_info->property,
                    browse_item->aggregate_info->num_of_property,
                    &locator_event);

            ApplySearchCriteriaForLocatorEvent(browse_item, locator_event);
        }
        else
        {
            ApplyDefaultSearchCriteria(browse_item);
        }
        browse_item->browse_pbag = createPbagForSearch(browse_item);
#endif
    }

    if(PARAMBAG_INVALID_HANDLE != browse_item->browse_pbag)
    {
#ifdef MAG_BROWSE
        ret_status = Mag_BrowseUPNPDevice(browse_item, (MAG_COOKIE)browse_item);
#else
        ret_status = Mag_SearchUPNPDevice(browse_item, (MAG_COOKIE)browse_item);
#endif
        if(ret_status != MAG_STATUS_OK)
        {
            (void)PARAMBAG_API_ParameterBagDestroy(browse_item->browse_pbag);
            browse_item->browse_pbag = PARAMBAG_INVALID_HANDLE;
        }
    }
    else
    {
        MAG_LOG_ERROR(( " Failed to create search param bag  "));
    }

    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS CheckAndProcessNextBrowse(AGGR_DEV_MGR_DEVICE *device)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    UPNP_DEVICE_BROWSE_ENTITY *item_browsed = NULL;
    UPNP_DEVICE *upnp_device = (UPNP_DEVICE *)device->device_data;
    MAG_BOOL post_aggr_event = MAG_FALSE;

    MAG_DECLARE_FN();

    item_browsed = retreiveBrowsableItemInFront(upnp_device);

    if(item_browsed)
    {
        MAG_LOG_INFO(("item_browsed->total_count = %lu item_browsed->start_index = %lu ",
                      item_browsed->total_count,item_browsed->start_index));

        /* If its a fresh browse for the browsable item or If there are more items to be browsed for the current browsable item */
        if((item_browsed->total_count == 0) ||
            (item_browsed->start_index < item_browsed->total_count))
        {
            ret_status = PerformBrowse(item_browsed);

            if(ret_status != MAG_STATUS_OK)
            {
                (void)RemoveUpnpDeviceFromQueue(upnp_device->device_id);
                post_aggr_event = MAG_TRUE;
            }
        }
        else
        {
            if(item_browsed->aggregate_info == NULL)
            {
                RemoveInvalidEntriesFromDB(item_browsed);
            }
            freeBrowseItem(item_browsed);

            /* remove the browsable item from the list */
            (void)RemoveFirstItemFromBrowseList(item_browsed->browse_list);
            item_browsed = NULL;

            post_aggr_event = MAG_TRUE;
        }
    }
    else
    {
        (void)RemoveUpnpDeviceFromQueue(upnp_device->device_id);
        post_aggr_event = MAG_TRUE;
    }

    if (post_aggr_event == MAG_TRUE)
    {
        PostAggregateEvent();
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : RemoveInvalidEntriesFromDB
 *****************************************************************************/
 /*!
 *  \brief            This function deletes the invalid entries from DB
 *                    with MA_DB_PROPERTY_VALID_ENTRY value of
 *                    MA_DB_PROPERTY_VALID_ENTRY_VALUE_INVALID
 *  \param[in]        item_browsed  - browsable item of upnp device
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
static void RemoveInvalidEntriesFromDB(UPNP_DEVICE_BROWSE_ENTITY *item_browsed)
{
    MAG_UINT32 fliter_cnt = 0;
    MA_DB_FILTER_PARAMS filter_params[2] = {0};
    MA_DB_DELETE_INFO db_delete_info = {0};

    MAG_DECLARE_FN();

    /* Delete the cache data for the first set of response */
    MAG_LOG_INFO(("REMOVING THE INVALID CACHE DATA of UDN[%s]", item_browsed->device_udn));

    filter_params[fliter_cnt].property = MA_DB_PROPERTY_OBJ_UDN;
    filter_params[fliter_cnt].request_value.string.string_type =
                                        MA_DB_STRING_TYPE_PLAIN_STRING;
    filter_params[fliter_cnt].request_value.string.string_data.plain_string.pString =
                                        (char *)item_browsed->device_udn;
    filter_params[fliter_cnt++].request_value.string.string_data.plain_string.string_len =
                                         MAG_MAX_UDN_LEN;

    filter_params[fliter_cnt].property = MA_DB_PROPERTY_VALID_ENTRY;
    filter_params[fliter_cnt].request_value.string.string_type =
                                        MA_DB_STRING_TYPE_PLAIN_STRING;
    filter_params[fliter_cnt].request_value.string.string_data.plain_string.pString =
                                        MA_DB_PROPERTY_VALID_ENTRY_VALUE_INVALID;
    filter_params[fliter_cnt++].request_value.string.string_data.plain_string.string_len =
                                        MA_DB_PROPERTY_VALID_ENTRY_MAX_LEN;

    db_delete_info.filter_params = &filter_params;
    db_delete_info.num_of_filter_params = fliter_cnt;

    /* Delete the old entries from cache */
    MA_DB_Delete(&db_delete_info);
}

/******************************************************************************
 *  Function Name : HandleTimerExpiryEvent
 *****************************************************************************/
 /*!
 *  \brief            This function handle Browse of the new device after
 *                    Timer Expiry.
 *
 *  \param[in]        event_id           - event_id
 *
 *  \param[out]       payload -          - payload related to event_id
 *
 *  \return           None.
 *
 *****************************************************************************/
void HandleTimerExpiryEvent(uint32_t event_id, void *payload)
{
    MAG_STATUS              ret_status = MAG_STATUS_ERR;
    AGGR_DEV_MGR_DEVICE *   device_list = (AGGR_DEV_MGR_DEVICE *)payload;

    MAG_DECLARE_FN();

    MAG_LOG_INFO(("payload: 0x%X device_list : 0x%X", payload, device_list));

    if(device_list)
    {
        ret_status = appendDeviceToQueue(device_list);

        if(ret_status == MAG_STATUS_OK)
        {
            ret_status = PostAggregateEvent();
        }

        AggregatorMgrFreeMemory(device_list);
        device_list = NULL;

    }
    else
    {
        MAG_LOG_ERROR(("NULL device_list"));
    }

    MAG_FN_EXIT(ret_status);
}



/******************************************************************************
 *  Function Name : MAG_AlarmCallback
 *****************************************************************************/
 /*!
 *  \brief            Callback received on alram expire
 *
 *  \param[in]        handle           - alarm handle
 *
 *  \param[out]       user_data_handle - user data
 *
 *  \return           None.
 *
 *****************************************************************************/
void MAG_AlarmCallback(
            SYSTEMALARM_ALARM_HANDLE    handle,
            uint32_t                    user_data_handle )
{
    MAG_STATUS              ret_status = MAG_STATUS_ERR;
    MAG_MESSAGE             msg;

    MAG_DECLARE_FN();

    MAG_LOG_INFO(("user_data_handle:: 0x%X handle : 0x%X", user_data_handle, handle));

    if(user_data_handle)
    {
         memset(&msg, 0 , sizeof(msg));

         msg.event = MAG_EV_TIMER_EXPIRY;
         msg.handler = HandleTimerExpiryEvent;
         msg.msg_size  = sizeof(msg);
         msg.payload = (void *)user_data_handle;

         ret_status = Mag_Execute_Async(&msg);
    }
    else
    {
        MAG_LOG_ERROR(("Invalid user_data_handle"));
    }

    MAG_FN_EXIT(ret_status);
}


/******************************************************************************
 *  Function Name : IsUpnpDiscoveryHandleValid
 *****************************************************************************/
 /*!
 *  \brief            Checks if the discovery handle is valid
 *
 *  \param[in]        None
 *
 *  \param[out]       None
 *
 *  \return           BOOLEAN: TRUE/ FALSE
 *
 *****************************************************************************/

MAG_BOOL IsUpnpDiscoveryHandleValid(void)
{
    MAG_BOOL valid = MAG_FALSE;

    if(f_agg_upnp_discovery_handle != NAV_INVALID_HANDLE)
    {
        valid = MAG_TRUE;
    }

    return valid;
}

