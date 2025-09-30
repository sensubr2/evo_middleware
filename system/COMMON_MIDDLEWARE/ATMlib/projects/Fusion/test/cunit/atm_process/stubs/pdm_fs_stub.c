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
#include "nds/xstd.h"

/* project include files */
#include "Basic.h"
#include <CUnit.h>
#include "atm_test_debug.h"
#include "pdm_fs.h"
#include "pdm_fs_stub.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ILLEGAL_HANDLE		0

/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
SYSTEM_STATUS PDM_FS_Init_StubOK(void);
SYSTEM_STATUS PDM_FS_Term_StubOK(void);
SYSTEM_STATUS PDM_FS_RegisterStateListener_StubOK(const uint8_t *partition, 
											    PDM_FS_Notify_Callback listener, 
												PDM_FS_NotifyHandle *handle);
SYSTEM_STATUS PDM_FS_UnregisterStateListener_StubOK(PDM_FS_NotifyHandle handle);
SYSTEM_STATUS PDM_FS_SetForcedRequest_StubOK(PDM_FS_NotifyHandle handle, bool requested);
SYSTEM_STATUS PDM_FS_GetCurrentState_StubOK(const uint8_t *partition, PDM_FS_State *state);
SYSTEM_STATUS PDM_FS_AcknowledgeStateChange_StubOK(PDM_FS_NotifyHandle handle, PDM_FS_State state);

SYSTEM_STATUS PDM_FS_Init_StubError(void);
SYSTEM_STATUS PDM_FS_Term_StubError(void);
SYSTEM_STATUS PDM_FS_RegisterStateListener_StubError(const uint8_t *partition, 
													PDM_FS_Notify_Callback listener, 
													PDM_FS_NotifyHandle *handle);
SYSTEM_STATUS PDM_FS_UnregisterStateListener_StubError(PDM_FS_NotifyHandle handle);
SYSTEM_STATUS PDM_FS_SetForcedRequest_StubError(PDM_FS_NotifyHandle handle, bool requested);	
SYSTEM_STATUS PDM_FS_GetCurrentState_StubError(const uint8_t *partition, PDM_FS_State *state);
SYSTEM_STATUS PDM_FS_AcknowledgeStateChange_StubError(PDM_FS_NotifyHandle handle, PDM_FS_State state);
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static PDM_FS_State current_state = PDM_FS_StateActive;
static PDM_FS_Notify_Callback state_listener = NULL;

SYSTEM_STATUS (*pPDM_FS_Init) (void) = PDM_FS_Init_StubOK;
SYSTEM_STATUS (*pPDM_FS_Term) (void) = PDM_FS_Term_StubOK;

SYSTEM_STATUS (*pPDM_FS_RegisterStateListener) (const uint8_t *partition, 
											    PDM_FS_Notify_Callback listener, 
												PDM_FS_NotifyHandle *handle) = PDM_FS_RegisterStateListener_StubOK;
SYSTEM_STATUS (*pPDM_FS_UnregisterStateListener) (PDM_FS_NotifyHandle handle) = PDM_FS_UnregisterStateListener_StubOK;
SYSTEM_STATUS (*pPDM_FS_SetForcedRequest) (PDM_FS_NotifyHandle handle, bool requested) = PDM_FS_SetForcedRequest_StubOK;
SYSTEM_STATUS (*pPDM_FS_GetCurrentState) (const uint8_t *partition, PDM_FS_State *state) = PDM_FS_GetCurrentState_StubOK;
SYSTEM_STATUS (*pPDM_FS_AcknowledgeStateChange) (PDM_FS_NotifyHandle handle, PDM_FS_State state) = PDM_FS_AcknowledgeStateChange_StubOK;
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS PDM_FS_Init(void)
{
	return pPDM_FS_Init();
}

/*===========================================================================*/
SYSTEM_STATUS PDM_FS_Term(void)
{
	return pPDM_FS_Term();
}

/*===========================================================================*/
SYSTEM_STATUS PDM_FS_GetMountPoint( const uint8_t *partition, uint8_t *mountPoint, size_t bufferSize )
{
	mountPoint[0] = '\0';
	return(PDM_FS_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS PDM_FS_RegisterStateListener( const uint8_t *partition, 
											PDM_FS_Notify_Callback listener, 
											PDM_FS_NotifyHandle *handle )
{
	return pPDM_FS_RegisterStateListener(partition, listener, handle);
}

/*===========================================================================*/
SYSTEM_STATUS PDM_FS_UnregisterStateListener( PDM_FS_NotifyHandle handle )
{
	/*this function always releases state listener, regardless to whether it returnns an error*/
	state_listener = NULL;
	return pPDM_FS_UnregisterStateListener(handle);
}

/*===========================================================================*/
SYSTEM_STATUS PDM_FS_SetForcedRequest(PDM_FS_NotifyHandle handle, bool requested)
{
	return pPDM_FS_SetForcedRequest(handle, requested);
}

/*===========================================================================*/
SYSTEM_STATUS PDM_FS_GetDirtyFlag(bool *isDirty)
{
	*isDirty = false;
	return(PDM_FS_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS PDM_FS_GetPrimaryDevice(SYSTEMCOMMON_DEVICE_HANDLE *devHandle)
{
	*devHandle = 1234U;
	return(PDM_FS_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS PDM_FS_DevGetUID(SYSTEMCOMMON_DEVICE_HANDLE devHandle, PDM_FS_UID *uid)
{
	return(PDM_FS_STATUS_OK);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_DevGetMountPoint(SYSTEMCOMMON_DEVICE_HANDLE devHandle, 
									  const uint8_t *partition, 
									  uint8_t *mountPoint, 
									  size_t bufferSize )
{
	mountPoint[0] = '\0';
	return(PDM_FS_STATUS_OK);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_GetCurrentState( const uint8_t *partition, PDM_FS_State *state)
{
	return pPDM_FS_GetCurrentState(partition, state);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_AcknowledgeStateChange(PDM_FS_NotifyHandle handle, PDM_FS_State state)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PDM_FS_AcknowledgeStateChange)
	
	ATM_TEST_LOG_REPORT_1("called with state %d", state);
	
	return pPDM_FS_AcknowledgeStateChange(handle, state);
}
/*===========================================================================*/
void TEST_STUB_PDM_FS_SetCurrentState(PDM_FS_State new_state)
{
	if (current_state!=new_state) 
	{
		current_state=new_state;
		if (state_listener!=NULL) 
		{
			state_listener(0,current_state);
		}
	}
	
}
/*===========================================================================*/
void PDM_FS_STUB_ResetStub(void)
{
	pPDM_FS_Init = PDM_FS_Init_StubOK;
	pPDM_FS_Term = PDM_FS_Term_StubOK;
	pPDM_FS_RegisterStateListener = PDM_FS_RegisterStateListener_StubOK;
	pPDM_FS_UnregisterStateListener = PDM_FS_UnregisterStateListener_StubOK;
	pPDM_FS_SetForcedRequest = PDM_FS_SetForcedRequest_StubOK;
	pPDM_FS_GetCurrentState = PDM_FS_GetCurrentState_StubOK;
	pPDM_FS_AcknowledgeStateChange = PDM_FS_AcknowledgeStateChange_StubOK;
}
/*===========================================================================*/
void PDM_FS_STUB_register_PDM_FS_Init(PDM_FS_Init_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PDM_FS_Init_Stub_OK:
			pPDM_FS_Init = PDM_FS_Init_StubOK;
			break;
		case PDM_FS_Init_Stub_Error:
			pPDM_FS_Init = PDM_FS_Init_StubError;
			break;
		default:
			break;
	}
}
/*===========================================================================*/
void PDM_FS_STUB_register_PDM_FS_Term(PDM_FS_Term_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PDM_FS_Term_Stub_OK:
			pPDM_FS_Term = PDM_FS_Init_StubOK;
			break;
		case PDM_FS_Term_Stub_Error:
			pPDM_FS_Term = PDM_FS_Init_StubError;
			break;
		default:
			break;
	}
}
/*===========================================================================*/
void PDM_FS_STUB_register_PDM_FS_RegisterStateListener(PDM_FS_RegisterStateListener_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PDM_FS_RegisterStateListener_Stub_OK:
			pPDM_FS_RegisterStateListener = PDM_FS_RegisterStateListener_StubOK;
			break;
		case PDM_FS_RegisterStateListener_Stub_Error:
			pPDM_FS_RegisterStateListener = PDM_FS_RegisterStateListener_StubError;
			break;
		default:
			break;
	}

}
/*===========================================================================*/
void PDM_FS_STUB_register_PDM_FS_UnregisterStateListener(PDM_FS_UnregisterStateListener_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PDM_FS_UnregisterStateListener_Stub_OK:
			pPDM_FS_UnregisterStateListener = PDM_FS_UnregisterStateListener_StubOK;
			break;
		case PDM_FS_UnregisterStateListener_Stub_Error:
			pPDM_FS_UnregisterStateListener = PDM_FS_UnregisterStateListener_StubError;
			break;
		default:
			break;
	}
}
/*===========================================================================*/
void PDM_FS_STUB_register_PDM_FS_SetForcedRequest(PDM_FS_SetForcedRequest_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PDM_FS_SetForcedRequest_Stub_OK:
			pPDM_FS_SetForcedRequest = PDM_FS_SetForcedRequest_StubOK;
			break;
		case PDM_FS_SetForcedRequest_Stub_Error:
			pPDM_FS_SetForcedRequest = PDM_FS_SetForcedRequest_StubError;
			break;
		default:
			break;
	}
}
/*===========================================================================*/
void PDM_FS_STUB_register_PDM_FS_GetCurrentState(PDM_FS_GetCurrentState_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PDM_FS_GetCurrentState_Stub_OK:
			pPDM_FS_GetCurrentState = PDM_FS_GetCurrentState_StubOK;
			break;
		case PDM_FS_GetCurrentState_Stub_Error:
			pPDM_FS_GetCurrentState = PDM_FS_GetCurrentState_StubError;
			break;
		default:
			break;
	}
}
/*===========================================================================*/
void PDM_FS_STUB_register_PDM_FS_AcknowledgeStateChange(PDM_FS_AcknowledgeStateChange_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PDM_FS_AcknowledgeStateChange_Stub_OK:
			pPDM_FS_AcknowledgeStateChange = PDM_FS_AcknowledgeStateChange_StubOK;
			break;
		case PDM_FS_AcknowledgeStateChange_Stub_Error:
			pPDM_FS_AcknowledgeStateChange = PDM_FS_AcknowledgeStateChange_StubError;
			break;
		default:
			break;
	}
}
/*===========================================================================*/

/*===========================================================================*/
SYSTEM_STATUS PDM_FS_Init_StubOK(void)
{
	return PDM_FS_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_Term_StubOK(void)
{
	return PDM_FS_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_RegisterStateListener_StubOK(const uint8_t *partition, 
											    PDM_FS_Notify_Callback listener, 
												PDM_FS_NotifyHandle *handle)
{
	*handle = (PDM_FS_NotifyHandle)(1);
	state_listener = listener;
	return(PDM_FS_STATUS_OK);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_UnregisterStateListener_StubOK(PDM_FS_NotifyHandle handle)
{
	return(PDM_FS_STATUS_OK);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_SetForcedRequest_StubOK(PDM_FS_NotifyHandle handle, bool requested)
{
	return(PDM_FS_STATUS_OK);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_GetCurrentState_StubOK( const uint8_t *partition, PDM_FS_State *state)
{
	*state=current_state;
	return(PDM_FS_STATUS_OK);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_AcknowledgeStateChange_StubOK(PDM_FS_NotifyHandle handle, PDM_FS_State state)
{
	return(PDM_FS_STATUS_OK);
}


/*===========================================================================*/
SYSTEM_STATUS PDM_FS_Init_StubError(void)
{
	return(PDM_FS_STATUS_FAILURE);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_Term_StubError(void)
{
	return(PDM_FS_STATUS_FAILURE);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_RegisterStateListener_StubError(const uint8_t *partition, 
											    PDM_FS_Notify_Callback listener, 
												PDM_FS_NotifyHandle *handle)
{
	return(PDM_FS_STATUS_FAILURE);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_UnregisterStateListener_StubError(PDM_FS_NotifyHandle handle)
{
	return(PDM_FS_STATUS_FAILURE);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_SetForcedRequest_StubError(PDM_FS_NotifyHandle handle, bool requested)
{
	return(PDM_FS_STATUS_FAILURE);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_GetCurrentState_StubError( const uint8_t *partition, PDM_FS_State *state)
{
	return(PDM_FS_STATUS_FAILURE);
}
/*===========================================================================*/
SYSTEM_STATUS PDM_FS_AcknowledgeStateChange_StubError(PDM_FS_NotifyHandle handle, PDM_FS_State state)
{
	return(PDM_FS_STATUS_FAILURE);
}