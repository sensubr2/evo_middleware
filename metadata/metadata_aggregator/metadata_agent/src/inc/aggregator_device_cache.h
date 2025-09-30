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
#ifndef AGGREGATOR__DEVICE_CACHE_H__
#define AGGREGATOR__DEVICE_CACHE_H__

#include "systemutil_dlist.h"
#include "magtype.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum mag_cache_device_state
{
    DEVICE_INACTIVE = 0,
    DEVICE_ACTIVE
}MAG_CACHE_DEVICE_STATE;

typedef struct aggr_cache_device
{
    MAG_ULONG device_id;
    MAG_CACHE_DEVICE_STATE device_state;
    MAG_UBYTE device_udn[MAG_MAX_UDN_LEN];
}AGGR_CACHE_DEVICE;

MAG_STATUS Mag_InitCacheDeviceList(void);
MAG_STATUS Mag_TermCacheDeviceList(void);
MAG_STATUS PostCacheRefreshEvent(void);
void HandleCacheRefresh(uint32_t event_id, void *payload);
MAG_STATUS CreateCacheDeviceList(SYSTEMUTIL_DLIST_List_t *device_list);
MAG_STATUS DestroyCacheDeviceList(SYSTEMUTIL_DLIST_List_t device_list);
SYSTEMUTIL_DLIST_List_t *GetCacheDevList(void);
MAG_ULONG GetCacheDeviceListCount(void);
SYSTEMUTIL_DLIST_ListNode_t CreateNewCacheDeviceNode(AGGR_CACHE_DEVICE* newly_added_device);
MAG_STATUS AppendDeviceToCacheList(AGGR_CACHE_DEVICE* newly_added_device);
MAG_STATUS RemoveDeviceFromCacheList(void *device_data,
                      SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_compare_fn);
void AddServerToCacheList(MAG_MONITOR_SERVER_INFO *server_info);
void HandleSetServerList(uint32_t event, void *payload);
MAG_BOOL IsDeviceAlreadyInCacheList(void *device_data,
                         SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_compare_fn);
MAG_INT32 CompareDeviceByUDN(const void *data, const void *key);
MAG_STATUS GetDeviceIDForDeviceUDN(MAG_UBYTE *device_udn, MAG_ULONG *device_id);
MAG_INT32 CompareDeviceByDeviceID(const void *data, const void *key);
MAG_STATUS UpdateDeviceIDForDevice(void *device_data, MAG_ULONG device_id,
                                        SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_compare_fn);
MAG_STATUS UpdateDeviceStateForDevice(void *device_data, MAG_CACHE_DEVICE_STATE dev_state,
                                        SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_compare_fn);
MAG_BOOL IsCacheRefreshTimerRunning(void);
void UpdateCacheRefreshTimerRunning(MAG_BOOL state);


#ifdef __cplusplus
};
#endif

#endif /*AGGREGATOR__DEVICE_CACHE_H__*/




