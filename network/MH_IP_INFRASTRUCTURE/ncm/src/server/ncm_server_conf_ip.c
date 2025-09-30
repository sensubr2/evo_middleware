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

/**************************/
/*        Include         */
/**************************/
#include <string.h>


#include <ncm_server_conf_ip.h>

#include <ncm_server_util.h>
#include <ncm_server_interface.h>
#include <ncm_server_address.h>
#include <ncm_network_config.h>
#include <ncm_server_ip.h>
#include <ncm_server_route.h>


/***************************************************************************
 *          Macros
 ***************************************************************************/

/*! @brief  Check if the interface config list is initialized. */
#define NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList)                          \
    do {                                                                    \
        if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == ifConfigList)            \
        {                                                                   \
            NCM_LOG_INFO(("No interface configuration available."));        \
            l_status = NCM_STATUS_NO_EXIST;                                 \
            goto Error;                                                     \
        }                                                                   \
    } while (0)


/*#define NCM_IF_CHECK_HANDLE_GOTO_ERROR(portMappingHandle)                   \
    do {                                                                    \
        if ((NULL == portMappingHandle)                                     \
            || (NCM_PORT_MAPPING_INVALID_HANDLE == portMappingHandle)       \
        {                                                                   \
            NCM_LOG_ERROR(("Invalid Port Mapping handle."));                \
            l_status = NCM_STATUS_NO_EXIST;                                 \
            goto Error;                                                     \
        }                                                                   \
    } while (0)*/

/*! @brief  This macro retrieve the address and corresponding
 * interface from the address handle. */
#define NCM_SERVER_CONF_IP_GET_ADDRESS_BY_HANDLE_GOTO_ERROR( address_conf, interface, ifConfigList, ifAddressHandle)    \
    do {                                                                    \
        address_conf = ncm_server_conf_ip_search_address_by_handle(         \
                    ifConfigList,                                           \
                    ifAddressHandle,                                        \
                    &interface);                                            \
        if (NULL == l_address_conf)                                         \
        {                                                                   \
            /*NCM_LOG_ERROR(("No address with handle %#x was found.",         \
                    ifAddressHandle));*/                                      \
            l_status = NCM_STATUS_NO_EXIST;                                 \
            goto Error;                                                     \
        }                                                                   \
    } while (0)


/***************************************************************************
 *          Private functions
 ***************************************************************************/


/*! @brief  Search an address config in an interface config list from its handle.
 * This also return the interface config where the address was found.
 */
static ncm_server_conf_address_t *ncm_server_conf_ip_search_address_by_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        NCM_IP_AddressHandle_t              ifAddressHandle,
        ncm_server_interface             ** ifConfig)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;
    ncm_server_interface      * l_ifconfig = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_ifconfig_node;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_search_address_by_handle");

    if (ifConfigList == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        NCM_LOG_ERROR(("The interface config list is not initialized!"));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    /* On each interface config in the list, search for the corresponding address handle. */
    for(l_ifconfig_node = SYSTEMUTIL_DLIST_First(ifConfigList);
        l_ifconfig_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        l_ifconfig_node = SYSTEMUTIL_DLIST_Next(ifConfigList, l_ifconfig_node))
    {
        l_ifconfig = SYSTEMUTIL_DLIST_NodeGet(l_ifconfig_node);

        l_address_conf = ncm_server_conf_address_search_by_handle(
                l_ifconfig->AddressList,
                ifAddressHandle);

        if (NULL != l_address_conf) {
            NCM_LOG_INFO(("The address with handle %#x is found on interface \"%s\".",
                    ifAddressHandle,
                    l_ifconfig->Name));
            break;
        }
    }

Error:
    /* Return the interface config. */
    *ifConfig = l_ifconfig;

    NCM_LOG_FN_EXIT(l_address_conf);
    return l_address_conf;
}


/*! @brief  Create an address from a prefix. */
static SYSTEM_STATUS ncm_server_conf_ip_create_address_by_prefix(
        const struct sockaddr_storage * ifPrefix,
        const NCM_IF_HWAddress_t      * ifHWAddress,
        struct sockaddr_storage       * ifAddress)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct sockaddr_in6 *l_sin6 = (struct sockaddr_in6 *)(void *)ifAddress;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_create_address_by_prefix");

    NCM_COMMON_ASSERT( NULL != ifPrefix );
    NCM_COMMON_ASSERT( NULL != ifAddress );
    NCM_COMMON_ASSERT( NULL != ifHWAddress );

    memcpy(ifAddress, ifPrefix, sizeof(*ifAddress));

    if (NCM_IF_HW_ADDR_TYPE_ETHERNET == ifHWAddress->addressType)
    {
        l_sin6->sin6_addr.s6_addr[8] = (ifHWAddress->address.ethernet[0] ^ 0x02U);
        l_sin6->sin6_addr.s6_addr[9] = ifHWAddress->address.ethernet[1];
        l_sin6->sin6_addr.s6_addr[10] = ifHWAddress->address.ethernet[2];
        l_sin6->sin6_addr.s6_addr[11] = 0xFFU;
        l_sin6->sin6_addr.s6_addr[12] = 0xFEU;
        l_sin6->sin6_addr.s6_addr[13] = ifHWAddress->address.ethernet[3];
        l_sin6->sin6_addr.s6_addr[14] = ifHWAddress->address.ethernet[4];
        l_sin6->sin6_addr.s6_addr[15] = ifHWAddress->address.ethernet[5];
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Return true if the new autoconf config is now disabled or has changed since the old one.
 * Note: this function is made public to be tested.
 */
bool ncm_server_conf_autoconf_has_changed_to_disabled(
        ncm_server_interface  * old_ifconfig,
        ncm_server_interface  * new_ifconfig)
{
    bool l_has_changed = false;

    /* If there is no old config, we don't want to apply the disable process.
     * Indeed, we suppose no change is needed on this interface, as it appeared
     * after the conf creation, and we never applied an IPv6 config on it.
     */
    if (NULL != old_ifconfig)
    {
        if (old_ifconfig->is_autoconf_enabled &&
            (!new_ifconfig->is_autoconf_enabled ||
            (old_ifconfig->autoconf_options != new_ifconfig->autoconf_options)))
        {
            l_has_changed = true;
        }
    }
    return l_has_changed;
}


/*! @brief  Return true if the new autoconf config is now enabled or has changed since the old one.
 * Note: this function is made public to be tested.
 */
bool ncm_server_conf_autoconf_has_changed_to_enabled(
        ncm_server_interface  * old_ifconfig,
        ncm_server_interface  * new_ifconfig)
{
    bool l_has_changed = false;

    /* If there is no old conf, we assume IPv6 was not activated. */
    if (NULL == old_ifconfig)
    {
        l_has_changed = new_ifconfig->is_autoconf_enabled;
    }
    else if (new_ifconfig->is_autoconf_enabled &&
        (!old_ifconfig->is_autoconf_enabled ||
        (old_ifconfig->autoconf_options != new_ifconfig->autoconf_options)))
    {
        l_has_changed = true;
    }
    else
    {
        /* MISRA */
    }

    return l_has_changed;
}


/*! @brief  Processing function called for the "new" interface config list,
 * which will compare the added and changed autoconf config with the "old" list. */
static SYSTEM_STATUS ncm_server_conf_autoconf_apply_disable_process_func(
        SYSTEMUTIL_DLIST_List_t new_list,
        SYSTEMUTIL_DLIST_List_t old_list,
        void * new_data,
        void * context)
{
    SYSTEM_STATUS                       l_status = NCM_STATUS_OK;
    ncm_server_interface_status_list_t  l_interface_status_list = context;
    ncm_server_interface_config_list_t  l_old_ifconfig_list =  old_list;
    ncm_server_interface              * l_new_ifconfig = new_data;
    ncm_server_interface              * l_old_ifconfig = NULL;
    NCM_IF_AccessMethod_t               l_accessMethod;

    NCM_LOG_FN_ENTRY("ncm_server_conf_autoconf_apply_disable_process_func");
    NCM_COMMON_ASSERT(NULL != l_new_ifconfig);
    NCM_COMMON_UNUSED_PARAM(new_list);


    /* If this is a remote interface, exit without error. */
    l_status = ncm_server_interface_get_access_method(
            l_interface_status_list,
            l_new_ifconfig->Name,
            &l_accessMethod);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("Failed to get the access method of interface \"%s\": %#x.",
                l_new_ifconfig->Name, l_status));
        l_status = NCM_STATUS_OK;
        goto Error;
    }
    if (NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(l_accessMethod))
    {
        NCM_LOG_INFO(("Interface \"%s\" is remotely managed.",
                l_new_ifconfig->Name));
        l_status = NCM_STATUS_OK;
        goto Error;
    }


#if 0
    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(
            l_old_ifconfig,
            l_old_ifconfig_list,
            l_new_ifconfig->Name);

    /* Apply autoconf disable change. */
    if (l_old_ifconfig->is_autoconf_enabled &&
            (!l_new_ifconfig->is_autoconf_enabled ||
            (l_old_ifconfig->autoconf_options != l_new_ifconfig->autoconf_options)))
    {
        NCM_LOG_INFO(("new_interface->is_autoconf_enabled: %d  current_interface->is_autoconf_enabled: %d  "
                "new_interface->autoconf_options: %x    current_interface->autoconf_options: %x",
                l_new_ifconfig->is_autoconf_enabled,
                l_old_ifconfig->is_autoconf_enabled,
                l_new_ifconfig->autoconf_options,
                l_old_ifconfig->autoconf_options));
#else
    l_old_ifconfig = NCM_Find_interface_by_name(
            l_old_ifconfig_list,
            l_new_ifconfig->Name);

    /* Apply autoconf disable change. */
    if (ncm_server_conf_autoconf_has_changed_to_disabled(l_old_ifconfig, l_new_ifconfig))
    {
        NCM_LOG_INFO(("new_interface->is_autoconf_enabled: %d  new_interface->autoconf_options: %x",
                l_new_ifconfig->is_autoconf_enabled,
                l_new_ifconfig->autoconf_options));
#endif

        l_status = ncm_server_ip_autoconf_disable(
                l_interface_status_list,
                l_new_ifconfig->Name);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to disable autoconf on interface \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
            goto Error;
        }

        /* Remove all routes obtained by autoconf. */
        l_status = ncm_server_route_del_all(
                (NCM_FILTER_IPV6_ENTRIES | NCM_FILTER_AUTO_IP_ENTRIES));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to remove the routes obtained by autoconf on \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
        }

        /* Remove all addresses obtained by autoconf. */
        l_status = ncm_server_ip_del_all_addresses_filter(
                l_interface_status_list,
                l_new_ifconfig->Name,
                (NCM_FILTER_IPV6_ENTRIES | NCM_FILTER_AUTO_IP_ENTRIES));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to remove the IP addresses obtained by autoconf on \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Processing function called for the "new" interface config list,
 * which will compare the added and changed autoconf config with the "old" list. */
static SYSTEM_STATUS ncm_server_conf_ip_autoconf_apply_enable_process_func(
        SYSTEMUTIL_DLIST_List_t new_list,
        SYSTEMUTIL_DLIST_List_t old_list,
        void * new_data,
        void * context)
{
    SYSTEM_STATUS                       l_status = NCM_STATUS_OK;
    ncm_server_interface_status_list_t  l_interface_status_list = context;
    ncm_server_interface_config_list_t  l_old_ifconfig_list =  old_list;
    ncm_server_interface              * l_new_ifconfig = new_data;
    ncm_server_interface              * l_old_ifconfig = NULL;
    NCM_IF_AccessMethod_t               l_accessMethod;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_autoconf_apply_enable_process_func");
    NCM_COMMON_ASSERT(NULL != l_old_ifconfig_list);
    NCM_COMMON_ASSERT(NULL != l_interface_status_list);
    NCM_COMMON_ASSERT(NULL != l_new_ifconfig);
    NCM_COMMON_UNUSED_PARAM(new_list);


    /* If this is a remote interface, exit without error. */
    l_status = ncm_server_interface_get_access_method(
            l_interface_status_list,
            l_new_ifconfig->Name,
            &l_accessMethod);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("Failed to get the access method of interface \"%s\": %#x.",
                l_new_ifconfig->Name, l_status));
        l_status = NCM_STATUS_OK;
        goto Error;
    }
    if (NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(l_accessMethod))
    {
        NCM_LOG_INFO(("Interface \"%s\" is remotely managed.",
                l_new_ifconfig->Name));
        l_status = NCM_STATUS_OK;
        goto Error;
    }


#if 0
    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(
            l_old_ifconfig,
            l_old_ifconfig_list,
            l_new_ifconfig->Name);

    /* Apply autoconf enable change. */
    if (l_new_ifconfig->is_autoconf_enabled &&
            (!l_old_ifconfig->is_autoconf_enabled ||
            (l_old_ifconfig->autoconf_options != l_new_ifconfig->autoconf_options)))
    {
        NCM_LOG_INFO(("new_interface->is_autoconf_enabled: %d  current_interface->is_autoconf_enabled: %d  "
                "new_interface->autoconf_options: %x    current_interface->autoconf_options: %x",
                l_new_ifconfig->is_autoconf_enabled,
                l_old_ifconfig->is_autoconf_enabled,
                l_new_ifconfig->autoconf_options,
                l_old_ifconfig->autoconf_options));
#else
    l_old_ifconfig = NCM_Find_interface_by_name(
                l_old_ifconfig_list,
                l_new_ifconfig->Name);

    /* Apply autoconf enable change. */
    if (ncm_server_conf_autoconf_has_changed_to_enabled(l_old_ifconfig, l_new_ifconfig))
    {
        NCM_LOG_INFO(("new_interface->is_autoconf_enabled: %d  new_interface->autoconf_options: %x",
                l_new_ifconfig->is_autoconf_enabled,
                l_new_ifconfig->autoconf_options));
#endif

        l_status = ncm_server_ip_autoconf_enable(
                l_interface_status_list,
                l_new_ifconfig->Name,
                l_new_ifconfig->autoconf_options);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to enable autoconf on interface \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/


#if 0
SYSTEM_STATUS ncm_server_conf_ip_create_address_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        const NCM_IF_Address_t            * ifAddress,
        NCM_IP_AddressHandle_t            * ifAddressHandle,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_create_address_handle");

    NCM_COMMON_ASSERT( NULL != ifAddress );
    NCM_COMMON_ASSERT( NULL != ifAddressHandle );
    NCM_COMMON_ASSERT( NULL != ctx );


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface,
            ifConfigList, ifName);

    l_status = ncm_server_conf_address_add(
            &l_interface->AddressList,
            ifAddress,
            ifAddressHandle,
            ctx);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_create_address_handle_by_prefix(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        const NCM_IF_Address_t            * ifPrefix,
        NCM_IP_AddressHandle_t            * ifAddressHandle,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_IF_Address_t        l_address;
    ncm_server_interface_status * l_interface_status = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_create_address_handle_by_prefix");

    NCM_COMMON_ASSERT( NULL != ifPrefix );
    NCM_COMMON_ASSERT( NULL != ifAddressHandle );


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface,
            ifConfigList, ifName);

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
                l_interface_status,
                ifStatusList,
                l_interface->Name);

    l_status = ncm_server_conf_ip_create_address_by_prefix(
            ifPrefix,
            &(l_interface_status->HWAddress),
            &l_address);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not create an address from the following prefix: %#x",
                l_status));
        NCM_COMMON_DISPLAY_ADDRESS(ifPrefix, ERROR);
        goto Error;
    }

    l_status = ncm_server_conf_address_add(
            &l_interface->AddressList,
            &l_address,
            ifAddressHandle,
            ctx);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#else
SYSTEM_STATUS ncm_server_conf_ip_create_address_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        NCM_IF_AddressingType_t             addressingType,
        NCM_IP_AddressHandle_t            * ifAddressHandle,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_IF_Address_t       l_emtpy_address;
    ncm_server_conf_address_t * l_address_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_create_address_handle");

    NCM_COMMON_ASSERT( NULL != ifAddressHandle );
    NCM_COMMON_ASSERT( NULL != ctx );


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface,
            ifConfigList, ifName);

    memset(&l_emtpy_address, 0, sizeof(l_emtpy_address));

    l_status = ncm_server_conf_address_create(
            &l_interface->AddressList,
            addressingType,
            ifAddressHandle,
            &l_address_conf,
            ctx);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_conf_ip_del_address_by_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IP_AddressHandle_t        ifAddressHandle)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_del_address_by_handle");


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    /* Return with success if address do not exist, to avoid report
     * unnecessary mistake to client.
     */
    l_address_conf = ncm_server_conf_ip_search_address_by_handle(
                ifConfigList,
                ifAddressHandle,
                &l_interface);
    if (NULL == l_address_conf)
    {
        NCM_LOG_WARN(("No address with handle %#x was found.",
                ifAddressHandle));
        l_status = NCM_STATUS_OK;
        goto Error;
    }

    /* We found the interface and address exists. Delete the address. */
    l_status = ncm_server_conf_address_del_by_handle(
            &l_interface->AddressList,
            ifAddressHandle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error when deleting the address config with handle %#x: %#x.",
                ifAddressHandle,
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_set_address_by_handle(
        ncm_server_interface_config_list_t      ifConfigList,
        NCM_IP_AddressHandle_t                  ifAddressHandle,
        const struct sockaddr_storage         * ifAddress,
        uint8_t                                 prefixLength)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_set_address_by_handle");

    NCM_COMMON_ASSERT( NULL != ifAddress );


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_SERVER_CONF_IP_GET_ADDRESS_BY_HANDLE_GOTO_ERROR(
                l_address_conf,
                l_interface,
                ifConfigList,
                ifAddressHandle);

    /* Set the address. Use this function for now as there are additional checks. */
    l_status = ncm_server_conf_address_set_by_handle(
            l_interface->AddressList,
            ifAddressHandle,
            ifAddress,
            prefixLength);
    /*l_status = ncm_server_conf_address_set_address(
            l_address_conf,
            ifAddress,
            prefixLength);*/

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_set_address_by_prefix_by_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        ncm_server_interface_status_list_t  ifStatusList,
        NCM_IP_AddressHandle_t              ifAddressHandle,
        const struct sockaddr_storage     * ifPrefix,
        uint8_t                             prefixLength)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;
    ncm_server_interface * l_interface = NULL;
    ncm_server_interface_status * l_interface_status = NULL;
    struct sockaddr_storage l_address;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_set_address_by_prefix_by_handle");

    NCM_COMMON_ASSERT( NULL != ifPrefix );


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_SERVER_CONF_IP_GET_ADDRESS_BY_HANDLE_GOTO_ERROR(
                l_address_conf,
                l_interface,
                ifConfigList,
                ifAddressHandle);

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
                l_interface_status,
                ifStatusList,
                l_interface->Name);

    l_status = ncm_server_conf_ip_create_address_by_prefix(
            ifPrefix,
            &(l_interface_status->HWAddress),
            &l_address);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not create an address from the following prefix: %#x",
                l_status));
        NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(ifPrefix, prefixLength, ERROR);
        goto Error;
    }

    l_status = ncm_server_conf_address_set_by_handle(
            l_interface->AddressList,
            ifAddressHandle,
            &l_address,
            prefixLength);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not set the address on handle %#x: %#x",
                ifAddressHandle, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_get_address_by_handle(
        ncm_server_interface_config_list_t  ifConfigList,
        NCM_IP_AddressHandle_t              ifAddressHandle,
        NCM_IF_Address_t                  * ifAddress)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_get_address_by_handle");

    NCM_COMMON_ASSERT( NULL != ifAddress );


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_SERVER_CONF_IP_GET_ADDRESS_BY_HANDLE_GOTO_ERROR(
                    l_address_conf,
                    l_interface,
                    ifConfigList,
                    ifAddressHandle);

#if 0
    l_status = ncm_server_conf_address_is_static(ifAddressHandle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not determine whether handle %#x is static or not: %#x",
                ifAddressHandle,
                l_status));
        goto Error;
    }

    /* Search static handle in provided conf, otherwise in interface status. */
    if (l_is_static)
    {
        NCM_SERVER_CONF_IP_GET_ADDRESS_BY_HANDLE_GOTO_ERROR(
                l_address_conf,
                l_interface,
                ifConfigList,
                ifAddressHandle);
    }
    else
    {
        NCM_SERVER_CONF_IP_GET_ADDRESS_BY_HANDLE_GOTO_ERROR(
                l_address_conf,
                l_interface,
                ifStatusList,
                ifAddressHandle);
    }
#endif

    /* Return the address. */
    memcpy(ifAddress, &l_address_conf->address, sizeof(*ifAddress));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_get_address_addr_type(
        ncm_server_interface_config_list_t  ifConfigList,
        NCM_IP_AddressHandle_t              ifAddressHandle,
        NCM_IF_AddressingType_t           * ifAddressAddressingType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_get_address_addr_type");

    NCM_COMMON_ASSERT( NULL != ifAddressAddressingType );


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_SERVER_CONF_IP_GET_ADDRESS_BY_HANDLE_GOTO_ERROR(
                l_address_conf,
                l_interface,
                ifConfigList,
                ifAddressHandle);

    /* Return the addressing type. */
    *ifAddressAddressingType = l_address_conf->addressingType;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_get_address_state(
        ncm_server_interface_config_list_t  ifConfigList,
        NCM_IP_AddressHandle_t              ifAddressHandle,
        NCM_IP_AddressState_t             * ifAddressState)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_get_address_state");

    NCM_COMMON_ASSERT( NULL != ifAddressState );


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_SERVER_CONF_IP_GET_ADDRESS_BY_HANDLE_GOTO_ERROR(
                l_address_conf,
                l_interface,
                ifConfigList,
                ifAddressHandle);

    /* Return the addressing type. */
    *ifAddressState = l_address_conf->state;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_get_address_lifetime(
        ncm_server_interface_config_list_t  ifConfigList,
        NCM_IP_AddressHandle_t    ifAddressHandle,
        NCM_Time_t              * preferredLifetime,
        NCM_Time_t              * validLifetime)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_get_address_lifetime");

    NCM_COMMON_ASSERT( NULL != preferredLifetime );
    NCM_COMMON_ASSERT( NULL != validLifetime );


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_SERVER_CONF_IP_GET_ADDRESS_BY_HANDLE_GOTO_ERROR(
                l_address_conf,
                l_interface,
                ifConfigList,
                ifAddressHandle);

    /* Return the preferred lifetime. */
    *preferredLifetime = l_address_conf->preferredLifetime;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_get_addresses_list(
        ncm_server_interface_config_list_t   ifConfigList,
        const NCM_IF_Name_t                  ifName,
        ncm_server_conf_address_list_t     * addressList)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_get_addresses_list");

    NCM_COMMON_ASSERT(addressList != NULL);


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface,
            ifConfigList, ifName);

    /* Return the addresses list. */
    *addressList = l_interface->AddressList;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



SYSTEM_STATUS ncm_server_conf_ip_enable_autoconf(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        NCM_IP_AUTOCONF_Options_t           options,
        uint32_t                          * confStateFlags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_enable_autoconf");

    if (!ncm_server_ip_is_autoconf_supported())
    {
        NCM_LOG_ERROR(("Interface \"%s\" does not support autoconf.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface,
                ifConfigList, ifName);

    /* Check default route v6 is not already set in conf. */
    if (!NCM_COMMON_BITFIELD_HAS_BIT_SET((*confStateFlags), NCM_SERVER_DEFAULT_ROUTE_AUTO_V6) &&
        NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET((*confStateFlags), NCM_SERVER_DEFAULT_ROUTE_MASK_V6))
    {
        NCM_LOG_ERROR(("Default route is already defined. *conf_state_flags = %#x, autoconf_options = %#x.",
                *confStateFlags, options));
        l_status = NCM_STATUS_ALREADY_DEFINED;
        goto Error;
    }

    /* Update the conf state flags, according to requested options. */
    NCM_COMMON_BITFIELD_SET_BIT((*confStateFlags), NCM_SERVER_DEFAULT_ROUTE_AUTO_V6);
    NCM_COMMON_BITFIELD_SET_BIT((*confStateFlags), NCM_SERVER_DNS_AUTO);


    /* Enable autoconf and copy the options. */
    l_interface->is_autoconf_enabled = true;
    l_interface->autoconf_options = options;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_disable_autoconf(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        uint32_t                          * confStateFlags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_disable_autoconf");

    if (!ncm_server_ip_is_autoconf_supported())
    {
        NCM_LOG_ERROR(("Interface \"%s\" does not support autoconf.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface,
                ifConfigList, ifName);

    /* Update the conf state flags. */
    NCM_COMMON_BITFIELD_UNSET_BIT((*confStateFlags), NCM_SERVER_DEFAULT_ROUTE_AUTO_V6);

#if 0
    /* CQ1220067: with the WP405-2, the collision is now managed by the ncm_server_dns.c */
    NCM_COMMON_BITFIELD_UNSET_BIT((*confStateFlags), NCM_SERVER_DNS_AUTO);
#endif


    /* Disable autoconf. */
    l_interface->is_autoconf_enabled = false;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_get_autoconf_options(
        ncm_server_interface_config_list_t  ifConfigList,
        const NCM_IF_Name_t                 ifName,
        NCM_IP_AUTOCONF_Options_t         * options)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_get_autoconf_options");

    NCM_COMMON_ASSERT(options != NULL);


    NCM_IF_CHECK_LIST_GOTO_ERROR(ifConfigList);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface,
                ifConfigList, ifName);

    /* Return the autoconf options. */
    memcpy(options,
            &l_interface->autoconf_options,
            sizeof(*options));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_copy(
        ncm_server_interface              * dst_interface_config,
        const ncm_server_interface        * src_interface_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_copy");

    NCM_COMMON_ASSERT( NULL != dst_interface_config );
    NCM_COMMON_ASSERT( NULL != src_interface_config );

    dst_interface_config->is_autoconf_enabled = src_interface_config->is_autoconf_enabled;
    dst_interface_config->autoconf_options = src_interface_config->autoconf_options;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_autoconf_apply_disable(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_autoconf_apply_disable");

    l_status = ncm_server_util_compare_lists(
            new_interface_config_list,
            old_interface_config_list,
            ncm_server_conf_autoconf_apply_disable_process_func,
            (void *)interface_status_list);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process the new interface config list for autoconf disable changes: %#x.",
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_ip_autoconf_apply_enable(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_ip_autoconf_apply_enable");

    l_status = ncm_server_util_compare_lists(
            new_interface_config_list,
            old_interface_config_list,
            ncm_server_conf_ip_autoconf_apply_enable_process_func,
            (void *)interface_status_list);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process the new interface config list for autoconf enable changes: %#x.",
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


