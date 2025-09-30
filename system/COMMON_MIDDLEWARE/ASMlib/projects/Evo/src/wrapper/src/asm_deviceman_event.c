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
#include "systemobject.h"
#include "systemobject_esi.h"
#include "systemobject_sci.h"


/* project include files */
#include "asm_debug.h"
#include "asm_common_internal.h"
#include "asm_deviceman.h"
#include "asm_deviceman_event.h"
#include "asm_mpl_session.h"
#include "asm_itc.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID


#define ASM_LISTENER_LOCK()     (void)SYSTEMUTIL_THR_MutexLock(&AsmDevicemanEventListenerMutex)
#define ASM_LISTENER_UNLOCK()   (void)SYSTEMUTIL_THR_MutexUnlock(&AsmDevicemanEventListenerMutex)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Registered status listener */
static ASM_MSO_LISTENER AsmDevicemanEventMsoListener = NULL;
/* Registered state listener */
static ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER AsmDevicemanEventActivityListener = NULL;
/* Listener mutex*/
static SYSTEMUTIL_THR_Mutex_t 		AsmDevicemanEventListenerMutex;
static bool AsmDevicemanEventInit = false;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS AsmDevicemanEvent_Open(MCM_MEDIACONN_HANDLE h_media_connection,
                                        MCM_MEDIACONN_HANDLE h_replace_mc,
                                        MCM_MEDIACONN_TYPE mc_type,
                                        SYSTEMLOCATOR_Handle source_locator,
                                        SYSTEMLOCATOR_Handle destination_locator);
static SYSTEM_STATUS  AsmDevicemanEvent_Prepare(MCM_MEDIACONN_HANDLE h_media_connection,
                                            ASM_DEVICEMAN_Activity activity);
static SYSTEM_STATUS  AsmDevicemanEvent_Run(MCM_MEDIACONN_HANDLE h_media_connection);
static SYSTEM_STATUS  AsmDevicemanEvent_Stop(MCM_MEDIACONN_HANDLE h_media_connection);
static SYSTEM_STATUS  AsmDevicemanEvent_Free(MCM_MEDIACONN_HANDLE h_media_connection,
                                         ASM_DEVICEMAN_Activity activity);
static SYSTEM_STATUS  AsmDevicemanEvent_Close(MCM_MEDIACONN_HANDLE h_media_connection);
static SYSTEM_STATUS  AsmDevicemanEvent_RegActivityResponseListener(ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER response_listener);
static SYSTEM_STATUS  AsmDevicemanEvent_UnRegActivityResponseListener(ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER response_listener);
static SYSTEM_STATUS  AsmDevicemanEvent_RegisterListenerMso(ASM_MSO_LISTENER listener);
static SYSTEM_STATUS  AsmDevicemanEvent_UnRegisterListenerMso(ASM_MSO_LISTENER listener);
static SYSTEM_STATUS  AsmDevicemanEvent_UpdateMediaSelectionObject(MCM_MEDIACONN_HANDLE h_media_connection,
                                                              SYSTEMOBJECT_HANDLE mso_handle);

static void  AsmDevicemanEvent_NotifyState(MCM_MEDIACONN_HANDLE h_media_connection,
                                           MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                           ASM_DEVICEMAN_Activity activity,
                                           SYSTEM_STATUS status);

static SYSTEM_STATUS ASM_DEVICEMAN_EVENT_HandleMPLStopped(ASM_COMMON_SESSION_HANDLE hSession);

static void AsmDevicemanEvent_NotifyMso(ASM_COMMON_SESSION_HANDLE sessionHandle,
					SYSTEMOBJECT_HANDLE mso_handle);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_EVENT_HandleDeviceManEvent(const ASM_ITC_PL_MEDIACONN_DEVICEMAN_EVENT *pDevicemanData)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  
  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_EVENT_HandleDeviceManEvent");
  ASM_LOG_FN_ENTRY();

  switch(pDevicemanData->action) 
  {
   
    case ASM_MEDIACONN_ACTION_OPEN :
      status = AsmDevicemanEvent_Open(pDevicemanData->mc_handle,
                                  pDevicemanData->parameter.open_params.replace_mc_handle,
                                  pDevicemanData->parameter.open_params.mc_type,
                                  pDevicemanData->parameter.open_params.source_locator,
                                  pDevicemanData->parameter.open_params.destination_locator);
      break;
    case ASM_MEDIACONN_ACTION_PREPARE :
        status = AsmDevicemanEvent_Prepare(pDevicemanData->mc_handle,
                                       pDevicemanData->parameter.prepare_free_activity);
        break;
    case ASM_MEDIACONN_ACTION_RUN :
        status = AsmDevicemanEvent_Run(pDevicemanData->mc_handle);
        break;
    case ASM_MEDIACONN_ACTION_STOP :
        status = AsmDevicemanEvent_Stop(pDevicemanData->mc_handle);
        break;
    case ASM_MEDIACONN_ACTION_FREE :
        status = AsmDevicemanEvent_Free(pDevicemanData->mc_handle,
                                    pDevicemanData->parameter.prepare_free_activity);
        break;
    case ASM_MEDIACONN_ACTION_CLOSE :
        status = AsmDevicemanEvent_Close(pDevicemanData->mc_handle);
        break;
    case ASM_MEDIACONN_ACTION_REG_ACT_LISTENER :
        status = AsmDevicemanEvent_RegActivityResponseListener(pDevicemanData->parameter.activity_listener);
        break;
    case ASM_MEDIACONN_ACTION_UNREG_ACT_LISTENER :
        status = AsmDevicemanEvent_UnRegActivityResponseListener(pDevicemanData->parameter.activity_listener);
        break;
    case ASM_MEDIACONN_ACTION_REG_MSO_LISTENER :
        status = AsmDevicemanEvent_RegisterListenerMso(pDevicemanData->parameter.mso_listener);
        break;
    case ASM_MEDIACONN_ACTION_UNREG_MSO_LISTENER :
        status = AsmDevicemanEvent_UnRegisterListenerMso(pDevicemanData->parameter.mso_listener);
        break;
    case ASM_MEDIACONN_ACTION_UPDATE_MSO :
        status = AsmDevicemanEvent_UpdateMediaSelectionObject(pDevicemanData->mc_handle,
                                                          pDevicemanData->parameter.mso_handle);
        break;
  
    default:
      ASM_LOG_ERROR_1("Unknown device managaer action %d",pDevicemanData->action);
      break;
  }

  if (pDevicemanData->post_on_completion == true)
  {
	(void) SYSTEMUTIL_THR_MutexLock(pDevicemanData->pCompletionMutex);	

      if (pDevicemanData->result != NULL)
      {
          *(pDevicemanData->result) = status;
      }
	  
	(void) SYSTEMUTIL_THR_CondBroadcast(pDevicemanData->pCompletionCond);
	(void) SYSTEMUTIL_THR_MutexUnlock(pDevicemanData->pCompletionMutex);
  }    

  ASM_LOG_FN_EXIT(status);
  return status;
  
}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_EVENT_ReceiveMessage(ASM_EVENT_TYPE eEventType,
												 const uint32_t* pPayload, 
												 uint32_t nPayloadSize)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_EVENT_DATA *eventData;

	DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_EVENT_ReceiveMessage");
	ASM_LOG_FN_ENTRY();
	switch (eEventType)
	{
	case E_ASM_EVENT_TYPE_SESSION_STOPPED:
		status = ASM_DEVICEMAN_EVENT_HandleMPLStopped(*((ASM_COMMON_SESSION_HANDLE*)(void *)pPayload));
		break;
	case E_ASM_EVENT_TYPE_NOTIFY_PROMO_AT_SUBSTITUTION_START:
		eventData = (ASM_EVENT_DATA*)pPayload;
		AsmDevicemanEvent_NotifyMso(eventData->promoNotifyEvent.hSession, eventData->promoNotifyEvent.mso_handle);
		break;
	default:
		break;
	}

	ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_EVENT_Init ()
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
  
  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_EVENT_Init");
  ASM_LOG_FN_ENTRY();
  
  if (AsmDevicemanEventInit == false)
  {
	status = SYSTEMUTIL_THR_MutexInit (&AsmDevicemanEventListenerMutex, NULL, ASM_ITC_GetMainCtxHandle());
	ASM_ERR_OK_GO(status);	
    AsmDevicemanEventInit = true;
  }
  else
  {
    ASM_LOG_ERROR_0("ASM_DEVICEMAN_EVENT already initialized.");
    status = ASM_COMMON_STATUS_FAILURE;
  }
  
  ASM_EXIT_POINT
  ASM_LOG_FN_EXIT(status);
  return status;
}
/*===========================================================================*/
SYSTEM_STATUS ASM_DEVICEMAN_EVENT_Term()
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
  
  DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_EVENT_Term");
  ASM_LOG_FN_ENTRY();
  
  if (AsmDevicemanEventInit == true)
  {
	status = SYSTEMUTIL_THR_MutexDestroy(&AsmDevicemanEventListenerMutex);
	ASM_ERR_OK_GO(status);
    AsmDevicemanEventInit = false;
  }
  else
  {
    ASM_LOG_ERROR_0("ASM_DEVICEMAN_EVENT not initialized.");
    status = ASM_COMMON_STATUS_FAILURE;
  }
  
  ASM_EXIT_POINT
  ASM_LOG_FN_EXIT(status);
  return status;
}
/*===========================================================================*/
/*---------------------------------------------------------------------------*/
/*   ASM Deviceman Handlers                                                  */
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmDevicemanEvent_Open(MCM_MEDIACONN_HANDLE h_media_connection,
                                        MCM_MEDIACONN_HANDLE h_replace_mc,
                                        MCM_MEDIACONN_TYPE mc_type,
                                        SYSTEMLOCATOR_Handle source_locator,
                                        SYSTEMLOCATOR_Handle destination_locator)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
  
  DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_Open");
  ASM_LOG_FN_ENTRY();
  
  ASM_LOG_FN_EXIT(status);
  return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS  AsmDevicemanEvent_Prepare(MCM_MEDIACONN_HANDLE h_media_connection,
												ASM_DEVICEMAN_Activity activity)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
  
	DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_Prepare");
	ASM_LOG_FN_ENTRY();
  
	status = ASM_MPL_Session_Find(h_media_connection, &hSession);
	ASM_JMP_GO(SYSTEM_STATUS_IS_OK(status));

	status = ASM_MPL_Session_Prepare(hSession);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT

	if(status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
	{
		/* at least until every connection has its own session the not found error should not the stuck connection */
		status = ASM_COMMON_STATUS_OK;
	}

	/* Notify completion of action prepare */
	AsmDevicemanEvent_NotifyState(h_media_connection, MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE, activity, status);

	ASM_LOG_FN_EXIT(status);
	return status;
}						
/*---------------------------------------------------------------------------*/					
static SYSTEM_STATUS  AsmDevicemanEvent_Run(MCM_MEDIACONN_HANDLE h_media_connection)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	bool bRunning = false;
  
	DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_Run");
	ASM_LOG_FN_ENTRY();
  
	status = ASM_MPL_Session_Find(h_media_connection, &hSession);
	ASM_JMP_GO(SYSTEM_STATUS_IS_OK(status));

	status = ASMLIB_SESSION_Run(hSession);
	ASM_ERR_OK_GO(status);
	bRunning = true;

	status = ASM_MPL_Session_Run(hSession);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT

	if(status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
	{
		/* at least until every connection has its own session the not found error should not the stuck connection */
		status = ASM_COMMON_STATUS_OK;
	}

	/* Notify completion of action run */
	AsmDevicemanEvent_NotifyState(h_media_connection, MCM_MEDIACONN_ACTIVITY_TYPE_RUN, ASM_DEVICEMAN_UNDEF, status);

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		if(bRunning == true)
		{
			(void)ASMLIB_SESSION_Stop(hSession);
		}
	}

	ASM_LOG_FN_EXIT(status);
	return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS  AsmDevicemanEvent_Stop(MCM_MEDIACONN_HANDLE h_media_connection)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_STATUS_OK;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	
	DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_Stop");
	ASM_LOG_FN_ENTRY();
  
	status = ASM_MPL_Session_Find(h_media_connection, &hSession);
	ASM_JMP_GO(SYSTEM_STATUS_IS_OK(status));

	status = ASM_MPL_Session_Stop(hSession);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	temp_status = ASMLIB_SESSION_Stop(hSession);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = temp_status;
	}

	/* notification should be sent when the asynchronous processing in SFM will be finished */

ASM_EXIT_POINT

	if(status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
	{
		/* at least until every connection has its own session the not found error should not the stuck connection */
		status = ASM_COMMON_STATUS_OK;
		AsmDevicemanEvent_NotifyState(h_media_connection, MCM_MEDIACONN_ACTIVITY_TYPE_STOP, ASM_DEVICEMAN_UNDEF, status);
	}
	else
	{
		if(!SYSTEM_STATUS_IS_OK(status))
		{
			/* Notify completion of action stop if there is an error occured. Otherwise wait for asynchronous completion */
			AsmDevicemanEvent_NotifyState(h_media_connection, MCM_MEDIACONN_ACTIVITY_TYPE_STOP, ASM_DEVICEMAN_UNDEF, status);
		}
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS  AsmDevicemanEvent_Free(MCM_MEDIACONN_HANDLE h_media_connection,
                                         ASM_DEVICEMAN_Activity activity)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
  ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
  
  DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_Free");
  ASM_LOG_FN_ENTRY();

  status = ASM_MPL_Session_Find(h_media_connection, &hSession);
  
  if (SYSTEM_STATUS_IS_OK(status))
  {
	  status = ASM_MPL_Session_Free(hSession);
  }
  else
  {
	  if (status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
	  {
		  ASM_LOG_LOW_REPORT_0("ASM_MPL_Session_Find returns ASM_COMMON_SESSION_STATUS_NOT_FOUND");
	  }
	  else
	  {
		  ASM_LOG_ERROR_1("ASM_MPL_Session_Find returns error 0x%x",status);
	  }
  }

  if (status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
  {
      /* at least until every connection has its own session the not found error should not stuck the connection */
      status = ASM_COMMON_STATUS_OK;
  }

  /* Notify completion of action free */
  AsmDevicemanEvent_NotifyState(h_media_connection, MCM_MEDIACONN_ACTIVITY_TYPE_FREE, activity, status);

  ASM_LOG_FN_EXIT(status);
  return status;
}			
/*---------------------------------------------------------------------------*/							 
static SYSTEM_STATUS AsmDevicemanEvent_Close(MCM_MEDIACONN_HANDLE h_media_connection)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_Close");
	ASM_LOG_FN_ENTRY();
	/* Deliberately now does nothing. Functionality moved to AsmDevicemanEvent_Free */
	ASM_LOG_FN_EXIT(status);
	return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS  AsmDevicemanEvent_RegActivityResponseListener(ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER response_listener)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
  
  DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_RegActivityResponseListener");
  ASM_LOG_FN_ENTRY();

  /* Only one listener is supported currently. That is probably all that is
     needed as only MCM registers for state notifications */
  ASM_LISTENER_LOCK();
  AsmDevicemanEventActivityListener = response_listener;
  ASM_LISTENER_UNLOCK();
  
  ASM_LOG_FN_EXIT(status);
  return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS  AsmDevicemanEvent_UnRegActivityResponseListener(ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER response_listener)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
  
  DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_UnRegActivityResponseListener");
  ASM_LOG_FN_ENTRY();

  /* Only one listener is supported currently. That is probably all that is
     needed as only MCM registers for state notifications */
  ASM_LISTENER_LOCK();
  AsmDevicemanEventActivityListener = NULL;
  ASM_LISTENER_UNLOCK();
  
  ASM_LOG_FN_EXIT(status);
  return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS  AsmDevicemanEvent_RegisterListenerMso(ASM_MSO_LISTENER listener)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
  
  DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_RegisterListenerMso");
  ASM_LOG_FN_ENTRY();
  
  /* Only one listener is supported currently. That is probably all that is
     needed as only MCM registers for state notifications */
  ASM_LISTENER_LOCK();
  AsmDevicemanEventMsoListener = listener;
  ASM_LISTENER_UNLOCK();

  ASM_LOG_FN_EXIT(status);
  return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS  AsmDevicemanEvent_UnRegisterListenerMso(ASM_MSO_LISTENER listener)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
  
  DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_UnRegisterListenerMso");
  ASM_LOG_FN_ENTRY();
  
  /* Only one listener is supported currently. That is probably all that is
     needed as only MCM registers for state notifications */
  ASM_LISTENER_LOCK();
  if(listener == AsmDevicemanEventMsoListener)
  {
	AsmDevicemanEventMsoListener = NULL;	
  }
  ASM_LISTENER_UNLOCK();

  ASM_LOG_FN_EXIT(status);
  return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS  AsmDevicemanEvent_UpdateMediaSelectionObject(MCM_MEDIACONN_HANDLE h_media_connection,
																   SYSTEMOBJECT_HANDLE mso_handle)
{
	SYSTEM_STATUS					status = ASM_COMMON_STATUS_FAILURE;
	SYSTEMOBJECT_TYPE				system_obj_type;
	ASM_COMMON_SESSION_HANDLE		hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	ASMLIB_SESSION_EXCEPTION_TYPE	exceptionState = E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE;

	DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_UpdateMediaSelectionObject");
	ASM_LOG_FN_ENTRY();

	status = SYSTEMOBJECT_GetType(mso_handle, &system_obj_type);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_Find(h_media_connection, &hSession);
	ASM_JMP_GO(SYSTEM_STATUS_IS_OK(status));

	switch (system_obj_type)
	{
	case SYSTEMOBJECT_TYPE_SCI:
	case SYSTEMOBJECT_TYPE_SSI:
	case SYSTEMOBJECT_TYPE_MSSI:

		status = ASM_MPL_Session_ProcessStreamInfo(hSession, mso_handle, &exceptionState);
		ASM_ERR_OK_GO(status);

		/* unlike other object types, in case of an exception, SCI object is updated 
		only after MCM already stopped the connection, so trigger from here exception handling */
		if ( (system_obj_type == SYSTEMOBJECT_TYPE_SCI) &&  
			(exceptionState != E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE) )
		{
			status = ASMLIB_SESSION_ExceptionFound(hSession, exceptionState);
			ASM_ERR_OK_GO(status);
		}
		break;

	default:
		ASM_LOG_WARNING_1("Unsupported SYSTEMOBJECT type %u", system_obj_type);
		break;
	}

  ASM_LOG_LOW_REPORT_1("exceptionState %d", exceptionState);

ASM_EXIT_POINT
	(void) SYSTEMOBJECT_Delete(mso_handle);

	if(status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
	{
		/* at least until every connection has its own session the not found error should not the stuck connection */
		status = ASM_COMMON_STATUS_OK;
	}

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_DEVICEMAN_EVENT_HandleMPLStopped(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_MPL_SESSION sessionData;
	
	DIAG_DECLARE_FUNCTION("ASM_DEVICEMAN_EVENT_HandleMPLStopped");
	ASM_LOG_FN_ENTRY();

	status = ASM_MPL_Session_GetData(hSession, &sessionData);
	ASM_ERR_OK_GO(status);

	AsmDevicemanEvent_NotifyState(sessionData.m_hMediaConnection, 
		MCM_MEDIACONN_ACTIVITY_TYPE_STOP, ASM_DEVICEMAN_UNDEF, status);

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*---------------------------------------------------------------------------*/
static void  AsmDevicemanEvent_NotifyState(MCM_MEDIACONN_HANDLE h_media_connection,
                                           MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                           ASM_DEVICEMAN_Activity activity,
                                           SYSTEM_STATUS status)
{
  DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_NotifyState");

  ASM_LOG_LOW_REPORT_4("h_mc=%u, type=%u, activity=%u status=0x%08x", h_media_connection, activity_type, activity, status);
  ASM_LISTENER_LOCK();
  if (AsmDevicemanEventActivityListener != NULL)
  {
    AsmDevicemanEventActivityListener(h_media_connection,
                                     activity_type,
                                     activity,
                                     status);
  }
  ASM_LISTENER_UNLOCK();
}

static void AsmDevicemanEvent_NotifyMso(ASM_COMMON_SESSION_HANDLE sessionHandle,
					SYSTEMOBJECT_HANDLE mso_handle)
{
	MCM_MEDIACONN_HANDLE h_media_connection;
	SYSTEMOBJECT_TYPE mso_type;
	SYSTEM_STATUS status;

	DIAG_DECLARE_FUNCTION("AsmDevicemanEvent_NotifyMso");

	ASM_LISTENER_LOCK();
	status = SYSTEMOBJECT_GetType(mso_handle, &mso_type);
	ASM_ERR_OK_GO(status);

	ASM_LOG_MIL_3("SessionHandle=0x%x, mso_handle=0x%x, mso_type = 0x%x", sessionHandle, mso_handle, mso_type);

	status = ASM_MPL_Session_FindMediaConnection(sessionHandle, &h_media_connection);
	ASM_LOG_LOW_REPORT_1("Status of FindMediaConnection = 0x%x", status);
	ASM_ERR_OK_GO(status);

	if(AsmDevicemanEventMsoListener != NULL)
	{
		ASM_LOG_LOW_REPORT_4("Calling MCM mso event listener for hMC = 0x%x, mso_type = 0x%x, status = 0x%x, mso_handle = 0x%x", 
							h_media_connection, mso_type, status, mso_handle);
		AsmDevicemanEventMsoListener(h_media_connection,
					    mso_type,
					    status,
					    mso_handle);
	}
ASM_EXIT_POINT
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_LOW_REPORT_1("Deleting the mso_handle = 0x%x", mso_handle);
		status = SYSTEMOBJECT_Delete(mso_handle);
		if(!SYSTEM_STATUS_IS_OK(status))
		{
			ASM_LOG_ERROR_1("SYSTEMOBJECT_Delete returned with status = 0x%x", status);
		}
	}
	ASM_LISTENER_UNLOCK();
}


