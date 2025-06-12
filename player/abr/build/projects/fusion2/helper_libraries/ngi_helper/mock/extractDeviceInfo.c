/**
******************************************************************
* @file extractDeviceInfo.c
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
#include "extractDeviceInfo.h"
#include "mock_ngi_overview.h"
#include "mock_ngi_print.h"
#include "libjson/cJSON.h"
#include "mocks_priv.h"

static cJSON *global_device_info_JSON;

/* To share the global json variable with  files    only necessary. */
cJSON *get_device_info_global_json(void)
{
  return global_device_info_JSON;
}

void set_device_info_global_json_null(void)
{
  global_device_info_JSON = NULL;
}

static char verifyOui(char *OuiString)
{
  char result = 1, a;
  int counter;
  
  for(counter = 0; counter < 6; counter++)
  {
    a = OuiString[counter];
    if(!(((a >= '0') && (a <= '9')) || ((a >= 'A') && (a <= 'F')) || ((a >= 'a') && (a <= 'f'))))
    {
      result = 0;
      break;
    }
  }
  return result;
}

static uint8_t getDecFromChar(char a)
{
  uint8_t dec;
  if((a >= '0') && (a <= '9'))
    dec = a - '0';
  else if((a >= 'A') && (a <= 'F'))
    dec = a - 'A' + 10;
  else if((a >= 'a') && (a <= 'f'))
    dec = a - 'a' + 10;
  return dec;
}

uint8_t getDecFromString(char *hex)
{
  uint8_t result, lowerbyte, higherbyte;
  lowerbyte = getDecFromChar(hex[1]);
  higherbyte = getDecFromChar(hex[0]);
  result = (higherbyte << 4) | lowerbyte;
  return result;
}

/*This function extracts the json value from the device info file*/
NGI_STATUS
get_device_info_config(char *api, ngi_deviceinfo_request_t * device_info_request, ngi_deviceinfo_response_t * device_info_response)
{
  int counter = 0, max_length = 0;
  cJSON *json1 = NULL, *json2 = NULL, *json3 = NULL;
  NGI_STATUS status = NGI_STATUS_FAILURE;
  char oui[7], oui_frag[3];

  NGI_MOCKS_ENTER();

  status = parseJSONFile(NGI_DEVICE_INFO_FILE, &global_device_info_JSON);
  if(status != NGI_STATUS_OK)
  {
    NGI_MOCKS_ERROR(("Invalid:%s JSON File", NGI_DEVICE_INFO_FILE));
    NGI_MOCKS_EXIT(status);
    return status;
  }
  if(!strcmp(api, "ngi_deviceinfo_get_info"))
  {
    json1 = cJSON_GetObjectItem(global_device_info_JSON, "ngi_deviceinfo_get_info");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "deviceInfo");
        if(json2 != NULL)
        {
          json3 = cJSON_GetObjectItem(json2, "manufacturer");
          if(json3 != NULL)
          {
            max_length = strlen(json3->valuestring);
            if(max_length > NGI_DEVICEINFO_NAME_SIZE)
              max_length = NGI_DEVICEINFO_NAME_SIZE;
            memcpy(device_info_response->get_info_response.deviceInfo.manufacturer, json3->valuestring, max_length);
            device_info_response->get_info_response.deviceInfo.manufacturer[max_length] = '\0';
          }
          json3 = cJSON_GetObjectItem(json2, "manufacturerOUI");
          memset(device_info_response->get_info_response.deviceInfo.manufacturerOUI, 0, sizeof(uint8_t) * 3);
          if(json3 != NULL)
          {
            if((strlen(json3->valuestring) == 6) && verifyOui(json3->valuestring))
            {
              strcpy(oui, json3->valuestring);
              for(counter = 0; counter < 3; counter++)
              {
                memcpy(oui_frag, oui + 2 * counter, sizeof(uint8_t) * 2);
                oui_frag[2] = '\0';
                device_info_response->get_info_response.deviceInfo.manufacturerOUI[2 - counter] = getDecFromString(oui_frag);
              }
            }
          }
          json3 = cJSON_GetObjectItem(json2, "modelName");
          if(json3 != NULL)
          {
            max_length = strlen(json3->valuestring);
            if(max_length > NGI_DEVICEINFO_NAME_SIZE)
              max_length = NGI_DEVICEINFO_NAME_SIZE;
            memcpy(device_info_response->get_info_response.deviceInfo.modelName, json3->valuestring, max_length);
            device_info_response->get_info_response.deviceInfo.modelName[max_length] = '\0';
          }
          json3 = cJSON_GetObjectItem(json2, "description");
          if(json3 != NULL)
          {
            max_length = strlen(json3->valuestring);
            if(max_length > NGINAME_SIZE)
              max_length = NGINAME_SIZE;
            memcpy(device_info_response->get_info_response.deviceInfo.description, json3->valuestring, max_length);
            device_info_response->get_info_response.deviceInfo.description[max_length] = '\0';
          }
          json3 = cJSON_GetObjectItem(json2, "serialNumber");
          if(json3 != NULL)
          {
            max_length = strlen(json3->valuestring);
            if(max_length > NGI_DEVICEINFO_NAME_SIZE)
              max_length = NGI_DEVICEINFO_NAME_SIZE;
            memcpy(device_info_response->get_info_response.deviceInfo.serialNumber, json3->valuestring, max_length);
            device_info_response->get_info_response.deviceInfo.serialNumber[max_length] = '\0';
          }
          json3 = cJSON_GetObjectItem(json2, "hardwareVersion");
          if(json3 != NULL)
          {
            max_length = strlen(json3->valuestring);
            if(max_length > NGI_DEVICEINFO_NAME_SIZE)
              max_length = NGI_DEVICEINFO_NAME_SIZE;
            memcpy(device_info_response->get_info_response.deviceInfo.hardwareVersion, json3->valuestring, max_length);
            device_info_response->get_info_response.deviceInfo.hardwareVersion[max_length] = '\0';
          }
          json3 = cJSON_GetObjectItem(json2, "softwareVersion");
          if(json3 != NULL)
          {
            max_length = strlen(json3->valuestring);
            if(max_length > NGI_DEVICEINFO_NAME_SIZE)
              max_length = NGI_DEVICEINFO_NAME_SIZE;
            memcpy(device_info_response->get_info_response.deviceInfo.softwareVersion, json3->valuestring, max_length);
            device_info_response->get_info_response.deviceInfo.softwareVersion[max_length] = '\0';
          }
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper Device Info File"));
    }
  }
  else if(!strcmp(api, "ngi_deviceinfo_get_uptime"))
  {
    json1 = cJSON_GetObjectItem(global_device_info_JSON, "ngi_deviceinfo_get_uptime");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "uptime");
        if(json2 != NULL)
        {
          device_info_response->get_uptime_response.time = json2->valueint;
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper Device Info File"));
    }
  }
  else if(!strcmp(api, "ngi_deviceinfo_get_use_status"))
  {
    json1 = cJSON_GetObjectItem(global_device_info_JSON, "ngi_deviceinfo_get_use_status");
    if(json1 != NULL)

    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)

      {
        json2 = get_ElementFromValue(json1, "useStatus");
        if(json2 != NULL)
        {
          device_info_response->get_use_status_response.deviceStatus = get_NGIDeviceInfoUseStatusFromString(json2->valuestring);
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Improper Device Info File"));
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

//#define __DEVICEINFO_TEST_CONFIG_FILE_PARSING
#ifdef __DEVICEINFO_TEST_CONFIG_FILE_PARSING
int main()
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_deviceinfo_request_t ngi_request;
  ngi_deviceinfo_response_t ngi_response;
  int counter = 0, noOfElements = 0;
  NGIDeviceInfo deviceinfo;
  status = get_device_info_config("ngi_deviceinfo_get_info", ngi_request, &ngi_response);
  printf("\n ngi_deviceinfo_get_info:");
  print_NGIStatus(status);
  deviceinfo = ngi_response.get_info_response.deviceInfo;
  printNGIDeviceInfo(deviceinfo);
  status = get_device_info_config("ngi_deviceinfo_get_uptime", ngi_request, &ngi_response);
  printf("\n ngi_deviceinfo_get_uptime:");
  print_NGIStatus(status);
  printf("\n uptime:%d", ngi_response.get_uptime_response.time);
  status = get_device_info_config("ngi_deviceinfo_get_use_status", ngi_request, &ngi_response);
  printf("\n ngi_deviceinfo_get_use_status:%s");
  print_NGIStatus(status);
  printf("\ndeviceStatus:%s", get_NGIStringFromValue(ngi_response.get_use_status_response.deviceStatus, NGIDeviceInfoUseStatusList));
  cJSON_Delete(global_device_info_JSON);
  global_device_info_JSON = NULL;
  return 0;
}

#endif                          /*  */
