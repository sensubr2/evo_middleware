/**
******************************************************************
* @file mock_ngi_print.c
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

#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <nds/ngi_common.h>
#include <nds/ngi_deviceinfo.h>
#include <nds/ngi_wanipconnection.h>
#include <nds/ngi_cablelink.h>
#include <nds/ngi_wifi.h>
#include "mock_ngi_overview.h"
#include "mock_ngi_print.h"
#include "mocks_priv.h"

static ngiNameValuePair_t NGIDeviceInfoUseStatusList[] = {
  {"NGI_DEVICEINFO_USE_STATUS_IDLE", NGI_DEVICEINFO_USE_STATUS_IDLE},
  {"NGI_DEVICEINFO_USE_STATUS_LAN_TRAFFIC", NGI_DEVICEINFO_USE_STATUS_LAN_TRAFFIC},
  {"NGI_DEVICEINFO_USE_STATUS_WAN_TRAFFIC", NGI_DEVICEINFO_USE_STATUS_WAN_TRAFFIC},
  {"NGI_DEVICEINFO_USE_STATUS_VOICE_CALL", NGI_DEVICEINFO_USE_STATUS_VOICE_CALL}, {NULL, 0}
};

static ngiNameValuePair_t NGIStatusList[] = {
  {"NGI_STATUS_OK", NGI_STATUS_OK},
  {"NGI_STATUS_FAILURE", NGI_STATUS_FAILURE},
  {"NGI_STATUS_NO_MEMORY", NGI_STATUS_NO_MEMORY},
  {"NGI_STATUS_CONNECTION_ERROR", NGI_STATUS_CONNECTION_ERROR},
  {"NGI_STATUS_INVALID_PARAMS", NGI_STATUS_INVALID_PARAMS},
  {"NGI_STATUS_NOT_SUPPORTED", NGI_STATUS_NOT_SUPPORTED},
  {"NGI_STATUS_UNKNOWN_DEVICE", NGI_STATUS_UNKNOWN_DEVICE},
  {"NGI_STATUS_ARRAY_OUT_OF_BOUNDS", NGI_STATUS_ARRAY_OUT_OF_BOUNDS},
  {"NGI_STATUS_EVENT_QUEUE_OVERFLOW", NGI_STATUS_EVENT_QUEUE_OVERFLOW},
  {NULL, 0}
};

static ngiNameValuePair_t NGIServiceList[] = {
  {"NGI_SERVICE_DEVICE_INFO", NGI_SERVICE_DEVICE_INFO},
  {"NGI_SERVICE_WAN_IP_CONNECTION", NGI_SERVICE_WAN_IP_CONNECTION},
  {"NGI_SERVICE_CABLE_LINK_CONFIG", NGI_SERVICE_CABLE_LINK_CONFIG},
  {"NGI_SERVICE_LAN_HOST_CONFIG", NGI_SERVICE_LAN_HOST_CONFIG},
  {"NGI_SERVICE_WIFI_CONFIGURATION", NGI_SERVICE_WIFI_CONFIGURATION},
  {"NGI_SERVICE_POWER_MANAGEMENT", NGI_SERVICE_POWER_MANAGEMENT},
  {"NGI_SERVICE_QOS_MANAGEMENT", NGI_SERVICE_QOS_MANAGEMENT},
  {"NGI_SERVICE_LAYER_3_FORWARDING", NGI_SERVICE_LAYER_3_FORWARDING},
  {"NGI_SERVICE_LAN_ETH_CONFIG", NGI_SERVICE_LAN_ETH_CONFIG},
  {"NGI_SERVICE_BRIDGE_CONFIG", NGI_SERVICE_BRIDGE_CONFIG}, {NULL, 0}
};

static ngiNameValuePair_t NGIWANIPVersionList[] = {
  {"AF_INET", AF_INET},
  {"AF_INET6", AF_INET6}, {NULL, 0}
};

static ngiNameValuePair_t NGIWANIPConnectionTypeList[] = {
  {"NGI_WANIPCONNECTION_TYPE_UNCONFIGURED", NGI_WANIPCONNECTION_TYPE_UNCONFIGURED},
  {"NGI_WANIPCONNECTION_TYPE_IP_ROUTED", NGI_WANIPCONNECTION_TYPE_IP_ROUTED},
  {"NGI_WANIPCONNECTION_TYPE_IP_BRIDGED", NGI_WANIPCONNECTION_TYPE_IP_BRIDGED}, {NULL, 0}
};

static ngiNameValuePair_t NGIWANIPCapabilityList[] = {
  {"NGI_WANIPCONNECTION_FEATURE_EVENTS", NGI_WANIPCONNECTION_FEATURE_EVENTS},
  {"NGI_WANIPCONNECTION_FEATURE_CONTROL", NGI_WANIPCONNECTION_FEATURE_CONTROL},
  {"NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING", NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING},
  {"NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING_SPEC_REMOTE_HOST", NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING_SPEC_REMOTE_HOST}, {NULL, 0}
};

static ngiNameValuePair_t NGIWANIPEventList[] = {
  {"NGI_WANIPCONNECTION_EVENT_UNCONFIGURED", NGI_WANIPCONNECTION_EVENT_UNCONFIGURED},
  {"NGI_WANIPCONNECTION_EVENT_CONNECTING", NGI_WANIPCONNECTION_EVENT_CONNECTING},
  {"NGI_WANIPCONNECTION_EVENT_CONNECTED", NGI_WANIPCONNECTION_EVENT_CONNECTED},
  {"NGI_WANIPCONNECTION_EVENT_DISCONNECTING", NGI_WANIPCONNECTION_EVENT_DISCONNECTING},
  {"NGI_WANIPCONNECTION_EVENT_DISCONNECTED", NGI_WANIPCONNECTION_EVENT_DISCONNECTED},
  {"NGI_WANIPCONNECTION_EVENT_NEW_EXTERNAL_IP_ADDR", NGI_WANIPCONNECTION_EVENT_NEW_EXTERNAL_IP_ADDR}, {NULL, 0}
};

static ngiNameValuePair_t NGIWANIPconnectionStatusList[] = {
  {"NGI_WANIPCONNECTION_STATUS_UNDEF", NGI_WANIPCONNECTION_STATUS_UNDEF},
  {"NGI_WANIPCONNECTION_STATUS_UNCONFIGURED", NGI_WANIPCONNECTION_STATUS_UNCONFIGURED},
  {"NGI_WANIPCONNECTION_STATUS_CONNECTING", NGI_WANIPCONNECTION_STATUS_CONNECTING},
  {"NGI_WANIPCONNECTION_STATUS_CONNECTED", NGI_WANIPCONNECTION_STATUS_CONNECTED},
  {"NGI_WANIPCONNECTION_STATUS_DISCONNECTING", NGI_WANIPCONNECTION_STATUS_DISCONNECTING},
  {"NGI_WANIPCONNECTION_STATUS_DISCONNECTED", NGI_WANIPCONNECTION_STATUS_DISCONNECTED},
  {"NGI_WANIPCONNECTION_STATUS_LASTVALUE", NGI_WANIPCONNECTION_STATUS_LASTVALUE}, {NULL, 0}
};

static ngiNameValuePair_t NGILanhostDHCPALGStatusList[] = {
    {"NGI_DHCP_ALG_STATUS_UNDEF", NGI_DHCP_ALG_STATUS_UNDEF},
    {"NGI_DHCP_ALG_STATUS_DISABLED", NGI_DHCP_ALG_STATUS_DISABLED},
    {"NGI_DHCP_ALG_STATUS_SUCCESS", NGI_DHCP_ALG_STATUS_SUCCESS},
    {"NGI_DHCP_ALG_STATUS_FAILURE", NGI_DHCP_ALG_STATUS_FAILURE},
    {"NGI_DHCP_ALG_STATUS_CONFLICT", NGI_DHCP_ALG_STATUS_CONFLICT},
    {"NGI_DHCP_ALG_STATUS_DISCONNECTED", NGI_DHCP_ALG_STATUS_DISCONNECTED},
    {"NGI_DHCP_ALG_STATUS_SEARCHING", NGI_DHCP_ALG_STATUS_SEARCHING},
    {"NGI_DHCP_ALG_STATUS_WIFI_PIN_PAIRING", NGI_DHCP_ALG_STATUS_WIFI_PIN_PAIRING},
    {"NGI_DHCP_ALG_STATUS_WIFI_PBC_PAIRING", NGI_DHCP_ALG_STATUS_WIFI_PBC_PAIRING},
    {"NGI_DHCP_ALG_STATUS_WIFI_ASSOCIATING", NGI_DHCP_ALG_STATUS_WIFI_ASSOCIATING},
    {"NGI_DHCP_ALG_STATUS_LINK_ERROR", NGI_DHCP_ALG_STATUS_LINK_ERROR},
    {"NGI_DHCP_ALG_STATUS_LASTVALUE", NGI_DHCP_ALG_STATUS_LASTVALUE}, {NULL, 0}
};

static ngiNameValuePair_t NGIYesNoList[] = {
    {"YES", 1},
    {"NO", 0}, {NULL, 0}
};
static ngiNameValuePair_t NGIWANIPlastConnectionErrorList[] = {
  {"NGI_WANIPCONNECTION_ERROR_UNDEF", NGI_WANIPCONNECTION_ERROR_UNDEF},
  {"NGI_WANIPCONNECTION_ERROR_NONE", NGI_WANIPCONNECTION_ERROR_NONE},
  {"NGI_WANIPCONNECTION_ERROR_COMMAND_ABORTED", NGI_WANIPCONNECTION_ERROR_COMMAND_ABORTED},
  {"NGI_WANIPCONNECTION_ERROR_NOT_ENABLED_FOR_INTERNET", NGI_WANIPCONNECTION_ERROR_NOT_ENABLED_FOR_INTERNET},
  {"NGI_WANIPCONNECTION_ERROR_USER_DISCONNECT", NGI_WANIPCONNECTION_ERROR_USER_DISCONNECT},
  {"NGI_WANIPCONNECTION_ERROR_ISP_DISCONNECT", NGI_WANIPCONNECTION_ERROR_ISP_DISCONNECT},
  {"NGI_WANIPCONNECTION_ERROR_IDLE_DISCONNECT", NGI_WANIPCONNECTION_ERROR_IDLE_DISCONNECT},
  {"NGI_WANIPCONNECTION_ERROR_FORCED_DISCONNECT", NGI_WANIPCONNECTION_ERROR_FORCED_DISCONNECT},
  {"NGI_WANIPCONNECTION_ERROR_NO_CARRIER", NGI_WANIPCONNECTION_ERROR_NO_CARRIER},
  {"NGI_WANIPCONNECTION_ERROR_IP_CONFIGURATION", NGI_WANIPCONNECTION_ERROR_IP_CONFIGURATION},
  {"NGI_WANIPCONNECTION_ERROR_UNKNOWN", NGI_WANIPCONNECTION_ERROR_UNKNOWN},
  {"NGI_WANIPCONNECTION_ERROR_LASTVALUE", NGI_WANIPCONNECTION_ERROR_LASTVALUE}, {NULL, 0}
};

static ngiNameValuePair_t NGIWANIPaddressingTypeList[] = {
  {"NGI_ADDRESSING_TYPE_DHCP", NGI_ADDRESSING_TYPE_DHCP},
  {"NGI_ADDRESSING_TYPE_STATIC", NGI_ADDRESSING_TYPE_STATIC},
  {"NGI_ADDRESSING_TYPE_AUTOIP", NGI_ADDRESSING_TYPE_AUTOIP}, {NULL, 0}
};

static ngiNameValuePair_t NGICableLinkStateList[] = {
  {"NGI_CABLELINK_STATE_UNDEF", NGI_CABLELINK_STATE_UNDEF},
  {"NGI_CABLELINK_STATE_OTHER", NGI_CABLELINK_STATE_OTHER},
  {"NGI_CABLELINK_STATE_NOT_READY", NGI_CABLELINK_STATE_NOT_READY},
  {"NGI_CABLELINK_STATE_PHY_SYNCHRONIZED", NGI_CABLELINK_STATE_PHY_SYNCHRONIZED},
  {"NGI_CABLELINK_STATE_DS_TOPOLOGY_RESOLUTION_IN_PROGRESS", NGI_CABLELINK_STATE_DS_TOPOLOGY_RESOLUTION_IN_PROGRESS},
  {"NGI_CABLELINK_STATE_US_PARAMETERS_ACQUIRED", NGI_CABLELINK_STATE_US_PARAMETERS_ACQUIRED},
  {"NGI_CABLELINK_STATE_RANGING_IN_PROGRESS", NGI_CABLELINK_STATE_RANGING_IN_PROGRESS},
  {"NGI_CABLELINK_STATE_RANGING_COMPLETE", NGI_CABLELINK_STATE_RANGING_COMPLETE},
  {"NGI_CABLELINK_STATE_EAE_IN_PROGRESS", NGI_CABLELINK_STATE_EAE_IN_PROGRESS},
  {"NGI_CABLELINK_STATE_DHCPV4_IN_PROGRESS", NGI_CABLELINK_STATE_DHCPV4_IN_PROGRESS},
  {"NGI_CABLELINK_STATE_DHCPV6_IN_PROGRESS", NGI_CABLELINK_STATE_DHCPV6_IN_PROGRESS},
  {"NGI_CABLELINK_STATE_DHCPV4_COMPLETE", NGI_CABLELINK_STATE_DHCPV4_COMPLETE},
  {"NGI_CABLELINK_STATE_DHCPV6_COMPLETE", NGI_CABLELINK_STATE_DHCPV6_COMPLETE},
  {"NGI_CABLELINK_STATE_TOD_ESTABLISHED", NGI_CABLELINK_STATE_TOD_ESTABLISHED},
  {"NGI_CABLELINK_STATE_SECURITY_ESTABLISHED", NGI_CABLELINK_STATE_SECURITY_ESTABLISHED},
  {"NGI_CABLELINK_STATE_CONFIG_FILE_DOWNLOAD_COMPLETE", NGI_CABLELINK_STATE_CONFIG_FILE_DOWNLOAD_COMPLETE},
  {"NGI_CABLELINK_STATE_REGISTRATION_IN_PROGRESS", NGI_CABLELINK_STATE_REGISTRATION_IN_PROGRESS},
  {"NGI_CABLELINK_STATE_REGISTRATION_COMPLETE", NGI_CABLELINK_STATE_REGISTRATION_COMPLETE},
  {"NGI_CABLELINK_STATE_ACCESS_DENIED", NGI_CABLELINK_STATE_ACCESS_DENIED},
  {"NGI_CABLELINK_STATE_OPERATIONAL", NGI_CABLELINK_STATE_OPERATIONAL},
  {"NGI_CABLELINK_STATE_BPI_INIT", NGI_CABLELINK_STATE_BPI_INIT},
  {"NGI_CABLELINK_STATE_FORWARDING_DISABLED", NGI_CABLELINK_STATE_FORWARDING_DISABLED},
  {"NGI_CABLELINK_STATE_RF_MUTE_ALL", NGI_CABLELINK_STATE_RF_MUTE_ALL},
  {NULL, 0}
};

static ngiNameValuePair_t NGICableLinkModulationList[] = {
  {"NGI_CABLELINK_MODULATION_QPSK", NGI_CABLELINK_MODULATION_QPSK},
  {"NGI_CABLELINK_MODULATION_8QAM", NGI_CABLELINK_MODULATION_8QAM},
  {"NGI_CABLELINK_MODULATION_16QAM", NGI_CABLELINK_MODULATION_16QAM},
  {"NGI_CABLELINK_MODULATION_32QAM", NGI_CABLELINK_MODULATION_32QAM},
  {"NGI_CABLELINK_MODULATION_64QAM", NGI_CABLELINK_MODULATION_64QAM},
  {"NGI_CABLELINK_MODULATION_128QAM", NGI_CABLELINK_MODULATION_128QAM},
  {"NGI_CABLELINK_MODULATION_256QAM", NGI_CABLELINK_MODULATION_256QAM},
  {NULL, 0}
};

static ngiNameValuePair_t NGICableLinkScanStatusList[] = {
  {"NGI_CABLELINK_SCAN_STATUS_UNDEF", NGI_CABLELINK_SCAN_STATUS_UNDEF},
  {"NGI_CABLELINK_SCAN_STATUS_RUNNING", NGI_CABLELINK_SCAN_STATUS_RUNNING},
  {"NGI_CABLELINK_SCAN_STATUS_COMPLETED_OK", NGI_CABLELINK_SCAN_STATUS_COMPLETED_OK},
  {"NGI_CABLELINK_SCAN_STATUS_COMPLETED_FAILED", NGI_CABLELINK_SCAN_STATUS_COMPLETED_FAILED},
  {"NGI_CABLELINK_SCAN_STATUS_RUNNING_LIST", NGI_CABLELINK_SCAN_STATUS_RUNNING_LIST},
  {"NGI_CABLELINK_SCAN_STATUS_COMPLETED_LIST_OK", NGI_CABLELINK_SCAN_STATUS_COMPLETED_LIST_OK},
  {NULL, 0}
};

static ngiNameValuePair_t NGICableLinkAnnexList[] = {
  {"NGI_CABLELINK_ANNEX_A", NGI_CABLELINK_ANNEX_A},
  {"NGI_CABLELINK_ANNEX_B", NGI_CABLELINK_ANNEX_B},
  {NULL, 0}
};
static ngiNameValuePair_t NGILanhostCapabilityList[] = {
    {"NGI_LANHOST_FEATURE_IP_ADDRESS_CONFIGURATION", NGI_LANHOST_FEATURE_IP_ADDRESS_CONFIGURATION},
    {"NGI_LANHOST_FEATURE_DHCPS_CONFIGURATION", NGI_LANHOST_FEATURE_DHCPS_CONFIGURATION},
    {"NGI_LANHOST_FEATURE_DHCPS_PREASSIGNED_ADDRESSES", NGI_LANHOST_FEATURE_DHCPS_PREASSIGNED_ADDRESSES},  
    {"NGI_LANHOST_FEATURE_DHCP_ALG_METHODS", NGI_LANHOST_FEATURE_DHCP_ALG_METHODS},      
    {"NGI_LANHOST_FEATURE_DHCP_ALG_SEARCH_METHODS", NGI_LANHOST_FEATURE_DHCP_ALG_SEARCH_METHODS}, {NULL, 0}
};

static ngiNameValuePair_t NGILanhostConfigMethodList[] = {
    {"NGI_LANHOST_DHCP_ALG_DEVICE_CONFIG_METHOD_NONE", NGI_LANHOST_DHCP_ALG_DEVICE_CONFIG_METHOD_NONE},     
    {"NGI_LANHOST_DHCP_ALG_DEVICE_CONFIG_METHOD_WIFI_PBC",NGI_LANHOST_DHCP_ALG_DEVICE_CONFIG_METHOD_WIFI_PBC},     
    {"NGI_LANHOST_DHCP_ALG_DEVICE_CONFIG_METHOD_WIFI_PIN", NGI_LANHOST_DHCP_ALG_DEVICE_CONFIG_METHOD_WIFI_PIN}, {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiStandardsList[] = {
  {"NGI_WIFI_STANDARD_802_11_A", NGI_WIFI_STANDARD_802_11_A},
  {"NGI_WIFI_STANDARD_802_11_B", NGI_WIFI_STANDARD_802_11_B},
  {"NGI_WIFI_STANDARD_802_11_G", NGI_WIFI_STANDARD_802_11_G},
  {"NGI_WIFI_STANDARD_802_11_N", NGI_WIFI_STANDARD_802_11_N},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiOperatingModesList[] = {
  {"NGI_WIFI_OPERATING_MODE_MANAGED", NGI_WIFI_OPERATING_MODE_MANAGED},
  {"NGI_WIFI_OPERATING_MODE_MASTER", NGI_WIFI_OPERATING_MODE_MASTER},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiEncryptionsList[] = {
  {"NGI_WIFI_ENCRYPTION_NONE", NGI_WIFI_ENCRYPTION_NONE},
  {"NGI_WIFI_ENCRYPTION_UNSUPPORTED", NGI_WIFI_ENCRYPTION_UNSUPPORTED},
  {"NGI_WIFI_ENCRYPTION_WEP64", NGI_WIFI_ENCRYPTION_WEP64},
  {"NGI_WIFI_ENCRYPTION_WEP128", NGI_WIFI_ENCRYPTION_WEP128},
  {"NGI_WIFI_ENCRYPTION_WPA", NGI_WIFI_ENCRYPTION_WPA},
  {"NGI_WIFI_ENCRYPTION_WPA2", NGI_WIFI_ENCRYPTION_WPA2},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiFrequencyBandsList[] = {
  {"NGI_WIFI_FREQUENCY_BAND_2_4GHZ", NGI_WIFI_FREQUENCY_BAND_2_4GHZ},
  {"NGI_WIFI_FREQUENCY_BAND_5GHZ", NGI_WIFI_FREQUENCY_BAND_5GHZ},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiWpsConfigMethodsList[] = {
  {"NGI_WIFI_WPS_CONFIG_LABEL", NGI_WIFI_WPS_CONFIG_LABEL},
  {"NGI_WIFI_WPS_CONFIG_DISPLAY", NGI_WIFI_WPS_CONFIG_DISPLAY},
  {"NGI_WIFI_WPS_CONFIG_PUSH_BUTTON", NGI_WIFI_WPS_CONFIG_PUSH_BUTTON},
  {"NGI_WIFI_WPS_CONFIG_KEYPAD", NGI_WIFI_WPS_CONFIG_KEYPAD},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiFeaturesList[] = {
  {"NGI_WIFI_FEATURE_ACL", NGI_WIFI_FEATURE_ACL},
  {"NGI_WIFI_FEATURE_DENIED_LIST", NGI_WIFI_FEATURE_DENIED_LIST},
  {"NGI_WIFI_FEATURE_UUID_AVAILABLE", NGI_WIFI_FEATURE_UUID_AVAILABLE},
  {"NGI_WIFI_FEATURE_ESTIMATED_SCAN_TIME", NGI_WIFI_FEATURE_ESTIMATED_SCAN_TIME},
  {"NGI_WIFI_FEATURE_ESTIMATED_CONNECT_TIME", NGI_WIFI_FEATURE_ESTIMATED_CONNECT_TIME},
  {"NGI_WIFI_FEATURE_STA_CONFIGURATION", NGI_WIFI_FEATURE_STA_CONFIGURATION},
  {"NGI_WIFI_FEATURE_CONNECTION_CONTROL", NGI_WIFI_FEATURE_CONNECTION_CONTROL},
  {"NGI_WIFI_FEATURE_SCANNING_CONTROL", NGI_WIFI_FEATURE_SCANNING_CONTROL},
  {"NGI_WIFI_FEATURE_STAT_INFO", NGI_WIFI_FEATURE_STAT_INFO},
  {"NGI_WIFI_FEATURE_POWER_CONTROL", NGI_WIFI_FEATURE_POWER_CONTROL},
  {"NGI_WIFI_FEATURE_EVENTS", NGI_WIFI_FEATURE_EVENTS},
  {"NGI_WIFI_FEATURE_RESET_DEFAULT_SETTINGS", NGI_WIFI_FEATURE_RESET_DEFAULT_SETTINGS},
  {"NGI_WIFI_FEATURE_AP_CONFIGURATION", NGI_WIFI_FEATURE_AP_CONFIGURATION},
  {"NGI_WIFI_FEATURE_HIDDEN_KEYS", NGI_WIFI_FEATURE_HIDDEN_KEYS},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiConnStatList[] = {
  {"NGI_WIFI_CONNECTION_STATUS_DISCONNECTED", NGI_WIFI_CONNECTION_STATUS_DISCONNECTED},
  {"NGI_WIFI_CONNECTION_STATUS_CONNECTED", NGI_WIFI_CONNECTION_STATUS_CONNECTED},
  {"NGI_WIFI_CONNECTION_STATUS_CONNECTING", NGI_WIFI_CONNECTION_STATUS_CONNECTING},
  {"NGI_WIFI_CONNECTION_STATUS_FAILED", NGI_WIFI_CONNECTION_STATUS_FAILED},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiCipherList[] = {
  {"NGI_WIFI_CIPHER_SUITE_NONE", NGI_WIFI_CIPHER_SUITE_NONE},
  {"NGI_WIFI_CIPHER_SUITE_UNSUPPORTED", NGI_WIFI_CIPHER_SUITE_UNSUPPORTED},
  {"NGI_WIFI_CIPHER_SUITE_TKIP", NGI_WIFI_CIPHER_SUITE_TKIP},
  {"NGI_WIFI_CIPHER_SUITE_CCMP", NGI_WIFI_CIPHER_SUITE_CCMP},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiAuthenticationSuiteList[] = {
  {"NGI_WIFI_AUTHENTICATION_SUITE_NONE", NGI_WIFI_AUTHENTICATION_SUITE_NONE},
  {"NGI_WIFI_AUTHENTICATION_SUITE_UNSUPPORTED", NGI_WIFI_AUTHENTICATION_SUITE_UNSUPPORTED},
  {"NGI_WIFI_AUTHENTICATION_SUITE_PSK", NGI_WIFI_AUTHENTICATION_SUITE_PSK},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiWpsStateList[] = {
  {"NGI_WIFI_WPS_STATE_DISABLED", NGI_WIFI_WPS_STATE_DISABLED},
  {"NGI_WIFI_WPS_STATE_NOT_CONFIGURED", NGI_WIFI_WPS_STATE_NOT_CONFIGURED},
  {"NGI_WIFI_WPS_STATE_CONFIGURED", NGI_WIFI_WPS_STATE_CONFIGURED},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiWpsDevicePasswordTypeList[] = {
  {"NGI_WIFI_WPS_PIN_TYPE_DEFAULT", NGI_WIFI_WPS_PIN_TYPE_DEFAULT},
  {"NGI_WIFI_WPS_PIN_TYPE_USER_SPECIFIED", NGI_WIFI_WPS_PIN_TYPE_USER_SPECIFIED},
  {"NGI_WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED", NGI_WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED},
  {"NGI_WIFI_WPS_PIN_TYPE_REKEY", NGI_WIFI_WPS_PIN_TYPE_REKEY},
  {"NGI_WIFI_WPS_PIN_TYPE_PUSH_BUTTON", NGI_WIFI_WPS_PIN_TYPE_PUSH_BUTTON},
  {"NGI_WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED", NGI_WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiAuthenticationAlgList[] = {
  {"NGI_WIFI_WEP_AUTH_ALG_OPEN", NGI_WIFI_WEP_AUTH_ALG_OPEN},
  {"NGI_WIFI_WEP_AUTH_ALG_SHARED_KEY", NGI_WIFI_WEP_AUTH_ALG_SHARED_KEY},
  {NULL, 0}
};

//NGIWiFiPowerStateList

static ngiNameValuePair_t NGIWiFiPowerStateList[] = {
  {"NGI_WIFI_POWER_OFF", NGI_WIFI_POWER_OFF},
  {"NGI_WIFI_POWER_ON", NGI_WIFI_POWER_ON},
  {"NGI_WIFI_POWER_OFF_MANAGEMENT", NGI_WIFI_POWER_OFF_MANAGEMENT},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWiFiAPACLList[] = {
  {"NGI_WIFI_AP_ACL_TYPE_BLACK_LIST", NGI_WIFI_AP_ACL_TYPE_BLACK_LIST},
  {"NGI_WIFI_AP_ACL_TYPE_WHITE_LIST", NGI_WIFI_AP_ACL_TYPE_WHITE_LIST},
  {NULL, 0}
};

static ngiNameValuePair_t NGIWifiEventsList[] = {
  { "NGI_WIFI_EVENT_SCAN_COMPLETED",NGI_WIFI_EVENT_SCAN_COMPLETED },
  { "NGI_WIFI_EVENT_CONNECTION_ESTABLISHED",NGI_WIFI_EVENT_CONNECTION_ESTABLISHED},
  { "NGI_WIFI_EVENT_CONNECTION_DROPPED",NGI_WIFI_EVENT_CONNECTION_DROPPED},
  { "NGI_WIFI_EVENT_FAILED_NODEVICE",NGI_WIFI_EVENT_FAILED_NODEVICE},
  { "NGI_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL",NGI_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL},
  { "NGI_WIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED",NGI_WIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED},
  { "NGI_WIFI_EVENT_WPS_REGISTRATION_FAILED",NGI_WIFI_EVENT_WPS_REGISTRATION_FAILED},
  {"NGI_WIFI_EVENT_WPS_INVALID_PIN",NGI_WIFI_EVENT_WPS_INVALID_PIN },
  {"NGI_WIFI_EVENT_AP_STA_ASSOCIATED",NGI_WIFI_EVENT_AP_STA_ASSOCIATED},
  {"NGI_WIFI_EVENT_AP_STA_DISASSOCIATED",NGI_WIFI_EVENT_AP_STA_DISASSOCIATED},
  {"NGI_WIFI_EVENT_DEVICE_CONNECTED",NGI_WIFI_EVENT_DEVICE_CONNECTED},
  {"NGI_WIFI_EVENT_CONFIG_MODIFIED_BY_MANAGEMENT",NGI_WIFI_EVENT_CONFIG_MODIFIED_BY_MANAGEMENT},
  {NULL, 0}
};

/* This function  is used to retrieve the Value of Enum
*/
uint32_t get_NGIValueFromString(char *String, ngiNameValuePair_t * List)
{
  int counter = 0;
  while ((List + counter)->name)

  {
    if(!strcmp(String, (List + counter)->name))

    {
      return ((List + counter)->value);
    }
    counter++;
  }
  return 0;
}

char *get_NGIStringFromValue(uint32_t value, ngiNameValuePair_t * List)
{
  int counter = 0;
  while ((List + counter)->name)

  {
    if(((List + counter)->value) == value)

    {
      return ((List + counter)->name);
    }
    counter++;
  }
  return NULL;
}

uint32_t get_NGIStatusFromString(char *String)
{
  return get_NGIValueFromString(String, NGIStatusList);
}

char *get_NGIStatusFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIStatusList);
}

uint32_t get_NGIServiceFromString(char *String)
{
  return get_NGIValueFromString(String, NGIServiceList);
}

uint32_t get_NGIWANIPConnectionTypeFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWANIPConnectionTypeList);
}

uint32_t get_NGIWANIPCapabilityFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWANIPCapabilityList);
}

uint32_t get_NGIWANIPEventFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWANIPEventList);
}

uint32_t get_NGIWANIPconnectionStatusFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWANIPconnectionStatusList);
}

uint32_t get_NGIWANIPlastConnectionErrorFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWANIPlastConnectionErrorList);
}

uint32_t get_NGIWANINGIWANIPVersionFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWANIPVersionList);
}

uint32_t get_NGIWANIPaddressingTypeFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWANIPaddressingTypeList);
}

char *get_NGIServiceFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIServiceList);
}

uint32_t get_NGIDeviceInfoUseStatusFromString(char *String)
{
  return get_NGIValueFromString(String, NGIDeviceInfoUseStatusList);
}

char *get_NGIDeviceInfoUseStatusFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIDeviceInfoUseStatusList);
}

uint32_t get_NGICableLinkStateFromString(char *String)
{
  return get_NGIValueFromString(String, NGICableLinkStateList);
}

char *get_NGINGICableLinkStateFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGICableLinkStateList);
}

uint32_t get_NGICableLinkScanStatusListFromString(char *String)
{
  return get_NGIValueFromString(String, NGICableLinkScanStatusList);
}

char *get_NGICableLinkScanStatusListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGICableLinkScanStatusList);
}

uint32_t get_NGICableLinkAnnexListFromString(char *String)
{
  return get_NGIValueFromString(String, NGICableLinkAnnexList);
}

char *get_NGICableLinkAnnexListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGICableLinkAnnexList);
}

uint32_t get_NGICableLinkModulationListFromString(char *String)
{
  return get_NGIValueFromString(String, NGICableLinkModulationList);
}

char *get_NGICableLinkModulationListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGICableLinkModulationList);
}
uint32_t get_NGILanhostCapabilityFromString(char *String)
{
  return get_NGIValueFromString(String, NGILanhostCapabilityList);
}

uint32_t get_NGILanhostconfigMethodFromString(char *String)
{
  return get_NGIValueFromString(String, NGILanhostConfigMethodList);
}

uint32_t get_NGILanhostDHCPALGStatusFromString(char *String)
{
  return get_NGIValueFromString(String, NGILanhostDHCPALGStatusList);
}

uint32_t get_NGI_Yes_No_ValuesFromString(char *String)
{
  return get_NGIValueFromString(String, NGIYesNoList);
}

uint32_t get_NGIWiFiStandardsListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiStandardsList);
}

char *get_NGIWiFiStandardsListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiStandardsList);
}

uint32_t get_NGIWiFiOperatingModesListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiOperatingModesList);
}

char *get_NGIWiFiOperatingModesListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiOperatingModesList);
}

uint32_t get_NGIWiFiEncryptionsListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiEncryptionsList);
}

char *get_NGIWiFiEncryptionsListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiEncryptionsList);
}

uint32_t get_NGIWiFiFrequencyBandsListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiFrequencyBandsList);
}

char *get_NGIWiFiFrequencyBandsListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiFrequencyBandsList);
}

uint32_t get_NGIWiFiWpsConfigMethodsListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiWpsConfigMethodsList);
}

char *get_NGIWiFiWpsConfigMethodsListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiWpsConfigMethodsList);
}

uint32_t get_NGIWiFiFeaturesListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiFeaturesList);
}

char *get_NGIWiFiFeaturesListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiFeaturesList);
}

uint32_t get_NGIWiFiConnStatListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiConnStatList);
}

char *get_NGIWiFiConnStatListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiConnStatList);
}

uint32_t get_NGIWiFiCipherListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiCipherList);
}

char *get_NGIWiFiCipherListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiCipherList);
}

uint32_t get_NGIWiFiAuthenticationSuiteListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiAuthenticationSuiteList);
}

char *get_NGIWiFiAuthenticationSuiteListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiAuthenticationSuiteList);
}

uint32_t get_NGIWiFiWpsStateListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiWpsStateList);
}

char *get_NGIWiFiWpsStateListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiWpsStateList);
}

uint32_t get_NGIWiFiWpsDevicePasswordTypeListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiWpsDevicePasswordTypeList);
}

char *get_NGIWiFiWpsDevicePasswordTypeListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiWpsDevicePasswordTypeList);
}

uint32_t get_NGIWiFiAuthenticationAlgListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiAuthenticationAlgList);
}

char *get_NGIWiFiAuthenticationAlgListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiAuthenticationAlgList);
}

uint32_t get_NGIWiFiPowerStateListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiPowerStateList);
}

char *get_NGIWiFiPowerStateListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiPowerStateList);
}

uint32_t get_NGIWiFiAPACLListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWiFiAPACLList);
}

char *get_NGIWiFiAPACLListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWiFiAPACLList);
}



uint32_t get_NGIWifiEventsListFromString(char *String)
{
  return get_NGIValueFromString(String, NGIWifiEventsList);
}

char *get_NGIWifiEventsListFromValue(uint32_t value)
{
  return get_NGIStringFromValue(value, NGIWifiEventsList);
}


void print_NGIStatus(NGI_STATUS status)
{
  printf("\nstatus:");
  switch (status)

  {
  case NGI_STATUS_OK:
    printf("NGI_STATUS_OK");
    break;
  case NGI_STATUS_FAILURE:
    printf("NGI_STATUS_FAILURE");
    break;
  case NGI_STATUS_NO_MEMORY:
    printf("NGI_STATUS_NO_MEMORY");
    break;
  case NGI_STATUS_CONNECTION_ERROR:
    printf("NGI_STATUS_CONNECTION_ERROR");
    break;
  case NGI_STATUS_INVALID_PARAMS:
    printf("NGI_STATUS_INVALID_PARAMS");
    break;
  case NGI_STATUS_NOT_SUPPORTED:
    printf("NGI_STATUS_NOT_SUPPORTED");
    break;
  case NGI_STATUS_UNKNOWN_DEVICE:
    printf("NGI_STATUS_UNKNOWN_DEVICE");
    break;
  case NGI_STATUS_ARRAY_OUT_OF_BOUNDS:
    printf("NGI_STATUS_ARRAY_OUT_OF_BOUNDS");
    break;
  case NGI_STATUS_EVENT_QUEUE_OVERFLOW:
    printf("NGI_STATUS_EVENT_QUEUE_OVERFLOW");
    break;
  default:
    printf("NGI_STATUS_UNKNOWN");
  }
}

void printNGIDeviceInfo(NGIDeviceInfo deviceinfo)
{
  printf("\nmanufacturer:%s", deviceinfo.manufacturer);
  printf("\nmanufacturerOUI:%x %x %x", deviceinfo.manufacturerOUI[2], deviceinfo.manufacturerOUI[1], deviceinfo.manufacturerOUI[0]);
  printf("\nmodelName:%s", deviceinfo.modelName);
  printf("\ndescription:%s", deviceinfo.description);
  printf("\nserialNumber:%s", deviceinfo.serialNumber);
  printf("\nhardwareVersion:%s", deviceinfo.hardwareVersion);
  printf("\nsoftwareVersion:%s", deviceinfo.softwareVersion);
}

void printNGICableLinkInfo(NGICableLinkInfo CableLinkInfo)
{
//  printf("\n------------------ ngi_cablelink_get_info values from the cfg file ------------------- \n");
  printf("state = 0x%x \n", CableLinkInfo.state);
  printf("scanListStatus = 0x%x \n", CableLinkInfo.scanStatus);
  printf("annex = 0x%x \n", CableLinkInfo.annex);
  printf("downstreamSNR = %d \n", CableLinkInfo.downstreamSNR);
  printf("downstreamFrequency = %d \n", CableLinkInfo.downstreamFrequency);
  printf("downstreamModulation = 0x%x \n", CableLinkInfo.downstreamModulation);
  printf("downstreamChannelID = %d \n", CableLinkInfo.downstreamChannelID);
  printf("donwstreamSymbolRate = %d \n", CableLinkInfo.downstreamSymbolRate);
  printf("downstreamPowerLevel = %d \n", CableLinkInfo.downstreamPowerLevel);
  printf("upstreamFrequency = %d \n", CableLinkInfo.upstreamFrequency);
  printf("upstreamModulation = 0x%x \n", CableLinkInfo.upstreamModulation);
  printf("upstreamChannelID = %d \n", CableLinkInfo.upstreamChannelID);
  printf("upstreamSymbolRate = %d \n", CableLinkInfo.upstreamSymbolRate);
  printf("upstreamPowerLevel = %d \n", CableLinkInfo.upstreamPowerLevel);

  printf("\n\nHuman readable format .................. \n");
  printf("state = %s \n", get_NGIStringFromValue(CableLinkInfo.state, (ngiNameValuePair_t *) & NGICableLinkStateList));
  printf("scanListStatus = %s \n", get_NGIStringFromValue(CableLinkInfo.scanStatus, (ngiNameValuePair_t *) & NGICableLinkScanStatusList));
  printf("annex = %s \n", get_NGIStringFromValue(CableLinkInfo.annex, (ngiNameValuePair_t *) & NGICableLinkAnnexList));
  printf("downstreamSNR = %d \n", CableLinkInfo.downstreamSNR);
  printf("downstreamFrequency = %d \n", CableLinkInfo.downstreamFrequency);
  printf("downstreamModulation = %s \n",
         get_NGIStringFromValue(CableLinkInfo.downstreamModulation, (ngiNameValuePair_t *) & NGICableLinkModulationList));
  printf("downstreamChannelID = %d \n", CableLinkInfo.downstreamChannelID);
  printf("donwstreamSymbolRate = %d \n", CableLinkInfo.downstreamSymbolRate);
  printf("downstreamPowerLevel = %d \n", CableLinkInfo.downstreamPowerLevel);
  printf("upstreamFrequency = %d \n", CableLinkInfo.upstreamFrequency);
  printf("upstreamModulation = %s \n",
         get_NGIStringFromValue(CableLinkInfo.upstreamModulation, (ngiNameValuePair_t *) & NGICableLinkModulationList));
  printf("upstreamChannelID = %d \n", CableLinkInfo.upstreamChannelID);
  printf("upstreamSymbolRate = %d \n", CableLinkInfo.upstreamSymbolRate);
  printf("upstreamPowerLevel = %d \n", CableLinkInfo.upstreamPowerLevel);

}

void print_NGIWiFiValueFromString(uint32_t value, ngiNameValuePair_t ngiNameValuePair[])
{
  int counter = 0;
  printf("String Format:'");
  while ((value != 0) && ((ngiNameValuePair[counter].name) != NULL))
  {
    if((value & (ngiNameValuePair[counter].value)) == (ngiNameValuePair[counter].value))
    {
      printf("%s ", ngiNameValuePair[counter].name);
      value = value & (~ngiNameValuePair[counter].value);

    }
    counter++;
  }
  printf("'\n");
}

void print_wifiCapabilities(NGIWifiCapabilities capabilities)
{

  char counter = 0;
  printf("WiFiCapabilities Structure---------------------------\n");
  printf("Standards:%d\n", (int)capabilities.wifiStandards);
  print_NGIWiFiValueFromString(capabilities.wifiStandards, NGIWiFiStandardsList);

  printf("OperatingModes:%d\n", (int)(capabilities.operatingModes));
  print_NGIWiFiValueFromString(capabilities.operatingModes, NGIWiFiOperatingModesList);

  printf("encryptions:%d\n", (int)(capabilities.encryptionTypes));
  print_NGIWiFiValueFromString(capabilities.encryptionTypes, NGIWiFiEncryptionsList);

  printf(" frequencyBands:%d\n", (int)(capabilities.frequencyBands));
  print_NGIWiFiValueFromString(capabilities.frequencyBands, NGIWiFiFrequencyBandsList);

  printf(" WpsConfigMethods:%d\n", (int)(capabilities.wpsConfigMethods));
  print_NGIWiFiValueFromString(capabilities.wpsConfigMethods, NGIWiFiWpsConfigMethodsList);

  printf(" features:%d\n", (int)(capabilities.features));
  print_NGIWiFiValueFromString(capabilities.features, NGIWiFiFeaturesList);

  printf(" numWEP64KeysSupported:%d\n", capabilities.numWEP64KeysSupported);
  printf(" numWEP128KeysSupported:%d\n", capabilities.numWEP128KeysSupported);

  printf("UUID:");
  for(counter = 0; counter < NGI_WIFI_UUID_LENGTH; counter++)
    printf("%x ", capabilities.UUID[NGI_WIFI_UUID_LENGTH - counter - 1]);
  printf("\n");
  printf(" estimatedScanTime:%d\n", capabilities.estimatedScanTime);
  printf(" estimatedConnectTime:%d\n", capabilities.estimatedConnectTime);
  printf("\n");

}

void print_WiFiInterfaceConfig(NGIWifiInterfaceConfig interfaceConfig)
{
  printf(" WiFiInterfaceConfig Structure\n");
  printf("OperatingMode:%s\n", get_NGIWiFiOperatingModesListFromValue(interfaceConfig.operatingMode));
  printf("Regulatory domain:%s\n", interfaceConfig.regulatoryDomain);
}

void print_NGIWiFiAP(NGIWifiAP AP)
{
  printf(" \nWiFiAP Structure\n");
  printf("------------------\n");
  printf("BSSID=>%s\n", (char *)print_mac_address(AP.BSSID));
  printf("SSID=>%s\n", AP.SSID);
}

void print_WifiEncryption(NGIWifiEncryption encr)
{
  printf("\nEncryption Structure\n");
  printf("-------------------\n");
  printf("encryption:%s\n", get_NGIWiFiEncryptionsListFromValue(encr.encryptionType));
  printf("groupCiphers:");
  print_NGIWiFiValueFromString(encr.groupCiphers, NGIWiFiCipherList);
  printf("pairwiseCiphers");
  print_NGIWiFiValueFromString(encr.pairwiseCiphers, NGIWiFiCipherList);
  printf("authenticationSuite:%s\n", get_NGIWiFiAuthenticationSuiteListFromValue(encr.authenticationSuite));

}

void print_wpsRegistrar(NGIWifiRegistrarInfo wpsRegistrar)
{

  char counter = 0;
  printf("\n wpsRegistrar\n");
  printf("-------------------\n");
  printf("wpsDevicePasswordType:%s\n", get_NGIWiFiWpsDevicePasswordTypeListFromValue(wpsRegistrar.wpsDevicePasswordType));
  //printf("wpsConfigMethod:%s\n",get_NGIWiFiWpsConfigMethodsListFromValue(wpsRegistrar.wpsConfigMethod));
  printf("wpsConfigMethod:");
  print_NGIWiFiValueFromString(wpsRegistrar.wpsConfigMethod, NGIWiFiWpsConfigMethodsList);
  printf("isUUID:%d\n", wpsRegistrar.isUUID);
  if(wpsRegistrar.isUUID)
  {
    printf("UUID:");
    for(counter = 0; counter < NGI_WIFI_UUID_LENGTH; counter++)
      printf("%x ", wpsRegistrar.UUID[NGI_WIFI_UUID_LENGTH - counter - 1]);

  }
  printf("\nrfBands:");
  print_NGIWiFiValueFromString(wpsRegistrar.rfBands, NGIWiFiFrequencyBandsList);

}

void print_WpsInfo(NGIWifiWPSInfo wpsInfo)
{
  printf("wpsInfo Structure\n");
  printf("-------------------\n");
  printf("wpsState:%s\n", get_NGIWiFiWpsStateListFromValue(wpsInfo.wpsState));
  printf("isAPLocked:%d\n", wpsInfo.isAPLocked);
  printf("isRegistrarActive:%d\n", wpsInfo.isRegistrarActive);
  if(wpsInfo.isRegistrarActive)
    print_wpsRegistrar(wpsInfo.wpsRegistrar);

}

void print_NGIWiFiAPInfo(NGIWifiAPInformation APInfo)
{
  int counter = 0;
  printf("\nWiFiAPInformation Strucutre\n");
  printf("------------------------\n");

  printf("primaryChannel:%d\n", APInfo.primaryChannel);
  printf("standards:");
  print_NGIWiFiValueFromString(APInfo.standards, NGIWiFiStandardsList);
  printf("operatingMode:%s\n", get_NGIWiFiOperatingModesListFromValue(APInfo.operatingMode));
  printf("rxSignalLevel:%d\n", APInfo.rxSignalLevel);

  for(counter = 0; counter < NGI_WIFI_MAX_NUM_ENCRYPTIONS; counter++)
  {
    print_WifiEncryption((APInfo.encryptions)[counter]);
  }

  printf("hasWpsInfo:%d\n", APInfo.hasWpsInfo);
  if(APInfo.hasWpsInfo)
    print_WpsInfo(APInfo.wpsInfo);
  printf("regulatoryDomain:%s\n", APInfo.regulatoryDomain);

}

#define print_NGIArray(arr,noOfElements) \
{	\
	int counterXYZD =0; \
	for(counterXYZD=0;counterXYZD<noOfElements;counterXYZD++) \
	{	\
		printf("%x ",(unsigned int)arr[counterXYZD]); \
	}  \
}

void print_NGIWifiConnect(NGIWifiConnect encryption)
{
  int counter = 0;

  printf("WifiConnect Structure:\n");
  printf("--------------------\n");
  printf("encryptionType:%s\n", get_NGIWiFiEncryptionsListFromValue(encryption.encryptionType));
  if(encryption.encryptionType == NGI_WIFI_ENCRYPTION_WEP64)
  {
    printf("auth_alg:%s\n", get_NGIWiFiAuthenticationAlgListFromValue(encryption.u.WEP64.authAlg));
    printf("defaultKeyIndex:%d\n", encryption.u.WEP64.defaultKeyIndex);
    printf("key:");
    for(counter = 0; counter < NGI_WIFI_MAX_NUM_WEP_KEYS; counter++)
    {
      printf("\n%d:", counter);
      print_NGIArray(encryption.u.WEP64.key[counter], NGI_WIFI_WEP64_KEY_LENGTH);
    }
  }
  else if(encryption.encryptionType == NGI_WIFI_ENCRYPTION_WEP128)
  {

    printf("auth_alg:%s\n", get_NGIWiFiAuthenticationAlgListFromValue(encryption.u.WEP128.authAlg));
    printf("defaultKeyIndex:%d\n", encryption.u.WEP128.defaultKeyIndex);
    printf("key:");
    for(counter = 0; counter < NGI_WIFI_MAX_NUM_WEP_KEYS; counter++)
    {
      printf("\n%d:", counter);
      print_NGIArray(encryption.u.WEP128.key[counter], NGI_WIFI_WEP128_KEY_LENGTH);
    }
  }
  else if((encryption.encryptionType == NGI_WIFI_ENCRYPTION_WPA) || (encryption.encryptionType == NGI_WIFI_ENCRYPTION_WPA2))
  {
    if(encryption.u.WPA.isAscii)
    {
      printf("the WPA key is provided in the form of an ASCII passphrase\n");
      printf("passphrase length:%d\n", encryption.u.WPA.u.passphrase.length);
      printf("passphrase Key:%s\n", encryption.u.WPA.u.passphrase.key);
    }
    else
    {
      printf("the WPA key is provided in the form of a preshared binary key\n");
      printf("PSK\n");
      print_NGIArray(encryption.u.WPA.u.PSK, NGI_WIFI_WPA_KEY_LENGTH);
    }
  }

}

void print_NGIWPSCredentials(NGIWifiCredentials credentials)
{
  print_NGIWiFiAP(credentials.AP);
  print_NGIWifiConnect(credentials.connectionKey);
}

void print_wifiAPACL(NGIWifiAPACL accessControlList)
{
  int counter = 0;
  printf("\naclListType:%s\n", get_NGIWiFiAPACLListFromValue(accessControlList.aclListType));
  printf("numEntriesInList:%d\n", accessControlList.numEntriesInList);
  for(counter = 0; counter < accessControlList.numEntriesInList; counter++)
  {
    printf("Mac Address:%s\n", (char *)print_mac_address(accessControlList.list[counter]));
  }
}

void print_WIFIWPSconfig(NGIWifiAPWPSConfig apWPSConfig)
{
  printf("wpsConfigMethods");
  print_NGIWiFiValueFromString(apWPSConfig.wpsConfigMethods, NGIWiFiWpsConfigMethodsList);
  printf("wpsState:%s\n", get_NGIWiFiWpsStateListFromValue(apWPSConfig.wpsState));
  printf("isAPLocked:%d\n", apWPSConfig.isAPLocked);
  printf("UUID:");
  print_NGIArray(apWPSConfig.UUID, NGI_WIFI_UUID_LENGTH);
  printf("\ndeviceName:%s\n", apWPSConfig.deviceName);
  printf("apPin:");
  print_NGIArray(apWPSConfig.apPin, apWPSConfig.apPinLength);

}

void print_NGIWiFiApConfig(NGIWifiAPConfig config)
{
  printf("\nWiFiApConfig Structure");
  printf("\n");
  printf("Standards:\n");
  print_NGIWiFiValueFromString(config.apStandard, NGIWiFiStandardsList);
  printf("SSID:%s\n", config.apSSID);
  printf("Channel:%d\n", config.apChannel);
  printf("BroadcastSSID:%d\n", config.apBroadcastSSID);
  print_WifiEncryption(config.apEncryption);
  print_NGIWifiConnect(config.apConnectionKey);
  printf("\n");
  print_WIFIWPSconfig(config.apWPSConfig);

}
