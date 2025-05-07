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
 *  Function Name : MHSI_QC_REL_Strncat
 ******************************************************************************/
/*!
 * @brief       Error displaying strncat() replacement.
 *
 * This function provides an error displaying wrapper for strncat() and strcat().
 * The associated macro of the same name (SIM_DBC_QUERY_STRNCAT) should be used
 * wherever strcat() or strncat() would be used.
 *
 * @param[in]   str1 - The pointer to a string that @a from_str will be
 *                     appended to. The buffer must be at least
 *                     #MHSI_QC_BIG_QUERY_BUFFER_SIZE bytes in size!
 *
 * @param[in]   str2 - Pointer to a string to append to @a str1
 *
 * @param[in]   caller_line - The line of the calling code (should be __LINE__
 *                            when called)
 *
 *  @return     none
 ******************************************************************************/
void MHSI_QC_REL_Strncat(char *str1,
                                const char *str2,
                                int caller_line)
/******************************************************************************/
{
    size_t str1_len_new;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_REL_Strncat");

    /* This parameter is not used in non-debug build */
    caller_line=caller_line;

    (void)strncat(str1, str2, MHSI_QC_BIG_QUERY_BUFFER_SIZE - strlen(str1));

    str1_len_new = strlen(str1);

    if(str1_len_new >= (MHSI_QC_BIG_QUERY_BUFFER_SIZE - 1u))
    {
        /* strncat() has failed, the calling function tried to write too much to str1, let the debugger know. */
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_Strncat FAILED - called from line %d while adding \"%s\" to \"%s\"",
                           caller_line, str2, str1));
    }
}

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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
 return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
 return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
	return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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
    return MHSI_INT_STATUS_OK;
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

}

