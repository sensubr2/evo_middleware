/**
 ******************************************************************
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


#ifndef _NCM_WIFI_H_
#define _NCM_WIFI_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <ncm_types.h>

/*!
 * @addtogroup  NCM_WIFI
 * @{
 */

/***************************************************************************
 *          Defines
 ***************************************************************************/

/*! @brief The strength of the signal. The value is monotonic and is higher for stronger signals. 0 = no-signal, 255 = maximum signal.
 *  @sa NCM_Wifi_AP_Information_t
 */
typedef uint8_t NCM_Wifi_SignalLevel_t;

/*! @brief  Wifi Channel.
 *  @sa NCM_Wifi_AP_Information_t, NCM_Wifi_AP_Config_t
 */
typedef uint32_t NCM_Wifi_Channel_t;


/*! @brief Encryption Standard.
  *     One of the constants @ref NCM_WIFI_ENCRYPTION_UNDEF "NCM_WIFI_ENCRYPTION_*".
  * @sa NCM_Wifi_Encryption_t, NCM_Wifi_Connect_t, NCM_Wifi_Capabilities_t
 */
typedef uint8_t NCM_Wifi_EncryptionType_t;


#define NCM_WIFI_ENCRYPTION_UNDEF            (0x00U) /*!< @brief Undefined encryption method. */
#define NCM_WIFI_ENCRYPTION_NONE             (0x01U) /*!< @brief Unencrypted. */
#define NCM_WIFI_ENCRYPTION_UNSUPPORTED      (0x02U) /*!< @brief Unsupported encryption method. */
#define NCM_WIFI_ENCRYPTION_WEP64            (0x04U) /*!< @brief WEP64 encryption. */
#define NCM_WIFI_ENCRYPTION_WEP128           (0x08U) /*!< @brief WEP128 encryption. */
#define NCM_WIFI_ENCRYPTION_WPA              (0x10U) /*!< @brief WPA encryption. */
#define NCM_WIFI_ENCRYPTION_WPA2             (0x20U) /*!< @brief WPA2 encryption. */


/*! @brief Cipher Suites.
 *      One of the constants @ref NCM_WIFI_CIPHER_SUITE_UNDEF "NCM_WIFI_CIPHER_SUITE_*"
 *  @sa NCM_Wifi_Encryption_t
 */
typedef uint8_t NCM_Wifi_CipherSuite_t;


#define NCM_WIFI_CIPHER_SUITE_UNDEF         (0x00U) /*!< @brief Undefined cipher suite */
#define NCM_WIFI_CIPHER_SUITE_NONE          (0x01U) /*!< @brief No cipher suite */
#define NCM_WIFI_CIPHER_SUITE_UNSUPPORTED   (0x02U) /*!< @brief Unsupported cipher suite */
#define NCM_WIFI_CIPHER_SUITE_TKIP          (0x04U) /*!< @brief Cipher Suite TKIP */
#define NCM_WIFI_CIPHER_SUITE_CCMP          (0x08U) /*!< @brief Cipher Suite CCMP */


/*! @brief Authentication suites.
 *  @sa NCM_Wifi_Encryption_t, @ref NCM_WIFI_AUTHENTICATION_SUITE_UNDEF "NCM_WIFI_AUTHENTICATION_SUITE_*"
 */
typedef uint8_t NCM_Wifi_AuthenticationSuite_t;

#define NCM_WIFI_AUTHENTICATION_SUITE_UNDEF         (0x00U) /*!< @brief Undefined authentication suite */
#define NCM_WIFI_AUTHENTICATION_SUITE_NONE          (0x01U) /*!< @brief No authentication suite */
#define NCM_WIFI_AUTHENTICATION_SUITE_UNSUPPORTED   (0x02U) /*!< @brief Unsupported authentication suite */
#define NCM_WIFI_AUTHENTICATION_SUITE_PSK           (0x04U) /*!< @brief PSK authentication suite */


/*! @brief Supported frequency bands. Bitmask of @ref NCM_WIFI_FREQUENCY_BAND_UNDEF "NCM_WIFI_FREQUENCY_BAND_*"
 *  @sa NCM_Wifi_RegistrarInfo_t, NCM_Wifi_Capabilities_t, NCM_Wifi_ScanRequest()
 */
typedef uint8_t NCM_Wifi_FrequencyBand_t;

#define NCM_WIFI_FREQUENCY_BAND_UNDEF       (0x00U) /*!< @brief Undefined frequency bands. */
#define NCM_WIFI_FREQUENCY_BAND_2_4GHZ      (0x01U) /*!< @brief 2.4 GHz frequency band. */
#define NCM_WIFI_FREQUENCY_BAND_5GHZ        (0x02U) /*!< @brief 5 GHz frequency band. */



/*! @brief WEP authentication algorithm. One of @ref NCM_WIFI_WEP_AUTH_ALG_OPEN "NCM_WIFI_WEP_AUTH_ALG_*" 
 *  @sa NCM_Wifi_Connect_t
 */
typedef uint8_t NCM_Wifi_WEP_AuthAlgorithm_t;

#define NCM_WIFI_WEP_AUTH_ALG_OPEN          (0x01U) /*!< @brief WEP Open authentication */
#define NCM_WIFI_WEP_AUTH_ALG_SHARED_KEY    (0x02U) /*!< @brief WEP Shared key authentication */

#define NCM_WIFI_MAX_SSID_LENGTH            (33U) /*!< @brief Max SSID Length. Indicates the maximum length of SSID in bytes including NULL character. */

/*! @brief Name of the access point, this shall be a null-terminated string.
 *  @sa NCM_Wifi_AP_t, NCM_Wifi_AP_Config_t, @ref NCM_WIFI_MAX_SSID_LENGTH
 */
typedef unsigned char NCM_Wifi_SSID_t[NCM_WIFI_MAX_SSID_LENGTH];

/*! @brief Type used to store the Ethernet MAC address. */
/*typedef uint8_t NCM_Wifi_MacAddress_t[6];*/

/*! @brief Type used to store the Ethernet MAC address.
 *  @sa NCM_Wifi_AP_t
 */
typedef struct
{
    uint8_t hwaddr[6];  /*!< @brief MAC address. */
} NCM_Wifi_MacAddress_t;

/*! @brief This structure holds information to identify a specific access point.
 * @sa NCM_Wifi_ScanInfo_t, NCM_Wifi_Credentials_t, NCM_Wifi_GetAccessPointInfo(), NCM_Wifi_SetConnectionConfig(), NCM_Wifi_GetConnectionConfig()
 */
typedef struct
{
    NCM_Wifi_MacAddress_t BSSID;            /*!< @brief MAC address of the access point. */
    NCM_Wifi_SSID_t       SSID;             /*!< @brief NULL terminated name of the access point. */
} NCM_Wifi_AP_t;

/*! @brief Wifi Standard Definitions
 *  This defines the WiFi standard using the constants @ref NCM_WIFI_STANDARD_UNDEF "NCM_WIFI_STANDARD_*".
 * @sa NCM_Wifi_AP_Information_t, NCM_Wifi_Capabilities_t, NCM_Wifi_AP_Config_t
 */
typedef uint16_t NCM_Wifi_Standard_t;

#define NCM_WIFI_STANDARD_UNDEF  (0x0000U) /*!< @brief WiFi undefined network */
#define NCM_WIFI_STANDARD_802_11_A  (0x0001U) /*!< @brief WiFi standard 802.11a network */
#define NCM_WIFI_STANDARD_802_11_B  (0x0002U) /*!< @brief WiFi standard 802.11b network */
#define NCM_WIFI_STANDARD_802_11_G  (0x0004U) /*!< @brief WiFi standard 802.11g network */
#define NCM_WIFI_STANDARD_802_11_N  (0x0008U) /*!< @brief WiFi standard 802.11n network */


/*! @brief Wifi Operating Mode.
 *  This defines the WiFi operating mode of the Wireless network interface using the constants @ref NCM_WIFI_OPERATING_MODE_UNDEF "NCM_WIFI_OPERATING_MODE_*".
 *  @sa NCM_Wifi_AP_Information_t, NCM_Wifi_Capabilities_t, NCM_Wifi_InterfaceConfig_t
 */
typedef uint8_t NCM_Wifi_OperatingMode_t;

#define NCM_WIFI_OPERATING_MODE_UNDEF       (0x00U) /*!< @brief Wireless network interface operating mode undefined */
#define NCM_WIFI_OPERATING_MODE_MANAGED     (0x01U) /*!< @brief Wireless network interface is operating in Managed mode. */
#define NCM_WIFI_OPERATING_MODE_MASTER      (0x02U) /*!< @brief Wireless network interface is operating in Master Mode (Access point). */


#define NCM_WIFI_MAX_NUM_ENCRYPTIONS        (3U) /*!< @brief This defines the maximum number of encryptions supported in NCM_Wifi_AP_Information_t. */


typedef uint8_t     NCM_Wifi_RegulatoryDomain_t[4]; /*!< @brief The Regulatory Domain of the Wireless network interface operating in. */


/*! @brief This defines the structure for encryption details
 *  @sa  NCM_Wifi_AP_Information_t, NCM_Wifi_AP_Config_t
 */
typedef struct
{
    NCM_Wifi_EncryptionType_t   encryptionType;         /*!< @brief Encryption type supported by the AP. This shall be one of @ref NCM_WIFI_ENCRYPTION_UNDEF "NCM_WIFI_ENCRYPTION_*" constants*/
    NCM_Wifi_CipherSuite_t      groupCiphers;           /*!< @brief Bitmap of supported group cipher suites for this encryption. This shall be one or more of @ref NCM_WIFI_CIPHER_SUITE_UNDEF "NCM_WIFI_CIPHER_SUITE_*" constants */
    NCM_Wifi_CipherSuite_t      pairwiseCiphers;        /*!< @brief Bitmap of supported pairwise cipher suites for this encryption. This shall be one or more of @ref NCM_WIFI_CIPHER_SUITE_UNDEF "NCM_WIFI_CIPHER_SUITE_*" constants */
    NCM_Wifi_AuthenticationSuite_t authenticationSuite; /*!< @brief Authentication suite supported by the AP. This shall be one of @ref NCM_WIFI_AUTHENTICATION_SUITE_UNDEF "NCM_WIFI_AUTHENTICATION_SUITE_*" constants */
} NCM_Wifi_Encryption_t;


/*! @brief WPS Config Methods.
 *  Indicates the WPS config methods supported by AP/Registrar/STA using the constants @ref NCM_WIFI_WPS_CONFIG_NOT_SUPPORTED "NCM_WIFI_WPS_CONFIG_*".
 */

typedef uint16_t NCM_Wifi_WPS_ConfigMethod_t;

#define NCM_WIFI_WPS_CONFIG_NOT_SUPPORTED           (0x0000U) /*!< @brief WPS Config not supported */
#define NCM_WIFI_WPS_CONFIG_LABEL                   (0x0001U) /*!< @brief Config method Label */
#define NCM_WIFI_WPS_CONFIG_DISPLAY                 (0x0002U) /*!< @brief Config method Display */
#define NCM_WIFI_WPS_CONFIG_PUSH_BUTTON             (0x0004U) /*!< @brief Config method Push Button */
#define NCM_WIFI_WPS_CONFIG_KEYPAD                  (0x0008U) /*!< @brief Config method Key Pad */

#define NCM_WIFI_UUID_LENGTH        (16U) /*!< @brief Indicates the UUID length in bytes */

/*! @brief UUID of the Access Point and Registrar */
typedef uint8_t NCM_Wifi_UUID_t[NCM_WIFI_UUID_LENGTH];


/*! @brief WPS State.
 *  Indicates the WPS state of an Access point or Registrar using the constants @ref NCM_WIFI_WPS_STATE_UNDEF "NCM_WIFI_WPS_STATE_*".
 * @sa NCM_Wifi_WPSInfo_t, NCM_Wifi_AP_WPSConfig_t
 */
typedef uint16_t NCM_Wifi_WPS_State_t;

#define NCM_WIFI_WPS_STATE_UNDEF                (0x0000U) /*!< @brief WPS undefined state */
#define NCM_WIFI_WPS_STATE_DISABLED             (0x0001U) /*!< @brief WPS disabled on Access point/Register */
#define NCM_WIFI_WPS_STATE_NOT_CONFIGURED       (0x0002U) /*!< @brief WPS not configured on Access point/Registrar */
#define NCM_WIFI_WPS_STATE_CONFIGURED           (0x0004U) /*!< @brief WPS configured on Access point/Registrar */


/*! @brief WPS PIN Type
 *  Indicates the WPS PIN type to register with a registrar using the constants @ref NCM_WIFI_WPS_PIN_TYPE_DEFAULT "NCM_WIFI_WPS_PIN_TYPE_*".
 *  @sa NCM_Wifi_RegistrarInfo_t, NCM_Wifi_Register_t
 */
typedef uint16_t NCM_Wifi_WPS_PinType_t;

#define NCM_WIFI_WPS_PIN_TYPE_DEFAULT               (0x0000U) /*!< @brief WPS PIN type Default, used for PIN based registration */
#define NCM_WIFI_WPS_PIN_TYPE_USER_SPECIFIED        (0x0001U) /*!< @brief WPS PIN type User Specified PIN */
#define NCM_WIFI_WPS_PIN_TYPE_MACHINE_SPECIFIED     (0x0002U) /*!< @brief WPS PIN type Machine specified */
#define NCM_WIFI_WPS_PIN_TYPE_REKEY                 (0x0003U) /*!< @brief WPS PIN type Re-key */
#define NCM_WIFI_WPS_PIN_TYPE_PUSH_BUTTON           (0x0004U) /*!< @brief WPS PIN type Push Button */
#define NCM_WIFI_WPS_PIN_TYPE_REGISTRAR_SPECIFIED   (0x0005U) /*!< @brief WPS PIN type Registrar Specified */


/*! @brief This structure holds the registrar information. */
typedef struct
{
    NCM_Wifi_WPS_PinType_t      wpsDevicePasswordType;  /*!< @brief Indicates the WPS device password type to be used to register with the AP/Registrar. This shall have one of the @ref @ref NCM_WIFI_WPS_PIN_TYPE_DEFAULT "NCM_WIFI_WPS_PIN_TYPE_*" constants */
    NCM_Wifi_WPS_ConfigMethod_t wpsConfigMethod;        /*!< @brief Indicates the WPS config method supported by AP/Registrar. This shall have one or more @ref NCM_WIFI_WPS_CONFIG_NOT_SUPPORTED "NCM_WIFI_WPS_CONFIG_*" constants */
    bool                        isUUID;                 /*!< @brief Indicates if AP UUID is available. UUID shall be available if AP supports dual band and Push button configuration is available in both bands.   */
    NCM_Wifi_UUID_t             UUID;                   /*!< @brief UUID of the AP, this is valid only if isUUID is 1*/
    NCM_Wifi_FrequencyBand_t    rfBands;                /*!< @brief Indicates the RF bands supported for Push Button configuration. This shall have one or more @ref NCM_WIFI_FREQUENCY_BAND_UNDEF "NCM_WIFI_FREQUENCY_BAND_*" constants */
} NCM_Wifi_RegistrarInfo_t;


/*! @brief This structure holds the WPS information of an Access point or Registrar. */
typedef struct
{
    NCM_Wifi_WPS_State_t        wpsState;           /*!< @brief Indicates if WPS is configured on the Access point/Registrar.  This shall be one of the @ref NCM_WIFI_WPS_STATE_UNDEF "NCM_WIFI_WPS_STATE_*" constants. */
    bool                        isAPLocked;         /*!< @brief If set to 1, AP shall not accept any new registrars to be added. If set to 0 AP shall accept new registrars to be added. */
    bool                        isRegistrarActive;  /*!< @brief Indicates if the registrar is activated to add new enrollee */
    NCM_Wifi_RegistrarInfo_t    wpsRegistrar;       /*!< @brief NCM_Wifi_WPSInfo_t structure containing registrar information. This is valid only if isRegistrarActive is 1 */
} NCM_Wifi_WPSInfo_t;


/*! @brief This structure holds information about a specific access point. */
typedef struct
{
    NCM_Wifi_Channel_t          primaryChannel;                            /*!< @brief Primary channel used by the access point. */
    NCM_Wifi_Standard_t         standards;                                 /*!< @brief The standard used by the access point. This shall be one or more of the @ref NCM_WIFI_STANDARD_UNDEF "NCM_WIFI_STANDARD_*" constants. */
    NCM_Wifi_OperatingMode_t    operatingMode;                             /*!< @brief The operation mode of the access point. This shall be one of the @ref NCM_WIFI_OPERATING_MODE_UNDEF "NCM_WIFI_OPERATING_MODE_*" constants. */
    NCM_Wifi_SignalLevel_t      rxSignalLevel;                             /*!< @brief The strength of the received signal. The value is monotonic and is higher for stronger signals. 0 = no-signal, 255 = maximum detectable signal.*/
    NCM_Wifi_Encryption_t       encryptions[NCM_WIFI_MAX_NUM_ENCRYPTIONS]; /*!< @brief Array of NCM_Wifi_Encryption_t structure containing the encryption details supported by the AP. */
    bool                        hasWpsInfo;                                /*!< @brief Indicates if WPS is supported by the access point. */
    NCM_Wifi_WPSInfo_t          wpsInfo;                                   /*!< @brief WPS information of the Access point. This is valid only if WPS is supported by AP and is indicated by the flag hasWpsInfo=1 */
    NCM_Wifi_RegulatoryDomain_t regulatoryDomain;                          /*!< @brief A NULL terminated string indicating the regulatory domain the AP is currently operating in. If the regulatory domain information is not available this field shall be NULL. */
} NCM_Wifi_AP_Information_t;


/*! @brief Power Levels which could be @ref NCM_WIFI_POWER_OFF of @ref NCM_WIFI_POWER_ON
 *  @sa NCM_Wifi_PowerControl(), NCM_Wifi_PowerGetState()
 */
typedef uint32_t NCM_Wifi_PowerState_t;

#define NCM_WIFI_POWER_OFF            (0x00000001U) /*!< @brief The wireless network interface is disabled and powered off. */
#define NCM_WIFI_POWER_ON             (0x00000002U) /*!< @brief The wireless network interface is enabled and powered on.*/

/*! @brief Structure containing MAC address 00:00:00:00:00:00. */
extern const NCM_Wifi_MacAddress_t ncm_wifi_bss_any;

#define NCM_WIFI_WEP64_KEY_LENGTH       (5U) /*!< @brief Indicates the WEP 64-bit key length in bytes */

/*! @brief Type used to store 40 bit WEP64 key */
typedef uint8_t NCM_Wifi_WEP64Key_t[NCM_WIFI_WEP64_KEY_LENGTH];

#define NCM_WIFI_WEP128_KEY_LENGTH      (13U) /*!< @brief Indicates the WEP128 Key length in bytes */

/*! @brief Type used to store 104 bit WEP128 key */
typedef uint8_t NCM_Wifi_WEP128Key_t[NCM_WIFI_WEP128_KEY_LENGTH];

#define NCM_WIFI_WPA_KEY_LENGTH     (32U) /*!< @brief Indicates the WPA key length in bytes */

/*! @brief Type used to store 256 bit WPA key */
typedef uint8_t NCM_Wifi_WPAKey_t[NCM_WIFI_WPA_KEY_LENGTH];

#define NCM_WIFI_MAX_NUM_WEP_KEYS       (4U) /*!< @brief Indicates the maximum number of WEP keys that can be simultaneously configured on the wireless interface. */

#define NCM_WIFI_WPA_ASCII_KEY_LENGTH   (64U) /*!< @brief Indicates the WPA ascii key length in bytes, including the NULL termination. */

/*! @brief Type used to store an ASCII WPA passphrase of length from 8 to 63 characters. */
typedef uint8_t NCM_Wifi_WPA_AsciiKey_t[NCM_WIFI_WPA_ASCII_KEY_LENGTH];

/*! @brief Structure used to store the WPA passphrase. */
typedef struct
{
    uint8_t length;
    NCM_Wifi_WPA_AsciiKey_t key;
} NCM_WiFi_WPAPassphrase_t;


/*! @brief The encryption structure to use for the connection to the access point. */
typedef struct
{
    NCM_Wifi_EncryptionType_t encryptionType;                       /*!< @brief  One of the supported @ref NCM_WIFI_ENCRYPTION_UNDEF "NCM_WIFI_ENCRYPTION_*" modes retrieved by capabilities query. */
    union
    {
        struct
        {
            NCM_Wifi_WEP_AuthAlgorithm_t         authAlg;           /*!< @brief  WEP authentication algorithm to use. This shall take one of @ref NCM_WIFI_WEP_AUTH_ALG_OPEN "NCM_WIFI_WEP_AUTH_ALG_*" constants */
            uint8_t         defaultKeyIndex;                        /*!< @brief  Specifies the default key index to store and use for WEP64 encryption. */
            NCM_Wifi_WEP64Key_t   key[NCM_WIFI_MAX_NUM_WEP_KEYS];   /*!< @brief  Contains the array of WEP64 Keys that can be simultaneously configured. */
        } WEP64;                                                /*!< @brief Contains the WEP64 information. */
        struct
        {
            NCM_Wifi_WEP_AuthAlgorithm_t         authAlg;           /*!< @brief  WEP authentication algorithm to use. This shall take one of @ref NCM_WIFI_WEP_AUTH_ALG_OPEN "NCM_WIFI_WEP_AUTH_ALG_*" constants */
            uint8_t         defaultKeyIndex;                        /*!< @brief  Specifies the default key index to store and use for WEP128 encryption. */
            NCM_Wifi_WEP128Key_t   key[NCM_WIFI_MAX_NUM_WEP_KEYS];  /*!< @brief  Contains the array of WEP128 Keys that can be simultaneously configured. */
        } WEP128;                                               /*!< @brief Contains the WEP128 information. */
        struct
        {
            bool        isAscii;
            union
            {
                NCM_Wifi_WPAKey_t PSK;                                  /*!< @brief  Specifies the pre-shared binary WPA key. Valid if encryptionType is one of the @ref NCM_WIFI_ENCRYPTION_WPA "NCM_WIFI_ENCRYPTION_WPA*" modes.*/
                NCM_WiFi_WPAPassphrase_t passphrase;
            } u;                                                    /*!< @brief Union of @ref PSK or @ref passphrase. */
        } WPA;                                                  /*!< @brief Contains the WPA information. */
    } u;                                                    /*!< @brief Union of @ref WEP64, @ref WEP128 or @ref WPA. */
} NCM_Wifi_Connect_t;



/***************************************************************************
 *          General
 ***************************************************************************/

/* WiFi Capability Bits
 *  The WiFi interface capability bits definitions cover all the known capabilities
 *  for a wireless network interface. The values are all defined using a single bit
 *  in a 32-bit cell, to allow combinations to be made.
 */

#define NCM_WIFI_FEATURE_ACL                            (0x00000001U) /*!< @brief If this flag is set, this wireless network interface supports MAC address based access control when the wireless network interface is configured in AP mode. */
#define NCM_WIFI_FEATURE_DENIED_LIST                    (0x00000002U) /*!< @brief If this flag is set, this wireless network interface supports retrieving a list of MAC address of the STA for which association request is denied due to access control restriction can be retrieved. */
#define NCM_WIFI_FEATURE_UUID_AVAILABLE                 (0x00000004U) /*!< @brief If this flag is set, this wireless network interface generates UUID and is available in the capabilities structure. */
#define NCM_WIFI_FEATURE_ESTIMATED_SCAN_TIME            (0x00000008U) /*!< @brief If this flag is set, this wireless network interface shall provide an estimated time for scanning operation to complete. */
#define NCM_WIFI_FEATURE_ESTIMATED_CONNECT_TIME         (0x00000010U) /*!< @brief If this flag is set, this wireless network interface shall provide an estimated time for connection operation to complete. */
#define NCM_WIFI_FEATURE_STA_CONFIGURATION              (0x00010000U) /*!< @brief If this flag is set, this wireless network interface shall provide the functions to configure and retrieve current status. */
#define NCM_WIFI_FEATURE_CONNECTION_CONTROL             (0x00020000U) /*!< @brief If this flag is set, this wireless network interface shall provide the functions to control connection operations. */
#define NCM_WIFI_FEATURE_SCANNING_CONTROL               (0x00040000U) /*!< @brief If this flag is set, this wireless network interface shall provide the functions for scanning operations. */
#define NCM_WIFI_FEATURE_STAT_INFO                      (0x00080000U) /*!< @brief If this flag is set, this wireless network interface shall provide the functions to retrieve statistics and information about a specific AP. */
#define NCM_WIFI_FEATURE_POWER_CONTROL                  (0x00100000U) /*!< @brief If this flag is set, this wireless network interface shall provide the functions for power control. */
#define NCM_WIFI_FEATURE_EVENTS                         (0x00200000U) /*!< @brief If this flag is set, this wireless network interface shall generate events. */
#define NCM_WIFI_FEATURE_RESET_DEFAULT_SETTINGS         (0x00400000U) /*!< @brief If this flag is set, this wireless network interface shall provide the function to reset the factory settings. */

/*! @brief Define the capabilities of the wireless network interface.
 *  @sa NCM_Wifi_GetCapabilities()
 */
typedef struct
{
    NCM_Wifi_Standard_t wifiStandards;              /*!< @brief Identifies the WiFi standards supported. This shall contain one or more of @ref NCM_WIFI_STANDARD_UNDEF "NCM_WIFI_STANDARD_*" constants. */
    NCM_Wifi_OperatingMode_t operatingModes;        /*!< @brief Identifies the operating modes the supported by the wireless network interface. This shall contain one or more of @ref NCM_WIFI_OPERATING_MODE_UNDEF "NCM_WIFI_OPERATING_MODE_*" constants. */
    NCM_Wifi_EncryptionType_t encryptionTypes;      /*!< @brief Identifies the types of encryption the interface supports. This shall be a bitmask containing one or more of the @ref NCM_WIFI_ENCRYPTION_UNDEF "NCM_WIFI_ENCRYPTION_*" constants. */
    NCM_Wifi_FrequencyBand_t frequencyBands;        /*!< @brief Identifies the frequency bands the interface supports. This shall be a bitmask containing one or more of the @ref NCM_WIFI_FREQUENCY_BAND_UNDEF "NCM_WIFI_FREQUENCY_BAND_*" constants. */
    NCM_Wifi_WPS_ConfigMethod_t wpsConfigMethods;   /*!< @brief Identifies the WPS config method the interface supports. This shall be a bitmask containing one or more of @ref NCM_WIFI_WPS_CONFIG_NOT_SUPPORTED "NCM_WIFI_WPS_CONFIG_*" constants. */
    uint32_t features;              /*!< @brief Bitfield where one or more @ref NCM_WIFI_FEATURE_ACL "NCM_WIFI_FEATURE_*" named bits are set to indicate the features supported by this wireless network device. */
    uint8_t numWEP64KeysSupported;  /*!< @brief Indicates the maximum number of WEP 64 keys that can be simultaneously configured on the Wireless interface. */
    uint8_t numWEP128KeysSupported; /*!< @brief Indicates the maximum number of WEP 128 keys that can be simultaneously configured on the Wireless interface. */
    NCM_Wifi_UUID_t UUID;           /*!< @brief UUID of the Wireless network interface. This is valid only if @ref NCM_WIFI_FEATURE_UUID_AVAILABLE flag is set in features. */
    NCM_Time_t estimatedScanTime;   /*!< @brief This provides an estimated scanning time of the wireless network interface in seconds.
                                                This is valid only if @ref NCM_WIFI_FEATURE_ESTIMATED_SCAN_TIME bit is set in features flag. */
    NCM_Time_t estimatedConnectTime; /*!< @brief This provides an estimated connection time of the wireless network interface in seconds.
                                                 This is valid only if @ref NCM_WIFI_FEATURE_ESTIMATED_CONNECT_TIME bit is set in features flag. */
} NCM_Wifi_Capabilities_t;

/*!
 * @brief Get the capabilities of a wireless network interface.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] capabilites   Capabilities of the Wifi interface.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *      uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *      uint32_t l_numInterfacesReturned = 0U;
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_Interface_t l_interfaces[K_NCM_TEST_INTERFACES_MAX_NB];
 *
 *      l_status = NCM_IF_GetInterfaces(sess, l_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned,l_accessMethodFilter);
 *      if( l_status == NCM_STATUS_OK )
 *      {
 *          uint32_t l_i = 0U;
 *          NCM_Wifi_Capabilities_t l_capa;
 *          NCM_Wifi_InterfaceConfig_t l_iface_config;
 *
 *          for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *          {
 *              l_status = NCM_Wifi_InterfaceGetConfig(sess, l_interfaces[l_i].name, &l_iface_config);
 *              if ( NCM_STATUS_OK == l_status )
 *              {
 *                  NCM_TESTS_LOG_INFO(("The interface \"%s\" supports the service Wifi.",
 *                                      l_interfaces[l_i].name));
 *                  break;
 *              }
 *          }
 *          l_status = NCM_Wifi_GetCapabilities( sess,
 *                          l_interfaces[l_i].name,
 *                          &l_capa);
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_GetCapabilities(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_Capabilities_t * capabilites);


/*! @brief Defines the configuration parameter to be set on wireless network interface.
  * @sa NCM_Wifi_InterfaceGetConfig()
 */
typedef struct
{
    NCM_Wifi_OperatingMode_t    operatingMode;      /*!< @brief The operating mode to be set on wireless network interface. */
    NCM_Wifi_RegulatoryDomain_t regulatoryDomain;   /*!< @brief NULL terminated string representing the regulatory domain to be set on wireless network interface.*/
} NCM_Wifi_InterfaceConfig_t;



/*!
 * @brief  Get the current configuration of the wireless network interface.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] interfaceConfig   config of the Wifi interface.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      NCM_Wifi_InterfaceConfig_t l_iface_config;
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      memset(&l_iface_config, 0U, sizeof(l_iface_config));
 *
 *      l_status = NCM_Wifi_InterfaceGetConfig(sess, interface.name, &l_iface_config);
 *      if ( NCM_STATUS_OK == l_status )
 *      {
 *          NCM_TESTS_LOG_INFO(("The interface \"%s\" supports the service Wifi.",
 *                                      interface.name));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_InterfaceGetConfig(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_InterfaceConfig_t * interfaceConfig);

/*!
 * @brief  Reset the wireless network interface configuration to set the default values.
 * This function requires to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      l_status = NCM_Wifi_ResetDefaultSettings(sess, interface.name);
 *      if ( NCM_STATUS_OK == l_status )
 *      {
 *          NCM_TESTS_LOG_INFO(("Default settings were correcly set on Wifi iface \"%s\",
 *                                      interface.name));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_ResetDefaultSettings(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName);


/***************************************************************************
 *          Scanning
 ***************************************************************************/

/*! @brief  Contain access point identification and access point scan information data structures.
 *  @sa NCM_Wifi_ScanRetrieveResults()
 */
typedef struct
{
    NCM_Wifi_AP_t               AP;         /*!< @brief  Structure identifying the Access Point */
    NCM_Wifi_AP_Information_t   APInfo;     /*!< @brief  Structure containing information about the Access Point. */
} NCM_Wifi_ScanInfo_t;



/*!
 * @brief  Start scanning for access points.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[in]  band          Bitfield where zero or more of the @ref NCM_WIFI_FREQUENCY_BAND_UNDEF "NCM_WIFI_FREQUENCY_BAND_*" constants are set to restrict scanning to those bands only. The values set shall be chosen from those reported as available in the frequencyBands member of capabilities. If this field is @ref NCM_WIFI_FREQUENCY_BAND_UNDEF then scanning is unrestricted.
 *
 * @retval #NCM_STATUS_OK                    The scanning started successfully.
 * @retval #NCM_STATUS_FAILURE               Internal failure.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  Call to @p NCM_Wifi_InterfaceGetConfig was done and the operatingMode is @ref NCM_WIFI_OPERATING_MODE_MANAGED
 * @pre  The specified wireless network interface is not powered off.
 * @pre  No scan is currently in progress.
 *
 * @see NCM_Wifi_AbortScanRequest(),NCM_Wifi_ScanRetrieveResults()
 */
SYSTEM_STATUS NCM_Wifi_ScanRequest(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_FrequencyBand_t    band);


/*!
 * @brief  Cancel a scan operation that is already initiated and in progress.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 *
 * @retval #NCM_STATUS_OK                    The scan was stopped with success.
 * @retval #NCM_STATUS_FAILURE               Internal failure.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  Call to @p NCM_Wifi_InterfaceGetConfig was done and the operatingMode is @ref NCM_WIFI_OPERATING_MODE_MANAGED
 * @pre  The specified wireless network interface is not powered off.
 * @pre  A scan operation was previously requested.
 *
 * @see NCM_Wifi_ScanRequest(), NCM_Wifi_ScanRetrieveResults()
 */
SYSTEM_STATUS NCM_Wifi_AbortScanRequest(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName);


/*!
 * @brief  Get the scan result entries to read when scanning is in progress or has completed.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] scanInfo      Array of structures containing information about the Access Points.
 * @param[in]  numScanInfo   Number of expected Access Points information structures.
 * @param[out] numScanInfoReturned Number of returned Access Points information structures.
 *
 * @retval #NCM_STATUS_OK                    The scan result was retrieved with success.
 * @retval #NCM_STATUS_FAILURE               Internal failure.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_OVERFLOW              The result has overflowed.
 *                                           This will typically be due to the array being too small to fit all the information into.
 *
 * @pre  Call to @p NCM_Wifi_InterfaceGetConfig was done and the operatingMode is @ref NCM_WIFI_OPERATING_MODE_MANAGED
 * @pre  The specified wireless network interface is not powered off.
 * @pre  A scan operation was previously requested.
 *
 * @see NCM_Wifi_ScanRequest(), NCM_Wifi_AbortScanRequest()
 */
SYSTEM_STATUS NCM_Wifi_ScanRetrieveResults(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_ScanInfo_t   * scanInfo,
                        uint32_t                numScanInfo,
                        uint32_t              * numScanInfoReturned);



/***************************************************************************
 *          Statistics and Data
 ***************************************************************************/

/*!
 * @brief  Retrieve the information for the specified access point.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  AP            The requested access point identified by its BSSID.
 *                           If BSSID is "any", the SSID is used instead.
 * @param[out] APInfo        The access point information.
 *
 * @retval #NCM_STATUS_OK                    The access point info was returned with success.
 * @retval #NCM_STATUS_FAILURE               Internal failure.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  Call to @p NCM_Wifi_InterfaceGetConfig was done and the operatingMode is @ref NCM_WIFI_OPERATING_MODE_MANAGED
 * @pre  The specified wireless network interface is not powered off.
 */
SYSTEM_STATUS NCM_Wifi_GetAccessPointInfo(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_AP_t   * AP,
                        NCM_Wifi_AP_Information_t * APInfo);


/***************************************************************************
 *          Wifi Station Management
 ***************************************************************************/

/*!
 * @brief  Set the configuration to connect to a specified access point.
 * This function requires to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out]  AP           informations to identify a specific access point
 * @param[out]  encryption   structure to use for the connection to the access point
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 * @pre  Call to @p NCM_Wifi_InterfaceGetConfig was done and the operatingMode is @ref NCM_WIFI_OPERATING_MODE_MANAGED
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_Wifi_AP_t l_AP;
 *      NCM_Wifi_Connect_t  l_connect;
 *
 *      memset(&l_connect, 0U, sizeof(l_connect));
 *      l_connect.encryptionType = NCM_WIFI_ENCRYPTION_WPA;
 *
 *      memset(&l_AP, 0U, sizeof(l_AP));
 *      l_AP.BSSID = ncm_wifi_bss_any;
 *      memcpy(&l_AP.SSID, "WIFI_AP_THIRD_PARTY", strlen("WIFI_AP_THIRD_PARTY"));
 *
 *      l_status = NCM_Wifi_SetConnectionConfig( sess, interface.name, l_AP, l_connect);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to set Wifi connection config on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_SetConnectionConfig(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_AP_t   * AP,
                        const NCM_Wifi_Connect_t * connectionKey);


/*! @brief  Connection Status. One of the constants @ref NCM_WIFI_CONNECTION_STATUS_DISCONNECTED "NCM_WIFI_CONNECTION_STATUS_*"
 *  @sa NCM_Wifi_GetConnectionStatus()
 */
typedef uint32_t NCM_Wifi_ConnectionStatus_t;

#define NCM_WIFI_CONNECTION_STATUS_DISCONNECTED             (0x00000001U) /*!< @brief  The wireless network interface is not connected. */
#define NCM_WIFI_CONNECTION_STATUS_CONNECTED                (0x00000002U) /*!< @brief  The wireless network interface is connected to the access point. */
#define NCM_WIFI_CONNECTION_STATUS_CONNECTING               (0x00000003U) /*!< @brief  The wireless network interface is connected to the access point. */
#define NCM_WIFI_CONNECTION_STATUS_FAILED                   (0x00000004U) /*!< @brief  The wireless network interface failed to connect to the access point. */



/*!
 * @brief  Retrieve the current connection configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out]  AP           informations to identify a specific access point
 * @param[out]  encryption   structure to use for the connection to the access point
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  Call to @p NCM_Wifi_InterfaceGetConfig was done and the operatingMode is @ref NCM_WIFI_OPERATING_MODE_MANAGED
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_Wifi_AP_t l_AP;
 *      NCM_Wifi_Connect_t  l_connect;
 *
 *      memset(&l_connect, 0U, sizeof(l_connect)); *
 *      memset(&l_AP, 0U, sizeof(l_AP));
 *
 *      l_status = NCM_Wifi_GetConnectionConfig( sess, interface.name, l_AP, l_connect);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to set Wifi connection config on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_GetConnectionConfig(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_AP_t * AP,
                        NCM_Wifi_Connect_t * connectionKey);

/*!
 * @brief  Retrieve the status of the current connection.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out]  connectionStatus    The current connection status of the wireless interface. This shall contain one of @ref NCM_WIFI_CONNECTION_STATUS_DISCONNECTED "NCM_WIFI_CONNECTION_STATUS_*" constants.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  Call to @p NCM_Wifi_InterfaceGetConfig was done and the operatingMode is @ref NCM_WIFI_OPERATING_MODE_MANAGED
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_Wifi_ConnectionStatus_t l_connectionStatus;
 *
 *      memset(&l_connect, 0U, sizeof(l_connect)); *
 *      memset(&l_AP, 0U, sizeof(l_AP));
 *
 *      l_status = NCM_Wifi_GetConnectionStatus( sess, interface.name, &l_connectionStatus);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to Get Wifi connection status on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_GetConnectionStatus(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_ConnectionStatus_t * connectionStatus);




#define NCM_WIFI_MAX_PASSPHRASE_LENGTH  (65U) /*!< @brief  Maximum length of a passphrase string, including 0 terminator. */

/*! @brief  Passphrase string. Format must be:
 * @li For WEP64 encryption: 5 case-sensitive characters, or 10 hexadecimal [0-9, A-F] case-insensitive characters.
 * @li For WEP128 encryption: 13 case-sensitive characters, or 26 hexadecimal [0-9, A-F] case-insensitive characters.
 * @li For WPA/WPA2 encryption: 8-63 case-sensitive characters, or 64 hexadecimal [0-9, A-F] case-insensitive characters.
 */
typedef char NCM_Wifi_Passphrase_t[NCM_WIFI_MAX_PASSPHRASE_LENGTH];


/*!
 * @brief  Set the connection passphrase.
 * This function requires to open a configuration.
 *
 * @param[in]   sessionHandle   Session Handle.
 * @param[in]   ifName          Interface name.
 * @param[in]   passphrase      Passphrase. The format must correspond to the previously set encryption.
 *
 * @retval #NCM_STATUS_OK                    The @p passphrase has been set with success.
 * @retval #NCM_STATUS_FAILURE               Setting the @p passphrase  has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 * @pre  The encryption type must have been previously configured.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_Wifi_AP_t l_AP;
 *      NCM_Wifi_Connect_t  l_connect;
 *
 *      memset(&l_connect, 0U, sizeof(l_connect));
 *      l_connect.encryptionType = NCM_WIFI_ENCRYPTION_WPA;
 *
 *      memset(&l_AP, 0U, sizeof(l_AP));
 *      l_AP.BSSID = ncm_wifi_bss_any;
 *      memcpy(&l_AP.SSID, "WIFI_AP_THIRD_PARTY", strlen("WIFI_AP_THIRD_PARTY"));
 *
 *      l_status = NCM_Wifi_SetConnectionConfig( sess, interface.name, l_AP, l_connect);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to set Wifi connection config on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *
 *      l_status = NCM_Wifi_SetConnectionPassphrase( sess, interface.name, "my_WPA_password");
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to set Wifi connection passphrase on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_SetConnectionPassphrase(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        const NCM_Wifi_Passphrase_t passphrase);



/*!
 * @brief  Get the connection passphrase.
 *
 * @param[in]   sessionHandle   Session Handle.
 * @param[in]   ifName          Interface name.
 * @param[in]   passphrase      Returned passphrase.
 *
 * @retval #NCM_STATUS_OK                    The @p passphrase has been set with success.
 * @retval #NCM_STATUS_FAILURE               Setting the @p passphrase  has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_Wifi_AP_t l_AP;
 *      NCM_Wifi_Connect_t  l_connect;
 *      NCM_Wifi_Passphrase_t l_passphrase;
 *
 *      memset(&l_connect, 0U, sizeof(l_connect));
 *      l_connect.encryptionType = NCM_WIFI_ENCRYPTION_WPA;
 *
 *      memset(&l_AP, 0U, sizeof(l_AP));
 *      l_AP.BSSID = ncm_wifi_bss_any;
 *      memcpy(&l_AP.SSID, "WIFI_AP_THIRD_PARTY", strlen("WIFI_AP_THIRD_PARTY"));
 *
 *      l_status = NCM_Wifi_SetConnectionConfig( sess, interface.name, l_AP, l_connect);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to set Wifi connection config on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *
 *      l_status = NCM_Wifi_SetConnectionPassphrase( sess, interface.name, "my_WPA_password");
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to set Wifi connection passphrase on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *
 *      l_status = NCM_Wifi_GetConnectionPassphrase( sess, interface.name, l_passphrase);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to get Wifi connection passphrase on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_GetConnectionPassphrase(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        NCM_Wifi_Passphrase_t       passphrase);



/***************************************************************************
 *          Connection
 ***************************************************************************/


/***************************************************************************
 *          Power Management
 ***************************************************************************/


/*!
 * @brief  Put the specified wireless network interface into the specified power state.
 * This function requires to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[in] powerState    ON/OFF
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface, uint32_t *powerState)
 *  {
 *      SYSTEM_STATUS l_status;
 *      (void)NCM_CONFIG_OpenConfiguration(sess, NCM_CONFIG_CURRENT);
 *
 *      l_status = NCM_Wifi_PowerControl (sess, interface.name, *powerState);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to set Wifi power control on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_PowerControl (
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_PowerState_t   powerState);


/*!
 * @brief  Get the current power state of the wireless interface.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] powerState    ON/OFF
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface, uint32_t *powerState)
 *  {
 *      SYSTEM_STATUS l_status;
 *      (void)NCM_CONFIG_OpenConfiguration(sess, NCM_CONFIG_CURRENT);
 *
 *      l_status = NCM_Wifi_PowerGetState (sess, interface.name, powerState);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to Get Wifi power control on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_PowerGetState (
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_PowerState_t * powerState);


/***************************************************************************
 *          WPS Registration
 ***************************************************************************/

#define NCM_WIFI_WPS_MAX_DEVICE_PWD_LENGTH (8U) /*!< @brief Indicates the maximum device password length in bytes. */

/*! @brief Wifi password.
  * @sa NCM_Wifi_Register_t, NCM_Wifi_AP_WPSConfig_t, NCM_Wifi_WPS_GenerateDevPwd()
 */
typedef uint8_t NCM_Wifi_DevicePwd_t[NCM_WIFI_WPS_MAX_DEVICE_PWD_LENGTH];

/*! @brief Contain WPS register information.
  * @sa NCM_Wifi_WPS_InitiateRegistration()
 */
typedef struct
{
    NCM_Wifi_UUID_t             UUID;                   /*!< @brief  set a custom UUID or zero if default value */
    NCM_Wifi_WPS_ConfigMethod_t deviceConfigMethod;     /*!< @brief  Identifies the WPS Config method to be used. This shall take one or more of the @ref NCM_WIFI_WPS_CONFIG_NOT_SUPPORTED "NCM_WIFI_WPS_CONFIG_*" constants */
    NCM_Wifi_WPS_PinType_t      devicePwdType;          /*!< @brief  Identifies the device password type. This shall be one of the @ref @ref NCM_WIFI_WPS_PIN_TYPE_DEFAULT "NCM_WIFI_WPS_PIN_TYPE_*" constants */
    NCM_Wifi_DevicePwd_t        devicePwd;              /*!< @brief  Identifies the password of the device */
    uint8_t                     devicePwdLength;        /*!< @brief  length of the device pwd */
} NCM_Wifi_Register_t;

/*! @brief Contain WPS register information.
  * @sa NCM_Wifi_WPS_InitiateRegistration_Ex()
 */
typedef struct 
{ 
    NCM_Wifi_UUID_t             UUID;                   /*!< @brief  set a custom UUID or zero if default value */
    NCM_Wifi_WPS_ConfigMethod_t deviceConfigMethod;     /*!< @brief  Identifies the WPS Config method to be used. This shall take one or more of the @ref NCM_WIFI_WPS_CONFIG_NOT_SUPPORTED "NCM_WIFI_WPS_CONFIG_*" constants */
    NCM_Wifi_WPS_PinType_t      devicePwdType;          /*!< @brief  Identifies the device password type. This shall be one of the @ref @ref NCM_WIFI_WPS_PIN_TYPE_DEFAULT "NCM_WIFI_WPS_PIN_TYPE_*" constants */
    NCM_Wifi_DevicePwd_t        devicePwd;              /*!< @brief  Identifies the password of the device */
    uint8_t                     devicePwdLength;        /*!< @brief  length of the device pwd */
    NCM_Wifi_SSID_t             SSID;                   /*!< @brief SSID of the Access point */
} NCM_Wifi_Register_Ex_t;


/*! @brief Wifi Credentials.
 * @sa NCM_Wifi_WPS_GetCredentials()
 */
typedef struct
{
    NCM_Wifi_AP_t       AP;                 /*!< @brief  Access Point information to received from Registrar/AP */
    NCM_Wifi_Connect_t  connectionKey;      /*!< @brief  The encryption details for the connection */
} NCM_Wifi_Credentials_t;


/*!
 * @brief  Initiate WPS registration process, this is an asynchronous call.
 * @ Deprecated use  NCM_Wifi_WPS_InitiateRegistration_Ex instead
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] registerInfo  Contain WPS register information
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre call to @p NCM_Wifi_GetCapabilities was done and wpsConfigMethods are available
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface, NCM_Wifi_Capabilities_t capa)
 *  {
 *      SYSTEM_STATUS l_status;
 *
 *      NCM_Wifi_Register_t l_registerInfo;
 *
 *      if( (capa.wpsConfigMethods & NCM_WIFI_WPS_CONFIG_PUSH_BUTTON) == NCM_WIFI_WPS_CONFIG_PUSH_BUTTON)
 *      {
 *          NCM_TESTS_LOG_INFO(("WPS Push Button not supported on interface %s",
 *                                      interface.name));
 *          return;
 *      }
 *
 *      memset(&l_registerInfo, 0U, sizeof(NCM_Wifi_Register_t));
 *      memcpy(&l_registerInfo.UUID, 0U, sizeof(ll_registerInfo.UUID));
 *      l_registerInfo.deviceConfigMethod = NCM_WIFI_WPS_CONFIG_PUSH_BUTTON;
 *      l_registerInfo.devicePwdType = NCM_WIFI_WPS_PIN_TYPE_PUSH_BUTTON;
 *
 *      l_status = NCM_Wifi_WPS_InitiateRegistration(sess, interface.name,&l_registerInfo);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to initiate Wifi WPS registration on iface %s with %#x",
 *                                      interface].name, l_status));
 *      }
 *
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_WPS_InitiateRegistration(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_Register_t * registerInfo);


/*!
 * @brief  Initiate WPS registration process with SSID, 
    The client may supply a null SSID, consisting of a single '\0' character, indicating that the SSID field is to be ignored.
    this is an asynchronous call.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] registerInfo  Contain WPS register information
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre call to @p NCM_Wifi_GetCapabilities was done and wpsConfigMethods are available
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface, NCM_Wifi_Capabilities_t capa)
 *  {
 *      SYSTEM_STATUS l_status;
 *
 *      NCM_Wifi_Register_Ex l_registerInfoEx;
 *
 *      if( (capa.wpsConfigMethods & NCM_WIFI_WPS_CONFIG_PUSH_BUTTON) == NCM_WIFI_WPS_CONFIG_PUSH_BUTTON)
 *      {
 *          NCM_TESTS_LOG_INFO(("WPS Push Button not supported on interface %s",
 *                                      interface.name));
 *          return;
 *      }
 *
 *      memset(&l_registerInfo, 0U, sizeof(NCM_Wifi_Register_t));
 *      memcpy(&l_registerInfo.UUID, 0U, sizeof(ll_registerInfo.UUID));
 *      l_registerInfo.deviceConfigMethod = NCM_WIFI_WPS_CONFIG_PUSH_BUTTON;
 *      l_registerInfo.devicePwdType = NCM_WIFI_WPS_PIN_TYPE_PUSH_BUTTON;
 *      strncpy(l_registerInfoEx.SSID,  "NetworkSSID", NCM_WIFI_MAX_SSID_LENGTH);
 *
 *      l_status = NCM_Wifi_WPS_InitiateRegistration_Ex(sess, interface.name,&l_registerInfo);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to initiate Wifi WPS registration on iface %s with %#x",
 *                                      interface].name, l_status));
 *      }
 *
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_WPS_InitiateRegistration_Ex(
                                                    NCM_SESSION_Handle_t sessionHandle, 
                                                    const NCM_IF_Name_t ifName, 
                                                    const NCM_Wifi_Register_Ex_t *registerInfoEx);



/*!
 * @brief  Cancel a previously initiated WPS Registration request.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre call to @p NCM_Wifi_GetCapabilities was done and wpsConfigMethods are available
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface, NCM_Wifi_Capabilities_t capa)
 *  {
 *      SYSTEM_STATUS l_status;
 *
 *
 *      if( g_capa.wpsConfigMethods  == 0)
 *      {
 *          NCM_TESTS_LOG_INFO(("WPS not supported on interface %s",
 *                                      l_interfaces[l_i].name));
 *          return;
 *      }
 *
 *
 *      l_status = NCM_Wifi_WPS_CancelRegistration(sess, interface.name,&l_registerInfo);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to cancel Wifi WPS registration on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_WPS_CancelRegistration(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName);


/*!
 * @brief  Retrieve Access Point credentials after successful registration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] credentials   Wifi Credentials from the Access Point
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre call to @p NCM_Wifi_GetCapabilities was done and wpsConfigMethods are available
 * @pre call to @p NCM_Wifi_WPS_InitiateRegistration was done
 * @pre Wifi asynchronous call to NCM_Wifi_WPS_InitiateRegistration generated NCM_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status;
 *      NCM_Wifi_Credentials_t l_credentials;
 *
 *      l_status = NCM_Wifi_WPS_GetCredentials(sess, interface.name,&l_credentials);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to get Wifi Credentials on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_WPS_GetCredentials(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_Credentials_t * credentials);

/*!
 * @brief  This API generates an 8 byte device password.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] devicePwd     device password
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Wifi_DevicePwd_t * devicePwd)
 *  {
 *      if( g_iface_config.operatingMode == NCM_WIFI_OPERATING_MODE_MANAGED)
 *      {
 *          (void)NCM_Wifi_WPS_GenerateDevPwd( sess, g_wifi_interface.name, devicePwd);
 *      }
 *  }
 * @endcode
 */
SYSTEM_STATUS NCM_Wifi_WPS_GenerateDevPwd(
                        NCM_SESSION_Handle_t  sessionHandle,
                        const NCM_IF_Name_t   ifName,
                        NCM_Wifi_DevicePwd_t  devicePwd);


/***************************************************************************
 *          WiFi Access Point Management
 ***************************************************************************/

/*! @brief  WPS Configuration of the Wifi AP.
 *  @sa NCM_Wifi_AP_Config_t
 */
typedef struct
{
    NCM_Wifi_WPS_ConfigMethod_t wpsConfigMethods;   /*!< @brief  WPS Config method to be supported by AP. This shall be one or more of @ref NCM_WIFI_WPS_CONFIG_NOT_SUPPORTED "NCM_WIFI_WPS_CONFIG_*" constants.
If WPS is not supported then this value shall be set to @ref NCM_WIFI_WPS_CONFIG_NOT_SUPPORTED and rest of the fields in this structure shall be ignored. */
    NCM_Wifi_WPS_State_t        wpsState;           /*!< @brief  Initialize the WPS state of the access point. This shall be one of @ref NCM_WIFI_WPS_STATE_UNDEF "NCM_WIFI_WPS_STATE_*" constants */
    bool                        isAPLocked;         /*!< @brief  If set to 1, AP shall not accept and new registrars to be added. If set to 0 AP shall accept new registrars to be added. */
    NCM_Wifi_UUID_t             UUID;               /*!< @brief  set a custom UUID or zero if default value */
    uint8_t                     deviceName[32];     /*!< @brief  User friendly name of Access point. */
    NCM_Wifi_DevicePwd_t        apPin;              /*!< @brief  AP PIN to enrol new registrars */
    uint8_t                     apPinLength;        /*!< @brief  Length of the AP PIN. */
} NCM_Wifi_AP_WPSConfig_t;


/*! @brief  Wifi AP Configuration.
 * @sa  NCM_Wifi_AP_SetConfig(), NCM_Wifi_AP_GetConfig()
 */
typedef struct
{
    NCM_Wifi_Standard_t         apStandard;         /*!< @brief  WiFi Standards to be supported on the AP. This shall be one or more of @ref NCM_WIFI_STANDARD_UNDEF "NCM_WIFI_STANDARD_*" constants. */
    NCM_Wifi_SSID_t             apSSID;             /*!< @brief  SSID of the Access point */
    NCM_Wifi_Channel_t          apChannel;          /*!< @brief  Channel to be used by AP */
    bool                        apBroadcastSSID;    /*!< @brief  If set to 0, AP shall not broadcast SSID. If set to 1 AP shall broadcast SSID. */
    NCM_Wifi_Encryption_t       apEncryption;       /*!< @brief  Encryption configuration to be supported by AP.
    Based of the encryption type client can refer to Table 5 to identify the list of supported cipher and authentication suites to pass in this structure. */
    NCM_Wifi_Connect_t          apConnectionKey;    /*!< @brief  Credential information for AP */
    NCM_Wifi_AP_WPSConfig_t     apWPSConfig;        /*!< @brief  WPS configuration for AP */
} NCM_Wifi_AP_Config_t;



/*!
 * @brief  Configure the Wireless interface Access Point parameters
 * This function requires to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] devicePwd     device password
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 * @pre  Call to @p NCM_Wifi_GetCapabilities was done and device is a Wifi Access Point
 * @pre  Preferably call to @p NCM_Wifi_AP_GetConfig in order to start changes with current config
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Wifi_AP_Config_t * config)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      if( g_iface_config.operatingMode == NCM_WIFI_OPERATING_MODE_MANAGED)
 *      {
 *          NCM_TESTS_LOG_WARN(("can't call NCM_Wifi_AP_SetConfig because the device is a Wifi Station"));
 *          return;
 *      }
 *      l_status = NCM_Wifi_AP_SetConfig( sess, g_interface.name, config);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to Set Wifi AP config on interface %s with %#x",
 *                                      g_interface.name, l_status));
 *      }
 *
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_AP_SetConfig(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_AP_Config_t * config);


/*!
 * @brief  Get the Wireless interface Access Point parameters.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] devicePwd     device password
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre call to @p NCM_Wifi_GetCapabilities was done and device is a Wifi Access Point
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Wifi_AP_Config_t * config)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      if( g_iface_config.operatingMode == NCM_WIFI_OPERATING_MODE_MANAGED)
 *      {
 *          NCM_TESTS_LOG_WARN(("can't call NCM_Wifi_AP_SetConfig because the device is a Wifi Station"));
 *          return;
 *      }
 *      l_status = NCM_Wifi_AP_GetConfig( sess, g_interface.name, config);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to Set Wifi AP config on interface %s with %#x",
 *                                      g_interface.name, l_status));
 *      }
 *
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_Wifi_AP_GetConfig(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_AP_Config_t * config);


/*!
 * @brief  Retrieves the associated device?s MAC address.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName               Interface name.
 * @param[out] addr                 MAC address array of paired Wifi Stations
 * @param[in]  numDevices           number of expected Wifi associated devices
 * @param[out] numDevicesReturned   pointer to the number of WiFi devices associated with the AP.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre call to @p NCM_Wifi_GetCapabilities was done and device is a Wifi Access Point
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Wifi_MacAddress_t * addr, uint32_t *numDevicesReturned )
 *  {
 *      SYSTEM_STATUS l_status = NCM_Wifi_AP_GetAssociatedDevices(sess, g_interface.name, addr, 64U,  numDevicesReturned);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to get AP's Wifi Associated Devices on interface %s with %#x",
 *                                      g_interface.name, l_status));
 *      }
 *  }
 * @endcode
 */
SYSTEM_STATUS NCM_Wifi_AP_GetAssociatedDevices(
                        NCM_SESSION_Handle_t  sessionHandle,
                        const NCM_IF_Name_t   ifName,
                        NCM_Wifi_MacAddress_t * addr,
                        uint32_t              numDevices,
                        uint32_t            * numDevicesReturned);



/*! @} */ /* NCM_WIFI */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_WIFI_ */
