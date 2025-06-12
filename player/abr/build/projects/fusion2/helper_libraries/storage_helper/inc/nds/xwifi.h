/* Wifi Helper Header file.

Copyright NDS Ltd 2011

 *
 * Not generated automatically.
 *
 * For further information, see the Wifi Helper API document.
 *
 * Changes
 * -------
 *
 * 11-05-2011 Creation.
 *
 * 29-06-2011 Removed event XWIFI_EVENT_FAILED_NODEVICE
 *
 * Ian Walker.
 */

#ifndef __XWIFI_H__
#define __XWIFI_H__

/*****************************************************************************\
  Include dependencies - Version 1.
\*****************************************************************************/
/* Posix headers */
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif


/************       Definitions         ***********/

/*           Encryption Standards      */

/* Undefined encryption method. */
#define XWIFI_ENCRYPTION_UNDEF							(0x00U)
/* Unencrypted. */
#define XWIFI_ENCRYPTION_NONE								(0x01U)
/* Unsupported encryption method. */
#define XWIFI_ENCRYPTION_UNSUPPORTED						(0x02U)
/* WEP64 encryption. */
#define XWIFI_ENCRYPTION_WEP64							(0x04U)
/* WEP128 encryption. */
#define XWIFI_ENCRYPTION_WEP128							(0x08U)
/* WPA encryption.  */
#define XWIFI_ENCRYPTION_WPA								(0x10U)
/* WPA2 encryption.  */
#define XWIFI_ENCRYPTION_WPA2								(0x20U)

/*        Cipher Suites       */

/* No cipher suite.  */
#define XWIFI_CIPHER_SUITE_NONE							(0x01U)
/* Unsupported cipher suite.  */
#define XWIFI_CIPHER_SUITE_UNSUPPORTED					(0x02U)
/* TKIP cipher suite.  */
#define XWIFI_CIPHER_SUITE_TKIP								(0x04U)
/* CCMP cipher suite.  */
#define XWIFI_CIPHER_SUITE_CCMP							(0x08U)

/*       Authentication Suites       */

/* No authentication suite.  */
#define XWIFI_AUTHENTICATION_SUITE_NONE					(0x01U)
/* Unsupported authentication suite  */
#define XWIFI_AUTHENTICATION_SUITE_UNSUPPORTED			(0x02U)
/* PSK authentication suite.  */
#define XWIFI_AUTHENTICATION_SUITE_PSK					(0x04U)

/*      Supported Frequency Bands     */

/* 2.4 GHz frequency band.    */
#define XWIFI_FREQUENCY_BAND_2_4GHZ						(0x01U)
/* 5 GHz frequency band.   */
#define XWIFI_FREQUENCY_BAND_5GHZ						(0x02U)

/*	WEP Authentication Algorithms    */

/* WEP open authentication   */
#define XWIFI_WEP_AUTH_ALG_OPEN							(0x01U)
/* WEP shared key authentication  */
#define XWIFI_WEP_AUTH_ALG_SHARED_KEY					(0x02U)

/*	XWifiIfName       */

/* The name of a wireless network interface. This shall be a null-terminated string. */
typedef char XWifiIfName[IF_NAMESIZE];

/*	Max SSID Length     */

/* The maximum length of the SSID in bytes including NULL character.  */
#define XWIFI_MAX_SSID_LENGTH 										(33U)

/*	XWifiSSID     */

/* The name of the AP as a null-terminated string.  */
typedef uint8_t XWifiSSID[XWIFI_MAX_SSID_LENGTH];

/*	MAC Address Length     */

/* The length of MAC address in bytes.  */
#define XWIFI_MAC_ADDR_LENGTH 		(6U)

/*	XWifiMacAddress     */

/* Type used to store the MAC address.  */
typedef uint8_t XWifiMacAddress[XWIFI_MAC_ADDR_LENGTH];


/*	Wi-Fi Standard Definitions    */

/* Wi-Fi standard 802.11a network.  */
#define XWIFI_STANDARD_802_11_A  							(0x0001U)
/* Wi-Fi standard 802.11b network.  */
#define XWIFI_STANDARD_802_11_B  							(0x0002U)
/* Wi-Fi standard 802.11g network.  */
#define XWIFI_STANDARD_802_11_G  							(0x0004U)
/* Wi-Fi standard 802.11n network.  */
#define XWIFI_STANDARD_802_11_N  							(0x0008U)

/*	Wi-Fi Operating Mode    */
/* The wireless network interface is operating in managed mode (it is a managed STA). */
#define XWIFI_OPERATING_MODE_MANAGED   					(0x01U)
/* The wireless network interface is operating in master mode (it is an AP). */
#define XWIFI_OPERATING_MODE_MASTER	 					(0x02U)

/*	Maximum Encryptions   */

/* The maximum number of encryptions supported by a wireless AP. */
#define XWIFI_MAX_NUM_ENCRYPTIONS									(3U)

/*	XWifiRegulatoryDomain    */

/* The regulatory domain the wireless network interface is operating in. */
typedef uint8_t		XWifiRegulatoryDomain[4];

/*	WPS State   */
/* 
 * The Wi-Fi Protected Setup (WPS) state of an AP or registrar. 
 */

/* WPS is disabled on the AP or registrar. */
#define XWIFI_WPS_STATE_DISABLED								(0x0001U)
/* WPS is not configured on the AP or registrar. */
#define XWIFI_WPS_STATE_NOT_CONFIGURED						(0x0002U)
/* WPS is configured on the AP or registrar. */
#define XWIFI_WPS_STATE_CONFIGURED							(0x0004U)


/*	WPS PIN Type */
/* 
 *The WPS PIN type to register with a registrar.
 */
/* Default WPS PIN type. */
#define XWIFI_WPS_PIN_TYPE_DEFAULT							(0x0000U)
/* User specified WPS PIN type. */
#define XWIFI_WPS_PIN_TYPE_USER_SPECIFIED					(0x0001U)
/* Machine specified WPS PIN type. */
#define XWIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED					(0x0002U)
/* Re-key WPS PIN type.  */
#define XWIFI_WPS_PIN_TYPE_REKEY								(0x0003U)
/* Push button WPS PIN type. */
#define XWIFI_WPS_PIN_TYPE_PUSH_BUTTON						(0x0004U)
/* Registrar-specified WPS PIN type. */
#define XWIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED 				(0x0005U)

/* 	WPS Configuration Methods   */
/*
 * The WPS configuration methods supported by a Wi-Fi STA.
 */

/* WPS configuration is not supported. */
#define XWIFI_WPS_CONFIG_NOT_SUPPORTED					(0x0000U)
/* Label WPS configuration is supported. */
#define XWIFI_WPS_CONFIG_LABEL							(0x0001U)
/* Display WPS configuration is supported. */
#define XWIFI_WPS_CONFIG_DISPLAY							(0x0002U)
/* Push button WPS configuration is supported. */
#define XWIFI_WPS_CONFIG_PUSH_BUTTON					(0x0004U)
/* Keypad WPS configuration is supported. */
#define XWIFI_WPS_CONFIG_KEYPAD							(0x0008U)

/*	UUID Length    */
/* 
 * The UUID length in bytes.
 */
#define XWIFI_UUID_LENGTH											(16U)


/*	Power Levels    */

/* The wireless network interface is disabled and powered off. */
#define XWIFI_POWER_OFF            						(0x00000001U)
/* The wireless network interface is enabled and powered on. */
#define XWIFI_POWER_ON             						(0x00000002U)

/*	xwifi_bss_any    */

/* Structure containing MAC address 00:00:00:00:00:00.  */
extern const XWifiMacAddress xwifi_bss_any;

/* Keys & key lengths  */

/*	WEP64 Key Length    */

/* The WEP64 key length in bytes. */
#define XWIFI_WEP64_KEY_LENGTH							(5U)

/*	XWifiWEP64Key    */

/* Type used to store 40 bit WEP64 key */
typedef uint8_t XWifiWEP64Key[XWIFI_WEP64_KEY_LENGTH];

/*   	WEP128 Key Length   */

/* The WEP128 key length in bytes. */
#define XWIFI_WEP104_KEY_LENGTH							(13U)

/*   	XWifiWEP128Key     */

/* Type used to store a 104 bit WEP128 key. */
typedef uint8_t XWifiWEP128Key[XWIFI_WEP104_KEY_LENGTH];

/*    	WPA Key Length    */

/* The WPA key length in bytes. */
#define XWIFI_WPA_KEY_LENGTH								(32U)

/*    	XWifiWPAKey     */

/* Type used to store a 256 bit WPA key. */
typedef uint8_t XWifiWPAKey[XWIFI_WPA_KEY_LENGTH];

/*         WPA ASCII Key Length    */

/* The WPA ASCII key length in bytes, including the null terminator. */
#define XWIFI_WPA_ASCII_KEY_LENGTH						(64U)

/*    	XWifiWPAAsciiKey        */

/* Type used to store an ASCII WPA passphrase of length from 8 to 63 characters, as a null-terminated string. */
typedef uint8_t XWifiWPAAsciiKey[XWIFI_WPA_ASCII_KEY_LENGTH];

/*         Maximum WEP Keys     */

/* The maximum number of WEP keys that can be simultaneously configured on the wireless interface. */
#define XWIFI_MAX_NUM_WEP_KEYS							(4U)

/*	Wi-Fi Device Password    */

/* The maximum device password length in bytes. */
#define XWIFI_WPS_MAX_DEVICE_PWD_LENGTH							(8U)

/* This structure holds the PIN used when associating an AP with a managed STA using the WPS mechanism. */
typedef uint8_t	XWifiDevicePwd[XWIFI_WPS_MAX_DEVICE_PWD_LENGTH];

/* 	Get Wireless Network Interface Capabilities    */

/* 
 * The wireless network interface capability bits define the capabilities of a wireless
 * network interface. Each capability is defined as a single bit in a 32-bit value, 
 * to allow combinations to be made.
 */
/* If this flag is set, this wireless network interface supports MAC address based access control lists (ACLs) when the wireless network interface is configured in AP mode. */
#define XWIFI_FEATURE_ACL_WHITE_LIST									(0x00000001U)
/* If this flag is set, this wireless network interface supports retrieving a list of MAC address of STAs which have requested a connection but have not been allowed to connect due to access control restrictions. */
#define XWIFI_FEATURE_DENIED_LIST   						(0x00000002U)
/* If this flag is set, the capabilities of the wireless network interface shall include the UUID. */
#define XWIFI_FEATURE_UUID_AVAILABLE						(0x00000004U)
/* If this flag is set, the capabilities of the wireless network interface shall include an estimated time for scanning operations to complete.  */
#define XWIFI_FEATURE_ESTIMATED_SCAN_TIME					(0x00000008U)
/* If this flag is set, the capabilities of the wireless network interface shall include an estimated time for connection operations to complete. */
#define XWIFI_FEATURE_ESTIMATED_CONNECT_TIME				(0x00000010U)
#define XWIFI_FEATURE_ACL_BLACK_LIST									(0x00000020U)
#define XWIFI_FEATURE_SCAN_CONNECTED  (0x00000040U)
#define XWIFI_FEATURE_GET_CONNECTION_INFO (0x00000080U)
#define XWIFI_FEATURE_EXTENDED_WPS  (0x00000100U)
#define XWIFI_FEATURE_WEP_AUTH_ALG  (0x00000200U)
#define XWIFI_FEATURE_DIAGNOSTICS   (0x00000400U)
/* Obsolete:
  The following definition for XWIFI_FEATURE_ACL is obsolete
  as of Fusion-OS Wifi Helper issue 4.
  The definition may be removed in a future version 
  of the specification and from this header file.
*/
#define XWIFI_FEATURE_ACL  (XWIFI_FEATURE_ACL_WHITE_LIST)


/*	API Events       */

/*
 * The events that the API library can generate are:
 */
/* A scan for APs has completed. */
#define XWIFI_EVENT_SCAN_COMPLETED						(0x00000001U)
/* A connection to an AP has been established. */
#define XWIFI_EVENT_CONNECTION_ESTABLISHED 				(0x00000002U)
/* A connection to an AP has been dropped. */
#define XWIFI_EVENT_CONNECTION_DROPPED					(0x00000004U)
/* A WPS registration was successful. */
#define XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL	 		(0x00000010U)
/* A push button WPS registration failed because multiple push button sessions were detected. */
#define XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED 	(0x00000020U)
/* A WPS registration failed either because the registration could not be negotiated successfully using the supplied parameters or because the registration attempt did not succeed within 120 seconds. */
#define XWIFI_EVENT_WPS_REGISTRATION_FAILED				(0x00000040U)
/* A WPS registration failed because of an invalid PIN. */
#define XWIFI_EVENT_WPS_INVALID_PIN						(0x00000080U)
/* A managed STA has associated with the AP. */
#define XWIFI_EVENT_AP_STA_ASSOCIATED						(0x00000100U)
/* A managed STA has disassociated with the AP. */
#define XWIFI_EVENT_AP_STA_DISASSOCIATED					(0x00000200U)


/*    Access Control List Types    */

/*
 * The access control list type is a black list (connections from all MAC 
 * addresses which are not in the list shall be accepted).
 */
#define XWIFI_AP_ACL_TYPE_BLACK_LIST							(0x01U)
/*
 * The access control list type is a white list (connections from all MAC 
  * addresses which are not in the list shall be refused).
  */
#define XWIFI_AP_ACL_TYPE_WHITE_LIST							(0x02U)


  /* Diagnostic Types */

#define XWIFI_DIAGNOSTIC_TYPE_RSSI                               (0x00000001U)

/************       Structures          ***********/

/*  	XWIFIUUID     */

/* Type for the UUID of an AP or registrar. */
typedef uint8_t XWifiUUID[XWIFI_UUID_LENGTH];

/*	XWifiAP   */

/* This structure holds information to identify a specific AP. */
typedef struct
{
	XWifiMacAddress			BSSID;   /* MAC address of the AP  */
	XWifiSSID				SSID;    /* NULL terminated name of the AP  */
} XWifiAP;

/*	XWifiEncryption  */

/* The encryption details. */
typedef struct
{
	uint8_t			encryptionType;     /*  Encryption type supported by the AP. This shall be one of XWIFI_ENCRYPTION_* constants  */
	uint8_t			groupCiphers;     /* Bitmap of supported group cipher suites for this encryption type. This shall be one or more of the XWIFI_CIPHER_SUITE_* constants  */
	uint8_t			pairwiseCiphers;     /*  Bitmap of supported pairwise cipher suites for this encryption type. This shall be one or more of the XWIFI_CIPHER_SUITE_* constants.  */
	uint8_t			authenticationSuite;     /* Authentication suite supported by the AP. This shall be one of XWIFI_AUTHENTICATION_SUITE_* constants   */
} XWifiEncryption;

/*	XWifiRegistrarInfo    */

/* This structure holds the registrar information. */
typedef struct
{
	uint16_t		wpsDevicePasswordType;    /*  The WPS device password type to be used to register with the AP or registrar. This shall be one of the XWIFI_WPS_PIN_TYPE_* constants  */
	uint16_t		wpsConfigMethod;    /*  The WPS configuration methods supported by the AP or registrar. This shall be a bitfield containing one or more XWIFI_WPS_CONFIG_* constants  */
	uint8_t			isUUID;    /* Indicates if the UUID of the AP is available   */
	XWifiUUID		UUID;    /*  UUID of the AP, this is valid only if isUUID is 1  */
	uint8_t			rfBands;    /*  The RF bands supported for push button configuration. This shall be a bitfield containing one or more XWIFI_FREQUENCY_BAND_* constants  */
} XWifiRegistrarInfo;

/*	XWifiWPSInfo     */

/* This structure holds the WPS information of an AP or registrar. */
typedef struct
{
	uint16_t				wpsState;     /*  Indicates if WPS is configured on the AP or registrar.  This shall be one of the XWIFI_WPS_STATE_* constants  */
	uint8_t		 		isAPLocked;     /*  If set to 1, AP shall not accept any new registrars to be added. If set to 0, the AP shall accept new registrars to be added  */
	uint8_t				isRegistrarActive;     /*  Indicates if the registrar is activated to add new enrollee  */
	XWifiRegistrarInfo		wpsRegistrar;     /*  XWifiRegistrarInfo structure containing registrar information. This is valid only if isRegistrarActive is 1  */
} XWifiWPSInfo;

/*  	XWifiAPInformation   */

/* This structure holds information about an AP. */
typedef struct
{
	uint32_t				primaryChannel;     /*   Primary channel used by the AP   */
	uint16_t				standards;     /*  The standards used by the AP. This shall be one or more of the XWIFI_STANDARD_* constants    */
	uint8_t					operatingMode;     /*   The operation mode of the AP. This shall be one of the XWIFI_OPERATING_MODE_* constants   */
	uint8_t					rxSignalLevel;     /*   The strength of the received signal. The value is monotonic and is higher for stronger signals. 0 represents no-signal and 255 represent the maximum detectable signal   */
	XWifiEncryption			encryptions[XWIFI_MAX_NUM_ENCRYPTIONS];     /*   Array of encryptions supported by the AP   */
	uint8_t 				hasWpsInfo;     /*  Indicates if WPS is supported by the AP    */
	XWifiWPSInfo			wpsInfo;     /*  WPS information of the AP. This is only valid if hasWpsInfo is set     */
	XWifiRegulatoryDomain	regulatoryDomain;     /*   A NULL terminated string indicating the regulatory domain the AP is currently operating in. If the regulatory domain information is not available this field shall be the null string   */
} XWifiAPInformation;


/*	XWiFiWPAPassphrase    */

/* The structure containing the WPA ASCII passphrase. */
typedef struct
{
	uint8_t					length;   /*  Length of the WPA ASCII key in the key member, excluding the null terminator. This shall be a value between 8 and 63  */
	XWifiWPAAsciiKey		key;     /*  The pre-shared ASCII WPA key.   */
} XWiFiWPAPassphrase;

/*	XWifiConnect   */

/* Structure containing the connection key to use for the connection to the AP. */
typedef struct
{
	uint8_t encryptionType;    /*   One of the supported XWIFI_ENCRYPTION_* types    */
	union
	{
		struct
		{
			uint8_t			authAlg;                             /*       WEP authentication algorithm to use. This shall be one of XWIFI_WEP_AUTH_ALG_* constants.
This field is valid if encryptionType is XWIFI_ENCRYPTION_WEP64.
       */
			uint8_t			defaultKeyIndex;                             /*      The index of the default key to store and use for WEP64 encryption. 
The u.WEP64.key array contains the actual keys to be configured and this fields is an index into that array. This index shall be a value between 0 and one less than the number of valid keys specified in the u.WEP64.key array.
This field is valid if encryptionType is XWIFI_ENCRYPTION_WEP64.
       */
			XWifiWEP64Key			key[XWIFI_MAX_NUM_WEP_KEYS];                             /*              */
			} WEP64;                             /*              */
		struct
		{
			uint8_t			authAlg;                             /*        WEP authentication algorithm to use      */
			uint8_t			defaultKeyIndex;                             /*       The default key index to store and use for WEP128 encryption       */
			XWifiWEP128Key	key[XWIFI_MAX_NUM_WEP_KEYS];                             /*       Contains the array of WEP128 Keys that can be simultaneously configured       */
		} WEP128;                             /*              */
		struct
		{
			uint8_t			isAscii;                             /*     0: The WPA key is provided as a pre-shared ASCII key.         */
			union
			{
				XWifiWPAKey			PSK;                             /*       The pre-shared binary WPA key.        */
				XWiFiWPAPassphrase	passphrase;                             /*        The pre-shared ASCII WPA passphrase      */
			} u;
		} WPA;                             /*              */
	} u;
} XWifiConnect;

/*      XWifiCapabilities       */

/* Defines the capabilities of the wireless network interface. */
typedef struct
{
	uint16_t	wifiStandards;                 /*   Identifies the Wi-Fi standards supported    */
	uint8_t		operatingModes;                 /*   Identifies the operating modes the supported by the wireless network interface.     */
	uint8_t		encryptionTypes;                 /*    Identifies the types of encryption the interface supports   */
	uint8_t		frequencyBands;                 /*   Identifies the frequency bands the interface supports.     */
	uint16_t	wpsConfigMethods;                 /*   Identifies the WPS configuration methods the interface supports    */
	uint32_t	features;                 /*   Bitfield where one or more XWIFI_FEATURE_* named bits are set to indicate the features supported by this wireless network interface    */
	uint8_t		numWEP64KeysSupported;                 /*   The maximum number of WEP 64 keys that can be simultaneously configured on the wireless network interface    */
	uint8_t		numWEP128KeysSupported;                 /*    The maximum number of WEP 128 keys that can be simultaneously configured on the wireless interface   */
	XWifiUUID	UUID;                 /*   UUID of the wireless network interface    */
	uint32_t	estimatedScanTime;                 /*    This provides an estimated scanning time of the wireless network interface in seconds.   */
	uint32_t	estimatedConnectTime;                 /*    This provides an estimated connection time of the wireless network interface in seconds.   */
} XWifiCapabilities;

/*        XWifiInterfaceConfig    */

/* Defines the configuration parameter to be set on wireless network interface. */
typedef struct
{
	uint8_t 					operatingMode;          /*     The operating mode to be set on the wireless network interface.         */
	XWifiRegulatoryDomain		regulatoryDomain;          /*       Null-terminated string representing the regulatory domain to be set on the wireless network interface      */
} XWifiInterfaceConfig;

/*     XWifiEvent     */

/* Contains an event and the name of the wireless network interface associated with the event. */
typedef struct
{
    uint32_t       event;
    XWifiIfName    ifName;
} XWifiEvent;

/*     XWifiScanInfo     */

/* The AP identification and scan information data. */
typedef struct
{
	XWifiAP				AP;
	XWifiAPInformation	APInfo;
} XWifiScanInfo;

/*       XWifiRegister     */

/* Obsolete:
  The following structure definition for XWifiRegister is obsolete
  as of Fusion-OS Wifi Helper issue 4.
  The definition may be removed in a future version 
  of the specification and from this header file.
*/
typedef struct
{
	XWifiUUID		UUID;
	uint16_t		deviceConfigMethod;
	uint16_t		devicePwdType;
	XWifiDevicePwd 	devicePwd;
	uint8_t			devicePwdLength;
}XWifiRegister;

/*       XWifiRegisterEx     */

typedef struct
{
    XWifiUUID       UUID;
    uint16_t        deviceConfigMethod;
    uint16_t        devicePwdType;
    XWifiDevicePwd  devicePwd;
    uint8_t         devicePwdLength;
    XWifiSSID       SSID;
} XWifiRegisterEx;

/*     XWifiCredentials     */

typedef struct
{
	XWifiAP			AP;
	XWifiConnect	connectionKey;
}XWifiCredentials;

/*    XWifiAPWPSConfig    */

typedef struct 
{
	uint32_t		wpsConfigMethods;
	uint16_t		wpsState;
	uint8_t			isAPLocked;
	XWifiUUID		UUID;
	uint8_t			deviceName[32];
	XWifiDevicePwd	apPin;
	uint8_t			apPinLength;
} XWifiAPWPSConfig;

/*      XWifiAPConfig     */
typedef struct
{
	uint16_t			apStandard;
	XWifiSSID			apSSID;
	uint32_t			apChannel;
	uint8_t				apBroadcastSSID;
	XWifiEncryption		apEncryption;
	XWifiConnect		apConnectionKey;
	XWifiAPWPSConfig	apWPSConfig;	
} XWifiAPConfig;

/*      XWifiAPACL      */

typedef struct
{
  uint16_t			aclListType;
  uint32_t			numEntriesInList;
  XWifiMacAddress		*list;
} XWifiAPACL;

  /* XWifiDiagnosticData */
typedef struct
{
    union
    {
      uint8_t  rxSignalLevel;
      uint8_t  reserved[64];
    } u;
} XWifiDiagnosticData;


/************       Prototypes          ***********/

int32_t xwifi_initialise(const int priority);     /*   The priority that shall be used for any threads created by the API library.     */
void xwifi_terminate(void);
int32_t xwifi_get_capabilities(
					const XWifiIfName ifName,                   /*     The name of the wireless network interface      */
					XWifiCapabilities * const capabilites);                   /*      Wireless network interface capabilities     */
int32_t xwifi_interface_configure(
                 const XWifiIfName         ifName,                 /*     The name of the wireless network interface      */
                 XWifiInterfaceConfig		 interfaceConfig);   /* Configuration parameters to be set on the wireless network interface.  */
int xwifi_open_event_queue(int * const fd);
void xwifi_close_event_queue(
                 const int fd);
int32_t xwifi_subscribe_events(
                            const int fd,
                            const uint32_t events);
int32_t xwifi_get_event(
						const int fd,
						XWifiEvent * const event);
int32_t xwifi_scan_request(
                   const XWifiIfName ifName,
                   uint8_t           band); 
int32_t xwifi_abort_scan_request(
                   const XWifiIfName ifName);
int32_t xwifi_get_num_scan_result_entries(
				const XWifiIfName	ifName,
				uint32_t		  * const numEntries);
int32_t xwifi_scan_retrieve_results(
				const XWifiIfName   ifName,
				uint32_t            index,
				XWifiScanInfo       * scanInfo);
int32_t xwifi_get_access_point_info (
           const XWifiIfName   ifName,
           const XWifiMacAddress BSSID,
           XWifiAPInformation  * const APInfo);
int32_t xwifi_get_diagnostics_caps (
                                const XWifiIfName ifName,
                                uint32_t * const diagnosticTypes);

int32_t xwifi_get_diagnostic (
                                const XWifiIfName ifName,
                                const uint32_t diagnosticType,
                                XWifiDiagnosticData * const diagnosticData);

int32_t xwifi_connect(
					const XWifiIfName ifName,
					const XWifiAP * const AP,
					const XWifiConnect * const connectionKey);
int32_t xwifi_disconnect(const XWifiIfName ifName);
int32_t xwifi_get_connection_info(const XWifiIfName ifName,
                                  XWifiAP * const AP);

int32_t xwifi_power_control(
               const XWifiIfName ifName,
               const uint32_t powerState);
/* Obsolete:
  The following functiondefinition for
  xwifi_wps_initiate_registration is obsolete
  as of Fusion-OS Wifi Helper issue 4.
  The definition may be removed in a future version 
  of the specification and from this header file.
*/

int32_t xwifi_wps_initiate_registration (
                           const XWifiIfName ifName,
                           const XWifiRegister *registerInfo);
int32_t xwifi_wps_cancel_registration(const XWifiIfName ifName);
int32_t xwifi_wps_get_credentials (
                           const XWifiIfName ifName,
                           XWifiCredentials * const credentials);

int32_t xwifi_wps_generate_dev_pwd (
                           const XWifiIfName ifName,
                           XWifiDevicePwd * const devicePwd);
int32_t xwifi_wps_initiate_registration_ex (
         const XWifiIfName ifName,
         const XWifiRegisterEx *registerInfo);


int32_t xwifi_ap_configure (
                           const XWifiIfName ifName,
                           const XWifiAPConfig config);
int32_t xwifi_ap_get_num_associated_devices (
           const XWifiIfName   ifName,
           uint32_t          * const numDevices);
int32_t xwifi_ap_get_associated_device_addr (
		const XWifiIfName   ifName,
		uint32_t            index,
		XWifiMacAddress     * addr);
int32_t xwifi_ap_configure_access_control_list (
           		const XWifiIfName   ifName,
					const uint8_t		enable,
					XWifiAPACL	* const accessControlList);	
int32_t xwifi_ap_get_num_denied_sta (
           		const XWifiIfName   ifName,
					uint32_t	* numDeniedSTA);
int32_t xwifi_ap_retrieve_denied_sta_list (
					const XWifiIfName   ifName,
					uint32_t		numDeniedSTA,
                  XWifiMacAddress * deniedList);
int32_t xwifi_ap_reset_denied_sta_list (
           		const XWifiIfName   ifName);


#ifdef __cplusplus 
} 
#endif

#endif    /* __XWIFI_H__  */

