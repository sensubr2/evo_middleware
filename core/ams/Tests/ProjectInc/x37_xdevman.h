#ifndef __TEM_XDEV_37__
#define __TEM_XDEV_37__

#ifdef XDEVMAN_LABRAT_BUILD
#include "x37_stubs.h"
#endif

typedef XULONG XDEVMAN_LOGICAL_DEVICE_HANDLE;  /*!< @brief unique device handle */

typedef XULONG XDEVMAN_USER_HANDLE; /*!< @brief unique device user */

#define XDEVMAN_ILLEGAL_HANDLE 0xFFFFFFFF /*!< @brief illegal device handle value */

#define XDEVMAN_MAX_DEVICES     8 /*!< @brief max allowed devices number */

#define XDEVMAN_MAX_USER_NAME_LENGTH 16 /*!< @brief max allowed user name length including null terminator */

#define XDEVMAN_MAX_DRIVE_LETTER_LENGTH 3 /*!< @brief max allowed drive letter length in format 'a:\0' */

typedef enum XDEVMAN_LOGICAL_DEVICE_TYPE_
{
	E_XDEVMAN_LOGICAL_DEVICE_TYPE_UNDEF = 0, /*!< @brief undefined device */

	E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, /*!< @brief device type to refer to all device types - must be the first enum value */

	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,  /*!< @brief Internal HDD */

	E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,  /*!< @brief External expansion HDD */

	E_XDEVMAN_LOGICAL_DEVICE_TYPE_LAST /*!< @brief enum last value */
} XDEVMAN_LOGICAL_DEVICE_TYPE;

typedef enum XDEVMAN_POWER_STATE_
{
	E_XDEVMAN_POWER_STATE_UNDEF, /*!< @brief device power is undefined*/
	
	E_XDEVMAN_POWER_STATE_ON,  /*!< @brief device power is on - it can be accessed */
	E_XDEVMAN_POWER_STATE_SAVE,  /*!< @brief device entered in to power saving mode - it can NOT be accessed */

	E_XDEVMAN_POWER_STATE_LAST /*!< @brief enum last value */
} XDEVMAN_POWER_STATE;

typedef enum XDEVMAN_EXCLUSIVE_STATE_
{
	E_XDEVMAN_EXCLUSIVE_UNDEF, /*!< @brief device exclusive state is undefined */

	E_XDEVMAN_EXCLUSIVE_FREE,  /*!< @brief device is free - it can be accessed */
	E_XDEVMAN_EXCLUSIVE_BUSY,  /*!< @brief device is busy - it can NOT be accessed */

	E_XDEVMAN_EXCLUSIVE_LAST /*!< @brief enum last value */
} XDEVMAN_EXCLUSIVE_STATE;

typedef enum XDEVMAN_DISK_ACTIVATION_STATE_
{
	XDEVMAN_DISK_ACTIVATION_STATE_UNDEF,  /*!< @brief device activation state is undefined */

	XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED,  /*!< @brief device is disconnected */
	XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED,  /*!< @brief device is connected */
	XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT,  /*!< @brief device is connected, mounted, but uses unsupported format*/
	XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED,  /*!< @brief device is connected, mounted and formatted */
	XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE,  /*!< @brief device activation succesfully finished */

	XDEVMAN_DISK_ACTIVATION_STATE_LAST  /*!< @brief enum last value */
} XDEVMAN_DISK_ACTIVATION_STATE;

typedef enum XDEVMAN_DEVICE_NEED_
{
	XDEVMAN_DEVICE_NEED_UNDEF, /*!< @brief device need is undefined */
	XDEVMAN_DEVICE_NEED_NONE,	/*!< @brief device is not needed */
	XDEVMAN_DEVICE_NEED_SHARE,	/*!< @brief device is not needed for shared access*/
	XDEVMAN_DEVICE_NEED_EXCLUSIVE, /*!< @brief device is not needed for exclusive access*/

	XDEVMAN_DEVICE_NEED_LAST /*!< @brief enum last value */
}XDEVMAN_DEVICE_NEED;

typedef struct XDEVMAN_DISK_STATES_
{
	XDEVMAN_POWER_STATE PowerState; /*!< @brief device power state */
	XDEVMAN_EXCLUSIVE_STATE ExclusiveState; /*!< @brief exclusive use state */
	XDEVMAN_DISK_ACTIVATION_STATE ActivationState; /*!< @brief device activation state */

}XDEVMAN_DISK_STATES;

typedef union XDEVMAN_STATES_SPEC_
{	
	XDEVMAN_DISK_STATES DiskStates; /*!< @brief disk device states */
}XDEVMAN_STATES_SPEC;

typedef struct XDEVMAN_LOGICAL_DEVICE_DISK_INFO_
{
	XCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]; /*!< @brief drive letter */
	XCHAR diskLabel[XTV_DISK_LABEL_LENGTH];	/*!< @brief a unique disk label */
}XDEVMAN_LOGICAL_DEVICE_DISK_INFO;
 
typedef union XDEVMAN_LOGICAL_DEVICE_SPEC_
{
	XDEVMAN_LOGICAL_DEVICE_DISK_INFO diskInfo;	/*!< @brief disk device information */
}XDEVMAN_LOGICAL_DEVICE_SPEC;
 
typedef struct XDEVMAN_LOGICAL_DEVICE_INFO_
{
	XDEVMAN_LOGICAL_DEVICE_TYPE deviceType;	/*!< @brief defines device type */
	XDEVMAN_STATES_SPEC DeviceStates;	/*!< @brief defines device states */
	XDEVMAN_LOGICAL_DEVICE_SPEC deviceSpec;	/*!< @brief represents logical device specific info */
}XDEVMAN_LOGICAL_DEVICE_INFO;


typedef union XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_VALUE
{
    XCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]; /*!< @brief drive letter */
    XCHAR diskLabel[XTV_DISK_LABEL_LENGTH]; /*!< @brief a unique disk label */
}XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_VALUE;
 
typedef enum _XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE
{
    E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_NONE, /*!< @brief search criteria is not defined */
    E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER,/*!< @brief search criteria is drive letter */
    E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL,/*!< @brief search criteria is label/disk label */
    E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LAST/*!< @brief search criteria - last value */
}XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE;
 
typedef struct _XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO
{
    XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE key; /*!< @brief search criteria*/
    XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_VALUE value; /*!< @brief search value */
}XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO;

typedef enum _XDEVMAN_PROCESS_TYPE
{
    E_XDEVMAN_PROCESS_TYPE_NONE, /*!< @brief device process type is undefined */
    E_XDEVMAN_PROCESS_TYPE_FORMAT, /*!< @brief device process type is format*/
    E_XDEVMAN_PROCESS_TYPE_LAST /*!< @brief enum last value */
}XDEVMAN_PROCESS_TYPE;

typedef struct _XDEVMAN_PROCESS_FORMAT_DATA
{
	XBOOL bRebootRequired;/*!< @brief XTRUE if reboot required after forwat, XFALSE otherwise */
}XDEVMAN_PROCESS_FORMAT_DATA;

typedef union _XDEVMAN_PROCESS_DATA
{
	XDEVMAN_PROCESS_FORMAT_DATA formatData;/*!< @brief format process data */
}XDEVMAN_PROCESS_DATA;

typedef struct _XDEVMAN_PROCESS_INFO
{
	XDEVMAN_PROCESS_TYPE type;/*!< @brief device process type  */
	XDEVMAN_PROCESS_DATA data;/*!< @brief data required for the given process type */
}XDEVMAN_PROCESS_INFO;
 
#define E_XDEVMAN_NOTIFY_POWER_STATE_CHANGED ((XNOTIFY_TYPE)391) /*!< @brief The device power state changed.
												@id Logical device handle
							 					@payload unsigned_short_val[0] :old power state
														unsigned_short_val[1] :new power state
 							 					@group #F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS  */
#define E_XDEVMAN_NOTIFY_EXCLUSIVE_STATE_CHANGED ((XNOTIFY_TYPE)392) /*!< @brief The device exclusive state changed.
												@id Logical device handle
							 					@payload unsigned_short_val[0] :old exclusive state
														unsigned_short_val[1] :new exclusive state
 							 					@group #F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS  */

#define E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED ((XNOTIFY_TYPE)393) /*!< @brief The device activation state changed.
												@id Logical device handle
							 					@payload unsigned_short_val[0] :old activation state
														unsigned_short_val[1] :new activation state
 							 					@group #F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS  */

#define XDEVMAN_ERR_NOT_FOUND			X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_NO_MATCH,"")
#define XDEVMAN_ERR_NOT_SUPPORTED		X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_NOT_SUPPORTED,"")
#define XDEVMAN_ERR_INVALID_PARAM		X_ERR_CREATE(_COMP_ID_DEVICEMAN, XSTATUS_INVALID_PARAMS,"")


/*===========================================================================*/
/**  @brief Adds a device user.
  *
  *	 The function adds a device user to the list of device manager users if 
  *	 one does not exist yet. If a user with the same name exists already, then 
  *  the existing handle will be returned
  *
  *  @param[in] pcUserName User name {SIZENULL SIZECONST(XDEVMAN_MAX_USER_NAME_LENGTH)}
  *  @param[in] deviceType Type of device the user is interested in. If the given type 
  *  is E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL then notifications on all types of devices will be received
  *  @param[out] phDeviceUser Device user handle assigned to the user 
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  *
  *  @see XDEVMAN_AddDevicesNativeUser
  *  @see XDEVMAN_RemoveDevicesUser
  */
XSTATUS XDEVMAN_AddDevicesUser(XCHAR* pcUserName /* \XRPC IN SIZECONST(XDEVMAN_MAX_USER_NAME_LENGTH) */, 
							   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
							   XDEVMAN_USER_HANDLE* phDeviceUser /* \XRPC OUT */); 

/*===========================================================================*/
/**  @brief Removes a device user.
  *
  *	 The function removes the given user for a given device type.  
  *	 If it is the last device type used by user, then the hDeviceUser will be 
  *	 released also. All of the device types can be removed 
  *	 by E_XDEVMAN_DEVICE_TYPE_ALL enum value 
  *
  *  @param[in] hDeviceUser User handle {HANDLE}
  *  @param[in] deviceType Type of device the user is not interested in more. If the given type 
  *  is E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL then the user will be removed completely
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  *
  *  @see XDEVMAN_AddDevicesUser
  *  @see XDEVMAN_AddDevicesNativeUser
  */
XSTATUS XDEVMAN_RemoveDevicesUser(XDEVMAN_USER_HANDLE hDeviceUser, 
								XDEVMAN_LOGICAL_DEVICE_TYPE deviceType); 

/*===========================================================================*/
/**  @brief Returns the connected devices for the specified device type
  *
  *	 The function returns the connected devices for the specified device type.  
  *	 If E_XDEVMAN_DEVICE_TYPE_ALL device type is specified, then the devices of 
  *	 all types will be return ed in the list
  *
  *  @param[in] deviceType Device type user is interested in
  *  @param[out] phLDevices List of device handles of the specified device type{SIZECONST(XDEVMAN_MAX_DEVICES)}
  *  @param[out] pReturnedDevicesNum Number of actually returned devices
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  */
XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
									XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices /* \XRPC OUT */, 
									XUSHORT* pReturnedDevicesNum /* \XRPC OUT */); 

/*===========================================================================*/
/**  @brief Returns the device information for a given device handle
  *
  *  @param[in] hLDevice Device handle a user is interested in
  *  @param[out] pDeviceInfo Device information structure for the specified device
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  */
XSTATUS XDEVMAN_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo /* \XRPC OUT */);

/*===========================================================================*/
/**  @brief Returns the logical device handle according to the search parameters
  *
  *  @param[in] pInfo Search parameters for a logical device
  *  @param[out] phLDevice Logical device handle appropriated to the search criteria
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  */
XSTATUS XDEVMAN_FindLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo  /* \XRPC IN */, 
										XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice  /* \XRPC OUT */);

/*===========================================================================*/
/**  @brief Sets the device need by a user
  *
  *  @param[in] hDeviceUser Handle for a device user
  *  @param[in] hLDevice Handle for a device
  *  @param[in] deviceNeed the required device need value
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  */
XSTATUS XDEVMAN_SetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_DEVICE_NEED deviceNeed);

/*===========================================================================*/
/**  @brief Gets the device need for a user
  *
  *  @param[in] hDeviceUser Handle for a device user
  *  @param[in] hLDevice Handle for a device
  *  @param[out] pDeviceNeed The device need set for the device by the user
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  */
XSTATUS XDEVMAN_GetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_DEVICE_NEED* pDeviceNeed  /* \XRPC OUT */);

/*===========================================================================*/
/**  @brief Returns if the device is ready to be used by the user 
  *
  *  @param[in] hDeviceUser Handle for a device user
  *  @param[in] hLDevice Handle for a device
  *  @param[out] pIsReady Returns XTRUE if device is ready to be used, XFALSE otherwise
  *
  *  @return returns X_OK if completed successfully, other status value if error occurred 
  */
XSTATUS XDEVMAN_DeviceIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser,
									 XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
									 XBOOL* pIsReady  /* \XRPC OUT */);

/*===========================================================================*/
/**  @brief Executes the requested process 
  *
  *  @param[in] hDevice Handle for a device
  *  @param[in] pProcessInfo Requested process information
  *
  *  @return returns X_OK if completed successfully, 
  *  XDEVMAN_ERR_NOT_SUPPORTED if process is not supported by device
  *  XDEVMAN_ERR_NOT_FOUND if supplied device handle does not exist
  *  other status value if another error occurred 
  */
XSTATUS XDEVMAN_RunProcess(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
						   XDEVMAN_PROCESS_INFO* pProcessInfo  /* \XRPC IN*/);

#endif /* __TEM_XDEV_37__*/

