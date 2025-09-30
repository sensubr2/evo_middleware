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

#include <ncm_server_main.h>
#include <ncm_server_dhcp_alg.h>
#include <ncm_server_ip.h>
#include <ncm_server_dhcp_server.h>

#include <ncm_server_ngi_common.h>
#include <ncm_server_ngi_lanhost.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_LANHOST_POLLING         1
#define NCM_LANHOST_SEARCH_POLLING  1

/*! @brief  Default period for the DHCP ALG status polling.
 * Warning: a polling too frequent can take resources from the NGI gateway.
 */
#define NCM_NGI_DHCP_ALG_DEFAULT_POLLING_PERIOD_MS  10000


/*! @brief  This macro check whether a search status is a final one, and won't change until next search. */
#define NCM_NGI_DHCP_ALG_SEARCH_STATUS_IS_FINAL(search_status)    \
                                                ((NGI_DHCP_ALG_STATUS_SEARCHING != search_status)        \
                                                && (NGI_DHCP_ALG_STATUS_WIFI_PIN_PAIRING != search_status) \
                                                && (NGI_DHCP_ALG_STATUS_WIFI_PBC_PAIRING != search_status) \
                                                && (NGI_DHCP_ALG_STATUS_WIFI_ASSOCIATING != search_status))
                                                /*((NGI_DHCP_ALG_STATUS_SUCCESS == search_status)    \
                                                || (NGI_DHCP_ALG_STATUS_FAILURE == search_status))*/


/***************************************************************************
 *          Global variables
 ***************************************************************************/

#ifndef DIAG_RELEASE
static char *ncm_ngi_dhcp_alg_status_str_list[] =
{
    "NGI_DHCP_ALG_STATUS_UNDEF",
    "NGI_DHCP_ALG_STATUS_DISABLED",
    "NGI_DHCP_ALG_STATUS_SUCCESS",
    "NGI_DHCP_ALG_STATUS_FAILURE",
    "NGI_DHCP_ALG_STATUS_CONFLICT",
    "NGI_DHCP_ALG_STATUS_DISCONNECTED",
    "NGI_DHCP_ALG_STATUS_SEARCHING",
    "NGI_DHCP_ALG_STATUS_WIFI_PIN_PAIRING",
    "NGI_DHCP_ALG_STATUS_WIFI_PBC_PAIRING",
    "NGI_DHCP_ALG_STATUS_WIFI_ASSOCIATING",
    "NGI_DHCP_ALG_STATUS_LINK_ERROR"
};
#endif /* !DIAG_RELEASE */

#ifdef CQ910522
static NGIDHCPAlgSearchStatus patch_DHCPAlgSearchStatus;
#endif /* CQ910522 */

/***************************************************************************
 *          Private functions - Tools
 ***************************************************************************/

#ifndef DIAG_RELEASE
/*! @brief  This function convert a DHCP ALG status into a readable string.
 * The returned buffer is static and must be used immediately, and not freed.
 */
static const char *ncm_ngi_dhcp_alg_status_itos(NGIDHCPAlgStatus status)
{
    static char l_default_status_str[64];  /* Keep 10+1 char for Hexa value. */
    char *l_status_str = NULL;

    if ((status >= NGI_DHCP_ALG_STATUS_UNDEF) && (status < NGI_DHCP_ALG_STATUS_LASTVALUE)) {
        l_status_str = ncm_ngi_dhcp_alg_status_str_list[status];
    }
    else {
        snprintf(l_default_status_str, sizeof(l_default_status_str), "<unkown DHCP ALG status %#x>", status);
        l_status_str = l_default_status_str;
    }
    return l_status_str;
}
#endif /* !DIAG_RELEASE */

/*! @brief  Function converting an NCM DHCP ALG interface to NGI device. */
static SYSTEM_STATUS ncm_ngi_dhcp_alg_interface_to_dev(
        NGIDHCPAlgDeviceInfo * dhcp_alg_device,
        const NCM_DHCP_ALG_InterfaceInfo_t * dhcp_alg_interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;
    NGIDevice   * l_dev = NULL;

    NCM_LOG_FN_ENTRY("ncm_ngi_dhcp_alg_interface_to_dev");


    /* Search for this NCM interface. */
    l_interface = ncm_server_main_find_interface_status_by_name(dhcp_alg_interface->ifName);
    if (NULL == l_interface)
    {
        NCM_LOG_ERROR(("No such interface named \"%s\".", dhcp_alg_interface->ifName));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, l_interface);

    /* return the NGI device and DHCP ALG config method. */
    memcpy(&dhcp_alg_device->device,
            l_dev,
            sizeof(dhcp_alg_device->device));

    dhcp_alg_device->configMethod = dhcp_alg_interface->configMethod;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Function converting an NGI device to an NCM DHCP ALG interface. */
static SYSTEM_STATUS ncm_ngi_dhcp_alg_dev_to_interface(
        NCM_DHCP_ALG_InterfaceInfo_t * dhcp_alg_interface,
        const NGIDHCPAlgDeviceInfo  * dhcp_alg_device)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_ngi_dhcp_alg_dev_to_interface");

    /* Here, we need to convert NGI devices to NCM interfaces.
     * As the NGI device may still not have been retrieved, the NCM interface is maybe not available!
     * So we just re-create the NCM interface name from NGI device...
     */
    ncm_ngi_common_create_if_name(dhcp_alg_interface->ifName,
                                    &dhcp_alg_device->device);

    dhcp_alg_interface->configMethod = dhcp_alg_device->configMethod;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Polling function to generate the DHCP ALG status events. */
static void ncm_server_ngi_dhcp_alg_status_alarm_cb(
        ncm_scheduler_handle_t * sched_hdl,
        void * user_ctx,
        ncm_server_scheduler_alarm_id intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status = NGI_STATUS_OK;
    ncm_server_interface_status * l_interface = (ncm_server_interface_status *)user_ctx;
    NGIDevice   * l_dev;
    ncm_ngi_interface_lanhost_ctx_t * l_lanhost_ctx;
    NGIDHCPAlgInfo l_ngi_dhcp_alg_info;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_dhcp_alg_status_alarm_cb");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, l_interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.dhcp_alg_get_info);

    /* Get the current DHCP ALG status. */
    l_ngi_status = g_ngi_ctx.lanhost.dhcp_alg_get_info(l_dev, &l_ngi_dhcp_alg_info);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host dhcp_alg_get_info error on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Compare new DHCP ALG status to current one. If it changed, generate an event. */
    l_lanhost_ctx = NCM_NGI_GET_LANHOST_CTX(l_interface);
    if (l_lanhost_ctx->dhcp_alg_status != l_ngi_dhcp_alg_info.status)
    {
        NCM_LOG_INFO(("New DHCP ALG status \"%s\" for NGI device \"%s\".",
                ncm_ngi_dhcp_alg_status_itos(l_ngi_dhcp_alg_info.status),
                ncm_ngi_common_device_print_name(l_dev)));

        l_status = ncm_server_main_interface_generate_event(
                l_interface,
                NCM_SESSION_EVENT_TYPE_DHCP_ALG_STATUS);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send notification about event NCM_SESSION_EVENT_TYPE_DHCP_ALG_STATUS"
                           "for interface \"%s\": %#lx.",
                           l_interface->Name, l_status));
            goto Error;
        }

        /* Save this new status. */
        l_lanhost_ctx->dhcp_alg_status = l_ngi_dhcp_alg_info.status;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


/*! @brief  Polling function to generate the DHCP ALG status events. */
static void ncm_server_ngi_dhcp_alg_search_status_alarm_cb(
        ncm_scheduler_handle_t * sched_hdl,
        void * user_ctx,
        ncm_server_scheduler_alarm_id intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status = NGI_STATUS_OK;
    NGIDevice   * l_dev;
    NGIDHCPAlgSearchStatus l_ngi_dhcp_alg_search_status;
    ncm_server_interface_status * l_interface = (ncm_server_interface_status *)user_ctx;
    ncm_ngi_interface_lanhost_ctx_t * l_lanhost_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_dhcp_alg_search_status_alarm_cb");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, l_interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.dhcp_alg_get_search_status);

    /* Get the current DHCP ALG search status. */
    l_ngi_status = g_ngi_ctx.lanhost.dhcp_alg_get_search_status(
                                    l_dev,
                                    &l_ngi_dhcp_alg_search_status);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host dhcp_alg_get_search_status on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        NCM_NGI_CATCH_ERROR(l_ngi_status);
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Compare new DHCP ALG search status to current one. If it changed, generate an event. */
    l_lanhost_ctx = NCM_NGI_GET_LANHOST_CTX(l_interface);
    if (l_lanhost_ctx->dhcp_alg_search_status != l_ngi_dhcp_alg_search_status.status)
    {
        NCM_LOG_INFO(("New DHCP ALG status \"%s\" for NGI device \"%s\".",
                ncm_ngi_dhcp_alg_status_itos(l_ngi_dhcp_alg_search_status.status),
                ncm_ngi_common_device_print_name(l_dev)));

        l_status = ncm_server_main_interface_generate_event(
                l_interface,
                NCM_SESSION_EVENT_TYPE_DHCP_ALG_SEARCH);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send notification about event NCM_SESSION_EVENT_TYPE_DHCP_ALG_SEARCH"
                           "for interface \"%s\": %#lx.",
                           l_interface->Name, l_status));
            goto Error;
        }

        /* Save this new status. */
        l_lanhost_ctx->dhcp_alg_search_status = l_ngi_dhcp_alg_search_status.status;

        /* If this is a "final" search status, we stop the search polling as it won't change anymore. */
        if (NCM_NGI_DHCP_ALG_SEARCH_STATUS_IS_FINAL(l_ngi_dhcp_alg_search_status.status))
        {
            if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID != l_lanhost_ctx->dhcp_alg_search_alarm_id)
            {
                l_status = ncm_server_main_scheduler_del_alarm(l_lanhost_ctx->dhcp_alg_search_alarm_id);
                if (!SYSTEM_STATUS_IS_OK(l_status)) {
                    NCM_LOG_ERROR(("NCM NGI - Unable to stop scheduled search status polling alarm (%#x): %#x.",
                            l_lanhost_ctx->dhcp_alg_search_alarm_id,
                            l_status));
                }
                l_lanhost_ctx->dhcp_alg_search_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
            }
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


/***************************************************************************
 *          Private functions - DHCP ALG
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_dhcp_alg_get_capabilities(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						NCM_DHCP_ALG_Capabilities_t * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   * l_dev;
    NGILANHostCapabilities l_ngi_lanhost_capabilities;
    uint32_t    l_i = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_dhcp_alg_get_capabilities");

    NCM_COMMON_ASSERT( NULL != interface );
    NCM_COMMON_ASSERT( NULL != capabilities );


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.get_capabilities);

    l_ngi_status = g_ngi_ctx.lanhost.get_capabilities(l_dev, &l_ngi_lanhost_capabilities);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host get_capabilities on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Check the DHCP ALG feature is supported. */
    if (!NCM_NGI_COMMON_IS_FEATURE_SUPPORTED(
            l_ngi_lanhost_capabilities.features, NGI_LANHOST_FEATURE_DHCP_ALG_METHODS))
    {
        NCM_LOG_INFO(("NCM NGI - LAN Host DHCP ALG methods not supported by NGI device \"%s\".",
                ncm_ngi_common_device_print_name(l_dev)));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    /* Return the capabilities. */
    memset(capabilities, 0, sizeof(*capabilities));
    capabilities->maxInterfacesInConfig = l_ngi_lanhost_capabilities.maxDHCPAlgDevicesInConfig;
    capabilities->numSupportedInterfaces = l_ngi_lanhost_capabilities.numSupportedDHCPAlgDevices;

    /* Here, we need to convert NGI devices to NCM interfaces.
     * As the NGI device may still not have been retrieved, the NCM interface is maybe not available!
     * So we just re-create the NCM interface name from NGI device...
     */
    for (l_i = 0U; l_i < l_ngi_lanhost_capabilities.numSupportedDHCPAlgDevices; l_i++)
    {
        l_status = ncm_ngi_dhcp_alg_dev_to_interface(
                &capabilities->supportedInterfaces[l_i],
                &l_ngi_lanhost_capabilities.supportedDHCPAlgDevices[l_i]);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Can't convert NGI DHCP ALG device \"%s\" to a DHCP ALG interface .",
                    ncm_ngi_common_device_print_name(&l_ngi_lanhost_capabilities.supportedDHCPAlgDevices[l_i].device)));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_dhcp_alg_get_info(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						NCM_DHCP_ALG_Info_t * info)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   * l_dev;
    NGIDHCPAlgInfo l_ngi_dhcp_alg_info;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_dhcp_alg_get_info");

    NCM_COMMON_ASSERT( NULL != interface );
    NCM_COMMON_ASSERT( NULL != info );


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.dhcp_alg_get_info);

    l_ngi_status = g_ngi_ctx.lanhost.dhcp_alg_get_info(l_dev, &l_ngi_dhcp_alg_info);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host dhcp_alg_get_info on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Return the DHCP ALG info. */
    /* Convert the NGI device to an NCM interface. */
    ncm_ngi_common_create_if_name(info->currentActiveInterface,
                                    &l_ngi_dhcp_alg_info.currentActiveDevice);
    memcpy(&info->dhcpServerAddr, &l_ngi_dhcp_alg_info.dhcpServerAddr, sizeof(info->dhcpServerAddr));
    info->status = (NCM_DHCP_ALG_Status_t)l_ngi_dhcp_alg_info.status;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_dhcp_alg_get_config(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						NCM_DHCP_ALG_Config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   * l_dev;
    NGIDHCPAlgInfo l_ngi_dhcp_alg_info;
    uint32_t    l_i = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_dhcp_alg_get_config");

    NCM_COMMON_ASSERT( NULL != interface );
    NCM_COMMON_ASSERT( NULL != config );


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.dhcp_alg_get_info);

    l_ngi_status = g_ngi_ctx.lanhost.dhcp_alg_get_info(l_dev, &l_ngi_dhcp_alg_info);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host dhcp_alg_get_info on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Return the DHCP ALG config. */
    config->applyLastSearchResult = false;      /* Relevant only at write time. */
    config->isEnabled = (bool)l_ngi_dhcp_alg_info.isEnabled;
    config->numInterfaces = l_ngi_dhcp_alg_info.numConfiguredDevices;

    for (l_i = 0U; l_i < l_ngi_dhcp_alg_info.numConfiguredDevices; l_i++)
    {
        /* Convert the NGI device to an NCM interface. */
        l_status = ncm_ngi_dhcp_alg_dev_to_interface(
                &config->interfaces[l_i],
                &l_ngi_dhcp_alg_info.configuredDevices[l_i]);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Can't convert NGI DHCP ALG device \"%s\" to a DHCP ALG interface .",
                    ncm_ngi_common_device_print_name(&l_ngi_dhcp_alg_info.configuredDevices[l_i].device)));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_ngi_dhcp_alg_set_config(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						const NCM_DHCP_ALG_Config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   * l_dev;
    NGIDHCPAlgConfig l_ngi_dhcp_alg_config;
    uint32_t    l_i = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_dhcp_alg_set_config");

    NCM_COMMON_ASSERT( NULL != interface );
    NCM_COMMON_ASSERT( NULL != config );


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.dhcp_alg_set_config);

    /* Retrieve the DHCP ALG config and convert it into an NGI format. */
    l_ngi_dhcp_alg_config.useLastSearch = (uint8_t)config->applyLastSearchResult;
    l_ngi_dhcp_alg_config.isEnabled = (uint8_t)config->isEnabled;
    l_ngi_dhcp_alg_config.numDevices = config->numInterfaces;

    for (l_i = 0U; l_i < config->numInterfaces; l_i++)
    {
        /* Convert the NCM interface to an NGI device. */
        l_status = ncm_ngi_dhcp_alg_interface_to_dev(
                &l_ngi_dhcp_alg_config.devices[l_i],
                &config->interfaces[l_i]);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Can't convert DHCP ALG interface \"%s\" to NGI DHCP ALG device.",
                    config->interfaces[l_i].ifName));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        NCM_LOG_INFO(("NGI LAN Host - DHCP ALG will be configured on NGI dev \"%s\".",
                ncm_ngi_common_device_print_name(&l_ngi_dhcp_alg_config.devices[l_i].device)));
    }

#ifdef CQ910522
    if ( (config->applyLastSearchResult == 1) && (config->isEnabled == 1) && (config->numInterfaces == 0) )
    {
        l_ngi_dhcp_alg_config.useLastSearch = 0;
        l_ngi_dhcp_alg_config.numDevices    = 1;
        l_ngi_dhcp_alg_config.devices[0]    = patch_DHCPAlgSearchStatus.device;
    }
#endif /* CQ910522 */

    /* Set the new DHCP ALG configuration. */
    l_ngi_status = g_ngi_ctx.lanhost.dhcp_alg_set_config(l_dev, &l_ngi_dhcp_alg_config);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host dhcp_alg_set_config on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
#ifdef CQ1033080    /* Ignore the error status returned by NGI. */
        l_status = NCM_STATUS_OK;
#else
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
#endif /* CQ1033080 */
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_dhcp_alg_initiate_search(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						uint32_t numInterfaces,
						const NCM_DHCP_ALG_InterfaceInfo_t * interfaces)

{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   * l_dev;
    NGIDHCPAlgDeviceInfo   l_ngi_search_devices[NGI_DHCP_ALG_DEVICE_MAX_NB];
    uint32_t    l_i = 0U;
    ncm_ngi_interface_lanhost_ctx_t * l_lanhost_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_dhcp_alg_initiate_search");

    NCM_COMMON_ASSERT( NULL != interface );
    NCM_COMMON_ASSERT( 0U != numInterfaces );
    NCM_COMMON_ASSERT( NULL != interfaces );


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);
    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.dhcp_alg_initiate_search);

    /* Retrieve the DHCP ALG search config and convert it into an NGI format. */
    for (l_i = 0U; l_i < numInterfaces; l_i++)
    {
        /* Convert the NCM interface to an NGI device. */
        l_status = ncm_ngi_dhcp_alg_interface_to_dev(
                &l_ngi_search_devices[l_i],
                &interfaces[l_i]);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Can't convert DHCP ALG interface \"%s\" to NGI DHCP ALG device.",
                    interfaces[l_i].ifName));
            goto Error;
        }
        else {
            NCM_LOG_INFO(("NGI LAN Host - DHCP ALG search will be performed on NGI dev \"%s\" "
                    "with config method %#x.",
                    ncm_ngi_common_device_print_name(&l_ngi_search_devices[l_i].device),
                    l_ngi_search_devices[l_i].configMethod));
        }
    }

    /* Initiate a search using this DHCP ALG search configuration. */
    l_ngi_status = g_ngi_ctx.lanhost.dhcp_alg_initiate_search(l_dev, numInterfaces, l_ngi_search_devices);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host dhcp_alg_initiate_search on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* TODO: PVA - Launch a search status polling. */
#if NCM_LANHOST_SEARCH_POLLING
    /* Schedule a DHCP ALG search status polling. It should not be already initialized. */
    l_lanhost_ctx = NCM_NGI_GET_LANHOST_CTX(interface);
    if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID == l_lanhost_ctx->dhcp_alg_search_alarm_id)
    {
        l_status = ncm_server_main_scheduler_add_alarm(
                NCM_NGI_DHCP_ALG_DEFAULT_POLLING_PERIOD_MS,
                ncm_server_ngi_dhcp_alg_search_status_alarm_cb,
                NCM_SCHEDULER_ALARM_FLAG_REPEATED,
                (void *)interface,
                &l_lanhost_ctx->dhcp_alg_search_alarm_id);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Unable to schedule search polling alarm: %#x.", l_status));
            goto Error;
        }
    }
#endif

    /* Reset search status. Do not set it to "searching", otherwise
     * search event won't be generated. */
    l_lanhost_ctx->dhcp_alg_search_status = NGI_DHCP_ALG_STATUS_UNDEF;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_dhcp_alg_cancel_search(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   * l_dev;
    ncm_ngi_interface_lanhost_ctx_t * l_lanhost_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_dhcp_alg_cancel_search");

    NCM_COMMON_ASSERT( NULL != interface );

    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.dhcp_alg_cancel_search);

    /* Cancel the DHCP ALG search. */
    l_ngi_status = g_ngi_ctx.lanhost.dhcp_alg_cancel_search(l_dev);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host dhcp_alg_cancel_search on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

#if NCM_LANHOST_SEARCH_POLLING
    /* Stop the search polling. */
    l_lanhost_ctx = NCM_NGI_GET_LANHOST_CTX(interface);
    if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID != l_lanhost_ctx->dhcp_alg_search_alarm_id)
    {
        l_status = ncm_server_main_scheduler_del_alarm(l_lanhost_ctx->dhcp_alg_search_alarm_id);
        if (!SYSTEM_STATUS_IS_OK(l_status)) {
            NCM_LOG_ERROR(("NCM NGI - Unable to stop scheduled search status polling alarm (%#x): %#x.",
                    l_lanhost_ctx->dhcp_alg_search_alarm_id,
                    l_status));
        }
        l_lanhost_ctx->dhcp_alg_search_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    }
#endif

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_dhcp_alg_get_search_status(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						NCM_DHCP_ALG_SearchStatus_t * searchStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   * l_dev;
    NGIDHCPAlgSearchStatus l_ngi_search_status;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_dhcp_alg_get_search_status");

    NCM_COMMON_ASSERT( NULL != interface );
    NCM_COMMON_ASSERT( NULL != searchStatus );


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.dhcp_alg_get_search_status);

    /* Retrieve the DHCP ALG search status. */
    l_ngi_status = g_ngi_ctx.lanhost.dhcp_alg_get_search_status(l_dev, &l_ngi_search_status);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host dhcp_alg_get_search_status on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Convert the NGI DHCP ALG search status into an NCM DHCP ALG search status. */

    /* Convert the NGI device to an NCM interface. */
    l_status = ncm_ngi_dhcp_alg_dev_to_interface(
            &searchStatus->interface,
            &l_ngi_search_status.device);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't convert NGI DHCP ALG device \"%s\" to a DHCP ALG interface .",
                ncm_ngi_common_device_print_name(&l_ngi_search_status.device.device)));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    searchStatus->status = (NCM_DHCP_ALG_Status_t)l_ngi_search_status.status;
    memcpy(&searchStatus->dhcpServerAddr,
            &l_ngi_search_status.dhcpServerAddr,
            sizeof(searchStatus->dhcpServerAddr));
#ifdef CQ910522
    memcpy((unsigned char*)&patch_DHCPAlgSearchStatus,(unsigned char*)&l_ngi_search_status, sizeof(NGIDHCPAlgSearchStatus));
#endif /* CQ910522 */

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - IP
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_lanhost_get_nb_addresses(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t              * ifNumAddresses,
                        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   * l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_lanhost_get_nb_addresses");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(ifNumAddresses != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.get_ip_interfaces_num_entries);

    l_ngi_status = g_ngi_ctx.lanhost.get_ip_interfaces_num_entries(l_dev, ifNumAddresses);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host get_ip_interfaces_num_entries on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_lanhost_get_address(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t                addrIndex,
                        NCM_IF_Address_t      * ifAddress,
                        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGILANHostIPInterface l_ngi_ipInterfaces[10U];

    NCM_LOG_FN_ENTRY("ncm_server_ngi_lanhost_get_address");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(ifAddress != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);
    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.get_ip_interfaces);

    l_ngi_status = g_ngi_ctx.lanhost.get_ip_interfaces(l_dev, l_ngi_ipInterfaces, 10U);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host get_all_ip_interfaces on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    memset(ifAddress, 0, sizeof(NCM_IF_Address_t));
    memcpy(&(ifAddress->address), &(l_ngi_ipInterfaces[addrIndex].ipAddress), sizeof(struct sockaddr_storage));
    ifAddress->prefixLength = 0U;   /* Global address prefix length. */

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_lanhost_add_adress(
                        NCM_SESSION_Handle_t      sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_IF_Address_t  * ifAddress)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGILANHostIPInterface l_ngi_ipInterface;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_lanhost_get_address");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(ifAddress != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_ipInterface.addressingType = NGI_ADDRESSING_TYPE_STATIC;
    memcpy(&l_ngi_ipInterface.ipAddress, ifAddress, sizeof(l_ngi_ipInterface.ipAddress));
    l_ngi_ipInterface.prefixLength = 0U;

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.add_ip_interface);

    l_ngi_status = g_ngi_ctx.lanhost.add_ip_interface(l_dev, &l_ngi_ipInterface);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host add_ip_interface on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_lanhost_del_address(
                        NCM_SESSION_Handle_t     sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_IF_Address_t * ifAddress)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGILANHostIPInterface l_ngi_ipInterface;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_lanhost_get_address");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(ifAddress != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);


    l_ngi_ipInterface.addressingType = NGI_ADDRESSING_TYPE_STATIC;
    memcpy(&l_ngi_ipInterface.ipAddress, ifAddress, sizeof(l_ngi_ipInterface.ipAddress));
    l_ngi_ipInterface.prefixLength = 0U;

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.del_ip_interface);

    l_ngi_status = g_ngi_ctx.lanhost.del_ip_interface(l_dev, &l_ngi_ipInterface);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host del_ip_interface on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_lanhost_get_gateway(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status * interface,
        NCM_IF_Address_t     * ifGwAddresse,
        uint32_t               ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_lanhost_get_gateway");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_lanhost_get_dns_addresses(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status * interface,
        NCM_IF_Address_t      * ifPrimaryDNSAddress,
        NCM_IF_Address_t      * ifSecondaryDNSAddress,
        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_lanhost_get_dns_addresses");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_lanhost_get_addressing_type(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status * interface,
        NCM_IF_AddressingType_t * addressingType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_lanhost_get_addressing_type");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - DHCP Server
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_dhcp_server_get_addresses_pool(
        NCM_SESSION_Handle_t    sessionHandle,
        ncm_server_interface_status * interface,
        struct sockaddr_storage * poolStartAddress,
        struct sockaddr_storage * poolEndAddress,
        uint32_t                poolFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGILANHostDHCPServer l_ngi_dhcpsConf;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_dhcp_server_get_addresses_pool");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(poolStartAddress != NULL);
    NCM_COMMON_ASSERT(poolEndAddress != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.lanhost.get_dhcp_server_config);

    l_ngi_status = g_ngi_ctx.lanhost.get_dhcp_server_config(l_dev, &l_ngi_dhcpsConf);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host get_dhcp_server_config on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Return the start and end addresses of the pool. */
    memcpy(poolStartAddress, &l_ngi_dhcpsConf.minAddress, sizeof(struct sockaddr_storage));
    memcpy(poolEndAddress, &l_ngi_dhcpsConf.maxAddress, sizeof(struct sockaddr_storage));


Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}




/***************************************************************************
 *          Global virtual table
 ***************************************************************************/

static const struct ncm_dhcp_alg_vt g_ncm_ngi_dhcp_alg_vt = {
    ncm_server_ngi_dhcp_alg_get_capabilities,
    ncm_server_ngi_dhcp_alg_get_info,
    ncm_server_ngi_dhcp_alg_get_config,
    ncm_server_ngi_dhcp_alg_set_config,
    ncm_server_ngi_dhcp_alg_initiate_search,
    ncm_server_ngi_dhcp_alg_cancel_search,
    ncm_server_ngi_dhcp_alg_get_search_status
};


static const struct ncm_ip_vt g_ncm_ngi_lanhost_ip_vt = {
#if 0
    ncm_server_ngi_lanhost_ip_get_capabilities,
    ncm_server_ngi_lanhost_get_addresses,
#endif
    ncm_server_ngi_lanhost_get_nb_addresses,
    ncm_server_ngi_lanhost_get_address,
    ncm_server_ngi_lanhost_add_adress,
    ncm_server_ngi_lanhost_del_address,

    ncm_server_ngi_lanhost_get_gateway,
    ncm_server_ngi_lanhost_get_dns_addresses,
    ncm_server_ngi_lanhost_get_addressing_type
};


static const struct ncm_dhcp_server_vt g_ncm_ngi_dhcp_server_vt =
{
    ncm_server_ngi_dhcp_server_get_addresses_pool,
};


/***************************************************************************
 *          Public functions
 ***************************************************************************/


SYSTEM_STATUS ncm_server_ngi_lanhost_interface_init(
                    ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   * l_dev;
#if NCM_LANHOST_POLLING
    ncm_ngi_interface_lanhost_ctx_t * l_lanhost_ctx;
#endif
    NGILANHostCapabilities l_ngi_lanhost_capabilities;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_lanhost_interface_init");


    /* If the NGI LAN Host API is not available, make the corresponding
     * NCM API as not supported for this interface.
     */
    if (!g_ngi_ctx.is_lanhost_initialized)
    {
        interface->dhcp_alg = NULL;

        NCM_LOG_ERROR(("NCM NGI - DHCP ALG API not available for interface \"%s\".",
                interface->Name));

        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Check the capabilities for this interface. */
    l_dev = NCM_NGI_GET_DEV(interface);
    if (NULL == l_dev)
    {
        NCM_LOG_ERROR(("No NGI device context for interface \"%s\".", interface->Name));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    l_ngi_status = g_ngi_ctx.lanhost.get_capabilities(l_dev, &l_ngi_lanhost_capabilities);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - LAN Host get_capabilities on device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Set the IP virtual table for this interface. */
    interface->ip = &g_ncm_ngi_lanhost_ip_vt;

    /* Set the DHCP Server virtual table for this interface. */
    interface->dhcp_server = &g_ncm_ngi_dhcp_server_vt;

    /* Check the DHCP ALG feature is supported. */
    if (NCM_NGI_COMMON_IS_FEATURE_SUPPORTED(
        l_ngi_lanhost_capabilities.features, NGI_LANHOST_FEATURE_DHCP_ALG_METHODS))
    {
        /* Set the DHCP ALG virtual table for this interface. */
        interface->dhcp_alg = &g_ncm_ngi_dhcp_alg_vt;

 #if NCM_LANHOST_POLLING
        NCM_LOG_INFO(("NCM NGI - LAN Host DHCP ALG methods are supported by NGI device \"%s\"."
                    "DHCP ALG status polling will be initiated.",
                    ncm_ngi_common_device_print_name(l_dev)));

        /* Schedule a DHCP ALG status polling. It should not be already initialized. */
        l_lanhost_ctx = NCM_NGI_GET_LANHOST_CTX(interface);
        if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID == l_lanhost_ctx->dhcp_alg_alarm_id)
        {
            l_status = ncm_server_main_scheduler_add_alarm(
                    NCM_NGI_DHCP_ALG_DEFAULT_POLLING_PERIOD_MS,
                    ncm_server_ngi_dhcp_alg_status_alarm_cb,
                    NCM_SCHEDULER_ALARM_FLAG_REPEATED,
                    (void *)interface,
                    &l_lanhost_ctx->dhcp_alg_alarm_id);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Unable to schedule status polling alarm: %#x.", l_status));
                goto Error;
            }
        }
 #endif
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ngi_lanhost_interface_uninit(
                    ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_ngi_interface_lanhost_ctx_t * l_lanhost_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_lanhost_interface_uninit");

    /* Remove all the DHCP ALG status polling tasks. */
    l_lanhost_ctx = NCM_NGI_GET_LANHOST_CTX(interface);
    if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID != l_lanhost_ctx->dhcp_alg_alarm_id)
    {
        l_status = ncm_server_main_scheduler_del_alarm(l_lanhost_ctx->dhcp_alg_alarm_id);
        if (!SYSTEM_STATUS_IS_OK(l_status)) {
            NCM_LOG_ERROR(("NCM NGI - Unable to stop scheduled status polling alarm (%#x): %#x.",
                    l_lanhost_ctx->dhcp_alg_alarm_id,
                    l_status));
        }
        l_lanhost_ctx->dhcp_alg_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    }
    if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID != l_lanhost_ctx->dhcp_alg_search_alarm_id)
    {
        l_status = ncm_server_main_scheduler_del_alarm(l_lanhost_ctx->dhcp_alg_search_alarm_id);
        if (!SYSTEM_STATUS_IS_OK(l_status)) {
            NCM_LOG_ERROR(("NCM NGI - Unable to stop scheduled search status polling alarm (%#x): %#x.",
                    l_lanhost_ctx->dhcp_alg_search_alarm_id,
                    l_status));
        }
        l_lanhost_ctx->dhcp_alg_search_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    }
    l_lanhost_ctx->dhcp_alg_status = NGI_DHCP_ALG_STATUS_UNDEF;
    l_lanhost_ctx->dhcp_alg_search_status = NGI_DHCP_ALG_STATUS_UNDEF;

    /* Unset the DHCP ALG virtual table for this interface. */
    interface->dhcp_alg = NULL;

    /* Unset the IP virtual table for this interface. */
    interface->ip = NULL;

    /* Unset the DHCP Server virtual table for this interface. */
    interface->dhcp_server = NULL;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

