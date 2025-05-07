
#include "system_common.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"
#include "ssm_upnp_client.h"

SSM_UPNP_DeviceHdl my_device_handle;
SSM_UPNP_ServiceHdl my_service_handle;
SSM_UPNP_ServiceHdl my_listener_handle;

SYSTEM_STATUS my_return_status = SSM_STATUS_OK;
void setReturnStatus(uint32_t value);

void setReturnStatus(uint32_t value)
{
	my_return_status = value;
	return;

}
SYSTEM_STATUS SSM_UPNP_Init(void)
{
	return my_return_status;
}


SYSTEM_STATUS SSM_UPNP_Term(void)
{
	return my_return_status;
}



SYSTEM_STATUS SSM_UPNP_Device_CreateEx( SSM_UPNP_DeviceType device_type, SSM_UPNP_DeviceHdl *device_handle)
{
	*device_handle = my_device_handle;
	return my_return_status;
}

SYSTEM_STATUS SSM_UPNP_Device_CreateService( SSM_UPNP_DeviceHdl device_handle,
                                            const char* service_file_name,
                                            const char* service_type,
                                            uint8_t service_version,
                                            SSM_UPNP_ServiceHdl *service_handle )
{
	*service_handle = my_service_handle;
	return my_return_status;
}

SYSTEM_STATUS SSM_UPNP_Device_CreateServiceEx( SSM_UPNP_DeviceHdl device_handle,
                                             const char* service_file_name,
                                             const char* service_domain,
                                              const char* service_type,
                                              uint8_t service_version,
                                              SSM_UPNP_ServiceHdl *service_handle )
 	{
		*service_handle = my_service_handle;
		return my_return_status;
	}


SYSTEM_STATUS SSM_UPNP_Device_ServiceAction_AddAsyncCallback( SSM_UPNP_ServiceHdl service_handle,
																  const char* action_name,
																  SSM_UPNP_Service_Action_Async_Callback_t callback )
{
	return my_return_status;
}

SYSTEM_STATUS SSM_UPNP_RegisterUPnPListener( SSM_UPNP_ListenerHdl* listener_handle,
                                             SSM_UPNP_StartStopCallback_t callback )
{
	listener_handle = &my_listener_handle;
	return my_return_status;
}

SYSTEM_STATUS SSM_UPNP_Device_Enable(SSM_UPNP_DeviceHdl device_handle,int16_t expiry_time)
{
	return my_return_status;
}


SYSTEM_STATUS SSM_UPNP_UnRegisterUPnPListener(SSM_UPNP_ListenerHdl listener_handle)
{
	return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_Device_Disable(SSM_UPNP_DeviceHdl device_handle)
{
	return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_Disable( void )
{
    return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_Stop(void)
{
    return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_SetNetworkAddress(const char* ip_addr)
{
    return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_Start(void)
{
    return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_Enable( void )
{
    return my_return_status;
}

SYSTEM_STATUS SSM_UPNP_Advertise( void )
{
    return my_return_status;
}

SYSTEM_STATUS SSM_UPNP_DiagInit(void)
{
    return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_SetMacAddress( SSM_UPNP_MacAddress mac_address )
{
    return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_SetDeviceProperty(SSM_UPNP_DevicePropertyType property, SYSTEMSTRING_Handle string_handle)
{
    return my_return_status;
}

SYSTEM_STATUS SSM_UPNP_Device_DestroyService(SSM_UPNP_ServiceHdl service_handle)
{
	return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_Device_Destroy(SSM_UPNP_DeviceHdl device_handle)
{
	return my_return_status;
}


SYSTEM_STATUS SSM_UPNP_Device_ServiceActionResults(SSM_UPNP_ServiceHdl service_handle,const char * action_name,SYSTEMUTIL_XML_Node_t action_request,SYSTEMUTIL_XML_Node_t action_result,int32_t * p_error_code,char * * p_error_text,void * cookie)
{
	return my_return_status;
}

SYSTEM_STATUS SSM_UPNP_Device_Service_SetStateVariablesFromStrings( SSM_UPNP_ServiceHdl service_handle,
                                                                    size_t num_variables,
                                                                    const char** p_names,
                                                                    const char** p_values )
{
	int i = 0;
	for (i=0;i<num_variables;i++)
	{
		printf("\nSTATE VAR : %s \n",p_names[i]);
		printf("\nSTATE VAR VALUE : %s \n",p_values[i]);
	}
	return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_Device_Service_GetStateVariablesAsStrings( SSM_UPNP_ServiceHdl  service_handle,
                                                                         size_t num_variables,
                                                                         char** p_names,
                                                                         char** p_values)

{
	return my_return_status;
}
SYSTEM_STATUS SSM_UPNP_Device_ServiceAction_AddSyncCallback( SSM_UPNP_ServiceHdl service_handle,
                                                                    const char * action_name,
                                                                    SSM_UPNP_Service_Action_Sync_Callback_t callback)
{
	return my_return_status;
}


SYSTEM_STATUS SSM_UPNP_Client_Create( SSM_UPNP_ClientHdl* client_handle ){	return my_return_status;}

/**@brief Destroy a UPnP Client
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance has been created
   @post Client instance destroyed
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Destroy( SSM_UPNP_ClientHdl client_handle ){	return my_return_status;}

/**@brief Enable a UPnP client instance
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP Client instance created
   @post UPNP Client instance enabled
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Enable( SSM_UPNP_ClientHdl client_handle ){	return my_return_status;}

/**@brief Disable a UPnP Client instance
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Disable( SSM_UPNP_ClientHdl client_handle ){	return my_return_status;}

/** @brief Retrieve the last UPNP exception. A client can call this when SSMs client API returns an error status to determine if a UPNP exception has occured.
               Exception is cleared on return.
    @param[in]  client_handle Client handle
    @param[out] exception The exception which has occurred since last call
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
    SYSTEM_EXCEPTION_Type *exception){	return my_return_status;}

/**@brief Request to rescan the services on the network. Shall refresh the list
   for the requested client, but updates only changes to the rest of the clients.
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.
   This is a blocking method.
*/
SYSTEM_STATUS SSM_UPNP_ClientRescanServices( SSM_UPNP_ClientHdl client_handle ){	return my_return_status;}

/**@brief Monitor the service list from the network given device type and service type. A client is expected to
   unsubscribe any active monitor before creating another one targetting the same set of services
   (for ex: sub-set or super-set of the service list already being monitored).
   @param[in] client_handle Client handle
   @param[in] callback to be called by SSM when it has an update. Pass NULL to unsubscribe.
   @param[in] device_type Device type intersted in. Shouldn't contain version information. NULL refers all devices.
   @param[in] device_version Device version intersted in. If device_type is NULL, SSM will ignore the version but monitor all devices.
   @param[in] service_type Service type intersted in. Shouldn't contain version information. NULL refers all services.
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
                                               bool persistent_query ){	return my_return_status;}

/**@brief Perform a search for vendor specific devices on the network given.
   This is a 'one shot' request and SSM will not monitor the device.

   The resulting search request is constructed as follows:

   "urn:<vendor_name>:device:<device_type>:<device_version>"

   It is the clients responsibility to re-request the device discovery if it
   wishes to know if the device is still available.
   The device expiry time is notified in the callback.

   @param[in] client_handle Client handle
   @param[in] callback to be called by SSM when it has a response.
              Passing NULL will cause SSM to stop sending vendor device responses.
   @param[in] vendor_name Vendor name to be used to construct the device search request.
   @param[in] device_type Device type of interest. Shouldn't contain version information.
   @param[in] device_version Device version of interest.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre    Client instance created and enabled.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_DiscoverVendorDevices(SSM_UPNP_ClientHdl client_handle,
                                                    SSM_UPNP_Client_VendorDevices_cb callback,
                                                    const char* vendor_name,
                                                    const char* device_type,
                                                    uint8_t device_version){	return my_return_status;}

/**@brief Discard service from the service list.
   @param[in] client_handle Client handle
   @param[in] service_hanlde Service handle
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
                                              SSM_UPNP_ServiceHdl service_handle){	return my_return_status;}


/**@brief Invoke an action on a device
   @param[in] client_handle Client handle
   @param[in] service_handle Sevice handle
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
                                            SSM_UPNP_Client_Action_cb callback ){	return my_return_status;}

/**@brief Subscribe to the events for a specific service on a device
   @param[in] client_handle Client handle
   @param[in] service_handle Sevice handle
   @param[in] user_tag User data to be returned back with callback
   @param[in] callback Callback to be called when events are received
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance should have been created.
   @post Event subscription successful
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_SubscribeServiceEvents( SSM_UPNP_ClientHdl client_handle,
                                                      SSM_UPNP_ServiceHdl service_handle,
                                                      SSM_UPNP_UserTag user_tag,
                                                      SSM_UPNP_Client_Event_cb callback ){	return my_return_status;}

/**@brief Unsubscribe to the device events for a particular service
   @param[in] client_handle Client handle
   @param[in] service_handle Sevice handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance should have been created.
   @post Events subscription removed.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_UnSubscribeServiceEvents( SSM_UPNP_ClientHdl client_handle,
                                                        SSM_UPNP_ServiceHdl service_handle ){	return my_return_status;}

/**@brief Get service IP address.
   @param[in] client_handle Client handle
   @param[in] service_hanlde Service handle
   @param[in/out] ip_address Buffer to store the IP address of requested service. Caller should 
     ensure sufficient memory is allocated for the IP address.
   @pre  Client instance should have been created.
   @post Service IP retrieved
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_GetServiceIp( SSM_UPNP_ClientHdl client_handle,
                                            SSM_UPNP_ServiceHdl service_handle,
                                            char *ip_address){	return my_return_status;}

/**@brief Get device description xml in text format.
   @param[in] client_handle Client handle
   @param[in] service_hanlde Service handle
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
                                             SSM_UPNP_Client_DeviceDesc_cb callback){	return my_return_status;}

/**@brief Get service description xml in text format.
   @param[in] client_handle Client handle
   @param[in] service_hanlde Service handle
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
                                              SSM_UPNP_Client_ServiceDesc_cb callback){	return my_return_status;}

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
SYSTEM_STATUS SSM_UPNP_Client_GetMacAddress( SSM_UPNP_MacAddress mac_address ){	return my_return_status;}


/**@brief Client releases the XML document been passed out.
  @param[in] xml_doc XML document to be released
  @pre  Client instance should have been created and service should have been registered earlier.
  @retval #SSM_UPNP_STATUS_OK
  @retval #SSM_UPNP_STATUS_ERROR if client/service handle is invalid or service is not known to client
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_XMLRelease(SYSTEMUTIL_XML_Document_t xml_doc){	return my_return_status;}

/** @brief Set or clear the action timeout for all actions invoked by the client.

    The timeout will be applied to all actions invoked after the call has been made. 
    Actions that are currently in progress will not be affected. 
    Setting a timeout value of SSM_UPNP_CLIENT_TIMEOUT_INVALID will cause all further actions for 
    the client to use the system default value. 

    @param[in] client_handle The handle of the client to set the timeout for.
    @param[in] timeout Timeout value in seconds.
    @retval SSM_UPNP_STATUS_OK in case of success.
    @retval SSM_UPNP_STATUS_ERROR in case of faliure.
 */
 SYSTEM_STATUS SSM_UPNP_Client_SetActionTimeout(SSM_UPNP_ClientHdl client_handle,
                                                uint32_t timeout){	return my_return_status;}



SYSTEM_STATUS SSM_UPNP_SetClientStringProperty(
    SSM_UPNP_ClientPropertyType property,
    uint16_t num_params,
    SYSTEMSTRING_Handle *param ){	return my_return_status;}

SYSTEM_STATUS SSM_UPNP_SetClientLangProperty(
    SSM_UPNP_ClientPropertyType property,
	uint16_t num_params,
    SYSTEMLANG_ISO639 *param){	return my_return_status;}


