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

typedef struct MHSI_QC_UNIQ_EVENTS_TAG
{
    MHSI_QC_REL_AZ_E_HANDLE_INFO e_handle_info;
    uint32_t event_id;
} MHSI_QC_UNIQ_EVENTS;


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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
}

static void MHSI_QC_REL_AZ_DestroyTempElementsOnly(const MHSI_QC_SEARCH_RELATIVE_POS_TITLE_AZ *position)
{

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
    return MHSI_INT_STATUS_OK;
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
	return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
}


