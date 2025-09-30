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

#ifndef SSM_UPNP_CLIENT_H
#define SSM_UPNP_CLIENT_H

/** @addtogroup SSM_API
    @{
*/

/** @defgroup SSM_UPNP_CLIENT SSM UPNP CLIENT class

    This class gives the details of SSM UPNP client interface which can be used to
    create UPnP clients (UPnP control points). Please have a look at SSM UPNP
    interface to get the details about initialising the UPNP library.

    A client can create a SSM UPNP client using the below API.
    @code
    SSM_UPNP_Client_Create( client_handle );
    @endcode

    Enable / Disable the SSM UPNP client. If the UPnP is not started, the client
    will be marked enabled, but it will only be really made active when the UPnP
    starts.
    @code
    SSM_UPNP_Client_Enable( client_handle );
    SSM_UPNP_Client_Disable( client_handle );
    @endcode

    Monitor the services based on service types. Specify NULL as service type to
    request all the services available on the network. SSM UPNP needs to maintain
    the list of services given to each client and also need to monitor the
    expiry times for each of the services.
    @code
    SSM_UPNP_Client_MonitorServices( client_handle,
                                     callback,
                                     device_type,
                                     device_version,
                                     service_type,
                                     persistent_query );
    @endcode

    Re-scan the services for a specific client handle.
    @code
    SSM_UPNP_ClientRescanServices( client_handle );
    @endcode

    Invoke action on a service for a specific client handle.
    @code
    SSM_UPNP_Client_InvokeAction( client_handle,
                                  service_handle
                                  user_tag,
                                  action_name,
                                  action_request,
                                  callback );
    @endcode

    Subscribe a specific service on a device.
    @code
    SSM_UPNP_Client_SubscribeServiceEvents( client_handle,
                                            service_handle,
                                            user_tag,
                                            callback );
    @endcode

    Unsubscribe to a particular service.
    @code
    SSM_UPNP_Client_UnSubscribeServiceEvents( client_handle,
                                              service_handle );
    @endcode

    A SSM UPNP client can be destroyed by the below API
    @code
    SSM_UPNP_Client_Destroy( client_handle );
    @endcode
*/


/** @addtogroup SSM_UPNP_CLIENT
    @{
*/


#include "ssm_upnp_common.h"
#include "systemstring.h"
#include "ssm_upnp.h"
#include "systemutil_xml.h"

#ifdef __cplusplus
extern "C" {
#endif


/** @brief Client Handle Type */
typedef uint32_t SSM_UPNP_ClientHdl;

/** @brief Default value for a client handle */
#define SSM_UPNP_CLIENT_HANDLE_INVALID (0xFFFFFFFFU)

/** @brief Default value for a virtual client handle */
#define SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID   (0xFFFFFFFFU)

/** @brief Invalid action timeout value used to reset client's timeout to the default. */
#define SSM_UPNP_CLIENT_TIMEOUT_INVALID (0xFFFFFFFF)

/** @brief Product media server string. To be passed to SSM_UPNP_Client_MonitorServices to monitor product media server devices */
#define SSM_UPNP_PRODUCT_MEDIA_SERVER_DEVICETYPE SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_SERVER

/** @brief This enum is used to find if a service is active or not.
*/
typedef enum
{
    SSM_UPNP_SERVICE_STATUS_UNDEF                     = 0U,

    SSM_UPNP_SERVICE_STATUS_INACTIVE                  = 1U, /*!< @brief Service status inactive */
    SSM_UPNP_SERVICE_STATUS_ACTIVE                    = 2U, /*!< @brief Service status active */

    SSM_UPNP_SERVICE_STATUS_LAST_VALUE                = 3U
} SSM_UPNP_SERVICE_STATUS;

/** @brief Structure to hold the device DLNA compliance information
 */
typedef struct SSM_UPNP_ClientDlnaStruct_Tag
{
    const char *device_class; /*!< @brief DLNA device class */
    uint32_t version_major;   /*!< @brief Device major number */
    uint32_t version_minor;   /*!< @brief Device minor number */
} SSM_UPNP_ClientDlnaStruct;

/** @brief Structure to hold the service information
 */
typedef struct SSM_UPNP_ClientServiceStruct_Tag
{
    const char* device_udn;                     /*!< @brief Unique device name */
    DOMString device_friendly_name;             /*!< @brief Friendly device name */
    SSM_UPNP_ClientDlnaStruct *dlna_info;       /*!< @brief Pointer to an array of DLNA compliance information. Shall be NULL if compliance information doesn't exist. */
    uint32_t dlna_info_count;                   /*!< @brief Number of items in the dlna_info array */
    const char* service_type;                   /*!< @brief Service type. Would be of the format "urn:schemas-upnp-org:service:serviceType:ver" */
    SSM_UPNP_ServiceHdl service_handle;         /*!< @brief Service handle */
    SYSTEMUTIL_XML_Document_t  service_description;  /*!< @brief Service description XML */
} SSM_UPNP_ClientServiceStruct;

/** @brief Callback to notify clients about the service list. The XML nodes supplied will be owned by the client.
 *  Service status tells if the service is active or not active anymore.
 */
typedef void (*SSM_UPNP_Client_SubscribeServiceList_cb)( SSM_UPNP_ClientHdl client_handle,
                                                         size_t num_services,
                                                         SSM_UPNP_ClientServiceStruct** service_struct,
                                                         SSM_UPNP_SERVICE_STATUS service_status );

/** @brief Structure to hold the vendor device information
 */
typedef struct SSM_UPNP_ClientVendorDeviceStruct_Tag
{
    char ip_address[SSM_UPNP_IP_ADDR_LEN];      /*!< @brief Device IP address */
    uint32_t expire;                            /*!< @brief Device expire time in seconds */
} SSM_UPNP_ClientVendorDeviceStruct;

/** @brief Structure to hold service information. It will be passed to client on callback.
*/
typedef struct SSM_UPNP_ClientServiceStructEx_Tag
{
   const char* device_udn;                     /*!< @brief Unique device name */
   DOMString device_friendly_name;             /*!< @brief Friendly device name */
   SSM_UPNP_ClientDlnaStruct *dlna_info;       /*!< @brief Pointer to an array of DLNA compliance information. Shall be NULL if compliance information doesn't exist. */
   uint32_t dlna_info_count;                   /*!< @brief Number of items in the dlna_info array */
   const char* service_type;                   /*!< @brief Service type. Would be of the format "urn:schemas-upnp-org:service:serviceType:ver" */
   SSM_UPNP_ServiceHdl service_handle;         /*!< @brief Service handle */
} SSM_UPNP_ClientServiceStructEx;

/** @brief Callback to notify clients about monitored service list. The XML nodes supplied will be owned by the client.
*  Service status tells if the service is active or not active anymore. Client will not be notified with service
*  description document if registered on SSM with this callback.
*/
typedef void (*SSM_UPNP_Client_SubscribeServiceListEx_cb)( SSM_UPNP_ClientHdl client_handle,
                                                           size_t num_services,
                                                           SSM_UPNP_ClientServiceStructEx** service_struct,
                                                           SSM_UPNP_SERVICE_STATUS service_status );


/** @brief Callback to notify clients about vendor specific devices.
 */
typedef void (*SSM_UPNP_Client_VendorDevices_cb)( SSM_UPNP_ClientHdl client_handle,
                                                  const SSM_UPNP_ClientVendorDeviceStruct* device_struct);

/** @brief Callback with action results for a previously requested action.
    Action result XML node contains the message body of the result. Is passed by SSM and
    to be processed / deleted by client. user_tag is a cookie created by SSM to represent a
    UPnP service.
   @param[in] client_handle  SSM UPNP Client handle representing the client
   @param[in] service_handle Handle representing the service
   @param[in] user_tag    Tag passed in by the client when it requested to perform an action.
   @param[out] ret_status  SSM's return status for the action request.
   @param[out] error_code UPnP error code that is set by the remote device to convey the return status of action.
   It could be #SSM_UPNP_SOAP_E_ACTION_SUCCESS for successful completion of action, or
   any other error codes as specified in SSM UPNP interface
   error_text  - Details of the error set by remote device. Can be NULL for a successful action.
  */
typedef void (*SSM_UPNP_Client_Action_cb)( SSM_UPNP_ClientHdl client_handle,
                                           SSM_UPNP_ServiceHdl service_handle,
                                           SSM_UPNP_UserTag user_tag,
                                           SYSTEM_STATUS ret_status,
                                           int32_t error_code,
                                           const char* error_text,
                                           SYSTEMUTIL_XML_Document_t action_result );

/** @brief Callback with event notification results for a specific device and
    service combination. SSM creates the xml document with changed variables and
    passes on the ownership to client. The user_tag is the cookie created and passed by SSM to
    the represent a UPnP service.
    @param[in] client_handle SSM UPNP Client handle representing the client
    @param[in] service_handle Handle representing the service
    @param[in] user_tag    Tag passed in by the client when it requested to perform an action.
    @param[in] num_var the amount of variable in the values document
    @param[in] values the xml document with the evented variables and their values.
  */
typedef void (*SSM_UPNP_Client_Event_cb)( SSM_UPNP_ClientHdl client_handle,
                                          SSM_UPNP_ServiceHdl service_handle,
                                          SSM_UPNP_UserTag user_tag,
                                          size_t num_var,
                                          SYSTEMUTIL_XML_Document_t values );

/** @brief Callback to notify clients about device description document and device BaseURL.
    @param[in] client_handle SSM UPNP Client handle representing the client
    @param[in] service_handle Handle representing the service
    @param[in] user_tag Tag passed in by the client when it requested to retrieve device description.
    @param[in] base_url  evice BaseURL. i.e. device description location. This URL dose not have "/" at
                       the end, e.g. http://ip_address:port
    @param[in] xml_doc  Device description text buffer in client context. Caller is responsible for freeing it.
  */
typedef void (*SSM_UPNP_Client_DeviceDesc_cb)( SSM_UPNP_ClientHdl client_handle,
                                               SSM_UPNP_ServiceHdl service_handle,
                                               SSM_UPNP_UserTag user_tag,
                                               char *base_url,
                                               char *xml_doc);

/** @brief Callback to notify clients about service description document.
    @param[in] client_handle SSM UPNP Client handle representing the client
    @param[in] service_handle Handle representing the service
    @param[in] user_tag  Tag passed in by the client when it requested to retrieve service description.
    @param[in] xml_doc  Service description text buffer in client context. Caller is responsible for freeing it.
  */
typedef void (*SSM_UPNP_Client_ServiceDesc_cb)( SSM_UPNP_ClientHdl client_handle,
                                                SSM_UPNP_ServiceHdl service_handle,
                                                SSM_UPNP_UserTag user_tag,
                                                char *xml_doc);

/** @brief Device stb_capability property string max size - size to be confirmed with architect
  */
#define SSM_UPNP_CLIENT_DEVICE_CAPABILITY_MAX_SIZE (256U)

/** @brief This enum describes device filters.
  */
typedef enum SSM_UPNP_Client_MonitorServicesFilterType_Tag
{
    SSM_UPNP_Client_MonitorServicesFilterType_Undef=0,
    SSM_UPNP_Client_MonitorServicesFilterType_DeviceType,       /**< Device type including version number. */
    SSM_UPNP_Client_MonitorServicesFilterType_ServiceType,      /**< Service type. */
    SSM_UPNP_Client_MonitorServicesFilterType_DeviceProperty,   /**< Device property. */
    SSM_UPNP_Client_MonitorServicesFilterType_LastValue
}   SSM_UPNP_Client_MonitorServicesFilterType;

/** @brief Device type filter for monitoring services. */
typedef struct SSM_UPNP_Client_MonitorServicesFilter_DeviceType_Tag
{
    const char* type; /**< Device type interested in. Must not contain version information. */
    uint8_t version;  /**< Device version interested in. */
} SSM_UPNP_Client_MonitorServicesFilter_DeviceType;

/** @brief Service type filter for monitoring services. */
typedef struct SSM_UPNP_Client_MonitorServicesFilter_ServiceType_Tag
{
    const char* type; /**< Service type interested in. Must not contain version information.
                           To be of the format "serviceType", taken from the UPnP format: "urn:schemas-upnp-org:service:serviceType:ver". */
    uint8_t version;  /**< Currently unused. */
} SSM_UPNP_Client_MonitorServicesFilter_ServiceType;

/** @brief Device property filter for monitoring services. */
typedef struct SSM_UPNP_Client_MonitorServicesFilter_DeviceProperty_Tag
{
    SSM_UPNP_Device_PropertyType type;  /**< Property type interested in. */
    SYSTEMSTRING_Handle string_handle;  /**< Property string. Client keeps ownership of this string handle*/
} SSM_UPNP_Client_MonitorServicesFilter_DeviceProperty;


/** @brief Structure to hold monitored service filters
  */
typedef struct SSM_UPNP_Client_MonitorServicesFilter_Tag
{
    SSM_UPNP_Client_MonitorServicesFilterType type;  /**< The type of filter */
    union
    {
        SSM_UPNP_Client_MonitorServicesFilter_DeviceType device_type;   /**< Device type required. */
        SSM_UPNP_Client_MonitorServicesFilter_ServiceType service_type; /**< Service type required. */
        SSM_UPNP_Client_MonitorServicesFilter_DeviceProperty device_property;   /**< Device property. */
    } filter;  /**< Filter defintion*/
} SSM_UPNP_Client_MonitorServicesFilter;

/**@brief Create a UPnP Client
   @param[out] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  SSM UPNP interface initialised
   @post SSM UPNP Client created.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Create( SSM_UPNP_ClientHdl* client_handle );

/**@brief Destroy a UPnP Client
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance has been created
   @post Client instance destroyed
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Destroy( SSM_UPNP_ClientHdl client_handle );

/**@brief Enable a UPnP client instance
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP Client instance created
   @post UPNP Client instance enabled
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Enable( SSM_UPNP_ClientHdl client_handle );

/**@brief Disable a UPnP Client instance
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Disable( SSM_UPNP_ClientHdl client_handle );

/** @brief Retrieve the last UPNP exception. A client can call this when SSMs client API returns an error status to determine if a UPNP exception has occurred.
               Exception is cleared on return.
    @param[in]  client_handle Client handle
    @param[out] upnp_exception The exception which has occurred since last call
    @retval #SSM_STATUS_OK
    @retval #SSM_STATUS_ERROR
    @pre
    @post Set property value.
    Reasons for failure:
     -#
     -#
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_GetLastUpnpException (
    SSM_UPNP_ClientHdl client_handle,
    SYSTEM_EXCEPTION_Type *upnp_exception);

/**@brief Request to rescan the services on the network. Shall refresh the list
   for the requested client, but updates only changes to the rest of the clients.
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.
   This is a blocking method.
*/
SYSTEM_STATUS SSM_UPNP_ClientRescanServices( SSM_UPNP_ClientHdl client_handle );

/**@brief Monitor the service list from the network given device type and service type. A client is expected to
   unsubscribe any active monitor before creating another one targeting the same set of services
   (for ex: sub-set or super-set of the service list already being monitored).
   @param[in] client_handle Client handle
   @param[in] callback to be called by SSM when it has an update. Pass NULL to unsubscribe.
   @param[in] device_type Device type interested in. Shouldn't contain version information. NULL refers all devices.
   @param[in] device_version Device version interested in. If device_type is NULL, SSM will ignore the version but monitor all devices.
   @param[in] service_type Service type interested in. Shouldn't contain version information. NULL refers all services.
   To be of the format "serviceType", taken from the UPnP format: "urn:schemas-upnp-org:service:serviceType:ver".
   @param[in] persistent_query Boolean value to say if this query need to be persistent.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_MonitorServices( SSM_UPNP_ClientHdl client_handle,
                                               SSM_UPNP_Client_SubscribeServiceList_cb callback,
                                               const char* device_type,
                                               uint8_t device_version,
                                               const char* service_type,
                                               bool persistent_query );

/**@brief Monitor the service list from the network given device type and service type. A client is expected to
  unsubscribe any active monitor before creating another one targeting the same set of services
  (for ex: sub-set or super-set of the service list already being monitored).
  Client registers with SSM through this API will not receive service description document when calling back.
  @param[in] client_handle Client handle
  @param[in] callback to be called by SSM when it has an update. Pass NULL to unsubscribe.
  @param[in] filter_count Filter count client registers
  @param[in] filters Monitor filters client want to register
  @param[in] persistent_query Boolean value to say if this query need to be persistent.
  @retval #SSM_STATUS_OK
  @retval #SSM_STATUS_ERROR
  @pre  Client instance created.
  @post Client instance disabled.
  This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_MonitorServicesEx( SSM_UPNP_ClientHdl client_handle,
                                                 SSM_UPNP_Client_SubscribeServiceListEx_cb callback,
                                                 uint32_t filter_count,
                                                 SSM_UPNP_Client_MonitorServicesFilter *filters,
                                                 bool persistent_query );


/**@brief Perform a search for vendor specific devices on the network given.
   This is a 'one shot' request and SSM will not monitor the device.

   The resulting search request is constructed as follows:

   "urn:<vendor_name>:device:<device_type>:<device_version>"

   It is the clients responsibility to re-request the device discovery if it
   wishes to know if the device is still available.
   The device expire time is notified in the callback.

   @param[in] client_handle Client handle
   @param[in] callback to be called by SSM when it has a response.
              Passing NULL will cause SSM to stop sending vendor device responses.
   @param[in] vendor_name Vendor name to be used to construct the device search request.
   @param[in] device_type Device type of interest. Shouldn't contain version information.
   @param[in] device_version Device version of interest.
   @retval #SSM_UPNP_STATUS_ERROR
   @pre    Client instance created and enabled.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_DiscoverVendorDevices(SSM_UPNP_ClientHdl client_handle,
                                                    SSM_UPNP_Client_VendorDevices_cb callback,
                                                    const char* vendor_name,
                                                    const char* device_type,
                                                    uint8_t device_version);

/**@brief Discard service from the service list.
   @param[in] client_handle Client handle
   @param[in] service_handle Service handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_DiscardService( SSM_UPNP_ClientHdl client_handle,
                                              SSM_UPNP_ServiceHdl service_handle);


/**@brief Invoke an action on a device
   @param[in] client_handle Client handle
   @param[in] service_handle Service handle
   @param[in] user_tag User data to be returned back with callback. This was created by SSM
              to represent a service.
   @param[in] action_name Action name
   @param[in] action_request Action body in a xml document. Client
              creates it and passes the ownership to SSM. The first element
              (e.g. <u:actionName xmlns:u="urn:schemas-upnp-org:service:serviceType:version">)
              in this IXML needs to have the namespace set in the DOMtree.
   @param[in] callback Function to be called upon an action request is processed.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service should have been registered earlier.
   @post Set state variables operations successful.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_InvokeAction( SSM_UPNP_ClientHdl client_handle,
                                            SSM_UPNP_ServiceHdl service_handle,
                                            SSM_UPNP_UserTag user_tag,
                                            const char* action_name,
                                            SYSTEMUTIL_XML_Document_t action_request,
                                            SSM_UPNP_Client_Action_cb callback );

/** @brief Subscribers callback with an error code
   @param[in] client_handle   The handle for the client that subscribed to the service
   @param[in] service_handle  The service handle of the service where the error occurred
   @param[in] user_tag        The user tag passed down by the calling SSM client at subscription
   @param[in] error_code      The actual error. By convention, negative values ar UPNP errors and positive values are SSM errors.

   This function can be used for more than the initial use of SubscribeServiceEvents
*/
typedef void (*SSM_UPNP_Client_Error_cb)( SSM_UPNP_ClientHdl client_handle,
                                          SSM_UPNP_ServiceHdl service_handle,
                                          SSM_UPNP_UserTag user_tag,
                                          SYSTEM_EXCEPTION_Type error_code);


/**@brief Subscribe to the events for a specific service on a device
   @param[in] client_handle Client handle
   @param[in] service_handle Service handle
   @param[in] user_tag User data to be returned back with callback
   @param[in] callback Callback to be called when events are received
   @param[in] error_cb Callback to be called if there are errors on first subscription or renewals
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance should have been created.
   @post Event subscription requested
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_SubscribeServiceEventsEx( SSM_UPNP_ClientHdl client_handle,
                                                        SSM_UPNP_ServiceHdl service_handle,
                                                        SSM_UPNP_UserTag user_tag,
                                                        SSM_UPNP_Client_Event_cb callback,
                                                        SSM_UPNP_Client_Error_cb error_cb );


/**@brief Subscribe to the events for a specific service on a device
   @param[in] a Client handle
   @param[in] b Service handle
   @param[in] c User data to be returned back with callback
   @param[in] d Callback to be called when events are received
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance should have been created.
   @post Event subscription requested
   This is a non-blocking method.
*/
#define SSM_UPNP_Client_SubscribeServiceEvents(a,b,c,d) SSM_UPNP_Client_SubscribeServiceEventsEx((a),(b),(c),(d),NULL)

/**@brief Unsubscribe to the device events for a particular service
   @param[in] client_handle Client handle
   @param[in] service_handle Service handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance should have been created.
   @post Events subscription removed.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_UnSubscribeServiceEvents( SSM_UPNP_ClientHdl client_handle,
                                                        SSM_UPNP_ServiceHdl service_handle );

/**@brief Get service IP address.
   @param[in] client_handle Client handle
   @param[in] service_handle Service handle
   @param[in,out] ip_address Buffer to store the IP address of requested service. Caller should
     ensure sufficient memory is allocated for the IP address.
   @pre  Client instance should have been created.
   @post Service IP retrieved
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_GetServiceIp( SSM_UPNP_ClientHdl client_handle,
                                            SSM_UPNP_ServiceHdl service_handle,
                                            char *ip_address);

/**@brief Get device description xml in text format.
   @param[in] client_handle Client handle
   @param[in] service_handle Service handle
   @param[in] ctx Client context
   @param[in] user_tag User data to be returned back with callback
   @param[in] callback Function to be called upon a device description request is processed.
   @pre  Client instance should have been created and service should have been registered earlier.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_GetDeviceDesc( SSM_UPNP_ClientHdl client_handle,
                                             SSM_UPNP_ServiceHdl service_handle,
                                             SYSTEMUTIL_CTX_Context ctx,
                                             SSM_UPNP_UserTag user_tag,
                                             SSM_UPNP_Client_DeviceDesc_cb callback);

/**@brief Get service description xml in text format.
   @param[in] client_handle Client handle
   @param[in] service_handle Service handle
   @param[in] ctx Client context
   @param[in] user_tag User data to be returned back with callback
   @param[in] callback Function to be called upon a service description request is processed.
   @pre  Client instance should have been created and service should have been registered earlier.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_GetServiceDesc( SSM_UPNP_ClientHdl client_handle,
                                              SSM_UPNP_ServiceHdl service_handle,
                                              SYSTEMUTIL_CTX_Context ctx,
                                              SSM_UPNP_UserTag user_tag,
                                              SSM_UPNP_Client_ServiceDesc_cb callback);

/** @brief Get local MAC address
    @param[out] mac_address  MAC address
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post MAC address retrieved
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    This is a non-blocking method.

*/
SYSTEM_STATUS SSM_UPNP_Client_GetMacAddress( SSM_UPNP_MacAddress mac_address );


/**@brief Client releases the XML document been passed out.
  @param[in] xml_doc XML document to be released
  @pre  Client instance should have been created and service should have been registered earlier.
  @retval #SSM_UPNP_STATUS_OK
  @retval #SSM_UPNP_STATUS_ERROR if client/service handle is invalid or service is not known to client
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_XMLRelease(SYSTEMUTIL_XML_Document_t xml_doc);

/** @brief Set or clear the action timeout for all actions invoked by the client.

    The timeout will be applied to all actions invoked after the call has been made.
    Actions that are currently in progress will not be affected.
    Setting a timeout value of SSM_UPNP_CLIENT_TIMEOUT_INVALID will cause all further actions for
    the client to use the system default value.

    @param[in] client_handle The handle of the client to set the timeout for.
    @param[in] timeout Timeout value in seconds.
    @retval SSM_UPNP_STATUS_OK in case of success.
    @retval SSM_UPNP_STATUS_ERROR in case of failure.
 */
 SYSTEM_STATUS SSM_UPNP_Client_SetActionTimeout(SSM_UPNP_ClientHdl client_handle,
                                                uint32_t timeout);

/** @}
  * End of group SSM_UPNP_CLIENT belonging
  */

/** @}
  * End of group SSM_API belonging
  */

#ifdef __cplusplus
}
#endif

#endif /* SSM_UPNP_CLIENT_H */




