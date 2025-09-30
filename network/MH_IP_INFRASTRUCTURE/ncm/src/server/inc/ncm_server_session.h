#ifndef _NCM_SERVER_SESSION_H
#define _NCM_SERVER_SESSION_H
/*
Copyright (c) NDS Limited 2008-2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <systemutil_dlist.h>
#if 0
#include <ipc_common.h>

#include <ncm_network_config.h>
#endif

#define NCM_SERVER_MAX_DNS_NB           (4U)

#if 0
typedef struct {
    ncm_server_network_conf         * configuration;
    IPC_ConnectionHandle              IPC_ID;
    uint32_t                          session_ID;
    ncm_server_net_conf_session_t   * element_list;
} ncm_server_session_t;
#endif

typedef struct {
    uint32_t type;       /*!< @brief Type from ncm_ipc.h file */
    uint32_t max_number; /*!< @brief Number of elements (waiting or to set) */
    union {
        struct sockaddr_storage dns[NCM_SERVER_MAX_DNS_NB];
        SYSTEMUTIL_DLIST_List_t list;
    } data;
} ncm_server_net_conf_session_t;

void ncm_server_net_conf_free_get_set_session(
        ncm_server_net_conf_session_t * session);

#endif /* _NCM_SERVER_SESSION_H */
