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

#include <ncm_server_main.h>
#include <ncm_server_route.h>
#include <ncm_server_igd_client.h>
#include <ncm_server_igd_client_interface.h>
#include <ncm_server_igd_client_wanip.h>



/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_IP_ADDRESS_STR_LEN    (16U)
#define NCM_SERVER_IGD_INTERFACE_SERVICE_INIT_DELAY_MS    (0U)


/***************************************************************************
 *          Structures
 ***************************************************************************/



/***************************************************************************
 *          Enums
 ***************************************************************************/



/***************************************************************************
 *          Global variables
 ***************************************************************************/

extern ncm_igd_ctx_t g_igd_ctx;


/***************************************************************************
 *          Typedefs
 ***************************************************************************/

typedef char NCM_IPAddress_t[NCM_IP_ADDRESS_STR_LEN];


/***************************************************************************
 *          Private functions
 ***************************************************************************/

/*! @brief  Create an interface name using the device UDN. */
static void ncm_server_igd_client_create_if_name(
        NCM_IF_Name_t   ifName,
        const char    * device_udn)
{
    (void)snprintf(ifName, sizeof(NCM_IF_Name_t), "igd_if%s", device_udn);
}


static SYSTEM_STATUS ncm_server_igd_client_interface_service_init(
        ncm_server_interface_status           * interface,
        const SSM_UPNP_ClientServiceStruct    * service_struct)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IPAddress_t l_service_ip_address = "";
    struct sockaddr_storage  l_gateway;
    NCM_IPAddress_t l_default_gw_ip_address = "";

    NCM_LOG_FN_ENTRY(("ncm_server_igd_client_interface_service_init"));

    NCM_COMMON_ASSERT(NULL != interface);
    NCM_COMMON_ASSERT(NULL != service_struct);

    if (0 == strncmp(NCM_IGD_WANIPCONNECTION_SERVICE_URN,
            service_struct->service_type,
            strlen(NCM_IGD_WANIPCONNECTION_SERVICE_URN)))
    {
        interface->type = NCM_IF_TYPE_DOCSIS;


        /* Get service IP address */
        l_status = SSM_UPNP_Client_GetServiceIp(g_igd_ctx.client_handle,
                service_struct->service_handle,
                l_service_ip_address);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR((NCM_IGD_STR "Failed to get IP for service \"%s\" on device \"%s\": %#x.",
                    service_struct->service_type,
                    service_struct->device_friendly_name,
                    l_status));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        NCM_LOG_INFO((NCM_IGD_STR "service IP address \"%s\".", l_service_ip_address));

        /* Get Default Gateway IP */
        l_status = ncm_server_route_get_default_gateway_from_kernel(&l_gateway, NULL);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NCM - Unable to retrieve the gateway address: %#x.", l_status));
            goto Error;
        }

        l_status = ncm_common_display_sockaddr_storage(
                &l_gateway,
                l_default_gw_ip_address,
                sizeof(l_default_gw_ip_address));
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get convert sockaddr_storage to string IP Address: %#x", l_status));
            goto Error;
        }
        NCM_LOG_INFO((NCM_IGD_STR "default gateway IP address \"%s\".", l_default_gw_ip_address));

        /* For test (DMS as well as NCM UT) UPNP server is configured in the same box.
             So this condition will never satisfy. Define this to avoid the check and proceed with the test.
         */
#ifndef MSCQ1258792_ENABLE_IGD_NO_SERVICE_IP_CHECK
        /* Proceed only if both the above IPs are same */
        if (0 == strncmp(l_default_gw_ip_address,
                 l_service_ip_address,
                 strlen(l_default_gw_ip_address)))
        {
#endif
            NCM_LOG_INFO((NCM_IGD_STR "Initializing service \"%s\" on device \"%s\".",
                    service_struct->service_type,
                    service_struct->device_friendly_name));

            l_status = ncm_server_igd_client_wanip_interface_init(
                    interface,
                    service_struct);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR((NCM_IGD_STR "Failed to initialize service \"%s\" on device \"%s\": %#x.",
                        service_struct->service_type,
                        service_struct->device_friendly_name,
                        l_status));
                goto Error;
            }

            l_status = ncm_server_main_add_new_interface_status(interface);
            if (SYSTEM_STATUS_IS_OK(l_status))
            {
                l_status = ncm_server_main_interface_generate_event(interface, NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_WARN(("Impossible to send event for the new \"%s\" interface: %#lx.", interface->Name, l_status));
                }
            }
            else if (NCM_STATUS_EXIST == l_status)
            {
                NCM_LOG_INFO(("The new \"%s\" interface already exists. So no need to notify it.", interface->Name));
                l_status = NCM_STATUS_OK;
            }
            else
            {
                NCM_LOG_ERROR(("Impossible to add the new \"%s\" interface: %#lx.", interface->Name, l_status));
                goto Error;
            }
#ifndef MSCQ1258792_ENABLE_IGD_NO_SERVICE_IP_CHECK
        }
        else
        {
            NCM_LOG_ERROR((NCM_IGD_STR "Service IP \"%s\" & Default Gateway IP \"%s\" are not matching.",
                    l_service_ip_address,
                    l_default_gw_ip_address));
            goto Error;
        }
#endif
    }
    else
    {
        NCM_LOG_WARN((NCM_IGD_STR "Unsupported service \"%s\" for device \"%s\".",
                service_struct->service_type,
                service_struct->device_friendly_name));
        l_status = NCM_STATUS_NOT_SUPPORTED;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_igd_client_interface_ctx_create(
        ncm_igd_client_interface_ctx_t ** if_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_interface_ctx_create");
    NCM_COMMON_ASSERT(NULL != if_ctx);

    l_status = ncm_server_alloc(
            if_ctx, sizeof(**if_ctx), "ncm_igd_client_interface_ctx_t");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_igd_client_interface_ctx_free(
        ncm_igd_client_interface_ctx_t ** if_ctx)
{
    NCM_LOG_FN_ENTRY("ncm_server_igd_client_interface_ctx_free");
    NCM_COMMON_ASSERT(NULL != if_ctx);

    ncm_server_free(if_ctx, "ncm_igd_client_interface_ctx_t");
    NCM_LOG_FN_EXIT(0U);
}


static SYSTEM_STATUS ncm_server_igd_client_interface_create_empty(
        ncm_server_interface_status  ** interface,
        const NCM_IF_Name_t             ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_interface_create_empty");
    NCM_COMMON_ASSERT(NULL != interface);

    l_status = ncm_server_interface_status_create(
            &l_interface, ifName,
            NCM_IF_TYPE_UNDEF, NCM_IF_ACCESS_METHOD_UPNP);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Can't allocate the memory for interface \"%s\": %#x.",
                ifName, l_status));
        goto Error;
    }

    l_status = ncm_server_igd_client_interface_ctx_create(
            (ncm_igd_client_interface_ctx_t **)&l_interface->ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to create context for interface \"%s\": %#x.",
                ifName, l_status));
        goto Error;
    }

Error:
    *interface = l_interface;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_igd_client_interface_get_from_udn(
        const char * device_udn,
        ncm_server_interface_status ** interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_Name_t l_ifName = "";
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_interface_get_from_udn");
    NCM_COMMON_ASSERT(NULL != interface);

    /* Re-create the interface name from the device UDN. */
    ncm_server_igd_client_create_if_name(l_ifName, device_udn);

    l_interface = ncm_server_main_find_interface_status_by_name(l_ifName);
    if (NULL == l_interface)
    {
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    *interface = l_interface;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_igd_client_interface_services_list_init(
        ncm_server_interface_status           * interface,
        size_t                                  num_services,
        const SSM_UPNP_ClientServiceStruct   ** service_struct)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    size_t l_service = 0U;
    uint32_t l_num_supported_services = 0;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_interface_services_list_init");
    NCM_COMMON_ASSERT(NULL != interface);
    NCM_COMMON_ASSERT(NULL != service_struct);

    /* Initialize the services. */
    for (l_service = 0U; l_service < num_services ; l_service++)
    {
        l_status = ncm_server_igd_client_interface_service_init(
                interface,
                service_struct[l_service]);
        if (NCM_STATUS_NOT_SUPPORTED == l_status)
        {
            /* Continue anyway. */
            l_status = NCM_STATUS_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR((NCM_IGD_STR "Could not initialize service \"%s\" on interface \"%s\": %#x.",
                    service_struct[l_service]->service_type,
                    interface->Name,
                    l_status));

            /* Continue anyway. */
            l_status = NCM_STATUS_OK;
        }
        else
        {
            l_num_supported_services++;
        }
    }

    /* If no service of the list has been initialized on this interface,
     * return NOT_SUPPORTED to notify it.
     */
    if (0U == l_num_supported_services)
    {
        l_status = NCM_STATUS_NOT_SUPPORTED;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_igd_client_interface_services_list_uninit(
        ncm_server_interface_status           * interface,
        size_t                                  num_services,
        const SSM_UPNP_ClientServiceStruct   ** service_struct,
        bool                                  * no_service_left)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    size_t l_service = 0U;
    const SSM_UPNP_ClientServiceStruct * l_service_struct = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_interface_services_list_uninit");
    NCM_COMMON_ASSERT(NULL != interface);
    NCM_COMMON_ASSERT(NULL != service_struct);

    *no_service_left = false;

    /* Initialize the services. */
    for (l_service = 0U; l_service < num_services ; l_service++)
    {
        l_service_struct = service_struct[l_service];

        if (0 == strncmp(NCM_IGD_WANIPCONNECTION_SERVICE_URN,
                l_service_struct->service_type,
                strlen(NCM_IGD_WANIPCONNECTION_SERVICE_URN)))
        {
            NCM_LOG_INFO((NCM_IGD_STR "Uninitializing service \"%s\" on device \"%s\".",
                    l_service_struct->service_type,
                    l_service_struct->device_friendly_name));

            /* Nothing special is done currently to uninitialize this service. */

            /* As we currently have only one supported service, we can destroy the interface. */
            *no_service_left = true;
        }
        else
        {
            NCM_LOG_WARN((NCM_IGD_STR "Unsupported service \"%s\" for device \"%s\".",
                    l_service_struct->service_type,
                    l_service_struct->device_friendly_name));
        }

    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_igd_client_interface_create(
        ncm_server_interface_status          ** interface,
        const char                            * device_udn,
        size_t                                  num_services,
        const SSM_UPNP_ClientServiceStruct   ** service_struct)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_Name_t l_ifName = "";
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_igd_client_interface_create");
    NCM_COMMON_ASSERT(NULL != interface);
    NCM_COMMON_ASSERT(NULL != device_udn);
    NCM_COMMON_ASSERT(NULL != service_struct);

    /* Create the interface name from the device UDN. */
    ncm_server_igd_client_create_if_name(l_ifName, device_udn);

    l_status = ncm_server_igd_client_interface_create_empty(&l_interface, l_ifName);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Failed to create interface \"%s\": %#x.",
                l_ifName, l_status));
        goto Error;
    }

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

Error:

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        if (NULL != l_interface)
        {
            if (NULL != l_interface->ctx)
            {
                ncm_server_igd_client_interface_ctx_free((ncm_igd_client_interface_ctx_t **)&l_interface->ctx);
            }
            (void)ncm_server_interface_status_free(&l_interface);
        }
    }

    *interface = l_interface;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_igd_client_interface_delete(
        ncm_server_interface_status          ** interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = *interface;

    NCM_LOG_FN_ENTRY(("ncm_server_igd_client_interface_delete"));
    NCM_COMMON_ASSERT(NULL != interface);


    /* Generate the event now, before the interface is freed. */
    l_status = ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_WARN((NCM_IGD_STR "Impossible to send event for the deleted \"%s\" interface: %#lx.", l_interface->Name, l_status));
    }

#if 0
    /* Uninitialize the interface */
    ncm_server_igd_client_interface_uninit(l_interface);
#endif

    /* Delete the IGD context. */
    if (NULL == l_interface->ctx)
    {
        NCM_LOG_ERROR((NCM_IGD_STR "No NGI context for the interface \"%s\".", l_interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
    ncm_server_igd_client_interface_ctx_free((ncm_igd_client_interface_ctx_t **)&l_interface->ctx);

    l_status = ncm_server_main_remove_interface(l_interface->Name);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR((NCM_IGD_STR "Could not remove interface \"%s\": %#x.", l_interface->Name, l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    *interface = NULL;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

