#ifndef _NCM_SERVER_CONF_WIFI_H_
#define _NCM_SERVER_CONF_WIFI_H_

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


#include <ncm_server_interface.h>
#include <ncm_wifi.h>


SYSTEM_STATUS ncm_server_conf_wifi_set_sta_connection_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_AP_t               * AP,
        const NCM_Wifi_Connect_t          * connectionKey,
        SYSTEMUTIL_CTX_Context              ctx);


SYSTEM_STATUS ncm_server_conf_wifi_get_sta_connection_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_AP_t                       * AP,
        NCM_Wifi_Connect_t                * connectionKey);


SYSTEM_STATUS ncm_server_conf_wifi_set_connection_passphrase(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_Passphrase_t         passphrase,
        SYSTEMUTIL_CTX_Context              ctx);


SYSTEM_STATUS ncm_server_conf_wifi_get_connection_passphrase(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_Passphrase_t               passphrase);


SYSTEM_STATUS ncm_server_conf_wifi_ap_set_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_AP_Config_t        * ap_config,
        SYSTEMUTIL_CTX_Context              ctx);


SYSTEM_STATUS ncm_server_conf_wifi_ap_get_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_Wifi_AP_Config_t                * wifi_ap_config);


void ncm_server_conf_wifi_sta_delete_config(
        ncm_server_interface              * interface_config);


void ncm_server_conf_wifi_ap_delete_config(
        ncm_server_interface              * interface_config);


void ncm_server_conf_wifi_interface_delete_config(
        ncm_server_interface              * interface_config);


SYSTEM_STATUS ncm_server_conf_wifi_copy_config(
        ncm_server_interface              * dst_interface_config,
        const ncm_server_interface        * src_interface_config);


SYSTEM_STATUS ncm_server_conf_wifi_apply(
        ncm_server_interface_status_list_t statusInterfaceList,
        ncm_server_interface_config_list_t currentInterfaceConfigList,
        ncm_server_interface_config_list_t interfaceConfigToApplyList);


SYSTEM_STATUS ncm_server_conf_wifi_sta_and_ap_append_interface(
        ncm_server_interface_status_list_t      interface_status_list,
        ncm_server_interface_config_list_t    * interface_config_list,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx);


SYSTEM_STATUS ncm_server_conf_wifi_append_interface(
        ncm_server_interface_status_list_t      interface_status_list,
        ncm_server_interface_config_list_t    * interface_config_list,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx);


SYSTEM_STATUS ncm_server_conf_wifi_remove_interface(
        ncm_server_interface_status_list_t      interface_status_list,
        ncm_server_interface_config_list_t    * interface_config_list,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx);

#ifdef NCM_UNUSED_CODE
SYSTEM_STATUS ncm_server_conf_wifi_interface_set_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_Wifi_Interface_Config_t    * wifi_interface_config,
        SYSTEMUTIL_CTX_Context              ctx);

SYSTEM_STATUS ncm_server_conf_wifi_interface_get_config(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                    interface_name,
        NCM_Wifi_Interface_Config_t          * wifi_interface_config);
#endif

SYSTEM_STATUS ncm_server_conf_wifi_set_interface_power_state(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const uint32_t        power_state,
        SYSTEMUTIL_CTX_Context              ctx);

SYSTEM_STATUS ncm_server_conf_wifi_get_interface_power_state(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        uint32_t                                  * power_state);
        
#endif /* _NCM_SERVER_CONF_WIFI_H_ */
