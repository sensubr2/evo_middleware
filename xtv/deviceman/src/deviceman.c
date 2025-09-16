/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: DeviceMan.c $    $Revision: 18 $
  VSS last change:    $Author: Dkharito $    $Date: 6/03/04 6:20p $    $Modtime: 6/03/04 6:19p $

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
#include "xporting.h"
#include "powerstate.h"
#include "xtvfsapi.h"

#include "tdate.h" /* for alarm.h */
#include "alarm.h"

#include "deviceman.h"
#include "deviceman_task.h"
#include "xtvhdtests.h"
#include "mil_xtv_xdev_milestones.h"
#include "deviceman_version.h"
#include "xt_t048.h"
#include "xdevman_xtv.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE(__FILE__, XDEV)


/* for PC testing */
#ifdef DEVICEMAN_CONFIG_PC_TEST

/* redefine X_NDS_OS names since we do not have an X_NDS_OS lib compiled for the PC */
#define X_NDS_OS_CreateSemaphore		NDS_OS_CreateSemaphore
#define X_NDS_OS_RequestSemaphore		NDS_OS_RequestSemaphore
#define X_NDS_OS_ReleaseSemaphore		NDS_OS_ReleaseSemaphore
#define X_NDS_OS_Get_Time_In_Ticks		NDS_OS_Get_Time_In_Ticks
#define X_NDS_OS_Time_Tick_Per_Sec		NDS_OS_Time_Tick_Per_Sec
#define X_NDS_OS_Time_Delay		NDS_OS_Time_Delay
#endif /* DEVICEMAN_CONFIG_PC_TEST */

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
#define DEVICEMAN_LAST_HDD_FORMAT_FILE "A:\\hddfmt.dat"
#define XDEVMAN_ILLEGAL_FILE_HANDLE (0xFFFFFFFF)
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/

/* DEVICEMAN internal states*/
typedef enum DEVICEMAN_POWER_STATE_INT_
{
	E_DEVICEMAN_POWER_STATE_INT_UNDEF = 0,	/* device not connected or not initialized */

	E_DEVICEMAN_POWER_STATE_INT_ON,		/* device power is on - it can be accessed */
	E_DEVICEMAN_POWER_STATE_INT_OFF,		/* device power is off - it can NOT be accessed */
	E_DEVICEMAN_POWER_STATE_INT_TURNING_ON,		/* device power is turning on but its not on yet - it can NOT be accessed */
	E_DEVICEMAN_POWER_STATE_INT_TURNING_OFF,		/* device power is turning off - it can NOT be accessed */
    E_DEVICEMAN_POWER_STATE_INT_TESTING,		/* device testing is on */
    E_DEVICEMAN_POWER_STATE_INT_FINISH_TESTING,  /*the device testing is finished*/
    E_DEVICEMAN_POWER_STATE_INT_ABORT_TESTING,		/* The device testing is aborted */
    E_DEVICEMAN_POWER_STATE_INT_WAITING_TO_TURN_OFF,  /* Waiting for XDEVMAN_DISK_POWER_OFF_DELAY_TIME_MILLI_SEC after which disk will
                                                        be turned off. Will be used only when XTVSER_ENABLE_PRE_SPINDOWN_NOTIFICATION
                                                        is enabled */

	E_DEVICEMAN_POWER_STATE_INT_LAST /* enum last value */
} DEVICEMAN_POWER_STATE_INT;



/* DEVICEMAN message types (sent from external api)*/
typedef enum DEVICEMAN_MESSAGE_TYPE_
{
	E_DEVICEMAN_MESSAGE_TYPE_POWER_CHANGE_REQUESTED,
	E_DEVICEMAN_MESSAGE_TYPE_POWER_NOTIFY,
    E_DEVICEMAN_MESSAGE_TYPE_POWER_TESTING_FINISHED,
    E_DEVICEMAN_MESSAGE_TYPE_POWER_ABORT_TESTING
} DEVICEMAN_MESSAGE_TYPE;

/*****************************************************************************/
/* device manager client info */

typedef struct DEVICEMAN_CLIENT_INFO_
{
	int		isUsed;		/* flag to mark if this entry is used */
	char	clientName[16];		/* client name - for debug purposes */
	XLONG	notifyDevices;		/* devices on which the client receives notifications */
	DEVICEMAN_NOTIFY_CALLBACK	notifyFunc;		/* client notify function */
	void	* clientData;		/* client data for notify function */
    XCLIENT_ID m_nClientID;		/* Client id. XClient component uses the ID to route the notification */
	XBOOL   isXtvClient;
} DEVICEMAN_CLIENT_INFO;


#ifdef DEVICEMAN_CONFIG_DEBUG_ON
static char *deviceman_power_state_int[]={"E_DEVICEMAN_POWER_STATE_INT_UNDEF",  /* device not connected or not initialized */
                                        "E_DEVICEMAN_POWER_STATE_INT_ON",       /* device power is on - it can be accessed */
                                        "E_DEVICEMAN_POWER_STATE_INT_OFF",      /* device power is off - it can NOT be accessed */
                                        "E_DEVICEMAN_POWER_STATE_INT_TURNING_ON",       /* device power is turning on but its not on yet - it can NOT be accessed */
                                        "E_DEVICEMAN_POWER_STATE_INT_TURNING_OFF",      /* device power is turning off - it can NOT be accessed */
                                        "E_DEVICEMAN_POWER_STATE_INT_TESTING",          /* device testing is on */
                                        "E_DEVICEMAN_POWER_STATE_INT_FINISH_TESTING",   /*the device testing is finished*/
                                        "E_DEVICEMAN_POWER_STATE_INT_ABORT_TESTING",    /* The device testing is aborted */
                                        "E_DEVICEMAN_POWER_STATE_INT_WAITING_TO_TURN_OFF",      /* Waiting for XDEVMAN_DISK_POWER_OFF_DELAY_TIME_MILLI_SEC after which disk will
                                                                                                be turned off. Will be used only when XTVSER_ENABLE_PRE_SPINDOWN_NOTIFICATION
                                                                                                is enabled */
                                        "E_DEVICEMAN_POWER_STATE_INT_LAST"}; /* enum last value */


static char *deviceman_power_state[]={"E_DEVICEMAN_POWER_STATE_UNDEF",  /* device not connected or not initialized */
                                    "E_DEVICEMAN_POWER_STATE_ON",       /* device power is on - it can be accessed */
                                    "E_DEVICEMAN_POWER_STATE_OFF",      /* device power is off - it can NOT be accessed */
                                    "E_DEVICEMAN_POWER_STATE_TURNING_ON",       /* device power is turning on but its not on yet - it can NOT be accessed */
                                    "E_DEVICEMAN_POWER_STATE_TURNING_OFF",      /* device power is turning off - it can NOT be accessed */
                                    "E_DEVICEMAN_POWER_STATE_ABOUT_TO_TURN_OFF",  /* Waiting for XDEVMAN_DISK_POWER_OFF_DELAY_TIME_MILLI_SEC after which disk will
                                                                                    be turned off. Will be used only when XTVSER_ENABLE_PRE_SPINDOWN_NOTIFICATION
                                                                                    is enabled  */
                                    "E_DEVICEMAN_POWER_STATE_LAST"};
#endif /*DEVICEMAN_CONFIG_DEBUG_ON*/
/*****************************************************************************/
/* device manager device info */

typedef struct DEVICEMAN_DEVICE_INFO_
{
	/* the following fields are common for all devices power control */
	XBOOL	isPowerControl;		/* is the device power control active */

	XBOOL	clientPowerSave[DEVICEMAN_MAX_CLIENTS];		/* does each client need power saving in the device */
	XBOOL	clientPowerNeed[DEVICEMAN_MAX_CLIENTS];		/* does each client need power in the device */
	XBOOL	clientChangeRequested[DEVICEMAN_MAX_CLIENTS];		/* does each client need power in the device */

	DEVICEMAN_POWER_SAVE	powerSaveMode; /* current power-save mode */
    DEVICEMAN_POWER_STATE_INT powerState;		/* current power state */
	unsigned long	powerStateStartTime;		/* current power state start time - for various timeouts */
	unsigned long	lastDeviceUsageTime;		/* Last time when the device was used (power on requested)*/
	XBOOL	inPowerStateTransition;	/* flag, TRUE if the device is in power state transition - a state change was requested but not completed */

	ALARM_REL	timer;		/* alarm timer to change state */
	XBOOL	timerIsSet;		/* flag, TRUE if timer is set */
    XTIME last_time_dst_activated; /*the last time the dst was acivated*/
	XBOOL testSucceeded;

	/* the following fields are per device type - we could make it a union of structs. Dany K., 5/2003*/

	/* if the device is a disk : */
	char	fsDriveName[4];		/* XTVFS drive name */
	int		fsPowerStates;		/* supported XTVFS power states */
	XTV_POWER_STATE		fsPowerOffState;		/* name of the "power off" state - different disks support different states */
	XTV_POWER_STATE		fsPowerOnState;		/* name of the "power on" state - for transition to "on" thru another state */
	XTV_POWER_STATE		nextFsPowerState;		/* next FS power state to be requested - if the device is in transition between states */

	XBOOL bNotifyAllClients;
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
	XTIME last_dsd_UTC_time; /*the last time disk spin down happened */
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/
} DEVICEMAN_DEVICE_INFO;

#ifdef XTVSER_CONFIG_PROJECT_FOXTEL

#define XDEVMAN_ILLEGAL_FILE_HANDLE (0xFFFFFFFF)

typedef struct _DEVMAN_DESCRIPTOR_VERSION_1
{
	XULONG m_nLastDstTime;
}XDEVMAN_DESCRIPTOR_VERSION_1;

#endif

/*****************************************************************************/
/* various constants */

#define DISK_MIN_POWER_ON_TIME_SEC		(30) /* disk minimal required power on time (seconds) or 0 if none - to avoid frequent power offs */

#define WAIT_POWER_STATE_SLEEP_MILI		(300) /* sleep period for tasks that wait for a specific device power state (millisecs)
                                               * if this parameter is set to 0, then DEVICEMAN_WaitPowerState might enter an
                                               * INFINITE loop */

#define TIMER_CONTEXT_SWITCH_MILLI		(100) /* sleep period to switch to the timer task to do things in the timer task context */

#define DEVICEMAN_ANSI_TIME_IN_THE_PAST (1100000000) /*ansi time in seconds in the past (from 1/1/1970)*/

#define DEVICEMAN_NOTIFY_TYPE_XCLIENT 0
#define DEVICEMAN_NOTIFY_TYPE_CALLBACK 1

/* we expect the project team to provide us the Resolution time in seconds hence this code
example: PROJECT_DEFINES += XTVSER_CFG_DST_TEST_RESOLUTION_TIME=27*24*3600 (for 27 days)
*/
#ifdef XTVSER_FEATURE_DISK_SHORT_TEST
	#ifndef XTVSER_CFG_DST_TEST_RESOLUTION_TIME
		#error "Please define XTVSER_CFG_DST_TEST_RESOLUTION_TIME if you enable XTVSER_FEATURE_DISK_SHORT_TEST!!!"
	#else
		#define	DEVICEMAN_TIME_RESOLUTION_FOR_DST_TEST (XTVSER_CFG_DST_TEST_RESOLUTION_TIME)
	#endif
#endif


#ifdef DELAY_POWER_OFF
#define DEVICE_POWER_OFF_DELAY			(30) /* Power off delay for devices */
#else
#define DEVICE_POWER_OFF_DELAY			(0) /* No delay */
#endif

#define DEVICEMAN_DATA_FILE "XDEVMAN.DAT"

/*****************************************************************************/
/* macros to pack event notify data for event notify function */

#define PACK_NOTIFY_DATA_BYTE(b1, b2, b3, b4)		( ((b1) & 0xff) | (((b2) & 0xff) << 8) | (((b3) & 0xff) << 16) | (((b4) & 0xff) << 24) )
#define PACK_NOTIFY_DATA_SHORT(s1, s2)		( ((s1) & 0xffff) | (((s2) & 0xffff) << 16) )


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/* version string - initialized in xdevman_wrapper.c */
extern const char *XDEV_VersionString;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* device manager clients */
static DEVICEMAN_CLIENT_INFO	PClient[DEVICEMAN_MAX_CLIENTS];

static DEVICEMAN_NOTIFY_CALLBACK DefaultNotifyFunc; /* default notify callback */


/* device manager devices */
static DEVICEMAN_DEVICE_INFO	PDevice[E_DEVICEMAN_DEVICE_LAST];


static void * Sem; /* semaphore for thread-safe access */

static DEVICEMANTASK deviceman_task; /*the deviceman task is a singletone*/

/*#define DEVICEMAN_CONFIG_EPG_TEST*/
#ifdef DEVICEMAN_CONFIG_EPG_TEST
#define EPG_NOTIFY_DELAY_SEC	20	/* notify EPG with a delay */
ALARM_REL	TestTimer;
#endif

#ifdef XTVSER_ENABLE_PRE_SPINDOWN_NOTIFICATION
#define DEVICEMAN_DISK_POWER_OFF_DELAY_TIME_MILLI_SEC (10000) /* time delay after which disk will be turned off */
#endif

#ifdef XTVSER_FEATURE_DISK_SHORT_TEST
static XULONG XDevmanDSTInterval = DEVICEMAN_TIME_RESOLUTION_FOR_DST_TEST;
#endif

static XUSHORT num_of_clients_notified_for_disk_suspend = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS DEVICEMAN_RegisterClientInternal(_in_ XCHAR * clientName,
	_in_ XCLIENT_ID nClientID, _in_ XULONG notifyDevices,
	_in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc, _in_ void * clientData,
	_in_ XBOOL isXtvClient, _out_ DEVICEMAN_CLIENT_HANDLE * phClient);

PRVFUNC XSTATUS CheckDevicePower(DEVICEMAN_DEVICE device);

PRVFUNC XSTATUS CheckDiskPowerState(DEVICEMAN_DEVICE device, XBOOL isPowerSaving, XBOOL isPowerNeeded);

PRVFUNC void FS_PowerNotify(char * fsDriveName, XTV_POWER_STATE fsPowerState);

PRVFUNC DEVICEMAN_POWER_STATE_INT FS_PowerStateToPowerState(DEVICEMAN_DEVICE device, XTV_POWER_STATE fsPowerState);

PRVFUNC XSTATUS SetTimer(DEVICEMAN_DEVICE device, int relTime);

PRVFUNC XSTATUS TimerAlarmProc(ALARM_REL *timer);

PRVFUNC void NotifyClients(XLONG eventData1, XLONG eventData2);

void DEVICEMAN_FSTestCallback(char* drive_id, int test_id, void *outParams);

void DEVICEMAN_FSTestAbortCallback(char* 	drive_id,int	test_id,int  *abortResult);

PRVFUNC XSTATUS DEVICEMAN_AskForAcallToCheckDevicePower(_in_ DEVICEMAN_DEVICE device);

PRVFUNC DEVICEMAN_POWER_STATE DEVICEMAN_GetCurrentStateExternal(_in_ DEVICEMAN_POWER_STATE_INT state);

PRVFUNC XSTATUS DEVICEMAN_AskForAcallToNotifyClients(_in_ XLONG eventData1, _in_ XLONG eventData2);

PRVFUNC XSTATUS DEVICEMAN_HandleNotifyClients(_in_ XMSG* msg);

PRVFUNC DEVICEMAN_DEVICE DEVICEMAN_GetDevice(char* drive_id);

#ifdef DEVICEMAN_CONFIG_EPG_TEST
PRVFUNC void Test_FS_PowerNotify(char * fsDriveName, XTV_POWER_STATE fsPowerState);
PRVFUNC XSTATUS TestTimerProc(ALARM_REL *timer);
#endif

PRVFUNC void DEVICEMAN_LoadDSTTime(DEVICEMAN_DEVICE_INFO* pDeviceInfo);

PRVFUNC void DEVICEMAN_StoreDSTTime(DEVICEMAN_DEVICE_INFO* pDeviceInfo);

PUBFUNC void DEVICEMAN_DebugPrint(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

// External 37-API functions

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_RegisterClient(_in_ XCHAR * clientName,
										  XCLIENT_ID nClientID,
										  _in_ XULONG notifyDevices,
										  _out_ DEVICEMAN_CLIENT_HANDLE * phClient)
{
	XDEBUG_DEFINE_FUNC(XDEVICEMAN_RegisterClient)

	XSTATUS stat = X_OK;
	XULONG notifyDevicesInternal = 0;

	XDEBUG_EAPIENTER_3(0u,"Client name = %s, XClientID = %d, NotifyDevices = %ld",
		clientName, (unsigned int)nClientID, notifyDevices);

	if ((phClient == XNULL) || (notifyDevices >= E_DEVICEMAN_DEVICE_LAST))
	{
		XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		XDEBUG_ASSERT_ZERO("Invalid parameter is supplied!");
		return DEVICEMAN_ERROR;
	}

	if(notifyDevices == E_DEVICEMAN_DEVICE_ALL)
	{
		notifyDevicesInternal = F_DEVICEMAN_CLIENT_NOTIFY_ALL_DEVICES;
	}
	else
	{
		notifyDevicesInternal = F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(notifyDevices);
	}

	stat = DEVICEMAN_RegisterClientInternal(clientName, nClientID, notifyDevicesInternal,
		DEVICEMAN_NOTIFY_CALLBACK_NONE, NULL, XFALSE,phClient);

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Client handle = %ld", stat, *phClient);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient)
{
	XDEBUG_DEFINE_FUNC(XDEVICEMAN_UnregisterClient)

	XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_1(0u,"Deviceman client handle = %d", hClient);

	stat = DEVICEMAN_UnregisterClient(hClient);

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_SetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
											  _in_ DEVICEMAN_DEVICE device,
											  _in_ XBOOL isPowerNeeded)
{
	XDEBUG_DEFINE_FUNC(XDEVICEMAN_SetClientPowerNeed)

	XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_3(0u,"Deviceman client handle = %ld, Device = %d, Is power needed = %d",
		hClient, device, isPowerNeeded);

	stat = DEVICEMAN_SetClientPowerNeed(hClient, device, isPowerNeeded);

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_GetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
											  _in_ DEVICEMAN_DEVICE device,
											  _out_ XBOOL * pIsPowerNeeded)
{
	XDEBUG_DEFINE_FUNC(XDEVICEMAN_GetClientPowerNeed)

	XSTATUS stat = X_OK;

	XDEBUG_HIGH_REPORT_2(0u,"Deviceman client handle = %d, Device = %d", hClient, device);

	stat = DEVICEMAN_GetClientPowerNeed(hClient, device, pIsPowerNeeded);

	XDEBUG_HIGH_REPORT_2(0u, "Finished with status = %d, is power needed = %d", stat, *pIsPowerNeeded);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVICEMAN_GetPowerState(_in_ DEVICEMAN_DEVICE device,
										 _out_ DEVICEMAN_POWER_STATE * pPowerState)
{
	XDEBUG_DEFINE_FUNC(XDEVICEMAN_GetPowerState)

	XSTATUS stat = X_OK;

	XDEBUG_HIGH_REPORT_1(0u,"Device = %d", device);

	stat = DEVICEMAN_GetPowerState(device, pPowerState);

	XDEBUG_HIGH_REPORT_2(0u, "Finished with status = %d, power state = %d", stat, *pPowerState);

	return stat;
}

//Component- wide functions
/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_Init(void)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_Init)

    XSTATUS status = XSTATUS_ERROR;
	int c;
	DEVICEMAN_DEVICE d;
	XTVFSSTATUS fsStat = XTVFS_SUCCEED;
	XTV_POWER_STATE fsPowerState;

	XDEBUG_APIENTER_0(0u, "started");

	num_of_clients_notified_for_disk_suspend = 0;

#ifdef XTVSER_FEATURE_DISK_SHORT_TEST
	XDevmanDSTInterval = DEVICEMAN_TIME_RESOLUTION_FOR_DST_TEST;
#endif

	/* init clients list */
	for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
	{
		PClient[c].isUsed = 0;
		PClient[c].isXtvClient = XFALSE;
	}

	/* init devices list */
	for (d = E_DEVICEMAN_DEVICE_UNDEF;  d < E_DEVICEMAN_DEVICE_LAST; d++)
	{
		/* mark that no clients need power save on this device */
		for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
			PDevice[d].clientPowerSave[c] = XFALSE;

		/* mark that no clients need power on this device */
		for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
			PDevice[d].clientPowerNeed[c] = XFALSE;

		for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
			PDevice[d].clientChangeRequested[c] = XFALSE;

		PDevice[d].isPowerControl = XTRUE; /* by default we do not control the device power */
		PDevice[d].powerSaveMode = E_DEVICEMAN_POWER_SAVE_UNDEF;	/* device disconnected */
		PDevice[d].powerState = E_DEVICEMAN_POWER_STATE_INT_UNDEF;	/* device disconnected */
		PDevice[d].powerStateStartTime = 0;
		PDevice[d].lastDeviceUsageTime = 0;
		PDevice[d].inPowerStateTransition = XFALSE;
		PDevice[d].timerIsSet = XFALSE;
        PDevice[d].last_time_dst_activated.time=DEVICEMAN_ANSI_TIME_IN_THE_PAST;
        PDevice[d].last_time_dst_activated.milli=0;
		PDevice[d].testSucceeded = XFALSE;
		PDevice[d].bNotifyAllClients = XFALSE;
#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
		PDevice[d].last_dsd_UTC_time.time=0;
		PDevice[d].last_dsd_UTC_time.milli=0;
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/
	}

    /*NA@NDS added for SR5*/
    status = DEVICEMANTASK_Init(&deviceman_task);
    XDEBUG_ASSERT( status == XSTATUS_OK );
    if(status != XSTATUS_OK)
    {
        XDEBUG_ERROR_1(0u, "Failed to create the deviceman task! status= 0x%X\n", status);
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)status);
        return status;
    }
    /*End of adding*/

	XDEBUG_HIGH_REPORT_2(0u, "version= %s, maxClients= %d\n", XDEV_VersionString, DEVICEMAN_MAX_CLIENTS);

	/* create semaphores */
#ifndef SEM_DEBUG
	if (! ( X_NDS_OS_CreateSemaphore(& Sem, 0) == X_NDS_OS_STATUS_OK ))
#else
	if (! ( X_NDS_OS_CreateSemaphore(& Sem, 0, "DeviceMan") == X_NDS_OS_STATUS_OK ))
#endif
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	/* init specific devices : */
	/* init disk1 device info */
	d = E_DEVICEMAN_DEVICE_DISK1;

	strcpy(PDevice[d].fsDriveName, "A:\\"); /* assume disk drive name */
	fsStat = XTVFS_GetAvailablePowerStates(PDevice[d].fsDriveName, & PDevice[d].fsPowerStates);
	if ( fsStat != XTVFS_SUCCEED)
	{
		XDEBUG_ERROR_1(0u, "XTVFS_GetAvailablePowerStates failed, fsStat= 0x%x\n", fsStat);
		/* do not yet return DEVICEMAN_ERROR; - on XTVFS error in init, assume that the disk is OFF permanently and we will not request any power states */
		PDevice[d].fsPowerStates = E_XTV_POWER_STATE_OFF; /* assume that the only available power state is OFF */
		PDevice[d].fsPowerOffState = E_XTV_POWER_STATE_OFF;
		PDevice[d].fsPowerOnState = E_XTV_POWER_STATE_OFF; /* assume that the disk can not be turned ON */
	}
	else
	{
		/* decide which power state will be used as the "power off" state (choose the most "power saving" state) and which
		intermediate state will be used to turn on */
	if (PDevice[d].fsPowerStates & E_XTV_POWER_STATE_OFF)
	{
		PDevice[d].fsPowerOffState = E_XTV_POWER_STATE_OFF;
		PDevice[d].fsPowerOnState = E_XTV_POWER_STATE_ON/*E_XTV_POWER_STATE_STAND_BY*/; /* TBD: how do we turn on from total OFF state ? */
	}
	else if (PDevice[d].fsPowerStates &	E_XTV_POWER_STATE_SLEEP)
	{
		PDevice[d].fsPowerOffState = E_XTV_POWER_STATE_SLEEP;
		PDevice[d].fsPowerOnState = E_XTV_POWER_STATE_STAND_BY; /* wake up from SLEEP is thru STANDBY */
	}
	else if (PDevice[d].fsPowerStates &	E_XTV_POWER_STATE_STAND_BY)
	{
		PDevice[d].fsPowerOffState = E_XTV_POWER_STATE_STAND_BY;
		PDevice[d].fsPowerOnState = E_XTV_POWER_STATE_ON; /* wake up from STANDBY is directly to ON */
	}
	else if (PDevice[d].fsPowerStates & E_XTV_POWER_STATE_IDLE)
	{
		PDevice[d].fsPowerOffState = E_XTV_POWER_STATE_IDLE;
		PDevice[d].fsPowerOnState = E_XTV_POWER_STATE_ON; /* wake up from IDLE is directly to ON */
	}
	else
	{
			PDevice[d].fsPowerOffState = E_XTV_POWER_STATE_ON; /* disk does not support any kind of power off */
		PDevice[d].fsPowerOnState = E_XTV_POWER_STATE_ON;
	}
	}

	XDEBUG_LOW_REPORT_4(0u, "Disk %s power states= 0x%x, OFF state= %d, ON state= %d\n",
		PDevice[d].fsDriveName, PDevice[d].fsPowerStates, PDevice[d].fsPowerOffState, PDevice[d].fsPowerOnState);


	/* by default set disk power save mode to ON - to allow it to turn the power off after
	DISK_MIN_POWER_ON_TIME_SEC if no client will say that he needs it ON */
	PDevice[d].powerSaveMode = E_DEVICEMAN_POWER_SAVE_ON;


	/* get disk current power state from file system */
	fsStat = XTVFS_GetPowerState(PDevice[d].fsDriveName, & fsPowerState);
	if ( fsStat != XTVFS_SUCCEED)
	{
		XDEBUG_ERROR_1(0u, "XTVFS_GetPowerState failed, fsStat= 0x%x\n", fsStat);
		/* do not yet return DEVICEMAN_ERROR; - on XTVFS error in init, assume that the disk is OFF permanently and we will not request any power states */
		PDevice[d].powerState = E_DEVICEMAN_POWER_STATE_INT_UNDEF; /* assume that the disk current power state is OFF */
	}
	else
	{
	PDevice[d].powerState = FS_PowerStateToPowerState(d, fsPowerState);
	}
	PDevice[d].powerStateStartTime = X_NDS_OS_Get_Time_In_Ticks(); /* mark power state start time */
	PDevice[d].lastDeviceUsageTime = 0;

	/* set XTVFS disk power state notify function - last step in init so this callback is not called during init */

#ifdef DEVICEMAN_CONFIG_EPG_TEST /* use a test FS power notify function */
	if ( (fsStat = XTVFS_AttachPowerObserver(Test_FS_PowerNotify)) != XTVFS_SUCCEED)
#else
	if ( (fsStat = XTVFS_AttachPowerObserver(FS_PowerNotify)) != XTVFS_SUCCEED)
#endif
	{
		XDEBUG_HIGH_REPORT_1(0u, "XTVFS_AttachPowerObserver failed, fsStat= 0x%x\n", fsStat);
		/* do not yet return DEVICEMAN_ERROR; - on XTVFS error in init, assume that the disk is OFF permanently and we will not request any power states */
		PDevice[d].fsPowerStates = E_XTV_POWER_STATE_OFF; /* assume that the only available power state is OFF */
		PDevice[d].fsPowerOffState = E_XTV_POWER_STATE_OFF;
		PDevice[d].fsPowerOnState = E_XTV_POWER_STATE_OFF; /* assume that the disk can not be turned ON */
	}

	DEVICEMAN_LoadDSTTime(&(PDevice[d]));

	/* release semaphore at end of init to allow clients to access API */
	if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK ))
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	MIL_LOG_1(DEVICEMAN_OK, DEVICEMAN_INIT__STATUS_d, DEVICEMAN_OK);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_Shut(void)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_Shut)

	XDEBUG_APIENTER_0(0u, "started");

	/* free resources */

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetDefaultNotifyCallback(_in_ DEVICEMAN_NOTIFY_CALLBACK defaultNotifyFunc)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_SetDefaultNotifyCallback)

	XDEBUG_APIENTER_1(0u, "defaultNotifyFunc= 0x%x", defaultNotifyFunc);

	DefaultNotifyFunc = defaultNotifyFunc;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_RegisterClientInternal(_in_ XCHAR * clientName,
												 _in_ XCLIENT_ID nClientID,
												 _in_ XULONG notifyDevices,
												 _in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc,
												 _in_ void * clientData,
												 XBOOL isXtvClient,
												 _out_ DEVICEMAN_CLIENT_HANDLE * phClient)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_RegisterClientInternal)

	int c;
	DEVICEMAN_DEVICE d;
	DEVICEMAN_CLIENT_HANDLE hClient;
	char * clientName2;

	clientName2 = ((char *) clientName == NULL) ? "(NULL)" : (char *) clientName; /* protect agains NULL names */

	XDEBUG_LOW_REPORT_4(0u, "clientName= %s, notifyDevices= 0x%x, notifyFunc= 0x%x, client id = %d\n",
		clientName2, notifyDevices, notifyFunc, nClientID);

	/* check parameters range */
	/* MEANWHILE no parameters have a range */


	/* NOTE: A new client registeration does not cause devices to change their state - so
	CheckDevicePower() should not be called */

	*phClient = DEVICEMAN_CLIENT_HANDLE_INVALID;

	if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK ))	/* lock semaphore to make this thread-safe */
		return DEVICEMAN_ERROR;

	/* check if a client by this name already registered - if yes we assume it is recovering after crash and use same handle */
	hClient = DEVICEMAN_CLIENT_HANDLE_INVALID;
	for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
	{
		if (PClient[c].isUsed)
		{
			if (! strcmp(PClient[c].clientName, clientName2))
			{
				hClient = c;
				XDEBUG_WARNING_2(0u, "found registered clientName= %s, hClient= %d - reusing handle\n",
					clientName2, hClient);
				break;
			}
		}
	}

	if (hClient == DEVICEMAN_CLIENT_HANDLE_INVALID) /* no client by this name */
	{
		/* find a free client info structure */
		for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
		{
			if (! PClient[c].isUsed)
			{
				hClient = c;
				break;
			}
		}
	}

	if (hClient == DEVICEMAN_CLIENT_HANDLE_INVALID) /* no free space */
	{
		if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
			return DEVICEMAN_ERROR;
		return DEVICEMAN_ERROR;
	}

	/* init new client data */
	strncpy(PClient[hClient].clientName, (const char *) clientName2, sizeof(PClient[hClient].clientName) - 1);
	PClient[hClient].clientName[ sizeof(PClient[hClient].clientName) - 1 ] = '\0'; /* append a null char */
	PClient[hClient].notifyDevices = notifyDevices;
	PClient[hClient].notifyFunc = notifyFunc;
	PClient[hClient].clientData = clientData;
	PClient[hClient].m_nClientID = nClientID;
	PClient[hClient].isXtvClient = isXtvClient;


	/* TBD: assume that a new client does not need any devices power - he should ask for it explicitly */
	for (d = E_DEVICEMAN_DEVICE_UNDEF;  d < E_DEVICEMAN_DEVICE_LAST; d++)
	{

		/* NOTE: these values should be initialized so that they do NOT cause any change in the
		device state that is computed from the requirements of other clients until the client sets them explicitly -
		see how they are used in CheckDevicePower() */

		PDevice[d].clientPowerSave[hClient] = XTRUE;
		PDevice[d].clientPowerNeed[hClient] = XFALSE;
		PDevice[d].clientChangeRequested[hClient] = XTRUE;
	}

	PClient[hClient].isUsed = 1; /* last step - client added ok */

	if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
		return DEVICEMAN_ERROR;

	*phClient = hClient;

	MIL_LOG_3(DEVICEMAN_OK, DEVICEMAN_REGISTER_CLIENT__CLIENT_NAME_s_NOTIFY_DEVICES_x_CLIENT_HANDLE_x,
		clientName2, notifyDevices, hClient);

	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_RegisterClient(_in_ XCHAR * clientName,
										 _in_ XULONG notifyDevices,
										 _in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc,
										 _in_ void * clientData,
										 _out_ DEVICEMAN_CLIENT_HANDLE * phClient)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_RegisterClient)

	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_3(0u, "Client name = %s, Notify devices = 0x%x, notify callback = 0x%x",
		clientName, (unsigned int)notifyDevices, (unsigned int)notifyFunc);

	stat = DEVICEMAN_RegisterClientInternal(clientName, XCLIENT_ILLEGAL_ID, notifyDevices,
		notifyFunc, clientData, XFALSE,phClient);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_UnregisterClient)

	XULONG d = 0;

	XDEBUG_APIENTER_1(0u, "hClient= %d\n", hClient);

	/* check parameters range */
	if (hClient >= DEVICEMAN_MAX_CLIENTS)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (! PClient[hClient].isUsed)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	/* NOTE: no semaphore lock is necessary - this is an atomic operation */

	PClient[hClient].isUsed = 0;
	PClient[hClient].isXtvClient = XFALSE;

	/* check if the power state of devices needs to change because a client unregistered */
	for (d = E_DEVICEMAN_DEVICE_ALL + 1;  d < E_DEVICEMAN_DEVICE_LAST; d++)
		DEVICEMAN_AskForAcallToCheckDevicePower((DEVICEMAN_DEVICE)d);

	MIL_LOG_1(DEVICEMAN_OK, DEVICEMAN_UNREGISTER_CLIENT__CLIENT_HANDLE_x, hClient);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerSave(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL isPowerSaving)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_SetClientPowerSave)

	XULONG d;

	XDEBUG_APIENTER_3(0u, "hClient= %d, device= %d, isPowerSaving= %d\n",
		hClient, device, isPowerSaving);


	/* check parameters range */
	if (hClient >= DEVICEMAN_MAX_CLIENTS)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (! PClient[hClient].isUsed)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (device <= E_DEVICEMAN_DEVICE_UNDEF || device >= E_DEVICEMAN_DEVICE_LAST)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}


	if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* lock semaphore to make this thread-safe */
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	/* save the client request */
	PDevice[device].clientPowerSave[hClient] = isPowerSaving;
	PDevice[device].clientChangeRequested[hClient] = XTRUE;
	if (device == E_DEVICEMAN_DEVICE_ALL) /* all devices */
	{
		/* set all devices for this client */
		for (d = E_DEVICEMAN_DEVICE_ALL + 1;  d < E_DEVICEMAN_DEVICE_LAST; d++)
		{
			PDevice[d].clientPowerSave[hClient] = isPowerSaving;
			PDevice[d].clientChangeRequested[hClient] = XTRUE;
		}
	}

	/* set an alarm to switch to the timer task context - this should be inside semaphore */
	/* NOTE: if the alarm is already set it will be changed */
	DEVICEMAN_AskForAcallToCheckDevicePower(device);

	if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetClientPowerSave(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _out_ XBOOL * pIsPowerSaving)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetClientPowerSave)

	XDEBUG_APIENTER_2(0u, "hClient= %d, device= %d", hClient, device);

	/* check parameters range */
	if (hClient >= DEVICEMAN_MAX_CLIENTS)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (! PClient[hClient].isUsed)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (device >= E_DEVICEMAN_DEVICE_LAST)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	* pIsPowerSaving = PDevice[device].clientPowerSave[hClient];

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);
	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL isPowerNeeded)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_SetClientPowerNeed)

	XULONG d;

	XDEBUG_APIENTER_3(0u, "hClient= %ld, device= %d, isPowerNeeded= %d\n",
		hClient, device, isPowerNeeded);

	/* check parameters range */
	if (hClient >= DEVICEMAN_MAX_CLIENTS)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (! PClient[hClient].isUsed)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (device <= E_DEVICEMAN_DEVICE_UNDEF || device >= E_DEVICEMAN_DEVICE_LAST)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}


	if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* lock semaphore to make this thread-safe */
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	/* save the client request */
	PDevice[device].clientPowerNeed[hClient] = isPowerNeeded;
	PDevice[device].clientChangeRequested[hClient] = XTRUE;
	if (device == E_DEVICEMAN_DEVICE_ALL) /* all devices */
	{
		/* set all devices for this client */
		for (d = E_DEVICEMAN_DEVICE_ALL + 1;  d < E_DEVICEMAN_DEVICE_LAST; d++)
		{
			PDevice[d].clientPowerNeed[hClient] = isPowerNeeded;
			PDevice[d].clientChangeRequested[hClient] = XTRUE;
		}
	}

	/* set an alarm to switch to the timer task context - this should be inside semaphore */
	/* NOTE: if the alarm is already set it will be changed */
	DEVICEMAN_AskForAcallToCheckDevicePower(device);

	if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	MIL_LOG_3(DEVICEMAN_OK, DEVICEMAN_POWER_NEED_CHANGE__CLIENT_HANDLE_x_DEVICE_x_POWER_NEED_d,
		hClient, device, isPowerNeeded);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);
	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _out_ XBOOL * pIsPowerNeeded)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetClientPowerNeed)

	XDEBUG_HIGH_REPORT_2(0u,"Deviceman client handle = %d, Device = %d", hClient, device);

	/* check parameters range */
	if (hClient >= DEVICEMAN_MAX_CLIENTS)
	{
		XDEBUG_ERROR_1(0u, "hClient >= DEVICEMAN_MAX_CLIENTS, Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (! PClient[hClient].isUsed)
	{
		XDEBUG_ERROR_1(0u, "! PClient[hClient].isUsed, Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (device <= E_DEVICEMAN_DEVICE_UNDEF || device >= E_DEVICEMAN_DEVICE_LAST)
	{
		XDEBUG_ERROR_1(0u, "device <= E_DEVICEMAN_DEVICE_UNDEF || device >= E_DEVICEMAN_DEVICE_LAST, Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	* pIsPowerNeeded = PDevice[device].clientPowerNeed[hClient];

	XDEBUG_HIGH_REPORT_2(0u, "Finished with status = %d, is power needed = %d", DEVICEMAN_OK, *pIsPowerNeeded);
	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_IsOtherClientsNeedPower(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _out_ XBOOL * pIsLast )
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_IsClientTheOnlyNeededPower)
    int d;
	XULONG c = 0;
    XBOOL isPowerSaving = XTRUE;
	XBOOL isPowerNeeded = XFALSE;

	XDEBUG_APIENTER_2(0u, "hClient= %d, device= %d", hClient, device);

	/* check parameters range */
	if (hClient >= DEVICEMAN_MAX_CLIENTS)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (! PClient[hClient].isUsed)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (device <= E_DEVICEMAN_DEVICE_UNDEF || device >= E_DEVICEMAN_DEVICE_LAST)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

    for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
	{
		if ( (PClient[c].isUsed)&&(hClient != c) )
		{
			if (device == E_DEVICEMAN_DEVICE_ALL) /* all devices */
	        {
		        /* set all devices for this client */
		        for (d = E_DEVICEMAN_DEVICE_ALL + 1;  d < E_DEVICEMAN_DEVICE_LAST; d++)
		        {
                    if(PDevice[device].clientPowerSave[c] == XFALSE)
				    {
					    isPowerSaving = XFALSE;
				    }
				    if(PDevice[device].clientPowerNeed[c] == XTRUE)
				    {
					    isPowerNeeded = XTRUE;
				    }
		        }
	        }
            else
            {
                if(PDevice[device].clientPowerSave[c] == XFALSE)
				{
					isPowerSaving = XFALSE;
				}
				if(PDevice[device].clientPowerNeed[c] == XTRUE)
				{
					isPowerNeeded = XTRUE;
				}
            }
		}
	}

    if (isPowerSaving && ! isPowerNeeded)
        *pIsLast = XFALSE;
    else
        *pIsLast = XTRUE;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);

	return DEVICEMAN_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetPowerControl(_in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL isPowerControl)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_SetPowerControl)

	XULONG d;

	XDEBUG_APIENTER_2(0u, "device= %d, isPowerControl= %d\n",
		device, isPowerControl);

	/* check parameters range */
	if (device <= E_DEVICEMAN_DEVICE_UNDEF || device >= E_DEVICEMAN_DEVICE_LAST)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}


	if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* lock semaphore to make this thread-safe */
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	/* save the request */
	PDevice[device].isPowerControl = isPowerControl;
	if (device == E_DEVICEMAN_DEVICE_ALL) /* all devices */
	{
		/* set all devices */
		for (d = E_DEVICEMAN_DEVICE_ALL + 1;  d < E_DEVICEMAN_DEVICE_LAST; d++)
		{
			PDevice[d].isPowerControl = isPowerControl;
		}
	}

	/* set an alarm to switch to the timer task context - this should be inside semaphore */
	/* NOTE: if the alarm is already set it will be changed */
	PDevice[device].bNotifyAllClients = XTRUE;
	DEVICEMAN_AskForAcallToCheckDevicePower(device);


	if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);
	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerControl(_in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL * pIsPowerControl)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPowerControl)

	XDEBUG_APIENTER_1(0u, "device= %d",	device);

	/* check parameters range */
	if (device <= E_DEVICEMAN_DEVICE_UNDEF || device >= E_DEVICEMAN_DEVICE_LAST)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	*pIsPowerControl = PDevice[device].isPowerControl;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);
	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerSaveMode(_in_ DEVICEMAN_DEVICE device,
										_out_ DEVICEMAN_POWER_SAVE * pPowerSaveMode)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPowerSaveMode)

	XDEBUG_APIENTER_1(0u, "device= %d",	device);

	*pPowerSaveMode = E_DEVICEMAN_POWER_SAVE_UNDEF; /* init to illegal value */

	/* check parameters range */
	if (device <= E_DEVICEMAN_DEVICE_UNDEF || device >= E_DEVICEMAN_DEVICE_LAST)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	*pPowerSaveMode = PDevice[device].powerSaveMode;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);
	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerState(_in_ DEVICEMAN_DEVICE device,
										_out_ DEVICEMAN_POWER_STATE * pPowerState)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPowerState)

	XDEBUG_APIENTER_1(0u, "device= %d",	device);

	*pPowerState = E_DEVICEMAN_POWER_STATE_UNDEF; /* init to illegal value */

	/* check parameters range */
	if (device <= E_DEVICEMAN_DEVICE_UNDEF || device >= E_DEVICEMAN_DEVICE_LAST)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	*pPowerState = DEVICEMAN_GetCurrentStateExternal(PDevice[device].powerState);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);
	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_WaitPowerState(_in_ DEVICEMAN_DEVICE device,
										 _in_ DEVICEMAN_POWER_STATE powerState)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_WaitPowerState)

	unsigned long ticks = 0;
    unsigned long total_ticks = 0;
    unsigned long ticks_per_seconds = 0;

	XDEBUG_APIENTER_2(0u, "device= %d, wait powerState= %d\n", device, powerState);

    ticks_per_seconds = X_NDS_OS_Time_Tick_Per_Sec();

	ticks = WAIT_POWER_STATE_SLEEP_MILI * ticks_per_seconds / 1000; /* convert to ticks */
	if (WAIT_POWER_STATE_SLEEP_MILI != 0 && ticks == 0)
		ticks = 1; /* if the wait is not 0 but less then 1 tick then wait at least 1 tick */

	/* check parameters range */
	if (device <= E_DEVICEMAN_DEVICE_UNDEF || device >= E_DEVICEMAN_DEVICE_LAST)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}
	if (powerState <= E_DEVICEMAN_POWER_STATE_UNDEF || powerState >= E_DEVICEMAN_POWER_STATE_LAST)
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	/* check if we are somehow already in the required state */
	if (powerState == DEVICEMAN_GetCurrentStateExternal(PDevice[device].powerState))
	{
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);
		return DEVICEMAN_OK;
	}

	/* do not allow to wait for a power state that can not be reached */
	switch (powerState)
	{
	case E_DEVICEMAN_POWER_STATE_ON:
	case E_DEVICEMAN_POWER_STATE_TURNING_ON:
		if (PDevice[device].fsPowerOnState == E_XTV_POWER_STATE_OFF) /* we assumed that the device can not be turned ON */
		{
			XDEBUG_ERROR_2(0u, "device= %d, wait powerState= %s -can not be reached,power ON not supported\n", device, deviceman_power_state[powerState]);
			XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
			return DEVICEMAN_ERROR;
		}
		break;
	case E_DEVICEMAN_POWER_STATE_OFF:
	case E_DEVICEMAN_POWER_STATE_TURNING_OFF:
		if (PDevice[device].fsPowerOffState == E_XTV_POWER_STATE_ON) /* device does not support any kind of power off */
		{
			XDEBUG_ERROR_2(0u, "device= %d, wait powerState= %s -can not be reached,power OFF not supported\n", device, deviceman_power_state[powerState]);
			XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
			return DEVICEMAN_ERROR;
		}
		break;
	default:
		XDEBUG_ERROR_2(0u, "device= %d, wait powerState= %s - illegal power state ?\n", device, deviceman_power_state[powerState]);
		XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
		return DEVICEMAN_ERROR;
	}

	/* if the device is not in power control so it can not change states, and its current power state is not what we want to wait for */
	if (! PDevice[device].isPowerControl)
	{
		if ( powerState != DEVICEMAN_GetCurrentStateExternal(PDevice[device].powerState) )
		{
			XDEBUG_ERROR_4(0u, "device= %d, wait powerState= %s, current powerState= %s, internal state= %s - not in power control\n",
				device, deviceman_power_state[powerState], deviceman_power_state[DEVICEMAN_GetCurrentStateExternal(PDevice[device].powerState)],deviceman_power_state_int[PDevice[device].powerState]);
			XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
			return DEVICEMAN_ERROR;
		}
	}


	/* wait for the requested state */
	while (1)
	{
		if ( powerState == DEVICEMAN_GetCurrentStateExternal(PDevice[device].powerState) )
			break;

		/* TBD: an implementation that waits for semaphores from multiple tasks requires EITHER
		a semaphore per waiting task OR, in a much more complex mechanism with at least 3 semaphores
		to make sure that every waiting tasks checks every state change - so MEANWHILE the
		implementation is by polling - not efficient but simple */

		if (ticks != 0)
        {
			X_NDS_OS_Time_Delay(ticks);
            total_ticks += ticks;
            /* break out from the loop in case we are waiting for the device to power ON, for more
             * than a minute. Currently such a case was observed when the STB powers up without HDD */
            if ( (total_ticks/ticks_per_seconds) >= SEC_PER_MIN)
            {
				XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_ERROR);
                return (DEVICEMAN_ERROR);
            }
        }

	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", DEVICEMAN_OK);
	return DEVICEMAN_OK;
}


/*===========================================================================*/
PUBFUNC void DEVICEMAN_DebugPrint(void)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_DebugPrint)

	int c;
	DEVICEMAN_DEVICE d;

	XDEBUG_LOW_REPORT_2(0u, "Version= %s, maxClients= %d\n", XDEV_VersionString, DEVICEMAN_MAX_CLIENTS);

	/* print clients info */
	for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
	{
		if (PClient[c].isUsed)
		{
			XDEBUG_LOW_REPORT_4(0u, "client= %d, clientName= %s, notifyDevices= 0x%x, client id = %d\n",
				c, (PClient[c].clientName == NULL) ? "(NULL)" : PClient[c].clientName,
				PClient[c].notifyDevices, PClient[c].m_nClientID);
		}
	}

	/* print devices info */
	for (d = E_DEVICEMAN_DEVICE_DISK1;  d < E_DEVICEMAN_DEVICE_LAST; d++)
	{
		XDEBUG_LOW_REPORT_3(0u, "device= %d, powerState= %s, timerIsSet= %d\n",
			d, deviceman_power_state_int[PDevice[d].powerState], PDevice[d].timerIsSet);

		for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
			if (PClient[c].isUsed)
			{
				XDEBUG_LOW_REPORT_4(0u, "device= %d, client= %d, clientPowerSave= %d, clientPowerNeed= %d\n",
					d, c, PDevice[d].clientPowerSave[c], PDevice[d].clientPowerNeed[c]);
			}
	}
}

PUBFUNC XSTATUS XDEVMAN_SetDSTInterval(XULONG nDSTInterval)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_SetDSTInterval)

	XDEBUG_APIENTER_1(0u, "DST interval = %d", nDSTInterval);

#ifdef XTVSER_FEATURE_DISK_SHORT_TEST
	XDevmanDSTInterval = nDSTInterval;
#endif

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", X_OK);

	return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckDevicePower(DEVICEMAN_DEVICE device)
/*!<
  \Description: check if the device power save mode and power state need to change
  \Parameters:
      \- device :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckDevicePower)

	XSTATUS stat = DEVICEMAN_OK;
	int c;
	XBOOL isPowerSaving = XFALSE;
	XBOOL isPowerNeeded = XFALSE;
	DEVICEMAN_POWER_SAVE newSaveMode;
	DEVICEMAN_POWER_STATE_INT prevState;
	XLONG eventData1, eventData2; /* for clients notify function */

	XDEBUG_HIGH_REPORT_3(0u, "device= %d, inPowerControl= %d, inTransition= %d\n",
		device, PDevice[device].isPowerControl, PDevice[device].inPowerStateTransition);


	if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* lock semaphore to make this thread-safe */
		return DEVICEMAN_ERROR;


	/* do not check the power requests if the device is in some power transition - it
	will be checked anyway when the transition ends */
	/* NOTE: this should be inside the semaphore to prevent 2 tasks to see FALSE value and continue both */
	if (PDevice[device].inPowerStateTransition)
	{
		if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
			return DEVICEMAN_ERROR;
		return DEVICEMAN_OK;
	}

	/* NOTE: MEANWHILE power save mode change is by the same logic in all devices - but
		power state change is device-specific */

	/* remember old value for clients notifications */
	prevState = PDevice[device].powerState;

	/* do not check the power requests if the device is not in power control, but notify the clients in any case -
	maybe one of them is waiting for a notification, even when power control is off */
	if (PDevice[device].isPowerControl)
	{
		DEVICEMAN_DebugPrint();

		/* check the device power requirements from all clients */
		isPowerSaving = XTRUE;
		isPowerNeeded = XFALSE;
		for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
		{
			if (PClient[c].isUsed) /* this is a registered client */
			{
				if(PDevice[device].clientPowerSave[c] == XFALSE)
				{
					isPowerSaving = XFALSE;
				}
				if(PDevice[device].clientPowerNeed[c] == XTRUE)
				{
					isPowerNeeded = XTRUE;
				}
			}
		}
		/* check if the device POWER SAVE MODE should change */
		/* currenly this is common for all devices */
		newSaveMode = PDevice[device].powerSaveMode; /* assume no change */
		if (isPowerSaving)
		{
			newSaveMode = E_DEVICEMAN_POWER_SAVE_ON;
		}
		else
		{
			newSaveMode = E_DEVICEMAN_POWER_SAVE_OFF;
		}

		/* change the device power save mode if needed */
		if (newSaveMode != PDevice[device].powerSaveMode)
		{
			PDevice[device].powerSaveMode = newSaveMode;
		}


		/* check if the device POWER STATE should change */
		switch (device)
		{
		case E_DEVICEMAN_DEVICE_DISK1 :
			stat = CheckDiskPowerState(device, isPowerSaving, isPowerNeeded);
			break;

		/* TBD add other devices here

		case E_DEVICEMAN_DEVICE_TBD :
			stat = CheckTBDPowerState(device, isPowerSaving, isPowerNeeded);
			break;
		*/

		default :
			XDEBUG_ERROR_1(0u, "illegal device= %d\n", device);
			stat = DEVICEMAN_ERROR;
			break;
		}

	}

	if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
		return DEVICEMAN_ERROR;

	/* notify clients about state changes */
	/* NOTE: client notifications must be OUTSIDE SEMAPHORE in case some client calls
	the DeviceMan API from inside the callback function */

	eventData1 = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, device, 0, 0);
	eventData2 = PACK_NOTIFY_DATA_SHORT( DEVICEMAN_GetCurrentStateExternal(PDevice[device].powerState), DEVICEMAN_GetCurrentStateExternal(prevState) );
	NotifyClients(eventData1, eventData2); /* notify clients */

	MIL_LOG_3(DEVICEMAN_OK, DEVICEMAN_POWER_STATE_CHANGED__DEVICE_x_PREVIOUS_STATE_d_NEW_STATE_d,
		device, prevState, PDevice[device].powerState);


	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CheckDiskPowerState(DEVICEMAN_DEVICE device, XBOOL isPowerSaving, XBOOL isPowerNeeded)
/*!<
  \Description: Check if the disk power state should change and notify clients if it does
  \Parameters:
      \- device : disk device id
      \- isPowerNeeded : is device power needed by any client
  \Returns: new power state
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckDiskPowerState)

	DEVICEMAN_POWER_STATE_INT newState,last_power_state;
	unsigned long curTimeTicks;
	long timeDiff;
	XTVFSSTATUS fsStat;
    XBOOL isStartTesting=XFALSE;
    XBOOL isAbortTesting=XFALSE;
    static int testAbortRes=0;/*get the test abort result*/
	long nDelayTime = 0;

#ifdef XTVSER_FEATURE_DISK_SHORT_TEST
    static XHddTest_ShortTestResult hddTestRes;/*enable the call to - not been used in DEVICEMAN*/
    XTIME current_time;
    XLONG time_interval=0;
    current_time.time=0;
    current_time.milli=0;
#endif

    XDEBUG_LOW_REPORT_3(0u, "device = %d, isPowerSaving=%d, isPowerNeeded=%d", device, isPowerSaving, isPowerNeeded);
	/* check if the disk supports power ON at all */
	if (PDevice[device].fsPowerOnState == E_XTV_POWER_STATE_OFF) /* the disk can not be turned ON */
		return DEVICEMAN_OK;

	/* check if the disk supports power OFF at all */
	if (PDevice[device].fsPowerOffState == E_XTV_POWER_STATE_ON) /* no "power off" state */
		return DEVICEMAN_OK;


	/* compute the next power state and the next FS request */

    last_power_state = PDevice[device].powerState;
	newState = PDevice[device].powerState; /* assume the state will not change */
	PDevice[device].nextFsPowerState = E_XTV_POWER_STATE_TRANSITION; /* assume no FS request */

	switch (PDevice[device].powerState)
	{
	case E_DEVICEMAN_POWER_STATE_INT_ON :		/* disk is on */

		/* check if we need to turn power off */

		if (isPowerSaving && ! isPowerNeeded) /* device is power saving AND no one needs power */
		{
			PDevice[device].bNotifyAllClients = XTRUE;

			curTimeTicks = X_NDS_OS_Get_Time_In_Ticks();

			if(PDevice[device].lastDeviceUsageTime == 0)
			{
				PDevice[device].lastDeviceUsageTime = X_NDS_OS_Get_Time_In_Ticks();
				nDelayTime = 0;
			}
			else
			{
				/* check if there is not overflow */
				if(PDevice[device].lastDeviceUsageTime > curTimeTicks)
				{
					nDelayTime = 0;
				}
				else
				{
					nDelayTime = (curTimeTicks - PDevice[device].lastDeviceUsageTime)/X_NDS_OS_Time_Tick_Per_Sec();
				}
			}

			/* check how long we were in this state */
			timeDiff = curTimeTicks - PDevice[device].powerStateStartTime; /* unsigned - works even if clock wrapped around */
			timeDiff = timeDiff / X_NDS_OS_Time_Tick_Per_Sec(); /* convert to seconds */
			if (timeDiff >= DISK_MIN_POWER_ON_TIME_SEC) /* we were turned on long enough */
			{
				if(nDelayTime >= DEVICE_POWER_OFF_DELAY)
				{
#ifndef XTVSER_ENABLE_PRE_SPINDOWN_NOTIFICATION
				   PDevice[device].lastDeviceUsageTime = 0;
				   isStartTesting=XTRUE;
				   newState = E_DEVICEMAN_POWER_STATE_INT_TESTING;
#else
				   newState = E_DEVICEMAN_POWER_STATE_INT_WAITING_TO_TURN_OFF;
				   /* Setting a timer to introduce a delay so that all passive disk clients (like MDM-ENC) will relinquish disk access */
				   SetTimer(device, DEVICEMAN_DISK_POWER_OFF_DELAY_TIME_MILLI_SEC);
#endif
				}
				else
				{
					nDelayTime = (DEVICE_POWER_OFF_DELAY - nDelayTime) * 1000;
					SetTimer(device, (int)nDelayTime);
				}
			}
			else
			{
				/* set timer to check state again when it may need to change */
				timeDiff = (DISK_MIN_POWER_ON_TIME_SEC - timeDiff) * 1000;
				SetTimer(device, (int)timeDiff);/*the time have to be small- no more then DISK_MIN_POWER_ON_TIME_SEC*/
			}
		}
		else
		{
			PDevice[device].lastDeviceUsageTime = 0;
		}
        break;

	case E_DEVICEMAN_POWER_STATE_INT_WAITING_TO_TURN_OFF:
		if (isPowerSaving && ! isPowerNeeded) /* device is power saving AND no one needs power */
		{
			PDevice[device].lastDeviceUsageTime = 0;
			isStartTesting = XTRUE;
			newState = E_DEVICEMAN_POWER_STATE_INT_TESTING;
		}
		else
		{
			newState = E_DEVICEMAN_POWER_STATE_INT_ON;
		}
		break;

	case E_DEVICEMAN_POWER_STATE_INT_TURNING_ON :		/* disk is turning on */
		/* check if we need to issue another FS power on request - if the FS power on is in a few steps */
        /*actually its complete the turning on scenario by moving from the intermediate stat to on*/
		if ( isPowerNeeded ) /* still turning on */
		{
			PDevice[device].bNotifyAllClients = XTRUE;

			if (PDevice[device].fsPowerOnState != E_XTV_POWER_STATE_ON) /* turn on is thru another intermediate state */
			{
				PDevice[device].nextFsPowerState = E_XTV_POWER_STATE_ON; /* next FS power state to request is ON */
			}
		}
		break;

	case E_DEVICEMAN_POWER_STATE_INT_TURNING_OFF :		/* disk is turning off */
		/* we must allow to turn on while turning off - so "turning off" and "off" are handled the same */
		/*break;*/
	case E_DEVICEMAN_POWER_STATE_INT_OFF :		/* disk is off */

		/* check if we need to turn power on */

		if (! isPowerSaving || isPowerNeeded)/* device is not power saving OR someone needs power */
		{
			newState = E_DEVICEMAN_POWER_STATE_INT_TURNING_ON; /* need to turn power on */
			PDevice[device].nextFsPowerState = PDevice[device].fsPowerOnState; /* next FS power state to request is ON */
		}
		break;

    case E_DEVICEMAN_POWER_STATE_INT_TESTING :		/* DST is working */
        if (! isPowerSaving || isPowerNeeded)/* device is not power saving OR someone needs power */
		{
		    isAbortTesting=XTRUE;
            newState = E_DEVICEMAN_POWER_STATE_INT_ABORT_TESTING; /*this is relevant only if the abort is not synchronize*/
        }
		break;

    case E_DEVICEMAN_POWER_STATE_INT_FINISH_TESTING:
		if(PDevice[device].testSucceeded == XTRUE)
		{
            if(TDATE_GetCurrent(&PDevice[device].last_time_dst_activated) == XSTATUS_OK)
			{
                PDevice[device].last_time_dst_activated.milli=0;
				DEVICEMAN_StoreDSTTime(&(PDevice[device]));
			}
            else
            {
                XDEBUG_ERROR_0(0u, "TDATE_GetCurrent FAILED!!! set the current time to be as default!");
                PDevice[device].last_time_dst_activated.time=DEVICEMAN_ANSI_TIME_IN_THE_PAST;
                PDevice[device].last_time_dst_activated.milli=0;
            }
			PDevice[device].testSucceeded = XFALSE;
		}

        if (isPowerSaving && ! isPowerNeeded) /* device is power saving AND no one needs power */
		{
            newState = E_DEVICEMAN_POWER_STATE_INT_TURNING_OFF; /* need to turn power off */
			PDevice[device].nextFsPowerState = PDevice[device].fsPowerOffState; /* next FS power state to request is OFF */
        }
        else
		{
			PDevice[device].bNotifyAllClients = XTRUE;
            /*PDevice[device].powerState*/newState = E_DEVICEMAN_POWER_STATE_INT_ON;
		}
        break;

	case E_DEVICEMAN_POWER_STATE_INT_ABORT_TESTING :		/* Device is in the middle of aborting the DST */
        /*Nothing to do!*/
        break;

	default :
		XDEBUG_ERROR_2(0u, "device= %d, illegal powerState= %d\n", device, PDevice[device].powerState);
		return DEVICEMAN_ERROR;
	}

	XDEBUG_LOW_REPORT_6(0u, "device= %d, isPowerSaving= %d, isPowerNeeded= %d, current disk powerState= %d, newState= %d, nextFsPowerState= %d\n",
		device, isPowerSaving, isPowerNeeded, PDevice[device].powerState, newState, PDevice[device].nextFsPowerState);


	/* change the device power state if needed */
	/* NOTE: change it before calling FS because FS may do its notify callback synchronously in our call */
	if (newState != PDevice[device].powerState)		/* state changed */
	{
		/* update current state before notifying clients to avoid race conditions */
		PDevice[device].powerState = newState;
        /*We don't want to set the start time if we are not in a power state transition (like in DST test...)*/
        if( DEVICEMAN_GetCurrentStateExternal(newState) != DEVICEMAN_GetCurrentStateExternal(last_power_state) )
		{
			XDEBUG_EXTBEFORE_0(0u, "X_NDS_OS_Get_Time_In_Ticks");
			PDevice[device].powerStateStartTime = X_NDS_OS_Get_Time_In_Ticks();
			XDEBUG_EXTAFTER_1(0u, "X_NDS_OS_Get_Time_In_Ticks, time in ticks = %d",
				PDevice[device].powerStateStartTime);
		}
	}


	/* request FS to change disk power state */
	if (PDevice[device].nextFsPowerState != E_XTV_POWER_STATE_TRANSITION) /* we have an FS power state request */
	{
		/* NOTE: if the XTVFS is currently in the middle of a state request we must not send a new request until the current one completes */

		if (! PDevice[device].inPowerStateTransition)
		{
			PDevice[device].inPowerStateTransition = XTRUE; /* set the transition flag before XTVFS request - to prevent a race condition with the FS notify callback */

			/* clear the timer if it was set - we are changing the state now and it will be checked again after the transition completes,
			so no need to have a timer to check it again*/
			SetTimer(device, 0);

			/* release semaphore before calling XTVFS - if the XTVFS callback is called
			in the same thread and we lock the semaphore in the callback it will cause a deadlock */
			if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
				return DEVICEMAN_ERROR;

			/* call XTVFS to change disk power state */
			fsStat = XTVFS_SetPowerState(PDevice[device].fsDriveName, PDevice[device].nextFsPowerState);
            /*if we have problem turning to power on we have to try and change the STB to work as a digibox*/
            if( (fsStat != XTVFS_SUCCEED)
                 &&((PDevice[device].nextFsPowerState == PDevice[device].fsPowerOnState)
                  ||(PDevice[device].nextFsPowerState == E_XTV_POWER_STATE_ON)) )
            {
                XDEBUG_ERROR_1(0u, "XTVFS_SetPowerState to ON failed, fsStat= 0x%x\n", fsStat);
                XDEBUG_ERROR_0(0u, "Warm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\nWarm Boot!\n");

				XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec()*10);
				X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);
				XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");

                XMW_WarmBoot();
            }
			/* request semaphore to continue work */
			if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* lock semaphore to make this thread-safe */
				return DEVICEMAN_ERROR;

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
			if ( PDevice[device].nextFsPowerState != E_XTV_POWER_STATE_ON )
			{
				XSTATUS retStat = XSTATUS_OK;

				retStat = TDATE_GetCurrent(&PDevice[device].last_dsd_UTC_time);
				if ( retStat != XSTATUS_OK )
				{
					XDEBUG_ERROR_0(0u,"Conversion to Gregoraian failed\n");
				}
#if 0
				else
				{
					XTIME curTime = { 0 };
					XLONG offset = 0;
					TDATE_GREGORIAN gregorian;

					retStat = TDATE_GetTimeZone (&offset);
					if( retStat == XSTATUS_OK )
					{
						curTime = TDATE_Add (PDevice[device].last_dsd_UTC_time, offset);
					}
					retStat = TDATE_ToGregorian(curTime,&gregorian);

					XDEBUG_LOW_REPORT_3( 0U,"DD[%u]MM[%u]YYYY[%u]\n",gregorian.day,gregorian.month,gregorian.year);
					XDEBUG_LOW_REPORT_3( 0U,"HR[%u]MIN[%u]SEC[%u]\n",gregorian.hours,gregorian.mins,gregorian.secs);
				}
#endif /*#if 0*/
			}
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/

			if (fsStat != XTVFS_SUCCEED)
			{
				PDevice[device].inPowerStateTransition = XFALSE;
				PDevice[device].powerState = E_DEVICEMAN_POWER_STATE_INT_UNDEF;
				PDevice[device].powerStateStartTime = X_NDS_OS_Get_Time_In_Ticks();
				XDEBUG_ERROR_1(0u, "XTVFS_SetPowerState failed, fsStat= 0x%x\n", fsStat);
				return DEVICEMAN_ERROR; /* error state */
			}
		}
	}
    else if( isStartTesting )
    {

#ifdef XTVSER_FEATURE_DISK_SHORT_TEST

        if(TDATE_GetCurrent(&current_time) == XSTATUS_OK)
        {
            current_time.milli=0;
            time_interval = TDATE_DiffInSeconds(current_time,PDevice[device].last_time_dst_activated);
			/* time interval can be negative, so it cannot be casted to XULONG type */
            if(time_interval < (XLONG)XDevmanDSTInterval)
            {
                PDevice[device].powerState = E_DEVICEMAN_POWER_STATE_INT_FINISH_TESTING/*E_DEVICEMAN_POWER_STATE_INT_ON*/;
                DEVICEMAN_AskForAcallToCheckDevicePower(device);
                XDEBUG_LOW_REPORT_1(0u, "The time for DST test is not arrived left_sec:%d\n", (XDevmanDSTInterval-time_interval));
                return DEVICEMAN_OK;
            }
        }
        /* release semaphore before calling XTVFS - if the XTVFS callback is called (FS_PowerNotify)
			in the same thread and we lock the semaphore in the callback it will cause a deadlock */
		if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
			return DEVICEMAN_ERROR;

		hddTestRes.Size = sizeof(XHddTest_ShortTestResult);

		/*start testing! - we can't enter here another time because the state already changed!*/
		fsStat = XTVFS_TestExecuteOnDisk(PDevice[device].fsDriveName,XHDDTEST_SHORT_DST_INTERRUPTIVE,0,&hddTestRes,DEVICEMAN_FSTestCallback);

		/* request semaphore to continue work */
		if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* lock semaphore to make this thread-safe */
			return DEVICEMAN_ERROR;


        if (fsStat != XTVFS_SUCCEED)/*TODO: check if we need to listen to a special error!*/
        {
			XDEBUG_ERROR_1(0u, "XTVFS_TestExecuteOnDisk failed!  fsStat= 0x%x \n",fsStat);
			PDevice[device].powerState = E_DEVICEMAN_POWER_STATE_INT_FINISH_TESTING/*E_DEVICEMAN_POWER_STATE_INT_ON*/;
			DEVICEMAN_AskForAcallToCheckDevicePower(device);
        }
#else
		PDevice[device].powerState = E_DEVICEMAN_POWER_STATE_INT_FINISH_TESTING/*E_DEVICEMAN_POWER_STATE_INT_ON*/;
        DEVICEMAN_AskForAcallToCheckDevicePower(device);
#endif

    }
    else if( isAbortTesting )
    {
        /* release semaphore before calling XTVFS - if the XTVFS callback is called (FS_PowerNotify)
		in the same thread and we lock the semaphore in the callback it will cause a deadlock */
		/*if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK ))*/ /* release semaphore */
			/*return DEVICEMAN_ERROR;*/

        /*Abort the DST check - we can't enter here another time because the state already changed!*/
		fsStat = XTVFS_TestAbortAsynch(PDevice[device].fsDriveName,XHDDTEST_SHORT_DST_INTERRUPTIVE,&testAbortRes,DEVICEMAN_FSTestAbortCallback);

		/* request semaphore to continue work */
		/*if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK )) *//* lock semaphore to make this thread-safe */
			/*return DEVICEMAN_ERROR;*/

        if (fsStat != XTVFS_SUCCEED)
        {
            /*PDevice[device].inPowerStateTransition = XFALSE;
			PDevice[device].powerState = E_DEVICEMAN_POWER_STATE_INT_UNDEF;
			PDevice[device].powerStateStartTime = X_NDS_OS_Get_Time_In_Ticks();*/
			XDEBUG_ERROR_2(0u, "XTVFS_TestAbortAsynch failed, result= 0x%x , fsStat= 0x%x \n", testAbortRes,fsStat);
            PDevice[device].powerState = E_DEVICEMAN_POWER_STATE_INT_TESTING;
				/*return DEVICEMAN_ERROR;*/ /* error state */
        }
        else if( testAbortRes == XHDDTEST_ABORTED ) /*if we aborted synchronously - so no callback!*/
        {
			PDevice[device].bNotifyAllClients = XTRUE;

            PDevice[device].powerState = E_DEVICEMAN_POWER_STATE_INT_ON;
            DEVICEMAN_AskForAcallToCheckDevicePower(device);
        }
    }
	return DEVICEMAN_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void FS_PowerNotify(char * fsDriveName, XTV_POWER_STATE fsPowerState)
/*!<
  \Description:
  \Parameters:
      \- fsDriveName :
      \- fsPowerState :
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FS_PowerNotify)

	DEVICEMAN_DEVICE device;
	DEVICEMAN_POWER_STATE_INT newState;
	XLONG eventData1, eventData2; /* for clients notify function */
	XDEBUG_APIENTER_2(0u, "fsDriveName= %s, fsPowerState= %d\n",
		(fsDriveName == NULL) ? "(null)" : fsDriveName, fsPowerState);

	/* search for device with matching drive name */
	/* MEANWHILE assume that disk device is disk 1 */
	device = E_DEVICEMAN_DEVICE_DISK1;

	/* check if the device power state changed */
	newState = FS_PowerStateToPowerState(device, fsPowerState); /* translate the FS power state */

	/* if we are turning on thru an intermediate state we should not change our state in this notification */
	if (PDevice[device].powerState == E_DEVICEMAN_POWER_STATE_INT_TURNING_ON &&
		PDevice[device].fsPowerOnState != E_XTV_POWER_STATE_ON &&
		fsPowerState == PDevice[device].fsPowerOnState)
	{
		newState = PDevice[device].powerState; /* state unchanged */
	}

	eventData1 = PACK_NOTIFY_DATA_BYTE(E_DEVICEMAN_NOTIFY_POWER_STATE, device, 0, 0); /* for event notify */
	eventData2 = PACK_NOTIFY_DATA_SHORT(DEVICEMAN_GetCurrentStateExternal(newState), DEVICEMAN_GetCurrentStateExternal(PDevice[device].powerState)); /* save states for event notify */

	if ( DEVICEMAN_GetCurrentStateExternal(newState) != DEVICEMAN_GetCurrentStateExternal(PDevice[device].powerState) )		/* state changed */
	{
		/* update current state before notifying clients to avoid race conditions */
		PDevice[device].powerState = newState;
		PDevice[device].powerStateStartTime = X_NDS_OS_Get_Time_In_Ticks();

      	DEVICEMAN_AskForAcallToNotifyClients(eventData1, eventData2); /* notify clients through the deviceman task*/
        /*we don't care if this call is fails because we have to continue anyway and the failure will be printed out within this call*/
	}

	PDevice[device].inPowerStateTransition = XFALSE; /* mark that we are not in power state transition */

	/* check the device again - maybe some request changed while we were in transition */

	/* NOTE: we CAN NOT ask the FS to change state from the context of the FS callback function - so */
	/* set an alarm to switch to the timer task context - this should be inside semaphore */
	/* NOTE: timer may be set already, but if it is set it will be changed */

	if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK ))	/* lock semaphore to make this thread-safe */
	{
		XDEBUG_APIEXIT_0(0u, "Finished with ERROR!!!");
		return;
	}

	PDevice[device].bNotifyAllClients = XTRUE;
	DEVICEMAN_AskForAcallToCheckDevicePower(device);

	if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
	{
		XDEBUG_APIEXIT_0(0u, "Finished with ERROR!!!");
		return;
	}

	XDEBUG_APIEXIT_0(0u, "Finished");
}


/*---------------------------------------------------------------------------*/
PRVFUNC DEVICEMAN_POWER_STATE_INT FS_PowerStateToPowerState(DEVICEMAN_DEVICE device, XTV_POWER_STATE fsPowerState)
/*!<
  \Description: translate translate file system power state to power state
  \Parameters:
      \- fsPowerState :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FS_PowerStateToPowerState)

	DEVICEMAN_POWER_STATE_INT newState;

    XDEBUG_LOW_REPORT_0(0u, " ");
	if ( XTVFS_PowerReady(PDevice[device].fsDriveName, fsPowerState) )
	{
		newState = E_DEVICEMAN_POWER_STATE_INT_ON;
	}
	else
	{
		newState = E_DEVICEMAN_POWER_STATE_INT_OFF;
	}

	/*DEVICEMAN_DEBUG(("NDS: DeviceMan: FS_PowerStateToPowerState: device= %d, drive= %s, fsPowerState= %d, newState= %d\n",
		device, PDevice[device].fsDriveName, fsPowerState, newState));*/

	return newState;
}

PRVFUNC DEVICEMAN_POWER_STATE DEVICEMAN_GetCurrentStateExternal(_in_ DEVICEMAN_POWER_STATE_INT state)
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetCurrentStateExternal)

    DEVICEMAN_POWER_STATE res_state = E_DEVICEMAN_POWER_STATE_UNDEF;
    XDEBUG_HIGH_REPORT_2(0u, "The current state= (%d=)%s",PDevice[E_DEVICEMAN_DEVICE_DISK1].powerState,deviceman_power_state_int[PDevice[E_DEVICEMAN_DEVICE_DISK1].powerState]);
    switch(state)
    {
        case E_DEVICEMAN_POWER_STATE_INT_UNDEF:
            res_state = E_DEVICEMAN_POWER_STATE_UNDEF;
            break;

        case E_DEVICEMAN_POWER_STATE_INT_ON:
            res_state = E_DEVICEMAN_POWER_STATE_ON;
            break;

        case E_DEVICEMAN_POWER_STATE_INT_OFF:
            res_state = E_DEVICEMAN_POWER_STATE_OFF;
            break;

        case E_DEVICEMAN_POWER_STATE_INT_TURNING_ON:
        case E_DEVICEMAN_POWER_STATE_INT_ABORT_TESTING:
            res_state = E_DEVICEMAN_POWER_STATE_TURNING_ON;
            break;

        case E_DEVICEMAN_POWER_STATE_INT_WAITING_TO_TURN_OFF:
            res_state = E_DEVICEMAN_POWER_STATE_ABOUT_TO_TURN_OFF;
            break;

        case E_DEVICEMAN_POWER_STATE_INT_TURNING_OFF:
        case E_DEVICEMAN_POWER_STATE_INT_TESTING:
        case E_DEVICEMAN_POWER_STATE_INT_FINISH_TESTING:
            res_state = E_DEVICEMAN_POWER_STATE_TURNING_OFF;
            break;

        default:
            XDEBUG_ERROR_1(0u, "Undefined state, state=%d", state);
            XDEBUG_ASSERT_ZERO("UNDEFINED STATE! SOMETHING IS CORRUPTED HERE!!!");
    }
    XDEBUG_HIGH_REPORT_2(0u, "state= %s, converted to state- %s",deviceman_power_state_int[state],deviceman_power_state[res_state]);

    return res_state;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DEVICEMAN_AskForAcallToCheckDevicePower(_in_ DEVICEMAN_DEVICE device)
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_AskForAcallToCheckDevicePower)

    XSTATUS status = DEVICEMAN_OK;
    XMSG msg;

    XDEBUG_LOW_REPORT_0(0u, " ");
    msg.XTYPE = E_DEVICEMAN_MESSAGE_TYPE_POWER_CHANGE_REQUESTED;
    msg.info.l[0] = device;

    status = DEVICEMANTASK_SendMessage(&deviceman_task,&msg);
    if (status != DEVICEMAN_OK)
    {
        XDEBUG_ERROR_1(0u, "DEVICEMANTASK_SendMessage failed, status= 0x%x\n", status);
        return status;
    }

    return DEVICEMAN_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DEVICEMAN_AskForAcallToNotifyClients(_in_ XLONG eventData1, _in_ XLONG eventData2)
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_AskForAcallToNotifyClients)

    XSTATUS status = DEVICEMAN_OK;
    XMSG msg;

    XDEBUG_LOW_REPORT_0(0u, " ");
    msg.XTYPE = E_DEVICEMAN_MESSAGE_TYPE_POWER_NOTIFY;
    msg.info.l[0] = eventData1;
    msg.info.l[1] = eventData2;

    status = DEVICEMANTASK_SendMessage(&deviceman_task,&msg);
    if (status != DEVICEMAN_OK)
    {
        XDEBUG_ERROR_1(0u, "DEVICEMANTASK_SendMessage failed, status= 0x%x\n", status);
        return status;
    }

    return DEVICEMAN_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SetTimer(DEVICEMAN_DEVICE device, int relTime)
/*!<
  \Description: set/change/clear a timer for a relative time
  \Parameters:
      \- device :
      \- relTime : relative time (mili) or 0 to clear timer
  \Returns:
\*---------------------------------------------------------------------------*/
{
	/* in any case clear old timer if it is set */
	XDEBUG_DEFINE_FUNC(SetTimer)
    XDEBUG_LOW_REPORT_0(0u, " ");

	if (PDevice[device].timerIsSet)
	{
		if (ALARM_ClearREL(& PDevice[device].timer) != DEVICEMAN_OK)
			return DEVICEMAN_ERROR;
		PDevice[device].timerIsSet = XFALSE;
	}

	/* set new timer if required */
	if (relTime > 0)
	{
		PDevice[device].timer.milli = relTime;
		PDevice[device].timer.repeat = XFALSE;
		PDevice[device].timer.timer_proc = TimerAlarmProc;
		PDevice[device].timer.userdata = (void *) device;

		if (ALARM_SetREL(& PDevice[device].timer) != DEVICEMAN_OK)
			return DEVICEMAN_ERROR;
		PDevice[device].timerIsSet = XTRUE;
	}

	return DEVICEMAN_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DEVICEMAN_HandleCheckDevicePower(_in_ XMSG *msg)
/*!<
  \Description: check device power within the deviceman task
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_HandleCheckDevicePower)

	DEVICEMAN_DEVICE device;
	XULONG d;

    device = (DEVICEMAN_DEVICE) msg->info.l[0];

    XDEBUG_HIGH_REPORT_1(0u, "device= %d\n", device);


	/* NOTE: no semaphore lock is necessary here - CheckDevicePower() has a semaphore lock */
	if (device == E_DEVICEMAN_DEVICE_ALL) /* all devices */
	{
		/* check all devices */
		for (d = E_DEVICEMAN_DEVICE_ALL + 1;  d < E_DEVICEMAN_DEVICE_LAST; d++)
		{
			/* ignore errors from a specific device, continue with other devices */
			CheckDevicePower((DEVICEMAN_DEVICE)d);
		}
	}
	else /* check a specific device */
	{
		/* ignore errors from a specific device */
		CheckDevicePower(device);
	}

	return DEVICEMAN_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DEVICEMAN_HandleDeviceTestFinished(_in_ XMSG *msg)
/*!<
  \Description: check device power within the deviceman task
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_HandleDeviceTestFinished)

    XSTATUS status = DEVICEMAN_OK;
    DEVICEMAN_DEVICE device;

    device = (DEVICEMAN_DEVICE) msg->info.l[0];

    XDEBUG_LOW_REPORT_1(0u, "device= %d\n", device);

   /* if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK ))*/	/* lock semaphore to make this thread-safe */
		/*return DEVICEMAN_ERROR;*/

	/*if(PDevice[device].powerState == E_DEVICEMAN_POWER_STATE_INT_TESTING)
        PDevice[device].powerState=E_DEVICEMAN_POWER_STATE_INT_FINISH_TESTING;*/
  /*  else if( PDevice[device].powerState != E_DEVICEMAN_POWER_STATE_INT_ABORT_TESTING )
    {
        XDEBUG_ERROR_1(0u, "Wrong test id! state =%d ", PDevice[device].powerState);
        XDEBUG_ASSERT_ZERO("WRONG STATE!!! THE POWER STATE MUST BE: <E_DEVICEMAN_POWER_STATE_INT_TESTING> !");
        status=DEVICEMAN_ERROR;
    }*/

	/*if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) *//* release semaphore */
		/*return DEVICEMAN_ERROR;*/

    /*No need a semaphore because the CheckDevicePower uses a semaphore already*/
    CheckDevicePower(device);

    return status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DEVICEMAN_HandleAbortTesting(_in_ XMSG *msg)
/*!<
  \Description: handle a notification on successfully abort of the testing
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_HandleAbortTesting)

    XSTATUS status = DEVICEMAN_OK;
    DEVICEMAN_DEVICE device;

    device = (DEVICEMAN_DEVICE) msg->info.l[0];

    XDEBUG_LOW_REPORT_1(0u, "device= %d\n", device);
#if 0
    if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK ))	/* lock semaphore to make this thread-safe */
			return DEVICEMAN_ERROR;

	if(PDevice[device].powerState == E_DEVICEMAN_POWER_STATE_INT_ABORT_TESTING)
        PDevice[device].powerState = E_DEVICEMAN_POWER_STATE_INT_ON;
    else
    {
        XDEBUG_ERROR_1(0u, "We are in wrong state =%d ", deviceman_power_state_int[PDevice[device].powerState]);
        /*XDEBUG_ASSERT_ZERO("WRONG STATE!!! THE POWER STATE MUST BE: <E_DEVICEMAN_POWER_STATE_INT_ABORT_TESTING> !");
        status=DEVICEMAN_ERROR;*/
    }

	if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
		return DEVICEMAN_ERROR;
#endif/*0*/
    CheckDevicePower(device);

    return status;
	}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DEVICEMAN_HandleNotifyClients(_in_ XMSG* msg)
/*!<
  \Description: notify clients within the deviceman task
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_HandleNotifyClients)

	XLONG eventData1, eventData2;

    XDEBUG_LOW_REPORT_0(0u, " ");
    eventData1 = msg->info.l[0];
    eventData2 = msg->info.l[1];

    NotifyClients(eventData1, eventData2); /* notify clients */

	return DEVICEMAN_OK;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TimerAlarmProc(ALARM_REL *timer)
/*!<
  \Description: timer alarm callback proc
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TimerAlarmProc)

    XSTATUS status = DEVICEMAN_OK;
    DEVICEMAN_DEVICE device;

    XDEBUG_LOW_REPORT_0(0u, " ");
    device = (DEVICEMAN_DEVICE) (int) timer->userdata;

    status = DEVICEMAN_AskForAcallToCheckDevicePower(device);/*NA@NDS added for SR5*/
    if( status != XSTATUS_OK )/*we print it out before*/
        return DEVICEMAN_ERROR;

	return DEVICEMAN_OK;
}


PRVFUNC void SendDiskSuspendForClients(XUSHORT notifyType, XDEVMAN_ACTIVITY_TYPE activityType, XBOOL isForXtvClients)
{
	XDEBUG_DEFINE_FUNC(SendDiskSuspendForClients)

	DEVICEMAN_NOTIFY notificationtype;
	XLONG eventData1, eventData2;
	int c;

	if ( activityType == E_XDEVMAN_ACTIVITY_TYPE_DISK_SUSPENDED)
	{
		notificationtype = E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS;
	}
	else
	{
		notificationtype = E_DEVICEMAN_NOTIFY_RELEASE_DISK;
	}

	eventData1 = PACK_NOTIFY_DATA_BYTE(notificationtype, E_DEVICEMAN_DEVICE_DISK1, 0, 0);
	eventData2 = 100;

	for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
	{
		if((!PClient[c].isUsed) || (PClient[c].isXtvClient != isForXtvClients))
		{
			continue;
		}

		if(notifyType == DEVICEMAN_NOTIFY_TYPE_CALLBACK)
		{
			if(PClient[c].notifyFunc != DEVICEMAN_NOTIFY_CALLBACK_NONE)
			{
				/* call client notify function */
				if((PClient[c].notifyFunc == DEVICEMAN_NOTIFY_CALLBACK_DEFAULT) &&
					(DefaultNotifyFunc != NULL))/* client uses default notify function */
				{
					XDEBUG_LOW_REPORT_0(0U,"\t\tSendDiskSuspendForClients: Default notify function called ******************************\n");
					(*DefaultNotifyFunc)(PClient[c].clientData, eventData1, eventData2);
				}
				else /* client has a notify function */
				{
					DEVICEMAN_DiskSuspendIncrementClientNotified();
					(*PClient[c].notifyFunc)(PClient[c].clientData, eventData1, eventData2);

					XDEBUG_LOW_REPORT_1(0U, "\t\tSendDiskSuspendForClients: Calling client %s by callback\n", PClient[c].clientName);
				}
			}
		}
	}
}

PUBFUNC XSTATUS DEVICEMAN_DiskSuspendIncrementClientNotified()
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_DiskSuspendIncrementClientNotified)

	if (( X_NDS_OS_RequestSemaphore(Sem) != X_NDS_OS_STATUS_OK ))	/* lock semaphore to make this thread-safe */
	{
		return DEVICEMAN_ERROR;
	}

	num_of_clients_notified_for_disk_suspend++;

	X_NDS_OS_ReleaseSemaphore(Sem);

	return DEVICEMAN_OK;
}

PUBFUNC XSTATUS DEVICEMAN_DiskSuspendDecrementClientNotified()
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_DiskSuspendDecrementClientNotified)

	if (( X_NDS_OS_RequestSemaphore(Sem) != X_NDS_OS_STATUS_OK ))	/* lock semaphore to make this thread-safe */
	{
		return DEVICEMAN_ERROR;
	}

	if(num_of_clients_notified_for_disk_suspend)
	{
	num_of_clients_notified_for_disk_suspend--;
	}

	X_NDS_OS_ReleaseSemaphore(Sem);

	return DEVICEMAN_OK;
}

PUBFUNC XSTATUS DEVICEMAN_CommandStatusCallback(DEVICEMAN_CLIENT_HANDLE hClient,
												XUSHORT commandTag,
												DEVICEMAN_COMMAND_STATUS commandStatus)
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_CommandStatusCallback)

	if (( X_NDS_OS_RequestSemaphore(Sem) != X_NDS_OS_STATUS_OK ))	/* lock semaphore to make this thread-safe */
	{
		return DEVICEMAN_ERROR;
	}

	if(num_of_clients_notified_for_disk_suspend)
	{
	num_of_clients_notified_for_disk_suspend--;
	}

	XDEBUG_LOW_REPORT_4(0U, "Received command status from client %d command tag %d status %d, still pending %d\n",
												hClient, commandTag,
												commandStatus, num_of_clients_notified_for_disk_suspend);

	X_NDS_OS_ReleaseSemaphore(Sem);

	return DEVICEMAN_OK;
}


PUBFUNC XSTATUS NotifyClientsForDiskSuspend(XDEVMAN_ACTIVITY_TYPE	activityType)
{
	XDEBUG_DEFINE_FUNC(NotifyClientsForDiskSuspend)

	num_of_clients_notified_for_disk_suspend = 0;

	XDEBUG_LOW_REPORT_0(0U,"\tNotifyClientsForDiskSuspend: Notifying disk suspend for Non-XTV callback clients\n");
	SendDiskSuspendForClients(DEVICEMAN_NOTIFY_TYPE_CALLBACK, activityType, XFALSE);

	while(num_of_clients_notified_for_disk_suspend > 0)
	{
		XDEBUG_LOW_REPORT_1(0U, "NotifyClientsForDiskSuspend: Waiting for clients. Pending clients count %d\n",
														num_of_clients_notified_for_disk_suspend);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}

	/*in above call itself the variable resets to 0. But for safety reason reset to 0*/
	num_of_clients_notified_for_disk_suspend = 0;

	XDEBUG_LOW_REPORT_0(0U,"\tNotifyClientsForDiskSuspend: Notifying disk suspend for XTV callback clients\n");
	SendDiskSuspendForClients(DEVICEMAN_NOTIFY_TYPE_CALLBACK, activityType, XTRUE);

	while(num_of_clients_notified_for_disk_suspend > 0)
	{
		XDEBUG_LOW_REPORT_1(0U, "NotifyClientsForDiskSuspend: Waiting for clients. Pending clients count %d\n",
														num_of_clients_notified_for_disk_suspend);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}

	XDEBUG_LOW_REPORT_0(0U,"NotifyClientsForDiskSuspend: Successfully stopped disk\n");

	return DEVICEMAN_OK;
}



/*---------------------------------------------------------------------------*/
PRVFUNC void NotifyClients(XLONG eventData1, XLONG eventData2)
/*!<
  \Description: notify all registered clients about an event
  \Parameters:
      \- eventData1 : event data to be passed to the client notify func
      \- eventData2 : same
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(NotifyClients)

	DEVICEMAN_NOTIFY eventType;
	DEVICEMAN_DEVICE device;
	int c;
	XULONG devBitMask;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;
	XNOTIFY_PAYLOAD msg;
	DEVICEMAN_POWER_STATE newPowerState = E_DEVICEMAN_POWER_STATE_UNDEF;
	DEVICEMAN_POWER_STATE oldPowerState = E_DEVICEMAN_POWER_STATE_UNDEF;
	XBOOL bNotify = XFALSE;
	XSTATUS client_lock_stat = X_ERROR;


   XDEBUG_HIGH_REPORT_2(0u, "eventData1 = 0x%x, eventData2 = 0x%x", eventData1, eventData2);

	eventType = DEVICEMAN_NOTIFY_EVENT_TYPE(eventData1, eventData2);
	/* we do not notify anymore about change of power save */
	if (eventType == E_DEVICEMAN_NOTIFY_POWER_SAVE)
		return;

	device = DEVICEMAN_NOTIFY_DEVICE(eventData1, eventData2);
	newPowerState = DEVICEMAN_NOTIFY_POWER_STATE(eventData1, eventData2);
	oldPowerState = DEVICEMAN_NOTIFY_PREV_POWER_STATE(eventData1, eventData2);

	/*CQ976901 before locking the DeviceMan semaphore(Sem) get the XCLIENT_Lock, to avoid the deadlock*/
	client_lock_stat = XCLIENT_Lock();
	if ((client_lock_stat != X_NDS_OS_STATUS_OK) && (client_lock_stat != XSTATUS_NOT_INITIALIZED))
	{
		return;
	}

	/*DEVICEMAN_DEBUG(("NDS: DeviceMan: NotifyClients: eventType= %d, device= %d, eventData1= 0x%x, eventData2= 0x%x\n",
		eventType, device, eventData1, eventData2));*/

	devBitMask = F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(device);
	if (( X_NDS_OS_RequestSemaphore(Sem) != X_NDS_OS_STATUS_OK ))	/* lock semaphore to make this thread-safe */
	{
		if (client_lock_stat == X_NDS_OS_STATUS_OK)  {
		   XCLIENT_Unlock();
	   }
		return;
	}

	for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
	{
		if (! PClient[c].isUsed)
			continue;

		/* filter out events that this client does not want */
		if ((devBitMask & PClient[c].notifyDevices) == 0) /* the device is not in the client notify devices list */
			continue;

		/*XClient notifications to external clients should be send just if
		client id is defined and event type is power state change */
		if (((PDevice[device].bNotifyAllClients == XTRUE) ||
			(PDevice[device].clientChangeRequested[c] == XTRUE)) &&
			(PClient[c].m_nClientID != XCLIENT_ILLEGAL_ID) &&
			(eventType == E_DEVICEMAN_NOTIFY_POWER_STATE))
		{
			msg.result.unsigned_short_val[0] = oldPowerState;
			msg.result.unsigned_short_val[1] = newPowerState;
			notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
			XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, PClient[c].m_nClientID,
				E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED, (XULONG)device,
				msg.result.unsigned_val, &notify_filter_data);
		}

		if (PClient[c].notifyFunc == DEVICEMAN_NOTIFY_CALLBACK_NONE) /* client does not have a notify function */
			continue;

		/* we do not notify to native users if the external power state did not change */
		bNotify = XFALSE;
		if(((PDevice[device].bNotifyAllClients == XTRUE) ||
			(PDevice[device].clientChangeRequested[c] == XTRUE)) &&
			(newPowerState != oldPowerState))
		{
			bNotify = XTRUE;
		}

		if(bNotify == XTRUE)
		{
		/* call client notify function */
		if (PClient[c].notifyFunc == DEVICEMAN_NOTIFY_CALLBACK_DEFAULT) /* client uses default notify function */
		{
			if (DefaultNotifyFunc != NULL)
			{
				(* DefaultNotifyFunc) (PClient[c].clientData, eventData1, eventData2);
			}
		}
		else /* client has a notify function */
		{
			(* PClient[c].notifyFunc) (PClient[c].clientData, eventData1, eventData2);
		}
		}
	}


	/* cannot do the cleanup in the main loop due to many continues */
	for (c = 0; c < DEVICEMAN_MAX_CLIENTS; c++)
	{
		PDevice[device].clientChangeRequested[c] = XFALSE;
	}
	PDevice[device].bNotifyAllClients = XFALSE;

	X_NDS_OS_ReleaseSemaphore(Sem);

	if (client_lock_stat == X_NDS_OS_STATUS_OK) {
		XCLIENT_Unlock();
	}
}

#ifdef DEVICEMAN_CONFIG_EPG_TEST

/*---------------------------------------------------------------------------*/
PRVFUNC void Test_FS_PowerNotify(char * fsDriveName, XTV_POWER_STATE fsPowerState)
/*!<
  \Description:
  \Parameters:
      \- fsDriveName :
      \- fsPowerState :
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Test_FS_PowerNotify)

	XDEBUG_LOW_REPORT_2(0u, "fsDriveName= %s, fsPowerState= %d\n",
		(fsDriveName == NULL) ? "(null)" : fsDriveName, fsPowerState);

	TestTimer.milli = EPG_NOTIFY_DELAY_SEC * 1000;
	TestTimer.repeat = XFALSE;
	TestTimer.timer_proc = TestTimerProc;
	TestTimer.userdata = (void *) fsPowerState;
	ALARM_SetREL(& TestTimer);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS TestTimerProc(ALARM_REL *timer)
/*!<
  \Description: test timer alarm callback proc
  \Parameters:
      \- timer :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TestTimerProc)

	DEVICEMAN_DEVICE device;

	XDEBUG_LOW_REPORT_1(0u, "userdata= 0x%x\n", timer->userdata);

	/*PATCH: call the original FS power notify function */
 	FS_PowerNotify("A:", (XTV_POWER_STATE) timer->userdata);

	return DEVICEMAN_OK;
}

#endif

PKGFUNC XSTATUS DEVICEMAN_ReceiveMessage( _in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_ReceiveMessage)

    XSTATUS status = XSTATUS_OK;

    XDEBUG_HIGH_REPORT_1(0u, "Message type = %d", msg->XTYPE);
    switch(msg->XTYPE)
    {
        case E_DEVICEMAN_MESSAGE_TYPE_POWER_CHANGE_REQUESTED:
            status = DEVICEMAN_HandleCheckDevicePower(msg);
            if(status != XSTATUS_OK)
            {
                XDEBUG_ERROR_3(0u, "Failed to handle a E_DEVICEMAN_MESSAGE_TYPE_POWER_CHANGE_REQUESTED message! type:%d, device:%s ,status= %d\n", msg->XTYPE,PDevice[(DEVICEMAN_DEVICE) msg->info.l[0]].fsDriveName,status);
            }
            break;

        case E_DEVICEMAN_MESSAGE_TYPE_POWER_NOTIFY:
            DEVICEMAN_HandleNotifyClients(msg);
            break;

        case E_DEVICEMAN_MESSAGE_TYPE_POWER_TESTING_FINISHED:
            status = DEVICEMAN_HandleDeviceTestFinished(msg);
            if(status != XSTATUS_OK)
            {
                XDEBUG_ERROR_2(0u, "Failed to handle a E_DEVICEMAN_MESSAGE_TYPE_POWER_TESTING_FINISHED  message! type:%d,status= %d\n", msg->XTYPE,status);
            }
            break;

        case E_DEVICEMAN_MESSAGE_TYPE_POWER_ABORT_TESTING:
            status = DEVICEMAN_HandleAbortTesting(msg);
            if(status != XSTATUS_OK)
            {
                XDEBUG_ERROR_2(0u, "Failed to handle a E_DEVICEMAN_MESSAGE_TYPE_POWER_ABORT_TESTING  message! type:%d,status= %d\n", msg->XTYPE,status);
            }
            break;

        default:
            XDEBUG_ASSERT_ZERO("UNDEFINED MESSAGE TYPE! SOMETHING IS CORRUPTED HERE!!!");
            break;
     }

    return DEVICEMAN_OK;
}

PRVFUNC DEVICEMAN_DEVICE DEVICEMAN_GetDevice(char* drive_id)
{
    return E_DEVICEMAN_DEVICE_DISK1;/*hard coded for now*/
}

void DEVICEMAN_FSTestCallback(char* drive_id, int test_id, void *outParams)
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_FSTestCallback)

    XSTATUS status = DEVICEMAN_OK;
    XMSG msg;
    DEVICEMAN_DEVICE device;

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

    device=DEVICEMAN_GetDevice(drive_id);

    msg.XTYPE = E_DEVICEMAN_MESSAGE_TYPE_POWER_TESTING_FINISHED;
    msg.info.l[0] = device;

    if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* lock semaphore to make this thread-safe */
    {
        XDEBUG_ASSERT_ZERO("X_NDS_OS_RequestSemaphore FAILED!!!");
    }

    if( (PDevice[device].powerState == E_DEVICEMAN_POWER_STATE_INT_ABORT_TESTING)||
        (PDevice[device].powerState == E_DEVICEMAN_POWER_STATE_INT_TESTING) )
    {
        /*Set the "last_time_dst_activated" only if we finish a full dst test!*/
        if(PDevice[device].powerState == E_DEVICEMAN_POWER_STATE_INT_TESTING)
        {
			PDevice[device].testSucceeded = XTRUE;
        }
        PDevice[device].powerState = E_DEVICEMAN_POWER_STATE_INT_FINISH_TESTING;
    }
    else
    {
        XDEBUG_ERROR_1(0u, "Wrong state! state =%s ", deviceman_power_state_int[PDevice[device].powerState]);
        /*XDEBUG_ASSERT_ZERO("WRONG STATE!!!");*/
    }

	if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
    {
        XDEBUG_ASSERT_ZERO("X_NDS_OS_ReleaseSemaphore FAILED!!!");
    }

    status = DEVICEMANTASK_SendMessage(&deviceman_task,&msg);
    if (status != DEVICEMAN_OK)
    {
        XDEBUG_ERROR_2(0u, "DEVICEMANTASK_SendMessage failed! device_name =%s , test_id=%d", drive_id, test_id);
        XDEBUG_ASSERT_ZERO("THE MESSAGE E_DEVICEMAN_MESSAGE_TYPE_POWER_TESTING_FINISHEDIS NOT INITIATED! SOMETHING IS CORRUPTED HERE!!!");
    }

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", status);
	return;

}

void DEVICEMAN_FSTestAbortCallback(char* 	drive_id,int	test_id,int  *abortResult)
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_FSTestAbortCallback)

    XSTATUS status = DEVICEMAN_OK;
    XMSG msg;
    DEVICEMAN_DEVICE device;

	XDEBUG_APIENTER_2(0u, "Drive = %s, Test ID = %d\n",
		(drive_id == NULL) ? "(null)" : drive_id, test_id);

    if(test_id != XHDDTEST_SHORT_DST_INTERRUPTIVE)
    {/*What will be if it is not equal?!*/
        XDEBUG_ERROR_2(0u, "Wrong test id! device_name =%s , test_id=%d", drive_id, test_id);
        XDEBUG_ASSERT_ZERO("THE TEST ID IS NOT WHAT WE REQUESTED! SOMETHING IS CORRUPTED HERE!!!");
		XDEBUG_APIEXIT_0(0u, "Finished with ERROR");
        return;
    }

    device=DEVICEMAN_GetDevice(drive_id);

    msg.XTYPE = E_DEVICEMAN_MESSAGE_TYPE_POWER_ABORT_TESTING;
    msg.info.l[0] = device;/*it is hard coded now*/

    if (! ( X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* lock semaphore to make this thread-safe */
    {
        XDEBUG_ASSERT_ZERO("X_NDS_OS_RequestSemaphore FAILED!!!");
    }

    if( (PDevice[device].powerState == E_DEVICEMAN_POWER_STATE_INT_ABORT_TESTING)||
        (PDevice[device].powerState == E_DEVICEMAN_POWER_STATE_INT_TESTING) )
    {
        XDEBUG_LOW_REPORT_0(0u, "Abort succeed!");
    }
    else
    {
        XDEBUG_ERROR_1(0u, "Wrong state! state =%s ", deviceman_power_state_int[PDevice[device].powerState]);
        /*XDEBUG_ASSERT_ZERO("WRONG STATE!!!");*/
    }

	if (! ( X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK )) /* release semaphore */
    {
        XDEBUG_ASSERT_ZERO("X_NDS_OS_ReleaseSemaphore FAILED!!!");
    }

    status = DEVICEMANTASK_SendMessage(&deviceman_task,&msg);
    if (status != DEVICEMAN_OK)
    {
        XDEBUG_ERROR_1(0u, "DEVICEMANTASK_SendMessage failed, status= 0x%x\n", status);
		XDEBUG_APIEXIT_0(0u, "Finished with ERROR");
        return;
    }

	XDEBUG_APIEXIT_0(0u, "Finished");
}

PRVFUNC void DEVICEMAN_LoadDSTTime(DEVICEMAN_DEVICE_INFO* pDeviceInfo)
{
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL

	XDEBUG_DEFINE_FUNC(DEVICEMAN_LoadDSTTime)

	XTVFSSTATUS fsStat = XTVFS_SUCCEED;
	xtvfsFile xfsDevmanFile = XDEVMAN_ILLEGAL_FILE_HANDLE;
	char xfsDevmanFileName[20] = "";
	int nVersion = 0;
	int numBytesRead = 0;


	strncat(xfsDevmanFileName, pDeviceInfo->fsDriveName, 4);
	strncat(xfsDevmanFileName, DEVICEMAN_DATA_FILE, 16);

	fsStat = XTVFS_Open (xfsDevmanFileName, XFS_MODE_RDWR,0, &xfsDevmanFile) ;

	if(fsStat == XTVFS_SUCCEED)
	{
		fsStat = XTVFS_ReadEx(xfsDevmanFile, &nVersion, sizeof(int), &numBytesRead);

		XERR_GO(fsStat == XTVFS_SUCCEED);

		if(nVersion == 1)
		{
			XDEVMAN_DESCRIPTOR_VERSION_1 desc;

			fsStat = XTVFS_ReadEx(xfsDevmanFile, &desc, sizeof(XDEVMAN_DESCRIPTOR_VERSION_1), &numBytesRead);

			XERR_GO(fsStat == XTVFS_SUCCEED);
			if(numBytesRead != sizeof(XDEVMAN_DESCRIPTOR_VERSION_1))
			{
				XDEBUG_ASSERT_ZERO("Number of read bytes is wrong!!!");
				fsStat = XTVFS_ERROR;
				XERR_GO(fsStat == XTVFS_SUCCEED);
			}

			pDeviceInfo->last_time_dst_activated.time = desc.m_nLastDstTime;
			pDeviceInfo->last_time_dst_activated.milli = 0;
			pDeviceInfo->testSucceeded = XFALSE;
		}
		else
		{
			fsStat = XTVFS_ERROR;
		}
	}

	XDEBUG_EXIT_POINT;

	if(fsStat != XTVFS_SUCCEED)
	{
#endif

		pDeviceInfo->last_time_dst_activated.time = DEVICEMAN_ANSI_TIME_IN_THE_PAST;
		pDeviceInfo->last_time_dst_activated.milli = 0;
		pDeviceInfo->testSucceeded = XFALSE;

#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
	}

	if(xfsDevmanFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
	{
		XTVFS_Close(xfsDevmanFile);
	}
#endif
}

PRVFUNC void DEVICEMAN_StoreDSTTime(DEVICEMAN_DEVICE_INFO* pDeviceInfo)
{
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL

	XDEBUG_DEFINE_FUNC(DEVICEMAN_StoreDSTTime)

	XTVFSSTATUS fsStat = XTVFS_SUCCEED;
	xtvfsFile xfsDevmanFile = XDEVMAN_ILLEGAL_FILE_HANDLE;
	char xfsDevmanFileName[20] = "";
	int nVersion = 1;
	int numBytesWritten = 0;
	XBOOL isDir = XFALSE;
	XDEVMAN_DESCRIPTOR_VERSION_1 desc;

	strncat(xfsDevmanFileName, pDeviceInfo->fsDriveName, 4);
	strncat(xfsDevmanFileName, DEVICEMAN_DATA_FILE, 16);

	fsStat = XTVFS_IsDir(xfsDevmanFileName, (Nboolean*)(&isDir));
	if(fsStat == XTVFS_SUCCEED)
	{
		XTVFS_Delete(xfsDevmanFileName);
	}
	/* do not check status here, because it is possible that the file does not exist */

	fsStat = XTVFS_Open (xfsDevmanFileName, XFS_MODE_CREATE|XFS_MODE_RDWR,0, &xfsDevmanFile) ;

	XERR_GO(fsStat == XTVFS_SUCCEED);

	fsStat = XTVFS_WriteEx(xfsDevmanFile, &nVersion, sizeof(int), &numBytesWritten);

	XERR_GO(fsStat == XTVFS_SUCCEED);
	XERR_GO(numBytesWritten == sizeof(int));

	desc.m_nLastDstTime = pDeviceInfo->last_time_dst_activated.time;
	fsStat = XTVFS_WriteEx(xfsDevmanFile, &desc, sizeof(desc), &numBytesWritten);

	XERR_GO(fsStat == XTVFS_SUCCEED);

	/* just try to flush it without errors check */
	XTVFS_Flush(xfsDevmanFile);

	XDEBUG_EXIT_POINT;
	if(xfsDevmanFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
	{
		XTVFS_Close(xfsDevmanFile);
	}
#endif
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: This API is to get the PVR capable Logical device info from physical connected devices
  \Parameters:
      \- phDeviceInfo : physical device info in which logical devices are found
      \- logDeviceInfo : logical device info for which pvr capbility is found
      \-.logicalDevIndex: Index at which logical device is found for the corresponding physical device
  \Returns: DEVICEMAN_ERROR if device is not found or XSTATUS_OK if device si found
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS DEVICEMAN_GetPVRCapableDevInfo ( XDEVMAN_PHYSICAL_DEVICE_INFO *phDeviceInfo, XDEVMAN_LOGICAL_DEVICE_INFO *logDeviceInfo, XUSHORT *logicalDevIndex)
{
    XDEBUG_DEFINE_FUNC(DEVICEMAN_GetPVRCapableDevInfo);
    XSTATUS status = DEVICEMAN_ERROR;

    if((phDeviceInfo != XNULL) && (logDeviceInfo != XNULL) && (logicalDevIndex != XNULL))
    {
        XBOOL isLogicalDevFound = XFALSE;
        XUSHORT returnedDevicesNum = 0;
        XUSHORT nPhysicalDevNum = 0;
        XUSHORT nLogicalDevNum = 0;
        XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevices[XDEVMAN_MAX_DEVICES];

        status = XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC, hPDevices, &returnedDevicesNum);
        XERR_GO(status == XSTATUS_OK);

        for (nPhysicalDevNum = 0; nPhysicalDevNum < returnedDevicesNum; nPhysicalDevNum++)
        {
            if (hPDevices[nPhysicalDevNum] == XDEVMAN_ILLEGAL_HANDLE)
            {
                XDEBUG_WARNING_1 (0u,"Got illegal device handle in index %d for physical device. contiune to next device ",nPhysicalDevNum);
                XDEBUG_ASSERT_ZERO("hPDevices[nPhysicalDevNum] == XDEVMAN_ILLEGAL_HANDLE");
                continue;
            }
            status = XDEVMAN_GetPhysicalDeviceInfo(hPDevices[nPhysicalDevNum], phDeviceInfo);
            XERR_GO(status == XSTATUS_OK);

            XDEBUG_LOW_REPORT_3(0u, "Physical device handle =%d, number of logical devices =%d, stat =%d\n",
                                                    hPDevices[nPhysicalDevNum], phDeviceInfo->nLogicalDevicesNum, status);
            for (nLogicalDevNum = 0; nLogicalDevNum < phDeviceInfo->nLogicalDevicesNum; nLogicalDevNum++)
            {
                if (phDeviceInfo->phLDevices[nLogicalDevNum] != XDEVMAN_ILLEGAL_HANDLE)
                {
                    status = XDEVMAN_GetDeviceInfo(phDeviceInfo->phLDevices[nLogicalDevNum], logDeviceInfo);
                    if (status == X_OK)
                    {
                        XDEBUG_LOW_REPORT_5(0u,"Dev Info: handle =%d, disk label =%s, driver letter =%s,Capability flag =%d,stat =%d\n",
                                                               phDeviceInfo->phLDevices[nLogicalDevNum],
                                                               logDeviceInfo->deviceSpec.diskInfo.diskLabel,
                                                               logDeviceInfo->deviceSpec.diskInfo.driveLetter,
                                                               logDeviceInfo->nCapabilitiesFlags,
                                                               status);
                        if (((logDeviceInfo->nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) == XDEVMAN_LD_CAPABILITY_PVR))
                        {
                            isLogicalDevFound = XTRUE;
                            *logicalDevIndex = nLogicalDevNum;
                            break;
                        }
                    }
                }
            }
            if(isLogicalDevFound == XTRUE)
            {
                status = XSTATUS_OK;
                break;
            }
            else
            {
                status = DEVICEMAN_ERROR;
            }
        }
    }

    XDEBUG_EXIT_POINT;
    return status;
}

#ifdef XTVSER_FEATURE_DIAGNOSTIC_INFO
PUBFUNC XSTATUS DEVICEMAN_GetLastDiskSpinDownTime( DEVICEMAN_DEVICE device, XTIME* last_disk_spin_down )
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetLastDiskSpinDownTime)
	XSTATUS	status = DEVICEMAN_ERROR;

	if ( (last_disk_spin_down!=XNULL ) && (PDevice[device].isPowerControl == XTRUE))
	{
		if ( PDevice[device].powerState != E_DEVICEMAN_POWER_STATE_INT_UNDEF )
		{
			XDEBUG_LOW_REPORT_1(0U,"Last HDD DSD Time in UTC = %d\n",PDevice[device].last_dsd_UTC_time.time);
			memcpy ( last_disk_spin_down,&PDevice[device].last_dsd_UTC_time,sizeof(XTIME));
			status = DEVICEMAN_OK;
		}
	}
	return status;
}

PUBFUNC	XSTATUS DEVICEMAN_GetLastHDDFormatTime ( DEVICEMAN_DEVICE device, XTIME* last_hdd_format_time )
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_GetLastHDDFormatTime)
	XSTATUS	status = DEVICEMAN_ERROR;
	if ( last_hdd_format_time != XNULL )
	{
		XTVFSSTATUS fsStat = XTVFS_SUCCEED;
		xtvfsFile xfsDevmanFile = XDEVMAN_ILLEGAL_FILE_HANDLE;
		char xfsDevmanFileName[20] = "";
		int numBytesRead = 0;
		XBOOL isDir = XFALSE;

		status = DEVICEMAN_SetClientPowerNeed(0,E_DEVICEMAN_DEVICE_DISK1,XTRUE);
		XERR_GO(status == XSTATUS_OK);
		status = DEVICEMAN_WaitPowerState(E_DEVICEMAN_DEVICE_DISK1,E_DEVICEMAN_POWER_STATE_ON);
		XERR_GO(status == XSTATUS_OK);

		strcpy(xfsDevmanFileName,DEVICEMAN_LAST_HDD_FORMAT_FILE );

		fsStat = XTVFS_IsDir(xfsDevmanFileName, (Nboolean*)(&isDir));
		XERR_GO(fsStat == XTVFS_SUCCEED);
		/* do not check status here, because it is possible that the file does not exist */
		fsStat = XTVFS_Open (xfsDevmanFileName, XFS_MODE_RD_ONLY,0, &xfsDevmanFile) ;
		XERR_GO(fsStat == XTVFS_SUCCEED);

		fsStat = XTVFS_ReadEx(xfsDevmanFile,(char *)last_hdd_format_time,sizeof(XTIME),&numBytesRead);
		XERR_GO(fsStat == XTVFS_SUCCEED);
		XERR_GO(numBytesRead == sizeof(XTIME));
		XDEBUG_LOW_REPORT_1(0U,"Last HDD Format Time in UTC = %d\n",last_hdd_format_time->time);

		XDEBUG_EXIT_POINT;
		if(xfsDevmanFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
		{
			XTVFS_Close(xfsDevmanFile);
		}
		DEVICEMAN_SetClientPowerNeed(0,E_DEVICEMAN_DEVICE_DISK1,XFALSE);
	}
	return status;
}

PUBFUNC XSTATUS DEVICEMAN_UpdateLastHDDFormatTime ( void )
{
	XDEBUG_DEFINE_FUNC(DEVICEMAN_UpdateLastHDDFormatTime)
	XSTATUS	status = DEVICEMAN_ERROR;
	XTVFSSTATUS fsStat = XTVFS_SUCCEED;
	xtvfsFile xfsDevmanFile = XDEVMAN_ILLEGAL_FILE_HANDLE;
	char xfsDevmanFileName[20] = "";
	int numBytesWritten = 0;
	XBOOL isDir = XFALSE;
	XTIME lastHDDFormatTimeInUTC = {0,0};

	status = DEVICEMAN_SetClientPowerNeed(0,E_DEVICEMAN_DEVICE_DISK1,XTRUE);
	XERR_GO(status == XSTATUS_OK);
	status = DEVICEMAN_WaitPowerState(E_DEVICEMAN_DEVICE_DISK1,E_DEVICEMAN_POWER_STATE_ON);
	XERR_GO(status == XSTATUS_OK);

	strcpy(xfsDevmanFileName,DEVICEMAN_LAST_HDD_FORMAT_FILE );

	fsStat = XTVFS_IsDir(xfsDevmanFileName, (Nboolean*)(&isDir));
	if(fsStat == XTVFS_SUCCEED)
	{
		XTVFS_Delete(xfsDevmanFileName);
	}
	/* do not check status here, because it is possible that the file does not exist */
	fsStat = XTVFS_Open (xfsDevmanFileName, XFS_MODE_CREATE|XFS_MODE_RDWR,0, &xfsDevmanFile) ;
	XERR_GO(fsStat == XTVFS_SUCCEED);

	status = TDATE_GetCurrent(&lastHDDFormatTimeInUTC);
	XERR_GO(status == XSTATUS_OK);

	fsStat = XTVFS_WriteEx(xfsDevmanFile, &lastHDDFormatTimeInUTC, sizeof(XTIME),&numBytesWritten);
	XERR_GO(fsStat == XTVFS_SUCCEED);
	XERR_GO(numBytesWritten == sizeof(XTIME));

	/* just try to flush it without errors check */
	XTVFS_Flush(xfsDevmanFile);

	XDEBUG_EXIT_POINT;
	if(xfsDevmanFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
	{
		XTVFS_Close(xfsDevmanFile);
	}
	DEVICEMAN_SetClientPowerNeed(0,E_DEVICEMAN_DEVICE_DISK1,XFALSE);
	return status;
}
#endif /*XTVSER_FEATURE_DIAGNOSTIC_INFO*/

