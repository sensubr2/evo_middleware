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

#ifndef UMS_SRS_SSM_H_
#define UMS_SRS_SSM_H_

#include "system_common.h"
#include "systemutil_xml.h"
#include "ssm_upnp.h"
#include "ums_common.h"



/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_SSM SSM_UPNP wrapper for SRS
 * @ingroup UMS_SRS_SERVER
 *
 * Wraps all interaction between UMS SRS and SSM_UPNP.
 *
 * Specifically it takes care of:
 *
 *   - initialisation and termination of the library (taking care of
 *   the appropriate handles).
 *
 *   - Enabling and disabling of the SRS service via UPNP.
 *
 *   - Invoking UPNP actions.
 *
 *   - Queuing all asynchronous responses with the SRS thread.
 *
 *   - Handling LastChange state variable updates.
 */

/** @addtogroup UMS_SRS_SSM
 * @{
 */

/* Forward declarations */
struct ums_srsssm_action;

/** Initialises SSM_UPNP and creates the SRS service.
 *
 * @retval #UMS_STATUS_OK SSM started and SRS service created successfully.
 *
 * @retval #UMS_STATUS_FAILED SSM failed to start.
 */
SYSTEM_STATUS UMS_SRSS_SSM_Init(void);

/** Destroys the SRS service and terminates SSM_UPNP.
 *
 * @pre If #UMS_SRSS_SSM_Start has been called then #UMS_SRSS_SSM_Stop must be
 * called first before calling this.
 *
 * @retval #UMS_STATUS_OK SRS service destroyed and SSM terminated successfully.
 *
 * @retval #UMS_STATUS_FAILED Failed to destroy SRS service and terminate SSM.
 */
SYSTEM_STATUS UMS_SRSS_SSM_Term(void);

/** Enables the SRS service.
 *
 * @pre #UMS_SRSS_SSM_Init must have been called first.
 *
 * @retval #UMS_STATUS_OK SRS service successfully enabled.
 *
 * @retval #UMS_STATUS_FAILED Failed to enable SRS service.
 */
SYSTEM_STATUS UMS_SRSS_SSM_Start(void);

/** Disables the SRS service.
 *
 * @retval #UMS_STATUS_OK SRS service successfully disabled.
 *
 * @retval #UMS_STATUS_FAILED Failed to disable the SRS service.
 */
SYSTEM_STATUS UMS_SRSS_SSM_Stop(void);

/** Send action result in response to an asynchronous request.
 *
 * @param[in] handle - handle of original action request.
 *
 * @param[in] response - action result XML node.
 *
 * @param[in] error_code - UPNP error code.
 *
 * @retval #UMS_STATUS_OK Response successfully sent.
 *
 * @retval #UMS_STATUS_FAILED Failed to send response.
 */
SYSTEM_STATUS UMS_SRSS_SSM_SendResponse(struct ums_srsssm_action *handle,
                                        SYSTEMUTIL_XML_Node_t response,
                                        int32_t error_code);

/** Update the values of the individual evented state variables.
 *
 * @param[in] num_variables - number of variables to set.
 *
 * @param[in] names - array of pointers to name strings.
 * @param[in] values - arrau of pointers to value strings.
 *
 * @retval #UMS_STATUS_OK Successfully updated state variables.
 *
 * @retval #UMS_STATUS_FAILED Failed to update state variables.
 */
SYSTEM_STATUS UMS_SRSS_SSM_UpdateStateVars(size_t num_variables,
                                           const char **names,
                                           const char **values);

/** Retrieve the UUID of the device the SRS service is running on.
 *
 * @param[out] uuid - device uuid.
 *
 * @retval #UMS_STATUS_OK - successfully returned uuid.
 *
 * @retval #UMS_STATUS_FAILED - failed to return uuid.
 */
SYSTEM_STATUS UMS_SRSS_SSM_GetUUID(UMS_String *uuid);

/** Invoke SRS action handler.
 *
 * Event handler called within the context of the SRSS thread.
 *
 * @param[in] payload - action payload.
 */
void UMS_SRSS_SSM_ThreadedAction(const void *payload);

/** @} */

/** @endcond */

#endif /* UMS_SRS_SSM_H_ */

