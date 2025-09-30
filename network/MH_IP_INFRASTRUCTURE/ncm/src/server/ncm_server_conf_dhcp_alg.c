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

#include <ncm_server_main.h>  /* For scheduling the DHCP leases renew. */

#include <ncm_network_config.h>
#include <ncm_server_dhcp_alg.h>
#include <ncm_server_conf_dhcp_alg.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/


/***************************************************************************
 *          Structures
 ***************************************************************************/

/*! @brief  Structure containing the DHCP ALG config of an interface. */
struct ncm_dhcp_alg_config {
    bool                    is_remote;      /*!< @brief  Indicate the config is remote, which means it must be read from the interface status. */
    NCM_DHCP_ALG_Config_t   config;         /*!< @brief  contains the current DHCP ALG configuration on this interface. */
};


/*! @brief  Context for the DHCP ALG apply process. */
typedef struct
{
    ncm_server_interface_status_list_t  interfaces_list;    /*!< @brief  Interfaces status list used during the apply process. */
    bool    has_changed; /*!< @brief True if the DHCP ALG configuration has changed. */
} ncm_dhcp_alg_apply_ctx_t;



/***************************************************************************
 *          Private functions
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_conf_dhcp_alg_alloc_config(
        ncm_dhcp_alg_config_t ** dhcp_alg_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_dhcp_alg_alloc_config");
    NCM_COMMON_ASSERT(NULL != dhcp_alg_config);

    l_status = ncm_server_alloc(
            dhcp_alg_config, sizeof(**dhcp_alg_config), "ncm_dhcp_alg_config_t");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Retrieve the remote or local DHCP ALG configuration of the interface */
static SYSTEM_STATUS ncm_server_conf_dhcp_alg_interface_get_config(
        ncm_server_interface_status_list_t  interface_status_list,
        const ncm_server_interface        * interface_config,
        NCM_DHCP_ALG_Config_t             * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_dhcp_alg_get_config");

    NCM_COMMON_ASSERT( NULL != config );
    NCM_COMMON_ASSERT( NULL != interface_config );


    if (NULL == interface_config->dhcp_alg_config)
    {
        NCM_LOG_INFO(("No DHCP ALG configuration available."));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    /* If the interface config is remotely managed, retrieve the conf from the interface status. */
    if (interface_config->dhcp_alg_config->is_remote)
    {
        /* Retrieve the current configuration from the interface status. */
        l_status = ncm_server_dhcp_alg_get_config(
                NCM_SESSION_ILLEGAL_HANDLE,
                interface_status_list,
                interface_config->Name,
                config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to retrieve DHCP ALG configuration on interface \"%s\": %#x.",
                    interface_config->Name, l_status));
            goto Error;
        }
    }
    /* If the interface config is locally managed, return the config. */
    else
    {
        memcpy(config, &(interface_config->dhcp_alg_config->config), sizeof(*config));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Check whether new configuration must be applied. */
static SYSTEM_STATUS ncm_server_conf_dhcp_alg_conf_has_changed(
        ncm_server_interface_status_list_t  interface_status_list,
        const ncm_server_interface        * old_interface_config,
        const ncm_server_interface        * new_interface_config,
        bool                              * has_changed)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_DHCP_ALG_Config_t l_old_config, l_new_config;

    NCM_LOG_FN_ENTRY("ncm_server_conf_dhcp_alg_conf_has_changed");

    NCM_COMMON_ASSERT( NULL != old_interface_config );
    NCM_COMMON_ASSERT( NULL != new_interface_config );
    NCM_COMMON_ASSERT( NULL != has_changed );


    /* First, check a conf is present. */
    if ((NULL == old_interface_config->dhcp_alg_config)
        && (NULL == new_interface_config->dhcp_alg_config))
    {
        /* No DHCP ALG configuration on interface. */

        *has_changed = false;
        goto Error;
    }

    /* For DHCP ALG, conf should not appear or disappear, but we don't treat it
     * as an error, to avoid making the apply fail. */
    else if (/*((NULL != old_interface_config->dhcp_alg_config) && (NULL == new_interface_config->dhcp_alg_config))
        ||*/ ((NULL == old_interface_config->dhcp_alg_config) && (NULL != new_interface_config->dhcp_alg_config)))
    {
        /*NCM_LOG_INFO(("!!! DHCP ALG configuration appeared or disappeared on interface \"%s\": %#x. !!!",
                new_interface_config->Name, l_status));*/
        NCM_LOG_INFO(("!!! DHCP ALG configuration appeared on interface \"%s\": %#x. !!!",
                new_interface_config->Name, l_status));

        /**has_changed = false;*/
        *has_changed = true;
        goto Error;
    }
    else if (((NULL != old_interface_config->dhcp_alg_config) && (NULL == new_interface_config->dhcp_alg_config))
      /*|| ((NULL == old_interface_config->dhcp_alg_config) && (NULL != new_interface_config->dhcp_alg_config))*/)
    {
        NCM_LOG_INFO(("!!! DHCP ALG configuration disappeared on interface \"%s\": %#x. !!!",
                new_interface_config->Name, l_status));

        *has_changed = false;
        goto Error;
    }

    /* Conf is and was available... */
    else if ((NULL != old_interface_config->dhcp_alg_config)
        && (NULL != new_interface_config->dhcp_alg_config))
    {
        /* If the new config is remote, there is nothing new set by the user. */
        if (new_interface_config->dhcp_alg_config->is_remote)
        {
            NCM_LOG_INFO(("No new DHCP ALG configuration on interface \"%s\".",
                    new_interface_config->Name));

            *has_changed = false;
            goto Error;
        }

        /* Retrieve the new DHCP ALG config, which can be local or remote (in case of fallback). */
        l_status = ncm_server_conf_dhcp_alg_interface_get_config(
                interface_status_list,
                new_interface_config,
                &l_new_config);
        /* TODO: PVA - Happens when the interface has been removed due to GLOBAL_NET_UNSET.
         * We should handle this a better way.
         */
        if (NCM_STATUS_NO_INTERFACE == l_status)
        {
            NCM_LOG_WARN(("The interface \"%s\" is no more connected: %#x.",
                    new_interface_config->Name, l_status));
            l_status = NCM_STATUS_OK;
            *has_changed = false;
            goto Error;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to retrieve current DHCP ALG configuration on interface \"%s\": %#x.",
                    new_interface_config->Name, l_status));
            goto Error;
        }
        else {
            /* MISRA */
        }

        /* Retrieve the previous DHCP ALG config, which can be local (in case of fallback) or remote. */
        l_status = ncm_server_conf_dhcp_alg_interface_get_config(
                interface_status_list,
                old_interface_config,
                &l_old_config);
        /* TODO: PVA - Happens when the interface has been removed due to GLOBAL_NET_UNSET.
         * We should handle this a better way.
         */
        if (NCM_STATUS_NO_INTERFACE == l_status)
        {
            NCM_LOG_WARN(("The interface \"%s\" is no more connected: %#x.",
                    new_interface_config->Name, l_status));
            l_status = NCM_STATUS_OK;
            *has_changed = false;
            goto Error;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to retrieve previous DHCP ALG configuration on interface \"%s\": %#x.",
                    old_interface_config->Name, l_status));
            goto Error;
        }
        else {
            /* MISRA */
        }

        /* The DHCP ALG conf has changed on this interface. */
        if (0 != memcmp(&l_old_config, &l_new_config, sizeof(l_old_config))) {
            *has_changed = true;
        }
    }

    /* Must not happen. Just in case... */
    else
    {
        NCM_LOG_ERROR(("Impossible case!!!."));
        l_status = NCM_STATUS_FAILURE;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Processing function called for the "new" interface config list,
 * which will compare the added and changed DHCP ALG config with the "old" list. */
static SYSTEM_STATUS ncm_server_conf_dhcp_alg_apply_process(
        SYSTEMUTIL_DLIST_List_t new_list,
        SYSTEMUTIL_DLIST_List_t old_list,
        void * new_data,
        void * context)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_config_list_t  l_old_ifconfig_list =  old_list;
    ncm_dhcp_alg_apply_ctx_t          * l_apply_ctx = context;
    ncm_server_interface              * l_old_ifconfig = NULL, * l_new_ifconfig = new_data;
    bool l_has_changed = false;

    NCM_LOG_FN_ENTRY("ncm_server_conf_dhcp_alg_apply_process");

    NCM_COMMON_ASSERT(NULL != l_old_ifconfig_list);
    NCM_COMMON_ASSERT(NULL != l_apply_ctx);
    NCM_COMMON_ASSERT(NULL != l_new_ifconfig);


    /* Retrieve the previous interface config. If the interface has disappeared
     * during the session being open, exit without error.
     */
    /*NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_old_ifconfig,
            l_old_ifconfig_list, l_new_ifconfig->Name);*/
    l_old_ifconfig = NCM_Find_interface_by_name(
            l_old_ifconfig_list,
            l_new_ifconfig->Name);
    if (NULL == l_old_ifconfig)
    {
        NCM_LOG_INFO(("!!! Interface \"%s\" disappeared from current conf !!!",
                l_new_ifconfig->Name));
        goto Error;
    }


    /* If the config has changed, we can apply it. */
    l_status = ncm_server_conf_dhcp_alg_conf_has_changed(
            l_apply_ctx->interfaces_list,
            l_old_ifconfig,
            l_new_ifconfig,
            &l_has_changed);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not check the DHCP ALG config changes on interface \"%s\": %#x.",
                l_new_ifconfig->Name,
                l_status));
        goto Error;
    }

    if (l_has_changed)
    {
        NCM_LOG_INFO(("DHCP ALG config change detected on the interface \"%s\".", l_new_ifconfig->Name));

        l_status = ncm_server_dhcp_alg_set_config(
                        NCM_SESSION_ILLEGAL_HANDLE,
                        l_apply_ctx->interfaces_list,
                        l_new_ifconfig->Name,
                        &l_new_ifconfig->dhcp_alg_config->config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Could not set the DHCP ALG config on interface \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
            goto Error;
        }

        l_apply_ctx->has_changed = true;
    }
    else
    {
        /*
         * In order to avoid any timeout during the apply,
         *  return with this specific status to mean no change.
         * As no change, no timeout.
         */
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/


SYSTEM_STATUS ncm_server_conf_dhcp_alg_set_config(
        ncm_server_interface_config_list_t  interface_config_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_DHCP_ALG_Config_t       * config,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_dhcp_alg_set_config");


    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* CQ897657 */
    /* If the interface config does not exist, create it. */
    l_status = ncm_server_conf_interface_append(
            &interface_config_list,
            interface_name,
            &l_interface,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status)
            || (NULL == l_interface))
    {
        NCM_LOG_ERROR(("Failed to add interface \"%s\" in conf: %#x",
                interface_name,
                l_status));
        goto Error;
    }
    /* CQ897657 END */


    /* Allocate the DHCP ALG config if needed and set the new value. */
    if (NULL == l_interface->dhcp_alg_config)
    {
        l_status = ncm_server_conf_dhcp_alg_alloc_config(&l_interface->dhcp_alg_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create DHCP ALG configuration for interface \"%s\": %#x.",
                    interface_name,
                    l_status));
            goto Error;
        }
    }

    /* Set the new DHCP ALG configuration. */
    memcpy( &(l_interface->dhcp_alg_config->config),
            config,
            sizeof(l_interface->dhcp_alg_config->config));

    /* Indicate the config is cached. */
    l_interface->dhcp_alg_config->is_remote = false;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_dhcp_alg_get_config(
        ncm_server_interface_status_list_t  interface_status_list,
        ncm_server_interface_config_list_t  interface_config_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_DHCP_ALG_Config_t             * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_dhcp_alg_get_config");

    NCM_COMMON_ASSERT( NULL != config );
    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);


    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface_config,
                interface_config_list, interface_name);

    /* Retrieve the DHCP ALG config, which can be local (in cache), or remote.
     * Print an error log only in case of error. */
    l_status = ncm_server_conf_dhcp_alg_interface_get_config(
            interface_status_list,
            l_interface_config,
            config);
    if ( !SYSTEM_STATUS_IS_OK(l_status)
        && (NCM_STATUS_NO_EXIST != l_status) )
    {
        NCM_LOG_ERROR(("Failed to retrieve DHCP ALG configuration on interface \"%s\": %#x.",
                interface_name, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_dhcp_alg_apply(
        ncm_server_interface_status_list_t  interface_status_list,
        ncm_server_interface_config_list_t  old_interface_config_list,
        ncm_server_interface_config_list_t  new_interface_config_list,
        bool *has_changed)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_dhcp_alg_apply_ctx_t apply_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_dhcp_alg_apply");

    NCM_COMMON_ASSERT( NULL != has_changed );

    /* Fill a context to hold the important information we need to apply
     * the config. */
    apply_ctx.interfaces_list = interface_status_list;
    apply_ctx.has_changed = false;

    /* Process the new interface config list to apply any new or modified
     * DHCP ALG config. */
    l_status = ncm_server_util_compare_lists(
            new_interface_config_list,
            old_interface_config_list,
            ncm_server_conf_dhcp_alg_apply_process,
            (void *)&apply_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process the new interface config list."));
        goto Error;
    }

    *has_changed = apply_ctx.has_changed;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_dhcp_alg_copy_config(
        ncm_server_interface              * dst_interface_config,
        const ncm_server_interface        * src_interface_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
#if 0
    NCM_DHCP_ALG_Config_t  l_dhcp_alg_config;
#endif

    NCM_LOG_FN_ENTRY("ncm_server_conf_dhcp_alg_copy_config");

    NCM_COMMON_ASSERT( NULL != dst_interface_config );
    NCM_COMMON_ASSERT( NULL != src_interface_config );


    /* Return success instead of NCM_STATUS_NO_EXIST if there is nothing to copy. */
    if (NULL == src_interface_config->dhcp_alg_config)
    {
        /* Remove the destination conf if needed. */
        l_status = ncm_server_conf_dhcp_alg_delete_config(dst_interface_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to delete DHCP ALG configuration for interface \"%s\": %#x.",
                    dst_interface_config->Name, l_status));
            goto Error;
        }

        goto Error;
    }

    /* Allocate a destination conf is needed (should be the case). */
    if (NULL == dst_interface_config->dhcp_alg_config)
    {
        l_status = ncm_server_conf_dhcp_alg_alloc_config(&dst_interface_config->dhcp_alg_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to allocate DHCP ALG configuration for interface \"%s\": %#x.",
                    dst_interface_config->Name, l_status));
            goto Error;
        }

#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Allocated DHCP ALG configuration at address (%#x)->%#x.",
                dst_interface_config, dst_interface_config->dhcp_alg_config));
#endif
    }

#if 0   /* We cannot do this for now as we don't have the interface status. */
    /* Check whether the interface is remotely or locally managed. */
    l_status = ncm_server_interface_get_access_method(
            interface_status_list,
            ifName,
            &l_accessMethod);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get access method for interface \"%s\": %#x.",
                ifName,
                l_status));
        goto Error;
    }

    /* If the interface is remotely managed, indicate the config is remote
     * without copying it.
     */
    if (NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(l_accessMethod))
    {
        dst_interface_config->dhcp_alg_config->is_remote = true;
    }
    /* Otherwise, copy the config as it is. */
    else
    {
      memcpy(dst_interface_config->dhcp_alg_config, src_interface_config->dhcp_alg_config, sizeof(*(dst_interface_config->dhcp_alg_config)));
    }
#else
    /* If the interface is remotely managed, indicate the config is remote
     * without copying it.
     */
    dst_interface_config->dhcp_alg_config->is_remote = true;
#endif

    NCM_LOG_INFO(("DHCP ALG configuration of interface \"%s\" has been copied.",
                    src_interface_config->Name));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_dhcp_alg_delete_config(
        ncm_server_interface * interface_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_dhcp_alg_delete_config");
    NCM_COMMON_ASSERT( NULL != interface_config );

    /* Exit with success if no config was set. */
    if (NULL != interface_config->dhcp_alg_config)
    {
        ncm_server_free(&interface_config->dhcp_alg_config, "ncm_dhcp_alg_config_t");
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_dhcp_alg_append_interface(
        ncm_server_interface_status_list_t      interface_status_list,
        ncm_server_interface_config_list_t    * interface_config_list,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_AccessMethod_t   l_accessMethod;
    ncm_server_interface  * l_interface_config = NULL;
    NCM_DHCP_ALG_Capabilities_t l_dhcp_alg_capabilities;

    NCM_LOG_FN_ENTRY("ncm_server_conf_dhcp_alg_append_interface");


    /* Check if this interface supports DHCP ALG functionality. */
    l_status = ncm_server_dhcp_alg_get_capabilities(
            NCM_SESSION_ILLEGAL_HANDLE,
            interface_status_list,
            ifName,
            &l_dhcp_alg_capabilities);
    if (NCM_STATUS_NOT_SUPPORTED == l_status)
    {
        l_status = NCM_STATUS_OK;   /* Return with success. */
        goto Error;
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve DHCP ALG capabilities for interface \"%s\": %#x.",
                ifName, l_status));
        goto Error;
    }
    else
    {
        NCM_LOG_INFO(("Interface \"%s\" supports DHCP ALG functionality.",
                ifName));
    }


    /* If the interface config does not exist, create it. */
    l_status = ncm_server_conf_interface_append(
            interface_config_list,
            ifName,
            &l_interface_config,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status)
            || (NULL == l_interface_config))
    {
        NCM_LOG_ERROR(("Failed to add interface \"%s\" in conf: %#x",
                            ifName,
                            l_status));
        goto Error;
    }

    l_status = ncm_server_interface_get_access_method(
            interface_status_list,
            ifName,
            &l_accessMethod);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get access method for interface \"%s\": %#x.",
                ifName,
                l_status));
        goto Error;
    }


    /* If the interface is remotely managed, create an interface config,
     * and indicate the config is remote.
     */
    if (NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(l_accessMethod))
    {
        if (NULL == l_interface_config->dhcp_alg_config)
        {
            l_status = ncm_server_conf_dhcp_alg_alloc_config(&l_interface_config->dhcp_alg_config);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to create DHCP ALG configuration for interface \"%s\": %#x.",
                        ifName,
                        l_status));
                goto Error;
            }

#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Allocated DHCP ALG configuration at address (%#x)->%#x.",
                l_interface_config, l_interface_config->dhcp_alg_config));
#endif

            /* Indicate the interface config is remote. */
            l_interface_config->dhcp_alg_config->is_remote = true;
        }
    }

    /* TODO: If the interface is locally managed, set the current config if available. */

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

