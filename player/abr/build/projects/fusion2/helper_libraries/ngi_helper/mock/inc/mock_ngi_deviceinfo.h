/**
******************************************************************
* @file mock_ngi_deviceinfo.h
*
* Copyright (c) NDS Limited 2010
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*
******************************************************************
*/
#ifndef __NGI_MOCK_MOCKNGIDEVICEINFO_H__
#define __NGI_MOCK_MOCKNGIDEVICEINFO_H__

#include <nds/ngi_deviceinfo.h>

/* Read the device info*/
NGI_STATUS ngi_deviceinfo_get_info_func(NGIDeviceInfo * const deviceInfo);

/*Read the Device Uptime*/
NGI_STATUS ngi_deviceinfo_get_uptime_func(NGITime * const uptime);

/* Read the Current Use Status*/
NGI_STATUS ngi_deviceinfo_get_use_status_func(NGIDeviceInfoUseStatus * const useStatus);

#endif                          /*  */
