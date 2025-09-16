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
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
#include "xdebug_ng.h"
#ifndef XDEVMAN_LABRAT_BUILD
#include "xtvfsapi.h"
#endif

/* project include files */
#include "deviceman_common.h"
#include "xporting.h"
#include "powerstate.h"
#include "xtvfsapi.h"

#include "tdate.h" /* for alarm.h */
#include "alarm.h"
#include "xtvhdtests.h"
#include "deviceman.h"

#include "xdev_manager.h"
#include "xdevman_task.h"
#include "xdev_discovery.h"
#include "xdev_factory.h"
#include "xdev_physical_device.h"
#include "xdev_logical_device.h"
#include "xt_t048.h"
#include "xtv_event_profiling.h"

#ifdef ENABLE_XTV_EVENT_PROFILING
extern EVENT_PROFILE XDEVMAN_EventProfile;
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XDEVMAN_TASK_NAME                "XDEVMAN_TASK"
#define XDEVMAN_TASK_STACK_SIZE          16384
#define XDEVMAN_ILLEGAL_ENTRY			 0xFFFFFFFF

#ifdef _OS_COMP_TASK_DEF_H_
#if defined XTVSER_CONFIG_MW_OPENTV
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define XDEVMAN_TASK_PRIORITY X_NDS_OS_PRIORITY_39
#else
#define XDEVMAN_TASK_PRIORITY E_XTV_XDEVMAN_TASK_PRIORITY
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
#elif defined XTVSER_CONFIG_PROJECT_MOR
#define XDEVMAN_TASK_PRIORITY X_NDS_OS_PRIORITY_77
#else
#error "INVALID CONFIG CHOSEN.Must Be XTVSER_CONFIG_PROJECT_MOR or XTVSER_CONFIG_MW_OPENTV"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#else
#if defined XTVSER_CONFIG_MW_OPENTV
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define XDEVMAN_TASK_PRIORITY X_NDS_OS_PRIORITY_39
#else
#define XDEVMAN_TASK_PRIORITY X_NDS_OS_PRIORITY_73
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
#elif defined XTVSER_CONFIG_PROJECT_MOR
#define XDEVMAN_TASK_PRIORITY X_NDS_OS_PRIORITY_77
#else
#error "INVALID CONFIG CHOSEN.Must Be XTVSER_CONFIG_PROJECT_MOR or XTVSER_CONFIG_MW_OPENTV"
#endif /* XTVSER_CONFIG_MW_OPENTV */
#endif/*_OS_COMP_TASK_DEF_H_*/

#define MANIPULATE(CONDITION,VAL) ((CONDITION)?(VAL++):((VAL)?(VAL--):VAL))


typedef struct XDEVMAN_USER_
{
	XDEVMAN_USER_HANDLE hUser;
	char	pUserName[XDEVMAN_MAX_USER_NAME_LENGTH];
	XBOOL NotifyDeviceTypes[E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST];
	XDEVMAN_NATIVE_USER_CALLBACK	notifyFunc;
	XULONG nData;
	XBOOL bIsXtvClient;
} XDEVMAN_USER;

#ifdef XTVSER_CONFIG_PROJECT_MOR
typedef struct _XDEVMAN_NATIVE_CLIENT_INFO
{
	XDEVMAN_CLIENT_ID nativeClientId;
	char	clientName[XDEVMAN_MAX_USER_NAME_LENGTH];		/* client name - for debug purposes */
	XDEVMAN_NOTIFY_CALLBACK	notifyFunc;		/* client notify function */
	XULONG nUserData;

} XDEVMAN_NATIVE_CLIENT_INFO;

XDEVMAN_NATIVE_CLIENT_INFO	xDevmanNativeClients[XDEVMAN_MAX_USERS];

/* DEVICEMAN internal states*/
typedef enum XDEVMAN_POWER_STATE_INT_
{
    E_XDEVMAN_POWER_STATE_INT_UNDEF = 0,    /* device not connected or not initialized */

    E_XDEVMAN_POWER_STATE_INT_ON,       /* device power is on - it can be accessed */
    E_XDEVMAN_POWER_STATE_INT_OFF,      /* device power is off - it can NOT be accessed */
    E_XDEVMAN_POWER_STATE_INT_TURNING_ON,       /* device power is turning on but its not on yet - it can NOT be accessed */
    E_XDEVMAN_POWER_STATE_INT_TURNING_OFF,      /* device power is turning off - it can NOT be accessed */
    E_XDEVMAN_POWER_STATE_INT_TESTING,      /* device testing is on */
    E_XDEVMAN_POWER_STATE_INT_FINISH_TESTING,  /*the device testing is finished*/
    E_XDEVMAN_POWER_STATE_INT_ABORT_TESTING,        /* The device testing is aborted */
    E_XDEVMAN_POWER_STATE_INT_WAITING_TO_TURN_OFF,  /* Waiting for XDEVMAN_DISK_POWER_OFF_DELAY_TIME_MILLI_SEC after which disk will
                                                        be turned off. Will be used only when XTVSER_ENABLE_PRE_SPINDOWN_NOTIFICATION
                                                        is enabled */
    E_XDEVMAN_POWER_STATE_INT_LAST /* enum last value */
} XDEVMAN_POWER_STATE_INT;


typedef struct XDEVMAN_POWER_CONTROL_INFO_
{
	/* the following fields are common for all devices power control */
	XBOOL isPowerControl;		/* is the device power control active */

	XBOOL clientPowerSave[XDEVMAN_MAX_USERS];		/* does each client need power saving in the device */
	XBOOL clientPowerNeed[XDEVMAN_MAX_USERS];		/* does each client need power in the device */
	XBOOL clientChangeRequested[XDEVMAN_MAX_USERS];		/* does each client need power in the device */

	XDEVMAN_POWER_SAVE_MODE powerSaveMode; /* current power-save mode */
	XDEVMAN_POWER_STATE_INT powerState; 	/* current power state */
	XULONG	powerStateStartTime; 	/* current power state start time - for various timeouts */
	XULONG	lastDeviceUsageTime; 	/* Last time when the device was used (power on requested)*/
	XBOOL 	inPowerStateTransition; /* flag, TRUE if the device is in power state transition - a state change was requested but not completed */

	ALARM_REL	timer;		/* alarm timer to change state */
	XBOOL timerIsSet; 	/* flag, TRUE if timer is set */
	XTIME last_time_dst_activated; /*the last time the dst was acivated*/
	XBOOL testSucceeded;

	/* the following fields are per device type - we could make it a union of structs. Dany K., 5/2003*/

	/* if the device is a disk : */
	XCHAR	fsDriveName[4];		/* XTVFS drive name */
	XLONG	fsPowerStates; 	/* supported XTVFS power states */
	XTV_POWER_STATE		fsPowerOffState;		/* name of the "power off" state - different disks support different states */
	XTV_POWER_STATE		fsPowerOnState;		/* name of the "power on" state - for transition to "on" thru another state */
	XTV_POWER_STATE		nextFsPowerState; 	/* next FS power state to be requested - if the device is in transition between states */
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
	XTIME last_dsd_UTC_time; /*the last time disk spin down happened */
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/
	XBOOL bNotifyAllClients;
} XDEVMAN_POWER_CONTROL_INFO;
#endif /*XTVSER_CONFIG_PROJECT_MOR*/

typedef struct XDEVMAN_NOTIFICATION_
{
	XULONG m_nNotificationID;
	XCLIENT_ID m_nClientID;
	XNOTIFY_PAYLOAD m_Payload;
}XDEVMAN_NOTIFICATION;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#ifdef XTVSER_CONFIG_PROJECT_MOR
#define XDEVMAN_WAIT_POWER_SLEEP (300) /* sleep period for tasks that wait for a specific device */

#define XDEVMAN_PROCESS_INFO_CONTROL_VERSION (0x02)

#define XDEVMAN_PROCESS_INFO_CONTROL_VALUE (0xDEF00DEF)

#define XDEVMAN_DISK_MIN_POWER_ON_TIME_SEC	(30) /* disk minimal required power on time (seconds) or 0 if none - to avoid frequent power offs */

#define XDEVMAN_ANSI_TIME_IN_THE_PAST (1100000000) /*ansi time in seconds in the past (from 1/1/1970)*/

#define PACK_NOTIFY_DATA_BYTE(b1, b2, b3, b4)	( ((b1) & 0xff) | (((b2) & 0xff) << 8) | (((b3) & 0xff) << 16) | (((b4) & 0xff) << 24) )
#define PACK_NOTIFY_DATA_SHORT(s1, s2)				( ((s1) & 0xffff) | (((s2) & 0xffff) << 16) )

#ifdef DELAY_POWER_OFF
#define XDEVMAN_DEVICE_POWER_OFF_DELAY			(30) /* Power off delay for devices */
#else
#define XDEVMAN_DEVICE_POWER_OFF_DELAY			(0) /* No delay */
#endif

#ifdef XTVSER_ENABLE_PRE_SPINDOWN_NOTIFICATION
#define XDEVMAN_DISK_POWER_OFF_DELAY_TIME_MILLI_SEC (10000) /* time delay after which disk will be turned off */
#endif

#ifdef XTVSER_FEATURE_DISK_SHORT_TEST
	#ifndef XTVSER_CFG_DST_TEST_RESOLUTION_TIME
		#error "Please define XTVSER_CFG_DST_TEST_RESOLUTION_TIME if you enable XTVSER_FEATURE_DISK_SHORT_TEST!!!"
	#else
		#define	XDEVMAN_TIME_RESOLUTION_FOR_DST_TEST (XTVSER_CFG_DST_TEST_RESOLUTION_TIME)
	#endif
#endif

#ifdef DEVICEMAN_CONFIG_EPG_TEST
#define EPG_NOTIFY_DELAY_SEC	20	/* notify EPG with a delay */
ALARM_REL	xdevman_TestTimer;
#endif

#ifdef XTVSER_FEATURE_DISK_SHORT_TEST
static XULONG XDevmanDSTInterval = XDEVMAN_TIME_RESOLUTION_FOR_DST_TEST;
#endif
#endif /*XTVSER_CONFIG_PROJECT_MOR*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_VAR(XDEV)
XDEBUG_DEFINE_FILE(__FILE__, XDEV)

static XDEVMAN_TASK XDevman_Task;

void *g_PvrTaskSemaphore = XNULL;

#ifdef USE_OSAL_INTERFACE_API
static OSAL_MUTEX XDevmanMutex;
#else
/* semaphore for access to device discovery stored info */
static void	*XDevmanSemaphore = XNULL;

unsigned long SemaphoreLockingThreadID = 0xFFFFFFFF;

unsigned long SemaphoreCount = 0;
#endif
XDEVMAN_PHYSICAL_DEVICE_HANDLE XDEVMAN_QUEUE_Devices[XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES];

XDEVMAN_PHYSICAL_DEVICE* XDevman_PDevices[XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES];

XDEVMAN_USER XDevman_Users[XDEVMAN_MAX_USERS];

#ifdef XTVSER_CONFIG_PROJECT_MOR
static XDEVMAN_POWER_CONTROL_INFO	XDevman_PdevicePowerCtrl[XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES];
#endif /*XTVSER_CONFIG_PROJECT_MOR*/

XBOOL XDevman_Terminating = XFALSE;

XULONG XDevmanNextNotificationID;

#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
XBOOL XDevmanImmDiskPowerOff = XFALSE;
#endif

XDEVMAN_NOTIFICATION XDevman_Notifications[XDEVMAN_TASK_MAX_MSGS_IN_QUEUE];

static XUSHORT num_of_clients_notified_for_disk_suspend = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
void XDEVMAN_MainFunc(void* pData);

XSTATUS InitPvrTaskSem(void);

XSTATUS XDEVMAN_ReceiveMessage(_in_ XMSG *msg);

PRVFUNC XDEVMAN_PHYSICAL_DEVICE* XDEVMAN_GetPhysicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);

PRVFUNC XSTATUS XDEVMAN_ConnectDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);

PRVFUNC XSTATUS XDEVMAN_DisconnectDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
	XBOOL bExtracted);

PRVFUNC XSTATUS XDEVMAN_CheckConnectionQueue(void);

PRVFUNC XSTATUS XDEVMAN_PrepareDevice(XDEVMAN_PHYSICAL_DEVICE* pDevice);

PRVFUNC XSTATUS XDEVMAN_StartDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);

PRVFUNC XSTATUS XDEVMAN_StopDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice,
	XBOOL bExtracted);

PRVFUNC XSTATUS XDEVMAN_TermDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice);

PRVFUNC XSTATUS XDEVMAN_ReleaseDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);

PRVFUNC XSTATUS XDEVMAN_FindUser(XCHAR* pcUserName, XDEVMAN_USER** ppUser);

PRVFUNC XSTATUS XDEVMAN_FindFreeUserEntry(XDEVMAN_USER** ppUser);

PRVFUNC XSTATUS XDEVMAN_GetUserIndex(XDEVMAN_USER_HANDLE hDeviceUser,
	XUSHORT *pnUserIndex);

PRVFUNC XSTATUS XDEVMAN_NotifyError(XDEVMAN_LOGICAL_DEVICE* pLDevice);

PRVFUNC XSTATUS XDEVMAN_NotifyUsers(XDEVMAN_LOGICAL_DEVICE* pLDevice,
	XUSHORT oldState, XUSHORT newState, XDEVMAN_STATE_TYPE stateType);

PRVFUNC XSTATUS XDEVMAN_OnPowerStateChange(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
										   XDEVMAN_STATE_TYPE state);

PRVFUNC XSTATUS XDEVMAN_OnStateChange(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
	XDEVMAN_STATE_TYPE state);

PRVFUNC XSTATUS XDEVMAN_RemoveUserForType(XUSHORT nUserIndex,
	XDEVMAN_LOGICAL_DEVICE_TYPE deviceType);
#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
PRVFUNC void XDEVMAN_DebugDisplay(void);
#endif /*!XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
PRVFUNC XSTATUS XDEVMAN_SendNotification(XULONG nNotificationID);

#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
PRVFUNC XSTATUS XDEVMAN_ImmDevicePowerOff(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice);
#endif

#ifdef XTVSER_CONFIG_PROJECT_MOR
PRVFUNC XSTATUS XDEVMAN_CheckDiskPowerState(XDEVMAN_PHYSICAL_DEVICE_HANDLE device, XBOOL isPowerSaving, XBOOL isPowerNeeded);

PRVFUNC XSTATUS XDEVMAN_CheckDevicePower(XDEVMAN_PHYSICAL_DEVICE_HANDLE device);

PRVFUNC XSTATUS XDEVMAN_AskForAcallToCheckDevicePower( XDEVMAN_PHYSICAL_DEVICE_HANDLE device );

PRVFUNC void XDEVMAN_FS_PowerNotify(char * fsDriveName, XTV_POWER_STATE fsPowerState);

void XDEVMAN_FSTestAbortCallback(char* 	drive_id,int	test_id,int  *abortResult);

#ifdef DEVICEMAN_CONFIG_EPG_TEST
PRVFUNC void XDEVMAN_Test_FS_PowerNotify(char * fsDriveName, XTV_POWER_STATE fsPowerState);
PRVFUNC XSTATUS XDEVMAN_TestTimerProc(ALARM_REL *timer);
#endif /* DEVICEMAN_CONFIG_EPG_TEST */

#endif /*XTVSER_CONFIG_PROJECT_MOR*/
/*---------------------------------------------------------------------------*/
/*--------------- callback functions ----------------------------------------*/
/*---------------------------------------------------------------------------*/

void XDEVMAN_PowerChangeNotify(XDEVMAN_PHYSICAL_DEVICE* pPDevice,
	XUSHORT oldState, XUSHORT newState, XBOOL bSendToUsers);

void XDEVMAN_StateChangeNotify(XDEVMAN_LOGICAL_DEVICE* pLDevice,
	XUSHORT oldState, XUSHORT newState, XBOOL bSendToUsers);

void XDEVMAN_NeedChangeNotify(XDEVMAN_LOGICAL_DEVICE* pLDevice,
	XUSHORT oldState, XUSHORT newState);

/*---------------------------------------------------------------------------*/
/*---------------- XDEVMAN_QUEUE class functions ----------------------------*/
/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XDEVMAN_QUEUE_Init(void);

PRVFUNC XSTATUS XDEVMAN_QUEUE_Term(void);

PRVFUNC XSTATUS XDEVMAN_QUEUE_Push(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);

PRVFUNC XSTATUS XDEVMAN_QUEUE_Pop(XDEVMAN_PHYSICAL_DEVICE_HANDLE *phPDevice);

PRVFUNC XSTATUS XDEVMAN_QUEUE_Remove(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);

/*---------------------------------------------------------------------------*/
/*--------------------- XDEVMAN_NOTIFICATION_QUEUE class --------------------*/
/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XDEVMAN_NOTIFICATION_QUEUE_Init(void);

PRVFUNC XSTATUS XDEVMAN_NOTIFICATION_QUEUE_Term(void);

PRVFUNC void XDEVMAN_ResetDevicePowerCtrl(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XSTATUS InitPvrTaskSem(void)
{
    XSTATUS status = X_OK;

    status = X_NDS_OS_CreateSemaphore(&(g_PvrTaskSemaphore), 0);
    if(status == X_NDS_OS_STATUS_FAIL)
    {
        XDEBUG_ASSERT_ZERO("Semaphore creation failed!!!");
        status = XDEVMAN_ERR_INIT_FAILURE;
    }
    return status;
}

XSTATUS XDEVMAN_InitInternal(void)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_InitInternal)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	int os_status = X_NDS_OS_STATUS_FAIL;
	int i = 0;
	int j = 0;

	XDEBUG_LOW_REPORT_0(0u, "XDEVMAN initialization started!");

	if(status == X_OK)
	{
#ifdef USE_OSAL_INTERFACE_API
        if(OSAL_STATUS_OK != OSAL_CreateMutex(&XDevmanMutex,NULL))
        {
            XDEBUG_ASSERT_ZERO("Mutex creation failed!!!");
			status = XDEVMAN_ERR_INIT_FAILURE;
        }
#else
        
		/* create semaphore, not locked */
		os_status = X_NDS_OS_CreateSemaphore(&(XDevmanSemaphore), 1);
		if(os_status == X_NDS_OS_STATUS_FAIL)
		{
			XDEBUG_ASSERT_ZERO("Semaphore creation failed!!!");
			status = XDEVMAN_ERR_INIT_FAILURE;
		}
#endif        
	}

	if(status == X_OK)
	{
		status = InitPvrTaskSem();
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		XDevman_Terminating = XFALSE;

		for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++)
		{
			XDevman_PDevices[i] = XNULL;
		}

		for(i=0; i<XDEVMAN_MAX_USERS; i++)
		{
			XDevman_Users[i].hUser = XDEVMAN_ILLEGAL_HANDLE;
			memset(XDevman_Users[i].pUserName,0, XDEVMAN_MAX_USER_NAME_LENGTH);
			XDevman_Users[i].notifyFunc = XNULL;
			XDevman_Users[i].nData = 0;
#ifdef  XTVSER_CONFIG_PROJECT_MOR
			memset(xDevmanNativeClients[i].clientName,0, XDEVMAN_MAX_USER_NAME_LENGTH);
			xDevmanNativeClients[i].nativeClientId = XDEVMAN_ILLEGAL_HANDLE;
			xDevmanNativeClients[i].nUserData = 0;
			xDevmanNativeClients[i].notifyFunc = XNULL;
#endif /*XTVSER_CONFIG_PROJECT_MOR*/
			for(j=0; j<E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST;j++)
			{
				XDevman_Users[i].NotifyDeviceTypes[j] = XFALSE;
			}
		}

		status = XDEVMAN_QUEUE_Init();
	}

	if(status == X_OK)
	{
		XDevmanNextNotificationID = 0;
		status = XDEVMAN_NOTIFICATION_QUEUE_Init();
	}

	if(status == X_OK)
	{
		XDevman_Task.IsInitiated = XFALSE;
		XDevman_Task.MessageHandler=XDEVMAN_ReceiveMessage;
		status = XDEVMAN_TASK_Init(XDEVMAN_TASK_NAME, XDEVMAN_TASK_PRIORITY,
			XDEVMAN_TASK_STACK_SIZE, XDEVMAN_MainFunc, &XDevman_Task);
	}

	if(status == X_OK)
	{
		status = XDEV_FACTORY_Init();
	}

	if(status == X_OK)
	{
		status = XDEV_DISCOVERY_Init();
	}

	if(status == X_OK)
	{
		status = XDEVMAN_PHYSICAL_DEVICE_Init(XDEVMAN_PowerChangeNotify);
	}

	if(status == X_OK)
	{
		status = XDEVMAN_LOGICAL_DEVICE_Init(XDEVMAN_StateChangeNotify,
			XDEVMAN_NeedChangeNotify);
	}
#ifdef  XTVSER_CONFIG_PROJECT_MOR
#if defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND)
	if ( status == X_OK )
	{
		status = XINIT_RegisterStateNotifyFunc(XDEVMAN_XINIT_Entermode_Callback, 0);
	}
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
#endif /*XTVSER_CONFIG_PROJECT_MOR*/
	/* init power Control Info */
	for (i=0;i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES;i++)
	{
		/* mark that no clients need power save on this device */
		for (j = 0; j < XDEVMAN_MAX_USERS; j++)
		{
			XDevman_PdevicePowerCtrl[i].clientPowerSave[j] = XFALSE;
			XDevman_PdevicePowerCtrl[i].clientPowerNeed[j] = XFALSE;
			XDevman_PdevicePowerCtrl[i].clientChangeRequested[j] = XFALSE;
		}

		XDevman_PdevicePowerCtrl[i].isPowerControl = XTRUE; /* by default we do not control the device power */
		XDevman_PdevicePowerCtrl[i].powerSaveMode = E_XDEVMAN_POWER_SAVE_MODE_UNDEF;	/* device disconnected */
		XDevman_PdevicePowerCtrl[i].powerState = E_XDEVMAN_POWER_STATE_INT_UNDEF;	/* device disconnected */
		XDevman_PdevicePowerCtrl[i].powerStateStartTime = 0;
		XDevman_PdevicePowerCtrl[i].lastDeviceUsageTime = 0;
		XDevman_PdevicePowerCtrl[i].inPowerStateTransition = XFALSE;
		XDevman_PdevicePowerCtrl[i].timerIsSet = XFALSE;
		XDevman_PdevicePowerCtrl[i].last_time_dst_activated.time=XDEVMAN_ANSI_TIME_IN_THE_PAST;
		XDevman_PdevicePowerCtrl[i].last_time_dst_activated.milli=0;
		XDevman_PdevicePowerCtrl[i].testSucceeded = XFALSE;
		XDevman_PdevicePowerCtrl[i].bNotifyAllClients = XFALSE;
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
		XDevman_PdevicePowerCtrl[i].last_dsd_UTC_time.time=0;
		XDevman_PdevicePowerCtrl[i].last_dsd_UTC_time.milli=0;
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/
	}
	XDEBUG_LOW_REPORT_1(0u, "XDEVMAN initialization finished, status = %d", status);

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_TermInternal(void)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_TermInternal)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XBOOL bDeviceExist = XTRUE;
	unsigned long ticks;
	int i = 0;
	int j = 0;

	XDEBUG_LOW_REPORT_0(0u, "XDEVMAN started!!!");

	XDevman_Terminating = XTRUE;

	XDEVMAN_Lock(&lock_status, &status);

	for(i = 0; (i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES) && (status == X_OK); i++)
	{
		if(XDevman_PDevices[i]!=XNULL)
		{
			if(XDEVMAN_StopDevice(XDevman_PDevices[i], XTRUE)!=X_OK)
			{
				if(XDEVMAN_ReleaseDevice(XDevman_PDevices[i]->hPDevice)!=X_OK)
				{
					XDEV_FACTORY_ReleasePhysicalDevice(XDevman_PDevices[i]->hPDevice);
					XDevman_PDevices[i] = XNULL;
				}
			}
		}
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_EXTBEFORE_0(0u, "X_NDS_OS_Time_Tick_Per_Sec");
	ticks = X_NDS_OS_Time_Tick_Per_Sec();
	XDEBUG_EXTAFTER_1(0u, "X_NDS_OS_Time_Tick_Per_Sec, tikcs per second = %d", ticks);

	ticks = ticks / 10; /* wait for tenth of second */

	if(ticks == 0)
	{
		ticks = 1;
	}

	while(bDeviceExist == XTRUE)
	{
		bDeviceExist = XFALSE;
		for(i=0;i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES && bDeviceExist == XFALSE; i++)
		{
			if(XDevman_PDevices[i]!=XNULL)
			{
				bDeviceExist = XTRUE;
			}
		}

		XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", ticks);
		X_NDS_OS_Time_Delay(ticks);
		XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");

	}

	XDEVMAN_Lock(&lock_status, &status);

	for(i=0; (i<XDEVMAN_MAX_USERS) && (status == X_OK); i++)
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
	XDEVMAN_Unlock(&lock_status);

	XDEVMAN_LOGICAL_DEVICE_Term();

	XDEVMAN_PHYSICAL_DEVICE_Term();

	XDEV_DISCOVERY_Term();

	XDEV_FACTORY_Term();

	XDEVMAN_NOTIFICATION_QUEUE_Term();

	XDEVMAN_QUEUE_Term();
#ifdef USE_OSAL_INTERFACE_API
    if(XDevmanMutex != 0)
    {
        OSAL_DestroyMutex(XDevmanMutex);
    }
#else

	if(XDevmanSemaphore != XNULL)
	{
		X_NDS_OS_ReleaseSemaphore(XDevmanSemaphore);
	}
#endif   
	/* In HDI platform, while performing thermal shutdown task termination causes crash. So avoiding
		the task termination here. Refer CQ990214 for sequence */
#if 0
	XDEVMAN_TASK_Term(&XDevman_Task);
#endif /*#if 0*/
	XDEBUG_LOW_REPORT_0(0u, "XDEVMAN termination finished");

	return X_OK;
}

XSTATUS XDEVMAN_AddDevicesUserInternal(XCHAR* pcUserName,
//XSTATUS XDEVMAN_AddDevicesUser(XCHAR* pcUserName,
									   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
									   XDEVMAN_USER_HANDLE* phDeviceUser)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_AddDevicesUserInternal)

	XSTATUS status = X_OK;

	if((pcUserName == XNULL) || (phDeviceUser == XNULL) ||
		(deviceType <= E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF ) ||
		(deviceType >= E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEBUG_LOW_REPORT_2(0u, "user name = %s, requested type = %d", pcUserName, deviceType);

	status = XDEVMAN_AddDevicesNativeUserInternal(pcUserName, deviceType,
//	status = XDEVMAN_AddDevicesNativeUser(pcUserName, deviceType,
															XNULL, 0, XTRUE,phDeviceUser);

	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

#ifdef XTVSER_CONFIG_PROJECT_MOR
PRVFUNC XSTATUS XDEVMAN_CheckNAddUser(XCHAR* pcUserName, XDEVMAN_CLIENT_ID *clientId)
{
   XDEBUG_DEFINE_FUNC(XDEVMAN_CheckNAddUser)
	XUSHORT	userCount = 0;
	XULONG	firstFreeSlot = XDEVMAN_ILLEGAL_HANDLE;

	if ( ( clientId == XNULL ) || ( pcUserName == XNULL ) )
	{
		return XSTATUS_NULL_POINTER;
	}
	*clientId = XDEVMAN_ILLEGAL_HANDLE;

	for(userCount=0; userCount<XDEVMAN_MAX_USERS; userCount++)
	{
		/*Check if already registered*/
		if(strncmp((char*)(pcUserName),(char*)(xDevmanNativeClients[userCount].clientName),
										XDEVMAN_MAX_USER_NAME_LENGTH)==0)
		{
			*clientId = userCount;
			break;
		}
		/*Note down the first free spot in the user list*/
		if( firstFreeSlot == XDEVMAN_ILLEGAL_HANDLE )
		{
			if( xDevmanNativeClients[userCount].nativeClientId == XDEVMAN_ILLEGAL_HANDLE )
			{
				firstFreeSlot = userCount;
			}
		}
	}
	/*The user list is checked completely and so add the client as new entry*/
	if(userCount == XDEVMAN_MAX_USERS)
	{
		if ( firstFreeSlot != XDEVMAN_ILLEGAL_HANDLE )
		{
			*clientId = firstFreeSlot;
			sprintf(xDevmanNativeClients[firstFreeSlot].clientName,"%s",pcUserName);
			xDevmanNativeClients[firstFreeSlot].nativeClientId = firstFreeSlot;
			xDevmanNativeClients[firstFreeSlot].notifyFunc = XNULL;
			xDevmanNativeClients[firstFreeSlot].nUserData = 0;
		}
	}

	return X_OK;
}

XSTATUS  XDEVMAN_AddNativeClient( XCHAR* pcUserName,XDEVMAN_CLIENT_ID *client_id )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_AddNativeClient)
	XSTATUS status = X_OK;

	if((pcUserName == XNULL) || (client_id == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	XDEBUG_LOW_REPORT_1(0u, "user name = %s", pcUserName);

	status = XDEVMAN_CheckNAddUser(pcUserName,client_id);

	return status;
}

PRVFUNC void XDEVMAN_Notify2ReqdClients ( XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE device_mask,XDEVMAN_MESSAGE event,void* userData )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_Notify2ReqdClients)
	XUSHORT	userCount = 0;
	XDEVMAN_DISK_ACTIVATION_STATE	deviceState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;

	if ( event == E_XDEVMAN_MESSAGE_DEVICE_CONNECTED )
	{
		deviceState = XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED;
	}
	else if ( event == E_XDEVMAN_MESSAGE_DEVICE_DISCONNECTED )
	{
		deviceState = XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED;
	}
	for(userCount=0; userCount<XDEVMAN_MAX_USERS; userCount++)
	{
		if ( ( xDevmanNativeClients[userCount].nativeClientId != XDEVMAN_ILLEGAL_HANDLE ) &&
				( xDevmanNativeClients[userCount].nUserData == device_mask ) )
		{
			if ( xDevmanNativeClients[userCount].notifyFunc != XNULL )
			{
				xDevmanNativeClients[userCount].notifyFunc(XDEVMAN_ILLEGAL_HANDLE,device_mask,deviceState,userData );
			}
		}
	}
}

XSTATUS  XDEVMAN_RegisterClientCallback( XDEVMAN_CLIENT_ID client_id,
													  XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE device_mask,
													  XDEVMAN_NOTIFY_CALLBACK cbkNotify )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_RegisterClientCallback)

	/*Validate the parameters*/
	if ((client_id >= XDEVMAN_MAX_USERS) ||(cbkNotify == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	/*Check if its a valid client*/
	if ( xDevmanNativeClients[client_id].nativeClientId != client_id )
	{
		return XDEVMAN_ERR_NOT_FOUND;
	}

	if ( xDevmanNativeClients[client_id].notifyFunc == XNULL )
	{
		xDevmanNativeClients[client_id].notifyFunc = cbkNotify;
		xDevmanNativeClients[client_id].nUserData = device_mask;
	}
	return X_OK;
}
#endif /*XTVSER_CONFIG_PROJECT_MOR*/

XSTATUS XDEVMAN_RemoveDevicesUserInternal(XDEVMAN_USER_HANDLE hDeviceUser,
										  XDEVMAN_LOGICAL_DEVICE_TYPE deviceType)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_RemoveDevicesUserInternal)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT nUserIndex = 0;
	XBOOL bRemoveUser = XTRUE;
	int i = 0;

	if((hDeviceUser == XDEVMAN_ILLEGAL_HANDLE) ||
		(deviceType <= E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF ) ||
		(deviceType >= E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_LOW_REPORT_2(0u, "user = %d, device type = %d", hDeviceUser, deviceType);

	if(status == X_OK)
	{
		status = XDEVMAN_GetUserIndex(hDeviceUser, &nUserIndex);
	}

	if(status == X_OK)
	{
		if(deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL)
		{
			status = XDEVMAN_RemoveUserForType(nUserIndex, deviceType);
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
				status = XDEVMAN_RemoveUserForType(nUserIndex, (XDEVMAN_LOGICAL_DEVICE_TYPE)i);
			}
		}
	}

	if((status == X_OK) && (bRemoveUser == XTRUE))
	{
		XDevman_Users[nUserIndex].nData = 0;
		XDevman_Users[nUserIndex].notifyFunc = XNULL;
		strncpy(XDevman_Users[nUserIndex].pUserName,"",XDEVMAN_MAX_USER_NAME_LENGTH);
		XDevman_Users[nUserIndex].hUser = XDEVMAN_ILLEGAL_HANDLE;
	}

	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_GetConnectedDevicesInternal(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
											XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices,
											XUSHORT* pReturnedDevicesNum)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetConnectedDevicesInternal)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	int i = 0;
	int j = 0;

	if((deviceType<=E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF) ||
		(deviceType>=E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST) ||
		(phLDevices == XNULL) || (pReturnedDevicesNum == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_HIGH_REPORT_1(0u, "Requested device type = %d", deviceType);

	if(status == X_OK)
	{
		*pReturnedDevicesNum = 0;

		if(XDevman_Terminating == XFALSE)
		{
			for(i = 0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++)
			{
				if(XDevman_PDevices[i] != XNULL)
				{
					for(j=0; j<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES; j++)
					{
						if(XDevman_PDevices[i]->pLogicalDevices[j].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
						{
							if((deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL) ||
							(deviceType == XDevman_PDevices[i]->pLogicalDevices[j].deviceType))
							{
								phLDevices[*pReturnedDevicesNum] =
									XDevman_PDevices[i]->pLogicalDevices[j].hLDevice;

								(*pReturnedDevicesNum)++;
							}
						}
					}
				}
			}
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}

	XDEBUG_HIGH_REPORT_2(0u, "finished with status = %d, number of devices = %d", status, *pReturnedDevicesNum);

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_GetDeviceInfoInternal(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
									  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceInfoInternal)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;

	if((hLDevice == XDEVMAN_ILLEGAL_HANDLE) || (pDeviceInfo == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_LOW_REPORT_1(0u, "Requested device, handle = %d", hLDevice);

	if(status == X_OK)
	{
		if(XDevman_Terminating == XFALSE)
		{
			status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);

			if(status == X_OK)
			{
				status = XDEVMAN_PHYSICAL_DEVICE_GetDeviceInfo(pPDevice, pDeviceInfo);

                XDEBUG_LOW_REPORT_1(0u, "XDEVMAN_PHYSICAL_DEVICE_GetDeviceInfo returned %lu",
                                    status);
			}
            else  {
                XDEBUG_LOW_REPORT_1(0u, "XDEVMAN_GetLogicalDevice returned %lu",
                                    status);
            }
			if(status == X_OK)
			{
				status = XDEVMAN_LOGICAL_DEVICE_GetDeviceInfo(pLDevice, pDeviceInfo);
                XDEBUG_LOW_REPORT_1(0u, "XDEVMAN_LOGICAL_DEVICE_GetDeviceInfo returnf %lu",
                        status);
			}
		}
		else
		{
            XDEBUG_LOW_REPORT_0(0u, "XDEVMAN_ERR_TERMINATING");
			status = XDEVMAN_ERR_TERMINATING;
		}
	}
	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	return status;
}

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
XSTATUS XDEVMAN_GetLogicalDevicePropInternal(
                                     XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
                                     XDEVMAN_LOGICAL_DEVICE_PROP prop,
                                     XDATA *value)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetLogicalDevicePropInternal)

    XSTATUS status = X_OK;
    XDEVMAN_PHYSICAL_DEVICE* pPDevice = NULL;
    XDEVMAN_LOGICAL_DEVICE* pLDevice = NULL;

    XDEBUG_HIGH_REPORT_1(0u,"Device handle: %d", hLDevice);

    if(hLDevice == XDEVMAN_ILLEGAL_HANDLE)
    {
        XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
        return XDEVMAN_ERR_INVALID_PARAM;
    }
    XERR_CHECK_RAISE((value->data != NULL),status,X_ERROR);

    status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);

    if(XSTATUS_OK == status)    {
        switch(prop)    {
            case XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID:
            case XDEVMAN_LOGICAL_DEVICE_PROP_DISK_LABEL:
                           XERR_CHECK_RAISE(
                    (value->length <= XDEVMAN_MAX_UNIQUE_DISK_ID_LEN),status,X_ERROR);
                strncpy((char*)value->data,
                       (char*)pLDevice->device.expansionDisk.diskUniqueID,
                       XDEVMAN_MAX_UNIQUE_DISK_ID_LEN);
                break;
            case XDEVMAN_LOGICAL_DEVICE_PROP_CAPABILITIES_FLAG:
                XERR_CHECK_RAISE(
                    (value->length <= sizeof(XULONG)),status,X_ERROR);
                *(XULONG*)(value->data) = pLDevice->nCapabilitiesFlags;
                break;
            case XDEVMAN_LOGICAL_DEVICE_PROP_DRIVE_LETTER:
                XERR_CHECK_RAISE(
                    (value->length <= XDEVMAN_MAX_DRIVE_LETTER_LENGTH),status,X_ERROR);
                strncpy((char*)value->data,
                       (char*)pLDevice->device.expansionDisk.driveLetter,
                       XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
                break;

            default:
                status = X_ERROR;
                break;
        }
    }
    XDEBUG_EXIT_POINT;
    return status;
}

XSTATUS XDEVMAN_FindLogicalDeviceHandleInternalEx(
                     _in_ XDEVMAN_LOGICAL_DEVICE_PROP prop,
                     _in_ XDATA *value,
                     _in_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_FindLogicalDeviceHandleInternalEx)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	int i = 0;
	int j = 0;
	XBOOL bEqual = XFALSE;
    XCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];
    /*XCHAR diskLabel[XTV_DISK_LABEL_LENGTH];*/
    XCHAR diskUniqueID[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
    XDATA retVal = {NULL,0};
    XULONG nCapabilitiesFlag = 0;

	if(phLDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_LOW_REPORT_0(0u, "started");

	*phLDevice = XDEVMAN_ILLEGAL_HANDLE;

	for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++)
	{
		for(j=0;XDevman_PDevices[i]!=XNULL && j<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;j++)
		{
			if(XDevman_PDevices[i]->pLogicalDevices[j].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
			{
                if(XSTATUS_OK == status)    {
                    switch(prop)    {
                        case XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID:
                            retVal.data = (XUCHAR*)diskUniqueID;
                            retVal.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
                            status = XDEVMAN_GetLogicalDevicePropInternal(
                                        XDevman_PDevices[i]->pLogicalDevices[j].hLDevice, prop, &retVal);
                            if(strncmp((char*)retVal.data,(char*)value->data,
                                       XDEVMAN_MAX_UNIQUE_DISK_ID_LEN)==0)
                            {
                                bEqual = XTRUE;
                            }
                            status = XSTATUS_OK;
                            break;
                        case XDEVMAN_LOGICAL_DEVICE_PROP_CAPABILITIES_FLAG:
                            retVal.data = (XUCHAR*)&nCapabilitiesFlag;
                            retVal.length = sizeof(XULONG);
                            status = XDEVMAN_GetLogicalDevicePropInternal(
                                        XDevman_PDevices[i]->pLogicalDevices[j].hLDevice, prop, &retVal);
                            if(*(XULONG*)(retVal.data) == *(XULONG*)(value->data))
                            {
                                bEqual = XTRUE;
                            }
                            status = XSTATUS_OK;
                            break;
                        case XDEVMAN_LOGICAL_DEVICE_PROP_DRIVE_LETTER:
                            retVal.data = (XUCHAR*)driveLetter;
                            retVal.length = XDEVMAN_MAX_DRIVE_LETTER_LENGTH;
                            status = XDEVMAN_GetLogicalDevicePropInternal(
                                        XDevman_PDevices[i]->pLogicalDevices[j].hLDevice, prop, &retVal);
                            if(strncmp((char*)retVal.data, (char*)value->data,
                                       XDEVMAN_MAX_DRIVE_LETTER_LENGTH)==0)
                            {
                                bEqual = XTRUE;
                            }
                            status = XSTATUS_OK;
                            break;
                        /*case XDEVMAN_LOGICAL_DEVICE_PROP_DISK_LABEL:
                            retVal.data = diskLabel;
                            retVal.length = XTV_DISK_LABEL_LENGTH;
                            status = XDEVMAN_GetLogicalDevicePropInternal(
                                        XDevman_PDevices[i]->pLogicalDevices[j].hLDevice, prop, retVal);
                            if(strncmp((char*)retVal.data, (char*)value->data,
                                       XTV_DISK_LABEL_LENGTH)==0)
                            {
                                bEqual = XTRUE;
                            }
                            status = XSTATUS_OK;
                            status = XSTATUS_OK;
                            break;*/

                        default:
                            break;
                    }
                }
                if((status == X_OK)&&(bEqual == XTRUE))
				{
					*phLDevice = XDevman_PDevices[i]->pLogicalDevices[j].hLDevice;
					break;
				}
				else if(status == XDEVMAN_ERR_NOT_SUPPORTED)
				{
					bEqual = XFALSE;
					status = X_OK;
					break;
				}
			}
		}

		if((bEqual == XTRUE) && (*phLDevice != XDEVMAN_ILLEGAL_HANDLE))
		{
			break;
		}
	}

	if(*phLDevice == XDEVMAN_ILLEGAL_HANDLE)
	{
		status = XDEVMAN_ERR_NOT_FOUND;
	}

	XDEBUG_LOW_REPORT_2(0u, "finished with status = %d, device = %d", status, *phLDevice);

	XDEVMAN_Unlock(&lock_status);
	return status;
}
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/


XSTATUS XDEVMAN_FindLogicalDeviceHandleInternal(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo,
												XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_FindLogicalDeviceHandleInternal)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	int i = 0;
	int j = 0;
	XBOOL bEqual = XFALSE;

	if((pInfo == XNULL) || (phLDevice == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_LOW_REPORT_0(0u, "started");

	*phLDevice = XDEVMAN_ILLEGAL_HANDLE;

	for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++)
	{
		for(j=0;XDevman_PDevices[i]!=XNULL && j<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;j++)
		{
			if(XDevman_PDevices[i]->pLogicalDevices[j].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
			{
				status = XDEVMAN_LOGICAL_DEVICE_IsEqual(pInfo, &(XDevman_PDevices[i]->
					pLogicalDevices[j]), &bEqual);

				if((status == X_OK)&&(bEqual == XTRUE))
				{
					*phLDevice = XDevman_PDevices[i]->pLogicalDevices[j].hLDevice;
					break;
				}
				else if(status == XDEVMAN_ERR_NOT_SUPPORTED)
				{
					bEqual = XFALSE;
					status = X_OK;
					break;
				}
			}
		}

		if((bEqual == XTRUE) && (*phLDevice != XDEVMAN_ILLEGAL_HANDLE))
		{
			break;
		}
	}

	if(*phLDevice == XDEVMAN_ILLEGAL_HANDLE)
	{
		status = XDEVMAN_ERR_NOT_FOUND;
	}

	XDEBUG_LOW_REPORT_2(0u, "finished with status = %d, device = %d", status, *phLDevice);

	XDEVMAN_Unlock(&lock_status);
	return status;
}

#ifdef XTVSER_CONFIG_PROJECT_MOR
XSTATUS XDEVMAN_SetPowerSaveInternal(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
										XDEVMAN_POWER_SAVE_MODE powerSaveMode)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_SetPowerSaveInternal)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT nUserIndex = 0;

	if( hLDevice == XDEVMAN_ILLEGAL_HANDLE )
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_LOW_REPORT_2(0u, "hLDevice = %d, power Save Mode = %d",hLDevice,powerSaveMode );

	if(status == X_OK)
	{
		XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
		XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
	    XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice = 0;

		if(XDevman_Terminating == XFALSE)
		{
			status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);
			if(status == X_OK)
			{
	           	if(XNULL != pPDevice)
				{
                    hPDevice = pPDevice->hPDevice;
					for ( nUserIndex =0; nUserIndex < XDEVMAN_MAX_USERS; nUserIndex++ )
					{
						XDevman_PdevicePowerCtrl[hPDevice].clientPowerSave[nUserIndex] =
													( powerSaveMode == E_XDEVMAN_POWER_SAVE_MODE_ON);
						XDevman_PdevicePowerCtrl[hPDevice].clientChangeRequested[nUserIndex] = XTRUE;
					}
					status = XDEVMAN_AskForAcallToCheckDevicePower ( hPDevice );
#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
					XDEVMAN_DebugDisplay();
#endif /*!XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
				}
			}
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}

	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);
	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	return status;
}
#endif /*XTVSER_CONFIG_PROJECT_MOR*/

XSTATUS XDEVMAN_SetDeviceNeedInternal(XDEVMAN_USER_HANDLE hDeviceUser,
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
							  XDEVMAN_DEVICE_NEED deviceNeed)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_SetDeviceNeedInternal)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT nUserIndex = 0;
	XBOOL 	powerReqd = XFALSE,powerStateOn = XFALSE;
	XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
    XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice = 0;

	if((hLDevice == XDEVMAN_ILLEGAL_HANDLE) || (hDeviceUser == XDEVMAN_ILLEGAL_HANDLE) ||
		(deviceNeed<=XDEVMAN_DEVICE_NEED_UNDEF) || (deviceNeed>=XDEVMAN_DEVICE_NEED_LAST))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_LOW_REPORT_3(0u, "User handle = %d, Device handle = %d, Device need = %d",
		hDeviceUser, hLDevice, deviceNeed);

	if(status == X_OK)
	{
		if(XDevman_Terminating == XFALSE)
		{
			status = XDEVMAN_GetUserIndex(hDeviceUser, &nUserIndex);

			if(status == X_OK)
			{
				status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);
			}
#ifdef XTVSER_CONFIG_PROJECT_MOR
			if ( status == X_OK )
			{
            	if(XNULL != pPDevice)
				{
                    hPDevice = pPDevice->hPDevice;
					/* save the client request */
    				XDevman_PdevicePowerCtrl[hPDevice].clientPowerNeed[nUserIndex] =
    				                    (deviceNeed == XDEVMAN_DEVICE_NEED_SHARE);
    				XDevman_PdevicePowerCtrl[hPDevice].clientChangeRequested[nUserIndex] = XTRUE;
					powerReqd  = XDevman_PdevicePowerCtrl[hPDevice].clientPowerNeed[nUserIndex];
					powerStateOn = (XDevman_PdevicePowerCtrl[hPDevice].powerState == E_XDEVMAN_POWER_STATE_INT_ON);
					if ( powerReqd != powerStateOn )
					{
	                    status = XDEVMAN_AskForAcallToCheckDevicePower(hPDevice);
						XERR_GO(status==XSTATUS_OK);
					}
					else
					{
						XJMP_GO(0);
					}
                }
                else
				{
                    XDEBUG_ERROR_1(0u,
                           "physical Device handle for LDevice %lu not found",
                           hLDevice);
                }
			}
#endif /*XTVSER_CONFIG_PROJECT_MOR*/
			if(status == XSTATUS_OK)
			{
				pLDevice->pDeviceNeed[nUserIndex]=deviceNeed;
				pLDevice->bNeedChangeRequested[nUserIndex]=XTRUE;
				if (deviceNeed == XDEVMAN_DEVICE_NEED_SHARE)
				{
					pPDevice->powerState = E_XDEVMAN_POWER_STATE_ON;
				}
			}
#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
			XDEVMAN_DebugDisplay();
#endif /*!XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);
	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	return status;
}

XSTATUS XDEVMAN_GetDeviceNeedInternal(XDEVMAN_USER_HANDLE hDeviceUser,
									  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
									  XDEVMAN_DEVICE_NEED* pDeviceNeed)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetDeviceNeedInternal)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT nUserIndex = 0;
	XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;

	if((hLDevice == XDEVMAN_ILLEGAL_HANDLE) ||
		(hDeviceUser == XDEVMAN_ILLEGAL_HANDLE) ||
		(pDeviceNeed == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_HIGH_REPORT_2(0u, "User handle = %d, Device handle = %d", hDeviceUser, hLDevice);
	if(status == X_OK)
	{
		if(XDevman_Terminating == XFALSE)
		{
			status = XDEVMAN_GetUserIndex(hDeviceUser, &nUserIndex);

			if(status == X_OK)
			{
				status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);
			}

			if(status == X_OK)
			{
				status = XDEVMAN_LOGICAL_DEVICE_GetDeviceNeed(pLDevice, nUserIndex, pDeviceNeed);
			}
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}

	XDEBUG_HIGH_REPORT_2(0u, "finished with status = %d, device need = %d", status, *pDeviceNeed);

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	return status;
}

XSTATUS XDEVMAN_DeviceIsReadyForUserInternal(XDEVMAN_USER_HANDLE hDeviceUser,
											 XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
											 XBOOL* pIsReady)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_DeviceIsReadyForUserInternal)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
	XBOOL bLogicalReady = XFALSE;
	XBOOL bPhysicalReady = XFALSE;
	XUSHORT nUserIndex = 0;

	if((hDeviceUser == XDEVMAN_ILLEGAL_HANDLE)||
		(hLDevice == XDEVMAN_ILLEGAL_HANDLE) || (pIsReady == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_HIGH_REPORT_2(0u, "Requested device, handle = %d for user = %d",
		hLDevice, hDeviceUser);

	if(status == X_OK)
	{
		*pIsReady = XFALSE;

		if(XDevman_Terminating == XFALSE)
		{
			status = XDEVMAN_GetUserIndex(hDeviceUser, &nUserIndex);

			if(status == X_OK)
			{
				status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);
			}

			if(status == X_OK)
			{
				status = XDEVMAN_PHYSICAL_DEVICE_DeviceIsReady(pPDevice, &bPhysicalReady);
			}

			if(status == X_OK)
			{
				if ( XNULL != pPDevice )
				{
	                if( E_XDEVMAN_POWER_STATE_INT_ON !=
									XDevman_PdevicePowerCtrl[pPDevice->hPDevice].powerState)
					{
	                    bPhysicalReady = XFALSE;
	                }
				}
            }
			if((status == X_OK) && (bPhysicalReady == XTRUE))
			{
				status = XDEVMAN_LOGICAL_DEVICE_IsReadyForUser(nUserIndex, pLDevice,
					&bLogicalReady);
			}

			if(status == X_OK)
			{
				*pIsReady = ((bPhysicalReady==bLogicalReady)&&(bPhysicalReady==XTRUE))?XTRUE:XFALSE;
			}
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}
	XDEBUG_HIGH_REPORT_2(0u, "finished with status = %d, device is ready = %d", status, *pIsReady);

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	return status;
}

XSTATUS XDEVMAN_SetDefaultProcessInfo(XDEVMAN_PROCESS_TYPE eProcessType,
									  XDEVMAN_PROCESS_INFO* pProcessInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_SetDefaultProcessInfo)
	XSTATUS status = X_OK;

	XDEBUG_EAPIENTER_1(0u, "Process type: %d", eProcessType);

	if((pProcessInfo == XNULL) || (eProcessType == E_XDEVMAN_PROCESS_TYPE_NONE) ||
		(eProcessType >= E_XDEVMAN_PROCESS_TYPE_LAST))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	pProcessInfo->control.m_nVersion = XDEVMAN_PROCESS_INFO_CONTROL_VERSION;
	pProcessInfo->control.m_nControlValue = XDEVMAN_PROCESS_INFO_CONTROL_VALUE;
	pProcessInfo->type = eProcessType;

	switch (eProcessType)
	{
	case E_XDEVMAN_PROCESS_TYPE_FORMAT:
		pProcessInfo->data.formatData.nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_DATABASE |
			XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE | XDEVMAN_LD_CAPABILITY_PVR;
		pProcessInfo->data.formatData.bRebootRequired = XFALSE;
		pProcessInfo->data.formatData.ePartitionType = E_XPARTITION_TYPE_STREAM_AND_DATA;
		pProcessInfo->data.formatData.bForbidUpdateModificationTime = XFALSE;
		break;
	default:
		XDEBUG_ASSERT_ZERO("Not supported process type is supplied!!!");
		status = XDEVMAN_ERR_INVALID_PARAM;
		break;
	}

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_RunProcessInternal(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
								   XDEVMAN_PROCESS_INFO* pProcessInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_RunProcessInternal)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;

	if((pProcessInfo == XNULL)||(hLDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_LOW_REPORT_1(0u, "Process requested for device = %d", hLDevice);

	/* Check if the process info was prepared by XDEVMAN_SetDefaultProcessInfo function */
	if((pProcessInfo->control.m_nVersion != XDEVMAN_PROCESS_INFO_CONTROL_VERSION) ||
		(pProcessInfo->control.m_nControlValue != XDEVMAN_PROCESS_INFO_CONTROL_VALUE))
	{
		XDEBUG_ERROR_0(0u, "Process info was not prepared by XDEVMAN_SetDefaultProcessInfo function!\n \
			The function should be called before XDEVMAN_RunProcess call!!!\n \
			The new members of process info data will be overridden by default values!!!");
		switch(pProcessInfo->type)
		{
		case E_XDEVMAN_PROCESS_TYPE_FORMAT:
			pProcessInfo->data.formatData.ePartitionType = E_XPARTITION_TYPE_STREAM_AND_DATA;
			pProcessInfo->data.formatData.bForbidUpdateModificationTime = XFALSE;
			break;
		case E_XDEVMAN_PROCESS_TYPE_DISK_SUSPEND:
		case E_XDEVMAN_PROCESS_TYPE_RELEASE_DISK:
			/*NOP*/
			break;
		default:
			XDEBUG_ERROR_1(0u, "Default values are not defined for the process type = %d", pProcessInfo->type);
			break;
		}
	}

	if(status == X_OK)
	{
		status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);
	}

	XDEVMAN_Unlock(&lock_status);

	if(status == X_OK)
	{
		/* Temporary for phase 1 we call here logical device directly for disk format process.
			Later the process should go through processing plug-in.
			We suppose here also that the device is always in power on state*/
		status = XDEVMAN_LOGICAL_DEVICE_RunProcess(pLDevice, pProcessInfo);
	}

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
        if(status == X_OK)
        {
            status = DEVICEMAN_UpdateLastHDDFormatTime( );
        }
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/
	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);

	return status;
}

XSTATUS XDEVMAN_WaitForDeviceIsReadyForUserInternal(XDEVMAN_USER_HANDLE hDeviceUser,
											XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
											XULONG nTimeout)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_WaitForDeviceIsReadyForUserInternal)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
	XBOOL bLogicalReady = XFALSE;
	XBOOL bPhysicalReady = XFALSE;
	XUSHORT nUserIndex = 0;
	unsigned long ticks = 0;
    unsigned long total_ticks = 0;
    unsigned long ticks_per_seconds = 0;
	XBOOL isReady = XFALSE;

	if((hDeviceUser == XDEVMAN_ILLEGAL_HANDLE) || (hLDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEBUG_HIGH_REPORT_2(0u, "Requested device, handle = %d for user = %d", hLDevice, hDeviceUser);

	XDEBUG_EXTBEFORE_0(0u, "X_NDS_OS_Time_Tick_Per_Sec");
	ticks_per_seconds = X_NDS_OS_Time_Tick_Per_Sec();
	XDEBUG_EXTAFTER_1(0u, "X_NDS_OS_Time_Tick_Per_Sec, ticks per second = %d", ticks_per_seconds);


	ticks = XDEVMAN_WAIT_POWER_SLEEP * ticks_per_seconds / 1000; /* convert to ticks */
	if (XDEVMAN_WAIT_POWER_SLEEP != 0 && ticks == 0)
	{
		ticks = 1; /* if the wait is not 0 but less then 1 tick then wait at least 1 tick */
	}

	if(status == X_OK)
	{
		if(XDevman_Terminating == XFALSE)
		{
			/* wait for the requested state */
			while ((status == X_OK) && (!isReady))
			{
				/* Cannot put lock on the function because all the device manager activity will be stopped.
				From another POV, the activity between those functions should be locked to avoid device
				release in the middle of access */
				XDEVMAN_Lock(&lock_status, &status);

				status = XDEVMAN_GetUserIndex(hDeviceUser, &nUserIndex);

				if(status == X_OK)
				{
					status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);
				}

				if(status == X_OK)
				{
					/* the function should return XDEVMAN_ERR_NOT_REACHABLE if device
					cannot be used (due available power states)*/
					status = XDEVMAN_PHYSICAL_DEVICE_DeviceIsReady(pPDevice, &bPhysicalReady);
				}

				if((XSTATUS_OK == status) && (XTRUE == bPhysicalReady))
				{
					if( E_XDEVMAN_POWER_STATE_INT_ON !=
									XDevman_PdevicePowerCtrl[pPDevice->hPDevice].powerState)
					{
						bPhysicalReady = XFALSE;
					}
				}

				if((status == X_OK) && (bPhysicalReady == XTRUE))
				{
					status = XDEVMAN_LOGICAL_DEVICE_IsReadyForUser(nUserIndex, pLDevice,
						&bLogicalReady);
				}

				if(status == X_OK)
				{
					isReady = (XBOOL)(bPhysicalReady && bLogicalReady);
				}
				XDEVMAN_Unlock(&lock_status);

				if ((!isReady) && (status == X_OK) && (ticks != 0))
				{
					X_NDS_OS_Time_Delay(ticks);

					total_ticks += ticks;

					if (nTimeout != XDEVMAN_TIMEOUT_INFINITE)
					{
						if ( (total_ticks/ticks_per_seconds*1000) >= nTimeout)
						{
							status = XDEVMAN_ERR_TIMEOUT;
						}
					}
				}
			}
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}
	XDEBUG_HIGH_REPORT_1(0u, "finished with status = %d", status);

	return status;

}

XSTATUS XDEVMAN_GetConnectedPhysicalDevicesInternal(XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType,
											XDEVMAN_PHYSICAL_DEVICE_HANDLE* phPDevices,
											XUSHORT* pReturnedDevicesNum)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetConnectedPhysicalDevicesInternal)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XULONG i = 0;

	if((deviceType == E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF) ||
		(deviceType >= E_XDEVMAN_PHYSICAL_DEVICE_TYPE_LAST) ||
		(phPDevices == XNULL)||(pReturnedDevicesNum == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_LOW_REPORT_1(0u, "Requested device type = %d", deviceType);

	if(status == X_OK)
	{
		*pReturnedDevicesNum = 0;

		if(XDevman_Terminating == XFALSE)
		{

			for(i = 0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++)
			{
				if(XDevman_PDevices[i] != XNULL)
				{
					if((XDevman_PDevices[i]->hPDevice !=XDEVMAN_ILLEGAL_HANDLE)&&
						(deviceType == E_XDEVMAN_PHYSICAL_DEVICE_TYPE_ALL ||
						deviceType == XDevman_PDevices[i]->deviceType))
					{
						phPDevices[*pReturnedDevicesNum] = XDevman_PDevices[i]->hPDevice;
						(*pReturnedDevicesNum)++;
					}
				}
			}
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}

	XDEBUG_LOW_REPORT_2(0u, "finished with status = %d, num devices = %d", status, *pReturnedDevicesNum);

	XDEVMAN_Unlock(&lock_status);

	return status;
}

XSTATUS XDEVMAN_GetPhysicalDeviceInfoInternal(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
									  XDEVMAN_PHYSICAL_DEVICE_INFO* pDeviceInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetPhysicalDeviceInfoInternal)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
	XULONG i = 0;

	if((pDeviceInfo == XNULL)||(hPDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);
	XDEBUG_LOW_REPORT_1(0u, "Requested device handle = %d", hPDevice);

	if(status == X_OK)
	{
		if(XDevman_Terminating == XFALSE)
		{
			pPDevice = XDEVMAN_GetPhysicalDevice(hPDevice);

			if(pPDevice == XNULL)
			{
				status = XDEVMAN_ERR_NOT_FOUND;
			}

			if(status == X_OK)
			{
				pDeviceInfo->deviceType = pPDevice->deviceType;
				pDeviceInfo->isPermissionExpected = pPDevice->isPermissionExpected;
				pDeviceInfo->isPrepareDisconnection = pPDevice->isPrepareDisconnection;
				pDeviceInfo->isGenericInfoValid = pPDevice->isExtraInfoValid;

				if(pPDevice->isExtraInfoValid == XTRUE)
				{
					pDeviceInfo->genericInfo.nVendorId = pPDevice->extraInfo.info.usbInfo.nVendorId;
					pDeviceInfo->genericInfo.nProductId = pPDevice->extraInfo.info.usbInfo.nProductId;
					strncpy(pDeviceInfo->genericInfo.pProductName, pPDevice->extraInfo.info.usbInfo.pProductName,
						XDEV_MAX_PRODUCT_NAME_LENGTH);
					strncpy(pDeviceInfo->genericInfo.pManufacturer, pPDevice->extraInfo.info.usbInfo.pManufacturer,
						XDEV_MAX_MANUFACTURER_LENGTH);
					strncpy(pDeviceInfo->genericInfo.pSerialNumber, pPDevice->extraInfo.info.usbInfo.pSerialNumber,
						XDEV_MAX_SERIAL_NUMBER_LENGTH);
				}

				pDeviceInfo->nLogicalDevicesNum = 0;

				for(i=0; i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES; i++)
				{
					if(pPDevice->pLogicalDevices[i].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
					{
						pDeviceInfo->phLDevices[pDeviceInfo->nLogicalDevicesNum] =
							pPDevice->pLogicalDevices[i].hLDevice;
						(pDeviceInfo->nLogicalDevicesNum)++;
					}
				}
			}
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}

	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);
	XDEVMAN_Unlock(&lock_status);
	return status;
}

XSTATUS XDEVMAN_GetPhysicalDeviceInfoInternalEx(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
									  XDEVMAN_PHYSICAL_DEVICE_INFO_EX* pDeviceInfoEx)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetPhysicalDeviceInfoInternal)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
	XULONG i = 0;

	XDEVMAN_Lock(&lock_status, &status);
	XDEBUG_LOW_REPORT_1(0u, "Requested device handle = %d", hPDevice);

	if(status == X_OK)
	{
		if(XDevman_Terminating == XFALSE)
		{
			pPDevice = XDEVMAN_GetPhysicalDevice(hPDevice);

			if(pPDevice == XNULL)
			{
				status = XDEVMAN_ERR_NOT_FOUND;
			}

			if(status == X_OK)
			{
				pDeviceInfoEx->deviceType = pPDevice->deviceType;
				pDeviceInfoEx->isPermissionExpected = pPDevice->isPermissionExpected;
				pDeviceInfoEx->isPrepareDisconnection = pPDevice->isPrepareDisconnection;
				pDeviceInfoEx->isExtraInfoValid = pPDevice->isExtraInfoValid;

				if(pPDevice->isExtraInfoValid == XTRUE)
				{
					pDeviceInfoEx->extraInfo.busType = pPDevice->extraInfo.busType;

					switch(pPDevice->extraInfo.busType)
					{
						case E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_USB:
						{
							pDeviceInfoEx->extraInfo.info.usbInfo.nVendorId = pPDevice->extraInfo.info.usbInfo.nVendorId;
							pDeviceInfoEx->extraInfo.info.usbInfo.nProductId = pPDevice->extraInfo.info.usbInfo.nProductId;
							strncpy(pDeviceInfoEx->extraInfo.info.usbInfo.pProductName, pPDevice->extraInfo.info.usbInfo.pProductName, XDEV_MAX_PRODUCT_NAME_LENGTH);
							strncpy(pDeviceInfoEx->extraInfo.info.usbInfo.pManufacturer, pPDevice->extraInfo.info.usbInfo.pManufacturer, XDEV_MAX_MANUFACTURER_LENGTH);
							strncpy(pDeviceInfoEx->extraInfo.info.usbInfo.pSerialNumber, pPDevice->extraInfo.info.usbInfo.pSerialNumber, XDEV_MAX_SERIAL_NUMBER_LENGTH);
						}
						break;

						case E_XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE_ESATA:
						{
							strncpy(pDeviceInfoEx->extraInfo.info.esataInfo.pModelNumber, pPDevice->extraInfo.info.esataInfo.pModelNumber, XDEV_MAX_PRODUCT_NAME_LENGTH);
							strncpy(pDeviceInfoEx->extraInfo.info.esataInfo.pSerialNumber, pPDevice->extraInfo.info.esataInfo.pSerialNumber, XDEV_MAX_SERIAL_NUMBER_LENGTH);
						}
						break;

						default:
							break;
					}
				}

				pDeviceInfoEx->nLogicalDevicesNum = 0;

				for(i=0; i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES; i++)
				{
					if(pPDevice->pLogicalDevices[i].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
					{
						pDeviceInfoEx->phLDevices[pDeviceInfoEx->nLogicalDevicesNum] =
							pPDevice->pLogicalDevices[i].hLDevice;
						(pDeviceInfoEx->nLogicalDevicesNum)++;
					}
				}
			}
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}

	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);
	XDEVMAN_Unlock(&lock_status);
	return status;
}


XSTATUS XDEVMAN_SetDefaultPhysicalProcessInfo(XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE eProcessType,
											  XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO* pProcessInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_SetDefaultPhysicalProcessInfo)
	XSTATUS status = X_OK;

	XDEBUG_EAPIENTER_1(0u, "Process Type = %d", eProcessType);

	if((pProcessInfo == XNULL) || (eProcessType == E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_NONE) ||
		(eProcessType >= E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_LAST))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", XDEVMAN_ERR_INVALID_PARAM);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	pProcessInfo->control.m_nVersion = XDEVMAN_PROCESS_INFO_CONTROL_VERSION;
	pProcessInfo->control.m_nControlValue = XDEVMAN_PROCESS_INFO_CONTROL_VALUE;
	pProcessInfo->type = eProcessType;

	switch (eProcessType)
	{
	case E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION:
		pProcessInfo->data.permissionData.bConnectionAllowed = XTRUE;
		break;
	case E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_DISCONNECT:
		pProcessInfo->data.disconnectionData.step = E_XDEVMAN_PROCESS_STEP_EXECUTE;
		break;
	default:
		XDEBUG_ASSERT_ZERO("Not supported process type is supplied!!!");
		status = XDEVMAN_ERR_INVALID_PARAM;
		break;
	}

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}


XSTATUS XDEVMAN_RunPhysicalDeviceProcessInternal(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
										 XDEVMAN_PHYSICAL_DEVICE_PROCESS_INFO* pProcessInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_RunPhysicalDeviceProcessInternal)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
	XDEVMAN_PROCESS_INFO pLogicalProcessInfo;
	XUSHORT numOfPartitions, partitionCounter = 0;

#endif


	if((pProcessInfo == XNULL)||(hPDevice == XDEVMAN_ILLEGAL_HANDLE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	/* Check if the process info was prepared by XDEVMAN_SetDefaultProcessInfo function */
	if((pProcessInfo->control.m_nVersion != XDEVMAN_PROCESS_INFO_CONTROL_VERSION) ||
		(pProcessInfo->control.m_nControlValue != XDEVMAN_PROCESS_INFO_CONTROL_VALUE))
	{
		XDEBUG_ERROR_0(0u, "Process info was not prepared by XDEVMAN_SetDefaultPhysicalProcessInfo function!\n \
			The function should be called before XDEVMAN_RunPhysicalDeviceProcess call!!!\n \
			The new members of process info data will be overridden by default values!!!");
	}

	if(status == X_OK)
	{
		if(XDevman_Terminating == XFALSE)
		{

			switch(pProcessInfo->type)
			{
			case E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_PERMISSION:
				if(pProcessInfo->data.permissionData.bConnectionAllowed == XTRUE)
				{
					status = XDEVMAN_StartDevice(hPDevice);
				}
				else
				{
					pPDevice = XDEVMAN_GetPhysicalDevice(hPDevice);
					if(pPDevice != XNULL)
					{
						status = XDEVMAN_TermDevice(pPDevice);
					}
					else
					{
						status = XDEVMAN_ERR_NOT_FOUND;
					}
				}
				break;
			case E_XDEVMAN_PHYSICAL_DEVICE_PROCESS_TYPE_DISCONNECT:
				switch(pProcessInfo->data.disconnectionData.step)
				{
				case E_XDEVMAN_PROCESS_STEP_PREPARE:
					pPDevice = XDEVMAN_GetPhysicalDevice(hPDevice);
					if(pPDevice != XNULL)
					{
						pPDevice->isPrepareDisconnection = XTRUE;
					}
					else
					{
						status = XDEVMAN_ERR_NOT_FOUND;
					}
					break;
				case E_XDEVMAN_PROCESS_STEP_EXECUTE:
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
					/*For Passive Standby Suspend Deviceman should internally call Release disk*/
				#ifndef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
					status = NotifyClientsForDiskSuspend(E_XDEVMAN_PROCESS_TYPE_RELEASE_DISK);
				#else
					/*here assume only one logical device for a physical device.1 to 1 mapping. Need to change the logic when more than 1 logical device comes into picture(EXT2)*/
					memset(&pLogicalProcessInfo, 0, sizeof(XDEVMAN_PROCESS_INFO));

					pLogicalProcessInfo.type = E_XDEVMAN_PROCESS_TYPE_RELEASE_DISK;

					pPDevice = XDEVMAN_GetPhysicalDevice(hPDevice);

					if(pPDevice != XNULL)
					{
						#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
						status = XDEV_DISCOVERY_GetPartitions(hPDevice,&numOfPartitions,XNULL);
						#else
						numOfPartitions = 1;
						#endif

						for ( partitionCounter = 0;partitionCounter<numOfPartitions;partitionCounter++ )
						{
							if(pPDevice->pLogicalDevices[partitionCounter].nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR)
							{
								status = XDEVMAN_RunProcessInternal(pPDevice->pLogicalDevices[partitionCounter].hLDevice, &pLogicalProcessInfo);
								break;
							}
						}

					}
					else
					{
						status = XDEVMAN_ERR_NOT_FOUND;
					}

				#endif

#endif
					if(status == X_OK)
					{
					status = XDEVMAN_DisconnectDevice(hPDevice, XFALSE);
					}
					break;
				default:
					XDEBUG_ERROR_2(0u, "Not supported process step %d is requested for disconnection process for device handle %d",
						pProcessInfo->data.disconnectionData.step, hPDevice);
					XDEBUG_ASSERT_ZERO("Not supported process step is requested!!!");
					status = XDEVMAN_ERR_NOT_SUPPORTED;
				}
				break;
			default:
				XDEBUG_ERROR_2(0u, "Not supported physical process %d is requested for device handle %d",
					pProcessInfo->type, hPDevice);
				XDEBUG_ASSERT_ZERO("Not supported physical process is requested!!!");
				status = XDEVMAN_ERR_NOT_SUPPORTED;
			}
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}

	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);

	XDEVMAN_Unlock(&lock_status);

	return status;
}


XSTATUS XDEVMAN_AddDevicesNativeUserInternal(XCHAR* pcUserName,
//XSTATUS XDEVMAN_AddDevicesNativeUser(XCHAR* pcUserName,
											 XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
											 XDEVMAN_NATIVE_USER_CALLBACK cbkNotify,
											 XULONG nUserData,
											 XBOOL 	isXtvClient,
											 XDEVMAN_USER_HANDLE* phDeviceUser)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_AddDevicesNativeUserInternal)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_USER* pUser = XNULL;
	int i = 0;

	if((pcUserName == XNULL) || (phDeviceUser == XNULL) ||
		(deviceType <= E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF ) ||
		(deviceType >= E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	XDEBUG_LOW_REPORT_2(0u, "user name = %s, device type = %d", pcUserName, deviceType);

	if(status == X_OK)
	{
		*phDeviceUser = XDEVMAN_ILLEGAL_HANDLE;

		if(XDevman_Terminating == XFALSE)
		{
			status = XDEVMAN_FindUser(pcUserName, &pUser);

			if(status == X_OK)
			{
				*phDeviceUser = pUser->hUser;
			}
			else if(status == XDEVMAN_ERR_NOT_FOUND)
			{
				status = XDEVMAN_FindFreeUserEntry(&pUser);
				if(status == X_OK)
				{
					strncpy((char*)(pUser->pUserName), (char*)pcUserName, XDEVMAN_MAX_USER_NAME_LENGTH);
					pUser->notifyFunc = XNULL;
					pUser->nData = nUserData;
					pUser->bIsXtvClient=isXtvClient;
					*phDeviceUser = pUser->hUser;
				}
			}
			if(status == X_OK)
			{
				pUser->notifyFunc = cbkNotify;

				if(deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL)
				{
					for(i=E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF+1; i<E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST;i++)
					{
						pUser->NotifyDeviceTypes[i]=XTRUE;
					}
				}
				else
				{
					pUser->NotifyDeviceTypes[deviceType]=XTRUE;
					if ( deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION )
					{
						XDevman_PdevicePowerCtrl[0].clientPowerSave[*phDeviceUser] = XTRUE;
						XDevman_PdevicePowerCtrl[0].clientPowerNeed[*phDeviceUser] = XFALSE;
						XDevman_PdevicePowerCtrl[0].clientChangeRequested[*phDeviceUser] = XTRUE;
					}
				}
			}
		}
		else
		{
			status = XDEVMAN_ERR_TERMINATING;
		}
	}

	XDEBUG_LOW_REPORT_1(0u, "finished with status = %d", status);

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;

}


/*---------------------------------------------------------------------------*/
/*----------------- internal functions --------------------------------------*/
/*---------------------------------------------------------------------------*/


void XDEVMAN_MainFunc (void* pData)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_MainFunc)

    XSTATUS status = XDEVMAN_ERR_NOT_LOCKED;

    XDEBUG_LOW_REPORT_0(0u, " ");

    /* Wait till the message queue is ready */
    XDEBUG_LOW_REPORT_1(0u, "Wait until the XDEVMAN task is created! task_handle=0x%X ", XDevman_Task.hTask);
    while (!(XDEVMAN_TASK_IsReady(&XDevman_Task)))
    {
		XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec ()/2);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
		XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");
	}
    XDEBUG_LOW_REPORT_1(0u, "The XDEVMAN task is runnning:)! task_handle=0x%X ", XDevman_Task.hTask);

    if(g_PvrTaskSemaphore != XNULL)
    {
        status = X_NDS_OS_ReleaseSemaphore(g_PvrTaskSemaphore);
        if(status == X_NDS_OS_STATUS_OK)
        {
            status = XSTATUS_OK;
        }
    }

    XDEBUG_ASSERT(status==XSTATUS_OK);

    /*Dispatch the messages to the XDEVMAN*/
    XDEVMAN_TASK_Run(&XDevman_Task);

}

PUBFUNC XSTATUS XDEVMAN_SendMessage(_in_ XMSG* msg)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_SendMessage)

	if(XDEVMAN_TASK_IsRunning(&XDevman_Task))
	{
		return XDEVMAN_TASK_SendMessage(&XDevman_Task,msg);
	}
	else
	{
	    XDEBUG_ERROR_0(0u, "The XDEVMAN task is not runnning, send message failed!");

		return XDEVMAN_WARN_NOT_RUNNING;
	}
}


XSTATUS XDEVMAN_ReceiveMessage(_in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_ReceiveMessage)
	XSTATUS status = X_OK;
	XULONG event=0;

	if(msg==XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	event = msg->type;
	/*For event profiling. Will save the start time before processing for a message starts.*/
	EVENT_PROFILE_SET_IN_TIME(XDEVMAN_EventProfile, event);

	switch(msg->msg_class)
	{
	case E_XDEVMAN_MESSAGE_CLASS_MANAGER:
		switch(msg->type)
		{
		case E_XDEVMAN_MESSAGE_DEVICE_CONNECTED:
			status = XDEVMAN_ConnectDevice((XDEVMAN_PHYSICAL_DEVICE_HANDLE)(msg->info.l[0]));
			break;
		case E_XDEVMAN_MESSAGE_DEVICE_DISCONNECTED:
			status = XDEVMAN_DisconnectDevice((XDEVMAN_PHYSICAL_DEVICE_HANDLE)(msg->info.l[0]), XTRUE);
			break;
		case E_XDEVMAN_MESSAGE_DEVICE_NEED_CHANGE:
			status = XDEVMAN_OnStateChange((XDEVMAN_LOGICAL_DEVICE_HANDLE)
				(msg->info.l[0]), XDEVMAN_STATE_TYPE_NEED);
			break;
		case E_XDEVMAN_MESSAGE_DEVICE_POWER_CHANGE:
			status = XDEVMAN_OnPowerStateChange((XDEVMAN_PHYSICAL_DEVICE_HANDLE)
				(msg->info.l[0]), XDEVMAN_STATE_TYPE_POWER);
			break;
		case E_XDEVMAN_MESSAGE_DEVICE_ACTIVATION_STATE_CHANGE:
			status = XDEVMAN_OnStateChange((XDEVMAN_LOGICAL_DEVICE_HANDLE)
				(msg->info.l[0]), XDEVMAN_STATE_TYPE_ACTIVATION);
			break;
		case E_XDEVMAN_MESSAGE_DEVICE_TERMINATED:
			status = XDEVMAN_ReleaseDevice((XDEVMAN_LOGICAL_DEVICE_HANDLE)
				(msg->info.l[0]));
			break;
		case E_XDEVMAN_MESSAGE_CHECK_QUEUE:
			status = XDEVMAN_CheckConnectionQueue();
			break;
		case E_XDEVMAN_MESSAGE_SEND_NOTIFICATION:
			status = XDEVMAN_SendNotification((XULONG)(msg->info.l[0]));
			break;
#ifdef XTVSER_CONFIG_PROJECT_MOR
		case E_XDEVMAN_MESSAGE_POWER_CHANGE_REQUESTED:
			status = XDEVMAN_CheckDevicePower( (XULONG)(msg->info.l[0]));
			break;
#endif /*XTVSER_CONFIG_PROJECT_MOR */
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
		case E_XDEVMAN_MESSAGE_POWER_OFF_IMMEDIATELY:
			status = XDEVMAN_ImmDevicePowerOff((XDEVMAN_LOGICAL_DEVICE_HANDLE)(msg->info.l[0]));
			break;
#endif
		default:
			XDEBUG_ERROR_1(0u, "Unknown message type received, type = %d",msg->type);
			break;
		}
		break;
	case E_XDEVMAN_MESSAGE_CLASS_LOGICAL_DEVICE:
		status = XDEVMAN_LOGICAL_DEVICE_ReceiveMessage(msg);
		break;
	case E_XDEVMAN_MESSAGE_CLASS_PHYSICAL_DEVICE:
		status = XDEVMAN_PHYSICAL_DEVICE_ReceiveMessage(msg);
		break;
#ifdef XTVSER_CONFIG_PROJECT_MOR
	case E_XDEVMAN_MESSAGE_CLASS_DISCOVERY:
		XDEVMAN_Notify2ReqdClients ((XDEVMAN_PHYSICAL_DEVICE_TYPE)msg->info.l[0],
												msg->type,(void*)msg->info.l[1]);
		break;
#endif /*XTVSER_CONFIG_PROJECT_MOR*/
	default:
		status = XDEVMAN_ERR_NOT_SUPPORTED;
	}

	/*For event profiling. Will save the end time after a message is processed.*/

	EVENT_PROFILE_SET_OUT_TIME(XDEVMAN_EventProfile);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	return status;
}

PUBFUNC void XDEVMAN_Lock(XSTATUS* pStatus, XSTATUS* pCommonStatus)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_Lock)

	int os_stat = X_NDS_OS_STATUS_OK;

	*pStatus = XDEVMAN_ERR_NOT_LOCKED;

#ifdef USE_OSAL_INTERFACE_API
    if(OSAL_STATUS_OK == OSAL_LOCK_MUTEX(XDevmanMutex))
    {
        *pStatus = X_OK;    
    }
#else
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
#endif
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

#ifdef USE_OSAL_INTERFACE_API
    if(OSAL_STATUS_OK == OSAL_UNLOCK_MUTEX(XDevmanMutex))
    {
        *pStatus = X_OK;    
    }
#else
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
#endif
		XDEBUG_ASSERT(*pStatus==XDEVMAN_ERR_NOT_LOCKED);
	}
}

/*Should be called from a locked section*/
PRVFUNC XDEVMAN_PHYSICAL_DEVICE* XDEVMAN_GetPhysicalDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
	int i =0;

	if(hPDevice == XDEVMAN_ILLEGAL_HANDLE)
	{
		return XNULL;
	}

	for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES ;i++)
	{
		if(XDevman_PDevices[i]!=XNULL)
		{
			if(XDevman_PDevices[i]->hPDevice == hPDevice)
			{
				return XDevman_PDevices[i];
			}
		}
	}

	return XNULL;
}

PRVFUNC XSTATUS XDEVMAN_ConnectDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_ConnectDevice)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XMSG msg;

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		if(XDevman_Terminating == XFALSE)
		{
			if(status == X_OK)
			{
				status = XDEVMAN_QUEUE_Push(hPDevice);
			}

			/* may be should do through message notification*/
			if(status == X_OK)
			{
				msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
  				msg.type = E_XDEVMAN_MESSAGE_CHECK_QUEUE;
				status = XDEVMAN_SendMessage(&msg);
			}
		}
	}

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}


	XDEBUG_ASSERT(status == X_OK);
	return status;
}

PRVFUNC XSTATUS XDEVMAN_DisconnectDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
										 XBOOL bExtracted)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_DisconnectDevice)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
	XMSG msg;

	if(hPDevice == XDEVMAN_ILLEGAL_HANDLE)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status,&status);

	if(status == X_OK)
	{
		pPDevice = XDEVMAN_GetPhysicalDevice(hPDevice);
		if(pPDevice != XNULL)
		{
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
			/*Check for unsafe removal*/
			if ( pPDevice->isPrepareDisconnection == XFALSE )
			{
				XNOTIFY_PAYLOAD payload = { 0 };
				XULONG nNotificationID = XDEVMAN_ILLEGAL_HANDLE;

				if(status == X_OK)
				{

					payload.result.unsigned_short_val[0] = E_XDEVMAN_DISCONNECTION_MODE_UNSAFE;
					payload.result.unsigned_short_val[1] = E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DISCONNECTED;

					status = XDEVMAN_NOTIFICATION_QUEUE_Push(E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY,
						XCLIENT_ILLEGAL_ID, hPDevice,payload.result, &nNotificationID);
				}

				if(status == X_OK)
				{
					msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
					msg.type = E_XDEVMAN_MESSAGE_SEND_NOTIFICATION;
					msg.info.l[0] = nNotificationID;
					status = XDEVMAN_SendMessage(&msg);
				}

				if(status == X_OK)
				{
					msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
					msg.type = E_XDEVMAN_MESSAGE_CHECK_QUEUE;
					status = XDEVMAN_SendMessage(&msg);
				}
			}
			else
#endif /*XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT*/
			{
			status = XDEVMAN_StopDevice(pPDevice, bExtracted);
                XDEVMAN_ResetDevicePowerCtrl(hPDevice);
		}
		}
		else
		{
			XDEVMAN_QUEUE_Remove(hPDevice);

			msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
  			msg.type = E_XDEVMAN_MESSAGE_CHECK_QUEUE;
			status = XDEVMAN_SendMessage(&msg);
		}
	}

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

PRVFUNC XSTATUS XDEVMAN_CheckConnectionQueue(void)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_CheckConnectionQueue)
	XSTATUS status = X_OK;
	XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType = E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF;
	XDEVMAN_PHYSICAL_DEVICE* pDevice = XNULL;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		if(XDevman_Terminating == XFALSE)
		{
			if(status == X_OK)
			{
				status = XDEVMAN_QUEUE_Pop(&hPDevice);
			}

			if(hPDevice != XDEVMAN_ILLEGAL_HANDLE)
			{
				if(status == X_OK)
				{
					pDevice = XDEVMAN_GetPhysicalDevice(hPDevice);
					if(pDevice != XNULL)
					{
						status = XDEVMAN_WARN_ALREADY_EXIST;
					}
				}

				if(status == X_OK)
				{
					status = XDEV_DISCOVERY_GetDeviceType(hPDevice, &deviceType);

					if(status == X_OK)
					{
						status = XDEV_FACTORY_AllocatePhysicalDevice(hPDevice,
							deviceType, &pDevice);

						if((status == X_OK) && (pDevice != XNULL))
						{
							status = XDEVMAN_PrepareDevice(pDevice);
						}
						else if(status == XDEVMAN_ERR_NO_FREE_ENTRY)
						{
							/*If allocation do not succeed - Push back to QUEUE*/
							status = XDEVMAN_QUEUE_Push(hPDevice);
						}
					}
					else if(status == XDEVMAN_ERR_NOT_FOUND)
					{
						/* device already removed - no information in device discovery module */
						status = X_OK;
					}
				}
			}
		}
	}

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	if(status == XDEVMAN_WARN_ALREADY_EXIST)
	{
		/* Just print error that the device exist already */
		status = X_OK;
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

/*Should be called from a locked section*/
PRVFUNC XSTATUS XDEVMAN_PrepareDevice(XDEVMAN_PHYSICAL_DEVICE* pDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_PrepareDevice)
	XSTATUS status = X_OK;
	XBOOL bStored = XFALSE;
	int i =0;
	XMSG msg;
	XNOTIFY_PAYLOAD payload;
	XBOOL isPermissionRequired = XFALSE;
	XULONG nNotificationID=XDEVMAN_ILLEGAL_HANDLE;

	if(pDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	if(XDevman_Terminating == XFALSE)
	{
		XDEBUG_HIGH_REPORT_1(0u, "started for physical device, handle = %d", pDevice->hPDevice);

		/*store device pointer*/
		for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES && bStored == XFALSE;i++)
		{
			if(XDevman_PDevices[i]==XNULL)
			{
				XDevman_PDevices[i] = pDevice;
				bStored = XTRUE;
			}
		}

		if(bStored == XFALSE)
		{
			XDEBUG_ASSERT_ZERO("No free entry for a physical device!");
			XDEVMAN_ReleaseDevice(pDevice->hPDevice);
			return XDEVMAN_ERR_NO_FREE_ENTRY;
		}


		if(status == X_OK)
		{
			status = XDEVMAN_PHYSICAL_DEVICE_InitDevice(pDevice);
		}

		if(status == X_OK)
		{
			status = XDEV_DISCOVERY_GetDeviceInfo(pDevice->hPDevice, &(pDevice->isExtraInfoValid) ,
				&(pDevice->extraInfo), &(pDevice->deviceInfo));

			if(status == XDEVMAN_ERR_NOT_FOUND)
			{
				/* device was removed already - release it */
				status = XDEVMAN_ReleaseDevice(pDevice->hPDevice);
			}
		}

		if(status == X_OK)
		{
			pDevice->isPermissionExpected = XFALSE;
			status = XDEV_FACTORY_IsPermissionRequired(pDevice, &isPermissionRequired);
		}

		if(status == X_OK)
		{
#ifdef XTVSER_CONFIG_PROJECT_MOR
		  /*As per new requiement white list validation can be skipped & engine
			still requires the device detected notification. So deviceman
			sends the device detected notification and if permission is not
			required it starts the device. In this case its been
			agreed upon that engine shall cache the notification & shall NOT
			do the run physical device process */
			pDevice->isPermissionExpected = isPermissionRequired;
			payload.result.unsigned_short_val[0] = 0;
			payload.result.unsigned_short_val[1] = E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DETECTED;
			status = XDEVMAN_NOTIFICATION_QUEUE_Push(E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY,
							XCLIENT_ILLEGAL_ID, pDevice->hPDevice,payload.result, &nNotificationID);

			if(status == X_OK)
			{
				msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
				msg.type = E_XDEVMAN_MESSAGE_SEND_NOTIFICATION;
				msg.info.l[0] = nNotificationID;
				status = XDEVMAN_SendMessage(&msg);
				if(isPermissionRequired == XFALSE)
				{
					status = XDEVMAN_StartDevice(pDevice->hPDevice);
				}
			}
#else
			if(isPermissionRequired == XTRUE)
			{
				pDevice->isPermissionExpected = XTRUE;
				payload.result.unsigned_short_val[0] = 0;
				payload.result.unsigned_short_val[1] = E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DETECTED;
				status = XDEVMAN_NOTIFICATION_QUEUE_Push(E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY,
					XCLIENT_ILLEGAL_ID, pDevice->hPDevice,payload.result, &nNotificationID);

				if(status == X_OK)
				{
					msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
  					msg.type = E_XDEVMAN_MESSAGE_SEND_NOTIFICATION;
					msg.info.l[0] = nNotificationID;
					status = XDEVMAN_SendMessage(&msg);
				}
			}
			else
			{
				status = XDEVMAN_StartDevice(pDevice->hPDevice);
			}
#endif /* XTVSER_CONFIG_PROJECT_MOR */

		}
	}

	XDEBUG_HIGH_REPORT_1(0u, "finished with status %d", status);

	return status;
}

/*---------------------------------------------------------------------------*/
#ifdef XTVSER_CONFIG_PROJECT_MOR
PRVFUNC DEVICEMAN_POWER_STATE XDEVMAN_GetCurrentStateExternal(_in_ XDEVMAN_POWER_STATE_INT state)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetCurrentStateExternal)

    DEVICEMAN_POWER_STATE res_state = E_DEVICEMAN_POWER_STATE_UNDEF;

    switch(state)
    {
        case E_XDEVMAN_POWER_STATE_INT_UNDEF:
            res_state = E_DEVICEMAN_POWER_STATE_UNDEF;
            break;

        case E_XDEVMAN_POWER_STATE_INT_ON:
            res_state = E_DEVICEMAN_POWER_STATE_ON;
            break;

        case E_XDEVMAN_POWER_STATE_INT_OFF:
            res_state = E_DEVICEMAN_POWER_STATE_OFF;
            break;

        case E_XDEVMAN_POWER_STATE_INT_TURNING_ON:
        case E_XDEVMAN_POWER_STATE_INT_ABORT_TESTING:
            res_state = E_DEVICEMAN_POWER_STATE_TURNING_ON;
            break;

        case E_XDEVMAN_POWER_STATE_INT_WAITING_TO_TURN_OFF:
            res_state = E_DEVICEMAN_POWER_STATE_ABOUT_TO_TURN_OFF;
            break;

        case E_XDEVMAN_POWER_STATE_INT_TURNING_OFF:
        case E_XDEVMAN_POWER_STATE_INT_TESTING:
        case E_XDEVMAN_POWER_STATE_INT_FINISH_TESTING:
            res_state = E_DEVICEMAN_POWER_STATE_TURNING_OFF;
            break;

        default:
            XDEBUG_ERROR_1(0u, "Undefined state, state=%d", state);
            XDEBUG_ASSERT_ZERO("UNDEFINED STATE! SOMETHING IS CORRUPTED HERE!!!");
    }
    return res_state;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XDEVMAN_POWER_STATE_INT XDEVMAN_FS_PowerStateToPowerState(XDEVMAN_PHYSICAL_DEVICE_HANDLE device, XTV_POWER_STATE fsPowerState)
/*!<
  \Description: translate translate file system power state to power state
  \Parameters:
      \- fsPowerState :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_FS_PowerStateToPowerState)

	XDEVMAN_POWER_STATE_INT newState;

	XDEBUG_LOW_REPORT_0(0u, " ");
	if ( XTVFS_PowerReady((char*)XDevman_PdevicePowerCtrl[device].fsDriveName, fsPowerState) )
	{
		newState = E_XDEVMAN_POWER_STATE_INT_ON;
	}
	else
	{
		newState = E_XDEVMAN_POWER_STATE_INT_OFF;
	}

	return newState;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XDEVMAN_LoadDSTTime(XDEVMAN_POWER_CONTROL_INFO* pDevicePowerInfo)
{
	pDevicePowerInfo->last_time_dst_activated.time = XDEVMAN_ANSI_TIME_IN_THE_PAST;
	pDevicePowerInfo->last_time_dst_activated.milli = 0;
	pDevicePowerInfo->testSucceeded = XFALSE;
}

/*---------------------------------------------------------------------------*/

PRVFUNC void XDEVMAN_StoreDSTTime(XDEVMAN_POWER_CONTROL_INFO* pDeviceInfo)
{

}

PRVFUNC XSTATUS XDEVMAN_AskForAcallToCheckDevicePower( XDEVMAN_PHYSICAL_DEVICE_HANDLE device )
{
	XMSG msg;
	XSTATUS status;

	msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
	msg.type = E_XDEVMAN_MESSAGE_POWER_CHANGE_REQUESTED;
	msg.info.l[0]=(XLONG)device;
	status = XDEVMAN_SendMessage(&msg);

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_CheckDevicePower(XDEVMAN_PHYSICAL_DEVICE_HANDLE device)
/*!<
  \Description: check if the device power save mode and power state need to change
  \Parameters:
      \- device :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_CheckDevicePower)

	XSTATUS stat = X_OK;
	int c;
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XBOOL isPowerSaving = XFALSE;
	XBOOL isPowerNeeded = XFALSE;
	XDEVMAN_POWER_SAVE_MODE newSaveMode;
	XDEVMAN_POWER_STATE_INT prevState;
	XDEVMAN_PHYSICAL_DEVICE	*pphysicaldevice = XNULL;
	XDEVMAN_LOGICAL_DEVICE	*plogicaldevice = XNULL;
	XDEVMAN_LOGICAL_DEVICE_HANDLE hLogicalDevice;
	DEVICEMAN_DEVICE	deviceType = E_DEVICEMAN_DEVICE_DISK1;

	XDEBUG_HIGH_REPORT_3(0u, "device= %d, inPowerControl= %d, inTransition= %d\n",
		device, XDevman_PdevicePowerCtrl[device].isPowerControl, XDevman_PdevicePowerCtrl[device].inPowerStateTransition);

	XDEVMAN_Lock(&lock_status, &status);

	/* do not check the power requests if the device is in some power transition - it
	will be checked anyway when the transition ends */
	/* NOTE: this should be inside the semaphore to prevent 2 tasks to see FALSE value and continue both */
	if (XDevman_PdevicePowerCtrl[device].inPowerStateTransition)
	{
		XDEVMAN_Unlock(&lock_status );
		return X_OK;
	}

	/* NOTE: MEANWHILE power save mode change is by the same logic in all devices - but
		power state change is device-specific */

	/* remember old value for clients notifications */
	prevState = XDevman_PdevicePowerCtrl[device].powerState;

	/* do not check the power requests if the device is not in power control, but notify the clients in any case -
	maybe one of them is waiting for a notification, even when power control is off */
	if (XDevman_PdevicePowerCtrl[device].isPowerControl)
	{
		/* check the device power requirements from all clients */
		isPowerSaving = XTRUE;
		isPowerNeeded = XFALSE;
		for (c = 0; c < XDEVMAN_MAX_USERS; c++)
		{
			if( XDevman_Users[c].hUser != XDEVMAN_ILLEGAL_HANDLE )/* this is a registered client */
			{
				if(XDevman_PdevicePowerCtrl[device].clientPowerSave[c] == XFALSE)
				{
					isPowerSaving = XFALSE;
				}
				if(XDevman_PdevicePowerCtrl[device].clientPowerNeed[c] == XTRUE)
				{
					isPowerNeeded = XTRUE;
				}
			}
		}

		/* check if the device POWER SAVE MODE should change */
		/* currenly this is common for all devices */
		newSaveMode = XDevman_PdevicePowerCtrl[device].powerSaveMode; /* assume no change */
		if (isPowerSaving)
		{
			newSaveMode = E_XDEVMAN_POWER_SAVE_MODE_ON/*E_DEVICEMAN_POWER_SAVE_ON*/;
		}
		else
		{
			newSaveMode = E_XDEVMAN_POWER_SAVE_MODE_OFF/*E_DEVICEMAN_POWER_SAVE_OFF*/;
		}

		/* change the device power save mode if needed */
		if (newSaveMode != XDevman_PdevicePowerCtrl[device].powerSaveMode)
		{
			XDevman_PdevicePowerCtrl[device].powerSaveMode = newSaveMode;
		}


		/* check if the device POWER STATE should change */
		switch (deviceType)
		{
		case E_DEVICEMAN_DEVICE_DISK1 :
			stat = XDEVMAN_CheckDiskPowerState(device, isPowerSaving, isPowerNeeded);
			break;

		/* TBD add other devices here

		case E_DEVICEMAN_DEVICE_TBD :
			stat = CheckTBDPowerState(device, isPowerSaving, isPowerNeeded);
			break;
		*/

		default :
			XDEBUG_ERROR_1(0u, "illegal device= %d\n", device);
			stat = XDEVMAN_ERR_INVALID_PARAM;
			break;
		}
	}
	XDEVMAN_Unlock(&lock_status);
	/* notify clients about state changes */
	/* NOTE: client notifications must be OUTSIDE SEMAPHORE in case some client calls
	the DeviceMan API from inside the callback function */

	for(c=0; c<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES ;c++)
	{
		if(XDevman_PDevices[c]!=XNULL)
		{
			if(XDevman_PDevices[c]->hPDevice == device)
			{
				pphysicaldevice = XDevman_PDevices[c];
				break;
			}
		}
	}

	if ( pphysicaldevice != XNULL )
	{
		for(c=0; c<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES; c++)
		{
			hLogicalDevice = pphysicaldevice->pLogicalDevices[c].hLDevice;
			if( ( hLogicalDevice != XDEVMAN_ILLEGAL_HANDLE ) &&\
					( hLogicalDevice < XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES ))
			{
				plogicaldevice = &pphysicaldevice->pLogicalDevices[c];

				XDEVMAN_NotifyUsers( plogicaldevice,
										(XUSHORT)XDEVMAN_GetCurrentStateExternal(prevState),
										(XUSHORT)XDEVMAN_GetCurrentStateExternal(
													XDevman_PdevicePowerCtrl[device].powerState),
								XDEVMAN_STATE_TYPE_POWER);
			}
		}
	}
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void XDEVMAN_FS_PowerNotify(char * fsDriveName, XTV_POWER_STATE fsPowerState)
/*!<
  \Description:
  \Parameters:
      \- fsDriveName :
      \- fsPowerState :
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_FS_PowerNotify)

	XDEVMAN_PHYSICAL_DEVICE_HANDLE device = 0;
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_POWER_STATE_INT newState;
	XLONG eventData1, eventData2; /* for clients notify function */
    XUSHORT itr = 0;

	XDEBUG_APIENTER_2(0u, "fsDriveName= %s, fsPowerState= %d\n",
		(fsDriveName == NULL) ? "(null)" : fsDriveName, fsPowerState);


#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND

		/*No need to notify any clients or change the power state as we have already unmounted the disk and will be unbinding it now*/
		if (XDevmanImmDiskPowerOff == XTRUE)
		{
			XDevmanImmDiskPowerOff = XFALSE;
			return;
		}

#endif

	/* search for device with matching drive name */
	/* MEANWHILE assume that disk device is disk 1 */

    for(itr=0;itr<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES;itr++)
	{
        if(strcmp(fsDriveName, (char*)XDevman_PdevicePowerCtrl[itr].fsDriveName) == 0 )
		{
            device = itr;
			break;
        }
    }

	/* check if the device power state changed */
	newState = XDEVMAN_FS_PowerStateToPowerState(device, fsPowerState); /* translate the FS power state */

	/* if we are turning on thru an intermediate state we should not change our state in this notification */
	if (XDevman_PdevicePowerCtrl[device].powerState == E_XDEVMAN_POWER_STATE_INT_TURNING_ON &&
		XDevman_PdevicePowerCtrl[device].fsPowerOnState != E_XTV_POWER_STATE_ON &&
		fsPowerState == XDevman_PdevicePowerCtrl[device].fsPowerOnState)
	{
		newState = XDevman_PdevicePowerCtrl[device].powerState; /* state unchanged */

	}
	eventData1 = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, device, 0, 0); /* for event notify */
	eventData2 = PACK_NOTIFY_DATA_SHORT(XDEVMAN_GetCurrentStateExternal(newState), XDEVMAN_GetCurrentStateExternal(XDevman_PdevicePowerCtrl[device].powerState)); /* save states for event notify */
	if ( XDEVMAN_GetCurrentStateExternal(newState) != XDEVMAN_GetCurrentStateExternal(XDevman_PdevicePowerCtrl[device].powerState) )		/* state changed */
	{
		/* update current state before notifying clients to avoid race conditions */
		XDevman_PdevicePowerCtrl[device].powerState = newState;
		XDevman_PdevicePowerCtrl[device].powerStateStartTime = X_NDS_OS_Get_Time_In_Ticks();
	}
	XDevman_PdevicePowerCtrl[device].inPowerStateTransition = XFALSE; /* mark that we are not in power state transition */

	/* check the device again - maybe some request changed while we were in transition */
	/* NOTE: we CAN NOT ask the FS to change state from the context of the FS callback function - so */
	/* set an alarm to switch to the timer task context - this should be inside semaphore */
	/* NOTE: timer may be set already, but if it is set it will be changed */

	XDEVMAN_Lock(&lock_status, &status);

	XDevman_PdevicePowerCtrl[device].bNotifyAllClients = XTRUE;
	status = XDEVMAN_AskForAcallToCheckDevicePower(device);

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_APIEXIT_0(0u, "Finished");
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_TimerAlarmProc(ALARM_REL *timer)
/*!<
  \Description: timer alarm callback proc
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_TimerAlarmProc)

	XSTATUS status = X_OK;
	XDEVMAN_PHYSICAL_DEVICE_HANDLE device;

	XDEBUG_LOW_REPORT_0(0u, " ");

#ifdef ENABLE_LP64_SUPPORT
	device = (XDEVMAN_PHYSICAL_DEVICE_HANDLE)  timer->userdata;
#else
	device = (XDEVMAN_PHYSICAL_DEVICE_HANDLE) (int) timer->userdata;
#endif

	status = XDEVMAN_AskForAcallToCheckDevicePower(device);/*NA@NDS added for SR5*/
	if( status != XSTATUS_OK )/*we print it out before*/
	  return XDEVMAN_ERR_INVALID_PARAM;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
void XDEVMAN_FSTestAbortCallback(char* 	drive_id,int	test_id,int  *abortResult)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_FSTestAbortCallback)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XDEVMAN_PHYSICAL_DEVICE_HANDLE device = 0;

	XDEBUG_APIENTER_2(0u, "Drive = %s, Test ID = %d\n",
	(drive_id == NULL) ? "(null)" : drive_id, test_id);

	if(test_id != XHDDTEST_SHORT_DST_INTERRUPTIVE)
	{
		/*What will be if it is not equal?!*/
		XDEBUG_ERROR_2(0u, "Wrong test id! device_name =%s , test_id=%d", drive_id, test_id);
		XDEBUG_ASSERT_ZERO("THE TEST ID IS NOT WHAT WE REQUESTED! SOMETHING IS CORRUPTED HERE!!!");
		XDEBUG_APIEXIT_0(0u, "Finished with ERROR");
		return;
	}
	XDEVMAN_Lock(&lock_status, &status);

	if( (XDevman_PdevicePowerCtrl[device].powerState == E_XDEVMAN_POWER_STATE_INT_ABORT_TESTING)||
	  	(XDevman_PdevicePowerCtrl[device].powerState == E_XDEVMAN_POWER_STATE_INT_TESTING) )
	{
	  XDEBUG_LOW_REPORT_0(0u, "Abort succeed!");
	}
	else
	{
	  //XDEBUG_ERROR_1(0u, "Wrong state! state =%s ", XDEVMAN_POWER_STATE_INT[XDevman_PdevicePowerCtrl[device].powerState]);
	  /*XDEBUG_ASSERT_ZERO("WRONG STATE!!!");*/
	}
	status = XDEVMAN_AskForAcallToCheckDevicePower ( device );

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_APIEXIT_0(0u, "Finished");
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_SetTimer(XDEVMAN_PHYSICAL_DEVICE_HANDLE device, int relTime)
/*!<
  \Description: set/change/clear a timer for a relative time
  \Parameters:
      \- device :
      \- relTime : relative time (mili) or 0 to clear timer
  \Returns:
\*---------------------------------------------------------------------------*/
{
	/* in any case clear old timer if it is set */
	XDEBUG_DEFINE_FUNC(XDEVMAN_SetTimer);

   XDEBUG_LOW_REPORT_0(0u, " ");
	if (XDevman_PdevicePowerCtrl[device].timerIsSet)
	{
		if (ALARM_ClearREL(& XDevman_PdevicePowerCtrl[device].timer) != X_OK)
			return XDEVMAN_ERR_INVALID_PARAM;
		XDevman_PdevicePowerCtrl[device].timerIsSet = XFALSE;
	}

	/* set new timer if required */
	if (relTime > 0)
	{
		XDevman_PdevicePowerCtrl[device].timer.milli = relTime;
		XDevman_PdevicePowerCtrl[device].timer.repeat = XFALSE;
		XDevman_PdevicePowerCtrl[device].timer.timer_proc = XDEVMAN_TimerAlarmProc;
		XDevman_PdevicePowerCtrl[device].timer.userdata = (void *) device;

		if (ALARM_SetREL(& XDevman_PdevicePowerCtrl[device].timer) != X_OK)
			return XDEVMAN_ERR_INVALID_PARAM;
		XDevman_PdevicePowerCtrl[device].timerIsSet = XTRUE;
	}

	return X_OK;
}

#ifdef XTVSER_FEATURE_DISK_SHORT_TEST

PRVFUNC XDEVMAN_PHYSICAL_DEVICE_HANDLE XDEVMAN_GetDevice(char* drive_id)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_GetDevice)

    XDEVMAN_PHYSICAL_DEVICE_HANDLE itr = 0;

    for(itr=0;itr<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES;itr++)
	{
        if(strcmp(drive_id, (char*)XDevman_PdevicePowerCtrl[itr].fsDriveName) == 0 )
		{
			break;
        }
    }
	return itr;
}

PRVFUNC void XDEVMAN_FSTestCallback (char* drive_id, int test_id, void *outParams)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_FSTestCallback)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
    XDEVMAN_PHYSICAL_DEVICE_HANDLE device;

	XDEBUG_APIENTER_2(0u, "Drive = %s, Test ID = %d\n",
								(drive_id == NULL) ? "(null)" : drive_id, test_id);

	if(test_id != XHDDTEST_SHORT_DST_INTERRUPTIVE)
	{
		/*what will be if it is not equal?!*/
		XDEBUG_ERROR_2(0u, "Wrong test id! device_name =%s , test_id=%d", drive_id, test_id);
		XDEBUG_ASSERT_ZERO("THE TEST ID IS NOT WHAT WE REQUESTED! SOMETHING IS CORRUPTED HERE!!!");
		XDEBUG_APIEXIT_0(0u, "Finished with ERROR!!!");
		return;
	}

	XDEVMAN_Lock(&lock_status, &status);

	device = XDEVMAN_GetDevice(drive_id);

	if( (XDevman_PdevicePowerCtrl[device].powerState == E_XDEVMAN_POWER_STATE_INT_ABORT_TESTING)||
		(XDevman_PdevicePowerCtrl[device].powerState == E_XDEVMAN_POWER_STATE_INT_TESTING) )
	{
		/*Set the "last_time_dst_activated" only if we finish a full dst test!*/
		if(XDevman_PdevicePowerCtrl[device].powerState == E_XDEVMAN_POWER_STATE_INT_TESTING)
		{
			XDevman_PdevicePowerCtrl[device].testSucceeded = XTRUE;
		}
		XDevman_PdevicePowerCtrl[device].powerState = E_XDEVMAN_POWER_STATE_INT_FINISH_TESTING;
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Wrong state!");
		/*XDEBUG_ASSERT_ZERO("WRONG STATE!!!");*/
	}

	status = XDEVMAN_AskForAcallToCheckDevicePower(device);
	XDEVMAN_Unlock(&lock_status);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", status);
	return;
}
#endif /* XTVSER_FEATURE_DISK_SHORT_TEST */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_CheckDiskPowerState(XDEVMAN_PHYSICAL_DEVICE_HANDLE device, XBOOL isPowerSaving, XBOOL isPowerNeeded)
/*!<
  \Description: Check if the disk power state should change and notify clients if it does
  \Parameters:
      \- device : disk device id
      \- isPowerNeeded : is device power needed by any client
  \Returns: new power state
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_CheckDiskPowerState)
    XDEVMAN_POWER_STATE_INT newState,last_power_state;
    unsigned long curTimeTicks;
    long timeDiff;
    XTVFSSTATUS fsStat;
    XBOOL isStartTesting=XFALSE;
    XBOOL isAbortTesting=XFALSE;
    static int testAbortRes=0;/*get the test abort result*/
    long nDelayTime = 0;
    XSTATUS status = XSTATUS_OK;

#ifdef XTVSER_FEATURE_DISK_SHORT_TEST
    static XHddTest_ShortTestResult hddTestRes;/*enable the call to - not been used in DEVICEMAN*/
    XTIME current_time;
    XLONG time_interval=0;
    current_time.time=0;
    current_time.milli=0;
#endif

    XDEBUG_LOW_REPORT_3(0u,"device = %d, isPowerSaving=%d, isPowerNeeded=%d\n", device, isPowerSaving, isPowerNeeded);
    /* check if the disk supports power ON at all */
    if (XDevman_PdevicePowerCtrl[device].fsPowerOnState == E_XTV_POWER_STATE_OFF) /* the disk can not be turned ON */
        return X_OK;

    /* check if the disk supports power OFF at all */
    if (XDevman_PdevicePowerCtrl[device].fsPowerOffState == E_XTV_POWER_STATE_ON) /* no "power off" state */
        return X_OK;

    /* compute the next power state and the next FS request */
    last_power_state = XDevman_PdevicePowerCtrl[device].powerState;
    newState = XDevman_PdevicePowerCtrl[device].powerState; /* assume the state will not change */

    XDevman_PdevicePowerCtrl[device].nextFsPowerState = E_XTV_POWER_STATE_TRANSITION; /* assume no FS request */

    switch (XDevman_PdevicePowerCtrl[device].powerState)
    {
        case E_XDEVMAN_POWER_STATE_INT_ON:      /* disk is on */
        /* check if we need to turn power off */
        if (isPowerSaving && ! isPowerNeeded) /* device is power saving AND no one needs power */
        {
            XDevman_PdevicePowerCtrl[device].bNotifyAllClients = XTRUE;

            curTimeTicks = X_NDS_OS_Get_Time_In_Ticks();

            if(XDevman_PdevicePowerCtrl[device].lastDeviceUsageTime == 0)
            {
                XDevman_PdevicePowerCtrl[device].lastDeviceUsageTime = X_NDS_OS_Get_Time_In_Ticks();
                nDelayTime = 0;
            }
            else
            {
                /* check if there is not overflow */
                if(XDevman_PdevicePowerCtrl[device].lastDeviceUsageTime > curTimeTicks)
                {
                    nDelayTime = 0;
                }
                else
                {
                    nDelayTime = (curTimeTicks - XDevman_PdevicePowerCtrl[device].lastDeviceUsageTime)/X_NDS_OS_Time_Tick_Per_Sec();
                }
            }

            /* check how long we were in this state */
            timeDiff = curTimeTicks - XDevman_PdevicePowerCtrl[device].powerStateStartTime; /* unsigned - works even if clock wrapped around */
            timeDiff = timeDiff / X_NDS_OS_Time_Tick_Per_Sec(); /* convert to seconds */
            if (timeDiff >= XDEVMAN_DISK_MIN_POWER_ON_TIME_SEC) /* we were turned on long enough */
            {
                if(nDelayTime >= XDEVMAN_DEVICE_POWER_OFF_DELAY)
                {
#ifndef XTVSER_ENABLE_PRE_SPINDOWN_NOTIFICATION
                    XDevman_PdevicePowerCtrl[device].lastDeviceUsageTime = 0;
                    isStartTesting = XTRUE;
                    newState = E_XDEVMAN_POWER_STATE_INT_TESTING;
#else
                    newState = E_XDEVMAN_POWER_STATE_INT_WAITING_TO_TURN_OFF;
                    /* Setting a timer to introduce a delay so that all passive disk clients (like MDM-ENC) will relinquish disk access */
                    XDEVMAN_SetTimer(device, XDEVMAN_DISK_POWER_OFF_DELAY_TIME_MILLI_SEC);
#endif
                }
                else
                {
                    nDelayTime = (XDEVMAN_DEVICE_POWER_OFF_DELAY - nDelayTime) * 1000;
                    XDEVMAN_SetTimer(device, (int)nDelayTime);
                }
            }
            else
            {
                /* set timer to check state again when it may need to change */
                timeDiff = (XDEVMAN_DISK_MIN_POWER_ON_TIME_SEC - timeDiff) * 1000;
                XDEVMAN_SetTimer(device, (int)timeDiff);/*the time have to be small- no more then XDEVMAN_DISK_MIN_POWER_ON_TIME_SEC*/
            }
        }
        else
        {
            XDevman_PdevicePowerCtrl[device].lastDeviceUsageTime = 0;
        }
        break;

        case E_XDEVMAN_POWER_STATE_INT_WAITING_TO_TURN_OFF:
        if (isPowerSaving && ! isPowerNeeded) /* device is power saving AND no one needs power */
        {
            XDevman_PdevicePowerCtrl[device].lastDeviceUsageTime = 0;
            isStartTesting = XTRUE;
            newState = E_XDEVMAN_POWER_STATE_INT_TESTING;
        }
        else
        {
            newState = E_XDEVMAN_POWER_STATE_INT_ON;
        }
        break;

        case E_XDEVMAN_POWER_STATE_INT_TURNING_ON:      /* disk is turning on */
        /* check if we need to issue another FS power on request - if the FS power on is in a few steps */
        /*actually its complete the turning on scenario by moving from the intermediate stat to on*/
        if ( isPowerNeeded ) /* still turning on */
        {
            XDevman_PdevicePowerCtrl[device].bNotifyAllClients = XTRUE;

            if (XDevman_PdevicePowerCtrl[device].fsPowerOnState != E_XTV_POWER_STATE_ON) /* turn on is thru another intermediate state */
            {
                XDevman_PdevicePowerCtrl[device].nextFsPowerState = E_XTV_POWER_STATE_ON; /* next FS power state to request is ON */
            }
        }
        break;

        case E_XDEVMAN_POWER_STATE_INT_TURNING_OFF:     /* disk is turning off */
        /* we must allow to turn on while turning off - so "turning off" and "off" are handled the same */
        /*break;*/
        case E_XDEVMAN_POWER_STATE_INT_OFF:     /* disk is off */

        /* check if we need to turn power on */

        if (! isPowerSaving || isPowerNeeded)/* device is not power saving OR someone needs power */
        {
            newState = E_XDEVMAN_POWER_STATE_INT_TURNING_ON; /* need to turn power on */
            XDevman_PdevicePowerCtrl[device].nextFsPowerState = XDevman_PdevicePowerCtrl[device].fsPowerOnState; /* next FS power state to request is ON */
        }
        break;

        case E_XDEVMAN_POWER_STATE_INT_TESTING :        /* DST is working */
        if (! isPowerSaving || isPowerNeeded)/* device is not power saving OR someone needs power */
        {
            isAbortTesting=XTRUE;
            newState = E_XDEVMAN_POWER_STATE_INT_ABORT_TESTING; /*this is relevant only if the abort is not synchronize*/
        }
        break;

        case E_XDEVMAN_POWER_STATE_INT_FINISH_TESTING:
        if(XDevman_PdevicePowerCtrl[device].testSucceeded == XTRUE)
        {
            if(TDATE_GetCurrent(&XDevman_PdevicePowerCtrl[device].last_time_dst_activated) == XSTATUS_OK)
            {
                XDevman_PdevicePowerCtrl[device].last_time_dst_activated.milli=0;
                XDEVMAN_StoreDSTTime(&(XDevman_PdevicePowerCtrl[device]));
            }
            else
            {
                XDEBUG_ERROR_0(0u, "TDATE_GetCurrent FAILED!!! set the current time to be as default!");
                XDevman_PdevicePowerCtrl[device].last_time_dst_activated.time=XDEVMAN_ANSI_TIME_IN_THE_PAST;
                XDevman_PdevicePowerCtrl[device].last_time_dst_activated.milli=0;
            }
            XDevman_PdevicePowerCtrl[device].testSucceeded = XFALSE;
        }
        if (isPowerSaving && ! isPowerNeeded) /* device is power saving AND no one needs power */
        {
            newState = E_XDEVMAN_POWER_STATE_INT_TURNING_OFF; /* need to turn power off */
            XDevman_PdevicePowerCtrl[device].nextFsPowerState = XDevman_PdevicePowerCtrl[device].fsPowerOffState; /* next FS power state to request is OFF */
        }
        else
        {
            XDevman_PdevicePowerCtrl[device].bNotifyAllClients = XTRUE;
            newState /*XDevman_PdevicePowerCtrl[device].powerState*/ = E_XDEVMAN_POWER_STATE_INT_ON;
        }
        break;

        case E_XDEVMAN_POWER_STATE_INT_ABORT_TESTING :      /* Device is in the middle of aborting the DST */
        /*Nothing to do!*/
        break;

        default :
        XDEBUG_ERROR_2(0u, "device= %d, illegal powerState= %d\n", device, XDevman_PdevicePowerCtrl[device].powerState);
        return XDEVMAN_ERR_INVALID_PARAM;
    }

    XDEBUG_LOW_REPORT_6(0u,"device= %d, isPowerSaving= %d, isPowerNeeded= %d, current disk powerState= %d, newState= %d, nextFsPowerState= %d\n",
            device, isPowerSaving, isPowerNeeded, XDevman_PdevicePowerCtrl[device].powerState, newState, XDevman_PdevicePowerCtrl[device].nextFsPowerState);


    /* change the device power state if needed */
    /* NOTE: change it before calling FS because FS may do its notify callback synchronously in our call */
    if (newState != XDevman_PdevicePowerCtrl[device].powerState)        /* state changed */
    {
        /* update current state before notifying clients to avoid race conditions */
        XDevman_PdevicePowerCtrl[device].powerState = newState;
      /*We don't want to set the start time if we are not in a power state transition (like in DST test...)*/
      if( XDEVMAN_GetCurrentStateExternal(newState) != XDEVMAN_GetCurrentStateExternal(last_power_state) )
        {
            XDEBUG_EXTBEFORE_0(0u, "X_NDS_OS_Get_Time_In_Ticks");
            XDevman_PdevicePowerCtrl[device].powerStateStartTime = X_NDS_OS_Get_Time_In_Ticks();
            XDEBUG_EXTAFTER_1(0u, "X_NDS_OS_Get_Time_In_Ticks, time in ticks = %d",
                XDevman_PdevicePowerCtrl[device].powerStateStartTime);
        }
    }
    /* request FS to change disk power state */
    if (XDevman_PdevicePowerCtrl[device].nextFsPowerState != E_XTV_POWER_STATE_TRANSITION) /* we have an FS power state request */
    {
        /* NOTE: if the XTVFS is currently in the middle of a state request we must not send a new request until the current one completes */
        if (! XDevman_PdevicePowerCtrl[device].inPowerStateTransition)
        {
            XDevman_PdevicePowerCtrl[device].inPowerStateTransition = XTRUE; /* set the transition flag before XTVFS request - to prevent a race condition with the FS notify callback */

            /* clear the timer if it was set - we are changing the state now and it will be checked again after the transition completes,
            so no need to have a timer to check it again*/
            XDEVMAN_SetTimer(device, 0);

            /* call XTVFS to change disk power state */
            fsStat = XTVFS_SetPowerState((char*)XDevman_PdevicePowerCtrl[device].fsDriveName, XDevman_PdevicePowerCtrl[device].nextFsPowerState);
            /*if we have problem turning to power on we have to try and change the STB to work as a digibox*/
            if( (fsStat != XTVFS_SUCCEED)
            &&((XDevman_PdevicePowerCtrl[device].nextFsPowerState == XDevman_PdevicePowerCtrl[device].fsPowerOnState)
            ||(XDevman_PdevicePowerCtrl[device].nextFsPowerState == E_XTV_POWER_STATE_ON)) )
            {
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
                return XSTATUS_OK;
#else
                XDEBUG_ERROR_1(0u, "XTVFS_SetPowerState to ON failed, fsStat= 0x%x\n", fsStat);
                XDEBUG_ERROR_0(0u, "Warm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\n");

                XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec()*10);
                X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);
                XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");

                XMW_WarmBoot();
#endif /* XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT */
            }

            if (fsStat != XTVFS_SUCCEED)
            {
                XDevman_PdevicePowerCtrl[device].inPowerStateTransition = XFALSE;
                XDevman_PdevicePowerCtrl[device].powerState = E_XDEVMAN_POWER_STATE_INT_UNDEF;
                XDevman_PdevicePowerCtrl[device].powerStateStartTime = X_NDS_OS_Get_Time_In_Ticks();
                XDEBUG_ERROR_1(0u, "XTVFS_SetPowerState failed, fsStat= 0x%x\n", fsStat);
                return XDEVMAN_ERR_INVALID_PARAM; /* error state */
            }
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
            if ( XDevman_PdevicePowerCtrl[device].nextFsPowerState != E_XTV_POWER_STATE_ON )
            {
                XSTATUS retStat = XSTATUS_OK;
                retStat = TDATE_GetCurrent(&XDevman_PdevicePowerCtrl[device].last_dsd_UTC_time);
                if ( retStat != XSTATUS_OK )
                {
                    XDEBUG_ERROR_0(0u,"Conversion to Gregoraian failed\n");
                }
            }
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/
        }
    }
    else if( isStartTesting )
    {

#ifdef XTVSER_FEATURE_DISK_SHORT_TEST
    if(TDATE_GetCurrent(&current_time) == XSTATUS_OK)
    {
        current_time.milli=0;
        time_interval = TDATE_DiffInSeconds(current_time,XDevman_PdevicePowerCtrl[device].last_time_dst_activated);
        /* time interval can be negative, so it cannot be casted to XULONG type */
        if(time_interval < (XLONG)XDevmanDSTInterval)
        {
             XDevman_PdevicePowerCtrl[device].powerState = E_XDEVMAN_POWER_STATE_INT_FINISH_TESTING/*E_XDEVMAN_POWER_STATE_INT_ON*/;
             status = XDEVMAN_AskForAcallToCheckDevicePower(device);
             XDEBUG_LOW_REPORT_1(0u, "The time for DST test is not arrived left_sec:%d\n", (XDevmanDSTInterval-time_interval));
             return X_OK;
        }
    }
    hddTestRes.Size = sizeof(XHddTest_ShortTestResult);

    /*start testing! - we can't enter here another time because the state already changed!*/
    fsStat = XTVFS_TestExecuteOnDisk(XDevman_PdevicePowerCtrl[device].fsDriveName,XHDDTEST_SHORT_DST_INTERRUPTIVE,0,&hddTestRes,XDEVMAN_FSTestCallback);


    if (fsStat != XTVFS_SUCCEED)/*TODO: check if we need to listen to a special error!*/
    {
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
        return XSTATUS_OK;
#else
        XDEBUG_ERROR_1(0u, "XTVFS_TestExecuteOnDisk failed!  fsStat= 0x%x \n",fsStat);
        XDevman_PdevicePowerCtrl[device].powerState = E_XDEVMAN_POWER_STATE_INT_FINISH_TESTING/*E_XDEVMAN_POWER_STATE_INT_ON*/;
        status = XDEVMAN_AskForAcallToCheckDevicePower(device);
#endif /*XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT*/
    }
#else
    XDevman_PdevicePowerCtrl[device].powerState = E_XDEVMAN_POWER_STATE_INT_FINISH_TESTING/*E_XDEVMAN_POWER_STATE_INT_ON*/;
    status = XDEVMAN_AskForAcallToCheckDevicePower(device);
#endif

    }
    else if( isAbortTesting )
    {
        /*Abort the DST check - we can't enter here another time because the state already changed!*/
        fsStat = XTVFS_TestAbortAsynch((char*)XDevman_PdevicePowerCtrl[device].fsDriveName,XHDDTEST_SHORT_DST_INTERRUPTIVE,&testAbortRes,XDEVMAN_FSTestAbortCallback);

        if (fsStat != XTVFS_SUCCEED)
        {
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
            return XSTATUS_OK;
#else
            XDEBUG_ERROR_2(0u, "XTVFS_TestAbortAsynch failed, result= 0x%x , fsStat= 0x%x \n", testAbortRes,fsStat);
            XDevman_PdevicePowerCtrl[device].powerState = E_XDEVMAN_POWER_STATE_INT_TESTING;
#endif /*XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT*/
        }
        else if( testAbortRes == XHDDTEST_ABORTED ) /*if we aborted synchronously - so no callback!*/
        {
                XDevman_PdevicePowerCtrl[device].bNotifyAllClients = XTRUE;

                XDevman_PdevicePowerCtrl[device].powerState = E_XDEVMAN_POWER_STATE_INT_ON;
                status = XDEVMAN_AskForAcallToCheckDevicePower(device);
        }
    }
    return X_OK;
}

#ifdef DEVICEMAN_CONFIG_EPG_TEST
/*---------------------------------------------------------------------------*/
PRVFUNC void XDEVMAN_Test_FS_PowerNotify(char * fsDriveName, XTV_POWER_STATE fsPowerState)
/*!<
  \Description:
  \Parameters:
      \- fsDriveName :
      \- fsPowerState :
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_Test_FS_PowerNotify)

	XDEBUG_LOW_REPORT_2(0u, "fsDriveName= %s, fsPowerState= %d\n",
		(fsDriveName == NULL) ? "(null)" : fsDriveName, fsPowerState);

	xdevman_TestTimer.milli = EPG_NOTIFY_DELAY_SEC * 1000;
	xdevman_TestTimer.repeat = XFALSE;
	xdevman_TestTimer.timer_proc = XDEVMAN_TestTimerProc;
	xdevman_TestTimer.userdata = (void *) fsPowerState;
	ALARM_SetREL(&xdevman_TestTimer);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_TestTimerProc(ALARM_REL *timer)
/*!<
  \Description: test timer alarm callback proc
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_TestTimerProc)

	DEVICEMAN_DEVICE device;

	XDEBUG_LOW_REPORT_1(0u, "userdata= 0x%x\n", timer->userdata);

	/*PATCH: call the original FS power notify function */
 	XDEVMAN_FS_PowerNotify("A:", (XTV_POWER_STATE) timer->userdata);

	return DEVICEMAN_OK;
}

#endif /*DEVICEMAN_CONFIG_EPG_TEST*/



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_ValidateDevicePowerCapability ( XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice )
{
   XDEBUG_DEFINE_FUNC(XDEVMAN_ValidateDevicePowerCapability)

	XSTATUS status = X_OK;
	XTVFSSTATUS fsStat = XTVFS_SUCCEED;
	XTV_POWER_STATE fsPowerState;
	XDEVMAN_LOGICAL_DEVICE_INFO logicalDeviceInfo= { 0 };
	XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
    XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice = 0;

	status = XDEVMAN_GetDeviceInfoInternal( hLDevice,&logicalDeviceInfo);

    if(XSTATUS_OK == status)
	{
		status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);
	}
    XERR_GO(XNULL != pPDevice);

    if(XSTATUS_OK == status)
	{
        hPDevice = pPDevice->hPDevice;
    }
	strcpy((char*)XDevman_PdevicePowerCtrl[hPDevice].fsDriveName,
			       (char*)logicalDeviceInfo.deviceSpec.diskInfo.driveLetter); /* assign disk drive name */
	fsStat = XTVFS_GetAvailablePowerStates ( (char*)XDevman_PdevicePowerCtrl[hPDevice].fsDriveName,
	                                         (int*)&XDevman_PdevicePowerCtrl[hPDevice].fsPowerStates );
	if ( fsStat != XTVFS_SUCCEED)
	{
		XDEBUG_ERROR_1(0u, "XTVFS_GetAvailablePowerStates failed, fsStat= 0x%x\n", fsStat);
		/* do not yet return DEVICEMAN_ERROR; - on XTVFS error in init, assume that the disk is OFF permanently and we will not request any power states */
		XDevman_PdevicePowerCtrl[hPDevice].fsPowerStates = E_XTV_POWER_STATE_OFF; /* assume that the only available power state is OFF */
		XDevman_PdevicePowerCtrl[hPDevice].fsPowerOffState = E_XTV_POWER_STATE_OFF;
		XDevman_PdevicePowerCtrl[hPDevice].fsPowerOnState = E_XTV_POWER_STATE_OFF; /* assume that the disk can not be turned ON */
	}
	else
	{
		/* decide which power state will be used as the "power off" state (choose the most "power saving" state) and which
		intermediate state will be used to turn on */
		if (XDevman_PdevicePowerCtrl[hPDevice].fsPowerStates & E_XTV_POWER_STATE_OFF)
		{
			XDevman_PdevicePowerCtrl[hPDevice].fsPowerOffState = E_XTV_POWER_STATE_OFF;
			XDevman_PdevicePowerCtrl[hPDevice].fsPowerOnState = E_XTV_POWER_STATE_ON /*STAND_BY*/; /* TBD: how do we turn on from total OFF state ? */
		}
		else if (XDevman_PdevicePowerCtrl[hPDevice].fsPowerStates & E_XTV_POWER_STATE_SLEEP)
		{
			XDevman_PdevicePowerCtrl[hPDevice].fsPowerOffState = E_XTV_POWER_STATE_SLEEP;
			XDevman_PdevicePowerCtrl[hPDevice].fsPowerOnState = E_XTV_POWER_STATE_STAND_BY; /* wake up from SLEEP is thru STANDBY */
		}
		else if (XDevman_PdevicePowerCtrl[hPDevice].fsPowerStates & E_XTV_POWER_STATE_STAND_BY)
		{
			XDevman_PdevicePowerCtrl[hPDevice].fsPowerOffState = E_XTV_POWER_STATE_STAND_BY;
			XDevman_PdevicePowerCtrl[hPDevice].fsPowerOnState = E_XTV_POWER_STATE_ON; /* wake up from STANDBY is directly to ON */
		}
		else if (XDevman_PdevicePowerCtrl[hPDevice].fsPowerStates & E_XTV_POWER_STATE_IDLE)
		{
			XDevman_PdevicePowerCtrl[hPDevice].fsPowerOffState = E_XTV_POWER_STATE_IDLE;
			XDevman_PdevicePowerCtrl[hPDevice].fsPowerOnState = E_XTV_POWER_STATE_ON; /* wake up from IDLE is directly to ON */
		}
		else
		{
			XDevman_PdevicePowerCtrl[hPDevice].fsPowerOffState = E_XTV_POWER_STATE_ON; /* disk does not support any kind of power off */
			XDevman_PdevicePowerCtrl[hPDevice].fsPowerOnState = E_XTV_POWER_STATE_ON;
		}
	}
	XDEBUG_LOW_REPORT_4(0u, "Disk %s power states= 0x%x, OFF state= 0x%x, ON state= 0x%x\n",
		XDevman_PdevicePowerCtrl[hPDevice].fsDriveName, XDevman_PdevicePowerCtrl[hPDevice].fsPowerStates, XDevman_PdevicePowerCtrl[hPDevice].fsPowerOffState, XDevman_PdevicePowerCtrl[hPDevice].fsPowerOnState);


	/* by default set disk power save mode to ON - to allow it to turn the power off after
	XDEVMAN_DISK_MIN_POWER_ON_TIME_SEC if no client will say that he needs it ON */
	XDevman_PdevicePowerCtrl[hPDevice].powerSaveMode = E_XDEVMAN_POWER_SAVE_MODE_ON;


	/* get disk current power state from file system */
	fsStat = XTVFS_GetPowerState((char*)XDevman_PdevicePowerCtrl[hPDevice].fsDriveName, & fsPowerState);
	if ( fsStat != XTVFS_SUCCEED)
	{
		XDEBUG_ERROR_1(0u, "XTVFS_GetPowerState failed, fsStat= 0x%x\n", fsStat);
		/* do not yet return DEVICEMAN_ERROR; - on XTVFS error in init, assume that the disk is OFF permanently and we will not request any power states */
		XDevman_PdevicePowerCtrl[hPDevice].powerState = E_XDEVMAN_POWER_STATE_INT_UNDEF; /* assume that the disk current power state is OFF */
	}
	else
	{
		XDevman_PdevicePowerCtrl[hPDevice].powerState =
					            XDEVMAN_FS_PowerStateToPowerState(hPDevice, fsPowerState);
	}
	XDevman_PdevicePowerCtrl[hPDevice].powerStateStartTime = X_NDS_OS_Get_Time_In_Ticks(); /* mark power state start time */
	XDevman_PdevicePowerCtrl[hPDevice].lastDeviceUsageTime = 0;

	/* set XTVFS disk power state notify function - last step in init so this callback is not called during init */
#ifdef DEVICEMAN_CONFIG_EPG_TEST /* use a test FS power notify function */
	if ( (fsStat = XTVFS_AttachPowerObserver(XDEVMAN_Test_FS_PowerNotify)) != XTVFS_SUCCEED)
#else
	if ( (fsStat = XTVFS_AttachPowerObserver(XDEVMAN_FS_PowerNotify)) != XTVFS_SUCCEED)
#endif
	{
		XDEBUG_LOW_REPORT_1(0u, "XTVFS_AttachPowerObserver failed, fsStat= 0x%x\n", fsStat);
		/* do not yet return DEVICEMAN_ERROR; - on XTVFS error in init, assume that the disk is OFF permanently and we will not request any power states */
		XDevman_PdevicePowerCtrl[hPDevice].fsPowerStates = E_XTV_POWER_STATE_OFF; /* assume that the only available power state is OFF */
		XDevman_PdevicePowerCtrl[hPDevice].fsPowerOffState = E_XTV_POWER_STATE_OFF;
		XDevman_PdevicePowerCtrl[hPDevice].fsPowerOnState = E_XTV_POWER_STATE_OFF; /* assume that the disk can not be turned ON */
	}
	XDEVMAN_LoadDSTTime(&(XDevman_PdevicePowerCtrl[hPDevice]));

    XDEBUG_EXIT_POINT;
	return status;
}
#endif /*XTVSER_CONFIG_PROJECT_MOR */

PRVFUNC XSTATUS XDEVMAN_StartDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
   XDEBUG_DEFINE_FUNC(XDEVMAN_StartDevice)

	XSTATUS status = X_OK;
	XDEVMAN_PHYSICAL_DEVICE* pDevice = XNULL;

	if(hPDevice == XDEVMAN_ILLEGAL_HANDLE)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	if(XDevman_Terminating == XFALSE)
	{
		XDEBUG_LOW_REPORT_1(0u, "started for physical device, handle = %d", hPDevice);

		pDevice = XDEVMAN_GetPhysicalDevice(hPDevice);

		if(pDevice == XNULL)
		{
			status = XDEVMAN_ERR_NOT_FOUND;
		}
		if(status == X_OK)
		{
			pDevice->isPermissionExpected = XFALSE;
			status = XDEVMAN_PHYSICAL_DEVICE_StartDevice(pDevice);
		}

		XDEBUG_ASSERT(status == X_OK);

		/* release the physiscal device in the case of errors at initialization stage*/
		if(status != X_OK)
		{
			status = XDEVMAN_StopDevice(pDevice, XTRUE);
		}
	}
	XDEBUG_HIGH_REPORT_1(0u, "finished with status %d", status);

	return status;
}

PRVFUNC XSTATUS XDEVMAN_StopDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice,
								   XBOOL bExtracted)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_StopDevice)
	XSTATUS status = X_OK;
	XMSG msg;

	if(pPDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	status = XDEVMAN_PHYSICAL_DEVICE_StopDevice(pPDevice, bExtracted);

	if(status != X_OK)
	{
		status = XDEVMAN_PHYSICAL_DEVICE_TermDevice(pPDevice);

		if(status != X_OK)
		{
			/* if state machine termination did not succeed (it can to not exist yet),
			we want to release resources here*/
			msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
  			msg.type = E_XDEVMAN_MESSAGE_DEVICE_TERMINATED;
			msg.info.l[0]=(XLONG)pPDevice->hPDevice;
			status = XDEVMAN_SendMessage(&msg);
		}
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

PRVFUNC XSTATUS XDEVMAN_TermDevice(XDEVMAN_PHYSICAL_DEVICE* pPDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_TermDevice)
	XSTATUS status = X_OK;
	XMSG msg;

	if(pPDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	status = XDEVMAN_PHYSICAL_DEVICE_TermDevice(pPDevice);

	if(status != X_OK)
	{
		/* if state machine termination did not succeed (it can to not exist yet),
		we want to release resources here*/
		msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
		msg.type = E_XDEVMAN_MESSAGE_DEVICE_TERMINATED;
		msg.info.l[0]=(XLONG)pPDevice->hPDevice;
		status = XDEVMAN_SendMessage(&msg);
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

PRVFUNC XSTATUS XDEVMAN_ReleaseDevice(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_ReleaseDevice)
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	int i = 0;
	XMSG msg;
	XNOTIFY_PAYLOAD payload;
	XULONG nNotificationID = XDEVMAN_ILLEGAL_HANDLE;

	if(hPDevice == XDEVMAN_ILLEGAL_HANDLE)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	for(i=0; (i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES) && (status == X_OK); i++)
	{
		if(XDevman_PDevices[i] != XNULL)
		{
			if(XDevman_PDevices[i]->hPDevice == hPDevice)
			{
				XDevman_PDevices[i] = XNULL;
			}
		}
	}

	if(status == X_OK)
	{
		status = XDEV_FACTORY_ReleasePhysicalDevice(hPDevice);
	}

	if(status == X_OK)
	{
		payload.result.unsigned_short_val[0] = E_XDEVMAN_DISCONNECTION_MODE_SAFE;
		payload.result.unsigned_short_val[1] = E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DISCONNECTED;

		status = XDEVMAN_NOTIFICATION_QUEUE_Push(E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY,
			XCLIENT_ILLEGAL_ID, hPDevice,payload.result, &nNotificationID);
	}

	if(status == X_OK)
	{
		msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
		msg.type = E_XDEVMAN_MESSAGE_SEND_NOTIFICATION;
		msg.info.l[0] = nNotificationID;
		status = XDEVMAN_SendMessage(&msg);
	}

	if(status == X_OK)
	{
		msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
  		msg.type = E_XDEVMAN_MESSAGE_CHECK_QUEUE;
		status = XDEVMAN_SendMessage(&msg);
	}

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

PRVFUNC XSTATUS XDEVMAN_FindUser(XCHAR* pcUserName, XDEVMAN_USER** ppUser)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_FindUser)
	int i = 0;

	if((pcUserName == XNULL) || (ppUser == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*ppUser = XNULL;

	for(i=0; i<XDEVMAN_MAX_USERS; i++)
	{
		if(strncmp((char*)(pcUserName),(char*)(XDevman_Users[i].pUserName),
			XDEVMAN_MAX_USER_NAME_LENGTH)==0)
		{
			*ppUser = &(XDevman_Users[i]);
			return X_OK;
		}
	}

	return XDEVMAN_ERR_NOT_FOUND;
}

PRVFUNC XSTATUS XDEVMAN_FindFreeUserEntry(XDEVMAN_USER** ppUser)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_FindFreeUserEntry)
	int i = 0;

	if(ppUser == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*ppUser = XNULL;

	for(i=0; i<XDEVMAN_MAX_USERS; i++)
	{
		if(XDevman_Users[i].hUser == XDEVMAN_ILLEGAL_HANDLE)
		{
			*ppUser = &(XDevman_Users[i]);
                        (*ppUser)->hUser =i;
			return X_OK;
		}
	}

	return XDEVMAN_ERR_NO_FREE_ENTRY;
}

PRVFUNC XSTATUS XDEVMAN_GetUserIndex(XDEVMAN_USER_HANDLE hDeviceUser,
									 XUSHORT *pnUserIndex)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetUserIndex)
	int i = 0;

	if((hDeviceUser == XDEVMAN_ILLEGAL_HANDLE) ||
		(pnUserIndex == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	for(i=0; i<XDEVMAN_MAX_USERS; i++)
	{
		if(XDevman_Users[i].hUser == hDeviceUser)
		{
			*pnUserIndex = i;
			return X_OK;
		}
	}

	return XDEVMAN_ERR_NOT_FOUND;
}


PUBFUNC XSTATUS XDEVMAN_GetLogicalDevice(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
										 XDEVMAN_PHYSICAL_DEVICE** ppPDevice,
										 XDEVMAN_LOGICAL_DEVICE** ppLDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_GetLogicalDevice)
	int i = 0;
	int j = 0;

	if((hLDevice == XDEVMAN_ILLEGAL_HANDLE) || (ppLDevice == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*ppPDevice = XNULL;
	*ppLDevice = XNULL;

	for(i = 0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++)
	{
		if(XDevman_PDevices[i] != XNULL)
		{
			for(j=0; j<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES; j++)
			{
				if(XDevman_PDevices[i]->pLogicalDevices[j].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
				{
					if(XDevman_PDevices[i]->pLogicalDevices[j].hLDevice == hLDevice)
					{
						*ppPDevice = XDevman_PDevices[i];
						*ppLDevice = &(XDevman_PDevices[i]->pLogicalDevices[j]);
						return X_OK;
					}
				}
			}
		}
	}

	return XDEVMAN_ERR_NOT_FOUND;
}

void XDEVMAN_PowerChangeNotify(XDEVMAN_PHYSICAL_DEVICE* pPDevice,
							   XUSHORT oldState,
							   XUSHORT newState,
							   XBOOL bSendToUsers)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_PowerChangeNotify)

	XMSG msg;
	int i = 0;
	XSTATUS status = X_OK;

	if((pPDevice != XNULL) && (pPDevice->hPDevice != XDEVMAN_ILLEGAL_HANDLE))
	{
		if(oldState != newState)
		{
			msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
			msg.type = E_XDEVMAN_MESSAGE_DEVICE_POWER_CHANGE;
			msg.info.l[0]=(XLONG)pPDevice->hPDevice;
			status = XDEVMAN_SendMessage(&msg);
			if(status != X_OK) XDEBUG_ASSERT(status==X_OK);
		}

		if(bSendToUsers == XTRUE)
		{
			for(i=0; i<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;i++)
			{
				if(pPDevice->pLogicalDevices[i].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
				{
					status = XDEVMAN_NotifyUsers(&(pPDevice->pLogicalDevices[i]),
						oldState, newState, XDEVMAN_STATE_TYPE_POWER);
					XDEBUG_ASSERT(status==X_OK);

				}
			}
		}
	}
}

void XDEVMAN_StateChangeNotify(XDEVMAN_LOGICAL_DEVICE* pLDevice,
							   XUSHORT oldState,
							   XUSHORT newState,
							   XBOOL bSendToUsers)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_StateChangeNotify)

	XMSG msg;
	XSTATUS status = X_OK;

	if(pLDevice == XNULL)
	{
		XDEBUG_ASSERT_ZERO("Null pointer is given to the function!");
	}
	else
	{
		if ((pLDevice->deviceType<=E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF) ||
			(pLDevice->deviceType>=E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST))
		{
			XDEBUG_ASSERT_ZERO("Invaild device type is received");
		}
		else
		{
			XDEBUG_HIGH_REPORT_3(0u, "Activation state has changed for device %d, from %d state to %d state",
				pLDevice->hLDevice, oldState, newState);

			if((pLDevice->nLastErrorStatus != X_OK) && (pLDevice->bErrorReported == XFALSE))
			{
				status = XDEVMAN_NotifyError(pLDevice);

				pLDevice->bErrorReported = XTRUE;
			}
			else
			{
			/* activation state cannot be requested by a user,
			so notify only if state value changes (Besides unplug and format....)*/
				if((status == X_OK) && (bSendToUsers == XTRUE))
			{
				status = XDEVMAN_NotifyUsers(pLDevice, oldState, newState,XDEVMAN_STATE_TYPE_ACTIVATION);
				if(status != X_OK) XDEBUG_ASSERT(status==X_OK);
			}
			/* if requires initialize a device specific activity on change add here */
			msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
			msg.type = E_XDEVMAN_MESSAGE_DEVICE_ACTIVATION_STATE_CHANGE;
			msg.info.l[0]=(XLONG)pLDevice->hLDevice;
			status = XDEVMAN_SendMessage(&msg);
			XDEBUG_ASSERT(status == X_OK);
			}
		}
	}
}

void XDEVMAN_NeedChangeNotify(XDEVMAN_LOGICAL_DEVICE* pLDevice,
							  XUSHORT oldState,
							  XUSHORT newState)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_NeedChangeNotify)

	XMSG msg;
	XSTATUS status = X_OK;

	if(pLDevice == XNULL)
	{
		XDEBUG_ASSERT_ZERO("Null pointer is given to the function!");
	}
	else
	{
		msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
		msg.type = E_XDEVMAN_MESSAGE_DEVICE_NEED_CHANGE;
		msg.info.l[0]=(XLONG)pLDevice->hLDevice;
		status = XDEVMAN_SendMessage(&msg);
		if(status != X_OK) XDEBUG_ASSERT(status == X_OK);
	}
}

PRVFUNC XSTATUS XDEVMAN_NotifyError(XDEVMAN_LOGICAL_DEVICE* pLDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_NotifyError)

	XSTATUS status = X_OK;
	int i = 0;
	XBOOL bNotifyRequired = XFALSE;
	XNOTIFY_PAYLOAD msg;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	if(pLDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	for(i=0; i<XDEVMAN_MAX_USERS; i++)
	{
		if((XDevman_Users[i].hUser != XDEVMAN_ILLEGAL_HANDLE) &&
			(XDevman_Users[i].NotifyDeviceTypes[pLDevice->deviceType]==XTRUE))
		{
			if(XDevman_Users[i].notifyFunc == XNULL)
			{
				bNotifyRequired = XTRUE;
			}
			else
			{
				XDevman_Users[i].notifyFunc(pLDevice->hLDevice, XDEVMAN_STATE_TYPE_ERROR,
					0, 0, XDevman_Users[i].nData);
			}
		}
	}

	if(bNotifyRequired)
	{
		msg.result.unsigned_short_val[0] = 1;
		msg.result.unsigned_short_val[1] = E_XDEVMAN_ACTIVITY_TYPE_DEVICE_ERROR_OCCURED;
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		status = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID,XCLIENT_ILLEGAL_ID,E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY,
			pLDevice->hLDevice, msg.result.unsigned_val, &notify_filter_data);
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}


PRVFUNC XSTATUS XDEVMAN_NotifyUsers(XDEVMAN_LOGICAL_DEVICE* pLDevice,
									XUSHORT oldState,
									XUSHORT newState,
									XDEVMAN_STATE_TYPE stateType)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_NotifyUsers)

	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	int i = 0;
	XBOOL bNotifyRequired = XFALSE;
	XNOTIFY_PAYLOAD payload;
	XUSHORT notifyType = 0;
	XMSG msg;
	XULONG nNotificationID = XDEVMAN_ILLEGAL_HANDLE;

	if((pLDevice == XNULL)||(stateType <= XDEVMAN_STATE_TYPE_UNDEF)||
		(stateType >= XDEVMAN_STATE_TYPE_LAST))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	for(i=0; i<XDEVMAN_MAX_USERS; i++)
	{
		if((XDevman_Users[i].hUser != XDEVMAN_ILLEGAL_HANDLE) &&
			(XDevman_Users[i].NotifyDeviceTypes[pLDevice->deviceType]==XTRUE) &&
			((oldState != newState) || (pLDevice->bNeedChangeRequested[i] == XTRUE)))
		{
			if(XDevman_Users[i].notifyFunc == XNULL)
			{
				bNotifyRequired = XTRUE;
			}
			else
			{
				/* native clients will receive notifications only if real state change occured */
				if(oldState != newState)
				{
					XDevman_Users[i].notifyFunc(pLDevice->hLDevice,
						stateType, oldState, newState, XDevman_Users[i].nData);
				}
			}
		}
	}

	if((bNotifyRequired) || (stateType == XDEVMAN_STATE_TYPE_ACTIVATION))
	{
		payload.result.unsigned_short_val[0] = oldState;
		payload.result.unsigned_short_val[1] = newState;
		switch(stateType)
		{
		case XDEVMAN_STATE_TYPE_POWER:
			notifyType = E_XDEVMAN_NOTIFY_POWER_STATE_CHANGED;
			break;
		case XDEVMAN_STATE_TYPE_ACTIVATION:
			notifyType = E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED;
			if ( (newState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) &&\
				 (pLDevice->logDevFsType == XDEVMAN_FILE_SYSTEM_TYPE_XTVFS))
			{
				XDEVMAN_ValidateDevicePowerCapability( pLDevice->hLDevice );
			}
			break;
		case XDEVMAN_STATE_TYPE_NEED:
			notifyType = E_XDEVMAN_NOTIFY_EXCLUSIVE_STATE_CHANGED;
			break;
		default:
			XDEBUG_ASSERT_ZERO("Unexpected state type received!");
			status = XDEVMAN_ERR_NOT_SUPPORTED;
		}

		if(status == X_OK)
		{
			status = XDEVMAN_NOTIFICATION_QUEUE_Push(notifyType, XCLIENT_ILLEGAL_ID,
				pLDevice->hLDevice,payload.result, &nNotificationID);

			if(status == X_OK)
			{
				msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
				msg.type = E_XDEVMAN_MESSAGE_SEND_NOTIFICATION;
				msg.info.l[0] = nNotificationID;
				status = XDEVMAN_SendMessage(&msg);
			}
		}
	}

	/* Clear notification flags if required*/
	if(status == X_OK)
	{
		XDEVMAN_Lock(&lock_status, &status);

		for(i=0; i<XDEVMAN_MAX_USERS; i++)
		{
			pLDevice->bNeedChangeRequested[i] = XFALSE;
		}

		XDEVMAN_Unlock(&lock_status);
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

PRVFUNC XSTATUS XDEVMAN_OnPowerStateChange(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice,
										   XDEVMAN_STATE_TYPE state)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_OnPowerStateChange)
	XSTATUS status = X_OK;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if(hPDevice==XDEVMAN_ILLEGAL_HANDLE)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		pPDevice = XDEVMAN_GetPhysicalDevice(hPDevice);
	}

	if(status == X_OK)
	{
		status = XDEVMAN_PHYSICAL_DEVICE_CheckDevice(pPDevice, state);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

PRVFUNC XSTATUS XDEVMAN_OnStateChange(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
									  XDEVMAN_STATE_TYPE state)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_OnStateChange)
	XSTATUS status = X_OK;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
	XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if(hLDevice==XDEVMAN_ILLEGAL_HANDLE)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	XDEVMAN_Lock(&lock_status, &status);

	if(status == X_OK)
	{
		status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);
	}

	if(status == X_OK)
	{
		status = XDEVMAN_PHYSICAL_DEVICE_CheckDevice(pPDevice, state);
	}

	if(status == X_OK)
	{
		status = XDEVMAN_LOGICAL_DEVICE_CheckDevice(pLDevice, state,
			pPDevice->powerState);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

XSTATUS XDEVMAN_RemoveUserForType(XUSHORT nUserIndex,
								  XDEVMAN_LOGICAL_DEVICE_TYPE deviceType)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_RemoveUserForType)
	XSTATUS status = X_OK;
	int i = 0;
	int j = 0;

	if((deviceType<=E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL) &&
		(deviceType>=E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++)
	{
		if(XDevman_PDevices[i] != XNULL)
		{
			for(j=0; j<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES; j++)
			{
				if(XDevman_PDevices[i]->pLogicalDevices[j].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
				{
					status = XDEVMAN_LOGICAL_DEVICE_SetDeviceNeed(&(XDevman_PDevices[i]->
						pLogicalDevices[j]), nUserIndex, XDEVMAN_DEVICE_NEED_UNDEF);

					XDEBUG_ASSERT(status == X_OK);
					/* In release version we still want to release other devices */
				}
			}
		}
	}

	/* do not check status here to remove user notify for device type in any case */
	XDevman_Users[nUserIndex].NotifyDeviceTypes[deviceType]=XFALSE;

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

PRVFUNC XSTATUS XDEVMAN_SendNotification(XULONG nNotificationID)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_SendNotification)
	XSTATUS status = X_OK;
	XNOTIFY_PAYLOAD payload = { 0 };
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;
	XCLIENT_ID nDestClient = XCLIENT_ILLEGAL_ID;

	status = XDEVMAN_NOTIFICATION_QUEUE_Pop(nNotificationID, &nDestClient, &payload);

	if(status == X_OK)
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		status = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID,
			nDestClient, (XUSHORT)(payload.reason), payload.identifier,
			payload.result.unsigned_val, &notify_filter_data);
	}
	else
	{
		XDEBUG_ERROR_1(0u,"Send notification request does not have corresponding notification payload, status = %d", status);
		status = X_OK;
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
PRVFUNC void XDEVMAN_DebugDisplay(void)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_DebugDisplay)
	int i = 0;
	int j = 0;
	int k = 0;

	for(i=0; i<XDEVMAN_MAX_USERS; i++)
	{
		if(XDevman_Users[i].hUser != XDEVMAN_ILLEGAL_HANDLE)
		{
			XDEBUG_LOW_REPORT_2(0u, "User name = %s, Handle = %d", XDevman_Users[i].pUserName, XDevman_Users[i].hUser);
		}
	}

	for(i=0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES; i++)
	{
		if(XDevman_PDevices[i] != XNULL)
		{
			XDEBUG_LOW_REPORT_5(0u, "Physical device: Handle = %d, Type = %d, Power state = %d, isPermissionExpected = %d, isPrepareDisconnection = %d",
				XDevman_PDevices[i]->hPDevice, XDevman_PDevices[i]->deviceType,
				XDevman_PDevices[i]->powerState, XDevman_PDevices[i]->isPermissionExpected,
				XDevman_PDevices[i]->isPrepareDisconnection);

			for(j=0; j<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES; j++)
			{
				if(XDevman_PDevices[i]->pLogicalDevices[j].hLDevice != XDEVMAN_ILLEGAL_HANDLE)
				{
					XDEBUG_LOW_REPORT_6(0u, "Logical device: Handle = %d, Type = %d, Stopped = %d, Capabilities = %d, \
						Last error = %d, bErrorReported = %d", XDevman_PDevices[i]->pLogicalDevices[j].hLDevice,
						XDevman_PDevices[i]->pLogicalDevices[j].deviceType, XDevman_PDevices[i]->pLogicalDevices[j].bStopped,
						XDevman_PDevices[i]->pLogicalDevices[j].nCapabilitiesFlags,
						XDevman_PDevices[i]->pLogicalDevices[j].nLastErrorStatus,
						XDevman_PDevices[i]->pLogicalDevices[j].bErrorReported);

					for(k=0; k<XDEVMAN_MAX_USERS; k++)
					{
						if(XDevman_Users[k].hUser != XDEVMAN_ILLEGAL_HANDLE)
						{
							XDEBUG_LOW_REPORT_3(0u, "User: %s, Device need = %d, Need change requested = %d",
								XDevman_Users[k].pUserName, XDevman_PDevices[i]->pLogicalDevices[j].pDeviceNeed[k],
								XDevman_PDevices[i]->pLogicalDevices[j].bNeedChangeRequested[k]);
						}

					}
				}
			}
		}
	}
}
#endif /*!XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
/*---------------------------------------------------------------------------*/
/*--------------------- XDEVMAN_QUEUE class ---------------------------------*/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_QUEUE_Init(void)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_QUEUE_Init)
	int i = 0;
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEVMAN_Lock(&lock_status, &status);
	for(i=0; (i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES) && (status == X_OK); i++)
	{
		XDEVMAN_QUEUE_Devices[i]=XDEVMAN_ILLEGAL_HANDLE;
	}
	XDEVMAN_Unlock(&lock_status);

	return X_OK;
}

PRVFUNC XSTATUS XDEVMAN_QUEUE_Term(void)
{
	return X_OK;
}
/*Should be called from a locked section*/
PRVFUNC XSTATUS XDEVMAN_QUEUE_Push(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_QUEUE_Push)
	XSTATUS status = X_OK;
	int i = 0;
	int nEntry = XDEVMAN_ILLEGAL_ENTRY;
	XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType = E_XDEVMAN_PHYSICAL_DEVICE_TYPE_UNDEF;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if(hPDevice == XDEVMAN_ILLEGAL_HANDLE)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	for(i=0;(i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES) && (status == X_OK);i++)
	{
		if(XDEVMAN_QUEUE_Devices[i]==XDEVMAN_ILLEGAL_HANDLE)
		{
			nEntry = i;
			break;
		}
	}

	for(i = 0; i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES && status == X_OK && nEntry == XDEVMAN_ILLEGAL_ENTRY;i++)
	{
		if((XDEVMAN_QUEUE_Devices[i] == hPDevice) ||
			(XDEV_DISCOVERY_GetDeviceType(XDEVMAN_QUEUE_Devices[i], &deviceType) == XDEVMAN_ERR_NOT_FOUND))
		{
			nEntry = i;
		}
	}

	if((status == X_OK) && (nEntry == XDEVMAN_ILLEGAL_ENTRY))
	{
		/* if the handle itself do not exist already just do not push to queue*/
		if(XDEV_DISCOVERY_GetDeviceType(XDEVMAN_QUEUE_Devices[i], &deviceType) != XDEVMAN_ERR_NOT_FOUND)
		{
			status = XDEVMAN_ERR_NO_FREE_ENTRY;
		}
	}

	if((status == X_OK) && (nEntry != XDEVMAN_ILLEGAL_ENTRY))
	{
		XDEVMAN_QUEUE_Devices[nEntry] = hPDevice;
	}

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

/*Should be called from a locked section*/
PRVFUNC XSTATUS XDEVMAN_QUEUE_Pop(XDEVMAN_PHYSICAL_DEVICE_HANDLE *phPDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_QUEUE_Pop)
	XSTATUS status = X_OK;
	int i = 0;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if(phPDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	for(i=0; (i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES) && (status == X_OK);i++)
	{
		if(XDEVMAN_QUEUE_Devices[i] != XDEVMAN_ILLEGAL_HANDLE)
		{
			*phPDevice = XDEVMAN_QUEUE_Devices[i];
			XDEVMAN_QUEUE_Devices[i] = XDEVMAN_ILLEGAL_HANDLE;
			break;
		}
	}

	XDEVMAN_Unlock(&lock_status);

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}

	XDEBUG_ASSERT(status == X_OK);
	return status;
}

PRVFUNC XSTATUS XDEVMAN_QUEUE_Remove(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_QUEUE_Remove)
	int i = 0;
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if(hPDevice == XDEVMAN_ILLEGAL_HANDLE)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	for(i=0; (i<XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES) && (status == X_OK);i++)
	{
		if(XDEVMAN_QUEUE_Devices[i] == hPDevice)
		{
			XDEVMAN_QUEUE_Devices[i] = XDEVMAN_ILLEGAL_HANDLE;
		}
	}

	XDEVMAN_Unlock(&lock_status);

	return X_OK;
}

/*---------------------------------------------------------------------------*/
/*--------------------- XDEVMAN_NOTIFICATION_QUEUE class --------------------*/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_NOTIFICATION_QUEUE_Init(void)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_NOTIFICATION_QUEUE_Init)
	int i = 0;
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	XDEVMAN_Lock(&lock_status, &status);
	for(i=0; (i<XDEVMAN_TASK_MAX_MSGS_IN_QUEUE) && (status == X_OK); i++)
	{
		XDevman_Notifications[i].m_nNotificationID=XDEVMAN_ILLEGAL_HANDLE;
	}
	XDEVMAN_Unlock(&lock_status);

	return status;
}

PRVFUNC XSTATUS XDEVMAN_NOTIFICATION_QUEUE_Term(void)
{
	return X_OK;
}

PUBFUNC XSTATUS XDEVMAN_NOTIFICATION_QUEUE_Push(XULONG reason,
												XCLIENT_ID nClientID,
												XULONG identifier,
												NOTIFY_RESULT result,
												XULONG *pnNotificationID)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_NOTIFICATION_QUEUE_Push)
	int i = 0;
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if(pnNotificationID == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*pnNotificationID = XDEVMAN_ILLEGAL_HANDLE;

	XDEVMAN_Lock(&lock_status, &status);
	for(i=0; (i<XDEVMAN_TASK_MAX_MSGS_IN_QUEUE) && (status == X_OK); i++)
	{
		if(XDevman_Notifications[i].m_nNotificationID==XDEVMAN_ILLEGAL_HANDLE)
		{
			XDevman_Notifications[i].m_nNotificationID = XDevmanNextNotificationID++;
			XDevman_Notifications[i].m_nClientID = nClientID;
			XDevman_Notifications[i].m_Payload.identifier = identifier;
			XDevman_Notifications[i].m_Payload.reason= reason;
			XDevman_Notifications[i].m_Payload.result=result;
			*pnNotificationID = XDevman_Notifications[i].m_nNotificationID;
			if(XDevmanNextNotificationID == XDEVMAN_ILLEGAL_HANDLE)
			{
				XDevmanNextNotificationID = 0;
			}
			break;
		}
	}

	if(*pnNotificationID == XDEVMAN_ILLEGAL_HANDLE)
	{
		status = XDEVMAN_ERR_NO_FREE_ENTRY;
	}

	XDEVMAN_Unlock(&lock_status);
	return status;
}

PUBFUNC XSTATUS XDEVMAN_NOTIFICATION_QUEUE_Pop(XULONG nNotificationID,
											   XCLIENT_ID *pDestClientID,
											   XNOTIFY_PAYLOAD* pPayload)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_NOTIFICATION_QUEUE_Pop)
	int i = 0;
	XSTATUS status = X_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	if((pPayload == XNULL) || (pDestClientID == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	pPayload->identifier=XDEVMAN_ILLEGAL_HANDLE;
	*pDestClientID = XCLIENT_ILLEGAL_ID;

	for(i=0; (i<XDEVMAN_TASK_MAX_MSGS_IN_QUEUE) && (status == X_OK); i++)
	{
		if(XDevman_Notifications[i].m_nNotificationID==nNotificationID)
		{
			pPayload->identifier = XDevman_Notifications[i].m_Payload.identifier;
			pPayload->reason = XDevman_Notifications[i].m_Payload.reason;
			pPayload->result = XDevman_Notifications[i].m_Payload.result;
			*pDestClientID = XDevman_Notifications[i].m_nClientID;
			XDevman_Notifications[i].m_nNotificationID = XDEVMAN_ILLEGAL_HANDLE;
			break;
		}
	}

	if(pPayload->identifier==XDEVMAN_ILLEGAL_HANDLE)
	{
		status = XDEVMAN_ERR_NOT_FOUND;
	}

	XDEVMAN_Unlock(&lock_status);
	return status;
}


PUBFUNC void XDEVMAN_ManipulateClientNotification4DiskSuspend(XBOOL isIncrement)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_ManipulateClientNotification4DiskSuspend)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;

	/*Must be in a locked context*/
	XDEVMAN_Lock(&lock_status, &status);

	MANIPULATE(isIncrement,num_of_clients_notified_for_disk_suspend);
	if ( lock_status == XSTATUS_OK )
	{
		XDEVMAN_Unlock(&lock_status);
	}
	XDEBUG_HIGH_REPORT_1(0u,"num of clients_notified_for_disk_suspend=%d\n",
											num_of_clients_notified_for_disk_suspend );
}

PRVFUNC void XDEVMAN_SendDiskSuspendForClients(
						XDEVMAN_LOGICAL_DEVICE_HANDLE ldHandle,
						XDEVMAN_ACTIVITY_TYPE notifyType,
						XBOOL isForXtvClients )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_SendDiskSuspendForClients)
	XUSHORT userIndex;
	XDEVMAN_STATE_TYPE state;

	XDEBUG_HIGH_REPORT_1(0U,"isForXtvClients=%d\n",isForXtvClients );
	if (  ldHandle != XDEVMAN_ILLEGAL_HANDLE )
	{
		for(userIndex=0; userIndex<XDEVMAN_MAX_USERS; userIndex++)
		{
			if((XDevman_Users[userIndex].hUser != XDEVMAN_ILLEGAL_HANDLE) &&
				(XDevman_Users[userIndex].bIsXtvClient == isForXtvClients))
			{
				XDEBUG_HIGH_REPORT_2(0U,"notifyFunc for[%s]=0x%x\n",
											XDevman_Users[userIndex].pUserName,
											XDevman_Users[userIndex].notifyFunc );
				/* native clients will receive notifications only if real state change occured */
				if ( XNULL != XDevman_Users[userIndex].notifyFunc )
				{
					if ( isForXtvClients == XTRUE )
					{
						XDEVMAN_ManipulateClientNotification4DiskSuspend(XTRUE);
					}

					if ( notifyType == E_XDEVMAN_ACTIVITY_TYPE_DISK_SUSPENDED )
					{
						state = XDEVMAN_STATE_TYPE_DISK_SUSPEND;
					}
					else if (notifyType == E_XDEVMAN_ACTIVITY_TYPE_RELEASE_DISK)
					{
						state = XDEVMAN_STATE_TYPE_RELEASE_DISK;
					}

					XDevman_Users[userIndex].notifyFunc(
												ldHandle,
												state,
												0,
												notifyType,
												XDevman_Users[userIndex].nData);
				}
			}
		}
	}
}

PUBFUNC XSTATUS XDEVMAN_WaitForClientsToSuspendDeviceAccess (
											XDEVMAN_LOGICAL_DEVICE_HANDLE ldHandle,
											XDEVMAN_ACTIVITY_TYPE	activityType)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_WaitForClientsToSuspendDeviceAccess);
	num_of_clients_notified_for_disk_suspend = 0;

	XDEBUG_LOW_REPORT_0(0U,"\tNotifyClientsForDiskSuspend: Notifying disk suspend for Non-XTV callback clients\n");
	XDEVMAN_SendDiskSuspendForClients(ldHandle,activityType, XFALSE);

	while(num_of_clients_notified_for_disk_suspend > 0)
	{
		XDEBUG_LOW_REPORT_1(0U,"NotifyClientsForDiskSuspend: Waiting for clients. Pending clients count %d\n",
																num_of_clients_notified_for_disk_suspend);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}

	/*in above call itself the variable resets to 0. But for safety reason reset to 0*/
	num_of_clients_notified_for_disk_suspend = 0;

	XDEBUG_LOW_REPORT_0(0U,"\tNotifyClientsForDiskSuspend: Notifying disk suspend for XTV callback clients\n");
	XDEVMAN_SendDiskSuspendForClients(ldHandle,activityType, XTRUE);

	while(num_of_clients_notified_for_disk_suspend > 0)
	{
		XDEBUG_LOW_REPORT_1(0U,"NotifyClientsForDiskSuspend: Waiting for clients. Pending clients count %d\n",
																num_of_clients_notified_for_disk_suspend);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}

	XDEBUG_LOW_REPORT_0(0u,"NotifyClientsForDiskSuspend: Successfully stopped disk\n");

	return XSTATUS_OK;
}

PRVFUNC void XDEVMAN_ResetDevicePowerCtrl(XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice)
{
	XUSHORT counter;

	for (counter = 0; counter < XDEVMAN_MAX_USERS; counter++)
	{
		XDevman_PdevicePowerCtrl[hPDevice].clientPowerSave[counter] = XFALSE;
		XDevman_PdevicePowerCtrl[hPDevice].clientPowerNeed[counter] = XFALSE;
		XDevman_PdevicePowerCtrl[hPDevice].clientChangeRequested[counter] = XFALSE;
	}

	XDevman_PdevicePowerCtrl[hPDevice].isPowerControl = XTRUE; /* by default we do not control the device power */
	XDevman_PdevicePowerCtrl[hPDevice].powerSaveMode = E_XDEVMAN_POWER_SAVE_MODE_UNDEF;	/* device disconnected */
	XDevman_PdevicePowerCtrl[hPDevice].powerState = E_XDEVMAN_POWER_STATE_INT_UNDEF;	/* device disconnected */
	XDevman_PdevicePowerCtrl[hPDevice].powerStateStartTime = 0;
	XDevman_PdevicePowerCtrl[hPDevice].lastDeviceUsageTime = 0;
	XDevman_PdevicePowerCtrl[hPDevice].inPowerStateTransition = XFALSE;
	XDevman_PdevicePowerCtrl[hPDevice].timerIsSet = XFALSE;
	XDevman_PdevicePowerCtrl[hPDevice].last_time_dst_activated.time=XDEVMAN_ANSI_TIME_IN_THE_PAST;
	XDevman_PdevicePowerCtrl[hPDevice].last_time_dst_activated.milli=0;
	XDevman_PdevicePowerCtrl[hPDevice].testSucceeded = XFALSE;
	XDevman_PdevicePowerCtrl[hPDevice].bNotifyAllClients = XFALSE;
}



#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND

/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XDEVMAN_ImmDevicePowerOff(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice)
/*!<
  \Description: Power off device immediately without even checking clients power need.
  \Parameters:
  \- device : Physical device handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_ImmDevicePowerOff);
	XTVFSSTATUS fsStat;
	XSTATUS status = XSTATUS_OK;
	XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
	XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;

	status = XDEVMAN_GetLogicalDevice(hLDevice, &pPDevice, &pLDevice);

	if(status == X_OK)
	{

		XDEBUG_LOW_REPORT_1(0U,"Power off called for handle %d",pPDevice->hPDevice);

		XDevmanImmDiskPowerOff = XTRUE;
		fsStat = XTVFS_SetPowerState((char*)XDevman_PdevicePowerCtrl[pPDevice->hPDevice].fsDriveName, XDevman_PdevicePowerCtrl[pPDevice->hPDevice].fsPowerOffState);

		if(fsStat != XTVFS_SUCCEED)
		{
			XDEBUG_ERROR_1(0u, "XTVFS_SetPowerState to OFF failed, fsStat= 0x%x\n", fsStat);
			XDEBUG_ASSERT_ZERO("XTVFS_SetPowerState failed!!!");

			XDEBUG_ERROR_0(0u, "Warm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\n");
			XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec()*10);
			X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);
			XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");

			XMW_WarmBoot();
		}
	}

	return status;
}

#endif

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
PUBFUNC XSTATUS XDEVMAN_RetrieveLastDiskSpinDownTime( XULONG device, void* last_DSD_time )
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_RetrieveLastDiskSpinDownTime);
    XSTATUS status = DEVICEMAN_ERROR;

    if ( last_DSD_time != XNULL )
    {
        XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
        XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
        XDEVMAN_PHYSICAL_DEVICE_INFO phDeviceInfo = {0};
        XDEVMAN_LOGICAL_DEVICE_INFO logDeviceInfo = {0};
        XUSHORT logicalDevIndex = 0;

        status = DEVICEMAN_WaitPowerState(device,E_DEVICEMAN_POWER_STATE_ON);
        XERR_GO(status == XSTATUS_OK);

        status = DEVICEMAN_GetPVRCapableDevInfo(&phDeviceInfo, &logDeviceInfo, &logicalDevIndex);
        XERR_GO(status == XSTATUS_OK);

        status = XDEVMAN_GetLogicalDevice(phDeviceInfo.phLDevices[logicalDevIndex], &pPDevice, &pLDevice);
        XERR_GO(status == X_OK);

        if ((XDevman_PdevicePowerCtrl[pPDevice->hPDevice].isPowerControl == XTRUE) &&
            (XDevman_PdevicePowerCtrl[pPDevice->hPDevice].powerState != E_XDEVMAN_POWER_STATE_INT_UNDEF))
        {
            XDEBUG_LOW_REPORT_1(0U,"Last HDD DSD Time in UTC = %d\n",
                                                            XDevman_PdevicePowerCtrl[pPDevice->hPDevice].last_dsd_UTC_time.time);
            memcpy (last_DSD_time,&XDevman_PdevicePowerCtrl[pPDevice->hPDevice].last_dsd_UTC_time,sizeof(XTIME));
            status = DEVICEMAN_OK;
        }
    }

     XDEBUG_EXIT_POINT;
    return status;
}
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/

