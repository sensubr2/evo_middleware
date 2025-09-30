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

#ifndef UMS_SRS_BOOK_H_
#define UMS_SRS_BOOK_H_

#include "systemutil_xml.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_BOOKING_ACTIONS SRS Booking Actions
 *
 * @ingroup UMS_SRS_SERVER
 *
 * This module implements the actions related to bookings. It parses the
 * received XML request containing a RecordSchedule action and then makes the
 * appropriate Booking Manager calls.
 */

/** @addtogroup UMS_SRS_BOOKING_ACTIONS
 * @{
 */

/* forward declaration */
struct ums_srsssm_action;

/** Creates a booking. Conflict resolution not supported.
 *
 * This parses the recordScheduleParts XML contained within \p request to
 * determine the booking type i.e. schedule, manual, programme code or series
 * link and then makes the booking via the Booking Manager.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - CreateRecordSchedule XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_CreateSchedule(struct ums_srsssm_action *handle,
                             SYSTEMUTIL_XML_Node_t request,
                             SYSTEMUTIL_XML_Node_t response);

/** Creates a booking. Conflict resolution supported.
 *
 * This parses the recordScheduleParts XML contained within \p request to
 * determine the booking type i.e. schedule, manual, programme code or series
 * link and then makes the booking via the Booking Manager.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - X_NDS_CreateRecordSchedule XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_XNDSCreateSchedule(struct ums_srsssm_action *handle,
                                 SYSTEMUTIL_XML_Node_t request,
                                 SYSTEMUTIL_XML_Node_t response);

/** Invoke booking response handler.
 *
 * Event handler called within the context of the SRS thread.
 *
 * @param[in] payload - booking response payload.
 */
void UMS_SRSS_BookingResponse(const void *payload);

/** Deletes a booking event or a signup series.
 *
 * This parses the RecordScheduleID contained within \p request to
 * determine the booking id and type, i.e. signup or event, and then takes
 * the appropriate action via the Booking Manager.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - DeleteRecordSchedule XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_DeleteSchedule(struct ums_srsssm_action *handle,
                             SYSTEMUTIL_XML_Node_t request,
                             SYSTEMUTIL_XML_Node_t response);

/** Deletes a list of booking event 
 *
 * This parses the CSV of Record Task ids contained within \p request to
 * determine the booking ids and then takes the appropriate action via
 * the Booking Manager.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - DeleteRecordSchedule XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_XNDSDeleteSchedule(struct ums_srsssm_action *handle,
                             SYSTEMUTIL_XML_Node_t request,
                             SYSTEMUTIL_XML_Node_t response);

/** Stops and saves a recording (pause).
 *
 * This parses the RecordTaskID contained within \p request to
 * determine the booking id and then takes the appropriate action via the
 * Booking Manager.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - DisableRecordTask XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_DisableRecordTask(struct ums_srsssm_action *handle,
                                SYSTEMUTIL_XML_Node_t request,
                                SYSTEMUTIL_XML_Node_t response);

/** Resumes a recording.
 *
 * This parses the RecordTaskID contained within \p request to
 * determine the booking id and then takes the appropriate action via the
 * Booking Manager.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - EnableRecordTask XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_EnableRecordTask(struct ums_srsssm_action *handle,
                               SYSTEMUTIL_XML_Node_t request,
                               SYSTEMUTIL_XML_Node_t response);

/** Unlinks a booking from a signup.
 *
 * This parses the RecordTaskID contained within \p request to
 * determine the booking id and then takes the appropriate action via the
 * Booking Manager.
 *
 * @param[in] handle - SRS SSM wrapper handle.
 *
 * @param[in] request - X_NDS_UnlinkRecordTask XML request.
 *
 * @param[in] response - Response XML document.
 */
void UMS_SRSS_XNDSUnlinkRecordTask(struct ums_srsssm_action *handle,
                                   SYSTEMUTIL_XML_Node_t request,
                                   SYSTEMUTIL_XML_Node_t response);

/** Invoke status response handler.
 *
 * Event handler called within the context of the SRS thread.
 *
 * @param[in] payload - status response payload.
 */
void UMS_SRSS_StatusResponse(const void *payload);

/** @} */

/** @endcond */

#endif /* UMS_SRS_BOOK_H_ */
