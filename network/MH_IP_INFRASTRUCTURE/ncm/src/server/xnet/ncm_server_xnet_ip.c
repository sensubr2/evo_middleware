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
#include <unistd.h>
#include <string.h>
#include <errno.h>

#include <nds/xnet.h>

#include <ncm_common.h>
#include <ncm_server_main.h>
#include <ncm_server_address.h>
#include <ncm_server_xnet_main.h>
#include <ncm_server_xnet_ip.h>
#include <ncm_server_xnet_interface.h>  /* To retrieve the link local state. */
#include <ncm_network_config.h>
#include <ncm_server_address.h>

extern void ncm_translate_prefix_to_netmask(const uint32_t mask, const struct in_addr *sin_addr);


/***************************************************************************
 *          Defines
 ***************************************************************************/

#define MULTI_ADDRESS       0

#define NOTIFY_AT_DELETION  0


/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_SERVER_XNET_CONF_TO_IP_ADDR( xipAddress, address_conf )         \
    do {                                                                    \
        NCM_SERVER_XNET_IFADDR_TO_IP_ADDR( xipAddress, &(address_conf)->address );  \
    } while(0)


#define NCM_SERVER_XNET_IP_ADDR_TO_CONF( address_conf, xipAddress )         \
    do {                                                                    \
        NCM_SERVER_XNET_IP_ADDR_TO_IFADDR( &(address_conf)->address, (xipAddress) );\
    } while(0)


#define NCM_SERVER_XNET_IP_ADDR_TO_IFADDR( ifAddress, xipAddress )          \
    do {                                                                    \
        memset((ifAddress), 0, sizeof(*(ifAddress)));                       \
        memcpy(&(ifAddress)->address, &((xipAddress)->address), sizeof((ifAddress)->address));      \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((xipAddress)->flags, XNET_IP_ADDRESS_FLAG_DESTINATION)) \
        {                                                                   \
            memcpy(&(ifAddress)->destination, &((xipAddress)->associatedAddress.destination), sizeof((ifAddress)->destination));  \
        }                                                                   \
        else                                                                \
        {                                                                   \
            memset(&(ifAddress)->destination, 0, sizeof((ifAddress)->destination)); \
        }                                                                   \
        (ifAddress)->prefixLength = (xipAddress)->prefixLength;             \
    } while (0)


#define NCM_SERVER_XNET_IFADDR_TO_IP_ADDR( xipAddress, ifAddress )          \
    do {                                                                    \
        memset((xipAddress), 0, sizeof(*(xipAddress)));                     \
        memcpy( &((xipAddress)->address),                                   \
                &((ifAddress)->address),                                    \
                sizeof((xipAddress)->address));                             \
        (xipAddress)->prefixLength = (ifAddress)->prefixLength;             \
        if ((ifAddress)->destination.ss_family != (sa_family_t)0)           \
        {                                                                   \
            memcpy( &((xipAddress)->associatedAddress.destination),         \
                    &((ifAddress)->destination),                            \
                    sizeof((xipAddress)->associatedAddress.destination));   \
            (xipAddress)->flags |= XNET_IP_ADDRESS_FLAG_DESTINATION;        \
        }                                                                   \
        else if ((ifAddress)->address.ss_family == (sa_family_t)AF_INET)    \
        {                                                                   \
            ncm_server_address_v4_get_subnet_broadcast(                     \
                &(ifAddress)->address, (ifAddress)->prefixLength,           \
                &((xipAddress)->associatedAddress.broadcast));              \
            (xipAddress)->flags |= XNET_IP_ADDRESS_FLAG_BROADCAST;          \
        }                                                                   \
        else {                                                              \
            /* MISRA */                                                     \
        }                                                                   \
    } while (0)


#ifndef DIAG_RELEASE
#define NCM_SERVER_DISPLAY_XNET_IP_ADDR( xnetAddress, params_or_info )                            \
    do {                                                                                          \
        char l_str_addr[INET6_ADDRSTRLEN];                                                        \
                                                                                                  \
        ncm_common_display_sockaddr_storage(&(xnetAddress.address),                               \
                l_str_addr, sizeof(l_str_addr));                                                  \
        NCM_LOG_##params_or_info(("address           : %s/%u", l_str_addr, xnetAddress.prefixLength)); \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET(xnetAddress.flags, XNET_IP_ADDRESS_FLAG_DESTINATION)) \
        {                                                                                         \
            ncm_common_display_sockaddr_storage(&(xnetAddress.associatedAddress.destination),     \
                    l_str_addr, sizeof(l_str_addr));                                              \
            NCM_LOG_##params_or_info(("destination       : %s", l_str_addr));                     \
        }                                                                                         \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET(xnetAddress.flags, XNET_IP_ADDRESS_FLAG_BROADCAST))   \
        {                                                                                         \
            ncm_common_display_sockaddr_storage(&(xnetAddress.associatedAddress.broadcast),       \
                    l_str_addr, sizeof(l_str_addr));                                              \
            NCM_LOG_##params_or_info(("broadcast         : %s", l_str_addr));                     \
        }                                                                                         \
        NCM_LOG_##params_or_info(("flags             : %#x", xnetAddress.flags));                 \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET(xnetAddress.flags, XNET_IP_ADDRESS_FLAG_STATE))       \
        {                                                                                         \
            NCM_LOG_##params_or_info(("state             : %#x (%s)", xnetAddress.state, ncm_server_xnet_ip_address_state_itos(xnetAddress.state))); \
        }                                                                                         \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET(xnetAddress.flags, XNET_IP_ADDRESS_FLAG_LIFETIMES))   \
        {                                                                                         \
            NCM_LOG_##params_or_info(("preferred lifetime: %u", xnetAddress.lifetimes.preferred));\
            NCM_LOG_##params_or_info(("valid lifetime    : %u", xnetAddress.lifetimes.valid));    \
        }                                                                                         \
    } while (0)
#else
#define NCM_SERVER_DISPLAY_XNET_IP_ADDR( xnetAddress, params_or_info )
#endif /* !DIAG_RELEASE */



/***************************************************************************
 *          Global variables
 ***************************************************************************/

/*! @brief  Mutex to protect the xnet helper. */
extern SYSTEMUTIL_THR_Mutex_t   g_xnet_mutex;
#define NCM_XNET_MUTEX_STR   "g_xnet_mutex"


/***************************************************************************
 *          Internal functions
 ***************************************************************************/

#ifndef DIAG_RELEASE
static const char * ncm_server_xnet_ip_address_state_itos(
        uint32_t state)
{
    const char * l_str = NULL;
    static char s_unknown_state_str[64];

    switch (state)
    {
        case XNET_IP_ADDRESS_STATE_NORMAL:
        {
            l_str = "XNET_IP_ADDRESS_STATE_NORMAL";
            break;
        }
        case XNET_IP_ADDRESS_STATE_DUPLICATED:
        {
            l_str = "XNET_IP_ADDRESS_STATE_DUPLICATED";
            break;
        }
        case XNET_IP_ADDRESS_STATE_TENTATIVE:
        {
            l_str = "XNET_IP_ADDRESS_STATE_TENTATIVE";
            break;
        }
        case XNET_IP_ADDRESS_STATE_DEPRECATED:
        {
            l_str = "XNET_IP_ADDRESS_STATE_DEPRECATED";
            break;
        }
        default:
        {
            snprintf(s_unknown_state_str, sizeof(s_unknown_state_str), "<unknown xnet address state %#x>", state);
            l_str = s_unknown_state_str;
        }
    }
    return l_str;
}
#endif

static NCM_IP_AddressState_t ncm_server_xnet_ip_addr_state_to_conf(uint32_t    xnet_state)
{
    NCM_IP_AddressState_t l_ncm_state = NCM_ADDRESS_STATE_UNDEF;
    switch (xnet_state)
    {
        case XNET_IP_ADDRESS_STATE_NORMAL:
        {
            l_ncm_state = NCM_ADDRESS_STATE_NORMAL;
            break;
        }
        case XNET_IP_ADDRESS_STATE_TENTATIVE:
        {
            l_ncm_state = NCM_ADDRESS_STATE_TENTATIVE;
            break;
        }
        case XNET_IP_ADDRESS_STATE_DUPLICATED:
        {
            l_ncm_state = NCM_ADDRESS_STATE_DUPLICATED;
            break;
        }
        case XNET_IP_ADDRESS_STATE_DEPRECATED:
        {
            l_ncm_state = NCM_ADDRESS_STATE_DEPRECATED;
            break;
        }
        default:
        {
            /* MISRA */
            l_ncm_state = NCM_ADDRESS_STATE_UNDEF;
            break;
        }
    }
    return l_ncm_state;
}


/*! @brief  Update the state of this address. */
static void ncm_server_xnet_ip_address_update_state(
        const NCM_IF_Name_t         ifName,
        ncm_server_conf_address_t * addressConf,
        uint32_t                    state)
{
    uint32_t l_new_state;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_xnet_ip_address_update_state");
    NCM_COMMON_ASSERT( NULL != addressConf );

    l_new_state = ncm_server_xnet_ip_addr_state_to_conf(state);

    if (addressConf->state == l_new_state)
    {
        /* No change. */
        NCM_LOG_INFO(("The state has not changed: \"%s\"",
                    ncm_common_ip_address_state_itos(l_new_state)));
        goto Error;
    }


    NCM_LOG_INFO(("New address handle %#x state \"%s\" (previously has \"%s\").",
            addressConf->addressHandle,
            ncm_common_ip_address_state_itos(l_new_state),
            ncm_common_ip_address_state_itos(addressConf->state)));

    /* Update now the state of the Address configuration. */
    addressConf->state = l_new_state;


    switch (state)
    {
        case XNET_IP_ADDRESS_STATE_NORMAL:
        {
            ncm_server_main_ip_address_added_cb(
                    ifName,
                    &addressConf->address.address,
                    addressConf->address.prefixLength);
            break;
        }
        case XNET_IP_ADDRESS_STATE_DUPLICATED:
        {
            ncm_server_main_ip_address_duplicated_cb(
                    ifName,
                    addressConf->addressHandle);
            break;
        }
        case XNET_IP_ADDRESS_STATE_DEPRECATED:
        {
            ncm_server_main_ip_address_deleted_cb(
                    ifName,
                    &addressConf->address.address,
                    addressConf->address.prefixLength);
            break;
        }
        /* Fall through. */
        case XNET_IP_ADDRESS_STATE_TENTATIVE:
        {
            /* Nothing to do. Wait for DAD result. */
            break;
        }
        default:
        {
            NCM_LOG_ERROR(("Wrong xnet address state \"%s\".",
                    ncm_server_xnet_ip_addr_state_to_conf(state)));
            goto Error;
        }

    }

Error:
    return;
}


static void ncm_server_xnet_ip_address_update_params(
        const NCM_IF_Name_t         ifName,
        ncm_server_conf_address_t * addressConf,
        const XNetIpAddress       * ipAddress)
{
    NCM_LOG_DECLARE_FUNCTION("ncm_server_xnet_ip_address_update_params");
    NCM_COMMON_ASSERT( NULL != addressConf );
    NCM_COMMON_ASSERT( NULL != ipAddress );

    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(ipAddress->flags, XNET_IP_ADDRESS_FLAG_LIFETIMES))
    {
        NCM_LOG_INFO(("New address handle %#x lifetimes: preferred %u, valid %u.",
                addressConf->addressHandle,
                ipAddress->lifetimes.preferred,
                ipAddress->lifetimes.valid));

        addressConf->preferredLifetime = ipAddress->lifetimes.preferred;
        addressConf->validLifetime = ipAddress->lifetimes.valid;
    }

    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(ipAddress->flags, XNET_IP_ADDRESS_FLAG_STATE))
    {
        ncm_server_xnet_ip_address_update_state(
                ifName,
                addressConf,
                ipAddress->state);
    }
}


/*! @brief  Add the address from kernel, without updating the addresses status. */
static SYSTEM_STATUS ncm_server_xnet_ip_add_address_internal(
        const NCM_IF_Name_t                 ifName,
        const NCM_IF_Address_t            * address)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    XNetIpAddress l_xnet_addr;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_add_address_internal");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( NULL != address );


    NCM_SERVER_XNET_IFADDR_TO_IP_ADDR(&l_xnet_addr, address);

    if (xnet_if_add_address(
            ifName,
            &l_xnet_addr) != 0)
    {
        int l_errno = errno;
        if (EEXIST != l_errno)
        {
            NCM_COMMON_PRINT_ERRNO();
            l_status = ncm_server_xnet_common_convert_errno(errno);
            NCM_LOG_ERROR(("Failed to add the new address on interface \"%s\": %#x.",
                    ifName,
                    l_status));
        }
        else
        {
            NCM_LOG_WARN(("The address is already on the interface \"%s\".", ifName));
        }

        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Del the address from kernel, without updating the addresses status. */
static SYSTEM_STATUS ncm_server_xnet_ip_del_address_internal(
        const NCM_IF_Name_t                 ifName,
        const NCM_IF_Address_t            * address)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    XNetIpAddress l_xnet_addr;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_del_address_internal");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( NULL != address );


    NCM_SERVER_XNET_IFADDR_TO_IP_ADDR(&l_xnet_addr, address);

    if (xnet_if_del_address(
            ifName,
            &l_xnet_addr) != 0)
    {
        int l_errno = errno;
        if (EADDRNOTAVAIL != l_errno)
        {
            NCM_COMMON_PRINT_ERRNO();
            l_status = ncm_server_xnet_common_convert_errno(errno);
            NCM_LOG_ERROR(("Failed to del the old address from interface \"%s\": %#x.",
                    ifName,
                    l_status));
        }
        else
        {
            NCM_LOG_WARN(("The address is no more on the interface \"%s\". errno = %#x", ifName, l_errno));
        }

        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_ip_add_address(
        ncm_server_interface_status     * interface_status,
        const ncm_server_conf_address_t * ifAddressConf,
        const SYSTEMUTIL_CTX_Context    * ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    const NCM_IF_Address_t *l_ncm_address = NULL;
    NCM_IP_AddressHandle_t l_address_handle = NCM_IP_ADDRESS_ILLEGAL_HANDLE;
    ncm_server_conf_address_t * l_address_status = NULL;
    ncm_server_conf_address_list_t  * address_status_list = &interface_status->AddressList;
    bool l_isLinkLocalNetSet = false;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_add_address");

    NCM_COMMON_ASSERT( NULL != interface_status );
    NCM_COMMON_ASSERT( NULL != ifAddressConf );
    NCM_COMMON_ASSERT( NULL != ctx );
  
    
    /* Get the current Link Local state. */
    l_status = ncm_server_xnet_interface_is_link_local_net_set(
            interface_status,
            &l_isLinkLocalNetSet);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get Link Local state of interface \"%s\": %#x",
                interface_status->Name,
                l_status));
        goto Error;
    }

    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    l_ncm_address = &(ifAddressConf->address);
    l_address_handle = ifAddressConf->addressHandle;

    NCM_LOG_INFO(("Adding the address with handle %#x:", l_address_handle));
#undef INFO
    NCM_SERVER_ADDRESS_DISPLAY_CONF(ifAddressConf, INFO);

    /* Is the address already present on the interface ? */
    l_address_status = ncm_server_conf_address_search_by_value(
            *address_status_list,
            l_ncm_address);
    if (NULL != l_address_status)
    {
        /* The address has already been added */
        if (l_address_status->addressingType == ifAddressConf->addressingType)
        {
            NCM_LOG_WARN(("Interface \"%s\" has already following address %s:",
                    interface_status->Name,
                    ncm_common_addressing_type_itos(l_address_status->addressingType)));
#undef WARN
            NCM_SERVER_ADDRESS_DISPLAY_CONF(ifAddressConf, WARN);
        }
        else
        {
            NCM_LOG_WARN(("Interface \"%s\" has already following address with different addressing type (current: %s, new: %s):",
                    interface_status->Name,
                    ncm_common_addressing_type_itos(l_address_status->addressingType),
                    ncm_common_addressing_type_itos(ifAddressConf->addressingType)));
#undef WARN
            NCM_SERVER_ADDRESS_DISPLAY_CONF(ifAddressConf, WARN);

#if MULTI_ADDRESS
            l_address_status = NULL;
#endif
        }
    }
    if (NULL == l_address_status)
    {
        l_status = ncm_server_conf_address_copy_to_list(address_status_list, ifAddressConf, &l_address_status, ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create the address status on interface \"%s\": %#x.",
                    interface_status->Name,
                    l_status));
            goto Error;
        }
        l_address_status->state = NCM_ADDRESS_STATE_TENTATIVE;
    }


    /* Then, add the new address */
    l_status = ncm_server_xnet_ip_add_address_internal(
            interface_status->Name,
            &ifAddressConf->address);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the address on interface \"%s\": %#x",
                interface_status->Name,
                l_status));
#undef ERROR
        NCM_SERVER_ADDRESS_DISPLAY_CONF(ifAddressConf, ERROR);
        goto Error;
    }
    
    
Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    
    /* Now the address has been added, check if the Link Local state has changed. */
    if (!l_isLinkLocalNetSet && SYSTEM_STATUS_IS_OK(l_status))
    {
        l_status = ncm_server_xnet_interface_is_link_local_net_set(
                interface_status,
                &l_isLinkLocalNetSet);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get Link Local state of interface \"%s\": %#x",
                    interface_status->Name,
                    l_status));
            /*goto Error;*/
            l_status = NCM_STATUS_OK;
        }
        
        if (l_isLinkLocalNetSet && (AF_INET == ifAddressConf->address.address.ss_family))
        {
            /* Notify the Link Local Net Set event. */
            NCM_SESSION_Event_t l_event;
            ncm_server_event_ifname_content_init(
                    &l_event,
                    NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET,
                    interface_status->Name);
            l_status = ncm_server_event_send_notifications2(
                    &l_event);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to send NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET "
                            "event notification: %#x.", l_status));
                l_status = NCM_STATUS_OK;
            }
            else
            {
                NCM_LOG_INFO(("Sending event NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET."));
            }
        }
    }

    if (!SYSTEM_STATUS_IS_OK(l_status)
        && (l_address_handle != NCM_IP_ADDRESS_ILLEGAL_HANDLE))
    {
        SYSTEM_STATUS ll_status = NCM_STATUS_FAILURE;

        /* Remove the address from the status list */
        ll_status = ncm_server_conf_address_del_by_handle(
                    address_status_list,
                    l_address_handle);
        if (!SYSTEM_STATUS_IS_OK(ll_status))
        {
            NCM_LOG_ERROR(("Failed to delete the address status with handle %#x from interface \"%s\": %#x.",
                    l_address_handle,
                    interface_status->Name,
                    ll_status));
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_ip_del_address(
        ncm_server_interface_status     * interface_status,
        const ncm_server_conf_address_t * ifAddressConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_Address_t l_ncm_address;
    ncm_server_conf_address_t * l_address_status = NULL;
    ncm_server_conf_address_list_t  * address_status_list = &interface_status->AddressList;
    bool l_isLinkLocalNetSet = false;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_del_address");
    NCM_COMMON_ASSERT( NULL != interface_status );
    NCM_COMMON_ASSERT( NULL != ifAddressConf );

    
    /* Get the current Link Local state. */
    l_status = ncm_server_xnet_interface_is_link_local_net_set(
            interface_status,
            &l_isLinkLocalNetSet);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get Link Local state of interface \"%s\": %#x",
                interface_status->Name,
                l_status));
        goto Error;
    }
        
    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    /* Copy internally the address before deletion. */
    memcpy(&l_ncm_address, &ifAddressConf->address, sizeof(l_ncm_address));

    NCM_LOG_INFO(("Deleting the address:"));
    NCM_SERVER_ADDRESS_DISPLAY_CONF(ifAddressConf, INFO);

    l_status = ncm_server_conf_address_del_by_handle(
                    address_status_list,
                    ifAddressConf->addressHandle);
    if (NCM_STATUS_NO_EXIST == l_status)
    {
        NCM_LOG_WARN(("Failed to find the address entry &%#x(h:%#x) from the status list: %#x",
                            ifAddressConf, ifAddressConf->addressHandle, l_status));
        l_status = NCM_STATUS_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to remove the entry &%#x(h:%#x) from the status list: %#x",
                    ifAddressConf, ifAddressConf->addressHandle, l_status));
        goto Error;
    }


    /* Now check if the address has not been added by another addressing type. */
    l_address_status = ncm_server_conf_address_search_by_value(
            *address_status_list,
            &l_ncm_address);
    if (NULL != l_address_status)
    {
        if (l_address_status->addressingType == ifAddressConf->addressingType)
        {
            NCM_LOG_ERROR(("Interface \"%s\" still has the following address with the same addressingType %s:",
                    interface_status->Name,
                    ncm_common_addressing_type_itos(l_address_status->addressingType)));
            NCM_SERVER_ADDRESS_DISPLAY_CONF(ifAddressConf, ERROR);
            /*goto Error;*/ /* This makes crash. Why? */
        }
        else
        {
            NCM_LOG_WARN(("Interface \"%s\" has another time the address with different addressing type (to delete: %s, in list: %s):",
                    interface_status->Name,
                    ncm_common_addressing_type_itos(ifAddressConf->addressingType),
                    ncm_common_addressing_type_itos(l_address_status->addressingType)));
            NCM_SERVER_ADDRESS_DISPLAY_CONF(ifAddressConf, WARN);
            goto Error;
        }
    }


    /* Then, delete the address */
    l_status = ncm_server_xnet_ip_del_address_internal(
            interface_status->Name,
            &l_ncm_address);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to del the address from interface \"%s\": %#x",
                interface_status->Name,
                l_status));
        NCM_COMMON_DISPLAY_ADDRESS(&l_ncm_address, ERROR);
        goto Error;
    }

#if NOTIFY_AT_DELETION
    /* Notify the deletion. */
    ncm_server_main_ip_address_deleted_cb(
            interface_status->Name,
            &l_ncm_address->address,
            l_ncm_address->prefixLength);
#endif

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    /* Now the address has been deleted, check if the Link Local state has changed. */
    if (l_isLinkLocalNetSet && SYSTEM_STATUS_IS_OK(l_status))
    {
        l_status = ncm_server_xnet_interface_is_link_local_net_set(
                interface_status,
                &l_isLinkLocalNetSet);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get Link Local state of interface \"%s\": %#x",
                    interface_status->Name,
                    l_status));
            /*goto Error;*/
            l_status = NCM_STATUS_OK;
        }
        
        if (!l_isLinkLocalNetSet && (AF_INET == ifAddressConf->address.address.ss_family))
        {
            /* Notify the Link Local Net Set event. */
            NCM_SESSION_Event_t l_event;
            ncm_server_event_ifname_content_init(
                    &l_event,
                    NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET,
                    interface_status->Name);
            l_status = ncm_server_event_send_notifications2(
                    &l_event);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to send NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET "
                            "event notification: %#x.", l_status));
                l_status = NCM_STATUS_OK;
            }
            else
            {
                NCM_LOG_INFO(("Sending event NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET."));
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static NCM_IF_AddressingType_t ncm_server_xnet_ip_address_get_default_addressing_type(
        const struct sockaddr_storage * address)
{
    bool l_is_v6 = (AF_INET6 == address->ss_family);
    NCM_IF_AddressingType_t addressingType = NCM_ADDRESSING_TYPE_UNCONFIGURED;

    if (!l_is_v6)
    {
        addressingType = NCM_ADDRESSING_TYPE_STATIC;
    }
    else if (ncm_server_address_v6_is_linklocal(address) ||
            ncm_server_address_v6_is_loopback(address))
    {
        addressingType = NCM_ADDRESSING_TYPE_STATIC;
    }
    else
    {
        addressingType = NCM_ADDRESSING_TYPE_AUTO_IP;
    }

    return addressingType;
}


SYSTEM_STATUS ncm_server_xnet_ip_address_list_refresh_from_kernel(
        ncm_server_conf_address_list_t * address_list,
        const NCM_IF_Name_t       interface_name,
        SYSTEMUTIL_CTX_Context    ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
#define NCM_XNET_IP_ADDR_MAX_NB 20U
    static XNetIpAddress s_xifip_addr[NCM_XNET_IP_ADDR_MAX_NB];
    XNetIpAddress *l_xifip_addr = &s_xifip_addr[0U];
    uint32_t l_nb_addr = 0U, l_i = 0U;
    int32_t  l_xnet_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_address_list_refresh_from_kernel");
    NCM_COMMON_ASSERT(NULL != address_list);

    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    /* Retrieve all addresses from kernel. */
    memset(l_xifip_addr, 0, (size_t)(NCM_XNET_IP_ADDR_MAX_NB * sizeof(*l_xifip_addr)));
    l_xnet_ret = xnet_if_get_addresses(interface_name,
                            l_xifip_addr,
                            NCM_XNET_IP_ADDR_MAX_NB, &l_nb_addr, 0U);
    if (0 > l_xnet_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xnet_if_get_addresses(\"%s\", %#x, &\"%lu\") failed: %#x",
                interface_name, l_xifip_addr, l_nb_addr, l_status));
        l_nb_addr = 0U;
        goto Error;
    }

    /* For each retrieved address, check if it is present in address status list.
     * If it is not present, we assume we are at bootup, and this is a static address.
     * Therefore we add it in the list.
     */

    NCM_LOG_INFO(("The interface \"%s\" has %lu address%s.",
                interface_name, l_nb_addr, ((l_nb_addr>1U)?"es":"")));
    if ((l_xifip_addr != NULL) &&
        (l_nb_addr != 0U))
    {
        for (l_i = 0U; l_i < l_nb_addr; l_i++)
        {
            ncm_server_conf_address_t * l_address_conf = NULL;
            ncm_server_conf_address_t * l_address_status = NULL;
            NCM_IF_Address_t    l_ncm_address;
            NCM_IP_AddressHandle_t l_address_handle;

            NCM_LOG_INFO(("Does the xnet address N#%u on %u already exist in the NCM status cache?", (l_i+1), l_nb_addr));
            NCM_SERVER_DISPLAY_XNET_IP_ADDR(l_xifip_addr[l_i], INFO);


            /* Is the address already present on the interface ?
             * If not, add it in status.
             */
            memset(&l_ncm_address, 0, sizeof(l_ncm_address));
            NCM_SERVER_XNET_IP_ADDR_TO_IFADDR(&l_ncm_address, &l_xifip_addr[l_i]);
            l_address_status = ncm_server_conf_address_search_by_value(
                    *address_list,
                    &l_ncm_address);
            if (NULL == l_address_status)
            {
                NCM_LOG_INFO(("Interface \"%s\" has not the address in status, present in kernel.",
                        interface_name));

                l_status = ncm_server_conf_address_create(
                        address_list,
                        ncm_server_xnet_ip_address_get_default_addressing_type(&l_ncm_address.address),
                        &l_address_handle,
                        &l_address_conf,
                        ctx);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to allocate the address: %#x.", l_status));
                    goto Error;
                }

                /* Set the address value. */
                NCM_SERVER_XNET_IP_ADDR_TO_CONF(l_address_conf, &l_xifip_addr[l_i]);

                NCM_LOG_INFO(("Added the following address handle %#x %s to the list:",
                        l_address_conf->addressHandle,
                        ncm_common_addressing_type_itos(l_address_conf->addressingType)));
                NCM_SERVER_ADDRESS_DISPLAY_CONF(l_address_conf, INFO);


                /* TODO: NH currently does not provide us the state. This imposes us to set it manually. */
                if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(l_xifip_addr[l_i].flags, XNET_IP_ADDRESS_FLAG_STATE))
                {
                    NCM_LOG_WARN(("The address state NCM_ADDRESS_STATE_UNDEF has been overrided by NCM_ADDRESS_STATE_NORMAL."));

                    NCM_COMMON_BITFIELD_SET_BIT(l_xifip_addr[l_i].flags, XNET_IP_ADDRESS_FLAG_STATE);
                    l_xifip_addr[l_i].state = XNET_IP_ADDRESS_STATE_NORMAL;
                }

                /* Update any additional information about the address. */
                ncm_server_xnet_ip_address_update_params(
                        interface_name,
                        l_address_conf,
                        &l_xifip_addr[l_i]);
            }
            /* Try to get the next address */
            /* continue */
        }
    }
    else
    {
        NCM_LOG_INFO(("No address has to be retrieved for the interface \"%s\".",
                    interface_name));
    }

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_ip_autoconf_enable(
        const ncm_server_interface_status * interface_status,
        NCM_IP_AUTOCONF_Options_t           autoconf_options)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_autoconf_enable");
    NCM_COMMON_ASSERT( NULL != interface_status );

    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_INFO(("Enabling autoconf with flags %#x on interface \"%s\".",
                            autoconf_options,
                            interface_status->Name));

    l_ret = xnet_autoconf_enable(interface_status->Name, autoconf_options);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to enable autoconf with flags %#x on interface \"%s\": %#x.",
                autoconf_options,
                interface_status->Name,
                l_status));
        goto Error;
    }

    l_ret = xnet_autoconf_send_router_solicitation(interface_status->Name);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Failed to send IPv6 router solicitation on interface \"%s\": %d.",
                interface_status->Name,
                l_ret));

        /*l_status = NCM_STATUS_FAILURE;
        goto Error;*/
        l_status = NCM_STATUS_OK;   /* Terminate nicely, as it fails on "lo". */
    }

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_ip_autoconf_disable(
        const ncm_server_interface_status * interface_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_autoconf_disable");
    NCM_COMMON_ASSERT( NULL != interface_status );

    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_INFO(("Disabling autoconf on interface \"%s\".",
            interface_status->Name));

    l_ret = xnet_autoconf_disable(interface_status->Name);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to disable autoconf on interface \"%s\": %#x.",
                interface_status->Name,
                l_status));
        goto Error;
    }

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_ip_autoconf_is_enabled(
        const ncm_server_interface_status * interface_status,
        bool                              * is_enabled)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t     l_ret = 0;
    int32_t     l_autoconf_status = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_autoconf_is_enabled");
    NCM_COMMON_ASSERT( NULL != interface_status );

    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    l_ret = xnet_autoconf_get_status(
            interface_status->Name,
            &l_autoconf_status);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to get autoconf status on interface \"%s\": %#x.",
                interface_status->Name,
                l_status));
        goto Error;
    }

    *is_enabled = (XNET_AUTOCONF_STATUS_ENABLED == (uint32_t)l_autoconf_status);

    NCM_LOG_INFO(("The IPv6 autoconfiguration on interface \"%s\" is %sd.",
            interface_status->Name, NCM_COMMON_BOOL_TO_ENABLE_STR(*is_enabled)));

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0
/*! @brief  Processing list function for the route deletion. */
static SYSTEM_STATUS ncm_server_xnet_ip_del_all_addresses_process_func(
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = (ncm_server_conf_address_t *)data;
    ncm_server_interface_status * l_interface_status = (ncm_server_interface_status *)user_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_del_all_addresses_process_func");

    l_status = ncm_server_xnet_ip_del_address_internal(
            l_interface_status->Name,
            &l_address_conf->address);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to del address: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


/*! @brief  Processing list function for the addresses deletion. */
static SYSTEM_STATUS ncm_server_xnet_ip_address_del_all_foreach_func(
        SYSTEMUTIL_DLIST_List_t   * list,
        void                      * data,
        void                      * user_ctx,
        bool                      * break_now)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface_status = (ncm_server_interface_status *)user_ctx;
    ncm_server_conf_address_t   * l_address_conf = (ncm_server_conf_address_t *)data;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_address_del_all_foreach_func");

    l_status = ncm_server_xnet_ip_del_address(
            l_interface_status,
            l_address_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to del address: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_ip_del_all_addresses_filter(
        ncm_server_interface_status       * interface_status,
        uint32_t                            filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_del_all_addresses_filter");
    NCM_COMMON_ASSERT( NULL != interface_status );


#if 1
    l_status = ncm_server_conf_address_list_filter_foreach(
            &interface_status->AddressList,
            ncm_server_xnet_ip_address_del_all_foreach_func,
            interface_status,
            filter);
#else
    /* First delete the addresses... */
    l_status = ncm_server_conf_address_list_filter_process(
            interface_status->AddressList,
            ncm_server_xnet_ip_del_all_addresses_process_func,
            interface_status,
            filter);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to del addresses: %#x.", l_status));
        goto Error;
    }

    /* Then delete the corresponding addresses status */
    l_status = ncm_server_address_free_list(
            &interface_status->AddressList,
            filter);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free addresses status: %#x.", l_status));
        goto Error;
    }

Error:
#endif
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0 /* Unused for now. */
SYSTEM_STATUS ncm_server_xnet_ip_init(
        ncm_server_interface_status * interface_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_init");
    NCM_COMMON_ASSERT( NULL != interface_status );
    
    /* Retrieve the IP addresses from the kernel. */
    /*l_status = ncm_server_xnet_ip_address_list_refresh_from_kernel(
            &interface_status->AddressList,
            interface_status->Name,
            ncm_server_main_get_context());
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve the addresses list from the kernel for the interface \"%s\": %#x.",
                interface_status->Name,
                l_status));
        goto Error;
    }
    
Error:*/
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_ip_uninit(
        ncm_server_interface_status * interface_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_uninit");
    NCM_COMMON_ASSERT( NULL != interface_status );
    
    /* Nothing to do. */
    
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


/***************************************************************************
 *          Public functions - Events
 ***************************************************************************/


SYSTEM_STATUS ncm_server_xnet_ip_address_added_cb(
        XNetIPAddressEvent    * event,
        SYSTEMUTIL_CTX_Context  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_ifStatus = NULL;
    NCM_IP_AddressHandle_t      l_addressHandle = NCM_IP_ADDRESS_ILLEGAL_HANDLE;
    ncm_server_conf_address_t * l_addressStatus = NULL;
    NCM_IF_Address_t            l_address;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_address_added_cb");

    NCM_COMMON_ASSERT( event != NULL );

    NCM_LOG_INFO(("Received an addition notification from NETWORK_HELPER about the address on interface \"%s\":", event->ifName));
    NCM_SERVER_DISPLAY_XNET_IP_ADDR( event->ipAddress , INFO );

    l_ifStatus = ncm_server_main_find_interface_status_by_name(event->ifName);
    if (NULL == l_ifStatus)
    {
        NCM_LOG_ERROR(("No such interface named \"%s\".", event->ifName));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    if (NCM_SERVER_INTERFACE_STATUS_IS_IGNORED(l_ifStatus))
    {
        NCM_LOG_INFO(("The address is on an ignored interface (\"%s\"). Ignore also the address.",
                    l_ifStatus->Name));
        l_status = NCM_STATUS_OK;
        goto Error;
    }


    NCM_SERVER_XNET_IP_ADDR_TO_IFADDR(&l_address, &event->ipAddress);

    /* Search address in interface status. */
    l_addressStatus = ncm_server_conf_address_search_by_value(l_ifStatus->AddressList, &l_address);
    if (NULL == l_addressStatus)
    {
        /* Address do not exist. */

        /*
         * If the address is IPv4, it will come from DHCP.
         * So, we don't want for the moment (before WP405.2) to keep it.
         */
        if (AF_INET == event->ipAddress.address.ss_family)
        {
            NCM_LOG_WARN(("Got an IPv4 address not in the address status list."));
            goto Error;
        }

        /* Add the address to the list. */
        /* As there is no previous address in the status list, it is not a static one (copied during the apply) */
        l_status = ncm_server_conf_address_create(
                &l_ifStatus->AddressList,
                NCM_ADDRESSING_TYPE_AUTO_IP,
                &l_addressHandle,
                &l_addressStatus,
                ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add the address status to the list: %#x.",
                        l_status));
            goto Error;
        }

        /* Fill the address status with the received values. */
        NCM_SERVER_XNET_IP_ADDR_TO_CONF(l_addressStatus, &event->ipAddress);

        NCM_LOG_INFO(("Address with handle %#x on interface \"%s\" has been added.",
                l_addressHandle, l_ifStatus->Name));

        NCM_SERVER_ADDRESS_DISPLAY_CONF(l_addressStatus, INFO);
    }

    /* Update any additional information about the address. */
    ncm_server_xnet_ip_address_update_params(
            l_ifStatus->Name,
            l_addressStatus,
            &event->ipAddress);

Error:

    if (!SYSTEM_STATUS_IS_OK(l_status)
        && (NCM_IP_ADDRESS_ILLEGAL_HANDLE != l_addressHandle))
    {
        (void)ncm_server_conf_address_del_by_handle(
                &l_ifStatus->AddressList,
                l_addressHandle);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_ip_address_deleted_cb(
        XNetIPAddressEvent    * event)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_Address_t            l_address;
    ncm_server_interface_status * l_ifStatus = NULL;
#if 0
    NCM_IP_AddressHandle_t      l_addressHandle = NCM_IP_ADDRESS_ILLEGAL_HANDLE;
#endif
    ncm_server_conf_address_t * l_addressStatus = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_address_deleted_cb");

    NCM_COMMON_ASSERT( event != NULL );

    NCM_LOG_INFO(("Received a deletion notification from NETWORK_HELPER about the address on interface \"%s\":", event->ifName));
    NCM_SERVER_DISPLAY_XNET_IP_ADDR( event->ipAddress , INFO );

    l_ifStatus = ncm_server_main_find_interface_status_by_name(event->ifName);
    if (NULL == l_ifStatus)
    {
        NCM_LOG_ERROR(("No such interface named \"%s\".", event->ifName));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    if (NCM_SERVER_INTERFACE_STATUS_IS_IGNORED(l_ifStatus))
    {
        NCM_LOG_INFO(("The address is on an ignored interface (\"%s\"). Ignore also the address.",
                    l_ifStatus->Name));
        l_status = NCM_STATUS_OK;
        goto Error;
    }


    NCM_SERVER_XNET_IP_ADDR_TO_IFADDR(&l_address, &event->ipAddress);

    l_addressStatus = ncm_server_conf_address_search_by_value(l_ifStatus->AddressList, &l_address);
    if (NULL == l_addressStatus)
    {
        NCM_LOG_INFO(("Deletion of the address in the interface status \"%s\" succeeds.", event->ifName));
    }
    else
    {
        /* Update any additional information about the address. */
        ncm_server_xnet_ip_address_update_params(
                event->ifName,
                l_addressStatus,
                &event->ipAddress);

        if (NCM_ADDRESS_STATE_DUPLICATED == l_addressStatus->state)
        {
            NCM_LOG_WARN(("Received an event deletion for a duplicate address: keep the address in the interface status."));
        }
        else
        {
#if 1
            NCM_LOG_WARN(("Received an event deletion for a %s address still in status list: unexpected case.",
                    ncm_common_addressing_type_itos(l_addressStatus->addressingType)));
#else
            NCM_LOG_WARN(("Received an event deletion for a %s address: unexpected case, remove the address from the interface status.",
                    ncm_common_addressing_type_itos(l_addressStatus->addressingType)));
            l_status = ncm_server_conf_address_del_by_handle(
                    &l_ifStatus->AddressList,
                    l_addressStatus->addressHandle);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to delete the address status with handle %#x from interface \"%s\": %#x.",
                        l_addressStatus->addressHandle,
                        l_ifStatus->Name,
                        l_status));
                goto Error;
            }

            NCM_LOG_INFO(("Deleting the address status with handle %#x from interface \"%s\" succeeds.",
                    l_addressStatus->addressHandle,
                    l_ifStatus->Name));
#endif
        }

#if NOTIFY_AT_DELETION
        /* Notify the deletion. */
        ncm_server_main_ip_address_deleted_cb(
                event->ifName,
                &event->ipAddress.address,
                event->ipAddress.prefixLength);
#endif
    }

#if !NOTIFY_AT_DELETION
    /* Notify the deletion in any case. */
    ncm_server_main_ip_address_deleted_cb(
            event->ifName,
            &event->ipAddress.address,
            event->ipAddress.prefixLength);
#endif

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_ip_address_params_modified_cb(
        XNetIPAddressEvent    * event)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_ifStatus = NULL;
    NCM_IP_AddressHandle_t      l_addressHandle = NCM_IP_ADDRESS_ILLEGAL_HANDLE;
    ncm_server_conf_address_t * l_addressStatus = NULL;
    NCM_IF_Address_t            l_address;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_ip_address_params_modified_cb");

    NCM_COMMON_ASSERT( event != NULL );

    NCM_LOG_INFO(("Received an param modified notification from NETWORK_HELPER about the address on interface \"%s\":", event->ifName));
    NCM_SERVER_DISPLAY_XNET_IP_ADDR( event->ipAddress , INFO );


    l_ifStatus = ncm_server_main_find_interface_status_by_name(event->ifName);
    if (NULL==l_ifStatus)
    {
        NCM_LOG_ERROR(("No such interface named \"%s\".", event->ifName));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    if (NCM_SERVER_INTERFACE_STATUS_IS_IGNORED(l_ifStatus))
    {
        NCM_LOG_INFO(("The address is on an ignored interface (\"%s\"). Ignore also the address.",
                    l_ifStatus->Name));
        l_status = NCM_STATUS_OK;
        goto Error;
    }

    NCM_SERVER_XNET_IP_ADDR_TO_IFADDR(&l_address, &event->ipAddress);

    /* Search the address in the interface addresses list. */
    l_addressStatus = ncm_server_conf_address_search_by_value(
            l_ifStatus->AddressList,
            &l_address);
    if (NULL == l_addressStatus)
    {
        NCM_LOG_WARN(("Received a changed address event, but the address is not in interface status."));
        goto Error;
    }

    l_addressHandle = l_addressStatus->addressHandle;

    /* Refresh the address status with the new params. */
    NCM_SERVER_XNET_IP_ADDR_TO_CONF(l_addressStatus, &event->ipAddress);

    /* Update any additional information about the address. */
    ncm_server_xnet_ip_address_update_params(
            event->ifName,
            l_addressStatus,
            &event->ipAddress);

    NCM_LOG_INFO(("Parameters of address with handle %#x on interface \"%s\" have been modified.",
            l_addressHandle, l_ifStatus->Name));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

