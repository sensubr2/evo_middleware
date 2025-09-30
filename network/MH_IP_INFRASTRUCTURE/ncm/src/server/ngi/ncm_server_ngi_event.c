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

#include <ncm_server_main.h>
#include <ncm_server_portmapping_mng.h>

#include <ncm_server_ngi_event.h>
#include <ncm_server_ngi_common.h>
#include <ncm_server_ngi_cablelink.h>
#include <ncm_server_ngi_wanip.h>
#include <ncm_server_ngi_wifi.h>


/***************************************************************************
 *          Static variables definitions
 ***************************************************************************/

#ifndef DIAG_RELEASE
static char *unknown_str = "<unknown>";
#endif /* !DIAG_RELEASE */


/***************************************************************************
 *          Static functions
 ***************************************************************************/

#ifndef DIAG_RELEASE
static char *ncm_ngi_event_wanip_itos(uint32_t wanip_event)
{
    char *event_str = unknown_str;

    switch(wanip_event)
    {
        case NGI_WANIPCONNECTION_EVENT_UNCONFIGURED:
        {
            event_str = "NGI_WANIPCONNECTION_EVENT_UNCONFIGURED";
            break;
        }
        case NGI_WANIPCONNECTION_EVENT_CONNECTING:
        {
            event_str = "NGI_WANIPCONNECTION_EVENT_CONNECTING";
            break;
        }
        case NGI_WANIPCONNECTION_EVENT_CONNECTED:
        {
            event_str = "NGI_WANIPCONNECTION_EVENT_CONNECTED";
            break;
        }
        case NGI_WANIPCONNECTION_EVENT_DISCONNECTING:
        {
            event_str = "NGI_WANIPCONNECTION_EVENT_DISCONNECTING";
            break;
        }
        case NGI_WANIPCONNECTION_EVENT_DISCONNECTED:
        {
            event_str = "NGI_WANIPCONNECTION_EVENT_DISCONNECTED";
            break;
        }
        case NGI_WANIPCONNECTION_EVENT_NEW_EXTERNAL_IP_ADDR:
        {
            event_str = "NGI_WANIPCONNECTION_EVENT_NEW_EXTERNAL_IP_ADDR";
            break;
        }
        default:
        {
            break;
        }
    }

    return event_str;
}


static char *ncm_ngi_event_wifi_itos(uint32_t wifi_event)
{
    char *event_str = unknown_str;

    switch(wifi_event)
    {
        case NGI_WIFI_EVENT_SCAN_COMPLETED:
        {
            event_str = "NGI_WIFI_EVENT_SCAN_COMPLETED";
            break;
        }
        case NGI_WIFI_EVENT_CONNECTION_ESTABLISHED:
        {
            event_str = "NGI_WIFI_EVENT_CONNECTION_ESTABLISHED";
            break;
        }
        case NGI_WIFI_EVENT_CONNECTION_DROPPED:
        {
            event_str = "NGI_WIFI_EVENT_CONNECTION_DROPPED";
            break;
        }
        case NGI_WIFI_EVENT_FAILED_NODEVICE:
        {
            event_str = "NGI_WIFI_EVENT_FAILED_NODEVICE";
            break;
        }
        case NGI_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL:
        {
            event_str = "NGI_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL";
            break;
        }
        case NGI_WIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED:
        {
            event_str = "NGI_WIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED";
            break;
        }
        case NGI_WIFI_EVENT_WPS_REGISTRATION_FAILED:
        {
            event_str = "NGI_WIFI_EVENT_WPS_REGISTRATION_FAILED";
            break;
        }
        case NGI_WIFI_EVENT_WPS_INVALID_PIN:
        {
            event_str = "NGI_WIFI_EVENT_WPS_INVALID_PIN";
            break;
        }
        case NGI_WIFI_EVENT_AP_STA_ASSOCIATED:
        {
            event_str = "NGI_WIFI_EVENT_AP_STA_ASSOCIATED";
            break;
        }
        case NGI_WIFI_EVENT_AP_STA_DISASSOCIATED:
        {
            event_str = "NGI_WIFI_EVENT_AP_STA_DISASSOCIATED";
            break;
        }
        case NGI_WIFI_EVENT_DEVICE_CONNECTED:
        {
            event_str = "NGI_WIFI_EVENT_DEVICE_CONNECTED";
            break;
        }
#ifndef NCM_NGI_HELPER_WIFI_V1
        case NGI_WIFI_EVENT_CONFIG_MODIFIED_BY_MANAGEMENT:
        {
            event_str = "NGI_WIFI_EVENT_CONFIG_MODIFIED_BY_MANAGEMENT";
            break;
        }
#endif
        default:
        {
            break;
        }
    }
    return event_str;
}
#endif /* !DIAG_RELEASE */


static void ncm_server_ngi_event_wanip_cb(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status = NGI_STATUS_OK;
    NGIWANIPConnectionEvent l_event;
    ncm_server_interface_status *l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_event_wanip_cb");


    memset(&l_event, 0, sizeof(l_event));
    /* Get the event from the queue. */
    l_ngi_status = g_ngi_ctx.wanip.get_event(fd, &l_event);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - wanip.get_event error: %s.", ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    NCM_LOG_MILESTONE(("NCM NGI - Received event \"%s\" for device \"%s\".",
            ncm_ngi_event_wanip_itos(l_event.event),
            ncm_ngi_common_device_print_name(&l_event.device)));


    /* Search for the corresponding interface. */
    l_interface = ncm_ngi_get_interface_from_ngi_dev(&l_event.device);
    if (NULL == l_interface)
    {
        NCM_LOG_ERROR(("NCM NGI - Could not find interface for NGI device handle (%d).",
                l_event.device.handle));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }


    NCM_LOG_INFO(("NCM NGI - Received event \"%s\" for interface \"%s\".",
            ncm_ngi_event_wanip_itos(l_event.event),
            l_interface->Name));


    /* Generate a NCM event corresponding to this NGI event. */
    switch(l_event.event)
    {
        case NGI_WANIPCONNECTION_EVENT_CONNECTED:
        {
            /* A new IP configuration is available in this interface. */
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP);
            break;
        }
        case NGI_WANIPCONNECTION_EVENT_DISCONNECTED: /* CQ1661116: NGI just notifies DISCONNECTED without DISCONNECTING before. */
        {
            /* The IP config is no more available. NCM event must be sent only once! */
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_IP_CONFIG_DOWN);
            break;
        }
        case NGI_WANIPCONNECTION_EVENT_NEW_EXTERNAL_IP_ADDR:
        {
            /* A new IP configuration is available in this interface. */
            (void)ncm_server_portmapping_mng_handle_wanip_up_event(l_interface->Name);
            break;
        }
        case NGI_WANIPCONNECTION_EVENT_DISCONNECTING:
        case NGI_WANIPCONNECTION_EVENT_CONNECTING:
        case NGI_WANIPCONNECTION_EVENT_UNCONFIGURED:
        {
            /* Such event are currently not handled. */
            break;
        }
        default:
        {
            /* Wrong event received. */
            NCM_LOG_ERROR(("NCM NGI - Received wrong event %#x for NGI device handle (%d).",
                    l_event.event,
                    l_event.device.handle));
            break;
        }
    }


Error:
    NCM_LOG_FN_EXIT(l_status);
}

static void ncm_server_ngi_event_wifi_cb(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS l_ngi_status;
    NGIWifiEvent l_event;
    ncm_server_interface_status *l_interface;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_event_wifi_cb");


    /* Get the event from the queue. */
    l_ngi_status = g_ngi_ctx.wifi.get_event(fd, &l_event);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - wifi.get_event error: %s.", ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    NCM_LOG_MILESTONE(("NCM NGI - Received event \"%s\" for device \"%s\".",
            ncm_ngi_event_wifi_itos(l_event.event),
            ncm_ngi_common_device_print_name(&l_event.device)));


    /* Search for the corresponding interface. */
    l_interface = ncm_ngi_get_interface_from_ngi_dev(&l_event.device);
    if (NULL == l_interface)
    {
        NCM_LOG_ERROR(("NCM NGI - Could not find interface for NGI device handle (%d).",
                l_event.device.handle));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }


    NCM_LOG_INFO(("NCM NGI - Received event \"%s\" for interface \"%s\".",
            ncm_ngi_event_wifi_itos(l_event.event),
            l_interface->Name));

    /* Generate a NCM event corresponding to this NGI event. */
    switch(l_event.event)
    {
        case NGI_WIFI_EVENT_SCAN_COMPLETED:
        {
#ifndef NCM_WIFI_NO_SCAN_CACHE
            ncm_server_ngi_wifi_interface_scan_completed_cb(l_interface);
#endif
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_SCAN_COMPLETED);
            break;
        }
        case NGI_WIFI_EVENT_CONNECTION_ESTABLISHED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_ESTABLISHED);
            break;
        }
        case NGI_WIFI_EVENT_CONNECTION_DROPPED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_DROPPED);
            break;
        }
        case NGI_WIFI_EVENT_FAILED_NODEVICE:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_FAILED_NODEVICE);
            break;
        }
        case NGI_WIFI_EVENT_WPS_REGISTRATION_SUCCESSFUL:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_SUCCESSFUL);
            break;
        }
        case NGI_WIFI_EVENT_WPS_MULTIPLE_PBC_SESSIONS_DETECTED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED);
            break;
        }
        case NGI_WIFI_EVENT_WPS_REGISTRATION_FAILED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_FAILED);
            break;
        }
        case NGI_WIFI_EVENT_WPS_INVALID_PIN:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_WPS_INVALID_PIN);
            break;
        }
        case NGI_WIFI_EVENT_AP_STA_ASSOCIATED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_ASSOCIATED);
            break;
        }
        case NGI_WIFI_EVENT_AP_STA_DISASSOCIATED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_DISASSOCIATED);
            break;
        }
        case NGI_WIFI_EVENT_DEVICE_CONNECTED:
        {
            ncm_server_main_interface_generate_event(l_interface, NCM_SESSION_EVENT_TYPE_WIFI_DEVICE_CONNECTED);
            break;
        }
#ifndef NCM_NGI_HELPER_WIFI_V1
        /* Unhandled event. */
        case NGI_WIFI_EVENT_CONFIG_MODIFIED_BY_MANAGEMENT:
        {
            break;
        }
#endif
        default:
        {
            /* Wrong event received. */
            NCM_LOG_ERROR(("NCM NGI - Received wrong event %#x for NGI device handle (%d).",
                    l_event.event,
                    l_event.device.handle));
            break;
        }
    }


Error:
    NCM_LOG_FN_EXIT(l_status);
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_ngi_event_init_wanip_listener(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int l_event_queue_fd = -1;

    NCM_LOG_FN_ENTRY(("ncm_ngi_event_init_wanip_listener"));


    if (-1 != g_ngi_ctx.wanip_event_fd) {
        NCM_LOG_ERROR(("NCM NGI - An event queue is already opened for WAN IP."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = ncm_server_ngi_wanip_init_event_queue(&l_event_queue_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Failed to init WAN IP event queue: %#lx.", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("NCM NGI - Opened WAN IP event queue: fd %d.", l_event_queue_fd));

    /* Save the queue fd. */
    g_ngi_ctx.wanip_event_fd = l_event_queue_fd;


    /* Add a listener on this fd. */
    l_status = ncm_server_main_scheduler_add_fd_to_monitor( g_ngi_ctx.wanip_event_fd,
                                                            ncm_server_ngi_event_wanip_cb,
                                                            &g_ngi_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Failed to register callback: %#lx."
                "Closing the event queue %d.",
                l_status, l_event_queue_fd));

        /* Close the queue */
        (void)ncm_ngi_event_term_wanip_listener();

        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_ngi_event_init_wifi_listener(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int l_event_queue_fd = -1;

    NCM_LOG_FN_ENTRY(("ncm_ngi_event_init_wifi_listener"));


    if (-1 != g_ngi_ctx.wifi_event_fd) {
        NCM_LOG_ERROR(("NCM NGI - An event queue is already opened for WIFI."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = ncm_server_ngi_wifi_init_event_queue(&l_event_queue_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Failed to init WIFI event queue: %#lx.", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("NCM NGI - Opened WIFI event queue: fd %d.", l_event_queue_fd));

    /* Save the queue fd. */
    g_ngi_ctx.wifi_event_fd = l_event_queue_fd;


    /* Add a listener on this fd. */
    l_status = ncm_server_main_scheduler_add_fd_to_monitor( g_ngi_ctx.wifi_event_fd,
                                                            ncm_server_ngi_event_wifi_cb,
                                                            &g_ngi_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Failed to register callback: %#lx."
                "Closing the event queue %d.",
                l_status, l_event_queue_fd));

        /* Close the queue */
        (void)ncm_ngi_event_term_wifi_listener();

        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_ngi_event_term_wanip_listener(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_ngi_event_term_wanip_listener"));


    if (-1 == g_ngi_ctx.wanip_event_fd){
        NCM_LOG_WARN(("NCM NGI - No event queue opened for WAN IP."));
        goto Error;
    }

    /* Remove the queue from the scheduler. */
    l_status = ncm_server_main_scheduler_del_fd_to_monitor(g_ngi_ctx.wanip_event_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("NCM NGI - Failed to unregister WAN IP event listener: %#lx.", l_status));
    }

    /* Close the event queue. */
    l_status = ncm_server_ngi_wanip_term_event_queue(g_ngi_ctx.wanip_event_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Failed to term WAN IP event queue %d: %#lx.",
                g_ngi_ctx.wanip_event_fd, l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("NCM NGI - Closed the WAN IP event queue %d: %#lx.",
            g_ngi_ctx.wanip_event_fd, l_status));

    /* Erase the saved queue. */
    g_ngi_ctx.wanip_event_fd = -1;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_ngi_event_term_wifi_listener(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_ngi_event_term_wifi_listener"));


    if (-1 == g_ngi_ctx.wifi_event_fd){
        NCM_LOG_WARN(("NCM NGI - No event queue opened for WIFI."));
        goto Error;
    }

    /* Remove the queue from the scheduler. */
    l_status = ncm_server_main_scheduler_del_fd_to_monitor(g_ngi_ctx.wifi_event_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("NCM NGI - Failed to unregister WIFI event listener: %#lx.", l_status));
    }

    /* Close the event queue. */
    l_status = ncm_server_ngi_wifi_term_event_queue(g_ngi_ctx.wifi_event_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM NGI - Failed to term WIFI event queue %d: %#lx.",
                g_ngi_ctx.wifi_event_fd, l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("NCM NGI - Closed the WIFI event queue %d: %#lx.",
            g_ngi_ctx.wifi_event_fd, l_status));

    /* Erase the saved queue. */
    g_ngi_ctx.wifi_event_fd = -1;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


