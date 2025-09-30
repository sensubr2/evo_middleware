#ifndef _NCM_SERVER_CONF_DHCP_ALG_H_
#define _NCM_SERVER_CONF_DHCP_ALG_H_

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


#include <ncm_dhcp_alg.h>


#define NCM_SERVER_CONF_RENEW_DHCP_LEASES_TIMEOUT_MS    145000


SYSTEM_STATUS ncm_server_conf_dhcp_alg_set_config(
        ncm_server_interface_config_list_t  interface_config_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_DHCP_ALG_Config_t       * config,
        SYSTEMUTIL_CTX_Context              ctx);


SYSTEM_STATUS ncm_server_conf_dhcp_alg_get_config(
        ncm_server_interface_status_list_t  interface_status_list,
        ncm_server_interface_config_list_t  interface_config_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_DHCP_ALG_Config_t             * config);


SYSTEM_STATUS ncm_server_conf_dhcp_alg_apply(
        ncm_server_interface_status_list_t  interface_status_list,
        ncm_server_interface_config_list_t  old_interface_config_list,
        ncm_server_interface_config_list_t  new_interface_config_list,
        bool                                *has_changed);


SYSTEM_STATUS ncm_server_conf_dhcp_alg_copy_config(
        ncm_server_interface              * dst_interface_config,
        const ncm_server_interface        * src_interface_config);


SYSTEM_STATUS ncm_server_conf_dhcp_alg_delete_config(
        ncm_server_interface              * interface_config);


SYSTEM_STATUS ncm_server_conf_dhcp_alg_append_interface(
        ncm_server_interface_status_list_t      interface_status_list,
        ncm_server_interface_config_list_t    * interface_config_list,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx);


#endif /* _NCM_SERVER_CONF_DHCP_ALG_H_ */
