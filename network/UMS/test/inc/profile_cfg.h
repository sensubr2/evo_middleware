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
 * File :        profile_cfg.h
 */

#ifndef PROFILE_CFG_H
#define PROFILE_CFG_H

enum ums_profile_cfg
{
    UNDEF_CFG,         /**< unused */
    DEFAULT_CFG,       /**< any profile */
    UD_SHORT_LIST_CFG, /**< Update Data list len testing profile */
    UD_LOW_MEM_CFG     /**< Update Data low memory testing profile */
};

/** Set the ums configuration file for the given profile
 *
 * @param[in] cfg - desired configuration profile.
 *
 * @return 0 if successful, 1 for failure.
 *
 */
int set_profile(enum ums_profile_cfg cfg);

#endif /* PROFILE_CFG_H */
