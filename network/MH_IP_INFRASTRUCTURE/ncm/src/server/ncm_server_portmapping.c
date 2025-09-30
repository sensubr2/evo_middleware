/**
 ******************************************************************
 *
 * @file ncm_server_portmapping.c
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

#include <ncm_server_portmapping.h>

#include <ncm_network_config.h>
#include <ncm_server_util.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/


/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_CHECK_INTERFACE_PORT_MAPPING_VT_GOTO_ERROR(l_interface)             \
    do {                                                                        \
        if (NULL==l_interface->portmapping)                                     \
        {                                                                       \
            NCM_LOG_ERROR(("The interface \"%s\" is not Port Mapping capable.", ifName));   \
            l_status = NCM_STATUS_NOT_SUPPORTED;                                \
            goto Error;                                                         \
        }                                                                       \
    } while (0)


/***************************************************************************
 *          Private functions
 ***************************************************************************/


static SYSTEM_STATUS ncm_server_portmapping_get_capabilities_unsupported(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_get_capabilities_unsupported");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_portmapping_get_num_entries_unsupported(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t             * numEntries)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_get_num_entries_unsupported");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_portmapping_get_entries_unsupported(
                        NCM_SESSION_Handle_t        sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_PortMapping_t         * portMappingEntries,
                        uint32_t                    numEntries)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_get_entries_unsupported");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Add a Port Mapping and return the negotiated port. */
static SYSTEM_STATUS ncm_server_portmapping_add_entry_unsupported(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t     * portMapping,
                        NCM_Port_t                  * externalPort,
                        NCM_Time_t                  * leaseDuration)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_add_entry_unsupported");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Delete a Port Mapping */
static SYSTEM_STATUS ncm_server_portmapping_delete_entry_unsupported(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t * portMapping)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_delete_entry_unsupported");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_portmapping_get_capabilities(
        NCM_SESSION_Handle_t                sessionHandle,
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_get_capabilities");
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_PORT_MAPPING_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->portmapping->get_capabilities, l_interface->Name);

    l_status = l_interface->portmapping->get_capabilities(sessionHandle, l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_portmapping_get_num_entries(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status_list_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        uint32_t              * numEntries)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_get_num_entries");
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( numEntries != NULL );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_PORT_MAPPING_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->portmapping->get_num_entries, l_interface->Name);

    l_status = l_interface->portmapping->get_num_entries(sessionHandle, l_interface, numEntries);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_portmapping_get_entries(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status_list_t  interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        NCM_PortMapping_t     * portMappingEntries,
                        uint32_t                numEntries)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_get_num_entries");
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( NULL != portMappingEntries );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_PORT_MAPPING_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->portmapping->get_entries, l_interface->Name);

    l_status = l_interface->portmapping->get_entries(sessionHandle, l_interface, portMappingEntries, numEntries);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_portmapping_add_entry(
        NCM_SESSION_Handle_t        sessionHandle,
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t         ifName,
        const NCM_PortMapping_t   * portMapping,
        NCM_Port_t                * externalPort,
        NCM_Time_t                * leaseDuration)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_add_entry");
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( NULL != portMapping );
    NCM_COMMON_ASSERT( NULL != externalPort );
    NCM_COMMON_ASSERT( NULL != leaseDuration );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_PORT_MAPPING_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->portmapping->add_entry, l_interface->Name);

    l_status = l_interface->portmapping->add_entry(sessionHandle, l_interface, portMapping, externalPort, leaseDuration);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_portmapping_del_entry(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status_list_t  interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        const NCM_PortMapping_t * portMapping)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_del_entry");
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( NULL != portMapping );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_PORT_MAPPING_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->portmapping->delete_entry, l_interface->Name);

    l_status = l_interface->portmapping->delete_entry(sessionHandle, l_interface, portMapping);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Global variables
 ***************************************************************************/

ncm_portmapping_vt_t g_portmapping_default_vt = {

        ncm_server_portmapping_get_capabilities_unsupported,
        ncm_server_portmapping_get_num_entries_unsupported,
        ncm_server_portmapping_get_entries_unsupported,
        ncm_server_portmapping_add_entry_unsupported,
        ncm_server_portmapping_delete_entry_unsupported
};


