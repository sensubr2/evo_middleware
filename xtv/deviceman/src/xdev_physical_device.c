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
#include <stdio.h>
#include <string.h>
#include "xdebug_ng.h"

/* project include files */
#include "deviceman_common.h"
#include "xdev_physical_device.h"
#include "xdev_logical_device.h"
#include "xdev_factory.h"
#include "fsm.h"
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
#include "xdev_PD_mass_storage.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum E_PHYSICAL_DEVICE_INP_
{
	E_PHYSICAL_DEVICE_INP_NULL,
	E_PHYSICAL_DEVICE_INP_START,
	E_PHYSICAL_DEVICE_INP_STARTED,
	E_PHYSICAL_DEVICE_INP_START_LD,
	E_PHYSICAL_DEVICE_INP_STARTED_LD,
	E_PHYSICAL_DEVICE_INP_STOP,
	E_PHYSICAL_DEVICE_INP_STOPPED_LD,
	E_PHYSICAL_DEVICE_INP_STOPPED,
	E_PHYSICAL_DEVICE_INP_TERM,
	E_PHYSICAL_DEVICE_INP_ERROR,
	E_PHYSICAL_DEVICE_INP_CHECK,

	E_PHYSICAL_DEVICE_INP_LAST			

}E_PHYSICAL_DEVICE_INP;

/* Possible state machine states */
typedef enum E_PHYSICAL_DEVICE_INT_ST_
{
	E_PHYSICAL_DEVICE_INT_ST_NULL,
	E_PHYSICAL_DEVICE_INT_ST_STARTING,
	E_PHYSICAL_DEVICE_INT_ST_STARTING_LD,
	E_PHYSICAL_DEVICE_INT_ST_RUNNING,
	E_PHYSICAL_DEVICE_INT_ST_STOPPING_LD,
	E_PHYSICAL_DEVICE_INT_ST_STOPPING,
	E_PHYSICAL_DEVICE_INT_ST_STOPPED,

	E_PHYSICAL_DEVICE_INT_ST_LAST
}E_PHYSICAL_DEVICE_INT_ST;

/* Activation entry*/
typedef struct PDEVICE_INFO_
{
	XDEVMAN_PHYSICAL_DEVICE* pPDevice;
	XHANDLE       			fsm;
	XBOOL					bExtracted;
	XDEVMAN_STATE_TYPE		eState;
}PDEVICE_INFO;

#define XDEV_PDEVICE_INFO info.l[0]

#define XDEV_PDEVICE_FSM_INPUT info.s[2]

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XDEV)

static PDEVICE_INFO PDeviceInfos[XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES];
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XDEVMAN_PHYSICAL_DEVICE_AssignStateMachine(XDEVMAN_PHYSICAL_DEVICE* pPDevice);

PRVFUNC XSTATUS XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(_in_ PDEVICE_INFO *pInfo,
	_in_ E_PHYSICAL_DEVICE_INP fsm_input, _in_ XBOOL is_async);

PRVFUNC XSTATUS XDEVMAN_PHYSICAL_DEVICE_FindEntry(XDEVMAN_PHYSICAL_DEVICE* pPDevice,
	PDEVICE_INFO** ppInfo);

PRVFUNC XSTATUS XDEVMAN_PHYSICAL_DEVICE_SetDevicePower(XDEVMAN_PHYSICAL_DEVICE* pPDevice, 
	XDEVMAN_POWER_STATE state);



PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnStart(_in_out_ PDEVICE_INFO* pInfo);

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnStartLD(_in_out_ PDEVICE_INFO* pInfo);

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnRun(_in_out_ PDEVICE_INFO* pInfo);

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnStop(_in_out_ PDEVICE_INFO* pInfo);

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnStopLD(_in_out_ PDEVICE_INFO* pInfo);

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnStopped(_in_out_ PDEVICE_INFO* pInfo);

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnTerm(_in_out_ PDEVICE_INFO* pInfo);

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_CheckRunning(_in_out_ PDEVICE_INFO* pInfo);

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_CheckStarting(_in_out_ PDEVICE_INFO* pInfo);

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_CheckStartingLD(_in_out_ PDEVICE_INFO* pInfo);

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_CheckStoppingLD(_in_out_ PDEVICE_INFO* pInfo);

/*****************************************************************************\
  \State machine transitions
\*****************************************************************************/

static FSM_ENTRY PDeviceEntries[] = {

	
    E(  E_PHYSICAL_DEVICE_INT_ST_NULL,					/* state */
        E_PHYSICAL_DEVICE_INP_START,               		/* input */
		E_PHYSICAL_DEVICE_INT_ST_STARTING,				/* new state */
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStart),	/* action */

    E(  E_PHYSICAL_DEVICE_INT_ST_NULL,					/* state */
        E_PHYSICAL_DEVICE_INP_STOP,               		/* input */
		E_PHYSICAL_DEVICE_INT_ST_NULL,					/* new state */
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnTerm),	/* action */

    E(  E_PHYSICAL_DEVICE_INT_ST_STARTING,			   		
        E_PHYSICAL_DEVICE_INP_STARTED,               		
		E_PHYSICAL_DEVICE_INT_ST_STARTING_LD,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStartLD),								

    E(  E_PHYSICAL_DEVICE_INT_ST_STARTING,			   		
        E_PHYSICAL_DEVICE_INP_ERROR,               		
		E_PHYSICAL_DEVICE_INT_ST_NULL,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnTerm),								

    E(  E_PHYSICAL_DEVICE_INT_ST_STARTING_LD,			   		
        E_PHYSICAL_DEVICE_INP_STARTED_LD,               		
		E_PHYSICAL_DEVICE_INT_ST_RUNNING,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnRun),								

    E(  E_PHYSICAL_DEVICE_INT_ST_STARTING_LD,			   		
        E_PHYSICAL_DEVICE_INP_ERROR,               		
		E_PHYSICAL_DEVICE_INT_ST_RUNNING,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnRun),								

    E(  E_PHYSICAL_DEVICE_INT_ST_STARTING,			   		
       	E_PHYSICAL_DEVICE_INP_STOP,
		E_PHYSICAL_DEVICE_INT_ST_STOPPING,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStop),								

		/* if there was power off at previous start LD , 
		then the devices were not started yet */
	E(  E_PHYSICAL_DEVICE_INT_ST_STARTING_LD,			   		
        E_PHYSICAL_DEVICE_INP_STARTED,               		
		E_PHYSICAL_DEVICE_INT_ST_STARTING_LD,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStartLD),								

	E(  E_PHYSICAL_DEVICE_INT_ST_STARTING_LD,			   		
        E_PHYSICAL_DEVICE_INP_STOP,               		
		E_PHYSICAL_DEVICE_INT_ST_STOPPING_LD,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStopLD),								

	E(  E_PHYSICAL_DEVICE_INT_ST_RUNNING,			   		
        E_PHYSICAL_DEVICE_INP_START_LD,               		
		E_PHYSICAL_DEVICE_INT_ST_STARTING_LD,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStartLD),								

    E(  E_PHYSICAL_DEVICE_INT_ST_RUNNING,			   				
        E_PHYSICAL_DEVICE_INP_STOP,                			
		E_PHYSICAL_DEVICE_INT_ST_STOPPING_LD,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStopLD),		

    E(  E_PHYSICAL_DEVICE_INT_ST_STOPPING_LD,    				
        E_PHYSICAL_DEVICE_INP_STOPPED_LD,                 			
		E_PHYSICAL_DEVICE_INT_ST_STOPPING,							
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStop),				

    E(  E_PHYSICAL_DEVICE_INT_ST_STOPPING_LD,    				
        E_PHYSICAL_DEVICE_INP_ERROR,                 			
		E_PHYSICAL_DEVICE_INT_ST_STOPPING,							
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStop),				

	E(  E_PHYSICAL_DEVICE_INT_ST_STOPPING,    				
        E_PHYSICAL_DEVICE_INP_STOPPED,                 			
		E_PHYSICAL_DEVICE_INT_ST_STOPPED,							
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStopped),				

	E(  E_PHYSICAL_DEVICE_INT_ST_STOPPING,    				
        E_PHYSICAL_DEVICE_INP_ERROR,                 			
		E_PHYSICAL_DEVICE_INT_ST_STOPPED,							
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnStopped),				

    E(  FSM_ALL_STATES,			   		
        E_PHYSICAL_DEVICE_INP_TERM,               		
		E_PHYSICAL_DEVICE_INT_ST_NULL,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_OnTerm),								

	E(  E_PHYSICAL_DEVICE_INT_ST_RUNNING,			   		
        E_PHYSICAL_DEVICE_INP_CHECK,               		
		E_PHYSICAL_DEVICE_INT_ST_RUNNING,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_CheckRunning),								

	E(  E_PHYSICAL_DEVICE_INT_ST_STARTING,			   		
       	E_PHYSICAL_DEVICE_INP_CHECK,
		E_PHYSICAL_DEVICE_INT_ST_STARTING,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_CheckStarting),								

	E(  E_PHYSICAL_DEVICE_INT_ST_STARTING_LD,			   		
        E_PHYSICAL_DEVICE_INP_CHECK,               		
		E_PHYSICAL_DEVICE_INT_ST_STARTING_LD,					
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_CheckStartingLD),								

    E(  E_PHYSICAL_DEVICE_INT_ST_STOPPING_LD,    				
        E_PHYSICAL_DEVICE_INP_CHECK,                 			
		E_PHYSICAL_DEVICE_INT_ST_STOPPING_LD,							
        (FSM_ACTION)XDEVMAN_PHYSICAL_DEVICE_CheckStoppingLD)			
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XSTATUS XDEVMAN_PHYSICAL_DEVICE_Init(XDEVMAN_PowerChangeNotifyFunc pFunc)
{
	int i = 0;
  	FSM_INIT	init; /* FSM initialization structure */

  	memset(PDeviceInfos, 0, sizeof(PDEVICE_INFO) * XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES);

	for (i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++) 
	{
  		/* create an associated finite state machine per item */
		if(PDeviceInfos[i].fsm!=0)
			{
			 FSM_Term(PDeviceInfos[i].fsm);
			 PDeviceInfos[i].fsm =0;
			}
  		memset( &init, 0, sizeof(FSM_INIT));

  		init.num_entries  = XELEMENTS(PDeviceEntries);
  		init.entries      = PDeviceEntries;
  		init.data		  = (void *)(&(PDeviceInfos[i]));
  		strncpy((char *)init.name, "", 20);

		PDeviceInfos[i].pPDevice = XNULL;

		PDeviceInfos[i].fsm = FSM_Init(&init);
		PDeviceInfos[i].bExtracted = XFALSE;
		PDeviceInfos[i].eState = XDEVMAN_STATE_TYPE_UNDEF;
	}

	/* set here the Notify function to all devices */
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	XDEVMAN_MASS_STORAGE_SetPowerNotifyFunc(pFunc);
#endif

	return X_OK;
}

XSTATUS XDEVMAN_PHYSICAL_DEVICE_Term(void)
{
	int i = 0;

	for (i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++)
	{
		FSM_Term(PDeviceInfos[i].fsm);
	}

	return X_OK;
}

XSTATUS XDEVMAN_PHYSICAL_DEVICE_ReceiveMessage(_in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_ReceiveMessage)
	XSTATUS status = X_OK;

	if((msg==XNULL) || (msg->msg_class != E_XDEVMAN_MESSAGE_CLASS_PHYSICAL_DEVICE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	switch(msg->type)
	{
	case XDEVMAN_PHYSICAL_DEVICE_MESSAGE_FSM:
		status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput((PDEVICE_INFO*)(msg->XDEV_PDEVICE_INFO), 
			(E_PHYSICAL_DEVICE_INP)(msg->XDEV_PDEVICE_FSM_INPUT), XFALSE);
		break;
	default:
		XDEBUG_ERROR_1(0u, "Unknown message type received, type = %d",msg->type);
		status = XDEVMAN_ERR_NOT_SUPPORTED;
	}

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	return status;
}

XSTATUS XDEVMAN_PHYSICAL_DEVICE_InitDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_InitDevice)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if(pPDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		pPDevice->powerState = E_XDEVMAN_POWER_STATE_UNDEF;
		status = XDEVMAN_PHYSICAL_DEVICE_AssignStateMachine(pPDevice);
	}

	if(status == X_OK)
	{
		switch(pPDevice->deviceType)
		{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
		case E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC:
			status = XDEVMAN_MASS_STORAGE_InitDevice(pPDevice);
			break;
#endif
		default:
			XDEBUG_ASSERT_ZERO("Unknown device type!");
			status = XDEVMAN_ERR_NOT_SUPPORTED;
			break;
		}
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_PHYSICAL_DEVICE_StartDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_StartDevice)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	PDEVICE_INFO* pInfo = XNULL;

	if(pPDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	
	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		status = XDEVMAN_PHYSICAL_DEVICE_FindEntry(pPDevice, &pInfo);
	}

	if(status == X_OK)
	{
		status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
			E_PHYSICAL_DEVICE_INP_START, XTRUE);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_PHYSICAL_DEVICE_StopDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice,
										   XBOOL bExtracted)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_StopDevice)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	PDEVICE_INFO* pInfo = XNULL;

	if(pPDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	
	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		status = XDEVMAN_PHYSICAL_DEVICE_FindEntry(pPDevice, &pInfo);
	}

	if(status == X_OK)
	{
		pInfo->bExtracted = bExtracted;
		status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
			E_PHYSICAL_DEVICE_INP_STOP, XTRUE);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_PHYSICAL_DEVICE_TermDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_TermDevice)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	PDEVICE_INFO* pInfo = XNULL;

	if(pPDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	
	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		status = XDEVMAN_PHYSICAL_DEVICE_FindEntry(pPDevice, &pInfo);
	}

	if(status == X_OK)
	{
		status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
			E_PHYSICAL_DEVICE_INP_TERM, XTRUE);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_PHYSICAL_DEVICE_CheckDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice, 
											XDEVMAN_STATE_TYPE state)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_CheckDevice)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	PDEVICE_INFO* pInfo = XNULL;

	if(pPDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		status = XDEVMAN_PHYSICAL_DEVICE_FindEntry(pPDevice, &pInfo);
	}

	if(status == X_OK)
	{
		pInfo->eState = state;
		/* We do not want that the pInfo->eState will be changed while the input 
		is handled asynchronously, so send synchronous input */
		status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
			E_PHYSICAL_DEVICE_INP_CHECK, XFALSE); 
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_PHYSICAL_DEVICE_GetDeviceInfo(XDEVMAN_PHYSICAL_DEVICE* pPDevice, 
											  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_GetDeviceInfo)

	if((pPDevice == XNULL) || (pDeviceInfo == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	pDeviceInfo->isPrepareDisconnection = pPDevice->isPrepareDisconnection;

	switch(pPDevice->deviceType)
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
	case E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC:
		pDeviceInfo->DeviceStates.DiskStates.PowerState = pPDevice->powerState;
		return X_OK;
#endif
	default:
		XDEBUG_ASSERT_ZERO("Unknown device type!");
		return XDEVMAN_ERR_NOT_SUPPORTED;
	}
}

XSTATUS XDEVMAN_PHYSICAL_DEVICE_DeviceIsReady(XDEVMAN_PHYSICAL_DEVICE* pPDevice, 
											  XBOOL* pIsReady)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_GetDeviceInfo)

	if((pPDevice == XNULL) || (pIsReady == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	if(pPDevice->powerState == E_XDEVMAN_POWER_STATE_ON)
	{
		*pIsReady = XTRUE;
	}
	else
	{
		*pIsReady = XFALSE;
	}
	return X_OK;
}

/*---------------------------------------------------------------------------*/
/*------------- state transition functions ----------------------------------*/
/*---------------------------------------------------------------------------*/

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnStart(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_OnStart)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
		XDEBUG_LOW_REPORT_1(0u,"posting E_PHYSICAL_DEVICE_INP_STARTED hPDevice:%d", pInfo->pPDevice->hPDevice);
		status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
			E_PHYSICAL_DEVICE_INP_STARTED,XTRUE);

#else
		if(status == X_OK)
		{
			status = XDEVMAN_PHYSICAL_DEVICE_SetDevicePower(pInfo->pPDevice, 
				E_XDEVMAN_POWER_STATE_ON);
		}
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "status = %d",status);
			status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
				E_PHYSICAL_DEVICE_INP_ERROR, XTRUE);
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}
}

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnStartLD(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_OnStartLD)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEV_DISCOVERY_LOGICAL_DEVICE pLDevices[XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES];
	XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
	int nLDevices = 0;
	int i =0;
	XBOOL bLDStartRequested = XFALSE;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == X_OK)
		{
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
			pInfo->pPDevice->powerState = E_XDEVMAN_POWER_STATE_ON;
#else
			status = XDEVMAN_PHYSICAL_DEVICE_SetDevicePower(pInfo->pPDevice, 
				E_XDEVMAN_POWER_STATE_ON);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
		}

		if(status == X_OK)
		{
			if(pInfo->pPDevice->powerState == E_XDEVMAN_POWER_STATE_ON)
			{
				status = XDEV_DISCOVERY_GetLogicalDevices(pInfo->pPDevice->hPDevice, pLDevices, &nLDevices);
				if(status == XDEVMAN_ERR_NOT_FOUND)
				{
					/* device was removed already - release it */
					status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
						E_PHYSICAL_DEVICE_INP_STOP,XTRUE);
				}
				else
				{
					for(i=0; i<nLDevices && status == X_OK; i++)
					{
						if(pLDevices[i].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
						{
							/*allocate logical devices*/
							status = XDEV_FACTORY_AllocateLogicalDevice(pInfo->pPDevice->hPDevice, 
								pLDevices[i].deviceType, pLDevices[i].hLDevice, &pLDevice);

							if((status == X_OK) && (pLDevice != XNULL))
							{	
								/*initialize the device*/
								status = XDEVMAN_LOGICAL_DEVICE_InitDevice(pLDevice);
								if(status == X_OK)
								{
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
									XUSHORT numOfPartitions = 0;
									/*start the device*/
									status = XDEV_DISCOVERY_GetPartitions(
														pInfo->pPDevice->hPDevice,
														&numOfPartitions,
														XNULL);
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
									pLDevice->bIsForeignFormat = XTRUE;
#else
									pLDevice->bIsForeignFormat = ((numOfPartitions == 2)?XFALSE: XTRUE);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
									status = XDEVMAN_LOGICAL_DEVICE_StartDevice(pLDevice, &(pLDevices[i]));
									bLDStartRequested = XTRUE;
								}
							}
							else if(status == XDEVMAN_WARN_ALREADY_EXIST)
							{
								XDEBUG_HIGH_REPORT_1(0u, "Device with handle %d already exists!", pLDevices[i].hLDevice);
								status = X_OK;
							}
							else if((status == XDEVMAN_ERR_NO_FREE_ENTRY) || (pLDevice == XNULL))
							{
								/* In current implementation Logical device connection can occur only after
								physical device connection, so the physical device should has enough free slots
								to contain all the possible amount of logical devices. Later, if logical device 
								reconnect will be possible (for example fdisk partitioning and format), 
								logical devices will have to store its internal queue to wait previous 
								logical device possible pending disconnection*/
								XDEBUG_ASSERT_ZERO("Logical device reconnect is not supported yet!");
							}
						}
						else
						{
							XDEBUG_ERROR_2(0u, "Illegal handle returned for a logical device. Physical device handle = %d, number LDevices = %d",
								pInfo->pPDevice->hPDevice, nLDevices);
						}
					}
					if((status == X_OK) && (bLDStartRequested == XFALSE))
					{
						status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
							E_PHYSICAL_DEVICE_INP_STARTED_LD, XTRUE);
					}
					else if(status != X_OK)
					{
						status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
							E_PHYSICAL_DEVICE_INP_ERROR, XTRUE);
					}
				}

			}
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}
}

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnRun(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_OnRun)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == X_OK)
		{
			status = XDEVMAN_PHYSICAL_DEVICE_CheckDevice(pInfo->pPDevice, 
				XDEVMAN_STATE_TYPE_NEED);
		}

		if(status != X_OK)
		{
			status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
				E_PHYSICAL_DEVICE_INP_ERROR, XTRUE);
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}
}

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnStop(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_OnStop)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	int i = 0;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		for(i=0; (i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES) && (status == X_OK); i++)
		{
			if(pInfo->pPDevice->pLogicalDevices[i].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
			{
				/* just try to release all the devices without status check */
				XDEV_FACTORY_ReleaseLogicalDevice(pInfo->pPDevice->hPDevice,
					pInfo->pPDevice->pLogicalDevices[i].hLDevice);
			}
		}

		if(status == X_OK)
		{
			status = XDEVMAN_PHYSICAL_DEVICE_SetDevicePower(pInfo->pPDevice,
				E_XDEVMAN_POWER_STATE_SAVE);
		}

		if(status == X_OK)
		{
			/* in phase 1 we just mark the device as stopped here, in the next 
			phase should wait for power state machine release before device relese*/
			status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
				E_PHYSICAL_DEVICE_INP_STOPPED, XTRUE);
		}
		else if(status != X_OK)
		{
			status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
				E_PHYSICAL_DEVICE_INP_ERROR, XTRUE);
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}
}

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnStopLD(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_OnStopLD)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XBOOL bWaitForStop = XFALSE;
	int i = 0;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		for(i=0; (i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES) && (status == X_OK); i++)
		{
			if(pInfo->pPDevice->pLogicalDevices[i].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
			{
				status = XDEVMAN_LOGICAL_DEVICE_StopDevice(&(pInfo->pPDevice->pLogicalDevices[i]), 
					pInfo->bExtracted);

				if(status == X_OK)
				{
					bWaitForStop = XTRUE;
				}
			}
		}

		if((status == X_OK) && (bWaitForStop == XFALSE))
		{
			status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
				E_PHYSICAL_DEVICE_INP_STOP, XTRUE);
		}
		else if(status != X_OK)
		{
			status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
				E_PHYSICAL_DEVICE_INP_ERROR, XTRUE);
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}
}

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnStopped(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_OnStopped)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == X_OK)
		{
			status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
				E_PHYSICAL_DEVICE_INP_TERM, XTRUE);
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}

}

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_OnTerm(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_OnTerm)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XMSG msg;
	int i = 0;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		/* if there are in any edge case still existing logical devices in 
		the physical device try to terminate the and release */
		for(i=0; (i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES) && (status == X_OK); i++)
		{
			if(pInfo->pPDevice->pLogicalDevices[i].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
			{
				XDEVMAN_LOGICAL_DEVICE_TermDevice(&(pInfo->pPDevice->pLogicalDevices[i]));

				XDEV_FACTORY_ReleaseLogicalDevice(pInfo->pPDevice->hPDevice,
					pInfo->pPDevice->pLogicalDevices[i].hLDevice);
			}
		}
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#if (defined XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND || defined ENABLE_EXT2_FOR_DVRLITE)
		XDEV_DISCOVERY_ResetCachePartitionInfo(pInfo->pPDevice->hPDevice);
#endif
#endif

		if(status == X_OK)
		{
			msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
  			msg.type = E_XDEVMAN_MESSAGE_DEVICE_TERMINATED;
			msg.info.l[0]=(XLONG)pInfo->pPDevice->hPDevice;
			status = XDEVMAN_SendMessage(&msg);
		}

		/* Here it is more important if the data is locked. 
		If there was another error we free the state machine entry anycase */
		if(lock_status == X_OK)
		{
			pInfo->eState = XDEVMAN_STATE_TYPE_UNDEF;
			pInfo->bExtracted = XFALSE;
			FSM_SetName(pInfo->fsm,(XCHAR*)"");
			pInfo->pPDevice = XNULL;
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}
}

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_CheckRunning(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_CheckRunning)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_POWER_STATE powerRequired = E_XDEVMAN_POWER_STATE_SAVE;
	int i = 0;
	int j = 0;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);
		
		if(pInfo->eState == XDEVMAN_STATE_TYPE_NEED)
		{
			for(i=0; i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES && powerRequired != E_XDEVMAN_POWER_STATE_ON; i++)
			{
				if(pInfo->pPDevice->pLogicalDevices[i].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
				{
					for(j=0; j<XDEVMAN_MAX_USERS; j++)
					{
						if((pInfo->pPDevice->pLogicalDevices[i].pDeviceNeed[j] == XDEVMAN_DEVICE_NEED_SHARE) ||
							(pInfo->pPDevice->pLogicalDevices[i].pDeviceNeed[j] == XDEVMAN_DEVICE_NEED_EXCLUSIVE))
						{
							powerRequired = E_XDEVMAN_POWER_STATE_ON;
							break;
						}
					}
				}
			}

			status = XDEVMAN_PHYSICAL_DEVICE_SetDevicePower(pInfo->pPDevice, powerRequired);
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}
}

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_CheckStarting(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_CheckStarting)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);
		
		if((pInfo->eState == XDEVMAN_STATE_TYPE_POWER) && 
			(pInfo->pPDevice->powerState == E_XDEVMAN_POWER_STATE_ON))
		{
			status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
				E_PHYSICAL_DEVICE_INP_STARTED,XTRUE);
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}
}

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_CheckStartingLD(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_CheckStartingLD)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	int i = 0;
	XBOOL bActivationFinished = XTRUE;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);
		
		if(pInfo->eState == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			for(i=0; i < XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES && 
				bActivationFinished == XTRUE; i++)
			{
				if(pInfo->pPDevice->pLogicalDevices[i].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
				{
					status = XDEVMAN_LOGICAL_DEVICE_IsFinalState(&(pInfo->pPDevice->
						pLogicalDevices[i]), &bActivationFinished);
				}
			}

			if((status == X_OK)&&(bActivationFinished == XTRUE))
			{
				status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
					E_PHYSICAL_DEVICE_INP_STARTED_LD,XTRUE);
			}
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}
}

PRVFUNC void XDEVMAN_PHYSICAL_DEVICE_CheckStoppingLD(_in_out_ PDEVICE_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_CheckStoppingLD)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	int i = 0;
	XBOOL bStopFinished = XTRUE;

	if((pInfo == XNULL) || (pInfo->pPDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);
		
		if(pInfo->eState == XDEVMAN_STATE_TYPE_ACTIVATION)
		{
			for(i=0; i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES && bStopFinished == XTRUE; i++)
			{
				if((pInfo->pPDevice->pLogicalDevices[i].hLDevice != XDEVMAN_ILLEGAL_HANDLE) &&
					(pInfo->pPDevice->pLogicalDevices[i].bStopped == XFALSE))
				{
					bStopFinished = XFALSE;
				}
			}

			if(bStopFinished == XTRUE)
			{
				status = XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(pInfo, 
					E_PHYSICAL_DEVICE_INP_STOPPED_LD,XTRUE);
			}
		}

		if(status != X_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == X_OK);
	}
}

/*---------------------------------------------------------------------------*/
/*------------------- internal functions ------------------------------------*/
/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XDEVMAN_PHYSICAL_DEVICE_AssignStateMachine(XDEVMAN_PHYSICAL_DEVICE* pPDevice)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_AssignStateMachine)

  	XSTATUS	status = X_OK;
	int i = 0;
	XBOOL bFound = XFALSE;
	XCHAR str[20];

	if(pPDevice == XNULL)
	{
		status = XDEVMAN_ERR_INVALID_PARAM;
	}

	for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES && status == X_OK; i++)
	{
		if(PDeviceInfos[i].pPDevice == XNULL)
		{
			PDeviceInfos[i].pPDevice = pPDevice;
			sprintf((char*)str, "PDevice:%lu", pPDevice->hPDevice);
			bFound = XTRUE;
			FSM_SetName(PDeviceInfos[i].fsm,str);
			PDeviceInfos[i].bExtracted = XFALSE;
			PDeviceInfos[i].eState = XDEVMAN_STATE_TYPE_UNDEF;
			break;
		}
	}

	if((status == X_OK) && (bFound == XFALSE))
	{
		status = XDEVMAN_ERR_NO_FREE_ENTRY;
	}

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Did not succeed to assign a state machine to device due to error = %d", 
			status);
	}

	XDEBUG_ASSERT(status == X_OK);
	
	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput(_in_ PDEVICE_INFO *pInfo,
													   _in_ E_PHYSICAL_DEVICE_INP fsm_input,
													   _in_ XBOOL is_async)
/*!<
  \Description: Handles FSM input. It can be done synchronously or asynchronously
  \Parameters:
      \- pInfo :		device info to which the input will be applied
      \- fsm_input :	FSM input
      \- is_async :		synchronous or asynchronous handling of the input
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_HandleFSMInput)

  	XSTATUS	status = X_OK;
	XMSG msg;     /* message to be sent in case of asynchronous handling */


	if((pInfo == XNULL) || (fsm_input<=E_PHYSICAL_DEVICE_INP_NULL) || 
		(fsm_input >= E_PHYSICAL_DEVICE_INP_LAST))
	{
		status = XDEVMAN_ERR_INVALID_PARAM;
	}

	if(status == X_OK)
	{
		if (is_async == XTRUE) 
		{
			/* send message to handle state transitions */
			msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_PHYSICAL_DEVICE;
  			msg.type = XDEVMAN_PHYSICAL_DEVICE_MESSAGE_FSM;
			msg.XDEV_PDEVICE_INFO = (XLONG)pInfo;
			msg.XDEV_PDEVICE_FSM_INPUT = (XSHORT)fsm_input;
			status = XDEVMAN_SendMessage(&msg);
		} else {
			/* process the input by the FSM immediately */
			if (pInfo->pPDevice != XNULL) 
			{
				status = FSM_Input (pInfo->fsm, (XUSHORT)fsm_input);
			}
		}
	}

	XDEBUG_ASSERT(status == X_OK);

	return status;

}

PRVFUNC XSTATUS XDEVMAN_PHYSICAL_DEVICE_FindEntry(XDEVMAN_PHYSICAL_DEVICE* pPDevice,
												  PDEVICE_INFO** ppInfo)
{
	int i = 0;

	if((pPDevice == XNULL) || (ppInfo == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*ppInfo = XNULL;

	for(i=0;i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES;i++)
	{
		if(PDeviceInfos[i].pPDevice != XNULL)
		{
			if(pPDevice->hPDevice == PDeviceInfos[i].pPDevice->hPDevice)
			{
				*ppInfo = &(PDeviceInfos[i]);
				return X_OK;
			}
		}
	}

	return XDEVMAN_ERR_NOT_FOUND;
}

PRVFUNC XSTATUS XDEVMAN_PHYSICAL_DEVICE_SetDevicePower(XDEVMAN_PHYSICAL_DEVICE* pPDevice, 
													   XDEVMAN_POWER_STATE state)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_PHYSICAL_DEVICE_SetDevicePower)

	if((pPDevice == XNULL) || (state >= E_XDEVMAN_POWER_STATE_LAST))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEBUG_LOW_REPORT_2(0u, "Set device %d power state to %d", pPDevice->hPDevice, state);

	switch(pPDevice->deviceType)
	{
#if defined XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK || defined XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
		case E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC:
		{
			XMSG msg;	  /* message to be sent in case of asynchronous handling */
			XSTATUS status = X_OK;			
			msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
			msg.type = E_XDEVMAN_MESSAGE_POWER_CHANGE_REQUESTED;
			msg.info.l[0]=(XLONG)pPDevice->hPDevice;
			status = XDEVMAN_SendMessage(&msg);
			return XDEVMAN_MASS_STORAGE_SetDevicePower(pPDevice, state);
		}	
#endif
		default:
			XDEBUG_ASSERT_ZERO("Unknown device type!");
			return XDEVMAN_ERR_NOT_SUPPORTED;
	}
}

