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

#include "aggregator_task.h"
#include "aggregator_pcdb_device.h"
#include "aggregator_pcdb.h"
#include "aggregator_debug.h"
#include "aggregator_pcdb_wrap.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

static AGGR_PCDB_DEVICE f_pcdb_device;

MAG_STATUS StartPCDBAggregation(struct aggr_mgr_device *device);
MAG_STATUS FreePCDBDeviceData(void *device_data);
MAG_STATUS RegisterPCDBDevice(void);
MAG_STATUS HandleDBReady_PCDBDevice(void);
MAG_STATUS UnRegisterClient(AGGR_PCDB_DEVICE *device);
MAG_INT32 pcdbDeviceCompare(const void *data, const void *key);
MAG_STATUS Handle_DB_Ready_Notificaiton_Cb(void *params);
MAG_STATUS RemovePCDBDevice(AGGR_PCDB_DEVICE *device);
void HandleEvDbReady(uint32_t event_id, void *payload);
void initPCDBDevice(AGGR_PCDB_DEVICE *device);
void initPCDBDeviceMethods(AGGR_DEV_MGR_DEVICE *device);
MAG_BOOL isDBReady(void);
MAG_STATUS RegisterClient(AGGR_PCDB_DEVICE *device);

MAG_INT32 pcdbDeviceCompare(const void *data, const void *key)
{
    AGGR_DEV_MGR_DEVICE *current_device = (AGGR_DEV_MGR_DEVICE *)data;
    MAG_INT32 ret = -1;

    /* Just checking the device type here is sufficient as we will have only
       one instance of Local Device always */
    if(current_device->device_type == AGGR_DEV_TYPE_LOCAL)
    {
        ret = 0;
    }

    return ret;
}

void HandleEvDbReady(uint32_t event_id, void *payload)
{
    MAG_STATUS status;
    status = HandleDBReady_PCDBDevice();
    if(status == MAG_STATUS_OK)
    {
        (void)PostAggregateEvent();
    }
    return;
}

MAG_STATUS Handle_DB_Ready_Notificaiton_Cb(void *params)
{
    MAG_MESSAGE msg;
    MAG_STATUS status = MAG_STATUS_ERR;

    MAG_DECLARE_FN();

    memset(&msg, 0 , sizeof(msg));

    msg.event = MAG_EV_LOCAL_DB_READY;
    msg.handler = HandleEvDbReady;
    msg.msg_size  = sizeof(msg);
    msg.payload = NULL;

    status = Mag_Execute_Async(&msg);

    MAG_FN_EXIT(status);
    return status;
}

MAG_STATUS RemovePCDBDevice(AGGR_PCDB_DEVICE *device)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;

    ret_status = FreePCDBSessionInfo(device);

    if(ret_status == MAG_STATUS_OK)
        ret_status = UnRegisterClient(device);

    if(ret_status == MAG_STATUS_OK)
        ret_status = removeDeviceFromQueue(device,
                                           pcdbDeviceCompare);

    return ret_status;
}

MAG_STATUS StartPCDBAggregation(struct aggr_mgr_device *device)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    AGGR_PCDB_DEVICE *pcdb_device = (AGGR_PCDB_DEVICE *)device->device_data;

    MAG_DECLARE_FN();

    if(pcdb_device->response_info.session_handle == PCDB_INVALID_SESSION_HANDLE)
    {
        ret_status = StartLocalAggregation(pcdb_device);
    }
    else
    {
        ret_status = ContinueLocalAggregation(pcdb_device);
    }

    if(ret_status != MAG_STATUS_OK)
    {
        RemovePCDBDevice(pcdb_device);

        /* Post an event to handle next device if any */
        PostAggregateEvent();
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_STATUS FreePCDBDeviceData(void *device_data)
{
    return MAG_STATUS_OK;
}

void initPCDBDevice(AGGR_PCDB_DEVICE *device)
{
    device->client_handle = PCDB_INVALID_CLIENT_HANDLE;
    strncpy((char *)device->client_info.client_name, "AGGR",
            sizeof(device->client_info.client_name));
    device->client_info.max_sessions = 1;
    initPCDBCallbacks(device);
    init_pcdb_data_util(&device->response_info);
}

void initPCDBDeviceMethods(AGGR_DEV_MGR_DEVICE *device)
{
    device->methods.start_aggregate = StartPCDBAggregation;
    device->methods.free_device_data = FreePCDBDeviceData;
}

MAG_BOOL isDBReady(void)
{
    MAG_BOOL ret_status = MAG_FALSE;
    XBOOL db_ready;

    if(PCDB_IsDBReady(&db_ready) == XSTATUS_OK)
    {
        ret_status = (db_ready == XTRUE)? MAG_TRUE : MAG_FALSE;
    }
    return ret_status;
}

MAG_STATUS RegisterClient(AGGR_PCDB_DEVICE *device)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;

    MAG_DECLARE_FN();

    if(XSTATUS_OK == PCDB_RegisterClient(&(device->client_info),
                                         &(device->client_handle)))
    {
        ret_status = MAG_STATUS_OK;
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

MAG_STATUS UnRegisterClient(AGGR_PCDB_DEVICE *device)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;

    MAG_DECLARE_FN();

    if(PCDB_INVALID_CLIENT_HANDLE != device->client_handle)
    {
        if(XSTATUS_OK != PCDB_UnRegisterClient(device->client_handle))
        {
            ret_status = MAG_STATUS_ERR;
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

AGGR_PCDB_DEVICE *GetPCDBDeviceData()
{
    return &f_pcdb_device;
}

MAG_STATUS RegisterPCDBDevice(void)
{
    AGGR_PCDB_DEVICE *new_device = &f_pcdb_device;
    MAG_STATUS ret_status = MAG_STATUS_ERR;

    memset(new_device, 0 , sizeof(*new_device));

    initPCDBDevice(new_device);

    ret_status = RegisterClient(new_device);

    if(ret_status == MAG_STATUS_OK)
    {
    }

    return ret_status;
}

MAG_STATUS HandleDBReady_PCDBDevice(void)
{
    MAG_STATUS          ret_status = MAG_STATUS_ERR;
    AGGR_DEV_MGR_DEVICE aggr_device;

    MAG_DECLARE_FN();

    memset(&aggr_device, 0, sizeof(aggr_device));

    aggr_device.device_type = AGGR_DEV_TYPE_LOCAL;
    aggr_device.device_data = (void *)&f_pcdb_device;;

    initPCDBDeviceMethods(&aggr_device);

    ret_status = prependDeviceToQueue(&aggr_device);

    return ret_status;
}

MAG_STATUS Mag_InitAggrPCDBDevice()
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    MAG_DB_NOTIFICATION_REG_PARAMS params;

    MAG_FN_ENTRY();

    memset(&params, 0, sizeof(params));

    ret_status = RegisterPCDBDevice();
    if(MAG_STATUS_OK == ret_status)
    {
        if(isDBReady() == MAG_TRUE)
        {
            ret_status = HandleDBReady_PCDBDevice();
        }
        else
        {
            MAG_LOG_INFO(("Database not ready so registring for notification"));
            strncpy((char *)params.client_name, "AGGR", sizeof(params.client_name));
            params.callback = Handle_DB_Ready_Notificaiton_Cb;
            params.params = NULL;

            ret_status = Mag_RegisterForDBReady(&params);
        }
    }

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

