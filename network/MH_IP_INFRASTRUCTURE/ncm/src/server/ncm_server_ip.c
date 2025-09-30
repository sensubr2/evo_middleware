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

#include <ncm_network_config.h>
#include <ncm_server_ip.h>
#include <ncm_server_address.h>

#include <ncm_server_main.h>    /* For ncm_server_main_find_interface_status_by_name. To move... */

#include <ncm_server_xnet_main.h>
#include <ncm_server_xnet_ip.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/

/*typedef struct ncm_server_interface_status; */


/***************************************************************************
 *          Enums
 ***************************************************************************/


/***************************************************************************
 *          Structures
 ***************************************************************************/



/***************************************************************************
 *          Functions
 ***************************************************************************/


#if 0
SYSTEM_STATUS ncm_server_ip_get_capabilities(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status  * interface,
                        NCM_IF_Capabilities_t  * capabilities)
{
    return NCM_STATUS_OK;
}


SYSTEM_STATUS ncm_server_ip_get_addresses(
                NCM_SESSION_Handle_t   sessionHandle,
                SYSTEMUTIL_DLIST_List_t interfaces_list,
                const NCM_IF_Name_t     ifName,
                NCM_IF_Address_t     * ifAddresses,
                uint32_t               ifNumAddresses,
                uint32_t             * ifNumAddressesReturned,
                uint32_t               ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ip_get_addresses");

    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( ifAddresses != NULL );
    NCM_COMMON_ASSERT( ifNumAddresses != 0U );
    NCM_COMMON_ASSERT( ifNumAddressesReturned != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL==l_interface->ip)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not an IP device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL!=l_interface->ip->get_addresses)
    {
        l_status = l_interface->ip->get_addresses(sessionHandle, l_interface,
                                            ifAddresses, ifNumAddresses,
                                            ifNumAddressesReturned, ifFilter);
        goto Error;
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for this interface."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_ip_get_nb_addresses(
                ncm_server_network_conf * sessionConfig,
                SYSTEMUTIL_DLIST_List_t interfaces_list,
                const NCM_IF_Name_t     ifName,
                uint32_t              * ifNumAddresses,
                uint32_t                ifFilter)
{
	SYSTEM_STATUS l_status = NCM_STATUS_OK;
	ncm_server_interface_status * l_interface = NULL;

	NCM_LOG_FN_ENTRY("ncm_server_ip_get_nb_addresses");

	NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
	NCM_COMMON_ASSERT( strlen(ifName) != 0U );
	NCM_COMMON_ASSERT( ifNumAddresses != NULL );


	NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

	if (NULL==l_interface->ip)
	{
		NCM_LOG_ERROR(("The interface \"%s\" is not an IP device.", ifName));
		l_status = NCM_STATUS_NOT_SUPPORTED;
		goto Error;
	}
	else if (NULL!=l_interface->ip->get_nb_addresses)
	{
		l_status = l_interface->ip->get_nb_addresses(NCM_SESSION_ILLEGAL_HANDLE, l_interface, ifNumAddresses, ifFilter);
	}
	else
	{
		NCM_LOG_ERROR(("No such API available for the interface \"%s\".", l_interface->Name));
		l_status = NCM_STATUS_FAILURE;
		goto Error;
	}

	Error:
	NCM_LOG_FN_EXIT(l_status);
	return l_status;
}


SYSTEM_STATUS ncm_server_ip_get_address(
                ncm_server_network_conf * sessionConfig,
                SYSTEMUTIL_DLIST_List_t interfaces_list,
                const NCM_IF_Name_t     ifName,
                uint32_t                addrIndex,
                NCM_IF_Address_t      * ifAddress,
                uint32_t                ifFilter)
{
	SYSTEM_STATUS l_status = NCM_STATUS_OK;
	ncm_server_interface_status * l_interface = NULL;

	NCM_LOG_FN_ENTRY("ncm_server_ip_get_address");

	NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
	NCM_COMMON_ASSERT( strlen(ifName) != 0U );
	NCM_COMMON_ASSERT( ifAddress != NULL );


	NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

	if (NULL==l_interface->ip)
	{
		NCM_LOG_ERROR(("The interface \"%s\" is not an IP device.", ifName));
		l_status = NCM_STATUS_NOT_SUPPORTED;
		goto Error;
	}
	else if (NULL!=l_interface->ip->get_address)
	{
		l_status = l_interface->ip->get_address(NCM_SESSION_ILLEGAL_HANDLE, l_interface, addrIndex, ifAddress, ifFilter);
	}
	else
	{
		NCM_LOG_ERROR(("No such API available for this interface \"%s\".", l_interface->Name));
		l_status = NCM_STATUS_FAILURE;
		goto Error;
	}

	Error:
	NCM_LOG_FN_EXIT(l_status);
	return l_status;
}


SYSTEM_STATUS ncm_server_ip_get_nb_addresses_2(
        ncm_server_interface_status_list_t interface_status_list,
        const NCM_IF_Name_t     ifName,
        uint32_t              * ifNumAddresses,
        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ip_get_nb_addresses_2");
    NCM_COMMON_ASSERT( interface_status_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( ifNumAddresses != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    /* Temporary hack: if the interface is local, look directly in the address status list. */
    if (NCM_IF_ACCESS_METHOD_LOCAL == l_interface->accessMethod)
    {
        l_status = ncm_server_conf_address_list_filter_count(
                l_interface->AddressList,
                ifNumAddresses,
                ifFilter);
    }
    else if (NULL==l_interface->ip)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not an IP device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    else if (NULL!=l_interface->ip->get_nb_addresses)
    {
        l_status = l_interface->ip->get_nb_addresses(NCM_SESSION_ILLEGAL_HANDLE, l_interface, ifNumAddresses, ifFilter);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", l_interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ip_add_address(
                ncm_server_interface_status_list_t interface_status_list,
                const NCM_IF_Name_t               ifName,
                const ncm_server_conf_address_t * ifAddressConf,
                const SYSTEMUTIL_CTX_Context    * ctx)
{
    SYSTEM_STATUS               l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ip_add_address");

    NCM_COMMON_ASSERT( interface_status_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( NULL != ifAddressConf );

    
    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);
    
    /* TODO: use the vt... */
    l_status = ncm_server_xnet_ip_add_address(
            l_interface,
            ifAddressConf,
            ctx);
#if 0
    if (NULL==l_interface->ip)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not an IP device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL!=l_interface->ip->add_address)
    {
        l_status = l_interface->ip->add_address(sessionHandle, l_interface, ifAddressConf);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for this interface \"%s\".", l_interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

#endif
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ip_add_address_2(
                ncm_server_interface_status_list_t interface_status_list,
                const NCM_IF_Name_t               ifName,
                const NCM_IF_Address_t          * ifAddress,
                NCM_IF_AddressingType_t           addressingType)
{
    SYSTEM_STATUS               l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;
    ncm_server_interface_status * l_interface = NULL;
    SYSTEMUTIL_CTX_Context l_ctx = ncm_server_main_get_context();

    NCM_LOG_FN_ENTRY("ncm_server_ip_add_address_2");

    NCM_COMMON_ASSERT( interface_status_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( NULL != ifAddress );

    
    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
                l_interface,
                interface_status_list,
                ifName);
    
    /* Allocate a temporary address config. */
    l_status = ncm_server_conf_address_alloc_and_init(
            &l_address_conf,
            addressingType);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the address on the interface \"%s\": %#x.",
                ifName,
                l_status));
        goto Error;
    }
    
    memcpy(&(l_address_conf->address), ifAddress, sizeof(l_address_conf->address));
    
    /* TODO: use the vt... */
    l_status = ncm_server_xnet_ip_add_address(
            l_interface,
            l_address_conf,
            &l_ctx);

    /* Free the l_address_conf in all cases. */
    ncm_server_conf_address_free(&l_address_conf);
    
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add address on the interface \"%s\": %#x.",
                ifName,
                l_status));
        NCM_COMMON_DISPLAY_ADDRESS(ifAddress, ERROR);
        goto Error;
    }
    
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ip_del_address(
        ncm_server_interface_status_list_t interface_status_list,
        const NCM_IF_Name_t               ifName,
        const ncm_server_conf_address_t * ifAddressConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ip_del_address");
    NCM_COMMON_ASSERT( interface_status_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( NULL != ifAddressConf );
    
    
    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);
    
    /* TODO: use the vt... */
    l_status = ncm_server_xnet_ip_del_address(
            l_interface,
            ifAddressConf);

#if 0
    if (NULL==l_interface->ip)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not an IP device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL!=l_interface->ip->del_address)
    {
        l_status = l_interface->ip->del_address(sessionHandle, l_interface, ifAddressConf);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for this interface \"%s\".", l_interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

#endif
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ip_get_gateway(
        NCM_SESSION_Handle_t   sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        NCM_IF_Address_t     * ifGwAddress,
        uint32_t               ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ip_get_gateway");

    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( ifGwAddress != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL==l_interface->ip)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not an IP device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL!=l_interface->ip->get_gateway)
    {
        l_status = l_interface->ip->get_gateway(sessionHandle, l_interface, ifGwAddress, ifFilter);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for this interface \"%s\".", l_interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ip_get_dns_addresses(
        NCM_SESSION_Handle_t    sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        NCM_IF_Address_t      * ifPrimaryDNSAddress,
        NCM_IF_Address_t      * ifSecondaryDNSAddress,
        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ip_get_dns_addresses");

    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( ifPrimaryDNSAddress != NULL );
    NCM_COMMON_ASSERT( ifSecondaryDNSAddress != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL==l_interface->ip)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not an IP device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    if (NULL!=l_interface->ip->get_dns_addresses)
    {
        l_status = l_interface->ip->get_dns_addresses(sessionHandle, l_interface,
                                            ifPrimaryDNSAddress, ifSecondaryDNSAddress, ifFilter);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for this interface \"%s\".", l_interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ip_get_addressing_type(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status_list_t interface_status_list,
        const NCM_IF_Name_t     ifName,
        NCM_IF_AddressingType_t * addressingType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ip_get_addressing_type");

    NCM_COMMON_ASSERT( interface_status_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( addressingType != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interface_status_list, ifName);

    if (NULL==l_interface->ip)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not an IP device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    if (NULL!=l_interface->ip->get_addressing_type)
    {
        l_status = l_interface->ip->get_addressing_type(sessionHandle, l_interface, addressingType);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", l_interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0
SYSTEM_STATUS ncm_server_ip_autoconf_set_config(
        ncm_server_interface_status   * interface_status,
        bool                            is_enabled,
        NCM_IP_AUTOCONF_Options_t       autoconf_options)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ip_autoconf_set_config");
    NCM_COMMON_ASSERT( interface_status != NULL );

    if (is_enabled)
    {
        l_status = ncm_server_xnet_ip_autoconf_enable(
                interface_status,
                autoconf_options);
    }
    else
    {
        l_status = ncm_server_xnet_ip_autoconf_disable(
                interface_status);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_ip_autoconf_enable(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        NCM_IP_AUTOCONF_Options_t           autoconf_options)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ip_autoconf_enable");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    l_status = ncm_server_xnet_ip_autoconf_enable(
            l_interface,
            autoconf_options);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ip_autoconf_disable(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ip_autoconf_disable");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    l_status = ncm_server_xnet_ip_autoconf_disable(
            l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ip_del_all_addresses_filter(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        uint32_t                            filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ip_del_all_addresses_filter");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    l_status = ncm_server_xnet_ip_del_all_addresses_filter(
            l_interface,
            filter);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


bool ncm_server_ip_is_v6_supported(void)
{
    return ncm_server_xnet_is_v6_supported();
}

bool ncm_server_ip_is_autoconf_supported(void)
{
    return ncm_server_xnet_is_autoconf_supported();
}


