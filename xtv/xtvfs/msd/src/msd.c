/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: msd.c
  Author: E Dinur
  Module: XTVFS
  
  \Implementation details: The details of the design of this module can be found
  in the design document at:
  http://doogle/worksitemp/link/V3/ILDMPRODUCTION1/C/D$173125/
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <stdio.h>
#include <assert.h>
#include <string.h>
#else
#include <linux/kernel.h>
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvtypes.h"
#include "msd_internal.h"
#include "msd_high.h"
#include "xtvfs_xdebug.h"
#include "xtvdisk.h"
#include "xporting.h"

#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
#include "../test/cunit/inc/test_auxiliaries.h"
#endif

#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
#include "xt_t048.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("msd.c",XFS)

#define	MAX_DRIVERS	(3) /* maximum number of drivers that can be registered. */
#define	MAX_DEVICES	(4) /* maximum number of devices that can be registered at the same time. */
#define MAX_SYS_ID (64) /* replace this with constant of max device name from connection manager, when adding connection manager*/

#ifdef XTVSER_CONFIG_INTERNAL_DRIVE_DEVICE_NAME
	#define MSD_INTERNAL_DEVICE_SYSTEM_ID "/dev/sda"
#else
	#define MSD_INTERNAL_DEVICE_SYSTEM_ID "/dev/hda"
#endif

	#define MSD_DEVICE_STR_PREFIX "msddev:" /* a prefix for device identifier */

/* the state machine and its explanation appear in the design document */
typedef enum _MSD_DEVICE_STATE
{
	MSD_DEVICE_STATE_UNDEF = 0,
	MSD_DEVICE_STATE_FREE,		/* Serves the used/free status of array elements. */
	MSD_DEVICE_STATE_CONNECTED, /* A valid device that is not in use */
	MSD_DEVICE_STATE_IN_USE,	/* A valid device that is in use, i.e. a call to the drivers is in progress. */
	MSD_DEVICE_STATE_PENDING_DISCONNECTION, /* A valid device that is in use and the driver notifies disconnection. */
	MSD_DEVICE_STATE_DISCONNECTION_GRANTED, /* A valid device that was in use and disconnection can not complete. */
	MSD_DEVICE_STATE_LAST					/* last enum */
}MSD_DEVICE_STATE;

/* Representation of a driver
*/
typedef struct _MSD_DRIVER
{
	char				driverName[DRIVER_NAME_SIZE]; /* the name by which the driver was registered (for debug purposes) */
	MSD_GetNumSectors	cbGetNumSectors; /* callback for getting number of sectors of a device */
	MSD_Write			cbWrite; /* callback for writing to a device */
	MSD_Read			cbRead;  /* callback for reading from a device */
	MSD_Open			cbOpen;  /* callback for opening a device */
	MSD_Flush			cbFlush; /* callback for flushing a device*/
	MSD_GetSerialNumber	cbGetSerialNumber; /* callback for getting a serial number*/
	MSD_ExacATACommand	cbExacATACommand; /* callback for sending an ATA command*/
	int					isFinalized; /* TRUE if MSD_FinalizeRegistration was called. */
} MSD_DRIVER;

/* Representation of a device
*/
typedef struct _MSD_DEVICE
{
	MSD_DEVICE_STATE	devState;		/* see definition of MSD_DEVICE_STATE and design document. */
	MSD_DEVICE_ID		devId;			/* device ID */
	MSD_DRIVER			*pOwningDriver;	/* Driver that registered this device */
	char				devSystemId[MAX_SYS_ID];	/* TBD : change MAX_SYS_ID to connection manager constant. system device id. In Linux based systems it is defined by the system (e.g. /dev/hda1). 
													In non-Linux - defined by MSD. */
} MSD_DEVICE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* array of all drivers*/
static MSD_DRIVER		msd_drivers[MAX_DRIVERS]; 

/* number of drivers that were registered. This number can only grow. */
static unsigned long	num_registered_drivers = 0;

/* Array of all devices. */
static MSD_DEVICE		msd_devices[MAX_DEVICES];

/* 
    Ever growing counter from which Device IDs are taken. 
    The assumption is that overflow cannot happen and therefore is not considered.
    The number MUST begin with 0. 
    
    *************** IMPORTANT ***************
    In legacy, the device ID is used when calling XT-T064 API.
    It is assumed that internal disk is the first one to be binded such that its
    device ID will be 0 and it is never unbinded/rebinded.
    Of course it can be unmounted/remounted as happens in format.
    Legacy drivers assume that for the internal device the device ID is 0!!!!!!!
    In MOR (xtvhdlinux.c) handles every device ID
  */
static unsigned long	incrementalDeviceId = 0;

static int isInitialized = FALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* DEVICE API*/	
static XSTATUS DEVICE_Add(DRIVER_ID driverId, char * device_name, MSD_DEVICE_ID *pDeviceID);
static XSTATUS DEVICE_Remove(MSD_DEVICE_ID deviceId);
static XSTATUS DEVICE_Read(MSD_DEVICE* pDevice, XSECTOR lba, void *buffer, XUSHORT count);
static XSTATUS DEVICE_Write(MSD_DEVICE* pDevice, XSECTOR lba, void *buffer, XUSHORT count);
static XSTATUS DEVICE_Open(MSD_DEVICE* pDevice, XHddLow_DRIVE_INFO* pinfo); 
static XSTATUS DEVICE_Flush(MSD_DEVICE *pDevice); 
static XSTATUS DEVICE_GetSerialNumber(MSD_DEVICE *pDevice, char * pSerialno); 
static XSTATUS DEVICE_ExacATACommand(MSD_DEVICE *pDevice, XHDDLOW_ATA_CMD *  pATACmd, 
                char * pBuf, unsigned int BufSize, unsigned int * pResultSize, XHddLow_ATA_finished_cb_ptr pcb);
static XSTATUS DEVICE_GetIdFromString(char *strDeviceId, MSD_DEVICE_ID *pDeviceId);

#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
static XSTATUS DEVICE_GetNumSectors(MSD_DEVICE* pDevice, XULONG *pNumSectors);
static XSTATUS DEVICE_GetString(MSD_DEVICE_ID deviceId, char *strDeviceId);
static XSTATUS DEVICE_IsInternalDevice(MSD_DEVICE_ID deviceId, int *pIsInternalDevice);
#endif

static MSD_DEVICE* DEVICE_Take(MSD_DEVICE_ID deviceId);
static void DEVICE_Give(MSD_DEVICE *pDevice);
static MSD_DEVICE* DEVICE_Find(MSD_DEVICE_ID deviceId);
static void DEVICE_GetInternalDeviceName(char * deviceName, unsigned long buffer_size);


/* DRIVER API*/	
static DRIVER_ID DRIVER_Register(char *driverName);
static MSD_DRIVER* DRIVER_FindById(DRIVER_ID driverId);

/* Initialization */
static void MSD_Init(void);

/*****************************************************************************\
	\Connection Manager
\*****************************************************************************/


#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS

#define MAX_CONMGR_MESSAGES (4) /* maximum number of connection/disconnection messages that can be allocated */

typedef struct _CONMGR_MESSAGE_POOL_ENTRY 
{
	int valid_entry; 
	XCONMGR_MESSAGE message ; 
} CONMGR_MESSAGE_POOL_ENTRY  ; 

/* The connection manager state machine appears in the design document */

typedef enum _CONMGR_STATE {
	CONMGR_STATE_UNDEF = 0, 
	CONMGR_STATE_NOT_INITIALIZED,
	CONMGR_STATE_INITIALIZING,
	CONMGR_STATE_INITIALIZED,
	CONMGR_STATE_DEVICE_ADD_REMOVE_INITIALIZED,
	CONMGR_STATE_DEVICE_ADD_REMOVE_NOT_INITIALIZED,
	CONMGR_STATE_LAST
} CONMGR_STATE; 

/* the possible events in the connection manager state machine */
typedef enum _CONMGR_EVENT {
	CONMGR_EVENT_UNDEF = 0, 
	CONMGR_EVENT_INIT,
	CONMGR_EVENT_INIT_DONE,
	CONMGR_EVENT_INIT_FAILED, 
	CONMGR_EVENT_MSD_DEVICE_NOTIFY,
	CONMGR_EVENT_MSD_DEVICE_NOTIFY_DONE,
	CONMGR_EVENT_CLOSE,
	CONMGR_EVENT_LAST
} CONMGR_EVENT ; 


static CONMGR_STATE s_CONMGR_state = CONMGR_STATE_NOT_INITIALIZED ; 
/* "object pool" as defined in the design document. A pool of messages to be sent to the device manager*/
static CONMGR_MESSAGE_POOL_ENTRY conmgr_message_object_pool[MAX_CONMGR_MESSAGES] ; 

/* Connection Manager */
static XSTATUS CONMGR_AllocateAndNotify(MSD_DEVICE_ID deviceID, XCONMGR_EVENT event_info) ; 
static XSTATUS CONMGR_allocate_data(XCONMGR_MESSAGE **msg);
static XSTATUS CONMGR_fill_information(XCONMGR_MESSAGE *msg, MSD_DEVICE_ID deviceId, XCONMGR_EVENT event_info);
static void CONMGR_internal_delay(int *is_done);
static void CONMGR_change_state(CONMGR_EVENT conmgr_event) ; 

#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC DRIVER_ID MSD_RegisterDriver(char *driverName)
{
	DRIVER_ID driverId;
	XDEBUG_DEFINE_FUNC(MSD_RegisterDriver);
	XDEBUG_API_1(0u,"Enter: driver name: %s", driverName);

	MSD_Init(); /* performed only if not already initialized */

	driverId = DRIVER_Register(driverName);
	assert(INVALID_DRIVER_ID != driverId);

	XDEBUG_API_1(0u,"Exit: returning driver id %lu", driverId);
	return driverId;
}

PUBFUNC XSTATUS MSD_SetCallback(DRIVER_ID driverId, MSD_CALLBACK_TYPE cbType, void *cb)
{
	XSTATUS			stat = X_ERROR;
	MSD_DRIVER*		pDriver = 0;

	XDEBUG_DEFINE_FUNC(MSD_SetCallback);
	XDEBUG_API_3(0u,"Enter: driver id: %lu cbType: %d cb: %p", 
		driverId, cbType ,cb);

	pDriver = DRIVER_FindById(driverId);
	XERR_CHECK_RAISE(pDriver != 0, stat,X_ERROR);
	XERR_GO_P(FALSE, pDriver->isFinalized);

	switch(cbType)
	{
	case E_CALLBACK_TYPE_GET_DEVICE_SIZE:
		pDriver->cbGetNumSectors = (MSD_GetNumSectors)cb;
		break;
	case E_CALLBACK_TYPE_WRITE:
		pDriver->cbWrite = (MSD_Write)cb;
		break;
	case E_CALLBACK_TYPE_READ:
		pDriver->cbRead = (MSD_Read)cb;
		break;
	default:
		XERR_RAISE(stat, X_ERROR);
	}

	stat = X_OK;
XDEBUG_EXIT_POINT
	XDEBUG_API_1(0u,"Exit: returning with status 0x%x", stat);
	return stat;
}


PUBFUNC XSTATUS MSD_SetCallbackInternal(DRIVER_ID driverId, MSD_CALLBACK_TYPE_INTERNAL cbType, void *cb)
{
	XSTATUS			stat = X_ERROR;
	MSD_DRIVER*		pDriver = 0;

	XDEBUG_DEFINE_FUNC(MSD_SetCallbackInternal);
	XDEBUG_API_3(0u,"Enter: driver id: %lu cbType: %d cb: %p", 
		driverId, cbType ,cb);
	
	pDriver = DRIVER_FindById(driverId);
	XERR_CHECK_RAISE(pDriver != 0, stat,X_ERROR);
	XERR_GO_P(FALSE, pDriver->isFinalized);
	switch(cbType)
	{
	case E_CALLBACK_TYPE_INTERNAL_GET_DEVICE_SIZE:
		stat = MSD_SetCallback(driverId,E_CALLBACK_TYPE_GET_DEVICE_SIZE,cb);
		XERR_GO_P(X_OK,stat);
		break;
	case E_CALLBACK_TYPE_INTERNAL_WRITE:
		stat = MSD_SetCallback(driverId,E_CALLBACK_TYPE_WRITE,cb);
		XERR_GO_P(X_OK,stat);
		break;
	case E_CALLBACK_TYPE_INTERNAL_READ:
		stat = MSD_SetCallback(driverId,E_CALLBACK_TYPE_READ,cb);
		XERR_GO_P(X_OK,stat);
		break;
	case E_CALLBACK_TYPE_INTERNAL_FLUSH:
		pDriver->cbFlush = (MSD_Flush)cb; 
		break ; 
	case E_CALLBACK_TYPE_INTERNAL_OPEN:
		pDriver->cbOpen = (MSD_Open)cb; 
		break ; 
	case E_CALLBACK_TYPE_INTERNAL_GET_SERIAL_NUMBER:
		pDriver->cbGetSerialNumber = (MSD_GetSerialNumber)cb; 
		break ; 
	case E_CALLBACK_TYPE_INTERNAL_EXAC_ATA_CMD:
		pDriver->cbExacATACommand = (MSD_ExacATACommand)cb; 
		break ; 
	default:
		XERR_RAISE(stat, X_ERROR);
	}

	stat = X_OK ; 
XDEBUG_EXIT_POINT
	return stat ; 
}

PUBFUNC XSTATUS MSD_FinalizeRegistration(DRIVER_ID driverId)
{
	XSTATUS stat = X_ERROR;
	MSD_DRIVER*		pDriver = 0;

	XDEBUG_DEFINE_FUNC(MSD_FinalizeRegistration);
	XDEBUG_API_1(0u,"Enter: driver id: %lu", driverId);

	pDriver = DRIVER_FindById(driverId);
	XERR_CHECK_RAISE(pDriver != 0, stat, X_ERROR);

	XERR_GO_P(FALSE, pDriver->isFinalized);

	/* if both of the callbacks (cbOpen) and (cbGetNumSectors) are NULL or
	   not NULL, crash.*/
	/* one of the callbacks has to differ from NULL*/
	XERR_GO((NULL != pDriver->cbOpen) || (NULL != pDriver->cbGetNumSectors));
	/* one of the callbacks has to be equal to NULL */
	XERR_GO((NULL == pDriver->cbOpen) || (NULL == pDriver->cbGetNumSectors));

	/*print the driver registered callback*/
	XDEBUG_CAUTION_2(0u,"Driver id=%lu, Open=%p",driverId,pDriver->cbOpen); 
	XDEBUG_CAUTION_2(0u,"Driver id=%lu, Flush=%p",driverId,pDriver->cbFlush); 
	XDEBUG_CAUTION_2(0u,"Driver id=%lu, GetNumSectors=%p",driverId,pDriver->cbGetNumSectors); 
	XDEBUG_CAUTION_2(0u,"Driver id=%lu, GetSerialNumber=%p",driverId,pDriver->cbGetSerialNumber); 
	XDEBUG_CAUTION_2(0u,"Driver id=%lu, Read=%p",driverId,pDriver->cbRead); 
	XDEBUG_CAUTION_2(0u,"Driver id=%lu, Write=%p",driverId,pDriver->cbWrite); 
	XDEBUG_CAUTION_2(0u,"Driver id=%lu, ExacATACommand=%p",driverId,pDriver->cbExacATACommand); 

	pDriver->isFinalized = TRUE;

	stat = X_OK;
XDEBUG_EXIT_POINT
	XDEBUG_API_1(0u,"Exit: returning with status 0x%x", stat);
	return stat;
}

PUBFUNC XSTATUS MSD_DeviceConnectedByName(DRIVER_ID driverId, char * deviceName, MSD_DEVICE_ID *pDeviceID)
{
	XSTATUS stat = X_ERROR;
	MSD_DRIVER*		pDriver = 0;
#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
	int 	isInternalDevice;
#endif	

	XDEBUG_DEFINE_FUNC(MSD_DeviceConnectedByName);
	XDEBUG_API_3(0u,"driver id: %lu, device_name=%s, pDeviceid=%p", driverId,deviceName,pDeviceID);

#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
	CONMGR_change_state(CONMGR_EVENT_MSD_DEVICE_NOTIFY) ; 
#endif
	pDriver = DRIVER_FindById(driverId);
	XERR_CHECK_RAISE(pDriver != 0, stat,X_ERROR); 
	XERR_GO_P(TRUE, pDriver->isFinalized);

	stat = DEVICE_Add(driverId, deviceName, pDeviceID);
	XERR_GO_P(X_OK, stat);

#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
	/* notify device manager only if the device is not internal*/
	stat = DEVICE_IsInternalDevice(*pDeviceID, &isInternalDevice);
	XERR_GO(X_OK == stat);

	if (!isInternalDevice) {
		stat = CONMGR_AllocateAndNotify(*pDeviceID, XCONMGR_DEV_ADD); 
		XERR_GO_P(X_OK, stat);
	}

	CONMGR_change_state(CONMGR_EVENT_MSD_DEVICE_NOTIFY_DONE) ; 
#endif
	stat = X_OK;
XDEBUG_EXIT_POINT

	XDEBUG_API_2(0u,"Exit: device id: %lu, status: 0x%x", *pDeviceID, stat);
	return stat;
	
}

PUBFUNC XSTATUS MSD_DeviceConnected(DRIVER_ID driverId, MSD_DEVICE_ID *pDeviceID)
{
	return MSD_DeviceConnectedByName(driverId,NULL,pDeviceID);
}

PUBFUNC XSTATUS MSD_DeviceDisconnected(MSD_DEVICE_ID deviceId)
{
	XSTATUS stat =	X_ERROR;
#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
	int 	isInternalDevice;
#endif	
	XDEBUG_DEFINE_FUNC(MSD_DeviceDisconnected);

	XDEBUG_API_1(0u,"Enter: device id: %lu", deviceId);

#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
	CONMGR_change_state(CONMGR_EVENT_MSD_DEVICE_NOTIFY) ; 

	stat = DEVICE_IsInternalDevice(deviceId, &isInternalDevice);
	XERR_GO(X_OK == stat);

	if (!isInternalDevice) {
		stat = CONMGR_AllocateAndNotify(deviceId, XCONMGR_DEV_REMOVE); 
		XERR_GO_P(X_OK, stat);
	}
#endif

	stat = DEVICE_Remove(deviceId);
	XERR_GO_P(X_OK, stat);
#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
	CONMGR_change_state(CONMGR_EVENT_MSD_DEVICE_NOTIFY_DONE) ; 
#endif
	stat = X_OK;
XDEBUG_EXIT_POINT

	XDEBUG_API_1(0u,"Exit: returning with status 0x%x", stat);
	return stat;
}

PUBFUNC XSTATUS MSD_HIGH_Open(MSD_DEVICE_ID deviceId, XHddLow_DRIVE_INFO* pInfo)
{
	XSTATUS stat =	X_ERROR;
	MSD_DEVICE*		pDevice = NULL;
	int				deviceTaken = FALSE;

	XDEBUG_DEFINE_FUNC(MSD_HIGH_Open);
	XDEBUG_LOW_REPORT_1(0u,"Enter: device id: %lu", deviceId);

	pDevice = DEVICE_Take(deviceId);
	XERR_CHECK_RAISE(0 != pDevice, stat,X_ERROR);
	deviceTaken = TRUE;
		
	stat = DEVICE_Open(pDevice, pInfo);
	XERR_GO_P(X_OK, stat);
	
	stat = X_OK;
XDEBUG_EXIT_POINT

	if(TRUE == deviceTaken)
	{
		DEVICE_Give(pDevice);
	}

	XDEBUG_LOW_REPORT_8(0u,"Exit: TotalLba="XSECTOR_FORMAT_STRING", SectorSize=%d NumCylinders=%d NumHeads=%d SecPTrack=%d MediaDescriptor=0x%x MemBufAlignment=%lu Status=%d", 
							pInfo->TotalLba,
							pInfo->SectorSize,
							pInfo->NumCylinders,
							pInfo->NumHeads,
							pInfo->SecPTrack,
							pInfo->MediaDescriptor,
							pInfo->MemBufAlignment,
							stat);
	return stat;
}

PUBFUNC XSTATUS MSD_HIGH_Read(MSD_DEVICE_ID deviceId, XSECTOR lba, void *buffer, XUSHORT count)
{
	XSTATUS stat =	X_ERROR;
	MSD_DEVICE*		pDevice;
	int				deviceTaken = FALSE;

	XDEBUG_DEFINE_FUNC(MSD_HIGH_Read);

	pDevice = DEVICE_Take(deviceId);
	XERR_CHECK_RAISE(pDevice != 0, stat,X_ERROR);
	deviceTaken = TRUE;

	stat = DEVICE_Read(pDevice, lba, buffer, count);
	XERR_GO_P(X_OK, stat);


	stat = X_OK;
XDEBUG_EXIT_POINT

	if(TRUE == deviceTaken)
	{
		DEVICE_Give(pDevice);
	}
	return stat;
}

PUBFUNC XSTATUS MSD_HIGH_Write(MSD_DEVICE_ID deviceId, XSECTOR lba, void *buffer, XUSHORT count)
{
	XSTATUS stat =	X_ERROR;
	MSD_DEVICE*		pDevice;
	int				deviceTaken = FALSE;

	XDEBUG_DEFINE_FUNC(MSD_HIGH_Write);

	pDevice = DEVICE_Take(deviceId);
	XERR_CHECK_RAISE(pDevice != 0, stat, X_ERROR);
	deviceTaken = TRUE;

	stat = DEVICE_Write(pDevice, lba, buffer, count);
	XERR_GO_P(X_OK, stat);

	stat = X_OK;
XDEBUG_EXIT_POINT

	if(TRUE == deviceTaken)
	{
		DEVICE_Give(pDevice);
	}
	return stat;
}



PUBFUNC XSTATUS MSD_HIGH_GetSerialNumber(MSD_DEVICE_ID deviceId, char * serialNumber)
{
	XSTATUS stat =	X_ERROR;
	MSD_DEVICE*		pDevice;
	int				deviceTaken = FALSE;

	XDEBUG_DEFINE_FUNC(MSD_HIGH_GetSerialNumber);
	XDEBUG_LOW_REPORT_1(0u,"Enter: device id: %lu", deviceId);

	pDevice = DEVICE_Take(deviceId);
	XERR_CHECK_RAISE(pDevice != 0, stat, X_ERROR);
	deviceTaken = TRUE;

	stat = DEVICE_GetSerialNumber(pDevice,serialNumber);
	XERR_GO_P(X_OK, stat);

	stat = X_OK;
XDEBUG_EXIT_POINT

	if(TRUE == deviceTaken)
	{
		DEVICE_Give(pDevice);
	}
	XDEBUG_LOW_REPORT_2(0u,"Exit: stat=0x%x, serial number=%s",stat,serialNumber);

	return stat;
}

PUBFUNC XSTATUS MSD_HIGH_Flush(MSD_DEVICE_ID deviceId)
{
	XSTATUS stat =	X_ERROR;
	MSD_DEVICE*		pDevice;
	int				deviceTaken = FALSE;

	XDEBUG_DEFINE_FUNC(MSD_HIGH_Flush);
	XDEBUG_LOW_REPORT_1(0u,"Enter: device id: %lu", deviceId);

	pDevice = DEVICE_Take(deviceId);
	XERR_CHECK_RAISE(pDevice != 0, stat, X_ERROR);
	deviceTaken = TRUE;

	stat = DEVICE_Flush(pDevice);
	XERR_GO_P(X_OK, stat);

	stat = X_OK;
XDEBUG_EXIT_POINT

	if(TRUE == deviceTaken)
	{
		DEVICE_Give(pDevice);
	}
	XDEBUG_LOW_REPORT_1(0u,"Exit: stat=0x%x",stat);

	return stat;
}

PUBFUNC	XSTATUS MSD_HIGH_ExecATACommand(MSD_DEVICE_ID deviceId, XHDDLOW_ATA_CMD *  pATACmd, 
                char * pBuf, unsigned int BufSize, unsigned int * pResultSize, XHddLow_ATA_finished_cb_ptr pcb)
{
	XSTATUS stat =	X_ERROR;
	MSD_DEVICE*		pDevice;
	int				deviceTaken = FALSE;

	XDEBUG_DEFINE_FUNC(MSD_HIGH_ExecATACommand);
	XDEBUG_LOW_REPORT_1(0u,"Enter: device id: %lu", deviceId);

	pDevice = DEVICE_Take(deviceId);
	XERR_CHECK_RAISE(pDevice != 0, stat, X_ERROR);
	deviceTaken = TRUE;

	stat = DEVICE_ExacATACommand(pDevice, pATACmd, pBuf, BufSize, pResultSize, pcb);
	XERR_GO_P(X_OK, stat);

	stat = X_OK;
XDEBUG_EXIT_POINT

	if(TRUE == deviceTaken)
	{
		DEVICE_Give(pDevice);
	}
	XDEBUG_LOW_REPORT_1(0u,"Exit: stat=0x%x",stat);

	return stat;
}

PUBFUNC XSTATUS MSD_HIGH_GetIdFromString(char *strDeviceId, MSD_DEVICE_ID *pDeviceId)
{
	return DEVICE_GetIdFromString(strDeviceId, pDeviceId);
}


PUBFUNC	void MSD_HIGH_GetInternalDeviceName(char * deviceName, unsigned long buffer_size)
{
	DEVICE_GetInternalDeviceName( deviceName, buffer_size);
}

/** @brief gets the name of the internal device.

	@param [out] deviceName the name of the internal device
	@param [in] buffer_size the size of the buffer to hold the name. Must be big enough.
*/

static void DEVICE_GetInternalDeviceName(char * deviceName, unsigned long buffer_size)
{
	XDEBUG_DEFINE_FUNC(DEVICE_GetInternalDeviceName);
	XDEBUG_ASSERT (buffer_size >= MSD_INTERNAL_DEVICE_NAME_BUFFER) ;
	ARGSUSED_INT((int)buffer_size); 
	
	strcpy(deviceName,MSD_INTERNAL_DEVICE_SYSTEM_ID);
	/* TSTAUX_GetDevieName_by_config() is not compiled for Fusion.  In the 
	 * Fusion case, we use the string MSD_INTERNAL_DEVICE_SYSTEM_ID above.
	 * It also not compiled for XTVFS utility and should run only for CUNIT*/
#if defined(XTVSER_FEATURE_XTVFS_TEST_SUPPORT) && !defined(FUSION) && !defined(XTVFS_UTILITY)
		strcpy (deviceName,TSTAUX_GetDeviceName_by_config());
#endif
}

/** @brief Add a device belonging to a given driver and assigns a device ID.

  This function does not check that the driverId belongs to a valid driver.
  This is caller responsibility to validate that.

  @param [in] driverId Driver that registers this device
  @param [in] deviceName the name of the device to add. If NULL, then the method will 
						invent a name.
  @param [out] pDeviceID ID assigned to the device. 
  NULL may be passed for this parameter. In this case the function assigns the ID
  zero to the device which means this is the internal device.
  The function assumes (and does not validate) that the internal device will not 
  be added twice.

*/
static XSTATUS DEVICE_Add(DRIVER_ID driverId, char * deviceName, MSD_DEVICE_ID *pDeviceID)
{
	XSTATUS		stat = X_ERROR;
	MSD_DEVICE* pDev = 0;
	MSD_DEVICE_ID	devId;
	int			semTaken = FALSE;
	int			i;

	XDEBUG_DEFINE_FUNC(DEVICE_Add)

	OS_CLAIM_FSCRITICAL()
	semTaken = TRUE;

	/*
	   incrementalDeviceId is initialized to 0.
	   In legacy, the device ID is used when calling XT-T064 API.
	   It is assumed that internal disk is the first one to be binded such that its
	   device ID will be 0 and it is never unbinded/rebinded.
	   Of course it can be unmounted/remounted as happens in format.
	   Legacy drivers assume that for the internal device the
	   device ID is 0!!!!!!!
	   In MOR (xtvhdlinux.c) handles every device ID
	  */
	devId = incrementalDeviceId;
	incrementalDeviceId++;

	for(i=0;i<MAX_DEVICES; i++)
	{
		if(MSD_DEVICE_STATE_FREE == msd_devices[i].devState)
		{
			pDev = &msd_devices[i];
			break;
		}
	}
	XERR_CHECK_RAISE(NULL != pDev, stat, X_ERROR);
	
	pDev->devId = devId;
	pDev->devState = MSD_DEVICE_STATE_CONNECTED;
	pDev->pOwningDriver = DRIVER_FindById(driverId);
	if (NULL == deviceName) {
		/* this call to sprintf is not risky, as all of the parameters are under our control.
		 DevSysteId size is controlled by us, MSD_DEVICE_STR_PREFIX is determined by us, and the string representation
		 of devId is bound by the largest decimal number expressed by an unsigned long. */
		sprintf(pDev->devSystemId, "%s%lu", MSD_DEVICE_STR_PREFIX, devId);
	} else {
		XERR_CHECK_RAISE(strlen(deviceName) < sizeof(pDev->devSystemId), stat, X_ERROR);
		strcpy(pDev->devSystemId, deviceName); 
	}

	*pDeviceID = devId;

	stat = X_OK;
XDEBUG_EXIT_POINT	
	if(TRUE == semTaken)
	{
		OS_RELEASE_FSCRITICAL()
	}
	XDEBUG_LOW_REPORT_3(0u, "added device: %lu by driver %lu, stat=0x%x", *pDeviceID, driverId,stat);

	return stat;
}

/*	Removes the device.
	In case the device is in use (i.e. a call to the drivers on this device 
	is taking place) this function will be delayed until the operation completes.
*/
static XSTATUS DEVICE_Remove(MSD_DEVICE_ID deviceId)
{
	MSD_DEVICE* pDevice = 0;
	int			semTaken = FALSE;
	XSTATUS		stat = X_ERROR;

	XDEBUG_DEFINE_FUNC(DEVICE_Remove);

	OS_CLAIM_FSCRITICAL()
	semTaken = TRUE;

	pDevice = DEVICE_Find(deviceId);
	XERR_GO(0 != pDevice);

	while(	MSD_DEVICE_STATE_IN_USE == pDevice->devState ||
			MSD_DEVICE_STATE_PENDING_DISCONNECTION == pDevice->devState)
	{
		/* may be set multiple time - for simplicity */
		pDevice->devState = MSD_DEVICE_STATE_PENDING_DISCONNECTION;
		OS_RELEASE_FSCRITICAL()
		semTaken = FALSE;

		XDEBUG_CAUTION_0(0u, "sleeping for 10 milli because device is in use");

		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/100);

		OS_CLAIM_FSCRITICAL()
		semTaken = TRUE;
	}
	pDevice->devState = MSD_DEVICE_STATE_FREE;

	stat = X_OK;
XDEBUG_EXIT_POINT	
	if(TRUE == semTaken)
	{
		OS_RELEASE_FSCRITICAL()
	}
	return stat;

}

static XSTATUS DEVICE_Open(MSD_DEVICE* pDevice, XHddLow_DRIVE_INFO* pInfo)
{
	XSTATUS		stat = X_ERROR;

	XDEBUG_DEFINE_FUNC(DEVICE_Open);

	if(NULL != pDevice->pOwningDriver->cbOpen) {
		stat = pDevice->pOwningDriver->cbOpen(pDevice->devId, pInfo);
		XERR_GO_P(X_OK, stat);
	} else {
		stat = pDevice->pOwningDriver->cbGetNumSectors(pDevice->devId, &pInfo->TotalLba);
		XERR_GO_P(X_OK, stat);

		pInfo->SectorSize = 512;
		pInfo->NumCylinders = 1023; 
		pInfo->NumHeads = 255; 
		pInfo->SecPTrack = 63;
		pInfo->MediaDescriptor = 0xf8;
		pInfo->AllocationUnit = 0;
		pInfo->Reserved[0] = 0;
		pInfo->Reserved[1] = 0;
		pInfo->MemBufAlignment = 0;	
		/* 
		    It is assumed that if the physical sector size of the device is 4k
		    then the callback cbOpen (above) is set.
		    So the field Reserved is not set to the physical sector size 
		 */
		memset(pInfo->Reserved, 0, sizeof(pInfo->Reserved));
	}

	stat = X_OK;
XDEBUG_EXIT_POINT	

	return stat;

}


/* Call driver function to read from device.
It is caller's responsibility to get and release permissions to use device
before and after this call respectively.
*/
static XSTATUS DEVICE_Read(MSD_DEVICE* pDevice, XSECTOR lba, void *buffer, XUSHORT count)
{
	XSTATUS		stat = X_ERROR;

	XDEBUG_DEFINE_FUNC(DEVICE_Read);


	XERR_CHECK_RAISE(NULL != pDevice->pOwningDriver->cbRead,stat,X_ERROR);
	stat = pDevice->pOwningDriver->cbRead(pDevice->devId, lba, buffer, count);
	XERR_GO_P(X_OK, stat);

	stat = X_OK;
XDEBUG_EXIT_POINT	

	return stat;
}

/* Call driver function to write into device.
It is caller's responsibility to get and release permissions to use device
before and after this call respectively.
*/
static XSTATUS DEVICE_Write(MSD_DEVICE* pDevice, XSECTOR lba, void *buffer, XUSHORT count)
{
	XSTATUS		stat = X_ERROR;

	XDEBUG_DEFINE_FUNC(DEVICE_Write);

	XERR_CHECK_RAISE(NULL != pDevice->pOwningDriver->cbWrite,stat,X_ERROR);
	stat = pDevice->pOwningDriver->cbWrite(pDevice->devId, lba, buffer, count);
	XERR_GO_P(X_OK, stat);

	stat = X_OK;
XDEBUG_EXIT_POINT	

	return stat;
}


static XSTATUS DEVICE_Flush(MSD_DEVICE* pDevice)
{
	XSTATUS		stat = X_ERROR;

	XDEBUG_DEFINE_FUNC(DEVICE_Flush);
	/** This function does not return an error if it is not registered, as we do not want to 
		tell XTVFS that the Flush has failed when actually the driver that registered the device has
		no flush operation, and it is actually not needed.
	*/

	if (NULL != pDevice->pOwningDriver->cbFlush) 
	{
		stat = pDevice->pOwningDriver->cbFlush(pDevice->devId);
		XERR_GO_P(X_OK, stat);
	}

	stat = X_OK;
XDEBUG_EXIT_POINT	

	return stat;
}

static XSTATUS DEVICE_GetSerialNumber(MSD_DEVICE *pDevice, char * pSerialno)
{
	XSTATUS		stat = X_ERROR;
	XDEBUG_DEFINE_FUNC(DEVICE_GetSerialNumber);
	/**
		If the driver that registered does not require the getSerialNumber operation to be performed on a device, 
		we do not want to cause XTVFS to think that the operation failed. This may fail the mount operation with 
		no actual reason. 
	*/

	if (NULL != pDevice->pOwningDriver->cbGetSerialNumber) {
		stat = pDevice->pOwningDriver->cbGetSerialNumber(pDevice->devId,pSerialno);
		XERR_GO_P(X_OK, stat);
	}

	stat = X_OK;
XDEBUG_EXIT_POINT	

	return stat;
}


static XSTATUS DEVICE_ExacATACommand(MSD_DEVICE *pDevice, XHDDLOW_ATA_CMD *  pATACmd, 
                char * pBuf, unsigned int BufSize, unsigned int * pResultSize, XHddLow_ATA_finished_cb_ptr pcb)
{
	XSTATUS		stat = X_ERROR;
	XDEBUG_DEFINE_FUNC(DEVICE_ExacATACommand);

	XERR_CHECK_RAISE(NULL != pDevice->pOwningDriver->cbExacATACommand,stat,X_ERROR);
	stat = pDevice->pOwningDriver->cbExacATACommand((int)pDevice->devId, pATACmd, pBuf, BufSize, pResultSize, pcb);
	XERR_GO_P(X_OK, stat);

	stat = X_OK;
XDEBUG_EXIT_POINT	

	return stat;
}



/* Find the id of the device with the provided system device identifier.
*/
static XSTATUS DEVICE_GetIdFromString(char *strDeviceId, MSD_DEVICE_ID *pDeviceId)
{
	XSTATUS	stat = X_ERROR;
	unsigned int i;

	XDEBUG_DEFINE_FUNC(DEVICE_GetIdFromString);
	XDEBUG_LOW_REPORT_1(0u,"Enter: device identifier string: %s", strDeviceId);

	*pDeviceId = INVALID_DEVICE_ID;

	OS_CLAIM_FSCRITICAL()

	for(i=0; i<MAX_DEVICES; i++)
	{
		if((MSD_DEVICE_STATE_FREE  != msd_devices[i].devState) &&
			(0 == strcmp(msd_devices[i].devSystemId, strDeviceId))  )
		{
			*pDeviceId = msd_devices[i].devId;
			break;
		}
	}

	OS_RELEASE_FSCRITICAL()

	stat = X_ERROR; 
	XERR_GO(INVALID_DEVICE_ID != *pDeviceId);

	stat = X_OK;
XDEBUG_EXIT_POINT

	XDEBUG_LOW_REPORT_1(0u,"Exit: device identifier number: %lu", *pDeviceId);
	return stat;

}

#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS

/* Call driver function to get number of sectors in device.
It is caller's responsibility to get and release permissions to use device
before and after this call respectively.
*/
static XSTATUS DEVICE_GetNumSectors(MSD_DEVICE* pDevice, XULONG *pNumSectors)
{

	XSTATUS		stat = X_ERROR;

	XDEBUG_DEFINE_FUNC(DEVICE_GetNumSectors);

	XDEBUG_LOW_REPORT_0(0u,"Enter:");
	stat = X_ERROR;
	XERR_GO(0 != pDevice->pOwningDriver->cbGetNumSectors);

	stat = pDevice->pOwningDriver->cbGetNumSectors(pDevice->devId, pNumSectors);
	XERR_GO_P(X_OK, stat);

	stat = X_OK;
XDEBUG_EXIT_POINT	
	XDEBUG_LOW_REPORT_1(0u,"Exit: stat=0x%x",stat);

	return stat;

}

static XSTATUS DEVICE_GetString(MSD_DEVICE_ID deviceId, char *strDeviceId)
{
	MSD_DEVICE* pDevice = 0;
	int			semTaken = FALSE;
	XSTATUS		stat = X_ERROR;

	XDEBUG_DEFINE_FUNC(DEVICE_GetString)

	OS_CLAIM_FSCRITICAL()
	XDEBUG_LOW_REPORT_0(0u,"Enter:");
	semTaken = TRUE;

	pDevice = DEVICE_Find(deviceId);
	XERR_GO(0 != pDevice);

	strncpy(strDeviceId, pDevice->devSystemId, MAX_SYS_ID-1); /*TBD: replace MAX_SYS_ID with value from connection manager */
	strDeviceId[MAX_SYS_ID-1] = 0;

	stat = X_OK;
XDEBUG_EXIT_POINT	
	if(TRUE == semTaken)
	{
		OS_RELEASE_FSCRITICAL()
	}
	XDEBUG_LOW_REPORT_1(0u,"Exit: stat=0x%x",stat);
	return stat;	
}

/** @brief returns true if the device ID belons to the internal device.

	@param [in] deviceId the device ID.
	@param [in] pIsInternalDevice if the given device ID belong to the internal device..
	
	@retval X_OK	
	@retval X_ERROR.
*/
static XSTATUS DEVICE_IsInternalDevice(MSD_DEVICE_ID deviceId, int *pIsInternalDevice)
{
	XSTATUS			stat;
	unsigned char 	device_name[MAX_SYS_ID];
	unsigned char 	internal_device_name[MSD_INTERNAL_DEVICE_NAME_BUFFER];

	XDEBUG_DEFINE_FUNC(DEVICE_IsInternalDevice)
		
	XDEBUG_LOW_REPORT_0(0u,"Enter:");
	stat = DEVICE_GetString(deviceId, device_name);
	XERR_GO(X_OK == stat);

	DEVICE_GetInternalDeviceName(internal_device_name, MSD_INTERNAL_DEVICE_NAME_BUFFER);
	if (0 == strcmp(internal_device_name, device_name)) {
		*pIsInternalDevice = TRUE;
	}
	else {
		*pIsInternalDevice = FALSE;
	}

XDEBUG_EXIT_POINT	
	XDEBUG_LOW_REPORT_1(0u,"Exit: stat=0x%x",stat);
	return stat;
}
#endif
/*	Returns a pointer to a device according to device id.

	If the device is not disconnecting, marks the device as in-use and
	returns a pointer to the device.
	
	It is not expected that the device will already be in use since this
	should be blocked by upper layer (claim disk access). 

  	If the device is disconnecting or can't be found (which may happen if it
	was already disconnected), does nothing and returns NULL.
*/
static MSD_DEVICE* DEVICE_Take(MSD_DEVICE_ID deviceId)
{
	MSD_DEVICE* pDevice = 0;
	XDEBUG_DEFINE_FUNC(DEVICE_Take);


	OS_CLAIM_FSCRITICAL()

	pDevice = DEVICE_Find(deviceId);

	if(pDevice)
	{
		ASSERT_OR_PRINT_NO_DISK(pDevice->devState != MSD_DEVICE_STATE_IN_USE); 

		/* device can be used */
		if(MSD_DEVICE_STATE_CONNECTED == pDevice->devState)
		{
			pDevice->devState = MSD_DEVICE_STATE_IN_USE;			
		}
		else /* device is disconnecting - forbid use */
		{
			XDEBUG_ERROR_2(0u, "Request to use device %lu declined. Device state is %d", 
				pDevice->devId, pDevice->devState);
			pDevice = 0;
		}
	}
	else /* device not found at all */
	{
		XDEBUG_ERROR_1(0u, "Device %lu not found", deviceId);
	}

	OS_RELEASE_FSCRITICAL()

	return pDevice;
}

/* After the device has been used, release it and mark it as 'connected'.
If it is pending disconnection, allow the disconnection operation to complete.
*/
static void DEVICE_Give(MSD_DEVICE *pDevice)
{

	/* If we got here, we 'took' the device so we can't be 'connected'. */
	assert(pDevice->devState != MSD_DEVICE_STATE_CONNECTED);

	OS_CLAIM_FSCRITICAL()

	if(pDevice->devState == MSD_DEVICE_STATE_PENDING_DISCONNECTION)
	{
		/* allows completion of the disconnection (checked by time loop) */
		pDevice->devState = MSD_DEVICE_STATE_DISCONNECTION_GRANTED;
	}
	else
	{
		assert(pDevice->devState == MSD_DEVICE_STATE_IN_USE);
		pDevice->devState = MSD_DEVICE_STATE_CONNECTED;
	}

	OS_RELEASE_FSCRITICAL()
}

/* utility function used to find a device by id. Does not perform any lock.
*/
static MSD_DEVICE* DEVICE_Find(MSD_DEVICE_ID deviceId)
{
	MSD_DEVICE* pDevice = 0;
	int i;

	/* find the device by its ID */
	for(i=0; i<MAX_DEVICES; i++)
	{
		if((MSD_DEVICE_STATE_FREE  != msd_devices[i].devState) &&
			(msd_devices[i].devId == deviceId) )
		{
			pDevice = &msd_devices[i];
			break;
		}
	}
	return pDevice;
}

/* DRIVER API*/
static DRIVER_ID DRIVER_Register(char *driverName)
{
	DRIVER_ID				driverId = INVALID_DRIVER_ID;
	unsigned long			driverIndex = (unsigned long)(-1); /* The need to convert driverId <--> driverIndex 
								     is because 0 is the invalid driver ID. */
	int			semTaken = FALSE;

	XDEBUG_DEFINE_FUNC(DRIVER_Register)

	OS_CLAIM_FSCRITICAL()
	semTaken = TRUE;

	XERR_GO(MAX_DRIVERS > num_registered_drivers);
	driverIndex = num_registered_drivers;
	num_registered_drivers++;

	driverId = driverIndex+1;

	msd_drivers[driverIndex].isFinalized = FALSE;
	msd_drivers[driverIndex].cbGetNumSectors = NULL;
	msd_drivers[driverIndex].cbRead = NULL;
	msd_drivers[driverIndex].cbWrite = NULL;
	msd_drivers[driverIndex].cbOpen = NULL;
	msd_drivers[driverIndex].cbFlush = NULL; 
	msd_drivers[driverIndex].cbGetSerialNumber = NULL; 
	msd_drivers[driverIndex].cbExacATACommand = NULL; 

	strncpy(msd_drivers[driverIndex].driverName,
			driverName,
			DRIVER_NAME_SIZE - 1);
	/* set null termination because strncpy doesn't do it if string is too long. */
	msd_drivers[driverIndex].driverName[DRIVER_NAME_SIZE - 1] = 0;


XDEBUG_EXIT_POINT	
	if(TRUE == semTaken)
	{
		OS_RELEASE_FSCRITICAL()
	}
	return driverId;
}

/* Returns a pointer to the driver given an ID
Returns NULL (0) if the driver ID does not represent 
a registered driver.
*/
static MSD_DRIVER* DRIVER_FindById(DRIVER_ID driverId)
{
	MSD_DRIVER*		retDriver = 0;
	int	driverIndex = (int) (driverId - 1);
	
	/* No need to take a semaphore since drivers can't unregister */
	if (driverIndex >= 0 && driverIndex < MAX_DRIVERS)
	{
		retDriver = &(msd_drivers[driverIndex]);
	}
	return retDriver;
}

/* Initializes the MSD if it has not been already initialized.
*/
static void MSD_Init()
{
	int i;

	if (FALSE == isInitialized) /* check first time unprotected to avoid taking semaphores too often. */
	{
		OS_CLAIM_FSCRITICAL()
		if (FALSE == isInitialized) /* check again - no protected to avoid double init in case of race condition. */
		{
			for (i=0;i< MAX_DEVICES;i++)
			{
				msd_devices[i].devState = MSD_DEVICE_STATE_FREE;
			}
			isInitialized = TRUE;
		}
		XDEBUG_ASSERT(MSD_INTERNAL_DEVICE_NAME_BUFFER > strlen(MSD_INTERNAL_DEVICE_SYSTEM_ID)); 
		OS_RELEASE_FSCRITICAL()
	}
}

#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS

PUBFUNC void XMW_CONMGR_FreeEvent (XCONMGR_MESSAGE *msg)
{
	int i ; 
	XDEBUG_DEFINE_FUNC(XMW_CONMGR_FreeEvent); 
	XDEBUG_API_1(0u, "Enter: msg = 0x%x", msg); 

	OS_CLAIM_FSCRITICAL()
	for (i=0 ; i < MAX_CONMGR_MESSAGES ; ++i) {
		if (&conmgr_message_object_pool[i].message == msg) {
			assert (TRUE == conmgr_message_object_pool[i].valid_entry); 
			conmgr_message_object_pool[i].valid_entry = FALSE; 
			break ; 
		}
	}
	OS_RELEASE_FSCRITICAL()
	assert (i < MAX_CONMGR_MESSAGES) ;
	XDEBUG_API_0(0u,"Exit:"); 
}

PUBFUNC XSTATUS XMW_CONMGR_Init (void)
{
	int i ; 
	XSTATUS stat = X_ERROR ; 
	unsigned char 	internal_device_name[MSD_INTERNAL_DEVICE_NAME_BUFFER];

	XDEBUG_DEFINE_FUNC(XMW_CONMGR_Init); 
	XDEBUG_API_0(0u,"Enter:"); 

	CONMGR_change_state(CONMGR_EVENT_INIT) ; 

	DEVICE_GetInternalDeviceName(internal_device_name, MSD_INTERNAL_DEVICE_NAME_BUFFER);

	/* this initialization need not be locked, as the mutual exclusion of the access to the 
	   message pool is achieved by the connection manager state mechanism.*/
	for (i=0 ; i < MAX_CONMGR_MESSAGES ; ++i) {
		conmgr_message_object_pool[i].valid_entry = FALSE; 
	}

	for (i=0 ; i < MAX_DEVICES ; ++i) 
	{
		if (   (MSD_DEVICE_STATE_FREE != msd_devices[i].devState) 
			&& (0 != strcmp(internal_device_name, msd_devices[i].devSystemId))) {
			stat = CONMGR_AllocateAndNotify(msd_devices[i].devId, XCONMGR_DEV_ADD); 
			XERR_GO_P(X_OK, stat);
		}
	}

	stat = X_OK ; 
XDEBUG_EXIT_POINT
	if (X_OK != stat) {
		CONMGR_change_state(CONMGR_EVENT_INIT_FAILED) ; 
	} else {
		CONMGR_change_state(CONMGR_EVENT_INIT_DONE) ; 
	}

	XDEBUG_API_1(0u,"Exit: stat = 0x%x",X_OK); 
	return stat ; 
}

PUBFUNC void XMW_CONMGR_Close (void)
{
	XDEBUG_DEFINE_FUNC(XMW_CONMGR_Close);
	XDEBUG_API_0(0u,"Enter:"); 

	CONMGR_change_state(CONMGR_EVENT_CLOSE) ; 

	XDEBUG_API_0(0u,"Exit:"); 
}

static void CONMGR_change_state(CONMGR_EVENT conmgr_event) 
{
	int is_done = FALSE ; 
	XDEBUG_DEFINE_FUNC(CONMGR_change_state) ;

	OS_CLAIM_FSCRITICAL()
	while (FALSE == is_done) {
		is_done = TRUE ; 
		switch (conmgr_event) {
		case CONMGR_EVENT_INIT :
			switch (s_CONMGR_state) {
			case CONMGR_STATE_DEVICE_ADD_REMOVE_NOT_INITIALIZED : 
				CONMGR_internal_delay(&is_done); 
				break ; 
			case CONMGR_STATE_NOT_INITIALIZED : 
				s_CONMGR_state = CONMGR_STATE_INITIALIZING;
				break ; 
			default : 
				assert(0) ; 
				break ; 
			}
			break ; 
		case CONMGR_EVENT_INIT_DONE : 
			switch (s_CONMGR_state) {
			case CONMGR_STATE_INITIALIZING : 
				s_CONMGR_state = CONMGR_STATE_INITIALIZED; 
				break ; 
			default : 
				assert(0); 
				break ; 
				}
			break ; 
		case CONMGR_EVENT_MSD_DEVICE_NOTIFY : 
			switch (s_CONMGR_state) {
			case CONMGR_STATE_NOT_INITIALIZED : 
				s_CONMGR_state = CONMGR_STATE_DEVICE_ADD_REMOVE_NOT_INITIALIZED; 
				break ;
			case CONMGR_STATE_INITIALIZED : 
				s_CONMGR_state = CONMGR_STATE_DEVICE_ADD_REMOVE_INITIALIZED ;
				break ; 
			case CONMGR_STATE_INITIALIZING : 
				CONMGR_internal_delay(&is_done); 
				break ; 
			case CONMGR_STATE_DEVICE_ADD_REMOVE_INITIALIZED : 
				CONMGR_internal_delay(&is_done); 
				break ; 
			case CONMGR_STATE_DEVICE_ADD_REMOVE_NOT_INITIALIZED : 
				CONMGR_internal_delay(&is_done); 
				break ; 
			default : 
				assert(0) ; 
				break ; 
			}
			break ; 
		case CONMGR_EVENT_MSD_DEVICE_NOTIFY_DONE : 
			switch (s_CONMGR_state) {
			case  CONMGR_STATE_DEVICE_ADD_REMOVE_INITIALIZED : 
				s_CONMGR_state = CONMGR_STATE_INITIALIZED ;
				break ; 
			case  CONMGR_STATE_DEVICE_ADD_REMOVE_NOT_INITIALIZED : 
				s_CONMGR_state = CONMGR_STATE_NOT_INITIALIZED ; 
				break ; 
			default : 
				assert(0); 
				break ;
			}
			break ; 
		case CONMGR_EVENT_CLOSE : 
			switch (s_CONMGR_state) {
			case CONMGR_STATE_INITIALIZED : 
				s_CONMGR_state = CONMGR_STATE_NOT_INITIALIZED ; 
				break ; 
			case CONMGR_STATE_DEVICE_ADD_REMOVE_INITIALIZED: 
				CONMGR_internal_delay(&is_done); 
				break ; 
			default : 
				assert(0); 
				break; 
			}
			break ; 
		case CONMGR_EVENT_INIT_FAILED :
			switch (s_CONMGR_state) {
			case CONMGR_STATE_INITIALIZING : 
				s_CONMGR_state = CONMGR_STATE_NOT_INITIALIZED ;
				break ; 
			default : 
				assert(0); 
				break ; 
			}
		default :
			assert(0); 
			break ; 
		}; 
	}
	OS_RELEASE_FSCRITICAL()
}

static void CONMGR_internal_delay(int *is_done)
{
	OS_RELEASE_FSCRITICAL()
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/100);
	OS_CLAIM_FSCRITICAL()

	*is_done = FALSE ; 
}

static XSTATUS CONMGR_AllocateAndNotify(MSD_DEVICE_ID deviceID, XCONMGR_EVENT event_info)
{
		XCONMGR_MESSAGE *notify_message ; 
		XSTATUS stat = X_ERROR; 
		int releaseFlg = 0;
		XDEBUG_DEFINE_FUNC(CONMGR_AllocateAndNotify); 

		if ( (CONMGR_STATE_INITIALIZING == s_CONMGR_state) || (CONMGR_STATE_DEVICE_ADD_REMOVE_INITIALIZED == s_CONMGR_state) ) {

			stat = CONMGR_allocate_data(&notify_message) ; 
			XERR_GO_P(X_OK, stat);

			releaseFlg = 1;

			stat = CONMGR_fill_information(notify_message, deviceID, event_info);
			XERR_GO_P(X_OK, stat);

			stat = X48_CONMGR_NotifyEvent(notify_message); 
			XERR_GO_P(X_OK, stat);
			/*We assume that if  X48_CONMGR_NotifyEvent was called and succeeded, message was freed */
			releaseFlg = 0;
		}

		stat = X_OK ; 
		XDEBUG_EXIT_POINT
#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
		if (releaseFlg)
		{
			/*if function failed, release the message for future use*/
			XMW_CONMGR_FreeEvent(notify_message);
		}
#endif
		return stat ;
}

static XSTATUS CONMGR_fill_information(XCONMGR_MESSAGE *msg, MSD_DEVICE_ID deviceId, XCONMGR_EVENT event_info)
{
	XSTATUS stat = X_ERROR ; 
	int devTaken = FALSE ; 
	MSD_DEVICE*	pDevice = NULL ; 
	XDEBUG_DEFINE_FUNC(CONMGR_fill_information); 


	msg->event = event_info ; 
	msg->extra_len = 0 ; 
	msg->extra_info = NULL ;
	msg->sect_size = 512 ;
	msg->dev_desc = XCONMGR_DEV_MEDIA_FLASH | XCONMGR_DEV_INTERNAL ; 
	DEVICE_GetString(deviceId,(char*)msg->device_name); 
	msg->num_sect_hi = 0 ;

	pDevice = DEVICE_Take(deviceId);	
	XERR_GO(NULL != pDevice); 
	devTaken = TRUE ; 

#ifndef XTVSER_WINDOWS_ENVIRONMENT
	stat = DEVICE_GetNumSectors(pDevice, &msg->num_sect_lo);
	XERR_GO(X_OK == stat); 
#endif
	stat = X_OK ; 

XDEBUG_EXIT_POINT

	if (TRUE == devTaken) {
		DEVICE_Give(pDevice);
	}
	return stat ; 
}

static XSTATUS CONMGR_allocate_data(XCONMGR_MESSAGE **msg)
{
	int i ; 
	int is_done = FALSE ; 
	XSTATUS stat = X_ERROR; 
	XDEBUG_DEFINE_FUNC(CONMGR_allocate_data); 	
	
	OS_CLAIM_FSCRITICAL()
	while (FALSE == is_done) {
		is_done = TRUE ; 
		for (i=0 ; i < MAX_CONMGR_MESSAGES ; ++i) {
			if (FALSE == conmgr_message_object_pool[i].valid_entry) {
				conmgr_message_object_pool[i].valid_entry =  TRUE ; 
				*msg = &conmgr_message_object_pool[i].message; 
				stat = X_OK ; 
				is_done = TRUE ; 
				break ; 
			}
		}
		/* if there is no free object in the pool for allocation */
		if (MAX_CONMGR_MESSAGES == i) {
			XDEBUG_WARNING_0(0u,"Retrying allocation of connection manager message"); 
			CONMGR_internal_delay(&is_done); 
		}
	}
	OS_RELEASE_FSCRITICAL()
	return stat ; 
}

#endif











