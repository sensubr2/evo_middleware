/*****************************************************************************
*  Copyright (c) 2010  : NDS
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
*  Task/Module Name            : Search Manager / Query Controller
*  File Name                   : mhsi_qc_search_mgr.c
*  Author                      : LokeshB
*  Originated                  : 17/05/2010
*
*  Description                 : This source file contains the implementation
*                                to perform various search operations on
*                                string & event databases.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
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
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_log.h"
#include "mhsi_qc_binxml_hlpr.h"

/**
 * Macro to get the state of search task.
 */
#define MHSI_QC_GET_SEARCH_DB_STATE(state, element)  \
            ((state) & (uint32_t)((uint32_t)0x00000001 << (uint32_t)(element)))

/**
 * Macro to set the state of search task.
 */
#define MHSI_QC_SET_SEARCH_DB_STATE(state, element)  \
            ((state) |= (uint32_t)((uint32_t)0x00000001 << (uint32_t)(element)))

/**
 * Macro to reset the state of search task: currently no utilized: will make use
 * of it
 */
#if 0
#define MHSI_QC_RESET_SEARCH_DB_STATE(state, element) \
            (state ^= (0x00000001 << element))
#endif /* #if 0*/

/**
 * MHSI_QC_EQUAL.
 */
#define MHSI_QC_EQUAL (0x00000000U)

/**
 * MHSI_QC_GREATER.
 */
#define MHSI_QC_GREATER (0x00000001U)

/**
 * MHSI_QC_LESSER.
 */
#define MHSI_QC_LESSER (0x00000002U)


/**
 * The maximum length of the temporary DB name, including NULL termination.
 */
#define MHSI_QC_MAX_TEMP_DB_NAME_LEN (32U)



/*!
 *  @brief  Enumeration values defining different types of queries performed.
 */
typedef enum
{
    MHSI_QC_SEARCH_QUERY_TYPE_TEMP_TABLE                                = 0,
    MHSI_QC_SEARCH_QUERY_TYPE_ATTACH_TEMP_DB                            = 1,
    MHSI_QC_SEARCH_QUERY_TYPE_DETACH_TEMP_DB                            = 2,
    MHSI_QC_SEARCH_QUERY_TYPE_DROP_TEMP_TABLE                           = 3,
    MHSI_QC_SEARCH_QUERY_TYPE_ON_STRING                                 = 4,
    MHSI_QC_SEARCH_QUERY_TYPE_GENRE                                     = 5,
    MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME_GENRE                       = 6,
    MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME_GENRE_TEXT_INSERT           = 7,
    MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME_GENRE_TEXT_RESULT           = 8,
    MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME                             = 9,
    MHSI_QC_SEARCH_QUERY_TYPE_EVENT_TEXT_AT_TIME                        = 10,
    MHSI_QC_SEARCH_QUERY_TYPE_EVENT_HANDLES                             = 11,
    MHSI_QC_SEARCH_QUERY_TYPE_NAME_STRING_HANDLES                       = 12,
    MHSI_QC_SEARCH_QUERY_TYPE_SYN_STRING_HANDLES                        = 13,
    MHSI_QC_SEARCH_QUERY_TYPE_EVT_NAME_SYNOPSIS                         = 14,
    MHSI_QC_SEARCH_QUERY_TYPE_EVT_NAME_SYNOPSIS_HANDLES                 = 15,
    MHSI_QC_SEARCH_QUERY_TYPE_CREATE_TEMP_DB                            = 16
}MHSI_QC_SEARCH_QUERY_TYPE;

MHSI_QC_SEARCH_SESSION_MGMT
    g_mhsi_qc_search_sessions[MHSI_QC_MAX_NUM_SEARCH_SESSIONS];

extern MHSI_QC_SVC_FILTER_LIST_PROP g_mhsi_svcfilter_prop;

static MHSI_INT_STATUS MHSI_QC_ExecuteSearchForEventHandlesCallback(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* result);

static MHSI_INT_STATUS MHSI_QC_StoreResultNode(MHSI_QC_SEARCH_SESSION_MGMT* session,
                                            MHSI_QC_SEARCH_HANDLE_INFO*  search_handle_info,
                                            int32_t name_handle,
                                            int32_t short_descr_handle);

static MHSI_INT_STATUS MHSI_QC_StoreStringIndexInformationIntocache(
                                MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl,
                                int32_t e_handle,
                                int32_t name_handle,
                                int32_t short_descr_handle);

void MHSI_QC_LockSearchSessionMutex(SYSTEMUTIL_THR_Mutex_t* search_mutex);

void MHSI_QC_UnLockSearchSessionMutex(SYSTEMUTIL_THR_Mutex_t* search_mutex);

extern MHSI_QC_CONTEXT_MGMT g_mhsi_qc_resource_mgmt;

/*******************************************************************************
 *  Function Name : MHSI_QC_CompareResultKey
 ******************************************************************************/
 /*!
 *  @brief          This function is used to compare two sets of values
 *                  of event start time and service key and returns
 *                  whether they equal, greater or lesser.
 *
 *  @param[in]      key1 - Input element 1
 *
 *  @param[in]      key2 - Input element 2
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static uint32_t MHSI_QC_CompareResultKey(
                                     const MHSI_QC_SEARCH_RESULT_KEY* key1,
                                     const MHSI_QC_SEARCH_RESULT_KEY* key2)
/******************************************************************************/
{

}

/*******************************************************************************
 *  Function Name : MHSI_QC_ReadyResultList
 ******************************************************************************/
 /*!
 *  @brief          This function is used to prepare the result pool array into
 *                  pre-initialised doubly linked list.
 *
 *  @param[in]      search_data - Normal search session data pointer.
 *
 *  @return         none
 ******************************************************************************/
static void MHSI_QC_ReadyResultList(MHSI_QC_SEARCH_NORMAL_DATA* search_data)
/******************************************************************************/
{

}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetFreeResultNode
 ******************************************************************************/
 /*!
 *  @brief          This function will get a node from the pre-initialised
 *                  linked list.
 *
 *  @param[in]      session - search session pointer.
 *
 *  @param[in]      result_key - e_handle [in split format] of the result event.
 *
 *  @return         void* - returns MHSI_QC_SEARCH_RESULT_POOL node.
 ******************************************************************************/
static void* MHSI_QC_GetFreeResultNode(
                                    MHSI_QC_SEARCH_SESSION_MGMT* session,
                                    const MHSI_QC_SEARCH_RESULT_KEY* result_key)
/******************************************************************************/
{

}


/*******************************************************************************
 *  Function Name : MHSI_QC_InsertResultNode
 ******************************************************************************/
 /*!
 *  @brief          This function inserts the result e_handle into result pool
 *                  in sorted order also ignoring duplicate e_handles.
 *
 *  @param[in]      session - search session pointer.
 *
 *  @param[in]      temp_ptr - pointer to result pool.
 *
 *  @param[in]      result_key - result element to insert.
 *
 *  @param[in]      e_handle - e_handle of the event will also be stored for
 *                             results retreival.
 *
 *  @return         void
 ******************************************************************************/
static void MHSI_QC_InsertResultNode(
                                    MHSI_QC_SEARCH_SESSION_MGMT* session,
                                    MHSI_QC_SEARCH_RESULT_POOL* temp_ptr,
                                    const MHSI_QC_SEARCH_RESULT_KEY* result_key,
                                    const MHSI_QC_SEARCH_HANDLE_INFO *search_handle_info)
/******************************************************************************/
{

}


/*******************************************************************************
 *  Function Name : MHSI_QC_StoreStringIndexInformationIntocache
 ******************************************************************************/
 /*!
 *  @brief          This function stores the string index table information retrieved to cache
 *
 *  @param[in]      new_job_pl - search session payload.
 *
 *  @param[in]      e_handle - result e_handle of the corresponding event.
 *
 *  @param[in]      name_handle - result name_handle of the corresponding event.
 *
 *  @param[in]      short_descr_handle - result short_descr_handle of the corresponding event.
 *
 *  @return         STATUS - MHSI_INT_STATUS_OK, MHSI_INT_STATUS_NOT_OK.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_StoreStringIndexInformationIntocache(
                                MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl,
                                int32_t e_handle,
                                int32_t name_handle,
                                int32_t short_descr_handle)
{
	return MHSI_INT_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_ProcessResultForEventInformation
 ******************************************************************************/
 /*!
 *  @brief          This function is used to process the e_handle's that is
 *                  obtained after performing search operation. e_handle's are
 *                  thereby sorted with respect to it's start_time.
 *
 *  @param[in]      session - active search session pointer.
 *
 *  @param[in]      e_handle - result e_handle of the corresponding event.
 *
 *  @param[in]      name_handle - result name_handle of the corresponding event.
 *
 *  @param[in]      short_descr_handle - result short_descr_handle of the corresponding event.
 *
 *  @return         STATUS - MHSI_INT_STATUS_OK, MHSI_INT_STATUS_NOT_OK.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ProcessResultForEventInformation(
                          const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_StoreResultNode
 ******************************************************************************/
 /*!
 *  @brief          This function is used to process the e_handle's that is
 *                  obtained after performing search operation. e_handle's are
 *                  thereby sorted with respect to it's start_time.
 *                  This first identifies whether the e_handle is part of svc or not and then
 *                  inserts into result pool
 *
 *  @param[in]      session - active search session pointer.
 *  @param[in]      search_handle_info - result key of the corresponding event.
 *  @param[in]      name_handle - event name handle from string database
 *  @param[in]      short_descr_handle - synopsis handle from string database
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_StoreResultNode(MHSI_QC_SEARCH_SESSION_MGMT* session,
                                        MHSI_QC_SEARCH_HANDLE_INFO*  search_handle_info,
                                        int32_t                      name_handle,
                                        int32_t                      short_descr_handle)
{
 	return MHSI_INT_STATUS_OK;
}
/*******************************************************************************
 *  Function Name : MHSI_QC_InsertResultNodeSortByName
 ******************************************************************************/
 /*!
 *  @brief          This function inserts the result e_handle into result pool
 *                  in alphabetical sorted order.
 *
 *  @param[in]      session - search session pointer.
 *
 *  @param[in]      temp_ptr - pointer to result pool.
 *
 *  @param[in]      result_key - result element to insert.
 *
 *  @param[in]      e_handle - e_handle of the event will also be stored for
 *                             results retreival.
 *
 *  @return         void
 ******************************************************************************/
static void MHSI_QC_InsertResultNodeSortByName(
                                    MHSI_QC_SEARCH_SESSION_MGMT* session,
                                    MHSI_QC_SEARCH_RESULT_POOL* temp_ptr,
                                    const MHSI_QC_SEARCH_NAME_RESULT_KEY* result_key,
                                    const MHSI_QC_SEARCH_HANDLE_INFO* search_handle_info)
/******************************************************************************/
{

}


/*******************************************************************************
 *  Function Name : MHSI_QC_ProcessResultByName
 ******************************************************************************/
 /*!
 *  @brief          This function is used to process the e_handle's that is
 *                  obtained after performing search operation. e_handle's are
 *                  thereby sorted with respect to it's name.
 *
 *  @param[in]      session - active search session pointer.
 *
 *  @param[in]      e_handle - result key of the corresponding event.
 *
 *  @return         none.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ProcessResultByName(
                            MHSI_QC_SEARCH_SESSION_MGMT* session,
                            MHSI_QC_SEARCH_HANDLE_INFO *search_handle_info,
                            const int32_t *gs_handle)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_CreateTempDB
 ******************************************************************************/
 /*!
 *  @brief          This function is used to CREATE the temporary DB.
 *
 *  @param[in]      search_handle - search handle.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_CreateTempDB(
                            MHSI_API_SEARCH_HANDLE search_handle)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_AttachTempDB
 ******************************************************************************/
 /*!
 *  @brief          This function is used to ATTACH the temporary database to
 *                  source[event/string] database.
 *
 *  @param[in]      db_handle - source database handle.
 *
 *  @param[in]      search_handle - search handle.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_AttachTempDB(
            DBENGINE_API_DbContext *db_handle,
            MHSI_API_SEARCH_HANDLE search_handle)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_DetachTempDB
 ******************************************************************************/
 /*!
 *  @brief          This function is used to DETACH the database from the
 *                  source[event/string] database.
 *
 *  @param[in]      db_handle - source database handle.
 *
 *  @param[in]      search_handle - search handle.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_DetachTempDB(
                            DBENGINE_API_DbContext *db_handle,
                            MHSI_API_SEARCH_HANDLE search_handle)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_DropTempDB
 ******************************************************************************/
 /*!
 *  @brief          This function is used to DROP the temporary DB.
 *
 *  @param[in]      search_handle - search handle.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_DropTempDB(
                            MHSI_API_SEARCH_HANDLE search_handle)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ExecuteSearchOnStringDB
 ******************************************************************************/
 /*!
 *  @brief          This function searches the inputted string from the
 *                  corresponding string database and stores the results into
 *                  temp.db for further retrieval of complete event information
 *                  from event database.
 *
 *  @param[in]      db_handle - source database handle.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExecuteSearchOnStringDB(
            DBENGINE_API_DbContext *db_handle, const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ExecuteSearchOnStringIndexCallback
 ******************************************************************************/
 /*!
 *  @brief          Callback function to store e_handle.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExecuteSearchOnStringIndexCallback(
                            void* p_arg, int32_t argc, const char** str_val,
                            const int32_t* str_len, const int32_t* int_val, const void* results)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}


/******************************************************************************
 *  Function Name : MHSI_QC_ExecuteSearchForEventHandlesCallback
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_by_date_time.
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
static MHSI_INT_STATUS MHSI_QC_ExecuteSearchForEventHandlesCallback(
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
 *  Function Name : MHSI_QC_ExecuteSearchOnEventCallback
 ******************************************************************************/
 /*!
 *  @brief          Callback function to store e_handle along with time
 *                  information.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExecuteSearchOnEventCallback(
                            void* p_arg, int32_t argc, const char** str_val,
                            const int32_t* str_len, const int32_t* int_val, const void* result)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_ExecuteSearchOnTempStringDBForEHandles
 ******************************************************************************/
 /*!
 *  @brief          Extract the e_handle's from the string index table that
 *                  matches handle's from temp database as well only on
 *                  name_handle's
 *
 *  @param[in]      curr_time - given input time to search from.
 *
 *  @param[in]      str_slot - string database holder of the respective segment.
 *
 *  @param[in]      search_session - valid session handle.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExecuteSearchOnTempStringDBForEHandles(
                            uint32_t start_date_time,
                            MHSI_QC_DB_SLOT *str_slot,
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl,
                            MHSI_API_SEARCH_COMBINATION search_combo)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_ExecuteSearchOnStringIndex
 ******************************************************************************/
 /*!
 *  @brief          This function searches on event name or event synopsis based
 *                  on the search combination.
 *
 *  @param[in]      str_slot - string db holder of respective string segment.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExecuteSearchOnStringIndex(
                            MHSI_QC_DB_SLOT *str_slot,
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SearchBasedOnAtTime
 ******************************************************************************/
 /*!
 *  @brief          Perform search at the given specified time.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_SearchBasedOnAtTime(
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ExecuteSearchBasedOnGenreTimeOnly
 ******************************************************************************/
 /*!
 *  @brief          Perform search on events based on Genre & Time combination.
 *
 *  @param[in]      evt_slot - event db holder of the respective event segment.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExecuteSearchBasedOnGenreTimeOnly(
                            MHSI_QC_DB_SLOT *evt_slot,
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ExecuteSearchOnStringDBByGenreText
 ******************************************************************************/
 /*!
 *  @brief          Perform Search on Text on string database with
 *                  Genre combination.
 *
 *  @param[in]      evt_slot - event db holder of the respective event segment.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExecuteSearchOnStringDBByGenreText(
                            MHSI_QC_DB_SLOT *evt_slot,
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ExecuteSearchBasedOnGenreTextAndTime
 ******************************************************************************/
 /*!
 *  @brief          Perform Search based on Text & Genre & Time combination,
 *                  insert the results temporarily into temp database.
 *
 *  @param[in]      evt_slot - event db holder of the respective event segment.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExecuteSearchBasedOnGenreTextAndTime(
                            MHSI_QC_DB_SLOT *evt_slot,
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SearchBasedOnTextAtTime
 ******************************************************************************/
 /*!
 *  @brief          Perform Search based on Text at the specified time and store
 *                  it to temporary results database.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_SearchBasedOnTextAtTime(
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SearchBasedOnGenreAndTime
 ******************************************************************************/
 /*!
 *  @brief          Perform Search based on Genre & time combiation.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_SearchBasedOnGenreAndTime(
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_SearchBasedOnText
 ******************************************************************************/
 /*!
 *  @brief          Perform search on text field for the given inputted text.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_SearchBasedOnText(
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_CommenceSearchEventProperties
 ******************************************************************************/
 /*!
 *  @brief          Start the Search by Event Properties operation.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_CommenceSearchEventProperties(
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_TerminateSearch
 ******************************************************************************/
 /*!
 *  @brief          Terminate the active search session.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_TerminateSearch(
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SearchHandleNewJob
 ******************************************************************************/
 /*!
 *  @brief          Handle the Search related jobs that comes to search task.
 *
 *  @param[in]      new_job_pl - payload obtained from caller.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_SearchHandleNewJob(
                            const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ReplicateSearchCriteria
 ******************************************************************************/
 /*!
 *  @brief          Clone the search criteria that is given by Client as client
 *                  an free its memory.
 *
 *  @param[in]      source - source search criteria memory.
 *
 *  @param[in]      destination - destination search criteria memory.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ReplicateSearchCriteria(
                            const MHSI_API_SEARCH_CRITERIA *source,
                            MHSI_API_SEARCH_CRITERIA **destination)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}


static MHSI_INT_STATUS MHSI_QC_ValidateSearchCriteria(const MHSI_API_SEARCH_CRITERIA *criteria)
{
	return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_HandleSearchGetResults
 ******************************************************************************/
 /*!
 *  @brief          callback function to process the search results that is
 *                  obtained while extracting results.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
#if 0
static MHSI_INT_STATUS MHSI_QC_HandleSearchGetResults(
                            void* p_arg, int32_t argc, const char** str_val,
                            const int32_t* str_len, const int32_t* int_val, void* result)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}
#endif

/******************************************************************************
 *  Function Name : MHSI_QC_LockSearchSessionMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used for locking search session result pool
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
void MHSI_QC_LockSearchSessionMutex(SYSTEMUTIL_THR_Mutex_t* search_mutex)
/******************************************************************************/
{

}

/******************************************************************************
 *  Function Name : MHSI_QC_UnLockSearchSessionMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used for Unlocking search session result pool
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
void MHSI_QC_UnLockSearchSessionMutex(SYSTEMUTIL_THR_Mutex_t* search_mutex)
/******************************************************************************/
{

}


/******************************************************************************
 * Function Name : MHSI_QC_GetSearchResultsNormal
 *****************************************************************************/
 /*!
 *  @brief              This interface retrieve the normal search results.
 *
 *  @param[in]          search_handle - active search session handle.
 *
 *  @param[in,out]      get_criteria - result retreival criteria.
 *
 *  @param[out]         search_results - output result structure that is given
 *                      by client will be filled.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_GetSearchResultsNormal(
                            MHSI_API_SEARCH_HANDLE search_handle,
                            MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria,
                            const MHSI_API_SEARCH_RESULT *search_results)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}



/*============================================================================*/
/*  Global Functions                                                          */
/*============================================================================*/


/*******************************************************************************
 *  Function Name : MHSI_ErrorConvertIntToAPI
 ******************************************************************************/
 /*!
 *  @brief          Function to convert internal error to API error.
 *
 *  @param[in]      status - Internal status for conversion.
 *
 *  @return         Returns the corresponding MHSI_API status for a given
 *                  MHSI_INT status.
 ******************************************************************************/
MHSI_API_STATUS MHSI_ErrorConvertIntToAPI(
                                MHSI_INT_STATUS status)
/******************************************************************************/
{
    MHSI_API_STATUS api_status = MHSI_API_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_ErrorConvertIntToAPI");

    switch(status)
    {
    case MHSI_INT_STATUS_OK:
        api_status = MHSI_API_STATUS_OK;
        break;
    case MHSI_INT_STATUS_NOT_OK:
        api_status = MHSI_API_STATUS_NOT_OK;
        break;
    case MHSI_INT_STATUS_INVALID_PARAMETER:
        api_status = MHSI_API_STATUS_INVALID_PARAMETER;
        break;
    case MHSI_QC_INT_ERROR_SEARCH_INVALID_SESSION:
        api_status = MHSI_API_STATUS_NOT_OK;
        break;
    case MHSI_INT_STATUS_INFO_NOT_FOUND:
         api_status = MHSI_API_STATUS_INFO_NOT_FOUND;
        break;
    case MHSI_INT_STATUS_PARTIAL:
         api_status = MHSI_API_STATUS_PARTIAL_RESULTS;
        break;
    case MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE:
         api_status = MHSI_API_STATUS_NOT_ENOUGH_MEMORY;
        break;
    case MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED:
        api_status = MHSI_API_STATUS_FEATURE_NOT_SUPPORTED;
        break;
    default:
        MHSI_QC_LOG_ERROR(("Int status %u not supported by conversion function",
                            status));
        api_status = MHSI_API_STATUS_NOT_OK;
        break;
    }

    MHSI_QC_LOG_INFO1(("Int status %u converted to API status 0x%08X",
                        status, api_status));

    return api_status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ValidateSearchHandle
 ******************************************************************************/
 /*!
 *  @brief          Function to validate the search_handle.
 *
 *  @param[in]      search_handle - handle of the active search session.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_ValidateSearchHandle(
                        MHSI_API_SEARCH_HANDLE search_handle)
/******************************************************************************/
{
 	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_SearchCreateSession
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to create the search
 *                      session before initiating search operation.
 *
 *  @param[in]          search_callback - registered function that will be called
 *                                        to notify the status of active search
 *                                        session.
 *
 *  @param[out]         search_handle - output holding the active search session
 *                                      handle.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_SearchCreateSession(
                            MHSI_API_SEARCH_CALLBACK search_callback,
                            MHSI_API_SEARCH_HANDLE *search_handle)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_SearchDestroySession
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to destroy the search
 *                      session before when start search failed currently
 *
 *  @param[out]         search_handle - output holding the active search session
 *                                      handle.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                Search session is created already
 *
 *  @post               Search session will no more be valid
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_SearchDestroySession(MHSI_API_SEARCH_HANDLE search_handle)
/******************************************************************************/
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_StartSearch
 *****************************************************************************/
 /*!
 *  @brief              This interface will start the search on database for
 *                      the given matching criteria.
 *
 *  @param[in]          search_criteria - various input conditions to
 *                                        search upon.
 *
 *  @param[out]         search_handle - output holding the active search session
 *                                      handle.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_StartSearch(
                        const MHSI_API_SEARCH_CRITERIA* search_criteria,
                        MHSI_API_SEARCH_HANDLE search_handle)
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_StopSearch
 *****************************************************************************/
 /*!
 *  @brief              This interface will stop the ongoing search operation.
 *
 *  @param[in]          search_handle - active search session handle
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_StopSearch(
                        MHSI_API_SEARCH_HANDLE search_handle)
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_GetSearchResults
 *****************************************************************************/
 /*!
 *  @brief              This interface retrieve the search results.
 *
 *  @param[in]          search_handle - active search session handle.
 *
 *  @param[in,out]      get_criteria - result retreival criteria.
 *
 *  @param[out]         search_results - output result structure that is given
 *                      by client will be filled.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_GetSearchResults(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria,
                        const MHSI_API_SEARCH_RESULT *search_results)
{
	return MHSI_INT_STATUS_OK;
}

/******************************************************************************
 * Function Name : MHSI_QC_GetSearchResultsCount
 *****************************************************************************/
 /*!
 *  @brief              This interface retrieve the search result count of the
 *                      active search session.
 *
 *  @param[in]          search_handle - active search session handle.
 *
 *  @param[out]         result_count - output will be filled.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *  @post               MH SI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_GetSearchResultsCount(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        int32_t *result_count)
{

}


/******************************************************************************
 * Function Name : MHSI_QC_FindInSearchCacheForEventInformation
 *****************************************************************************/
 /*!
 *  @brief              This function finds the event in search cache by event id and
 *                          ser_key.
 *
 *  @param[in]          serv_key - service key of the event.
 *  @param[in]          event_id - the event id of event to be found.
 *  @param[out]         info - Event information.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                Search should have been done by User.
 *
 *  @post               Find and return info if available in search cache.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_FindInSearchCacheForEventInformation(MHSI_API_EVENT_INFO* info,
                                               uint32_t serv_key,
                                               uint16_t event_id)

{
	return MHSI_INT_STATUS_OK;
}


/* mhsi_qc_search_mgr.c */
