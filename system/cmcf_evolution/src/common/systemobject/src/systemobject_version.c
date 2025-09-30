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

#define SYSTEMOBJECT_BUILD_MODE ":UNKNOWN"

#ifdef RELEASE
#undef  SYSTEMOBJECT_BUILD_MODE
#define SYSTEMOBJECT_BUILD_MODE ":RELEASE"
#endif

#ifdef RELEASE_DBG
#undef  SYSTEMOBJECT_BUILD_MODE
#define SYSTEMOBJECT_BUILD_MODE ":RELEASE_DBG"
#endif

#ifdef DEBUG
#undef  SYSTEMOBJECT_BUILD_MODE
#define SYSTEMOBJECT_BUILD_MODE ":DEBUG"
#endif


/* THIS FILE IS AUTO-GENERATED - please do not modify or check-in */

#include "system_common.h"
#include "systemobject.h"

#define SYSTEMOBJECT_VERSION_STR "@(#)UNKNOWN" SYSTEMOBJECT_BUILD_MODE

#define SYSTEMOBJECT_COMPONENT_NAME "SYSTEMOBJECT"

#define SYSTEMOBJECT_VERSION_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMOBJECT_COMP_ID, 0, SEVERITY_NONE, 0)
#define SYSTEMOBJECT_VERSION_STATUS_ERROR  SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMOBJECT_COMP_ID, 0, SEVERITY_SEVERE, 1)

/** @link SYSTEMOBJECT_GetVersionString SYSTEMOBJECT_GetVersionString @endlink */
SYSTEM_STATUS SYSTEMOBJECT_GetVersionString(char *pStaticVersionString)
{
    SYSTEM_STATUS l_status = SYSTEMOBJECT_VERSION_STATUS_ERROR;

    if (pStaticVersionString)
    {
        CREATE_VERSION_STRING(SYSTEMOBJECT_COMPONENT_NAME, __DATE__, SYSTEMOBJECT_VERSION_STR + 4, pStaticVersionString);
        l_status = SYSTEMOBJECT_VERSION_STATUS_OK;
    }

    return l_status;
}


/* no other functions or defines shall be included in this file */

