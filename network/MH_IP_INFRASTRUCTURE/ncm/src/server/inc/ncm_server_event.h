#ifndef _NCM_SERVER_EVENT_H_
#define _NCM_SERVER_EVENT_H_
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

#include <ipc_common.h>

#include <ncm_types.h>
#include <ncm_server_interface.h>
#include <ncm_network_config.h>
#include <ncm_ipc.h>


/*!< @brief NCM server event callback for internal subscriber. */
typedef void (*ncm_server_event_cb_t)(const NCM_SESSION_Event_t * event, void *user_ctx);

#define NCM_SERVER_EVENT_INVALID_CALLBACK (ncm_server_event_cb_t)NULL

/*!< @brief NCM server event subscriber. */
typedef struct {
    uint32_t                session_id;
    IPC_ConnectionHandle    ipc_handle;
    ncm_server_event_cb_t   callback;
    void                  * user_ctx;
} ncm_server_event_subscriber;

#define NCM_SERVER_EVENT_INVALID_SUBSCRIBER { 0U, IPC_HANDLE_INVALID, NCM_SERVER_EVENT_INVALID_CALLBACK, NULL }

SYSTEM_STATUS ncm_server_event_free_list(
        SYSTEMUTIL_DLIST_List_t     * list);

SYSTEM_STATUS ncm_server_event_subscribe(
        const NCM_SESSION_Event_t * event,
        const ncm_server_event_subscriber * event_subscriber,
        SYSTEMUTIL_DLIST_List_t   * interface_status_list,
        SYSTEMUTIL_CTX_Context      ctx);

SYSTEM_STATUS ncm_server_event_find_and_unsubscribe(
        const NCM_SESSION_Event_t * event,
        const ncm_server_event_subscriber * event_subscriber,
        SYSTEMUTIL_DLIST_List_t     interface_status_list);

SYSTEM_STATUS ncm_server_event_unsubscribe_all(
        const ncm_server_event_subscriber * event_subscriber,
        SYSTEMUTIL_DLIST_List_t   interface_status_list);

#ifndef CQ177024
SYSTEM_STATUS ncm_server_event_ethernet_cable_event_manage(
        SYSTEMUTIL_DLIST_List_t         interface_status_list);
#endif /* CQ177024 */

SYSTEM_STATUS ncm_server_event_dhcp_server_reconf_event_manage(
        ncm_server_interface_status_list_t  interface_status_list,
        const ncm_server_network_conf * current_conf,
        const ncm_ipc_t               * ipc_hld);

SYSTEM_STATUS ncm_server_event_global_get_event_status(
        bool                          * is_global_set,
        bool                          * is_global_v6_set);


/*! @brief  Update the global status with the added default route information. */
SYSTEM_STATUS ncm_server_event_global_status_notify_default_route_added(
        bool isV6);


/*! @brief  Update the global status with the deleted default route information. */
SYSTEM_STATUS ncm_server_event_global_status_notify_default_route_deleted(
        bool isV6);


/*! @brief  Update the global status with the deleted pending default route information. */
SYSTEM_STATUS ncm_server_event_global_status_notify_default_route_deleted_pending(
        bool isV6);


/*! @brief  Update the global status with the deleted IP address information. */
SYSTEM_STATUS ncm_server_event_global_status_notify_ip_address_added(
        bool isV6);


/*! @brief  Update the global status with the deleted IP address information. */
SYSTEM_STATUS ncm_server_event_global_status_notify_ip_address_deleted(
        bool isV6);


/*! @brief  Update the global status with the deleted DNS information. */
SYSTEM_STATUS ncm_server_event_global_status_notify_dns_added(void);


/*! @brief  Update the global status with the deleted DNS information. */
SYSTEM_STATUS ncm_server_event_global_status_notify_dns_deleted(void);


/*! @brief  Update the global status with the link layer up information. */
SYSTEM_STATUS ncm_server_event_global_status_notify_linklayer_up(void);


/*! @brief  Update the global status with the link layer down information. */
SYSTEM_STATUS ncm_server_event_global_status_notify_linklayer_down(void);


/*! @brief  Deprecated. Use @ref ncm_server_event_send_notifications2 instead. */
SYSTEM_STATUS ncm_server_event_send_notifications(
        const NCM_SESSION_Event_t    * event,
        const ncm_ipc_t           * ipc_hld);


/*! @brief  Send the provided event to the subscribers.
 * To rename in ncm_server_event_send_notifications once @ref ncm_server_event_send_notifications
 * is not used anymore.*/
SYSTEM_STATUS ncm_server_event_send_notifications2(
        const NCM_SESSION_Event_t      * event);


/*! @brief  Send an event to the provided subscriber if the condition of this event is true. */
SYSTEM_STATUS ncm_server_event_send_notif_if_true(
        const ncm_ipc_t                   * ipc_hld,
        const ncm_server_event_subscriber * event_subscriber,
        const NCM_SESSION_Event_t         * event,
        ncm_server_network_conf           * current_conf,
        SYSTEMUTIL_DLIST_List_t             interface_status_list);


SYSTEM_STATUS ncm_server_event_check_type_and_subscribe (
        const NCM_SESSION_Event_t *event,
        const ncm_server_event_subscriber * event_subscriber,
        SYSTEMUTIL_DLIST_List_t statusList,
        int32_t *timeout,
        int32_t ethCablePeriod,
        SYSTEMUTIL_CTX_Context ctx);


SYSTEM_STATUS ncm_server_event_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance);

SYSTEM_STATUS ncm_server_event_allocator_destroy(void);

/*
void ncm_server_event_set_global_uptime(uint32_t time);

uint32_t ncm_server_event_get_global_uptime(void);
*/

void ncm_server_event_set_uptime(uint32_t start_time,
		NCM_UptimeFilter_t uptime_type);

uint32_t ncm_server_event_get_uptime(NCM_UptimeFilter_t uptime_type);

void ncm_server_event_init_if_not_uptime(NCM_UptimeFilter_t uptime_type);

void ncm_server_event_init_and_fill_subscriber(
        ncm_server_event_subscriber *event_subscriber,
        uint32_t                session_id,
        IPC_ConnectionHandle    ipc_handle,
        ncm_server_event_cb_t   callback,
        void                  * user_ctx);


void ncm_server_event_global_net_set_init(
        NCM_SESSION_Event_t   * event,
        const NCM_IF_Name_t     defaultIfName);

void ncm_server_event_global_net_unset_init(
        NCM_SESSION_Event_t    * event);

void ncm_server_event_global_net_v6_set_init(
        NCM_SESSION_Event_t    * event);

void ncm_server_event_global_net_v6_unset_init(
        NCM_SESSION_Event_t    * event);

void ncm_server_event_ip_duplicate_address_detected_init(
        NCM_SESSION_Event_t   * event,
        NCM_IP_AddressHandle_t  addressHandle);

void ncm_server_event_ifname_content_init(
        NCM_SESSION_Event_t   * event,
        NCM_SESSION_EventType_t eventType,
        const NCM_IF_Name_t     ifName);

#ifdef WP1564_1
void ncm_server_event_inboundsession_handle_content_init(
        NCM_SESSION_Event_t               * event,
        NCM_SESSION_EventType_t             eventType,
        NCM_WANIP_InboundSessionHandle_t    inboundSessionHandle);
#endif

void ncm_server_event_portmapping_added_init(
        NCM_SESSION_Event_t       * event,
        NCM_PortMapping_Handle_t    portMappingHandle);


void ncm_server_event_portmapping_deleted_init(
        NCM_SESSION_Event_t       * event,
        NCM_PortMapping_Handle_t    portMappingHandle);


/*! @brief  Initialize the event module. */
SYSTEM_STATUS ncm_server_event_module_init(
        const ncm_ipc_t           * ipc_hld);

/*! @brief  Terminate the event module. */
SYSTEM_STATUS ncm_server_event_module_term(void);


#endif /* _NCM_SERVER_EVENT_H_ */
