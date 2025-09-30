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
 */

#ifndef CDS_ST_VARS_H_
#define CDS_ST_VARS_H_

#include <stdint.h>

#include "system_common.h"

#include "ums_cds_callbacks.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_ST_VARS CDS server state variables module
 * @ingroup UMS_CDS_SERVER
 */

/** @addtogroup UMS_CDS_ST_VARS
 * @{
 */

/** Allocs state variable storage.
 *
 * @param[in] max_num_st_vars - Maximum number of state variables.
 *
 * @retval UMS_STATUS_OK - Array allocated OK.
 * @retval UMS_STATUS_FAILED - Array allocation failed.
 */
SYSTEM_STATUS UMS_CDSS_STVAR_Init(uint32_t max_num_st_vars);

/** Frees state variable storage.
 */
void UMS_CDSS_STVAR_Term(void);

/** Register a state variable callback function.
 *
 * @param[in] name - State variable name
 * @param[in] priv - private data used in callback
 * @param[in] get_cb - Callback function to get variable
 * @param[in] free_cb - Callback function to free variable (may be NULL).
 * @param[in] update_cb - Callback function to update state variable in UMS
 *                        context.
 *
 * @retval UMS_STATUS_OK - State variable registered.
 * @retval UMS_STATUS_FAILED - State variable not registered.
 */
SYSTEM_STATUS UMS_CDSS_STVAR_registerStVar(const char *name,
                                           void *priv,
                                           UMS_CDS_GetStVar get_cb,
                                           UMS_CDS_FreeStVar free_cb,
                                           UMS_CDS_StVarUpdate update_cb);

/** Iterates through registered state variables and creates name/value arrays.
 *
 * @param[in] list_length - length of namesList and valuesList arrays.
 * @param[out] name_list - CDS state variable name list to be populated. Caller
 *                         owned array of character pointers, array length
 *                         indicated by \p list_length.
 * @param[out] value_list - CDS state variable value list to be populated.
 *                         Caller owned array of character pointers, array
 *                         length indicated by \p list_length.
 * @param[out] num_updated_vars - number of updated variables returned.
 *
 * @retval UMS_STATUS_OK - State variable values retrieved.
 * @retval UMS_STATUS_FAILED - State variable values retrieval failure.
 */
SYSTEM_STATUS UMS_CDSS_STVAR_getStateVarList(uint32_t list_length,
                                             char *name_list[],
                                             char *value_list[],
                                             uint32_t *num_updated_vars);

/** Iterates through state variable list, freeing all entries.
 *
 * @param[in] name_list - list of state variable names
 * @param[in] value_list - list of state variable values
 * @param[in] num_vars - number of state variables to free
 */
void UMS_CDSS_STVAR_freeStateVars(const char * const name_list[],
                                  char *value_list[],
                                  uint32_t num_vars);

/** Searches for and calls registered callback for atomically updating a State
 * Variable value.
 *
 * @param[in] name - state variable name.
 * @param[in] system_update_id - System Update ID at time of change.
 * @param[in] container_id - container ID associated with change (may be
 *              UMS_CDS_INVALID_CONTAINER_ID if not applicable).
 * @param[in] cont_update_id - Container Update ID that corresponds to change
 *               (0 if container_id == UMS_CDS_INVALID_CONTAINER_ID).
 * @param[in] up_priv - private data corresponding to update.
 *
 * @retval UMS_STATUS_OK - State variable value updated.
 * @retval UMS_STATUS_FAILED - State variable not recognised.
 */
SYSTEM_STATUS UMS_CDSS_STVAR_stateVarUpdated(const char *name,
                                             uint32_t system_update_id,
                                             uint32_t container_id,
                                             uint32_t cont_update_id,
                                             void *up_priv);

/** @} */

/** @endcond */

#endif /* CDS_ST_VARS_H_ */

