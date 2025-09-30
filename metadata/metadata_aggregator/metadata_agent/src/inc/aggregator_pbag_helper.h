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
#ifndef AGGREGATOR_PBAG_HELPER_H__
#define AGGREGATOR_PBAG_HELPER_H__

#include "parambagtypes.h"
#include "parambagapi.h"
#include "magtype.h"

#ifdef __cplusplus
extern "C" {
#endif

MAG_STATUS createBrowseSessionPBAG(void);
MAG_STATUS createSearchSessionPBAG(void);
MAG_STATUS getBrowseSessionPBAG(PARAMBAG_PARAMETER_BAG *param_bag);
PARAMBAG_PARAMETER_BAG getBrowsePbagAsRet(void);
PARAMBAG_PARAMETER_BAG getSearchPbagAsRet(void);
PARAMBAG_PARAMETER_BAG createPbagForBrowse(MAG_UBYTE *device_udn);
PARAMBAG_PARAMETER_BAG createPbagForSearch(UPNP_DEVICE_BROWSE_ENTITY *browse_item);
void ApplyDefaultSearchCriteria(UPNP_DEVICE_BROWSE_ENTITY *browse_item);
void ApplySearchCriteriaForLocatorEvent(
                UPNP_DEVICE_BROWSE_ENTITY   *browse_item,
                MAG_STRING_DATA             locator_event);

#ifdef __cplusplus
};
#endif

#endif

