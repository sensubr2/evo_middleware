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

#include <ncm_network_config.h>
#include <ncm_server_wanip.h>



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
SYSTEM_STATUS ncm_server_wanip_get_capabilities(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        NCM_WANIP_Capabilities_t  * capabilities)
{
    return NCM_STATUS_OK;
}
#endif

/*SYSTEM_STATUS NCM_IF_WANIP_IsNATEnabled(
        NCM_SESSION_Handle_t   sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t ifName,
        bool                 * isNATEnabled);*/

/* in NCM_IF ? */
/*SYSTEM_STATUS NCM_IF_WANIP_IsDNSEnabled(
SYSTEM_STATUS NCM_IF_WANIP_IsDNSNegociated(
        NCM_SESSION_Handle_t   sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t ifName,
        bool                 * isDNSEnabled);*/


SYSTEM_STATUS ncm_server_wanip_get_connection_status(
        NCM_SESSION_Handle_t   sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t ifName,
        NCM_WANIP_ConnectionStatus_t * connectionStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wanip_get_connection_status");

    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( connectionStatus != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL==l_interface->wanip)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not a WAN IP device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    if (NULL!=l_interface->wanip->get_connection_status) {
        l_status = l_interface->wanip->get_connection_status(sessionHandle, l_interface, connectionStatus);
    }
    else {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", ifName));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_wanip_get_last_connection_error(
        NCM_SESSION_Handle_t   sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t ifName,
        NCM_WANIP_ConnectionError_t * lastConnectionError)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_wanip_get_last_connection_error");

    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( lastConnectionError != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL==l_interface->wanip)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not a WAN IP device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    if (NULL!=l_interface->wanip->get_last_connection_error) {
        l_status = l_interface->wanip->get_last_connection_error(sessionHandle, l_interface, lastConnectionError);
    }
    else {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", ifName));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}





