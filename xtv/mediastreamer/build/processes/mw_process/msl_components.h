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

#include "system_common.h"
#include "bem.h"
#include "camm.h"
#include "capproc.h"
#include "cmdc.h"
#include "ctm.h"
#include "dlm.h"
#include "fdm_sysinit.h"
#include "fem.h"
#include "mcm.h"
#include "mpm.h"
#include "msm.h"
#include "pcat.h"
#include "pdm_common.h"
#include "prefs_comp.h"
#include "psched.h"
#include "rnc.h"
#ifndef HOME_NETWORK_PLANNER_CLIENT
#if defined (FUSION_CA_VIDEOGUARD_SUPPORTED) || defined (FUSION_DRM_SUPPORTED)
#include "rembook.h"
#endif
#endif
#include "rmf.h"
#ifndef HOME_NETWORK_PLANNER_CLIENT
#include "sbm.h"
#endif
#include "sfm_comp.h"
#include "sim.h"
#include "spm.h"
#include "srm.h"
#include "sdm.h"
#include "ssm.h"
#include "ssm_common.h"
#include "ssm.h"
#include "sysinit_common.h"
#include "vrm.h"
#include "fdm.h"
#include "zlib_version.h"
#include "dbengine.h"
#include "mdm.h"
#include "systemalarm.h"
#include "systemitc_common.h"
#include "http_common.h"
#include "diag_log.h"
#include "uam.h"
#include "httpserver.h"
#ifndef NO_WP2489
#include "spc.h"
#else /* !NO_WP2489 */
#include "spc_common.h"
#endif /* !NO_WP2489 */
#include "sdpc.h"

#ifdef WLM_SUPPORTED
#include "wlm.h"
#endif
#ifdef CAROUSEL_OTV
#include "fdm_svr_optv_init.h"
#else
#include "fdm_svr_dsmcc_init.h"
#endif
#ifdef IP_SECURE_SOCKETS
#include "ssl_common.h"
#endif
#ifdef FUSION_HOME_NETWORK_SUPPORTED
#include "scm.h"
#endif
#ifdef FUSION_PANORAMA_SUPPORTED
#include "panorama_agent.h"
#endif
#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
#include "asm.h"
#include "atm.h"
#endif
#ifdef FILLDISK
#include "filldisk.h"
#endif
#include "dms_stubs.h"
#include "msl_srv.h"
#include "msl_tests_mw.h"
#include "msl_srv_mw.h"

ComponentStruct projectLevelComponentList[] = {
	{(uint8_t *) "BEM", BEM_GetVersionString, BEM_RunLevelRequest}
	,
	{(uint8_t *) "SPC", SPC_GetVersionString, SPC_RunLevelRequest}
	,
	{(uint8_t *) "CAMM_SERVER", CAMM_GetVersionString, CAMM_RunLevelRequest}
	,
	{(uint8_t *) "CAPPROC", CAPPROC_GetVersionString, CAPPROC_RunLevelRequest}
	,
	{(uint8_t *) "CMDC", CMDC_GetVersionString, NULL}
	,
	{(uint8_t *) "CTM", CTM_GetVersionString, CTM_RunLevelRequest}
	,
	{(uint8_t *) "DLM_SERVER", DLM_GetVersionString, DLM_RunLevelRequest}
	,
	{(uint8_t *) "FDM", FDM_GetVersionString, FDM_RunLevelRequest}
	,
	{(uint8_t *) "UAM", UAM_GetVersionString, UAM_RunLevelRequest}
	,
	{(uint8_t *) "FEM", FEM_GetVersionString, FEM_RunLevelRequest}
	,
	{(uint8_t *) "MCM", MCM_GetVersionString, MCM_RunLevelRequest}
	,
	{(uint8_t *) "MPM", MPM_GetVersionString, MPM_RunLevelRequest}
	,
	{(uint8_t *) "MSM", MSM_GetVersionString, MSM_RunLevelRequest}
	,
	{(uint8_t *) "PCAT", PCAT_GetVersionString, PCAT_RunLevelRequest}
	,
	{(uint8_t *) "PDM", PDM_GetVersionString, PDM_RunLevelRequest}
	,
	{(uint8_t *) "PREFS", PREFS_GetVersionString, PREFS_RunLevelRequest}
	,
	{(uint8_t *) "PSCHED", PSCHED_GetVersionString, PSCHED_RunLevelRequest}
	,
#ifdef FILLDISK
	{(uint8_t *) "FILLDISK", FILLDISK_GetVersionString, FILLDISK_RunLevelRequest}
	,
#endif
	{(uint8_t *) "RMF", RMF_GetVersionString, RMF_RunLevelRequest}
	,
#ifndef HOME_NETWORK_PLANNER_CLIENT
	{(uint8_t *) "SBM", SBM_GetVersionString, SBM_RunLevelRequest}
	,
#endif
	{(uint8_t *) "RNC", RNC_GetVersionString, RNC_RunLevelRequest}
	,
#if defined (HOME_NETWORK_PLANNER_SERVER)|| defined (HOME_NETWORK_GUIDE_SERVER)
	{(uint8_t *) "SCM", SCM_GetVersionString, SCM_RunLevelRequest}
	,
#endif
	{(uint8_t *) "SFM", SFM_GetVersionString, SFM_RunLevelRequest}
	,
	{(uint8_t *) "SIM", SIM_GetVersionString, SIM_RunLevelRequest}
	,
	{(uint8_t *) "SPM_SERVER", SPM_GetVersionString, SPM_RunLevelRequest}
	,
	{(uint8_t *) "SRM", SRM_GetVersionString, SRM_RunLevelRequest}
	,
	{(uint8_t *) "SSM", SSM_GetVersionString, SSM_RunLevelRequest}
	,
	{(uint8_t *) "VRM_SRV", VRM_GetVersionString, VRM_RunLevelRequest}
	,
	{(uint8_t *) "SDM", SDM_GetVersionString, SDM_RunLevelRequest}
	,
#ifndef HOME_NETWORK_PLANNER_CLIENT
#if defined (FUSION_CA_VIDEOGUARD_SUPPORTED) || defined (FUSION_DRM_SUPPORTED)
	{(uint8_t *) "REMBOOK", REMBOOK_GetVersionString, REMBOOK_RunLevelRequest}
	,
#endif
#endif
#ifdef WLM_SUPPORTED
	{(uint8_t *) "WLM", WLM_GetVersionString, WLM_RunLevelRequest}
	,
#endif
	{(uint8_t *) "DIAG", DIAG_GetVersionString, NULL}
	,
	{(uint8_t *) "ZLIB", ZLIB_GetVersionString, NULL}
	,
	{(uint8_t *) "DBENGINE", DBENGINE_GetVersionString, NULL}
	,
	{(uint8_t *) "MEMMAN", MEMMAN_GetVersionString, NULL}
	,
	{(uint8_t *) "MDM", MDM_GetVersionString, NULL}
	,
	{(uint8_t *) "SYSTEMALARM", SYSTEMALARM_GetVersionString, NULL}
	,
#ifdef IP_SECURE_SOCKETS
	{(uint8_t *) "SSL", SSL_GetVersionString, NULL}
	,
#endif
#ifdef FUSION_PANORAMA_SUPPORTED
	{(uint8_t *) "PANORAMA_AGENT", PANORAMA_AGENT_GetVersionString, PANORAMA_AGENT_RunLevelRequest}
	,
#endif
#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
	{(uint8_t *) "ASM", ASM_GetVersionString, ASM_RunLevelRequest}
	,
	{(uint8_t *) "ATM", ATM_GetVersionString, ATM_RunLevelRequest}
	,
#endif
	{(uint8_t *) "SYSTEMITC", SYSTEMITC_GetVersionString, NULL}
	,
	{(uint8_t *) "HTTP", HTTP_GetVersionString, NULL}
	,
	{(uint8_t *) "HTTPSERVER", HTTPSERVER_GetVersionString, NULL}
	,
	{(uint8_t *) "SDPC", SDPC_GetVersionString, SDPC_RunLevelRequest}
	,
	{(uint8_t *) "DMS_STUBS", NULL, DMS_STUBS_RunLevelRequest}
	,
	{(uint8_t *) "MSL_TESTS_MW", NULL, MSL_TESTS_MW_RunLevelRequest}
	,
	{(uint8_t *) "MSL_SRV", NULL, MSL_SRV_RunLevelRequest}
	,
};

#define NUM_PROJECT_COMPONENTS (sizeof(projectLevelComponentList)/sizeof(projectLevelComponentList[0]))

ComponentStruct applicationLevelComponentList[] = {
};

#define NUM_APPLICATION_COMPONENTS (sizeof(applicationLevelComponentList)/sizeof(applicationLevelComponentList[0]))
