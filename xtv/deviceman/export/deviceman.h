/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Device manager API

  ===========================================================================
  VSS file:    $Workfile: DeviceMan.h $    $Revision: 6 $
  VSS last change:    $Author: Sarmon $    $Date: 10/02/03 12:08p $    $Modtime: 8/18/03 4:49p $

\*****************************************************************************/


#ifndef _DEVICEMAN_H_
#define _DEVICEMAN_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtv1_037.h"

/* project include files */


#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* error statuses */

#define DEVICEMAN_OK		        XSTATUS_OK
#define DEVICEMAN_ERROR		        XSTATUS_ERROR
#define DEVICEMAN_NOT_INITIALIZED   XSTATUS_NOT_INITIALIZED

#define _in_
#define _out_
#define _in_out_

/*public, package and private functions*/
#define PUBFUNC
#define PKGFUNC
#define PRVFUNC static


/*****************************************************************************/


/*****************************************************************************/
/* power save modes of a device */

typedef enum DEVICEMAN_POWER_SAVE_
{
	E_DEVICEMAN_POWER_SAVE_UNDEF = 0,	/* undefined */

	E_DEVICEMAN_POWER_SAVE_ON,		/* device is power saving */
	E_DEVICEMAN_POWER_SAVE_OFF,		/* device is not power saving */

	E_DEVICEMAN_POWER_SAVE_LAST /* enum last value */
} DEVICEMAN_POWER_SAVE;

/* device manager client info */

/* BEGIN_IRIS_EXTERNAL_FS_SUPPORT */
/* PURPOSE: Now IRIS-EVO_IMPL layer also one of the deviceman client for ad storage*/
#ifdef IRIS_EXTERNAL_FS_SUPPORT
    #define DEVICEMAN_MAX_CLIENTS	24	/* max allowed device manager clients */
#else
    #define DEVICEMAN_MAX_CLIENTS	23	/* max allowed device manager clients */
#endif
/* END_IRIS_EXTERNAL_FS_SUPPORT */

/* a bit mask of flags on each device to notify the client about their events */
#define F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(device)		((1L) << (device))
#define F_DEVICEMAN_CLIENT_NOTIFY_ALL_DEVICES		(0xffffffff)		/* notify this client about all devices */


/*****************************************************************************/
/* device manager events notify */

/* notify event types */
typedef enum DEVICEMAN_NOTIFY_
{
	E_DEVICEMAN_NOTIFY_UNDEF = 0,

	E_DEVICEMAN_NOTIFY_POWER_SAVE,		/* notify device power save state */
	E_DEVICEMAN_NOTIFY_POWER_STATE,		/* notify device power state */

	E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS, /*device is suspended*/
	E_DEVICEMAN_NOTIFY_RELEASE_DISK,  /*device is released*/

	E_DEVICEMAN_NOTIFY_LAST /* enum last value */
} DEVICEMAN_NOTIFY;


/* notify callback function with event data */
typedef void (* DEVICEMAN_NOTIFY_CALLBACK)  /* \XRPC_CB ASYNC */  (void * clientData   /* \XRPC IN */ , XLONG eventData1, XLONG eventData2);

/* no notify callback function id - for clients that do not want notifications */
#define DEVICEMAN_NOTIFY_CALLBACK_NONE	((DEVICEMAN_NOTIFY_CALLBACK) NULL)

/* default notify callback function id - for clients that require the default notify function to be called (e.g for sending messages) */
#define DEVICEMAN_NOTIFY_CALLBACK_DEFAULT	((DEVICEMAN_NOTIFY_CALLBACK) (-1))


/* access macros to notify event data */

/* macro to get the notyfy event type - one of DEVICEMAN_NOTIFY values */
#define DEVICEMAN_NOTIFY_EVENT_TYPE(eventData1, eventData2)		((DEVICEMAN_NOTIFY) ((eventData1) & 0xff))

/* macro to get the device id - one of DEVICEMAN_DEVICE values */
#define DEVICEMAN_NOTIFY_DEVICE(eventData1, eventData2)		( (DEVICEMAN_DEVICE) (((eventData1) >> 8) & 0xff) )

/* macros if eventType == E_DEVICEMAN_NOTIFY_POWER_SAVE : */
/* NOTE: these values are one of DEVICEMAN_POWER_SAVE values */
#define DEVICEMAN_NOTIFY_POWER_SAVE(eventData1, eventData2)		( (DEVICEMAN_POWER_SAVE) ((eventData2) & 0xffff) ) /* device current power save mode */
#define DEVICEMAN_NOTIFY_PREV_POWER_SAVE(eventData1, eventData2)		( (DEVICEMAN_POWER_SAVE) (((eventData2) >> 16) & 0xffff)) /* device previous power save mode */

/* macros if eventType == E_DEVICEMAN_NOTIFY_POWER_STATE : */
/* NOTE: these values are one of DEVICEMAN_POWER_STATE values */
#define DEVICEMAN_NOTIFY_POWER_STATE(eventData1, eventData2)		( (DEVICEMAN_POWER_STATE) ((eventData2) & 0xffff) ) /* device current power state */
#define DEVICEMAN_NOTIFY_PREV_POWER_STATE(eventData1, eventData2)		( (DEVICEMAN_POWER_STATE) (((eventData2) >> 16) & 0xffff) ) /* device previous power state */

#define DEVICEMAN_NOTIFY_COMMAND_TAG(eventData2)		(((eventData2) & 0xff) ) /* device command tag */

typedef enum
{
	E_COMMAND_STATUS_SUCCESS = 1,
	E_COMMAND_STATUS_FAIL	
}DEVICEMAN_COMMAND_STATUS;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_Init(void);
/*!<
  \Description: init module
  \Parameters:
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_Shut(void);
/*!<
  \Description: shut module
  \Parameters:
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
/*===========================================================================*/
PUBFUNC char * DEVICEMAN_GetPVRPath(void);
/*!<
  \Description: get the pvr path
  \Parameters:
  \Returns: none
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetPVRPath(char *pvrpath);
/*!<
  \Description: set the pvr path
  \Parameters: 
  	\- pvrpath : the new path of the pvr storage
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/
#endif

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetDefaultNotifyCallback(_in_ DEVICEMAN_NOTIFY_CALLBACK defaultNotifyFunc);
/*!<
  \Description: set the default callback function for notifications about devices events for those clients that
  do not specify a callback function (e.g. can be used for that clients require a message to be sent)
  \Parameters:
      \- defaultNotifyFunc : default event notify function, or NULL if the function is not defined
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_RegisterClient(_in_ XCHAR * clientName                          /* \XRPC IN SIZENULL SIZECONST(256)*/ ,
										 _in_ XULONG notifyDevices,
										 _in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc        /* \XRPC CALLBACK(10) */ ,
										 _in_ void * clientData                           /* \XRPC IN */ ,
										 _out_ DEVICEMAN_CLIENT_HANDLE * phClient         /* \XRPC OUT */ );
/*!<
  \Description: Register a device manager client with a callback function for notifications of devices events
  NOTE: A new client registeration does not cause devices to change their state - e.g. their
  power save mode or power state.
  \Parameters: 
      \- clientName : client name - for debug purposes
	  \- notifyDevices : a list of devices on which the client wants to receive notifications - a bitwise OR of
		F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(device) values, or
		F_DEVICEMAN_CLIENT_NOTIFY_ALL_DEVICES if client wants notifications on all devices
      \- notifyFunc : client callback function for notifications about devices events, or
		DEVICEMAN_NOTIFY_CALLBACK_NONE if the client does not want notifications, or
		DEVICEMAN_NOTIFY_CALLBACK_DEFAULT if the client uses the default callback function
      \- clientData : pointer to data that will be passed in calls to the client callback function
      \- phClient : pointer to return a client handle
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient);
/*!<
  \Description: Unregister a device manager client.
  \Parameters: 
      \- hClient : client handle
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerSave(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL isPowerSaving);
/*!<
  \Description: Set the device power save requirement of a registered client.
  This call may cause the device to change its power state. The device manager decides
  the power up/down policy of a device according to the registered clients power need and
  power save settings.

  \Parameters: 
      \- hClient : client handle
	  \- device : device id (or E_DEVICEMAN_DEVICE_ALL for all devices)
      \- isPowerSaving : TRUE if the client wants the device to save power, FALSE if not
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetClientPowerSave(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _out_ XBOOL * pIsPowerSaving                /* \XRPC OUT */ );
/*!<
  \Description: Get the device power-save requirement of a registered client.
  \Parameters: 
      \- hClient : client handle
	  \- device : device id
      \- pIsPowerSaving : pointer to return the client power-save setting for the device
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL isPowerNeeded);
/*!<
  \Description: Set the device power requirement of a registered client.
  This call may cause the device to change its power state. The device manager decides
  the power up/down policy of a device according to the registered clients power need and
  power save settings.

  When the device is in power-save mode:
  If ANY of the registered clients sets isPowerNeeded = TRUE, then :
  - if the device is powered up it will not power down
  - if the device is not powered up it will start its power up sequence. The
  device state change is asynchronous. Before accessing the device the client
  must wait for a "power is on" state notification via its notify function.

  If ALL the registered components set isPowerNeeded = FALSE, the device will
  power down (after a possible timeout or other internal logic).

  \Parameters: 
      \- hClient : client handle
	  \- device : device id (or E_DEVICEMAN_DEVICE_ALL for all devices)
      \- isPowerNeeded : TRUE if the client needs device access, FALSE if not
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _out_ XBOOL * pIsPowerNeeded                /* \XRPC OUT */ );
/*!<
  \Description: Get the device power requirement of a registered client.
  \Parameters: 
      \- hClient : client handle
	  \- device : device id
      \- pIsPowerNeeded : pointer to return the client power requirement for the device
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_IsOtherClientsNeedPower(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
												   _in_ DEVICEMAN_DEVICE device,
												   _out_ XBOOL * pIsLast  /* \XRPC OUT */ );
/*!<
  \Description: Get whether if the current client is the only client requested the disk.
  \Parameters: 
      \- hClient : client handle
	  \- device : device id
      \- pIsLast : pointer to return if client is the last one.
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_SetPowerControl(_in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL isPowerControl);
/*!<
  \Description: set the device power control mode
  \Parameters: 
      \- device : device id (or E_DEVICEMAN_DEVICE_ALL for all devices)
      \- isPowerControl : TRUE if the device power control should be active, FALSE if not
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerControl(_in_ DEVICEMAN_DEVICE device,
												   _in_ XBOOL * pIsPowerControl                /* \XRPC IN */ );
/*!<
  \Description: get the device power control mode
  \Parameters: 
      \- device : device id
      \- pIsPowerControl : 
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerSaveMode(_in_ DEVICEMAN_DEVICE device,
										_out_ DEVICEMAN_POWER_SAVE * pPowerSaveMode            /* \XRPC OUT */ );
/*!<
  \Description: get the device current power save state
  \Parameters: 
      \- device : device id
      \- pPowerSaveMode : pointer to return the device current power save mode
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetPowerState(_in_ DEVICEMAN_DEVICE device,
										_out_ DEVICEMAN_POWER_STATE * pPowerState             /* \XRPC OUT */ );
/*!<
  \Description: get the device current power state
  \Parameters: 
      \- device : device id
      \- pPowerState : pointer to return the device current power state
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_WaitPowerState(_in_ DEVICEMAN_DEVICE device,
										 _in_ DEVICEMAN_POWER_STATE powerState);
/*!<
  \Description: wait for a specific power state of a device
  \Parameters: 
      \- device : device id
      \- powerState : power state to wait for
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_CommandStatusCallback(DEVICEMAN_CLIENT_HANDLE hClient,
												XUSHORT commandTag,
												DEVICEMAN_COMMAND_STATUS commandStatus);
/*!<
  \Description: Command Status callback from deviceman clients on execution
   of Disk Suspend Access command from deviceman before format
  \Parameters: 
      \- hClient : client Handle
      \- commandTag : Id of the client for unique identification
      \- commandStatus : status of command execution is Successful or failure 
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetLastDiskSpinDownTime( DEVICEMAN_DEVICE device, 
													XTIME *last_disk_spin_down );
/*!<
  \Description:To retrieve last disk spin down time in UTC.  
  \Parameters:
  	  \- device : device id	
      \- last_disk_spin_down : xtime struct param 
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DEVICEMAN_GetLastHDDFormatTime( DEVICEMAN_DEVICE device, 
												XTIME *last_HDD_format_time );
/*!<
  \Description:To retrieve last HDD Formatted time in UTC.  
  \Parameters:
  	  \- device : device id	
      \- last_HDD_format_time : xtime struct param 
  \Returns: DEVICEMAN_OK if ok, other status if error
\*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* _DEVICEMAN_H_ */
