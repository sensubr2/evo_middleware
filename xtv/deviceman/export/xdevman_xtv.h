/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _XDEVMAN_XTV_H_
#define _XDEVMAN_XTV_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "x37_xdevman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief Client ID when client registers with deviceman*/
typedef XULONG	XDEVMAN_CLIENT_ID;

/** @brief State type changed in the device manager. */
typedef enum XDEVMAN_STATE_TYPE_
{
	XDEVMAN_STATE_TYPE_UNDEF,/*!< @brief The enum undefined value. */
	XDEVMAN_STATE_TYPE_NEED,/*!< @brief Device need state changed. */
	XDEVMAN_STATE_TYPE_POWER,/*!< @brief Device power state changed. */
	XDEVMAN_STATE_TYPE_ACTIVATION,/*!< @brief Device activation state changed. */
	XDEVMAN_STATE_TYPE_ERROR, /*!< @brief An error occured in the device. */
	XDEVMAN_STATE_TYPE_DISK_SUSPEND, /*!< @brief device was suspended. */
	XDEVMAN_STATE_TYPE_RELEASE_DISK,/*!< @brief device should be released*/
	XDEVMAN_STATE_TYPE_LAST/*!< @brief The enum last value. */
}XDEVMAN_STATE_TYPE;

/** @brief Defines possible power save modes */

typedef enum XDEVMAN_POWER_SAVE_MODE_
{
	E_XDEVMAN_POWER_SAVE_MODE_UNDEF, /*!< @brief Device power save mode is undefined */
	
	E_XDEVMAN_POWER_SAVE_MODE_ON,  /*!< @brief Device power save mode is on - the device can enter power save mode, when no users request it */
	E_XDEVMAN_POWER_SAVE_MODE_OFF,  /*!< @brief Device power save mode is off - the device cannot enter power save mode also when there are not requests from users to the device */

	E_XDEVMAN_POWER_SAVE_MODE_LAST /*!< @brief Enum last value */
} XDEVMAN_POWER_SAVE_MODE;

/** @brief Defines possible file system supported */
typedef enum XDEVMAN_FILE_SYSTEM_TYPE_
{
	XDEVMAN_FILE_SYSTEM_TYPE_UNSUPPORTED = -1,/*!< @brief Logical Device has unsupported File System */	
	XDEVMAN_FILE_SYSTEM_TYPE_XTVFS =0x00,/*!< @brief Logical Device has XTV File System */
	XDEVMAN_FILE_SYSTEM_TYPE_EXT2,	/*!< @brief Logical Device has EXT2 File System */
	XDEVMAN_FILE_SYSTEM_TYPE_EXT3,	/*!< @brief Logical Device has EXT3 File System */	
	XDEVMAN_FILE_SYSTEM_TYPE_EXT4,	/*!< @brief Logical Device has EXT4 File System */
	XDEVMAN_FILE_SYSTEM_TYPE_FAT32,	/*!< @brief Logical Device has FAT32 File System */
	XDEVMAN_FILE_SYSTEM_TYPE_LAST	/*!< @brief Enum Last Value */
	
} XDEVMAN_FILE_SYSTEM_TYPE;


/*===========================================================================*/
/**  @brief Callback function is called by XDEVMAN when appropriate event happens {ASYNC}
  *
  *  @param[in] hDevice Handle for a device {HANDLE}
  *  @param[in] eStateType Type of changed state
  *  @param[in] oldState Old state value 
  *  @param[in] newState New state value 
  *  @param[in] nData User supplied data 
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  *
  *  @see XDEVMAN_AddDevicesNativeUser
  */
typedef void (*XDEVMAN_NATIVE_USER_CALLBACK)(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, 
											 XDEVMAN_STATE_TYPE eStateType,
											 XUSHORT oldState,
											 XUSHORT newState,
											 XULONG nData);

/*===========================================================================*/
/**  @brief Callback function is called by XDEVMAN when appropriate event happens {ASYNC}
  *
  *  @param[in] client_id  provided by deviceman while registering
  *  @param[in] dev_type Type of device for which cb is provided
  *  @param[in] event State of the device i.e. connected/disconnected 
  *  @param[in] event_data Misc Data given to users 
  *  
  *  @see XDEVMAN_RegisterClientCallback
  */

/** @brief Deviceman invokes the callback function when an update available for registered device type */
typedef void (*XDEVMAN_NOTIFY_CALLBACK) ( _in_ XDEVMAN_USER_HANDLE user_handle,
                                          _in_ XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE dev_type,
                                          _in_ XDEVMAN_DISK_ACTIVATION_STATE event,
                                          _in_ void *event_data);   

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Request the component initialization.
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  *
  *  @see XDEVMAN_Term
  */
XSTATUS XDEVMAN_Init(void);

/*===========================================================================*/
/**  @brief Request the component termination.
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  *
  *  @see XDEVMAN_Init
  */
XSTATUS XDEVMAN_Term(void);

/*===========================================================================*/
/**  @brief Adds a native device user.
  *
  *	 The function adds a device user to the list of device manager users if 
  *	 one does not exist yet. If a user with the same name exists already, then 
  *  the existing handle will be returned
  *
  *  @param[in] pcUserName User name {SIZENULL SIZECONST(16)}
  *  @param[in] deviceType Type of device the user is interested in. If the given type 
  *  is E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL then notifications on all types of devices will be received
  *  @param[in] cbkNotify Callback function pointer 
  *  @param[in] nUserData User supplied data
  *  @param[out] phDeviceUser Device user handle assigned to the user 
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  *
  *  @see XDEVMAN_NATIVE_USER_CALLBACK
  *  @see XDEVMAN_AddDevicesUser
  *  @see XDEVMAN_RemoveDevicesUser
  */
  XSTATUS XDEVMAN_AddDevicesNativeUser(XCHAR* pcUserName, 
									 XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,  
									 XDEVMAN_NATIVE_USER_CALLBACK cbkNotify, 
									 XULONG nUserData,
									 XDEVMAN_USER_HANDLE* phDeviceUser); 

/*===========================================================================*/
/**  @brief Waits for device is ready for a given user 
  *
  *  @param[in] hDeviceUser Handle for a device user
  *  @param[in] hLDevice Handle for the requested device
  *  @param[in] nTimeout Maximum time in milliseconds to wait for the device, 
				if is set to XDEVMAN_TIMEOUT_INFINITE, then wait until device 
				is ready for user.
  *
  *  @return returns X_OK if completed successfully, 
  *  XDEVMAN_ERR_NOT_REACHABLE the condition cannot be reached with current settings
  *  XDEVMAN_ERR_TIMEOUT timeout is reached before the device is ready
  *  XDEVMAN_ERR_INVALID_PARAM invalid parameter is supplied to the function
  *  XDEVMAN_ERR_TERMINATING device manager is being terminated
  *  XDEVMAN_ERR_NOT_FOUND device was not found or was released during for wait process
  *  other status value if another error occurred 
  */
XSTATUS XDEVMAN_WaitForDeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser,
											XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
											XULONG nTimeout);

/*===========================================================================*/
/**  @brief Sets minimum interval between two disk short tests.
  *
  *  @param[in] nDSTInterval DST interval in seconds 
  *
  *  @return returns X_OK status
  */
  XSTATUS XDEVMAN_SetDSTInterval(XULONG nDSTInterval);

/*===========================================================================*/
/**  @brief Sets the device power save mode
  *
  *  @param[in] hLDevice Handle for a device
  *  @param[in] powerSaveMode Power save mode requested for the device 
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *  @see @ref XDEVMAN_POWER_SAVE_MODE
  */
XSTATUS XDEVMAN_SetPowerSaveMode(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
								 XDEVMAN_POWER_SAVE_MODE powerSaveMode);

/*===========================================================================*/
/**  @brief To Add a native client with deviceman
  *
  *  @param[in] pcUserName Client Name
  *  @param[out] client_id ID return to clients on register with devman  
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *  @see @ref XDEVMAN_AddDevicesNativeUser
  */

XSTATUS  XDEVMAN_AddNativeClient( _in_ XCHAR* pcUserName,_out_ XDEVMAN_CLIENT_ID *client_id );

/*===========================================================================*/
/**  @brief Allows clients to regiter the callback function
  *
  *  @param[in] client_id Provided by deviceman while registering
  *  @param[in] device_mask ype of device for which cb is provided 
  *  @param[in] Callback function pointer		
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *  
  */

/** @brief function which allows clients to regiter the callback function with deviceman */
XSTATUS  XDEVMAN_RegisterClientCallback( _in_ XDEVMAN_CLIENT_ID client_id,
													  _in_ XDEVMAN_PHYSICAL_DEVICE_BUS_TYPE device_mask,
													  _in_ XDEVMAN_NOTIFY_CALLBACK cbkNotify );


#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND)
/*Allows client to start DeviceConnectionTimer. On timer expiry Engine is notified if no disk is detected*/
PUBFUNC XSTATUS XDEVMAN_DeviceConnectionTimer_Start( void );
#endif

/*===========================================================================*/
/**  @brief Request the Connection Manager initialization.
  *
  *  @return returns XSTATUS_OK if completed successfully, other status value if error occurred 
  */
XSTATUS XDEVMAN_INIT_ConMgr(void);

#endif /*_XDEVMAN_XTV_H_*/

