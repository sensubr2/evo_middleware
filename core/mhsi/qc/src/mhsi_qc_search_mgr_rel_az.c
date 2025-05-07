/*****************************************************************************
*  Copyright (c) 2012  : NDS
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
*  Task/Module Name            : Search Manager (Relative Iterators) for
*                                AZ sort/ Query Controller
*  File Name                   : mhsi_qc_search_mgr_rel_az.c
*  Author                      : Shreyas R
*  Originated                  : 16/07/2012
*
*  Description                 : This source file contains the implementation
*                                to perform relative search operations
*                                on event and string databases for text search
*                                with AZ sort order.
*                                Please refer to:
*                                MHS_CORE_4_0/Documents/Fusion/Documents/MHSI/
*                                MHSI_FB_WP2178_Offline_Search.doc
*
******************************************************************************/

/* ANSI Includes */
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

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
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_memman.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_qc_binxml_hlpr.h"
#include "mhsi_qc_binxml_filters.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"
#include "mhsi_qc_tools.h"
/******************************************************************************
#############################################################
#                              Typedefs & Data Structures.                     #
#############################################################
******************************************************************************/
#define MHSI_QC_REL_AZ_OPTIMIZE_FWD_JUMP (1)
#define MHSI_QC_REL_AZ_CACHE_SCHEMA_FIELDS (1)

#define mhsi_rel_az_prnt_pos(X) mhsi_rel_az_prnt_pos_dbg((X),__LINE__)

#define MHSI_QC_REL_AZ_CLEAR_CACHED_PTRS(a,b)    {                                   \
                                                    ((a)[(b)]).content_fields = NULL;\
                                                 }

#define MHSI_QC_REL_AZ_FREE_CACHED_PTRS(a,b)     {                                                \
                                                    MHSI_QC_FREE(((a)[(b)]).content_binxml_frag); \
                                                    ((a)[(b)]).content_binxml_frag = NULL;        \
                                                    MHSI_QC_FREE(((a)[(b)]).content_fields);      \
                                                    ((a)[(b)]).content_fields = NULL;             \
                                                 }

typedef struct MHSI_QC_UNIQ_EVENTS_TAG
{
    MHSI_QC_REL_AZ_E_HANDLE_INFO e_handle_info;
    uint32_t event_id;
} MHSI_QC_UNIQ_EVENTS;

typedef enum MHSI_QC_REL_AZ_QUERY_TYPES_TAG
{
    MHSI_QC_REL_AZ_GET_E_HANDLE_COUNT_BY_TITLE        = 0,
    MHSI_QC_REL_AZ_GET_E_HANDLE_BY_TITLE              = 1,
    MHSI_QC_REL_AZ_GET_EVENT_ID_BY_E_HANDLE           = 2,
    MHSI_QC_REL_AZ_GET_NEXT_MATCH_TITLE               = 3,
    MHSI_QC_REL_AZ_GET_PREV_MATCH_TITLE               = 4
}MHSI_QC_REL_AZ_QUERY_TYPES;


typedef struct MHSI_QC_AZ_REL_QUERIES_TAG
{
    char *query_string;
    MHSI_QC_DB_PrepStmtCallBack xCallBack;
} MHSI_QC_AZ_REL_QUERIES;


typedef struct MHSI_QC_REL_AZ_TITLE_CB_INFO_TAG
{
    MHSI_QC_REL_AZ_TITLE_INFO *title_info;
    bool is_backwards;
} MHSI_QC_REL_AZ_TITLE_CB_INFO;


/******************************************************************************
##############################################################
#                         Local Function prototypes.                          #
##############################################################
******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetEventCountForTitleCB(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results);

static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetEHandleForTitleCB(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results);

static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetEventIdForEHandleCB(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results);

static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetMatchingTitleCB(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results);

/******************************************************************************
##############################################################
#                         File scope variables                                 #
##############################################################
******************************************************************************/
static MHSI_QC_AZ_REL_QUERIES f_mhsi_qc_rel_az_queries[] =
{
    {/* MHSI_QC_REL_AZ_GET_E_HANDLE_COUNT_BY_TITLE */
        "SELECT COUNT(e_handle) "
        "FROM String_Index "
        "WHERE "
            "name_handle = :TITLE_HANDLE "
            "AND "
            "((e_handle >> 19) "
            "IN( "
               "SELECT s_handle "
               "FROM ServiceList "
               ") "
            ");",
        MHSI_QC_REL_AZ_GetEventCountForTitleCB,
    },
    {/* MHSI_QC_REL_AZ_GET_E_HANDLE_BY_TITLE */
        "SELECT e_handle "
        "FROM String_Index "
        "WHERE "
            "name_handle = :TITLE_HANDLE "
            "AND "
            "((e_handle >> 19) "
            "IN( "
               "SELECT s_handle "
               "FROM ServiceList "
               ") "
            ");",
        MHSI_QC_REL_AZ_GetEHandleForTitleCB,
    },
    {/* MHSI_QC_REL_AZ_GET_EVENT_ID_BY_E_HANDLE */
        "SELECT E.event_id, C.binxml_fragment "
        "FROM Event as E, Content as C "
        "WHERE "
            "E.e_handle = :E_HANDLE "
            "AND "
            "E.c_handle = C.c_handle "
            "AND "
            "((e_handle & (524287))) >= :SEARCH_TIME_OFFSET;",
        MHSI_QC_REL_AZ_GetEventIdForEHandleCB,
    },
    {/* MHSI_QC_REL_AZ_GET_NEXT_MATCH_TITLE*/
        "SELECT S.gs_handle, S.string "
        "FROM String AS S "
        "WHERE "
            "(S.string_type & 1) = 1 "
            "AND "
            "S.string LIKE :TEXT_TO_MATCH "
            "AND "
            "("
             "("
              "TRIM(S.string) > :PREV_MATCH_TITLE "
              "AND "
              "S.gs_handle != :TITLE_HANDLE "
             ")"
             " OR "
             "("
              "TRIM(S.string) = :PREV_MATCH_TITLE "
              "AND "
              "S.gs_handle > :TITLE_HANDLE "
             ")"
            ") "
        "ORDER BY string ASC "
        "LIMIT 1;",
        MHSI_QC_REL_AZ_GetMatchingTitleCB,
    },
    {/* MHSI_QC_REL_AZ_GET_PREV_MATCH_TITLE */
        "SELECT S.gs_handle, S.string "
        "FROM String AS S "
        "WHERE "
            "(S.string_type & 1) = 1 "
            "AND "
            "S.string LIKE :TEXT_TO_MATCH "
            "AND "
            "("
             "("
              "TRIM(S.string) < :PREV_MATCH_TITLE "
              "AND "
              "S.gs_handle != :TITLE_HANDLE "
             ")"
             " OR "
             "("
              "TRIM(S.string) = :PREV_MATCH_TITLE "
              "AND "
              "S.gs_handle < :TITLE_HANDLE "
             ")"
            ") "
        "ORDER BY string DESC "
        "LIMIT 1;",
        MHSI_QC_REL_AZ_GetMatchingTitleCB,
    }
};

/******************************************************************************
##############################################################
#                               LOCAL FUNCTIONS                               #
##############################################################
******************************************************************************/

/*******************************************************************************
* Function Name: mhsi_rel_az_prnt_pos_dbg
*******************************************************************************/
/*!
* @brief    Display the details of a position holder.
*
* @param[] position     The position holder.
* @param[in] line_no    The line in this file.
*
*******************************************************************************/
static void mhsi_rel_az_prnt_pos_dbg(const MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *position,
                                     int line_no)
{
    uint32_t ii;
    MHSI_QC_DECLARE_FUNCTION("mhsi_az_prnt_pos");
    MHSI_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("DUMPING POSITION at %d",line_no));
    MHSI_QC_LOG_INFO1(("Is end of results = %d", position->is_end_of_results));
    MHSI_QC_LOG_INFO1(("Best match details:"));
    MHSI_QC_LOG_INFO1(("   title_handle  = %d",position->best_match.title_info.title_handle));
    MHSI_QC_LOG_INFO1(("   title_string  = %s",position->best_match.title_info.title_string));
    MHSI_QC_LOG_INFO1(("   event_offset  = %d",position->best_match.event_offset));
    MHSI_QC_LOG_INFO1(("   is_prv_dir_bk = %d",position->best_match.is_prev_direction_backward));
    MHSI_QC_LOG_INFO1(("   num_uniq_evts = %d",position->best_match.num_uniq_events));
    MHSI_QC_LOG_INFO1(("   uniq_events   = 0x%x",position->best_match.uniq_events));
    for(ii = 0U; ii < position->best_match.num_uniq_events; ii++)
    {
        MHSI_QC_LOG_INFO1(("      e_handle[%d] = %d",ii,position->best_match.uniq_events[ii]));
    }

    MHSI_QC_LOG_INFO1(("Curr matches details:"));
    MHSI_QC_LOG_INFO1(("   best_match_offset = %d",position->cur_matches.best_match_offset));
    MHSI_QC_LOG_INFO1(("   num_cur_matches   = %d",position->cur_matches.num_cur_matches));
    for(ii = 0U; ii < position->cur_matches.num_cur_matches; ii++)
    {
        MHSI_QC_LOG_INFO1(("      title[%d] = [ %d , %s ]",ii,
                           position->cur_matches.titles[ii].title_handle,
                           position->cur_matches.titles[ii].title_string));
    }

}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_ExtractMatchText
*******************************************************************************/
/*!
* @brief    Extract the text to match from the input criteria and
*           ceate the string to bind .
*
* @param[in] relative_data    The search session data.
* @param[out] text_to_match   The extracted text.
*
* @retval    Returns the status of the function as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Event title's text was extracted successfully.
*            MHSI_INT_STATUS_NOT_OK - otherwise.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_ExtractMatchText(const MHSI_QC_SEARCH_RELATIVE_DATA  *relative_data,
                                                       char                                *text_to_match)
{
    MHSI_INT_STATUS                 status          = MHSI_INT_STATUS_OK;
    MHSI_API_IN_PARAM_BAG_PARAMETER parameter;
    uint8_t                         ii;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_ExtractMatchText");
    MHSI_LOG_FN_ENTRY();

    /* Find event title parameter */
    for (ii = 0u; ii <  relative_data->criteria->search_element.relative->num_of_params; ii++)
    {
        if (MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE == relative_data->criteria->search_element.relative->in_param_bag[ii].param_type)
        {
            break;
        }
    }

    if (ii == relative_data->criteria->search_element.relative->num_of_params)
    {
        MHSI_QC_LOG_ERROR(("Did not find title parameter"));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        parameter = relative_data->criteria->search_element.relative->in_param_bag[ii];
        memset(text_to_match, 0u, MHSI_MAX_EVT_DESCR_LEN);

        /* Search for all by default */
        strncpy(text_to_match, "%", 2U);

        if (MHSI_API_PARAMETER_OPERATOR_CONTAINS == parameter.operator)
        {
            /* Add title match */
            status = MHSI_QC_TOOLS_CopyBytesFromStringData(&parameter.element.string_data,
                                                           &(text_to_match[1]),
                                                           MHSI_MAX_EVT_DESCR_LEN - 3U,
                                                           NULL);

            if (MHSI_INT_STATUS_OK == status)
            {
                strncat(text_to_match, "%", 2U);
            }
            else
            {
                MHSI_QC_LOG_ERROR(("Failed copying bytes from string data"));
            }
        }

        if (MHSI_INT_STATUS_OK == status)
        {
            MHSI_QC_LOG_INFO1(("Text to match = %s",text_to_match));
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_OpenDBByIndex
*******************************************************************************/
/*!
* @brief    Open DB file using file index criteria.
*
* @param[in] file_type  Type of file to be opened.
* @param[in] db_index   Key for criteria.
* @param[out] evt_slot  Opened DB slot.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_NOT_OK - otherwise.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_OpenDBByIndex(MHSI_INT_FILE_TYPE  file_type,
                                                    uint32_t            db_index,
                                                    MHSI_QC_DB_SLOT   **evt_slot)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SLOT_CRITERION slot_criteria;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_OpenDBByIndex");
    MHSI_LOG_FN_ENTRY();

    slot_criteria.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
    slot_criteria.db_crit.key = db_index;

    /**
     * Get a slot by key.
     */
    if(MHSI_INT_STATUS_OK != MHSI_QC_FetchDB(file_type,
                                             evt_slot,
                                             &slot_criteria,
                                             (MHSI_CC_FILE_INFO*)NULL))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed for file_type 0x%X, db_index %d",
                           file_type,
                           db_index));
    }
    else if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex(&((*evt_slot)->db_mutex)))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed for file_type 0x%X, db_index %d",
                           file_type,
                           db_index));
        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(file_type,
                                                 *evt_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB failed."));
        }
    }
    else
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_CloseDB
*******************************************************************************/
/*!
* @brief
*
* @param[in] db_type
* @param[] db_slot
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_CloseDB(MHSI_INT_FILE_TYPE db_type,
                                              MHSI_QC_DB_SLOT*   db_slot)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_CloseDB");
    MHSI_LOG_FN_ENTRY();

    if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(&(db_slot->db_mutex)))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(db_type,
                                             db_slot))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_RemoveDuplicateEvents
*******************************************************************************/
/*!
* @brief    Remove duplicate(overlapping) events from the list of [e_handle, event_id]
*
* @param[in] temp_num_events
* @param[] temp_events
* @param[] num_uniq_events
* @param[] uniq_events
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_RemoveDuplicateEvents(uint32_t                       temp_num_events,
                                                            MHSI_QC_UNIQ_EVENTS           *temp_events,
                                                            uint32_t                      *num_uniq_events,
                                                            MHSI_QC_REL_AZ_E_HANDLE_INFO **uniq_events)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t num_deleted = 0U;
    uint32_t ii = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_RemoveDuplicateEvents");
    MHSI_LOG_FN_ENTRY();

    for(ii = 0U; ii < temp_num_events - 1U; ii++)
    {
        /* compare each event_id, serv_key with next entry*/
        /* if both are same set one of them to INVALID, INVALID*/

        if((temp_events[ii].event_id == temp_events[ii + 1U].event_id) &&
           ((temp_events[ii].e_handle_info.e_handle >> SERVICE_HDL_INDEX_SHIFT) ==
            (temp_events[ii + 1U].e_handle_info.e_handle >> SERVICE_HDL_INDEX_SHIFT)))
        {
            temp_events[ii + 1U].e_handle_info.e_handle = MHSI_INVALID_E_HANDLE;

            MHSI_QC_REL_AZ_FREE_CACHED_PTRS(&(temp_events[ii + 1U].e_handle_info), 0U);

            temp_events[ii + 1U].event_id = 0U;

            num_deleted++;
            ii++;
        }
    }

    if(NULL != *uniq_events)
    {
        MHSI_QC_FREE(*uniq_events);
        *uniq_events = NULL;
    }

    (*uniq_events) = MHSI_QC_MALLOC((temp_num_events - num_deleted) * sizeof((*uniq_events)[0]));

    if(NULL == uniq_events)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC FAILED for %d bytes",
                           ((temp_num_events - num_deleted) * sizeof((*uniq_events)[0]))));
        status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
    }
    else
    {
        /*for each valid e_handle copy to final buffer */
        for(ii = 0U; ii < temp_num_events; ii++)
        {
            if(temp_events[ii].e_handle_info.e_handle != MHSI_INVALID_E_HANDLE)
            {
                (*uniq_events)[*num_uniq_events].e_handle = temp_events[ii].e_handle_info.e_handle;
                (*uniq_events)[*num_uniq_events].db_index = temp_events[ii].e_handle_info.db_index;
                (*uniq_events)[*num_uniq_events].content_binxml_frag = temp_events[ii].e_handle_info.content_binxml_frag;
                (*uniq_events)[*num_uniq_events].content_fields = temp_events[ii].e_handle_info.content_fields;
                (*num_uniq_events)++;
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_REL_AZ_GetEventCOundForTitleCB
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_get_string_handle.
 *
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
 static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetEventCountForTitleCB(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results)
/******************************************************************************/
{
    int32_t* num_e_handles;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetEventCountForTitleCB");
    MHSI_LOG_FN_ENTRY();

    /*
     * SELECT COUNT(e_handle)
     * FROM String_Index
     * WHERE name_handle = :TITLE_HANDLE
     */

    str_val = str_val;
    str_len = str_len;
    int_val = int_val;
    argc    = argc;

    if(p_arg)
    {
        *((bool*)results) = true;

        num_e_handles = (int32_t*)p_arg;

        num_e_handles[MHSI_QC_RESULT_ELEMENT_0] = int_val[MHSI_QC_RESULT_ELEMENT_0];

        MHSI_QC_LOG_INFO1(("num_e_handles: %u ",num_e_handles[MHSI_QC_RESULT_ELEMENT_0]));
    }

    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetEHandleForTitleCB
*******************************************************************************/
/*!
* @brief
*
* @param[in] MHSI_QC_REL_AZ_GetEHandleForTitleCB
* @param[] p_arg
* @param[in] argc
* @param[] str_val
* @param[] str_len
* @param[] int_val
* @param[] results
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetEHandleForTitleCB(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results)
{
    MHSI_QC_UNIQ_EVENTS* e_handles;
    uint32_t *num_e_handles;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetEHandleForTitleCB");
    MHSI_LOG_FN_ENTRY();

    /*
     * SELECT e_handle
     * FROM String_Index
     * WHERE name_handle = :TITLE_HANDLE
     */

    str_val = str_val;
    str_len = str_len;
    int_val = int_val;
    argc    = argc;

    if(p_arg)
    {
        num_e_handles = (uint32_t*)results;

        e_handles = (MHSI_QC_UNIQ_EVENTS*)p_arg;

        e_handles[*num_e_handles].e_handle_info.e_handle = int_val[MHSI_QC_RESULT_ELEMENT_0];

        MHSI_QC_LOG_INFO1(("e_handles[%d].e_handle_info.e_handle = %d ",
                           (*num_e_handles),
                           e_handles[*num_e_handles].e_handle_info.e_handle));

        (*num_e_handles)++;
    }

    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetEventIdForEHandleCB
*******************************************************************************/
/*!
* @brief
*
* @param[in]
* @param[] p_arg
* @param[in] argc
* @param[] str_val
* @param[] str_len
* @param[] int_val
* @param[] results
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetEventIdForEHandleCB(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results)
{
    MHSI_QC_UNIQ_EVENTS* event;
    uint32_t *num_e_handles;
    uint32_t frag_len = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetEventIdForEHandleCB");
    MHSI_LOG_FN_ENTRY();

    /*
     * SELECT E.event_id, C.binxml_fragment
     * FROM Events as E, Content as C
     * WHERE
     * E.e_handle = :E_HANDLE
     * AND
     * E.c_handle = C.c_handle;
     */

    str_val = str_val;
    str_len = str_len;
    int_val = int_val;
    argc    = argc;

    if(p_arg)
    {
        num_e_handles = (uint32_t*)results;

        event = (MHSI_QC_UNIQ_EVENTS*)p_arg;

        event->event_id = int_val[MHSI_QC_RESULT_ELEMENT_0];

        MHSI_QC_LOG_INFO1(("e_vent->event_id = %d ",event->event_id));

        frag_len = (uint16_t)str_len[MHSI_QC_RESULT_ELEMENT_1];

        event->e_handle_info.content_binxml_frag = NULL;

        if(frag_len != 0U )
        {
            event->e_handle_info.content_binxml_frag = MHSI_QC_MALLOC(frag_len);
            if(NULL == event->e_handle_info.content_binxml_frag)
            {
                MHSI_QC_LOG_ERROR(("Failed to allocate %d bytes", frag_len));
            }
            else
            {
                memcpy(event->e_handle_info.content_binxml_frag,
                       str_val[MHSI_QC_RESULT_ELEMENT_1],
                       (size_t)frag_len);
            }
        }

        (*num_e_handles)++;
    }

    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetMatchingTitleCB
*******************************************************************************/
/*!
* @brief
*
* @param[in]
* @param[] p_arg
* @param[in] argc
* @param[] str_val
* @param[] str_len
* @param[] int_val
* @param[] results
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetMatchingTitleCB(
                                                void* p_arg,
                                                int32_t argc,
                                                const char** str_val,
                                                const int32_t* str_len,
                                                const int32_t* int_val,
                                                void* results)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_REL_AZ_TITLE_CB_INFO *cb_info;
    MHSI_QC_REL_AZ_TITLE_INFO *title_info = NULL;
    bool* result_found;
    int32_t string_len = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetMatchingTitleCB");
    MHSI_LOG_FN_ENTRY();

    /*
    * SELECT string, gs_handle
    * FROM String
    * WHERE
    * String_type = 1     (title)
    * AND
    * tring LIKE %:TEXT_TO_MATCH%
    * AND
    * string >= PREV_TITLE_STRING  (or <=)
    * AND
    * gs_handle != PREV_TITLE_HANDLE
    * ORDER BY string ASC (or desc)
    * LIMIT 1;
    */

    MHSI_QC_LOG_INFO1(("In matching title callback"));
    str_val = str_val;
    str_len = str_len;
    int_val = int_val;
    argc    = argc;

    if(p_arg)
    {
        cb_info = (MHSI_QC_REL_AZ_TITLE_CB_INFO*)p_arg;

        title_info = cb_info->title_info;

        result_found = (bool*)results;

        MHSI_QC_LOG_INFO1(("Old title = [ %d , %s ]",
                           title_info->title_handle,
                           title_info->title_string));

        (*result_found) = true;
        status = MHSI_INT_STATUS_NOT_OK;

        title_info->title_handle = int_val[MHSI_QC_RESULT_ELEMENT_0];

        if((str_len[MHSI_QC_RESULT_ELEMENT_1] + 1) > (MHSI_MAX_EVT_DESCR_LEN))
        {
            string_len = (MHSI_MAX_EVT_DESCR_LEN) - 1;
        }
        else
        {
            string_len = str_len[MHSI_QC_RESULT_ELEMENT_1];
        }

        memcpy(title_info->title_string,
               str_val[MHSI_QC_RESULT_ELEMENT_1],
               (size_t)string_len);
               title_info->title_string[string_len] = NULL_TERMINATOR;

        MHSI_QC_LOG_INFO1(("New title = [ %d , %s ]",
                           title_info->title_handle,
                           title_info->title_string));
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetEventCountForTitle
*******************************************************************************/
/*!
* @brief    Gets e_handle count fo a given title from a DB.
*
* @param[in] title_handle   The input title handle.
* @param[in] str_db_slot    The DB on which the query is to be performed.
* @param[out] e_handles     The resulting count of e_handles.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetEventCountForTitle(uint32_t         title_handle,
                                                            MHSI_QC_DB_SLOT *str_db_slot,
                                                            uint32_t        *num_events)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    DBENGINE_API_Stmt *prep_stmt = NULL;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_QC_BIND binds[1];
    bool events_found = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetEventCountForTitle");
    MHSI_LOG_FN_ENTRY();

    db_status = DBENGINE_API_Prepare(
                str_db_slot->db_handle,
                f_mhsi_qc_rel_az_queries[MHSI_QC_REL_AZ_GET_E_HANDLE_COUNT_BY_TITLE].query_string,
                -1,
                &prep_stmt,
                NULL);

    if (DBENGINE_API_STATUS_OK != db_status)
    {
        MHSI_QC_LOG_FATAL(("Preparation of "
                         "MHSI_QC_STRING_QUERY_GET_STRING failed."
                         "status: %d\n error message: %s\n",
                         db_status, MHSI_QC_DBErrorMsg(str_db_slot->db_handle)));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[0].value.integer = title_handle;

        status = MHSI_QC_BindValues(
                            str_db_slot->db_handle,
                            prep_stmt,
                            1U,
                            &binds[0]);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
        }
        else
        {
            status = MHSI_QC_DB_ExecPrepStmt(prep_stmt,
                                             (void *)num_events,
                                             &events_found,
                                             f_mhsi_qc_rel_az_queries[MHSI_QC_REL_AZ_GET_E_HANDLE_COUNT_BY_TITLE].xCallBack);

            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                    status,
                                    MHSI_QC_DBErrorMsg(str_db_slot->db_handle)));
            }
        }

        /**
         * Finalise the Search prepared statement
         */
        if(prep_stmt)
        {
            db_status = DBENGINE_API_Finalize(prep_stmt);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                    db_status,
                                    MHSI_QC_DBErrorMsg(str_db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetEventsForTitle
*******************************************************************************/
/*!
* @brief    Gets e_handles fo a given title from a DB.
*
* @param[in] title_handle   The input title handle.
* @param[in] str_db_slot    The DB on which the query is to be performed.
* @param[out] e_handles     The resulting e_handles.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetEventsForTitle(uint32_t             title_handle,
                                                        MHSI_QC_DB_SLOT     *str_db_slot,
                                                        MHSI_QC_UNIQ_EVENTS *e_handles)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    DBENGINE_API_Stmt *prep_stmt = NULL;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_QC_BIND binds[1];
    uint32_t events_found = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetEventsForTitle");
    MHSI_LOG_FN_ENTRY();

    db_status = DBENGINE_API_Prepare(
                str_db_slot->db_handle,
                f_mhsi_qc_rel_az_queries[MHSI_QC_REL_AZ_GET_E_HANDLE_BY_TITLE].query_string,
                -1,
                &prep_stmt,
                NULL);

    if (DBENGINE_API_STATUS_OK != db_status)
    {
        MHSI_QC_LOG_ERROR(("Preparation of "
                         "MHSI_QC_STRING_QUERY_GET_STRING failed."
                         "status: %d\n error message: %s\n",
                         db_status, MHSI_QC_DBErrorMsg(str_db_slot->db_handle)));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[0].value.integer = title_handle;

        status = MHSI_QC_BindValues(
                            str_db_slot->db_handle,
                            prep_stmt,
                            1U,
                            &binds[0]);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
        }
        else
        {
            status = MHSI_QC_DB_ExecPrepStmt(prep_stmt,
                                             (void *)e_handles,
                                             &events_found,
                                             f_mhsi_qc_rel_az_queries[MHSI_QC_REL_AZ_GET_E_HANDLE_BY_TITLE].xCallBack);

            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("Failed status: %d, %s",
                                    status,
                                    MHSI_QC_DBErrorMsg(str_db_slot->db_handle)));
            }
        }

        if(events_found > 0U)
        {
            MHSI_QC_LOG_INFO1(("Found %d e_handles for title_handle %d",events_found, title_handle));
            status = MHSI_INT_STATUS_OK;
        }
        /**
         * Finalise the Search prepared statement
         */
        if(prep_stmt)
        {
            db_status = DBENGINE_API_Finalize(prep_stmt);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Failed status: %d, %s",
                                    db_status,
                                    MHSI_QC_DBErrorMsg(str_db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetEventIdsByEHandle
*******************************************************************************/
/*!
* @brief    Gets event_ids for a list of e_handles.
*
* @param[in] search_time   The search start time.
* @param[in] num_events    Number of e_handles in the list
* @param[in,out] events    List containing e_handles and to be filled with
*                          respective event_ids.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetEventIdsByEHandle(uint32_t             search_time,
                                                           uint32_t             evt_file_index,
                                                           uint32_t             num_events,
                                                           MHSI_QC_UNIQ_EVENTS *events)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT *db_slot;
    uint32_t ii;
    DBENGINE_API_Stmt *prep_stmt = NULL;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_QC_BIND binds[2];
    uint32_t events_found = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetEventIdsByEHandle");
    MHSI_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("Finding Event Ids for %d events in event_db index %d",num_events, evt_file_index));
    MHSI_QC_LOG_INFO1(("Search start time = %d",search_time));

    for(ii = 0U; ii < num_events; ii++)
    {
        events_found = 0U;

        if (MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_OpenDBByIndex(MHSI_INT_FILE_TYPE_EVENT,
                                                               evt_file_index,
                                                               &db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_OpenDBByIndex FAILED for e_handle %d",
                               events[ii].e_handle_info.e_handle));
            status = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {

            db_status = DBENGINE_API_Prepare(
                        db_slot->db_handle,
                        f_mhsi_qc_rel_az_queries[MHSI_QC_REL_AZ_GET_EVENT_ID_BY_E_HANDLE].query_string,
                        -1,
                        &prep_stmt,
                        NULL);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Preparation of "
                                 "MHSI_QC_STRING_QUERY_GET_STRING failed."
                                 "status: %d\n error message: %s\n",
                                 db_status, MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
                binds[0].value.integer = events[ii].e_handle_info.e_handle;

                binds[1].type = MHSI_QC_BIND_TYPE_INTEGER;
                binds[1].value.integer = search_time - db_slot->db_mgmt.start_date_time;

                status = MHSI_QC_BindValues(
                                    db_slot->db_handle,
                                    prep_stmt,
                                    2U,
                                    &binds[0]);
                if (status != MHSI_INT_STATUS_OK)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
                }
                else
                {
                    events[ii].event_id = 0U;

                    status = MHSI_QC_DB_ExecPrepStmt(
                                            prep_stmt,
                                            (void *)&(events[ii]),
                                            &events_found,
                                            f_mhsi_qc_rel_az_queries[MHSI_QC_REL_AZ_GET_EVENT_ID_BY_E_HANDLE].xCallBack);

                    if (MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                            status,
                                            MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    }
                }

                /**
                 * Finalise the Search prepared statement
                 */
                if(prep_stmt)
                {
                    db_status = DBENGINE_API_Finalize(prep_stmt);

                    if (DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                            db_status,
                                            MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                }

                if(0U == events_found)
                {
                    if(MHSI_INVALID_E_HANDLE != events[ii].e_handle_info.e_handle)
                    {
                        MHSI_QC_LOG_INFO1(("No Event Id found for e_handle %d", events[ii].e_handle_info.e_handle));
                        events[ii].e_handle_info.e_handle = MHSI_INVALID_E_HANDLE;
                    }
                }
                else
                {
                    MHSI_QC_LOG_INFO1(("Found event id for event [%d , %d]",
                                        events[ii].e_handle_info.e_handle,
                                        events[ii].event_id));
                    events[ii].e_handle_info.db_index = evt_file_index;
                }
            }

            if (MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_CloseDB(MHSI_INT_FILE_TYPE_EVENT,
                                                             db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_CloseDB failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }


    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_DecodeAndFilterBinxml
*******************************************************************************/
/*!
* @brief
*
* @param[] e_handle_info
* @param[] criteria
* @param[] parsed_params
* @param[] is_match
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_DecodeAndFilterBinxml(MHSI_QC_REL_AZ_E_HANDLE_INFO    *e_handle_info,
                                                            const MHSI_API_SEARCH_CRITERIA  *criteria,
                                                            MHSI_QC_IN_PARAM_INFO           *parsed_params,
                                                            bool                            *is_match)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_IN_PARAM_BAG_LIST param_bag_list;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_QC_CONTENT_SCHEMA_FIELDS *content_schema_fields = (MHSI_QC_CONTENT_SCHEMA_FIELDS*)e_handle_info->content_fields;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_DecodeAndFilterBinxml");
    MHSI_LOG_FN_ENTRY();

    param_bag_list.num_params = criteria->search_element.relative->num_of_params;
    param_bag_list.param_bags = criteria->search_element.relative->in_param_bag;
    param_bag_list.parsed_params = parsed_params;

    if(true == MHSI_QC_BinxmlFilter_IsBinxmlFilterSet(MHSI_QC_BINXML_FILTER_OBJECT_TYPE_CONTENT,
                                                      &param_bag_list))
    {
        if(NULL == e_handle_info->content_binxml_frag)
        {
            *is_match = false;
            MHSI_QC_LOG_INFO1(("Content Binxml fragment is NULL for e_handle %d. Skip event",
                              e_handle_info->e_handle));
        }
        else
        {
            /* ask for all content fields no matter what filter is set */
            content_schema_fields->required_fields =(MHSI_QC_CONT_SCHEMA_FIELD_DESCR|
                                                     MHSI_QC_CONT_SCHEMA_FIELD_GROUP|
                                                     MHSI_QC_CONT_SCHEMA_FIELD_FLAGS|
                                                     MHSI_QC_CONT_SCHEMA_FIELD_GENRE_RATING);

            binxml_param.schema_type    = MHSI_QC_XML_SCHEMA_TYPE_CONTENT;
            binxml_param.tag            = NULL;
            binxml_param.binxml_output.content_schema_output = content_schema_fields;


            if(MHSI_INT_STATUS_OK != MHSI_QC_DecodeBinXML((char*)e_handle_info->content_binxml_frag,
                                                          &binxml_param))
            {
                MHSI_QC_LOG_ERROR(("Decoding of Content BinXML FAILED."));
            }
            else if(MHSI_INT_STATUS_OK != MHSI_QC_BinxmlFilter_MatchFilters(
                                                    MHSI_QC_BINXML_FILTER_OBJECT_TYPE_CONTENT,
                                                    (void *)content_schema_fields,
                                                    &param_bag_list,
                                                    is_match))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_BinxmlFilter_MatchFilters FAILED."));
            }
            else
            {
                status = MHSI_INT_STATUS_OK;
                MHSI_QC_LOG_INFO1(("Binxml filters match %s for e_handle %d",
                                    (*is_match?"PASSED":"FAILED"),
                                    e_handle_info->e_handle));
            }
        }
    }
    else
    {
        MHSI_QC_LOG_INFO1(("No Content Binxml Filters set"));
        status = MHSI_INT_STATUS_OK;

        MHSI_QC_FREE(e_handle_info->content_fields);
        e_handle_info->content_fields = NULL;

        *is_match = true;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_ApplyBinxmlFilters
*******************************************************************************/
/*!
* @brief
*
* @param[] relative_data
* @param[in] temp_num_events
* @param[] temp_events
* @param[] num_filtered_events
* @param[] filtered_events
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_ApplyBinxmlFilters(MHSI_QC_SEARCH_RELATIVE_DATA  *relative_data,
                                                         uint32_t                       temp_num_events,
                                                         MHSI_QC_UNIQ_EVENTS           *temp_events,
                                                         uint32_t                      *num_filtered_events,
                                                         MHSI_QC_UNIQ_EVENTS           *filtered_events)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t ii = 0U;
    bool is_match = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_ApplyBinxmlFilters");
    MHSI_LOG_FN_ENTRY();

    *num_filtered_events = 0U;

    /* apply binxml decoding and filtering */
    for(ii = 0U; ii < temp_num_events; ii++)
    {
        is_match = false;

        temp_events[ii].e_handle_info.content_fields = MHSI_QC_MALLOC(sizeof(MHSI_QC_CONTENT_SCHEMA_FIELDS));

        if(NULL == temp_events[ii].e_handle_info.content_fields)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC FAILED for %d bytes",
                               sizeof(MHSI_QC_CONTENT_SCHEMA_FIELDS)));
            status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
            break;
        }
        else
        {
            memset(temp_events[ii].e_handle_info.content_fields,
                   0xFF,
                   sizeof(MHSI_QC_CONTENT_SCHEMA_FIELDS));

            if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_DecodeAndFilterBinxml(&(temp_events[ii].e_handle_info),
                                                                          relative_data->criteria,
                                                                          &relative_data->parsed_params,
                                                                          &is_match))
            {
                MHSI_QC_LOG_WARN(("MHSI_QC_REL_AZ_DecodeAndFilterBinxml() FAILED"));
                temp_events[ii].e_handle_info.e_handle = MHSI_INVALID_E_HANDLE;

                MHSI_QC_FREE(temp_events[ii].e_handle_info.content_fields);
                temp_events[ii].e_handle_info.content_fields = NULL;
            }
            else if(true == is_match)
            {
                /*for each valid e_handle copy to final buffer */
                (filtered_events)[*num_filtered_events].event_id = temp_events[ii].event_id;
                (filtered_events)[*num_filtered_events].e_handle_info.e_handle = temp_events[ii].e_handle_info.e_handle;
                (filtered_events)[*num_filtered_events].e_handle_info.db_index = temp_events[ii].e_handle_info.db_index;

#ifdef MHSI_QC_REL_AZ_CACHE_SCHEMA_FIELDS
                (filtered_events)[*num_filtered_events].e_handle_info.content_fields = temp_events[ii].e_handle_info.content_fields;
#endif
                (*num_filtered_events)++;
            }
            else
            {
                MHSI_QC_LOG_INFO1(("E_handle %d failed to match Binxml Filters",
                                   temp_events[ii].e_handle_info.e_handle));
                temp_events[ii].e_handle_info.e_handle = MHSI_INVALID_E_HANDLE;

                /* if match failed, no need to cache content fields.
                 * if not, cached data will be used while retreiving event details

                 * and freed later.
                 */
                MHSI_QC_FREE(temp_events[ii].e_handle_info.content_fields);
                temp_events[ii].e_handle_info.content_fields = NULL;
            }

#ifndef MHSI_QC_REL_AZ_CACHE_SCHEMA_FIELDS  /*note: this is a if-n-def */

            MHSI_QC_FREE(temp_events[ii].e_handle_info.content_fields);
            temp_events[ii].e_handle_info.content_fields = NULL;
#endif
        }

        MHSI_QC_FREE(temp_events[ii].e_handle_info.content_binxml_frag);
        temp_events[ii].e_handle_info.content_binxml_frag = NULL;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_FindEventsInAllSegments
*******************************************************************************/
/*!
* @brief     Find e_handles and event_ids that refer to the title from all segments.
*            Also perform filtering on binxml fields if necessary.
*
* @param[in] title_handle      The title handle.
* @param[in] num_segments      The number of segments to search for.
* @param[out] num_filt_events  The number of filtered events.
* @param[out] filt_events      Filtered event details.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_FindEventsInAllSegments(MHSI_QC_SEARCH_RELATIVE_DATA  *relative_data,
                                                              uint32_t               title_handle,
                                                              uint32_t               search_time,
                                                              uint32_t               num_segments,
                                                              uint32_t              *num_filt_events,
                                                              MHSI_QC_UNIQ_EVENTS  **filt_events)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t seg_indx;
    MHSI_QC_DB_SLOT *str_db_slot = NULL;
    uint32_t temp_num_events = 0U;
    MHSI_QC_UNIQ_EVENTS *temp_events = NULL;
    bool svc_db_attached = false;

    MHSI_QC_UNIQ_EVENTS *temp_filt_events = NULL;
    uint32_t num_temp_filt_events = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_FindEventsInAllSegments");
    MHSI_LOG_FN_ENTRY();

    for(seg_indx = 0U; seg_indx < num_segments; seg_indx++)
    {
        status = MHSI_INT_STATUS_OK;
        str_db_slot = NULL;
        temp_num_events = 0U;
        temp_filt_events = 0U;
        svc_db_attached = true;

        if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_OpenDBByIndex(MHSI_INT_FILE_TYPE_STRING,
                                                             seg_indx + 1U,
                                                             &str_db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_OpenDBByKey FAILED for seg_indx %d",seg_indx + 1U));
            svc_db_attached = false;
        }
        else if (MHSI_INT_STATUS_OK != MHSI_QC_REL_AttachIntermediateServicesDB(str_db_slot->db_handle))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AttachIntermediateServicesDB failed."));
        }
        else if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_GetEventCountForTitle(title_handle,
                                                                           str_db_slot,
                                                                           &temp_num_events))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_GetEventCountForTitle FAILED for title_handle %d",title_handle));
        }
        else
        {
            MHSI_QC_LOG_INFO1(("Found %d e_handles for title_handle %d in db_index %d",
                              temp_num_events, title_handle, seg_indx + 1U));

            if(0U == temp_num_events)
            {
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                temp_events = MHSI_QC_MALLOC((temp_num_events) * sizeof(temp_events[0]));

                if(NULL == temp_events)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC FAILED for %d bytes",
                                       (temp_num_events * sizeof(temp_events[0]))));
                    status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
                }
                else
                {
                    /*
                    * first get a list of e_handles into a temp buffer and then
                    * remove duplicates and copy unique e_handles to the output buffer.
                    */
                    memset(temp_events,
                           0,
                           (temp_num_events * sizeof(temp_events[0])));

                    if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_GetEventsForTitle(title_handle,
                                                                              str_db_slot,
                                                                              temp_events))
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_GetEventsForTitle FAILED for title_handle %d",
                                           title_handle));
                    }
                    else if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_GetEventIdsByEHandle(search_time,
                                                                                      str_db_slot->db_mgmt.file_index,
                                                                                      temp_num_events,
                                                                                      temp_events))
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_GetEventsForTitle FAILED"));
                    }
                    else
                    {
                        MHSI_QC_LOG_INFO1(("Found %d events for title_handle %d in db index %d",
                                           temp_num_events,title_handle, seg_indx + 1U));

                        if(0U == temp_num_events)
                        {
                            status = MHSI_INT_STATUS_OK;
                        }
                        else
                        {
                            temp_filt_events = MHSI_QC_MALLOC((temp_num_events) * sizeof(temp_filt_events[0]));

                            if(NULL == temp_filt_events)
                            {
                                MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC FAILED for %d bytes",
                                                   ((temp_num_events) * sizeof(temp_filt_events[0]))));
                                status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
                            }
                            else
                            {
                                num_temp_filt_events = 0U;

                                memset(temp_filt_events,
                                       0,
                                       (temp_num_events * sizeof(temp_filt_events[0])));

                                if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_ApplyBinxmlFilters(relative_data,
                                                                                           temp_num_events,
                                                                                           temp_events,
                                                                                           &num_temp_filt_events,
                                                                                           temp_filt_events))
                                {
                                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_ApplyBinxmlFilters FAILED"));
                                }
                                else
                                {
                                    MHSI_QC_LOG_INFO1(("Found %d events for title_handle %d in db index %d after filtering",
                                                      num_temp_filt_events, title_handle, seg_indx + 1U));

                                    if(0U == num_temp_filt_events)
                                    {
                                        status = MHSI_INT_STATUS_OK;
                                    }
                                    else
                                    {

                                        *filt_events = MHSI_QC_REALLOC(*filt_events,
                                                                      ((*num_filt_events) + num_temp_filt_events) * sizeof(temp_filt_events[0]));

                                        if(NULL == *filt_events)
                                        {
                                            MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC FAILED for %d bytes",
                                                               (((*num_filt_events) + num_temp_filt_events) * sizeof(temp_filt_events[0]))));
                                            status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
                                        }
                                        else
                                        {
                                            memcpy(&((*filt_events)[(*num_filt_events)]),
                                                   temp_filt_events,
                                                   (num_temp_filt_events * sizeof(temp_filt_events[0])));

                                            (*num_filt_events) += num_temp_filt_events;

                                            status = MHSI_INT_STATUS_OK;
                                        }
                                    }
                                }

                                MHSI_QC_FREE(temp_filt_events);
                            }
                        }
                    }

                    MHSI_QC_FREE(temp_events);
                }
            }
        }

        if(svc_db_attached)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_REL_DetachIntermediateServicesDB(str_db_slot->db_handle))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_DetachIntermediateServicesDB failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(str_db_slot)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_CloseDB(MHSI_INT_FILE_TYPE_STRING,
                                                             str_db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_CloseDB failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        MHSI_QC_LOG_INFO1(("Until now found %d filtered events",
                           (*num_filt_events)));

        if(MHSI_INT_STATUS_OK != status)
        {
            break;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}
/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetUniqueEventsByTitle
*******************************************************************************/
/*!
* @brief    Get unique e_handles for a given title handle.
*
* @param[in] title_handle       The title handle
* @param[in] search_time        The search start time.
* @param[out] num_uniq_events   Number of unique e_handles found
* @param[out] uniq_events       List of e_handles.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully and atleast
*            one e_handle was found.
*            MHSI_INT_STATUS_INFO_NOT_FOUND - The title handle is invalid.
*            MHSI_INT_STATUS_NOT_OK - No e_handles were found or some internal error.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetUniqueEventsByTitle(MHSI_QC_SEARCH_RELATIVE_DATA  *relative_data,
                                                             uint32_t                       num_segments,
                                                             uint32_t                       search_time,
                                                             uint32_t                       title_handle,
                                                             uint32_t                      *num_uniq_events,
                                                             MHSI_QC_REL_AZ_E_HANDLE_INFO **uniq_events)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_UNIQ_EVENTS *temp_filt_events = NULL;
    uint32_t num_temp_filt_events = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetUniqueEventsByTitle");
    MHSI_LOG_FN_ENTRY();

    if(0U == title_handle)
    {
        MHSI_QC_LOG_INFO1(("Title handle is 0. No need to get events"));
        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    }
    else
    {
        *uniq_events = NULL;
        *num_uniq_events = 0U;

        if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_FindEventsInAllSegments(relative_data,
                                                                        title_handle,
                                                                        search_time,
                                                                        num_segments,
                                                                        &num_temp_filt_events,
                                                                        &temp_filt_events))
        {
            MHSI_QC_LOG_WARN(("MHSI_QC_REL_AZ_FindEventsInAllSegments FAILED. Probably no results."));
            status = MHSI_INT_STATUS_OK;
        }
        else if(0U ==  num_temp_filt_events)
        {
            MHSI_QC_LOG_INFO1(("Found 0 filtered events for title handle %d",title_handle));
            status = MHSI_INT_STATUS_OK;
        }
        else
        {
            MHSI_QC_LOG_INFO1(("Found %d filtered events for title handle %d",
                               num_temp_filt_events,
                               title_handle));


            if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_RemoveDuplicateEvents(num_temp_filt_events,
                                                                          temp_filt_events,
                                                                          num_uniq_events,
                                                                          uniq_events))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_RemoveDuplicateEvents FAILED"));
            }
            else
            {
                status = MHSI_INT_STATUS_OK;
                MHSI_QC_LOG_INFO1(("Found %d unique events for title handle %d",
                                   *num_uniq_events, title_handle));
            }
        }

        MHSI_QC_FREE(temp_filt_events);
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetMatchingTitle
*******************************************************************************/
/*!
* @brief    Get the title matching the given criteria.
*
* @param[in] text_to_match        The text to match.
* @param[in] is_backwards         True for backwards traversal.
* @param[in] best_match           The current best match/title.
* @param[in] str_db_slot          The DB slot to query for.
* @param[out] title_info          The resulting title info.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_INFO_NOT_FOUND - Request executed successfully
*                                             but no better match was found.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetMatchingTitle(const char                *text_to_match,
                                                       bool                       is_backwards,
                                                       MHSI_QC_REL_AZ_BEST_MATCH *best_match,
                                                       MHSI_QC_DB_SLOT           *str_db_slot,
                                                       MHSI_QC_REL_AZ_TITLE_INFO *title_info)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    DBENGINE_API_Stmt *prep_stmt = NULL;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_QC_BIND binds[3];
    bool result_found = false;
    MHSI_QC_REL_AZ_QUERY_TYPES query_type;
    MHSI_QC_REL_AZ_TITLE_CB_INFO cb_info;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetMatchingTitle");
    MHSI_LOG_FN_ENTRY();

    query_type = (true == is_backwards)?
                 MHSI_QC_REL_AZ_GET_PREV_MATCH_TITLE :
                 MHSI_QC_REL_AZ_GET_NEXT_MATCH_TITLE ;

    MHSI_QC_LOG_INFO1(("Get %s matching title in DB",
                   (MHSI_QC_REL_AZ_GET_NEXT_MATCH_TITLE == query_type)?"NEXT":"PREV"));
    db_status = DBENGINE_API_Prepare(
                str_db_slot->db_handle,
                f_mhsi_qc_rel_az_queries[query_type].query_string,
                -1,
                &prep_stmt,
                NULL);

    if (DBENGINE_API_STATUS_OK != db_status)
    {
        MHSI_QC_LOG_ERROR(("Preparation of "
                         "MHSI_QC_REL_AZ_GET_PREV/NEXT_MATCH_TITLE failed."
                         "status: %d\n error message: %s\n",
                         db_status, MHSI_QC_DBErrorMsg(str_db_slot->db_handle)));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {

        binds[0].type = MHSI_QC_BIND_TYPE_STRING;
        binds[0].value.string = text_to_match;
        binds[0].length = (uint32_t)strlen(text_to_match);

        binds[1].type = MHSI_QC_BIND_TYPE_STRING;
        binds[1].value.string = title_info->title_string;
        binds[1].length = (uint32_t)strlen(title_info->title_string);

        binds[2].type = MHSI_QC_BIND_TYPE_UNSIGNED_INTEGER;
        binds[2].value.integer = title_info->title_handle;


        status = MHSI_QC_BindValues(
                            str_db_slot->db_handle,
                            prep_stmt,
                            3U,
                            &binds[0]);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
        }
        else
        {
            cb_info.title_info = title_info;
            cb_info.is_backwards = is_backwards;

            status = MHSI_QC_DB_ExecPrepStmt(prep_stmt,
                                             (void *)&cb_info,
                                             &result_found,
                                             f_mhsi_qc_rel_az_queries[query_type].xCallBack);

            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("Failed status: %d, %s",
                                    status,
                                    MHSI_QC_DBErrorMsg(str_db_slot->db_handle)));
            }
        }

        if(false == result_found)
        {
            MHSI_LOG_INFO1(("No %s match not found for title : %s",
                          (true == is_backwards)?"prev":"next",
                           best_match->title_info.title_string));

            title_info->title_handle = 0U;

            if(false == is_backwards)
            {
                (void)memset(&title_info->title_string[0],
                             0xFF,
                             10U);
                title_info->title_string[10]= 0;
            }
            else
            {
                title_info->title_string[0] = 1;
                title_info->title_string[1] = 0;
            }
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        }

        /**
         * Finalise the Search prepared statement
         */
        if(prep_stmt)
        {
            db_status = DBENGINE_API_Finalize(prep_stmt);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Failed status: %d, %s",
                                    db_status,
                                    MHSI_QC_DBErrorMsg(str_db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetNextTitleInSegment
*******************************************************************************/
/*!
* @brief    Get next best title from a segment.
*
* @param[in] text_to_match        The text to match.
* @param[in] is_backwards       True for backwards traversal.
* @param[in] best_match           The current best match/title.
* @param[in] segment_index      The segment in which to search.
* @param[out] title_info           The resulting next best title.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_INFO_NOT_FOUND - Request executed successfully
*                                             but no better match was found.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetNextTitleInSegment(const char                *text_to_match,
                                                            bool                       is_backwards,
                                                            MHSI_QC_REL_AZ_BEST_MATCH *best_match,
                                                            uint32_t                   segment_index,
                                                            MHSI_QC_REL_AZ_TITLE_INFO *title_info)
{
    MHSI_INT_STATUS status;
    MHSI_QC_DB_SLOT *db_slot = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetNextTitleInSegment");
    MHSI_LOG_FN_ENTRY();

    status = MHSI_QC_REL_AZ_OpenDBByIndex(MHSI_INT_FILE_TYPE_STRING,
                                          segment_index + 1U,
                                          &db_slot);

    if(MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_OpenDBByIndex FAILED : status = 0x%X",status));
    }
    else
    {
        status = MHSI_QC_REL_AZ_GetMatchingTitle(text_to_match,
                                                 is_backwards,
                                                 best_match,
                                                 db_slot,
                                                 title_info);

        if (MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_CloseDB(MHSI_INT_FILE_TYPE_STRING,
                                                         db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_CloseDB failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_UpdateBestMatch
*******************************************************************************/
/*!
* @brief    Find the best match title in the given set of titles according
*           to the given direction.
*
* @param[in] is_backwards       True for backwards traversal.
* @param[in] title_to_restore   Title to be restored in case a best match is not found.
* @param[in] cur_matches        Number of elements to find best match from.
* @param[out] best_match        The best match in the given direction.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Best match was found.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_UpdateBestMatch(bool                         is_backwards,
                                                      MHSI_QC_REL_AZ_TITLE_INFO    title_to_restore,
                                                      MHSI_QC_REL_AZ_CURR_MATCHES *cur_matches,
                                                      MHSI_QC_REL_AZ_BEST_MATCH   *best_match)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t ii;
    uint32_t max = 0;
    uint32_t min = 0;
    int32_t  diff_max = 0;
    int32_t  diff_min = 0;
    uint32_t best_match_offset = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_UpdateBestMatch");
    MHSI_LOG_FN_ENTRY();

     for(ii = 0; ii < cur_matches->num_cur_matches; ii++)
     {
        MHSI_QC_LOG_INFO1((" title[%d] = [ %d , %s ]",ii, cur_matches->titles[ii].title_handle,
                                                    cur_matches->titles[ii].title_string));
     }

    /* for() all titles where title_handle is vaild */
    for(ii = 1U; ii < cur_matches->num_cur_matches; ii++)
    {
        if((MHSI_INVALID_E_HANDLE != cur_matches->titles[ii].title_handle) &&
           (0U != cur_matches->titles[ii].title_string[0]))
        {
            diff_max = strncmp(cur_matches->titles[ii].title_string,
                               cur_matches->titles[max].title_string,
                               strlen(cur_matches->titles[max].title_string));

            diff_min = strncmp(cur_matches->titles[ii].title_string,
                               cur_matches->titles[min].title_string,
                               strlen(cur_matches->titles[min].title_string));

            max = (diff_max > 0) ? ii : max;
            min = (diff_min < 0) ? ii : min;
        }
    }

    best_match_offset = (true == is_backwards) ? max : min;

    if((MHSI_INVALID_E_HANDLE != cur_matches->titles[best_match_offset].title_handle) &&
       (0U != cur_matches->titles[best_match_offset].title_string[0]))
    {
        cur_matches->best_match_offset = best_match_offset;

        /* update best match */
        best_match->title_info = cur_matches->titles[best_match_offset];

        if(NULL != best_match->uniq_events)
        {
            for(ii = 0U; ii < best_match->num_uniq_events; ii++)
            {
                MHSI_QC_FREE(best_match->uniq_events[ii].content_fields);
                best_match->uniq_events[ii].content_fields = NULL;
            }
            MHSI_QC_FREE(best_match->uniq_events);
            best_match->uniq_events = NULL;
        }

        best_match->num_uniq_events = 0U;
        best_match->event_offset = -1;
        best_match->is_prev_direction_backward = is_backwards;
    }
    else
    {
        MHSI_QC_LOG_INFO1(("No best match found. Restore previous best match."));

        best_match->title_info = title_to_restore;
        cur_matches->titles[cur_matches->best_match_offset] = title_to_restore;

        status = MHSI_INT_STATUS_NOT_OK;
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetEventHandleInfo
*******************************************************************************/
/*!
* @brief    Gets e_handle at an offset in a list of e_handles.
*
* @param[in] e_handle_info      List of e_handles
* @param[in] e_handle_offset    Offset to retreive
* @param[out] e_handle          event handle
* @param[out] db_index          db index of the e_handle
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static void MHSI_QC_REL_AZ_GetEventHandleInfo(const MHSI_QC_REL_AZ_E_HANDLE_INFO *e_handle_info_list,
                                              int32_t                             e_handle_offset,
                                              MHSI_QC_REL_AZ_E_HANDLE_INFO       *e_handle_info)
{
    memcpy(e_handle_info,
           &(e_handle_info_list[e_handle_offset]),
           sizeof(MHSI_QC_REL_AZ_E_HANDLE_INFO));
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetNextEvent
*******************************************************************************/
/*!
* @brief   Gets next event handle for a "best match" title in the given direction
*
* @param[in,out] best_match         The best match" title info.
* @param[in] is_backwards     True for backwards traversal.
* @param[out] e_handle           event handle
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetNextEvent(MHSI_QC_REL_AZ_BEST_MATCH    *best_match,
                                                   bool                          is_backwards,
                                                   MHSI_QC_REL_AZ_E_HANDLE_INFO *e_handle_info)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetNextEvent");
    MHSI_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("Get next event: is_backwards = %d",is_backwards));


    if(true == is_backwards)
    {
        if(best_match->event_offset > -1)
        {
            best_match->event_offset--;
        }
    }
    else
    {
        if(best_match->event_offset < (int)best_match->num_uniq_events)
        {
            best_match->event_offset++;
        }
    }

    if((best_match->event_offset > -1)&&
       (best_match->event_offset < (int)best_match->num_uniq_events))
    {
        MHSI_QC_REL_AZ_GetEventHandleInfo(best_match->uniq_events,
                                          best_match->event_offset,
                                          e_handle_info);
#ifdef MHSI_QC_REL_AZ_CACHE_SCHEMA_FIELDS

        /*since all data including pointers have been copied, clear pointers */
        MHSI_QC_REL_AZ_CLEAR_CACHED_PTRS(best_match->uniq_events,
                                         best_match->event_offset);
#endif

        best_match->is_prev_direction_backward = is_backwards;
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_InitialisePosition
*******************************************************************************/
/*!
* @brief     Initialise a position pointer for a given direction.
*
* @param[in,out] position     Position to initialise.
* @param[in] is_backwards     True for backwards traversal.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_InitialisePosition(MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *position,
                                                         bool                                  is_backwards)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t ii = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_InitialisePosition");
    MHSI_LOG_FN_ENTRY();

    /* reset cur position to start and reset event_offset etc fields to 0 */

    if(NULL != position->best_match.uniq_events)
    {
        for(ii = 0U; ii < position->best_match.num_uniq_events; ii++)
        {
            (void)MHSI_QC_FREE(position->best_match.uniq_events[ii].content_fields);
            position->best_match.uniq_events[ii].content_fields = NULL;
        }

        MHSI_QC_FREE(position->best_match.uniq_events);
        position->best_match.uniq_events = NULL;
    }

    /* set the best match to all 0s.*/
    (void)memset(&(position->best_match),
                 0,
                 sizeof(position->best_match));

    /* do not reset the num_cur_matches, reset rest of the fields in cur_matches*/
    position->cur_matches.best_match_offset = 0U;

    if(NULL != position->cur_matches.titles)
    {
        MHSI_QC_FREE(position->cur_matches.titles);
        position->cur_matches.titles = NULL;
    }

    if(0U != position->cur_matches.num_cur_matches)
    {
        position->cur_matches.titles = MHSI_QC_MALLOC(sizeof(MHSI_QC_REL_AZ_TITLE_INFO) *
                                                      position->cur_matches.num_cur_matches);
    }

    if((NULL == position->cur_matches.titles) &&
       (0U != position->cur_matches.num_cur_matches))
    {
        MHSI_QC_LOG_ERROR(("Malloc Failed for %d bytes",
                           (sizeof(MHSI_QC_REL_AZ_TITLE_INFO) * position->cur_matches.num_cur_matches)));
        status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
    }
    else
    {
        (void)memset(position->cur_matches.titles,
                     0,
                     sizeof(position->cur_matches.titles[0]) * position->cur_matches.num_cur_matches);

        if(true == is_backwards)
        {
            /* set prev direction opposite to current direction so that titles match is retreived from all segments */
            position->best_match.is_prev_direction_backward = false;

            /* set the best match title to all 0xFFs except the last NUL terminator.*/
            (void)memset(position->best_match.title_info.title_string,
                         0xFF,
                         (10U));
            position->best_match.title_info.title_string[10U] = 0;

            for(ii = 0U; ii < position->cur_matches.num_cur_matches; ii++)
            {
                (void)memset(position->cur_matches.titles[ii].title_string,
                         0xFF,
                         (10U));
                position->cur_matches.titles[ii].title_string[10U] = 0;
            }
        }
        else
        {
            /* set prev direction opposite to current direction so that titles match is retreived from all segments */
            position->best_match.is_prev_direction_backward = true;

            position->best_match.title_info.title_string[0] = 1;
            position->best_match.title_info.title_string[1] = 0;

            for(ii = 0U; ii < position->cur_matches.num_cur_matches; ii++)
            {
                position->cur_matches.titles[ii].title_string[0] = 1;
                position->cur_matches.titles[ii].title_string[1] = 0;
            }

        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_DestroyPosition
*******************************************************************************/
/*!
* @brief    Destroys a position pointer.
*
* @param[in,out] position     Position to destroy.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_DestroyPosition(MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *position)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t ii;
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_DestroyPosition");
    MHSI_LOG_FN_ENTRY();

    if(NULL != position->best_match.uniq_events)
    {
        for(ii = 0U; ii < position->best_match.num_uniq_events; ii++)
        {
            MHSI_QC_FREE(position->best_match.uniq_events[ii].content_fields);
            position->best_match.uniq_events[ii].content_fields = NULL;

            MHSI_QC_FREE(position->best_match.uniq_events[ii].content_binxml_frag);
            position->best_match.uniq_events[ii].content_binxml_frag = NULL;
        }

        MHSI_QC_FREE(position->best_match.uniq_events);
        position->best_match.uniq_events = NULL;
        position->best_match.num_uniq_events = 0U;
    }

    if(NULL != position->cur_matches.titles)
    {
        MHSI_QC_FREE(position->cur_matches.titles);
        position->cur_matches.titles = NULL;
        position->cur_matches.num_cur_matches = 0U;
    }

    memset(position,
          0,
          sizeof(MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ));

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

static void MHSI_QC_REL_AZ_DestroyTempElementsOnly(const MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *position)
{
    uint32_t ii;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_DestroyTempElementsOnly");
    MHSI_LOG_FN_ENTRY();

    if(NULL != position->best_match.uniq_events)
    {
        for(ii = 0U; ii < position->best_match.num_uniq_events; ii++)
        {
            MHSI_QC_FREE(position->best_match.uniq_events[ii].content_binxml_frag);
            position->best_match.uniq_events[ii].content_binxml_frag = NULL;

            MHSI_QC_FREE(position->best_match.uniq_events[ii].content_fields);
            position->best_match.uniq_events[ii].content_fields = NULL;
        }
    }

}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_CompensatePosition
*******************************************************************************/
/*!
* @brief    Adjust list position when we jump to start or end.
*
* @param[in] origin     Indicates beginning or end
* @param[in,out] position     Position to adjust.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static void MHSI_QC_REL_AZ_CompensatePosition(MHSI_API_ORIGIN                       origin,
                                              MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *position)
{
    switch(origin)
    {
        case MHSI_API_ORIGIN_BEGINNING:
        {
            position->best_match.event_offset = -1;
        }
        break;

        case MHSI_API_ORIGIN_END:
        {
            position->best_match.event_offset = position->best_match.num_uniq_events;
        }
        break;

        default:
            break;
    }
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_CopyPosition
*******************************************************************************/
/*!
* @brief    Copies between two 'position' pointers.
*
* @param[in] in_position      The pointer to be copied from.
* @param[out] out_position     The pointer to eb copied to.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE - No memory.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_CopyPosition(const MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *in_position,
                                                   MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ       *out_position)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_CopyPosition");
    MHSI_LOG_FN_ENTRY();

    /* assign position, but not all members will be assigned since some of them are pointers */
    (*out_position) = (*in_position);

    out_position->best_match.uniq_events = NULL;
    /* now copy data in pointer members */
    if(0U != in_position->best_match.num_uniq_events)
    {
        out_position->best_match.uniq_events = MHSI_QC_MALLOC(sizeof(in_position->best_match.uniq_events[0]) *
                                                                 in_position->best_match.num_uniq_events);
    }

    if((NULL == out_position->best_match.uniq_events) &&
       (0U != in_position->best_match.num_uniq_events))
    {
        MHSI_QC_LOG_ERROR(("Malloc FAILED for %d bytes",
            (sizeof(in_position->best_match.uniq_events[0]) * in_position->best_match.num_uniq_events)));

        out_position->best_match.num_uniq_events = 0U;
        status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
    }
    else
    {
        memcpy(out_position->best_match.uniq_events,
               in_position->best_match.uniq_events,
               (sizeof(in_position->best_match.uniq_events[0]) * in_position->best_match.num_uniq_events));

        out_position->cur_matches.titles = NULL;
        out_position->cur_matches.titles = MHSI_QC_MALLOC(sizeof(in_position->cur_matches.titles[0]) *
                                                             in_position->cur_matches.num_cur_matches);

        if(NULL == out_position->cur_matches.titles)
        {
            MHSI_QC_LOG_ERROR(("Malloc FAILED for %d bytes",
                (sizeof(in_position->cur_matches.titles[0]) * in_position->cur_matches.num_cur_matches)));

            out_position->cur_matches.num_cur_matches = 0U;
            status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
        }
        else
        {
            out_position->cur_matches.num_cur_matches = in_position->cur_matches.num_cur_matches;

            memcpy(out_position->cur_matches.titles,
                   in_position->cur_matches.titles,
                   (sizeof(in_position->cur_matches.titles[0]) * in_position->cur_matches.num_cur_matches));
        }
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_SetLastResultPosition
*******************************************************************************/
/*!
* @brief    Reset the position of the "last result" after a move/get results
*           is performed so that the next GetResults() can begin from there.
*
* @param[in] position              Current position in list
* @param[in] is_end_of_results   Indicates if we have reached end of results
* @param[out] last_result_pos       The position from where results will be retreived.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE - No memory.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_SetLastResultPosition(const MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *position,
                                                            bool                                        is_end_of_results,
                                                            MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ       *last_result_pos)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_SetLastResultPosition");
    MHSI_LOG_FN_ENTRY();

    /* reset last_result_pos */
    MHSI_QC_REL_AZ_DestroyPosition(last_result_pos);

    /* Free temporory data sucn as cached content and event binxml data */
    MHSI_QC_REL_AZ_DestroyTempElementsOnly(position);

    /* copy position */
    status = MHSI_QC_REL_AZ_CopyPosition(position,
                                         last_result_pos);

    if(MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_CopyPosition Failed. status 0x%X",status));
    }
    else
    {
        last_result_pos->is_end_of_results = false;

        /* override previous direction to forward. */
        last_result_pos->best_match.is_prev_direction_backward = false;

        /* set result event offset to one previous than where it is. */
        if(position->best_match.event_offset > (-1))
        {
            last_result_pos->best_match.event_offset = position->best_match.event_offset - 1;

            if(last_result_pos->best_match.event_offset > -1)
            {
                if(true == position->best_match.is_prev_direction_backward)
                {
                    /*if the best match offset was set to last event, decrement it */
                    last_result_pos->best_match.event_offset--;
                }
                else
                {
                    if(true == is_end_of_results)
                    {
                        /*
                         * if end of results was reached during forwards jump,
                         * decrement the event_offset so that a GetResult() gets the last result.
                         */
                        last_result_pos->best_match.event_offset--;
                    }
                }
            }
        }
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetNextBestMatch
*******************************************************************************/
/*!
* @brief        Get the next best title that matches the given text in the
*               required direction.
*               Also get unique e_handles belonging to the title.
*
* @param[in]     text_to_match              The text to match for the search.
* @param[in]     search_time                The search start time.
* @param[in,out] cur_position               The current position in the list from which
* @param[in]     is_backwards               Indicates if we are moving backwards.
* @param[in]     is_prev_jump_backwards     Indicates if the previous move was in backwards.
* @param[out]    title_not_found            Indicates if a next matching title in the given
*                                           direction was not found.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_INFO_NOT_FOUND - Request executed successfully and
*                                             next best title was not found.
*            MHSI_INT_STATUS_NOT_OK - If no events were found for the title or
*                                     some other internal error.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetNextBestMatch(MHSI_QC_SEARCH_RELATIVE_DATA         *relative_data,
                                                       const char                           *text_to_match,
                                                       uint32_t                              search_time,
                                                       MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *cur_position,
                                                       bool                                  is_backwards,
                                                       bool                                  is_prev_jump_backwards,
                                                       bool                                  *title_not_found)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t        ii;
    MHSI_QC_REL_AZ_TITLE_INFO temp_title_info;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetNextBestMatch");
    MHSI_LOG_FN_ENTRY();

    if(is_prev_jump_backwards != is_backwards)
    {
        temp_title_info = cur_position->cur_matches.titles[cur_position->cur_matches.best_match_offset];

        /* change in direction, get prev/next titles for all segments. */
        MHSI_QC_LOG_INFO1(("Change in direction. Get titles for all segments"));
        for(ii = 0U; ii < cur_position->cur_matches.num_cur_matches; ii++)
        {
            MHSI_QC_LOG_INFO1(("Get next title for segment %d", ii));
            status = MHSI_QC_REL_AZ_GetNextTitleInSegment(text_to_match,
                                                          is_backwards,
                                                          &(cur_position->best_match),
                                                          ii,
                                                          &(cur_position->cur_matches.titles[ii]));
            if(MHSI_INT_STATUS_OK != status)
            {
                *title_not_found = true;
                MHSI_QC_LOG_INFO1(("MHSI_QC_REL_AZ_GetNextTitleInSegment FAILED for segment %d, status 0x%x",
                                  ii,
                                  status));
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            }
        }
    }
    else
    {
        temp_title_info = cur_position->cur_matches.titles[cur_position->cur_matches.best_match_offset];

        /*
        * same as previous direction, get prev/next title only for one segment.
        * i.e. to replace the current best match
        */
        status = MHSI_QC_REL_AZ_GetNextTitleInSegment(
                                  text_to_match,
                                  is_backwards,
                                  &(cur_position->best_match),
                                  cur_position->cur_matches.best_match_offset,
                                  &(cur_position->cur_matches.titles[cur_position->cur_matches.best_match_offset]));

        if(MHSI_INT_STATUS_OK != status)
        {
            *title_not_found = true;
            MHSI_QC_LOG_INFO1(("MHSI_QC_REL_AZ_GetNextTitleInSegment FAILED for segment %d, status 0x%x",
                              cur_position->cur_matches.best_match_offset,
                              status));
        }
    }


    if((MHSI_INT_STATUS_OK == status) ||
       (MHSI_INT_STATUS_INFO_NOT_FOUND == status))
    {
        /* update best match*/
        if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_UpdateBestMatch(is_backwards,
                                                                temp_title_info,
                                                                &(cur_position->cur_matches),
                                                                &(cur_position->best_match)))
        {
            MHSI_QC_LOG_INFO1(("MHSI_QC_REL_AZ_UpdateBestMatch FAILED. Probably reached end of results"));
        }
        else
        {
            /* we've found the best match, now go ahead and find e_handles for this match. */
            if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_GetUniqueEventsByTitle(
                                                           relative_data,
                                                           cur_position->cur_matches.num_cur_matches,
                                                           search_time,
                                                           cur_position->best_match.title_info.title_handle,
                                                           &(cur_position->best_match.num_uniq_events),
                                                           &(cur_position->best_match.uniq_events)))
            {
                MHSI_QC_LOG_WARN(("MHSI_QC_REL_AZ_GetUniqueEventsByTitle FAILED for title_handle %d",
                                   cur_position->best_match.title_info.title_handle));
                if(MHSI_INT_STATUS_INFO_NOT_FOUND != status)
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MHSI_INT_STATUS_OK;
                MHSI_QC_LOG_INFO1(("Best match and unique events found."));

                /* update the current event's offset in the array of e_handles for this title. */
                cur_position->best_match.event_offset = (true == is_backwards)?
                                                        (int)(cur_position->best_match.num_uniq_events):
                                                        (-1);
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_CheckResultsRetreived
*******************************************************************************/
/*!
* @brief    This function tries to optimise a forward jump by comparing the
*           last retreived result position to the current position.
*
* @param[in,out] cur_position           The current position in the list from which
* @param[in] is_backwards               Indicates if we are moving backwards.
* @param[in] in_max_num_events          The number of events to move.
* @param[out] max_num_events            The actual number of results to move.
* @param[out] num_events_jumped         The number of events already moved.
*
*******************************************************************************/
static void MHSI_QC_REL_AZ_CheckResultsRetreived(const MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *cur_position,
                                                 bool                                        is_backwards,
                                                 uint32_t                                    in_max_num_events,
                                                 uint32_t                                   *max_num_events,
                                                 uint32_t                                   *num_events_jumped)
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_CheckResultsRetreived");
    MHSI_LOG_FN_ENTRY();

    if((false == is_backwards) &&
       (cur_position->last_result_offset <= (in_max_num_events)) &&
       (cur_position->last_result_offset > 0U))
    {
        MHSI_QC_LOG_INFO1(("Already jumped %d out of %d",cur_position->last_result_offset, in_max_num_events));
        (*num_events_jumped) = cur_position->last_result_offset ;
        *max_num_events = in_max_num_events - (*num_events_jumped);
    }

    MHSI_QC_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetEventBlock
*******************************************************************************/
/*!
* @brief This function gets the required number of e_handles from the given position.
*        This is used for both a Move() and GetResults().
*        All parameters passed should be properly initialised by the caller function.
*
* @param[in] text_to_match              The text to match for the search.
* @param[in] search_time                The search start time.
* @param[in,out] cur_position           The current position in the list from which
*                                       events are retreived.
* @param[in] is_backwards               Indicates if we are moving backwards.
* @param[in] is_prev_jump_backwards     Indicates if the previous move was in backwards.
* @param[in] max_num_events             The number of results to get.
* @param[out] e_handles                 Array to store e_handles.
* @param[out] num_events                Actual number of events retreived.
* @param[out] is_end_of_results         Indicates if we've reached end of results in
*                                       either direction.
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully and atleast
*            one event was found.
*            MHSI_INT_STATUS_INFO_NOT_FOUND - Request executed successfully and
*            no event was found.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetEventBlock(MHSI_QC_SEARCH_RELATIVE_DATA         *relative_data,
                                                    const char                           *text_to_match,
                                                    uint32_t                              search_time,
                                                    MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *cur_position,
                                                    bool                                  is_backwards,
                                                    bool                                  is_prev_jump_backwards,
                                                    uint32_t                              max_num_events,
                                                    MHSI_QC_REL_AZ_E_HANDLE_INFO         *e_handles,
                                                    uint32_t                             *num_events,
                                                    bool                                 *is_end_of_results)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_REL_AZ_E_HANDLE_INFO e_handle_info;
    bool exit_from_loop = false;
    bool first_time = false;
    bool title_not_found = false;
    uint32_t in_num_events = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetEventBlock");
    MHSI_LOG_FN_ENTRY();

    in_num_events = (*num_events);

    do
    {
        /*
        * Get next e_handle for the best match title.
        * If no more e_handles are available, get next best match title.
        */
        memset(&e_handle_info, 0 , sizeof(e_handle_info));
        e_handle_info.e_handle = MHSI_INVALID_E_HANDLE;

        MHSI_QC_REL_AZ_GetNextEvent(&(cur_position->best_match),
                                    is_backwards,
                                    &e_handle_info);

        if(MHSI_INVALID_E_HANDLE != e_handle_info.e_handle)
        {
            if(NULL != e_handles)
            {
                MHSI_QC_LOG_INFO1(("Found e_handle %d at db_inex %d",
                                  e_handle_info.e_handle,
                                  e_handle_info.db_index));
                /* This is not a jump operation, but a GetResults() operation.
                 * Hence, save e_handles.
                 */
                 memcpy(&(e_handles[*num_events]),
                        &e_handle_info,
                        sizeof(e_handle_info));
            }
#ifdef MHSI_QC_REL_AZ_CACHE_SCHEMA_FIELDS

            else
            {
                /* since this e_handle data will not be used for extracting events,
                 * we have to free its pointers now.
                 */
                MHSI_QC_REL_AZ_FREE_CACHED_PTRS((&e_handle_info), 0U);
            }
#endif
            (*num_events)++;

            if(max_num_events <= *num_events)
            {
                exit_from_loop = true;
            }
        }
        else
        {
            MHSI_QC_LOG_INFO1(("No more events matching current title! Find next title."));

            mhsi_rel_az_prnt_pos(cur_position);

            status = MHSI_QC_REL_AZ_GetNextBestMatch(relative_data,
                                                     text_to_match,
                                                     search_time,
                                                     cur_position,
                                                     is_backwards,
                                                     is_prev_jump_backwards,
                                                     &title_not_found);
            /*
             * only for the first time signal a direction change (if any),
             * else don't signal a direction change.
             */
            if(false == first_time)
            {
                first_time = true;
                is_prev_jump_backwards = cur_position->best_match.is_prev_direction_backward;
            }

            if(MHSI_INT_STATUS_OK != status)
            {
                if(true == title_not_found)
                {
                    /*
                    * if next best match title  is not found,
                    * it means we've reached end of results.
                    */
                    status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                }
                else
                {
                    MHSI_QC_LOG_WARN(("MHSI_QC_REL_AZ_GetNextBestMatch FAILED status 0x%X",status));
                }

                if(MHSI_INT_STATUS_INFO_NOT_FOUND == status)
                {
                    exit_from_loop = true;
                }
            }
        }
    }while(false == exit_from_loop);

    if(MHSI_INT_STATUS_INFO_NOT_FOUND == status)
    {
        MHSI_QC_LOG_INFO1(("Reached end of results"));

        *is_end_of_results = true;

        /* If atleast one event was found, we're fine. */
        if(in_num_events != (*num_events))
        {
            status = MHSI_INT_STATUS_OK;
        }
    }

    MHSI_QC_LOG_INFO1(("Total %d events found",((*num_events) - in_num_events)));

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_PopulateEventDetails
*******************************************************************************/
/*!
* @brief    Populates event details as requested in a GetResults().
*
* @param[in] num_events         Number of events
* @param[] e_handles            E-handles of events
* @param[] rel_search_criteria  search data
* @param[] get_criteria         Details of event fields required.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_PopulateEventDetails(uint32_t                                      num_events,
                                                           const MHSI_QC_REL_AZ_E_HANDLE_INFO           *e_handles,
                                                           const MHSI_API_SEARCH_RELATIVE               *rel_search_criteria,
                                                           const MHSI_API_SEARCH_GET_RESULT_BY_RELATIVE *get_criteria)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_COMPLETE_EVENT_REQUEST request;
    MHSI_API_INPUT_EVENT_EX event_criteria;
    MHSI_QC_DB_SLOT *evt_slot = NULL;
    uint32_t result_offset;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_PopulateEventDetails");
    MHSI_LOG_FN_ENTRY();


    for(result_offset = 0U; result_offset < num_events; result_offset++)
    {

        MHSI_QC_LOG_INFO1(("Get event details of e_handle %d in db_index %d",
                          e_handles[result_offset].e_handle,
                          e_handles[result_offset].db_index));

        if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_OpenDBByIndex(MHSI_INT_FILE_TYPE_EVENT,
                                                              e_handles[result_offset].db_index,
                                                              &evt_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_OpenDBByIndex FAILED for e_handle %d",
                               e_handles[result_offset].e_handle));
        }
        else
        {
            request.e_handle       = e_handles[result_offset].e_handle;
            request.seg_start_time = evt_slot->db_mgmt.start_date_time;
            request.seg_end_time   = evt_slot->db_mgmt.end_date_time;
            request.search_session = NULL;
            request.event_schema_fields = NULL;
            request.content_schema_fields = e_handles[result_offset].content_fields;

            /* event_criteria.num_of_results must be set to the number of results
               requested for the search. It is used internally for memory management by
               MHSI_QC_RetrieveRequisiteEventInfo() */
            event_criteria.request_fields = get_criteria->request_fields;
            event_criteria.in_param_bag   = rel_search_criteria->in_param_bag;
            event_criteria.num_of_params  = rel_search_criteria->num_of_params;
            event_criteria.num_of_results = (uint16_t)get_criteria->no_of_elements;
            event_criteria.start_offset   = 0U;
            event_criteria.memory_chunk   = get_criteria->memory_chunk;
            event_criteria.memory_size    = get_criteria->memory_size;

            /*
             * Get all required event information for this e-handle.
             */
             status = MHSI_QC_RetrieveRequisiteEventInfo(&request,
                                                        &event_criteria,
                                                        result_offset,
                                                        RETRIEVE_EVENT_DB_READ_STATE,
                                                        evt_slot);
            if (status == MHSI_INT_STATUS_INFO_NOT_FOUND)
            {
                MHSI_QC_LOG_INFO1(("MHSI_QC_RetrieveRequisiteEventInfo discarded result!"));
                status = MHSI_INT_STATUS_OK;
            }
            else if (status == MHSI_INT_STATUS_OK)
            {
                MHSI_QC_LOG_INFO1(("Relative search found match - e-handle 0x%08X (s-handle %u, end time %u), in segment %u - %u",
                                    e_handles[result_offset].e_handle,
                                    e_handles[result_offset].e_handle >> SERVICE_HDL_INDEX_SHIFT,
                                    (e_handles[result_offset].e_handle & END_TIME_MASK) + request.seg_start_time,
                                    request.seg_start_time,
                                    request.seg_end_time));
            }
            else
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_QC_LOG_ERROR(("MHSI_QC_RetrieveRequisiteEventInfo failed for e_handle %d",
                                   e_handles[result_offset].e_handle));
            }

            if (MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_CloseDB(MHSI_INT_FILE_TYPE_EVENT,
                                                             evt_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_CloseDB failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_GetNumSegments
*******************************************************************************/
/*!
* @brief    Gets the number of event segments collected.
*
* @param[out] num_segments  The number of segments.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_REL_AZ_GetNumSegments(uint32_t *num_segments)
{
    uint32_t db_index = 0U;
    MHSI_QC_DB_SLOT *evt_slot = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_GetNumSegments");
    MHSI_LOG_FN_ENTRY();

    while(1)
    {
        if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_OpenDBByIndex(MHSI_INT_FILE_TYPE_EVENT,
                                                              db_index + 1U,
                                                              &evt_slot))
        {
            MHSI_QC_LOG_INFO1(("MHSI_QC_REL_AZ_OpenDBByIndex failed for index %d",db_index + 1U));
            *num_segments = db_index;
            break;
        }
        else
        {
            db_index++;
            (void)MHSI_QC_REL_AZ_CloseDB(MHSI_INT_FILE_TYPE_EVENT,
                                         evt_slot);
            evt_slot = NULL;
        }
    }
    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return MHSI_INT_STATUS_OK;
}



/******************************************************************************
##############################################################
#                               PUBLIC FUNCTIONS                              #
##############################################################
******************************************************************************/

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_JumpToStart
*******************************************************************************/
/*!
* @brief    Jump to the beginning of result list.
*
* @param[in] relative_data      Search data
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_JumpToStart(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *cur_position = &(relative_data->position.text_az);
    char            text_to_match[MHSI_MAX_EVT_DESCR_LEN] = {0};
    bool            is_end_of_results = false;
    uint32_t        num_events = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_JumpToStart");
    MHSI_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("Jumping to BEGINNING of search results"));

    /* reset cur position to start and reset event_offset etc fields to 0 */
    MHSI_QC_REL_AZ_InitialisePosition(cur_position,
                                      false);

    status = MHSI_QC_REL_AZ_ExtractMatchText(relative_data,
                                             text_to_match);
    if (MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_ExtractMatchText FAILED"));
    }
    else
    {
        mhsi_rel_az_prnt_pos(cur_position);

        status = MHSI_QC_REL_AZ_GetEventBlock(relative_data,
                                              text_to_match,
                                              relative_data->search_time,
                                              cur_position,
                                              false,
                                              true,
                                              1U,
                                              NULL,
                                              &num_events,
                                              &is_end_of_results);
        if(MHSI_INT_STATUS_OK != status)
        {
            if(MHSI_INT_STATUS_INFO_NOT_FOUND != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_GetEventBlock FAILED"));
            }
        }

        if(MHSI_INT_STATUS_OK == status)
        {
            /* Set last_result_pos to position */
            MHSI_QC_LOG_WARN(("Moved %d results from start",
                      num_events));

            (void)MHSI_QC_REL_AZ_SetLastResultPosition(&(relative_data->position.text_az),
                                                       is_end_of_results,
                                                       &(relative_data->last_result_pos.text_az));

            /* Reset current position to compensate for the 1 additional move. */
            MHSI_QC_REL_AZ_CompensatePosition(MHSI_API_ORIGIN_BEGINNING,
                                              &(relative_data->position.text_az));

            cur_position->is_end_of_results = true;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_JumpToEnd
*******************************************************************************/
/*!
* @brief    Jump to the end of result list.
*
* @param[in] relative_data      Search data
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_JumpToEnd(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data)
{
    MHSI_INT_STATUS status;
    MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *cur_position = &(relative_data->position.text_az);
    char            text_to_match[MHSI_MAX_EVT_DESCR_LEN] = {0};
    bool            is_end_of_results = false;
    uint32_t        num_events = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_JumpToEnd");
    MHSI_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("Jumping to END of search results"));

    /* reset cur position to end and reset event_offset etc fields to 0 */
    MHSI_QC_REL_AZ_InitialisePosition(cur_position,
                                      true);

    status = MHSI_QC_REL_AZ_ExtractMatchText(relative_data,
                                             text_to_match);
    if (MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_ExtractMatchText FAILED"));
    }
    else
    {
        mhsi_rel_az_prnt_pos(cur_position);


        status = MHSI_QC_REL_AZ_GetEventBlock(relative_data,
                                              text_to_match,
                                              relative_data->search_time,
                                              cur_position,
                                              true,
                                              false,
                                              1U,
                                              NULL,
                                              &num_events,
                                              &is_end_of_results);
        if(MHSI_INT_STATUS_OK != status)
        {
            if(MHSI_INT_STATUS_INFO_NOT_FOUND != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_GetEventBlock FAILED"));
            }
        }

        if(MHSI_INT_STATUS_OK == status)
        {
            /* Set last_result_pos to position */
            MHSI_QC_LOG_WARN(("Moved %d results from end",
                      num_events));

            (void)MHSI_QC_REL_AZ_SetLastResultPosition(&(relative_data->position.text_az),
                                                       false,
                                                       &(relative_data->last_result_pos.text_az));

            /* Reset current position to compensate for the 1 additional move. */
            MHSI_QC_REL_AZ_CompensatePosition(MHSI_API_ORIGIN_END,
                                              &(relative_data->position.text_az));

            cur_position->is_end_of_results = true;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_JumpFromCurrent
*******************************************************************************/
/*!
* @brief    This is a generic function used fof both Move() and GetResults()
*           from current position.
*           It initialises parameters and performs the required steps based
*           on the type of operation.
*
* @param[in] relative_data      Search data
* @param[in,out] move_position  Move by position data
* @param[in,out] num_results    number of results needed in case of a GetResults().
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_JumpFromCurrent(MHSI_QC_SEARCH_RELATIVE_DATA          *relative_data,
                                               const MHSI_API_RELATIVE_MOVE_POSITION *move_position,
                                               uint32_t                              *num_results)
{
    MHSI_INT_STATUS                     status = MHSI_INT_STATUS_OK;
    MHSI_QC_REL_AZ_E_HANDLE_INFO        *e_handles = NULL;
    MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *position = NULL;
    uint32_t                            max_num_events = 0U;
    uint32_t                            temp_max_num_events = 0U;
    uint32_t                            num_events = 0U;
    uint32_t                            ii;
    char                                text_to_match[MHSI_MAX_EVT_DESCR_LEN] = {0};
    bool                                is_prev_jump_backwards = false;
    bool                                is_end_of_results = false;
    bool                                is_backwards = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_JumpFromCurrent");
    MHSI_LOG_FN_ENTRY();

    if(NULL != move_position)
    {
        MHSI_QC_LOG_INFO1(("Jumping to OFFSET %d from current",move_position->offset));

        is_backwards = (move_position->offset < 0) ? true : false;
        max_num_events = abs(move_position->offset);

        /* use the position member to move */
        position = &(relative_data->position.text_az);

        /*
        * If we need to jump from start or end, we need to jump one additional event to point
        * to the correct event.
        */
        max_num_events = (position->is_end_of_results) ? max_num_events + 1U : max_num_events;

        mhsi_rel_az_prnt_pos(position);

#ifdef MHSI_QC_REL_AZ_OPTIMIZE_FWD_JUMP
        /*
        * Check if we have already retreived a few results as part of the previous GetResults().
        * If yes, retreive only the remaining few results as part of the fwd jump.
        */
        temp_max_num_events = (position->is_end_of_results) ? max_num_events - 1U: max_num_events;
        MHSI_QC_REL_AZ_CheckResultsRetreived(position,
                                            is_backwards,
                                            temp_max_num_events,
                                            &max_num_events,
                                            &num_events);
        if(0 != num_events)
        {
            MHSI_QC_LOG_INFO1((" New max_num_events = %d,num_events = %d ", max_num_events, num_events));

            /* since we can re-use the 'last-result-pos' to speed up forward jump,
            *  the 'position' can now be replaced with 'last-result-pos'.
            */
            MHSI_QC_REL_AZ_DestroyPosition(position);

            /* destroy stored pointers to binxml_fragments and parsed binxml data */
            MHSI_QC_REL_AZ_DestroyTempElementsOnly(&(relative_data->last_result_pos.text_az));

            status = MHSI_QC_REL_AZ_CopyPosition(&(relative_data->last_result_pos.text_az),
                                                 position);

            (void)MHSI_QC_REL_AZ_DestroyPosition(&(relative_data->last_result_pos.text_az));
        }
#endif

    }
    else
    {
        if(NULL != relative_data->get_result_criteria)
        {
            MHSI_QC_LOG_INFO1(("Retreive %d results from current",relative_data->get_result_criteria->no_of_elements));

            /*
            * Set last_result_pos to position.
            * This will be the position to start retreiving results.
            */
            if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_SetLastResultPosition(&(relative_data->position.text_az),
                                               relative_data->position.text_az.is_end_of_results,
                                               &(relative_data->last_result_pos.text_az)))
            {
               status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
            }
            else
            {
                /*
                * if it is GetResults(), overwrite max_num_events.
                * Also results are always given in forward direction.
                */
                max_num_events = relative_data->get_result_criteria->no_of_elements;
                is_backwards = false;

                /*
                 * Use the last_result_position member to get results
                 */
                position = &(relative_data->last_result_pos.text_az);

                mhsi_rel_az_prnt_pos(position);

                /* This is not just a jump. Need to get e_handles */
                if(0U != max_num_events)
                {
                    e_handles = MHSI_QC_MALLOC(sizeof(e_handles[0]) * max_num_events);
                    if(NULL == e_handles)
                    {
                        MHSI_LOG_ERROR(("Malloc failed for %d bytes",(sizeof(e_handles[0]) * max_num_events)));
                        status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
                    }
                }
                else
                {
                    status = MHSI_INT_STATUS_INVALID_PARAMETER;
                }
            }
        }
    }

    /* all required parameter configured, now start moving through results. */
    if(MHSI_INT_STATUS_OK == status)
    {
        is_prev_jump_backwards = relative_data->position.text_az.best_match.is_prev_direction_backward;

        status = MHSI_QC_REL_AZ_ExtractMatchText(relative_data,
                                                 text_to_match);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_ExtractMatchText FAILED"));
        }
        else
        {
            status = MHSI_QC_REL_AZ_GetEventBlock(relative_data,
                                                  text_to_match,
                                                  relative_data->search_time,
                                                  position,
                                                  is_backwards,
                                                  is_prev_jump_backwards,
                                                  max_num_events,
                                                  e_handles,
                                                  &num_events,
                                                  &is_end_of_results);

            position->is_end_of_results = is_end_of_results;

            if(MHSI_INT_STATUS_OK != status)
            {
                if(MHSI_INT_STATUS_INFO_NOT_FOUND != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_GetEventBlock FAILED"));
                }
            }
        }
    }

    if(MHSI_INT_STATUS_OK == status)
    {
        if(NULL == relative_data->get_result_criteria)
        {
            MHSI_QC_LOG_INFO1(("Moved %d results %s from current position",
                              num_events,
                              (true == is_backwards)?"backwards":"forwards"));
        }
        else
        {
            /* Retreive event info */
            status = MHSI_QC_REL_AZ_PopulateEventDetails(num_events,
                                                         e_handles,
                                                         relative_data->criteria->search_element.relative,
                                                         relative_data->get_result_criteria);
            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_PopulateEventDetails FAILED"));
            }
            else
            {

                MHSI_QC_LOG_INFO1(("Populated %d results for search",num_events));
                *num_results = num_events;

#ifdef MHSI_QC_REL_AZ_OPTIMIZE_FWD_JUMP
                /*
                * Set offset from list position only if a GetResults() was performed now
                * so that the next jump might be easier
                */
                relative_data->position.text_az.last_result_offset = num_events;
#endif
            }
        }
    }

    if(NULL != e_handles)
    {
        for(ii = 0U; ii < num_events; ii++)
        {
            MHSI_QC_FREE(e_handles[ii].content_binxml_frag);
            MHSI_QC_FREE(e_handles[ii].content_fields);
        }
        MHSI_QC_FREE(e_handles);
    }

    mhsi_rel_az_prnt_pos(&(relative_data->position.text_az));
    mhsi_rel_az_prnt_pos(&(relative_data->last_result_pos.text_az));

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_StartSearch
*******************************************************************************/
/*!
* @brief     Destroy structures for text search with AZ sort order.
*
* @param[in] relative_data  Search data
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_StartSearch(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *cur_position = &(relative_data->position.text_az);
    MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *last_position = &(relative_data->last_result_pos.text_az);

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_StartSearch");
    MHSI_LOG_FN_ENTRY();

    (void)MHSI_QC_REL_AZ_GetNumSegments(&(cur_position->cur_matches.num_cur_matches));

    /* initialise cur position and last_result_position */
    if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_InitialisePosition(cur_position,
                                                               false))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_InitialisePosition FAILED"));
    }
    else if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_InitialisePosition(last_position,
                                                                    false))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_InitialisePosition FAILED"));
    }
    else if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_SetLastResultPosition(cur_position,
                                                                        true,
                                                                        last_position))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_SetLastResultPosition FAILED"));
    }
    else
    {
        cur_position->is_end_of_results = true;
        status = MHSI_INT_STATUS_OK;

        mhsi_rel_az_prnt_pos(cur_position);
        mhsi_rel_az_prnt_pos(last_position);

        MHSI_QC_LOG_INFO1(("Started search on text match with AZ order"));
    }


    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_StopSearch
*******************************************************************************/
/*!
* @brief     Destroy structures for text search with AZ sort order.
*
* @param[in] relative_data  Search data
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_StopSearch(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *cur_position = &(relative_data->position.text_az);
    MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *last_position = &(relative_data->last_result_pos.text_az);

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_StopSearch");
    MHSI_LOG_FN_ENTRY();

    mhsi_rel_az_prnt_pos(last_position);

    (void)MHSI_QC_REL_AZ_DestroyPosition(last_position);

    mhsi_rel_az_prnt_pos(cur_position);

    (void)MHSI_QC_REL_AZ_DestroyPosition(cur_position);

    MHSI_QC_LOG_INFO1(("Stopped search on text match with AZ order"));

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_REL_AZ_UpdateAZSearchPosition
*******************************************************************************/
/*!
* @brief     Handle updates.
*            Update the 'best_match' and 'cur_matches' members of the search
*            such that the title info for all segments is updated relative to
*            the current position.
*
* @param[in,out] relative_data  The relative text search session.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Session was updated successfully.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_REL_AZ_UpdateAZSearchPosition(MHSI_QC_SEARCH_RELATIVE_DATA *relative_data)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_API_SEARCH_CRITERIA *temp_criteria;
    const MHSI_API_SEARCH_GET_RESULT_BY_RELATIVE *temp_get_result_criteria;
    MHSI_API_IN_PARAM_BAG_PARAMETER     params[1];
    MHSI_API_SEARCH_CRITERIA            search_criteria = {0};
    MHSI_API_SEARCH_RELATIVE            search_relative = {0};
    MHSI_API_RELATIVE_MOVE_POSITION     move_position;
    char                                current_string[MHSI_MAX_EVT_DESCR_LEN];

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_AZ_UpdateAZSearchPosition");
    MHSI_LOG_FN_ENTRY();

    /* get the title of the current position in the list */
    strncpy(current_string,
            relative_data->position.text_az.best_match.title_info.title_string,
            strlen(relative_data->position.text_az.best_match.title_info.title_string) + 1U);

    params[0].param_type    = MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE;
    params[0].operator      = MHSI_API_PARAMETER_OPERATOR_NONE;
    params[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    params[0].element.string_data.string_element.plain_string.string_length = strlen(current_string) + 1U;
    params[0].element.string_data.string_element.plain_string.string = (uint8_t*)current_string;

    search_relative.in_param_bag    = params;
    search_relative.num_of_params   = 1U;
    search_relative.order           = MHSI_API_EVENT_SORT_BY_AZ_ORDER;

    search_criteria.criteria_type           = MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE;
    search_criteria.search_element.relative = &search_relative;

    /* save search criteria of actual search session */
    temp_criteria = relative_data->criteria;
    temp_get_result_criteria = relative_data->get_result_criteria;

    /* stop the running search so that all memory is freed */
    (void)MHSI_QC_REL_AZ_StopSearch(relative_data);

    relative_data->criteria = &search_criteria;
    relative_data->get_result_criteria = NULL;

    move_position.origin = MHSI_API_ORIGIN_CURRENT;
    move_position.offset = 1;

    MHSI_QC_LOG_INFO1(("Search session current position title = %s",current_string));
    MHSI_QC_LOG_INFO1(("Update search position to compensate for update"));

    /*
     * Now start a search and jump to next event.
     * The jump is necessary since we will not be
     * able to move backwards otherwise.
     */
    if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_StartSearch(relative_data))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_StartSearch FAILED"));
    }
    else if(MHSI_INT_STATUS_OK != MHSI_QC_REL_AZ_JumpFromCurrent(relative_data,
                                                                 &move_position,
                                                                 NULL))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_AZ_JumpFromCurrent FAILED"));
    }
    else
    {
        MHSI_QC_LOG_INFO1(("completed handling update for search session"));
        status = MHSI_INT_STATUS_OK;
    }

    /* restore members of the actual search session */
    relative_data->criteria = temp_criteria;
    relative_data->get_result_criteria = temp_get_result_criteria;

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


