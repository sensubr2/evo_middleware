#ifndef __MOCK_NGI_DYNAMIC_H__
#define __MOCK_NGI_DYNAMIC_H__
#include <stdio.h>
#include <string.h>
#include <nds/ngi_common.h>
#include <nds/ngi_lanhost.h>
#include <nds/ngi_wifi.h>

#define READ_DATA 0x01
#define EXIT_THREAD (READ_DATA+1)
    
/* This enum identfy a NGI structure of  a mock NGI structure containing values to be modified. */ 
typedef enum 
{    MOCK_NGI_VALUES_UNDEF, MOCK_NGI_VALUES_DEVICEINFO_INFO, /* NGIDeviceInfo */ 
      MOCK_NGI_VALUES_DEVICEINFO_UPTIME, /* uptime */ 
      MOCK_NGI_VALUES_DEVICEINFO_USE_STATUS, /* NGIDeviceInfoUseStatus */ 
      MOCK_NGI_VALUES_CABLELINK_CAPABILITIES, /* Identifies the NGICableLinkCapabilities structure. */ 
      MOCK_NGI_VALUES_CABLELINK_INFO, /* NGICableLinkInfo */ 
      MOCK_NGI_VALUES_WANIPCONNECTION_CAPABILITIES, /* NGIWANIPConnectionCapabilities */ 
      MOCK_NGI_VALUES_WANIPCONNECTION_CONFIG, /* NGIWANIPConnectionConfig */ 
      MOCK_NGI_VALUES_WANIPCONNECTION_STATUS_INFO, /* NGIWANIPConnectionStatusInfo */ 
#if 1	
      MOCK_NGI_VALUES_WIFI_CAPABILITIES, /* NGIWifiCapabilities */ 
      MOCK_NGI_VALUES_WIFI_SCAN_RESULT, /* MockNGIValuesSet_Wifi_ScanResult */ 
      MOCK_NGI_VALUES_WIFI_INFO, /* MockNGIValuesSet_Wifi_Info */ 
      MOCK_NGI_VALUES_WIFI_CONNECTION_STATUS, /* MockNGIValuesSet_Wifi_ConnectionStatus */ 
      MOCK_NGI_VALUES_WIFI_CREDENTIAL, /* NGIWifiCredentials */ 
      MOCK_NGI_VALUES_WIFI_AP_ASSOCIATED_DEVICES, /* MockNGIValuesSet_Wifi_AP_AssociatedDevices */ 
      MOCK_NGI_VALUES_WIFI_AP_DENIED_LIST,/*MockNGIValuesSet_Wifi_AP_DeniedList*/
      MOCK_NGI_VALUES_LANHOST_CAPABILITIES, /* NGILanHostCapabilities */ 
      MOCK_NGI_VALUES_LANHOST_DHCP_ALG_INFO, /* NGIHNClientInfo */ 
      MOCK_NGI_VALUES_LANHOST_DHCP_ALG_SEARCH_STATUS, /* NGIHNClientSearchStatus */ 
      MOCK_NGI_VALUES_LANHOST_HNCLIENT_SET_CONFIG,
#endif  /*  */
  MOCK_NGI_VALUES_LASTVALUE 
} MockNGIValuesSetId;
/* 
 * Ask the NGI mock to generate an event.
 *  dev: the device concerned by the event generation.
 *  service: the service concerned by the event generation.
 *  version: the service version.
 *  event: the event to generate. This event must be defined whithin the given service and service version.
 *  delay: time to wait before generating the event.
 */ 
    NGI_STATUS mock_ngi_generate_event(const NGIDevice * dev, NGIService service, NGIServiceVersion version, const void *event,
                                       NGITime delay);
/* Ask the NGI mock to modify a value or a set of values.
 *  dev: the device concerned by the values modifications.
 *  service: the service concerned by the values modification.
 *  version: the service version.
 *  valuesSetId: one of MockNGIValuesSetId enum value, to identify the structure given in valuesSet.
 *  valuesSet: the structure of values to modify. This structure is identified using the valuesSetId.
 *             The structure must correspond to the definition in the service and service version in the case of 
 *             a NGI structure, or to a mock structure.
 *  valuesSetSize: the size of the provided valuesSet.
 *  delay: time to wait before modifying the values.
 */ 
    NGI_STATUS mock_ngi_modify_values(const NGIDevice * dev, NGIService service, NGIServiceVersion version,
                                      MockNGIValuesSetId valuesSetId, const void *valuesSet, uint32_t valuesSetSize, NGITime delay);
void destroy_update_value_lists(void);
NGI_STATUS mock_ngi_get_dynamic_value(MockNGIValuesSetId NGIValuesSetId, void *request, void *value);


typedef struct 
{
  NGIWifiMacAddress BSSID;
  NGIWifiAPInformation APInfo;
} MockNGIValuesSet_Wifi_Info;

typedef struct 
{
  uint32_t connectionStatus;
} MockNGIValuesSet_Wifi_ConnectionStatus;

#define MOCK_NGI_VALUES_WIFI_MAX_SCAN_INFO		20
typedef struct 
{
  uint32_t numEntries;
  NGIWifiScanInfo scanInfo[MOCK_NGI_VALUES_WIFI_MAX_SCAN_INFO];
} MockNGIValuesSet_Wifi_ScanResult;

#define MOCK_NGI_VALUES_WIFI_MAX_ASSOCIATED_DEVICES		20
typedef struct 
{
  uint32_t numDevices;
  NGIWifiMacAddress addr[MOCK_NGI_VALUES_WIFI_MAX_ASSOCIATED_DEVICES];
} MockNGIValuesSet_Wifi_AP_AssociatedDevices;

#define MOCK_NGI_VALUES_WIFI_MAX_DENIED_DEVICES                   20
typedef struct 
{
     uint32_t numDevices;
     NGIWifiMacAddress addr[MOCK_NGI_VALUES_WIFI_MAX_DENIED_DEVICES];
} MockNGIValuesSet_Wifi_AP_DeniedDevicesList;

#define MOCK_NGI_VALUES_LANHOST_MAX_PREASSIGNED_ADDR	30
typedef struct 
{
  uint32_t nbEntries;
  NGIDHCPServerPreassignedAddr preassignations[MOCK_NGI_VALUES_LANHOST_MAX_PREASSIGNED_ADDR];
} MockNGIValuesSet_LANHost_PreassignedAddr;

#define MOCK_NGI_VALUES_LANHOST_MAX_IP_INTERFACES	10
typedef struct 
{
  uint32_t nbEntries;
  NGILANHostIPInterface ipInterfaces[MOCK_NGI_VALUES_LANHOST_MAX_IP_INTERFACES];
} MockNGIValuesSet_LANHost_IPInterfaces;

#endif
    
