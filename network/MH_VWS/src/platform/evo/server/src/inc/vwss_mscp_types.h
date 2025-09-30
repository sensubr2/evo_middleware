/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef VWSS_MSCP_TYPES_H
#define VWSS_MSCP_TYPES_H

#include <stdint.h>

/** @defgroup VWSS_MSCP_TYPES MSCP Types
 * @ingroup VWSS_MSCP
 *
 * Common properties and sort orders. Note that some of the properties
 * and sorts may be profile specific.
 */

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup VWSS_MSCP_TYPES
 * @{
 */

/** Null object handle to be used with #VWSS_OBJECT */
#define VWSS_NULL_OBJECT ((VWSS_OBJECT)0xFFFFFFFFUL)

/** Null list handle to be used with #VWSS_LIST */
#define VWSS_NULL_LIST ((VWSS_LIST)0xFFFFFFFFUL)

/** Null list iteration handle to be used with #VWSS_LIST_IT */
#define VWSS_NULL_LIST_IT ((VWSS_LIST_IT)0xFFFFFFFFUL)

/** Null rsp handle to be used with #VWSS_RSP */
#define VWSS_NULL_RSP ((VWSS_RSP)0xFFFFFFFFUL)

/** Infinite duration to be used with review buffer. */
#define VWSS_DURATION_INF (0xFFFFFFFFu)

/** Starting time to be used with review buffer. */
#define VWSS_TIME_NOW ((SYSTEMTIME_TIMEDATE)0u)

/** Invalid handle to be used with #VWSS_CR_HDL */
#define VWSS_INVALID_CR_HDL ((VWSS_CR_HDL)0u)

/** Object types */
enum vwss_objtype
{
    VWSS_OT_UNDEF,

    VWSS_OT_EPG_CHAN,
    VWSS_OT_EPG_EVENT,

    VWSS_OT_REC_EVENT,

    VWSS_OT_DEVICE,
    VWSS_OT_INTERNAL_SVR,

    VWSS_OT_VIDEO_ITEM,
    VWSS_OT_AUDIO_ITEM,
    VWSS_OT_IMAGE_ITEM,
    VWSS_OT_CONTAINER_ITEM,
    VWSS_OT_OTHER_ITEM,

    VWSS_OT_RESOURCE,
    VWSS_OT_ACTOR,
    VWSS_OT_ARTIST,

    VWSS_OT_UPDATE,

    VWSS_OT_BOOKING,

    VWSS_OT_PIC,

    VWSS_OT_SIGNUP,

    VWSS_OT_FAV_CHAN,

    VWSS_OT_STORAGE_DEV,

    VWSS_OT_REMOTE_REC_EV,

    VWSS_OT_LAST_VALUE
};

/** @property VWSS_OT_EPG_CHAN.
 *
 * EPG tuner
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_OBJECT_ID, #VWSS_PROP_CH_LOCATOR, #VWSS_PROP_CH_DVB_NETWORK_ID,
 * #VWSS_PROP_CH_DVB_TS_ID, #VWSS_PROP_CH_DVB_SERVICE_ID, #VWSS_PROP_CH_URL,
 * #VWSS_PROP_CH_NUM, #VWSS_PROP_CH_NAME, #VWSS_PROP_CH_PROVIDER,
 * #VWSS_PROP_CH_GENRE, #VWSS_PROP_CH_DESCRIPTION, #VWSS_PROP_CH_SUBGENRE,
 * #VWSS_PROP_CH_ICON, #VWSS_PROP_UNFOCUSED_CH_ICON, #VWSS_PROP_CH_SERVICE_TYPE,
 * #VWSS_PROP_CH_OWNING_CMS, #VWSS_PROP_CH_FAV_NUM, #VWSS_PROP_CH_FLAGS,
 * #VWSS_PROP_CH_FLAG_RECORDABLE, #VWSS_PROP_CH_FLAG_PREFERRED_CA,
 * #VWSS_PROP_CH_FLAG_HAS_CA, #VWSS_PROP_CH_FLAG_PIN_PROTECTED,
 * #VWSS_PROP_CH_FLAG_PIN_PROTECTED_AT_NIGHT, #VWSS_PROP_CH_FLAG_MANUALLY_ADDED,
 * #VWSS_PROP_CH_FLAG_IN_BOUQUET, #VWSS_PROP_CH_FLAG_IS_SUBSCRIBED,
 * #VWSS_PROP_CH_FLAG_HIDDEN_FROM_GUIDE
 *
 * @note VWSS_PROP_CH_DVB is an internal property of VWSS and should never be
 * accessible by clients of VWSS.
 *
 * #VWSS_PROP_CH_DVB
 */

/** @property VWSS_OT_EPG_EVENT
 *
 * EPG item
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_OBJECT_ID,  #VWSS_PROP_EV_LOCATOR, #VWSS_PROP_EV_URL,
 * #VWSS_PROP_EV_CH_LOCATOR, #VWSS_PROP_CH_DVB_NETWORK_ID,
 * #VWSS_PROP_CH_DVB_TS_ID, #VWSS_PROP_CH_DVB_SERVICE_ID, #VWSS_PROP_EV_CH_NUM,
 * #VWSS_PROP_EV_CH_NAME, #VWSS_PROP_EV_NAME, #VWSS_PROP_EV_GENRE,
 * #VWSS_PROP_EV_SUBGENRE, #VWSS_PROP_EV_RATING, #VWSS_PROP_SERIES_ID,
 * #VWSS_PROP_SSTIME, #VWSS_PROP_SETIME, #VWSS_PROP_SDURATION, #VWSS_PROP_PRICE,
 * #VWSS_PROP_SYNOPSIS, #VWSS_PROP_EXT_SYNOPSIS, #VWSS_PROP_EV_CH_SERVICE_TYPE,
 * #VWSS_PROP_EV_CH_FAV_NUM, #VWSS_PROP_CGMS_A,#VWSS_PROP_NR_AUDIO_STREAMS,
 * #VWSS_PROP_PREBUY_WINDOW, #VWSS_PROP_POSTBUY_WINDOW, #VWSS_PROP_TEL_CODE,
 * #VWSS_PROP_AUDIO_TYPE, #VWSS_PROP_PARENT_CH_LOCATOR, #VWSS_PROP_MARKETING_MSG,

 * #VWSS_PROP_EV_FLAGS, #VWSS_PROP_EV_FLAGS, #VWSS_PROP_FLAG_RECORDABLE,
 * #VWSS_PROP_FLAG_PPV, #VWSS_PROP_FLAG_LANGUAGE_SUBTITLE,
 * #VWSS_PROP_FLAG_HARD_OF_HEARING_SUBTITLE, #VWSS_PROP_FLAG_HIGH_DEF,
 * #VWSS_PROP_FLAG_AUDIO_DESC, #VWSS_PROP_FLAG_WIDESCREEN,
 * #VWSS_PROP_FLAG_COPY_PROTECTED, #VWSS_PROP_FLAG_IS_LINKED,
 * #VWSS_PROP_FLAG_DOLBY_DIGITAL, #VWSS_PROP_FLAG_ALLOW_ANALOG_TAPING,
 * #VWSS_PROP_FLAG_NEW_SHOW, #VWSS_PROP_FLAG_CURRENT_SERIES, #VWSS_PROP_FLAG_IPPV,
 * #VWSS_PROP_FLAG_OPPV, #VWSS_PROP_FLAG_SPECIAL_EVENT, #VWSS_PROP_FLAG_IS_PARENT,
 * #VWSS_PROP_FLAG_IS_CHILD, #VWSS_PROP_FLAG_IS_TRACKABLE,
 * #VWSS_PROP_FLAG_HAS_RERUNS, #VWSS_PROP_FLAG_RENTABLE, #VWSS_PROP_FLAG_FIRST_RUN,

 * #VWSS_PROP_BASE_TYPE, #VWSS_PROP_BOOKING_TIME, #VWSS_PROP_BOOKING_TYPE,
 * #VWSS_PROP_BOOKING_DISK_QUOTA_NAME, #VWSS_PROP_BOOKING_SGDURATION,
 * #VWSS_PROP_BOOKING_EGDURATION, #VWSS_PROP_BOOKED_AS_OPPV,
 * #VWSS_PROP_BSTATUS_ACTIVE, #VWSS_PROP_BSTATUS_KEEP, #VWSS_PROP_BSTATUS_LOCK,
 * #VWSS_PROP_ESDURATION, #VWSS_PROP_IS_SERIES_LINKED,
 * #VWSS_PROP_PDL_PLAYBACK_AVAILABLE, #VWSS_PROP_PUSH_PUBLISH_TIME,
 * #VWSS_PROP_PUSH_EXPIRY_START, #VWSS_PROP_PUSH_EXPIRY_END,
 * #VWSS_PROP_PDL_DOWNLOAD_STATUS, #VWSS_PROP_CDS_RT_ID,
 * #VWSS_PROP_CDS_RS_ID

 * #VWSS_PROP_RSTIME, #VWSS_PROP_RDURATION, #VWSS_PROP_CONTENT_SIZE,
 * #VWSS_PROP_REC_STATUS, #VWSS_PROP_REC_FAILED, #VWSS_PROP_REC_CONTENT_STATUS,
 * #VWSS_PROP_REC_EXCEPTION, #VWSS_PROP_REC_STATE,

 * #VWSS_PROP_LAST_PLAYBACK_POS,#VWSS_PROP_BOOKING_IS_VIEWED,

 * #VWSS_PROP_REMINDER_STATUS, #VWSS_PROP_IS_VCR_TIMER,
 *
 * #VWSS_PROP_BOOKING_SOURCE, #VWSS_PROP_PUSH_LOCATOR, VWSS_PROP_CANONICAL_NAME,

 * #VWSS_PROP_EV_CH_LOGO, #VWSS_PROP_SEASON_NR, #VWSS_PROP_EPISODE_NR,
 * #VWSS_PROP_FLAG_3D, #VWSS_PROP_FLAG_ADULT, #VWSS_PROP_ACTORS_CSV,
 * #VWSS_PROP_DIRECTORS_CSV, #VWSS_PROP_THUMBNAIL_URI, #VWSS_PROP_PIC_CDS_ID
 * #VWSS_PROP_EV_GROUP_ID, #VWSS_PROP_EV_SUBGROUP_ID, #VWSS_PROP_USER_RATING,
 * #VWSS_PROP_REL_YEAR, #VWSS_PROP_STAR_RATING, #VWSS_PROP_EPISODE_TITLE
 *
 * @note VWSS_PROP_EV_GROUP_PARENT and VWSS_PROP_EV_SUBGROUP parent will
 * never be received on the client side.
 *
 * #VWSS_PROP_EV_IS_COLLAPSED
 * #VWSS_PROP_EV_GROUP_PARENT
 * #VWSS_PROP_EV_SUBGROUP_PARENT
 *
 * @note VWSS_PROP_EV_CH_DVB is an internal property of VWSS and should never be
 * accessible by clients of VWSS.
 *
 * #VWSS_PROP_EV_CH_DVB
 * #VWSS_PROP_ESTIMATED_BIT_RATE
 */

/** @property VWSS_OT_REC_EVENT
 *
 * Recorded event
 *
 * @note Properties that are valid with this object are the same as
 * those of #VWSS_OT_EPG_EVENT
 */

/** @property VWSS_OT_DEVICE
 *
 * DLNA compliant device
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_DEV_NAME, #VWSS_PROP_DEV_ROOT_OBJ, #VWSS_PROP_DEV_SORT_CAPS,
 * #VWSS_PROP_DEV_TYPE, #VWSS_PROP_DEV_MFR, #VWSS_PROP_DEV_MODEL, #VWSS_PROP_DEV_IP,
 * #VWSS_PROP_RES_LIST
 */

/** @property VWSS_OT_INTERNAL_SVR
 *
 * @internal Object to reference count a cds_server struct
 *
 * @note Properties that are valid with this object are:
 *
 * VWSS_PROP_INTERNAL_SVR_PTR
 */

/** @property VWSS_OT_VIDEO_ITEM
 *
 * Video item
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_V_SERIES, #VWSS_PROP_V_EPISODE, #VWSS_PROP_V_THUMBNAIL,
 * #VWSS_PROP_V_SYNOPSIS, #VWSS_PROP_V_DIRECTOR_LIST, #VWSS_PROP_V_ACTOR_LIST,
 * #VWSS_PROP_V_RATING, #VWSS_PROP_V_COUNTRY, #VWSS_PROP_OBJECT_ID,
 * #VWSS_PROP_CLASS, #VWSS_PROP_TITLE, #VWSS_PROP_DATE, #VWSS_PROP_ALBUM,
 * #VWSS_PROP_GENRE, #VWSS_PROP_ICON, #VWSS_PROP_DESC, #VWSS_PROP_LONG_DESC,
 * #VWSS_PROP_RES_LIST
 */

/** @property VWSS_OT_AUDIO_ITEM
 *
 * Audio item
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_A_TRACK, #VWSS_PROP_A_ARTIST_LIST, #VWSS_PROP_A_COMPOSER,
 * #VWSS_PROP_A_ALBUM_ART, #VWSS_PROP_A_LYRICS, #VWSS_PROP_OBJECT_ID,
 * #VWSS_PROP_CLASS, #VWSS_PROP_TITLE, #VWSS_PROP_DATE, #VWSS_PROP_ALBUM,
 * #VWSS_PROP_GENRE, #VWSS_PROP_ICON, #VWSS_PROP_DESC, #VWSS_PROP_LONG_DESC,
 * #VWSS_PROP_RES_LIST
 */

/** @property VWSS_OT_IMAGE_ITEM
 *
 * Image item
 *
 * @note Properties that are valid with this object are:
 *
 #VWSS_PROP_OBJECT_ID, #VWSS_PROP_CLASS, #VWSS_PROP_TITLE, #VWSS_PROP_DATE,
 #VWSS_PROP_ALBUM, #VWSS_PROP_GENRE, #VWSS_PROP_ICON, #VWSS_PROP_DESC,
 #VWSS_PROP_LONG_DESC, #VWSS_PROP_RES_LIST
 */

/** @property VWSS_OT_CONTAINER_ITEM
 *
 * Container item that can be browsed
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_OBJECT_ID, VWSS_PROP_INTERNAL_SVR, #VWSS_PROP_CLASS.
 * #VWSS_PROP_TITLE, #VWSS_PROP_DATE, #VWSS_PROP_ALBUM, #VWSS_PROP_GENRE,
 * #VWSS_PROP_ICON, #VWSS_PROP_DESC, #VWSS_PROP_LONG_DESC, #VWSS_PROP_CHILD_COUNT
 */

/** @property VWSS_OT_OTHER_ITEM
 *
 * Uncategorised item
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_OBJECT_ID, #VWSS_PROP_CLASS, #VWSS_PROP_TITLE, #VWSS_PROP_DATE,
 * #VWSS_PROP_ALBUM, #VWSS_PROP_GENRE, #VWSS_PROP_ICON, #VWSS_PROP_DESC,
 * #VWSS_PROP_LONG_DESC, #VWSS_PROP_RES_LIST
 */

/** @property VWSS_OT_RESOURCE
 *
 * A CDS item's resource
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_RES_LOCATOR, #VWSS_PROP_RES_SIZE, #VWSS_PROP_RES_MIME_TYPE,
 * #VWSS_PROP_RES_DLNA_PN, #VWSS_PROP_RES_WIDTH, #VWSS_PROP_RES_HEIGHT,
 * #VWSS_PROP_RES_COLOR_DEPTH, #VWSS_PROP_RES_DURATION,
 * #VWSS_PROP_SUPPORTED_FORMAT, #VWSS_PROP_RES_DLNA_OP_TIME,
 * #VWSS_PROP_RES_DLNA_OP_BYTE, #VWSS_PROP_RES_DLNA_PS, #VWSS_PROP_RES_DLNA_CI,
 * #VWSS_PROP_RES_DLNA_FLAGS, #VWSS_PROP_RES_DLNA_FLAGS_SP,
 * #VWSS_PROP_RES_DLNA_FLAGS_LOP_NPT, #VWSS_PROP_RES_DLNA_FLAGS_LOP_BYTES,
 * #VWSS_PROP_RES_DLNA_FLAGS_PLAY_CONT, #VWSS_PROP_RES_DLNA_FLAGS_S0_INC,
 * #VWSS_PROP_RES_DLNA_FLAGS_SN_INC, #VWSS_PROP_RES_DLNA_FLAGS_TM_S,
 * #VWSS_PROP_RES_DLNA_FLAGS_TM_I, #VWSS_PROP_RES_DLNA_FLAGS_TM_B,
 * #VWSS_PROP_RES_DLNA_FLAGS_HTTP_STALL, #VWSS_PROP_RES_DLNA_FLAGS_V1_5,
 * #VWSS_PROP_RES_DLNA_FLAGS_LP, #VWSS_PROP_RES_DLNA_FLAGS_CBFDS,
 * #VWSS_PROP_RES_DLNA_FLAGS_CLDS, #VWSS_PROP_RES_SEEK_BY_BYTE,
 * #VWSS_PROP_RES_TYPE
 */

/** @property VWSS_OT_ACTOR
 *
 * An actor
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_V_ACTOR_NAME, #VWSS_PROP_V_ACTOR_ROLE
 */

/** @property VWSS_OT_ARTIST
 *
 * An artist
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_A_ARTIST_NAME, #VWSS_PROP_A_ARTIST_ROLE
 */

/** @property VWSS_OT_UPDATE
 *
 * Object contains update information
 *
 * @note Properties that are valid with this object are the same as
 * those of #VWSS_OT_EPG_EVENT. Also #VWSS_PROP_MODIFIED_OBJECT.
 */

/** @property VWSS_OT_BOOKING
 *
 * A SRS Booking object
 *
 * @note Properties that are valid with this object are the following in addition
 * to the properties that are valid with #VWSS_OT_EPG_EVENT:
 *
 * #VWSS_PROP_OBJECT_ID, #VWSS_PROP_SRS_TITLE, #VWSS_PROP_SRS_CLASS,
 * #VWSS_PROP_SRS_PRIORITY, #VWSS_PROP_SRS_DES_PRIORITY
 * #VWSS_PROP_SRS_REC_DST, #VWSS_PROP_SRS_REC_DST_MEDIA, #VWSS_PROP_SRS_DES_QUALITY,
 * #VWSS_PROP_SRS_CDS_ID, #VWSS_PROP_SRS_CHAN_ID, #VWSS_PROP_SRS_START_TIME
 * #VWSS_PROP_SRS_FREQUENCY, #VWSS_PROP_SRS_ACTIVE_PERIOD
 * #VWSS_PROP_SRS_DURATION, #VWSS_PROP_SRS_PROG_CODE, #VWSS_PROP_SRS_MATCHING_ID,
 * #VWSS_PROP_SRS_RATING_LIMIT, #VWSS_PROP_SRS_DUR_LIMIT,
 * #VWSS_PROP_SRS_DUR_LIMIT_EFFECT, #VWSS_PROP_SRS_SCH_STATE,
 * #VWSS_PROP_SRS_CURR_ERRORS, #VWSS_PROP_SRS_ABNORMAL_TASKS,
 * #VWSS_PROP_SRS_RS_TASK_COUNT, #VWSS_PROP_SRS_RT_SCH_ID,
 * #VWSS_PROP_SRS_RT_CHAN_ID, #VWSS_PROP_SRS_RT_START_TIME,
 * #VWSS_PROP_SRS_RT_DURATION, #VWSS_PROP_SRS_RT_PROG_CODE
 * #VWSS_PROP_SRS_RT_REC_QUALITY, #VWSS_PROP_SRS_RT_MATCHED_ID
 * #VWSS_PROP_SRS_RT_MATCHED_RATING, #VWSS_PROP_SRS_RT_DUR_LIMIT
 * #VWSS_PROP_SRS_RT_DUR_LIMIT_EFFECT, #VWSS_PROP_SRS_RT_STATE,
 * #VWSS_PROP_SRS_RT_PHASE, #VWSS_PROP_SRS_RT_SDT_MET,
 * #VWSS_PROP_SRS_RT_EDT_MET, #VWSS_PROP_SRS_RT_RECORDING,
 * #VWSS_PROP_SRS_RT_BITS_RECD, #VWSS_PROP_SRS_RT_BITS_MISS,
 * #VWSS_PROP_SRS_RT_FB_RECD, #VWSS_PROP_SRS_RT_LB_RECD, #VWSS_PROP_SRS_RT_FTL_ERR,
 * #VWSS_PROP_SRS_RT_CURR_ERRORS, #VWSS_PROP_SRS_RT_ERR_HIST,
 * #VWSS_PROP_SRS_RT_PENDING_ERR, #VWSS_PROP_SRS_RT_INFO_LIST,
 * #VWSS_PROP_SRS_RT_ID
 */

/** @property VWSS_OT_PIC
 *
 * A Programme Information Cache object
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_EV_LOCATOR, #VWSS_PROP_EV_CH_LOCATOR, #VWSS_PROP_EV_CH_NUM,
 * #VWSS_PROP_EV_CH_NAME, #VWSS_PROP_EV_NAME, #VWSS_PROP_EV_GENRE,
 * #VWSS_PROP_EV_SUBGENRE, #VWSS_PROP_EV_RATING, #VWSS_PROP_SERIES_ID,
 * #VWSS_PROP_SSTIME, #VWSS_PROP_SETIME, #VWSS_PROP_SDURATION, #VWSS_PROP_SYNOPSIS,
 * #VWSS_PROP_EV_CH_SERVICE_TYPE, #VWSS_PROP_CGMS_A, #VWSS_PROP_NR_AUDIO_STREAMS,
 * #VWSS_PROP_AUDIO_TYPE, #VWSS_PROP_PARENT_CH_LOCATOR, #VWSS_PROP_MARKETING_MSG,
 * #VWSS_PROP_FLAG_LANGUAGE_SUBTITLE, #VWSS_PROP_FLAG_HIGH_DEF,
 * #VWSS_PROP_FLAG_AUDIO_DESC, #VWSS_PROP_FLAG_WIDESCREEN,
 * #VWSS_PROP_FLAG_COPY_PROTECTED, #VWSS_PROP_FLAG_IS_LINKED,
 * #VWSS_PROP_FLAG_DOLBY_DIGITAL, #VWSS_PROP_FLAG_ALLOW_ANALOG_TAPING,
 * #VWSS_PROP_FLAG_IPPV, #VWSS_PROP_FLAG_OPPV, #VWSS_PROP_PUSH_PUBLISH_TIME,
 * #VWSS_PROP_PUSH_EXPIRY_START, #VWSS_PROP_PUSH_EXPIRY_END,
 * #VWSS_PROP_THUMBNAIL_URI, #VWSS_PROP_ACTORS_CSV,
 * #VWSS_PROP_DIRECTORS_CSV, #VWSS_PROP_SEASON_NR, #VWSS_PROP_EPISODE_NR,
 * #VWSS_PROP_CH_LOGO, #VWSS_PROP_FLAG_ADULT, #VWSS_PROP_FLAG_3D,
 * #VWSS_PROP_OBJECT_ID
 */

/** @property VWSS_OT_SIGNUP
 *
 * A SIGNUP object
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_SU_URI, #VWSS_PROP_SU_TYPE, #VWSS_PROP_SU_KEEP_STATUS
 *
 */

/** @property VWSS_OT_FAV_CHAN
 *
 * EPG Favorite channel object
 *
 * @note Properties that are valid with this object are:
 *
 * #VWSS_PROP_OBJECT_ID, #VWSS_PROP_CH_LOCATOR, #VWSS_PROP_CH_DVB_NETWORK_ID,
 * #VWSS_PROP_CH_DVB_TS_ID, #VWSS_PROP_CH_DVB_SERVICE_ID, #VWSS_PROP_CH_URL,
 * #VWSS_PROP_CH_NUM, #VWSS_PROP_CH_NAME, #VWSS_PROP_CH_PROVIDER,
 * #VWSS_PROP_CH_GENRE, #VWSS_PROP_CH_DESCRIPTION, #VWSS_PROP_CH_SUBGENRE,
 * #VWSS_PROP_CH_ICON, #VWSS_PROP_UNFOCUSED_CH_ICON, #VWSS_PROP_CH_SERVICE_TYPE,
 * #VWSS_PROP_CH_OWNING_CMS, #VWSS_PROP_CH_FAV_NUM, #VWSS_PROP_CH_FLAGS,
 * #VWSS_PROP_CH_FLAG_RECORDABLE, #VWSS_PROP_CH_FLAG_PREFERRED_CA,
 * #VWSS_PROP_CH_FLAG_HAS_CA, #VWSS_PROP_CH_FLAG_PIN_PROTECTED,
 * #VWSS_PROP_CH_FLAG_PIN_PROTECTED_AT_NIGHT, #VWSS_PROP_CH_FLAG_MANUALLY_ADDED,
 * #VWSS_PROP_CH_FLAG_IN_BOUQUET, #VWSS_PROP_CH_FLAG_IS_SUBSCRIBED,
 * #VWSS_PROP_CH_FLAG_HIDDEN_FROM_GUIDE, #VWSS_PROP_REF_OBJ_ID
 *
 * @note VWSS_PROP_CH_DVB is an internal property of VWSS and should never be
 * accessible by clients of VWSS.
 *
 * #VWSS_PROP_CH_DVB
 */

/** @property VWSS_OT_STORAGE_DEV
 *
 * A STORAGE_DEV object
 *
 * @note Properties that are valid with this object are:
 *
 *  #VWSS_PROP_OBJECT_ID, #VWSS_PROP_CLASS, #VWSS_PROP_TITLE
 *
 */

/** @property VWSS_OT_REMOTE_REC_EV
 *
 * @internal Object for remote REC events
 *
 * @note Properties that are valid with this object are:
 *
 *  #VWSS_PROP_OBJECT_ID. #VWSS_PROP_EV_LOCATOR, #VWSS_PROP_EV_CH_LOCATOR,
 *  #VWSS_PROP_EV_CH_NUM, #VWSS_PROP_EV_CH_NAME, #VWSS_PROP_EV_NAME,
 *  #VWSS_PROP_EV_GENRE, #VWSS_PROP_EV_SUBGENRE, #VWSS_PROP_EV_RATING,
 *  #VWSS_PROP_SERIES_ID, #VWSS_PROP_SSTIME, #VWSS_PROP_SETIME,
 *  #VWSS_PROP_SDURATION, #VWSS_PROP_SYNOPSIS, #VWSS_PROP_EV_CH_SERVICE_TYPE,
 *  #VWSS_PROP_EV_CH_FAV_NUM, #VWSS_PROP_EV_CH_FAV_NUM, #VWSS_PROP_CGMS_A,
 *  #VWSS_PROP_NR_AUDIO_STREAMS, #VWSS_PROP_AUDIO_TYPE,
 *  #VWSS_PROP_PARENT_CH_LOCATOR, #VWSS_PROP_MARKETING_MSG, #VWSS_PROP_STAR_RATING,
 *  #VWSS_PROP_REL_YEAR, #VWSS_PROP_FLAG_LANGUAGE_SUBTITLE,
 *  #VWSS_PROP_FLAG_HIGH_DEF, #VWSS_PROP_FLAG_AUDIO_DESC,
 *  #VWSS_PROP_FLAG_WIDESCREEN, #VWSS_PROP_FLAG_COPY_PROTECTED,
 *  #VWSS_PROP_FLAG_IS_LINKED, #VWSS_PROP_FLAG_DOLBY_DIGITAL,
 *  #VWSS_PROP_FLAG_ALLOW_ANALOG_TAPING, #VWSS_PROP_FLAG_CURRENT_SERIES,
 *  #VWSS_PROP_FLAG_IPPV, #VWSS_PROP_FLAG_OPPV, #VWSS_PROP_FLAG_3D,
 *  #VWSS_PROP_FLAG_ADULT, #VWSS_PROP_FLAG_FIRST_RUN,
 *  #VWSS_PROP_CH_FLAG_PIN_PROTECTED, #VWSS_PROP_CH_FLAG_PIN_PROTECTED,
 *  #VWSS_PROP_BASE_TYPE, #VWSS_PROP_BOOKING_TIME, #VWSS_PROP_BOOKING_TYPE,
 *  #VWSS_PROP_BOOKING_DISK_QUOTA_NAME, #VWSS_PROP_BOOKING_SGDURATION,
 *  #VWSS_PROP_BOOKING_EGDURATION, #VWSS_PROP_BOOKING_SOURCE,
 *  #VWSS_PROP_BOOKED_AS_OPPV, #VWSS_PROP_BSTATUS_ACTIVE, #VWSS_PROP_BSTATUS_KEEP,
 *  #VWSS_PROP_BSTATUS_LOCK, #VWSS_PROP_ESDURATION,
 *  #VWSS_PROP_PDL_PLAYBACK_AVAILABLE, #VWSS_PROP_PDL_DOWNLOAD_STATUS,
 *  #VWSS_PROP_PUSH_PUBLISH_TIME, #VWSS_PROP_PUSH_EXPIRY_START,
 *  #VWSS_PROP_PUSH_EXPIRY_END, #VWSS_PROP_PUSH_LOCATOR, #VWSS_PROP_CANONICAL_NAME,
 *  #VWSS_PROP_RSTIME, #VWSS_PROP_RDURATION, #VWSS_PROP_CONTENT_SIZE,
 *  #VWSS_PROP_REC_STATUS, #VWSS_PROP_REC_FAILED, #VWSS_PROP_REC_CONTENT_STATUS,
 *  #VWSS_PROP_REC_EXCEPTION, #VWSS_PROP_REC_STATE, #VWSS_PROP_EV_CH_LOGO,
 *  #VWSS_PROP_SEASON_NR, #VWSS_PROP_EPISODE_NR, #VWSS_PROP_ACTORS_CSV,
 *  #VWSS_PROP_DIRECTORS_CSV, #VWSS_PROP_THUMBNAIL_URI, #VWSS_PROP_EPISODE_TITLE,
 *  #VWSS_PROP_LAST_PLAYBACK_POS, #, #VWSS_PROP_BOOKING_IS_VIEWED,
 *  #VWSS_PROP_REMINDER_STATUS, #VWSS_PROP_IS_VCR_TIMER, #VWSS_PROP_IS_PLAYING,
 *  #VWSS_PROP_BOOKING_DELETED_TIME, #VWSS_PROP_REMOTE_CDS_ID,
 *  #VWSS_PROP_IS_SERIES_LINKED_REMOTE
 */

/** User-Specific List Type */
enum vwss_usl_type
{
    VWSS_USL_UNDEF,
    VWSS_USL_FAV,
    VWSS_USL_LAST_VALUE
};

/** All properties */
enum vwss_property
{
/*   0 */
    VWSS_PROP_UNDEF,

    /* List of properties encapsulating all UPNP things, for all
     * object types */

    /* CDS generic */
    VWSS_PROP_OBJECT_ID, /**< CDS object ID (string) */

    /* Channel properties */
    VWSS_PROP_CH_LOCATOR,      /**< Service locator (locator) */
    VWSS_PROP_CH_NUM,          /**< Logical channel number (uint32) */
    VWSS_PROP_CH_NAME,         /**< Channel name (string) */
    VWSS_PROP_CH_GENRE,        /**< Channel genre (uint32) */
    VWSS_PROP_CH_PROVIDER,     /**< Channel provider (string) */
    VWSS_PROP_CH_URL,          /**< Channel URL (string) */
    VWSS_PROP_CH_DESCRIPTION,  /**< Channel description (string) */
    VWSS_PROP_CH_SUBGENRE,     /**< Channel subgenre (uint32) */
/*  10 */
    VWSS_PROP_CH_ICON,         /**< Channel icon (string) */
    VWSS_PROP_CH_SERVICE_TYPE, /**< Service type (uint32) */
    VWSS_PROP_CH_OWNING_CMS,   /**< Owning CMS (uint32) */
    VWSS_PROP_CH_FAV_NUM,      /**< Favourite number for channel (uint32) */

    /* Channel flags */
    VWSS_PROP_CH_FLAGS,        /**< All channel flags (uint32).
                               * This allows us to map SIM_SI_SERVICE_PROPID_I_ALL_FLAGS */
    VWSS_PROP_CH_FLAG_RECORDABLE,    /**< Channel is recordable (uint32, bool) */
    VWSS_PROP_CH_FLAG_PREFERRED_CA,  /**< ?? (uint32, bool) */
    VWSS_PROP_CH_FLAG_HAS_CA,        /**< Channel has CA (uint32, bool) */
    VWSS_PROP_CH_FLAG_PIN_PROTECTED, /**< Channel has PIN protection (uint32, bool) */
    VWSS_PROP_CH_FLAG_PIN_PROTECTED_AT_NIGHT, /**< Channel has PIN protection at night (uint32, bool) */
/*  20 */
    VWSS_PROP_CH_FLAG_MANUALLY_ADDED, /**< This is a manually added channel (uint32, bool) */
    VWSS_PROP_CH_FLAG_IN_BOUQUET,     /**< Channel is in the users bouquet (uint32, bool) */
    VWSS_PROP_CH_FLAG_IS_SUBSCRIBED,  /**< User is subscribed for this channel (uint32, bool) */
    VWSS_PROP_CH_FLAG_HIDDEN_FROM_GUIDE, /**< Channel does not appear in the Guide (uint32, bool) */

    /* Event properties */
    VWSS_PROP_EV_LOCATOR,   /**< Event locator (locator) */
    VWSS_PROP_EV_NAME,      /**< Event name (string) */
    VWSS_PROP_EV_URL,       /**< Event URL (string) */
    VWSS_PROP_EV_GENRE,     /**< Genre (uint32) */
    VWSS_PROP_EV_SUBGENRE,  /**< Subgenre (uint32) */
    VWSS_PROP_EV_RATING,    /**< Rating (uint32) */
    /*  30 */
    VWSS_PROP_SSTIME,       /**< Scheduled start time (time) */
    VWSS_PROP_SETIME,       /**< Scheduled end time (time) */
    VWSS_PROP_SDURATION,    /**< Scheduled duration (s) (uint32) */
    VWSS_PROP_SERIES_ID,    /**< Series ID (locator) */
    VWSS_PROP_PRICE,        /**< Event price (uint32) */
    VWSS_PROP_SYNOPSIS,     /**< Event synopsis (string) */
    VWSS_PROP_EXT_SYNOPSIS, /**< Extended event synopsis (string) */
    VWSS_PROP_EV_CH_NUM,    /**< Events logical channel number (uint32) */
    VWSS_PROP_EV_CH_NAME,   /**< Events channel name (string) */
    VWSS_PROP_EV_CH_LOCATOR,     /**< Events channel locator (locator) */
    /*  40 */
    VWSS_PROP_EV_CH_SERVICE_TYPE, /**< Service type of events' channel (uint32) */
    VWSS_PROP_EV_CH_FAV_NUM,     /**< Favourite channel number (uint32) */
    VWSS_PROP_CGMS_A,            /**< CGMS-A bitfield (uint32) */
    VWSS_PROP_NR_AUDIO_STREAMS,  /**< Number of audio streams (uint32) */
    VWSS_PROP_PREBUY_WINDOW,     /**< Prebuy window (s) (uint32) */
    VWSS_PROP_POSTBUY_WINDOW,    /**< Postbuy window (s) (uint32) */
    VWSS_PROP_TEL_CODE,          /**< Telephone code associated with the event (uint32) */
    VWSS_PROP_AUDIO_TYPE,        /**< Event audio type (uint32) */
    VWSS_PROP_PARENT_CH_LOCATOR, /**< Parent channel locator (locator) */
    VWSS_PROP_MARKETING_MSG,     /**< Marketing message (string) */
    /*  50 */
    /* Event flags */
    VWSS_PROP_EV_FLAGS,        /**< All event (programme) flags (uint32).
                               * This allows us to map
                               * SIM_SI_PROGRAMME_PROPID_I_ALL_FLAGS and
                               * SIM_SI_PROGRAMME_INSTANCE_PROPID_I_ALL_FLAGS */
    VWSS_PROP_FLAG_RECORDABLE, /**< Event is recordable (uint32, bool) */
    VWSS_PROP_FLAG_PPV,        /**< Event is PPV (uint32, bool) */
    VWSS_PROP_FLAG_LANGUAGE_SUBTITLE, /**< Event has foreign subtitles (uint32, bool) */
    VWSS_PROP_FLAG_HARD_OF_HEARING_SUBTITLE, /**< Event has hard of
                                             * hearing subtitles (uint32, bool) */
    VWSS_PROP_FLAG_HIGH_DEF,   /**< Event is in High Definition (uint32, bool) */
    VWSS_PROP_FLAG_AUDIO_DESC, /**< Event has an audio description track (uint32, bool) */
    VWSS_PROP_FLAG_WIDESCREEN, /**< Event is in Widescreen (uint32, bool) */
    VWSS_PROP_FLAG_COPY_PROTECTED, /**< Event has copy protection (uint32, bool) */
    VWSS_PROP_FLAG_IS_LINKED,  /**< ?? (uint32, bool) */
    /*  60 */
    VWSS_PROP_FLAG_DOLBY_DIGITAL, /**< Event has a Dolby Digital track (uint32, bool) */
    VWSS_PROP_FLAG_ALLOW_ANALOG_TAPING, /**< Analog taping is allowed (uint32, bool) */
    VWSS_PROP_FLAG_NEW_SHOW,    /**< This is a new show (uint32, bool) */
    VWSS_PROP_FLAG_CURRENT_SERIES, /**< Event is in the current series (uint32, bool) */
    VWSS_PROP_FLAG_IPPV,       /**< Event available as impulse purchase (uint32, bool) */
    VWSS_PROP_FLAG_OPPV,       /**< Event available on order (uint32, bool) */
    VWSS_PROP_FLAG_SPECIAL_EVENT, /**< This is a special event (uint32, bool) */
    VWSS_PROP_FLAG_IS_PARENT,  /**< This is a parent event (uint32, bool) */
    VWSS_PROP_FLAG_IS_CHILD,   /**< This is a child event (uint32, bool) */
    VWSS_PROP_FLAG_IS_TRACKABLE, /**< ?? (uint32, bool) */
    /*  70 */
    VWSS_PROP_FLAG_HAS_RERUNS, /**< This event has reruns (uint32, bool) */
    VWSS_PROP_FLAG_RENTABLE,   /**< This event is rentable (uint32, bool) */

    /* Event properties created on booking */
    VWSS_PROP_BASE_TYPE,      /**< Manual or scheduled recording? (uint32) */
    VWSS_PROP_BOOKING_TIME,   /**< Time booked (time) */
    VWSS_PROP_BOOKING_TYPE,   /**< Booking type (uint32) */
    VWSS_PROP_BOOKING_DISK_QUOTA_NAME, /**< Disk quota (string) */
    VWSS_PROP_BOOKING_SGDURATION, /**< Start guard duration (ms) (uint32) */
    VWSS_PROP_BOOKING_EGDURATION, /**< End guard duration (ms) (uint32) */
    VWSS_PROP_BOOKED_AS_OPPV, /**< Booked as OPPV (uint32, bool) */
    VWSS_PROP_ESDURATION,     /**< Start extension duration (ms) (uint32) */

    /*  80 */
    /* Event flags created on booking */
    VWSS_PROP_BSTATUS_ACTIVE, /**< Booking is active (uint32, bool) */
    VWSS_PROP_BSTATUS_KEEP,   /**< Keep booking (uint32, bool) */
    VWSS_PROP_BSTATUS_LOCK,   /**< Lock booking (uint32, bool) */

    /* Event properties created on recording */
    VWSS_PROP_RSTIME,       /**< Recorded start time (time) */
    VWSS_PROP_RDURATION,    /**< Recorded duration (s) (uint32) */
    VWSS_PROP_CONTENT_SIZE, /**< Recorded content size (bytes) (uint64) */

    /* Event flags created on recording */
    VWSS_PROP_REC_STATUS,         /**< Record status (uint32) */
    VWSS_PROP_REC_FAILED,         /**< Recording failed (uint32, bool) */
    VWSS_PROP_REC_CONTENT_STATUS, /**< Content status (uint32) */
    VWSS_PROP_REC_EXCEPTION,      /**< Exception value (uint32) */
    /*  90 */
    VWSS_PROP_REC_STATE,          /**< Recording state (uint32) */

    /* Event properties from playback */
    VWSS_PROP_LAST_PLAYBACK_POS, /**< Last playback position (uint64).
                                 * The position is an offset in the file */

    VWSS_PROP_BOOKING_IS_VIEWED, /**< Is viewed (uint32, bool) */

    /* Reminder properties */
    VWSS_PROP_REMINDER_STATUS, /**< Reminder status (uint32) */
    VWSS_PROP_IS_VCR_TIMER,    /**< Is a VCR Timer reminder (uint32, bool) */

    /* Third Party browse properties */
    /* Device properties */
    VWSS_PROP_DEV_NAME,      /**< Device friendly name (string) */
    VWSS_PROP_DEV_ROOT_OBJ,  /**< Root object of a device (object) */
    VWSS_PROP_DEV_SORT_CAPS, /**< @deprecated This has been replaced by the function #VWSS_TPB_IsSortSupported
                             * Sort capabilities of a device (uint32) */

    /* Internal CDS Server object properties */
    VWSS_PROP_INTERNAL_SVR_PTR, /**< @internal CDS Server structure pointer.
                                * (pointer) */

    /* TPB Common Item properties */
    VWSS_PROP_CLASS,         /**< Full class of the item (string) */
    /* 100 */
    VWSS_PROP_TITLE,         /**< Title of the item (string) */
    VWSS_PROP_DATE,          /**< Date the item was created. (time) */
    VWSS_PROP_ALBUM,         /**< Name of the albums the item belongs
                             * to (string list) */
    VWSS_PROP_GENRE,         /**< Genres the item belongs to. (string list) */
    VWSS_PROP_ICON,          /**< A URI to the icon representing the item
                             * (locator) */
    VWSS_PROP_DESC,          /**< Description of the item (string) */
    VWSS_PROP_LONG_DESC,     /**< Long description of the item. (string) */
    VWSS_PROP_RES_LIST,      /**< List of resources associated with the item
                             * (list) */

    /* TPB Video item properties */
    VWSS_PROP_V_SERIES,      /**< Series the item belongs to. (string) */
    VWSS_PROP_V_EPISODE,     /**< Episode of a series the item belongs to (uint32) */
    /* 110 */
    VWSS_PROP_V_THUMBNAIL,   /**< Location of a thumbnail image representing the
                             * item. (locator) */
    VWSS_PROP_V_SYNOPSIS,    /**< The long description of the item if present or
                             * the description. (string) */
    VWSS_PROP_V_DIRECTOR_LIST,/**< List of directors (string list) */
    VWSS_PROP_V_ACTOR_LIST,  /**< List of actors (list) */
    VWSS_PROP_V_RATING,      /**< Rating of the item for parental control
                             * purposes. (string) */
    VWSS_PROP_V_COUNTRY,     /**< Identification of the region associated with
                             * the source of the item. (string) */

    /* TPB Audio item properties */
    VWSS_PROP_A_TRACK,       /**< Original CD track number (uint32) */
    VWSS_PROP_A_ARTIST_LIST, /**< List of artists (list) */
    VWSS_PROP_A_COMPOSER,    /**< Composer (string) */
    VWSS_PROP_A_ALBUM_ART,   /**< Location of the art for the album. (locator) */
    /* 120 */
    VWSS_PROP_A_LYRICS,      /**< Location of the lyrics for the item. (locator) */

    /* TPB Container properties */
    VWSS_PROP_INTERNAL_SVR,  /**< @internal Pointer to the CDS server structure
                             * (object) */
    VWSS_PROP_CHILD_COUNT,   /**< Number direct children of the item (uint32) */

    /* TPB res properties */
    VWSS_PROP_RES_LOCATOR,   /**< Location of the item resource. (locator) */
    VWSS_PROP_RES_SIZE,      /**< Size in bytes of the resource. (uint64) */
    VWSS_PROP_RES_MIME_TYPE, /**< MIME type of the resource. (string) */
    VWSS_PROP_RES_WIDTH,     /**< Width, in pixels, of the video/image portion
                             * of the resource. (uint32) */
    VWSS_PROP_RES_HEIGHT,    /**< Height, in pixels, of the video/image portion
                             * of the resource. (uint32) */
    VWSS_PROP_RES_COLOR_DEPTH,/**< Number of bits per pixel used to represent the
                             * video/image portion of the resource. (uint32) */
    VWSS_PROP_RES_DURATION,  /**< Duration (ms) of the resource. (uint32) */

    /* TPB Actor properties */
    /* 130 */
    VWSS_PROP_V_ACTOR_NAME,  /**< Name of the actor (string) */
    VWSS_PROP_V_ACTOR_ROLE,  /**< Role of the actor (string) */

    /* TPB Artist properties */
    VWSS_PROP_A_ARTIST_NAME, /**< Name of the artist (string) */
    VWSS_PROP_A_ARTIST_ROLE, /**< Role of the artist (string) */

    /* Update object properties */
    VWSS_PROP_MODIFIED_OBJECT, /**< Reference to the object this update
                               * relates to (object) */

    /* TPB res property */
    VWSS_PROP_RES_DLNA_PN, /**< DLNA profile of the resource. (string) */

    /* extra TPB video properties */
    VWSS_PROP_V_SEASON,  /**< Season number the item belongs to (uint32) */
    VWSS_PROP_V_REL_YEAR,  /**< Release year of the video (uint32_t) */
    VWSS_PROP_V_USER_RATING, /**< Rating of the video defined by viewers (string) */
    VWSS_PROP_V_GENRE, /**< Genre of the video (uint32_t) */
    /* 140 */
    VWSS_PROP_V_SUBGENRE, /**< Subgenre of the video (uint32_t) */

    /* SRS Base properties */
    VWSS_PROP_SRS_TITLE, /**< Name of the booked item (string) */
    VWSS_PROP_SRS_CLASS, /**< Class of the booking (string) */

    /* SRS Priority properties */
    VWSS_PROP_SRS_PRIORITY, /**< Priority level of the associated booking (string) */
    VWSS_PROP_SRS_DES_PRIORITY, /**< Desired priority level of the associated
                                * booking (string) */

    /* SRS Output control properties */
    VWSS_PROP_SRS_REC_DST, /**< Storage unit for recording (string) */
    VWSS_PROP_SRS_REC_DST_MEDIA, /**< Media used for recording (string) */
    VWSS_PROP_SRS_DES_QUALITY, /**< Desired recording quality level(s) (string) */

    /* SRS Content Identification Related Properties */
    VWSS_PROP_SRS_CDS_ID, /**< CDS object ID (string) */
    VWSS_PROP_SRS_CHAN_ID, /**< Scheduled channel info (locator) */
    /* 150 */
    VWSS_PROP_SRS_START_TIME, /**< Date/day and time of recording
                              * (mdate or time in, time out) */
    VWSS_PROP_SRS_FREQUENCY, /**< Frequency of recording (uint32).
                             * @note This property is not an independent
                             * UPnP property */
    VWSS_PROP_SRS_DURATION, /**< Scheduled duration of recording (s) (uint32) */
    VWSS_PROP_SRS_PROG_CODE, /**< Program code provided by guide (locator) */

    /* SRS Matching Content Criteria Properties */
    VWSS_PROP_SRS_MATCHING_ID, /**< Unique ID of a program or series (string)*/

    /* SRS Matching Qualifying Criteria Properties */
    VWSS_PROP_SRS_RATING_LIMIT, /**< Maximum allowed rating (uint32) */

    /* SRS Content Control Properties */
    VWSS_PROP_SRS_DUR_LIMIT, /**< Maximum allowed duration of the
                             * recording (s) (uint32) */
    VWSS_PROP_SRS_DUR_LIMIT_EFFECT, /**< Behaviour of record schedule when
                                    * content duration exceeds the specified
                                    * value (string) */

    /* SRS Schedule State Properties */
    VWSS_PROP_SRS_SCH_STATE, /**< Indicates overall state of the record
                             * schedule (string) */
    VWSS_PROP_SRS_CURR_ERRORS, /**< Current error(s) that cause the schedule to
                               * be in the ERROR state (string list) */
    /* 160 */
    VWSS_PROP_SRS_ABNORMAL_TASKS, /**< Indicates if abnormal task exists (bool) */

    /* SRS Statistics Properties */
    VWSS_PROP_SRS_RS_TASK_COUNT, /**< Number of associated record tasks (uint32) */
    /* SRS Task General Properties */
    VWSS_PROP_SRS_RT_SCH_ID, /**< ID of the record schedule (string)*/
    /* SRS Task Content Identification Properties */
    VWSS_PROP_SRS_RT_CHAN_ID, /**< Actual channel ID for record task (locator) */
    VWSS_PROP_SRS_RT_START_TIME, /**< Actual start date, time of record task (time) */
    VWSS_PROP_SRS_RT_DURATION, /**< Actual duration of record task (uint32) */
    VWSS_PROP_SRS_RT_PROG_CODE, /**< Actual program code of the record task (locator) */
    VWSS_PROP_SRS_RT_REC_QUALITY, /**< Quality level of a record task (string) */

    /* SRS Task Matched Content Criteria Properties */
    VWSS_PROP_SRS_RT_MATCHED_ID, /**< Matched ID of a program/series (string) */

    /* SRS Task Matched Qualifying Criteria Properties */
    VWSS_PROP_SRS_RT_MATCHED_RATING, /**< Actual rating of recording (uint32) */

    /* 170 */
    /* SRS Task Matched Content Control Properties */
    VWSS_PROP_SRS_RT_DUR_LIMIT, /**< Value of the duration limit of the
                                * parent record schedule (s) (uint32) */
    VWSS_PROP_SRS_RT_DUR_LIMIT_EFFECT, /**< Value of the duration limit effect of
                                       * parent record schedule (string) */
    /* SRS Task State Properties */
    VWSS_PROP_SRS_RT_STATE, /**< overall state of the record task (string)*/
    VWSS_PROP_SRS_RT_PHASE, /**< Current phase of a record task (string)*/
    VWSS_PROP_SRS_RT_SDT_MET, /**< Indicates if actual start date and time is
                              * met (bool) */
    VWSS_PROP_SRS_RT_EDT_MET, /**< Indicates if actual end date and time is
                              * met (bool) */
    VWSS_PROP_SRS_RT_RECORDING, /**< Indicates if a device's record destination is
                                * recording the content identified by a record
                                * task (bool) */
    VWSS_PROP_SRS_RT_BITS_RECD, /**< Indicates whether some portion of the
                                * content has been recorded (bool) */
    VWSS_PROP_SRS_RT_BITS_MISS, /**< Indicates whether some portion of the
                                * content has not been recorded (bool) */
    VWSS_PROP_SRS_RT_FB_RECD, /**< Indicates whether the first portion of the
                              * content has been recorded (bool) */
    /* 180 */
    VWSS_PROP_SRS_RT_LB_RECD, /**< Indicates whether ending portion of the
                              * content has been recorded (bool) */
    VWSS_PROP_SRS_RT_FTL_ERR, /**< Indicates whether fatal error occurred (bool) */
    VWSS_PROP_SRS_RT_CURR_ERRORS, /**< Errors preventing the recording
                                  * task (string list) */
    VWSS_PROP_SRS_RT_ERR_HIST, /**< Errors that have prevented the recording task
                               * from completing successfully (string list) */
    VWSS_PROP_SRS_RT_PENDING_ERR, /**< Errors that may prevent the recording task
                                  * from completing successfully (string list) */
    VWSS_PROP_SRS_RT_INFO_LIST, /**< Additional conditions detected but will not
                                * block the record task (string list) */

    /* SRS NDS proprietary */
    VWSS_PROP_SRS_RT_ID, /**< Only used when doing a QUERY.CONTENTID booking
                         * by series ID. A recordTask ID within the series
                         * to book. NDS proprietary. (string) */
    VWSS_PROP_IS_SERIES_LINKED, /**< Booking is series linked (uint32) */

    VWSS_PROP_PDL_PLAYBACK_AVAILABLE, /**< Indicates if a PDL booking is playable
                                      * (bool) */

    /* PVOD properties */
    VWSS_PROP_PUSH_PUBLISH_TIME, /**< PVOD visibility window start time (time) */
    /* 190 */
    VWSS_PROP_PUSH_EXPIRY_START, /**< PVOD expiry window start time (time) */
    VWSS_PROP_PUSH_EXPIRY_END,   /**< PVOD expiry window end time (time) */

    VWSS_PROP_PDL_DOWNLOAD_STATUS, /**< PDL Download status (uint32) */

    /* TPB device properties */
    VWSS_PROP_DEV_INT_SORT_CAPS, /**< @internal Device sort capabilities (uint32) */
    VWSS_PROP_DEV_TYPE,  /**< UPnP device type (string) */
    VWSS_PROP_DEV_MFR,   /**< Manufacturer (string) */
    VWSS_PROP_DEV_MODEL, /**< Model (string) */
    VWSS_PROP_DEV_IP,    /**< IP address (string) */

    VWSS_PROP_CDS_RT_ID, /**< ID of an SRS Record Task booking. Available
                         * as a CDS property (string) */
    VWSS_PROP_CDS_RS_ID, /**< ID of an SRS Record Schedule booking. Available
                         * as a CDS property (string) */

    /* 200 */
    VWSS_PROP_BOOKING_SOURCE, /**< describes how the booking was made */
    VWSS_PROP_PUSH_LOCATOR,   /**< PVOD locator handle: used by the SP Client
                              * to avoid importing Push recordings that have
                              * already been recorded successfully on the SP
                              * Client */
    VWSS_PROP_CANONICAL_NAME, /**< The event name to be used for sorting */

    /* Event properties for a recording */
    VWSS_PROP_EV_CH_LOGO, /**< Recorded service icon (string) */
    VWSS_PROP_SEASON_NR, /**< Season number (uint32) */
    VWSS_PROP_EPISODE_NR, /**< Episode number (uint32) */
    VWSS_PROP_FLAG_3D, /**< Event is in 3D (bool) */
    VWSS_PROP_FLAG_ADULT, /**< Event is adult content (bool) */
    VWSS_PROP_ACTORS_CSV, /**< Comma separated list of actors (string) */
    VWSS_PROP_DIRECTORS_CSV, /**< Comma separated list of directors (string) */
/* 210 */
    VWSS_PROP_THUMBNAIL_URI, /**< URI to the icon representing the item (string) */
    VWSS_PROP_PIC_CDS_ID, /**< CDS ID of the associated PCAT Item object (string) */

    VWSS_PROP_SUPPORTED_FORMAT, /**< Indicates whether the item is in a format
                                *   supported by the STB. (bool) */

    /* DLNA parameters extracted from res@protocolInfo */
    VWSS_PROP_RES_DLNA_OP_TIME, /**< Time-based seek support flag (bool) */
    VWSS_PROP_RES_DLNA_OP_BYTE, /**< Byte-based seek support flag (bool) */
    VWSS_PROP_RES_DLNA_PS, /**< Comma separated list of supported play speeds (string) */
    VWSS_PROP_RES_DLNA_CI, /**< Conversion indicator flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS, /**< The entire DLNA flags parameter (string) */
    VWSS_PROP_RES_DLNA_FLAGS_SP, /**< Sender paced flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_LOP_NPT, /**< Limited operations time-based seek flag (bool) */
/* 220 */
    VWSS_PROP_RES_DLNA_FLAGS_LOP_BYTES, /**< Limited operations byte-based seek flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_PLAY_CONT, /**< DLNA PlayContainer flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_S0_INC, /**< UCDAM S0 increasing flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_SN_INC, /**< UCDAM SN increasing flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_TM_S, /**< Streaming mode flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_TM_I, /**< Interactive mode flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_TM_B, /**< Background mode flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_HTTP_STALL, /**< HTTP connection stalling flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_V1_5, /**< DLNA v1.5 versioning flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_LP, /**< Link protected content flag (bool) */
/* 230 */
    VWSS_PROP_RES_DLNA_FLAGS_CBFDS, /**< Cleartext byte full data seek flag (bool) */
    VWSS_PROP_RES_DLNA_FLAGS_CLDS, /**< Cleartext limited data seek flag (bool) */
    VWSS_PROP_RES_SEEK_BY_BYTE, /**< True if #VWSS_PROP_RES_DLNA_OP_BYTE is
                                *   present and true, otherwise false (bool) */
    VWSS_PROP_IS_PLAYING, /**< True if SP item is currently being played. */

    VWSS_PROP_EV_GROUP_ID,   /**< Collapsed group id (uint32) */
    VWSS_PROP_EV_SUBGROUP_ID, /**< Collapsed subgroup id (uint32) */

    VWSS_PROP_EV_IS_COLLAPSED,  /** True if the item has children (bool) */
    VWSS_PROP_EV_GROUP_PARENT,  /** Group parent id (bool) */
    VWSS_PROP_EV_SUBGROUP_PARENT,  /** Subgroup parent id (bool) */

    VWSS_PROP_SU_URI, /**< Signup URI (string) */
/* 240 */
    VWSS_PROP_SU_TYPE, /**< Signup type (uint32) */
    VWSS_PROP_SU_KEEP_STATUS, /**< Signup keep status (uint32, bool) */

    VWSS_PROP_BOOKING_DELETED_TIME, /**< The time and date when the item was
                                    * deleted. (time) */

    VWSS_PROP_REF_OBJ_ID, /**< Reference object ID, for favorite channels */
    VWSS_PROP_RES_TYPE,      /**< Resource type based on DLNA profile or MIME type,
                             * see #VWSS_TPB_RES_TYPE (uint32) */

    VWSS_PROP_STAR_RATING, /**< Star rating (uint32) */
    VWSS_PROP_REL_YEAR, /**< Release year (uint32) */
    VWSS_PROP_FLAG_FIRST_RUN, /**< First run (bool) */
    VWSS_PROP_EPISODE_TITLE, /**< Episode title (string) */

    VWSS_PROP_QUOTA_INFO, /**< Quota info - should have no value (string) */
/* 250 */
    VWSS_PROP_QUOTA_NAME, /**< Quota name (string) */
    VWSS_PROP_QUOTA_MAX_SIZE, /**< Quota max size (uint64) */
    VWSS_PROP_QUOTA_USED_SIZE, /**< Quota used size (uint64) */


    VWSS_PROP_CH_DVB,    /**< Service's DVB channel. CSV list of Network ID,
                         *   Transport Stream ID,Service ID (string). */
    VWSS_PROP_EV_CH_DVB, /**< Event's DVB channel.  CSV list of Network ID,
                         *   Transport Stream ID,Service ID (string). */
    VWSS_PROP_CH_DVB_NETWORK_ID, /**< Channel's DVB network id (uint32) */
    VWSS_PROP_CH_DVB_TS_ID,      /**< Channel's DVB transport stream id (uint32) */
    VWSS_PROP_CH_DVB_SERVICE_ID, /**< Channel's DVB service id (uint32) */

    VWSS_PROP_REMOTE_CDS_ID, /** Unique reference used for SharedPlanner remote
                              * items. The same booking should carry the same
                              * ID on any server that imports it. */

    VWSS_PROP_LOCAL_RSTIME, /**< Local version of Recorded start time (time) */
/* 260 */
    VWSS_PROP_LOCAL_SSTIME, /**< Local version of Scheduled start time (time) */

    VWSS_PROP_IS_SERIES_LINKED_REMOTE, /** Booking is series linked in the remote
                                        * container (bool)
                                        * NB: VWSS_PROP_IS_SERIES_LINKED is used
                                        * in the pvr container */
    VWSS_PROP_ESTIMATED_BIT_RATE, /** Used in estimating the disk space needed
                                     by a future booking (uint32). */

    VWSS_PROP_UNFOCUSED_CH_ICON, /**< Unfocused channel icon (string) */

    VWSS_PROP_SRS_ACTIVE_PERIOD, /**< The time period for which a recurring
                                     manual booking is valid. This specifies
                                     the start time of the period.
                                     The end time is infinity. (time) */

    VWSS_PROP_LASTVALUE
};

/** @deprecated use #VWSS_PROP_BOOKING_IS_VIEWED instead */
#define VWSS_PROP_PLAYBACK_COUNT     VWSS_PROP_BOOKING_IS_VIEWED

/** @deprecated use #VWSS_PROP_RES_DLNA_PN instead */
#define VWSS_PROP_RES_DLNA_PROF      VWSS_PROP_RES_DLNA_PN

/** List of all supported views of recordings.
 *
 * A view encapsulates the type of recording object and some basic
 * filters. It is represented in CDS via a dedicated container.
 */
enum vwss_rec_view
{
    VWSS_RV_UNDEF,

    /** All recordings and reminders on the server.
     * PCAT_CAT_FILTER_TYPE_PLATFORM_ALL_BOOKING_JOBS */
    VWSS_RV_ALL_ITEMS,
    /** All recordings on the server.
     * PCAT_CAT_FILTER_TYPE_RECORDED_BOOKING_JOBS */
    VWSS_RV_ALL_RECORDINGS,
    /** All reminders on the server.
     * PCAT_CAT_FILTER_TYPE_ALL_VRM_REMINDERS */
    VWSS_RV_ALL_REMINDERS,
    /** Recordings to be done on the server.
     * PCAT_CAT_FILTER_TYPE_SCHEDULED_BOOKINGS */
    VWSS_RV_ALL_FUTURE_BOOKINGS,
    /** All PIC (Programme Information Cache) items on the server.
     * PCAT_CAT_FILTER_TYPE_ALL_ITEMS */
    VWSS_RV_ALL_PIC_ITEMS,
    /** All viewable bookings on the server.
     * PCAT_CAT_FILTER_TYPE_VIEWABLE_BOOKINGS */
    VWSS_RV_ALL_VIEWABLE_BOOKINGS,
    /** Category based bookings on the server.
     * PCAT_CAT_FILTER_TYPE_UPC_CATEGORY_SEARCH */
    VWSS_RV_CATEGORY_SEARCH,
    /** Signup based bookings on the server.
     * PCAT_CAT_FILTER_TYPE_ALL_SIGNUP_JOBS */
    VWSS_RV_ALL_SIGNUPS,
    /** All scheduled and failed bookings on the server.
     * PCAT_CAT_FILTER_TYPE_SCHEDULED_AND_FAILED_BOOKINGS */
    VWSS_RV_SCHEDULED_AND_FAILED,
    /** All failed recordings on the server.
     * PCAT_CAT_FILTER_TYPE_FAILED_RECORD_BOOKINGS */
    VWSS_RV_FAILED_RECORDINGS,
    /** All series viewable bookings on the server.
     * PCAT_CAT_FILTER_TYPE_SERIES_VIEWABLE_BOOKINGS */
    VWSS_RV_SERIES_VIEWABLE_BOOKINGS,
    /** All one-off viewable bookings on the server.
     * PCAT_CAT_FILTER_TYPE_ONE_OFF_VIEWABLE_BOOKINGS */
    VWSS_RV_ONE_OFF_VIEWABLE_BOOKINGS,
    /** All PPV bookings on the server.
     * PCAT_CAT_FILTER_TYPE_PPV_BOOKING_JOBS */
    VWSS_RV_ALL_PPV_BOOKINGS,
    /** All failed and partial recordings on the server.
     * PCAT_CAT_FILTER_TYPE_CANCELLED_RECORDINGS */
    VWSS_RV_FAILED_AND_PART_REC_BOOKINGS,

    VWSS_RV_LASTVALUE
};

/** Base positions within a relative list to start returning results from.
 *
 *  The cursor is moved as appropriate.
 */
enum vwss_origin
{
   VWSS_ORIGIN_UNDEF,
   VWSS_ORIGIN_INITIAL, /**< Start at the first item in the list */
   VWSS_ORIGIN_CURRENT, /**< Start at the current cursor position in the list */
   VWSS_ORIGIN_FINAL,   /**< Start at the last item in the list */
   VWSS_ORIGIN_LAST_VALUE
};

/** Repetition setting of a manual repeating booking. */
enum vwss_rs_repetition_type
{
    VWSS_RS_REPETITION_UNDEF = 0u,
    VWSS_RS_REPETITION_ONCE,
    VWSS_RS_REPETITION_DAILY,
    VWSS_RS_REPETITION_WEEKLY,
    VWSS_RS_REPETITION_MON_FRI,
    VWSS_RS_REPETITION_SUN_THUR,
    VWSS_RS_REPETITION_SAT_SUN,
    VWSS_RS_REPETITION_LASTVALUE
};

/** Types of conflict that may be reported. */
enum vwss_conflict_type
{
   VWSS_CNFL_UNDEF,
   VWSS_CNFL_TUNER,      /**< Tuner not available. */
   VWSS_CNFL_DISK_QUOTA, /**< Disk space not available. */
   VWSS_CNFL_LASTVALUE
};

/** The state change for a conflict in a notification. */
enum vwss_cnfl_ntf_state
{
    VWSS_CNFL_NTF_STATE_UNDEF,
    VWSS_CNFL_NTF_STATE_ADDED,      /**< Conflict added. */
    VWSS_CNFL_NTF_STATE_UPDATED,    /**< Conflict updated. */
    VWSS_CNFL_NTF_STATE_REMOVED,    /**< Conflict removed. */
    VWSS_CNFL_NTF_STATE_LAST_VALUE,
};

/** Valid VWSS sort types.
 *
 * UPnP allows sorting to be done by any defined property. VWSS is
 * restricted by the source components on the sorts it can support,
 * which are listed here.
 *
 * In the sort namings, the highest priority sort is named
 * first. (i.e. in the sort implementation, the first named sort is
 * done last)
 */
enum vwss_sort_type
{
    VWSS_SORT_UNDEF,

    VWSS_SORT_NONE,                 /**< Default sort order */

    VWSS_SORT_BY_STIME,             /**< Sort by start time */
    VWSS_SORT_BY_EV_NAME,           /**< Sort by event name */
    VWSS_SORT_BY_CH_NAME,           /**< Sort by channel name */
    VWSS_SORT_BY_CH_NUM,            /**< Sort by logical channel number */
    VWSS_SORT_BY_FAV_NUM,           /**< Sort by favourite channel number */

    VWSS_SORT_BY_STIME_AND_CH_NUM,
        /**< Sort by start time and channel number
         * (SIM_SI_SORT_PROGRAMME_INSTANCES_BY_TIME_AND_SERVICE_NUMBER)
         *
         * - 08:00 ch 1: BBC News
         * - 08:00 ch 2: Grand Prix
         * - 08:30 ch 1: Weather
         * - 08:30 ch 2: Film
         */
    VWSS_SORT_BY_CH_NAME_AND_STIME, /**< Sort by channel name and start time
                                    * (PCAT_SORT_TYPE_CHANNEL_NAME)
                                    *
                                    * - BBC1 08:00 BBC News
                                    * - BBC1 08:30 Weather
                                    * - ITV  08:00 Grand Prix
                                    * - ITV  08:30 Film
                                    */
    VWSS_SORT_BY_EV_NAME_AND_STIME, /**< Sort by event name and start time
                                    * (PCAT_CAT_SORT_TYPE_ITEM_NAME)
                                    */

    VWSS_SORT_BY_TITLE,             /**< Sort by title */
    VWSS_SORT_BY_CLASS_AND_TITLE,   /**< Sort by class and then title
                                     *
                                     * - object.container Happy Days
                                     * - object.container Mork and Mindy
                                     * - object.item      Friends
                                     * - object.item      News Night
                                     */
    VWSS_SORT_BY_DATE,              /**< Sort by date */
    VWSS_SORT_BY_REL_YEAR,          /**< Sort items by release year */
    VWSS_SORT_BY_ARTIST,            /**< Sort items by artist name */

    VWSS_SORT_BY_EV_CNAME,          /**< Sort by canonical name */
    VWSS_SORT_BY_RSTIME,            /**< Sort by recorded start time */
    VWSS_SORT_BY_STIME_AND_EV_CNAME,/**< Sort by start time and can. name */
    VWSS_SORT_BY_UL_FAV_NUM,        /**< Sort user list by favourite channel number */

    VWSS_SORT_LASTVALUE
};

/** Sort directions.
 *
 * Sort direction is only specified in the C locale (LC_ALL=C).
 * Locale specific behaviour for the sort direction is undefined.
 */
enum vwss_sort_dir
{
    VWSS_SORT_DIR_UNDEF, /**< No sort direction is defined */

    VWSS_SORT_DIR_ASC,   /**< Sort in ascending order (A, B, C) */
    VWSS_SORT_DIR_DEC,   /**< Sort in descending order (C, B, A) */

    VWSS_SORT_DIR_LASTVALUE
};

/** VWSS sort orders
 *
 * Simply a combination of sort type, and direction.
 */
struct vwss_sort_order
{
    enum vwss_sort_type type;
    enum vwss_sort_dir dir;
};

/** Abstracted object type enumeration */
typedef enum vwss_objtype VWSS_OBJTYPE_E;

/** Abstracted property identifier type */
typedef enum vwss_property VWSS_PROP_E;

/** Abstracted views of recordings */
typedef enum vwss_rec_view VWSS_REC_VIEW_E;

/** Abstracted list origin type */
typedef enum vwss_origin VWSS_ORIGIN_E;

/** Abstracted conflict type */
typedef enum vwss_conflict_type VWSS_CNFL_TYPE;

/** Abstracted conflict notification type */
typedef enum vwss_cnfl_ntf_state VWSS_CNFL_NTFY_STATE;

/** Abstracted sort specification */
typedef struct vwss_sort_order VWSS_SORT_ORDER;

/** Abstracted object. Use this as a handle.
 *
 * See \ref VWSS_OBJ for interfaces that operate on objects.
 */
typedef uint32_t VWSS_OBJECT;

/** Abstracted list type.
 *
 * See \ref VWSS_LIST for interfaces that operate on objects.
 */
typedef uint32_t VWSS_LIST;

/** Abstracted list iterator.
 *
 * See \ref VWSS_LIST for interfaces that operate on objects. */
typedef uint32_t VWSS_LIST_IT;

/** Abstraction for RecordScheduleParts object.
 *
 * See \ref VWSS_RSP for interfaces that operate on
 * RecordScheduleParts.
 */
typedef uint32_t VWSS_RSP;

/** Abstraction for UpdateObject parameter bags.
 *
 * See \ref VWSS_UOPB for interfaces that operate on UpdateObject parameter bags.
 */
typedef uint32_t VWSS_UOPB;

/** Conflict resolution session handle.
 *
 * See \ref VWSS_MSCP_REC for interfaces that use this handle.
 */
typedef uint32_t VWSS_CR_HDL;

/** Invalid UOPB handle value. */
#define VWSS_UOPB_INVALID 0xFFFFFFFFu

/** Abstraction for a server side list (relative or absolute).
 *
 * See \ref VWSS_MSCP_EPG for interfaces that operate on remote lists.
 */
typedef uint32_t VWSS_REMOTE_LIST;

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* VWSS_MSCP_TYPES_H */
