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

#ifndef UMS_SRSS_H_
#define UMS_SSRS_H_

#include "system_common.h"

#include "ums_common.h"
#include "ums_cat.h"
#include "ums_srs_callbacks.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_SERVER SRS server
 * @ingroup UMS_INTERNAL
 *
 * Implements SRS server functionality called by the UMS SRS interface layer.
 */

/** @addtogroup UMS_SRS_SERVER
 * @{
 */

/* forward declarations */
struct UMS_BM_Callbacks;
struct UMS_CAT_Callbacks;

/** record schedule id type */
struct rec_sch_id {
    bool signup;
    uint32_t id;
    uint32_t cancel_option;
};

/** Initialise resources required for the SRS server.
 *
 * @retval #UMS_STATUS_OK - SRS server initialised.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_Init(void);

/** Free resources used by SRS server.
 *
 * @retval #UMS_STATUS_OK - Resources freed.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_Term(void);

/** Start the SRS server.
 *
 * @retval #UMS_STATUS_OK - SRS server started.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_Start(void);

/** Stop the SRS server.
 *
 * @retval #UMS_STATUS_OK - SRS server stopped.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_Stop(void);

/** Sets the Booking Manager callbacks.
 *
 *  @param[in] bm_cbs - Booking Manager callbacks.
 */
void UMS_SRSS_SetBMCallbacks(const struct UMS_BM_Callbacks *bm_cbs);

/** Sets the Catalogue callbacks.
 *
 *  @param[in] cat_cbs - Catalogue callbacks.
 */
void UMS_SRSS_SetCATCallbacks(const struct UMS_CAT_Callbacks *cat_cbs);

/** Sets the prefix associated with the CDS services container.
 *
 * @param[in] services_cds_prefix - prefix associated with the CDS services container.
 */
void UMS_SRSS_SetServicesCDSPrefix(const UMS_String services_cds_prefix);

/** Sets the prefix associated with the CDS EPG container.
 *
 * @param[in] epg_cds_prefix - prefix associated with the CDS EPG container.
 */
void UMS_SRSS_SetEpgCDSPrefix(const UMS_String epg_cds_prefix);

/** Sets the prefix associated with the CDS bookings container.
 *
 * @param[in] bookings_cds_prefix - prefix associated with the CDS bookings container.
 */
void UMS_SRSS_SetBookingsCDSPrefix(const UMS_String bookings_cds_prefix);

/** Sets the prefix associated with the CDS review buffer container.
 *
 * @param[in] review_buff_cds_prefix - prefix associated with the CDS review buffer container.
 */
void UMS_SRSS_SetReviewBuffCDSPrefix(const UMS_String review_buff_cds_prefix);

/** Sets the CDS properties based on the configured containers.
 *
 *  @param[in] epg_container_id - EPG container id.
 *  @param[in] services_container_id - Services container id.
 *  @param[in] bookings_container_id - Bookings container id.
 *  @param[in] review_buffer_container_id - Review buffer container id.
 *
 *  When terminating SRS, all properties must be cleared (to release memory)
 *  by calling with all container ids set to #UMS_CDS_INVALID_CONTAINER_ID.
 *
 *  @retval #UMS_STATUS_OK - Successfully set CDS properties.
 *
 *  @retval #UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_SetCDSProps(uint32_t epg_container_id,
                                   uint32_t services_container_id,
                                   uint32_t bookings_container_id,
                                   uint32_t review_buffer_container_id);

/** @brief Returns an SRS RecordTaskID for the specified booking.
 *
 *  @param[in] booking_id - booking id to be used to construct RecordTaskID.
 *  @param[out] srs_obj_id_buff - buffer to write RecordTaskID into. Must be
 *                                at least of size #UMS_SRS_OBJ_ID_BUFF_LEN.
 *  @param[in] srs_obj_id_buff_len - size of buffer.
 *  @retval #UMS_STATUS_OK
 *  @retval #UMS_STATUS_INVALID_PARAMETER
 *
 *  This function returns a RecordTaskID suitable for inclusion in a CDS
 *  upnp:srsRecordTaskID property.
 */
SYSTEM_STATUS UMS_SRSS_GetRecordTaskID(uint32_t booking_id,
                                       char *srs_obj_id_buff,
                                       uint32_t srs_obj_id_buff_len);

/** @brief Returns an SRS RecordScheduleID for the specified booking or signup.
 *
 *  @param[in] record_id - booking or signup id to be used to construct RecordScheduleID.
 *  @param[in] is_signup_id - true if \p record_id is a signup id.
 *                            false if \p record_id is a booking id.
 *  @param[out] srs_obj_id_buff - buffer to write RecordScheduleID into. Must be
 *                                at least of size #UMS_SRS_OBJ_ID_BUFF_LEN.
 *  @param[in] srs_obj_id_buff_len - size of buffer.
 *  @retval #UMS_STATUS_OK
 *  @retval #UMS_STATUS_INVALID_PARAMETER
 *
 *  This function returns a RecordScheduleID suitable for inclusion in a CDS
 *  upnp:srsRecordScheduleID property.
 */
SYSTEM_STATUS UMS_SRSS_GetRecordScheduleID(uint32_t record_id,
                                           bool is_signup_id,
                                           char *srs_obj_id_buff,
                                           uint32_t srs_obj_id_buff_len);


/** @brief Parses an SRS RecordScheduleID and returns the booking id or signup id.
 *
 *  @param[in]  rec_sched_id - RecordScheduleID string.
 *  @param[out] sch_id - pointer to structure having the booking id and
                         the boolean to say whether its a booking or a signup
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_INVALID_PARAMETER
 *  @retval #UMS_SRS_STATUS_FAILED
 */

SYSTEM_STATUS UMS_SRSS_ParseRecordScheduleID(const UMS_String rec_sched_id,
                                             struct rec_sch_id *sch_id);

/** @brief Parses an SRS RecordTaskID and returns the booking id
 *
 *  @param[in]  object_id - SRS RecordTaskID string
 *  @param[out] booking_id - booking id
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_INVALID_PARAMETER
 *  @retval #UMS_SRS_STATUS_FAILED
 */

SYSTEM_STATUS UMS_SRSS_ParseRecordTaskID(const UMS_String object_id,
                                         uint32_t *booking_id);

/** Called after booking has been completed.
 *  @param[in] upnp_error_code - result of booking.
 *  @param[in] priv - UMS private data supplied in the original booking call.
 *  @param[in] booking_id - associated booking.
 */
void UMS_SRSS_BookingComplete(uint32_t upnp_error_code,
                              void *priv,
                              uint32_t booking_id);

/** Called after a booking action e.g. remove booking, resume recording etc.
 *  has completed.
 *
 *  @param[in] upnp_error_code - result of action.
 *  @param[in] priv - UMS private data supplied in the original BM call.
 */
void UMS_SRSS_BMActionComplete(uint32_t upnp_error_code,
                               void *priv);

/** Called when new signups are detected.
 *
 * @param[in] list - list of inserted signups.
 *
 * @param[in] n_signups - number of inserted signups.
 */
void UMS_SRSS_InsertSignups(UMS_CAT_LIST_HANDLE list, uint32_t n_signups);

/** Called when new bookings are detected.
 *
 * @param[in] list - list of inserted bookings.
 *
 * @param[in] n_bookings - number of inserted bookings.
 */
void UMS_SRSS_InsertBookings(UMS_CAT_LIST_HANDLE list, uint32_t n_bookings);

/** Called when modification to signups have been detected.
 *
 * @param[in] list - list of modified signups.
 *
 * @param[in] n_signups - number of modified signups.
 */
void UMS_SRSS_ModifySignups(UMS_CAT_LIST_HANDLE list, uint32_t n_signups);

/** Called when modifications to bookings are detected.
 *
 * @param[in] list - list of modified bookings.
 *
 * @param[in] n_bookings - number of modified bookings.
 */
void UMS_SRSS_ModifyBookings(UMS_CAT_LIST_HANDLE list, uint32_t n_bookings);

/** Called when a signups are deleted.
 *
 * @param[in] list - list of deleted signups.
 *
 * @param[in] n_signups - number of deleted signups.
 */
void UMS_SRSS_DeleteSignups(UMS_CAT_LIST_HANDLE list, uint32_t n_signups);

/** Called when a bookings are deleted.
 *
 * @param[in] list - list of deleted bookings.
 *
 * @param[in] n_bookings - number of deleted bookings.
 */
void UMS_SRSS_DeleteBookings(UMS_CAT_LIST_HANDLE list, uint32_t n_bookings);

/**  Registers a callback for asynchronous vendor (proprietary) action.
 *
 * @param [in] action_name - vendor action name.
 *
 * @param [in] priv - private data to be supplied in UMS_SRS_VendorAction() callback.
 *
 * @param [in] action_cb - callback to handle proprietary action.
 *
 * @retval #UMS_STATUS_OK
 *
 * @retval #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_SRS_SSM_RegisterVendorAction(const char *action_name,
                                               void *priv,
                                               UMS_SRS_VendorAction action_cb);

/** Sends the response to an asynchronous vendor (proprietary) action.
 *
 * @param [in] request_handle - from #UMS_SRS_VendorAction callback.
 *
 * @param [in] action_result - XML document containing action result.
 *
 * @param [in] upnp_error_code - upnp error code for action result.
 *
 * @retval #UMS_STATUS_OK
 *
 * @retval #UMS_STATUS_FAILED
 *
 */
SYSTEM_STATUS UMS_SRS_SSM_SendVendorActionResp(void *request_handle,
                                               SYSTEMUTIL_XML_Node_t action_result,
                                               int32_t upnp_error_code);

/** Used to inform UMS of the completion status of a SRS X_NDS_UpdateSchedule action
 *
 *  @param[in] upnp_error_code - appropriate upnp error code if failed.
 *  @param[in] ums_priv - UMS private data supplied in the original call UMS_CAT_UpdatableSchedule.
 *
 */

void UMS_SRSS_UpdateScheduleResp(uint32_t upnp_error_code,
                                 void *ums_priv);

/** @brief Parses an SRS RecordTaskIDs and get the list of booking ids
 *
 *  @param[in]  RecordTaskIDs - SRS RecordTaskID string
 *  @param[out] UMS_BM_RemoveSchedParams - num of bookings, list of booking ids(bookings_list).
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_INVALID_PARAMETER
 *  @retval #UMS_SRS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_SRSS_XNDSParseRecordTaskIDs(const UMS_String RecordTaskIDs,
                                              struct UMS_BM_RemoveSchedParams *remove_params);

/** @} */

/** @endcond */

#endif /* UMS_SRSS_H_ */

