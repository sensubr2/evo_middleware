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

#ifndef UMS_BM_H_
#define UMS_BM_H_

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemlocator.h"
#include "systemtime.h"

#include "ums_if_id.h"
#include "ums_common.h"



/** @defgroup UMS_BM SRS Booking Manager Interface
 *  @ingroup UMS_SRS
 *
 * Specifically it takes care of
 *
 *   - Initialisation and termination of the BM interface.
 *
 *   - Starting and stopping of BM session.
 *
 *   - Providing a callback interface to allow UMS SRS to create bookings by
 *     programme instance locator, manual bookings, series link bookings and
 *     review buffer bookings.
 *
 * This interface should be initialised via UMS_BM_Init() and the callbacks
 * registered via UMS_BM_RegisterCallbacks(). This should be performed before
 * the SRS service is started.
 */

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup UMS_BM
 * @{
 */


/** @brief Macro for constructing return status. */
#define UMS_BM_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(UMS_COMP_ID, UMS_MAKE_IF_ID(UMS_BM_IF_ID), \
                                 (severity), (status))

/** @brief Generic success */
#define UMS_BM_STATUS_OK UMS_BM_STATUS(0u, SEVERITY_NONE)

/** @brief Generic failure, unknown reason. */
#define UMS_BM_STATUS_FAILED UMS_BM_STATUS(1u, SEVERITY_SEVERE)

/** @brief Invalid input parameter passed into API (null pointer, array index
 * out of range, size too large)
 */
#define UMS_BM_STATUS_INVALID_PARAMETER UMS_BM_STATUS(2u, SEVERITY_SEVERE)

/** @brief Conflict session is invalid or no longer exists. */
#define UMS_BM_STATUS_NO_SUCH_SESSION UMS_BM_STATUS(3u, SEVERITY_SEVERE)

/** @brief Conflict is unresolved. */
#define UMS_BM_STATUS_CONFLICT_UNRES UMS_BM_STATUS(4u, SEVERITY_SEVERE)

/** @brief Conflict has already been resolved. */
#define UMS_BM_STATUS_CONFLICT_DNE UMS_BM_STATUS(5u, SEVERITY_SEVERE)

/** @brief Defines the type of booking. */
enum UMS_BM_BookingType
{
    UMS_BM_BOOKING_TYPE_UNDEF = 0,
    UMS_BM_BOOKING_TYPE_RECORD,
    UMS_BM_BOOKING_TYPE_REMIND,
    UMS_BM_BOOKING_TYPE_LASTVALUE
};

/** @brief Defines the frequency of a booking. */
enum UMS_BM_Freq {
    UMS_BM_FREQ_UNDEF,
    UMS_BM_FREQ_DAILY,
    UMS_BM_FREQ_WEEKLY,
    UMS_BM_FREQ_ANNUALLY,
    UMS_BM_FREQ_ONCE,
    UMS_BM_FREQ_LASTVALUE
};

/** @brief Defines the type of conflict query that can be made. */
enum UMS_BM_CNF_QUERY_TYPE
{
    UMS_BM_CNF_QUERY_UNDEF,
    /** Returns all bookings that overlap with the specified booking. */
    UMS_BM_CNF_QUERY_TUNER_BOOKING_CONFLICTING,
    /** Returns a subset of all the bookings that overlap with the
     *  specified booking, that if deleted would resolve the conflict. */
    UMS_BM_CNF_QUERY_TUNER_BOOKING_RESOLUTION,
    UMS_BM_CNF_LASTVALUE
};

/** @brief Defines type of tuner action to be added to LastConflictChange document,
 *  either booking time (XX_BT_XX) or imminent (XX_IMM_XX) conflict. */
enum UMS_BM_LCC_TUNER_ACTION
{
    UMS_BM_LCC_TUNER_UNDEF,
    UMS_BM_LCC_TUNER_BT_ADD,
    UMS_BM_LCC_TUNER_BT_UPD,
    UMS_BM_LCC_TUNER_BT_REM,
    UMS_BM_LCC_TUNER_IMM_ADD,
    UMS_BM_LCC_TUNER_IMM_UPD,
    UMS_BM_LCC_TUNER_IMM_REM,
    UMS_BM_LCC_TUNER_LASTVALUE
};

/* Defines the day(s) for the booking. To be used with the day member of
 * UMS_BM_Mdate. Bits can be ORed together if the booking refers to multiple days.
 */
#define UMS_BM_DAY_UNDEF     0x00u
#define UMS_BM_DAY_MON       0x01u
#define UMS_BM_DAY_TUE       0x02u
#define UMS_BM_DAY_WED       0x04u
#define UMS_BM_DAY_THU       0x08u
#define UMS_BM_DAY_FRI       0x10u
#define UMS_BM_DAY_SAT       0x20u
#define UMS_BM_DAY_SUN       0x40u
#define UMS_BM_DAY_MON_FRI   0x1Fu
#define UMS_BM_DAY_MON_SAT   0x3Fu
#define UMS_BM_DAY_MAX_DAYS  0x7Fu

/** @brief Defines a multiple-date. It represents the date/time formats
 *  specified in Appendix D.2 of the SRS specification. For example, it can be
 *  used to specify: make a recording at 13:00, weekly on Mon, Wed and Fri.
 *
 *  \p days is only valid when \p freq is #UMS_BM_FREQ_WEEKLY. It defines the
 *  days of the week by OR'ing the values of UMS_BM_DAY_XXX.
 */
struct UMS_BM_Mdate
{
    SYSTEMTIME_TIMEDATE time;
    uint8_t  days;
    enum UMS_BM_Freq freq;
};

/** @brief Defines parameters that can limit the number of recordings made for
 *  manually recurring bookings and series link bookings.
 *
 *  \p max_num_recordings will be set to 0 if there is no limit.
 *  \p active_period_start and /p active_period_end define the time period
 *  between which recordings can be made.
 *  \p active_period_start will be 0 if there is no start date/time specified.
 *  \p active_period_end will be 0 if there is no end date/time specified.
 */
struct UMS_BM_RecLimits
{
     uint32_t max_num_recordings;
     SYSTEMTIME_TIMEDATE active_period_start;
     SYSTEMTIME_TIMEDATE active_period_end;
};

/** @brief Defines parameters that are passed in the \p UMS_BM_BookBySched() callback to client
 *
 *  \p prog_loc - programme locator identifying programme to be booked.
 *  \p booking_type - record or reminder.
 *  \p conflict_res_supported - true if IP client supports conflict resolution.
 *  \p desired_rec_quality - Desired record quality if specified shall contain the transcoding
 *                           profile information used for transcoding the booked content.
 *                           Shall be set to NULL if desiredRecordQuality is not specified in the request
 */
struct UMS_BM_BookSchedParams
{
    SYSTEMLOCATOR_Handle prog_loc;
    enum UMS_BM_BookingType booking_type;
    bool conflict_res_supported;
    const UMS_String desired_rec_quality;
};

/** @brief Defines parameters that are passed in the \p UMS_BM_remove_booking() callback to client
 *
 *  \p num_bookings - number of bookings.
 *  \p bookings_list - Update list of booking ids.
 */
struct UMS_BM_RemoveSchedParams
{
    uint16_t num_bookings;
    uint32_t *booking_id_list;
};

/** @brief Defines parameters that are passed in the \p UMS_BM_BookByTime() callback to client
 *
 *  \p ch_loc - identifies channel to record.
 *  \p mdate - identifies start time and frequency of recording.
 *  \p duration - duration of recording in seconds.
 *  \p recording_limits - limits number of recordings for recurring booking.
 *  \p title - booking title.
 *  \p booking_type - record or reminder.
 *  \p conflict_res_supported - true if IP client supports conflict resolution.
 *  \p desired_rec_quality - Desired record quality if specified shall contain the transcoding
 *                           profile information used for transcoding the booked content.
 *                           Shall be set to NULL if desiredRecordQuality is not
 *                           specified in the request
 */
struct UMS_BM_BookTimeParams
{
    SYSTEMLOCATOR_Handle ch_loc;
    const struct UMS_BM_Mdate *mdate;
    uint32_t duration;
    const struct UMS_BM_RecLimits *recording_limits;
    const UMS_String title;
    enum UMS_BM_BookingType booking_type;
    bool conflict_res_supported;
    const UMS_String desired_rec_quality;
};

/** @brief Defines parameters that are passed in the \p UMS_BM_BookReviewBuffer() callback to client
 *
 *  \p rb_loc - identifies review buffer to record.
 *  \p conflict_res_supported - true if IP client supports conflict resolution.
 *  \p desired_rec_quality - Desired record quality if specified shall contain the transcoding
 *                           profile information used for transcoding the booked content.
 *                           Shall be set to NULL if desiredRecordQuality is not specified in the request
 */
struct UMS_BM_BookReviewBuffParams
{
    SYSTEMLOCATOR_Handle rb_loc;
    bool conflict_res_supported;
    const UMS_String desired_rec_quality;
};

/** @brief Defines parameters that are passed in the \p UMS_BM_BookByProgramCode() callback to client
 *
 *  \p prog_code - programme code that identifies content to be booked.
*   \p conflict_res_supported - true if IP client supports conflict resolution.
 *  \p desired_rec_quality - Desired record quality if specified shall contain the transcoding
 *                           profile information used for transcoding the booked content.
 *                           Shall be set to NULL if desiredRecordQuality is not specified in the request
 */
struct UMS_BM_BookProgCodeParams
{
    const UMS_String prog_code;
    bool conflict_res_supported;
    const UMS_String desired_rec_quality;
    const UMS_String offer_id;
};

/** @brief Defines parameters that are passed in the \p UMS_BM_BookSeries() callback to client
 *
 *  \p series_id - series ID to be booked.
 *  \p booking_id - existing booking to convert to series link.
 *  \p recording_limits - limits number of recordings.
 *  \p conflict_res_supported - true if IP client supports conflict resolution.
 *  \p desired_rec_quality - Desired record quality if specified shall contain the transcoding
 *                           profile information used for transcoding the booked content.
 *                           Shall be set to NULL if desiredRecordQuality is not specified in the request
 */
struct UMS_BM_BookSeriesParams
{
    uint32_t series_id;
    uint32_t booking_id;
    const struct UMS_BM_RecLimits *recording_limits;
    bool conflict_res_supported;
    const UMS_String desired_rec_quality;
};

/** @brief Starts a Booking Manager session.
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *
 *
 * Can be NULL if the external Booking Manager has no concept of a session.
 */
typedef SYSTEM_STATUS (*UMS_BM_StartSession)(void);

/** @brief Stops a Booking Manager session.
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *
 *
 *  Can be NULL if the external Booking Manager has no concept of a session.
 */
typedef SYSTEM_STATUS (*UMS_BM_StopSession)(void);

/** @brief Create a booking based on a programme instance locator.
 *  @param[in] booking_params - booking request parameters
 *  @param[in] priv - UMS private data to be passed back in UMS_BM_BookingComplete().
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *  @retval #UMS_BM_STATUS_INVALID_PARAMETER
 *  @post UMS keeps ownership of \p prog_loc in \p booking_params after the call and is responsible
 *        for freeing it.
 *
 *
 *  This is a non blocking method.
 *
 *  This is part of an asynchronous booking interface. UMS calls this function
 *  to make a booking based on a programme locator. When the booking has been
 *  completed sucessfully or otherwise UMS_BM_BookingComplete() \b MUST be called
 *  passing in \p priv to inform UMS that the booking process has completed.
 *
 *  If \p conflict_res_supported in \p booking_params is false then this means that the IP client does
 *  not support conflict resolution (CreateRecordSchedule action). If the booking
 *  causes a conflict or if a purchase is required then BM should return failure.
 *  If \p conflict_res_supported in \p booking_params is true then this means that the IP client does
 *  support conflict resolution (X_NDS_CreateRecordSchedule action). The BM can
 *  create an uncommitted booking and the IP client can then resolve the conflict.
 *
 *  Set this to NULL if this type of booking is not supported.
 */
typedef SYSTEM_STATUS (*UMS_BM_BookBySched)(const struct UMS_BM_BookSchedParams *booking_params,
                                            void *priv);

/** @brief Create a manual booking based on time (and recurrence).
 *  @param[in] booking_params - booking request parameters
 *  @param[in] priv - UMS private data to be passed back in UMS_BM_BookingComplete().
 *  @post UMS keeps ownership of \p ch_loc in \p booking_params after the call and is responsible for
 *  freeing it.
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *  @retval #UMS_BM_STATUS_INVALID_PARAMETER
 *
 *
 *  This is a non blocking method.
 *
 *  This is part of an asynchronous booking interface. UMS calls this function
 *  to make a booking based on time and recurrence. When the booking has been
 *  completed sucessfully or otherwise UMS_BM_BookingComplete() \b MUST be called
 *  passing in \p priv to inform UMS that the booking process has completed.
 *
 *  In the \p booking_params parameter,
 *  except for one-off (#UMS_BM_FREQ_ONCE) bookings, when \p mdate is used to
 *  make the initial booking, the booking time should be set to the next occurence
 *  in the future (or now).
 *
 *  If recording limits have been specified and recording limits are not supported
 *  then the booking should fail and UMS_BM_BookingComplete() should be called
 *  with a failure UPnP error code.
 *
 *  In \p mdate, the freq member will be set to one of the following values:
 *  #UMS_BM_FREQ_DAILY, #UMS_BM_FREQ_WEEKLY, #UMS_BM_FREQ_ANNUALLY,
 *  #UMS_BM_FREQ_ONCE.
 *
 *  If \p conflict_res_supported in \p booking_params is false then this means that the IP client does
 *  not support conflict resolution (CreateRecordSchedule action). If the booking
 *  causes a conflict or if a purchase is required then BM should return failure.
 *  If \p conflict_res_supported in \p booking_params is true then this means that the IP client does
 *  support conflict resolution (X_NDS_CreateRecordSchedule action). The BM can
 *  create an uncommitted booking and the IP client can then resolve the conflict.
 *
 *  Set this to NULL if this type of booking is not supported.
 */
typedef SYSTEM_STATUS (*UMS_BM_BookByTime)(const struct UMS_BM_BookTimeParams *booking_params,
                                           void *priv);

/** @brief Book a review buffer for recording.
 *  @param[in] booking_params - booking request parameters
 *  @param[in] priv - UMS private data to be passed back in UMS_BM_BookingComplete().
 *  @post UMS keeps ownership of \p rb_loc in \p booking_params after the call and is responsible for
 *  freeing it.
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *  @retval #UMS_BM_STATUS_INVALID_PARAMETER
 *
 *
 *  This is a non blocking method.
 *
 *  This is part of an asynchronous booking interface. UMS calls this function
 *  to make a book a review buffer for recording. When the booking has been
 *  completed sucessfully or otherwise UMS_BM_BookingComplete() \b MUST be called
 *  passing in \p priv to inform UMS that the booking process has completed.
 *
 *  If \p conflict_res_supported in \p booking_params is false then this means that the IP client does
 *  not support conflict resolution (CreateRecordSchedule action). If the booking
 *  causes a conflict or if a purchase is required then BM should return failure.
 *  If \p conflict_res_supported in \p booking_params is true then this means that the IP client does
 *  support conflict resolution (X_NDS_CreateRecordSchedule action). The BM can
 *  create an uncommitted booking and the IP client can then resolve the conflict.
 *
 *  Set this to NULL if this type of booking is not supported.
 */
typedef SYSTEM_STATUS (*UMS_BM_BookReviewBuffer)(const struct UMS_BM_BookReviewBuffParams *booking_params,
                                                 void *priv);

/** @brief Create a booking by program code.
 *  @param[in] booking_params - booking request parameters
 *  @param[in] priv - UMS private data to be passed back in UMS_BM_BookingComplete().
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *  @retval #UMS_BM_STATUS_INVALID_PARAMETER
 *
 *
 *  This is a non blocking method.
 *
 *  This is part of an asynchronous booking interface. UMS calls this function
 *  to make a booking based on a programme code. When the booking has been
 *  completed sucessfully or otherwise UMS_BM_BookingComplete() \b MUST be called
 *  passing in \p priv to inform UMS that the booking process has completed.
 *
 *  If \p conflict_res_supported in \p booking_params is false then this means that the IP client does
 *  not support conflict resolution (CreateRecordSchedule action). If the booking
 *  causes a conflict or if a purchase is required then BM should return failure.
 *  If \p conflict_res_supported in \p booking_params is true then this means that the IP client does
 *  support conflict resolution (X_NDS_CreateRecordSchedule action). The BM can
 *  create an uncommitted booking and the IP client can then resolve the conflict.
 *
 *  Set this to NULL if this type of booking is not supported.
 */
typedef SYSTEM_STATUS (*UMS_BM_BookByProgramCode)(const struct UMS_BM_BookProgCodeParams *booking_params,
                                                  void *priv);


/** @brief Create a series link booking.
 *  @param[in] booking_params - booking request parameters
 *  @param[in] priv - UMS private data to be passed back in UMS_BM_SeriesLinkComplete().
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *  @post #UMS_BM_SeriesLinkComplete \b MUST always be called to inform UMS of the
 *  completion status.
 *
 *  This is a non blocking method.
 *
 *  In the \p booking_params parameter,
 *  some Booking Managers require an existing booking in order to create the
 *  series link, hence the \p booking_id parameter. However, if the
 *  Booking Manager only requires the series id then \p booking_id can be
 *  ignored.
 *
 *  When the booking has been completed sucessfully or otherwise
 *  UMS_BM_SeriesLinkComplete() \b MUST be called passing in \p priv to inform UMS
 *  that the booking process has completed.
 *
 *  If the specified booking does not exist then a UPnP error of 713
 *  (No such recordTask ID) should be returned via UMS_BM_SeriesLinkComplete().
 *
 *  If recording limits have been specified and recording limits are not supported
 *  then the booking should fail and UMS_BM_SeriesLinkComplete() should be called
 *  with a failure UPnP error code.
 *
 *  If \p conflict_res_supported in \p booking_params is false then this means that the IP client does
 *  not support conflict resolution (CreateRecordSchedule action). If the booking
 *  causes a conflict or if a purchase is required then BM should return failure.
 *  If \p conflict_res_supported in \p booking_params is true then this means that the IP client does
 *  support conflict resolution (X_NDS_CreateRecordSchedule action). The BM can
 *  create an uncommitted booking and the IP client can then resolve the conflict.
 *
 *  Set this to NULL if this type of booking is not supported.
 */
typedef SYSTEM_STATUS (*UMS_BM_BookSeries)(const struct UMS_BM_BookSeriesParams *booking_params,
                                           void *priv);

/** @brief This will remove a booked programme.
  * @param[in] remove_params struct has num_bookings & list of booking_ids-to be removed.
  * @param[in] priv - UMS private data to be passed back in UMS_BM_ActionComplete().
  * @retval #UMS_BM_STATUS_OK
  * @retval #UMS_BM_STATUS_FAILED
  *
  *
  * This is a non blocking method.
  *
  * When the booking has been removed sucessfully or otherwise UMS_BM_ActionComplete()
  * \b MUST be called passing in \p priv to inform UMS that the action has completed.
  * If the specified booking does not exist then a UPnP error of 713
  * (No such recordTask ID) should be returned via UMS_BM_ActionComplete().
  */
typedef SYSTEM_STATUS (*UMS_BM_RemoveBooking)(struct UMS_BM_RemoveSchedParams *remove_params,
                                              void *priv);


/** @brief This will unsubscribe a booking from the series signup.
  * @param[in] signup_id - signup job id to be removed.
  * @param[in] cancel_option - action to be taken on the signup.
  * @param[in] priv - UMS private data to be passed back in UMS_BM_ActionComplete().
  * @retval #UMS_BM_STATUS_OK
  * @retval #UMS_BM_STATUS_FAILED
  *
  * This is a non blocking method.
  *
  * When the booking has been unsubscribed sucessfully or otherwise UMS_BM_ActionComplete()
  * MUST be called passing in \p priv to inform UMS that the action has completed.
  * If the specified signup does not exist then a UPnP error of 704
  * (No such recordSchedule ID) should be returned via UMS_BM_ActionComplete().
  */
typedef SYSTEM_STATUS (*UMS_BM_UnsubscribeSeries)(uint32_t signup_id,
                                                  uint32_t cancel_option,
                                                  void *priv);

/** @brief This will pause a recording.
  * @param[in] booking_id - booking to be paused.
  * @param[in] priv - UMS private data to be passed back in UMS_BM_ActionComplete().
  * @retval #UMS_BM_STATUS_OK
  * @retval #UMS_BM_STATUS_FAILED
  *
  *
  * This is a non blocking method.
  *
  * When the recording has been paused sucessfully or otherwise UMS_BM_ActionComplete()
  * MUST be called passing in \p priv to inform UMS that the action has completed.
  * If the specified booking does not exist then a UPnP error of 713
  * (No such recordTask ID) should be returned via UMS_BM_ActionComplete().
  * If the specified booking is in the DONE phase then a UPnP error of 741
  * (recordTask in "DONE" phase) should be returned.
  *
  */
typedef SYSTEM_STATUS (*UMS_BM_StopAndSave)(uint32_t booking_id,
                                            void *priv);

/** @brief This will resume a recording.
  * @param[in] booking_id - booking to be resumed.
  * @param[in] priv - UMS private data to be passed back in UMS_BM_ActionComplete().
  * @retval #UMS_BM_STATUS_OK
  * @retval #UMS_BM_STATUS_FAILED
  *
  *
  * This is a non blocking method.
  *
  * When the recording has been resumed sucessfully or otherwise UMS_BM_ActionComplete()
  * \b MUST be called passing in \p priv to inform UMS that the action has completed.
  * If the specified booking does not exist then a UPnP error of 713
  * (No such recordTask ID) should be returned via UMS_BM_ActionComplete().
  * If the specified booking is in the DONE phase then a UPnP error of 741
  * (recordTask in "DONE" phase) should be returned.
  */
typedef SYSTEM_STATUS (*UMS_BM_ResumeRecording)(uint32_t booking_id,
                                                void *priv);

/** @brief This will unlink a booking from a signup.
  * @param[in] booking_id - booking to be unlinked.
  * @param[in] priv - UMS private data to be passed back in UMS_BM_ActionComplete().
  * @retval #UMS_BM_STATUS_OK
  * @retval #UMS_BM_STATUS_FAILED
  *
  *
  * This is a non blocking method.
  *
  * This deletes the signup object that corresponds to the booking, deleting
  * all future bookings under the signup, but preserving the booking passed in.
  *
  * When the booking has been unlinked sucessfully or otherwise UMS_BM_ActionComplete()
  * \b MUST be called passing in \p priv to inform UMS that the action has completed.
  * If the specified booking does not exist then a UPnP error of 713
  * (No such recordTask ID) should be returned via UMS_BM_ActionComplete().
  */
typedef SYSTEM_STATUS (*UMS_BM_UnlinkBooking)(uint32_t booking_id,
                                              void *priv);

/** @brief Query BM for list of conflicting booking ids.
  * @param[in] booking_id - id of booking in conflict.
  * @param[in] query_type - conflict query type.
  * @param[in] ums_priv - UMS private data to be returned in
  *                       UMS_BM_GetConflictsResponse().
  * @retval #UMS_BM_STATUS_OK
  * @retval #UMS_BM_STATUS_FAILED
  * @retval #UMS_BM_STATUS_INVALID_PARAMETER
  *
  *
  * This is a non blocking method.
  *
  * When the list of conflicts has been obtained (or has failed)
  * UMS_BM_GetConflictsResponse() must be called with \p ums_priv.
  */
typedef SYSTEM_STATUS (*UMS_BM_GetConflicts)(uint32_t booking_id,
                                             enum UMS_BM_CNF_QUERY_TYPE query_type,
                                             void *ums_priv);

/** @brief Get a conflict session handle. This will be used to test conflict
  * resolution.
  * @param[in] signup_id - set to #UMS_CAT_UNDEFINED_SIGNUP_ID if not a signup.
  * @param[in] booking_id - id of booking in conflict.
  * @param[in] ums_priv - UMS private data to be passed back in
  *                       UMS_BM_GetSessionHdlResponse().
  * @retval #UMS_BM_STATUS_OK
  * @retval #UMS_BM_STATUS_FAILED
  *
  *
  * This is a non blocking method.
  */
typedef SYSTEM_STATUS (*UMS_BM_GetConflictSessionHandle)(uint32_t sign_up_id,
                                                         uint32_t booking_id,
                                                         void *ums_priv);

/** @brief Start testing a conflict resolution. The BM will take the supplied array
  * of bookings and will test whether the conflict would be resolved by deleting them.
  * @param[in] cnf_session_hdl - BM conflict session handle.
  * @param[in] booking_ids - array of conflicting booking ids.
  * @param[in] num_booking_ids - number of elements in \p booking_ids array.
  * @param[in] ums_priv - UMS private data to be passed back in
  *                       UMS_BM_TestConflictResResponse().
  * @retval #UMS_BM_STATUS_OK
  * @retval #UMS_BM_STATUS_FAILED
  * @retval #UMS_BM_STATUS_INVALID_PARAMETER
  *
  *
  * This is a non blocking method.
  *
  * UMS_BM_TestConflictResResponse() must be called with the result and \p ums_priv.
  *
  * @note \p booking_ids will remain valid until UMS_BM_TestConflictResResponse()
  * is called i.e. this buffer does not have to be copied into a UMS client buffer.
  */
typedef SYSTEM_STATUS (*UMS_BM_TestConflictRes)(uint32_t cnf_session_hdl,
                                                const uint32_t *booking_ids,
                                                uint32_t num_booking_ids,
                                                void *ums_priv);

/** @brief Start committing a conflict resolution.
  * @param[in] cnf_session_hdl - BM conflict handle.
  * @param[in] booking_ids - array of conflicting booking ids.
  * @param[in] num_booking_ids - number of elements in \p booking_ids array.
  * @param[in] auto_resolve - if true then the conflict will be automatically resolved.
  * @param[in] must_resolve - if true then the commit will fail if
  *            conflicts are still present.
  *            If false the resolution will be committed even if conflicts are
  *            still present. This may result in an imminent conflict in the future.
  * @param[in] ums_priv - UMS private data.
  * @retval #UMS_BM_STATUS_OK
  * @retval #UMS_BM_STATUS_FAILED
  * @retval #UMS_BM_STATUS_NO_SUCH_SESSION
  * @retval #UMS_BM_STATUS_INVALID_PARAMETER
  *
  *
  * This is a non blocking method.
  *
  */
typedef SYSTEM_STATUS (*UMS_BM_CommitConflictRes)(uint32_t cnf_session_hdl,
                                                  const uint32_t *booking_ids,
                                                  uint32_t num_booking_ids,
                                                  bool auto_resolve,
                                                  bool must_resolve,
                                                  void *ums_priv);

/** @brief Ignore conflict and commit.
 *  @param[in] cnf_session_hdl - BM conflict handle.
  * @param[in] ums_priv - UMS private data.
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *
 *  This ignores the conflict and commits the booking which may then
 *  result in an imminent conflict.
 *
 */
typedef SYSTEM_STATUS (*UMS_BM_IgnoreConflict)(uint32_t cnf_session_hdl,
                                               void *ums_priv);

/** @brief BM callbacks to be implemented by UMS client */
struct UMS_BM_Callbacks
{
    UMS_BM_StartSession start_session_cb;
    UMS_BM_StopSession stop_session_cb;
    UMS_BM_BookBySched book_by_sched_cb;
    UMS_BM_BookByTime book_by_time_cb;
    UMS_BM_BookReviewBuffer book_review_buffer_cb;
    UMS_BM_BookByProgramCode book_by_prog_code_cb;
    UMS_BM_BookSeries book_series_cb;
    UMS_BM_RemoveBooking remove_booking_cb;
    UMS_BM_UnsubscribeSeries unsubscribe_series_cb;
    UMS_BM_StopAndSave stop_and_save_cb;
    UMS_BM_ResumeRecording resume_recording_cb;
    UMS_BM_UnlinkBooking unlink_booking_cb;
    UMS_BM_GetConflicts get_conflicts_cb;
    UMS_BM_GetConflictSessionHandle get_conflict_session_hdl_cb;
    UMS_BM_TestConflictRes test_conflict_res_cb;
    UMS_BM_CommitConflictRes commit_conflict_res_cb;
    UMS_BM_IgnoreConflict ignore_conflicts_cb;
};

/** @brief Initialises the UMS BM interface.
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *  @pre UMS_Init() must have been called.
 */
SYSTEM_STATUS UMS_BM_Init(void);

/** @brief Terminates the UMS BM interface.
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *  @pre UMS_SRS_StopService() must have been called.
 */
SYSTEM_STATUS UMS_BM_Term(void);

/** @brief Registers BM callback functions with UMS.
 *  @param[in] bm_cbs - BM callback functions.
 *  @retval #UMS_BM_STATUS_OK
 *  @retval #UMS_BM_STATUS_FAILED
 *  @retval #UMS_BM_STATUS_INVALID_PARAMETER
 */
SYSTEM_STATUS UMS_BM_RegisterCallbacks(const struct UMS_BM_Callbacks *bm_cbs);

/** @brief Called by BM after UMS_BM_BookBySched() or UMS_BM_BookByTime() or
 *  UMS_BM_BookByProgramCode() or UMS_BM_BookReviewBuffer() have been called, to
 *  inform UMS of the completion status.
 *  @param[in] upnp_error_code - the internal BM status should be mapped to an
 *             appropriate upnp error code.
 *  @param[in] priv - UMS private data supplied in the original call.
 *  @param[in] booking_id - associated booking.
 */
void UMS_BM_BookingComplete(uint32_t upnp_error_code,
                            void *priv,
                            uint32_t booking_id);

/** @brief Called by BM after UMS_BM_BookSeries() has been called, to inform UMS of
 *  the completion status.
 * @param[in] upnp_error_code - the internal BM status should be mapped to an
 *            appropriate upnp error code.
 * @param[in] priv - UMS private data supplied in the original call.
 * @param[in] signup_id - associated signup.
 */
void UMS_BM_SeriesLinkComplete(uint32_t upnp_error_code,
                               void *priv,
                               uint32_t signup_id);

/** @brief Used to inform UMS of the completion status of a booking action.
 *  (UMS_BM_RemoveBooking(), UMS_BM_UnsubscribeSeries(), UMS_BM_StopAndSave(),
 *   UMS_BM_ResumeRecording(), UMS_BM_UnlinkBooking())
 *  @param[in] upnp_error_code - the internal BM status should be mapped to an
 *             appropriate upnp error code.
 *  @param[in] priv - UMS private data supplied in the original call.
 */
void UMS_BM_ActionComplete(uint32_t upnp_error_code,
                           void *priv);

/** @brief Called by BM in response to UMS querying for the list of conflicts
 *  via the UMS_BM_GetConflicts() callback.
 *  @param[in] upnp_error_code - the internal BM status should be mapped to an
 *             appropriate upnp error code.
 *  @param[in] num_bookings - number of conflicting bookings in the \p bookings_list.
 *             @note If the conflict has cleared then this should be
 *             set to 0 and \p op_status set to #UMS_BM_STATUS_OK.
 *  @param[in] bookings_list - list containing conflicting booking ids.
 *  @param[in] ums_priv - private data passed in via UMS_BM_GetConflicts() callback.
 *
 */
void UMS_BM_GetConflictsResponse(uint32_t upnp_error_code,
                                 uint32_t num_bookings,
                                 const uint32_t *bookings_list,
                                 const void *ums_priv);

/** @brief Called by BM in response to UMS querying for a conflict session handle
 *  via the UMS_BM_GetConflictSessionHandle() callback.
 *  @param[in] upnp_error_code - the internal BM status should be mapped to an
 *             appropriate upnp error code.
 *  @param[in] session_hdl - conflict session handle
 *  @param[in] ums_priv - private data passed in via UMS_BM_GetConflictSessionHandle() callback.
 *
 */
void UMS_BM_GetSessionHdlResponse(uint32_t upnp_error_code,
                                  uint32_t session_hdl,
                                  const void *ums_priv);

/** @brief Called by BM in response to UMS_BM_TestConflictRes() callback. It
 *  is used to report the result of a test conflict resolution action.
 *  @param[in] op_status - operation status.
 *             #UMS_BM_STATUS_OK
 *             #UMS_BM_STATUS_CONFLICT_UNRES
 *             #UMS_BM_STATUS_CONFLICT_DNE
 *             #UMS_BM_STATUS_NO_SUCH_SESSION
 *             #UMS_BM_STATUS_FAILED
 *  @param[in] upnp_error_code - if \p op_status is set to #UMS_BM_STATUS_FAILED
 *             then this should be set to indicate the reason for the failure.
 *  @param[in] ums_priv - UMS private data supplied in call to
 *             UMS_BM_TestConflictRes() callback.
 */
void UMS_BM_TestConflictResResponse(SYSTEM_STATUS op_status,
                                    uint32_t upnp_error_code,
                                    const void *ums_priv);

/** @brief Called by BM in response to UMS_BM_CommitConflictRes() callback. It
 *  is used to report the result of a conflict resolution action.
 *  @param[in] op_status - operation status.
 *             #UMS_BM_STATUS_OK
 *             #UMS_BM_STATUS_CONFLICT_UNRES
 *             #UMS_BM_STATUS_CONFLICT_DNE
 *             #UMS_BM_STATUS_FAILED
 *  @param[in] upnp_error_code - if \p op_status is set to #UMS_BM_STATUS_FAILED
 *             then this should be set to indicate the reason for the failure.
 *  @param[in] ums_priv - UMS private data supplied in call to
 *             UMS_BM_CommitConflictRes() callback.
 */
void UMS_BM_CommitConflictResResponse(SYSTEM_STATUS op_status,
                                      uint32_t upnp_error_code,
                                      const void *ums_priv);

/** @brief Called by BM in response to UMS_BM_IgnoreConflict() callback. It
 *  is used to report the result of an ignore conflict action.
 *  @param[in] upnp_error_code - the internal BM status should be mapped to an
 *             appropriate upnp error code.
 *  @param[in] ums_priv - UMS private data supplied in call to
 *             UMS_BM_IgnoreConflict() callback.
 */
void UMS_BM_IgnoreConflictResponse(uint32_t upnp_error_code,
                                   const void *ums_priv);

/** @brief Adds an ImminentDiskConflictAdded element to LastConflictChange document.
 *  @param[in] sess_id - conflict session id.
 *  @param[in] booking_id - booking id of booking in conflict.
 *  @param[in] warn_list - array of booking ids from 'warnings' list which is a
 *             list of unviewed recordings not set to Keep (and not being played)
 *             or viewed recordings not set to Keep (and not being played)
 *  @param[in] num_warn - number of elements in \p warn_list array.
 *  @param[in] sugg_list - array of booking ids from 'suggestions' list which is
 *             a list of recordings set to Keep (and not being played).
 *  @param[in] num_sugg - number of elements in \p sugg_list array.
 *  @retval #UMS_BM_STATUS_OK - successfully added element.
 *  @retval #UMS_BM_STATUS_FAILED - failed to add element.
 *  @retval #UMS_BM_STATUS_INVALID_PARAMETER - invalid parameter.
 */
SYSTEM_STATUS UMS_BM_LCC_ImmDiskCnfAdd(uint32_t sess_id,
                                         uint32_t booking_id,
                                         const uint32_t *warn_list,
                                         uint32_t num_warn,
                                         const uint32_t *sugg_list,
                                         uint32_t num_sugg);

/** @brief Adds an ImminentDiskConflictRemoved element to LastConflictChange document.
 *  @param[in] sess_id - conflict session id.
 *  @param[in] booking_id - booking id of booking no longer in conflict.
 *  @retval #UMS_BM_STATUS_OK - successfully added element.
 *  @retval #UMS_BM_STATUS_FAILED - failed to add element.
 */
SYSTEM_STATUS UMS_BM_LCC_ImmDiskCnfRem(uint32_t sess_id,
                                       uint32_t booking_id);

/** @brief Adds an ImminentDiskConflictUpdated element to LastConflictChange document.
 *  @param[in] sess_id - conflict session id.
 *  @param[in] booking_id - booking id of booking in conflict.
 *  @param[in] warn_list - array of booking ids from 'warnings' list which is a
 *             list of unviewed recordings not set to Keep (and not being played)
 *  @param[in] num_warn - number of elements in \p warn_list array.
 *  @param[in] sugg_list - array of booking ids from 'suggestions' list which is
 *             a list of recordings set to Keep (and not being played).
 *  @param[in] num_sugg - number of elements in \p sugg_list array.
 *  @retval #UMS_BM_STATUS_OK - successfully added element.
 *  @retval #UMS_BM_STATUS_FAILED - failed to add element.
 *  @retval #UMS_BM_STATUS_INVALID_PARAMETER - invalid parameter.
 */
SYSTEM_STATUS UMS_BM_LCC_ImmDiskCnfUpd(uint32_t sess_id,
                                       uint32_t booking_id,
                                       const uint32_t *warn_list,
                                       uint32_t num_warn,
                                       const uint32_t *sugg_list,
                                       uint32_t num_sugg);

/** @brief Adds an ImminentTunerConflictXXX or BookingTimeTunerConflictXXX
 *  element to LastConflictChange document.
 *  @param[in] action - type of action to be added to document.
 *  @param[in] sess_id - conflict session id.
 *  @param[in] booking_id - booking id.
 *  @retval #UMS_BM_STATUS_OK - successfully added element.
 *  @retval #UMS_BM_STATUS_FAILED - failed to add element.
 *  @retval #UMS_BM_STATUS_INVALID_PARAMETER - invalid parameter.
 */
SYSTEM_STATUS UMS_BM_LCC_TunerCnfChange(enum UMS_BM_LCC_TUNER_ACTION action,
                                        uint32_t sess_id,
                                        uint32_t booking_id);


/** @} */

#ifdef __cplusplus
};
#endif

#endif /* UMS_BM_H_ */
