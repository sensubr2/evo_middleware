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
#endif /* #ifndef DISABLE_SYSINIT_DEPENDENCIES */

/* project include files */
#include "atm_common.h"
#include "atm_memman.h"
#include "atm_debug.h"
#include "atm_internal.h"
#include "atm_wrapper.h"
#include "carman.h"
#include "atmlib_api.h"
#include "api_atm.h"
#ifdef ENABLE_ATM_TEST_TRIGGER
#include "atm_test.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_atm_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*defines for cfg file*/
#define ATM_MAIN_THREAD_NAME 		   ("ATM_MAIN_THREAD")
#define ATM_CONFIG_SECTION_MEMORY_POOL ("ATM_MEMORY_SECTION")

/* default memory pool flags */
#define ATM_MEM_POOL_DEFAULT_FLAGS	0U
#define ATM_MEM_POOL_NAME		    "ATM_MemPool"
#define ATM_MEM_POOL_MAX_SIZE	    (16U*1024U)
#define ATM_MEM_POOL_GROW_SIZE		(8U*1024U)

/** @brief ATM Message types */
#define E_ATM_MSG_CLASS_INVALID		                0U
#define	E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST	1U
#define	E_ATM_MSG_CLASS_COMPLETE_RUN_LEVEL_REQUEST	2U
#define	E_ATM_MSG_CLASS_REQUEST_SHUTDOWN			3U

#define ATM_COMPONENT_NAME "ATM"
#define CREATE_VERSION_STRING(compName, date, pCompVersionString) \
            {if ((pCompVersionString) != NULL) { sprintf((pCompVersionString), "%s:%s", (compName), (date)); } } \


/*****************************************************************************\
  \Constants
\*****************************************************************************/
static SYSTEMUTIL_CTX_Context  ATM_Context;
static SYSTEMUTIL_THR_Thread_t ATM_MainThreadID = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE     ATM_QueueMain;

/*current & previous run level request*/
static ATM_RUN_LEVEL_REQUEST_STATE ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_NONE;
static ATM_RUN_LEVEL_REQUEST_STATE ATM_RunLevelStateLast    = E_ATM_RUN_LEVEL_REQUEST_STATE_NONE;
static ATM_RUN_LEVEL_COMPLETE_STATE ATM_RunLevelCompleteState = ATM_RUN_LEVEL_COMPLETE_STATE_NONE;
static ATM_RUN_LEVEL_STATUS_CALLBACK atmRunLevelStateCallback = NULL;

#ifndef DISABLE_SYSINIT_DEPENDENCIES
/*sysinit handle - to be stored throughout each stage in run-level request*/
static SYSINIT_ComponentHandle ATM_sysinitHandle = SYSINIT_INVALID_COMPONENT_HANDLE;
#else
void ATM_GetVersionString(char *pStaticVersionString);
#endif /* #ifndef DISABLE_SYSINIT_DEPENDENCIES */

/*array for storing whether ATM sub-component's return value is OK (returned via callback)*/
static bool ATM_CompsCompletionStatus[E_ATM_COMP_HANDLE_LAST];

#ifdef FEATURE_EMS_TEST_FRAME_WORK
uint32_t gEMS_ATM_RunLevelStatus = E_ATM_RUN_LEVEL_REQUEST_STATE_NONE;
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
uint32_t ATM_RunLevelRequestInitialise(void);

static SYSTEM_STATUS RunLevelRequestInitialise(void);
static SYSTEM_STATUS RunLevelRequestPrepare(void);
static SYSTEM_STATUS RunLevelRequestActive(void);
static SYSTEM_STATUS RunLevelRequestPVR(void);
static SYSTEM_STATUS RunLevelRequestLowPower(void);
static SYSTEM_STATUS RunLevelRequestStandby(void);
static SYSTEM_STATUS RunLevelRequestShutdown(void);
static SYSTEM_STATUS ATM_Destroy(void);

static SYSTEM_STATUS ATM_SendMessage(const ATM_MSG * msg);
static void ATM_RunLevelRequestChange(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);
static void ATM_RunLevelRequestComplete(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);
static SYSTEM_STATUS AtmSubCompsRunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);

static void *AtmMalloc(uint32_t size);
static SYSTEM_STATUS AtmFree(void *ptr);
static int AtmPrintMsg(char *msg);
static int AtmPrintError(char *msg);
static void* ATM_MainThread(void* args);
static void ATM_TimeAvailable(const NDS_TIME *nds_time);


static void ResetCompsCompletionArray(void);
static void AtmCompletionCallback(ATM_RUN_LEVEL_REQUEST_STATE run_level_state,
                                  uint8_t sub_comp_handle,
                                  SYSTEM_STATUS status);
static void AtmSubCompsCompleteTermination(void);
static bool CheckAllCompsCompletion(void);
static void ATM_NotifyRunLevelStatus(ATM_RUN_LEVEL_COMPLETE_STATE runLevelCompleteState);
static bool bRunLevelPrepareComplete =false;
static bool bRunLevelActiveStartPending =false;
static bool bRunLevelActiveComplete = false;
static bool bRunLevelPvrStartPending = false;
static bool bIsSystemTimeAvailable = false;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifndef DISABLE_SYSINIT_DEPENDENCIES
SYSINIT_STATUS ATM_RunLevelRequest(SYSINIT_RunLevelRequest newstate,
                                   SYSINIT_ComponentHandle handle)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_RunLevelRequest)

    SYSTEM_STATUS status = ATM_STATUS_OK;	/*function status*/
	bool is_reset_level_needed = false;		/*if current run-level fails, we want to set back to previous state*/

	ATM_XERR_CHECK_RAISE_P(ATM_RunLevelStateLast, ATM_RunLevelStateCurrent, status, ATM_STATUS_INVALID_PARAMS);

    /*store handle till run-level request completion*/
    ATM_sysinitHandle = handle;
	is_reset_level_needed = true;

	switch (newstate) {
		case SYSINIT_RunLevelRequestInitialise:
			ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_INIT;

			status = RunLevelRequestInitialise();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

        case SYSINIT_RunLevelRequestPrepare:
			ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE;

			status = RunLevelRequestPrepare();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

        case SYSINIT_RunLevelRequestActive:
			ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE;

			status = RunLevelRequestActive();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

		case SYSINIT_RunLevelRequestPVR:
			ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_PVR;

			status = RunLevelRequestPVR();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
            break;

		case SYSINIT_RunLevelRequestLowPower:
			ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER;

			status = RunLevelRequestLowPower();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
            break;

        case SYSINIT_RunLevelRequestStandby:
			ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY;

			status = RunLevelRequestStandby();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
            break;

		case SYSINIT_RunLevelRequestShutdown:
			ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN;

            status = RunLevelRequestShutdown();
            ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

        case SYSINIT_RunLevelRequestUndef:
        case SYSINIT_RunLevelRequestLastValue:
		default:
			ATM_ASSERT_ZERO("unknown SYSINIT_RunLevelRequest");
			status = ATM_STATUS_ERROR;
			break;
	}

	ATM_EXIT_POINT

	if (SYSTEM_STATUS_IS_OK(status)){
		status = SYSINIT_STATUS_OK;
	}
	else
    {
		status = SYSINIT_STATUS_NOT_OK;
		if (is_reset_level_needed == true)
		{
			/*if fail - reset current run-level  to last state*/
			ATM_RunLevelStateCurrent = ATM_RunLevelStateLast;
		}
	}
	return status;
}
#else
void ATM_RunLevelRequest(ATM_RUN_LEVEL atm_run_level_request)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_RunLevelRequest)

    SYSTEM_STATUS status = ATM_STATUS_OK;	/*function status*/

    ATM_LOG_LOW_REPORT_1("start. atm_run_level_request:[%d]", atm_run_level_request);

    switch(atm_run_level_request)
    {
        case ATM_RUN_LEVEL_INITIALISE:
            ATM_LOG_MIL_0("ATM RunLevel Request Initialise Start...");
            status = RunLevelRequestInitialise();
            break;

        case ATM_RUN_LEVEL_ACTIVE:
            /*Active request should not be triggered till Prepare state is completed for ATM.
              if Prepare is completed - Request ATM to move to Active state
              if Prepare is not completed - Make Active request in pending state, and handle it from ATM_RunLevelRequestComplete() function
              once the Prepare is completed.*/
            if (bRunLevelPrepareComplete)
            {
                ATM_LOG_MIL_0("ATM RunLevel Request Active Start...");
                status = RunLevelRequestActive();
            }
            else
            {
                ATM_LOG_MIL_0("ATM RunLevel Request Prepare not Completed, keep Active request in pending state");
                bRunLevelActiveStartPending = true;
            }
            break;

        case ATM_RUN_LEVEL_PVR:
            /*PVR request should not be triggered till Active state is completed and syetm time is ready for ATM.
              if Active is completed and System time is ready - Request ATM to move to PVR state
              if Active is not completed or system time is not ready - Make PVR request in pending state
              and handle it from ATM_TimeAvailable() function*/
            if(bRunLevelActiveComplete && bIsSystemTimeAvailable)
            {
                ATM_LOG_MIL_0("ATM RunLevel Request PVR Start...");
                status = RunLevelRequestPVR();
            }
            else
            {
                ATM_LOG_MIL_2("ATM RunLevel Active %s and System time %s, keep PVR request in pending state",
                                                             (bRunLevelActiveComplete?"Completed":"Not completed"),
                                                             (bIsSystemTimeAvailable?"Ready":"Not Ready"));
                bRunLevelPvrStartPending = true;
            }
            break;

        case ATM_RUN_LEVEL_STANDBY:
            break;

        default:
            ATM_ASSERT_ZERO("unknown ATM_RunLevelRequest");
            status = ATM_STATUS_ERROR;
            break;
    }
    return status;
}
#endif /* #ifndef DISABLE_SYSINIT_DEPENDENCIES */
/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*===========================================================================*/

/*===========================================================================*/
/** @brief Callback function to be notified when RTC time is available.
**         This function must be registered with CORE_RegisterNotifyTimeAvailable()
**         so that we get to know when TDT arrives.
**  @Paramout nds_time - Time information.
**  @Returnval void
*/
static void ATM_TimeAvailable(const NDS_TIME *nds_time)
{
    SYSTEM_STATUS status = ATM_STATUS_ERROR;

    ATM_DEBUG_DEFINE_FUNC(ATM_TimeAvailable)
    ATM_LOG_FN_ENTRY();

    ATM_LOG_LOW_REPORT_0("System Time available..");
    bIsSystemTimeAvailable = true;

    /*Request ATM to move to PVR state if PVR request is in pending state*/
    if(bRunLevelPvrStartPending)
    {
        /*Move ATM to PVR state*/
        ATM_LOG_MIL_0("ATM RunLevel Request PVR Start...");
        status = RunLevelRequestPVR();
        ATM_XDEBUG_CHECK_P((SYSTEM_STATUS_IS_OK(status))? ATM_STATUS_OK : status ,ATM_STATUS_OK);
        bRunLevelPvrStartPending = false;
    }

    ATM_LOG_FN_EXIT(status);
}

static SYSTEM_STATUS ATM_SendMessage(const ATM_MSG * msg)
{
	return SYSTEMITC_API_PostEvent(&ATM_QueueMain, (uint32_t)msg->msg_class, msg, (uint32_t)sizeof(ATM_MSG));
}

/*===========================================================================*/
static void ATM_RunLevelRequestChange(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_RunLevelRequestChange)
	SYSTEM_STATUS status = ATM_STATUS_OK;

	ATM_LOG_LOW_REPORT_1("start. run_level_request:[%d]", run_level_request);

	switch (run_level_request)
	{
    case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
    case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
    case E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE:
    case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
    case E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY:
    case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
    case E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER:
        status = AtmSubCompsRunLevelRequest(run_level_request);
        break;

#ifdef ENABLE_ATM_TEST_TRIGGER
    case E_ATM_RUN_LEVEL_REQUEST_STATE_TEST_TRIGGER:
        status = ATM_TEST_CallbackHandling(run_level_request);
        break;
#endif

    case E_ATM_RUN_LEVEL_REQUEST_STATE_NONE:
    case E_ATM_RUN_LEVEL_REQUEST_STATE_LAST:
		default:
            /*debug*/
            break;
	}

	ATM_XDEBUG_CHECK_P(status ,ATM_STATUS_OK);
}
/*===========================================================================*/
static void ATM_RunLevelRequestComplete(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_RunLevelRequestComplete)
    SYSTEM_STATUS status = ATM_STATUS_OK;
	ATM_MSG shutdown_msg;
    ATM_RUN_LEVEL_COMPLETE_STATE run_level_complete_state =     ATM_RUN_LEVEL_COMPLETE_STATE_NONE;

	ATM_LOG_LOW_REPORT_3("start. run_level_request:[%d],ATM_RunLevelStateLast:[%d],ATM_RunLevelStateCurrent:[%d]",
						run_level_request,
						ATM_RunLevelStateLast,
						ATM_RunLevelStateCurrent);

	/*in order to avoid excess notification*/
	ATM_XJMP_GO(ATM_RunLevelStateLast != ATM_RunLevelStateCurrent);

	/*set last state to the message we got*/
    ATM_RunLevelStateLast = run_level_request;

	/*reset completion array*/
	ResetCompsCompletionArray();
#ifndef DISABLE_SYSINIT_DEPENDENCIES

	switch (run_level_request)
	{
    case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
        status = SYSINIT_API_NotifyRunLevelChanged(ATM_sysinitHandle, SYSINIT_API_RunLevelNotificationInitialised);
        break;
    case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
        status = SYSINIT_API_NotifyRunLevelChanged(ATM_sysinitHandle, SYSINIT_API_RunLevelNotificationPrepared);
        break;
    case E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE:
        status = SYSINIT_API_NotifyRunLevelChanged(ATM_sysinitHandle, SYSINIT_API_RunLevelNotificationActive);
        break;
    case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
        status = SYSINIT_API_NotifyRunLevelChanged(ATM_sysinitHandle, SYSINIT_API_RunLevelNotificationPVR);
        break;
    case E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER:
        status = SYSINIT_API_NotifyRunLevelChanged(ATM_sysinitHandle, SYSINIT_API_RunLevelNotificationLowPower);
        break;
    case E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY:
        status = SYSINIT_API_NotifyRunLevelChanged(ATM_sysinitHandle, SYSINIT_API_RunLevelNotificationStandby);
        break;
    case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
		/*terminate sub-components - free memory pool - because cannot be in sub-component's context*/
		AtmSubCompsCompleteTermination();
		shutdown_msg.msg_class = E_ATM_MSG_CLASS_REQUEST_SHUTDOWN;
		status = ATM_SendMessage(&shutdown_msg);

        break;

		default:
            /*assert*/
            /*status: error*/
            break;
	}
#else

#ifdef FEATURE_EMS_TEST_FRAME_WORK

    EMS_SRV_SET_ATMCompStatus(run_level_request);

#endif /* FEATURE_EMS_TEST_FRAME_WORK */

        switch (run_level_request)
        {
            case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
                ATM_LOG_MIL_0("ATM RunLevel Request Initialise Success.");
                status = RunLevelRequestPrepare();
                ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
                run_level_complete_state = ATM_RUN_LEVEL_COMPLETE_STATE_INIT;
                break;
            case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
                ATM_LOG_MIL_0("ATM RunLevel Request Prepare Success.");
                bRunLevelPrepareComplete = true;
                if (bRunLevelActiveStartPending)
                {
                    ATM_LOG_MIL_0("ATM RunLevel Request Active Start...");
                    status = RunLevelRequestActive();
                }
                run_level_complete_state = ATM_RUN_LEVEL_COMPLETE_STATE_PREPARE;
                break;
            case E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE:
#ifdef ENABLE_ATM_TEST_TRIGGER
                ATM_LOG_MIL_0("ATM RunLevel Test Trigger Start...");
                status = ATM_TEST_RunLevelRequestTrigger();
                break;

            case E_ATM_RUN_LEVEL_REQUEST_STATE_TEST_TRIGGER:
                ATM_LOG_LOW_REPORT_0("ATM RunLevel Request Test Trigger Success...");
#endif
                ATM_LOG_MIL_0("ATM RunLevel Request Active Success.");

                bRunLevelActiveComplete = true;
                if(bIsSystemTimeAvailable == false)
                {
                    /*Register for timer events with RTC so that we get to know when TDT arrives*/
                    ATM_LOG_MIL_0("Register for System Time Available Notification in ATM");
                    (void)CORE_RegisterNotifyTimeAvailable(ATM_TimeAvailable);
                }
                run_level_complete_state = ATM_RUN_LEVEL_COMPLETE_STATE_ACTIVE;
                break;
            case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
                ATM_LOG_MIL_0("ATM RunLevel Request PVR Success.");
                run_level_complete_state = ATM_RUN_LEVEL_COMPLETE_STATE_PVR;
                break;
            case E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER:
                run_level_complete_state = ATM_RUN_LEVEL_COMPLETE_STATE_LOWPOWER;
                break;
            case E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY:
                run_level_complete_state = ATM_RUN_LEVEL_COMPLETE_STATE_STANDBY;
                break;
            case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
                run_level_complete_state = ATM_RUN_LEVEL_COMPLETE_STATE_SHUTDOWN;
                break;
        }
#endif /* #ifndef DISABLE_SYSINIT_DEPENDENCIES */

    ATM_EXIT_POINT
	ATM_NotifyRunLevelStatus(run_level_complete_state);
	status = (SYSTEM_STATUS_IS_OK(status))? ATM_STATUS_OK : status;
	ATM_XDEBUG_CHECK_P(status ,ATM_STATUS_OK);
}
/*===========================================================================*/
static void ResetCompsCompletionArray(void)
{
	uint8_t i;

	for (i=0U; i<E_ATM_COMP_HANDLE_LAST; i++)
    {
        ATM_CompsCompletionStatus[i] = false;
	}
}

/* ANBU TRACE:  undefined reference to `ATM_GetVersionString' */
/** @link ATM_GetVersionString ATM_GetVersionString @endlink */
void ATM_GetVersionString(char *pStaticVersionString)
{
    if (pStaticVersionString)
    {
        CREATE_VERSION_STRING(ATM_COMPONENT_NAME, __DATE__, pStaticVersionString)
    }
}


/*===========================================================================*/
static SYSTEM_STATUS RunLevelRequestInitialise(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestInitialise)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    char versionString[COMPONENT_MAX_VERSION_STRING_LENGTH + 1];
    ATM_MSG msg;

    ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_INIT;

    /* Check run level */
	ATM_XERR_CHECK_RAISE( (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_NONE) ||
						  (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN),
						  status, ATM_STATUS_NOT_SUPPORTED);

    /*init local variables*/
    ResetCompsCompletionArray();

    /*Init ATM debug*/
    ATM_DEBUG_Init();

    status = MEMMAN_API_Init();
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*init the ATM memory pool */
    status = ATM_MEMMAN_InitAtmMemoryPool(ATM_CONFIG_SECTION_MEMORY_POOL,
                                          ATM_MEM_POOL_NAME,
                                          ATM_MEM_POOL_DEFAULT_FLAGS,
                                          ATM_MEM_POOL_MAX_SIZE,
                                          ATM_MEM_POOL_GROW_SIZE);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*print version string*/
    (void)ATM_GetVersionString(versionString);
    ATM_LOG_LOW_REPORT_1("ATM version:[%s]", versionString);

    status = SYSTEMITC_API_Init();
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = SYSTEMUTIL_THR_Init();
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*create context*/
    status = SYSTEMUTIL_CTX_ContextCreate(&ATM_Context, AtmMalloc, AtmFree, AtmPrintMsg, AtmPrintError);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*create event queue*/
    status = SYSTEMITC_API_CreateEventQueue(&ATM_QueueMain);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    /*create task*/
    status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&ATM_MainThreadID, ATM_CONFIG_FILE_NAME, ATM_MAIN_THREAD_NAME);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to initialise thread", status);

    status = SYSTEMUTIL_THR_SetDetachState(&ATM_MainThreadID, SYSTEMUTIL_THR_STATE_JOINABLE);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to set thread to joinable state", status);

    status = SYSTEMUTIL_THR_Create(&ATM_MainThreadID, ATM_MAIN_THREAD_NAME, ATM_MainThread, NULL, ATM_Context);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to create thread", status);

	/*send msg*/
    msg.msg_class = E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_INIT;

    status = ATM_SendMessage(&msg);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to send message", status);

    ATM_EXIT_POINT
    return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestPrepare(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestPrepare)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATM_MSG msg;

    ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE;
    /* Check run level */
	ATM_XERR_CHECK_RAISE( (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_INIT),
							status, ATM_STATUS_NOT_SUPPORTED);

    /*send msg*/
    msg.msg_class = E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE;

	status = ATM_SendMessage(&msg);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to send message", status);

    ATM_EXIT_POINT
    return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestActive(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestActive)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATM_MSG msg;

    ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE;

	/* Check run level */
	ATM_XERR_CHECK_RAISE( (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE) ||
						  (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY) ||
						  (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);

    /*send msg*/
    msg.msg_class = E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE;

	status = ATM_SendMessage(&msg);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to send message", status);

    ATM_EXIT_POINT
    return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestPVR(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestPVR)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATM_MSG msg;

    ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_PVR;

    /* Check run level */
	ATM_XERR_CHECK_RAISE( (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_TEST_TRIGGER) ||
	                      (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE) ||
						  (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY) ||
						  (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER),
						  status, ATM_STATUS_NOT_SUPPORTED);

     /*send msg*/
    msg.msg_class = E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_PVR;

	status = ATM_SendMessage(&msg);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to send message", status);

    ATM_EXIT_POINT
    return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestLowPower(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestLowPower)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATM_MSG msg;

    ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER;

    /* Check run level */
    ATM_XERR_CHECK_RAISE( (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);

     /*send msg*/
    msg.msg_class = E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER;

	status = ATM_SendMessage(&msg);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to send message", status);

    ATM_EXIT_POINT
    return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestStandby(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestStandby)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATM_MSG msg;

    ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY;

	/* Check run level */
	ATM_XERR_CHECK_RAISE( (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE) ||
						  (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE) ||
						  (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);

	/*send msg*/
    msg.msg_class = E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY;

	status =ATM_SendMessage(&msg);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to send message", status);

    ATM_EXIT_POINT
    return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS RunLevelRequestShutdown(void)
{
    ATM_DEBUG_DEFINE_FUNC(RunLevelRequestShutdown)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATM_MSG msg;

    ATM_RunLevelStateCurrent = E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN;
	/*check run level*/
	ATM_XERR_CHECK_RAISE( (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE) ||
						  (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY) ||
						  (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER) ||
						  (ATM_RunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR),
						  status, ATM_STATUS_NOT_SUPPORTED);

     /*send msg*/
    msg.msg_class = E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST;
    msg.type      = (uint16_t)E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN;

    status = ATM_SendMessage(&msg);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Failed to send message", status);

	/*release resources in sysinit context*/
	status = ATM_Destroy();

    ATM_EXIT_POINT
    return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AtmSubCompsRunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
    ATM_DEBUG_DEFINE_FUNC(AtmSubCompsRunLevelRequest)

    SYSTEM_STATUS status = ATM_STATUS_OK;	/*function status*/

    /*send run-level request to ATM sub components*/
	status = ATMLIB_RunLevelRequest(run_level_request, AtmCompletionCallback, E_ATM_COMP_HANDLE_ATMLIB);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    ATM_EXIT_POINT
    return status;
}
/*---------------------------------------------------------------------------*/
static void *AtmMalloc( uint32_t size )
{
  return MEMMAN_API_AllocStaticP(ATM_MEMMAN_GetAtmMemoryPoolHandle(), size);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AtmFree( void *ptr )
{
  return MEMMAN_API_FreeStaticP(ATM_MEMMAN_GetAtmMemoryPoolHandle(), ptr);
}
/*---------------------------------------------------------------------------*/
static int AtmPrintMsg(char *msg )
{
  ATM_DEBUG_DEFINE_FUNC(AtmPrintMsg)
  ATM_LOG_LOW_REPORT_1("%s", msg);
  return 0;
}
/*---------------------------------------------------------------------------*/
static int AtmPrintError(char *msg)
{
  ATM_DEBUG_DEFINE_FUNC(AtmPrintError)
  ATM_LOG_ERROR_1("%s", msg);
  return 0;
}
/*---------------------------------------------------------------------------*/
static void AtmCompletionCallback(ATM_RUN_LEVEL_REQUEST_STATE run_level_state,
                                  uint8_t sub_comp_handle,
                                  SYSTEM_STATUS status)
{
    ATM_DEBUG_DEFINE_FUNC(AtmCompletionCallback)
	SYSTEM_STATUS funcStatus = ATM_STATUS_OK;	/*function status*/
    ATM_MSG msg;

	ATM_XERR_GO_P(run_level_state, ATM_RunLevelStateCurrent);

	/*check handle validity*/
	ATM_XERR_GO(sub_comp_handle < E_ATM_COMP_HANDLE_LAST);

    if((ATM_CompsCompletionStatus[sub_comp_handle] == false) &&
       (SYSTEM_STATUS_IS_OK(status)))
    {
        ATM_CompsCompletionStatus[sub_comp_handle] = true;

        if(CheckAllCompsCompletion() == true)
        {
            ATM_LOG_HIGH_REPORT_1("All sub comps complete for run-level:%d", run_level_state);
            /*send msg*/
            msg.msg_class = E_ATM_MSG_CLASS_COMPLETE_RUN_LEVEL_REQUEST;
            msg.type      = (uint16_t)run_level_state;

			funcStatus = ATM_SendMessage(&msg);
			ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(funcStatus), "Failed to send message", status);
        }
    }
    else
    {
        if (ATM_CompsCompletionStatus[sub_comp_handle] == true)
        {
            ATM_LOG_WARNING_2("Excess call to this cb by comp:[%d], for run-level:[%d]", sub_comp_handle, run_level_state);
        }
        if (!SYSTEM_STATUS_IS_OK(status))
        {
			/*tbd - what exactly should be done if status is not OK???*/
            ATM_LOG_WARNING_3("Invalid status:[%d] returned from comp:[%d], for run-level:[%d]",status, sub_comp_handle, run_level_state);
        }
    }

	 ATM_EXIT_POINT
	return;
}
/*---------------------------------------------------------------------------*/
static bool CheckAllCompsCompletion(void)
{
    uint8_t i;

	bool is_comps_complete = false;

	for (i=0U; i<E_ATM_COMP_HANDLE_LAST; i++)
    {
        if (ATM_CompsCompletionStatus[i] == true) {
            is_comps_complete = true;
        } else {
			is_comps_complete = false;
            break;
        }
    }
    return is_comps_complete;
}
/*---------------------------------------------------------------------------*/
static void AtmSubCompsCompleteTermination(void)
{
	ATM_DEBUG_DEFINE_FUNC(AtmSubCompsCompleteTermination)

	SYSTEM_STATUS status = ATM_STATUS_OK;	/*function status*/

	status = ATMLIB_CompleteTermination();

	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	ATM_XDEBUG_CHECK_P(status ,ATM_STATUS_OK);
	ATM_LOG_LOW_REPORT_0("Sub comps terminated & resources freed");

}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ATM_Destroy(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_Destroy)

	SYSTEM_STATUS status = ATM_STATUS_OK;
	void * atm_main_thread_return;

	/*join thread will callling thread in order to release memory pool*/
	status = SYSTEMUTIL_THR_Join(&ATM_MainThreadID, &atm_main_thread_return);
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	/*destroy memory pool*/
	status = ATM_MEMMAN_TermAtmMemoryPool();
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	status = MEMMAN_API_Term();
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	/* delete context */
	status = SYSTEMUTIL_CTX_ContextDestroy(ATM_Context);
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	/*destroy queue */
	status = SYSTEMITC_API_DeleteEventQueue(&ATM_QueueMain);
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	status = SYSTEMITC_API_Term();
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	status = SYSTEMUTIL_THR_Term();
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	/* Terminate DIAG */
	ATM_DEBUG_Term();

	return status;
}
/*---------------------------------------------------------------------------*/
static void* ATM_MainThread(void* args)
{
  ATM_DEBUG_DEFINE_FUNC(ATM_MainThread)

  SYSTEM_STATUS status = ATM_STATUS_OK;
  ATM_MSG msg;
  size_t payload_size;
  uintptr_t dummy = 0U;
  bool loop = true;

  ATM_LOG_FN_ENTRY();

  ATM_LOG_LOW_REPORT_0("Start running ATM main...");

  while(loop == true)
  {
        /*Get a message from the queue */
		status = SYSTEMITC_API_PendEvent(&ATM_QueueMain, SYSTEMITC_API_PEND_FOREVER);
        payload_size = sizeof(ATM_MSG);
		if (SYSTEM_STATUS_IS_OK(status))
		{
			status = SYSTEMITC_API_ReadEvent(&ATM_QueueMain, &dummy, &msg, &payload_size);
			if (SYSTEM_STATUS_IS_OK(status))
			{
				switch(msg.msg_class)
				{
				case E_ATM_MSG_CLASS_CHANGE_RUN_LEVEL_REQUEST:
					ATM_RunLevelRequestChange((ATM_RUN_LEVEL_REQUEST_STATE)msg.type);
					break;
				case E_ATM_MSG_CLASS_COMPLETE_RUN_LEVEL_REQUEST:
					ATM_RunLevelRequestComplete((ATM_RUN_LEVEL_REQUEST_STATE)msg.type);
					break;
				case E_ATM_MSG_CLASS_REQUEST_SHUTDOWN:
					loop = false;
#ifndef DISABLE_SYSINIT_DEPENDENCIES
					(void)SYSINIT_API_NotifyRunLevelChanged(ATM_sysinitHandle, SYSINIT_API_RunLevelNotificationShutdown);
#endif /* #ifndef DISABLE_SYSINIT_DEPENDENCIES */
					break;
				default:
					ATM_LOG_WARNING_1("Unknown message class: %d", msg.msg_class);
					break;
				}
			}
		}
	}

  ATM_LOG_LOW_REPORT_0("Terminating ATM main...");

  return (NULL);
}

#ifdef ENABLE_ATM_TEST_TRIGGER
/* Test API to trigger ATM required APIs, which are calling from other components in Fusion during Init */
SYSTEM_STATUS ATM_TEST_SendMessage(uint16_t msg_class,uint16_t type)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_TEST_SendMessage)
    SYSTEM_STATUS status = ATM_STATUS_OK;
    ATM_MSG msg;

    msg.msg_class = msg_class;
    msg.type      = (uint16_t)type;

    status = ATM_SendMessage(&msg);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    ATM_EXIT_POINT

    return ((status == SYSTEMITC_OK) ? ATM_STATUS_OK : ATM_STATUS_ERROR);

}

/*  Test API to set the ATM current run level state */
void ATM_TEST_SetCurrentRunLevelState(ATM_RUN_LEVEL_REQUEST_STATE ATM_CurrentRunLevelState,ATM_RUN_LEVEL_REQUEST_STATE ATM_LastRunLevelState)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_TEST_SetCurrentRunLevelState)
    SYSTEM_STATUS status = ATM_STATUS_OK;

    ATM_RunLevelStateCurrent = ATM_CurrentRunLevelState;

    /* Check run level */
    ATM_XERR_CHECK_RAISE( (ATM_RunLevelStateLast == ATM_LastRunLevelState),
				status, ATM_STATUS_NOT_SUPPORTED);

    ATM_EXIT_POINT

    return status;
}
#endif

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS ATM_RegisterRunLevelStateCallback(ATM_RUN_LEVEL_STATUS_CALLBACK callback)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_RegisterRunLevelStateCallback)
	ATM_LOG_FN_ENTRY();
	SYSTEM_STATUS status = ATM_STATUS_OK;

	ATM_XERR_CHECK_RAISE(callback != NULL, status, ATM_STATUS_INVALID_PARAMS);

	if(atmRunLevelStateCallback !=NULL)
		ATM_LOG_WARNING_0("!!!ATM Run Level State Callback Already Registered. Now it is overwritting existing callback!!!");

	atmRunLevelStateCallback = callback;

	ATM_EXIT_POINT
	ATM_LOG_FN_EXIT(status);
	return status;
}

/*---------------------------------------------------------------------------*/
static void ATM_NotifyRunLevelStatus(ATM_RUN_LEVEL_COMPLETE_STATE runLevelCompleteState)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_NotifyRunLevelStatus)
	ATM_LOG_FN_ENTRY();

	ATM_RunLevelCompleteState = runLevelCompleteState;

	if(atmRunLevelStateCallback != NULL){
		ATM_LOG_LOW_REPORT_1("Notify run level state to client [%d]",runLevelCompleteState);
		atmRunLevelStateCallback(runLevelCompleteState);
		ATM_LOG_LOW_REPORT_0("Run level state successfully notified to client");
	}
	ATM_LOG_FN_EXIT(ATM_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS ATM_UnregisterRunLevelStateCallback(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_UnregisterRunLevelStateCallback)
	ATM_LOG_FN_ENTRY();
	SYSTEM_STATUS status = ATM_STATUS_OK;

	ATM_XERR_CHECK_RAISE( atmRunLevelStateCallback != NULL, status, ATM_STATUS_INVALID_PARAMS);

	atmRunLevelStateCallback = NULL;

	ATM_EXIT_POINT
	ATM_LOG_FN_EXIT(status);
	return status;
}

/*---------------------------------------------------------------------------*/
ATM_RUN_LEVEL_COMPLETE_STATE ATM_GetRunLevelState(void)
{
	return (ATM_RunLevelCompleteState);
}
