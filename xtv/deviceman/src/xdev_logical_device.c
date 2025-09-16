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
#include "xdebug_ng.h"


/* project include files */
#include "deviceman_common.h"
#include "xdev_logical_device.h"
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
#include "xdev_LD_exp_disk.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XDEV)

/* Set as XTRUE if the DriveLetter is used already. Should accessed in the locked section */
XBOOL DriveLetters[XDEVMAN_MAX_LETTERS];
XUSHORT NextDriveLetter;

XDEVMAN_NeedChangeNotifyFunc XDevNeedChangeNotify;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XDEVMAN_LOGICAL_DEVICE_GetState(XDEVMAN_LOGICAL_DEVICE* pLDevice,
												XUSHORT* pState);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XSTATUS XDEVMAN_LOGICAL_DEVICE_Init(XDEVMAN_StateChangeNotifyFunc pFunc,
									XDEVMAN_NeedChangeNotifyFunc pNeedFunc)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_Init)
	XSTATUS status = X_OK;
	int i =0;

	if(status == X_OK)
	{
		/*Currently A: is reserved for internal disk */
		DriveLetters[0] = XTRUE;
		NextDriveLetter = XDEVMAN_START_LETTER;
		for(i=XDEVMAN_START_LETTER; i<XDEVMAN_MAX_LETTERS; i++)
		{
			DriveLetters[i]=XFALSE;
		}
	}
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	if(status == X_OK)
	{
		status = XDEVMAN_EXPANSION_DISK_Init(pFunc, DriveLetters, &NextDriveLetter);
	}
#endif
	if(status == X_OK)
	{
		XDevNeedChangeNotify = pNeedFunc;
	}

	return status;
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_Term(void)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_Init)
	XSTATUS status = X_OK;

	XDevNeedChangeNotify = XNULL;

#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	status = XDEVMAN_EXPANSION_DISK_Term();
#endif

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "XDEVMAN_EXPANSION_DISK_Term failed with status = %d", status);
	}

	return status;
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_InitDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_InitDevice)
	int k = 0;

	if(pLDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	pLDevice->bStopped = XTRUE;
	pLDevice->nCapabilitiesFlags = 0U;
	for(k=0; k<XDEVMAN_MAX_USERS; k++)
	{
		pLDevice->pDeviceNeed[k] = XDEVMAN_DEVICE_NEED_UNDEF;
		pLDevice->bNeedChangeRequested[k] = XFALSE;
	}

	switch(pLDevice->deviceType)
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
		return XDEVMAN_EXPANSION_DISK_InitDevice(pLDevice);
#endif
	default:
		XDEBUG_ASSERT_ZERO("Unknown device type!");
		return XDEVMAN_ERR_NOT_SUPPORTED;
	}
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_StartDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice,
										   XDEV_DISCOVERY_LOGICAL_DEVICE* pDLDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_StartDevice)

	if(pLDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	switch(pLDevice->deviceType)
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
		pLDevice->bStopped = XFALSE;		
		return XDEVMAN_EXPANSION_DISK_StartDevice(pLDevice, pDLDevice);
#endif
	default:
		XDEBUG_ASSERT_ZERO("Unknown device type!");
		return XDEVMAN_ERR_NOT_SUPPORTED;
	}
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_StopDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice,
										  XBOOL bExtracted)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_StopDevice)
	XSTATUS status = X_OK;

	if(pLDevice==XNULL)
	{
		status = XDEVMAN_ERR_INVALID_PARAM;
		return status;
	}

	switch(pLDevice->deviceType)
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
		status = XDEVMAN_EXPANSION_DISK_StopDevice(pLDevice, bExtracted);
		if(status == XDEVMAN_ERR_NOT_FOUND)
		{
			/* we do not want leave the physical device in an unknown state 
			due to a logical device error, the state machine is not found*/
			pLDevice->bStopped = XTRUE;
			return status;
		}
		else if(status != X_OK)
		{
			/* we do not want leave the physical device in an unknown state 
			due to a logical device error*/
			pLDevice->bStopped = XTRUE;
			/*Try to free a state machine if it exists*/
			return XDEVMAN_EXPANSION_DISK_TermDevice(pLDevice);		
		}
		return X_OK;
#endif
	default:
		XDEBUG_ASSERT_ZERO("Unknown device type!");
		return XDEVMAN_ERR_NOT_SUPPORTED;
	}
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_TermDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_TermDevice)

	if(pLDevice==XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	switch(pLDevice->deviceType)
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
		return XDEVMAN_EXPANSION_DISK_TermDevice(pLDevice);
#endif
	default:
		XDEBUG_ASSERT_ZERO("Unknown device type!");
		return XDEVMAN_ERR_NOT_SUPPORTED;
	}
}


XSTATUS XDEVMAN_LOGICAL_DEVICE_ReceiveMessage(_in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_ReceiveMessage)
	XSTATUS status = X_OK;

	if((msg==XNULL) || (msg->msg_class != E_XDEVMAN_MESSAGE_CLASS_LOGICAL_DEVICE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	if((msg->type >= XDEVMAN_LOGICAL_DEVICE_MESSAGE_COMMON_START) &&
		(msg->type <= XDEVMAN_LOGICAL_DEVICE_MESSAGE_COMMON_END))
	{

	}
	else if((msg->type >= XDEVMAN_LOGICAL_DEVICE_MESSAGE_EXP_DISK_START) &&
		(msg->type <= XDEVMAN_LOGICAL_DEVICE_MESSAGE_EXP_DISK_END))
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
		status = XDEVMAN_EXPANSION_DISK_ReceiveMessage(msg);
#endif
	}
	else
	{
		XDEBUG_ERROR_1(0u, "Unknown message type received, type = %d",msg->type);
		status = XDEVMAN_ERR_NOT_SUPPORTED;
	}

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	return status;
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_SetDeviceNeed(XDEVMAN_LOGICAL_DEVICE* pLDevice,
											 XUSHORT nUserIndex,
											 XDEVMAN_DEVICE_NEED deviceNeed)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_SetDeviceNeed)
	XSTATUS status = X_OK;
	XDEVMAN_DEVICE_NEED oldNeed = XDEVMAN_DEVICE_NEED_UNDEF;

	if((nUserIndex >= XDEVMAN_MAX_USERS) || (pLDevice == XNULL) ||
		(deviceNeed>=XDEVMAN_DEVICE_NEED_LAST))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	
	if(deviceNeed == XDEVMAN_DEVICE_NEED_EXCLUSIVE)
	{
		/* in the next phase before exclusive access should check if the device
		is not shared for other device users */
		XDEBUG_ASSERT_ZERO("Exclusive access is not supported for Phase 1!!!");
		status = XDEVMAN_ERR_NOT_SUPPORTED;
	}

	if(status == X_OK)
	{
		oldNeed = pLDevice->pDeviceNeed[nUserIndex];
		
		pLDevice->pDeviceNeed[nUserIndex]=deviceNeed;
		pLDevice->bNeedChangeRequested[nUserIndex]=XTRUE;

		XDevNeedChangeNotify(pLDevice, (XUSHORT)oldNeed, (XUSHORT)deviceNeed);
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_GetDeviceNeed(XDEVMAN_LOGICAL_DEVICE* pLDevice, 
											 XUSHORT nUserIndex, 
											 XDEVMAN_DEVICE_NEED* pDeviceNeed)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_GetDeviceNeed)
	XSTATUS status = X_OK;

	if((nUserIndex >= XDEVMAN_MAX_USERS) || (pLDevice == XNULL) ||
		(pDeviceNeed==XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	
	if(status == X_OK)
	{
		*pDeviceNeed = pLDevice->pDeviceNeed[nUserIndex];
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}


XSTATUS XDEVMAN_LOGICAL_DEVICE_CheckDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice, 
										   XDEVMAN_STATE_TYPE state,
										   XDEVMAN_POWER_STATE powerState)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_CheckDevice)
	XSTATUS status = X_OK;

	if((pLDevice==XNULL) || (state>=XDEVMAN_STATE_TYPE_LAST))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	switch(state)
	{
	case XDEVMAN_STATE_TYPE_POWER:
		break;
	case XDEVMAN_STATE_TYPE_NEED:
		break;
	case XDEVMAN_STATE_TYPE_ACTIVATION:
		break;
	default:
		XDEBUG_ASSERT_ZERO("Unknown state type!");
		status = XDEVMAN_ERR_NOT_SUPPORTED;
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE* pLDevice, 
											 XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_GetDeviceInfo)
	XDEVMAN_EXCLUSIVE_STATE currentExclusiveState = E_XDEVMAN_EXCLUSIVE_FREE;
	XUSHORT currentActivationState = 0;
	int i =0;
	XSTATUS status = X_OK;

	if((pLDevice==XNULL) || (pDeviceInfo == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	pDeviceInfo->deviceType = pLDevice->deviceType;
	pDeviceInfo->nCapabilitiesFlags = pLDevice->nCapabilitiesFlags;
	pDeviceInfo->nLastErrorStatus = pLDevice->nLastErrorStatus;

	for(i=0;i<XDEVMAN_MAX_USERS;i++)
	{
		if(pLDevice->pDeviceNeed[i]==XDEVMAN_DEVICE_NEED_EXCLUSIVE)
		{
			currentExclusiveState = E_XDEVMAN_EXCLUSIVE_BUSY;
			/* the next state is to avoid warning at compilation without
				XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK define */
			if(currentExclusiveState == E_XDEVMAN_EXCLUSIVE_BUSY)
			{
			break;
		}
	}
	}

	status = XDEVMAN_LOGICAL_DEVICE_GetState(pLDevice,&currentActivationState);
	
	if(status == X_OK)
	{
		switch(pLDevice->deviceType)
		{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
		case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
		case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
			pDeviceInfo->DeviceStates.DiskStates.ExclusiveState = currentExclusiveState;
			pDeviceInfo->DeviceStates.DiskStates.ActivationState = 
				(XDEVMAN_DISK_ACTIVATION_STATE)currentActivationState;
			status = XDEVMAN_EXPANSION_DISK_GetDeviceInfo(pLDevice, pDeviceInfo);
			break;
#endif
		default:
			status = XDEVMAN_ERR_NOT_SUPPORTED;
		}
	}

	return status;
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_IsEqual(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, 
									   XDEVMAN_LOGICAL_DEVICE* pLDevice, 
									   XBOOL *pbEqual)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_IsEqual)
	XSTATUS status = X_OK;

	if((pInfo==XNULL) || (pLDevice == XNULL) || (pbEqual == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	switch(pLDevice->deviceType)
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
		status = XDEVMAN_EXPANSION_DISK_IsEqual(pInfo, pLDevice, pbEqual);
		break;
#endif
	default:
		status = XDEVMAN_ERR_INVALID_PARAM;
	}

	return status;
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_IsReadyForUser(XUSHORT nUserIndex, 
											  XDEVMAN_LOGICAL_DEVICE* pLDevice, 
											  XBOOL* pIsReady)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_IsReadyForUser)
	XUSHORT currentActivationState = 0;
	int i =0;
	XSTATUS status = X_OK;


	if((pLDevice==XNULL) || (pIsReady == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*pIsReady = XFALSE;

	if(pLDevice->nLastErrorStatus != X_OK)
	{
		return X_OK;
	}

	for(i=0;i<XDEVMAN_MAX_USERS;i++)
	{
		if((pLDevice->pDeviceNeed[i]==XDEVMAN_DEVICE_NEED_EXCLUSIVE) && (i!=nUserIndex))
		{
			/* exclusively used by anoter user - not ready for this user */
			return X_OK;
		}
	}

	status = XDEVMAN_LOGICAL_DEVICE_GetState(pLDevice,&currentActivationState);
	
	if(status == X_OK)
	{
		switch(pLDevice->deviceType)
		{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
		case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
		case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
			if((XDEVMAN_DISK_ACTIVATION_STATE)currentActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
			{
				*pIsReady = XTRUE;
			}
			break;
#endif
		default:
			status = XDEVMAN_ERR_NOT_SUPPORTED;
			break;
		}
	}

	return status;
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_RunProcess(XDEVMAN_LOGICAL_DEVICE* pLDevice, 
										  XDEVMAN_PROCESS_INFO* pProcessInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_RunProcess)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if((pLDevice==XNULL) || (pProcessInfo == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	if(pProcessInfo->type == E_XDEVMAN_PROCESS_TYPE_FORMAT)
	{
		
		XDEVMAN_Lock(&lock_status, &status);
	
		switch(pLDevice->deviceType)
		{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
		case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
		case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
				{
					status = XDEVMAN_EXPANSION_DISK_Format(pLDevice,
															&(pProcessInfo->data.formatData));
				}	
					break;
#endif
				default:
					status = XDEVMAN_ERR_NOT_SUPPORTED;
					break;
		}
	}
	else if(pProcessInfo->type == E_XDEVMAN_PROCESS_TYPE_DISK_SUSPEND)
	{
		switch(pLDevice->deviceType)
		{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
			case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
			case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
				status = XDEVMAN_WaitForClientsToSuspendDeviceAccess(
									pLDevice->hLDevice,E_XDEVMAN_ACTIVITY_TYPE_DISK_SUSPENDED);
			break;
#endif
		default:
			status = XDEVMAN_ERR_NOT_SUPPORTED;
			break;
		}
	}
	else if(pProcessInfo->type == E_XDEVMAN_PROCESS_TYPE_RELEASE_DISK)
	{
		switch(pLDevice->deviceType)
		{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
			case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
			case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
				status = XDEVMAN_WaitForClientsToSuspendDeviceAccess(
									pLDevice->hLDevice,E_XDEVMAN_ACTIVITY_TYPE_RELEASE_DISK);
			break;
#endif
		default:
			status = XDEVMAN_ERR_NOT_SUPPORTED;
			break;
		}
	}
	else
	{
		status = XDEVMAN_ERR_NOT_SUPPORTED;
	}

	if ( lock_status == XSTATUS_OK)
	{
		XDEVMAN_Unlock(&lock_status);
	}
	
	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_LOGICAL_DEVICE_IsFinalState(XDEVMAN_LOGICAL_DEVICE* pLDevice,
											XBOOL* pIsFinalState)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_LOGICAL_DEVICE_IsFinalState)
	XSTATUS status = X_OK;

	if((pLDevice==XNULL) || (pIsFinalState == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	switch(pLDevice->deviceType)
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
		status = XDEVMAN_EXPANSION_DISK_IsFinalState(pLDevice, pIsFinalState); 
		break;
#endif
	default:
		XDEBUG_ASSERT_ZERO("Unknown device type!");
		status = XDEVMAN_ERR_NOT_SUPPORTED;
		break;
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

/*---------------------------------------------------------------------------*/
/*------------------ private functions --------------------------------------*/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_LOGICAL_DEVICE_GetState(XDEVMAN_LOGICAL_DEVICE* pLDevice,
												XUSHORT* pState)
{
	if(pLDevice==XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	switch(pLDevice->deviceType)
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL:
	case E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION:
		return XDEVMAN_EXPANSION_DISK_GetState(pLDevice, pState);
#endif
	default:
		return XDEVMAN_ERR_NOT_SUPPORTED;
	}
}

