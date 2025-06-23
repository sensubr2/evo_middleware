/******************************************************************************
 *

 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.

 ******************************************************************************/

/*! \file eventquery.c
 *  \brief Data provider module for event information
 *
 *  This module is responsible for provide event information required
 *  for implementation of NGB-J & NGB-H
 *
 *  \author SatishA
 */

#include "type.h"
#include <stdio.h>
#include <string.h>
#include "apitype.h"
#include "xtv1_037.h"
#include "sqlite3.h"

#include "appbase.h"
#include "eventdbaccess.h"
#include "siquery.h"
#include "appglbsearch.h"
#include "autocompletesearch.h"
#include "eventquery.h"

#if (defined _DEBUG  || defined WIN32)
#define EVENT_QUERY_DBG(params)
#define EVENT_QUERY_ERROR_DBG(params)
#else
#define EVENT_QUERY_DBG(params)
#define EVENT_QUERY_ERROR_DBG(params)
#endif

#define CDB_PG_SERVICE_INDEX_SHIFT      (21)
#define CDB_PG_DAY_OFFSET_SHIFT         (18)
#define CDB_PG_STORAGE_BIT_SHIFT        (17)
#define CDB_PG_END_TIME_SHIFT           (0)
#define CDB_PG_SERV_INDEX_MASK          (2145386496)    /* ~(0x7FE00000) */
#define CDB_PG_DAY_OFFSET_MASK          (1835008)       /* ~(0x001C0000) */
#define CDB_PG_STORAGE_BIT_MASK         (131072)        /* ~(0x00020000) */
#define CDB_PG_TIME_MASK                (131071)        /* ~(0x0001FFFF) */

#define EVENT_QUERY_MAX_QUERY_LEN       (2048)
#define RETRIEVE_PROGRAM_EVENTS_QUERY_LEN (3072)
#define SECONDS_PER_DAY                 (60 * 60 * 24)
#define MJD_01JAN1970                   (40587)  /* Modified Julian Date representation */
#define NUMBER_OF_DAYS_IN_SUBTABLE      (4)
#define TEMP_STRING_LEN                 (64)

#define SQL_STATEMENT_SELECT_EVENTS_WITH_NO_FILTER  " SELECT et.ROWID, et.e_id, et.e_name, et.e_sday, et.e_duration, et.e_synp, " \
                "et.e_free_ca_mode, et.e_content_nibbles, et.e_user_nibbles, et.e_character_code FROM %sevttbl_0 AS et, ServiceIndex AS si WHERE " \
                "((et.ROWID & :CDB_PG_SERV_INDEX_MASK) >> :CDB_PG_SERVICE_INDEX_SHIFT)=si.ServIndex AND " \
                "((et.ROWID & :CDB_PG_STORAGE_BIT_MASK) >> :CDB_PG_STORAGE_BIT_SHIFT)=si.StorageBit AND " \
                " si.ServiceHashKey = :Service_Hash_Key AND SubTable = %d "

typedef enum _EVENT_QUERY_STATEMENT_INDEX
{
    EVENT_QUERY_SELECT_EVENTS_WITH_NO_FILTER   = 0,
    EVENT_QUERY_SELECT_EVENTS_FILTERED_BY_BEGIN_DATE_AND_END_DATE = 1,
    EVENT_QUERY_SELECT_EVENTS_FILTERED_BY_BEGIN_DATE_COUNT_AND_FORWARD = 2,
    EVENT_QUERY_SELECT_EVENTS_FILTERED_BY_BEGIN_DATE_COUNT_AND_BACKWARD
} EVENT_QUERY_STATEMENT_INDEX;

static const char *EVENT_QUERY_STMTS[] =
{
    /*Select the events with no filter */
    SQL_STATEMENT_SELECT_EVENTS_WITH_NO_FILTER,

    /*Select the events filtered by begin date and end date */
    SQL_STATEMENT_SELECT_EVENTS_WITH_NO_FILTER
    " AND ((et.ROWID & :CDB_PG_TIME_MASK) + ((et.e_sday - :mjd_01jan1970) * :seconds_per_day) - et.e_duration) < :endTime AND "
    " ((et.ROWID & :CDB_PG_TIME_MASK) + ((et.e_sday - :mjd_01jan1970) * :seconds_per_day)) > :startTime ",

    /*Select the events filtered by begin date , count and search forward */
    SQL_STATEMENT_SELECT_EVENTS_WITH_NO_FILTER
    " AND ((et.ROWID & :CDB_PG_TIME_MASK) + ((et.e_sday - :mjd_01jan1970) * :seconds_per_day)) > :startTime ",


    /*Select the events filtered by begin date , count and search backward */
    SQL_STATEMENT_SELECT_EVENTS_WITH_NO_FILTER
    " AND ((et.ROWID & :CDB_PG_TIME_MASK) + ((et.e_sday - :mjd_01jan1970) * :seconds_per_day) - et.e_duration) < :startTime ",
};

static void PrepareSqlQueryForGlobalSearch(char *sql,
                                           APP_GLOBAL_SEARCH_FILTER *filter,
                                           SORT_CRITERIA *criteria,
                                           UBYTE language_code);

static void PrepareSqlQueryForAutoCompleteSearch(char *sql,
                                                 AUTO_COMPLETE_SEARCH_FILTER *filter,
                                                 UBYTE language_code);

static ULONG GetStartTimeFromRowId(ULONG row_id, ULONG duration, USHORT e_sday);


/***************************Global Functions***********************************/
int EVENTQUERY_RetrieveProgramEvents(ULONG service_hash_Key,
                                      EVENT_FILTER_PARAMS *event_filter_params,
                                      void *arg,
                                      EVENTQUERY_ClBk event_query_clbk)
{
    STATUS status = OK;
    int rc = SQLITE_OK;
    USHORT day_index = 0;
    EVENT_PARAMS event_params = {0};
    sqlite3_stmt *stmt = NULL;
    ULONG row_id = 0;
    ULONG sql_buff_counter = 0;
    USHORT e_sday = 0;
    UBYTE language_code = 0;
    UBYTE flag = 0;
    char db_str[10] = {0};
    static char sql_query[RETRIEVE_PROGRAM_EVENTS_QUERY_LEN] = {0};

    if (event_filter_params == NULL || arg == NULL || event_query_clbk == NULL)
        return SQLITE_ERROR;

    EVENT_QUERY_DBG(("EVENTQUERY_RetrieveProgramEvents: event_filter_params->filter_type = %d, event_filter_params->start_time = %u, \
            event_filter_params->end_time = %u, event_filter_params->count = %d, event_filter_params->is_forward = %d, \
            service_hash_Key = %u", event_filter_params->filter_type, event_filter_params->start_time, event_filter_params->end_time,
            event_filter_params->count, event_filter_params->is_forward, service_hash_Key));

    sql_buff_counter  = sprintf(sql_query, "SELECT * FROM ( ");

    for (day_index = 0; day_index < EVENT_DB_EI_MAX_NUMBER_OF_DAYS; day_index++)
    {
        /* db_str buffer frame alias names for attached Databases*/
        if (day_index != 0) {
            sql_buff_counter += sprintf(&sql_query[sql_buff_counter], " UNION ");
            sprintf(db_str, "day_%d.", day_index);

        }
        if (event_filter_params->filter_type == PROGRAM_SERVICE_EVENT_FILTER_TYPE_NO_FILTER)
        {
            sql_buff_counter += sprintf(&sql_query[sql_buff_counter],
                EVENT_QUERY_STMTS[EVENT_QUERY_SELECT_EVENTS_WITH_NO_FILTER],
                db_str, (day_index/NUMBER_OF_DAYS_IN_SUBTABLE));
        }
        else if (event_filter_params->filter_type == PROGRAM_SERVICE_EVENT_FILTER_TYPE_BEGIN_DATE_AND_END_DATE)
        {
            sql_buff_counter += sprintf(&sql_query[sql_buff_counter],
                EVENT_QUERY_STMTS[EVENT_QUERY_SELECT_EVENTS_FILTERED_BY_BEGIN_DATE_AND_END_DATE],
                db_str, (day_index/NUMBER_OF_DAYS_IN_SUBTABLE));
        }
        else if (event_filter_params->filter_type == PROGRAM_SERVICE_EVENT_FILTER_TYPE_BEGIN_DATE_COUNT_AND_DIRECTION)
        {
            if (event_filter_params->is_forward)
            {
                sql_buff_counter += sprintf(&sql_query[sql_buff_counter],
                    EVENT_QUERY_STMTS[EVENT_QUERY_SELECT_EVENTS_FILTERED_BY_BEGIN_DATE_COUNT_AND_FORWARD],
                    db_str, (day_index/NUMBER_OF_DAYS_IN_SUBTABLE));
            }
            else
            {
                sql_buff_counter += sprintf(&sql_query[sql_buff_counter],
                    EVENT_QUERY_STMTS[EVENT_QUERY_SELECT_EVENTS_FILTERED_BY_BEGIN_DATE_COUNT_AND_BACKWARD],
                    db_str, (day_index/NUMBER_OF_DAYS_IN_SUBTABLE));
            }
        }

    } /* end for (day_index = 0; ... */

    sql_buff_counter += sprintf(&sql_query[sql_buff_counter], " ) ORDER BY e_sday, (ROWID & :CDB_PG_TIME_MASK) ");

    if (event_filter_params->filter_type == PROGRAM_SERVICE_EVENT_FILTER_TYPE_BEGIN_DATE_COUNT_AND_DIRECTION)
    {
        if (event_filter_params->is_forward)
        {
            sql_buff_counter += sprintf(&sql_query[sql_buff_counter], " LIMIT :count; ");
        }
        else
        {
            sql_buff_counter += sprintf(&sql_query[sql_buff_counter], " DESC LIMIT :count; ");
        }
    }

    EVENT_QUERY_DBG(("SQL QUERY : %s", sql_query));
    rc = sqlite3_prepare_v2(EVENTDBACCESS_GetEventDBHandleGSA(), sql_query, -1, &stmt, NULL);
    EVENT_QUERY_DBG(("EVENTQUERY_RetrieveProgramEvents : Prepare Sql Prepare status %d", rc));

    rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":CDB_PG_SERV_INDEX_MASK"), CDB_PG_SERV_INDEX_MASK);
    rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":CDB_PG_SERVICE_INDEX_SHIFT"), CDB_PG_SERVICE_INDEX_SHIFT);
    rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":CDB_PG_STORAGE_BIT_MASK"), CDB_PG_STORAGE_BIT_MASK);
    rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":CDB_PG_STORAGE_BIT_SHIFT"), CDB_PG_STORAGE_BIT_SHIFT);
    rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":Service_Hash_Key"), service_hash_Key);

    if (event_filter_params->filter_type != PROGRAM_SERVICE_EVENT_FILTER_TYPE_NO_FILTER)
    {
        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":CDB_PG_TIME_MASK"), CDB_PG_TIME_MASK);
        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":mjd_01jan1970"), MJD_01JAN1970);
        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":seconds_per_day"), SECONDS_PER_DAY);
        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":startTime"), event_filter_params->start_time);

        if (event_filter_params->filter_type == PROGRAM_SERVICE_EVENT_FILTER_TYPE_BEGIN_DATE_AND_END_DATE)
        {
            rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":endTime"), event_filter_params->end_time);
        }
        else
        {
            rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":count"), event_filter_params->count);
        }
    }
    EVENT_QUERY_DBG(("EVENTQUERY_RetrieveProgramEvents : Sql bind data status %d", rc));

    rc |= sqlite3_step(stmt);
    EVENT_QUERY_DBG(("EVENTQUERY_RetrieveProgramEvents : After sqlite3_step status %d", rc));

    while(rc == SQLITE_ROW)
    {
        flag = 0;

        row_id = sqlite3_column_int(stmt, 0);
        event_params.event_id = sqlite3_column_int(stmt, 1);
        e_sday = (USHORT)sqlite3_column_int(stmt, 3);
        event_params.duration = sqlite3_column_int(stmt, 4);
        event_params.start_time = GetStartTimeFromRowId(row_id, event_params.duration, e_sday);
        event_params.free_ca_mode = (UBYTE)sqlite3_column_int(stmt, 6);
        event_params.event_content = (UBYTE)sqlite3_column_int(stmt, 7);
        event_params.user_nibbles = (UBYTE)sqlite3_column_int(stmt, 8);
        language_code = (UBYTE)sqlite3_column_int(stmt, 9);
        if (language_code != 0)
        {
            event_params.event_name[flag] = language_code;
            event_params.event_description[flag] = language_code;
            flag = 1;
        }
        strncpy((char *)&(event_params.event_name[flag]), (char *)sqlite3_column_text(stmt, 2), (EVENT_QUERY_MAX_NAME_LENGTH - flag));
        strncpy((char *)&(event_params.event_description[flag]), (char *)sqlite3_column_text(stmt, 5), (EVENT_QUERY_MAX_DESCRIPTION_LENGTH - flag));

        EVENT_QUERY_DBG(("EVENTQUERY_RetrieveProgramEvents: row_id = %u, event_params.event_id = %d, event_params.start_time = %u, \
                event_params.duration = %ld, event_params.free_ca_mode = %d, event_params.event_content = %d \
                event_params.user_nibbles = %d, event_params.event_name is %s, event_params.event_description is %s",
                row_id, event_params.event_id, event_params.start_time, event_params.duration,
                event_params.free_ca_mode, event_params.event_content, event_params.user_nibbles,
                event_params.event_name, event_params.event_description));

        status = event_query_clbk(arg, (void *)&event_params);
        rc = sqlite3_step(stmt);
        EVENT_QUERY_DBG(("EVENTQUERY_RetrieveProgramEvents : sqlite3_step %d ", rc));
    } /* end while(rc == SQLITE_ROW) */
    sqlite3_finalize(stmt);

    return (status == OK)? SQLITE_OK : SQLITE_ERROR;
}

STATUS EVENTQUERY_RetrieveProgramEventsForGlobalSearch(_in_ char *search_str,
                                                        _in_ APP_GLOBAL_SEARCH_FILTER *filter,
                                                        _in_ SORT_CRITERIA *criteria,
                                                        _out_ APP_GLOBAL_SEARCH_EVENTS_ARGS *param_args,
                                                        _out_ EVENTQUERY_ClBk clbkFunc)
{
    STATUS status = ERROR;
    sqlite3_stmt *stmt;
    ULONG rc = 0;
    char temp_str[TEMP_STRING_LEN] = {0};
    static char sql[EVENT_QUERY_MAX_QUERY_LEN] = {0};
    ULONG language_code = 0;
    UBYTE flag = 0;
    GLOBAL_SEARCH_EVENT_PARAMS event_params;

    EVENT_QUERY_DBG(("EVENTQUERY_RetrieveProgramEventsForGlobalSearch : start of function"));

    if (search_str == NULL || filter == NULL)
    {
        return status;
    }

    if (*search_str == DVB_GB2312_PRE || *search_str == DVB_UNICODE_PRE)
    {
        strcpy(temp_str, &search_str[1]);
        PrepareSqlQueryForGlobalSearch(sql, filter, criteria, *search_str);
    }
    else
    {
        strcpy(temp_str, search_str);
        PrepareSqlQueryForGlobalSearch(sql, filter, criteria, 0);
    }

    strcat(temp_str, "%");
    if (*sql != '\0')
    {
        rc = sqlite3_prepare_v2(EVENTDBACCESS_GetEventDBHandleGSA(), sql, -1, &stmt, NULL);
        EVENT_QUERY_DBG(("prepare statement return status : %d : and ERR MSG : %s ",
            rc, sqlite3_errmsg(EVENTDBACCESS_GetEventDBHandleGSA())));

        /* TODO: category, searchField, threshold, timeLimit, criteriaFlags
         * To search with Event name, string should not have DVB prefix for that we are checking
         * first character, if DVB prefix exist we are removing.
         */
        rc |= sqlite3_bind_text(stmt,sqlite3_bind_parameter_index(stmt, ":EVENT_NAME"), temp_str, -1, SQLITE_STATIC);
        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":NO_OF_RECORDS"), (filter->max_results));
        EVENT_QUERY_DBG(("After Binding data status is : rc : %d", rc));

        rc = sqlite3_step(stmt);
        EVENT_QUERY_DBG(("sqlite3_step function return status : rc : %d", rc));
        while(rc == SQLITE_ROW)
        {
            /* TODO: e_gcre */
            flag = 0;
            event_params.event_type = SI_EVENT_FLAG;
            event_params.row_id = sqlite3_column_int(stmt, 0);
            event_params.event_id = sqlite3_column_int(stmt, 1);
            event_params.start_day = (USHORT)sqlite3_column_int(stmt, 4);
            event_params.duration = sqlite3_column_int(stmt, 5);
            event_params.start_time = GetStartTimeFromRowId(event_params.row_id, event_params.duration, event_params.start_day);
            event_params.free_CA_mode = sqlite3_column_int(stmt, 7);
            event_params.content_nibble = sqlite3_column_int(stmt, 8);
            event_params.user_nibble = sqlite3_column_int(stmt, 9);
            language_code = sqlite3_column_int(stmt, 10);
            event_params.Service_hash_key = sqlite3_column_int(stmt, 11);

            if (language_code != 0)
            {
                event_params.event_name[flag] = language_code;
                event_params.event_description[flag] = language_code;
                flag = 1;
            }
            strncpy((char *)&(event_params.event_name[flag]), (char *)sqlite3_column_text(stmt, 2), (EVENT_QUERY_MAX_NAME_LENGTH - flag));
            strncpy((char *)&(event_params.event_description[flag]), (char *)sqlite3_column_text(stmt, 6), (EVENT_QUERY_MAX_DESCRIPTION_LENGTH - flag));

            clbkFunc(param_args, (void *)&event_params);
            rc = sqlite3_step(stmt);
        }
        sqlite3_finalize(stmt);
        status = OK;
    }
    EVENT_QUERY_DBG(("EVENTQUERY_RetrieveProgramEventsForGlobalSearch : End of function status : %d", status));

    return status;
}

STATUS EVENTQUERY_RetrieveProgramEventsForAutoCompleteSearch(_out_ AUTO_COMPLETE_SEARCH_SESSION_INFO *session_info,
                                                              _out_ EVENTQUERY_ClBk clbkFunc)
{
    ULONG rc = 0;
    ULONG language_code = 0;
    UBYTE flag = 0;
    static char sql[EVENT_QUERY_MAX_QUERY_LEN] = {0};
    char temp_str[TEMP_STRING_LEN] = {0};
    sqlite3_stmt *stmt = NULL;
    AUTO_COMPLETE_SEARCH_FILTER *filter = session_info->filter;
    AUTO_COMPLETE_SEARCH_RESULT_ITEM event_params = {0};

    EVENT_QUERY_DBG(("EVENTQUERY_RetrieveProgramEventsForAutoCompleteSearch : start of function."));
    if (session_info == NULL || session_info->search_str == NULL)
    {
        return ERROR;
    }

    if (session_info->search_str[0] == DVB_GB2312_PRE || session_info->search_str[0] == DVB_UNICODE_PRE)
    {
        strcpy(temp_str, (char *)&(session_info->search_str[1]));
        PrepareSqlQueryForAutoCompleteSearch(sql, filter, session_info->search_str[0]);
    }
    else
    {
        strcpy(temp_str, (char *)session_info->search_str);
        PrepareSqlQueryForAutoCompleteSearch(sql, filter, 0);
    }
    strcat(temp_str, "%");
    if (*sql != '\0')
    {
        rc = sqlite3_prepare_v2(EVENTDBACCESS_GetEventDBHandleGSA(), sql, -1, &stmt, NULL);
        EVENT_QUERY_DBG(("prepare statement return status : %d : and ERR MSG : %s ",
            rc, sqlite3_errmsg(EVENTDBACCESS_GetEventDBHandleGSA())));

        EVENT_QUERY_DBG(("Search String : %s", temp_str));
        rc |= sqlite3_bind_text(stmt,sqlite3_bind_parameter_index(stmt, ":EVENT_NAME"), temp_str, -1, SQLITE_STATIC);
        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":NO_OF_RECORDS"), filter->max_results);

        /* TODO: searchField, sourceType, timeLimit */
        rc |= sqlite3_step(stmt);
        EVENT_QUERY_DBG(("sqlite3_step : rc : %d", rc));
        while(rc == SQLITE_ROW)
        {
            flag = 0;
            EVENT_QUERY_DBG(("RECORD FOUND................"));
            language_code = sqlite3_column_int(stmt, 1);
            if (language_code != 0)
            {
                event_params.string[flag] = language_code;
                flag = 1;
            }
            strncpy((char *)&(event_params.string[flag]),(char *)sqlite3_column_text(stmt, 0), (MAX_AUTO_COMPLETE_RESULT_STRING_LEN - flag));
            event_params.source = 1;
            clbkFunc(session_info, (void *)&event_params);
            rc = sqlite3_step(stmt);
        }
        sqlite3_finalize(stmt);
    }
    EVENT_QUERY_DBG(("EVENTQUERY_RetrieveProgramEventsForAutoCompleteSearch : end of function"));

    return SQLITE_OK;
}


/*******************************************************************************
 *
 *  Function Name : PrepareSqlQueryForGlobalSearch
 *  Description   : Search the query
 *
 *  Parameters    : IN: char *sql
 *                      APP_GLOBAL_SEARCH_FILTER *filter
 *                      SORT_CRITERIA *criteria
 *                      UBYTE language_code
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void PrepareSqlQueryForGlobalSearch(char *sql,
                                           APP_GLOBAL_SEARCH_FILTER *filter,
                                           SORT_CRITERIA *criteria,
                                           UBYTE language_code)
{
    ULONG buff_end_pos = 0;
    SHORT day_index = 0;
    char db_str[10] = {0};

    buff_end_pos += sprintf(sql, "SELECT * FROM (");
    for (day_index = 0; day_index < EVENT_DB_EI_MAX_NUMBER_OF_DAYS; day_index++)
    {
        if(day_index != 0)
        {
            buff_end_pos += sprintf(&sql[buff_end_pos], " UNION ");
            sprintf(db_str, "day_%d.", day_index);
        }
        buff_end_pos += sprintf(&sql[buff_end_pos], " SELECT et.ROWID, et.e_id, et.e_name, et.e_gcre, et.e_sday, et.e_duration, \
        et.e_synp, et.e_free_ca_mode, et.e_content_nibbles, et.e_user_nibbles, et.e_character_code, si.ServiceHashKey \
        FROM %sevttbl_0 AS et,si_tables.ServiceIndex AS si \
        WHERE si.SubTable = %d AND si.StorageBit = ((et.ROWID & %d) >> %d) AND \
        si.ServIndex = ((et.ROWID & %d) >> %d) AND et.e_character_code = %d ",
        db_str, (day_index/NUMBER_OF_DAYS_IN_SUBTABLE), CDB_PG_STORAGE_BIT_MASK, CDB_PG_STORAGE_BIT_SHIFT,
        CDB_PG_SERV_INDEX_MASK, CDB_PG_SERVICE_INDEX_SHIFT, language_code);

        if (filter->search_field == ALL_STRING_FIELDS)
        {
            buff_end_pos += sprintf(&sql[buff_end_pos], "  AND (et.e_name LIKE :EVENT_NAME OR et.e_synp LIKE :EVENT_NAME) ");
        }
        else if (filter->search_field == SYNOPSIS)
        {
            buff_end_pos += sprintf(&sql[buff_end_pos], "  AND et.e_synp LIKE :EVENT_NAME ");
        }
        else
        {
            buff_end_pos += sprintf(&sql[buff_end_pos], "  AND et.e_name LIKE :EVENT_NAME ");
        }
    }

    if (criteria->type == SORT_TYPE_TITLE)
    {
    buff_end_pos += sprintf(&sql[buff_end_pos], " ) ORDER BY e_name ");
    }
    else if (criteria->type == SORT_TYPE_START_TIME)
    {
        buff_end_pos += sprintf(&sql[buff_end_pos], " ) ORDER BY e_sday, (ROWID & %d) ", CDB_PG_TIME_MASK);
    }
    else
    {
        buff_end_pos += sprintf(&sql[buff_end_pos], " ) ");
    }

    if (criteria->order == SORT_ORDER_DESCENDING)
    {
        buff_end_pos += sprintf(&sql[buff_end_pos], " DESC ");
    }
    else if (criteria->order == SORT_ORDER_ASCENDING)
    {
        buff_end_pos += sprintf(&sql[buff_end_pos], " ASC ");
    }
    buff_end_pos += sprintf(&sql[buff_end_pos], "  LIMIT :NO_OF_RECORDS;");
    EVENT_QUERY_DBG(("GLOBAL SEARCH SQL QUERY : %s", sql));
}

/*******************************************************************************
 *
 *  Function Name : PrepareSqlQueryForAutoCompleteSearch
 *  Description   : Searching the query
 *
 *  Parameters    : IN: char *sql
 *                      AUTO_COMPLETE_SEARCH_FILTER *filter
 *                      UBYTE language_code
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void PrepareSqlQueryForAutoCompleteSearch(char *sql,
                                                 AUTO_COMPLETE_SEARCH_FILTER *filter,
                                                 UBYTE language_code)
{
    ULONG buff_end_pos = 0;
    SHORT day_index = 0;
    char db_str[10] = {0};

    buff_end_pos += sprintf(sql, "SELECT * FROM ( ");
    for (day_index = 0; day_index < EVENT_DB_EI_MAX_NUMBER_OF_DAYS; day_index++)
    {
        if(day_index != 0)
        {
            buff_end_pos += sprintf(&sql[buff_end_pos], " UNION ");
            sprintf(db_str, "day_%d.", day_index);
        }

        buff_end_pos += sprintf(&sql[buff_end_pos], " SELECT et.e_name, et.e_character_code \
        FROM %sevttbl_0 AS et,si_tables.ServiceIndex AS si \
        WHERE si.SubTable = %d AND si.StorageBit = ((et.ROWID & %d) >> %d) AND \
        si.ServIndex = ((et.ROWID & %d) >> %d) AND et.e_character_code = %d",
        db_str, (day_index/NUMBER_OF_DAYS_IN_SUBTABLE), CDB_PG_STORAGE_BIT_MASK, CDB_PG_STORAGE_BIT_SHIFT,
        CDB_PG_SERV_INDEX_MASK, CDB_PG_SERVICE_INDEX_SHIFT, language_code);

        if (filter->search_field == ALL_STRING_FIELDS)
        {
            buff_end_pos += sprintf(&sql[buff_end_pos], "  AND (et.e_name LIKE :EVENT_NAME OR et.e_synp LIKE :EVENT_NAME) ");
        }
        else if (filter->search_field == SYNOPSIS)
        {
            buff_end_pos += sprintf(&sql[buff_end_pos], "  AND et.e_synp LIKE :EVENT_NAME ");
        }
        else
        {
            buff_end_pos += sprintf(&sql[buff_end_pos], "  AND et.e_name LIKE :EVENT_NAME ");
        }
    }
    buff_end_pos += sprintf(&sql[buff_end_pos], " ) ORDER BY e_name LIMIT :NO_OF_RECORDS;");
    EVENT_QUERY_DBG(("GLOBAL SEARCH SQL QUERY : %s", sql));
}

/*******************************************************************************
 *
 *  Function Name : GetStartTimeFromRowId
 *  Description   : Returns the event start time from the given row_id & duration
 *
 *  Parameters    : IN: row id and duration
 *  Changes       :
 *  Returns       : Start time
 *
 ******************************************************************************/
static ULONG GetStartTimeFromRowId(ULONG row_id, ULONG duration, USHORT e_sday)
{
    ULONG end_time = (ULONG)((row_id & CDB_PG_TIME_MASK) >> CDB_PG_END_TIME_SHIFT);
    ULONG offset_time = ((e_sday - MJD_01JAN1970) * SECONDS_PER_DAY);

    EVENT_QUERY_DBG(("GetStartTimeFromRowId: offset_time = %ld, end_time = %ld", offset_time, end_time));

    return (offset_time + (end_time - duration));
}

