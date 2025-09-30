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

/**************************/
/*        Include         */
/**************************/
#include <string.h>

#include <ncm_network_config.h>
#include <ncm_server_wifi.h>
#include <ncm_server_conf_wifi.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_WIFI_PASSPHRASE_LENGTH_WEP64_ASCII      (5U)
#define NCM_WIFI_PASSPHRASE_LENGTH_WEP64_HEXA       (10U)
#define NCM_WIFI_PASSPHRASE_LENGTH_WEP128_ASCII     (13U)
#define NCM_WIFI_PASSPHRASE_LENGTH_WEP128_HEXA      (26U)
#define NCM_WIFI_PASSPHRASE_LENGTH_WPA_MIN_ASCII    (8U)
#define NCM_WIFI_PASSPHRASE_LENGTH_WPA_MAX_ASCII    (63U)
#define NCM_WIFI_PASSPHRASE_LENGTH_WPA_HEXA         (64U)


/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_CHECK_INTERFACE_IS_WIFI_GOTO_ERROR(interface_status_list, interface_name)       \
    do {                                                                                    \
        NCM_IF_Type_t       l_type;                                                         \
        l_status = ncm_server_interface_get_type(                                           \
                            interface_status_list,                                          \
                            interface_name,                                                 \
                            &l_type);                                                       \
        if (!SYSTEM_STATUS_IS_OK(l_status))                                                 \
        {                                                                                   \
            NCM_LOG_ERROR(("Failed to retrieve type of interface \"%s\": %#x.",             \
                    interface_name, l_status));                                             \
            goto Error;                                                                     \
        }                                                                                   \
        if (l_type != NCM_IF_TYPE_WIFI)                                                     \
        {                                                                                   \
            NCM_LOG_ERROR(("Interface \"%s\" is not wifi (type = %#x).",                    \
                    interface_name, l_type));                                               \
            l_status = NCM_STATUS_NOT_SUPPORTED;                                            \
            goto Error;                                                                     \
        }                                                                                   \
    } while (0)


/***************************************************************************
 *          Structures
 ***************************************************************************/

struct ncm_wifi_sta_config {
    NCM_Wifi_AP_t           AP;
    ncm_server_wifi_connect_t connectionKey;
};

struct ncm_wifi_ap_config {
    ncm_server_wifi_ap_config_t AP_config;
};

struct ncm_wifi_interface_config {
    NCM_Wifi_PowerState_t  powerState;    /*!< @brief  power on/off state of the wifi interface */
};


/***************************************************************************
 *          Static Functions protoypes
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_conf_wifi_get_sta_connection_config_int(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_AP_t                     * AP,
        ncm_server_wifi_connect_t         * connectionKey);

static SYSTEM_STATUS ncm_server_conf_wifi_set_sta_connection_config_int(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_AP_t               * AP,
        const ncm_server_wifi_connect_t   * connectionKey,
        SYSTEMUTIL_CTX_Context              ctx);

static SYSTEM_STATUS ncm_server_conf_wifi_ap_set_config_int(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const ncm_server_wifi_ap_config_t * apConfig,
        SYSTEMUTIL_CTX_Context              ctx);

static SYSTEM_STATUS ncm_server_conf_wifi_ap_get_config_int(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        ncm_server_wifi_ap_config_t       * apConfig);

static SYSTEM_STATUS ncm_server_conf_wifi_connection_get_passphrase(
        const NCM_Wifi_Connect_t  * connectionKey,
        NCM_Wifi_Passphrase_t       passphrase);


/***************************************************************************
 *          Static Functions
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_conf_wifi_sta_alloc_config(
        ncm_wifi_sta_config_t **wifi_sta_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_sta_alloc_config");
    NCM_COMMON_ASSERT(NULL != wifi_sta_config);

    l_status = ncm_server_alloc(
            wifi_sta_config, sizeof(**wifi_sta_config), "ncm_wifi_sta_config_t");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_ap_alloc_config(
        ncm_wifi_ap_config_t **wifi_ap_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_ap_alloc_config");
    NCM_COMMON_ASSERT(NULL != wifi_ap_config);

    l_status = ncm_server_alloc(
            wifi_ap_config, sizeof(**wifi_ap_config), "ncm_wifi_ap_config_t");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_interface_alloc_config(
        ncm_wifi_interface_config_t **wifi_interface_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_interface_alloc_config");
    NCM_COMMON_ASSERT(NULL != wifi_interface_config);

    l_status = ncm_server_alloc(
            wifi_interface_config, sizeof(**wifi_interface_config), "ncm_wifi_interface_config_t");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static bool ncm_server_conf_wifi_sta_conf_ap_has_changed(
        const NCM_Wifi_AP_t         * old_AP,
        const NCM_Wifi_AP_t         * new_AP)
{
    bool l_has_changed = (0 != strncmp((char*)old_AP->SSID, (char*)new_AP->SSID, sizeof(NCM_Wifi_SSID_t))) ? true : false;
    return l_has_changed;
}


static bool ncm_server_conf_wifi_sta_conf_connection_has_changed(
        const ncm_server_wifi_connect_t   * old_connection,
        const ncm_server_wifi_connect_t   * new_connection)
{
    bool l_has_changed = (0 != memcmp(old_connection, new_connection, sizeof(*old_connection))) ? true : false;
    return l_has_changed;
}


static SYSTEM_STATUS ncm_server_conf_wifi_sta_conf_has_changed(
        ncm_server_interface_status_list_t  interface_status_list,
        ncm_server_interface_config_list_t  old_ifconfig_list,
        const ncm_server_interface        * new_interface_config,
        bool                              * sta_has_changed)
{
    SYSTEM_STATUS           l_status = NCM_STATUS_OK;
    NCM_Wifi_AP_t           l_old_AP;
    ncm_server_wifi_connect_t l_old_connectionKey;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_sta_conf_has_changed");

    NCM_COMMON_ASSERT(NULL != new_interface_config);
    NCM_COMMON_ASSERT(NULL != sta_has_changed);


    memset(&l_old_AP, 0, sizeof(l_old_AP));
    memset(&l_old_connectionKey, 0, sizeof(l_old_connectionKey));

    /* By default. */
    *sta_has_changed = false;


    /* First, check a conf is present. */
    if (NULL == new_interface_config->wifi_sta_config)
    {
        /* No WIFI STA configuration on interface. */
        goto Error;
    }

    /* Retrieve the old config. */
    l_status = ncm_server_conf_wifi_get_sta_connection_config_int(
            old_ifconfig_list,
            interface_status_list,
            new_interface_config->Name,
            &l_old_AP, &l_old_connectionKey);
    /* Happens when the interface has been removed. */
    if (NCM_STATUS_NO_INTERFACE == l_status)
    {
        NCM_LOG_WARN(("The interface \"%s\" is no more present: %#lx.",
                new_interface_config->Name, l_status));
        l_status = NCM_STATUS_OK;
        goto Error;
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve old WIFI STA configuration on interface \"%s\": %#lx.",
                new_interface_config->Name, l_status));
        goto Error;
    }

    /* The WIFI STA conf has changed on this interface. */
    if (ncm_server_conf_wifi_sta_conf_ap_has_changed(&l_old_AP, &new_interface_config->wifi_sta_config->AP))
    {
        *sta_has_changed = true;
    }
    else if (ncm_server_conf_wifi_sta_conf_connection_has_changed(&l_old_connectionKey, &new_interface_config->wifi_sta_config->connectionKey))
    {
        *sta_has_changed = true;
    }
    else {
        /* MISRA */
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_ap_conf_has_changed(
        ncm_server_interface_status_list_t  interface_status_list,
        ncm_server_interface_config_list_t  old_ifconfig_list,
        const ncm_server_interface        * new_interface_config,
        bool                              * ap_has_changed)
{
    SYSTEM_STATUS           l_status = NCM_STATUS_OK;
    ncm_server_wifi_ap_config_t l_old_AP_config;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_ap_conf_has_changed");

    NCM_COMMON_ASSERT(NULL != new_interface_config);
    NCM_COMMON_ASSERT(NULL != ap_has_changed);

    memset(&l_old_AP_config, 0, sizeof(l_old_AP_config));

    /* By default. */
    *ap_has_changed = false;


    /* First, check a conf is present. */
    if (NULL == new_interface_config->wifi_ap_config)
    {
        /* No WIFI AP configuration on interface. */
        goto Error;
    }

    /* Retrieve the old config. */
    l_status = ncm_server_conf_wifi_ap_get_config_int(
            old_ifconfig_list,
            interface_status_list,
            new_interface_config->Name,
            &l_old_AP_config);
    /* Happens when the interface has been removed. */
    if (NCM_STATUS_NO_INTERFACE == l_status)
    {
        NCM_LOG_WARN(("The interface \"%s\" is no more present: %#lx.",
                new_interface_config->Name, l_status));
        l_status = NCM_STATUS_OK;
        goto Error;
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve old WIFI AP configuration on interface \"%s\": %#lx.",
                new_interface_config->Name, l_status));
        goto Error;
    }

    /* The WIFI AP conf has changed on this interface. */
    if (0 != memcmp(&l_old_AP_config, new_interface_config->wifi_ap_config, sizeof(l_old_AP_config)))
    {
        *ap_has_changed = true;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_conf_wifi_interface_conf_has_changed(
        ncm_server_interface_status_list_t  interface_status_list,
        ncm_server_interface_config_list_t  old_ifconfig_list,
        ncm_server_interface  * new_interface_config,
        bool                  * interface_has_changed)
{
    SYSTEM_STATUS           l_status = NCM_STATUS_OK;
    uint32_t    l_old_power_state;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_interface_conf_has_changed");
    NCM_COMMON_ASSERT(NULL != new_interface_config);
    NCM_COMMON_ASSERT(NULL != interface_has_changed);
    NCM_COMMON_UNUSED_PARAM(interface_status_list);
    NCM_COMMON_UNUSED_PARAM(old_ifconfig_list);

    /* By default. */
    *interface_has_changed = false;

    /* First, check a conf is present. */
    if (NULL == new_interface_config->wifi_interface_config)
    {
        /* No WIFI Interface configuration on interface. */
        goto Error;
    }

    l_status = ncm_server_wifi_power_get_state(
            interface_status_list,
            new_interface_config->Name,
            &l_old_power_state);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve WIFI Interface power_state on interface \"%s\": %#lx.",
                new_interface_config->Name, l_status));
        goto Error;
    }

    /* The WIFI Interface conf has changed on this interface. */
    if (new_interface_config->wifi_interface_config->powerState != l_old_power_state)
    {
        *interface_has_changed = true;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Processing function called for the "new" interface config list,
 * which will compare the added and changed WIFI config with the "old" list. */
static SYSTEM_STATUS ncm_server_conf_wifi_apply_process_func(
        SYSTEMUTIL_DLIST_List_t new_list,
        SYSTEMUTIL_DLIST_List_t old_list,
        void * new_data,
        void * context)
{
    SYSTEM_STATUS                        l_status = NCM_STATUS_OK;
    ncm_server_interface_status_list_t * l_interface_status_list = context;
    ncm_server_interface_config_list_t   l_old_ifconfig_list =  old_list;
    ncm_server_interface               * l_new_ifconfig = new_data;
    bool                                 l_sta_has_changed = false, l_ap_has_changed = false;
    bool                                 l_interface_has_changed = false;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_apply_process_func");
    NCM_COMMON_ASSERT(NULL != l_old_ifconfig_list);
    NCM_COMMON_ASSERT(NULL != l_interface_status_list);
    NCM_COMMON_ASSERT(NULL != l_new_ifconfig);
    NCM_COMMON_UNUSED_PARAM(new_list);


    /* If the WIFI STA config has changed, we can apply it. */
    l_status = ncm_server_conf_wifi_sta_conf_has_changed(
            *l_interface_status_list,
            l_old_ifconfig_list,
            l_new_ifconfig,
            &l_sta_has_changed);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not check the WIFI STA config changes on interface \"%s\": %#x.",
                l_new_ifconfig->Name,
                l_status));
        goto Error;
    }

    /* If the WIFI AP config has changed, we can apply it. */
    l_status = ncm_server_conf_wifi_ap_conf_has_changed(
            *l_interface_status_list,
            l_old_ifconfig_list,
            l_new_ifconfig,
            &l_ap_has_changed);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not check the WIFI AP config changes on interface \"%s\": %#x.",
                l_new_ifconfig->Name,
                l_status));
        goto Error;
    }

    /* If the WIFI Interface config has changed, we can apply it. */
    l_status = ncm_server_conf_wifi_interface_conf_has_changed(
            *l_interface_status_list,
            l_old_ifconfig_list,
            l_new_ifconfig,
            &l_interface_has_changed);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not check the WIFI Interface config changes on interface \"%s\": %#x.",
                l_new_ifconfig->Name,
                l_status));
        goto Error;
    }

    if (l_sta_has_changed)
    {
        l_status = ncm_server_wifi_set_connection_config(
                        *l_interface_status_list,
                        l_new_ifconfig->Name,
                        &l_new_ifconfig->wifi_sta_config->AP,
                        &l_new_ifconfig->wifi_sta_config->connectionKey);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Could not set the WIFI STA config on interface \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
            goto Error;
        }
    }

    if (l_ap_has_changed)
    {
        l_status = ncm_server_wifi_ap_set_config(
                        *l_interface_status_list,
                        l_new_ifconfig->Name,
                        &l_new_ifconfig->wifi_ap_config->AP_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Could not set the WIFI AP config on interface \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
            goto Error;
        }
    }

    if (l_interface_has_changed)
    {
        l_status = ncm_server_wifi_power_control(
                        *l_interface_status_list,
                        l_new_ifconfig->Name,
                        l_new_ifconfig->wifi_interface_config->powerState);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Could not set the WIFI Interface powerState on interface \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_connection_fill_passphrase_wep64(
        NCM_Wifi_Connect_t        * connectionKey,
        bool                      * isAscii,
        const NCM_Wifi_Passphrase_t passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t key_bin_size = (uint32_t)sizeof(connectionKey->u.WEP64.key[0]);
    uint32_t passphrase_len = strlen(passphrase);

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_connection_fill_passphrase_wep64");


    connectionKey->encryptionType = NCM_WIFI_ENCRYPTION_WEP64;

    if (passphrase_len == NCM_WIFI_PASSPHRASE_LENGTH_WEP64_ASCII)
    {
        memcpy(connectionKey->u.WEP64.key[0], passphrase, (size_t)key_bin_size);
        *isAscii = true;
    }
    else if (passphrase_len == NCM_WIFI_PASSPHRASE_LENGTH_WEP64_HEXA)
    {
        l_status = ncm_hexa_str_to_bin(connectionKey->u.WEP64.key[0], &key_bin_size, passphrase);
        *isAscii = false;
    }
    else
    {
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_connection_fill_passphrase_wep128(
        NCM_Wifi_Connect_t        * connectionKey,
        bool                      * isAscii,
        const NCM_Wifi_Passphrase_t passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t key_bin_size = (uint32_t)sizeof(connectionKey->u.WEP128.key[0]);
    uint32_t passphrase_len = strlen(passphrase);

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_connection_fill_passphrase_wep128");


    connectionKey->encryptionType = NCM_WIFI_ENCRYPTION_WEP128;

    if (passphrase_len == NCM_WIFI_PASSPHRASE_LENGTH_WEP128_ASCII)
    {
        memcpy(connectionKey->u.WEP128.key[0], passphrase, (size_t)key_bin_size);
        *isAscii = true;
    }
    else if (passphrase_len == NCM_WIFI_PASSPHRASE_LENGTH_WEP128_HEXA)
    {
        l_status = ncm_hexa_str_to_bin(connectionKey->u.WEP128.key[0], &key_bin_size, passphrase);
        *isAscii = false;
    }
    else
    {
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_connection_fill_passphrase_open(
        NCM_Wifi_Connect_t        * connectionKey,
        bool                      * isAscii,
        const NCM_Wifi_Passphrase_t passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t passphrase_len = strlen(passphrase);

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_connection_fill_passphrase_open");

    /* Only an empty passphrase is allowed. */
    if (0U != passphrase_len)
    {
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    /* Erase the connection key. */
    memset(&connectionKey->u, 0, sizeof(connectionKey->u));

    *isAscii = true;    /* Consider empty string as ASCII. */

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* CQ1015515: NCM should identify WEP128 and WEP64 following the passphrase  */

static SYSTEM_STATUS ncm_server_conf_wifi_connection_fill_passphrase_wep(
        NCM_Wifi_Connect_t        * connectionKey,
        bool                      * isAscii,
        const NCM_Wifi_Passphrase_t passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t passphrase_len = strlen(passphrase);

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_connection_fill_passphrase_wep");

    if ( (passphrase_len == NCM_WIFI_PASSPHRASE_LENGTH_WEP64_ASCII) || (passphrase_len == NCM_WIFI_PASSPHRASE_LENGTH_WEP64_HEXA))
    {
        l_status = ncm_server_conf_wifi_connection_fill_passphrase_wep64(connectionKey, isAscii, passphrase);
    }
    else if( (passphrase_len == NCM_WIFI_PASSPHRASE_LENGTH_WEP128_ASCII) || (passphrase_len == NCM_WIFI_PASSPHRASE_LENGTH_WEP128_HEXA))
    {
        l_status = ncm_server_conf_wifi_connection_fill_passphrase_wep128(connectionKey, isAscii, passphrase);
    }
    else
    {
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_connection_fill_passphrase_wpa_wpa2(
        NCM_Wifi_Connect_t        * connectionKey,
        bool                      * isAscii,
        const NCM_Wifi_Passphrase_t passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t key_bin_size = 0U, passphrase_len = strlen(passphrase);

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_connection_fill_passphrase_wpa_wpa2");


    if ((passphrase_len >= NCM_WIFI_PASSPHRASE_LENGTH_WPA_MIN_ASCII) && (passphrase_len <= NCM_WIFI_PASSPHRASE_LENGTH_WPA_MAX_ASCII))
    {
        connectionKey->u.WPA.isAscii = true;
        key_bin_size = sizeof(connectionKey->u.WPA.u.passphrase.key);
        memcpy(connectionKey->u.WPA.u.passphrase.key, passphrase, (size_t)key_bin_size);
        connectionKey->u.WPA.u.passphrase.length = (uint8_t)passphrase_len;
    }
    else if (passphrase_len == NCM_WIFI_PASSPHRASE_LENGTH_WPA_HEXA)
    {
        connectionKey->u.WPA.isAscii = false;
        key_bin_size = sizeof(connectionKey->u.WPA.u.PSK);
        l_status = ncm_hexa_str_to_bin(connectionKey->u.WPA.u.PSK, &key_bin_size, passphrase);
    }
    else {
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }

    *isAscii = connectionKey->u.WPA.isAscii;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_connection_fill_passphrase(
        NCM_Wifi_Connect_t            * connectionKey,
        bool                          * isAscii,
        const NCM_Wifi_Passphrase_t     passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_connection_fill_passphrase");

    NCM_COMMON_ASSERT( connectionKey != NULL );

    switch (connectionKey->encryptionType)
    {
        case NCM_WIFI_ENCRYPTION_NONE:
        {
            l_status = ncm_server_conf_wifi_connection_fill_passphrase_open(
                    connectionKey,
                    isAscii,
                    passphrase);
            break;
        }
        case NCM_WIFI_ENCRYPTION_WEP64:
        case NCM_WIFI_ENCRYPTION_WEP128:
        {
            l_status = ncm_server_conf_wifi_connection_fill_passphrase_wep(
                    connectionKey,
                    isAscii,
                    passphrase);
            break;
        }
        case NCM_WIFI_ENCRYPTION_WPA:
        case NCM_WIFI_ENCRYPTION_WPA2:
        {
            l_status = ncm_server_conf_wifi_connection_fill_passphrase_wpa_wpa2(
                    connectionKey,
                    isAscii,
                    passphrase);
            break;
        }
        default:
        {
            l_status = NCM_STATUS_FAILURE;
            break;
        }
    }

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Unable to fill Wifi passphrase \"%s\" for encryption type %#x: %#x.",
                passphrase, connectionKey->encryptionType, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_connection_get_passphrase_wep64(
        const NCM_Wifi_Connect_t  * connectionKey,
        NCM_Wifi_Passphrase_t       passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_connection_get_passphrase_wep64");

    /* For now, do not support ASCII WEP key as we don't know the original format. */
    l_status = ncm_bin_to_hexa_str(passphrase, sizeof(NCM_Wifi_Passphrase_t),
            connectionKey->u.WEP64.key[0], sizeof(connectionKey->u.WEP64.key[0]));

    NCM_LOG_INFO(("Get WEP64 Wifi passphrase \"%s\".", passphrase));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_connection_get_passphrase_wep128(
        const NCM_Wifi_Connect_t  * connectionKey,
        NCM_Wifi_Passphrase_t       passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_connection_get_passphrase_wep128");

    /* For now, do not support ASCII WEP key as we don't know the original format. */
    l_status = ncm_bin_to_hexa_str(passphrase, sizeof(NCM_Wifi_Passphrase_t),
            connectionKey->u.WEP128.key[0], sizeof(connectionKey->u.WEP128.key[0]));

    NCM_LOG_INFO(("Get WEP128 Wifi passphrase \"%s\".", passphrase));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_connection_get_passphrase_wpa_wpa2(
        const NCM_Wifi_Connect_t  * connectionKey,
        NCM_Wifi_Passphrase_t       passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_connection_get_passphrase_wpa_wpa2");

    if (connectionKey->u.WPA.isAscii)
    {
        (void)strncpy(passphrase, (char*)connectionKey->u.WPA.u.passphrase.key, sizeof(NCM_Wifi_Passphrase_t));
    }
    else
    {
        l_status = ncm_bin_to_hexa_str(passphrase, sizeof(NCM_Wifi_Passphrase_t),
                connectionKey->u.WPA.u.PSK, sizeof(connectionKey->u.WPA.u.PSK));

    }

    NCM_LOG_INFO(("Get WPA/WPA2 Wifi passphrase \"%s\".", passphrase));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_connection_get_passphrase(
        const NCM_Wifi_Connect_t  * connectionKey,
        NCM_Wifi_Passphrase_t       passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_connection_get_passphrase");

    NCM_COMMON_ASSERT( connectionKey != NULL );

    switch (connectionKey->encryptionType)
    {
        /* Return empty passphrase with success in case of no encryption. */
        case NCM_WIFI_ENCRYPTION_NONE:
        case NCM_WIFI_ENCRYPTION_UNSUPPORTED:
        {
            memset(passphrase, 0, sizeof(NCM_Wifi_Passphrase_t));
            break;
        }
        case NCM_WIFI_ENCRYPTION_WEP64:
        {
            l_status = ncm_server_conf_wifi_connection_get_passphrase_wep64(
                    connectionKey, passphrase);
            break;
        }
        case NCM_WIFI_ENCRYPTION_WEP128:
        {
            l_status = ncm_server_conf_wifi_connection_get_passphrase_wep128(
                    connectionKey, passphrase);
            break;
        }
        case NCM_WIFI_ENCRYPTION_WPA:
        case NCM_WIFI_ENCRYPTION_WPA2:
        {
            l_status = ncm_server_conf_wifi_connection_get_passphrase_wpa_wpa2(
                    connectionKey, passphrase);
            break;
        }
        default:
        {
            l_status = NCM_STATUS_FAILURE;
            break;
        }
    }

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Unable to get Wifi passphrase \"%s\" for encryption type %#x: %#x.",
                passphrase, connectionKey->encryptionType, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_set_sta_connection_passphrase(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_Passphrase_t         passphrase,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    NCM_Wifi_AP_t       l_AP;
    ncm_server_wifi_connect_t l_connectionKey;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_set_sta_connection_passphrase");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);


    l_status = ncm_server_conf_wifi_get_sta_connection_config_int(
            interface_config_list,
            interface_status_list,
            interface_name,
            &l_AP,
            &l_connectionKey);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve WIFI STA config for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

    l_status = ncm_server_conf_wifi_connection_fill_passphrase(
            &l_connectionKey.key,
            &l_connectionKey.isAscii,
            passphrase);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to fill WIFI STA passphrase for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

    l_status = ncm_server_conf_wifi_set_sta_connection_config_int(
            interface_config_list,
            interface_status_list,
            interface_name,
            &l_AP,
            &l_connectionKey,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to set WIFI STA config for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_set_ap_connection_passphrase(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_Passphrase_t         passphrase,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    ncm_server_wifi_ap_config_t l_ap_config;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_set_ap_connection_passphrase");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);


    l_status = ncm_server_conf_wifi_ap_get_config_int(
            interface_config_list,
            interface_status_list,
            interface_name,
            &l_ap_config);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve WIFI AP config for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

    l_status = ncm_server_conf_wifi_connection_fill_passphrase(
            &l_ap_config.apConfig.apConnectionKey,
            &l_ap_config.isAscii,
            passphrase);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to fill WIFI AP passphrase for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

    l_status = ncm_server_conf_wifi_ap_set_config_int(
            interface_config_list,
            interface_status_list,
            interface_name,
            &l_ap_config,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to set WIFI AP config for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_get_sta_connection_passphrase(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_Passphrase_t               passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    NCM_Wifi_AP_t       l_AP;
    ncm_server_wifi_connect_t   l_connectionKey;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_set_sta_connection_passphrase");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);


    l_status = ncm_server_conf_wifi_get_sta_connection_config_int(
            interface_config_list,
            interface_status_list,
            interface_name,
            &l_AP,
            &l_connectionKey);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve WIFI STA config for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

    l_status = ncm_server_conf_wifi_connection_get_passphrase(
            &l_connectionKey.key,
            passphrase);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get WIFI STA passphrase for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_get_ap_connection_passphrase(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_Passphrase_t               passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    ncm_server_wifi_ap_config_t    l_ap_config;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_get_ap_connection_passphrase");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);


    l_status = ncm_server_conf_wifi_ap_get_config_int(
            interface_config_list,
            interface_status_list,
            interface_name,
            &l_ap_config);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve WIFI AP config for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

    l_status = ncm_server_conf_wifi_connection_get_passphrase(
            &l_ap_config.apConfig.apConnectionKey,
            passphrase);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get WIFI AP passphrase for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

void ncm_server_conf_wifi_sta_delete_config(
        ncm_server_interface * interface_config)
{
    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_sta_delete_config");
    NCM_COMMON_ASSERT( NULL != interface_config );

    /* Exit with success if no config was set. */
    if (NULL != interface_config->wifi_sta_config)
    {
        ncm_server_free(&interface_config->wifi_sta_config, "ncm_wifi_sta_config_t");
    }

    NCM_LOG_FN_EXIT(0U);
}

void ncm_server_conf_wifi_ap_delete_config(
        ncm_server_interface * interface_config)
{
    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_ap_delete_config");
    NCM_COMMON_ASSERT( NULL != interface_config );

    /* Exit with success if no config was set. */
    if (NULL != interface_config->wifi_ap_config)
    {
        ncm_server_free(&interface_config->wifi_ap_config, "ncm_wifi_ap_config_t");
    }

    NCM_LOG_FN_EXIT(0U);
}


void ncm_server_conf_wifi_interface_delete_config(
        ncm_server_interface * interface_config)
{
    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_interface_delete_config");
    NCM_COMMON_ASSERT( NULL != interface_config );

    /* Exit with success if no config was set. */
    if (NULL != interface_config->wifi_interface_config)
    {
        ncm_server_free(&interface_config->wifi_interface_config, "ncm_wifi_interface_config_t");
    }

    NCM_LOG_FN_EXIT(0U);
}


SYSTEM_STATUS ncm_server_conf_wifi_copy_config(
        ncm_server_interface              * dst_interface_config,
        const ncm_server_interface        * src_interface_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_copy_config");

    NCM_COMMON_ASSERT( NULL != dst_interface_config );
    NCM_COMMON_ASSERT( NULL != src_interface_config );

    /* Do not copy. */
    dst_interface_config->wifi_sta_config = NULL;
    dst_interface_config->wifi_ap_config = NULL;
    dst_interface_config->wifi_interface_config = NULL;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_set_sta_connection_config_int(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_AP_t               * AP,
        const ncm_server_wifi_connect_t   * connectionKey,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_set_sta_connection_config_int");

    NCM_COMMON_ASSERT( NULL != AP );
    NCM_COMMON_ASSERT( NULL != connectionKey );

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports WIFI functionality. */
    NCM_CHECK_INTERFACE_IS_WIFI_GOTO_ERROR(interface_status_list, interface_name);

    /* CQ897657 */
    /* If the interface config does not exist, create it. */
    l_status = ncm_server_conf_interface_append(
            &interface_config_list,
            interface_name,
            &l_interface_config,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add interface \"%s\" in conf: %#x",
                interface_name,
                l_status));
        goto Error;
    }
    /* CQ897657 END */

    if (NULL == l_interface_config->wifi_sta_config)
    {
        l_status = ncm_server_conf_wifi_sta_alloc_config(&l_interface_config->wifi_sta_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create WIFI STA configuration for interface \"%s\": %#x.",
                    interface_name,
                    l_status));
            goto Error;
        }
    }

    memcpy(&(l_interface_config->wifi_sta_config->AP),
            AP,
            sizeof(l_interface_config->wifi_sta_config->AP));
    memcpy(&(l_interface_config->wifi_sta_config->connectionKey),
            connectionKey,
            sizeof(l_interface_config->wifi_sta_config->connectionKey));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_wifi_set_sta_connection_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_AP_t               * AP,
        const NCM_Wifi_Connect_t          * connectionKey,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_wifi_connect_t   l_connectionKey;

    memcpy(&l_connectionKey.key, connectionKey, sizeof(l_connectionKey.key));
    l_connectionKey.isAscii = false;

    l_status = ncm_server_conf_wifi_set_sta_connection_config_int(
            interface_config_list,
            interface_status_list,
            interface_name,
            AP,
            &l_connectionKey,
            ctx);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_get_sta_connection_config_cached(
        ncm_server_interface_config_list_t  interface_config_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_AP_t                     * AP,
        ncm_server_wifi_connect_t         * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_get_sta_connection_config_cached");

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR_LOG(l_interface_config,
            interface_config_list, interface_name, INFO);

    if (NULL == l_interface_config->wifi_sta_config)
    {
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    memcpy(AP, &(l_interface_config->wifi_sta_config->AP), sizeof(*AP));
    memcpy(connectionKey, &(l_interface_config->wifi_sta_config->connectionKey), sizeof(*connectionKey));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_get_sta_connection_config_int(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_AP_t                     * AP,
        ncm_server_wifi_connect_t         * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_get_sta_connection_config_int");

    NCM_COMMON_ASSERT( NULL != AP );
    NCM_COMMON_ASSERT( NULL != connectionKey );

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);


    /* Check if this interface supports WIFI functionality. */
    NCM_CHECK_INTERFACE_IS_WIFI_GOTO_ERROR(interface_status_list, interface_name);

    l_status = ncm_server_conf_wifi_get_sta_connection_config_cached(
            interface_config_list,
            interface_name,
            AP, connectionKey);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("WIFI STA configuration on interface \"%s\" is not cached. Trying to get it from interface.",
                interface_name));

        /* Retrieve the current configuration from the interface status. */
        l_status = ncm_server_wifi_get_connection_config(
                interface_status_list,
                interface_name,
                AP,
                connectionKey);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to retrieve WIFI STA configuration on interface \"%s\": %#lx.",
                    interface_name, l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_wifi_get_sta_connection_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_AP_t                     * AP,
        NCM_Wifi_Connect_t                * connectionKey)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    ncm_server_wifi_connect_t   l_connectionKey;

    l_status = ncm_server_conf_wifi_get_sta_connection_config_int(
            interface_config_list,
            interface_status_list,
            interface_name,
            AP,
            &l_connectionKey);

    memcpy(connectionKey, &l_connectionKey.key, sizeof(*connectionKey));

    return l_status;

}


SYSTEM_STATUS ncm_server_conf_wifi_set_connection_passphrase(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_Passphrase_t         passphrase,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_Wifi_InterfaceConfig_t  l_interfaceConfig;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_set_connection_passphrase");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    l_status = ncm_server_wifi_interface_get_config(
            interface_status_list,
            interface_name,
            &l_interfaceConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve WIFI config for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

    /* It is a Wifi STA: fill the connection passphrase. */
    if (l_interfaceConfig.operatingMode == NCM_WIFI_OPERATING_MODE_MANAGED)
    {
        l_status = ncm_server_conf_wifi_set_sta_connection_passphrase(
                interface_config_list,
                interface_status_list,
                interface_name,
                passphrase,
                ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to set WIFI STA passphrase on interface \"%s\": %#x.",
                    interface_name, l_status));
            goto Error;
        }
    }
    /* It is a Wifi AP: fill the configuration passphrase. */
    else if (l_interfaceConfig.operatingMode == NCM_WIFI_OPERATING_MODE_MASTER)
    {
        l_status = ncm_server_conf_wifi_set_ap_connection_passphrase(
                interface_config_list,
                interface_status_list,
                interface_name,
                passphrase,
                ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to set WIFI AP passphrase on interface \"%s\": %#x.",
                    interface_name, l_status));
            goto Error;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Wrong operating mode %#x on interface \"%s\".",
                l_interfaceConfig.operatingMode, interface_name));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_wifi_get_connection_passphrase(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_Passphrase_t               passphrase)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_Wifi_InterfaceConfig_t  l_interfaceConfig;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_get_connection_passphrase");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    l_status = ncm_server_wifi_interface_get_config(
            interface_status_list,
            interface_name,
            &l_interfaceConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve WIFI config for interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

    /* It is a Wifi STA: fill the connection passphrase. */
    if (l_interfaceConfig.operatingMode == NCM_WIFI_OPERATING_MODE_MANAGED)
    {
        l_status = ncm_server_conf_wifi_get_sta_connection_passphrase(
                interface_config_list,
                interface_status_list,
                interface_name,
                passphrase);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to set WIFI STA passphrase on interface \"%s\": %#x.",
                    interface_name, l_status));
            goto Error;
        }
    }
    /* It is a Wifi AP: fill the configuration passphrase. */
    else if (l_interfaceConfig.operatingMode == NCM_WIFI_OPERATING_MODE_MASTER)
    {
        l_status = ncm_server_conf_wifi_get_ap_connection_passphrase(
                interface_config_list,
                interface_status_list,
                interface_name,
                passphrase);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to set WIFI AP passphrase on interface \"%s\": %#x.",
                    interface_name, l_status));
            goto Error;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Wrong operating mode %#x on interface \"%s\".",
                l_interfaceConfig.operatingMode, interface_name));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_ap_set_config_int(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const ncm_server_wifi_ap_config_t * apConfig,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_ap_set_config_int");

    NCM_COMMON_ASSERT( NULL != apConfig );

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports WIFI functionality. */
    NCM_CHECK_INTERFACE_IS_WIFI_GOTO_ERROR(interface_status_list, interface_name);

    /* CQ897657 */
    /* If the interface config does not exist, create it. */
    l_status = ncm_server_conf_interface_append(
            &interface_config_list,
            interface_name,
            &l_interface_config,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add interface \"%s\" in conf: %#x",
                interface_name,
                l_status));
        goto Error;
    }
    /* CQ897657 END */

    if (NULL == l_interface_config->wifi_ap_config)
    {
        l_status = ncm_server_conf_wifi_ap_alloc_config(&l_interface_config->wifi_ap_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create WIFI AP configuration for interface \"%s\": %#x.",
                    interface_name,
                    l_status));
            goto Error;
        }
    }

    memcpy(&(l_interface_config->wifi_ap_config->AP_config),
            apConfig,
            sizeof(l_interface_config->wifi_ap_config->AP_config));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_wifi_ap_set_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_AP_Config_t        * wifi_ap_config,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_wifi_ap_config_t   l_apConfig;

    memcpy(&l_apConfig.apConfig, wifi_ap_config, sizeof(l_apConfig.apConfig));
    l_apConfig.isAscii = false;

    l_status = ncm_server_conf_wifi_ap_set_config_int(
            interface_config_list,
            interface_status_list,
            interface_name,
            &l_apConfig,
            ctx);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_get_ap_config_cached(
        ncm_server_interface_config_list_t  interface_config_list,
        const NCM_IF_Name_t                 interface_name,
        ncm_server_wifi_ap_config_t       * ap_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_get_ap_config_cached");

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR_LOG(l_interface_config,
            interface_config_list, interface_name, INFO);

    if (NULL == l_interface_config->wifi_ap_config)
    {
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    memcpy(ap_config, &(l_interface_config->wifi_ap_config->AP_config), sizeof(*ap_config));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_ap_get_config_int(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        ncm_server_wifi_ap_config_t       * apConfig)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_ap_get_config_int");

    NCM_COMMON_ASSERT( NULL != apConfig );

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports WIFI functionality. */
    NCM_CHECK_INTERFACE_IS_WIFI_GOTO_ERROR(interface_status_list, interface_name);

    l_status = ncm_server_conf_wifi_get_ap_config_cached(
                interface_config_list,
                interface_name,
                apConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("WIFI AP configuration on interface \"%s\" is not cached. Trying to get it from interface.",
                interface_name));

        /* Retrieve the current configuration from the interface status. */
        l_status = ncm_server_wifi_ap_get_config(
                interface_status_list,
                interface_name,
                apConfig);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to retrieve WIFI AP configuration on interface \"%s\": %#lx.",
                    interface_name, l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#ifdef NCM_UNUSED_CODE
SYSTEM_STATUS ncm_server_conf_wifi_interface_set_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_Interface_Config_t    * wifi_interface_config,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_interface_set_config");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports WIFI functionality. */
    NCM_CHECK_INTERFACE_IS_WIFI_GOTO_ERROR(interface_status_list, interface_name);

    /* If the interface config does not exist, create it. */
    l_status = ncm_server_conf_interface_append(
            &interface_config_list,
            interface_name,
            &l_interface_config,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add interface \"%s\" in conf: %#x",
                interface_name,
                l_status));
        goto Error;
    }

    if (NULL == l_interface_config->wifi_interface_config)
    {
        l_interface_config->wifi_interface_config = ncm_server_conf_wifi_interface_alloc_config();
        if (NULL == l_interface_config->wifi_interface_config)
        {
            /* No logs needed , already logs on ncm_server_conf_wifi_interface_alloc_config() */
            l_status = NCM_STATUS_NO_MEMORY;
            goto Error;
        }
    }

    memcpy(&(l_interface_config->wifi_interface_config->interface_config),
            wifi_interface_config,
            sizeof(l_interface_config->wifi_interface_config->interface_config));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_get_interface_config_cached(
        ncm_server_interface_config_list_t  interface_config_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_Interface_Config_t              * interface_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_get_interface_config_cached");

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR_LOG(l_interface_config,
            interface_config_list, interface_name, INFO);

    if (NULL == l_interface_config->wifi_interface_config)
    {
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    memcpy(interface_config, &(l_interface_config->wifi_interface_config->interface_config), sizeof(*interface_config));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_conf_wifi_interface_get_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                    interface_name,
        NCM_Wifi_Interface_Config_t          * wifi_interface_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_interface_get_config");

    NCM_COMMON_ASSERT( NULL != wifi_interface_config );

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports WIFI functionality. */
    NCM_CHECK_INTERFACE_IS_WIFI_GOTO_ERROR(interface_status_list, interface_name);

    l_status = ncm_server_conf_wifi_get_interface_config_cached(
                interface_config_list,
                interface_name,
                wifi_interface_config);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("WIFI Interface configuration on interface \"%s\" is not cached. Trying to get it from interface.",
                interface_name));
        /* Retrieve the current configuration from the interface status. */
        l_status = ncm_server_wifi_if_get_config(
                interface_status_list,
                interface_name,
                wifi_interface_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to retrieve WIFI Interface configuration on interface \"%s\": %#lx.",
                    interface_name, l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_conf_wifi_set_interface_power_state(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_PowerState_t      power_state,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_set_interface_power_state");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports WIFI functionality. */
    NCM_CHECK_INTERFACE_IS_WIFI_GOTO_ERROR(interface_status_list, interface_name);

    /* If the interface config does not exist, create it. */
    l_status = ncm_server_conf_interface_append(
            &interface_config_list,
            interface_name,
            &l_interface_config,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add interface \"%s\" in conf: %#x",
                interface_name,
                l_status));
        goto Error;
    }

    if (NULL == l_interface_config->wifi_interface_config)
    {
        l_status = ncm_server_conf_wifi_interface_alloc_config(&l_interface_config->wifi_interface_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create WIFI Interface configuration for interface \"%s\": %#x.",
                    interface_name,
                    l_status));
            goto Error;
        }
    }

    l_interface_config->wifi_interface_config->powerState = power_state;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_wifi_get_interface_power_state_cached(
        ncm_server_interface_config_list_t  interface_config_list,
        const NCM_IF_Name_t                 interface_name,
        uint32_t                                  * power_state)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_get_interface_power_state_cached");

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR_LOG(l_interface_config,
            interface_config_list, interface_name, INFO);

    if (NULL == l_interface_config->wifi_interface_config)
    {
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    *power_state = l_interface_config->wifi_interface_config->powerState;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_wifi_get_interface_power_state(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_PowerState_t            * power_state)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_get_interface_power_state");

    NCM_COMMON_ASSERT( NULL != power_state );

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports WIFI functionality. */
    NCM_CHECK_INTERFACE_IS_WIFI_GOTO_ERROR(interface_status_list, interface_name);

    l_status = ncm_server_conf_wifi_get_interface_power_state_cached(
                     interface_config_list,
                     interface_name,
                     power_state);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("WIFI Interface power_state on interface \"%s\" is not cached. Trying to get it from interface.",
                interface_name));
        /* Retrieve the current power_state from the interface status. */
        l_status = ncm_server_wifi_power_get_state(
                interface_status_list,
                interface_name,
                power_state);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to retrieve WIFI Interface power_state on interface \"%s\": %#lx.",
                    interface_name, l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_wifi_ap_get_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_AP_Config_t                * wifi_ap_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    ncm_server_wifi_ap_config_t l_apConfig;

    l_status = ncm_server_conf_wifi_ap_get_config_int(
            interface_config_list,
            interface_status_list,
            interface_name,
            &l_apConfig);

    memcpy(wifi_ap_config, &l_apConfig.apConfig, sizeof(*wifi_ap_config));

    return l_status;
}


SYSTEM_STATUS ncm_server_conf_wifi_apply(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_apply");


    /* Process the new interface config list to apply any new or modified
     * WIFI config. */
    l_status = ncm_server_util_compare_lists(
            new_interface_config_list,
            old_interface_config_list,
            ncm_server_conf_wifi_apply_process_func,
            (void *)&interface_status_list);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process the new interface config list for WIFI STA and AP: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_wifi_append_interface(
        ncm_server_interface_status_list_t      interface_status_list,
        ncm_server_interface_config_list_t    * interface_config_list,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
#ifdef NETWORK_GATEWAY_INTERFACE /* Only startup the automatic scan on NGI WiFi interface. */
    NCM_IF_Type_t l_type;
    NCM_Wifi_InterfaceConfig_t l_interfaceConfig;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_append_interface");
    NCM_COMMON_UNUSED_PARAM(interface_config_list);
    NCM_COMMON_UNUSED_PARAM(ctx);


    /* Check this is a Wifi interface. */
    l_status = ncm_server_interface_get_type(
            interface_status_list,
            ifName,
            &l_type);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve type of interface \"%s\": %#lx.",
                ifName, l_status));
        goto Error;
    }

    if (l_type != NCM_IF_TYPE_WIFI)
    {
        /* Not a wifi interface. */
        goto Error;
    }

    /* Check this is a Wifi STA. */
    l_status = ncm_server_wifi_interface_get_config(
            interface_status_list,
            ifName,
            &l_interfaceConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve WIFI config for interface \"%s\": %#x.",
                ifName, l_status));
        goto Error;
    }

    /* It is a Wifi STA: Schedule an automatic scanning. */
    if (l_interfaceConfig.operatingMode == NCM_WIFI_OPERATING_MODE_MANAGED)
    {
        l_status = ncm_server_wifi_start_auto_scan(
                interface_status_list,
                ifName);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to start Wifi periodic scanning on interface \"%s\": %#x.",
                    ifName, l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
#endif /* NETWORK_GATEWAY_INTERFACE*/
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_wifi_remove_interface(
        ncm_server_interface_status_list_t      interface_status_list,
        ncm_server_interface_config_list_t    * interface_config_list,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
#ifdef NETWORK_GATEWAY_INTERFACE /* Only startup the automatic scan on NGI WiFi interface. */
    NCM_IF_Type_t l_type;

    NCM_LOG_FN_ENTRY("ncm_server_conf_wifi_remove_interface");
    NCM_COMMON_UNUSED_PARAM(interface_config_list);
    NCM_COMMON_UNUSED_PARAM(ctx);


    /* Check this is a Wifi interface. */
    l_status = ncm_server_interface_get_type(
            interface_status_list,
            ifName,
            &l_type);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve type of interface \"%s\": %#lx.",
                ifName, l_status));
        goto Error;
    }

    if (l_type != NCM_IF_TYPE_WIFI)
    {
        /* Not a wifi interface. */
        goto Error;
    }


    l_status = ncm_server_wifi_stop_auto_scan(
            interface_status_list,
            ifName);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to stop Wifi periodic scanning on interface \"%s\": %#x.",
                ifName, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
#endif /* NETWORK_GATEWAY_INTERFACE*/
    return l_status;
}

