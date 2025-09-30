#ifndef _NCM_SERVER_DHCP_H
#define _NCM_SERVER_DHCP_H
/*
Copyright (c) NDS Limited 2008-2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <dhcp_api.h>
#include <ncm_dhcp_protocol.h>
#include <ncm_server_main.h>

#define NCM_SERVER_MAX_DHCPOPTION 5U
#define NCM_SERVER_MAX_SENT_DHCPOPTION 4U

#define NCM_SERVER_DHCP_MAX_LENGTH 255U /*<! @brief Maximum length of the DHCP option values */

#define NCM_SERVER_DHCP_FILT_OPT_MAX_NB 3U  /*<! @brief Maximum number of filtered DHCP options */


typedef struct ncm_server_dhcp_option_st
{
    uint8_t opt_code;
    uint8_t opt_length;
    uint8_t   opt_value[NCM_SERVER_DHCP_MAX_LENGTH]; /* !< @brief Could be NULL */
} ncm_server_dhcp_option_t;


typedef struct ncm_server_dhcp_default_conf_st {
    bool    dhcp_send_client_id;
    char dhcp_client_id_value[NCM_SERVER_DHCP_MAX_LENGTH];  /* !< @brief Could be NULL */
    bool    dhcp_send_vendor_id;
    char    dhcp_vendor_id_value[NCM_SERVER_DHCP_MAX_LENGTH];  /* !< @brief If dhcp_send_vendor_id is true, it should not be NULL */
    bool    dhcp_required_encapsulated_vendor_id;

    uint32_t    nb_filtered_options;                        /*<! @brief Number of filtered DHCP options in filtered_options */
    ncm_server_dhcp_option_t    filtered_options[NCM_SERVER_DHCP_FILT_OPT_MAX_NB];
} ncm_server_dhcp_default_conf_t;

#define NCM_SERVER_DHCP_REGISTRATION_IS_VALID( registration ) \
        (registration->init != NULL) && \
        (registration->term != NULL) && \
        (registration->start != NULL) && \
        (registration->release != NULL) && \
        (registration->getOptionValue != NULL) && \
        (registration->getAllOptionValues != NULL) && \
        (registration->setFilter != NULL) && \
        (registration->unsetFilter != NULL)

/* Callback for DHCP */
void NCM_DHCP_CallBack(
        DHCP_Event_t *DHCPEvent,
        void *DHCPContext);

SYSTEM_STATUS ncm_server_dhcp_register(
        NCM_DHCP_Registration_t *registration);

SYSTEM_STATUS ncm_server_dhcp_is_registered(void);

SYSTEM_STATUS ncm_server_dhcp_init(void);

SYSTEM_STATUS ncm_server_dhcp_term(void);

SYSTEM_STATUS ncm_server_dhcp_start(
        const NCM_IF_Name_t         interface_name,
        const NCM_IF_HWAddress_t  * interface_hw_address,
        NCM_DHCPFlags_t             dhcp_options,
        bool                        is_v6,
        bool                        is_stateless);

SYSTEM_STATUS ncm_server_dhcp_restart(
        const NCM_IF_Name_t         interface_name,
        bool                        is_v6);

SYSTEM_STATUS ncm_server_dhcp_start_without_cable(
        const NCM_IF_Name_t         interface_name,
        const NCM_IF_HWAddress_t  * interface_hw_address,
        NCM_DHCPFlags_t             dhcp_options,
        bool                        is_v6,
        bool                        is_stateless);

SYSTEM_STATUS ncm_server_dhcp_pause(
        const NCM_IF_Name_t  interface_name,
        bool                 is_v6);

SYSTEM_STATUS ncm_server_dhcp_release(
        const NCM_IF_Name_t interface_name,
        bool                is_v6);

SYSTEM_STATUS ncm_server_dhcp_is_dhcp_started(
        const NCM_IF_Name_t    interface_name,
        bool                   is_v6,
        bool                 * is_dhcp_started,
        NCM_DHCPFlags_t      * dhcp_options,
        bool                 * is_dhcp_stateless);

SYSTEM_STATUS ncm_server_dhcp_get_options(
        const NCM_IF_Name_t  interface_name,
        NCM_IF_Address_t     * dhcp_address,
        NCM_AddressString_t  dhcp_gateway,
        NCM_AddressString_t  dhcp_dns_addresses_primary,
        NCM_AddressString_t  dhcp_dns_addresses_secondary,
        NCM_AddressString_t  dhcp_dns_addresses_ternary);

SYSTEM_STATUS ncm_server_dhcp6_get_options(
        const NCM_IF_Name_t    interface_name,
        NCM_IF_Address_t     * dhcp6_address,
        NCM_AddressString_t    dhcp6_gateway,
        NCM_AddressString_t    dhcp6_dns_addresses_primary,
        NCM_AddressString_t    dhcp6_dns_addresses_secondary,
        NCM_AddressString_t    dhcp6_dns_addresses_ternary);

void ncm_server_dhcp_unregister(void);

SYSTEM_STATUS ncm_server_dhcp_callback(
        const NCM_IF_Name_t interface_name,
        SYSTEM_STATUS result,
        uint32_t    dhcp_changes,
        bool is_v6);

#if 0
SYSTEM_STATUS ncm_server_dhcp_get_status(
        const NCM_IF_Name_t interface_name,
        SYSTEM_STATUS *status);
#endif

SYSTEM_STATUS ncm_server_dhcp_release_all(void);

void ncm_server_dhcp_set_default_dhcp_option(
        const ncm_server_dhcp_default_conf_t *dhcp_default_conf);
#endif /* _NCM_SERVER_DHCP_H */
