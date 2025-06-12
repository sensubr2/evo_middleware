/**
******************************************************************
* @file mocks_ngi_overview.c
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
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <nds/ngi_deviceinfo.h>
#include <nds/ngi_wanipconnection.h>
#include <nds/ngi_cablelink.h>
#include "extractOverview.h"
#include "extractDeviceInfo.h"
#include "mock_ngi_overview.h"
#include "mock_ngi_deviceinfo.h"
#include "mock_ngi_wanipconnection.h"
#include "mock_ngi_lanhost.h"
#include "mock_ngi_cablelink.h"
#include "mock_ngi_wifi.h"
#include "mock_ngi_print.h"
#include "libjson/cJSON.h"
#include "mocks_priv.h"

static cJSON *global_overview_JSON;

/* To share the global json variable with  files
    only necessary. */
cJSON *get_overview_global_json(void)
{
  return global_overview_JSON;
}

void set_overview_global_json_null(void)
{
  global_overview_JSON = NULL;
}

/* Function to retrieve ngi status from the global json*/
NGI_STATUS get_NGIStatus(cJSON * Json)
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  cJSON *json1 = NULL;
  json1 = cJSON_GetObjectItem(Json, "NGI_STATUS");
  if(json1 != NULL)
    status = get_NGIStatusFromString(json1->valuestring);
  return status;
}

/*Function to retrieve elements under "Value" Object */
cJSON *get_ElementFromValue(cJSON * object, char *string)
{
  cJSON *json1 = NULL;
  json1 = cJSON_GetObjectItem(object, "Value");
  if(json1 != NULL)
  {
    json1 = cJSON_GetObjectItem(json1, string);
  }
  return json1;
}

cJSON *get_ElementFromArray(cJSON * json1, char *indexString, uint32_t indexValue, char *responseString)
{
  cJSON *json2 = NULL, *json3 = NULL, *json4 = NULL;
  uint32_t numElements = 0, counter = 0;
  NGIService service = NGI_SERVICE_UNDEF;

  if(json1->type == cJSON_Array)
  {
    numElements = cJSON_GetArraySize(json1);
    if(numElements > 0)
    {
      for(counter = 0; counter < numElements; counter++)
      {
        json2 = cJSON_GetArrayItem(json1, counter);
        if(json2)
        {
          json3 = cJSON_GetObjectItem(json2, indexString);
          if(json3)
          {
            if(!strcmp(indexString, "service"))
            {
              service = get_NGIServiceFromString(json3->valuestring);
              if(service == indexValue)
              {
                json4 = cJSON_GetObjectItem(json2, responseString);
                break;
              }
            }
            else
            {
              if(json3->valueint == indexValue)
              {
                json4 = cJSON_GetObjectItem(json2, responseString);
                break;
              }
            }
          }
        }
      }
    }
  }
  return json4;
}

/*Function to parse JSON file"fileName" and updated the JSON structure
  passed with the json structure*/
NGI_STATUS parseJSONFile(char *fileName, cJSON ** JSON)
{
  FILE *fd = NULL;
  char *buf = NULL;
  NGI_STATUS status = NGI_STATUS_OK;
  int length = 0;

  NGI_MOCKS_ENTER();

  if(*JSON == NULL)
  {
    fd = fopen(fileName, "r");
    if(fd == NULL)
    {
      NGI_MOCKS_ERROR(("File:%s could not be openend", fileName));
      status = NGI_STATUS_FAILURE;
      return status;
    }
    fseek(fd, 0, SEEK_END);
    length = ftell(fd);
    fseek(fd, 0, SEEK_SET);
    buf = malloc((length + 1) * sizeof(char));
    if(buf == NULL)
    {
      fclose(fd);
      status = NGI_STATUS_NO_MEMORY;
      NGI_MOCKS_ERROR(("Memory Could not be allocated"));
      NGI_MOCKS_EXIT(status);
      return status;
    }
    if(length != fread(buf, 1, length, fd))
    {
      fclose(fd);
      NGI_MOCKS_ERROR(("\n File:%s could not be completely read", fileName));
      status = NGI_STATUS_FAILURE;
      NGI_MOCKS_EXIT(status);
      return status;
    }
    buf[length] = '\0';
    fclose(fd);
    *JSON = cJSON_Parse(buf);
    if(*JSON == NULL)
    {
      status = NGI_STATUS_FAILURE;
      NGI_MOCKS_ERROR(("\n File:%s has improper JSON format", fileName));
      NGI_MOCKS_EXIT(status);
      return status;
    }
    free(buf);
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

/*This function extracts the response based on the request from ngi overview file*/
NGI_STATUS get_overview_config(char *api, ngi_get_overview_request_t * overview_request, ngi_get_overview_response_t * overview_response)
{
  int counter = 0, numElements = 0;
  cJSON *json1 = NULL, *json2 = NULL;
  NGI_STATUS status = NGI_STATUS_FAILURE;

  NGI_MOCKS_ENTER();
  status = parseJSONFile(NGI_OVERVIEW_FILE, &global_overview_JSON);
  if(status != NGI_STATUS_OK)
  {
    NGI_MOCKS_ERROR(("Could not parser JSON file:%s", NGI_OVERVIEW_FILE));
    NGI_MOCKS_EXIT(status);
    return status;
  }
  if(!strcmp(api, "ngi_initialise"))
 {
    json1 = cJSON_GetObjectItem(global_overview_JSON, "version");
    if(json1 != NULL)
    {
        if(json1->valueint >= 3)
        {

        }
        else
        {
            printf("Asserting in ngi_initialise as we found mismatch between json files and the library.");
            assert(0);
        }
            
    }
    else
    {
        printf("TEMP:Asserting in ngi_initialise as we found mismatch between json files and the library.");
        assert(0);
    }
    json1 = cJSON_GetObjectItem(global_overview_JSON, "ngi_initialise");
    if(json1 != NULL)
      status = get_NGIStatus(json1);
    else
    {
      NGI_MOCKS_ERROR(("Invalid Overview JSON file"));
    }
  }
  else if(!strcmp(api, "ngi_connect"))
  {
    json1 = cJSON_GetObjectItem(global_overview_JSON, "ngi_connect");
    if(json1 != NULL)
      status = get_NGIStatus(json1);
    else
    {
      NGI_MOCKS_ERROR(("Invalid Overview JSON file"));
    }
  }
  else if(!strcmp(api, "ngi_terminate"))
  {
    json1 = cJSON_GetObjectItem(global_overview_JSON, "ngi_terminate");
    if(json1 != NULL)
      status = get_NGIStatus(json1);
    else
    {
      NGI_MOCKS_ERROR(("Invalid Overview JSON file"));
    }
  }
  else if(!strcmp(api, "ngi_disconnect"))
  {
    json1 = cJSON_GetObjectItem(global_overview_JSON, "ngi_disconnect");
    if(json1 != NULL)
      status = get_NGIStatus(json1);
    else
    {
      NGI_MOCKS_ERROR(("Invalid Overview JSON file"));
    }
  }
  else if(!strcmp(api, "ngi_get_num_devices"))
  {
    overview_response->ngi_get_num_devices_response.nbDev = 0;
    json1 = cJSON_GetObjectItem(global_overview_JSON, "ngi_get_num_devices");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "nbDev");
        overview_response->ngi_get_num_devices_response.nbDev = json2->valueint;
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Invalid Overview JSON file"));
    }
  }
  else if(!strcmp(api, "ngi_get_device"))
  {
    overview_response->ngi_get_device_response.dev.handle = 0;
    json1 = cJSON_GetObjectItem(global_overview_JSON, "ngi_get_device");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "devs");
        if(json2)
        {
          json1 = get_ElementFromArray(json2, "idx", (*overview_request).ngi_get_device_request.idx + 1, "dev");
          if(json1)
            overview_response->ngi_get_device_response.dev.handle = json1->valueint;
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Invalid Overview JSON file"));
    }
  }
  else if(!strcmp(api, "ngi_get_device_num_services"))
  {
    overview_response->ngi_get_device_num_services_response.ndServ = 0;
    json1 = cJSON_GetObjectItem(global_overview_JSON, "ngi_get_device_num_services");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "nbServs");
        if(json2 != NULL)
        {
          json1 = get_ElementFromArray(json2, "dev", (*overview_request).ngi_get_device_num_services_request.dev.handle, "nbServ");
          if(json1 != NULL)
            overview_response->ngi_get_device_num_services_response.ndServ = json1->valueint;
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Invalid Overview JSON file"));
    }
  }
  else if(!strcmp(api, "ngi_get_device_services"))
  {
    json1 = cJSON_GetObjectItem(global_overview_JSON, "ngi_get_device_services");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "services");
        if(json2)
        {
          json1 = get_ElementFromArray(json2, "dev", (*overview_request).ngi_get_device_services_request.dev.handle, "services");
          if(json1 != NULL)
          {
            for(counter = 0; counter < MAX_NUMBER_OF_SERVICES_PER_DEVICES; counter++)
              overview_response->ngi_get_device_services_response.service[counter] = NGI_SERVICE_UNDEF;
            numElements = cJSON_GetArraySize(json1);
            overview_response->ngi_get_device_services_response.numServices = numElements;
            for(counter = 0; counter < numElements; counter++)
            {
              json2 = cJSON_GetArrayItem(json1, counter);
              overview_response->ngi_get_device_services_response.service[counter] = get_NGIServiceFromString(json2->valuestring);
            }
          }
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Invalid Overview JSON file"));
    }
  }
  else if(!strcmp(api, "ngi_get_service_version"))
  {
    overview_response->ngi_get_service_version_response.version = 0;
    json1 = cJSON_GetObjectItem(global_overview_JSON, "ngi_get_service_version");
    if(json1 != NULL)
    {
      status = get_NGIStatus(json1);
      if(status == NGI_STATUS_OK)
      {
        json2 = get_ElementFromValue(json1, "versions");
        if(json2)
        {
          json1 = get_ElementFromArray(json2, "service", (*overview_request).ngi_get_service_version_request.service, "version");
          if(json1)
            overview_response->ngi_get_service_version_response.version = json1->valueint;
        }
      }
    }
    else
    {
      NGI_MOCKS_ERROR(("Invalid Overview JSON file"));
    }
  }
  else if(!strcmp(api, "ngi_get_service_vt"))
  {
    NGIService service = NGI_SERVICE_UNDEF;
    uint32_t version = 0;
    NGIDeviceInfoVTable_v1 *ptr_NGIDeviceInfoVTable_v1 = NULL;
    NGIWANIPConnectionVTable_v1 *ptr_NGIWANIPConnectionVTable_v1 = NULL;
    NGILANHostVTable_v1 *ptr_NGILANHostVTable_v1 = NULL;
    NGICableLinkVTable_v1 *ptr_NGICableLinkVTable_v1 = NULL;
    NGIWifiConfiguration_v2 *ptr_NGIWiFiVTable_v2 = NULL; 


    service = (*overview_request).ngi_get_service_vt_request.service;
    version = (*overview_request).ngi_get_service_vt_request.version;
    status = NGI_STATUS_NOT_SUPPORTED;
    if((service == NGI_SERVICE_DEVICE_INFO) && (version == 1))
    {
      if((*overview_request).ngi_get_service_vt_request.size < sizeof(NGIDeviceInfoVTable_v1))
      {
        status = NGI_STATUS_NO_MEMORY;
        NGI_MOCKS_ERROR(("Not Enough memory allocated"));
      }
      else
      {
        ptr_NGIDeviceInfoVTable_v1 = overview_response->ngi_get_service_vt_response.vt;
#ifndef __DEVICEINFO_TEST_CONFIG_FILE_PARSING
#ifndef __WIFI_TEST_CONFIG_FILE_PARSING
        ptr_NGIDeviceInfoVTable_v1->get_info = ngi_deviceinfo_get_info_func;
        ptr_NGIDeviceInfoVTable_v1->get_uptime = ngi_deviceinfo_get_uptime_func;
        ptr_NGIDeviceInfoVTable_v1->get_use_status = ngi_deviceinfo_get_use_status_func;
#endif
#endif
        status = NGI_STATUS_OK;
      }
    }
    else if((service == NGI_SERVICE_WAN_IP_CONNECTION) && (version == 1))
    {
      if((*overview_request).ngi_get_service_vt_request.size < sizeof(NGIWANIPConnectionVTable_v1))
      {
        status = NGI_STATUS_NO_MEMORY;
        NGI_MOCKS_ERROR(("Not Enough memory allocated"));
      }
      else
      {
        ptr_NGIWANIPConnectionVTable_v1 = overview_response->ngi_get_service_vt_response.vt;
#ifndef __WIFI_TEST_CONFIG_FILE_PARSING
            ptr_NGIWANIPConnectionVTable_v1->get_capabilities = ngi_wanipconnection_get_capabilities_func; 
            ptr_NGIWANIPConnectionVTable_v1->get_config = ngi_wanipconnection_get_config_func;
            ptr_NGIWANIPConnectionVTable_v1->control = ngi_wanipconnection_control_func;
            ptr_NGIWANIPConnectionVTable_v1->get_status_info = ngi_wanipconnection_get_status_info_func;
            ptr_NGIWANIPConnectionVTable_v1->get_port_mapping_num_entries = ngi_wanipconnection_get_port_mapping_num_entries_func;
            ptr_NGIWANIPConnectionVTable_v1->get_port_mapping_table = ngi_wanipconnection_get_port_mapping_table_func;
            ptr_NGIWANIPConnectionVTable_v1->add_port_mapping = ngi_wanipconnection_add_port_mapping_func;
            ptr_NGIWANIPConnectionVTable_v1->del_port_mapping = ngi_wanipconnection_del_port_mapping_func;
            ptr_NGIWANIPConnectionVTable_v1->open_event_queue = ngi_wanipconnection_open_event_queue_func;
            ptr_NGIWANIPConnectionVTable_v1->close_event_queue = ngi_wanipconnection_close_event_queue_func;
            ptr_NGIWANIPConnectionVTable_v1->subscribe_events = ngi_wanipconnection_subscribe_events_func;
            ptr_NGIWANIPConnectionVTable_v1->get_event = ngi_wanipconnection_get_event_func;
#endif
            status = NGI_STATUS_OK;
      }
    }
    else if((service == NGI_SERVICE_LAN_HOST_CONFIG) && (version == 1))
    {
      if((*overview_request).ngi_get_service_vt_request.size < sizeof(NGILANHostVTable_v1))
      {
        status = NGI_STATUS_NO_MEMORY;
        NGI_MOCKS_ERROR(("Not Enough memory allocated"));
      }
      else
      {
        ptr_NGILANHostVTable_v1 = overview_response->ngi_get_service_vt_response.vt;

        ptr_NGILANHostVTable_v1->get_capabilities = ngi_lanhost_get_capabilities_func; 
        ptr_NGILANHostVTable_v1->get_dhcp_server_config = ngi_lanhost_get_dhcp_server_config_func;
        ptr_NGILANHostVTable_v1->set_dhcp_server_config = ngi_lanhost_set_dhcp_server_config_func;
        ptr_NGILANHostVTable_v1->get_preassigned_addr_num_entries = ngi_lanhost_get_preassigned_addr_num_entries_func;
        ptr_NGILANHostVTable_v1->get_preassigned_addr_entries = ngi_lanhost_get_preassigned_addr_entries_func;
        ptr_NGILANHostVTable_v1->add_preassigned_addr = ngi_lanhost_add_preassigned_addr_func;
        ptr_NGILANHostVTable_v1->del_preassigned_addr = ngi_lanhost_del_preassigned_addr_func;
        ptr_NGILANHostVTable_v1->get_ip_interfaces_num_entries = ngi_lanhost_get_ip_interfaces_num_entries_func;
        ptr_NGILANHostVTable_v1->get_ip_interfaces = ngi_lanhost_get_ip_interfaces_func;
        ptr_NGILANHostVTable_v1->add_ip_interface = ngi_lanhost_add_ip_interface_func;
        ptr_NGILANHostVTable_v1->del_ip_interface = ngi_lanhost_del_ip_interface_func;
        ptr_NGILANHostVTable_v1->dhcp_alg_set_config = ngi_lanhost_dhcp_alg_set_config_func;
        ptr_NGILANHostVTable_v1->dhcp_alg_get_info = ngi_lanhost_dhcp_alg_get_info_func;
        ptr_NGILANHostVTable_v1->dhcp_alg_initiate_search = ngi_lanhost_dhcp_alg_initiate_search_func;
        ptr_NGILANHostVTable_v1->dhcp_alg_cancel_search = ngi_lanhost_dhcp_alg_cancel_search_func;
        ptr_NGILANHostVTable_v1->dhcp_alg_get_search_status = ngi_lanhost_dhcp_alg_get_search_status_func;
            status = NGI_STATUS_OK;
      }
    }
    else if((service == NGI_SERVICE_CABLE_LINK_CONFIG) && (version == 1))
    {
      if((*overview_request).ngi_get_service_vt_request.size < sizeof(NGICableLinkVTable_v1))
      {
        status = NGI_STATUS_NO_MEMORY;
        NGI_MOCKS_ERROR(("Not Enough memory allocated"));
      }
      else
      {
        ptr_NGICableLinkVTable_v1 = overview_response->ngi_get_service_vt_response.vt;
#ifndef __WIFI_TEST_CONFIG_FILE_PARSING
        ptr_NGICableLinkVTable_v1->get_capabilities = ngi_cablelink_get_capabilities_func;
        ptr_NGICableLinkVTable_v1->get_info = ngi_cablelink_get_info_func;
        ptr_NGICableLinkVTable_v1->set_scanlist = ngi_cablelink_set_scanlist_func;
#endif
        status = NGI_STATUS_OK;
      }
    }
    else if((service == NGI_SERVICE_WIFI_CONFIGURATION) && (version == 2))
    {
    	ptr_NGIWiFiVTable_v2 = overview_response->ngi_get_service_vt_response.vt;
	ptr_NGIWiFiVTable_v2->get_capabilities = ngi_wifi_get_capabilities_func;
	ptr_NGIWiFiVTable_v2->interface_configure = ngi_wifi_interface_configure_func;
	ptr_NGIWiFiVTable_v2->interface_get_config = 	ngi_wifi_interface_get_config_func;
	ptr_NGIWiFiVTable_v2->reset_default_settings = ngi_wifi_reset_default_settings_func;
	
	ptr_NGIWiFiVTable_v2->open_event_queue = ngi_wifi_open_event_queue_func;
	ptr_NGIWiFiVTable_v2->close_event_queue =ngi_wifi_close_event_queue_func;
	ptr_NGIWiFiVTable_v2->subscribe_events = 	ngi_wifi_subscribe_events_func;
	ptr_NGIWiFiVTable_v2->get_event = ngi_wifi_get_event_func;
	
	ptr_NGIWiFiVTable_v2->scan_request = ngi_wifi_scan_request_func;
	ptr_NGIWiFiVTable_v2->abort_scan_request = ngi_wifi_abort_scan_request_func;
	ptr_NGIWiFiVTable_v2->get_num_scan_result_entries = ngi_wifi_get_num_scan_result_entries_func;
	ptr_NGIWiFiVTable_v2->scan_retrieve_results = ngi_wifi_scan_retrieve_results_func;
	
	ptr_NGIWiFiVTable_v2->get_access_point_info = ngi_wifi_get_access_point_info_func;

	ptr_NGIWiFiVTable_v2->set_connection_config = ngi_wifi_set_connection_config_func;
	ptr_NGIWiFiVTable_v2->get_connection_info = ngi_wifi_get_connection_info_func;
       
	ptr_NGIWiFiVTable_v2->set_connection_config_ex = ngi_wifi_set_connection_config_ex_func;
	ptr_NGIWiFiVTable_v2->get_connection_info_ex = ngi_wifi_get_connection_info_ex_func;
 
	ptr_NGIWiFiVTable_v2->get_connection_info = ngi_wifi_get_connection_info_func;
	ptr_NGIWiFiVTable_v2->connect = ngi_wifi_connect_func;
	ptr_NGIWiFiVTable_v2->disconnect = ngi_wifi_disconnect_func;
	
	ptr_NGIWiFiVTable_v2->power_control = ngi_wifi_power_control_func;
	ptr_NGIWiFiVTable_v2->power_get_state = ngi_wifi_power_get_state_func;
	
	ptr_NGIWiFiVTable_v2->wps_initiate_registration = ngi_wifi_wps_initiate_registration_func;
	ptr_NGIWiFiVTable_v2->wps_cancel_registration = ngi_wifi_wps_cancel_registration_func;
	ptr_NGIWiFiVTable_v2->wps_get_credentials = ngi_wifi_wps_get_credentials_func;
	ptr_NGIWiFiVTable_v2->wps_generate_dev_pwd = ngi_wifi_wps_generate_dev_pwd_func;
	
	ptr_NGIWiFiVTable_v2->ap_configure = ngi_wifi_ap_configure_func;
	ptr_NGIWiFiVTable_v2->ap_get_config = ngi_wifi_ap_get_config_func;
	ptr_NGIWiFiVTable_v2->ap_get_num_associated_devices = ngi_wifi_ap_get_num_associated_devices_func;
	ptr_NGIWiFiVTable_v2->ap_get_associated_device_addr = ngi_wifi_ap_get_associated_device_addr_func;
	
	ptr_NGIWiFiVTable_v2->ap_configure_access_control_list = ngi_wifi_ap_configure_access_control_list_func;
	ptr_NGIWiFiVTable_v2->ap_get_access_control_list_num_entries = ngi_wifi_ap_get_access_control_list_num_entries_func;
	ptr_NGIWiFiVTable_v2->ap_get_access_control_list = ngi_wifi_ap_get_access_control_list_func;
	ptr_NGIWiFiVTable_v2->ap_get_num_denied_sta = ngi_wifi_ap_get_num_denied_sta_func;
	ptr_NGIWiFiVTable_v2->ap_retrieve_denied_sta_list = ngi_wifi_ap_retrieve_denied_sta_list_func;
	ptr_NGIWiFiVTable_v2->ap_reset_denied_sta_list = 	ngi_wifi_ap_reset_denied_sta_list_func;
	status = NGI_STATUS_OK;
    }
    else if((service == NGI_SERVICE_POWER_MANAGEMENT) && (version == 1))
    {
    }
    else if((service == NGI_SERVICE_QOS_MANAGEMENT) && (version == 1))
    {
    }
    else if((service == NGI_SERVICE_LAYER_3_FORWARDING) && (version == 1))
    {
    }
    else if((service == NGI_SERVICE_LAN_ETH_CONFIG) && (version == 1))
    {
    }
    else if((service == NGI_SERVICE_BRIDGE_CONFIG) && (version == 1))
    {
    }
  }
  NGI_MOCKS_EXIT(status);
  return status;
}

//#define __OVERVIEW_TEST_CONFIG_FILE_PARSING
#ifdef __OVERVIEW_TEST_CONFIG_FILE_PARSING

int main()
{
  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;
  int counter = 0, noOfElements = 0;

  status = get_overview_config("ngi_initialise", &ngi_request, &ngi_response);
  printf("\n ngi_initialise:");
  print_NGIStatus(status);
  status = get_overview_config("ngi_connect", &ngi_request, &ngi_response);
  printf("\n ngi_connect:");
  print_NGIStatus(status);
  status = get_overview_config("ngi_disconnect", &ngi_request, &ngi_response);
  printf("\n ngi_disconnect:");
  print_NGIStatus(status);
  status = get_overview_config("ngi_terminate", &ngi_request, &ngi_response);
  printf("\n ngi_terminate:");
  print_NGIStatus(status);
  status = get_overview_config("ngi_get_num_devices", &ngi_request, &ngi_response);
  printf("\n ngi_get_num_devices:");
  print_NGIStatus(status);
  printf("\n ngi_get_num_devices:No of devices:%d", ngi_response.ngi_get_num_devices_response.nbDev);
  noOfElements = ngi_response.ngi_get_num_devices_response.nbDev;
  for(counter = 1; counter <= noOfElements; counter++)
  {
    ngi_request.ngi_get_device_request.idx = counter;
    status = get_overview_config("ngi_get_device", &ngi_request, &ngi_response);
    printf("\n ngi_get_num_devices:");
    print_NGIStatus(status);
    printf("\n ngi_get_device index:%d dev:%d", counter, ngi_response.ngi_get_device_response.dev.handle);
  }
  ngi_request.ngi_get_device_num_services_request.dev.handle = 12345;
  status = get_overview_config("ngi_get_device_num_services", &ngi_request, &ngi_response);
  printf("\n ngi_get_device_num_services:");
  print_NGIStatus(status);
  printf("\nngi_get_device_num_services handle:12345 num_services:%d", ngi_response.ngi_get_device_num_services_response.ndServ);
  ngi_request.ngi_get_device_num_services_request.dev.handle = 23456;
  status = get_overview_config("ngi_get_device_num_services", &ngi_request, &ngi_response);
  printf("\n ngi_get_device_num_services:");
  print_NGIStatus(status);
  printf("\nngi_get_device_num_services handle:23456 num_services:%d", ngi_response.ngi_get_device_num_services_response.ndServ);
  ngi_request.ngi_get_device_services_request.dev.handle = 12345;
  status = get_overview_config("ngi_get_device_services", ngi_request, &ngi_response);
  printf("\n ngi_get_device_services:");
  print_NGIStatus(status);
  for(counter = 0; counter < ngi_response.ngi_get_device_services_response.numServices; counter++)
  {
    printf("\nngi_get_device_services handle:12345 service: %d", ngi_response.ngi_get_device_services_response.service[counter]);
  }
  ngi_request.ngi_get_device_services_request.dev.handle = 34567;
  status = get_overview_config("ngi_get_device_services", &ngi_request, &ngi_response);
  printf("\n ngi_get_device_services:");
  print_NGIStatus(status);
  for(counter = 0; counter < ngi_response.ngi_get_device_services_response.numServices; counter++)
  {
    printf("\nngi_get_device_services handle:34567 service: %d", ngi_response.ngi_get_device_services_response.service[counter]);
  }
  ngi_request.ngi_get_service_version_request.service = NGI_SERVICE_WAN_IP_CONNECTION;
  status = get_overview_config("ngi_get_service_version", &ngi_request, &ngi_response);
  printf("\n ngi_get_service_version:");
  print_NGIStatus(status);
  printf("\nVersion number of service NGI_SERVICE_WAN_IP_CONNECTION is:%d", ngi_response.ngi_get_service_version_response.version);
  ngi_request.ngi_get_service_version_request.service = NGI_SERVICE_DEVICE_INFO;

//      ngi_request.ngi_get_service_version_request.service = 100;
  status = get_overview_config("ngi_get_service_version", &ngi_request, &ngi_response);
  printf("\n ngi_get_service_version:");
  print_NGIStatus(status);
  printf("\nVersion number of service NGI_SERVICE_DEVICE_INFO is:%d", ngi_response.ngi_get_service_version_response.version);
  ngi_request.ngi_get_service_vt_request.version = 1;
  ngi_request.ngi_get_service_version_request.service = NGI_SERVICE_DEVICE_INFO;
  status = get_overview_config("ngi_get_service_vt", &ngi_request, &ngi_response);
  printf("\n ngi_get_service_vt:");
  print_NGIStatus(status);
  cJSON_Delete(global_overview_JSON);
  global_overview_JSON = NULL;
}

#endif                          /*  */
