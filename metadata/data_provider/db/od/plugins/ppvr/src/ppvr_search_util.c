/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution PVR Metadata
*  Task/Module Name     : PVR
*  File Name            : pvr_search_util.c
*  Author               :
*  Originated           : ppvr_search_handler
*
*  Description          : The common functions to form SQL select query on
*                         Planner DB for auto complete and global search requests
*
******************************************************************************/

/* Std includes */
#include "type.h"
#include "stdint.h"

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "api_cmm.h"
#include "api_ffs.h"
#include "apimodem.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_srs.h"
#include "locator.h"
#include "service_common.h"
#include "gsa_api.h"
#include "appbase.h"

/* Nvram*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "gs_common.h"
#include "content_util.h"

/* AppEngine specific headers */
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "globalsearch.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemitc_api.h"

#include "sqlite3.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dp_gssearch.h"
#include "dbo_pvr_db.h"
#include "dp_db_search.h"

#include "pvr_internal.h"
#include "pvr_db.h"
#include "dp_db_util.h"
#include "db_util.h"

/* PVR includes */
#include "pvr_log.h"
#include "ppvr_search_handler.h"
#include "ppvr_search_util.h"

/* To get the filter values based on search type (auto/normal)*/
#define GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, variable) \
            ((SEARCH_TYPE_AUTOCOMPLETE == search_type) ? dbo_search_filter->as_filter.ac_filter.variable : dbo_search_filter->gs_filter.variable)

/* To get the reference of filter values based on search type (auto/normal)*/
#define GET_SEARCH_FILTER_VALUE_REF(search_type, dbo_search_filter, variable) \
            ((SEARCH_TYPE_AUTOCOMPLETE == search_type) ? &dbo_search_filter->as_filter.ac_filter.variable : &dbo_search_filter->gs_filter.variable)

#define IS_BIT_SET(a, b)        ((a & b) == b)

/* Problem : The planner db of viasat is not stored in UTF8 but uses a DEFAULT_FORMAT
 * Solution: If the search string contains special characters then, while comparing the results in planner db
 * the prefix is skipped and rest of the characters is matched with the string. so we are adding fd in viasat
 * as a temporary fix for which techdebts will be taken up to convert the planner db to UTF8 format later.
 */
#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
static UBYTE stripped_encoded_chars_in_search_str[MAX_DB_STRING_LENGTH] = {0};
#endif

/* Priority values(Ascending order) of Download list sort type */
typedef enum _ppvr_download_list_sort_priority_
{
    PPVR_DOWNLOAD_LIST_SORT_PRIORITY_ACTIVE,
    PPVR_DOWNLOAD_LIST_SORT_PRIORITY_QUEUED,
    PPVR_DOWNLOAD_LIST_SORT_PRIORITY_SUSPENDED,
    PPVR_DOWNLOAD_LIST_SORT_PRIORITY_DEFAULT
} PPVR_DOWNLOAD_LIST_SORT_PRIORITY;

extern PPVR_VIRTUAL_PROPERTY_SCHEMA_PROP g_ppvr_virtual_property_schema_prop[];
/*======================================Static Functions===================================================*/
static ULONG ConvertCriteriaFlagsIntoResolutionType(ULONG criteria_flag);

static void SetCriteriaFlag(
            _in_ ULONG criteria_flag,
            _out_ UBYTE *sql_query);

static SYSTEM_STATUS AppendContentLocatorListFilter(
            _in_ DBO_SEARCH_FILTER *dbo_search_filter,
            _in_ SEARCH_TYPE search_type,
            _out_ UBYTE *sql_query);

static SYSTEM_STATUS MapEventStatus(_in_ ULONG *event_status_mask, _out_ UBYTE *sql_query);

static SYSTEM_STATUS SetDVRFilterArrayParam(
            _in_ DVR_FILTER_LIST *dvr_filter_list, _out_ UBYTE *sql_query);

static SYSTEM_STATUS MapClassficationTypeFromDVRFilter(
            _in_ ULONG classfication_type_mask ,
            _out_ UBYTE *sql_query);

static SYSTEM_STATUS MapGSABookingInfoFromDVRFilter(_in_ DVR_FILTER * dvr_filter,
            _out_ UBYTE *sql_query);

static void AppendDownloadListOrderSortType(
            _in_ GSA_SORT_CRITERION   *sort_criteria,
            _out_ UBYTE               *sql_query,
            _out_ ULONG               *p_query_length);

/*======================================Static Functions===================================================*/
static ULONG ConvertCriteriaFlagsIntoResolutionType(ULONG criteria_flag)
{
    /* Default value while booking is SD if nothing was specifically mentioned */
    ULONG stream_type = DBP_STREAM_DEFINITION_TYPE_VIDEO_SD;

    if(IS_BIT_SET(criteria_flag, GSA_SEARCH_CRITERIA_FLAG_HD_EVENT))
    {
        stream_type = DBP_STREAM_DEFINITION_TYPE_VIDEO_HD;
    }
    else if(IS_BIT_SET(criteria_flag, GSA_SEARCH_CRITERIA_FLAG_3D_EVENT))
    {
        stream_type = DBP_STREAM_DEFINITION_TYPE_VIDEO_3D;
    }

    return stream_type;
}

static void SetCriteriaFlag(
            _in_ ULONG criteria_flag,
            _out_ UBYTE *sql_query)
{
    ULONG   stream_type = DBP_STREAM_DEFINITION_TYPE_UNDEF;
    USHORT length = 0;

    /* Legacy was written in a way where all SD, HD, and 3D can be set together with AND, hoping EPG would never
    have used in that way, rather EPG would have set only one at a time. Hence now we are forcing it to be
    only one at a time in the order of HD or 3D or SD, where SD is default. */
    if(IS_BIT_SET(criteria_flag, GSA_SEARCH_CRITERIA_FLAG_SD_EVENT)
        || IS_BIT_SET(criteria_flag, GSA_SEARCH_CRITERIA_FLAG_HD_EVENT)
        || IS_BIT_SET(criteria_flag, GSA_SEARCH_CRITERIA_FLAG_3D_EVENT))
    {
        stream_type = ConvertCriteriaFlagsIntoResolutionType(criteria_flag);
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                     EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE,
                     stream_type, SQL_AND);
    }

    length = strlen((char *)sql_query);
    length += sprintf((char *)(sql_query + length), SQL_OPEN_PARENTHESIS);
    if(IS_BIT_SET(criteria_flag, GSA_SEARCH_CRITERIA_FLAG_RECORDED))
    {
        /* TBR - Single and Recurrence */
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                                EMD_PLANNER_PROP_IS_MANUAL_RECORD,
                                TRUE,
                                SQL_OR
                                );

        /* Schedule single */
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                                EMD_PLANNER_PROP_BOOKING_TYPE,
                                DBP_BOOKING_TYPE_EXPLICIT,
                                SQL_OR
                                );

        /* Remote book */
        DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                                EMD_PLANNER_PROP_BOOKING_TYPE,
                                DBP_BOOKING_TYPE_REMBOOK,
                                "&",
                                SQL_OR
                               );
    }

    if(IS_BIT_SET(criteria_flag, GSA_SEARCH_CRITERIA_FLAG_PUSH))
    {
        DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                                EMD_PLANNER_PROP_BOOKING_TYPE,
                                DBP_BOOKING_TYPE_PUSH,
                                "&",
                                SQL_OR
                               );
    }

    if(IS_BIT_SET(criteria_flag, GSA_SEARCH_CRITERIA_FLAG_PDL))
    {
        DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                                EMD_PLANNER_PROP_BOOKING_TYPE,
                                DBP_BOOKING_TYPE_PULL,
                                "&",
                                SQL_OR
                               );
    }

    if(IS_BIT_SET(criteria_flag, GSA_SEARCH_CRITERIA_FLAG_SERIES_EVENT))
    {
        DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                                EMD_PLANNER_PROP_BOOKING_TYPE,
                                (DBP_BOOKING_TYPE_SERIES | DBP_BOOKING_TYPE_RECURRING),
                                "&",
                                NULL
                               );
    }

    /*
     * If any open paranthesis added it should be closed
     */
    if (FALSE == DPUTIL_RemoveLastStr((char *)sql_query, SQL_OPEN_PARENTHESIS))
    {
        length = strlen((char *)sql_query);
        length += sprintf((char *)&sql_query[length], SQL_CLOSE_PARENTHESIS);
        length += sprintf((char *)(sql_query + length), SQL_AND);

        /*
         * Only recorded content should be listed.
         * Reminder, Failed, booked, in-progress are excluded
         */
        length += sprintf((char *)(sql_query + length), SQL_OPEN_PARENTHESIS);
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_STRATEGY_RECORD, TRUE, SQL_AND);

        /* Check completed records/dl */
        length = strlen((char *)sql_query);
        length += sprintf((char *)(sql_query + length), SQL_OPEN_PARENTHESIS);
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, DBP_BOOKING_STATUS_ENDED, SQL_OR);
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, DBP_BOOKING_STATUS_ENDED, NULL);
        length = strlen((char *)sql_query);
        length += sprintf((char *)(sql_query + length), SQL_CLOSE_PARENTHESIS);

        /* Check content status to avoid failed records */
        length += sprintf((char *)(sql_query + length), SQL_AND SQL_OPEN_PARENTHESIS);
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_PARTIAL, SQL_OR);
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_CONTENT_STATUS, DBP_CONTENT_STATUS_ALL, NULL);

        length = strlen((char *)sql_query);
        length += sprintf((char *)(sql_query + length), SQL_CLOSE_PARENTHESIS);
        length += sprintf((char *)(sql_query + length), SQL_CLOSE_PARENTHESIS);
        length += sprintf((char *)(sql_query + length), SQL_AND);
    }

    return;
}

/******************************************************************************
 *  Function Name : MapEventStatus
 *****************************************************************************/
 /*!
 *  \brief          Frame SQL query with event masks.
 *
 *  \param          event_status_mask - Event mask.
 *                  sql_query - SQL Query string to update.
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS MapEventStatus(_in_ ULONG *event_status_mask, _out_ UBYTE *sql_query)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    ULONG           query_length = 0;

    PVR_DECLARE_FUNCTION("MapEventStatus");
    PVR_LOG_INFO3(("MapEventStatus: [Entry] event_status_mask[%p]",event_status_mask));

    do
    {
        /*
         * Extract from event status mask
         */
        if ((*event_status_mask & EVENT_STATUS_BOOKED_FOR_RECORDING_MASK) == EVENT_STATUS_BOOKED_FOR_RECORDING_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_TO_RECORD, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_STARTING_RECORDING_MASK) == EVENT_STATUS_STARTING_RECORDING_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_STARTING_RECORD, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_STARTING_RECORDING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_RECORDING_IN_PROGRESS_MASK) == EVENT_STATUS_RECORDING_IN_PROGRESS_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_RECORDING, SQL_AND);
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_CONTENT_STATUS, E_XCONTENT_STATUS_ALL, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_RECORDING_IN_PROGRESS_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_STOPPING_RECORDING_MASK) == EVENT_STATUS_STOPPING_RECORDING_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDING_RECORD, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_STOPPING_RECORDING_MASK);
            break;
        }

        if((*event_status_mask & EVENT_STATUS_RECORDED_MASK) == EVENT_STATUS_RECORDED_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDED, SQL_AND);
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_CONTENT_STATUS, E_XCONTENT_STATUS_ALL, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_RECORDED_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_SUSPENDED_RECORDING_MASK) == EVENT_STATUS_SUSPENDED_RECORDING_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_SUSPENDED, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_SUSPENDED_RECORDING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_FAILED_RECORDING_MASK) == EVENT_STATUS_FAILED_RECORDING_MASK)
        {
            query_length = strlen((char *)sql_query);
            query_length += sprintf((char *)&sql_query[query_length], SQL_OPEN_PARENTHESIS);
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_SUSPENDED, SQL_OR);
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_IS_FAILED, TRUE, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_FAILED_RECORDING_MASK);
            query_length = strlen((char *)sql_query);
            query_length += sprintf((char *)&sql_query[query_length], SQL_CLOSE_PARENTHESIS);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_PARTIAL_RECORDED_MASK) == EVENT_STATUS_PARTIAL_RECORDED_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDED, SQL_AND);
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_CONTENT_STATUS, E_XCONTENT_STATUS_PARTIAL, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_PARTIAL_RECORDED_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_PARTIAL_RECORDING_MASK) == EVENT_STATUS_PARTIAL_RECORDING_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_RECORDING, SQL_AND);
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_CONTENT_STATUS, E_XCONTENT_STATUS_PARTIAL, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_PARTIAL_RECORDING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_BOOKED_FOR_DOWNLOAD_MASK) == EVENT_STATUS_BOOKED_FOR_DOWNLOAD_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_TO_DOWNLOAD, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_BOOKED_FOR_DOWNLOAD_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_STARTING_DOWNLOAD_MASK) == EVENT_STATUS_STARTING_DOWNLOAD_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_STARTING_DOWNLOAD_MASK);
            break;
        }

        if((*event_status_mask & EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK) == EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING, SQL_AND);
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_CONTENT_STATUS, E_XCONTENT_STATUS_PARTIAL, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_STOPPING_DOWNLOAD_MASK) == EVENT_STATUS_STOPPING_DOWNLOAD_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_ENDING_DOWNLOAD, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_STOPPING_DOWNLOAD_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_DOWNLOADED_MASK) == EVENT_STATUS_DOWNLOADED_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_ENDED, SQL_AND);
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_CONTENT_STATUS, E_XCONTENT_STATUS_ALL, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_DOWNLOADED_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK) == EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_FAILED_DOWNLOAD_MASK) == EVENT_STATUS_FAILED_DOWNLOAD_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_IS_FAILED, TRUE, SQL_AND);
            DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_RECORD_REASON, E_XREC_ERR_REASON_OK, "!=", NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_FAILED_DOWNLOAD_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_PARTIAL_DOWNLOADED_MASK) == EVENT_STATUS_PARTIAL_DOWNLOADED_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_ENDED, SQL_AND);
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_CONTENT_STATUS, E_XCONTENT_STATUS_PARTIAL, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_PARTIAL_DOWNLOADED_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_PARTIAL_DOWNLOADING_MASK) == EVENT_STATUS_PARTIAL_DOWNLOADING_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING, SQL_AND);
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_CONTENT_STATUS, E_XCONTENT_STATUS_PARTIAL, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_PARTIAL_DOWNLOADING_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_BOOKED_FOR_REMINDER_MASK) == EVENT_STATUS_BOOKED_FOR_REMINDER_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_REMIND, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_BOOKED_FOR_REMINDER_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_REMINDED_MASK) == EVENT_STATUS_REMINDED_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_XTV_EVENT_STATUS, E_XEVENT_STAT_REMINDED, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_REMINDED_MASK);
            break;
        }

        if ((*event_status_mask & EVENT_STATUS_FAILED_REMINDER_MASK) == EVENT_STATUS_FAILED_REMINDER_MASK)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                EMD_PLANNER_PROP_IS_FAILED, GSA_DVR_REMINDER_STATUS_FAILED, NULL);
            *event_status_mask = (*event_status_mask & ~EVENT_STATUS_FAILED_REMINDER_MASK);
            break;
        }
    } while (FALSE);

    PVR_LOG_INFO3(("MapEventStatus: [Exit] event_status_mask[%lu] sql_query[%s]",
        *event_status_mask, sql_query));
    return status;
}

/******************************************************************************
 *  Function Name : MapClassficationTypeFromDVRFilter
 *****************************************************************************/
 /*!
 *  \brief          Frame SQL query with content classfication.
 *
 *  \param          dvr_filter - DVR filter string.
 *                  sql_query - SQL Query string to update.
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS MapClassficationTypeFromDVRFilter(
                _in_ ULONG classfication_type_mask , _out_ UBYTE *sql_query)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    USHORT query_index;

    PVR_DECLARE_FUNCTION("MapClassficationTypeFromDVRFilter");
    PVR_LOG_INFO1(("event_status_mask[%lu]",classfication_type_mask));

    query_index = strlen((char *)sql_query);
    query_index += sprintf((char *)&sql_query[query_index], SQL_OPEN_PARENTHESIS);

    if ((classfication_type_mask & CLASSIFICATION_TYPE_REGULAR_MASK) == CLASSIFICATION_TYPE_REGULAR_MASK)
    {
        query_index += sprintf((char *)&sql_query[query_index], SQL_OPEN_PARENTHESIS);
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
            EMD_PLANNER_PROP_IS_TRAILER, FALSE, SQL_AND);
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
            EMD_PLANNER_PROP_IS_MARKETING_VIDEO, FALSE, SQL_AND);
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
            EMD_PLANNER_PROP_IS_HELP_VIDEO, FALSE, NULL);
        query_index = strlen((char *)sql_query);
        query_index += sprintf((char *)&sql_query[query_index], SQL_CLOSE_PARENTHESIS);
        query_index += sprintf((char *)&sql_query[query_index], SQL_OR);
    }

    if ((classfication_type_mask & CLASSIFICATION_TYPE_TRAILER_MASK) == CLASSIFICATION_TYPE_TRAILER_MASK)
    {
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_TRAILER, TRUE, SQL_OR);
    }

    if ((classfication_type_mask & CLASSIFICATION_TYPE_MARKETING_VIDEO_MASK) == CLASSIFICATION_TYPE_MARKETING_VIDEO_MASK)
    {
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_MARKETING_VIDEO, TRUE, SQL_OR);
    }

    if ((classfication_type_mask & CLASSIFICATION_TYPE_HELP_VIDEO_MASK) == CLASSIFICATION_TYPE_HELP_VIDEO_MASK)
    {
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_HELP_VIDEO, TRUE, SQL_OR);
    }

    DPUTIL_RemoveLastStr((char *)sql_query, SQL_OR);
    /*
     * If any open paranthesis added it should be closed
     */
    if (FALSE == DPUTIL_RemoveLastStr((char *)sql_query, SQL_OPEN_PARENTHESIS))
    {
        query_index = strlen((char *)sql_query);
        query_index += sprintf((char *)&sql_query[query_index], SQL_CLOSE_PARENTHESIS);
        status = SYSTEM_STATUS_OK;
    }

    PVR_LOG_INFO3(("MapClassficationTypeFromDVRFilter: [Exit]status[%x] sql_query[%s]",
        status, sql_query));
    return status;
}

/******************************************************************************
 *  Function Name : MapGSABookingInfoFromDVRFilter
 *****************************************************************************/
 /*!
 *  \brief          Frame SQL query with dvr booking info condition.
 *
 *  \param          dvr_filter - DVR filter string.
 *                  sql_query - SQL Query string to update.
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS MapGSABookingInfoFromDVRFilter(
                    _in_ DVR_FILTER * dvr_filter, _out_ UBYTE *sql_query)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    SHORT num_of_masks = 0;
    USHORT query_index;
    BOOLEAN is_booking_type_valid = TRUE;
    ULONG event_status_mask = 0;

    PVR_DECLARE_FUNCTION("MapGSABookingInfoFromDVRFilter");
    PVR_LOG_INFO3(("booking type[%u], event_status_mask[%u] num_of_masks [%d]",
                    dvr_filter->booking_type,
                    dvr_filter->event_status_mask,
                    dvr_filter->nb_event_status_masks));

    query_index = strlen((char *)sql_query);
    num_of_masks = dvr_filter->nb_event_status_masks;
    event_status_mask = dvr_filter->event_status_mask;

    do
    {
        query_index += sprintf((char *)&sql_query[query_index], SQL_OPEN_PARENTHESIS);

        switch (dvr_filter->booking_type)
        {
            case CONTENT_BOOKING_TYPE_EXPLICIT:
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_STRATEGY_RECORD, XTRUE, SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_MANUAL_RECORD, XFALSE, SQL_AND);
                DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_BOOKING_TYPE, DBP_BOOKING_TYPE_EXPLICIT, "&", SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, XFALSE, SQL_AND);
                break;

            case CONTENT_BOOKING_TYPE_REMINDER:
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_STRATEGY_REMIND, XTRUE, SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, XFALSE, SQL_AND);
                break;

            case CONTENT_BOOKING_TYPE_SINGLE_TBR:
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_STRATEGY_RECORD, XTRUE, SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_MANUAL_RECORD, XTRUE, SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, XFALSE, SQL_AND);
                break;
            case CONTENT_BOOKING_TYPE_DOWNLOAD:
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, XTRUE, SQL_AND);
                break;

            case CONTENT_BOOKING_TYPE_SERIES_LINKED:
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_STRATEGY_RECORD, XTRUE, SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_MANUAL_RECORD, XFALSE, SQL_AND);
                DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_BOOKING_TYPE, DBP_BOOKING_TYPE_SERIES, "&", SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, XFALSE, SQL_AND);
                break;

            case CONTENT_BOOKING_TYPE_RECURRING_TBR:
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_STRATEGY_RECORD, XTRUE, SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_MANUAL_RECORD, XTRUE, SQL_AND);
                DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_BOOKING_TYPE, DBP_BOOKING_TYPE_RECURRING, "&", SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, XFALSE, SQL_AND);
                break;

            case CONTENT_BOOKING_TYPE_REMOTE_RECORD:
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_STRATEGY_RECORD, XTRUE, SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_MANUAL_RECORD, XFALSE, SQL_AND);
                DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_BOOKING_TYPE, DBP_BOOKING_TYPE_REMBOOK, "&", SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, XFALSE, SQL_AND);
                break;

            case CONTENT_BOOKING_TYPE_REMOTE_REMINDER:
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_STRATEGY_REMIND, XTRUE, SQL_AND);
                DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_BOOKING_TYPE, DBP_BOOKING_TYPE_REMBOOK, "&", SQL_AND);
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, XFALSE, SQL_AND);
                break;

            case CONTENT_BOOKING_TYPE_PUSH:
                DP_UTIL_AddIntWithOperand(PVRDB_DB_TYPE_PLANNER, sql_query,
                    EMD_PLANNER_PROP_BOOKING_TYPE, DBP_BOOKING_TYPE_PUSH, "&", SQL_AND);
                break;

            case CONTENT_BOOKING_TYPE_REMOTE_DOWNLOAD:
                is_booking_type_valid = FALSE;
                PVR_LOG_INFO3(("MapGSABookingInfoFromDVRFilter: Unsupported booking type![%d]",
                    dvr_filter->booking_type));
                break;

            default:
                is_booking_type_valid = FALSE;
                status = DP_API_STATUS_NOT_OK;
                PVR_LOG_INFO3(("MapGSABookingInfoFromDVRFilter: Unsupported booking type![%d]",
                    dvr_filter->booking_type));
                break;
        }

        if ((DP_API_STATUS_OK != status) || (FALSE == is_booking_type_valid))
        {
            DPUTIL_RemoveLastStr((char *)sql_query, SQL_OPEN_PARENTHESIS);
            break;
        }

        /* ( FILTER_1 AND FILTER_2 AND ((MAP_EVENT_STATUS_1) OR (MAP_EVENT_STATUS_2)) AND (CLASSIFICATION_TYPE_1) ) */

        if (dvr_filter->nb_event_status_masks)
        {
            query_index = strlen((char *)sql_query);
            query_index += sprintf((char *)&sql_query[query_index], SQL_OPEN_PARENTHESIS);

            do
            {
                query_index += sprintf((char *)&sql_query[query_index], SQL_OPEN_PARENTHESIS);
                MapEventStatus(&(event_status_mask), sql_query);
                query_index = strlen((char *)sql_query);
                query_index += sprintf((char *)&sql_query[query_index], SQL_CLOSE_PARENTHESIS SQL_OR);
                num_of_masks--;
            } while (num_of_masks > 0);

            /* If any open paranthesis added by MAP_EVENT_STATUS it should be closed */
            DPUTIL_RemoveLastStr((char *)sql_query, SQL_OR);

            if (FALSE == DPUTIL_RemoveLastStr((char *)sql_query, SQL_OPEN_PARENTHESIS))
            {
                query_index = strlen((char *)sql_query);
                query_index += sprintf((char *)&sql_query[query_index], SQL_CLOSE_PARENTHESIS);
            }
        }

        /* Classification type */
        if (dvr_filter->classification_type_mask)
        {
            if (FALSE == DPUTIL_SearchLastStr((char *)sql_query, SQL_AND))
            {
                query_index = strlen((char *)sql_query);
                query_index += sprintf((char *)&sql_query[query_index], SQL_AND);
            }

            MapClassficationTypeFromDVRFilter(dvr_filter->classification_type_mask, sql_query);
        }

        DPUTIL_RemoveLastStr((char *)sql_query, SQL_AND);

        /* If any open paranthesis added it should be closed */
        if (FALSE == DPUTIL_RemoveLastStr((char *)sql_query, SQL_OPEN_PARENTHESIS))
        {
            query_index = strlen((char *)sql_query);
            query_index += sprintf((char *)&sql_query[query_index], SQL_CLOSE_PARENTHESIS);
        }
    } while (FALSE);

    PVR_LOG_INFO3(("MapGSABookingInfoFromDVRFilter: [Exit] num_of_masks [%d] sql_query[%s]",
        num_of_masks, sql_query));
    return status;
}
/******************************************************************************
 *  Function Name : SetDVRFilterArrayParam
 *****************************************************************************/
 /*!
 *  \brief          Frame SQL query with dvr filter.
 *
 *  \param          filter - Global search filter.
 *                  sql_query - SQL Query string to update.
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS SetDVRFilterArrayParam(
            _in_ DVR_FILTER_LIST *dvr_filter_list, _out_ UBYTE *sql_query)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT count = 0;
    USHORT query_index = 0;
    USHORT query_length = 0;

    PVR_DECLARE_FUNCTION("SetDVRFilterArrayParam");
    PVR_LOG_INFO1(("num_of_filters[%d]", dvr_filter_list->num_of_filters));

    query_index = strlen((char *)sql_query);
    query_index += sprintf((char *)&sql_query[query_index], SQL_OPEN_PARENTHESIS);

    while ((count < dvr_filter_list->num_of_filters) && (DP_API_STATUS_OK == status))
    {
        status = MapGSABookingInfoFromDVRFilter(&(dvr_filter_list->dvr_filters[count]), sql_query);

        count++;
        query_length = strlen((char *)sql_query);
        if ((query_index != query_length) && (count < dvr_filter_list->num_of_filters))
        {
            query_index = query_length;
            query_index += sprintf((char *)&sql_query[query_index], "%s", SQL_OR);
        }
    }

    DPUTIL_RemoveLastStr((char *)sql_query, SQL_OR);

    if (FALSE == DPUTIL_RemoveLastStr((char *)sql_query, SQL_OPEN_PARENTHESIS))
    {
        query_index = strlen((char *)sql_query);
        query_index += sprintf((char *)&sql_query[query_index], SQL_CLOSE_PARENTHESIS);
    }

    PVR_LOG_INFO1(("SetDVRFilterArrayParam: sql_query[%s]", sql_query));

    return status;
}

/******************************************************************************
 *  Function Name : AppendContentLocatorListFilter
 *****************************************************************************/
 /*!
 *  \brief          Append SQL query with filters related to Content locator list
 *
 *  \param          gs_filter - Global search filter.
 *                  sql_query - SQL Query string to update.
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS AppendContentLocatorListFilter(
                        _in_ DBO_SEARCH_FILTER *dbo_search_filter,
                        _in_ SEARCH_TYPE search_type,
                        _out_ UBYTE *sql_query)
{
    EMD_PLANNER_PROP    group_type_prop = 0;
    int                 query_len = 0;
    USHORT              locator_index = 0;
    USHORT              query_index = 0;
    CU_CONTENT_SOURCE   cu_source = CU_CONTENT_SOURCE_INVALID;
    STATUS              cu_status = NOT_OK;
    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;
    CU_CONTENT_TYPE     content_type = CU_CONTENT_TYPE_INVALID;
    sqlite3_int64       event_ref_val = 0ULL;
    SEARCH_REQ_TYPES    req_type = SEARCH_REQ_TYPE_UNDEF;
    GSA_GROUP_TYPE_FLAG group_types = GSA_GROUP_TYPE_UNDEF;
    USHORT              num_locs_set = 0;
    ULONG               mask_high = 0;
    ULONG               mask_low = 0;
    LOCATOR             *locator = NULL;
    ULONG               start_time = 0;
    STATUS              cu_stat = ERROR;
    ULONG               series_id = 0;
    ULONG               signup_id = 0;
    unsigned char       group_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    ULONG               group_hash_key = 0;

    PVR_DECLARE_FUNCTION("AppendContentLocatorListFilter");

    mask_high = GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, filter_mask_hi);
    mask_low = GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, filter_mask_lo);
    locator = GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, locator);
    start_time = GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, start_time);

    PVR_LOG_INFO3(("no_of_loc: %u", GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, no_of_loc)));

    req_type = PVRSEARCH_UTIL_GetSearchReqType(dbo_search_filter, search_type);
    if (SEARCH_TYPE_GLOBALSEARCH == search_type)
    {
        group_types = PVRSEARCH_UTIL_GetGroupTypesRequired(&dbo_search_filter->gs_filter);
    }

    /* Append the open paranthesis */
    query_index = strlen((char *)sql_query);
    query_index += sprintf((char *)&sql_query[query_index], SQL_OPEN_PARENTHESIS);

    for (locator_index = 0;
            locator_index < (GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, no_of_loc));
            locator_index ++)
    {
        cu_source = CU_CONTENT_SOURCE_INVALID;
        content_type = CU_CONTENT_TYPE_INVALID;

        cu_status = CU_GetContentSource(&(locator[locator_index].content_identifier[0]), &cu_source);

        if ((OK == cu_status) &&
            (CU_CONTENT_SOURCE_LOCAL == cu_source))
        {
            cu_status = CU_GetContentType(&(locator[locator_index].content_identifier[0]), &content_type);

            if (OK == cu_status)
            {
                if (CU_CONTENT_TYPE_PVR == content_type)
                {
                    /* This is a request to get the Parent from the child. */
                    if (req_type == SEARCH_REQ_TYPE_GROUP_RES_ONLY &&
                        group_types != GSA_GROUP_TYPE_UNDEF)
                    {
                        if ((group_types & GSA_GROUP_TYPE_PRESENTATION) == GSA_GROUP_TYPE_PRESENTATION)
                        {
                            group_type_prop = EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY;
                        }

                        query_len = strlen((char*)sql_query);

                        /* Query: gpHashKy IN (SELECT gpHashKy FROM PLANNER WHERE SrsId IS NULL AND prgId=<value> ) */
                        sprintf((char*)&sql_query[query_len],
                                    "%s IN (SELECT %s FROM %s WHERE %s IS NULL AND %s=%ld)%s",
                                    PVRDB_GetPropertyName(group_type_prop),
                                    PVRDB_GetPropertyName(group_type_prop),
                                    TABLE_PLANNER,
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_PROGRAMID),
                                    locator[locator_index].loc.xtv_prog_id,
                                    SQL_OR);


                        if ((group_types & GSA_GROUP_TYPE_SERIES) == GSA_GROUP_TYPE_SERIES)
                        {
                            group_type_prop = EMD_PLANNER_PROP_SERIES_ID;
                        }
                        else if ((group_types & GSA_GROUP_TYPE_SIGNUP) == GSA_GROUP_TYPE_SIGNUP)
                        {
                            group_type_prop = EMD_PLANNER_PROP_SIGNUP_HDL_ID;
                        }

                        query_len = strlen((char*)sql_query);

                        /* Query: SrsId IN (SELECT SrsId FROM PLANNER WHERE prgId=<value> ) */
                        sprintf((char*)&sql_query[query_len], "%s IN (SELECT %s FROM %s WHERE %s=%ld)%s",
                                                              PVRDB_GetPropertyName(group_type_prop),
                                                              PVRDB_GetPropertyName(group_type_prop),
                                                              TABLE_PLANNER,
                                                              PVRDB_GetPropertyName(EMD_PLANNER_PROP_PROGRAMID),
                                                              locator[locator_index].loc.xtv_prog_id,
                                                              SQL_OR);
                    }
                    else
                    {
                        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_PROGRAMID,
                                        locator[locator_index].loc.xtv_prog_id, SQL_OR);
                    }
                    num_locs_set++;
                }
                else if(CU_CONTENT_TYPE_GROUP == content_type)
                {
                    cu_stat = CU_GetContentReference(locator[locator_index].content_identifier,CU_GET_REF_TYPE_SERIES_ID,(void*)&series_id,sizeof(ULONG));
                    if (cu_stat == OK)
                    {
                        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_SERIES_ID,
                                       series_id, SQL_OR);
                    }
                    else
                    {
                        cu_stat = CU_GetContentReference(locator[locator_index].content_identifier,CU_GET_REF_TYPE_SIGNUP_ID,(void*)&signup_id,sizeof(ULONG));

                        if (OK == cu_stat)
                        {
                            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_SIGNUP_HDL_ID, signup_id, SQL_OR);
                        }
                        else
                        {
                            cu_stat = CU_GetContentReference(locator[locator_index].content_identifier,
                                                             CU_GET_REF_TYPE_GROUP_ID,(void*)group_id,
                                                             MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                            if(cu_stat == OK)
                            {
                                group_hash_key = DB_UTIL_GetHash((const char *)group_id);
                                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY,
                                               group_hash_key, SQL_OR);
                            }
                        }
                    }
                    num_locs_set++;
                }
                else if (CU_CONTENT_TYPE_LINEAR == content_type)
                {
                    event_ref_val = DP_CREATE_EVENT_LOCATOR(locator[locator_index].loc.evt_ref.original_network_id, \
                                                            locator[locator_index].loc.evt_ref.transport_stream_id, \
                                                            locator[locator_index].loc.evt_ref.service_id, \
                                                            locator[locator_index].loc.evt_ref.event_id);

                    /* This is a request to get the Parent from the child. */
                    if (req_type == SEARCH_REQ_TYPE_GROUP_RES_ONLY &&
                        group_types != GSA_GROUP_TYPE_UNDEF)
                    {
                        if ((group_types & GSA_GROUP_TYPE_PRESENTATION) == GSA_GROUP_TYPE_PRESENTATION)
                        {
                            group_type_prop = EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY;
                        }

                        query_len = strlen((char*)sql_query);
                        /* Query: gpHashKy IN (SELECT gpHashKy FROM PLANNER WHERE SrsId IS NULL AND EvtRef=<value>*/
                        sprintf((char*)&sql_query[query_len], "%s IN (SELECT %s FROM %s WHERE %s IS NULL AND %s=%lld",
                                                              PVRDB_GetPropertyName(group_type_prop),
                                                              PVRDB_GetPropertyName(group_type_prop),
                                                              TABLE_PLANNER,
                                                              PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                                              PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_REF),
                                                              event_ref_val);

                        if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_START_TIME) == FILTER_MASK_START_TIME)
                        {
                            query_len = strlen((char*)sql_query);
                            sprintf((char*)&sql_query[query_len], " AND %s=%ld",
                                                                  PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_START_TIME),
                                                                  start_time);
                        }

                        query_len = strlen((char*)sql_query);
                        sprintf((char*)&sql_query[query_len], ")%s",SQL_OR);

                        if ((group_types & GSA_GROUP_TYPE_SERIES) == GSA_GROUP_TYPE_SERIES)
                        {
                            group_type_prop = EMD_PLANNER_PROP_SERIES_ID;
                        }
                        else if ((group_types & GSA_GROUP_TYPE_SIGNUP) == GSA_GROUP_TYPE_SIGNUP)
                        {
                            group_type_prop = EMD_PLANNER_PROP_SIGNUP_HDL_ID;
                        }

                        query_len = strlen((char*)sql_query);
                        /* Query: SrsId IN (SELECT SrsId FROM PLANNER WHERE prgId=<value> ) */
                        sprintf((char*)&sql_query[query_len], "%s IN (SELECT %s FROM %s WHERE %s=%lld",
                                                              PVRDB_GetPropertyName(group_type_prop),
                                                              PVRDB_GetPropertyName(group_type_prop),
                                                              TABLE_PLANNER,
                                                              PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_REF),
                                                              event_ref_val);

                        if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_START_TIME) == FILTER_MASK_START_TIME)
                        {
                            query_len = strlen((char*)sql_query);
                            sprintf((char*)&sql_query[query_len], " AND %s=%ld",
                                                                  PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_START_TIME),
                                                                  start_time);
                        }

                        query_len = strlen((char*)sql_query);
                        sprintf((char*)&sql_query[query_len], ")%s",SQL_OR);
                    }
                    else
                    {
                        DP_UTIL_AddInt64(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_EVENT_REF,
                                       event_ref_val, SQL_OR);
                    }
                    num_locs_set++;
                }
            }
        }
    }

    if (num_locs_set > 0)
    {
        status = DP_API_STATUS_OK;
        DPUTIL_RemoveLastStr((char *)sql_query, SQL_OR);

        /* Append the close paranthesis */
        query_index = strlen((char *)sql_query);
        sprintf((char *)&sql_query[query_index], "%s%s", SQL_CLOSE_PARENTHESIS, SQL_AND);
    }
    else
    {

        /* Remove open paranthesis */
        DPUTIL_RemoveLastStr((char *)sql_query, SQL_OPEN_PARENTHESIS);
    }

    PVR_LOG_INFO3(("sql_query: %s", sql_query));
    return status;
}

/******************************************************************************
 *  Function Name : AppendDownloadListOrderSortType
 *****************************************************************************/
 /*!
 *  \brief          Append Download list order sort type for SQL query.
 *
 *  \param          sort_criteria[in]   - Sort criteria of Download list order.
 *                  sql_query[out]      - SQL Query string to update.
 *                  p_query_length[out] - SQL query length to be updated.
 *
 *  \return         None
 *
 *****************************************************************************/
static void AppendDownloadListOrderSortType(
                _in_ GSA_SORT_CRITERION   *sort_criteria,
                _out_ UBYTE               *sql_query,
                _out_ ULONG               *p_query_length)
{
    ULONG   temp_query_length = 0;

    temp_query_length = *p_query_length;
    temp_query_length += sprintf((char *)(sql_query + temp_query_length),"%s%s%s", SQL_OPEN_PARENTHESIS,SQL_CASE,SQL_WHEN);

    (void)DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                       EMD_PLANNER_PROP_MSP_SESSION_STATE,
                       DBP_SESSION_STATE_ACTIVE,
                       NULL);
    temp_query_length =  strlen((const char*)sql_query);
    temp_query_length += sprintf((char *)(sql_query + temp_query_length), "%s%d%s",
                                            SQL_THEN, PPVR_DOWNLOAD_LIST_SORT_PRIORITY_ACTIVE, SQL_WHEN);

    (void)DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                       EMD_PLANNER_PROP_MSP_SESSION_STATE,
                       DBP_SESSION_STATE_QUEUED,
                       NULL);

    temp_query_length =  strlen((const char*)sql_query);
    temp_query_length += sprintf((char *)(sql_query + temp_query_length), "%s%d%s",
                                    SQL_THEN, PPVR_DOWNLOAD_LIST_SORT_PRIORITY_QUEUED, SQL_WHEN);

    (void)DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
                       EMD_PLANNER_PROP_MSP_SESSION_STATE,
                       DBP_SESSION_STATE_SUSPENDED,
                       NULL);

    temp_query_length =  strlen((const char*)sql_query);

    /* Sort order is DOWNLOADING(ACTIVE), QUEUED and SUSPENDED/PAUSED for ascending */
    /* Sort order is SUSPENDED/PAUSED, QUEUED and DOWNLOADING(ACTIVE) for descending */
    temp_query_length += sprintf((char *)(sql_query + temp_query_length), "%s%d%s%d%s%s%s",
                                    SQL_THEN, PPVR_DOWNLOAD_LIST_SORT_PRIORITY_SUSPENDED,
                                    SQL_ELSE, PPVR_DOWNLOAD_LIST_SORT_PRIORITY_DEFAULT,
                                    SQL_END, SQL_CLOSE_PARENTHESIS,
                                    (sort_criteria->order_type == GSA_SORT_ORDER_ASCENDING)?SQL_ASCENDING:SQL_DESCENDING);

    /* Within each sort priority, MSP List position has to be used for sorting. */
    temp_query_length += sprintf((char *)(sql_query + temp_query_length), ",");
    temp_query_length += sprintf((char *)(sql_query + temp_query_length),
                                 (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_MSP_LIST_POSITION));
    temp_query_length += sprintf((char *)(sql_query + temp_query_length),
                                 (sort_criteria->order_type == GSA_SORT_ORDER_ASCENDING)?SQL_ASCENDING:SQL_DESCENDING);

    *p_query_length = temp_query_length;
}

/******************************************************************************
 *  Function Name : PVR_FormatSQLBasicMetadataCondition
 *****************************************************************************/
 /*!
 *  \brief          Frame SQL query with basic metadata condition.
 *
 *  \param          gs_filter - Global search filter.
 *                  sql_query - SQL Query string to update.
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
SYSTEM_STATUS PVRSEARCH_UTIL_FormatSQLBasicMetadataCondition(
            _in_ DBO_SEARCH_FILTER *dbo_search_filter,
            _in_ SEARCH_TYPE search_type,
            _out_ UBYTE *sql_query)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    ULONG  mask_high = 0;
    ULONG  mask_low = 0;
    USHORT query_index = 0U;
#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
    USHORT buffer_len = MAX_DB_STRING_LENGTH - 2;
#endif

    PVR_DECLARE_FUNCTION("PVRSEARCH_UTIL_FormatSQLBasicMetadataCondition");

    mask_high = GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, filter_mask_hi);
    mask_low = GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, filter_mask_lo);

    PVR_LOG_INFO1(("hi[0x%lx] low[0x%lx]", mask_high,  mask_low));

#ifndef GSA_DVR_PLUGIN_IGNORE_UNSUPPORTED_GSA_PARAMS
    if ((SEARCH_TYPE_GLOBALSEARCH == search_type) && (FILTER_MASK(mask_high, mask_low) & (~GS_LOCAL_VALID_SEARCH_PARAM)))
    {
        PVR_LOG_INFO1(("Unsupported PARAM depends on client config [%llu] ~[%llu] [%llu]",
            GS_LOCAL_VALID_SEARCH_PARAM,
            ~GS_LOCAL_VALID_SEARCH_PARAM,
            (FILTER_MASK(mask_high, mask_low) & (~GS_LOCAL_VALID_SEARCH_PARAM))));

        return DP_API_STATUS_INVALID_PARAMETER;
    }
#endif
    /* else SEARCH_TYPE_AUTOCOMPLETE Not madatory */
    do
    {
        /* To avoid getting RB event entries */
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_SHOW, TRUE, SQL_AND);
        /* To avoid getting events which are already marked for deletion but deletion yet to happen.
           This used to be the case when complete series is deleted, where xtv takes more time to
           actually delete those events, but app gets notified that its all over. Thus to avoid
           showing them in listing, this flag is used */
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
            EMD_PLANNER_PROP_IS_DELETED, FALSE, SQL_AND);
        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query,
            EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE, CU_CONTENT_SOURCE_LOCAL, SQL_AND);

        if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_MAIN_CATEGORY) == FILTER_MASK_MAIN_CATEGORY)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_GENRE,
                GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, genre), SQL_AND);
        }

        if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_SUB_CATEGORY) == FILTER_MASK_SUB_CATEGORY)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_SUBGENRE,
                GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, sub_genre), SQL_AND);
        }

        if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_MAX_PARENTAL_RATING)== FILTER_MASK_MAX_PARENTAL_RATING)
        {
            DP_UTIL_AddMax(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_PARENTAL_RATING,
                GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, parental_rating_max), SQL_AND);
        }

        if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_MIN_PARENTAL_RATING)== FILTER_MASK_MIN_PARENTAL_RATING)
        {
            DP_UTIL_AddMin(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_PARENTAL_RATING,
                GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, parental_rating_min), SQL_AND);
        }

        if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_CRITERIA_FLAGS) == FILTER_MASK_CRITERIA_FLAGS)
        {
            SetCriteriaFlag(GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, criteria_flag), sql_query);
        }

        if((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_LOGICAL_CHANNEL_NUMBER) == FILTER_MASK_LOGICAL_CHANNEL_NUMBER)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_CHANNEL_NUMBER,
                dbo_search_filter->gs_filter.channel_number, SQL_AND);
        }

        if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_DISK_STORE_TYPE)== FILTER_MASK_DISK_STORE_TYPE)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_KEEP_FLAG,
                dbo_search_filter->gs_filter.content_resident_status, SQL_AND);
        }

        if ((FILTER_MASK(mask_high,mask_low) & FILTER_MASK_VIEWED_CONTENT)== FILTER_MASK_VIEWED_CONTENT)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_IS_VIEWED,
                dbo_search_filter->gs_filter.content_viewed_status, SQL_AND);
        }
        if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_OFFER_TYPE) == FILTER_MASK_OFFER_TYPE)
        {
            DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_PURCHASED_OFFER_TYPE,
                GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, offer_type), SQL_AND);
        }
#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
        memset(&stripped_encoded_chars_in_search_str, 0, MAX_DB_STRING_LENGTH);
#endif

        if (SEARCH_TYPE_AUTOCOMPLETE == search_type)
        {
            if ('\0' != dbo_search_filter->as_filter.input_string[0])
            {
#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
                DPUTIL_RemoveDvbCharacter(dbo_search_filter->as_filter.input_string,
                                          stripped_encoded_chars_in_search_str,
                                          &buffer_len);

                query_index = strlen((const char *)sql_query);
                sprintf((char *)(sql_query + query_index), "(stripEncodingPrefix(%s) LIKE '%s%%%%') %s",
                                (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_TITLE),
                                stripped_encoded_chars_in_search_str,
                                SQL_AND);
#else
                query_index = strlen((const char *)sql_query);
                sprintf((char *)(sql_query + query_index), "(%s LIKE '%s%s%%%%') %s",
                                (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_TITLE),
                                SKIP_CHAR_SET_CODE,
                                dbo_search_filter->as_filter.input_string,
                                SQL_AND);
#endif
            }
        }
        else
        {
            if ((FILTER_MASK(mask_high,mask_low) & FILTER_MASK_SEARCH_STRING )== FILTER_MASK_SEARCH_STRING )
            {
#ifdef PLANNER_SEARCH_TEMP_FIX_FOR_SPECIAL_CHAR
                DPUTIL_RemoveDvbCharacter(dbo_search_filter->gs_filter.search_string,
                                          stripped_encoded_chars_in_search_str,
                                          &buffer_len);

                query_index = strlen((const char *)sql_query);
                sprintf((char *)&sql_query[query_index], "(stripEncodingPrefix(%s) LIKE '%s%%') %s",
                            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_TITLE),
                            stripped_encoded_chars_in_search_str,
                            SQL_AND);
#else
                query_index = strlen((const char *)sql_query);
                sprintf((char *)&sql_query[query_index], "(%s LIKE '%s%s%%') %s",
                            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_TITLE),
                            SKIP_CHAR_SET_CODE,
                            dbo_search_filter->gs_filter.search_string,
                            SQL_AND);
#endif
            }
        }

        if ((FILTER_MASK(mask_high,mask_low) & FILTER_MASK_CONTENT_LOCATOR_LIST)== FILTER_MASK_CONTENT_LOCATOR_LIST)
        {
            status = AppendContentLocatorListFilter(dbo_search_filter, search_type, sql_query);

            if (DP_API_STATUS_OK != status)
            {
                PVR_LOG_ERROR(("Failed to set content locator list filters"));
                break;
            }
        }

        if ((FILTER_MASK(mask_high,mask_low) & FILTER_MASK_DVR_FILTERS) == FILTER_MASK_DVR_FILTERS)
        {
            status = SetDVRFilterArrayParam(
                        GET_SEARCH_FILTER_VALUE_REF(search_type, dbo_search_filter, dvr_filter_list),
                        sql_query);

            if (DP_API_STATUS_OK != status)
            {
                PVR_LOG_ERROR(("Failed to set DVR Filter array params"));
                break;
            }
        }

        DPUTIL_RemoveLastStr((char *)sql_query, SQL_AND);
        PVR_LOG_INFO1(("FormatSQLBasicMetadataCondition: sql_query[%s]", sql_query));
    }while(FALSE);

    return status;
}

SYSTEM_STATUS PVRSEARCH_UTIL_AppendSortCriteria(
    DBO_SEARCH_PLUGIN_INTERNAL *plugin_internal, ULONG *query_length, UBYTE *filter_str)
{
    ULONG       status =DP_API_STATUS_OK;
    USHORT      sort_index = 0;
    BOOLEAN     is_sort_done = false;
    GSA_SORT_CRITERIA_LIST  *sort_criteria = NULL;
    PVR_DECLARE_FUNCTION("PVRSEARCH_UTIL_AppendSortCriteria");

    sort_criteria = &(((DBO_SEARCH_REQ_SESSION *)plugin_internal->session_info)->sort_criteria);


    if ((sort_criteria == NULL) && (query_length == NULL) && (filter_str == NULL))
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        PVR_LOG_ERROR(("AppendSortCriteria: Invalid input params"));
        return status;
    }

    if(sort_criteria->num_sort_criterion != 0U)
    {
        PVR_LOG_INFO3(("AppendSortCriteria num_sort_criterion %lu", sort_criteria->num_sort_criterion));
        for(sort_index = 0U; sort_index< sort_criteria->num_sort_criterion; ++sort_index)
        {
            PVR_LOG_INFO2(("AppendSortCriteria sort_type[%lu] %lu", sort_index,
                sort_criteria->criteria[sort_index].field_type));

            switch (sort_criteria->criteria[sort_index].field_type)
            {
                case GSA_RESULT_SORT_FIELD_START_TIME:
                case GSA_RESULT_SORT_FIELD_RESULT_NAME:
                case GSA_RESULT_SORT_FIELD_DOWNLOAD_LIST_ORDER:
                case GSA_RESULT_SORT_FIELD_SERIES_FIRST:
                case GSA_RESULT_SORT_FIELD_EXPIRATION_TIME:
                    /* append ORDER BY in sql very first time(Only Once) after checking the valid field type */
                    if( false == is_sort_done)
                    {
                        *query_length += sprintf((char *)(filter_str + *query_length), " ORDER BY ");
                        is_sort_done = true;
                    }
                    else
                    {
                        /* insert comma since there are multiple sorting set by application */
                        *query_length += sprintf( (char *)(filter_str + *query_length), ",");
                    }
                    break;
                default:
                    PVR_LOG_ERROR(("sort field type :%d is not handled",
                                        sort_criteria->criteria[sort_index].field_type));
                    break;
            }

            switch (sort_criteria->criteria[sort_index].field_type)
            {
                case GSA_RESULT_SORT_FIELD_START_TIME:
                    *query_length += sprintf(
                                                (char *)(filter_str + *query_length),
                                                (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EVENT_START_TIME));

                    /* sort type */
                    if(sort_criteria->criteria[sort_index].order_type == GSA_SORT_ORDER_ASCENDING)
                    {
                        *query_length += sprintf((char *)(filter_str + *query_length), SQL_ASCENDING);
                    }
                    else
                    {
                        *query_length += sprintf((char *)(filter_str + *query_length), SQL_DESCENDING);
                    }

                    /* extra filter to show recent failed asset on top */
                    *query_length += sprintf( (char *)(filter_str + *query_length), ",");

                    *query_length += sprintf(
                                                (char *)(filter_str + *query_length),
                                                (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_BOOKING_START_TIME));

                    *query_length += sprintf((char *)(filter_str + *query_length), SQL_DESCENDING);
                break;

                case GSA_RESULT_SORT_FIELD_RESULT_NAME:
                    /*Since CMDC source results are always getting stored to search DB in UTF8 format, it is required to store PPVR results too in UTF8 format.
                        to support alphabetic sorting inside aggregated search listing.
                        GBSEARCH_PLANNER_TITLE is a virtual column for PVR DB getting used to convert the Event title to UTF8 and then return the converted set of reslts to Search DB. */
                    if(TRUE == plugin_internal->plugin.ppvr_search_info.is_utf8_conv_reqd)
                    {
                        *query_length += sprintf((char *)(filter_str + *query_length),
                                                    GBSEARCH_PLANNER_TITLE);
                    }
                    else
                    {
                        *query_length += sprintf(   (char *)(filter_str + *query_length),
                            (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_TITLE));
                    }

                    /* sort type */
                    if(sort_criteria->criteria[sort_index].order_type == GSA_SORT_ORDER_ASCENDING)
                    {
                        *query_length += sprintf((char *)(filter_str + *query_length), SQL_ASCENDING);
                    }
                    else
                    {
                        *query_length += sprintf((char *)(filter_str + *query_length), SQL_DESCENDING);
                    }
                break;


                case GSA_RESULT_SORT_FIELD_DOWNLOAD_LIST_ORDER:
                    AppendDownloadListOrderSortType(&(sort_criteria->criteria[sort_index]),
                                                    filter_str,
                                                    query_length);
                break;

                case GSA_RESULT_SORT_FIELD_SERIES_FIRST:
                    *query_length += sprintf(
                                                (char *)(filter_str + *query_length),
                                                (char *)g_ppvr_virtual_property_schema_prop[0].column_name);

                    /* sort type */
                    if(sort_criteria->criteria[sort_index].order_type == GSA_SORT_ORDER_ASCENDING)
                    {
                        *query_length += sprintf((char *)(filter_str + *query_length), SQL_ASCENDING);
                    }
                    else
                    {
                        *query_length += sprintf((char *)(filter_str + *query_length), SQL_DESCENDING);
                    }

                break;

                case GSA_RESULT_SORT_FIELD_EXPIRATION_TIME:

                   /* the below query is to show all the non null values for ExpTme on top*/
                   /* sql query eg:
                                  SELECT Title,EStime,ExpTme FROM  PLANNER ORDER BY NOT COALESCE(ExpTme,0), Exptme ASC */
                    *query_length += sprintf((char *)(filter_str + *query_length), "%s%s%s%s%s%s%s,%s",
                                        SQL_NOT,SQL_COALESCE,
                                        SQL_OPEN_PARENTHESIS,/* (ExpTime,0) */
                                        (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EXPIRATION_TIME),
                                        ",",
                                        "0",
                                        SQL_CLOSE_PARENTHESIS,
                                        (char *)PVRDB_GetPropertyName(EMD_PLANNER_PROP_EXPIRATION_TIME));

                    /* sort type */
                    if(sort_criteria->criteria[sort_index].order_type == GSA_SORT_ORDER_DESCENDING)
                    {
                        *query_length += sprintf((char *)(filter_str + *query_length), SQL_DESCENDING);
                    }
                break;

                default:
                    PVR_LOG_ERROR(("sort field type :%d is not handled",
                                        sort_criteria->criteria[sort_index].field_type));
                break;
            }
        }
    }
    return status;
}

GSA_GROUP_TYPE_FLAG PVRSEARCH_UTIL_GetGroupTypesRequired (GLOBAL_SEARCH_FILTER *gs_filter)
{
    ULONG  mask_high = gs_filter->filter_mask_hi;
    ULONG  mask_low = gs_filter->filter_mask_lo;
    GSA_GROUP_TYPE_FLAG group_types = GSA_GROUP_TYPE_UNDEF;

    if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_GROUP_TYPE) == FILTER_MASK_GROUP_TYPE)
    {
        group_types = gs_filter->group_type;
    }

    return group_types;
}

SEARCH_REQ_TYPES PVRSEARCH_UTIL_GetSearchReqType(
            DBO_SEARCH_FILTER *dbo_search_filter,
            SEARCH_TYPE search_type)
{
    ULONG  mask_high = GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, filter_mask_hi);
    ULONG  mask_low = GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, filter_mask_lo);
    SEARCH_REQ_TYPES result_type = SEARCH_REQ_TYPE_UNDEF;
    UBYTE result_element_type = GET_SEARCH_FILTER_VALUE(search_type, dbo_search_filter, result_element_type);

    PVR_DECLARE_FUNCTION("PVRSEARCH_UTIL_GetSearchReqType");
    PVR_LOG_FN_ENTRY();


    PVR_LOG_INFO1(("GetSearchReqType: mask_high:[0x%lx] mask_low:[0x%lx] result elem type: [0x%x] ",
        mask_high, mask_low, result_element_type));

    /* If Group Locator is set, it is an Expansion request */
    if (
        (SEARCH_TYPE_GLOBALSEARCH == search_type) &&
        ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_GROUP_CONTENT_LOCATOR) == FILTER_MASK_GROUP_CONTENT_LOCATOR)
        )
    {
        if (strlen((char*)dbo_search_filter->gs_filter.content_group_id) != 0)
        {
            result_type = SEARCH_REQ_TYPE_EXPANDED_RES_ONLY;
        }
    }
    else if ((FILTER_MASK(mask_high, mask_low) & FILTER_MASK_RESULT_ELEMENT_TYPE) == FILTER_MASK_RESULT_ELEMENT_TYPE)
    {
        /* Both Group and Expansion bit-masks are set; it is a Collapsing Request */
        if (((result_element_type & GS_RESULT_ELEMENT_TYPE_GROUP) == GS_RESULT_ELEMENT_TYPE_GROUP) &&
            ((result_element_type & GS_RESULT_ELEMENT_TYPE_INDIVIDUAL) == GS_RESULT_ELEMENT_TYPE_INDIVIDUAL))
        {
            result_type = SEARCH_REQ_TYPE_GROUP_AND_INIDIVIDUAL_RES;
        }
        else if ((result_element_type & GS_RESULT_ELEMENT_TYPE_GROUP) == GS_RESULT_ELEMENT_TYPE_GROUP)
        {
            result_type = SEARCH_REQ_TYPE_GROUP_RES_ONLY;
        }
        else if ((result_element_type & GS_RESULT_ELEMENT_TYPE_INDIVIDUAL) == GS_RESULT_ELEMENT_TYPE_INDIVIDUAL)
        {
            result_type = SEARCH_REQ_TYPE_INDIVIDUAL_RES_ONLY;
        }
        else
        {
            result_type = SEARCH_REQ_TYPE_UNDEF;
        }
    }
    else
    {
        result_type = SEARCH_REQ_TYPE_UNDEF;
    }

    return result_type;
}

