#ifndef _NCM_SERVER_CONF_IP_H_
#define _NCM_SERVER_CONF_IP_H_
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


/*!
 * @addtogroup  NCM_SERVER_IP
 * @{
 */


/**************************/
/*        Include         */
/**************************/

#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */

#include <ncm_server_interface.h>




/***************************************************************************
 *          Defines
 ***************************************************************************/

/*! @brief Autoconf will not parse the prefix info, it will only configure the default gateway.. */
#define NCM_IP_AUTOCONF_OPTION_IGNORE_PREFIX    (0x00000002U)


/***************************************************************************
 *          Enums
 ***************************************************************************/



/***************************************************************************
 *          Functions
 ***************************************************************************/


#define ncm_server_conf_ip_is_address_static   ncm_server_conf_address_is_static


#if 0
/*! @brief  Create an address configuration on this interface.
 * The allocated handled is returned.
 */
SYSTEM_STATUS ncm_server_conf_ip_create_address_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        const NCM_IF_Address_t            * ifAddress,
        NCM_IP_AddressHandle_t            * ifAddressHandle,
        SYSTEMUTIL_CTX_Context              ctx);

/*! @brief  Create an address configuration on this interface, based on a prefix.
 * The allocated handled is returned.
 */
SYSTEM_STATUS ncm_server_conf_ip_create_address_handle_by_prefix(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        const NCM_IF_Address_t            * ifPrefix,
        NCM_IP_AddressHandle_t            * ifAddressHandle,
        SYSTEMUTIL_CTX_Context              ctx);
#else
/*! @brief  Create an address configuration on this interface.
 * The allocated handle is returned.
 */
SYSTEM_STATUS ncm_server_conf_ip_create_address_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        NCM_IF_AddressingType_t             addressingType,
        NCM_IP_AddressHandle_t            * ifAddressHandle,
        SYSTEMUTIL_CTX_Context              ctx);
#endif


/*! @brief  Delete the address from its handle. */
SYSTEM_STATUS ncm_server_conf_ip_del_address_by_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        NCM_IP_AddressHandle_t              ifAddressHandle);


/*! @brief  Set the address value corresponding to the handle. */
SYSTEM_STATUS ncm_server_conf_ip_set_address_by_handle(
        ncm_server_interface_config_list_t      ifConfigList,
        NCM_IP_AddressHandle_t                  ifAddressHandle,
        const struct sockaddr_storage         * ifAddress,
        uint8_t                                 prefixLength);


/*! @brief  Set the address configuration on this handle, based on a prefix. */
SYSTEM_STATUS ncm_server_conf_ip_set_address_by_prefix_by_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        ncm_server_interface_status_list_t  ifStatusList,
        NCM_IP_AddressHandle_t              ifAddressHandle,
        const struct sockaddr_storage     * ifPrefix,
        uint8_t                             prefixLength);



/*! @brief  Return the address from its handle. */
SYSTEM_STATUS ncm_server_conf_ip_get_address_by_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        NCM_IP_AddressHandle_t              ifAddressHandle,
        NCM_IF_Address_t                  * ifAddress);


/*! @brief  Return the addressing type of the address from its handle. */
SYSTEM_STATUS ncm_server_conf_ip_get_address_addr_type(
        ncm_server_interface_config_list_t  ifConfigList,
        NCM_IP_AddressHandle_t              ifAddressHandle,
        NCM_IF_AddressingType_t           * ifAddressAddressingType);


/*! @brief  Return the current state of the address from its handle. */
SYSTEM_STATUS ncm_server_conf_ip_get_address_state(
        ncm_server_interface_config_list_t  ifConfigList,
        NCM_IP_AddressHandle_t              ifAddressHandle,
        NCM_IP_AddressState_t             * ifAddressState);


/*! @brief  Return the current and configured lifetimes the address from its handle. */
SYSTEM_STATUS ncm_server_conf_ip_get_address_lifetime(
        ncm_server_interface_config_list_t  ifConfigList,
        NCM_IP_AddressHandle_t    ifAddressHandle,
        NCM_Time_t              * preferredLifetime,
        NCM_Time_t              * validLifetime);


/*! @brief  Return the list of addresses of an interface.
 * Temporary needed for processing the list during IPC messages.
 */
SYSTEM_STATUS ncm_server_conf_ip_get_addresses_list(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        SYSTEMUTIL_DLIST_List_t           * addressList);


/*! @brief  Enable the autoconf on this interface and set the options. */
SYSTEM_STATUS ncm_server_conf_ip_enable_autoconf(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        NCM_IP_AUTOCONF_Options_t           options,
        uint32_t                          * confStateFlags);


/*! @brief  Disable the autoconf on this interface. */
SYSTEM_STATUS ncm_server_conf_ip_disable_autoconf(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        uint32_t                          * confStateFlags);


/*! @brief  Get the autoconf options on this interface. */
SYSTEM_STATUS ncm_server_conf_ip_get_autoconf_options(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        NCM_IP_AUTOCONF_Options_t         * options);


/*! @brief  Copy the interfaces IP configurations. */
SYSTEM_STATUS ncm_server_conf_ip_copy(
        ncm_server_interface              * dst_interface_config,
        const ncm_server_interface        * src_interface_config);


/*! @brief  Apply the autoconf disabling on the interfaces. */
SYSTEM_STATUS ncm_server_conf_ip_autoconf_apply_disable(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list);


/*! @brief  Apply the autoconf enabling on the interfaces. */
SYSTEM_STATUS ncm_server_conf_ip_autoconf_apply_enable(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list);



/***************************************************************************
 *          Private functions exposed for testing
 ***************************************************************************/

bool ncm_server_conf_autoconf_has_changed_to_disabled(
        ncm_server_interface  * old_ifconfig,
        ncm_server_interface  * new_ifconfig);

bool ncm_server_conf_autoconf_has_changed_to_enabled(
        ncm_server_interface  * old_ifconfig,
        ncm_server_interface  * new_ifconfig);


/*! @} */ /* NCM_SERVER_IP */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_CONF_IP_H_ */
