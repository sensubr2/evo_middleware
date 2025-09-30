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
#include "asm_sysinit_event.h"
#include "asm_deviceman_event.h"
#include "asm_itc.h"
#include "asmlib.h"
#include "asm_mpl_vgv.h"
#include "asm_mpl_session.h"
#include "asmlib_mpl_api.h"
#ifdef ENABLE_ASM_TEST_TRIGGER
#include "asm_test.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID
/* Added the define DISABLE_SYSINIT_DEPENDENCIES to resolve the sysinit dependencies  */
#define DISABLE_SYSINIT_DEPENDENCIES
/*****************************************************************************\
  \Variables
\*****************************************************************************/
#ifndef DISABLE_SYSINIT_DEPENDENCIES
static SYSINIT_ComponentHandle AsmCurrSysInitHandle = SYSINIT_INVALID_COMPONENT_HANDLE;
#endif
extern ASM_RUN_LEVEL_REQUEST  AsmCurrentRunLevelRequest;
extern bool bAsmRunLevelPrepareComplete;
extern bool bAsmRunLevelActiveStartPending;
extern bool bAsmRunLevelActiveComplete;
extern bool bAsmRunLevelPvrStartPending;
extern bool bAsmIsSystemTimeAvailable;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS AsmSysInitEvent_Initialise(const ASM_SYSINIT_CB_PARAMS *pCbData);
static SYSTEM_STATUS AsmSysInitEvent_Prepare(const ASM_SYSINIT_CB_PARAMS *pCbData);
static SYSTEM_STATUS AsmSysInitEvent_Active(const ASM_SYSINIT_CB_PARAMS *pCbData);
static SYSTEM_STATUS AsmSysInitEvent_PVR(const ASM_SYSINIT_CB_PARAMS *pCbData);
static SYSTEM_STATUS AsmSysInitEvent_LowPower(const ASM_SYSINIT_CB_PARAMS *pCbData);
static SYSTEM_STATUS AsmSysInitEvent_Standby(const ASM_SYSINIT_CB_PARAMS *pCbData);
static SYSTEM_STATUS AsmSysInitEvent_Shutdown(const ASM_SYSINIT_CB_PARAMS *pCbData);
static void ASM_TimeAvailable(const NDS_TIME *nds_time);

static void AsmSysInitEvent_AsmLibCompletetionCB(SYSTEM_STATUS nStatus, 
	ASMLIB_RunLevelState eNewState, uint32_t nTag);

extern SYSTEM_STATUS ASM_Internal_RunLevelRequest(ASM_RUN_LEVEL_REQUEST newstate );

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/** @brief Callback function to be notified when RTC time is available.
**         This function must be registered with CORE_RegisterNotifyTimeAvailable()
**         so that we get to know when TDT arrives.
**  @Paramout nds_time - Time information.
**  @Returnval void
*/
static void ASM_TimeAvailable(const NDS_TIME *nds_time)
{
    SYSTEM_STATUS status = ATM_STATUS_ERROR;

    DIAG_DECLARE_FUNCTION("ASM_TimeAvailable");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_MIL_0("System Time available..");
    bAsmIsSystemTimeAvailable = true;

    /*Request ASM to move to PVR state if PVR request is in pending state*/
    if(bAsmRunLevelPvrStartPending)
    {
        /*Move ASM to PVR state*/
        ASM_LOG_MIL_0("ASM RunLevel Request PVR Start...");
        status = ASM_Internal_RunLevelRequest(ASM_RUN_LEVEL_REQUEST_PVR);
        ASM_ERR_OK_GO(status);
        bAsmRunLevelPvrStartPending = false;
    }

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_SYSINIT_EVENT_HandleRunLevelChange(const ASM_SYSINIT_CB_PARAMS *pCbData)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

  DIAG_DECLARE_FUNCTION("ASM_SYSINIT_EVENT_HandleRunLevelChange");
  ASM_LOG_FN_ENTRY();

  if (pCbData != NULL)
  {
   ASM_LOG_LOW_REPORT_1("RunLevelChange[%u]", pCbData->new_run_level);

    switch(pCbData->new_run_level)
    {

      case ASM_RUN_LEVEL_REQUEST_Initialise :
        status = AsmSysInitEvent_Initialise(pCbData);
        break;

      case ASM_RUN_LEVEL_REQUEST_Prepare :
        status = AsmSysInitEvent_Prepare(pCbData);
        break;

      case ASM_RUN_LEVEL_REQUEST_Active :
        status = AsmSysInitEvent_Active(pCbData);
        break;

      case ASM_RUN_LEVEL_REQUEST_PVR :
        status = AsmSysInitEvent_PVR(pCbData);
        break;

      case ASM_RUN_LEVEL_REQUEST_LOWPOWER:
        status = AsmSysInitEvent_LowPower(pCbData);
        break;

      case ASM_RUN_LEVEL_REQUEST_Standby :
        status = AsmSysInitEvent_Standby(pCbData);
        break;
        
      case ASM_RUN_LEVEL_REQUEST_Shutdown :
        status = AsmSysInitEvent_Shutdown(pCbData);
        break;
  
      default:
        ASM_LOG_ERROR_1("Unexpected run sysinit runlevel %d",pCbData->new_run_level);
        status = ASM_COMMON_STATUS_FAILURE;
        break;
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
#ifndef DISABLE_SYSINIT_DEPENDENCIES
      AsmCurrSysInitHandle = pCbData->handle;
#endif
    }
  }
  ASM_LOG_FN_EXIT(status);
  return status;
  
}

/*===========================================================================*/
SYSTEM_STATUS ASM_SYSINIT_EVENT_HandleRunLevelComplete(const ASM_SYSINIT_COMPLETION_PARAMS *pCbData)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

  DIAG_DECLARE_FUNCTION("ASM_SYSINIT_EVENT_HandleRunLevelComplete");
  ASM_LOG_FN_ENTRY();

  if (pCbData != NULL)
  {
#ifndef DISABLE_SYSINIT_DEPENDENCIES
    switch(pCbData->new_run_level)
    {
      case ASMLIB_RunLevelStateInitialized:
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Initialise;
        status = SYSINIT_API_NotifyRunLevelChanged(AsmCurrSysInitHandle,
                                                   SYSINIT_API_RunLevelNotificationInitialised);
        break;

      case ASMLIB_RunLevelStatePrepared:
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Prepare;
        status = SYSINIT_API_NotifyRunLevelChanged(AsmCurrSysInitHandle,
                                                   SYSINIT_API_RunLevelNotificationPrepared);
        break;

      case ASMLIB_RunLevelStateActive:
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Active;
        status = SYSINIT_API_NotifyRunLevelChanged(AsmCurrSysInitHandle,
                                                   SYSINIT_API_RunLevelNotificationActive);
        break;

      case ASMLIB_RunLevelStatePVR:
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_PVR;
        status = SYSINIT_API_NotifyRunLevelChanged(AsmCurrSysInitHandle,
                                                   SYSINIT_API_RunLevelNotificationPVR);
        break;

      case ASMLIB_RunLevelStateLowPower:
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_LOWPOWER;
        status = SYSINIT_API_NotifyRunLevelChanged(AsmCurrSysInitHandle,
                                                   SYSINIT_API_RunLevelNotificationLowPower);
        break;

      case ASMLIB_RunLevelStateStandby:
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Standby;
        status = SYSINIT_API_NotifyRunLevelChanged(AsmCurrSysInitHandle,
                                                   SYSINIT_API_RunLevelNotificationStandby);
        break;

      case ASMLIB_RunLevelStateShutdown:
        status = ASMLIB_Terminate();
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        status = SYSTEMITC_API_PostEvent(ASM_ITC_GetMainQueueHandle(), (uint32_t)E_ASM_EVENT_TYPE_SHUTDOWN, NULL, 0U);
        if (!(SYSTEM_STATUS_IS_OK(status)))
        {
            ASM_LOG_ERROR_0("SYSTEMITC_API_PostEvent shutdown failed");
        }
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Shutdown;
        status = SYSINIT_API_NotifyRunLevelChanged(AsmCurrSysInitHandle,
                                                   SYSINIT_API_RunLevelNotificationShutdown);
        break;

      default:
        ASM_LOG_ERROR_1("Unexpected complete sysinit runlevel %d",pCbData->new_run_level);
        status = ASM_COMMON_STATUS_FAILURE;
        break;
    }
#else
    switch(pCbData->new_run_level)
    {
      case ASMLIB_RunLevelStateInitialized:
        ASM_LOG_MIL_0("ASM RunLevel Request Initialise Success.");
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Initialise;
        status = ASM_Internal_RunLevelRequest( ASM_RUN_LEVEL_REQUEST_Prepare);
        break;

      case ASMLIB_RunLevelStatePrepared:
        ASM_LOG_MIL_0("ASM RunLevel Request Prepare Success.");
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Prepare;
        bAsmRunLevelPrepareComplete = true;
        if(bAsmRunLevelActiveStartPending)
        {
            ASM_LOG_MIL_0("ASM RunLevel Request Active Start...");
            status = ASM_Internal_RunLevelRequest( ASM_RUN_LEVEL_REQUEST_Active);
        }
        break;

      case ASMLIB_RunLevelStateActive:
        ASM_LOG_MIL_0("ASM RunLevel Request Active Success.");
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Active;

#ifdef ENABLE_ASM_TEST_TRIGGER
        /***************************/
        /*****Test Code Start*******/
        /***************************/
        ASM_LOG_LOW_REPORT_0("Start Creating ASM Test Thread and Initialise ASM Deviceman,Session,Playlist....");
        if(ASM_TEST_Request(ASM_TEST_REQUEST_INIT) != ASM_COMMON_STATUS_OK)
        {
            ASM_LOG_ERROR_0("ASM_TEST_Request is Failed for ASM_TEST_REQUEST_INIT..!!!");
            status = ASM_COMMON_STATUS_FAILURE;
        }
        else
        {
            ASM_LOG_LOW_REPORT_0("ASM_TEST_Request is triggered for ASM_TEST_REQUEST_INIT..");
            status = ASM_COMMON_STATUS_OK;
        }
        /*************************/
        /*****Test Code END*******/
        /*************************/
#endif
        bAsmRunLevelActiveComplete = true;
        if(bAsmIsSystemTimeAvailable == false)
        {
            /*Register for timer events with RTC so that we get to know when TDT arrives*/
            ASM_LOG_MIL_0("Register for System Time Available Notification in ASM");
            (void)CORE_RegisterNotifyTimeAvailable(ASM_TimeAvailable);
        }
        break;

      case ASMLIB_RunLevelStatePVR:
        ASM_LOG_MIL_0("ASM RunLevel Request PVR Success.");
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_PVR;

#ifdef ENABLE_ASM_TEST_TRIGGER
        /***************************/
        /*****Test Code Start*******/
        /***************************/
        ASM_LOG_LOW_REPORT_0("Start Verifying ASM Functionality");
        if(ASM_TEST_Request(ASM_TEST_REQUEST_RUN) != ASM_COMMON_STATUS_OK)
        {
            ASM_LOG_ERROR_0("ASM_TEST_Request is Failed for ASM_TEST_REQUEST_RUN..!!!");
            status = ASM_COMMON_STATUS_FAILURE;
        }
        else
        {
            ASM_LOG_LOW_REPORT_0("ASM_TEST_Request is triggered for ASM_TEST_REQUEST_RUN..");
            status = ASM_COMMON_STATUS_OK;
        }
        /*************************/
        /*****Test Code END*******/
        /*************************/
#endif
        break;

      case ASMLIB_RunLevelStateLowPower:
        ASM_LOG_MIL_0("ASM RunLevel Request Lowpower Success.");
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_LOWPOWER;
        break;

      case ASMLIB_RunLevelStateStandby:
        ASM_LOG_MIL_0("ASM RunLevel Request Standby Success.");
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Standby;
        break;

      case ASMLIB_RunLevelStateShutdown:
        ASM_LOG_MIL_0("ASM RunLevel Request Shutdown Success.");
        status = ASMLIB_Terminate();
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
        status = SYSTEMITC_API_PostEvent(ASM_ITC_GetMainQueueHandle(), (uint32_t)E_ASM_EVENT_TYPE_SHUTDOWN, NULL, 0U);
        if (!(SYSTEM_STATUS_IS_OK(status)))
        {
            ASM_LOG_ERROR_0("SYSTEMITC_API_PostEvent shutdown failed");
        }
        AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Shutdown;
        break;
      default:
        ASM_LOG_ERROR_1("Unexpected complete sysinit runlevel %d",pCbData->new_run_level);
        status = ASM_COMMON_STATUS_FAILURE;
        break;
    }
#endif
    ASM_NotifyRunLevelStatus(pCbData->new_run_level);
  }
  ASM_LOG_FN_EXIT(status);
  return status;
}

/*===========================================================================*/
/*---------------------------------------------------------------------------*/
/*   ASM Deviceman Handlers                                                  */
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmSysInitEvent_Initialise(const ASM_SYSINIT_CB_PARAMS *pCbData)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  
  DIAG_DECLARE_FUNCTION("AsmSysInitEvent_Initialise");
  ASM_LOG_FN_ENTRY();
  
  status = ASM_DEVICEMAN_EVENT_Init();
  ASM_ERR_OK_GO(status);

  status = ASMLIB_RunLevelRequest(ASMLIB_RunLevelStateInitialized, AsmSysInitEvent_AsmLibCompletetionCB);
  ASM_ERR_OK_GO(status);

  ASM_EXIT_POINT
  ASM_LOG_FN_EXIT(status);
  return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmSysInitEvent_Prepare(const ASM_SYSINIT_CB_PARAMS *pCbData)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  
  DIAG_DECLARE_FUNCTION("AsmSysInitEvent_Prepare");
  ASM_LOG_FN_ENTRY();

  status = SYSTEMLOCATOR_Init();
  ASM_ERR_OK_GO(status);

  status = SYSTEMSTRING_Init();
  ASM_ERR_OK_GO(status);

  status = SYSTEMOBJECT_Init();
  ASM_ERR_OK_GO(status);

  status = ASMLIB_RunLevelRequest(ASMLIB_RunLevelStatePrepared, AsmSysInitEvent_AsmLibCompletetionCB);
  ASM_ERR_OK_GO(status);
  
  ASM_EXIT_POINT
  ASM_LOG_FN_EXIT(status);
  return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmSysInitEvent_Active(const ASM_SYSINIT_CB_PARAMS *pCbData)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
	
	DIAG_DECLARE_FUNCTION("AsmSysInitEvent_Active");
	ASM_LOG_FN_ENTRY();

	status = ASMLIB_RunLevelRequest(ASMLIB_RunLevelStateActive, AsmSysInitEvent_AsmLibCompletetionCB);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_VGV_Init();
	ASM_ERR_OK_GO(status);

	status = ASM_SendMessage(E_ASM_EVENT_TYPE_SUBSCRIBER_CONFIG_UPDATE, NULL, 0U);
	ASM_ERR_OK_GO(status);


ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmSysInitEvent_PVR(const ASM_SYSINIT_CB_PARAMS *pCbData)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AsmSysInitEvent_PVR");
	ASM_LOG_FN_ENTRY();

	status = ASMLIB_RunLevelRequest(ASMLIB_RunLevelStatePVR, AsmSysInitEvent_AsmLibCompletetionCB);
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmSysInitEvent_LowPower(const ASM_SYSINIT_CB_PARAMS *pCbData)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AsmSysInitEvent_LowPower");
	ASM_LOG_FN_ENTRY();

	status = ASMLIB_RunLevelRequest(ASMLIB_RunLevelStateLowPower, AsmSysInitEvent_AsmLibCompletetionCB);
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmSysInitEvent_Standby(const ASM_SYSINIT_CB_PARAMS *pCbData)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AsmSysInitEvent_Standby");
	ASM_LOG_FN_ENTRY();

	status = ASMLIB_RunLevelRequest(ASMLIB_RunLevelStateStandby, AsmSysInitEvent_AsmLibCompletetionCB);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmSysInitEvent_Shutdown(const ASM_SYSINIT_CB_PARAMS *pCbData)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AsmSysInitEvent_Shutdown");
	ASM_LOG_FN_ENTRY();

	status = ASM_MPL_VGV_Term();
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	temp_status = ASM_DEVICEMAN_EVENT_Term();
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));

	status = ASMLIB_RunLevelRequest(ASMLIB_RunLevelStateShutdown, AsmSysInitEvent_AsmLibCompletetionCB);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = temp_status;
	}

	ASM_LOG_FN_EXIT(status);
	return status;
}
/*---------------------------------------------------------------------------*/
static void AsmSysInitEvent_AsmLibCompletetionCB(SYSTEM_STATUS nStatus, 
												 ASMLIB_RunLevelState eNewState,
												 uint32_t nTag)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;
  
  DIAG_DECLARE_FUNCTION("AsmSysInitEvent_AsmLibCompletetionCB");
  ASM_LOG_FN_ENTRY();
  
  if (SYSTEM_STATUS_IS_OK(nStatus))
  {
    eventData.completionParams.new_run_level = eNewState;
    status = SYSTEMITC_API_PostEvent(ASM_ITC_GetMainQueueHandle(),
							  (uint32_t)E_ASM_EVENT_TYPE_RUN_LEVEL_COMPLETE,
							  (void*)&eventData,
							  (uint32_t)sizeof(ASM_EVENT_DATA));
    if (!(SYSTEM_STATUS_IS_OK(status)))
    {
	    ASM_LOG_ERROR_1("Failed to send RUN_LEVEL_COMPLETE msg on run level %d", eNewState);
    }
  }
  else
  {
    ASM_LOG_ERROR_2("Returned status on run level %d is %d. Notifocations will not be sent to sysinit.",
                     eNewState, nStatus);
  }

  ASM_LOG_FN_EXIT(status);
  return;
}
/*---------------------------------------------------------------------------*/

SYSTEM_STATUS ASM_SYSINIT_HandleSubscriptionChange(ASMLIB_SUBSCRIPTION_STATUS eNewSubscriptionStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_SYSINIT_HandleSubscriptionChange");
	ASM_LOG_FN_ENTRY();

	if(eNewSubscriptionStatus != E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN)
	{
		status = ASM_MPL_SESSION_SetStatus(eNewSubscriptionStatus);
		if(status == ASM_COMMON_SESSION_STATUS_NOT_READY)
		{
			status = ASM_COMMON_STATUS_OK;
		}
		ASM_ERR_OK_GO(status);

		status = ASMLIB_SetSubscriptionStatus(eNewSubscriptionStatus);
		ASM_ERR_OK_GO(status);

		if (eNewSubscriptionStatus==E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED) 
		{
			ASM_LOG_MIL_DYNAMIC_ENABLED();
		}
		else
		{
			if (eNewSubscriptionStatus==E_ASMLIB_SUBSCRIPTION_STATUS_DISABLED) 
			{
				ASM_LOG_MIL_DYNAMIC_DISABLED();
			}
		}
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
	return status;
}
                                                                       
