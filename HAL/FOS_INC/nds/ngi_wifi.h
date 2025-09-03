/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 5
*/

/*
FOS header file for the wi-fi helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_NGI_WIFI_H__
#define __NDS_NGI_WIFI_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <nds/ngi_common.h>

/* Definitions and types. */
/* Encryption Standard definitions. */
#define NGI_WIFI_ENCRYPTION_UNDEF          (0x00U)
#define NGI_WIFI_ENCRYPTION_NONE           (0x01U)
#define NGI_WIFI_ENCRYPTION_UNSUPPORTED    (0x02U)
#define NGI_WIFI_ENCRYPTION_WEP64          (0x04U)
#define NGI_WIFI_ENCRYPTION_WEP128         (0x08U)
#define NGI_WIFI_ENCRYPTION_WPA            (0x10U)
#define NGI_WIFI_ENCRYPTION_WPA2           (0x20U)

/* Cipher Suite definitions. */
#define NGI_WIFI_CIPHER_SUITE_NONE           (0x01U)
#define NGI_WIFI_CIPHER_SUITE_UNSUPPORTED    (0x02U)
#define NGI_WIFI_CIPHER_SUITE_TKIP           (0x04U)
#define NGI_WIFI_CIPHER_SUITE_CCMP           (0x08U)

/* Authentication Suite definitions. */
#define NGI_WIFI_AUTHENTICATION_SUITE_NONE           (0x01U)
#define NGI_WIFI_AUTHENTICATION_SUITE_UNSUPPORTED    (0x02U)
#define NGI_WIFI_AUTHENTICATION_SUITE_PSK            (0x04U)

/* Supported Frequency Band definitions. */
#define NGI_WIFI_FREQUENCY_BAND_2_4GHZ    (0x01U)
#define NGI_WIFI_FREQUENCY_BAND_5GHZ      (0x02U)

/* WEP Authentication Algorithms definitions. */
#define NGI_WIFI_WEP_AUTH_ALG_OPEN          (0x01U)
#define NGI_WIFI_WEP_AUTH_ALG_SHARED_KEY    (0x02U)

/* Max SSID Length definitions. */
#define NGI_WIFI_MAX_SSID_LENGTH    (33U)

typedef unsigned char NGIWifiSSID[NGI_WIFI_MAX_SSID_LENGTH];

typedef uint8_t NGIWifiMacAddress[6];

/* NGIWifiAP structure */
typedef struct NGIWifiAP_cdi
{
    NGIWifiMacAddress  BSSID;
    NGIWifiSSID        SSID;
} NGIWifiAP;

/* Wi-Fi Standard definitions. */
#define NGI_WIFI_STANDARD_802_11_A    (0x0001U)
#define NGI_WIFI_STANDARD_802_11_B    (0x0002U)
#define NGI_WIFI_STANDARD_802_11_G    (0x0004U)
#define NGI_WIFI_STANDARD_802_11_N    (0x0008U)

/* Wi-Fi Operating Mode definitions. */
#define NGI_WIFI_OPERATING_MODE_MANAGED    (0x01U)
#define NGI_WIFI_OPERATING_MODE_MASTER     (0x02U)

/* Maximum Encryptions definitions. */
#define NGI_WIFI_MAX_NUM_ENCRYPTIONS    (3U)

typedef uint8_t NGIWifiRegulatoryDomain[4];

/* NGIWifiEncryption structure */
typedef struct NGIWifiEncryption_cdi
{
    uint8_t  encryptionType;
    uint8_t  groupCiphers;
    uint8_t  pairwiseCiphers;
    uint8_t  authenticationSuite;
} NGIWifiEncryption;

/* WPS State definitions. */
#define NGI_WIFI_WPS_STATE_DISABLED          (0x0001U)
#define NGI_WIFI_WPS_STATE_NOT_CONFIGURED    (0x0002U)
#define NGI_WIFI_WPS_STATE_CONFIGURED        (0x0004U)

/* WPS PIN Type definitions. */
#define NGI_WIFI_WPS_PIN_TYPE_DEFAULT                (0x0000U)
#define NGI_WIFI_WPS_PIN_TYPE_USER_SPECIFIED         (0x0001U)
#define NGI_WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED      (0x0002U)
#define NGI_WIFI_WPS_PIN_TYPE_REKEY                  (0x0003U)
#define NGI_WIFI_WPS_PIN_TYPE_PUSH_BUTTON            (0x0004U)
#define NGI_WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED    (0x0005U)

/* WPS Configuration Method definitions. */
#define NGI_WIFI_WPS_CONFIG_NOT_SUPPORTED    (0x0000U)
#define NGI_WIFI_WPS_CONFIG_LABEL            (0x0001U)
#define NGI_WIFI_WPS_CONFIG_DISPLAY          (0x0002U)
#define NGI_WIFI_WPS_CONFIG_PUSH_BUTTON      (0x0004U)
#define NGI_WIFI_WPS_CONFIG_KEYPAD           (0x0008U)

/* UUID Length definitions. */
#define NGI_WIFI_UUID_LENGTH    (16U)

typedef uint8_t NGIWifiUUID[NGI_WIFI_UUID_LENGTH];

/* NGIWifiRegistrarInfo structure */
typedef struct NGIWifiRegistrarInfo_cdi
{
    uint16_t     wpsDevicePasswordType;
    uint16_t     wpsConfigMethod;
    uint8_t      isUUID;
    NGIWifiUUID  UUID;
    uint8_t      rfBands;
} NGIWifiRegistrarInfo;

/* NGIWifiWPSInfo structure */
typedef struct NGIWifiWPSInfo_cdi
{
    uint16_t              wpsState;
    uint8_t               isAPLocked;
    uint8_t               isRegistrarActive;
    NGIWifiRegistrarInfo  wpsRegistrar;
} NGIWifiWPSInfo;

/* NGIWifiAPInformation structure */
typedef struct NGIWifiAPInformation_cdi
{
    uint32_t                 primaryChannel;
    uint16_t                 standards;
    uint8_t                  operatingMode;
    uint8_t                  rxSignalLevel;
    NGIWifiEncryption        encryptions[NGI_WIFI_MAX_NUM_ENCRYPTIONS];
    uint8_t                  hasWpsInfo;
    NGIWifiWPSInfo           wpsInfo;
    NGIWifiRegulatoryDomain  regulatoryDomain;
} NGIWifiAPInformation;

/* Power Level definitions. */
#define NGI_WIFI_POWER_OFF               (0x00000001U)
#define NGI_WIFI_POWER_ON                (0x00000002U)
#define NGI_WIFI_POWER_OFF_MANAGEMENT    (0x00000004U)

extern const NGIWifiMacAddress ngi_wifi_bss_any;

/* WEP64 Key Length definitions. */
#define NGI_WIFI_WEP64_KEY_LENGTH    (5U)

typedef uint8_t NGIWifiWEP64Key[NGI_WIFI_WEP64_KEY_LENGTH];

/* Key Length definitions. */
#define NGI_WIFI_WEP128_KEY_LENGTH    (13U)

typedef uint8_t NGIWifiWEP128Key[NGI_WIFI_WEP128_KEY_LENGTH];

/* WPA Key Length definitions. */
#define NGI_WIFI_WPA_KEY_LENGTH    (32U)

typedef uint8_t NGIWifiWPAKey[NGI_WIFI_WPA_KEY_LENGTH];

/* WPA ASCII Key Length definitions. */
#define NGI_WIFI_WPA_ASCII_KEY_LENGTH    (64U)

typedef uint8_t NGIWifiWPAAsciiKey[NGI_WIFI_WPA_ASCII_KEY_LENGTH];

/* Maximum WEP Keys definitions. */
#define NGI_WIFI_MAX_NUM_WEP_KEYS    (4U)

/* NGIWiFiWPAPassphrase structure */
typedef struct NGIWiFiWPAPassphrase_cdi
{
    uint8_t             length;
    NGIWifiWPAAsciiKey  key;
} NGIWiFiWPAPassphrase;

/* NGIWifiConnect structure */
typedef struct NGIWifiConnect_cdi
{
    uint8_t  encryptionType;
    union
    {
        struct
        {
            uint8_t          authAlg;
            uint8_t          defaultKeyIndex;
            uint8_t          isAscii[NGI_WIFI_MAX_NUM_WEP_KEYS];
            NGIWifiWEP64Key  key[NGI_WIFI_MAX_NUM_WEP_KEYS];
        } WEP64;
        struct
        {
            uint8_t           authAlg;
            uint8_t           defaultKeyIndex;
            uint8_t           isAscii[NGI_WIFI_MAX_NUM_WEP_KEYS];
            NGIWifiWEP128Key  key[NGI_WIFI_MAX_NUM_WEP_KEYS];
        } WEP128;
        struct
        {
            uint8_t  isAscii;
            union
            {
                NGIWifiWPAKey         PSK;
                NGIWiFiWPAPassphrase  passphrase;
            } u;
        } WPA;
    } u;
} NGIWifiConnect;

/* Wi-Fi Device Maximum Password Length definitions. */
#define NGI_WIFI_WPS_MAX_DEVICE_PWD_LENGTH    (8U)

typedef uint8_t NGIWifiDevicePwd[NGI_WIFI_WPS_MAX_DEVICE_PWD_LENGTH];

/* Wi-Fi Capability Bit definitions. */
#define NGI_WIFI_FEATURE_ACL                       (0x00000001U)
#define NGI_WIFI_FEATURE_DENIED_LIST               (0x00000002U)
#define NGI_WIFI_FEATURE_UUID_AVAILABLE            (0x00000004U)
#define NGI_WIFI_FEATURE_ESTIMATED_SCAN_TIME       (0x00000008U)
#define NGI_WIFI_FEATURE_ESTIMATED_CONNECT_TIME    (0x00000010U)
#define NGI_WIFI_FEATURE_STA_CONFIGURATION         (0x00010000U)
#define NGI_WIFI_FEATURE_CONNECTION_CONTROL        (0x00020000U)
#define NGI_WIFI_FEATURE_SCANNING_CONTROL          (0x00040000U)
#define NGI_WIFI_FEATURE_STAT_INFO                 (0x00080000U)
#define NGI_WIFI_FEATURE_POWER_CONTROL             (0x00100000U)
#define NGI_WIFI_FEATURE_EVENTS                    (0x00200000U)
#define NGI_WIFI_FEATURE_RESET_DEFAULT_SETTINGS    (0x00400000U)
#define NGI_WIFI_FEATURE_AP_CONFIGURATION          (0x00800000U)
#define NGI_WIFI_FEATURE_HIDDEN_KEYS               (0x01000000U)

/* NGIWifiCapabilities structure */
typedef struct NGIWifiCapabilities_cdi
{
    uint16_t     wifiStandards;
    uint8_t      operatingModes;
    uint8_t      encryptionTypes;
    uint8_t      frequencyBands;
    uint16_t     wpsConfigMethods;
    uint32_t     features;
    uint8_t      numWEP64KeysSupported;
    uint8_t      numWEP128KeysSupported;
    NGIWifiUUID  UUID;
    NGITime      estimatedScanTime;
    NGITime      estimatedConnectTime;
} NGIWifiCapabilities;

typedef NGI_STATUS (*ngi_wifi_get_capabilities)(const NGIDevice *dev,
                                                NGIWifiCapabilities * const capabilities);

/* NGIWifiInterfaceConfig structure */
typedef struct NGIWifiInterfaceConfig_cdi
{
    uint8_t                  operatingMode;
    NGIWifiRegulatoryDomain  regulatoryDomain;
} NGIWifiInterfaceConfig;

typedef NGI_STATUS (*ngi_wifi_interface_configure)(const NGIDevice *dev,
                                                   const NGIWifiInterfaceConfig * interfaceConfig);

typedef NGI_STATUS  (*ngi_wifi_interface_get_config)(const NGIDevice *dev,
                                                     NGIWifiInterfaceConfig * const interfaceConfig);

typedef NGI_STATUS (*ngi_wifi_reset_default_settings)(const NGIDevice *dev);

/* API Events definitions. */
#define NGI_WIFI_EVENT_SCAN_COMPLETED                        (0x00000001U)
#define NGI_WIFI_EVENT_CONNECTION_ESTABLISHED                (0x00000002U)
#define NGI_WIFI_EVENT_CONNECTION_DROPPED                    (0x00000004U)
#define NGI_WIFI_EVENT_FAILED_NODEVICE                       (0x00000008U)
#define NGI_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL           (0x00000010U)
#define NGI_WIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED    (0x00000020U)
#define NGI_WIFI_EVENT_WPS_REGISTRATION_FAILED               (0x00000040U)
#define NGI_WIFI_EVENT_WPS_INVALID_PIN                       (0x00000080U)
#define NGI_WIFI_EVENT_AP_STA_ASSOCIATED                     (0x00000100U)
#define NGI_WIFI_EVENT_AP_STA_DISASSOCIATED                  (0x00000200U)
#define NGI_WIFI_EVENT_DEVICE_CONNECTED                      (0x00000400U)
#define NGI_WIFI_EVENT_CONFIG_MODIFIED_BY_MANAGEMENT         (0x00010000U)

typedef NGI_STATUS (*ngi_wifi_open_event_queue)(int * const fd);

typedef NGI_STATUS (*ngi_wifi_close_event_queue)(const int fd);

typedef NGI_STATUS (*ngi_wifi_subscribe_events)(const int fd,
                                                const uint32_t events);

/* NGIWifiEvent structure */
typedef struct NGIWifiEvent_cdi
{
    uint32_t   event;
    NGIDevice  device;
} NGIWifiEvent;

typedef NGI_STATUS (*ngi_wifi_get_event)(const int fd,
                                         NGIWifiEvent * const event);

typedef NGI_STATUS (*ngi_wifi_scan_request)(const NGIDevice *dev,
                                            uint8_t band);

typedef NGI_STATUS (*ngi_wifi_abort_scan_request)(const NGIDevice *dev);

typedef NGI_STATUS (*ngi_wifi_get_num_scan_result_entries)(const NGIDevice *dev,
                                                           uint32_t * const numEntries);

/* NGIWifiScanInfo structure */
typedef struct NGIWifiScanInfo_cdi
{
    NGIWifiAP             AP;
    NGIWifiAPInformation  APInfo;
} NGIWifiScanInfo;

typedef NGI_STATUS (*ngi_wifi_scan_retrieve_results)(const NGIDevice *dev,
                                                     uint32_t index,
                                                     NGIWifiScanInfo * ScanInfo);

/* Diagnostic Types definitions. */
#define NGI_WIFI_DIAGNOSTIC_TYPE_RSSI                         (0x00000001U)
#define NGI_WIFI_DIAGNOSTIC_TYPE_RF_CHANNEL                   (0x00000002U)
#define NGI_WIFI_DIAGNOSTIC_TYPE_AP_ASSOCIATED_DEVICE_RSSI    (0x00010000U)

typedef NGI_STATUS (*ngi_wifi_get_access_point_info)(const NGIDevice *dev,
                                                     const NGIWifiMacAddress *BSSID,
                                                     NGIWifiAPInformation * const APInfo);

typedef NGI_STATUS (*ngi_wifi_get_diagnostics_caps)(const NGIDevice *dev,
                                                    uint32_t * const diagnosticTypes);

/* NGIWifiAPAssociatedDeviceRssi structure */
typedef struct NGIWifiAPAssociatedDeviceRssi_cdi
{
    NGIWifiMacAddress  addr;
    uint8_t            rxSignalLevel;
} NGIWifiAPAssociatedDeviceRssi;

/* NGIWifiDiagnosticData structure */
typedef struct NGIWifiDiagnosticData_cdi
{
    union
    {
        uint8_t                        rxSignalLevel;
        uint8_t                        rfChannel;
        NGIWifiAPAssociatedDeviceRssi  deviceRxSignalLevel;
        uint8_t                        reserved[64];
    } u;
} NGIWifiDiagnosticData;

typedef NGI_STATUS (*ngi_wifi_get_diagnostic)(const NGIDevice *dev,
                                              uint32_t diagnosticType,
                                              NGIWifiDiagnosticData * const diagnosticData);

/* Connection Status definitions. */
#define NGI_WIFI_CONNECTION_STATUS_DISCONNECTED    (0x00000001U)
#define NGI_WIFI_CONNECTION_STATUS_CONNECTED       (0x00000002U)
#define NGI_WIFI_CONNECTION_STATUS_CONNECTING      (0x00000003U)
#define NGI_WIFI_CONNECTION_STATUS_FAILED          (0x00000004U)

typedef NGI_STATUS (*ngi_wifi_set_connection_config)(const NGIDevice *dev,
                                                     const NGIWifiAP *AP,
                                                     const NGIWifiConnect *connectionKey);

typedef NGI_STATUS (*ngi_wifi_get_connection_info)(const NGIDevice *dev,
                                                   NGIWifiAP * const AP,
                                                   NGIWifiConnect * const connectionKey,
                                                   uint32_t * const connectionStatus);

typedef NGI_STATUS (*ngi_wifi_set_connection_config_ex)(const NGIDevice *dev,
                                                        const NGIWifiAP *AP,
                                                        const NGIWifiEncryption * encryption,
                                                        const NGIWifiConnect * connectionKey);

typedef NGI_STATUS (*ngi_wifi_get_connection_info_ex)(const NGIDevice *dev,
                                                      NGIWifiAP * const AP,
                                                      NGIWifiEncryption * const encryption,
                                                      NGIWifiConnect * const connectionKey,
                                                      uint32_t * const connectionStatus);

typedef NGI_STATUS (*ngi_wifi_connect)(const NGIDevice *dev);

typedef NGI_STATUS (*ngi_wifi_disconnect)(const NGIDevice *dev);

typedef NGI_STATUS (*ngi_wifi_power_control)(const NGIDevice *dev,
                                             const uint32_t powerState);

typedef NGI_STATUS (*ngi_wifi_power_get_state)(const NGIDevice *dev,
                                               uint32_t * const powerState);

/* NGIWifiRegister structure */
typedef struct NGIWifiRegister_cdi
{
    NGIWifiUUID       UUID;
    uint16_t          deviceConfigMethod;
    uint16_t          devicePwdType;
    NGIWifiDevicePwd  devicePwd;
    uint8_t           devicePwdLength;
} NGIWifiRegister;


/* Obsolete:
   The following definition for function ngi_wifi_wps_initiate_registration
   is obsolete as of Issue 3.
   The definition may be removed in a future version of the specification
   and from this header file.
*/
typedef NGI_STATUS (*ngi_wifi_wps_initiate_registration)(const NGIDevice *dev,
                                                         const NGIWifiRegister * registerInfo);

typedef NGI_STATUS (*ngi_wifi_wps_cancel_registration)(const NGIDevice *dev);

/* NGIWifiCredentials structure */
typedef struct NGIWifiCredentials_cdi
{
    NGIWifiAP       AP;
    NGIWifiConnect  connectionKey;
} NGIWifiCredentials;

typedef NGI_STATUS (*ngi_wifi_wps_get_credentials)(const NGIDevice *dev,
                                                   NGIWifiCredentials * const credentials);

typedef NGI_STATUS (*ngi_wifi_wps_generate_dev_pwd)(const NGIDevice *dev,
                                                    NGIWifiDevicePwd * const devicePwd);

/* NGIWifiRegisterEx structure */
typedef struct NGIWifiRegisterEx_cdi
{
    NGIWifiUUID       UUID;
    uint16_t          deviceConfigMethod;
    uint16_t          devicePwdType;
    NGIWifiDevicePwd  devicePwd;
    uint8_t           devicePwdLength;
    NGIWifiSSID       SSID;
} NGIWifiRegisterEx;

typedef NGI_STATUS (*ngi_wifi_wps_initiate_registration_ex)(const NGIDevice *dev,
                                                            const NGIWifiRegisterEx *registerInfo);

/* NGIWifiAPWPSConfig structure */
typedef struct NGIWifiAPWPSConfig_cdi
{
    uint32_t          wpsConfigMethods;
    uint16_t          wpsState;
    uint8_t           isAPLocked;
    NGIWifiUUID       UUID;
    uint8_t           deviceName[32];
    NGIWifiDevicePwd  apPin;
    uint8_t           apPinLength;
} NGIWifiAPWPSConfig;

/* NGIWifiAPConfig structure */
typedef struct NGIWifiAPConfig_cdi
{
    uint16_t            apStandard;
    NGIWifiSSID         apSSID;
    uint32_t            apChannel;
    uint8_t             apBroadcastSSID;
    NGIWifiEncryption   apEncryption;
    NGIWifiConnect      apConnectionKey;
    NGIWifiAPWPSConfig  apWPSConfig;
} NGIWifiAPConfig;

typedef NGI_STATUS (*ngi_wifi_ap_configure)(const NGIDevice *dev,
                                            const NGIWifiAPConfig *config);

typedef NGI_STATUS (*ngi_wifi_ap_get_config)(const NGIDevice *dev,
                                             NGIWifiAPConfig * const config);

typedef NGI_STATUS (*ngi_wifi_ap_get_num_associated_devices)(const NGIDevice *dev,
                                                             uint32_t * const numDevices);

typedef NGI_STATUS (*ngi_wifi_ap_get_associated_device_addr)(const NGIDevice *dev,
                                                             uint32_t index,
                                                             NGIWifiMacAddress * addr);

/*  definitions. */
#define NGI_WIFI_AP_ACL_TYPE_BLACK_LIST    (0x01U)
#define NGI_WIFI_AP_ACL_TYPE_WHITE_LIST    (0x02U)

/* NGIWifiAPACL structure */
typedef struct NGIWifiAPACL_cdi
{
    uint16_t           aclListType;
    uint32_t           numEntriesInList;
    NGIWifiMacAddress  *list;
} NGIWifiAPACL;

typedef NGI_STATUS (*ngi_wifi_ap_configure_access_control_list)(const NGIDevice *dev,
                                                                const uint8_t enable,
                                                                NGIWifiAPACL * const accessControlList);

typedef NGI_STATUS (*ngi_wifi_ap_get_access_control_list_num_entries)(const NGIDevice *dev,
                                                                      uint32_t * const numEntriesInList);

typedef NGI_STATUS (*ngi_wifi_ap_get_access_control_list)(const NGIDevice *dev,
                                                          uint8_t * const enable,
                                                          NGIWifiAPACL * const accessControlList);

typedef NGI_STATUS (*ngi_wifi_ap_get_num_denied_sta)(const NGIDevice *dev,
                                                     uint32_t * numDeniedSTA);

typedef NGI_STATUS (*ngi_wifi_ap_retrieve_denied_sta_list)(const NGIDevice *dev,
                                                           uint32_t numDeniedSTA,
                                                           NGIWifiMacAddress * deniedList);

typedef NGI_STATUS (*ngi_wifi_ap_reset_denied_sta_list)(const NGIDevice *dev);

/* NGIWifiConfiguration_v2 structure */

/* Obsolete:
   The following definition for NGIWifiConfiguration_v2 is obsolete
   as of Issue 3.
   The definition may be removed in a future version of the
   specification and from this header file.
*/
typedef struct NGIWifiConfiguration_v2_cdi
{
    ngi_wifi_get_capabilities                        get_capabilities;
    ngi_wifi_interface_configure                     interface_configure;
    ngi_wifi_interface_get_config                    interface_get_config;
    ngi_wifi_reset_default_settings                  reset_default_settings;
    ngi_wifi_open_event_queue                        open_event_queue;
    ngi_wifi_close_event_queue                       close_event_queue;
    ngi_wifi_subscribe_events                        subscribe_events;
    ngi_wifi_get_event                               get_event;
    ngi_wifi_scan_request                            scan_request;
    ngi_wifi_abort_scan_request                      abort_scan_request;
    ngi_wifi_get_num_scan_result_entries             get_num_scan_result_entries;
    ngi_wifi_scan_retrieve_results                   scan_retrieve_results;
    ngi_wifi_get_access_point_info                   get_access_point_info;
    ngi_wifi_set_connection_config                   set_connection_config;
    ngi_wifi_get_connection_info                     get_connection_info;
    ngi_wifi_set_connection_config_ex                set_connection_config_ex;
    ngi_wifi_get_connection_info_ex                  get_connection_info_ex;
    ngi_wifi_connect                                 connect;
    ngi_wifi_disconnect                              disconnect;
    ngi_wifi_power_control                           power_control;
    ngi_wifi_power_get_state                         power_get_state;
    ngi_wifi_wps_initiate_registration               wps_initiate_registration;
    ngi_wifi_wps_cancel_registration                 wps_cancel_registration;
    ngi_wifi_wps_get_credentials                     wps_get_credentials;
    ngi_wifi_wps_generate_dev_pwd                    wps_generate_dev_pwd;
    ngi_wifi_ap_configure                            ap_configure;
    ngi_wifi_ap_get_config                           ap_get_config;
    ngi_wifi_ap_get_num_associated_devices           ap_get_num_associated_devices;
    ngi_wifi_ap_get_associated_device_addr           ap_get_associated_device_addr;
    ngi_wifi_ap_configure_access_control_list        ap_configure_access_control_list;
    ngi_wifi_ap_get_access_control_list_num_entries  ap_get_access_control_list_num_entries;
    ngi_wifi_ap_get_access_control_list              ap_get_access_control_list;
    ngi_wifi_ap_get_num_denied_sta                   ap_get_num_denied_sta;
    ngi_wifi_ap_retrieve_denied_sta_list             ap_retrieve_denied_sta_list;
    ngi_wifi_ap_reset_denied_sta_list                ap_reset_denied_sta_list;
} NGIWifiConfiguration_v2;

/* NGIWifiConfiguration_v3 structure */
typedef struct NGIWifiConfiguration_v3_cdi
{
    ngi_wifi_get_capabilities                        get_capabilities;
    ngi_wifi_interface_configure                     interface_configure;
    ngi_wifi_interface_get_config                    interface_get_config;
    ngi_wifi_reset_default_settings                  reset_default_settings;
    ngi_wifi_open_event_queue                        open_event_queue;
    ngi_wifi_close_event_queue                       close_event_queue;
    ngi_wifi_subscribe_events                        subscribe_events;
    ngi_wifi_get_event                               get_event;
    ngi_wifi_scan_request                            scan_request;
    ngi_wifi_abort_scan_request                      abort_scan_request;
    ngi_wifi_get_num_scan_result_entries             get_num_scan_result_entries;
    ngi_wifi_scan_retrieve_results                   scan_retrieve_results;
    ngi_wifi_get_access_point_info                   get_access_point_info;
    ngi_wifi_set_connection_config                   set_connection_config;
    ngi_wifi_get_connection_info                     get_connection_info;
    ngi_wifi_set_connection_config_ex                set_connection_config_ex;
    ngi_wifi_get_connection_info_ex                  get_connection_info_ex;
    ngi_wifi_connect                                 connect;
    ngi_wifi_disconnect                              disconnect;
    ngi_wifi_power_control                           power_control;
    ngi_wifi_power_get_state                         power_get_state;
    ngi_wifi_wps_initiate_registration_ex            wps_initiate_registration_ex;
    ngi_wifi_wps_cancel_registration                 wps_cancel_registration;
    ngi_wifi_wps_get_credentials                     wps_get_credentials;
    ngi_wifi_wps_generate_dev_pwd                    wps_generate_dev_pwd;
    ngi_wifi_ap_configure                            ap_configure;
    ngi_wifi_ap_get_config                           ap_get_config;
    ngi_wifi_ap_get_num_associated_devices           ap_get_num_associated_devices;
    ngi_wifi_ap_get_associated_device_addr           ap_get_associated_device_addr;
    ngi_wifi_ap_configure_access_control_list        ap_configure_access_control_list;
    ngi_wifi_ap_get_access_control_list_num_entries  ap_get_access_control_list_num_entries;
    ngi_wifi_ap_get_access_control_list              ap_get_access_control_list;
    ngi_wifi_ap_get_num_denied_sta                   ap_get_num_denied_sta;
    ngi_wifi_ap_retrieve_denied_sta_list             ap_retrieve_denied_sta_list;
    ngi_wifi_ap_reset_denied_sta_list                ap_reset_denied_sta_list;
    ngi_wifi_get_diagnostics_caps                    get_diagnostics_caps;
    ngi_wifi_get_diagnostic                          get_diagnostic;
} NGIWifiConfiguration_v3;

#ifdef __cplusplus
};
#endif

#endif /* __NDS_NGI_WIFI_H__ */
/* End of File. */
