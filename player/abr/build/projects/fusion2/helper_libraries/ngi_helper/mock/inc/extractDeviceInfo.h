/**
******************************************************************
* @file extractDeviceInfo.h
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
#ifndef __MOCK_NGI_EXTRACTDEVICEINFO_H__
#define __MOCK_NGI_EXTRACTDEVICEINFO_H__

#include "nds/ngi_deviceinfo.h"
#include "libjson/cJSON.h"

cJSON *get_device_info_global_json(void);
void set_device_info_global_json_null(void);

typedef union __ngi_deviceinfo_request_t
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_deviceinfo_request_t;

typedef struct __ngi_deviceinfo_get_info_response_t
{
  NGIDeviceInfo deviceInfo;
} ngi_deviceinfo_get_info_response_t;

typedef struct __ngi_deviceinfo_get_uptime_response_t
{
  NGITime time;
} ngi_deviceinfo_get_uptime_response_t;

typedef struct __ngi_deviceinfo_get_use_status_response_t
{
  NGIDeviceInfoUseStatus deviceStatus;
} ngi_deviceinfo_get_use_status_response_t;

typedef union __ngi_deviceinfo_response_t
{
  ngi_deviceinfo_get_info_response_t get_info_response;
  ngi_deviceinfo_get_use_status_response_t get_use_status_response;
  ngi_deviceinfo_get_uptime_response_t get_uptime_response;
} ngi_deviceinfo_response_t;

uint8_t getDecFromString(char *hex);


/*Function to extract information from device info config file*/
NGI_STATUS
get_device_info_config(char *api, ngi_deviceinfo_request_t * device_info_request, ngi_deviceinfo_response_t * device_info_response);

#endif                          /*  */
