/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2011-2012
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
#include <errno.h>

#include <nds/xnet.h>

#include <ncm_server_xnet_dns.h>
#include <ncm_server_main.h>
#include <ncm_server_dns.h>
#include <ncm_common.h>


/***************************************************************************
 *          Macros
 ***************************************************************************/



/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_dns_set_servers(
        const struct sockaddr_storage * dnsAddresses,
        uint8_t                         numAddresses)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    int32_t         l_ret = 0;
    uint32_t        l_i;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_dns_set_servers");
    NCM_COMMON_ASSERT( ((numAddresses == 0) || (NULL != dnsAddresses)) );


    NCM_LOG_INFO(("Set %u DNS servers%c", numAddresses, (numAddresses == 0U ? '.' : ':')));
    for (l_i = 0U; l_i < numAddresses; l_i++) {
        NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(&dnsAddresses[l_i], 0U, INFO);
    }

    l_ret = xnet_dns_set_servers(
            dnsAddresses,
            numAddresses);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Failed to set DNS servers."));

        l_status = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_dns_get_servers(
        const struct sockaddr_storage * dnsAddress,
        uint8_t                         numAddresses,
        uint8_t                       * numAddressesReturned)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_dns_get_servers");
    NCM_COMMON_ASSERT( NULL != dnsAddress );

    NCM_LOG_ERROR(("NOT YET IMPLEMENTED !"));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Public functions - Events
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_dns_updated_cb(
        XNetDNSEvent   * dnsEvent)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    struct sockaddr_storage *l_dnsAddress = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_dns_updated_cb");

    NCM_COMMON_ASSERT( dnsEvent != NULL );

    l_dnsAddress = &dnsEvent->address;

    NCM_LOG_INFO(("DNS address has been updated:"));
    NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(l_dnsAddress, 0U, INFO);

    ncm_server_main_dns_updated_cb(l_dnsAddress);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_xnet_autoconf_dns_received_ex_cb(
        XNetDNSEventEx   * dnsEventEx)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    NCM_DNSEntryTab_tp  l_dnsEntry = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_autoconf_dns_received_ex_cb");

    NCM_COMMON_ASSERT( dnsEventEx != NULL );

    l_dnsEntry = (NCM_DNSEntryTab_tp) &dnsEventEx->DNSEntry[0];

    NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(&dnsEventEx->DNSEntry[0].address,0,INFO);
    NCM_LOG_INFO(("Lifetime :%i",dnsEventEx->DNSEntry[0].lifetime));
    NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(&dnsEventEx->DNSEntry[1].address,0,INFO);
    NCM_LOG_INFO(("Lifetime :%i",dnsEventEx->DNSEntry[1].lifetime));
    NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(&dnsEventEx->DNSEntry[2].address,0,INFO);
    NCM_LOG_INFO(("Lifetime :%i",dnsEventEx->DNSEntry[2].lifetime));
    NCM_LOG_INFO(("DNS address list has been updated:"));

    ncm_server_autoconf_dns_received_ex_server(l_dnsEntry,
    		dnsEventEx->dnsEntryCount);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_autoconf_dns_received_cb(
        XNetDNSEvent   * dnsEvent)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    struct sockaddr_storage *l_dnsAddress = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_autoconf_dns_received_cb");

    NCM_COMMON_ASSERT( dnsEvent != NULL );

    l_dnsAddress = &dnsEvent->address;

    NCM_LOG_INFO(("Received DNS address from autoconf:"));
    NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(l_dnsAddress, 0U, INFO);

    ncm_server_main_autoconf_dns_received_cb(l_dnsAddress);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


