/**
 ******************************************************************
 *
 * @file ngi_wifi.h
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


#ifndef __NGI_WIFI_H__
#define __NGI_WIFI_H__

#ifdef __cplusplus
extern "C"
{
#endif

/**************************/
/*        Include         */
/**************************/

/* NGI headers */
#include <nds/ngi_common.h>


/***************************************************************************
 *			Common Definitions and Types
 ***************************************************************************/

/* Encryption Standard */

/* Undefined. */
#define NGI_WIFI_ENCRYPTION_UNDEF			(0x00U)
/* Unencrypted. */
#define NGI_WIFI_ENCRYPTION_NONE			(0x01U)
/* Unsupported encryption method. */
#define NGI_WIFI_ENCRYPTION_UNSUPPORTED		(0x02U)
/* WEP64 encryption. */
#define NGI_WIFI_ENCRYPTION_WEP64			(0x04U)
/* WEP128 encryption. */
#define NGI_WIFI_ENCRYPTION_WEP128			(0x08U)
/* WPA encryption. */
#define NGI_WIFI_ENCRYPTION_WPA				(0x10U)
/* WPA2 encryption. */
#define NGI_WIFI_ENCRYPTION_WPA2			(0x20U)


/* Cipher Suites */

/* No cipher suite */
#define NGI_WIFI_CIPHER_SUITE_NONE			(0x01U)
/* Unsupported cipher suite */
#define NGI_WIFI_CIPHER_SUITE_UNSUPPORTED	(0x02U)
/* Cipher Suite TKIP */
#define NGI_WIFI_CIPHER_SUITE_TKIP			(0x04U)
/* Cipher Suite CCMP */
#define NGI_WIFI_CIPHER_SUITE_CCMP			(0x08U)

/* Authentication suites */

/* No authentication suite */
#define NGI_WIFI_AUTHENTICATION_SUITE_NONE			(0x01U)
/* Unsupported authentication suite */
#define NGI_WIFI_AUTHENTICATION_SUITE_UNSUPPORTED	(0x02U)
/* PSK authentication suite */
#define NGI_WIFI_AUTHENTICATION_SUITE_PSK			(0x04U)

/* Supported Frequency Bands*/

/* 2.4 GHz frequency band. */
#define NGI_WIFI_FREQUENCY_BAND_2_4GHZ		(0x01U)
/* 5 GHz frequency band. */
#define NGI_WIFI_FREQUENCY_BAND_5GHZ		(0x02U)


/* WEP Authentication Algorithm */

/* WEP Open authentication */
#define NGI_WIFI_WEP_AUTH_ALG_OPEN			(0x01U)
/* WEP Shared key authentication */
#define NGI_WIFI_WEP_AUTH_ALG_SHARED_KEY	(0x02U)

/* Max SSID Length. Indicates the maximum length of SSID in bytes including NULL character. */
#define NGI_WIFI_MAX_SSID_LENGTH 			(33U)

/* Name of the access point, this shall be a null-terminated string. */
typedef unsigned char NGIWifiSSID[NGI_WIFI_MAX_SSID_LENGTH];

/* Type used to store the Ethernet MAC address. */
typedef uint8_t NGIWifiMacAddress[6];

/* This structure holds information to identify a specific access point. */
typedef struct
{
	NGIWifiMacAddress BSSID;
	NGIWifiSSID       SSID;
} NGIWifiAP;


/* Wifi Standard Definitions
 * 	This defines the WiFi standard. 
 */
/* WiFi standard 802.11a network */
#define NGI_WIFI_STANDARD_802_11_A  (0x0001U)
/* WiFi standard 802.11b network */
#define NGI_WIFI_STANDARD_802_11_B  (0x0002U)
/* WiFi standard 802.11g network */
#define NGI_WIFI_STANDARD_802_11_G  (0x0004U)
/* WiFi standard 802.11n network */
#define NGI_WIFI_STANDARD_802_11_N  (0x0008U)


/* Wifi Operating Mode
 *	This defines the WiFi operating mode of the Wireless network interface.
 */
/* Wireless network interface is operating in Managed mode. */
#define NGI_WIFI_OPERATING_MODE_MANAGED		(0x01U)
/* Wireless network interface is operating in Master Mode (Access point). */
#define NGI_WIFI_OPERATING_MODE_MASTER		(0x02U)

/* WIFI Max Encryptions
 *	This defines the maximum number of encryptions supported in NGIWifiAPInformation.
 */
#define NGI_WIFI_MAX_NUM_ENCRYPTIONS		(3U)


/*  The Regulatory Domain of the Wireless network interface operating in. */
typedef uint8_t		NGIWifiRegulatoryDomain[4];


/* This defines the structure for encryption details */
typedef struct 
{
	uint8_t encryptionType;
	uint8_t groupCiphers;
	uint8_t	pairwiseCiphers;
	uint8_t authenticationSuite;
} NGIWifiEncryption;



/* Power Levels */
/* The wireless network interface is disabled and powered off. */
#define NGI_WIFI_POWER_OFF				(0x00000001U)
/* The wireless network interface is enabled and powered on.*/
#define NGI_WIFI_POWER_ON				(0x00000002U)
/* The wireless network interface is disabled and powered off remotely by Internet Service Provider (ISP). 
 * It is not possible to reactivate it through NGI. 
 */
#define NGI_WIFI_POWER_OFF_MANAGEMENT	(0x00000004U)

/* Structure containing MAC address 00:00:00:00:00:00. */
extern const NGIWifiMacAddress ngi_wifi_bss_any;

/* Indicates the WEP 64-bit key length in bytes */
#define NGI_WIFI_WEP64_KEY_LENGTH		(5U)

/* Type used to store 40 bit WEP64 key */
typedef uint8_t NGIWifiWEP64Key[NGI_WIFI_WEP64_KEY_LENGTH];

/* Indicates the WEP128 Key length in bytes */
#define NGI_WIFI_WEP128_KEY_LENGTH		(13U)

/* Type used to store 104 bit WEP128 key */
typedef uint8_t NGIWifiWEP128Key[NGI_WIFI_WEP128_KEY_LENGTH];

/* Indicates the WPA key length in bytes */
#define NGI_WIFI_WPA_KEY_LENGTH			(32U)

/* Type used to store 256 bit WPA key */
typedef uint8_t NGIWifiWPAKey[NGI_WIFI_WPA_KEY_LENGTH];

/* Indicates the maximum number of WEP keys that can be simultaneously configured on the wireless interface. */
#define NGI_WIFI_MAX_NUM_WEP_KEYS		(4U)

/* Indicates the WPA ascii key length in bytes, including the NULL termination. */
#define NGI_WIFI_WPA_ASCII_KEY_LENGTH	(64U)

/* Type used to store an ASCII WPA passphrase of length from 8 to 63 characters. */
typedef uint8_t NGIWifiWPAAsciiKey[NGI_WIFI_WPA_ASCII_KEY_LENGTH];

/* Structure used to store the WPA passphrase. */
typedef struct
{
    uint8_t length;
    NGIWifiWPAAsciiKey key;
} NGIWiFiWPAPassphrase;



/* The encryption structure to use for the connection to the access point. */
typedef struct
{
	uint8_t encryptionType;
	union
	{
		struct
		{
			uint8_t				authAlg;
			uint8_t				defaultKeyIndex;
			uint8_t				isAscii[NGI_WIFI_MAX_NUM_WEP_KEYS];
			NGIWifiWEP64Key		key[NGI_WIFI_MAX_NUM_WEP_KEYS];
		} WEP64;
		struct
		{
			uint8_t				authAlg;
			uint8_t				defaultKeyIndex;
			uint8_t				isAscii[NGI_WIFI_MAX_NUM_WEP_KEYS];
			NGIWifiWEP128Key	key[NGI_WIFI_MAX_NUM_WEP_KEYS];
		} WEP128;
		struct
		{
			uint8_t				isAscii;
			union
			{
				NGIWifiWPAKey	PSK;
				NGIWiFiWPAPassphrase passphrase;
			} u;
		} WPA;
	} u;
} NGIWifiConnect;



/* WPS State
 *	Indicates the WPS state of an Access point or Registrar.
 */
/* WPS disabled on Access point/Register */
#define NGI_WIFI_WPS_STATE_DISABLED					(0x0001U)
/* WPS not configured on Access point/Registrar */
#define NGI_WIFI_WPS_STATE_NOT_CONFIGURED			(0x0002U)
/* WPS configured on Access point/Registrar */
#define NGI_WIFI_WPS_STATE_CONFIGURED				(0x0004U)


/* WPS PIN Type
 *	Indicates the WPS PIN type to register with a registrar.
 */
/* WPS PIN type Default, used for PIN based registration */
#define NGI_WIFI_WPS_PIN_TYPE_DEFAULT				(0x0000U)
/* WPS PIN type User Specified PIN */
#define NGI_WIFI_WPS_PIN_TYPE_USER_SPECIFIED		(0x0001U)
/* WPS PIN type Machine specified */
#define NGI_WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED		(0x0002U)
/* WPS PIN type Re-key */
#define NGI_WIFI_WPS_PIN_TYPE_REKEY					(0x0003U)
/* WPS PIN type Push Button */
#define NGI_WIFI_WPS_PIN_TYPE_PUSH_BUTTON			(0x0004U)
/* WPS PIN type Registrar Specified */
#define NGI_WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED	(0x0005U)


/* WPS Config Methods
 *	Indicates the WPS config methods supported by AP/Registrar/STA.
 */
/* WPS Config not supported */
#define NGI_WIFI_WPS_CONFIG_NOT_SUPPORTED			(0x0000U)
/* Config method Label */
#define NGI_WIFI_WPS_CONFIG_LABEL					(0x0001U)
/* Config method Display */
#define NGI_WIFI_WPS_CONFIG_DISPLAY					(0x0002U)
/* Config method Push Button */
#define NGI_WIFI_WPS_CONFIG_PUSH_BUTTON				(0x0004U)
/* Config method Key Pad */
#define NGI_WIFI_WPS_CONFIG_KEYPAD					(0x0008U)

/* Indicates the UUID length in bytes */
#define NGI_WIFI_UUID_LENGTH		(16U)

/* UUID of the Access Point and Registrar */
typedef uint8_t NGIWifiUUID[NGI_WIFI_UUID_LENGTH];

/* This structure holds the registrar information. */
typedef struct
{
	uint16_t	wpsDevicePasswordType;
	uint16_t	wpsConfigMethod;
	uint8_t		isUUID;
	NGIWifiUUID	UUID;
	uint8_t		rfBands;
} NGIWifiRegistrarInfo;

/* This structure holds the WPS information of an Access point or Registrar. */
typedef struct
{
	uint16_t				wpsState;
	uint8_t					isAPLocked;
	uint8_t					isRegistrarActive; 
	NGIWifiRegistrarInfo	wpsRegistrar;
} NGIWifiWPSInfo;


/* This structure holds information about a specific access point. */
typedef struct
{
	uint32_t		primaryChannel;
	uint16_t		standards;
	uint8_t			operatingMode; 
	uint8_t			rxSignalLevel;
	NGIWifiEncryption encryptions[NGI_WIFI_MAX_NUM_ENCRYPTIONS];
	uint8_t			hasWpsInfo;
	NGIWifiWPSInfo	wpsInfo;
	NGIWifiRegulatoryDomain regulatoryDomain;
} NGIWifiAPInformation;


/* Indicates the Max device password length in bytes. */
#define NGI_WIFI_WPS_MAX_DEVICE_PWD_LENGTH		(8U)

/* Type used to store the PIN used when associating an Access Point 
 * to a station using the Wifi Protected Setup mechanism. 
 */
typedef uint8_t NGIWifiDevicePwd[NGI_WIFI_WPS_MAX_DEVICE_PWD_LENGTH];


/***************************************************************************
 *			General
 ***************************************************************************/
 
/* WiFi Capability Bits
 *	The WiFi interface capability bits definitions cover all the known capabilities 
 *	for a wireless network interface. The values are all defined using a single bit
 *	in a 32-bit cell, to allow combinations to be made.
 */
/* If this flag is set, this wireless network interface supports MAC address based access control when the wireless network interface is configured in AP mode. */
#define NGI_WIFI_FEATURE_ACL							(0x00000001U)
/* If this flag is set, this wireless network interface supports retrieving a list of MAC address of the STA for which association request is denied due to access control restriction can be retrieved. */
#define NGI_WIFI_FEATURE_DENIED_LIST   					(0x00000002U)
/* If this flag is set, this wireless network interface generates UUID and is available in the capabilities structure. */
#define NGI_WIFI_FEATURE_UUID_AVAILABLE					(0x00000004U)
/* If this flag is set, this wireless network interface shall provide an estimated time for scanning operation to complete. */
#define NGI_WIFI_FEATURE_ESTIMATED_SCAN_TIME			(0x00000008U)
/* If this flag is set, this wireless network interface shall provide an estimated time for connection operation to complete. */
#define NGI_WIFI_FEATURE_ESTIMATED_CONNECT_TIME			(0x00000010U)
/* If this flag is set, this wireless network interface shall provide the functions to configure STAs. */
#define NGI_WIFI_FEATURE_STA_CONFIGURATION				(0x00010000U)
/* If this flag is set, this wireless network interface shall provide the functions to control connection operations. */
#define NGI_WIFI_FEATURE_CONNECTION_CONTROL				(0x00020000U)
/* If this flag is set, this wireless network interface shall provide the functions for scanning operations. */
#define NGI_WIFI_FEATURE_SCANNING_CONTROL				(0x00040000U)
/* If this flag is set, this wireless network interface shall provide the functions to retrieve statistics and information about a specific AP. */
#define NGI_WIFI_FEATURE_STAT_INFO						(0x00080000U)
/* If this flag is set, this wireless network interface shall provide the functions for power control. */
#define NGI_WIFI_FEATURE_POWER_CONTROL					(0x00100000U)
/* If this flag is set, this wireless network interface shall generate events. */
#define NGI_WIFI_FEATURE_EVENTS							(0x00200000U)
/* If this flag is set, this wireless network interface shall provide the function to reset the factory settings. */
#define NGI_WIFI_FEATURE_RESET_DEFAULT_SETTINGS			(0x00400000U)
/* If this flag is set, this wireless network interface shall provide the functions to configure the current status of the access point. */
#define NGI_WIFI_FEATURE_AP_CONFIGURATION				(0x00800000U)
/* If this flag is set, the WEP and WPA pre-shared keys cannot be retrieved from AP or STA configuration. */
#define NGI_WIFI_FEATURE_HIDDEN_KEYS					(0x01000000U)

/* Define the capabilities of the wireless network interface. */
typedef struct
{
	uint16_t    wifiStandards;
	uint8_t     operatingModes;
	uint8_t     encryptionTypes;
	uint8_t     frequencyBands;
	uint16_t    wpsConfigMethods;
	uint32_t    features;
	uint8_t     numWEP64KeysSupported;
	uint8_t     numWEP128KeysSupported;
	NGIWifiUUID	UUID;
	NGITime     estimatedScanTime;
	NGITime     estimatedConnectTime;
} NGIWifiCapabilities;


/* Get the capabilities of a wireless network interface. */
typedef NGI_STATUS (*ngi_wifi_get_capabilities) (
						const NGIDevice * dev,
						NGIWifiCapabilities * const capabilites);

				 
/* Defines the configuration parameter to be set on wireless network interface. */
typedef struct
{
	uint8_t					operatingMode;
	NGIWifiRegulatoryDomain	regulatoryDomain;
} NGIWifiInterfaceConfig;


/* Configure the wireless network interface to set the operating mode and regulatory domain. */
typedef NGI_STATUS (*ngi_wifi_interface_configure) (
						const NGIDevice *dev,
						const NGIWifiInterfaceConfig * interfaceConfig);


/* Get the current configuration of the wireless network interface. */
typedef NGI_STATUS (*ngi_wifi_interface_get_config) (
						const NGIDevice *dev,
						NGIWifiInterfaceConfig * const interfaceConfig);

/* Reset the wireless network interface configuration to set the default values. */
typedef NGI_STATUS (*ngi_wifi_reset_default_settings) (
						const NGIDevice *dev);


/***************************************************************************
 *			Event Handling
 ***************************************************************************/

/* API Events
 *	The events that the API library can generate are:
 */
/* A scan for access points has completed. */
#define NGI_WIFI_EVENT_SCAN_COMPLETED        				(0x00000001U)
/* A connection to an access point has been established. */
#define NGI_WIFI_EVENT_CONNECTION_ESTABLISHED				(0x00000002U)
/* A connection to an access point has been dropped. */
#define NGI_WIFI_EVENT_CONNECTION_DROPPED    				(0x00000004U)
/* Event error due to wireless network device removed. */
#define NGI_WIFI_EVENT_FAILED_NODEVICE	     				(0x00000008U)
/* A WPS registration is successful. */
#define NGI_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL 			(0x00000010U)
/* A Push Button WPS registration failed because multiple Push Button sessions detected. */
#define NGI_WIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED	(0x00000020U)
/* A WPS registration failed */
#define NGI_WIFI_EVENT_WPS_REGISTRATION_FAILED				(0x00000040U)
/* A WPS registration failed */
#define NGI_WIFI_EVENT_WPS_INVALID_PIN						(0x00000080U)
/* A STA has associated with the AP */
#define NGI_WIFI_EVENT_AP_STA_ASSOCIATED					(0x00000100U)
/* A STA has disassociated with the AP */
#define NGI_WIFI_EVENT_AP_STA_DISASSOCIATED					(0x00000200U)
/* The removable wireless network device has been plugged. */
#define NGI_WIFI_EVENT_DEVICE_CONNECTED	     				(0x00000400U)
/* The configuration of the wireless interface has been modified through another management interface than NGI. */
#define NGI_WIFI_EVENT_CONFIG_MODIFIED_BY_MANAGEMENT		(0x00010000U)



/* Open the event queue and return a file descriptor to the client. */
typedef NGI_STATUS (*ngi_wifi_open_event_queue) (
						int *const fd);


/* Closes the event queue. */
typedef NGI_STATUS (*ngi_wifi_close_event_queue) (
						const int fd);

				 
/* Subscribe to the events that the API library can generate. */
typedef NGI_STATUS (*ngi_wifi_subscribe_events) (
						const int fd,
						const uint32_t events);

							
/* Contains an event and the wireless network device handle associated with the event. */
typedef struct
{
	uint32_t	event;
	NGIDevice	device;
} NGIWifiEvent;

							
/* Retrieves an event. */
typedef NGI_STATUS (*ngi_wifi_get_event) (
						const int fd,
						NGIWifiEvent * const event);

						
/***************************************************************************
 *			Scanning
 ***************************************************************************/


/* Start scanning for access points. */
typedef NGI_STATUS (*ngi_wifi_scan_request) (
						const NGIDevice * dev,
						uint8_t           band); 

/* Cancel a scan operation that is already initiated and in progress. */
typedef NGI_STATUS (*ngi_wifi_abort_scan_request) (
						const NGIDevice * dev );

/* Get the number of scan result entries to read when scanning is in progress or completed. */
typedef NGI_STATUS (*ngi_wifi_get_num_scan_result_entries) (
						const NGIDevice * dev,
						uint32_t        * const numEntries);

/* Contain access point identification and access point scan information data structures. */
typedef struct
{
	NGIWifiAP				AP;
	NGIWifiAPInformation	APInfo;
} NGIWifiScanInfo;

/* Retrieve the results of a scan for access points. */
typedef NGI_STATUS (*ngi_wifi_scan_retrieve_results) (
						const NGIDevice * dev,
						uint32_t          index,
						NGIWifiScanInfo * ScanInfo);

		 
		 
/***************************************************************************
 *			Statistics and Data
 ***************************************************************************/

/* Retrieve the information for the specified access point. */
typedef NGI_STATUS (*ngi_wifi_get_access_point_info) (
						const NGIDevice * dev,
						const NGIWifiMacAddress * BSSID,
						NGIWifiAPInformation * const APInfo);

		   
/***************************************************************************
 *			Wifi Station Management
 ***************************************************************************/
		   
/* Set the configuration to connect to a specified access point. */
typedef NGI_STATUS (*ngi_wifi_set_connection_config) (
						const NGIDevice * dev,
						const NGIWifiAP *  AP,
						const NGIWifiConnect * connectionKey);

/* Set the configuration to connect to a specified access point with encryption. */
typedef NGI_STATUS (*ngi_wifi_set_connection_config_ex) (
						const NGIDevice * dev,
						const NGIWifiAP * AP,
						const NGIWifiEncryption * encryption,
						const NGIWifiConnect    * connectionKey);


/* Connection Status */
/* The wireless network interface is not connected. */
#define NGI_WIFI_CONNECTION_STATUS_DISCONNECTED			(0x00000001U)
/* The wireless network interface is connected to the access point. */
#define NGI_WIFI_CONNECTION_STATUS_CONNECTED			(0x00000002U)
/* The wireless network interface is connected to the access point. */
#define NGI_WIFI_CONNECTION_STATUS_CONNECTING			(0x00000003U)
/* The wireless network interface failed to connect to the access point. */
#define NGI_WIFI_CONNECTION_STATUS_FAILED				(0x00000004U)


/* Retrieve the information about the current connection. */
typedef NGI_STATUS (*ngi_wifi_get_connection_info) (
						const NGIDevice * dev,
						NGIWifiAP * const AP,
						NGIWifiConnect * const connectionKey,
						uint32_t * const connectionStatus);

/* Retrieve the information about the current connection with encryption. */
typedef NGI_STATUS (*ngi_wifi_get_connection_info_ex) (
						const NGIDevice * dev,
						NGIWifiAP * const AP,
						NGIWifiEncryption * const encryption,
						NGIWifiConnect    * const connectionKey,
						uint32_t * const connectionStatus);


/***************************************************************************
 *			Connection
 ***************************************************************************/
		   
/* Request a connection to the specified access point. */
typedef NGI_STATUS (*ngi_wifi_connect) (
						const NGIDevice * dev);

/* Disconnect from an access point. */
typedef NGI_STATUS (*ngi_wifi_disconnect) (
						const NGIDevice * dev);
		   
		   
/***************************************************************************
 *			Power Management
 ***************************************************************************/
 
/* Put the specified wireless network interface into the specified power state. */
typedef NGI_STATUS (*ngi_wifi_power_control) (
						const NGIDevice * dev,
						const uint32_t powerState);

/* Get the current power state of the wireless interface. */
typedef NGI_STATUS (*ngi_wifi_power_get_state) (
						const NGIDevice * dev,
						uint32_t * const powerState);



/***************************************************************************
 *			WPS Registration
 ***************************************************************************/


/* Contain WPS register information. */
typedef struct
{
	NGIWifiUUID			UUID;
	uint16_t			deviceConfigMethod;
	uint16_t			devicePwdType;
	NGIWifiDevicePwd	devicePwd;
	uint8_t				devicePwdLength;
} NGIWifiRegister;



/* Initiate WPS registration process, this is an asynchronous call. */
typedef NGI_STATUS (*ngi_wifi_wps_initiate_registration) (
						const NGIDevice * dev,
						const NGIWifiRegister * registerInfo);

/* Cancel a previously initiated WPS Registration request. */
typedef NGI_STATUS (*ngi_wifi_wps_cancel_registration) (                                                                                                           
						const NGIDevice * dev);


/* Wifi Credentials */
typedef struct
{
	NGIWifiAP		AP;
	NGIWifiConnect	connectionKey;
} NGIWifiCredentials;


/* Retrieve Access Point credentials after successful registration. */
typedef NGI_STATUS (*ngi_wifi_wps_get_credentials) (
						const NGIDevice * dev,
						NGIWifiCredentials * const credentials);


/* This API generates an 8 byte device password. */
typedef NGI_STATUS (*ngi_wifi_wps_generate_dev_pwd) (
						const NGIDevice * dev,
						NGIWifiDevicePwd * const devicePwd);

						   
						   
/***************************************************************************
 *			WiFi Access Point Management
 ***************************************************************************/

/* WPS Configuration of the Wifi AP */
typedef struct 
{
	uint32_t	wpsConfigMethods;
	uint16_t	wpsState;
	uint8_t		isAPLocked;
	NGIWifiUUID	UUID;
	uint8_t		deviceName[32];
	NGIWifiDevicePwd apPin;
	uint8_t		apPinLength;
} NGIWifiAPWPSConfig;


/* Wifi AP Configuration */
typedef struct
{
	uint16_t			apStandard;
	NGIWifiSSID			apSSID;
	uint32_t			apChannel;
	uint8_t				apBroadcastSSID;
	NGIWifiEncryption	apEncryption;
	NGIWifiConnect		apConnectionKey;
	NGIWifiAPWPSConfig	apWPSConfig;
} NGIWifiAPConfig;


/* Configure the Wireless interface Access Point parameters */
typedef NGI_STATUS (*ngi_wifi_ap_configure) (
						const NGIDevice * dev,
						const NGIWifiAPConfig * config);

						   
/* Get the Wireless interface Access Point parameters. */
typedef NGI_STATUS (*ngi_wifi_ap_get_config) (
						const NGIDevice * dev,
						NGIWifiAPConfig * const config);


/* Get the number of associated devices to AP. */
typedef NGI_STATUS (*ngi_wifi_ap_get_num_associated_devices) (
						const NGIDevice * dev,
						uint32_t * const numDevices);

		   
/* Retrieves the associated device's MAC address. */
typedef NGI_STATUS (*ngi_wifi_ap_get_associated_device_addr) (
						const NGIDevice * dev,
						uint32_t          index,
						NGIWifiMacAddress * addr);


/* Access Control list types */

/* The Access control list type is Black list */
#define NGI_WIFI_AP_ACL_TYPE_BLACK_LIST					(0x01U)
/* The Access control list type is White list */
#define NGI_WIFI_AP_ACL_TYPE_WHITE_LIST					(0x02U)

/* Access Control List configuration */
typedef struct
{
	uint16_t			aclListType;
	uint32_t			numEntriesInList;
	NGIWifiMacAddress	*list;
} NGIWifiAPACL;



/* Configures MAC address based Access Control list. */
typedef NGI_STATUS (*ngi_wifi_ap_configure_access_control_list) (
						const NGIDevice * dev,
						const uint8_t     enable,
						NGIWifiAPACL * const accessControlList);           

/* Get the number of entries in the configured Access Control list. */
typedef NGI_STATUS (*ngi_wifi_ap_get_access_control_list_num_entries)(
						const NGIDevice *dev,
						uint32_t * const numEntriesInList);

/* Get the currently configured Access Control list. */
typedef NGI_STATUS (*ngi_wifi_ap_get_access_control_list) (
						const NGIDevice * dev,
						uint8_t * const enable,
						NGIWifiAPACL * const accessControlList);


/* Retrieve the number of STA for which the association is denied due to access control list restrictions. */
typedef NGI_STATUS (*ngi_wifi_ap_get_num_denied_sta) (
						const NGIDevice * dev,
						uint32_t	    * numDeniedSTA);


/* Retrieve the MAC addresses of the STAs for which the association is denied due to access control list restrictions. */
typedef NGI_STATUS (*ngi_wifi_ap_retrieve_denied_sta_list) (
						const NGIDevice  * dev,
						uint32_t           numDeniedSTA,
						NGIWifiMacAddress * deniedList);




/* Resets the denied STA list. */
typedef NGI_STATUS (*ngi_wifi_ap_reset_denied_sta_list) (
						const NGIDevice * dev);







/* This defines the function array for Wifi configuration for a service version with value set to 1. */
typedef struct
{
	ngi_wifi_get_capabilities			get_capabilities;
	ngi_wifi_interface_configure		interface_configure;
	ngi_wifi_interface_get_config		interface_get_config;
	ngi_wifi_reset_default_settings		reset_default_settings;
	
	ngi_wifi_open_event_queue			open_event_queue;
	ngi_wifi_close_event_queue			close_event_queue;
	ngi_wifi_subscribe_events			subscribe_events;
	ngi_wifi_get_event					get_event;
	
	ngi_wifi_scan_request				scan_request;
	ngi_wifi_abort_scan_request			abort_scan_request;
	ngi_wifi_get_num_scan_result_entries	get_num_scan_result_entries;
	ngi_wifi_scan_retrieve_results		scan_retrieve_results;
	
	ngi_wifi_get_access_point_info		get_access_point_info;

	ngi_wifi_set_connection_config		set_connection_config;
	ngi_wifi_get_connection_info		get_connection_info;
	ngi_wifi_set_connection_config_ex	set_connection_config_ex;
	ngi_wifi_get_connection_info_ex		get_connection_info_ex;

	ngi_wifi_connect					connect;
	ngi_wifi_disconnect					disconnect;
	
	ngi_wifi_power_control				power_control;
	ngi_wifi_power_get_state			power_get_state;
	
	ngi_wifi_wps_initiate_registration	wps_initiate_registration;
	ngi_wifi_wps_cancel_registration	wps_cancel_registration;
	ngi_wifi_wps_get_credentials		wps_get_credentials;
	ngi_wifi_wps_generate_dev_pwd		wps_generate_dev_pwd;
	
	ngi_wifi_ap_configure				ap_configure;
	ngi_wifi_ap_get_config				ap_get_config;
	ngi_wifi_ap_get_num_associated_devices	ap_get_num_associated_devices;
	ngi_wifi_ap_get_associated_device_addr	ap_get_associated_device_addr;
	
	ngi_wifi_ap_configure_access_control_list		ap_configure_access_control_list ;
	ngi_wifi_ap_get_access_control_list_num_entries	ap_get_access_control_list_num_entries;
	ngi_wifi_ap_get_access_control_list		ap_get_access_control_list;
	ngi_wifi_ap_get_num_denied_sta			ap_get_num_denied_sta;
	ngi_wifi_ap_retrieve_denied_sta_list	ap_retrieve_denied_sta_list;
	ngi_wifi_ap_reset_denied_sta_list		ap_reset_denied_sta_list;
} NGIWifiConfiguration_v2;


#ifdef __cplusplus
}
#endif

#endif /* __NGI_WIFI_H__ */
