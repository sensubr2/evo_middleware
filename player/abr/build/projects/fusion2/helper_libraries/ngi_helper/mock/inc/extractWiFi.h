/**
******************************************************************
* @file extractWiFi.h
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
#ifndef __MOCK_NGI_EXTRACTWIFI_H__
#define __MOCK_NGI_EXTRACTWIFI_H__

#include "nds/ngi_wifi.h"
#include "libjson/cJSON.h"

cJSON *get_wifi_global_json(void);
void set_wifi_global_json_null(void);

/* Request Structues */
typedef struct
{
  NGIDevice device;
} ngi_wifi_get_capabilities_request_t;

typedef struct
{
  NGIDevice dev;
  NGIWifiInterfaceConfig interfaceConfig;
} ngi_wifi_interface_configure_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_interface_get_config_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_reset_default_settings_request_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_open_event_queue_request_t;

typedef struct
{
  int fd;
} ngi_wifi_close_event_queue_request_t;

typedef struct
{
  int fd;
  uint32_t events;
} ngi_wifi_subscribe_events_request_t;

typedef struct
{
  int fd;
} ngi_wifi_get_event_request_t;

typedef struct
{
  NGIDevice dev;
  uint8_t band;
} ngi_wifi_scan_request_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_abort_scan_request_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_get_num_scan_result_entries_request_t;

typedef struct
{
  NGIDevice dev;
  uint32_t index;
} ngi_wifi_scan_retrieve_results_request_t;

typedef struct
{
  NGIDevice dev;
  NGIWifiMacAddress BSSID;
} ngi_wifi_get_info_request_t;

typedef struct
{
  NGIDevice dev;
  NGIWifiAP AP;
  NGIWifiConnect connectionKey;
} ngi_wifi_set_connection_config_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_get_connection_info_request_t;

typedef struct
{
  NGIDevice dev;
  NGIWifiAP AP;
  NGIWifiEncryption encryption; 
  NGIWifiConnect connectionKey;
} ngi_wifi_set_connection_config_ex_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_get_connection_info_ex_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_connect_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_disconnect_request_t;

typedef struct
{
  NGIDevice dev;
  uint32_t powerState;
} ngi_wifi_power_control_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_power_get_state_request_t;

typedef struct
{
  NGIDevice dev;
  NGIWifiRegister registerInfo;
} ngi_wifi_wps_initiate_registration_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_wps_cancel_registration_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_wps_get_credentials_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_wps_generate_dev_pwd_request_t;

typedef struct
{
  NGIDevice dev;
  NGIWifiAPConfig config;
} ngi_wifi_ap_configure_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_ap_get_config_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_ap_get_num_associated_devices_request_t;

typedef struct
{
  NGIDevice dev;
  uint32_t index;
} ngi_wifi_ap_get_associated_device_addr_request_t;

typedef struct
{
  NGIDevice dev;
  uint8_t enable;
  NGIWifiAPACL accessControlList;
} ngi_wifi_ap_configure_access_control_list_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_ap_get_access_control_list_num_entries_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_ap_get_access_control_list_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_ap_get_num_denied_sta_request_t;

typedef struct
{
  NGIDevice dev;
  uint32_t numDeniedSTA;
} ngi_wifi_ap_retrieve_denied_sta_list_request_t;

typedef struct
{
  NGIDevice dev;
} ngi_wifi_ap_reset_denied_sta_list_request_t;

/* Response structures*/
typedef struct
{
  NGIWifiCapabilities capabilities;
} ngi_wifi_get_capabilities_response_t;

typedef struct
{
  NGIWifiInterfaceConfig interfaceConfig;
} ngi_wifi_interface_get_config_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_reset_default_settings_response_t;

typedef struct
{
  int fd;
} ngi_wifi_open_event_queue_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_close_event_queue_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_subscribe_events_response_t;

typedef struct
{
  NGIWifiEvent event;
} ngi_wifi_get_event_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_scan_request_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_abort_scan_request_response_t;

typedef struct
{
  uint32_t numEntries;
} ngi_wifi_get_num_scan_result_entries_response_t;

typedef struct
{
  NGIWifiScanInfo ScanInfo;
} ngi_wifi_scan_retrieve_results_response_t;

typedef struct
{
  NGIWifiAPInformation APInfo;
} ngi_wifi_get_info_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_set_connection_config_response_t;

typedef struct
{
  NGIWifiAP AP;
  NGIWifiConnect connectionKey;
  uint32_t connectionStatus;
} ngi_wifi_get_connection_info_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_set_connection_config_ex_response_t;

typedef struct
{
  NGIWifiAP AP;
  NGIWifiConnect connectionKey;
  NGIWifiEncryption encryption;
  uint32_t connectionStatus;
} ngi_wifi_get_connection_info_ex_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_connect_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_disconnect_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_power_control_response_t;

typedef struct
{
  uint32_t powerState;
} ngi_wifi_power_get_state_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_wps_initiate_registration_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_wps_cancel_registration_response_t;

typedef struct
{
  NGIWifiCredentials credentials;
} ngi_wifi_wps_get_credentials_response_t;

typedef struct
{
  NGIWifiDevicePwd devicePwd;
} ngi_wifi_wps_generate_dev_pwd_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_ap_configure_response_t;

typedef struct
{
  NGIWifiAPConfig config;
} ngi_wifi_ap_get_config_response_t;

typedef struct
{
  uint32_t numDevices;
} ngi_wifi_ap_get_num_associated_devices_response_t;

typedef struct
{
  NGIWifiMacAddress addr;
} ngi_wifi_ap_get_associated_device_addr_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_ap_configure_access_control_list_response_t;

typedef struct
{
  uint32_t numEntriesInList;
} ngi_wifi_ap_get_access_control_list_num_entries_response_t;

typedef struct
{
  uint8_t enable;
  NGIWifiAPACL accessControlList;
} ngi_wifi_ap_get_access_control_list_response_t;

typedef struct
{
  uint32_t numDeniedSTA;
} ngi_wifi_ap_get_num_denied_sta_response_t;

typedef struct
{
  NGIWifiMacAddress *deniedList;
} ngi_wifi_ap_retrieve_denied_sta_list_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
} ngi_wifi_ap_reset_denied_sta_list_response_t;

typedef union
{
  ngi_wifi_get_capabilities_request_t get_capabilities_request;
  ngi_wifi_interface_configure_request_t interface_configure_request;
  ngi_wifi_interface_get_config_request_t get_config_request;
  ngi_wifi_reset_default_settings_request_t reset_default_settings_request;
  ngi_wifi_open_event_queue_request_t open_event_queue_request;
  ngi_wifi_close_event_queue_request_t close_event_queue_request;
  ngi_wifi_subscribe_events_request_t subscribe_events_request;
  ngi_wifi_get_event_request_t get_event_request;
  ngi_wifi_scan_request_request_t scan_request_request;
  ngi_wifi_abort_scan_request_request_t abort_scan_request_request;
  ngi_wifi_get_num_scan_result_entries_request_t get_num_scan_result_entries_request;
  ngi_wifi_scan_retrieve_results_request_t scan_retrieve_results_request;
  ngi_wifi_get_info_request_t get_info_request;
  ngi_wifi_set_connection_config_request_t set_connection_config_request;
  ngi_wifi_get_connection_info_request_t get_connection_info_request;
  ngi_wifi_set_connection_config_ex_request_t set_connection_config_ex_request;
  ngi_wifi_get_connection_info_ex_request_t get_connection_info_ex_request;
  ngi_wifi_connect_request_t connect_request;
  ngi_wifi_disconnect_request_t disconnect_request;
  ngi_wifi_power_control_request_t power_control_request;
  ngi_wifi_power_get_state_request_t power_get_state_request;
  ngi_wifi_wps_initiate_registration_request_t wps_initiate_registration_request;
  ngi_wifi_wps_cancel_registration_request_t wps_cancel_registration_request;
  ngi_wifi_wps_get_credentials_request_t wps_get_credentials_request;
  ngi_wifi_wps_generate_dev_pwd_request_t wps_generate_dev_pwd_request;
  ngi_wifi_ap_configure_request_t ap_configure_request;
  ngi_wifi_ap_get_config_request_t ap_get_config_request;
  ngi_wifi_ap_get_num_associated_devices_request_t ap_get_num_associated_devices_request;
  ngi_wifi_ap_get_associated_device_addr_request_t ap_get_associated_device_addr_request;
  ngi_wifi_ap_configure_access_control_list_request_t ap_configure_access_control_list_request;
  ngi_wifi_ap_get_access_control_list_num_entries_request_t ap_get_access_control_list_num_entries_request;
  ngi_wifi_ap_get_access_control_list_request_t ap_get_access_control_list_request;
  ngi_wifi_ap_get_num_denied_sta_request_t ap_get_num_denied_sta_request;
  ngi_wifi_ap_retrieve_denied_sta_list_request_t ap_retrieve_denied_sta_list_request;
  ngi_wifi_ap_reset_denied_sta_list_request_t ap_reset_denied_sta_list_request;
} ngi_wifi_request_t;

typedef union
{
  ngi_wifi_get_capabilities_response_t get_capabilities_response;
  ngi_wifi_interface_get_config_response_t get_config_response;
  ngi_wifi_reset_default_settings_response_t reset_default_settings_response;
  ngi_wifi_open_event_queue_response_t open_event_queue_response;
  ngi_wifi_close_event_queue_response_t close_event_queue_response;
  ngi_wifi_subscribe_events_response_t subscribe_events_response;
  ngi_wifi_get_event_response_t get_event_response;
  ngi_wifi_scan_request_response_t scan_request_response;
  ngi_wifi_abort_scan_request_response_t abort_scan_request_response;
  ngi_wifi_get_num_scan_result_entries_response_t get_num_scan_result_entries_response;
  ngi_wifi_scan_retrieve_results_response_t scan_retrieve_results_response;
  ngi_wifi_get_info_response_t get_info_response;
  ngi_wifi_set_connection_config_response_t set_connection_config_response;
  ngi_wifi_get_connection_info_response_t get_connection_info_response;
  ngi_wifi_set_connection_config_ex_response_t set_connection_config_ex_response;
  ngi_wifi_get_connection_info_ex_response_t get_connection_info_ex_response;
  ngi_wifi_connect_response_t connect_response;
  ngi_wifi_disconnect_response_t disconnect_response;
  ngi_wifi_power_control_response_t power_control_response;
  ngi_wifi_power_get_state_response_t power_get_state_response;
  ngi_wifi_wps_initiate_registration_response_t wps_initiate_registration_response;
  ngi_wifi_wps_cancel_registration_response_t wps_cancel_registration_response;
  ngi_wifi_wps_get_credentials_response_t wps_get_credentials_response;
  ngi_wifi_wps_generate_dev_pwd_response_t wps_generate_dev_pwd_response;
  ngi_wifi_ap_configure_response_t ap_configure_response;
  ngi_wifi_ap_get_config_response_t ap_get_config_response;
  ngi_wifi_ap_get_num_associated_devices_response_t ap_get_num_associated_devices_response;
  ngi_wifi_ap_get_associated_device_addr_response_t ap_get_associated_device_addr_response;
  ngi_wifi_ap_configure_access_control_list_response_t ap_configure_access_control_list_response;
  ngi_wifi_ap_get_access_control_list_num_entries_response_t ap_get_access_control_list_num_entries_response;
  ngi_wifi_ap_get_access_control_list_response_t ap_get_access_control_list_response;
  ngi_wifi_ap_get_num_denied_sta_response_t ap_get_num_denied_sta_response;
  ngi_wifi_ap_retrieve_denied_sta_list_response_t ap_retrieve_denied_sta_list_response;
  ngi_wifi_ap_reset_denied_sta_list_response_t ap_reset_denied_sta_list_response;
} ngi_wifi_response_t;

/*Function to extract information from device info config file*/
NGI_STATUS get_wifi_config(char *api, ngi_wifi_request_t * wifi_request, ngi_wifi_response_t * wifi_response);

char ISOPModeMaster(NGIDevice dev);


#endif                          /*  */
