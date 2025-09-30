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


#include "system_common.h"
#include "pppd.h"

#define PPPD_VERSION_STR "PPPD_PPPD_MAIN_F20.0.11"

#define PPPD_COMPONENT_NAME "PPPD"

#define PPPD_VERSION_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(PPPD_COMP_ID, 0, SEVERITY_NONE, 0)

/** @link PPPD_GetVersionString PPPD_GetVersionString @endlink */
SYSTEM_STATUS PPPD_GetVersionString(char *pStaticVersionString)
{
    CREATE_VERSION_STRING(PPPD_COMPONENT_NAME, __DATE__, PPPD_VERSION_STR, pStaticVersionString);
    return PPPD_VERSION_STATUS_OK;
}


/* no other functions or defines shall be included in this file */

