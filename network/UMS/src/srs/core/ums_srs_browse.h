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
 */

#ifndef UMS_SRS_BROWSE_H_
#define UMS_SRS_BROWSE_H_

#include "systemutil_xml.h"

#include "system_common.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_BROWSE_ACTIONS SRS Browse Actions
 *
 * @ingroup UMS_SRS_SERVER
 *
 * This module implements the actions associated with SRS browsing.
 */

/** @addtogroup UMS_SRS_BROWSE_ACTIONS
 * @{
 */

/* forward declaration */
struct ums_srsssm_action;

/** Initialises resources needed for browse actions.
 *
 * @retval #UMS_STATUS_OK Successfully initialised.
 *
 * @retval #UMS_STATUS_FAILED Failed to initialise.
 */
SYSTEM_STATUS UMS_SRSS_Browse_Init(void);

/** Frees resources needed for browse actions.
 *
 * @retval #UMS_STATUS_OK Successfully freed resources.
 *
 * @retval #UMS_STATUS_FAILED Failed to free resources.
 */
SYSTEM_STATUS UMS_SRSS_Browse_Term(void);

/** Updates the properties (SRS & CDS) that are supported for browsing.
 *  Should be called if CDS containers have been configured so that the
 *  CDS properties get added.
 *
 *  @retval #UMS_STATUS_OK Successfully updated properties.
 *
 *  @retval #UMS_STATUS_FAILED Failed to update properties.
 */
SYSTEM_STATUS UMS_SRSS_Browse_UpdateProps(void);

/** Set the string identifier for the locator types.
 *
 * @param[in] d - String representing the locator types.
 */
void UMS_SRSS_Browse_SetLocatorType(const UMS_String d);

/** Set the string identifier for program code type.
 *
 * @param[in] d - String representing the program code type.
 */
void UMS_SRSS_Browse_SetProgCodeType(const UMS_String d);

/** Set the string identifier for the series ID type.
 *
 * @param[in] d - String representing the series ID type.
 */
void UMS_SRSS_Browse_SetSeriesType(const UMS_String d);

/** Set the string identifier for the Push ID type.
 *
 * @param[in] d - String representing the Push ID type.
 */
void UMS_SRSS_Browse_SetPushType(const UMS_String d);

/** Set the string identifier for the desiredRecordQuality type.
 *
 * @param[in] d - String representing the desiredRecordQuality type.
 */
void UMS_SRSS_Browse_SetRecQualityType(const UMS_String d);

/** Gets a single instance of a RecordTask.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - GetRecordTask XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_GetTask(struct ums_srsssm_action *handle,
                      SYSTEMUTIL_XML_Node_t request,
                      SYSTEMUTIL_XML_Node_t response);

/** Browses the RecordTasks.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - BrowseRecordTasks XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_BrowseTasks(struct ums_srsssm_action *handle,
                          SYSTEMUTIL_XML_Node_t request,
                          SYSTEMUTIL_XML_Node_t response);

/** Gets a single instance of a RecordSchedule.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - GetRecordSchedule XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_GetSchedule(struct ums_srsssm_action *handle,
                          SYSTEMUTIL_XML_Node_t request,
                          SYSTEMUTIL_XML_Node_t response);

/** Browses the RecordSchedules.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - BrowseRecordSchedules XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_BrowseSchedules(struct ums_srsssm_action *handle,
                              SYSTEMUTIL_XML_Node_t request,
                              SYSTEMUTIL_XML_Node_t response);


/** Gets the list of SRS properties that are supported in X_NDS_UpdateSchedule action
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - BrowseRecordSchedules XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_XNDSGetUpdatableProps(struct ums_srsssm_action *handle,
                                    SYSTEMUTIL_XML_Node_t request,
                                    SYSTEMUTIL_XML_Node_t response);

/** Updates the schedule properties
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - BrowseRecordSchedules XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_XNDSUpdateSchedule(struct ums_srsssm_action *handle,
                                 SYSTEMUTIL_XML_Node_t request,
                                 SYSTEMUTIL_XML_Node_t response);

/** @} */

/** @endcond */

#endif /* UMS_SRS_BROWSE_H_ */





