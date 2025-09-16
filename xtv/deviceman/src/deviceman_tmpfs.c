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
#include "xporting.h"
#include "xdebug_ng.h"
/* project include files */
#include "deviceman_common.h"
#include "xdevman_xtv.h"
#include "xdevman_int.h"
#include "xdevman_task.h"
#include "x37_deviceman.h"
#include "deviceman.h"
#include "xdev_manager.h"
#include "deviceman_version.h"
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
#include "xtvfsapi.h"
#include "tdate.h"
#endif  /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/

#include "type.h"
#include "apitype.h"
#include "apiofs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */

XDEBUG_DEFINE_VAR(XDEV)
XDEBUG_DEFINE_FILE(__FILE__, XDEV)

typedef struct XDEVMAN_TMPFS_USER_
{
	XDEVMAN_USER_HANDLE hUser;
	char	            pUserName[XDEVMAN_MAX_USER_NAME_LENGTH];
	XBOOL               NotifyDeviceTypes[E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST];
	XDEVMAN_NATIVE_USER_CALLBACK	notifyFunc;
	XULONG              nData;
	XBOOL               bIsXtvClient;
} XDEVMAN_TMPFS_USER;

typedef struct _DEVICEMAN_TMPFS_CLIENT_INFO
{
	DEVICEMAN_CLIENT_HANDLE hClient;
	XDEVMAN_USER_HANDLE hXDevmanHandle;
	char clientName[XDEVMAN_MAX_USER_NAME_LENGTH];
	DEVICEMAN_NOTIFY_CALLBACK	notifyFunc;		/* client notify function */
	void* clientData;
	XCLIENT_ID nClientID;
}DEVICEMAN_TMPFS_CLIENT_INFO;

typedef struct _TMPFS_STORAGE_INFO_CONFIG
{
    UBYTE mount_path[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];
    UBYTE mount_path_len;
    ULONG mount_size;
} TMPFS_STORAGE_INFO_CONFIG;
/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define XDEV_DISCOVERY_TASK_NAME                "XDEV_DISCOVERY_TASK"
#define XDEVMAN_DISCOVERY_PRIORITY              X_NDS_OS_PRIORITY_88
#define XDEV_DISCOVERY_TASK_STACK_SIZE          4096

#define DBG_STR_DEVICEMAN_DEVICE(x)             (x==E_DEVICEMAN_DEVICE_UNDEF)?"UNDEF":\
                                                (x==E_DEVICEMAN_DEVICE_ALL)?"ALL":\
                                                (x==E_DEVICEMAN_DEVICE_DISK1)?"DISK1":\
                                                "UNDEFINED"

#define DBG_STR_XDEVMAN_LOGICAL_DEVICE_TYPE(x)  (x==E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF)?"UNDEF":\
                                                (x==E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL)?"ALL":\
                                                (x==E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL)?"DISK_INTERNAL":\
                                                (x==E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION)?"DISK_EXTERNAL_EXPANSION":\
                                                (x==E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL)?"DISK_FLASH_INTERNAL":\
                                                (x==E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM)?"DISK_RAM":\
                                                "UNDEFINED"


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static DEVICEMAN_NOTIFY_CALLBACK   DefaultNotifyFunc = NULL;
static DEVICEMAN_TMPFS_CLIENT_INFO DevicemanClients[DEVICEMAN_MAX_CLIENTS] = {0};
static XDEVMAN_TMPFS_USER XDevman_Users[XDEVMAN_MAX_USERS] = {0};
static void	*XDevmanSemaphore = XNULL;
static void *g_PvrTaskSemaphore = XNULL;
static XDEVMAN_LOGICAL_DEVICE_INFO ram_device = {0};
static XDEVMAN_TASK XDev_Discovery_Task = {0};
static unsigned long SemaphoreLockingThreadID = 0xFFFFFFFF;
static unsigned long SemaphoreCount = 0;
static TMPFS_STORAGE_INFO_CONFIG tmpfs_storage_info = {0};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XSTATUS XDEV_DISCOVERY_ReceiveMessage(_in_ XMSG *msg);
static void XDEV_DISCOVERY_MainFunc (void* pData);
static XSTATUS xdev_AddDevicesUser(XCHAR* pcUserName, 
									 XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,  
									 XDEVMAN_NATIVE_USER_CALLBACK cbkNotify, 
									 XULONG nUserData,
									 XDEVMAN_USER_HANDLE* phDeviceUser);
static XSTATUS xdev_MountTmpFileSystem(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_Init(void)
{
    int i;
    
    XDEBUG_DEFINE_FUNC(DEVICEMAN_Init)
    XDEBUG_APIENTER_0(0u, " ");

	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
        DevicemanClients[i].hClient = DEVICEMAN_CLIENT_HANDLE_INVALID;
        strncpy(DevicemanClients[i].clientName, "", XDEVMAN_MAX_USER_NAME_LENGTH);
        DevicemanClients[i].notifyFunc = XNULL;
        DevicemanClients[i].hXDevmanHandle = 0;
        DevicemanClients[i].clientData = 0;
        DevicemanClients[i].nClientID = XCLIENT_ILLEGAL_ID;
	}

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_Shut(void)
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_Shut)
    XDEBUG_APIENTER_0(0u, " ");
	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetDefaultNotifyCallback(_in_ DEVICEMAN_NOTIFY_CALLBACK defaultNotifyFunc)
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_SetDefaultNotifyCallback)
    XDEBUG_APIENTER_1(0u, "defaultNotifyFunc=%p",defaultNotifyFunc);
    
    DefaultNotifyFunc = defaultNotifyFunc;
    
	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_RegisterClient(_in_ XCHAR * clientName,
										 _in_ XULONG notifyDevices,
										 _in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc,
										 _in_ void * clientData,
										 _out_ DEVICEMAN_CLIENT_HANDLE * phClient)
{
	XSTATUS stat = X_ERROR;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	char * clientName2;
	DEVICEMAN_CLIENT_HANDLE client_index = DEVICEMAN_CLIENT_HANDLE_INVALID;
    int i;
    
    XDEBUG_DEFINE_FUNC(DEVICEMAN_RegisterClient)

    XDEBUG_APIENTER_4(0u, "clientName=%s notifyDevices=%d notifyFunc=%p clientData=%p",clientName,notifyDevices,notifyFunc,clientData);

	XDEVMAN_Lock(&lock_status, &stat);

	clientName2 = ((char *) clientName == NULL) ? "(NULL)" : (char *) clientName; /* protect agains NULL names */

	*phClient = DEVICEMAN_CLIENT_HANDLE_INVALID;

	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
		if(DevicemanClients[i].hClient != DEVICEMAN_CLIENT_HANDLE_INVALID)
		{
			if(strcmp(DevicemanClients[i].clientName, clientName2) == 0)
			{
				client_index = i;
				break;
			}
		}
	}
	if(client_index == DEVICEMAN_CLIENT_HANDLE_INVALID)
	{
    	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
    	{
    		if(DevicemanClients[i].hClient == DEVICEMAN_CLIENT_HANDLE_INVALID)
    		{
				client_index = i;
				break;
    		}
    	}
	}
    if( (client_index >= 0) && (client_index < DEVICEMAN_MAX_CLIENTS))
    {
        DevicemanClients[client_index].hClient = client_index;
        strncpy(DevicemanClients[client_index].clientName, clientName2, XDEVMAN_MAX_USER_NAME_LENGTH);
        DevicemanClients[client_index].notifyFunc = notifyFunc;
        DevicemanClients[client_index].hXDevmanHandle = 0;
        DevicemanClients[client_index].clientData = clientData;
        DevicemanClients[client_index].nClientID = XCLIENT_ILLEGAL_ID;

        *phClient = client_index;
        stat = X_OK;
    }

	XDEVMAN_Unlock(&lock_status);

    XDEBUG_APIEXIT_1(0u, "*phClient=0x%x",*phClient);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient)
{
	XSTATUS stat = X_OK;
	int i;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

    XDEBUG_DEFINE_FUNC(DEVICEMAN_UnregisterClient)
    XDEBUG_APIENTER_1(0u, "hClient=0x%x",hClient);

	XDEVMAN_Lock(&lock_status, &stat);

	for(i=0; i<DEVICEMAN_MAX_CLIENTS; i++)
	{
		if(DevicemanClients[i].hClient == hClient)
		{
            DevicemanClients[i].hClient = DEVICEMAN_CLIENT_HANDLE_INVALID;
            strncpy(DevicemanClients[i].clientName, "", XDEVMAN_MAX_USER_NAME_LENGTH);
            DevicemanClients[i].notifyFunc = XNULL;
            DevicemanClients[i].hXDevmanHandle = 0;
            DevicemanClients[i].clientData = XNULL;
            DevicemanClients[i].nClientID = XCLIENT_ILLEGAL_ID;
            
            stat = X_OK;
            break;
		}
	}
	XDEVMAN_Unlock(&lock_status);
    
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerSave(DEVICEMAN_CLIENT_HANDLE hClient,
											 DEVICEMAN_DEVICE device,
											 XBOOL isPowerSaving)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_SetClientPowerSave)
    XDEBUG_APIENTER_3(0u, "hClient=0x%x device=%s isPowerSaving=%d",hClient,DBG_STR_DEVICEMAN_DEVICE(device),isPowerSaving);

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetClientPowerSave(DEVICEMAN_CLIENT_HANDLE hClient,
											 DEVICEMAN_DEVICE device,
											 XBOOL * pIsPowerSaving)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetClientPowerSave)
    XDEBUG_APIENTER_2(0u, "hClient=0x%x device=%s",hClient,DBG_STR_DEVICEMAN_DEVICE(device));

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
											 DEVICEMAN_DEVICE device,
											 XBOOL isPowerNeeded)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_SetClientPowerNeed)
    XDEBUG_APIENTER_3(0u, "hClient=0x%x device=%s isPowerNeeded=%d",hClient,DBG_STR_DEVICEMAN_DEVICE(device),isPowerNeeded);

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
											 DEVICEMAN_DEVICE device,
											 XBOOL * pIsPowerNeeded)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetClientPowerNeed)
    XDEBUG_APIENTER_2(0u, "hClient=0x%x device=%s",hClient,DBG_STR_DEVICEMAN_DEVICE(device));

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_IsOtherClientsNeedPower(DEVICEMAN_CLIENT_HANDLE hClient,
												  DEVICEMAN_DEVICE device,
												  XBOOL * pIsLast)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_IsOtherClientsNeedPower)
    XDEBUG_APIENTER_2(0u, "hClient=0x%x device=%s",hClient,DBG_STR_DEVICEMAN_DEVICE(device));

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetPowerControl(DEVICEMAN_DEVICE device,
										  XBOOL isPowerControl)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_SetPowerControl)
    XDEBUG_APIENTER_2(0u, "device=%s isPowerControl=%d",DBG_STR_DEVICEMAN_DEVICE(device),isPowerControl);

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerControl(DEVICEMAN_DEVICE device,
										  XBOOL * pIsPowerControl)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPowerControl)
    XDEBUG_APIENTER_1(0u, "device=%s",DBG_STR_DEVICEMAN_DEVICE(device));

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerSaveMode(DEVICEMAN_DEVICE device,
										   DEVICEMAN_POWER_SAVE * pPowerSaveMode)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPowerSaveMode)
    XDEBUG_APIENTER_1(0u, "device=%s",DBG_STR_DEVICEMAN_DEVICE(device));

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerState(DEVICEMAN_DEVICE device,
										DEVICEMAN_POWER_STATE * pPowerState)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPowerState)

    XDEBUG_APIENTER_1(0u, "device=%s",DBG_STR_DEVICEMAN_DEVICE(device));
    *pPowerState = E_DEVICEMAN_POWER_STATE_ON;
    XDEBUG_LOW_REPORT_1(0u, "*pPowerState=%d",*pPowerState);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_WaitPowerState(DEVICEMAN_DEVICE device,
										 DEVICEMAN_POWER_STATE powerState)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_WaitPowerState)
    XDEBUG_APIENTER_2(0u, "device=%s powerState=%d",DBG_STR_DEVICEMAN_DEVICE(device),powerState);

    /* stubbed for tmpfs implementation */
	return stat;
}
/*===========================================================================*/
/*================= XDEVICEMAN API functions ================================*/
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_RegisterClient(XCHAR * clientName,
										  XCLIENT_ID clientID,
										  XULONG notifyDevices,
										  DEVICEMAN_CLIENT_HANDLE * phClient)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVICEMAN_RegisterClient)
    XDEBUG_APIENTER_3(0u, "clientName=%s clientID=%d notifyDevices=%d",clientName,clientID,notifyDevices);

    /* stubbed for tmpfs implementation */
    XDEBUG_APIEXIT_1(0u, "*phClient=0x%x",*phClient);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_UnregisterClient(DEVICEMAN_CLIENT_HANDLE hClient)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVICEMAN_UnregisterClient)
    XDEBUG_APIENTER_1(0u, "hClient=%d",hClient);

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_SetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
											  DEVICEMAN_DEVICE device,
											  XBOOL isPowerNeeded)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVICEMAN_SetClientPowerNeed)
    XDEBUG_APIENTER_3(0u, "hClient=0x%x device=%d isPowerNeeded=%d",hClient,device,isPowerNeeded);

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_GetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient,
											  DEVICEMAN_DEVICE device,
											  XBOOL * pIsPowerNeeded)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVICEMAN_GetClientPowerNeed)
    XDEBUG_APIENTER_2(0u, "hClient=0x%x device=%s",hClient,DBG_STR_DEVICEMAN_DEVICE(device));

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_GetPowerState(DEVICEMAN_DEVICE device,
										 DEVICEMAN_POWER_STATE * pPowerState)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVICEMAN_GetPowerState)
    XDEBUG_APIENTER_1(0u, "device=%s",DBG_STR_DEVICEMAN_DEVICE(device));

    /* stubbed for tmpfs implementation */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_SetDSTInterval(XULONG nDSTInterval)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_SetDSTInterval)
    XDEBUG_APIENTER_1(0u, "nDSTInterval=%d",nDSTInterval);

    /* stubbed for tmpfs implementation */
	return X_OK;
}

/*---------------------------------------------------------------------------*/
/*----------------- private functions ---------------------------------------*/
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS DEVICEMAN_CommandStatusCallback(DEVICEMAN_CLIENT_HANDLE hClient,
												XUSHORT commandTag,
												DEVICEMAN_COMMAND_STATUS commandStatus)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_CommandStatusCallback)
    XDEBUG_APIENTER_3(0u, "hClient=0x%x commandTag=%d commandStatus=%d",hClient,commandTag,commandStatus);

    /* stubbed for tmpfs implementation */
	return stat;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS DEVICEMAN_GetPVRCapableDevInfo ( XDEVMAN_PHYSICAL_DEVICE_INFO *phDeviceInfo, XDEVMAN_LOGICAL_DEVICE_INFO *logDeviceInfo, XUSHORT *logicalDevIndex)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPVRCapableDevInfo)
    XDEBUG_APIENTER_3(0u, "phDeviceInfo=%p logDeviceInfo=%p logicalDevIndex=%p",phDeviceInfo,logDeviceInfo,logicalDevIndex);

    /* stubbed for tmpfs implementation */
	return stat;
}

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO

PUBFUNC XSTATUS DEVICEMAN_GetLastDiskSpinDownTime( DEVICEMAN_DEVICE device, XTIME* last_disk_spin_down )
{
	XSTATUS stat = X_ERROR;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetLastDiskSpinDownTime)
    XDEBUG_APIENTER_1(0u, "device=%s",DBG_STR_DEVICEMAN_DEVICE(device));

    /* stubbed for tmpfs implementation */
	return stat;
}

PUBFUNC XSTATUS DEVICEMAN_GetLastHDDFormatTime ( DEVICEMAN_DEVICE device, XTIME* last_hdd_format_time )
{
	XSTATUS stat = X_ERROR;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetLastHDDFormatTime)
    XDEBUG_APIENTER_1(0u, "device=%s",DBG_STR_DEVICEMAN_DEVICE(device));

    /* stubbed for tmpfs implementation */
	return stat;
}

PUBFUNC XSTATUS DEVICEMAN_UpdateLastHDDFormatTime ( void )
{
	XSTATUS stat = X_ERROR;
    XDEBUG_DEFINE_FUNC(DEVICEMAN_UpdateLastHDDFormatTime)
    XDEBUG_APIENTER_0(0u, " ");

    /* stubbed for tmpfs implementation */
	return stat;
}
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/

XSTATUS XDEVMAN_GetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_DEVICE_NEED* pDeviceNeed  )
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceNeed)
    /*XDEBUG_APIENTER_2(0u, "hDeviceUser=%d hLDevice=%d",hDeviceUser,hLDevice);*/
	if(hLDevice == 0)
	{
	    *pDeviceNeed = XDEVMAN_DEVICE_NEED_SHARE;
    }
    else
    {
        XDEBUG_ERROR_2(0u, "hDeviceUser=%d hLDevice=%d not supported",hDeviceUser,hLDevice);
    }
	return stat;
}
XSTATUS XDEVMAN_SetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_DEVICE_NEED deviceNeed)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVMAN_SetDeviceNeed)
    XDEBUG_APIENTER_3(0u, "hDeviceUser=%d hLDevice=%d deviceNeed=%d",hDeviceUser,hLDevice,deviceNeed);

    /* stubbed for tmpfs implementation */
	return stat;
}
XSTATUS XDEVMAN_DeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser,
									 XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
									 XBOOL* pIsReady  )
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVMAN_DeviceIsReadyForUser)
    XDEBUG_APIENTER_2(0u, "hDeviceUser=%d hLDevice=%d",hDeviceUser,hLDevice);
	if(hLDevice == 0)
	{
	    *pIsReady = XTRUE;
	}
	else
	{
	    *pIsReady = XFALSE;
	}
	return stat;
}

XSTATUS XDEVMAN_WaitForDeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser,
											XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
											XULONG nTimeout)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_WaitForDeviceIsReadyForUser)
    XDEBUG_APIENTER_3(0u, "hDeviceUser=%d hLDevice=%d nTimeout=%d",hDeviceUser,hLDevice,nTimeout);

    /* stubbed for tmpfs implementation */
	return 0;
}

XSTATUS XDEVMAN_AddDevicesNativeUser(XCHAR* pcUserName, 
									 XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,  
									 XDEVMAN_NATIVE_USER_CALLBACK cbkNotify, 
									 XULONG nUserData,
									 XDEVMAN_USER_HANDLE* phDeviceUser)
{
	XSTATUS stat = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

    XDEBUG_DEFINE_FUNC(XDEVMAN_AddDevicesNativeUser)
    XDEBUG_APIENTER_3(0u, "pcUserName=%s deviceType=%s cbkNotify=%p",pcUserName,DBG_STR_XDEVMAN_LOGICAL_DEVICE_TYPE(deviceType),cbkNotify);
	XDEVMAN_Lock(&lock_status, &stat);

    stat = xdev_AddDevicesUser(pcUserName,deviceType,cbkNotify,nUserData,phDeviceUser);

	XDEVMAN_Unlock(&lock_status);
    XDEBUG_LOW_REPORT_1(0u, "*phDeviceUser=%d",*phDeviceUser);
	return stat;
}

XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
									XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices , 
									XUSHORT* pReturnedDevicesNum )
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetConnectedDevices)
    XDEBUG_APIENTER_1(0u, "deviceType=%s",DBG_STR_XDEVMAN_LOGICAL_DEVICE_TYPE(deviceType));


    if((deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL) || (deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM))
    {
        phLDevices[0] = 0;
        *pReturnedDevicesNum = 1;
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "deviceType=%d",deviceType);
        *pReturnedDevicesNum = 0;
    }
	return stat;
}

XSTATUS XDEVMAN_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo )
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceInfo)
    XDEBUG_APIENTER_1(0u, "hLDevice=%d",hLDevice);

    if(hLDevice == 0)
    {
        *pDeviceInfo = ram_device;
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "hLDevice=%d",hLDevice);
    }
	return stat;
}
XSTATUS XDEVMAN_FindLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo  , 
										XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice  )
{
	XSTATUS stat = X_OK;
	
    XDEBUG_DEFINE_FUNC(XDEVMAN_FindLogicalDeviceHandle)
    if( (pInfo != NULL) && (phLDevice != NULL))
    {
        XDEBUG_LOW_REPORT_1(0u, "key=%d ",pInfo->key);

        *phLDevice = 0;
    }
	return stat;
}
XSTATUS XDEVMAN_GetDeviceExtendedErrorInfo (
													 _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
													 _in_ XSTATUS last_operation_error,
													 _out_ XSTATUS *extended_error_code )
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceExtendedErrorInfo)
    XDEBUG_APIENTER_2(0u, "hLDevice=%d last_operation_error=%d",hLDevice,last_operation_error);

    /* stubbed for tmpfs implementation */
	return stat;
}
XSTATUS XDEVMAN_AddDevicesUser(XCHAR* pcUserName,
							   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
							   XDEVMAN_USER_HANDLE* phDeviceUser)
{
	XSTATUS stat = X_ERROR;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

    XDEBUG_DEFINE_FUNC(XDEVMAN_AddDevicesUser)
    XDEBUG_APIENTER_2(0u, "pcUserName=%s deviceType=%s",pcUserName, DBG_STR_XDEVMAN_LOGICAL_DEVICE_TYPE(deviceType));

	if((pcUserName == XNULL) || (phDeviceUser == XNULL) ||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF) ||
		(deviceType >= E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST))
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	XDEVMAN_Lock(&lock_status, &stat);

    stat = xdev_AddDevicesUser(pcUserName,deviceType,XNULL,0,phDeviceUser);
    
	XDEVMAN_Unlock(&lock_status);

    XDEBUG_APIEXIT_1(0u, "*phDeviceUser=%d",*phDeviceUser);
	return stat;
}

XSTATUS XDEVMAN_RemoveDevicesUser(XDEVMAN_USER_HANDLE hDeviceUser, 
								XDEVMAN_LOGICAL_DEVICE_TYPE deviceType)
{
	XSTATUS stat = X_OK;
	XUSHORT nUserIndex = -1;
	XBOOL bRemoveUser = XTRUE;
	int i;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

    XDEBUG_DEFINE_FUNC(XDEVMAN_RemoveDevicesUser)
    XDEBUG_APIENTER_2(0u, "hDeviceUser=%d deviceType=%s",hDeviceUser,DBG_STR_XDEVMAN_LOGICAL_DEVICE_TYPE(deviceType));

	if((hDeviceUser == XDEVMAN_ILLEGAL_HANDLE) ||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF) ||
		(deviceType >= E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST))
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	XDEVMAN_Lock(&lock_status, &stat);

    for(i=0; i<XDEVMAN_MAX_USERS; i++)
    {
        if(XDevman_Users[i].hUser == hDeviceUser)
        {
            nUserIndex = i;
            break;
        }
    }

    if(nUserIndex != -1)
    {
    	if(deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL)
    	{
            XDevman_Users[nUserIndex].NotifyDeviceTypes[deviceType]=XFALSE;
    		for(i=E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL+1; i<E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST; i++)
    		{
    			if(XDevman_Users[nUserIndex].NotifyDeviceTypes[i] == XTRUE)
    			{
    				bRemoveUser = XFALSE;
    			}
    		}
    	}
    	else
    	{
    		for(i=E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL+1; i<E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST; i++)
    		{
                XDevman_Users[nUserIndex].NotifyDeviceTypes[deviceType]=XFALSE;
    		}
    	}

    	if((bRemoveUser == XTRUE))
    	{
    		XDevman_Users[nUserIndex].nData = 0;
    		XDevman_Users[nUserIndex].notifyFunc = XNULL;
    		strncpy(XDevman_Users[nUserIndex].pUserName,"",XDEVMAN_MAX_USER_NAME_LENGTH);
    		XDevman_Users[nUserIndex].hUser = XDEVMAN_ILLEGAL_HANDLE;
    	}
    }
	XDEVMAN_Unlock(&lock_status);
	return stat;
}

XSTATUS XDEVMAN_SetDefaultProcessInfo(XDEVMAN_PROCESS_TYPE eProcessType,
									  XDEVMAN_PROCESS_INFO* pProcessInfo)
{
	XSTATUS stat = X_ERROR;
    XDEBUG_DEFINE_FUNC(XDEVMAN_SetDefaultProcessInfo)
    XDEBUG_APIENTER_1(0u, "eProcessType=%d",eProcessType);

    /* stubbed for tmpfs implementation */
	return stat;
}

XSTATUS XDEVMAN_GetPhysicalDeviceInfo(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
									  XDEVMAN_PHYSICAL_DEVICE_INFO* pDeviceInfo)
{
	XSTATUS stat = X_ERROR;
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetPhysicalDeviceInfo)
    XDEBUG_APIENTER_1(0u, "hLDevice=%d",hPDevice);

    /* stubbed for tmpfs implementation */
	return stat;
}
XSTATUS XDEVMAN_RunProcess(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
						   XDEVMAN_PROCESS_INFO* pProcessInfo)
{
	XSTATUS stat = X_ERROR;
    XDEBUG_DEFINE_FUNC(XDEVMAN_RunProcess)
    XDEBUG_APIENTER_1(0u, "hLDevice=%d",hLDevice);

    /* stubbed for tmpfs implementation */
	return stat;
}

XSTATUS XDEVMAN_Init()
{
	XSTATUS stat = X_OK;
	int i,j;
	
    XDEBUG_DEFINE_FUNC(XDEVMAN_Init)
    XDEBUG_APIENTER_0(0u, " ");

	stat = DEVICEMAN_Init();

	for(i=0; i<XDEVMAN_MAX_USERS; i++)
	{
		XDevman_Users[i].hUser = XDEVMAN_ILLEGAL_HANDLE;
		memset(XDevman_Users[i].pUserName,0, XDEVMAN_MAX_USER_NAME_LENGTH);
		XDevman_Users[i].notifyFunc = XNULL;
		XDevman_Users[i].nData = 0;
		for(j=0; j<E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST;j++)
		{
			XDevman_Users[i].NotifyDeviceTypes[j] = XFALSE;
		}
	}
    stat = X_NDS_OS_CreateSemaphore(&(XDevmanSemaphore), 1);
    if(stat == X_NDS_OS_STATUS_FAIL)
    {
        XDEBUG_ASSERT_ZERO("Semaphore creation failed!!!");
        stat = XDEVMAN_ERR_INIT_FAILURE;
    }    
	
    stat = X_NDS_OS_CreateSemaphore(&(g_PvrTaskSemaphore), 0);
    if(stat == X_NDS_OS_STATUS_FAIL)
    {
        XDEBUG_ASSERT_ZERO("Semaphore creation failed!!!");
        stat = XDEVMAN_ERR_INIT_FAILURE;
    }

    ram_device.deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM;
    ram_device.nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_PVR | XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE | XDEVMAN_LD_CAPABILITY_DATABASE;
    ram_device.nLastErrorStatus = 0;
    ram_device.isPrepareDisconnection = XFALSE;
    ram_device.DeviceStates.DiskStates.PowerState = E_XDEVMAN_POWER_STATE_UNDEF;
    ram_device.DeviceStates.DiskStates.ExclusiveState = E_XDEVMAN_EXCLUSIVE_FREE;
    ram_device.DeviceStates.DiskStates.ActivationState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
    
    
    ram_device.deviceSpec.diskInfo.diskLabel[0] = 'R';
    ram_device.deviceSpec.diskInfo.diskLabel[1] = 'A';
    ram_device.deviceSpec.diskInfo.diskLabel[2] = 'M';
    ram_device.deviceSpec.diskInfo.diskLabel[3] = 0;
    
    XDev_Discovery_Task.IsInitiated = XFALSE;
    XDev_Discovery_Task.MessageHandler=XDEV_DISCOVERY_ReceiveMessage;
    stat = XDEVMAN_TASK_Init(XDEV_DISCOVERY_TASK_NAME, XDEVMAN_DISCOVERY_PRIORITY,
        XDEV_DISCOVERY_TASK_STACK_SIZE, XDEV_DISCOVERY_MainFunc, &XDev_Discovery_Task);
    
	return stat;
}

XSTATUS XDEVMAN_Term()
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVMAN_Term)
    XDEBUG_APIENTER_0(0u, " ");
	return stat;
}

PUBFUNC XSTATUS XDEVMAN_INIT_ConMgr(void)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVMAN_INIT_ConMgr)
    XDEBUG_APIENTER_0(0u, " ");

    stat = xdev_MountTmpFileSystem();
	return stat;
}

XSTATUS XDEVMAN_SetPowerSaveMode(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
								 XDEVMAN_POWER_SAVE_MODE powerSaveMode)
{
	XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVMAN_SetPowerSaveMode)
    XDEBUG_APIENTER_2(0u, "hLDevice=%d powerSaveMode=%d",hLDevice,powerSaveMode);

    /* stubbed for tmpfs implementation */
	return stat;
}
XSTATUS XDEVMAN_RunPhysicalDeviceProcess(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
										 XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO* pProcessInfo )
{
	XSTATUS stat = X_ERROR;
    XDEBUG_DEFINE_FUNC(XDEVMAN_RunPhysicalDeviceProcess)
    XDEBUG_APIENTER_0(0u, " ");

    /* stubbed for tmpfs implementation */
	return stat;
}

XSTATUS XDEVMAN_GetConnectedPhysicalDevices(XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType,
											XDEVMAN_PHYSICAL_DEVICE_HANDLE* phPDevices /* \XRPC OUT */,
											XUSHORT* pReturnedDevicesNum /* \XRPC OUT */)
{
	XSTATUS stat = X_ERROR;
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetConnectedPhysicalDevices)
    XDEBUG_APIENTER_0(0u, " ");

    /* stubbed for tmpfs implementation */
	return stat;
}

XSTATUS XDEVMAN_GetLogicalDeviceProp(
                 _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, /* Logical device handle */
                 _in_ XDEVMAN_LOGICAL_DEVICE_PROP prop, /* value of the property being  queried */
                 _in_out_ XDATA *value)
{
    XSTATUS stat = X_OK;
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetLogicalDeviceProp)
    XDEBUG_APIENTER_2(0u, "Device handle: %d, prop %d", hLDevice, prop);

    XERR_CHECK_RAISE((hLDevice != XDEVMAN_ILLEGAL_HANDLE), stat, XDEVMAN_ERR_INVALID_PARAM);
    XERR_CHECK_RAISE((value != XNULL), stat, XDEVMAN_ERR_INVALID_PARAM);

    if(prop == XDEVMAN_LOGICAL_DEVICE_PROP_DISK_LABEL)
    {
        XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo = { 0 };

        stat = XDEVMAN_GetDeviceInfo(hLDevice, &deviceInfo);
        if(XSTATUS_OK == stat)
        {
            strncpy((char*)value->data,
                    (char*)deviceInfo.deviceSpec.diskInfo.diskLabel,
                    XTV_DISK_LABEL_LENGTH);
            XDEBUG_LOW_REPORT_2(0u, "device handle %d has label %s", hLDevice, (char*)value->data);
        }
    }
    else
    {
        stat = XSTATUS_NOT_SUPPORTED;
    }

XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u, "Finished with status = %d", stat);
    return stat;
}

XSTATUS XDEVMAN_GetDeviceSize(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,XULONG *SizeInKB)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceSize)

	XSTATUS status = X_OK;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	XTVFSSpaceInfo diskSpaceInfo;
	XLONG high;

	XDEBUG_EAPIENTER_1(0u, "hLDevice %d", hLDevice);
	XERR_CHECK_RAISE_S(((hLDevice != XDEVMAN_ILLEGAL_HANDLE) && (SizeInKB != XNULL)), status, XDEVMAN_ERR_INVALID_PARAM);

	*SizeInKB = 0;
	status = XDEVMAN_GetDeviceInfo(hLDevice,&deviceInfo);
	XERR_CHECK_RAISE_S((status == XSTATUS_OK), status, XDEVMAN_ERR_INVALID_PARAM);

    if(deviceInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM) 
    {
        status = XDEVMAN_ERR_INVALID_PARAM;
    }

	XERR_CHECK_RAISE_S((deviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE),
		status,
		XDEVMAN_ERR_INVALID_PARAM);

    if(status == X_OK)
    {
        *SizeInKB = tmpfs_storage_info.mount_size;
    }
XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Device type = %d", status, deviceInfo.deviceType);
	return status;
}


void XDEV_DISCOVERY_MainFunc (void* pData)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_MainFunc)

    XSTATUS status = XDEVMAN_ERR_NOT_LOCKED;

    XDEBUG_APIENTER_0(0u, " ");

    if(g_PvrTaskSemaphore!=XNULL)
    {
        status = X_NDS_OS_RequestSemaphore(g_PvrTaskSemaphore);
    	if(status == X_NDS_OS_STATUS_OK)
    	{
    	    status = XSTATUS_OK;
    	}
    }

    XDEBUG_ASSERT(status==XSTATUS_OK);
    
    /* Wait till the message queue is ready */
    XDEBUG_LOW_REPORT_1(0u, "Wait until the XDEV_DISCOVERY task is created! task_handle=0x%X ", XDev_Discovery_Task.hTask);
    while (!(XDEVMAN_TASK_IsReady(&XDev_Discovery_Task)))
    {
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}
    XDEBUG_LOW_REPORT_1(0u, "The XDEV_DISCOVERY task is runnning:)! task_handle=0x%X ", XDev_Discovery_Task.hTask);

    /*Dispatch the messages to the XDEVMAN*/
    XDEVMAN_TASK_Run(&XDev_Discovery_Task);
}

XSTATUS XDEV_DISCOVERY_ReceiveMessage(_in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_ReceiveMessage)
	XSTATUS status = XSTATUS_OK;

	if((msg==XNULL)	 || (msg->msg_class != E_XDEVMAN_MESSAGE_CLASS_DISCOVERY))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	/*For event profiling. Will save the start time before processing for a message starts.*/
	
	switch(msg->type)
	{
#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	case E_XDEV_DISCOVERY_MESSAGE_PROCESS_EVENT:
		status = XDEV_DISCOVERY_ProcessEvent((XCONMGR_MESSAGE *)(msg->info.l[0]));
		break;
#endif
	default:
	    XDEBUG_ERROR_1(0u, "Unknown message type received, type = %d",msg->type);
	
		break;
	}
	
	/*For event profiling. Will save the end time after a message is processed.*/
	
	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	return status;
}

static XSTATUS xdev_AddDevicesUser(XCHAR* pcUserName, 
									 XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,  
									 XDEVMAN_NATIVE_USER_CALLBACK cbkNotify, 
									 XULONG nUserData,
									 XDEVMAN_USER_HANDLE* phDeviceUser)
{
	XSTATUS stat = X_ERROR;
	int i;
	XDEVMAN_USER_HANDLE device_user_index = XDEVMAN_ILLEGAL_HANDLE;

    XDEBUG_DEFINE_FUNC(xdev_AddDevicesUser)

	if((pcUserName == XNULL) || (phDeviceUser == XNULL) ||
		(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF) ||
		(deviceType >= E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	device_user_index = XDEVMAN_ILLEGAL_HANDLE;

	for(i=0; i<=XDEVMAN_MAX_USERS; i++)
	{
		if(strncmp((char*)(pcUserName),(char*)(XDevman_Users[i].pUserName),XDEVMAN_MAX_USER_NAME_LENGTH)==0)
		{
		    device_user_index = i;
		    break;
		}
	}
	if(device_user_index == XDEVMAN_ILLEGAL_HANDLE)
	{
    	for(i=0; i<XDEVMAN_MAX_USERS; i++)
    	{
    		if(XDevman_Users[i].hUser == XDEVMAN_ILLEGAL_HANDLE)
    		{
    		    device_user_index = i;
    		    break;
    		}
    	}
    }
    if( (device_user_index != XDEVMAN_ILLEGAL_HANDLE) && (device_user_index < XDEVMAN_MAX_USERS))
    {
        XDevman_Users[device_user_index].hUser = device_user_index;
        strncpy(XDevman_Users[device_user_index].pUserName, (char*)pcUserName, XDEVMAN_MAX_USER_NAME_LENGTH);
        XDevman_Users[device_user_index].notifyFunc = cbkNotify;
        XDevman_Users[device_user_index].nData = nUserData;
        XDevman_Users[device_user_index].bIsXtvClient=XTRUE;

        if(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL)
        {
            for(i=E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF+1; i<E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST;i++)
            {
                XDevman_Users[device_user_index].NotifyDeviceTypes[i]=XTRUE;
            }
        }
        else
        {
            XDevman_Users[device_user_index].NotifyDeviceTypes[deviceType]=XTRUE;
        }
        *phDeviceUser = device_user_index;
        stat = X_OK;
    }
    
	return stat;
}

PUBFUNC void XDEVMAN_Lock(XSTATUS* pStatus, XSTATUS* pCommonStatus)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_Lock)

	int os_stat = X_NDS_OS_STATUS_OK;

	*pStatus = XDEVMAN_ERR_NOT_LOCKED;

	if(XDevmanSemaphore!=XNULL)
	{
		if((SemaphoreCount==0) || (SemaphoreLockingThreadID != X_NDS_OS_Get_Task_Handle()))
		{
			os_stat = X_NDS_OS_RequestSemaphore(XDevmanSemaphore);
			if(X_NDS_OS_STATUS_OK == os_stat)
			{
				SemaphoreLockingThreadID = X_NDS_OS_Get_Task_Handle();
				SemaphoreCount++;
				*pStatus = X_OK;
			}
		}
		else /*if ((SemaphoreCount!=0) && (SemaphoreLockingThreadID == X_NDS_OS_Get_Task_Handle()))*/
		{
			SemaphoreCount++;
			*pStatus = X_OK;
		}
	}
	XDEBUG_ASSERT(*pStatus==X_OK);

	if((*pStatus != X_OK) && (*pCommonStatus == X_OK))
	{
		*pCommonStatus = *pStatus;
	}
}

PUBFUNC  void XDEVMAN_Unlock(XSTATUS* pStatus)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_Unlock)
	int os_stat = X_NDS_OS_STATUS_OK;

	if((*pStatus ==X_OK))
	{
		if(XDevmanSemaphore!=XNULL)
		{
			if(SemaphoreLockingThreadID != X_NDS_OS_Get_Task_Handle())
			{
				*pStatus = XDEVMAN_ERR_INVALID_PARAM;
			}
			else if(SemaphoreCount>0)
			{
				SemaphoreCount--;
				if(SemaphoreCount == 0)
				{
					SemaphoreLockingThreadID = 0xFFFFFFFF;
					os_stat = X_NDS_OS_ReleaseSemaphore(XDevmanSemaphore);

					if(X_NDS_OS_STATUS_OK == os_stat)
					{
						/* in case of additional unlocks we do not want release the semaphore one more time*/
						*pStatus = XDEVMAN_ERR_NOT_LOCKED;
					}
				}
				else
				{
					*pStatus = XDEVMAN_ERR_NOT_LOCKED;
				}
			}
			else
			{
				*pStatus = XDEVMAN_ERR_INVALID_PARAM;
			}
		}
		XDEBUG_ASSERT(*pStatus==XDEVMAN_ERR_NOT_LOCKED);
	}
}

static XSTATUS xdev_MountTmpFileSystem(void)
{
    XSTATUS xstatus = X_OK;
    STATUS status = OK;
    STORAGE_PARTITIONS_INFO partition_info;
    FS_MOUNT_OPTIONS_INFO mount_data;
    ULONG mount_flag = FS_MOUNT_OPTION_NONE;

    XDEBUG_DEFINE_FUNC(xdev_MountTmpFileSystem)

    if(strlen(XTVSER_TMPFS_PATH) >= XDEVMAN_MAX_DRIVE_LETTER_LENGTH)
    {
        xstatus = X_ERROR;
        XDEBUG_ERROR_1(0u, "invalid XTVSER_TMPFS_PATH=%s",XTVSER_TMPFS_PATH);
    }
    if(xstatus == X_OK)
    {
        /* Initialising all the local variables */
        memset(&partition_info, 0, sizeof(STORAGE_PARTITIONS_INFO));
        memset(&mount_data, 0, sizeof(FS_MOUNT_OPTIONS_INFO));

        /* Setting the size to mount data */
        strcpy((char *)tmpfs_storage_info.mount_path, (char *)XTVSER_TMPFS_PATH);
        tmpfs_storage_info.mount_path_len  = strlen((char *)XTVSER_TMPFS_PATH);
        tmpfs_storage_info.mount_size  = XTVSER_TMPFS_SIZE_KB;

        /* Storage type is TMPFS */
        partition_info.fs_type = OFS_STORAGE_TYPE_TMP_FS;
        /* Read and write flag for mount */
        mount_flag = FS_MOUNT_READ_WRITE;

        sprintf((char*)mount_data.size,"size=%dm", tmpfs_storage_info.mount_size/1024);
        /* As we are setting only size as option, i am setting flag to mem size */
        mount_data.options = FS_MOUNT_OPTION_MEM_SIZE;

        status = APIMountStoragePartition((UBYTE *)tmpfs_storage_info.mount_path, &partition_info, mount_flag, &mount_data);
        if(OK != status)
        {
            xstatus = X_ERROR;
            XDEBUG_ERROR_1(0u, "APIMountStoragePartition is failed with 0x%x",status);
        }
        else
        {
            /* Setting the size to mount data */
            strcpy((char *)ram_device.deviceSpec.diskInfo.driveLetter, (char *)tmpfs_storage_info.mount_path);
            ram_device.DeviceStates.DiskStates.PowerState = E_XDEVMAN_POWER_STATE_ON;
            ram_device.DeviceStates.DiskStates.ExclusiveState = E_XDEVMAN_EXCLUSIVE_FREE;
            ram_device.DeviceStates.DiskStates.ActivationState = XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE;

        }
    }
    XDEBUG_LOW_REPORT_3(0u, "mount path = [%s] : memory size = [%dm] status = [%d]", tmpfs_storage_info.mount_path, tmpfs_storage_info.mount_size/1024, status);
    return xstatus;
}


