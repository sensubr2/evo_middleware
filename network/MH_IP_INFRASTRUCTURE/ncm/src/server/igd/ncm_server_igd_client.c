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

#include <ssm_upnp_client.h>

#include <ncm.h>
#include <ncm_types.h>
#include <ncm_common.h>
#include <ncm_log.h>

#include <ncm_server_igd_client.h>
#include <ncm_server_igd_client_interface.h>
#include <ncm_server_main.h>

#include "ncm_xml.h"


/***************************************************************************
 *          Defines
 ***************************************************************************/

/* Alarm callback delay for a service initialization. */
#define NCM_SERVER_IGD_CLIENT_SERVICE_INIT_DELAY_MS     (0U)


/***************************************************************************
 *          Structures
 ***************************************************************************/



/***************************************************************************
 *          Enums
 ***************************************************************************/



/***************************************************************************
 *          Global variables
 ***************************************************************************/

ncm_igd_ctx_t g_igd_ctx =
{
    .is_initialised = false,
    .client_handle = SSM_UPNP_CLIENT_HANDLE_INVALID,
    .ctx = NULL,
};


/***************************************************************************
 *          Private functions
 ***************************************************************************/

/*! @brief  Free SSM_UPNP_ClientServiceStruct variable. */
static void ncm_server_igd_client_free_service_struct(
        SSM_UPNP_ClientServiceStruct    **service_struct)
{
    SSM_UPNP_ClientServiceStruct * l_service_struct = NULL;

    NCM_LOG_DECLARE_FUNCTION(("ncm_server_igd_client_free_service_struct"));
    NCM_COMMON_ASSERT(NULL != service_struct);

    l_service_struct = *service_struct;

    if (NULL != l_service_struct)
    {
        ncm_server_free(&l_service_struct->device_udn, "device_udn");

        ncm_server_free(&l_service_struct->device_friendly_name, "device_friendly_name");

        ncm_server_free(&l_service_struct->service_type, "service_type");

        ncm_server_free(service_struct, "SSM_UPNP_ClientServiceStruct");

        /* Erase the pointer. */
        *service_struct = NULL;
    }
}


/*! @brief  Creates a copy of SSM_UPNP_ClientServiceStruct variable. */
static SYSTEM_STATUS ncm_server_igd_client_copy_service_struct(
        SSM_UPNP_ClientServiceStruct         ** service_struct_target,
        const SSM_UPNP_ClientServiceStruct    * service_struct_src)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SSM_UPNP_ClientServiceStruct *l_target = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_igd_client_copy_service_struct"));

    NCM_COMMON_ASSERT(NULL != service_struct_target);
    NCM_COMMON_ASSERT(NULL != service_struct_src);

    l_status = ncm_server_alloc(&l_target, sizeof(*l_target), "SSM_UPNP_ClientServiceStruct");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to allocate service_struct."));
        goto Error;
    }

    l_status = ncm_server_alloc(&l_target->device_udn, strlen(service_struct_src->device_udn)+1U, "device_udn");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to allocate device_udn."));
        goto Error;
    }
    strncpy((char *)l_target->device_udn, service_struct_src->device_udn, strlen(service_struct_src->device_udn)+1U);
    NCM_LOG_INFO((NCM_IGD_STR "device_udn : \"%s\" \"%s\".", service_struct_src->device_udn, l_target->device_udn));

    l_status = ncm_server_alloc(&l_target->device_friendly_name, strlen((char *)service_struct_src->device_friendly_name)+1U, "device_friendly_name");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to allocate device_udn."));
        goto Error;
    }
    strncpy((char *)l_target->device_friendly_name, (char *)service_struct_src->device_friendly_name, strlen((char *)service_struct_src->device_friendly_name)+1U);
    NCM_LOG_INFO((NCM_IGD_STR "device_friendly_name : \"%s\" \"%s\".", service_struct_src->device_friendly_name, l_target->device_friendly_name));

    l_status = ncm_server_alloc(&l_target->service_type, strlen(service_struct_src->service_type)+1U, "service_type");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to allocate service_type."));
        goto Error;
    }
    strncpy((char *)l_target->service_type, service_struct_src->service_type, strlen(service_struct_src->service_type)+1U);
    NCM_LOG_INFO((NCM_IGD_STR "service_type : \"%s\" \"%s\".", service_struct_src->service_type, l_target->service_type));

    l_target->service_handle = service_struct_src->service_handle;
    NCM_LOG_INFO((NCM_IGD_STR "service_handle : %#x %#x.", service_struct_src->service_handle, l_target->service_handle));

    l_target->service_description = service_struct_src->service_description;
    NCM_LOG_INFO((NCM_IGD_STR "service_description : %#x %#x.", service_struct_src->service_description, l_target->service_description));

    *service_struct_target = l_target;

Error:
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        ncm_server_igd_client_free_service_struct(&l_target);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_service_active_cb(
        size_t                                  num_services,
        const SSM_UPNP_ClientServiceStruct   ** service_struct)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_igd_client_service_active_cb"));
    NCM_COMMON_ASSERT(NULL != service_struct);

    /* The interface may already exist if a service has already been notified. */
    l_status = ncm_server_igd_client_interface_get_from_udn(
            service_struct[0]->device_udn, &l_interface);
    if (NCM_STATUS_NO_INTERFACE == l_status)
    {
        l_status = ncm_server_igd_client_interface_create(
                &l_interface,
                service_struct[0]->device_udn,
                num_services,
                service_struct);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR((NCM_IGD_STR "Could not create device: %#x.", l_status));
            goto Error;
        }
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO((NCM_IGD_STR "Failed to retrieve interface with device UDN \"%s\": %#x",
                service_struct[0]->device_udn,
                l_status));
        goto Error;
    }
    else
    {
        NCM_LOG_INFO((NCM_IGD_STR "Interface with device UDN \"%s\" already exists: %#x",
                service_struct[0]->device_udn,
                l_status));

        /* Initialize the services. */
        l_status = ncm_server_igd_client_interface_services_list_init(
                l_interface,
                num_services,
                service_struct);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR((NCM_IGD_STR "Could not initialize services on interface \"%s\": %#x.",
                    service_struct[0]->device_udn,
                    l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Scheduled active service alarm callback. */
static void ncm_server_igd_client_service_active_alarm_cb(
        ncm_scheduler_handle_t        * sched_hdl,
        void                          * user_ctx,
        ncm_server_scheduler_alarm_id   intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SSM_UPNP_ClientServiceStruct * l_service_struct = (SSM_UPNP_ClientServiceStruct *)user_ctx;

    NCM_LOG_FN_ENTRY(("ncm_server_igd_client_service_active_alarm_cb"));
    NCM_COMMON_ASSERT(NULL != user_ctx);

    l_status = ncm_server_igd_client_service_active_cb(
            1U,
            (const SSM_UPNP_ClientServiceStruct **)&l_service_struct);

    /* Free the service. */
    ncm_server_igd_client_free_service_struct(&l_service_struct);

    NCM_COMMON_UNUSED_PARAM(l_status);
    NCM_LOG_FN_EXIT(l_status);
}


static SYSTEM_STATUS ncm_server_igd_client_service_inactive_cb(
        size_t                                  num_services,
        const SSM_UPNP_ClientServiceStruct   ** service_struct)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;
    bool l_no_service_left = false;

    NCM_LOG_FN_ENTRY(("ncm_server_igd_client_service_inactive_cb"));
    NCM_COMMON_ASSERT(NULL != service_struct);

    /* Get the interface. */
    l_status = ncm_server_igd_client_interface_get_from_udn(
            service_struct[0]->device_udn, &l_interface);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Could not find interface for device UDN \"%s\": %#x.",
                service_struct[0]->device_udn, l_status));
        goto Error;
    }

#if 0
    /* Terminate the services. */
    while (0 != (num_services--))
    {
        l_status = ncm_server_igd_client_interface_service_term(
                l_interface,
                service_struct[num_services]);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR((NCM_IGD_STR "Could not terminate service \"%s\" on interface \"%s\".",
                    service_struct[num_services]->service_type,
                    service_struct[0]->device_udn));
            goto Error;
        }
    }
#endif

    l_status = ncm_server_igd_client_interface_services_list_uninit(
            l_interface,
            num_services,
            service_struct,
            &l_no_service_left);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Could not terminate service \"%s\" on interface \"%s\".",
                service_struct[num_services]->service_type,
                service_struct[0]->device_udn));
        goto Error;
    }

    if (l_no_service_left)
    {
        NCM_LOG_INFO((NCM_IGD_STR "No service left on \"%s\": deleting the interface.",
                l_interface->Name));

        /* Delete the interface. */
        l_status = ncm_server_igd_client_interface_delete(
                &l_interface);
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Scheduled inactive service alarm callback. */
static void ncm_server_igd_client_service_inactive_alarm_cb(
        ncm_scheduler_handle_t        * sched_hdl,
        void                          * user_ctx,
        ncm_server_scheduler_alarm_id   intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SSM_UPNP_ClientServiceStruct   * l_service_struct = (SSM_UPNP_ClientServiceStruct *)user_ctx;

    NCM_LOG_FN_ENTRY(("ncm_server_igd_client_service_inactive_alarm_cb"));
    NCM_COMMON_ASSERT(NULL != user_ctx);

    l_status = ncm_server_igd_client_service_inactive_cb(
            1U,
            (const SSM_UPNP_ClientServiceStruct **)&l_service_struct);

    /* Free the service. */
    ncm_server_igd_client_free_service_struct(&l_service_struct);

    NCM_COMMON_UNUSED_PARAM(l_status);
    NCM_LOG_FN_EXIT(l_status);
}


static void ncm_server_igd_client_subscribe_cb(
        SSM_UPNP_ClientHdl              client_handle,
        size_t                          num_services,
        SSM_UPNP_ClientServiceStruct ** service_struct,
        SSM_UPNP_SERVICE_STATUS         service_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SSM_UPNP_ClientServiceStruct * l_service_struct = NULL;
    ncm_server_scheduler_alarm_id l_dummy = 0U;
    uint32_t l_i = 0U;

    NCM_LOG_FN_ENTRY(("ncm_server_igd_client_subscribe_cb"));
    NCM_COMMON_ASSERT(NULL != service_struct);


    switch (service_status)
    {
        case SSM_UPNP_SERVICE_STATUS_ACTIVE:
        {
            for (l_i = 0U, l_service_struct = NULL; l_i < num_services; l_i++)
            {
                /* Create copy of service_struct */
                l_status = ncm_server_igd_client_copy_service_struct(
                        &l_service_struct, service_struct[l_i]);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR((NCM_IGD_STR "Failed to create copy of service_struct[%u]: %#x.",
                            l_i, l_status));
                    goto Error;
                }

                /* Schedule a task to initialize service. */
                l_status = ncm_server_main_scheduler_add_alarm(
                        NCM_SERVER_IGD_CLIENT_SERVICE_INIT_DELAY_MS,
                        ncm_server_igd_client_service_active_alarm_cb,
                        0U,
                        l_service_struct,
                        &l_dummy);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR((NCM_IGD_STR " Unable to schedule the service_active_alarm_cb process task: %#x.", l_status));

                    ncm_server_igd_client_free_service_struct(&l_service_struct);
                    goto Error;
                }
            }
            break;
        }
        case SSM_UPNP_SERVICE_STATUS_INACTIVE:
        {
            for (l_i = 0U, l_service_struct = NULL; l_i < num_services; l_i++)
            {
                /* Create copy of service_struct */
                l_status = ncm_server_igd_client_copy_service_struct(
                        &l_service_struct, service_struct[l_i]);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR((NCM_IGD_STR "Failed to create copy of service_struct[%u]: %#x.",
                            l_i, l_status));
                    goto Error;
                }

                /* Schedule a task to uninitialize service. */
                l_status = ncm_server_main_scheduler_add_alarm(
                        NCM_SERVER_IGD_CLIENT_SERVICE_INIT_DELAY_MS,
                        ncm_server_igd_client_service_inactive_alarm_cb,
                        0U,
                        l_service_struct,
                        &l_dummy);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR((NCM_IGD_STR " Unable to schedule the service_inactive_alarm_cb process task: %#x.", l_status));

                    ncm_server_igd_client_free_service_struct(&l_service_struct);
                    goto Error;
                }
            }
            break;
        }
        default:
        {
            NCM_LOG_ERROR((NCM_IGD_STR "Wrong SSM UPnP service status: %#x.",
                    service_status));
            l_status = NCM_STATUS_FAILURE;
            break;
        }
    }

Error:
    NCM_COMMON_UNUSED_PARAM(l_status);
    NCM_LOG_FN_EXIT(l_status);
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_igd_client_init(SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_igd_client_init"));

    if (g_igd_ctx.is_initialised)
    {
        NCM_LOG_ERROR((NCM_IGD_STR "is already initialized."));
        /* Exit with success. */
        goto Error;
    }

    /* Initialize UPNP library. */
    l_status = SSM_UPNP_Init();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to initialize SSM UPnP: %#x.",
                l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Create the UPnP Client. */
    l_status = SSM_UPNP_Client_Create(&g_igd_ctx.client_handle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to create SSM UPnP Client: %#x.",
                l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
    else {
        NCM_LOG_INFO((NCM_IGD_STR "Created SSM UPnP Client handle %#x.",
                g_igd_ctx.client_handle));
    }


    /* Register for the WAN IP service. */
    l_status = SSM_UPNP_Client_MonitorServices(
            g_igd_ctx.client_handle,
            ncm_server_igd_client_subscribe_cb,
            NCM_IGD_WANIPCONNECTION_DEVICE_TYPE,
            NCM_IGD_WANIPCONNECTION_DEVICE_VERSION,
            NCM_IGD_WANIPCONNECTION_SERVICE_TYPE,
            true);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to register for \"%s\" UPnP service type: %#x.",
                NCM_IGD_WANIPCONNECTION_SERVICE_TYPE,
                l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Enable the UPnP Client. */
    l_status = SSM_UPNP_Client_Enable(g_igd_ctx.client_handle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to enable SSM UPnP client handle %#x: %#x.",
                g_igd_ctx.client_handle,
                l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    g_igd_ctx.ctx = ctx;
    /* Initialize NCM XML. */
    l_status = NCM_XML_Init(g_igd_ctx.ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to initialize NCM XML: %#x.", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    g_igd_ctx.is_initialised = true;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_igd_client_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_igd_client_term"));

    if (!g_igd_ctx.is_initialised)
    {
        NCM_LOG_ERROR((NCM_IGD_STR "was not initialized."));
        /* Exit with success. */
        goto Error;
    }

    /* Terminate NCM XML. */
    l_status = NCM_XML_Term();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to Terminate NCM XML: %#x.", l_status));
    }
    else 
    {
        NCM_LOG_INFO((NCM_IGD_STR " Terminated NCM XML."));
        g_igd_ctx.ctx = NULL;
    }

    /* Disable the UPnP Client. */
    l_status = SSM_UPNP_Client_Disable(g_igd_ctx.client_handle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to disable SSM UPnP client handle %#x: %#x.",
                g_igd_ctx.client_handle,
                l_status));
    }

    /* Un-register for the WAN IP service monitoring. */
    l_status = SSM_UPNP_Client_MonitorServices(
            g_igd_ctx.client_handle,
            NULL,
            NCM_IGD_WANIPCONNECTION_DEVICE_TYPE,
            NCM_IGD_WANIPCONNECTION_DEVICE_VERSION,
            NCM_IGD_WANIPCONNECTION_SERVICE_TYPE,
            true);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to un-register for \"%s\" UPnP service type: %#x.",
                NCM_IGD_WANIPCONNECTION_SERVICE_TYPE,
                l_status));
    }

    l_status = SSM_UPNP_Client_Destroy(g_igd_ctx.client_handle);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to destroy SSM UPnP Client handle %#x: %#x.",
                g_igd_ctx.client_handle, l_status));
    }
    else {
        NCM_LOG_INFO((NCM_IGD_STR " Destroyed SSM UPnP Client handle %#x.",
                g_igd_ctx.client_handle));
        g_igd_ctx.client_handle = SSM_UPNP_CLIENT_HANDLE_INVALID;
    }

    /* Terminate UPNP library. */
    l_status = SSM_UPNP_Term();
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to terminate SSM UPnP: %#x.",
                l_status));
    }

    NCM_LOG_INFO((NCM_IGD_STR "is terminated."));
    g_igd_ctx.is_initialised = false;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

