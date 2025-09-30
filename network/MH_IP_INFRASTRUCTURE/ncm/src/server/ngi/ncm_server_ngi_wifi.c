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

#include <string.h>

#include <ncm_server_ngi_wifi.h>
#include <ncm_server_ngi_common.h>


/***************************************************************************
 *          Private functions - Tools
 ***************************************************************************/

/*! @brief  Function converting NGI Wifi capabilities to NCM Wifi capabilities. */
static void ncm_ngi_wifi_convert_capabilities_ngi_to_ncm(
        NCM_Wifi_Capabilities_t   * capabilities,
        const NGIWifiCapabilities * ngiCapabilities)
{
    capabilities->wifiStandards             = (NCM_Wifi_Standard_t)ngiCapabilities->wifiStandards;
    capabilities->operatingModes            = (NCM_Wifi_OperatingMode_t)ngiCapabilities->operatingModes;
    capabilities->encryptionTypes           = (NCM_Wifi_EncryptionType_t)ngiCapabilities->encryptionTypes;
    capabilities->frequencyBands            = (NCM_Wifi_FrequencyBand_t)ngiCapabilities->frequencyBands;
    capabilities->wpsConfigMethods          = (NCM_Wifi_WPS_ConfigMethod_t)ngiCapabilities->wpsConfigMethods;
    capabilities->features                  = (uint32_t)ngiCapabilities->features;
    capabilities->numWEP64KeysSupported     = (uint8_t)ngiCapabilities->numWEP64KeysSupported;
    capabilities->numWEP128KeysSupported    = (uint8_t)ngiCapabilities->numWEP128KeysSupported;
    memcpy(capabilities->UUID, ngiCapabilities->UUID, sizeof(capabilities->UUID));
    capabilities->estimatedScanTime         = (NCM_Time_t)ngiCapabilities->estimatedScanTime;
    capabilities->estimatedConnectTime      = (NCM_Time_t)ngiCapabilities->estimatedConnectTime;
}


/*! @brief  Function converting NGI Wifi interface config to NCM Wifi interface config. */
static void ncm_ngi_wifi_convert_interface_config_ngi_to_ncm(
        NCM_Wifi_InterfaceConfig_t    * interfaceConfig,
        const NGIWifiInterfaceConfig  * ngiInterfaceConfig)
{
    interfaceConfig->operatingMode      = (NCM_Wifi_OperatingMode_t)ngiInterfaceConfig->operatingMode;
    memcpy(interfaceConfig->regulatoryDomain, ngiInterfaceConfig->regulatoryDomain, sizeof(interfaceConfig->regulatoryDomain));
}


static void ncm_ngi_wifi_convert_connect_to_ngi(
        NGIWifiConnect                    * ngiConnectionKey,
        const NCM_Wifi_Connect_t          * connectionKey,
        bool                                isAscii)
{
#ifndef NCM_NGI_HELPER_WIFI_V1
    ngiConnectionKey->encryptionType = (uint8_t)connectionKey->encryptionType;

    switch (ngiConnectionKey->encryptionType)
    {
        case NGI_WIFI_ENCRYPTION_WEP64:
        {
            ngiConnectionKey->u.WEP64.authAlg = (uint8_t)connectionKey->u.WEP64.authAlg;
            ngiConnectionKey->u.WEP64.defaultKeyIndex = (uint8_t)connectionKey->u.WEP64.defaultKeyIndex;
            ngiConnectionKey->u.WEP64.isAscii[0] = NCM_COMMON_BOOL_TO_UINT8(isAscii);
            memcpy(ngiConnectionKey->u.WEP64.key, connectionKey->u.WEP64.key, sizeof(ngiConnectionKey->u.WEP64.key));
            break;
        }
        case NGI_WIFI_ENCRYPTION_WEP128:
        {
            ngiConnectionKey->u.WEP128.authAlg = (uint8_t)connectionKey->u.WEP128.authAlg;
            ngiConnectionKey->u.WEP128.defaultKeyIndex = (uint8_t)connectionKey->u.WEP128.defaultKeyIndex;
            ngiConnectionKey->u.WEP128.isAscii[0] = NCM_COMMON_BOOL_TO_UINT8(isAscii);
            memcpy(ngiConnectionKey->u.WEP128.key, connectionKey->u.WEP128.key, sizeof(ngiConnectionKey->u.WEP128.key));
            break;
        }
        case NGI_WIFI_ENCRYPTION_WPA:
        case NGI_WIFI_ENCRYPTION_WPA2:
        {
            ngiConnectionKey->u.WPA.isAscii = NCM_COMMON_BOOL_TO_UINT8(connectionKey->u.WPA.isAscii);
            memcpy(&ngiConnectionKey->u.WPA.u, &connectionKey->u.WPA.u, sizeof(ngiConnectionKey->u.WPA.u));
            break;
        }
        case NGI_WIFI_ENCRYPTION_UNDEF:
        case NGI_WIFI_ENCRYPTION_NONE:
        case NGI_WIFI_ENCRYPTION_UNSUPPORTED:
        default:
        {
            /* CQ1251266: erase the union to make the unencrypted connection work. */
            memset(&ngiConnectionKey->u, 0, sizeof(ngiConnectionKey->u));
            break;
        }
    }
#else
    memcpy(ngiConnectionKey, (NGIWifiConnect *)connectionKey, sizeof(*ngiConnectionKey));
#endif
}


static void ncm_ngi_wifi_convert_connect_to_ncm(
        NCM_Wifi_Connect_t    * connectionKey,
        bool                  * isAscii,
        const NGIWifiConnect  * ngiConnectionKey)
{
#ifndef NCM_NGI_HELPER_WIFI_V1
    connectionKey->encryptionType = (NCM_Wifi_EncryptionType_t)ngiConnectionKey->encryptionType;

    switch (connectionKey->encryptionType)
    {
        case NGI_WIFI_ENCRYPTION_WEP64:
        {
            connectionKey->u.WEP64.authAlg = (NCM_Wifi_WEP_AuthAlgorithm_t)ngiConnectionKey->u.WEP64.authAlg;
            connectionKey->u.WEP64.defaultKeyIndex = ngiConnectionKey->u.WEP64.defaultKeyIndex;
            *isAscii = NCM_COMMON_UINT8_TO_BOOL(ngiConnectionKey->u.WEP64.isAscii[0]);
            memcpy(connectionKey->u.WEP64.key, ngiConnectionKey->u.WEP64.key, sizeof(connectionKey->u.WEP64.key));
            break;
        }
        case NGI_WIFI_ENCRYPTION_WEP128:
        {
            connectionKey->u.WEP128.authAlg = (NCM_Wifi_WEP_AuthAlgorithm_t)ngiConnectionKey->u.WEP128.authAlg;
            connectionKey->u.WEP128.defaultKeyIndex = ngiConnectionKey->u.WEP128.defaultKeyIndex;
            *isAscii = NCM_COMMON_UINT8_TO_BOOL(ngiConnectionKey->u.WEP128.isAscii[0]);
            memcpy(connectionKey->u.WEP128.key, ngiConnectionKey->u.WEP128.key, sizeof(connectionKey->u.WEP128.key));
            break;
        }
        case NGI_WIFI_ENCRYPTION_WPA:
        case NGI_WIFI_ENCRYPTION_WPA2:
        {
            connectionKey->u.WPA.isAscii = NCM_COMMON_UINT8_TO_BOOL(ngiConnectionKey->u.WPA.isAscii);
            memcpy(&connectionKey->u.WPA.u, &ngiConnectionKey->u.WPA.u, sizeof(connectionKey->u.WPA.u));
            break;
        }
        case NGI_WIFI_ENCRYPTION_UNDEF:
        case NGI_WIFI_ENCRYPTION_NONE:
        case NGI_WIFI_ENCRYPTION_UNSUPPORTED:
        default:
        {
            break;
        }
    }

#else
    memcpy(connectionKey, (NCM_Wifi_Connect_t*)ngiConnectionKey, sizeof(*connectionKey));
#endif
}


/*! @brief  Function converting NGI Wifi AP WPS config to NCM Wifi AP WPS config. */
static void ncm_ngi_wifi_convert_ap_wps_config_ngi_to_ncm(
        NCM_Wifi_AP_WPSConfig_t   * apWPSConfig,
        const NGIWifiAPWPSConfig  * ngiAPWPSConfig)
{
    apWPSConfig->wpsConfigMethods   = (NCM_Wifi_WPS_ConfigMethod_t)ngiAPWPSConfig->wpsConfigMethods;
    apWPSConfig->wpsState           = (NCM_Wifi_WPS_State_t)ngiAPWPSConfig->wpsState;
    apWPSConfig->isAPLocked         = NCM_COMMON_UINT8_TO_BOOL(ngiAPWPSConfig->isAPLocked);
    memcpy(apWPSConfig->UUID, ngiAPWPSConfig->UUID, sizeof(apWPSConfig->UUID));
    memcpy(apWPSConfig->deviceName, ngiAPWPSConfig->deviceName, sizeof(apWPSConfig->deviceName));
    memcpy(apWPSConfig->apPin, ngiAPWPSConfig->apPin, sizeof(apWPSConfig->apPin));
    apWPSConfig->apPinLength        = ngiAPWPSConfig->apPinLength;
}


/*! @brief  Function converting NGI Wifi AP config to NCM Wifi AP config. */
static void ncm_ngi_wifi_convert_ap_config_ngi_to_ncm(
        NCM_Wifi_AP_Config_t  * apConfig,
        bool                  * isAscii,
        const NGIWifiAPConfig * ngiAPConfig)
{
    apConfig->apStandard        = (NCM_Wifi_Standard_t)ngiAPConfig->apStandard;
    memcpy(apConfig->apSSID, ngiAPConfig->apSSID, sizeof(apConfig->apSSID));
    apConfig->apChannel         = (NCM_Wifi_Channel_t)ngiAPConfig->apChannel;
    apConfig->apBroadcastSSID   = NCM_COMMON_UINT8_TO_BOOL(ngiAPConfig->apBroadcastSSID);
    memcpy(&apConfig->apEncryption, &ngiAPConfig->apEncryption, sizeof(apConfig->apEncryption));

    ncm_ngi_wifi_convert_connect_to_ncm(&apConfig->apConnectionKey, isAscii, &ngiAPConfig->apConnectionKey);

    ncm_ngi_wifi_convert_ap_wps_config_ngi_to_ncm(&apConfig->apWPSConfig, &ngiAPConfig->apWPSConfig);
}


/*! @brief  Function converting NCM Wifi AP WPS config to NGI Wifi AP WPS config. */
static void ncm_ngi_wifi_convert_ap_wps_config_ncm_to_ngi(
        NGIWifiAPWPSConfig               * ngiAPWPSConfig,
        const NCM_Wifi_AP_WPSConfig_t    * apWPSConfig)
{
    ngiAPWPSConfig->wpsConfigMethods    = (uint32_t)apWPSConfig->wpsConfigMethods;
    ngiAPWPSConfig->wpsState            = (uint16_t)apWPSConfig->wpsState;
    ngiAPWPSConfig->isAPLocked          = NCM_COMMON_BOOL_TO_UINT8(apWPSConfig->isAPLocked);
    memcpy(ngiAPWPSConfig->UUID, apWPSConfig->UUID, sizeof(ngiAPWPSConfig->UUID));
    memcpy(ngiAPWPSConfig->deviceName, apWPSConfig->deviceName, sizeof(ngiAPWPSConfig->deviceName));
    memcpy(ngiAPWPSConfig->apPin, apWPSConfig->apPin, sizeof(ngiAPWPSConfig->apPin));
    ngiAPWPSConfig->apPinLength         = (uint8_t) apWPSConfig->apPinLength;
}


/*! @brief  Function converting NCM Wifi AP config to NGI Wifi AP config. */
static void ncm_ngi_wifi_convert_ap_config_ncm_to_ngi(
        NGIWifiAPConfig               * ngiAPConfig,
        const NCM_Wifi_AP_Config_t    * apConfig,
        bool                            isAscii)
{
    ngiAPConfig->apStandard         = (uint16_t)apConfig->apStandard;
    memcpy(ngiAPConfig->apSSID, apConfig->apSSID, sizeof(ngiAPConfig->apSSID));
    ngiAPConfig->apChannel          = (uint32_t)apConfig->apChannel;
    ngiAPConfig->apBroadcastSSID    = NCM_COMMON_BOOL_TO_UINT8(apConfig->apBroadcastSSID);
    memcpy(&ngiAPConfig->apEncryption, &apConfig->apEncryption, sizeof(NGIWifiEncryption));

    ncm_ngi_wifi_convert_connect_to_ngi(&ngiAPConfig->apConnectionKey, &apConfig->apConnectionKey, isAscii);

    ncm_ngi_wifi_convert_ap_wps_config_ncm_to_ngi(&ngiAPConfig->apWPSConfig, &apConfig->apWPSConfig);
}


/*! @brief  Function converting NGI WPS registrar to NCM WPS registrar. */
static void ncm_ngi_wifi_convert_wps_registrar_ngi_to_ncm(
        NCM_Wifi_RegistrarInfo_t      * wpsRegistrar,
        const NGIWifiRegistrarInfo    * ngiWPSRegistrar)
{
    wpsRegistrar->wpsDevicePasswordType = ngiWPSRegistrar->wpsDevicePasswordType;
    wpsRegistrar->wpsConfigMethod       = (NCM_Wifi_WPS_ConfigMethod_t)ngiWPSRegistrar->wpsConfigMethod;
    wpsRegistrar->isUUID                = NCM_COMMON_UINT8_TO_BOOL(ngiWPSRegistrar->isUUID);
    wpsRegistrar->rfBands               = (NCM_Wifi_FrequencyBand_t)ngiWPSRegistrar->rfBands;
    memcpy(wpsRegistrar->UUID, ngiWPSRegistrar->UUID, sizeof(wpsRegistrar->UUID));
}


/*! @brief  Function converting NGI WPS info to NCM WPS info. */
static void ncm_ngi_wifi_convert_wps_info_ngi_to_ncm(
        NCM_Wifi_WPSInfo_t    * wpsInfo,
        const NGIWifiWPSInfo  * ngiWPSInfo)
{
    wpsInfo->wpsState           = (NCM_Wifi_WPS_State_t)ngiWPSInfo->wpsState;
    wpsInfo->isAPLocked         = NCM_COMMON_UINT8_TO_BOOL(ngiWPSInfo->isAPLocked);
    wpsInfo->isRegistrarActive  = NCM_COMMON_UINT8_TO_BOOL(ngiWPSInfo->isRegistrarActive);
    ncm_ngi_wifi_convert_wps_registrar_ngi_to_ncm(&wpsInfo->wpsRegistrar, &ngiWPSInfo->wpsRegistrar);
}


/*! @brief  Function converting NGI Wifi AP info to NCM AP info. */
static void ncm_ngi_wifi_convert_ap_info_ngi_to_ncm(
        NCM_Wifi_AP_Information_t     * apInfo,
        const NGIWifiAPInformation    * ngiAPInfo)
{
    apInfo->primaryChannel  = (NCM_Wifi_Channel_t)ngiAPInfo->primaryChannel;
    apInfo->standards       = (NCM_Wifi_Standard_t)ngiAPInfo->standards;
    apInfo->operatingMode   = (NCM_Wifi_OperatingMode_t)ngiAPInfo->operatingMode;
    apInfo->rxSignalLevel   = (NCM_Wifi_SignalLevel_t)ngiAPInfo->rxSignalLevel;
    memcpy(apInfo->encryptions, ngiAPInfo->encryptions, sizeof(apInfo->encryptions));
    apInfo->hasWpsInfo      = NCM_COMMON_UINT8_TO_BOOL(ngiAPInfo->hasWpsInfo);
    ncm_ngi_wifi_convert_wps_info_ngi_to_ncm(&apInfo->wpsInfo, &ngiAPInfo->wpsInfo);
    memcpy(apInfo->regulatoryDomain, ngiAPInfo->regulatoryDomain, sizeof(apInfo->regulatoryDomain));
}


/*! @brief  Function converting NGI scan info to NCM scan info. */
static void ncm_ngi_wifi_convert_scan_info_ngi_to_ncm(
        NCM_Wifi_ScanInfo_t   * scanInfo,
        const NGIWifiScanInfo * ngiScanInfo)
{
    memcpy(&scanInfo->AP.BSSID, ngiScanInfo->AP.BSSID, sizeof(scanInfo->AP.BSSID));
    memcpy(scanInfo->AP.SSID, ngiScanInfo->AP.SSID, sizeof(scanInfo->AP.SSID));
    ncm_ngi_wifi_convert_ap_info_ngi_to_ncm(&scanInfo->APInfo, &ngiScanInfo->APInfo);
}


/***************************************************************************
 *          Private functions - Scan Cache
 ***************************************************************************/

#ifndef NCM_WIFI_NO_SCAN_CACHE

static void ncm_server_ngi_wifi_interface_scan_cache_init(
        ncm_server_interface_status * interface)
{
    ncm_ngi_interface_wifi_ctx_t * l_wifi_ctx = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_interface_scan_cache_init");

    NCM_COMMON_ASSERT( NULL != interface );
    NCM_COMMON_UNUSED_PARAM(interface);

    l_wifi_ctx = NCM_NGI_GET_WIFI_CTX(interface);
    l_wifi_ctx->numScanResultCache = 0U;
    l_wifi_ctx->scanResultCache = NULL;

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}


static SYSTEM_STATUS ncm_server_ngi_wifi_interface_scan_cache_alloc(
        ncm_server_interface_status   * interface,
        uint32_t                        numScanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_ngi_interface_wifi_ctx_t  * l_wifi_ctx = NULL;
    uint32_t                        l_scanCacheSize = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_interface_scan_cache_alloc");

    NCM_COMMON_ASSERT( NULL != interface );
    NCM_COMMON_UNUSED_PARAM(interface);

    l_wifi_ctx = NCM_NGI_GET_WIFI_CTX(interface);

    /* Exit with success if no scan result was present in cache. */
    if (NULL != l_wifi_ctx->scanResultCache)
    {
        NCM_LOG_ERROR(("A Wifi scan cache is already allocated at address %#x on interface \"%s\".",
                l_wifi_ctx->scanResultCache,
                interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }


    l_scanCacheSize = numScanInfo * sizeof(NCM_Wifi_ScanInfo_t);

    l_wifi_ctx->scanResultCache = NCM_SERVER_ALLOC(l_scanCacheSize);
    if (NULL == l_wifi_ctx->scanResultCache)
    {
        NCM_LOG_ERROR(("Failed to allocate Wifi scan cache of %u bytes on interface \"%s\".",
                l_scanCacheSize,
                interface->Name));
        l_status = NCM_STATUS_NO_MEMORY;
        goto Error;
    }

    memset(l_wifi_ctx->scanResultCache, 0, sizeof(l_scanCacheSize));
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Allocated WIFI scan cache (sizeof(NCM_Wifi_ScanInfo_t) = %u * %u entries = %u bytes) at address (%#x)->%#x on interface \"%s\".",
                sizeof(NCM_Wifi_ScanInfo_t), numScanInfo, l_scanCacheSize,
                l_wifi_ctx, l_wifi_ctx->scanResultCache,
                interface->Name));
#endif

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_ngi_wifi_interface_scan_cache_delete(
        ncm_server_interface_status * interface)
{
    ncm_ngi_interface_wifi_ctx_t * l_wifi_ctx = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_interface_scan_cache_delete");

    NCM_COMMON_ASSERT( NULL != interface );
    NCM_COMMON_UNUSED_PARAM(interface);

    l_wifi_ctx = NCM_NGI_GET_WIFI_CTX(interface);

    /* Exit with success if no scan result was present in cache. */
    if (NULL != l_wifi_ctx->scanResultCache)
    {
        memset(l_wifi_ctx->scanResultCache, 0, sizeof(l_wifi_ctx->numScanResultCache * sizeof(NCM_Wifi_ScanInfo_t)));
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Freeing and deleting WIFI scan cache at address (%#x)->%#x on the interface \"%s\".",
                l_wifi_ctx, l_wifi_ctx->scanResultCache, interface->Name));
#endif
        NCM_SERVER_FREE(l_wifi_ctx->scanResultCache);


        l_wifi_ctx->scanResultCache = NULL;
        l_wifi_ctx->numScanResultCache = 0U;

        NCM_LOG_INFO(("Deleted WIFI scan cache on interface \"%s\".", interface->Name));
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}


static bool ncm_server_ngi_wifi_is_looked_ap(
        const NCM_Wifi_AP_t   * current_ap,
        const NCM_Wifi_AP_t   * looked_ap,
        bool                  * match_on_bssid)
{
    bool l_is_looked_ap = false;

    if (ncm_server_wifi_bssid_is_any(&looked_ap->BSSID))
    {
        /* We are looking for SSID */
        l_is_looked_ap = (0 == strncmp((char*)looked_ap->SSID, (char*)current_ap->SSID, sizeof(looked_ap->SSID)));
        *match_on_bssid = false;
    }
    else
    {
        /* We are looking for BSSID */
        l_is_looked_ap = ncm_server_wifi_bssid_is_identical(&looked_ap->BSSID, &current_ap->BSSID);
        *match_on_bssid = l_is_looked_ap;
    }

    return l_is_looked_ap;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_interface_get_access_point_info_cached(
        ncm_server_interface_status   * interface,
        const NCM_Wifi_AP_t           * AP,
        NCM_Wifi_AP_Information_t     * APInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NO_EXIST;
    uint32_t                        l_scanIndex = 0U;
    NCM_Wifi_ScanInfo_t           * l_scanResult = NULL;
    ncm_ngi_interface_wifi_ctx_t  * l_wifi_ctx = NULL;
    bool                            l_match_on_bssid = false;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_interface_get_access_point_info_cached");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(APInfo != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);


    l_wifi_ctx = NCM_NGI_GET_WIFI_CTX(interface);

    for (l_scanIndex = 0U; l_scanIndex < l_wifi_ctx->numScanResultCache; l_scanIndex++)
    {
        l_scanResult = &l_wifi_ctx->scanResultCache[l_scanIndex];

        if (ncm_server_ngi_wifi_is_looked_ap(&l_scanResult->AP, AP, &l_match_on_bssid))
        {
            memcpy(APInfo, &l_scanResult->APInfo, sizeof(*APInfo));

            if (l_match_on_bssid) {
                NCM_LOG_INFO(("Found BSSID %02X:%02X:%02X:%02X:%02X:%02X in cached scan result on interface \"%s\".",
                        AP->BSSID.hwaddr[0], AP->BSSID.hwaddr[1], AP->BSSID.hwaddr[2], AP->BSSID.hwaddr[3], AP->BSSID.hwaddr[4], AP->BSSID.hwaddr[5],
                        interface->Name));
            }
            else {
                NCM_LOG_INFO(("Found SSID \"%s\" in cached scan result on interface \"%s\".",
                        AP->SSID,
                        interface->Name));
            }

            l_status = NCM_STATUS_OK;
            break;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#ifndef NCM_NGI_HELPER_WIFI_V1
static const NCM_Wifi_Encryption_t * ncm_server_ngi_wifi_encryption_list_get_entry(
        const NCM_Wifi_Encryption_t   * encryptionList,
        NCM_Wifi_EncryptionType_t       encryptionType)
{
    const NCM_Wifi_Encryption_t * l_encryption = NULL;
    uint32_t l_i = 0U;

    NCM_COMMON_ASSERT(encryptionList != NULL);

    for (l_i = 0U; l_i < NCM_WIFI_MAX_NUM_ENCRYPTIONS; l_i++)
    {
        if (encryptionList[l_i].encryptionType == encryptionType)
        {
            l_encryption = &(encryptionList[l_i]);
            break;
        }
    }
    return l_encryption;
}


/*! @brief  Return the AP encryption info from the scan cache. */
static SYSTEM_STATUS ncm_server_ngi_wifi_get_access_point_encryption_cached(
        ncm_server_interface_status * interface,
        const NCM_Wifi_AP_t       * AP,
        NCM_Wifi_EncryptionType_t   encryptionType,
        NCM_Wifi_Encryption_t     * encryption)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_Wifi_AP_Information_t l_APInfo;
    const NCM_Wifi_Encryption_t * l_encryption = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_get_access_point_encryption_cached");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(encryption != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);


    l_status = ncm_server_ngi_wifi_interface_get_access_point_info_cached(
                interface, AP, &l_APInfo);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve encryption info of AP \"%s\" from scan cache on interface \"%s\": %#x.",
                AP->SSID, interface->Name, l_status));
        goto Error;
    }

    l_encryption = ncm_server_ngi_wifi_encryption_list_get_entry(
            l_APInfo.encryptions,
            encryptionType);
    if (NULL == l_encryption)
    {
        l_status = NCM_STATUS_NO_EXIST;

        NCM_LOG_ERROR(("Encryption type %#x not supported by AP: %#x.",
                encryptionType, l_status));
        goto Error;
    }

    /* Return the encryption params. */
    memcpy(encryption, l_encryption, sizeof(*encryption));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Return the default ciphers for encryption type. */
static void ncm_server_ngi_wifi_get_default_encryption(
        NCM_Wifi_EncryptionType_t   encryptionType,
        NCM_Wifi_Encryption_t    *  defaultEncryption)
{
    static NCM_Wifi_Encryption_t s_def_encryption_none = {  NCM_WIFI_ENCRYPTION_NONE,
                                                            NCM_WIFI_CIPHER_SUITE_NONE,
                                                            NCM_WIFI_CIPHER_SUITE_NONE,
                                                            NCM_WIFI_AUTHENTICATION_SUITE_NONE};
    static NCM_Wifi_Encryption_t s_def_encryption_wep64 = { NCM_WIFI_ENCRYPTION_WEP64,
                                                            NCM_WIFI_CIPHER_SUITE_NONE,
                                                            NCM_WIFI_CIPHER_SUITE_NONE,
                                                            NCM_WIFI_AUTHENTICATION_SUITE_NONE};
    static NCM_Wifi_Encryption_t s_def_encryption_wep128 = {    NCM_WIFI_ENCRYPTION_WEP128,
                                                                NCM_WIFI_CIPHER_SUITE_NONE,
                                                                NCM_WIFI_CIPHER_SUITE_NONE,
                                                                NCM_WIFI_AUTHENTICATION_SUITE_NONE};
    static NCM_Wifi_Encryption_t s_def_encryption_wpa = {   NCM_WIFI_ENCRYPTION_WPA,
                                                            NCM_WIFI_CIPHER_SUITE_TKIP,
                                                            NCM_WIFI_CIPHER_SUITE_TKIP,
                                                            NCM_WIFI_AUTHENTICATION_SUITE_PSK};
    static NCM_Wifi_Encryption_t s_def_encryption_wpa2 = {  NCM_WIFI_ENCRYPTION_WPA2,
                                                            NCM_WIFI_CIPHER_SUITE_TKIP,
                                                            NCM_WIFI_CIPHER_SUITE_CCMP,
                                                            NCM_WIFI_AUTHENTICATION_SUITE_PSK};
    NCM_Wifi_Encryption_t * l_def_encryption = &s_def_encryption_none;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_get_default_encryption");

    NCM_COMMON_ASSERT(defaultEncryption != NULL);

    NCM_LOG_ERROR(("Getting default params for encryption type %s.",
            ncm_common_wifi_encryption_type_itos(encryptionType)));

    switch (encryptionType)
    {
        case NCM_WIFI_ENCRYPTION_NONE:
            l_def_encryption = &s_def_encryption_none;
            break;
        case NCM_WIFI_ENCRYPTION_WEP64:
            l_def_encryption = &s_def_encryption_wep64;
            break;
        case NCM_WIFI_ENCRYPTION_WEP128:
            l_def_encryption = &s_def_encryption_wep128;
            break;
        case NCM_WIFI_ENCRYPTION_WPA:
            l_def_encryption = &s_def_encryption_wpa;
            break;
        case NCM_WIFI_ENCRYPTION_WPA2:
            l_def_encryption = &s_def_encryption_wpa2;
            break;
        default:
            /* Should never happen, as check must be made before! */
            NCM_LOG_ERROR(("Wrong encryption type %s.",
                    ncm_common_wifi_encryption_type_itos(encryptionType)));

            l_def_encryption = &s_def_encryption_none;
            break;
    }

    memcpy(defaultEncryption, l_def_encryption, sizeof(*defaultEncryption));

    NCM_LOG_FN_EXIT(0U);
}
#endif  /* !NCM_NGI_HELPER_WIFI_V1 */

#endif  /* !NCM_WIFI_NO_SCAN_CACHE */


/***************************************************************************
 *          Private functions - Interface
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_wifi_get_capabilities(
                        ncm_server_interface_status * interface,
						NCM_Wifi_Capabilities_t * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWifiCapabilities l_ngiCapabilities;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_get_capabilities");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(capabilities != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.get_capabilities);

    l_ngi_status = g_ngi_ctx.wifi.get_capabilities(l_dev, &l_ngiCapabilities);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi get_capabilities error: %s.",
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    ncm_ngi_wifi_convert_capabilities_ngi_to_ncm(capabilities, &l_ngiCapabilities);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_interface_get_config(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_InterfaceConfig_t  * interfaceConfig)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWifiInterfaceConfig l_ngiInterfaceConfig;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_interface_get_config");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(interfaceConfig != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.interface_get_config);

    l_ngi_status = g_ngi_ctx.wifi.interface_get_config(l_dev, &l_ngiInterfaceConfig);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi interface_get_config error: %s.",
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    ncm_ngi_wifi_convert_interface_config_ngi_to_ncm(interfaceConfig, &l_ngiInterfaceConfig);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_reset_default_settings(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_reset_default_settings");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.reset_default_settings);

    l_ngi_status = g_ngi_ctx.wifi.reset_default_settings(l_dev);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi reset_default_settings error: %s.",
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - Scanning
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_wifi_scan_request(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_FrequencyBand_t    band)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_scan_request");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.scan_request);

    l_ngi_status = g_ngi_ctx.wifi.scan_request(l_dev, (uint8_t)band);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi scan_request error: %s.",
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_abort_scan_request(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_abort_scan_request");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.abort_scan_request);

    l_ngi_status = g_ngi_ctx.wifi.abort_scan_request(l_dev);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi abort_scan_request error: %s.",
                ncm_ngi_status_itos(l_ngi_status)));
        /* CQ1010683: in case of NGI connection error, launch a reconnection.
         * For now, this is not generalized to all functions. Only here to be tested during Test U.
         */
        NCM_NGI_CATCH_ERROR(l_ngi_status);
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_get_num_scan_result_entries(
                        ncm_server_interface_status * interface,
                        uint32_t              * numScanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_get_num_scan_result_entries");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(numScanInfo != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.get_num_scan_result_entries);

    l_ngi_status = g_ngi_ctx.wifi.get_num_scan_result_entries(l_dev, numScanInfo);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi get_num_scan_result_entries error: %s.",
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_scan_retrieve_results(
                        ncm_server_interface_status * interface,
                        uint32_t                scanIndex,
                        NCM_Wifi_ScanInfo_t   * scanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWifiScanInfo l_ngiScanInfo;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_scan_retrieve_results");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(scanInfo != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.scan_retrieve_results);

    l_ngi_status = g_ngi_ctx.wifi.scan_retrieve_results(l_dev, scanIndex, &l_ngiScanInfo);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi scan_retrieve_results error: %s.",
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    ncm_ngi_wifi_convert_scan_info_ngi_to_ncm(scanInfo, &l_ngiScanInfo);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#ifndef NCM_WIFI_NO_SCAN_CACHE

static SYSTEM_STATUS ncm_server_ngi_wifi_get_num_scan_result_entries_cached(
                        ncm_server_interface_status * interface,
                        uint32_t              * numScanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_ngi_interface_wifi_ctx_t * l_wifi_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_get_num_scan_result_entries_cached");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(numScanInfo != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    l_wifi_ctx = NCM_NGI_GET_WIFI_CTX(interface);

    *numScanInfo = l_wifi_ctx->numScanResultCache;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_scan_retrieve_results_cached(
                        ncm_server_interface_status * interface,
                        uint32_t                scanIndex,
                        NCM_Wifi_ScanInfo_t   * scanInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_ngi_interface_wifi_ctx_t * l_wifi_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_scan_retrieve_results_cached");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(scanInfo != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);


    l_wifi_ctx = NCM_NGI_GET_WIFI_CTX(interface);

    if (scanIndex >= l_wifi_ctx->numScanResultCache)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi Wrong Scan Result idx %d. Max is %d.",
                scanIndex, (l_wifi_ctx->numScanResultCache-1)));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    if ((0U == l_wifi_ctx->numScanResultCache)
        || (NULL == l_wifi_ctx->scanResultCache))
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi No scan result in cache."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    memcpy(scanInfo, &l_wifi_ctx->scanResultCache[scanIndex], sizeof(*scanInfo));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#endif /* !NCM_WIFI_NO_SCAN_CACHE */


/***************************************************************************
 *          Private functions - Statistics and Data
 ***************************************************************************/

#ifndef NCM_WIFI_NO_SCAN_CACHE

static SYSTEM_STATUS ncm_server_ngi_wifi_get_access_point_info_cached(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t         * AP,
                        NCM_Wifi_AP_Information_t   * APInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NO_EXIST;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_get_access_point_info_cached");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(APInfo != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    l_status = ncm_server_ngi_wifi_interface_get_access_point_info_cached(
            interface, AP, APInfo);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#else

static SYSTEM_STATUS ncm_server_ngi_wifi_get_access_point_info(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t         * AP,
                        NCM_Wifi_AP_Information_t   * APInfo)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWifiAPInformation l_ngiAPInfo;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_get_access_point_info");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(APInfo != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.get_access_point_info);

    /* Warning: we pass a pointer of pointer. */
    l_ngi_status = g_ngi_ctx.wifi.get_access_point_info(l_dev, &AP->BSSID.hwaddr, &l_ngiAPInfo);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi get_access_point_info error: %s.",
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    ncm_ngi_wifi_convert_ap_info_ngi_to_ncm(APInfo, &l_ngiAPInfo);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#endif /* !NCM_WIFI_NO_SCAN_CACHE */


/***************************************************************************
 *          Private functions - Station
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_wifi_set_connection_config(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t * AP,
                        const ncm_server_wifi_connect_t * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWifiConnect  l_ngiConnectionKey;
#if !(defined NCM_NGI_HELPER_WIFI_V1) && !(defined NCM_WIFI_NO_SCAN_CACHE)
    NCM_Wifi_Encryption_t l_encryption;
#endif

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_set_connection_config");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(connectionKey != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    ncm_ngi_wifi_convert_connect_to_ngi(&l_ngiConnectionKey, &connectionKey->key, connectionKey->isAscii);

#if !(defined NCM_NGI_HELPER_WIFI_V1)
    /* CQ1204376 : force the WEP authentication to both Open and Shared mode.
     * Currently, client do not configure it. */
    if ((NGI_WIFI_ENCRYPTION_WEP64 == l_ngiConnectionKey.encryptionType) ||
        (NGI_WIFI_ENCRYPTION_WEP128 == l_ngiConnectionKey.encryptionType))
    {
        NCM_COMMON_BITFIELD_SET_BIT(l_ngiConnectionKey.u.WEP128.authAlg,
                (NGI_WIFI_WEP_AUTH_ALG_OPEN | NGI_WIFI_WEP_AUTH_ALG_SHARED_KEY));
    }
#endif

#if (!(defined NCM_NGI_HELPER_WIFI_V1) && !(defined NCM_WIFI_NO_SCAN_CACHE))
    l_status = ncm_server_ngi_wifi_get_access_point_encryption_cached(
            interface, AP,
            connectionKey->key.encryptionType,
            &l_encryption);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_WARN(("Failed to retrieve AP encryption info on interface \"%s\": %#x.",
                interface->Name, l_status));
        NCM_LOG_WARN(("Default params for encryption type %s will be applied.",
                ncm_common_wifi_encryption_type_itos(connectionKey->key.encryptionType)));

        ncm_server_ngi_wifi_get_default_encryption(
                connectionKey->key.encryptionType,
                &l_encryption);

        l_status = NCM_STATUS_OK;

    }

    l_ngi_status = g_ngi_ctx.wifi.set_connection_config_ex(
            l_dev,
            (NGIWifiAP *)AP,
            (NGIWifiEncryption*)&l_encryption,
            &l_ngiConnectionKey);
#else
    l_ngi_status = g_ngi_ctx.wifi.set_connection_config(
            l_dev,
            (NGIWifiAP *)AP,
            &l_ngiConnectionKey);
#endif
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi set_connection_config error for interface \"%s\": %s.",
                interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_get_connection_config(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_AP_t * AP,
                        ncm_server_wifi_connect_t * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    uint32_t    l_ngiConnectionStatus = 0U;
    NGIWifiConnect  l_ngiConnectionKey;
#if !(defined NCM_NGI_HELPER_WIFI_V1) && !(defined NCM_WIFI_NO_SCAN_CACHE)
    NGIWifiEncryption l_ngiEncryption;
#endif

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_get_connection_config");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(AP != NULL);
    NCM_COMMON_ASSERT(connectionKey != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

#if (!(defined NCM_NGI_HELPER_WIFI_V1) && !(defined NCM_WIFI_NO_SCAN_CACHE))
    l_ngi_status = g_ngi_ctx.wifi.get_connection_info_ex(
            l_dev,
            (NGIWifiAP *) AP,
            &l_ngiEncryption,
            &l_ngiConnectionKey,
            &l_ngiConnectionStatus);
#else
    l_ngi_status = g_ngi_ctx.wifi.get_connection_info(
            l_dev,
            (NGIWifiAP *) AP, &l_ngiConnectionKey,
            &l_ngiConnectionStatus);
#endif
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi get_connection_info error for interface \"%s\": %s.",
                interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    ncm_ngi_wifi_convert_connect_to_ncm(&connectionKey->key, &connectionKey->isAscii, &l_ngiConnectionKey);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_get_connection_status(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_ConnectionStatus_t * connectionStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWifiAP l_AP;
    NGIWifiConnect l_ngiConnectionKey;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_get_connection_status");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(connectionStatus != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);


    memset(&l_AP, 0, sizeof(NGIWifiAP));
    memset(&l_ngiConnectionKey, 0, sizeof(NGIWifiConnect));

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_status = g_ngi_ctx.wifi.get_connection_info(l_dev,
            (NGIWifiAP *)&l_AP, (NGIWifiConnect *)&l_ngiConnectionKey,
            (uint32_t *)connectionStatus);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi get_connection_info error for interface \"%s\": %s.",
                interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - Power control
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_wifi_power_control(
                        ncm_server_interface_status * interface,
                        uint32_t powerState)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_power_control");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_status = g_ngi_ctx.wifi.power_control(l_dev, powerState);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi power_control error for interface \"%s\": %s.",
                interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_power_get_state(
                        ncm_server_interface_status * interface,
						uint32_t * powerState)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_power_get_state");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(powerState != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_status = g_ngi_ctx.wifi.power_get_state(l_dev, powerState);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi power_get_state error for interface \"%s\": %s.",
                interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - WPS
 ***************************************************************************/

/*! @brief  Function converting NCM WPS registrar to XWIFI WPS registrar_ex. */
static void ncm_server_ngi_wifi_convert_wps_register_ncm_to_xwifi(
                        NGIWifiRegister              * ngiwifiWpsRegisterEx,
                        const NCM_Wifi_Register_Ex_t * ncmWPSRegister)
{
    ngiwifiWpsRegisterEx->deviceConfigMethod  = ncmWPSRegister->deviceConfigMethod;
    ngiwifiWpsRegisterEx->devicePwdType       = ncmWPSRegister->devicePwdType;
    ngiwifiWpsRegisterEx->devicePwdLength     = ncmWPSRegister->devicePwdLength;
    memcpy(ngiwifiWpsRegisterEx->UUID, ncmWPSRegister->UUID, sizeof(NCM_Wifi_UUID_t));
    memcpy(ngiwifiWpsRegisterEx->devicePwd, ncmWPSRegister->devicePwd, sizeof(NGIWifiDevicePwd));
}

/*! @brief  Function converting NCM WPS registrar to XWIFI WPS registrar_ex. */
static SYSTEM_STATUS ncm_server_ngi_wifi_wps_initiate_registration(
                        ncm_server_interface_status  * interface,
                        const NCM_Wifi_Register_Ex_t * registerInfoEx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWifiRegister l_registerInfo;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_wps_initiate_registration");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(registerInfoEx != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    ncm_server_ngi_wifi_convert_wps_register_ncm_to_xwifi(&l_registerInfo, registerInfoEx);

    l_ngi_status = g_ngi_ctx.wifi.wps_initiate_registration(l_dev, (NGIWifiRegister*)&l_registerInfo);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi wps_initiate_registration error for interface \"%s\": %s.",
                interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_wps_cancel_registration(
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_wps_cancel_registration");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_status = g_ngi_ctx.wifi.wps_cancel_registration(l_dev);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi wps_cancel_registration error for interface \"%s\": %s.",
                interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_ngi_wifi_wps_get_credentials(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_Credentials_t * credentials)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_wps_get_credentials");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(credentials != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_status = g_ngi_ctx.wifi.wps_get_credentials(l_dev, (NGIWifiCredentials *) credentials);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi wps_get_credentials error for interface \"%s\": %s.",
                interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_wps_generate_dev_pwd(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_DevicePwd_t * devicePwd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_wps_generate_dev_pwd");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(devicePwd != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_status = g_ngi_ctx.wifi.wps_generate_dev_pwd(l_dev, (NGIWifiDevicePwd *) devicePwd);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi wps_generate_dev_pwd error for interface \"%s\": %s.",
                interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - Access Point
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_wifi_ap_set_config(
						ncm_server_interface_status       * interface,
                        const ncm_server_wifi_ap_config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWifiAPConfig l_ngiConfig;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_ap_set_config");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.ap_configure);

    ncm_ngi_wifi_convert_ap_config_ncm_to_ngi(&l_ngiConfig, &config->apConfig, config->isAscii);

    l_ngi_status = g_ngi_ctx.wifi.ap_configure(l_dev, &l_ngiConfig);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi ap_configure error on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_ap_get_config(
                        ncm_server_interface_status * interface,
                        ncm_server_wifi_ap_config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWifiAPConfig l_ngiConfig;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_ap_get_config");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.ap_get_config);

    memset(&l_ngiConfig, 0, sizeof(NGIWifiAPConfig));

    l_ngi_status = g_ngi_ctx.wifi.ap_get_config(l_dev, &l_ngiConfig);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi ap_get_config error on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    ncm_ngi_wifi_convert_ap_config_ngi_to_ncm(&config->apConfig, &config->isAscii, &l_ngiConfig);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_ap_get_num_associated_devices(
                        ncm_server_interface_status * interface,
                        uint32_t            * numDevicesReturned)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_ap_get_num_associated_devices");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(numDevicesReturned != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.ap_get_num_associated_devices);

    l_ngi_status = g_ngi_ctx.wifi.ap_get_num_associated_devices(l_dev, numDevicesReturned);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi get_num_associated_devices error on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wifi_ap_get_associated_device_addr(
                        ncm_server_interface_status * interface,
                        uint32_t            deviceIndex,
                        NCM_Wifi_MacAddress_t * addr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWifiMacAddress l_ngi_addr;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_ap_get_associated_device_addr");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(addr != NULL);
    NCM_COMMON_UNUSED_PARAM(interface);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wifi.ap_get_associated_device_addr);

    l_ngi_status = g_ngi_ctx.wifi.ap_get_associated_device_addr(l_dev,
            deviceIndex, &l_ngi_addr);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - Wifi ap_get_associated_device_addr error on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    memcpy(addr, l_ngi_addr, sizeof(*addr));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Global virtual table
 ***************************************************************************/

static const struct ncm_wifi_vt g_ncm_ngi_wifi_vt = {

        ncm_server_ngi_wifi_get_capabilities,

        ncm_server_ngi_wifi_interface_get_config,
        ncm_server_ngi_wifi_reset_default_settings,

        ncm_server_ngi_wifi_scan_request,
        ncm_server_ngi_wifi_abort_scan_request,
#ifndef NCM_WIFI_NO_SCAN_CACHE
        ncm_server_ngi_wifi_get_num_scan_result_entries_cached,
        ncm_server_ngi_wifi_scan_retrieve_results_cached,
        ncm_server_ngi_wifi_get_access_point_info_cached,
#else
        ncm_server_ngi_wifi_get_num_scan_result_entries,
        ncm_server_ngi_wifi_scan_retrieve_results,
        ncm_server_ngi_wifi_get_access_point_info,
#endif

        ncm_server_ngi_wifi_set_connection_config,
        ncm_server_ngi_wifi_get_connection_config,
        ncm_server_ngi_wifi_get_connection_status,
#ifdef NCM_WIFI_ADVANCED
        ncm_server_ngi_wifi_connect,
        ncm_server_ngi_wifi_disconnect,
#endif
        ncm_server_ngi_wifi_power_control,
        ncm_server_ngi_wifi_power_get_state,
        ncm_server_ngi_wifi_wps_initiate_registration,
        ncm_server_ngi_wifi_wps_cancel_registration,
        ncm_server_ngi_wifi_wps_get_credentials,
        ncm_server_ngi_wifi_wps_generate_dev_pwd,
        ncm_server_ngi_wifi_ap_set_config,
        ncm_server_ngi_wifi_ap_get_config,
        ncm_server_ngi_wifi_ap_get_num_associated_devices,
        ncm_server_ngi_wifi_ap_get_associated_device_addr
};

/***************************************************************************
 *          Public functions
 ***************************************************************************/

#ifndef NCM_WIFI_NO_SCAN_CACHE

#define NCM_WIFI_SCAN_CACHE_MAX_ENTRIES (20U)

/*! @brief  Scan completed callback. */
void ncm_server_ngi_wifi_interface_scan_completed_cb(
        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_numScanInfo = 0U, l_scanIndex = 0U;
    ncm_ngi_interface_wifi_ctx_t * l_wifi_ctx = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_interface_scan_completed_cb");

    NCM_COMMON_ASSERT(interface != NULL);


    l_status = ncm_server_ngi_wifi_get_num_scan_result_entries(
            interface,
            &l_numScanInfo);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieved number of scan result on interface \"%s\": %#x.",
                interface->Name, l_status));
        goto Error;
    }

    /* Remove previous scan cache, and allocate a new one. */
    ncm_server_ngi_wifi_interface_scan_cache_delete(interface);

    /* If no result, exit silently. */
    if (0U == l_numScanInfo)
    {
        NCM_LOG_INFO(("No scan result on interface \"%s\".", interface->Name));
        goto Error;
    }

    /* Limit the number of result we will cache. */
    l_numScanInfo = NCM_COMMON_MIN(l_numScanInfo, NCM_WIFI_SCAN_CACHE_MAX_ENTRIES);

    l_status = ncm_server_ngi_wifi_interface_scan_cache_alloc(
            interface,
            l_numScanInfo);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate Wifi scan cache on interface \"%s\": %#x.",
                interface->Name, l_status));
        goto Error;
    }


    l_wifi_ctx = NCM_NGI_GET_WIFI_CTX(interface);

    for (l_scanIndex = 0U; l_scanIndex < l_numScanInfo; l_scanIndex++)
    {
        l_status = ncm_server_ngi_wifi_scan_retrieve_results(
                interface,
                l_scanIndex,
                &l_wifi_ctx->scanResultCache[l_scanIndex]);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to retrieved Wifi scan result at idx %u on interface \"%s\": %#x.",
                    l_scanIndex, interface->Name, l_status));
            goto Error;
        }

        l_wifi_ctx->numScanResultCache++;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}

#endif /* !NCM_WIFI_NO_SCAN_CACHE */

SYSTEM_STATUS ncm_server_ngi_wifi_init_event_queue(
                        int * event_queue_fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;
    uint32_t l_events_mask;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_init_event_queue");


    /* Initialize the event queue */
    l_ngi_status = g_ngi_ctx.wifi.open_event_queue(event_queue_fd);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - wifi.open_event_queue error: \"%s\".",
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Subscribe to WIFI connection events */
    l_events_mask = (NGI_WIFI_EVENT_SCAN_COMPLETED|
            NGI_WIFI_EVENT_CONNECTION_ESTABLISHED|
            NGI_WIFI_EVENT_CONNECTION_DROPPED|
            NGI_WIFI_EVENT_FAILED_NODEVICE|
            NGI_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL|
            NGI_WIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED|
            NGI_WIFI_EVENT_WPS_REGISTRATION_FAILED|
            NGI_WIFI_EVENT_WPS_INVALID_PIN|
            NGI_WIFI_EVENT_AP_STA_ASSOCIATED|
            NGI_WIFI_EVENT_AP_STA_DISASSOCIATED|
            NGI_WIFI_EVENT_DEVICE_CONNECTED);

    l_ngi_status = g_ngi_ctx.wifi.subscribe_events(*event_queue_fd, l_events_mask);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - wifi.subscribe_events error: \"%s\". Closing the event queue %d.",
                ncm_ngi_status_itos(l_ngi_status),
                *event_queue_fd));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);

        (void)g_ngi_ctx.wifi.close_event_queue(*event_queue_fd);

        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ngi_wifi_term_event_queue(
                        int event_queue_fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_term_event_queue");


    /* Initialize the event queue */
    l_ngi_status = g_ngi_ctx.wifi.close_event_queue(event_queue_fd);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - wifi.close_event_queue error: \"%s\".",
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ngi_wifi_interface_init(
                    ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_Wifi_Capabilities_t l_capabilities;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_interface_init");


    /* Init the Wifi context. */
#ifndef NCM_WIFI_NO_SCAN_CACHE
    ncm_server_ngi_wifi_interface_scan_cache_init(interface);
#endif

    /* Retrieve the Wifi capabilities for this interface. */
    l_status = ncm_server_ngi_wifi_get_capabilities(
                    interface,
                    &l_capabilities);

    /* Set the Wifi virtual table for this interface. */
    interface->wifi = &g_ncm_ngi_wifi_vt;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ngi_wifi_interface_uninit(
                    ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wifi_interface_uninit");


    /* Uninit the Wifi context. */
#ifndef NCM_WIFI_NO_SCAN_CACHE
    ncm_server_ngi_wifi_interface_scan_cache_delete(interface);
#endif

    /* Unset the Wifi virtual table for this interface. */
    interface->wifi = NULL;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
