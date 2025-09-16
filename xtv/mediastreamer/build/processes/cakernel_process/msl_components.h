/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <sysinit_api.h>

#include "system_common.h"
#include "diag_log.h"
#if FUSION_CA_NAGRA_SUPPORTED
#include "nck.h"
#include "ca_kernel.h"
#endif
#if (FUSION_CA_VIDEOGUARD_SUPPORTED || FUSION_CA_CONAX_SUPPORTED || FUSION_DRM_SUPPORTED)
#include "vgv.h"
#endif
#include "system_common.h"
#include "msl_labrat_ca.h"

ComponentStruct projectLevelComponentList[] = {
#if (FUSION_DRM_SUPPORTED)
	{(uint8_t *) "NDS_DRM", VGV_GetVersionString, VGV_RunLevelRequest}
	,
#endif
#if (FUSION_CA_VIDEOGUARD_SUPPORTED || FUSION_CA_CONAX_SUPPORTED || FUSION_DRM_SUPPORTED)
	{(uint8_t *) "NDS_CA_KERNEL", VGV_GetVersionString, VGV_RunLevelRequest}
	,
#endif
#if (FUSION_CA_NAGRA_SUPPORTED)
	{(uint8_t *) "NAGRA_CA_KERNEL", CA_KERNEL_GetVersionString, NCK_RunLevelRequest}
	,
#endif
	{(uint8_t *) "MSL_LABRAT_CA", NULL, MSL_LABRAT_CA_RunLevelRequest}
	,
};

#define NUM_PROJECT_COMPONENTS (sizeof(projectLevelComponentList)/sizeof(projectLevelComponentList[0]))

ComponentStruct applicationLevelComponentList[] = {
};

#define NUM_APPLICATION_COMPONENTS (sizeof(applicationLevelComponentList)/sizeof(applicationLevelComponentList[0]))
