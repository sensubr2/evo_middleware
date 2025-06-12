/**
******************************************************************
* @file mock_ngi_deviceinfo.c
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
#include <stdio.h>
#include <nds/ngi_deviceinfo.h>
#include "mock_ngi_overview.h"
#include "mock_ngi_deviceinfo.h"
#include "extractDeviceInfo.h"
#include "mocks_priv.h"
#include "ngi_mock_dynamic.h"
#include "mock_ngi_print.h"

extern NGI_STATE mock_ngi_state;

/* Read the Device Information */
NGI_STATUS ngi_deviceinfo_get_info_func(NGIDeviceInfo * const deviceInfo)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_deviceinfo_request_t ngi_request;
  ngi_deviceinfo_response_t ngi_response;
  MockNGIValuesSetId NGIValuesSetId;

  NGI_MOCKS_ENTER();

  /* Check if device is connected and services related to device has been queried
   */
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_DEVICE_INFO);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {
      /* Obtaining Dynamic Values if updated */
      NGIValuesSetId = MOCK_NGI_VALUES_DEVICEINFO_INFO;
      status = mock_ngi_get_dynamic_value(NGIValuesSetId, NULL, deviceInfo);
      ngi_response.get_info_response.deviceInfo = *deviceInfo;

      if(status != NGI_STATUS_OK)
      {
        status = get_device_info_config("ngi_deviceinfo_get_info", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_device_info.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        *deviceInfo = ngi_response.get_info_response.deviceInfo;
#ifdef NGI_MOCKS_DEBUG
        NGI_MOCKS_INFO(("DeviceInfo details:"));
        printNGIDeviceInfo(*deviceInfo);
#endif
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/*Read the Device Uptime*/
NGI_STATUS ngi_deviceinfo_get_uptime_func(NGITime * const uptime)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_deviceinfo_request_t ngi_request;
  ngi_deviceinfo_response_t ngi_response;
  MockNGIValuesSetId NGIValuesSetId;

  NGI_MOCKS_ENTER();
  *uptime = 0;
  /* Check if device is connected and services related to device has been queried
   */
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_DEVICE_INFO);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {
      /* Obtaining Dynamic Values if updated */
      NGIValuesSetId = MOCK_NGI_VALUES_DEVICEINFO_UPTIME;
      status = mock_ngi_get_dynamic_value(NGIValuesSetId, NULL, uptime);
      ngi_response.get_uptime_response.time = *uptime;

      if(status != NGI_STATUS_OK)
      {
        status = get_device_info_config("ngi_deviceinfo_get_uptime", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_device_info.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        *uptime = ngi_response.get_uptime_response.time;
#ifdef NGI_MOCKS_DEBUG
        NGI_MOCKS_INFO(("Uptime:%d", *uptime));
#endif
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;

}

/* Read the Current Use Status*/
NGI_STATUS ngi_deviceinfo_get_use_status_func(NGIDeviceInfoUseStatus * const useStatus)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_deviceinfo_request_t ngi_request;
  ngi_deviceinfo_response_t ngi_response;
  MockNGIValuesSetId NGIValuesSetId;

  NGI_MOCKS_ENTER();
  *useStatus = 0;

  /* Check if device is connected and services related to device has been queried
   */
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_DEVICE_INFO);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {

      /* Obtaining Dynamic Values if updated */
      NGIValuesSetId = MOCK_NGI_VALUES_DEVICEINFO_USE_STATUS;
      status = mock_ngi_get_dynamic_value(NGIValuesSetId, NULL, useStatus);
      ngi_response.get_use_status_response.deviceStatus = *useStatus;

      if(status != NGI_STATUS_OK)
      {
        status = get_device_info_config("ngi_deviceinfo_get_use_status", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_device_info.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        *useStatus = ngi_response.get_use_status_response.deviceStatus;
        NGI_MOCKS_INFO(("\nUseStatus:%d", *useStatus));
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}
