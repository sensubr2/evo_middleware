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

#ifndef SSM_UPNP_DEVICE_H
#define SSM_UPNP_DEVICE_H

/** @addtogroup SSM_API
    @{
*/

/** @defgroup SSM_UPNP_DEVICE SSM UPNP DEVICE class

    This class gives the details of SSM UPNP device interface which can be used to
    create UPnP devices (UPnP devices). Please have a look at SSM UPNP interface
    to get the details about initialising the UPNP library.

    A device can be created using the following API
    @code
    SSM_UPNP_Device_Create( device_handle );
    @endcode
    By using the above API, the device type will be defaulted to #SSM_UPNP_DeviceType_MediaServer.
    However, this API is deprecated now and the clients should rather use below API for creating a
    device with a specific device type.

    @code
    SSM_UPNP_Device_CreateEx( device_handle, device_type) );
    @endcode

    A Device can instantiate a service and add the action callback for each of
    the actions using below API. A device can allocate unique callback for each
    action, or by specifying NULL in action_name, it can specify a single
    callback to be used for all actions. The same function can also be used to
    remove a callback for a specific action, by giving callback pointer as NULL.
    The callbacks can be synchronous / asynchronous, and corresponding register
    functions need to be called for each case.
    @code
    SSM_UPNP_Device_CreateService( device_handle,
                                   service_file_name,
                                   service_type,
                                   service_version,
                                   service_hdl );
    SSM_UPNP_Device_ServiceAction_AddSyncCallback( service_handle,
                                                   action_name,
                                                   callback
                                                  );
    SSM_UPNP_Device_ServiceAction_AddAsyncCallback( service_handle,
                                                    action_name,
                                                    callback );
    @endcode

    For asynchronous action requests, client will reply back with the below function
    giving the action results.
    @code
    SSM_UPNP_Device_ServiceActionResults( service_handle,
                                          action_name,
                                          action_request,
                                          action_result,
                                          p_error_code,
                                          p_error_text,
                                          cookie
                                         );
    @endcode

    Next step is to enable the device using the Enable API. It has to be noted that
    by enabling the device, it is not guaranteed that the device is enabled with
    UPnP library. This is because a valid network address might not be yet available.
    Hence, this device will be marked as enabled and will be really enabled only
    when a network address becomes available, ever.
    @code
    SSM_UPNP_Device_Enable( device_handle, expiry_time );
    @endcode

    A device can get / set state variables on its service by the following API.
    @code
    SSM_UPNP_Device_Service_GetStateVariablesAsStrings( service_handle,
                                                        num_variables,
                                                        p_names,
                                                        p_values );
    SSM_UPNP_Device_Service_GetStateVariablesAsXML( service_handle,
                                                    num_variables,
                                                    p_names,
                                                    p_xml_nodes );
    SSM_UPNP_Device_Service_SetStateVariablesFromStrings( service_handle,
                                                          num_variables,
                                                          p_names,
                                                          p_values );
    SSM_UPNP_Device_Service_SetStateVariablesFromXML( service_handle,
                                                      num_variables,
                                                      p_names,
                                                      p_xml_doc );
    @endcode

    A service instance can be destroyed by using the following API
    @code
    SSM_UPNP_Device_DestroyService( device_handle, service_type );
    @endcode

    A device can be disabled using the following API
    @code
    SSM_UPNP_Device_Disable( device_handle );
    @endcode
    And finally a device is destroyed with the below API
    @code
    SSM_UPNP_Device_Destroy( device_handle );
    @endcode
*/


/** @addtogroup SSM_UPNP_DEVICE
    @{
*/


#include "ssm_upnp_common.h"
#include "systemstring.h"
#include "ssm_upnp.h"
#include "systemutil_xml.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Handle for devices registered by devices */
typedef uint32_t SSM_UPNP_DeviceHdl;

/** @brief Default value used for #SSM_UPNP_DeviceHdl type */
#define SSM_UPNP_DEVICE_HDL_INVALID (0xFFFFFFFFU)

/** @brief Handle for the registered service listeners */
typedef uint32_t SSM_UPNP_ServiceListenerHandle;

/** @brief Default value used for #SSM_UPNP_ServiceListenerHandle */
#define SSM_UPNP_SERVICE_LISTENER_HANDLE_INVALID (0xFFFFFFFFU)

/** @brief This enum describes the various UPnP device types supported.
 *   The entries should have mapping with the device entries in config file.
 *   This mechanism is being depricated
  */

typedef enum SSM_UPNP_DeviceType_Tag
{
    SSM_UPNP_DeviceType_Undef=0,            /**< Initialiser */
    SSM_UPNP_DeviceType_MediaServer,        /**< Media Server Device */
    SSM_UPNP_DeviceType_MediaRenderer,      /**< Media Renderer device */
    SSM_UPNP_DeviceType_RemoteUIServer,     /**< Remote UIServer device */
    SSM_UPNP_DeviceType_Videoscape,         /**< Videoscape device */
    SSM_UPNP_DeviceType_Dial,               /**< Dial device */
    SSM_UPNP_DeviceType_MediaGateway,       /**< Mediagateway device */
    SSM_UPNP_DeviceType_LastValue           /**< Terminator */
}   SSM_UPNP_DeviceType;

/** @brief Callback invoked by SSM and defined in service component to execute a
  * particular action - to be returned synchronously. Action request and result
  * nodes contain the body of the messages and will be owned by SSM. Clients will
  * fill up their action response and pass back the node. The first element
  * (e.g. <u:actionNameResponse xmlns:u="urn:schemas-upnp-org:service:serviceType:v">)
  *  in the action response IXML needs to have the namespace set in the DOMtree.
  * p_error_code - To be set by client. Should be #SSM_UPNP_SOAP_E_ACTION_SUCCESS for
  * success and for failure one of the UPnP error codes specified in SSM UPNP interface or any
  * specific UPnP service related error code should be set.
  * p_error_text - Error message if any. To be filled up by the client. NULL for successful completion.
  */
typedef void (*SSM_UPNP_Service_Action_Sync_Callback_t)( SSM_UPNP_ServiceHdl service_handle,
                                                         const char* action_name,
                                                         SYSTEMUTIL_XML_Node_t action_request,
                                                         SYSTEMUTIL_XML_Node_t action_result,
                                                         int32_t *p_error_code,
                                                         char **p_error_text );

/** @brief Asynchronous action request on a service. Action request node
  * will contain the body of the action and is owned by SSM. Action reply is sent
  * by the client via call to #SSM_UPNP_Device_ServiceActionResults. The first element
  * (e.g. <u:actionNameResponse xmlns:u="urn:schemas-upnp-org:service:serviceType:v">)
  *  in this IXML needs to have the namespace set in the DOMtree.
  * Cookie will be sent by SSM
  * and a client is expected to return back this cookie when replying with #SSM_UPNP_Device_ServiceActionResults.
  */
typedef void (*SSM_UPNP_Service_Action_Async_Callback_t)( SSM_UPNP_ServiceHdl service_handle,
                                                          const char* action_name,
                                                          SYSTEMUTIL_XML_Node_t action_request,
                                                          SYSTEMUTIL_XML_Node_t action_result,
                                                          void* cookie );

/** @brief Create a UPNP device. SSM will have a generic device which contains the services created by SSM clients.
        By default the #SSM_UPNP_DeviceType_MediaServer type will be used for the device type. This interface is
        deprecated. Clients should now use #SSM_UPNP_Device_CreateEx interface instead.
    @param[out] device_handle Pointer to the device handle.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre
    @post Service registration successful.

    Reasons for failure:
     -#
     -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Create( SSM_UPNP_DeviceHdl *device_handle );

/** @brief Create a UPNP device based on the device type
 *
 *  This interface is deprecated.
 *  Clients should now use SSM_UPNP_Device_CreateEx2
 *
    @param[in] device_type Device type
    @param[out] device_handle Pointer to the device handle.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre
    @post Device Creation successful.

    Reasons for failure:
     -#
     -#
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_CreateEx( SSM_UPNP_DeviceType device_type, SSM_UPNP_DeviceHdl *device_handle);

/** @brief Create a UPNP device based on the device_type string which
 * should match the config file
 *
    @param[in] device_type Device type
    @param[out] device_handle Pointer to the device handle.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre
    @post Device Creation successful.
*/
SYSTEM_STATUS SSM_UPNP_Device_CreateEx2(const char * device_type, SSM_UPNP_DeviceHdl *device_handle);

/**@brief Destroy a UPNP device
   @param[in] device_handle  Device handle.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Device should have been created earlier.
   @post Destroy device successful.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Destroy( SSM_UPNP_DeviceHdl device_handle );

/**@brief Enable UPNP device
   @param[in]  device_handle  Device handle.
   @param[in] expiry_time    Device expire time in seconds. SSM_UPNP_DEFAULT_EXPIRY_TIME for default timeout.
   @retval #SSM_UPNP_STATUS_OK
   @retval
   @pre  UPNP library initialised.
   @post UPNP services enabled.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Enable( SSM_UPNP_DeviceHdl device_handle, int16_t expiry_time );

/**@brief Disable UPNP device
   @param[in]  device_handle  Device handle.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP initialised.
   @post UPNP enabled.
   This is a non-blocking method.
   Note: this function does not clear device properties.
*/
SYSTEM_STATUS SSM_UPNP_Device_Disable( SSM_UPNP_DeviceHdl device_handle );

/** @brief Sets (or clears) a property of a device with a given value.
    @param[in] device_handle Device handle.
    @param[in] property Property type to be set.
    @param[in] string_handle Property value. Use #SYSTEMSTRING_NULL_HANDLE to clear property.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised.
    @post Property value set.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_SetProperty(SSM_UPNP_DeviceHdl device_handle,
                                          SSM_UPNP_Device_PropertyType property,
                                          SYSTEMSTRING_Handle string_handle);

/** @brief Sets (or clears) a UPnP additional property of a device with a given value.
    @param[in] device_handle Device handle.
    @param[in] property Property type to be set.
    @param[in] string_handle Property value. Use #SYSTEMSTRING_NULL_HANDLE to clear property.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised.
    @post Property value set.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_SetAdditionalProperty(SSM_UPNP_DeviceHdl device_handle,
                                                    SSM_UPNP_Device_AdditionalPropType property,
                                                    SYSTEMSTRING_Handle string_handle);

/** @brief Get Unique Device Name (UDN) from Device Type

    @param[in]  device_type  UPNP device type
    @param[out] udn Unique Device Name
                caller must provide a string with at least
                #SSM_UPNP_DEVICE_UDN_SIZE chars
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post udn retrieved
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_GetDeviceUDN( const char *device_type, char *udn );

/** @brief Retrieve the last UPNP exception. A client can call this when SSMs device API returns an error status to determine if a UPNP exception has occurred.
               Exception is cleared on return.
    @param[in]  device_handle Device handle
    @param[out] upnp_exception The exception which has occurred since last call
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre
    @post Set property value.
    Reasons for failure:
     -#
     -#
    This is a blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_GetLastUpnpException (
    SSM_UPNP_DeviceHdl device_handle,
    SYSTEM_EXCEPTION_Type *upnp_exception);

/**@brief Create a UPNP service instance.
 *
 * This API is deprecated. Use SSM_UPNP_Device_CreateServiceEx instead.
 *
   @param[in]  device_handle Device handle
   @param[in]  service_file_name File name representing the UPnP service description (file owned by the client and physically present in common agreed folder)
   @param[in]  service_type Service type
   @param[in]  service_version Service_version
   @param[out] service_handle Handle for the service
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP have been initialised and the service type is known.
   @post Service instance created.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_CreateService( SSM_UPNP_DeviceHdl device_handle,
                                            const char* service_file_name,
                                            const char* service_type,
                                            uint8_t service_version,
                                            SSM_UPNP_ServiceHdl *service_handle );

/**@brief Create a UPNP service instance.
   @param[in]  device_handle Device handle
   @param[in]  service_file_name File name representing the UPnP service description (file owned by the client and physically present in common agreed folder)
   @param[in]  service_domain Service domain e.g. upnp-org
   @param[in]  service_type Service type
   @param[in]  service_version Service_version
   @param[out] service_handle Handle for the service
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP have been initialised and the service type is known.
   @post Service instance created.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_CreateServiceEx( SSM_UPNP_DeviceHdl device_handle,
                                               const char* service_file_name,
                                               const char* service_domain,
                                               const char* service_type,
                                               uint8_t service_version,
                                               SSM_UPNP_ServiceHdl *service_handle );

/**@brief Destroy a UPNP service instance.
   @param[in]  service_handle Service handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP have been initialised.
   @post Service instance destroyed.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_DestroyService( SSM_UPNP_ServiceHdl service_handle );

/**@brief Adds a synchronous callback on a service action for a particular service instance
   @param[in] service_handle Service handle
   @param[in] action_name Action name - If NULL then affects all actions
   @param[in] callback Pointer to function called when action is invoked
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP have been initialised.
   @post Synchronous Action Callback added
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_ServiceAction_AddSyncCallback( SSM_UPNP_ServiceHdl service_handle,
                                                             const char* action_name,
                                                             SSM_UPNP_Service_Action_Sync_Callback_t callback );

/**@brief Adds a asynchronous callback on a service action for a particular service instance
   @param[in] service_handle Service handle
   @param[in] action_name Action name - If NULL then affects all actions
   @param[in] callback Pointer to function called when action is invoked
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP have been initialised.
   @post Asynchronous Action Callback added
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_ServiceAction_AddAsyncCallback( SSM_UPNP_ServiceHdl service_handle,
                                                              const char* action_name,
                                                              SSM_UPNP_Service_Action_Async_Callback_t callback );

/**@brief Asynchronous response by the client for an action request previously sent
   @param[in] service_handle Service handle
   @param[in] action_name Action name
   @param[in] action_request Action request XML node which was sent to the client
              earlier by SSM. SSM retains the ownership of this node.
   @param[in] action_result Action result XML node. Client passes back the
              node to SSM.
   @param[in] p_error_code - To be set by client. Should be #SSM_UPNP_SOAP_E_ACTION_SUCCESS
              for success and for failure one of the UPnP error codes specified in SSM UPNP interface
              or any specific UPnP service related error code should be set.
   @param[in] p_error_text - Error message if any. To be filled up by the client. NULL for
              successful completion.
   @param[in] cookie       - SSM UPNP cookie passed back by the caller. This was sent earlier by SSM
   when initiating an action request.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  SSM UPNP Asynchronous action has been requested
   @post Action results obtained
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_ServiceActionResults( SSM_UPNP_ServiceHdl service_handle,
                                                    const char* action_name,
                                                    SYSTEMUTIL_XML_Node_t action_request,
                                                    SYSTEMUTIL_XML_Node_t action_result,
                                                    int32_t *p_error_code,
                                                    char **p_error_text,
                                                    void* cookie );

/**@brief Get a list of state variables for a service instance
   @param[in]  service_handle Service handle
   @param[in]  num_variables Number of variables
   @param[in] p_names Names of State variables
   @param[out] p_values Values of State variables
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service should have been registered earlier.
   @post Service un-registration successful.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Service_GetStateVariablesAsStrings( SSM_UPNP_ServiceHdl  service_handle,
                                                                  size_t num_variables,
                                                                  char** p_names,
                                                                  char** p_values );

/**@brief Get a list of state variables for a service instance as an XML node
   @param[in]  service_handle Service handle
   @param[in]  num_variables Number of variables
   @param[in]  p_names Names of State variables
   @param[out] p_xml_nodes Values of State variables as XML nodes
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service should have been registered earlier.
   @post Service un-registration successful.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Service_GetStateVariablesAsXML( SSM_UPNP_ServiceHdl  service_handle,
                                                              size_t num_variables,
                                                              char** p_names,
                                                              SYSTEMUTIL_XML_Document_t *p_xml_nodes );

/**@brief Set a list of state variables for a service instance
   @param[in]  service_handle Service handle
   @param[in]  num_variables Number of variables
   @param[in]  p_names Names of State variables
   @param[in]  p_values Values of State variables
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service should have been registered earlier.
   @post Set state variables operations successful.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Service_SetStateVariablesFromStrings( SSM_UPNP_ServiceHdl service_handle,
                                                                    size_t num_variables,
                                                                    const char** p_names,
                                                                    const char** p_values );

/**@brief Set a list of state variables for a service instance as a XML node.
  * SSM client parses an xml reference to SSM, which includes state variable name as well as
  * state variable value. SSM will clone this xml doc and add header in the cloned xml doc. And
  * parse it to UPnP lib to notify UPnP clients with changed state variables
   @param[in] service_handle Service handle
   @param[in] num_variables Number of variables to set
   @param[in] p_names Variable names
   @param[in] p_xml_doc XML document containing variable values. SSM owns this
              node and deletes it upon sending it to the clients.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service should have been registered earlier.
   @post Set state variables operations successful.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Service_SetStateVariablesFromXML( SSM_UPNP_ServiceHdl service_handle,
                                                                size_t num_variables,
                                                                const char** p_names,
                                                                SYSTEMUTIL_XML_Document_t p_xml_doc );

/** @}
  * End of group SSM_UPNP_DEVICE belonging
  */

/** @}
  * End of group SSM_API belonging
  */

#ifdef __cplusplus
}
#endif

#endif /* SSM_UPNP_DEVICE_H */



