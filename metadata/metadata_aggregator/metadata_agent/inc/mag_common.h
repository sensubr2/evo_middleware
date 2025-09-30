/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _MAG_COMMON_H_
#define _MAG_COMMON_H_

#include "system_common.h"

#define MAG_COMP_ID ((uint32_t)120)

#define MAG_IF_ID   (0u)

#define MAG_MAKE_IF_ID(if_id)    ((uint32_t)MAG_COMP_ID + (uint32_t)if_id)

/** Constants and macros for method return status */
#define MAG_MAKE_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(MAG_COMP_ID, MAG_MAKE_IF_ID(MAG_IF_ID), \
                                 (severity), (status))

/** Generic success */
#define MAG_STATUS_OK MAG_MAKE_STATUS(0u, SEVERITY_NONE)

/** Generic Error. */
#define MAG_STATUS_ERR MAG_MAKE_STATUS(1u, SEVERITY_SEVERE)

/** Invalid input parameter passed into API (null pointer, array index
 * out of range, size too large)
 */
#define MAG_STATUS_INVALID_PARAM MAG_MAKE_STATUS(2u, SEVERITY_SEVERE)

/** Error On Initialization */
#define MAG_STATUS_INIT_FAILED MAG_MAKE_STATUS(3u, SEVERITY_SEVERE)

#endif

