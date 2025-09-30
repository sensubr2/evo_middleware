
#ifndef NCM_SERVER_ITC_H
#define NCM_SERVER_ITC_H

#ifdef __cplusplus
extern "C" {
#endif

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


SYSTEM_STATUS ncm_itc_create(
    ncm_itc_t                  **itc,
    MEMMAN_API_MemoryPoolHandle *mem_pool_to_use );


SYSTEM_STATUS ncm_itc_send_size(
    const ncm_itc_t       * itc,
    const ncm_itc_msg_t   * msg,
    uint32_t                msgSize);

SYSTEM_STATUS ncm_itc_send(
    const ncm_itc_t       *itc,
    const ncm_itc_msg_t   *msg );

SYSTEM_STATUS ncm_itc_receive_size(
    ncm_itc_t     * itc,
    ncm_itc_msg_t * msg,
    uint32_t        msgSize,
    int32_t         timeout);

SYSTEM_STATUS ncm_itc_receive(
    ncm_itc_t       *itc,
    ncm_itc_msg_t   *msg,
    int32_t         timeout);


SYSTEM_STATUS ncm_itc_destroy(
    ncm_itc_t                   *itc,
    MEMMAN_API_MemoryPoolHandle *mem_pool_to_use );

SYSTEM_STATUS ncm_itc_get_read_fd(
    const ncm_itc_t *itc,
    int             *fd );

#ifdef __cplusplus
}
#endif

#endif
