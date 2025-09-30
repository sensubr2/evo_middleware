/*
    Copyright (c) NDS Limited 2005-2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/



#ifndef ASM_COMMON_INTERNAL_H_
#define ASM_COMMON_INTERNAL_H_

#include "system_common.h"
#include "systemutil_thread.h"

/** @brief Common APIs and definitions */

/** @brief Defines the configuration filename */
#define ASM_CONFIG_FILENAME           ("asm.cfg")
#define SYSTEMCOMMON_CONFIG_FILE	  "systemcommon.cfg"

#define FUSION_DYNAMIC_TSA_SECTION		"FUSION_DYNAMIC_TSA"
#define FUSION_DYNAMIC_TSA_B2B_DISABLED "FUSION_DYNAMIC_TSA_B2B_DISABLED"


#define ASM_BYTES_IN_KB (1024u)

#define ASM_POSIX_ERROR             ((int)-1)       /*!< @brief ASM posix error */
#define ASM_POSIX_OK                ((int)0)        /*!< @brief ASM posix OK */

/* General definitions */
typedef enum ASM_RUN_LEVEL_REQUEST_Tag
{
	ASM_RUN_LEVEL_REQUEST_Undef = 0,
	ASM_RUN_LEVEL_REQUEST_Initialise,
	ASM_RUN_LEVEL_REQUEST_Prepare,
	ASM_RUN_LEVEL_REQUEST_Active,
	ASM_RUN_LEVEL_REQUEST_PVR,
	ASM_RUN_LEVEL_REQUEST_LOWPOWER,
	ASM_RUN_LEVEL_REQUEST_Standby,
	ASM_RUN_LEVEL_REQUEST_Shutdown,
	ASM_RUN_LEVEL_REQUEST_The_End, /* terminate ASM thread */
	ASM_RUN_LEVEL_REQUEST_LastValue
} ASM_RUN_LEVEL_REQUEST;

SYSTEM_STATUS ASM_GetContext(SYSTEMUTIL_CTX_Context* pContext);

#endif  /* ASM_COMMON_INTERNAL_H_ */



