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

#ifndef _NCM_SERVER_DNS_H_
#define _NCM_SERVER_DNS_H_

#include <ncm_server_util.h>


#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_SERVER_DNS
 * @{
 */


/**************************/
/*        Include         */
/**************************/


/***************************************************************************
 *          Defines
 ***************************************************************************/

#if 0
#define NCM_DNS_ADDRESS_PRIORITY_UNDEFINED  0U
#define NCM_ADDRESS_PRIMARY             1U
#define NCM_ADDRESS_SECONDARY           2U
#define NCM_ADDRESS_TERNARY             3U
#endif

#define NCM_DNS_PRIORITY_IPv6_STATEFULL_PRIORITY    0U
#define NCM_DNS_PRIORITY_IPv6_STATELESS_PRIORITY    1U
#define NCM_DNS_PRIORITY_IPv4_PRIORITY              2U

#define NCM_MAX_DNS_ENTRIES 3U

/* WP 1562.1 begin*/
#define DNSENTRY_TAB_SIZE 3
/* WP 1562.1 end*/

/***************************************************************************
 *          Enums
 ***************************************************************************/



/***************************************************************************
 *          Functions
 ***************************************************************************/


/***************************************************************************
 *          Structures
 ***************************************************************************/


/***************************************************************************
 *          Functions
 ***************************************************************************/

/*SYSTEM_STATUS ncm_server_dns_add_servers(
        const struct sockaddr_storage * dnsAddresses,
        uint8_t                         numAddresses);


SYSTEM_STATUS ncm_server_dns_get_servers(
        const struct sockaddr_storage * dnsAddresses,
        uint8_t                         numAddresses,
        uint8_t                       * numAddressesReturned);*/


SYSTEM_STATUS ncm_server_dns_set_priority(uint8_t priority_value);


SYSTEM_STATUS ncm_server_dns_del_server_by_addressing_type(uint8_t         addressingType);

SYSTEM_STATUS ncm_server_dns_del_server_dhcp_by_addressing_family(sa_family_t address_family);

SYSTEM_STATUS ncm_server_dns_del_server_by_addressing_family(sa_family_t addressing_family);

SYSTEM_STATUS ncm_server_dns_get_servers(
            const struct sockaddr_storage * dnsAddresses,
            uint8_t                       * numAddresses);

SYSTEM_STATUS ncm_server_dns_add_server(
        const struct sockaddr_storage * dnsAddress,
        NCM_IF_AddressingType_t         addressingType,
        uint8_t                         number_of_addresses);

#if 0
SYSTEM_STATUS ncm_server_dns_del_all_servers(void);
SYSTEM_STATUS ncm_server_dns_delete_server(
        const struct sockaddr_storage * dnsAddress,
        NCM_IF_AddressingType_t         addressingType);
SYSTEM_STATUS ncm_server_dns_add_server(
        const struct sockaddr_storage * dnsAddress,
        NCM_IF_AddressingType_t         addressingType,
        uint8_t                         Address_priority);
void ncm_server_dns_fill_address(struct sockaddr_storage *set_dnsAddresses,
                            uint8_t *address_count,
                            uint8_t *family_address_count,
                            uint8_t addressing_type,
                            uint8_t addressing_type_count,
                            bool is_v6);
uint16_t ncm_server_dns_get_list_type(bool is_v6 , NCM_IF_AddressingType_t addressingType);
SYSTEMUTIL_DLIST_List_t * ncm_server_dns_get_list(uint8_t created_list_flag);

bool ncm_server_dns_update_list_type(SYSTEMUTIL_DLIST_List_t *s_dns_list, uint16_t created_list_flag);
SYSTEM_STATUS ncm_server_dns_delete_server(uint8_t addressing_type);
bool ncm_server_dns_last_dns_change_applied(void);
SYSTEM_STATUS ncm_server_dns_set_server();
void ncm_server_dns_set_IP_priority(sa_family_t IP_family);

void ncm_server_dns_set_addressingType_priority(uint8_t type_priority1,
                                           uint8_t number_type_priority1,
                                           uint8_t type_priority2,
                                           uint8_t number_type_priority2,
                                           uint8_t type_priority3,
                                           uint8_t number_type_priority3,
                                           uint8_t type_priority4,
                                           uint8_t number_type_priority4
                                          );
SYSTEM_STATUS ncm_server_dns_delete_address(uint8_t addressing_type ,bool is_v6);
SYSTEM_STATUS ncm_server_dns_delete_server_by_addressingType(
        sa_family_t addressingType);

SYSTEM_STATUS ncm_server_dns_delete_server_by_IP_family_type(
        sa_family_t IP_family);

#endif


typedef SYSTEM_STATUS (*ncm_server_dns_servers_process_func_t) (
        uint32_t                    index,
        struct sockaddr_storage   * dnsAddress,
        void                      * user_ctx);

SYSTEM_STATUS ncm_server_dns_servers_process(
        ncm_server_dns_servers_process_func_t   func,
        void                                  * user_ctx,
        uint32_t                                filter);

/* WP 1562.1 begin */
/*!
 * @struct DNSEntry_t
 * @brief for local use,  with event type
 */
typedef struct
{
    struct sockaddr_storage address;
    uint32_t lifetime;
} NCM_DNSEntry_t, *NCM_DNSEntry_tp;


typedef NCM_DNSEntry_t NCM_DNSEntryTab_t[DNSENTRY_TAB_SIZE];
typedef NCM_DNSEntryTab_t *NCM_DNSEntryTab_tp;

SYSTEM_STATUS ncm_server_autoconf_dns_received_ex_server(
        NCM_DNSEntryTab_tp newDnsAddresses, uint8_t nbDnsAdd);

/* WP 1562.1 end */


/*! @} */ /* NCM_SERVER_DNS */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_DNS_H_ */
