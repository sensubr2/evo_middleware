/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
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
#include <stdio.h>
#include <string.h>
#include "stdint.h"
#include "stdbool.h"

/* project include files */
#include "sysinit_api.h"
#include "atm_test_common.h"
#include "atm_test_debug.h"
#include "sbm_stub.h"
#include "sbm.h"
#include "sbm_job.h"
#include "sbm_userbooking.h"
#include "sbm_job_asset_acquisition.h"

ATM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ASSET_ACQUISITION_SESSION_ID 1234U

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*OK stubs*/
SYSTEM_STATUS SBM_USERBOOKING_Init_StubOK(void);

SYSTEM_STATUS SBM_USERBOOKING_Term_StubOK(void);

SYSTEM_STATUS SBM_USERBOOKING_RegisterReadyStateListener_StubOK(uint32_t user_data,
																SBM_USERBOOKING_ReadyStateListener listener,
																SBM_USERBOOKING_LISTENER *reference);

SYSTEM_STATUS SBM_USERBOOKING_UnRegisterReadyStateListener_StubOK(SBM_USERBOOKING_LISTENER reference);

SYSTEM_STATUS SBM_USERBOOKING_CreateClient_StubOK(SBM_USERBOOKING_CLIENT_ORIGIN origin,
												  SBM_USERBOOKING_CLIENT *client);

SYSTEM_STATUS SBM_USERBOOKING_DeleteClient_StubOK(SBM_USERBOOKING_CLIENT client);

SYSTEM_STATUS SBM_USERBOOKING_GetCurrentReadyState_StubOK(SBM_USERBOOKING_READY_STATE *state);

SYSTEM_STATUS SBM_JOB_Init_StubOK(void);

SYSTEM_STATUS SBM_JOB_Term_StubOK(void);

SYSTEM_STATUS SBM_JOB_CreateClient_StubOK(SBM_JOB_ClientHandle *pClientHandle);

SYSTEM_STATUS SBM_JOB_DestroyClient_StubOK(SBM_JOB_ClientHandle pClientHandle);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_InitSession_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
														  SBM_JOB_ClientHandle clientHandle,
														  SBM_JOB_ASSET_ACQUISITION_EVENT_CALLBACK eventCallback,
														  uint32_t userTag);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_TermSession_StubOK(SBM_JOB_ClientHandle clientHandle,
														  SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId);
												   
SYSTEM_STATUS SBM_JOB_AssetAcquisition_Request_StubOK(SBM_JOB_ClientHandle clientHandle,
													  SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
													  uint32_t *upids,
													  uint32_t numberUpids);
											   
SYSTEM_STATUS SBM_JOB_AssetAcquisition_Cancel_StubOK(SBM_JOB_ClientHandle clientHandle,
												     SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
													 uint32_t *upids,
													 uint32_t numberUpids);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_CreateParams_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE *pParamBag);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_DestroyParams_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetIntegerParam_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
														      SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                              uint32_t value);
													   
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetBooleanParam_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
															  SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
															  bool value);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetStringParam_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
															 SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
															 SYSTEMSTRING_Handle value);

/*ERROR stubs*/
SYSTEM_STATUS SBM_USERBOOKING_Init_StubError(void);

SYSTEM_STATUS SBM_USERBOOKING_Term_StubError(void);

SYSTEM_STATUS SBM_USERBOOKING_RegisterReadyStateListener_StubError(uint32_t user_data,
																SBM_USERBOOKING_ReadyStateListener listener,
																SBM_USERBOOKING_LISTENER *reference);

SYSTEM_STATUS SBM_USERBOOKING_UnRegisterReadyStateListener_StubError(SBM_USERBOOKING_LISTENER reference);

SYSTEM_STATUS SBM_USERBOOKING_CreateClient_StubError(SBM_USERBOOKING_CLIENT_ORIGIN origin,
												  SBM_USERBOOKING_CLIENT *client);

SYSTEM_STATUS SBM_USERBOOKING_DeleteClient_StubError(SBM_USERBOOKING_CLIENT client);

SYSTEM_STATUS SBM_USERBOOKING_GetCurrentReadyState_StubError(SBM_USERBOOKING_READY_STATE *state);

SYSTEM_STATUS SBM_JOB_Init_StubError(void);

SYSTEM_STATUS SBM_JOB_Term_StubError(void);

SYSTEM_STATUS SBM_JOB_CreateClient_StubError(SBM_JOB_ClientHandle *pClientHandle);

SYSTEM_STATUS SBM_JOB_DestroyClient_StubError(SBM_JOB_ClientHandle pClientHandle);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_InitSession_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
														  SBM_JOB_ClientHandle clientHandle,
														  SBM_JOB_ASSET_ACQUISITION_EVENT_CALLBACK eventCallback,
														  uint32_t userTag);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_TermSession_StubError(SBM_JOB_ClientHandle clientHandle,
														  SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId);
												   
SYSTEM_STATUS SBM_JOB_AssetAcquisition_Request_StubError(SBM_JOB_ClientHandle clientHandle,
													  SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
													  uint32_t *upids,
													  uint32_t numberUpids);
											   
SYSTEM_STATUS SBM_JOB_AssetAcquisition_Cancel_StubError(SBM_JOB_ClientHandle clientHandle,
												     SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
													 uint32_t *upids,
													 uint32_t numberUpids);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_CreateParams_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE *pParamBag);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_DestroyParams_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetIntegerParam_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
														      SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                              uint32_t value);
													   
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetBooleanParam_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
															  SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
															  bool value);

SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetStringParam_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
															 SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
															 SYSTEMSTRING_Handle value);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*SBM variables*/
static SBM_USERBOOKING_CLIENT UserBookingClient = SBM_USERBOOKING_CLIENT_ILLEGAL;

static SBM_JOB_ASSET_ACQUISITION_EVENT_CALLBACK AssetAcquisitionEventCallback = NULL;

static SBM_USERBOOKING_ReadyStateListener ReadyStateListener = NULL;

static SBM_USERBOOKING_READY_STATE ReadyState = (SBM_USERBOOKING_READY_STATE)0U;

static SBM_JOB_ASSET_ACQUISITION_SESSION_ID AssetAcquisitionSessionID = SBM_JOB_ASSET_ACQUISITION_SESSION_ID_ILLEGAL;

/*register funcs variables*/
SYSTEM_STATUS (*pSBM_USERBOOKING_Init)(void) = SBM_USERBOOKING_Init_StubOK;

SYSTEM_STATUS (*pSBM_USERBOOKING_Term)(void) = SBM_USERBOOKING_Term_StubOK;

SYSTEM_STATUS (*pSBM_USERBOOKING_RegisterReadyStateListener)(uint32_t user_data,
															SBM_USERBOOKING_ReadyStateListener listener,
															SBM_USERBOOKING_LISTENER *reference) = 
															SBM_USERBOOKING_RegisterReadyStateListener_StubOK;

SYSTEM_STATUS (*pSBM_USERBOOKING_UnRegisterReadyStateListener)(SBM_USERBOOKING_LISTENER reference) = 
													SBM_USERBOOKING_UnRegisterReadyStateListener_StubOK;

SYSTEM_STATUS (*pSBM_USERBOOKING_CreateClient)(SBM_USERBOOKING_CLIENT_ORIGIN origin,
											   SBM_USERBOOKING_CLIENT *client) = 
											   SBM_USERBOOKING_CreateClient_StubOK;

SYSTEM_STATUS (*pSBM_USERBOOKING_DeleteClient)(SBM_USERBOOKING_CLIENT client) = SBM_USERBOOKING_DeleteClient_StubOK;

SYSTEM_STATUS (*pSBM_USERBOOKING_GetCurrentReadyState)(SBM_USERBOOKING_READY_STATE *state) =
													   SBM_USERBOOKING_GetCurrentReadyState_StubOK;

SYSTEM_STATUS (*pSBM_JOB_Init)(void) = SBM_JOB_Init_StubOK;

SYSTEM_STATUS (*pSBM_JOB_Term)(void) = SBM_JOB_Term_StubOK;

SYSTEM_STATUS (*pSBM_JOB_CreateClient)(SBM_JOB_ClientHandle *pClientHandle) = SBM_JOB_CreateClient_StubOK;

SYSTEM_STATUS (*pSBM_JOB_DestroyClient)(SBM_JOB_ClientHandle pClientHandle) = SBM_JOB_DestroyClient_StubOK;

SYSTEM_STATUS (*pSBM_JOB_AssetAcquisition_InitSession)(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                   SBM_JOB_ClientHandle clientHandle,
                                                   SBM_JOB_ASSET_ACQUISITION_EVENT_CALLBACK eventCallback,
                                                   uint32_t userTag) = SBM_JOB_AssetAcquisition_InitSession_StubOK;

SYSTEM_STATUS (*pSBM_JOB_AssetAcquisition_TermSession)(SBM_JOB_ClientHandle clientHandle,
                                                   SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId) =
												   SBM_JOB_AssetAcquisition_TermSession_StubOK;
												   
SYSTEM_STATUS (*pSBM_JOB_AssetAcquisition_Request)(SBM_JOB_ClientHandle clientHandle,
                                               SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
                                               uint32_t *upids,
                                               uint32_t numberUpids) = SBM_JOB_AssetAcquisition_Request_StubOK;
											   
SYSTEM_STATUS (*pSBM_JOB_AssetAcquisition_Cancel)(SBM_JOB_ClientHandle clientHandle,
                                              SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
                                              uint32_t *upids,
                                              uint32_t numberUpids) = SBM_JOB_AssetAcquisition_Cancel_StubOK;

SYSTEM_STATUS (*pSBM_JOB_AssetAcquisition_CreateParams)(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE *pParamBag) = 
													    SBM_JOB_AssetAcquisition_CreateParams_StubOK;

SYSTEM_STATUS (*pSBM_JOB_AssetAcquisition_DestroyParams)(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag) = 
														 SBM_JOB_AssetAcquisition_DestroyParams_StubOK;

SYSTEM_STATUS (*pSBM_JOB_AssetAcquisition_SetIntegerParam)(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
														   SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                           uint32_t value) = 
													       SBM_JOB_AssetAcquisition_SetIntegerParam_StubOK;
													   
SYSTEM_STATUS (*pSBM_JOB_AssetAcquisition_SetBooleanParam)(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
														   SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
													       bool value) = 
														   SBM_JOB_AssetAcquisition_SetBooleanParam_StubOK;

SYSTEM_STATUS (*pSBM_JOB_AssetAcquisition_SetStringParam)(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
														  SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
														  SYSTEMSTRING_Handle value) = 
													      SBM_JOB_AssetAcquisition_SetStringParam_StubOK;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*****************************************************************************/
/***********************		Stub functions	 ***********************/
/*****************************************************************************/

/****************SBM***************/
SYSTEM_STATUS SBM_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle component_handle)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SBM_RunLevelRequest)
    SYSTEM_STATUS status;
    SBM_JOB_ASSET_ACQUISITION_EVENT_DATA event_data;

    switch(newstate)
    {
        case SYSINIT_RunLevelRequestInitialise:
            ATM_TEST_LOG_REPORT_0("SBM stub in INIT state.");
            status = SYSINIT_API_NotifyRunLevelChanged(component_handle, SYSINIT_API_RunLevelNotificationInitialised);
            break;

        case SYSINIT_RunLevelRequestPrepare:
            ATM_TEST_LOG_REPORT_0("SBM stub in PREPARE state.");
            status = SYSINIT_API_NotifyRunLevelChanged(component_handle, SYSINIT_API_RunLevelNotificationPrepared);
            break;

        case SYSINIT_RunLevelRequestActive:
            ATM_TEST_LOG_REPORT_0("SBM stub in ACTIVE state.");
            status = SYSINIT_API_NotifyRunLevelChanged(component_handle, SYSINIT_API_RunLevelNotificationActive);
            break;

        case SYSINIT_RunLevelRequestPVR:
            ATM_TEST_LOG_REPORT_0("SBM stub in PVR state.");

            /*call cb that we're in PVR state*/
            if(ReadyStateListener != NULL)
            {
                ATM_TEST_LOG_REPORT_0("SBM stub in PVR state. Call CB -> in PVR state");
                ReadyState |= SBM_USERBOOKING_READY_STATE_PVR;
                ReadyStateListener(0U, ReadyState);
            }
            else
            {
                ATM_TEST_LOG_ERROR_0("ReadyStateListener not registered");
            }

            /*sleep 3 seconds*/
            ATM_TEST_Time_Delay(0, 500);
            status = SYSINIT_API_NotifyRunLevelChanged(component_handle, SYSINIT_API_RunLevelNotificationPVR);
            break;

        case SYSINIT_RunLevelRequestLowPower:
            ATM_TEST_LOG_REPORT_0("SBM stub in Lowpower state.");

            /*sleep 3 seconds*/
            ATM_TEST_Time_Delay(0, 500);
            status = SYSINIT_API_NotifyRunLevelChanged(component_handle, SYSINIT_API_RunLevelNotificationLowPower);
            break;

        default:
            break;
    }
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_Init(void)
{
	return pSBM_USERBOOKING_Init();
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_Term(void)
{
	return pSBM_USERBOOKING_Term();
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_RegisterReadyStateListener(uint32_t user_data,
													     SBM_USERBOOKING_ReadyStateListener listener,
								                         SBM_USERBOOKING_LISTENER *reference)
{
	return pSBM_USERBOOKING_RegisterReadyStateListener(user_data, listener, reference);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_UnRegisterReadyStateListener(SBM_USERBOOKING_LISTENER reference)
{
	return pSBM_USERBOOKING_UnRegisterReadyStateListener(reference);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_CreateClient(SBM_USERBOOKING_CLIENT_ORIGIN origin,
										   SBM_USERBOOKING_CLIENT *client)
{
	return pSBM_USERBOOKING_CreateClient(origin, client);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_DeleteClient(SBM_USERBOOKING_CLIENT client)
{
	return pSBM_USERBOOKING_DeleteClient(client);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_GetCurrentReadyState(SBM_USERBOOKING_READY_STATE *state)
{
	return pSBM_USERBOOKING_GetCurrentReadyState(state);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_Init(void)
{
	return pSBM_JOB_Init();
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_Term(void)
{
	return pSBM_JOB_Term();
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_CreateClient(SBM_JOB_ClientHandle *pClientHandle)
{
	return pSBM_JOB_CreateClient(pClientHandle);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_DestroyClient(SBM_JOB_ClientHandle pClientHandle)
{
	return pSBM_JOB_DestroyClient(pClientHandle);
}

/****************SBM_JOB_AssetAcquisition***************/
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_CreateParams(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE *pParamBag)
{
	return pSBM_JOB_AssetAcquisition_CreateParams(pParamBag);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_DestroyParams(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE pParamBag)
{
	return pSBM_JOB_AssetAcquisition_DestroyParams(pParamBag);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetIntegerParam(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                       SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                       uint32_t value)
{
	return pSBM_JOB_AssetAcquisition_SetIntegerParam(paramBag, paramId, value);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetBooleanParam(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                       SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                       bool value)
{
	return pSBM_JOB_AssetAcquisition_SetBooleanParam(paramBag, paramId, value);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetStringParam(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                      SYSTEMSTRING_Handle value)
{
	return pSBM_JOB_AssetAcquisition_SetStringParam(paramBag, paramId, value);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_InitSession(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                   SBM_JOB_ClientHandle clientHandle,
                                                   SBM_JOB_ASSET_ACQUISITION_EVENT_CALLBACK eventCallback,
                                                   uint32_t userTag)
{
	return pSBM_JOB_AssetAcquisition_InitSession(paramBag, clientHandle, eventCallback, userTag);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_Request(SBM_JOB_ClientHandle clientHandle,
                                               SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
                                               uint32_t *upids,
                                               uint32_t numberUpids)
{
	pSBM_JOB_AssetAcquisition_Request(clientHandle, sessionId, upids, numberUpids);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_Cancel(SBM_JOB_ClientHandle clientHandle,
                                              SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
                                              uint32_t *upids,
                                              uint32_t numberUpids)
{
	pSBM_JOB_AssetAcquisition_Cancel(clientHandle, sessionId, upids, numberUpids);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_TermSession(SBM_JOB_ClientHandle clientHandle,
                                                   SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId)
{
	pSBM_JOB_AssetAcquisition_TermSession(clientHandle, sessionId);
}


/*****************************************************************************/
/***********************		Register functions 	   ***********************/
/*****************************************************************************/
void SBM_STUB_register_ResetStub(void)
{
	// UserBookingClient = SBM_USERBOOKING_CLIENT_ILLEGAL;
	// AssetAcquisitionEventCallback = NULL;
	// ReadyStateListener = NULL;
	// ReadyState = (SBM_USERBOOKING_READY_STATE)0U;
	// AssetAcquisitionSessionID = SBM_JOB_ASSET_ACQUISITION_SESSION_ID_ILLEGAL;

	pSBM_USERBOOKING_Init = SBM_USERBOOKING_Init_StubOK;
	pSBM_USERBOOKING_Term = SBM_USERBOOKING_Term_StubOK;
	pSBM_USERBOOKING_RegisterReadyStateListener = SBM_USERBOOKING_RegisterReadyStateListener_StubOK;
	pSBM_USERBOOKING_UnRegisterReadyStateListener = SBM_USERBOOKING_UnRegisterReadyStateListener_StubOK;
	pSBM_USERBOOKING_CreateClient = SBM_USERBOOKING_CreateClient_StubOK;
	pSBM_USERBOOKING_DeleteClient = SBM_USERBOOKING_DeleteClient_StubOK;
	pSBM_USERBOOKING_GetCurrentReadyState = SBM_USERBOOKING_GetCurrentReadyState_StubOK;
	pSBM_JOB_Init = SBM_JOB_Init_StubOK;
	pSBM_JOB_Term = SBM_JOB_Term_StubOK;
	pSBM_JOB_CreateClient = SBM_JOB_CreateClient_StubOK;
	pSBM_JOB_DestroyClient = SBM_JOB_DestroyClient_StubOK;
	pSBM_JOB_AssetAcquisition_InitSession = SBM_JOB_AssetAcquisition_InitSession_StubOK;
	pSBM_JOB_AssetAcquisition_TermSession =	SBM_JOB_AssetAcquisition_TermSession_StubOK;
	pSBM_JOB_AssetAcquisition_Request = SBM_JOB_AssetAcquisition_Request_StubOK;
	pSBM_JOB_AssetAcquisition_Cancel = SBM_JOB_AssetAcquisition_Cancel_StubOK;
	pSBM_JOB_AssetAcquisition_CreateParams = SBM_JOB_AssetAcquisition_CreateParams_StubOK;
	pSBM_JOB_AssetAcquisition_DestroyParams = SBM_JOB_AssetAcquisition_DestroyParams_StubOK;
	pSBM_JOB_AssetAcquisition_SetIntegerParam = SBM_JOB_AssetAcquisition_SetIntegerParam_StubOK;
	pSBM_JOB_AssetAcquisition_SetBooleanParam = SBM_JOB_AssetAcquisition_SetBooleanParam_StubOK;
	pSBM_JOB_AssetAcquisition_SetStringParam = SBM_JOB_AssetAcquisition_SetStringParam_StubOK;
}

/*SBM_USERBOOKING */
void SBM_STUB_register_SBM_USERBOOKING_Init(SBM_USERBOOKING_Init_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_USERBOOKING_Init_Stub_OK:
		pSBM_USERBOOKING_Init = SBM_USERBOOKING_Init_StubOK;
		break;
	case SBM_USERBOOKING_Init_Stub_Error:
		pSBM_USERBOOKING_Init = SBM_USERBOOKING_Init_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_USERBOOKING_Term(SBM_USERBOOKING_Term_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_USERBOOKING_Term_Stub_OK:
		pSBM_USERBOOKING_Term = SBM_USERBOOKING_Term_StubOK;
		break;
	case SBM_USERBOOKING_Term_Stub_Error:
		pSBM_USERBOOKING_Term = SBM_USERBOOKING_Term_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_USERBOOKING_CreateClient(SBM_USERBOOKING_CreateClient_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_USERBOOKING_CreateClient_Stub_OK:
		pSBM_USERBOOKING_CreateClient = SBM_USERBOOKING_CreateClient_StubOK;
		break;
	case SBM_USERBOOKING_CreateClient_Stub_Error:
		pSBM_USERBOOKING_CreateClient = SBM_USERBOOKING_CreateClient_StubError;
		break;
	default:
		break;
	}
}
/*---------------------------------------------------------------------------*/

void SBM_STUB_register_SBM_USERBOOKING_DeleteClient(SBM_USERBOOKING_DeleteClient_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_USERBOOKING_DeleteClient_Stub_OK:
		pSBM_USERBOOKING_DeleteClient = SBM_USERBOOKING_DeleteClient_StubOK;
		break;
	case SBM_USERBOOKING_DeleteClient_Stub_Error:
		pSBM_USERBOOKING_DeleteClient = SBM_USERBOOKING_DeleteClient_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_USERBOOKING_GetCurrentReadyState(SBM_USERBOOKING_GetCurrentReadyState_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_USERBOOKING_GetCurrentReadyState_Stub_OK:
		pSBM_USERBOOKING_GetCurrentReadyState = SBM_USERBOOKING_GetCurrentReadyState_StubOK;
		break;
	case SBM_USERBOOKING_GetCurrentReadyState_Stub_Error:
		pSBM_USERBOOKING_GetCurrentReadyState = SBM_USERBOOKING_GetCurrentReadyState_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_USERBOOKING_RegisterReadyStateListener(SBM_USERBOOKING_RegisterReadyStateListener_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_USERBOOKING_RegisterReadyStateListener_Stub_OK:
		pSBM_USERBOOKING_RegisterReadyStateListener = SBM_USERBOOKING_RegisterReadyStateListener_StubOK;
		break;
	case SBM_USERBOOKING_RegisterReadyStateListener_Stub_Error:
		pSBM_USERBOOKING_RegisterReadyStateListener = SBM_USERBOOKING_RegisterReadyStateListener_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_Init(SBM_JOB_Init_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_Init_Stub_OK:
		pSBM_JOB_Init = SBM_JOB_Init_StubOK;
		break;
	case SBM_JOB_Init_Stub_Error:
		pSBM_JOB_Init = SBM_JOB_Init_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_Term(SBM_JOB_Term_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_Term_Stub_OK:
		pSBM_JOB_Term = SBM_JOB_Term_StubOK;
		break;
	case SBM_JOB_Term_Stub_Error:
		pSBM_JOB_Term = SBM_JOB_Term_StubError;
		break;
	default:
		break;
	}
}
/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_CreateClient(SBM_JOB_CreateClient_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_CreateClient_Stub_OK:
		pSBM_JOB_CreateClient = SBM_JOB_CreateClient_StubOK;
		break;
	case SBM_JOB_CreateClient_Stub_Error:
		pSBM_JOB_CreateClient = SBM_JOB_CreateClient_StubError;
		break;
	default:
		break;
	}
}
/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_DestroyClient(SBM_JOB_DestroyClient_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_DestroyClient_Stub_OK:
		pSBM_JOB_DestroyClient = SBM_JOB_DestroyClient_StubOK;
		break;
	case SBM_JOB_DestroyClient_Stub_Error:
		pSBM_JOB_DestroyClient = SBM_JOB_DestroyClient_StubError;
		break;
	default:
		break;
	}
}
/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_AssetAcquisition_InitSession(SBM_JOB_AssetAcquisition_InitSession_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_AssetAcquisition_InitSession_Stub_OK:
		pSBM_JOB_AssetAcquisition_InitSession = SBM_JOB_AssetAcquisition_InitSession_StubOK;
		break;
	case SBM_JOB_AssetAcquisition_InitSession_Stub_Error:
		pSBM_JOB_AssetAcquisition_InitSession = SBM_JOB_AssetAcquisition_InitSession_StubError;
		break;
	default:
		break;
	}
}

void SBM_STUB_register_SBM_JOB_AssetAcquisition_TermSession(SBM_JOB_AssetAcquisition_TermSession_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_AssetAcquisition_TermSession_Stub_OK:
		pSBM_JOB_AssetAcquisition_TermSession = SBM_JOB_AssetAcquisition_TermSession_StubOK;
		break;
	case SBM_JOB_AssetAcquisition_TermSession_Stub_Error:
		pSBM_JOB_AssetAcquisition_TermSession = SBM_JOB_AssetAcquisition_TermSession_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/											  
void SBM_STUB_register_SBM_JOB_AssetAcquisition_Request(SBM_JOB_AssetAcquisition_Request_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_AssetAcquisition_Request_Stub_OK:
		pSBM_JOB_AssetAcquisition_Request = SBM_JOB_AssetAcquisition_Request_StubOK;
		break;
	case SBM_JOB_AssetAcquisition_Request_Stub_Error:
		pSBM_JOB_AssetAcquisition_Request = SBM_JOB_AssetAcquisition_Request_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_AssetAcquisition_Cancel(SBM_JOB_AssetAcquisition_Cancel_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_AssetAcquisition_Cancel_Stub_OK:
		pSBM_JOB_AssetAcquisition_Cancel = SBM_JOB_AssetAcquisition_Cancel_StubOK;
		break;
	case SBM_JOB_AssetAcquisition_Cancel_Stub_Error:
		pSBM_JOB_AssetAcquisition_Cancel = SBM_JOB_AssetAcquisition_Cancel_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_AssetAcquisition_CreateParams(SBM_JOB_AssetAcquisition_CreateParams_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_AssetAcquisition_CreateParams_Stub_OK:
		pSBM_JOB_AssetAcquisition_CreateParams = SBM_JOB_AssetAcquisition_CreateParams_StubOK;
		break;
	case SBM_JOB_AssetAcquisition_CreateParams_Stub_Error:
		pSBM_JOB_AssetAcquisition_CreateParams = SBM_JOB_AssetAcquisition_CreateParams_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_AssetAcquisition_DestroyParams(SBM_JOB_AssetAcquisition_DestroyParams_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_AssetAcquisition_DestroyParams_Stub_OK:
		pSBM_JOB_AssetAcquisition_DestroyParams = SBM_JOB_AssetAcquisition_DestroyParams_StubOK;
		break;
	case SBM_JOB_AssetAcquisition_DestroyParams_Stub_Error:
		pSBM_JOB_AssetAcquisition_DestroyParams = SBM_JOB_AssetAcquisition_DestroyParams_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_AssetAcquisition_SetIntegerParam(SBM_JOB_AssetAcquisition_SetIntegerParam_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_AssetAcquisition_SetIntegerParam_Stub_OK:
		pSBM_JOB_AssetAcquisition_SetIntegerParam = SBM_JOB_AssetAcquisition_SetIntegerParam_StubOK;
		break;
	case SBM_JOB_AssetAcquisition_SetIntegerParam_Stub_Error:
		pSBM_JOB_AssetAcquisition_SetIntegerParam = SBM_JOB_AssetAcquisition_SetIntegerParam_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_AssetAcquisition_SetBooleanParam(SBM_JOB_AssetAcquisition_SetBooleanParam_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_AssetAcquisition_SetBooleanParam_Stub_OK:
		pSBM_JOB_AssetAcquisition_SetBooleanParam = SBM_JOB_AssetAcquisition_SetBooleanParam_StubOK;
		break;
	case SBM_JOB_AssetAcquisition_SetBooleanParam_Stub_Error:
		pSBM_JOB_AssetAcquisition_SetBooleanParam = SBM_JOB_AssetAcquisition_SetBooleanParam_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
void SBM_STUB_register_SBM_JOB_AssetAcquisition_SetStringParam(SBM_JOB_AssetAcquisition_SetStringParam_Stub stub_to_use)
{
	switch(stub_to_use)
	{
	case SBM_JOB_AssetAcquisition_SetStringParam_Stub_OK:
		pSBM_JOB_AssetAcquisition_SetStringParam = SBM_JOB_AssetAcquisition_SetStringParam_StubOK;
		break;
	case SBM_JOB_AssetAcquisition_SetStringParam_Stub_Error:
		pSBM_JOB_AssetAcquisition_SetStringParam = SBM_JOB_AssetAcquisition_SetStringParam_StubError;
		break;
	default:
		break;
	}
}

/*---------------------------------------------------------------------------*/
/*Error stub functions*/
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_Init_StubOK(void)
{
	return SBM_USERBOOKING_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_Term_StubOK(void)
{
	ReadyState = (SBM_USERBOOKING_READY_STATE)0U;
	return SBM_USERBOOKING_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_RegisterReadyStateListener_StubOK(uint32_t user_data,
													     SBM_USERBOOKING_ReadyStateListener listener,
								                         SBM_USERBOOKING_LISTENER *reference)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SBM_USERBOOKING_RegisterReadyStateListener)
	
	ReadyStateListener = listener;
		
	return SBM_USERBOOKING_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_UnRegisterReadyStateListener_StubOK(SBM_USERBOOKING_LISTENER reference)
{
	ReadyStateListener = NULL;
	return SBM_USERBOOKING_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_CreateClient_StubOK(SBM_USERBOOKING_CLIENT_ORIGIN origin,
										   SBM_USERBOOKING_CLIENT *client)
{
	UserBookingClient = 1U;
	*client = UserBookingClient;
	return SBM_USERBOOKING_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_DeleteClient_StubOK(SBM_USERBOOKING_CLIENT client)
{
	/* Because Unregister is not called by ATM (SBM goes down before ATM)
	   implementing unregister functionality at delete client (which is called) */
	ReadyStateListener = NULL;
	UserBookingClient = SBM_USERBOOKING_CLIENT_ILLEGAL;
	return SBM_USERBOOKING_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_GetCurrentReadyState_StubOK(SBM_USERBOOKING_READY_STATE *state)
{
	*state = ReadyState;
	return SBM_USERBOOKING_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_Init_StubOK(void)
{
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_Term_StubOK(void)
{
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_CreateClient_StubOK(SBM_JOB_ClientHandle *pClientHandle)
{
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_DestroyClient_StubOK(SBM_JOB_ClientHandle pClientHandle)
{
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_CreateParams_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE *pParamBag)
{
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_DestroyParams_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE pParamBag)
{
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetIntegerParam_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                       SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                       uint32_t value)
{
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetBooleanParam_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                       SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                       bool value)
{
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetStringParam_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                      SYSTEMSTRING_Handle value)
{
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_InitSession_StubOK(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                   SBM_JOB_ClientHandle clientHandle,
                                                   SBM_JOB_ASSET_ACQUISITION_EVENT_CALLBACK eventCallback,
                                                   uint32_t userTag)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SBM_JOB_AssetAcquisition_InitSession)
	SBM_JOB_ASSET_ACQUISITION_EVENT_DATA event_data;
	
	AssetAcquisitionEventCallback = eventCallback;
	
	/*call cb that asset acquisition is enabled*/
	ATM_TEST_LOG_REPORT_0("Call CB ->asset Acquisition is INITED");
	AssetAcquisitionSessionID = ASSET_ACQUISITION_SESSION_ID;
	event_data.init.sessionId = AssetAcquisitionSessionID;
	event_data.init.status = SBM_JOB_STATUS_OK;
	AssetAcquisitionEventCallback(SBM_JOB_ASSET_ACQUISITION_EVENT_INIT_SESSION, &event_data, 0U);

	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_Request_StubOK(SBM_JOB_ClientHandle clientHandle,
                                               SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
                                               uint32_t *upids,
                                               uint32_t numberUpids)
{
	int i;
	SBM_JOB_ASSET_ACQUISITION_EVENT_DATA event_data;

	for (i=0; i<numberUpids; i++)
	{
		event_data.booked.upid = upids[i];
		event_data.booked.bookingJobId = 1234U; /*dummy*/
		event_data.booked.sessionId = sessionId;
		
		AssetAcquisitionEventCallback(SBM_JOB_ASSET_ACQUISITION_EVENT_DOWNLOADED, &event_data, 0);
	}
		
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_Cancel_StubOK(SBM_JOB_ClientHandle clientHandle,
                                              SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
                                              uint32_t *upids,
                                              uint32_t numberUpids)
{
	int i;
	SBM_JOB_ASSET_ACQUISITION_EVENT_DATA event_data;
	
	for (i=0; i<numberUpids; i++)
	{
		event_data.cancelled.upid = upids[i];
		event_data.cancelled.bookingJobId = 1234U; /*dummy*/
		event_data.cancelled.sessionId = sessionId;
		event_data.cancelled.status = SBM_JOB_ASSET_ACQUISITION_CANCEL_STATUS_FAILURE;
		
		AssetAcquisitionEventCallback(SBM_JOB_ASSET_ACQUISITION_EVENT_CANCELLED, &event_data, 0);
	}
	return SBM_JOB_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_TermSession_StubOK(SBM_JOB_ClientHandle clientHandle,
                                                   SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SBM_JOB_AssetAcquisition_InitSession)
	SBM_JOB_ASSET_ACQUISITION_EVENT_DATA event_data;

	/*call cb that asset acquisition is disabled*/
	ATM_TEST_LOG_REPORT_0("Call CB ->asset Acquisition is Terminated");
	event_data.init.sessionId = AssetAcquisitionSessionID;
	AssetAcquisitionEventCallback(SBM_JOB_ASSET_ACQUISITION_EVENT_TERM_SESSION, &event_data, 0U);

	AssetAcquisitionSessionID = SBM_JOB_ASSET_ACQUISITION_SESSION_ID_ILLEGAL;
	return SBM_JOB_STATUS_OK;
}
/*---------------------------------------------------------------------------*/
/*Error stub functions*/
/*Note: there can be be other error statuses other than  SBM_JOB_STATUS_FAILURE (e.g. SBM_JOB_STATUS_INVALID_HANDLE or SBM_JOB_STATUS_INVALID_PARAM)
however, since the aTM code only checks whether SYSTEM_STATUS_IS_OK(status)), the stub will alwys return this status*/
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_Init_StubError(void)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_Term_StubError(void)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_RegisterReadyStateListener_StubError(uint32_t user_data,
													     SBM_USERBOOKING_ReadyStateListener listener,
								                         SBM_USERBOOKING_LISTENER *reference)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_UnRegisterReadyStateListener_StubError(SBM_USERBOOKING_LISTENER reference)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_CreateClient_StubError(SBM_USERBOOKING_CLIENT_ORIGIN origin,
										   SBM_USERBOOKING_CLIENT *client)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_DeleteClient_StubError(SBM_USERBOOKING_CLIENT client)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_USERBOOKING_GetCurrentReadyState_StubError(SBM_USERBOOKING_READY_STATE *state)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_Init_StubError(void)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_Term_StubError(void)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_CreateClient_StubError(SBM_JOB_ClientHandle *pClientHandle)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_DestroyClient_StubError(SBM_JOB_ClientHandle pClientHandle)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_CreateParams_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE *pParamBag)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_DestroyParams_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE pParamBag)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetIntegerParam_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                       SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                       uint32_t value)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(SBM_JOB_AssetAcquisition_SetIntegerParam_StubError)
	static int counter = 1;
	static int count_to_fail = 1;
	static int end_of_group = 1;
		
	ATM_TEST_LOG_REPORT_2("SetIntegerParam, counter:[%d], count_to_fail:[%d]", counter, count_to_fail);
		
	if (counter == count_to_fail)
	{
		counter++;
		/*A(i) = [(i-1)*(i+2)]/2*/
		end_of_group++;
		count_to_fail = ((end_of_group-1)*(end_of_group+2))/2;
		return SBM_JOB_STATUS_FAILURE;
	}
	else
	{
		counter++;
		return SBM_JOB_STATUS_OK;
	}
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetBooleanParam_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                       SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                       bool value)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_SetStringParam_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID paramId,
                                                      SYSTEMSTRING_Handle value)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_InitSession_StubError(SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE paramBag,
                                                   SBM_JOB_ClientHandle clientHandle,
                                                   SBM_JOB_ASSET_ACQUISITION_EVENT_CALLBACK eventCallback,
                                                   uint32_t userTag)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_Request_StubError(SBM_JOB_ClientHandle clientHandle,
                                               SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
                                               uint32_t *upids,
                                               uint32_t numberUpids)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_Cancel_StubError(SBM_JOB_ClientHandle clientHandle,
                                              SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId,
                                              uint32_t *upids,
                                              uint32_t numberUpids)
{
	return SBM_JOB_STATUS_FAILURE;
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS SBM_JOB_AssetAcquisition_TermSession_StubError(SBM_JOB_ClientHandle clientHandle,
                                                   SBM_JOB_ASSET_ACQUISITION_SESSION_ID sessionId)
{
	return SBM_JOB_STATUS_FAILURE;
}
