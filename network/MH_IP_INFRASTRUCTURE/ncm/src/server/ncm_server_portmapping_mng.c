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

#include <ncm_server_portmapping_mng.h>
#include <ncm_server_portmapping.h>
#include <ncm_server_ip.h>
#include <ncm_server_main.h>



/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_UPNP_IGD 1


/***************************************************************************
 *          Structures
 ***************************************************************************/


/*! @brief  Port mapping manager structure. */
typedef struct
{
    ncm_portmapping_list_t                  portMappingList;
    ncm_server_conf_portmapping_wan_ctx_t   wanCtx;
} ncm_portmapping_mng_t;


/***************************************************************************
 *          Global variables
 ***************************************************************************/

/*! @brief  Port mapping manager instance. */
static ncm_portmapping_mng_t s_pm_mng;


/***************************************************************************
 *          Private functions
 ***************************************************************************/

/*! @brief  Free the previous list, and set the new one. Provided list pointer is reset. */
static SYSTEM_STATUS ncm_server_portmapping_mng_set_list(
        ncm_portmapping_list_t * new_pm_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_mng_set_list");

    l_status = ncm_server_conf_portmapping_free_list(&s_pm_mng.portMappingList);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free the current Port Mapping list: %#x.", l_status));
        goto Error;
    }

    s_pm_mng.portMappingList = *new_pm_list;
    *new_pm_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Return true if the provided WAN context is ready to apply PM. */
static bool ncm_server_conf_portmapping_wan_ctx_is_ready(
        const ncm_server_conf_portmapping_wan_ctx_t * pm_ctx)
{
    bool l_is_ready = false;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_wan_ctx_is_ready");

    l_is_ready = (0 != strncmp(pm_ctx->defaultWANif, "", sizeof(pm_ctx->defaultWANif)));
    l_is_ready = ncm_common_check_sockaddr_storage(&pm_ctx->defaultWANaddr, NCM_COMMON_ADDRESS_REJECT_ANY) || l_is_ready;

    NCM_LOG_INFO(("Port Mapping WAN context is%s ready:", l_is_ready ? "" : " not"));
    NCM_LOG_INFO(("WAN interface: \"%s\"", pm_ctx->defaultWANif));
    NCM_LOG_INFO(("WAN address:"));
    NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(&pm_ctx->defaultWANaddr, 0U, INFO);

    return l_is_ready;
}


#if (defined(NCM_NGI_HELPER) || defined(NCM_UPNP_IGD))

/*! @brief  Return true if the WAN context has changed. */
static bool ncm_server_conf_portmapping_wan_ctx_has_changed(
        const ncm_server_conf_portmapping_wan_ctx_t * old_pm_ctx,
        const ncm_server_conf_portmapping_wan_ctx_t * new_pm_ctx)
{
    bool l_has_changed = false;
    l_has_changed = (0 != memcmp(old_pm_ctx, new_pm_ctx, sizeof(*old_pm_ctx)));
    return l_has_changed;
}


/*! @brief  Update the WAN context and process the PM list if needed. */
static void ncm_server_conf_portmapping_wan_ctx_update(
        const ncm_server_conf_portmapping_wan_ctx_t * pm_ctx)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_wan_ctx_update");

    if (ncm_server_conf_portmapping_wan_ctx_is_ready(pm_ctx))
    {
        if (ncm_server_conf_portmapping_wan_ctx_has_changed(&s_pm_mng.wanCtx, pm_ctx))
        {
            memcpy(&s_pm_mng.wanCtx, pm_ctx, sizeof(s_pm_mng.wanCtx));

            /* Propagate this new address to all port mapping entries. */
            NCM_LOG_INFO(("Port Mapping context has changed and is ready. Processing the PM list..."));

            l_status = ncm_server_conf_portmapping_apply_wan_ctx(
                    s_pm_mng.portMappingList,
                    &s_pm_mng.wanCtx);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to apply the new WAN context on Port Mapping list: %#x.", l_status));
                goto Error;
            }
        }
        else {
            NCM_LOG_INFO(("Port Mapping context is ready but has not changed."));
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


/*! @brief  Event callback when the IP_CONFIG_UP is received on WAN interface. */
static void ncm_server_conf_portmapping_wanip_up_event_cb(const NCM_SESSION_Event_t * event, void *user_ctx)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    uint32_t        l_ifNumAddresses = 0U;
    NCM_IF_Address_t l_ifAddress;
    ncm_server_conf_portmapping_wan_ctx_t l_pm_ctx;


    NCM_LOG_FN_ENTRY("ncm_server_conf_portmapping_wanip_up_event_cb");

    NCM_COMMON_ASSERT( NULL != event );
    NCM_COMMON_UNUSED_PARAM(user_ctx);


    NCM_LOG_INFO(("Received IP_CONFIG_UP on default WAN interface \"%s\".",
            event->ncm_event_u.interface));

    /* Check the interface name is the one we are waiting for. */
    if (0 != strncmp(s_pm_mng.wanCtx.defaultWANif, event->ncm_event_u.interface, sizeof(s_pm_mng.wanCtx.defaultWANif)))
    {
        NCM_LOG_ERROR(("Received IP_CONFIG_UP for wrong default WAN interface \"%s\" (waiting for \"%s\").",
                    event->ncm_event_u.interface,
                    s_pm_mng.wanCtx.defaultWANif));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }


    /* Init the new wan context. */
    memcpy(&l_pm_ctx, &s_pm_mng.wanCtx, sizeof(l_pm_ctx));

    /* Get the default WAN address. */
    l_status = ncm_server_ip_get_nb_addresses(
            NULL,
            l_pm_ctx.interfaceStatusList,
            l_pm_ctx.defaultWANif,
            &l_ifNumAddresses, 0U);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to count the number of addresses on the interface \"%s\": %lx.",
                l_pm_ctx.defaultWANif, l_status));
        goto Error;
    }
    if (0U == l_ifNumAddresses)
    {
        NCM_LOG_ERROR(("No external address currently on interface \"%s\". ",
                l_pm_ctx.defaultWANif));
        goto Error;
    }

    l_status = ncm_server_ip_get_address(
            NULL,
            l_pm_ctx.interfaceStatusList,
            l_pm_ctx.defaultWANif,
            0U, &l_ifAddress, 0U);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get first IP address on the interface \"%s\": %lx.",
                l_pm_ctx.defaultWANif, l_status));
        goto Error;
    }
    ncm_server_util_if_addr_to_sockaddr_storage(
            &l_pm_ctx.defaultWANaddr,
            &l_ifAddress);

    NCM_LOG_INFO(("New WAN address on the interface \"%s\":", event->ncm_event_u.interface));
    NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(&s_pm_mng.wanCtx.defaultWANaddr, 0U, INFO);


    /* Update the context and apply it to the PM list. */
    ncm_server_conf_portmapping_wan_ctx_update(&l_pm_ctx);

Error:
    NCM_LOG_FN_EXIT(l_status);
}
#endif /* NCM_NGI_HELPER */


/***************************************************************************
 *          Public functions
 ***************************************************************************/

#if (defined(NCM_NGI_HELPER) || defined(NCM_UPNP_IGD))

/*! @brief  Event handler when the IP_CONFIG_UP is received on WAN interface. */
SYSTEM_STATUS ncm_server_portmapping_mng_handle_wanip_up_event(const NCM_IF_Name_t ifName)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    NCM_SESSION_Event_t l_event;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_mng_handle_wanip_up_event");

    ncm_server_event_ifname_content_init(
            &l_event,
            NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP,
            ifName);

    NCM_LOG_INFO(("Received IP_CONFIG_UP on WAN interface \"%s\".",
            ifName));

    /* Check the interface name is the one we are waiting for. */
    (void)ncm_server_conf_portmapping_wanip_up_event_cb(&l_event, NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Callback for interface added. */
SYSTEM_STATUS ncm_server_portmapping_mng_append_interface(
        ncm_server_interface_status_list_t      interfaceStatusList,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
#if 0
    NCM_IF_Type_t   l_type;
#endif
    NCM_SESSION_Event_t l_wanip_up_event = {
            .events = NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP,
            .ncm_event_u = { .interface = ""} };

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_mng_append_interface");

    NCM_COMMON_UNUSED_PARAM(ctx);

#if 0
    l_status = ncm_server_interface_get_type(
            interfaceStatusList,
            ifName,
            &l_type);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("unable to get type of interface \"%s\": %#x.",
                ifName, l_status));
        goto Error;
    }
    NCM_LOG_INFO(("interface type: %#x", l_type));

    /* For now, use the DOCSIS type as criteria for default WAN interface.
     * Should get WAN IP - Port Mapping capabilities instead. */
    if (NCM_IF_TYPE_DOCSIS != l_type) {
        goto Error;
    }
#else

    l_status = ncm_server_portmapping_get_capabilities(
            NCM_SESSION_ILLEGAL_HANDLE,
            interfaceStatusList,
            ifName);
    if (NCM_STATUS_NOT_SUPPORTED == l_status)
    {
        /* Not a suitable interface for Port Mapping.
         * Exit with success.
         */
        l_status = NCM_STATUS_OK;
        goto Error;
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Unable to get Port Mapping capabilities of interface \"%s\": %#x.",
                ifName, l_status));
        goto Error;
    }
    else
    {
        /* MISRA */
    }
#endif

    s_pm_mng.wanCtx.interfaceStatusList = interfaceStatusList;
    strncpy(s_pm_mng.wanCtx.defaultWANif, ifName, sizeof(s_pm_mng.wanCtx.defaultWANif));
    NCM_LOG_INFO(("Updated the default WAN interface: \"%s\".",
            s_pm_mng.wanCtx.defaultWANif));

    /* Register for WAN IP address events on this interface. */
    strncpy(l_wanip_up_event.ncm_event_u.interface,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_status = ncm_server_main_event_subscribe(
            &l_wanip_up_event,
            ncm_server_conf_portmapping_wanip_up_event_cb,
            &s_pm_mng.wanCtx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to register for %s event on interface \"%s\": %#x.",
                ncm_common_event_itos(l_wanip_up_event.events),
                ifName, l_status));

        /* Exit with success anyway. */
        l_status = NCM_STATUS_OK;
        goto Error;
    }


Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Callback for interface removed. */
SYSTEM_STATUS ncm_server_portmapping_mng_interface_removed(
        ncm_server_interface_status_list_t      interfaceStatusList,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    NCM_SESSION_Event_t l_wanip_up_event = {
                .events = NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP,
                .ncm_event_u = { .interface = ""} };

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_mng_interface_removed");

    NCM_COMMON_UNUSED_PARAM(interfaceStatusList);
    NCM_COMMON_UNUSED_PARAM(ctx);


    /* If this is the WAN interface we registered, unregister it. */
    if (0 == strncmp(s_pm_mng.wanCtx.defaultWANif,
                ifName,
                sizeof(NCM_IF_Name_t)))
    {
        /* Update the WAN context. */
        strncpy(s_pm_mng.wanCtx.defaultWANif, "", sizeof(NCM_IF_Name_t));
        memset(&s_pm_mng.wanCtx.defaultWANaddr, 0, sizeof(s_pm_mng.wanCtx.defaultWANaddr));


        strncpy(l_wanip_up_event.ncm_event_u.interface,
                    ifName,
                    sizeof(NCM_IF_Name_t));

        l_status = ncm_server_main_event_unsubscribe(
                &l_wanip_up_event,
                ncm_server_conf_portmapping_wanip_up_event_cb,
                &s_pm_mng.wanCtx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to unregister for %s event on interface \"%s\": %#x.",
                    ncm_common_event_itos(l_wanip_up_event.events),
                    ifName, l_status));

            /* Exit with success anyway. */
            l_status = NCM_STATUS_OK;
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif  /* NCM_NGI_HELPER */


SYSTEM_STATUS ncm_server_portmapping_mng_get_entry_by_descr(
        const char            * description,
        NCM_PortMapping_t     * portMapping,
        NCM_PortMapping_Handle_t * portMappingHandle)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_mng_get_entry_by_descr");

    NCM_COMMON_ASSERT( NULL != description );
    NCM_COMMON_ASSERT( NULL != portMappingHandle );
    NCM_COMMON_ASSERT( NULL != portMapping );


    l_status = ncm_server_conf_portmapping_get_entry_by_descr(
            s_pm_mng.portMappingList,
            description,
            portMapping,
            portMappingHandle);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_portmapping_mng_get_entry_by_handle(
        NCM_PortMapping_Handle_t portMappingHandle,
        NCM_PortMapping_t     * portMapping)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_mng_get_entry_by_handle");

    NCM_COMMON_ASSERT( NULL != portMapping );

    l_status = ncm_server_conf_portmapping_get_entry_by_handle(
            s_pm_mng.portMappingList,
            portMappingHandle,
            portMapping);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_portmapping_mng_add_entry(
        const NCM_PortMapping_t * portMapping,
        NCM_PortMapping_Handle_t * portMappingHandle,
        SYSTEMUTIL_CTX_Context  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_portmapping_list_t newPMList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_mng_add_entry");

    NCM_COMMON_ASSERT( NULL != portMapping );
    NCM_COMMON_ASSERT( NULL != portMappingHandle );
    NCM_COMMON_ASSERT( NULL != ctx );


    l_status = ncm_server_conf_portmapping_copy_list(
            &newPMList,
            s_pm_mng.portMappingList,
            ctx);
    if ( !SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to copy PM list: %#x.", l_status));
        goto Error;
    }

    l_status = ncm_server_conf_portmapping_add_entry(
            &newPMList,
            portMapping,
            portMappingHandle,
            ctx);
    if ( !SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to add PM \"%s\" in list: %#x.",
                portMapping->description, l_status));
        goto Error;
    }


    /* If WAN context is ready, try to apply the new list.
     * Otherwise, commit the changes.
     */
    if (ncm_server_conf_portmapping_wan_ctx_is_ready(&s_pm_mng.wanCtx))
    {
        l_status = ncm_server_conf_portmapping_apply(
                s_pm_mng.portMappingList,
                newPMList,
                &s_pm_mng.wanCtx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to apply PM list: %#x.", l_status));
            goto Error;
        }
    }

    /* Even if the PM WAN context is not ready, store the new list. */
    l_status = ncm_server_portmapping_mng_set_list(&newPMList);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to set new PM list: %#x.", l_status));
        goto Error;
    }


Error:
    (void)ncm_server_conf_portmapping_free_list(&newPMList);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_portmapping_mng_delete_entry_by_handle(
        NCM_PortMapping_Handle_t    portMappingHandle,
        SYSTEMUTIL_CTX_Context      ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_portmapping_list_t newPMList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_portmapping_mng_delete_entry_by_handle");


    l_status = ncm_server_conf_portmapping_copy_list(
            &newPMList,
            s_pm_mng.portMappingList,
            ctx);
    if ( !SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to copy PM list: %#x.", l_status));
        goto Error;
    }

    l_status = ncm_server_conf_portmapping_delete_entry_by_handle(
                &newPMList,
                portMappingHandle);
    if ( !SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to delete PM with handle %#x from list: %#x.",
                portMappingHandle, l_status));
        goto Error;
    }


    /* If WAN context is ready, try to apply the new list.
     * Otherwise, commit the changes.
     */
    if (ncm_server_conf_portmapping_wan_ctx_is_ready(&s_pm_mng.wanCtx))
    {
        l_status = ncm_server_conf_portmapping_apply(
                s_pm_mng.portMappingList,
                newPMList,
                &s_pm_mng.wanCtx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to apply PM list: %#x.", l_status));
            goto Error;
        }
    }

    /* Even if the PM WAN context is not ready, store the new list. */
    l_status = ncm_server_portmapping_mng_set_list(&newPMList);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to set new PM list: %#x.", l_status));
        goto Error;
    }

Error:
    l_status = ncm_server_conf_portmapping_free_list(&newPMList);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to free the PM list: %#lx.", l_status));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_portmapping_mng_is_entry_added(
        NCM_PortMapping_Handle_t    portMappingHandle,
        bool                      * isActive)
{
    NCM_LOG_FN_ENTRY("ncm_server_portmapping_mng_is_entry_added");

    NCM_COMMON_ASSERT( NULL != isActive );

    /* Check the PM exist: we assume it does because we won't here otherwise. */

    /* It will be active if WAN context is ready. */
    *isActive = ncm_server_conf_portmapping_wan_ctx_is_ready(&s_pm_mng.wanCtx);

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return NCM_STATUS_OK;
}


SYSTEM_STATUS ncm_server_portmapping_mng_init(void)
{
    NCM_LOG_FN_ENTRY(("ncm_server_portmapping_mng_init"));

    memset(&s_pm_mng, 0, sizeof(s_pm_mng));
    s_pm_mng.portMappingList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    s_pm_mng.wanCtx.interfaceStatusList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    strncpy(s_pm_mng.wanCtx.defaultWANif, "", sizeof(s_pm_mng.wanCtx.defaultWANif));
    /*.defaultWANaddr,*/

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return NCM_STATUS_OK;
}


SYSTEM_STATUS ncm_server_portmapping_mng_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_portmapping_mng_term"));

    l_status = ncm_server_conf_portmapping_free_list(&s_pm_mng.portMappingList);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free PM list: %#x.", l_status));
    }
    memset(&s_pm_mng, 0, sizeof(s_pm_mng));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

