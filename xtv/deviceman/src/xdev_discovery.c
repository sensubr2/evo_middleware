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
#include "xdev_discovery.h"
#include "deviceman_common.h"
#include "xdevman_task.h"
#include "xdev_factory.h"
#include "xtvtypes_new_xi64.h"
#include "xtv_event_profiling.h"
#if defined(XTVSER_ENABLE_PARTITION_MGMT) || defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
#include "osw_pnp.h"
#endif /*XTVSER_ENABLE_PARTITION_MGMT*/

#ifdef ENABLE_XTV_EVENT_PROFILING
extern EVENT_PROFILE XDEVDISCOVERY_EventProfile;
#endif

extern void *g_PvrTaskSemaphore;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _XDEV_DISCOVERY_MESSAGE
{
	E_XDEV_DISCOVERY_MESSAGE_NONE,
	E_XDEV_DISCOVERY_MESSAGE_PROCESS_EVENT,
	E_XDEV_DISCOVERY_MESSAGE_LAST
}XDEV_DISCOVERY_MESSAGE;

#ifdef XDEVMAN_CONNECTION_MANAGER_ON

typedef struct _XDEV_DISCOVERY_PHYSICAL_DEVICE
{
	XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice;
	XCHAR pcConnectionPoint[XCONMGR_MAX_USB_STR];
	XCHAR pcDevKey[XCONMGR_MAX_PATH];
	XDEVMAN_PHYSICAL_DEVICE_TYPE ePDeviceType;
	XBOOL isExtraInfoValid;
	XDEVMAN_PHYSICAL_DEVICE_SPECIFIC_INFO extraInfo;
	XDEVMAN_PHYSICAL_DEVICE_UNION deviceInfo;
}XDEV_DISCOVERY_PHYSICAL_DEVICE;


#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
static XDEV_DISCOVERY_PnP_DEVICE_INFO PnPDeviceInfo[XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES];
#endif
#if defined(XTVSER_ENABLE_PARTITION_MGMT) || defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
static XDEV_DISCOVERY_PARTITION_INFO discoveredPartitions [XDEVMAN_MAX_PARTITIONS];
PRVFUNC XSTATUS XDEV_DISCOVERY_CachePartitionInfo ( XDEV_DISCOVERY_PHYSICAL_DEVICE* pDevice );
#endif /*XTVSER_ENABLE_PARTITION_MGMT*/
#endif /*XDEVMAN_CONNECTION_MANAGER_ON*/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define XDEV_DISCOVERY_TASK_NAME                "XDEV_DISCOVERY_TASK"
#define XDEV_DISCOVERY_TASK_STACK_SIZE          4096
#ifdef _OS_COMP_TASK_DEF_H_
#if defined XTVSER_CONFIG_MW_OPENTV
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define XDEVMAN_DISCOVERY_PRIORITY X_NDS_OS_PRIORITY_90
#else
#define XDEVMAN_DISCOVERY_PRIORITY E_XTV_XDEV_DISCOVERY_TASK_PRIORITY
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
#elif defined XTVSER_CONFIG_PROJECT_MOR
#define XDEVMAN_DISCOVERY_PRIORITY X_NDS_OS_PRIORITY_88
#else
#error "INVALID CONFIG CHOSEN.Must Be XTVSER_CONFIG_PROJECT_MOR or XTVSER_CONFIG_MW_OPENTV"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#else
#if defined XTVSER_CONFIG_MW_OPENTV
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define XDEVMAN_DISCOVERY_PRIORITY X_NDS_OS_PRIORITY_74
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
#elif defined XTVSER_CONFIG_PROJECT_MOR
#define XDEVMAN_DISCOVERY_PRIORITY  X_NDS_OS_PRIORITY_88
#else
#error "INVALID CONFIG CHOSEN.Must Be XTVSER_CONFIG_PROJECT_MOR or XTVSER_CONFIG_MW_OPENTV"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#endif/*_OS_COMP_TASK_DEF_H_*/

/*currently we support only two connections through one USB port(USB&eSATA)in MOR tree. But only one gets activated*/
#ifdef XDEVMAN_CONNECTION_MANAGER_ON
#if defined XTVSER_CONFIG_MW_OPENTV
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define XDEVMAN_MAX_CONNECTION_POINTS 1
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
#elif defined XTVSER_CONFIG_PROJECT_MOR
#define XDEVMAN_MAX_CONNECTION_POINTS 2
#else
#error "INVALID CONFIG CHOSEN.Must Be XTVSER_CONFIG_PROJECT_MOR or XTVSER_CONFIG_MW_OPENTV"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#else
#define XDEVMAN_MAX_CONNECTION_POINTS 0  
#endif

#define XDEVMAN_FIRST_LEGAL_HANDLE_VALUE 0

#ifdef XTVSER_ENABLE_CI_EVERYWHERE
#define XTVFS_FILE_SYSTEM_PARTITION		4
#endif /*XTVSER_ENABLE_CI_EVERYWHERE*/

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
#if (XDEV_MAX_PRODUCT_NAME_LENGTH != XCONMGR_MAX_USB_STR)
#error "XDEV_MAX_PRODUCT_NAME_LENGTH is not equal to XCONMGR_MAX_USB_STR"
#endif

#if (XDEV_MAX_MANUFACTURER_LENGTH != XCONMGR_MAX_USB_STR)
#error "XDEV_MAX_MANUFACTURER_LENGTH is not equal to XCONMGR_MAX_USB_STR"
#endif

#if (XDEV_MAX_SERIAL_NUMBER_LENGTH != XCONMGR_MAX_USB_STR)
#error "XDEV_MAX_SERIAL_NUMBER_LENGTH is not equal to XCONMGR_MAX_USB_STR"
#endif

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#define NUM_OF_PARTITIONS_IN_EXT2_FS_SUPPORT 2
#endif
#endif

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XDEV)

static XDEVMAN_TASK XDev_Discovery_Task;

/* semaphore for access to device discovery stored info */
static void	*XDevDiscoverySemaphore = XNULL;		

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
static XDEV_DISCOVERY_PHYSICAL_DEVICE Discovered_P_Devices[XDEVMAN_MAX_CONNECTION_POINTS];
static XCONMGR_MESSAGE	cmMessage;

/*If Entry is occupied fill True in the array*/
static XBOOL LogicalDrives[XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES];

#endif


XBOOL XDevDiscoveryTerminating = XFALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

void XDEV_DISCOVERY_MainFunc (void* pData);

PRVFUNC void XDEV_DISCOVERY_Lock(XSTATUS* pStatus);

PRVFUNC void XDEV_DISCOVERY_Unlock(XSTATUS* pStatus);

XSTATUS XDEV_DISCOVERY_ReceiveMessage(_in_ XMSG *msg);

PRVFUNC XSTATUS XDEV_DISCOVERY_InitConnection(void);

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
PRVFUNC XSTATUS XDEV_DISCOVERY_SendMessage(_in_ XMSG* msg);

PRVFUNC XSTATUS XDEV_DISCOVERY_ProcessEvent(XCONMGR_MESSAGE* pcmMessage);

PRVFUNC void XDEV_DISCOVERY_DisplayEvent(XCONMGR_MESSAGE* pcmMessage);

PRVFUNC XSTATUS XDEV_DISCOVERY_DeviceConnected(XCONMGR_MESSAGE* pcmMessage);

PRVFUNC XSTATUS XDEV_DISCOVERY_DeviceDisconnected(XCONMGR_MESSAGE* pcmMessage);

PRVFUNC XSTATUS XDEV_DISCOVERY_FindEntryByConnectionPoint(XCHAR* pcConnectionPoint,
	XDEV_DISCOVERY_PHYSICAL_DEVICE** ppDevice);

PRVFUNC XSTATUS XDEV_DISCOVERY_NotifyDeviceDisconnection(XDEV_DISCOVERY_PHYSICAL_DEVICE* pDevice);

PRVFUNC XDEVMAN_PHYSICAL_DEVICE_TYPE XDEV_DISCOVERY_ConvertDescriptorToType(int nDeviceDescriptor);

PRVFUNC XSTATUS XDEV_DISCOVERY_FindEntryByKey(XCHAR* pcDevKey, 
	XDEV_DISCOVERY_PHYSICAL_DEVICE** ppDevice);

PRVFUNC XSTATUS XDEV_DISCOVERY_FindFreeEntry(XDEV_DISCOVERY_PHYSICAL_DEVICE** ppDevice);

PRVFUNC XDEVMAN_MASS_STORAGE_MEDIA_TYPE XDEV_DISCOVERY_ConvertDescriptorToMediaType(int nDeviceDescriptor);

PRVFUNC XSTATUS XDEV_DISCOVERY_ProcessExtraInfo(XDEV_DISCOVERY_PHYSICAL_DEVICE* pDevice, 
	XCONMGR_EXTRAINFO* pInfo, int nLength);

PRVFUNC XSTATUS XDEV_DISCOVERY_FreeEntry(XDEV_DISCOVERY_PHYSICAL_DEVICE* pDevice);

PRVFUNC XSTATUS XDEV_DISCOVERY_GetNextLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_HANDLE* handle);


#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XSTATUS XDEV_DISCOVERY_Init(void)
{
	XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_Init)
	int os_status = X_NDS_OS_STATUS_OK;
	XSTATUS status = XSTATUS_OK;
    int LDcounter;
	XDEBUG_LOW_REPORT_0(0u, "initialization started!");

	if(status == XSTATUS_OK)
	{
		XDevDiscoveryTerminating = XFALSE;
#ifdef XDEVMAN_CONNECTION_MANAGER_ON

		for(LDcounter=0; LDcounter<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;LDcounter++)
		{
			LogicalDrives[LDcounter] = XFALSE;
		}
#endif
	}
	if(status == XSTATUS_OK)
	{
		XDev_Discovery_Task.IsInitiated = XFALSE;
		XDev_Discovery_Task.MessageHandler=XDEV_DISCOVERY_ReceiveMessage;
		status = XDEVMAN_TASK_Init(XDEV_DISCOVERY_TASK_NAME, XDEVMAN_DISCOVERY_PRIORITY,
			XDEV_DISCOVERY_TASK_STACK_SIZE, XDEV_DISCOVERY_MainFunc, &XDev_Discovery_Task);
	}

	if(status == XSTATUS_OK)
	{
		/* create semaphore, not locked */
		os_status = X_NDS_OS_CreateSemaphore(&(XDevDiscoverySemaphore), 1);
		if(os_status == X_NDS_OS_STATUS_FAIL)
		{
			XDEBUG_ASSERT_ZERO("Semaphore creation failed!!!");
			status = XDEVMAN_ERR_INIT_FAILURE;
		}
	}

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	if(status == XSTATUS_OK)
	{
		int i =0;
		for(i=0; i<XDEVMAN_MAX_CONNECTION_POINTS && status == XSTATUS_OK; i++)
		{
			status = XDEV_DISCOVERY_FreeEntry(&(Discovered_P_Devices[i]));
		}
	}
#endif

	if(status == XSTATUS_OK)
	{
		while(!XDEVMAN_TASK_IsRunning(&XDev_Discovery_Task))
		{
			XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec ()/2);
			X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
			XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");
			//should add here timeout in ticks
		}
	}

	XDEBUG_LOW_REPORT_1(0u, "initialization finished, status = %d!", status);
	XDEBUG_ASSERT(!X_IS_ERR(status));
	return status;

}

XSTATUS XDEV_DISCOVERY_Term(void)
{
	XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_Init)
	XSTATUS status = XSTATUS_OK;

	XDevDiscoveryTerminating = XTRUE;
#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	XDEBUG_EXTBEFORE_0(0u, "XMW_CONMGR_Close");
	XMW_CONMGR_Close();
	XDEBUG_EXTAFTER_0(0u, "XMW_CONMGR_Close");
#endif
	if(!XDevDiscoverySemaphore)
	{
		X_NDS_OS_ReleaseSemaphore(XDevDiscoverySemaphore);
	}
/* In HDI platform, while performing thermal shutdown task termination causes crash. So avoiding 
   the task termination here. Refer CQ990214 for sequence */	
#if 0
	status = XDEVMAN_TASK_Term(&XDev_Discovery_Task);
#endif /*#if 0*/ 
	return status;
}

XSTATUS XDEV_DISCOVERY_GetDeviceType(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
									 XDEVMAN_PHYSICAL_DEVICE_TYPE* pPDeviceType)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_GetDeviceType)
	XSTATUS status = XSTATUS_OK;
#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	int i =0;
#endif

	if((pPDeviceType==XNULL) || (hPDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*pPDeviceType = E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF;

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	for(i=0; i<XDEVMAN_MAX_CONNECTION_POINTS && status == XSTATUS_OK;i++)
	{
		if(Discovered_P_Devices[i].hPDevice == hPDevice)
		{
			*pPDeviceType = Discovered_P_Devices[i].ePDeviceType;
			break;
		}
	}
#endif

	if((status == XSTATUS_OK)&&(*pPDeviceType == E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF))
	{
		status = XDEVMAN_ERR_NOT_FOUND;
	}

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	/* No asserts here. Device can be removed already, when information about it is asked*/
	return status;
}

XSTATUS XDEV_DISCOVERY_GetDeviceInfo(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
									 XBOOL* pIsExtraInfoValid,
									 XDEVMAN_PHYSICAL_DEVICE_SPECIFIC_INFO* pExtraInfo,
									 XDEVMAN_PHYSICAL_DEVICE_UNION* pPDeviceInfo)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_GetDeviceInfo)
	XSTATUS status = XSTATUS_OK;
	XBOOL bFound = XFALSE;
#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	int i =0;
#endif

	if((pPDeviceInfo==XNULL) || (hPDevice == XDEVMAN_ILLEGAL_HANDLE) || 
		(pIsExtraInfoValid == XNULL) || (pExtraInfo == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*pIsExtraInfoValid = XFALSE;

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	for(i=0; i<XDEVMAN_MAX_CONNECTION_POINTS && status == XSTATUS_OK;i++)
	{
		if(Discovered_P_Devices[i].hPDevice == hPDevice)
		{
			/* Later the device specific code can be moved to the device specific file */
			strncpy((char*)pPDeviceInfo->massStorage.pcDeviceName, (char*)Discovered_P_Devices[i].deviceInfo.massStorage.pcDeviceName, XDEV_DEVICE_NAME_LENGTH);
			pPDeviceInfo->massStorage.nSectorSize = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorSize;
			pPDeviceInfo->massStorage.nSectorsNumberHi = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorsNumberHi;
			pPDeviceInfo->massStorage.nSectorsNumberLo = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorsNumberLo;
			pPDeviceInfo->massStorage.bInternalDevice = Discovered_P_Devices[i].deviceInfo.massStorage.bInternalDevice;
			pPDeviceInfo->massStorage.eMediaType = Discovered_P_Devices[i].deviceInfo.massStorage.eMediaType;

			if(Discovered_P_Devices[i].isExtraInfoValid == XTRUE)
			{
				*pIsExtraInfoValid = XTRUE;

				pExtraInfo->busType = Discovered_P_Devices[i].extraInfo.busType;

				switch(Discovered_P_Devices[i].extraInfo.busType)
			{
					case E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_USB:
					{
						pExtraInfo->info.usbInfo.nVendorId = Discovered_P_Devices[i].extraInfo.info.usbInfo.nVendorId;
						pExtraInfo->info.usbInfo.nProductId = Discovered_P_Devices[i].extraInfo.info.usbInfo.nProductId;
						strncpy(pExtraInfo->info.usbInfo.pProductName, Discovered_P_Devices[i].extraInfo.info.usbInfo.pProductName, XDEV_MAX_PRODUCT_NAME_LENGTH);
						strncpy(pExtraInfo->info.usbInfo.pManufacturer, Discovered_P_Devices[i].extraInfo.info.usbInfo.pManufacturer, XDEV_MAX_MANUFACTURER_LENGTH);
						strncpy(pExtraInfo->info.usbInfo.pSerialNumber, Discovered_P_Devices[i].extraInfo.info.usbInfo.pSerialNumber, XDEV_MAX_SERIAL_NUMBER_LENGTH);
					}
					break;
#ifdef XTVSER_CONFIG_PROJECT_MOR
					case E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_ESATA:
					{
						strncpy(pExtraInfo->info.esataInfo.pModelNumber, Discovered_P_Devices[i].extraInfo.info.esataInfo.pModelNumber, XDEV_MAX_PRODUCT_NAME_LENGTH);
						strncpy(pExtraInfo->info.esataInfo.pSerialNumber, Discovered_P_Devices[i].extraInfo.info.esataInfo.pSerialNumber, XDEV_MAX_SERIAL_NUMBER_LENGTH);
					}
					break;
#endif /* XTVSER_CONFIG_PROJECT_MOR */
					default:
						break;
				}
			}
			bFound = XTRUE;
			break;
		}
	}
#endif

	if((status == XSTATUS_OK)&&(bFound == XFALSE))
	{
		status = XDEVMAN_ERR_NOT_FOUND;
	}

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	/* No asserts here. Device can be removed already, when information about it is asked*/
	return status;
}

XSTATUS XDEV_DISCOVERY_GetLogicalDevices(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice, 
										 XDEV_DISCOVERY_LOGICAL_DEVICE * pLDevices, 
										 int* pDevicesNumber)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_GetLogicalDevices)
	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	int i = 0;
	XULONG sectorSize,numSectorsLow,numSectorsHigh;
	XUCHAR *phyDeviceName = XNULL, *logicalDeviceName = XNULL;
	XUSHORT numOfPartitions, partitionCounter = 0;
#endif

	/* the function should create new handles for new logical devices only 
	For the old ones the information should be stored and the same handles 
	should be returned to device manager.*/

	if((pLDevices==XNULL) || (pDevicesNumber==XNULL) ||(hPDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEV_DISCOVERY_Lock(&lock_status);

	*pDevicesNumber = 0;

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	for(i=0; i<XDEVMAN_MAX_CONNECTION_POINTS && status == XSTATUS_OK;i++)
	{
		if(Discovered_P_Devices[i].hPDevice == hPDevice)
		{
			/* in phase 1 there is only one logical device per a physiscal device. Just copy information.
			Later the required information should be received from middleware for every logical device 
			The interaction with middleware and data storage can be moved to the device specific file then*/
			phyDeviceName = (XUCHAR*)Discovered_P_Devices[i].deviceInfo.massStorage.pcDeviceName;
			//For android platform the storage helper is yet to be completed, following code should be handled properly once 
			//Android's storage helper part is ready
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM

			XDEBUG_LOW_REPORT_2(0u, "found device:%d at indx:%d", hPDevice, i);
			
			strncpy((char*)pLDevices[*pDevicesNumber].pPDeviceName,(char*)phyDeviceName, XDEV_DEVICE_NAME_LENGTH);
			strncpy((char*)pLDevices[*pDevicesNumber].pcDeviceName,(char*)Discovered_P_Devices[i].deviceInfo.massStorage.pcDeviceName, XDEV_DEVICE_NAME_LENGTH);
			strncpy((char*)pLDevices[*pDevicesNumber].expDiskInfo.pPDeviceName,(char*)phyDeviceName,XDEV_DEVICE_NAME_LENGTH);
			pLDevices[*pDevicesNumber].expDiskInfo.nSectorSize = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorSize;
			pLDevices[*pDevicesNumber].expDiskInfo.nNumberSectorsHi = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorsNumberHi;
			pLDevices[*pDevicesNumber].expDiskInfo.nNumberSectorsLo = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorsNumberLo;
			pLDevices[*pDevicesNumber].deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION;
			XDEBUG_LOW_REPORT_0(0u, "FSCHECK> Adding logical device of type EXT2");
			pLDevices[*pDevicesNumber].lDeviceFsType = XDEVMAN_FILE_SYSTEM_TYPE_EXT2;
			(*pDevicesNumber)++;

			XDEV_DISCOVERY_Unlock(&lock_status);
			return XSTATUS_OK;
#else
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
			status = XDEV_DISCOVERY_GetPartitions( hPDevice,&numOfPartitions,XNULL );
			/*If no of partitions is 0 then create a dummy logical device and post foreign disk to engine*/
			if ( (status == XSTATUS_OK ) && ( numOfPartitions != NUM_OF_PARTITIONS_IN_EXT2_FS_SUPPORT))
			{
#ifdef ENABLE_EXT2_FOR_DVRLITE            
				status = XDEV_DISCOVERY_GetNextLogicalDeviceHandle(&(pLDevices[*pDevicesNumber].hLDevice));
				pLDevices[*pDevicesNumber].lDeviceFsType = XDEVMAN_FILE_SYSTEM_TYPE_EXT2;
				if((Discovered_P_Devices[i].deviceInfo.massStorage.bInternalDevice == XTRUE) && 
					(Discovered_P_Devices[i].deviceInfo.massStorage.eMediaType == E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_FLASH))
				{
					pLDevices[*pDevicesNumber].deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL;
				}
				else
				{
					pLDevices[*pDevicesNumber].deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION;
				}
				strncpy((char*)pLDevices[*pDevicesNumber].pPDeviceName,(char*)phyDeviceName, XDEV_DEVICE_NAME_LENGTH);
				strncpy((char*)pLDevices[*pDevicesNumber].pcDeviceName,(char*)Discovered_P_Devices[i].deviceInfo.massStorage.pcDeviceName, XDEV_DEVICE_NAME_LENGTH);
				strncpy((char*)pLDevices[*pDevicesNumber].expDiskInfo.pPDeviceName,(char*)phyDeviceName,XDEV_DEVICE_NAME_LENGTH);
				pLDevices[*pDevicesNumber].expDiskInfo.nSectorSize = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorSize;
				pLDevices[*pDevicesNumber].expDiskInfo.nNumberSectorsHi = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorsNumberHi;
				pLDevices[*pDevicesNumber].expDiskInfo.nNumberSectorsLo = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorsNumberLo;
				(*pDevicesNumber)++;                             
				status = XDEV_DISCOVERY_GetNextLogicalDeviceHandle(&(pLDevices[*pDevicesNumber].hLDevice));
				pLDevices[*pDevicesNumber].lDeviceFsType = XDEVMAN_FILE_SYSTEM_TYPE_XTVFS;
#else
				pLDevices[*pDevicesNumber].hLDevice = 0;
				pLDevices[*pDevicesNumber].lDeviceFsType = XDEVMAN_FILE_SYSTEM_TYPE_UNSUPPORTED;
#endif                
				if((Discovered_P_Devices[i].deviceInfo.massStorage.bInternalDevice == XTRUE) && 
					(Discovered_P_Devices[i].deviceInfo.massStorage.eMediaType == E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_FLASH))
				{
					pLDevices[*pDevicesNumber].deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL;
				}
				else
				{
					pLDevices[*pDevicesNumber].deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION;
				}
				strncpy((char*)pLDevices[*pDevicesNumber].pPDeviceName,(char*)phyDeviceName, XDEV_DEVICE_NAME_LENGTH);
				strncpy((char*)pLDevices[*pDevicesNumber].pcDeviceName,(char*)Discovered_P_Devices[i].deviceInfo.massStorage.pcDeviceName, XDEV_DEVICE_NAME_LENGTH);
				strncpy((char*)pLDevices[*pDevicesNumber].expDiskInfo.pPDeviceName,(char*)phyDeviceName,XDEV_DEVICE_NAME_LENGTH);
				pLDevices[*pDevicesNumber].expDiskInfo.nSectorSize = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorSize;
				pLDevices[*pDevicesNumber].expDiskInfo.nNumberSectorsHi = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorsNumberHi;
				pLDevices[*pDevicesNumber].expDiskInfo.nNumberSectorsLo = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorsNumberLo;
				(*pDevicesNumber)++;

				XDEV_DISCOVERY_Unlock(&lock_status);
				return XSTATUS_OK;
			}
#else 
			sectorSize = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorSize;
			numSectorsHigh = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorsNumberHi;
			numSectorsLow = Discovered_P_Devices[i].deviceInfo.massStorage.nSectorsNumberLo;
			logicalDeviceName = (XUCHAR*)Discovered_P_Devices[i].deviceInfo.massStorage.pcDeviceName;
			numOfPartitions = 1;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
#endif /*XTVSER_ENABLE_ANDROID_PLATFORM*/

			for ( partitionCounter = 0;partitionCounter<numOfPartitions;partitionCounter++ )
			{
				status = XDEV_DISCOVERY_GetNextLogicalDeviceHandle(&(pLDevices[*pDevicesNumber].hLDevice));
				if(status != XSTATUS_OK)
				{
					XDEBUG_ERROR_1(0u, "No free Logical device handles.Status = %d", status);
					break;
				}
#if defined(XTVSER_ENABLE_PARTITION_MGMT) || defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
				sectorSize = discoveredPartitions[*pDevicesNumber].sectorSizeInBytes;
				numSectorsHigh = discoveredPartitions[*pDevicesNumber].nNumberSectorsHi;
				numSectorsLow = discoveredPartitions[*pDevicesNumber].nNumberSectorsLow;
				logicalDeviceName = discoveredPartitions[*pDevicesNumber].logicalDeviceName;
				pLDevices[*pDevicesNumber].lDeviceFsType = discoveredPartitions[*pDevicesNumber].fileSysType;
#else
				pLDevices[*pDevicesNumber].lDeviceFsType = XDEVMAN_FILE_SYSTEM_TYPE_XTVFS;
#endif /* XTVSER_ENABLE_PARTITION_MGMT */
				if((Discovered_P_Devices[i].deviceInfo.massStorage.bInternalDevice == XTRUE) && 
					(Discovered_P_Devices[i].deviceInfo.massStorage.eMediaType == E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_FLASH))
				{
					pLDevices[*pDevicesNumber].deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL;
				}
				else
				{
					pLDevices[*pDevicesNumber].deviceType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION;
				}
				strncpy((char*)pLDevices[*pDevicesNumber].pPDeviceName,(char*)phyDeviceName, XDEV_DEVICE_NAME_LENGTH);
				strncpy((char*)pLDevices[*pDevicesNumber].pcDeviceName,(char*)logicalDeviceName, XDEV_DEVICE_NAME_LENGTH);
				strncpy((char*)pLDevices[*pDevicesNumber].expDiskInfo.pPDeviceName,(char*)phyDeviceName,XDEV_DEVICE_NAME_LENGTH);
				pLDevices[*pDevicesNumber].expDiskInfo.nSectorSize = sectorSize;
				pLDevices[*pDevicesNumber].expDiskInfo.nNumberSectorsHi = numSectorsHigh;
				pLDevices[*pDevicesNumber].expDiskInfo.nNumberSectorsLo = numSectorsLow;
				(*pDevicesNumber)++;
			}	
			break;
		}
	}
#endif /*XDEVMAN_CONNECTION_MANAGER_ON*/

	if((status == XSTATUS_OK) && (*pDevicesNumber == 0))
	{
		status = XDEVMAN_ERR_NOT_FOUND;
	}

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	XDEV_DISCOVERY_Unlock(&lock_status);

	/* device can be removed already from when function is called */
	return status;
}


void XDEV_DISCOVERY_MainFunc (void* pData)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_MainFunc)

    XSTATUS status = XDEVMAN_ERR_NOT_LOCKED;

    XDEBUG_LOW_REPORT_0(0u, " ");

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
	XULONG event=0;

	if((msg==XNULL)	 || (msg->msg_class != E_XDEVMAN_MESSAGE_CLASS_DISCOVERY))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	event = msg->type;

	/*For event profiling. Will save the start time before processing for a message starts.*/
	EVENT_PROFILE_SET_IN_TIME(XDEVDISCOVERY_EventProfile, event);
	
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

	EVENT_PROFILE_SET_OUT_TIME(XDEVDISCOVERY_EventProfile);
	
	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	return status;
}

PRVFUNC XSTATUS XDEV_DISCOVERY_InitConnection(void)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_InitConnection)
	XSTATUS status = XSTATUS_OK;

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
	XDEBUG_EXTBEFORE_0(0u, "XMW_CONMGR_Init");
	status = XMW_CONMGR_Init();
	XDEBUG_EXTAFTER_1(0u, "XMW_CONMGR_Init finished with status = %d", status);

	if(status != XSTATUS_OK)
	{
	    XDEBUG_ERROR_1(0u, "Connection manager failed to create fifo, status = %d",status);
		status = XDEVMAN_ERR_INIT_FAILURE;
	}
#endif
	return status;
}

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
PRVFUNC XSTATUS XDEV_DISCOVERY_SendMessage(_in_ XMSG* msg)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_SendMessage)

	if(XDEVMAN_TASK_IsRunning(&XDev_Discovery_Task))
	{
		return XDEVMAN_TASK_SendMessage(&XDev_Discovery_Task,msg);
	}
	else
	{
	    XDEBUG_ERROR_0(0u, "The XDEV_DISCOVERY task is not runnning, send message failed!");

		return XDEVMAN_WARN_NOT_RUNNING;
	}
}

XSTATUS X48_CONMGR_NotifyEvent(XCONMGR_MESSAGE *msg)
{
    XDEBUG_DEFINE_FUNC(X48_CONMGR_NotifyEvent)
	XMSG xmsg;

	XDEBUG_EAPIENTER_1(0u, "New CONMGR message is received 0x%x",msg);

	if(XDevDiscoveryTerminating == XFALSE)
	{
		if(msg!=XNULL)
		{
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND)

			XDEVMAN_InformDeviceConnection ( );
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
			memset(&xmsg,0,sizeof(XMSG));
			xmsg.msg_class = E_XDEVMAN_MESSAGE_CLASS_DISCOVERY;
			xmsg.type = E_XDEV_DISCOVERY_MESSAGE_PROCESS_EVENT;
			xmsg.info.l[0]=(XLONG)msg;
			XDEV_DISCOVERY_SendMessage(&xmsg);
		}
	}

	XDEBUG_EAPIEXIT_0(0u, "Finished");

	return XSTATUS_OK;
}

PRVFUNC XSTATUS XDEV_DISCOVERY_ProcessEvent(XCONMGR_MESSAGE* pcmMessage)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_ProcessEvent)
	XSTATUS status = XSTATUS_OK;

	if(pcmMessage==XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
/*    static XBOOL internal_notified = XFALSE;
    static XBOOL external_notified = XFALSE; 
    
    if(XFALSE == internal_notified) {
        if(strncmp(pcmMessage->device_name,"/dev/sda", strlen("/dev/sda")))  {
            strncpy(pcmMessage->device_name, "/dev/sda", strlen("/dev/sda"));
            pcmMessage->extra_len = sizeof(XCONMGR_EXTRAINFO);        
            ((XCONMGR_EXTRAINFO*)(pcmMessage->extra_info))->type = XCONMGR_EXINFO_USB_DEV;
            
            strncpy(((XCONMGR_EXTRAINFO*)(pcmMessage->extra_info))->info.esata_dev.modelNumber,
                "JK_SATA_MODEL",strlen("JK_SATA_MODEL")); 
            
            strncpy(((XCONMGR_EXTRAINFO*)(pcmMessage->extra_info))->info.esata_dev.serialNumber,
                "JK_SATA_SERIAL",strlen("JK_SATA_SERIAL")); 
        }
        else {
            XDEBUG_LOW_REPORT_0(0u,"internal HDD notification is success ");
        }
        internal_notified = XTRUE;
    }
    else if(XFALSE == external_notified) {
        strncpy(pcmMessage->device_name, "/dev/sdb", strlen("/dev/sdb"));
        pcmMessage->extra_len = sizeof(XCONMGR_EXTRAINFO);
        ((XCONMGR_EXTRAINFO*)(pcmMessage->extra_info))->type = XCONMGR_EXINFO_ESATA_DEV;
        ((XCONMGR_EXTRAINFO*)(pcmMessage->extra_info))->info.usb_dev.vendorId = 1234;
        ((XCONMGR_EXTRAINFO*)(pcmMessage->extra_info))->info.usb_dev.productId = 1515;
        strncpy(((XCONMGR_EXTRAINFO*)(pcmMessage->extra_info))->info.usb_dev.productName,
            "JK_USB_MODEL",strlen("JK_USB_MODEL")); 

        strncpy(((XCONMGR_EXTRAINFO*)(pcmMessage->extra_info))->info.usb_dev.manufacturer,
            "JK_USB_MODEL",strlen("JK_USB_MODEL")); 
        
        strncpy(((XCONMGR_EXTRAINFO*)(pcmMessage->extra_info))->info.usb_dev.serialNumber,
            "JK_USB_SERIAL",strlen("JK_USB_SERIAL")); 
        
        external_notified = XTRUE;
    }
    pcmMessage->dev_desc |= XCONMGR_DEV_MEDIA_HDD;
*/
	XDEV_DISCOVERY_DisplayEvent(pcmMessage);

	switch(pcmMessage->event)
	{
	case XCONMGR_DEV_ADD:
		/* 
		* Added following code in android case as there is a problem of DataProvider calls overlapping with device man
		* should be removed once storage manager for android is implemented
		*/
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*2);
#endif
		status = XDEV_DISCOVERY_DeviceConnected(pcmMessage);
		break;
	case XCONMGR_DEV_REMOVE:
		status = XDEV_DISCOVERY_DeviceDisconnected(pcmMessage);
		break;
	case XCONMGR_DEV_ERROR:
		XDEBUG_EXTBEFORE_1(0u, "XMW_CONMGR_FreeEvent, Connection manager message = 0x%x", pcmMessage);
		XMW_CONMGR_FreeEvent(pcmMessage) ;
		XDEBUG_EXTAFTER_0(0u, "XMW_CONMGR_FreeEvent");
		break;
	default:
		XDEBUG_ERROR_1(0u, "Unknown XCONMGR_EVENT = %d received!", pcmMessage->event);
		XDEBUG_ASSERT_ZERO("Unexpexted value!");
		status = XDEVMAN_ERR_INVALID_PARAM;
	}

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	XDEBUG_ASSERT(status == XSTATUS_OK);
	return status;
}

PRVFUNC void XDEV_DISCOVERY_DisplayEvent(XCONMGR_MESSAGE* pcmMessage)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_DisplayEvent)

	if(pcmMessage!=XNULL)
	{
		XDEBUG_LOW_REPORT_6(0u, "Device event received, Event = %d, Sysfs path = %s, Device = %s, Max_sect (hex)= %08x%08x, Sector_size = %d",
			pcmMessage->event, pcmMessage->sysfs_dev, pcmMessage->device_name, 
			pcmMessage->num_sect_hi, pcmMessage->num_sect_lo, pcmMessage->sect_size);
	}
}
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
PUBFUNC void* XDEV_DISCOVERY_RetrivePnpDeviceInfo ( XUSHORT phyDevHndl,XBOOL bIsDeviceAttach )
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_RetrivePnpDeviceInfo)

	if ( (phyDevHndl != XDEVMAN_ILLEGAL_HANDLE) && (phyDevHndl<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES) )
	{
		PnPDeviceInfo[phyDevHndl].action = (bIsDeviceAttach?XCONMGR_DEV_ADD:XCONMGR_DEV_REMOVE);
		return &PnPDeviceInfo[phyDevHndl];
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0U,"Invalid device handle[%d]", phyDevHndl);
		return XNULL;
	}
}

#endif

PRVFUNC XSTATUS XDEV_DISCOVERY_DeviceConnected(XCONMGR_MESSAGE* pcmMessage)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_DeviceConnected)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEV_DISCOVERY_PHYSICAL_DEVICE* pDevice = XNULL;
	XMSG msg;
	XBOOL is_supported = XFALSE;
	

	if(pcmMessage==XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEV_DISCOVERY_Lock(&lock_status);

	XDEBUG_HIGH_REPORT_0(0u, "Device connection started.");

	
	/*Check if the inserted device is USB tuner*/
	if ( (pcmMessage->dev_desc & XCONMGR_DEV_TUNER) != 0 )
	{
		memset ( &cmMessage,0, sizeof(cmMessage) );
		memcpy ( &cmMessage,pcmMessage, sizeof(cmMessage));
		XMW_CONMGR_FreeEvent (pcmMessage);		
		/*send message to dev man*/
		memset(&msg,0,sizeof(XMSG));
		msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_DISCOVERY;
		msg.type = E_XDEVMAN_MESSAGE_DEVICE_CONNECTED;
		msg.info.l[0]=(XLONG)E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_TUNER;
		msg.info.l[1]=(XLONG)&cmMessage;
		status = XDEVMAN_SendMessage(&msg);				
	}
	else
	{
	/*find entry per connection point*/
	if(status == XSTATUS_OK)
	{
		status = XDEV_DISCOVERY_FindEntryByConnectionPoint((XCHAR*)(pcmMessage->usb_port), &pDevice);

		if((status == XSTATUS_OK) && (pDevice !=XNULL))
		{
			/*send disconnection message to dev man*/
			XDEBUG_ERROR_1(0u, "Device found on the same connection point, device handle = %d! Try to remove.",
				pDevice->hPDevice);

			status = XDEV_DISCOVERY_NotifyDeviceDisconnection(pDevice);

			/* Just print error if occured, ignore it later - we need to free the entry any case*/
			if(status != XSTATUS_OK)
			{
				XDEBUG_ERROR_2(0u, "XDEV_DISCOVERY_NotifyDeviceDisconnection retruned error = %d, for device = %d",
					status, pDevice->hPDevice);
			}

			/*remove the old device from the list*/

			status = XDEV_DISCOVERY_FreeEntry(pDevice);

			pDevice = XNULL;
		}
		else
		{
			pDevice = XNULL;
			status = XSTATUS_OK;
		}
	}

	/*Check if device type is supported*/
	if(status == XSTATUS_OK)
	{
		is_supported = XDEV_FACTORY_IsSupported(XDEV_DISCOVERY_ConvertDescriptorToType(pcmMessage->dev_desc));
		if(is_supported == XFALSE)
		{
			status = XDEVMAN_ERR_NOT_SUPPORTED;
		}
	}

	/*find a free entry*/
	if(status == XSTATUS_OK)
	{
		status = XDEV_DISCOVERY_FindFreeEntry(&pDevice);
	}
	
	if(status == XSTATUS_OK)
	{
		/*Copy information*/
		strncpy((char*)pDevice->pcConnectionPoint, (char*)pcmMessage->usb_port, XCONMGR_MAX_USB_STR);
		pDevice->ePDeviceType = XDEV_DISCOVERY_ConvertDescriptorToType(pcmMessage->dev_desc);
		strncpy((char*)pDevice->deviceInfo.massStorage.pcDeviceName, (char*)pcmMessage->device_name, XDEV_DEVICE_NAME_LENGTH);
		strncpy((char*)pDevice->pcDevKey, (char*)pcmMessage->sysfs_dev, XCONMGR_MAX_PATH);
		pDevice->deviceInfo.massStorage.nSectorSize = pcmMessage->sect_size;
		pDevice->deviceInfo.massStorage.nSectorsNumberHi = pcmMessage->num_sect_hi;
		pDevice->deviceInfo.massStorage.nSectorsNumberLo = pcmMessage->num_sect_lo;
		pDevice->deviceInfo.massStorage.bInternalDevice =  ((pcmMessage->dev_desc & XCONMGR_DEV_INTERNAL)!=0)?XTRUE:XFALSE;
		pDevice->deviceInfo.massStorage.eMediaType = XDEV_DISCOVERY_ConvertDescriptorToMediaType(pcmMessage->dev_desc);
		pDevice->isExtraInfoValid = XFALSE;

		if(pcmMessage->extra_len>0)
		{
			status = XDEV_DISCOVERY_ProcessExtraInfo(pDevice, (XCONMGR_EXTRAINFO*)(pcmMessage->extra_info), pcmMessage->extra_len);
		}
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
		PnPDeviceInfo[pDevice->hPDevice].bus_type = pcmMessage->extra_info->type;
		PnPDeviceInfo[pDevice->hPDevice].device_no = pcmMessage->device_no;


	
		if (pcmMessage->dev_desc & XCONMGR_DEV_REMOVABLE !=  0)
		{
			if (( pcmMessage->dev_desc & XCONMGR_DEV_MEDIA_FLASH != 0 ) || ( pcmMessage->dev_desc & XCONMGR_DEV_MEDIA_HDD != 0 ) )
			{
					PnPDeviceInfo[pDevice->hPDevice].device_type = XCONMGR_DEV_REMOVABLE;
			}
		}
#endif			
		/*Free CM message*/
		XDEBUG_EXTBEFORE_1(0u, "XMW_CONMGR_FreeEvent, Connection manager message = 0x%x", pcmMessage);
		XMW_CONMGR_FreeEvent (pcmMessage);
		XDEBUG_EXTAFTER_0(0u, "XMW_CONMGR_FreeEvent");
#if defined(XTVSER_ENABLE_PARTITION_MGMT) || defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
		status = XDEV_DISCOVERY_CachePartitionInfo ( pDevice );
#endif /*XTVSER_ENABLE_PARTITION_MGMT*/
	}

	if(status == XSTATUS_OK)
	{
		/*send message to dev man*/
		memset(&msg,0,sizeof(XMSG));
		msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
		msg.type = E_XDEVMAN_MESSAGE_DEVICE_CONNECTED;
		msg.info.l[0]=(XLONG)pDevice->hPDevice;
		status = XDEVMAN_SendMessage(&msg);
	}

	if(status == XDEVMAN_ERR_NOT_SUPPORTED)
	{
		/* We should just ignore the not supported device */
		status = XSTATUS_OK;
	}
	}
	XDEBUG_HIGH_REPORT_1(0u, "Device connection finished, status = %d.", status);

	XDEV_DISCOVERY_Unlock(&lock_status);

	XDEBUG_ASSERT(status == XSTATUS_OK);
	return status;
}

PRVFUNC XSTATUS XDEV_DISCOVERY_ProcessExtraInfo(XDEV_DISCOVERY_PHYSICAL_DEVICE* pDevice, 
												XCONMGR_EXTRAINFO* pInfo, 
												int nLength)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_ProcessExtraInfo)
	XSTATUS status = XSTATUS_OK;

	if((pDevice==XNULL) || (pInfo == XNULL) || (nLength == 0))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	pDevice->isExtraInfoValid = XFALSE;

	switch (pInfo->type)
	{
		case XCONMGR_EXINFO_USB_DEV:
		{
			XDEBUG_LOW_REPORT_7(0u, "Received extra info for device handle = %d, Info type = %d, VendorId = %d, ProductId = %d, \
							Product name = %s, Manufacturer = %s, Serial Number = %s", pDevice->hPDevice, pInfo->type,
							pInfo->info.usb_dev.vendorId, pInfo->info.usb_dev.productId, pInfo->info.usb_dev.productName,
							pInfo->info.usb_dev.manufacturer, pInfo->info.usb_dev.serialNumber);

			pDevice->extraInfo.busType = E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_USB;
			pDevice->extraInfo.info.usbInfo.nVendorId = pInfo->info.usb_dev.vendorId;
			pDevice->extraInfo.info.usbInfo.nProductId = pInfo->info.usb_dev.productId;
			strncpy(pDevice->extraInfo.info.usbInfo.pProductName, (char*)pInfo->info.usb_dev.productName, XDEV_MAX_PRODUCT_NAME_LENGTH);
			strncpy(pDevice->extraInfo.info.usbInfo.pManufacturer, (char*)pInfo->info.usb_dev.manufacturer, XDEV_MAX_MANUFACTURER_LENGTH);
			strncpy(pDevice->extraInfo.info.usbInfo.pSerialNumber, (char*)pInfo->info.usb_dev.serialNumber, XDEV_MAX_SERIAL_NUMBER_LENGTH);
			pDevice->isExtraInfoValid = XTRUE;
		}
			break;
#ifdef XTVSER_CONFIG_PROJECT_MOR
		case XCONMGR_EXINFO_ESATA_DEV:
		{
			pDevice->extraInfo.busType = E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_ESATA;

			strncpy(pDevice->extraInfo.info.esataInfo.pModelNumber, (char*)pInfo->info.esata_dev.modelNumber, XDEV_MAX_PRODUCT_NAME_LENGTH);
			strncpy(pDevice->extraInfo.info.esataInfo.pSerialNumber,(char*)pInfo->info.esata_dev.serialNumber, XDEV_MAX_SERIAL_NUMBER_LENGTH);
			pDevice->isExtraInfoValid = XTRUE;
		}
		break;
#endif /* XTVSER_CONFIG_PROJECT_MOR */	
		default:
			XDEBUG_ASSERT_ZERO("Unexpected extra info!!!");
			status = XDEVMAN_ERR_NOT_SUPPORTED;
			break;
	}

	return status;
}

PRVFUNC XSTATUS XDEV_DISCOVERY_DeviceDisconnected(XCONMGR_MESSAGE* pcmMessage)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_DeviceDisconnected)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEV_DISCOVERY_PHYSICAL_DEVICE* pDevice = XNULL;

	if(pcmMessage==XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEV_DISCOVERY_Lock(&lock_status);
	if ( (pcmMessage->dev_desc & XCONMGR_DEV_TUNER) != 0 )
	{
		XMSG msg;
		
		memset ( &cmMessage,0, sizeof(cmMessage) );
		memcpy ( &cmMessage,pcmMessage, sizeof(cmMessage));
		XMW_CONMGR_FreeEvent (pcmMessage);

		/*send message to dev man*/
		memset(&msg,0,sizeof(XMSG));
		msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_DISCOVERY;
		msg.type = E_XDEVMAN_MESSAGE_DEVICE_DISCONNECTED;
		msg.info.l[0]=(XLONG)E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_TUNER;
		msg.info.l[1]=(XLONG)&cmMessage;
		status = XDEVMAN_SendMessage(&msg); 			
	}	
	else
	{
		/*find the disconnected device by a key*/
		if(status == XSTATUS_OK)
		{
			status = XDEV_DISCOVERY_FindEntryByKey((XCHAR*)(pcmMessage->sysfs_dev), &pDevice);

			if((status == XSTATUS_OK) && (pDevice != XNULL))
			{
				/*send disconnection message to dev man*/
				status = XDEV_DISCOVERY_NotifyDeviceDisconnection(pDevice);

				/* Just print error if occured, ignore it later - we need to free the entry any case*/
				if(status != XSTATUS_OK)
				{
					XDEBUG_ERROR_2(0u, "XDEV_DISCOVERY_NotifyDeviceDisconnection returned error = %d, for device = %d",
						status, pDevice->hPDevice);
				}
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT				
				PnPDeviceInfo[pDevice->hPDevice].bus_type = pcmMessage->extra_info->type;
				PnPDeviceInfo[pDevice->hPDevice].device_no = pcmMessage->device_no;

				
				if (pcmMessage->dev_desc & XCONMGR_DEV_REMOVABLE  !=  0)
				{
					if (( pcmMessage->dev_desc & XCONMGR_DEV_MEDIA_FLASH != 0 ) || ( pcmMessage->dev_desc & XCONMGR_DEV_MEDIA_HDD != 0 ) )
					{
						PnPDeviceInfo[pDevice->hPDevice].device_type = XCONMGR_DEV_REMOVABLE;
					}
				}
#endif
				/*remove it from the list*/
				status = XDEV_DISCOVERY_FreeEntry(pDevice);

				/*To avoid usage of wrong device later set it equal to XNULL*/
				pDevice = XNULL;
			}
			else
			{
				XDEBUG_ERROR_1(0u, "Disconnection notification received for unknown device key = %s",
					pcmMessage->sysfs_dev);
				status = XSTATUS_OK;
			}
		}
			
		if(status == XSTATUS_OK)
		{
			/*Free CM message*/
			XDEBUG_EXTBEFORE_1(0u, "XMW_CONMGR_FreeEvent, Connection manager message = 0x%x", pcmMessage);
			XMW_CONMGR_FreeEvent (pcmMessage);
			XDEBUG_EXTAFTER_0(0u, "XMW_CONMGR_FreeEvent");
		}
		
	}
	XDEV_DISCOVERY_Unlock(&lock_status);

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	XDEBUG_ASSERT(status == XSTATUS_OK);
	return status;
}

PRVFUNC XSTATUS XDEV_DISCOVERY_FindEntryByConnectionPoint(XCHAR* pcConnectionPoint,	
														  XDEV_DISCOVERY_PHYSICAL_DEVICE** ppDevice)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_FindEntryByConnectionPoint)

	XSTATUS status = XSTATUS_OK;
	int i = 0;

	if(ppDevice == XNULL)
	{
		status = XDEVMAN_ERR_INVALID_PARAM;
	}
	else
	{
		*ppDevice = XNULL;
	}

	for(i=0; i<XDEVMAN_MAX_CONNECTION_POINTS && status == XSTATUS_OK; i++)
	{
		if(Discovered_P_Devices[i].hPDevice != XDEVMAN_ILLEGAL_HANDLE)
		{
			if(strncmp((char*)Discovered_P_Devices[i].pcConnectionPoint,(char*)pcConnectionPoint, XCONMGR_MAX_USB_STR) == 0)
			{
				*ppDevice = &(Discovered_P_Devices[i]);
				break;
			}
		}
	}
	
	if((status == XSTATUS_OK)&&(*ppDevice == XNULL))
	{
		status = XDEVMAN_ERR_NOT_FOUND;
	}

	XDEBUG_HIGH_REPORT_1(0u, "Status = %d", status);

	return status;
}

PRVFUNC XSTATUS XDEV_DISCOVERY_NotifyDeviceDisconnection(XDEV_DISCOVERY_PHYSICAL_DEVICE* pDevice)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_NotifyDeviceDisconnection)

	XMSG msg;

	if(pDevice!=XNULL)
	{
		memset(&msg,0,sizeof(XMSG));
		msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
		msg.type = E_XDEVMAN_MESSAGE_DEVICE_DISCONNECTED;
		msg.info.l[0]=(XLONG)pDevice->hPDevice;
		return XDEVMAN_SendMessage(&msg);
	}
	else
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
}

PRVFUNC XDEVMAN_PHYSICAL_DEVICE_TYPE XDEV_DISCOVERY_ConvertDescriptorToType(int nDeviceDescriptor)
{
	if(((nDeviceDescriptor & XCONMGR_DEV_MEDIA_HDD) != 0) || ((nDeviceDescriptor & XCONMGR_DEV_MEDIA_FLASH) != 0))
	{
		return E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC;
	}
	else
	{
		return E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF;
	}
}

PRVFUNC XDEVMAN_MASS_STORAGE_MEDIA_TYPE XDEV_DISCOVERY_ConvertDescriptorToMediaType(int nDeviceDescriptor)
{
	if((nDeviceDescriptor & XCONMGR_DEV_MEDIA_HDD) != 0)
	{
		return E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_HDD;
	}
	else if ((nDeviceDescriptor & XCONMGR_DEV_MEDIA_FLASH) != 0)
	{
		return E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_FLASH;
	}
	else if ((nDeviceDescriptor & XCONMGR_DEV_MEDIA_OPTICAL) != 0)
	{
		return E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_OPTICAL;
	}
	else
	{
		return E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_UNDEF;
	}
}

PRVFUNC XSTATUS XDEV_DISCOVERY_FindEntryByKey(XCHAR* pcDevKey, 
											  XDEV_DISCOVERY_PHYSICAL_DEVICE** ppDevice)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_FindEntryByKey)

	XSTATUS status = XSTATUS_OK;
	int i = 0;

	if((ppDevice == XNULL) || (pcDevKey == XNULL))
	{
		status = XDEVMAN_ERR_INVALID_PARAM;
	}
	
	if(ppDevice != XNULL)
	{
		*ppDevice = XNULL;
	}

	for(i=0; i<XDEVMAN_MAX_CONNECTION_POINTS && status == XSTATUS_OK; i++)
	{
		if(Discovered_P_Devices[i].hPDevice != XDEVMAN_ILLEGAL_HANDLE)
		{
			if(strncmp((char*)pcDevKey, (char*)Discovered_P_Devices[i].pcDevKey, XCONMGR_MAX_PATH)==0)
			{
				*ppDevice = &(Discovered_P_Devices[i]);
				break;
			}
		}
	}
	
	if((status == XSTATUS_OK)&&(*ppDevice == XNULL))
	{
		status = XDEVMAN_ERR_NOT_FOUND;
	}

	XDEBUG_HIGH_REPORT_1(0u, "Status = %d", status);

	return status;
}

PRVFUNC XSTATUS XDEV_DISCOVERY_FindFreeEntry(XDEV_DISCOVERY_PHYSICAL_DEVICE** ppDevice)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_FindFreeEntry)

	XSTATUS status = XSTATUS_OK;
	int i = 0;

	if(ppDevice == XNULL)
	{
		status = XDEVMAN_ERR_INVALID_PARAM;
	}
	else
	{
		*ppDevice = XNULL;
	}

	for(i=0; i<XDEVMAN_MAX_CONNECTION_POINTS && status == XSTATUS_OK; i++)
	{
		if(Discovered_P_Devices[i].hPDevice == XDEVMAN_ILLEGAL_HANDLE)
		{
			*ppDevice = &(Discovered_P_Devices[i]);
			/*allocate a new handle*/
			(*ppDevice)->hPDevice = i;
			break;
		}
	}
	
	if((status == XSTATUS_OK)&&(*ppDevice == XNULL))
	{
		status = XDEVMAN_ERR_NOT_FOUND;
	}

	XDEBUG_HIGH_REPORT_1(0u, "Status = %d", status);

	XDEBUG_ASSERT(status == XSTATUS_OK);
	return status;
}

PRVFUNC XSTATUS XDEV_DISCOVERY_FreeEntry(XDEV_DISCOVERY_PHYSICAL_DEVICE* pDevice)
{
    XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_FreeEntry)

	XSTATUS status = XSTATUS_OK;

	if(pDevice == XNULL)
	{
		status = XDEVMAN_ERR_INVALID_PARAM;
	}

	if(status == XSTATUS_OK)
	{
		pDevice->hPDevice = XDEVMAN_ILLEGAL_HANDLE;
		strncpy((char*)pDevice->pcConnectionPoint,"", XCONMGR_MAX_USB_STR);
		pDevice->ePDeviceType = E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF;
	}
	
	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	XDEBUG_ASSERT(status == XSTATUS_OK);
	return status;
}

PRVFUNC XSTATUS XDEV_DISCOVERY_GetNextLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_HANDLE* handle)
{

	XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_GetNextLogicalDeviceHandle)
	int i;

	for(i=0;i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;i++)
	{
		if(LogicalDrives[i] == XFALSE)
		{
			LogicalDrives[i] = XTRUE;
			*handle = i;
			break;
		}
	}

	if(i >= XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES)
	{
		XDEBUG_ERROR_0(0u, "No free entry");
		return XSTATUS_ERROR;
	}

	return XSTATUS_OK;

}


PUBFUNC XSTATUS XDEV_DISCOVERY_ResetLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_ResetLogicalDeviceHandle)

	if(handle >= XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES)
	{
		return XSTATUS_ERROR;
	}

	LogicalDrives[handle] = XFALSE;

	return XSTATUS_OK;
}


#if defined(XTVSER_ENABLE_PARTITION_MGMT) || defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
PRVFUNC XSTATUS XDEV_DISCOVERY_CachePartitionInfo ( XDEV_DISCOVERY_PHYSICAL_DEVICE* pDevice )
{
        XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_CachePartitionInfo)
	XULONG numOfPartitions = 0,partIndex,loopIndex;
	OSW_STATUS retStat;
	XSTATUS stat = XSTATUS_ERROR;
	XCHAR deviceName[XDEVMAN_MOUNT_POINT_LENGTH],partName[XDEVMAN_MOUNT_POINT_LENGTH],phyDevName[XDEVMAN_MOUNT_POINT_LENGTH];
	SHIMDeviceName phyDevice = { 0 };
	OSW_STORAGE_PARTITION_INFO partitionInfo = { 0 };
	OSW_STORAGE_DEVICE_INFO  deviceInfo = { 0 };
#ifdef XTVSER_ENABLE_CI_EVERYWHERE 
	XUSHORT loopCount = 1;
#ifdef XTVSER_USE_HDD_FOR_CI
	XUSHORT logicalDeviceIndex = 0; 
#else
	XUSHORT logicalDeviceIndex = 1;
#endif /*XTVSER_USE_HDD_FOR_CI*/
#endif /*XTVSER_ENABLE_CI_EVERYWHERE*/

	phyDevice.name = deviceName;
	partitionInfo.deviceName.name = partName;
	deviceInfo.device.name=phyDevName;
	
	strcpy ( phyDevice.name,pDevice->deviceInfo.massStorage.pcDeviceName );
	phyDevice.length = strlen ( phyDevice.name );

	retStat = OSW_StoreGetNumberOfPartitions(phyDevice,&numOfPartitions);
	if ( retStat == 0 )
	{
		retStat = OSW_StoreGetDeviceInfoByName( phyDevice,&deviceInfo );
		XDEBUG_LOW_REPORT_1(0U,"retStat=%d",retStat);
	}	
	XDEBUG_LOW_REPORT_1(0U,"numOfPartitions=%d",numOfPartitions);
	if ( retStat == 0 )
	{
#ifdef XTVSER_ENABLE_CI_EVERYWHERE
		loopCount = numOfPartitions >> 1;
		partIndex=logicalDeviceIndex*loopCount;
		for ( ;loopCount;partIndex++,loopCount--)
#else
		for ( partIndex=0;partIndex<numOfPartitions;partIndex++)

#endif /*XTVSER_ENABLE_CI_EVERYWHERE*/
		{
			for ( loopIndex = 0; loopIndex < XDEVMAN_MAX_PARTITIONS;loopIndex++ )
			{
				if ( discoveredPartitions[loopIndex].isValid == XFALSE )
				{
					break;
				}
			}
			if ( loopIndex < XDEVMAN_MAX_PARTITIONS )
			{
				discoveredPartitions[loopIndex].phyDeviceHandle = pDevice->hPDevice;
				discoveredPartitions[loopIndex].isValid = XTRUE;
				retStat = OSW_StoreGetPartitionInfo(phyDevice,partIndex,&partitionInfo);
				XDEBUG_LOW_REPORT_3(0U,"retStat=%d::fstype=%d::LDN[%s]",retStat,partitionInfo.type,partitionInfo.deviceName.name);
				if ( retStat != 0 )
				{
					stat = XSTATUS_ERROR;
					break;
				}

				switch ( partitionInfo.type )
				{
					case OSW_STORAGE_PARTITION_FS_XTV:
#ifdef XTVSER_ENABLE_CI_EVERYWHERE
					case XTVFS_FILE_SYSTEM_PARTITION:	
#endif /*XTVSER_ENABLE_CI_EVERYWHERE*/
					{
						discoveredPartitions[loopIndex].fileSysType = XDEVMAN_FILE_SYSTEM_TYPE_XTVFS;
					}
					break;

					case OSW_STORAGE_PARTITION_FS_EXT_GENERIC:
					{
						if ( partitionInfo.features & OSW_STORAGE_PARTITION_FEATURE_EXT3 )
						{
							discoveredPartitions[loopIndex].fileSysType = XDEVMAN_FILE_SYSTEM_TYPE_EXT3;
						}
						else if ( partitionInfo.features & OSW_STORAGE_PARTITION_FEATURE_EXT4)
						{
							discoveredPartitions[loopIndex].fileSysType = XDEVMAN_FILE_SYSTEM_TYPE_EXT4;
						}
						else
						{
							discoveredPartitions[loopIndex].fileSysType = XDEVMAN_FILE_SYSTEM_TYPE_EXT2;
						}	
					}
					break;
					
					default:
					discoveredPartitions[loopIndex].fileSysType = XDEVMAN_FILE_SYSTEM_TYPE_UNSUPPORTED;
					break;	
				}
#ifdef ENABLE_LP64_SUPPORT
				discoveredPartitions[loopIndex].nNumberSectorsLow= *((int *)&(partitionInfo.numSectors));
				discoveredPartitions[loopIndex].nNumberSectorsHi= *((int *)&(partitionInfo.numSectors)+1);
#else
				discoveredPartitions[loopIndex].nNumberSectorsLow= *((XULONG *)&(partitionInfo.numSectors));
				discoveredPartitions[loopIndex].nNumberSectorsHi= *((XULONG *)&(partitionInfo.numSectors)+1);
#endif
				strcpy (discoveredPartitions[loopIndex].logicalDeviceName,partitionInfo.deviceName.name );
				strcpy (discoveredPartitions[loopIndex].phyDeviceName,phyDevice.name);
				discoveredPartitions[loopIndex].sectorSizeInBytes=deviceInfo.sectorSize;
				/*Media Type hard Coded for now*/
				switch ( deviceInfo.deviceType )
				{
					case OSW_STORAGE_TYPE_MASS_STORAGE:
					{
						discoveredPartitions[loopIndex].mediaType = E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_HDD;		
					}
					break;

					case OSW_STORAGE_TYPE_FLASH:
					{
						discoveredPartitions[loopIndex].mediaType = E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_FLASH;
					}
					break;
					
					default:
					{
						discoveredPartitions[loopIndex].mediaType =	E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_UNDEF;
					}
					break;
				}
			
				XDEBUG_LOW_REPORT_2(0U,"SS[%d]=%d",loopIndex,discoveredPartitions[loopIndex].sectorSizeInBytes);
				XDEBUG_LOW_REPORT_2(0U,"NSL[%d]=%d",loopIndex,discoveredPartitions[loopIndex].nNumberSectorsLow);
				XDEBUG_LOW_REPORT_2(0U,"NSH[%d]=%d",loopIndex,discoveredPartitions[loopIndex].nNumberSectorsHi);
				XDEBUG_LOW_REPORT_2(0U,"LDN[%d]=%s",loopIndex,discoveredPartitions[loopIndex].logicalDeviceName);
#ifdef ENABLE_LP64_SUPPORT
				XDEBUG_LOW_REPORT_3(0U,"StSec[%d]=L[%d]H[%d]",loopIndex,*((int *)&(partitionInfo.startSector)),
																		*((int *)&(partitionInfo.startSector)+1 ));
#else
				XDEBUG_LOW_REPORT_3(0U,"StSec[%d]=L[%d]H[%d]",loopIndex,*((XULONG *)&(partitionInfo.startSector)),
																		*((XULONG *)&(partitionInfo.startSector)+1 ));

#endif
				XDEBUG_LOW_REPORT_2(0U,"FST[%d]=%d",loopIndex,discoveredPartitions[loopIndex].fileSysType);
			}
		}	
		stat = XSTATUS_OK;
	}
	return stat;
}

PUBFUNC XSTATUS XDEV_DISCOVERY_GetPartitions (  XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
												XUSHORT* noOfPartitions,  
												XDEV_DISCOVERY_PARTITION_INFO *partitionInfo)
{
	XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_GetPartitions)
	XUSHORT partitionCount = 0, partitionIndex;
		
	for ( partitionIndex = 0; partitionIndex < XDEVMAN_MAX_PARTITIONS;partitionIndex++ )
	{
		if ( discoveredPartitions[partitionIndex].isValid == XTRUE )
		{
			if ( discoveredPartitions[partitionIndex].phyDeviceHandle == hPDevice )	
			{
				if ( partitionInfo != XNULL )
				{
					memcpy ( 
							&discoveredPartitions[partitionIndex],
							&partitionInfo[partitionCount],
							sizeof(XDEV_DISCOVERY_PARTITION_INFO));		
				}	
				partitionCount++;	
			}
		}	
	}
	*noOfPartitions = partitionCount;
	return XSTATUS_OK;
}


#if (defined XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND || defined ENABLE_EXT2_FOR_DVRLITE)

XSTATUS XDEV_DISCOVERY_ResetCachePartitionInfo ( XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice )
{
	XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_ResetCachePartitionInfo)
	XULONG loopIndex=0;


	for ( loopIndex = 0; loopIndex < XDEVMAN_MAX_PARTITIONS;loopIndex++ )
	{
		
		if ( discoveredPartitions[loopIndex].isValid == XTRUE )
		{

			XDEBUG_LOW_REPORT_1(0u, "hPDevice %x \n",hPDevice);
			XDEBUG_LOW_REPORT_1(0u, "discoveredPartitions[loopIndex].phyDeviceHandle:  %x \n",discoveredPartitions[loopIndex].phyDeviceHandle);
			if ( discoveredPartitions[loopIndex].phyDeviceHandle == hPDevice )
			{
				discoveredPartitions[loopIndex].isValid = XFALSE;
			}
		}
	}

	return XSTATUS_OK;

}

#endif


#endif /* XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT */
#endif /* XDEVMAN_CONNECTION_MANAGER_ON */


PRVFUNC void XDEV_DISCOVERY_Lock(XSTATUS* pStatus)
{
	int os_stat = X_NDS_OS_STATUS_OK;

	*pStatus = XDEVMAN_ERR_NOT_LOCKED;

	if(XDevDiscoverySemaphore!=XNULL)
	{
		os_stat = X_NDS_OS_RequestSemaphore(XDevDiscoverySemaphore);

		if(X_NDS_OS_STATUS_OK == os_stat)
		{
			*pStatus = XSTATUS_OK;
		}
	}

	XDEBUG_ASSERT(*pStatus==XSTATUS_OK);
}

PRVFUNC void XDEV_DISCOVERY_Unlock(XSTATUS* pStatus)
{
	int os_stat = X_NDS_OS_STATUS_OK;

	if((*pStatus ==XSTATUS_OK))
	{
		if(XDevDiscoverySemaphore!=XNULL)
		{
			os_stat = X_NDS_OS_ReleaseSemaphore(XDevDiscoverySemaphore);

			if(X_NDS_OS_STATUS_OK == os_stat)
			{
				*pStatus = XDEVMAN_ERR_NOT_LOCKED;
			}
		}

		XDEBUG_ASSERT(*pStatus==XDEVMAN_ERR_NOT_LOCKED);
	}
}

#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND)
PUBFUNC void XDEV_DISCOVERY_ResetDeviceEntries(void)
{
	XDEBUG_DEFINE_FUNC(XDEV_DISCOVERY_ResetDeviceEntries)

	XSTATUS status = XSTATUS_OK;
	int i =0;
	
	for(i=0; ( i< XDEVMAN_MAX_CONNECTION_POINTS ) && ( status == XSTATUS_OK ); i++)
	{
		XDEBUG_LOW_REPORT_1(0u, "remove devices: %x \n",Discovered_P_Devices[i]);
		status = XDEV_DISCOVERY_FreeEntry(&(Discovered_P_Devices[i]));
	}

}

#endif

PUBFUNC XSTATUS XDEVMAN_INIT_ConMgr(void)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_INIT_ConMgr)

    XSTATUS status = XSTATUS_OK;

#ifdef XDEVMAN_CONNECTION_MANAGER_ON
    status = XDEV_DISCOVERY_InitConnection();
#endif
    XDEBUG_HIGH_REPORT_1(0u, "conmgr init status is %d", status);

    return status;
}

