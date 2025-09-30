#ifndef _NCM_IPC_H_
#define _NCM_IPC_H_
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

#include <ncm_server_thread.h>

typedef struct ncm_ipc_st ncm_ipc_t;

SYSTEM_STATUS ncm_ipc_create(
    ncm_server_thread_t     *thr,
    ncm_ipc_t              **ipc);


SYSTEM_STATUS ncm_ipc_send(
    const ncm_ipc_t         *ipc,
    IPC_ConnectionHandle    conn_hdl,
    IPC_MessageId           id,
    const ncm_ipc_msg_t     *msg );

SYSTEM_STATUS ncm_ipc_destroy(
    ncm_ipc_t      **ipc);


#endif
