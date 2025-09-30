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



/***************************************************************************
 *          Includes
 ***************************************************************************/

#include <string.h>
#include <errno.h>

#include <nds/xnet.h>

#include <ncm_common.h>

#include <ncm_server_main.h>
#include <ncm_server_route.h>

#include <ncm_server_xnet_main.h>
#include <ncm_server_xnet_ip.h>
#include <ncm_server_xnet_route.h>
#include <ncm_server_xnet_dns.h>



/***************************************************************************
 *          Global variables
 ***************************************************************************/

/*! @brief  Mutex to protect the xnet helper. */
SYSTEMUTIL_THR_Mutex_t   g_xnet_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
#define NCM_XNET_MUTEX_STR   "g_xnet_mutex"


/***************************************************************************
 *          Static variables definitions
 ***************************************************************************/

typedef struct {
    uint32_t                features;
    int                     event_queue_fd;
    SYSTEMUTIL_CTX_Context  ctx;
} ncm_xnet_context;

static ncm_xnet_context s_xnet_ctx = {0U, -1, 0U};



/***************************************************************************
 *          Static functions
 ***************************************************************************/


#ifndef DIAG_RELEASE
/*! @brief  This function convert a network helper event into a readable string.
 * The returned buffer is static and must be used immediately, and not freed.
 */
static char *ncm_server_xnet_main_event_itos(uint32_t event)
{
    static char l_event_default_str[64];  /* Keep 10+1 char for Hexa value. */
    char *l_event_str = NULL;

    switch (event)
    {
        case XNET_EVENT_ROUTE_ADDED:
            l_event_str = "XNET_EVENT_ROUTE_ADDED";
            break;
        case XNET_EVENT_ROUTE_DELETED:
            l_event_str = "XNET_EVENT_ROUTE_DELETED";
            break;
        case XNET_EVENT_IPADDRESS_ADDED:
            l_event_str = "XNET_EVENT_IPADDRESS_ADDED";
            break;
        case XNET_EVENT_IPADDRESS_DELETED:
            l_event_str = "XNET_EVENT_IPADDRESS_DELETED";
            break;
        case XNET_EVENT_IPADDRESS_PARAMS_MODIFIED:
            l_event_str = "XNET_EVENT_IPADDRESS_PARAMS_MODIFIED";
            break;
        case XNET_EVENT_MTU_MODIFIED:
            l_event_str = "XNET_EVENT_MTU_MODIFIED";
            break;
        case XNET_EVENT_DNS_UPDATED:
            l_event_str = "XNET_EVENT_DNS_UPDATED";
            break;
        case  XNET_EVENT_AUTOCONF_DNS_RECEIVED:
            l_event_str = "XNET_EVENT_AUTOCONF_DNS_RECEIVED";
            break;
        case   XNET_EVENT_AUTOCONF_DNS_RECEIVED_EX:
            l_event_str = "XNET_EVENT_AUTOCONF_DNS_RECEIVED_EX";
            break;
        default:
            snprintf(l_event_default_str, sizeof(l_event_default_str), "<Unknown event %#x>", event);
            l_event_str = l_event_default_str;
            break;
    }
    return l_event_str;
}
#endif /* ! DIAG_RELEASE */


/***************************************************************************
 *          Static functions - IP
 ***************************************************************************/





/***************************************************************************
 *          Static functions
 ***************************************************************************/


/*! @brief  Callback for the network helper events. */
static void ncm_server_xnet_main_event_cb(
        ncm_scheduler_handle_t *sched_hdl,
        void *user_ctx,
        int fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;
    SYSTEMUTIL_CTX_Context l_ctx = (SYSTEMUTIL_CTX_Context)user_ctx;
    XNetEvent l_event;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_main_event_cb");

    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    /* Get the received event. */
    l_ret = xnet_get_event(fd, &l_event);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Unable to get NETWORK_HELPER event: %#x.", l_status));
    }
    
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_INFO(("Received network helper event \"%s\".",
            ncm_server_xnet_main_event_itos(l_event.event)));

    switch (l_event.event)
    {
        case XNET_EVENT_IPADDRESS_ADDED:
        {
            l_status = ncm_server_xnet_ip_address_added_cb(
                    &l_event.eventInfo.ipEvent,
                    l_ctx);
            break;
        }
        case XNET_EVENT_IPADDRESS_DELETED:
        {
            l_status = ncm_server_xnet_ip_address_deleted_cb(
                    &l_event.eventInfo.ipEvent);
            break;
        }
        case XNET_EVENT_IPADDRESS_PARAMS_MODIFIED:
        {
            l_status = ncm_server_xnet_ip_address_params_modified_cb(
                    &l_event.eventInfo.ipEvent);
            break;
        }
        case XNET_EVENT_ROUTE_ADDED:
        {
            l_status = ncm_server_xnet_route_added_cb(
                    &l_event.eventInfo.routeEvent,
                    l_ctx);
            break;
        }
        case XNET_EVENT_ROUTE_DELETED:
        {
            l_status = ncm_server_xnet_route_deleted_cb(
                    &l_event.eventInfo.routeEvent);
            break;
        }
        case XNET_EVENT_DNS_UPDATED:
        {
            l_status = ncm_server_xnet_dns_updated_cb(
                    &l_event.eventInfo.dnsEvent);
            break;
        }
        case XNET_EVENT_AUTOCONF_DNS_RECEIVED:
        {
            l_status = ncm_server_xnet_autoconf_dns_received_cb(
                    &l_event.eventInfo.dnsEvent);
            break;
        }
        case XNET_EVENT_AUTOCONF_DNS_RECEIVED_EX:
        {
            l_status = ncm_server_xnet_autoconf_dns_received_ex_cb(
                    &l_event.eventInfo.dnsEventEx);
            break;
         }
        case XNET_EVENT_MTU_MODIFIED:
        {
            NCM_LOG_INFO(("MTU modified: not handled."));
            break;
        }
        default:
        {
            NCM_LOG_ERROR(("Unknown event(%i:\"%s\"): not handled.", l_event.event, ncm_server_xnet_main_event_itos(l_event.event)));
            break;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
}


/* TODO: should be made common with other helper listeners. */
/*! @brief  Init network helper events queue and install the listener. */
static SYSTEM_STATUS ncm_server_xnet_main_event_init(
        int * event_queue_fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;
    int l_event_queue_fd = -1;
    uint32_t l_eventMask;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_main_event_init");

    l_event_queue_fd = xnet_open_event_queue(10U);
    if (l_event_queue_fd < 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Error opening the network helper event queue: %#x", l_status));
        goto Error;
    }

    /* Subscribe to all the events. */
    l_eventMask = (XNET_EVENT_ROUTE_ADDED
                    | XNET_EVENT_ROUTE_DELETED
                    | XNET_EVENT_IPADDRESS_ADDED
                    | XNET_EVENT_IPADDRESS_DELETED
                    | XNET_EVENT_IPADDRESS_PARAMS_MODIFIED
                    | XNET_EVENT_MTU_MODIFIED
                    | XNET_EVENT_AUTOCONF_DNS_RECEIVED_EX);

    l_ret = xnet_subscribe_events(l_event_queue_fd, l_eventMask);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to subscribe to event mask %#x on event queue %d: %#x.",
                l_eventMask,
                l_event_queue_fd,
                l_status));
        goto Error;
    }

    /* Add a listener on this fd. */
    l_status = ncm_server_main_scheduler_add_fd_to_monitor(
            l_event_queue_fd,
            ncm_server_xnet_main_event_cb,
            (void*)s_xnet_ctx.ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to register network helper event callback for queue %d: %#lx.",
                l_event_queue_fd, l_status));
        goto Error;
    }

Error:
    /* Close the event queue if needed. */
    if (!SYSTEM_STATUS_IS_OK(l_status)
        && (l_event_queue_fd != -1))
    {
        NCM_LOG_ERROR(("Closing event queue %d.", l_event_queue_fd));
        xnet_close_event_queue(l_event_queue_fd);
    }

    /* Return the event queue. */
    *event_queue_fd = l_event_queue_fd;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* TODO: should be made common with other helper listeners. */
/*! @brief  Close network helper events queue and remove the listener. */
static SYSTEM_STATUS ncm_server_xnet_main_event_uninit(
        int * event_queue_fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int l_event_queue_fd = *event_queue_fd;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_main_event_uninit");

    /* Remove the event queue listener. */
    if (-1 != l_event_queue_fd)
    {
        l_status = ncm_server_main_scheduler_del_fd_to_monitor(
                l_event_queue_fd);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to remove network helper listener for event queue %d: %#x.",
                    l_event_queue_fd, l_status));
            goto Error;
        }

        NCM_LOG_INFO(("Closing event queue %d.", l_event_queue_fd));
        xnet_close_event_queue(l_event_queue_fd);

        *event_queue_fd = -1;
    }
Error:

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_common_convert_errno(int xerrno)
{
    SYSTEM_STATUS l_status;

    switch (xerrno)
    {
        case ENOTSUP:
            l_status = NCM_STATUS_NOT_SUPPORTED;
            break;
        case ENODEV:
        case ENOENT:    /* ENOENT error is returned by NH. */
            l_status = NCM_STATUS_NO_INTERFACE;
            break;
        case ENOMEM:
            l_status = NCM_STATUS_NO_MEMORY;
            break;
        case EOVERFLOW:
            l_status = NCM_STATUS_OVERFLOW;
            break;
        default:
            /* Should not happen. */
            l_status = NCM_STATUS_FAILURE;
            break;
    }
    return l_status;
}


bool ncm_server_xnet_is_v6_supported(void)
{
    return NCM_COMMON_BITFIELD_HAS_BIT_SET(s_xnet_ctx.features, XNET_FEATURE_IPV6_SUPPORT);
}


bool ncm_server_xnet_is_autoconf_supported(void)
{
    return (NCM_COMMON_BITFIELD_HAS_BIT_SET(s_xnet_ctx.features, XNET_FEATURE_IPV6_SUPPORT) &&
            NCM_COMMON_BITFIELD_HAS_BIT_SET(s_xnet_ctx.features, XNET_FEATURE_AUTOCONF_SUPPORT));
}



SYSTEM_STATUS ncm_server_xnet_main_init(
        uint32_t                priority,
        SYSTEMUTIL_CTX_Context  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_main_init");

    NCM_COMMON_MUTEX_INIT(&g_xnet_mutex, NCM_XNET_MUTEX_STR, ncm_server_main_get_context());
    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    s_xnet_ctx.ctx = ctx;

    /* keep locally the route status list. */
    g_route_list_status = ncm_server_main_get_route_status_list();

    l_ret = xnet_initialise_ex((const int)priority);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Initialization of NETWORK_HELPER failed: %#x.", l_status));
        goto Error;
    }


    xnet_get_features(&s_xnet_ctx.features);


    /* Create the events listener. */
    l_status = ncm_server_xnet_main_event_init(&s_xnet_ctx.event_queue_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create network helper events listener: %#x.",
                l_status));
        goto Error;
    }

Error:
    /* Close the event queue if needed. */
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        SYSTEM_STATUS l_st = NCM_STATUS_OK;
        NCM_LOG_ERROR(("Closing event queue %d.", s_xnet_ctx.event_queue_fd));
        l_st = ncm_server_xnet_main_event_uninit(&s_xnet_ctx.event_queue_fd);
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            NCM_LOG_ERROR(("Failed to remove network helper listener for event queue %d: %#x.",
                    s_xnet_ctx.event_queue_fd, l_st));
        }
    }
    
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
        
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_main_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_main_term");


    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    /* Remove the event queue listener. */
    l_status = ncm_server_xnet_main_event_uninit(&s_xnet_ctx.event_queue_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to remove network helper listener for event queue %d: %#x.",
                s_xnet_ctx.event_queue_fd, l_status));
    }

    xnet_terminate();

    /* Free the route status list. */
    /*(void)ncm_server_route_free_list(&g_route_list_status);*/

    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    NCM_COMMON_MUTEX_DESTROY(&g_xnet_mutex, NCM_XNET_MUTEX_STR);
    
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
