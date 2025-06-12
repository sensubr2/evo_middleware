/**
******************************************************************
* @file mock_ngi_print.h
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
#ifndef __NGI_MOCK__MOCKNGIPRINT_H__
#define __NGI_MOCK__MOCKNGIPRINT_H__

#include <nds/ngi_deviceinfo.h>
#include <nds/ngi_cablelink.h>
#include <nds/ngi_wifi.h>

typedef struct _ngiNameValuePair_t
{
  char *name;
  unsigned int value;
} ngiNameValuePair_t;
uint32_t get_NGIValueFromString(char *String, ngiNameValuePair_t * List);
char *get_NGIStringFromValue(uint32_t value, ngiNameValuePair_t * List);
uint32_t get_NGIWANIPConnectionTypeFromString(char *String);
uint32_t get_NGIWANIPCapabilityFromString(char *String);

uint32_t get_NGIStatusFromString(char *String);
char *get_NGIStatusFromValue(uint32_t value);
uint32_t get_NGIServiceFromString(char *String);
char *get_NGIServiceFromValue(uint32_t value);
uint32_t get_NGIDeviceInfoUseStatusFromString(char *String);
char *get_NGIDeviceInfoUseStatusFromValue(uint32_t value);
void print_NGIStatus(NGI_STATUS status);
void printNGIDeviceInfo(NGIDeviceInfo deviceinfo);
uint32_t get_NGICableLinkStateFromString (char *String);
char * get_NGINGICableLinkStateFromValue (uint32_t value);
uint32_t get_NGICableLinkScanStatusListFromString (char *String);
char * get_NGICableLinkScanStatusListFromValue (uint32_t value);
uint32_t get_NGICableLinkAnnexListFromString (char *String);
char * get_NGICableLinkAnnexListFromValue (uint32_t value);
uint32_t get_NGICableLinkModulationListFromString (char *String);
char * get_NGICableLinkModulationListFromValue (uint32_t value);
void printNGICableLinkInfo(NGICableLinkInfo CableLinkInfo);
void   print_wifiCapabilities(NGIWifiCapabilities capabilities);
uint32_t get_NGIWiFiStandardsListFromString(char *String);
char *get_NGIWiFiStandardsListFromValue(uint32_t value);
uint32_t get_NGIWiFiOperatingModesListFromString(char *String);
char *get_NGIWiFiOperatingModesListFromValue(uint32_t value);
uint32_t get_NGIWiFiEncryptionsListFromString(char *String);
char *get_NGIWiFiEncryptionsListFromValue(uint32_t value);
uint32_t get_NGIWiFiFrequencyBandsListFromString(char *String);
char* get_NGIWiFiFrequencyBandsListFromValue(uint32_t value);
uint32_t get_NGIWiFiWpsConfigMethodsListFromString(char *String);
char* get_NGIWiFiWpsConfigMethodsListFromValue(uint32_t value);
uint32_t get_NGIWiFiFeaturesListFromString(char *String);
char *get_NGIWiFiFeaturesListFromValue(uint32_t value);
uint32_t  get_NGIWiFiCipherListFromString(char* String);
char *get_NGIWiFiCipherListFromValue(uint32_t value);
uint32_t  get_NGIWiFiAuthenticationSuiteListFromString(char* String);
char *get_NGIWiFiAuthenticationSuiteListFromValue(uint32_t value);
uint32_t  get_NGIWiFiWpsStateListFromString(char* String);
char *get_NGIWiFiWpsStateListFromValue(uint32_t value);
uint32_t  get_NGIWiFiWpsDevicePasswordTypeListFromString(char* String);
char *get_NGIWiFiWpsDevicePasswordTypeListFromValue(uint32_t value);
uint32_t  get_NGIWiFiAuthenticationAlgListFromString(char* String);
char *get_NGIWiFiAuthenticationAlgListFromValue(uint32_t value);
uint32_t  get_NGIWiFiPowerStateListFromString(char* String);
char *get_NGIWiFiPowerStateListFromValue(uint32_t value);
uint32_t get_NGIWiFiConnStatListFromString(char *String);
uint32_t get_NGIWANINGIWANIPVersionFromString(char *String);
uint32_t get_NGIWANIPaddressingTypeFromString(char *String);
uint32_t get_NGILanhostCapabilityFromString(char *String);
uint32_t get_NGILanhostconfigMethodFromString(char *String);
uint32_t get_NGILanhostDHCPALGStatusFromString(char *String);
uint32_t get_NGI_Yes_No_ValuesFromString(char *String);
uint32_t get_NGIWANIPEventFromString(char *String);
uint32_t get_NGIWANIPconnectionStatusFromString(char *String);
uint32_t get_NGIWANIPlastConnectionErrorFromString(char *String);    
char *get_NGIWiFiConnStatListFromValue(uint32_t value);
uint32_t get_NGIWiFiAPACLListFromString(char *String);
char *get_NGIWiFiAPACLListFromValue(uint32_t value);
void print_NGIWiFiValueFromString(uint32_t value, ngiNameValuePair_t ngiNameValuePair[]);
void print_WiFiInterfaceConfig(NGIWifiInterfaceConfig interfaceConfig);
void print_NGIWiFiAP(NGIWifiAP AP);
void print_wpsRegistrar(NGIWifiRegistrarInfo wpsRegistrar);
void print_WpsInfo(NGIWifiWPSInfo wpsInfo);
void print_NGIWiFiAPInfo(NGIWifiAPInformation APInfo);
void print_NGIWifiConnect(NGIWifiConnect encryption);
void print_NGIWPSCredentials(NGIWifiCredentials credentials);
void print_wifiAPACL(NGIWifiAPACL accessControlList);
void print_WIFIWPSconfig(NGIWifiAPWPSConfig apWPSConfig);
void print_NGIWiFiApConfig(NGIWifiAPConfig config);
char *print_mac_address(unsigned char *ptr);
void print_WifiEncryption(NGIWifiEncryption encr);
uint32_t get_NGIWifiEventsListFromString(char *String);
char *get_NGIWifiEventsListFromValue(uint32_t value);

#endif                          /*  */

