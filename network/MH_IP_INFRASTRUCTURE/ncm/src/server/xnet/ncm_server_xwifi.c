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



/***************************************************************************
 *          Includes
 ***************************************************************************/

#include <string.h>
#include <errno.h>

#include <nds/xnet.h>
#include <nds/xwifi.h>

#include <pdm_devices.h>

#include <ncm_common.h>

#include <ncm_server_xwifi.h>

#include <ncm_server_main.h>
#include <ncm_server_interface.h>
#include <ncm_server_xnet_main.h>
#include <ncm_server_xnet_interface.h>





/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_XWIFI_INTERFACE_MODE  NCM_WIFI_OPERATING_MODE_MANAGED

#define NCM_XWIFI_INTERFACE_GET_CTX(interface)    ((ncm_xwifi_interface_ctx_t *)(interface)->ctx)

#define NCM_UUID_STR_SIZE 38U /* To contain a null terminated string of the form: xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx" */

/***************************************************************************
 *          Static variables definitions
 ***************************************************************************/

typedef struct {
    int                             event_queue_fd;
    SYSTEMUTIL_CTX_Context          ctx;
    PDM_DEVICES_NotificationHandle  pdmHandle;
} ncm_xwifi_context;

static ncm_xwifi_context s_xwifi_ctx = {
        .event_queue_fd = -1,
        .ctx = NULL,
        .pdmHandle = PDM_DEVICES_NOTIFICATION_HANDLE_INVALID
};

typedef struct {
    NCM_Wifi_AP_t  AP;
    ncm_server_wifi_connect_t connectionKey;
} ncm_xwifi_connectionConfig;

typedef struct
{
    ncm_server_wifi_ap_config_t ap_config;
    ncm_xwifi_connectionConfig  connectionConfig;
    NCM_Wifi_ConnectionStatus_t connectionStatus;
    uint32_t                    powerState;
} ncm_xwifi_interface_ctx_t;

/***************************************************************************
 *          Static functions - Tools
 ***************************************************************************/

#ifndef DIAG_RELEASE

/*! @brief Converts an UUID to a null terminated string using standard format.
 *
 *  @param[in] UUID the UUID to print.
 *  @return A pointer to an static memory array not thread safe containing the converted value
 */
static const char* ncm_server_xwifi_uuid_to_string(NCM_Wifi_UUID_t UUID)
{
    static char out_string[NCM_UUID_STR_SIZE];

    snprintf(out_string, NCM_UUID_STR_SIZE, "%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X",
             UUID[0], UUID[1], UUID[2],  UUID[3],  UUID[4],  UUID[5],  UUID[6],  UUID[7],
             UUID[8], UUID[9], UUID[10], UUID[11], UUID[12], UUID[13], UUID[14], UUID[15]);

    return out_string;
}

/*! @brief  This function convert a network helper event into a readable string.
 * The returned buffer is static and must be used immediately, and not freed.
 */
static char *ncm_server_xwifi_event_itos(uint32_t event)
{
    static char l_event_default_str[64];  /* Keep 10+1 char for Hexa value. */
    char *l_event_str = NULL;

    switch (event)
    {
        case XWIFI_EVENT_SCAN_COMPLETED:
        {
            l_event_str = "XWIFI_EVENT_SCAN_COMPLETED";
            break;
        }
        case XWIFI_EVENT_CONNECTION_ESTABLISHED:
        {
            l_event_str = "XWIFI_EVENT_CONNECTION_ESTABLISHED";
            break;
        }
        case XWIFI_EVENT_CONNECTION_DROPPED:
        {
            l_event_str = "XWIFI_EVENT_CONNECTION_DROPPED";
            break;
        }
        case XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL:
        {
            l_event_str = "XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL";
            break;
        }
        case XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED:
        {
            l_event_str = "XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED";
            break;
        }
        case XWIFI_EVENT_WPS_REGISTRATION_FAILED:
        {
            l_event_str = "XWIFI_EVENT_WPS_REGISTRATION_FAILED";
            break;
        }
        case XWIFI_EVENT_WPS_INVALID_PIN:
        {
            l_event_str = "XWIFI_EVENT_WPS_INVALID_PIN";
            break;
        }
        case XWIFI_EVENT_AP_STA_ASSOCIATED:
        {
            l_event_str = "XWIFI_EVENT_AP_STA_ASSOCIATED";
            break;
        }
        case XWIFI_EVENT_AP_STA_DISASSOCIATED:
        {
            l_event_str = "XWIFI_EVENT_AP_STA_DISASSOCIATED";
            break;
        }
        default:
        {
            snprintf(l_event_default_str, sizeof(l_event_default_str), "<Unknown event %#x>", event);
            l_event_str = l_event_default_str;
            break;
        }
    }
    return l_event_str;
}


static const char * ncm_server_xwifi_ap_to_string(
        const NCM_Wifi_AP_t * AP)
{
    static char s_ap_str[NCM_WIFI_MAX_SSID_LENGTH + 15];

    snprintf(s_ap_str, sizeof(s_ap_str), "%s[%s]",
            AP->SSID,
            ncm_mac_to_string(AP->BSSID.hwaddr));

    return s_ap_str;
}


static char *ncm_server_xwifi_connection_key_to_string(
        const ncm_server_wifi_connect_t * connectionKey)
{
    static char s_key_str[128];

    switch (connectionKey->key.encryptionType)
    {
        case NCM_WIFI_ENCRYPTION_WEP64:
        {
            snprintf(s_key_str, sizeof(s_key_str), "encrType WEP64 \"%s\"",
                    connectionKey->isAscii ? (char*)connectionKey->key.u.WEP64.key : "<binary>");
            break;
        }
        case NCM_WIFI_ENCRYPTION_WEP128:
        {
            snprintf(s_key_str, sizeof(s_key_str), "encrType WEP128 \"%s\"",
                    connectionKey->isAscii ? (char*)connectionKey->key.u.WEP128.key : "<binary>");
            break;
        }
        case NCM_WIFI_ENCRYPTION_WPA:
        case NCM_WIFI_ENCRYPTION_WPA2:
        {
            snprintf(s_key_str, sizeof(s_key_str), "encrType %#x \"%s\"",
                    connectionKey->key.encryptionType,
                    connectionKey->key.u.WPA.isAscii ? (char*)connectionKey->key.u.WPA.u.passphrase.key : "<binary>");
            break;
        }
        case NCM_WIFI_ENCRYPTION_UNDEF:
        case NCM_WIFI_ENCRYPTION_NONE:
        case NCM_WIFI_ENCRYPTION_UNSUPPORTED:
        default:
        {
            snprintf(s_key_str, sizeof(s_key_str), "encrType %#x",
                    connectionKey->key.encryptionType);
            break;
        }
    }

    return s_key_str;
}
#endif /* ! DIAG_RELEASE */


static SYSTEM_STATUS ncm_server_xwifi_interface_ctx_create(
        ncm_xwifi_interface_ctx_t **interface_wifi_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_xwifi_interface_ctx_t * l_interface_wifi_ctx = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_xwifi_interface_ctx_create"));
    NCM_COMMON_ASSERT( NULL != interface_wifi_ctx );

    l_status =  ncm_server_alloc(
            &l_interface_wifi_ctx,
            sizeof(ncm_xwifi_interface_ctx_t),
            "ncm_xwifi_interface_ctx_t");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate xwifi context: %#x.", l_status));
        goto Error;
    }

    /* Initialize the fields to some valid values. */
    memset(l_interface_wifi_ctx, 0, sizeof(ncm_xwifi_interface_ctx_t));
    l_interface_wifi_ctx->connectionStatus = NCM_WIFI_CONNECTION_STATUS_DISCONNECTED;
    l_interface_wifi_ctx->powerState = NCM_WIFI_POWER_OFF;
    l_interface_wifi_ctx->connectionConfig.connectionKey.isAscii = true;
    l_interface_wifi_ctx->connectionConfig.connectionKey.key.encryptionType = NCM_WIFI_ENCRYPTION_NONE;

    /* Return the allocated pointer. */
    *interface_wifi_ctx = l_interface_wifi_ctx;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Return true if the interface wifi state allows a disconnection. */
static bool ncm_server_xwifi_interface_can_be_disconnected(
        const ncm_server_interface_status * interface)
{
    return (NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionStatus != NCM_WIFI_CONNECTION_STATUS_DISCONNECTED) ? true : false;
}


static void ncm_server_xwifi_convert_connect_ncm_to_xwifi(
                        XWifiConnect              * xwifiConnectionKey,
                        bool                        isAscii, /* WiFi Helper do not remember the WEP passphrase format. */
                        const NCM_Wifi_Connect_t  * ncmConnectionKey)
{
    NCM_COMMON_UNUSED_PARAM(isAscii);

    xwifiConnectionKey->encryptionType = (uint8_t)ncmConnectionKey->encryptionType;

    switch (ncmConnectionKey->encryptionType)
    {
        case XWIFI_ENCRYPTION_WEP64:
        {
            xwifiConnectionKey->u.WEP64.authAlg         = (uint8_t)ncmConnectionKey->u.WEP64.authAlg;
            xwifiConnectionKey->u.WEP64.defaultKeyIndex = (uint8_t)ncmConnectionKey->u.WEP64.defaultKeyIndex;
            /*xwifiConnectionKey->u.WEP64.isAscii[0]      = NCM_COMMON_BOOL_TO_UINT8(isAscii);*/
            memcpy(xwifiConnectionKey->u.WEP64.key, ncmConnectionKey->u.WEP64.key, sizeof(xwifiConnectionKey->u.WEP64.key));
            break;
        }
        case XWIFI_ENCRYPTION_WEP128:
        {
            xwifiConnectionKey->u.WEP128.authAlg        = (uint8_t)ncmConnectionKey->u.WEP128.authAlg;
            xwifiConnectionKey->u.WEP128.defaultKeyIndex = (uint8_t)ncmConnectionKey->u.WEP128.defaultKeyIndex;
            /*xwifiConnectionKey->u.WEP128.isAscii[0]     = NCM_COMMON_BOOL_TO_UINT8(isAscii);*/
            memcpy(xwifiConnectionKey->u.WEP128.key, ncmConnectionKey->u.WEP128.key, sizeof(xwifiConnectionKey->u.WEP128.key));
            break;
        }
        case XWIFI_ENCRYPTION_WPA:
        case XWIFI_ENCRYPTION_WPA2:
        {
            xwifiConnectionKey->u.WPA.isAscii = NCM_COMMON_BOOL_TO_UINT8(ncmConnectionKey->u.WPA.isAscii);
            memcpy(&xwifiConnectionKey->u.WPA.u, &ncmConnectionKey->u.WPA.u, sizeof(xwifiConnectionKey->u.WPA.u));
            break;
        }
        case XWIFI_ENCRYPTION_UNDEF:
        case XWIFI_ENCRYPTION_NONE:
        case XWIFI_ENCRYPTION_UNSUPPORTED:
        default:
        {
            /* CQ1251266: erase the union to make the unencrypted connection work. */
            memset(&xwifiConnectionKey->u, 0, sizeof(xwifiConnectionKey->u));
            break;
        }
    }
}



static void ncm_server_xwifi_convert_connect_xwifi_to_ncm(
        NCM_Wifi_Connect_t    * ncmConnectionKey,
        /*bool                  * isAscii,*/ /* xwifi does not provide the WEP format. Must be kept in conf. */
        const XWifiConnect    * xwifiConnectionKey)
{
    ncmConnectionKey->encryptionType = (NCM_Wifi_EncryptionType_t)xwifiConnectionKey->encryptionType;

    switch (ncmConnectionKey->encryptionType)
    {
        case XWIFI_ENCRYPTION_WEP64:
        {
            ncmConnectionKey->u.WEP64.authAlg = (NCM_Wifi_WEP_AuthAlgorithm_t)xwifiConnectionKey->u.WEP64.authAlg;
            ncmConnectionKey->u.WEP64.defaultKeyIndex = xwifiConnectionKey->u.WEP64.defaultKeyIndex;
            /**isAscii = NCM_COMMON_UINT8_TO_BOOL(xwifiConnectionKey->u.WEP64.isAscii[0]);*/
            memcpy(ncmConnectionKey->u.WEP64.key, xwifiConnectionKey->u.WEP64.key, sizeof(ncmConnectionKey->u.WEP64.key));
            break;
        }
        case XWIFI_ENCRYPTION_WEP128:
        {
            ncmConnectionKey->u.WEP128.authAlg = (NCM_Wifi_WEP_AuthAlgorithm_t)xwifiConnectionKey->u.WEP128.authAlg;
            ncmConnectionKey->u.WEP128.defaultKeyIndex = xwifiConnectionKey->u.WEP128.defaultKeyIndex;
            /**isAscii = NCM_COMMON_UINT8_TO_BOOL(xwifiConnectionKey->u.WEP128.isAscii[0]);*/
            memcpy(ncmConnectionKey->u.WEP128.key, xwifiConnectionKey->u.WEP128.key, sizeof(ncmConnectionKey->u.WEP128.key));
            break;
        }
        case XWIFI_ENCRYPTION_WPA:
        case XWIFI_ENCRYPTION_WPA2:
        {
            ncmConnectionKey->u.WPA.isAscii = NCM_COMMON_UINT8_TO_BOOL(xwifiConnectionKey->u.WPA.isAscii);
            memcpy(&ncmConnectionKey->u.WPA.u, &xwifiConnectionKey->u.WPA.u, sizeof(ncmConnectionKey->u.WPA.u));
            break;
        }
        case XWIFI_ENCRYPTION_UNDEF:
        case XWIFI_ENCRYPTION_NONE:
        case XWIFI_ENCRYPTION_UNSUPPORTED:
        default:
        {
            break;
        }
    }
}


/*! @brief  Function converting NCM Wifi AP WPS config to XWifi AP WPS config. */
static void ncm_server_xwifi_convert_ap_wps_config_ncm_to_xwifi(
                        XWifiAPWPSConfig              * xwifiAPWPSConfig,
                        const NCM_Wifi_AP_WPSConfig_t * ncmApWPSConfig)
{
    xwifiAPWPSConfig->wpsConfigMethods          = (uint32_t)ncmApWPSConfig->wpsConfigMethods;
    xwifiAPWPSConfig->wpsState                  = (uint16_t)ncmApWPSConfig->wpsState;
    xwifiAPWPSConfig->isAPLocked                = NCM_COMMON_BOOL_TO_UINT8(ncmApWPSConfig->isAPLocked);
    memcpy(xwifiAPWPSConfig->UUID, ncmApWPSConfig->UUID, sizeof(xwifiAPWPSConfig->UUID));
    memcpy(xwifiAPWPSConfig->deviceName, ncmApWPSConfig->deviceName, sizeof(xwifiAPWPSConfig->deviceName));
    memcpy(xwifiAPWPSConfig->apPin, ncmApWPSConfig->apPin, sizeof(xwifiAPWPSConfig->apPin));
    xwifiAPWPSConfig->apPinLength               = (uint8_t)ncmApWPSConfig->apPinLength;
}


static void ncm_server_xwifi_convert_ap_config_ncm_to_xwifi(
                        XWifiAPConfig                 * xwifi_config,
                        bool                            isAscii,
                        const NCM_Wifi_AP_Config_t    * ncm_config)
{
    xwifi_config->apStandard            = ncm_config->apStandard;
    xwifi_config->apChannel             = ncm_config->apChannel;
    xwifi_config->apBroadcastSSID       = NCM_COMMON_BOOL_TO_UINT8(ncm_config->apBroadcastSSID);
    memcpy(xwifi_config->apSSID, ncm_config->apSSID, sizeof(xwifi_config->apSSID));
    memcpy(&xwifi_config->apEncryption, &ncm_config->apEncryption, sizeof(XWifiEncryption));

    ncm_server_xwifi_convert_connect_ncm_to_xwifi(&xwifi_config->apConnectionKey, isAscii, &ncm_config->apConnectionKey);

    ncm_server_xwifi_convert_ap_wps_config_ncm_to_xwifi(&xwifi_config->apWPSConfig, &ncm_config->apWPSConfig);
}


/*! @brief  Function converting XWifi capabilities to NCM Wifi capabilities. */
static void ncm_server_xwifi_convert_capabilities_xwifi_to_ncm(
                        NCM_Wifi_Capabilities_t   * ncmCapabilities,
                        const XWifiCapabilities   * xwifiCapabilities)
{
    ncmCapabilities->wifiStandards          = (NCM_Wifi_Standard_t)xwifiCapabilities->wifiStandards;
    ncmCapabilities->operatingModes         = (NCM_Wifi_OperatingMode_t)xwifiCapabilities->operatingModes;
    ncmCapabilities->encryptionTypes        = (NCM_Wifi_EncryptionType_t)xwifiCapabilities->encryptionTypes;
    ncmCapabilities->frequencyBands         = (NCM_Wifi_FrequencyBand_t)xwifiCapabilities->frequencyBands;
    ncmCapabilities->wpsConfigMethods       = (NCM_Wifi_WPS_ConfigMethod_t)xwifiCapabilities->wpsConfigMethods;
    ncmCapabilities->features               = (uint32_t)xwifiCapabilities->features;
    ncmCapabilities->numWEP64KeysSupported  = (uint8_t)xwifiCapabilities->numWEP64KeysSupported;
    ncmCapabilities->numWEP128KeysSupported = (uint8_t)xwifiCapabilities->numWEP128KeysSupported;
    memcpy(ncmCapabilities->UUID, xwifiCapabilities->UUID, sizeof(ncmCapabilities->UUID));
    ncmCapabilities->estimatedScanTime      = (NCM_Time_t)xwifiCapabilities->estimatedScanTime;
    ncmCapabilities->estimatedConnectTime = (NCM_Time_t)xwifiCapabilities->estimatedConnectTime;
}


/*! @brief  Function converting XWIFI WPS registrar to NCM WPS registrar. */
static void ncm_server_xwifi_convert_wps_registrar_xwifi_to_ncm(
                        NCM_Wifi_RegistrarInfo_t  * ncmWPSRegistrar,
                        const XWifiRegistrarInfo  * xwifiWpsRegistrar)
{
    ncmWPSRegistrar->wpsDevicePasswordType  = xwifiWpsRegistrar->wpsDevicePasswordType;
    ncmWPSRegistrar->wpsConfigMethod        = (NCM_Wifi_WPS_ConfigMethod_t)xwifiWpsRegistrar->wpsConfigMethod;
    ncmWPSRegistrar->isUUID                 = NCM_COMMON_UINT8_TO_BOOL(xwifiWpsRegistrar->isUUID);
    ncmWPSRegistrar->rfBands                = (NCM_Wifi_FrequencyBand_t)xwifiWpsRegistrar->rfBands;
    memcpy(ncmWPSRegistrar->UUID, xwifiWpsRegistrar->UUID, sizeof(ncmWPSRegistrar->UUID));
}


/*! @brief  Function converting XWifi WPS Info to NCM WPS Info. */
static void ncm_server_xwifi_convert_wps_info_xwifi_to_ncm(
                        NCM_Wifi_WPSInfo_t    * ncmWPSInfo,
                        const XWifiWPSInfo    * xwifiWPSInfo)
{
    ncmWPSInfo->wpsState            = (NCM_Wifi_WPS_State_t)xwifiWPSInfo->wpsState;
    ncmWPSInfo->isAPLocked          = NCM_COMMON_UINT8_TO_BOOL(xwifiWPSInfo->isAPLocked);
    ncmWPSInfo->isRegistrarActive   = NCM_COMMON_UINT8_TO_BOOL(xwifiWPSInfo->isRegistrarActive);
    ncm_server_xwifi_convert_wps_registrar_xwifi_to_ncm(&ncmWPSInfo->wpsRegistrar, &xwifiWPSInfo->wpsRegistrar);
}


/*! @brief  Function converting XWifi APInfo to NCM APInfo. */
static void ncm_server_xwifi_convert_ap_info_xwifi_to_ncm(
                        NCM_Wifi_AP_Information_t * ncmAPInfo,
                        const XWifiAPInformation  * xwifiAPInfo)
{
    ncmAPInfo->primaryChannel       = (NCM_Wifi_Channel_t)xwifiAPInfo->primaryChannel;
    ncmAPInfo->standards            = (NCM_Wifi_Standard_t)xwifiAPInfo->standards;
    ncmAPInfo->operatingMode        = (NCM_Wifi_OperatingMode_t)xwifiAPInfo->operatingMode;
    ncmAPInfo->rxSignalLevel        = (NCM_Wifi_SignalLevel_t)xwifiAPInfo->rxSignalLevel;
    memcpy(ncmAPInfo->encryptions, xwifiAPInfo->encryptions, sizeof(ncmAPInfo->encryptions));
    ncmAPInfo->hasWpsInfo           = NCM_COMMON_UINT8_TO_BOOL(xwifiAPInfo->hasWpsInfo);
    ncm_server_xwifi_convert_wps_info_xwifi_to_ncm(&ncmAPInfo->wpsInfo, &xwifiAPInfo->wpsInfo);
    memcpy(ncmAPInfo->regulatoryDomain, xwifiAPInfo->regulatoryDomain, sizeof(ncmAPInfo->regulatoryDomain));
}


/*! @brief  Function converting XWifi AP to NCM AP. */
static void ncm_server_xwifi_convert_ap_xwifi_to_ncm(
                        NCM_Wifi_AP_t * ncmAP,
                        const XWifiAP * xwifiAP)
{
    memcpy(&ncmAP->BSSID, xwifiAP->BSSID, sizeof(ncmAP->BSSID));
    memcpy(ncmAP->SSID, xwifiAP->SSID, sizeof(ncmAP->SSID));
}


/*! @brief  Function converting XWifi ScanInfo to NCM ScanInfo. */
static void ncm_server_xwifi_convert_scan_info_xwifi_to_ncm(
                        NCM_Wifi_ScanInfo_t   * ncm_scanInfo,
                        const XWifiScanInfo   * xwifi_scanInfo)
{
    ncm_server_xwifi_convert_ap_xwifi_to_ncm(&ncm_scanInfo->AP, &xwifi_scanInfo->AP);
    ncm_server_xwifi_convert_ap_info_xwifi_to_ncm(&ncm_scanInfo->APInfo, &xwifi_scanInfo->APInfo);
}


/*! @brief  Function converting NCM WPS registrar to XWIFI WPS registrar_ex. */
static void ncm_server_xwifi_convert_wps_register_ncm_to_xwifi(
                        XWifiRegisterEx           * xwifiWpsRegisterEx,
                        const NCM_Wifi_Register_Ex_t * ncmWPSRegister)
{
    xwifiWpsRegisterEx->deviceConfigMethod  = ncmWPSRegister->deviceConfigMethod;
    xwifiWpsRegisterEx->devicePwdType       = ncmWPSRegister->devicePwdType;
    xwifiWpsRegisterEx->devicePwdLength     = ncmWPSRegister->devicePwdLength;
    memcpy(xwifiWpsRegisterEx->UUID, ncmWPSRegister->UUID, sizeof(xwifiWpsRegisterEx->UUID));
    memcpy(xwifiWpsRegisterEx->devicePwd, ncmWPSRegister->devicePwd, sizeof(xwifiWpsRegisterEx->devicePwd));
    strncpy((char *)xwifiWpsRegisterEx->SSID, (char *)ncmWPSRegister->SSID, XWIFI_MAX_SSID_LENGTH);
}


/*! @brief  Function converting NCM WPS credentials to XWIFI WPS credentials. */
static void ncm_server_xwifi_convert_credentials_xwifi_to_ncm(
        NCM_Wifi_Credentials_t    * ncmCredentials,
        const XWifiCredentials    * xwifiCredentials)
{
    ncm_server_xwifi_convert_ap_xwifi_to_ncm(&ncmCredentials->AP, &xwifiCredentials->AP);
    ncm_server_xwifi_convert_connect_xwifi_to_ncm(&ncmCredentials->connectionKey, &xwifiCredentials->connectionKey);
}



/*! @brief  Common treatment of WiFi disconnection. */
static void ncm_server_xwifi_handle_disconnection(
        ncm_server_interface_status * interface)
{
    NCM_LOG_DECLARE_FUNCTION("ncm_server_xwifi_handle_disconnection");

    /* Reset the carrier flag of the interface. */
    interface->Carrier = false;

    /* Generate a connection dropped event to notify the MW about the connection loss. */
    ncm_server_main_interface_generate_event(interface, NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_DROPPED);

    /* Notify the upper layers. */
    ncm_server_main_handle_linklayer_down(interface->Name);

    NCM_LOG_FN_EXIT(0U);
    return;
}


/*! @brief  The WiFi connection has been manually disconnected by the MW.
 */
static void ncm_server_xwifi_handle_manual_disconnection(
        ncm_server_interface_status * interface)
{
    NCM_LOG_DECLARE_FUNCTION("ncm_server_xwifi_handle_manual_disconnection");

    /* Set the connection status to DISCONNECTED. */
    NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionStatus = NCM_WIFI_CONNECTION_STATUS_DISCONNECTED;

    ncm_server_xwifi_handle_disconnection(interface);

    NCM_LOG_FN_EXIT(0U);
    return;
}


/***************************************************************************
 *          Static functions - Events
 ***************************************************************************/

/*! @brief  The WiFi connection has been established.
 */
static void ncm_server_xwifi_connection_established_cb(
        ncm_server_interface_status * interface)
{
    NCM_LOG_DECLARE_FUNCTION("ncm_server_xwifi_connection_established_cb");

    /* Set the connection status to CONNECTED. */
    NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionStatus = NCM_WIFI_CONNECTION_STATUS_CONNECTED;

    /* Set the carrier flag of the interface. */
    interface->Carrier = true;

    ncm_server_main_interface_generate_event(interface, NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_ESTABLISHED);

    /* Notify the upper layers. */
    ncm_server_main_handle_linklayer_up(interface->Name);

    NCM_LOG_FN_EXIT(0U);
    return;
}


/*! @brief  The WiFi connection has been dropped. The driver keep trying to connect.
 * However, we consider the status as disconnected in order to notify the MW.
 */
static void ncm_server_xwifi_connection_dropped_cb(
        ncm_server_interface_status * interface)
{
    NCM_LOG_DECLARE_FUNCTION("ncm_server_xwifi_connection_dropped_cb");

    /* When connection is dropped, the WiFi interface will keep trying to connect. */
    NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionStatus = NCM_WIFI_CONNECTION_STATUS_CONNECTING;

    ncm_server_xwifi_handle_disconnection(interface);

    NCM_LOG_FN_EXIT(0U);
    return;
}


/*! @brief  The WiFi interface event callback.
 */
static void ncm_server_xwifi_event_cb(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int fd)
{
    int32_t l_ret = 0;
    XWifiEvent l_event;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_event_cb");

    l_ret = xwifi_get_event(fd, &l_event);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Unable to get XWIFI event: %#x.", errno));
        goto Error;
    }

    NCM_LOG_INFO(("Received WiFi helper event \"%s\" for interface \"%s\".",
            ncm_server_xwifi_event_itos(l_event.event),
            l_event.ifName));

    l_interface = ncm_server_main_find_interface_status_by_name(l_event.ifName);
    if (NULL == l_interface)
    {
        NCM_LOG_ERROR(("Interface \"%s\" doesn't exist.", l_event.ifName));
        goto Error;
    }

    switch (l_event.event)
    {
        case XWIFI_EVENT_SCAN_COMPLETED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_SCAN_COMPLETED);
            break;
        }
        case XWIFI_EVENT_CONNECTION_ESTABLISHED:
        {
            ncm_server_xwifi_connection_established_cb(l_interface);
            break;
        }
        case XWIFI_EVENT_CONNECTION_DROPPED:
        {
            ncm_server_xwifi_connection_dropped_cb(l_interface);
            break;
        }
        case XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_SUCCESSFUL);
            break;
        }
        case XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED);
            break;
        }
        case XWIFI_EVENT_WPS_REGISTRATION_FAILED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_FAILED);
            break;
        }
        case XWIFI_EVENT_WPS_INVALID_PIN:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_WPS_INVALID_PIN);
            break;
        }
        case XWIFI_EVENT_AP_STA_ASSOCIATED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_ASSOCIATED);
            break;
        }
        case XWIFI_EVENT_AP_STA_DISASSOCIATED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_DISASSOCIATED);
            break;
        }
        default:
        {
            NCM_LOG_ERROR(("Unknown event[%x] from Wifi Helper.", l_event.event));
            break;
        }

    }

Error:
    NCM_LOG_FN_EXIT(0U);
}


/***************************************************************************
 *          Static functions - Interface
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_xwifi_get_capabilities_internal(
        NCM_IF_Name_t               ifName,
        NCM_Wifi_Capabilities_t   * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;
    XWifiCapabilities l_xwifiCapabilities;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_get_capabilities_internal");
    NCM_COMMON_ASSERT(capabilities != NULL);

    l_ret = xwifi_get_capabilities(ifName, &l_xwifiCapabilities);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_INFO(("xwifi_get_capabilities failed on interface \"%s\".", ifName));
        goto Error;
    }

    ncm_server_xwifi_convert_capabilities_xwifi_to_ncm(capabilities, &l_xwifiCapabilities);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_get_capabilities(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_Capabilities_t * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_get_capabilities");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(capabilities != NULL);

    l_status = ncm_server_xwifi_get_capabilities_internal(
            interface->Name,
            capabilities);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_interface_get_config(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_InterfaceConfig_t  * interfaceConfig)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_interface_get_config");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(interfaceConfig != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    /* Setting regulatoryDomain to '\0' */
    memset(interfaceConfig, 0, sizeof(*interfaceConfig));
    /* As of now there is no way for the NCM clients to configure this interface.
        NCM configures it to MANAGED by default. */
    interfaceConfig->operatingMode = NCM_WIFI_OPERATING_MODE_MANAGED;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_interface_set_config_managed(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    XWifiInterfaceConfig l_xwifiConfig;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_interface_set_config_managed");
    NCM_COMMON_ASSERT(interface != NULL);

    /* Setting regulatoryDomain to '\0' */
    /* Configure the interface in Managed mode. */
    memset(&l_xwifiConfig, 0, sizeof(l_xwifiConfig));
    l_xwifiConfig.operatingMode = NCM_WIFI_OPERATING_MODE_MANAGED;

    l_ret = xwifi_interface_configure(interface->Name, l_xwifiConfig);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_interface_configure failed on interface \"%s\".", interface->Name));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_reset_default_settings(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_reset_default_settings");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_connect(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t * AP,
                        const ncm_server_wifi_connect_t * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;
    XWifiConnect l_xwifiConnect;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_connect");

    NCM_COMMON_ASSERT(interface != NULL);


    if (NCM_WIFI_POWER_ON != NCM_XWIFI_INTERFACE_GET_CTX(interface)->powerState)
    {
        NCM_LOG_ERROR(("Cannot connect WiFi interface \"%s\" as it's powered down.",
                interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    if (NCM_WIFI_CONNECTION_STATUS_DISCONNECTED != NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionStatus)
    {
        NCM_LOG_ERROR(("Cannot connect WiFi interface \"%s\" as it's in connection state %u.",
                interface->Name,
                NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionStatus));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    ncm_server_xwifi_convert_connect_ncm_to_xwifi(&l_xwifiConnect, connectionKey->isAscii, &connectionKey->key);

    NCM_LOG_MILESTONE(("WiFi interface \"%s\" is connecting to AP \"%s\".",
                interface->Name,
                ncm_server_xwifi_ap_to_string(AP)));

    l_ret = xwifi_connect(interface->Name, (XWifiAP*)AP, &l_xwifiConnect);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_connect failed on interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionStatus = NCM_WIFI_CONNECTION_STATUS_CONNECTING;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}


static SYSTEM_STATUS ncm_server_xwifi_disconnect(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_disconnect");

    NCM_COMMON_ASSERT(interface != NULL);

    if (NCM_WIFI_POWER_ON != NCM_XWIFI_INTERFACE_GET_CTX(interface)->powerState)
    {
        NCM_LOG_ERROR(("Cannot disconnect WiFi interface \"%s\" as it's powered down.",
                interface->Name));

        /* Continue anyway with success. */
        l_status = NCM_STATUS_OK;

        /* Set status to DISCONNECTED although this should not be necessary. */
        NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionStatus = NCM_WIFI_CONNECTION_STATUS_DISCONNECTED;
        goto Error;
    }

    if (NCM_WIFI_CONNECTION_STATUS_DISCONNECTED == NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionStatus)
    {
        NCM_LOG_ERROR(("Cannot disconnect WiFi interface \"%s\" as it's already disconnected.",
                interface->Name));

        /* Continue anyway with success. */
        l_status = NCM_STATUS_OK;
        goto Error;
    }


    NCM_LOG_MILESTONE(("WiFi interface \"%s\" is disconnecting from AP \"%s\".",
                    interface->Name,
                    ncm_server_xwifi_ap_to_string(&NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.AP)));

    l_ret = xwifi_disconnect(interface->Name);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_disconnect failed on interface \"%s\".", interface->Name));
        goto Error;
    }

    /* Propagate the disconnection to the MW. This will set the status to DISCONNECTED. */
    ncm_server_xwifi_handle_manual_disconnection(interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}


/***************************************************************************
 *          Private functions - Scanning
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_xwifi_scan_request(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_FrequencyBand_t    band)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_scan_request");

    NCM_COMMON_ASSERT(interface != NULL);

    l_ret = xwifi_scan_request(interface->Name, (uint8_t)band);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_scan_request failed on interface \"%s\".", interface->Name));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_abort_scan_request(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_abort_scan_request");

    NCM_COMMON_ASSERT(interface != NULL);

    l_ret = xwifi_abort_scan_request(interface->Name);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_abort_scan_request failed on interface \"%s\".", interface->Name));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_get_num_scan_result_entries(
                        ncm_server_interface_status * interface,
                        uint32_t              * numScanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_get_num_scan_result_entries");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(numScanInfo != NULL);

    l_ret = xwifi_get_num_scan_result_entries(interface->Name, numScanInfo);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_get_num_scan_result_entries failed on interface \"%s\".", interface->Name));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}


static SYSTEM_STATUS ncm_server_xwifi_scan_retrieve_results(
                        ncm_server_interface_status * interface,
                        uint32_t                scanIndex,
                        NCM_Wifi_ScanInfo_t   * scanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;
    XWifiScanInfo l_xwifi_scanInfo;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_scan_retrieve_results");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(scanInfo != NULL);

    l_ret = xwifi_scan_retrieve_results(interface->Name, scanIndex, &l_xwifi_scanInfo);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_scan_retrieve_results failed on interface \"%s\".", interface->Name));
        goto Error;
    }

    ncm_server_xwifi_convert_scan_info_xwifi_to_ncm(scanInfo, &l_xwifi_scanInfo);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}



/***************************************************************************
 *          Private functions - Statistics and Data
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_xwifi_get_access_point_info(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t         * AP,
                        NCM_Wifi_AP_Information_t   * APInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;
    XWifiMacAddress l_xwifiBSSID = {0U, 0U, 0U, 0U, 0U, 0U};
    XWifiAPInformation l_xwifiAPInfo;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_get_access_point_info");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(APInfo != NULL);


    /* If the BSSID is null, we have to get it from the SSID.
     * This is possible only if this is the currently connected AP.
     * Note: currently no Unit Test to cover this.
     */
    if (ncm_server_wifi_bssid_is_any(&AP->BSSID))
    {
        XWifiAP l_currentAP;

        /* If WiFi interface is not connected or connecting, we won't be able
         * to determine the BSSID of this AP.
         */
        if (!ncm_server_xwifi_interface_can_be_disconnected(interface))
        {
            NCM_LOG_ERROR(("WiFi interface \"%s\" is not configured: impossible to know BSSID of AP \"%s\".",
                    interface->Name,
                    AP->SSID));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        /* Get the connected AP info to know the BSSID.
         * Note: this could be done when receiving the connection callback.
         */
        l_ret = xwifi_get_connection_info(interface->Name, &l_currentAP);
        if (0 != l_ret)
        {
            NCM_COMMON_PRINT_ERRNO();
            l_status = ncm_server_xnet_common_convert_errno(errno);
            NCM_LOG_ERROR(("xwifi_get_connection_info failed on interface \"%s\".", interface->Name));
            goto Error;
        }

        /* If this is the one we are looking for, get its BSSID. */
        if (0 != strncmp((char*)AP->SSID, (char*)l_currentAP.SSID, sizeof(NCM_Wifi_SSID_t)))
        {
            NCM_LOG_ERROR(("Requesting info about an unknown AP \"%s\": impossible to know its BSSID.",
                    AP->SSID));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        /* Check the BSSID is determined by the driver. */
        /*if (ncm_server_xwifi_is_null_bssid(&l_currentAP.BSSID))
        {
            NCM_LOG_ERROR(("Impossible to know the BSSID of connected AP \"%s\".",
                    l_currentAP.SSID));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }*/

        memcpy(l_xwifiBSSID, l_currentAP.BSSID, sizeof(l_xwifiBSSID));
    }
    else
    {
        memcpy(l_xwifiBSSID, AP->BSSID.hwaddr, sizeof(l_xwifiBSSID));
    }


    NCM_LOG_INFO(("Requesting info about AP \"%s[%s]\" .", AP->SSID, ncm_mac_to_string(l_xwifiBSSID)));

    /* wiping out the structure just in case the function doesn't fill it completely */
    memset(&l_xwifiAPInfo, 0x00, sizeof(l_xwifiAPInfo));

    l_ret = xwifi_get_access_point_info(interface->Name, l_xwifiBSSID, &l_xwifiAPInfo);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_get_access_point_info failed on interface \"%s\".", interface->Name));
        goto Error;
    }

    ncm_server_xwifi_convert_ap_info_xwifi_to_ncm(APInfo, &l_xwifiAPInfo);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Private functions - Station
 ***************************************************************************/

/*! @brief  Return true if the connection config is NULL, meaning a disconnection is requested. */
static bool ncm_server_xwifi_is_null_connection_config(
        const NCM_Wifi_AP_t * AP,
        const ncm_server_wifi_connect_t * connectionKey)
{
    return (ncm_server_wifi_bssid_is_any(&AP->BSSID) &&
            (0U == AP->SSID[0]));
}


static SYSTEM_STATUS ncm_server_xwifi_set_connection_config(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t * AP,
                        const ncm_server_wifi_connect_t * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_set_connection_config");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(connectionKey != NULL);


    if (ncm_server_xwifi_interface_can_be_disconnected(interface))
    {
        l_status = ncm_server_xwifi_disconnect(interface);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to disconnect WiFi interface \"%s\": %#x.",
                    interface->Name, l_status));
            goto Error;
        }
    }

    /* If it's a NULL configuration: we just want to stay disconnected from AP.
     * If interface is powered up, connect to AP.
     */
    if (!ncm_server_xwifi_is_null_connection_config(AP, connectionKey) &&
        (NCM_WIFI_POWER_ON == NCM_XWIFI_INTERFACE_GET_CTX(interface)->powerState))
    {
        l_status = ncm_server_xwifi_connect(
                interface,
                AP, connectionKey);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to connect WiFi interface \"%s\": %#x.",
                    interface->Name, l_status));
            goto Error;
        }
    }

    /* Save the config in cache. */
    memcpy(&NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.AP, AP, sizeof(NCM_Wifi_AP_t));
    memcpy(&NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.connectionKey, connectionKey, sizeof(ncm_server_wifi_connect_t));


Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_get_connection_config(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_AP_t * AP,
                        ncm_server_wifi_connect_t * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_get_connection_config");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(connectionKey != NULL);


    NCM_LOG_INFO(("WiFi connection config of interface \"%s\" is AP \"%s\" key %s.",
                    interface->Name,
                    ncm_server_xwifi_ap_to_string(&NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.AP),
                    ncm_server_xwifi_connection_key_to_string(&NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.connectionKey)));

    /* Return the cached configuration. */
    memcpy(AP, &NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.AP, sizeof(NCM_Wifi_AP_t));
    memcpy(connectionKey, &NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.connectionKey, sizeof(ncm_server_wifi_connect_t));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_get_connection_status(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_ConnectionStatus_t * connectionStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_get_connection_status");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(connectionStatus != NULL);

    if(NULL != interface->ctx)
    {
        *connectionStatus = NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionStatus;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Private functions - Power control
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_xwifi_power_control(
                        ncm_server_interface_status * interface,
                        uint32_t powerState)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_power_control");
    NCM_COMMON_ASSERT(interface != NULL);

    NCM_LOG_INFO(("Set WiFi interface \"%s\" power control state to %#x.",
                            interface->Name, powerState));

    /* Configure the interface in Managed mode, to respect the state model. */
    if (NCM_WIFI_POWER_ON == powerState)
    {
        l_status = ncm_server_xwifi_interface_set_config_managed(interface);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to configure Managed mode for Wifi interface \"%s\": %#x.",
                    interface->Name, l_status));
            goto Error;
        }
    }

    l_ret = xwifi_power_control(interface->Name, powerState);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_power_control failed on interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    /* Save the power state. */
    NCM_XWIFI_INTERFACE_GET_CTX(interface)->powerState = powerState;

    /* In case of power down, interface will be automatically disconnected. */
    if (NCM_WIFI_POWER_OFF == powerState)
    {
        /* Propagate the disconnection to the MW. This will set the status to DISCONNECTED. */
        ncm_server_xwifi_handle_manual_disconnection(interface);
    }
    /* If the WiFi interface was previously connected, try to connect again
     * now the interface is powered up.
     * Note: this could be done using the apply process, but seems easier
     * to handle it here.
     */
    else
    {
        if ((NCM_WIFI_POWER_ON == powerState))
        {
            if ((!ncm_server_xwifi_is_null_connection_config(
                    &NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.AP,
                    &NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.connectionKey)))
            {
                l_status = ncm_server_xwifi_connect(
                        interface,
                        &NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.AP,
                        &NCM_XWIFI_INTERFACE_GET_CTX(interface)->connectionConfig.connectionKey);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to connect WiFi interface \"%s\": %#x.",
                            interface->Name, l_status));
                    goto Error;
                }
            }
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_power_get_state(
                        ncm_server_interface_status * interface,
                        uint32_t * powerState)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_power_get_state");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(powerState != NULL);

    if(NULL != interface->ctx)
    {
        *powerState = NCM_XWIFI_INTERFACE_GET_CTX(interface)->powerState;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Private functions - WPS
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_xwifi_wps_initiate_registration(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_Register_Ex_t * registerInfoEx)
{
    /* The NULL UUID is defined as all bits set to 0 */
    const static NCM_Wifi_UUID_t NCM_NULL_UUID = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    XWifiRegisterEx l_xwifiRegisterEx;
    int32_t l_ret;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_wps_initiate_registration");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(registerInfoEx != NULL);

    ncm_server_xwifi_convert_wps_register_ncm_to_xwifi(&l_xwifiRegisterEx, registerInfoEx);

    /* Only create one if the client didn't specify one */
    if (0U == memcmp(registerInfoEx->UUID, NCM_NULL_UUID, sizeof(NCM_Wifi_UUID_t)))
    {
        l_status = ncm_server_wifi_create_uuid(l_xwifiRegisterEx.UUID, interface->HWAddress.address.ethernet);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failure when calling ncm_server_wifi_create_uuid 0x%x", l_status));
            goto Error;
        }
    }

    NCM_LOG_INFO(("Using Wi-Fi UUID: %s", ncm_server_xwifi_uuid_to_string(l_xwifiRegisterEx.UUID)));

    l_ret = xwifi_wps_initiate_registration_ex(interface->Name, &l_xwifiRegisterEx);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("ncm_server_xwifi_wps_initiate_registration failed on interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_wps_cancel_registration(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_wps_cancel_registration");

    NCM_COMMON_ASSERT(interface != NULL);

    l_ret = xwifi_wps_cancel_registration(interface->Name);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_wps_cancel_registration failed on interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_xwifi_wps_get_credentials(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_Credentials_t * credentials)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;
    XWifiCredentials l_xwifiCredentials;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_wps_get_credentials");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(credentials != NULL);

    /* Wiping out the structure just in case the helper doesn't fill it completely */
    memset(&l_xwifiCredentials, 0x00, sizeof(l_xwifiCredentials));

    l_ret = xwifi_wps_get_credentials(interface->Name, &l_xwifiCredentials);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_wps_get_credentials failed on interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    ncm_server_xwifi_convert_credentials_xwifi_to_ncm(
            credentials,
            &l_xwifiCredentials);

    NCM_LOG_INFO(("WiFi interface \"%s\" got WPS credentials: AP \"%s\".",
                interface->Name,
                ncm_server_xwifi_ap_to_string(&credentials->AP)));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_wps_generate_dev_pwd(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_DevicePwd_t * devicePwd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_wps_generate_dev_pwd");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(devicePwd != NULL);

    l_ret = xwifi_wps_generate_dev_pwd(interface->Name, (XWifiDevicePwd*)devicePwd);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_wps_generate_dev_pwd failed on interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Private functions - Access Point
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_xwifi_ap_set_config(
                        ncm_server_interface_status       * interface,
                        const ncm_server_wifi_ap_config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;
    XWifiAPConfig l_xwifiConfig;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_ap_set_config");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);

    ncm_server_xwifi_convert_ap_config_ncm_to_xwifi(&l_xwifiConfig, config->isAscii,&config->apConfig);

    l_ret = xwifi_ap_configure(interface->Name,l_xwifiConfig);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_ap_configure failed on interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    memcpy(&NCM_XWIFI_INTERFACE_GET_CTX(interface)->ap_config, config, sizeof(ncm_server_wifi_ap_config_t));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_ap_get_config(
                        ncm_server_interface_status * interface,
                        ncm_server_wifi_ap_config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_ap_get_config");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    /* Return the cached configuration. */
    memcpy(config, &NCM_XWIFI_INTERFACE_GET_CTX(interface)->ap_config, sizeof(ncm_server_wifi_ap_config_t));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_ap_get_num_associated_devices(
                        ncm_server_interface_status * interface,
                        uint32_t            * numDevicesReturned)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_ap_get_num_associated_devices");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(numDevicesReturned != NULL);

    l_ret = xwifi_ap_get_num_associated_devices(interface->Name, numDevicesReturned);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_ap_get_num_associated_devices failed on interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}


static SYSTEM_STATUS ncm_server_xwifi_ap_get_associated_device_addr(
                        ncm_server_interface_status * interface,
                        uint32_t            deviceIndex,
                        NCM_Wifi_MacAddress_t * addr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;
    XWifiMacAddress l_xwifiMacAddr;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_ap_get_associated_device_addr");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(addr != NULL);

    /* Wiping out the structure just in case the helper doesn't initialized fully */
    memset(l_xwifiMacAddr, 0x00, sizeof(l_xwifiMacAddr));

    l_ret = xwifi_ap_get_associated_device_addr(interface->Name, deviceIndex, &l_xwifiMacAddr);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xwifi_ap_get_associated_device_addr failed on interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    memcpy(addr, l_xwifiMacAddr, sizeof(*addr));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_enable(
        ncm_server_interface_status   * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_enable");

    NCM_COMMON_ASSERT(interface != NULL);

    l_status = ncm_server_xwifi_power_control(interface, NCM_WIFI_POWER_ON);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_disable(
        ncm_server_interface_status   * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_disable");

    NCM_COMMON_ASSERT(interface != NULL);

    l_status = ncm_server_xwifi_power_control(interface, NCM_WIFI_POWER_OFF);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_get_enabled(
        const ncm_server_interface_status * interface,
        bool                              * isEnabled)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_get_enabled");
    NCM_COMMON_ASSERT(interface != NULL);

    *isEnabled = NCM_XWIFI_INTERFACE_GET_CTX(interface)->powerState == NCM_WIFI_POWER_ON ? true : false;

    NCM_LOG_INFO(("WiFi interface \"%s\" is %s.",
            interface->Name, NCM_COMMON_BOOL_TO_ENABLE_STR(*isEnabled)));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Global virtual table
 ***************************************************************************/

static const struct ncm_wifi_vt s_ncm_xwifi_vt = {

        ncm_server_xwifi_get_capabilities,

        ncm_server_xwifi_interface_get_config,
        ncm_server_xwifi_reset_default_settings,

        ncm_server_xwifi_scan_request,
        ncm_server_xwifi_abort_scan_request,
        ncm_server_xwifi_get_num_scan_result_entries,
        ncm_server_xwifi_scan_retrieve_results,
        ncm_server_xwifi_get_access_point_info,

        ncm_server_xwifi_set_connection_config,
        ncm_server_xwifi_get_connection_config,
        ncm_server_xwifi_get_connection_status,
#ifdef NCM_WIFI_ADVANCED
        ncm_server_xwifi_connect,
        ncm_server_xwifi_disconnect,
#endif
        ncm_server_xwifi_power_control,
        ncm_server_xwifi_power_get_state,
        ncm_server_xwifi_wps_initiate_registration,
        ncm_server_xwifi_wps_cancel_registration,
        ncm_server_xwifi_wps_get_credentials,
        ncm_server_xwifi_wps_generate_dev_pwd,
        ncm_server_xwifi_ap_set_config,
        ncm_server_xwifi_ap_get_config,
        ncm_server_xwifi_ap_get_num_associated_devices,
        ncm_server_xwifi_ap_get_associated_device_addr
};

static const struct ncm_interface_vt s_ncm_xwifi_interface_vt = {
        ncm_server_xwifi_enable,
        ncm_server_xwifi_disable,
        ncm_server_xwifi_get_enabled
};

/***************************************************************************
 *          Static functions - PDM
 ***************************************************************************/

#ifndef DIAG_RELEASE
static char *s_pdm_event_str_list[] = {
        "PDM_DEVICES_EventUNDEF",
        "PDM_DEVICES_EventConnected",
        "PDM_DEVICES_EventDisconnected"
};

static char * ncm_server_xwifi_pdm_devices_event_itos(
        PDM_DEVICES_Event event)
{
    static char l_default_str[64];  /* Keep 10+1 char for Hexa value. */
    char *l_str = NULL;

    if ((event >= PDM_DEVICES_EventUNDEF) && (event < PDM_DEVICES_EventLastValue)) {
        l_str = s_pdm_event_str_list[event];
    }
    else
    {
        snprintf(l_default_str, sizeof(l_default_str), "<unknown PDM event %#x>", event);
        l_str = l_default_str;
    }
    return l_str;
}
#endif /* ! DIAG_RELEASE */


static SYSTEM_STATUS ncm_server_xwifi_interface_destroy(
        ncm_server_interface_status ** interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_xwifi_interface_destroy"));

    /* Free the xwifi context. */
    ncm_server_xwifi_interface_uninit(*interface);

    /* Free the NCM interface. */
    (void)ncm_server_interface_status_free(interface);

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_pdm_device_connected_cb(
        const NCM_IF_Name_t   ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_pdm_device_connected_cb");

    l_interface = ncm_server_main_find_interface_status_by_name(ifName);
    if (NULL != l_interface)
    {
        NCM_LOG_ERROR(("Interface \"%s\" already exists.", ifName));
        l_status = NCM_STATUS_EXIST;
        goto Error;
    }

    l_status = ncm_server_xnet_interface_create(&l_interface, ifName, 0U);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't create the interface \"%s\": %#x.",
                ifName,
                l_status));
        goto Error;
    }

    NCM_LOG_INFO(("The NCM interface named \"%s\" has been created.", ifName));

    if (NCM_IF_TYPE_WIFI != l_interface->type)
    {
        NCM_LOG_ERROR(("Interface \"%s\" is not a WiFi interface!", ifName));
        goto Error;
    }


    l_status = ncm_server_main_add_new_interface_status(l_interface);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Impossible to add the new \"%s\" interface: %#x.",
                l_interface->Name, l_status));
        goto Error;
    }

    l_status = ncm_server_main_interface_generate_event(
            l_interface, NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_WARN(("Impossible to send event for the new \"%s\" interface: %#x.",
                l_interface->Name, l_status));

        l_status = NCM_STATUS_OK; /* Exit with success. */
    }

Error:
    /* in case of error, destroy the allocated interface. */
    if (!SYSTEM_STATUS_IS_OK(l_status) && (NCM_STATUS_EXIST != l_status))
    {
        if (NULL != l_interface) {
            (void)ncm_server_xwifi_interface_destroy(&l_interface);
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_pdm_device_disconnected_cb(
        const NCM_IF_Name_t   ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_pdm_device_disconnected_cb");

    l_interface = ncm_server_main_find_interface_status_by_name(ifName);
    if (NULL == l_interface)
    {
        NCM_LOG_ERROR(("Impossible to find interface \"%s\": %#x.", ifName, l_status));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    /* Generate the event now, before the interface is freed. */
    l_status = ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_WARN(("Impossible to send event for the new \"%s\" interface: %#x.", l_interface->Name, l_status));
    }

    l_status = ncm_server_main_remove_interface(l_interface->Name);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not remove interface \"%s\": %#x.", l_interface->Name, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_xwifi_pdm_device_connected_alarm_cb(
        ncm_scheduler_handle_t    * sched_hdl,
        void                      * user_ctx,
        ncm_server_scheduler_alarm_id intern_id)
{
    char * l_ifName = (char *)user_ctx;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_xwifi_pdm_device_connected_alarm_cb");
    NCM_COMMON_ASSERT( sched_hdl != NULL );
    NCM_COMMON_ASSERT( user_ctx != NULL );

    (void)ncm_server_xwifi_pdm_device_connected_cb(l_ifName);

    ncm_server_free(&l_ifName, "char[IF_NAMESIZE]");
}


static void ncm_server_xwifi_pdm_device_disconnected_alarm_cb(
        ncm_scheduler_handle_t    * sched_hdl,
        void                      * user_ctx,
        ncm_server_scheduler_alarm_id intern_id)
{
    char * l_ifName = (char *)user_ctx;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_xwifi_pdm_device_disconnected_alarm_cb");
    NCM_COMMON_ASSERT( sched_hdl != NULL );
    NCM_COMMON_ASSERT( user_ctx != NULL );

    ncm_server_xwifi_pdm_device_disconnected_cb(l_ifName);

    ncm_server_free(&l_ifName, "char[IF_NAMESIZE]");
}



static void ncm_server_xwifi_pdm_devices_listener(
        PDM_DEVICES_NotificationHandle          handle,
        const PDM_DEVICES_NotificationEvent   * event)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
/*#define NO_CB*/
#ifdef NO_CB
    NCM_IF_Name_t   l_ifName = "";
#else
    char * l_ifName = NULL;
    ncm_server_scheduler_alarm_id l_dummy_alarm_id; /* We don't care about keeping alarm id. */
#endif

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_pdm_devices_listener");
    NCM_COMMON_ASSERT( event != NULL );

    if (PDM_DEVICES_DeviceTypeUSBWifi != event->deviceType)
    {
        /* Currently only WiFi devices are handled.
         * Ignore silently that event.
         */
        goto Error;
    }

    NCM_LOG_INFO(("Received PDM_DEVICES event:"));
    NCM_LOG_INFO(("  deviceHandle: %#x", event->deviceHandle));
    NCM_LOG_INFO(("  deviceType: %#x", event->deviceType));
    NCM_LOG_INFO(("  deviceName: %s", event->deviceName));
    NCM_LOG_INFO(("  isSupported: %s", NCM_COMMON_BOOL_TO_STR(event->isSupported)));
    NCM_LOG_INFO(("  event: %s", ncm_server_xwifi_pdm_devices_event_itos(event->event)));


#ifndef NO_CB
    l_status = ncm_server_alloc(&l_ifName, IF_NAMESIZE, "char[IF_NAMESIZE]");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM PDM - Failed to allocate ifName: %#x.", l_status));
        goto Error;
    }
    strncpy(l_ifName, event->deviceName, IF_NAMESIZE);
#else
    strncpy(l_ifName, event->deviceName, sizeof(l_ifName));
#endif

    switch (event->event)
    {
        case PDM_DEVICES_EventConnected:
        {
#ifdef NO_CB
            l_status = ncm_server_xwifi_pdm_device_connected_cb(
                    l_ifName);
#else
            l_status = ncm_server_main_scheduler_add_alarm(
                    0,
                    ncm_server_xwifi_pdm_device_connected_alarm_cb,
                    0U,
                    l_ifName,
                    &l_dummy_alarm_id);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("NCM PDM - Unable to schedule the device connected task: %#x.", l_status));
                goto Error;
            }
#endif
            break;
        }
        case PDM_DEVICES_EventDisconnected:
        {
#ifdef NO_CB
            l_status = ncm_server_xwifi_pdm_device_disconnected_cb(
                    l_ifName);
#else
            l_status = ncm_server_main_scheduler_add_alarm(
                    0,
                    ncm_server_xwifi_pdm_device_disconnected_alarm_cb,
                    0U,
                    l_ifName,
                    &l_dummy_alarm_id);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("NCM PDM - Unable to schedule the device disconnected task: %#x.", l_status));
                goto Error;
            }
#endif
            break;
        }
        default:
        {
            NCM_LOG_INFO(("Unhandled PDM_DEVICES event."));
            break;
        }
    }

Error:
#ifndef NO_CB
    if (!SYSTEM_STATUS_IS_OK(l_status) && (NULL != l_ifName))
    {
        ncm_server_free(&l_ifName, "char[IF_NAMESIZE]");
    }
#endif
    NCM_LOG_FN_EXIT(l_status);
}


static SYSTEM_STATUS ncm_server_xwifi_pdm_devices_init(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_pdm_devices_init");

    /* Add the PDM listener. */
    l_status = PDM_DEVICES_Init();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to init PDM_DEVICES: %#x.",
                l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = PDM_DEVICES_RegisterListener(
            ncm_server_xwifi_pdm_devices_listener,
            &s_xwifi_ctx.pdmHandle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to init PDM_DEVICES listener: %#x.",
                l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = NCM_STATUS_OK;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_pdm_devices_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_pdm_devices_term");

    l_status = PDM_DEVICES_UnregisterListener(
            s_xwifi_ctx.pdmHandle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to unregister PDM_DEVICES listener: %#x.",
                l_status));
    }
    s_xwifi_ctx.pdmHandle = -1;

    l_status = PDM_DEVICES_Term();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to terminate PDM_DEVICES: %#x.",
                l_status));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Static functions - Event queue
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_xwifi_term_event_queue(
                        int * event_queue_fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int l_event_queue_fd = *event_queue_fd;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_term_event_queue");

    if (l_event_queue_fd == -1)
    {
        NCM_LOG_INFO(("No queue to close."));
        goto Error;
    }

    l_status = ncm_server_main_scheduler_del_fd_to_monitor(
            l_event_queue_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to unregister wifi helper event callback for queue %d: %#lx.",
                l_event_queue_fd, l_status));
        /*goto Error;*/
    }

    /* Initialize the event queue */
    xwifi_close_event_queue(l_event_queue_fd);

    NCM_LOG_INFO(("Closed wifi helper event queue %d.", l_event_queue_fd));

    *event_queue_fd = -1;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xwifi_init_event_queue(
                        int * event_queue_fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;
    int l_event_queue_fd = -1;
    uint32_t l_eventsMask;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_init_event_queue");
    NCM_COMMON_ASSERT( NULL != event_queue_fd );


#if 0   /* Different interpretations of the xwifi spec. */
    int l_dummy;
    l_event_queue_fd = xwifi_open_event_queue(&l_dummy /* This is a helper spec mistake. */);
    if (l_event_queue_fd < 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Error opening the WiFi helper event queue."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
#else
    l_ret = xwifi_open_event_queue(&l_event_queue_fd);
    if (l_ret < 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Error opening the WiFi helper event queue: %d.", l_ret));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
#endif

    NCM_LOG_INFO(("Opened WiFi helper event queue %d.", l_event_queue_fd));

    /* Subscribe to all the events. */
    l_eventsMask = (XWIFI_EVENT_SCAN_COMPLETED|
                XWIFI_EVENT_CONNECTION_ESTABLISHED|
                XWIFI_EVENT_CONNECTION_DROPPED|
                XWIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL|
                XWIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED|
                XWIFI_EVENT_WPS_REGISTRATION_FAILED|
                XWIFI_EVENT_WPS_INVALID_PIN|
                XWIFI_EVENT_AP_STA_ASSOCIATED|
                XWIFI_EVENT_AP_STA_DISASSOCIATED);

    l_ret = xwifi_subscribe_events(l_event_queue_fd, l_eventsMask);
    if (l_ret != 0)
    {
        NCM_LOG_ERROR(("Failed to subscribe to event mask %#x on event queue %d: %d.",
                l_eventsMask,
                l_event_queue_fd,
                l_ret));
        NCM_COMMON_PRINT_ERRNO();
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }


    /* Add a listener on this fd. */
    l_status = ncm_server_main_scheduler_add_fd_to_monitor(
            l_event_queue_fd,
            ncm_server_xwifi_event_cb,
            (void*)s_xwifi_ctx.ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to register WiFi helper event callback for queue %d: %#lx.",
                l_event_queue_fd, l_status));
        goto Error;
    }

Error:
    /* Close the event queue if needed. */
    if (!SYSTEM_STATUS_IS_OK(l_status)
        && (l_event_queue_fd != -1))
    {
        NCM_LOG_ERROR(("Closing event queue %d.", l_event_queue_fd));
        xwifi_close_event_queue(l_event_queue_fd);
        l_event_queue_fd = -1;
    }

    /* Return the event queue. */
    *event_queue_fd = l_event_queue_fd;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

/*! @brief  Initialize the interface WiFi capabilities. */
SYSTEM_STATUS ncm_server_xwifi_interface_init(
        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_Wifi_Capabilities_t l_capabilities;

    NCM_LOG_FN_ENTRY(("ncm_server_xwifi_interface_init"));
    NCM_COMMON_ASSERT( NULL != interface );


    l_status = ncm_server_xwifi_get_capabilities_internal(
            interface->Name,
            &l_capabilities);
    if (NCM_STATUS_NOT_SUPPORTED == l_status)
    {
        /* Interface does not supports WiFi. Just exit with success. */
        l_status = NCM_STATUS_OK;
        goto Error;
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get interface \"%s\" xwifi capabilities: %#x.",
                interface->Name, l_status));
        goto Error;
    }
    else
    {
        /* MISRA */
    }

    /* The interface supports WiFi. */
    NCM_LOG_INFO(("Interface \"%s\" supports xwifi.",
                    interface->Name));

    interface->type = NCM_IF_TYPE_WIFI;

    /* Init the virtual table. */
    interface->wifi = &s_ncm_xwifi_vt;
    interface->common = &s_ncm_xwifi_interface_vt;

    /* Allocate the WiFi context. */
    l_status = ncm_server_xwifi_interface_ctx_create((ncm_xwifi_interface_ctx_t **)&interface->ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create xwifi context on interface \"%s\": %#x.",
                interface->Name, l_status));
        goto Error;
    }

    /* Configuring the interface in Managed/Master mode is done just before power up. */

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xwifi_interface_uninit(
        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_interface_uninit");
    NCM_COMMON_ASSERT(interface != NULL);

    /* Free the WiFi context. */
    if (NULL != interface->ctx)
    {
        ncm_server_free(
                &interface->ctx,
                "ncm_xwifi_interface_ctx_t");
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



SYSTEM_STATUS ncm_server_xwifi_main_init(
        uint32_t                priority)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_main_init");


    l_ret = xwifi_initialise((const int)priority);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Initialization of WIFI_HELPER failed: %#x.", l_ret));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }


    /* Add a listener on this fd. */
    l_status = ncm_server_xwifi_init_event_queue(
            &s_xwifi_ctx.event_queue_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to init wifi helper event queue: %#x.",
                l_status));
        goto Error;
    }


    /* Init PDM. */
    l_status = ncm_server_xwifi_pdm_devices_init();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to init PDM_DEVICES: %#x.",
                l_status));
        goto Error;
    }


Error:
    /* Close the event queue if needed. */
    if (!SYSTEM_STATUS_IS_OK(l_status)
        && (s_xwifi_ctx.event_queue_fd != -1))
    {
        NCM_LOG_ERROR(("Closing event queue %d.", s_xwifi_ctx.event_queue_fd));
        ncm_server_xwifi_term_event_queue(&s_xwifi_ctx.event_queue_fd);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xwifi_main_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xwifi_main_term");


    l_status = ncm_server_xwifi_pdm_devices_term();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to unregister PDM_DEVICES: %#x.",
                l_status));
    }

    /* Close the event queue. */
    l_status = ncm_server_xwifi_term_event_queue(&s_xwifi_ctx.event_queue_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to close wifi helper event queue %d: %#x.",
                s_xwifi_ctx.event_queue_fd, l_status));
    }

    xwifi_terminate();

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
