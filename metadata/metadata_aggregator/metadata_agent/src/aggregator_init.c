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
#include "aggregator_init.h"
#include "aggregator_task.h"
#include "aggregator_system_module_helper.h"
#include "aggregator_debug.h"
#include "aggregator_device_mgr.h"
#include "aggregator_upnp_device_browselist.h"
#include "aggregator_upnp_device_mgr.h"
#include "aggregator_upnp_browsesession_helper.h"
#include "aggregator_upnp_searchsession_helper.h"
#include "aggregator_pcdb_device.h"
#include "magif.h"
#include "aggregator_device_cache.h"
#include "ma_db_api.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/
void HandleInitEvent(uint32_t event_id, void *payload);

void HandleInitEvent(uint32_t event_id, void *payload)
{
    MAG_STATUS status = MAG_STATUS_ERR;

    MAG_FN_ENTRY();

    status = Mag_InitSystemModules();

    if(status == MAG_STATUS_OK)
    {
        if(MA_DB_Init() != MA_DB_STATUS_OK)
        {
            status = MAG_STATUS_ERR;
        }
    }

    if(status == MAG_STATUS_OK)
    {
        status = Mag_InitDeviceList();
    }

    /* First Priority is Local PVR device */
    if(status == MAG_STATUS_OK)
    {
        status = Mag_InitAggrPCDBDevice();
    }

    /* Now initialise UPNP devices */
    if(status == MAG_STATUS_OK)
    {
        status = Mag_InitUpnpDeviceMgr();
    }

#ifdef MAG_BROWSE
    if(status == MAG_STATUS_OK)
    {
        status = Mag_InitBrowseHelper();
    }
#endif

    /* device is ready for aggregation so post an event to start it */
    if(status == MAG_STATUS_OK)
    {
        status = Mag_InitSearchHelper();
    }

    /* device is ready for aggregation so post an event to start it */
    if(status == MAG_STATUS_OK)
    {
        (void)PostAggregateEvent();
    }

    /* Create the list of the devices to cache in DB */
    status = Mag_InitCacheDeviceList();
    if(status == MAG_STATUS_OK)
    {
        (void)PostCacheRefreshEvent();
    }

    return;
}

MAG_STATUS PostInitEvent(void)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    MAG_MESSAGE msg;

    memset(&msg, 0 , sizeof(msg));
    msg.event = MAG_EV_INIT;
    msg.handler = HandleInitEvent;
    msg.msg_size = sizeof(msg);

    ret_status = Mag_Execute_Async(&msg);

    return ret_status;
}

