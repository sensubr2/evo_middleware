/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Media Aggregator
*  Task/Module Name       : Media Aggregator agent
*  File Name              : aggregator_device_cache.c
*  Author                 : Vasundhara Kamat
*  Originated             :
*  Description            : Interfaces for handling of caching of the
*                           device/server information in DB
*
******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include <string.h>

#include "systemalarm.h"
#include "magif.h"
#include "aggregator_task.h"
#include "aggregator_context_helper.h"
#include "aggregator_device_mgr.h"
#include "aggregator_memory_helper.h"
#include "aggregator_debug.h"
#include "aggregator_upnp_device_browselist.h"
#include "aggregator_upnp_device_mgr.h"
#include "ma_db_api.h"
#include "aggregator_device_cache.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

/* Static variable declarations */
static SYSTEMUTIL_DLIST_List_t f_cache_dev_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
static MAG_BOOL f_is_cache_refresh_timer_running = MAG_FALSE;

/* Static function declarations */
static void MAG_CacheRefreshCallback( SYSTEMALARM_ALARM_HANDLE handle, uint32_t user_data_handle);
static void HandleCacheRefreshTimerExpiryEvent(uint32_t event_id, void *payload);


/******************************************************************************
 *  Function Name : Mag_InitCacheDeviceList
 *****************************************************************************/
 /*!
 *  \brief            Interface to initialize the cache device list
 *
 *  \param[in]        None
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS Mag_InitCacheDeviceList(void)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;;

    MAG_FN_ENTRY();

    ret_status  = CreateCacheDeviceList(&f_cache_dev_list);

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : Mag_TermCacheDeviceList
 *****************************************************************************/
 /*!
 *  \brief            Interface to terminate the cache device list
 *
 *  \param[in]        None
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS Mag_TermCacheDeviceList(void)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;

    MAG_FN_ENTRY();

    if(f_cache_dev_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        ret_status = DestroyCacheDeviceList(f_cache_dev_list);
        f_cache_dev_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : MAG_CacheRefreshCallback
 *****************************************************************************/
 /*!
 *  \brief            Callback for cache refresh timer expiry
 *
 *  \param[in]        handle           - alarm handle
 *
 *  \param[out]       user_data_handle - user data
 *
 *  \return           None.
 *
 *****************************************************************************/
void MAG_CacheRefreshCallback(SYSTEMALARM_ALARM_HANDLE handle,
                                uint32_t user_data_handle )
{
    MAG_STATUS     ret_status = MAG_STATUS_ERR;
    MAG_MESSAGE    msg;

    MAG_FN_ENTRY();

    MAG_LOG_INFO(("user_data_handle:: 0x%X handle : 0x%X", user_data_handle, handle));

    if(handle)
    {
         memset(&msg, 0 , sizeof(msg));
         msg.event = MAG_EV_CACHE_REFRESH_TIMER_EXPIRY;
         msg.handler = HandleCacheRefreshTimerExpiryEvent;
         msg.msg_size  = sizeof(msg);
         msg.payload = NULL;

         ret_status = Mag_Execute_Async(&msg);
    }
    else
    {
        MAG_LOG_ERROR(("Invalid user_data_handle"));
    }

    MAG_FN_EXIT(ret_status);
}


/******************************************************************************
 *  Function Name : HandleCacheRefresh
 *****************************************************************************/
 /*!
 *  \brief            Handler for the cache refresh event.
 *                    Triggers the cache refresh activity post timeout
 *
 *  \param[in]        event_id - ID of the event
 *                    payload - payload data
 *
 *  \param[out]       None
 *
 *  \return           None
 *****************************************************************************/
void HandleCacheRefresh(uint32_t event_id, void *payload)
{
    SYSTEM_STATUS               system_status = SYSTEMALARM_STATUS_FAILED;
    SYSTEMALARM_ALARM_HANDLE    alarm_handle = SYSTEMALARM_INVALID_HANDLE;
    SYSTEMALARM_ALARM_INFO      info = {0};

    MAG_FN_ENTRY();

    /* Fill Timer Parameters for refreshing the cache */
    info.is_absolute                        = false;
    info.alarm_data.rel_info.callback       = (SYSTEMALARM_Callback)MAG_CacheRefreshCallback;
    info.alarm_data.rel_info.timeout        = MAG_CACHE_REFRESH_TIMEOUT;
    info.alarm_data.rel_info.is_repeating   = false;
    info.alarm_data.rel_info.user_data      = NULL;

    system_status = SYSTEMALARM_Set(&info, &alarm_handle);

    MAG_LOG_INFO(("alarm_handle: 0x%X ", alarm_handle));

    if (SYSTEMALARM_STATUS_OK != system_status)
    {
       MAG_LOG_INFO(("SYSTEMALARM_Set: ERROR "));
    }
}


/******************************************************************************
 *  Function Name : PostCacheRefreshEvent
 *****************************************************************************/
 /*!
 *  \brief            Posts the cache refresh event.
 *
 *  \param[in]        None
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS PostCacheRefreshEvent(void)
{
    MAG_STATUS     status = MAG_STATUS_ERR;
    MAG_MESSAGE    msg;

    MAG_FN_ENTRY();

    memset(&msg, 0 , sizeof(msg));

    msg.event = MAG_EV_CACHE_REFRESH;
    msg.handler = HandleCacheRefresh;
    msg.msg_size  = sizeof(msg);
    msg.payload = NULL;

    status = Mag_Execute_Async(&msg);

    MAG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : HandleCacheRefreshTimerExpiryEvent
 *****************************************************************************/
 /*!
 *  \brief            This function adds the device/server to the browse list
 *                    post timer Expiry.
 *
 *  \param[in]        event_id - Id of the event
 *
 *  \param[out]       payload - payload data
 *
 *  \return           None
 *
 *****************************************************************************/
void HandleCacheRefreshTimerExpiryEvent(uint32_t event_id, void *payload)
{
    SYSTEMUTIL_DLIST_ListNode_t     current_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t     next_node = NULL;
    AGGR_CACHE_DEVICE               *device_data = NULL;

    MAG_FN_ENTRY();
 
    f_is_cache_refresh_timer_running = MAG_FALSE;
    current_node = SYSTEMUTIL_DLIST_First(f_cache_dev_list);

    while (current_node != NULL)
    {
        device_data = (AGGR_CACHE_DEVICE *)SYSTEMUTIL_DLIST_NodeGet(current_node);

        if(device_data->device_state == DEVICE_ACTIVE)
        {
            f_is_cache_refresh_timer_running = MAG_TRUE;
            HandleEvNewDeviceAdded(device_data->device_id);
        }
        next_node = SYSTEMUTIL_DLIST_Next(f_cache_dev_list, current_node);
        current_node = next_node;
    }

    if(f_is_cache_refresh_timer_running == MAG_TRUE)
    {
        HandleCacheRefresh(MAG_EV_CACHE_REFRESH, NULL);
    }
}


/******************************************************************************
 *  Function Name : CreateCacheDeviceList
 *****************************************************************************/
 /*!
 *  \brief            Creates the cache devices list
 *
 *  \param[in]        device_list - pointer to the list
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS CreateCacheDeviceList(SYSTEMUTIL_DLIST_List_t *device_list)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;

    MAG_FN_ENTRY();

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Create(device_list,
                                GetAggregatorHelperContext(),
                                (uint32_t)GetMaxDevicesSupported()))
    {
        ret_status = MAG_STATUS_OK;
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : DestroyCacheDeviceList
 *****************************************************************************/
 /*!
 *  \brief            Destroys the cache devices list
 *
 *  \param[in]        device_list - pointer to the list
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS DestroyCacheDeviceList(SYSTEMUTIL_DLIST_List_t device_list)
{
    MAG_ULONG                   indx = 0;
    MAG_STATUS                  ret_status = MAG_STATUS_ERR;
    SYSTEM_STATUS               sys_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_Count_t    result_count = 0;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    AGGR_CACHE_DEVICE           *device = NULL;

    MAG_FN_ENTRY();
    MAG_LOG_PARAMS(("cache_device_list = %lu",device_list));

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

                device = (AGGR_CACHE_DEVICE *)SYSTEMUTIL_DLIST_NodeGet(lnode);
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


/******************************************************************************
 *  Function Name : GetCacheDevList
 *****************************************************************************/
 /*!
 *  \brief            Gives the cache device list pointer
 *
 *  \param[in]        None
 *
 *  \param[out]       None
 *
 *  \return           SYSTEMUTIL_DLIST_List_t * : pointer to list
 *****************************************************************************/
SYSTEMUTIL_DLIST_List_t *GetCacheDevList(void)
{
    return &f_cache_dev_list;
}


/******************************************************************************
 *  Function Name : GetCacheDeviceListCount
 *****************************************************************************/
 /*!
 *  \brief            Gives the number of devices in the cache list
 *
 *  \param[in]        None
 *
 *  \param[out]       None
 *
 *  \return           count - number of devices
 *****************************************************************************/
MAG_ULONG GetCacheDeviceListCount(void)
{
    SYSTEMUTIL_DLIST_Count_t count = 0;

    MAG_FN_ENTRY();

    (void)SYSTEMUTIL_DLIST_Count(f_cache_dev_list, &count);

    MAG_LOG_INFO(("Device List Count = %lu",count));

    return (MAG_ULONG)count;
}


/******************************************************************************
 *  Function Name : CreateNewCacheDeviceNode
 *****************************************************************************/
 /*!
 *  \brief            Creates a new aggregator cache device node
 *
 *  \param[in]        newly_added_device - node data
 *
 *  \param[out]       None
 *
 *  \return           SYSTEMUTIL_DLIST_ListNode_t - node pointer
 *****************************************************************************/
SYSTEMUTIL_DLIST_ListNode_t CreateNewCacheDeviceNode(AGGR_CACHE_DEVICE* newly_added_device)
{
    SYSTEMUTIL_DLIST_ListNode_t node_to_insert = NULL;
    AGGR_CACHE_DEVICE *item_to_insertable = NULL;
    SYSTEM_STATUS  system_status = SYSTEMUTIL_STATUS_OK;

    MAG_FN_ENTRY();

    item_to_insertable = (AGGR_CACHE_DEVICE *)AggregatorMgrAllocMemory(sizeof(AGGR_CACHE_DEVICE));
    if(item_to_insertable)
    {
        memcpy(item_to_insertable, newly_added_device, sizeof(AGGR_CACHE_DEVICE));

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


/******************************************************************************
 *  Function Name : AppendDeviceToCacheList
 *****************************************************************************/
 /*!
 *  \brief            Appends the new device to the list
 *
 *  \param[in]        newly_added_device - node data
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS AppendDeviceToCacheList(AGGR_CACHE_DEVICE* newly_added_device)
{
    SYSTEMUTIL_DLIST_ListNode_t     node_to_insert = NULL;
    SYSTEMUTIL_DLIST_List_t         *dev_list = NULL;
    SYSTEM_STATUS                   system_status = SYSTEMUTIL_STATUS_FAILED;
    MAG_STATUS                      ret_status = MAG_STATUS_ERR;
    void                            *node_data = NULL;

    MAG_FN_ENTRY();
    node_to_insert = CreateNewCacheDeviceNode(newly_added_device);

    if(node_to_insert)
    {
        dev_list = GetCacheDevList();
        if(NULL != *dev_list)
        {
            system_status = SYSTEMUTIL_DLIST_Append(*dev_list, node_to_insert);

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
    return (ret_status);
}


/******************************************************************************
 *  Function Name : RemoveDeviceFromCacheList
 *****************************************************************************/
 /*!
 *  \brief            Remove the device from the cache list
 *
 *  \param[in]        device_data - device data
 *                    device_compare_fn - function to be used for comparison
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS RemoveDeviceFromCacheList(void *device_data,
                                     SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_compare_fn)
{
    MAG_STATUS                  ret_status = MAG_STATUS_ERR;
    SYSTEMUTIL_DLIST_List_t     *dev_list = NULL;
    SYSTEM_STATUS               system_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t node_to_delete =  NULL;
    AGGR_CACHE_DEVICE           *node_data = NULL;

    MAG_FN_ENTRY();

    dev_list = GetCacheDevList();
    if(NULL != *dev_list)
    {
        node_to_delete = SYSTEMUTIL_DLIST_Find(*dev_list, (void *)device_data,
                                               device_compare_fn);
        if(NULL != node_to_delete)
        {
            node_data = (AGGR_CACHE_DEVICE *)SYSTEMUTIL_DLIST_NodeGet(node_to_delete);

            AggregatorMgrFreeMemory((void *)node_data);

            system_status = SYSTEMUTIL_DLIST_Remove(*dev_list, node_to_delete);
            if(system_status == SYSTEMUTIL_STATUS_OK)
            {
                ret_status = MAG_STATUS_OK;
            }
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : IsDeviceAlreadyInCacheList
 *****************************************************************************/
 /*!
 *  \brief            Checks if the device is present in the cache list
 *
 *  \param[in]        device_data - device data
 *                    device_compare_fn - function to be used for comparison
 *
 *  \param[out]       None
 *
 *  \return           MAG_TRUE - Device found in list
 *                    MAG_FALSE - Device not found in list
 *****************************************************************************/
MAG_BOOL IsDeviceAlreadyInCacheList(void *device_data,
                         SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_compare_fn)
{
    SYSTEMUTIL_DLIST_List_t     *dev_list = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node_to_delete =  NULL;
    MAG_BOOL                    ret_status = MAG_FALSE;

    MAG_FN_ENTRY();

    dev_list = GetCacheDevList();
    if(NULL != *dev_list)
    {
        node_to_delete = SYSTEMUTIL_DLIST_Find(*dev_list, (void *)device_data,
                                               device_compare_fn);
        if(NULL != node_to_delete)
        {
            ret_status = MAG_TRUE;
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : AddServerToCacheList
 *****************************************************************************/
 /*!
 *  \brief            Add server to the aggregation list
 *
 *  \param[in]        server_info - server information
 *
 *  \param[out]       None
 *
 *  \return           None
 *****************************************************************************/
void AddServerToCacheList(MAG_MONITOR_SERVER_INFO *server_info)
{
    MAG_STATUS          status = MAG_STATUS_ERR;
    AGGR_CACHE_DEVICE   new_device = {0};

    MAG_FN_ENTRY();

    if(MAG_FALSE == IsDeviceAlreadyInCacheList((void *)server_info->udn, CompareDeviceByUDN))
    {
        strncpy((char *)new_device.device_udn, (const char *)server_info->udn, MAG_MAX_UDN_LEN-1);
        new_device.device_udn[MAG_MAX_UDN_LEN-1] = '\0';

        /* Add device to cache device list */
        status = AppendDeviceToCacheList(&new_device);
        if(status != MAG_STATUS_OK)
        {
           MAG_LOG_ERROR(("Append Device To Cache List FAILED "));
        }

        if((MAG_TRUE == IsUpnpDiscoveryHandleValid()) && (status == MAG_STATUS_OK))
        {
            /* Get the device ID from the Navigator */
            status = GetDeviceIDForDeviceUDN(&(new_device.device_udn), &(new_device.device_id));
            if(status == MAG_STATUS_OK)
            {
                /* Add device to aggregation device list */
                HandleEvNewDeviceAdded(new_device.device_id);
            }
        }
    }

    MAG_FN_EXIT(status);
}


/******************************************************************************
 *  Function Name : ClearUnwantedServerFromCacheList
 *****************************************************************************/
 /*!
 *  \brief            Removes the unwanted server info from the cache
 *
 *  \param[in]        req_payload - list of servers
 *
 *  \param[out]       None
 *
 *  \return           None
 *****************************************************************************/
void ClearUnwantedServerFromCacheList(MAG_SERVER_LIST_PLD *req_payload)
{
    MAG_STATUS                  status = MAG_STATUS_ERR;
    SYSTEMUTIL_DLIST_List_t     *dev_list = NULL;
    AGGR_CACHE_DEVICE           *node_data = NULL;
    SYSTEM_STATUS               system_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_Count_t    result = 0, list_cnt = 0, serv_cnt = 0, delete_cnt = 0;
    SYSTEMUTIL_DLIST_ListNode_t dlist_node;
    SYSTEMUTIL_DLIST_ListNode_t dlist_node_current;
    SYSTEMUTIL_DLIST_ListNode_t dlist_node_delete[MAXIMUM_DEVICES_SUPPORTED];
    AGGR_CACHE_DEVICE           *node_list_delete[MAXIMUM_DEVICES_SUPPORTED];
    MA_DB_FILTER_PARAMS         filter_params = {0};
    MA_DB_DELETE_INFO           db_delete_info = {0};

    MAG_FN_ENTRY();

    dev_list = GetCacheDevList(); /* get the list */
    system_status = SYSTEMUTIL_DLIST_Count(*dev_list, &result); /* get the list count */

    /* For each item in thelist , check if there is entry in server list
       if not add to dlist_node_delete candidate for deletion
       delete the delete list
       since the SYSTEMUTIL_DLIST_Next is a single linked list , it is difficult to traverse if the first item to be
       deleted */
    for (list_cnt = 0 ; list_cnt < result ; list_cnt++)
    {
        if (list_cnt == 0)
        {
            dlist_node_current = SYSTEMUTIL_DLIST_First(*dev_list);
        }
        else
        {
            dlist_node = dlist_node_current;
            dlist_node_current = SYSTEMUTIL_DLIST_Next(*dev_list, dlist_node);
        }

        if (NULL != dlist_node_current)
        {
            node_data = (AGGR_CACHE_DEVICE *)SYSTEMUTIL_DLIST_NodeGet(dlist_node_current);

            for (serv_cnt = 0; serv_cnt < (req_payload->server_count); serv_cnt++)
            {
                if(0 == CompareDeviceByUDN(node_data, req_payload->server_list[serv_cnt].udn))
                {
                    break;
                }
            }
            if (serv_cnt == req_payload->server_count) /* match failed */
            {
                dlist_node_delete[delete_cnt] = dlist_node_current;
                node_list_delete[delete_cnt++] = node_data;
            }
        }
    }

    if ((result != 0) && (result == delete_cnt))
    {
        MAG_LOG_INFO(("Clearing the complete cache"));

        db_delete_info.num_of_filter_params = 0;

        /* Delete the complete cache */
        MA_DB_Delete(&db_delete_info);
    }
    else
    {
        for (list_cnt = 0; list_cnt < delete_cnt; list_cnt++)
        {
            MAG_LOG_INFO(("Clearing the cache for UDN[%s]", node_list_delete[list_cnt]->device_udn));

            filter_params.property = MA_DB_PROPERTY_OBJ_UDN;
            filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
            filter_params.request_value.string.string_data.plain_string.pString = node_list_delete[list_cnt]->device_udn;
            filter_params.request_value.string.string_data.plain_string.string_len = MAG_MAX_UDN_LEN;
            db_delete_info.filter_params = &filter_params;
            db_delete_info.num_of_filter_params = 1;

            /* Delete the cache */
            MA_DB_Delete(&db_delete_info);
        }
    }

    /* Remove the DLIST entries */
    for (list_cnt = 0; list_cnt < delete_cnt; list_cnt++)
    {
        AggregatorMgrFreeMemory((void *)node_list_delete[list_cnt]);
        system_status = SYSTEMUTIL_DLIST_Remove(*dev_list, dlist_node_delete[list_cnt]);

        /* Destroying the node created */
        (void)SYSTEMUTIL_DLIST_NodeDestroy(dlist_node_delete[list_cnt]);
    }
}

/******************************************************************************
 *  Function Name : HandleSetServerList
 *****************************************************************************/
 /*!
 *  \brief            Handler to set server list event
 *
 *  \param[in]        event - ID of event
 *                    payload - payload data
 *
 *  \param[out]       None
 *
 *  \return           None
 *****************************************************************************/
void HandleSetServerList(uint32_t event, void *payload)
{
    MAG_SERVER_LIST_PLD *req_payload = (MAG_SERVER_LIST_PLD *)payload;
    MAG_USHORT count = 0;

    MAG_FN_ENTRY();

    /* Remove the unwanted servers from the cache list */
    ClearUnwantedServerFromCacheList(req_payload);

    /* Add the new servers to the cache list */
    for(count=0; count<(req_payload->server_count); count++)
    {
        AddServerToCacheList(&(req_payload->server_list[count]));
    }

    AggregatorMgrFreeMemory(req_payload->server_list);
    AggregatorMgrFreeMemory(req_payload);
}


/******************************************************************************
 *  Function Name : CompareDeviceByUDN
 *****************************************************************************/
 /*!
 *  \brief            Compares the device by UDN
 *
 *  \param[in]        data - device data
 *                    key - UDN
 *
 *  \param[out]       None
 *
 *  \return           0 - Comparison success
 *                    -1 - Comparison failure
 *****************************************************************************/
MAG_INT32 CompareDeviceByUDN(const void *data, const void *key)
{
    AGGR_CACHE_DEVICE   *device = (AGGR_CACHE_DEVICE *)data;
    MAG_INT32           ret = -1;

    if(strcmp((char *)device->device_udn, (char *)key) == 0)
    {
        ret = 0;
    }
    return ret;
}


/******************************************************************************
 *  Function Name : CompareDeviceByDeviceID
 *****************************************************************************/
 /*!
 *  \brief            Compares the device by device ID
 *
 *  \param[in]        data - device data
 *                    key - Device ID
 *
 *  \param[out]       None
 *
 *  \return           0 - Comparison success
 *                    -1 - Comparison failure
 *****************************************************************************/
MAG_INT32 CompareDeviceByDeviceID(const void *data, const void *key)
{
    AGGR_CACHE_DEVICE   *device = (AGGR_CACHE_DEVICE *)data;
    MAG_INT32           ret = -1;

    if(device->device_id == (MAG_ULONG)key)
    {
        ret = 0;
    }
    return ret;
}


/******************************************************************************
 *  Function Name : GetDeviceIDForDeviceUDN
 *****************************************************************************/
 /*!
 *  \brief            Gives the device ID for the device UDN
 *
 *  \param[in]        device_udn - device UDN
 *
 *  \param[out]       device_id - device ID
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS GetDeviceIDForDeviceUDN(MAG_UBYTE *device_udn, MAG_ULONG *device_id)
{
    MAG_STATUS                      ret_status = MAG_STATUS_ERR;
    NAV_PARTIAL_DEVICE_INFO         *pPartial_dev_info = NULL;
    NAV_DEVICE_INFO_REQUEST_STRING  device_info_req = {0};

    MAG_FN_ENTRY();

    strncpy((char *)device_info_req.device_string, (const char *)device_udn, MAG_MAX_UDN_LEN-1);
    device_info_req.device_string[MAG_MAX_UDN_LEN-1] = '\0';

    device_info_req.type_of_request = NAV_DEVICE_INFO_PARTIAL;

    device_info_req.application_mem.allocated_memory =
        (NAV_PARTIAL_DEVICE_INFO*) AggregatorMgrAllocMemory(sizeof(NAV_PARTIAL_DEVICE_INFO));

    if(device_info_req.application_mem.allocated_memory != NULL)
    {
        device_info_req.application_mem.allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);
        memset(device_info_req.application_mem.allocated_memory, 0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));

        ret_status = FormAndSendSessionPropertyQuery(
                                        AGGR_MGR_VAL_AGGR,
                                        NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                        NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING,
                                        &device_info_req,
                                        sizeof(NAV_DEVICE_INFO_REQUEST_STRING));

        if(ret_status != MAG_STATUS_OK)
        {
            AggregatorMgrFreeMemory(device_info_req.application_mem.allocated_memory);
        }
    }

    if(ret_status == MAG_STATUS_OK)
    {
        pPartial_dev_info = (NAV_PARTIAL_DEVICE_INFO *)device_info_req.application_mem.allocated_memory;
        *device_id = pPartial_dev_info->device_number;
        MAG_LOG_INFO(("UDN of the device = %s Device id =%ld", pPartial_dev_info->udn, pPartial_dev_info->device_number));
        AggregatorMgrFreeMemory((void *)pPartial_dev_info);
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : UpdateDeviceIDForDevice
 *****************************************************************************/
 /*!
 *  \brief            Updates the device ID to the device in the list
 *
 *  \param[in]        device_data - device data
 *                    device_id - device ID
 *                    device_compare_fn - device compare function
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS UpdateDeviceIDForDevice(void *device_data, MAG_ULONG device_id,
                                        SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_compare_fn)
{
    SYSTEMUTIL_DLIST_List_t     *dev_list = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node =  NULL;
    MAG_STATUS                  ret_status = MAG_STATUS_ERR;
    AGGR_CACHE_DEVICE           *cache_device = NULL;

    MAG_FN_ENTRY();

    dev_list = GetCacheDevList();
    if(NULL != *dev_list)
    {
        node = SYSTEMUTIL_DLIST_Find(*dev_list, (void *)device_data,
                                               device_compare_fn);
        if(NULL != node)
        {
            cache_device = (AGGR_CACHE_DEVICE *)SYSTEMUTIL_DLIST_NodeGet(node);
            cache_device->device_id = device_id;
            ret_status = MAG_STATUS_OK;
            MAG_LOG_INFO(("Updated the Device id =%ld", device_id));
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : UpdateDeviceStateForDevice
 *****************************************************************************/
 /*!
 *  \brief            Updates the device state to the device in the list
 *
 *  \param[in]        device_data - device data
 *                    dev_state - device state
 *                    device_compare_fn - device compare function
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS UpdateDeviceStateForDevice(void *device_data, MAG_CACHE_DEVICE_STATE dev_state,
                                        SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_compare_fn)
{
    SYSTEMUTIL_DLIST_List_t     *dev_list = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node =  NULL;
    MAG_STATUS                  ret_status = MAG_STATUS_ERR;
    AGGR_CACHE_DEVICE           *cache_device = NULL;

    MAG_FN_ENTRY();

    dev_list = GetCacheDevList();
    if(NULL != *dev_list)
    {
        node = SYSTEMUTIL_DLIST_Find(*dev_list, (void *)device_data,
                                               device_compare_fn);
        if(NULL != node)
        {
            cache_device = (AGGR_CACHE_DEVICE *)SYSTEMUTIL_DLIST_NodeGet(node);
            cache_device->device_state = dev_state;
            ret_status = MAG_STATUS_OK;
            MAG_LOG_INFO(("Updated the Device state =%ld", dev_state));
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : IsCacheRefreshTimerRunning
 *****************************************************************************/
 /*!
 *  \brief            Tells if the cache refresh timer is running
 *
 *  \param[in]        None
 *
 *  \param[out]       None
 *
 *  \return           MAG_BOOL - f_is_cache_refresh_timer_running
 *
 *****************************************************************************/

MAG_BOOL IsCacheRefreshTimerRunning(void)
{
    return(f_is_cache_refresh_timer_running);
}

/******************************************************************************
 *  Function Name : UpdateCacheRefreshTimerRunning
 *****************************************************************************/
 /*!
 *  \brief            Updates the cache refresh timer state
 *
 *  \param[in]        state: MAG_TRUE/ MAG_FALSE
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/

void UpdateCacheRefreshTimerRunning(MAG_BOOL state)
{
    f_is_cache_refresh_timer_running = state;
}

