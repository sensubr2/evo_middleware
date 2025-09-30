
#include "system_common.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"

SSM_UPNP_DeviceHdl my_device_handle;
SSM_UPNP_ServiceHdl my_service_handle;
SSM_UPNP_ServiceHdl my_listener_handle;

SYSTEM_STATUS my_return_status = SSM_STATUS_OK;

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
	device_handle = &my_device_handle;
	return my_return_status;
}

SYSTEM_STATUS SSM_UPNP_Device_CreateServiceEx( SSM_UPNP_DeviceHdl device_handle,
                                                      const char* service_file_name,
                                                      const char* service_domain,
                                                      const char* service_type,
                                                      uint8_t service_version,
                                                      SSM_UPNP_ServiceHdl *service_handle )
{
	service_handle = &my_service_handle;
	return my_return_status;

}


SYSTEM_STATUS SSM_UPNP_Device_CreateService( SSM_UPNP_DeviceHdl device_handle,
                                            const char* service_file_name,
                                            const char* service_type,
                                            uint8_t service_version,
                                            SSM_UPNP_ServiceHdl *service_handle )
{
	service_handle = &my_service_handle;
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


SYSTEM_STATUS SSM_UPNP_SetDeviceProperty(SSM_UPNP_DevicePropertyType property, SYSTEMSTRING_Handle string_handle)
{
    SYSTEM_STATUS status = SSM_STATUS_OK;
	return status;
}



