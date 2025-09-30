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
#include <ncm_server_moca.h>
#include <ncm_server_main.h>


/***************************************************************************
 *          defines
 ***************************************************************************/


/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_CHECK_INTERFACE_MOCA_VT_GOTO_ERROR(l_interface) NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->moca, l_interface->Name)


/***************************************************************************
 *          Private functions
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_moca_get_capabilities_unsupported(
        ncm_server_interface_status   * interface,
        ncm_server_moca_capabilties_t * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_moca_get_capabilities_unsupported");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(capabilities != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_moca_configure_unsupported(
        ncm_server_interface_status       * interface,
        const ncm_moca_config_t           * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_moca_configure_unsupported");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_moca_get_config_unsupported(
        const ncm_server_interface_status   * interface,
        ncm_moca_config_t                   * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_moca_get_config_unsupported");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_moca_get_status_unsupported(
        const ncm_server_interface_status * interface,
        ncm_server_moca_status_t          * moca_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_moca_get_status_unsupported");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(moca_status != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_moca_enable_unsupported(
        ncm_server_interface_status   * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_moca_enable_unsupported");
    NCM_COMMON_ASSERT(interface != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_moca_disable_unsupported(
        ncm_server_interface_status   * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_moca_disable_unsupported");
    NCM_COMMON_ASSERT(interface != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_moca_get_capabilities(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName,
        ncm_server_moca_capabilties_t     * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_moca_get_capabilities");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( capabilities != NULL );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_MOCA_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->moca->get_capabilities, l_interface->Name);

    l_status = l_interface->moca->get_capabilities(l_interface, capabilities);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_moca_configure(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName,
        const ncm_moca_config_t           * mocaConfig)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_moca_configure");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( mocaConfig != NULL );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_MOCA_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->moca->configure, l_interface->Name);

    l_status = l_interface->moca->configure(l_interface, mocaConfig);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_moca_get_config(
        /*ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName,*/
        const ncm_server_interface_status * interface,
        ncm_moca_config_t                 * mocaConfig)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_moca_get_config");
    /*NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );*/
    NCM_COMMON_ASSERT( interface != NULL );
    NCM_COMMON_ASSERT( mocaConfig != NULL );

    /*NCM_GET_INTERFACE_STATUS_GOTO_ERROR(interface, interfaces_list, ifName);*/

    NCM_CHECK_INTERFACE_MOCA_VT_GOTO_ERROR(interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(interface->moca->get_config, interface->Name);

    l_status = interface->moca->get_config(interface, mocaConfig);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_moca_get_state(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName,
        NCM_MOCA_InterfaceState_t         * mocaState)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;
    ncm_server_moca_status_t    l_moca_status;

    NCM_LOG_FN_ENTRY("ncm_server_moca_get_state");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( mocaState != NULL );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_MOCA_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->moca->get_status, l_interface->Name);

    l_status = l_interface->moca->get_status(l_interface, &l_moca_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }
    *mocaState = l_moca_status.interfaceState;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_moca_enable(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_moca_enable");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_MOCA_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->moca->configure, l_interface->Name);

    l_status = l_interface->moca->enable(l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_moca_disable(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_moca_disable");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_MOCA_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->moca->configure, l_interface->Name);

    l_status = l_interface->moca->disable(l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_moca_get_current_frequency(
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName,
        NCM_MOCA_ChannelFrequency_t       * frequency)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;
    ncm_server_moca_status_t    l_moca_status;

    NCM_LOG_FN_ENTRY("ncm_server_moca_get_current_frequency");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( interfaces_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaces_list, ifName);

    NCM_CHECK_INTERFACE_MOCA_VT_GOTO_ERROR(l_interface);
    NCM_CHECK_INTERFACE_FUNC_POINTER_GOTO_ERROR(l_interface->moca->configure, l_interface->Name);

    l_status = l_interface->moca->get_status(l_interface, &l_moca_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    *frequency = l_moca_status.currentFrequency;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Global variables
 ***************************************************************************/

struct ncm_moca_vt g_moca_default_vt = {

        ncm_server_moca_get_capabilities_unsupported,
        ncm_server_moca_configure_unsupported,
        ncm_server_moca_get_config_unsupported,
        ncm_server_moca_get_status_unsupported,
        ncm_server_moca_enable_unsupported,
        ncm_server_moca_disable_unsupported
};

