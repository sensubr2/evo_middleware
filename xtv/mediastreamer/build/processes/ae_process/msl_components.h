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

#include "aem.h"
#include "atg.h"
#include "cappres_common.h"
#include "cmdc.h"
#include "gfx.h"
#include "guide.h"
#include "guide_api_session.h"
#include "search_api.h"
#include "ofs.h"
#include "oig_common.h"
#include "player_common.h"
#include "planner_common.h"
#ifndef NO_WP2489
#include "spc.h"
#else /* !NO_WP2489 */
#include "spc_common.h"
#endif /* !NO_WP2489 */
#include "sysinit_common.h"
#include "rtsp_common.h"
#include "msl_app_ca.h"

/* Support legacy profiling */
#ifdef MSCQ856970_ENABLE_SEARCH_COMPONENT
#define FUSION_GLOBAL_SEARCH_SUPPORTED
#endif /* MSCQ856970_ENABLE_SEARCH_COMPONENT */

ComponentStruct projectLevelComponentList[] = {
	{(uint8_t *) "AEM", AEM_GetVersionString, AEM_RunLevelRequest}
	,
	{(uint8_t *) "CMDC", CMDC_GetVersionString, NULL}
	,
	{(uint8_t *) "RTSP", RTSP_GetVersionString, NULL}
	,
	{(uint8_t *) "GFX", NULL, GFX_RunLevelRequest}
	,
	{(uint8_t *) "GUIDE", GUIDE_GetVersionString, GUIDE_RunLevelRequest}
	,
	{(uint8_t *) "OFS", OFS_GetVersionString, OFS_RunLevelRequest}
	,
#ifdef FUSION_GLOBAL_SEARCH_SUPPORTED
	{(uint8_t *) "SEARCH", SEARCH_GetVersionString, SEARCH_RunLevelRequest}
	,
#endif
	{(uint8_t *) "PLANNER", PLANNER_GetVersionString, PLANNER_RunLevelRequest}
	,
	{(uint8_t *) "PLAYER", PLAYER_GetVersionString, PLAYER_RunLevelRequest}
	,
	{(uint8_t *) "ATG", ATG_GetVersionString, ATG_RunLevelRequest}
	,
	{(uint8_t *) "CAPPRES", CAPPRES_GetVersionString, NULL}
	,
	{(uint8_t *) "SPC", SPC_GetVersionString, NULL}
	,
	{(uint8_t *) "OIGC", OIGC_GetVersionString, NULL}
	,
	{(uint8_t *) "MSL_APP_CA", NULL, MSL_APP_CA_RunLevelRequest}
};

#define NUM_PROJECT_COMPONENTS (sizeof(projectLevelComponentList)/sizeof(projectLevelComponentList[0]))

ComponentStruct applicationLevelComponentList[] = {
};

#define NUM_APPLICATION_COMPONENTS (sizeof(applicationLevelComponentList)/sizeof(applicationLevelComponentList[0]))
