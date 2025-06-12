/**
******************************************************************
* @file mock_ngi_cablelink.c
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
#include <stdlib.h>
#include <string.h>
#include <nds/ngi_cablelink.h>
#include "mock_ngi_overview.h"
#include "mock_ngi_cablelink.h"
#include "extractCableLink.h"
#include "mocks_priv.h"
#include "mock_ngi_print.h"
#include "ngi_mock_dynamic.h"

typedef struct __cablelinkFreq_t
{
  NGICableLinkFrequency *frequencies;
  uint8_t nbFreq;
} cableLinkFreq_t;

static char scanlist_supported = 0;
static char scan_completed = 0;
static cableLinkFreq_t cableLinkFreq = { NULL, 0 };

static char store_frequencies_list(NGICableLinkFrequency * frequencies, uint8_t nbFreq)
{
  cableLinkFreq.frequencies = (NGICableLinkFrequency *) malloc(sizeof(NGICableLinkFrequency) * nbFreq);
  if(cableLinkFreq.frequencies == NULL)
    return 0;
  memcpy(cableLinkFreq.frequencies, frequencies, sizeof(NGICableLinkFrequency) * nbFreq);
  cableLinkFreq.nbFreq = nbFreq;
  return 1;
}

void del_frequencies_list()
{
  if(cableLinkFreq.frequencies)
    free(cableLinkFreq.frequencies);
  cableLinkFreq.frequencies = NULL;
  cableLinkFreq.nbFreq = 0;
}

/*Get Capabilities for a particular device*/
NGI_STATUS ngi_cablelink_get_capabilities_func(const NGIDevice * dev, NGICableLinkCapabilities * const capabilities)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_cablelink_request_t ngi_request;
  ngi_cablelink_response_t ngi_response;
  MockNGIValuesSetId NGIValuesSetId;

  NGI_MOCKS_ENTER();

  /* Check if device is connected and services related to device has been queried
   */
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_CABLE_LINK_CONFIG);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {
      NGIValuesSetId = MOCK_NGI_VALUES_CABLELINK_CAPABILITIES;
      status = mock_ngi_get_dynamic_value(NGIValuesSetId, (void *)dev, capabilities);
      ngi_response.get_capabilities_response.capabilities = *capabilities;

      if(status != NGI_STATUS_OK)
      {
        ngi_request.get_capabilities_request.dev = *dev;
        status = get_cable_link_config("ngi_cablelink_get_capabilities", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_device_info.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        *capabilities = ngi_response.get_capabilities_response.capabilities;
        if((capabilities->features) & NGI_CABLELINK_FEATURE_SCANLIST)
          scanlist_supported = 1;
        NGI_MOCKS_INFO(("capabilities:%d", capabilities->features));
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/*Get Cablelink info for a device*/
NGI_STATUS ngi_cablelink_get_info_func(const NGIDevice * dev, NGICableLinkInfo * const info)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_cablelink_request_t ngi_request;
  ngi_cablelink_response_t ngi_response;
  MockNGIValuesSetId NGIValuesSetId;

  NGI_MOCKS_ENTER();

  /* Check if device is connected and services related to device has been queried
   */
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_CABLE_LINK_CONFIG);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {
      NGIValuesSetId = MOCK_NGI_VALUES_CABLELINK_INFO;
      status = mock_ngi_get_dynamic_value(NGIValuesSetId, (void *)dev, info);
      ngi_response.get_info_response.info = *info;

      if(status != NGI_STATUS_OK)
      {
        ngi_request.get_info_request.dev = *dev;
        status = get_cable_link_config("ngi_cablelink_get_info", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_device_info.json file = 0x%x ", status));
      }
      if(status == NGI_STATUS_OK)
      {
        *info = ngi_response.get_info_response.info;
        if(info->scanStatus == NGI_CABLELINK_SCAN_STATUS_COMPLETED_LIST_OK)
          scan_completed = 1;
#ifdef NGI_MOCKS_DEBUG
        printNGICableLinkInfo(*info);
#endif
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/* Set Scan list for a particular device
*/
NGI_STATUS ngi_cablelink_set_scanlist_func(const NGIDevice * dev, const NGICableLinkFrequency * frequencies, uint8_t nbFreq)
{

  NGI_STATUS status = NGI_STATUS_FAILURE;
  NGI_SERVICE_STATE_T *service = NULL;
  ngi_cablelink_request_t ngi_request;
  ngi_cablelink_response_t ngi_response;

  NGI_MOCKS_ENTER();
  if(scanlist_supported != 1)
  {
    NGI_MOCKS_ERROR(("Custom ScanList Not supported"));
    status = NGI_STATUS_NOT_SUPPORTED;
    NGI_MOCKS_EXIT(status);
    return status;
  }

  if(scan_completed == 1)
  {
    NGI_MOCKS_ERROR(("Scan Already Successfully Completed.No Scan Started"));
    status = NGI_STATUS_OK;
    NGI_MOCKS_EXIT(status);
    return status;
  }

  /* Check if device is connected and services related to device has been queried
   */
  if(mock_ngi_state & NGI_STATE_CONNECTED)
  {
    /*Check if vt table has been obtained for device_info service */
    service = get_service_state(NGI_SERVICE_CABLE_LINK_CONFIG);
    if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
    {
      if(frequencies == NULL)
      {
        del_frequencies_list();
        status = NGI_STATUS_OK;
        NGI_MOCKS_EXIT(status);
        return status;
      }
      ngi_request.set_scanlist_request.dev = *dev;
      ngi_request.set_scanlist_request.frequencies = (NGICableLinkFrequency *)frequencies;
      ngi_request.set_scanlist_request.nbFreq = nbFreq;
      if(!store_frequencies_list((NGICableLinkFrequency *)frequencies, nbFreq))
      {
        status = NGI_STATUS_NO_MEMORY;
      }
      else
      {
        status = get_cable_link_config("ngi_cablelink_set_scanlist", &ngi_request, &ngi_response);
        NGI_MOCKS_INFO(("The value of state as read from the ngi_device_info.json file = 0x%x ", status));
      }
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}
