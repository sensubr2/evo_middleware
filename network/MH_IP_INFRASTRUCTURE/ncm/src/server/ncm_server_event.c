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

#include <errno.h>
#include <string.h>
#include <ctype.h>
#include <sys/time.h>

#include <systemitc_api.h>

#include <systemutil_ctx.h>
#include <systemutil_dlist.h>

#include <ncm.h>

#include <ncm_server_diag.h>

#include <ncm_network_config.h>
#include <ncm_server_event.h>
#include <ncm_server_dhcp.h>
#include <ncm_server_ppp.h>
#include <ncm_server_ip.h>
#include <ncm_server_interface.h>
#include <ncm_server_address.h>
#include <ncm_server_portmapping_mng.h>
#ifdef WP1564_1
#include <ncm_server_wanip_inboundsession_mng.h>
#endif
#ifdef MOCA_SUPPORTED
#include <ncm_server_moca.h>
#endif
#include <ncm_server_util.h>
#include <ncm_itc.h>




/***************************************************************************
 *          Structures
 ***************************************************************************/

typedef struct {
    uint32_t                session_id;
    IPC_ConnectionHandle    ipc_handle;
    NCM_SESSION_Event_t	    event;
    ncm_server_event_cb_t   callback;
    void                  * user_ctx;
} ncm_server_event_t;

typedef struct {
    const ncm_ipc_t                   * ipc_handle;
    NCM_SESSION_Event_t	                event;
    const ncm_server_event_subscriber * event_subscriber;
} ncm_server_event_ctx_t;


/***************************************************************************
 *          Static variables
 ***************************************************************************/

/*! @brief uptime start time date tab */
static uint32_t s_ncm_start_time_tab[NCM_SESSION_UPTIME_LASTVALUE];

/*! @brief  IPC handler that will be used for event communication. */
static const ncm_ipc_t * s_ncm_event_ipc_hld;

/* Head of the list which contains ncm_server_event_t node */
static SYSTEMUTIL_DLIST_List_t  s_event_list;


/* MEMMAN allocator for the ncm_server_event_t node */
static ncm_server_allocator_t s_ncm_server_event_allocator;



/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_PRINT_GLOBAL_STATUS( name, stateFlags )                             \
            NCM_LOG_INFO(("%s Link(%#1.1x)|DNS(%#1.1x)|RT(%#2.2x)|IP(%#2.2x)",  \
                    name,                                                       \
                    ((stateFlags & NCM_SERVER_LINK_LAYER_UP) >>20),            \
                    (stateFlags & NCM_SERVER_DNS_MASK),                         \
                    ((stateFlags & (NCM_SERVER_DEFAULT_ROUTE_MASK | NCM_SERVER_DEFAULT_ROUTE_MASK_V6)) >>4),    \
                    ((stateFlags & (NCM_SERVER_IP_ADDRESS_MASK | NCM_SERVER_IP_ADDRESS_MASK_V6)) >>12)))




/***************************************************************************
 *          Static functions declarations
 ***************************************************************************/

static int32_t ncm_server_event_match_client(
        const void *data_left,
        const void *data_right);

static int32_t ncm_server_event_match_event_type(
        const void *data_left,
        const void *data_right);

static int32_t ncm_server_event_match_whole_event(
        const void *data_left,
        const void *data_right);

static SYSTEM_STATUS ncm_server_event_add_to_list(
        void *element_data,
        SYSTEMUTIL_DLIST_List_t list,
        SYSTEMUTIL_CTX_Context ctx);

static SYSTEM_STATUS ncm_server_event_del_from_list(
        SYSTEMUTIL_DLIST_ListNode_t node,
        SYSTEMUTIL_DLIST_List_t     list);

static SYSTEM_STATUS ncm_server_event_unsubscribe(
        SYSTEMUTIL_DLIST_ListNode_t   event_node);

static SYSTEM_STATUS ncm_server_event_send_notification_to_subscriber(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event);

static SYSTEM_STATUS ncm_server_event_notify_interface_foreach_func(
        SYSTEMUTIL_DLIST_List_t   * list,
        void                      * data,
        void                      * context,
        bool                      * break_now);


/***************************************************************************
 *          Private functions - Event subscription content checking
 ***************************************************************************/

typedef SYSTEM_STATUS (*ncm_server_event_check_subscription_content)(
        const NCM_SESSION_Event_t * event,
        SYSTEMUTIL_DLIST_List_t     interface_status_list);

typedef SYSTEM_STATUS (*ncm_server_event_notify_if_true)(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list);


/*! @brief  Structure type containing event information. */
typedef struct
{
    NCM_SESSION_EventType_t         event_type;             /*<! @brief  Event type. */
    ncm_server_event_check_subscription_content     check_subscription_content; /*<! @brief  Function to check the content of the subscribed event. */
    ncm_server_event_notify_if_true notify_if_true;         /*<! @brief  Send a notification if the event is true. */
} ncm_server_event_info_t;


/*! @brief  Check event with no content at subscription. */
static SYSTEM_STATUS ncm_server_event_check_subscription_content_none(
        const NCM_SESSION_Event_t * event,
        SYSTEMUTIL_DLIST_List_t     interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_check_subscription_content_none"));

    /* Nothing to check. */

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Check event with PM handle content at subscription. */
static SYSTEM_STATUS ncm_server_event_check_subscription_content_pm_handle(
        const NCM_SESSION_Event_t * event,
        SYSTEMUTIL_DLIST_List_t     interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_check_subscription_content_pm_handle"));

    /* CQ1561228: check this is not a subscription for "all" port mapping handle. */
    if (NCM_PORTMAPPING_INVALID_HANDLE == event->ncm_event_u.portMappingHandle)
    {
        NCM_LOG_ERROR(("Port mapping handle is not specified."));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/*! @brief  Check event with an optional interface name content at subscription. */
static SYSTEM_STATUS ncm_server_event_check_subscription_content_ifname_optional(
        const NCM_SESSION_Event_t * event,
        SYSTEMUTIL_DLIST_List_t     interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_len = 0U;

    NCM_LOG_FN_ENTRY(("ncm_server_event_check_subscription_content_ifname_optional"));

    /* Check the interface name validity when present. */
    l_len = strlen(event->ncm_event_u.interface);
    if ((l_len > (uint32_t)IF_NAMESIZE))
    {
        NCM_LOG_ERROR(("Bad interface name."));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    for ( /* Do nothing */; l_len != 0U; l_len--)
    {
        if (!isprint((int)(event->ncm_event_u.interface[l_len-(uint32_t)1])))
        {
            NCM_LOG_ERROR(("Bad interface name."));
            l_status = NCM_STATUS_NO_INTERFACE;
            break;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Check event with an interface name content at subscription. */
static SYSTEM_STATUS ncm_server_event_check_subscription_content_ifname(
        const NCM_SESSION_Event_t * event,
        SYSTEMUTIL_DLIST_List_t     interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_check_subscription_content_ifname"));

    /* Check the interface name validity when present. */
    if (0U == strlen(event->ncm_event_u.interface))
    {
        NCM_LOG_ERROR(("Bad null interface name."));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    l_status = ncm_server_event_check_subscription_content_ifname_optional(
            event,
            interface_status_list);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Check event with an existing interface name content at subscription. */
static SYSTEM_STATUS ncm_server_event_check_subscription_content_ifname_exists(
        const NCM_SESSION_Event_t * event,
        SYSTEMUTIL_DLIST_List_t     interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status *l_interface = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_event_check_subscription_content_ifname_exists"));

    /* Check the interface name is valid. */
    l_status = ncm_server_event_check_subscription_content_ifname(
            event,
            interface_status_list);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    /* Check the interface exists. */
    l_interface = ncm_server_interface_status_list_search_by_name(
            interface_status_list,
            event->ncm_event_u.interface);
    if (NULL == l_interface)
    {
        NCM_LOG_ERROR(("Can't find the interface status \"%s\".",
                event->ncm_event_u.interface));
        l_status = NCM_STATUS_NO_INTERFACE;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Check event with config content at subscription. */
static SYSTEM_STATUS ncm_server_event_check_subscription_content_config(
        const NCM_SESSION_Event_t * event,
        SYSTEMUTIL_DLIST_List_t     interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_check_subscription_content_config"));

    if ((event->ncm_event_u.config <= NCM_CONFIG_UNDEF) ||
        (event->ncm_event_u.config >= NCM_CONFIG_LASTVALUE))
    {
        NCM_LOG_ERROR(("Bad config name %#x.", event->ncm_event_u.config));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - Event notification if true after subscription
 ***************************************************************************/

/*! @brief  Notification if event is true is not applicable. */
static SYSTEM_STATUS ncm_server_event_notify_if_true_not_applicable(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_true_not_applicable"));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Notification of event if cable is (un)plugged on the interface. */
static SYSTEM_STATUS ncm_server_event_notify_if_cable_plugged_unplugged(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_carrier = false;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_cable_plugged_unplugged"));

    l_status = ncm_server_interface_get_carrier(
            interface_status_list,
            event->ncm_event_u.interface,
            &l_carrier);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get carrier state of interface \"%s\": %#x.",
                event->ncm_event_u.interface,
                l_status));
    }

    if ((l_carrier && (NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED == event->events)) ||
        (!l_carrier && (NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED == event->events)))
    {
        l_status = ncm_server_event_send_notification_to_subscriber(
                    ipc_hld,
                    event_subscriber,
                    event);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send notification: %#x.",
                    l_status));
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Notification of event if IPv4/IPv6 Global Net is (un)set. */
static SYSTEM_STATUS ncm_server_event_notify_if_global_net_v4_v6_set_unset(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_is_global_set = false, l_is_global_v6_set = false;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_global_net_v4_v6_set_unset"));


    l_status = ncm_server_event_global_get_event_status(
                    &l_is_global_set,
                    &l_is_global_v6_set);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve the global status: %#x", l_status));

        /* Nothing to send. Exit with success anyway. */
        l_status = NCM_STATUS_OK;
        goto Error;
    }

    /* IPv4 family case. */
    if (((l_is_global_set) && (event->events == NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET)) ||
        ((!l_is_global_set) && (event->events == NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET)))

    {
        NCM_SESSION_Event_t l_event;
        memcpy(&l_event, event, sizeof(l_event));

        if (event->events == NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET)
        {
            l_status = ncm_server_main_get_default_lan_interface(l_event.ncm_event_u.interface);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to get the default LAN interface: %#x.", l_status));

                /* Continue anyway to send the event without setting the ifName. */
                l_status = NCM_STATUS_OK;
            }
        }

        l_status = ncm_server_event_send_notification_to_subscriber(
                ipc_hld,
                event_subscriber,
                &l_event);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send notification: %#x.", l_status));
        }
    }

    /* IPv6 family case. */
    if (((l_is_global_v6_set) && (event->events == NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_SET)) ||
        ((!l_is_global_v6_set) && (event->events == NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_UNSET)))
    {
        NCM_SESSION_Event_t l_event;
        memcpy(&l_event, event, sizeof(l_event));

        l_status = ncm_server_event_send_notification_to_subscriber(
                ipc_hld,
                event_subscriber,
                &l_event);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send notification: %#x.", l_status));
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Notification of event if IPv4 Link Local is (un)set on the interface. */
static SYSTEM_STATUS ncm_server_event_notify_if_link_local_net_set_unset(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
#if 0
    bool l_carrier = false;
    uint32_t l_count = 0U;
    bool l_is_local_net_set = false;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_link_local_net_set_unset"));

    l_status = ncm_server_interface_get_carrier(
            interface_status_list,
            event->ncm_event_u.interface,
            &l_carrier);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get carrier state of interface \"%s\": %#x.",
                event->ncm_event_u.interface,
                l_status));
        goto Error;
    }

    if (l_carrier == true)
    {
        l_status = ncm_server_ip_get_nb_addresses(
                interface_status_list,
                event->ncm_event_u.interface,
                &l_count,
                NCM_FILTER_IPV4_ENTRIES);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to count the number of IPv4 addresses on interface \"%s\": %#x.",
                    event->ncm_event_u.interface,
                    l_status));

            /* Consider as LINK_LOCAL_NET_UNSET, and continue with success. */
            l_is_local_net_set = false;
            l_status = NCM_STATUS_OK;
        }
        else
        {
            l_is_local_net_set = (l_count != 0U);
        }
    }

    if ((l_is_local_net_set && (NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET == event->events)) ||
        (!l_is_local_net_set && (NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET == event->events)))
    {
        l_status = ncm_server_event_send_notification_to_subscriber(
                    ipc_hld,
                    event_subscriber,
                    event);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send notification: %#x.",
                    l_status));
        }
    }
#else
    bool l_isLLNS = false;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_link_local_net_set_unset"));


    /* Get the Link Local status from the interface.
     * If set, notify the subscriber.
     */
    l_status = ncm_server_interface_is_link_local_net_set(
            interface_status_list,
            event->ncm_event_u.interface,
            &l_isLLNS);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the Link Local status of interface \"%s\": %#x.",
                event->ncm_event_u.interface,
                l_status));

        /* Consider as LINK_LOCAL_NET_UNSET, and continue with success. */
        l_isLLNS = false;
        l_status = NCM_STATUS_OK;
    }

    if ((l_isLLNS && (NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET == event->events)) ||
        (!l_isLLNS && (NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET == event->events)))
    {
        l_status = ncm_server_event_send_notification_to_subscriber(
                    ipc_hld,
                    event_subscriber,
                    event);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send notification: %#x.",
                    l_status));
        }
    }
#endif

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Notification of event if IPv6 Link Local is (un)set on the interface. */
static SYSTEM_STATUS ncm_server_event_notify_if_link_local_net_v6_set_unset(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_link_local_net_v6_set_unset"));

    NCM_LOG_INFO(("Not implemented."));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Notification of event if IP config is UP or DOWN on the interface. */
static SYSTEM_STATUS ncm_server_event_notify_if_ip_up_down(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_ifNumAddresses = 0U;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_ip_up_down"));

    l_status = ncm_server_ip_get_nb_addresses(
            NULL,
            interface_status_list,
            event->ncm_event_u.interface,
            &l_ifNumAddresses,
            0U);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to count the number of IPv4/IPv6 addresses on interface \"%s\": %#x."
                " Consider as IP_CONFIG_DOWN.",
                event->ncm_event_u.interface,
                l_status));

        /* Consider as IP_CONFIG_DOWN, and continue with success. */
        l_ifNumAddresses = 0U;
        l_status = NCM_STATUS_OK;
    }

    if (((0U == l_ifNumAddresses) && (NCM_SESSION_EVENT_TYPE_IP_CONFIG_DOWN == event->events)) ||
        ((0U != l_ifNumAddresses) && (NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP == event->events)))
    {
        l_status = ncm_server_event_send_notification_to_subscriber(
                    ipc_hld,
                    event_subscriber,
                    event);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send notification: %#x.",
                    l_status));
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Notification of event if interface has been removed. */
static SYSTEM_STATUS ncm_server_event_notify_if_interface_removed(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_interface_removed"));

    /*
     * Just notify if the given interface doesn't exist.
     * If no given interface, do nothing.
     */
    if (0 != strlen(event->ncm_event_u.interface))
    {
        l_interface = ncm_server_interface_status_list_search_by_name(
                interface_status_list,
                event->ncm_event_u.interface);
        if (NULL == l_interface)
        {
            l_status = ncm_server_event_send_notification_to_subscriber(
                        ipc_hld,
                        event_subscriber,
                        event);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to send notification: %#x.",
                        l_status));
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Notification of event if interface is present. */
static SYSTEM_STATUS ncm_server_event_notify_if_interface_added(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_interface_added"));


    if (0 != strlen(event->ncm_event_u.interface))
    {
        /* Notify only about the given interface. */

        l_interface = ncm_server_interface_status_list_search_by_name(
                interface_status_list,
                event->ncm_event_u.interface);
        if (NULL != l_interface)
        {
            l_status = ncm_server_event_send_notification_to_subscriber(
                        ipc_hld,
                        event_subscriber,
                        event);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to send notification: %#x.",
                        l_status));
            }
        }
    }
    else
    {
        ncm_server_event_ctx_t l_ctx;

        /* Notify all existing interfaces. */

        memset(&l_ctx, 0, sizeof(l_ctx));
        l_ctx.ipc_handle = ipc_hld;
        l_ctx.event_subscriber = event_subscriber;
        memcpy(&(l_ctx.event), event, sizeof(l_ctx.event));

        /* Process the list using a "for" as we don't know what can happen
         * during the event callbacks.
         */
        l_status = ncm_server_util_list_foreach(
                &interface_status_list,
                ncm_server_event_notify_interface_foreach_func,
                &l_ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to notify each interface in the interface status list: %#x",
                    l_status));
            l_status = NCM_STATUS_FAILURE;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Notification of event if PPP interface status is in error. */
static SYSTEM_STATUS ncm_server_event_notify_if_ppp_error(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_ppp_conf_t *l_internal_ppp_conf;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_ppp_error"));

    ncm_server_ppp_mutex_lock();

    l_internal_ppp_conf = ncm_server_ppp_get_conf(false);

    if (l_internal_ppp_conf != NULL)
    {
        if (strncmp(event->ncm_event_u.interface,
                    l_internal_ppp_conf->interface,
                    sizeof(l_internal_ppp_conf->interface)) == 0)
        {
            if (!SYSTEM_STATUS_IS_OK(l_internal_ppp_conf->result))
            {
                NCM_SESSION_Event_t ll_event;

                /* Set the result. */
                memcpy(&ll_event, event, sizeof(ll_event));
                memset(&ll_event.ncm_event_u, 0, sizeof(ll_event.ncm_event_u));
                ll_event.ncm_event_u.result = l_internal_ppp_conf->result;

                l_status = ncm_server_event_send_notification_to_subscriber(
                                ipc_hld,
                                event_subscriber,
                                &ll_event);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to send notification: %#x.",
                            l_status));
                }
            }
        }
    }
    ncm_server_ppp_mutex_unlock();

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Notification of event if the requested config is available. */
static SYSTEM_STATUS ncm_server_event_notify_if_config_available(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_conf_available = false;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_config_available"));

    if (NULL != current_conf)
    {
        /* Check if the conf is available. If yes, notify client. */
        l_status = ncm_server_main_get_conf_availability(
                    current_conf,
                    event->ncm_event_u.config,
                    &l_conf_available);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to check whether the event NCM_CONFIG_AVAILABLE is true or not: %#x.",
                           l_status));
            goto Error;
        }

        if (l_conf_available)
        {
            l_status = ncm_server_event_send_notification_to_subscriber(
                    ipc_hld,
                    event_subscriber,
                    event);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to send notification: %#x.",
                            l_status));
            }
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Notification of event if the PM is already added. */
static SYSTEM_STATUS ncm_server_event_notify_if_pm_added(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_is_active = false;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_pm_added"));

    l_status = ncm_server_portmapping_mng_is_entry_added(
            event->ncm_event_u.portMappingHandle,
            &l_is_active);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve state of PM with handle %#x: %#x.",
                event->ncm_event_u.portMappingHandle, l_status));
        goto Error;
    }

    if (l_is_active)
    {
        l_status = ncm_server_event_send_notification_to_subscriber(
                ipc_hld,
                event_subscriber,
                event);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send notification: %#x.", l_status));
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#ifdef WP1564_1
/*! @brief  Notification of event if the Inbound Session is already added. */
static SYSTEM_STATUS ncm_server_event_notify_if_inboundsession_added(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_is_active = false;

    NCM_LOG_FN_ENTRY(("ncm_server_event_notify_if_inboundsession_added"));

    l_status = ncm_server_wanip_inboundsession_mng_is_active(
            event->ncm_event_u.inboundSessionHandle,
            &l_is_active);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve state of Inbound Session with handle %#x: %#x.",
                event->ncm_event_u.inboundSessionHandle, l_status));
        goto Error;
    }

    if (l_is_active)
    {
        l_status = ncm_server_event_send_notification_to_subscriber(
                ipc_hld,
                event_subscriber,
                event);
        if (!SYSTEM_STATUS_IS_OK(l_status)) {
            NCM_LOG_ERROR(("Failed to send notification: %#x.", l_status));
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


/*! @brief  Static array containing events information. */
static ncm_server_event_info_t s_ncm_server_event_info[] = {
        {NCM_SESSION_EVENT_TYPE_UNDEF,                          ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_NONE,                           ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED,         ncm_server_event_check_subscription_content_ifname_exists, ncm_server_event_notify_if_cable_plugged_unplugged},
        {NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED,       ncm_server_event_check_subscription_content_ifname_exists, ncm_server_event_notify_if_cable_plugged_unplugged},
        {NCM_SESSION_EVENT_TYPE_PPP_ERROR,                      ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_ppp_error},
        {NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET,             ncm_server_event_check_subscription_content_ifname_exists, ncm_server_event_notify_if_link_local_net_set_unset},
        {NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET,           ncm_server_event_check_subscription_content_ifname_exists, ncm_server_event_notify_if_link_local_net_set_unset},
        {NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET,                 ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_global_net_v4_v6_set_unset},
        {NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET,               ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_global_net_v4_v6_set_unset},
        {NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE,           ncm_server_event_check_subscription_content_config, ncm_server_event_notify_if_config_available},
        {NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED,             ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED,             ncm_server_event_check_subscription_content_pm_handle, ncm_server_event_notify_if_pm_added},
        {NCM_SESSION_EVENT_TYPE_PORT_MAPPING_DELETED,           ncm_server_event_check_subscription_content_pm_handle, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP,                   ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_ip_up_down},
        {NCM_SESSION_EVENT_TYPE_IP_CONFIG_DOWN,                 ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_ip_up_down},
        {NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED,              ncm_server_event_check_subscription_content_ifname_optional, ncm_server_event_notify_if_interface_removed},
        {NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED,                ncm_server_event_check_subscription_content_ifname_optional, ncm_server_event_notify_if_interface_added},
        {NCM_SESSION_EVENT_TYPE_WIFI_SCAN_COMPLETED,            ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_ESTABLISHED,    ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_DROPPED,        ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_WIFI_FAILED_NODEVICE,           ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_SUCCESSFUL,           ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED,    ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_FAILED,   ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_WIFI_WPS_INVALID_PIN,           ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_ASSOCIATED,         ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_DISASSOCIATED,      ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_WIFI_DEVICE_CONNECTED,          ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_DHCP_ALG_SEARCH,                ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_DHCP_ALG_STATUS,                ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_TIME_SYNC_SUCCESS,              ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_TIME_SYNC_FAILURE,              ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_MOCA_NODE_JOINED,               ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_MOCA_NODE_DROPPED,              ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_true_not_applicable},
        {NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_SET,          ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_link_local_net_v6_set_unset},
        {NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_UNSET,        ncm_server_event_check_subscription_content_ifname, ncm_server_event_notify_if_link_local_net_v6_set_unset},
        {NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_SET,              ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_global_net_v4_v6_set_unset},
        {NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_UNSET,            ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_global_net_v4_v6_set_unset},
        {NCM_SESSION_EVENT_TYPE_IP_DUPLICATE_ADDRESS_DETECTED,  ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_true_not_applicable}
#ifdef WP1564_1
        ,
        {NCM_SESSION_EVENT_TYPE_WANIP_INBOUND_SESSION_ADDED,    ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_inboundsession_added},
        {NCM_SESSION_EVENT_TYPE_WANIP_INBOUND_SESSION_DELETED,  ncm_server_event_check_subscription_content_none,   ncm_server_event_notify_if_true_not_applicable}
#endif
};


static void ncm_server_event_fill_event(
        ncm_server_event_t * event_ref,
        const NCM_SESSION_Event_t * event,
        const ncm_server_event_subscriber * event_subscriber)
{
    NCM_COMMON_ASSERT( event_ref != NULL );
    NCM_COMMON_ASSERT( event != NULL );
    NCM_COMMON_ASSERT( event_subscriber != NULL );

    event_ref->session_id = event_subscriber->session_id;
    event_ref->ipc_handle = event_subscriber->ipc_handle;
    event_ref->callback = event_subscriber->callback;
    event_ref->user_ctx = event_subscriber->user_ctx;
    memcpy(&(event_ref->event), event, sizeof(*event));
}


static int32_t ncm_server_event_match_client(
        const void *data_left,
        const void *data_right)
{
    int32_t l_result = -1;
    ncm_server_event_t *l_event_left = (ncm_server_event_t *)data_left;
    ncm_server_event_t *l_event_right = (ncm_server_event_t *)data_right;

    if ((l_event_left->session_id == l_event_right->session_id) &&
        (l_event_left->ipc_handle == l_event_right->ipc_handle) &&
        (l_event_left->callback   == l_event_right->callback)   &&
        (l_event_left->user_ctx   == l_event_right->user_ctx))
    {
        l_result = 0;
    }
    else
    {
        l_result = -1;
    }
    return l_result;
}


/* TODO: this function is identical to ncm_event_cmp(). */
static int32_t ncm_server_event_match_event_type(
        const void *data_left,
        const void *data_right)
{
    int32_t l_result = -1;
    NCM_SESSION_Event_t *l_event_left = (NCM_SESSION_Event_t *)data_left;
    NCM_SESSION_Event_t *l_event_right = (NCM_SESSION_Event_t *)data_right;

    DIAG_DECLARE_FUNCTION("ncm_server_event_match_event_type");


    if (l_event_left->events == l_event_right->events)
    {
        switch(NCM_SESSION_EVENT_GET_SUBSCR_CONTENT_TYPE(l_event_left->events))
        {
            case NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME:
            {
                l_result = strncmp(l_event_left->ncm_event_u.interface,
                                   l_event_right->ncm_event_u.interface,
                                   sizeof(NCM_IF_Name_t));
                break;
            }
            case CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME):
            {
                size_t l_left_size = 0U, l_right_size=0U;

                l_left_size = strlen(l_event_left->ncm_event_u.interface);
                l_right_size = strlen(l_event_right->ncm_event_u.interface);

                if ((0!=l_left_size)&&
                    (0!=l_right_size))
                {
                    if (l_left_size == l_right_size)
                    {
                        l_result = strncmp(l_event_left->ncm_event_u.interface,
                                       l_event_right->ncm_event_u.interface,
                                       sizeof(NCM_IF_Name_t));
                    }
                    else
                    {
                        /* The interfaces are different. */
                        l_result = -1;
                    }
                }
                else
                {
                    /* No interface means wildcard interface: interface always matches */
                    l_result = 0;
                }
                break;
            }
            case NCM_SESSION_EVENT_CONTENT_TYPE_CONFIG:
            {
                if (l_event_left->ncm_event_u.config == l_event_right->ncm_event_u.config)
                {
                    l_result = 0;
                }
                else
                {
                    l_result = -1;
                }
                break;
            }
            case NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE:
            {
                if (l_event_left->ncm_event_u.portMappingHandle == l_event_right->ncm_event_u.portMappingHandle)
                {
                    l_result = 0;
                }
                break;
            }
            case CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE):
            {
                if ((l_event_left->ncm_event_u.portMappingHandle != NCM_PORTMAPPING_INVALID_HANDLE)
                    && (l_event_right->ncm_event_u.portMappingHandle != NCM_PORTMAPPING_INVALID_HANDLE))
                {
                    l_result = (l_event_left->ncm_event_u.portMappingHandle == l_event_right->ncm_event_u.portMappingHandle) ? 0 : -1;
                }
                else
                {
                    l_result = 0;
                }
                break;
            }
#ifdef WP1564_1
            case NCM_SESSION_EVENT_CONTENT_TYPE_WANIP_ISHANDLE:
            {
                if (l_event_left->ncm_event_u.inboundSessionHandle == l_event_right->ncm_event_u.inboundSessionHandle)
                {
                    l_result = 0;
                }
                break;
            }
            case CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_WANIP_ISHANDLE):
            {
                if ((l_event_left->ncm_event_u.inboundSessionHandle != NCM_WANIP_INBOUND_SESSION_INVALID_HANDLE)
                    && (l_event_right->ncm_event_u.inboundSessionHandle != NCM_WANIP_INBOUND_SESSION_INVALID_HANDLE))
                {
                    l_result = (l_event_left->ncm_event_u.inboundSessionHandle == l_event_right->ncm_event_u.inboundSessionHandle) ? 0 : -1;
                }
                else
                {
                    l_result = 0;
                }
                break;
            }
#endif
            case NCM_SESSION_EVENT_CONTENT_TYPE_NONE:
            case NCM_SESSION_EVENT_CONTENT_TYPE_UNDEF:
            {
                l_result = 0;
                break;
            }
            default:
            {
                NCM_LOG_ERROR(("Invalid type of event info type: %#x.",
                            l_event_left->events));
                l_result = -1;
            }
        }
    }

    return l_result;
}


static int32_t ncm_server_event_match_whole_event (
        const void *data_left,
        const void *data_right)
{
    int32_t l_result = -1;
    ncm_server_event_t *l_event_left = (ncm_server_event_t *)data_left;
    ncm_server_event_t *l_event_right = (ncm_server_event_t *)data_right;

    l_result = ncm_server_event_match_client(data_left, data_right);
    if ( 0 == l_result )
    {
        l_result = ncm_server_event_match_event_type(
                (const void *)&(l_event_left->event),
                (const void *)&(l_event_right->event));
    }
    else
    {
        l_result = -1;
    }
    return l_result;
}


static SYSTEM_STATUS ncm_server_event_send_notification_to_subscriber(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_ipc_msg_t   l_resp_ipc;

    NCM_LOG_FN_ENTRY("ncm_server_event_send_notification_to_subscriber");


    memset(&l_resp_ipc, 0, sizeof(l_resp_ipc));
    l_resp_ipc.type = SEND_EVENT;
    memcpy(&l_resp_ipc.data.send_evt.evt,
            event,
            sizeof(l_resp_ipc.data.send_evt.evt));

    if ((event_subscriber->ipc_handle != 0U)
        && (event_subscriber->session_id != 0U))
    {
        NCM_LOG_INFO(("Sending event \"%s\" to external subscriber ipc %#x sess %#x.",
                ncm_common_event_to_string(event),
                event_subscriber->ipc_handle,
                event_subscriber->session_id));

        l_status = ncm_ipc_send(
                            ipc_hld,
                            event_subscriber->ipc_handle,
                            event_subscriber->session_id,
                            &l_resp_ipc);
        if ( !SYSTEM_STATUS_IS_OK(l_status) )
        {
            NCM_LOG_ERROR(("Failed to send IPC event \"%s\": %#x.",
                    event, l_status));
            l_status = NCM_STATUS_FAILURE;
        }
    }
    else if (NULL != event_subscriber->callback)
    {
        NCM_LOG_INFO(("Sending event \"%s\" to internal subscriber cb %#x ctx %#x.",
                ncm_common_event_to_string(event),
                event_subscriber->callback,
                event_subscriber->user_ctx));

        /* This is a server-side subscription: call the callback. */
        event_subscriber->callback(event, event_subscriber->user_ctx);
    }
    else
    {
        NCM_LOG_ERROR(("Wrong subscriber: ipc %u sess %u cb %#x ctx %#x",
                event_subscriber->ipc_handle, event_subscriber->session_id,
                event_subscriber->callback, event_subscriber->user_ctx));
        l_status = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_event_notify_interface_foreach_func(
        SYSTEMUTIL_DLIST_List_t   * list,
        void                      * data,
        void                      * context,
        bool                      * break_now)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_event_ctx_t *l_ctx = (ncm_server_event_ctx_t *)context;
    ncm_server_interface_status * l_interface_status = data;

    NCM_LOG_FN_ENTRY("ncm_server_event_notify_interface_foreach_func");

    if (NULL != l_interface_status)
    {
        if (NCM_SERVER_INTERFACE_STATUS_IS_IGNORED(l_interface_status) ||
            NCM_SERVER_INTERFACE_STATUS_IS_HIDDEN(l_interface_status))
        {
            NCM_LOG_INFO(("Interface \"%s\" is ignored or hidden.",
                    l_ctx->event.ncm_event_u.interface));
        }
        else
        {
            strncpy(l_ctx->event.ncm_event_u.interface, l_interface_status->Name, sizeof(l_ctx->event.ncm_event_u.interface));
            l_status = ncm_server_event_send_notification_to_subscriber(
                                        l_ctx->ipc_handle,
                                        l_ctx->event_subscriber,
                                        &(l_ctx->event));
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to send notification: %#x.",
                                l_status));
            }
        }
    }
    else
    {
        NCM_LOG_ERROR(("No data in the node %#x.", data));

        *break_now = true;
        l_status = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0
/*! @brief  Check whether the interface is "global capable". */
static SYSTEM_STATUS ncm_server_event_interface_get_global_status(
        const ncm_server_interface        * ifConfig,
        const ncm_server_interface_status * ifStatus,
        bool                              * is_global_set,
        bool                              * is_global_v6_set)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_count = 0U, l_count_v6 = 0U;

    NCM_LOG_FN_ENTRY(("ncm_server_event_interface_get_global_status"));


    *is_global_set = false;
    *is_global_v6_set = false;

    if (ifStatus->Carrier == false)
    {
        NCM_LOG_INFO(("No Carrier on interface \"%s\".", ifConfig->Name));
        goto Error;
    }

    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(ifConfig->Flags, NCM_IF_FLAG_UP) &&
        !NCM_COMMON_BITFIELD_HAS_BIT_SET(ifConfig->Flags, NCM_IF_FLAG_LOOPBACK))
    {
        /* For now, DHCP is only for IPv4. */
        if (ifConfig->DHCP_is_used == true)
        {
            SYSTEM_STATUS l_dhcpStatus = NCM_STATUS_FAILURE;

            l_status = ncm_server_dhcp_get_status(
                    ifConfig->Name,
                    &l_dhcpStatus);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to get the status of DHCP on interface \"%s\""
                            "from the NCM internal structure of DHCP: %#x",
                            ifConfig->Name, l_status));
                goto Error;
            }

            if (SYSTEM_STATUS_IS_OK(l_dhcpStatus))
            {
                /*
                 * The DHCP is started on the interface.
                 * So, at less one address exists on the interface.
                 */
                l_count = 1U;

                NCM_LOG_INFO(("DHCP is active on interface \"%s\".", ifConfig->Name));
            }
            else
            {
                /*
                 * The DHCP is started on the interface but has failed.
                 */
                l_count = 0U;

                NCM_LOG_INFO(("DHCP has not succeeded on interface \"%s\": %#x.",
                        ifConfig->Name, l_dhcpStatus));
            }
        }
        else
        {
            /* WARNING: we are looking to addresses in interface status not in config,
             * as the really added addresses are copied in status!
             */

            /* Count the IPv4 addresses. */
            l_status = ncm_server_conf_address_list_count(
                    ifConfig->AddressList,  /* For now, we look into config for v4... */
                    /*ifStatus->AddressList,*/
                    NCM_FILTER_IPV4_ENTRIES,
                    &l_count);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to get the number of addresses IPv4 on interface \"%s\": %#x",
                            ifConfig->Name, l_status));
                goto Error;
            }
            else
            {
                NCM_LOG_INFO(("The number of IPv4 addresses on interface \"%s\" is %u.",
                            ifConfig->Name, l_count));
            }
        }

        /* Count the IPv6 addresses. */
        l_status = ncm_server_conf_address_list_count(
                ifConfig->AddressList,
                /*ifStatus->AddressList,*/
                (NCM_FILTER_IPV6_ENTRIES|NCM_FILTER_GLOBAL_ENTRIES),
                &l_count_v6);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get the number of addresses IPv6 on interface \"%s\": %#x",
                        ifConfig->Name, l_status));
            goto Error;
        }
        else
        {
            NCM_LOG_INFO(("The number of IPv6 addresses on interface \"%s\" is %u.", ifConfig->Name, l_count_v6));
        }
    }

    *is_global_set = (l_count > 0U) ? true : false;
    *is_global_v6_set = (l_count_v6 > 0U) ? true : false;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


static uint32_t s_stateFlags = 0U;

static bool ncm_server_event_global_status_is_global_v4(
        uint32_t stateFlag)
{
    bool l_is_global = false;

    if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(stateFlag, NCM_SERVER_DNS_MASK) &&
        NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(stateFlag, NCM_SERVER_DEFAULT_ROUTE_MASK) &&
        /* Do not check IPv4 address for now as the "lo" has one. */
        /*NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(stateFlag, NCM_SERVER_IP_ADDRESS_MASK) &&*/
        NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(stateFlag, NCM_SERVER_LINK_LAYER_UP))
    {
        l_is_global = true;
    }

    return l_is_global;
}


static bool ncm_server_event_global_status_is_global_v6(
        uint32_t stateFlag)
{
    bool l_is_global = false;

    if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(stateFlag, NCM_SERVER_DNS_MASK) &&
        NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(stateFlag, NCM_SERVER_DEFAULT_ROUTE_MASK_V6) &&
        /* Do not check IPv6 address for now as we have the lokin local address. */
        NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(stateFlag, NCM_SERVER_IP_ADDRESS_MASK_V6) &&
        NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(stateFlag, NCM_SERVER_LINK_LAYER_UP))
    {
        l_is_global = true;
    }

    return l_is_global;
}

/**
 *   @brief management function for event Global Net
 *
 *
 *   @see   ncm_server_event_global_status_set
 *
 *   @param[in]
 */
static SYSTEM_STATUS ncm_server_event_global_status_set(
        uint32_t newStateFlags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_SESSION_Event_t l_event;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_set"));

    NCM_PRINT_GLOBAL_STATUS("Prev state flags:", s_stateFlags);
    NCM_PRINT_GLOBAL_STATUS("New state flags: ", newStateFlags);


    /* Handle V4 changes. */

    if (ncm_server_event_global_status_is_global_v4(s_stateFlags)
        && !ncm_server_event_global_status_is_global_v4(newStateFlags))
    {
        /* Send the GLOBAL_NET_UNSET notification. */
        ncm_server_event_global_net_unset_init(&l_event);
        l_status = ncm_server_event_send_notifications2(&l_event);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to notify the NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v4) event: %#x.",
                    l_status));
        }

        NCM_LOG_MILESTONE(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v4) event has been notified."));

        /* reset up time starting time */
        ncm_server_event_set_uptime(0U,
        		NCM_SESSION_UPTIME_GLOBAL_NETWORK);
    }

    else if (!ncm_server_event_global_status_is_global_v4(s_stateFlags)
        && ncm_server_event_global_status_is_global_v4(newStateFlags))
    {
        NCM_IF_Name_t l_defaultIfName = "";

//        NCM_LOG_DIAG_SVR_NOTIFY_IP_ENABLED();   /* Enable IP in DIAG */

        /* Fill the current default interface. */
        l_status = ncm_server_main_get_default_lan_interface(l_defaultIfName);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get the default LAN interface: %#x.", l_status));

            /* Continue anyway to send the event without setting the ifName. */
            l_status = NCM_STATUS_OK;
        }

        /* send the GLOBAL_NET_SET notification. */
        ncm_server_event_global_net_set_init(
                &l_event,
                l_defaultIfName);
        l_status = ncm_server_event_send_notifications2(&l_event);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to notify the NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET (v4) event: %#x.",
                    l_status));
        }

        NCM_LOG_MILESTONE(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET (v4) event has been notified."));

        /* set up time starting time */
        ncm_server_event_init_if_not_uptime(NCM_SESSION_UPTIME_GLOBAL_NETWORK);
    }

    else
    {
    	/* MISRA */
    }


    /* Handle V6 changes. */

    if (ncm_server_event_global_status_is_global_v6(s_stateFlags)
    		&& !ncm_server_event_global_status_is_global_v6(newStateFlags))
    {
    	/* Send the GLOBAL_NET_UNSET notification. */
    	ncm_server_event_global_net_v6_unset_init(&l_event);
    	l_status = ncm_server_event_send_notifications2(&l_event);

    	if (!SYSTEM_STATUS_IS_OK(l_status))
    	{
    		NCM_LOG_ERROR(("Failed to notify the NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v6) event: %#x.",
    				l_status));
    	}

        NCM_LOG_MILESTONE(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v6) event has been notified."));

        /* reset up time starting time */
        ncm_server_event_set_uptime(0U,
        		NCM_SESSION_UPTIME_GLOBAL_NETWORK_IPv6);
    }

    else if (!ncm_server_event_global_status_is_global_v6(s_stateFlags)
        && ncm_server_event_global_status_is_global_v6(newStateFlags))
    {
        /* Send the GLOBAL_NET_SET notification. */
        ncm_server_event_global_net_v6_set_init(&l_event);
        l_status = ncm_server_event_send_notifications2(&l_event);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to notify the NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_SET (v6) event: %#x.",
                    l_status));
        }

        NCM_LOG_MILESTONE(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_SET (v6) event has been notified."));
        /* set up time starting time */
        ncm_server_event_init_if_not_uptime(NCM_SESSION_UPTIME_GLOBAL_NETWORK_IPv6);

    }
    else
    {
    	/* MISRA */
    }

    /* Save new state flags. */
    s_stateFlags = newStateFlags;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*
 *  PUBLIC FUNCTION IMPLEMENTATIONS
 */

SYSTEM_STATUS ncm_server_event_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_allocator_create"));

    l_status = ncm_server_allocator_create(
            &s_ncm_server_event_allocator,
            memory_pool,
            max_instance,
            sizeof(ncm_server_event_t),
            "ncm_server_event_t");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_allocator_destroy()
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_allocator_destroy"));

    l_status = ncm_server_allocator_destroy(
            &s_ncm_server_event_allocator);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_send_notifications(
        const NCM_SESSION_Event_t *event,
        const ncm_ipc_t *ipc_hld)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_event_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_event_send_notifications");

    /* Now, send the report by event stuff */
    if (s_event_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        for(l_event_node = SYSTEMUTIL_DLIST_First(s_event_list);
            l_event_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            l_event_node = SYSTEMUTIL_DLIST_Next(s_event_list, l_event_node))
        {
            ncm_server_event_t *l_event_data = SYSTEMUTIL_DLIST_NodeGet(l_event_node);
            ncm_server_event_subscriber l_event_subscriber;

            if (ncm_server_event_match_event_type(
                        (const void *)event,
                        (const void *)&(l_event_data->event)) == 0)
            {
                l_event_subscriber.session_id   = l_event_data->session_id;
                l_event_subscriber.ipc_handle   = l_event_data->ipc_handle;
                l_event_subscriber.callback     = l_event_data->callback;
                l_event_subscriber.user_ctx     = l_event_data->user_ctx;

                l_status = ncm_server_event_send_notification_to_subscriber( ipc_hld, &l_event_subscriber, event);
                if ( !SYSTEM_STATUS_IS_OK(l_status) )
                {
                    NCM_LOG_ERROR(("Failed to send event %#x to client: %#x.",
                                l_event_data->event.events, l_status));
                    /* Don't break in error, continue to process the list. */
                }
            }
        }
    }
    else
    {
        NCM_LOG_INFO(("The event list is not initialized!"));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_send_notifications2(
        const NCM_SESSION_Event_t      * event)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_event_send_notifications2");

    l_status = ncm_server_event_send_notifications(
            event,
            s_ncm_event_ipc_hld);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_event_add_to_list(
        void *element_data,
        SYSTEMUTIL_DLIST_List_t list,
        SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    DIAG_DECLARE_FUNCTION("ncm_server_event_add_to_list");

    l_status = SYSTEMUTIL_DLIST_NodeCreate(
            &l_node,
            ctx,
            element_data);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create the node: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        l_status = SYSTEMUTIL_DLIST_Prepend(list, l_node);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add node in list: %#x.",
                        l_status));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            l_status = NCM_STATUS_OK;
        }
    }
    return l_status;
}

static SYSTEM_STATUS ncm_server_event_del_from_list(
        SYSTEMUTIL_DLIST_ListNode_t node,
        SYSTEMUTIL_DLIST_List_t list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ncm_server_event_del_from_list");

    l_status = SYSTEMUTIL_DLIST_Remove(
            list,
            node);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to remvoe the node from the list: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        l_status = SYSTEMUTIL_DLIST_NodeDestroy(node);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to destroy node: %#x.",
                        l_status));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            l_status = NCM_STATUS_OK;
        }
    }
    return l_status;
}


SYSTEM_STATUS ncm_server_event_subscribe(
        const NCM_SESSION_Event_t * event,
        const ncm_server_event_subscriber * event_subscriber,
        SYSTEMUTIL_DLIST_List_t   * interface_status_list,
        SYSTEMUTIL_CTX_Context      ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_event_subscribe");


    if ((event == NULL) ||
        (interface_status_list == NULL))
    {
        NCM_LOG_ERROR(("event or interface_status_list pointer is NULL."));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (s_event_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            if (ctx == NULL)
            {
                NCM_LOG_INFO(("SYSTEMUTIL_CTX_Context is NULL."));
                l_status = NCM_STATUS_INVALID_PARAMETER;
            }
            else
            {
                l_status = SYSTEMUTIL_DLIST_Create(
                        &s_event_list,
                        ctx,
                        SYSTEMUTIL_DLIST_COUNT_T_MAX);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to create the event list: %#x.",
                                l_status));
                    l_status = NCM_STATUS_FAILURE;
                }
                else
                {
                    l_status = NCM_STATUS_OK;
                }
            }
        }
        else
        {
            /* no else as we want to create the list if empty */
        }

        if ( SYSTEM_STATUS_IS_OK(l_status) &&
             (s_event_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) )
        {
            ncm_server_event_t *l_event_ref = NULL;

            l_status = ncm_server_alloc_element(
                    &s_ncm_server_event_allocator,
                    &l_event_ref);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to allocate event: %#x.",
                        l_status));
                goto Error;
            }

            ncm_server_event_fill_event(l_event_ref, event, event_subscriber);

            l_status = ncm_server_event_add_to_list(
                    l_event_ref,
                    s_event_list,
                    ctx);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to add the event in the list."));
                ncm_server_free_element(
                        &s_ncm_server_event_allocator,
                        &l_event_ref);

                goto Error;
            }

            NCM_LOG_INFO(("Subscription to event %s has been added.",
                    ncm_common_event_to_string(event)));
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_unsubscribe_all(
        const ncm_server_event_subscriber * event_subscriber,
        SYSTEMUTIL_DLIST_List_t   interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_event_unsubscribe_all");

    if (s_event_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        NCM_LOG_INFO(("No previous subscription."));
        l_status = NCM_STATUS_NO_EXIST;
    }
    else
    {
        SYSTEMUTIL_DLIST_ListNode_t l_event_node =
            SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

        /* Create an event from the subscriber, as we process a list of events. */
        ncm_server_event_t l_event_ref;
        NCM_SESSION_Event_t l_event;

        l_event.events = NCM_SESSION_EVENT_TYPE_NONE;
        l_event.ncm_event_u.result = 0U;

        ncm_server_event_fill_event(&l_event_ref, &l_event, event_subscriber);

        l_event_node = SYSTEMUTIL_DLIST_Find(
                        s_event_list,
                        &l_event_ref,
                        ncm_server_event_match_client);
        if (l_event_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            NCM_LOG_INFO(("No client event found."));
            l_status = NCM_STATUS_NO_EXIST;
        }
        else
        {
            SYSTEM_STATUS l_result = NCM_STATUS_FAILURE;

            while (l_event_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                l_status = ncm_server_event_unsubscribe(l_event_node);

                l_event_node = SYSTEMUTIL_DLIST_Find(
                        s_event_list,
                        &l_event_ref,
                        ncm_server_event_match_client);
            }

            l_result = ncm_server_util_destroy_empty_list (&s_event_list);

            if (SYSTEM_STATUS_IS_OK(l_status))
            {
                l_status = l_result;
            }
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_find_and_unsubscribe(
        const NCM_SESSION_Event_t * event,
        const ncm_server_event_subscriber * event_subscriber,
        SYSTEMUTIL_DLIST_List_t     interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_event_find_and_unsubscribe");

    if (s_event_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        NCM_LOG_INFO(("No previous subscription."));
        l_status = NCM_STATUS_NO_EXIST;
    }
    else
    {
        ncm_server_event_t * l_event_ref = NULL;

        l_status = ncm_server_alloc_element(
                &s_ncm_server_event_allocator,
                &l_event_ref);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to allocate event: %#x.",
                    l_status));
        }
        else
        {
            SYSTEMUTIL_DLIST_ListNode_t l_event_node =
                SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

            ncm_server_event_fill_event(l_event_ref, event, event_subscriber);

            l_event_node = SYSTEMUTIL_DLIST_Find(
                            s_event_list,
                            l_event_ref,
                            ncm_server_event_match_whole_event);
            if (l_event_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                NCM_LOG_WARN(("Failed to find the event of the client."));
                l_status = NCM_STATUS_NO_EXIST;
            }
            else
            {
                SYSTEM_STATUS l_result = NCM_STATUS_FAILURE;

                l_status = ncm_server_event_unsubscribe(l_event_node);

                l_result = ncm_server_util_destroy_empty_list(&s_event_list);

                if (SYSTEM_STATUS_IS_OK(l_status))
                {
                    l_status = l_result;
                }
            }
            ncm_server_free_element(
                    &s_ncm_server_event_allocator,
                    &l_event_ref);
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_event_unsubscribe(
        SYSTEMUTIL_DLIST_ListNode_t   event_node)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_event_t *l_event_data = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_event_unsubscribe");

    l_event_data = SYSTEMUTIL_DLIST_NodeGet(event_node);

    /*
     * As the function is already called with a valid event_node,
     * l_event_data shall never be NULL;
     */
    NCM_COMMON_ASSERT( l_event_data != NULL );

    l_status = ncm_server_event_del_from_list(
            event_node,
            s_event_list);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to unsubscribe event: %#x.",
                    l_status));
        goto Error;
    }

    ncm_server_free_element(
            &s_ncm_server_event_allocator,
            &l_event_data);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Freeing function for event list processing. */
static void ncm_server_event_list_free_func(
        SYSTEMUTIL_DLIST_List_t     list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void                      * context)
{
    ncm_server_event_t * l_event = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_event_list_free_func");

    /* Get the stored pointer of the node */
    l_event = (ncm_server_event_t *)SYSTEMUTIL_DLIST_NodeGet(node);
    if (l_event != NULL)
    {
        ncm_server_free_element(
                &s_ncm_server_event_allocator,
                &l_event);
    }

    /* Erase the stored pointer from the node */
    (void)SYSTEMUTIL_DLIST_NodePut(node, NULL);

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


SYSTEM_STATUS ncm_server_event_free_list(
        SYSTEMUTIL_DLIST_List_t     * list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_event_free_list");

    l_status = ncm_server_util_free_and_destroy_list(
            list,
            NULL,
            ncm_server_event_list_free_func);
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("The event list has been successfully freed: %#x.",
                    l_status));
    }
    else
    {
        NCM_LOG_ERROR(("Failed to free the event list: %#x.",
                    l_status));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#ifndef CQ177024
static SYSTEM_STATUS ncm_server_event_ethernet_cable_unplug(
        NCM_IF_Name_t                   interface)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_SESSION_Event_t l_event;

    NCM_LOG_FN_ENTRY(("ncm_server_event_ethernet_cable_unplug"));

    /* Disable IP in DIAG */
//    NCM_LOG_DIAG_SVR_NOTIFY_IP_DISABLED();

    ncm_server_event_ifname_content_init(
            &l_event,
            NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED,
            interface);
    l_ret = ncm_server_event_send_notifications2(
                    &l_event);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to send event notification: %#x.",
                        l_ret));
#ifdef NCM_DEBUG
        l_status = l_ret;
#endif /* NCM_DEBUG */
    }
    else
    {
        NCM_LOG_EVENT(("The event NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED should be fired."));
    }

    l_status = ncm_server_main_handle_linklayer_down(interface);

    /* Make MISRA happy */
    interface = interface;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_event_ethernet_cable_plug(
        const NCM_IF_Name_t             interface)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_SESSION_Event_t l_event;

    NCM_LOG_FN_ENTRY(("ncm_server_event_ethernet_cable_plug"));

    /* Notify subscribed client that the cable is plugged. */
    ncm_server_event_ifname_content_init(
            &l_event,
            NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED,
            interface);
    l_ret = ncm_server_event_send_notifications2(
                    &l_event);
#ifdef NCM_DEBUG
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to send event notification: %#x.",
                        l_ret));
        l_status = l_ret;
    }
#endif /* NCM_DEBUG */
    NCM_LOG_INFO(("The event NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED should be fired."));

    l_status = ncm_server_main_handle_linklayer_up(interface);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_event_ethernet_cable_event_manage(
        SYSTEMUTIL_DLIST_List_t         interface_status_list)
{
    bool l_if_queried = false;
    uint32_t l_carrier = 0U;
    struct timeval actual_time;
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_ethernet_cable_event_manage"));

    if (interface_status_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        NCM_LOG_INFO(("No interface to poll; the interface status is empty."));
        /* l_if_queried = false; */
    }
    else
    {
        SYSTEMUTIL_DLIST_ListNode_t l_if_status_node =
            SYSTEMUTIL_DLIST_First(interface_status_list);
        for (/* do nothing */;
                l_if_status_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                l_if_status_node = SYSTEMUTIL_DLIST_Next(interface_status_list, l_if_status_node))
        {
            ncm_server_interface_status *l_interface_status =
                SYSTEMUTIL_DLIST_NodeGet(l_if_status_node);

            if ((!NCM_SERVER_INTERFACE_STATUS_IS_IGNORED(l_interface_status)) &&
                NCM_SERVER_INTERFACE_STATUS_IS_CARRIER_DETECTABLE(l_interface_status))
            {
                if (xnet_media_get_physical_status(
                            l_interface_status->Name,
                            (XNetPhysicalMediaSettings * const)&(l_interface_status->MediaStatus),
                            &l_carrier) == 0)
                {
                    NCM_LOG_INFO(("Ethernet cable status on \"%s\" = %u.",
                            l_interface_status->Name,
                            l_carrier));

                    if (l_carrier == (uint32_t)XNET_MEDIA_CARRIER_OFF)
                    {
                        if (l_interface_status->Carrier)
                        {
                            l_ret = ncm_server_event_ethernet_cable_unplug(
                                    l_interface_status->Name);

                            l_interface_status->Uptime = 0U;
                        }
                    }
                    else
                    {
                        if (!l_interface_status->Carrier)
                        {
                            l_ret = ncm_server_event_ethernet_cable_plug(
                                    l_interface_status->Name);
                        }
                        /*Setting start time of cable plug or at boot when carrier is detected*/
                        if(l_interface_status->Uptime == 0U)
                        {
                            if (gettimeofday(&actual_time, NULL)!= 0)
                            {
                                NCM_COMMON_PRINT_ERRNO();
                                NCM_LOG_ERROR(("Failed to retrieve actual time."));

                                l_interface_status->Uptime = 0U;
                            }
                            else
                            {
                                /*NCM_LOG_INFO(("Interface \"%s\" uptime: %#x.",
                                        l_interface_status->Name,
                                        (uint32_t)actual_time.tv_sec));*/
                                l_interface_status->Uptime = (uint32_t)actual_time.tv_sec;
                            }
                        }
                    }
                    l_interface_status->Carrier =
                        (l_carrier == (uint32_t)XNET_MEDIA_CARRIER_DETECTED);
                }
                else
                {
                    NCM_LOG_ERROR(("Failed to get the Ethernet cable status of the interface \"%s\":",
                                    l_interface_status->Name));
                    NCM_COMMON_PRINT_ERRNO();

                    l_ret = NCM_STATUS_FAILURE;
                }
                l_if_queried = true;
            }
        }
    }
    if ((SYSTEM_STATUS_IS_OK(l_ret)) &&
        (l_if_queried == false))
    {
        l_ret = NCM_STATUS_NO_EXIST;
    }
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}
#endif /* CQ177024 */


#if 0
/*! @brief  This function manage the DHCP server reconfiguration event,
 * by asking every interface to renew their leases.
 */
SYSTEM_STATUS ncm_server_event_dhcp_server_reconf_event_manage(
        ncm_server_interface_status_list_t  interface_status_list,
        const ncm_server_network_conf * current_conf,
        const ncm_ipc_t               * ipc_hld)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_if_status_node = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_event_dhcp_server_reconf_event_manage"));


    if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == interface_status_list)
    {
        NCM_LOG_INFO(("No interface need DHCP renew; the interface status list is empty."));
        goto Error;
    }

    if (ipc_hld == NULL)
    {
        NCM_LOG_ERROR(("Invalid IPC handle. Can't send the notification."));
        l_ret = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    l_if_status_node = SYSTEMUTIL_DLIST_First(interface_status_list);
    for (/* do nothing */;
            l_if_status_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            l_if_status_node = SYSTEMUTIL_DLIST_Next(interface_status_list, l_if_status_node))
    {
        ncm_server_interface_status *l_interface_status =
                SYSTEMUTIL_DLIST_NodeGet(l_if_status_node);

        NCM_LOG_INFO(("Let's get the Ethernet cable status on %s.",
                    l_interface_status->Name));

        /* Ask the DHCP renegociation by simuating a calble plug event. */
        /* We presume the Carrier status is up-to-date. */
        if ((!NCM_SERVER_INTERFACE_STATUS_IS_IGNORED(l_interface_status)) &&
            (l_interface_status->Carrier))
        {
            l_ret = ncm_server_event_ethernet_cable_plug(
                    l_interface_status->Name,
                    current_conf,
                    ipc_hld);
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


/*! @brief  Check whether some of the interfaces are "global capable". */
static SYSTEM_STATUS ncm_server_event_all_interfaces_get_global_status(
        const ncm_server_network_conf * conf,
        SYSTEMUTIL_DLIST_List_t         interface_status_list,
        bool                          * is_global_set,
        bool                          * is_global_v6_set)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface = NULL;
    ncm_server_interface_status *l_if_status = NULL;
        SYSTEMUTIL_DLIST_ListNode_t l_interface_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool                        l_is_global_set, l_is_global_v6_set;

    NCM_LOG_FN_ENTRY(("ncm_server_event_all_interfaces_get_global_status"));

    NCM_COMMON_ASSERT( conf != NULL );
    NCM_COMMON_ASSERT( is_global_set != NULL );
    NCM_COMMON_ASSERT( is_global_v6_set != NULL );


        for(l_interface_node = SYSTEMUTIL_DLIST_First(
                                            conf->InterfaceList);
            l_interface_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            l_interface_node = SYSTEMUTIL_DLIST_Next(
                                            conf->InterfaceList,
                                            l_interface_node))
        {
            l_interface = SYSTEMUTIL_DLIST_NodeGet(l_interface_node);
            l_if_status = ncm_server_interface_status_list_search_by_name(
                        interface_status_list,
                        l_interface->Name);
            if ((l_interface == NULL) ||
                (l_if_status == NULL))
            {
                NCM_LOG_ERROR(("Failed to find the interface from the interface list "
                               "or the interface status list."));
            }
        else
        {
            l_status = ncm_server_event_interface_get_global_status(
                    l_interface,
                    l_if_status,
                    &l_is_global_set,
                    &l_is_global_v6_set);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to get the global status of interface \"%s\": %#x",
                        l_interface->Name, l_status));

                /* Do not exit now, as we want to check the other interfaces. */
            }
            else
            {
                /* Check the default routes are also available. */

                if ((l_is_global_set) &&
                    NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK))
                {
                    *is_global_set = true;
                }

                if ((l_is_global_v6_set) &&
                    NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK_V6))
                {
                    *is_global_v6_set = true;
                }

                NCM_LOG_INFO(("Global status of interface \"%s\" is v4 = %s, v6 = %s.",
                                l_interface->Name,
                        NCM_COMMON_BOOL_TO_STR((l_is_global_set &&
                        NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK))),
                        NCM_COMMON_BOOL_TO_STR((l_is_global_v6_set &&
                        NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK_V6)))));
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_global_get_event_status(
        const ncm_server_network_conf * conf,
        SYSTEMUTIL_DLIST_List_t         interface_status_list,
        bool                          * is_global_set,
        bool                          * is_global_v6_set)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_get_event_status"));

    NCM_COMMON_ASSERT( conf != NULL );
    NCM_COMMON_ASSERT( is_global_set != NULL );
    NCM_COMMON_ASSERT( is_global_v6_set != NULL );

    *is_global_set = false;
    *is_global_v6_set = false;

    NCM_LOG_INFO(("conf->StateFlags : %#x",conf->StateFlags));

    if ((NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(conf->StateFlags, NCM_SERVER_DNS_MASK) &&
         (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK) ||
          NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK_V6))))
    {
        l_status = ncm_server_event_all_interfaces_get_global_status(
                conf, interface_status_list, is_global_set, is_global_v6_set);
    }
    else
    {
        NCM_LOG_INFO(("No Default route or no DNS is set so that the configuration is not a global network one."));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_event_global_status_refresh(
        const ncm_server_network_conf * conf,
        bool isV6,
        bool add_or_del,
        uint32_t prev_state_flag)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_stateFlags = 0U;
    NCM_SESSION_Event_t l_event;
    bool add=true, del=false;
    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_refresh"));

    NCM_COMMON_ASSERT( conf != NULL );

    l_stateFlags = conf->StateFlags;
    NCM_LOG_INFO(("The state flags of the conf are: %#x.", l_stateFlags));

    if (!isV6)
    {
        if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(l_stateFlags, NCM_SERVER_DNS_MASK) &&
            NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(l_stateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK)
           )
        {
            if(!(NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(prev_state_flag, NCM_SERVER_DNS_MASK) &&
                 NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(prev_state_flag, NCM_SERVER_DEFAULT_ROUTE_MASK)
              ) )
            {
                if(add_or_del == del)
                {
                    NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET (v4) event is not notified. Ideally should not come here"));
                }
                else
                {
                    /* send the GLOBAL_NET_SET notification. */
                    ncm_server_event_global_net_set_init(
                            &l_event, NCM_STB_CONFIGURED_FAMILY_IPv4, "");
                    l_status = ncm_server_event_send_notifications2(
                                        &l_event);
                    if (!SYSTEM_STATUS_IS_OK(l_status)) {
                        NCM_LOG_ERROR(("Failed to notify the NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET (v4) event: %#x.",
                                l_status));
                    }
                    else {
                        NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET (v4) event is notified."));
                    }
                }
            }
            else
            {
                NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET (v4) already set. Event is not notified."));
            }
        }
        else
        {

            if((NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(prev_state_flag, NCM_SERVER_DNS_MASK) &&
                NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(prev_state_flag, NCM_SERVER_DEFAULT_ROUTE_MASK)
              ))
            {
                if(add_or_del == add)
                {
                    NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v4) event is not notified. Ideally should not come here"));
                }
                else
                {
                    /* send the GLOBAL_NET_UNSET notification. */
                    ncm_server_event_global_net_unset_init(
                            &l_event, NCM_STB_CONFIGURED_FAMILY_IPv4, "");
                    l_status = ncm_server_event_send_notifications2(
                                        &l_event);
                    if (!SYSTEM_STATUS_IS_OK(l_status)) {
                        NCM_LOG_ERROR(("Failed to notify the NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v4) event: %#x.",
                                l_status));
                    }
                    else {
                        NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v4) event is notified."));
                    }
                }
            }
            else
            {
                NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v4) already unset. Event is not notified."));
            }
        }
    }
    else
    {
        if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(l_stateFlags, NCM_SERVER_DNS_MASK) &&
            NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(l_stateFlags, NCM_SERVER_DEFAULT_ROUTE_MASK_V6)
           )
        {
            if(!(NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(prev_state_flag, NCM_SERVER_DNS_MASK) &&
                 NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(prev_state_flag, NCM_SERVER_DEFAULT_ROUTE_MASK_V6)
              ) )
            {
                 if(add_or_del == del)
                 {
                     NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET (v6) event is not notified. Ideally should not come here"));
                 }
                 else
                 {
                     /* send the GLOBAL_NET_SET notification. */
                     ncm_server_event_global_net_set_init(
                             &l_event, NCM_STB_CONFIGURED_FAMILY_IPv6, "");
                     l_status = ncm_server_event_send_notifications2(
                                         &l_event);
                     if (!SYSTEM_STATUS_IS_OK(l_status)) {
                         NCM_LOG_ERROR(("Failed to notify the NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET (v6) event: %#x.",
                                 l_status));
                     }
                     else {
                         NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET (v6) event is notified."));
                     }
                 }
            }
            else
            {
                NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET (v6) already set. Event is not notified."));
            }
        }
        else
        {
            if((NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(prev_state_flag, NCM_SERVER_DNS_MASK) &&
                NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(prev_state_flag, NCM_SERVER_DEFAULT_ROUTE_MASK_V6)
              ))
            {
                if(add_or_del == add)
                {
                    NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v6) event is not notified. Ideally should not come here"));
                }
                else
                {
                    /* send the GLOBAL_NET_UNSET notification. */
                    ncm_server_event_global_net_unset_init(
                            &l_event, NCM_STB_CONFIGURED_FAMILY_IPv6, "");
                    l_status = ncm_server_event_send_notifications2(
                                        &l_event);
                    if (!SYSTEM_STATUS_IS_OK(l_status)) {
                        NCM_LOG_ERROR(("Failed to notify the NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v6) event: %#x.",
                                l_status));
                    }
                    else {
                        NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v6) event is notified."));
                    }
                }
            }
            else
            {
                NCM_LOG_INFO(("The NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET (v6) already unset. Event is not notified."));
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
}

#else

SYSTEM_STATUS ncm_server_event_global_get_event_status(
        bool                          * is_global_set,
        bool                          * is_global_v6_set)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_get_event_status"));
    NCM_COMMON_ASSERT( is_global_set != NULL );
    NCM_COMMON_ASSERT( is_global_v6_set != NULL );

    *is_global_set = ncm_server_event_global_status_is_global_v4(s_stateFlags);
    *is_global_v6_set = ncm_server_event_global_status_is_global_v6(s_stateFlags);

    NCM_PRINT_GLOBAL_STATUS("Current state flag:", s_stateFlags);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#endif


SYSTEM_STATUS ncm_server_event_global_status_notify_default_route_added(
        bool isV6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_stateFlags = s_stateFlags;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_notify_default_route_added"));


    NCM_COMMON_BITFIELD_SET_BIT(
            l_stateFlags,
            (isV6)? NCM_SERVER_DEFAULT_ROUTE_STATIC_V6 : NCM_SERVER_DEFAULT_ROUTE_STATIC);
    l_status = ncm_server_event_global_status_set(l_stateFlags);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_global_status_notify_default_route_deleted(
        bool isV6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_stateFlags = s_stateFlags;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_notify_default_route_deleted"));

    NCM_COMMON_BITFIELD_UNSET_BIT(
            l_stateFlags,
            (isV6)? NCM_SERVER_DEFAULT_ROUTE_STATIC_V6 : NCM_SERVER_DEFAULT_ROUTE_STATIC);
    l_status = ncm_server_event_global_status_set(l_stateFlags);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_global_status_notify_default_route_deleted_pending(
        bool isV6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_stateFlags = s_stateFlags;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_notify_default_route_deleted_pending"));

    /* A pending deleted route is handled the same way than when receiving the del event. */
    NCM_COMMON_BITFIELD_UNSET_BIT(
            l_stateFlags,
            (isV6)? NCM_SERVER_DEFAULT_ROUTE_STATIC_V6 : NCM_SERVER_DEFAULT_ROUTE_STATIC);
    l_status = ncm_server_event_global_status_set(l_stateFlags);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_global_status_notify_ip_address_added(
        bool isV6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_stateFlags = s_stateFlags;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_notify_ip_address_added"));

    NCM_COMMON_BITFIELD_SET_BIT(
            l_stateFlags,
            (isV6)? NCM_SERVER_IP_ADDRESS_STATIC_V6 : NCM_SERVER_IP_ADDRESS_STATIC);
    l_status = ncm_server_event_global_status_set(l_stateFlags);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}


SYSTEM_STATUS ncm_server_event_global_status_notify_ip_address_deleted(
        bool isV6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_stateFlags = s_stateFlags;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_notify_ip_address_deleted"));

    NCM_COMMON_BITFIELD_UNSET_BIT(
            l_stateFlags,
            (isV6)? NCM_SERVER_IP_ADDRESS_STATIC_V6 : NCM_SERVER_IP_ADDRESS_STATIC);
    l_status = ncm_server_event_global_status_set(l_stateFlags);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_global_status_notify_dns_added(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_stateFlags = s_stateFlags;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_notify_dns_added"));

    NCM_COMMON_BITFIELD_SET_BIT(
            l_stateFlags,
            NCM_SERVER_DNS_STATIC);
    l_status = ncm_server_event_global_status_set(l_stateFlags);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}


SYSTEM_STATUS ncm_server_event_global_status_notify_dns_deleted(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_stateFlags = s_stateFlags;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_notify_dns_deleted"));

    NCM_COMMON_BITFIELD_UNSET_BIT(
            l_stateFlags,
            NCM_SERVER_DNS_STATIC);
    l_status = ncm_server_event_global_status_set(l_stateFlags);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_global_status_notify_linklayer_up(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_stateFlags = s_stateFlags;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_notify_linklayer_up"));

    NCM_COMMON_BITFIELD_SET_BIT(
            l_stateFlags,
            NCM_SERVER_LINK_LAYER_UP);
    l_status = ncm_server_event_global_status_set(l_stateFlags);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_global_status_notify_linklayer_down(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_stateFlags = s_stateFlags;

    NCM_LOG_FN_ENTRY(("ncm_server_event_global_status_notify_linklayer_down"));

    NCM_COMMON_BITFIELD_UNSET_BIT(
            l_stateFlags,
            NCM_SERVER_LINK_LAYER_UP);
    l_status = ncm_server_event_global_status_set(l_stateFlags);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_send_notif_if_true(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_send_notif_if_true"));

    /* "current_conf" might be NULL. */
    if ((event == NULL) ||
        (ipc_hld == NULL))
    {
        NCM_LOG_ERROR(("One parameter is NULL."));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if ((event->events == NCM_SESSION_EVENT_TYPE_UNDEF) ||
            (event->events >= NCM_SESSION_EVENT_TYPE_LASTVALUE))
        {
            NCM_LOG_ERROR(("UNKNOWN event type: %#x.", event->events));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("Notify the event %s if condition is true.",
                    ncm_common_event_to_string(event)));

            l_status = s_ncm_server_event_info[event->events].notify_if_true(
                    ipc_hld,
                    event_subscriber,
                    event,
                    current_conf,
                    interface_status_list);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                goto Error;
            }
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_event_check_type_and_subscribe (
        const NCM_SESSION_Event_t *event,
        const ncm_server_event_subscriber * event_subscriber,
        SYSTEMUTIL_DLIST_List_t statusList,
        int32_t *timeout,
        int32_t ethCablePeriod,
        SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_event_check_type_and_subscribe"));

    if (NCM_SESSION_EVENT_TYPE_NONE == event->events)
    {
        l_status = ncm_server_event_unsubscribe_all(
                    event_subscriber,
                    statusList);

        /* If no event was monitored, return with success. */
        if (l_status == NCM_STATUS_NO_EXIST)
        {
            l_status = NCM_STATUS_OK;
        }

        *timeout = SYSTEMITC_API_PEND_FOREVER;
    }
    else if ((event->events == NCM_SESSION_EVENT_TYPE_UNDEF) ||
            (event->events >= NCM_SESSION_EVENT_TYPE_LASTVALUE))
    {
        NCM_LOG_ERROR(("UNKNOWN event type: %#x.", event->events));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        l_status = s_ncm_server_event_info[event->events].check_subscription_content(
                event,
                statusList);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            goto Error;
        }

        /* Event is valid: add subscription. */
        l_status = ncm_server_event_subscribe(
                        event,
                        event_subscriber,
                        &statusList,
                        ctx);
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}




void ncm_server_event_set_uptime(uint32_t start_time,
		NCM_UptimeFilter_t uptime_type)
{
	s_ncm_start_time_tab[uptime_type] = start_time;

}

uint32_t ncm_server_event_get_uptime(NCM_UptimeFilter_t uptime_type)
{
	return s_ncm_start_time_tab[uptime_type];
}


/**
 *   @brief set the start time for uptime_type  time counter
 *          if it is not yet initialised (<>0)
 *
 *
 *   @see   ncm_server_event_init_if_not_uptime
 *
 */
void ncm_server_event_init_if_not_uptime(NCM_UptimeFilter_t uptime_type)
{
	struct timeval l_actual_time;
	 NCM_LOG_FN_ENTRY(("ncm_server_event_init_if_not_uptime"));

	if (ncm_server_event_get_uptime(uptime_type) == 0U)
	{
		if (gettimeofday(&l_actual_time, NULL))
		{
			NCM_LOG_ERROR(("Failed to retrieve actual time with errno:"));
			NCM_COMMON_PRINT_ERRNO();

			ncm_server_event_set_uptime(0U,uptime_type);
		}
		else
		{
			ncm_server_event_set_uptime((uint32_t)l_actual_time.tv_sec,uptime_type);
		}
	}
}


#if 0
void ncm_server_event_set_IPv6_uptime(uint32_t start_time)
{
    s_ncm_IPv6_start_time = start_time;
}

uint32_t ncm_server_event_get_IPv6_uptime(void)
{
    return s_ncm_IPv6_start_time;
}

void ncm_server_event_set_if_not_IPv6_uptime(void)
{
	if (ncm_server_event_get_global_uptime() == 0U)
	{
		if (gettimeofday(&l_actual_time, NULL))
		{
			NCM_LOG_ERROR(("Failed to retrieve actual time with errno:"));
			NCM_COMMON_PRINT_ERRNO();

			ncm_server_event_set_global_uptime(0U);
		}
		else
		{
			ncm_server_event_set_global_uptime((uint32_t)l_actual_time.tv_sec);
		}
	}
}

void ncm_server_event_set_global_uptime(uint32_t start_time)
{
    s_ncm_global_net_start_time = start_time;
}

uint32_t ncm_server_event_get_global_uptime(void)
{
    return s_ncm_global_net_start_time;
}
#endif

/**
 *   @brief set the start time for global uptime time counter
 *          if it id not yet set
 *
 *
 *   @see   ncm_server_event_set_if_not_global_uptime
 *
 */
/*
void ncm_server_event_set_if_not_global_uptime(void)
{

	if (ncm_server_event_get_global_uptime() == 0U)
	{
		if (gettimeofday(&l_actual_time, NULL))
		{
			NCM_LOG_ERROR(("Failed to retrieve actual time with errno:"));
			NCM_COMMON_PRINT_ERRNO();

			ncm_server_event_set_global_uptime(0U);
		}
		else
		{
			ncm_server_event_set_global_uptime((uint32_t)l_actual_time.tv_sec);
		}
	}

}
*/


void ncm_server_event_init_and_fill_subscriber(
        ncm_server_event_subscriber * event_subscriber,
        uint32_t                    session_id,
        IPC_ConnectionHandle        ipc_handle,
        ncm_server_event_cb_t       callback,
        void                        * user_ctx)
{
    DIAG_DECLARE_FUNCTION("ncm_server_event_init_and_fill_subscriber");

    NCM_COMMON_ASSERT(NULL != event_subscriber);

    event_subscriber->session_id = session_id;
    event_subscriber->ipc_handle = ipc_handle;
    event_subscriber->callback = callback;
    event_subscriber->user_ctx = user_ctx;

    return;
}


void ncm_server_event_global_net_set_init(
        NCM_SESSION_Event_t   * event,
        const NCM_IF_Name_t     defaultIfName)
{
    ncm_server_event_ifname_content_init(
            event,
            NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET,
            defaultIfName);
}


void ncm_server_event_global_net_unset_init(
        NCM_SESSION_Event_t    * event)
{
    memset(event, 0, sizeof(*event));
    event->events = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET;
}

void ncm_server_event_global_net_v6_set_init(
        NCM_SESSION_Event_t    * event)
{
    memset(event, 0, sizeof(*event));
    event->events = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_SET;
}


void ncm_server_event_global_net_v6_unset_init(
        NCM_SESSION_Event_t    * event)
{
    memset(event, 0, sizeof(*event));
    event->events = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_UNSET;
}


void ncm_server_event_ip_duplicate_address_detected_init(
        NCM_SESSION_Event_t   * event,
        NCM_IP_AddressHandle_t  addressHandle)
{
    memset(event, 0, sizeof(*event));
    event->events = NCM_SESSION_EVENT_TYPE_IP_DUPLICATE_ADDRESS_DETECTED;
    event->ncm_event_u.addressHandle = addressHandle;
}


void ncm_server_event_ifname_content_init(
        NCM_SESSION_Event_t   * event,
        NCM_SESSION_EventType_t eventType,
        const NCM_IF_Name_t     ifName)
{
    memset(event, 0, sizeof(*event));
    event->events = eventType;
    strncpy(event->ncm_event_u.interface, ifName, sizeof(NCM_IF_Name_t));
}


#ifdef WP1564_1
void ncm_server_event_inboundsession_handle_content_init(
        NCM_SESSION_Event_t               * event,
        NCM_SESSION_EventType_t             eventType,
        NCM_WANIP_InboundSessionHandle_t    inboundSessionHandle)
{
    memset(event, 0, sizeof(*event));
    event->events = eventType;
    event->ncm_event_u.inboundSessionHandle = inboundSessionHandle;
}
#endif


void ncm_server_event_portmapping_added_init(
        NCM_SESSION_Event_t       * event,
        NCM_PortMapping_Handle_t    portMappingHandle)
{
    memset(event, 0, sizeof(*event));
    event->events = NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED;
    event->ncm_event_u.portMappingHandle = portMappingHandle;
}


void ncm_server_event_portmapping_deleted_init(
        NCM_SESSION_Event_t       * event,
        NCM_PortMapping_Handle_t    portMappingHandle)
{
    memset(event, 0, sizeof(*event));
    event->events = NCM_SESSION_EVENT_TYPE_PORT_MAPPING_DELETED;
    event->ncm_event_u.portMappingHandle = portMappingHandle;
}


SYSTEM_STATUS ncm_server_event_module_init(
        const ncm_ipc_t           * ipc_hld)
{
    NCM_LOG_FN_ENTRY(("ncm_server_event_module_init"));

    NCM_COMMON_ASSERT(NULL != ipc_hld);

    /* Initialize the IPC handler that will be used for event communication. */
    s_ncm_event_ipc_hld = ipc_hld;

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return NCM_STATUS_OK;
}


SYSTEM_STATUS ncm_server_event_module_term(void)
{
    NCM_LOG_FN_ENTRY(("ncm_server_event_module_term"));

    s_ncm_event_ipc_hld = NULL;

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return NCM_STATUS_OK;
}

