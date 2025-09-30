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
 * File :        ums_build_cfg.c
 * Description : Helper functions which give access to build configuration
 *               settings set via PROJECT_DEFINES
 */

#include <stdint.h>

#include "ums_build_cfg.h"

/* To get the number of SRS properties */
#include "ums_srs_property.h"

#if defined(UMS_PRJ_USE_SRS)
#define MAX_NUM_SRS_PROPS ((int)UMS_PROP_SRS_LASTVALUE - 1)
#else
#define MAX_NUM_SRS_PROPS 0
#endif
uint32_t UMS_BCFG_MaxNumProps(void)
{
    return (uint32_t)(UMS_PRJ_MAX_NUM_CDS_PROPS + MAX_NUM_SRS_PROPS);
}

uint32_t UMS_BCFG_MaxNumCDSProps(void)
{
    return (uint32_t)(UMS_PRJ_MAX_NUM_CDS_PROPS);
}

