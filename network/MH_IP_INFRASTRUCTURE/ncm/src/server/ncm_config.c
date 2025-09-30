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
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <arpa/inet.h>


#include <systemutil_common.h>
#include <systemutil_thread.h>
#include <systemutil_handle.h>

#include <ncm.h>
#include <ncm_itc.h>
#include <ncm_server_util.h>
#include <ncm_server_route.h>
#include <ncm_server_address.h>
#include <ncm_server_interface.h>
#include <ncm_network_config.h>
#include <ncm_server_event.h>
#include <ncm_server_dhcp.h>
#include <ncm_server_ppp.h>
#include <ncm_server_conf_portmapping.h>
#include <ncm_server_time_mng.h>
#include <ncm_config_file.h>

/*
 * LOCAL STRUCTURE DEFINITIONS
 */

struct ncm_network_conf_id {
    IPC_ConnectionHandle ipc_id;
    uint32_t session_id;
};

/*
 * STATIC VARIABLE DECLARATIONS
 */

static ncm_server_allocator_t s_ncm_server_network_conf_allocator;


/*
 * STATIC FUNCTION DECLARATIONS
 */
static SYSTEM_STATUS ncm_network_config_add_in_list(
        SYSTEMUTIL_CTX_Context ctx,
        SYSTEMUTIL_DLIST_List_t conf_list,
        ncm_server_network_conf * conf);

static int32_t ncm_network_config_check_ID(
        const void *conf,
        const void *conf_id);

static SYSTEM_STATUS ncm_network_config_open_current(
        SYSTEMUTIL_CTX_Context ctx,
        SYSTEMUTIL_DLIST_List_t opened_conf_list,
        ncm_server_network_conf * current_conf,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id);

static SYSTEM_STATUS ncm_network_config_open_default_factory(
        SYSTEMUTIL_CTX_Context ctx,
        SYSTEMUTIL_DLIST_List_t opened_conf_list,
        ncm_server_network_conf * current_conf,
        const ncm_server_network_conf * template_new_conf,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id);

static SYSTEM_STATUS ncm_network_config_open_new(
        SYSTEMUTIL_CTX_Context ctx,
        SYSTEMUTIL_DLIST_List_t opened_conf_list,
        const ncm_server_network_conf * template_new_conf,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id);

int32_t NCM_Check_Interface_Name(
        const void *interface,
        const void *ifName);

static SYSTEM_STATUS ncm_config_ppp_close(
        const NCM_IF_Name_t   interface);


/*!
 * @brief
 *  Free the contains of a NCM network configuration.
 *  Warning, the 'SessionSetGet' is not freed.
 *
 * @param[in] config A NCM network configuration. Must not be NULL.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE
 */
SYSTEM_STATUS NCM_SERVER_CleanupConf(
        ncm_server_network_conf *config,
        NCM_Configuration_t confName)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_SERVER_CleanupConf");

    NCM_COMMON_ASSERT( NULL != config );

    /* Free the routes */
    l_ret = ncm_server_route_free_list(&config->RouteList);
    if (l_ret == NCM_STATUS_OK)
    {
        NCM_LOG_INFO(("The route list of the opened conf %s has been freed and destroyed.",
             NCM_COMMON_TRANSLATE_CONF_TO_STRING(confName)));
    }
    else
    {
        NCM_LOG_ERROR(("Can't free and destroy the route list of the opened conf %s: %#x",
             NCM_COMMON_TRANSLATE_CONF_TO_STRING(confName), l_ret));
    }

    /* Free data of all interfaces */
    l_ret = ncm_server_util_free_and_destroy_list(
                    &(config->InterfaceList),
                    NULL,
                    ncm_server_interface_systemutil_free_interface);
    if (l_ret == NCM_STATUS_OK)
    {
        NCM_LOG_INFO(("The interface list of the opened conf %s "
                 "has been freed and destroyed.",
             NCM_COMMON_TRANSLATE_CONF_TO_STRING(confName)));
    }
    else
    {
        NCM_LOG_ERROR(("Can't free and destroy the interface list "
                 "of the opened conf %s: %#x",
             NCM_COMMON_TRANSLATE_CONF_TO_STRING(confName), l_ret));
    }

    /* Free PPP data */
    ncm_server_ppp_free_options (&(config->PPP_options));

    NCM_LOG_INFO(("PPP options have been freed from opened conf %s.",
            NCM_COMMON_TRANSLATE_CONF_TO_STRING(confName)));

    /* Free the TIME configuration. */
    l_ret = ncm_server_conf_time_delete(&config->timeConf);
    if (l_ret == NCM_STATUS_OK)
    {
        NCM_LOG_INFO(("The TIME configuration of the opened conf %s has been freed and destroyed.",
                NCM_COMMON_TRANSLATE_CONF_TO_STRING(confName)));
    }
    else
    {
        NCM_LOG_ERROR(("Can't free and destroy the TIME configuration of the opened conf %s: %#x",
                NCM_COMMON_TRANSLATE_CONF_TO_STRING(confName), l_ret));
    }

    /* Avoid warning in case of DIAG_RELEASE */
    confName = confName;

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


/*!
 * @brief
 *  Free a NCM network configuration (structure named ncm_server_network_conf).
 *
 * @param[in] config A NCM network configuration.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE
 */
SYSTEM_STATUS NCM_SERVER_FreeConf(
        ncm_server_network_conf *config)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("NCM_SERVER_FreeConf");

    if ((config != NULL) &&
        (config->ConfName != NCM_CONFIG_LASTVALUE))
    {
        NCM_Configuration_t l_ConfName = config->ConfName;

        /*
         * First of all, Erase the name of the conf to protect against using it.
         * Thus, the conf is locked.
         */
        config->ConfName = NCM_CONFIG_LASTVALUE;

        l_ret = NCM_SERVER_CleanupConf(config, l_ConfName);
        if (l_ret != NCM_STATUS_OK)
        {
            NCM_LOG_ERROR(("Error during the cleanup of the opened conf %s: %#x.",
                        NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_ConfName), l_ret));
        }

        if (config->SessionSetGet != NULL)
        {
            ncm_server_net_conf_free_get_set_session(config->SessionSetGet);
            config->SessionSetGet = NULL;
        }


#ifdef DEBUG
        /*
         * Clean the memory before freeing it.
         * By this way, we hope detecting use of freed conf.
         */
        memset(config, 0, sizeof(*config));
#endif
        /* Free the empty opened conf */
        ncm_server_free_element(
                &s_ncm_server_network_conf_allocator,
                &config);
    }
#ifndef DIAG_RELEASE
    if ((config != NULL) &&
        (config->ConfName == NCM_CONFIG_LASTVALUE))
    {
        NCM_LOG_ERROR(("Can't free the network conf because it is locked "
                     "(the name is already changed to NCM_CONFIG_LASTVALUE)."));
        l_ret = NCM_STATUS_FAILURE;
    }
#endif /* DIAG_RELEASE */
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

/*!
 * @brief
 *  Free a NCM network configuration (structure named ncm_server_network_conf) list.
 *
 * @param[in] list List of nodes in which the data have to been freed.
 * @param[in] node Ignored.
 * @param[in] context Ignored.
 *
 */
void NCM_SERVER_SYSTEMUTIL_FreeConfList(
        SYSTEMUTIL_DLIST_List_t list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void *context)
{
    ncm_server_network_conf *l_conf;
    /* Get the stored opended conf */
    NCM_LOG_FN_ENTRY("NCM_SERVER_SYSTEMUTIL_FreeConfList");

    l_conf = (ncm_server_network_conf *)SYSTEMUTIL_DLIST_NodeGet(node);
    if (NCM_SERVER_FreeConf(l_conf) != NCM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to free one opened conf."));
    }
    /* Erase the stored pointer from the node */
    (void)SYSTEMUTIL_DLIST_NodePut(node, NULL);

    /* To apply MISRA rules */
    list = list;
    context = context;

    NCM_LOG_RETURN(("<-| NCM_SERVER_SYSTEMUTIL_FreeConfList"));
    return;
}

/******************************************************************************
 * Details for ncm_config_retrieve_running
 *****************************************************************************/
SYSTEM_STATUS ncm_config_retrieve_running(
        SYSTEMUTIL_CTX_Context   ctx,
        SYSTEMUTIL_DLIST_List_t *interface_status_list,
        ncm_server_network_conf **currentConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_ppp_conf_t *l_ppp_conf = NULL;
    struct if_nameindex *l_if_nameindex = NULL, *l_if_ni = NULL;
    NCM_IF_Address_t     l_dp_address;
    NCM_AddressString_t  l_dp_gateway, l_dp_dns_addresses_primary;
    NCM_DHCPFlags_t      l_DHCP_flags = 0U;
    ncm_server_network_conf *l_conf = *currentConf;
    SYSTEM_STATUS        l_ret = NCM_STATUS_FAILURE;
    bool                 l_is_DHCP_started = false, l_is_DHCP_stateless = false;


    NCM_LOG_FN_ENTRY("ncm_config_retrieve_running");

    /* Close all open PPP tunnel. */
    ncm_server_ppp_mutex_lock();

    l_ppp_conf = ncm_server_ppp_get_conf(false);

    if (l_ppp_conf != NULL)
    {
        l_status = ncm_server_ppp_close(l_ppp_conf->interface);
#ifndef DIAG_RELEASE
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to close all opened PPP tunnel: %#lx.",
                            l_status));
        }
#endif /* !DIAG_RELEASE */
        l_status = ncm_server_ppp_free_conf();
#ifndef DIAG_RELEASE
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to free the PPP internal conf: %#lx.",
                            l_status));
        }
#endif /* !DIAG_RELEASE */
    }
    ncm_server_ppp_mutex_unlock();

    /*
     * Update the Current Conf (and the interface status list)
     * before applying.
     */
    l_status = NCM_SERVER_GetCurrentConf(
                    ctx,
                    interface_status_list,
                    currentConf);

    /* Update the l_conf as currentConf has changed. */
    l_conf = *currentConf;
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("Getting the running current configuration has succeeded."));
        /*
         * Prepare the list of interface template.
         * This list is used to create a network configuration.
         */
        l_if_nameindex = if_nameindex();
        if (l_if_nameindex != NULL)
        {
            for(l_if_ni = l_if_nameindex;
                l_if_ni->if_index != 0U;
                l_if_ni++)
            {
                /***********************************************/
                /* Try to get the negotiated option of DHCPv4. */
                /***********************************************/
                memset(&l_dp_address, 0, sizeof(l_dp_address));
                memset(l_dp_gateway, 0, sizeof(l_dp_gateway));
                memset(l_dp_dns_addresses_primary, 0, sizeof(l_dp_dns_addresses_primary));

                l_ret = ncm_server_dhcp_is_dhcp_started(l_if_ni->if_name,
                                false,
                                &l_is_DHCP_started,
                                &l_DHCP_flags,
                                &l_is_DHCP_stateless);
                if (!SYSTEM_STATUS_IS_OK(l_ret))
                {
                    NCM_LOG_ERROR(("Failed to get the DHCPv4 status on the interface \"%s\": %#x.",
                                l_if_ni->if_name,
                                l_ret));
                    l_DHCP_flags = 0U;
                    l_is_DHCP_started = false;
                }
                if (l_is_DHCP_started)
                {
                    /* The NCM_SERVER_GetCurrentConf() may detect a default route but with an incorrect adressingtype. */
                    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_DHCP_flags, NCM_DHCP_GATEWAY))
                    {
                        /*
                         * As the DHCP has been started with the GW option, the default route is from DHCP.
                         * The function ncm_server_interface_negotiate_lease() will set the flag. So, we 
                         * just have to reset the flag.
                         */
                        NCM_COMMON_BITFIELD_UNSET_BIT(l_conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK);
                    }
                    l_ret = ncm_server_interface_negotiate_lease(
                                    l_conf->InterfaceList,
                                    l_if_ni->if_name,
                                    &(l_conf->StateFlags),
                                    l_DHCP_flags);
                    if (NCM_STATUS_OK != l_ret)
                    {
                        NCM_LOG_ERROR(("Failed to set the DHCPv4 options (%#lx) on the interface \"%s\" in the conf: %#lx.",
                                    l_DHCP_flags, l_if_ni->if_name, l_ret));
                    }
                    else
                    {
                        NCM_LOG_INFO(("Setting the DHCPv4 options (%#lx) on the interface \"%s\" succeeds.",
                                    l_DHCP_flags, l_if_ni->if_name));
                    }
                }

                /***********************************************/
                /* Try to get the negotiated option of DHCPv6. */
                /***********************************************/
                memset(&l_dp_address, 0, sizeof(l_dp_address));
                memset(&(l_dp_gateway[0]), 0, sizeof(l_dp_gateway));
                memset(&(l_dp_dns_addresses_primary[0]), 0, sizeof(l_dp_dns_addresses_primary));

                l_ret = ncm_server_dhcp_is_dhcp_started(l_if_ni->if_name,
                                true,
                                &l_is_DHCP_started,
                                &l_DHCP_flags,
                                &l_is_DHCP_stateless);
                if (!SYSTEM_STATUS_IS_OK(l_ret))
                {
                    NCM_LOG_ERROR(("Failed to get the DHCPv6 status on the interface \"%s\": %#x.",
                                l_if_ni->if_name,
                                l_ret));
                    l_DHCP_flags = 0U;
                    l_is_DHCP_started = false;
                }
                if (l_is_DHCP_started)
                {
                    /* The NCM_SERVER_GetCurrentConf() may detect a default route but with an incorrect adressingtype. */
                    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_DHCP_flags, NCM_DHCP_GATEWAY))
                    {
                        /*
                         * As the DHCP has been started with the GW option, the default route is from DHCP.
                         * The function ncm_server_interface_negotiate_lease() will set the flag. So, we 
                         * just have to reset the flag.
                         */
                        NCM_COMMON_BITFIELD_UNSET_BIT(l_conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK_V6);
                    }
                    l_ret = ncm_server_interface_negotiate_lease_v6(
                                    l_conf->InterfaceList,
                                    l_if_ni->if_name,
                                    &(l_conf->StateFlags),
                                    l_DHCP_flags,
                                    l_is_DHCP_stateless);
                    if (NCM_STATUS_OK != l_ret)
                    {
                        NCM_LOG_ERROR(("Failed to set the DHCPv6 options (%#lx) and mode (\"%s\") on the interface \"%s\" in the conf: %#lx.",
                                    l_DHCP_flags,
                                    (l_is_DHCP_stateless?"stateless":"stateful"),
                                    l_if_ni->if_name,
                                    l_ret));
                    }
                    else
                    {
                        NCM_LOG_INFO(("Setting the DHCPv6 options (%#lx) and mode (\"%s\") on the interface \"%s\" succeeds.",
                                    l_DHCP_flags,
                                    (l_is_DHCP_stateless?"stateless":"stateful"),
                                    l_if_ni->if_name));
                    }
                }
                /* TODO: Deals with the PPPD. */
            }
            if_freenameindex(l_if_nameindex);
        }
        else
        {
            NCM_COMMON_PRINT_ERRNO();
            NCM_LOG_ERROR(("Failed to get the interface list."));
            l_status = NCM_STATUS_FAILURE;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/******************************************************************************
 * Details for NCM_SERVER_GetCurrentConf
 *****************************************************************************/
SYSTEM_STATUS NCM_SERVER_GetCurrentConf(
        SYSTEMUTIL_CTX_Context   ctx,
        SYSTEMUTIL_DLIST_List_t *interface_status_list,
        ncm_server_network_conf **currentConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_status_2 = NCM_STATUS_FAILURE;
    ncm_server_network_conf *l_current_conf = NULL;
    bool l_is_global_set = false, l_is_global_v6_set = false;

    NCM_LOG_FN_ENTRY("NCM_SERVER_GetCurrentConf");

    l_status = ncm_server_alloc_element(
            &s_ncm_server_network_conf_allocator,
            &l_current_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the current network configuration: %#x.",
                l_status));
        goto Error2;
    }

    l_current_conf->PPP_options = NULL;

    l_status = ncm_server_interface_get_current_list(
                ctx,
                interface_status_list,
                &(l_current_conf->InterfaceList),
                &(l_current_conf->StateFlags));
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        l_status = ncm_server_route_get_running_route_list(
                            &(l_current_conf->RouteList),
                            &(l_current_conf->StateFlags),
                            ctx);
    }
    else
    {
        NCM_LOG_ERROR(("Can't get the current interface list for the current conf."));
    }

    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        int32_t l_ret = 0;
        uint8_t l_nb_dns = NCM_SERVER_MAX_DNS_NB - 1U;

        /* Get the whole interface address list */
        l_ret = xnet_dns_get_servers(
                            &(l_current_conf->DNSAddresses[0]),
                            l_nb_dns, &l_nb_dns);
        if (l_ret != 0)
        {
            NCM_LOG_ERROR(("xnet_dns_get_servers(3, \"%u\") failed with errno:", l_nb_dns));
            NCM_COMMON_PRINT_ERRNO();

            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            if (l_nb_dns > 0U)
            {
                NCM_LOG_INFO(("Found %u DNS server address%s.",
                            l_nb_dns, ((l_nb_dns>1U)?"es":"")));
                memset(&(l_current_conf->DNSAddresses[l_nb_dns]), 0,
                        (sizeof(l_current_conf->DNSAddresses) - (l_nb_dns * sizeof(l_current_conf->DNSAddresses[0]))));
                NCM_COMMON_BITFIELD_SET_BIT(l_current_conf->StateFlags , NCM_SERVER_DNS_STATIC);

                /* DNS are already set: notify it. */
                (void)ncm_server_event_global_status_notify_dns_added();
            }
            else
            {
                NCM_LOG_INFO(("No DNS server address found."));
            }

            /* Setting global start time in case network is already configured */
            l_status_2 = ncm_server_event_global_get_event_status(
#if 0
                    l_current_conf, *interface_status_list,
#endif
                    &l_is_global_set, &l_is_global_v6_set);
            if (!SYSTEM_STATUS_IS_OK(l_status_2))
            {
                NCM_LOG_INFO(("Failed to retrieve the global status: %#x", l_ret));
                goto Error;
            }

            if (l_is_global_set)
            {
                ncm_server_event_init_if_not_uptime(NCM_SESSION_UPTIME_GLOBAL_NETWORK);
            }
            if (l_is_global_v6_set)
            {
                ncm_server_event_init_if_not_uptime(NCM_SESSION_UPTIME_GLOBAL_NETWORK_IPv6);
            }

        }
    }
    else
    {
        NCM_LOG_ERROR(("Can't get the current route list for the current conf."));
    }

Error:
    /*
     * In all case, we name the conf
     * to finish the creation
     * or
     * to allow to delete
     */
    l_current_conf->ConfName = NCM_CONFIG_CURRENT;
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
#ifndef DIAG_RELEASE
        SYSTEM_STATUS l_ret =
#else
        (void)
#endif /* !DIAG_RELEASE */
            NCM_SERVER_FreeConf(l_current_conf);
#ifndef DIAG_RELEASE
        if (l_ret != NCM_STATUS_OK)
        {
            NCM_LOG_ERROR(("Can't free the current conf: #%lx.",
                        l_ret));
        }
#endif /* DIAG_RELEASE */
        l_current_conf = NULL;
    }

Error2:
    *currentConf = l_current_conf;
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

int32_t NCM_Check_Interface_Name(const void *interface, const void *ifName)
{
    int32_t l_ret = -1;
    ncm_server_interface *l_interface = (ncm_server_interface *)interface;

    NCM_LOG_DECLARE_FUNCTION("NCM_Check_Interface_Name");

    if ((l_interface != NULL) &&
        (ifName != NULL))
    {
        l_ret = strncmp(l_interface->Name,
                        (const char *)ifName,
                        sizeof(l_interface->Name));
    }
#ifndef DIAG_RELEASE
    else
    {
        if (interface == NULL)
        {
            NCM_LOG_INFO(("interface is NULL so that the comparison fails."));
        }
        if (ifName == NULL)
        {
            NCM_LOG_INFO(("ifName is NULL so that the comparison fails."));
        }
    }
#endif /* DIAG_RELEASE */
    return l_ret;
}

ncm_server_interface *NCM_Find_interface_by_name(
        SYSTEMUTIL_DLIST_List_t interfaceList,
        const NCM_IF_Name_t ifName)
{
    ncm_server_interface *l_interface = NULL;

    NCM_LOG_FN_ENTRY("NCM_Find_interface_by_name");

    l_interface = ncm_server_util_list_find(
            interfaceList,
            ifName,
            NCM_Check_Interface_Name);

    NCM_LOG_FN_EXIT(l_interface);
    return l_interface;
}


SYSTEM_STATUS ncm_server_network_conf_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_network_conf_allocator_create"));

    l_status = ncm_server_allocator_create(
                &s_ncm_server_network_conf_allocator,
                memory_pool,
                max_instance,
                sizeof(ncm_server_network_conf),
                "ncm_server_network_conf");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_network_conf_allocator_destroy(void)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_network_conf_allocator_destroy"));

    l_status = ncm_server_allocator_destroy(
            &s_ncm_server_network_conf_allocator);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



SYSTEM_STATUS ncm_network_config_alloc_and_copy(
        SYSTEMUTIL_CTX_Context ctx,
        const ncm_server_network_conf * source,
        ncm_server_network_conf **destination)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_network_conf *l_conf = *destination;

    NCM_LOG_FN_ENTRY("ncm_network_config_alloc_and_copy");

    /*
     * If *destination has already been filled,
     * the allocation has alrady been done.
     */
    if (l_conf == NULL)
    {
        l_status = ncm_server_alloc_element(
                &s_ncm_server_network_conf_allocator,
                &l_conf);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to allocate new NCM network configuration: %#x.",
                    l_status));
            goto Error;
        }
    }

    memcpy(l_conf, source, sizeof(*l_conf));
    l_conf->RouteList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    l_conf->InterfaceList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    l_conf->ClientIPCID = 0U;
    l_conf->ClientSessionID = 0U;
    l_conf->SessionSetGet = NULL;
    l_conf->PPP_options = NULL;
    l_conf->timeConf = NULL;

    l_status = ncm_server_route_copy_lists(
                    ctx,
                    source->RouteList,
                    &l_conf->RouteList);
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("Copying the route list of the conf \"%s\" has succeeded.",
                    NCM_COMMON_TRANSLATE_CONF_TO_STRING(source->ConfName)));

        l_status = ncm_server_interface_copy_lists(
                            ctx,
                            source->InterfaceList,
                            &l_conf->InterfaceList);

        if (SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_INFO(("Copying the interface list of the conf \"%s\" has succeeded.",
                        NCM_COMMON_TRANSLATE_CONF_TO_STRING(source->ConfName)));

            if (source->PPP_options != NULL)
            {
                l_status = ncm_server_ppp_duplicate_options (
                                          &(l_conf->PPP_options),
                                          source->PPP_options);
                if (l_status != NCM_STATUS_OK)
                {
                     NCM_LOG_ERROR(("Failed to copy the PPP options from \"%s\" into the running conf: %#x",
                            NCM_COMMON_TRANSLATE_CONF_TO_STRING(source->ConfName), l_status));

                    ncm_server_ppp_free_options(&(l_conf->PPP_options));
                }
            }


            /* Time config is owned by Time Manager. Copy it only when opening current. */
            l_conf->timeConf = NULL;
        }
        else
        {
            NCM_LOG_ERROR(("Failed to copy the interface list of the conf \"%s\": %#lx.",
                        NCM_COMMON_TRANSLATE_CONF_TO_STRING(source->ConfName),
                        l_status));
            l_conf->InterfaceList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Failed to copy the route list of the conf \"%s\": %#lx.",
                    NCM_COMMON_TRANSLATE_CONF_TO_STRING(source->ConfName),
                    l_status));
        l_conf->RouteList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    }

Error:
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        *destination = l_conf;
        l_status = NCM_STATUS_OK;
    }
    else
    {
        /* Try to free all that we can. */
        (void)NCM_SERVER_FreeConf(l_conf);
        *destination = NULL;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_network_config_add_in_list(
        SYSTEMUTIL_CTX_Context ctx,
        SYSTEMUTIL_DLIST_List_t conf_list,
        ncm_server_network_conf * conf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    NCM_LOG_FN_ENTRY("ncm_network_config_add_in_list");

    l_status = SYSTEMUTIL_DLIST_NodeCreate(
                    &l_node,
                    ctx,
                    conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create the node: %#x.", l_status));
        l_status = ncm_server_util_convert_systemutil_status(l_status);
    }
    else
    {
        l_status = SYSTEMUTIL_DLIST_Prepend(
                        conf_list,
                        l_node);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add the node in the list: %#x.", l_status));
            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_node);
#ifdef DEBUG
            l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
#endif
            l_status = ncm_server_util_convert_systemutil_status(l_status);
        }
        else
        {
            l_status = NCM_STATUS_OK;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static int32_t ncm_network_config_check_ID(
        const void *conf,
        const void *conf_id)
{
    int32_t l_ret = 0;
    ncm_server_network_conf *l_conf = (ncm_server_network_conf *)conf;
    struct ncm_network_conf_id *l_conf_id =
        (struct ncm_network_conf_id *)conf_id;

    NCM_LOG_FN_ENTRY("ncm_network_config_check_ID");

    if ((l_conf != NULL) &&
        (conf_id != NULL))
    {
        if ((l_conf->ClientIPCID == l_conf_id->ipc_id) &&
            (l_conf->ClientSessionID == l_conf_id->session_id))
        {
            l_ret = 0;
        }
        else
        {
            l_ret = 1;
        }
    }
#ifndef DIAG_RELEASE
    else
    {
        if (l_conf == NULL)
        {
            NCM_LOG_INFO(("conf is NULL so that the comparation fails."));
        }
        if (conf_id == NULL)
        {
            NCM_LOG_INFO(("conf_id is NULL so that the comparation fails."));
        }
    }
#endif /* DIAG_RELEASE */
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

ncm_server_network_conf *ncm_network_config_find_by_ID(
        SYSTEMUTIL_DLIST_List_t conf_list,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id)
{
    ncm_server_network_conf *l_conf = NULL;
    struct ncm_network_conf_id l_conf_id;

    NCM_LOG_FN_ENTRY("ncm_network_config_find_by_ID");

    l_conf_id.ipc_id = ipc_conn_hdl;
    l_conf_id.session_id = session_id;

    l_conf = ncm_server_util_list_find(
            conf_list,
            &l_conf_id,
            ncm_network_config_check_ID);

    NCM_LOG_FN_EXIT(l_conf);
    return l_conf;
}


static SYSTEM_STATUS ncm_network_config_open_new(
        SYSTEMUTIL_CTX_Context ctx,
        SYSTEMUTIL_DLIST_List_t opened_conf_list,
        const ncm_server_network_conf * template_new_conf,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_network_conf * l_conf = NULL;
    NCM_LOG_FN_ENTRY("ncm_network_config_open_new");

    l_status = ncm_network_config_alloc_and_copy(
            ctx,
            template_new_conf,
            &l_conf);
    if (SYSTEM_STATUS_IS_OK(l_status) &&
            (l_conf != NULL))
    {
        l_conf->ClientIPCID = ipc_conn_hdl;
        l_conf->ClientSessionID = session_id;
        l_status = ncm_network_config_add_in_list(
                ctx,
                opened_conf_list,
                l_conf);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add NCM_CONFIG_NEW "
                        "in opened conf list."));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Failed to copy template conf "
                    "in new one."));
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
#ifdef DEBUG
        if (l_conf != NULL)
        {
            memset(l_conf, 0, sizeof(*l_conf));
        }
#endif
        (void)NCM_SERVER_FreeConf(l_conf);
#ifdef DEBUG
        l_conf = NULL;
#endif
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_network_config_open_default_factory(
        SYSTEMUTIL_CTX_Context ctx,
        SYSTEMUTIL_DLIST_List_t opened_conf_list,
        ncm_server_network_conf * current_conf,
        const ncm_server_network_conf * template_new_conf,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_network_conf * l_conf = NULL;
    NCM_LOG_FN_ENTRY("ncm_network_config_open_default_factory");

    l_status = ncm_network_config_alloc_and_copy(
                    ctx,
                    template_new_conf,
                    &l_conf);
    if (SYSTEM_STATUS_IS_OK(l_status) &&
        (l_conf != NULL))
    {
        l_conf->ClientIPCID = ipc_conn_hdl;
        l_conf->ClientSessionID = session_id;
        l_conf->ConfName = NCM_CONFIG_DEFAULT_FACTORY;
        l_status = ncm_network_config_add_in_list(
                        ctx,
                        opened_conf_list,
                        l_conf);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add NCM_CONFIG_DEFAULT_FACTORY "
                        "in opened conf list."));
#ifdef DEBUG
            memset(l_conf, 0, sizeof(*l_conf));
#endif
            (void)NCM_SERVER_FreeConf(l_conf);
#ifdef DEBUG
            l_conf = NULL;
#endif
        }
        else
        {
            l_status = ncm_config_file_update_for_default_conf(
                            ctx,
                            l_conf);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                SYSTEM_STATUS l_close_status = NCM_STATUS_FAILURE;
                NCM_Configuration_t l_conf_id = NCM_CONFIG_LASTVALUE;
                NCM_LOG_INFO(("Failed to update NCM_CONFIG_DEFAULT_FACTORY: %#lx.",
                            l_status));
                l_close_status = ncm_server_network_conf_close(
                                    opened_conf_list,
                                    current_conf,
                                    ipc_conn_hdl,
                                    session_id,
                                    &l_conf_id);
                if (!SYSTEM_STATUS_IS_OK(l_close_status))
                {
                    NCM_LOG_ERROR(("Failed to close "
                                "NCM_CONFIG_DEFAULT_FACTORY: %#lx."));
                }
                else
                {
                    NCM_LOG_INFO(("NCM_CONFIG_DEFAULT_FACTORY "
                                "has been closed."));
                }
#ifdef DEBUG
                l_conf = NULL;
#endif
            }
        }
    }
    else
    {
        NCM_LOG_ERROR(("Failed to copy template conf in new one."));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_network_config_open_current(
        SYSTEMUTIL_CTX_Context ctx,
        SYSTEMUTIL_DLIST_List_t opened_conf_list,
        ncm_server_network_conf * current_conf,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_network_conf * l_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_network_config_open_current");

    if (((current_conf->ClientIPCID != 0U) &&
         (current_conf->ClientIPCID != ipc_conn_hdl)) ||
        ((current_conf->ClientSessionID != 0U) &&
         (current_conf->ClientSessionID != session_id)))
    {
        NCM_LOG_INFO(("The Current conf is already used by client %#x : %p.",
                 current_conf->ClientIPCID, current_conf->ClientSessionID));
        l_status = NCM_STATUS_CONFIG_BUSY;
        goto Error;
    }

    current_conf->ClientIPCID = ipc_conn_hdl;
    current_conf->ClientSessionID = session_id;
    l_status = ncm_network_config_alloc_and_copy(
                ctx,
                current_conf,
                &l_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status)
        || (l_conf == NULL))
    {
        NCM_LOG_ERROR(("Failed to copy NCM_CONFIG_CURRENT conf: %#x.",
                l_status));
        goto Error;
    }

    /* Copy the current TIME configuration. This has a meaning only for "Current" conf. */
    l_status = ncm_server_time_mng_get_config(&l_conf->timeConf);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to copy the TIME configuration: %#lx.",
                l_status));
        goto Error;
    }
    else {
        NCM_LOG_INFO(("Copying the TIME configuration has succeeded."));
    }

    /* Add this conf in the opened conf list. */
    l_conf->ClientIPCID = ipc_conn_hdl;
    l_conf->ClientSessionID = session_id;
    l_status = ncm_network_config_add_in_list(
                ctx,
                opened_conf_list,
                l_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add NCM_CONFIG_CURRENT in opened conf list."));
        goto Error;
    }

Error:
    /* Do not reset Client info of conf if it was already locked. */
    if (!SYSTEM_STATUS_IS_OK(l_status)
        && (NCM_STATUS_CONFIG_BUSY != l_status))
    {
        if (l_conf != NULL)
        {
#ifdef DEBUG
            memset(l_conf, 0, sizeof(*l_conf));
#endif
            (void)NCM_SERVER_FreeConf(l_conf);
#ifdef DEBUG
            l_conf = NULL;
#endif
        }
        current_conf->ClientIPCID = 0U;
        current_conf->ClientSessionID = 0U;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS  ncm_server_network_conf_open(
        SYSTEMUTIL_CTX_Context ctx,
        SYSTEMUTIL_DLIST_List_t opened_conf_list,
        ncm_server_network_conf * current_conf,
        const ncm_server_network_conf * template_new_conf,
        NCM_Configuration_t conf_name,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_network_conf * l_conf = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_network_conf_open");

    l_conf = ncm_network_config_find_by_ID(
                    opened_conf_list,
                    ipc_conn_hdl,
                    session_id);
    if (l_conf != NULL)
    {
        NCM_LOG_ERROR(("This client has already opened another conf : %s.",
                NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_conf->ConfName)));
        l_status = NCM_STATUS_CONFIG_BUSY;
    }
    else
    {
        switch (conf_name)
        {

            case NCM_CONFIG_BOOT:
            {
                /* Deprecated. */
                l_status = NCM_STATUS_NOT_SUPPORTED;
                break;
            }
            case NCM_CONFIG_DEFAULT_FACTORY:
            {
                 l_status = ncm_network_config_open_default_factory(
                                ctx,
                                opened_conf_list,
                                current_conf,
                                template_new_conf,
                                ipc_conn_hdl,
                                session_id);
                break;
            }
            case NCM_CONFIG_NEW:
            {
                l_status = ncm_network_config_open_new(
                                ctx,
                                opened_conf_list,
                                template_new_conf,
                                ipc_conn_hdl,
                                session_id);
                break;
            }
            case NCM_CONFIG_CURRENT:
            {
                l_status = ncm_network_config_open_current(
                                ctx,
                                opened_conf_list,
                                current_conf,
                                ipc_conn_hdl,
                                session_id);
                break;
            }
            default:
            {
                NCM_LOG_ERROR(("Invalid configuration name : %lu", conf_name));
                l_status = NCM_STATUS_INVALID_PARAMETER;
                break;
            }
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_network_conf_close(
        SYSTEMUTIL_DLIST_List_t opened_conf_list,
        ncm_server_network_conf *current_conf,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id,
        NCM_Configuration_t *config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_return = NCM_STATUS_OK;
    ncm_server_network_conf *l_conf = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_node;

    NCM_LOG_FN_ENTRY("ncm_server_network_conf_close");

    if ((config != NULL) &&
        (opened_conf_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        struct ncm_network_conf_id l_conf_id;

        memset(&l_conf_id, 0, sizeof(l_conf_id));
        l_conf_id.ipc_id = ipc_conn_hdl;
        l_conf_id.session_id = session_id;

        l_node = SYSTEMUTIL_DLIST_Find(
                        opened_conf_list,
                        &l_conf_id,
                        ncm_network_config_check_ID);

        if (l_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            NCM_LOG_INFO(("A node has been found."));
            l_status = SYSTEMUTIL_DLIST_Remove(
                            opened_conf_list,
                            l_node);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to remove the conf"
                            "from the opened list."));
                l_return = NCM_STATUS_FAILURE;
                *config = NCM_CONFIG_UNDEF;
            }
            else
            {
                l_conf = SYSTEMUTIL_DLIST_NodeGet(l_node);
                if (l_conf != NULL)
                {
                    *config = l_conf->ConfName;
                    if ((l_conf->ConfName == NCM_CONFIG_CURRENT) && (current_conf != NULL))
                    {
                        current_conf->ClientIPCID = 0U;
                        current_conf->ClientSessionID = 0U;
                    }
                    l_conf->ClientIPCID = 0U;
                    l_conf->ClientSessionID = 0U;
                    l_status = NCM_SERVER_FreeConf(l_conf);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to free network configuration."));
                        l_return = NCM_STATUS_FAILURE;
                    }
#ifdef DEBUG
                    l_conf = NULL;
#endif
                }
                l_status = SYSTEMUTIL_DLIST_NodeDestroy(
                                    l_node);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to remove the conf"
                                   "from the opened list."));
                    l_return = NCM_STATUS_FAILURE;
                }
            }
        }
        else
        {
            NCM_LOG_WARN(("Failed to find the opened conf."));
            *config = NCM_CONFIG_UNDEF;
            l_return = NCM_STATUS_NO_CONFIG;
        }
    }
    else
    {
        if (config != NULL)
        {
            NCM_LOG_WARN(("Failed to find the opened conf."));
            *config = NCM_CONFIG_UNDEF;
        }
        else
        {
            NCM_LOG_ERROR(("config is NULL."));
        }
        l_return = NCM_STATUS_NO_CONFIG;
    }

    NCM_LOG_FN_EXIT(l_return);
    return l_return;
}

SYSTEM_STATUS ncm_server_network_conf_dns_set_address(
        ncm_server_net_conf_session_t  ** set_get_session,
        struct sockaddr_storage         * dns_address_list,
        uint32_t                        * conf_state_flags,
        const struct sockaddr_storage   * dns_address,
        uint8_t                           dns_index)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_network_conf_dns_set_address");

    NCM_COMMON_ASSERT(set_get_session != NULL);
    NCM_COMMON_ASSERT(dns_address_list != NULL);
    NCM_COMMON_ASSERT(dns_address != NULL);

    if (dns_index >= NCM_SERVER_MAX_DNS_NB)
    {
        NCM_LOG_ERROR(("Invalid DNS index %u >= %u.",
                    dns_index, NCM_SERVER_MAX_DNS_NB));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        l_status = ncm_server_util_check_sockaddr_storage(dns_address, false);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("The DNS address N#%u is invalid.", dns_index+1U));
            l_status = NCM_STATUS_INVALID_PARAMETER;
        }
        else
        {
            if (((*set_get_session) == NULL) ||
                ((*set_get_session)->type != (uint32_t)DNS_SET_SERVER))
            {
                NCM_LOG_ERROR(("Invalid session. Maybe an order message."));
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                if (((*set_get_session)->max_number <= dns_index) ||
                    ((*set_get_session)->data.dns[dns_index].ss_family != 0U))
                {
                    NCM_LOG_ERROR(("This index has already be sent."));
                    l_status = NCM_STATUS_FAILURE;
                }
                else
                {
                    memcpy(&((*set_get_session)->data.dns[dns_index]),
                            dns_address,
                            sizeof(struct sockaddr_storage));
                    if (dns_index == ((*set_get_session)->max_number - 1U))
                    {
                        memcpy(&(dns_address_list[0]),
                                &((*set_get_session)->data.dns[0]),
                                (NCM_SERVER_MAX_DNS_NB * sizeof(struct sockaddr_storage)));
                        ncm_server_net_conf_free_get_set_session((*set_get_session));
                        (*set_get_session) = NULL;
                    }
                }
            }
        }
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        if ((*set_get_session) != NULL)
        {
            ncm_server_net_conf_free_get_set_session((*set_get_session));
            (*set_get_session) = NULL;
        }
        NCM_COMMON_BITFIELD_UNSET_BIT( (*conf_state_flags) , NCM_SERVER_DNS_STATIC );
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_network_conf_dns_set_nb_addresses(
        ncm_server_net_conf_session_t  ** set_get_session,
        struct sockaddr_storage         * dns_address_list,
        uint32_t                        * conf_state_flags,
        uint8_t                           nb_dns)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_network_conf_dns_set_nb_addresses");

    NCM_COMMON_ASSERT(set_get_session != NULL);
    NCM_COMMON_ASSERT(dns_address_list != NULL);
    NCM_COMMON_ASSERT(conf_state_flags != NULL);

    if (nb_dns == 0U)
    {
        /* Erase DNS @ if 0 DNS is set */
        memset(dns_address_list,
                0,
                (NCM_SERVER_MAX_DNS_NB * sizeof(struct sockaddr_storage)));
        NCM_COMMON_BITFIELD_UNSET_BIT( (*conf_state_flags) , NCM_SERVER_DNS_STATIC );
    }
    else
    {
        if ((*set_get_session) != NULL)
        {
            ncm_server_net_conf_free_get_set_session(*set_get_session);
            (*set_get_session) = NULL;
        }
        (*set_get_session) = NCM_SERVER_ALLOC(sizeof(*(*set_get_session)));
        if ((*set_get_session) == NULL)
        {
            NCM_LOG_ERROR(("Failed to alloc memory for keeping DNS to set."));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Allocated Set/Get session (sizeof(ncm_server_net_conf_session_t)=%u) at address %#x.",
                sizeof(ncm_server_net_conf_session_t),
                (*set_get_session)));
#endif
            memset((*set_get_session),
                    0,
                    sizeof(*(*set_get_session)));
            (*set_get_session)->type = (uint32_t)DNS_SET_SERVER;
            (*set_get_session)->max_number = nb_dns;
            NCM_COMMON_BITFIELD_SET_BIT( (*conf_state_flags) , NCM_SERVER_DNS_STATIC );
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_network_conf_dns_get_address(
        const struct sockaddr_storage   * dns_address_list,
        struct sockaddr_storage         * dns_address,
        uint8_t                           dns_index)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_network_conf_dns_get_address");

    NCM_COMMON_ASSERT(dns_address_list != NULL);
    NCM_COMMON_ASSERT(dns_address != NULL);

    if (dns_index >= NCM_SERVER_MAX_DNS_NB)
    {
        NCM_LOG_ERROR(("Invalid DNS index %u >= %u.",
                    dns_index, NCM_SERVER_MAX_DNS_NB));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        memcpy(dns_address,
                &(dns_address_list[dns_index]),
                sizeof(struct sockaddr_storage));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_network_conf_dns_get_nb_addresses(
        const struct sockaddr_storage *dns_address_list,
        uint8_t * nb_dns)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint8_t l_i = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_network_conf_dns_get_nb_addresses");

    NCM_COMMON_ASSERT(dns_address_list != NULL);
    NCM_COMMON_ASSERT(nb_dns != NULL);

    for (l_i = 0U;
         l_i < NCM_SERVER_MAX_DNS_NB;
         l_i++)
    {
        if (dns_address_list[l_i].ss_family == 0U)
        {
            break;
        }
    }
    *nb_dns = l_i;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_network_conf_ppp_open(
        ncm_server_network_conf         * conf,
        const ncm_server_network_conf   * current_conf,
        const ncm_ipc_msg_ppp_open_t    * ppp_data)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_network_conf_ppp_open");

    l_status = ncm_server_ppp_is_registered();
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        if ((ppp_data == NULL) ||
            (current_conf == NULL))
        {
            NCM_LOG_ERROR(("current_conf or parameters are NULL."));
            l_status = NCM_STATUS_INVALID_PARAMETER;
        }
        else
        {
            if (conf->PPP_options != NULL)
            {
                NCM_LOG_ERROR(("This client has already defined some PPP options."));
                l_status = NCM_STATUS_ALREADY_DEFINED;
            }

            if (SYSTEM_STATUS_IS_OK(l_status))
            {
                ncm_server_ppp_conf_t *l_ppp_conf;

                ncm_server_ppp_mutex_lock();

                l_ppp_conf = ncm_server_ppp_get_conf(false);

                if (l_ppp_conf != NULL)
                {
                    if (strlen(l_ppp_conf->interface) != 0U)
                    {
                        NCM_LOG_ERROR(("PPP is already defined: \"%s\".",
                                      l_ppp_conf->interface));
                        l_status = NCM_STATUS_ALREADY_DEFINED;
                    }
                }
                ncm_server_ppp_mutex_unlock();
            }

            if (SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_INFO(("ppp_data->ip_conf.IPCPOptions : %#x ",ppp_data->ip_conf.IPCPOptions));
                /* Don't need to check the DNS conf_state_flags as NCM (since WP405-2) know how to manage many DNS sources. */
                if (NCM_COMMON_BITFIELD_HAS_BIT_SET(ppp_data->ip_conf.IPCPOptions, NCM_PPP_IPCP_DNS_SERVERS))
                {
                    NCM_COMMON_BITFIELD_SET_BIT(conf->StateFlags, NCM_SERVER_DNS_PPP);
                }
                /* Check if the default route is already set */
                if (NCM_COMMON_BITFIELD_HAS_BIT_SET(ppp_data->ip_conf.IPCPOptions, NCM_PPP_IPCP_DEFAULT_ROUTE))
                {
                    NCM_LOG_INFO(("conf->StateFlags : %#x , current_conf->StateFlags: %#x", conf->StateFlags, current_conf->StateFlags));

                    if ( !NCM_COMMON_BITFIELD_HAS_BIT_SET(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_PPP) &&
                          NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK) )
                    {
                        NCM_LOG_ERROR(("The default route has already "
                                    "been set statically or by DHCP."));
                        l_status = NCM_STATUS_ALREADY_DEFINED;
                    }
                    else
                    {
                        NCM_COMMON_BITFIELD_SET_BIT(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_PPP);
                    }
                }
            }
            if (SYSTEM_STATUS_IS_OK(l_status))
            {
                l_status = ncm_server_config_copy_ppp_options(
                                    &(conf->PPP_options),
                                    &(ppp_data->tty_conf),
                                    &(ppp_data->chat_conf),
                                    &(ppp_data->user_conf),
                                    ppp_data->nb_phone_nb,
                                    ppp_data->phone_nb,
                                    ppp_data->is_prefix_used,
                                    &(ppp_data->conf),
                                    &(ppp_data->ip_conf),
                                    &(ppp_data->app_conf),
                                    ppp_data->min_br,
                                    ppp_data->max_br,
                                    ppp_data->timeout);

                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("ncm_server_util_alloc_and_copy_ppp_options failed."));

                    ncm_server_ppp_free_options(&(conf->PPP_options));
                }
            }

            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_COMMON_BITFIELD_UNSET_BIT(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_PPP);
                NCM_COMMON_BITFIELD_UNSET_BIT(conf->StateFlags, NCM_SERVER_DNS_PPP);
            }
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_config_copy_ppp_options (
                              ncm_server_ppp_opt_t             ** ppp_options,
                              const ncm_ipc_tty_conf_t          * tty_conf,
                              const ncm_ipc_chat_conf_t         * chat_conf,
                              const ncm_ipc_user_conf_t         * user_conf,
                              uint32_t                            nb_phone_nb,
                              const ncm_phone_nb_t              * phone_nb,
                              bool                                is_prefix_used,
                              const NCM_PPP_PPPConfiguration_t  * ppp_conf,
                              const NCM_PPP_IPConfiguration_t   * ip_conf,
                              const NCM_PPP_AppConfiguration_t  * app_conf,
                              NCM_PPP_Baudrate_t                  min_baudrate,
                              NCM_PPP_Baudrate_t                  max_baudrate,
                              uint32_t                            timeout)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_ppp_opt_t        * l_ppp_options = NULL;
    NCM_PPP_TTYConfiguration_t  * l_ppp_tty_conf = NULL;
    NCM_PPP_ChatConfiguration_t * l_ppp_chat_conf = NULL;
    ncm_server_ppp_user_conf_t  * l_ppp_user_conf = NULL;
    NCM_PPP_PhoneNumbers_t      * l_ppp_phone_nbs = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_config_copy_PPP_options");

    l_ppp_options = NCM_SERVER_ALLOC(sizeof(*l_ppp_options));
    if (l_ppp_options == NULL)
    {
        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        memset(l_ppp_options, 0, sizeof(*l_ppp_options));
        if (tty_conf != NULL )
        {
            bool l_len_is_not_null = (strlen(tty_conf->name) != 0U);

            if ((tty_conf->stop_bits != NCM_PPP_STOP_BITS_UNDEF) ||
                (tty_conf->parity != NCM_PPP_PARITY_UNDEF) ||
                (tty_conf->data_bits != NCM_PPP_DATA_BITS_UNDEF) ||
                (tty_conf->flow_ctrl != NCM_PPP_FLOW_CONTROL_UNDEF) ||
                (tty_conf->xon != '\0') ||
                (tty_conf->xoff != '\0') ||
                (tty_conf->modem_line != NCM_PPP_TTY_PERIPHERAL_UNDEF) ||
                l_len_is_not_null)
            {
                l_ppp_tty_conf =
                    NCM_SERVER_ALLOC(sizeof(*l_ppp_tty_conf));
                if (l_ppp_tty_conf == NULL)
                {
                    NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                    l_status = NCM_STATUS_FAILURE;
                    goto end;
                }
                else
                {
                    l_ppp_options->tty_conf = l_ppp_tty_conf;

                    /* Copy the parameters one by one, as the structures are not the same size. */
                    l_ppp_tty_conf->StopBits = tty_conf->stop_bits;
                    l_ppp_tty_conf->Parity = tty_conf->parity;
                    l_ppp_tty_conf->DataBits = tty_conf->data_bits;
                    l_ppp_tty_conf->FlowControl = tty_conf->flow_ctrl;
                    l_ppp_tty_conf->XOn = tty_conf->xon;
                    l_ppp_tty_conf->XOff = tty_conf->xoff;
                    l_ppp_tty_conf->ModemLine = tty_conf->modem_line;

                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_tty_conf->Name),
                                                                       &(tty_conf->name[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate PPP TTY Name parameter."));
                        goto end;
                    }
                }
            }
        }
        if (chat_conf != NULL)
        {
            bool l_len_is_not_null = (strlen(chat_conf->chat_seq) != 0U);

            if ((chat_conf->is_file_path != 0) ||
                l_len_is_not_null)
            {
                l_ppp_chat_conf =
                    NCM_SERVER_ALLOC(sizeof(*l_ppp_chat_conf));
                if (l_ppp_chat_conf == NULL)
                {
                    NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                    l_status = NCM_STATUS_FAILURE;
                    goto end;
                }
                else
                {
                    l_ppp_options->chat_conf = l_ppp_chat_conf;

                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_chat_conf->ChatSequence),
                                                                       &(chat_conf->chat_seq[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                        goto end;
                    }

                    l_ppp_chat_conf->IsFilePath = chat_conf->is_file_path;
                }
            }
        }
        if (user_conf != NULL)
        {
            bool l_user_len_is_not_null = (strlen(user_conf->user) != 0U);
            bool l_chap_sec_len_is_not_null = (strlen(user_conf->chap_sec) != 0U);
            bool l_aus_domain_len_is_not_null = (strlen(user_conf->aus_domain) != 0U);
            bool l_pap_sec_len_is_not_null = (strlen(user_conf->pap_sec) != 0U);

            if ((user_conf->is_file_path != 0) ||
                l_user_len_is_not_null ||
                l_chap_sec_len_is_not_null ||
                l_aus_domain_len_is_not_null ||
                l_pap_sec_len_is_not_null)
            {
                l_ppp_user_conf =
                    NCM_SERVER_ALLOC(sizeof(*l_ppp_user_conf));
                if (l_ppp_user_conf == NULL)
                {
                    NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                    l_status = NCM_STATUS_FAILURE;
                    goto end;
                }
                else
                {
                    l_ppp_options->user_conf = l_ppp_user_conf;

                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_user_conf->UserName),
                                                                       &(user_conf->user[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                        goto end;
                    }

                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_user_conf->ChapSecrets),
                                                                       &(user_conf->chap_sec[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                        goto end;
                    }

                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_user_conf->AusDomain),
                                                                       &(user_conf->aus_domain[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                        goto end;
                    }

                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_user_conf->PapSecrets),
                                                                       &(user_conf->pap_sec[0]));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                        goto end;
                    }

                    l_ppp_user_conf->IsFilePath = user_conf->is_file_path;
                }
            }
        }

        if (ppp_conf != NULL)
        {
            l_ppp_options->ppp_conf =
                NCM_SERVER_ALLOC(sizeof(*(l_ppp_options->ppp_conf)));

            if ( l_ppp_options->ppp_conf == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                l_status = NCM_STATUS_FAILURE;
                goto end;
            }
            else
            {
                memcpy (l_ppp_options->ppp_conf, ppp_conf, sizeof (*ppp_conf));
            }
        }

        if (ip_conf != NULL)
        {
            l_ppp_options->ip_conf =
                NCM_SERVER_ALLOC(sizeof(*(l_ppp_options->ip_conf)));

            if ( l_ppp_options->ip_conf == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                l_status = NCM_STATUS_FAILURE;
                goto end;
            }
            else
            {
                memcpy (l_ppp_options->ip_conf, ip_conf, sizeof (*ip_conf));
            }
        }

        if (app_conf != NULL)
        {
            l_ppp_options->app_conf =
                NCM_SERVER_ALLOC(sizeof(*(l_ppp_options->app_conf)));

            if ( l_ppp_options->app_conf == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
                l_status = NCM_STATUS_FAILURE;
                goto end;
            }
            else
            {
                memcpy (l_ppp_options->app_conf, app_conf, sizeof (*app_conf));
            }
        }

        l_ppp_options->is_prefix_used = is_prefix_used;
        l_ppp_options->min_baudrate = min_baudrate;
        l_ppp_options->max_baudrate = max_baudrate;
        l_ppp_options->timeout = timeout;

        l_ppp_phone_nbs =
            NCM_SERVER_ALLOC(sizeof(*l_ppp_phone_nbs));

        if (l_ppp_phone_nbs == NULL)
        {
            NCM_LOG_ERROR(("Failed to allocate ppp_open parameters."));
            l_status = NCM_STATUS_FAILURE;
            goto end;
        }
        else
        {
            l_ppp_phone_nbs->NbPhoneNumbers = nb_phone_nb;
            l_ppp_phone_nbs->PhoneNumber =
                NCM_SERVER_ALLOC(nb_phone_nb * sizeof(char *));

            if (l_ppp_phone_nbs->PhoneNumber == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate phone numbers container."));
                l_ppp_phone_nbs->NbPhoneNumbers = 0U;
                l_status = NCM_STATUS_FAILURE;
                /* Don't go to end because l_ppp_phone_nbs needs to be referentiated. */
            }
            else
            {
                uint32_t l_i = 0U;
                for (l_i = 0U; l_i < nb_phone_nb; l_i++)
                {
                    l_status = ncm_server_util_alloc_and_copy_string ( &(l_ppp_phone_nbs->PhoneNumber[l_i]),
                                                                       phone_nb[l_i]);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate phone number."));
                        l_ppp_phone_nbs->NbPhoneNumbers = l_i;

                        l_i = nb_phone_nb; /* Exit loop*/
                    }
                }
            }
            /* It is compulsory to assign this pointer to make possible the free of the memory later. */
            l_ppp_options->phone_numbers = l_ppp_phone_nbs;
        }
    }

end:
    *ppp_options = l_ppp_options;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_network_conf_ppp_close(
        ncm_server_network_conf         * conf,
        const NCM_IF_Name_t               interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    size_t l_size = strlen(interface);

    NCM_LOG_FN_ENTRY("ncm_server_network_conf_ppp_close");

    if (l_size > (size_t)IF_NAMESIZE)
    {
        NCM_LOG_ERROR(("The length of the interface name (%u) is "
                       "greater than the max value (%u).",
                       l_size, IF_NAMESIZE));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        l_status = ncm_server_ppp_is_registered();
    }
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        l_status = ncm_config_ppp_close(interface);
    }
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        if (conf->PPP_options != NULL)
        {
            ncm_server_ppp_free_options(&(conf->PPP_options));

            NCM_LOG_INFO(("PPP options freed."));
        }
        else
        {
            NCM_LOG_ERROR(("There is not PPP opened on interface \"%s\"",interface));
            l_status = NCM_STATUS_NO_INTERFACE;
        }

        NCM_COMMON_BITFIELD_UNSET_BIT(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_PPP);
        NCM_COMMON_BITFIELD_UNSET_BIT(conf->StateFlags, NCM_SERVER_DNS_PPP);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_network_conf_ppp_get_options(
        uint32_t            conf_state_flags,
        NCM_IF_Name_t       interface,
        uint32_t            * mtu,
        uint32_t            * mru,
        NCM_AddressString_t local_address,
        NCM_AddressString_t peer_address,
        NCM_AddressString_t gateway,
        NCM_AddressString_t primary_dns,
        NCM_AddressString_t secondary_dns)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_network_conf_ppp_get_options");

    l_status = ncm_server_ppp_is_registered();
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        if ((mtu == NULL) ||
            (mru == NULL))
        {
            NCM_LOG_ERROR(("mtu (%#lx) or mru (%#lx) is NULL.",
                        mtu, mru));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            ncm_server_ppp_conf_t *l_ppp_conf;

            ncm_server_ppp_mutex_lock();

            l_ppp_conf = ncm_server_ppp_get_conf(false);

            if (l_ppp_conf == NULL)
            {
                NCM_LOG_INFO(("No PPP tunnel is opened."));
                l_status = NCM_STATUS_NO_INTERFACE;
            }
            else if (l_ppp_conf->is_applied == false)
            {
                NCM_LOG_INFO(("The PPP tunnel is not yet opened."));
                l_status = NCM_STATUS_NO_INTERFACE;
            }
            else if (strlen(l_ppp_conf->interface) == 0U)
            {
                NCM_LOG_INFO(("The PPP tunnel is not yet opened."));
                l_status = NCM_STATUS_NO_INTERFACE;
            }
            else if (!SYSTEM_STATUS_IS_OK(l_ppp_conf->result))
            {
                NCM_LOG_INFO(("Opening the PPP tunnel on \"%s\" has failed (%#lx).",
                            l_ppp_conf->interface, l_ppp_conf->result));
                l_status = NCM_STATUS_NO_INTERFACE;
            }
            else
            {
                l_status = ncm_server_ppp_get_options(
                        l_ppp_conf->interface,
                        mtu,
                        mru,
                        local_address,
                        peer_address,
                        gateway,
                        primary_dns,
                        secondary_dns);
                if (SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_INFO(("The PPP options have been retreived successfully."));
                    strncpy(interface,
                            l_ppp_conf->interface,
                            sizeof(NCM_IF_Name_t));
                }
                else
                {
                    NCM_LOG_ERROR(("Failed to get the PPP options "
                                "on the interface \"%s\".",
                                l_ppp_conf->interface));
                }
            }
            ncm_server_ppp_mutex_unlock();
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_config_ppp_close(
        const NCM_IF_Name_t   interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_ppp_conf_t *l_ppp_conf = NULL;

    DIAG_DECLARE_FUNCTION("ncm_config_ppp_close");

    if (strlen(interface) != 0U)
    {
        ncm_server_ppp_mutex_lock();

        l_ppp_conf = ncm_server_ppp_get_conf(false);

        if (l_ppp_conf == NULL)
        {
            NCM_LOG_INFO(("No PPP tunnel is opened."));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            if (strncmp(l_ppp_conf->interface,
                        interface,
                        sizeof(l_ppp_conf->interface))!=0)
            {
                NCM_LOG_ERROR(("The opened PPP tunnel has not the same interface name: %s (!= %s).",
                               l_ppp_conf->interface, interface));
                l_status = NCM_STATUS_NO_INTERFACE;
            }
            else
            {
                NCM_LOG_INFO(("Close PPP on interface %s.",
                              interface));
            }
        }
        ncm_server_ppp_mutex_unlock();
    }
    else
    {
        NCM_LOG_INFO(("Remove PPP parameters."));
    }
    return l_status;
}

