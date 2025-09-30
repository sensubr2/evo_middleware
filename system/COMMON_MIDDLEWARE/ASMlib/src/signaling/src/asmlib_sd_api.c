/*
===========================================================================
Copyright (c) NDS Limited 2006

  P R O P R I E T A R Y  & C O N F I D E N T I A L
  
	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
	===========================================================================
*/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "asm_debug.h"
#include "asmlib_sd.h"
#include "asmlib_sd_common.h"
#include "asmlib_sd_conn_session.h"
#include "asmlib_sd_shared_session.h"
#include "asmlib_sd_shared_session_list.h"
#include "asmlib_sd_client_nfy.h"
#include "asmlib_sd_playback.h"
#include "asmlib_sd_reactor.h"
#include "asmlib_sd_os_port.h"
#include "asmlib_mpl_api.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/** @addtogroup SD_DATATYPES
* The following typedefs and definitions belong to group SD_DATATYPES
*  @{
*/

/** @}
* End of group belonging
*/

/*****************************************************************************\
\Constants
\*****************************************************************************/


/*****************************************************************************\
\Variables
\*****************************************************************************/
/* Keep the API sync */
sem_t      SdApiSyncSem; /* session API's*/
sem_t      SdRegisterSignalApiSyncSem;
sem_t      SdRegisterRaspApiSyncSem;
sem_t      SdSignalApiSyncSem;
sem_t      SdIndexApiSyncSem;
sem_t      SdFetchApiSyncSem;
static  SYSTEM_STATUS  SdApiStatus  = ASM_COMMON_STATUS_OK; /* API returned status */
static  SYSTEM_STATUS  SdSignalApiStatus  = ASM_COMMON_STATUS_OK; /* API signal returned status */
static  SYSTEM_STATUS  SdIndexApiStatus  = ASM_COMMON_STATUS_OK; /* API index returned status */
static  SYSTEM_STATUS  SdFetchApiStatus  = ASM_COMMON_STATUS_OK; /* API fetch returned status */
ASMLIB_COMPLETION_CALLBACK	  asmlib_run_level_clbk = NULL;

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
/* SD_REACTOR thread callbacks / Handlers */
static void ReactorOpenSessionCallback(
									   SD_REACTOR_NFY_DATA nfy_data);

static void ReactorCloseSessionCallback(
										SD_REACTOR_NFY_DATA nfy_data);

static void ReactorChangeSessionStateCallback(
									   SD_REACTOR_NFY_DATA nfy_data);


/* NFY Done functions */
static void ReactorNfyOpenedSession(
									const SD_REACTOR_OUT_PARAMS *p_params,
									SYSTEM_STATUS                return_status);

static void ReactorNfyClosedSession(
									const SD_REACTOR_OUT_PARAMS *p_params,
									SYSTEM_STATUS                return_status);

static void ClientNfyRegistered(
								const SD_CLIENT_OUT_PARAMS *p_params,
								const void                 *p_user_data,
								SYSTEM_STATUS               return_status);

static void ClientNfyUnRegistered(
								  const SD_CLIENT_OUT_PARAMS *p_params,
								  const void                 *p_user_data,
								  SYSTEM_STATUS               return_status);

static void ClientRaspNfyRegistered(
								const SD_CLIENT_OUT_PARAMS *p_params,
								const void                 *p_user_data,
								SYSTEM_STATUS               return_status);

static void ClientRaspNfyUnRegistered(
								const SD_CLIENT_OUT_PARAMS *p_params,
								const void                 *p_user_data,
								SYSTEM_STATUS               return_status);

static void PlaybackNfySessionRequestCompletion(
								  const SD_PLAYBACK_OUT_PARAMS *p_params,
								  const void                 *p_user_data,
								  SYSTEM_STATUS               return_status);

static void PlaybackNfyFetchRequestCompletion(
								  const SD_PLAYBACK_OUT_PARAMS *p_params,
								  const void                 *p_user_data,
								  SYSTEM_STATUS               return_status);


static void ReactorProceedSignalCallback( SD_REACTOR_NFY_DATA nfy_data);

static void ReactorProceedIndexCallback(SD_REACTOR_NFY_DATA nfy_data);

static uint32_t AsmlibSessionType2AsmSessionType(ASMLIB_SESSION_TYPE asmlib_session_type);

extern SYSTEM_STATUS HandleParseSpliceEvent( const SD_CONN_SESSION *p_this);

extern SYSTEM_STATUS HandleParseRulesEvent( const SD_CONN_SESSION *p_this);

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

SYSTEM_STATUS ASMLIB_SD_RunLevelRequest( ASMLIB_RunLevelState eRequestedState, 
										ASMLIB_COMPLETION_CALLBACK pCallBack,
										uint32_t nSubcomponentID)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SD_RunLevelRequest");
	
	ASM_LOG_LOW_REPORT_1("Start.ASMLIB_RunLevelState=%d",eRequestedState);
	
	if ((asmlib_run_level_clbk==NULL) || (asmlib_run_level_clbk!=pCallBack)) 
	{
		asmlib_run_level_clbk=pCallBack;
	}
	
	/* don't check prev. states, because DSM already did it */
	switch (eRequestedState) 
	{
	case ASMLIB_RunLevelStateInitialized:
		/* DSD_Init() was already called and completed, only send sync ASM_COMMON_STATUS_OK */
		stat=ASM_COMMON_STATUS_OK;
		break;
	case ASMLIB_RunLevelStatePrepared:
		stat=SD_COMMON_Prepare();
		break;
	case ASMLIB_RunLevelStateActive:
		break;
	case ASMLIB_RunLevelStateStandby:
		break;
	case ASMLIB_RunLevelStatePVR:
		break;
	case ASMLIB_RunLevelStateLowPower:
		break;
	case ASMLIB_RunLevelStateShutdown:
		/* ASMLIB_SD_Term() was already called and completed, only send sync ASM_COMMON_STATUS_OK */
		stat=ASM_COMMON_STATUS_OK; 
		break;
	default:
		stat = ASM_COMMON_STATUS_FAILURE;
		break;
	}  /* switch */
	
	ASM_LOG_LOW_REPORT_1("Finished.stat=0x%x",stat);
	return stat;
	
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SD_Init(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SD_Init");
	
	ASM_LOG_LOW_REPORT_0("ASMLIB_SD_Init called.");
	
	/* common initialization */
    status = SD_COMMON_Init();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    /*
	SD API should be synchronous, create a sync sem.
	Create locked, so the first call to any external API
	will block till the execution complete
    */
	status=SD_OS_PORT_CreateSemaphore(&SdApiSyncSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring SdApiSyncSem");
	status=SD_OS_PORT_AcquireSemaphore(&SdApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	status=SD_OS_PORT_CreateSemaphore(&SdRegisterRaspApiSyncSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring SdRegisterRaspApiSyncSem");
	status=SD_OS_PORT_AcquireSemaphore(&SdRegisterRaspApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	status=SD_OS_PORT_CreateSemaphore(&SdRegisterSignalApiSyncSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring SdRegisterSignalApiSyncSem");
	status=SD_OS_PORT_AcquireSemaphore(&SdRegisterSignalApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status=SD_OS_PORT_CreateSemaphore(&SdSignalApiSyncSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring SdSignalApiSyncSem");
	status=SD_OS_PORT_AcquireSemaphore(&SdSignalApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	status=SD_OS_PORT_CreateSemaphore(&SdIndexApiSyncSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring SdIndexApiSyncSem");
	status=SD_OS_PORT_AcquireSemaphore(&SdIndexApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status=SD_OS_PORT_CreateSemaphore(&SdFetchApiSyncSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring SdFetchApiSyncSem");
	status=SD_OS_PORT_AcquireSemaphore(&SdFetchApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	

	ASM_EXIT_POINT
		ASM_LOG_LOW_REPORT_1("Init Done. status=0x%x",status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SD_Term(void)
{
    SYSTEM_STATUS  status = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SD_Term");
	
	ASM_LOG_LOW_REPORT_0("ASMLIB_SD_Term called.");
    /* Terminate SD */
    status=SD_COMMON_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    ASM_LOG_HIGH_REPORT_0("Destroy semaphore SdApiSyncSem");
    status=SD_OS_PORT_DestroySemaphore(&SdApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	ASM_LOG_HIGH_REPORT_0("Destroy semaphore SdRegisterRaspApiSyncSem");
    status=SD_OS_PORT_DestroySemaphore(&SdRegisterRaspApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	ASM_LOG_HIGH_REPORT_0("Destroy semaphore SdRegisterSignalApiSyncSem");
    status=SD_OS_PORT_DestroySemaphore(&SdRegisterSignalApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	ASM_LOG_HIGH_REPORT_0("Destroy semaphore SdSignalApiSyncSem");
    status=SD_OS_PORT_DestroySemaphore(&SdSignalApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	ASM_LOG_HIGH_REPORT_0("Destroy semaphore SdIndexApiSyncSem");
    status=SD_OS_PORT_DestroySemaphore(&SdIndexApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    
	ASM_LOG_HIGH_REPORT_0("Destroy semaphore SdFetchApiSyncSem");
    status=SD_OS_PORT_DestroySemaphore(&SdFetchApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    
	ASM_LOG_LOW_REPORT_1("Term Done. return status = 0x%x", status);
	
	ASM_EXIT_POINT
		return status;
	
}

SYSTEM_STATUS ASMLIB_SD_Session_Create(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
									   ASM_COMMON_SESSION_HANDLE hSession)
{
	SD_REQUEST         req;
	SYSTEM_STATUS stat;
	ASMLIB_SESSION_TYPE eSessionType=E_ASMLIB_SESSION_TYPE_UNDEF;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SD_Session_Create");
	
	ASM_ERR_CHECK_RAISE((hSession != ASM_COMMON_SESSION_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);
	ASM_ERR_CHECK_RAISE((hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);
	
	stat=ASMLIB_MPL_API_GetSessionType(hSession,
		&eSessionType);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	ASM_ERR_AB((eSessionType==E_ASMLIB_SESSION_TYPE_LIVE) || 
		(eSessionType==E_ASMLIB_SESSION_TYPE_RECORD) ||
		(eSessionType==E_ASMLIB_SESSION_TYPE_PLAYBACK));
	
	if((eSessionType==E_ASMLIB_SESSION_TYPE_LIVE) || (eSessionType==E_ASMLIB_SESSION_TYPE_RECORD))
	{
		/* call reactor thread */
		req.tag = E_SD_REQ_OPEN_SESSION;
		/* shallow copy the input params */
		/*
		since the API is sync, and will not return till the
		operation is done, don't have to perform a deep copy.
		*/
		req.params.open_session.asm_shared_session_handle  = hSharedSession;
		req.params.open_session.asm_session_handle = hSession;
		req.params.open_session.asm_types_session_type = (ASM_TYPES_SESSION_TYPE)AsmlibSessionType2AsmSessionType(eSessionType);
		
		/* context switch to reactor thread */
		stat=SD_REACTOR_CallMeNow(ReactorOpenSessionCallback,
			NULL,
			&req,
			sizeof(req));
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	}
	/* playback */
	else
	{
		/* contains switch to Playback thread */
		stat=SD_PLAYBACK_OpenSession(hSharedSession,
			hSession,
			PlaybackNfySessionRequestCompletion);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	}
	
	/* acquire api sem - block return till the connection is opened */
	ASM_LOG_HIGH_REPORT_3("add session=%lu eSessionType=%d to shared_session=%lu. acquire sem.", 
		hSession, eSessionType, hSharedSession);
	ASM_LOG_LOW_REPORT_0("Aquiring SdApiSyncSem");
	stat=SD_OS_PORT_AcquireSemaphore(&SdApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	/* sanity check on the response */
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SdApiStatus));
	
	ASM_EXIT_POINT
		
	if (!SYSTEM_STATUS_IS_OK(stat)) 
	{
		SdApiStatus = stat;
	}
	ASM_LOG_LOW_REPORT_3("Done. hSession=%lu to hSharedSession=%lu, status=0x%x", 
		hSession, hSharedSession, SdApiStatus);
	return SdApiStatus;
	
}

SYSTEM_STATUS ASMLIB_SD_Session_ChangeSessionState(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
												   ASM_COMMON_SESSION_HANDLE hSession,
												   ASMLIB_SD_ASM_SESSION_STATE eSessionState)
{
	SD_REQUEST         req;
	SYSTEM_STATUS stat=ASM_COMMON_STATUS_OK;
	ASMLIB_SESSION_TYPE eSessionType=E_ASMLIB_SESSION_TYPE_UNDEF;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SD_Session_ChangeSessionState");
	
	ASM_ERR_CHECK_RAISE((hSession != ASM_COMMON_SESSION_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);
	ASM_ERR_CHECK_RAISE((hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);
	
	stat=ASMLIB_MPL_API_GetSessionType(hSession,
		&eSessionType);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	ASM_ERR_AB((eSessionType==E_ASMLIB_SESSION_TYPE_LIVE) || 
		(eSessionType==E_ASMLIB_SESSION_TYPE_RECORD) ||
		(eSessionType==E_ASMLIB_SESSION_TYPE_PLAYBACK));
	
	if((eSessionType==E_ASMLIB_SESSION_TYPE_LIVE) || (eSessionType==E_ASMLIB_SESSION_TYPE_RECORD))
	{
		/* call reactor thread */
		req.tag = E_SD_REQ_CHANGE_SESSION_STATUS;
		/* shallow copy the input params */
		/*
		since the API is sync, and will not return till the
		operation is done, don't have to perform a deep copy.
		*/
		req.params.change_session_state.hSharedSession  = hSharedSession;
		req.params.change_session_state.hSession = hSession;
		req.params.change_session_state.eSessionState    = eSessionState;
		
		/* context switch to reactor thread */
		stat=SD_REACTOR_CallMeNow(ReactorChangeSessionStateCallback,
			NULL,
			&req,
			sizeof(req));
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
		
	}
	/* playback */
	else
	{
		/* contains switch to Playback thread */
		stat=SD_PLAYBACK_ChangeSessionState(hSharedSession,
			hSession,
			eSessionState,
			PlaybackNfySessionRequestCompletion);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	}
	
	/* acquire api sem - block return till the connection is opened */
	ASM_LOG_HIGH_REPORT_3("Change state of session=%lu shared_session=%lu state=%s. acquire sem.", 
		hSession, hSharedSession, ASMLIB_SD_ASM_SESSION_STATE_2_STR(eSessionState));
	ASM_LOG_LOW_REPORT_0("Aquiring SdApiSyncSem");
	stat=SD_OS_PORT_AcquireSemaphore(&SdApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	/* sanity check on the response */
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(SdApiStatus));
	
	ASM_EXIT_POINT
		
	if (!SYSTEM_STATUS_IS_OK(stat)) 
	{
		SdApiStatus = stat;
	}
	ASM_LOG_LOW_REPORT_3("Done. hSession=%lu to hSharedSession=%lu, status=0x%x", 
		hSession, hSharedSession, SdApiStatus);
	return SdApiStatus;
}


SYSTEM_STATUS ASMLIB_SD_ProcessSectionData(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										   ASM_COMMON_SESSION_HANDLE hSession,
										   ASM_SESSION_EVENT_TYPE eEventType,
										   uint8_t *pSectionData, 
										   uint32_t nSectionLength)
{
	SD_REQUEST         req;
	SYSTEM_STATUS stat=ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SD_ProcessSectionData");
	
	ASM_ERR_CHECK_RAISE((hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);
	ASM_ERR_CHECK_RAISE((hSession != ASM_COMMON_SESSION_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);
	ASM_ERR_CHECK_RAISE((pSectionData!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	/* call reactor thread */
	
	req.tag = E_SD_REQ_PROCEED_NEW_SIGNAL;
	
	/* shallow copy the input params */
	/*
	since the API is sync, and will not return till the
	operation is done, don't have to perform a deep copy.
	*/
	req.params.proceed_new_signal.eEventType  = eEventType;
	req.params.proceed_new_signal.hSession = hSession;
	req.params.proceed_new_signal.hSharedSession = hSharedSession;
	req.params.proceed_new_signal.pSectionData = pSectionData;
	req.params.proceed_new_signal.nSectionLength = nSectionLength;
	
	/* context switch to reactor thread */
	stat=SD_REACTOR_CallMeNow(ReactorProceedSignalCallback,
		NULL,
		&req,
		sizeof(req));
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	/* acquire api sem - block return till the connection is opened */
	ASM_LOG_HIGH_REPORT_2("Processing signal for hSession=%lu SharedS=%lu. acquire sem.", 
		hSession, hSharedSession);
	ASM_LOG_LOW_REPORT_0("Aquiring SdSignalApiSyncSem");
	stat=SD_OS_PORT_AcquireSemaphore(&SdSignalApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	ASM_EXIT_POINT

	if(!SYSTEM_STATUS_IS_OK(stat))
	{
		SdSignalApiStatus=stat;
	}
	ASM_LOG_LOW_REPORT_3("Done. hSession=%lu SharedS=%lu, status=0x%x", 
		hSession, hSharedSession, SdSignalApiStatus);
	return SdSignalApiStatus;
		
}

SYSTEM_STATUS ASMLIB_SD_ProcessIndexData(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										 ASM_COMMON_SESSION_HANDLE hSession,
										 ASM_INDEX_EVENT_TYPE eEventType,
										 xint64_t nIndexTimeOffset,
										 xint64_t nPacketNumber)
{
	SD_REQUEST         req;
	SYSTEM_STATUS stat=ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SD_ProcessIndexData");
	
	ASM_ERR_CHECK_RAISE((hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);
	ASM_ERR_CHECK_RAISE((hSession != ASM_COMMON_SESSION_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);
	
	/* call reactor thread */
	
	req.tag = E_SD_REQ_PROCEED_RASP_EVENT;
	
	/* shallow copy the input params */
	/*
	since the API is sync, and will not return till the
	operation is done, don't have to perform a deep copy.
	*/
	req.params.rasp_event.hSession = hSession;
	req.params.rasp_event.hSharedSession = hSharedSession;
	req.params.rasp_event.detected_time = nIndexTimeOffset;
	req.params.rasp_event.packet_number = nPacketNumber;	
	req.params.rasp_event.eEventType = eEventType;
	
	/* context switch to reactor thread */
	stat=SD_REACTOR_CallMeNow(ReactorProceedIndexCallback,
		NULL,
		&req,
		sizeof(req));
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	/* acquire api sem - block return till the connection is opened */
	ASM_LOG_HIGH_REPORT_2("Processing index for hSession=%lu SharedS=%lu. acquire sem.", 
		hSession, hSharedSession);
	ASM_LOG_LOW_REPORT_0("Aquiring SdIndexApiSyncSem");
	stat=SD_OS_PORT_AcquireSemaphore(&SdIndexApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	ASM_EXIT_POINT
		
	if(!SYSTEM_STATUS_IS_OK(stat))
	{
		SdIndexApiStatus=stat;
	}
	ASM_LOG_LOW_REPORT_3("Done. hSession=%lu SharedS=%lu, status=0x%x", 
		hSession, hSharedSession, SdIndexApiStatus);
	return SdIndexApiStatus;
	
}

bool ASMLIB_SD_IsClosePTSPoint(const xint64_t* pnPts1, const xint64_t* pnPts2)
{
        xint64_t nDiff64 = i64zero;
        uint32_t nAllowedDiff = 0U;
        uint32_t nLow32bDiff = 0U;
	xint64_t ptsInMs = SD_GetAsmlibPtsInMilliSecond();

	DIAG_DECLARE_FUNCTION("ASMLIB_SD_IsClosePTSPoint");
        if(xint64_t_cmp(pnPts1, pnPts2)==0)
        {
		ASM_LOG_HIGH_REPORT_0("PTS Close"); 
                return true;
        }
        else
        {
                if(xint64_t_cmp(pnPts1, pnPts2) > 0)
                {
                        nDiff64 = xint64_t_sub(pnPts1, pnPts2);
                }
                else
                {
                        nDiff64 = xint64_t_sub(pnPts2, pnPts1);
                }

                nAllowedDiff = xint64_t_low(&ptsInMs);

                nAllowedDiff *= SD_GetAsmMaxSpotDurationDifference();

                nLow32bDiff = xint64_t_low(&nDiff64);

                if((xint64_t_high(&nDiff64) != 0) || (nLow32bDiff > nAllowedDiff))
                {
			ASM_LOG_HIGH_REPORT_0("PTS Not Close"); 
                        return false;
                }
                else
                {
			ASM_LOG_HIGH_REPORT_0("PTS Close"); 
                        return true;
                }
        }
}

static void ReactorProceedSignalCallback(SD_REACTOR_NFY_DATA nfy_data)
{
	SYSTEM_STATUS return_status = ASM_COMMON_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE hSession;
	ASM_SESSION_EVENT_TYPE eEventType;
	uint8_t *pSectionData;
	uint32_t nSectionLength;
	SD_SHARED_SESSION         *p_session = NULL;
	SD_CONN_SESSION      *p_this = NULL;
	SD_REQUEST             *p_req       = NULL;
    SD_REQ_PROCEED_NEW_SIGNAL *p_new_signal= NULL;
	ASM_SESSION_EVENT_TYPE       existing_data_types = ASM_SESSION_EVENT_TYPE_UNDEF;
	
	DIAG_DECLARE_FUNCTION("ReactorProceedSignalCallback");
	
	/* sanity checks */
    ASM_ERR_CHECK_RAISE((nfy_data.type == E_SD_REACTOR_NFY_TYPE_NFY_REQUESTED),return_status,ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE((nfy_data.data.nfy_requested_data.arg_size == sizeof(SD_REQUEST)),return_status,ASM_COMMON_STATUS_FAILURE);
	
    p_req = (SD_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;
    ASM_ERR_CHECK_RAISE((p_req->tag == E_SD_REQ_PROCEED_NEW_SIGNAL),return_status,ASM_COMMON_STATUS_FAILURE);
	
    p_new_signal = &p_req->params.proceed_new_signal;
	hSession = p_new_signal->hSession;
	eEventType = p_new_signal->eEventType;
	pSectionData = p_new_signal->pSectionData;
	nSectionLength = p_new_signal->nSectionLength;
	
	/* validate that the given session is already exist in DSD */
	p_session = SD_SHARED_SESSION_LIST_GetSharedSessionByConnSession(hSession);
	if (p_session == NULL)
	{
		ASM_LOG_ERROR_1("Signal recieved for session=%d before DSD session created!",hSession);
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
	}
	p_this = SD_SHARED_SESSION_GetSessionByConnSession(p_session,hSession);
	if (p_this == NULL)
	{
		ASM_LOG_ERROR_1("Signal recieved for session=%d before DSD session created!",hSession);
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
	}
		
	/* if the connection is not the active one or in suspended state, don't proceed */
	if ((p_this->is_active == false) || (p_this->session_state!=E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING))
	{
		ASM_LOG_LOW_REPORT_3("Signal recieved for not active/suspended session=%d.active=%d,session_state=%d.",
			hSession,p_this->is_active,p_this->session_state);
		ASM_JMP_GO_S((p_this->is_active==true) && (p_this->session_state==E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING));
	}
	
	if ((p_this->is_active == true) && (p_this->session_state==E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING))
	{
		return_status = SD_PARSER_AttachRawBuffer(
			p_this->p_parser,
			eEventType,
			pSectionData,
			nSectionLength,
			&existing_data_types);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(return_status));
		
		ASM_LOG_LOW_REPORT_3("conn_session=%lu, eEventType=0x%x, existing data_type=0x%x",
			hSession,
			eEventType,
			existing_data_types);
		
		if ((uint32_t)existing_data_types & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)
		{   
			return_status = HandleParseRulesEvent(p_this);
			ASM_ERR_GO(SYSTEM_STATUS_IS_OK(return_status));
		}
		if ((uint32_t)existing_data_types & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)
		{
			return_status = HandleParseSpliceEvent(p_this);
			ASM_ERR_GO(SYSTEM_STATUS_IS_OK(return_status));
		}
	}
	
	ASM_EXIT_POINT
		
		SdSignalApiStatus = return_status;
	if ((p_this!= NULL) &&(p_this->p_parser->p_raw_buffer!=NULL))
	{
		return_status=SD_PARSER_DettachRawBuffer(p_this->p_parser);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(return_status));
	}
	
	ASM_LOG_LOW_REPORT_1("SdSignalApiStatus=0x%x, Releasing SdSignalApiSyncSem",SdSignalApiStatus);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&SdSignalApiSyncSem)));
	return;
	
}

/* can be called only for record session */
static void ReactorProceedIndexCallback(SD_REACTOR_NFY_DATA nfy_data)
{
	SYSTEM_STATUS return_status = ASM_COMMON_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE hSession;
	SD_SHARED_SESSION         *p_session = NULL;
	SD_CONN_SESSION      *p_this = NULL;
	SD_REQUEST             *p_req       = NULL;
    SD_REQ_RASP_EVENT *p_new_index= NULL;
	xint64_t nIndexTimeOffset;
	xint64_t nPacketNumber;
	ASM_INDEX_EVENT_TYPE eEventType;
	
	DIAG_DECLARE_FUNCTION("ReactorProceedIndexCallback");
	
	/* sanity checks */
    ASM_ERR_CHECK_RAISE((nfy_data.type == E_SD_REACTOR_NFY_TYPE_NFY_REQUESTED),return_status,ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE((nfy_data.data.nfy_requested_data.arg_size == sizeof(SD_REQUEST)),return_status,ASM_COMMON_STATUS_FAILURE);
	
    p_req = (SD_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;
    ASM_ERR_CHECK_RAISE((p_req->tag == E_SD_REQ_PROCEED_RASP_EVENT),return_status,ASM_COMMON_STATUS_FAILURE);
	
    p_new_index = &p_req->params.rasp_event;
	hSession = p_new_index->hSession;
	nIndexTimeOffset = p_new_index->detected_time;
	nPacketNumber = p_new_index->packet_number;
	eEventType = p_new_index->eEventType;

	ASM_ERR_CHECK_RAISE(((eEventType==ASM_INDEX_EVENT_TYPE_RASP_EVENT) || (eEventType==ASM_INDEX_EVENT_TYPE_APPEND_EVENT)),return_status,ASM_COMMON_STATUS_FAILURE);
	
	/* validate that the given session already exists in DSD */
	p_session = SD_SHARED_SESSION_LIST_GetSharedSessionByConnSession(hSession);
	if (p_session == NULL)
	{
		ASM_LOG_ERROR_1("Index recieved for session=%d before DSD session created!",hSession);
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
	}
	p_this = SD_SHARED_SESSION_GetSessionByConnSession(p_session,hSession);
	if (p_this == NULL)
	{
		ASM_LOG_ERROR_1("Index recieved for session=%d before DSD session created!",hSession);
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
	}
		
	/* if the connection is in suspended state, don't proceed */
	if (p_this->session_state!=E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING)
	{
		ASM_LOG_LOW_REPORT_3("Index recieved for not suspended session=%d.active=%d,session_state=%d.",
			hSession,p_this->is_active,p_this->session_state);
		ASM_JMP_GO_S(p_this->session_state==E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING);
	}

	
	if (eEventType==ASM_INDEX_EVENT_TYPE_RASP_EVENT) 
	{
		if (p_session->discard_next_rasp == true)
		{
			ASM_LOG_WARNING_0("Discard this RASP event due to overlapping previous splice point");
			p_session->discard_next_rasp = false;
			ASM_JMP_GO_S(0);
		}
		/* call index module "new_rasp_event" */
		return_status = SD_INDEX_NewIndexEvent(p_session,
			hSession, 
			nIndexTimeOffset,
			nPacketNumber);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(return_status));
	}
	else
	{
		/* call index module "new_append_event" */
		return_status = SD_INDEX_NewAppendEvent(p_session,
			hSession, 
			nIndexTimeOffset,
			nPacketNumber);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(return_status));
	}

	ASM_EXIT_POINT
		
	SdIndexApiStatus = return_status;
	
	ASM_LOG_LOW_REPORT_1("SdIndexApiStatus=0x%x, Releasing SdIndexApiSyncSem",SdIndexApiStatus);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&SdIndexApiSyncSem)));
	return;
	
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SD_Session_Destroy(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
										ASM_COMMON_SESSION_HANDLE hSession)
{
	SD_REQUEST         req;
	SYSTEM_STATUS stat;
	ASMLIB_SESSION_TYPE eSessionType=E_ASMLIB_SESSION_TYPE_UNDEF;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_SD_Session_Destroy");
	
    ASM_LOG_LOW_REPORT_2("hSession=%lu hSharedSession=%lu", 
		hSession, hSharedSession);
	
	ASM_ERR_CHECK_RAISE((hSession != ASM_COMMON_SESSION_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);
	ASM_ERR_CHECK_RAISE((hSharedSession != ASMLIB_SHARED_SESSION_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);
	
	stat=ASMLIB_MPL_API_GetSessionType(hSession,
		&eSessionType);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	ASM_ERR_AB((eSessionType==E_ASMLIB_SESSION_TYPE_LIVE) || 
		(eSessionType==E_ASMLIB_SESSION_TYPE_RECORD) ||
		(eSessionType==E_ASMLIB_SESSION_TYPE_PLAYBACK));
	
	if((eSessionType==E_ASMLIB_SESSION_TYPE_LIVE) || (eSessionType==E_ASMLIB_SESSION_TYPE_RECORD))
	{
		req.tag = E_SD_REQ_CLOSE_SESSION;
		
		/* copy the input params */
		req.params.close_session.asm_session_handle = hSession;
		req.params.close_session.asm_shared_session_handle = hSharedSession;
		
		/* context switch to reactor thread */
		stat=SD_REACTOR_CallMeNow(ReactorCloseSessionCallback,
			NULL,
			&req,
			sizeof(req));
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
		
	}
	/* playback */
	else
	{
		/* contains switch to Playback thread */
		stat=SD_PLAYBACK_CloseSession(hSharedSession,
			hSession,
			PlaybackNfySessionRequestCompletion);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	}
	
	/* acquire api sem - block return till the connection is closed */
	ASM_LOG_HIGH_REPORT_2("Removed hSession=%lu from hSharedSession=%lu. acquire sem.", 
		hSession,hSharedSession);
	ASM_LOG_LOW_REPORT_0("Aquiring SdApiSyncSem");
	stat=SD_OS_PORT_AcquireSemaphore(&SdApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

	/* sanity check on the response */
	if (SdApiStatus != ASM_COMMON_STATUS_OK)
	{
		ASM_LOG_LOW_REPORT_3("Failed to remove hSession=%lu from hSharedSession=%lu, status=%d. "
			"NOTE: The session might not exist/last session in shared and client didnt release buffer.",
			hSession,
			hSharedSession,
			SdApiStatus);
	}
	
	ASM_EXIT_POINT

	if (!SYSTEM_STATUS_IS_OK(stat)) 
	{
		SdApiStatus = stat;
	}
	
    ASM_LOG_LOW_REPORT_3("Done. hSession=%lu hSharedSession=%lu, status=0x%x", 
		hSession, hSharedSession, SdApiStatus);
	
	return SdApiStatus;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SD_RegisterSignalingCallback(
												  ASMLIB_SD_SDNFY_SignalingCallback   pCallbackFunc,
												  ASMLIB_SD_CLIENT_ID             *phClientHandle)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASMLIB_SD_RegisterSignalingCallback");
	
	ASM_LOG_LOW_REPORT_0("Start.");
	
	ASM_ERR_CHECK_RAISE((phClientHandle!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    /* call contains context switch to SD_Client_Nfy thread */
    stat=SD_CLIENT_NFY_Register(pCallbackFunc,
		phClientHandle,
		ClientNfyRegistered);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	
    /* acquire api sem - block return till the connection is closed */
    ASM_LOG_HIGH_REPORT_0("reg callback. acquire sem.");
	ASM_LOG_LOW_REPORT_0("Aquiring SdRegisterSignalApiSyncSem");
    stat=SD_OS_PORT_AcquireSemaphore(&SdRegisterSignalApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
    /* sanity check on the response */
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(SdApiStatus));
	
	ASM_EXIT_POINT
		
	if (!SYSTEM_STATUS_IS_OK(stat)) 
	{
		SdApiStatus = stat;
	}
	
	return SdApiStatus;

}
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SD_RegisterRASPRecievedCallback(ASMLIB_SD_SDNFY_RaspCallback   pCallbackFunc,
													 ASMLIB_SD_CLIENT_ID             *phClientHandle)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	
    DIAG_DECLARE_FUNCTION("ASMLIB_SD_RegisterRASPRecievedCallback");
	
	ASM_LOG_LOW_REPORT_0("Start.");
	
	ASM_ERR_CHECK_RAISE((phClientHandle!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    /* call contains context switch to SD_Client_Nfy thread */
    stat=SD_CLIENT_NFY_RegisterRaspNFy(pCallbackFunc,
		phClientHandle,
		ClientRaspNfyRegistered);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	
    /* acquire api sem - block return till the connection is closed */
    ASM_LOG_HIGH_REPORT_0("reg callback. acquire sem.");
	ASM_LOG_LOW_REPORT_0("Aquiring SdRegisterRaspApiSyncSem");
    stat=SD_OS_PORT_AcquireSemaphore(&SdRegisterRaspApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
    /* sanity check on the response */
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SdApiStatus));
	
	ASM_EXIT_POINT
		
		if (!SYSTEM_STATUS_IS_OK(stat)) 
		{
			SdApiStatus = stat;
		}
		
		return SdApiStatus;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SD_FreeEvent(const ASMLIB_SD_EVENT_EXT                 *pEvent)
{
    DIAG_DECLARE_FUNCTION("ASMLIB_SD_FreeEvent");

	ASM_LOG_LOW_REPORT_1("pEvent=%p",pEvent);
	if(pEvent != NULL)
	{
		ASM_LOG_LOW_REPORT_6("hSharedSessionHandle = %d, status = 0x%x, asmlib_sd_event_buffer_handle = %p, match_counter=%d, match_id=%d, type = %d",
			pEvent->hSharedSessionHandle, pEvent->status, pEvent->asmlib_sd_event_buffer_handle,
			pEvent->signaling_data_ext.match_counter, pEvent->signaling_data_ext.match_id, pEvent->signaling_data_ext.event_type_mask);
	}
	else
	{
		ASM_LOG_ERROR_0("pEvent=NULL!");
		return ASM_COMMON_STATUS_FAILURE;
	}
    /* call contains context switch to SD_Client_Nfy thread */
    return SD_CLIENT_NFY_ReadDone(
		(ASMLIB_SD_EVENT *)pEvent->asmlib_sd_event_buffer_handle); /*lint !e740 expose general data type since ASMLIB_SD_EVENT is internal */
	
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SD_UnRegisterSignalingCallback(
													ASMLIB_SD_CLIENT_ID             hClientHandle)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASMLIB_SD_UnRegisterSignalingCallback");
	
    stat=SD_CLIENT_NFY_UnRegister(hClientHandle,
			     ClientNfyUnRegistered);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
    /* acquire api sem - block return till the connection is closed */
    ASM_LOG_HIGH_REPORT_0("unreg callback. acquire sem.");
	ASM_LOG_LOW_REPORT_0("Aquiring SdRegisterSignalApiSyncSem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_AcquireSemaphore(&SdRegisterSignalApiSyncSem)));
	
    /* sanity check on the response */
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(SdApiStatus));
	
	ASM_EXIT_POINT

	if(!SYSTEM_STATUS_IS_OK(stat))
	{
		SdApiStatus = stat;
	}
	return SdApiStatus;
}
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SD_UnRegisterRASPRecievedCallback(
													ASMLIB_SD_CLIENT_ID             hClientHandle)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASMLIB_SD_UnRegisterRASPRecievedCallback");
	
    stat=SD_CLIENT_NFY_UnRegisterRaspNFy(hClientHandle,
			     ClientRaspNfyUnRegistered);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
    /* acquire api sem - block return till the connection is closed */
    ASM_LOG_HIGH_REPORT_0("unreg callback. acquire sem.");
	ASM_LOG_LOW_REPORT_0("Aquiring SdRegisterRaspApiSyncSem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_AcquireSemaphore(&SdRegisterRaspApiSyncSem)));
	
    /* sanity check on the response */
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SdApiStatus));
	
	ASM_EXIT_POINT

	if(!SYSTEM_STATUS_IS_OK(stat))
	{
		SdApiStatus = stat;
	}
	return SdApiStatus;
}
SYSTEM_STATUS ASMLIB_SD_FetchDataAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
											xint64_t				requested_position_by_milli_sec,
											bool isForceReadFromDisk,
											bool isMonitorOn,
											ASMLIB_SD_FETCH_RETURN_DATA_ORDER eReturnedDataOrder,
											ASMLIB_SD_SDNFY_RequestCompletedNfy completeClbk,
											ASMLIB_SD_SDNFY_FetchDataNfy dataNfyClbk,
											ASMLIB_SD_FETCH_REQUEST_HANDLE *hRequest)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASMLIB_SD_FetchDataAtPosition");
	
	ASM_ERR_CHECK_RAISE((hRequest!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	/* call playback function which contains context switch to playback thread */
    stat=SD_PLAYBACK_FetchDataAtPosition(hSession,
		requested_position_by_milli_sec,
		isForceReadFromDisk,
		isMonitorOn,
		eReturnedDataOrder,
		completeClbk,
		dataNfyClbk,
		PlaybackNfyFetchRequestCompletion,
		hRequest);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
    /* acquire fetch api sem - block return till the fetch handle is allocated in playback module */
    ASM_LOG_HIGH_REPORT_0("fetch request. acquire sem.");
	ASM_LOG_LOW_REPORT_0("Aquiring SdFetchApiSyncSem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_AcquireSemaphore(&SdFetchApiSyncSem)));
	
	ASM_LOG_LOW_REPORT_2("Done. Fetch request: hRequest=%d status=0x%x",
		   *hRequest,
		   SdFetchApiStatus);
	
    /* sanity check on the response */
    ASM_ERR_AB(SdFetchApiStatus==ASM_COMMON_STATUS_ASYNCHRONOUS);
	
	ASM_EXIT_POINT

	if(!SYSTEM_STATUS_IS_OK(stat))
	{
		SdFetchApiStatus = stat;
	}
	return SdFetchApiStatus;
	
}

SYSTEM_STATUS ASMLIB_SD_FetchDataByHandle(ASM_COMMON_SESSION_HANDLE hSession,
										  ASMLIB_METADATA_INDEX hMetadataIndex,
										  ASMLIB_FETCH_DIRECTION eFetchDirection,
										  bool isForceReadFromDisk,
										  bool isMonitorOn,
										  uint32_t uncompleted_spot_match_id,
										  xint64_t prev_point_time_offset,
										  xint64_t prev_point_pts,
										  ASMLIB_SD_FETCH_RETURN_DATA_ORDER eReturnedDataOrder,							
										  ASMLIB_SD_SDNFY_RequestCompletedNfy completeClbk,
										  ASMLIB_SD_SDNFY_FetchDataNfy dataNfyClbk,
										  ASMLIB_SD_FETCH_REQUEST_HANDLE *hRequest)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	
    DIAG_DECLARE_FUNCTION("ASMLIB_SD_FetchDataByHandle");
	
	ASM_ERR_CHECK_RAISE((hRequest!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	
	/* call playback function which contains context switch to playback thread */
	stat=SD_PLAYBACK_FetchDataByHandle(hSession,
		hMetadataIndex,
		eFetchDirection,
		isForceReadFromDisk,
		isMonitorOn,
		uncompleted_spot_match_id,
		prev_point_time_offset,
		prev_point_pts,
		eReturnedDataOrder,
		completeClbk,
		dataNfyClbk,
		PlaybackNfyFetchRequestCompletion,
		hRequest);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
    /* acquire fetch api sem - block return till the fetch handle is allocated in playback module */
    ASM_LOG_HIGH_REPORT_0("fetch request. acquire sem.");
	ASM_LOG_LOW_REPORT_0("Aquiring SdFetchApiSyncSem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_AcquireSemaphore(&SdFetchApiSyncSem)));
	
	ASM_LOG_LOW_REPORT_2("Done. Fetch request: hRequest=%d status=0x%x",
		*hRequest,
		SdFetchApiStatus);
	
    /* sanity check on the response */
    ASM_ERR_AB(SdFetchApiStatus==ASM_COMMON_STATUS_ASYNCHRONOUS);
	
	ASM_EXIT_POINT

	if(!SYSTEM_STATUS_IS_OK(stat))
	{
		SdFetchApiStatus = stat;
	}
	return SdFetchApiStatus;
}

SYSTEM_STATUS ASMLIB_SD_FetchCancel(ASM_COMMON_SESSION_HANDLE hSession,
									ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	
    DIAG_DECLARE_FUNCTION("ASMLIB_SD_FetchCancel");
	
	ASM_ERR_AB(hRequest!=ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID);
	
	/* the call is sync. */
	stat=SD_PLAYBACK_FetchCancel(hSession,
		hRequest);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	ASM_EXIT_POINT

	ASM_LOG_LOW_REPORT_1("Done. status=0x%x", stat);

	return stat;

}


 
/*****************************************************************************\
\Private Functions
\*****************************************************************************/
/**
* @brief Handle open connection request in SD_REACTOR thread.
*        If the connection is related to other connections that are already 
*        opened, the new connection is added to the same session.
*        If not, also a session is being opened.
*        Initiated by SD_OpenConnection
* @pre ASMLIB_SD_Init
*
* @param nfy_data input structure to reactor thread to handle the request 
*
* @temporal asynchronous, long
* @sa SD_OpenConnection, ReactorNfyOpened
*/
static void ReactorOpenSessionCallback(
									   SD_REACTOR_NFY_DATA nfy_data)
{
	SYSTEM_STATUS                 status      = ASM_COMMON_STATUS_FAILURE;
    SD_SHARED_SESSION             *p_session   = NULL;
    SD_REQUEST             *p_req       = NULL;
    SD_REQ_OPEN_SESSION *p_open_session = NULL;
	
	DIAG_DECLARE_FUNCTION("ReactorOpenSessionCallback");
	
	SdApiStatus = ASM_COMMON_STATUS_OK;
	
    /* sanity checks */
    ASM_ERR_AB(nfy_data.type == E_SD_REACTOR_NFY_TYPE_NFY_REQUESTED);
    ASM_ERR_AB(nfy_data.data.nfy_requested_data.arg_size == sizeof(SD_REQUEST));
	
    p_req = (SD_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;
    ASM_ERR_AB(p_req->tag == E_SD_REQ_OPEN_SESSION);

	p_open_session = &p_req->params.open_session;

	
	/* validate that the given asm session is not already exist */
	p_session = SD_SHARED_SESSION_LIST_GetSharedSessionByConnSession(p_open_session->asm_session_handle);
	ASM_ERR_GO(p_session==NULL);
	
	/* Try to find existing shared session, if not - create */
	p_session = SD_SHARED_SESSION_LIST_GetSharedSessionByHandle(p_open_session->asm_shared_session_handle);
	ASM_LOG_LOW_REPORT_3("asm_session_handle =%d, asm_shared_session_handle =%d, p_session =%p",
		p_open_session->asm_session_handle, p_open_session->asm_shared_session_handle, p_session);
	/* if not exist - create session */
	if (p_session == NULL)
	{
		/* open new session */
		status = SD_SHARED_SESSION_LIST_NewSession(&p_session,
			p_open_session->asm_shared_session_handle);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		
		if (p_session == NULL)
		{
			ASM_LOG_HIGH_REPORT_0("ADD: error new session.");
			ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		}
	}
	
	/* add asm session to shared session */
	status = SD_SHARED_SESSION_AddSession(
		p_session,
		p_open_session->asm_session_handle,
		p_open_session->asm_types_session_type,
		ReactorNfyOpenedSession);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status = ASM_COMMON_STATUS_OK;
	
	ASM_EXIT_POINT
		
	if (status != ASM_COMMON_STATUS_OK)
	{
	/* if failed to open connection, release the API semaphore.
	In case of failure, there will be no "opened" callback
		that can do it later. */
		SdApiStatus = status;
		ASM_LOG_LOW_REPORT_0("Releasing SdApiSyncSem");
		status=SD_OS_PORT_ReleaseSemaphore(&SdApiSyncSem);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	}
	return;
}

/**
* @brief Handle close of connection in the SD_REACTOR thread.
*        Initiated by SD_CloseConnection.
* @pre ASMLIB_SD_Init, SD_OpenConnection
*
* @param nfy_data connection data to be closed.
*
* @temporal asynchronous, long
* @sa SD_CloseConnection, ReactorNfyClosed, SD_OpenConnection
*/
static void ReactorCloseSessionCallback(SD_REACTOR_NFY_DATA nfy_data)
{
	SYSTEM_STATUS                  status       = ASM_COMMON_STATUS_FAILURE;
    SD_SHARED_SESSION              *p_session    = NULL;
    SD_REQUEST              *p_req        = NULL;
    SD_REQ_CLOSE_SESSION *p_close_session = NULL;
	
	DIAG_DECLARE_FUNCTION("ReactorCloseSessionCallback");
	
	SdApiStatus = ASM_COMMON_STATUS_OK;

    /* sanity checks */
    ASM_ERR_AB(nfy_data.type == E_SD_REACTOR_NFY_TYPE_NFY_REQUESTED);
    ASM_ERR_AB(nfy_data.data.nfy_requested_data.arg_size == sizeof(SD_REQUEST));
	
    p_req = (SD_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;
    ASM_ERR_AB(p_req->tag == E_SD_REQ_CLOSE_SESSION);
	
    p_close_session = &p_req->params.close_session;
	
    /* validate that the given shared session exist */
    p_session = SD_SHARED_SESSION_LIST_GetSharedSessionByConnSession(p_close_session->asm_session_handle);
    if (p_session == NULL)
    {
		ASM_LOG_LOW_REPORT_1("Failed to get session handle: asm_session_handle %lu doesn't exist!",
			p_close_session->asm_session_handle);
		ASM_ERR_CHECK_RAISE_S(SYSTEM_STATUS_IS_OK(status), status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);
    }
	
    status=SD_SHARED_SESSION_RemoveSession(
		p_session,
		p_close_session->asm_session_handle,
		ReactorNfyClosedSession);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
	
    status = ASM_COMMON_STATUS_OK;
		
	ASM_EXIT_POINT
		
	if (status != ASM_COMMON_STATUS_OK)
	{
	/* if failed to open connection, release the API semaphore.
	In case of failure, there will be no "closed" callback
		that can do it later. */
		SdApiStatus = status;
		ASM_LOG_LOW_REPORT_0("Releasing SdApiSyncSem");
		status=SD_OS_PORT_ReleaseSemaphore(&SdApiSyncSem);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	}
	return;
}

/**
* @brief Handle change session state request in SD_REACTOR thread.
*        
* @pre ASMLIB_SD_Init
*
* @param nfy_data input structure to reactor thread to handle the request 
*
* @temporal asynchronous, long
*/
static void ReactorChangeSessionStateCallback(
											   SD_REACTOR_NFY_DATA nfy_data)
{
	SYSTEM_STATUS                  status       = ASM_COMMON_STATUS_FAILURE;
    SD_SHARED_SESSION              *p_session    = NULL;
    SD_REQUEST              *p_req        = NULL;
    SD_REQ_CHANGE_SESSION_STATE *p_change_session_state = NULL;
	
	DIAG_DECLARE_FUNCTION("ReactorChangeSessionStateCallback");
	
    /* sanity checks */
    ASM_ERR_AB(nfy_data.type == E_SD_REACTOR_NFY_TYPE_NFY_REQUESTED);
    ASM_ERR_AB(nfy_data.data.nfy_requested_data.arg_size == sizeof(SD_REQUEST));
	
    p_req = (SD_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;
    ASM_ERR_AB(p_req->tag == E_SD_REQ_CHANGE_SESSION_STATUS);
	
    p_change_session_state = &p_req->params.change_session_state;
	
    /* validate that the given shared session exist */
    p_session = SD_SHARED_SESSION_LIST_GetSharedSessionByConnSession(p_change_session_state->hSession);
    if (p_session == NULL)
    {
		/* session may not be found if already destroyed */
		ASM_LOG_LOW_REPORT_1("Failed to get session handle: asm_session_handle %lu doesn't exist!",
			p_change_session_state->hSession);
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
	
    status=SD_SHARED_SESSION_ChangeSessionState(
		p_session,
		p_change_session_state->hSession,
		p_change_session_state->eSessionState);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
	
	ASM_EXIT_POINT
		
	SdApiStatus = status;
	ASM_LOG_LOW_REPORT_0("Releasing SdApiSyncSem");
	status=SD_OS_PORT_ReleaseSemaphore(&SdApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	return;
}

/**
* @brief Notify function from SD_SHARED_SESSION, that the connection was opened.
* @pre SD_OpenConnection, ReactorOpenSessionCallback
*
* @param p_params returned params
* @param return_status status 
*
* @temporal synchronous, immediate
* @sa SD_OpenConnection, ReactorOpenSessionCallback
*/
static void ReactorNfyOpenedSession(
							 const SD_REACTOR_OUT_PARAMS *p_params,
							 SYSTEM_STATUS                return_status)
{
	uint32_t  num_sessions = 0u;
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    
	DIAG_DECLARE_FUNCTION("ReactorNfyOpenedSession");
	
	status=return_status;
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));

    ASM_ERR_CHECK_RAISE((p_params->tag == E_SD_REQ_OPEN_SESSION),status,ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE((p_params->p_session != NULL),status,ASM_COMMON_STATUS_FAILURE);
	
    /* if failed to open connection and session has no other connections,
	close the session. */
    if (p_params->p_session != NULL)
    {
		status = SD_SHARED_SESSION_GetNumConnSessions(
			p_params->p_session, 
			&num_sessions);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
		
		if ((SYSTEM_STATUS_IS_OK(status)) && (num_sessions == 0u))
		{
			ASM_LOG_ERROR_1("going to delete session %p.", 
				p_params->p_session);
			status = SD_SHARED_SESSION_LIST_DeleteSession(
				p_params->p_session);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		}
    }
	
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
	
	ASM_EXIT_POINT
		
	if (!SYSTEM_STATUS_IS_OK(status)) 
	{
		SdApiStatus = status;
	}	
	ASM_LOG_LOW_REPORT_0("Releasing SdApiSyncSem");
    status=SD_OS_PORT_ReleaseSemaphore(&SdApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	return;
}

/**
* @brief Notify function from SD_SHARED_SESSION, that the connection was closed.
*        If this is the last connection for the current session, close
*        also the session.
* @pre SD_CloseConnection, ReactorCloseConnectionCallback
*
* @param p_params returned params
* @param return_status status 
*
* @temporal synchronous, immediate
* @sa SD_CloseConnection, ReactorCloseConnectionCallback
*/
static void ReactorNfyClosedSession(
							 const SD_REACTOR_OUT_PARAMS *p_params,
							 SYSTEM_STATUS                return_status)
{
	uint32_t  num_sessions = 0u;
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("ReactorNfyClosedSession");
	
    status=return_status;
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));

    ASM_ERR_CHECK_RAISE((p_params->tag == E_SD_REQ_CLOSE_SESSION),status,ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE((p_params->p_session != NULL),status,ASM_COMMON_STATUS_FAILURE);
	
    /* if session reached the latest connection, need to close it */
    if (p_params->p_session != NULL)
    {
		status = SD_SHARED_SESSION_GetNumConnSessions(
			p_params->p_session, 
			&num_sessions);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
		
		ASM_LOG_LOW_REPORT_2("num_sessions=%d num_raised_events=%d",
			num_sessions,p_params->p_session->num_raised_events);
		if ((SYSTEM_STATUS_IS_OK(status)) && (num_sessions == 0u))
		{
			ASM_LOG_LOW_REPORT_1("going to delete session %p.", 
				p_params->p_session);
			status = SD_SHARED_SESSION_LIST_DeleteSession(
				p_params->p_session);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		}
	
    }

	ASM_EXIT_POINT

	if (!SYSTEM_STATUS_IS_OK(status)) 
	{
		SdApiStatus = status;
	}	
    
	ASM_LOG_LOW_REPORT_0("Releasing SdApiSyncSem");
    status=SD_OS_PORT_ReleaseSemaphore(&SdApiSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	return;
	
}

/**
* @brief Response from SD_ClientNfy thread after registering new user.
* @pre ASMLIB_SD_RegisterSignalingCallback
*
* @param p_params returned registration params
* @param p_user_data private data
* @param return_status registration returned status
*
* @temporal synchronous, immediate
* @sa ASMLIB_SD_RegisterSignalingCallback
*/
static void ClientNfyRegistered(
								const SD_CLIENT_OUT_PARAMS *p_params,
								const void                 *p_user_data,
								SYSTEM_STATUS               return_status)
{
    DIAG_DECLARE_FUNCTION("ClientNfyRegistered");
	
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(return_status));
	
    if (p_params->tag != E_SD_CLIENT_REGISTER_CONTROL_MESSAGE)
    {
		ASM_LOG_ERROR_0("tag unknown");
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
    }
	
    if (*(p_params->params.register_client.p_client_handle) ==
		ASMLIB_SD_CLIENT_ID_INVALID)
    {
		ASM_LOG_ERROR_0("invalid client handle");
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
    }
	
	ASM_EXIT_POINT
		
	if (return_status != ASM_COMMON_STATUS_OK)
	{
		*(p_params->params.register_client.p_client_handle) =
			ASMLIB_SD_CLIENT_ID_INVALID;
	}
	
	SdApiStatus = return_status;
	ASM_LOG_LOW_REPORT_0("Releasing SdRegisterSignalApiSyncSem");
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&SdRegisterSignalApiSyncSem)));
	return;
}

static void ClientRaspNfyRegistered(
								const SD_CLIENT_OUT_PARAMS *p_params,
								const void                 *p_user_data,
								SYSTEM_STATUS               return_status)
{
    DIAG_DECLARE_FUNCTION("ClientRaspNfyRegistered");
	
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(return_status));
	
    if (p_params->tag != E_SD_CLIENT_REGISTER_RASP_CONTROL_MESSAGE)
    {
		ASM_LOG_ERROR_0("tag unknown");
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
    }
	
    if (*(p_params->params.register_client.p_client_handle) ==
		ASMLIB_SD_CLIENT_ID_INVALID)
    {
		ASM_LOG_ERROR_0("invalid client handle");
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
    }
	
	ASM_EXIT_POINT
		
	if (return_status != ASM_COMMON_STATUS_OK)
	{
		*(p_params->params.register_client.p_client_handle) =
			ASMLIB_SD_CLIENT_ID_INVALID;
	}
	
	SdApiStatus = return_status;
	ASM_LOG_LOW_REPORT_0("Releasing SdRegisterRaspApiSyncSem");
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&SdRegisterRaspApiSyncSem)));
	return;
}

/**
* @brief Response from SD_ClientNfy thread after unregister a user.
* @pre ASMLIB_SD_UnRegisterSignalingCallback
*
* @param p_params returned registration params
* @param p_user_data private data
* @param return_status registration returned status
*
* @temporal synchronous, immediate
* @sa ASMLIB_SD_UnRegisterSignalingCallback
*/
static void ClientNfyUnRegistered(
								  const SD_CLIENT_OUT_PARAMS *p_params,
								  const void                 *p_user_data,
								  SYSTEM_STATUS               return_status)
{
    DIAG_DECLARE_FUNCTION("ClientNfyUnRegistered");
	
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(return_status));
	
    if (p_params->tag != E_SD_CLIENT_UNREGISTER_CONTROL_MESSAGE)
    {
		ASM_LOG_ERROR_0("tag unknown");
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
    }
	
	ASM_EXIT_POINT
		
	SdApiStatus = return_status;
	ASM_LOG_LOW_REPORT_0("Releasing SdRegisterSignalApiSyncSem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&SdRegisterSignalApiSyncSem)));
    return;
}

static void ClientRaspNfyUnRegistered(
								  const SD_CLIENT_OUT_PARAMS *p_params,
								  const void                 *p_user_data,
								  SYSTEM_STATUS               return_status)
{
    DIAG_DECLARE_FUNCTION("ClientRaspNfyUnRegistered");
	
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(return_status));
	
    if (p_params->tag != E_SD_CLIENT_UNREGISTER_RASP_CONTROL_MESSAGE)
    {
		ASM_LOG_ERROR_0("tag unknown");
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
    }
	
	ASM_EXIT_POINT
		
	SdApiStatus = return_status;
	ASM_LOG_LOW_REPORT_0("Releasing SdRegisterRaspApiSyncSem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&SdRegisterRaspApiSyncSem)));
    return;
}

/**
* @brief Response from SD_Playback thread after adding new playback session.
* @pre ASMLIB_SD_CreateSession
*
* @param p_params returned registration params
* @param p_user_data private data
* @param return_status registration returned status
*
* @temporal synchronous, immediate
* @sa ASMLIB_SD_RegisterSignalingCallback
*/
static void PlaybackNfySessionRequestCompletion(
								const SD_PLAYBACK_OUT_PARAMS *p_params,
								const void                 *p_user_data,
								SYSTEM_STATUS               return_status)
{
    DIAG_DECLARE_FUNCTION("PlaybackNfySessionRequestCompletion");
	
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(return_status));
	
    if ((p_params->tag != E_SD_PLAYBACK_CREATE_SESSION_CONTROL_MESSAGE) &&
		(p_params->tag != E_SD_PLAYBACK_DESTROY_SESSION_CONTROL_MESSAGE) &&
		(p_params->tag != E_SD_PLAYBACK_CHANGE_SESSION_STATE_CONTROL_MESSAGE))
    {
		ASM_LOG_ERROR_0("invalid tag");
		ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
    }
	
	
	ASM_EXIT_POINT
		
	SdApiStatus = return_status;
	ASM_LOG_LOW_REPORT_0("Releasing SdApiSyncSem");
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&SdApiSyncSem)));
	return;
}

static void PlaybackNfyFetchRequestCompletion(
											  const SD_PLAYBACK_OUT_PARAMS *p_params,
											  const void                 *p_user_data,
											  SYSTEM_STATUS               return_status)
{
	   DIAG_DECLARE_FUNCTION("PlaybackNfyFetchRequestCompletion");
	   
	   ASM_ERR_AB(SYSTEM_STATUS_IS_OK(return_status));
	   
	   if (p_params->tag != E_SD_PLAYBACK_FETCH_REQUEST_CONTROL_MESSAGE)
	   {
		   ASM_LOG_ERROR_0("invalid tag");
		   ASM_ERR_RAISE(return_status, ASM_COMMON_STATUS_FAILURE);
	   }
	      
	   ASM_EXIT_POINT
		   
	   SdFetchApiStatus = return_status;
	   ASM_LOG_LOW_REPORT_0("Releasing SdFetchApiSyncSem");
	   ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_ReleaseSemaphore(&SdFetchApiSyncSem)));
	   return;
}


static uint32_t AsmlibSessionType2AsmSessionType(ASMLIB_SESSION_TYPE asmlib_session_type)
{
	ASM_TYPES_SESSION_TYPE asm_session_type;
	switch(asmlib_session_type) {
	case E_ASMLIB_SESSION_TYPE_LIVE:
		asm_session_type=E_ASM_TYPES_SESSION_TYPE_LIVE;
		break;
	case E_ASMLIB_SESSION_TYPE_PLAYBACK:
		asm_session_type=E_ASM_TYPES_SESSION_TYPE_PLAYBACK;
		break;
	case E_ASMLIB_SESSION_TYPE_RECORD:
		asm_session_type=E_ASM_TYPES_SESSION_TYPE_RECORD;
		break;
	default:
		asm_session_type=E_ASM_TYPES_SESSION_TYPE_UNDEF;
		break;
	}
	return (uint32_t)asm_session_type;

}




