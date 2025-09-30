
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

#include <string.h>

#include <ncm_network_config.h>
#include <ncm_server_dhcp_alg.h>



SYSTEM_STATUS ncm_server_dhcp_alg_get_capabilities(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_Capabilities_t * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_alg_get_capabilities");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( capabilities != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL == l_interface->dhcp_alg)
    {
        /* Do not print ERROR log if DHCP ALG is not supported, as the client will call this function to know it.  */
        NCM_LOG_INFO(("The interface \"%s\" does not support DHCP ALG methods.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    if (NULL != l_interface->dhcp_alg->get_capabilities)
    {
        l_status = l_interface->dhcp_alg->get_capabilities(sessionHandle, l_interface, capabilities);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



SYSTEM_STATUS ncm_server_dhcp_alg_get_info(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_Info_t   * info)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_alg_get_info");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( info != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL == l_interface->dhcp_alg)
    {
        NCM_LOG_ERROR(("The interface \"%s\" does not support DHCP ALG methods.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL != l_interface->dhcp_alg->get_info)
    {
        l_status = l_interface->dhcp_alg->get_info(sessionHandle, l_interface, info);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_dhcp_alg_set_config(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					const NCM_DHCP_ALG_Config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_alg_set_config");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( config != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL == l_interface->dhcp_alg)
    {
        NCM_LOG_ERROR(("The interface \"%s\" does not support DHCP ALG methods.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL != l_interface->dhcp_alg->set_config)
    {
        l_status = l_interface->dhcp_alg->set_config(sessionHandle, l_interface, config);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_dhcp_alg_get_config(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_Config_t * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_alg_get_config");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( config != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL == l_interface->dhcp_alg)
    {
        NCM_LOG_ERROR(("The interface \"%s\" does not support DHCP ALG methods.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL != l_interface->dhcp_alg->get_config)
    {
        l_status = l_interface->dhcp_alg->get_config(sessionHandle, l_interface, config);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



SYSTEM_STATUS ncm_server_dhcp_alg_initiate_search(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					uint32_t numInterfaces,
					const NCM_DHCP_ALG_InterfaceInfo_t * interfaces)

{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_alg_initiate_search");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( interfaces != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL == l_interface->dhcp_alg)
    {
        NCM_LOG_ERROR(("The interface \"%s\" does not support DHCP ALG methods.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL != l_interface->dhcp_alg->initiate_search)
    {
        l_status = l_interface->dhcp_alg->initiate_search(sessionHandle, l_interface, numInterfaces, interfaces);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



SYSTEM_STATUS ncm_server_dhcp_alg_cancel_search(
		NCM_SESSION_Handle_t    sessionHandle,
		SYSTEMUTIL_DLIST_List_t interfaces_list,
		const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_alg_cancel_search");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL == l_interface->dhcp_alg)
    {
        NCM_LOG_ERROR(("The interface \"%s\" does not support DHCP ALG methods.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL != l_interface->dhcp_alg->cancel_search)
    {
        l_status = l_interface->dhcp_alg->cancel_search(sessionHandle, l_interface);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dhcp_alg_get_search_status(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_SearchStatus_t * searchStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dhcp_alg_get_search_status");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( searchStatus != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL == l_interface->dhcp_alg)
    {
        NCM_LOG_ERROR(("The interface \"%s\" does not support DHCP ALG methods.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL != l_interface->dhcp_alg->get_search_status)
    {
        l_status = l_interface->dhcp_alg->get_search_status(sessionHandle, l_interface, searchStatus);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    /* l_status = NCM_STATUS_OK; */

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
