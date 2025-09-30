#ifndef _NCM_SERVER_THREAD_H
#define _NCM_SERVER_THREAD_H
/*
Copyright (c) NDS Limited 2008-2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <ncm_itc.h>
#include <systemutil_ctx.h>

typedef struct ncm_server_thread_st ncm_server_thread_t;

typedef struct ncm_server_thread_arg_st {
    void                * args;
    ncm_itc_t           * itc;
} ncm_server_thread_arg_t;


SYSTEM_STATUS ncm_server_thread_create(
    const SYSTEMUTIL_CTX_Context     * ctx,
    const char                       * thread_name,
    void                             * (*start_routine) (void *arg),
    void                             * arg,
    ncm_server_thread_t             ** thr );

/*!
 * @brief Send a message to the thread via ITC.
 *
 * @param[in]  thr          pointer to the structure of the destination thread.
 * @param[in]  msg          pointer ot the structure of the mesage to send.
 */
#define ncm_server_thread_send( thr, msg ) \
            ncm_itc_send((*((ncm_itc_t**)(void*)thr)), msg)

/*!
 * @brief Retrieve the NCM ITC handle
 *
 * @param[in]  thr          pointer to the structure of the destination thread.
 */
#define ncm_server_thread_get_itc_handle( thr ) \
            (*((ncm_itc_t**)(void*)thr))

int ncm_server_thread_get_itc_fd(
        const ncm_server_thread_t * thread);

SYSTEM_STATUS ncm_server_thread_destroy(ncm_server_thread_t *thr);

#endif /* _NCM_SERVER_THREAD_H */
