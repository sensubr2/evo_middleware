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

#define DISABLE_SYSINIT_DEPENDENCIES 

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "systemconfig.h"
#include "systemutil_handle.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#ifndef DISABLE_SYSINIT_DEPENDENCIES
#include "sysinit_api.h"
#include "atm.h"
#endif /* #ifndef DISABLE_SYSINIT_DEPENDENCIES */

/* project include files */
#include "atm_common.h"
#include "atm_debug.h"
#include "atm_internal.h"
#include "atmlib_os_wl.h"
#include "atmlib_api.h"
#include "atmlib_common.h"
#include "atmlib_mgr.h"

#include "dpe_api.h"
#include "dpg_api.h"
#include "campman.h"
#include "carman.h"
#include "atmlib_mpl_ca_data.h"
#include "atmlib_mpl_profile_message.h"
#include "atmlib_mpl_profile_storage.h"
#include "atmlib_mpl_carousel.h"
#include "atmlib_mpl_disk_man.h"
#include "atmlib_mpl_content.h"
#include "atmlib_mpl_cat.h"
#include "atmlib_mpl_report.h"
#include "atmlib_mpl_blacklist_message.h"
#ifdef ENABLE_ATM_TEST_TRIGGER
#include "atm_test.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief ATMLIB's sub-components handle*/
#define E_ATMLIB_SUB_COMP_HANDLE_DPG			0U
#define E_ATMLIB_SUB_COMP_HANDLE_DPE			1U
#define E_ATMLIB_SUB_COMP_HANDLE_CAMPMAN		2U
#define E_ATMLIB_SUB_COMP_HANDLE_CARMAN			3U
#define E_ATMLIB_SUB_COMP_HANDLE_LAST			4U


#define DEFAULT_ENABLE_BITS_START_LOCATION		303U
#define DYNAMIC_ENABLE_BITS_LENGTH				1U

#define DEFAULT_CAMPAIGN_PROCESSING_ENABLED		true
#define DEFAULT_EMPTY_METADATA_CHECK            false /* Empty metadata checking is disabled by default. */


/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*current & previous run level request*/
static ATM_RUN_LEVEL_REQUEST_STATE CurrentRunLevelState			= E_ATM_RUN_LEVEL_REQUEST_STATE_NONE;
static ATM_RUN_LEVEL_REQUEST_STATE LastNotifiedRunLevelState	= E_ATM_RUN_LEVEL_REQUEST_STATE_NONE;

/* runlevel handle - to be stored throughout each stage in run-level request*/
static uint8_t					RunLevelCompHandle = ATM_INVALID_COMP_HANDLE;
static ATM_COMPLETION_CALLBACK	AtmlibCompletionCallback = NULL;

/*array for storing whether ATMLIB sub-component's return value is OK (returned via callback)*/
static bool SubCompsCompletionStatus[E_ATMLIB_SUB_COMP_HANDLE_LAST];
static bool IsRunLevelSuccesses = true;

static bool IsMplsInitialized = false;
static bool IsActiveMplsInitialized = false;
static bool IsPvrMplsInitialized = false;

static bool IsMplCaDataRegistered = false;

static bool		IsEnabled = false;
static uint16_t	EnableStartLocation = 0U;
static bool	IsEnabledUpdatedFromMPLCaData = false;

static MEMMAN_API_MemoryPoolHandle* ATMLIB_MemPool = NULL;

static bool CampaignProcessingEnabled = DEFAULT_CAMPAIGN_PROCESSING_ENABLED;
static bool EmptyMetadataCheck        = DEFAULT_EMPTY_METADATA_CHECK;

static bool WaitForDiskmanStateChange = false;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void*		 ATMLIB_Main(void	*args);
static void			 HandleRunlevelMessage(const ATMLIB_MSG	*msg);
static void			 RunLevelRequestChange(ATM_RUN_LEVEL_REQUEST_STATE		run_level_request);
static void			 RunLevelRequestComplete(ATM_RUN_LEVEL_REQUEST_STATE	run_level_request);
static SYSTEM_STATUS ShutdownAtmLib(void);

static SYSTEM_STATUS RunLevelRequestInitialise(void);
static SYSTEM_STATUS RunLevelRequestPrepare(void);
static SYSTEM_STATUS RunLevelRequestActive(void);
static SYSTEM_STATUS RunLevelRequestPVR(void);
static SYSTEM_STATUS RunLevelRequestLowPower(void);
static SYSTEM_STATUS RunLevelRequestStandby(void);
static SYSTEM_STATUS RunLevelRequestShutdown(void);

static bool IsAllSubCompsCompleted(void);


static void	HandleDynamicEnablingMessage(const ATMLIB_MSG	*msg);
static void	CheckEnablingState(void);

static SYSTEM_STATUS AtmlibMplsInitialization(void);
static SYSTEM_STATUS AtmlibMplsPvrInitialization(void);
static SYSTEM_STATUS AtmlibMplsActiveInitialization(void);
static SYSTEM_STATUS AtmlibMplsTermination(void);

static void	HandleDiskStateMessage(const ATMLIB_MSG	*msg);

static void CallbackGetCaDataChangedNotify(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type);
static void CallbackDiskState(ATMLIB_MPL_DISK_MAN_STATE disk_state);
static void CallbackNewBlacklist(void);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE	run_level_request,
									 ATM_COMPLETION_CALLBACK		completion_callback,
									 uint8_t						comp_handle)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_RunLevelRequest)
    SYSTEM_STATUS status;
	bool is_reset_level_needed = false;		/*if current run-level fails, we ant to set back to previous state*/

	ATM_XERR_CHECK_RAISE(completion_callback != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(comp_handle != ATM_INVALID_COMP_HANDLE, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(CurrentRunLevelState, LastNotifiedRunLevelState, status, ATM_STATUS_INVALID_PARAMS);

	ATM_LOG_LOW_REPORT_2("Start, Run level request state: prev[%d] new[%d]", CurrentRunLevelState, run_level_request);

    /*store handle till run-level request completion*/
	RunLevelCompHandle = comp_handle;
	AtmlibCompletionCallback = completion_callback;
	IsRunLevelSuccesses = true;
	is_reset_level_needed = true;

	switch (run_level_request) {
		case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
			CurrentRunLevelState = run_level_request;
            status = RunLevelRequestInitialise();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

        case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
			CurrentRunLevelState = run_level_request;
            status = RunLevelRequestPrepare();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

        case E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE:
			CurrentRunLevelState = run_level_request;
            status = RunLevelRequestActive();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
			CurrentRunLevelState = run_level_request;
            status = RunLevelRequestPVR();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
            break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER:
			CurrentRunLevelState = run_level_request;
            status = RunLevelRequestLowPower();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
            break;

        case E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY:
			CurrentRunLevelState = run_level_request;
            status = RunLevelRequestStandby();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
            break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
			CurrentRunLevelState = run_level_request;
            status = RunLevelRequestShutdown();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

		default:
			ATM_LOG_ERROR_1("Unknown run_level_request [%d]", run_level_request);
			status = ATM_STATUS_ERROR;
			break;
	}


	ATM_EXIT_POINT

	if ((!SYSTEM_STATUS_IS_OK(status)) && (is_reset_level_needed == true))
	{
		CurrentRunLevelState = LastNotifiedRunLevelState;
	}

	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_CompleteTermination(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_CompleteTermination)
	SYSTEM_STATUS status;

	ATM_LOG_FN_ENTRY();
	status = ATMLIB_OS_WL_TerminateThread(E_ATMLIB_COMP_ID_ATMLIB);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	return (status);
}

/*===========================================================================*/
void ATMLIB_NotifyRunLevelChanged(ATM_RUN_LEVEL_REQUEST_STATE	run_level_request,
								  uint8_t						sub_comp_handle,
								  SYSTEM_STATUS					return_status)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_NotifyRunLevelChanged)
	SYSTEM_STATUS status;
    ATMLIB_MSG		  msg;

	ATM_LOG_LOW_REPORT_3("[comp id:%d] Notify Run Level Changed: [%d] status[0x%x]", sub_comp_handle, run_level_request, return_status);
	ATM_XERR_GO((sub_comp_handle < E_ATMLIB_SUB_COMP_HANDLE_LAST));
	ATM_XERR_GO((run_level_request > E_ATM_RUN_LEVEL_REQUEST_STATE_NONE) &&
				(run_level_request < E_ATM_RUN_LEVEL_REQUEST_STATE_LAST));

	SubCompsCompletionStatus[sub_comp_handle] = true;
	if (!(SYSTEM_STATUS_IS_OK(return_status)))
	{
		IsRunLevelSuccesses = false;
	}

	if(IsAllSubCompsCompleted() == true)
	{
		ATM_LOG_LOW_REPORT_1("All sub comps complete for run-level:%d", run_level_request);
		msg.msg_class = E_ATMLIB_MSG_CLASS_RUN_LEVEL;
		msg.type      = E_ATMLIB_MSG_TYPE_RUN_LEVEL_COMPLETE;
		msg.info.l[0] = (uint32_t)run_level_request;
		status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
		ATM_XERR_AB_P(status, ATM_STATUS_OK);
	}

	ATM_EXIT_POINT
	return;
}


/*===========================================================================*/
MEMMAN_API_MemoryPoolHandle *ATMLIB_GetMemPool(void)
{
	return ATMLIB_MemPool;
}

/*===========================================================================*/
bool ATMLIB_GetEmptyMetadataCheckState(void)
{
    return EmptyMetadataCheck;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief The atmlib main
    @param[in]
    @return NULL
*/
static void* ATMLIB_Main(void* args)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_Main)
	SYSTEM_STATUS status;
	ATMLIB_MSG	msg;
	bool	loop = true;

	ATM_LOG_FN_ENTRY();
	ATM_LOG_LOW_REPORT_0("Start running ATMLIB main...");

	status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_ATMLIB, &ATMLIB_MemPool);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	while (loop == true)
	{
		msg.msg_class = E_ATMLIB_MSG_CLASS_INVALID;
		status = ATMLIB_OS_WL_GetMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
		ATM_ASSERT(status == ATM_STATUS_OK);

		switch (msg.msg_class)
		{
			case E_ATMLIB_MSG_CLASS_RUN_LEVEL:
				HandleRunlevelMessage(&msg);
				break;

			case E_ATMLIB_MSG_CLASS_ASYNC_API:
				ATMLIB_API_HandleAsyncApiMessage(&msg);
				break;

			case E_ATMLIB_MSG_CLASS_DYNAMIC_ENABLING:
				HandleDynamicEnablingMessage(&msg);
				break;

			case E_ATMLIB_MSG_CLASS_DISK_STATE:
				HandleDiskStateMessage(&msg);
				break;

			case E_ATMLIB_MSG_CLASS_TERMINATION:
				loop = false;
				break;

			default :
				ATM_LOG_WARNING_1("Message class unknown (%d)", msg.msg_class);
				break;
		}
	}

	ATM_LOG_LOW_REPORT_0("Terminating ATMLIB main...");
	return (NULL);
}

/*---------------------------------------------------------------------------*/
static void HandleRunlevelMessage(const ATMLIB_MSG *msg)
{
	ATM_DEBUG_DEFINE_FUNC(HandleRunlevelMessage)

	ATM_XERR_AB(msg != NULL);
	ATM_XERR_GO_P(msg->msg_class, E_ATMLIB_MSG_CLASS_RUN_LEVEL);
	ATM_LOG_LOW_REPORT_3("Start, msg: class[%d], type[%d], run_level_request[%d]", msg->msg_class, msg->type, msg->info.l[0]);

    switch(msg->type)
    {
		case E_ATMLIB_MSG_TYPE_RUN_LEVEL_CHANGE:
			RunLevelRequestChange((ATM_RUN_LEVEL_REQUEST_STATE)msg->info.l[0]);
			break;

		case E_ATMLIB_MSG_TYPE_RUN_LEVEL_COMPLETE:
			RunLevelRequestComplete((ATM_RUN_LEVEL_REQUEST_STATE)msg->info.l[0]);
			break;

		default:
			ATM_LOG_WARNING_1("Unknown message type: %d", msg->type);
			break;
    }


	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static void RunLevelRequestChange(ATM_RUN_LEVEL_REQUEST_STATE	run_level_request)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestChange)
	SYSTEM_STATUS	status = ATM_STATUS_OK;
	ATMLIB_MSG		msg;

    ATM_XERR_GO((run_level_request > E_ATM_RUN_LEVEL_REQUEST_STATE_NONE) &&
				(run_level_request < E_ATM_RUN_LEVEL_REQUEST_STATE_LAST));

	switch (run_level_request)
	{
	case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
		break;

	case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
		status = AtmlibMplsInitialization();
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		break;

	case E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE:

		/*pmon should be inited in active*/
		status = DIAG_PMON_Init();
        ATM_XERR_GO(status == DIAG_PMON_STATUS_SUCCESS);

		if(DPE_GetCaProcessEnabledState() == true)
		{
			status = ATMLIB_MPL_CA_DATA_Register();
			ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			IsMplCaDataRegistered = true;
		}

		status = AtmlibMplsActiveInitialization();
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

		if (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR)
		{
			if (CampaignProcessingEnabled == true)
			{
				/* Going to shutdown - close all Late Mpls Initialized */
				status = ATMLIB_MPL_CONTENT_Term();		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
				status = ATMLIB_MPL_CAT_Term();			ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			}
			IsActiveMplsInitialized = false;
			IsPvrMplsInitialized = false;
		}
		break;

	case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
		if (LastNotifiedRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER)
                {
                    status = AtmlibMplsPvrInitialization();
                    ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
                }
		break;
	default:
		break;
	}

	if (!(SYSTEM_STATUS_IS_OK(status)))
	{
		ATM_LOG_ERROR_2("Mpls Initialization failed: run_level_request[%d], status[%d] ", run_level_request, status);
		IsRunLevelSuccesses = false;
	}

    /* Send run-level request to ATM sub components */
	if (run_level_request != E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN)
	{
		/* Send run-level request to CARMAN */
		status = CARMAN_RunLevelRequest(run_level_request, E_ATMLIB_SUB_COMP_HANDLE_CARMAN);
		if (status != CARMAN_STATUS_ASYNC)
		{
			SubCompsCompletionStatus[E_ATMLIB_SUB_COMP_HANDLE_CARMAN] = true;
			if (!(SYSTEM_STATUS_IS_OK(status)))
			{
				ATM_LOG_ERROR_2("CARMAN_RunLevelRequest failed: run_level_request[%d], status[%d] ", run_level_request, status);
				IsRunLevelSuccesses = false;
			}
		}
	}


	/* Send run-level request to DPE */
	status = DPE_RunLevelRequest(run_level_request, E_ATMLIB_SUB_COMP_HANDLE_DPE);
	if (status != DPE_STATUS_ASYNC)
	{
		SubCompsCompletionStatus[E_ATMLIB_SUB_COMP_HANDLE_DPE] = true;
		if (!(SYSTEM_STATUS_IS_OK(status)))
		{
			ATM_LOG_ERROR_2("DPE_RunLevelRequest failed: run_level_request[%d], status[%d] ", run_level_request, status);
			IsRunLevelSuccesses = false;
		}
	}


	if (CampaignProcessingEnabled == true)
	{
		/* Send run-level request to DPG */
		status = DPG_RunLevelRequest(run_level_request, E_ATMLIB_SUB_COMP_HANDLE_DPG);

		if (status != DPG_STATUS_ASYNC)
		{
			SubCompsCompletionStatus[E_ATMLIB_SUB_COMP_HANDLE_DPG] = true;
			if (!(SYSTEM_STATUS_IS_OK(status)))
			{
				ATM_LOG_ERROR_2("DPG_RunLevelRequest failed: run_level_request[%d], status[%d] ", run_level_request, status);
				IsRunLevelSuccesses = false;
			}
		}
		else
		{	/*currently, DPG is SYNC only. If DPG will have it's own thread, remove this comment*/
			ATM_LOG_WARNING_0("DPG returns ASYNC!!!");
		}

		/* Send run-level request to CAMPMAN */
		status = CAMPMAN_RunLevelRequest(run_level_request, E_ATMLIB_SUB_COMP_HANDLE_CAMPMAN);
		if (status != CAMPMAN_STATUS_ASYNC)
		{
			SubCompsCompletionStatus[E_ATMLIB_SUB_COMP_HANDLE_CAMPMAN] = true;
			if (!(SYSTEM_STATUS_IS_OK(status)))
			{
				ATM_LOG_ERROR_2("CAMPMAN_RunLevelRequest failed: run_level_request[%d], status[%d] ", run_level_request, status);
				IsRunLevelSuccesses = false;
			}
		}
	}
	else
	{
		SubCompsCompletionStatus[E_ATMLIB_SUB_COMP_HANDLE_DPG] = true;
		SubCompsCompletionStatus[E_ATMLIB_SUB_COMP_HANDLE_CAMPMAN] = true;
	}


	if (run_level_request == E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN)
	{
		/* Send run-level request to CARMAN */
		status = CARMAN_RunLevelRequest(run_level_request, E_ATMLIB_SUB_COMP_HANDLE_CARMAN);
		if (status != CARMAN_STATUS_ASYNC)
		{
			SubCompsCompletionStatus[E_ATMLIB_SUB_COMP_HANDLE_CARMAN] = true;
			if (!(SYSTEM_STATUS_IS_OK(status)))
			{
				ATM_LOG_ERROR_2("CARMAN_RunLevelRequest failed: run_level_request[%d], status[%d] ", run_level_request, status);
				IsRunLevelSuccesses = false;
			}
		}
	}

 	if (IsAllSubCompsCompleted() == true)
	{	/* Send msg complete if needed (in case of synchronise responses)*/
		msg.msg_class = E_ATMLIB_MSG_CLASS_RUN_LEVEL;
		msg.type      = E_ATMLIB_MSG_TYPE_RUN_LEVEL_COMPLETE;
		msg.info.l[0] = (uint32_t)run_level_request;
		status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
		ATM_XERR_AB_P(status, ATM_STATUS_OK);
	}

    ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static void RunLevelRequestComplete(ATM_RUN_LEVEL_REQUEST_STATE	run_level_request)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestComplete)
	SYSTEM_STATUS	status = ATM_STATUS_OK;
	uint8_t			i;

	ATM_XERR_GO((run_level_request > E_ATM_RUN_LEVEL_REQUEST_STATE_NONE) &&
				(run_level_request < E_ATM_RUN_LEVEL_REQUEST_STATE_LAST));

	ATM_LOG_LOW_REPORT_3("start. run_level(type):[%d],LastNotifiedRunLevelState:[%d],CurrentRunLevelState:[%d]",
					run_level_request, LastNotifiedRunLevelState, CurrentRunLevelState);

	/* In order to avoid excess notification*/
	ATM_XJMP_GO_S(LastNotifiedRunLevelState != CurrentRunLevelState);

	if (run_level_request == E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN)
	{   /* Free the the sub components resources and send shutdown msg to atmlib */
        (void)ShutdownAtmLib();
	}

	for (i=0U; i<E_ATMLIB_SUB_COMP_HANDLE_LAST; i++)
    {
        SubCompsCompletionStatus[i] = false;
	}

	/* notify Atm run level complition */
	status = (IsRunLevelSuccesses == true) ? status : ATM_STATUS_ERROR;

	ATM_LOG_LOW_REPORT_2("status:[0x%x], IsRunLevelSuccesses[%d]", status, IsRunLevelSuccesses);

    LastNotifiedRunLevelState = run_level_request;

	AtmlibCompletionCallback(run_level_request, RunLevelCompHandle, status);

    ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ShutdownAtmLib(void)
{
	ATM_DEBUG_DEFINE_FUNC(ShutdownAtmLib)
	SYSTEM_STATUS	status;
	ATMLIB_MSG		msg;

	status = AtmlibMplsTermination();
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	/* Send msg */
	msg.msg_class = E_ATMLIB_MSG_CLASS_TERMINATION;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	return (status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestInitialise(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestInitialise)
    SYSTEM_STATUS	status = ATM_STATUS_OK;
	SYSTEM_STATUS	tmpStatus = ATM_STATUS_OK;
    ATMLIB_MSG		msg;
	uint8_t				i;
	SYSTEMCONFIG_HANDLE  file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	/* Check run level */
	ATM_XERR_CHECK_RAISE( (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_NONE) ||
						  (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN),
						  status, ATM_STATUS_NOT_SUPPORTED);

    /* Init local variables*/
    for (i=0U; i<E_ATMLIB_SUB_COMP_HANDLE_LAST; i++)
    {
		SubCompsCompletionStatus[i] = false;
    }
	IsMplsInitialized = false;
	IsActiveMplsInitialized = false;
	IsPvrMplsInitialized = false;
	IsEnabled = false;
	IsEnabledUpdatedFromMPLCaData=false;
	WaitForDiskmanStateChange = false;

	/* read from config file */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);


	status = SYSTEMCONFIG_GetBooleanValue(file_handle,
                                          ATMLIB_CONFIG_FILE_SECTION_NAME,
										  "CAMPAIGN_PROCESSING_ENABLED",
										  &CampaignProcessingEnabled);


	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read CAMPAIGN_PROCESSING_ENABLED from config");
		CampaignProcessingEnabled = DEFAULT_CAMPAIGN_PROCESSING_ENABLED;
	}


    status = SYSTEMCONFIG_GetBooleanValue(file_handle,
                                          ATMLIB_CONFIG_FILE_SECTION_NAME,
                                          "METADATA_CHECK",
                                          &EmptyMetadataCheck);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ATM_LOG_WARNING_0("Cannot get METADATA_CHECK. Setting to false.");
        EmptyMetadataCheck = DEFAULT_EMPTY_METADATA_CHECK;
    }

	/* Init atm os wl */
	ATMLIB_OS_WL_Init();

	/* Create The atmlib task */
	status = ATMLIB_OS_WL_CreateThread(E_ATMLIB_COMP_ID_ATMLIB, ATMLIB_Main);
	ATM_XERR_GO_P(status, ATM_STATUS_OK);

	/* Send msg */
    msg.msg_class = E_ATMLIB_MSG_CLASS_RUN_LEVEL;
    msg.type      = E_ATMLIB_MSG_TYPE_RUN_LEVEL_CHANGE;
	msg.info.l[0] = (uint32_t)E_ATM_RUN_LEVEL_REQUEST_STATE_INIT;
    status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		tmpStatus = SYSTEMCONFIG_CloseFile(file_handle);
		ATM_XDEBUG_CHECK_P(tmpStatus, SYSTEMCONFIG_STATUS_OK);
	}


    return (status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestPrepare(void)
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestPrepare)
	SYSTEM_STATUS		 status;
	SYSTEM_STATUS		 tmpStatus;
	ATMLIB_MSG			 msg;
	SYSTEMCONFIG_HANDLE  file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t			 value;

	/* Check run level */
	ATM_XERR_CHECK_RAISE( (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_INIT),
							status, ATM_STATUS_NOT_SUPPORTED);

	/* read from config file */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          "ATMLIB_CA_CONFIGURATION",
										  "LDAI_SUBSCRIPTION_BIT_START_LOCATION",
										  &value);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read LDAI_SUBSCRIPTION_BIT_START_LOCATION from config");
		EnableStartLocation = DEFAULT_ENABLE_BITS_START_LOCATION;
	}
	else
	{
		EnableStartLocation = (uint16_t)value;
	}

	/* Send msg */
	msg.msg_class = E_ATMLIB_MSG_CLASS_RUN_LEVEL;
	msg.type      = E_ATMLIB_MSG_TYPE_RUN_LEVEL_CHANGE;
	msg.info.l[0] = (uint32_t)E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	ATM_EXIT_POINT
	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		tmpStatus = SYSTEMCONFIG_CloseFile(file_handle);
		ATM_XDEBUG_CHECK_P(tmpStatus, SYSTEMCONFIG_STATUS_OK);
	}
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestActive(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestActive)
    SYSTEM_STATUS status;
    ATMLIB_MSG msg;

	/* Check run level */
	ATM_XERR_CHECK_RAISE( (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE) ||
						  (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY) ||
						  (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);

    /* Send msg */
    msg.msg_class = E_ATMLIB_MSG_CLASS_RUN_LEVEL;
    msg.type      = E_ATMLIB_MSG_TYPE_RUN_LEVEL_CHANGE;
	msg.info.l[0] = (uint32_t)E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE;
    status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestPVR(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestPVR)
    SYSTEM_STATUS status;
    ATMLIB_MSG msg;

	/* Check run level */
	ATM_XERR_CHECK_RAISE( (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE) ||
						  (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER) ||
						  (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY),
						  status, ATM_STATUS_NOT_SUPPORTED);

    /* Send msg */
    msg.msg_class = E_ATMLIB_MSG_CLASS_RUN_LEVEL;
    msg.type      = E_ATMLIB_MSG_TYPE_RUN_LEVEL_CHANGE;
	msg.info.l[0] = (uint32_t)E_ATM_RUN_LEVEL_REQUEST_STATE_PVR;
    status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestLowPower(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestPVR)
    SYSTEM_STATUS status;
    ATMLIB_MSG msg;

	/* Check run level */
	ATM_XERR_CHECK_RAISE( (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);

    /* Send msg */
    msg.msg_class = E_ATMLIB_MSG_CLASS_RUN_LEVEL;
    msg.type      = E_ATMLIB_MSG_TYPE_RUN_LEVEL_CHANGE;
	msg.info.l[0] = (uint32_t)E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER;
    status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestStandby(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestStandby)
    SYSTEM_STATUS status;
    ATMLIB_MSG msg;

	/* Check run level */
	ATM_XERR_CHECK_RAISE( (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE) ||
						  (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE) ||
						  (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);

    /* Send msg */
    msg.msg_class = E_ATMLIB_MSG_CLASS_RUN_LEVEL;
    msg.type      = E_ATMLIB_MSG_TYPE_RUN_LEVEL_CHANGE;
	msg.info.l[0] = (uint32_t)E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY;
    status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestShutdown(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestShutdown)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATMLIB_MSG msg;

	/* Check run level */
	ATM_XERR_CHECK_RAISE( (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE) ||
						  (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER) ||
						  (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY) ||
						  (LastNotifiedRunLevelState == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);

    /* Send msg */
    msg.msg_class = E_ATMLIB_MSG_CLASS_RUN_LEVEL;
    msg.type      = E_ATMLIB_MSG_TYPE_RUN_LEVEL_CHANGE;
	msg.info.l[0] = (uint32_t)E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN;
    status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
static bool IsAllSubCompsCompleted(void)
{
	bool is_completed;
	uint8_t i = 0U;

	while ( (i < E_ATMLIB_SUB_COMP_HANDLE_LAST) && (SubCompsCompletionStatus[i] == true) )
	{
		i++;
	}

	is_completed = (i < E_ATMLIB_SUB_COMP_HANDLE_LAST ) ? false : true;
    return (is_completed);
}

/*---------------------------------------------------------------------------*/
static void	HandleDynamicEnablingMessage(const ATMLIB_MSG	*msg)
{
	ATM_DEBUG_DEFINE_FUNC(HandleDynamicEnablingMessage)

	ATM_XERR_AB(msg != NULL);
	ATM_XERR_GO_P(msg->msg_class, E_ATMLIB_MSG_CLASS_DYNAMIC_ENABLING);
	ATM_LOG_LOW_REPORT_3("Start, msg: class[%d], type[%d], event[%d]", msg->msg_class, msg->type, msg->info.l[0]);

    switch(msg->type)
    {

		case E_ATMLIB_MSG_TYPE_DYNAMIC_ENABLING_CHANGED:
			CheckEnablingState();
			break;

		default:
			ATM_LOG_WARNING_1("Unknown message type: %d", msg->type);
			break;
    }

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void	CheckEnablingState(void)
/*---------------------------------------------------------------------------*/
{	/* TBD - error checking */
	ATM_DEBUG_DEFINE_FUNC(CheckEnablingState)
	bool			new_is_enabled;
	uint32_t		region_bits;
	SYSTEM_STATUS	status;
	ATMLIB_SUBSCRIPTION_STATUS eSubscriptionStatus=E_ATMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

    status = ATMLIB_MPL_CA_DATA_GetSubscriptionStatus(&eSubscriptionStatus);
	ATM_XJMP_GO_S(status != ATM_STATUS_NON_PAIRED_CARD);
	ATM_XERR_GO_P(status, ATM_STATUS_OK);

	new_is_enabled = (eSubscriptionStatus == E_ATMLIB_SUBSCRIPTION_STATUS_ENABLED) ? true : false;
	if ((new_is_enabled != IsEnabled) || (IsEnabledUpdatedFromMPLCaData==false/* first time we get enabled state from CA_DATA */))
	{	/* enabled state changed */
		IsEnabled = new_is_enabled;
		if (IsEnabled == true)
		{
			ATM_LOG_LOW_REPORT_0("Start Enable sequence");
			/* TBD - atmlib api*/
			status = DPE_ChangeEnableState(true);		ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

			if (CampaignProcessingEnabled == true)
			{
				status = CAMPMAN_ChangeEnableState(true);	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
			}
			/* TBD - DPG*/
			ATMLIB_API_setEnabled(true);
		}
		else
		{
			ATM_LOG_LOW_REPORT_0("Start Disable sequence");
			/* TBD - atmlib api*/
			status = DPE_ChangeEnableState(false);		ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

			if (CampaignProcessingEnabled == true)
			{
				status = CAMPMAN_ChangeEnableState(false);	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
			}
			/* TBD - DPG*/
			ATMLIB_API_setEnabled(false);
		}
	}

	IsEnabledUpdatedFromMPLCaData=true;
    ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief Initialize all the atmlib mpls that require PREPARE state.
    @return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS AtmlibMplsInitialization(void)
/*---------------------------------------------------------------------------*/
{	/* Error handling */
	ATM_DEBUG_DEFINE_FUNC(AtmlibMplsInitialization)
	SYSTEM_STATUS	status = ATM_STATUS_OK;

	ATM_XJMP_GO_P(IsMplsInitialized, false);

	if (CampaignProcessingEnabled == true)
	{
		ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_REPORT_Init is called");
		status = ATMLIB_MPL_REPORT_Init();
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

		ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_BLACKLIST_Init is called");
		status = ATMLIB_MPL_Blacklist_Init(ATMLIB_MemPool);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

		ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_DISK_MAN_Init is called");
		status = ATMLIB_MPL_DISK_MAN_Init(CallbackDiskState);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	}

	if(DPE_GetCaProcessEnabledState() == true)
	{
		ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_CA_DATA_Init is called");
		status = ATMLIB_MPL_CA_DATA_Init();
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	}

	ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_CAR_Init is called");
	(void)ATMLIB_MPL_CAR_Init(NULL);

	IsMplsInitialized = true;

    ATM_EXIT_POINT
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Initialize all the atmlib mpls that require Active state.
    @return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS AtmlibMplsActiveInitialization(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(AtmlibMplsActiveInitialization)
	SYSTEM_STATUS status = ATM_STATUS_OK;

	ATM_XJMP_GO_P(IsActiveMplsInitialized, false);

    ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_PS_Init is called");
	status = ATMLIB_MPL_PS_Init();
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	if (DPE_GetPamProcessEnabledState() == true)
	{
		ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_PM_Init is called");
		status = ATMLIB_MPL_PM_Init(ATMLIB_MemPool);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);


		ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_PS_PAM_Init is called");
		status = ATMLIB_MPL_PS_PAM_Init();
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	}

	if(DPE_GetCaProcessEnabledState() == true)
	{
		status = ATMLIB_MPL_CA_DATA_RegisterCallback(CallbackGetCaDataChangedNotify);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	}

	IsActiveMplsInitialized = true;

    ATM_EXIT_POINT
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Initialize all the atmlib mpls that require PVR state.
    @return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS AtmlibMplsPvrInitialization(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(AtmlibMplsPvrInitialization)
	SYSTEM_STATUS				 status = ATM_STATUS_OK;

	ATM_XJMP_GO_P(IsPvrMplsInitialized, false);

	if (CampaignProcessingEnabled == true)
	{
		ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_CAT_Init is called");
		status = ATMLIB_MPL_CAT_Init();
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);


		/* if dynamic is not inabled delete the campaign.db */
		if ((IsEnabledUpdatedFromMPLCaData) && (!IsEnabled)) {
			ATM_LOG_LOW_REPORT_0("Delete the DB file");
			status = ATMLIB_MPL_CAT_DeleteDbFile();
			ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
		}

		ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_CONTENT_Init is called");
		status = ATMLIB_MPL_CONTENT_Init(ATMLIB_MemPool);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

		status = ATMLIB_MPL_Blacklist_Prefs_LoadBlacklistTable();
		if (status != ATMLIB_MPL_BLACKLIST_STATUS_OK)
		{
			ATM_LOG_WARNING_0("Blacklist Prefs Table not Loaded");
		}

		status = ATMLIB_MPL_Blacklist_RegisterCallback(CallbackNewBlacklist);
		ATM_ASSERT(status == ATM_STATUS_OK);
	}

	IsPvrMplsInitialized = true;

    ATM_EXIT_POINT
	return (status);
}


/*---------------------------------------------------------------------------*/
/** @brief Terminate all the atmlib mpls.
    @return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS AtmlibMplsTermination(void)
/*---------------------------------------------------------------------------*/
	{
	ATM_DEBUG_DEFINE_FUNC(AtmlibMplsTermination)
	SYSTEM_STATUS status = ATM_STATUS_OK;

	if (IsActiveMplsInitialized == true)
	{
        status = ATMLIB_MPL_PS_Term();			ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

		if (DPE_GetPamProcessEnabledState() == true)
		{
			status = ATMLIB_MPL_PM_Term();			ATM_ASSERT(SYSTEM_STATUS_IS_OK(status)||(status==ATMLIB_MPL_PM_STATUS_NOT_INIT));
		}

		if (DPE_GetCaProcessEnabledState() == true)
		{
			status = ATMLIB_MPL_CA_DATA_UnRegisterCallback(CallbackGetCaDataChangedNotify);
			ATM_ASSERT(status == ATM_STATUS_OK);
		}
		IsActiveMplsInitialized = false;
	}

	if (IsMplCaDataRegistered == true)
	{
		IsMplCaDataRegistered = false;
		status = ATMLIB_MPL_CA_DATA_Unregister();	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		status = ATMLIB_MPL_CA_DATA_Term();			ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		status = ATMLIB_MPL_REPORT_Term();			ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}


	if (IsPvrMplsInitialized == true)
	{
		if (CampaignProcessingEnabled == true)
		{
			status = ATMLIB_MPL_CONTENT_Term();		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			status = ATMLIB_MPL_CAT_Term();			ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
			status = ATMLIB_MPL_Blacklist_Term();	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}
		IsPvrMplsInitialized = false;
	}

	if (CampaignProcessingEnabled == true)
	{
		status = ATMLIB_MPL_DISK_MAN_Term(); 	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	(void)ATMLIB_MPL_CAR_Term(NULL);

	IsMplsInitialized = false;
	IsEnabled = false;
	IsEnabledUpdatedFromMPLCaData=false;

	return (status);
}


/*---------------------------------------------------------------------------*/
/** @brief This function is use to get notification that the ca data changed
    @return none
*/
static void CallbackGetCaDataChangedNotify(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CallbackGetCaDataChangedNotify)
	SYSTEM_STATUS	status;
	ATMLIB_MSG	  	msg;

	if ( (notify_type == E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED) ||
		 (notify_type == E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_REGION_BITS_CHANGED) )
	{
		msg.msg_class = E_ATMLIB_MSG_CLASS_DYNAMIC_ENABLING;
		msg.type = E_ATMLIB_MSG_TYPE_DYNAMIC_ENABLING_CHANGED;
		status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
		ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	}
}

/*---------------------------------------------------------------------------*/
/** @brief This function is use to get notification that the disk state changed
    @return none
*/
static void CallbackDiskState(ATMLIB_MPL_DISK_MAN_STATE disk_state)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CallbackDiskState)
	SYSTEM_STATUS	status;
	ATMLIB_MSG	  	msg;

	if ( disk_state != E_ATMLIB_MPL_DISK_MAN_STATE_NONE )
	{
		msg.msg_class = E_ATMLIB_MSG_CLASS_DISK_STATE;
		msg.info.l[0] = (uint32_t)disk_state;
		status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
		ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	}
}
/*---------------------------------------------------------------------------*/
static void	HandleDiskStateMessage(const ATMLIB_MSG	*msg)
{
	ATM_DEBUG_DEFINE_FUNC(HandleDiskStateMessage)
	SYSTEM_STATUS	status;
	ATMLIB_MPL_DISK_MAN_STATE disk_state;

	ATM_XERR_AB(msg != NULL);
	ATM_XERR_GO_P(msg->msg_class, E_ATMLIB_MSG_CLASS_DISK_STATE);
	ATM_LOG_LOW_REPORT_2("Start, msg: class[%d], event[%d]", msg->msg_class, msg->info.l[0]);

	disk_state = (ATMLIB_MPL_DISK_MAN_STATE)(msg->info.l[0]);
	status = CAMPMAN_HandleDiskStateChange(disk_state);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

    if( (disk_state == E_ATMLIB_MPL_DISK_MAN_STATE_SUSPEND_DISK_ACCESS) ||
        (disk_state == E_ATMLIB_MPL_DISK_MAN_STATE_RELEASE_DISK_ACCESS) )
    {
        status = DPE_ChangeEnableState(false);
        ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

        if (CampaignProcessingEnabled == true)
        {
            /* Wait for ATMLIB_API_NotifyCampmanEnableStateCompleted notification from campman. */
            WaitForDiskmanStateChange = true;
            status = CAMPMAN_ChangeEnableState(false);
            ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
        }
        ATMLIB_API_setEnabled(false);
    }
    else
    {
        /* for all other disk states, acknowledge the deviceman directly */
        status = ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete(disk_state);
        ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
    }
	ATM_EXIT_POINT
	return;
}

void ATMLIB_API_NotifyCampmanEnableStateCompleted(bool state)
{
    ATM_DEBUG_DEFINE_FUNC(HandleDiskStateMessage)

    SYSTEM_STATUS	status;
    if((WaitForDiskmanStateChange == true) && (state == false))
    {
        WaitForDiskmanStateChange = false;
        status = ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete(E_ATMLIB_MPL_DISK_MAN_STATE_SUSPEND_DISK_ACCESS);
        ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
    }
    ATM_EXIT_POINT
    return;
}

/*---------------------------------------------------------------------------*/
/** @brief This function is used to notify that a new Blacklist EMM
     messages has arrived from VGC
*/
static void CallbackNewBlacklist(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CallbackNewBlacklist)
	SYSTEM_STATUS	status = ATM_STATUS_OK;
	ATMLIB_MSG		msg ;

	/* Send msg */
	msg.msg_class = E_ATMLIB_MSG_CLASS_ASYNC_API;
	msg.type      = E_ATMLIB_MSG_TYPE_ASYNC_API_NEW_BLACKLIST;

	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XERR_AB_P(status, ATM_STATUS_OK);

	ATM_EXIT_POINT;
}

#ifdef ENABLE_ATM_TEST_TRIGGER
/*---------------------------------------------------------------------------*/
void ATM_TEST_ATMLib_CallbackGetCaDataChangedNotify(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type)
{
    CallbackGetCaDataChangedNotify(notify_type);
}

void ATM_TEST_ATMLib_CallbackDiskState(ATMLIB_MPL_DISK_MAN_STATE disk_state)
{
    CallbackDiskState(disk_state);
}
#endif

