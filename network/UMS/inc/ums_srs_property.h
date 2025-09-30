/*
 * Copyright (c) Cisco Limited 2013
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

#ifndef UMS_SRS_PROPERTY_H_
#define UMS_SRS_PROPERTY_H_

/** @defgroup UMS_SRS_PROPS
 * @ingroup UMS_SRS
 *
 * This interface defines SRS properties supported by UMS
 */

/** All SRS properties */
enum ums_srs_property
{
    UMS_PROP_SRS_UNDEF,

    /* SRS Base properties */
    UMS_PROP_SRS_TITLE, /**< Name of the booked item (string) */
    UMS_PROP_SRS_CLASS, /**< Class of the booking (string) */

    /* SRS Priority properties */
    UMS_PROP_SRS_PRIORITY, /**< Priority level of the associated booking (string) */
    UMS_PROP_SRS_DES_PRIORITY, /**< Desired priority level of the associated
                                * booking (string) */
    UMS_PROP_SRS_DES_PRIORITY_TYPE, /**< Desired priority level type (string) */

    /* SRS Output control properties */
    UMS_PROP_SRS_REC_DST, /**< Storage unit for recording (string) */
    UMS_PROP_SRS_REC_DST_MEDIA, /**< Media used for recording (string) */
    UMS_PROP_SRS_REC_DST_PREF, /**< Preference order of record destinations (string) */
    UMS_PROP_SRS_DES_QUALITY, /**< Desired recording quality level(s) (string) */
    UMS_PROP_SRS_DES_QUALITY_TYPE, /**< Desired recording quality level type (string) */

    /* SRS Content Identification Related Properties */
    UMS_PROP_SRS_CDS_ID, /**< CDS object ID (string) */

    UMS_PROP_SRS_START_TIME, /**< Date/day and time of recording
                              * (mdate or time in, time out) */
    UMS_PROP_SRS_DURATION, /**< Scheduled duration of recording (s) (uint32) */
    UMS_PROP_SRS_PROG_CODE, /**< Program code provided by guide (locator) */
    UMS_PROP_SRS_PROG_CODE_TYPE, /**< Program code type */
    UMS_PROP_SRS_OFFER_ID, /**< Offer ID (string) */

    /* SRS Matching Content Criteria Properties */
    UMS_PROP_SRS_MATCHING_ID, /**< Unique ID of a program or series (string)*/
    UMS_PROP_SRS_MATCHING_ID_TYPE, /**< Type of unique ID of a program or series (string)*/

    /* SRS Content Control Properties */
    UMS_PROP_SRS_MAX_REC_TASKS, /**< Maximum number of record tasks (uint32) */
    UMS_PROP_SRS_ACTIVE_PERIOD, /**< Date&time range within which the recordSchedule is
                                 * active (string) */
    UMS_PROP_SRS_DUR_LIMIT, /**< Maximum allowed duration of the
                             * recording (s) (uint32) */
    UMS_PROP_SRS_DUR_LIMIT_EFFECT, /**< Behaviour of record schedule when
                                    * content duration exceeds the specified
                                    * value (string) */

    /* SRS Schedule State Properties */
    UMS_PROP_SRS_SCH_STATE, /**< Indicates overall state of the record
                             * schedule (string) */
    UMS_PROP_SRS_CURR_ERRORS, /**< Current error(s) that cause the schedule to
                               * be in the ERROR state (string list) */
    UMS_PROP_SRS_ABNORMAL_TASKS, /**< Indicates if abnormal task exists (bool) */

    /* SRS Statistics Properties */
    UMS_PROP_SRS_RS_TASK_COUNT, /**< Number of associated record tasks (uint32) */
    /* SRS Task General Properties */
    UMS_PROP_SRS_RT_SCH_ID, /**< ID of the record schedule (string)*/
    UMS_PROP_SRS_RT_REC_CDS_ID, /**< CDS object ID of recorded content (string) */
    /* SRS Task Content Identification Properties */
    UMS_PROP_SRS_RT_CHAN_ID, /**< Actual channel ID for record task (locator) */
    UMS_PROP_SRS_RT_CHAN_ID_TYPE, /**< Type of channel ID for record task (string) */
    UMS_PROP_SRS_RT_START_TIME, /**< Actual start date, time of record task (time) */
    UMS_PROP_SRS_RT_DURATION, /**< Actual duration of record task (uint32) */
    UMS_PROP_SRS_RT_PROG_CODE, /**< Actual program code of the record task (string) */
    UMS_PROP_SRS_RT_PROG_CODE_TYPE, /**< Type of program code of the record task (string) */
    UMS_PROP_SRS_RT_REC_QUALITY, /**< Quality level of a record task (string) */
    UMS_PROP_SRS_RT_REC_QUALITY_TYPE, /**< Type of quality level of a record task (string) */

    /* SRS Task Matched Content Criteria Properties */
    UMS_PROP_SRS_RT_MATCHED_ID, /**< Matched ID of a program/series (string) */
    UMS_PROP_SRS_RT_MATCHED_ID_TYPE, /**< Type of matched ID (string) */

    /* SRS Task Matched Content Control Properties */
    UMS_PROP_SRS_RT_DUR_LIMIT, /**< Value of the duration limit of the
                                * parent record schedule (s) (uint32) */
    UMS_PROP_SRS_RT_DUR_LIMIT_EFFECT, /**< Value of the duration limit effect of
                                       * parent record schedule (string) */
    /* SRS Task State Properties */
    UMS_PROP_SRS_RT_STATE, /**< overall state of the record task (string)*/
    UMS_PROP_SRS_RT_PHASE, /**< Current phase of a record task (string)*/
    UMS_PROP_SRS_RT_SDT_MET, /**< Indicates if actual start date and time is
                              * met (bool) */
    UMS_PROP_SRS_RT_EDT_MET, /**< Indicates if actual end date and time is
                              * met (bool) */
    UMS_PROP_SRS_RT_RECORDING, /**< Indicates if a device's record destination is
                                * recording the content identified by a record
                                * task (bool) */
    UMS_PROP_SRS_RT_BITS_RECD, /**< Indicates whether some portion of the
                                * content has been recorded (bool) */
    UMS_PROP_SRS_RT_BITS_MISS, /**< Indicates whether some portion of the
                                * content has not been recorded (bool) */
    UMS_PROP_SRS_RT_FB_RECD, /**< Indicates whether the first portion of the
                              * content has been recorded (bool) */
    UMS_PROP_SRS_RT_LB_RECD, /**< Indicates whether ending portion of the
                              * content has been recorded (bool) */
    UMS_PROP_SRS_RT_FTL_ERR, /**< Indicates whether fatal error occurred (bool) */
    UMS_PROP_SRS_RT_CURR_ERRORS, /**< Errors preventing the recording
                                  * task (string list) */
    UMS_PROP_SRS_RT_ERR_HIST, /**< Errors that have prevented the recording task
                               * from completing successfully (string list) */
    UMS_PROP_SRS_RT_PENDING_ERR, /**< Errors that may prevent the recording task
                                  * from completing successfully (string list) */
    UMS_PROP_SRS_RT_INFO_LIST, /**< Additional conditions detected but will not
                                * block the record task (string list) */

    /* SRS NDS proprietary */
    UMS_PROP_SRS_RT_ID, /**< Only used when doing a QUERY.CONTENTID booking
                         * by series ID. A recordTask ID within the series
                         * to book. NDS proprietary. (string) */

    UMS_PROP_SRS_ADD_STATUS_INFO, /**< Additional status info. Used to differentiate
                                       between booking conflict and purchase required (string) */
    UMS_PROP_SRS_RECURRENCE, /**< Used to change a Series to a single episode or vice-versa. Possible values
                                  can be "SERIES" or "SHOW" */
    UMS_PROP_SRS_BOOKING_SAVE_OPTION, /**< Used to specify whether to delete or retain episodes Series to a single episodes when series is cancelled
                                           Possible values can be "DELETE" or "RETAIN" */

    UMS_PROP_SRS_LASTVALUE
};

#endif
