/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material..
*/

#ifndef SSM_UPNP_H
#define SSM_UPNP_H

/** @addtogroup SSM_API
    @{
*/

/** @defgroup SSM_UPNP SSM UPNP class

    This class gives the details of SSM UPNP interface which can be used to
    instantiate UPnP and to create devices (UPnP devices) and clients (UPnP
    control points).

    SSM UPNP clients need to call the following functions for initialising and
    terminating the SSM UPNP interface.
    @code
    SSM_UPNP_Init( void ) - To initialise SSM UPNP interface
    SSM_UPNP_Term( void ) - To terminate SSM UPNP interface
    @endcode

    Network address of the device can be updated using the following interface:
    @code
    SSM_UPNP_SetNetworkAddress( ip );
    @endcode

    MAC address is set using the following interface, which will be used to construct
    upnp device uuid.
    @code
    SSM_UPNP_SetMacAddress( mac_address );
    @endcode

    Properties as listed in #SSM_UPNP_DevicePropertyType need to be set for all the supported 
    device types before starting the UPnP library.
    
    @code
    SSM_UPNP_SetDeviceProperty(property, string_handle);
    @endcode

    Start / Stop UPnP library.
    @code
    SSM_UPNP_Start( void );
    SSM_UPNP_Stop( void );
    @endcode

    Enable / Disable all the devices and clients registered. This can be
    @code
    SSM_UPNP_Enable( void );
    SSM_UPNP_Disable( void );
    @endcode

    Client registers UPnP Listener to get notifications when UPnP library is
    started/stopped.
    @code
    SSM_UPNP_RegisterUPnPListener( listener_handle,
                                   callback );
    SSM_UPNP_UnRegisterUPnPListener( listener_handle );
    @endcode
*/

/** @addtogroup SSM_UPNP
    @{
*/


#include "ssm_common.h"
#include "systemstring.h"

#ifdef __cplusplus
extern "C" {
#endif


#define SSM_UPNP_SOAP_E_ACTION_SUCCESS    0
/* Error codes that can be returned by clients when an action request fails */
#define SSM_UPNP_SOAP_E_INVALID_ACTION    401
#define SSM_UPNP_SOAP_E_INVALID_ARGS      402
#define SSM_UPNP_SOAP_E_OUT_OF_SYNC       403
#define SSM_UPNP_SOAP_E_INVALID_VAR       404
#define SSM_UPNP_SOAP_E_ACTION_FAILED     501

/** @brief Forces default expiry time used by UPnP library */
#define SSM_UPNP_DEFAULT_EXPIRY_TIME  (-1)

/** @brief Default value used for #SSM_UPNP_ListenerHdl type */
#define SSM_UPNP_LISTENER_HDL_INVALID (0xFFFFFFFFU)

/** @brief Default value used for #SSM_UPNP_ServiceHdl */
#define SSM_UPNP_SERVICE_HDL_INVALID (0xFFFFFFFFU)

/** @brief IP address length */
#define SSM_UPNP_IP_ADDR_LEN (17U)

typedef uint8_t SSM_UPNP_MacAddress[6];

/** @brief Listener handle to notify registered listeners about UPnP library Start / Stop events */
typedef uint32_t SSM_UPNP_ListenerHdl;

/** @brief Handle for services */
typedef uint32_t SSM_UPNP_ServiceHdl;

/** @brief SSM UPNP user tag */
typedef uint32_t SSM_UPNP_UserTag;

/** @brief Listener invoked by SSM to tell clients about UPnP library status */
typedef void (*SSM_UPNP_StartStopCallback_t)(SSM_UPNP_ListenerHdl listener_handle, bool upnp_flag);

/** @brief This enum describes the various UPnP device properties.
  */
typedef enum SSM_UPNP_DevicePropertyType_Tag
{
    SSM_UPNP_DevicePropertyType_Undef=0,
    SSM_UPNP_DevicePropertyType_ModelDesc,
    SSM_UPNP_DevicePropertyType_ModelName,
    SSM_UPNP_DevicePropertyType_ModelNum,
    SSM_UPNP_DevicePropertyType_FriendlyName,
    SSM_UPNP_DevicePropertyType_Manufacturer,
    SSM_UPNP_DevicePropertyType_LastValue
}   SSM_UPNP_DevicePropertyType;

/** @brief SSM initialises UPNP library.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_UPNP_INIT_ERROR
    @pre    None
    @post SSM UPNP interface initialised.

    Initialise SSM UPNP interface.

    Reasons for failure:

    -# Failure to initialise DIAG API.
    -# Failure to initialise MEMMAN API.
    -# Failure to allocate SYSTEMUTIL resources.
    -# Failure to initialise IPC client.

    Possible solutions to failures:

    -# Ensure current *.cfg files are present for each component.

   This is a non-blocking method.

*/
SYSTEM_STATUS SSM_UPNP_Init( void );

/**@brief Terminate UPNP library.
   @retval #SSM_STATUS_OK
   @retval #SSM_STATUS_UPNP_TERM_ERROR
   @pre  SSM UPNP interface has been initialised.
   @post SSM UPNP interface terminated.

   Terminates UPNP.

   Reasons for failure:

    -# Failed to cleanup SYSTEMUTIL resources.
    -# Failed to close IPC client.

    Possible solutions to failures:

    -# Ensure SSM UPNP has been initialised.

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Term( void );

/** @brief Set the network address the device and control points can use
    @param[in] ip_addr  IP address to be used
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post Network address initialised and used by UPnP

    Sets the network address to be used by UPnP interface.

    Reasons for failure:

    -# Failure to initialise IPC client.

    Possible solutions to failures:

    -# Ensure SSM UPNP interface has been initialised.

    This is a non-blocking method.

*/
SYSTEM_STATUS SSM_UPNP_SetNetworkAddress( const char* ip_addr );


/** @brief Set the MAC address, which will be used to construct upnp device uuid
    @param[in] mac_address  MAC address
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post MAC address initialised

    Reasons for failure:

    -# Failure to initialise IPC client.

    Possible solutions to failures:

    -# Ensure SSM UPNP interface has been initialised.

    This is a non-blocking method.

*/
SYSTEM_STATUS SSM_UPNP_SetMacAddress( SSM_UPNP_MacAddress mac_address );


/** @brief Set a property for a device type. This should be done for all the properties of supported device types before calling #SSM_UPNP_Start.
    @param[in] property_value Property type
    @param[out] string_handle SYSTEM STRING handle for the property value.
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_ERROR
    @pre 
    @post Set friendly name successful.
    Reasons for failure:
     -#
     -#
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_SetDeviceProperty(SSM_UPNP_DevicePropertyType property, SYSTEMSTRING_Handle string_handle);


/** @brief Start UPNP library
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised, network address and friendly names for all the supported devices have been set.
    @post UPNP library is started
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Start( void );

/** @brief Stop UPNP library
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_ERROR
    @pre  UPNP library is started
    @post UPNP library is stopped
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Stop( void );

/** @brief Enable UPNP
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_ERROR
    @pre  UPnP library has been started, all required devices and clients added.
    @post All devices and clients are enabled and functional.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Enable( void );

/** @brief Disable UPNP
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_ERROR
    @pre  UPNP is enabled
    @post UPNP is disabled
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Disable( void );

/**@brief Registers a listener for UPnP Start / Stop events
   @param[in] listener_handle Listener handle that will be used by SSM to callback the clients
   @param[in] callback Pointer to function called when UPnP is started / stopped.
   @retval #SSM_STATUS_OK
   @retval #SSM_STATUS_ERROR
   @pre  SSM UPNP interface has been initialised.
   @post UPnP Start / Stop Listener registered.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_RegisterUPnPListener( SSM_UPNP_ListenerHdl* listener_handle,
                                             SSM_UPNP_StartStopCallback_t callback );

/**@brief Un-Register a listener for UPnP Start / Stop events
   @param[in] listener_handle Listener handle that will be used by SSM to callback the clients
   @retval #SSM_STATUS_OK
   @retval #SSM_STATUS_ERROR
   @pre  UPNP interface has been initialised.
   @post UPnP Start / Stop listener un-registered.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_UnRegisterUPnPListener( SSM_UPNP_ListenerHdl listener_handle );

/** @}
  * End of group SSM_UPNP belonging
  */

/** @}
  * End of group SSM_API belonging
  */

#ifdef __cplusplus
}
#endif

#endif /* SSM_UPNP_H */



