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

#include <arpa/inet.h>
#include <string.h>
#include <errno.h>

//#include "diagctl_svr.h"
#include <systemutil_thread.h>

#include <ncm.h>
#include <ncm_dhcp_protocol.h>

#include <ncm_server_util.h>
#include <ncm_server_dhcp.h>
#include <ncm_server_main.h>
#include <ncm_server_address.h>
#include <ncm_server_ip.h>
#include <ncm_server_route.h>
#include <ncm_server_dns.h>

/*#define WP1532*/

/* Identifiers of the DHCP state machine of NCM */
#define NCM_DHCP_IS_STOPPED       0x00000001U   /* DHCP is stopped when the lease is not valid or because of a DHCP error. */
#define NCM_DHCP_IS_BINDING       0x00000002U   /* DHCP is negotiating the address and NCM is waiting for the CB. */
#define NCM_DHCP_IS_BOUND         0x00000004U   /* DHCP has successfully retrieved the dynamic address. */
#define NCM_DHCP_IS_WITHOUT_CABLE 0x00000008U   /* The STB has no cable but the negotiated lease is still valable */

#define NCM_DHCP_MAX_IF_ADDRESSES   10U

#ifndef DHCPOPT_DHCP_CLIENT_IDENTIFIER
#define DHCPOPT_DHCP_CLIENT_IDENTIFIER 61U
#endif /* !DHCPOPT_DHCP_CLIENT_IDENTIFIER */

#define NCM_DHCP_ADD_REQUEST_OPTIONS( condition , index , dhcp_options_table, option ) \
    if ( condition ) \
    { \
        if (NCM_SERVER_MAX_DHCPOPTION > index) \
        { \
            dhcp_options_table[index] = (uint8_t)option; \
            index++; \
        } \
        else \
        { \
            NCM_LOG_ERROR(("The DHCP options (%u) cannot be added to the list: Too many options (%u > %u).", \
                        option, index, NCM_SERVER_MAX_DHCPOPTION )); \
        } \
    }

#define NCM_DHCP_ADD_SEND_OPTIONS( condition , index , option_table , opt_code , value ) \
    if (condition) \
    { \
        if (NCM_SERVER_MAX_SENT_DHCPOPTION > index) \
        { \
            option_table[index].optionCode = opt_code; \
            option_table[index].optionValueLength = strlen(value); \
            option_table[index].optionValue = (uint8_t *)value; \
            index++; \
        } \
        else \
        { \
            NCM_LOG_ERROR(("Cannot add the DHCP option (%u) to sent to the list: Too many options (%u > %u).", \
                            opt_code, index, NCM_SERVER_MAX_SENT_DHCPOPTION)); \
        } \
    }

typedef struct ncm_server_dhcp_conf_st {
    struct ncm_server_dhcp_conf_st  * next;
    struct ncm_server_dhcp_conf_st  * previous;
    NCM_IF_Name_t                     interface_name;
#ifndef WP1532
    NCM_IF_HWAddress_t                interface_hw_address;
#endif
    NCM_DHCPFlags_t                   options;
    uint32_t                          status;
    bool                              is_v6;
    bool                              is_stateless;
} ncm_server_dhcp_conf_t;

static SYSTEMUTIL_THR_Mutex_t     s_ncm_dhcp_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

static ncm_server_dhcp_conf_t   * s_net_dhcp_conf = NULL;

static NCM_DHCP_Registration_t  * s_dhcp_reg = NULL;
bool s_ncm_dhcp_is_init = false;


static ncm_server_dhcp_default_conf_t s_ncm_server_dhcp_default_conf = { false, "", false, "", false,
                                                                            0U, {
                                                                                    { 0U, 0U, ""},
                                                                                    { 0U, 0U, ""},
                                                                                    { 0U, 0U, ""},
                                                                            }
                                                                        };

static SYSTEM_STATUS ncm_server_dhcp_remove_and_free(
        ncm_server_dhcp_conf_t * dhcp_conf);

static ncm_server_dhcp_conf_t *ncm_server_dhcp_get_conf(
        const NCM_IF_Name_t interface_name,
        bool create_if_missing,
        bool is_v6);

static SYSTEM_STATUS ncm_server_dhcp_apply_lease(
        const NCM_IF_Name_t         interface_name,
        uint32_t                    dhcp_changes,
        NCM_DHCPFlags_t             dhcp_options,
        bool                        is_v6);

static SYSTEM_STATUS ncm_server_dhcp_apply_release(
        const NCM_IF_Name_t         interface_name,
        bool                        is_v6,
        NCM_DHCPFlags_t             dhcp_options);


#ifdef WP1532
/*! @brief  Get the interface config to be provided to DHCP. */
static SYSTEM_STATUS ncm_server_dhcp_get_interface_config(
        DHCP_InterfaceConfig_t    * dhcp_if_config,
        const NCM_IF_Name_t         interface_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_HWAddress_t l_hwAddress;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_get_interface_config");

    memset(dhcp_if_config,0, sizeof(DHCP_InterfaceConfig_t));

    /* Fill the interface name */
    strncpy(&dhcp_if_config->interfaceName[0], interface_name, IF_NAMESIZE);

    /* Fill the Ethernet address */
    l_status = ncm_server_interface_get_hardware_address(
            *ncm_server_main_get_interface_status_list(),
            interface_name,
            &l_hwAddress);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get hardware address of interface \"%s\": %#x",
                interface_name,
                l_status));
        goto Error;
    }
    memcpy(dhcp_if_config->hardwareAddress, &l_hwAddress.address.ethernet, DHCP_IFHWADDRLEN);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#else
/*! @brief  Get the interface config to be provided to DHCP. */
static SYSTEM_STATUS ncm_server_dhcp_get_interface_config(
        DHCP_InterfaceConfig_t   * dhcp_if_config,
        const NCM_IF_Name_t interface_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_get_interface_config");

    memset(dhcp_if_config,0, sizeof(DHCP_InterfaceConfig_t));

    l_interface = ncm_server_main_find_interface_status_by_name(interface_name);
    if (NULL == l_interface)
    {
        NCM_LOG_ERROR(("Failed to find the DHCP configuration of the interface \"%s\".", interface_name));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    /* Fill the interface name */
    strncpy(&dhcp_if_config->interfaceName[0], l_interface->Name, IF_NAMESIZE);

    /* Fill the Ethernet address */
    memcpy(dhcp_if_config->hardwareAddress, &l_interface->HWAddress.address.ethernet, DHCP_IFHWADDRLEN);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_dhcp_register(
        NCM_DHCP_Registration_t *registration)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_register");

    if (s_dhcp_reg != NULL)
    {
        NCM_LOG_ERROR(("DHCP protocol is already registered."));
        l_status = NCM_STATUS_ALREADY_DEFINED;
    }
    else
    {
        s_dhcp_reg = registration;
        NCM_LOG_INFO(("DHCP protocol is now registered."));
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dhcp_is_registered(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_is_registered");

    /*
     * We don't need to use NCM_SERVER_DHCP_REGISTRATION_IS_VALID(s_dhcp_reg)
     * as it has been done during the registration.
     * So, if the pointer is not NULL, it is also considered as valid.
     */
    if (s_dhcp_reg != NULL)
    {
        NCM_LOG_INFO(("DHCP protocol is registered."));
        /* l_status = NCM_STATUS_OK; */
    }
    else
    {
        NCM_LOG_ERROR(("DHCP protocol is not registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dhcp_init(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_init");

    if (s_dhcp_reg != NULL)
    {
        if (s_ncm_dhcp_is_init == false)
        {
            l_status = s_dhcp_reg->init();
        }
        if (SYSTEM_STATUS_IS_OK(l_status))
        {
#if 0   /* s_ncm_dhcp_mutex shall always be initialized. */
            if (pthread_mutex_init(
                        &s_ncm_dhcp_mutex,
                        NULL) != 0)
            {
#ifndef DIAG_RELEASE
                char *l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
                if (l_err_msg == NULL)
                {
                    NCM_LOG_ERROR(("Failed to initialize the DHCP mutex: %#x.",
                                errno));
                    NCM_LOG_ERROR(("Failed to allocate the error message string."));
                }
                else
                {
                    memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                    (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                    NCM_LOG_ERROR(("Failed to initialize the DHCP mutex : %s (%#x).",
                                l_err_msg, errno));
                    NCM_SERVER_FREE(l_err_msg);
                }
#endif /* DIAG_RELEASE */
                (void)s_dhcp_reg->term();
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
#endif
                NCM_LOG_INFO(("DHCP has been successfully initialised."));
                s_ncm_dhcp_is_init = true;
                l_status = NCM_STATUS_OK;
#if 0   /* s_ncm_dhcp_mutex shall always be initialized. */
            }
#endif
        }
        else
        {
            NCM_LOG_ERROR(("Failed to initialise DHCP: %#x",
                        l_status));
            l_status = NCM_STATUS_FAILURE;
        }
    }
    else
    {
        NCM_LOG_ERROR(("DHCP protocol is not yet registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dhcp_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_term");

    if (s_dhcp_reg != NULL)
    {
        if (s_ncm_dhcp_is_init == true)
        {
            l_status = s_dhcp_reg->term();
        }
        if (SYSTEM_STATUS_IS_OK(l_status))
        {
#if 0   /* s_ncm_dhcp_mutex shall always be initialized. */
            if (pthread_mutex_destroy(
                        &s_ncm_dhcp_mutex) != 0)
            {
#ifndef DIAG_RELEASE
                char *l_err_msg = NULL;
                l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
                if (l_err_msg == NULL)
                {
                    NCM_LOG_ERROR(("Failed to destroy the DHCP mutex: "
                                "errno=%#x.", errno));
                    NCM_LOG_ERROR(("Failed to allocate the error message string."));
                }
                else
                {
                    memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                    (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                    NCM_LOG_ERROR(("Failed to destroy the DHCP mutex: "
                                "errno=%#x. msg: %s.", errno, l_err_msg));
                    NCM_SERVER_FREE(l_err_msg);
                }
#endif /* DIAG_RELEASE */
                (void)s_dhcp_reg->init();
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
#endif
                NCM_LOG_INFO(("DHCP has been successfully terminate."));
                s_ncm_dhcp_is_init = false;
                l_status = NCM_STATUS_OK;
#if 0   /* s_ncm_dhcp_mutex shall always be initialized. */
            }
#endif
        }
        else
        {
            NCM_LOG_ERROR(("Failed to terminate DHCP: %#x",
                        l_status));
            l_status = NCM_STATUS_FAILURE;
        }
    }
    else
    {
        NCM_LOG_ERROR(("DHCP protocol is not yet registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_dhcp_fill_requested_options(
        uint8_t   * dhcp_options,
        uint32_t  * nb_dhcp_options,
        const ncm_server_dhcp_conf_t * dhcp_conf)
{
    uint32_t l_i = 0U;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_dhcp_fill_requested_options");
    NCM_COMMON_ASSERT( NULL != dhcp_options );
    NCM_COMMON_ASSERT( NULL != nb_dhcp_options );
    NCM_COMMON_ASSERT( NULL != dhcp_conf );

    if (!dhcp_conf->is_v6)
    {
        /* Always require the subnet mask option */
        NCM_DHCP_ADD_REQUEST_OPTIONS( true ,
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT_SUBNET_MASK );
        /* On demand from the NCM API, require the DNS and gateway options */
        NCM_DHCP_ADD_REQUEST_OPTIONS( NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_conf->options, NCM_DHCP_GATEWAY),
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT_ROUTER );
        NCM_DHCP_ADD_REQUEST_OPTIONS( NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_conf->options, NCM_DHCP_DNS),
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT_DOMAIN_NAME_SERVER );
        /* Then, according to the NCM config file ncm.cfg, require the vendor encapsulated option */
        NCM_DHCP_ADD_REQUEST_OPTIONS( s_ncm_server_dhcp_default_conf.dhcp_required_encapsulated_vendor_id ,
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT_VENDOR_ENCAPSULATED_OPTIONS );
    }
    else
    {
        NCM_DHCP_ADD_REQUEST_OPTIONS( !dhcp_conf->is_stateless ,
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT6_IAADDR );
        NCM_DHCP_ADD_REQUEST_OPTIONS( NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_conf->options, NCM_DHCP_DNS),
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT6_NAME_SERVERS );
    }

    *nb_dhcp_options = l_i;
}

static void ncm_server_dhcp_fill_required_options(
        uint8_t   * dhcp_options,
        uint32_t  * nb_dhcp_options,
        const ncm_server_dhcp_conf_t * dhcp_conf)
{
    uint32_t l_i = 0U, l_ifilter = 0U;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_dhcp_fill_required_options");
    NCM_COMMON_ASSERT( NULL != dhcp_options );
    NCM_COMMON_ASSERT( NULL != nb_dhcp_options );
    NCM_COMMON_ASSERT( NULL != dhcp_conf );

    if (!dhcp_conf->is_v6)
    {
        /* Always require the subnet mask option */
        NCM_DHCP_ADD_REQUEST_OPTIONS( true ,
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT_SUBNET_MASK );
        /* On demand from the NCM API, require the DNS and gateway options */
        NCM_DHCP_ADD_REQUEST_OPTIONS( ((dhcp_conf->options & NCM_DHCP_GATEWAY) == NCM_DHCP_GATEWAY) ,
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT_ROUTER );
        NCM_DHCP_ADD_REQUEST_OPTIONS( ((dhcp_conf->options & NCM_DHCP_DNS) == NCM_DHCP_DNS) ,
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT_DOMAIN_NAME_SERVER );
    }
    else
    {
        NCM_DHCP_ADD_REQUEST_OPTIONS( !dhcp_conf->is_stateless ,
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT6_IAADDR );
        NCM_DHCP_ADD_REQUEST_OPTIONS( ((dhcp_conf->options & NCM_DHCP_DNS) == NCM_DHCP_DNS) ,
                                      l_i ,
                                      dhcp_options ,
                                      DHCPOPT6_NAME_SERVERS );
    }
    for (l_ifilter = 0U; l_ifilter < s_ncm_server_dhcp_default_conf.nb_filtered_options; l_ifilter++)
    {
        NCM_LOG_INFO(("Required the option code %u on DHCPv%u on \"%s\".",
                                    s_ncm_server_dhcp_default_conf.filtered_options[l_ifilter].opt_value,
                                    (dhcp_conf->is_v6?6:4),
                                    dhcp_conf->interface_name));

        NCM_DHCP_ADD_REQUEST_OPTIONS( true,
                                    l_i,
                                    dhcp_options,
                                    (DHCP_OptionCodes_e)s_ncm_server_dhcp_default_conf.filtered_options[l_ifilter].opt_code);
    }

    *nb_dhcp_options = l_i;
}



/*!
 * @brief create and format a set of options for the dhcp start API function
 *
 *
 * @param[out] dhcp_sent_option      resulting formated option
 * @param[out] nb_dhcp_sent_option   number of option filled
 * @param[in]  dhcp_conf             values used to create option
 * @param[in]  dhcp_client_values    pointer to allocated buffer to put
 *                                   the value of option client identifier
 *                                   the buffer must be allocated and of
 *                                   size NCM_SERVER_DHCP_MAX_LENGTH
 *
 * @retval NONE
 *
 */

static void ncm_server_dhcp_fill_sent_options(
        DHCP_ClientOptions_t         * dhcp_sent_options,
        uint32_t                     * nb_dhcp_sent_options,
        const ncm_server_dhcp_conf_t * dhcp_conf,
        char                         * dhcp_client_values)
{
    uint32_t l_nb_sent_options = 0U;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_dhcp_fill_sent_options");
    NCM_COMMON_ASSERT( NULL != dhcp_sent_options );
    NCM_COMMON_ASSERT( NULL != nb_dhcp_sent_options );
    NCM_COMMON_ASSERT( NULL != dhcp_conf );

    if (!dhcp_conf->is_v6)
    {
        memset(dhcp_sent_options, 0, (sizeof(DHCP_ClientOptions_t) * NCM_SERVER_MAX_SENT_DHCPOPTION));
        memset(dhcp_client_values,0,NCM_SERVER_DHCP_MAX_LENGTH);
        if (0U != strlen(s_ncm_server_dhcp_default_conf.dhcp_client_id_value))
        {
            NCM_DHCP_ADD_SEND_OPTIONS( s_ncm_server_dhcp_default_conf.dhcp_send_client_id ,
                                        l_nb_sent_options,
                                        dhcp_sent_options,
                                        DHCPOPT_DHCP_CLIENT_IDENTIFIER,
                                        s_ncm_server_dhcp_default_conf.dhcp_client_id_value);
        }
        else
        {
#ifdef WP1532
            SYSTEM_STATUS l_status = NCM_STATUS_OK;
            NCM_IF_HWAddress_t l_hwAddress;

            /* Compute the value from the hardware address */
            /* Now, we support only the Ethernet type */
            /* if (dhcp_conf->interface_hw_address.addressType == NCM_IF_HW_ADDR_TYPE_ETHERNET) { */
            l_status = ncm_server_interface_get_hardware_address(
                    *ncm_server_main_get_interface_status_list(),
                    dhcp_conf->interface_name,
                    &l_hwAddress);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to get hardware address of interface \"%s\": %#x",
                        dhcp_conf->interface_name,
                        l_status));
            }
            else
            {
                snprintf(dhcp_client_values,
                        NCM_SERVER_DHCP_MAX_LENGTH,
                        "01:%s", ncm_mac_to_string(l_hwAddress.address.ethernet));
            }

            NCM_LOG_INFO(("DHCP client value option: \"%s\".", dhcp_client_values));
#else
            /* Fallback on previous implementation for now. */
            snprintf(dhcp_client_values,
                    NCM_SERVER_DHCP_MAX_LENGTH,
                    "01:%02x:%02x:%02x:%02x:%02x:%02x",
                        dhcp_conf->interface_hw_address.address.ethernet[0],
                        dhcp_conf->interface_hw_address.address.ethernet[1],
                        dhcp_conf->interface_hw_address.address.ethernet[2],
                        dhcp_conf->interface_hw_address.address.ethernet[3],
                        dhcp_conf->interface_hw_address.address.ethernet[4],
                        dhcp_conf->interface_hw_address.address.ethernet[5]);
#endif

            NCM_DHCP_ADD_SEND_OPTIONS( s_ncm_server_dhcp_default_conf.dhcp_send_client_id ,
                                       l_nb_sent_options,
                                       dhcp_sent_options,
                                       DHCPOPT_DHCP_CLIENT_IDENTIFIER,
                                       dhcp_client_values);
        }
        /* Get the value from the ncm.cfg file */
        NCM_DHCP_ADD_SEND_OPTIONS( s_ncm_server_dhcp_default_conf.dhcp_send_vendor_id,
                                    l_nb_sent_options,
                                    dhcp_sent_options,
                                    DHCPOPT_VENDOR_CLASSID,
                                    s_ncm_server_dhcp_default_conf.dhcp_vendor_id_value);
    }
    else
    {
        /* DHCPv6 options not yet implemented. */
        NCM_LOG_WARN(("DHCPv6 SENT OPTIONS NOT YET IMPLEMENTED !"));
    }

    *nb_dhcp_sent_options = l_nb_sent_options;
}


/*
 * @brief Start DHCP using a NCM internal structure.
 *
 * @param[in] dhcp_conf Pointer to a NCM internal structure about DHCP.
 * @param[in] is_v6     Boolean set to true if it is for IPv6
 *
 * @retval #NCM_STATUS_OK       The DHCP is starting.
 * @retval #NCM_STATUS_FAILURE  The DHCP failed to start.
 *
 * @pre The @p dhcp_conf shall not NULL.
 * @pre The field options of the structure pointed by @p dhcp_conf shall be filled.
 * @pre The field interface of the structure pointed by @p dhcp_conf shall be filled.
 * @pre The s_ncm_dhcp_mutex shall have been locked.
 * @pre The dhcp shall have been initialized.
 *
 * @see ncm_server_dhcp_start(), ncm_server_dhcp_restart()
 */
static SYSTEM_STATUS ncm_server_dhcp_start_unprotected(
        ncm_server_dhcp_conf_t * dhcp_conf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint8_t l_requested_dhcp_options[NCM_SERVER_MAX_DHCPOPTION];
    uint8_t l_required_dhcp_options[NCM_SERVER_MAX_DHCPOPTION];
    uint32_t l_nb_requested_dhcp_options = 0U;
    uint32_t l_nb_required_dhcp_options = 0U;
    uint32_t l_ifilter = 0U;
    uint32_t l_nb_sent_options = 0U;
    DHCP_ClientOptions_t l_dhcp_sent_options[NCM_SERVER_MAX_SENT_DHCPOPTION];
    DHCP_InterfaceConfig_t l_dhcp_if_config;
    char l_dhcp_client_values[NCM_SERVER_DHCP_MAX_LENGTH+1];

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_start_unprotected");

    NCM_COMMON_ASSERT( dhcp_conf != NULL );
    NCM_COMMON_ASSERT( s_ncm_dhcp_is_init == true );

    NCM_LOG_INFO(("Starting the DHCPv%d on the interface \"%s\"...",
            (dhcp_conf->is_v6?6:4),
            dhcp_conf->interface_name));

    /* Prepare the DHCP options to request. */
    ncm_server_dhcp_fill_requested_options(
            l_requested_dhcp_options,
            &l_nb_requested_dhcp_options,
            dhcp_conf);

    /* Prepare the DHCP options to request. */
    ncm_server_dhcp_fill_required_options(
            l_required_dhcp_options,
            &l_nb_required_dhcp_options,
            dhcp_conf);

    /* Prepare the DHCP option to send */
    ncm_server_dhcp_fill_sent_options(
            l_dhcp_sent_options,
            &l_nb_sent_options,
            dhcp_conf,
            &l_dhcp_client_values[0]);

    /* Before starting, unset then set the DHCP options filter. */
    l_status = s_dhcp_reg->unsetFilter(
            dhcp_conf->interface_name,
            (dhcp_conf->is_v6 ? AF_INET6 : AF_INET));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Impossible to unset the DHCPv%u option filter on \"%s\". Status: %#x",
                        (dhcp_conf->is_v6?6:4),
                        dhcp_conf->interface_name,
                        l_status));
    }
    for (l_ifilter = 0U; l_ifilter < s_ncm_server_dhcp_default_conf.nb_filtered_options; l_ifilter++)
    {
        NCM_LOG_INFO(("Setting filter on DHCPv%u option code %u on \"%s\".",
                                    (dhcp_conf->is_v6?6:4),
                                    s_ncm_server_dhcp_default_conf.filtered_options[l_ifilter].opt_value,
                                    dhcp_conf->interface_name));

        l_status = s_dhcp_reg->setFilter(dhcp_conf->interface_name,
                (DHCP_OptionCodes_e)s_ncm_server_dhcp_default_conf.filtered_options[l_ifilter].opt_code,
                s_ncm_server_dhcp_default_conf.filtered_options[l_ifilter].opt_value,
                s_ncm_server_dhcp_default_conf.filtered_options[l_ifilter].opt_length,
                (dhcp_conf->is_v6 ? AF_INET6 : AF_INET));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Impossible to set the filter for DHCPv%u option %u on \"%s\". Status: %#x",
                           (dhcp_conf->is_v6?6:4),
                           s_ncm_server_dhcp_default_conf.filtered_options[l_ifilter].opt_value,
                           dhcp_conf->interface_name,
                           l_status));
        }
    }

    /* Get the interface config. */
    l_status = ncm_server_dhcp_get_interface_config(
            &l_dhcp_if_config,
            dhcp_conf->interface_name);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the DHCPv%u config of interface \"%s\": %#x.",
                (dhcp_conf->is_v6?6:4),
                dhcp_conf->interface_name,
                l_status));
        goto Error;
    }

    /* Request for a start of DHCP */
    l_status = s_dhcp_reg->start(
            &l_dhcp_if_config,
            l_nb_requested_dhcp_options,
            ((0U==l_nb_requested_dhcp_options)?NULL:&(l_requested_dhcp_options[0])),
            l_nb_required_dhcp_options,
            ((0U==l_nb_required_dhcp_options)?NULL:&(l_required_dhcp_options[0])),
            NCM_DHCP_CallBack,
            &dhcp_conf->options,
            l_nb_sent_options,
            ((l_nb_sent_options>0U)?&(l_dhcp_sent_options[0]):NULL),
            (dhcp_conf->is_stateless ?DHCP_MODE_STATELESS:DHCP_MODE_STATEFUL),
            (dhcp_conf->is_v6 ? AF_INET6 : AF_INET) );
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("DHCPv%u has failed when starting on the interface \"%s\": %#x",
                        (dhcp_conf->is_v6?6:4), dhcp_conf->interface_name, l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("DHCPv%u has been started on the interface \"%s\".",
                    (dhcp_conf->is_v6?6:4), dhcp_conf->interface_name));

    l_status = NCM_STATUS_OK;   /* Overwrite the DHCP status. */

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_dhcp_conf_set_options(
        ncm_server_dhcp_conf_t    * dhcp_conf,
#ifndef WP1532
        const NCM_IF_HWAddress_t  * interface_hw_address,
#endif
        NCM_DHCPFlags_t             options,
        bool                        is_v6,
        bool                        is_stateless)
{
    dhcp_conf->options = options;
    dhcp_conf->is_v6 = is_v6;
    dhcp_conf->is_stateless = is_stateless;

#ifndef WP1532
    /* Set the Hardware Address (i.e. MAC address). */
    memcpy(&dhcp_conf->interface_hw_address,
            interface_hw_address,
            sizeof(dhcp_conf->interface_hw_address));
#endif
}


SYSTEM_STATUS ncm_server_dhcp_start(
        const NCM_IF_Name_t         interface_name,
        const NCM_IF_HWAddress_t  * interface_hw_address,
        NCM_DHCPFlags_t             dhcp_options,
        bool                        is_v6,
        bool                        is_stateless)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_start");

    if (s_dhcp_reg == NULL)
    {
        NCM_LOG_ERROR(("DHCPv%u protocol is not yet registered.", (is_v6?6:4)));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    else
    {
        ncm_server_dhcp_conf_t * l_dhcp_conf = NULL;

        NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

        l_dhcp_conf = ncm_server_dhcp_get_conf(
                                interface_name,
                                true,
                                is_v6);
        if (l_dhcp_conf == NULL)
        {
            NCM_LOG_ERROR(("Failed to allocate internal DHCPv%u configuration of the interface \"%s\".",
                        (is_v6?6:4), interface_name));
            l_status = NCM_STATUS_NO_EXIST;
        }
        else
        {
            if (l_dhcp_conf->status == NCM_DHCP_IS_STOPPED)
            {
                if (s_ncm_dhcp_is_init == false)
                {
                    l_status = ncm_server_dhcp_init();
                }
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to initialise DHCPv%u on interface \"%s\": %#x.",
                                (is_v6?6:4), interface_name, l_status));
                }
                else
                {
                    /* Set the DHCP options we want. */
                    ncm_server_dhcp_conf_set_options(
                            l_dhcp_conf,
#ifndef WP1532
                            interface_hw_address,
#endif
                            dhcp_options,
                            is_v6,
                            is_stateless);

                    /* Starting the DHCP */
                    l_dhcp_conf->status = NCM_DHCP_IS_BINDING;

                    l_status = ncm_server_dhcp_start_unprotected(l_dhcp_conf);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        l_dhcp_conf->status = NCM_DHCP_IS_STOPPED;
                    }
                }
            }
        }
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dhcp_pause(
        const NCM_IF_Name_t   interface_name,
        bool                  is_v6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_pause");

    if (s_dhcp_reg == NULL)
    {
        NCM_LOG_ERROR(("DHCPv%u protocol is not yet registered.", (is_v6?6:4)));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    else
    {
        ncm_server_dhcp_conf_t * l_dhcp_conf = NULL;

        NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

        l_dhcp_conf = ncm_server_dhcp_get_conf(
                                interface_name,
                                false,
                                is_v6);
        if (l_dhcp_conf == NULL)
        {
            NCM_LOG_ERROR(("There is no DHCPv%u on interface \"%s\".",
                          (is_v6?6:4), interface_name));
            l_status = NCM_STATUS_NO_EXIST;
        }
        else
        {
            NCM_LOG_INFO(("Pausing the DHCPv%u on the interface \"%s\"...",
                        (is_v6?6:4), interface_name));

            if (l_dhcp_conf->status == NCM_DHCP_IS_BINDING)
            {
                DHCP_InterfaceConfig_t l_dhcp_if_config;

                NCM_COMMON_ASSERT(s_ncm_dhcp_is_init == true);

                /* Get the interface config. */
                l_status = ncm_server_dhcp_get_interface_config(
                        &l_dhcp_if_config,
                        interface_name);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to get the DHCPv%u config of interface \"%s\": %#x.",
                            (is_v6?6:4),
                            interface_name,
                            l_status));
                    goto Error;
                }

                l_status = s_dhcp_reg->release(&l_dhcp_if_config, (is_v6 ? AF_INET6:AF_INET));
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to pause the DHCPv%u on \"%s\": %#x",
                            (is_v6?6:4), interface_name, l_status));
                    l_status = NCM_STATUS_FAILURE;
                }
                else
                {
                    NCM_LOG_INFO(("DHCPv%u on \"%s\" has been paused.",
                                (is_v6?6:4), interface_name));
                    l_status = NCM_STATUS_OK;
                }

                l_dhcp_conf->status = NCM_DHCP_IS_STOPPED;
            }
            else if (l_dhcp_conf->status == NCM_DHCP_IS_BOUND)
            {
                l_dhcp_conf->status = NCM_DHCP_IS_WITHOUT_CABLE;
            }
            else if (l_dhcp_conf->status == NCM_DHCP_IS_WITHOUT_CABLE)
            {
                NCM_LOG_WARN(("Cable unplug event was not expected on NCM_DHCP_IS_WITHOUT_CABLE state."));
            }
            else
            {
              /* Nothing to do for other states. */
            }

            /* CQ1156536: consider the default route as not available during the DHCP pause. */
            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_dhcp_conf->options, NCM_DHCP_GATEWAY))
            {
                l_status = ncm_server_event_global_status_notify_default_route_deleted(is_v6);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed unset default route in global status: %#lx.", l_status));
                }
            }
        }

Error:
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dhcp_restart(
        const NCM_IF_Name_t         interface_name,
        bool                        is_v6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_restart");

    if (s_dhcp_reg == NULL)
    {
        NCM_LOG_ERROR(("DHCPv%u protocol is not yet registered.",(is_v6?6:4)));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    else
    {
        ncm_server_dhcp_conf_t * l_dhcp_conf = NULL;

        NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

        l_dhcp_conf = ncm_server_dhcp_get_conf(
                                interface_name,
                                false,
                                is_v6);
        if (l_dhcp_conf == NULL)
        {
            NCM_LOG_INFO(("There is no DHCPv%u on interface \"%s\".",
                          (is_v6?6:4), interface_name));
            l_status = NCM_STATUS_NO_EXIST;
        }
        else
        {
            NCM_LOG_INFO(("Restarting the DHCPv%u on the interface \"%s\"...",
                        (is_v6?6:4), interface_name));
            if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(l_dhcp_conf->status, (NCM_DHCP_IS_BINDING| NCM_DHCP_IS_BOUND)))
            {
                NCM_LOG_WARN(("The layer 2 up event was not expected on NCM_DHCP_IS_BINDING and NCM_DHCP_IS_BOUND states for the DHCPv%u interface \"%s\".",
                            (is_v6?6:4),
                            interface_name));
            }
            if (s_ncm_dhcp_is_init == false)
            {
                l_status = ncm_server_dhcp_init();
            }
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to initialise DHCPv%u for the interface \"%s\": %#x.",
                              (is_v6?6:4),
                              interface_name,
                              l_status));
            }
            else
            {
                l_dhcp_conf->status = NCM_DHCP_IS_BINDING;

                l_status = ncm_server_dhcp_start_unprotected(l_dhcp_conf);
            }

            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                l_dhcp_conf->status = NCM_DHCP_IS_STOPPED;
            }
        }
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*
 * @brief Stop (release) DHCP using a NCM internal structure.
 *
 * @param[in] dhcp_conf Pointer to a NCM internal structure about DHCP.
 *
 * @retval #NCM_STATUS_OK       The DHCP is starting.
 * @retval #NCM_STATUS_FAILURE  The DHCP failed to start.
 *
 * @pre The @p dhcp_conf shall not NULL.
 * @pre The field options of the structure pointed by @p dhcp_conf shall be filled.
 * @pre The field interface of the structure pointed by @p dhcp_conf shall be filled.
 * @pre The s_ncm_dhcp_mutex shall have been locked.
 * @pre The dhcp shall have been initialized.
 *
 * @see ncm_server_dhcp_release(), ncm_server_dhcp_release_all()
 */
static SYSTEM_STATUS ncm_server_dhcp_release_unprotected(
        ncm_server_dhcp_conf_t *dhcp_conf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_ret;
    DHCP_InterfaceConfig_t l_dhcp_if_config;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_release_unprotected");

    NCM_COMMON_ASSERT( dhcp_conf != NULL );

    /* Get the interface config. */
    l_status = ncm_server_dhcp_get_interface_config(
            &l_dhcp_if_config,
            dhcp_conf->interface_name);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the DHCPv%u config of interface \"%s\": %#x.",
                (dhcp_conf->is_v6?6:4), dhcp_conf->interface_name, l_status));
        goto Error;
    }

    /* Release the DHCP */
    l_ret = s_dhcp_reg->release(
            &l_dhcp_if_config,
            (dhcp_conf->is_v6 ? AF_INET6 : AF_INET));
    if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_INFO(("DHCPv%u has been stopped on \"%s\".",
                    (dhcp_conf->is_v6?6:4), dhcp_conf->interface_name));
    }
    else
    {
        NCM_LOG_ERROR(("DHCPv%u has failed when releasing on \"%s\": %#x. Try to release it again...",
                      (dhcp_conf->is_v6?6:4), dhcp_conf->interface_name, l_ret));

        l_ret = s_dhcp_reg->release(&l_dhcp_if_config, (dhcp_conf->is_v6 ? AF_INET6 : AF_INET));
        if (SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_INFO(("DHCPv%u has been stopped on \"%s\".",
                          (dhcp_conf->is_v6?6:4), dhcp_conf->interface_name));
        }
        else
        {
            NCM_LOG_ERROR(("DHCPv%u has failed twice when releasing on \"%s\": %#x.",
                          (dhcp_conf->is_v6?6:4), dhcp_conf->interface_name, l_ret));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
    }
    l_ret = ncm_server_dhcp_apply_release(dhcp_conf->interface_name, dhcp_conf->is_v6, dhcp_conf->options);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to remove the DHCPv%u lease negotiated on \"%s\": %#x.",
                      (dhcp_conf->is_v6?6:4), dhcp_conf->interface_name, l_ret));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dhcp_release(
        const NCM_IF_Name_t interface_name,
        bool is_v6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_release");

    if (s_dhcp_reg == NULL)
    {
        NCM_LOG_ERROR(("DHCPv%u protocol is not yet registered.", (is_v6?6:4)));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    else
    {
        ncm_server_dhcp_conf_t * l_dhcp_conf = NULL;

        NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

        l_dhcp_conf = ncm_server_dhcp_get_conf(interface_name, false, is_v6);
        if (l_dhcp_conf == NULL)
        {
            NCM_LOG_ERROR(("There is no DHCPv%u on interface \"%s\".",
                        (is_v6?6:4), interface_name));
            l_status = NCM_STATUS_NO_EXIST;
        }
        else
        {
            if (l_dhcp_conf->status == NCM_DHCP_IS_STOPPED)
            {
                /* Could occur when the Ethernet cable has never been plugged. */
                NCM_LOG_INFO(("DHCPv%u release on interface \"%s\" not done because not expected on NCM_DHCP_IS_STOPPED state.",
                    (is_v6?6:4),
                    interface_name));
                l_status = NCM_STATUS_OK;
            }
            else
            {
                l_status = ncm_server_dhcp_release_unprotected(l_dhcp_conf);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    /* The status is not set to STOPPED because the structure will always be deleted even in error case. */
                    /* l_dhcp_conf->status = NCM_DHCP_IS_STOPPED; */
                }
            }
            (void)ncm_server_dhcp_remove_and_free(l_dhcp_conf);
        }
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/* WP 1562.1 start */



/*!
 * @brief convert mask in a address in 4 byte network order into
 *        a prefix_length. counting the number of consecutive 1
 *        there is no test on the fact that given address has the
 *        mask format
 *
 * @param[in]    addr           address mask in 4 byte network order
 * @param[out]   prefix_length  result
 *
 * @retval #NCM_STATUS_OK
 *
 */
static SYSTEM_STATUS ncm_server_dhcp_convert_add_to_prefixlength(struct in_addr addr,
        uint32_t *     prefix_length)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_x = 0U, l_y = 0U;
    unsigned char *l_p = (unsigned char *)&addr;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_convert_add_to_prefixlength");

    /*
     * Then, count the number of byte
     * set to 1.
     * This code came from the FreeBSD4.8 kernel code.
     */
    for (l_x = 0U; l_x < sizeof(struct in_addr); l_x++)
    {
        if (l_p[l_x] != (unsigned char)0xff)
        {
            break;
        }
    }

    /*
     * now count in the first byte different of 0xFF
     * the number of BITS set to 1
     */
    if (l_x < sizeof(struct in_addr))
    {
        for (l_y = 0U; l_y < 8U; l_y++)
        {
            if ((l_p[l_x] & (unsigned char)((unsigned char)0x80 >> l_y)) == (unsigned char)0)
            {
                break;
            }
        }
    }
    *prefix_length = (l_x * 8U) + l_y;
    NCM_COMMON_ASSERT( *prefix_length <= 32U );

    l_status = NCM_STATUS_OK;
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*!
 * @brief give IPv6 or IPv4 addresses from options array
 *
 *
 *
 * @param[in]      option_type    foresee type for options (not use currently but...)
 * @param[in]      option         pointer to array of options in LV format
 *                                provided by  DHCP_GetAllOptionValues
 * @param[in]      nb_option      number of option in the in @p option array
 * @param[in/out]  res_addr_tab   pointer to array of IPv6 addresses, must be
 *                                allocated and zeroed
 *                                take resulting addresses
 * @param[in]      family         AF_INET6 or AF_INET
 *
 * @retval #NCM_STATUS_OK
 * @retval #NCM_STATUS_FAILURE   the @p res_addr_tab is meaningful
 *
 */
static SYSTEM_STATUS ncm_server_dhcp_buffer_to_multi_add(uint8_t                option_type,
        uint8_t              * option,
        uint8_t                nb_option,
        NCM_AddressString_t *  res_addr_tab,
        sa_family_t            family)
{
    SYSTEM_STATUS        l_status = NCM_STATUS_OK;
    uint8_t              l_addr_max_length;
    int                  l_index;
    int                  l_nb_read_option;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_buffer_to_multi_add");



    if (family == AF_INET6)
    {
        l_addr_max_length = INET6_ADDRSTRLEN;
    }
    else if (family == AF_INET)
    {
        l_addr_max_length = INET_ADDRSTRLEN;
    }
    else
    {
        NCM_LOG_ERROR(("Invalid family type parameter: %u.", family));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto error;
    }
    l_index = 0;
    l_nb_read_option = 0;

    while ( ((l_index<(nb_option*(l_addr_max_length+1))))
            &&(l_nb_read_option<nb_option)
            &&(SYSTEM_STATUS_IS_OK(l_status)))
    {
        /*--------------------------------------*/
        /* option are in LVLVLV... format       */
        /*--------------------------------------*/

        /* tests on length for coherence with addresses format */
        if ((option[l_index] > l_addr_max_length)||
                (option[l_index] < 4))
        {
            NCM_LOG_ERROR(("Invalid size in address options: %i.",
                    l_index));
            l_status = NCM_STATUS_FAILURE;
            goto error;
        }
        else
        {
            memcpy(&res_addr_tab[l_nb_read_option],
                    &option[l_index+1],
                    option[l_index]);

            /*we go to the next lV option thus add 1 for L and V for data*/
            l_index+=option[l_index]+1;
            l_nb_read_option++;
        }

    } /* end of while */

error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/*!
 * @brief ask to server for n or less addresses
 *
 *
 *
 * @param[in]      interface_name
 * @param[in]      option_type      type of requested option
 * @param[out]     res_addr_tab     array of n addresses in dot decimal notation
 * @param[in,out]  nb_add           in  maximum number of requested addresses
 *                                  out number of get addresses
 * @param[in]      family           AF_INET6 or AF_INET
 *
 * @retval #NCM_STATUS_OK
 * @retval #NCM_STATUS_NO_EXIST  no address of this type founded
 * @retval #NCM_STATUS_FAILURE
 * @retval #NCM_STATUS_INVALID_PARAMETER
 * @retval #NCM_STATUS_NO_MEMORY
 *
 *
 */

static SYSTEM_STATUS ncm_server_dhcp_get_n_addresses(const NCM_IF_Name_t      interface_name,
        uint8_t                  option_type,
        NCM_AddressString_t    * res_addr_tab,
        uint8_t                * nb_add,
        sa_family_t              family)


{
    uint32_t               l_buff_get_size;
    uint32_t               l_nb_option_get;
    uint32_t               l_buff_size;
    int                    l_index;
    uint8_t              * l_option_p = NULL;
    uint8_t                l_addr_max_length;
    SYSTEM_STATUS          l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_get_n_addresses");

    if (family == AF_INET6)
    {
        l_addr_max_length = INET6_ADDRSTRLEN;
    }
    else if (family == AF_INET)
    {
        l_addr_max_length = INET_ADDRSTRLEN;
    }
    else
    {
        NCM_LOG_ERROR(("Invalid family type parameter: %u.", family));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    /* init for receiving structure */
    /* contigus zone  n x Lenth + n  adresses */
    l_buff_size = ( l_addr_max_length+1 )* (*nb_add);

    ncm_server_alloc(&l_option_p,l_buff_size,"l_get_addr");

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        /*error message provided by alloc function */
        goto Error;
    }


    /* default value for result modified if option value found */
    for (l_index=0;l_index<*nb_add;l_index++)
    {
        memset(&res_addr_tab[l_index],0,sizeof(NCM_AddressString_t));
    }


    l_status  = s_dhcp_reg->getAllOptionValues(interface_name,
            option_type,
            l_option_p,
            l_buff_size,
            &l_buff_get_size,
            family);
    if ((l_status == DHCP_STATUS_ERR_OVERFLOW)
            || (SYSTEM_STATUS_IS_OK(l_status)) )
    {
        /* find the number of get options */
        l_index = 0;
        l_nb_option_get=0U;
        while ((l_option_p[l_index]!=0U)
                &&(l_index<l_buff_size))
        {

            l_index+=l_option_p[l_index]+1;
            l_nb_option_get++;
        }

        if (l_nb_option_get>*nb_add)
        {
            NCM_LOG_INFO(("more addresses get %d  than expected %d ",
                    l_nb_option_get,
                    *nb_add));
            l_nb_option_get = *nb_add;
        }


        /* we get one or more addresses now extract values from buffer */
        l_status =  ncm_server_dhcp_buffer_to_multi_add(option_type,
                l_option_p,
                l_nb_option_get,
                res_addr_tab,
                family);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get address values on the interface \"%s\": %#x.",
                        interface_name,
                        l_status));
        }

        *nb_add=l_nb_option_get;
    }

    else if (l_status == DHCP_STATUS_ERR_UNKNOWN_OPTION)
    {
        /* this status will be give up to caller */
        NCM_LOG_WARN(("DHCP doesn't retrieve option.%d on the interface \"%s\".",
                    option_type,
                    interface_name));
        l_status = NCM_STATUS_NO_EXIST;
    }
    else
    {
        /* error cases */
        NCM_LOG_ERROR(("Failed to get options.%d on the interface \"%s\": %#x.",
                    option_type,
                    interface_name,
                    l_status));
    }

Error:
    if (l_option_p != NULL)
    {
        ncm_server_free(&l_option_p,"l_get_addr");
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*!
 * @brief get a dhcp address with it's associated mask
 *
 * @param[in]  interface_name
 * @param[out] res_addr   resulting address
 *
 * @retval #NCM_STATUS_OK
 * @retval NCM_STATUS_FAILURE
 *
 */
static SYSTEM_STATUS ncm_server_dhcp_get_addr_with_mask(const NCM_IF_Name_t       interface_name,
        NCM_IF_Address_t          * res_addr)
{
    NCM_AddressString_t      l_address_tab = "";
    uint8_t                  l_nb_addresses_in_tab = 0U;
    struct in_addr           l_addr;
    struct sockaddr_in *     l_sin = NULL;
    SYSTEM_STATUS            l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_get_addr_with_mask");

    /* first  get the address from DHCPv4 */
    l_nb_addresses_in_tab = 1U;
    l_status = ncm_server_dhcp_get_n_addresses(interface_name,
            (uint8_t)DHCPOPT_DHCP_REQUESTED_ADDRESS,
            &l_address_tab,
            &l_nb_addresses_in_tab,
            AF_INET);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get address value from DHCPv4 on the interface \"%s\": %#x.",
                    interface_name,
                    l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;

    }

    /* address format conversion */
    l_sin =(struct sockaddr_in *)(void *)&(res_addr->address);
    if (inet_pton(AF_INET,
            (char *) l_address_tab,
            &l_sin->sin_addr)
            != 1)
    {
        NCM_LOG_ERROR(("Invalid address given by DHCPv4 on the interface \"%s\": %s.",
                    interface_name,
                    l_address_tab ));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
    res_addr->address.ss_family = (sa_family_t)AF_INET;
    NCM_LOG_INFO(("DHCPv4 address conversion: %s-> %#x",
                    l_address_tab,
                    l_sin->sin_addr.s_addr));


    /* now try to get the corresponding mask */
    l_nb_addresses_in_tab = 1U;
    l_status = ncm_server_dhcp_get_n_addresses(interface_name,
            (uint8_t)DHCPOPT_SUBNET_MASK,
            &l_address_tab,
            &l_nb_addresses_in_tab,
            AF_INET);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get address mask value from DHCPv4 on the interface \"%s\": %#x.",
                    interface_name,
                    l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;

    }

    /* mask format conversion */
    l_addr.s_addr = INADDR_ANY;
    if (inet_pton(AF_INET,
            (char *) l_address_tab,
            &(l_addr))
            != 1)
    {
        NCM_LOG_ERROR(("Invalid mask given by DHCPv4 on the interface \"%s\": %s.",
                interface_name,
                l_address_tab ));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* make conversion from 4 byte address for mask to prefix length no error code*/
    l_status = ncm_server_dhcp_convert_add_to_prefixlength(l_addr,
            &res_addr->prefixLength);

    NCM_COMMON_DISPLAY_ADDRESS(res_addr, INFO);
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*!
 * @brief Check if the DHCP started on this interface and with which options.
 *
 * @param[in]   interface_name    Inerface name.
 * @param[out]  is_v6             Bool equal to true if it is for DHCPv6.
 * @param[out]  is_dhcp_started   Pointer to the bool in which the function will write if the DHCP has been started or not.
 * @param[out]  dhcp_options      Pointer to the area in which the function will write the DHCP options.
 * @param[out]  is_dhcp_stateless      Pointer to the bool in which the function will write the DHCP mode (stateless or stateful).
 *
 * @retval #NCM_STATUS_OK
 * @retval #NCM_STATUS_NO_EXIST
 * @retval #NCM_STATUS_FAILURE
 *
 */
SYSTEM_STATUS ncm_server_dhcp_is_dhcp_started(
        const NCM_IF_Name_t    interface_name,
        bool                   is_v6,
        bool                 * is_dhcp_started,
        NCM_DHCPFlags_t      * dhcp_options,
        bool                 * is_dhcp_stateless)

{
    SYSTEM_STATUS            l_status = NCM_STATUS_OK;
    ncm_server_dhcp_conf_t * l_dhcp_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_is_dhcp_started");

    NCM_COMMON_ASSERT( NULL != is_dhcp_started );
    NCM_COMMON_ASSERT( NULL != dhcp_options );
    NCM_COMMON_ASSERT( NULL != is_dhcp_stateless );

    /* mutex set before first error case to have no unlock pb      */
    /* unlock on an non locked mutex results a undefined behaviour */
    NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

    if (s_dhcp_reg == NULL)
    {
        NCM_LOG_ERROR(("DHCPv4 protocol is not yet registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;

        goto Error;
    }

    l_dhcp_conf = ncm_server_dhcp_get_conf(interface_name,
            false,
            is_v6);
    if (l_dhcp_conf == NULL)
    {
        NCM_LOG_INFO(("There is no DHCPv%u on interface \"%s\".",
                (is_v6?6:4), interface_name));
        /* Returns OK as we know that DHCP is not started. */
        l_status = NCM_STATUS_OK;
        *is_dhcp_started = false;
        *dhcp_options = 0U;
        *is_dhcp_stateless = false;
        goto Error;
    }
    *is_dhcp_started = true;
    *dhcp_options = l_dhcp_conf->options;
    *is_dhcp_stateless = l_dhcp_conf->is_stateless;
    l_status = NCM_STATUS_OK;

Error:
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}







/*!
 * @brief Get the negotiated value by DHCP.
 *
 * @param[in]   interface_name
 * @param[out]  dhcp_address
 * @param[out]  dhcp_gateway
 * @param[out]  dhcp_dns_addresses_primary
 * @param[out]  dhcp_dns_addresses_secondary
 * @param[out]  dhcp_dns_addresses_ternary (not used currently)
 *
 * @retval #NCM_STATUS_OK
 * @retval #NCM_STATUS_NO_EXIST
 * @retval #NCM_STATUS_FAILURE
 *
 */
SYSTEM_STATUS ncm_server_dhcp_get_options(
        const NCM_IF_Name_t    interface_name,
        NCM_IF_Address_t     * dhcp_address,
        NCM_AddressString_t    dhcp_gateway,
        NCM_AddressString_t    dhcp_dns_addresses_primary,
        NCM_AddressString_t    dhcp_dns_addresses_secondary,
        NCM_AddressString_t    dhcp_dns_addresses_ternary)

{
    SYSTEM_STATUS            l_status = NCM_STATUS_OK;
    ncm_server_dhcp_conf_t * l_dhcp_conf = NULL;
    NCM_AddressString_t      l_address_tab[3];
    uint8_t                  l_nb_addresses_in_tab;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_get_options");


    /* mutex set before first error case to have no unlock pb      */
    /* unlock on an non locked mutex results a undefined behaviour */
    NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

    if (s_dhcp_reg == NULL)
    {
        NCM_LOG_ERROR(("DHCPv4 protocol is not yet registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;

        goto Error;
    }

    l_dhcp_conf = ncm_server_dhcp_get_conf(interface_name,
            false,
            false);
    if (l_dhcp_conf == NULL)
    {
        NCM_LOG_ERROR(("There is no DHCPv4 on interface \"%s\".",
                interface_name));
        l_status = NCM_STATUS_NO_EXIST;

        goto Error;
    }

    if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(l_dhcp_conf->status, (NCM_DHCP_IS_STOPPED|NCM_DHCP_IS_BINDING)))
    {
        NCM_LOG_ERROR(("DHCPv4 on interface \"%s\" has not yet started or failure.",
                interface_name));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

#ifdef NCM_DEBUG

    if (s_ncm_dhcp_is_init == false)
    {
        NCM_LOG_WARN(("Init DHCPv4 API whereas it should already have been done."));
        l_status = ncm_server_dhcp_init();

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to initialise DHCPv4: %#x.",
                    l_status));
            goto Error;
        }
    }

#endif /* NCM_DEBUG */

    if (dhcp_address != NULL)
    {
        NCM_LOG_INFO(("Trying to get dhcp_address with its mask..."));

        l_status  = ncm_server_dhcp_get_addr_with_mask(interface_name,
                dhcp_address);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get full DHCPv4 with mask for the interface \"%s\": %#x.",
                                    interface_name,
                                    l_status));
            goto Error;
        }

        NCM_COMMON_DISPLAY_ADDRESS(dhcp_address, INFO);
    }
    else
    {
        NCM_LOG_INFO(("The dhcp_address is NULL."));
        NCM_LOG_INFO(("No IP address is given back."));
    }


    /* If asked, return the gateway. */
    if (dhcp_gateway != NULL)
    {
        /* trying to get gateway address */
        l_nb_addresses_in_tab = 1U;
        l_status = ncm_server_dhcp_get_n_addresses(interface_name,
                (uint8_t)DHCPOPT_ROUTER,
                &l_address_tab[0],
                &l_nb_addresses_in_tab,
                AF_INET);
        if (l_status == NCM_STATUS_NO_EXIST)
        {
            NCM_LOG_WARN(("DHCPv4 on interface \"%s\" doesn't retrieve gateway address.",
                                    interface_name));
            dhcp_gateway[0] = '\0';
            l_status = NCM_STATUS_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get gateway value from DHCPv4 on interface \"%s\": %#x.",
                                    interface_name,
                                    l_status));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        else
        {
            memcpy(&dhcp_gateway[0],
                    &l_address_tab[0],
                    sizeof(NCM_AddressString_t));
        }
    }
    else
    {
        NCM_LOG_INFO(("The dhcp_gateway is NULL."));
        NCM_LOG_INFO(("No default gateway address is given back."));
    }


    /* Initialize the returned DNS addresses, in case of error. */
    if (NULL != dhcp_dns_addresses_primary) {
        dhcp_dns_addresses_primary[0]='\0';
    }
    if (NULL != dhcp_dns_addresses_secondary) {
        dhcp_dns_addresses_secondary[0]='\0';
    }
    if (NULL != dhcp_dns_addresses_ternary) {
        dhcp_dns_addresses_ternary[0]='\0';
    }


    /* If asked, return the primary DNS. */
    if (NULL != dhcp_dns_addresses_primary)
    {
        /* Trying to get primary, secondary and ternary DNS v4 server addresses. */
        l_nb_addresses_in_tab = 3U;
        l_status = ncm_server_dhcp_get_n_addresses(interface_name,
                (uint8_t)DHCPOPT_DOMAIN_NAME_SERVER,
                &l_address_tab[0],
                &l_nb_addresses_in_tab,
                AF_INET);
        if (l_status == NCM_STATUS_NO_EXIST)
        {
            NCM_LOG_WARN(("DHCPv4 doesn't retrieve the DNS address on the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_OK;
            goto Error;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get DNSv4 server address retrieved by DHCPv4 on the interface \"%s\": %#x.",
                        interface_name,
                        l_status));
            l_status = NCM_STATUS_FAILURE;
            goto Error;

        }
        else
        {
            memcpy(&dhcp_dns_addresses_primary[0],
                    &l_address_tab[0],
                    sizeof(NCM_AddressString_t));
        }

        /* If asked, return the secondary DNS. */
        if ((NULL != dhcp_dns_addresses_secondary) &&
            (l_nb_addresses_in_tab >= 2U))
        {
            memcpy(&dhcp_dns_addresses_secondary[0],
                    &l_address_tab[1],
                    sizeof(NCM_AddressString_t));
        }

        if ((NULL != dhcp_dns_addresses_ternary) &&
            (l_nb_addresses_in_tab >= 3U))
        {
            memcpy(&dhcp_dns_addresses_ternary[0],
                    &l_address_tab[2],
                    sizeof(NCM_AddressString_t));
        }
    }

Error:
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*!
 * @brief
 *
 * @param[in]   interface_name
 * @param[out]  dhcp6_address
 * @param[out]  dhcp6_gateway
 * @param[out]  dhcp6_dns_addresses_primary
 * @param[out]  dhcp6_dns_addresses_secondary
 * @param[out]  dhcp6_dns_addresses_ternary
 *
 * @retval #NCM_STATUS_OK
 * @retval #NCM_STATUS_NO_EXIST
 * @retval #NCM_STATUS_FAILURE
 *
 */

SYSTEM_STATUS ncm_server_dhcp6_get_options(
        const NCM_IF_Name_t    interface_name,
        NCM_IF_Address_t     * dhcp6_address,
        NCM_AddressString_t    dhcp6_gateway,
        NCM_AddressString_t    dhcp6_dns_addresses_primary,
        NCM_AddressString_t    dhcp6_dns_addresses_secondary,
        NCM_AddressString_t    dhcp6_dns_addresses_ternary)

{
    NCM_AddressString_t      l_address_tab[3];
    uint8_t                  l_nb_addresses_in_tab;
    ncm_server_dhcp_conf_t * l_dhcp_conf            = NULL;
    SYSTEM_STATUS            l_status               = NCM_STATUS_OK;
    struct sockaddr_in6    * l_conv_add_p ;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp6_get_options");

    /* mutex set before first error case to have no unlock pb      */
    /* unlock on an non locked mutex results a undefined behaviour */
    NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

    if (s_dhcp_reg == NULL)
    {
        NCM_LOG_ERROR(("DHCPv6 protocol is not yet registered."));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
        goto Error;
    }

    l_dhcp_conf = ncm_server_dhcp_get_conf(interface_name,
            false,
            true);
    if (l_dhcp_conf == NULL)
    {
        NCM_LOG_ERROR(("There is no DHCPv6 on interface \"%s\".",
                interface_name));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(l_dhcp_conf->status, (NCM_DHCP_IS_STOPPED|NCM_DHCP_IS_BINDING)))
    {
        NCM_LOG_ERROR(("DHCPv6 on interface \"%s\" has not yet started or failure.",
                interface_name));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

#ifdef NCM_DEBUG
    if (s_ncm_dhcp_is_init == false)
    {
        NCM_LOG_WARN(("Init DHCPv6 API whereas it should already have been done."));
        l_status = ncm_server_dhcp_init();

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to initialise DHCPv6: %#x.",
                    l_status));
            goto Error;
        }
    }

#endif /* NCM_DEBUG */

    if (dhcp6_address != NULL)
    {
        l_nb_addresses_in_tab = 1U;
        l_status = ncm_server_dhcp_get_n_addresses(interface_name,
                (uint8_t)DHCPOPT6_IAADDR,
                &l_address_tab[0],
                &l_nb_addresses_in_tab,
                AF_INET6);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get address for DHCPv6 on interface \"%s\": %#x",
                    interface_name,
                    l_status));
            goto Error;
        }
        /* address format conversion */
        l_conv_add_p=(struct sockaddr_in6 *)&dhcp6_address->address;
        if (inet_pton(AF_INET6,
                (char *)&l_address_tab[0],
                &l_conv_add_p->sin6_addr)
                != 1)
        {
            NCM_LOG_ERROR(("Invalid address given by DHCPv6 on interface \"%s\": %s.",
                    interface_name,
                    (char*) &l_address_tab[0] ));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        else
        {
            dhcp6_address->address.ss_family = (sa_family_t)AF_INET6;
            dhcp6_address->prefixLength = 64U;
        }


    }
    else
    {
        NCM_LOG_INFO(("The dhcp6_address is NULL."));
        NCM_LOG_INFO(("No IPv6 address is given back."));
    }

    /* now we get DNS server addresses */


    if (dhcp6_dns_addresses_primary != NULL)
    {
        l_nb_addresses_in_tab = 3U;
        l_status = ncm_server_dhcp_get_n_addresses(interface_name,
                (uint8_t)DHCPOPT6_NAME_SERVERS,
                &l_address_tab[0],
                &l_nb_addresses_in_tab,
                AF_INET6);

        if (l_status == NCM_STATUS_NO_EXIST)
        {
            NCM_LOG_ERROR(("DHCPv6 on interface \"%s\" doesn't retrieve the primary DNS address.",
                    interface_name));
            dhcp6_dns_addresses_primary[0] = '\0';
            goto Error;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get address for DHCPv6 on interface \"%s\": %#x",
                    interface_name,
                    l_status));
            goto Error;
        }
        else
        {
            memcpy(&dhcp6_dns_addresses_primary[0],
                    &l_address_tab[0],
                    sizeof(NCM_AddressString_t));
        }


        if (dhcp6_dns_addresses_secondary != NULL)
        {
            if (l_nb_addresses_in_tab>1U)
            {
                memcpy(&dhcp6_dns_addresses_secondary[0],
                    &l_address_tab[1],
                    sizeof(NCM_AddressString_t));
            }
            else
            {
                NCM_LOG_INFO(("DHCPv6 on interface \"%s\" doesn't retrieve the secondary DNS address.",
                    interface_name));
                dhcp6_dns_addresses_secondary[0] = '\0';
                l_status = NCM_STATUS_OK;
            }
        }
        else
        {
            NCM_LOG_INFO(("The dhcp_dns_addresses_secondary is NULL."));
            NCM_LOG_INFO(("No secondary DNS address is given back."));
        }


        if(dhcp6_dns_addresses_ternary != NULL)
        {
            if (l_nb_addresses_in_tab==3U)
            {
                memcpy(&dhcp6_dns_addresses_ternary[0],
                    &l_address_tab[2],
                    sizeof(NCM_AddressString_t));
            }
            else
            {
                NCM_LOG_INFO(("DHCPv6 doesn't retrieve the ternary DNS address."));
                dhcp6_dns_addresses_ternary[0] = '\0';
                l_status = NCM_STATUS_OK;
            }
        }
        else
        {
            NCM_LOG_INFO(("The dhcp_dns_addresses_ternary is NULL."));
            NCM_LOG_INFO(("No ternary DNS address is given back."));
        }
    }

    else
    {
        NCM_LOG_INFO(("The dhcp_dns_addresses_primary is NULL."));
        NCM_LOG_INFO(("No  DNS address is given back."));

    }
    /* end of DNS adresses filling */

Error:
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* WP 1562.1 end */
void ncm_server_dhcp_unregister(void)
{
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_unregister");

    if (s_dhcp_reg != NULL)
    {
        SYSTEM_STATUS l_status = NCM_STATUS_OK;
        if (s_ncm_dhcp_is_init == true)
        {
            l_status = ncm_server_dhcp_term();
        }
        if (!SYSTEM_STATUS_IS_OK(l_status) &&
            (l_status != NCM_STATUS_UNSUPPORTED_PROTOCOL))
        {
            NCM_LOG_ERROR(("Failed to terminate DHCP: %#x.",
                        l_status));
        }
#ifdef DEBUG
        memset(s_dhcp_reg, 0, sizeof(*s_dhcp_reg));
#endif
        NCM_SERVER_FREE(s_dhcp_reg);
        s_dhcp_reg = NULL;
        NCM_LOG_INFO(("DHCP protocol is now unregistered."));
    }
    else
    {
        NCM_LOG_INFO(("DHCP protocol is not yet registered."));
    }
    NCM_LOG_FN_EXIT(NULL);
    return;
}


/*
 * @brief Remove and free a NDS internal structure about DHCP on a interface.
 *
 * @param[in] dhcp_conf Pointer to a NCM internal structure about DHCP.
 *
 * @retval #NCM_STATUS_OK       The DHCP structure has been removed and freed.
 * @retval #NCM_STATUS_FAILURE  Fail to remove and free the internal DHCP structure.
 *
 * @pre The @p dhcp_conf shall not NULL.
 * @pre The s_ncm_dhcp_mutex shall be locked.
 *
 * @see ncm_server_dhcp_release_unprotected()
 */
static SYSTEM_STATUS ncm_server_dhcp_remove_and_free(
        ncm_server_dhcp_conf_t * dhcp_conf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_remove_and_free");

    NCM_COMMON_ASSERT( dhcp_conf != NULL );

    if (s_net_dhcp_conf == NULL)
    {
        NCM_LOG_ERROR(("Failed to get internal DHCP conf list."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        /* First of all, remove the element from the list */
        if (dhcp_conf->previous != NULL)
        {
            dhcp_conf->previous->next = dhcp_conf->next;
        }
        else
        {
            /* This element is the first of the list! */
            NCM_COMMON_ASSERT(s_net_dhcp_conf == dhcp_conf);
            s_net_dhcp_conf = dhcp_conf->next;
        }
        if (dhcp_conf->next != NULL)
        {
            dhcp_conf->next->previous = dhcp_conf->previous;
        }
        else
        {
            /* This element is the last of the list! */
        }
        memset(dhcp_conf,
               0,
               sizeof(*dhcp_conf));
        NCM_SERVER_FREE(dhcp_conf);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*
 * @brief Look for or create if @p create_if_missing is true
 * the NCM internal structure about DHCP on the interface @p interface_name.
 *
 * @param[in] interface_name    Interfae name in a string such as "eth0".
 * @param[in] create_if_missing Boolean: true if we want to create the structure if missing.
 *
 * @retval A pointer to the NCM internal structure containing the information
 *          of DHCP for the given interface_ name.
 *
 * @pre The s_ncm_dhcp_mutex shall be locked.
 *
 * @see ncm_server_dhcp_start(), ncm_server_dhcp_restart(), ncm_server_dhcp_get_options()
 * @see ncm_server_dhcp_pause(), ncm_server_dhcp_release()
 */
static ncm_server_dhcp_conf_t *ncm_server_dhcp_get_conf(
        const NCM_IF_Name_t interface_name,
        bool create_if_missing,
        bool is_v6)
{
    ncm_server_dhcp_conf_t *l_dhcp_conf = NULL, *l_p_dhcp_cf = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_get_conf");

    if (s_net_dhcp_conf != NULL)
    {
        l_dhcp_conf = s_net_dhcp_conf;
        l_p_dhcp_cf = NULL;

        while (l_dhcp_conf!=NULL)
        {
            l_p_dhcp_cf = l_dhcp_conf;
            if ((strncmp(l_dhcp_conf->interface_name,
                        interface_name,
                        sizeof(l_dhcp_conf->interface_name)) == 0)&&
                        (l_dhcp_conf->is_v6 == is_v6))
            {
                NCM_LOG_INFO(("A DHCPv%u conf for interface \"%s\" has been found.",
                            (is_v6?6:4), interface_name));
                break;
            }
            l_dhcp_conf = l_dhcp_conf->next;
        }
    }
    else
    {
        l_p_dhcp_cf = NULL;
        l_dhcp_conf = NULL;
    }
    if ((create_if_missing == true) &&
        (l_dhcp_conf == NULL))
    {
        l_dhcp_conf = (ncm_server_dhcp_conf_t *)NCM_SERVER_ALLOC(sizeof(ncm_server_dhcp_conf_t));
        if (l_dhcp_conf == NULL)
        {
            NCM_LOG_ERROR(("Failed to allocate internal DHCPv%u conf for the interface \"%s\".",
                        (is_v6?6:4),
                        interface_name));
        }
        else
        {
#ifdef NCM_DEBUG_MEMORY
            NCM_LOG_INFO(("Allocated DHCPv%u conf (sizeof(ncm_server_dhcp_conf_t)=%u) at address %#x.",
                    (is_v6?6:4), sizeof(ncm_server_dhcp_conf_t), l_dhcp_conf));
#endif
            l_dhcp_conf->options = 0U;
            l_dhcp_conf->status = NCM_DHCP_IS_STOPPED;
            l_dhcp_conf->is_v6 = is_v6;
            strncpy(l_dhcp_conf->interface_name,
                    interface_name,
                    sizeof(l_dhcp_conf->interface_name));
#ifndef WP1532
            memset(&(l_dhcp_conf->interface_hw_address),
                    0,
                    sizeof(l_dhcp_conf->interface_hw_address));
#endif
            if (l_p_dhcp_cf == NULL)
            {
                s_net_dhcp_conf = l_dhcp_conf;
                l_dhcp_conf->next = NULL;
                l_dhcp_conf->previous = NULL;
            }
            else
            {
                l_p_dhcp_cf->next = l_dhcp_conf;
                l_dhcp_conf->previous = l_p_dhcp_cf;
                l_dhcp_conf->next = NULL;
            }
        }
    }
    else
    {
        /*
         * Don't want to create a missing HCP conf
         * or
         * already have the answer.
         */
    }

    NCM_LOG_FN_EXIT(l_dhcp_conf);
    return l_dhcp_conf;
}



static SYSTEM_STATUS ncm_server_dhcp_get_lease(
        const NCM_IF_Name_t         interface_name,
        NCM_IF_Address_t          * dhcp_address,
        NCM_IF_Address_t          * dhcp_gateway,
        NCM_IF_Address_t          * dhcp_dns_addresses_primary,
        NCM_IF_Address_t          * dhcp_dns_addresses_secondary)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_AddressString_t l_dhcp_gateway, l_dhcp_dns_addresses_primary, l_dhcp_dns_addresses_secondary;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_get_lease");

    if (NULL != dhcp_address)
    {
        memset(dhcp_address, 0, sizeof(*dhcp_address));
    }
    if (NULL != dhcp_gateway)
    {
        memset(dhcp_gateway, 0, sizeof(*dhcp_gateway));
    }
    if (NULL != dhcp_dns_addresses_primary)
    {
        memset(dhcp_dns_addresses_primary, 0, sizeof(*dhcp_dns_addresses_primary));
    }
    if (NULL != dhcp_dns_addresses_secondary)
    {
        memset(dhcp_dns_addresses_secondary, 0, sizeof(*dhcp_dns_addresses_secondary));
    }
    l_status = ncm_server_dhcp_get_options(
            interface_name,
            dhcp_address,
            (NULL != dhcp_gateway)?l_dhcp_gateway:NULL,
            (NULL != dhcp_dns_addresses_primary)?l_dhcp_dns_addresses_primary:NULL,
            (NULL != dhcp_dns_addresses_secondary)?l_dhcp_dns_addresses_secondary:NULL,
            NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get DHCPv4 options negotiated on the interface \"%s\": %#x.",
                    interface_name,
                    l_status));
        goto Error;
    }

    NCM_LOG_INFO(("DHCPv4 lease on interface \"%s\":", interface_name));
    if (NULL != dhcp_address)
    {
        NCM_LOG_INFO(("Address:"));
        NCM_COMMON_DISPLAY_ADDRESS(dhcp_address, INFO);
    }

    if(NULL != dhcp_gateway)
    {
        NCM_LOG_INFO(("GW: %s.", l_dhcp_gateway));
        l_status = ncm_server_util_get_if_address_from_string(
                l_dhcp_gateway,
                dhcp_gateway);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Wrong gateway address \"%s\" negotiated on the interface \"%s\".",
                        l_dhcp_gateway,
                        interface_name));
            goto Error;
        }
    }

    if(NULL != dhcp_dns_addresses_primary)
    {
        NCM_LOG_INFO(("Primary DNS: %s", l_dhcp_dns_addresses_primary));
        l_status = ncm_server_util_get_if_address_from_string(
                l_dhcp_dns_addresses_primary,
                dhcp_dns_addresses_primary);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Wrong primary DNS address \"%s\" negotiated on the interface \"%s\".",
                        l_dhcp_dns_addresses_primary,
                        interface_name));
            goto Error;
        }
    }

    if((NULL != dhcp_dns_addresses_secondary) &&
       (0U != strlen(l_dhcp_dns_addresses_secondary)))
    {
        NCM_LOG_INFO(("Secondary DNS: %s.", l_dhcp_dns_addresses_secondary));
        l_status = ncm_server_util_get_if_address_from_string(
                l_dhcp_dns_addresses_secondary,
                dhcp_dns_addresses_secondary);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Wrong secondary DNS address \"%s\" negotiated on the interface \"%s\".",
                        l_dhcp_dns_addresses_secondary,
                        interface_name));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}




static SYSTEM_STATUS ncm_server_dhcp6_get_lease(
        const NCM_IF_Name_t         interface_name,
        NCM_IF_Address_t          * dhcp_address,
        NCM_IF_Address_t          * dhcp_gateway,
        NCM_IF_Address_t          * dhcp_dns_addresses_primary,
        NCM_IF_Address_t          * dhcp_dns_addresses_secondary,
        NCM_IF_Address_t          * dhcp_dns_addresses_ternary)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_AddressString_t l_dhcp_gateway, l_dhcp_dns_addresses_primary, l_dhcp_dns_addresses_secondary,l_dhcp_dns_addresses_ternary;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp6_get_lease");

    if (NULL != dhcp_address)
    {
        memset(dhcp_address, 0, sizeof(*dhcp_address));
    }
    if (NULL != dhcp_gateway)
    {
        memset(dhcp_gateway, 0, sizeof(*dhcp_gateway));
    }
    if (NULL != dhcp_dns_addresses_primary)
    {
        memset(dhcp_dns_addresses_primary, 0, sizeof(*dhcp_dns_addresses_primary));
    }
    if (NULL != dhcp_dns_addresses_secondary)
    {
        memset(dhcp_dns_addresses_secondary, 0, sizeof(*dhcp_dns_addresses_secondary));
    }
    if (NULL != dhcp_dns_addresses_ternary)
    {
        memset(dhcp_dns_addresses_ternary, 0, sizeof(*dhcp_dns_addresses_ternary));
    }
    l_status = ncm_server_dhcp6_get_options(
            interface_name,
            dhcp_address,
            (NULL != dhcp_gateway)?l_dhcp_gateway:NULL, /* Not required for v6 at the moment, but keeping the parameter for future use */
            (NULL != dhcp_dns_addresses_primary)?l_dhcp_dns_addresses_primary:NULL,
            (NULL != dhcp_dns_addresses_secondary)?l_dhcp_dns_addresses_secondary:NULL,
            (NULL != dhcp_dns_addresses_ternary)?l_dhcp_dns_addresses_ternary:NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get DHCPv6 options negotiated on the interface \"%s\": %#x.",
                    interface_name,
                    l_status));
        goto Error;
    }

    NCM_LOG_INFO(("DHCPv6 lease on interface \"%s\":", interface_name));
    if (NULL != dhcp_address)
    {
        NCM_COMMON_DISPLAY_ADDRESS(dhcp_address, INFO);
    }

    if (NULL != dhcp_gateway)
    {
        NCM_LOG_INFO(("GW: %s.", l_dhcp_gateway));
        l_status = ncm_server_util_get_if_address_from_string(
                l_dhcp_gateway,
                dhcp_gateway);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Wrong gateway address \"%s\" negotiated on the interface \"%s\".",
                    l_dhcp_gateway,
                    interface_name));
            goto Error;
        }
    }

    NCM_LOG_INFO(("Primary DNS: %s", l_dhcp_dns_addresses_primary));
    NCM_LOG_INFO(("Secondary DNS: %s", l_dhcp_dns_addresses_secondary));
    NCM_LOG_INFO(("Ternary DNS: %s", l_dhcp_dns_addresses_ternary));

    if (NULL != dhcp_dns_addresses_primary)
    {
        l_status = ncm_server_util_get_if_address_from_string(
                l_dhcp_dns_addresses_primary,
                dhcp_dns_addresses_primary);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Wrong primary DNS address \"%s\" negotiated on the interface \"%s\".",
                        l_dhcp_dns_addresses_primary,
                    interface_name));
            goto Error;
        }
    }

    if (NULL != dhcp_dns_addresses_secondary)
    {
        l_status = ncm_server_util_get_if_address_from_string(
                l_dhcp_dns_addresses_secondary,
                dhcp_dns_addresses_secondary);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Wrong secondary DNS address \"%s\" negotiated on the interface \"%s\".",
                        l_dhcp_dns_addresses_secondary,
                        interface_name));
            goto Error;
        }
    }
    if (NULL != dhcp_dns_addresses_ternary)
    {
        l_status = ncm_server_util_get_if_address_from_string(
                l_dhcp_dns_addresses_ternary,
                dhcp_dns_addresses_ternary);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Wrong ternary DNS address \"%s\" negotiated on the interface \"%s\".",
                        l_dhcp_dns_addresses_ternary,
                        interface_name));
            goto Error;
        }
    }
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_dhcp_apply_lease(
        const NCM_IF_Name_t         interface_name,
        uint32_t                    dhcp_changes,
        NCM_DHCPFlags_t             dhcp_options,
        bool                        is_v6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_Address_t    l_dhcp_address;
    NCM_IF_Address_t    l_dhcp_gateway;
    NCM_IF_Address_t    l_dhcp_dns_addresses[NCM_MAX_DNS_ENTRIES];
    bool                l_has_address_changed = false, l_has_gateway_changed = false, l_has_dns_changed = false;
    struct sockaddr_storage       l_dns_addresses[NCM_MAX_DNS_ENTRIES];
    uint8_t                       l_i = 0U, l_dns_address_nb = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_apply_lease");

    /* Get the negociated options. */
    NCM_LOG_INFO(("dhcp_changes %#x for DHCPv%d.", dhcp_changes,(is_v6?6:4)));

    /* It is important to set to zero the address as if the address is not given, it should be used to avoid to be used in adding route. */
    memset(&l_dhcp_address, 0, sizeof(l_dhcp_address));
    memset(&l_dhcp_gateway, 0, sizeof(l_dhcp_gateway));
    memset(&l_dhcp_dns_addresses, 0, sizeof(l_dhcp_dns_addresses));
    memset(&l_dns_addresses, 0, sizeof(l_dns_addresses));

    /* There is no internal option for address */
    l_has_address_changed = NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_changes, NCM_DHCP_CHANGE_ADDRESS);
    /* The gateway is supported only in IPv4 */
    l_has_gateway_changed = (NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_changes, NCM_DHCP_CHANGE_ROUTE) && NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_options, NCM_DHCP_GATEWAY) && (!is_v6));
    l_has_dns_changed = (NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_changes, NCM_DHCP_CHANGE_DNS) && NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_options, NCM_DHCP_DNS));

    if (is_v6)
    {
        l_status = ncm_server_dhcp6_get_lease(
                                               interface_name,
                                               (l_has_address_changed?(&l_dhcp_address):NULL),
                                               (l_has_gateway_changed?(&l_dhcp_gateway):NULL),
                                               (l_has_dns_changed?(&(l_dhcp_dns_addresses[0U])):NULL),
                                               (l_has_dns_changed?(&(l_dhcp_dns_addresses[1U])):NULL),
                                               (l_has_dns_changed?(&(l_dhcp_dns_addresses[2U])):NULL));
    }
    else
    {
        l_status = ncm_server_dhcp_get_lease(
                                               interface_name,
                                               (l_has_address_changed?(&l_dhcp_address):NULL),
                                               (l_has_gateway_changed?(&l_dhcp_gateway):NULL),
                                               (l_has_dns_changed?(&(l_dhcp_dns_addresses[0U])):NULL),
                                               (l_has_dns_changed?(&(l_dhcp_dns_addresses[1U])):NULL));
    }

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get DHCPv%u lease on the interface \"%s\": %#x.",
                    (is_v6?6:4),
                    interface_name,
                    l_status));
        goto Error;
    }

    /* Add the address on the interface. */
    if (l_has_address_changed)
    {
        l_status = ncm_server_ip_add_address_2(
                *ncm_server_main_get_interface_status_list(),
                interface_name,
                &l_dhcp_address,
                NCM_ADDRESSING_TYPE_DHCP);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to apply DHCPv%u address negotiated on the interface \"%s\": %#x.",
                        (is_v6?6:4),
                        interface_name,
                        l_status));
            NCM_COMMON_DISPLAY_ADDRESS(&l_dhcp_address, ERROR);
            goto Error;
        }
    }

    if (l_has_gateway_changed)
    {
        /* Add the route. */
        l_status = ncm_server_route_add_default_gateway_in_kernel(
                    interface_name,
                    &l_dhcp_address.address,
                    &l_dhcp_gateway.address,
                    NCM_ADDRESSING_TYPE_DHCP);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add gateway address negotiated by DHCPv%u on the interface \"%s\": %#x",
                            (is_v6?6:4),
                            interface_name,
                            l_status));
            NCM_COMMON_DISPLAY_ADDRESS(&l_dhcp_gateway, ERROR);
            goto Error;
        }
    }

    /* Add the DNS servers. */
    if(l_has_dns_changed)
    {
        /*
         * First of all, copy the DNS addresses
         * from the array of structures NCM_IF_Address_t to
         * the array of structures sockaddr_storage.
         * Stop copiing since the family is not AF_INET or AF_INET6
         * or if the number of entries is higher than NCM_MAX_DNS_ENTRIES (3)
         * At same time, count the entries.
         */
        l_dns_address_nb = 0U;
        while ((l_dns_address_nb < NCM_MAX_DNS_ENTRIES) &&
                ((AF_INET == l_dhcp_dns_addresses[l_dns_address_nb].address.ss_family) ||
                 (AF_INET6 == l_dhcp_dns_addresses[l_dns_address_nb].address.ss_family)))
        {
            memcpy(&(l_dns_addresses[l_dns_address_nb]),
                   &(l_dhcp_dns_addresses[l_dns_address_nb].address),
                   sizeof(l_dns_addresses[l_dns_address_nb]));
            l_dns_address_nb++;
        }

        /* Add the DNS server list to internal database and update NETWORK_HELPER accordingly. */
        l_status = ncm_server_dns_add_server(
                l_dns_addresses,
                NCM_ADDRESSING_TYPE_DHCP,
                l_dns_address_nb);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add the %u DNS addresses negotiated by DHCPv%u on the interface \"%s\": %#x",
                        l_dns_address_nb,
                        (is_v6?6:4),
                        interface_name,
                        l_status));
            for (l_i=0U; l_i<l_dns_address_nb; l_i++)
            {
                NCM_COMMON_DISPLAY_ADDRESS(&l_dhcp_dns_addresses[l_i], ERROR);
            }
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_dhcp_apply_release(
        const NCM_IF_Name_t         interface_name,
        bool                        is_v6,
        NCM_DHCPFlags_t             options)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_apply_release");

    /* Remove the DNS entries. */
    l_status = ncm_server_dns_del_server_dhcp_by_addressing_family( is_v6?AF_INET6:AF_INET );
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to remove the DNS negotiated by DHCPv%u on \"%s\": %#x.", (is_v6?6:4), interface_name, l_status));
    }

    /* Remove the default route. */
    l_status = ncm_server_route_del_all(
            (NCM_FILTER_DHCP_ENTRIES | (is_v6 ? NCM_FILTER_IPV6_ENTRIES : NCM_FILTER_IPV4_ENTRIES)));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to remove the default route negotiated by DHCPv%u on \"%s\": %#x.",
                (is_v6?6:4),
                interface_name,
                l_status));
    }

    /* Remove the address. */
    l_status = ncm_server_ip_del_all_addresses_filter(
            *ncm_server_main_get_interface_status_list(),
            interface_name,
            (NCM_FILTER_DHCP_ENTRIES | (is_v6 ? NCM_FILTER_IPV6_ENTRIES : NCM_FILTER_IPV4_ENTRIES)));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to remove the IP addresses obtained by DHCPv%u on \"%s\": %#x.",
                (is_v6?6:4),
                interface_name,
                l_status));
        goto Error;
    }

Error:
    NCM_COMMON_UNUSED_PARAM(options);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_dhcp_callback(
        const NCM_IF_Name_t interface_name,
        SYSTEM_STATUS result,
        uint32_t    dhcp_changes,
        bool is_v6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_ret;
    ncm_server_dhcp_conf_t *l_dhcp_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_callback");

    NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

    l_dhcp_conf = ncm_server_dhcp_get_conf(interface_name, false, is_v6);
    if (l_dhcp_conf == NULL)
    {
        NCM_LOG_ERROR(("There is no DHCPv%u on interface \"%s\".",
                    (is_v6?6:4), interface_name));
        l_status = NCM_STATUS_NO_EXIST;

        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

        goto Error;
    }

    switch (result)
    {
        case DHCP_STATUS_OK:
        {
            NCM_LOG_INFO(("DHCPv%u , DHCP_STATUS_OK", (is_v6?6:4)));
            if (l_dhcp_conf->status == NCM_DHCP_IS_BINDING)
            {
                l_dhcp_conf->status = NCM_DHCP_IS_BOUND;
            }
            else
            {
                NCM_LOG_WARN(("Successful DHCPv%u CB not expected on NCM_DHCP_IS_BOUND, NCM_DHCP_IS_STOPPED or NCM_DHCP_IS_WITHOUT_CABLE states.", (is_v6?6:4)));
            }
            break;
        }
        case DHCP_STATUS_ERR_SERVER_TIMEOUT:
        case DHCP_STATUS_ERR_RENEWAL_REFUSED:
        {
            NCM_LOG_INFO(("DHCPv%u , %s",
                        (is_v6?6:4), ((result==DHCP_STATUS_ERR_SERVER_TIMEOUT)?"DHCP_STATUS_ERR_SERVER_TIMEOUT":"DHCP_STATUS_ERR_RENEWAL_REFUSED")));
            if (l_dhcp_conf->status == NCM_DHCP_IS_BOUND)
            {
                l_dhcp_conf->status = NCM_DHCP_IS_BINDING;
            }
            else if(l_dhcp_conf->status == NCM_DHCP_IS_WITHOUT_CABLE) /* Should not happen */
            {
                NCM_LOG_WARN(("DHCPv%u renewal refused CB not expected on NCM_DHCP_IS_WITHOUT_CABLE state.", (is_v6?6:4)));

                l_ret = ncm_server_dhcp_release_unprotected(l_dhcp_conf);
                if (!SYSTEM_STATUS_IS_OK(l_ret))
                {
                    NCM_LOG_ERROR(("DHCPv%u passes into STOPPED state but it has not been succesfully released.", (is_v6?6:4)));
                }
                l_dhcp_conf->status = NCM_DHCP_IS_STOPPED;
            }
            else /* NCM_DHCP_IS_STOPPED | NCM_DHCP_IS_BINDING */
            {
                if (l_dhcp_conf->status == NCM_DHCP_IS_STOPPED)
                {
                    NCM_LOG_WARN(("DHCPv%u renewal refused CB not expected on NCM_DHCP_IS_STOPPED state.", (is_v6?6:4)));
                }
            }
            break;
        }
        default:
        {
            NCM_LOG_INFO(("DHCPv%u , DEFAULT case : status: %#x", (is_v6?6:4), result));

            l_ret = ncm_server_dhcp_release_unprotected(l_dhcp_conf);
            if (!SYSTEM_STATUS_IS_OK(l_ret))
            {
                NCM_LOG_ERROR (("DHCPv%u passes into STOPPED state but it has not been succesfully released.", (is_v6?6:4)));
            }
            l_dhcp_conf->status = NCM_DHCP_IS_STOPPED;
        }
    }

    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");


    if (!SYSTEM_STATUS_IS_OK(result))
    {
        /* Release what have been previously negotiated */
        l_status = ncm_server_dhcp_apply_release(interface_name, is_v6, l_dhcp_conf->options);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to remove the DHCPv%u lease negotiated on the interface \"%s\": %#x.",
                          (is_v6?6:4),
                          interface_name,
                          l_status));
            goto Error;
        }
    }
    else if (l_dhcp_conf->status == NCM_DHCP_IS_BOUND)
    {
        /* CQ1156536: consider the default route is available again after a DHCP renew. */
        if ((0U == dhcp_changes) &&
            NCM_COMMON_BITFIELD_HAS_BIT_SET(l_dhcp_conf->options, NCM_DHCP_GATEWAY))
        {
            l_status = ncm_server_event_global_status_notify_default_route_added(is_v6);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to set default route in global status negotiated by DHCPv%u on the interface \"%s\": %#lx.",
                            (is_v6?6:4),
                            interface_name,
                            l_status));
                goto Error;
            }
        }
        else
        {
            /* Now apply the lease if needed. */
            l_status = ncm_server_dhcp_apply_lease(
                    interface_name,
                    dhcp_changes,
                    l_dhcp_conf->options,
                    is_v6);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR (("Failed to apply the DHCPv%u lease on the interface \"%s\".",
                        (is_v6?6:4), interface_name));
                goto Error;
            }
        }
    }


Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#if 0
SYSTEM_STATUS ncm_server_dhcp_get_status(
        const NCM_IF_Name_t interface_name,
        SYSTEM_STATUS *status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_get_status");

    if (status == NULL)
    {
        NCM_LOG_ERROR(("Invalid parameter: status is NULL."));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        ncm_server_dhcp_conf_t *l_dhcp_conf = NULL;

        NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

        l_dhcp_conf = ncm_server_dhcp_get_conf(
                                    interface_name,
                                    false,
                                    false);
        if (l_dhcp_conf == NULL)
        {
            NCM_LOG_ERROR(("There is no DHCPv4 on the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_EXIST;
        }
        else
        {
            if ((l_dhcp_conf->status & (NCM_DHCP_IS_BOUND|NCM_DHCP_IS_WITHOUT_CABLE)) != 0U)
            {
                *status = NCM_STATUS_OK;
            }
            else /* NCM_DHCP_IS_BINDING | NCM_DHCP_IS_STOPPED */
            {
                *status = NCM_STATUS_EXIST;
            }
        }
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

SYSTEM_STATUS ncm_server_dhcp_release_all(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK, l_ret = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_release_all");

    NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

    while (s_net_dhcp_conf != NULL)
    {
#ifndef DIAG_RELEASE
#ifndef NCM_NO_DIAG_NOTIFY_IP_DISABLED
        /* WILL: disable IP in DIAG */
//        DIAG_SVR_NOTIFY_IP_DISABLED();
#endif /* ! NCM_DOESNOT_NOTIFY_DISABLED_TO_DIAG */
#endif /* DIAG_RELEASE */

        l_ret = ncm_server_dhcp_release_unprotected(s_net_dhcp_conf);
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to release DHCPv%u on the interface \"%s\": %lx.",
                    (s_net_dhcp_conf->is_v6?6:4),
                    s_net_dhcp_conf->interface_name,
                    l_ret));
            l_status = l_ret;
        }
        (void)ncm_server_dhcp_remove_and_free(s_net_dhcp_conf);
    }

    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_dhcp_start_without_cable(
        const NCM_IF_Name_t         interface_name,
        const NCM_IF_HWAddress_t  * interface_hw_address,
        NCM_DHCPFlags_t             dhcp_options,
        bool                        is_v6,
        bool                        is_stateless)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_start_without_cable");

    if (s_dhcp_reg == NULL)
    {
        NCM_LOG_ERROR(("DHCPv%u protocol is not yet registered.", (is_v6?6:4)));
        l_status = NCM_STATUS_UNSUPPORTED_PROTOCOL;
    }
    else
    {
        ncm_server_dhcp_conf_t * l_dhcp_conf = NULL;

        NCM_COMMON_LOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");

        l_dhcp_conf = ncm_server_dhcp_get_conf(
                                interface_name,
                                true,
                                is_v6);
        if (l_dhcp_conf == NULL)
        {
            NCM_LOG_ERROR(("Failed to allocate internal DHCPv%u configuration of the interface \"%s\".",
                        (is_v6?6:4), interface_name));
            l_status = NCM_STATUS_NO_EXIST;
        }
        else
        {
            if (l_dhcp_conf->status == NCM_DHCP_IS_STOPPED)
            {
                if (s_ncm_dhcp_is_init == false)
                {
                    l_status = ncm_server_dhcp_init();
                }
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to initialise DHCPv%u: %#x.",
                                (is_v6?6:4), l_status));
                }

                /* Set the DHCP options we want. */
                ncm_server_dhcp_conf_set_options(
                        l_dhcp_conf,
#ifndef WP1532
                        interface_hw_address,
#endif
                        dhcp_options,
                        is_v6,
                        is_stateless);
            }
            else
            {
                NCM_LOG_WARN(("DHCPv%u on the interface \"%s\" cannot be on BINDING, BOUND or WITHOUT_CABLE state. Release the lease and set the state to STOPPED",
                            (is_v6?6:4),
                            interface_name));
                l_status = ncm_server_dhcp_release_unprotected(l_dhcp_conf);

                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR (("DHCPv%u on the interface \"%s\" passes into STOPPED state but it has not been succesfully released.",
                                (is_v6?6:4),
                                interface_name));
                }
            }
            l_dhcp_conf->status = NCM_DHCP_IS_STOPPED;
        }
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_dhcp_mutex,"s_ncm_dhcp_mutex");
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


void ncm_server_dhcp_set_default_dhcp_option(
        const ncm_server_dhcp_default_conf_t *dhcp_default_conf)
{
    NCM_LOG_FN_ENTRY("ncm_server_dhcp_set_default_dhcp_option");

    memcpy(&s_ncm_server_dhcp_default_conf,
            dhcp_default_conf,
            sizeof(s_ncm_server_dhcp_default_conf));

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


