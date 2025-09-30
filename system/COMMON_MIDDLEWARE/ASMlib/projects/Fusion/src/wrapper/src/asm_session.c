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
#include "asm_session.h"
#include "asmlib_common.h"
#include "asmlib_session.h"
#include "asm_mpl_session.h"
#include "asmlib_mpl_api.h"
#include "asm_common_internal.h"
#include "asm_memman.h"
#include "asm_mpl_data_storage.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _ASM_SESSION
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	SYSTEM_STATUS m_nLastStatus;
	ASM_COMMON_SESSION_COMPLETION_CALLBACK m_pCallback;
	void* m_pUserData;
}ASM_SESSION;
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
ASM_DEFINE_LOGGING_ID

static SYSTEMUTIL_THR_Mutex_t ASM_Session_Mutex;

static ASM_SESSION AsmSessions[ASM_MAX_SESSIONS_NUMBER];

static uint32_t AsmSessionInterfaceInitCounter = 0U;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void ASM_Session_SectionListener (SFM_API_REQUEST_HANDLE hRequest,
	SYSTEM_STATUS nStatus, SFM_API_UserTag nUserTag, SFM_API_SECTION_HANDLE hSection);

static void ASM_Session_StateListener (SFM_API_SESSION_HANDLE hSession,
	SYSTEM_STATUS nStatus);

static void ASM_Session_IndexEventListener (ASM_COMMON_SESSION_HANDLE hSession, 
											ASM_INDEX_EVENT_TYPE eEventType,
											xint64_t nIndexTimeOffset, 
											xint64_t nPacketNumber);

static SYSTEM_STATUS ASM_Session_Lock(bool *pbLocked);

static SYSTEM_STATUS ASM_Session_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus);

static SYSTEM_STATUS ASM_Session_InitSession(ASM_SESSION* pSession);

static SYSTEM_STATUS ASM_Session_FindSession(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_SESSION** ppSession);

static void ASM_Session_AsmlibSessionFreedCallback(ASM_COMMON_SESSION_HANDLE hSession, 
	SYSTEM_STATUS nStatus, void* pUserData);

static SYSTEM_STATUS ASM_Session_Freed(const ASM_SESSION_COMPLETION_DATA* pData);

static SYSTEM_STATUS ASM_Session_MplSessionDestroyed(const ASM_SESSION_COMPLETION_DATA* pData);

static void ASM_Session_AsmMplSessionDestroyedCallback(ASM_COMMON_SESSION_HANDLE hSession, 
	SYSTEM_STATUS nStatus, void* pUserData);

static SYSTEM_STATUS ASM_Session_Suspended(ASM_COMMON_SESSION_HANDLE hSession);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASM_SESSION_Init(void)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEMUTIL_CTX_Context hContext;
	uint32_t i = 0U;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASM_SESSION_Init");

	if(AsmSessionInterfaceInitCounter == 0U)
	{
		status = ASM_GetContext(&hContext);
		ASM_ERR_OK_GO(status);

		status = SYSTEMUTIL_THR_MutexInit (&ASM_Session_Mutex, NULL, hContext);
		ASM_ERR_OK_GO(status);

		status = ASM_Session_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		for(i=0U; i<ASM_MAX_SESSIONS_NUMBER; i++)
		{
			status = ASM_Session_InitSession(&(AsmSessions[i]));
			ASM_ERR_OK_GO(status);
		}

		status = ASM_MPL_Session_Init(hContext, ASM_MEMMAN_GetAsmMemoryPoolHandle());
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SESSION_Init();
		ASM_ERR_OK_GO(status);
	}
	AsmSessionInterfaceInitCounter++;

ASM_EXIT_POINT
	(void)ASM_Session_Unlock(&bLocked, &status);
	return status;
}

SYSTEM_STATUS ASM_SESSION_Terminate(void)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_SESSION_Terminate");

	if(AsmSessionInterfaceInitCounter > 0U)
	{
		AsmSessionInterfaceInitCounter--;
		if(AsmSessionInterfaceInitCounter == 0U)
		{
			status = ASM_Session_Lock(&bLocked);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

			status = ASMLIB_SESSION_Terminate();
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

			status = ASM_MPL_Session_Term();
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

			for(i=0U; i<ASM_MAX_SESSIONS_NUMBER; i++)
			{
				if(AsmSessions[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
				{
					/* we do not expect any active session at the moment!!!*/
					status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
					ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
				}
			}

			(void)ASM_Session_Unlock(&bLocked, &status);

			status = SYSTEMUTIL_THR_MutexDestroy(&ASM_Session_Mutex);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}
	}

	return status;
}

SYSTEM_STATUS ASM_SESSION_PBagCreate(ASM_TYPES_SESSION_PBAG_HANDLE* phSessionPBag)
{
	return ASM_MPL_Session_PBagCreate(phSessionPBag);
}

SYSTEM_STATUS ASM_SESSION_PBagSetSessionType(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
											 ASM_TYPES_SESSION_TYPE eSessionType)
{
	return ASM_MPL_Session_PBagSetSessionType(hSessionPBag, eSessionType);
}

SYSTEM_STATUS ASM_SESSION_PBagSetSource(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
										SYSTEMLOCATOR_Handle hSourceLocator)
{
	return ASM_MPL_Session_PBagSetSource(hSessionPBag, hSourceLocator);
}

SYSTEM_STATUS ASM_SESSION_PBagSetPCatEntry(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
										   PCAT_VIEW_OBJECT_ID nPCatObjectID)
{
	return ASM_MPL_Session_PBagSetPCatEntry(hSessionPBag, nPCatObjectID);
}

SYSTEM_STATUS ASM_SESSION_PBagSetShrec(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
									   SYSTEMLOCATOR_Handle hShrecLocator)
{
	return ASM_MPL_Session_PBagSetShrec(hSessionPBag, hShrecLocator);
}

SYSTEM_STATUS ASM_SESSION_PBagSetSourceRecordSession(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
													 ASM_COMMON_SESSION_HANDLE hRecord)
{
	return ASM_MPL_Session_PBagSetRbSource(hSessionPBag, hRecord);
}

SYSTEM_STATUS ASM_SESSION_PBagSetSCISystemObject(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag, SYSTEMOBJECT_HANDLE hSCI)
{
    return ASM_MPL_Session_PBagSetSCISystemObject(hSessionPBag, hSCI);
}

SYSTEM_STATUS ASM_SESSION_PBagDestroy(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag)
{
	return ASM_MPL_Session_PBagDestroy(hSessionPBag);
}

SYSTEM_STATUS ASM_SESSION_Create(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
								 ASM_COMMON_SESSION_HANDLE *phSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEM_STATUS reportStatus = ASM_COMMON_SESSION_STATUS_OK;
	bool bSessionStored = false;
	bool bLocked = false;
	bool bFound = false;
	uint32_t i = 0U;
	ASMLIB_SESSION_TYPE sessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASM_SESSION_Create");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSessionPBag=%d, phSession=%p", hSessionPBag, phSession);

	status = ASM_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*phSession = ASM_COMMON_SESSION_HANDLE_INVALID;

	status = ASMLIB_SESSION_Create(phSession);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(*phSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_FAILURE);

	for(i=0U; i< ASM_MAX_SESSIONS_NUMBER; i++)
	{
		if(AsmSessions[i].m_hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			status = ASM_Session_InitSession(&(AsmSessions[i]));
			ASM_ERR_OK_GO(status);
			AsmSessions[i].m_hSession = (*phSession);
			bFound = true;
			break;
		}
	}

	if(bFound == false)
	{
		status = ASM_COMMON_SESSION_STATUS_LIST_IS_FULL;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_Store(*phSession, hSessionPBag, 
		ASM_Session_SectionListener, ASM_Session_StateListener, ASM_Session_IndexEventListener);
	ASM_ERR_OK_GO(status);
	bSessionStored = true;

	status = ASMLIB_SESSION_Prepare(*phSession);
	ASM_ERR_OK_GO(status);

	reportStatus = ASMLIB_MPL_API_GetSessionType(*phSession, &sessionType);
	ASM_ERR_OK_GO(reportStatus);
     
	/* Report Session Start to ATM */
	if (sessionType != E_ASMLIB_SESSION_TYPE_RECORD)
	{
		reportStatus = ASMLIB_MPL_API_SessionReport(E_ASMLIB_SESSION_EVENT_TYPE_START, sessionType, *phSession);
		ASM_ERR_OK_GO(reportStatus);
	}
	

ASM_EXIT_POINT

	if((!SYSTEM_STATUS_IS_OK(status)) && ((*phSession) != ASM_COMMON_SESSION_HANDLE_INVALID))
	{
		if(bSessionStored)
		{
			(void)ASM_MPL_Session_Destroy((*phSession),NULL,NULL);
		}

		for(i = 0U; i<ASM_MAX_SESSIONS_NUMBER; i++)
		{
			if(AsmSessions[i].m_hSession == (*phSession))
			{
				(void)ASM_Session_InitSession(&(AsmSessions[i]));
				break;
			}
		}

		(void)ASMLIB_SESSION_Destroy(*phSession, ASM_COMMON_SESSION_HANDLE_INVALID);
		*phSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	}

	(void)ASM_Session_Unlock(&bLocked, &status);

	if(phSession!=NULL)
	{
		ASM_LOG_MIL_2("hSession=%d, status = 0x%x", *phSession, status);
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

SYSTEM_STATUS ASM_SESSION_Attach(ASM_COMMON_SESSION_HANDLE hSession,
								 MCM_MEDIACONN_HANDLE hMediaConnection)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION data;

	DIAG_DECLARE_FUNCTION("ASM_SESSION_Attach");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSession=%d, hMediaConnection = 0x%x", hSession, hMediaConnection);

	status = ASM_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_Attach(hSession, hMediaConnection);
	ASM_ERR_OK_GO(status);

	memset(&data, 0, sizeof(data));
	status = ASM_MPL_Session_GetData(hSession, &data);
	ASM_ERR_OK_GO(status);

	/* Playback session is not managed by Deviceman module, so we run the session from the attach function */
	if(data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_PLAYBACK)
	{
		status = ASMLIB_SESSION_Run(hSession);
		ASM_ERR_OK_GO(status);
	}
	
ASM_EXIT_POINT
	(void)ASM_Session_Unlock(&bLocked, &status);
	ASM_LOG_MIL_3("hSession=%d, hMediaConnection = %d, status = 0x%x", hSession, hMediaConnection, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

SYSTEM_STATUS ASM_SESSION_Destroy(ASM_COMMON_SESSION_HANDLE hSession,
								  ASM_COMMON_SESSION_COMPLETION_CALLBACK pCallback,
								  void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEM_STATUS reportStatus = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_SESSION* pSession = NULL;
	ASMLIB_SESSION_TYPE sessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASM_SESSION_Destroy");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("hSession=%d, pCallback = %p, pUserData = %p", hSession, pCallback, pUserData);

	status = ASM_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(pSession->m_pCallback != NULL)
	{
		/* there is another asynchronous request still active */
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	pSession->m_pCallback = pCallback;
	pSession->m_pUserData = pUserData;
	
	
	reportStatus = ASMLIB_MPL_API_GetSessionType(hSession, &sessionType);
	ASM_ERR_OK_GO(reportStatus);
    
	/* Report Session Stop to ATM */
	if (sessionType != E_ASMLIB_SESSION_TYPE_RECORD)
	{	
		status = ASMLIB_MPL_API_SessionReport(E_ASMLIB_SESSION_EVENT_TYPE_STOP, sessionType, hSession);
		ASM_ERR_OK_GO(reportStatus);
	}

	status = ASMLIB_SESSION_Free(hSession, ASM_Session_AsmlibSessionFreedCallback, NULL);

	pSession->m_nLastStatus = status;

ASM_EXIT_POINT
	(void)ASM_Session_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

SYSTEM_STATUS ASM_SESSION_Resume(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_SESSION* pSession = NULL;

	DIAG_DECLARE_FUNCTION("ASM_SESSION_Resume");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	status = ASM_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(pSession->m_pCallback != NULL)
	{
		/* there is another asynchronous request still active */
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_SESSION_Resume(hSession);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_Resume(hSession);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT

	if(!SYSTEM_STATUS_IS_OK(status)) 
	{
		(void)ASMLIB_SESSION_Suspend(hSession);
	}

	(void)ASM_Session_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;

}

SYSTEM_STATUS ASM_SESSION_Suspend(ASM_COMMON_SESSION_HANDLE hSession,
								  ASM_COMMON_SESSION_COMPLETION_CALLBACK pCallback,
								  void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_SESSION* pSession = NULL;

	DIAG_DECLARE_FUNCTION("ASM_SESSION_Suspend");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	status = ASM_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(pSession->m_pCallback != NULL)
	{
		/* there is another asynchronous request still active */
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	pSession->m_pCallback = pCallback;
	pSession->m_pUserData = pUserData;

	status = ASM_MPL_Session_Suspend(hSession);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	
	/* We do not need to wait until MPL si stopped, so ignore value returned in bRunning */
	temp_status = ASMLIB_SESSION_Suspend(hSession);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = temp_status;
	}
	
ASM_EXIT_POINT
	(void)ASM_Session_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

SYSTEM_STATUS ASM_SESSION_SetServiceLocator(ASM_COMMON_SESSION_HANDLE hSession,
													SYSTEMLOCATOR_Handle service_locator)
{
	return ASMLIB_SESSION_SetServiceLocator(hSession, service_locator);
}

SYSTEM_STATUS ASM_SESSION_SetRBSupport(ASM_COMMON_SESSION_HANDLE hSession,
									   bool bRBSupport)
{
	return ASMLIB_SESSION_SetRBSupport(hSession, bRBSupport);
}

SYSTEM_STATUS ASM_SESSION_UpdateLiveSessionSCI(ASM_COMMON_SESSION_HANDLE hSession, SYSTEMOBJECT_HANDLE hSCI)
{
    return ASM_MPL_Session_UpdateLiveSessionSCI(hSession, hSCI);
}

SYSTEM_STATUS ASM_SESSION_DisconnectSourceSession(ASM_COMMON_SESSION_HANDLE hSession) {
	return ASMLIB_SESSION_DisconnectSourceSession(hSession);
}


static void ASM_Session_SectionListener (SFM_API_REQUEST_HANDLE hRequest,
										 SYSTEM_STATUS nStatus,
										 SFM_API_UserTag nUserTag,
										 SFM_API_SECTION_HANDLE hSection)
{
	ASM_EVENT_DATA eventData;
	SYSTEM_STATUS status;

	DIAG_DECLARE_FUNCTION("ASM_Session_SectionListener");

	ASM_LOG_LOW_REPORT_4("hRequest=%d, nStatus = 0x%x, nUserTag = %lu, hSection = %d", hRequest, nStatus, nUserTag, hSection);

	eventData.sectionData.m_hRequest = hRequest;
	eventData.sectionData.m_nStatus = nStatus;
	eventData.sectionData.m_nUserTag = nUserTag;
	eventData.sectionData.m_hSection = hSection;

	status=ASM_SendMessage(E_ASM_EVENT_TYPE_SECTION_RECEIVED, &eventData, sizeof(eventData));
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	return;
	
}


static void ASM_Session_StateListener (SFM_API_SESSION_HANDLE hSession,
									   SYSTEM_STATUS nStatus)
{
	ASM_EVENT_DATA eventData;
	SYSTEM_STATUS status;

	DIAG_DECLARE_FUNCTION("ASM_Session_StateListener");

	ASM_LOG_LOW_REPORT_2("hSession=%d, nStatus = 0x%x", hSession, nStatus);

	eventData.stateData.m_hSession = hSession;
	eventData.stateData.m_nStatus = nStatus;

	status=ASM_SendMessage(E_ASM_EVENT_TYPE_STATE_CHANGE_RECEIVED, &eventData, sizeof(eventData));
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	return;

}

static void ASM_Session_IndexEventListener (ASM_COMMON_SESSION_HANDLE hSession, 
											ASM_INDEX_EVENT_TYPE eEventType,
											xint64_t nIndexTimeOffset, 
											xint64_t nPacketNumber)
{
	ASM_EVENT_DATA eventData;
	SYSTEM_STATUS status;

	DIAG_DECLARE_FUNCTION("ASM_Session_IndexEventListener");

	ASM_LOG_LOW_REPORT_6("hSession=%d, eventType=%d nIndexTimeOffset=[%ld,%lu], nPacketNumber=[%ld,%lu]", 
		hSession, eEventType, xint64_t_high(&nIndexTimeOffset), xint64_t_low(&nIndexTimeOffset), 
		xint64_t_high(&nPacketNumber), xint64_t_low(&nPacketNumber));

	eventData.indexData.hSession=hSession;
	eventData.indexData.eEventType=(uint32_t)eEventType;
	eventData.indexData.nIndexTimeOffset=nIndexTimeOffset;
	eventData.indexData.nPacketNumber=nPacketNumber;

	status=ASM_SendMessage(E_ASM_EVENT_TYPE_INDEX_RECEIVED, &eventData, sizeof(eventData));
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	return;
	
}

SYSTEM_STATUS ASM_Session_ReceiveMessage(ASM_EVENT_TYPE eEventType, 
										 const uint32_t* pPayload, 
										 uint32_t nPayloadSize)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_Session_ReceiveMessage");

	switch(eEventType)
	{
	case E_ASM_EVENT_TYPE_SESSION_SUSPENDED:
		status = ASM_Session_Suspended(*((ASM_COMMON_SESSION_HANDLE*)(pPayload)));
		break;
	case E_ASM_EVENT_TYPE_ASMLIB_SESSION_DESTROYED:
		status = ASM_Session_Freed((ASM_SESSION_COMPLETION_DATA*)((void*)pPayload));
		break;
	case E_ASM_EVENT_TYPE_ASM_MPL_SESSION_DESTROYED:
		status = ASM_Session_MplSessionDestroyed((ASM_SESSION_COMPLETION_DATA*)((void*)pPayload));
		break;
	default:
		break;
	}

	return status;
}

static SYSTEM_STATUS ASM_Session_Suspended(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_SESSION* pSession = NULL;

	DIAG_DECLARE_FUNCTION("ASM_Session_Suspended");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	status = ASM_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(pSession->m_pCallback != NULL)
	{
		pSession->m_pCallback(hSession, status, pSession->m_pUserData);

		pSession->m_pCallback  = NULL;
	}

ASM_EXIT_POINT
	(void)ASM_Session_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

static SYSTEM_STATUS ASM_Session_Freed(const ASM_SESSION_COMPLETION_DATA* pData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_SESSION* pSession = NULL;
	uint32_t	 *pCbData = NULL;
	
	DIAG_DECLARE_FUNCTION("ASM_Session_Freed");

	ASM_LOG_FN_ENTRY();

	status = ASM_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_Session_FindSession(pData->m_hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(SYSTEM_STATUS_IS_OK(pSession->m_nLastStatus))
	{
		pSession->m_nLastStatus = pData->m_nStatus;
	}
	
	/* alloc callback user data, memory will be freed after callback is called and data is processed  */
	pCbData = (uint32_t*)MEMMAN_API_AllocStaticP(ASM_MEMMAN_GetAsmMemoryPoolHandle(), sizeof(uint32_t));

	status = ASM_MPL_Session_Destroy(pData->m_hSession, ASM_Session_AsmMplSessionDestroyedCallback, pCbData);
	if(SYSTEM_STATUS_IS_OK(pSession->m_nLastStatus))
	{
		pSession->m_nLastStatus = status;
	}
	
ASM_EXIT_POINT
	(void)ASM_Session_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

static SYSTEM_STATUS ASM_Session_MplSessionDestroyed(const ASM_SESSION_COMPLETION_DATA* pData)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
    SYSTEM_STATUS temp_status = ASM_COMMON_SESSION_STATUS_OK;
    bool bLocked = false;
    ASM_SESSION* pSession = NULL;

    DIAG_DECLARE_FUNCTION("ASM_Session_MplSessionDestroyed");

    ASM_LOG_FN_ENTRY();

    status = ASM_Session_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    ASM_ERR_GO(pData != NULL);

    temp_status  = ASMLIB_SESSION_Destroy(pData->m_hSession, *((uint32_t*)pData->m_pUserData));
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = temp_status;
    }

    /* release user data allocated memory */
    status = MEMMAN_API_FreeStaticP(ASM_MEMMAN_GetAsmMemoryPoolHandle(), pData->m_pUserData);
    ASM_ERR_OK_GO(status);

    temp_status = ASM_Session_FindSession(pData->m_hSession, &pSession);
    ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = temp_status;
    }

    if(pSession != NULL)
    {
        if(SYSTEM_STATUS_IS_OK(pSession->m_nLastStatus))
        {
            pSession->m_nLastStatus = pData->m_nStatus;
        }

        if(pSession->m_pCallback != NULL)
        {
            pSession->m_pCallback(pData->m_hSession, pSession->m_nLastStatus, pSession->m_pUserData);
        }
        else
        {
            ASM_LOG_LOW_REPORT_1("No callback defined. hSession=%d", pData->m_hSession);
        }
 
        (void)ASM_Session_InitSession(pSession);
    }

ASM_EXIT_POINT
    (void)ASM_Session_Unlock(&bLocked, &status);
    if((pData != NULL)&&(pSession != NULL))
    {
        ASM_LOG_MIL_2("Destroy is finished, clients are notified. hSession=%d, status = 0x%x", pData->m_hSession, pSession->m_nLastStatus);
    }
    ASM_LOG_FN_EXIT(status);
    return status;
}

static void ASM_Session_AsmlibSessionFreedCallback(ASM_COMMON_SESSION_HANDLE hSession, 
												   SYSTEM_STATUS nStatus, 
												   void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_SESSION_COMPLETION_DATA data;

	DIAG_DECLARE_FUNCTION("ASM_Session_AsmlibSessionFreedCallback");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("hSession=%d, nStatus = 0x%x, pUserData = %p", hSession, nStatus, pUserData);

	data.m_hSession = hSession;
	data.m_nStatus = nStatus;
	data.m_pUserData = pUserData;

	status = ASM_SendMessage(E_ASM_EVENT_TYPE_ASMLIB_SESSION_DESTROYED,&data, sizeof(data));

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
	}
	ASM_LOG_FN_EXIT(status);
	return;
}

static void ASM_Session_AsmMplSessionDestroyedCallback(ASM_COMMON_SESSION_HANDLE hSession, 
													   SYSTEM_STATUS nStatus, 
													   void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_SESSION_COMPLETION_DATA data;

	DIAG_DECLARE_FUNCTION("ASM_Session_AsmMplSessionDestroyedCallback");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("hSession=%d, nStatus = 0x%x, pUserData = 0x%x", hSession, nStatus, *((uint32_t*)pUserData));

	data.m_hSession = hSession;
	data.m_nStatus = nStatus;
	data.m_pUserData = pUserData;

	status = ASM_SendMessage(E_ASM_EVENT_TYPE_ASM_MPL_SESSION_DESTROYED, &data, sizeof(data));

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
	}

	ASM_LOG_FN_EXIT(status);
	return;
}

/*===========================================================================*/
static SYSTEM_STATUS ASM_Session_Lock(bool *pbLocked)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_Session_Lock");

	*pbLocked = false;

	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = SYSTEMUTIL_THR_MutexLock(&ASM_Session_Mutex);
	}

	if(SYSTEM_STATUS_IS_OK(status))
	{
		*pbLocked = true;
	}

	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASM_Session_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_Session_Unlock");

	if((SYSTEM_STATUS_IS_OK(status))&&(true == *pbLocked))
	{
		status = SYSTEMUTIL_THR_MutexUnlock(&ASM_Session_Mutex);
	}

	if(SYSTEM_STATUS_IS_OK(status))
	{
		*pbLocked = false;
	}

	if((!SYSTEM_STATUS_IS_OK(status)) && SYSTEM_STATUS_IS_OK(*pStatus))
	{
		*pStatus = status;
	}
	return status;
}

static SYSTEM_STATUS ASM_Session_InitSession(ASM_SESSION* pSession)
{
	if(pSession != NULL)
	{
		pSession->m_hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
		pSession->m_nLastStatus = ASM_COMMON_SESSION_STATUS_OK;
		pSession->m_pCallback = NULL;
		pSession->m_pUserData = NULL;

		return ASM_COMMON_SESSION_STATUS_OK;
	}
	else
	{
		return ASM_COMMON_SESSION_STATUS_FAILURE;
	}
}

static SYSTEM_STATUS ASM_Session_FindSession(ASM_COMMON_SESSION_HANDLE hSession,
											 ASM_SESSION** ppSession)
{
	uint32_t i = 0U;
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_Session_FindSession");

	if((ppSession == NULL) || (hSession == ASM_COMMON_SESSION_HANDLE_INVALID))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	(*ppSession) = NULL;

	for(i = 0U; i<ASM_MAX_SESSIONS_NUMBER; i++)
	{
		if(AsmSessions[i].m_hSession == hSession)
		{
			(*ppSession) = &(AsmSessions[i]);
			break;
		}
	}

	if((*ppSession) == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}
ASM_EXIT_POINT
	return status;
}

SYSTEM_STATUS ASM_SESSION_RetrieveIndexNameHandle(SYSTEMSTRING_Handle *asm_index_name_handle)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;


    DIAG_DECLARE_FUNCTION("ASM_SESSION_RetrieveIndexNameHandle");

    status = ASM_MPL_DATA_STORAGE_RetrieveIndexNameHandle(asm_index_name_handle);

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        ASM_LOG_ERROR_0("Failed to retreive index name handle");
    }

    return status;
}

