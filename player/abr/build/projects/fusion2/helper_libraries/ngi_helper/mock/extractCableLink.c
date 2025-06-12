/**
******************************************************************
* @file extractCableLink.c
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
#include "extractOverview.h"
#include "extractCableLink.h"
#include "mock_ngi_overview.h"
#include "mocks_priv.h"
#include "mock_ngi_print.h"
#include "libjson/cJSON.h"

static cJSON *global_cable_link_JSON = NULL;

/* To share the global json variable with  files  only necessary. */
cJSON *get_cable_link_global_json(void)
{
  return global_cable_link_JSON;
}

void set_cable_link_global_json_null(void)
{
  global_cable_link_JSON = NULL;
}

/*Function to extract cable link details from cable link file*/
NGI_STATUS get_cable_link_config(char *api, ngi_cablelink_request_t * request, ngi_cablelink_response_t * response)
{
  cJSON *json1 = NULL, *json2 = NULL;
  NGI_STATUS status = NGI_STATUS_FAILURE;

  NGI_MOCKS_ENTER();

  status = parseJSONFile(NGI_CABLE_LINK_FILE, &global_cable_link_JSON);
  if(status != NGI_STATUS_OK)
  {
    NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
    NGI_MOCKS_EXIT(status);
    return status;
  }
  if(!strcmp(api, "ngi_cablelink_get_capabilities"))
  {
    json1 = cJSON_GetObjectItem(global_cable_link_JSON, "ngi_cablelink_get_capabilities");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        status = NGI_STATUS_FAILURE;
        json2 = get_ElementFromValue(json1, "Capabilities");
        if(json2 != NULL)
        {
          json1 = get_ElementFromArray(json2, "dev", request->get_capabilities_request.dev.handle, "Capabilities");
          if(json1 != NULL)

          {
            response->get_capabilities_response.capabilities.features = json1->valueint;
            status = NGI_STATUS_OK;
          }
        }
      }
      if(status == NGI_STATUS_FAILURE)
          NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
    }
  }
  else if(!strcmp(api, "ngi_cablelink_get_info"))
  {
    json1 = cJSON_GetObjectItem(global_cable_link_JSON, "ngi_cablelink_get_info");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        status = NGI_STATUS_FAILURE;
        json2 = get_ElementFromValue(json1, "CableLinkInfos");
        if(json2 != NULL)
        {
          json1 = get_ElementFromArray(json2, "dev", request->get_info_request.dev.handle, "CableLinkInfo");
          if(json1 != NULL)
          {
            json2 = cJSON_GetObjectItem(json1, "state");
            if(json2)
            {
              response->get_info_response.info.state = get_NGICableLinkStateFromString(json2->valuestring);
              status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "scanStatus");
            if(json2)
            {
              response->get_info_response.info.scanStatus = get_NGICableLinkScanStatusListFromString(json2->valuestring);
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "annex");
            if(json2)
            {
              response->get_info_response.info.annex = get_NGICableLinkAnnexListFromString(json2->valuestring);
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "downstreamSNR");
            if(json2)

            {
              response->get_info_response.info.downstreamSNR = json2->valueint;
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "downstreamFrequency");
            if(json2)

            {
              response->get_info_response.info.downstreamFrequency = json2->valueint;
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "downstreamSymbolRate");
            if(json2)
            {
              response->get_info_response.info.downstreamSymbolRate = json2->valueint;
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "downstreamModulation");
            if(json2)
            {
              response->get_info_response.info.downstreamModulation = get_NGICableLinkModulationListFromString(json2->valuestring);
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "downstreamChannelID");
            if(json2)
            {
              response->get_info_response.info.downstreamChannelID = json2->valueint;
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else

            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "downstreamPowerLevel");
            if(json2)
            {
              response->get_info_response.info.downstreamPowerLevel = json2->valueint;
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "upstreamFrequency");
            if(json2)
            {
              response->get_info_response.info.upstreamFrequency = json2->valueint;
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "upstreamModulation");
            if(json2)
            {
              response->get_info_response.info.upstreamModulation = get_NGICableLinkModulationListFromString(json2->valuestring);;
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "upstreamChannelID");
            if(json2)

            {
              response->get_info_response.info.upstreamChannelID = json2->valueint;
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "upstreamSymbolRate");
            if(json2)
            {
              response->get_info_response.info.upstreamSymbolRate = json2->valueint;
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
            json2 = cJSON_GetObjectItem(json1, "upstreamPowerLevel");
            if(json2)
            {
              response->get_info_response.info.upstreamPowerLevel = json2->valueint;
              if(status == NGI_STATUS_OK)
                status = NGI_STATUS_OK;
            }
            else
            {
              status = NGI_STATUS_FAILURE;
              NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_CABLE_LINK_FILE));
            }
          }
        }
      }
    }
  }
  else if(!strcmp(api, "ngi_cablelink_set_scanlist"))
  {
    json1 = cJSON_GetObjectItem(global_cable_link_JSON, "ngi_cablelink_set_scanlist");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

//#define __NGI_MOCK__EXTRACTCABLELINK_H__
#ifdef __NGI_MOCK__EXTRACTCABLELINK_H__
int main()
{
  NGI_STATUS status;
  NGIDevice dev;
  ngi_cablelink_request_t ngi_cablelink_request;
  ngi_cablelink_response_t ngi_cablelink_response;
  NGICableLinkFrequency CableLinkFrequency[] = {
    1, 2, 3, 4, 5
  };
  dev.handle = 12345;
  ngi_cablelink_request.get_capabilities_request.dev.handle = 12345;
  status = get_cable_link_config("ngi_cablelink_get_capabilities", &ngi_cablelink_request, &ngi_cablelink_response);
  printf("\nngi_cablelink_get_capabilities:");
  print_NGIStatus(status);
  if(status == NGI_STATUS_OK)
    printf("\nCapabilites returned :%d", ngi_cablelink_response.get_capabilities_response.capabilities.features);

  ngi_cablelink_request.get_info_request.dev.handle = 12345;
  status = get_cable_link_config("ngi_cablelink_get_info", &ngi_cablelink_request, &ngi_cablelink_response);
  printf("\nngi_cablelink_get_info:");
  print_NGIStatus(status);
  if(status == NGI_STATUS_OK)
    printNGICableLinkInfo(ngi_cablelink_response.get_info_response.info);

  ngi_cablelink_request.get_info_request.dev.handle = 23456;
  status = get_cable_link_config("ngi_cablelink_get_info", &ngi_cablelink_request, &ngi_cablelink_response);
  printf("\nngi_cablelink_get_info:");
  print_NGIStatus(status);
  if(status == NGI_STATUS_OK)
    printNGICableLinkInfo(ngi_cablelink_response.get_info_response.info);

  ngi_cablelink_request.set_scanlist_request.dev.handle = 12345;
  ngi_cablelink_request.set_scanlist_request.frequencies = CableLinkFrequency;
  ngi_cablelink_request.set_scanlist_request.nbFreq = sizeof(CableLinkFrequency) / sizeof(NGICableLinkFrequency);
  status = get_cable_link_config("ngi_cablelink_set_scanlist", &ngi_cablelink_request, &ngi_cablelink_response);
  printf("\nngi_cablelink_set_scanlist:");
  print_NGIStatus(status);
  cJSON_Delete(global_cable_link_JSON);
  global_cable_link_JSON = NULL;
  return 0;
}
#endif
