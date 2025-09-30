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


#include "system_common.h"
#include "diag_log.h"

/* the next line needs to be changed to the relevant baseline that will be made */
#define IPC_SHARED_VERSION_STR "IPC_SHARED_F47.1.REL_IPC_MAIN_Int"

#define IPC_SHARED_COMPONENT_NAME "IPC_Shared"

#define IPC_SHARED_VERSION_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, 0, SEVERITY_NONE, 0)

/* For fixing Warning Type - [-Wmissing-prototypes] */
SYSTEM_STATUS IPC_Shared_GetVersionString(char *pStaticVersionString);

/** @link IPC_GetVersionString IPC_GetVersionString @endlink */
SYSTEM_STATUS IPC_Shared_GetVersionString(char *pStaticVersionString)
{
    CREATE_VERSION_STRING(IPC_SHARED_COMPONENT_NAME, __DATE__, IPC_SHARED_VERSION_STR, pStaticVersionString);
    return IPC_SHARED_VERSION_STATUS_OK;
}


/* no other functions or defines shall be included in this file */

