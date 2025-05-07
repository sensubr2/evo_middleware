/*****************************************************************************
*  Copyright (c) 1999  : NDS - News Digital Systems Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 1.0
*  Task/Module Name    :  Peripheral Control
*  File Name           :  apidev.h
*  Author              :  Bernard Wozny
*  Originated          :  06/07/99
*
*  Description         :  Header file for peripheral devices
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   TAYLORST  $$Date:   May 19 2000 09:10:32  $
*
******************************************************************************/

#ifndef APIDEV_HEADER
#define APIDEV_HEADER

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "device.h"

#include "apitype.h"
#include "apisvm.h"

/*! \file apidev.h
 *   \brief API for peripheral devices.
 *
 */

/*! \ingroup apidev_defines
 * @{
 */
#define MAX_LENGTH_USB_SERIAL_NUMBER 256
                 /*!< Maximum length of USB Serial Number */

#define MAX_LENGTH_DEVICE_NAME 22
                 /*!< Maximum length of Device Name */

#define MAX_LENGTH_USB_DEVICE_NAME MAX_LENGTH_DEVICE_NAME /* Not used - Added only for backward compatablity */
                 /*!< Maximum length of USB Device Name */
#define MAX_LENGTH_RGMII_DEVICE_NAME    64
                 /*!< Maximum length of RGMII Device Name */
#ifndef MAX_NUMBER_OF_PNPDEVICES
#define MAX_NUMBER_OF_PNPDEVICES 2
#endif
                 /*!< Maximum number of PnP Devices Supported. To increase this number proper fix has to be in
                      place in pluggabledevice.c in function HandleDeviceAttachNotification */
#define MAX_LENGTH_USB_VENDOR_NAME 256
                 /*!< Maximum length of USB Device Vendor name */
#define MAX_USB_STR_LENGTH 128
                 /*!< Generic maximum length for USB */
/*CQ 966971: Hot plugin support for  ESATA device*/
#define MAX_LENGTH_FIRMWARE_REVISION_NUMBER 9
				 /*!< Maximum length of the firmware revision of the SATA/ESATA device */
#define MAX_LENGTH_ESATA_MODEL_ID 41
#define MAX_LENGTH_ESATA_MANUFACTURER_ID 32

                /*!< Maximum length of the model id of the SATA/ESATA device */
#define MAX_LENGTH_ESATA_SERIAL_NUMBER 21
                /*!< Maximum length of serial number of SATA/ESATA device */
#define MAX_LENGTH_ESATA_DEVICE_NAME 64
				/*!< Maximum length of ESATA Device Name */
#define MAX_ESATA_STR_LENGTH 128
				/*!< Generic maximum length for ESATA */
#define MAX_DEV_NUM_STR_LENTH 4
				/*!< Maximum length of device number string */
/*!< Encryption Standard*/
#define WIFI_ENCRYPTION_UNDEF       (0x00)
                /*!< Undefined encryption method. */
#define WIFI_ENCRYPTION_NONE        (0x01)
                /*!< Unencrypted */
#define WIFI_ENCRYPTION_UNSUPPORTED (0x02)
                /*!< Unsupported encryption method */
#define WIFI_ENCRYPTION_WEP64       (0x04)
                /*!< WEP64 encryption */
#define WIFI_ENCRYPTION_WEP128      (0x08)
                /*!< WEP128 encryption */
#define WIFI_ENCRYPTION_WPA         (0x10)
                /*!< WPA encryption */
#define WIFI_ENCRYPTION_WPA2        (0x20)  /*!< WPA2 encryption */

/*!< New Macro introduced to support mixed mode encryption i.e both WPA and WPA2 are supported by AP and WiFi helper as well
		If any other mixed mode encryption to be supported in future, please do use the contiguous numbers from here for the new macros introduced */
#define WIFI_ENCRYPTION_WPA2_MIXED  (0x50)  /*!< WPA/WPA2 encryption */

/*!< Cipher Suite Standard*/
#define WIFI_CIPHER_SUITE_NONE                       (0x01)
       /*!< No cipher  */
#define WIFI_CIPHER_SUITE_UNSUPPORTED                (0x02)
       /*!< Not supported  */
#define WIFI_CIPHER_SUITE_TKIP                       (0x04)
       /*!< TKIP Cipher Suite  */
#define WIFI_CIPHER_SUITE_CCMP                       (0x08)
       /*!< CCMP cipher suite */
#define WIFI_CIPHER_SUITE_GCMP                       (0x10)
       /*!< GCMP cipher suite */


/*!< Authentication Suite Standard*/
#define WIFI_AUTHENTICATION_SUITE_NONE                   (0x01)
       /*!< No cipher  */
#define WIFI_AUTHENTICATION_SUITE_UNSUPPORTED            (0x02)
       /*!< Not supported  */
#define WIFI_AUTHENTICATION_SUITE_PSK                    (0x04)
       /*!< PSK Authentication Suite  */


/*!< WiFi Standard*/
#define WIFI_STANDARD_802_11_A  (0x01)
                /*!< WiFi standard 802.11a network */
#define WIFI_STANDARD_802_11_B  (0x02)
                /*!< WiFi standard 802.11b network */
#define WIFI_STANDARD_802_11_G  (0x04)
                /*!< WiFi standard 802.11g network */
#define WIFI_STANDARD_802_11_N  (0x08)
                /*!< WiFi standard 802.11n network */
#define WIFI_STANDARD_802_11_AC (0x10)
                /*!< WiFi standard 802.11ac network */


/*!< WPS Power Mode*/
#define WIFI_POWER_MODE_OFF    0x0001
                /*!< Power mode off*/
#define WIFI_POWER_MODE_ON     0x0002
                /*!< Power mode on*/

/*!< WiFi operating mode*/
#define WIFI_OPERATING_MODE_MANAGED (0x01)
                /*!< Managed mode. Device will act as Managed STA */
#define WIFI_OPERATING_MODE_MASTER  (0x02)
                /*!< Master mode. Device will act as Access Point */

#define WIFI_ROAMING_ENABLED     (0x01)
#define WIFI_ROAMING_DISABLED    (0x0)


/*!< WPS config methods supported by AP/Registrar/STA*/
#define WIFI_WPS_CONFIG_NOT_SUPPORTED       0x0000
                /*!< WPS Config not supported*/
#define WIFI_WPS_CONFIG_LABEL               0x0001
                /*!< Config method Label*/
#define WIFI_WPS_CONFIG_DISPLAY             0x0002
                /*!< Config method Display*/
#define WIFI_WPS_CONFIG_PUSH_BUTTON         0x0004
                /*!< Config method Push Button*/
#define WIFI_WPS_CONFIG_KEYPAD              0x0008
                /*!< Config method Key Pad*/

/*!< WPS PIN type to register with a registrar*/
#define WIFI_WPS_PIN_TYPE_DEFAULT               0x0000
                /*!< WPS PIN type Default, used for PIN based registration*/
#define WIFI_WPS_PIN_TYPE_USER_SPECIFIED        0x0001
                /*!< User Specified PIN*/
#define WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED     0x0002
                /*!< Machine specified PIN*/
#define WIFI_WPS_PIN_TYPE_REKEY                 0x0003
                /*!< Re-Key PIN type*/
#define WIFI_WPS_PIN_TYPE_PUSH_BUTTON           0x0004
                /*!< Push button*/
#define WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED   0x0005
                /*!< Registrar specified*/

/*!< WiFi features supported by network device*/
#define WIFI_FEATURE_ACL                    (0x00000001U)
                /*!< If this flag is set, this wireless network interface supports MAC address based access control lists (ACLs) when the wireless network interface is configured in AP mode. */
#define WIFI_FEATURE_DENIED_LIST            (0x00000002U)
                /*!< If this flag is set, this wireless network interface supports retrieving a list of MAC address of STAs which have requested a connection but have not been allowed to connect due to access control restrictions. */
#define WIFI_FEATURE_UUID_AVAILABLE         (0x00000004U)
                /*!< this flag is set, the capabilities of the wireless network interface shall include the UUID. */
#define WIFI_FEATURE_ESTIMATED_SCAN_TIME    (0x00000008U)
                /*!< this flag is set, the capabilities of the wireless network interface shall include an estimated time for scanning operations to complete.  */
#define WIFI_FEATURE_ESTIMATED_CONNECT_TIME (0x00000010U)
                /*!< this flag is set, the capabilities of the wireless network interface shall include an estimated time for connection operations to complete. */
#define WIFI_FEATURE_SCAN_CONNECTED         (0x00000040U) /*CQ-1281136*/
                /*!If this flag is set, the capabilities of the wireless network interface shall include the capability of a managed STA to perform a scan for wireless networks while in the connected state. */
#define WIFI_FEATURE_GET_CONNECTION_INFO    (0x00000080U)
                /*If this flag is set, the capability of the wireless network interface shall include support for the function wifi_get_connection_info(), to retrieve the SSID and BSSID of the AP with which the device has established a connection.*/


/*!< WPS State of an Access point or Registrar*/
#define WIFI_WPS_STATE_DISABLED             (0x0000)
                /*!< WPS is disabled on the AP or registrar. */
#define WIFI_WPS_STATE_NOT_CONFIGURED       (0x0001)
                /*!< WPS not configured on Access point/Registrar*/
#define WIFI_WPS_STATE_CONFIGURED           (0x0002)
                /*!< WPS configured on Access point/Registrar*/

/*!< WEP Authentication Algorithm*/
#define WIFI_WEP_AUTH_ALG_OPEN          (0x01)
                /*!< WEP Open authentication */
#define WIFI_WEP_AUTH_ALG_SHARED_KEY    (0x02)
                /*!< WEP Shared key authentication*/


/*AP Signal strength value*/
#define WIFI_AP_SIGNAL_STRENGTH_MIN_VALUE (0x00)
                /*!< Signal strength minimum value */
#define WIFI_AP_SIGNAL_STRENGTH_MAX_VALUE (0xFF)
                /*!< Signal strength maximum value */

/*!< WiFi event description */
#define WIFI_EVENT_DESC_DEV_SCAN_COMPLETED                  (0x00)
                /*!< wifi scan completed event descriptor */
#define WIFI_EVENT_DESC_DEV_SCAN_TIMEOUT                    (0x01)
                /*!< wifi scan timeout event descriptor */
#define WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED              (0x00)
                /*!< wifi connection established event descriptor */
#define WIFI_EVENT_DESC_AP_CONNECT_DROPPED                  (0x01)
                /*!< wifi event AP connection dropped event descriptor */
#define WIFI_EVENT_DESC_AP_CONNECT_TIMEOUT                  (0x02)
                /*!< wifi AP connection timeout event descriptor */
#define WIFI_EVENT_DESC_WPS_REGISTRATION_SUCCESS            (0x00)
                /*!< wifi wps registration success event descriptor */
#define WIFI_EVENT_DESC_WPS_REGISTRATION_FAILED             (0x01)
                /*!< wifi wps registration failed event descriptor */
#define WIFI_EVENT_DESC_WPS_MULTIPLE_PBC_SESSIONS_DETECTED  (0x02)
                /*!< wifi multiple PBC session detected event descriptor */
#define WIFI_EVENT_DESC_WPS_INVALID_PIN                     (0x03)
                /*!< wifi invalid pin event descriptor */
#define WIFI_EVENT_DESC_WPS_REGISTRATION_TIMEOUT            (0x04)
                /*!< wifi wps registration timeout event descriptor */


                /*!< wifi AP Station is associated */
#define WIFI_EVENT_DESC_AP_STA_ASSOCIATED                   (0x00)
                /*!< wifi AP Station is disassociated */
#define WIFI_EVENT_DESC_AP_STA_DISASSOCIATED                (0x01)

/*!< Common Defines */
#define WIFI_REGULATORY_DOMAIN_MAX_LENGTH   4
                 /*!< Regulatory domain max length */
#define WIFI_ACCESS_POINT_NAME_MAX_LENGTH   33
                 /*!< Access Point name max length */
#define WIFI_MAC_ADDR_MAX_LENGTH            6
                 /*!< MAC address max length */
#define WIFI_MAX_NUMBER_ENCRYPTIONS         3
                 /*!< Max number of Encryptions */

#define WIFI_UUID_MAX_LENGTH            16
                 /*!< Maximum length of Wifi device UUID name */
#define WIFI_WEP64_KEY_MAX_LENGTH       5
                 /*!< Maximum length of Wifi WEP64 Key  */
#define WIFI_WEP128_KEY_MAX_LENGTH      13
                 /*!< Maximum length of Wifi WEP128 Key */
#define WIFI_WPA_KEY_MAX_LENGTH         32
                 /*!< Maximum length of Wifi WPA binary Key */
#define WIFI_WPA_ASCII_KEY_MAX_LENGTH   64
                 /*!< Maximum length of Wifi WPA ASCII Key */
#define WIFI_WPS_MAX_DEVICE_PWD_LENGTH  8
                 /*!< The maximum device password length in bytes. */

                /*!< Maximum length of the RF4CE device address length */
#define MAX_RF4CE_DEVICE_ADDRESS_LENGTH   8

#define MAX_RF4CE_PROFILE_SUPPORTED 10

/*! \brief  enumerations for WIFI_GET_PARAM_TYPE. */
typedef enum
{
    WIFI_GET_PARAM_DEVICE_CAPABILITIES = 0,  /*!< Device capabilities */
    WIFI_GET_PARAM_NUMBER_OF_SCAN_RESULT,    /*!< Number of scan result */
    WIFI_GET_PARAM_SCAN_RESULT,              /*!< Scan result */
    WIFI_GET_PARAM_AP_INFO_WITH_MAC,         /*!< Access Point info with MAC */
    WIFI_GET_PARAM_WPS_CREDENTIALS,          /*!< WPS credentials type */
    WIFI_GET_PARAM_WPS_GENERATED_PASSWORD,   /*!< WPS generated password type */
    WIFI_GET_PARAM_CONNECTED_AP_SSID_AND_MAC, /*!< Connected Access Point info (SSID and MAC address) */
    WIFI_GET_PARAM_SCAN_RESULT_EX,            /*!< Scan result extended to accomodate primary channel */
    WIFI_GET_PARAM_AP_INFO_WITH_MAC_EX,        /*!< Access Point info with MAC extended to fetch primary channel */
    WIFI_GET_PARAM_CONNECTED_AP_SIGNAL_STRENGTH, /*!<Signal strength of the connected Access Point */
    WIFI_GET_PARAM_AP_BAND_INFO,
    WIFI_GET_PARAM_CONNECTED_AP_INFO_EX      /*!< Connected Access Point info all details (including frequency band) */
}WIFI_GET_PARAM_TYPE;

/*! \brief  enumerations for WIFI_SET_PARAM_TYPE. */
typedef enum
{
    WIFI_SET_PARAM_POWER_MODE = 0,                /*!< power mode set type */
    WIFI_SET_PARAM_INTERFACE_CONFIGURATION,       /*!< Interface configuration type */
    WIFI_SET_PARAM_INTERFACE_CONFIGURATION_EX,    /*!< Interface configuration type */
}WIFI_SET_PARAM_TYPE;

/*! \brief  enumerations for WIFI_OPERATION_TYPE. */
typedef enum
{
    WIFI_OPERATION_START_SCAN = 0,            /*!< start scan type*/
    WIFI_OPERATION_CANCEL_SCAN,               /*!< cancel scan type */
    WIFI_OPERATION_CONNECT,                   /*!< connect type */
    WIFI_OPERATION_DISCONNECT,                /*!< disconnect type */
    WIFI_OPERATION_START_WPS_REGISTRATION,    /*!< start wps registration type */
    WIFI_OPERATION_CANCEL_WPS_REGISTRATION,    /*!< cancel wps registration type */
    WIFI_OPERATION_CONFIGURE_ACCESS_POINT,    /* Configure local WIFI Access point*/
    WIFI_OPERATION_AP_STA_ASSOCIATED,         /* WIFI AP and STA associated */
    WIFI_OPERATION_AP_STA_DISASSOCIATED       /* WIFI AP and STA disassociated */
}WIFI_OPERATION_TYPE;


/*CQ 966971: Added ESATA bus type*/
typedef enum tag_pnp_bus_type
{
    BUS_TYPE_USB=0,         /*!< usb bus type */
    BUS_TYPE_SATA,          /*!< sata bus type */
    BUS_TYPE_ESATA,         /*!< Esata bus type */
    BUS_TYPE_RGMII,         /*!< RGMII bus type */
    BUS_TYPE_ANY = 0xFFFF   /*!< any bus type */
} PNP_BUS_TYPE;


typedef enum tag_pnp_usb_bus_speed
{
    USB_BUS_SPEED_LOW=0,    /*!< low speed */
    USB_BUS_SPEED_FULL,     /*!< full speed */
    USB_BUS_SPEED_HIGH,      /*!< high speed */
    USB_BUS_SPEED_SUPER      /*!< high speed */
} PNP_USB_BUS_SPEED;


typedef struct tag_storage_dev_info
{
    ULONG sector_count_high;    /*!< high sector count */
    ULONG sector_count_low;     /*!< low sector count */
    ULONG sector_size;          /*!< size of sector */
    ULONG power_state;          /*!< power state */
} STORAGE_DEV_INFO;


/*! \brief  enumerations for PnP(Plug and Play) sub device type. */
typedef enum tag_pnp_device_type_ex
{
    PNP_DEVICE_CDC,                 /*!< CDC class device */
    PNP_DEVICE_MASS,                /*!< mass storage device like pen drive, USB hard disk */
    PNP_DEVICE_WIFI,                /*!< Wi-fi device */
    PNP_DEVICE_HID,                 /*!< Human interface device like mouse,joystick */
    PNP_DEVICE_SOUND,               /*!< Sound device like usb mic */
    PNP_DEVICE_TUNER,               /*!< External tuner device*/
    PNP_DEVICE_BLUETOOTH,           /*!< Bluetooth dongle */
    PNP_DEVICE_CAM,                 /*!< USB CAM dongle */
    PNP_DEVICE_TYPE_ANY = 0xFFFF    /*!< dont care about sub device */
}PNP_DEVICE_TYPE_EX;


/*! \brief  enumerations for the Plug'N Play device action to be specified in event payload. */
typedef enum tag_pnp_device_action
{
    DEVICE_ATTACH,      /*!< PnP device attach event*/
    DEVICE_DETACH       /*!< PnP device detach event*/
}PNP_DEVICE_ACTION;

/*! \brief info for the structure tag_wifi_dev_caps */
typedef struct tag_wifi_dev_caps
{
    UBYTE   operating_modes;                        /*!< operating modes */
    USHORT  wps_config_methods;                     /*!< WPS configuration methods */
    ULONG   features;                               /*!< Features supported by WiFi device */
    UBYTE   uuid[WIFI_UUID_MAX_LENGTH];             /*!< UUID */
    ULONG   estimated_scan_time;                    /*!< Estimated scan time */
    ULONG   estimated_connect_time;                 /*!< Estimated connect time */
    UBYTE   mac_address[WIFI_MAC_ADDR_MAX_LENGTH];  /*!< mac address */
    UBYTE   frequencyBands;
}WIFI_DEVICE_CAPS;

/*! \brief info for the structure tag_wifi_ap */
typedef struct tag_wifi_ap
{
    UBYTE access_point_name[WIFI_ACCESS_POINT_NAME_MAX_LENGTH];  /*!< access point name */
    UBYTE mac_address[WIFI_MAC_ADDR_MAX_LENGTH];                 /*!< mac address */
}WIFI_AP;

/*! \brief info for the structure tag_wifi_wps_register_info */
typedef struct tag_wifi_wps_register_info
{
    UBYTE  uuid[WIFI_UUID_MAX_LENGTH];                     /*!< uuid */
    USHORT config_method;                                  /*!< configuration method */
    USHORT device_password_type;                           /*!< password type */
    UBYTE  device_password[WIFI_WPS_MAX_DEVICE_PWD_LENGTH];/*!< device password */
    UBYTE  device_password_length;                         /*!< device password length */
    ULONG  time_out_value;                                 /*!< timeout value */
}WIFI_WPS_REGISTER_INFO;

/*! \brief info for the structure tag_wifi_wps_registrar */
typedef struct tag_wifi_wps_registrar
{
    USHORT  wps_device_password_type;   /*!< wps device password type */
    USHORT  wps_config_method;          /*!< wps configuration method */
    UBYTE   is_uuid;                    /*!< is uuid based */
    UBYTE   uuid[WIFI_UUID_MAX_LENGTH]; /*!< uuid */
    UBYTE   rf_bands;                   /*!< rf bands */
}WIFI_WPS_REGISTRAR_INFO;

/*! \brief info for the structure tag_wifi_wps_info */
typedef struct tag_wifi_wps_info
{
    ULONG wps_state;                       /*!< state of the wps */
    UBYTE ap_locked_status;                /*!< access point locked status */
    UBYTE registrar_active_status;         /*!< registrar active status */
    WIFI_WPS_REGISTRAR_INFO wps_registrar; /*!< wps registrar info */
}WIFI_WPS_INFO;

/*! \brief info for the structure tag_wifi_encryption_info */
typedef struct tag_wifi_encryption_info
{
    UBYTE encryption;
    UBYTE group_ciphers;
    UBYTE pairwise_ciphers;
    UBYTE authentication_suite;
}WIFI_ENCRYPTION_INFO;

/*! \brief info for the structure tag_wifi_ap_info */
/* This structure will be deprecated and WIFI_AP_INFO_EX will be used. */
typedef struct tag_wifi_ap_info
{
    USHORT standards;                                              /*!< standards */
    UBYTE operating_mode;                                          /*!< operating modes */
    UBYTE rx_signal_strength;                                      /*!< rx signal strength */
    WIFI_ENCRYPTION_INFO encryptions[WIFI_MAX_NUMBER_ENCRYPTIONS]; /*!< enctryption info */
    UBYTE valid_wps_info;                                          /*!< valid wps info */
    WIFI_WPS_INFO wps_info;                                        /*!< wps info */
    UBYTE regulatory_domain[WIFI_REGULATORY_DOMAIN_MAX_LENGTH];    /*!< regulatory domain */
}WIFI_AP_INFO;

/*! \brief info for the structure tag_wifi_ap_info_ex (tag_wifi_ap_info plus primary channel) */
/* CQ1460585: primary channel to be added to WIFI_AP_INFO. So, added new _EX structure. */
typedef struct tag_wifi_ap_info_ex
{
    WIFI_ENCRYPTION_INFO encryptions[WIFI_MAX_NUMBER_ENCRYPTIONS]; /*!< enctryption info */
    WIFI_WPS_INFO wps_info;                                        /*!< wps info */
    ULONG primary_channel;                                         /*!< primary channel */
    USHORT standards;                                              /*!< standards */
    UBYTE regulatory_domain[WIFI_REGULATORY_DOMAIN_MAX_LENGTH];    /*!< regulatory domain */
    UBYTE operating_mode;                                          /*!< operating modes */
    UBYTE rx_signal_strength;                                      /*!< rx signal strength */
    UBYTE valid_wps_info;                                          /*!< valid wps info */
    UBYTE frequency_band;                                          /*!< 2.4Ghz, 5Ghz */
}WIFI_AP_INFO_EX;

/*! \brief info for the structure tag_wifi_ap_scan_info */
typedef struct tag_wifi_ap_scan_info
{
    WIFI_AP ap;               /*!< access point */
    WIFI_AP_INFO ap_info;     /*!< access point info */
}WIFI_AP_SCAN_INFO;

/*! \brief CQ1460585: info for the structure tag_wifi_ap_scan_info_ex (tag_wifi_ap_scan_info plus primary channel) */
typedef struct tag_wifi_ap_scan_info_ex
{
    WIFI_AP ap;               /*!< access point */
    WIFI_AP_INFO_EX ap_info_ex;     /*!< extended access point info */
}WIFI_AP_SCAN_INFO_EX;

/*! \brief info for the structure tag_wifi_scan_info */
typedef struct tag_wifi_scan_info
{
    ULONG start_index;                      /*!< start index */
    ULONG num_scan_results;                 /*!< number of scan results */
    WIFI_AP_SCAN_INFO *scan_informations;   /*!< scan informations*/
}WIFI_SCAN_INFO;

/*! \brief CQ1460585: info for the structure tag_wifi_scan_info_ex (tag_wifi_scan_info plus primary channel) */
typedef struct tag_wifi_scan_info_ex
{
    ULONG start_index;            /*!< start index */
    ULONG num_scan_results;       /*!< number of scan results */
    WIFI_AP_SCAN_INFO_EX *scan_informations_ex; /*!< extended scan informations*/
}WIFI_SCAN_INFO_EX;

/*! \brief info for the structure tag_wifi_interface_config */
typedef struct  tag_wifi_interface_config
{
    UBYTE operating_mode;                                       /*!< operating mode */
    UBYTE regulatory_domain[WIFI_REGULATORY_DOMAIN_MAX_LENGTH]; /*!< regulatory domain */
}WIFI_INTERFACE_CONFIG;

/*! \brief info for the structure tag_wifi_interface_config */
typedef struct  tag_wifi_interface_config_ex
{
    UBYTE operating_mode;                                       /* operating mode */
    UBYTE regulatory_domain[WIFI_REGULATORY_DOMAIN_MAX_LENGTH]; /* regulatory domain */
    UBYTE roaming_state;                                         /* Mesh Roaming */
}WIFI_INTERFACE_CONFIG_EX;

/*! \brief info for the structure tag_wifi_wep64 */
typedef struct tag_wifi_wep64
{
    UBYTE auth_alg;                       /*!< authentication algorithm */
    UBYTE key[WIFI_WEP64_KEY_MAX_LENGTH]; /*!< key */
}WIFI_WEP64;

/*! \brief info for the structure tag_wifi_wep128 */
typedef struct tag_wifi_wep128
{
    UBYTE auth_alg;                         /*!< authentication algorithm */
    UBYTE key[WIFI_WEP128_KEY_MAX_LENGTH];  /*!< key */
}WIFI_WEP128;

/*! \brief info for the structure tag_wifi_wpa_passphrase */
typedef struct tag_wifi_wpa_passphrase
{
    UBYTE length;                                     /*!< length */
    UBYTE pass_phrase[WIFI_WPA_ASCII_KEY_MAX_LENGTH]; /*!< pass phrase */
}WIFI_WPA_PASSPHRASE;

/*! \brief info for the structure tag_wifi_wpa */
typedef struct tag_wifi_wpa
{
    UBYTE is_ascii;                                          /*!< ASCII */
    union
    {
        UBYTE pre_shared_key[WIFI_WPA_KEY_MAX_LENGTH]; /*!< pre shared key */
        WIFI_WPA_PASSPHRASE pass_phrase;                     /*!< pass phrase */
    }wpa_select;
}WIFI_WPA;

/*! \brief info for the structure tag_wifi_ap_connect */
typedef struct tag_wifi_ap_connect_details
{
    UBYTE encryption_type;          /*!< encryption type */
    union
    {
        WIFI_WEP64  wifi_wep64;     /*!< wifi wep 64 type */
        WIFI_WEP128 wifi_wep128;    /*!< wifi wep 128 type */
        WIFI_WPA    wifi_wpa;       /*!< wifi wpa type */
    }encryption;
}WIFI_AP_CONNECT_DETAILS;

/*! \brief info for the structure tag_wifi_ap_credentials */
typedef struct tag_wifi_ap_credentials
{
    WIFI_AP ap;                             /*!< access point */
    WIFI_AP_CONNECT_DETAILS ap_connect;     /*!< AP connect info */
}WIFI_AP_CREDENTIALS;

/*! \brief info for the structure tag_wifi_get_ap_info */
typedef struct tag_wifi_get_ap_info
{
    UBYTE mac_addr[WIFI_MAC_ADDR_MAX_LENGTH];   /*!< mac address */
    WIFI_AP_INFO ap_info;                       /*!< access point info */
}WIFI_GET_AP_INFO;

/*! \brief CQ1460585: info for the structure tag_wifi_get_ap_info _ex (tag_wifi_get_ap_info plus primary channel)*/
typedef struct tag_wifi_get_ap_info_ex
{
    UBYTE mac_addr[WIFI_MAC_ADDR_MAX_LENGTH];            /*!< mac address */
    WIFI_AP_INFO_EX ap_info_ex;       /*!< extended access point info */
}WIFI_GET_AP_INFO_EX;

/*! \brief info for the structure tag_wifi_connection_info */
typedef struct tag_wifi_connection_info
{
    WIFI_AP         wifi_ap;                    /*!< access point */
    WIFI_AP_CONNECT_DETAILS encryption_info;    /*!< enctryption info */
    ULONG           time_out_value;             /*!< time out value for connect */
}WIFI_CONNECTION_INFO;

/*! \brief info for the structure tag_wifi_scan_req_info */
typedef struct tag_wifi_scan_req_info
{
    ULONG  time_out_value;   /*!< scan time out value */
}WIFI_SCAN_REQ_INFO;

typedef struct tag_wifi_get_ap_band_info
{
    UBYTE mac_addr[WIFI_MAC_ADDR_MAX_LENGTH];   /*!< mac address */
    UBYTE band_info;                            /*!< access point band info assign 0 for 2.4Ghz and 1 for 5Ghz */
}WIFI_GET_AP_BAND_INFO;

/*! \brief info for the structure tag_wifi_connection_info_ex */
typedef struct tag_wifi_connection_info_ex
{
    WIFI_AP         ap;           /* access point */
    WIFI_AP_INFO_EX ap_info_ex;
}WIFI_CONNECTION_INFO_EX;

/*! \brief info for the structure tag_wifi_get_param */
typedef union tag_wifi_get_param
{
    WIFI_DEVICE_CAPS        *wifi_capabilities;   /*!< wifi device capabilities */
    ULONG                   *num_scan_entries;    /*!< number of scan entries */
    WIFI_SCAN_INFO          *scan_info;           /*!< scan info */
    WIFI_GET_AP_INFO        *ap_information;      /*!< ap info */
    WIFI_AP_CREDENTIALS     *credentials;         /*!< credentials info */
    UBYTE                   *device_pwd;          /*!< device password */
    WIFI_AP                 *connected_ap;        /*!< connected access point */
    WIFI_SCAN_INFO_EX       *scan_info_ex;        /*!< scan info extended to fetch primary channel */
    WIFI_GET_AP_INFO_EX     *ap_information_ex;   /*!< ap info extended to fetch primary channel */
    UBYTE                   *signal_strength;     /*!< signal strength of the comnnected AP */
    WIFI_GET_AP_BAND_INFO   *ap_band_info;        /*!< Operating Band info of the AP i.e. 2.4/5Ghz */
    WIFI_CONNECTION_INFO_EX *connected_ap_ex;
}WIFI_GET_PARAM;

/*! \brief info for the structure tag_wifi_set_param */
typedef union tag_wifi_set_param
{
    UBYTE                    *power_state;      /* power state */
    WIFI_INTERFACE_CONFIG    *interface_config; /* interface configuration */
    WIFI_INTERFACE_CONFIG_EX *interface_config_ex; /* interface config with Mesh roaming*/
}WIFI_SET_PARAM;

/* Max SSID Length definitions. */
#define WIFI_MAX_SSID_LENGTH    (33U)
#define WIFI_MAX_NUM_WEP_KEYS  (4U)
#define WIFI_AP_DEVICE_NAME_LENGTH    (32U)

typedef UBYTE WIFI_SSID[WIFI_MAX_SSID_LENGTH];
typedef UBYTE WIFI_WEP64_KEY[WIFI_WEP64_KEY_MAX_LENGTH];
typedef UBYTE WIFI_WEP128_KEY[WIFI_WEP128_KEY_MAX_LENGTH];
typedef UBYTE WIFI_WPA_KEY[WIFI_WPA_KEY_MAX_LENGTH];
typedef UBYTE WIFI_WPAASCII_KEY[WIFI_WPA_ASCII_KEY_MAX_LENGTH];
typedef UBYTE WIFI_UUID[WIFI_UUID_MAX_LENGTH];
typedef UBYTE WIFI_DEVICE_PWD[WIFI_WPS_MAX_DEVICE_PWD_LENGTH];

typedef struct _WifiEncryption
{
    UBYTE  encryptionType;
    UBYTE  groupCiphers;
    UBYTE  pairwiseCiphers;
    UBYTE  authenticationSuite;
} WifiEncryption;

typedef struct _WiFiWPAPassphrase
{
    UBYTE           length;
    WIFI_WPAASCII_KEY  key;
} WiFiWPAPassphrase;

typedef struct _WifiConnect
{
    UBYTE  encryptionType;
    union
    {
        struct
        {
            UBYTE        authAlg;
            UBYTE        defaultKeyIndex;
            WIFI_WEP64_KEY  key[WIFI_MAX_NUM_WEP_KEYS];
        } WEP64;
        struct
        {
            UBYTE         authAlg;
            UBYTE         defaultKeyIndex;
            WIFI_WEP128_KEY  key[WIFI_MAX_NUM_WEP_KEYS];
        } WEP128;
        struct
        {
            UBYTE  isAscii;
            union
            {
                WIFI_WPA_KEY         PSK;
                WiFiWPAPassphrase  passphrase;
            } u;
        } WPA;
    } u;
} WifiConnect;


typedef struct _WifiAPWPSConfig
{
    ULONG        wpsConfigMethods;
    USHORT        wpsState;
    UBYTE         isAPLocked;
    WIFI_UUID       UUID;
    UBYTE         deviceName[WIFI_AP_DEVICE_NAME_LENGTH];
    WIFI_DEVICE_PWD  apPin;
    UBYTE         apPinLength;
} WifiAPWPSConfig;

typedef struct tag_wifi_ap_config_params
{
    USHORT            apStandard;
    WIFI_SSID        apSSID;
    ULONG             apChannel;
    UBYTE             apBroadcastSSID;
    WifiEncryption   apEncryption;
    WifiConnect      apConnectionKey;
    WifiAPWPSConfig  apWPSConfig;
}WIFI_AP_CONFIG_PARAMS;

typedef enum _WIFI_ACCESS_POINT_OPERATING_STATUS{
    WIFI_ACCESS_POINT_DISABLE,
    WIFI_ACCESS_POINT_ENABLE
}WIFI_ACCESS_POINT_OPERATING_STATUS;

typedef struct _ENG_WIFI_AP_CONFIG_PARAMS
{
    WIFI_SSID ap_ssid;
    WIFI_WPAASCII_KEY key;
    UBYTE frequency_band;
    ULONG ap_channel;
} ENG_WIFI_AP_CONFIG_PARAMS;

/************************/
/*! \brief info for the structure tag_wifi_operation_param */
typedef union tag_wifi_operation_param
{
    WIFI_SCAN_REQ_INFO      *scan_request_info;  /*!< scan request info */
    WIFI_CONNECTION_INFO    *connection_info;    /*!< connection info */
    WIFI_WPS_REGISTER_INFO  *register_info;      /*!< register info */
    WIFI_AP_CONFIG_PARAMS *ap_config_params;
}WIFI_OPERATION_PARAM;

/* Event payloads */
/* For EV_PNP_DEVICE_ATTACH & EV_PNP_DEVICE_DETACH event, payload is captured in apidev.h (no change) */
/* For other events PL_WIFI_EVENTS will be used as payload */
typedef struct tag_pl_wifi_events
{
    UBYTE device_number;        /*!< device number */
    UBYTE event_description;    /*!< event description. Any of Wifi event_description constant value */
    UBYTE reserved[2];          /*!< reserved for future use*/
}PL_WIFI_EVENTS;

/*! \brief info for the structure tag_wifi_dev_info */
typedef struct tag_wifi_dev_info
{
    WIFI_DEVICE_CAPS wifi_capabilities; /*!< WiFi device capabilities*/
}WIFI_DEV_INFO;

typedef enum tag_pnp_tuner_mode
{
    TUNER_MODE_NONE         =0x00,
    TUNER_MODE_SAT_DVB_S    =0x01,
    TUNER_MODE_SAT_DVB_S2   =0x02,
    TUNER_MODE_TERR_DVB_T   =0x04,
    TUNER_MODE_TERR_DVB_T2  =0x08,
    TUNER_MODE_TERR_DVB_ATSC =0x10
}PNP_TUNER_MODE;


typedef struct tag_usb_tuner_dev_info
{
  DEVICE_NO usb_tuner_no;
  FRONTEND_TYPE usb_tuner_type;
  PNP_TUNER_MODE usb_tuner_mode;
  UBYTE whitelisted;
}USB_TUNER_DEV_INFO;

/*! \brief  structure for the HID device information. */
typedef struct tag_usb_hid_dev_info
{
    ULONG device_class;                                 /*!< Device class - HID*/
    ULONG protocol;                                     /*!< Device protocol - MOUSE/KEYBOARD */
    UBYTE device_name[MAX_LENGTH_DEVICE_NAME];          /*!< HID Device name */
}USB_HID_DEV_INFO;


/*! \brief  structure for the USB device information. */
typedef struct tag_usb_device_info_ex
{
    ULONG vendor_id;                                    /*!< usb vender id */
    ULONG product_id;                                   /*!< usb product id */
    ULONG device_class;                                 /*!< usb device class */
    ULONG sub_class;                                    /*!< usb sub class */
    ULONG protocol;                                     /*!< usb protocol */
    UBYTE vendor_name[MAX_LENGTH_USB_VENDOR_NAME];      /*!< usb vender name */
    UBYTE serial_number[MAX_LENGTH_USB_SERIAL_NUMBER];  /*!< This serial number may not be unique as its length is limited to 256 by USB helper. If it is more than 256, USB helper truncates it */
    UBYTE device_name[MAX_LENGTH_DEVICE_NAME];          /*!< this is used by XTV for the read/write operations on disk, if it is mass storage device */
    UBYTE product_name[MAX_USB_STR_LENGTH];             /*!< name of product */
    UBYTE sysfs_path[MAX_USB_STR_LENGTH];
    UBYTE usb_port[MAX_USB_STR_LENGTH];
    PNP_USB_BUS_SPEED bus_speed;                        /*!< usb bus speed */
    union
    {
        STORAGE_DEV_INFO storage;                       /*!< storage device information structure */
        WIFI_DEV_INFO    wifi;
        USB_TUNER_DEV_INFO   tuner_info;
    } device_class_info;
} USB_DEVICE_INFO_EX;


/* START Not used - Added only for backward compatablity */
/*! \brief  enumerations for PnP(Plug and Play)device type. */
typedef enum tagPnPDevType
{
    USB,                           /*!< USB device*/
    UNKNOWN_DEVICE        = 0xFFFF /*!< UNKNOWN device*/
}PNP_DEVICE_TYPE;

/*! \brief  enumerations for PnP(Plug and Play) sub device type. */
typedef enum tagPnPSubDevType
{
    CDC,                            /*!< CDC class device.*/
    MASS,                           /*!< mass storage device like pen drive, USB hard disk…*/
    WIFI,                           /*!< Wifi device*/
    HID,                            /*!< Human interface device like mouse,joystick*/
    SUB_DEVICE_ANY        = 0xFFFF  /*!< dont care abt sub device*/
}PNP_SUB_DEVICE_TYPE;

/*! \brief  structure for the USB device information. */
typedef struct tagUSBDeviceInfo
{
    ULONG     vendorId;                                        /*!< USB Vendor ID*/
    ULONG     productId;                                       /*!< USB product ID*/
    ULONG     deviceClass;                                     /*!< USB device class*/
    ULONG     subClass;                                        /*!< USB Subclass*/
    ULONG     protocol;                                        /*!< USB protocol*/
    UBYTE     vendor_name[MAX_LENGTH_USB_VENDOR_NAME];         /*!< USB vendor name*/
    UBYTE     serialNumber[MAX_LENGTH_USB_SERIAL_NUMBER];      /*!< this serial no. may not be unique as it's length is limited to 256 by USB helper. If it is more than 256, USB helper truncates it */
    UBYTE     device_name[MAX_LENGTH_USB_DEVICE_NAME];         /*!< this is used by XTV for the read/write operations on disk, if it is mass storage device */
} USB_DEVICE_INFO;

/*CQ 966971: Hot plugin support for  ESATA device*/
/*! \brief  structure for the ESATA device information. */
typedef struct tag_esata_device_info_ex
{
  UBYTE model_number[MAX_LENGTH_ESATA_MODEL_ID];
  UBYTE firmware_revision_number[MAX_LENGTH_FIRMWARE_REVISION_NUMBER]; /*!< will be null terminated string.*/
  UBYTE serial_number[MAX_LENGTH_ESATA_SERIAL_NUMBER];
  UBYTE device_name[MAX_LENGTH_ESATA_DEVICE_NAME];
  ULONG device_name_length;
  ULONG features; /*!< If removable device like eSATA, then DEVICE_IS_REMOVABLE would be set */
  UBYTE sysfs_path[MAX_ESATA_STR_LENGTH];
  UBYTE esata_port[MAX_ESATA_STR_LENGTH];
  UBYTE manufacturer[MAX_LENGTH_ESATA_MANUFACTURER_ID];
  union
  {
      STORAGE_DEV_INFO storage;                       /*!< storage device information structure */
  } device_class_info;
} ESATA_DEVICE_INFO_EX;

/*! \brief  structure for the RGMII device information. */
typedef struct tag_rgmii_device_info
{
    UBYTE device_name[MAX_LENGTH_RGMII_DEVICE_NAME];    /*!< Device Name */
    union
    {
        WIFI_DEV_INFO    wifi;  /*!< wifi device info */
    } device_class_info;
}RGMII_DEVICE_INFO;


/*! \brief  structure for the Plug'N Play device information. */
typedef struct tagPNPDeviceInfo
{
    PNP_DEVICE_TYPE dev_type;                                   /*!< PnP device type*/
    PNP_SUB_DEVICE_TYPE sub_dev_type;                           /*!< PnP sub device type*/
    UBYTE device_no;                                            /*!< PnP device numbers*/
    union
    {
        USB_DEVICE_INFO usb_device_info;                          /*!< USB device Information structure*/
    }dev_info;

}PNP_DEVICE_INFO;

/*! \brief  structure for the payload of the Plug'N Play device events. */
typedef struct tagPnPDeviceStatus
{
    PNP_DEVICE_TYPE dev_type;                                  /*!< PnP device type*/
    PNP_SUB_DEVICE_TYPE sub_dev_type;                          /*!< PnP sub device type*/
    PNP_DEVICE_ACTION action;                                  /*!< PnP device action*/
    UBYTE device_no;                                           /*!< PnP device number*/
    UBYTE reserved[3];                                         /*!<reserved for future use*/
}PL_PNP_DEVICE_STATUS;
/* END- Not used - Added only backward compatablity */


/*! \brief  structure for the Plug'N Play device information. */
typedef struct tag_pnp_device_info_ex
{
    PNP_BUS_TYPE bus_type;                  /*!< type of bus */
    PNP_DEVICE_TYPE_EX device_type;         /*!< pnp device type */
    UBYTE device_no;                        /*!< PnP device number*/
    union
    {
        USB_DEVICE_INFO_EX usb_device_info;   /*!< USB device Information structure */
        ESATA_DEVICE_INFO_EX esata_device_info; /*!< SATA/ESATA device Information structure */
        RGMII_DEVICE_INFO rgmii_device_info; /*!< RGMII device Information structure */
    } device_info;
} PNP_DEVICE_INFO_EX;

/*! \brief  structure for the Plug'N Play device partition file system type. */
typedef enum tagPNPPartitionType
{
    PNP_PARTITION_TYPE_NONE,                        /*!< File Sytem type is not supported */
    PNP_PARTITION_TYPE_XTV,                         /*!< Either formatted decided by user or pre-formatted to XTV */
    PNP_PARTITION_TYPE_EXT2,                        /*!< User Decides to use as Media Playback device and Device is of EXT2 type */
    PNP_PARTITION_TYPE_EXT3,                        /*!< User Decides to use as Media Playback device and Device is of EXT3 type */
    PNP_PARTITION_TYPE_FAT16,                       /*!< User Decides to use as Media Playback device and Device is of FAT16 type */
    PNP_PARTITION_TYPE_FAT32                        /*!< User Decides to use as Media Playback device and Device is of FAT32 type */
}PNP_PARTITION_TYPE;


/*! \brief  structure for the Plug'N Play device usage type. */
typedef enum tagPNPDeviceUsageType
{
    PNP_DEVICE_USAGE_TYPE_NONE,                        /*!< Device Type Usage not supported */
    PNP_DEVICE_USAGE_TYPE_PVR,                         /*!< Device Type Usage for PVR functionality */
    PNP_DEVICE_USAGE_TYPE_MEDIA_PLAYBACK              /*!< Device Type Usage for Media Playback */
}PNP_DEVICE_USAGE_TYPE;

/*! \brief  structure for the payload of the Plug'N Play device events. */
typedef struct tag_pl_pnp_device_status_ex
{
    PNP_BUS_TYPE bus_type;              /*!< type of bus */
    PNP_DEVICE_TYPE_EX device_type;     /*!< pnp device type */
    PNP_DEVICE_ACTION action;           /*!< device action */
    UBYTE device_no;                    /*!< pnp device number */
    union
    {
      USB_TUNER_DEV_INFO usb_tuner;
      USB_HID_DEV_INFO usb_hid;
    }device_info;
} PL_PNP_DEVICE_STATUS_EX;


typedef enum _mstg_test_type
{
    SEQ_READ_THROUGHPUT,
    SEQ_WRITE_THROUGHPUT,
    SEQ_RDWR_THROUGHPUT
} MSTG_TEST_TYPE;

typedef enum _mstg_error_code
{
    WARN_ERROR_OK,          /*!< All tries successful */
    WARN_READ_FAILURE,      /*!< Read failure at least once but successful at least once */
    WARN_WRITE_FAILURE,     /*!< Write failure at least once but successful at least once */
    WARN_RDWR_FAILURE,      /*!< Read and Write failure at least once */
    ERROR_READ_FAILURE,     /*!< Read failed on all attempts */
    ERROR_WRITE_FAILURE,    /*!< Write failed on all attempts */
    ERROR_NO_DEVICE         /*!< When no device is available */
} MSTG_ERROR_CODE;


typedef struct _mstg_rdwr_test_result       /*!< Throughput values */
{
    ULONG read_throughput;              /*!< Not applicable for SEQ_WRITE_THROUGHPUT */
    ULONG write_throughput;             /*!< Not applicable for SEQ_READ_THROUGHPUT */
    ULONG reserved[2];                  /*!< Reserved for future use */
} MSTG_RDWR_TEST_RESULT;

typedef struct _pl_mstg_test_result
{
    UBYTE request_id;               /*!< Unique request ID generated by core*/
    MSTG_TEST_TYPE test_type;       /*!< Type of test */
    MSTG_ERROR_CODE error_code;     /*!< Error involved during testing, if any */
    MSTG_RDWR_TEST_RESULT rdwr_test_result;
} PL_MSTG_TEST_RESULT;



typedef struct _rf4ce_device
{
    USHORT device_handle;           /*!< Unique request ID generated by core*/
    UBYTE address[MAX_RF4CE_DEVICE_ADDRESS_LENGTH];
} RF4CE_DEVICE;

typedef struct _rf4ce_device_diag_info
{
    UBYTE   address[MAX_RF4CE_DEVICE_ADDRESS_LENGTH];
    USHORT  profileIds[MAX_RF4CE_PROFILE_SUPPORTED];
    USHORT  numSupportedProfiles;
    USHORT  sourceNetworkAddress;
    USHORT  destinationNetworkAddress;
	UBYTE   link_quality;
} RF4CE_DEVICE_DIAG_INFO;

typedef struct _rf4ce_control_agility
{
    UBYTE  agilityThreshold;
    UBYTE  transmitFailures;
    UBYTE  currentChan;
    UBYTE  bkChan1;
    UBYTE  transmitFailureBkChan1;
    UBYTE  bkChan2;
    UBYTE  transmitFailureBkChan2;
}RF4CE_CONTROL_AGILITY;

typedef struct _rf4ce_control_network_info
{
    UBYTE           address[MAX_RF4CE_DEVICE_ADDRESS_LENGTH];
    USHORT          shortAddress;
    USHORT          panID;
} RF4CE_CONTROL_NETWORK_INFO;


typedef struct _pl_usb_cam_even_post_to_app
{
    USHORT device_type;
    BOOLEAN isCAM_detected;
}PL_USB_CAM_EVENT_POST_TO_APP;


/*! \ingroup apidev_functions
 * @{
 */

/****************************************************************************
 *
 *  Function Name : APIGenerateIRMouseCommand
 *
 ******************************************************************************/
/*!
 *  \brief                Passes IR Mouse commands to the drivers
 *
 *  \param[in]      device_code             type of remote device to control
 *  \param[in]      manufacturer_code       manufacturer device identifier
 *  \param[in]    command               the command to send to the device
 *
 *  \return           STATUS
 *              OK, ERROR, ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *
 ******************************************************************************/
STATUS APIGenerateIRMouseCommand(IR_DEVICE_TYPE device_code, USHORT manufacturer_code, IR_COMMAND command);

/****************************************************************************
 *
 *  Function Name : APIGetPnPDeviceInfo
 *
 ******************************************************************************/
/*!
 *  \brief           This API is to be called to get the information of the
 *                  plug and play device connected to the Set top box.
 *
 *  \param[in/out]  pnp_dev_info            pointer to device information structure
 *  \param[in/out]  num_of_device           number of devices
 *
 *  \return           ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APIGetPnPDeviceInfo (PNP_DEVICE_INFO *pnp_dev_info,USHORT *num_of_device);

/****************************************************************************
 *
 *  Function Name : APIGetPnPDeviceInfoList
 *
 ******************************************************************************/
/*!
 *  \brief           This API is to be called to get the information of the
 *                  plug and play device connected to the Set top box.
 *
 *  \param[out]  pnp_dev_info           pointer to device information structure
 *  \param[in/out]  num_of_device           number of devices
 *  \param[in]  bus_type            type of bus
 *  \param[in]  device_type         type of device
 *
 *  \return         OK, ERROR, ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APIGetPnPDeviceInfoList (PNP_DEVICE_INFO_EX *pnp_dev_info, USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type);

/******************************************************************************
 * Function: APITestMassStorageDevice
 ******************************************************************************/
 /*!
 *
 * \brief      This function is to request the throughput of the connected device.
 *
 *
 * \param[in]  device_no : Instances of the device
 * \param[in]  test_type : MSTG_TEST_TYPE
 * \param[out] *request_id
 *
 * \return
 *             OK - successful call
 *             NOT_OK - Failure case
 *             ILLEGAL_FEATURE - Invalid Parameters
 *
 *
 *
 *
 ******************************************************************************/
 STATUS APITestMassStorageDevice (UBYTE device_no, MSTG_TEST_TYPE test_type, UBYTE *request_id);

/********************************************************************************************************
 *  Function Name : APIWifiGetParam
 ********************************************************************************************************/
/*!
 * \brief     This API is used to get the Wifi info.
 *            This API is used to Get the device capabilities, Get scan result numbers, Get scan results,
 *            Get AP info, Get WPS Credentials and Generated WPS device PWD
 *            This is a synchronous API
 *
 * \param[in] - UBYTE               device_number
 * \param[in] - WIFI_GET_PARAM_TYPE get_param_type
 * \param[in/out] - WIFI_GET_PARAM *get_param
 * \return     #OK                - Parameter retrieval is successful
 *             #ILLEGAL_PARAMETER - If the given parameters are erroneous.
 *             #ERROR             - When retrieving the params it fails for some reason
 *
 ********************************************************************************************************/
STATUS APIWifiGetParam(UBYTE device_number, WIFI_GET_PARAM_TYPE get_param_type, WIFI_GET_PARAM *get_param);

/************************************************************************************
 *  Function Name : APIWifiSetParam
 ************************************************************************************/
/*!
 * \brief     This API is used to Set the Wifi info.
 *            This API is used to set Wifi Power Mode and to configure the interface.
 *            This is a synchronous API
 * \param[in]  - UBYTE               device_number.
 * \param[in]  - WIFI_SET_PARAM_TYPE set_param_type
 * \param[in]  - WIFI_SET_PARAM *set_param
 * \param[out] - none
 * \return     #OK                - Parameter configuration is successful
 *             #ILLEGAL_PARAMETER - If the given parameters are erroneous.
 *             #ERROR             - When configuring the params it fails for some reason
 *
 ************************************************************************************/
STATUS APIWifiSetParam(UBYTE device_number, WIFI_SET_PARAM_TYPE set_param_type, WIFI_SET_PARAM *set_param);

/********************************************************************************************************
 *  Function Name : APIWifiPerformOperation
 ********************************************************************************************************/
/*!
 * \brief     This API is used to Perform different operations. This API is used to Perform start scanning,
 *            abort scanning, connect to AP, disconnect to AP,initiate WPS registration and cancel WPS registration.
 *            CANCEL_SCAN, DISCONNECT and CANCEL_WPS_REGISTRATION are synchronous operations
 *            START_SCAN, CONNECT and START_WPS_REGISTRATION are asynchronous operations
 *            START_SCAN operation give EV_WIFI_DEVICE_SCAN_STATUS with status of SCAN_COMPLETED or SCAN_TIMEOUT
 *            CONNECT operation give EV_WIFI_AP_CONNECTION_STATUS with status of
 *            CONNECT_ESTABLISHED or CONNECT_DROPPED or CONNECT_TIMEOUT
 *            START_WPS_REGISTRATION operation give EV_WIFI_WPS_REGISTRATION_STATUS with status of
 *            REGISTRATION_SUCCESS or REGISTRATION_FAILED or PBC_SESSIONS_DETECTED or INVALID_PIN or REGISTRATION_TIMEOUT
 *
 * \param[in]  - UBYTE .............. device_number
 * \param[in]  - WIFI_OPERATION_TYPE  operation_type
 * \param[in]  - WIFI_OPERATION_PARAM *operation_param
 * \param[out] - none
 * \return     #OK                - Initiation of operation is successful
 *             #ILLEGAL_PARAMETER - If the given parameters are erroneous.
 *             #ERROR             - When initiating the operation it fails for some reason
 *
 *******************************************************************************************************/
STATUS APIWifiPerformOperation(UBYTE device_number, WIFI_OPERATION_TYPE operation_type, WIFI_OPERATION_PARAM *operation_param);

/****************************************************************************
 *
 *  Function Name : APIPnPSetDeviceUsage
 *
 ******************************************************************************/
/*!
 *  \brief         This API is used to set the device usage
 *                 1. PNP_DEVICE_USAGE_TYPE_PVR:
 *                      CORE notifies XTV that the device is connected which was deferred
 *                 2. PNP_DEVICE_USAGE_TYPEE_MEDIA_PLAYBACK:
 *                          Device is mounted for media playback usage
 *
 *  \param[in]      pnp_device_usage_type - Usage of device connected
 *  \param[in]      device_number - device
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIPnPSetDeviceUsage(PNP_DEVICE_USAGE_TYPE pnp_device_usage_type, UBYTE device_number);

/****************************************************************************
 *
 *  Function Name : APIPnPGetDevicePartitionType
 *
 ******************************************************************************/
/*!
 *  \brief         This API is used to retrieve the device partition type
 *
 *
 *  \param[in]      UBYTE .............. device_number
 *  \param[out]     PNP_PARTITION_TYPE ..type og partition for the mentiond device number
 *
 *  \return        PNP_PARTITION_TYPE :
 *                 PNP_PARTITION_TYPE_XTV, PNP_PARTITION_TYPE_NON_XTV,
 *                 USER_DECISION_PENDING
 *
 ******************************************************************************/

STATUS APIPnPGetDevicePartitionType( UBYTE device_number ,PNP_PARTITION_TYPE *partition_type);


/****************************************************************************
 *
 *  Function Name : APIPnPUnmountDevice
 *
 ******************************************************************************/
/*!
 *  \brief         This API is used to unmount the mediaplayback device
 *
 *  \param[in]      device_number - device number which has to be unmounted
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIPnPUnmountDevice(UBYTE device_number);

/********************************************************************************************************
 *  Function Name : APIRf4cePerformScan
 ********************************************************************************************************/
/*!
 * \brief     This API is used to start scanning for initiating the pairing process with a new RF Remote device.
 *              Application can specify the scan duration as well as the profile for which scan should happen. If 0 is
 *              passed as profile id scanning for remote controls of all profiles will be initiated. Other
 *              possible profile values are RF4CE_PROFILE_ZRC,RF4CE_PROFILE_HID,RF4CE_PROFILE_GENERIC_RW
 *              and RF4CE_PROFILE_MSO.
 *
 * \param[in]   profile_id   - RF4CE Profile for which device scan is to be initiated
 * \param[in]   scan_timeout - Duration for which Scan for RF Device will be active
 *
 *  \return        STATUS
 *                 OK, ERROR, FEATURE_NOT_SUPPORTED
 *
 *******************************************************************************************************/
STATUS APIRf4cePerformScan(USHORT profile_type, USHORT scan_timeout);

/********************************************************************************************************
 *  Function Name : APIRf4ceGetActiveHandle
 ********************************************************************************************************/
/*!
 * \brief     This API is used to obtain the Handle of the RF device which the user is currently using.
 *            Application can specify the profile id of the device for which it is requesting the handle.
 *
 * \param[in]   profile_id      - RF4CE Profile to which the remote belongs
 * \param[out]  rfRemote_handle - pointer to Device handle for Active Remote
 *
 *  \return        STATUS
 *                 OK, ERROR, FEATURE_NOT_SUPPORTED
 *
 *******************************************************************************************************/
STATUS APIRf4ceGetActiveHandle (USHORT profile_id, USHORT* rfRemote_handle);

/********************************************************************************************************
 *  Function Name : APIRf4ceSetPairingStatus
 ********************************************************************************************************/
/*!
 * \brief     This API is used to set the Pairing Status of an RF4CE MSO Device provided after EPG
               Validation.
 *
 * \param[in]  rfRemote_handle  - Device handle for Active Remote whose Pairing status is determined.
 * \param[in]  pairing_status -  Status of pairing (Success,Abort,Full Abort,Failure)
 *
 *  \return        STATUS
 *                 OK, ERROR, FEATURE_NOT_SUPPORTED
 *
 *******************************************************************************************************/

STATUS APIRf4ceSetPairingStatus(USHORT rfRemote_handle,UBYTE pairing_status);

/********************************************************************************************************
 *  Function Name : APIRf4ceGetBatteryLevel
 ********************************************************************************************************/
/*!
 * \brief     This API is used to get the battery level in percentage of the RF device for the handle specified.
 *
 *
 * \param[in]    rfRemote_handle - Device handle of the device whose battery level is requested.
 * \param[out]   battery_level   - Pointer to the Battery level in percentage.
 *
 *  \return        STATUS
 *                 OK, ERROR, FEATURE_NOT_SUPPORTED
 *
 *******************************************************************************************************/
STATUS APIRf4ceGetBatteryLevel (USHORT rfRemote_handle, USHORT* battery_level);

/******************************************************************************
 *  Function Name : APIRf4ceGetNumPairedDevice
 ******************************************************************************/
/*!
 * \brief     This API is used to get the number of RF4CE paired device.
 *
 *
 * \param[in]    None.
 * \param[out]   num_device   Pointer to the number of RF device paired as return.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceGetNumPairedDevice(USHORT *num_device);

/******************************************************************************
 *  Function Name : APIRf4ceGetPairedDeviceList
 ******************************************************************************/
/*!
 * \brief     This API is used to get the paired RF4CE device list.
 *
 *
 * \param[in_out]   num_device   - Pointer to number of RF device.
 * \param[out]      rf_device   -  Pointer to the paired RF device list.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceGetPairedDeviceList(RF4CE_DEVICE *rf_device,
                                   USHORT       *num_device);

/******************************************************************************
 *  Function Name : APIRf4ceUnPairDevice
 ******************************************************************************/
/*!
 * \brief     This API is used to Unpair the RF4CE device.
 *
 *
 * \param[in]    rf_device   -  Pointer to the paired RF4CE device.
 * \param[out]   None.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceUnPairDevice(RF4CE_DEVICE *rf_device);

/******************************************************************************
 *  Function Name : APISetBluetoothNotificationStatus
 ******************************************************************************/
/*!
 * \brief     This API is used to set Bluetooth device notification status.
 *
 *
 * \param[in]    status   -  Bluetooth device notification status to be set or unset.
 * \param[out]   None.
 *
 *  \return        STATUS
 *                 OK
 *
 ******************************************************************************/
STATUS	APISetBluetoothNotificationStatus(BOOLEAN status);

/******************************************************************************
 *  Function Name : APIRf4ceGetNetworkInfo
 ******************************************************************************/
/*!
 * \brief     This API is used to get the network info of the RF4CE Control device
 *
 *
 * \param[in]   None
 *
 * \param[out]  network_info - Pointer to the RF4CE_CONTROL_NETWORK_INFO to get the network related information
 *                              such as PAN ID, Control device IEEE address.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/

STATUS APIRf4ceGetNetworkInfo(RF4CE_CONTROL_NETWORK_INFO * network_info );

/******************************************************************************
 *  Function Name : APIRf4ceGetAgilityInfo
 ******************************************************************************/
/*!
 * \brief     This API is used to get the agility info of the RF4CE channels
 *
 *
 * \param[in]   none.
 *
 * \param[out]   agility_info - Pointer to the RF4CE_CONTROL_AGILITY to get the agility related information
 *                              such as current channel, threshhold and tramit failures.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/

STATUS APIRf4ceGetAgilityInfo(RF4CE_CONTROL_AGILITY *agility_info );

/******************************************************************************
 *  Function Name : APIRf4ceGetDiagnostic
 ******************************************************************************/
/*!
 * \brief     This API is used to get the diagnostic details of the RF4CE device.
 *
 *
 * \param[in]    rf_device   -  Pointer to the paired RF4CE device.
 *
 * \param[out]   diag_info - Pointer to the RF4CE_DEVICE_DIAG_INFO to get the device related information
 *                              such as link_quality.
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/

STATUS APIRf4ceGetDiagnosticsInfo(RF4CE_DEVICE *rf_device,RF4CE_DEVICE_DIAG_INFO *diag_info );

/******************************************************************************
 *  Function Name : APIRf4ceResetControlDevice
 ******************************************************************************/
/*!
 * \brief     This API is used to reset the RF4CE control device(STB).
 *             If the input is TRUE, the control device will be reset and also the driver NVRAM will be cleared.ie pairing table info will be cleared.
 *             If the input is FALSE, the control device will be reset and the pairing table will not be changed.
 *
 *
 * \param[in]    reset - TRUE/FALSE - reset the RF4CE control device.
 *
 *
 *  \return        STATUS
 *                 OK, ERROR, ILLEGAL_PARAMETER, FEATURE_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS APIRf4ceResetControlDevice(BOOLEAN reset);


/*! @} */
#endif /* APIDEV_HEADER */
