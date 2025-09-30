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

#ifndef UMS_SRS_ST_VARS_PRIV_H_
#define UMS_SRS_ST_VARS_PRIV_H_

#include <stdint.h>

#include "system_common.h"
#include "ums_srs.h"

/** @cond PRIVATE_API */

/** @addtogroup UMS_SRS_ST_VARS
 * @{
 */

/** Initialise state variable module.
 *
 * @retval UMS_STATUS_OK - Successfully initialised.
 */
SYSTEM_STATUS UMS_SRSS_STVAR_Init(void);

/** Terminate state variable module.
 *
 * @retval UMS_STATUS_OK - Successfully terminated.
 */
SYSTEM_STATUS UMS_SRSS_STVAR_Term(void);

/** Handler for update to vendor state variable.
 */
void UMS_SRSS_STVAR_stateVarUpdateHandler(const void *payload);

/** Handler for the vendor state variable update timer. Passes the updated vendor
 *  state variables to SSM.
 *
 * @param[in] payload - unused, set to NULL.
 */
void UMS_SRSS_STVAR_updateAlarmHandler(const void *payload);

/** Initialises all vendor state variables */
void UMS_SRSS_STVAR_InitStateVars(void);

/** @} */

/** @endcond */

#endif /* UMS_SRS_ST_VARS_PRIV_H_ */

