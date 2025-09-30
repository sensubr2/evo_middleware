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

#ifndef __AGGREGATOR_UPNP_DEVICE_MGR_H__
#define __AGGREGATOR_UPNP_DEVICE_MGR_H__
#include <string.h>
#include <stdlib.h>
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "magtype.h"
#include "systemutil_dlist.h"
#include "aggregator_task.h"
#include "magif.h"

#ifdef __cplusplus
extern "C"{
#endif

#define AGRR_UPNP_NDS_DEV_MANUFACTURER_NAME     ("NDS")

#define MAG_FIRST_SEARCH_TIMEOUT                5000 /* 5 Sec */

#ifdef AGRR_CACHE_REFRESH_TIMEOUT
#define MAG_CACHE_REFRESH_TIMEOUT               AGRR_CACHE_REFRESH_TIMEOUT
#else
#define MAG_CACHE_REFRESH_TIMEOUT                120000 /* 2 mins */
#endif

#define MAG_INVALID_DEVICE                      (0xFFFFFFFF)


#if defined(WIN32_OLD) || defined(WIN64)
#define strcasecmp _stricmp
#endif /* Def WIN32 or Def WIN64 */

typedef enum upnp_device_type
{
    UPNP_DEVICE_TYPE_UNDEF = 0,
    UPNP_DEVICE_TYPE_NDS_STB = 1,
    UPNP_DEVICE_TYPE_NDS_SPECIFIC = 2,
    UPNP_DEVICE_TYPE_OTHER = 3,
}UPNP_DEVICE_TYPE;

typedef struct UPNP_DEVICE
{
    UPNP_DEVICE_TYPE device_type;
    MAG_ULONG device_id;
    SYSTEMUTIL_DLIST_List_t browse_list;
    MAG_UBYTE udn_string[256];
    MAG_UBYTE friendly_name[256];
}UPNP_DEVICE;

typedef enum valutype
{
    AGGR_MGR_VAL_INVALID,
    AGGR_MGR_VAL_INT,
    AGGR_MGR_VAL_STR,
    AGGR_MGR_VAL_AGGR
}MAG_UPNP_VAL_TYPE;

typedef struct _MAG_PAYLOAD_ADDED
{
    MAG_ULONG device_id;
}MAG_PAYLOAD_DEV_ADDED;

typedef struct _MAG_PAYLOAD_REMOVED
{
    MAG_ULONG device_id;
}MAG_PAYLOAD_DEV_REMOVED;

MAG_STATUS Mag_InitUpnpDeviceMgr(void);
MAG_STATUS PostBrowseContinueEvent(void);
MAG_STATUS CheckAndProcessNextBrowse(AGGR_DEV_MGR_DEVICE *device);
MAG_STATUS HandleNewDevice(MAG_ULONG device_id, MAG_AGGREGATE_INFO *populate_info);
void HandleDeviceDown(uint32_t event, void *payload);
void HandleEvDeviceRemoved(MAG_ULONG device_number);
MAG_STATUS RemoveUpnpDeviceFromQueue(MAG_ULONG device_id);

NAV_API_STATUS NAV_agg_mgr_Observer_CB(NAV_OPERATION_HANDLE discovery_session_handle,
                                       NAV_DEVICE_MONITORED device_type_monitored,
                                       NAV_DISC_SESSION_STATUS disc_session_status);

MAG_STATUS upnpStartAggregation(struct aggr_mgr_device *device);
MAG_STATUS upnpFreeDeviceData(void *device_data);
int32_t upnpDeviceCompare(const void *data, const void *key);
void InitDeviceCallbacks(AGGR_DEV_MGR_DEVICE *device);
MAG_STATUS GetdeviceTypeForDeviceId(UPNP_DEVICE_TYPE* device_type, MAG_ULONG device_id);
NAV_API_STATUS  DummySessionPropertyCB(NAV_SESSION_TYPE session_type,
                                       NAV_OPERATION_HANDLE  session_handle,
                                       NAV_SESSION_PROPERTY *properties,
                                       NAV_USHORT num_properties_requested);
MAG_STATUS GetPartialDeviceInfo(NAV_DEVICE_INFO_REQUEST* pDevice_Info_Request,
                                MAG_ULONG p_device_id);

MAG_STATUS FormAndSendSessionPropertyQuery(MAG_UPNP_VAL_TYPE result_type,
                                           NAV_SESSION_TYPE session_type,
                                           NAV_SESSION_PROPERTY_TYPE session_prop_type,
                                           void*    query_result,
                                           uint32_t query_result_len);

MAG_STATUS GetDeviceInfoForDeviceId(UPNP_DEVICE *upnp_device,
                                    MAG_ULONG device_id);

void HandleTimerExpiryEvent(uint32_t event_id, void *payload);
MAG_BOOL IsUpnpDiscoveryHandleValid(void);

#ifdef __cplusplus
};
#endif

#endif /*__AGGREGATOR_UPNP_DEVICE_MGR_H__*/

