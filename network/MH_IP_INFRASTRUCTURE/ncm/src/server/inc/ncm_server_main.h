#ifndef _NCM_THREAD_H_
#define _NCM_THREAD_H_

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

#include <system_common.h>

#include <ncm_server_interface.h>
#include <ncm_server_scheduler.h>
#include <ncm_server_event.h>       /* for ncm_server_event_cb_t */
#include <ncm_server_thread.h>
#include <ncm_itc.h>
#include <ncm_ipc.h>


typedef struct ncm_server_main_st ncm_server_main_t;

SYSTEM_STATUS ncm_server_main_create(
    ncm_server_main_t        **thr );

/*
 * @brief Send a message to the thread via ITC
 *
 * @param[in]  thr          pointer to the structure of the destination thread.
 * @param[in]  msg          pointer ot the structure of the message to send.
 */

#define ncm_server_main_send( thr, msg)             \
        ncm_server_thread_send(                     \
            (*((ncm_server_thread_t**)(void *)thr)),\
            msg)

/*
 * @brief Retrieve the NCM thread handle 
 *
 * @param[in]  thr          pointer to the structure of the NCM MAIN thread.
 */
#define ncm_server_main_get_thread_handle( thr)             \
            (*((ncm_server_thread_t**)(void *)thr))

ncm_scheduler_handle_t *ncm_server_main_get_sched(
    const ncm_server_main_t *main_thr );

/*
 * @brief Retrieve the NCM MAIN IPC handle 
 *
 * @param[in]  thr          pointer to the structure of the NCM MAIN thread.
 */
ncm_ipc_t *ncm_server_main_get_ipc(
    const ncm_server_main_t *main_thr );

/*
 * @brief Retrieve the NCM MAIN IPC handle 
 *
 * @param[in]  thr          pointer to the structure of the NCM MAIN thread.
 */
ncm_server_scheduler_alarm_id ncm_server_main_get_eth_alarm_id(
        const ncm_server_main_t * main_thr);


ncm_server_interface_status *ncm_server_main_find_interface_status_by_name(
        const NCM_IF_Name_t ifName);

#if 0
SYSTEM_STATUS ncm_server_main_get_default_gateway(
        struct sockaddr_storage * gatewayAddr);
#endif

SYSTEM_STATUS ncm_server_main_add_new_interface_status(
        ncm_server_interface_status * interface);

SYSTEM_STATUS ncm_server_main_remove_interface(
        const NCM_IF_Name_t ifName);

SYSTEM_STATUS ncm_server_main_interface_generate_event(
        const ncm_server_interface_status * interface,
        NCM_SESSION_EventType_t eventType);

SYSTEM_STATUS ncm_server_main_event_subscribe(
        const NCM_SESSION_Event_t * event,
        ncm_server_event_cb_t callback,
        void * user_ctx);

SYSTEM_STATUS ncm_server_main_event_unsubscribe(
        const NCM_SESSION_Event_t * event,
        ncm_server_event_cb_t callback,
        void * user_ctx);

SYSTEM_STATUS ncm_server_main_scheduler_add_alarm(
        int msec_timeout,
        ncm_scheduler_alarm_cb alarm_callback,
        uint32_t option_flags,
        void * userctx,
        ncm_server_scheduler_alarm_id * id);

SYSTEM_STATUS ncm_server_main_scheduler_del_alarm(
        ncm_server_scheduler_alarm_id id);

SYSTEM_STATUS ncm_server_main_scheduler_reschedule_alarm(
        int msec_timeout,
        ncm_server_scheduler_alarm_id * id);

SYSTEM_STATUS ncm_server_main_scheduler_add_fd_to_monitor(
        int fd,
        ncm_scheduler_fd_to_monitor_cb action_callback,
        void * userctx);

SYSTEM_STATUS ncm_server_main_scheduler_del_fd_to_monitor(
        int fd);

SYSTEMUTIL_CTX_Context ncm_server_main_get_context(void);

/*! @brief  Return the route status list. */
/* Do not use ncm_server_conf_route_list_t, to avoid including route header. */
SYSTEMUTIL_DLIST_List_t * ncm_server_main_get_route_status_list(void);

/*! @brief  Return the interface status list. */
ncm_server_interface_status_list_t * ncm_server_main_get_interface_status_list(void);

void ncm_server_main_route_added_cb(
        NCM_Route_t * route);

void ncm_server_main_route_deleted_cb(
        NCM_Route_t * route);

void ncm_server_main_route_deleted_pending_cb(
        const NCM_Route_t * route);

void ncm_server_main_ip_address_added_cb(
        const NCM_IF_Name_t             ifName,
        const struct sockaddr_storage * address,
        uint32_t                        prefixLength);

void ncm_server_main_ip_address_deleted_cb(
        const NCM_IF_Name_t             ifName,
        const struct sockaddr_storage * address,
        uint32_t                        prefixLength);

void ncm_server_main_ip_address_duplicated_cb(
        const NCM_IF_Name_t     ifName,
        NCM_IP_AddressHandle_t  addressHandle);

void ncm_server_main_dns_updated_cb(
        struct sockaddr_storage   * dns);

void ncm_server_main_autoconf_dns_received_cb(
        struct sockaddr_storage   * dnsAddress);

SYSTEM_STATUS ncm_server_main_destroy(
        ncm_server_main_t        *thr );

SYSTEM_STATUS ncm_server_main_get_default_lan_interface_from_config_file(
        NCM_IF_Name_t interface);

SYSTEM_STATUS ncm_server_main_get_default_lan_interface(
        NCM_IF_Name_t interface);

SYSTEM_STATUS ncm_server_main_get_conf_availability(
        ncm_server_network_conf  * current_conf,
        NCM_Configuration_t conf,
        bool * is_available);

SYSTEM_STATUS ncm_server_main_handle_linklayer_up(const NCM_IF_Name_t interface );

SYSTEM_STATUS ncm_server_main_handle_linklayer_down(const NCM_IF_Name_t interface );

#endif
