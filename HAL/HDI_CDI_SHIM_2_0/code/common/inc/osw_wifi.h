/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  Fusion 1 (F1)
*  Task/Module Name         :  HDI to CDI Conversion Layer
*  File Name                  :  osw_wifi.h
*  Author                      :  vedhanayagamg
*  Originated                 :  11/Nov/2011
*
******************************************************************************/
/*
CQ=>ULive00889950-USB-WiFi interface support in SHIM 2.0 v2.42, 2.49
CQ=>Warning Removal [Used CQ=>ULive01266658 - STB Property - CWE fix for SCTV] - v2.72
CQ=>ULive01276098 :CLONE of 1272427 => Retrieve the SSID & BSSID information of the AP with which the wireless interface is enrolled.  2.84
Changes for Wifi, Used CQ=>ULive01281952 - SHIM2.0 makefile changes needed to support STBS and Karaoke - v2.91 
CQ=>ULive01282446 - NDS:No networks are detected and listed on connecting 2 dongles to the STB -v2.95
CQ=>ULive01296686Get the signal strength of the AP in a wifi network.CI_236
CQ=>ULive01296686 - Get the signal strength of the AP in a wifi network. CI_244
CQ=>ULive01254835 - Wifi_Access_Point_Configuration CI_266
*/

#ifndef _OSWPNP_WIFI_H
#define _OSWPNP_WIFI_H

#include "osw_pnp.h"
#include "osw_ether.h"



#define MAX_WIFI_SSID_LENGTH                        (33) 	/*SSID Length in bytes*/
#define MAX_WIFI_UUID_LENGTH                        (16)	/*UUID Length in bytes*/
#define MAX_WIFI_MAC_ADDRESS_LENGTH                 (6)		/*WIFI MAC ADDRESS Length in bytes*/
#define MAX_WIFI_WPA_ASCII_KEY_LENGTH               (64U)	/*WIFI WPA ASCII KEY LENGTH in bytes*/
#define MAX_WIFI_WPA_KEY_LENGTH                     (32U) 	/*WIFI WPA KEY LENGTH in bytes*/
#define MAX_WIFI_WEP64_KEY_LENGTH                   (5U) /* The WEP64 key length in bytes. */
#define MAX_WIFI_WEP104_KEY_LENGTH                  (13U) /* The WEP128 key length in bytes. */

#define MAX_WIFI_NUM_WEP_KEYS                       (4U) /* The maximum number of WEP keys that can be simultaneously configured on the wireless interface. */
#define MAX_WIFI_WPS_MAX_DEVICE_PWD_LENGTH          (8U) /* The maximum device password length in bytes. */

#define MAX_WIFI_NUM_ENCRYPTIONS                    (3) /*Maximum number of encryptions supported in OSW_PNP_WIFI_AP_INFO*/

#define OSW_PNP_WIFI_AP_REGULATORY_DOMAIN_LENGTH    (4) /* length of the regulatory domain */

/*Encryption Standard*/
#define OSW_WIFI_ENCRYPTION_UNDEF                   (0x00U) /* Undefined encryption method. */
#define OSW_WIFI_ENCRYPTION_NONE                    (0x01)      /*unencrypted*/
#define OSW_WIFI_ENCRYPTION_UNSUPPORTED             (0x02)  /*Unsupported encryption method*/
#define OSW_WIFI_ENCRYPTION_WEP64                   (0x04)  /*WEP64 encryption*/
#define OSW_WIFI_ENCRYPTION_WEP128                  (0x08)  /*WEP128 encryption*/
#define OSW_WIFI_ENCRYPTION_WPA                     (0x10)  /*WPA encryption*/
#define OSW_WIFI_ENCRYPTION_WPA2                    (0x20)  /*WPA2 encryption*/

/*Cipher Suites*/
#define OSW_WIFI_CIPHER_SUITE_NONE                  (0x01)  /*No cipher suite*/
#define OSW_WIFI_CIPHER_SUITE_UNSUPPORTED           (0x02)  /*Unsupported cipher suite*/
#define OSW_WIFI_CIPHER_SUITE_TKIP                  (0x04)  /*Cipher Suite TKIP*/
#define OSW_WIFI_CIPHER_SUITE_CCMP                  (0x08)  /*Cipher Suite CCMP*/

/*Authentication Suites*/
#define OSW_WIFI_AUTHENTICATION_SUITE_NONE          (0x01)  /*No authentication suite   */
#define OSW_WIFI_AUTHENTICATION_SUITE_UNSUPPORTED   (0x02)  /*Unsupported authentication suite*/
#define OSW_WIFI_AUTHENTICATION_SUITE_PSK           (0x04)  /*PSK authentication suite*/

/*Supported Frequency Bands*/
#define OSW_WIFI_FREQUENCY_BAND_2_4GHZ              (0x01)  /* 2.4 GHz frequency band*/
#define OSW_WIFI_FREQUENCY_BAND_5GHZ                (0x02)  /* 5 GHz frequency band*/

/*WEP Authentication Algorithm*/
#define OSW_WIFI_WEP_AUTH_ALG_OPEN                  (0x01)  /*WEP Open authentication */
#define OSW_WIFI_WEP_AUTH_ALG_SHARED_KEY            (0x02)  /*WEP Shared key authentication*/

/*Wifi Standard Definitions*/
#define OSW_WIFI_STANDARD_802_11_A                  (0x00000001)  /*WiFi standard 802.11a network*/
#define OSW_WIFI_STANDARD_802_11_B                  (0x00000002)  /*WiFi standard 802.11b network   */
#define OSW_WIFI_STANDARD_802_11_G                  (0x00000004)  /*WiFi standard 802.11g network   */
#define OSW_WIFI_STANDARD_802_11_N                  (0x00000008)  /*WiFi standard 802.11n network   */

/*Wifi Operating Mode*/
#define OSW_WIFI_OPERATING_MODE_MANAGED             (0x01U) /* The wireless network interface is operating in managed mode (it is a managed STA). */
#define OSW_WIFI_OPERATING_MODE_MASTER              (0x02U) /* The wireless network interface is operating in master mode (it is an AP). */

/*Wifi Mesh Romaing status*/
#define OSW_WIFI_INTERFACE_CONFIG_ROAMING_ENABLED   (0x01U)
#define OSW_WIFI_INTERFACE_CONFIG_ROAMING_DISABLED  (0x0U)

/*WPS State of an Access point or Registrar*/
#define OSW_WIFI_WPS_STATE_DISABLED                 (0x0001U) /* WPS is disabled on the AP or registrar. */
#define OSW_WIFI_WPS_STATE_NOT_CONFIGURED           (0x0002) /*WPS not configured on Access point/Registrar*/
#define OSW_WIFI_WPS_STATE_CONFIGURED               (0x0004) /*WPS configured on Access point/Registrar*/

/*WPS PIN type to register with a registrar */
#define OSW_WIFI_WPS_PIN_TYPE_DEFAULT                   0x0000  /*WPS PIN type Default, used for PIN based registration*/
#define OSW_WIFI_WPS_PIN_TYPE_USER_SPECIFIED            0x0001  /*User Specified PIN*/
#define OSW_WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED         0x0002  /*Machine specified PIN*/
#define OSW_WIFI_WPS_PIN_TYPE_REKEY                     0x0003  /*Re-Key PIN type*/
#define OSW_WIFI_WPS_PIN_TYPE_PUSH_BUTTON               0x0004  /*Push button*/
#define OSW_WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED       0x0005  /*Registrar specified*/

/*WPS config methods supported by AP/Registrar/STA*/
#define OSW_WIFI_WPS_CONFIG_NOT_SUPPORTED               0x0000  /*WPS Config not supported*/
#define OSW_WIFI_WPS_CONFIG_LABEL                       0x0001  /*Config method Label   */
#define OSW_WIFI_WPS_CONFIG_DISPLAY                     0x0002  /*Config method Display*/
#define OSW_WIFI_WPS_CONFIG_PUSH_BUTTON                 0x0004  /*Config method Push Button*/
#define OSW_WIFI_WPS_CONFIG_KEYPAD                      0x0008  /*Config method Key Pad*/


/*  Get Wireless Network Interface Capabilities */
/*  * The wireless network interface capability bits define the capabilities of a wireless 
* network interface. Each capability is defined as a single bit in a 32-bit value,  
* to allow combinations to be made. */
#define OSW_WIFI_FEATURE_ACL_WHITE_LIST                 (0x00000001U) /* If this flag is set, the capabilities of the WiFi interface shall include the ability to limit access to just those devices whose MAC address is on supplied list when the WiFi interface is configured in AP mode */
#define OSW_WIFI_FEATURE_ACL_BLACK_LIST                 (0x00000020U) /* If this flag is set, the capabilities of the WiFi interface shall include the reject to limit access to those devices whose MAC address is on supplied list when the WiFi interface is configured in AP mode */
/* NOTE: WiFi device may support both ACL list, however only one may be configured at a given time.*/
#define OSW_WIFI_FEATURE_DENIED_LIST                    (0x00000002U)/* If this flag is set, this wireless network interface supports retrieving a list of MAC address of STAs which have requested a connection but have not been allowed to connect due to access control restrictions. */
#define OSW_WIFI_FEATURE_UUID_AVAILABLE                 (0x00000004U)/* If this flag is set, the capabilities of the wireless network interface shall include the UUID. */
#define OSW_WIFI_FEATURE_ESTIMATED_SCAN_TIME            (0x00000008U)/* If this flag is set, the capabilities of the wireless network interface shall include an estimated time for scanning operations to complete.  */
#define OSW_WIFI_FEATURE_ESTIMATED_CONNECT_TIME         (0x00000010U)/* If this flag is set, the capabilities of the wireless network interface shall include an estimated time for connection operations to complete. */
#define OSW_WIFI_FEATURE_SCAN_CONNECTED                 (0x00000040U) /* If this flag is set, the capabilities of the WiFi interface shall include the ability of a managed STA to perform a scan for wireless networks while in the connected state */
#define OSW_WIFI_FEATURE_GET_CONNECTION_INFO            (0x00000080U) /* If this flag is set, the capabilities of the WiFi interface shall include support for the function OSW_WifiGetApConnectionInfo to retrieve the SSID & BSSID of the AP with which the device has established the connection */
#define OSW_WIFI_FEATURE_EXTENDED_WPS                   (0x00000100U) /* If this flag is set, the capabilities of the WiFi interface shall include support for the function OSW_WifiInitiateWpsRegistration to start WPS registration with the AP */
#define OSW_WIFI_FEATURE_WEP_AUTH_ALG                   (0x00000200U) /* If this flag is set, the WiFi interface shall be capable of determining the authendication algorithm to be used with WEP64 and WEP128 encryption during a connection operation*/
#define OSW_WIFI_FEATURE_ACL                            (OSW_WIFI_FEATURE_ACL_WHITE_LIST) /* If this flag is set, this WiFI interface supports MAC address based access control lists (ACLs) when the wireless network interface is configured in AP mode. */

#define OSW_WIFI_FEATURE_DIAGNOSTICS             	    (0x00000400U) /*If this flag is set thn Feature diagnostics is enabled and signal strength can be obtained */


#define OSW_WIFI_DIAGNOSTIC_TYPE_RSSI            	    (0x00000001U) /*If featire diagnostics is set then the type of diagnostic can be RSSI*/

/*    Access Control List Types    */
#define  OSW_WIFI_AP_ACL_TYPE_BLACK_LIST        (0x01U) /* * The access control list type is a black list (connections from all MAC  * addresses which are not in the list shall be accepted). */
#define  OSW_WIFI_AP_ACL_TYPE_WHITE_LIST        (0x02U) /* * The access control list type is a white list (connections from all MAC   * addresses which are not in the list shall be refused).  */




/****************************************************************************************************************/

#define  OSW_PNP_WIFI_AP_REGULATORY_DOMAIN_LENGTH   (4) /* length of the regulatory domain */

/*Encryption Standard*/
#define OSW_USB_WIFI_ENCRYPTION_UNDEF                   OSW_WIFI_ENCRYPTION_UNDEF
#define OSW_USB_WIFI_ENCRYPTION_NONE                    OSW_WIFI_ENCRYPTION_NONE
#define OSW_USB_WIFI_ENCRYPTION_UNSUPPORTED             OSW_WIFI_ENCRYPTION_UNSUPPORTED
#define OSW_USB_WIFI_ENCRYPTION_WEP64                   OSW_WIFI_ENCRYPTION_WEP64
#define OSW_USB_WIFI_ENCRYPTION_WEP128                  OSW_WIFI_ENCRYPTION_WEP128
#define OSW_USB_WIFI_ENCRYPTION_WPA                     OSW_WIFI_ENCRYPTION_WPA
#define OSW_USB_WIFI_ENCRYPTION_WPA2                    OSW_WIFI_ENCRYPTION_WPA2

/*Cipher Suites*/
#define OSW_USB_WIFI_CIPHER_SUITE_NONE                  OSW_WIFI_CIPHER_SUITE_NONE
#define OSW_USB_WIFI_CIPHER_SUITE_UNSUPPORTED           OSW_WIFI_CIPHER_SUITE_UNSUPPORTED
#define OSW_USB_WIFI_CIPHER_SUITE_TKIP                  OSW_WIFI_CIPHER_SUITE_TKIP
#define OSW_USB_WIFI_CIPHER_SUITE_CCMP                  OSW_WIFI_CIPHER_SUITE_CCMP

/*Authentication Suites*/
#define OSW_USB_WIFI_AUTHENTICATION_SUITE_NONE          OSW_WIFI_AUTHENTICATION_SUITE_NONE
#define OSW_USB_WIFI_AUTHENTICATION_SUITE_UNSUPPORTED   OSW_WIFI_AUTHENTICATION_SUITE_UNSUPPORTED
#define OSW_USB_WIFI_AUTHENTICATION_SUITE_PSK           OSW_WIFI_AUTHENTICATION_SUITE_PSK

/*Supported Frequency Bands*/
#define OSW_USB_WIFI_FREQUENCY_BAND_2_4GHZ              OSW_WIFI_FREQUENCY_BAND_2_4GHZ
#define OSW_USB_WIFI_FREQUENCY_BAND_5GHZ                OSW_WIFI_FREQUENCY_BAND_5GHZ

/*WEP Authentication Algorithm*/
#define OSW_USB_WIFI_WEP_AUTH_ALG_OPEN                  OSW_WIFI_WEP_AUTH_ALG_OPEN
#define OSW_USB_WIFI_WEP_AUTH_ALG_SHARED_KEY            OSW_WIFI_WEP_AUTH_ALG_SHARED_KEY

/*Wifi Standard Definitions*/
#define OSW_USB_WIFI_STANDARD_802_11_A                  OSW_WIFI_STANDARD_802_11_A
#define OSW_USB_WIFI_STANDARD_802_11_B                  OSW_WIFI_STANDARD_802_11_B
#define OSW_USB_WIFI_STANDARD_802_11_G                  OSW_WIFI_STANDARD_802_11_G
#define OSW_USB_WIFI_STANDARD_802_11_N                  OSW_WIFI_STANDARD_802_11_N

/*Wifi Operating Mode*/
#define OSW_USB_WIFI_OPERATING_MODE_MANAGED             OSW_WIFI_OPERATING_MODE_MANAGED
#define OSW_USB_WIFI_OPERATING_MODE_MASTER              OSW_WIFI_OPERATING_MODE_MASTER

/*Wifi Mesh Roaming status*/
#define OSW_USB_WIFI_ROAMING_ENABLED                    OSW_WIFI_INTERFACE_CONFIG_ROAMING_ENABLED
#define OSW_USB_WIFI_ROAMING_DISABLED                   OSW_WIFI_INTERFACE_CONFIG_ROAMING_DISABLED

/*WPS State of an Access point or Registrar*/
#define OSW_USB_WIFI_WPS_STATE_DISABLED                 OSW_WIFI_WPS_STATE_DISABLED
#define OSW_USB_WIFI_WPS_STATE_NOT_CONFIGURED           OSW_WIFI_WPS_STATE_NOT_CONFIGURED
#define OSW_USB_WIFI_WPS_STATE_CONFIGURED               OSW_WIFI_WPS_STATE_CONFIGURED

/*WPS PIN type to register with a registrar */
#define OSW_USB_WIFI_WPS_PIN_TYPE_DEFAULT               OSW_WIFI_WPS_PIN_TYPE_DEFAULT
#define OSW_USB_WIFI_WPS_PIN_TYPE_USER_SPECIFIED        OSW_WIFI_WPS_PIN_TYPE_USER_SPECIFIED
#define OSW_USB_WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED     OSW_WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED
#define OSW_USB_WIFI_WPS_PIN_TYPE_REKEY                 OSW_WIFI_WPS_PIN_TYPE_REKEY
#define OSW_USB_WIFI_WPS_PIN_TYPE_PUSH_BUTTON           OSW_WIFI_WPS_PIN_TYPE_PUSH_BUTTON
#define OSW_USB_WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED   OSW_WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED

/*WPS config methods supported by AP/Registrar/STA*/
#define OSW_USB_WIFI_WPS_CONFIG_NOT_SUPPORTED           OSW_WIFI_WPS_CONFIG_NOT_SUPPORTED
#define OSW_USB_WIFI_WPS_CONFIG_LABEL                   OSW_WIFI_WPS_CONFIG_LABEL
#define OSW_USB_WIFI_WPS_CONFIG_DISPLAY                 OSW_WIFI_WPS_CONFIG_DISPLAY
#define OSW_USB_WIFI_WPS_CONFIG_PUSH_BUTTON             OSW_WIFI_WPS_CONFIG_PUSH_BUTTON
#define OSW_USB_WIFI_WPS_CONFIG_KEYPAD                  OSW_WIFI_WPS_CONFIG_KEYPAD


/*  Get Wireless Network Interface Capabilities */
/*  * The wireless network interface capability bits define the capabilities of a wireless 
* network interface. Each capability is defined as a single bit in a 32-bit value,  
* to allow combinations to be made. */
#define OSW_USB_WIFI_FEATURE_ACL_WHITE_LIST             OSW_WIFI_FEATURE_ACL_WHITE_LIST
#define OSW_USB_WIFI_FEATURE_ACL_BLACK_LIST             OSW_WIFI_FEATURE_ACL_BLACK_LIST
/* NOTE: WiFi device may support both ACL list, however only one may be configured at a given time.*/
#define OSW_USB_WIFI_FEATURE_DENIED_LIST                OSW_WIFI_FEATURE_DENIED_LIST
#define OSW_USB_WIFI_FEATURE_UUID_AVAILABLE             OSW_WIFI_FEATURE_UUID_AVAILABLE
#define OSW_USB_WIFI_FEATURE_ESTIMATED_SCAN_TIME        OSW_WIFI_FEATURE_ESTIMATED_SCAN_TIME
#define OSW_USB_WIFI_FEATURE_ESTIMATED_CONNECT_TIME     OSW_WIFI_FEATURE_ESTIMATED_CONNECT_TIME
#define OSW_USB_WIFI_FEATURE_SCAN_CONNECTED             OSW_WIFI_FEATURE_SCAN_CONNECTED
#define OSW_USB_WIFI_FEATURE_GET_CONNECTION_INFO        OSW_WIFI_FEATURE_GET_CONNECTION_INFO
#define OSW_USB_WIFI_FEATURE_EXTENDED_WPS               OSW_WIFI_FEATURE_EXTENDED_WPS
#define OSW_USB_WIFI_FEATURE_WEP_AUTH_ALG               OSW_WIFI_FEATURE_WEP_AUTH_ALG
#define OSW_USB_WIFI_FEATURE_ACL                        (OSW_WIFI_FEATURE_ACL_WHITE_LIST) /* If this flag is set, this WiFI interface supports MAC address based access control lists (ACLs) when the wireless network interface is configured in AP mode. */


/*    Access Control List Types    */
#define  OSW_USB_WIFI_AP_ACL_TYPE_BLACK_LIST            OSW_WIFI_AP_ACL_TYPE_BLACK_LIST
#define  OSW_USB_WIFI_AP_ACL_TYPE_WHITE_LIST            OSW_WIFI_AP_ACL_TYPE_WHITE_LIST

/* Below macro used to set the length of the regulatory domain, that is used for the DROID automation of the WIFI country code restriction */
#ifdef DROID_SUPPORT

#define WIFI_REGULATORY_DOMAIN_LENGTH 4

#endif

/****************************************************************************************************************/


/* The events from WiFi library are: */
typedef enum _wifi_event
{
  OSW_PNP_USB_WIFI_SCAN_COMPLETED = (0x00000001U), /*A scan for access points has completed*/
  OSW_PNP_USB_WIFI_CONNECTION_ESTABLISHED = (0x00000002U), /*A connection to an access point has been established*/
  OSW_PNP_USB_WIFI_CONNECTION_DROPPED = (0x00000004U), /*A connection to an access point has been dropped*/
  OSW_PNP_USB_WIFI_WPS_REGISTRATION_SUCCESSFUL = (0x00000010U), /*A WPS registration is successful*/
  OSW_PNP_USB_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED = (0x00000020U),/*A Push Button WPS registration failed because multiple Push Button sessions detected*/
  OSW_PNP_USB_WIFI_WPS_REGISTRATION_FAILED = (0x00000040U),/*A WPS registration failed*/
  OSW_PNP_USB_WIFI_WPS_INVALID_PIN = (0x00000080U), /*A WPS registration failed because of invalid PIN*/

  OSW_PNP_USB_WIFI_AP_STA_ASSOCIATED = (0x00000100U), /* A managed STA has associated with the AP. */
  OSW_PNP_USB_WIFI_AP_STA_DISASSOCIATED = (0x00000200U), /* A managed STA has disassociated with the AP. */
} OSW_PNP_USB_WIFI_DEV_EVENT;

/*Power levels*/
typedef enum
{
    OSW_PNP_USB_WIFI_POWER_OFF = 0x01,
    OSW_PNP_USB_WIFI_POWER_ON
} OSW_PNP_USB_WIFI_POWER_LEVEL;


typedef UBYTE OSW_PNP_WIFI_SSID[MAX_WIFI_SSID_LENGTH];   /*Name of the access point, NULL terminated string*/
typedef UBYTE OSW_PNP_WIFI_MAC_ADDRESS[MAX_WIFI_MAC_ADDRESS_LENGTH];    /*to store the Ethernet MAC address format: ff:ff:ff:ff:ff:ff */
typedef UBYTE OSW_PNP_WIFI_UUID[MAX_WIFI_UUID_LENGTH];

/*to store 40 bit WEP64 key*/
typedef UBYTE OSW_PNP_WIFI_WEP64_KEY[MAX_WIFI_WEP64_KEY_LENGTH];

/*used to store 104 bit WEP128 key*/
typedef UBYTE OSW_PNP_WIFI_WEP128_KEY[MAX_WIFI_WEP104_KEY_LENGTH];

/*used to store 256 bit WPA key*/
typedef UBYTE OSW_PNP_WIFI_WPA_KEY[MAX_WIFI_WPA_KEY_LENGTH];

/* encryption structure to use for the connection to the access point */
typedef UBYTE OSW_PNP_WIFI_ASCII_KEY[MAX_WIFI_WPA_ASCII_KEY_LENGTH];

/*data type for device password*/
typedef UBYTE OSW_PNP_WIFI_DEVICE_PASSWORD[MAX_WIFI_WPS_MAX_DEVICE_PWD_LENGTH];/* This structure holds the PIN used when associating an AP with a managed STA using the WPS mechanism. */

typedef struct
{
    UBYTE               length;
    OSW_PNP_WIFI_ASCII_KEY  key;
}OSW_PNP_WIFI_WPA_PASSPHRASE;

typedef UBYTE   OSW_PNP_WIFI_AP_REGULATORY_DOMAIN[4]; /* The regulatory domain the wireless network interface is operating in. */

/*encryption structure to use for the connection to the access point*/
typedef struct
{
    UBYTE encryptionType; /*One of the supported OSW_USB_WIFI_ENCRYPTION_* modes retrieved by capabilities query.*/
    union 
    {
        struct
        {
            UBYTE auth_alg; /*WEP authentication algorithm to use. This shall take one of OSW_USB_WIFI_WEP_AUTH_ALG_* constants. Valid if encryptionType is OSW_USB_WIFI_ENCRYPTION_WEP64*/
            UBYTE defaultKeyIndex; /*Specifies the default key index to store and use for WEP64 encryption*/
            OSW_PNP_WIFI_WEP64_KEY key[MAX_WIFI_NUM_WEP_KEYS];  /*Specifies the WEP64 key for the specified default index*/
        }WEP64;
        
        struct
        {   
            UBYTE auth_alg;     /*WEP authentication algorithm to use. This shall take one of OSW_USB_WIFI_WEP_AUTH_ALG_* constants. Valid if encryptionType is OSW_USB_WIFI_ENCRYPTION_WEP128*/
            UBYTE defaultKeyIndex;/*Specifies the default key index to store and use for WEP128 encryption*/
            OSW_PNP_WIFI_WEP128_KEY key[MAX_WIFI_NUM_WEP_KEYS]; /*Specifies the WEP128 key for the specified default index*/
        }WEP128;

        struct
            {
                UBYTE isAscii;
                union
                {
                    OSW_PNP_WIFI_WPA_KEY PSK; /*Specifies the pre-shared binary WPA key. Valid if encryptionType is one of the OSW_USB_WIFI_ENCRYPTION_WPA* modes.*/
                    OSW_PNP_WIFI_WPA_PASSPHRASE passPhrase;
                }wpaSelect;
            } WPA;
    }u;    
} OSW_PNP_WIFI_AP_CONNECT;


#define INVALID_WIFI_DEVICE_NUMBER    (0xFF)         /* Invalid WiFi device number */
#define INVALID_WIFI_DEVICE_INDEX     (0xFF)

#ifndef MAX_NUM_WIFI_DEVICES
#define MAX_NUM_WIFI_DEVICES (1) /* Simultaneously multiple wifi device plug-in notification is not supported, 
                                this macro used to control the notification when there is more than one wifi device plugged in */
#endif

/*structure for wifi device details*/
typedef struct _osw_wifi_device_general_info
{
    UBYTE device_no;
    UBYTE supportingOperatingModes;
    ULONG features;
    uint32_t dianosticsType;
    OSWIfName wifi_interface_name;
}OSW_WIFI_DEVICE_GENERAL_INFO;

//structure to hold the wireless network interface device information
typedef struct _osw_wifi_info
{
    UBYTE supportingOperatingModes;
    UBYTE features;
    BOOLEAN scan_requested; /* Identifies if we have made any tune request */
    int          fd;   /* Fd returned on opening the device */
    ULONG   num_scan_entries; /* number of AP scan entries */
    OSW_WIFI_DEVICE_GENERAL_INFO wifi_dev_info[MAX_NUM_WIFI_DEVICES];
}OSW_PNP_WIFI_INFO;

/*structure for encryption details*/
typedef struct
{
    UBYTE encryptionType; /*encryption type supported by the AP. One of OSW_USB_WIFI_ENCRYPTION_* constants*/
    UBYTE groupCiphers; /*Bitmap of supported group cipher suites for this encryption. One ore more of OSW_USB_WIFI_CIPHER_SUITE_* constants*/
    UBYTE pairwiseCiphers;  /*Bitmap of supported pairwise cipher suites for this encryption. One ore more of OSW_USB_WIFI_CIPHER_SUITE_* constants*/
    UBYTE authenticationSuite;/*Authentication suite supported by the AP. One of OSW_USB_WIFI_AUTHENTICATION_SUITE_* constants*/
}OSW_PNP_WIFI_ENCRYPTION;

/*to identify a specific access point*/
typedef struct
{
    OSW_PNP_WIFI_SSID SSID;     /*NULL terminated name of the access point  */
    OSW_PNP_WIFI_MAC_ADDRESS BSSID; /*MAC address of the access point*/
}OSW_PNP_WIFI_AP;

/*    XWifiAPWPSConfig    */
typedef struct 
{   
    ULONG   wpsConfigMethods;
    USHORT  wpsState;
    UBYTE     isAPLocked;
    OSW_PNP_WIFI_UUID UUID;
    UBYTE       deviceName[32]; 
    OSW_PNP_WIFI_DEVICE_PASSWORD    apPin;  
    UBYTE       apPinLength;
} OSW_PNP_WIFI_AP_WPS_CONFIG;

/*      OSW_PNP_WIFI_AP_CONFIG     */
typedef struct
{   
    USHORT      apStandard;
    OSW_PNP_WIFI_SSID       apSSID;
    ULONG       apChannel;
    UBYTE           apBroadcastSSID;
    OSW_PNP_WIFI_ENCRYPTION apEncryption;
    OSW_PNP_WIFI_AP_CONNECT     apConnectionKey;
    OSW_PNP_WIFI_AP_WPS_CONFIG  apWPSConfig;    
} OSW_PNP_WIFI_AP_CONFIG;


/*      XWifiAPACL      */
typedef struct{ 
    USHORT                          aclListType;    
    ULONG                           numEntriesInList;
    OSW_PNP_WIFI_MAC_ADDRESS  *list;
} OSW_PNP_WIFI_AP_ACL;


/*structure to hold the registrar information*/
typedef struct _osw_pnp_wifi_wps_registrar
{
    USHORT  wpsDevicePasswordType;  /*One of the OSW_USB_WIFI_WPS_PIN_TYPE_* constants*/
    USHORT  wpsConfigMethod;        /*One or more OSW_USB_WIFI_WPS_CONFIG_* constants*/
    UBYTE       isUUID;             /*Indicates if AP's UUID is available*/
    OSW_PNP_WIFI_UUID   UUID;       /*UUID of the AP, this is valid only if is UUID is 1*/
    UBYTE       rfBands;                /*Indicates the RF bands supported for Push Button configuration. This shall have one or more OSW_USB_WIFI_FREQUENCY_BAND* constants*/
} OSW_PNP_WIFI_WPS_REG_INFO;

/*structure to hold the WPS information of an Access point or Registrar*/
typedef struct _osw_pnp_wifi_wps_info
{
    ULONG               wpsState;           /*One of the OSW_USB_WIFI_WPS_STATE_* constants*/
    UBYTE               isAPLocked;         /*Indicates if Access point has locked its PIN. 0: Access point is not locked. 1: Access point is locked*/
    UBYTE               isRegistrarActive;  /*Indicates if the registrar is activated to add new enrollee. 0: Registrar is not active. 1: Registrar is active*/
    OSW_PNP_WIFI_WPS_REG_INFO   wpsRegistrar; /*wpsRegistrar containing registrar information. This is valid only if isRegistrarActive is 1*/
} OSW_PNP_WIFI_WPS_INFO;

/*structure to hold information about a specific access point*/
typedef struct _osw_pnp_wifi_ap_info
{
    ULONG       primaryChannel;     /*Primary channel used by the access point*/
    USHORT       standards;     /*The standard used by the access point. One or more of the OSW_USB_WIFI_STANDARD_* constants*/
    UBYTE       operatingMode;  /*The operation mode of the acess point. One of the OSW_USB_WIFI_OPERATING_MODE_* constants.*/
    UBYTE        rxSignalLevel; /*The strength of the received signal*/
    OSW_PNP_WIFI_ENCRYPTION  encryptions[MAX_WIFI_NUM_ENCRYPTIONS]; /*this structure containing the encryption details supported by the AP*/
    UBYTE        hasWpsInfo;    /*Indicates if WPS is supported by the access point. 1: indicates WPS support is available. 0: indicates no WPS support*/
    OSW_PNP_WIFI_WPS_INFO    wpsInfo; /*WPS information of the Access point. Valid only if WPS is supported by AP and is indicated by the flag hasWpsInfo=1*/
    OSW_PNP_WIFI_AP_REGULATORY_DOMAIN   regulatoryDomain;     /*   A NULL terminated string indicating the regulatory domain the AP is currently operating in. If the regulatory domain information is not available this field shall be the null string   */    
}OSW_PNP_WIFI_AP_INFO;


/*Retrieve Scan Results*/
typedef struct _osw_pnp_wifi_scan_info
{
    OSW_PNP_WIFI_AP          AP; /* information to identify a specific access point */
    OSW_PNP_WIFI_AP_INFO  APInfo;   /* information about a specific access point */
} OSW_PNP_WIFI_SCAN_INFO;

/* Defines the capabilities of the wireless network interface. */
typedef struct _osw_wifi_capabilities
{   
    USHORT  wifiStandards;                 /*   Identifies the Wi-Fi standards supported    */  
    UBYTE       operatingModes;                 /*   Identifies the operating modes the supported by the wireless network interface.     */ 
    UBYTE       encryptionTypes;                 /*    Identifies the types of encryption the interface supports   */   
    UBYTE       frequencyBands;                 /*   Identifies the frequency bands the interface supports.     */
    USHORT  wpsConfigMethods;                 /*   Identifies the WPS configuration methods the interface supports    */    
 	ULONG   features;       /*   Bitfield where one or more XWIFI_FEATURE_* named bits are set to indicate the features supported by this wireless network interface    */  
    UBYTE       numWEP64KeysSupported;                 /*   The maximum number of WEP 64 keys that can be simultaneously configured on the wireless network interface    */ 
    UBYTE       numWEP128KeysSupported;                 /*    The maximum number of WEP 128 keys that can be simultaneously configured on the wireless interface   */   
    OSW_PNP_WIFI_UUID   UUID;                 /*   UUID of the wireless network interface    */ 
    ULONG   estimatedScanTime;                 /*    This provides an estimated scanning time of the wireless network interface in seconds.   */    
    ULONG   estimatedConnectTime;                 /*    This provides an estimated connection time of the wireless network interface in seconds.   */
} OSW_PNP_WIFI_DEVICE_CAPS;

/* Defines the configuration parameter to be set on wireless network interface. */
typedef struct
{
    UBYTE                               operatingMode;    /* The operating mode to be set on the wireless network interface.         */
    OSW_PNP_WIFI_AP_REGULATORY_DOMAIN   regulatoryDomain; /* Null-terminated string representing the regulatory domain to be set on the wireless network interface      */
} OSW_PNP_WIFI_INTERFACE_CONFIG;

/* Defines the configuration parameter to be set on wireless network interface and mesh roaming */
typedef struct
{
    UBYTE                               operatingMode;    /* The operating mode to be set on the wireless network interface. */
    OSW_PNP_WIFI_AP_REGULATORY_DOMAIN   regulatoryDomain; /* Null-terminated string representing the regulatory domain to be set on the wireless network interface */
    UBYTE                               roamingState;     /* Mesh Roaming status */
} OSW_PNP_WIFI_INTERFACE_CONFIG_EX;

/*structure to hold the wireless network interface device information*/
typedef struct _osw_wifi_device_info
{
    OSWIfName    wifi_interface_name; /* name of the wifi interface device */
    OSW_PNP_WIFI_DEVICE_CAPS wifi_capabilities;  /* capabilities of wifi interface device */
}OSW_PNP_WIFI_DEVICE_INFO;

/*Registrar info to connect to*/
typedef struct
{
    OSW_PNP_WIFI_UUID       UUID;           /*Identifies the UUID of the wireless network interface*/
    USHORT                          deviceConfigMethod; 
    USHORT                          devicePwdType;  /*Identifies the device password type.This shall be one of the OSW_USB_WIFI_WPS_PIN_TYPE_* constants*/
    OSW_PNP_WIFI_DEVICE_PASSWORD    devicePwd;      /*Identifies the password of the device. If devicePwdId is OSW_USB_WIFI_WPS_PIN_TYPE_PUSH_BUTTON then this value shall be all-zero.*/
    UBYTE           devicePwdLength;/*length of the devicePwd*/
}OSW_PNP_WIFI_WPS_REGISTER;

//AP Credentials
typedef struct
{
    OSW_PNP_WIFI_AP         AP;         /*Access Point information to received from Registrar/AP.*/
    OSW_PNP_WIFI_AP_CONNECT connectionKey;  /*The encryption details for the connection*/
}OSW_PNP_WIFI_AP_CREDENTIALS;


typedef struct
{
    union
    {
        uint8_t SignalLevel;  			/* signal strenght information*/
        uint8_t reserved[64];			/*reserved for future use*/
    }u;
}OSW_WIFI_DIAGNOSTIC_DATA;

/*structure to hold information about a specific access point*/
typedef struct _osw_pnp_wifi_ap_info_ex
{
    ULONG       primaryChannel;     /*Primary channel used by the access point*/
    USHORT       standards;     /*The standard used by the access point. One or more of the OSW_USB_WIFI_STANDARD_* constants*/
    UBYTE       operatingMode;  /*The operation mode of the acess point. One of the OSW_USB_WIFI_OPERATING_MODE_* constants.*/
    UBYTE        rxSignalLevel; /*The strength of the received signal*/
    OSW_PNP_WIFI_ENCRYPTION  encryptions[MAX_WIFI_NUM_ENCRYPTIONS]; /*this structure containing the encryption details supported by the AP*/
    UBYTE        hasWpsInfo;    /*Indicates if WPS is supported by the access point. 1: indicates WPS support is available. 0: indicates no WPS support*/
    OSW_PNP_WIFI_WPS_INFO    wpsInfo; /*WPS information of the Access point. Valid only if WPS is supported by AP and is indicated by the flag hasWpsInfo=1*/
    OSW_PNP_WIFI_AP_REGULATORY_DOMAIN   regulatoryDomain;     /*   A NULL terminated string indicating the regulatory domain the AP is currently operating in. If the regulatory domain information is not available this field shall be the null string   */
    UBYTE        frequencyBand;
}OSW_PNP_WIFI_AP_INFO_EX;

/*to get all details of an access point*/
typedef struct
{
    OSW_PNP_WIFI_AP AP;
    OSW_PNP_WIFI_AP_INFO_EX APInfo;
}OSW_PNP_WIFI_CONNECTION_INFO;


#if defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)|| defined(SHIM_CONFIG_WIFI_SUPPORT)
extern OSW_STATUS CORENotifyWifiEvent(
                            OSW_PNP_USB_WIFI_DEV_EVENT wifi_event, 
                            UBYTE device_no);
#endif /* SHIM_USB_HOTPLUG_WIFI_SUPPORT */

void OSW_wifi_main(void);

OSW_STATUS OSW_WifiGetDeviceCapability(
                            OSWIfName wifiInterfaceName, 
                            OSW_PNP_WIFI_DEVICE_CAPS *capabilities);
OSW_STATUS OSW_WifiScanRequest(
                            OSWIfName wifiInterfaceName, 
                            UBYTE band);
OSW_STATUS OSW_WifiAbortScanRequest(
                            OSWIfName wifiInterfaceName);
OSW_STATUS OSW_WifiGetNumScanResultEntries(
                            OSWIfName wifiInterfaceName, 
                            ULONG *numEntries);
OSW_STATUS OSW_WifiGetScanResults(
                            OSWIfName wifiInterfaceName, 
                            ULONG ap_index, 
                            OSW_PNP_WIFI_SCAN_INFO *scanInfo);
OSW_STATUS OSW_WifiConnectAp(
                            OSWIfName wifiInterfaceName, 
                            OSW_PNP_WIFI_AP *wifiAp, 
                            OSW_PNP_WIFI_AP_CONNECT *encryptionInfo );
OSW_STATUS OSW_WifiDisconnectAp(
                            OSWIfName wifiInterfaceName);

OSW_STATUS OSW_WifiGetApConnectionInfo ( OSWIfName  wifiInterfaceName, OSW_PNP_WIFI_AP*  ApConnectionInfo);

OSW_STATUS OSW_WifiGetApConnectionInfoEx ( OSWIfName  wifiInterfaceName, OSW_PNP_WIFI_CONNECTION_INFO* ApConnectionInfoEx);

OSW_STATUS OSW_WifiGetApInfo(
                            OSWIfName wifiInterfaceName, 
                            OSW_PNP_WIFI_MAC_ADDRESS  BSSIDAP, 
                            OSW_PNP_WIFI_AP_INFO  *ApInfo);
OSW_STATUS OSW_WifiPowerControl(
                            OSWIfName wifiInterfaceName, 
                            OSW_PNP_USB_WIFI_POWER_LEVEL powerState );
OSW_STATUS OSW_WifiInterfaceConfigure(
                 OSWIfName         ifName,              /*     The name of the wireless network interface      */
                 OSW_PNP_WIFI_INTERFACE_CONFIG   interfaceConfig);   /* Configuration parameters to be set on the wireless network interface.  */

OSW_STATUS OSW_WifiInitiateWpsRegistration (
                        OSWIfName ifName, 
                        OSW_PNP_WIFI_WPS_REGISTER *registerInfo);
OSW_STATUS OSW_WifiCancelWpsRegistration(
                        OSWIfName ifName);
OSW_STATUS OSW_WifiGetWpsCredentials (
                        OSWIfName ifName, 
                        OSW_PNP_WIFI_AP_CREDENTIALS *credentials);
OSW_STATUS OSW_WifiGenerateWpsDevicePwd (
                        OSWIfName ifName,
                        OSW_PNP_WIFI_DEVICE_PASSWORD *devicePwd);


OSW_STATUS OSW_WifiGetDiagnostic(OSWIfName wifiInterfaceName,
                        uint32_t diagnosticType,
                        OSW_WIFI_DIAGNOSTIC_DATA *diagnosticData);   
                        
OSW_STATUS OSW_WifiGetDiagnosticCaps(OSWIfName wifiInterfaceName,
                        uint32_t *diagnosticType);
                                             
                        
OSW_STATUS OSW_WifiApConfigure ( 
                        OSWIfName ifName, 
                        OSW_PNP_WIFI_AP_CONFIG config);
OSW_STATUS OSW_WifiApGetNumberOfAssociatedDevices ( 
                        OSWIfName   ifName, 
                        ULONG *numDevices);
OSW_STATUS OSW_WifiApGetAssociatedDeviceAddr (
                        OSWIfName   ifName, 
                        ULONG   deviceIndex,
                        OSW_PNP_WIFI_MAC_ADDRESS *addr);
OSW_STATUS OSW_WifiApConfigureAccessControlList (
                        OSWIfName   ifName, 
                        UBYTE enable, 
                        OSW_PNP_WIFI_AP_ACL  *accessControlList); 
OSW_STATUS OSW_WifiApGetumberOfDeniedSta (
                        OSWIfName   ifName, 
                        ULONG *numDeniedSTA);
OSW_STATUS OSW_WifiApRetrieveDeniedStaList (
                        OSWIfName   ifName, 
                        ULONG numDeniedSTA, 
                        OSW_PNP_WIFI_MAC_ADDRESS * deniedList);
OSW_STATUS OSW_WifiApResetDeniedStaList ( 
                        OSWIfName   ifName);

OSW_STATUS OSW_WifiGetAPbandInfo(
                            OSWIfName wifiInterfaceName, 
                            OSW_PNP_WIFI_MAC_ADDRESS  BSSIDAP, 
                            UBYTE  *bandInfo);

#endif 

