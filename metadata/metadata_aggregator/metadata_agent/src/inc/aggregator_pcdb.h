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

#ifndef _AGGREGATOR_PCDB_H
#define _AGGREGATOR_PCDB_H

#include "pcdbif.h"
#include "aggregator_pcdb_device.h"

#ifdef __cplusplus
extern "C"{
#endif

typedef struct
{
    PCDB_SESSION_HANDLE session_handle;
    PCDB_SEARCH_STATUS search_status;
    MAG_ULONG num_results;
    PCDB_CLIENT_USER_DATA user_data;
}MAG_PAYLOAD_SEARCH_STATUS;

void initPCDBCallbacks(AGGR_PCDB_DEVICE *device);
MAG_STATUS StartLocalAggregation(AGGR_PCDB_DEVICE *device);
MAG_STATUS ContinueLocalAggregation(AGGR_PCDB_DEVICE *device);
MAG_STATUS FreePCDBSessionInfo(AGGR_PCDB_DEVICE *device);

#ifdef __cplusplus
};
#endif
#endif

