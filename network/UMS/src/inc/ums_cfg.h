/*
 * Copyright (c) NDS Limited 2013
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
 * File :        ums_cfg.h
 * Description : UMS configuration wrappers.
 */

#ifndef UMS_CFG_H_INCLUDED
#define UMS_CFG_H_INCLUDED

#include <stddef.h>
#include <stdbool.h>

#include "system_common.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_CFG Configuration file wrapper
 * @ingroup UMS_COMMON
 *
 * This module encapsulates the reading of configuration file parameters.
 */

/** @addtogroup UMS_CFG
 * @{
 */

/** Read component configuration from UMS configuration into local storage.
 *
 * @return #UMS_STATUS_OK configuration settings read.
 * @return #UMS_STATUS_FAILED settings not read.
 */
SYSTEM_STATUS UMS_ReadConfiguration(const struct UMS_Configuration **cfg);

/** Sets the UMS configuration to the supplied configuration. No validation is
 *  performed on the supplied configuration.
 *
 *  @param[in] cfg - UMS configuration.
 */
void UMS_SetConfiguration(const struct UMS_Configuration *cfg);

/** Access function for the rest of UMS
 *
 * @return Pointer to buffer containing configuration values.
 */
const struct UMS_Configuration *UMS_GetConfiguration(void);


/** @} */

/** @endcond */

#endif /* UMS_CFG_H_INCLUDED */
