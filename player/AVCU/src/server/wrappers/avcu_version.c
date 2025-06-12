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


#include "avcu.h"

#define AVCU_VERSION_STR "F45.6.REL"

#define AVCU_COMPONENT_NAME "AVCU"

#define AVCU_VERSION_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(AVCU_COMP_ID, 0, SEVERITY_NONE, 0)

/** @link AVCU_GetVersionString AVCU_GetVersionString @endlink */
SYSTEM_STATUS AVCU_GetVersionString(char *pStaticVersionString)
{
    CREATE_VERSION_STRING(AVCU_COMPONENT_NAME, __DATE__, AVCU_VERSION_STR, pStaticVersionString);
    return AVCU_VERSION_STATUS_OK;
}


/* no other functions or defines shall be included in this file */

