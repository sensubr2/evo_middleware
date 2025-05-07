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

#include "sqlite3.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_memman.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_log.h"
#include "mhsi_cfg.h"
#include "mhsi_qc_binxml_hlpr.h"

#define LOWER_CASE_A_ASCII (97)
#define LOWER_CASE_Z_ASCII (122)
#define UPPER_LOWER_CASE_DIFF (32)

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
    MHSI_QC_SEARCH_QUERY_TYPE_CREATE_TEMP_DB                            = 16,
    MHSI_QC_SEARCH_QUERY_TYPE_START_WORD_EVT_NAME_SYNOPSIS              = 17,
    MHSI_QC_SEARCH_QUERY_TYPE_START_WORD_EVT_NAME                       = 18
}MHSI_QC_SEARCH_QUERY_TYPE;



MHSI_QC_SEARCH_SESSION_MGMT
    g_mhsi_qc_search_sessions[MHSI_QC_MAX_NUM_SEARCH_SESSIONS];


extern MHSI_QC_SVC_FILTER_LIST_PROP g_mhsi_svcfilter_prop;

/* we removed PRIMARY KEY from this query as because of gs_handle is always unique in string_table
 * and also primary key based search will take time to insert a row
 */

#ifdef ENABLE_IBSI_SUPPORT
static char f_mhsi_qc_search_query_temp_table[] = "CREATE TABLE if not exists "
                                                 " str_res(e_string_handle INTEGER PRIMARY KEY);";

static char f_mhsi_qc_search_query_attach_temp_db[] = "ATTACH '%s' AS res_db;";

static char f_mhsi_qc_search_query_detach_temp_db[] = "DETACH res_db;";

static char f_mhsi_qc_search_query_drop_temp_table[] = "DROP TABLE str_res;";

static char f_mhsi_qc_search_query_on_string[] = "INSERT INTO "
                                                 " res_db.str_res(e_string_handle) "
                                                 " SELECT "
                                                 " e_string_handle FROM String "
                                                 " WHERE (e_string like :str) AND "
                                                 " (e_string_type & :A = :B)"
                                                 " LIMIT :limit";

static char f_mhsi_qc_search_query_on_name_with_start_word[] =
                                                 "INSERT INTO "
                                                 " res_db.str_res(e_string_handle) "
                                                 " SELECT "
                                                 " e_string_handle FROM String "
                                                 " WHERE "
                                                 "((upper(e_string) GLOB :X) OR (upper(e_string) GLOB :Y)) AND "
                                                 " (e_string_type & :B)=:C "
                                                 " LIMIT :limit";

static char f_mhsi_qc_search_query_name_string_handles[] = "SELECT "
                                                 "e_row_id, "
                                                 "e_string_handle_for_name "
                                                 " FROM String_Index, res_db.str_res "
                                                 " WHERE "
                                                 " ((e_row_id & 524287) > :curr_time) AND "
                                                 " (e_string_handle_for_name = e_string_handle) "
                                                 " LIMIT :limit;";

static char f_mhsi_qc_search_query_synopsis_string_handles[] = "SELECT "
                                                 "e_row_id, "
                                                 "e_string_handle_for_name, "
                                                 "e_string_handle_for_synopsis "
                                                 "FROM String_Index, res_db.str_res "
                                                 "WHERE "
                                                 "((e_row_id & 524287) > :curr_time) AND "
                                                 "(e_string_handle_for_synopsis = e_string_handle) "
                                                 " LIMIT :limit;";

static char f_mhsi_qc_search_query_event_handles[] = "SELECT "
                                                 "e_row_id "
                                                 ",e_event_id "
                                                 ",e_duration "
                                                 ",e_parental_rating, e_genre, e_sub_genre"
                                                 ",e_flags"
                                                 ",e_group_id"                                                 
                                                 " FROM Event"
                                                 " WHERE "
                                                 " e_row_id = :A ;" ; /* get the all info if e_row_id matched */

static char f_mhsi_qc_search_query_genre[] = "SELECT "
                                                 "e_row_id "
                                                 " FROM Event "
                                                 " WHERE "
   /** always greater than current time */       " ((e_row_id & 524287) > ?) AND "
                                                 " (genre_rating & ?) = ? "
                                                 " LIMIT ? ;";

static char f_mhsi_qc_search_query_evt_at_time_genre[] = "SELECT "
                                                 "E.e_row_id "
                                                 ",E.e_event_id "
                                                 ",E.e_duration "
                                                 ",E.e_parental_rating, E.e_genre, E.e_sub_genre"
                                                 ",E.e_flags"
                                                 ", E.e_epg_info_bits, E.e_content_id, E.e_content_id_expiry_date"
                                                 ", E.e_group_type, E.e_group_id, E.e_group_expiry_date, E.e_oppv, E.e_project_specific "
                                                 " FROM Event AS E"
                                                 " WHERE "
 /* e_row_id & END_TIME_MASK=e_row_id & 524287*/ " ((E.e_row_id & 524287) > ?) AND "
                                                 " (((E.e_row_id & 524287) - E.e_duration) <= ? ) AND "
                                                 " (E.e_parental_rating, E.e_genre, E.e_sub_genre & ?) = ?"
                                                 " LIMIT ? ;";

static char f_mhsi_qc_search_query_evt_at_time_genre_text_ins[] = "INSERT INTO "
                                                 " res_db.str_res(e_string_handle) "
                                                 "SELECT "
                                                 "e_row_id "
                                                 " FROM Event "
                                                 " WHERE "
                                                 " ((e_row_id & 524287) > ?) AND "
/* e_row_id & END_TIME_MASK=e_row_id & 524287*/  " (((e_row_id & 524287) - e_duration) <= ? ) AND "
                                                 " (genre_rating & ?) = ? "
                                                 " LIMIT ? ;";

static char f_mhsi_qc_search_query_evt_at_time_genre_text_res[] = "SELECT "
                                                 "e_row_id "
                                                 " FROM String_Index,str_res"
                                                 " WHERE "
                                                 " e_row_id = e_string_handle AND "
                                                 " e_string_handle_for_name IN ( "
                                                 "SELECT "
                                                 "e_string_handle "
                                                 " FROM String "
                                                 " WHERE "
                                                 " (e_string_type & ?) = ? AND "
                                                 " e_string LIKE ? );";

static char f_mhsi_qc_search_query_evt_at_time[] = "SELECT "
                                                 "E.e_row_id "
                                                 ",E.e_event_id "
                                                 ",E.e_duration "
                                                 ",E.e_parental_rating, E.e_genre, E.e_sub_genre "
                                                 ",E.e_flags "
                                                 ", E.e_epg_info_bits, E.e_content_id, E.e_content_id_expiry_date"
                                                 ", E.e_group_type, E.e_group_id, E.e_group_expiry_date, E.e_oppv, E.e_project_specific "
                                                 " FROM Event AS E"
                                                 " WHERE "
/* e_row_id & END_TIME_MASK=e_row_id & 524287*/  " ((E.e_row_id & 524287) > ?) AND "
                                                 " (((E.e_row_id & 524287) - E.e_duration) <= ? )"
                                                 " LIMIT ? ; ";

static char f_mhsi_qc_search_query_evt_text_at_time[] = "INSERT INTO "
                                                 " res_db.str_res(e_string_handle) "
                                                 "SELECT "
                                                 "e_row_id "
                                                 " FROM Event "
                                                 " WHERE "
/* e_row_id & END_TIME_MASK=e_row_id & 524287*/  " ((e_row_id & 524287) > ?) AND "
                                                 " (((e_row_id & 524287) - e_duration) <= ? ) "
                                                 " LIMIT ? ;";

static char f_mhsi_qc_search_query_on_name_and_syn[] = "INSERT INTO str_res(e_string_handle) "
                                                 "SELECT e_string_handle "
                                                 "FROM String "
                                                 "WHERE (e_string like :str) AND "
                                                 "((e_string_type & :A = :B) OR (e_string_type & :C = :D)) "
                                                 "LIMIT :lim ;";

static char f_mhsi_qc_search_query_on_name_and_syn_handles[] = "SELECT DISTINCT "
                                                 "e_row_id, "
                                                 "e_string_handle_for_name, "
                                                 "e_string_handle_for_synopsis "
                                                 "FROM String_Index, res_db.str_res "
                                                 "WHERE ((e_string_handle = e_string_handle_for_name) "
                                                 "OR (e_string_handle = e_string_handle_for_synopsis)) AND "
                                                 "((e_row_id & 524287) > :curr_time) "
                                                 "LIMIT :lim ;";

static char f_mhsi_qc_search_query_on_name_and_syn_with_start_word[] =
                                                 "INSERT INTO res_db.str_res(e_string_handle) "
                                                 "SELECT e_string_handle "
                                                 "FROM String "
                                                 "WHERE "
                                                 "((upper(e_string) GLOB :X) OR (upper(e_string) GLOB :Y)) AND "
                                                 "((e_string_type & :A = :B) OR (e_string_type & :C = :D)) "
                                                 "LIMIT :lim ;";

#else

static char f_mhsi_qc_search_query_temp_table[] = "CREATE TABLE "
                                                    "str_res(gs_handle INTEGER PRIMARY KEY);";

static char f_mhsi_qc_search_query_attach_temp_db[] = "ATTACH '%s' AS res_db;";

static char f_mhsi_qc_search_query_detach_temp_db[] = "DETACH res_db;";

static char f_mhsi_qc_search_query_drop_temp_table[] = "DROP TABLE str_res;";

static char f_mhsi_qc_search_query_on_string[] = "INSERT INTO "
                                                     " res_db.str_res(gs_handle) "
                                                 " SELECT "
                                                     " gs_handle FROM String "
                                                 " WHERE "
                                                     " string LIKE :A AND "
                                                     " (string_type & :B) = :C "
                                                     " LIMIT :limit";

static char f_mhsi_qc_search_query_on_name_with_start_word[] = 
                                    "INSERT INTO "
                                    " res_db.str_res(gs_handle) "
                                    " SELECT "
                                    " gs_handle FROM String "
                                    " WHERE "
                                    "((upper(string) GLOB :X) OR (upper(string) GLOB :Y)) AND "
                                    " (string_type & :B) = :C "
                                    " LIMIT :limit";

static char f_mhsi_qc_search_query_name_string_handles[] = "SELECT "
                                                      "e_handle, "
                                                      "name_handle, "
                                                      "short_descr_handle "
                                                      "FROM String_Index, res_db.str_res "
                                                      "WHERE "
                                                      "((e_handle & 524287) > :curr_time) AND "
                                                      "(name_handle = gs_handle) "
                                                      " LIMIT :limit;";

static char f_mhsi_qc_search_query_synopsis_string_handles[] = "SELECT "
                                                      "e_handle, "
                                                      "name_handle, "
                                                      "short_descr_handle "
                                                      "FROM String_Index, res_db.str_res "
                                                      "WHERE "
                                                      "((e_handle & 524287) > :curr_time) AND "
                                                      "(short_descr_handle = gs_handle) "
                                                      " LIMIT :limit;";

static char f_mhsi_qc_search_query_event_handles[] = "SELECT "
                                                        "e_handle "
                                                        ",event_id "
                                                        ",duration "
                                                        ",c_handle "
                                                        ",genre_rating"
                                                        ",flags"
                                                    " FROM Event"
                                                    " WHERE "
                                                    " e_handle = :A ;" ; /* get the all info if e_handle matched */

static char f_mhsi_qc_search_query_genre[] = "SELECT "
                                               "e_handle "
                                             " FROM Event "
                                             " WHERE "
   /** always greater than current time */     " ((e_handle & 524287) > ?) AND "
                                               " (genre_rating & ?) = ? "
                                               " LIMIT ? ;";

static char f_mhsi_qc_search_query_evt_at_time_genre[] = "SELECT "
                                                        "E.e_handle "
                                                        ",E.event_id "
                                                        ",E.duration "
                                                        ",E.c_handle "
                                                        ",E.genre_rating"
                                                        ",E.flags"
                                                        ",E.binxml_fragment"
                                                        ",C.binxml_fragment"
                                                         " FROM Event AS E, Content AS C"
                                                         " WHERE "
       /* e_handle & END_TIME_MASK = e_handle & 524287*/    " ((E.e_handle & 524287) > ?) AND "
                                                            " (((E.e_handle & 524287) - E.duration) <= ? ) AND "
                                                            " (E.genre_rating & ?) = ? AND "
                                                            " (E.c_handle = C.c_handle) "
                                                            " LIMIT ? ;";

static char f_mhsi_qc_search_query_evt_at_time_genre_text_ins[] = "INSERT INTO "
                                                                     " res_db.str_res(gs_handle) "
                                                                  "SELECT "
                                                                     "e_handle "
                                                                  " FROM Event "
                                                                  " WHERE "
                                                                    " ((e_handle & 524287) > ?) AND " /* e_handle & END_TIME_MASK = e_handle & 524287*/
                                                                    " (((e_handle & 524287) - duration) <= ? ) AND "
                                                                    " (genre_rating & ?) = ? "
                                                                    " LIMIT ? ;";

static char f_mhsi_qc_search_query_evt_at_time_genre_text_res[] = "SELECT "
                                                                    "e_handle "
                                                                  " FROM String_Index,str_res"
                                                                  " WHERE "
                                                                    " e_handle = gs_handle AND "
                                                                    " name_handle IN ( "
                                                                  "SELECT "
                                                                    "gs_handle "
                                                                  " FROM String "
                                                                  " WHERE "
                                                                    " (string_type & ?) = ? AND "
                                                                    " string LIKE ? );";

static char f_mhsi_qc_search_query_evt_at_time[] = "SELECT "
                                                   "E.e_handle "
                                                   ",E.event_id "
                                                   ",E.duration "
                                                   ",E.c_handle "
                                                   ",E.genre_rating "
                                                   ",E.flags "
                                                   ",E.binxml_fragment "
                                                   ",C.binxml_fragment"
                                                   " FROM Event AS E, Content AS C"
                                                   " WHERE "
                                                  " ((E.e_handle & 524287) > ?) AND "
   /* e_handle & END_TIME_MASK = e_handle & 524287*/  " ((E.e_handle & 524287) > ?) AND "
                                                  " (((E.e_handle & 524287) - E.duration) <= ? ) AND "
                                                  " (E.c_handle = C.c_handle) "
                                                  " LIMIT ? ; ";

static char f_mhsi_qc_search_query_evt_text_at_time[] = "INSERT INTO "
                                                            " res_db.str_res(gs_handle) "
                                                        "SELECT "
                                                            "e_handle "
                                                        " FROM Event "
                                                        " WHERE "
   /* e_handle & END_TIME_MASK = e_handle & 524287*/        " ((e_handle & 524287) > ?) AND "
                                                            " (((e_handle & 524287) - duration) <= ? ) "
                                                            " LIMIT ? ;";

static char f_mhsi_qc_search_query_on_name_and_syn[] = "INSERT INTO str_res(gs_handle) "
                                                       "SELECT gs_handle "
                                                       "FROM String "
                                                       "WHERE (string like :str) AND "
                                                       "((string_type & :A = :B) OR (string_type & :C = :D)) "
                                                       "LIMIT :lim ;";

static char f_mhsi_qc_search_query_on_name_and_syn_handles[] = "SELECT DISTINCT "
                                                               "e_handle, "
                                                               "name_handle, "
                                                               "short_descr_handle "
                                                               "FROM String_Index, res_db.str_res "
                                                               "WHERE ((gs_handle = name_handle) "
                                                               "OR (gs_handle = short_descr_handle)) AND "
                                                               "((e_handle & 524287) > :curr_time) "
                                                               "LIMIT :lim ;";

static char f_mhsi_qc_search_query_on_name_and_syn_with_start_word[] =
                    "INSERT INTO res_db.str_res(gs_handle) "
                    "SELECT gs_handle "
                    "FROM String "
                    "WHERE "
                    "((upper(string) GLOB :X) OR (upper(string) GLOB :Y)) AND "
                    "((string_type & :A = :B) OR (string_type & :C = :D)) "
                    "LIMIT :lim ;";
#endif

static MHSI_QC_QUERY f_mhsi_qc_search_queries[] =
{
    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_TEMP_TABLE,
        f_mhsi_qc_search_query_temp_table
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_ATTACH_TEMP_DB,
        f_mhsi_qc_search_query_attach_temp_db
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_DETACH_TEMP_DB,
        f_mhsi_qc_search_query_detach_temp_db
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_DROP_TEMP_TABLE,
        f_mhsi_qc_search_query_drop_temp_table
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_ON_STRING,
        f_mhsi_qc_search_query_on_string
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_GENRE,
        f_mhsi_qc_search_query_genre
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME_GENRE,
        f_mhsi_qc_search_query_evt_at_time_genre
    },

    /**
     * Inserting e_handles temporarily from respective event database for the
     * matching genre combination and find the given inputted text matches in
     * required string databases and perform MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME_GENRE_TEXT_RESULT
     * query to fetch actual results.
     */
    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME_GENRE_TEXT_INSERT,
        f_mhsi_qc_search_query_evt_at_time_genre_text_ins
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME_GENRE_TEXT_RESULT,
        f_mhsi_qc_search_query_evt_at_time_genre_text_res
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME,
        f_mhsi_qc_search_query_evt_at_time
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_EVENT_TEXT_AT_TIME,
        f_mhsi_qc_search_query_evt_text_at_time
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_EVENT_HANDLES,
        f_mhsi_qc_search_query_event_handles
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_NAME_STRING_HANDLES,
        f_mhsi_qc_search_query_name_string_handles
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_SYN_STRING_HANDLES,
        f_mhsi_qc_search_query_synopsis_string_handles
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_EVT_NAME_SYNOPSIS,
        f_mhsi_qc_search_query_on_name_and_syn
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_EVT_NAME_SYNOPSIS_HANDLES,
        f_mhsi_qc_search_query_on_name_and_syn_handles
    },
    /*Add dummy query to avoid Impact on Existing projects*/
    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_CREATE_TEMP_DB,
        NULL
    },
    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_START_WORD_EVT_NAME_SYNOPSIS,
        f_mhsi_qc_search_query_on_name_and_syn_with_start_word
    },

    {
        (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_START_WORD_EVT_NAME,
        f_mhsi_qc_search_query_on_name_with_start_word
    }
};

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
    uint32_t verdict = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_CompareResultKey");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_PARAMS(("time1: %u | time2: %u | key1: %u | key2: %u | lcn1: %u | lcn2: %u",
                       key1->event_start_time,
                       key2->event_start_time,
                       key1->serv_index,
                       key2->serv_index,
                       key1->lcn,
                       key2->lcn));

    if(key1->event_start_time == key2->event_start_time)
    {

        if(true == MHSI_CFG_SortByLCNOverServiceIndex())
        {
            if(key1->lcn == key2->lcn)
            {
               verdict = MHSI_QC_EQUAL;
            }

            else if (key1->lcn > key2->lcn)
            {
                verdict = MHSI_QC_GREATER;
            }

            else
            {
                verdict = MHSI_QC_LESSER;
            }
        }
        else
        {
            if(key1->serv_index == key2->serv_index)
            {
               verdict = MHSI_QC_EQUAL;
            }

            else if (key1->serv_index > key2->serv_index)
            {
                verdict = MHSI_QC_GREATER;
            }

            else
            {
                verdict = MHSI_QC_LESSER;
            }
        }
    }

    else
    {
        if(key1->event_start_time > key2->event_start_time)
        {
            verdict = MHSI_QC_GREATER;
        }

        else
        {
            verdict = MHSI_QC_LESSER;
        }
    }

    MHSI_QC_LOG_FN_EXIT(verdict);
    return verdict;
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
    uint32_t l_index = (uint32_t)0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ReadyResultList");
    MHSI_QC_LOG_FN_ENTRY();

    /* Time and serv_index of result_key are initialised to
     * largest possible values to ease insetion.
     */
    search_data->result_pool[l_index].prev = NULL;
    search_data->result_pool[l_index].next = &(search_data->result_pool[l_index+(uint32_t)1]);
    search_data->result_pool[l_index].result_key.result_key_by_time.event_start_time = 0xFFFFFFFF;
    search_data->result_pool[l_index].result_key.result_key_by_time.serv_index = 0xFFFFFFFF;
    search_data->result_pool[l_index].result_key.result_key_by_time.lcn = 0xFFFFFFFF;
    search_data->result_list_head = search_data->result_pool;
    search_data->result_list_free = search_data->result_pool;

    for(l_index = (uint32_t)1; l_index < ((search_data->num_of_requested_results)- (uint32_t)1); l_index++)
    {
        search_data->result_pool[l_index].prev = &(search_data->result_pool[l_index-(uint32_t)1]);
        search_data->result_pool[l_index].next = &(search_data->result_pool[l_index+(uint32_t)1]);
        search_data->result_pool[l_index].result_key.result_key_by_time.event_start_time = 0xFFFFFFFF;
        search_data->result_pool[l_index].result_key.result_key_by_time.serv_index = 0xFFFFFFFF;
        search_data->result_pool[l_index].result_key.result_key_by_time.lcn = 0xFFFFFFFF;
    }

    search_data->result_pool[l_index].prev = &(search_data->result_pool[l_index-(uint32_t)1]);
    search_data->result_pool[l_index].next = NULL;
    search_data->result_pool[l_index].result_key.result_key_by_time.event_start_time = 0xFFFFFFFF;
    search_data->result_pool[l_index].result_key.result_key_by_time.serv_index = 0xFFFFFFFF;
    search_data->result_pool[l_index].result_key.result_key_by_time.lcn = 0xFFFFFFFF;


    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);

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
    uint32_t verdict = 0U;
    MHSI_QC_SEARCH_RESULT_POOL* temp_ptr = NULL;
    MHSI_QC_SEARCH_NORMAL_DATA *search_data = &session->search_data.normal;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetFreeResultNode");
    MHSI_QC_LOG_FN_ENTRY();

    if(NULL != search_data->result_list_free->next)
    {
        temp_ptr = search_data->result_list_free;
        search_data->result_list_free = search_data->result_list_free->next;

        if(NULL!= temp_ptr->prev)
        {
            temp_ptr->prev->next = search_data->result_list_free;
            search_data->result_list_free->prev = temp_ptr->prev;
        }

    }

    else
    {
        verdict = MHSI_QC_CompareResultKey(
                                &(search_data->result_list_free->result_key.result_key_by_time),
                                result_key);

        if(MHSI_QC_GREATER == verdict)
        {
            temp_ptr = search_data->result_list_free;
            search_data->result_list_free = search_data->result_list_free->prev;
            temp_ptr->prev->next = NULL;
            temp_ptr->prev = NULL;
        }
    }

    if(temp_ptr)
    {
        MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    }

    else
    {
        MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_NOT_OK);
    }

    return (void*)temp_ptr;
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
    MHSI_QC_SEARCH_NORMAL_DATA *search_data = &session->search_data.normal;
    MHSI_QC_SEARCH_RESULT_POOL* list = search_data->result_list_head;
    uint32_t verdict = 0U;

    /*
     * The results are inserted into the list in an ascending order
     * with respect to time, whilst the duplicates are ignored.
     */
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_InsertResultNode");
    MHSI_QC_LOG_FN_ENTRY();


    if(temp_ptr == list)
    {
        temp_ptr->result_key.result_key_by_time = *result_key;
        temp_ptr->result_handle_info = *search_handle_info;
        session->max_search_results_found += (uint32_t)1;
    }

    else
    {
        verdict = MHSI_QC_CompareResultKey(
                            &(list->result_key.result_key_by_time),
                            result_key);

        if(MHSI_QC_GREATER == verdict)
        {
            temp_ptr->result_key.result_key_by_time = *result_key;
            temp_ptr->result_handle_info = *search_handle_info;

            temp_ptr->prev = list->prev;
            temp_ptr->next = list;
            list->prev = temp_ptr;
            search_data->result_list_head = temp_ptr;

            if(session->search_data.normal.num_of_requested_results > session->max_search_results_found)
            {
                session->max_search_results_found += (uint32_t)1;
            }

        }

        else if(MHSI_QC_EQUAL == verdict)
        {
            /* If both the time and service index
             * match, the result is a duplicate and
             * shall not be added to the list
             */
            if(NULL != search_data->result_list_free->next)
            {
                search_data->result_list_free->next->prev = temp_ptr;
            }

            temp_ptr->next = search_data->result_list_free->next;
            search_data->result_list_free->next = temp_ptr;
            temp_ptr->prev = search_data->result_list_free;
        }

        else
        {
            while((list->next != NULL))
            {
                verdict = MHSI_QC_CompareResultKey(
                                    &(list->next->result_key.result_key_by_time),
                                    result_key);

                if(MHSI_QC_GREATER == verdict)
                {
                    temp_ptr->result_key.result_key_by_time = *result_key;
                    temp_ptr->result_handle_info = *search_handle_info;

                    temp_ptr->prev = list;
                    temp_ptr->next = list->next;
                    list->next->prev = temp_ptr;
                    list->next = temp_ptr;

                    if(session->search_data.normal.num_of_requested_results >
                                        session->max_search_results_found)
                    {
                        session->max_search_results_found += (uint32_t)1;
                    }

                    break;
                }

                else if(MHSI_QC_EQUAL == verdict)
                {
                    /* If both the time and  the service index
                     * match, the result is a duplicate and
                     * shall not be added to the list.
                     */
                    if(NULL != search_data->result_list_free->next)
                    {
                        search_data->result_list_free->next->prev = temp_ptr;
                    }

                    temp_ptr->next = search_data->result_list_free->next;
                    search_data->result_list_free->next = temp_ptr;
                    temp_ptr->prev = search_data->result_list_free;
                    break;
                }

                else
                {
                    list = list->next;
                }
            }

            if(NULL == list->next)
            {
                temp_ptr->result_key.result_key_by_time = *result_key;
                temp_ptr->result_handle_info = *search_handle_info;

                temp_ptr->next = list->next;
                list->next = temp_ptr;
                temp_ptr->prev = list;
                search_data->result_list_free = temp_ptr;

                if(session->search_data.normal.num_of_requested_results >
                    session->max_search_results_found)
                {
                    session->max_search_results_found += (uint32_t)1;
                }
            }
        }
    }

    MHSI_QC_LOG_INFO2(("results: %u", session->max_search_results_found));
    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);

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
    MHSI_QC_SEARCH_SESSION_MGMT *session =
            &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_DB_SLOT *str_slot = (MHSI_QC_DB_SLOT *)session->reserved;
    uint32_t *no_of_results = &(session->search_data.normal.no_of_string_ind_results);
    MHSI_QC_SEARCH_STRING_INDEX_INFO* string_ind_info = &session->search_data.normal.string_ind_info[*no_of_results];
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t                    s_handle = 0U;
    MHSI_API_SERVICE_REF        sref;
    uint16_t                    skey;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_StoreStringIndexInformationIntocache");
    MHSI_QC_LOG_FN_ENTRY();

    new_job_pl = new_job_pl;
    
    s_handle = e_handle >> SERVICE_HDL_INDEX_SHIFT;
    if (true == MHSI_CFG_UsingServiceKeyReference())
    {
        status = MHSI_QC_GetServiceKeyByHdl(s_handle, &skey);
    }
    else
    {
        status = MHSI_QC_GetServiceRefByHdl(s_handle, &sref);
    }
    
    if (MHSI_INT_STATUS_OK == status)
    {
        string_ind_info->e_handle       = e_handle;
        string_ind_info->name_handle = name_handle;
        string_ind_info->descr_handle = short_descr_handle;
        string_ind_info->start_date_time = str_slot->db_mgmt.start_date_time;
        string_ind_info->end_date_time = str_slot->db_mgmt.end_date_time;
        (*no_of_results)++;

        MHSI_QC_LOG_INFO3(("eH %u nameH %u descH %u Seg startT %u endT %u results %u",
                            e_handle,
                            name_handle,
                            short_descr_handle,
                            str_slot->db_mgmt.start_date_time,
                            str_slot->db_mgmt.end_date_time,
                            *no_of_results));
        if(*no_of_results == MHSI_QC_MAX_SEARCH_RESULTS)
        {
            /* This is to stop results: but its not expected as query itself is restricted */
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }
    else
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* event_db_slot = NULL;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_SEARCH_SESSION_MGMT *session =
            &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
                                    &session->search_data.normal;
    MHSI_QC_SEARCH_STRING_INDEX_INFO * string_index_info;
    MHSI_QC_BIND binds[2];
    MHSI_QC_SEARCH_QUERY_TYPE query_type;
    MHSI_QC_SEARCH_HANDLE_INFO search_handle_info = {0U};
    uint32_t evt_start_time = 0;
    uint32_t no_of_results;
    uint8_t no_of_binds;
    bool mutex_locked = (bool)false;
    bool add_to_cache = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ProcessResultForEventInformation");
    MHSI_QC_LOG_FN_ENTRY();

    new_job_pl = new_job_pl;

    for(no_of_results = 0U; no_of_results < session->search_data.normal.no_of_string_ind_results; no_of_results++)
    {
        /* result set stored by string index calback */
        string_index_info = &session->search_data.normal.string_ind_info[no_of_results];

        /**
         * Finalise the Search prepared statement for event handles only
         * because this is the only one query which is repeated called for
         * getting event information for serahc result, this if will be
         * entered only when atleast a result is already processed
         */
        if((search_data->prep_stat_event_handles != NULL) &&
           (string_index_info->end_date_time != search_handle_info.seg_end_time))
        {
            /* Finalize only if we are moving to another event DB file */
            db_status = DBENGINE_API_Finalize(search_data->prep_stat_event_handles);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("DBENGINE_API_Finalize Failed: %d, %s",
                                    db_status,
                                    MHSI_QC_DBErrorMsg(event_db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                search_data->prep_stat_event_handles = NULL;
            }
        }

        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
        slot_crit.db_crit.date_time = string_index_info->start_date_time;
        slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

        status = MHSI_QC_FetchDB(
                        MHSI_INT_FILE_TYPE_EVENT,
                        &event_db_slot,
                        &slot_crit,
                        (MHSI_CC_FILE_INFO*)NULL);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."));
            break;
        }

        status = MHSI_QC_LockDBMutex(
                                &(event_db_slot->db_mutex));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[0].value.integer = (uint32_t)string_index_info->e_handle;
        no_of_binds = 1;

        /* assign query type as event handle. so that only we can retrieve all event info in one shot */
        query_type = MHSI_QC_SEARCH_QUERY_TYPE_EVENT_HANDLES;

        MHSI_QC_LOG_INFO1(("query %u e_handle %u name %u syn %u start %u end %u combo %u no_of_binds %u",
                        query_type,
                        string_index_info->e_handle,
                        string_index_info->name_handle,
                        string_index_info->descr_handle,
                        string_index_info->start_date_time,
                        string_index_info->end_date_time,
                        search_criteria->search_element.basic_event->search_combo,
                        no_of_binds));

        if(search_data->prep_stat_event_handles == NULL)
        {
            db_status = DBENGINE_API_Prepare(
                            event_db_slot->db_handle,
                            f_mhsi_qc_search_queries[query_type].query_string,
                            -1,
                            &search_data->prep_stat_event_handles,
                            NULL);
        }
        else
        {
            db_status = DBENGINE_API_STATUS_OK;
        }

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Prepare Failed: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(event_db_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }


        status = MHSI_QC_BindValues(
                            event_db_slot->db_handle,
                            search_data->prep_stat_event_handles,
                            no_of_binds,
                            &binds[0]);

        if (MHSI_INT_STATUS_OK != status)
        {
            status = MHSI_INT_STATUS_NOT_OK;
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
            break;
        }

        search_handle_info.seg_start_time = string_index_info->start_date_time;
        search_handle_info.seg_end_time = string_index_info->end_date_time;
        search_handle_info.record = 0xFFFFFFFF;
        search_handle_info.replay = 0xFFFFFFFF;
        search_handle_info.e_handle = (uint32_t)string_index_info->e_handle;

        /* search_handle_info is passed as a arg. so that only we can fill
         * e_handle, event_id, duration, c_handle, event_rating, content_nibbles
         * user_nibbles, flags fields in search_handle_info during sql callback
         */
        status = MHSI_QC_DB_ExecPrepStmt(
                                search_data->prep_stat_event_handles,
                                (void*)&search_handle_info,
                                NULL,
                                (MHSI_QC_DB_PrepStmtCallBack)
                                    MHSI_QC_ExecuteSearchForEventHandlesCallback);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed."));
            break;
        }

        if(search_handle_info.duration != 0U) /* Insert only if duration is available */
        {
            MHSI_QC_COMPUTE_START_TIME(
                                    evt_start_time,
                                    search_handle_info.e_handle,
                                    search_handle_info.seg_start_time,
                                    search_handle_info.duration);

            if(MHSI_IS_STATUS_SET(search_criteria->search_element.basic_event->search_combo,
                                                    MHSI_API_SEARCH_ON_EVENT_BETWEEN_TIME))
            {
                if(evt_start_time <
                    search_criteria->search_element.basic_event->input_time.events_between_time.event_end_date_time)
                {
                    add_to_cache = true;
                }
                else
                {
                    add_to_cache = false;
                }
            }
            else
            {
                add_to_cache = true;
            }

            if(add_to_cache)
            {
                MHSI_QC_LOG_INFO1(("1 e_handle %u name %u syn %u start_date_time %u end_date_time %u",
                                search_handle_info.e_handle,
                                search_handle_info.name_handle,
                                search_handle_info.descr_handle,
                                search_handle_info.seg_start_time,
                                search_handle_info.seg_end_time));

                (void)MHSI_QC_StoreResultNode(session,
                                               &search_handle_info,
                                               string_index_info->name_handle,
                                               string_index_info->descr_handle);
            }
        }
        else
        {
            status = MHSI_INT_STATUS_OK;
        }

        if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(event_db_slot->db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }

        mutex_locked = (bool)false;

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, event_db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if(search_data->prep_stat_event_handles != NULL)
    {
        db_status = DBENGINE_API_Finalize(search_data->prep_stat_event_handles);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Finalize Failed: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(event_db_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {
            search_data->prep_stat_event_handles = NULL;
        }
    }

    if(event_db_slot)
    {
        if(mutex_locked)
        {
            if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(event_db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, event_db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_QC_SEARCH_RESULT_POOL* temp_ptr = NULL;
    MHSI_QC_SEARCH_RESULT_KEY   result_key;
    MHSI_API_SERVICE_REF        sref;
    uint16_t                    skey;
    uint32_t                    s_handle = 0U;
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_StoreResultNode");
    MHSI_QC_LOG_FN_ENTRY();

    if(search_handle_info->e_handle != 0xFFFFFFFF)
    {
            /* Store the start time of the event. */
        MHSI_QC_COMPUTE_START_TIME(
                                result_key.event_start_time,
                                search_handle_info->e_handle,
                                search_handle_info->seg_start_time,
                                search_handle_info->duration)

        result_key.serv_index = ((uint32_t)search_handle_info->e_handle >> SERVICE_HDL_INDEX_SHIFT);

        s_handle = ((uint32_t)search_handle_info->e_handle >> SERVICE_HDL_INDEX_SHIFT);
        if (true == MHSI_CFG_UsingServiceKeyReference())
        {
            status = MHSI_QC_GetServiceKeyByHdl(s_handle, &skey);
        }
        else
        {
            status = MHSI_QC_GetServiceRefByHdl(s_handle, &sref);
        }

        if (MHSI_INT_STATUS_OK == status)
        {
            MHSI_QC_GetLcnByHdl(s_handle,&result_key.lcn);
            /* check if the service of the e_handle belongs to the bqt */
            /* Extract the s_handle */

            temp_ptr = (MHSI_QC_SEARCH_RESULT_POOL*)MHSI_QC_GetFreeResultNode(
                                                                        session,
                                                                        &result_key);
            if(temp_ptr)
            {
            /* get the triplet */
                search_handle_info->name_handle = (uint32_t)name_handle;
                search_handle_info->descr_handle = (uint32_t)short_descr_handle;

                MHSI_QC_InsertResultNode(
                                        session,
                                        temp_ptr,
                                        &result_key,
                                        search_handle_info);
            }
        }
        else
        {
            MHSI_QC_LOG_FATAL(("MHSI_QC_GetServiceProperties Failed status: %d ehan %u seg_s %u dur %u",
                                status,
                                search_handle_info->e_handle,
                                search_handle_info->seg_start_time,
                                search_handle_info->duration));
            status = MHSI_INT_STATUS_OK;
        }
    }
    else
    {
        MHSI_QC_LOG_ERROR(("Result e_handle is still 0x%X ", search_handle_info->e_handle));
    }

    return status;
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
    MHSI_QC_SEARCH_NORMAL_DATA *search_data = &session->search_data.normal;
    MHSI_QC_SEARCH_RESULT_POOL* list = search_data->result_list_head;
    int32_t min_name_length = 0, comp_result = 0;

    /*
     * The results are inserted into the list in an ascending order
     * with respect to event name.
     */
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_InsertResultNodeSortByName");
    MHSI_QC_LOG_FN_ENTRY();

    if(temp_ptr == list)
    {
        temp_ptr->result_key.result_key_by_name = *result_key;
        temp_ptr->result_handle_info = *search_handle_info;
        session->max_search_results_found += (uint32_t)1;
    }
    else
    {
        temp_ptr->result_key.result_key_by_name = *result_key;
        temp_ptr->result_handle_info = *search_handle_info;

        while(list != search_data->result_list_free)
        {
            min_name_length =
                ((int32_t)temp_ptr->result_key.result_key_by_name.event_name_len >= (int32_t)list->result_key.result_key_by_name.event_name_len)?
                (int32_t)list->result_key.result_key_by_name.event_name_len:(int32_t)temp_ptr->result_key.result_key_by_name.event_name_len;

            comp_result = memcmp(temp_ptr->result_key.result_key_by_name.event_name,
                                 list->result_key.result_key_by_name.event_name,
                                 (size_t)min_name_length);

            if (comp_result < 0)
            {
                if (list->prev != NULL)
                {
                    list->prev->next = temp_ptr;
                }
                else
                {
                    search_data->result_list_head = temp_ptr;
                }

                temp_ptr->prev = list->prev;
                temp_ptr->next = list;
                list->prev = temp_ptr;
                break;
            }
            else
            {
                list = list->next;
            }
        }
        if (list == search_data->result_list_free)
        {
            list->prev->next = temp_ptr;
            temp_ptr->next = list;
            temp_ptr->prev = list->prev;
            list->prev = temp_ptr;
        }

        if(session->search_data.normal.num_of_requested_results >
                                    session->max_search_results_found)
        {
            session->max_search_results_found += (uint32_t)1;
        }
    }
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_NORMAL_DATA *search_data = &session->search_data.normal;
    MHSI_QC_SEARCH_RESULT_POOL* temp_ptr = NULL;
    MHSI_QC_SEARCH_NAME_RESULT_KEY result_key;
    MHSI_API_SERVICE_REF        sref;
    uint16_t                    skey;
    uint32_t                    s_handle = 0U;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ProcessResultByName");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        (void)MHSI_QC_GetString(MHSI_QC_STRING_TYPE_EVENT_NAME,
                                gs_handle[0],
                                result_key.event_name,
                                NULL,
                                &result_key.event_name_len);

        /* Get Free node from Result pool */
        if(NULL != search_data->result_list_free->next)
        {
            temp_ptr = search_data->result_list_free;
            search_data->result_list_free = search_data->result_list_free->next;

            if(NULL!= temp_ptr->prev)
            {
                temp_ptr->prev->next = search_data->result_list_free;
                search_data->result_list_free->prev = temp_ptr->prev;
            }
            temp_ptr->next = NULL;
            temp_ptr->prev = NULL;
        }

        if(temp_ptr)
        {
            /* check if the service of the e_handle belongs to the
             * bouquet using the s_handle */
            s_handle = ((uint32_t)(search_handle_info->e_handle) >> SERVICE_HDL_INDEX_SHIFT);
            if (true == MHSI_CFG_UsingServiceKeyReference())
            {
                status = MHSI_QC_GetServiceKeyByHdl(s_handle, &skey);
            }
            else
            {
                status = MHSI_QC_GetServiceRefByHdl(s_handle, &sref);
            }

            if (MHSI_INT_STATUS_OK == status)
            {
                search_handle_info->name_handle = (uint32_t)gs_handle[0];
                search_handle_info->descr_handle = (uint32_t)gs_handle[1];

                MHSI_QC_InsertResultNodeSortByName(
                                        session,
                                        temp_ptr,
                                        &result_key,
                                        search_handle_info);
            }
            else
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_GetService %u Failed status: %d",
                                   s_handle,
                                   status));
                status = MHSI_INT_STATUS_OK;
            }
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CONFIG_STORAGE_INFO storage_cfg_info;
    char db_name[MHSI_QC_MAX_TEMP_DB_NAME_LEN] = {0};
    DBENGINE_API_DbContext *db_handle = NULL;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                &g_mhsi_qc_search_sessions[search_handle];
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_CreateTempDB");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
#ifdef MHSI_FS_POSIX_USED
            (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);
            if(strcmp((char*)storage_cfg_info.temp_path, "") != 0)
            {
                (void)snprintf(db_name, MHSI_QC_MAX_TEMP_DB_NAME_LEN, "%s%s%u.db", storage_cfg_info.path, storage_cfg_info.temp_path, search_handle);
            }
            else
            {
                (void)snprintf(db_name, MHSI_QC_MAX_TEMP_DB_NAME_LEN, "%u.db", search_handle);
            }
#else
            (void)snprintf(db_name, MHSI_QC_MAX_TEMP_DB_NAME_LEN, "%u.db", search_handle);
#endif

        /**
         * Create temp database to store e_handle's
         */
        db_status = DBENGINE_API_Open(db_name, &db_handle);
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Open: %s db_name open failed: %u, %s",
                                db_name,
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /*
         * SET PRAGMA journal_mode to OFF so that journal file shall not be
         * created.
         */
        db_status = DBENGINE_API_Exec(
                        db_handle,
                        (char*)"PRAGMA journal_mode=OFF;",
                        NULL,
                        NULL,
                        NULL);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec to set PRAGMA journal_mode failed."
                              " status: %d err_msg: %s", db_status,
                              MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /*
         * SET PRAGMA cache_size to '-1' so that SQLite shall reserve the memory
         * to hold only one page, and any insertion operation to database shall
         * be flushed immediately to file system once a page is complete.
         */
        db_status = DBENGINE_API_Exec(
                        db_handle,
                        (char*)"PRAGMA cache_size=-1;",
                        NULL,
                        NULL,
                        NULL);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec to set PRAGMA cache_size failed."
                              " status: %d err_msg: %s", db_status,
                              MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /**
         * Update the status for the session that db opened..
         */
        MHSI_QC_SET_SEARCH_DB_STATE(
            search_session->db_state,
            (uint32_t)MHSI_QC_SEARCH_QUERY_TYPE_CREATE_TEMP_DB);

        /**
         * Create temp table also
         */
        db_status = DBENGINE_API_Exec(db_handle,
                    f_mhsi_qc_search_queries[MHSI_QC_SEARCH_QUERY_TYPE_TEMP_TABLE].query_string,
                    NULL,
                    NULL,
                    NULL);
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec failed: %u, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
    }while(flag);

    /**
     * Close the database, as it shall be used only with ATTACH..
     */
    if(db_handle)
    {
        db_status = DBENGINE_API_Close(db_handle);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Close failed: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CONFIG_STORAGE_INFO storage_cfg_info;
    char db_name[MHSI_QC_MAX_TEMP_DB_NAME_LEN] = {0};
    char query_string[128] = {0};
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_AttachTempDB");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
#ifdef MHSI_FS_POSIX_USED
            (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);
            if(strcmp((char*)storage_cfg_info.temp_path, "") != 0)
            {
                (void)snprintf(db_name, MHSI_QC_MAX_TEMP_DB_NAME_LEN, "%s%s%u.db", storage_cfg_info.path, storage_cfg_info.temp_path, search_handle);
            }
            else
            {
                (void)snprintf(db_name, MHSI_QC_MAX_TEMP_DB_NAME_LEN, "%u.db", search_handle);
            }
#else
            (void)snprintf(db_name, MHSI_QC_MAX_TEMP_DB_NAME_LEN, "%u.db", search_handle);
#endif

        snprintf(query_string,
                 sizeof(query_string),
                 f_mhsi_qc_search_queries[MHSI_QC_SEARCH_QUERY_TYPE_ATTACH_TEMP_DB].query_string,
                 db_name);

        db_status = DBENGINE_API_Exec(db_handle,
                                query_string,
                                NULL,
                                NULL,
                                NULL);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec failed: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_Exec(db_handle,
                                "PRAGMA res_db.cache_size=-1",
                                NULL,
                                NULL,
                                NULL);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec failed: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_Exec(db_handle,
                                "PRAGMA res_db.journal_mode=OFF",
                                NULL,
                                NULL,
                                NULL);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec failed: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_DetachTempDB");
    MHSI_QC_LOG_FN_ENTRY();

    search_handle = search_handle;

    db_status = DBENGINE_API_Exec(db_handle,
                    f_mhsi_qc_search_queries[
                        MHSI_QC_SEARCH_QUERY_TYPE_DETACH_TEMP_DB].query_string,
                    NULL,
                    NULL,
                    NULL);

    if (DBENGINE_API_STATUS_OK != db_status)
    {
        MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec failed: %d, %s",
                            db_status,
                            MHSI_QC_DBErrorMsg(db_handle)));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CONFIG_STORAGE_INFO storage_cfg_info;
    char db_name[MHSI_QC_MAX_TEMP_DB_NAME_LEN] = {0};
    DBENGINE_API_DbContext *db_handle = NULL;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                &g_mhsi_qc_search_sessions[search_handle];
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_DropTempDB");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if (MHSI_QC_GET_SEARCH_DB_STATE(
                search_session->db_state,
                MHSI_QC_SEARCH_QUERY_TYPE_CREATE_TEMP_DB))
        {
#ifdef MHSI_FS_POSIX_USED
            (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);
            if(strcmp((char*)storage_cfg_info.temp_path, "") != 0)
            {
                (void)snprintf(db_name, MHSI_QC_MAX_TEMP_DB_NAME_LEN, "%s%s%u.db", storage_cfg_info.path, storage_cfg_info.temp_path, search_handle);
            }
            else
            {
                (void)snprintf(db_name, MHSI_QC_MAX_TEMP_DB_NAME_LEN, "%u.db", search_handle);
            }
#else
            (void)snprintf(db_name, MHSI_QC_MAX_TEMP_DB_NAME_LEN, "%u.db", search_handle);
#endif

            db_status = DBENGINE_API_Open(db_name, &db_handle);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("DBENGINE_API_Open: %s db_name open failed: %d, %s",
                                    db_name,
                                    db_status,
                                    MHSI_QC_DBErrorMsg(db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_Exec(db_handle,
                            f_mhsi_qc_search_queries[MHSI_QC_SEARCH_QUERY_TYPE_DROP_TEMP_TABLE].query_string,
                            NULL,
                            NULL,
                            NULL);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec: failed for:%s, status %d, err: %s",
                                    db_name,
                                    db_status,
                                    MHSI_QC_DBErrorMsg(db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }
    }while(flag);

    if(db_handle)
    {
        db_status = DBENGINE_API_Close(db_handle);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Close: failed: 0x%08X - %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
        }
        /* Delete the file when search finishes: as the search inside search is
         * always a new search for MHSI: and there is no need of keeping the old
         * search DB file */
        if (MHSI_QC_GET_SEARCH_DB_STATE(
                search_session->db_state,
                MHSI_QC_SEARCH_QUERY_TYPE_CREATE_TEMP_DB))
        {
            status = MHSI_CC_IFToQC_DeleteFile(db_name);
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_PrepareSearchQueryOnStringDB
 ******************************************************************************/
 /*!
 *  @brief          This function is used to prepare the query.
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
static MHSI_INT_STATUS MHSI_QC_PrepareSearchQueryOnStringDB(DBENGINE_API_DbContext *db_handle,const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
            (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
            &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
            &search_session->search_data.normal;
    MHSI_QC_SEARCH_QUERY_TYPE query_type;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PrepareSearchQueryOnStringDB");
    MHSI_QC_LOG_FN_ENTRY();

    if ((search_criteria->search_element.basic_event->search_combo &
                MHSI_API_SEARCH_ON_EVENT_NAME) &&
        (search_criteria->search_element.basic_event->search_combo &
                MHSI_API_SEARCH_ON_EVENT_SYNOPSIS))
    {
        if(search_criteria->search_element.basic_event->search_type == MHSI_API_SEARCH_TYPE_WORD)
        {
            query_type = MHSI_QC_SEARCH_QUERY_TYPE_START_WORD_EVT_NAME_SYNOPSIS;
        }
        else
        {
            query_type = MHSI_QC_SEARCH_QUERY_TYPE_EVT_NAME_SYNOPSIS;
        }
    }
    else
    {
        if(search_criteria->search_element.basic_event->search_type == MHSI_API_SEARCH_TYPE_WORD)
        {
            query_type = MHSI_QC_SEARCH_QUERY_TYPE_START_WORD_EVT_NAME;
        }
        else
        {
            query_type = MHSI_QC_SEARCH_QUERY_TYPE_ON_STRING;
        }
    }
    db_status = DBENGINE_API_Prepare(db_handle,
                    f_mhsi_qc_search_queries[query_type].query_string,
                    -1,
                    &search_data->prep_stat_string_search,
                    NULL);
    if( DBENGINE_API_STATUS_OK != db_status )
    {
        MHSI_QC_LOG_ERROR(("Prepare failed for Query index %d. "
                           "status: 0x%08X\n err_msg:%s",
                           query_type,
                           db_status,
                           MHSI_QC_DBErrorMsg(db_handle)));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}
/*******************************************************************************
 *  Function Name : MHSI_QC_BindSearchOnStringDB
 ******************************************************************************/
 /*!
 *  @brief          This function binds the inputed string and other critera param
 *                  corresponding string queries.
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

static MHSI_INT_STATUS MHSI_QC_BindSearchOnStringDB(DBENGINE_API_DbContext *db_handle,const MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl)
{
    char input_string[MHSI_MAX_EVT_NAME_LEN] = {0};
    char input_string2[MHSI_MAX_EVT_NAME_LEN] = {0};
    int32_t input_text_length = 0;
    int32_t count = 0;
    char *input_text_p = input_string;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
            (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
            &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
            &search_session->search_data.normal;
    MHSI_QC_BIND binds[10];
    uint8_t no_of_binds = 0;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BindSearchOnStringDB");
    MHSI_QC_LOG_FN_ENTRY();

    switch(search_criteria->search_element.basic_event->search_type)
    {
        case MHSI_API_SEARCH_TYPE_WORD:
        {
            input_text_length =
            (int32_t)strlen(search_criteria->search_element.basic_event->input_text);
            if (input_text_length > (MHSI_MAX_EVT_NAME_LEN - 2))
            {
                input_text_length = MHSI_MAX_EVT_NAME_LEN - 2;
            }
            /*"xyz*" where "xyz" is input string*/
            /*input_text_p is ptr to input_string */
            memcpy(input_text_p,
                   search_criteria->search_element.basic_event->input_text,
                   (size_t)input_text_length);
            for (;count<= input_text_length;count++)
            {
                if ((input_text_p[count] >= LOWER_CASE_A_ASCII) && 
                    (input_text_p[count] <= LOWER_CASE_Z_ASCII))
                {
                    input_text_p[count] = input_text_p[count]- UPPER_LOWER_CASE_DIFF;
                }
            }
            input_text_p += input_text_length;
            memcpy(input_text_p, "*", (size_t)1);
            binds[0].type = MHSI_QC_BIND_TYPE_STRING;
            binds[0].value.string = input_string;
            binds[0].length = (uint32_t)strlen(input_string);
            /*"*[, .:]xyz*" where input string is "xyz"*/
            /*input_text_p intialize ptr to input_string2 */
            input_text_p = input_string2;
            memcpy(input_text_p, "*[, .:]", (size_t)strlen("*[, .:]"));
            input_text_p +=(int32_t) strlen("*[, .:]");
            memcpy(input_text_p,
                   search_criteria->search_element.basic_event->input_text,
                   (size_t)input_text_length);
            for (count = 0;count<= input_text_length;count++)
            {
                if(input_text_p[count]>= LOWER_CASE_A_ASCII && input_text_p[count]<=LOWER_CASE_Z_ASCII)
                {
                    input_text_p[count] = input_text_p[count]- UPPER_LOWER_CASE_DIFF;
                }
            }
            input_text_p += input_text_length;
            memcpy(input_text_p, "*", (size_t)1);
            binds[1].type = MHSI_QC_BIND_TYPE_STRING;
            binds[1].value.string = input_string2;
            binds[1].length = (uint32_t)strlen(input_string2);
            no_of_binds = 2;
        }
        break;
        case MHSI_API_SEARCH_TYPE_WILD_CARD:
        {
            input_text_length =
            (int32_t)strlen(search_criteria->search_element.basic_event->input_text);
            /*
             *  The wildcard specifiers - % - at the beginning and end of the
             *  search input and the NULL will consume three characters.
             */
            if(input_text_length > (MHSI_MAX_EVT_NAME_LEN - 3))
            {
                input_text_length = MHSI_MAX_EVT_NAME_LEN - 3;
            }
            memcpy(input_text_p, "%", (size_t)1);
            input_text_p += 1;
            memcpy(input_text_p,
            search_criteria->search_element.basic_event->input_text,
            (size_t)input_text_length);
            input_text_p += input_text_length;
            memcpy(input_text_p, "%", (size_t)1);
            binds[0].type = MHSI_QC_BIND_TYPE_STRING;
            binds[0].value.string = input_string;
            binds[0].length = (uint32_t)strlen(input_string);
            no_of_binds = 1;
        }
        break;
        case MHSI_API_SEARCH_TYPE_START_WITH:
        {
            input_text_length =
            (int32_t)strlen(search_criteria->search_element.basic_event->input_text);

           /*
            *  The wildcard specifiers - % - at the end of the
            *  search input and the NULL will consume two characters.
            */
            if (input_text_length > (MHSI_MAX_EVT_NAME_LEN - 2))
            {
                input_text_length = MHSI_MAX_EVT_NAME_LEN - 2;
            }
            memcpy(input_text_p,
                   search_criteria->search_element.basic_event->input_text,
                   (size_t)input_text_length);
            input_text_p += input_text_length;
            memcpy(input_text_p, "%", (size_t)1);
            binds[0].type = MHSI_QC_BIND_TYPE_STRING;
            binds[0].value.string = input_string;
            binds[0].length = (uint32_t)strlen(input_string);
            no_of_binds = 1;
        }
        break;

        case MHSI_API_SEARCH_TYPE_START:
        case MHSI_API_SEARCH_TYPE_END:
        default:
        MHSI_QC_LOG_FATAL(("Invalid search_type"));
        break;
    }
   /**
    * Bind the string type based on the request
    */
    if ((search_criteria->search_element.basic_event->search_combo &
    MHSI_API_SEARCH_ON_EVENT_NAME) &&
    (search_criteria->search_element.basic_event->search_combo &
    MHSI_API_SEARCH_ON_EVENT_SYNOPSIS))
    {
        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = (uint32_t)MHSI_QC_STRING_TYPE_EVENT_NAME;

        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = (uint32_t)MHSI_QC_STRING_TYPE_EVENT_NAME;

        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = (uint32_t)MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS;

        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = (uint32_t)MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS;

        /* max search word should be 1000. so that only we wont miss any services to search*/
        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = MHSI_QC_MAX_SEARCH_RESULTS;
    }
    else if ((search_criteria->search_element.basic_event->search_combo &
    MHSI_API_SEARCH_ON_EVENT_NAME))
    {
        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = (uint32_t)MHSI_QC_STRING_TYPE_EVENT_NAME;

        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = (uint32_t)MHSI_QC_STRING_TYPE_EVENT_NAME;

        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = MHSI_QC_MAX_SEARCH_RESULTS;
    }
    else if ((search_criteria->search_element.basic_event->search_combo &
    MHSI_API_SEARCH_ON_EVENT_SYNOPSIS))
    {
        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = (uint32_t)MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS;

        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = (uint32_t)MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS;

        binds[no_of_binds].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[no_of_binds++].value.integer = MHSI_QC_MAX_SEARCH_RESULTS;
    }
    else
    {
        status = status;        /* To deal with Klocwork */
    }
    status = MHSI_QC_BindValues(
        db_handle,
        search_data->prep_stat_string_search,
        no_of_binds,
        &binds[0]);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
            &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
            &search_session->search_data.normal;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExecuteSearchOnStringDB");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        status = MHSI_QC_PrepareSearchQueryOnStringDB(db_handle,new_job_pl);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Prepare Failed: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        status = MHSI_QC_BindSearchOnStringDB(db_handle,new_job_pl);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
            break;
        }
        /**
        * Execute the search statement
        */
        status = MHSI_QC_DB_ExecPrepStmt(search_data->prep_stat_string_search,
                                         NULL, NULL, NULL);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                status,
                                MHSI_QC_DBErrorMsg(db_handle)));
        }
    }while (flag);
    /**
     * Finalise the Search prepared statement
     */
    if (search_data->prep_stat_string_search)
    {
        db_status = DBENGINE_API_Finalize(search_data->prep_stat_string_search);
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl = (MHSI_QC_NEW_JOB_PAYLOAD *)p_arg;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExecuteSearchOnStringIndexCallback");
    MHSI_QC_LOG_FN_ENTRY();

    str_val = str_val;
    str_len = str_len;
    results = results;
    argc    = argc;

    /* MHSI_QC_RESULT_ELEMENT_0 is the e_handle from the String_Index table. */
    /* MHSI_QC_RESULT_ELEMENT_1 is the name_handle from the String_Index table. */
    /* MHSI_QC_RESULT_ELEMENT_2 is the short_descr_handle from the String_Index table. */

    status = MHSI_QC_StoreStringIndexInformationIntocache(
                            new_job_pl,
                            int_val[MHSI_QC_RESULT_ELEMENT_0],
                            int_val[MHSI_QC_RESULT_ELEMENT_1],
                            int_val[MHSI_QC_RESULT_ELEMENT_2]);

    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return status;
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
    MHSI_QC_SEARCH_HANDLE_INFO* param;
    int32_t col_index;


    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExecuteSearchForEventHandlesCallback");
    MHSI_QC_LOG_PARAMS(("Entry"));

    /*
     * SELECT e_handle, event_id, duration, c_handle, genre_rating, flags, group_id
     * FROM Event WHERE (e_handle = ?);
     */

    str_val = str_val;
    str_len = str_len;
    int_val = int_val;
    result  = result;

    if(p_arg)
    {
        param = (MHSI_QC_SEARCH_HANDLE_INFO*)p_arg;

        for(col_index = 0; col_index < argc; col_index++)
        {
            switch(col_index)
            {
                case MHSI_QC_RESULT_ELEMENT_0:
                {
                    param->e_handle = (uint32_t)int_val[col_index];
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_1:
                {
                    param->event_id = (uint16_t)int_val[col_index];
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_2:
                {
                    param->duration = (uint32_t)int_val[col_index];
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_3:
                {
                    param->c_handle = (uint32_t)int_val[col_index];
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_4:
                {
                    param->event_rating = (uint8_t)((uint32_t)int_val[col_index] & (uint8_t)0xFF);

                    param->content_nibbles = (uint8_t)(((uint32_t)int_val[col_index] >> CONTENT_NIBBLES_SHIFT)
                                                                            & (uint8_t)0xFF);
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_5:
                {
                    param->user_nibbles = (uint8_t)((uint32_t)int_val[col_index] & USER_NIBBLES_MASK);
                    param->flags = (uint32_t)int_val[col_index];
                }
                break;

                case MHSI_QC_RESULT_ELEMENT_7:
                {
                    param->group_id = (uint32_t)int_val[col_index];
                }
                break;

                default:
                {
                }
                break;

            }
        }
    }

    MHSI_QC_LOG_RETURN(("Exit."));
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
    MHSI_QC_NEW_JOB_PAYLOAD *new_job_pl = (MHSI_QC_NEW_JOB_PAYLOAD *)p_arg;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                        &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_DB_SLOT *evt_slot = (MHSI_QC_DB_SLOT *)search_session->reserved;
    MHSI_QC_SEARCH_HANDLE_INFO param;
    int32_t col_index;
    char* fragment = NULL;
    MHSI_QC_EVENT_SCHEMA_FIELDS event_fields;
    MHSI_QC_CONTENT_SCHEMA_FIELDS content;
    MHSI_QC_BINXML_PARAM binxml_param;
    int32_t gs_handle[2] = {0};
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExecuteSearchOnEventCallback");
    MHSI_QC_LOG_FN_ENTRY();

    str_val = str_val;
    str_len = str_len;
    argc    = argc;
    result  = result;

    param.seg_start_time = evt_slot->db_mgmt.start_date_time;
    param.seg_end_time = evt_slot->db_mgmt.end_date_time;
    param.record = 0xFFFFFFFF;
    param.replay = 0xFFFFFFFF;
    param.e_handle = 0xFFFFFFFF;

    for(col_index = 0; col_index < argc; col_index++)
    {
        switch(col_index)
        {
            case MHSI_QC_RESULT_ELEMENT_0:
            {
                param.e_handle = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_1:
            {
               param.event_id = (uint16_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_2:
            {
                param.duration = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_3:
            {
                param.c_handle = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_4:
            {
                param.event_rating = (uint8_t)((uint32_t)int_val[col_index] & (uint8_t)0xFF);

                param.content_nibbles = (uint8_t)(((uint32_t)int_val[col_index] >> CONTENT_NIBBLES_SHIFT)
                                                                        & (uint8_t)0xFF);
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_5:
            {
                param.user_nibbles = (uint8_t)((uint32_t)int_val[col_index] & USER_NIBBLES_MASK);
                param.flags = (uint32_t)int_val[col_index];
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_6:
            {
                if(str_val[MHSI_QC_RESULT_ELEMENT_6])
                {
                    fragment = (char*)MHSI_QC_MALLOC(
                                            (uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_6] + 1U);
                    if(fragment)
                    {
                        memcpy(
                            fragment,
                            str_val[MHSI_QC_RESULT_ELEMENT_6],
                            (size_t)str_len[MHSI_QC_RESULT_ELEMENT_6]);

                        fragment[str_len[MHSI_QC_RESULT_ELEMENT_6]] = NULL_TERMINATOR;
                        memset(
                            &(event_fields.xtv_record_replay),
                            0xFF,
                            sizeof(MHSI_QC_RECORD_REPLAY_TYPE));
                        memset(
                            event_fields.price,
                            0xFF,
                            (size_t)(sizeof(MHSI_QC_PRICE_TYPE) * (uint32_t)MHSI_QC_MAX_PRICE_OCCURRENCES));

                        event_fields.required_fields = 0U;

                        event_fields.required_fields |= MHSI_QC_EVT_SCHEMA_FIELD_PURCHASE;
                        event_fields.required_fields |= MHSI_QC_EVT_SCHEMA_FIELD_REC_REPLAY;

                        binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_EVENT;
                        binxml_param.tag = NULL;
                        binxml_param.binxml_output.evt_schema_output = &event_fields;

                        MHSI_QC_LOG_INFO1(("going for decoding."));
                        status = MHSI_QC_DecodeBinXML(
                                                fragment,
                                                &binxml_param);

                        if(MHSI_INT_STATUS_OK != status)
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
                        }

                        else
                        {
                            MHSI_QC_LOG_INFO1(("bin xml decoded succefully"));
                            if((binxml_param.binxml_output.evt_schema_output->xtv_record_replay.record != 0xFFFFFFFF)
                                && (binxml_param.binxml_output.evt_schema_output->xtv_record_replay.replay != 0xFFFFFFFF))
                            {
                                param.record = event_fields.xtv_record_replay.record;
                                param.replay = event_fields.xtv_record_replay.replay;
                                MHSI_QC_LOG_INFO1(("record %u replay %u",
                                    param.record,
                                    param.replay));
                            }
                            if((event_fields.price[0].price != 0xFFFFFFFF) &&
                                    (event_fields.price[0].currency_id != 0xFFFFFFFF))
                            {
                                param.price = (uint16_t)event_fields.price[0].price;
                                param.currency_id = (uint16_t)event_fields.price[0].currency_id;
                                MHSI_QC_LOG_INFO1(("price %u curren %u",
                                    param.price,
                                    param.currency_id));
                            }
                        }
                        MHSI_QC_FREE(fragment);
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
                    }

                }
                else
                {
                    MHSI_QC_LOG_WARN(("Null Fragment from database."));
                }
            }
            break;

            case MHSI_QC_RESULT_ELEMENT_7:
            {
                if(str_val[MHSI_QC_RESULT_ELEMENT_7])
                {
                    fragment = (char*)MHSI_QC_MALLOC(
                                            (uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_7] + 1U);
                    if(fragment)
                    {
                        binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_CONTENT;
                        binxml_param.tag = NULL;
                        binxml_param.binxml_output.content_schema_output = &content;

                        content.required_fields = MHSI_QC_CONT_SCHEMA_FIELD_GROUP;
                        memset(
                            &(content.program_id),
                            0xFF,
                            sizeof(MHSI_QC_PROGRAM_ID_TYPE));

                        memcpy(fragment,
                               str_val[MHSI_QC_RESULT_ELEMENT_7],
                               (size_t)str_len[MHSI_QC_RESULT_ELEMENT_7]);

                        fragment[str_len[MHSI_QC_RESULT_ELEMENT_7]] = NULL_TERMINATOR;

                        status = MHSI_QC_DecodeBinXML(
                                            fragment,
                                            &binxml_param);
                        if(status == MHSI_INT_STATUS_OK)
                        {
                            MHSI_QC_LOG_INFO1(("bin xml decoded succefully"));
                            if((content.program_id.program_id != 0xFFFFFFFF) &&
                                                         (content.program_id.expiry != 0xFFFFFFFF))
                            {
                                param.program_id = content.program_id.program_id;
                                param.program_expiration_time = content.program_id.expiry;
                                param.group_type =
                                    (MHSI_API_GROUP_TYPE)content.group[0].group_type;
                                param.group_id = content.group[0].handle_ref;
                                MHSI_QC_LOG_INFO1(("pro %u pro_ex %u gr_t %u gr_id %u",
                                            param.program_id,
                                            param.program_expiration_time,
                                            param.group_type,
                                            param.group_id));
                            }
                        }
                        else
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML failed."));
                        }
                        MHSI_QC_FREE(fragment);
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_MALLOC failed."));
                    }
                }
                else
                {
                    MHSI_QC_LOG_WARN(("Null Fragment from database."));
                }
            }
            break;

            default:
            {
            }
            break;

        }
    }

    (void)MHSI_QC_GetStringHandle(evt_slot->db_mgmt.start_date_time,
                                  param.e_handle,
                                  gs_handle);
    if (MHSI_API_SORT_ON_EVENT_NAME ==
        search_criteria->search_element.basic_event->sort_field)
    {
        status = MHSI_QC_ProcessResultByName(
                                search_session,
                                &param,
                                gs_handle);
    }
    else
    {
        status = MHSI_QC_StoreResultNode(search_session,
                                        &param,
                                        gs_handle[0],
                                        gs_handle[1]);
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    DBENGINE_API_DbContext *db_handle = str_slot->db_handle;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
            &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
            &search_session->search_data.normal;
    MHSI_QC_SEARCH_QUERY_TYPE query_type = MHSI_QC_SEARCH_QUERY_TYPE_TEMP_TABLE; /* just for init */
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExecuteSearchOnTempStringDBForEHandles");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * Prepare the search statement
         */
        MHSI_QC_LOG_INFO1(("search_combo 0x%X start_date_time %lu ", search_combo,start_date_time));
        switch(search_combo)
        {
            case MHSI_API_SEARCH_ON_EVENT_NAME |
                    MHSI_API_SEARCH_ON_EVENT_SYNOPSIS |
                        MHSI_API_SEARCH_ON_EVENT_BETWEEN_TIME:
            case MHSI_API_SEARCH_ON_EVENT_NAME |
                    MHSI_API_SEARCH_ON_EVENT_SYNOPSIS:
            {
                query_type = MHSI_QC_SEARCH_QUERY_TYPE_EVT_NAME_SYNOPSIS_HANDLES;
            }
            break;

            case MHSI_API_SEARCH_ON_EVENT_NAME:
            {
                query_type = MHSI_QC_SEARCH_QUERY_TYPE_NAME_STRING_HANDLES;
            }
            break;

            case MHSI_API_SEARCH_ON_EVENT_SYNOPSIS:
            {
                query_type = MHSI_QC_SEARCH_QUERY_TYPE_SYN_STRING_HANDLES;
            }
            break;

            default:
            {
                MHSI_QC_LOG_FATAL(("search_combo 0x%X not handled", search_combo));
            }
            break;
        }
        if(search_data->prep_stat_event_name_or_synopsis == NULL)
        {
            db_status = DBENGINE_API_Prepare(db_handle,
                        f_mhsi_qc_search_queries[query_type].query_string,
                        -1,
                        &search_data->prep_stat_event_name_or_synopsis,
                        NULL);
        }
        else
        {
            db_status = DBENGINE_API_STATUS_OK;
        }

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        /**
         * Search on string index database & store e_handle's into
         * results array,
         * As we need to identify the segment later on where the e_handle
         * belongs to, we need to store the time information too..
         */
        search_session->reserved = (void *)str_slot;
        db_status = DBENGINE_API_BindInt(search_data->prep_stat_event_name_or_synopsis,
                    (int)MHSI_QC_BIND_ELEMENT_1,
                    (int)start_date_time);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_BindInt(search_data->prep_stat_event_name_or_synopsis,
                    (int)MHSI_QC_BIND_ELEMENT_2,
                    ((int)(MHSI_QC_MAX_SEARCH_RESULTS) - (int)(search_session->search_data.normal.no_of_string_ind_results)));

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                              "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        status = MHSI_QC_DB_ExecPrepStmt(search_data->prep_stat_event_name_or_synopsis,
                    (void*)new_job_pl,
                    NULL,
                    (MHSI_QC_DB_PrepStmtCallBack)
                        MHSI_QC_ExecuteSearchOnStringIndexCallback);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            break;
        }
    }while(flag);

    /**
     * Finalise the Search prepared statement
     */

    if(search_data->prep_stat_event_name_or_synopsis)
    {
        db_status = DBENGINE_API_Finalize(search_data->prep_stat_event_name_or_synopsis);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
        }

        else
        {
            search_data->prep_stat_event_name_or_synopsis = NULL;
        }
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    SYSTEMTIME_TIMEDATE curr_time;
    uint32_t start_date_time = (uint32_t)0U;
    bool flag = false;
    bool go_for_query = true;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExecuteSearchOnStringIndex");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * Get the current system time, to look for the events greater than
         * current time.
         */
        status = SYSTEMTIME_GetTime(&curr_time);
        if (SYSTEMTIME_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("SYSTEMTIME_GetTime Failed: %d", status));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /**
         * Calculate from_time, as this applies to first segment only,
         * and make sure from_time is calculated as offset from segment start.
         */
        if (curr_time >= str_slot->db_mgmt.start_date_time)
        {
            start_date_time = curr_time - str_slot->db_mgmt.start_date_time;
        }
        if((search_criteria->search_element.basic_event->search_combo &
              MHSI_API_SEARCH_ON_EVENT_BETWEEN_TIME))
        {
            if(search_criteria->search_element.basic_event->input_time.events_between_time.event_start_date_time
                    > str_slot->db_mgmt.end_date_time)
            {
                go_for_query = false;
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                start_date_time =
                    search_criteria->search_element.basic_event->input_time.events_between_time.event_start_date_time;

                if(start_date_time < curr_time)
                {
                    start_date_time = curr_time;
                }
                /* we are actually assigning offset */
                if(start_date_time <= str_slot->db_mgmt.start_date_time)
                {
                    start_date_time = 0U;
                }
                else
                {
                    /* elapsed events will not be given with below condition */
                    start_date_time = start_date_time - str_slot->db_mgmt.start_date_time;
                }
            }
        }
        MHSI_QC_LOG_INFO1(("ReqS %u DBS %u DBE %u",
                            start_date_time,
                            str_slot->db_mgmt.start_date_time,
                            str_slot->db_mgmt.end_date_time));
        /**
         * Search on respective string match, i.e., either name or synopsis
         */
        if(((search_criteria->search_element.basic_event->search_combo &
              MHSI_API_SEARCH_ON_EVENT_NAME) ||
            (search_criteria->search_element.basic_event->search_combo &
              MHSI_API_SEARCH_ON_EVENT_SYNOPSIS)) &&
            (go_for_query))
        {
            status = MHSI_QC_ExecuteSearchOnTempStringDBForEHandles(start_date_time,
                            str_slot, new_job_pl, search_criteria->search_element.basic_event->search_combo);
        }
    }while(flag);
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT *evt_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_criteria;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
            &search_session->search_data.normal;
    uint32_t given_input_time = (uint32_t)0;
    SYSTEMTIME_TIMEDATE curr_time = 0U;
    MHSI_QC_BIND binds[4];
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SearchBasedOnAtTime");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * Get the current system time, to look for the events greater than
         * current time.
         */
        status = SYSTEMTIME_GetTime(&curr_time);
        if (SYSTEMTIME_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("SYSTEMTIME_GetTime Failed: %d", status));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        given_input_time = search_criteria->search_element.basic_event->input_time.events_at_time.event_date_time;

        MHSI_QC_LOG_ERROR(("given_input_time: %u | curr_time: %u",
                           given_input_time, curr_time));

        slot_criteria.db_crit.date_time = given_input_time;
        slot_criteria.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
        slot_criteria.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;
        /**
         * Fetch the event db slot for the corresponding date & time
         */
        status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                 &evt_slot,
                                 &slot_criteria,
                                 (MHSI_CC_FILE_INFO*)NULL);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB Failed status: %d",
                                status));
            break;
        }

        status = MHSI_QC_LockDBMutex(
                                &(evt_slot->db_mutex));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        /**
         * Prepare the search statement
         */
        db_status = DBENGINE_API_Prepare(evt_slot->db_handle,
                    f_mhsi_qc_search_queries[
                        MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME].query_string,
                    -1,
                    &search_data->prep_stat_event_at_time,
                    NULL);
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /**
         * Search on event database & store e_handle's into
         * results array,
         * As we need to identify the segment later on where the e_handle
         * belongs to, we need to store the time information too..
         */

        curr_time -= evt_slot->db_mgmt.start_date_time;
        given_input_time -= evt_slot->db_mgmt.start_date_time;

        search_session->reserved = (void *)evt_slot;

        /** date_time */
        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[0].value.integer = curr_time;

        binds[1].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[1].value.integer = given_input_time;

        binds[2].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[2].value.integer = given_input_time;

        /**
         * Have to limit the search at one stage, so find until results don't
         * cross MHSI_QC_MAX_SEARCH_RESULTS
         */
        binds[3].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[3].value.integer =
                    ((uint32_t)MHSI_QC_MAX_SEARCH_RESULTS -
                     search_session->max_search_results_found);

        status = MHSI_QC_BindValues(
                            evt_slot->db_handle,
                            search_data->prep_stat_event_at_time,
                            4,
                            &binds[0]);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(search_data->prep_stat_event_at_time,
                    (void*)new_job_pl,
                    (void*)NULL,
                    (MHSI_QC_DB_PrepStmtCallBack)
                        MHSI_QC_ExecuteSearchOnEventCallback);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                status,
                                MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            break;
        }
    }while(flag);

    if(search_data->prep_stat_event_at_time)
    {
        db_status = DBENGINE_API_Finalize(search_data->prep_stat_event_at_time);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            if(evt_slot)
            {
                MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                    db_status,
                                    MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            }
            status = MHSI_INT_STATUS_NOT_OK;
        }

        else
        {
            search_data->prep_stat_event_at_time = NULL;
        }
    }

    if(evt_slot)
    {
        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(evt_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK !=
                        MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, evt_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed"));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
            &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
            &search_session->search_data.normal;
    uint32_t given_input_time = (uint32_t)0;
    uint32_t genre_value = 0U, required_results = 0U;
    MHSI_QC_BIND binds[5];
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExecuteSearchBasedOnGenreTimeOnly");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * Prepare the search statement
         */
        db_status = DBENGINE_API_Prepare(evt_slot->db_handle,
                    f_mhsi_qc_search_queries[MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME_GENRE].query_string,
                    -1,
                    &search_data->prep_stat_event_genre_time,
                    NULL);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /**
         * Search on event database & store e_handle's into
         * results array,
         * As we need to identify the segment later on where the e_handle
         * belongs to, we need to store the time information too..
         */
        given_input_time =
            (search_criteria->search_element.basic_event->input_time.events_at_time.event_date_time -
             evt_slot->db_mgmt.start_date_time);
        search_session->reserved = (void *)evt_slot;

        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[0].value.integer = given_input_time;

        /** date_time */
        binds[1].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[1].value.integer = given_input_time;

        /** GENRE mask */
        binds[2].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[2].value.integer = (uint32_t)((uint32_t)0xF0U << CONTENT_NIBBLES_SHIFT); /* sub-genre ignored */

        /** GENRE Value */
        genre_value = (uint32_t)(search_criteria->search_element.basic_event->content_nibbles) << (uint32_t)CONTENT_NIBBLES_SHIFT;
        binds[3].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[3].value.integer = genre_value;

        /**
         * Have to limit the search at one stage, so find until results don't
         * cross MHSI_QC_MAX_SEARCH_RESULTS
         */
        required_results = MHSI_QC_MAX_SEARCH_RESULTS -
                                search_session->max_search_results_found;
        binds[4].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[4].value.integer = required_results;

        status = MHSI_QC_BindValues(
                            evt_slot->db_handle,
                            search_data->prep_stat_event_genre_time,
                            5,
                            &binds[0]);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(search_data->prep_stat_event_genre_time,
                    (void*)new_job_pl,
                    (void*)NULL,
                    (MHSI_QC_DB_PrepStmtCallBack)
                        MHSI_QC_ExecuteSearchOnEventCallback);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                status,
                                MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            break;
        }
    }while(flag);

    /**
     * Finalise the Search prepared statement
     */

    if(search_data->prep_stat_event_genre_time)
    {
        db_status = DBENGINE_API_Finalize(search_data->prep_stat_event_genre_time);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
        }

        else
        {
            search_data->prep_stat_event_genre_time = NULL;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT *str_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_criteria;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
            &search_session->search_data.normal;
    int32_t input_text_length = 0;
    char bind_text[MHSI_MAX_EVT_NAME_LEN] = {0};
    bool db_attached = (bool)false;
    bool mutex_locked = (bool)false;
    MHSI_QC_BIND binds[3];
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExecuteSearchOnStringDBByGenreText");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        slot_criteria.db_crit.date_time = evt_slot->db_mgmt.start_date_time;
        slot_criteria.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
        slot_criteria.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

        /**
         * Fetch the event db slot for the corresponding date & time
         */
        status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_STRING,
                                &str_slot,
                                &slot_criteria,
                                (MHSI_CC_FILE_INFO*)NULL);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchEventDB Failed: %d",
                                status));
            break;
        }

        status = MHSI_QC_LockDBMutex(
                                &(str_slot->db_mutex));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        /**
         * Attach the temp database for storing e_handle's.
         */
        status = MHSI_QC_AttachTempDB(str_slot->db_handle,
                    new_job_pl->session_handle);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_AttachTempDB Failed: %d",
                status));
            break;
        }

        db_attached = (bool)true;

        /**
         * Prepare the search statement
         */
        db_status = DBENGINE_API_Prepare(str_slot->db_handle,
                    f_mhsi_qc_search_queries[MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME_GENRE_TEXT_RESULT].query_string,
                    -1,
                    &search_data->prep_stat_event_genre_text_time,
                    NULL);
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(str_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /**
         * Search on String Index database & store respective e_handle's into
         * results pool.
         */

        switch(search_criteria->search_element.basic_event->search_type)
        {
        case MHSI_API_SEARCH_TYPE_WORD:
            break;
        case MHSI_API_SEARCH_TYPE_WILD_CARD:
            {
                input_text_length =
                    (int32_t)strlen(search_criteria->search_element.basic_event->input_text);

                /*
                 *  The wildcard specifiers - % - at the beginning and end of the
                 *  search input and the NULL will consume three characters.
                 */
                if(input_text_length > (MHSI_MAX_EVT_NAME_LEN - 3))
                {
                    input_text_length = MHSI_MAX_EVT_NAME_LEN - 3;
                }

                strncpy(bind_text, "%", 1U);
                strncat(bind_text,
                        search_criteria->search_element.basic_event->input_text,
                        (uint32_t)input_text_length);
                strncat(bind_text, "%", 1U);
            }
            break;
        case MHSI_API_SEARCH_TYPE_START_WITH:
            {
                input_text_length =
                    (int32_t)strlen(search_criteria->search_element.basic_event->input_text);

                /*
                 *  The wildcard specifiers - % - at the end of the
                 *  search input and the NULL will consume two characters.
                 */

                if(input_text_length > (MHSI_MAX_EVT_NAME_LEN - 2))
                {
                    input_text_length = MHSI_MAX_EVT_NAME_LEN - 2;
                }

                strncpy(bind_text, "", 1U);
                strncat(bind_text,
                        search_criteria->search_element.basic_event->input_text,
                        (uint32_t)input_text_length);
                strncat(bind_text, "%", 1U);
            }
            break;

        case MHSI_API_SEARCH_TYPE_START:
        case MHSI_API_SEARCH_TYPE_END:
        default:
                MHSI_QC_LOG_FATAL(("Invalid search_type"));
            break;
        }
        MHSI_QC_LOG_INFO1(("Input Text: %s",
                    search_criteria->search_element.basic_event->input_text));

        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[0].value.integer = (uint32_t)MHSI_QC_STRING_TYPE_EVENT_NAME;

        /** event_name */
        binds[1].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[1].value.integer = (uint32_t)MHSI_QC_STRING_TYPE_EVENT_NAME;

        /** event_name */
        binds[2].type = MHSI_QC_BIND_TYPE_STRING;
        binds[2].value.string = bind_text;
        binds[2].length = (uint32_t)strlen(bind_text);

        status = MHSI_QC_BindValues(
                            str_slot->db_handle,
                            search_data->prep_stat_event_genre_text_time,
                            3,
                            &binds[0]);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
            break;
        }

        search_session->reserved = evt_slot;
        status = MHSI_QC_DB_ExecPrepStmt(search_data->prep_stat_event_genre_text_time,
                    (void*)new_job_pl,
                    (void*)NULL,
                    (MHSI_QC_DB_PrepStmtCallBack)
                        MHSI_QC_ExecuteSearchOnEventCallback);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                status,
                                MHSI_QC_DBErrorMsg(str_slot->db_handle)));
            break;
        }

        MHSI_QC_LOG_INFO1(("max_search_results_found: %d",
                    search_session->max_search_results_found));

    }while(flag);

    /**
     * Finalise the Search prepared statement
     */

    /**
     * Release the string database..
     */

    if(str_slot != NULL)
    {
        if(search_data->prep_stat_event_genre_text_time)
        {
            db_status = DBENGINE_API_Finalize(search_data->prep_stat_event_genre_text_time);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                    db_status,
                                    MHSI_QC_DBErrorMsg(str_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
            }

            else
            {
                search_data->prep_stat_event_genre_text_time = NULL;
            }
        }

        /**
         * Detach the temp database to continue search on different
         * string databases.
         */

        if(db_attached)
        {
            if (MHSI_INT_STATUS_OK != (MHSI_QC_DetachTempDB(
                                                str_slot->db_handle,
                                                new_job_pl->session_handle)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DetachTempDB Failed: %d",
                                    status));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(str_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(MHSI_INT_STATUS_OK != (MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_STRING, str_slot)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
            &search_session->search_data.normal;
    uint32_t given_input_time = (uint32_t)0;
    uint32_t genre_value = 0U, required_results = 0U;
    bool db_attached = (bool)false;
    MHSI_QC_BIND binds[5];
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExecuteSearchBasedOnGenreTextAndTime");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * Attach the temp database for storing e_handle's.
         */
        status = MHSI_QC_AttachTempDB(evt_slot->db_handle,
                    new_job_pl->session_handle);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_AttachTempDB Failed: %d",
                status));
            break;
        }

        db_attached = (bool)true;

        /**
         * Prepare the search statement
         */
        db_status = DBENGINE_API_Prepare(evt_slot->db_handle,
                    f_mhsi_qc_search_queries[MHSI_QC_SEARCH_QUERY_TYPE_EVENT_AT_TIME_GENRE_TEXT_INSERT].query_string,
                    -1,
                    &search_data->prep_stat_event_genre_time,
                    NULL);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /**
         * Search on event database & store e_handle's into
         * temporary database, then apply the e_handle's filter on string
         * database.
         */
        given_input_time =
            (search_criteria->search_element.basic_event->input_time.events_at_time.event_date_time -
             evt_slot->db_mgmt.start_date_time);

        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[0].value.integer = given_input_time;

        /** date_time */
        binds[1].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[1].value.integer = given_input_time;

        /** GENRE mask */
        binds[2].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[2].value.integer = (uint32_t)((uint32_t)0xF0U << CONTENT_NIBBLES_SHIFT);

        /** GENRE Value */
        genre_value = (uint32_t)((uint32_t)(search_criteria->search_element.basic_event->content_nibbles) << CONTENT_NIBBLES_SHIFT);
        binds[3].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[3].value.integer = genre_value;

        /**
         * Have to limit the search at one stage, so find until results don't
         * cross MHSI_QC_MAX_SEARCH_RESULTS
         */
        required_results = MHSI_QC_MAX_SEARCH_RESULTS -
                                search_session->max_search_results_found;
        binds[4].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[4].value.integer = required_results;

        MHSI_QC_LOG_INFO1(("GT: %u | Genre: %u ",
                                    given_input_time,
                                    genre_value));

        status = MHSI_QC_BindValues(
                            evt_slot->db_handle,
                            search_data->prep_stat_event_genre_time,
                            5,
                            &binds[0]);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(search_data->prep_stat_event_genre_time,
                    NULL,
                    NULL,
                    NULL);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                status,
                                MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            break;
        }


    }while(flag);

    /**
     * Detach the temp database to continue search on different
     * string databases.
     */

    if((bool)db_attached == true)
    {
        if (MHSI_INT_STATUS_OK != (MHSI_QC_DetachTempDB(
                                            evt_slot->db_handle,
                                            new_job_pl->session_handle)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_DetachTempDB Failed: %d",
                                status));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    /**
     * Finalise the Search prepared statement
     */

    if(search_data->prep_stat_event_genre_time)
    {
        db_status = DBENGINE_API_Finalize(search_data->prep_stat_event_genre_time);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
        }

        else
        {
            search_data->prep_stat_event_genre_time = NULL;
        }
    }

    if(MHSI_INT_STATUS_OK == status)
    {
        status = MHSI_QC_ExecuteSearchOnStringDBByGenreText(
                                                    evt_slot,
                                                    new_job_pl);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR((
                    "MHSI_QC_ExecuteSearchOnStringDBByGenreText Failed: %d",
                    status));
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT *evt_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_criteria;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
            &search_session->search_data.normal;
    uint32_t given_input_time = (uint32_t)0;
    uint32_t required_results = 0U;
    MHSI_QC_BIND binds[3];
    bool db_attached = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SearchBasedOnTextAtTime");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        slot_criteria.db_crit.date_time =
                search_criteria->search_element.basic_event->input_time.events_at_time.event_date_time;
        slot_criteria.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
        slot_criteria.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

        /**
         * Fetch the event db slot for the corresponding date & time
         */
        status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                &evt_slot,
                                &slot_criteria,
                                (MHSI_CC_FILE_INFO*)NULL);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchEventDB Failed: %d",
                                status));
            break;
        }

        status = MHSI_QC_LockDBMutex(
                                &(evt_slot->db_mutex));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        /**
         * Attach the temp database for storing e_handle's.
         */
        status = MHSI_QC_AttachTempDB(evt_slot->db_handle,
                    new_job_pl->session_handle);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_AttachTempDB Failed: %d",
                status));
            break;
        }

        db_attached = (bool)true;

        /**
         * Prepare the search statement
         */
        db_status = DBENGINE_API_Prepare(evt_slot->db_handle,
                    f_mhsi_qc_search_queries[MHSI_QC_SEARCH_QUERY_TYPE_EVENT_TEXT_AT_TIME].query_string,
                    -1,
                    &search_data->prep_stat_event_genre_time,
                    NULL);

        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                db_status,
                                MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /**
         * Search on event database & store e_handle's into
         * temporary database, then apply the e_handle's filter on string
         * database.
         */
        given_input_time =
            (search_criteria->search_element.basic_event->input_time.events_at_time.event_date_time -
             evt_slot->db_mgmt.start_date_time);

        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[0].value.integer = given_input_time;

        /** date_time */
        binds[1].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[1].value.integer = given_input_time;

        /**
         * Have to limit the search at one stage, so find until results don't
         * cross MHSI_QC_MAX_SEARCH_RESULTS
         */
        required_results = MHSI_QC_MAX_SEARCH_RESULTS -
                                search_session->search_data.normal.no_of_string_ind_results;
        binds[2].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[2].value.integer = required_results;

        status = MHSI_QC_BindValues(
                            evt_slot->db_handle,
                            search_data->prep_stat_event_genre_time,
                            3,
                            &binds[0]);
        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(search_data->prep_stat_event_genre_time,
                    NULL,
                    NULL,
                    NULL);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                status,
                                MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            break;
        }

    }while(flag);


    /**
     * Release the event database..
     */

    if(evt_slot)
    {

        /**
         * Finalise the Search prepared statement
         */

        if(search_data->prep_stat_event_genre_time)
        {
            db_status = DBENGINE_API_Finalize(search_data->prep_stat_event_genre_time);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL(("Failed status: %d, %s",
                                    db_status,
                                    MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
            }

            else
            {
                search_data->prep_stat_event_genre_time = NULL;
            }
        }

        /**
         * Detach the temp database to continue search on different
         * string databases.
         */

        if(db_attached)
        {
            if (MHSI_INT_STATUS_OK != (MHSI_QC_DetachTempDB(
                                                evt_slot->db_handle,
                                                new_job_pl->session_handle)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DetachTempDB Failed"));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(evt_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(MHSI_INT_STATUS_OK != (MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, evt_slot)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed"));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if(MHSI_INT_STATUS_OK == status)
    {
        status = MHSI_QC_ExecuteSearchOnStringDBByGenreText(evt_slot,
                    new_job_pl);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR((
                    "MHSI_QC_ExecuteSearchOnStringDBByGenreText Failed: %d",
                    status));
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT *evt_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_criteria;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SearchBasedOnGenreAndTime");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        slot_criteria.db_crit.date_time =
                search_criteria->search_element.basic_event->input_time.events_at_time.event_date_time;
        slot_criteria.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
        slot_criteria.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

        /**
         * Fetch the event db slot for the corresponding date & time
         */
        status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                 &evt_slot,
                                 &slot_criteria,
                                (MHSI_CC_FILE_INFO*)NULL);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchEventDB Failed: %d",
                                status));
            break;
        }

        status = MHSI_QC_LockDBMutex(
                                &(evt_slot->db_mutex));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
            break;
        }

        mutex_locked = (bool)true;

        MHSI_QC_LOG_INFO1(("input genre: %u",
                            search_criteria->search_element.basic_event->content_nibbles));

        if ((uint8_t)0 == search_criteria->search_element.basic_event->input_text_length)
        {
            MHSI_QC_LOG_ERROR(("Search Input Text Len: %d",
                search_criteria->search_element.basic_event->input_text_length));

            status = MHSI_QC_ExecuteSearchBasedOnGenreTimeOnly(evt_slot,
                            new_job_pl);
            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR((
                    "MHSI_QC_ExecuteSearchBasedOnGenreTimeOnly Failed: %d",
                    status));
                break;
            }
        }
        else
        {
            MHSI_QC_LOG_ERROR(("Search Input Text Len: %d",
                search_criteria->search_element.basic_event->input_text_length));

            status = MHSI_QC_ExecuteSearchBasedOnGenreTextAndTime(evt_slot,
                            new_job_pl);
            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR((
                    "MHSI_QC_ExecuteSearchBasedOnGenreTextAndTime Failed: %d",
                    status));
                break;
            }
        }

    }while(flag);

    if(evt_slot)
    {

        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(evt_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, evt_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed"));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_DB_SLOT *str_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_criteria;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    uint32_t end_date_time = (uint32_t)0U;
    bool db_attached = (bool)false;
    bool mutex_locked = (bool)false;
    bool flag = true;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SearchBasedOnText");
    MHSI_QC_LOG_FN_ENTRY();

    end_date_time = search_criteria->search_element.basic_event->input_time.events_between_time.event_end_date_time;

    if ((search_criteria->search_element.basic_event->search_combo &
                    MHSI_API_SEARCH_ON_EVENT_NAME) ||
            (search_criteria->search_element.basic_event->search_combo &
                    MHSI_API_SEARCH_ON_EVENT_SYNOPSIS))
    {
        /* TBD:SairamG */
        slot_criteria.db_crit.file_index = 1U;
        while (flag)
        {
            slot_criteria.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;

            status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_STRING,
                                     &str_slot,
                                     &slot_criteria,
                                     (MHSI_CC_FILE_INFO*)NULL);
            /*
             * QC has to proceed to request even if the file is FAILED.
             * Reason is the other segments could be collected and the
             * requested string could be present in it
             */
            MHSI_QC_LOG_INFO2(("Index %u 0x%X", slot_criteria.db_crit.file_index, status));
            if(status == MHSI_INT_STATUS_OK)
            {
                status = MHSI_QC_LockDBMutex(
                                        &(str_slot->db_mutex));

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                    break;
                }

                mutex_locked = (bool)true;

                /**
                 * Attach the temp database for storing e_handle's.
                 */
                status = MHSI_QC_AttachTempDB(str_slot->db_handle,
                            new_job_pl->session_handle);

                if (MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_AttachTempDB Failed: %d",
                        status));
                    break;
                }

                db_attached = (bool)true;
                MHSI_QC_LOG_INFO2(("Going for strings"));
                /**
                 * Search on String database & store the results into
                 * temp database
                 */
                status = MHSI_QC_ExecuteSearchOnStringDB(str_slot->db_handle,
                            new_job_pl);
                if (MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("Failed Status: %d",
                                        status));
                    break;
                }

                /**
                 * Search on String Index table to find actual number
                 * of events referring
                 */
                MHSI_QC_LOG_INFO2(("Going for string Index"));
                status = MHSI_QC_ExecuteSearchOnStringIndex(str_slot,
                            new_job_pl);

                if (MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("Failed Status: %d",
                                        status));
                    break;
                }
                if(search_criteria->search_element.basic_event->search_combo &
                    MHSI_API_SEARCH_ON_EVENT_BETWEEN_TIME)
                {
                    MHSI_QC_LOG_INFO1(("its between time end_date_time %u", end_date_time));
                    if(end_date_time <= str_slot->db_mgmt.end_date_time)
                    {
                        flag = false;
                    }
                }
                else
                {
                    MHSI_QC_LOG_INFO1(("its for all"));
                }

                /**
                 * Detach the temp database to continue search on different
                 * string databases.
                 */
                status = MHSI_QC_DetachTempDB(str_slot->db_handle,
                            new_job_pl->session_handle);
                if (MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_DetachTempDB Failed: %d",
                                        status));
                    break;
                }

                db_attached = (bool)false;

                if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                    &(str_slot->db_mutex)))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                mutex_locked = (bool)false;

                /**
                 * Release the string database as of now..
                 */
                status = MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_STRING, str_slot);

                str_slot = NULL;

                if (MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed: %d",
                                        status));
                    break;
                }
            }
            else
            {
                if(MHSI_INT_STATUS_FILE_FAILED != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."
                                       "file_index: %u results %u",
                                       slot_criteria.db_crit.file_index,
                                       search_session->search_data.normal.no_of_string_ind_results));
                    break;
                }
            }

            /**
             * Stop the search as soon as max is reached
             */
            if (search_session->search_data.normal.no_of_string_ind_results >=
                                                search_session->search_data.normal.num_of_requested_results)
            {
                break;
            }
			
            if(search_session->stop_pending == TRUE)
            {
                break;
            }
			
            slot_criteria.db_crit.file_index += 1U;		
        }
    }
    MHSI_QC_LOG_INFO2(("Going for results %d ",search_session->search_data.normal.no_of_string_ind_results));

    if(search_session->search_data.normal.no_of_string_ind_results > 0)
    {
        MHSI_QC_ProcessResultForEventInformation(new_job_pl);
        status = MHSI_INT_STATUS_OK;
    }
    else
    {
        MHSI_QC_LOG_WARN(("results are 0"));
    }

    /**
     * Detach the temp database.
     */
    if((db_attached) && (str_slot))
    {
        if (MHSI_INT_STATUS_OK != (MHSI_QC_DetachTempDB(
                                            str_slot->db_handle,
                                            new_job_pl->session_handle)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_DetachTempDB Failed: %d",
                                status));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    /**
     * Release the string database.
     */

    if(str_slot)
    {
        if(mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(str_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if(MHSI_INT_STATUS_OK != (MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_STRING, str_slot)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed"));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_API_SEARCH_CRITERIA *search_criteria =
        (MHSI_API_SEARCH_CRITERIA *) new_job_pl->payload;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_CommenceSearchEventProperties");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * If temp database exists for the session, exit.
         * Ideally this condition shall not come.
         */
        if (MHSI_QC_GET_SEARCH_DB_STATE(
                search_session->db_state,
                MHSI_QC_SEARCH_QUERY_TYPE_CREATE_TEMP_DB))
        {
            break;
        }

        status = MHSI_QC_CreateTempDB(new_job_pl->session_handle);
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_FATAL(("MHSI_QC_CreateTempDB Failed"));
            break;
        }

        if((search_criteria->search_element.basic_event->max_results_req == 0) || (search_criteria->search_element.basic_event->max_results_req > MHSI_QC_SEARCH_MAX_POOL_STORAGE))
        {
            search_session->search_data.normal.num_of_requested_results = MHSI_QC_SEARCH_MAX_POOL_STORAGE;
        }
        else
        {
            search_session->search_data.normal.num_of_requested_results = search_criteria->search_element.basic_event->max_results_req;
        }
        /**
         * Create result pool to hold complete event information except binxml
         */
        search_session->search_data.normal.result_pool =
            (MHSI_QC_SEARCH_RESULT_POOL *)MHSI_QC_MALLOC(search_session->search_data.normal.num_of_requested_results *
            sizeof(MHSI_QC_SEARCH_RESULT_POOL));

        if (search_session->search_data.normal.result_pool == NULL)
        {
            status = MHSI_QC_INT_ERROR_NO_MEMORY;
            break;
        }

        /**
         * Create result pool to hold only String Index Table Information
         */
        search_session->search_data.normal.string_ind_info =
            (MHSI_QC_SEARCH_STRING_INDEX_INFO *)MHSI_QC_MALLOC(MHSI_QC_MAX_SEARCH_RESULTS *
            sizeof(MHSI_QC_SEARCH_STRING_INDEX_INFO));

        if (search_session->search_data.normal.string_ind_info == NULL)
        {
            search_session->search_data.normal.no_of_string_ind_results = 0U;
            status = MHSI_QC_INT_ERROR_NO_MEMORY;
            break;
        }

        /* The result pool array is linked to form a result list */
        MHSI_QC_ReadyResultList(&search_session->search_data.normal);

        /**
         * Need to find the string segments one by one to search upon..
         * Even though criteria is search_at_time, due to normalisation we need
         * to find the string starting from segment 0.
         *
         */
        switch(search_criteria->search_element.basic_event->search_combo)
        {
            case MHSI_API_SEARCH_ON_EVENT_NAME:
            case MHSI_API_SEARCH_ON_EVENT_SYNOPSIS:
            case MHSI_API_SEARCH_ON_EVENT_NAME |
                    MHSI_API_SEARCH_ON_EVENT_SYNOPSIS:
                {
                    MHSI_QC_LOG_ERROR(("SEARCH BASED ON TEXT TIME"));
                    status = MHSI_QC_SearchBasedOnText(new_job_pl);
                    break;
                }

            /**
             * In this case, name is an invalid parameter.. so input string shall
             * not be considered. Ex: Search for all strings matching GENRE at
             * Specific Time
             */
            case (MHSI_API_SEARCH_ON_EVENT_NAME |
                  MHSI_API_SEARCH_ON_EVENT_GENRE |
                  MHSI_API_SEARCH_ON_EVENT_AT_TIME):
                {
                    MHSI_QC_LOG_ERROR(("SEARCH BASED ON GENRE TEXT TIME"));
                    status = MHSI_QC_SearchBasedOnGenreAndTime(new_job_pl);
                    break;
                }

            /**
             * In this case, name is an invalid parameter.. so input string shall
             * not be considered. Ex: Search for all strings running AT_TIME (specific time)
             */
            case (MHSI_API_SEARCH_ON_EVENT_NAME |
                  MHSI_API_SEARCH_ON_EVENT_AT_TIME):
            case MHSI_API_SEARCH_ON_EVENT_AT_TIME:
                if ((uint8_t)0 ==
                    search_criteria->search_element.basic_event->input_text_length)
                {
                    MHSI_QC_LOG_ERROR(("SEARCH BASED ON AT TIME"));
                    status = MHSI_QC_SearchBasedOnAtTime(new_job_pl);
                }
                else
                {
                    MHSI_QC_LOG_ERROR(("SEARCH BASED ON TEXT AT TIME"));
                    status = MHSI_QC_SearchBasedOnTextAtTime(new_job_pl);
                }
                break;

            case (MHSI_API_SEARCH_ON_EVENT_NAME |
                      MHSI_API_SEARCH_ON_EVENT_SYNOPSIS |
                  MHSI_API_SEARCH_ON_EVENT_BETWEEN_TIME):
            case MHSI_API_SEARCH_ON_EVENT_BETWEEN_TIME:
            {
                if ((uint8_t)0 ==
                    search_criteria->search_element.basic_event->input_text_length)
                {
                    /* Not Implemented */
                    MHSI_QC_LOG_ERROR(("SEARCH BASED ON BETWEEN TIME"));
                }
                else
                {
                    MHSI_QC_LOG_ERROR(("SEARCH BASED ON TEXT BETWEEN TIME calling text only"));
                    status = MHSI_QC_SearchBasedOnText(new_job_pl);
                }
            }
            break;

            case MHSI_API_SEARCH_ON_EVENT_CONTENT:
            case MHSI_API_SEARCH_ON_EVENT_GENRE:
            case MHSI_API_SEARCH_ON_EVENT_RATING:
                /** TBD */
                break;
            default:
                break;
        }

    } while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    MHSI_QC_SEARCH_RELATIVE_DATA *rel_search_session =
                &search_session->search_data.relative;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_TerminateSearch");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * Need to do cleanup activity
         */
        if (search_session->criteria_type == MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE)
        {
            if(true == MHSI_QC_REL_SEARCH_ON_TEXT_AND_AZ(rel_search_session->criteria->search_element.relative))
            {
                status = MHSI_QC_REL_AZ_StopSearch(rel_search_session);
            }

            if (rel_search_session->alternatives_info.shared_content_ref != NULL)
            {
                MHSI_QC_FREE(rel_search_session->alternatives_info.shared_content_ref);
            }

            MHSI_QC_CleanupInputParams(&(rel_search_session->parsed_params));

            MHSI_QC_FREE(rel_search_session->criteria->search_element.relative->in_param_bag);
            MHSI_QC_FREE(rel_search_session->criteria->search_element.relative);
            MHSI_QC_FREE(rel_search_session->criteria);

            rel_search_session->alternatives_info.shared_content_ref = NULL;
            rel_search_session->alternatives_info.shared_content_ref_len = 0U;
            rel_search_session->criteria = NULL;
        }
        else if (search_session->criteria_type == MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_PROPERTIES)
        {
            if(search_session->search_data.normal.result_pool)
            {
                MHSI_QC_LockSearchSessionMutex(&(search_session->search_session_mutex));
                MHSI_QC_FREE(search_session->search_data.normal.result_pool);
                MHSI_QC_FREE(search_session->search_data.normal.string_ind_info);
                /*
                 * Make this to NULL for safety
                 */
                search_session->search_data.normal.result_pool = NULL;
                search_session->search_data.normal.string_ind_info = NULL;
                MHSI_QC_UnLockSearchSessionMutex(&(search_session->search_session_mutex));
            }

            /**
             * Need to delete the temp database - As this functionality depends
             * on the underlying file system API, currently TABLE will be dropped
             * instead of file deletion.
             */
            status = MHSI_QC_DropTempDB(new_job_pl->session_handle);
            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_DropTempDB failed."));
            }

        }
        else
        {
            status = status;        /* To deal with Klocwork */
        }


    }while(flag);

    /**
     * Destroy session
     */
    (void)MHSI_QC_SearchDestroySession(new_job_pl->session_handle);


    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_API_SEARCH_CRITERIA *search_criteria = NULL;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                &g_mhsi_qc_search_sessions[new_job_pl->session_handle];
    bool flag = false;
    MHSI_API_SEARCH_CALLBACK client_search_callback = search_session->client_search_callback;
    MHSI_API_SEARCH_STATUS search_status = MHSI_API_SEARCH_STATUS_COMPLETE;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SearchHandleNewJob");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        switch(new_job_pl->job_type)
        {
        case MHSI_QC_JOB_TYPE_SEARCH_START:
            {
                search_criteria = (MHSI_API_SEARCH_CRITERIA *)(new_job_pl->payload);

                /**
                 * Update the caller about search status - i.e., search initiated
                 */
                if (search_session->client_search_callback)
                {
                    (void)search_session->client_search_callback(
                                        new_job_pl->session_handle,
                                        MHSI_API_SEARCH_STATUS_INITIATED);
                }

                /**
                 * Initialise some common session data.
                 */
                search_session->max_search_results_found = (uint32_t)0;
                search_session->criteria_type = search_criteria->criteria_type;
                (void)memset(&search_session->search_data, 0, sizeof(search_session->search_data));

                /*
                 * Initialize the search session Mutex
                 */
                if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexInit(
                                              &(search_session->search_session_mutex),
                                              NULL,
                                              g_mhsi_qc_resource_mgmt.thread_context))
                {
                    MHSI_QC_LOG_FATAL(("SYSTEMUTIL_THR_MutexInit Failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                /**
                 * Start the search and then cleanup the replicated search payload memory
                 */
                switch(search_criteria->criteria_type)
                {
                    case MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_PROPERTIES:
                    {
                        status = MHSI_QC_CommenceSearchEventProperties(new_job_pl);
                        if (MHSI_INT_STATUS_OK != status)
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_CommenceSearchEventProperties Failed: %u",
                                                status));
                        }
                        MHSI_QC_FREE(search_criteria->search_element.basic_event);
                        MHSI_QC_FREE(search_criteria);
                    }
                    break;

                    case MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE:
                    {
                        status = MHSI_QC_REL_CommenceSearchRelative(new_job_pl);
                        if (MHSI_INT_STATUS_OK != status)
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_REL_CommenceSearchRelative Failed: %u",
                                                status));
                            if (status == MHSI_INT_STATUS_INFO_NOT_FOUND)
                            {
                                search_status = MHSI_API_SEARCH_STATUS_INFO_NOT_FOUND;
                            }
                            else
                            {
                                search_status = MHSI_API_SEARCH_STATUS_FAILED;
                            }
                        }
                        /* The dynamic payload memory (search_criteria) is kept
                           during GetResults. It is eventually freed in
                           MHSI_QC_TerminateSearch(). */
                    }
                    break;

                    case MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_BINXML_TAGS:
                        /* TBD - Fallthrough */

                    default:
                    {
                        MHSI_QC_LOG_ERROR(("Unsupported search criteria type %u",
                                           search_criteria->criteria_type));
                    }
                    break;
                }

                /**
                 * Notify the caller about search complete/failed
                 */
                (void)search_session->client_search_callback(
                                            new_job_pl->session_handle,
                                            search_status);
                break;
            }

        case MHSI_QC_JOB_TYPE_SEARCH_STOP:
            {
                /**
                 * update the client about the status
                 */
                if (client_search_callback)
                {
                    (void)client_search_callback(
                                        new_job_pl->session_handle,
                                        MHSI_API_SEARCH_STATUS_STOPPED);
                }

                /**
                 * Stop the Search Activity
                 */
                search_session->stop_pending = FALSE;
                status = MHSI_QC_TerminateSearch(new_job_pl);

                break;
            }

        default:
            MHSI_QC_LOG_FATAL(("Invalid job_type %d", new_job_pl->job_type));
            break;
        }
    } while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_API_SEARCH_CRITERIA *temp_pl = NULL;
    MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag = NULL;
    void *copy_src = NULL;
    void *copy_dest = NULL;
    size_t copy_size = 0U;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ReplicateSearchCriteria");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        temp_pl = (MHSI_API_SEARCH_CRITERIA *)
                    MHSI_QC_MALLOC(sizeof(MHSI_API_SEARCH_CRITERIA));

        if (NULL == temp_pl)
        {
            MHSI_QC_LOG_ERROR(("Replicate Failed for criteria type %u - No memory",
                               source->criteria_type));
            break;
        }

        *temp_pl = *source; /* Do a structure copy */

        /* Allocate memory for the search element and copy it */
        switch (temp_pl->criteria_type)
        {
            case MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_PROPERTIES:
            {
                copy_size = sizeof(MHSI_QC_SEARCH_ELEM_BASIC_EVENT);
                copy_src = (void*)source->search_element.basic_event;
                copy_dest = MHSI_QC_MALLOC((uint32_t)copy_size);
                temp_pl->search_element.basic_event =
                    (MHSI_QC_SEARCH_ELEM_BASIC_EVENT *)copy_dest;
            }
            break;

            case MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE:
            {
                copy_size = sizeof(MHSI_API_SEARCH_RELATIVE);
                copy_src = (void*)source->search_element.relative;
                copy_dest = MHSI_QC_MALLOC((uint32_t)copy_size);
                temp_pl->search_element.relative =
                    (MHSI_API_SEARCH_RELATIVE *)copy_dest;
            }
            break;

            case MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_BINXML_TAGS:
                /* TBD - Fallthrough */

            default:
            {
                MHSI_QC_LOG_ERROR(("Unsupported search criteria type %u",
                                   source->criteria_type));
            }
            break;
        }

        if ((NULL != copy_dest) && (NULL != copy_src))
        {
            /**
             * Copy the contents of search element
             */
            (void)memcpy(copy_dest, copy_src, copy_size);
            *destination = temp_pl;

            if(MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE == temp_pl->criteria_type)
            {
                in_param_bag = MHSI_QC_MALLOC(sizeof(MHSI_API_IN_PARAM_BAG_PARAMETER) *
                                              temp_pl->search_element.relative->num_of_params);
                (void)memcpy(in_param_bag,
                            temp_pl->search_element.relative->in_param_bag,
                            (sizeof(MHSI_API_IN_PARAM_BAG_PARAMETER) *
                                  temp_pl->search_element.relative->num_of_params));
                temp_pl->search_element.relative->in_param_bag = in_param_bag;
            }
            status = MHSI_INT_STATUS_OK;
        }
        else
        {
            MHSI_QC_LOG_ERROR(("Replicate Failed for criteria type %u - No memory",
                               source->criteria_type));
        }
    } while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


static MHSI_INT_STATUS MHSI_QC_ValidateSearchCriteria(const MHSI_API_SEARCH_CRITERIA *criteria)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_IN_PARAM_INFO in_param = {0U};

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ValidateSearchCriteria");
    MHSI_LOG_FN_ENTRY();

    memset(&in_param, 0, sizeof(in_param));

    /* Search criteria should be Validated for relative properties */
    if(MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE == criteria->criteria_type)
    {
        status = MHSI_QC_ParseInputParamBag(&in_param,
                                            criteria->search_element.relative->in_param_bag,
                                            criteria->search_element.relative->num_of_params);
        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag"));
        }
        else
        {
            if(in_param.param_bit_info &
                    ((uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_EVENT_IS_ADULT))
            {
                if(! (in_param.param_bit_info &
                    ((uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE)))
                {
                    MHSI_QC_LOG_ERROR(("Adult filter set without country code"));
                    status = MHSI_INT_STATUS_INVALID_PARAMETER;
                }
            }

            MHSI_QC_CleanupInputParams(&in_param);
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    int32_t col_index = 0;
    MHSI_API_SEARCH_EVENT_INFO *event_info = (MHSI_API_SEARCH_EVENT_INFO *)p_arg;
    bool* result_found = (bool*)result;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_HandleSearchGetResults");
    MHSI_QC_LOG_FN_ENTRY();

    str_val = str_val;
    str_len = str_len;
    *result_found = (bool)true;

    for (col_index = 0; col_index < argc; col_index++)
    {
        switch(col_index)
        {
        case MHSI_QC_RESULT_ELEMENT_0: /* e_handle */
            break;
        case MHSI_QC_RESULT_ELEMENT_1: /* event_id */
            event_info->event_id = (uint16_t)int_val[col_index];
            break;
        case MHSI_QC_RESULT_ELEMENT_2: /* duration */
            event_info->duration = (uint32_t)int_val[col_index];
            break;
        case MHSI_QC_RESULT_ELEMENT_3: /* genre_rating */
            event_info->event_rating = (uint8_t)((uint32_t)int_val[col_index] & (uint32_t)0xFF);

            event_info->content_nibbles =
                (uint8_t)(((uint32_t)int_val[col_index] >> CONTENT_NIBBLES_SHIFT) & (uint32_t)0xFF);
            break;
        case MHSI_QC_RESULT_ELEMENT_4:
            event_info->user_nibbles = (uint8_t)((uint32_t)int_val[col_index] & USER_NIBBLES_MASK);
           break;

        default:
            break;
        }
    }

    MHSI_QC_LOG_INFO1(("%d | %d | %d | %d",
        int_val[MHSI_QC_RESULT_ELEMENT_0],
        int_val[MHSI_QC_RESULT_ELEMENT_1],
        int_val[MHSI_QC_RESULT_ELEMENT_2],
        int_val[MHSI_QC_RESULT_ELEMENT_3]));

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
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
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockSearchSessionMutex");

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexLock(search_mutex))
    {
        MHSI_QC_LOG_INFO1(("Search SYSTEMUTIL_THR_MutexLock Success"));
    }
    else
    {
        MHSI_QC_LOG_FATAL(("Search SYSTEMUTIL_THR_MutexLock Failed"));
    }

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
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnLockSearchSessionMutex");

    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexUnlock(search_mutex))
    {
        MHSI_QC_LOG_INFO1(("Search SYSTEMUTIL_THR_MutexUnlock Success"));
    }
    else
    {
        MHSI_QC_LOG_FATAL(("Search SYSTEMUTIL_THR_MutexUnlock Failed"));
    }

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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t l_index = 0U;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                    &g_mhsi_qc_search_sessions[search_handle];
    MHSI_QC_SEARCH_NORMAL_DATA *search_data =
            &search_session->search_data.normal;
    MHSI_QC_SEARCH_RESULT_POOL* list = NULL;
    MHSI_API_SEARCH_EVENT_INFO* evt_info = NULL;
    uint32_t extracted_results = 0U;
    int32_t gs_handle[2] = {-1, -1};
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetSearchResultsNormal");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * Extract one by one event from the result pool to search results.
         */
        MHSI_QC_LOG_INFO1(("l_index: %d get_n_items: %d",
            get_criteria->criteria_element.index_retrieve.index,
            get_criteria->criteria_element.index_retrieve.get_n_items));

        list = search_data->result_list_head;
        l_index = (uint32_t)0;

        /* The list is traversed to skip the apt number of results. */
        while(l_index < get_criteria->criteria_element.index_retrieve.index)
        {
            list = list->next;
            l_index++;
        }

        for (l_index = get_criteria->criteria_element.index_retrieve.index;
            ((l_index < (get_criteria->criteria_element.index_retrieve.index +
                get_criteria->criteria_element.index_retrieve.get_n_items)) &&
            (l_index < search_session->max_search_results_found));
            l_index++)
        {

            evt_info = &(search_results->result_element.search_event_info[extracted_results]);

            evt_info->event_name[0] = NULL_TERMINATOR;
            evt_info->event_name[1] = NULL_TERMINATOR;
            evt_info->event_name_length = (uint16_t)0;

            if (true == MHSI_CFG_UsingServiceKeyReference())
            {
                MHSI_QC_LOG_WARN(("Not supported to return service key reference for this scenario. See MHSI_USE_SERVICE_KEY_AS_REF"));
            }
            status = MHSI_QC_GetServiceRefByHdl(
                                    ((list->result_handle_info.e_handle) >> SERVICE_HDL_INDEX_SHIFT),
                                    &(evt_info->sref));

            gs_handle[0] = (int32_t)list->result_handle_info.name_handle;
            /* Get event_name from String DB.*/
            status = MHSI_QC_GetString(
                                MHSI_QC_STRING_TYPE_EVENT_NAME,
                                gs_handle[0],
                                evt_info->event_name,
                                NULL,
                                &(evt_info->event_name_length));

            if(status == MHSI_INT_STATUS_OK)
            {
                evt_info->event_id = list->result_handle_info.event_id;
                evt_info->event_rating = list->result_handle_info.event_rating;
                evt_info->content_nibbles = list->result_handle_info.content_nibbles;
                evt_info->user_nibbles = list->result_handle_info.user_nibbles;
                evt_info->duration = list->result_handle_info.duration;
                evt_info->group_id  = list->result_handle_info.group_id;
                MHSI_QC_COMPUTE_START_TIME(evt_info->start_date_time,
                                           list->result_handle_info.e_handle,
                                           list->result_handle_info.seg_start_time,
                                           list->result_handle_info.duration)
                extracted_results += (uint32_t)1;
            }
            else
            {
                /*
                 * Do not give result if the string is not found:
                 * It happen if the box is left in search screen and update
                 * happens meanwhile
                 */
                MHSI_QC_LOG_WARN(("Result is Not given as the databases are expired"));
            }
            status = MHSI_INT_STATUS_OK;
            list = list->next;
        }
        get_criteria->criteria_element.index_retrieve.get_n_items =
                                                            extracted_results;
    } while(flag);
    MHSI_QC_LOG_INFO2(("Result is Given"));

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}



/*============================================================================*/
/*  Global Functions                                                          */
/*============================================================================*/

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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    if ((search_handle < MHSI_QC_MAX_NUM_SEARCH_SESSIONS) &&
        (g_mhsi_qc_search_sessions[search_handle].session_state != MHSI_QC_SEARCH_SESSION_STATE_FREE))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t l_index = 0U;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SearchCreateSession");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        for (l_index = 1U; l_index < MHSI_QC_MAX_NUM_SEARCH_SESSIONS; l_index++)
        {
            if (g_mhsi_qc_search_sessions[l_index].session_state ==
                    MHSI_QC_SEARCH_SESSION_STATE_FREE)
            {
                g_mhsi_qc_search_sessions[l_index].session_state =
                    MHSI_QC_SEARCH_SESSION_STATE_ALLOCATED;

                g_mhsi_qc_search_sessions[l_index].client_search_callback =
                    search_callback;

                /**
                 * Update the search_handle
                 */
                *search_handle = l_index;

                status = MHSI_INT_STATUS_OK;
                break;
            }
        }
        if (l_index == MHSI_QC_MAX_NUM_SEARCH_SESSIONS)
        {
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }while (flag);

    MHSI_QC_LOG_FN_EXIT(MHSI_ErrorConvertIntToAPI(status));
    return (MHSI_ErrorConvertIntToAPI(status));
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                    &g_mhsi_qc_search_sessions[search_handle];

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_SearchDestroySession");
    MHSI_QC_LOG_FN_ENTRY();

    /*
     * Destroy  the search Mutex created
     */
    if(SYSTEMUTIL_THR_MutexDestroy(&(search_session->search_session_mutex)) !=
                        SYSTEMUTIL_STATUS_OK)
    {
        MHSI_QC_LOG_FATAL(("Search cache mutex destroy failed "));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    (void)memset(search_session,
                 0,
                 sizeof(MHSI_QC_SEARCH_SESSION_MGMT));

    MHSI_QC_LOG_FN_EXIT(MHSI_ErrorConvertIntToAPI(status));
    return (MHSI_ErrorConvertIntToAPI(status));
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_API_SEARCH_CRITERIA *search_payload = NULL;
    MHSI_QC_NEW_JOB_PAYLOAD new_job_pl;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_StartSearch");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * Check for invalid parameters if any
         */
        if (NULL == search_criteria)
        {
            status = MHSI_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        if(!(g_mhsi_svcfilter_prop.svcfilter_trans_complete))
        {
            MHSI_QC_LOG_ERROR(("Search cannot be performed %u %u",
                            g_mhsi_svcfilter_prop.svcfilter_trans_complete,
                            g_mhsi_svcfilter_prop.svcfilter_last_valid_index));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        status = MHSI_QC_ValidateSearchCriteria(search_criteria);
        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ValidateSearchCriteria Failed: 0x%X",
                                status));
            break;
        }

        /**
         * If Search Session successful, need to copy
         * the search_criteria into payload.. as cannot rely on client memory.
         */
        status = MHSI_QC_ReplicateSearchCriteria(search_criteria,
                        &search_payload);

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ReplicateSearchCriteria Failed: %d",
                                status));
            break;
        }

        /**
         * Post a new job to search task to perform search start.
         */
        new_job_pl.job_type = MHSI_QC_JOB_TYPE_SEARCH_START;
        new_job_pl.payload = (void *)search_payload; /* if reqd, depending upon
                                                        the job_type, payload
                                                        type can be changed */
        new_job_pl.job_handler = (MHSI_QC_NEW_JOB_HANDLER)MHSI_QC_SearchHandleNewJob;
        new_job_pl.session_handle = search_handle;
        status = MHSI_QC_PostNewJobToSearchTask(&new_job_pl,
                    sizeof(new_job_pl));

        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_PostNewJobToSearchTask Failed: %d",
                                status));
            break;
        }

    }while(flag);

    MHSI_QC_LOG_FN_EXIT(MHSI_ErrorConvertIntToAPI(status));
    return (MHSI_ErrorConvertIntToAPI(status));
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_NEW_JOB_PAYLOAD new_job_pl;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_StopSearch");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /**
         * Need to delete the temp database
         */
        new_job_pl.job_handler = (MHSI_QC_NEW_JOB_HANDLER)MHSI_QC_SearchHandleNewJob;
        new_job_pl.job_type = MHSI_QC_JOB_TYPE_SEARCH_STOP;
        new_job_pl.payload = (void *)NULL;   /* if reqd, depending upon
                                                the job_type, payload
                                                type can be changed */
        new_job_pl.session_handle = search_handle;
        status = MHSI_QC_PostNewJobToSearchTask(&new_job_pl,
            sizeof(new_job_pl));
        if (MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("Failed Status: %d",
                                status));
            break;
        }

	if (MHSI_INT_STATUS_OK == MHSI_QC_ValidateSearchHandle(search_handle))
       {
		g_mhsi_qc_search_sessions[search_handle].stop_pending = TRUE;
    	}

    } while(flag);

    MHSI_QC_LOG_FN_EXIT(MHSI_ErrorConvertIntToAPI(status));
    return (MHSI_ErrorConvertIntToAPI(status));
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                    &g_mhsi_qc_search_sessions[search_handle];

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetSearchResults");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LockSearchSessionMutex(&(search_session->search_session_mutex));

    switch (search_session->criteria_type)
    {
        case MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_PROPERTIES:
        {
            status = MHSI_QC_GetSearchResultsNormal(
                            search_handle,
                            get_criteria,
                            search_results);
            if (status != MHSI_INT_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_GetSearchResultsNormal failed."));
            }
        }
        break;

        case MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE:
        {
            status = MHSI_QC_REL_GetSearchResultsRelative(
                            search_handle,
                            get_criteria,
                            search_results);
            if ((status != MHSI_INT_STATUS_OK) &&
                (status != MHSI_INT_STATUS_INFO_NOT_FOUND))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_REL_GetSearchResultsRelative failed."));
            }
        }
        break;

        default:
        {
            MHSI_QC_LOG_ERROR(("Invalid or unsupported criteria type %u", search_session->criteria_type));
            status = MHSI_INT_STATUS_NOT_OK;
        }
        break;
    }

    MHSI_QC_UnLockSearchSessionMutex(&(search_session->search_session_mutex));

    MHSI_QC_LOG_FN_EXIT(MHSI_ErrorConvertIntToAPI(status));
    return (MHSI_ErrorConvertIntToAPI(status));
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
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                    &g_mhsi_qc_search_sessions[search_handle];
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_GetSearchResultsCount");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LockSearchSessionMutex(&(search_session->search_session_mutex));

    do
    {
        *result_count = (search_session->max_search_results_found >
                                    MHSI_API_MAX_SEARCH_RESULTS)?
                                    (int32_t)MHSI_API_MAX_SEARCH_RESULTS :
                                    (int32_t)(search_session->max_search_results_found);

        status = MHSI_INT_STATUS_OK;
    }while(flag);

    MHSI_QC_UnLockSearchSessionMutex(&(search_session->search_session_mutex));

    MHSI_QC_LOG_FN_EXIT(MHSI_ErrorConvertIntToAPI(status));
    return (MHSI_ErrorConvertIntToAPI(status));
}


MHSI_API_STATUS MHSI_QC_MoveResults(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_RELATIVE_MOVE *move)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_SEARCH_SESSION_MGMT *search_session =
                    &g_mhsi_qc_search_sessions[search_handle];

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_MoveResults");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LockSearchSessionMutex(&(search_session->search_session_mutex));

    status = MHSI_QC_REL_MoveSearchRelative(search_handle,
                                                    move);
    if (status == MHSI_INT_STATUS_NOT_OK)
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_REL_MoveSearchRelative failed"));
    }

    MHSI_QC_UnLockSearchSessionMutex(&(search_session->search_session_mutex));

    MHSI_QC_LOG_FN_EXIT(MHSI_ErrorConvertIntToAPI(status));
    return (MHSI_ErrorConvertIntToAPI(status));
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
    MHSI_QC_SEARCH_SESSION_MGMT *search_session;
    MHSI_QC_SEARCH_RESULT_POOL* list = NULL;
    MHSI_QC_SEARCH_NORMAL_DATA *search_data;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t l_serv_key;
    uint16_t search_results;
    uint16_t s_index;
    uint8_t l_index;
    bool event_found = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FindInSearchCacheForEventInformation");
    MHSI_QC_LOG_FN_ENTRY();

    for(l_index = 0U; l_index < MHSI_QC_MAX_NUM_SEARCH_SESSIONS; l_index++)
    {
        search_results = (uint16_t)(g_mhsi_qc_search_sessions[l_index].max_search_results_found);
        /*
         * do not search for event if tehre are no search results even if the
         * search sesison is available
         */
        if((g_mhsi_qc_search_sessions[l_index].session_state ==
                            MHSI_QC_SEARCH_SESSION_STATE_ALLOCATED) &&
           (search_results != 0U))
        {
            search_session = &(g_mhsi_qc_search_sessions[l_index]);
            MHSI_QC_LockSearchSessionMutex(&(search_session->search_session_mutex));

            search_data = &(search_session->search_data.normal);
            list = search_data->result_list_head;

            for(s_index = 0U;
                s_index < search_results;
                s_index++)
            {
                l_serv_key = (uint32_t)(list->result_handle_info.e_handle) >> SERVICE_HDL_INDEX_SHIFT;
                if((l_serv_key == serv_key) && (event_id == list->result_handle_info.event_id))
                {
                    info->event_name[0] = NULL_TERMINATOR;
                    info->event_name[1] = NULL_TERMINATOR;
                    info->event_name_length = (uint16_t)0;

                    info->event_description[0] = NULL_TERMINATOR;
                    info->event_description[1] = NULL_TERMINATOR;
                    info->event_description_length = (uint16_t)0;

                    status = MHSI_QC_GetString(
                                        MHSI_QC_STRING_TYPE_EVENT_NAME,
                                        (int32_t)list->result_handle_info.name_handle,
                                        info->event_name,
                                        NULL,
                                        &(info->event_name_length));
                    status = MHSI_QC_GetString(
                                        MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS,
                                        (int32_t)list->result_handle_info.descr_handle,
                                        info->event_description,
                                        NULL,
                                        &(info->event_description_length));

                    info->content_nibbles = list->result_handle_info.content_nibbles;
                    info->duration = list->result_handle_info.duration;
                    info->event_id = list->result_handle_info.event_id;
                    info->event_rating = list->result_handle_info.event_rating;
                    MHSI_QC_COMPUTE_START_TIME(info->start_date_time,
                                               list->result_handle_info.e_handle,
                                               list->result_handle_info.seg_start_time,
                                               list->result_handle_info.duration)

                    info->user_nibbles = list->result_handle_info.user_nibbles;

                    status = MHSI_INT_STATUS_OK;
                    event_found = true;
                    break;
                }
                list = list->next;
                if(list == NULL)
                {
                    event_found = true;
                    break;
                }
            }
            MHSI_QC_UnLockSearchSessionMutex(&(search_session->search_session_mutex));
            if(event_found)
            {
                break;
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}


/* mhsi_qc_search_mgr.c */
