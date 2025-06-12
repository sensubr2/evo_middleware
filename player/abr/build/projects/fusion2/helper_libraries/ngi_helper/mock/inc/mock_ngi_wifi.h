/**
******************************************************************
* @file mock_ngi_wifi.h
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
#ifndef __NGI_MOCK_MOCKNGIWIFI_H__
#define __NGI_MOCK_MOCKNGIWIFI_H__

#include <nds/ngi_wifi.h>

/* Get the capabilities of a wireless network interface. */
NGI_STATUS ngi_wifi_get_capabilities_func(const NGIDevice * dev, NGIWifiCapabilities * const capabilites);

/* Configure the wireless network interface to set the operating mode and regulatory domain. */
NGI_STATUS ngi_wifi_interface_configure_func(const NGIDevice * dev, const NGIWifiInterfaceConfig * interfaceConfig);

/* Get the current configuration of the wireless network interface. */
NGI_STATUS ngi_wifi_interface_get_config_func(const NGIDevice * dev, NGIWifiInterfaceConfig * const interfaceConfig);

/* Reset the wireless network interface configuration to set the default values. */
NGI_STATUS ngi_wifi_reset_default_settings_func(const NGIDevice * dev);

/***************************************************************************
 *			Event Handling
 ***************************************************************************/

/* Open the event queue and return a file descriptor to the client. */
NGI_STATUS ngi_wifi_open_event_queue_func(int *const fd);

/* Closes the event queue. */
NGI_STATUS ngi_wifi_close_event_queue_func(const int fd);

/* Subscribe to the events that the API library can generate. */
NGI_STATUS ngi_wifi_subscribe_events_func(const int fd, const uint32_t events);

/* Retrieves an event. */
NGI_STATUS ngi_wifi_get_event_func(const int fd, NGIWifiEvent * const event);

/***************************************************************************
 *			Scanning
 ***************************************************************************/

/* Start scanning for access points. */
NGI_STATUS ngi_wifi_scan_request_func(const NGIDevice * dev, uint8_t band);

/* Cancel a scan operation that is already initiated and in progress. */
NGI_STATUS ngi_wifi_abort_scan_request_func(const NGIDevice * dev);

/* Get the number of scan result entries to read when scanning is in progress or completed. */
NGI_STATUS ngi_wifi_get_num_scan_result_entries_func(const NGIDevice * dev, uint32_t * const numEntries);

/* Retrieve the results of a scan for access points. */
NGI_STATUS ngi_wifi_scan_retrieve_results_func(const NGIDevice * dev, uint32_t index, NGIWifiScanInfo * ScanInfo);

/***************************************************************************
 *			Statistics and Data
 ***************************************************************************/

/* Retrieve the information for the specified access point. */
NGI_STATUS ngi_wifi_get_access_point_info_func(const NGIDevice * dev, const NGIWifiMacAddress * BSSID, NGIWifiAPInformation * const APInfo);

/***************************************************************************
 *			Wifi Station Management
 ***************************************************************************/

/* Set the configuration to connect to a specified access point. */
NGI_STATUS ngi_wifi_set_connection_config_func(const NGIDevice * dev, const NGIWifiAP * const AP, const NGIWifiConnect * const encryption);

/* Retrieve the information about the current connection. */
NGI_STATUS ngi_wifi_get_connection_info_func(const NGIDevice * dev, NGIWifiAP * const AP,
                                             NGIWifiConnect * const encryption, uint32_t * const connectionStatus);

/***************************************************************************
 *			Wifi Station Management Extended APIs
 ***************************************************************************/

/* Set the configuration to connect to a specified access point. */
NGI_STATUS ngi_wifi_set_connection_config_ex_func(const NGIDevice * dev,const NGIWifiAP * AP, const NGIWifiEncryption * encryption,
                                                const NGIWifiConnect    * connectionKey);

/* Retrieve the information about the current connection. */
NGI_STATUS ngi_wifi_get_connection_info_ex_func(const NGIDevice * dev, NGIWifiAP * const AP, NGIWifiEncryption * const encryption,
                                                NGIWifiConnect * const connectionKey, uint32_t * const connectionStatus);


/***************************************************************************
 *			Connection
 ***************************************************************************/

/* Request a connection to the specified access point. */
NGI_STATUS ngi_wifi_connect_func(const NGIDevice * dev);

/* Disconnect from an access point. */
NGI_STATUS ngi_wifi_disconnect_func(const NGIDevice * dev);

/***************************************************************************
 *			Power Management
 ***************************************************************************/

/* Put the specified wireless network interface into the specified power state. */
NGI_STATUS ngi_wifi_power_control_func(const NGIDevice * dev, const uint32_t powerState);

/* Get the current power state of the wireless interface. */
NGI_STATUS ngi_wifi_power_get_state_func(const NGIDevice * dev, uint32_t * powerState);

/***************************************************************************
 *			WPS Registration
 ***************************************************************************/

/* Initiate WPS registration process, this is an asynchronous call. */
NGI_STATUS ngi_wifi_wps_initiate_registration_func(const NGIDevice * dev, const NGIWifiRegister *registerInfo);

/* Cancel a previously initiated WPS Registration request. */
NGI_STATUS ngi_wifi_wps_cancel_registration_func(const NGIDevice * dev);

/* Retrieve Access Point credentials after successful registration. */
NGI_STATUS ngi_wifi_wps_get_credentials_func(const NGIDevice * dev, NGIWifiCredentials * const credentials);

/* This API generates an 8 byte device password. */
NGI_STATUS ngi_wifi_wps_generate_dev_pwd_func(const NGIDevice * dev, NGIWifiDevicePwd * const devicePwd);

/***************************************************************************
 *			WiFi Access Point Management
 ***************************************************************************/

/* Configure the Wireless interface Access Point parameters */
NGI_STATUS ngi_wifi_ap_configure_func(const NGIDevice * dev, const NGIWifiAPConfig * config);

/* Get the Wireless interface Access Point parameters. */
NGI_STATUS ngi_wifi_ap_get_config_func(const NGIDevice * dev, NGIWifiAPConfig * const config);

/* Get the number of associated devices to AP. */
NGI_STATUS ngi_wifi_ap_get_num_associated_devices_func(const NGIDevice * dev, uint32_t * const numDevices);

/* Retrieves the associated device’s MAC address. */
NGI_STATUS ngi_wifi_ap_get_associated_device_addr_func(const NGIDevice * dev, uint32_t index, NGIWifiMacAddress * addr);
/* Configures MAC address based Access Control list. */
NGI_STATUS ngi_wifi_ap_configure_access_control_list_func(const NGIDevice * dev,
                                                          const uint8_t enable, NGIWifiAPACL * const accessControlList);

/* Get the number of entries in the configured Access Control list. */
NGI_STATUS ngi_wifi_ap_get_access_control_list_num_entries_func(const NGIDevice * dev, uint32_t * const numEntriesInList);

/* Get the currently configured Access Control list. */
NGI_STATUS ngi_wifi_ap_get_access_control_list_func(const NGIDevice * dev, uint8_t * const enable, NGIWifiAPACL * const accessControlList);

/* Retrieve the number of STA for which the association is denied due to access control list restrictions. */
NGI_STATUS ngi_wifi_ap_get_num_denied_sta_func(const NGIDevice * dev, uint32_t * numDeniedSTA);

/* Retrieve the MAC addresses of the STAs for which the association is denied due to access control list restrictions. */
NGI_STATUS ngi_wifi_ap_retrieve_denied_sta_list_func(const NGIDevice * dev, uint32_t numDeniedSTA, NGIWifiMacAddress * deniedList);

/* Resets the denied STA list. */
NGI_STATUS ngi_wifi_ap_reset_denied_sta_list_func(const NGIDevice * dev);


uint32_t get_ngi_wifi_client_event_mask(void);

int getWifiFifoClientFD(void);

#endif
