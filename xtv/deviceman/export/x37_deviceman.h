/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Device manager part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_DEVICEMAN_H_
#define _X37_DEVICEMAN_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "x37_common.h"  /* Common 37 API definitions */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */
#define 	E_XDEVICE_MANAGER_NOTIFY ((XNOTIFY_TYPE)390) /* The device power state changed.
 									 This notification is deprecated and clients should use #E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED
												 @id Device id
												 	 @payload Device power state
									   	 			 @group #F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS  */
#define 	E_XDEVICEMAN_NOTIFY_POWER_STATE_CHANGED ((XNOTIFY_TYPE)391) /*!< @brief The device power state changed.
														@id Device id
							 							@payload unsigned_short_val[0] :old power state
																 unsigned_short_val[1] :new power state
 							 							@group #F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS  */
/* @} */

/*****************************************************************************/
/* XDEVICEMAN definitions section */

/** @addtogroup x37_deviceman */
/* @{ */

/* Version string */
#define X37_DEVICEMAN_VERSION "X37_DEVICEMAN (A) 1.0.0"  /*!< @brief API version string. Can be used by clients in their "what.com" strings so that integrators can
								verify compatibility.*/

#define XDEVICEMAN_MAX_CLIENT_NAME_LENGTH 16  /*!< @brief Maximum size of client name (including null terminator)  */

/** @brief Deviceman client handle */
typedef XULONG  DEVICEMAN_CLIENT_HANDLE;

#define DEVICEMAN_CLIENT_HANDLE_INVALID		(0xFFFFFFFF)		/*!< @brief  an invalid client handle */

#define XDEVMAN_INTERNAL_DISK_HANDLE 0 /*!< @brief internal disk handle */


/** @brief Devices enumeration */
typedef enum DEVICEMAN_DEVICE_
{
	E_DEVICEMAN_DEVICE_UNDEF = 0, /*!< @brief undefined device */

	E_DEVICEMAN_DEVICE_ALL, /*!< @brief device id to refer to all devices - must be the first enum value */

	E_DEVICEMAN_DEVICE_DISK1,  /*!< @brief disk 1 */

	E_DEVICEMAN_DEVICE_LAST /*!< @brief enum last value */
} DEVICEMAN_DEVICE;

/** @brief Device power states*/
typedef enum DEVICEMAN_POWER_STATE_
{
    E_DEVICEMAN_POWER_STATE_UNDEF = 0, /*!< @brief device not connected or not initialized */

    E_DEVICEMAN_POWER_STATE_ON,  /*!< @brief device power is on - it can be accessed */
    E_DEVICEMAN_POWER_STATE_OFF,  /*!< @brief device power is off - it can NOT be accessed */
    E_DEVICEMAN_POWER_STATE_TURNING_ON,  /*!< @brief device power is turning on but its not on yet - it can NOT be accessed */
    E_DEVICEMAN_POWER_STATE_TURNING_OFF,  /*!< @brief device power is turning off - it can NOT be accessed */
    E_DEVICEMAN_POWER_STATE_ABOUT_TO_TURN_OFF,  /*!< @brief Waiting for XDEVMAN_DISK_POWER_OFF_DELAY_TIME_MILLI_SEC after which disk will
                                                        be turned off. Will be used only when XTVSER_ENABLE_PRE_SPINDOWN_NOTIFICATION
                                                        is enabled  */

    E_DEVICEMAN_POWER_STATE_LAST /*!< @brief enum last value */
} DEVICEMAN_POWER_STATE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************/

/*===========================================================================*/
/** @brief Register a device manager client for notifications of devices events
    @param[in] clientName  client name - for debug purposes  {SIZENULL SIZECONST(256)}
    @param[in] clientID  Client identifier via @ref x37_client interface.
	@param[in] notifyDevices  a list of devices on which the client wants to receive notifications - a bitwise OR of
		#DEVICEMAN_DEVICE values, or #E_DEVICEMAN_DEVICE_ALL if client wants notifications on all devices
    @param[out] phClient  pointer to return a client handle
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XDEVICEMAN_UnregisterClient()

	@note: A new client registeration does not cause devices to change their state - e.g. their
	power save mode or power state.
*/
PUBFUNC XSTATUS XDEVICEMAN_RegisterClient(_in_ XCHAR * clientName                          /* \XRPC IN SIZENULL SIZECONST(256)*/ ,
										  XCLIENT_ID clientID,
           _in_ XULONG notifyDevices,
           _out_ DEVICEMAN_CLIENT_HANDLE * phClient         /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Unregisters a device manager client.
    @param[in] hClient  client handle
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XDEVICEMAN_RegisterClient()
*/
PUBFUNC XSTATUS XDEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Set the device power requirement of a registered client.
    @param[in] hClient client handle
	@param[in] device device id (or #E_DEVICEMAN_DEVICE_ALL for all devices)
    @param[in] isPowerNeeded  TRUE if the client needs device access, FALSE if not
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XDEVICEMAN_GetClientPowerNeed()

	This call may cause the device to change its power state. The device manager decides
	the power up/down policy of a device according to the registered clients power need and
	power save settings.
*/
PUBFUNC XSTATUS XDEVICEMAN_SetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
               _in_ DEVICEMAN_DEVICE device,
               _in_ XBOOL isPowerNeeded);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Get the device power requirement of a registered client.
    @param[in] hClient client handle
	@param[in] device device id
    @param[out] pIsPowerNeeded pointer to return the client power requirement for the device
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XDEVICEMAN_SetClientPowerNeed()
*/
PUBFUNC XSTATUS XDEVICEMAN_GetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
               _in_ DEVICEMAN_DEVICE device,
               _out_ XBOOL * pIsPowerNeeded                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief get the device current power state
    @param[in] device  device id
    @param[out] pPowerState  pointer to return the device current power state
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XDEVICEMAN_SetClientPowerNeed(), XDEVICEMAN_GetClientPowerNeed()
*/
PUBFUNC XSTATUS XDEVICEMAN_GetPowerState(_in_ DEVICEMAN_DEVICE device,
          _out_ DEVICEMAN_POWER_STATE * pPowerState             /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_DEVICEMAN_H_ */

