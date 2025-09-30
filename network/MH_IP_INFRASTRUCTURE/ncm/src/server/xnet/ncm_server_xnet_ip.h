#ifndef _NCM_SERVER_XNET_IP_H_
#define _NCM_SERVER_XNET_IP_H_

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
#include <string.h>
#include <errno.h>

#include <nds/xnet.h>
#include <ncm_network_config.h>



/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_ip_add_address(
        ncm_server_interface_status     * interface_status,
        const ncm_server_conf_address_t * ifAddressConf,
        const SYSTEMUTIL_CTX_Context    * ctx);


SYSTEM_STATUS ncm_server_xnet_ip_del_address(
        ncm_server_interface_status     * interface_status,
        const ncm_server_conf_address_t * ifAddressConf);


SYSTEM_STATUS ncm_server_xnet_ip_address_list_refresh_from_kernel(
        ncm_server_conf_address_list_t * address_status_list,
        const NCM_IF_Name_t              ifName,
        SYSTEMUTIL_CTX_Context           ctx);


SYSTEM_STATUS ncm_server_xnet_ip_autoconf_enable(
        const ncm_server_interface_status * interface_status,
        NCM_IP_AUTOCONF_Options_t           autoconf_options);


SYSTEM_STATUS ncm_server_xnet_ip_autoconf_disable(
        const ncm_server_interface_status * interface_status);


SYSTEM_STATUS ncm_server_xnet_ip_autoconf_is_enabled(
        const ncm_server_interface_status * interface_status,
        bool                              * is_enabled);


SYSTEM_STATUS ncm_server_xnet_ip_del_all_addresses_filter(
        ncm_server_interface_status       * interface_status,
        uint32_t                            filter);


/*! @brief  Initialize the IP layer of the interface. */
SYSTEM_STATUS ncm_server_xnet_ip_init(
        ncm_server_interface_status * interface_status);


/*! @brief  Unitialize the IP layer of the interface. */
SYSTEM_STATUS ncm_server_xnet_ip_uninit(
        ncm_server_interface_status * interface_status);


/***************************************************************************
 *          Functions - Events
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_ip_address_added_cb(
        XNetIPAddressEvent    * event,
        SYSTEMUTIL_CTX_Context  ctx);

SYSTEM_STATUS ncm_server_xnet_ip_address_deleted_cb(
        XNetIPAddressEvent    * event);

SYSTEM_STATUS ncm_server_xnet_ip_address_params_modified_cb(
        XNetIPAddressEvent    * event);

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_XNET_IP_H_ */
