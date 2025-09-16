/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XINIT 37 part of the API.

\*****************************************************************************/

#ifndef _X37_INIT_H
#define _X37_INIT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "x37_xdevman.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#define	XINIT_BG_TASK_PRIORITY			X_NDS_OS_PRIORITY_93
#endif
#define     E_XINIT_NOTIFY_RECOVERY_PASSED ((XNOTIFY_TYPE)405) /*!< @brief recovery of XTV passed.
									    @id recovery of XTV passed
									    @payload No additional information
									   	@group */
#define     E_XINIT_NOTIFY_RECOVERY_FAILED ((XNOTIFY_TYPE)406) /*!< @brief recovery of XTV failed.
									    @id The recovery of XTV failed
									    @payload 
									   	@group   */

/*************************************************************************************************/
/*XTVFS initialization reports the following errors but previously XINIT
maps them all to only one error 'DISK FAILURE' and passes on to Engine.
As requested for TRUEVISION project, creating defines to expose all possible error codes*/

#define XSTATUS_XTVFS_ERROR 		 	((XSTATUS)82)  /*!< @brief   The function is failed because of operation failure*/
#define XSTATUS_XTVFS_ARGUMENT 		((XSTATUS)83)  /*!< @brief   The function is failed of wrong function parameters*/
#define XSTATUS_XTVFS_DEVICE 		   ((XSTATUS)84)  /*!< @brief   The function is failed because of wrong drive or no valid disk present*/
#define XSTATUS_XTVFS_BADDIR 		   ((XSTATUS)85)  /*!< @brief   The function is failed of directory structure corrupted*/
#define XSTATUS_XTVFS_HARDWARE 		((XSTATUS)86)  /*!< @brief   The function is failed of hardware error*/
#define XSTATUS_XTVFS_PARTITION 		((XSTATUS)87)  /*!< @brief   The function is failed of partition table error*/



/*************************************************************************************************/


/* Possible XINIT FSM states */
typedef enum XINIT_STATE_
{
	/* Idle state */
	E_XINIT_STATE_NONE = 0,
	
	/* Live-viewing is now being initialized */
	E_XINIT_STATE_INITIALIZING_LIVE,

	/* Live is initialized (XTV might still waiting for time to arrive) */
	E_XINIT_STATE_LIVE_INITIALIZED,

	/* Live mode steady state (after time arrived) */
	E_XINIT_STATE_LIVE_MODE,
	
	/* Live initialization failed (fatal error) */
	E_XINIT_STATE_LIVE_FAILED,
	
	/* PVR is now being initialized */
	E_XINIT_STATE_INITIALIZING_PVR,
	
	/* PVR is initialized (XTV might still waiting for time/SI-info to arrive) */
	E_XINIT_STATE_PVR_INITIALIZED,
	
	/* PVR mode steady state (after time arrived) */
	E_XINIT_STATE_PVR_MODE,

	/* PVR functionality is now being disabled (usually as a result of disconnecting the PVR-disk) */
	E_XINIT_STATE_DISABLING_PVR,

	/* Recovery state */
	E_XINIT_STATE_DATA_RECOVERY,
	
	/* Recovery failed state */
	E_XINIT_STATE_RECOVERY_FAILED,

	/* Reboot is needed to get to LIVE/PVR state again */
	E_XINIT_STATE_REBOOT_REQUEST,

	/* system terminated */
	E_XINIT_STATE_TERMINATED,

	/* Non-PVR mode steady state - used for backward compatibility only */
	E_XINIT_STATE_NON_PVR_MODE,

	E_XINIT_STATE_LAST
} XINIT_STATE;


#ifdef XTVSER_CONFIG_MW_OPENTV
/* Possible XINIT events */
typedef enum XINIT_EVENT_
{
	E_XINIT_EVENT_NONE = 0,

	/* Time is available in the system */
	E_XINIT_EVENT_TIME_AVAILABLE,
	
	E_XINIT_EVENT_LAST
} XINIT_EVENT;
#endif

/* Possible PVR-statuses */
typedef enum XINIT_PVR_STATUS_
{
	/* no PVR status is available */
	E_XINIT_PVR_STATUS_NONE = 0,
	
	/* PVR mode is active */
	/* payload = 0 */
	E_XINIT_PVR_STATUS_ACTIVE,

	/* The last connected device, which is already permitted by EPG, has no PVR capabilities, 
	and hence, PVR functionality was not started. */
	/* payload = logical_device handle (XDEVMAN_LOGICAL_DEVICE_HANDLE)*/
	E_XINIT_PVR_STATUS_NON_PVR_DISK,

	/* PVR initialization started but failed (recovery process might be started or not) */
	/* payload = 0 */
	E_XINIT_PVR_STATUS_INITIALIZATION_FAILED,

	/* Termination of PVR functionality was completed.
	PVR terminated due to orderly disconnection of the PVR’s disk */ 
	/* payload = logical device handle (on the disconnected device) (XDEVMAN_LOGICAL_DEVICE_HANDLE)*/	
	E_XINIT_PVR_STATUS_ORDERLY_TERMINATED,

	/* Termination of PVR functionality was completed.
	PVR terminated due to disorderly disconnection of the PVR’s disk */ 
	/* payload = logical device handle (on the disconnected device) (XDEVMAN_LOGICAL_DEVICE_HANDLE)*/	
	E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED,

	/* The asynchronous XINIT_RemoveDevice function was completed successfully. The device can now be manually disconnected. */
	/* payload = physical device handle of the disconnected device (XDEVMAN_PHYSICAL_DEVICE_HANDLE) */	
	E_XINIT_PVR_STATUS_REMOVE_DEVICE_PASSED,

	/* The asynchronous XINIT_RemoveDevice function was completed with errors. */
	/* payload = physical device handle of the disconnected device (XDEVMAN_PHYSICAL_DEVICE_HANDLE) */	
	E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED,

	/* A device with PVR-capabilities connected, but PVR mode is currently disabled (hot plugging is not fully supported…) */ 
	/* payload = 0 */
	E_XINIT_PVR_STATUS_DISABLED,

	E_XINIT_PVR_STATUS_LAST
} XINIT_PVR_STATUS;


/* For backward compatibility - old states notifications */
#define E_XINIT_STATE_INITIALIZING	((XINIT_STATE)E_XINIT_STATE_INITIALIZING_PVR)	/*!< @brief ongoing init state. */
#define E_XINIT_STATE_INITIALIZED	((XINIT_STATE)E_XINIT_STATE_PVR_INITIALIZED)	/*!< @brief initialization of live+pvr finished */


/****************************************************************************
	\XINIT commands definitions
*****************************************************************************/
/** @brief system-modes */
typedef enum XINIT_MODE_ 
{
    E_XINIT_MODE_UNDEF = 0, 		/*!< @brief Undefined value*/

	E_XINIT_MODE_LIVE = 0x01,	/*!< @brief Live-viewing mode. */

	E_XINIT_MODE_PVR = 0x02,		/*!< @brief PVR mode - PVR functionality is enabled. */
	
	E_XINIT_MODE_PDL = 0x04,		/*!< @brief PDL mode - PDL functionality is enabled. */
	
	E_XINIT_MODE_DB = 0x08,		/*!< @brief DB mode – DB is available. */

	E_XINIT_MODE_eHDD = 0x10	/*!< @brief External disk is available. */

} XINIT_MODE;

/** @brief Bitwise OR of the #XINIT_MODE values */
typedef XULONG XINIT_MODE_BITMASK;

/* XTV current supported modes */ 
#define XINIT_MODE_LIVE_ONLY        	((XINIT_MODE)E_XINIT_MODE_LIVE)
#define XINIT_MODE_FULL_PVR         	(((XINIT_MODE)E_XINIT_MODE_LIVE) | ((XINIT_MODE)E_XINIT_MODE_PVR) | ((XINIT_MODE)E_XINIT_MODE_PDL) | ((XINIT_MODE)E_XINIT_MODE_DB))
#define XINIT_MODE_LIVE_AND_DB 		    (((XINIT_MODE)E_XINIT_MODE_LIVE) | ((XINIT_MODE)E_XINIT_MODE_DB))
#define XINIT_MODE_eHDD				((XINIT_MODE)E_XINIT_MODE_eHDD)

/** @brief reasons for stopping a device */
typedef enum XINIT_STOP_DEVICE_REASON_
{
    E_XINIT_STOP_REASON_UNDEF = 0, 				/*!< @brief Undefined reason*/

	E_XINIT_STOP_REASON_ORDERLY_DISCONNECTION,		/*!< @brief The device is orderly disconnected */

	E_XINIT_STOP_REASON_UNORDERLY_DISCONNECTION,		/*!< @brief The device unorderly disconnected */

    E_XINIT_STOP_REASON_LAST 						/*!< @brief Dummy last value. */
} XINIT_STOP_DEVICE_REASON;


/** @brief Unique Xinit user */
typedef XULONG XINIT_USER_HANDLE;

#define XINIT_ILLEGAL_HANDLE 0xFFFFFFFF /*!< @brief Illegal handle value */

#define XINIT_MAX_CLIENT_NAME_LENGTH 16 /*!< @brief Max allowed client name length including null terminator */


/**  @brief The XINIT_COMMAND_ENTERING_MODE_FUNC function is called by Xinit before/after changing XTV-mode.
  *		In case the XTV-mode is upgraded (i.e. none-mode to live-mode, live-mode to pvr-mode, etc.) - this function is called 
  *			AFTER XTV actually changes its mode.
  *		In case the XTV-mode is degraded (i.e. pvr-mode to live-mode, etc.) - this function is called 
  *			BEFORE XTV actually changes its mode.
  *
  *  @param[in] mode			The new mode of XTV. bitmask of XINIT_MODE values.
  *  @param[in] user_data		User data that was registered for this client.
  *  @return #XSTATUS_OK			Upon successful completion.
  *	 @return #XSTATUS_ASYNCHRONOUS	if the operation is asynchronous. in this case, the client should call XINIT_ClientEnteredMode function when the operation completes.
  *  @return Other #XSTATUS value	if an error occurred.
  *
  *  @see XINIT_ClientEnteredMode
 */
typedef XSTATUS (* XINIT_COMMAND_ENTERING_MODE_FUNC) /* \XRPC_CB ASYNC */ 
	(XINIT_MODE_BITMASK				mode,
	 XULONG							user_data);


/**  @brief The XINIT_COMMAND_STOP_DEVICE_ACTIVITY_FUNC function is called by Xinit on device-disconnection.
  *		In case of orderly removal of device - this function is called BEFORE XTV stops activity on this device.
  *		In case of unorderly removal of device - TBD.
  *
  *  @param[in] hPDevice		The stopped device.
  *  @param[in] reason			The reason for stopping the device.
  *  @param[in] user_data		User data that was registered for this client.
  *  @return #XSTATUS_OK			Upon successful completion.
  *	 @return #XSTATUS_ASYNCHRONOUS	if the operation is asynchronous. in this case, the client should call XINIT_ClientStoppedDevice when the operation completes.
  *  @return Other #XSTATUS value	if an error occurred.
  *
  *  @see XINIT_ClientStoppedDevice
  */
typedef XSTATUS (* XINIT_COMMAND_STOP_DEVICE_ACTIVITY_FUNC) /* \XRPC_CB ASYNC */
	(XDEVMAN_PHYSICAL_DEVICE_HANDLE	hPDevice,
	 XINIT_STOP_DEVICE_REASON		reason,
	 XULONG							user_data);


/** @brief Command-callbacks struct per client */
typedef struct XINIT_COMMAND_FUNCS_ {
    XINIT_COMMAND_ENTERING_MODE_FUNC		entering_mode_func;
    XINIT_COMMAND_STOP_DEVICE_ACTIVITY_FUNC stop_device_activity_func;
} XINIT_COMMAND_FUNCS;


/** @brief State change callback function {ASYNC}
 	@param[in] new_init_state New init state
 	@param[in] user_data User data for that callback.
	@return #XSTATUS_OK             Upon successful completion.
	@return Other #XSTATUS value if an error occurred.
 */
typedef XSTATUS (* XINIT_STATE_NOTIFY_FUNC) /* \XRPC_CB ASYNC */ (XINIT_STATE new_init_state, XULONG user_data);

/** @brief Recovery finish status callback function {ASYNC}
 	@param[in] the recovery finishing status
 	@param[in] user_data User data for that callback.
	@return #XSTATUS_OK             Upon successful completion.
	@return Other #XSTATUS value if an error occurred.
 */
typedef XSTATUS (* XINIT_RECOVERY_STATUS_NOTIFY_FUNC) /* \XRPC_CB ASYNC */ (XNOTIFY_TYPE recovery_finish_status, XULONG user_data);

/** @brief PVR-status callback function {ASYNC}
 	@param[in] pvr_status 	Last saved PVR status 
	@param[in] payload		Info related to the PVR status (see comments in XINIT_PVR_STATUS type declaration)
 	@param[in] user_data 		User data for that callback.
	@return #XSTATUS_OK      Upon successful completion.
	@return Other #XSTATUS value if an error occurred.
 */
typedef XSTATUS (* XINIT_PVR_STATUS_NOTIFY_FUNC) /* \XRPC_CB ASYNC */ (XINIT_PVR_STATUS pvr_status, XULONG payload, XULONG user_data);
#ifdef XTVSER_CONFIG_MW_OPENTV
/** @brief Event-notification callback function {ASYNC}
 	@param[in] new_init_event New init event
 	@param[in] user_data User data for that callback.
	@return #XSTATUS_OK             Upon successful completion.
	@return Other #XSTATUS value if an error occurred.
 */
typedef XSTATUS (* XINIT_EVENT_NOTIFY_FUNC) /* \XRPC_CB ASYNC */ (XINIT_EVENT new_init_event, XULONG user_data);
#endif
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/** @brief Registers state notification function.
    @param[in] notify_func Function to register.
    @param[in] user_data Client data for that function.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_RegisterStateNotifyFunc(_in_ XINIT_STATE_NOTIFY_FUNC notify_func, _in_ XULONG user_data ) ;
/*===========================================================================*/

/** @brief Registers state notification function.
    @param[in] notify_func Function to register.
    @param[in] user_data Client data for that function.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_RegisterRecoveryNotifyFunc(_in_ XINIT_RECOVERY_STATUS_NOTIFY_FUNC notify_func, _in_ XULONG user_data ) ;
/*===========================================================================*/

#ifdef XTVSER_CONFIG_MW_OPENTV
/*===========================================================================*/
/** @brief Registers event notification function.
    @param[in] notify_func Function to register.
    @param[in] user_data Client data for that function.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_RegisterEventNotifyFunc(_in_ XINIT_EVENT_NOTIFY_FUNC notify_func, _in_ XULONG user_data ) ;
/*===========================================================================*/
#endif
/*===========================================================================*/
/** @brief Registers pvr-status notification function.
    @param[in] notify_func Function to register.
    @param[in] user_data Client data for that function.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_RegisterPvrStatusNotifyFunc(_in_ XINIT_PVR_STATUS_NOTIFY_FUNC notify_func, _in_ XULONG user_data ) ;
/*===========================================================================*/

/*===========================================================================*/
/** @brief This function registers command-functions for a client, that will be called by Xinit when relevant.
		If a user with the same name exists already, then the existing handle will be returned.
		While registering new client with xinit, XINIT_MAX_CLIENTS value also needs be increased in xinit_int.h file.

	@param[in]	clientName		A client-name string {SIZENULL SIZECONST(16)} 
    @param[in]	command_funcs	A structure of callback-functions.
    @param[in]	user_data		Client data for that function.
	@param[out]	phXinitUser		Xinit user handle assigned to the user 
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_RegisterCommandFuncs(_in_ XCHAR* clientName/* \XRPC IN */, _in_ XINIT_COMMAND_FUNCS command_funcs, _in_ XULONG user_data, _out_ XINIT_USER_HANDLE* phXinitUser/* \XRPC OUT */) ;
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function unregisters command-functions of a client, by removing this client from the relevant callback-list.
  *
  *  @param[in] hXinitUser User handle {HANDLE}
  *
  *  @return Returns XSTATUS_OK if completed successfully; other status value if error occurred 
  *
  */
XSTATUS XINIT_UnregisterCommandFuncs(_in_ XINIT_USER_HANDLE hXinitUser);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function is called by the client when EnteringMode asynchronous operation is completed
  *
  *  @param[in] hXinitUser		The client's handle (received on registration). 
  *  @param[in] required_mode	The mode that was specified by Xinit in the last EnteringMode call. 
  *  @param[in] mode_status		The status of the EnteringMode operation.
  *
  */
XSTATUS XINIT_ClientEnteredMode(
			_in_	XINIT_USER_HANDLE		hXinitUser,
			_in_	XINIT_MODE_BITMASK 		required_mode,
			_in_	XSTATUS					mode_status);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function is called by the client when StopDeviceActivity asynchronous operation is completed
  *
  *  @param[in] hXinitUser		The client's handle (received on registration). 
  *  @param[in] stopped_device	Handle of the stopped device. 
  *  @param[in] stop_status		The status of the StopDeviceActivity operation (success or failure).
  *
  */
XSTATUS XINIT_ClientStoppedDevice(
			_in_	XINIT_USER_HANDLE				hXinitUser,
			_in_	XDEVMAN_PHYSICAL_DEVICE_HANDLE 	stopped_device,
			_in_	XSTATUS							stop_status);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Retrieves XTV system state.
    @param[out] pState XTV system state.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_GetState(_out_ XINIT_STATE *pState /* \XRPC OUT */) ;
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves XINIT's last pvr-status.
    @param[out] pStatus XINIT's last pvr-status.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_GetLastPvrStatus(_out_ XINIT_PVR_STATUS *pStatus /* \XRPC OUT */) ;
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves current XTV mode
		(In case a client missed commands-notifications due to late registration - this call can synchronize
		the client with the current XTV mode).

    @param[out] pMode XTV current mode.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_GetCurrentMode(_out_ XINIT_MODE_BITMASK *pMode /* \XRPC OUT */) ;
/*===========================================================================*/


/*===========================================================================*/
/** @brief Prepares the XTV for a device-removal (if needed - moves all XTV components from PVR mode to LIVE mode), 
	and finally, notifies XDEVMAN to disconnect the device.
	This function is called by EPG when the user asks to disconnect a device (orderly disconnection).
    @param[in] hPDevice The physical device that is about to be disconnected.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_RemoveDevice(_in_ XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Shutdown the XTV.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_XTV_Shutdown(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief To enable FULL PVR or Enternal HDD usage. 
	mode - XINIT_MODE_FULL_PVR triggersto initialize PVR-mode, as soon as a device with PVR-capabilities is connected.
		This function should be called by EPG on its init time (before EPG registers to XDEVMAN), 
		in case XTVSER_FEATURE_FAST_BOOT is defined.
		This call does not trigger PVR_mode, but only enable it theoretically, as a future possible consequence of device-connection. 
		This call is needed for synchronization between tasks: for fast-boot, EPG should notify Xinit that it is running (by this call) 
		before Xinit starts PVR-mode initialization. Even if a PVR-device is already connected (e.g. an internal-disk on a PVR box), Xinit
		will not start PVR-mode initialization before this function is called by EPG.
	mode - XINIT_MODE_eHDD enable usage of External HDD by XTV. this should be called for, when an External Disk is conencted and ready to use.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_EnableMode(_in_ XINIT_MODE_BITMASK mode, _in_ XBOOL enable);
/*===========================================================================*/

/*===========================================================================*/

/** @brief Enable XTV to initialize PVR-mode, as soon as a device with PVR-capabilities is connected.
	This function should be called by EPG on its init time (before EPG registers to XDEVMAN), 
	in case XTVSER_FEATURE_FAST_BOOT is defined.
	This call does not trigger PVR_mode, but only enable it theoretically, as a future possible consequence of device-connection. 
	This call is needed for synchronization between tasks: for fast-boot, EPG should notify Xinit that it is running (by this call) 
	before Xinit starts PVR-mode initialization. Even if a PVR-device is already connected (e.g. an internal-disk on a PVR box), Xinit
	will not start PVR-mode initialization before this function is called by EPG.
    @return XSTATUS_OK if everything is OK.
*/
XSTATUS XINIT_EnablePvrMode(void);
/*===========================================================================*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
/*===========================================================================*/

/** @brief device Access stopped callback,
	Xinit calls function DBP_StopDeviceActivity() on receiving XDEVMAN_STATE_TYPE_DISK_SUSPEND event.
	This function should be called by data provider once stopped HDD access,
	On this callback xinit should notify to Device Manager to contiue disk suspend operation (format).
	@param[in] old_state.
*/
void XINIT_DeviceAccessStoppedCallback (_in_ XUSHORT old_state);
/*===========================================================================*/
#endif /*XTVSER_FEATURE_EMD_SUPPORT*/

#endif /*_X37_INIT_H*/

