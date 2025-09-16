/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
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
#include "x37_xdevman.h"
#include "xdevman_xtv.h"

/**  @brief Returns the logical device handle according to the search parameters
  *
  *  @param[in] pInfo Search parameters for a logical device
  *  @param[out] phLDevice Logical device handle appropriated to the search criteria
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *  @see  #XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO
  */
XSTATUS XDEVMAN_FindLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo  /* \XRPC IN */, 
										XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice  /* \XRPC OUT */){

	*phLDevice = 777;
	return 0;
}

/**  @brief Adds a device user
  *
  *	 The function adds a device user to the list of Device Manager users if 
  *	 it does not exist yet. If a user with the same name exists already, then 
  *  the existing handle will be returned.
  *
  *  @param[in] pcUserName User name {SIZENULL SIZECONST(XDEVMAN_MAX_USER_NAME_LENGTH)}
  *  @param[in] deviceType Type of device requested. If the given type 
  *  is #E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, then notifications on all types of devices will be received.
  *  @param[out] phDeviceUser Device user handle assigned to the user 
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *
  *  @see XDEVMAN_AddDevicesNativeUser
  *  @see XDEVMAN_RemoveDevicesUser
  */
XSTATUS XDEVMAN_AddDevicesUser(XCHAR* pcUserName /* \XRPC IN SIZECONST(XDEVMAN_MAX_USER_NAME_LENGTH) */, 
							   XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
							   XDEVMAN_USER_HANDLE* phDeviceUser /* \XRPC OUT */){
	return 0;
}


/**  @brief Removes a device user
  *
  *	 The function removes the specified device type from the notification list for the specified user
  *	 If it is the only device type in the user's notification list, then the hDeviceUser handle will be 
  *	 released also. All of the device types can be removed from the list
  *	 by E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL enum value. 
  *
  *  @param[in] hDeviceUser User handle {HANDLE}
  *  @param[in] deviceType Type of device the user is no longer interested in. If the given type 
  *  is E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL then the user will be removed completely.
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *
  *  @see XDEVMAN_AddDevicesUser
  *  @see XDEVMAN_AddDevicesNativeUser
  */
XSTATUS XDEVMAN_RemoveDevicesUser(XDEVMAN_USER_HANDLE hDeviceUser, 
								XDEVMAN_LOGICAL_DEVICE_TYPE deviceType){
	return 0;
}


/**  @brief Sets the device needed by a user
  *
  *  @param[in] hDeviceUser Handle for a device user
  *  @param[in] hLDevice Handle for a device
  *  @param[in] deviceNeed Required need type of the specified device 
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  *  @see @ref XDEVMAN_DEVICE_NEED
  */
XSTATUS XDEVMAN_SetDeviceNeed(XDEVMAN_USER_HANDLE hDeviceUser, 
							  XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_DEVICE_NEED deviceNeed){
	return 0;
}


/**  @brief Returns the device information for a given device handle
  *
  *  @param[in] hLDevice Handle of the device requested
  *  @param[out] pDeviceInfo Device information structure for the specified device
  *
  *  @return Returns X_OK if completed successfully; other status value if error occurred 
  */
XSTATUS XDEVMAN_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo /* \XRPC OUT */){
	return 0;
}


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
											XULONG nTimeout){
	return 0;
}


