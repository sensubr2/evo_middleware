/******************************************************************************
 *  Copyright (c) 2015  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : LPS
 *       File Name    : lps_dp_filters.c
 *       Author       : Shrinivas Kamath,
 *       Created      : 08/03/2015 01:12:31 PM
 *       Originated   :
 *       Description  : DP filter implementation for listing support
 *
 ******************************************************************************/
#include "string.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"
#include "xt_t048.h"

/* Nvram */
#include "memcfg.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "locator.h"
#include "system_common.h"
#include "service_common.h"

#include "dp_api.h"
#include "dp_db_planner.h"
#include "dp_internal.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "dp_db_util.h"

#include "lpsapi_common.h"
#include "lpsapi_list.h"
#include "lpsapi_signup.h"
#include "lps_dp_filters.h"
#include "lps_debug.h"

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

#define MASK_SERVICE_TRIPLET    (0X0000FFFFFFFFFFFF)

typedef SYSTEM_STATUS (*DP_XFilterFormatter)(UBYTE *sql_query, XULONG   xtv_evt_filter_data);

typedef struct _LPS_XFILTER_FORMATTER_MAP
{
    XTV_EVENT_XFILTER_TYPE          xfilter_type;               /* xtv list filter type     */
    DP_XFilterFormatter             xfilter_formatter;          /* DP query builder         */
} LPS_XFILTER_FORMATTER_MAP;

static SYSTEM_STATUS Remind_QueryFormatter( UBYTE  *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS ContentDownloadRegularEvents_QueryFormatter( UBYTE  *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS RecordingEvent_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS ReviewBufferEvents_QueryFormatter( UBYTE     *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS RecordedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS BookedFromRBEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS CDLAllEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS SeriesLinkAllEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS ShowableEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS HiddenEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS FailedBooking_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS BookedRecordEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS RegularEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS ViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS IPPVEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS CopyEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS History_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS SeriesRecordedViewed_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS SeriesRecordedNonViewed_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS AllSeriesRecorded_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS EventsWithKeep_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS NotViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS BookedForRecordEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS RecordedFullAndPartialEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS CurrentAndFutureRecordEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS SeriesLinkEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS ManualRecordOnceEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS ManualRecordAllEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS CDLEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS CDLNotViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS CDLOnlyBookedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS XpushAllEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS XpushViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS XpushNotViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS ContentRecordedAndDownloadedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS ContentRecordedAndDownloadedEventsRegular_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS FilterXPUSHByEventStatus_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS RecordedDownloadedAndViewed_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS RBFile1Events_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS RBBodyAndGTEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS RecordingAndStartingEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS CSEREvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS RecordingAndToBeStartedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS ContentFullyDownloadedAndFailedRegular_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS CDLNonFailedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS CDLNonFailedAndViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS EventStatus_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data);
static SYSTEM_STATUS AppendFilterType(XTV_EVENT_FILTER *xtv_evt_filter, UBYTE *sql_query);

static SYSTEM_STATUS AppendLimit(XTV_EVENT_FILTER *xtv_evt_filter, ULONG *list_size,
    UBYTE *sql_query);

static SYSTEM_STATUS AppendEventRef(XTV_EVENT_FILTER *xtv_evt_filter,
    UBYTE *sql_query);

static SYSTEM_STATUS AppendDurationWindow(XTV_EVENT_FILTER *xtv_evt_filter,
    UBYTE *sql_query);

static SYSTEM_STATUS AppendSignupID(XTV_EVENT_FILTER    *xtv_evt_filter,
                                    UBYTE               *sql_query);

static SYSTEM_STATUS AppendSortTypeFromXTVEventFilter(
                                XTV_EVENT_FILTER               *xtv_evt_filter,
                                UBYTE                          *sql_query);
static SYSTEM_STATUS AppendUCRID(XTV_EVENT_FILTER *xtv_evt_filter,
    UBYTE *sql_query);


#ifdef PPVR_SERIES_SUPPORTED
static SYSTEM_STATUS AppendCollectionFilter(XTV_COLLECTION_FILTER *collection_filter,
                                            UBYTE *sql_query);

#ifdef FEATURE_XPUSH
static SYSTEM_STATUS AppendCollectionEventFilter(XTV_COLLECTION_EVENT_FILTER *collection_event_filter,
                                                 UBYTE *sql_query);
#endif

static SYSTEM_STATUS AppendSignupLimit(XTV_COLLECTION_FILTER *collection_filter,
    ULONG *list_size, UBYTE *sql_query);

static SYSTEM_STATUS AppendSignupSortType(XTV_COLLECTION_SORT_TYPE sort_type,
             UBYTE *sql_query);

#endif

const LPS_XFILTER_FORMATTER_MAP f_xfilter_formatter_map[] = {
    {XTV_EVENT_XFILTER_TYPE_REMIND,                                 Remind_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_REGULAR_EVENTS,        ContentDownloadRegularEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_RECORDING,                              RecordingEvent_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER,                          ReviewBufferEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_RECORDED,                               RecordedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_BOOKED_FROM_REVIEW_BUFFER,              BookedFromRBEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_ALL,                   CDLAllEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_BOOKED,                                 LPS_DP_FILTER_BookedEventsQueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_SERIES_LINK_ALL,                        SeriesLinkAllEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_RECORD,                                 BookedRecordEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_BY_EVENT_STATUS ,                       EventStatus_QueryFormatter},
    /* Not supported below filter types */
    {XTV_EVENT_XFILTER_TYPE_SHOWN,                                  ShowableEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_HIDDEN,                                 HiddenEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_FAILED_BOOKING,                         FailedBooking_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_REGULAR,                                RegularEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_VIEWED,                                 ViewedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_IPPV,                                   IPPVEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_COPY,                                   CopyEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_HISTORY,                                History_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_VIEWED,                 SeriesRecordedViewed_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_NON_VIEWED,             SeriesRecordedNonViewed_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_ALL,                    AllSeriesRecorded_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_KEEP,                                   EventsWithKeep_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_NOT_VIEWED,                             NotViewedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_BOOKED_FOR_RECORD,                      BookedForRecordEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_RECORDED_FULL_PARTIAL,                  RecordedFullAndPartialEvents_QueryFormatter},
    {XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD,                   CurrentAndFutureRecordEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_SERIES_LINK_BOOKED,                     SeriesLinkEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_XPUSH,                                  LPS_DP_FILTER_AppendXPushEvents},
    {XTV_EVENT_XFILTER_TYPE_RECORD_MANUAL_RECORD_ONCE,              ManualRecordOnceEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_MANUAL_RECORD_ALL,                      ManualRecordAllEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD,                       CDLEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_NOT_VIEWED,            CDLNotViewedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_BOOKED,                CDLOnlyBookedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_XPUSH_ALL,                              XpushAllEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_XPUSH_VIEWED,                           XpushViewedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_XPUSH_NOT_VIEWED,                       XpushNotViewedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_CONTENT_RECORDED_DOWNLOADED,            ContentRecordedAndDownloadedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_XPUSH_BY_EVENT_STATUS,                  FilterXPUSHByEventStatus_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_RECORDED_AND_DOWNLOADED_VIEWED,         RecordedDownloadedAndViewed_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER_FILE1,                    RBFile1Events_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER_BODY_AND_GUARD_TIME,      RBBodyAndGTEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_RECORDING_AND_RECORD_STARTING,          RecordingAndStartingEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_CSER_RECORDED,                          CSEREvents_QueryFormatter},

    {XTV_EVENT_XFILTER_TYPE_RECORDING_AND_RECORD_STARTING_AND_TOBE_STARTED,         RecordingAndToBeStartedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_CONTENT_FULLY_DOWNLOADED_AND_FAILED_REGULAR,            ContentFullyDownloadedAndFailedRegular_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED,          CDLNonFailedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED,   CDLNonFailedAndViewedEvents_QueryFormatter},
    {XTV_EVENT_XFILTER_TYPE_CONTENT_RECORDED_DOWNLOADED_REGULAR,   ContentRecordedAndDownloadedEventsRegular_QueryFormatter}
};

SYSTEM_STATUS LPS_DP_FILTER_GetSQLQuery(
                                XTV_EVENT_FILTER  *xtv_evt_filter,
                                ULONG             *list_size,
                                UBYTE             *sql_query)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    /* Appending filters('XTV_EVENT_FILTER_XFILTER_MASK') in query based on Filter type */
    sstatus = AppendFilterType(xtv_evt_filter, sql_query);

    /* Appending Event Ref for 'XTV_EVENT_FILTER_XFILTER_EVENT_MASK' in query */
    sstatus |= AppendEventRef(xtv_evt_filter, sql_query);

    /* Appending Event Ref for 'XTV_EVENT_FILTER_DURATION_WINDOW_MASK' in query, needs impl. */
    sstatus |= AppendDurationWindow(xtv_evt_filter, sql_query);

    /* XTV_EVENT_FILTER_XEVENT_CATAGORY_MASK
     * XTV_EVENT_FILTER_EPG_INFO_MASK
     * XTV_EVENT_FILTER_RECORD_STATUS_MASK
     * XTV_EVENT_FILTER_XTV_LOCATOR_MASK
     * XTV_EVENT_FILTER_DATA_MASK
     * XTV_EVENT_FILTER_UCRID_MASK
     * XTV_EVENT_FILTER_CATEGORY_NEGATE_MASK
     * XTV_EVENT_FILTER_XTV_EPG_PRIVATE_DATA
     * XTV_EVENT_FILTER_SERVICE_FILTER_MASK
     * XTV_EVENT_FILTER_XTV_FOLDER_MASK
     * XTV_EVENT_FILTER_COLLECTION_TYPE_MASK
     * XTV_EVENT_FILTER_COLLECTION_NEGATE_MASK
     * XTV_EVENT_FILTER_EVENT_VIEWED_MASK
     * XTV_EVENT_FILTER_SERIES_EVENT_MASK
     * XTV_EVENT_FILTER_EXCLUDE_SERIES_DELIMITER_EVENT_MASK
     * Above filter masks yet to handle
     */

    /* Appending Ucrid(from XTV_EVENT_FILTER_UCRID_MASK) in query */
    sstatus |= AppendUCRID(xtv_evt_filter, sql_query);

    if(ILLEGAL_XSIGNUP_ID != xtv_evt_filter->xtv_evt_filter_signup_id)
    {
        sstatus |= AppendSignupID(xtv_evt_filter, sql_query);
    }

    /* Appending Sort type('XTV_EVENT_FILTER_XSORT_MASK') in query */
    sstatus |= AppendSortTypeFromXTVEventFilter(xtv_evt_filter, sql_query);

    /* Appending Limit('XTV_EVENT_FILTER_NUM_EVENT_MASK') in query */
    sstatus |= AppendLimit(xtv_evt_filter, list_size, sql_query);

    return (sstatus);
}

SYSTEM_STATUS LPS_DP_FILTER_GetSignUpDBSQLQuery(
                                _in_    XTV_COLLECTION_FILTER *collection_filter,
                                _in_    XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
                                _in_out_ ULONG *list_size,
                                _out_   UBYTE *sql_query)
{
#ifdef PPVR_SERIES_SUPPORTED
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    /* Appending filters('XTV_COLLECTION_FILTER') in query */
    sstatus = AppendCollectionFilter(collection_filter, sql_query);

#ifdef FEATURE_XPUSH
    /* TODO:: For XPUSH 'XTV_COLLECTION_EVENT_FILTER' is required */
    sstatus |= AppendCollectionEventFilter(xtv_collection_event_filter, sql_query);
#endif

    /* Appending Sort type in query */
    sstatus |= AppendSignupSortType((XTV_COLLECTION_SORT_TYPE)collection_filter->sort_type, sql_query);

    /* Appending Limit in query */
    sstatus |= AppendSignupLimit(collection_filter, list_size, sql_query);

    return (sstatus);
#else
    return DP_API_STATUS_NOT_OK;
#endif
}

SYSTEM_STATUS LPS_DP_FILTER_AppendCollectionType(XTV_COLLECTION_TYPE collection_type,
    UBYTE *sql_query)
{
#ifdef PPVR_SERIES_SUPPORTED
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    int32_t query_len = 0;

    query_len = (int32_t)strlen((const char *)sql_query);

    /* If the query is empty, 'AND' not required add in the query */
    if (query_len > 0)
    {
        query_len += sprintf((char *)(sql_query + query_len), SQL_AND);
    }

    sstatus |= SIGNUPDB_AddInt(sql_query, EMD_SIGNUP_PACK_PROP_DELETED,
        FALSE, SQL_AND);

    sstatus |= SIGNUPDB_AddInt(sql_query, EMD_SIGNUP_PACK_PROP_TEMP,
        FALSE, SQL_AND);

    query_len = (int32_t)strlen((const char *)sql_query);

    switch (collection_type)
    {
        case XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE:
            /* '((Type&0x100=0x100) OR (Type=0x02))'*/
            query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
            query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
            sstatus |= SIGNUPDB_AddIntWithOperand(sql_query, EMD_SIGNUP_PROP_TYPE,
                F_XBOOKING_TYPE_SERIES, "&", NULL);
            query_len = strlen((const char *)sql_query);
            query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);
            query_len += sprintf((char *)(sql_query + query_len), SQL_OR);
            query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
            sstatus |= SIGNUPDB_AddInt(sql_query, EMD_SIGNUP_PROP_TYPE,
                F_XBOOKING_TYPE_RECURRING, NULL);
            query_len = strlen((const char *)sql_query);
            query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);
            query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);
            break;

        case XTV_COLLECTION_TYPE_SERIES:
            sstatus |= SIGNUPDB_AddInt(sql_query, EMD_SIGNUP_PACK_PROP_MANREC,
                FALSE, SQL_AND);
            sstatus |= SIGNUPDB_AddIntWithOperand(sql_query, EMD_SIGNUP_PROP_TYPE,
                F_XBOOKING_TYPE_SERIES, "&", NULL);
            break;

        case XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE:
            sstatus |= SIGNUPDB_AddInt(sql_query, EMD_SIGNUP_PACK_PROP_MANREC,
                TRUE, SQL_AND);
            /* As manual record recurrence signup type being set only as 'F_XBOOKING_TYPE_RECURRING' */
            sstatus |= SIGNUPDB_AddInt(sql_query, EMD_SIGNUP_PROP_TYPE,
                F_XBOOKING_TYPE_RECURRING, NULL);
            break;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
        case XTV_COLLECTION_TYPE_CSER:
            sstatus |= SIGNUPDB_AddIntWithOperand(sql_query, EMD_SIGNUP_PROP_TYPE,
                F_XBOOKING_TYPE_CSER, "&", NULL);
            break;
#endif

        case XTV_COLLECTION_TYPE_XPUSH:
            sstatus |= SIGNUPDB_AddIntWithOperand(sql_query, EMD_SIGNUP_PROP_TYPE,
                F_XBOOKING_TYPE_PUSH, "&", NULL);
            break;

        default:
            break;
    }

    return sstatus;
#else
    return DP_API_STATUS_NOT_OK;
#endif
}

SYSTEM_STATUS LPS_DP_FILTER_BookedEventsQueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    int32_t query_len = 0;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DISAPPEARED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_CANCELLED, FALSE, SQL_AND);

    query_len = (int32_t)strlen((const char *)sql_query);

    /* XTV_EVENT_STATUS = REMIND || REMINDED || RECORD || RECORDING || PARTIAL RECORDING */
    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_REMIND, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_REMINDED, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_RECORDING, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_PARTIAL_RECORDING, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_RECORD, NULL);

    /* cq 646871 has to be checked as per filter realisation 'E_XFILTER_BOOKED_CURR_RECORDING' in XTV */
    query_len = (int32_t)strlen((const char *)sql_query);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);

    /* ((RB = OFF) || (RB=ON && SFRB = ON)) */
    query_len += sprintf((char *)(sql_query + query_len), SQL_AND);
    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_REVIEW_BUFFER, FALSE, NULL);
    query_len = strlen((const char *)sql_query);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);
    query_len += sprintf((char *)(sql_query + query_len), SQL_OR);
    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_REVIEW_BUFFER, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_SAVE_FROM_RB, TRUE, NULL);
    query_len = strlen((const char *)sql_query);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);

    return (sstatus);
}

/* Checking the signup expired */
SYSTEM_STATUS LPS_DP_FILTER_AppendActiveSignupCheck(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
#ifdef PPVR_SERIES_SUPPORTED
    NDS_TIME nds_time = {0};
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    int32_t query_len = 0;
    ULONG ansi_time_t = 0;

    query_len = (int32_t)strlen((const char *)sql_query);

    /* If the query is empty, 'AND' not required add in the query */
    if (query_len > 0)
    {
        query_len += sprintf((char *)(sql_query + query_len), SQL_AND);
    }

    /* (ExpTme=0 OR ExpTme>='cur_ansi_time')
     * If 'ExpTime' is 0 then signup expiry time is infinity
     */
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sstatus = SIGNUPDB_AddIntWithOperand(sql_query, EMD_SIGNUP_PROP_EXPIRE_TIME, 0, SQL_EQUALS, SQL_OR);
    APIGetUtcNdsCurrentTime(&nds_time);
    APINdsTimeToAnsiTimeType(&nds_time, &ansi_time_t);
    sstatus = SIGNUPDB_AddIntWithOperand(sql_query, EMD_SIGNUP_PROP_EXPIRE_TIME, ansi_time_t, SQL_GREATER_THAN, NULL);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

    return sstatus;
#else
    return DP_API_STATUS_NOT_OK;
#endif
}

static SYSTEM_STATUS AppendEventRef(XTV_EVENT_FILTER *xtv_evt_filter,
    UBYTE *sql_query)
{
    sqlite3_int64 event_ref_val = 0ULL;
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    if(XTV_EVENT_FILTER_XFILTER_EVENT_MASK == (xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XFILTER_EVENT_MASK))
    {
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_AND);

        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
        if (xtv_evt_filter->xtv_evt_filter_locator.loc_type == LOCATOR_TYPE_IP_EVENT)
        {
            PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IP_PROGRAM_ID,
                xtv_evt_filter->xtv_evt_filter_locator.loc.ip_evt_loc.programme_id, NULL);
        }
        else if (xtv_evt_filter->xtv_evt_filter_locator.loc_type == LOCATOR_TYPE_DVB_SERVICE)
        {
            event_ref_val = DP_GET_SERVICE_TRIPLET(xtv_evt_filter->xtv_evt_filter_locator.loc.srv_ref.original_network_id, \
                                                    xtv_evt_filter->xtv_evt_filter_locator.loc.srv_ref.transport_stream_id, \
                                                    xtv_evt_filter->xtv_evt_filter_locator.loc.srv_ref.service_id);

            sprintf((char *)(sql_query + strlen((const char *)sql_query)), "(%s & %llu) = %llu", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF), MASK_SERVICE_TRIPLET, event_ref_val);
        }
        else
        {
            event_ref_val = DP_CREATE_EVENT_LOCATOR(xtv_evt_filter->xtv_evt_filter_locator.loc.evt_ref.original_network_id, \
                                                    xtv_evt_filter->xtv_evt_filter_locator.loc.evt_ref.transport_stream_id, \
                                                    xtv_evt_filter->xtv_evt_filter_locator.loc.evt_ref.service_id, \
                                                    xtv_evt_filter->xtv_evt_filter_locator.loc.evt_ref.event_id);

            PVRDB_AddInt64(sql_query, EMD_PLANNER_PROP_EVENT_REF,
                            event_ref_val, NULL);
        }
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);
    }

     LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "AppendEventRef: ",
             "sql_query = [%s], status = [0x%x]", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS AppendUCRID(XTV_EVENT_FILTER *xtv_evt_filter,
    UBYTE *sql_query)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    if(XTV_EVENT_FILTER_UCRID_MASK == (xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_UCRID_MASK))
    {
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_AND);
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
        if ((xtv_evt_filter->xtv_evt_filter_UCRID) !=0 )
        {
            PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CRID,xtv_evt_filter->xtv_evt_filter_UCRID, NULL);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AppendUCRID: ","Not a Proper CRID Value"));
            sstatus = DP_API_STATUS_NOT_OK;
        }
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);
    }
    return (sstatus);
}


static SYSTEM_STATUS AppendDurationWindow(XTV_EVENT_FILTER *xtv_evt_filter,
    UBYTE *sql_query)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    if(XTV_EVENT_FILTER_DURATION_WINDOW_MASK == (xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_DURATION_WINDOW_MASK))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AppendDurationWindow: ",
            "Not supported filter Mask XTV_EVENT_FILTER_DURATION_WINDOW_MASK"));
        sstatus = DP_API_STATUS_NOT_SUPPORTED;
    }

    return (sstatus);
}

static SYSTEM_STATUS AppendSignupID(XTV_EVENT_FILTER    *xtv_evt_filter,
                                    UBYTE               *sql_query)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;
    if (strlen(sql_query))
    {
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_AND);
    }
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_SIGNUP_HDL_ID, xtv_evt_filter->xtv_evt_filter_signup_id, NULL);

    return sstatus;
}


static SYSTEM_STATUS AppendFilterType(XTV_EVENT_FILTER *xtv_evt_filter, UBYTE *sql_query)
{
    SYSTEM_STATUS sstatus   = DP_API_STATUS_OK;
    uint32_t      indx      = 0;

    if(XTV_EVENT_FILTER_XFILTER_MASK == (xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XFILTER_MASK))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AppendFilterType: ",
                "for xfilter_type = [%d]", xtv_evt_filter->xtv_evt_filter_xfilter_type));

        for (indx = 0; indx < NELEMENTS(f_xfilter_formatter_map); indx++)
        {
            if (f_xfilter_formatter_map[indx].xfilter_type == xtv_evt_filter->xtv_evt_filter_xfilter_type)
            {
                sstatus = f_xfilter_formatter_map[indx].xfilter_formatter(sql_query,xtv_evt_filter->xtv_evt_filter_data);
                break;
            }
        }
    }

    return (sstatus);
}

static SYSTEM_STATUS AppendLimit(XTV_EVENT_FILTER *xtv_evt_filter, ULONG *list_size,
    UBYTE *sql_query)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_NUM_EVENT_MASK) == XTV_EVENT_FILTER_NUM_EVENT_MASK)
    {
        if (*list_size > xtv_evt_filter->xtv_evt_filter_max_events)
        {
            *list_size = xtv_evt_filter->xtv_evt_filter_max_events;
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "AppendLimit: ", " xtv_evt_filter_max_events[%d]",
            xtv_evt_filter->xtv_evt_filter_max_events));
    }
    else if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XFILTER_EVENT_MASK) == XTV_EVENT_FILTER_XFILTER_EVENT_MASK)
    {
        /* With same reference 'XCATALOG_MAX_SAME_REF_ITEMS' events be there, refer: 'XCATALOG_MAX_SAME_REF_ITEMS' */
        *list_size = XCATALOG_MAX_SAME_REF_ITEMS;
    }

    sprintf((char *)(sql_query + strlen((const char *)sql_query)), " LIMIT %ld",
        *list_size);

    return (sstatus);
}

static SYSTEM_STATUS ContentDownloadRegularEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    /* xtv filter method - APPFUNC_filterDownloadedRegularEvents */

    /* VALID DOWNLOAD STATUS */
    sstatus |= PVRDB_AddIntWithOperand(sql_query, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, DBP_BOOKING_STATUS_ILLEGAL, SQL_NOT_EQUALS, SQL_AND);
    /* NOT TRAILER */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_TRAILER, FALSE, SQL_AND);
    /* NOT MARKETING_VIDEO */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_MARKETING_VIDEO, FALSE, SQL_AND);
    /* NOT HELP_VIDEO */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_HELP_VIDEO, FALSE, SQL_AND);
    /* BOOKING IS COMMITTED */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    /* BOOKING IS SET FOR DELETE */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);

    /* CONTENT_STATUS = ALL || PARTIAL || CORRUPTED */
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_ALL, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_PARTIAL, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_CORRUPTED, NULL);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "ContentDownloadRegularEvents_QueryFormatter: ",
             "sql_query = [%s], status = [0x%x]", sql_query, sstatus));

    return (sstatus);
}
static SYSTEM_STATUS RecordingEvent_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;


    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_STRATEGY_RECORD, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);


    /* CONTENT_STATUS = ALL || PARTIAL */
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_ALL, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_PARTIAL, NULL);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

    /* RECORD_BOOKING_STATUS = IN_PROGRESS || ENDING */
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_AND);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_IN_PROGRESS, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_ENDING, NULL);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);


    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecordingEvent_QueryFormatter", "sql_query = [%s], status = [0x%x]\n", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS Remind_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_STRATEGY_REMIND, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, NULL);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "Remind_QueryFormatter: ",
             "sql_query = [%s], status = [0x%x]", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS ReviewBufferEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_REVIEW_BUFFER, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DISAPPEARED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_STRATEGY_RECORD, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SCHEDULE_AVAILABLE, TRUE, NULL);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "ReviewBufferEvents_QueryFormatter: ",
             "sql_query = [%s], status = [0x%x]", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS RecordedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    int32_t query_len = 0;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_STRATEGY_RECORD, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, FALSE, SQL_AND);

    /*To Avoid Xpush Events to get appeared in Recorded Banner while Linear Event playback */
    sstatus |= PVRDB_AddIntWithOperand(sql_query, EMD_PLANNER_PROP_BOOKING_TYPE, (DBP_BOOKING_TYPE_PUSH | DBP_BOOKING_TYPE_RECURRING) ,SQL_NOT_EQUALS, SQL_AND);

    query_len = (int32_t)strlen((const char *)sql_query);

    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
    /* Failed events needs to be considered also. */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_FAILED, TRUE, SQL_OR);
    query_len = (int32_t)strlen((const char *)sql_query);
    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
    /* CONTENT_STATUS = ALL || PARTIAL */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_ALL, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_PARTIAL, NULL);

    query_len = (int32_t)strlen((const char *)sql_query);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);

    /* RECORD_BOOKING_STATUS = IN_PROGRESS || ENDED */
    query_len += sprintf((char *)(sql_query + query_len), SQL_AND);
    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_ENDED, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_IN_PROGRESS, NULL);

    query_len = strlen((const char *)sql_query);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"RecordedEvents_QueryFormatter",
                                                "sql_query = [%s], status = [0x%x]\n", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS BookedFromRBEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_STRATEGY_RECORD, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_REVIEW_BUFFER, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_SAVE_FROM_RB, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, FALSE, NULL);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"BookedFromRBEvents_QueryFormatter",
        "sql_query = [%s], status = [0x%x]\n", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS CDLAllEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, NULL);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CDLAllEvents_QueryFormatter",
        "sql_query = [%s], status = [0x%x]\n", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS SeriesLinkAllEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddIntWithOperand(sql_query, EMD_PLANNER_PROP_BOOKING_TYPE, F_XBOOKING_TYPE_SERIES, "&", SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_FAILED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, NULL);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CDLAllEvents_QueryFormatter",
        "sql_query = [%s], status = [0x%x]\n", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS EventStatus_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    /* need to get the filter data */
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;


    /* Exclude the ip assets */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, FALSE, SQL_AND);
    /* Exclude the conflict marked deleted entries */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    /* Exclude the hidden items */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, NULL);

#if 0
    This code is required to handle the edge cases based on internal record status
    if ((( event_stat_combination & F_XEVENT_STAT_FILTER_DATA_RECORDING) || \
                ( event_stat_combination & F_XEVENT_STAT_FILTER_DATA_PARTIAL_RECORDING) ) &&
            (event_stat_combination & F_XEVENT_STAT_FILTER_DATA_RECORDING_IN_START_REQ))
    {
        /* get the internal record  status */
        /* This part is ignored as internal record status is not available in DP */
        /* Ignoring this code as of now, might result in edge case issues */
    }
#endif

    /* the logic here is that left-shifting 0x1 by event_status value,
     * (1u << event_status) will generate
     * one of the values  from F_XEVENT_STATUS_FILTER_DATA.
     * Then we bit-wise AND it with the combination wanted by EPG/EPGE
     * to see if it is in the filter.
     */
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), " AND (((1<<%s)&%d)!=0)",
            PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_XTV_EVENT_STATUS),xtv_evt_filter_data);


    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"EventStatus_QueryFormatter",
        "sql_query = [%s], status = [0x%x]\n", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS ShowableEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ShowableEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_SHOWN"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS HiddenEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HiddenEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_HIDDEN"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS FailedBooking_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FailedBooking_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_FAILED_BOOKING"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS BookedRecordEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_STRATEGY_RECORD, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, FALSE, NULL);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"BookedRecordEvents_QueryFormatter",
             "sql_query = [%s], status = [0x%x]\n", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS RegularEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "RegularEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_REGULAR"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS ViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ViewedEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_VIEWED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS IPPVEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "IPPVEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_IPPV"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS CopyEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CopyEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_COPY"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS History_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "History_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_HISTORY"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS SeriesRecordedViewed_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SeriesRecordedViewed_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_VIEWED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS SeriesRecordedNonViewed_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SeriesRecordedNonViewed_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_SERIES_RECORDED_NON_VIEWED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS AllSeriesRecorded_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    USHORT query_len = 0;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_STRATEGY_RECORD, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_BOOKING_TYPE,
                            (F_XBOOKING_TYPE_RECURRING | F_XBOOKING_TYPE_SERIES), SQL_AND);

    /* Checking recorded status */
    query_len = (USHORT)strlen((const char *)sql_query);

    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
    /* Failed events needs to be considered also. */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_FAILED, TRUE, SQL_OR);
    query_len = (USHORT)strlen((const char *)sql_query);
    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);
    /* CONTENT_STATUS = ALL || PARTIAL || CORRUPTED */
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_ALL, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_CORRUPTED, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_PARTIAL, NULL);

    query_len = (USHORT)strlen((const char *)sql_query);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);

    /* RECORD_BOOKING_STATUS = IN_PROGRESS || ENDED */
    query_len += sprintf((char *)(sql_query + query_len), SQL_AND);
    query_len += sprintf((char *)(sql_query + query_len), SQL_OPEN_PARENTHESIS);

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_ENDED, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_ENDING, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_SUSPENDED, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_IN_PROGRESS, NULL);

    query_len = (USHORT)strlen((const char *)sql_query);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);
    query_len += sprintf((char *)(sql_query + query_len), SQL_CLOSE_PARENTHESIS);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"AllSeriesRecorded_QueryFormatter",
             "sql_query = [%s], status = [0x%x]\n", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS EventsWithKeep_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "EventsWithKeep_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_KEEP"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS NotViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "NotViewedEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_NOT_VIEWED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS BookedForRecordEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "BookedForRecordEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_BOOKED_FOR_RECORD"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS RecordedFullAndPartialEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "RecordedFullAndPartialEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_RECORDED_FULL_PARTIAL"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS CurrentAndFutureRecordEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_CANCELLED, FALSE, SQL_AND);

    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sstatus |= sprintf ((char *)(sql_query + strlen((const char *)sql_query)), "((%s & %d) != %d)",(char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_BOOKING_TYPE),DBP_BOOKING_TYPE_PUSH,DBP_BOOKING_TYPE_PUSH);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

    /* ((RB = OFF) || (RB=ON && SFRB = ON)) */
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_AND);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_REVIEW_BUFFER, FALSE, NULL);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OR);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_REVIEW_BUFFER, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_SAVE_FROM_RB, TRUE, NULL);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

    /* RECORD_BOOKING_STATUS = IN_PROGRESS || ENDING */
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_AND);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_IN_PROGRESS, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_ENDING, NULL);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

    /* XTV_EVENT_STATUS = PARTIAL_RECORDING || RECORDING || RECORD || REMIND || REMINDED*/
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_AND);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_PARTIAL_RECORDING, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_RECORDING, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_RECORD, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_REMIND, SQL_OR);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_REMINDED, NULL);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

    /*sql_query = [TmpBkd=0 AND Deletd=0 AND ShwItm=1 AND Cancld=0 AND (((BType & 4) != 4)) AND ((RvwBuf=0) OR (RvwBuf=1 AND SvFrRB=1)) AND (RcBoSt=3 OR RcBoSt=4) AND (XEvtSt=5 OR XEvtSt=4 OR XEvtSt=2 OR XEvtSt=9 OR XEvtSt=10)]*/
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "CurrentAndFutureRecordEvents_QueryFormatter: ",
             "sql_query = [%s], status = [0x%x]", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS SeriesLinkEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SeriesLinkEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_SERIES_LINK_BOOKED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS ManualRecordOnceEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ManualRecordOnceEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_RECORD_MANUAL_RECORD_ONCE"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS ManualRecordAllEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ManualRecordAllEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_MANUAL_RECORD_ALL"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS CDLEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CDLEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS CDLNotViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CDLNotViewedEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_NOT_VIEWED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS CDLOnlyBookedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CDLOnlyBookedEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_BOOKED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS XpushAllEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_ALL, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DISAPPEARED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_BOOKING_TYPE, (F_XBOOKING_TYPE_PUSH | F_XBOOKING_TYPE_RECURRING), NULL);

    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XpushAllEvents_QueryFormatter: ",
        "Filters can be updated for XTV_EVENT_XFILTER_TYPE_XPUSH_ALL on need basis "));

return (sstatus);
}

static SYSTEM_STATUS XpushViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_ALL, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DISAPPEARED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_VIEWED, TRUE, SQL_AND);
    sstatus |= PVRDB_AddIntWithOperand(sql_query, EMD_PLANNER_PROP_BOOKING_TYPE, DBP_BOOKING_TYPE_PUSH ,"&", NULL);
    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XpushViewedEvents_QueryFormatter: ",
        "sql_query = [%s], status = [0x%x]", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS XpushNotViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;
    
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_ALL, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_DISAPPEARED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_TEMP_BOOKED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddInt(sql_query, EMD_PLANNER_PROP_IS_VIEWED, FALSE, SQL_AND);
    sstatus |= PVRDB_AddIntWithOperand(sql_query, EMD_PLANNER_PROP_BOOKING_TYPE, DBP_BOOKING_TYPE_PUSH ,"&", NULL);
    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XpushNotViewedEvents_QueryFormatter: ",
        "sql_query = [%s], status = [0x%x]", sql_query, sstatus));

    return (sstatus);
}

static SYSTEM_STATUS ContentRecordedAndDownloadedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ContentRecordedAndDownloadedEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_CONTENT_RECORDED_DOWNLOADED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS ContentRecordedAndDownloadedEventsRegular_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ContentRecordedAndDownloadedEventsRegular_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_CONTENT_RECORDED_DOWNLOADED_REGULAR"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS FilterXPUSHByEventStatus_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FilterXPUSHByEventStatus_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_XPUSH_BY_EVENT_STATUS"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS RecordedDownloadedAndViewed_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "RecordedDownloadedAndViewed_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_RECORDED_AND_DOWNLOADED_VIEWED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS RBFile1Events_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "RBFile1Events_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER_FILE1"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS RBBodyAndGTEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "RBBodyAndGTEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER_BODY_AND_GUARD_TIME"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS RecordingAndStartingEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "RecordingAndStartingEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_RECORDING_AND_RECORD_STARTING"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS CSEREvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CSEREvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_CSER_RECORDED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS RecordingAndToBeStartedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "RecordingAndToBeStartedEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_RECORDING_AND_RECORD_STARTING_AND_TOBE_STARTED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS ContentFullyDownloadedAndFailedRegular_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ContentFullyDownloadedAndFailedRegular_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_CONTENT_FULLY_DOWNLOADED_AND_FAILED_REGULAR"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS CDLNonFailedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CDLNonFailedEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

static SYSTEM_STATUS CDLNonFailedAndViewedEvents_QueryFormatter(UBYTE *sql_query,XULONG xtv_evt_filter_data)
{
    LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CDLNonFailedAndViewedEvents_QueryFormatter: ",
        "Not supported filter XTV_EVENT_XFILTER_TYPE_RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED"));

    return DP_API_STATUS_NOT_SUPPORTED;
}

/* Append app sort type to sql query */
static SYSTEM_STATUS AppendSortTypeFromXTVEventFilter(
                                XTV_EVENT_FILTER               *xtv_evt_filter,
                                UBYTE                          *sql_query)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    if ((xtv_evt_filter->xtv_evt_filter_mask & XTV_EVENT_FILTER_XSORT_MASK) == XTV_EVENT_FILTER_XSORT_MASK)
    {
        switch((XTV_EVENT_XSORT_TYPE)xtv_evt_filter->xtv_evt_filter_xsort_type)
        {
            case XTV_EVENT_XSORT_TYPE_NONE:
                /* don't append sort type */
                break;

            case XTV_EVENT_XSORT_TYPE_START_TIME:
                sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                        SQL_ORDER_BY"%s",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));
                break;

            case XTV_EVENT_XSORT_TYPE_NAME:
                sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                        SQL_ORDER_BY"%s",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TITLE));
                break;

            case XTV_EVENT_XSORT_TYPE_COPY_INDEX:
                /* xsort_type = E_XSORT_COPY_INDEX; */
                sstatus = DP_API_STATUS_NOT_SUPPORTED;
                break;

            case XTV_EVENT_XSORT_TYPE_TIME_REVERSE:
                sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                        SQL_ORDER_BY"%s"SQL_DESCENDING,
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));
                break;

            case XTV_EVENT_XSORT_TYPE_START_TIME_DOWNLOADED_BY_END_TIME:
                /* xsort_type = E_XSORT_TIME_DOWNLOADED_BY_END_TIME; */
                sstatus = DP_API_STATUS_NOT_SUPPORTED;
                break;

            case XTV_EVENT_XSORT_TYPE_DOWNLOADED_FIRST:
                /* xsort_type = E_XSORT_DOWNLOADED_FIRST; */
                sstatus = DP_API_STATUS_NOT_SUPPORTED;
                break;

            case XTV_EVENT_XSORT_TYPE_EXPIRATION_TIME:
                sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                        SQL_ORDER_BY"%s",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EXPIRATION_TIME));
                break;

            case XTV_EVENT_XSORT_TYPE_DOWNLOADED_BY_END_TIME_DESCENDGING:
                /* xsort_type = E_XSORT_DOWNLOADED_BY_END_TIME_DESCENDING; */
                sstatus = DP_API_STATUS_NOT_SUPPORTED;
                break;

            case XTV_EVENT_XSORT_TYPE_DURATION_ASCENDING:
                sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                        SQL_ORDER_BY"%s",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DURATION));
                break;

            case XTV_EVENT_XSORT_TYPE_DURATION_DESCENDING:
                sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                        SQL_ORDER_BY"%s"SQL_DESCENDING,
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DURATION));
                break;

            case XTV_EVENT_XSORT_TYPE_CHANNEL_NAME_0_Z:
                sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                        SQL_ORDER_BY"%s",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CHANNEL_NAME));
                break;

            default:
                sstatus = DP_API_STATUS_NOT_OK;
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "AppendSortTypeFromXTVEventFilter: ",
                        "Unknown Type xtv_xsort_type = %ul\n",
                        xtv_evt_filter->xtv_evt_filter_xsort_type));
                break;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "AppendSortTypeFromXTVEventFilter: ",
             "xsort_type = [%d], sql_query = [%s], status = [0x%x]",
             xtv_evt_filter->xtv_evt_filter_xsort_type, sql_query, sstatus));

    return (sstatus);
}

#ifdef PPVR_SERIES_SUPPORTED
static SYSTEM_STATUS AppendCollectionFilter(XTV_COLLECTION_FILTER *collection_filter,
                                            UBYTE *sql_query)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    sstatus = LPS_DP_FILTER_AppendCollectionType(collection_filter->collection_type, sql_query);

    return sstatus;
}

#ifdef FEATURE_XPUSH
static SYSTEM_STATUS AppendCollectionEventFilter(XTV_COLLECTION_EVENT_FILTER *collection_event_filter,
                                                 UBYTE *sql_query)
{
    /* This filter being used only for XPUSH collection type, needs to be implemented */
    return DP_API_STATUS_NOT_SUPPORTED;
}
#endif

static SYSTEM_STATUS AppendSignupLimit(XTV_COLLECTION_FILTER *collection_filter,
    ULONG *list_size, UBYTE *sql_query)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;


    sprintf((char *)(sql_query + strlen((const char *)sql_query)), " LIMIT %ld",
        *list_size);

    return sstatus;
}

static SYSTEM_STATUS AppendSignupSortType(XTV_COLLECTION_SORT_TYPE sort_type,
             UBYTE *sql_query)
{
    switch(sort_type)
    {
        case XTV_COLLECTION_SORT_TYPE_PRIORITY:
            sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                    SQL_ORDER_BY"%s",
                    PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_BOOKING_PRIORITY));
            break;

        case XTV_COLLECTION_SORT_TYPE_NAME:
            sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                    SQL_ORDER_BY"%s",
                    PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_SHORT_NAME));
            break;

        case XTV_COLLECTION_SORT_TYPE_BOOKING_TIME :
            sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                    SQL_ORDER_BY"%s",
                    PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_BOOKING_TIME));
            break;

        case XTV_COLLECTION_SORT_TYPE_BOOKING_TIME_REVERSE:    /*Sort the booking time reverse(Decending Order of time: Recently booked Series@Top) */
            sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                    SQL_ORDER_BY"%s"SQL_DESCENDING,
                    PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_BOOKING_TIME));
            break;

        default:
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GetXsignupSortTypeFromAppSignupSortType :",
                "Unknown Type XTV Collection Sort Type = %ul\n",sort_type));
            break;
    }

    return DP_API_STATUS_OK;
}
#endif

SYSTEM_STATUS LPS_DP_FILTER_AppendXPushEvents(UBYTE *sql_query, XULONG xtv_evt_filter_data)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_OK;

    sstatus |= DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
    sstatus |= DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
    sstatus |= DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_DISAPPEARED, FALSE, SQL_AND);
    sstatus |= DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_CANCELLED, FALSE, SQL_AND);
    sstatus |= DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_BOOKING_TYPE, DBP_BOOKING_TYPE_PUSH ,"&", SQL_AND);

    /* XTV_EVENT_STATUS = FAILED || RECORDED || RECORDING || PARTIAL RECORDING || PARTIAL RECORDED */
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_OPEN_PARENTHESIS);
    sstatus |= DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_RECORDED, SQL_OR);
    sstatus |= DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_PARTIAL_RECORDED, SQL_OR);
    sstatus |= DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_PARTIAL_RECORDING, SQL_OR);
    sstatus |= DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_RECORDING, SQL_OR);
    sstatus |= DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_FAILED_RECORDING, NULL);
    sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_CLOSE_PARENTHESIS);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_DP_FILTER_AppendXPushEvents: ",
                "sql_query = [%s], status = [0x%x]", sql_query, sstatus));

    return (sstatus);
}

