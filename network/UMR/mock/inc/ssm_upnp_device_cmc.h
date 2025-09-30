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

#ifndef SSM_UPNP_DEVICE_CMC_H
#define SSM_UPNP_DEVICE_CMC_H

#include "ssm_upnp_device.h"
SYSTEM_STATUS SSM_UPNP_Device_CreateServiceEx( SSM_UPNP_DeviceHdl device_handle,
                                             const char* service_file_name,
                                             const char* service_domain,
                                              const char* service_type,
                                              uint8_t service_version,
                                              SSM_UPNP_ServiceHdl *service_handle );
 	
#endif