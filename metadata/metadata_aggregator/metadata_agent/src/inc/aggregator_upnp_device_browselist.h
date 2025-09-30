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

/*

    @Author :- srinivasa raghavan

*/
#ifndef __AGGREGATOR_UPNP_DEVICE_BROWSE_LIST__H
#define __AGGREGATOR_UPNP_DEVICE_BROWSE_LIST__H

#include "parambagtypes.h"
#include "parambagapi.h"
#include <navitypes.h>
#include <naviapi.h>

#include "magtype.h"
#include "magif.h"
#include "systemutil_dlist.h"
#include "systemstring.h"
#include "aggregator_context_helper.h"
#include "aggregator_upnp_data_util.h"

#ifdef __cplusplus
extern  "C"
{
#endif

typedef struct upnp_device_browse_entity
{
    UPNP_DATA_RESPONSE data_util_handle;
    MAG_ULONG device_id;
    MAG_UBYTE *device_udn; /* Pointer to the UDN stored within the device */
    MAG_UBYTE *friendly_name; /* Pointer to the friendly name stored within the device */
    MAG_ULONG start_index;
    SYSTEMSTRING_Handle object_id;
    MAG_ULONG total_count;
    MAG_ULONG num_returned;
    MAG_ULONG requested_count;
    PARAMBAG_PARAMETER_BAG browse_pbag;
    SYSTEMUTIL_DLIST_List_t browse_list; /* pointer back to the list of which this item is a part of */
    NAV_SEARCH_SORT_CRITERIA *search_sort_criteria;
    NAV_SEARCH_REQD_FILTERS *filter_criteria;
    NAV_SEARCH_SEARCH_CRITERIA *search_criteria;
    MAG_AGGREGATE_INFO *aggregate_info;
}UPNP_DEVICE_BROWSE_ENTITY;

void initBrowseItem(UPNP_DEVICE_BROWSE_ENTITY *list_to_initialize);
void freeBrowseItem(UPNP_DEVICE_BROWSE_ENTITY *item_to_initialize);

MAG_ULONG GetMaxDirectoryDepthOfDevice(void);

MAG_STATUS CreateBrowseList(SYSTEMUTIL_DLIST_List_t *browse_list);
MAG_STATUS DestroyBrowseList(SYSTEMUTIL_DLIST_List_t browse_list);

MAG_STATUS AddFrontUpnpBrowsableItemToDlist(SYSTEMUTIL_DLIST_List_t *browse_list,UPNP_DEVICE_BROWSE_ENTITY *item_to_insert);
MAG_STATUS AddToBackUpnpBrowsableItemToDlist(SYSTEMUTIL_DLIST_List_t *browse_list,UPNP_DEVICE_BROWSE_ENTITY *item_to_insert);

MAG_STATUS AggregatorMGRGetCountInList(SYSTEMUTIL_DLIST_List_t *browse_list, MAG_ULONG *count);
MAG_STATUS RemoveFirstItemFromBrowseList(SYSTEMUTIL_DLIST_List_t list);
void *RetreiveFirstBrowsableItem(SYSTEMUTIL_DLIST_List_t browse_list);

#ifdef __cplusplus
};
#endif

#endif/*__AGGREGATOR_UPNP_DEVICE_BROWSE_LIST__H*/

