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

#include <ncm_server_util.h>
#include <ncm_server_dhcp_server.h>
#include <ncm_network_config.h>



/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_CHECK_INTERFACE_DHCPS_VT_GOTO_ERROR(l_interface) NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->dhcp_server, l_interface->Name)



/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_dhcp_server_get_addresses_pool(
        NCM_SESSION_Handle_t    sessionHandle,
        ncm_server_interface_status_list_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        struct sockaddr_storage * poolStartAddress,
        struct sockaddr_storage * poolEndAddress,
        uint32_t                poolFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_server_get_addresses_pool");

    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( NULL != poolStartAddress );
    NCM_COMMON_ASSERT( NULL != poolEndAddress );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_DHCPS_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->dhcp_server->get_addresses_pool, l_interface->Name);

    l_status = l_interface->dhcp_server->get_addresses_pool(sessionHandle, l_interface, poolStartAddress, poolEndAddress, poolFilter);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


