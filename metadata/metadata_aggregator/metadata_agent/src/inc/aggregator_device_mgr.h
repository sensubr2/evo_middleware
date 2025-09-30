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
#ifndef AGGREGATOR__DEVICE_MGR_H__
#define AGGREGATOR__DEVICE_MGR_H__

#include "systemutil_dlist.h"
#include "magif.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAXIMUM_DEVICES_SUPPORTED (15)

struct aggr_mgr_device;

typedef MAG_STATUS (*StartAggregation)(struct aggr_mgr_device *device);
typedef MAG_STATUS (*FreeDeviceData)(void *device_data);

typedef enum
{
    AGGR_DEV_TYPE_UNDEF = 0,
    AGGR_DEV_TYPE_LOCAL  = 1,
    AGGR_DEV_TYPE_UPNP_MEDIA_SERVER = 2
}AGGR_DEV_TYPE;

typedef struct
{
    StartAggregation start_aggregate;
    FreeDeviceData free_device_data;
}AGGR_DEV_METHODS;


typedef struct aggr_mgr_device
{
    AGGR_DEV_TYPE device_type;
    void *device_data;
    AGGR_DEV_METHODS methods;
}AGGR_DEV_MGR_DEVICE;

MAG_STATUS appendDeviceToQueue(AGGR_DEV_MGR_DEVICE* newly_added_device);
MAG_STATUS prependDeviceToQueue(AGGR_DEV_MGR_DEVICE* newly_added_device);
MAG_STATUS removeDeviceFromQueue(void *device_data,
                                 SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_ompare_fn);
MAG_STATUS Mag_InitDeviceList(void);
MAG_STATUS Mag_TermDeviceList(void);
MAG_ULONG GetMaxDevicesSupported(void);
SYSTEMUTIL_DLIST_List_t *GetDevList(void);
MAG_ULONG GetDeviceListCount(void);
MAG_BOOL IsAggregationInProgress(void);
void SetAggregationStatus(MAG_BOOL status);
MAG_STATUS ProcessNextDevice(void);
MAG_STATUS PostAggregateEvent(void);
AGGR_DEV_MGR_DEVICE *retreiveDeviceInFront();
SYSTEMUTIL_DLIST_ListNode_t CreateNewDeviceNode(AGGR_DEV_MGR_DEVICE* newly_added_device);
void HandleStartAggregateEvent(uint32_t event_id, void *payload);
MAG_STATUS CreateDeviceList(SYSTEMUTIL_DLIST_List_t *device_list);
MAG_STATUS DestroyDeviceList(SYSTEMUTIL_DLIST_List_t device_list);
AGGR_DEV_MGR_DEVICE *retreiveDeviceInFront(void);
MAG_BOOL IsDeviceInQueue(void *device_data,
                         SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t device_ompare_fn);
void HandleAggregateItem(uint32_t event_id, void *payload);

MAG_STATUS CacheAggregateInfo(MAG_AGGREGATE_INFO *aggregate_info);
void FreeAggregateCacheInfo(void);
MAG_AGGREGATE_INFO *GetAggregateCacheInfo(void);

void FreePropertyInfo(MAG_PROPERTY_INFO  *property,
                      MAG_ULONG          num_of_property);
MAG_STATUS CopyPropertyInfo(MAG_PROPERTY_INFO    *property_dest,
                            MAG_PROPERTY_INFO    *property_src,
                            MAG_ULONG            num_of_property);
void PostAggregateItemCb(MAG_AGGREGATE_STATUS aggregate_status);
#ifdef __cplusplus
};
#endif

#endif /*AGGREGATOR__DEVICE_MGR_H__*/

