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
#include <ncm_server_cablelink.h>



/***************************************************************************
 *          Functions
 ***************************************************************************/

#if 0
SYSTEM_STATUS ncm_server_cablelink_get_capabilities(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_Capabilities_t * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_cablelink_get_capabilities");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( capabilities != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL==l_interface->cablelink)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not a cable link device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL!=l_interface->cablelink->get_caps)
    {
        l_status = l_interface->cablelink->get_caps(sessionHandle, l_interface, capabilities);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for the interface \"%s\".", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }


    / * l_status = NCM_STATUS_OK; * /

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_cablelink_get_state(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_State_t * state)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_cablelink_get_state");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( state != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL==l_interface->cablelink)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not a cable link device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL!=l_interface->cablelink->get_state)
    {
        l_status = l_interface->cablelink->get_state(sessionHandle, l_interface, state);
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


SYSTEM_STATUS ncm_server_cablelink_get_info(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_Info_t * info)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_cablelink_get_info");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( info != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL==l_interface->cablelink)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not a cable link device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL!=l_interface->cablelink->get_info)
    {
        l_status = l_interface->cablelink->get_info(sessionHandle, l_interface, info);
    }
    else
    {
        NCM_LOG_ERROR(("No such API available for this interface \"%s\".", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    /* l_status = NCM_STATUS_OK; */

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



SYSTEM_STATUS ncm_server_cablelink_get_scan_status(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_ScanStatus_t * scanStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_cablelink_get_scan_status");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( scanStatus != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL==l_interface->cablelink)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not a cable link device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL!=l_interface->cablelink->get_scan_status)
    {
        l_status = l_interface->cablelink->get_scan_status(sessionHandle, l_interface, scanStatus);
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


SYSTEM_STATUS ncm_server_cablelink_set_scan_list(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        const NCM_CableLink_Frequency_t * frequencies,
                        uint32_t nbFreq)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_cablelink_get_scan_status");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( frequencies != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    if (NULL==l_interface->cablelink)
    {
        NCM_LOG_ERROR(("The interface \"%s\" is not a cable link device.", ifName));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }
    if (NULL!=l_interface->cablelink->set_scan_list)
    {
        l_status = l_interface->cablelink->set_scan_list(sessionHandle, l_interface, frequencies, nbFreq);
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





