#ifndef _NCM_SERVER_XNET_DNS_H_
#define _NCM_SERVER_XNET_DNS_H_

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


#ifdef __cplusplus
extern "C" {
#endif


/**************************/
/*        Include         */
/**************************/
#include <nds/xnet.h>
#include <ncm_network_config.h>



/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_dns_set_servers(
        const struct sockaddr_storage * dnsAddresses,
        uint8_t                         numAddresses);


SYSTEM_STATUS ncm_server_xnet_dns_get_servers(
        const struct sockaddr_storage * dnsAddresses,
        uint8_t                         numAddresses,
        uint8_t                       * numAddressesReturned);


/***************************************************************************
 *          Functions - Events
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_dns_updated_cb(
        XNetDNSEvent   * dnsEvent);


SYSTEM_STATUS ncm_server_xnet_autoconf_dns_received_cb(
        XNetDNSEvent   * dnsEvent);


SYSTEM_STATUS ncm_server_xnet_autoconf_dns_received_ex_cb(
        XNetDNSEventEx   * dnsEventEx);

#ifdef __cplusplus
}
#endif


#endif /* _NCM_SERVER_XNET_DNS_H_ */
