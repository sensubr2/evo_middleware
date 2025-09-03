/*
Copyright ((c)) NDS Limited 2005-2024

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
FOS Helper Issue 13
*/

/*
FOS header file for the wireless networking helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XWIFI_H__
#define __NDS_OSI_XWIFI_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <net/if.h>
#include <nds/xnet.h>

/* Definitions and types. */
/* Encryption Standards definitions. */
#define XWIFI_ENCRYPTION_UNDEF          (0x00U)
#define XWIFI_ENCRYPTION_NONE           (0x01U)
#define XWIFI_ENCRYPTION_UNSUPPORTED    (0x02U)
#define XWIFI_ENCRYPTION_WEP64          (0x04U)
#define XWIFI_ENCRYPTION_WEP128         (0x08U)
#define XWIFI_ENCRYPTION_WPA            (0x10U)
#define XWIFI_ENCRYPTION_WPA2           (0x20U)

/* Cipher Suites definitions. */
#define XWIFI_CIPHER_SUITE_NONE           (0x01U)
#define XWIFI_CIPHER_SUITE_UNSUPPORTED    (0x02U)
#define XWIFI_CIPHER_SUITE_TKIP           (0x04U)
#define XWIFI_CIPHER_SUITE_CCMP           (0x08U)
#define XWIFI_CIPHER_SUITE_GCMP           (0x10U)

/* Authentication Suites definitions. */
#define XWIFI_AUTHENTICATION_SUITE_NONE           (0x01U)
#define XWIFI_AUTHENTICATION_SUITE_UNSUPPORTED    (0x02U)
#define XWIFI_AUTHENTICATION_SUITE_PSK            (0x04U)

/* Supported Frequency Bands definitions. */
#define XWIFI_FREQUENCY_BAND_2_4GHZ    (0x01U)
#define XWIFI_FREQUENCY_BAND_5GHZ      (0x02U)

/* WEP Authentication Algorithms definitions. */
#define XWIFI_WEP_AUTH_ALG_OPEN          (0x01U)
#define XWIFI_WEP_AUTH_ALG_SHARED_KEY    (0x02U)

typedef char XWifiIfName[IF_NAMESIZE];

/* Max SSID Length definitions. */
#define XWIFI_MAX_SSID_LENGTH    (33U)

typedef uint8_t XWifiSSID[XWIFI_MAX_SSID_LENGTH];

/* MAC Address Length definitions. */
#define XWIFI_MAC_ADDR_LENGTH    (6U)

typedef uint8_t XWifiMacAddress[XWIFI_MAC_ADDR_LENGTH];

/* XWifiAP structure */
typedef struct XWifiAP_cdi
{
    XWifiMacAddress  BSSID;
    XWifiSSID        SSID;
} XWifiAP;

/* Wi-Fi Standard Definitions definitions. */
#define XWIFI_STANDARD_802_11_A     (0x0001U)
#define XWIFI_STANDARD_802_11_B     (0x0002U)
#define XWIFI_STANDARD_802_11_G     (0x0004U)
#define XWIFI_STANDARD_802_11_N     (0x0008U)
#define XWIFI_STANDARD_802_11_AC    (0x0010U)

/* Wi-Fi Operating Mode definitions. */
#define XWIFI_OPERATING_MODE_MANAGED    (0x01U)
#define XWIFI_OPERATING_MODE_MASTER     (0x02U)

/* Wi-Fi Interface configuration for roaming. definitions. */
#define XWIFI_INTERFACE_CONFIG_TYPE_ROAMING    (0x01U)

/* Maximum encryptions definitions. */
#define XWIFI_MAX_NUM_ENCRYPTIONS    (3U)

typedef uint8_t XWifiRegulatoryDomain[4];

/* XWifiEncryption structure */
typedef struct XWifiEncryption_cdi
{
    uint8_t  encryptionType;
    uint8_t  groupCiphers;
    uint8_t  pairwiseCiphers;
    uint8_t  authenticationSuite;
} XWifiEncryption;

/* WPS State definitions. */
#define XWIFI_WPS_STATE_DISABLED          (0x0001U)
#define XWIFI_WPS_STATE_NOT_CONFIGURED    (0x0002U)
#define XWIFI_WPS_STATE_CONFIGURED        (0x0004U)

/* WPS PIN Type definitions. */
#define XWIFI_WPS_PIN_TYPE_DEFAULT                (0x0000U)
#define XWIFI_WPS_PIN_TYPE_USER_SPECIFIED         (0x0001U)
#define XWIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED      (0x0002U)
#define XWIFI_WPS_PIN_TYPE_REKEY                  (0x0003U)
#define XWIFI_WPS_PIN_TYPE_PUSH_BUTTON            (0x0004U)
#define XWIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED    (0x0005U)

/* WPS Configuration Methods definitions. */
#define XWIFI_WPS_CONFIG_NOT_SUPPORTED    (0x0000U)
#define XWIFI_WPS_CONFIG_LABEL            (0x0001U)
#define XWIFI_WPS_CONFIG_DISPLAY          (0x0002U)
#define XWIFI_WPS_CONFIG_PUSH_BUTTON      (0x0004U)
#define XWIFI_WPS_CONFIG_KEYPAD           (0x0008U)

/*  definitions. */
#define XWIFI_UUID_LENGTH    (16U)

typedef uint8_t XWifiUUID[XWIFI_UUID_LENGTH];

/* XWifiRegistrarInfo structure */
typedef struct XWifiRegistrarInfo_cdi
{
    uint16_t   wpsDevicePasswordType;
    uint16_t   wpsConfigMethod;
    uint8_t    isUUID;
    XWifiUUID  UUID;
    uint8_t    rfBands;
} XWifiRegistrarInfo;

/* XWifiWPSInfo structure */
typedef struct XWifiWPSInfo_cdi
{
    uint16_t            wpsState;
    uint8_t             isAPLocked;
    uint8_t             isRegistrarActive;
    XWifiRegistrarInfo  wpsRegistrar;
} XWifiWPSInfo;

/* XWifiAPInformation structure */
typedef struct XWifiAPInformation_cdi
{
    uint32_t               primaryChannel;
    uint16_t               standards;
    uint8_t                operatingMode;
    uint8_t                rxSignalLevel;
    XWifiEncryption        encryptions[XWIFI_MAX_NUM_ENCRYPTIONS];
    uint8_t                hasWpsInfo;
    XWifiWPSInfo           wpsInfo;
    XWifiRegulatoryDomain  regulatoryDomain;
} XWifiAPInformation;

/* XWifiAPInformationEx structure */
typedef struct XWifiAPInformationEx_cdi
{
    uint32_t               primaryChannel;
    uint16_t               standards;
    uint8_t                operatingMode;
    uint8_t                rxSignalLevel;
    XWifiEncryption        encryptions[XWIFI_MAX_NUM_ENCRYPTIONS];
    uint8_t                hasWpsInfo;
    XWifiWPSInfo           wpsInfo;
    XWifiRegulatoryDomain  regulatoryDomain;
    uint8_t                frequencyBand;
} XWifiAPInformationEx;

/* Power Levels definitions. */
#define XWIFI_POWER_OFF    (0x00000001U)
#define XWIFI_POWER_ON     (0x00000002U)

extern const XWifiMacAddress xwifi_bss_any;

/* WEP64 Key Length definitions. */
#define XWIFI_WEP64_KEY_LENGTH    (5U)

typedef uint8_t XWifiWEP64Key[XWIFI_WEP64_KEY_LENGTH];

/* WEP128 Key Length definitions. */
#define XWIFI_WEP104_KEY_LENGTH    (13U)

typedef uint8_t XWifiWEP128Key[XWIFI_WEP104_KEY_LENGTH];

/*  definitions. */
#define XWIFI_WPA_KEY_LENGTH    (32U)

typedef uint8_t XWifiWPAKey[XWIFI_WPA_KEY_LENGTH];

/*  definitions. */
#define XWIFI_WPA_ASCII_KEY_LENGTH    (64U)

typedef uint8_t XWifiWPAAsciiKey[XWIFI_WPA_ASCII_KEY_LENGTH];

/* Maximum WEP Keys definitions. */
#define XWIFI_MAX_NUM_WEP_KEYS    (4U)

/* XWiFiWPAPassphrase structure */
typedef struct XWiFiWPAPassphrase_cdi
{
    uint8_t           length;
    XWifiWPAAsciiKey  key;
} XWiFiWPAPassphrase;

/* XWifiConnect structure */
typedef struct XWifiConnect_cdi
{
    uint8_t  encryptionType;
    union
    {
        struct
        {
            uint8_t        authAlg;
            uint8_t        defaultKeyIndex;
            XWifiWEP64Key  key[XWIFI_MAX_NUM_WEP_KEYS];
        } WEP64;
        struct
        {
            uint8_t         authAlg;
            uint8_t         defaultKeyIndex;
            XWifiWEP128Key  key[XWIFI_MAX_NUM_WEP_KEYS];
        } WEP128;
        struct
        {
            uint8_t  isAscii;
            union
            {
                XWifiWPAKey         PSK;
                XWiFiWPAPassphrase  passphrase;
            } u;
        } WPA;
    } u;
} XWifiConnect;

/*  definitions. */
#define XWIFI_WPS_MAX_DEVICE_PWD_LENGTH    (8U)

typedef uint8_t XWifiDevicePwd[XWIFI_WPS_MAX_DEVICE_PWD_LENGTH];

int32_t xwifi_initialise(const int priority);

void xwifi_terminate(void);

/* Wi-Fi Capability Bits definitions. */
#define XWIFI_FEATURE_ACL_WHITE_LIST            (0x00000001U)
#define XWIFI_FEATURE_DENIED_LIST               (0x00000002U)
#define XWIFI_FEATURE_UUID_AVAILABLE            (0x00000004U)
#define XWIFI_FEATURE_ESTIMATED_SCAN_TIME       (0x00000008U)
#define XWIFI_FEATURE_ESTIMATED_CONNECT_TIME    (0x00000010U)
#define XWIFI_FEATURE_ACL_BLACK_LIST            (0x00000020U)
#define XWIFI_FEATURE_SCAN_CONNECTED            (0x00000040U)
#define XWIFI_FEATURE_GET_CONNECTION_INFO       (0x00000080U)
#define XWIFI_FEATURE_EXTENDED_WPS              (0x00000100U)
#define XWIFI_FEATURE_WEP_AUTH_ALG              (0x00000200U)
#define XWIFI_FEATURE_DIAGNOSTICS               (0x00000400U)
#define XWIFI_FEATURE_WPA_MIXED_MODE            (0x00001000U)
#define XWIFI_FEATURE_ROAMING_SUPPORT           (0x00040000U)
#define XWIFI_FEATURE_GET_CONNECTION_INFO_EX    (0x00080000U)
/* Obsolete:
	The following definition for XWIFI_FEATURE_ACL is obsolete
	as of Issue 4.
	The definition may be removed in a future version 
	of the specification and from this header file.
*/
#define XWIFI_FEATURE_ACL                       (XWIFI_FEATURE_ACL_WHITE_LIST)

/* XWifiCapabilities structure */
typedef struct XWifiCapabilities_cdi
{
    uint16_t   wifiStandards;
    uint8_t    operatingModes;
    uint8_t    encryptionTypes;
    uint8_t    frequencyBands;
    uint16_t   wpsConfigMethods;
    uint32_t   features;
    uint8_t    numWEP64KeysSupported;
    uint8_t    numWEP128KeysSupported;
    XWifiUUID  UUID;
    uint32_t   estimatedScanTime;
    uint32_t   estimatedConnectTime;
} XWifiCapabilities;

int32_t xwifi_get_capabilities(const XWifiIfName ifName,
                               XWifiCapabilities * const capabilities);

/* XWifiInterfaceConfig structure */
typedef struct XWifiInterfaceConfig_cdi
{
    uint8_t                operatingMode;
    XWifiRegulatoryDomain  regulatoryDomain;
} XWifiInterfaceConfig;

int32_t xwifi_interface_configure(const XWifiIfName ifName,
                                  XWifiInterfaceConfig interfaceConfig);

/* XWifiInterfaceConfigEx structure */
typedef struct XWifiInterfaceConfigEx_cdi
{
    uint8_t                operatingMode;
    XWifiRegulatoryDomain  regulatoryDomain;
    uint8_t                roamingState;
} XWifiInterfaceConfigEx;

int32_t xwifi_interface_configure_ex(const XWifiIfName ifName,
                                     XWifiInterfaceConfigEx interfaceConfig);

/* API Events definitions. */
#define XWIFI_EVENT_SCAN_COMPLETED                        (0x00000001U)
#define XWIFI_EVENT_CONNECTION_ESTABLISHED                (0x00000002U)
#define XWIFI_EVENT_CONNECTION_DROPPED                    (0x00000004U)
#define XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL           (0x00000010U)
#define XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED    (0x00000020U)
#define XWIFI_EVENT_WPS_REGISTRATION_FAILED               (0x00000040U)
#define XWIFI_EVENT_WPS_INVALID_PIN                       (0x00000080U)
#define XWIFI_EVENT_AP_STA_ASSOCIATED                     (0x00000100U)
#define XWIFI_EVENT_AP_STA_DISASSOCIATED                  (0x00000200U)

int xwifi_open_event_queue(int * const fd);

void xwifi_close_event_queue(const int fd);

int32_t xwifi_subscribe_events(const int fd,
                               const uint32_t events);

/* XWifiEvent structure */
typedef struct XWifiEvent_cdi
{
    uint32_t     event;
    XWifiIfName  ifName;
} XWifiEvent;

int32_t xwifi_get_event(const int fd,
                        XWifiEvent * const event);

int32_t xwifi_scan_request(const XWifiIfName ifName,
                           uint8_t band);

int32_t xwifi_abort_scan_request(const XWifiIfName ifName);

int32_t xwifi_get_num_scan_result_entries(const XWifiIfName ifName,
                                          uint32_t * const numEntries);

/* XWifiScanInfo structure */
typedef struct XWifiScanInfo_cdi
{
    XWifiAP             AP;
    XWifiAPInformation  APInfo;
} XWifiScanInfo;

int32_t xwifi_scan_retrieve_results(const XWifiIfName ifName,
                                    uint32_t index,
                                    XWifiScanInfo * scanInfo);

int32_t xwifi_get_access_point_info(const XWifiIfName ifName,
                                    const XWifiMacAddress BSSID,
                                    XWifiAPInformation * const APInfo);

int32_t xwifi_get_access_point_info_ex(const XWifiIfName ifName,
                                       const XWifiMacAddress BSSID,
                                       XWifiAPInformationEx * const APInfo);

/* Diagnostic Type definitions. */
#define XWIFI_DIAGNOSTIC_TYPE_RSSI          (0x00000001U)
#define XWIFI_DIAGNOSTIC_TYPE_RF_CHANNEL    (0x00000002U)

int32_t xwifi_get_diagnostics_caps(const XWifiIfName ifName,
                                   uint32_t * const diagnosticTypes);

/* XWifiDiagnosticData structure */
typedef struct XWifiDiagnosticData_cdi
{
    union
    {
        uint8_t  rxSignalLevel;
        uint8_t  rfChannel;
        uint8_t  reserved[64];
    } u;
} XWifiDiagnosticData;

int32_t xwifi_get_diagnostic(const XWifiIfName ifName,
                             const uint32_t diagnosticType,
                             XWifiDiagnosticData * const diagnosticData);

int32_t xwifi_connect(const XWifiIfName ifName,
                      const XWifiAP * const AP,
                      const XWifiConnect * const connectionKey);

int32_t xwifi_disconnect(const XWifiIfName ifName);

int32_t xwifi_get_connection_info(const XWifiIfName ifName,
                                  XWifiAP * const AP);

int32_t xwifi_power_control(const XWifiIfName ifName,
                            const uint32_t powerState);

/* XWifiRegister structure */

/* Obsolete:
   The following definition for XWifiRegister is obsolete
   as of Issue 4.
   The definition may be removed in a future version of the
   specification and from this header file.
*/
typedef struct XWifiRegister_cdi
{
    XWifiUUID       UUID;
    uint16_t        deviceConfigMethod;
    uint16_t        devicePwdType;
    XWifiDevicePwd  devicePwd;
    uint8_t         devicePwdLength;
} XWifiRegister;


/* Obsolete:
   The following definition for function xwifi_wps_initiate_registration
   is obsolete as of Issue 4.
   The definition may be removed in a future version of the specification
   and from this header file.
*/
int32_t xwifi_wps_initiate_registration(const XWifiIfName ifName,
                                        const XWifiRegister * registerInfo);

int32_t xwifi_wps_cancel_registration(const XWifiIfName ifName);

/* XWifiCredentials structure */
typedef struct XWifiCredentials_cdi
{
    XWifiAP       AP;
    XWifiConnect  connectionKey;
} XWifiCredentials;

int32_t xwifi_wps_get_credentials(const XWifiIfName ifName,
                                  XWifiCredentials * const credentials);

int32_t xwifi_wps_generate_dev_pwd(const XWifiIfName ifName,
                                   XWifiDevicePwd * const devicePwd);

/* XWifiRegisterEx structure */
typedef struct XWifiRegisterEx_cdi
{
    XWifiUUID       UUID;
    uint16_t        deviceConfigMethod;
    uint16_t        devicePwdType;
    XWifiDevicePwd  devicePwd;
    uint8_t         devicePwdLength;
    XWifiSSID       SSID;
} XWifiRegisterEx;

int32_t xwifi_wps_initiate_registration_ex(const XWifiIfName ifName,
                                           const XWifiRegisterEx * registerInfo);

/* XWifiAPWPSConfig structure */
typedef struct XWifiAPWPSConfig_cdi
{
    uint32_t        wpsConfigMethods;
    uint16_t        wpsState;
    uint8_t         isAPLocked;
    XWifiUUID       UUID;
    uint8_t         deviceName[32];
    XWifiDevicePwd  apPin;
    uint8_t         apPinLength;
} XWifiAPWPSConfig;

/* XWifiAPConfig structure */
typedef struct XWifiAPConfig_cdi
{
    uint16_t          apStandard;
    XWifiSSID         apSSID;
    uint32_t          apChannel;
    uint8_t           apBroadcastSSID;
    XWifiEncryption   apEncryption;
    XWifiConnect      apConnectionKey;
    XWifiAPWPSConfig  apWPSConfig;
} XWifiAPConfig;

int32_t xwifi_ap_configure(const XWifiIfName ifName,
                           const XWifiAPConfig config);

int32_t xwifi_ap_get_num_associated_devices(const XWifiIfName ifName,
                                            uint32_t * const numDevices);

int32_t xwifi_ap_get_associated_device_addr(const XWifiIfName ifName,
                                            uint32_t index,
                                            XWifiMacAddress * addr);

/* Access Control List Types definitions. */
#define XWIFI_AP_ACL_TYPE_BLACK_LIST    (0x01U)
#define XWIFI_AP_ACL_TYPE_WHITE_LIST    (0x02U)

/* XWifiAPACL structure */
typedef struct XWifiAPACL_cdi
{
    uint16_t         aclListType;
    uint32_t         numEntriesInList;
    XWifiMacAddress  *list;
} XWifiAPACL;

int32_t xwifi_ap_configure_access_control_list(const XWifiIfName ifName,
                                               const uint8_t enable,
                                               XWifiAPACL * const accessControlList);

int32_t xwifi_ap_get_num_denied_sta(const XWifiIfName ifName,
                                    uint32_t * numDeniedSTA);

int32_t xwifi_ap_retrieve_denied_sta_list(const XWifiIfName ifName,
                                          uint32_t numDeniedSTA,
                                          XWifiMacAddress * deniedList);

int32_t xwifi_ap_reset_denied_sta_list(const XWifiIfName ifName);

/* XWifiConnectionInfo structure */
typedef struct XWifiConnectionInfo_cdi
{
    XWifiAP               AP;
    XWifiAPInformationEx  APInfo;
} XWifiConnectionInfo;

int32_t xwifi_get_connection_info_Ex(const XWifiIfName ifName,
                                     XWifiConnectionInfo * const ConnInfo);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XWIFI_H__ */
/* End of File. */
