/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Search Manager (Relative Iterators) / Query Controller
*  File Name                   : mhsi_qc_search_mgr_rel.c
*  Author                      : Chris Bassett
*  Originated                  : 01/02/2011
*
*  Description                 : This source file contains the implementation
*                                to perform relative iterator search operations
*                                on event databases.
*
******************************************************************************/

/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes  */
#include "binxml_api.h"
#include "apimhsi_common_ext.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_memman.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"
#include "mhsi_qc_binxml_hlpr.h"
#include "mhsi_qc_tools.h"

/* #define MHSI_QC_DEBUG_REL_SEARCH */

/** The maximum number of binds supported in prepared statements. */
#define MHSI_QC_REL_MAX_BINDS               (12U)

/** SQL WHERE clause string to get an event start time from an e_handle */
#define MHSI_QC_REL_EHANDLE_TO_STARTTIME    "((e_handle&524287)+:SEG_START_TIME-duration)"

/** SQL WHERE clause string to get an event end time from an e_handle */
#define MHSI_QC_REL_EHANDLE_TO_ENDTIME      "((e_handle&524287)+:SEG_START_TIME)"

/** SQL WHERE clause string to get an s_handle from an e_handle */
#define MHSI_QC_REL_EHANDLE_TO_SHANDLE      "(e_handle>>19)"

/**
 * Macro for locking the segment data list.
 */
#define MHSI_QC_REL_SEG_DATA_LOCK()                                                         \
    do                                                                                      \
    {                                                                                       \
        if (SYSTEMUTIL_THR_MutexLock(&g_mhsi_qc_resource_mgmt.event_seg_data_mutex) !=      \
                SYSTEMUTIL_STATUS_OK)                                                       \
        {                                                                                   \
            MHSI_QC_LOG_ERROR(("Unable to lock mutex"));                                    \
        }                                                                                   \
    } while(0)

/**
 * Macro for unlocking the segment data list.
 */
#define MHSI_QC_REL_SEG_DATA_UNLOCK()                                                       \
    do                                                                                      \
    {                                                                                       \
        if (SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_qc_resource_mgmt.event_seg_data_mutex) !=    \
                SYSTEMUTIL_STATUS_OK)                                                       \
        {                                                                                   \
            MHSI_QC_LOG_ERROR(("Unable to unlock mutex"));                                  \
        }                                                                                   \
    } while(0)

/**
 * Macro for safely concatenating two strings into buffer.
 * The buffer must be at least #MHSI_QC_BIG_QUERY_BUFFER_SIZE bytes in size!
 */
#define MHSI_QC_REL_STRNCAT(to_str, from_str)  \
                MHSI_QC_REL_Strncat((to_str), (from_str), __LINE__)

/**
 * Macro for abs(), which may not be supported on all platforms.
 */
#define MHSI_QC_REL_ABS(i) (((i) < 0) ? -(i) : (i))


/**
 * Identifies which segment data should be returned.
 */
typedef enum
{
    MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_UNDEF,
    MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_AT_OR_BEFORE_TIME,
    MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_AT_OR_AFTER_TIME,
    MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_NEXT_BEFORE_TIME,
    MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_NEXT_AFTER_TIME,
    MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_LASTVALUE
} MHSI_QC_GET_SEG_DATA_REQUEST_TYPE;

/**
 * This structure, used in a linked list, contains event segment information.
 */
typedef struct MHSI_QC_REL_SEG_DATA_TAG
{
    uint32_t start_time;
    uint32_t end_time;
    struct MHSI_QC_REL_SEG_DATA_TAG *prev;
    struct MHSI_QC_REL_SEG_DATA_TAG *next;
} MHSI_QC_REL_SEG_DATA;

/**
 * Structure used by @a f_mhsi_qc_query_data[] array to map query types to
 * data about the query.
 */
typedef struct MHSI_QC_REL_QUERY_DATA_TAG
{
    bool use_exact;
    bool exact_position;
    bool backwards_search;
} MHSI_QC_REL_QUERY_DATA;


extern MHSI_QC_SEARCH_SESSION_MGMT g_mhsi_qc_search_sessions[];
extern MHSI_QC_CONTEXT_MGMT g_mhsi_qc_resource_mgmt;

/**
 * A linked list of segment start and end times.
 */
static MHSI_QC_REL_SEG_DATA *f_mhsi_qc_seg_data_start = NULL;
static MHSI_QC_REL_SEG_DATA *f_mhsi_qc_seg_data_end = NULL;

/**
 * Maps query type to query properties.
 */
static const MHSI_QC_REL_QUERY_DATA f_mhsi_qc_query_data[MHSI_QC_REL_QUERY_TYPE_LASTVALUE] =
{
    { true,  false, false }, /* MHSI_QC_REL_QUERY_TYPE_INEXACT_FWD */
    { true,  true,  false }, /* MHSI_QC_REL_QUERY_TYPE_EXACT_FWD   */
    { true,  false, true  }, /* MHSI_QC_REL_QUERY_TYPE_INEXACT_BWD */
    { true,  true,  true  }, /* MHSI_QC_REL_QUERY_TYPE_EXACT_BWD   */
    { false, false, false }, /* MHSI_QC_REL_QUERY_TYPE_MOVE_DVB    */
    { false, false, false }, /* MHSI_QC_REL_QUERY_TYPE_MOVE_TVA    */
    { false, false, false }  /* MHSI_QC_REL_QUERY_TYPE_MOVE_XSI    */
};


void MHSI_QC_LockSearchSessionMutex(SYSTEMUTIL_THR_Mutex_t* search_mutex);

void MHSI_QC_UnLockSearchSessionMutex(SYSTEMUTIL_THR_Mutex_t* search_mutex);

static MHSI_INT_STATUS MHSI_QC_REL_InitializeSearch(MHSI_QC_SEARCH_RELATIVE_DATA **rel_search_session);

static MHSI_INT_STATUS MHSI_QC_REL_GetAlternativeContentHandlesByEvtRef(
                                               MHSI_QC_SEARCH_RELATIVE_DATA **rel_search_session);

static MHSI_INT_STATUS MHSI_QC_REL_IsSearchForAlternatives(MHSI_QC_SEARCH_RELATIVE_DATA **rel_search_session,
                                                           bool *is_alternative);

static MHSI_INT_STATUS MHSI_QC_REL_GetContentInfoByEvtRefCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result);
static void MHSI_QC_MapHowRelatedTypesToAPI(MHSI_QC_CONTENT_HOW_RELATED_TYPE binxml_type,
                                            MHSI_API_ALTERNATIVE_EVENT_TYPES *alternative_type,
                                            MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE *out_param_alternative_type);

static bool MHSI_QC_REL_IgnoreParameterForQuery(MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                                                MHSI_API_IN_PARAM_TYPE param_type);

/*============================================================================*/
/*  Local Functions                                                           */
/*============================================================================*/

/*******************************************************************************
 * Function Name : MHSI_QC_REL_GetRelativeQueryType
 ******************************************************************************/
/*!
 *  @brief              Given the query details, returns the first matching
 *                      query type.
 *
 *  This function should only be used for obtaining exact and inexact query
 *  types (where f_mhsi_qc_query_data.use_exact == true).
 *
 *  @param[in]          exact_position - true if the query is starting from an
 *                                       exact position.
 *
 *  @param[in]          backwards_search - true if the query is working in
 *                                         decending order.
 *
 *  @return             The query type
 ******************************************************************************/
static MHSI_QC_REL_QUERY_TYPE MHSI_QC_REL_GetRelativeQueryType(
                                                        bool exact_position,
                                                        bool backwards_search)
{
    MHSI_QC_REL_QUERY_TYPE query_type;

    for (query_type = MHSI_QC_REL_QUERY_TYPE_INEXACT_FWD;
         query_type < MHSI_QC_REL_QUERY_TYPE_LASTVALUE;
         query_type++)
     {
        if ((f_mhsi_qc_query_data[query_type].use_exact == true) &&
            (f_mhsi_qc_query_data[query_type].exact_position == exact_position) &&
            (f_mhsi_qc_query_data[query_type].backwards_search == backwards_search))
        {
            break;
        }
     }

    return query_type;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_GetSegData
 ******************************************************************************/
/*!
 *  @brief              Gets Event DB segment information.
 *
 *  @param[in]          time_date - reference time from whicg the correct
 *                                  segment is identified.
 *
 *  @param[in]          backwards_search - true if the search direction is
 *                                         backwards.
 *
 *  @param[in]          next - true if the following segemnt data is required.
 *
 *  @param[out]         seg_data - the returned segment data (may be NULL).
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_INFO_NOT_FOUND - No segment found.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_GetSegData(
                                uint32_t time_date,
                                bool backwards_search,
                                bool next,
                                MHSI_QC_REL_SEG_DATA *seg_data)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    MHSI_QC_GET_SEG_DATA_REQUEST_TYPE request_type;
    MHSI_QC_REL_SEG_DATA *curr_seg = NULL;
    MHSI_QC_REL_SEG_DATA *found_seg_data = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_GetSegData");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_REL_SEG_DATA_LOCK();

    if (backwards_search == false)
    {
        request_type = (next == false) ?
                            MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_AT_OR_AFTER_TIME :
                            MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_NEXT_AFTER_TIME;
    }
    else
    {
        request_type = (next == false) ?
                            MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_AT_OR_BEFORE_TIME :
                            MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_NEXT_BEFORE_TIME;
    }

    switch (request_type)
    {
        case MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_AT_OR_BEFORE_TIME:
        {
            curr_seg = f_mhsi_qc_seg_data_end;
            while (curr_seg != NULL)
            {
                if (curr_seg->start_time <= time_date)
                {
                    found_seg_data = curr_seg;
                    status = MHSI_INT_STATUS_OK;
                    break;
                }
                curr_seg = curr_seg->prev;
            }
        }
        break;

        case MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_AT_OR_AFTER_TIME:
        {
            curr_seg = f_mhsi_qc_seg_data_start;
            while (curr_seg != NULL)
            {
                if (curr_seg->end_time >= time_date)
                {
                    found_seg_data = curr_seg;
                    status = MHSI_INT_STATUS_OK;
                    break;
                }
                curr_seg = curr_seg->next;
            }
        }
        break;

        case MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_NEXT_BEFORE_TIME:
        {
            curr_seg = f_mhsi_qc_seg_data_end;
            while (curr_seg != NULL)
            {
                if ((time_date >= curr_seg->start_time ) &&
                    (time_date <= curr_seg->end_time))
                {
                    if (curr_seg->prev != NULL)
                    {
                        found_seg_data = curr_seg->prev;
                        status = MHSI_INT_STATUS_OK;
                    }
                    break;
                }
                curr_seg = curr_seg->prev;
            }
        }
        break;

        case MHSI_QC_REL_SEG_DATA_REQUEST_TYPE_NEXT_AFTER_TIME:
        {
            curr_seg = f_mhsi_qc_seg_data_start;
            while (curr_seg != NULL)
            {
                if ((time_date >= curr_seg->start_time ) &&
                    (time_date <= curr_seg->end_time))
                {
                    if (curr_seg->next != NULL)
                    {
                        found_seg_data = curr_seg->next;
                        status = MHSI_INT_STATUS_OK;
                    }
                    break;
                }
                curr_seg = curr_seg->next;
            }
        }
        break;

        default:
        {
            MHSI_QC_LOG_ERROR(("Unexpected request type %d", request_type));
            status = MHSI_INT_STATUS_NOT_OK;
        }
        break;
    }

    if ((seg_data != NULL) &&
        (found_seg_data != NULL))
    {
        *seg_data = *found_seg_data;
    }

    MHSI_QC_REL_SEG_DATA_UNLOCK();

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_RelativeSearchCallback
 ******************************************************************************/
/*!
 *  @brief          Callback function to store search results.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_RelativeSearchCallback(
                            void* p_arg,
                            int32_t argc,
                            const char** str_val,
                            const int32_t* str_len,
                            const int32_t* int_val,
                            void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                                    (MHSI_QC_SEARCH_SESSION_MGMT *)p_arg;
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;
    MHSI_API_SEARCH_RELATIVE *rel_search_criteria =
                                rel_search_session->criteria->search_element.relative;
    MHSI_QC_DB_SLOT* evt_slot = rel_search_session->evt_slot;
    MHSI_QC_COMPLETE_EVENT_REQUEST request;
    MHSI_API_INPUT_EVENT_EX event_criteria;
    uint32_t result_ehandle;
    uint32_t result_duration;
    uint32_t result_lcn;
    uint32_t result_starttime;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_RelativeSearchCallback");
    MHSI_QC_LOG_FN_ENTRY();

    str_val = str_val;
    result = result;

    result_ehandle   = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];
    result_duration  = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];
    result_lcn       = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_2];
    result_starttime = ((result_ehandle & END_TIME_MASK) +
                        evt_slot->db_mgmt.start_date_time) -
                       result_duration;

    memset(&request, 0 , sizeof(request));

    request.e_handle       = result_ehandle;
    request.seg_start_time = evt_slot->db_mgmt.start_date_time;
    request.seg_end_time   = evt_slot->db_mgmt.end_date_time;
    request.search_session = search_session;

    /* event_criteria.num_of_results must be set to the number of results
       requested for the search. It is used internally for memory management by
       MHSI_QC_RetrieveRequisiteEventInfo() */
    event_criteria.request_fields = rel_search_session->get_result_criteria->request_fields;
    event_criteria.in_param_bag   = rel_search_criteria->in_param_bag;
    event_criteria.num_of_params  = rel_search_criteria->num_of_params;
    event_criteria.num_of_results = (uint16_t)rel_search_session->get_result_criteria->no_of_elements;
    event_criteria.start_offset   = 0U;
    event_criteria.memory_chunk   = rel_search_session->get_result_criteria->memory_chunk;
    event_criteria.memory_size    = rel_search_session->get_result_criteria->memory_size;

    /*
     * Get all required event information for this e-handle.
     */
    status = MHSI_QC_RetrieveRequisiteEventInfo(
                                &request,
                                &event_criteria,
                                search_session->max_search_results_found +
                                    rel_search_session->query_results_count,
                                RETRIEVE_EVENT_DB_READ_STATE,
                                rel_search_session->evt_slot);
    if (status == MHSI_INT_STATUS_INFO_NOT_FOUND)
    {
        /* If MHSI_QC_RetrieveRequisiteEventInfo() returns Not Found, then this
           means that some input param bag filters affect BinXML fields. This
           is currently unsupported! It means that any move position operation
           will not work correctly, as moves do not take into account results
           that are filtered by BinXML fields. */
        MHSI_QC_LOG_WARN(("MHSI_QC_RetrieveRequisiteEventInfo discarded result!"));
        status = MHSI_INT_STATUS_OK;
    }
    else if (status == MHSI_INT_STATUS_OK)
    {
        MHSI_QC_LOG_INFO1(("Relative search found match - e-handle 0x%08X (s-handle %u, %u-%u), LCN %u in segment %u - %u",
                            result_ehandle,
                            result_ehandle >> 19U,
                            result_starttime,
                            (result_ehandle & END_TIME_MASK) + request.seg_start_time,
                            result_lcn,
                            request.seg_start_time,
                            request.seg_end_time));

        rel_search_session->query_results_count++;

        /*
         * Store the position of this result so that, if we move into the next
         * segment and that segment has this event duplicated, the result can be
         * excluded.
         */
        rel_search_session->last_result_pos.time_lcn.date_time = result_starttime;
        rel_search_session->last_result_pos.time_lcn.lcn       = result_lcn;
    }
    else
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_RetrieveRequisiteEventInfo failed."));
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_RelativeSearchNoPopulateCallback
 ******************************************************************************/
/*!
 *  @brief          Callback function to count search results.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_RelativeSearchNoPopulateCallback(
                            void* p_arg,
                            int32_t argc,
                            const char** str_val,
                            const int32_t* str_len,
                            const int32_t* int_val,
                            void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                                    (MHSI_QC_SEARCH_SESSION_MGMT *)p_arg;
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;
    MHSI_QC_DB_SLOT* evt_slot = rel_search_session->evt_slot;

    uint32_t result_ehandle;
    uint32_t result_duration;
    uint32_t result_lcn;
    uint32_t result_starttime;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_RelativeSearchNoPopulateCallback");
    MHSI_QC_LOG_FN_ENTRY();

    str_val = str_val;
    result = result;

    result_ehandle   = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];
    result_duration  = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];
    result_lcn       = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_2];
    result_starttime = ((result_ehandle & END_TIME_MASK) +
                        evt_slot->db_mgmt.start_date_time) -
                       result_duration;

    MHSI_QC_LOG_INFO1(("Relative move found match - e-handle 0x%08X (s-handle %u, %u-%u), LCN %u in segment %u - %u",
                        result_ehandle,
                        result_ehandle >> 19U,
                        result_starttime,
                        (result_ehandle & END_TIME_MASK) + evt_slot->db_mgmt.end_date_time,
                        result_lcn,
                        evt_slot->db_mgmt.end_date_time,
                        evt_slot->db_mgmt.end_date_time));

    rel_search_session->query_results_count++;
    rel_search_session->last_result_pos.time_lcn.date_time = result_starttime;
    rel_search_session->last_result_pos.time_lcn.lcn       = result_lcn;

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_ConvertParamToClause
 ******************************************************************************/
/*!
 *  @brief              Converts a parameter bag parameter into an SQL clause
 *                      and appends it to the supplied buffer.
 *
 *  @param[in]          rel_search_session - relative search session data.
 *
 *  @param[in]          param - a single input parameter for conversion.
 *
 *  @param[in]          buffer_size - size of @a buffer.
 *
 *  @param[out]         buffer - buffer to which the clause is appeneded.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_ConvertParamToClause(
                            MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                            const MHSI_API_IN_PARAM_BAG_PARAMETER *param,
                            size_t buffer_size,
                            char *buffer)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    int chars_written = 0;
    int temp_chars_written = 0;
    MHSI_API_IN_PARAM_GENRE *genre_data;
    MHSI_API_IN_PARAM_SERVICE_FLAGS *service_flags;
    uint32_t genre_lower;
    uint32_t genre_upper;
    MHSI_API_IN_PARAM_START_TIME *start_time_info;
    MHSI_API_IN_PARAM_END_TIME *end_time_info;
    uint32_t loop_index = 0U;
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST *service_ref_info;
    MHSI_API_IN_PARAM_SERVICE_KEY_LIST     *service_key_info;
    bool is_shared_event_requested = false;
    uint8_t no_of_alternatives = 0U;


    /* Conversions from MHSI_API_PARAMETER_OPERATOR type to operator strings.

       (*) Note that MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO requires the NOT
           keyword in the query also. */
    const char* op_str[] =
    {
        NULL,   /* MHSI_API_PARAMETER_OPERATOR_UNDEF                    */
        "",     /* MHSI_API_PARAMETER_OPERATOR_NONE                     */
        "=",    /* MHSI_API_PARAMETER_OPERATOR_EQUAL_TO                 */
        "=",    /* MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO (*)         */
        ">",    /* MHSI_API_PARAMETER_OPERATOR_GREATER_THAN             */
        ">=",   /* MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO */
        "<",    /* MHSI_API_PARAMETER_OPERATOR_LESS_THAN                */
        "<=",   /* MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO    */
        NULL,   /* MHSI_API_PARAMETER_OPERATOR_STARTS_WITH              */
        NULL    /* MHSI_API_PARAMETER_OPERATOR_LASTVALUE                */
    };

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_ConvertParamToClause");
    MHSI_QC_LOG_FN_ENTRY();

    switch(param->param_type)
    {
        case MHSI_API_IN_PARAM_TYPE_I_START_TIME:
        {
            if ((param->operator < MHSI_API_PARAMETER_OPERATOR_EQUAL_TO) ||
                (param->operator > MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO))
            {
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                chars_written = snprintf(
                                    buffer,
                                    buffer_size,
                                    "%s" MHSI_QC_REL_EHANDLE_TO_ENDTIME "%s%u", /* {event end time} operator {START_TIME} */
                                    (param->operator == MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO) ? "NOT " : "",
                                    op_str[param->operator],
                                    param->element.int_value);
                rel_search_session->using_time_params = true;
            }
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_A_START_TIME:
        {
            start_time_info = (MHSI_API_IN_PARAM_START_TIME *)param->element.aggr_data.pdata;
            chars_written = snprintf(
                                buffer,
                                buffer_size,
                                "%s" MHSI_QC_REL_EHANDLE_TO_ENDTIME ">%u", /* event end time > START_TIME */
                                (param->operator == MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO) ? "NOT " : "",
                                start_time_info->start_time);
            rel_search_session->using_time_params = true;
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_I_END_TIME:
        {
            if ((param->operator < MHSI_API_PARAMETER_OPERATOR_EQUAL_TO) ||
                (param->operator > MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO))
            {
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                chars_written = snprintf(
                                    buffer,
                                    buffer_size,
                                    "%s" MHSI_QC_REL_EHANDLE_TO_STARTTIME "%s%u", /* {event start time} operator {END_TIME} */
                                    (param->operator == MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO) ? "NOT " : "",
                                    op_str[param->operator],
                                    param->element.int_value);
                rel_search_session->using_time_params = true;
            }
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_A_END_TIME:
        {
            end_time_info = (MHSI_API_IN_PARAM_END_TIME *)param->element.aggr_data.pdata;
            chars_written = snprintf(
                                buffer,
                                buffer_size,
                                "%s" MHSI_QC_REL_EHANDLE_TO_STARTTIME "<=%u", /* event start time <= END_TIME */
                                (param->operator == MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO) ? "NOT " : "",
                                end_time_info->end_time);
            rel_search_session->using_time_params = true;
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_A_GENRE:
        {
            /* Event.genre_rating mapping:
               unused    = bits 16-31  (0xFFFF0000) - Ignored
               genre     = bits 12-15  (0x0000F000)
               sub_genre = bits 8-11   (0x00000F00)
               rating    = bits 0-7    (0x000000FF) - Ignored */
            genre_data = (MHSI_API_IN_PARAM_GENRE *)param->element.aggr_data.pdata;

            /* Set the lower and upper value limits for the genre BETWEEN
               clause.

               Example
               -------
               Genre     = 0x4
               Sub-genre = 0x1

               Shift genre value into the correct bit position of genre_rating:

                    genre_lower = 0x4000

               Make sure rating has no affect by making the upper limit include
               all ratings:

                    genre_lower = 0x4000
                    genre_upper = 0x40FF

               If a sub-genre is specified, shift the value into the correct
               position of genre_rating to restrict results:

                    genre_lower = 0x4100
                    genre_upper = 0x41FF


               If no sub-genre were specified, then set the sub-genre value
               limits from 0x0 to 0xF to include all sub-genres:

                    genre_lower = 0x4000
                    genre_upper = 0x4FFF
            */

            /* Shift genre value into the correct bit position of genre_rating */
            genre_lower = (uint32_t)((uint32_t)genre_data->genre << 12);

            /* Make sure rating has no affect by making the upper limit include
               all ratings */
            genre_upper = genre_lower | 0x00FFU;

            /* If a sub-genre is specified, shift the value into the correct
               position of genre_rating to restrict results, otherwise set the
               sub-genre value limits from 0x0 to 0xF to include all sub-genres. */
            if (genre_data->sub_genre_status == MHSI_API_SUBGENRE_STATUS_VALID)
            {
                /* Filter on a specific Sub-Genre */
                genre_lower |= (uint32_t)((uint32_t)genre_data->sub_genre << 8);
                genre_upper |= (uint32_t)((uint32_t)genre_data->sub_genre << 8);
            }
            else
            {
                /* Filter for all Sub-Genres */
                genre_upper |= 0x0F00U;
            }

            chars_written = snprintf(
                                buffer,
                                buffer_size,
                                "%s(genre_rating&65280 BETWEEN %u AND %u)",
                                (param->operator == MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO) ? "NOT " : "",
                                genre_lower,
                                genre_upper);
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_A_SERVICE_FLAGS:
        {
            service_flags = (MHSI_API_IN_PARAM_SERVICE_FLAGS *)param->element.aggr_data.pdata;

            /* Ignore operator for this field as the mask is used instead */
            chars_written = snprintf(
                                buffer,
                                buffer_size,
                                "(s_flag&%u)=(%u&%u)",
                                service_flags->mask,
                                service_flags->value,
                                service_flags->mask);
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_A_ALTERNATIVE:
        {
            no_of_alternatives = rel_search_session->alternatives_info.num_of_alternatives;
            is_shared_event_requested = (rel_search_session->alternatives_info.alternative_mask & MHSI_API_ALTERNATIVE_EVENT_TYPES_SHARED)?true:false;

            if (no_of_alternatives > 0)
            {
                if (is_shared_event_requested)
                {
                    chars_written = snprintf(
                                        buffer,
                                        buffer_size,
                                        "%cC.content_ref = '%s' %s",
                                        ((no_of_alternatives > 1)?'(':' '),
                                        rel_search_session->alternatives_info.shared_content_ref,
                                        (no_of_alternatives > 1)?" OR ":"");

                    /*Return value of snprintf:
                      - upon successful: returns the No of bytes written to the string
                      - sprintf do not write more then the limit defined therefore if output is truncated due to this
                        then it'll return number of total bytes which would have been written to the final string
                        if enough space had been available therefore if the return value < buffer_size means string was not
                        truncated
                      - If an output error is encountered a negetive value is returned */

                    if ((chars_written < 0) || (chars_written >= buffer_size))
                    {
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                }

                /* If only one alternative is present that could be for the shared also therefore if alternatives > 1 or
                   NO shared alternative means we should append below condition to query */
                if (((no_of_alternatives > 1) || (false == is_shared_event_requested))&&
                    (MHSI_INT_STATUS_OK == status))
                {
                    temp_chars_written = snprintf((buffer+chars_written),
                                            (buffer_size - chars_written),
                                            "E.c_handle IN (");

                    if ((temp_chars_written > 0) && (temp_chars_written < (buffer_size - chars_written)))
                    {
                        chars_written += temp_chars_written;

                        for(loop_index = 0U;
                            loop_index < no_of_alternatives;
                            ++loop_index)
                        {
                            temp_chars_written = snprintf((buffer+chars_written),
                                                     (buffer_size - chars_written),
                                                     "%d%c",
                                                     rel_search_session->alternatives_info.alternatives[loop_index].c_handle,
                                                     (loop_index == no_of_alternatives -1)?')':',');

                            if ((temp_chars_written > 0) && (temp_chars_written < (buffer_size - chars_written) ))
                            {
                                chars_written += temp_chars_written;
                            }
                            else
                            {
                                MHSI_QC_LOG_ERROR(("Query formation failed for Alternative contents"));
                                status = MHSI_INT_STATUS_NOT_OK;
                                break;
                            }
                        }
                    }
                }

                if (status == MHSI_INT_STATUS_OK)
                {
                    /* Finally, make sure that the same event doesn't appear in the list of its own alternatives
                       combination of e_handle & event_id makes the event unique across segments */
                    temp_chars_written = snprintf((buffer+chars_written),
                                              (buffer_size - chars_written),
                                              "%c AND ((e_handle != %u) OR (event_id != %u))",
                                              ((no_of_alternatives > 1) && (is_shared_event_requested))?')':' ',
                                              rel_search_session->alternatives_info.e_handle,
                                              rel_search_session->alternatives_info.event_id);

                    if ((temp_chars_written < 0) || (temp_chars_written >= (buffer_size - chars_written)))
                    {
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                    else
                    {
                        chars_written += temp_chars_written;
                    }
                }
            }
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST:
        {
            service_ref_info = (MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST *)param->element.aggr_data.pdata;
            if (service_ref_info->num_of_service_refs > 0U)
            {
                for (loop_index = 0U; loop_index < service_ref_info->num_of_service_refs;++loop_index)
                {
                    temp_chars_written = snprintf((buffer+chars_written),
                                         (buffer_size - chars_written),
                                         " ((S.service_id=%u) AND (S.ts_id=%u) AND (S.network_id=%u)) %s",
                                         service_ref_info->service_reference[loop_index].service_id,
                                         service_ref_info->service_reference[loop_index].ts_id,
                                         service_ref_info->service_reference[loop_index].network_id,
                                         (loop_index == service_ref_info->num_of_service_refs -1)?" ":"OR");

                    if ((temp_chars_written > 0) && (temp_chars_written < (buffer_size - chars_written)))
                    {
                        chars_written += temp_chars_written;
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("Query formation failed for service triplet"));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }
                }
            }
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST:
        {
            service_key_info = (MHSI_API_IN_PARAM_SERVICE_KEY_LIST*)param->element.aggr_data.pdata;
            if (service_key_info->num_of_service_keys > 0u)
            {
                for (loop_index = 0u; loop_index < service_key_info->num_of_service_keys; ++loop_index)
                {
                    temp_chars_written = snprintf((buffer+chars_written),
                                         (buffer_size - chars_written),
                                         "(S.key=%u) %s",
                                         service_key_info->service_keys[loop_index],
                                         (loop_index == service_key_info->num_of_service_keys - 1) ? " " : "OR");

                    if ((temp_chars_written > 0) && (temp_chars_written < (buffer_size - chars_written)))
                    {
                        chars_written += temp_chars_written;
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("Query formation failed for service key %u",
                                           service_key_info->service_keys[loop_index]));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }
                }
            }
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF:
        {
            /* Nothing to be done for event ref here. it is currently support only for queries to retrieve
               alternatives.*/
               status = MHSI_INT_STATUS_OK;
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_S_ISO_CURRENCY_CODE:
        case MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE:
        case MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE:
        case MHSI_API_IN_PARAM_TYPE_I_EVENT_ID:
        case MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF:
        case MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE:
        case MHSI_API_IN_PARAM_TYPE_I_CURRENCY_ID:
        case MHSI_API_IN_PARAM_TYPE_I_GROUP_ID:
        case MHSI_API_IN_PARAM_TYPE_I_UNIQUE_PROGRAM_ID:

        default:
        {
            MHSI_QC_LOG_ERROR(("Unsupported or invalid parameter type %d", param->param_type));
            status = MHSI_INT_STATUS_NOT_OK;
        }
        break;
    }

    if ((size_t)chars_written >= buffer_size)
    {
        MHSI_QC_LOG_ERROR(("Buffer too small - query truncated!"));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_AppendParamBagClauses
 ******************************************************************************/
/*!
 *  @brief              Appends clauses to an SQL query based on the input param
 *                      bag entries.
 *
 *  @param[in]          rel_search_session - relative search session data.
 *
 *  @param[out]         buffer - buffer to store query composition.
 *
 *  @param[in]          num_of_params - number of parameters in the
 *                                      @a in_param_bag array.
 *
 *  @param[in]          in_param_bag - array of in criteria values.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AppendParamBagClauses(
                            MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                            char *buffer,
                            uint8_t num_of_params,
                            const MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint8_t param_index;
    const MHSI_API_IN_PARAM_BAG_PARAMETER *curr_param = NULL;
    const MHSI_API_IN_PARAM_BAG_PARAMETER *prev_param = NULL;
    size_t offset;
    uint8_t num_param_appended = 0U;
    bool ignore_parameter = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AppendParamBagClauses");
    MHSI_QC_LOG_FN_ENTRY();

    for (param_index = 0U; param_index < num_of_params; param_index++)
    {
        prev_param = curr_param;
        curr_param = &in_param_bag[param_index];

        ignore_parameter = MHSI_QC_REL_IgnoreParameterForQuery(rel_search_session,curr_param->param_type);

        if (false == ignore_parameter)
        {
            num_param_appended++;

            if (num_param_appended == 1U)
            {
                MHSI_QC_REL_STRNCAT(buffer, "(");
            }
            else
            {
                /* Add logical operator between parameters */
                if ((prev_param != NULL) &&
                    (prev_param->param_type == curr_param->param_type) &&
                    (curr_param->operator != MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO) &&
                    (prev_param->operator != MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO))
                {
                    /* OR matching parameters */
                    MHSI_QC_REL_STRNCAT(buffer, " OR ");
                }
                else
                {
                    /* AND mismatching parameters */
                    MHSI_QC_REL_STRNCAT(buffer, ") AND (");
                }

            }

            offset = strlen(buffer);
            status = MHSI_QC_REL_ConvertParamToClause(
                            rel_search_session,
                            curr_param,
                            ((size_t)MHSI_QC_BIG_QUERY_BUFFER_SIZE - offset),
                            &buffer[offset]);
            if (status != MHSI_INT_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("Converting param %u of type %d failed",
                                   param_index,
                                   curr_param->param_type));
                break;
            }
        }
    }

    if (num_param_appended > 0U)
    {
        MHSI_QC_REL_STRNCAT(buffer, ") ");
    }
    else
    {
        /* No parameters appended to query, no point in further queryting */
        status = MHSI_INT_STATUS_NOT_OK;
        MHSI_QC_LOG_ERROR(("No input parameters can be appended to query string"));
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_AppendPositionClauses
 ******************************************************************************/
/*!
 *  @brief              Appends position clauses to an SQL query.
 *
 *  @param[out]         buffer - buffer to store query composition.
 *
 *  @param[in]          query_type - the type of query being used
 *
 *  @param[in]          order - the sort order of the query.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AppendPositionClauses(
                            char *buffer,
                            MHSI_QC_REL_QUERY_TYPE query_type,
                            MHSI_API_EVENT_SORT_BY order)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AppendPositionClauses");
    MHSI_QC_LOG_FN_ENTRY();

    if (f_mhsi_qc_query_data[query_type].backwards_search == false)
    {
        /**
         * FORWARDS QUERIES
         */

        /* Set the start position clause according to the sort order */
        switch (order)
        {
            case MHSI_API_EVENT_SORT_BY_TIME:
            case MHSI_API_EVENT_SORT_BY_TIME_AND_LCN:
            {
                if (f_mhsi_qc_query_data[query_type].exact_position == false)
                {
                    MHSI_QC_REL_STRNCAT(
                        buffer,
                        "AND "
                        "("
                          "(" MHSI_QC_REL_EHANDLE_TO_ENDTIME ">=:POS_TIME) AND "
                          "(" MHSI_QC_REL_EHANDLE_TO_ENDTIME ">:SEARCH_TIME)"
                        ") ");
                }
                else
                {
                    MHSI_QC_REL_STRNCAT(
                        buffer,
                        "AND "
                        "("
                          "("
                            "("
                              "(" MHSI_QC_REL_EHANDLE_TO_STARTTIME "=:POS_TIME) AND "
                              "(lcn>=:POS_LCN)"
                            ") "
                            "OR "
                            "(" MHSI_QC_REL_EHANDLE_TO_STARTTIME ">:POS_TIME)"
                          ")"
                          " AND "
                          "(" MHSI_QC_REL_EHANDLE_TO_ENDTIME ">:SEARCH_TIME)"
                        ") ");
                }
            }
            break;

            case MHSI_API_EVENT_SORT_BY_AZ_ORDER:
            default:
            {
                MHSI_QC_LOG_ERROR(("Invalid or unsupported sort order %d",
                                   order));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            break;
        }
    }
    else
    {
        /**
         * BACKWARDS QUERIES
         */

        /* Set the start position clause according to the sort order */
        switch (order)
        {
            case MHSI_API_EVENT_SORT_BY_TIME:
            case MHSI_API_EVENT_SORT_BY_TIME_AND_LCN:
            {
                if (f_mhsi_qc_query_data[query_type].exact_position == false)
                {
                    MHSI_QC_REL_STRNCAT(
                        buffer,
                        "AND "
                        "("
                          "(" MHSI_QC_REL_EHANDLE_TO_STARTTIME "<=:POS_TIME) AND "
                          "(" MHSI_QC_REL_EHANDLE_TO_ENDTIME ">:SEARCH_TIME)"
                        ") ");
                }
                else
                {
                    MHSI_QC_REL_STRNCAT(
                        buffer,
                        "AND "
                        "("
                          "("
                            "("
                              "(" MHSI_QC_REL_EHANDLE_TO_STARTTIME "=:POS_TIME) AND "
                              "(lcn<=:POS_LCN)"
                            ") "
                            "OR "
                            "(" MHSI_QC_REL_EHANDLE_TO_STARTTIME "<:POS_TIME)"
                          ")"
                          " AND "
                          "(" MHSI_QC_REL_EHANDLE_TO_ENDTIME ">:SEARCH_TIME)"
                        ") ");
                }
            }
            break;

            case MHSI_API_EVENT_SORT_BY_AZ_ORDER:
            default:
            {
                MHSI_QC_LOG_ERROR(("Invalid or unsupported sort order %d",
                                   order));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            break;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_AppendDvbEventClauses
 ******************************************************************************/
/*!
 *  @brief              Appends clauses to an SQL query to locate an event by
 *                      service reference and event ID.
 *
 *  @param[out]         buffer - buffer to store query composition.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AppendDvbEventClauses(char *buffer)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AppendDvbEventClauses");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_REL_STRNCAT(
        buffer,
        "AND "
        /* Match the event by service ref and event ID */
        "(service_id=:SVC_ID) AND "
        "(ts_id=:TS_ID) AND "
        "(network_id=:NET_ID) AND "
        "(event_id=:EVT_ID) AND "
        /* Discard events that are in the past */
        "(" MHSI_QC_REL_EHANDLE_TO_ENDTIME ">:SEARCH_TIME) ");

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_AppendXsiEventClauses
 ******************************************************************************/
/*!
 *  @brief              Appends clauses to an SQL query to locate an event by
 *                      service key and event ID.
 *
 *  @param[out]         buffer - buffer to store query composition.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AppendXsiEventClauses(char *buffer)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AppendXsiEventClauses");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_REL_STRNCAT(
        buffer,
        "AND "
        /* Match the event by service ref and event ID */
        "(key=:SVC_KEY) AND "
        "(event_id=:EVT_ID) AND "
        /* Discard events that are in the past */
        "(" MHSI_QC_REL_EHANDLE_TO_ENDTIME ">:SEARCH_TIME) ");

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_AppendTvaEventClauses
 ******************************************************************************/
/*!
 *  @brief              Appends clauses to an SQL query to locate an event by
 *                      EVENT REF and CONTENT REF.
 *
 *  @param[out]         buffer - buffer to store query composition.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AppendTvaEventClauses(char *buffer)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AppendTvaEventClauses");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_REL_STRNCAT(
        buffer,
        "AND "
        /* Join the Event table and Content table around c_handle */
        /* Match the event by EVENT REF and CONTENT REF */
        "(event_ref=:EREF) AND "
        "(content_ref=:CREF) AND "
        /* Discard events that are in the past */
        "(" MHSI_QC_REL_EHANDLE_TO_ENDTIME ">:SEARCH_TIME) ");

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_AppendSortOrder
 ******************************************************************************/
/*!
 *  @brief              Appends the sort order to the SQL query.
 *
 *  @param[out]         buffer - buffer to store query composition.
 *
 *  @param[in]          query_type - the type of query being used
 *
 *  @param[in]          order - the sort order of the query.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AppendSortOrder(
                            char *buffer,
                            MHSI_QC_REL_QUERY_TYPE query_type,
                            MHSI_API_EVENT_SORT_BY order)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AppendSortOrder");
    MHSI_QC_LOG_FN_ENTRY();

    /* Set the sort order */
    if (f_mhsi_qc_query_data[query_type].backwards_search == false)
    {
        switch (order)
        {
            case MHSI_API_EVENT_SORT_BY_TIME:
            case MHSI_API_EVENT_SORT_BY_TIME_AND_LCN:
            {
                MHSI_QC_REL_STRNCAT(
                    buffer,
                    "ORDER BY "
                    MHSI_QC_REL_EHANDLE_TO_STARTTIME ",lcn ");
            }
            break;

            case MHSI_API_EVENT_SORT_BY_AZ_ORDER:
            default:
            {
                MHSI_QC_LOG_ERROR(("Invalid or unsupported sort order %d",
                                   order));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            break;
        }
    }
    else
    {
        switch (order)
        {
            case MHSI_API_EVENT_SORT_BY_TIME:
            case MHSI_API_EVENT_SORT_BY_TIME_AND_LCN:
            {
                MHSI_QC_REL_STRNCAT(
                    buffer,
                    "ORDER BY "
                    MHSI_QC_REL_EHANDLE_TO_STARTTIME " DESC,lcn DESC ");
            }
            break;

            case MHSI_API_EVENT_SORT_BY_AZ_ORDER:
            default:
            {
                MHSI_QC_LOG_ERROR(("Invalid or unsupported sort order %d",
                                   order));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            break;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_ComposeRelativeSearchQuery
 ******************************************************************************/
/*!
 *  @brief              Composes and the forward SQL queries for relative
 *                      searches.
 *
 * Composes relative search SQL query. The structure of the query is affected by
 * the parameter @a query_type.
 * Note that an "exact" query is one where the the exact position in the search
 * results is known (using start time and LCN of an existing event). This will
 * be the case following a move operation. An inexact query is used:
 *   a) before any move operation has been performed;
 *   b) when the search position has been moved to the start or end of the
 *      results;
 *   c) when the search position has been moved to a particular start time.
 *
 *  @param[in]          rel_search_session - relative search session data.
 *
 *  @param[in]          query_type - the type of query being created.
 *
 *  @param[out]         buffer - the returned query (must be at least
 *                               MHSI_QC_BIG_QUERY_BUFFER_SIZE).
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_ComposeRelativeSearchQuery(
                            MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                            MHSI_QC_REL_QUERY_TYPE query_type,
                            char *buffer)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    const MHSI_API_SEARCH_RELATIVE *search_relative =
                        rel_search_session->criteria->search_element.relative;
    bool svc_table_added = false;
    bool content_table_added = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_ComposeRelativeSearchQuery");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        MHSI_QC_REL_STRNCAT(
            buffer,
            "SELECT "
              "e_handle,duration,lcn "
            "FROM "
              "Event AS E,"
              "ServiceList AS SL");

        /* Some queries need to be joined with other tables */
        if (MHSI_QC_REL_SEARCH_IS_SERVICE_DB_NEEDED(rel_search_session, query_type))
        {
            MHSI_QC_REL_STRNCAT(
                buffer,
                ",Service AS S");
            svc_table_added = true;
        }

        /* if the search is for alternative then we need content table */
        if (MHSI_QC_REL_SEARCH_IS_CONTENT_TABLE_NEEDED(rel_search_session, query_type))
        {
            MHSI_QC_REL_STRNCAT(
                buffer,
                ",Content AS C");
            content_table_added = true;
        }

        MHSI_QC_REL_STRNCAT(
            buffer,
            " WHERE "
            /* Join Event and ServiceList tables around s_handle */
            "(" MHSI_QC_REL_EHANDLE_TO_SHANDLE "=SL.s_handle) AND ");

        /* join service and event table on s_handle */
        if (svc_table_added == true)
        {
            MHSI_QC_REL_STRNCAT(
            buffer,
            "(" MHSI_QC_REL_EHANDLE_TO_SHANDLE "=S.s_handle) AND ");
        }

        if (true == content_table_added)
        {
            /* Join event and content table on c_handle */
            MHSI_QC_REL_STRNCAT(
            buffer,
            "(E.c_handle=C.c_handle) AND ");
        }
        /* Append clauses based on input param bag */
        status = MHSI_QC_REL_AppendParamBagClauses(
                        rel_search_session,
                        &buffer[0],
                        search_relative->num_of_params,
                        search_relative->in_param_bag);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AppendParamBagClauses failed"));
            break;
        }

        switch (query_type)
        {
            case MHSI_QC_REL_QUERY_TYPE_INEXACT_FWD:
            case MHSI_QC_REL_QUERY_TYPE_EXACT_FWD:
            case MHSI_QC_REL_QUERY_TYPE_INEXACT_BWD:
            case MHSI_QC_REL_QUERY_TYPE_EXACT_BWD:
            {
                status = MHSI_QC_REL_AppendPositionClauses(
                                                    buffer,
                                                    query_type,
                                                    search_relative->order);
                if (status != MHSI_INT_STATUS_OK)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AppendPositionClauses failed"));
                }
                else
                {
                    status = MHSI_QC_REL_AppendSortOrder(
                                                    buffer,
                                                    query_type,
                                                    search_relative->order);
                    if (status != MHSI_INT_STATUS_OK)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AppendSortOrder failed"));
                    }
                }
            }
            break;

            case MHSI_QC_REL_QUERY_TYPE_MOVE_DVB:
            {
                status = MHSI_QC_REL_AppendDvbEventClauses(buffer);
                if (status != MHSI_INT_STATUS_OK)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AppendDvbEventClauses failed"));
                }
            }
            break;

            case MHSI_QC_REL_QUERY_TYPE_MOVE_XSI:
            {
                status = MHSI_QC_REL_AppendXsiEventClauses(buffer);
                if (status != MHSI_INT_STATUS_OK)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AppendXsiEventClauses failed"));
                }
            }
            break;

            case MHSI_QC_REL_QUERY_TYPE_MOVE_TVA:
            {
                status = MHSI_QC_REL_AppendTvaEventClauses(buffer);
                if (status != MHSI_INT_STATUS_OK)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AppendTvaEventClauses failed"));
                }
            }
            break;

            default:
            {
                MHSI_QC_LOG_ERROR(("Invalid query type %d", query_type));
            }
            break;
        }

        /* Append limit and offset */
        MHSI_QC_REL_STRNCAT(
            buffer,
            "LIMIT :LM OFFSET :OS;");

        status = MHSI_INT_STATUS_OK;
    }while (false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_SetupQuery
 ******************************************************************************/
/*!
 *  @brief              Composes and prepares the query associated with query type.
 *
 *  @param[in]          rel_search_session - the relative search session.
 *
 *  @param[in]          query_type - the type of query to setup.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_SetupQuery(
                            MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                            MHSI_QC_REL_QUERY_TYPE query_type)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS db_status;
    char *query_string = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_SetupQuery");
    MHSI_QC_LOG_FN_ENTRY();

    if(MHSI_QC_REL_QUERY_TYPE_LASTVALUE > query_type)
    {
        do
        {
            /* Allocate memory for the query string */
            query_string = MHSI_QC_MALLOC(MHSI_QC_BIG_QUERY_BUFFER_SIZE);
            if (query_string == NULL)
            {
                MHSI_QC_LOG_ERROR(("Failed to allocate memory for relative search query %d", query_type));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            *query_string = '\0';

            /* Compose the query string */
            status = MHSI_QC_REL_ComposeRelativeSearchQuery(
                                    rel_search_session,
                                    query_type,
                                    query_string);
            if (status != MHSI_INT_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ComposeForwardRelativeSearchQuery Failed"));
                break;
            }

    #ifdef MHSI_QC_DEBUG_REL_SEARCH
            /* Use printf() as the string is too long to fit in the diag msg buffer */
            printf("Query[%d]: \"%s\"\n", query_type, query_string);
    #endif
            MHSI_QC_LOG_INFO1(("Query[%d]: \"%s\"", query_type, query_string));

            db_status = DBENGINE_API_Prepare(
                            rel_search_session->evt_slot->db_handle,
                            query_string,
                            -1,
                            &rel_search_session->prep_query[query_type],
                            NULL);
            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("DBENGINE_API_Prepare [%d] failed: 0x%08X, %s, \"%s\"",
                                    query_type,
                                    db_status,
                                    MHSI_QC_DBErrorMsg(rel_search_session->evt_slot->db_handle),
                                    query_string));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            status = MHSI_INT_STATUS_OK;
        } while(false);

        if (query_string != NULL)
        {
            MHSI_QC_FREE(query_string);
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_GetAndBindQuery
 ******************************************************************************/
/*!
 *  @brief              Identifies which query is to be used and binds values to
 *                      it.
 *
 * This function return a prepared query, based on the query type supplied. If
 * the query has not been prepared yet, then it will compose and prepare it.
 *
 *  @param[in]          rel_search_session - the relative search session.
 *
 *  @param[in]          query_type - the type of query being used.
 *
 *  @param[in]          limit - the number of results required.
 *
 *  @param[in]          offset - the offset to the required results.
 *
 *  @param[out]         query - the returned prepared query to use.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_GetAndBindQuery(
                            MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                            MHSI_QC_REL_QUERY_TYPE query_type,
                            uint32_t limit,
                            uint32_t offset,
                            DBENGINE_API_Stmt **query)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_BIND binds[MHSI_QC_REL_MAX_BINDS];
    int32_t char_index;
    int bind_index = 0;
    int32_t num_chars;
    bool bound_seg_start_time = false;
    bool skip_bind;
    char *bind_str;

    /**
     * These strings identify what needs binding, and in what order
     * according to the following key:
     *
     *      . - Skip this entry (may be overwritten)
     *      S - :SEG_START_TIME
     *      P - :POS_TIME
     *      N - :POS_LCN
     *      T - :SEARCH_TIME
     *      X - :SVC_ID
     *      Y - :TS_ID
     *      Z - :NET_ID
     *      E - :EVT_ID
     *      I - :EREF
     *      C - :CREF
     *
     *      L - :LM (Limit)
     *      O - :OS (Offset)
     */
    char select_bind_str[MHSI_QC_REL_QUERY_TYPE_LASTVALUE][MHSI_QC_REL_MAX_BINDS + 1U] =
    {
        {'.','S','P','T','L','O','\0','\0','\0','\0','\0','\0','\0'} , /* [".SPTLO"]    MHSI_QC_REL_QUERY_TYPE_INEXACT_FWD */
        {'.','S','P','N','T','L','O', '\0','\0','\0','\0','\0','\0'} , /* [".SPNTLO"]   MHSI_QC_REL_QUERY_TYPE_EXACT_FWD   */
        {'.','S','P','T','L','O','\0','\0','\0','\0','\0','\0','\0'} , /* [".SPTLO"]    MHSI_QC_REL_QUERY_TYPE_INEXACT_BWD */
        {'.','S','P','N','T','L','O', '\0','\0','\0','\0','\0','\0'} , /* [".SPNTLO"]   MHSI_QC_REL_QUERY_TYPE_EXACT_BWD   */
        {'.','X','Y','Z','E','S','T', 'L', 'O', '\0','\0','\0','\0'} , /* [".XYZESTLO"] MHSI_QC_REL_QUERY_TYPE_MOVE_DVB    */
        {'.','I','C','S','T','L','O', '\0','\0','\0','\0','\0','\0'} , /* [".ICSTLO"]   MHSI_QC_REL_QUERY_TYPE_MOVE_TVA    */
        {'.','K','F','S','T','L','O', '\0','\0','\0','\0','\0','\0'}   /* [".KFSTLO"]   MHSI_QC_REL_QUERY_TYPE_MOVE_XSI    */
    };

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_GetAndBindQuery");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if (rel_search_session->prep_query[query_type] == NULL)
        {
            /* Query needs to be composed and prepared */
            status = MHSI_QC_REL_SetupQuery(rel_search_session,
                                            query_type);
            if (status != MHSI_INT_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_SetupQuery Failed"));
                break;
            }
        }

        *query    = rel_search_session->prep_query[query_type];
        bind_str  = &select_bind_str[query_type][0];
        num_chars = (int32_t)strlen(bind_str);

        if (rel_search_session->using_time_params == true)
        {
            bind_str[0] = 'S';
        }

        for (char_index = 0; char_index < num_chars; char_index++)
        {
            skip_bind = false;
            binds[bind_index].type = MHSI_QC_BIND_TYPE_INTEGER;

            switch (bind_str[char_index])
            {
                case '.':
                    /* Skip */
                    skip_bind = true;
                    break;

                case 'S':   /* :SEG_START_TIME */
                    if (bound_seg_start_time == false)
                    {
                        binds[bind_index].value.integer =
                            rel_search_session->evt_slot->db_mgmt.start_date_time;
                        bound_seg_start_time = true;
                    }
                    else
                    {
                        skip_bind = true;
                    }
                    break;

                case 'P':   /* :POS_TIME */
                    binds[bind_index].value.integer =
                        rel_search_session->last_result_pos.time_lcn.date_time;
                    break;

                case 'N':   /* :POS_LCN */
                    binds[bind_index].value.integer =
                        rel_search_session->last_result_pos.time_lcn.lcn;
                    break;

                case 'T':   /* :SEARCH_TIME */
                    binds[bind_index].value.integer =
                        rel_search_session->search_time;
                    break;

                case 'K':   /* :SVC_KEY */
                    binds[bind_index].value.integer =
                        rel_search_session->move->property.xsi_event.svc_key;
                    break;

                case 'X':   /* :SVC_ID */
                    binds[bind_index].value.integer =
                        rel_search_session->move->property.dvb_event.serv_ref.service_id;
                    break;

                case 'Y':   /* :TS_ID */
                    binds[bind_index].value.integer =
                        rel_search_session->move->property.dvb_event.serv_ref.ts_id;
                    break;

                case 'Z':   /* :NET_ID */
                    binds[bind_index].value.integer =
                        rel_search_session->move->property.dvb_event.serv_ref.network_id;
                    break;

                case 'E':   /* :EVT_ID (when using DVB event locator) */
                    binds[bind_index].value.integer =
                        rel_search_session->move->property.dvb_event.event_id;
                    break;

                case 'F':   /* :EVT_ID (when using XSI event locator)*/
                    binds[bind_index].value.integer =
                        rel_search_session->move->property.xsi_event.event_id;
                    break;

                case 'I':   /* :EREF */
                    binds[bind_index].type = MHSI_QC_BIND_TYPE_STRING;
                    binds[bind_index].value.string =
                        (const char *)&rel_search_session->move->property.tva_event.event[0];
                    binds[bind_index].length = (uint32_t)strlen(binds[bind_index].value.string);
                    break;

                case 'C':   /* :CREF*/
                    binds[bind_index].type = MHSI_QC_BIND_TYPE_STRING;
                    binds[bind_index].value.string =
                        (const char *)&rel_search_session->move->property.tva_event.content[0];
                    binds[bind_index].length = (uint32_t)strlen(binds[bind_index].value.string);
                    break;

                case 'L':   /* :LM */
                    binds[bind_index].value.integer = limit;
                    break;

                case 'O':   /* :OS */
                    binds[bind_index].value.integer = offset;
                    break;

                default:
                    MHSI_QC_LOG_ERROR(("Invalid bind code '%c'", bind_str[char_index]));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
            }

            if (skip_bind == false)
            {
                bind_index++;
            }
        }

        if (status == MHSI_INT_STATUS_NOT_OK)
        {
            break;
        }

        status = MHSI_QC_BindValues(
                            rel_search_session->evt_slot->db_handle,
                            *query,
                            bind_index,
                            &binds[0]);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
            break;
        }
    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_FinalizeRelativeQueries
 ******************************************************************************/
/*!
 *  @brief              Finalizes the relative search queries. Only non-NULL
 *                      prepared query pointers will be finalized.
 *
 *  @param[in,out]      rel_search_session  - relative search data containing
 *                                            the prepared statements.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_FinalizeRelativeQueries(
                            MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session)
/******************************************************************************/
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_REL_QUERY_TYPE query_type;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_FinalizeRelativeQueries");
    MHSI_QC_LOG_FN_ENTRY();

    for (query_type = MHSI_QC_REL_QUERY_TYPE_INEXACT_FWD;
         query_type < MHSI_QC_REL_QUERY_TYPE_LASTVALUE;
         query_type++)
    {
        if (rel_search_session->prep_query[query_type] != NULL)
        {
            db_status = DBENGINE_API_Finalize(rel_search_session->prep_query[query_type]);
            if (db_status != DBENGINE_API_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("DBENGINE_API_Finalize [%d] failed.", query_type));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
        rel_search_session->prep_query[query_type] = NULL;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_AttachIntermediateServicesDB
 ******************************************************************************/
/*!
 * @brief       Attaches the intermediate services database to the supplied
 *              database.
 *
 * The service DB must have been locked prior to calling this function.
 *
 * @param[in]   db_handle - DB handle to which the DB must be attached.
 *
 *
 *  @return     Returns the status of the request as MHSI_INT_STATUS.
 *              Possible values are
 *              MHSI_INT_STATUS_OK - Request executed successfully.
 *              MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AttachIntermediateServicesDB(
                                            DBENGINE_API_DbContext* db_handle)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS sys_status;
    const char *svcs_db_name;
    char f_mhsi_qc_string_buffer[MHSI_QC_SMALL_QUERY_BUFFER_SIZE];

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AttachIntermediateServicesDB");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_QC_SVCFLTR_FetchServiceDBName(&svcs_db_name);
    if(MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_SVCFLTR_FetchServiceDBName failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        (void)snprintf(f_mhsi_qc_string_buffer,
                       MHSI_QC_SMALL_QUERY_BUFFER_SIZE,
                       "ATTACH \"/%s\" AS IntSvcs;",
                       svcs_db_name);

        sys_status = DBENGINE_API_Exec(db_handle,
                                       f_mhsi_qc_string_buffer,
                                       NULL,
                                       NULL,
                                       NULL);
        if(DBENGINE_API_STATUS_OK != sys_status)
        {
            MHSI_QC_LOG_ERROR(("Attaching intermediate service DB failed."
                               " status: 0x%08X\n err_msg: %s", sys_status,
                               MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_DetachIntermediateServicesDB
 ******************************************************************************/
/*!
 * @brief       Detaches the intermediate services database from the supplied database.
 *
 * @param[in]   db_handle - DB handle from which the DB must be detached.
 *
 *  @return     Returns the status of the request as MHSI_INT_STATUS.
 *              Possible values are
 *              MHSI_INT_STATUS_OK - Request executed successfully.
 *              MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_DetachIntermediateServicesDB(
                                        DBENGINE_API_DbContext* db_handle)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS sys_status;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_DetachIntermediateServicesDB");
    MHSI_QC_LOG_FN_ENTRY();

    sys_status = DBENGINE_API_Exec(db_handle,
                                   "DETACH IntSvcs;",
                                   NULL,
                                   NULL,
                                   NULL);
    if (sys_status != DBENGINE_API_STATUS_OK)
    {
        MHSI_QC_LOG_ERROR(("Detaching intermediate service DB failed."
                           " status: 0x%08X\n err_msg: %s", sys_status,
                           MHSI_QC_DBErrorMsg(db_handle)));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_AttachServiceDB
 ******************************************************************************/
/*!
 * @brief       Attaches the Service database to the supplied database.
 *
 * The service DB must have been locked prior to calling this function.
 *
 * @param[in]   db_handle - DB handle to which the DB must be attached.
 *
 *
 *  @return     Returns the status of the request as MHSI_INT_STATUS.
 *              Possible values are
 *              MHSI_INT_STATUS_OK - Request executed successfully.
 *              MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AttachServiceDB(
                                    DBENGINE_API_DbContext* db_handle,
                                    MHSI_QC_DB_SLOT **svc_slot)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS sys_status;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* db_slot;

    /* This is static to prevent a large stack allocation.  */
    static char f_mhsi_qc_string_buffer[MHSI_QC_SMALL_QUERY_BUFFER_SIZE];

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AttachServiceDB");
    MHSI_QC_LOG_FN_ENTRY();

    db_slot = NULL;

    do
    {
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
        slot_crit.db_crit.file_index = 1U;

        if(MHSI_INT_STATUS_OK != (status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_SERVICE,
                                 &db_slot,
                                 &slot_crit,
                                 (MHSI_CC_FILE_INFO*)NULL)))
        {
            if(MHSI_INT_STATUS_FILE_FAILED != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."
                                   "index: %u",
                                   slot_crit.db_crit.file_index));
            }
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            break;
        }

        *svc_slot = db_slot;

        (void)snprintf(f_mhsi_qc_string_buffer,
                       MHSI_QC_SMALL_QUERY_BUFFER_SIZE,
                       "ATTACH \"/%s\" AS Svc;",
                       db_slot->db_mgmt.file_name);

        sys_status = DBENGINE_API_Exec(db_handle,
                                       f_mhsi_qc_string_buffer,
                                       NULL,
                                       NULL,
                                       NULL);
        if(DBENGINE_API_STATUS_OK != sys_status)
        {
            MHSI_QC_LOG_ERROR(("Attaching Service DB failed."
                               " status: 0x%08X\n err_msg: %s", sys_status,
                               MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    } while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_DetachServiceDB
 ******************************************************************************/
/*!
 * @brief       Detaches the Service database from the supplied database.
 *
 * @param[in]   db_handle - DB handle from which the DB must be detached.
 *
 *
 *  @return     Returns the status of the request as MHSI_INT_STATUS.
 *              Possible values are
 *              MHSI_INT_STATUS_OK - Request executed successfully.
 *              MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_DetachServiceDB(
                                    DBENGINE_API_DbContext* db_handle,
                                    MHSI_QC_DB_SLOT* svc_slot)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS sys_status;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_DetachServiceDB");
    MHSI_QC_LOG_FN_ENTRY();

    sys_status = DBENGINE_API_Exec(db_handle,
                                   "DETACH Svc;",
                                   NULL,
                                   NULL,
                                   NULL);
    if (sys_status != DBENGINE_API_STATUS_OK)
    {
        MHSI_QC_LOG_ERROR(("Detaching Service DB failed."
                           " status: 0x%08X\n err_msg: %s", sys_status,
                           MHSI_QC_DBErrorMsg(db_handle)));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_SERVICE,
                                                 svc_slot))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_OpenEventsDB
 ******************************************************************************/
/*!
 *  @brief          Opens an Events DB and attaches the Intermediate Services DB.
 *
 *  @param[in,out]  rel_search_session  - relative search session data.
 *                                        evt_slot is populated.
 *
 *  @param[in]      pos_time            - the date/time of events held by the
 *                                        database.
 *
 *  @param[in]      query_type          - the type of query being executed.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - Events DB not found.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_OpenEventsDB(
                            MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                            uint32_t pos_time,
                            MHSI_QC_REL_QUERY_TYPE query_type)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SLOT_CRITERION slot_criteria;
    MHSI_QC_DB_SLOT *evt_slot = NULL;
    bool db_open = false;
    bool event_db_locked = false;
    bool service_db_locked = false;
    bool in_svcs_db_attached = false;
    bool svc_db_attached = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_OpenEventsDB");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        slot_criteria.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
        slot_criteria.db_crit.date_time = pos_time;
        slot_criteria.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

        /**
         * Get a slot and store it in the session data.
         */
        status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                 &rel_search_session->evt_slot,
                                 &slot_criteria,
                                 (MHSI_CC_FILE_INFO*)NULL);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."));
            break;
        }
        db_open = true;

        evt_slot = rel_search_session->evt_slot;

        /* Lock the service database to prevent any updation */
        status = MHSI_QC_LockServiceDB();
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockServiceDB failed, status:%d",
                                status));
            break;
        }
        service_db_locked = true;

        status = MHSI_QC_LockDBMutex(&(evt_slot->db_mutex));
        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }
        event_db_locked = true;

        /**
         * Attach the services database.
         */
        status = MHSI_QC_REL_AttachIntermediateServicesDB(evt_slot->db_handle);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AttachIntermediateServicesDB failed."));
            break;
        }
        in_svcs_db_attached = true;

        /* if query type is MOVE_DBV or filter type is service triplet, attach service db. */
        if (MHSI_QC_REL_SEARCH_IS_SERVICE_DB_NEEDED(rel_search_session, query_type))
        {
            status = MHSI_QC_REL_AttachServiceDB(rel_search_session->evt_slot->db_handle,
                                                 &rel_search_session->svc_slot);
            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AttachServiceDB failed - status = %d", status));
                break;
            }
            svc_db_attached = true;
        }

    }while(false);

    /* Clean up on an error */
    if (status != MHSI_INT_STATUS_OK)
    {
        if (svc_db_attached == true)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_REL_DetachServiceDB(
                                                    evt_slot->db_handle,
                                                    rel_search_session->svc_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_DetachServiceDB failed."));
            }
        }

        if (in_svcs_db_attached == true)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_REL_DetachIntermediateServicesDB(
                                                    evt_slot->db_handle))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_DetachIntermediateServicesDB failed."));
            }
        }

        if (event_db_locked == true)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(evt_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
            }
        }

        if (service_db_locked == true)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockServiceDB())
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockServiceDB failed."));
            }
        }

        if (db_open == true)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT,
                                                     evt_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB failed."));
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_CloseEventsDB
 ******************************************************************************/
/*!
 *  @brief          Detaches the Intermediate Services DB and closes the Events DB.
 *
 *  @param[in,out]  rel_search_session  - relative search session data.
 *                                        evt_slot contains the DB to be
 *                                        closed.
 *
 *  @param[in]      query_type          - the type of query being executed.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_CloseEventsDB(
                            MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                            MHSI_QC_REL_QUERY_TYPE query_type)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT *evt_slot = rel_search_session->evt_slot;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_CloseEventsDB");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if (MHSI_INT_STATUS_OK != MHSI_QC_REL_FinalizeRelativeQueries(
                                                        rel_search_session))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_FinalizeRelativeQueries failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }

        if (MHSI_QC_REL_SEARCH_IS_SERVICE_DB_NEEDED(rel_search_session, query_type))
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_REL_DetachServiceDB(
                                                    evt_slot->db_handle,
                                                    rel_search_session->svc_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_DetachServiceDB failed."));
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_REL_DetachIntermediateServicesDB(
                                                    evt_slot->db_handle))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_DetachIntermediateServicesDB failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(&(evt_slot->db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockServiceDB())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockServiceDB failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT,
                                                 evt_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_OpenNextSegment
 ******************************************************************************/
/*!
 *  @brief          Closed the current segment DB and opens the next.
 *
 *  @param[in,out]  rel_search_session  - the search session.
 *                                        The current evt_slot is closed and a
 *                                        new one opened for the next segment.
 *
 *  @param[in]      backwards_search    - true if moving to previous segment.
 *
 *  @param[in]      query_type          - the type of query being executed.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - Next segment not found.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_OpenNextSegment(
                            MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                            bool backwards_search,
                            MHSI_QC_REL_QUERY_TYPE query_type)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT *evt_slot = rel_search_session->evt_slot;
    MHSI_QC_REL_SEG_DATA seg_data;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_OpenNextSegment");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * Close the current events database.
         */
        status = MHSI_QC_REL_CloseEventsDB(rel_search_session,
                                       query_type);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_CloseEventsDB failed."));
            break;
        }

        /* Work out which database to open next */
        status = MHSI_QC_REL_GetSegData(evt_slot->db_mgmt.start_date_time,
                                        backwards_search,
                                        true,
                                        &seg_data);
        if (status != MHSI_INT_STATUS_OK)
        {
            if (status != MHSI_INT_STATUS_INFO_NOT_FOUND)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_GetSegData failed"));
            }
            break;
        }

        /**
         * Open next events database.
         */
        status = MHSI_QC_REL_OpenEventsDB(rel_search_session,
                                          seg_data.start_time,
                                          query_type);
        if ((MHSI_INT_STATUS_OK != status) &&
            (MHSI_INT_STATUS_INFO_NOT_FOUND != status))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_OpenEventsDB failed."));
            break;
        }
    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_CountMoveResults
 ******************************************************************************/
/*!
 *  @brief          Count the number of results between the current position and
 *                  the end of the segment.
 *
 *  @param[in,out]  search_session  - the search session.
 *
 *  @param[in]      query_type - The type of query being used.
 *
 *  @param[out]     move_count - The returned count value.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - Next segment not found.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_CountMoveResults(
                            MHSI_QC_SEARCH_SESSION_MGMT *search_session,
                            MHSI_QC_REL_QUERY_TYPE query_type,
                            uint32_t *move_count)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;
    DBENGINE_API_Stmt *query;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_CountMoveResults");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /* Run appropriate count query */
        status = MHSI_QC_REL_GetAndBindQuery(rel_search_session,
                                             query_type,
                                             0x7FFFFFFFU,
                                             0U,
                                             &query);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_GetAndBindQuery failed."));
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(
                        query,
                        (void*)search_session,
                        (void*)NULL,
                        MHSI_QC_REL_RelativeSearchNoPopulateCallback);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed - %s",
                MHSI_QC_DBErrorMsg(rel_search_session->evt_slot->db_handle)));
            break;
        }

        *move_count = rel_search_session->query_results_count;
        MHSI_QC_LOG_INFO1(("Counted %u results from current position", *move_count));
    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_MoveToNextSegment
 ******************************************************************************/
/*!
 *  @brief          A move operation requires the next segment to be opened.
 *
 *  When moving, the search query attempt to get a result at a patricular
 *  offset. If no results are found, then searching must proceed in the next
 *  segment. However, the offset used may be different, as some results may have
 *  been skipped from the current segment.
 *  This function:
 *  - counts how many results have been skipped from the current position
 *    to the end of the segment;
 *  - Closes the curent segment and opens the next;
 *  - Returns the updated offset to be used in query for the new segment.
 *
 *  @param[in,out]  search_session  - the search session.
 *
 *  @param[in,out]  query_type      - the query type being used.
 *
 *  @param[in,out]  offset          - the offset used with the search.
 *
 *  @param[in,out]  db_open         - true if an Event DB is open.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_INT_STATUS_INFO_NOT_FOUND - Next segment not found.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_MoveToNextSegment(
                            MHSI_QC_SEARCH_SESSION_MGMT *search_session,
                            MHSI_QC_REL_QUERY_TYPE *query_type,
                            int32_t *offset,
                            bool *db_open)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;
    uint32_t move_count;
    bool backwards_search = f_mhsi_qc_query_data[*query_type].backwards_search;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_MoveToNextSegment");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /*
         * If this is a Move (offset != 0) then count the number of
         * results to the segment boundary from the current position.
         * This count must be subtracted from the current offset to get
         * the correct offset into the next segment.
         */
        if (*offset != 0)
        {
            status = MHSI_QC_REL_GetSegData(
                        rel_search_session->evt_slot->db_mgmt.start_date_time,
                        backwards_search,
                        true,
                        NULL);
            if (status != MHSI_INT_STATUS_OK)
            {
                if (status != MHSI_INT_STATUS_INFO_NOT_FOUND)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_GetSegData failed"));
                }

                if (MHSI_QC_REL_CloseEventsDB(rel_search_session,
                                              *query_type) != MHSI_INT_STATUS_OK)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_CloseEventsDB failed"));
                }

                *db_open = false;
                break;
            }

            /* Need to perform count to reassess offset value */
            status = MHSI_QC_REL_CountMoveResults(search_session,
                                                  *query_type,
                                                  &move_count);
            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_CountMoveResults failed! err msg:%s",
                    MHSI_QC_DBErrorMsg(rel_search_session->evt_slot->db_handle)));
                break;
            }

            *offset -= (int32_t)move_count;
        }

        /*
         * Move to the next segment.
         */
        status = MHSI_QC_REL_OpenNextSegment(rel_search_session,
                                             backwards_search,
                                             *query_type);
        if (status != MHSI_INT_STATUS_OK)
        {
            if (status != MHSI_INT_STATUS_INFO_NOT_FOUND)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_OpenNextSegment failed."));
            }

            *db_open = false;
            break;
        }

        /*
         * If we have some results already, then the last result
         * position is Exact.
         * If the current query has an exact/inexact version then convert it to
         * an exact type.
         * Also increment the LCN by one to prevent duplicate events on the
         * segment boundary.
         */
        if (rel_search_session->query_results_count > 0U)
        {
            if ((f_mhsi_qc_query_data[*query_type].use_exact == true) &&
                (rel_search_session->exact_position == false))
            {
                *query_type = MHSI_QC_REL_GetRelativeQueryType(
                                                            true,
                                                            backwards_search);
            }

            if (backwards_search == false)
            {
                rel_search_session->last_result_pos.time_lcn.lcn++;
            }
            else
            {
                if (rel_search_session->last_result_pos.time_lcn.lcn == 0U)
                {
                    rel_search_session->last_result_pos.time_lcn.date_time--;
                    rel_search_session->last_result_pos.time_lcn.lcn = 0x7FFFFFFFU;
                }
                else
                {
                    rel_search_session->last_result_pos.time_lcn.lcn--;
                }
            }
        }
    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 * Function Name : MHSI_QC_REL_ExecuteSearchQuery
 *****************************************************************************/
/*!
 * @brief               Executes a query based on a search type and search
 *                      criteria.
 *
 * @param[in,out]       search_session - search session data.
 *
 * @param[in]           get_criteria   - The criteria used to get the results.
 *
 * @param[in]           query_type     - Identifies the type of query to be used.
 *
 * @param[in]           offset         - offset from current position to start
 *                                       the search from (used for moving).
 *
 * @param[in]           is_move        - true if the query being executed is a
 *                                       move, rather than a get, request.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_INT_STATUS_OK - Position in the list moved ok.
 *                          MHSI_INT_STATUS_INFO_NOT_FOUND - Position is beyond
 *                              the end of the relative search results.
 *                          MHSI_INT_STATUS_NOT_OK - Error occurred.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_ExecuteSearchQuery(
                            MHSI_QC_SEARCH_SESSION_MGMT *search_session,
                            const MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria,
                            MHSI_QC_REL_QUERY_TYPE query_type,
                            int32_t offset,
                            bool is_move)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;
    DBENGINE_API_Stmt *query = NULL;
    MHSI_QC_REL_SEG_DATA seg_data;
    MHSI_QC_DB_PrepStmtCallBack callback_fn = NULL;
    uint32_t num_requested;
    bool db_open = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_ExecuteSearchQuery");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        offset = MHSI_QC_REL_ABS(offset);

        MHSI_QC_LOG_INFO1(("offset %d, backwards_search %u, no_of_elements %u, is_move %u",
            offset,
            f_mhsi_qc_query_data[query_type].backwards_search,
            get_criteria->criteria_element.by_relative.no_of_elements,
            is_move));

        /*
         * If a move is being performed, then there is no need to populate the
         * search results.
         * MHSI_QC_REL_RelativeSearchCallback() is used for GetResults operations.
         * MHSI_QC_REL_RelativeSearchNoPopulateCallback() is used for Move operations.
         */
        callback_fn = (is_move == false) ?
                                MHSI_QC_REL_RelativeSearchCallback :
                                MHSI_QC_REL_RelativeSearchNoPopulateCallback;

        status = MHSI_QC_REL_GetSegData(
                            rel_search_session->position.time_lcn.date_time,
                            f_mhsi_qc_query_data[query_type].backwards_search,
                            false,
                            &seg_data);
        if (status != MHSI_INT_STATUS_OK)
        {
            if (status != MHSI_INT_STATUS_INFO_NOT_FOUND)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_GetSegData failed"));
            }
            break;
        }

        if (status == MHSI_INT_STATUS_OK)
        {
            status = MHSI_QC_REL_OpenEventsDB(
                                        rel_search_session,
                                        seg_data.start_time,
                                        query_type);
            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_OpenEventsDB failed - status = %d", status));
                break;
            }
            db_open = true;
        }

        rel_search_session->last_result_pos.time_lcn = rel_search_session->position.time_lcn;

        /* Initialise the total result count to 0 */
        search_session->max_search_results_found = 0U;

        /* Add get_criteria information to the session data so that it is
           accessible to the callback function
           MHSI_QC_REL_RelativeSearchCallback() */
        rel_search_session->get_result_criteria = &get_criteria->criteria_element.by_relative;

        /**
         * Loop around until the required number of events have been acquired.
         */
        while (search_session->max_search_results_found <
               get_criteria->criteria_element.by_relative.no_of_elements)
        {
            /*
             * Initialise query_results_count to 0 so the end of the segment can
             * be detected.
             */
            rel_search_session->query_results_count = 0U;

            num_requested =
                get_criteria->criteria_element.by_relative.no_of_elements -
                search_session->max_search_results_found;

            status = MHSI_QC_REL_GetAndBindQuery(rel_search_session,
                                                 query_type,
                                                 num_requested,
                                                 (uint32_t)offset,
                                                 &query);
            if (status != MHSI_INT_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_GetAndBindQuery failed."));
                break;
            }

            /* On each step, process results in a callback function */
            status = MHSI_QC_DB_ExecPrepStmt(
                                        query,
                                        (void*)search_session,
                                        (void*)NULL,
                                        callback_fn);
            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed"));
                break;
            }

            search_session->max_search_results_found += rel_search_session->query_results_count;

            MHSI_QC_LOG_INFO1(("Found %u/%u results (%u results from current segment)",
                               search_session->max_search_results_found,
                               get_criteria->criteria_element.by_relative.no_of_elements,
                               rel_search_session->query_results_count));

            if (rel_search_session->query_results_count < num_requested)
            {
                /*
                 * Not enough results have been collected, so no more results
                 * are available in the current segment.
                 */
                status = MHSI_QC_REL_MoveToNextSegment(search_session,
                                                       &query_type,
                                                       &offset,
                                                       &db_open);
                if (status != MHSI_INT_STATUS_OK)
                {
                    if (status == MHSI_INT_STATUS_INFO_NOT_FOUND)
                    {
                        /* No more segments - search complete */
                        if (search_session->max_search_results_found > 0U)
                        {
                            status = MHSI_INT_STATUS_OK;
                        }
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_MoveToNextSegment failed."));
                    }
                    break;
                }
            }
        }

    }while (false);

    /* Housekeeping */
    if (db_open == true)
    {
        if (MHSI_INT_STATUS_OK != MHSI_QC_REL_CloseEventsDB(rel_search_session,
                                                            query_type))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_CloseEventsDB failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
 * Function Name : MHSI_QC_REL_SetupMoveCriteria
 *****************************************************************************/
/*!
 * @brief               Sets up criteria structure prior to a move.
 *                      Ensure that
 *                      get_criteria.criteria_element.by_relative.memory_chunk
 *                      is free()d when criteria is no longer required.
 *
 * @param[in]           rel_search_session - relative search session data.
 *
 * @param[out]          get_criteria - criteria structure to be populated.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_INT_STATUS_OK - Position in the list moved ok.
 *                          MHSI_INT_STATUS_NOT_OK - Error occurred.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_SetupMoveCriteria(
                            const MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                            MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_INT_STATUS api_status;
    uint32_t memory_chunk_value;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_SetupMoveCriteria");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        get_criteria->get_type = MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE;
        get_criteria->criteria_element.by_relative.no_of_elements = 1U;
        get_criteria->criteria_element.by_relative.request_fields = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO;
        api_status = MHSI_API_ComputeMemorySize(
                        get_criteria->criteria_element.by_relative.request_fields,
                        rel_search_session->criteria->search_element.relative->in_param_bag,
                        rel_search_session->criteria->search_element.relative->num_of_params,
                        &memory_chunk_value);
        if (api_status != MHSI_API_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_API_ComputeMemorySize failed"));
            break;
        }
        get_criteria->criteria_element.by_relative.memory_chunk = MHSI_QC_MALLOC(memory_chunk_value);
        get_criteria->criteria_element.by_relative.memory_size  = memory_chunk_value;

        if (get_criteria->criteria_element.by_relative.memory_chunk == NULL)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
            break;
        }

        status = MHSI_INT_STATUS_OK;
    } while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
 * Function Name : MHSI_QC_REL_MoveSearchRelativePosition
 *****************************************************************************/
/*!
 * @brief               Moves the current position within a relative search
 *                      using "position" information. Subsequent results will be
 *                      relative to the new position.
 *
 * @param[in]           search_session - search session data.
 *
 * @param[in]           pos - position in the search results to move to.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_INT_STATUS_OK - Position in the list moved ok.
 *                          MHSI_INT_STATUS_INFO_NOT_FOUND - Position is beyond
 *                              the end of the relative search results.
 *                          MHSI_INT_STATUS_NOT_OK - Error occurred.
 *****************************************************************************/
static MHSI_API_STATUS MHSI_QC_REL_MoveSearchRelativePosition(
                            MHSI_QC_SEARCH_SESSION_MGMT *search_session,
                            const MHSI_API_RELATIVE_MOVE_POSITION *pos)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;
    MHSI_API_SEARCH_GET_RESULT_CRITERIA get_criteria;
    MHSI_QC_REL_QUERY_TYPE query_type;
    bool backwards_search;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_MoveSearchRelativePosition");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        status = MHSI_QC_REL_SetupMoveCriteria(rel_search_session,
                                               &get_criteria);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_SetupMoveCriteria failed"));
            break;
        }

        switch (pos->origin)
        {
            case MHSI_API_ORIGIN_BEGINNING:
            {
                if (pos->offset != 0)
                {
                    MHSI_QC_LOG_ERROR(("Invalid offset %d. Only 0 offset allowed for position type MHSI_API_ORIGIN_BEGINNING", pos->offset));
                    break;
                }

                if(true == MHSI_QC_REL_SEARCH_ON_TEXT_AND_AZ(rel_search_session->criteria->search_element.relative))
                {
                    if(true == search_session->update_pending)
                    {
                        MHSI_QC_REL_AZ_UpdateAZSearchPosition(rel_search_session);
                        search_session->update_pending = false;
                    }

                    status = MHSI_QC_REL_AZ_JumpToStart(rel_search_session);
                }
                else
                {
                    rel_search_session->position.time_lcn.date_time = 0U;
                    rel_search_session->position.time_lcn.lcn       = 0U;
                    rel_search_session->exact_position = false;

                    query_type = MHSI_QC_REL_GetRelativeQueryType(
                                            rel_search_session->exact_position,
                                            false);

                    status = MHSI_QC_REL_ExecuteSearchQuery(search_session,
                                                            &get_criteria,
                                                            query_type,
                                                            0,
                                                            true);
                }
                if (MHSI_INT_STATUS_NOT_OK == status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_ExecuteSearchQuery failed."));
                }
            }
            break;

            case MHSI_API_ORIGIN_CURRENT:
            {
                if(pos->offset == 0)
                {
                    status = MHSI_INT_STATUS_OK;
                }
                else
                {
                    if(true == MHSI_QC_REL_SEARCH_ON_TEXT_AND_AZ(rel_search_session->criteria->search_element.relative))
                    {
                        if(true == search_session->update_pending)
                        {
                            MHSI_QC_REL_AZ_UpdateAZSearchPosition(rel_search_session);
                            search_session->update_pending = false;
                        }

                        rel_search_session->get_result_criteria = NULL;

                        status = MHSI_QC_REL_AZ_JumpFromCurrent(rel_search_session,
                                                                pos,
                                                                NULL);
                    }
                    else
                    {
                        backwards_search = (pos->offset < 0) ? true : false;
                        query_type = MHSI_QC_REL_GetRelativeQueryType(
                                                rel_search_session->exact_position,
                                                backwards_search);

                        status = MHSI_QC_REL_ExecuteSearchQuery(search_session,
                                                                &get_criteria,
                                                                query_type,
                                                                pos->offset,
                                                                true);
                    }
                    if (MHSI_INT_STATUS_NOT_OK == status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_ExecuteSearchQuery failed."));
                    }
                }
            }
            break;

            case MHSI_API_ORIGIN_END:
            {
                if (pos->offset != 0)
                {
                    MHSI_QC_LOG_ERROR(("Invalid offset %d. Only 0 offset allowed for position type MHSI_API_ORIGIN_END", pos->offset));
                    break;
                }

                if(true == MHSI_QC_REL_SEARCH_ON_TEXT_AND_AZ(rel_search_session->criteria->search_element.relative))
                {
                    if(true == search_session->update_pending)
                    {
                        MHSI_QC_REL_AZ_UpdateAZSearchPosition(rel_search_session);
                        search_session->update_pending = false;
                    }
                    status = MHSI_QC_REL_AZ_JumpToEnd(rel_search_session);
                }
                else
                {
                    rel_search_session->exact_position = false;

                    /* Not 0xFFFFFFFF as this is (int)-1 */
                    rel_search_session->position.time_lcn.date_time = 0x7FFFFFFFU;
                    rel_search_session->position.time_lcn.lcn       = 0x7FFFFFFFU;
                    rel_search_session->exact_position = false;

                    query_type = MHSI_QC_REL_GetRelativeQueryType(
                                            rel_search_session->exact_position,
                                            true);

                    status = MHSI_QC_REL_ExecuteSearchQuery(search_session,
                                                            &get_criteria,
                                                            query_type,
                                                            0,
                                                            true);
                }
                if (MHSI_INT_STATUS_NOT_OK == status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_ExecuteSearchQuery failed."));
                }
            }
            break;

            default:
            {
                MHSI_QC_LOG_ERROR(("Invalid move origin %d", pos->origin));
            }
            break;
        }

        (void)MHSI_QC_FREE(get_criteria.criteria_element.by_relative.memory_chunk);
    }while (false);

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
 * Function Name : MHSI_QC_REL_MoveSearchRelativeLocatedEvent
 *****************************************************************************/
/*!
 * @brief               Moves the current position within a relative search to
 *                      a specific, located event.
 *
 * The move type is specified by move information previously stored in the
 * relative session data. The move type may be "DVB Event" or "TVA Event".
 * Subsequent results will be relative to the new position.
 *
 * @param[in]           search_session - search session data.
 *
 * @param[in]           query_type - the type of query being used.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_INT_STATUS_OK - Position in the list moved ok.
 *                          MHSI_INT_STATUS_INFO_NOT_FOUND - Position is beyond
 *                              the end of the relative search results.
 *                          MHSI_INT_STATUS_NOT_OK - Error occurred.
 *****************************************************************************/
static MHSI_API_STATUS MHSI_QC_REL_MoveSearchRelativeLocatedEvent(
                            MHSI_QC_SEARCH_SESSION_MGMT *search_session,
                            MHSI_QC_REL_QUERY_TYPE query_type)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;
    MHSI_API_SEARCH_GET_RESULT_CRITERIA get_criteria;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_MoveSearchRelativeLocatedEvent");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        status = MHSI_QC_REL_SetupMoveCriteria(rel_search_session,
                                               &get_criteria);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_SetupMoveCriteria failed"));
            break;
        }

        rel_search_session->position.time_lcn.date_time = 0U;
        rel_search_session->position.time_lcn.lcn       = 0U;
        rel_search_session->exact_position              = false;

        status = MHSI_QC_REL_ExecuteSearchQuery(search_session,
                                                &get_criteria,
                                                query_type,
                                                0,
                                                true);
        if (MHSI_INT_STATUS_NOT_OK == status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_GetResultByLocatedPosition failed."));
        }

        (void)MHSI_QC_FREE(get_criteria.criteria_element.by_relative.memory_chunk);
    }while (false);

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
 * Function Name : MHSI_QC_REL_MoveSearchRelativeStartTime
 *****************************************************************************/
/*!
 * @brief               Moves the current position within a relative search
 *                      to a specific time. Subsequent results will include any
 *                      event results that start at or after this time.
 *
 * @param[in]           search_session - search session data.
 *
 * @param[in]           start_time - start time in the search results to move to.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_INT_STATUS_OK - Position in the list moved ok.
 *                          MHSI_INT_STATUS_INFO_NOT_FOUND - Position is beyond
 *                              the end of the relative search results.
 *                          MHSI_INT_STATUS_NOT_OK - Error occurred.
 *****************************************************************************/
static MHSI_API_STATUS MHSI_QC_REL_MoveSearchRelativeStartTime(
                            MHSI_QC_SEARCH_SESSION_MGMT *search_session,
                            uint32_t start_time)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;
    MHSI_API_SEARCH_GET_RESULT_CRITERIA get_criteria;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_MoveSearchRelativeStartTime");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        status = MHSI_QC_REL_SetupMoveCriteria(rel_search_session,
                                               &get_criteria);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_SetupMoveCriteria failed"));
            break;
        }

        rel_search_session->position.time_lcn.date_time = start_time;
        rel_search_session->position.time_lcn.lcn       = 0U;
        rel_search_session->exact_position              = true;

        status = MHSI_QC_REL_ExecuteSearchQuery(
                                            search_session,
                                            &get_criteria,
                                            MHSI_QC_REL_QUERY_TYPE_EXACT_FWD,
                                            0,
                                            true);
        if (MHSI_INT_STATUS_NOT_OK == status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_ExecuteSearchQuery failed."));
        }

        (void)MHSI_QC_FREE(get_criteria.criteria_element.by_relative.memory_chunk);
    }while (false);

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_HandleUpdateForTextSearch
*******************************************************************************/
/*!
* @brief    Handle updates for text search.
*           Update current position of all currnetly active text search sessions.
*
*******************************************************************************/
static void MHSI_QC_REL_HandleUpdateForTextSearch(void)
{
    MHSI_QC_SEARCH_SESSION_MGMT *search_session = NULL;
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session = NULL;
    uint32_t        ii;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_HandleUpdateForTextSearch");
    MHSI_LOG_FN_ENTRY();

    for(ii = 0U; ii < MHSI_QC_MAX_NUM_SEARCH_SESSIONS; ii++)
    {
        if (g_mhsi_qc_search_sessions[ii].session_state ==
            MHSI_QC_SEARCH_SESSION_STATE_ALLOCATED)
        {
            search_session = &g_mhsi_qc_search_sessions[ii];
            rel_search_session = &search_session->search_data.relative;

           /*
           * mutex is not locked here because it causes a deadlock:
           * CC thread waits on search_session_mutex because the client(SIM) thread has locked it, whereas
           * g_mhsi_cc_file_access_mutex is locked by CC thread and
           * the client(SIM) thead waits on g_mhsi_cc_file_access_mutex

           *  MHSI_QC_LockSearchSessionMutex(&(search_session->search_session_mutex));


           * Just update the flag now, thsi flag will be checked before a Move() or GetResults()
           * and the position will be updated accordingly.
           */
            if(true == MHSI_QC_REL_SEARCH_ON_TEXT_AND_AZ(rel_search_session->criteria->search_element.relative))
            {
                MHSI_QC_LOG_WARN(("Updating search data for session %d",ii));

                search_session->update_pending = true;
            }

            /* MHSI_QC_UnLockSearchSessionMutex(&(search_session->search_session_mutex)); */
        }
    }
    MHSI_QC_LOG_FN_EXIT(0);
    return;
}

/*============================================================================*/
/*  Global Functions                                                          */
/*============================================================================*/


/*******************************************************************************
 *  Function Name : MHSI_QC_REL_NotifyEventSegmentUpdate
 ******************************************************************************/
/*!
 *  @brief          Stores some local information about acquired event segments.
 *
 *  @param[in]      file_info - updated information for an event segment.
 ******************************************************************************/
void MHSI_QC_REL_NotifyEventSegmentUpdate(const MHSI_CC_UPDATED_FILE_INFO *file_info)
/******************************************************************************/
{
    MHSI_QC_REL_SEG_DATA *curr_data = f_mhsi_qc_seg_data_start;
    MHSI_QC_REL_SEG_DATA *new_data = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_NotifyEventSegmentUpdate");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_REL_SEG_DATA_LOCK();

    switch (file_info->file_status)
    {
        case MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED:
        {
            MHSI_QC_LOG_INFO1(("SEG %u - %u (MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED)",
                file_info->file_start_date_and_time, file_info->file_end_date_and_time));
            /* Add this segment data */
            new_data = MHSI_QC_MALLOC(sizeof(MHSI_QC_REL_SEG_DATA));
            new_data->start_time = file_info->file_start_date_and_time;
            new_data->end_time   = file_info->file_end_date_and_time;
            new_data->prev       = NULL;
            new_data->next       = NULL;

            if (f_mhsi_qc_seg_data_start == NULL)
            {
                f_mhsi_qc_seg_data_start = new_data;
                f_mhsi_qc_seg_data_end = new_data;
            }
            else
            {
                /* Add the new data into the time ordered list */
                while (curr_data != NULL)
                {
                    if (curr_data->start_time == file_info->file_start_date_and_time)
                    {
                        /* This segment information has already been added. */
                        (void)MHSI_QC_FREE(new_data);
                        break;
                    }

                    if (curr_data->start_time > file_info->file_end_date_and_time)
                    {
                        if (curr_data->prev == NULL)
                        {
                            /* Add onto start of list */
                            f_mhsi_qc_seg_data_start = new_data;
                        }
                        else
                        {
                            /* Insert into middle of list */
                            curr_data->prev->next = new_data;
                            new_data->prev = curr_data->prev;
                        }

                        curr_data->prev = new_data;
                        new_data->next = curr_data;
                        break;
                    }

                    if (curr_data->next == NULL)
                    {
                        /* Add onto end of list */
                        curr_data->next = new_data;
                        new_data->prev = curr_data;
                        f_mhsi_qc_seg_data_end = new_data;
                        break;
                    }

                    curr_data = curr_data->next;
                }
            }

            MHSI_QC_REL_HandleUpdateForTextSearch();
        }
        break;

        case MHSI_CC_FILE_COLLECTION_STATUS_UPDATED:
        {
            MHSI_QC_LOG_INFO1(("SEG %u - %u (MHSI_CC_FILE_COLLECTION_STATUS_UPDATED)",
                file_info->file_start_date_and_time, file_info->file_end_date_and_time));
            /* Do nothing */
        }
        break;

        case MHSI_CC_FILE_COLLECTION_STATUS_DELETED:
        {
            MHSI_QC_LOG_INFO1(("SEG %u - %u (MHSI_CC_FILE_COLLECTION_STATUS_DELETED)",
                file_info->file_start_date_and_time, file_info->file_end_date_and_time));
            /* Delete this segment data */
            while (curr_data != NULL)
            {
                if (curr_data->start_time == file_info->file_start_date_and_time)
                {
                    /* Found data to delete */
                    if (f_mhsi_qc_seg_data_start == curr_data)
                    {
                        f_mhsi_qc_seg_data_start = curr_data->next;
                    }

                    if (f_mhsi_qc_seg_data_end == curr_data)
                    {
                        f_mhsi_qc_seg_data_end = curr_data->prev;
                    }

                    if (curr_data->prev != NULL)
                    {
                        curr_data->prev->next = curr_data->next;
                    }

                    if (curr_data->next != NULL)
                    {
                        curr_data->next->prev = curr_data->prev;
                    }

                    MHSI_QC_FREE(curr_data);
                    break;
                }

                curr_data = curr_data->next;
            }
        }
        break;

        default:
        {
            MHSI_QC_LOG_ERROR(("Unexpected file status %d", file_info->file_status));
        }
        break;
    }

    MHSI_QC_REL_SEG_DATA_UNLOCK();

    MHSI_QC_LOG_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_REL_CommenceSearchRelative
 ******************************************************************************/
/*!
 *  @brief          Start the Search by Relative operation.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_CommenceSearchRelative(
                        const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
                                (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                                    &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_CommenceSearchRelative");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if ((search_criteria->search_element.relative->order != MHSI_API_EVENT_SORT_BY_TIME_AND_LCN) &&
            (search_criteria->search_element.relative->order != MHSI_API_EVENT_SORT_BY_TIME) &&
            (search_criteria->search_element.relative->order != MHSI_API_EVENT_SORT_BY_AZ_ORDER))
        {
            MHSI_QC_LOG_ERROR(("Sort order %d is not currently supported",
                               search_criteria->search_element.relative->order));
            break;
        }

        /* Store the criteria for later */
        rel_search_session->criteria = search_criteria;

        /* The search defaults to the start of the result */
        rel_search_session->exact_position = false;

        /* using_time_params is used ti identify if there are any time input
           params specified. Initialise to false. */
        rel_search_session->using_time_params = false;

        /* reset number of alternative to 0 */
        rel_search_session->alternatives_info.num_of_alternatives = 0U;
        rel_search_session->is_alternative_search = false;
        rel_search_session->alternatives_info.shared_content_ref = NULL;
        rel_search_session->alternatives_info.shared_content_ref_len = 0U;

        sys_status = SYSTEMTIME_GetTime(&rel_search_session->search_time);
        if (SYSTEMTIME_STATUS_OK != sys_status)
        {
            MHSI_QC_LOG_ERROR(("SYSTEMTIME_GetTime Failed: 0x%08X", sys_status));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        status = MHSI_QC_REL_InitializeSearch(&rel_search_session);

    } while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 * Function Name : MHSI_QC_REL_GetSearchResultsRelative
 ******************************************************************************/
/*!
 *  @brief              This interface retrieve the relative search results.
 *
 *  @param[in]          search_handle - active search session handle.
 *
 *  @param[in]          get_criteria - result retreival criteria.
 *
 *  @param[out]         search_results - output result structure that is given
 *                      by client will be filled.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_GetSearchResultsRelative(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria,
                        const MHSI_API_SEARCH_RESULT *search_results)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                                    &g_mhsi_qc_search_sessions[search_handle];
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;
    MHSI_QC_REL_QUERY_TYPE query_type;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_GetSearchResultsRelative");
    MHSI_QC_LOG_FN_ENTRY();

    switch (rel_search_session->criteria->search_element.relative->order)
    {
        case MHSI_API_EVENT_SORT_BY_TIME:
        case MHSI_API_EVENT_SORT_BY_TIME_AND_LCN:
        {
            query_type = MHSI_QC_REL_GetRelativeQueryType(
                                    rel_search_session->exact_position,
                                    false);

            status = MHSI_QC_REL_ExecuteSearchQuery(search_session,
                                                    get_criteria,
                                                    query_type,
                                                    0,
                                                    false);
            if ((MHSI_INT_STATUS_OK != status) && (MHSI_INT_STATUS_INFO_NOT_FOUND != status))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_ExecuteSearchQuery failed."));
            }
        }
        break;

        case MHSI_API_EVENT_SORT_BY_AZ_ORDER:
        {
            if(true == MHSI_QC_REL_SEARCH_ON_TEXT_AND_AZ(rel_search_session->criteria->search_element.relative))
            {
                if(true == search_session->update_pending)
                {
                    MHSI_QC_REL_AZ_UpdateAZSearchPosition(rel_search_session);
                    search_session->update_pending = false;
                }
                rel_search_session->get_result_criteria = &(get_criteria->criteria_element.by_relative);
                status = MHSI_QC_REL_AZ_JumpFromCurrent(rel_search_session,
                                                        NULL,
                                                        &search_session->max_search_results_found);
            }
        }
        break;

        default:
            MHSI_QC_LOG_ERROR(("Unknown or unsupported sort order %u",
                rel_search_session->criteria->search_element.relative->order));
            break;
    }

    /* Point the results pointer to the memory chunk */
    search_results->result_element.relative_event_info->event_results =
        (MHSI_API_EVENT_RESULT *)get_criteria->criteria_element.by_relative.memory_chunk;

    search_results->result_element.relative_event_info->num_of_results =
                search_session->max_search_results_found;

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
 * Function Name : MHSI_QC_REL_MoveSearchRelative
 *****************************************************************************/
/*!
 * @brief               This interface will move the current position within a
 *                      relative search, such that subsequent results will be
 *                      relative to the new position.
 *
 * @param[in]           search_handle - active search session handle.
 *
 * @param[in]           move - position in the search results to move to.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Position in the list moved ok.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - An invalid position
 *                              was provided.
 *                          MHSI_API_STATUS_NOT_OK - Error occurred.
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_REL_MoveSearchRelative(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_RELATIVE_MOVE *move)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                                    &g_mhsi_qc_search_sessions[search_handle];
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                                    &search_session->search_data.relative;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_MoveSearchRelative");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if (search_session->criteria_type != MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE)
        {
            MHSI_QC_LOG_ERROR(("Invalid search type %u",
                                search_session->criteria_type));
            break;
        }

        /* Initialise the total result count to 0 */
        search_session->max_search_results_found = 0U;

        /* Store the move information in the search session data so that it can
           be bound into the prepared statement later. */
        rel_search_session->move = move;

        switch (move->type)
        {
            case MHSI_API_RELATIVE_MOVE_TYPE_POSITION:
            {
                status = MHSI_QC_REL_MoveSearchRelativePosition(
                                                    search_session,
                                                    &move->property.position);
                if (MHSI_INT_STATUS_NOT_OK == status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_MoveSearchRelativePosition failed"));
                }
            }
            break;

            case MHSI_API_RELATIVE_MOVE_TYPE_EVENT_DVB:
            {
                status = MHSI_QC_REL_MoveSearchRelativeLocatedEvent(
                                            search_session,
                                            MHSI_QC_REL_QUERY_TYPE_MOVE_DVB);
                if (MHSI_INT_STATUS_NOT_OK == status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_MoveSearchRelativeLocatedEvent failed"));
                }
            }
            break;

            case MHSI_API_RELATIVE_MOVE_TYPE_EVENT_TVA:
            {
                status = MHSI_QC_REL_MoveSearchRelativeLocatedEvent(
                                            search_session,
                                            MHSI_QC_REL_QUERY_TYPE_MOVE_TVA);
                if (MHSI_INT_STATUS_NOT_OK == status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_MoveSearchRelativeLocatedEvent failed"));
                }
            }
            break;

            case MHSI_API_RELATIVE_MOVE_TYPE_EVENT_XSI:
            {
                status = MHSI_QC_REL_MoveSearchRelativeLocatedEvent(
                                            search_session,
                                            MHSI_QC_REL_QUERY_TYPE_MOVE_XSI);
                if (MHSI_INT_STATUS_NOT_OK == status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_MoveSearchRelativeLocatedEvent failed"));
                }
            }
            break;

            case MHSI_API_RELATIVE_MOVE_TYPE_START_TIME:
            {
                status = MHSI_QC_REL_MoveSearchRelativeStartTime(
                                                    search_session,
                                                    move->property.start_time);
                if (MHSI_INT_STATUS_NOT_OK == status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_MoveSearchRelativeStartTime failed"));
                }
            }
            break;

            default:
            {
                MHSI_QC_LOG_ERROR(("Invalid or unsupported relative move type %u",
                                    move->type));
            }
            break;
        }

        if (status == MHSI_INT_STATUS_OK)
        {
            if(false == MHSI_QC_REL_SEARCH_ON_TEXT_AND_AZ(rel_search_session->criteria->search_element.relative))
            {
                /* The position is now pointing at a specific event */
                rel_search_session->position.time_lcn = rel_search_session->last_result_pos.time_lcn;
                rel_search_session->exact_position = true;

                MHSI_QC_LOG_INFO1(("Moved to time %u, LCN %u",
                                    rel_search_session->position.time_lcn.date_time,
                                    rel_search_session->position.time_lcn.lcn));

                /* After a move, search result count should be 0 */
                search_session->max_search_results_found = 0U;
            }
        }
        else
        {
            if (status == MHSI_INT_STATUS_INFO_NOT_FOUND)
            {
                if(false == MHSI_QC_REL_SEARCH_ON_TEXT_AND_AZ(rel_search_session->criteria->search_element.relative))
                {
                    MHSI_QC_LOG_INFO1(("Move failed - position unchanged from time %u, LCN %u",
                                        rel_search_session->position.time_lcn.date_time,
                                        rel_search_session->position.time_lcn.lcn));
                }
            }
        }
    }while (false);

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_InitializeSearch
*******************************************************************************/
/*!
* @brief    Perform necessary initialization depends upon the type of query.
*
*
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_InitializeSearch(MHSI_QC_SEARCH_RELATIVE_DATA **rel_search_session)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    bool is_alternative_search = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_InitializeSearch");
    MHSI_QC_LOG_FN_ENTRY();

    if(true == MHSI_QC_REL_SEARCH_ON_TEXT_AND_AZ((*rel_search_session)->criteria->search_element.relative))
    {
        status = MHSI_QC_REL_AZ_StartSearch(*rel_search_session);
    }
    else
    {
        status = MHSI_QC_REL_IsSearchForAlternatives(rel_search_session,&is_alternative_search);

        if ((MHSI_INT_STATUS_OK == status) && (true == is_alternative_search))
        {
            status = MHSI_QC_REL_GetAlternativeContentHandlesByEvtRef(rel_search_session);
        }
    }


    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 * Function Name : MHSI_QC_REL_RetrieveAlternativeContentHandleByEvtRef
 *****************************************************************************/
/*!
 * @brief               This interface will retrieve the alternative contents
 *                      associated with given event reference.
 *
 * @param[in]           search_handle - active search session handle.
 *
 * @param[in]           move - position in the search results to move to.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                      MHSI_API_STATUS_OK - on successful retrieval of content handle.
 *                      MHSI_API_STATUS_INFO_NOT_FOUND - if content handle not found.
 *                      MHSI_API_STATUS_NOT_OK - Error occurred.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_GetAlternativeContentHandlesByEvtRef(
                                               MHSI_QC_SEARCH_RELATIVE_DATA **rel_search_session)
{
    SYSTEM_STATUS db_status;
    MHSI_INT_STATUS status;
    MHSI_INT_STATUS cb_status;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* db_slot;
    bool mutex_locked;
    MHSI_QC_CONTENT_SCHEMA_FIELDS content;
    MHSI_QC_BINXML_PARAM binxml_param;
    int32_t loop_index;
    MHSI_API_ALTERNATIVE_EVENT_TYPES alternative_type;
    MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE out_param_alternative_type;
    uint8_t alternative_index = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_GetAlternativeContentHandlesByEvtRef");
    MHSI_QC_LOG_FN_ENTRY();

    status              = MHSI_INT_STATUS_OK;
    db_status           = DBENGINE_API_STATUS_ERROR;
    mutex_locked        = (bool)false;
    db_slot             = NULL;


    slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
    slot_crit.db_crit.file_index = 1U;
    (*rel_search_session)->alternatives_info.num_of_alternatives = 0U;
    (*rel_search_session)->alternatives_info.content_binxml_fragment = NULL;

    while ((MHSI_INT_STATUS_OK == status) &&
           (NULL == (*rel_search_session)->alternatives_info.content_binxml_fragment))
    {
        db_slot = NULL;
        mutex_locked = (bool)false;

        if(MHSI_INT_STATUS_OK != MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                 &db_slot,
                                 &slot_crit,
                                 (MHSI_CC_FILE_INFO*)NULL))
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            MHSI_LOG_WARN(("MHSI_QC_FetchDB failed for file type: Event, file index:%u ",slot_crit.db_crit.file_index));
        }
        else
        {
            /* For successive iterations increment index */
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
            slot_crit.db_crit.file_index = db_slot->db_mgmt.file_index;
            slot_crit.db_crit.file_index++;


            /* Lock the database */
            if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex( &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                mutex_locked = (bool)true;

                /* Prepare the query statement if it is not prepared */
                if(MHSI_INT_STATUS_OK != MHSI_QC_PrepEventStmtEx(
                                            db_slot,
                                            MHSI_QC_QUERY_TYPE_EX_GET_CONTENT_INFO_BY_EVENT_REF))
                {
                    MHSI_QC_LOG_ERROR(("Query Preparation failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                }
            }

            if (MHSI_INT_STATUS_OK == status)
            {
                /* Bind the elements to the query */
                db_status = DBENGINE_API_BindText(
                                db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_content_info_by_evt_ref,
                                (int)MHSI_QC_BIND_ELEMENT_1,
                                (char*)(*rel_search_session)->alternatives_info.event_ref,
                                (int)(*rel_search_session)->alternatives_info.event_ref_length);

                if (DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("DBENGINE_API_BindText failed while binding event_ref."
                                      "status: %d\n err_msg:%s",db_status,
                                     MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                }
                else
                {
                    /* Execute the prepared SQL statement */
                    if(MHSI_INT_STATUS_OK != MHSI_QC_DB_ExecPrepStmt(
                                                db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_content_info_by_evt_ref,
                                                (void*) rel_search_session,
                                                &cb_status,
                                                (MHSI_QC_DB_PrepStmtCallBack)MHSI_QC_REL_GetContentInfoByEvtRefCallback))
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed for query: GET_CONTENT_INFO_BY_EVENT_REF.\n"
                                        "err_msg:%s",
                                        MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                    else if (MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE == cb_status)
                    {
                        MHSI_QC_LOG_ERROR(("Memory allocation failed"));
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                    else
                    {
                        /* KW */
                    }
                }
            }
        }

        if(db_slot)
        {
            if((bool)true == mutex_locked)
            {
                if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                    &(db_slot->db_mutex)))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                }
            }

            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }

    if ((MHSI_INT_STATUS_OK == status) &&
        (NULL != (*rel_search_session)->alternatives_info.content_binxml_fragment))
    {
        status = MHSI_INT_STATUS_OK;
        memset(
        &(content),
        0xFF,
        sizeof(MHSI_QC_CONTENT_SCHEMA_FIELDS));

        content.required_fields = MHSI_QC_CONT_SCHEMA_FIELD_MATERIAL_LIST;

        binxml_param.schema_type    = MHSI_QC_XML_SCHEMA_TYPE_CONTENT;
        binxml_param.tag            = NULL;
        binxml_param.binxml_output.content_schema_output = &content;

        status = MHSI_QC_DecodeBinXML(
                            (*rel_search_session)->alternatives_info.content_binxml_fragment,
                            &binxml_param);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
        }
        else if (content.related_material_index != -1)
        {
            alternative_index = 0U;

            for (loop_index = 0; loop_index <= content.related_material_index;++loop_index)
            {
                MHSI_QC_MapHowRelatedTypesToAPI((MHSI_QC_CONTENT_HOW_RELATED_TYPE)content.related_material[loop_index].how_related,
                                                &alternative_type,
                                                &out_param_alternative_type);

                if ((*rel_search_session)->alternatives_info.alternative_mask & alternative_type)
                {
                    (*rel_search_session)->alternatives_info.num_of_alternatives++;
                    (*rel_search_session)->alternatives_info.alternatives[alternative_index].c_handle = content.related_material[loop_index].handle_ref;
                    (*rel_search_session)->alternatives_info.alternatives[alternative_index].alternative_type = out_param_alternative_type;
                    alternative_index++;
                }
            }
        }
        else
        {
            MHSI_QC_LOG_ERROR(("No related content found in binxml"));
        }
    }

    if (NULL != (*rel_search_session)->alternatives_info.content_binxml_fragment)
    {
        MHSI_QC_FREE((*rel_search_session)->alternatives_info.content_binxml_fragment);
        (*rel_search_session)->alternatives_info.content_binxml_fragment = NULL;
    }

    if ((MHSI_INT_STATUS_OK == status) &&
        (*rel_search_session)->alternatives_info.num_of_alternatives == 0U)
    {
        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        MHSI_QC_LOG_INFO1(("No alternatives available"));
    }

    if (MHSI_INT_STATUS_OK != status)
    {
        /* Free the memory if allocated for shared content_ref, in case of failure */
        MHSI_QC_FREE((*rel_search_session)->alternatives_info.shared_content_ref);
        (*rel_search_session)->alternatives_info.shared_content_ref = NULL;
        (*rel_search_session)->alternatives_info.shared_content_ref_len = 0U;
    }

   MHSI_QC_LOG_FN_EXIT(status);
   return status;
}

/*********************************************************************************************
* Function Name: MHSI_QC_REL_IsSearchForAlternatives
**********************************************************************************************/
/*!
* @brief    Checks if the serch is for finding alternatives, if yes then perform some
*           initialization.
*  @param[in]      rel_search_session - relative search session
*  @param[out]     is_alternative - true if the query is for alternative, false otherwise.
*
*
* @return          Returns the status of the request as MHSI_API_STATUS.
*                  Possible values are:
*                  MHSI_API_STATUS_OK - on successful verification of input parameters
*                                       for alternatives.
*                  MHSI_API_STATUS_NOT_OK - if any errror in input parameters (for alternatives)
*************************************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_IsSearchForAlternatives(MHSI_QC_SEARCH_RELATIVE_DATA **rel_search_session,
                                                           bool *is_alternative_search)
{
    uint8_t                     param_index;
    uint8_t                     num_input_params;
    MHSI_API_SEARCH_RELATIVE   *relative;
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_OK;
    uint32_t                    bytes_copied_count;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_IsSearchForAlternatives");

    rel_search_session = rel_search_session; /* to avoid KW */

    num_input_params = (*rel_search_session)->criteria->search_element.relative->num_of_params;
    relative = (*rel_search_session)->criteria->search_element.relative;
    *is_alternative_search = false;

    (*rel_search_session)->alternatives_info.alternative_mask = 0U;
    (*rel_search_session)->alternatives_info.event_ref_length = 0U;
    memset(&((*rel_search_session)->alternatives_info.event_ref[0]),
               0,
               (size_t)MHSI_API_MAX_CONT_BLOB_LENGTH);

    for (param_index = 0U;
         (param_index < num_input_params) && (status == MHSI_INT_STATUS_OK);
         ++param_index)
    {
        if (MHSI_API_IN_PARAM_TYPE_A_ALTERNATIVE == relative->in_param_bag[param_index].param_type)
        {
            MHSI_API_IN_PARAM_ALTERNATIVE *alternate_param;

            alternate_param = (MHSI_API_IN_PARAM_ALTERNATIVE *)relative->in_param_bag[param_index].element.aggr_data.pdata;

            /* Check if mask contains valid value, return error otherwise */
            if (alternate_param->alternative_types_mask & MHSI_API_ALTERNATIVE_EVENT_TYPES_ALL)
            {
                (*rel_search_session)->alternatives_info.alternative_mask = alternate_param->alternative_types_mask;

                if ((*rel_search_session)->alternatives_info.event_ref_length != 0U)
                {
                    /* we've retrieved both alternative mask and event ref, exit now. */
                    *is_alternative_search = true;
                }
            }
            else
            {
                MHSI_QC_LOG_ERROR(("Alternative mask provided [0x%x] as input is invalid",alternate_param->alternative_types_mask));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }

        if (MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF == relative->in_param_bag[param_index].param_type)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_TOOLS_CopyBytesFromStringData(&(relative->in_param_bag[param_index].element.string_data),
                                                                      (char*)&((*rel_search_session)->alternatives_info.event_ref[0]),
                                                                      MHSI_API_MAX_CONT_BLOB_LENGTH,
                                                                      &bytes_copied_count))
            {
                MHSI_QC_LOG_ERROR(("Failed copying bytes from string data"));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                (*rel_search_session)->alternatives_info.event_ref_length = (uint16_t)bytes_copied_count;
            }

            if ((*rel_search_session)->alternatives_info.alternative_mask != 0U)
            {
                /* We've received alternative types and event ref, exit now. */
                *is_alternative_search = true;
            }
        }

        if ((MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST == relative->in_param_bag[param_index].param_type) ||
            (MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST     == relative->in_param_bag[param_index].param_type))
        {
            /* set the flag that service DB needs to be attached in relative search queries */
            (*rel_search_session)->is_service_db_needed = true;
        }
    }

    (*rel_search_session)->is_alternative_search = *is_alternative_search;

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_REL_GetContentInfoByEvtRefCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query prep_stmt_ex_get_content_info_by_evt_ref.
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_GetContentInfoByEvtRefCallback(
                                        void* p_arg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result)
/******************************************************************************/
{
    MHSI_QC_SEARCH_RELATIVE_DATA **rel_search_session = (MHSI_QC_SEARCH_RELATIVE_DATA **)p_arg;
    MHSI_INT_STATUS  status = MHSI_INT_STATUS_OK;
    MHSI_INT_STATUS  *cb_status;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_GetContentInfoByEvtRefCallback");
    MHSI_QC_LOG_FN_ENTRY();


    str_val = str_val;
    argc    = argc;

    cb_status = result;

    *cb_status = (MHSI_INT_STATUS)MHSI_INT_STATUS_OK;

    (*rel_search_session)->alternatives_info.num_of_alternatives = 0U;

    (*rel_search_session)->alternatives_info.event_id = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];
    (*rel_search_session)->alternatives_info.e_handle = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];

    /* Check If shared type is requested, increase num of alternatives */
    if ((*rel_search_session)->alternatives_info.alternative_mask & MHSI_API_ALTERNATIVE_EVENT_TYPES_SHARED)
    {
        (*rel_search_session)->alternatives_info.num_of_alternatives++;
    }

    (*rel_search_session)->alternatives_info.content_binxml_fragment = NULL;

    (*rel_search_session)->alternatives_info.content_binxml_fragment = (char*)MHSI_QC_MALLOC((uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_3] + 1U);

    if((*rel_search_session)->alternatives_info.content_binxml_fragment)
    {
        memcpy((*rel_search_session)->alternatives_info.content_binxml_fragment,
               str_val[MHSI_QC_RESULT_ELEMENT_3],
               (size_t)str_len[MHSI_QC_RESULT_ELEMENT_3]);

        (*rel_search_session)->alternatives_info.content_binxml_fragment[str_len[MHSI_QC_RESULT_ELEMENT_3]] = NULL_TERMINATOR;
    }
    else
    {
        status = MHSI_INT_STATUS_NOT_OK;
        *cb_status = (MHSI_INT_STATUS)MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
    }

    if (status == MHSI_INT_STATUS_OK)
    {
        (*rel_search_session)->alternatives_info.shared_content_ref_len = (uint16_t)str_len[MHSI_QC_RESULT_ELEMENT_4];

        if ((*rel_search_session)->alternatives_info.shared_content_ref_len != 0U)
        {
            (*rel_search_session)->alternatives_info.shared_content_ref = (char *)MHSI_QC_MALLOC(
                                                                                (uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_4] +1U);
            if ((*rel_search_session)->alternatives_info.shared_content_ref != NULL)
            {
                memcpy((*rel_search_session)->alternatives_info.shared_content_ref,
                       str_val[MHSI_QC_RESULT_ELEMENT_4],
                       (size_t)(*rel_search_session)->alternatives_info.shared_content_ref_len);
                (*rel_search_session)->alternatives_info.shared_content_ref[str_len[MHSI_QC_RESULT_ELEMENT_4]] = NULL_TERMINATOR;
            }
            else
            {
                MHSI_QC_FREE((*rel_search_session)->alternatives_info.content_binxml_fragment);
                (*rel_search_session)->alternatives_info.content_binxml_fragment = NULL;
                status = MHSI_INT_STATUS_NOT_OK;
                *cb_status = (MHSI_INT_STATUS)MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
                (*rel_search_session)->alternatives_info.shared_content_ref_len = 0U;
            }
        }
        else
        {
            (*rel_search_session)->alternatives_info.shared_content_ref = NULL;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*********************************************************************************
 *  Function Name : MHSI_QC_MapHowRelatedTypesToAPI
 *********************************************************************************/
 /*!
 *  @brief          Function to convert content binxml's howRelated type to MHSI API defines.
 *
 *  @param[in]      binxml_flags - flags retrieved from binXML.
 *
 *  @param[out]     alternative_type - returns the corresponding MHSI_API_ALTERNATIVE_EVENT_TYPES
 *
 *  @param[out]     out_param_alternative_type - returns corresponding MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE.
 *
 *  @return         Nothing.
 *
 ***********************************************************************************/
static void MHSI_QC_MapHowRelatedTypesToAPI(MHSI_QC_CONTENT_HOW_RELATED_TYPE binxml_type,
                                                        MHSI_API_ALTERNATIVE_EVENT_TYPES *alternative_type,
                                                        MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE *out_param_alternative_type)
/***********************************************************************************/
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_MapHowRelatedTypesToAPI");

    *alternative_type = MHSI_API_ALTERNATIVE_EVENT_TYPES_UNDEF;
    *out_param_alternative_type = MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_UNDEF;

    switch(binxml_type)
    {
        case MHSI_QC_CONTENT_HOW_RELATED_TYPE_EQUIVALENT:
            *alternative_type = MHSI_API_ALTERNATIVE_EVENT_TYPES_EQUIVALENT;
            *out_param_alternative_type = MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT;
            break;

        case MHSI_QC_CONTENT_HOW_RELATED_TYPE_ALTERNATE_SD:
            *alternative_type = MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_SD;
            *out_param_alternative_type = MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD;
            break;

        case MHSI_QC_CONTENT_HOW_RELATED_TYPE_ALTERNATE_HD:
            *alternative_type = MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_HD;
            *out_param_alternative_type = MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD;
            break;

        case MHSI_QC_CONTENT_HOW_RELATED_TYPE_ALTERNATE_3D:
            *alternative_type = MHSI_API_ALTERNATIVE_EVENT_TYPES_ALTERNATE_3D;
            *out_param_alternative_type = MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_3D;
            break;

        default:
            MHSI_QC_LOG_ERROR(("How related type: %u not supported",binxml_type));
            break;
    }
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_IgnoreParameterForQuery
*******************************************************************************/
/*!
* @brief    Checks if the parameter to be ignored in the relative search query
*           being formed. e.g. in case of alternatives search, the event ref
*           need not to be appended to search query as the event ref is used
*           to identify the alternative content ref from the binxml which happens
*           during search initialization.
*
*
* @return   true if parameter needs to be appended to the search query false otherwise.
*******************************************************************************/
static bool MHSI_QC_REL_IgnoreParameterForQuery(MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session,
                                                MHSI_API_IN_PARAM_TYPE param_type)
{
    bool ignore_parameter = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_IgnoreParameterForQuery");

    rel_search_session = rel_search_session; /* to avoid KW */

    switch(param_type)
    {
        case MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF:
        {
            ignore_parameter = true;
        }
        break;

        case MHSI_API_IN_PARAM_TYPE_A_ALTERNATIVE:
        {
            if (rel_search_session->alternatives_info.num_of_alternatives == 0U)
            {
                ignore_parameter = true;
            }
        }
        break;

        default:
        break;
    }

    return (ignore_parameter);
}

