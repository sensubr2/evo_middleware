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

#ifndef UMS_SRS_CONFLICTS_H_
#define UMS_SRS_CONFLICTS_H_

#include "systemutil_xml.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_CONFLICT_RES_ACTIONS SRS Conflict Resolution Actions
 *
 * @ingroup UMS_SRS_SERVER
 *
 * This module implements the actions associated with SRS conflict resolution.
 */

/** @addtogroup UMS_SRS_CONFLICT_RES_ACTIONS
 * @{
 */

/* forward declaration */
struct ums_srsssm_action;

/** Get a list of record task conflicts.
 *
 * This will return a CSV of RecordTasks that conflict with the input
 * \<RecordTaskID\>.
 *
 * @param[in] handle - SRSS SSM wrapper handle.
 *
 * @param[in] request - GetRecordTaskConflicts XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_GetRTConflicts(struct ums_srsssm_action *handle,
                             SYSTEMUTIL_XML_Node_t request,
                             SYSTEMUTIL_XML_Node_t response);

/** Get a list of record task conflicts based on QueryType.
 *
 * This will return a CSV list of RecordTasks that conflict with the
 * input \<RecordTaskID\> and based on the input \<QueryType\>.
 *
 * @param[in] handle - SRSS SSM wrapper handle.
 *
 * @param[in] request - X_NDS_GetRecordTaskConflicts XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_XNDSGetRTConflicts(struct ums_srsssm_action *handle,
                                 SYSTEMUTIL_XML_Node_t request,
                                 SYSTEMUTIL_XML_Node_t response);

/** Get handle for a booking conflict resolution session.
 *
 * @param[in] handle - SRSS SSM wrapper handle.
 *
 * @param[in] request - X_NDS_GetBookingConflictSessionHandle XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_XNDSGetConflictSessHdl(struct ums_srsssm_action *handle,
                                     SYSTEMUTIL_XML_Node_t request,
                                     SYSTEMUTIL_XML_Node_t response);

/** Test booking conflict resolution.
 *
 * Test whether the removal of a particular set of RecordTasks will resolve the
 * conflict.
 *
 * @param[in] handle - SRSS SSM wrapper handle.
 *
 * @param[in] request - X_NDS_TestConflictResolution XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_XNDSTestConflictRes(struct ums_srsssm_action *handle,
                                  SYSTEMUTIL_XML_Node_t request,
                                  SYSTEMUTIL_XML_Node_t response);

/** Commit booking conflict resolution.
 *
 * Resolves the conflict as recorded in the current session.
 *
 * @param[in] handle - SRSS SSM wrapper handle.
 *
 * @param[in] request - X_NDS_CommitConflictResolution XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_XNDSCommitConflictRes(struct ums_srsssm_action *handle,
                                    SYSTEMUTIL_XML_Node_t request,
                                    SYSTEMUTIL_XML_Node_t response);

/** Ignore booking conflict.
 *
 * Closes the session without resolving the conflict.
 *
 * @param[in] handle - SRSS SSM wrapper handle.
 *
 * @param[in] request - X_NDS_IgnoreConflict XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_XNDSIgnoreConflictRes(struct ums_srsssm_action *handle,
                                    SYSTEMUTIL_XML_Node_t request,
                                    SYSTEMUTIL_XML_Node_t response);

/** [X_NDS_]GetRecordTaskConflicts response event handler called in response to
 *  UMS_BM_GetConflictsResponse().
 *
 * Event handler called within the context of the SRS thread.
 *
 * @param[in] payload - status response payload.
 */
void UMS_SRSS_GetRtConfRespHandler(const void *payload);

/** X_NDS_GetBookingConflictSessionHandle response event handler called in response to
 *  UMS_BM_GetSessionHdlResponse().
 *
 * Event handler called within the context of the SRS thread.
 *
 * @param[in] payload - status response payload.
 */
void UMS_SRSS_GetSessHdlRespHandler(const void *payload);


/** Common handler for processing X_NDS_TestConflictResolution and
 *  X_NDS_CommitConflictResolution responses provided by calls to
 *  UMS_BM_TestConflictResResponse() and UMS_BM_CommitConflictResResponse().
 *
 * Event handler called within the context of the SRS thread.
 *
 * @param[in] payload - status response payload.
 */
void UMS_SRSS_CnfResRespHandler(const void *payload);

/** X_NDS_IgnoreConflict response event handler called in response to
 *  UMS_BM_IgnoreConflictResponse().
 *
 * Event handler called within the context of the SRS thread.
 *
 * @param[in] payload - status response payload.
 */
void UMS_SRSS_IgnoreCnfRespHandler(const void *payload);

/** @} */

/** @endcond */

#endif /* UMS_SRS_CONFLICTS_H_*/

