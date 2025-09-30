/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "asm_debug.h"
#include "asm_common_internal.h"
#include "asmlib.h"
#include "asmlib_session.h"
#include "asm_index.h"
#include "asm_mpl_session.h"
#include "asmlib_mpl_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASM_INDEX_HandleIndex(const ASM_INDEX_DATA* pAsmIndexData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("ASM_INDEX_HandleIndex");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE((pAsmIndexData!=NULL),status,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

		status=ASMLIB_SESSION_ProcessIndexData(pAsmIndexData->hSession, 
			(ASM_INDEX_EVENT_TYPE)pAsmIndexData->eEventType,
		pAsmIndexData->nIndexTimeOffset,
		pAsmIndexData->nPacketNumber);
		ASM_ERR_OK_GO(status);
	
	ASM_EXIT_POINT
		
	ASM_LOG_FN_EXIT(status);
	return status;
}

