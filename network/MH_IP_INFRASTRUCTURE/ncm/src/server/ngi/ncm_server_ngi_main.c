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

#include <ncm_common.h>
#include <ncm_server_route.h>
#include <ncm_server_interface.h>

#include <ncm_server_ngi_main.h>
#include <ncm_server_ngi_common.h>
#include <ncm_server_ngi_event.h>
#include <ncm_server_ngi_cablelink.h>
#include <ncm_server_ngi_wanip.h>
#include <ncm_server_ngi_wifi.h>
#include <ncm_server_ngi_lanhost.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/

#ifdef CQ945817
#define NCM_SERVER_NGI_LINKUP_DELAY_MS  500     /*<! @brief  Delay value before starting GLOBAL_NET_SET processing.
                                                 * CQ945817 (previously CQ912254) asks a delay of 500msec. */
#else
#define NCM_SERVER_NGI_LINKUP_DELAY_MS  0       /*<! @brief  Delay value before starting GLOBAL_NET_SET processing. */
#endif /* CQ945817 */

#define NCM_SERVER_NGI_LINKUP_RETRY_DELAY_MS    7000    /*<! @brief  Delay value before retrying to connect NGI in case of previous failure. */


#define NCM_SERVER_NGI_CABLE_LINK_VERSION       (NGIServiceVersion)1U
#define NCM_SERVER_NGI_WAN_IP_VERSION           (NGIServiceVersion)1U
#ifndef NCM_NGI_HELPER_WIFI_V1
#define NCM_SERVER_NGI_WIFI_VERSION             (NGIServiceVersion)2U
#else
#define NCM_SERVER_NGI_WIFI_VERSION             (NGIServiceVersion)1U
#endif
#define NCM_SERVER_NGI_LAN_HOST_VERSION         (NGIServiceVersion)1U



/***************************************************************************
 *          Structures
 ***************************************************************************/

/*! @brief  Structure to hold information about a service to initialize. */
typedef struct
{
    NGIService          service;            /*<! @brief  Service to initialize. */
    NGIServiceVersion   expectedVersion;    /*<! @brief  Expected version for the service. */
    void              * returnedVtAddress;  /*<! @brief  Address to store the returned VT. */
    uint32_t            vtSize;             /*<! @brief  Max size to store the returned VT. */
    bool              * initializationFlag; /*<! @brief  Address of an optional service initialization flag. Can be NULL. */
} ncm_server_ngi_service_descr_t;


/***************************************************************************
 *          Static variables definitions
 ***************************************************************************/

NCM_NGI_Context g_ngi_ctx = {
        .is_initialised = false,
        .is_connected = false,
        .is_devices_retrieved = false,
        .is_events_initialised = false,
        .link_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID,
        .cablelink = {
                .get_capabilities = NULL,
                .get_info = NULL,
                .set_scanlist = NULL,
        },
        .wanip = {
                .get_capabilities = NULL,
                .get_config = NULL,
                .control = NULL,
                .get_status_info = NULL,
                .get_port_mapping_num_entries = NULL,
                .get_port_mapping_table = NULL,
                .add_port_mapping = NULL,
                .del_port_mapping = NULL,
                .open_event_queue = NULL,
                .close_event_queue = NULL,
                .subscribe_events = NULL,
                .get_event = NULL,
        },
        .lanhost = {
                .get_capabilities = NULL,
                .get_dhcp_server_config = NULL,
                .set_dhcp_server_config = NULL,
                .get_preassigned_addr_num_entries = NULL,
                .get_preassigned_addr_entries = NULL,
                .add_preassigned_addr = NULL,
                .del_preassigned_addr = NULL,
                .get_ip_interfaces_num_entries = NULL,
                .get_ip_interfaces = NULL,
                .add_ip_interface = NULL,
                .del_ip_interface = NULL,
                .dhcp_alg_set_config = NULL,
                .dhcp_alg_get_info = NULL,
                .dhcp_alg_initiate_search = NULL,
                .dhcp_alg_cancel_search = NULL,
                .dhcp_alg_get_search_status = NULL,
        },
        .wifi = {
        		.get_capabilities = NULL,
        		.interface_configure = NULL,
        		.interface_get_config = NULL,
#ifdef NCM_WIFI_ADVANCED
        		.scan_request = NULL,
        		.abort_scan_request = NULL,
        		.scan_retrieve_results = NULL,
        		.get_info = NULL,
#endif
        		.set_connection_config = NULL,
        		.get_connection_info = NULL,
#ifndef NCM_NGI_HELPER_WIFI_V1
        		.set_connection_config_ex = NULL,
        		.get_connection_info_ex = NULL,
#endif
#ifdef NCM_WIFI_ADVANCED
        		.connect = NULL,
        		.disconnect = NULL,
#endif
        		.power_control = NULL,
        		.power_get_state = NULL,
        		.wps_initiate_registration = NULL,
        		.wps_cancel_registration = NULL,
        		.wps_get_credentials = NULL,
        		.wps_generate_dev_pwd = NULL,
        		.ap_configure = NULL,
        		.ap_get_config = NULL,
        		.ap_get_num_associated_devices = NULL,
        		.ap_get_associated_device_addr = NULL,
                .open_event_queue = NULL,
                .close_event_queue = NULL,
                .subscribe_events = NULL,
                .get_event = NULL,
        },

        .is_cablelink_initialized = false,
        .is_wanip_initialized = false,
        .is_lanhost_initialized = false,
        .is_wifi_initialized = false,

        .wanip_event_fd = -1,
        .wifi_event_fd = -1,
};


static ncm_server_allocator_t s_ncm_server_ngi_interface_ctx_allocator;


static NCM_SESSION_Event_t g_linkup_event = {
        .events = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET,
        .ncm_event_u.interface = ""};

static NCM_SESSION_Event_t g_linkdown_event = {
        .events =  NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET,
        .ncm_event_u.interface = ""};


/*!@ brief  List of the NGI services to initialize. */
static ncm_server_ngi_service_descr_t s_ncm_ngi_service_list[] = {

        {NGI_SERVICE_CABLE_LINK_CONFIG,     NCM_SERVER_NGI_CABLE_LINK_VERSION,  (void*)&g_ngi_ctx.cablelink,    sizeof(g_ngi_ctx.cablelink),    &g_ngi_ctx.is_cablelink_initialized},
        {NGI_SERVICE_WAN_IP_CONNECTION,     NCM_SERVER_NGI_WAN_IP_VERSION,      (void*)&g_ngi_ctx.wanip,        sizeof(g_ngi_ctx.wanip),        &g_ngi_ctx.is_wanip_initialized},
        {NGI_SERVICE_WIFI_CONFIGURATION,    NCM_SERVER_NGI_WIFI_VERSION,        (void*)&g_ngi_ctx.wifi,         sizeof(g_ngi_ctx.wifi),         &g_ngi_ctx.is_wifi_initialized},
        {NGI_SERVICE_LAN_HOST_CONFIG,       NCM_SERVER_NGI_LAN_HOST_VERSION,    (void*)&g_ngi_ctx.lanhost,      sizeof(g_ngi_ctx.lanhost),      &g_ngi_ctx.is_lanhost_initialized},
        {NGI_SERVICE_UNDEF,                 0U,                                 NULL,                           0U,                             NULL}
};


/***************************************************************************/


/***************************************************************************
 *          Static functions - Interface
 ***************************************************************************/


static void ncm_server_ngi_interface_ctx_init(
        ncm_ngi_interface_ctx * ngi_ctx,
        const NGIDevice       * dev)
{
    NCM_LOG_FN_ENTRY(("ncm_server_ngi_interface_ctx_init"));

    /* Reset all the fields. */
    memset(ngi_ctx, 0, sizeof(*ngi_ctx));
#ifdef NCM_NGI_HELPER_LANHOST_DRAFT
    ngi_ctx->lanhost.hn_client_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    ngi_ctx->lanhost.hn_client_search_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
#else
    ngi_ctx->lanhost.dhcp_alg_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    ngi_ctx->lanhost.dhcp_alg_search_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
#endif

    /* Initialize with the NGI device structure. */
    memcpy(&ngi_ctx->dev, dev, sizeof(NGIDevice));

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}


static void ncm_server_ngi_interface_ctx_free(
        ncm_ngi_interface_ctx ** ngi_ctx)
{
    NCM_LOG_FN_ENTRY(("ncm_server_ngi_interface_ctx_free"));
    NCM_COMMON_ASSERT(NULL != ngi_ctx);

    ncm_server_free_element(
            &s_ncm_server_ngi_interface_ctx_allocator,
            ngi_ctx);

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}


/*! @brief  Uninitialize the interface. Must be called before freeing the interface. */
static void ncm_server_ngi_interface_uninit(
        ncm_server_interface_status * interface)
{
    NCM_LOG_FN_ENTRY(("ncm_server_ngi_interface_uninit"));

    if (NCM_NGI_INTERFACE_HAS_LANHOST_SERVICE(interface))
    {
        (void)ncm_server_ngi_lanhost_interface_uninit(interface);
    }

    if (NCM_NGI_INTERFACE_HAS_WIFI_SERVICE(interface))
    {
        (void)ncm_server_ngi_wifi_interface_uninit(interface);
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


/*! @brief  Allocate and initialize the NCM interface from a NGI device. */
static SYSTEM_STATUS ncm_server_ngi_interface_create(
        ncm_server_interface_status  ** interface,
        const NCM_IF_Name_t             ifName,
        const NGIDevice               * dev)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status *l_interface = NULL;
    ncm_ngi_interface_ctx *l_ngi_ctx = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_interface_create"));
    NCM_COMMON_ASSERT(NULL != interface);
    NCM_COMMON_ASSERT(NULL != dev);

    /* Allocate the interface structure before adding it in the list. */
    l_status = ncm_server_interface_status_create(
            &l_interface, ifName,
            NCM_IF_TYPE_UNDEF, NCM_IF_ACCESS_METHOD_NGI);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Failed to create interface \"%s\": %#x.",
                ifName, l_status));
        goto Error;
    }


    /* Create a NGI context. */
    l_status = ncm_server_alloc_element(
            &s_ncm_server_ngi_interface_ctx_allocator,
            &l_ngi_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the NGI context of the interface \"%s\": %#x.",
                ifName,
                l_status));
        goto Error;
    }

    ncm_server_ngi_interface_ctx_init(l_ngi_ctx, dev);

    /* Attach this NGI context to the NCM interface. */
    l_interface->ctx = /*(ncm_if_ctx_t *)*/(void *)l_ngi_ctx;

    /* Return the created interface. */
    *interface = l_interface;

Error:
    /* in case of error, free the allocated interface and NGI context. */
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        if (NULL != l_ngi_ctx)
        {
            ncm_server_ngi_interface_ctx_free(&l_ngi_ctx);
        }

        if (NULL != l_interface)
        {
            ncm_server_interface_status_free(&l_interface);
        }
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return l_status;
}


/*! @brief  Un-initialize and free the NCM interface and NGI context. */
static SYSTEM_STATUS ncm_server_ngi_interface_destroy(
        ncm_server_interface_status ** interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status *l_interface = NULL;
    ncm_ngi_interface_ctx *l_ngi_ctx = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_interface_destroy"));

    l_interface = *interface;

    /* Uninit the interface before freeing it. */
    ncm_server_ngi_interface_uninit(l_interface);

    /* Free the NGI context, then the NCM interface. */
    l_ngi_ctx = NCM_NGI_GET_INTERFACE_CTX(l_interface);
    if (NULL != l_ngi_ctx)
    {
        ncm_server_ngi_interface_ctx_free(&l_ngi_ctx);
    }

    /* Free the NCM interface. */
    ncm_server_interface_status_free(interface);

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return l_status;
}


/***************************************************************************
 *          Static functions
 ***************************************************************************/


static SYSTEM_STATUS ncm_ngi_append_new_device(
                    const NGIDevice * dev,
                    uint32_t id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;
    NGI_STATUS l_ngi_status;
    NGIService l_services[10];
    uint32_t l_nbServ = 0U;
    uint32_t l_iServ = 0U;
    NCM_IF_Name_t l_ifName = "";

    NCM_LOG_FN_ENTRY("ncm_ngi_append_new_device");


    /* Create a nice name for this interface. */
    ncm_ngi_common_create_if_name(l_ifName, dev);

    l_status = ncm_server_ngi_interface_create(&l_interface, l_ifName, dev);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't create the interface \"%s\".", l_ifName));
        goto Error;
    }
    else
    {
        NCM_LOG_INFO(("The NCM interface named \"%s\" has been created.",
                    l_ifName));
    }

    /* Retrieve all the device services. */
    l_ngi_status = ngi_get_device_num_services(dev, &l_nbServ);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - ngi_get_device_num_services error (%#x) for interface \"%s\":.", l_ngi_status, l_ifName));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }
    l_ngi_status = ngi_get_device_services(dev, l_services);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - ngi_get_device_services error (%#x) for interface \"%s\".", l_ngi_status, l_ifName));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Parse all the services. */
    for (l_iServ=0; (l_iServ<l_nbServ); l_iServ++)
    {
        switch (l_services[l_iServ])
        {
            case  NGI_SERVICE_CABLE_LINK_CONFIG:
            {
                if (!g_ngi_ctx.is_cablelink_initialized)
                {
                    NCM_LOG_ERROR(("NGI interface \"%s\" supports service \"%s\" which is not initialized.",
                            l_interface->Name, ncm_ngi_service_itos(l_services[l_iServ])));
                }
                else
                {
                    /* TODO: PVA - Hack to make queue opening success.
                     * Capabilities should be stored in the context.
                     */
                    NGICableLinkCapabilities  l_capabilities;
                    l_status = ncm_server_ngi_cablelink_get_capabilities(dev, &l_capabilities);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Impossible to retrieve \"%s\" capabilities for interface \"%s\" : %#lx.",
                                ncm_ngi_service_itos(l_services[l_iServ]), l_interface->Name, l_status));
                    }

                    ncm_server_ngi_interface_init_cablelink_vt(l_interface);

                    /* Indicate the Cable Link service has been initiated on this interface. */
                    NCM_NGI_INTERFACE_SET_CABLELINK_SERVICE(l_interface);
                }

                l_interface->type = NCM_IF_TYPE_DOCSIS;
                break;
            }
            case  NGI_SERVICE_WAN_IP_CONNECTION:
            {
                if (!g_ngi_ctx.is_wanip_initialized)
                {
                    NCM_LOG_ERROR(("NGI interface \"%s\" supports service \"%s\" which is not initialized.",
                            l_interface->Name, ncm_ngi_service_itos(l_services[l_iServ])));
                }
                else
                {
                    /* TODO: PVA - Hack to make queue opening success.
                     * Capabilities should be stored in the context.
                     */
                    NGIWANIPConnectionCapabilities  l_capabilities;
                    l_status = ncm_server_ngi_wanip_get_capabilities(dev, &l_capabilities);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Impossible to retrieve \"%s\" capabilities for interface \"%s\" : %#lx.",
                                ncm_ngi_service_itos(l_services[l_iServ]), l_interface->Name, l_status));
                    }

                    ncm_server_ngi_wanip_interface_init(l_interface);

                    /* Indicate the WAN IP service has been initiated on this interface. */
                    NCM_NGI_INTERFACE_SET_WANIP_SERVICE(l_interface);
                }

                /* If the interface type is not set, we presume it's a DOCSIS type. */
                if (l_interface->type == NCM_IF_TYPE_UNDEF)
                {
                    l_interface->type = NCM_IF_TYPE_DOCSIS;
                }
                break;
            }
            case  NGI_SERVICE_WIFI_CONFIGURATION:
            {
                if (!g_ngi_ctx.is_wifi_initialized)
                {
                    NCM_LOG_ERROR(("NGI interface \"%s\" supports service \"%s\" which is not initialized.",
                            l_interface->Name, ncm_ngi_service_itos(l_services[l_iServ])));
                }
                else
                {
                    (void)ncm_server_ngi_wifi_interface_init(l_interface);

                    /* Indicate the Wifi service has been initiated on this interface. */
                    NCM_NGI_INTERFACE_SET_WIFI_SERVICE(l_interface);
                }

                l_interface->type = NCM_IF_TYPE_WIFI;
                break;
            }
            case  NGI_SERVICE_LAN_HOST_CONFIG:
            {
                if (!g_ngi_ctx.is_lanhost_initialized)
                {
                    NCM_LOG_ERROR(("NGI interface \"%s\" supports service \"%s\" which is not initialized.",
                            l_interface->Name, ncm_ngi_service_itos(l_services[l_iServ])));
                }
                else
                {
                    (void)ncm_server_ngi_lanhost_interface_init(l_interface);

                    /* Indicate the LAN Host service has been initiated on this interface. */
                    NCM_NGI_INTERFACE_SET_LANHOST_SERVICE(l_interface);
                }

                /* If the interface type is not set, we presume it's a Bridge type (not Ethernet, see CQ909240). */
                if (l_interface->type == NCM_IF_TYPE_UNDEF)
                {
                    l_interface->type = NCM_IF_TYPE_BRIDGE;
                }
                break;
            }
            case  NGI_SERVICE_BRIDGE_CONFIG:
            {
                l_interface->type = NCM_IF_TYPE_BRIDGE;
                break;
            }
            case  NGI_SERVICE_LAN_ETH_CONFIG:
            {
                /* If the interface type is not set, we presume it's an Ethernet type. */
                if (l_interface->type == NCM_IF_TYPE_UNDEF)
                {
                    l_interface->type = NCM_IF_TYPE_ETH;
                }
                break;
            }
            /* Fall through. */
            case  NGI_SERVICE_UNDEF:
            case  NGI_SERVICE_DEVICE_INFO:
            case  NGI_SERVICE_POWER_MANAGEMENT:
            case  NGI_SERVICE_QOS_MANAGEMENT:
            case  NGI_SERVICE_LAYER_3_FORWARDING:
            case  NGI_SERVICE_LASTVALUE:
            default:
            {
                NCM_LOG_WARN(("Unsupported NGI service \"%s\" of the device for the interface \"%s\".",
                        ncm_ngi_service_itos(l_services[l_iServ]), l_ifName));
                break;
            }
        }
    }

    l_status = ncm_server_main_add_new_interface_status(l_interface);
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        if(NCM_SERVER_INTERFACE_STATUS_IS_HIDDEN(l_interface))
        {
             NCM_LOG_INFO(("Hidden interface \"%s\". Won't be advertised.", l_interface->Name));
        }
        else
        {
            l_status = ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_WARN(("Impossible to send event for the new \"%s\" interface: %#lx.", l_interface->Name, l_status));
            }
        }
    }
    else if (NCM_STATUS_EXIST == l_status)
    {
        NCM_LOG_INFO(("The new \"%s\" interface already exists. So no need to notify it.", l_interface->Name));
        l_status = NCM_STATUS_OK;
    }
    else
    {
        NCM_LOG_ERROR(("Impossible to add the new \"%s\" interface: %#lx.", l_interface->Name, l_status));
        goto Error;
    }


Error:
    /* in case of error, free the allocated interface and NGI context. */
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        if (NULL != l_interface)
        {
            (void)ncm_server_ngi_interface_destroy(&l_interface);
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_retrieve_all_devices(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;
    uint32_t iDev = 0U, nbDev = 0U;
    NGIDevice dev;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_retrieve_all_devices"));

    /* Retrieve devices and add them to NCM interfaces list */
    ngi_get_num_devices(&nbDev);
    for (iDev=0; iDev<nbDev; iDev++)
    {
        l_ngi_status = ngi_get_device(&dev, iDev);
        if (NGI_STATUS_OK != l_ngi_status)
        {
            NCM_LOG_ERROR(("NCM NGI - ngi_get_device error: %s.",
                    ncm_ngi_status_itos(l_ngi_status)));
            l_status = ncm_ngi_common_convert_status(l_ngi_status);
            goto Error;
        }

        l_status = ncm_ngi_append_new_device(&dev, iDev);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Could not create device: %#x.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_ngi_remove_all_devices(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;
    uint32_t iDev = 0U, nbDev = 0U;
    NGIDevice dev;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_remove_all_devices"));

    /* TODO: PVA - We should not be able to retrieve devices when NGI has disconnected.
     * Change this code to process the interface list instead of the NGI device list.
     */

    /* Retrieve devices and add them to NCM interfaces list */
    ngi_get_num_devices(&nbDev);
    for (iDev=0; iDev<nbDev; iDev++)
    {
        l_ngi_status = ngi_get_device(&dev, iDev);
        if (NGI_STATUS_OK != l_ngi_status)
        {
            NCM_LOG_ERROR(("NCM NGI - ngi_get_device error: %s.",
                    ncm_ngi_status_itos(l_ngi_status)));
            l_status = ncm_ngi_common_convert_status(l_ngi_status);
            goto Error;
        }

        /* Search for the corresponding interface. */
        l_interface = ncm_ngi_get_interface_from_ngi_dev(&dev);
        if (NULL == l_interface)
        {
            NCM_LOG_ERROR(("NCM NGI - Could not find interface for NGI device handle (%#x).",
                    dev.handle));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        /* Generate the event now, before the interface is freed. */
        l_status = ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_WARN(("Impossible to send event for the deleted \"%s\" interface: %#lx.", l_interface->Name, l_status));
        }

        /* Uninitialize the interface */
        ncm_server_ngi_interface_uninit(l_interface);

        /* Delete the NGI context. */
        if (NULL == l_interface->ctx)
        {
            NCM_LOG_ERROR(("No NGI context for the interface \"%s\".", l_interface->Name));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        ncm_server_ngi_interface_ctx_free((ncm_ngi_interface_ctx **)&l_interface->ctx);

        l_status = ncm_server_main_remove_interface(l_interface->Name);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Could not remove interface \"%s\": %#x.", l_interface->Name, l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_ngi_init_service(
                    NGIService service,
                    NGIServiceVersion expectedVersion,
                    void *const vt,
                    uint32_t vt_size)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;
    NGIServiceVersion l_version;

    NCM_LOG_FN_ENTRY(("ncm_ngi_init_service"));


    /* Check service version */
    l_ngi_status = ngi_get_service_version(service, &l_version);
    if (NGI_STATUS_NOT_SUPPORTED == l_ngi_status)
    {
        /* It's possible for a platform to not support a NGI service. */

        NCM_LOG_INFO(("NCM NGI - Unsupported service \"%s\" - ngi_get_service_version returned: %s.",
                ncm_ngi_service_itos(service),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }
    else if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - ngi_get_service_version \"%s\" error: %s.",
                ncm_ngi_service_itos(service),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }
    else
    {
        /* MISRA */
    }

    /* Currently NCM supports only one version of each service. */
    if (l_version != expectedVersion)
    {
        NCM_LOG_ERROR(("NCM NGI - Wrong service \"%s\" version (%u instead of %u).",
                ncm_ngi_service_itos(service), l_version, expectedVersion));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    /* Retrieve the virtual table of functions for this service */
    l_ngi_status = ngi_get_service_vt(service, vt, vt_size);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - ngi_get_service_vt \"%s\" error: %s.",
                ncm_ngi_service_itos(service),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_ngi_term_service(
                    NGIService service)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_ngi_term_service"));

    /* Nothing to do, all is done during link down event... */

#if 0
    /* De-register callback to receive events from this service. */
    l_status = ncm_ngi_term_service_events(service);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - unable to terminate the service: %#lx.", l_status));
        goto Error;
    }

Error:
#endif
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_init_all_services(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_i = 0U;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_init_all_services"));


    /* Process the list of services to be initialized. */
    for (l_i = 0U; (NGI_SERVICE_UNDEF != s_ncm_ngi_service_list[l_i].service); l_i++)
    {
        l_status = ncm_ngi_init_service(
                s_ncm_ngi_service_list[l_i].service,
                s_ncm_ngi_service_list[l_i].expectedVersion,
                s_ncm_ngi_service_list[l_i].returnedVtAddress,
                s_ncm_ngi_service_list[l_i].vtSize);
        if (NCM_STATUS_NOT_SUPPORTED == l_status)
        {
            NCM_LOG_INFO(("NGI implementation does not support service \"%s\".",
                    ncm_ngi_service_itos(s_ncm_ngi_service_list[l_i].service)));

            /* This service is not supported by current implementation.
             * Continue without error.
             */
            l_status = NCM_STATUS_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to init NGI service \"%s\": %#x.",
                    ncm_ngi_service_itos(s_ncm_ngi_service_list[l_i].service),
                    l_status));
            goto Error;
        }
        else
        {
            NCM_LOG_INFO(("Initialized the NGI service \"%s\".",
                    ncm_ngi_service_itos(s_ncm_ngi_service_list[l_i].service)));

            /* Set the optional initialization flag. */
            if (NULL != s_ncm_ngi_service_list[l_i].initializationFlag)
            {
                *s_ncm_ngi_service_list[l_i].initializationFlag = true;
            }
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_term_all_services(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_i = 0U;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_term_all_services"));


    /* Process the list of services to be uninitialized. */
    for (l_i = 0U; (NGI_SERVICE_UNDEF != s_ncm_ngi_service_list[l_i].service); l_i++)
    {
        l_status = ncm_ngi_term_service(s_ncm_ngi_service_list[l_i].service);
        if (NCM_STATUS_NOT_SUPPORTED == l_status)
        {
            NCM_LOG_INFO(("NGI cannot terminate unsupported service \"%s\".",
                    ncm_ngi_service_itos(s_ncm_ngi_service_list[l_i].service)));

            l_status = NCM_STATUS_OK;   /* Continue with success. */
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to terminate NGI service \"%s\": %#u.",
                    ncm_ngi_service_itos(s_ncm_ngi_service_list[l_i].service),
                    l_status));

            l_status = NCM_STATUS_OK;   /* Continue anyway with success. */
        }
        else
        {
            /* MISRA */
        }

        /* Unset the optional initialization flag. */
        if (NULL != s_ncm_ngi_service_list[l_i].initializationFlag)
        {
            *s_ncm_ngi_service_list[l_i].initializationFlag = false;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_init_all_service_events(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_init_all_service_events"));

    /* Initialize events for WAN IP service. */
    if (g_ngi_ctx.is_wanip_initialized)
    {
        l_status = ncm_ngi_event_init_wanip_listener();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to initialize the events for the service %s: %#x",
                    ncm_ngi_service_itos(NGI_SERVICE_WAN_IP_CONNECTION), l_status));
            goto Error;
        }
    }

    /* Initialize events for Wifi service. */
    if (g_ngi_ctx.is_wifi_initialized)
    {
        l_status = ncm_ngi_event_init_wifi_listener();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to initialize the events for the service %s: %#x",
                    ncm_ngi_service_itos(NGI_SERVICE_WIFI_CONFIGURATION), l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_term_all_service_events(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_term_all_service_events"));

    if (g_ngi_ctx.is_wanip_initialized)
    {
        /* Terminate events for WAN IP service. */
        l_status = ncm_ngi_event_term_wanip_listener();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to terminate the events for the service %s: %#x",
                    ncm_ngi_service_itos(NGI_SERVICE_WAN_IP_CONNECTION), l_status));
        }
    }

    /* Terminate events for Wifi service. */
    if (g_ngi_ctx.is_wifi_initialized)
    {
        l_status = ncm_ngi_event_term_wifi_listener();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to terminate the events for the service %s: %#x",
                    ncm_ngi_service_itos(NGI_SERVICE_WIFI_CONFIGURATION), l_status));
        }
    }

    /* Return with success to avoid failing linkdown. */
    l_status = NCM_STATUS_OK;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  LAN Link Up process: connect the NGI, and if necessary retrieve the devices and subscribe to events. */
static SYSTEM_STATUS ncm_server_ngi_linkup_process(const struct sockaddr_storage * gatewayAddr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_linkup_process"));

/* TODO: PVA - reactivate code. */
#if 0
    /* If NGI is connected, disconnect then reconnect. */
    if (g_ngi_ctx.is_connected)
    {
        l_ngi_status = ngi_disconnect();

        /* Always return OK... */
        if (NGI_STATUS_OK != l_ngi_status)
        {
            NCM_LOG_ERROR(("NCM NGI - Disconnection error: %s.",
                    ncm_ngi_status_itos(l_ngi_status)));
            l_status = ncm_ngi_common_convert_status(l_ngi_status);
            goto Error;
        }

        g_ngi_ctx.is_connected = false; /* Network Gateway is now disconnected. */
    }
#endif

    /* Connect to the Network Gateway. */
    if (!g_ngi_ctx.is_connected)
    {
        l_ngi_status = ngi_connect(gatewayAddr);
        if (NGI_STATUS_OK != l_ngi_status)
        {
            NCM_LOG_ERROR(("NCM NGI - Connection error: %s.",
                    ncm_ngi_status_itos(l_ngi_status)));
            l_status = ncm_ngi_common_convert_status(l_ngi_status);
            goto Error;
        }

        g_ngi_ctx.is_connected = true;  /* Network Gateway is now connected. */
    }

    /* Retrieve all the NGI devices. */
    if (!g_ngi_ctx.is_devices_retrieved)
    {
        l_status = ncm_server_ngi_retrieve_all_devices();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NCM NGI - Retrieve devices error (%#x).", l_status));
            goto Error;
        }

        g_ngi_ctx.is_devices_retrieved = true;
    }
    else {
        NCM_LOG_INFO(("NCM NGI - Devices have already been retrieved."));
    }

    /* Subscribe to the events. */
    if (!g_ngi_ctx.is_events_initialised)
    {
        /* Register callback to receive events from this service. */
        l_status = ncm_server_ngi_init_all_service_events();
        if (NCM_STATUS_OK != l_status)
        {
            NCM_LOG_ERROR(("NCM NGI - Initialize all service events error (%#x).", l_status));
            goto Error;
        }

        g_ngi_ctx.is_events_initialised = true;
    }
    else {
        NCM_LOG_INFO(("NCM NGI - Events are already initialized."));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  LAN Link Down process: unsubscribe from events, remove all devices and disconnect the NGI. */
static SYSTEM_STATUS ncm_server_ngi_linkdown_process(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_linkdown_process"));


    /* Unsubscribe from NGI events. */
    if (g_ngi_ctx.is_events_initialised)
    {
        /* De-register callback to receive events from all services. */
        l_status = ncm_server_ngi_term_all_service_events();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NCM NGI - Terminate all service events error (%#x).", l_status));
            goto Error;
        }
        g_ngi_ctx.is_events_initialised = false;    /* Events are now de-registered. */
    }
    else
    {
        NCM_LOG_INFO(("NCM NGI - Events were not registered."));
    }

    /* Remove all the NGI devices. */
    if (g_ngi_ctx.is_devices_retrieved)
    {
        l_status = ncm_server_ngi_remove_all_devices();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NCM NGI - Remove devices error (%#x).", l_status));
            goto Error;
        }
        g_ngi_ctx.is_devices_retrieved = false;     /* All devices are now removed. */
    }
    else
    {
        NCM_LOG_INFO(("NCM NGI - Devices have already been removed."));
    }

    /* If NGI is connected, disconnect it. */
    if (g_ngi_ctx.is_connected)
    {
        l_ngi_status = ngi_disconnect();

        /* Will always return OK anyway... */
        if (NGI_STATUS_OK != l_ngi_status)
        {
            NCM_LOG_ERROR(("NCM NGI - Disconnection error: %s.",
                    ncm_ngi_status_itos(l_ngi_status)));
            l_status = ncm_ngi_common_convert_status(l_ngi_status);
            goto Error;
        }
        g_ngi_ctx.is_connected = false; /* The Network Gateway is now disconnected. */
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  NCM NGI Link Up alarm callback. */
static void ncm_server_ngi_linkup_alarm_cb (ncm_scheduler_handle_t *sched_hdl, void *user_ctx, ncm_server_scheduler_alarm_id intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct sockaddr_storage gatewayAddr;
#ifndef DIAG_RELEASE
    char gatewayAddrStr[INET6_ADDRSTRLEN];
#endif /* DIAG_RELEASE */

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_linkup_alarm_cb"));


    /* Retrieve the gateway address. */
    l_status = ncm_server_route_get_default_gateway_from_kernel(&gatewayAddr, NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Unable to retrieve the gateway address: %#x.", l_status));
        goto Error;
    }

#ifndef DIAG_RELEASE
    (void)ncm_common_display_sockaddr_storage( &gatewayAddr,
                                        gatewayAddrStr,
                                        sizeof(gatewayAddrStr));
    NCM_LOG_INFO(("NCM NGI will connect to default gateway %s.", gatewayAddrStr));
#endif /* DIAG_RELEASE */


    /* Connect to the NGI, and retrieve the devices, subscribe to events. */
    l_status = ncm_server_ngi_linkup_process(&gatewayAddr);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Unable to process the gateway connection: %#x.", l_status));
        goto Error;
    }

Error:
    g_ngi_ctx.link_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;

    /* Try again to connect in a few seconds. */
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        SYSTEM_STATUS ll_status = NCM_STATUS_OK;

        NCM_LOG_ERROR(("NCM NGI - Will try again to connect to the gateway in %u msec.",
                NCM_SERVER_NGI_LINKUP_RETRY_DELAY_MS));

        ll_status = ncm_server_main_scheduler_add_alarm(
                NCM_SERVER_NGI_LINKUP_RETRY_DELAY_MS,
                ncm_server_ngi_linkup_alarm_cb,
                0U,
                &g_ngi_ctx,
                &g_ngi_ctx.link_alarm_id);
        if (!SYSTEM_STATUS_IS_OK(ll_status))
        {
            NCM_LOG_ERROR(("NCM NGI - Unable to schedule the Link Up process task: %#x.", ll_status));
        }
    }
    NCM_LOG_FN_EXIT(l_status);
}


/*! @brief  NCM NGI Link Down alarm callback. */
static void ncm_server_ngi_linkdown_alarm_cb (ncm_scheduler_handle_t *sched_hdl, void *user_ctx, ncm_server_scheduler_alarm_id intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_linkdown_alarm_cb"));


    l_status = ncm_server_ngi_linkdown_process();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Unable to process the gateway disconnection: %#x.", l_status));
        goto Error;
    }

Error:
    g_ngi_ctx.link_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    NCM_LOG_FN_EXIT(l_status);
}


#ifndef NCM_NGI_NO_CATCH_ERRORS     /* Define this to disable catching of connection errors. */
/*! @brief  NCM NGI Reconnect alarm callback.
 * This is an immediate Link Down and a schedule of Link Up.
 */
static void ncm_server_ngi_reconnect_alarm_cb (ncm_scheduler_handle_t *sched_hdl, void *user_ctx, ncm_server_scheduler_alarm_id intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_reconnect_alarm_cb"));

    l_status = ncm_server_ngi_linkdown_process();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Unable to process the gateway disconnection: %#x.", l_status));

        /* Schedule anyway a reconnection... */
    }

    /* Try to reconnect in a few seconds. */
    l_status = ncm_server_main_scheduler_add_alarm(
            NCM_SERVER_NGI_LINKUP_RETRY_DELAY_MS,
            ncm_server_ngi_linkup_alarm_cb,
            0U,
            &g_ngi_ctx,
            &g_ngi_ctx.link_alarm_id);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Unable to schedule the Link Up process task: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}
#endif  /* NCM_NGI_NO_CATCH_ERRORS */


/*! @brief NCM NGI Link Up event callback. */
static void ncm_server_ngi_linkup_event_cb(const NCM_SESSION_Event_t * event, void *user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_linkup_event_cb"));


    if (NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET == event->events)
    {
        if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID != g_ngi_ctx.link_alarm_id)
        {
            l_status = ncm_server_main_scheduler_del_alarm(g_ngi_ctx.link_alarm_id);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("NGI cannot remove linkup/down task (id %#x): %#x.", g_ngi_ctx.link_alarm_id, l_status));
            }
            g_ngi_ctx.link_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
        }
        /* Schedule a task to process the event. */
        l_status = ncm_server_main_scheduler_add_alarm(
                NCM_SERVER_NGI_LINKUP_DELAY_MS,
                ncm_server_ngi_linkup_alarm_cb,
                0U,
                &g_ngi_ctx,
                &g_ngi_ctx.link_alarm_id);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NCM NGI - Unable to schedule the Link Up process task: %#x.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


/*! @brief NCM NGI Link Down event callback. */
static void ncm_server_ngi_linkdown_event_cb(const NCM_SESSION_Event_t * event, void *user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_linkdown_event_cb"));


    if (NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET == event->events)
    {
        if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID != g_ngi_ctx.link_alarm_id)
        {
            l_status = ncm_server_main_scheduler_del_alarm(g_ngi_ctx.link_alarm_id);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("NGI cannot remove linkup/down task (id %#x): %#x.", g_ngi_ctx.link_alarm_id, l_status));
            }
            g_ngi_ctx.link_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
        }
        /* Schedule a task to process the event. */
        l_status = ncm_server_main_scheduler_add_alarm(
                0, ncm_server_ngi_linkdown_alarm_cb,
                0U, &g_ngi_ctx,
                &g_ngi_ctx.link_alarm_id);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NCM NGI - Unable to schedule the Link Down process task: %#x.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

void ncm_server_main_connection_error_exception_cb(void)
{
#ifndef NCM_NGI_NO_CATCH_ERRORS     /* Define this to disable catching of connection errors. */
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY(("ncm_server_main_connection_error_exception_cb"));

    /* A connection error occured. We will disconnect then reconnect further. */

    /* We do it in a separate task, to avoid removing too soon the interface
     * which issued this exception.
     */
    if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID != g_ngi_ctx.link_alarm_id)
    {
        l_status = ncm_server_main_scheduler_del_alarm(g_ngi_ctx.link_alarm_id);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NCM NGI - Cannot remove linkup/down task (id %#x): %#x.", g_ngi_ctx.link_alarm_id, l_status));
        }
        g_ngi_ctx.link_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    }

    l_status = ncm_server_main_scheduler_add_alarm(
            0, ncm_server_ngi_reconnect_alarm_cb,
            0U, &g_ngi_ctx,
            &g_ngi_ctx.link_alarm_id);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Unable to schedule the Reconnect process task: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
#endif  /* NCM_NGI_NO_CATCH_ERRORS */
}


SYSTEM_STATUS ncm_server_ngi_init(uint32_t priority)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_init"));


    /* Initialise the API */
    if (!g_ngi_ctx.is_initialised)
    {
        NCM_LOG_INFO(("Initialization of the NGI with the thread priority %u...", priority));

        l_ngi_status = ngi_initialise((int)priority);
        if (NGI_STATUS_OK != l_ngi_status)
        {
            NCM_LOG_ERROR(("NGI initialisation error: %s.",
                    ncm_ngi_status_itos(l_ngi_status)));
            l_status = ncm_ngi_common_convert_status(l_ngi_status);
            goto Error;
        }

        l_status = ncm_server_ngi_init_all_services();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NGI - Services initialisation error (%#x).", l_status));
            goto Error;
        }


        NCM_LOG_INFO(("NGI subscribes to LAN events"));

        /* Subscribe to NCM LAN Link Up event to connect to the gateway. */
        l_status = ncm_server_main_event_subscribe(&g_linkup_event, ncm_server_ngi_linkup_event_cb, &g_ngi_ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NGI - NCM Link Up event subscription error (%#x).", l_status));
            goto Error;
        }

        /* Subscribe to NCM LAN Link Down event to disconnect from the gateway. */
        l_status = ncm_server_main_event_subscribe(&g_linkdown_event, ncm_server_ngi_linkdown_event_cb, &g_ngi_ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NGI - NCM Link Down event subscription error (%#x).", l_status));
            goto Error;
        }

        g_ngi_ctx.is_initialised = true;    /* NGI Lib is initialized. */
    }


Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ngi_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_term"));


    /* Unitialise the API */
    if (g_ngi_ctx.is_initialised)
    {
        NCM_LOG_INFO(("Termination of the NGI..."));

        /* Unsubscribe from NCM LAN Link Up events. */
        l_status = ncm_server_main_event_unsubscribe( &g_linkup_event, ncm_server_ngi_linkup_event_cb, &g_ngi_ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NGI - NCM Link Up event unsubscription error (%#x).", l_status));
        }

        /* Unsubscribe from NCM LAN Link Down events. */
        l_status = ncm_server_main_event_unsubscribe( &g_linkdown_event, ncm_server_ngi_linkdown_event_cb, &g_ngi_ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NGI - NCM Link Down event unsubscription error (%#x).", l_status));
        }

        /* Remove any scheduled task. */
        if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID != g_ngi_ctx.link_alarm_id)
        {
            l_status = ncm_server_main_scheduler_del_alarm(g_ngi_ctx.link_alarm_id);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("NGI cannot remove linkup/down task (id %#x): %#x.", g_ngi_ctx.link_alarm_id, l_status));
            }
            g_ngi_ctx.link_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
        }

        /* If NCM link Down was not received, perform the link down process. */
        l_status = ncm_server_ngi_linkdown_process();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NGI - Services termination error (%#x).", l_status));
        }

        /* Terminate all the services. */
        l_status = ncm_server_ngi_term_all_services();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("NGI - Services termination error (%#x).", l_status));
        }

        l_ngi_status = ngi_terminate();
        if (NGI_STATUS_OK != l_ngi_status)
        {
            NCM_LOG_ERROR(("NGI termination error: %s.",
                    ncm_ngi_status_itos(l_ngi_status)));
        }

        g_ngi_ctx.is_initialised = false;   /* NGI is now uninitialised. */
    }
    else
    {
        NCM_LOG_ERROR(("NGI API already terminated."));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ngi_interface_ctx_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_interface_ctx_allocator_create"));

    l_status = ncm_server_allocator_create(
            &s_ncm_server_ngi_interface_ctx_allocator,
            memory_pool,
            max_instance,
            sizeof(ncm_ngi_interface_ctx),
            "ncm_ngi_interface_ctx");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ngi_interface_ctx_allocator_destroy(void)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_ngi_interface_ctx_allocator_destroy"));

    l_status = ncm_server_allocator_destroy(
            &s_ncm_server_ngi_interface_ctx_allocator);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



