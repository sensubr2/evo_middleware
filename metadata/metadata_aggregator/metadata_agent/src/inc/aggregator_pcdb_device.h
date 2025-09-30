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
#ifndef _AGGREGATOR_PCDB_DEVICE_H
#define _AGGREGATOR_PCDB_DEVICE_H

#include <string.h>
#include "magtype.h"
#include "pcdbif.h"
#include "aggregator_device_mgr.h"
#include "aggregator_pcdb_data_util.h"

#ifdef __cplusplus
extern "C"{
#endif

typedef struct _aggr_pcdb_device
{
    PCDB_CLIENT client_info;
    PCDB_CLIENT_HANDLE client_handle;
    PCDB_DATA_RESPONSE response_info;
}AGGR_PCDB_DEVICE;

MAG_STATUS Mag_InitAggrPCDBDevice(void);
MAG_STATUS TermPCDBDevice(void);
AGGR_PCDB_DEVICE *GetPCDBDeviceData(void);

#ifdef __cplusplus
};
#endif

#endif

