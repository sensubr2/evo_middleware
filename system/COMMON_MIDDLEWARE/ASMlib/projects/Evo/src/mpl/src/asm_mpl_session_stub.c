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
#include "asm_event.h"
#include "asm_mpl_session.h"
#include "asmlib_mpl_api.h"
#include "asm_mpl_internal.h"
#include "asm_mpl_fsm.h"
#include "asm_mpl_data_storage.h"
#include "asm_mpl_index.h"
#include "asm_mpl_mfs.h"
#include "asmlib_common.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Init(SYSTEMUTIL_CTX_Context hContext,
								   MEMMAN_API_MemoryPoolHandle* phMemoryPool)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Init)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Term(void)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Term)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagCreate(ASM_TYPES_SESSION_PBAG_HANDLE* phSessionPBag)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_PBagCreate)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetSessionType(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
												 ASM_TYPES_SESSION_TYPE eSessionType)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_PBagSetSessionType)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetSource(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
											SYSTEMLOCATOR_Handle hSourceLocator)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_PBagSetSource)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetPCatEntry(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
											   PCAT_VIEW_OBJECT_ID nPCatObjectID)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_PBagSetPCatEntry)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetShrec(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
										   SYSTEMLOCATOR_Handle hShrecLocator)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_PBagSetShrec)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetRbSource(ASM_TYPES_SESSION_PBAG_HANDLE  hSessionPBag,
											  ASM_COMMON_SESSION_HANDLE	     hRbRecordSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_PBagSetRbSource)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_UpdateLiveSessionSCI(ASM_COMMON_SESSION_HANDLE hSession, SYSTEMOBJECT_HANDLE hSCI)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_UpdateLiveSessionSCI)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetSCISystemObject(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag, SYSTEMOBJECT_HANDLE hSCI)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_PBagSetSCISystemObject)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagDestroy(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_PBagDestroy)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Lock(bool *pbLocked)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Lock)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Unlock)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetSFMSectionData(ASM_SECTION_REQUEST_HANDLE section_handle,
                                                uint32_t *nSfmSectionLength,
                                                uint8_t **pSfmSectionData)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_GetSFMSectionData)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_DeleteSFMSectionData(ASM_SECTION_REQUEST_HANDLE section_handle)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_DeleteSFMSectionData)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Store_Ex(ASM_COMMON_SESSION_HANDLE hSession,
                                       ASM_TYPES_SESSION_PBAG_HANDLE hPBag)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Store_Ex)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Store(ASM_COMMON_SESSION_HANDLE hSession,
									ASM_TYPES_SESSION_PBAG_HANDLE hPBag,
									ASM_SFM_SESSION_SECTION_LISTENER pSectionListener,
									ASM_SFM_SESSION_STATE_LISTENER pStateListener,
									ASM_INDEX_EVENT_CALLBACK pIndexEventListener)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Store)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Attach(ASM_COMMON_SESSION_HANDLE hSession,
									 MCM_MEDIACONN_HANDLE hMediaConnection)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Attach)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Destroy(ASM_COMMON_SESSION_HANDLE hSession,
									  ASM_COMMON_SESSION_COMPLETION_CALLBACK pCallback,
									  void* pUserData)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Destroy)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Find(MCM_MEDIACONN_HANDLE hMediaConnection,
								   ASM_COMMON_SESSION_HANDLE* phSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Find)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_FindMediaConnection(ASM_COMMON_SESSION_HANDLE hSession, MCM_MEDIACONN_HANDLE *phMediaConnection)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_FindMediaConnection)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_FindBySfmHandle(ASM_SFM_SESSION_HANDLE hSfmHandle,
											  ASM_COMMON_SESSION_HANDLE* phSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_FindBySfmHandle)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_GetSharedSessionHandle(ASM_COMMON_SESSION_HANDLE hSession,
													ASMLIB_SHARED_SESSION_HANDLE* phSharedSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_GetSharedSessionHandle)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_GetSharedSessions(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
											   ASM_COMMON_SESSION_HANDLE* phSessions,
											   uint32_t* pnSessionsNumber)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_GetSharedSessions)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_SetMarkedRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession,
														const xint64_t *offset)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_SetMarkedRecordingPosition)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_SetDestroyIsRequested(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_SetDestroyIsRequested)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_CheckSessionDestroyIsRequested(ASM_COMMON_SESSION_HANDLE hSession, bool *isRequested)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_CheckSessionDestroyIsRequested)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_ResetMarkedRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_ResetMarkedRecordingPosition)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_GetMarkedRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession,
														bool		*pIsMarked,
														xint64_t 	*offset)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_GetMarkedRecordingPosition)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_EvaluateRulesData(ASM_COMMON_SESSION_HANDLE hSession,
											   uint8_t * rules_payload,
											   uint32_t payload_length,
											   ATM_COMMON_AD_ENTRY_DATA *ad_array,
											   uint16_t max_array_size,
											   ATM_COMMON_EVAL_RULES_CALLBACK callback,
											   ATM_COMMON_HANDLE *playlist_handle)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_EvaluateRulesData)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_AbortRulesDataEvaluation(ATM_COMMON_HANDLE playlist_handle,
													  bool * is_abort)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_AbortRulesDataEvaluation)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_ReleaseInstance(uint32_t ad_instance_id)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_ReleaseInstance)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_SetServiceLocator(ASM_COMMON_SESSION_HANDLE hSession,
													SYSTEMLOCATOR_Handle service_locator)
{	
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_SESSION_SetServiceLocator)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_ViewingReport( ATM_COMMON_ASSET_TYPE assetType,
									   ASM_COMMON_SESSION_HANDLE hSession,
									   const ATM_COMMON_AD_INFO* pAdInfo,
									   ATM_COMMON_VIEWING_EVENT_TYPE eEventType,
									   const ATM_COMMON_AD_PLAYBACK_INFO* pPlaybackInfo)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_ViewingReport)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}



/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_SessionReport(ASMLIB_SESSION_EVENT_TYPE sessionEventType,
										   ASMLIB_SESSION_TYPE sessionType,
   										   ASM_COMMON_SESSION_HANDLE sessionHandle)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_SessionReport)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_SetExceptionState(ASM_COMMON_SESSION_HANDLE	  hSession,
											   ASMLIB_SESSION_EXCEPTION_TYPE  exception)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_SetExceptionState)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_GetExceptionState(ASM_COMMON_SESSION_HANDLE		hSession,
											   ASMLIB_SESSION_EXCEPTION_TYPE  *pException)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_GetExceptionState)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_ProcessStreamInfo(ASM_COMMON_SESSION_HANDLE		hSession,
												 SYSTEMOBJECT_HANDLE			sysObject,
												 ASMLIB_SESSION_EXCEPTION_TYPE *pExceptionType)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_ProcessStreamInfo)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Prepare(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Prepare)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Run(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Run)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Resume(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Resume)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Suspend(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Suspend)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Stop(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Stop)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Free(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_Free)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetData(ASM_COMMON_SESSION_HANDLE hSession,
									  ASM_MPL_SESSION* pData)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_GetData)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*=======================================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetSourceLocatorFromSession (ASM_COMMON_SESSION_HANDLE hSession, 
									  SYSTEMLOCATOR_Handle* pSourceLocator)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_GetSourceLocatorFromSession)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetSourceLocator(ASM_COMMON_SESSION_HANDLE hSession,
									  SYSTEMLOCATOR_Handle** pSourceLocator)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_GetSourceLocator)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetSectionType(ASM_COMMON_SESSION_HANDLE hSession,
											 ASM_SECTION_REQUEST_HANDLE hRequest,
											 ASM_SESSION_EVENT_TYPE* peAsmEventType)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_GetSectionType)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetLastStartPosition(ASM_COMMON_SESSION_HANDLE hSession,
														  xint64_t *positionTime)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_GetLastStartPosition)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_ReceiveMessage(ASM_EVENT_TYPE eEventType,
											 uint32_t* payload,
											 uint32_t payload_size)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_Session_ReceiveMessage)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_SESSION_SetStatus(ASMLIB_SUBSCRIPTION_STATUS eNewSubscriptionStatus)
{
    ASM_DEBUG_DEFINE_FUNC(ASM_MPL_SESSION_SetStatus)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}
SYSTEM_STATUS ASMLIB_MPL_API_GetSessionType(ASM_COMMON_SESSION_HANDLE hSession,
											ASMLIB_SESSION_TYPE *eSessionType)
{
    ASM_DEBUG_DEFINE_FUNC(ASMLIB_MPL_API_GetSessionType)
    ASM_LOG_LOW_REPORT_0("Start");
    return ASM_COMMON_SESSION_STATUS_OK;
}

