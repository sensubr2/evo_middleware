/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        ums_cfg_mem.h
 * Description : Configure UMS memory pools
 */

#ifndef UMS_CFG_MEM_H_INCLUDED
#define UMS_CFG_MEM_H_INCLUDED

#include <stddef.h>
#include "system_common.h"
#include "memman_api.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CFG_MEM Memory Pool Configuration
 * @ingroup UMS_COMMON
 *
 * This configures the two memory pools that are used by UMS, the server pool
 * and the SYSTEM pool.
 */

/** @addtogroup UMS_CFG_MEM
 * @{
 */

/* Forward declarations */
struct UMS_Configuration;
struct UMS_MemConfig;

/** Initialise memory.
 * @retval UMS_STATUS_OK
 * @retval UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_InitMemory(void);

/** Uninitialise memory.
 * @retval UMS_STATUS_OK
 * @retval UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_UninitMemory(void);

/** Setup server memory pools.
 *
 * @param[in] cfg - server configuration, including memory pool
 * configuration details.
 *
 * @return UMS_STATUS_OK memory pools setup.
 * @return UMS_STATUS_FAILED memory pools not setup.
 */
SYSTEM_STATUS UMS_ConfigureMemory(const struct UMS_Configuration *cfg);

/** Free up server memory pools.
 *  @return UMS_STATUS_OK
 */
SYSTEM_STATUS UMS_UnconfigureMemory(void);

/** Configure a memory pool
 *
 * Configuration is read from the input structure.
 *
 * @param[out] pool - the handle to the memory pool.
 * @param[in] cfg - configuration of the pool.
 * @retval UMS_STATUS_OK Pool configured.
 * @retval UMS_STATUS_FAILED Failed to configure pool.
 */
SYSTEM_STATUS UMS_ConfigurePool(MEMMAN_API_MemoryPoolHandle **pool,
                                const struct UMS_MemConfig *cfg);


/** Free the memory pool
 *
 * @param[in] pool Handle to the memory pool to release.
 */
void UMS_UnconfigurePool(MEMMAN_API_MemoryPoolHandle *pool);

/** @} */

/** @endcond */

#endif /* UMS_CFG_MEM_H_INCLUDED */
