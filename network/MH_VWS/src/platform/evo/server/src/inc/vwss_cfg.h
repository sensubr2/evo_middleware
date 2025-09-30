/*
 * Copyright (c) NDS Limited 2012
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
 * File :        vwss_cfg.h
 * Description : VWSS server configuration wrapper.
 */

#ifndef VWSS_CFG_H_INCLUDED
#define VWSS_CFG_H_INCLUDED

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"
#include "vws_cmn_cfg.h"

#define VWSS_MAX_INCLUDED_SUBSYSTEM_NAME_LENGTH 20

/** @cond PRIVATE_API */

/** @defgroup VWSS_CFG Configuration file wrapper
 * @ingroup VWSS_SV_HELPERS
 *
 * This module encapsulates the reading of all configuration file
 * parameters.
 *
 * This is used by the server.
 */

/** @addtogroup VWSS_CFG
 * @{
 */

/** VWSS server configuration parameters */
struct vwss_sv_configuration
{
    /** Disk Quota for booking/recording */
    char vwss_disk_quota[VWS_CFG_MAX_STRING_LEN];
};


/** Read VWS mode from configuration. 
 *
 * @return #VWS_STATUS_OK configuration mode read.
 *
 * @return #VWS_STATUS_FAILED mode not read.
 */
SYSTEM_STATUS VWSS_SV_GetServerModeConfiguration(uint16_t *pVwsServerBmp);

/** Read component configuration into local storage.
 *
 * @return #VWS_STATUS_OK configuration settings read.
 *
 * @return #VWS_STATUS_FAILED settings not read.
 */
SYSTEM_STATUS VWSS_SV_ReadConfiguration(const struct vwss_sv_configuration **cfg);

/** Access function for the rest of VWSS
 *
 * @return Pointer to buffer containing configuration values.
 */
const struct vwss_sv_configuration *VWSS_SV_GetConfiguration(void);

/** @} */

/** @endcond */

#endif /* VWSS_CFG_H_INCLUDED */
