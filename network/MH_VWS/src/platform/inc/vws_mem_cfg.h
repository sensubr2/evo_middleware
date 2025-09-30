/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        vws_mem_cfg.h
 * Description : VWS memory pool configuration
 */

#ifndef VWS_MEM_CFG_H_INCLUDED
#define VWS_MEM_CFG_H_INCLUDED

#include <stdint.h>
#include "vws_cmn_cfg.h"

/** @cond PRIVATE_API */

/** @addtogroup VWS_MEM
 * @{
 */

/** Memory configuration */
struct vws_mem_cfg
{
    char pool_name[VWS_CFG_MAX_STRING_LEN];
    uint32_t pool_size;
    uint32_t pool_flags;
};

/** @} */

/** @endcond */

#endif /* VWS_MEM_CFG_H_INCLUDED */
