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

#include "magtype.h"
#include "magif.h"
#include "aggregator_device_cache.h"
#include "aggregator_debug.h"
#include "aggregator_task.h"
#include "aggregator_system_module_helper.h"
#include "aggregator_init.h"
#include "aggregator_device_mgr.h"
#include "ma_db_api.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

static MAG_STATUS PostAggregateItemEvent(MAG_AGGREGATE_INFO *aggregate_info);

MAG_STATUS MAG_Init(void)
{
    MAG_STATUS ret_status = MAG_STATUS_INIT_FAILED;

    MAG_FN_ENTRY();

    ret_status = Mag_Diag_Init();

#if defined (MA_DB_ENABLE_TMPFS_MOUNT)

    if(MAG_STATUS_OK != (ret_status = MA_Db_MountTempfsPartition()))
    {
        MAG_LOG_FATAL(("MA_Db_MountTempfsPartition failed with status: 0x%x",ret_status));
        ret_status = MAG_STATUS_INIT_FAILED;
    }

#endif /* MA_DB_ENABLE_TMPFS_MOUNT */


    if(ret_status == MAG_STATUS_OK)
    {
        ret_status = Mag_Task_Init();

        if(ret_status != MAG_STATUS_OK)
        {
            Mag_Diag_Term();
        }
    }

    if(ret_status == MAG_STATUS_OK)
    {
        ret_status = PostInitEvent();
        if(ret_status != MAG_STATUS_OK)
        {
            Mag_Task_Term();
            Mag_Diag_Term();
        }
    }

    MAG_FN_EXIT(ret_status);

    return ret_status;
}


/******************************************************************************
 *  Function Name : MAG_SetServerListToMonitor
 *****************************************************************************/
 /*!
 *  \brief            Updates the device/server list for aggregation. Caller is
 *                    expected to give the complete list
 *
 *  \param[in]        server_list_to_monitor - list of the servers
 *                    server_count - number of servers in the list
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS MAG_SetServerListToMonitor(MAG_MONITOR_SERVER_INFO *server_list_to_monitor,
                                        MAG_USHORT server_count)
{
    MAG_MESSAGE msg;
    MAG_SERVER_LIST_PLD *payload;
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    MAG_USHORT count = 0;

    MAG_FN_ENTRY();

    payload  = (MAG_SERVER_LIST_PLD*)AggregatorMgrAllocMemory(sizeof(MAG_SERVER_LIST_PLD));
    if(payload != NULL)
    {
        payload->server_list = (MAG_MONITOR_SERVER_INFO*)AggregatorMgrAllocMemory((sizeof(MAG_MONITOR_SERVER_INFO)) * server_count);
        if(payload->server_list != NULL)
        {
            for(count=0; count<server_count; count++)
            {
                strncpy((char *)payload->server_list[count].udn, (const char *)server_list_to_monitor[count].udn, MAG_MAX_UDN_LEN);
            }
            payload->server_count = server_count;

            memset(&msg, 0, sizeof(msg));

            msg.event = MAG_EV_SET_SERVER_LIST;
            msg.handler = HandleSetServerList;
            msg.msg_size = sizeof(msg);
            msg.payload = payload;

            ret_status = Mag_Execute_Async(&msg);
            if(ret_status != MAG_STATUS_OK)
            {
               MAG_LOG_ERROR(("Mag_Execute_Async failed to post  MAG_EV_SET_SERVER_LIST "));
               AggregatorMgrFreeMemory(payload->server_list);
               AggregatorMgrFreeMemory(payload);
            }
        }
        else
        {
            AggregatorMgrFreeMemory(payload);
        }
    }

    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS MAG_AggregateItem(MAG_AGGREGATE_INFO *aggregate_info)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;

    MAG_FN_ENTRY();

    if ((NULL == aggregate_info) ||
        (MAG_CONTENT_SOURCE_MRDVR != aggregate_info->source))
    {
        MAG_LOG_ERROR(("aggregate_info[%p] null or source[%d] invalid",
                aggregate_info, aggregate_info->source));
        return MAG_STATUS_INVALID_PARAM;
    }

    ret_status = PostAggregateItemEvent(aggregate_info);

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

static MAG_STATUS PostAggregateItemEvent(MAG_AGGREGATE_INFO *aggregate_info)
{
    MAG_MESSAGE msg;
    MAG_STATUS status = MAG_STATUS_ERR;
    MAG_AGGREGATE_INFO_PLD *payload;

    MAG_DECLARE_FN();
    MAG_FN_ENTRY();

    memset(&msg, 0, sizeof(msg));

    payload = (MAG_AGGREGATE_INFO_PLD *)AggregatorMgrAllocMemory(
                        sizeof(MAG_AGGREGATE_INFO_PLD));
    if (payload != NULL)
    {
        payload->aggregate_info = *aggregate_info;

        /* Allocate and copy the property info */
        payload->aggregate_info.property = (MAG_PROPERTY_INFO *)
                AggregatorMgrAllocMemory(payload->aggregate_info.num_of_property *
                    sizeof(MAG_PROPERTY_INFO));
        if (NULL != payload->aggregate_info.property)
        {
            memset(payload->aggregate_info.property, 0x00,
                   payload->aggregate_info.num_of_property * sizeof(MAG_PROPERTY_INFO));

            status = CopyPropertyInfo(payload->aggregate_info.property,
                        aggregate_info->property,
                        payload->aggregate_info.num_of_property);
            if (MAG_STATUS_OK == status)
            {
                msg.event = MAG_EV_AGGREGATE_SPECIFIC_ITEM;
                msg.handler = HandleAggregateItem;
                msg.msg_size = sizeof(msg);
                msg.payload = payload;

                status = Mag_Execute_Async(&msg);
            }

            if (status != MAG_STATUS_OK)
            {
                MAG_LOG_ERROR(("Mag_Execute_Async failed to post MAG_EV_AGGREGATE_SPECIFIC_ITEM"));
                FreePropertyInfo(payload->aggregate_info.property,
                        payload->aggregate_info.num_of_property);
                AggregatorMgrFreeMemory(payload->aggregate_info.property);
                AggregatorMgrFreeMemory(payload);
            }
        }
        else
        {
            AggregatorMgrFreeMemory(payload);
        }
    }
    MAG_FN_EXIT(status);
    return status;
}


