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

#define HTTPSERVER_BUILD_MODE ":UNKNOWN"

#ifdef RELEASE
#undef  HTTPSERVER_BUILD_MODE
#define HTTPSERVER_BUILD_MODE ":RELEASE"
#endif

#ifdef RELEASE_DBG
#undef  HTTPSERVER_BUILD_MODE
#define HTTPSERVER_BUILD_MODE ":RELEASE_DBG"
#endif

#ifdef DEBUG
#undef  HTTPSERVER_BUILD_MODE
#define HTTPSERVER_BUILD_MODE ":DEBUG"
#endif


/* THIS FILE IS AUTO-GENERATED - please do not modify or check-in */

#include "system_common.h"
#include "httpserver.h"

#define HTTPSERVER_VERSION_STR "@(#)UNKNOWN" HTTPSERVER_BUILD_MODE

#define HTTPSERVER_COMPONENT_NAME "HTTPSERVER"

#define HTTPSERVER_VERSION_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, 0, SEVERITY_NONE, 0)
#define HTTPSERVER_VERSION_STATUS_ERROR  SYSTEM_MAKE_COMPONENT_STATUS(HTTPSERVER_COMP_ID, 0, SEVERITY_SEVERE, 1)

/** @link HTTPSERVER_GetVersionString HTTPSERVER_GetVersionString @endlink */
SYSTEM_STATUS HTTPSERVER_GetVersionString(char *pStaticVersionString)
{
    SYSTEM_STATUS l_status = HTTPSERVER_VERSION_STATUS_ERROR;

    if (pStaticVersionString)
    {
        CREATE_VERSION_STRING(HTTPSERVER_COMPONENT_NAME, __DATE__, HTTPSERVER_VERSION_STR + 4, pStaticVersionString);
        l_status = HTTPSERVER_VERSION_STATUS_OK;
    }

    return l_status;
}


/* no other functions or defines shall be included in this file */

