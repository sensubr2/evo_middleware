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

#ifndef UMS_CAT_H_
#define UMS_CAT_H_

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "system_common.h"
#include "systemstring.h"
#include "systemtime.h"
#include "systemlocator.h"

#include "ums_common.h"
#include "ums_if_id.h"
#include "ums_bm.h"
#include "ums_srs_property.h"


/** @defgroup UMS_CAT SRS Catalogue Interface
 *  @ingroup UMS_SRS
 *
 * Catalogue interface specific to the SRS server.
 *
 * It provides a mechanism to get information about booked recordings and signups.
 *
 * A booked recording is equivalent to an SRS RecordTask: it
 * represents a single recording to be done at a particular time on a
 * particular channel.
 *
 * A signup is equivalent to an SRS RecordSchedule: it represents a
 * collection of related booked recordings e.g. series link.
 */

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup UMS_CAT
 * @{
 */

#define UMS_CAT_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(UMS_COMP_ID, UMS_MAKE_IF_ID(UMS_CAT_IF_ID), \
                                 (severity), (status))

/** Generic success */
#define UMS_CAT_STATUS_OK UMS_CAT_STATUS(0u, SEVERITY_NONE)

/** Generic failure, unknown reason. */
#define UMS_CAT_STATUS_FAILED UMS_CAT_STATUS(1u, SEVERITY_SEVERE)

/** Invalid input parameter passed into API (null pointer, array index
 * out of range, size too large)
 */
#define UMS_CAT_STATUS_INVALID_PARAMETER UMS_CAT_STATUS(2u, SEVERITY_SEVERE)

/** Booking id not found. */
#define UMS_CAT_STATUS_BOOKING_NOT_FOUND UMS_CAT_STATUS(3u, SEVERITY_SEVERE)

/** Signup id not found. */
#define UMS_CAT_STATUS_SIGNUP_NOT_FOUND UMS_CAT_STATUS(4u, SEVERITY_SEVERE)

/** Update on a read only property */
#define UMS_CAT_STATUS_READ_ONLY UMS_CAT_STATUS(5u, SEVERITY_SEVERE)

/** @brief Null handle for #UMS_CAT_LIST_HANDLE */
#define UMS_CAT_NULL_LIST_HANDLE 0xFFFFFFFFu

/** Undefined signup id value to indicate booking is not a sign up */
#define UMS_CAT_UNDEFINED_SIGNUP_ID 0u

/** Possible values of each of the low level booking state properties. */
#define UMS_CAT_LST_NB_OFF 0x0u
#define UMS_CAT_LST_NB_ON  0x1u
#define UMS_CAT_LST_NB_ANY 0xFu

/**  Position of nibble representing each low level booking state property. */
#define UMS_CAT_LST_RECORDING           7u
#define UMS_CAT_LST_SOME_BITS_REC       6u
#define UMS_CAT_LST_SOME_BITS_MISSING   5u
#define UMS_CAT_LST_FATAL_ERROR         4u
#define UMS_CAT_LST_START_DATE_TIME_MET 3u
#define UMS_CAT_LST_END_DATE_TIME_MET   2u
#define UMS_CAT_LST_FIRST_BITS_REC      1u
#define UMS_CAT_LST_LAST_BITS_REC       0u

#define UMS_CAT_BITS_IN_NIBBLE 4u
#define UMS_CAT_NIBBLE_MASK    0x0Fu

/** @brief Set the low level booking state property to the value specified.
 *
 * @param[in] set_nb  - either UMS_CAT_LST_NB_OFF, UMS_CAT_LST_NB_ON or UMS_CAT_LST_NB_ANY
 * @param[in] prop    - the position of nibble representing the SRS task property
 * @retval            - a 32 bit value with the specified low level booking state
 *                      property set to the value indicated by \p set_nb
 */
#define UMS_CAT_SET_LST(prop, set_nb) \
        ((uint32_t)((uint32_t)set_nb << (prop * UMS_CAT_BITS_IN_NIBBLE)))

/** Get the SRS task state property.
 *
 * @param[in] bit_arr - SRS task property bit array.
 * @param[in] prop    - the position of nibble representing the SRS task property.
 * @retval            - either UMS_CAT_LST_NB_OFF, UMS_CAT_LST_NB_ON or UMS_CAT_LST_NB_ANY.
 */
#define UMS_CAT_GET_LST(bit_arr, prop) \
        (((bit_arr) >> ((prop) * UMS_CAT_BITS_IN_NIBBLE)) & UMS_CAT_NIBBLE_MASK)

/** @brief Defines the current state of the booking. Some states are required where as
 *  others are optional.
 *
 * ::UMS_CAT_ST_IDLE_READY (Required)
 * The booking is waiting for the start time to be reached. No errors have been detected.
 *
 * ::UMS_CAT_ST_IDLE_ATRISK (Optional)
 * The booking is waiting for the start time to be reached while some pending errors exist.
 *
 * ::UMS_CAT_ST_ACT_TRANS_FROMST (Optional)
 * The device’s record mechanism has been initiated to record the content from its
 * beginning but no actual recording has occurred.
 *
 * ::UMS_CAT_ST_ACT_TRANS_RESTRT (Optional)
 * The device’s record mechanism has been re-initiated following some content loss
 * from previous error conditions.
 *
 * ::UMS_CAT_ST_ACT_REC_FROMST_OK (Required)
 * The device’s record mechanism is currently continuously recording from the
 * beginning. No current or pending errors exist.
 *
 * ::UMS_CAT_ST_ACT_REC_FROMST_ATRSK (Optional)
 * The device’s record mechanism is currently continuously recording from the
 * beginning. Some pending errors are detected.
 *
 * ::UMS_CAT_ST_ACT_REC_RESTRT_OK (Optional)
 * The device’s record mechanism is currently recording content, following some
 * content loss from previous error conditions. No current or pending errors exist.
 *
 * ::UMS_CAT_ST_ACT_REC_RESTRT_ATRSK (Optional)
 * The device’s record mechanism is currently recording content following some
 * content loss from previous error conditions. One or more pending errors are
 * detected, which will block the recording in the future.
 *
 * ::UMS_CAT_ST_ACT_NOTRECORDING (Optional)
 * The device’s record mechanism is currently NOT recording content due to one or
 * more error conditions.
 *
 * ::UMS_CAT_ST_DONE_FULL (Required)
 * The booking has reached its final disposition and no other property or attribute
 * changes will occur. All of the content has been recorded.
 *
 * ::UMS_CAT_ST_DONE_PARTIAL (Required)
 * The booking has reached its final disposition and no other property or attribute
 * changes will occur. The content is only partially recorded due to error(s).
 *
 * ::UMS_CAT_ST_DONE_EMPTY (Required)
 * The booking has reached its final disposition and no other property or attribute
 * changes will occur. No content has been recorded at all due to error conditions.
 */
enum UMS_CAT_State
{
    UMS_CAT_ST_UNDEF,
    UMS_CAT_ST_IDLE_READY,
    UMS_CAT_ST_IDLE_ATRISK,
    UMS_CAT_ST_ACT_TRANS_FROMST,
    UMS_CAT_ST_ACT_TRANS_RESTRT,
    UMS_CAT_ST_ACT_REC_FROMST_OK,
    UMS_CAT_ST_ACT_REC_FROMST_ATRSK,
    UMS_CAT_ST_ACT_REC_RESTRT_OK,
    UMS_CAT_ST_ACT_REC_RESTRT_ATRSK,
    UMS_CAT_ST_ACT_NOTRECORDING,
    UMS_CAT_ST_DONE_FULL,
    UMS_CAT_ST_DONE_PARTIAL,
    UMS_CAT_ST_DONE_EMPTY,
    UMS_CAT_ST_LASTVALUE
};

/** @brief Type of booking */
enum UMS_CAT_BookingType
{
    UMS_CAT_BT_UNDEF,
    UMS_CAT_BT_SINGLE_BOOKING,
    UMS_CAT_BT_PART_OF_SIGNUP,
    UMS_CAT_BT_LAST_VALUE
};

/** @brief Filter used with #UMS_CAT_GetBookingsList.
 *
 * #UMS_CAT_BF_ALL_BOOKINGS - single bookings and bookings created via signup.
 * UMS_CAT_BF_BOOKINGS_NOT_IN_SIGNUP - single bookings only i.e excluding
 *                                     bookings created via signup.
 */
enum UMS_CAT_BookingsFilter
{
    UMS_CAT_BF_UNDEF,
    UMS_CAT_BF_ALL_BOOKINGS,
    UMS_CAT_BF_BOOKINGS_NOT_IN_SIGNUP,
    UMS_CAT_BF_LAST_VALUE
};

/** @brief Defines the supported SRS classes. These map to
 *      OBJECT.RECORDSCHEDULE.DIRECT.CDSEPG
 *      OBJECT.RECORDSCHEDULE.DIRECT.CDSNONEPG
 *      OBJECT.RECORDSCHEDULE.QUERY.CONTENTID
 *      OBJECT.RECORDSCHEDULE.DIRECT.PROGRAMCODE
 */
enum UMS_CAT_SRS_Class
{
    UMS_CAT_SRS_CLASS_UNDEF,
    UMS_CAT_SRS_CLASS_CDSEPG,
    UMS_CAT_SRS_CLASS_CDSNONEPG,
    UMS_CAT_SRS_CLASS_CONTENTID,
    UMS_CAT_SRS_CLASS_PROGRAMCODE,
    UMS_CAT_SRS_CLASS_LASTVALUE
};

/** @brief Defines the overall state of a recordSchedule.
 *
 *  UMS_CAT_SRS_SCH_STATE_OPER - recordSchedule is operating and spawning
 *                               recordTask instances as scheduled.
 *  UMS_CAT_SRS_SCH_STATE_COMP - recordSchedule is completed and has reached final
 *                               disposition. No properties will change.
 *  UMS_CAT_SRS_SCH_STATE_ERROR - recordSchedule has ceased spawning recordTask
 *                                instances due to an error.
 *
 * If the state is UMS_CAT_SRS_SCH_STATE_ERROR then UMS will automatically
 * set scheduleState\@currentErrors to "100" - General error, an error is detected
 * but the cause can not be identified.
 */
enum UMS_CAT_SRS_ScheduleState
{
    UMS_CAT_SRS_SCH_STATE_UNDEF,
    UMS_CAT_SRS_SCH_STATE_OPER,
    UMS_CAT_SRS_SCH_STATE_COMP,
    UMS_CAT_SRS_SCH_STATE_ERROR,
    UMS_CAT_SRS_SCH_STATE_LASTVALUE
};

/** @brief Identifies the type of a content id. (srs:matchedId) */
enum UMS_CAT_ContentIdType
{
    UMS_CAT_CT_UNDEF,
    UMS_CAT_CT_SERIES,
    UMS_CAT_CT_PUSH,
    UMS_CAT_CT_LASTVALUE
};

/* @brief If abnormalTasksExist is true this defines the reason */
enum UMS_CAT_TASK_ERR
{
    UMS_CAT_TASK_ERR_UNDEF,
    UMS_CAT_TASK_ERR_CNF_TUNER,         /*!< Booking in conflict - tuner */
    UMS_CAT_TASK_ERR_CNF_DISK_QUOTA,    /*!< Booking in conflict - disk */
    UMS_CAT_TASK_ERR_CNF_RB_DISK_QUOTA, /*!< Booking in conflict - review buffer*/
    UMS_CAT_TASK_ERR_PPV,               /*!< Purchase required */
    UMS_CAT_TASK_ERR_LASTVALUE
};

/** @brief Defines the current state of the booking.
 *
 * See section B.16 in ScheduledRecording:2 Service Template Version 1.10-Document
 * Version 1.0 for a full definition.
 *
 * \p low_level_state_bit_arr is defined based on Table B-39 of ScheduledRecording:2
 * Service Template Version 1.10-Document Version 1.0
 *
 * Each nibble in the 32-bit array corresponds to the following low level
 * SRS task state property :
 *
 * i)   \@recording
 * ii)  \@someBitsRecorded
 * iii) \@someBitsMissing
 * iv)  \@fatalError
 * v)   \@startdateTimeMet
 * vi)  \@endDateTimeMet
 * vii) \@firstBitsRecorded
 * viii)\@lastBitsRecorded
 *
 * To set the appropriate low level states use #UMS_CAT_SET_LST.
 *
 * For example,
 *
 *@code
 booking_state.low_level_state_bit_arr = 0u;
 booking_state.low_level_state_bit_arr |= UMS_CAT_SET_LST(UMS_CAT_LST_START_DATE_TIME_MET,
                                                          UMS_CAT_LST_NB_ANY);
 booking_state.low_level_state_bit_arr |= UMS_CAT_SET_LST(UMS_CAT_LST_FATAL_ERROR,
                                                          UMS_CAT_LST_NB_ON);
 @endcode
 *
 * If the booking is uncommitted i.e. it is in conflict or a purchase is required
 * then state should be set to #UMS_CAT_ST_IDLE_ATRISK. This will cause
 * abnormalTasksExist to be set to true. \e task_err should be set appropriately.
 * If there is no error then \e task_err should be set to #UMS_CAT_TASK_ERR_UNDEF.
 */
struct UMS_CAT_BookingState
{
    enum UMS_CAT_State state;
    uint32_t low_level_state_bit_arr;
    enum UMS_CAT_TASK_ERR task_err;
};

/** @brief Defines signup parameters for cdsNonEPG SRS class.
 *
 *  If the freq member of \p mdate is set to #UMS_BM_FREQ_WEEKLY and its days
 *  member is set to #UMS_BM_DAY_UNDEF, then the day specified by the time
 *  member of \p mdate will be used.
 *  \p duration is in seconds.
 *  \p rec_limits - see description of #UMS_BM_RecLimits for usage.
 */
struct UMS_CAT_SignupCdsNonEpg
{
    struct UMS_BM_RecLimits rec_limits;
    struct UMS_BM_Mdate mdate;
    uint32_t duration;
    SYSTEMLOCATOR_Handle channel;
};

/** @brief Defines signup parameters for programCode SRS class.
 *
 *  \p code should be set to NULL if it is not available.
 */
struct UMS_CAT_SignupProgCode
{
    UMS_String code;
};

/** @brief Defines signup parameters for contentID SRS class.
 *
 *  \p rec_limits - see description of #UMS_BM_RecLimits for usage.
*/
struct UMS_CAT_SignupContentId
{
    struct UMS_BM_RecLimits rec_limits;
    uint32_t id;
    enum UMS_CAT_ContentIdType type;
};

/** @brief Defines booking parameters for cdsEPG SRS class. */
struct UMS_CAT_BookingCdsEpg
{
    SYSTEMLOCATOR_Handle event;
};

/** @brief Defines booking parameters for cdsNonEPG SRS class.
 *
 *  If the booking is not associated with a signup then set \p signup_id to
 *  UMS_CAT_UNDEFINED_SIGNUP_ID.
 *  \p review_buff_loc is only valid for a review buffer booking. For manual
 *  bookings this must be set to SYSTEMLOCATOR_NULL_HANDLE.
 */

struct UMS_CAT_BookingCdsNonEpg
{
    uint32_t signup_id;
    SYSTEMLOCATOR_Handle review_buff_loc;
};

/** @brief Defines booking parameters for programCode SRS class.
 *
 *  If the booking is not associated with a signup then set \p signup_id to
 *  UMS_CAT_UNDEFINED_SIGNUP_ID.
 *  \p code should be set to SYSTEMLOCATOR_NULL_HANDLE if it is not available.
 */
struct UMS_CAT_BookingProgCode
{
    uint32_t signup_id;
    UMS_String code;
};

/** @brief Defines booking parameters for contentID SRS class.
 *
 *  /p signup_id must always be defined.
 *  /p id is the series id.
 */
struct UMS_CAT_BookingContentId
{
    uint32_t signup_id;
    uint32_t id;
    enum UMS_CAT_ContentIdType type;
};

/** @brief Contains details of a booking.
 *
 *  \p srs_class determines which member of the union is populated.
 *
 *  \p signup_id should be set to #UMS_CAT_UNDEFINED_SIGNUP_ID if the booking
 *  does not refer to a sign up.
 *
 *  \p recording_storage_unit identifies the storage unit to be used for the
 *  recording e.g. "Hard Disk Drive" or "Reminder"
 *
 *  \p recording_media_type indicates the type of media that is to be used
 *  for the recording. e.g. "HDD" or "REMINDER".
 *
 *  \p is_hd if set to true indicates the booking was recorded with "HD" quality else in "SD"
 *
 *  \p desired_rec_quality  if specified shall contain the transcoding
 *   profile information used for transcoding the booked content.
 *   Shall be set to NULL if not supported
 *
 * If the booking is not part of a signup i.e. maps to a "RSE:xxx" recordSchedule
 * then UMS will infer scheduleState, scheduleState\@currentErrors and
 * abnormalTasksExist from \p booking_state.
 *
 * scheduleState will be set to UMS_CAT_SRS_SCH_STATE_OPER for:
 *     UMS_CAT_ST_IDLE_READY
 *     UMS_CAT_ST_ACT_TRANS_FROMST
 *     UMS_CAT_ST_ACT_REC_FROMST_OK
 *
 * to UMS_CAT_SRS_SCH_STATE_COMP for:
 *     UMS_CAT_ST_DONE_FULL
 *     UMS_CAT_ST_DONE_PARTIAL
 *     UMS_CAT_ST_DONE_EMPTY
 *
 * to UMS_CAT_SRS_SCH_STATE_ERROR for:
 *     UMS_CAT_ST_IDLE_ATRISK
 *     UMS_CAT_ST_ACT_TRANS_RESTRT
 *     UMS_CAT_ST_ACT_REC_FROMST_ATRSK
 *     UMS_CAT_ST_ACT_REC_RESTRT_OK
 *     UMS_CAT_ST_ACT_REC_RESTRT_ATRSK
 *     UMS_CAT_ST_ACT_NOTRECORDING
 *
 *  abnormalTasksExist will be set to true if the booking has reached any
 *  state other than UMS_CAT_ST_IDLE_READY, UMS_CAT_ST_ACT_TRANS_FROMST,
 *  UMS_CAT_ST_ACT_REC_FROMST_OK or UMS_CAT_ST_DONE_FULL.
 *
 * If the state is UMS_CAT_SRS_SCH_STATE_ERROR then UMS will set
 * scheduleState\@currentErrors to "100" - General error, an error is detected
 * but the cause can not be identified.
 *
 */
struct UMS_CAT_Booking_Info
{
    /* Properties common to all SRS classes */
    SYSTEMLOCATOR_Handle channel;
    SYSTEMTIME_TIMEDATE time;
    uint32_t duration;
    UMS_String title;
    UMS_String recording_storage_unit;
    UMS_String recording_media_type;
    bool is_hd;
    struct UMS_CAT_BookingState booking_state;
    UMS_String desired_rec_quality;

    /* SRS class specific properties */
    enum UMS_CAT_SRS_Class srs_class;

    union
    {
        struct UMS_CAT_BookingCdsNonEpg cds_non_epg;
        struct UMS_CAT_BookingCdsEpg cds_epg;
        struct UMS_CAT_BookingProgCode program_code;
        struct UMS_CAT_BookingContentId content_id;
    } u;
};

/** @brief Contains details of a signup.
 *
 *  \p srs_class determines which member of the union is populated.
 *
 *  \p srs_class should be either #UMS_CAT_SRS_CLASS_CONTENTID or
 *  #UMS_CAT_SRS_CLASS_CDSNONEPG or #UMS_CAT_SRS_CLASS_PROGRAMCODE as currently
 *  signups can only be created by series link or recurring manual booking or
 *  program code respectively.
 *
 *  \p recording_storage_unit identifies the storage unit to be used for the
 *  recording e.g. "Hard Disk Drive" or "Reminder"
 *
 *  \p recording_media_type indicates the type of media that is to be used
 *  for the recording. e.g. "HDD" or "REMINDER".
 *
 *  \p scheduleState indicates the scheduled state of a Signup
 *
 *  \p abnormal_tasks_exist should be set to true if a recordTask reaches any
 *  state other than UMS_CAT_ST_IDLE_READY, UMS_CAT_ST_ACT_TRANS_FROMST,
 *  UMS_CAT_ST_ACT_REC_FROMST_OK or UMS_CAT_ST_DONE_FULL. If this is because it
 *  is in conflict or a purchase is required then \e task_err should be set
 *  appropriately.
 * If there is no error then \e task_err should be set to #UMS_CAT_TASK_ERR_UNDEF.
 *
*  \p desired_rec_quality  if specified shall contain the transcoding
 *   profile information used for transcoding the booked content.
 *   Shall be set to NULL if not supported
 */
struct UMS_CAT_Signup_Info
{
    /* Properties common to all SRS classes */
    const UMS_String title;
    const UMS_String recording_storage_unit;
    const UMS_String recording_media_type;
    enum UMS_CAT_SRS_ScheduleState scheduleState;
    bool abnormal_tasks_exist;
    enum UMS_CAT_TASK_ERR task_err;
    uint32_t n_bookings;
    const UMS_String desired_rec_quality;

    /* SRS class specific properties */
    enum UMS_CAT_SRS_Class srs_class;

    union
    {
        struct UMS_CAT_SignupCdsNonEpg cds_non_epg;
        struct UMS_CAT_SignupProgCode program_code;
        struct UMS_CAT_SignupContentId content_id;
    } u;
};

/** @brief Contains details of the bookings associated with a signup. */
struct UMS_CAT_Signup_Bookings
{
    uint32_t n_bookings;
    uint32_t *booking_ids;
};

/** @brief Defines parameters that are used to identify a Record Schedule
 *
 *  \p sch_id - Record Schedule Id
 *  \p is_signup - true if sch_id is a signup id else false
 */
struct UMS_CAT_RecSchID
{
    bool is_signup;
    uint32_t sch_id;
};

/** @brief Contains details of a single current or new tag/value update.
 *  \p ums_srs_prop_id - SRS property id of the property shall be UMS_PROP_SRS_UNDEF
 *     if the particular tag element is not present in the request
 *  \p val - Value of the \e ums_srs_prop_id. Shall be NULL if \e ums_srs_prop_id is NULL
 */
struct UMS_CAT_Obj_Tag_Value
{
    enum ums_srs_property ums_srs_prop_id;
    UMS_String val;
};

/** @brief Contains details of a single schedule metadata update.
 *  \p curr_tv - Current Tag value of the schedule property
 *  \p new_tv - New Tag value of the schedule property
 */
struct UMS_CAT_Sch_Update
{
    struct UMS_CAT_Obj_Tag_Value curr_tv;
    struct UMS_CAT_Obj_Tag_Value new_tv;
};

/** @brief Handle representing a list of bookings or signups.
 *
 *  For a list of bookings the following methods can be invoked on the list:
 *
 *  UMS_CAT_GetBookingId()
 *  UMS_CAT_GetBookingType()
 *  UMS_CAT_GetSignupId()
 *
 *  UMS_CAT_GetBookingType() and UMS_CAT_GetSignupId() are only called on lists
 *  passed into UMS_CAT_BookingsInserted(), UMS_CAT_BookingsDeleted() and
 *  UMS_CAT_BookingsModified().
 *
 *  UMS_CAT_GetSignupId() is only called if UMS_CAT_GetBookingType() returns
 *  #UMS_CAT_BT_PART_OF_SIGNUP in order to get the signup associated with the
 *  booking.
 *
 *  For a list of signups the following methods can be invoked on the list:
 *
 *  UMS_CAT_GetSignupId()
 */
typedef uint32_t UMS_CAT_LIST_HANDLE;

/** @brief Starts a Catalogue session.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *
 *  Can be NULL if the external Catalogue has no concept of a session.
 *
 *  This can be a blocking function.
 */
typedef SYSTEM_STATUS (*UMS_CAT_StartSession)(void);

/** @brief Stops a Catalogue session.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *
 *  Can be NULL if the external Catalogue has no concept of a session.
 *
 *  This can be a blocking function.
 */
typedef SYSTEM_STATUS (*UMS_CAT_StopSession)(void);

/** @brief Retrieve information on a booking.
 *  @param[in] list - list of bookings.
 *  @param[in] booking_id - booking to retrieve info for.
 *  @param[out] booking - booking information.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_BOOKING_NOT_FOUND
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  If UMS has requested a list of bookings and then requests booking information
 *  for one of the bookings in the list then \p list will be set to the list of
 *  bookings.
 *
 *  If UMS requests booking information for a booking that is not part of a list
 *  then \p list will be set to #UMS_CAT_NULL_LIST_HANDLE.
 *
 *  If this function allocates resources to store the booking information e.g.
 *  memory for the title member, then these can be released when UMS calls
 *  UMS_CAT_FreeBookingInfo().
 *
 *  This can be a blocking function.
 *
 */
typedef SYSTEM_STATUS (*UMS_CAT_GetBookingInfo)(UMS_CAT_LIST_HANDLE list,
                                                uint32_t booking_id,
                                                struct UMS_CAT_Booking_Info *booking);

/** @brief Free resources allocated with booking information.
 *  @param[in] booking - Booking information populated by UMS_CAT_GetBookingInfo()
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  Dynamically allocated resources such as locators etc. should be freed by this
 *  call.
 *
 *  This can be a blocking function.
 *
 */
typedef SYSTEM_STATUS (*UMS_CAT_FreeBookingInfo)(struct UMS_CAT_Booking_Info *booking);

/** @brief Retrieve information on a signup.
 *  @param[in] list - list of signups.
 *  @param[in] signup_id - signup to retrieve info for.
 *  @param[out] signup - signup information.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_SIGNUP_NOT_FOUND
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  If UMS has requested a list of signups and then requests signup information
 *  for one of the signups in the list then \p list will be set to the list of
 *  signups.
 *
 *  If UMS requests signup information for a signup that is not part of a list
 *  then \p list will be set to #UMS_CAT_NULL_LIST_HANDLE.
 *
 * This function also has to allocate some resources to store the
 * signup information. UMS will free these resources by
 * calling UMS_CAT_FreeSignupInfo().
 *
 *  This can be a blocking function.
 *
 */
typedef SYSTEM_STATUS (*UMS_CAT_GetSignupInfo)(UMS_CAT_LIST_HANDLE list,
                                               uint32_t signup_id,
                                               struct UMS_CAT_Signup_Info *signup);

/** @brief Free resources allocated with signup information.
 *  @param[in] signup - Signup information populated by UMS_CAT_GetSignupInfo().
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *
 *  Dynamically allocated resources should be freed by this call.
 *
 *  This can be a blocking function.
 *
 */
typedef SYSTEM_STATUS (*UMS_CAT_FreeSignupInfo)(struct UMS_CAT_Signup_Info *signup);

/** @brief Retrieve a list of the current signups.
 *  @param[out] list - list of the current signups.
 *  @param[out] n_signups - the total number of signups in the list.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  This can be a blocking function.
 *
 *  UMS will call UMS_CAT_FreeList() when it has finished with the list.
 */
typedef SYSTEM_STATUS (*UMS_CAT_GetSignupsList)(UMS_CAT_LIST_HANDLE *list,
                                                uint32_t *n_signups);

/** @brief Retrieve a signup identifier from a list of signups or bookings.
 *  @param[in] list - list of signups.
 *  @param[in] signup_index - index into \p list of requested signup.
 *  @param[out] signup_id - signup id of requested signup.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  This can be a blocking function.
 *
 *  If \p list is a list of bookings then UMS will call this function to get the
 *  signup id associated with a booking if UMS_CAT_GetBookingType() returns
 *  UMS_CAT_BT_PART_OF_SIGNUP i.e. the booking is part of a signup.
 */
typedef SYSTEM_STATUS (*UMS_CAT_GetSignupId)(UMS_CAT_LIST_HANDLE list,
                                             uint32_t list_index,
                                             uint32_t *signup_id);

/** @brief Retrieve bookings associated with a signup.
 *  @param[in] signup_id - Signup identifier.
 *  @param[out] signup - Signup booking information.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_SIGNUP_NOT_FOUND
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  If this function allocates resources to store the booking ids
 *  then these can be released when UMS calls UMS_CAT_FreeBookingsInSignup().
 *
 *  This can be a blocking function.
 */
typedef SYSTEM_STATUS (*UMS_CAT_GetBookingsInSignup)(uint32_t signup_id,
                                                     struct UMS_CAT_Signup_Bookings *signup);

/** Free resources allocated with bookings in signup information.
 *
 *  @param[in] signup - Signup booking information populated by
 *  UMS_CAT_GetBookingsInSignup().
 *
 *  If n_bookings was 0 i.e. no bookings list was returned by
 *  UMS_CAT_GetBookingsInSignup() then UMS will not call this function.
 */
typedef SYSTEM_STATUS (*UMS_CAT_FreeBookingsInSignup)(struct UMS_CAT_Signup_Bookings *signup);

/** @brief Retrieve a filtered list of the current bookings.
 *  @param[in] filter - controls the type of bookings returned in the list.
 *  @param[out] list - list of the current bookings.
 *  @param[out] n_bookings - the total number of bookings in the list.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  This can be a blocking function.
 *
 *  If \p filter is #UMS_CAT_BF_ALL_BOOKINGS then the list should contain all
 *  bookings i.e. bookings that are part of a signup and bookings that are not
 *  part of a signup.
 *
 *  If \p filter is #UMS_CAT_BF_BOOKINGS_NOT_IN_SIGNUP then the list should only
 *  contain bookings that are not part of a signup.
 *
 *  UMS will call UMS_CAT_FreeList() when it has finished with the list.
 */
typedef SYSTEM_STATUS (*UMS_CAT_GetBookingsList)(enum UMS_CAT_BookingsFilter filter,
                                                 UMS_CAT_LIST_HANDLE *list,
                                                 uint32_t *n_bookings);

/** @brief Retrieve a booking identifier from a list of bookings.
 *  @param[in] list - list of bookings.
 *  @param[in] booking_index - index into \p list of requested booking.
 *  @param[out] booking_id - booking identifier of requested booking.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  This can be a blocking function.
 *
 */
typedef SYSTEM_STATUS (*UMS_CAT_GetBookingId)(UMS_CAT_LIST_HANDLE list,
                                              uint32_t booking_index,
                                              uint32_t *booking_id);

/** @brief Retrieve the type of a booking from a list of bookings.
 *  @param[in] list - list of bookings.
 *  @param[in] booking_index - index into \p list of requested booking.
 *  @param[out] booking_type - booking type of requested booking.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  This can be a blocking function.
 *
 *  This will only be called for lists passed into UMS_CAT_BookingsInserted(),
 *  UMS_CAT_BookingsDeleted() and UMS_CAT_BookingsModified().
 *
 *  When deleting bookings, if the booking type is not available then
 *  \p booking_type should be set to #UMS_CAT_BT_UNDEF and #UMS_CAT_STATUS_OK
 *  returned.
 */
typedef SYSTEM_STATUS (*UMS_CAT_GetBookingType)(UMS_CAT_LIST_HANDLE list,
                                                uint32_t booking_index,
                                                enum UMS_CAT_BookingType *booking_type);

/** @brief Frees a list of signups or bookings.
 *  @param[in] list - signups or bookings list to be freed.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  This can be set to NULL if #UMS_CAT_LIST_HANDLE is not dynamically allocated.
 *
 *  This can be a blocking function.
 *
 */
typedef SYSTEM_STATUS (*UMS_CAT_FreeList)(UMS_CAT_LIST_HANDLE list);

/** @brief Gets the list of SRS properties that are supported to be updated for
 *         a schedule to be exposed in X_NDS_GetUpdatablePropertyList
 *  @param[out] properties_array - array of srs properties.
 *  @param[out] num_of_properties - number of properties in \p properties_array.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  This can be set to NULL if X_NDS_GetUpdatablePropertyList is not supported
 *
 *  This can be a blocking function.
 *
 */
typedef SYSTEM_STATUS (*UMS_CAT_GetUpdatableSchProps)(enum ums_srs_property **properties_array,
                                                      uint32_t *num_of_properties);

/** @brief Frees the list of SRS properties that are supported to be updated for
 *         a schedule to be exposed in X_NDS_GetUpdatablePropertyList which was queried using
 *         UMS_CAT_GetUpdatableSchProps
 *  @param[in] properties_array - array of srs properties.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  This can be set to NULL if no dynamic memory was allocated in the call
 *  UMS_CAT_GetUpdatableSchProps
 *
 *
 */
typedef SYSTEM_STATUS (*UMS_CAT_FreeUpdatableSchProps)(enum ums_srs_property *properties_array);

/** @brief Updates the properties of a particular schedule
 *  @param[in] sch_id - The schedule ID to be updated
 *  @param[in] upd_list - List having the details of the properties to be updated
 *  @param[in] upd_list_size - Size of the \p upd_list
 *  @param[in] ums_priv - UMS private data to be passed back in UMS_CAT_UpdateScheduleResponse().
 *
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  This can be set to NULL X_NDS_UpdateSchedule action is not supported
 *
 *
 */
typedef SYSTEM_STATUS (*UMS_CAT_UpdateSchedule)(const struct UMS_CAT_RecSchID *sch_id,
                                                const struct UMS_CAT_Sch_Update *upd_list,
                                                uint32_t upd_list_size,
                                                void *ums_priv);

/** @brief UMS CAT callbacks */
struct UMS_CAT_Callbacks
{
    UMS_CAT_StartSession start_session_cb;
    UMS_CAT_StopSession stop_session_cb;
    UMS_CAT_GetBookingInfo get_booking_info_cb;
    UMS_CAT_FreeBookingInfo free_booking_info_cb;
    UMS_CAT_GetSignupInfo get_signup_info_cb;
    UMS_CAT_FreeSignupInfo free_signup_info_cb;
    UMS_CAT_GetSignupsList get_signups_list_cb;
    UMS_CAT_GetSignupId get_signup_id_cb;
    UMS_CAT_GetBookingsInSignup get_bookings_in_signup_cb;
    UMS_CAT_FreeBookingsInSignup free_bookings_in_signup_cb;
    UMS_CAT_GetBookingsList get_bookings_list_cb;
    UMS_CAT_GetBookingId get_booking_id_cb;
    UMS_CAT_GetBookingType get_booking_type_cb;
    UMS_CAT_FreeList free_list_cb;
    UMS_CAT_GetUpdatableSchProps get_updatable_props_cb;
    UMS_CAT_FreeUpdatableSchProps free_updatable_props_cb;
    UMS_CAT_UpdateSchedule update_schedule_cb;
};

/** @brief Initialises the SRS Catalogue interface.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CAT_Init(void);

/** @brief Terminates the SRS Catalogue interface.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CAT_Term(void);

/** @brief Registers callbacks that UMS will use to access the Catalogue.
 *  @param[in] cat_cbs - CAT callback functions.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 */
SYSTEM_STATUS UMS_CAT_RegisterCallbacks(const struct UMS_CAT_Callbacks *cat_cbs);

/** @brief Called to inform UMS of new bookings.
 *  @param[in] list - list of inserted bookings.
 *  @param[in] n_bookings - number of bookings in the list.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  UMS will call UMS_CAT_GetBookingId() and UMS_CAT_GetBookingType() for the list.
 *  UMS will call UMS_CAT_FreeList() when it has finished with the list.
 */
SYSTEM_STATUS UMS_CAT_BookingsInserted(UMS_CAT_LIST_HANDLE list,
                                       uint32_t n_bookings);

/** @brief Called to inform UMS of new signups.
 *  @param[in] list - list of inserted signups.
 *  @param[in] n_signups - number of signups in the list.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  UMS will call UMS_CAT_GetSignupId() for the list.
 *  UMS will call UMS_CAT_FreeList() when it has finished with the list.
 */
SYSTEM_STATUS UMS_CAT_SignupsInserted(UMS_CAT_LIST_HANDLE list,
                                      uint32_t n_signups);

/** @brief Called to inform UMS of modifications to bookings.
 *  @param[in] list - list of modified bookings.
 *  @param[in] n_bookings - number of bookings in the list.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  UMS will call UMS_CAT_GetBookingId() and UMS_CAT_GetBookingType() for the list.
 *  UMS will call UMS_CAT_FreeList() when it has finished with the list.
 */
SYSTEM_STATUS UMS_CAT_BookingsModified(UMS_CAT_LIST_HANDLE list,
                                       uint32_t n_bookings);


/** @brief Called to inform UMS of modifications to signups.
 *  @param[in] list - list of modified signups.
 *  @param[in] n_signups - number of signups in the list.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  UMS will call UMS_CAT_GetSignupId() for the list.
 *  UMS will call UMS_CAT_FreeList() when it has finished with the list.
 */
SYSTEM_STATUS UMS_CAT_SignupsModified(UMS_CAT_LIST_HANDLE list,
                                      uint32_t n_signups);

/** @brief Called to inform UMS of booking deletions.
 *  @param[in] list - list of deleted bookings.
 *  @param[in] n_bookings - number of bookings in the list.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  UMS will call UMS_CAT_GetBookingId() and UMS_CAT_GetBookingType() for the list.
 *  UMS will call UMS_CAT_FreeList() when it has finished with the list.
 */
SYSTEM_STATUS UMS_CAT_BookingsDeleted(UMS_CAT_LIST_HANDLE list,
                                      uint32_t n_bookings);


/** @brief Called to inform UMS of signup deletions.
 *  @param[in] list - list of inserted signups.
 *  @param[in] n_signups - number of signups in the list.
 *  @retval #UMS_CAT_STATUS_OK
 *  @retval #UMS_CAT_STATUS_FAILED
 *  @retval #UMS_CAT_STATUS_INVALID_PARAMETER
 *
 *  UMS will call UMS_CAT_GetSignupId() for the list.
 *  UMS will call UMS_CAT_FreeList() when it has finished with the list.
 */
SYSTEM_STATUS UMS_CAT_SignupsDeleted(UMS_CAT_LIST_HANDLE list,
                                     uint32_t n_signups);

/** @brief Used to inform UMS of the completion status of a SRS X_NDS_UpdateSchedule action
 *
 *  @param[in] upnp_error_code - appropriate upnp error code if failed.
 *  @param[in] ums_priv - UMS private data supplied in the original call UMS_CAT_UpdatableSchedule.
 *
 */
void UMS_CAT_UpdateScheduleResponse(uint32_t upnp_error_code,
                                    void *ums_priv);

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* UMS_CAT_H_ */

