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

#include "ipc_common.h"
#include "systemutil.h"
#include "systemlocator.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemtime.h"
#include "systemobject.h"
#include "dhcp.h"
#include "ncm.h"
#include "msl_cunit_scd.h"

/* This profile requires PPPD and MODEM components, but these do not build for STBS02 and are difficult to
   fix because they are delivered from 3rd party suppliers.  Because of this some STBS trickery is required
   to switch in the mock when we are building this profile for the STBS. */

#ifndef DMS_FORCE_MODEM_MOCK_FOR_STBS
#ifdef CALLBACK_PSTN
#include "modem_common.h"
#endif
#endif

#include "pppd_common.h"

ComponentStruct projectLevelComponentList[] = {
	{(uint8_t *) "DHCP", DHCP_GetVersionString, DHCP_RunLevelRequest}
	,
	{(uint8_t *) "NCM", NCM_GetVersionString, NCM_RunLevelRequest}
	,
	{(uint8_t *) "IPC", IPC_GetVersionString, NULL}
	,
	{(uint8_t *) "SYSINIT", SYSINIT_GetVersionString, NULL}
	,
	{(uint8_t *) "SYSTEMUTIL", SYSTEMUTIL_GetVersionString, NULL}
	,
	{(uint8_t *) "SYSTEMLOCATOR", SYSTEMLOCATOR_GetVersionString, NULL}
	,
	{(uint8_t *) "SYSTEMCONFIG", SYSTEMCONFIG_GetVersionString, NULL}
	,
	{(uint8_t *) "SYSTEMSTRING", SYSTEMSTRING_GetVersionString, NULL}
	,
	{(uint8_t *) "SYSTEMLANG", SYSTEMLANG_GetVersionString, NULL}
	,
	{(uint8_t *) "SYSTEMTIME", SYSTEMTIME_GetVersionString, NULL}
	,
	{(uint8_t *) "SYSTEMOBJECT", SYSTEMOBJECT_GetVersionString, NULL}
	,
#ifndef DMS_FORCE_MODEM_MOCK_FOR_STBS
#ifdef CALLBACK_PSTN
	{(uint8_t *) "MM", MODEM_GetVersionString, MODEM_RunLevelRequest}
	,
#endif
#endif
	{(uint8_t *) "PPPD", PPPD_GetVersionString, PPPD_RunLevelRequest}
	,
	{(uint8_t *) "MSL_CUNIT_SCD", NULL, MSL_CUNIT_SCD_RunLevelRequest}
	,

};

#define NUM_PROJECT_COMPONENTS (sizeof(projectLevelComponentList)/sizeof(projectLevelComponentList[0]))

ComponentStruct applicationLevelComponentList[] = {
};

#define NUM_APPLICATION_COMPONENTS (sizeof(applicationLevelComponentList)/sizeof(applicationLevelComponentList[0]))
