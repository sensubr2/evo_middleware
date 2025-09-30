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

/*
 This file is intended to be automated later, but for the moment
 one line needs to be modified to match a the version of the component
*/

/* ANSI includes */
#include <stdio.h>
#include <stdint.h>

/* General includes */
#include "type.h"
#include "apitype.h"
#include "system_common.h"
#include "systemconfig.h"

/* the next line needs to be changed to the relevant baseline that will be made */
#define SYSTEMCONFIG_VERSION_STR "SYSTEMCONFIG_0.0.REL"

#define SYSTEMCONFIG_COMPONENT_NAME "SYSTEMCONFIG"

#define SYSTEMCONFIG_VERSION_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMCONFIG_COMP_ID, 0, SEVERITY_NONE, 0)

/** @link SYSTEMCONFIG_GetVersionString SYSTEMCONFIG_GetVersionString @endlink */
SYSTEM_STATUS SYSTEMCONFIG_GetVersionString(char *pStaticVersionString)
{
    CREATE_VERSION_STRING(SYSTEMCONFIG_COMPONENT_NAME, __DATE__, SYSTEMCONFIG_VERSION_STR, pStaticVersionString);
    return SYSTEMCONFIG_VERSION_STATUS_OK;
}


/* no other functions or defines shall be included in this file */

