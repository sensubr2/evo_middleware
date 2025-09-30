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

#ifndef UMS_SRS_SIMPLE_H_
#define UMS_SRS_SIMPLE_H_

#include <stdint.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_common.h"
#include "ustring.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_SIMPLE_ACTIONS SRS Simple Actions
 *
 * @ingroup UMS_SRS_SERVER
 *
 * This module implements the actions that do not require any special
 * processing. This keeps the static data associated with these actions in a
 * single place.
 */

/** @addtogroup UMS_SRS_SIMPLE_ACTIONS
 * @{
 */

/* forward declaration */
struct ums_srsssm_action;

#define SRS_DT_REC_SCHED        U("A_ARG_TYPE_RecordSchedule")
#define SRS_DT_REC_SCHED_PARTS  U("A_ARG_TYPE_RecordScheduleParts")
#define SRS_DT_REC_TASK         U("A_ARG_TYPE_RecordTask")

/** Gets the Sort Capabilities.
 *
 * This is a synchronous action.
 *
 * @param[in] action_request - GetSortCapabilities XML request.
 *
 * @param[in] action_result - Response XML document.
 *
 * @param[out] error_code - UPnP error code. This will never be set to
 * NULL on input.
 */
void UMS_SRSS_GetSortCapabilities(SYSTEMUTIL_XML_Node_t action_request,
                                  SYSTEMUTIL_XML_Node_t action_result,
                                  int32_t *error_code);

/** Gets the Property List.
 *
 * This is a synchronous action.
 *
 * @param[in] action_request - GetPropertyList XML request.
 *
 * @param[in] action_result - Response XML document.
 *
 * @param[out] error_code - UPnP error code. This will never be set to
 * NULL on input.
 */
void UMS_SRSS_GetPropertyList(SYSTEMUTIL_XML_Node_t action_request,
                              SYSTEMUTIL_XML_Node_t action_result,
                              int32_t *error_code);

/** Gets the current State Update ID.
 *
 * This is an asynchronous action.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - GetStateUpdateID XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_GetStateUpdateID(struct ums_srsssm_action *handle,
                               SYSTEMUTIL_XML_Node_t request,
                               SYSTEMUTIL_XML_Node_t response);

/** Retrieve a CSV list of all SRS supported properties for a particular data
 *  type.
 *
 * @param[in] data_type - See list of SRS_DT_* defines above.
 *
 * @return The complete property list for the data type.
 *
 */
UMS_String UMS_SRSS_GetSupportedProperties(const UMS_String data_type);

/** Retrieve an array of supported namespaces for a particular data type.
 *
 * @param[in] data_type - See list of SRS_DT_* defines above.
 *
 * @param[out] num_ns - number of entries in namespace array.
 *
 * @param[out] ns - array of supported namespaces.
 *
 * @retval #UMS_STATUS_OK - bit arrays freed.
 *
 * @retval #UMS_STATUS_FAILED - failed to free bit arrays.
 *
 */
SYSTEM_STATUS UMS_SRSS_GetSupportedNamespaces(const UMS_String data_type,
                                              uint32_t *num_ns,
                                              const UMS_String *ns[]);


/** @} */

/** @endcond */

#endif /* UMS_SRS_SIMPLE_H_ */
