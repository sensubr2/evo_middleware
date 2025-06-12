/**
******************************************************************
* @file mock_ngi_overview.c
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
#include <nds/ngi_common.h>
#include "extractOverview.h"
#include "mock_ngi_overview.h"
#include "mock_ngi_cablelink.h"
#include "mock_ngi_lanhost.h"
#include "extractDeviceInfo.h"
#include "extractCableLink.h"
#include "mocks_priv.h"
#include "mock_ngi_wanipconnection.h"
#include "extractWanipconnection.h"
#include "extractWiFi.h"
#include "extractLanhost.h"

/* Date Format: YYYY-MM-DD */
static const char _ngi_last_updated_date[] = "2011-11-18"; /**< @brief NGI Helper baseline Date */
static const char _ngi_baseline[] = "V2.0.6"; /**< @brief NGI Helper baseline Version */

NGI_STATE mock_ngi_state = NGI_STATE_UNINITALIZED;

NGI_STATUS ngi_initialise(const int priority)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;
  int res = 0;

  printf("\nNgi Helper Mock last updated date:%s", _ngi_last_updated_date);
  printf("\nNgi Helper Mock Baseline:%s", _ngi_baseline);

  NGI_MOCKS_ENTER();
  NGI_MOCKS_INFO(("priority:%d", priority));

  if(mock_ngi_state == NGI_STATE_UNINITALIZED)
  {
    status = get_overview_config("ngi_initialise", &ngi_request, &ngi_response);
    NGI_MOCKS_INFO(("The value of state as read from the ngi_overview.json file = 0x%x ", status));
    if(status == NGI_STATUS_OK)
    {
    /*priority to be decided*/
      res = create_update_value_listener_thread(priority);
      if (res < 0)  
      {
        NGI_MOCKS_EXIT(NGI_STATUS_FAILURE);      
        return NGI_STATUS_FAILURE;
      }

      res = create_event_posting_thread(priority);
      if(res < 0)
      {
        NGI_MOCKS_EXIT(NGI_STATUS_FAILURE);
        return NGI_STATUS_FAILURE;
      }
      mock_ngi_state = NGI_STATE_INITALIZED;
      ngi_lanhost_get_default_params();
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

NGI_STATUS ngi_connect(const struct sockaddr_storage * addr)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;

  NGI_MOCKS_ENTER();
  if(mock_ngi_state == NGI_STATE_INITALIZED)
  {
    status = get_overview_config("ngi_connect", &ngi_request, &ngi_response);
    NGI_MOCKS_INFO(("The value of state as read from the ngi_overview.json file = 0x%x ", status));
    if(status == NGI_STATUS_OK)
      mock_ngi_state = NGI_STATE_CONNECTED;
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

NGI_STATUS ngi_disconnect(void)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;

  NGI_MOCKS_ENTER();
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    status = get_overview_config("ngi_disconnect", &ngi_request, &ngi_response);
    NGI_MOCKS_INFO(("The value of state as read from the ngi_overview.json file = 0x%x ", status));
    if(status == NGI_STATUS_OK)
      mock_ngi_state = NGI_STATE_INITALIZED;
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

NGI_STATUS ngi_terminate(void)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;
  cJSON *json = NULL;

  NGI_MOCKS_ENTER();
  if((mock_ngi_state == NGI_STATE_INITALIZED) || (mock_ngi_state & NGI_STATE_CONNECTED))
  {
    status = get_overview_config("ngi_terminate", &ngi_request, &ngi_response);
    NGI_MOCKS_INFO(("The value of state as read from the ngi_overview.json file = 0x%x ", status));
    if(status == NGI_STATUS_OK)
    {
      mock_ngi_state = NGI_STATE_UNINITALIZED;
      terminate_event_posting_thread();
    }
  }
  destroy_device_list();

  json = get_overview_global_json();
  if(json != NULL)
  {
    cJSON_Delete(json);
    set_overview_global_json_null();
    json = NULL;
  }

  json = get_device_info_global_json();
  if(json != NULL)
  {
    cJSON_Delete(json);
    set_device_info_global_json_null();
    json = NULL;
  }

  json = get_cable_link_global_json();
  if(json != NULL)
  {
    cJSON_Delete(json);
    set_cable_link_global_json_null();
    json = NULL;
  }

  json = get_wanipconnection_global_json();
  if(json != NULL)
  {
    cJSON_Delete(json);
    set_wanipconnection_global_json_null();
    json = NULL;
  }

  json = get_wifi_global_json();
  {
    cJSON_Delete(json);
    set_wifi_global_json_null();
    json = NULL;
  }

  json = get_lanhost_global_json();
  {
    cJSON_Delete(json);
    set_lanhost_global_json_null();
    json = NULL;
  }

/* Delete the frequenciew list used in Cablelink
*/
  del_frequencies_list();

/*Exit the update value thread*/
  exit_update_value_listner_thread();

/*Destroy the Linked lists*/
  destroy_update_value_lists();

  NGI_MOCKS_EXIT(status);
  return status;
}

NGI_STATUS ngi_get_num_devices(uint32_t * const nbDev)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;

  NGI_MOCKS_ENTER();
  *nbDev = 0;
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    status = get_overview_config("ngi_get_num_devices", &ngi_request, &ngi_response);
    NGI_MOCKS_INFO(("The value of state as read from the ngi_overview.json file = 0x%x ", status));
    if(status == NGI_STATUS_OK)
    {
      *nbDev = ngi_response.ngi_get_num_devices_response.nbDev;
      NGI_MOCKS_INFO(("\nNum of devices:%d", *nbDev));
      if(*nbDev > 0)
        mock_ngi_state = mock_ngi_state | NGI_STATE_NUM_DEVICE_OBTAINED;
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

NGI_STATUS ngi_get_device(NGIDevice * const dev, uint32_t idx)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();
  NGI_MOCKS_INFO(("Device index:%d", idx));
  if(mock_ngi_state & NGI_STATE_NUM_DEVICE_OBTAINED)
  {
    ngi_request.ngi_get_device_request.idx = idx;
    status = get_overview_config("ngi_get_device", &ngi_request, &ngi_response);
    NGI_MOCKS_INFO(("The value of state as read from the ngi_overview.json file = 0x%x ", status));
    if(status == NGI_STATUS_OK)
    {
      /* Add elements to devices list and update status for the device
       */
      dev->handle = ngi_response.ngi_get_device_response.dev.handle;
      NGI_MOCKS_INFO(("\nDevice handle for index:%d is:%d", idx, dev->handle));
      device_state = add_device_to_list(*dev);
      if(device_state != NULL)
      {
        device_state->state = NGI_STATE_DEVICE_OBTAINED;
      }
      else
      {
        dev->handle = 0;
        status = NGI_STATUS_NO_MEMORY;
        NGI_MOCKS_ERROR(("Not enough Memory"));
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

NGI_STATUS ngi_get_device_num_services(const NGIDevice * dev, uint32_t * const nbServ)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();
  NGI_MOCKS_INFO(("Number of services to be retrieved for device:%d", dev->handle));
  device_state = get_device_from_list_by_value(*dev);
  if(device_state != NULL)
  {
    if(device_state->state & NGI_STATE_DEVICE_OBTAINED)
    {
      ngi_request.ngi_get_device_num_services_request.dev.handle = dev->handle;
      status = get_overview_config("ngi_get_device_num_services", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_overview.json file = 0x%x ", status));
      /* Set bool to identify that num of service for device has been queried */
      if(status == NGI_STATUS_OK)
      {
        *nbServ = ngi_response.ngi_get_device_num_services_response.ndServ;
        device_state->numServices = ngi_response.ngi_get_device_num_services_response.ndServ;
        device_state->state = device_state->state | NGI_STATE_DEVICE_NUM_SERVICE_OBTAINED;
        NGI_MOCKS_INFO(("Number of services for device handle:%d is:%d", dev->handle, *nbServ));
      }
    }
  }
  else
  {
    status = NGI_STATUS_UNKNOWN_DEVICE;
    NGI_MOCKS_ERROR(("Unknown device queried"));
  }

  NGI_MOCKS_EXIT(status);
  return status;
}

NGI_STATUS ngi_get_device_services(const NGIDevice * dev, NGIService * const services)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;
  uint32_t counter, numElements;
  NGI_DEVICE_STATE_T *device_state = NULL;

  NGI_MOCKS_ENTER();
  NGI_MOCKS_INFO(("Services to be retrieved for device:%d", dev->handle));
  device_state = get_device_from_list_by_value(*dev);
  if(device_state != NULL)
  {
    if(device_state->state & NGI_STATE_DEVICE_NUM_SERVICE_OBTAINED)
    {
      ngi_request.ngi_get_device_services_request.dev.handle = dev->handle;
      status = get_overview_config("ngi_get_device_services", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_overview.json file = 0x%x ", status));
      if(status == NGI_STATUS_OK)
      {
        numElements = ngi_response.ngi_get_device_services_response.numServices;
        if((device_state->numServices != numElements) || (numElements > MAX_NUMBER_OF_SERVICES_PER_DEVICES))
        {
	  NGI_MOCKS_ERROR(("numElements = %d device_state->numServices = %d MAX_NUMBER_OF_SERVICES_PER_DEVICES = %d\n",numElements,device_state->numServices,MAX_NUMBER_OF_SERVICES_PER_DEVICES));	
          NGI_MOCKS_ERROR(("Error in ngi_overview.json file. The number of services configured for the device (%d) "
                           "in ngi_get_device_num_services does not match with ngi_get_device_services.", dev->handle));
          return NGI_STATUS_FAILURE;
        }
        device_state->numServices = numElements;
        for(counter = 0; counter < numElements; counter++)
        {
          services[counter] = ngi_response.ngi_get_device_services_response.service[counter];
          NGI_MOCKS_INFO(("Service obtained for device handle:%d is:0x%x", dev->handle, services[counter]));
          device_state->services[counter] = services[counter];
        }

        device_state->state = NGI_STATE_DEVICE_SERVICE_OBTAINED;
      }
    }
  }
  else
  {
    status = NGI_STATUS_UNKNOWN_DEVICE;
    NGI_MOCKS_ERROR(("Unknown device queried"));
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

NGI_STATUS ngi_get_service_version(NGIService service, NGIServiceVersion * const version)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;
  NGI_SERVICE_STATE_T *service_state = NULL;

  NGI_MOCKS_ENTER();
  NGI_MOCKS_INFO(("Version to be queried for service:%d", service));
  service_state = get_service_state(service);
  if(service_state == NULL)
  {
    status = NGI_STATUS_INVALID_PARAMS;
    NGI_MOCKS_ERROR(("Unknown Service Queried"));
  }
  else
  {
    if((mock_ngi_state == NGI_STATE_INITALIZED) || (mock_ngi_state & NGI_STATE_CONNECTED))
    {

      ngi_request.ngi_get_service_version_request.service = service;
      status = get_overview_config("ngi_get_service_version", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_overview.json file = 0x%x ", status));
      if(status == NGI_STATUS_OK)
      {
        *version = ngi_response.ngi_get_service_version_response.version;
        service_state->state = NGI_STATE_SERVICE_VERSION_OBTAINED;
        service_state->version = *version;
        NGI_MOCKS_INFO(("Version for service:%d is:%d", service, *version));
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

NGI_STATUS ngi_get_service_vt(NGIService service, void *const vt, uint32_t vt_size)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;
  NGI_SERVICE_STATE_T *service_state = NULL;

  NGI_MOCKS_ENTER();
  service_state = get_service_state(service);
  if(service_state == NULL)
  {
    status = NGI_STATUS_INVALID_PARAMS;
    NGI_MOCKS_ERROR(("Unknown Service queried"));
  }
  else
  {
    if(service_state->state & NGI_STATE_SERVICE_VERSION_OBTAINED)
    {
      ngi_request.ngi_get_service_vt_request.version = service_state->version;
      ngi_request.ngi_get_service_vt_request.service = service;
      ngi_request.ngi_get_service_vt_request.size = vt_size;
      ngi_response.ngi_get_service_vt_response.vt = vt;

      status = get_overview_config("ngi_get_service_vt", &ngi_request, &ngi_response);
      NGI_MOCKS_INFO(("The value of state as read from the ngi_overview.json file = 0x%x ", status));
      if(status == NGI_STATUS_OK)
        service_state->state = (service_state->state | NGI_STATE_SERVICE_VT_OBTAINED);
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}
