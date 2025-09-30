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
#include "asm_section.h"
#include "asmlib_session.h"
#include "asm_mpl_session.h"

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
SYSTEM_STATUS ASM_SECTION_HandleSection(const ASM_SECTION_DATA* pAsmSectionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_SESSION_EVENT_TYPE eAsmEventType = ASM_SESSION_EVENT_TYPE_UNDEF;
	uint32_t nSfmSectionLength = 0U;
	uint8_t *pSfmSectionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_SECTION_HandleSection");
	ASM_LOG_FN_ENTRY();

	if(SYSTEM_STATUS_IS_OK(pAsmSectionData->m_nStatus))
	{
		status = ASM_MPL_Session_GetSectionType((ASM_COMMON_SESSION_HANDLE)(pAsmSectionData->m_nUserTag), 
			pAsmSectionData->m_hRequest, &eAsmEventType);
		ASM_ERR_OK_GO(status);
		ASM_ERR_CHECK_RAISE(eAsmEventType != ASM_SESSION_EVENT_TYPE_UNDEF, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

		status = SFM_API_MPEG_GetSection(pAsmSectionData->m_hSection, &nSfmSectionLength, &pSfmSectionData);
		ASM_ERR_OK_GO(status);
		ASM_ERR_CHECK_RAISE(pSfmSectionData != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

		status=ASMLIB_SESSION_ProcessSectionData((ASM_COMMON_SESSION_HANDLE)(pAsmSectionData->m_nUserTag),
			eAsmEventType, pSfmSectionData, nSfmSectionLength);
		ASM_ERR_OK_GO(status);

		status = SFM_API_MPEG_DeleteSection(pAsmSectionData->m_hSection);
		/* we do not want to call the SFM_API_MPEG_DeleteSection again if it is failed, so in any case change the handle to invalid one */
		ASM_ERR_OK_GO(status);
		
		ASM_LOG_MIL_3("Section recieved. hSession=%d, eAsmEventType=%d, status = 0x%x", (ASM_COMMON_SESSION_HANDLE)(pAsmSectionData->m_nUserTag), eAsmEventType, status);
	}
	/* else  - currently there is nothing planned for not OK status */


ASM_EXIT_POINT

	if((!SYSTEM_STATUS_IS_OK(status))&&(pAsmSectionData->m_hSection != SFM_API_SECTION_HANDLE_INVALID))
	{
		(void)SFM_API_MPEG_DeleteSection(pAsmSectionData->m_hSection);
	}

	ASM_LOG_FN_EXIT(status);
	return status;
}

