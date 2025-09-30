/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* 
 * This source file implements the methods outlined in asm_deviceman.h. This
 * covers the control of media connections for the ASM.
 */

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */

/* project include files */
#include "asm_debug.h"
#include "asm_common_internal.h"
#include "asm_deviceman.h"
#include "asm_itc.h"
#include "asm_event.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/
ASM_DEFINE_LOGGING_ID
/******************************************************************************\
  \Constants
\******************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static SYSTEMUTIL_THR_Mutex_t ASM_DEVICEMAN_CompletionMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static SYSTEMUTIL_THR_Cond_t ASM_DEVICEMAN_CompletionCond = SYSTEMUTIL_THR_COND_INITIALIZER;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS ASM_DEVICEMAN_PostMsgToQueue(ASM_EVENT_DATA *pEventData);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

SYSTEM_STATUS ASM_DEVICEMAN_Init(void)
{
  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_Init");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_0("Initialise ASM Deviceman..");

  ASM_LOG_FN_EXIT(ASM_COMMON_STATUS_OK);
  return ASM_COMMON_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_Term(void)
{
  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_Term");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_0("Terminate ASM Deviceman..");

  ASM_LOG_FN_EXIT(ASM_COMMON_STATUS_OK);
  return ASM_COMMON_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_Open(MCM_MEDIACONN_HANDLE h_media_connection,
		                             MCM_MEDIACONN_HANDLE h_replace_mc,
                                 MCM_MEDIACONN_TYPE mc_type,
                                 SYSTEMLOCATOR_Handle source_locator,
                                 SYSTEMLOCATOR_Handle destination_locator)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_Open");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_5("h_media_connection 0x%x, h_replace_mc 0x%x, mc_type 0x%x \
                                    ,source locator 0x%x dest locator 0x%x",
                                    h_media_connection, h_replace_mc, mc_type,
                                    source_locator, destination_locator);

  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_OPEN;
  eventData.devicemanData.mc_handle = h_media_connection;
  eventData.devicemanData.parameter.open_params.replace_mc_handle = h_replace_mc;
  eventData.devicemanData.parameter.open_params.mc_type = mc_type;
  eventData.devicemanData.parameter.open_params.source_locator = source_locator;
  eventData.devicemanData.parameter.open_params.destination_locator = destination_locator;
  eventData.devicemanData.post_on_completion = true;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  ASM_LOG_FN_EXIT(status);
  return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_Prepare(MCM_MEDIACONN_HANDLE h_media_connection,
                                    ASM_DEVICEMAN_Activity activity)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_Prepare");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_2("h_media_connection 0x%x, activity 0x%x",
                   h_media_connection, activity);

  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_PREPARE;
  eventData.devicemanData.mc_handle = h_media_connection;
  eventData.devicemanData.parameter.prepare_free_activity = activity;
  eventData.devicemanData.post_on_completion = false;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  /* Return to the MCM. Listeners will be notified when the async operation completes. */
  ASM_LOG_FN_EXIT(status);
  return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_Run(MCM_MEDIACONN_HANDLE h_media_connection)
{
  /* Nothing to do... */
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_Run");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_1("h_media_connection 0x%x", h_media_connection);

  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_RUN;
  eventData.devicemanData.mc_handle = h_media_connection;
  eventData.devicemanData.post_on_completion = false;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  /* Return to the MCM. Listeners will be notified when the async operation completes. */
  ASM_LOG_FN_EXIT(status);
  return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_Stop(MCM_MEDIACONN_HANDLE h_media_connection)
{
  /* Nothing to do... */
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_Stop");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_1("h_media_connection 0x%x", h_media_connection);

  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_STOP;
  eventData.devicemanData.mc_handle = h_media_connection;
  eventData.devicemanData.post_on_completion = false;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  /* Return to the MCM. Listeners will be notified when the async operation completes. */
  ASM_LOG_FN_EXIT(status);
  return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_Free(MCM_MEDIACONN_HANDLE h_media_connection,
                                 ASM_DEVICEMAN_Activity activity)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_Free");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_2("h_media_connection 0x%x, activity 0x%x",
                   h_media_connection, activity);

  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_FREE;
  eventData.devicemanData.mc_handle = h_media_connection;
  eventData.devicemanData.parameter.prepare_free_activity = activity;
  eventData.devicemanData.post_on_completion = false;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  /* Return to the MCM. Listeners will be notified when the async operation completes. */
  ASM_LOG_FN_EXIT(status);
  return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_Close(MCM_MEDIACONN_HANDLE h_media_connection)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_Close");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_1("h_media_connection 0x%x", h_media_connection);

  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_CLOSE;
  eventData.devicemanData.mc_handle = h_media_connection;
  eventData.devicemanData.post_on_completion = true;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  ASM_LOG_FN_EXIT(status);

  return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_RegisterListenerMso(ASM_MSO_LISTENER listener)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;
  
  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_RegisterListenerMso");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_1 ("ASM_MSO_LISTENER ptr =%p", listener);
  
  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_REG_MSO_LISTENER;
  eventData.devicemanData.parameter.mso_listener = listener;
  eventData.devicemanData.post_on_completion = true;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  ASM_LOG_FN_EXIT(status);

  return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_UnRegisterListenerMso(ASM_MSO_LISTENER listener)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_UnRegisterListenerMso");
  ASM_LOG_FN_ENTRY();
  
  ASM_LOG_LOW_REPORT_1 ("ASM_MSO_LISTENER ptr =%p", listener);

  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_UNREG_MSO_LISTENER;
  eventData.devicemanData.parameter.mso_listener = listener;
  eventData.devicemanData.post_on_completion = true;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  ASM_LOG_FN_EXIT(status);
  return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_RegisterActivityResponseListener(ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_RegisterActivityResponseListener");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_1("ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER ptr =%p", listener);

  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_REG_ACT_LISTENER;
  eventData.devicemanData.parameter.activity_listener = listener;
  eventData.devicemanData.post_on_completion = true;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  ASM_LOG_FN_EXIT(status);

  return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_UnRegisterActivityResponseListener(ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_UnRegisterActivityResponseListener");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_1("ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER ptr =%p", listener);
  
  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_UNREG_ACT_LISTENER;
  eventData.devicemanData.parameter.activity_listener = listener;
  eventData.devicemanData.post_on_completion = true;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  ASM_LOG_FN_EXIT(status);
  return (status);
}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_UpdateMediaSelectionObject(MCM_MEDIACONN_HANDLE h_media_connection,
                                                       SYSTEMOBJECT_HANDLE mso_handle)

{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  ASM_EVENT_DATA eventData;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_UpdateMediaSelectionObject");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_2("MCM Media Connection handle 0x%x MSO Handle 0x%x",
              h_media_connection, mso_handle);

  eventData.devicemanData.action = ASM_MEDIACONN_ACTION_UPDATE_MSO;
  eventData.devicemanData.mc_handle = h_media_connection;
  eventData.devicemanData.parameter.mso_handle = mso_handle;
  eventData.devicemanData.post_on_completion = true;

  status = ASM_DEVICEMAN_PostMsgToQueue(&eventData);

  ASM_LOG_FN_EXIT(status);

  return (status);
}

/*===========================================================================*/
/** @brief Post a message to ASM's message queue so that this activity gets actioned in the
 *  context of the ASM thread.
 *  If the API is synchronous we will pend on a semaphore post to let us know that the activity
 *  has completed.
 *
 *  @param[in] pEventData Pointer to the message payload that will be sent.
 *
 *  @retval ASM_COMMON_STATUS_OK in case of success.
 *  @retval ASM_COMMON_STATUS_FAILURE in case of error.
 */
/*===========================================================================*/
static SYSTEM_STATUS ASM_DEVICEMAN_PostMsgToQueue(ASM_EVENT_DATA *pEventData)
{
  SYSTEM_STATUS postStatus = SYSTEM_STATUS_INVALID_VALUE;
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
  bool	completionMutexLocked = false;

  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_PostMsgToQueue");

  if (pEventData->devicemanData.post_on_completion == true)
  {
	pEventData->devicemanData.pCompletionMutex = &ASM_DEVICEMAN_CompletionMutex;
	pEventData->devicemanData.pCompletionCond = &ASM_DEVICEMAN_CompletionCond;
	
    status = SYSTEMUTIL_THR_MutexLock(pEventData->devicemanData.pCompletionMutex);
	ASM_ERR_OK_GO(status);
    completionMutexLocked = true;
  }
  else
  {
	pEventData->devicemanData.pCompletionMutex = NULL;
	pEventData->devicemanData.pCompletionCond = NULL;
  }
  pEventData->devicemanData.result = &postStatus;

  if (SYSTEMITC_OK == SYSTEMITC_API_PostEvent(ASM_ITC_GetMainQueueHandle(),
                                              (uint32_t)E_ASM_EVENT_TYPE_DEVICEMAN,
                                              (void*)pEventData,
                                              (uint32_t)sizeof(ASM_EVENT_DATA)))
  {
    if (pEventData->devicemanData.post_on_completion == true)
    {
      status = SYSTEMUTIL_STATUS_OK;

      ASM_LOG_LOW_REPORT_1("Pending on DEVICEMAN request 0x%x", pEventData->devicemanData.action);

      while ((*(pEventData->devicemanData.result) == SYSTEM_STATUS_INVALID_VALUE) && (status == SYSTEMUTIL_STATUS_OK))
      {
        status = SYSTEMUTIL_THR_CondWait(pEventData->devicemanData.pCompletionCond, pEventData->devicemanData.pCompletionMutex);
      }
      ASM_ERR_OK_GO(status);
      /* postStatus will have now been updated by the ITC handler */
    }
    else
    {
      /* All is well */
      postStatus = ASM_COMMON_STATUS_OK;
    }
  }
  else
  {
      postStatus = ASM_COMMON_STATUS_FAILURE;
  }

  ASM_EXIT_POINT

  if (completionMutexLocked == true)
  {	
	SYSTEMUTIL_THR_MutexUnlock(pEventData->devicemanData.pCompletionMutex);
  }

  if ( !SYSTEM_STATUS_IS_OK(status))
  {
    ASM_LOG_ERROR_0 ("Failed to wait for DEVICEMAN request completion - change may not be complete at function exit");
  }

  return postStatus;
}
/*===========================================================================*/





