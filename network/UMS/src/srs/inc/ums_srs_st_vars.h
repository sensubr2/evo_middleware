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
 */

#ifndef UMS_SRS_ST_VARS_H_
#define UMS_SRS_ST_VARS_H_

#include "ums_srs.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_ST_VARS SRS server state variables module
 *  @ingroup UMS_SRS_SERVER
 *
 *  This module is responsible for handling the SRS vendor state variables.
 */

/** @addtogroup UMS_SRS_ST_VARS
 * @{
 */

/** Register a vendor state variable and a set of callback functions.
 *
 * @param[in] st_var_name - state variable name.
 * @param[in] priv - private data used in callbacks.
 * @param[in] get_cb - callback function to get variable
 * @param[in] init_cb - callback to initialise state variable.
 * @param[in] free_cb - callback function to free variable (may be NULL).
 * @param[in] update_cb - callback function to update state variable in UMS
 *                        context.
 *
 * @retval UMS_STATUS_OK - State variable registered.
 * @retval UMS_STATUS_FAILED - State variable not registered.
 */
SYSTEM_STATUS UMS_SRSS_STVAR_registerStVar(const char *st_var_name,
                                           void *priv,
                                           UMS_SRS_GetStVar get_cb,
                                           UMS_SRS_InitStVar init_cb,
                                           UMS_SRS_FreeStVar free_cb,
                                           UMS_SRS_StVarUpdate update_cb);

/** Notify that a vendor state variable has been updated.
 *
 * @param[in] st_var_name - state variable name
 * @param[in] update_priv - optional private data relating to vendor
 *            state variable change (i.e. may be NULL).
 *
 * @retval UMS_STATUS_OK - State variable updated.
 * @retval UMS_STATUS_FAILED - State variable not updated.
 */
SYSTEM_STATUS UMS_SRSS_STVAR_stateVarUpdated(const char *st_var_name,
                                             void *update_priv);

/** @} */

/** @endcond */

#endif /* UMS_SRS_ST_VARS_H_ */

