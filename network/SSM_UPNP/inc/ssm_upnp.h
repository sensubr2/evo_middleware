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


#include "ssm_upnp_common.h"
#include "systemstring.h"

#ifdef __cplusplus
extern "C" {
#endif


#define SSM_UPNP_SOAP_E_ACTION_SUCCESS    0         /**< Action status success. */
/* Error codes that can be returned by clients when an action request fails */
#define SSM_UPNP_SOAP_E_INVALID_ACTION    401       /**< Action status invalid. */
#define SSM_UPNP_SOAP_E_INVALID_ARGS      402       /**< Action status invalid args. */
#define SSM_UPNP_SOAP_E_OUT_OF_SYNC       403       /**< Action status out of sync. */
#define SSM_UPNP_SOAP_E_INVALID_VAR       404       /**< Action status invalid variable. */
#define SSM_UPNP_SOAP_E_ACTION_FAILED     501       /**< Action status action failed. */
#define SSM_UPNP_SOAP_E_ACTION_TIMEOUT    502       /**< Action status action timed out. */

/** @brief Forces default expiry time used by UPnP library */
#define SSM_UPNP_DEFAULT_EXPIRY_TIME  (-1)

/** @brief Default value used for #SSM_UPNP_ListenerHdl type */
#define SSM_UPNP_LISTENER_HDL_INVALID (0xFFFFFFFFU)

/** @brief Default value used for #SSM_UPNP_ServiceHdl */
#define SSM_UPNP_SERVICE_HDL_INVALID (0xFFFFFFFFU)

/** @brief IP address length (max IPV6, including terminating zero)*/
#define SSM_UPNP_IP_ADDR_LEN (42U)

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#define MAX_INTERFACE_NAME_LENGTH (16)
#endif 


/** @brief MAC address length */
#define SSM_UPNP_MAC_ADDRESS_LEN 6U

/** @brief The MAC address  */
typedef uint8_t SSM_UPNP_MacAddress[SSM_UPNP_MAC_ADDRESS_LEN];

/** @brief Listener handle to notify registered listeners about UPnP library Start / Stop events */
typedef uint32_t SSM_UPNP_ListenerHdl;

/** @brief Default value used for #SSM_UPNP_ListenerHdl type */
#define SSM_UPNP_LISTENER_HDL_INVALID (0xFFFFFFFFU)

/** @brief Handle for services */
typedef uint32_t SSM_UPNP_ServiceHdl;

/** @brief SSM UPNP user tag */
typedef uint32_t SSM_UPNP_UserTag;

/** @brief SSM UPNP status event */
typedef uint32_t SSM_UPNP_STATUS;

#define SSM_UPNP_STATUS_STARTED                 (0x00000001U)       /**< SSM started */
#define SSM_UPNP_STATUS_ENABLED                 (0x00000002U)       /**< SSM enabled */
#define SSM_UPNP_STATUS_UNDEF                   (0x00000000U)       /**< SSM undefined */

/** @brief Listener invoked by SSM to tell clients about UPnP library status */
typedef void (*SSM_UPNP_StartStopCallback_t)(SSM_UPNP_ListenerHdl listener_handle, bool upnp_flag);

/** @brief Listener invoked by SSM to tell clients about UPnP status
 */
typedef void (*SSM_UPNP_StatusCallback_t)(SSM_UPNP_ListenerHdl listener_handle, SSM_UPNP_STATUS upnp_status, SSM_UPNP_UserTag user_tag);

/** @brief This enum describes the various UPnP device properties.
  */
typedef enum SSM_UPNP_DevicePropertyType_Tag
{
    SSM_UPNP_DevicePropertyType_Undef=0,         /* below are device properties */
    SSM_UPNP_DevicePropertyType_X_Cisco_DeviceID,
    SSM_UPNP_DevicePropertyType_VideoscapeURL,
    SSM_UPNP_DevicePropertyType_ModelDesc,
    SSM_UPNP_DevicePropertyType_ModelName,
    SSM_UPNP_DevicePropertyType_ModelNum,
    SSM_UPNP_DevicePropertyType_FriendlyName,
    SSM_UPNP_DevicePropertyType_Manufacturer,
    SSM_UPNP_DevicePropertyType_X_NDS_HW_Version,
    SSM_UPNP_DevicePropertyType_X_NDS_Serial_Number,
    SSM_UPNP_DevicePropertyType_X_NDS_Chip_ID,
    SSM_UPNP_DevicePropertyType_X_NDS_SW_Version,
    SSM_UPNP_DevicePropertyType_X_NDS_SW_Update_Date,
    SSM_UPNP_DevicePropertyType_X_NDS_Configuration_Manifest,
    SSM_UPNP_DevicePropertyType_X_NDS_PortNumber, /* DRM SAC4 port number */
    SSM_UPNP_DevicePropertyType_X_NDS_Device_Identifier, /* This is the device identifier to be used to 
                        identify the house hold/device. To be used in conjunction with the PortNum. */
    SSM_UPNP_DevicePropertyType_X_NDS_ModelNum, /* NDS specific model Number */
    SSM_UPNP_DevicePropertyType_X_NDS_HouseholdToken,  /* Household token for SAC4 session*/   
    SSM_UPNP_DevicePropertyType_X_NDS_STBFeatureList, /* Adding provision from server so that client shall know the feature set it supports */
    SSM_UPNP_DevicePropertyType_X_NDS_SC_ID,
    SSM_UPNP_DevicePropertyType_X_NDS_HouseholdId,
    SSM_UPNP_DevicePropertyType_LastValue,
    SSM_UPNP_DevicePropertyType_To_UPNP_Undef,    /* below this are upnp properties */
    SSM_UPNP_DevicePropertyType_ServerHeader,
    SSM_UPNP_DevicePropertyType_ClientFilters,
    SSM_UPNP_DevicePropertyType_To_UPNP_LastValue
}   SSM_UPNP_DevicePropertyType;

/** @brief This enum is used to set client properties on the UPNP library.
*/
typedef enum SSM_UPNP_ClientPropertyType_Tag
{
    SSM_UPNP_ClientPropertyType_Undef=0,
    SSM_UPNP_ClientPropertyType_DeviceFilter,
    SSM_UPNP_ClientPropertyType_UserAgent,
    SSM_UPNP_ClientPropertyType_AcceptLanguage,
    SSM_UPNP_ClientPropertyType_LastValue
}   SSM_UPNP_ClientPropertyType;

/* Global strings to allow functions to be called with the strings read from the config file */
extern char g_SSM_UPNP_DeviceType_xNDS_Product_Media_Server[];          /**< The Media Server product name */
extern char g_SSM_UPNP_DeviceType_xNDS_Product_Media_Renderer[];        /**< The Media Renderer product name */
extern char g_SSM_UPNP_DeviceType_xNDS_Product_Remote_UI_Server[];        /**< The Media Renderer product name */
/* defines for using these strings */
#define SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_SERVER       g_SSM_UPNP_DeviceType_xNDS_Product_Media_Server         /**< Definition Media Server product name */
#define SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_RENDERER     g_SSM_UPNP_DeviceType_xNDS_Product_Media_Renderer       /**< Definition Media Renderer product name */
#define SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_REMOTE_UI_SERVER   g_SSM_UPNP_DeviceType_xNDS_Product_Remote_UI_Server     /**< Definition Remote UI Server product name */


/** @brief Client to set a vendor specific device property for UPnP device.
  */
typedef enum SSM_UPNP_Device_PropertyType_Tag
{
    SSM_UPNP_Device_PropertyType_Undef=0,
    SSM_UPNP_Device_PropertyType_StbCapability, /**< STB capability. */
    SSM_UPNP_Device_PropertyType_LastValue
}   SSM_UPNP_Device_PropertyType;

/** @brief Client to set a vendor specific additional device property for UPnP device not part of device-decription XML.
  */
typedef enum SSM_UPNP_Device_AdditionalPropType_Tag
{
    SSM_UPNP_Device_AdditionalPropType_Undef=0,
    SSM_UPNP_Device_AdditionalPropType_AppUrlRespHeader, /**< Application URL HTTP Response Header */
    SSM_UPNP_Device_AdditionalPropType_LastValue
} SSM_UPNP_Device_AdditionalPropType;

/** @brief SSM initialises UPNP library.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_INIT_ERROR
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
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_TERM_ERROR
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
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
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

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT

/** @brief Set the interface name the device and control points can use
    @param[in] inface_name  Interface name to be used
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post Network name initialised and used by UPnP

    Sets the interface name  to be used by UPnP interface.

    Reasons for failure:

    -# Failure to initialise IPC client.

    Possible solutions to failures:

    -# Ensure SSM UPNP interface has been initialised.

    This is a non-blocking method.

*/
SYSTEM_STATUS SSM_UPNP_SetPreferedInterfaceName(const char* interface_name, size_t interfaceNameSize);

/** @brief Gets the interface name the device and control points can use
	@@param[in] inface_name  Interface name to be filled.*/
void SSM_GetPreferredInterfaceName(char *preferrred_Interface_name);
#endif

/**@brief Get IP address where UPnP is running.
   For IPV4 the string returned has the format of 123.123.123.123
   For IPV6 the string returned has the format of [FEDC:BA98:7654:3210:FEDC:BA98:7654:3210], including the [] brackets.
   Note: The value returned is to be used to generate an URL for data needed in a UPnP action response.
   By including the IPV6 brackets the code in the SSM client can be agnostic if IPV4 or IPV6 is being used.
   Note: This function is designed to be used in the callback function of #SSM_UPNP_RegisterUPnPListener.
   @param[out] ip_address the ip address, should be allocated by caller, should be larger or equal than #SSM_UPNP_IP_ADDR_LEN
   @pre  UPnP stack should be enabled.
   @post local IP address where UPnP is running is retrieved
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
    This is a blocking method.
*/
SYSTEM_STATUS SSM_UPNP_GetNetworkAddress (char *ip_address);


/** @brief Set the MAC address, which will be used to construct upnp device uuid
    @param[in] mac_address  MAC address
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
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
    @param[in] property Property type
    @param[out] string_handle SYSTEM STRING handle for the property value.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post Set friendly name successful.
    Reasons for failure:
     -#
     -#
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_SetDeviceProperty(SSM_UPNP_DevicePropertyType property, SYSTEMSTRING_Handle string_handle);

/** @brief Set properties for a device.
    This should be done for properties which will be directly set to UPNP stack.
    These properties should be set before calling #SSM_UPNP_Start.
    @param[in] property Property type, valid property types:
         #SSM_UPNP_DevicePropertyType_ClientFilters
         #SSM_UPNP_DevicePropertyType_ServerHeader
    @param[in] num_params Number of string handles
    @param[in] param Array of string handles
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised.
    @post Set property value.
    Reasons for failure:
     -# Invalid parameters
     This is a non-blocking method.
 */
SYSTEM_STATUS SSM_UPNP_SetDeviceMultipleProperty( SSM_UPNP_DevicePropertyType property,
                                                  uint16_t num_params,
                                                  SYSTEMSTRING_Handle *param );


/** @brief Set a client string property. This should be done for all the properties of supported client property types before calling #SSM_UPNP_Start.
    @param[in] property Property type to set
        valid propert types
             SSM_UPNP_ClientPropertyType_DeviceFilter
             SSM_UPNP_ClientPropertyType_UserAgent
    @param[in] num_params Number of string parameters for  property
    @param[in] param Array of parameters
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @retval #SSM_STATUS_UPNP_BAD_PARAMETER_WARNING
    @pre
    @post Set property value.
    Reasons for failure:
     -#
     -#
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_SetClientStringProperty(
    SSM_UPNP_ClientPropertyType property,
    uint16_t num_params,
    SYSTEMSTRING_Handle *param );

/** @brief Set a client language property. This should be done for all the properties of supported client property types before calling #SSM_UPNP_Start.
    @param[in] property Property type to set
        valid property types
             SSM_UPNP_ClientPropertyType_AcceptLanguage
    @param[in] num_params Number of language parameters for property
    @param[in] param Array of parameters

    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @retval #SSM_STATUS_UPNP_BAD_PARAMETER_WARNING
    @pre
    @post Set property value.
    Reasons for failure:
     -#
     -#
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_SetClientLangProperty(
    SSM_UPNP_ClientPropertyType property,
	uint16_t num_params,
    SYSTEMLANG_ISO639 *param);

/** @brief Start UPNP library
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised, network address and friendly names for all the supported devices have been set.
    @post UPNP library is started
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Start( void );

/** @brief Stop UPNP library
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  UPNP library is started
    @post UPNP library is stopped
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Stop( void );

/** @brief Enable UPNP
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  UPnP library has been started, all required devices and clients added.
    @post All devices and clients are enabled and functional.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Enable( void );

/** @brief Disable UPNP
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  UPNP is enabled
    @post UPNP is disabled
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Disable( void );

/**@brief Registers a listener for UPnP Start / Stop events.
       By default UPnP start/stop event listener will be registered.
       This interface is deprecated. Clients should now use #SSM_UPNP_Device_CreateEx interface instead.
   @param[in] listener_handle Listener handle that will be used by SSM to callback the clients
   @param[in] callback Pointer to function called when UPnP is started / stopped.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  SSM UPNP interface has been initialised.
   @post UPnP Start / Stop Listener registered.
   This is a non-blocking method.
*/

/** @brief Advertise UPNP
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  UPnP library has been started, all required devices and clients added.
    @post All devices and clients are enabled and functional.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Advertise( void );

SYSTEM_STATUS SSM_UPNP_RegisterUPnPListener( SSM_UPNP_ListenerHdl* listener_handle,
                                             SSM_UPNP_StartStopCallback_t callback );

/**@brief Registers a listener for UPnP events
   @param[in] upnp_status UPnP status listener type, e.g. upnp start/stop listener or upnp enable/disable listener.
        SSM_UPNP_STATUS_START to be passed for upnp start/stop event listener.
        SSM_UPNP_STATUS_ENABLE for upnp enable/disable event listener
   @param[in] listener_handle Listener handle that will be used by SSM to callback the clients
   @param[in] callback Pointer to function called when UPnP status changed.
   @param[in] user_tag User tag will be passed back to client via listener callback
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  SSM UPNP interface has been initialised.
   @post UPnP Start / Stop Listener registered.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS upnp_status,
                                              SSM_UPNP_ListenerHdl* listener_handle,
                                              SSM_UPNP_StatusCallback_t callback,
                                              SSM_UPNP_UserTag user_tag);

/**@brief Un-Register a listener for UPnP status events
   @param[in] listener_handle Listener handle that will be used by SSM to callback the clients
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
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







