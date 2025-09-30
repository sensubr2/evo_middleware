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

#ifndef SYSTEM_MODULE_HELPER__
#define SYSTEM_MODULE_HELPER__

#include "aggregator_memory_helper.h"
#include "aggregator_context_helper.h"
#include "aggregator_system_config_helper.h"
#include "systemutil_dlist.h"
#include "systemstring.h"
#include "systemitc_api.h"

#ifdef __cplusplus
extern "C" {
#endif

MAG_STATUS Mag_InitSystemModules(void);

#ifdef __cplusplus
};
#endif /*__cplusplus*/

#endif

