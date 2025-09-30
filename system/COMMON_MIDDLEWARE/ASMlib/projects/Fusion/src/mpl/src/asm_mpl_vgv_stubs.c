/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "asm_debug.h"
#include "asm_mpl_internal.h"
#include "asm_mpl_vgv.h"
#include "asmlib_mpl_api.h"
#include "asm_common_internal.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID

static bool AsmMplVgvInitialized = false;

static ASMLIB_SUBSCRIPTION_STATUS AsmMplVgvSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

SYSTEM_STATUS ASM_MPL_VGV_Init(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_Init");

	if(AsmMplVgvInitialized == false)
	{
		AsmMplVgvSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

		AsmMplVgvInitialized = true;
	}

	return status;
}

SYSTEM_STATUS ASM_MPL_VGV_Term(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_Term");

	if(AsmMplVgvInitialized == true)
	{
		AsmMplVgvInitialized = false;
	}

	return status;
}

SYSTEM_STATUS ASMLIB_MPL_GetCurrentSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_GetCurrentSubscriptionStatus");

	if(peSubscriptionStatus == NULL)
	{
		status = ASM_COMMON_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);
	
	*peSubscriptionStatus = AsmMplVgvSubscriptionStatus;

ASM_EXIT_POINT
	return status;
}

SYSTEM_STATUS ASM_MPL_VGV_ReceiveMessage(ASM_EVENT_TYPE eEventType, 
										 const uint32_t* payload, 
										 uint32_t payload_size)
{
	return ASM_COMMON_SESSION_STATUS_OK;
}

