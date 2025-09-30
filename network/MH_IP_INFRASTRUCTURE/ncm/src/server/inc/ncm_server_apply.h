#ifndef _NCM_SERVER_APPLY_H
#define _NCM_SERVER_APPLY_H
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

#include <systemutil_thread.h>

#include <ncm.h>
#include <ncm_server_thread.h>
#include <ncm_server_main.h>

struct ncm_server_apply_list_context {
    SYSTEMUTIL_DLIST_List_t        reference_list;
    SYSTEMUTIL_DLIST_List_t        template_list;
    SYSTEMUTIL_DLIST_List_t        status_list;
    bool                           ignore_error;
    SYSTEM_STATUS                  status;
    const ncm_server_main_t       *main_thr;
    int32_t                       *dhcp_to_wait;
    const SYSTEMUTIL_CTX_Context  *ctx;
};

typedef struct ncm_server_apply_arg_st {
    SYSTEMUTIL_CTX_Context    * ctx;
    SYSTEMUTIL_THR_Mutex_t    * current_conf_mutex;
    ncm_server_network_conf  ** current_conf;
    ncm_server_network_conf   * conf;
    ncm_server_network_conf   * template_conf;
    SYSTEMUTIL_DLIST_List_t   * current_interface_status;
    const ncm_server_main_t   * main_thr;
    bool                        dhcp_retry;
    int32_t                     dhcp_wait_time;
    int32_t                     pppd_wait_time;
} ncm_server_apply_arg_t;

SYSTEM_STATUS ncm_server_apply_start(
        const ncm_server_apply_arg_t     * args,
        const SYSTEMUTIL_CTX_Context     * thr_ctx,
        ncm_server_thread_t             ** apply_thr
        );

SYSTEM_STATUS ncm_server_apply_stop(
        ncm_server_thread_t              * apply_thr);

#endif /* _NCM_SERVER_APPLY_H */
