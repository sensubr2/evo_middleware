/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "systemutil_thread.h"

/* project include files */
#include "asm_debug.h" 
#include "asmlib_common.h"
#include "asmlib_session.h"
#include "asmlib_internal.h"
#include "asmlib_sd.h"
#include "asmlib_session_internal.h"
#include "asmlib_playlist_internal.h"
#include "asmlib_so.h"
#include "asmlib_mpl_api.h"
#include "asmlib_playlist.h"
 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ASMLIB_SESSION_STATE_FLAG_NONE (0x00U)

#define ASMLIB_SESSION_STATE_FLAG_RUNNING (0x01U)

#define ASMLIB_SESSION_STATE_FLAG_RESUMED (0x02U)

#define ASMLIB_SESSION_STATE_FLAG_ENABLED (0x04U)

#define ASMLIB_SESSION_STATE_FLAG_RB_SUPPORT (0x08U)

#define ASMLIB_SESSION_STATE_FLAG_DISCONNECTED (0x10U)

#define ASMLIB_SESSION_DESTROY_FLAG_NONE (0x00U)

#define ASMLIB_SESSION_DESTROY_FLAG_PLAYLIST (0x01U)

#define ASMLIB_SESSION_DESTROY_FLAG_FETCH (0x02U)

#define ASMLIB_SESSION_DESTROY_FLAG_LOOK_AHEAD (0x04U)

typedef struct _ASMLIB_SESSION
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	SYSTEM_STATUS m_nLastStatus;
	ASM_COMMON_SESSION_COMPLETION_CALLBACK m_pCallback;
	void* m_pUserData;
	uint32_t m_nSessionStateFlags;
	uint32_t m_nSessionDestroyFlags;
}ASMLIB_SESSION;
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static SYSTEMUTIL_THR_Mutex_t 		ASMLIB_Session_Mutex;

static ASM_COMMON_SESSION_HANDLE ASMLIB_Session_NextHandle = 0U;

static uint32_t AsmlibSessionInterfaceInitCounter = 0U;

static ASMLIB_SD_CLIENT_ID AsmlibSdClientId = ASMLIB_SD_CLIENT_ID_INVALID;

static ASMLIB_SESSION AsmlibSessions[ASM_MAX_SESSIONS_NUMBER];

ASM_DEFINE_LOGGING_ID

ASMLIB_SUBSCRIPTION_STATUS AsmlibSessionSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

static bool enableLiveSessionStrategyOn = false;  /* this strategy is set by config file */
static bool enableRecordSessionStrategyOn = false;  /* this strategy is set by config file */
static bool enableRecordingAdsmartCuesOn = false;  /* this is set by config file */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS ASMLIB_Session_Lock(bool *pbLocked);

static SYSTEM_STATUS ASMLIB_Session_Unlock(bool *pbLocked, 
	SYSTEM_STATUS* pStatus);

static SYSTEM_STATUS ASMLIB_Session_HandleSignalling(ASMLIB_SD_EVENT_EXT* pEvent);


static void ASMLIB_SESSION_SD_SignalingCallback(ASMLIB_SD_CLIENT_ID nClientID,
	ASMLIB_SD_EVENT_EXT *pEvent);

static SYSTEM_STATUS ASMLIB_Session_InitSession(ASMLIB_SESSION* pSession);

static SYSTEM_STATUS ASMLIB_Session_FindSession(ASM_COMMON_SESSION_HANDLE hSession,
	ASMLIB_SESSION** ppSession);

static SYSTEM_STATUS ASMLIB_Session_ObjectDestroyed(const ASM_SESSION_COMPLETION_DATA* pData,
	uint32_t nFlags);

static SYSTEM_STATUS ASMLIB_Session_SODestroyed(const ASM_SHARED_SESSION_COMPLETION_DATA* pData);

static SYSTEM_STATUS ASMLIB_Session_DisableRelevantSessions(void);

static SYSTEM_STATUS ASMLIB_Session_EnableRelevantSessions(void);

extern SYSTEM_STATUS ASMLIB_MPL_GetCurrentSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus);

static void ASMLIB_SESSION_FetchCanceled(ASM_COMMON_SESSION_HANDLE hSession, 
	SYSTEM_STATUS nStatus, const void* pUserData);

static void ASMLIB_SESSION_LookAheadStopped(ASM_COMMON_SESSION_HANDLE hSession, 
	SYSTEM_STATUS nStatus, const void* pUserData);

static bool ASMLIB_SESSION_IsPlaylistSupported(const ASMLIB_SESSION* pSession,ASM_COMMON_SESSION_HANDLE session_to_ignore,bool is_session_to_ignore_set);

static SYSTEM_STATUS ASMLIB_SESSION_ManagePlaylist(const ASMLIB_SESSION* pSession,
												   ASM_COMMON_SESSION_HANDLE session_to_ignore,
												   bool is_session_to_ignore_set);

static SYSTEM_STATUS ASMLIB_Session_StoreSpliceInfoPosition(ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

static SYSTEM_STATUS ASMLIB_Session_GetSpliceInfoPosition(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
														  bool     *pLatestSplice,
														  xint64_t *pCurrentPosition);

SYSTEM_STATUS ASMLIB_Session_SetServiceLocator(ASM_COMMON_SESSION_HANDLE hSession,
													SYSTEMLOCATOR_Handle service_locator);


/*****************************************************************************\
  \Functions
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_Init(void)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	SYSTEMUTIL_CTX_Context hContext;
	SYSTEMCONFIG_HANDLE	 fileHandle = SYSTEMCONFIG_HANDLE_INVALID; 
	uint32_t			 value = 0U;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_Init");
	ASM_LOG_FN_ENTRY();

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASMLIB_GetContext(&hContext);
		ASM_ERR_OK_GO(status);

		status = SYSTEMUTIL_THR_MutexInit (&ASMLIB_Session_Mutex, NULL, hContext);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_Session_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		ASMLIB_Session_NextHandle = 0U;

		status = ASMLIB_SD_RegisterSignalingCallback(ASMLIB_SESSION_SD_SignalingCallback, &AsmlibSdClientId);
		ASM_ERR_OK_GO(status);

		for(i=0U; i< ASM_MAX_SESSIONS_NUMBER; i++)
		{
			status = ASMLIB_Session_InitSession(&(AsmlibSessions[i]));
			ASM_ERR_OK_GO(status);
		}

		AsmlibSessionSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;
		status = ASMLIB_MPL_GetCurrentSubscriptionStatus(&AsmlibSessionSubscriptionStatus);
		ASM_ERR_OK_GO(status);

		status = SYSTEMCONFIG_OpenFile(ASMLIB_CONFIG_FILE, &fileHandle);
		ASM_ERR_OK_GO(status);

		status = SYSTEMCONFIG_GetIntegerValue(fileHandle, ASMLIB_SECTION_SESSION, 
											ASMLIB_ENABLE_SESSION_LIVE_STRATEGY, &value);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
				ASMLIB_SECTION_SESSION, ASMLIB_ENABLE_SESSION_LIVE_STRATEGY, status);
			value = ASMLIB_ENABLE_SESSION_LIVE_STRATEGY_DEFAULT;
		}
		enableLiveSessionStrategyOn = ((value == 0U) ? false: true); 

		status = SYSTEMCONFIG_GetIntegerValue(fileHandle, ASMLIB_SECTION_SESSION, 
			ASMLIB_ENABLE_SESSION_RECORD_STRATEGY, &value);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
				ASMLIB_SECTION_SESSION, ASMLIB_ENABLE_SESSION_RECORD_STRATEGY, status);
			value = ASMLIB_ENABLE_SESSION_RECORD_STRATEGY_DEFAULT;
		}
		enableRecordSessionStrategyOn = ((value == 0U) ? false: true); 

        status = SYSTEMCONFIG_GetIntegerValue(fileHandle, ASMLIB_SECTION_SESSION, 
                                              ASMLIB_ENABLE_SESSION_RECORDING_ADSMART_CUES, &value);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
                            ASMLIB_SECTION_SESSION, ASMLIB_ENABLE_SESSION_RECORDING_ADSMART_CUES, status);
            value = ASMLIB_ENABLE_SESSION_RECORDING_ADSMART_CUES_DEFAULT;
        }
        enableRecordingAdsmartCuesOn = ((value == 0U) ? false: true); 

	}
	AsmlibSessionInterfaceInitCounter++;

ASM_EXIT_POINT

	if(fileHandle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		status = SYSTEMCONFIG_CloseFile(fileHandle);
	}

	(void)ASMLIB_Session_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_Terminate(void)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_Terminate");
	ASM_LOG_FN_ENTRY();

	if(AsmlibSessionInterfaceInitCounter > 0U)
	{
		AsmlibSessionInterfaceInitCounter--;
		if(AsmlibSessionInterfaceInitCounter == 0U)
		{
			status = ASMLIB_Session_Lock(&bLocked);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

			for(i=0U; i< ASM_MAX_SESSIONS_NUMBER; i++)
			{
				if(AsmlibSessions[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
				{
					ASM_LOG_LOW_REPORT_1("found unreleased session handle %d !!! ", AsmlibSessions[i].m_hSession); 

					/* we cannot wait here for async destroy, so just assert in debug version! */
					if(SYSTEM_STATUS_IS_OK(status))
					{					
						status = ASM_COMMON_PLAYLIST_STATUS_NOT_READY;
						ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
					}
				}
			}

			status = ASMLIB_SD_UnRegisterSignalingCallback(AsmlibSdClientId);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

			AsmlibSdClientId = ASMLIB_SD_CLIENT_ID_INVALID;

			(void)ASMLIB_Session_Unlock(&bLocked, &status);

			status = SYSTEMUTIL_THR_MutexDestroy(&ASMLIB_Session_Mutex);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}
	}
	else
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}
	ASM_LOG_FN_EXIT(status);

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_Create(ASM_COMMON_SESSION_HANDLE *phSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	uint32_t i = 0U;
	bool bFound = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_Create");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("phSession=%p", phSession);

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(phSession == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		*phSession = ASM_COMMON_SESSION_HANDLE_INVALID;

		status = ASMLIB_Session_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		*phSession = ASMLIB_Session_NextHandle;
		ASMLIB_Session_NextHandle++;

		for(i=0U; i< ASM_MAX_SESSIONS_NUMBER; i++)
		{
			if(AsmlibSessions[i].m_hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
			{
				status = ASMLIB_Session_InitSession(&(AsmlibSessions[i]));
				ASM_ERR_OK_GO(status);
				AsmlibSessions[i].m_hSession = *phSession;
				if(AsmlibSessionSubscriptionStatus == E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED)
				{
					AsmlibSessions[i].m_nSessionStateFlags = ASMLIB_SESSION_STATE_FLAG_ENABLED;
				}
				else
				{
					AsmlibSessions[i].m_nSessionStateFlags = ASMLIB_SESSION_STATE_FLAG_NONE;
				}
				bFound = true;
				break;
			}
		}

		if(bFound == false)
		{
			status = ASM_COMMON_SESSION_STATUS_LIST_IS_FULL;
			*phSession = ASM_COMMON_SESSION_HANDLE_INVALID;
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_Session_Unlock(&bLocked, &status);

	if(phSession!=NULL)
	{
		ASM_LOG_MIL_2("hSession=%d, status = 0x%x", *phSession, status);
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_Prepare(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bPlaylistCreated = false;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION_TYPE			 eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASM_COMMON_SESSION_HANDLE	phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t					nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	ASMLIB_SESSION* pSharedRecordSession = NULL;
	uint32_t i=0u;


	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_Prepare");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PLAYLIST_INTERNAL_CreatePlaylist(hSession);
	ASM_ERR_OK_GO(status);
	bPlaylistCreated = true;

	status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	/* SD session is not required for RB playback */
	if (eSessionType != E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
	{
		status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
		ASM_ERR_OK_GO(status);
												   
		status = ASMLIB_SD_Session_Create(hSharedSession, hSession);
		ASM_ERR_OK_GO(status);
	}

	/* check is there is shared record session that supports playlist due to this session creation now */
	if ((eSessionType==E_ASMLIB_SESSION_TYPE_RB_PLAYBACK) || (eSessionType==E_ASMLIB_SESSION_TYPE_LIVE))
	{
		/* find shared record session */
		status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
		ASM_ERR_OK_GO(status);

		/* look for record session shared to the created session */
		status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession,  
			phSessions,&nSessionsNumber);
		ASM_ERR_OK_GO(status);

		for(i=0U; i<nSessionsNumber; i++)
		{
			if (phSessions[i]!=hSession)/* not the created session itself */
			{
				status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
				ASM_ERR_OK_GO(status);

				if (eSessionType==E_ASMLIB_SESSION_TYPE_RECORD)
				{
					status = ASMLIB_Session_FindSession(phSessions[i], &pSharedRecordSession);
					if(SYSTEM_STATUS_IS_OK(status) && (pSharedRecordSession!=NULL))
					{
						status = ASMLIB_SESSION_ManagePlaylist(pSharedRecordSession,ASM_COMMON_SESSION_HANDLE_INVALID,false);
						ASM_ERR_OK_GO(status);

					}
					status=ASM_COMMON_SESSION_STATUS_OK;

				} /*record*/
			} /*not itself*/	

		} /*for*/

	}
	

ASM_EXIT_POINT
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		if(bPlaylistCreated == true)
		{
			(void)ASMLIB_PLAYLIST_INTERNAL_DestroyPlaylist(hSession);
		}
	}
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_Run(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION*				 pSession = NULL;
	ASMLIB_SESSION_TYPE			 eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_Run");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);


	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);
    if(pSession != NULL)
    {
         pSession->m_nSessionStateFlags |= ASMLIB_SESSION_STATE_FLAG_RUNNING;
         if ((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RESUMED) != 0U )
         {
            status = ASMLIB_MPL_API_GetSessionType(pSession->m_hSession, &eSessionType);
            ASM_ERR_OK_GO(status);

            if((eSessionType == E_ASMLIB_SESSION_TYPE_RECORD) && (enableRecordingAdsmartCuesOn))
            {
                ASM_LOG_LOW_REPORT_0("Entering here for record session");
                status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
                ASM_ERR_OK_GO(status);
                
                status = ASMLIB_SD_Session_ChangeSessionState(hSharedSession, hSession, 
                E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING);
                ASM_ERR_OK_GO(status);
            }
            /* playback session is running also in Dynamic disabled state */
            else if ((((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_ENABLED)!=0U)) ||
                       (eSessionType == E_ASMLIB_SESSION_TYPE_PLAYBACK) )
            {
                status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
                ASM_ERR_OK_GO(status);
                
                status = ASMLIB_SD_Session_ChangeSessionState(hSharedSession, hSession, 
                E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING);
                ASM_ERR_OK_GO(status);
            }
            else
            {
                /*Do Nothing*/
            }
        }
    }

ASM_EXIT_POINT
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_Stop(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION* pSession = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASMLIB_SESSION_EXCEPTION_TYPE	exceptionState = E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_Stop");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(pSession != NULL)
	{
		if ( (pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RUNNING) != 0U)
		{
			pSession->m_nSessionStateFlags &= ~((uint32_t)ASMLIB_SESSION_STATE_FLAG_RUNNING);

			status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
			ASM_ERR_OK_GO(status);

			status = ASMLIB_SD_Session_ChangeSessionState(hSharedSession, hSession, 
														  E_ASMLIB_SD_ASM_SESSION_STATE_SUSPENDED);
			ASM_ERR_OK_GO(status);

			status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
			ASM_ERR_OK_GO(status);

			/* for RB session check if MC stopped because of an exception */
			if (eSessionType == E_ASMLIB_SESSION_TYPE_RECORD)
			{
				/* latest splice info should not be used for calculating splice-index gap */
				status = ASMLIB_MPL_API_ResetMarkedRecordingPosition(hSession);
				ASM_ERR_OK_GO(status);

				if(ASMLIB_SESSION_IsPlaylistSupported(pSession, ASM_COMMON_SESSION_HANDLE_INVALID, false)== true)
				{
					status = ASMLIB_MPL_API_GetExceptionState(hSession, &exceptionState);

					ASM_ERR_OK_GO(status);



					if (exceptionState != E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE)
					{
						status = ASMLIB_PLAYLIST_INTERNAL_HandleStreamException(hSession);
						ASM_ERR_OK_GO(status);
					}
				}
			}
		}
	}	

ASM_EXIT_POINT
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_ExceptionFound(ASM_COMMON_SESSION_HANDLE		hSession,
											ASMLIB_SESSION_EXCEPTION_TYPE	exceptionType)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASMLIB_SESSION* pSession = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_ExceptionFound");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	ASM_ERR_CHECK_RAISE(AsmlibSessionInterfaceInitCounter != 0U, status, ASM_COMMON_SESSION_STATUS_NOT_READY);

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);


	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(pSession != NULL)
	{
		if ( (pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RUNNING) == 0U)
		{
			status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
			ASM_ERR_OK_GO(status);

			/* got update about an exception and RB MC connection is already stopped - handle now the exception */
			if (eSessionType == E_ASMLIB_SESSION_TYPE_RECORD)
			{
				if(ASMLIB_SESSION_IsPlaylistSupported(pSession, ASM_COMMON_SESSION_HANDLE_INVALID, false)== true)
				{
					status = ASMLIB_PLAYLIST_INTERNAL_HandleStreamException(hSession);
					ASM_ERR_OK_GO(status);
				}
			}
		}
	}	

ASM_EXIT_POINT
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_ProcessSectionData(ASM_COMMON_SESSION_HANDLE hSession,
												ASM_SESSION_EVENT_TYPE eEventType,
												uint8_t *pSectionData,
												uint32_t nSectionLength)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION* pSession = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_ProcessSectionData");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSession=%d, eEventType=%d", hSession, eEventType);

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status),status,ASM_COMMON_SESSION_STATUS_OK);

    if(pSession != NULL)
    {
        if((((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_ENABLED)!=0U) || (enableRecordingAdsmartCuesOn))&&
           ((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RESUMED)!=0U) &&
           ((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RUNNING) != 0U))
        {
            status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
            ASM_ERR_OK_GO(status);
            
            status=ASMLIB_SD_ProcessSectionData(hSharedSession, hSession,
            eEventType, pSectionData, nSectionLength);
            ASM_ERR_OK_GO(status);
        }
    }

ASM_EXIT_POINT
	ASM_LOG_MIL_3("hSession=%d, eEventType = %d, status = 0x%x", hSession, eEventType, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_ProcessIndexData(ASM_COMMON_SESSION_HANDLE hSession, 
											  ASM_INDEX_EVENT_TYPE eEventType,
											  xint64_t nIndexTimeOffset,
											  xint64_t nPacketNumber)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION* pSession = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_ProcessIndexData");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_6("hSession=%d, eEventType=%d nIndexTimeOffset=(%d,%u) nPacketNumber=(%d,%u)", 

		hSession, eEventType, xint64_t_high(&nIndexTimeOffset), xint64_t_low(&nIndexTimeOffset), xint64_t_high(&nPacketNumber),xint64_t_low(&nPacketNumber));




	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status),status,ASM_COMMON_SESSION_STATUS_OK);

	if(pSession != NULL) 
	{
		if(((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RESUMED)!=0U) &&
			((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RUNNING) != 0U))
		{
			status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
			ASM_ERR_OK_GO(status);

			status=ASMLIB_SD_ProcessIndexData(hSharedSession, hSession, eEventType,

				nIndexTimeOffset,nPacketNumber);
			ASM_ERR_OK_GO(status);
		}
	}

ASM_EXIT_POINT
	
	ASM_LOG_MIL_7("hSession=%d, eEventType=%d nIndexTimeOffset=(%d,%u) nPacketNumber=(%d,%u), status = 0x%x", 

	hSession, eEventType, xint64_t_high(&nIndexTimeOffset),xint64_t_low(&nIndexTimeOffset), xint64_t_high(&nPacketNumber),xint64_t_low(&nPacketNumber), status);

	ASM_LOG_FN_EXIT(status);


	
	return status;

}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_Free(ASM_COMMON_SESSION_HANDLE hSession, 
								  ASM_COMMON_SESSION_COMPLETION_CALLBACK pCallback,
								  void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION* pSession = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_Free");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("hSession=%d, pCallback = %p, pUserData = %p", hSession, pCallback, pUserData);

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);
	pSession->m_pCallback = pCallback;
	pSession->m_pUserData = pUserData;

	temp_status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = temp_status;
	}

	if(!SYSTEM_STATUS_IS_OK(temp_status))
	{
		pSession->m_nSessionDestroyFlags |= ASMLIB_SESSION_DESTROY_FLAG_FETCH;
		pSession->m_nSessionDestroyFlags |= ASMLIB_SESSION_DESTROY_FLAG_LOOK_AHEAD;
	}
	else
	{
		if(eSessionType == E_ASMLIB_SESSION_TYPE_PLAYBACK)
		{
			temp_status = ASMLIB_PLAYLIST_FetchCancel(hSession, ASMLIB_SESSION_FetchCanceled, NULL); 
			/* do not save the temp status */ 
			if(!SYSTEM_STATUS_IS_OK(temp_status))
			{
				pSession->m_nSessionDestroyFlags |= ASMLIB_SESSION_DESTROY_FLAG_FETCH;
			}
			
			temp_status = ASMLIB_PLAYLIST_LookAheadStop(hSession, ASMLIB_SESSION_LookAheadStopped, NULL);
			/* do not save the temp status */ 
			if(!SYSTEM_STATUS_IS_OK(temp_status))
			{
				pSession->m_nSessionDestroyFlags |= ASMLIB_SESSION_DESTROY_FLAG_LOOK_AHEAD;
			}
		}
		else
		{
			pSession->m_nSessionDestroyFlags |= ASMLIB_SESSION_DESTROY_FLAG_FETCH;
			pSession->m_nSessionDestroyFlags |= ASMLIB_SESSION_DESTROY_FLAG_LOOK_AHEAD;
			
			/* for RB session reset any marked position */
			if (eSessionType == E_ASMLIB_SESSION_TYPE_RECORD)
			{
				/* latest splice info should not be used for calculating splice-index gap */
				status = ASMLIB_MPL_API_ResetMarkedRecordingPosition(hSession);
				ASM_ERR_OK_GO(status);
			}
		}
	}

	/* if ASMLIB_SD was not suspended yet by ASMLIB_SESSION_Stop function, then do it know */
	if ( (pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RUNNING) != 0U)
	{
		status = ASMLIB_SD_Session_ChangeSessionState(hSharedSession, hSession, 
			E_ASMLIB_SD_ASM_SESSION_STATE_SUSPENDED);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	temp_status = ASMLIB_PLAYLIST_INTERNAL_DestroyPlaylist(hSession);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = temp_status;
	}
	else
	{
		pSession->m_nSessionDestroyFlags |= ASMLIB_SESSION_DESTROY_FLAG_PLAYLIST;
	}

	/* Indicate in MPL session that the destroy is requested. */
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = ASMLIB_MPL_API_SetDestroyIsRequested(hSession);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	pSession->m_nLastStatus = status;

ASM_EXIT_POINT
	(void)ASMLIB_Session_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_Destroy(ASM_COMMON_SESSION_HANDLE hSession,
									 ASMLIB_SHARED_SESSION_HANDLE	hSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SESSION* pSession = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_Destroy");
	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);
	
	if (hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID)
	{
		ASM_LOG_LOW_REPORT_0("trigger cleanup shared session SO object");					
		status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_PLAYLIST_CONTINUE_SO_DESTROY,  &hSharedSession, sizeof(hSharedSession));
		ASM_ERR_OK_GO(status);
	}

	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if (pSession)
	{		
		status = ASMLIB_Session_InitSession(pSession);
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	(void)ASMLIB_Session_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_Resume(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS					status = ASM_COMMON_SESSION_STATUS_OK;
	bool							bLocked = false;
	ASMLIB_SESSION*					pSession = NULL;
	ASMLIB_SHARED_SESSION_HANDLE	hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION_TYPE				eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;


	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_Resume");
	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);
	
	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(pSession != NULL)
	{
		pSession->m_nSessionStateFlags |= ASMLIB_SESSION_STATE_FLAG_RESUMED;

		status = ASMLIB_SESSION_ManagePlaylist(pSession,ASM_COMMON_SESSION_HANDLE_INVALID,false);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_MPL_API_GetSessionType(pSession->m_hSession, &eSessionType);
		ASM_ERR_OK_GO(status);

		if( ((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_ENABLED)!=0U) ||
			(eSessionType == E_ASMLIB_SESSION_TYPE_PLAYBACK))
		{
			if((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RUNNING) != 0U)
			{
				status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
				ASM_ERR_OK_GO(status);

				status = ASMLIB_SD_Session_ChangeSessionState(hSharedSession, hSession, 
					E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING);
				ASM_ERR_OK_GO(status);
			}
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_Session_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_Suspend(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SESSION* pSession = NULL;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_Suspend");
	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);
	
	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(pSession != NULL)
	{
	
		pSession->m_nSessionStateFlags &= ~((uint32_t)ASMLIB_SESSION_STATE_FLAG_RESUMED);

		status = ASMLIB_SESSION_ManagePlaylist(pSession,ASM_COMMON_SESSION_HANDLE_INVALID,false);
		ASM_ERR_OK_GO(status);

		if ( (pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RUNNING) != 0U)
		{
			status = ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession);
			ASM_ERR_OK_GO(status);

			status = ASMLIB_SD_Session_ChangeSessionState(hSharedSession, hSession, 
				E_ASMLIB_SD_ASM_SESSION_STATE_SUSPENDED);
			ASM_ERR_OK_GO(status);
		}		
	}

ASM_EXIT_POINT
	(void)ASMLIB_Session_Unlock(&bLocked, &status);
	ASM_LOG_MIL_2("hSession=%d, status = 0x%x", hSession, status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_Session_ReceiveMessage(ASMLIB_MSG_TYPE_SESSION eEvent, 
											const void *pPayload, 
											uint32_t nPayloadSize)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	switch (eEvent)
	{
	case E_ASMLIB_MSG_TYPE_SESSION_SIGNALLING_RECEIVED:
		status = ASMLIB_Session_HandleSignalling(*((ASMLIB_SD_EVENT_EXT**)(pPayload)));
		break;
	case E_ASMLIB_MSG_TYPE_SESSION_PLAYLIST_DESTROYED:
		status = ASMLIB_Session_ObjectDestroyed((ASM_SESSION_COMPLETION_DATA*)pPayload,
			ASMLIB_SESSION_DESTROY_FLAG_PLAYLIST);
		break;
	case E_ASMLIB_MSG_TYPE_SESSION_SO_DESTROYED:
		status = ASMLIB_Session_SODestroyed((ASM_SHARED_SESSION_COMPLETION_DATA*)pPayload);
		break;
	case E_ASMLIB_MSG_TYPE_SESSION_FETCH_CANCELED:
		status = ASMLIB_Session_ObjectDestroyed((ASM_SESSION_COMPLETION_DATA*)pPayload,
			ASMLIB_SESSION_DESTROY_FLAG_FETCH);
		break;
	case E_ASMLIB_MSG_TYPE_SESSION_LOOK_AHEAD_STOPPED:
		status = ASMLIB_Session_ObjectDestroyed((ASM_SESSION_COMPLETION_DATA*)pPayload,
			ASMLIB_SESSION_DESTROY_FLAG_LOOK_AHEAD);
		break;
	default:
		break;
	}

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_SetSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS eStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_SetSubscriptionStatus");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmlibSessionInterfaceInitCounter > 0U, status, ASM_COMMON_SESSION_STATUS_NOT_READY);

	status = ASMLIB_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	if(eStatus != E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN)

	{
		AsmlibSessionSubscriptionStatus = eStatus;
	}

	switch (eStatus)
	{
    case E_ASMLIB_SUBSCRIPTION_STATUS_DISABLED:
        if(!enableRecordingAdsmartCuesOn)
        {
            status = ASMLIB_Session_DisableRelevantSessions();
            ASM_ERR_OK_GO(status);
        }
        break;

	case E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED:
		if (enableLiveSessionStrategyOn || enableRecordSessionStrategyOn)
		{
			status = ASMLIB_Session_EnableRelevantSessions();
			ASM_ERR_OK_GO(status);
		}
		break;

	default:
		break;
	}

ASM_EXIT_POINT
	(void)ASMLIB_Session_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_SetRBSupport(ASM_COMMON_SESSION_HANDLE hSession,
										  bool bRBSupport)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASMLIB_SESSION* pSession = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_SetRBSupport");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_2("Start. hSession=%d bRBSupport=%d",hSession,bRBSupport);

	if(AsmlibSessionInterfaceInitCounter == 0U)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(pSession != NULL)
	{
		status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
		ASM_ERR_OK_GO(status);

		ASM_ERR_CHECK_RAISE(eSessionType==E_ASMLIB_SESSION_TYPE_RECORD ,status,
			ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED);

		if(bRBSupport == true)
		{
			pSession->m_nSessionStateFlags |= (uint32_t)ASMLIB_SESSION_STATE_FLAG_RB_SUPPORT;	
		}
		else
		{
			pSession->m_nSessionStateFlags &= ~((uint32_t)ASMLIB_SESSION_STATE_FLAG_RB_SUPPORT);
		}

		status = ASMLIB_SESSION_ManagePlaylist(pSession,ASM_COMMON_SESSION_HANDLE_INVALID,false);
		ASM_ERR_OK_GO(status);

		if(ASMLIB_SESSION_IsPlaylistSupported(pSession,ASM_COMMON_SESSION_HANDLE_INVALID,false)== false)
		{
			ASM_LOG_LOW_REPORT_1("Calling ASMLIB_PLAYLIST_Clear() for record session with PlaylistSupport=false for hSession=%d",hSession);
			status=ASMLIB_PLAYLIST_Clear(hSession);
			ASM_ERR_OK_GO(status);
		}
	}	

ASM_EXIT_POINT
	(void)ASMLIB_Session_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_DisconnectSourceSession(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS		status = ASM_COMMON_STATUS_OK;
	bool				bLocked = false;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	ASMLIB_SESSION		*pSession = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_DisconnectSourceSession");

	ASM_ERR_CHECK_RAISE(AsmlibSessionInterfaceInitCounter != 0U, status, ASM_COMMON_SESSION_STATUS_NOT_READY);

	status = ASMLIB_Session_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_Session_FindSession(hSession, &pSession);
	ASM_ERR_OK_GO(status);

	if(pSession != NULL)
	{
		status = ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType);
		ASM_ERR_OK_GO(status);

		ASM_ERR_CHECK_RAISE(eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK ,status, ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED);

		pSession->m_nSessionStateFlags |= ASMLIB_SESSION_STATE_FLAG_DISCONNECTED;

		status = ASMLIB_SESSION_ManagePlaylist(pSession,ASM_COMMON_SESSION_HANDLE_INVALID,false);
		ASM_ERR_OK_GO(status);
	}

	ASM_EXIT_POINT

	(void)ASMLIB_Session_Unlock(&bLocked, &status);
	return status;
}

/*===========================================================================*/

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_Session_DisableRelevantSessions(void)
{
	SYSTEM_STATUS					status = ASM_COMMON_STATUS_OK;
	uint32_t						i = 0U;
	ASMLIB_SESSION_TYPE				eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_Session_DisableRelevantSessions");
	ASM_LOG_FN_ENTRY();

	for(i = 0U; i<ASM_MAX_SESSIONS_NUMBER; i++)
	{
		if(AsmlibSessions[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			status = ASMLIB_MPL_API_GetSessionType(AsmlibSessions[i].m_hSession, &eSessionType);
			ASM_ERR_OK_GO(status);

			switch (eSessionType)
			{
			case E_ASMLIB_SESSION_TYPE_LIVE:
			case E_ASMLIB_SESSION_TYPE_RECORD:
				ASM_LOG_LOW_REPORT_1("disable session 0x%x", AsmlibSessions[i].m_hSession);


				AsmlibSessions[i].m_nSessionStateFlags &= ~((uint32_t)ASMLIB_SESSION_STATE_FLAG_ENABLED);

				status = ASMLIB_SESSION_ManagePlaylist(&(AsmlibSessions[i]),ASM_COMMON_SESSION_HANDLE_INVALID,false);
				ASM_ERR_OK_GO(status);

				break;

			default:
				/* do not disable playback session, all SAs will be skipped because of ATM disable */
				break;
			}
		}
	}

	ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_Session_EnableRelevantSessions(void)
{
	SYSTEM_STATUS					status = ASM_COMMON_STATUS_OK;
	uint32_t						i = 0U;
	ASMLIB_SHARED_SESSION_HANDLE	hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION_TYPE				eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASMLIB_Session_EnableRelevantSessions");

	ASM_LOG_FN_ENTRY();


	for(i = 0U; i<ASM_MAX_SESSIONS_NUMBER; i++)
	{
		if(AsmlibSessions[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			status = ASMLIB_MPL_API_GetSessionType(AsmlibSessions[i].m_hSession, &eSessionType);
			ASM_ERR_OK_GO(status);

			switch (eSessionType)
			{
			case E_ASMLIB_SESSION_TYPE_LIVE:
			case E_ASMLIB_SESSION_TYPE_RECORD:

				if(((eSessionType==E_ASMLIB_SESSION_TYPE_LIVE) && (enableLiveSessionStrategyOn)) ||
					((eSessionType==E_ASMLIB_SESSION_TYPE_RECORD) && (enableRecordSessionStrategyOn)))
				{

					ASM_LOG_LOW_REPORT_1("enable session 0x%x", AsmlibSessions[i].m_hSession);

					AsmlibSessions[i].m_nSessionStateFlags |= (uint32_t)ASMLIB_SESSION_STATE_FLAG_ENABLED;

					status = ASMLIB_SESSION_ManagePlaylist(&(AsmlibSessions[i]),ASM_COMMON_SESSION_HANDLE_INVALID,false);
					ASM_ERR_OK_GO(status);
					
					if ( ((AsmlibSessions[i].m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RESUMED)!= 0U) &&
						 ((AsmlibSessions[i].m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RUNNING)!= 0U))
					{
						status = ASMLIB_MPL_API_GetSharedSessionHandle(AsmlibSessions[i].m_hSession, &hSharedSession);
						ASM_ERR_OK_GO(status);

						status = ASMLIB_SD_Session_ChangeSessionState(hSharedSession, AsmlibSessions[i].m_hSession, 
																	  E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING);
						ASM_ERR_OK_GO(status);
					}					
				}
				break;

			default:
				/* playback session is not expected to be disabled */
				break;
			}
		}
	}

	ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);

	return status;
}
static SYSTEM_STATUS ASMLIB_Session_HandleSignalling(ASMLIB_SD_EVENT_EXT* pEvent)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	xint64_t latestSplicePosition = i64zero;
	bool storeLatestSplice = false;
	bool hasLatestSplice = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_Session_HandleSignalling");

	if(pEvent == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		if(SYSTEM_STATUS_IS_OK(pEvent->status))
		{
			switch(pEvent->signaling_data_ext.event_type_mask)
			{
			case ASM_SESSION_EVENT_TYPE_SPLICE_EVENT:
				status = ASMLIB_SO_StoreSpliceInfo(pEvent->hSharedSessionHandle, pEvent, &storeLatestSplice);
				ASM_ERR_OK_GO(status);

				if (storeLatestSplice)
				{
					status = ASMLIB_Session_StoreSpliceInfoPosition(pEvent->hSharedSessionHandle);
					ASM_ERR_OK_GO(status);			
				}
				break;
			case ASM_SESSION_EVENT_TYPE_RULES_EVENT:
				status = ASMLIB_SO_StoreRules(pEvent->hSharedSessionHandle, pEvent);
				ASM_ERR_OK_GO(status);
				break;
			case ASM_SESSION_EVENT_TYPE_INDEX_EVENT:
				status = ASMLIB_Session_GetSpliceInfoPosition(pEvent->hSharedSessionHandle, &hasLatestSplice, &latestSplicePosition);
				ASM_ERR_OK_GO(status);
				
				status = ASMLIB_SO_StoreIndex(pEvent->hSharedSessionHandle, pEvent, hasLatestSplice, &latestSplicePosition);
				ASM_ERR_OK_GO(status);
				break;
			case ASM_SESSION_EVENT_TYPE_INTERRUPT_EVENT:
				break;
			default:
				(void)ASMLIB_SD_FreeEvent(pEvent);
				status = ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED;
				break;
			}
		}
	}

ASM_EXIT_POINT
	return status;
}



/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_Session_Lock(bool *pbLocked)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_Session_Lock");

	*pbLocked = false;

	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = SYSTEMUTIL_THR_MutexLock(&ASMLIB_Session_Mutex);
	}

	if(SYSTEM_STATUS_IS_OK(status))
	{
		*pbLocked = true;
	}

	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_Session_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_Session_Unlock");

	if((SYSTEM_STATUS_IS_OK(status))&&(true == *pbLocked))
	{
		status = SYSTEMUTIL_THR_MutexUnlock(&ASMLIB_Session_Mutex);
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

/*lint -e818 the pEvent variable can be accessed in other callbacks, so it cannot be changed to const */
static void ASMLIB_SESSION_SD_SignalingCallback(ASMLIB_SD_CLIENT_ID nClientID,
												ASMLIB_SD_EVENT_EXT *pEvent)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_SD_SignalingCallback");

	ASM_LOG_LOW_REPORT_2("New event received: nClientID=%d, pEvent=%p", nClientID, pEvent);

	if(pEvent != NULL)
	{
		ASM_LOG_LOW_REPORT_6("hSharedSessionHandle = %d, status = 0x%x, asmlib_sd_event_buffer_handle = %p, match_counter=%d, match_id=%d, type = %d",
			pEvent->hSharedSessionHandle, pEvent->status, pEvent->asmlib_sd_event_buffer_handle,
			pEvent->signaling_data_ext.match_counter, pEvent->signaling_data_ext.match_id, 
			pEvent->signaling_data_ext.event_type_mask);
	}

	if(nClientID == AsmlibSdClientId)
	{
		status = ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_SESSION_SIGNALLING_RECEIVED, 
			&pEvent, sizeof(pEvent));
	}

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Message post failed status = 0x%x, ClaientID = %d, pEvent = %p", 
			status, nClientID, pEvent);
	}

	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	return;
}
/*lint +e818 the pEvent variable can be accessed in other callbacks, so it cannot be changed to const */


static SYSTEM_STATUS ASMLIB_Session_InitSession(ASMLIB_SESSION* pSession)
{
	if(pSession != NULL)
	{
		pSession->m_hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
		pSession->m_nLastStatus = ASM_COMMON_SESSION_STATUS_OK;
		pSession->m_pCallback = NULL;
		pSession->m_pUserData = NULL;
		pSession->m_nSessionStateFlags = ASMLIB_SESSION_STATE_FLAG_NONE;
		pSession->m_nSessionDestroyFlags = ASMLIB_SESSION_DESTROY_FLAG_NONE;
		return ASM_COMMON_SESSION_STATUS_OK;
	}
	else
	{
		return ASM_COMMON_SESSION_STATUS_FAILURE;
	}
}

static SYSTEM_STATUS ASMLIB_Session_FindSession(ASM_COMMON_SESSION_HANDLE hSession,
												ASMLIB_SESSION** ppSession)
{
	uint32_t i = 0U;
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_Session_FindSession");

	if((ppSession == NULL) || (hSession == ASM_COMMON_SESSION_HANDLE_INVALID))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		(*ppSession) = NULL;

		for(i = 0U; i<ASM_MAX_SESSIONS_NUMBER; i++)
		{
			if(AsmlibSessions[i].m_hSession == hSession)
			{
				(*ppSession) = &(AsmlibSessions[i]);
				break;
			}
		}

		if((*ppSession) == NULL)
		{
			status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
		}
	}
ASM_EXIT_POINT
	return status;
}

static SYSTEM_STATUS ASMLIB_Session_ObjectDestroyed(const ASM_SESSION_COMPLETION_DATA* pData,
													uint32_t nFlags)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASMLIB_SESSION* pSession = NULL;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION* pSharedRecordSession = NULL;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t i=0u;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	

	DIAG_DECLARE_FUNCTION("ASMLIB_Session_ObjectDestroyed");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("pData=%p", pData);

	if(pData == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_Session_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		ASM_LOG_LOW_REPORT_2("hSession=%d, Status = 0x%x", 
			pData->m_hSession, pData->m_nStatus);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(pData->m_nStatus));

		/* also if we did not find the session, we want to try to continue in the release version */
		status = ASMLIB_Session_FindSession(pData->m_hSession, &pSession);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

		if(pSession != NULL)
		{
			pSession->m_nSessionDestroyFlags |= nFlags;
			ASM_LOG_LOW_REPORT_1("m_nSessionDestroyFlags 0x%x", pSession->m_nSessionDestroyFlags);
			
			/* we should return the FIRST error status occured in the Free sequence */
			if(SYSTEM_STATUS_IS_OK(pSession->m_nLastStatus))
			{
				pSession->m_nLastStatus=pData->m_nStatus;
			}

			if(pSession->m_nSessionDestroyFlags == (ASMLIB_SESSION_DESTROY_FLAG_PLAYLIST |
				ASMLIB_SESSION_DESTROY_FLAG_FETCH | ASMLIB_SESSION_DESTROY_FLAG_LOOK_AHEAD))
			{
				status = ASMLIB_MPL_API_GetSharedSessionHandle(pData->m_hSession, &hSharedSession);
				ASM_ERR_OK_GO(status);

				/* SD session is not required for RB playback */
				status = ASMLIB_MPL_API_GetSessionType(pData->m_hSession, &eSessionType);
				ASM_ERR_OK_GO(status);
				if (eSessionType != E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
				{
					status = ASMLIB_SD_Session_Destroy(hSharedSession, pData->m_hSession);
					ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
				}

				if(SYSTEM_STATUS_IS_OK(pSession->m_nLastStatus))
				{
					pSession->m_nLastStatus=status;
				}

				/* look for record session shared to the destroyed session */
				status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession,  
					phSessions,&nSessionsNumber);
				ASM_ERR_OK_GO(status);

				for(i=0U; i<nSessionsNumber; i++)
				{
					if (phSessions[i]!=pData->m_hSession)/* not the destroyed session itself */
					{
						status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
						ASM_ERR_OK_GO(status);

						if (eSessionType==E_ASMLIB_SESSION_TYPE_RECORD)
						{
							status = ASMLIB_Session_FindSession(phSessions[i], &pSharedRecordSession);
							if(SYSTEM_STATUS_IS_OK(status) && (pSharedRecordSession!=NULL))
							{
								ASM_LOG_LOW_REPORT_2("Found record_session=%d to clear from hSharedSession=%d",
									phSessions[i],hSharedSession);
								status = ASMLIB_SESSION_ManagePlaylist(pSharedRecordSession,pData->m_hSession,true);
								if (status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
								{
									ASM_LOG_LOW_REPORT_1("playlist of shared session %d is already destroyed",	phSessions[i]);
								}
								else
								{
									ASM_ERR_OK_GO(status);
									if(ASMLIB_SESSION_IsPlaylistSupported(pSharedRecordSession,pData->m_hSession,true)==false)
									{
										status=ASMLIB_PLAYLIST_INTERNAL_Clear(phSessions[i]);
										ASM_LOG_WARNING_1("ASMLIB_PLAYLIST_INTERNAL_Clear returned status=0x%x",status);
									}
								}
							}
							status=ASM_COMMON_SESSION_STATUS_OK;

						} /*record*/
					} /*not itself*/	

				} /*for*/
				
				if(pSession->m_pCallback != NULL)
				{
					pSession->m_pCallback(pData->m_hSession, pSession->m_nLastStatus, pSession->m_pUserData);
				}

			}/* destroy flags */
		} /*session!=NULL*/
	} /*else*/
	ASM_EXIT_POINT
		(void)ASMLIB_Session_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return status;

}


static SYSTEM_STATUS ASMLIB_Session_SODestroyed(const ASM_SHARED_SESSION_COMPLETION_DATA* pData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	ASMLIB_SESSION* pSession = NULL;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_Session_SODestroyed");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("pData=%p", pData);

	if(pData == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASMLIB_Session_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		ASM_LOG_LOW_REPORT_2("hSharedSession=%d, Status = 0x%x", 
			pData->m_hSharedSession, pData->m_nStatus);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(pData->m_nStatus));

        status = ASMLIB_MPL_API_GetSharedSessions(pData->m_hSharedSession,phSessions,&nSessionsNumber);
        if((status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)||(status == ASM_COMMON_SESSION_STATUS_NOT_READY))
        {
            /*Note: The below warning print can be ignored as it just indicates that the shared session already destroyed or
              mpl session module already terminated and no need to take any action further.*/
            ASM_LOG_WARNING_1("%s already destroyed..!",((status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)?"Shared Session":"Mpl Session"));
            status = ASM_COMMON_SESSION_STATUS_OK;

            /*Exit from the function*/
            ASM_JMP_GO_S(!SYSTEM_STATUS_IS_OK(status));
        }
        ASM_ERR_OK_GO(status);

		for(i=0U; i<nSessionsNumber; i++)
		{
			status = ASMLIB_Session_FindSession(phSessions[i], &pSession);
			if(SYSTEM_STATUS_IS_OK(status))
			{
				/* we should return the FIRST error status occured in the Free sequence */
				if(SYSTEM_STATUS_IS_OK(pSession->m_nLastStatus))
				{
					pSession->m_nLastStatus=pData->m_nStatus;
				}

				pSession->m_nSessionDestroyFlags |= ASMLIB_SESSION_DESTROY_FLAG_PLAYLIST;

				if(pSession->m_nSessionDestroyFlags == (ASMLIB_SESSION_DESTROY_FLAG_PLAYLIST |
					ASMLIB_SESSION_DESTROY_FLAG_FETCH | ASMLIB_SESSION_DESTROY_FLAG_LOOK_AHEAD))
				{
					/* SD session is not required for RB playback */
					status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
					ASM_ERR_OK_GO(status);
					if (eSessionType != E_ASMLIB_SESSION_TYPE_RB_PLAYBACK)
					{
						status = ASMLIB_SD_Session_Destroy(pData->m_hSharedSession, phSessions[i]);
						if (status == ASM_COMMON_SESSION_STATUS_NOT_FOUND) {
							ASM_LOG_LOW_REPORT_0("SD session already destroyed");
							status = ASM_COMMON_SESSION_STATUS_OK;
						}
						else {
							ASM_ERR_OK_GO(status);
						}
					}

					if(SYSTEM_STATUS_IS_OK(pSession->m_nLastStatus))
					{
						pSession->m_nLastStatus=status;
					}

					if(pSession->m_pCallback != NULL)
					{
						pSession->m_pCallback(phSessions[i], pSession->m_nLastStatus, pSession->m_pUserData);
					}
				}
			}
		}
	}

ASM_EXIT_POINT
	(void)ASMLIB_Session_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;

}

static void ASMLIB_SESSION_FetchCanceled(ASM_COMMON_SESSION_HANDLE hSession, 
										 SYSTEM_STATUS nStatus, 
										 const void* pUserData)
{
	ASM_SESSION_COMPLETION_DATA data;

	data.m_hSession = hSession;
	data.m_nStatus = nStatus;
	data.m_pUserData = (void*)pUserData;

	(void)ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_SESSION_FETCH_CANCELED, &data, sizeof(data));
}

static void ASMLIB_SESSION_LookAheadStopped(ASM_COMMON_SESSION_HANDLE hSession, 
											SYSTEM_STATUS nStatus, 
											const void* pUserData)
{
	ASM_SESSION_COMPLETION_DATA data;

	data.m_hSession = hSession;
	data.m_nStatus = nStatus;
	data.m_pUserData = (void*)pUserData;

	(void)ASMLIB_PostMessage((uint32_t)E_ASMLIB_MSG_TYPE_SESSION_LOOK_AHEAD_STOPPED, &data, sizeof(data));
}

static bool ASMLIB_SESSION_IsPlaylistSupported(const ASMLIB_SESSION* pSession,ASM_COMMON_SESSION_HANDLE session_to_ignore,bool is_session_to_ignore_set)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	uint32_t nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t i = 0U;
	ASMLIB_SESSION_TYPE eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	bool bSupported = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_IsPlaylistSupported");

	ASM_LOG_FN_ENTRY();

	if(pSession == NULL)
	{
		ASM_LOG_ERROR_0("NULL pointer is supplied to the function!!!");
		return false;
	}
	ASM_LOG_LOW_REPORT_4("pSession=%p hSession=%d is_session_to_ignore_set=%d session_to_ignore=%d", pSession, pSession->m_hSession,is_session_to_ignore_set, session_to_ignore);

	ASM_LOG_LOW_REPORT_1("hSession=%d", pSession->m_hSession);

	status = ASMLIB_MPL_API_GetSessionType(pSession->m_hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	ASM_LOG_LOW_REPORT_1("eSessionType=%d", eSessionType);

	if((eSessionType != E_ASMLIB_SESSION_TYPE_RECORD) || 
		((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RB_SUPPORT) != 0U))
	{
		bSupported = true;
	}
	else
	{
		status = ASMLIB_MPL_API_GetSharedSessionHandle(pSession->m_hSession, &hSharedSession);
		ASM_ERR_OK_GO(status);

		status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions,&nSessionsNumber);
		ASM_ERR_OK_GO(status);

		for(i=0U; (i<nSessionsNumber) && (bSupported == false); i++)
		{
			if((is_session_to_ignore_set==false) || (session_to_ignore!=phSessions[i]))
			{
				status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
				ASM_ERR_OK_GO(status);

				if((eSessionType == E_ASMLIB_SESSION_TYPE_LIVE) ||
					(eSessionType == E_ASMLIB_SESSION_TYPE_RB_PLAYBACK))
				{
					bSupported = true;
				}
			}
		}
	}
	
ASM_EXIT_POINT
	ASM_LOG_LOW_REPORT_1("bSupported=%d", bSupported);
	ASM_LOG_FN_EXIT(status);
	return bSupported;
}


static SYSTEM_STATUS ASMLIB_SESSION_ManagePlaylist(const ASMLIB_SESSION* pSession,
												   ASM_COMMON_SESSION_HANDLE session_to_ignore,
												   bool is_session_to_ignore_set)
{
	SYSTEM_STATUS		 status = ASM_COMMON_SESSION_STATUS_OK;
	ASMLIB_SESSION_TYPE	 eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_ManagePlaylist");

	ASM_LOG_FN_ENTRY();

	if(pSession==NULL)
	{
		ASM_LOG_ERROR_0("NULL pointer is supplied to the function!!!");
		return ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}

	ASM_LOG_LOW_REPORT_4("pSession=%p hSession=%d session_to_ignore=%d is_set=%d",
		pSession, pSession->m_hSession, session_to_ignore, is_session_to_ignore_set);

	status = ASMLIB_MPL_API_GetSessionType(pSession->m_hSession, &eSessionType);
	ASM_ERR_OK_GO(status);

	if ((ASMLIB_SESSION_IsPlaylistSupported(pSession,session_to_ignore,is_session_to_ignore_set) == true) &&
		((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_DISCONNECTED) == 0U))

	{
		if((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_RESUMED)!=0U)
		{
			if( ((pSession->m_nSessionStateFlags & ASMLIB_SESSION_STATE_FLAG_ENABLED)!=0U) ||
				(eSessionType == E_ASMLIB_SESSION_TYPE_PLAYBACK))
			{
				status = ASMLIB_PLAYLIST_INTERNAL_SetManageFlags(pSession->m_hSession,
					ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED | 
					ASMLIB_PLAYLIST_MANAGE_FLAGS_SUBSTITUTION_ALLOWED);
				ASM_ERR_OK_GO(status);
			}
			else
			{
				status = ASMLIB_PLAYLIST_INTERNAL_SetManageFlags(pSession->m_hSession,
					ASMLIB_PLAYLIST_MANAGE_FLAGS_SUBSTITUTION_ALLOWED);
				ASM_ERR_OK_GO(status);

				status = ASMLIB_PLAYLIST_INTERNAL_ClearManageFlags(pSession->m_hSession,
					ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED);
				ASM_ERR_OK_GO(status);
			}
		}
		else
		{
			status = ASMLIB_PLAYLIST_INTERNAL_ClearManageFlags(pSession->m_hSession,
				ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED | 
				ASMLIB_PLAYLIST_MANAGE_FLAGS_SUBSTITUTION_ALLOWED);
			ASM_ERR_OK_GO(status);
		}
	}
	else
	{
		status = ASMLIB_PLAYLIST_INTERNAL_ClearManageFlags(pSession->m_hSession,
			ASMLIB_PLAYLIST_MANAGE_FLAGS_SPOTS_PROCESSING_ALLOWED | 
			ASMLIB_PLAYLIST_MANAGE_FLAGS_SUBSTITUTION_ALLOWED);
	}
	if ( status == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND)
	{
		ASM_LOG_LOW_REPORT_1("playlist of session %d is not available",	pSession->m_hSession);
	}
	else
	{
		ASM_ERR_OK_GO(status);
	}	

ASM_EXIT_POINT
	return status;
}

static SYSTEM_STATUS ASMLIB_Session_StoreSpliceInfoPosition(ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{	
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	ASMLIB_SESSION_TYPE		  eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	xint64_t 				  currentPosition = i64zero;
	uint32_t 				  nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t				  i=0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_Session_StoreSpliceInfoPosition");
	ASM_LOG_FN_ENTRY();

	status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber);
	ASM_ERR_OK_GO(status);

	/* look for the record session that this live is shared with */
	for(i = 0U; i<nSessionsNumber; i++)
	{
		ASM_LOG_LOW_REPORT_1(" session %d ", phSessions[i]);

		status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
		ASM_ERR_OK_GO(status);

		if (eSessionType == E_ASMLIB_SESSION_TYPE_RECORD) {

			ASM_LOG_LOW_REPORT_0("store current record position ");

			/* keep the current shrec recording position */
			status = ASM_MPL_INDEX_GetCurrentRecordingPosition(phSessions[i], &currentPosition);
			ASM_ERR_OK_GO(status);
			
			status = ASMLIB_MPL_API_SetMarkedRecordingPosition(phSessions[i], &currentPosition);
			ASM_ERR_OK_GO(status);
		}
	}
	
	ASM_EXIT_POINT
	return status;
}

static SYSTEM_STATUS ASMLIB_Session_GetSpliceInfoPosition(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
															bool     *pLatestSplice,
															xint64_t *pCurrentPosition)
{	
	SYSTEM_STATUS status = ASM_COMMON_PLAYLIST_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MAX_SESSIONS_NUMBER];
	ASMLIB_SESSION_TYPE		  eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
	uint32_t 				  nSessionsNumber = ASM_MAX_SESSIONS_NUMBER;
	uint32_t				  i=0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_Session_GetSpliceInfoPosition");
	ASM_LOG_FN_ENTRY();

	status = ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber);
	ASM_ERR_OK_GO(status);

	/* look for the record session that this live is shared with */
	for(i = 0U; i<nSessionsNumber; i++)
	{
		status = ASMLIB_MPL_API_GetSessionType(phSessions[i], &eSessionType);
		ASM_ERR_OK_GO(status);

		if (eSessionType == E_ASMLIB_SESSION_TYPE_RECORD) {
			status = ASMLIB_MPL_API_GetMarkedRecordingPosition(phSessions[i], pLatestSplice, pCurrentPosition);
			ASM_ERR_OK_GO(status);
		}
	}
	
	ASM_EXIT_POINT
	return status;
}

