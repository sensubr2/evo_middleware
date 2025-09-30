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
#include <ncm_server_xnet_main.h>
#include <ncm_server_xnet_interface.h>
#include <ncm_server_xnet_ip.h>
#include <ncm_server_xwifi.h>
#include <ncm_server_xmoca.h>
#include <ncm_network_config.h>



/***************************************************************************
 *          Macros
 ***************************************************************************/


/***************************************************************************
 *          Global variables
 ***************************************************************************/

extern SYSTEMUTIL_THR_Mutex_t   g_xnet_mutex;
#define NCM_XNET_MUTEX_STR   "g_xnet_mutex"


/***************************************************************************
 *          Static functions
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_xnet_interface_init(
        ncm_server_interface_status * interface_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
#ifndef CQ177024
    uint32_t l_carrier = 0U;
#endif /* CQ177024 */

    NCM_LOG_FN_ENTRY("ncm_server_xnet_interface_init");
    NCM_COMMON_ASSERT( NULL != interface_status );


	NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    /* Get the hardware address of the interface at the boot */
    if (xnet_if_get_hw_address(interface_status->Name,
                (XNetHWAddress *)(void *)
                &interface_status->HWAddress) != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Failed to get the hardware address of interface \"%s\".",
                interface_status->Name));

        memset(&interface_status->HWAddress, 0, sizeof(interface_status->HWAddress));
    }

#ifndef CQ177024
    /* Get the physical media status of the interface at the boot */
    if (NCM_SERVER_INTERFACE_STATUS_IS_CARRIER_DETECTABLE(interface_status))
    {
        if (xnet_media_get_physical_status(interface_status->Name,
                    (XNetPhysicalMediaSettings *)(void *)
                    &interface_status->MediaStatus,
                    &l_carrier) != 0)
        {
            NCM_COMMON_PRINT_ERRNO();
            NCM_LOG_WARN(("Failed to get the physical media status of interface \"%s\".",
                    interface_status->Name));

            memset(&interface_status->MediaStatus, 0, sizeof(interface_status->MediaStatus));

            /* As we don't know the correct status, let the upper layer try. */
            l_carrier = (uint32_t)XNET_MEDIA_CARRIER_DETECTED;
            /* In order to avoid polling the interface again. */
            NCM_COMMON_BITFIELD_UNSET_BIT(interface_status->attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_CARRIER_DETECTABLE);
        }

        interface_status->Carrier = (l_carrier == (uint32_t)XNET_MEDIA_CARRIER_DETECTED);
    }
    else
    {
        /* CQ1462723/1548633: notify the link layer up/down only for Ethernet interface.
         * Otherwise, it will be notified using event specific callback
         * like "MoCA node joined", or "WiFi connected".
         */
        if ((interface_status->type != NCM_IF_TYPE_MOCA) &&
            (interface_status->type != NCM_IF_TYPE_WIFI))
        {
            /* If the Ethernet carrier can not be detected, we support that it is present. */
            interface_status->Carrier = true;
        }
    }
#else /* !CQ177024 */
    /*
     * For PDL CDC1, as the ETHTOOL doesn't work
     * CQ177024: Ethtool ioctl seems to not be supported by the ethernet drivers.
     * the carrier is forced as detected.
     */
    interface_status->Carrier = true;
#endif /* !CQ177024 */

    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
#if 0 /* Unused for now. */
    /* Init the IP layer of the interface. */
    l_status = ncm_server_xnet_ip_init(interface_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to init the IP layer for the interface \"%s\": %#x.",
                interface_status->Name,
                l_status));
        
        /* Continue with success. */
        l_status = NCM_STATUS_OK;
    }
#endif

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_interface_get_hardware_address(
        const ncm_server_interface_status * interface_status,
        NCM_IF_HWAddress_t                * hwAddress)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_interface_get_hardware_address");
    NCM_COMMON_ASSERT( NULL != interface_status );

	
	NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
	
    l_ret = xnet_if_get_hw_address(
            interface_status->Name, 
            (XNetHWAddress *)(void *)hwAddress);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to get hardware address of interface \"%s\": %#x.",
                interface_status->Name,
                l_status));
        goto Error;
    }

    NCM_LOG_INFO(("Get hardware address %s[%s] on interface \"%s\".",
            (NCM_IF_HW_ADDR_TYPE_ETHERNET == hwAddress->addressType) ? "Ethernet" : "Unknwon type",
            ncm_mac_to_string(hwAddress->address.ethernet),
            interface_status->Name));

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
	
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_interface_set_mtu(
        const ncm_server_interface_status * interface_status,
        uint32_t                            mtu)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_interface_set_mtu");
    NCM_COMMON_ASSERT( NULL != interface_status );
	
	
	NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_INFO(("Set MTU %lu on interface \"%s\".",
            mtu,
            interface_status->Name));

    l_ret = xnet_if_set_MTU(interface_status->Name, mtu);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to set MTU %#x on interface \"%s\": %#x.",
                mtu,
                interface_status->Name,
                l_status));
        goto Error;
    }

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_interface_get_mtu(
        const ncm_server_interface_status * interface_status,
        uint32_t                          * mtu)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_interface_get_mtu");
    NCM_COMMON_ASSERT( NULL != interface_status );


    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    l_ret = xnet_if_get_MTU(interface_status->Name, mtu);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to get MTU on interface \"%s\": %#x.",
                interface_status->Name,
                l_status));
        goto Error;
    }

    NCM_LOG_INFO(("Get MTU %lu on interface \"%s\".",
            (*mtu),
            interface_status->Name));

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_interface_set_flags(
        const ncm_server_interface_status * interface_status,
        uint32_t                            flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_interface_set_flags");
    NCM_COMMON_ASSERT( NULL != interface_status );


    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    NCM_LOG_INFO(("Set flags %#x on interface \"%s\".",
            flags,
            interface_status->Name));

    l_ret = xnet_if_set_flags(interface_status->Name, flags);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to set flags %#x on interface \"%s\": %#x.",
                flags,
                interface_status->Name,
                l_status));
        goto Error;
    }

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_interface_get_flags(
        const ncm_server_interface_status * interface_status,
        uint32_t                          * flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_interface_get_flags");
    NCM_COMMON_ASSERT( NULL != interface_status );


    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    l_ret = xnet_if_get_flags(interface_status->Name, flags);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to get flags on interface \"%s\": %#x.",
                interface_status->Name,
                l_status));
        goto Error;
    }

    NCM_LOG_INFO(("Get flags %#x on interface \"%s\".",
            (*flags),
            interface_status->Name));

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_interface_is_link_local_net_set(
        const ncm_server_interface_status * interface_status,
        bool                              * isLinkLocalNetSet)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_flags = 0U, l_count = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_interface_is_link_local_net_set");
    NCM_COMMON_ASSERT( NULL != interface_status );
    NCM_COMMON_ASSERT( NULL != isLinkLocalNetSet );

    
    /* Don't bother to count the addresses or get the flags if the carrier is not set. */
    if (interface_status->Carrier == true)
    {
        l_status = ncm_server_conf_address_list_filter_count(
                interface_status->AddressList,
                &l_count,
                NCM_FILTER_IPV4_ENTRIES);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to count interface \"%s\" IPv4 addresses: %#x.",
                    interface_status->Name,
                    l_status));
            goto Error;
        }
    
        /* Get the interface flags. */
        l_status = ncm_server_xnet_interface_get_flags(
                interface_status,
                &l_flags);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get interface \"%s\" flags: %#x.",
                    interface_status->Name,
                    l_status));
            goto Error;
        }
    }
    
    NCM_LOG_INFO(("Interface \"%s\": link layer %s, flag %s, %d IPv4 addresses.",
            interface_status->Name,
            NCM_COMMON_BOOL_TO_UP_STR(interface_status->Carrier),
            NCM_COMMON_BOOL_TO_UP_STR(l_flags),
            l_count));
        
    
    *isLinkLocalNetSet = (interface_status->Carrier == true) &&
                        (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_flags, (uint32_t)NCM_IF_FLAG_UP)) &&
                        (l_count > 0U);      

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_interface_create(
        ncm_server_interface_status  ** interface_status,
        const NCM_IF_Name_t             interface_name,
        uint32_t                        interface_attributes)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface_status = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_interface_create");
    NCM_COMMON_ASSERT( interface_status != NULL );

    l_status = ncm_server_interface_status_create(
            &l_interface_status,
            interface_name,
            NCM_IF_TYPE_ETH,
            NCM_IF_ACCESS_METHOD_LOCAL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create the current status of interface \"%s\": %#x.",
                interface_name,
                l_status));
        goto Error;
    }

    l_interface_status->attributes = interface_attributes;

#ifdef MOCA_SUPPORTED
    /* Check whether the interface has MoCA capabilities. */
    l_status = ncm_server_xmoca_interface_init(l_interface_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
#ifdef CQ1522307
        /* CQ1522307: MoCA helper does not return ENOTSUP as it should. Ignore the error. */
        NCM_LOG_WARN(("CQ1522307: xmoca capabilities on interface \"%s\" failed (IGNORED): %#x.",
                l_interface_status->Name, l_status));
        l_status = NCM_STATUS_OK;
#else
        NCM_LOG_ERROR(("Failed to init interface \"%s\" xmoca capabilities: %#x.",
                l_interface_status->Name, l_status));
        goto Error;
#endif
    }
#endif

#ifdef WIFI_SUPPORTED
    /* Check whether the interface has WiFi capabilities. */
    l_status = ncm_server_xwifi_interface_init(l_interface_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to init interface \"%s\" xwifi capabilities: %#x.",
                l_interface_status->Name, l_status));
        goto Error;
    }
#endif /*WIFI_SUPPORTED*/

    l_status = ncm_server_xnet_interface_init(l_interface_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to init interface \"%s\" xnet capabilities: %#x.",
                l_interface_status->Name, l_status));
        goto Error;
    }

Error:
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        ncm_server_interface_status_free(&l_interface_status);
    }

    *interface_status = l_interface_status;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

