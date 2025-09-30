/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#define SYSTEMITC_BUILD_MODE ":UNKNOWN"

#ifdef RELEASE
#undef  SYSTEMITC_BUILD_MODE
#define SYSTEMITC_BUILD_MODE ":RELEASE"
#endif

#ifdef RELEASE_DBG
#undef  SYSTEMITC_BUILD_MODE
#define SYSTEMITC_BUILD_MODE ":RELEASE_DBG"
#endif

#ifdef DEBUG
#undef  SYSTEMITC_BUILD_MODE
#define SYSTEMITC_BUILD_MODE ":DEBUG"
#endif


/* THIS FILE IS AUTO-GENERATED - please do not modify or check-in */

#include "system_common.h"
#include "systemitc_common.h"

#define SYSTEMITC_VERSION_STR "@(#)SYSTEMITC_F19.1.REL_SYSTEMITC_MAIN_Int" SYSTEMITC_BUILD_MODE

#define SYSTEMITC_COMPONENT_NAME "SYSTEMITC"

#define SYSTEMITC_VERSION_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMITC_COMP_ID, 0, SEVERITY_NONE, 0)

/** @link SYSTEMITC_GetVersionString SYSTEMITC_GetVersionString @endlink */
SYSTEM_STATUS SYSTEMITC_GetVersionString(char *pStaticVersionString)
{
	CREATE_VERSION_STRING(SYSTEMITC_COMPONENT_NAME, __DATE__, SYSTEMITC_VERSION_STR + 4, pStaticVersionString);
	return SYSTEMITC_VERSION_STATUS_OK;
}


/* no other functions or defines shall be included in this file */

