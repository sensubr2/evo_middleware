/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Event Queries for Native Packer
*  File Name            : pkn_query.c
*  Author               : D. G. Patel
*  Originated           : 13-Dec-2013
*
*  Description          : Provides DB queries for event.
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "ucos.h"

/* CMCF Includes */
#include "system_common.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "rtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"

/* Core & Engine Includes */
#include "locator.h"
#include "service_common.h"

/* Service includes */
#include "dp_api.h"
#include "dp_common.h"
#include "db_client_api.h"
#include "dp_internal.h"
#include "service_db_cfg.h"
#include "service_api.h"
#include "dp_db_event.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "event_internal.h"
#include "pkn_log.h"
#include "pkn_query.h"
#include "pkn_internal.h"

/*SafeC Includes*/
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* Buffer used to create queries */
/* As we have separate user story to do config chnages properly
   hardcoded MAX_LOCAL_TEMP_BUFFER as 7000 as of now
   TODO : We should take care of this buffer size properly according
   no of eitsc days  */
#define MAX_LOCAL_TEMP_BUFFER     (7000)

#define MAX_SUB_TABLES_SUPPORTED (2)

/* Enum hold filter and sort data type */
typedef enum _PKN_FILTER_AND_SORT_TYPE_
{
    PKN_FILTER_AND_SORT_TYPE_UNDEF      = 0,

    PKN_FILTER_AND_SORT_TYPE_LOCATOR    = 1,
    PKN_FILTER_AND_SORT_TYPE_PF_EVENT   = 2,
    PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC = 3,
    PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_DESC = 4,
    PKN_FILTER_AND_SORT_TYPE_GRID_INC_CURRENT = 5,
    PKN_FILTER_AND_SORT_TYPE_GRID_EXC_CURRENT = 6,
    PKN_FILTER_AND_SORT_TYPE_LAST       = 7
} PKN_FILTER_AND_SORT_TYPE;

/* Structure to hold sqlite prepared statement and locator mapping */
typedef struct _PKN_STATEMENTS_
{
    DBC_SOURCE_DB               source_db;
    sqlite3_stmt *              sqlite_statement;
    int32_t                     sqlite_status;

    PKN_FILTER_AND_SORT_TYPE    type;
    union
    {
        unsigned long long          row_id;
        LOCATOR                     locator;
        PKN_PF_EVENT_FILTER         pf_event_filter;
        PKN_GRID_EVENT_FILTER       grid_event_filter;
        PKN_CRID_EVENTS_FILTER      pkn_crid_events_filter;
        DBS_GET_SERVICE_INFO_FILTER serv_info_filter;
    } data;
} PKN_STATEMENTS;

static char             f_temp_buffer[MAX_LOCAL_TEMP_BUFFER] = {0};
static PKN_STATEMENTS   f_pkn_statements[PKN_STATEMENT_TYPE_MAX_VALUE] =
{
/*00*/  {DBC_SOURCE_DB_SERVICE, NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_LOCATOR, {0}},
/*01*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_LOCATOR, {0}},
/*02*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_PF_EVENT, {0}},
/*03*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_PF_EVENT, {0}},
/*04*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*05*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_DESC, {0}},
/*06*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_INC_CURRENT, {0}},
/*07*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EXC_CURRENT, {0}},
/*08*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*09*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*10*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*11*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*12*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*13*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*14*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*15*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*16*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*17*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*18*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*19*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*20*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*21*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*22*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*23*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*24*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*25*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*26*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*27*/  {DBC_SOURCE_DB_EVENT,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_GRID_EVENT_BY_START_TIME_ASC, {0}},
/*28*/  {DBC_SOURCE_DB_SERVICE,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_LOCATOR, {0}},
/*29*/  {DBC_SOURCE_DB_SERVICE,   NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_LOCATOR, {0}},
/*30*/  {DBC_SOURCE_DB_SERVICE, NULL, SQLITE_ERROR, PKN_FILTER_AND_SORT_TYPE_LOCATOR, {0}},
};

static bool isPrepareRequired(
                        PKN_STATEMENT_TYPE  statement_type,
                        void *              filter_and_sort_data);
static SYSTEM_STATUS prepareStatement(
                        PKN_STATEMENT_TYPE  statement_type,
                        void *              filter_and_sort_data,
                        sqlite3 *           db_handle);
static SYSTEM_STATUS isFilterAndSortSame(
                        PKN_STATEMENT_TYPE  statement_type,
                        void *              filter_and_sort_data,
                        bool *              is_filter_and_sort_same);
static SYSTEM_STATUS executePrepareStatement(
                        PKN_STATEMENT_TYPE  statement_type,
                        void *              filter_and_sort_data,
                        sqlite3 *           db_handle);

static bool isPrepreRequiredForServiceRef(SERVICE_REF *given_serv_ref,
                SERVICE_REF *current_serv_ref);

static void updateGridWindowStatement(PKN_GRID_EVENT_FILTER * grid_event_filter,
                uint32_t *query_index);

static BOOLEAN isEventDBstatements(PKN_STATEMENT_TYPE statement_type);

SYSTEM_STATUS PKN_CheckAndGetStatement(
                    PKN_STATEMENT_TYPE      statement_type,
                    void *                  filter_and_sort_data,
                    sqlite3_stmt **         sqlite_statement)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS       local_status = DP_API_STATUS_NOT_OK;
    int32_t             local_sqlite_status = SQLITE_ERROR;
    sqlite3 *           db_handle;
    DBC_CLIENT_HANDLE   client_handle = PKN_GetClientHandle();
    bool                is_filter_and_sort_same = FALSE;
    bool                got_db_access = FALSE;
    bool                is_statement_ready = FALSE;

    PKN_DECLARE_FUNCTION("PKN_CheckAndGetStatement");
    PKN_LOG_FN_ENTRY();

    /* Reset return values */
    *sqlite_statement = NULL;

    if (PKN_STATEMENT_TYPE_MAX_VALUE <= statement_type)
    {
        PKN_LOG_FATAL(("statement_type: %d is invalid, max: %d",
            statement_type, PKN_STATEMENT_TYPE_MAX_VALUE));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DBC_AcquireDBAccess(
                                client_handle,
                                f_pkn_statements[statement_type].source_db,
                                DBC_DB_ACCESS_TYPE_READ,
                                &db_handle);

        if ((DP_API_STATUS_NEW_DB_HANDLE == return_status) ||
            ((DP_API_STATUS_OK == return_status) &&
                ((NULL == f_pkn_statements[statement_type].sqlite_statement) ||
                    isPrepareRequired(statement_type, filter_and_sort_data))))
        {
            got_db_access = TRUE;

            /* Check and finalized statements */
            if (NULL != f_pkn_statements[statement_type].sqlite_statement)
            {
                if (SQLITE_OK != (local_sqlite_status =
                        DP_SQLITE3_FINALIZE(f_pkn_statements[statement_type].sqlite_statement)))
                {
                    PKN_LOG_ERROR((
                        "sqlite3_finalize(statement_type: %d, stmt_handle: 0x%08X) failed with 0x%08X [%s] " \
                        "!!! Ignoring error [0x%08x] !!!",
                            statement_type, f_pkn_statements[statement_type].sqlite_statement,
                            local_sqlite_status, sqlite3_errmsg(db_handle), local_sqlite_status));

                    /* This statement is to avoid empty block in case of release mode */
                    local_sqlite_status = SQLITE_ERROR;
                }
            }

            /* Prepare sqlite statement again */
            if (!SYSTEM_STATUS_IS_OK(return_status = prepareStatement(
                                                        statement_type,filter_and_sort_data,
                                                        db_handle)))
            {
                is_statement_ready = FALSE;

                PKN_LOG_FATAL((
                    "prepareStatement(client_handle: 0x%08X, db_handle: 0x%08X, " \
                    "statement_type: %d) failed with 0x%08X",
                        client_handle, db_handle, statement_type, return_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                is_statement_ready = TRUE;
            }
        }
        else if ( (DP_API_STATUS_NEW_DB_HANDLE == return_status) ||
                  (DP_API_STATUS_OK == return_status) )
        {
            got_db_access = TRUE;
            is_statement_ready = TRUE;
        }
        else
        {
            got_db_access = FALSE;

            PKN_LOG_FATAL((
                "DBC_AcquireDBAccess(client_handle: 0x%08X, source_db: %d, "\
                "access_type: %d) failed with 0x%08X",
                    client_handle, f_pkn_statements[statement_type].source_db, DBC_DB_ACCESS_TYPE_READ,
                    return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

        if (TRUE == is_statement_ready)
        {
#ifdef FEATURE_MULTI_PROC_SYSTEM
            /* DEFECT:16114: In case of multiprocess(journal_mode=WAL),
               statement will be always executed freshly  */
            if (!SYSTEM_STATUS_IS_OK(return_status = executePrepareStatement(
                                                        statement_type,
                                                        filter_and_sort_data,
                                                        db_handle)))
            {
                PKN_LOG_FATAL((
                    "executePrepareStatement(client_handle: 0x%08X, db_handle: 0x%08X, " \
                    "statement_type: %d) failed with 0x%08X",
                        client_handle, db_handle, statement_type, return_status));
                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
#else
            /* Check if filter & sort is same */
            if (!SYSTEM_STATUS_IS_OK(return_status = isFilterAndSortSame(
                                                        statement_type,
                                                        filter_and_sort_data,
                                                        &is_filter_and_sort_same)))
            {
                PKN_LOG_FATAL((
                    "isFilterAndSortSame(client_handle: 0x%08X, db_handle: 0x%08X, " \
                    "statement_type: %d) failed with 0x%08X",
                        client_handle, db_handle, statement_type, return_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }

            if (SYSTEM_STATUS_IS_OK(return_status) && (FALSE == is_filter_and_sort_same))
            {
                /* Prepare sqlite statement again */
                if (!SYSTEM_STATUS_IS_OK(return_status = executePrepareStatement(
                                                            statement_type,
                                                            filter_and_sort_data,
                                                            db_handle)))
                {
                    PKN_LOG_FATAL((
                        "executePrepareStatement(client_handle: 0x%08X, db_handle: 0x%08X, " \
                        "statement_type: %d) failed with 0x%08X",
                            client_handle, db_handle, statement_type, return_status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                }
            }
#endif  /* FEATURE_MULTI_PROC_SYSTEM */
            if (SYSTEM_STATUS_IS_OK(return_status))
            {
                if (TRUE == is_filter_and_sort_same)
                {
                    PKN_LOG_INFO3(("saved prepare and execution for this call"));
                }

                *sqlite_statement = f_pkn_statements[statement_type].sqlite_statement;
                if (SQLITE_ROW == f_pkn_statements[statement_type].sqlite_status)
                {
                    PKN_LOG_INFO1(("event_id: %d event_duration: %d, name: [%s]",
                        sqlite3_column_int(*sqlite_statement, PKN_EVENT_COL_INDEX_EVENT_ID),
                        sqlite3_column_int(*sqlite_statement, PKN_EVENT_COL_INDEX_DURATION),
                        sqlite3_column_text(*sqlite_statement, PKN_EVENT_COL_INDEX_EVENT_NAME)));

                    return_status = DP_API_STATUS_OK;
                }
                else if (SQLITE_DONE == f_pkn_statements[statement_type].sqlite_status)
                {
                    PKN_LOG_WARN(("statement_type: %d, sqlite_status: %d, release stmt will be done automatically.",
                        statement_type, f_pkn_statements[statement_type].sqlite_status));

                    return_status = DP_API_STATUS_NO_DATA;
                }
                else
                {
                    PKN_LOG_ERROR(("statement_type: %d, sqlite_status: %d",
                        statement_type, f_pkn_statements[statement_type].sqlite_status));
                    return_status = DP_API_STATUS_NOT_OK;
                }
            }
        }

        if ((TRUE == got_db_access) && !SYSTEM_STATUS_IS_OK(return_status))
        {
            /* Release DB access in case of error */
            if (!SYSTEM_STATUS_IS_OK(local_status = DBC_ReleaseDBAccess(
                                                        client_handle,
                                                        f_pkn_statements[statement_type].source_db,
                                                        DBC_DB_ACCESS_TYPE_READ)))
            {
                PKN_LOG_WARN((
                    "DBC_ReleaseDBAccess(client_handle: 0x%08X, source_db: %d, "\
                    "access_type: %d) failed with 0x%08X !!! Ignoring error [0x%08X] !!!",
                        client_handle, f_pkn_statements[statement_type].source_db, DBC_DB_ACCESS_TYPE_READ,
                        local_status, local_status));

                /* This statement is to avoid empty block in case of release mode */
                local_status = DP_API_STATUS_NOT_OK;
            }
        }
    }

    PKN_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS PKN_ReleaseStatement(
                    PKN_STATEMENT_TYPE      statement_type,
                    sqlite3_stmt *          sqlite_statement)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    DBC_CLIENT_HANDLE   client_handle = PKN_GetClientHandle();

    PKN_DECLARE_FUNCTION("PKN_ReleaseStatement");
    PKN_LOG_FN_ENTRY();

    /* Perform sanity check of statement */
    if (PKN_STATEMENT_TYPE_MAX_VALUE <= statement_type)
    {
        PKN_LOG_FATAL(("statement_type: %d is invalid, max: %d",
            statement_type, PKN_STATEMENT_TYPE_MAX_VALUE));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (f_pkn_statements[statement_type].sqlite_statement != sqlite_statement)
    {
        PKN_LOG_ERROR(("Invalid sqlite statement"));

        return_status = DP_API_STATUS_NOT_OK;
    }
#ifdef FEATURE_MULTI_PROC_SYSTEM
    else if (SQLITE_OK != DP_SQLITE3_RESET(sqlite_statement))
    {
        PKN_LOG_ERROR(("sqlite3_reset(statement_type: %d) failed..", statement_type));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != DP_SQLITE3_CLEAR_BINDINGS(sqlite_statement))
    {
        PKN_LOG_ERROR(("sqlite3_clear_bindings(statement_type: %d) failed..", statement_type));

        return_status = DP_API_STATUS_NOT_OK;
    }
#endif /* FEATURE_MULTI_PROC_SYSTEM */
    else if (!SYSTEM_STATUS_IS_OK(return_status = DBC_ReleaseDBAccess(
                                                        client_handle,
                                                        f_pkn_statements[statement_type].source_db,
                                                        DBC_DB_ACCESS_TYPE_READ)))
    {
        PKN_LOG_ERROR(("DBC_ReleaseDBAccess(client_handle: 0x%08X) failed with 0x%08X",
            client_handle, return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    PKN_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS PKN_FreeAllEventDBStatements(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type;

    PKN_DECLARE_FUNCTION("PKN_FinalizeAllStatements");
    PKN_LOG_FN_ENTRY();

    for (statement_type = 0; statement_type < PKN_STATEMENT_TYPE_MAX_VALUE; statement_type++)
    {
        if ((TRUE == isEventDBstatements(statement_type))
             && (NULL != f_pkn_statements[statement_type].sqlite_statement))
        {
            if (SQLITE_OK != (return_status =
                    DP_SQLITE3_FINALIZE(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_ERROR((
                    "sqlite3_finalize(statement_type: %d, stmt_handle: 0x%08X) failed with 0x%08X " \
                    "!!! Ignoring error [0x%08x] !!!",
                        statement_type, f_pkn_statements[statement_type].sqlite_statement,
                        return_status, return_status));
            }
            else
            {
                f_pkn_statements[statement_type].sqlite_statement = NULL;
            }
        }
    }

    /* Ignoring any error that is occured during finalize */
    return_status = DP_API_STATUS_OK;

    PKN_LOG_FN_EXIT(return_status);
    return (return_status);
}

static void resetServiceCacheData(PKN_STATEMENT_TYPE statement_type)
{
    switch (statement_type)
    {
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR:
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR_CONNECTED:
        {
            memset_s((void*)&(f_pkn_statements[statement_type].data.serv_info_filter),
                sizeof(DBS_GET_SERVICE_INFO_FILTER), 0, sizeof(DBS_GET_SERVICE_INFO_FILTER));
        }
            break;

        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_LCN:
        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_EQUIVALENCE_KEY:
        {
            memset_s((void*)&(f_pkn_statements[statement_type].data.locator),
                sizeof(LOCATOR), 0, sizeof(LOCATOR));
        }
            break;

        default:
            break;
    }
}

static bool isTsMatched(PKN_STATEMENT_TYPE           statement_type,
                        DBS_PL_APP_NEW_SDT_SUB_TABLE *sdt_payload)
{
    bool is_ts_updated = FALSE;

    switch (statement_type)
    {
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR:
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR_CONNECTED:
        {
            if ((f_pkn_statements[statement_type].data.serv_info_filter.serv_ref.transport_stream_id == sdt_payload->ts_id) &&
                (f_pkn_statements[statement_type].data.serv_info_filter.serv_ref.original_network_id == sdt_payload->on_id))
            {
                is_ts_updated = TRUE;
            }
        }
            break;

        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_LCN:
        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_EQUIVALENCE_KEY:
        {
            if ((f_pkn_statements[statement_type].data.locator.loc.srv_ref.transport_stream_id == sdt_payload->ts_id) &&
                (f_pkn_statements[statement_type].data.locator.loc.srv_ref.original_network_id == sdt_payload->on_id))
            {
                is_ts_updated = TRUE;
            }
        }
            break;

        default:
            break;
    }
    return is_ts_updated;
}

SYSTEM_STATUS PKN_ResetServiceStatements(uint32_t   event, void *payload)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_MAX_VALUE;
    DBS_PL_APP_NEW_SDT_SUB_TABLE *app_sdt_payload = NULL;
    DBS_PL_APP_NEW_EIT_REF_SUB_TABLE *app_eitref_subtable_payload = NULL;
    DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE *app_eitsch_subtable_payload = NULL;

    PKN_DECLARE_FUNCTION("PKN_ResetServiceStatements");
    PKN_LOG_FN_ENTRY();

    for (statement_type = 0; statement_type < PKN_STATEMENT_TYPE_MAX_VALUE; statement_type++)
    {
        switch (event)
        {
            case EVENT_DBS_BAT_UPDATED:
            {
                if ((FALSE == isEventDBstatements(statement_type)) &&
                    (NULL != f_pkn_statements[statement_type].sqlite_statement))
                {
                    PKN_LOG_INFO1(("Resetting cache data: %d", statement_type));
                    resetServiceCacheData(statement_type);
                }
            }
                break;

            case EVENT_DBS_SDT_UPDATED:
            {
                app_sdt_payload = (DBS_PL_APP_NEW_SDT_SUB_TABLE *)payload;
                if (NULL != app_sdt_payload)
                {
                    if ((FALSE == isEventDBstatements(statement_type)) &&
                        (NULL != f_pkn_statements[statement_type].sqlite_statement) &&
                        (TRUE == isTsMatched(statement_type, app_sdt_payload)))
                    {
                        PKN_LOG_INFO1(("SDT updates received for the TS<%d %d>."
                                "Resetting the statement: %d", app_sdt_payload->ts_id,
                            app_sdt_payload->on_id, statement_type));
                        resetServiceCacheData(statement_type);
                    }
                }
            }
                break;

            case EVENT_DBS_EITREF_UPDATED:
            {
                app_eitref_subtable_payload = (DBS_PL_APP_NEW_EIT_REF_SUB_TABLE *)payload;
                if ((isEventDBstatements(statement_type)) &&
                    (f_pkn_statements[statement_type].data.locator.loc.evt_ref.service_id == app_eitref_subtable_payload->service.service_id) &&
                    (f_pkn_statements[statement_type].data.locator.loc.evt_ref.transport_stream_id == app_eitref_subtable_payload->service.transport_stream_id) &&
                    (f_pkn_statements[statement_type].data.locator.loc.evt_ref.original_network_id == app_eitref_subtable_payload->service.original_network_id))
                {
                    if (NULL != f_pkn_statements[statement_type].sqlite_statement)
                    {
                        PKN_LOG_INFO1(("EIT REF updates received for the TS. "
                            "Resetting the statement: %d", statement_type));
                        memset(&(f_pkn_statements[statement_type].data.locator), 0x00, sizeof(LOCATOR));
                    }
                }
            }
                break;

            case EVENT_DBS_EITSCH_UPDATED:
            {
                app_eitsch_subtable_payload = (DBS_PL_APP_NEW_EIT_SCH_SUB_TABLE *)payload;
                if ((isEventDBstatements(statement_type)) &&
                    (f_pkn_statements[statement_type].data.locator.loc.evt_ref.service_id == app_eitsch_subtable_payload->service.service_id) &&
                    (f_pkn_statements[statement_type].data.locator.loc.evt_ref.transport_stream_id == app_eitsch_subtable_payload->service.transport_stream_id) &&
                    (f_pkn_statements[statement_type].data.locator.loc.evt_ref.original_network_id == app_eitsch_subtable_payload->service.original_network_id))
                {
                    if (NULL != f_pkn_statements[statement_type].sqlite_statement)
                    {
                        PKN_LOG_INFO1(("EIT REF updates received for the TS. "
                                "Resetting the statement: %d", statement_type));
                        memset(&(f_pkn_statements[statement_type].data.locator), 0x00, sizeof(LOCATOR));
                    }
                }
            }
                break;

            default:
                break;
        }
    }
    PKN_LOG_FN_EXIT(return_status);
    return (return_status);
}

static bool isPrepareRequired(
                        PKN_STATEMENT_TYPE  statement_type,
                        void *              filter_and_sort_data)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    PKN_GRID_EVENT_FILTER * given_grid_filter;
    PKN_GRID_EVENT_FILTER * current_grid_filter;
    NDS_TIME                current_time;
    ULONG                   current_time_in_ansi = 0;
    int                     given_start_db_day = 0;
    int                     given_end_db_day = 0;
    int                     current_start_db_day = 0;
    int                     current_end_db_day = 0;
    bool                    is_prepare_required = FALSE;

    PKN_DECLARE_FUNCTION("isPrepareRequired");
    PKN_LOG_FN_ENTRY();

    switch (statement_type)
    {
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR:
        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_LCN:
        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_EQUIVALENCE_KEY:
        case PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR:
        case PKN_STATEMENT_TYPE_GET_CURRENT_EVENT:
        case PKN_STATEMENT_TYPE_GET_NEXT_EVENT:
        case PKN_STATEMENT_TYPE_GET_EVENT_BY_ROWID:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_ASC:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_DESC:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO :
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO_AND_DAY_ONE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE   :
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE_AND_DAY_TWO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO_AND_DAY_THREE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE_AND_FOUR:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR_AND_FIVE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE_AND_SIX:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX_AND_SEVEN:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SEVEN:
        case PKN_STATEMENT_TYPE_GET_GRID_NEXT_EVENT:
        case PKN_STATEMENT_TYPE_GET_CRID_EVENTS:
        case PKN_STATEMENT_TYPE_GET_PUSH_EVENTS:
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR_CONNECTED:
            is_prepare_required = FALSE;

            PKN_LOG_INFO3(("is_prepare_required: %d, type: %d",
                is_prepare_required, f_pkn_statements[statement_type].type));

            return_status = DP_API_STATUS_OK;
            break;

        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_BY_WINDOW:
        case PKN_STATEMENT_TYPE_GET_NUM_GRID_EVENT_BY_WINDOW:

            given_grid_filter = (PKN_GRID_EVENT_FILTER *)filter_and_sort_data;
            current_grid_filter = &f_pkn_statements[statement_type].data.grid_event_filter;

            GetUtcNdsCurrentTime(&current_time);
            APINdsTimeToAnsiTimeType(&current_time, &current_time_in_ansi);

            /* Override the current time as start time if start time is lesser */
            if (given_grid_filter->start_ansi_time < current_time_in_ansi)
            {
                given_grid_filter->start_ansi_time = current_time_in_ansi;
            }

            /* Get the start/end db day for the given grid filter */
            if (0 == given_grid_filter->end_ansi_time)
            {
                /* overriding the end_time to MAX db value as getDBDayForGrid()
                 * expects valid end time */
                current_time.mjd += (DBE_GetNumberOfDaysOfEI() - 1);
                APINdsTimeToAnsiTimeType(&current_time,
                        (ULONG *)&given_grid_filter->end_ansi_time);
            }
            getDBDayForGrid(given_grid_filter->start_ansi_time,
                given_grid_filter->end_ansi_time, &given_start_db_day, &given_end_db_day);

            /* Get the start/end db day for the current grid filter */
            if (0 == current_grid_filter->end_ansi_time)
            {
                GetUtcNdsCurrentTime(&current_time);

                /* overriding the end_time to MAX db value as getDBDayForGrid()
                 * expects valid end time */
                current_time.mjd += (DBE_GetNumberOfDaysOfEI() - 1);
                APINdsTimeToAnsiTimeType(&current_time,
                    (ULONG *)&current_grid_filter->end_ansi_time);
            }
            getDBDayForGrid(current_grid_filter->start_ansi_time,
                current_grid_filter->end_ansi_time, &current_start_db_day, &current_end_db_day);

            PKN_LOG_INFO3(("[Given] db_start: %d, db_end: %d, sort_type: %d, "
                "fetch_all_events:%d fetch_current_event:%d include_current_event:%d, include_end_time: %d "
                "[Current] db_start: %d, db_end: %d, sort_type: %d, "
                "fetch_all_events:%d fetch_current_event:%d include_current_event:%d, include_end_time: %d",
                given_start_db_day, given_end_db_day, given_grid_filter->sort_type,
                given_grid_filter->fetch_all_events,
                given_grid_filter->fetch_current_event,
                given_grid_filter->include_current_event,
                given_grid_filter->include_end_time,
                current_start_db_day, current_end_db_day, current_grid_filter->sort_type,
                current_grid_filter->fetch_all_events,
                current_grid_filter->fetch_current_event,
                current_grid_filter->include_current_event,
                current_grid_filter->include_end_time));

            if ((given_start_db_day != current_start_db_day) ||
                (given_end_db_day != current_end_db_day) ||
                (given_grid_filter->sort_type != current_grid_filter->sort_type) ||
                (given_grid_filter->fetch_all_events != current_grid_filter->fetch_all_events) ||
                (given_grid_filter->fetch_current_event != current_grid_filter->fetch_current_event) ||
                (given_grid_filter->include_current_event != current_grid_filter->include_current_event) ||
                (given_grid_filter->include_end_time != current_grid_filter->include_end_time) ||
                (isPrepreRequiredForServiceRef(&given_grid_filter->serv_ref,
                    &current_grid_filter->serv_ref)))
            {
                is_prepare_required = TRUE;
            }
            PKN_LOG_INFO3(("is_prepare_required: %d, type: %d",
                is_prepare_required, f_pkn_statements[statement_type].type));

            return_status = DP_API_STATUS_OK;
            break;

        default:
            PKN_LOG_FATAL(("statement_type: %d invalid", statement_type));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
            break;
    }
    PKN_LOG_FN_EXIT(is_prepare_required);
    return is_prepare_required;
}

static SYSTEM_STATUS prepareStatement(
                        PKN_STATEMENT_TYPE  statement_type,
                        void *              filter_and_sort_data,
                        sqlite3 *           db_handle)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    char *          sqlite_status_message;
    PKN_GRID_EVENT_FILTER * grid_event_filter;
    uint32_t        day_index;
    uint32_t        query_length;
    uint32_t        total_days_to_query;
    uint16_t        row_offset = 0;
    uint16_t        db_index = 0U;

    PKN_DECLARE_FUNCTION("prepareStatement");
    PKN_LOG_FN_ENTRY();

    total_days_to_query = DBE_GetNumberOfDaysOfEI();

    switch (statement_type)
    {
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR:
            /* Reset query length */
            query_length = 0;

            snprintf((char *)&f_temp_buffer[query_length],
                    MAX_LOCAL_TEMP_BUFFER, SQL_STMT_GET_SERVICE_INFO_ALL);

            PKN_LOG_INFO1(("statement_type: %d query: [%s]", statement_type, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                db_handle,
                                                f_temp_buffer,
                                                -1,
                                                &f_pkn_statements[statement_type].sqlite_statement,
                                                (const char **)&sqlite_status_message)))
            {
                PKN_LOG_FATAL((
                    "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

            case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR_CONNECTED:
                /* Reset query length */
                query_length = 0;

                snprintf((char *)&f_temp_buffer[query_length],
                        MAX_LOCAL_TEMP_BUFFER, SQL_STMT_GET_SERVICE_INFO_ALL_CONNECTED);

                PKN_LOG_INFO1(("statement_type: %d query: [%s]", statement_type, f_temp_buffer));

                if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                    db_handle,
                                                    f_temp_buffer,
                                                    -1,
                                                    &f_pkn_statements[statement_type].sqlite_statement,
                                                    (const char **)&sqlite_status_message)))
                {
                    PKN_LOG_FATAL((
                        "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                            statement_type, query_length, sqlite_status,
                            sqlite_status_message, f_temp_buffer));

                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_LCN:
            /* Reset query length */
            query_length = 0;

            snprintf((char *)&f_temp_buffer[query_length],
                    MAX_LOCAL_TEMP_BUFFER, PKN_QUERY_GET_ALTERNATE_LOCATOR);

            PKN_LOG_INFO1(("statement_type: %d query: [%s]", statement_type, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                db_handle,
                                                f_temp_buffer,
                                                -1,
                                                &f_pkn_statements[statement_type].sqlite_statement,
                                                (const char **)&sqlite_status_message)))
            {
                PKN_LOG_FATAL((
                    "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_EQUIVALENCE_KEY:
            /* Reset query length */
            query_length = 0;

            snprintf((char *)&f_temp_buffer[query_length],
                    MAX_LOCAL_TEMP_BUFFER, PKN_QUERY_GET_ALTERNATE_LOCATOR_BASED_ON_SERV_EQU_KEY);

            PKN_LOG_INFO1(("statement_type: %d query: [%s]", statement_type, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                db_handle,
                                                f_temp_buffer,
                                                -1,
                                                &f_pkn_statements[statement_type].sqlite_statement,
                                                (const char **)&sqlite_status_message)))
            {
                PKN_LOG_FATAL((
                    "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR:
            /* Reset query length */
            query_length = 0;

            /* Loop though for number of days */
            for (day_index = 0; day_index < total_days_to_query; day_index++)
            {
                if (0 < query_length)
                {
                    query_length += snprintf(
                                        (char *)&f_temp_buffer[query_length],
                                        MAX_LOCAL_TEMP_BUFFER - query_length,
                                        " UNION ALL ");
                }

                query_length += sprintf(
                                        (char *)&f_temp_buffer[query_length],
                                        PKN_QUERY_GET_EVENT_BY_LOCATOR,
                                        DP_EVENT_TABLE_PREFIX_NAME,
                                        day_index);
            }

            strcat((char *)&f_temp_buffer[0], " LIMIT 1");

            PKN_LOG_INFO1(("Preparing for statement_type: %d day_index: %d query: [%s]",
                statement_type, day_index, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                db_handle,
                                                f_temp_buffer,
                                                -1,
                                                &f_pkn_statements[statement_type].sqlite_statement,
                                                (const char **)&sqlite_status_message)))
            {
                PKN_LOG_ERROR((
                    "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case PKN_STATEMENT_TYPE_GET_CURRENT_EVENT:
        case PKN_STATEMENT_TYPE_GET_NEXT_EVENT:
            if ( (statement_type == PKN_STATEMENT_TYPE_GET_CURRENT_EVENT) )
            {
                total_days_to_query = 1;
                row_offset = 0;
            }
            else
            {
                total_days_to_query = 2;
                row_offset = 1;
            }

            /* Reset query length */
            query_length = 0;

            for (day_index = 0; day_index < total_days_to_query; day_index++)
            {
                if (0 < query_length)
                {
                        query_length += sprintf(
                        (char *)&f_temp_buffer[query_length],
                                            " UNION ");
                }

                    query_length += sprintf(
                        (char *)&f_temp_buffer[query_length],
                                        PKN_QUERY_GET_SERVICE_EVENTS,
                        DP_EVENT_TABLE_PREFIX_NAME,
                                        day_index);
                }
                sprintf((char *)&f_temp_buffer[query_length], " LIMIT %d,:C", row_offset);

                PKN_LOG_INFO1(("Preparing for statement_type: %d day_index: %d query: [%s]",
                    statement_type, day_index, f_temp_buffer));

                if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                    db_handle,
                                                    f_temp_buffer,
                                                    -1,
                                                    &f_pkn_statements[statement_type].sqlite_statement,
                                                    (const char **)&sqlite_status_message)))
                {
                    PKN_LOG_ERROR((
                        "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                            statement_type, query_length, sqlite_status,
                            sqlite_status_message, f_temp_buffer));

                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
            break;

#ifdef PPVR_SERIES_SUPPORTED
        case PKN_STATEMENT_TYPE_GET_GRID_NEXT_EVENT:
            /* Reset query length */
            query_length = 0;
            row_offset = 1;
            for (day_index = 0; day_index < total_days_to_query; day_index++)
            {
                if (0 < query_length)
                {
                        query_length += sprintf(
                        (char *)&f_temp_buffer[query_length],
                                            " UNION ");
                }

                    query_length += sprintf(
                        (char *)&f_temp_buffer[query_length],
                                        PKN_QUERY_GET_SERVICE_EVENTS,
                        DP_EVENT_TABLE_PREFIX_NAME,
                                        day_index);
                }

                sprintf((char *)&f_temp_buffer[query_length], " LIMIT %d,:C", row_offset);

                PKN_LOG_INFO1(("Preparing for statement_type: %d day_index: %d query: [%s]",
                    statement_type, day_index, f_temp_buffer));

                if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                    db_handle,
                                                    f_temp_buffer,
                                                    -1,
                                                    &f_pkn_statements[statement_type].sqlite_statement,
                                                    (const char **)&sqlite_status_message)))
                {
                    PKN_LOG_ERROR((
                        "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                            statement_type, query_length, sqlite_status,
                            sqlite_status_message, f_temp_buffer));

                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
            break;

        case PKN_STATEMENT_TYPE_GET_CRID_EVENTS:
            /* Reset query length */
            query_length = 0;
            row_offset = ((PKN_CRID_EVENTS_FILTER *)filter_and_sort_data)->offset;

            for (day_index = 0; day_index < total_days_to_query; day_index++)
            {
                if (0 < query_length)
                {
                        query_length += sprintf(
                        (char *)&f_temp_buffer[query_length],
                                            " UNION ALL ");
                }

                query_length += sprintf(
                    (char *)&f_temp_buffer[query_length],
                                    PKN_QUERY_GET_CRID_EVENTS,
                                    DP_EVENT_TABLE_PREFIX_NAME,
                                    day_index );
            }

            sprintf((char *)&f_temp_buffer[query_length], " GROUP BY MY_ROWID LIMIT :H,:I");

            PKN_LOG_INFO1(("Preparing for statement_type: %d day_index: %d query: [%s]",
                statement_type, day_index, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                db_handle,
                                                f_temp_buffer,
                                                -1,
                                                &f_pkn_statements[statement_type].sqlite_statement,
                                                (const char **)&sqlite_status_message)))
            {
                PKN_LOG_ERROR((
                    "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case PKN_STATEMENT_TYPE_GET_PUSH_EVENTS :
            /* Reset query length */
            query_length = 0;
            row_offset = ((PKN_CRID_EVENTS_FILTER *)filter_and_sort_data)->offset;

            for (day_index = 0; day_index < total_days_to_query; day_index++)
            {
                if (0 < query_length)
                {
                        query_length += sprintf(
                        (char *)&f_temp_buffer[query_length],
                                            " UNION ALL ");
                }

                query_length += sprintf(
                    (char *)&f_temp_buffer[query_length],
                                    PKN_QUERY_GET_PUSH_EVENTS,
                                    DP_EVENT_TABLE_PREFIX_NAME,
                                    day_index );
            }

            sprintf((char *)&f_temp_buffer[query_length], " GROUP BY MY_ROWID LIMIT :D,:E");

            PKN_LOG_INFO1(("Preparing for statement_type: %d day_index: %d query: [%s]",
                statement_type, day_index, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                db_handle,
                                                f_temp_buffer,
                                                -1,
                                                &f_pkn_statements[statement_type].sqlite_statement,
                                                (const char **)&sqlite_status_message)))
            {
                PKN_LOG_ERROR((
                    "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

#endif

        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_ASC:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_DESC:
            /* Reset query length */
            query_length = 0;

            for (day_index = 0; day_index < total_days_to_query; day_index++)
            {
                if (0 < query_length)
                {
                    query_length += sprintf(
                    (char *)&f_temp_buffer[query_length],
                                        " UNION ");
                }

                query_length += sprintf(
                                    (char *)&f_temp_buffer[query_length],
                                    PKN_QUERY_GET_SERVICE_EVENTS,
                                    DP_EVENT_TABLE_PREFIX_NAME,
                                    day_index);
            }

            if (PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_DESC == statement_type)
            {
                sprintf((char *)&f_temp_buffer[query_length], (char *)" ORDER BY MY_ROWID DESC LIMIT :C");
            }
            else
            {
                sprintf((char *)&f_temp_buffer[query_length], (char *)" LIMIT :C");
            }

            PKN_LOG_INFO1(("Preparing for statement_type: %d day_index: %d query: [%s]", statement_type, day_index, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = sqlite3_prepare_v2(
                                                db_handle,
                                                f_temp_buffer,
                                                -1,
                                                &f_pkn_statements[statement_type].sqlite_statement,
                                                (const char **)&sqlite_status_message)))
            {
                PKN_LOG_ERROR((
                    "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
        break;

        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SEVEN:
            /* Reset query length */
            query_length = 0;

            /* calculate the db_index by subtracting from PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO, then
             * we will get the exact db index to query the event information */
            db_index = (statement_type - PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO);

            sprintf(
                    (char *)&f_temp_buffer[query_length],
                    PKN_QUERY_GET_GRID_EVENT_SINGLE_DAY,
                    DP_EVENT_TABLE_PREFIX_NAME,  db_index);
            query_length = strlen((char *)&f_temp_buffer[0]);

            PKN_LOG_INFO1(("Preparing for statement_type: %d day_index: %d query: [%s]",
                                statement_type,
                                db_index,
                                f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                        db_handle,
                                                        f_temp_buffer,
                                                        -1,
                                                        &f_pkn_statements[statement_type].sqlite_statement,
                                                        (const char **)&sqlite_status_message)))
            {
                PKN_LOG_ERROR((
                        "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO_AND_DAY_ONE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE_AND_DAY_TWO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO_AND_DAY_THREE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE_AND_FOUR:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR_AND_FIVE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE_AND_SIX:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX_AND_SEVEN:

            /* calculate the db_index to attach two tables by subtracting from PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO_AND_DAY_ONE*/
            db_index = statement_type - PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO_AND_DAY_ONE;

            /* Reset query length */
            query_length = 0;

            sprintf(
                (char *)&f_temp_buffer[query_length],
                PKN_QUERY_GET_GRID_EVENT_TWO_DAYS,
                DP_EVENT_TABLE_PREFIX_NAME,db_index,
                DP_EVENT_TABLE_PREFIX_NAME,db_index+ 1);
            query_length = strlen((char *)&f_temp_buffer[0]);

            PKN_LOG_INFO1(("Preparing for statement_type: %d day_index: %d AND day_index: %d query: [%s]", statement_type, db_index,db_index + 1, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                            db_handle,
                                                            f_temp_buffer,
                                                            -1,
                                                            &f_pkn_statements[statement_type].sqlite_statement,
                                                            (const char **)&sqlite_status_message)))
            {
                PKN_LOG_ERROR((
                        "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_BY_WINDOW:
            /* Reset query length */
            query_length = 0;

            grid_event_filter = (PKN_GRID_EVENT_FILTER *)filter_and_sort_data;

            updateGridWindowStatement(grid_event_filter, &query_length);

            query_length += snprintf((char *)&f_temp_buffer[query_length],
                (MAX_LOCAL_TEMP_BUFFER - query_length),
                " GROUP BY MY_ROWID %s LIMIT :C,:D;",
                (PKN_SORT_TYPE_DESC == grid_event_filter->sort_type) ?
                    " ORDER BY MY_ROWID DESC " : "");

            PKN_LOG_INFO1(("query_length[%d] query:[%s]", query_length, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                        db_handle,
                                                        f_temp_buffer,
                                                        -1,
                                                        &f_pkn_statements[statement_type].sqlite_statement,
                                                        (const char **)&sqlite_status_message)))
            {
                PKN_LOG_ERROR((
                        "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));
                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case PKN_STATEMENT_TYPE_GET_NUM_GRID_EVENT_BY_WINDOW:
            /* Reset query length */
            query_length = 0;

            grid_event_filter = (PKN_GRID_EVENT_FILTER *)filter_and_sort_data;

            query_length += snprintf((char *)&f_temp_buffer[query_length],
                                (MAX_LOCAL_TEMP_BUFFER - query_length),
                                "SELECT COUNT(MY_ROWID) FROM (");

            updateGridWindowStatement(grid_event_filter, &query_length);

            query_length += snprintf((char *)&f_temp_buffer[query_length],
                                (MAX_LOCAL_TEMP_BUFFER - query_length),
                                " GROUP BY MY_ROWID LIMIT :C,:D);");

            PKN_LOG_INFO1(("query_length: %d query: [%s]", query_length, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                        db_handle,
                                                        f_temp_buffer,
                                                        -1,
                                                        &f_pkn_statements[statement_type].sqlite_statement,
                                                        (const char **)&sqlite_status_message)))
            {
                PKN_LOG_ERROR((
                        "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        case PKN_STATEMENT_TYPE_GET_EVENT_BY_ROWID:
            /* Reset query length */
            query_length = 0;

            /* TODO: Identify the start/end db index based on PKN_STATEMENT_TYPE_GET_GRID_EVENT_BY_WINDOW */

            /* Loop though for number of days */
            for (day_index = 0; day_index < total_days_to_query; day_index++)
            {
                if (0 < query_length)
                {
                    query_length += snprintf(
                        (char *)&f_temp_buffer[query_length],
                        (MAX_LOCAL_TEMP_BUFFER - query_length), " UNION ALL ");
                }
                query_length += snprintf(
                    (char *)&f_temp_buffer[query_length],
                    (MAX_LOCAL_TEMP_BUFFER - query_length),
                    PKN_QUERY_GET_EVENT_BY_ROWID,
                    DP_EVENT_TABLE_PREFIX_NAME,
                    day_index);
                query_length = strlen((char *)&f_temp_buffer[0]);
            }
            query_length += snprintf(
                        (char *)&f_temp_buffer[query_length],
                        (MAX_LOCAL_TEMP_BUFFER - query_length), " LIMIT 1");

            PKN_LOG_INFO1(("statement_type: %d query_length: %d query: [%s]",
                statement_type, query_length, f_temp_buffer));

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(
                                                db_handle,
                                                f_temp_buffer,
                                                -1,
                                                &f_pkn_statements[statement_type].sqlite_statement,
                                                (const char **)&sqlite_status_message)))
            {
                PKN_LOG_ERROR((
                    "sqlite3_prepare_v2(statement_type: %d, query_length: %d) failed with 0x%08X [%s] query: [%s]",
                        statement_type, query_length, sqlite_status,
                        sqlite_status_message, f_temp_buffer));

                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
            break;

        default:
            PKN_LOG_FATAL(("statement_type: %d invalid", statement_type));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
            break;
    }

    PKN_LOG_FN_EXIT(return_status);
    return (return_status);
}


static SYSTEM_STATUS isFilterAndSortSame(
                        PKN_STATEMENT_TYPE  statement_type,
                        void *              filter_and_sort_data,
                        bool *              is_filter_and_sort_same)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    LOCATOR *               current_locator;
    LOCATOR *               given_locator;
    unsigned long long      current_row_id;
    unsigned long long      *given_row_id;
    DBS_GET_SERVICE_INFO_FILTER *curr_serv_info_filter;
    DBS_GET_SERVICE_INFO_FILTER *given_serv_info_filter;

    PKN_DECLARE_FUNCTION("isFilterAndSortSame");
    PKN_LOG_FN_ENTRY();

    *is_filter_and_sort_same = FALSE;

    switch (statement_type)
    {
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR:
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR_CONNECTED:
            curr_serv_info_filter = &f_pkn_statements[statement_type].data.serv_info_filter;
            given_serv_info_filter = (DBS_GET_SERVICE_INFO_FILTER *)filter_and_sort_data;

            *is_filter_and_sort_same = ((
                 (curr_serv_info_filter->serv_ref.service_id == given_serv_info_filter->serv_ref.service_id) &&
                 (curr_serv_info_filter->serv_ref.transport_stream_id == given_serv_info_filter->serv_ref.transport_stream_id) &&
                 (curr_serv_info_filter->serv_ref.original_network_id == given_serv_info_filter->serv_ref.original_network_id) &&
                 (curr_serv_info_filter->lcn == given_serv_info_filter->lcn) &&
                 (curr_serv_info_filter->flags_which_set == given_serv_info_filter->flags_which_set) &&
                 (curr_serv_info_filter->flags_which_not_set == given_serv_info_filter->flags_which_not_set)) ? TRUE : FALSE);

            PKN_LOG_INFO3(("is_filter_and_sort_same: %d, type: %d, compared (%d.%d.%d.%d.%d.%d) and (%d.%d.%d.%d.%d.%d)",
                *is_filter_and_sort_same, f_pkn_statements[statement_type].type,
                curr_serv_info_filter->serv_ref.service_id,
                curr_serv_info_filter->serv_ref.transport_stream_id,
                curr_serv_info_filter->serv_ref.original_network_id,
                curr_serv_info_filter->lcn,
                curr_serv_info_filter->flags_which_set,
                curr_serv_info_filter->flags_which_not_set,
                given_serv_info_filter->serv_ref.service_id,
                given_serv_info_filter->serv_ref.transport_stream_id,
                given_serv_info_filter->serv_ref.original_network_id,
                given_serv_info_filter->lcn,
                given_serv_info_filter->flags_which_set,
                given_serv_info_filter->flags_which_not_set));

            return_status = DP_API_STATUS_OK;
            break;

        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_LCN:
        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_EQUIVALENCE_KEY:
            current_locator = &f_pkn_statements[statement_type].data.locator;
            given_locator = (LOCATOR *)filter_and_sort_data;

            *is_filter_and_sort_same = ((
                 (current_locator->loc_type == given_locator->loc_type) &&
                 (current_locator->loc.srv_ref.service_id == given_locator->loc.srv_ref.service_id) &&
                 (current_locator->loc.srv_ref.transport_stream_id == given_locator->loc.srv_ref.transport_stream_id) &&
                 (current_locator->loc.srv_ref.original_network_id == given_locator->loc.srv_ref.original_network_id) ) ? TRUE : FALSE);

            PKN_LOG_INFO3(("is_filter_and_sort_same: %d, type: %d, compared (%d.%d.%d.%d) and (%d.%d.%d.%d)",
                *is_filter_and_sort_same, f_pkn_statements[statement_type].type,
                current_locator->loc_type,
                current_locator->loc.srv_ref.service_id,
                current_locator->loc.srv_ref.transport_stream_id,
                current_locator->loc.srv_ref.original_network_id,
                given_locator->loc_type,
                given_locator->loc.srv_ref.service_id,
                given_locator->loc.srv_ref.transport_stream_id,
                given_locator->loc.srv_ref.original_network_id));

            return_status = DP_API_STATUS_OK;
            break;

        case PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR:
            current_locator = &f_pkn_statements[statement_type].data.locator;
            given_locator = (LOCATOR *)filter_and_sort_data;

            *is_filter_and_sort_same = ((
                 (current_locator->loc_type == given_locator->loc_type) &&
                 (current_locator->loc.evt_ref.event_id == given_locator->loc.evt_ref.event_id) &&
                 (current_locator->loc.evt_ref.service_id == given_locator->loc.evt_ref.service_id) &&
                 (current_locator->loc.evt_ref.transport_stream_id == given_locator->loc.evt_ref.transport_stream_id) &&
                 (current_locator->loc.evt_ref.original_network_id == given_locator->loc.evt_ref.original_network_id) ) ? TRUE : FALSE);

            PKN_LOG_INFO3(("is_filter_and_sort_same: %d, type: %d, compared (%d.%d.%d.%d.%d) and (%d.%d.%d.%d.%d)",
                *is_filter_and_sort_same, f_pkn_statements[statement_type].type,
                current_locator->loc_type,
                current_locator->loc.evt_ref.event_id,
                current_locator->loc.evt_ref.service_id,
                current_locator->loc.evt_ref.transport_stream_id,
                current_locator->loc.evt_ref.original_network_id,
                given_locator->loc_type,
                given_locator->loc.evt_ref.event_id,
                given_locator->loc.evt_ref.service_id,
                given_locator->loc.evt_ref.transport_stream_id,
                given_locator->loc.evt_ref.original_network_id));

            return_status = DP_API_STATUS_OK;
            break;

        case PKN_STATEMENT_TYPE_GET_CURRENT_EVENT:
        case PKN_STATEMENT_TYPE_GET_NEXT_EVENT:
        case PKN_STATEMENT_TYPE_GET_GRID_NEXT_EVENT:
        case PKN_STATEMENT_TYPE_GET_CRID_EVENTS:
        case PKN_STATEMENT_TYPE_GET_PUSH_EVENTS:
            *is_filter_and_sort_same = FALSE;

            PKN_LOG_INFO3(("is_filter_and_sort_same: %d, type: %d",
                *is_filter_and_sort_same, f_pkn_statements[statement_type].type));

            return_status = DP_API_STATUS_OK;
            break;

        case PKN_STATEMENT_TYPE_GET_EVENT_BY_ROWID:
            current_row_id = f_pkn_statements[statement_type].data.row_id;
            given_row_id = (unsigned long long *)filter_and_sort_data;

            *is_filter_and_sort_same = (current_row_id == *given_row_id) ? TRUE : FALSE;

            PKN_LOG_INFO3(("is_filter_and_sort_same: %d, type: %d",
                *is_filter_and_sort_same, f_pkn_statements[statement_type].type));

            return_status = DP_API_STATUS_OK;
            break;

        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_ASC:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_DESC:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO :
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO_AND_DAY_ONE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE   :
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE_AND_DAY_TWO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO_AND_DAY_THREE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE_AND_FOUR:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR_AND_FIVE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE_AND_SIX:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX_AND_SEVEN:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SEVEN:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_BY_WINDOW:
        case PKN_STATEMENT_TYPE_GET_NUM_GRID_EVENT_BY_WINDOW:

            *is_filter_and_sort_same = FALSE;

            PKN_LOG_INFO3(("is_filter_and_sort_same: %d, type: %d",
                *is_filter_and_sort_same, f_pkn_statements[statement_type].type));

            return_status = DP_API_STATUS_OK;
            break;

        default:
            PKN_LOG_FATAL(("statement_type: %d invalid", statement_type));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
            break;
    }

    PKN_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS executePrepareStatement(
                        PKN_STATEMENT_TYPE  statement_type,
                        void *              filter_and_sort_data,
                        sqlite3 *           db_handle)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    int32_t                 sqlite_status = SQLITE_ERROR;
    LOCATOR *               locator;
    PKN_PF_EVENT_FILTER     *pf_event_filter = NULL;
    PKN_GRID_EVENT_FILTER   *grid_event_filter = NULL;
#ifdef PPVR_SERIES_SUPPORTED
    PKN_CRID_EVENTS_FILTER  *pkn_crid_events_filter = NULL;
    uint16_t                loop_index = 0U;
#endif /* PPVR_SERIES_SUPPORTED */
    unsigned long long      *given_row_id;
    ULONG                   eit_start_day;
    unsigned long long      service_triplet = 0LLU;
    unsigned long long      min_row_id = 0;
    unsigned long long      max_row_id = 0;
    unsigned long long      param_a = 0;
    unsigned long long      param_b = 0;
    unsigned long long      param_c = 0;
    USHORT                  bind_index = 1;
    DBS_GET_SERVICE_INFO_FILTER *given_serv_info_filter;

    PKN_DECLARE_FUNCTION("executePrepareStatement");
    PKN_LOG_FN_ENTRY();

    PKN_LOG_PARAMS(("statement_type: %d", statement_type));

    switch (statement_type)
    {
        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_LCN:
        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_EQUIVALENCE_KEY:
            /* Reset current filter and sort data first */
            memset(&(f_pkn_statements[statement_type].data.locator), 0x00, sizeof(LOCATOR));

            locator = (LOCATOR *)filter_and_sort_data;
            service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                        locator->loc.srv_ref.original_network_id,
                                        locator->loc.srv_ref.transport_stream_id,
                                        locator->loc.srv_ref.service_id);
            /*
             * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
             * in previous query
             */
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_reset(statement_type: %d) returns 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_clear_bindings(statement_type: %d) failed with 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }

            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                        f_pkn_statements[statement_type].sqlite_statement,
                                                        1,
                                                        service_triplet)))
            {
                PKN_LOG_WARN(("sqlite3_bind_int64(statement_type: %d, service_triplet: %llu) failed with 0x%08X",
                        statement_type, service_triplet, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                sqlite_status = sqlite3_step(f_pkn_statements[statement_type].sqlite_statement);
                if ( (SQLITE_OK != sqlite_status) &&
                     (SQLITE_ROW != sqlite_status) &&
                     (SQLITE_DONE != sqlite_status) )
                {
                    PKN_LOG_ERROR(("sqlite3_step(statement_type: %d) failed with 0x%08X",
                        statement_type, sqlite_status));

                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    PKN_LOG_INFO1(("sqlite3_step(statement_type: %d) returned 0x%08X",
                        statement_type, sqlite_status));

                    f_pkn_statements[statement_type].sqlite_status = sqlite_status;
                    f_pkn_statements[statement_type].data.locator = *locator;
                    return_status = DP_API_STATUS_OK;
                }
            }
            break;

        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR:
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR_CONNECTED:
            /* Reset current filter and sort data first */
            memset(&(f_pkn_statements[statement_type].data.serv_info_filter), 0x00, sizeof(DBS_GET_SERVICE_INFO_FILTER));

            given_serv_info_filter = (DBS_GET_SERVICE_INFO_FILTER *)filter_and_sort_data;
            service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                        given_serv_info_filter->serv_ref.original_network_id,
                                        given_serv_info_filter->serv_ref.transport_stream_id,
                                        given_serv_info_filter->serv_ref.service_id);

            PKN_LOG_INFO1(("service_triplet[%llu] fetch_type_mask[%X] lcn[%d] flags[%X %X]",
                service_triplet, given_serv_info_filter->fetch_type_mask,
                given_serv_info_filter->lcn, given_serv_info_filter->flags_which_set,
                given_serv_info_filter->flags_which_not_set));
            /*
             * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
             * in previous query
             */
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_reset(statement_type: %d) returns 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_clear_bindings(statement_type: %d) failed with 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }

            if (((given_serv_info_filter->fetch_type_mask & SERVICE_FETCH_MASK_TRIPLET) > 0) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                        f_pkn_statements[statement_type].sqlite_statement,
                                                        SERVICE_SELECT_BIND_INDEX_TRIPLET,
                                                        service_triplet))))
            {
                PKN_LOG_WARN(("sqlite3_bind_int64(statement_type: %d, service_triplet: %llu) failed with 0x%08X",
                        statement_type, service_triplet, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (((given_serv_info_filter->fetch_type_mask & SERVICE_FETCH_MASK_LCN) > 0) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_pkn_statements[statement_type].sqlite_statement,
                                                        SERVICE_SELECT_BIND_INDEX_LCN,
                                                        given_serv_info_filter->lcn))))
            {
                PKN_LOG_WARN(("sqlite3_bind_int64(statement_type: %d, lcn: %llu) failed with 0x%08X",
                        statement_type, given_serv_info_filter->lcn, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (((given_serv_info_filter->fetch_type_mask & SERVICE_FETCH_MASK_FLAGS_WHICH_SET) > 0) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_pkn_statements[statement_type].sqlite_statement,
                                                        SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_SET,
                                                        given_serv_info_filter->flags_which_set))))
            {
                PKN_LOG_WARN(("sqlite3_bind_int64(statement_type: %d, flags_which_set: %lu) failed with 0x%08X",
                        statement_type, given_serv_info_filter->flags_which_set, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (((given_serv_info_filter->fetch_type_mask & SERVICE_FETCH_MASK_FLAGS_WHICH_NOT_SET) > 0) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_pkn_statements[statement_type].sqlite_statement,
                                                        SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_NOT_SET,
                                                        given_serv_info_filter->flags_which_not_set))))
            {
                PKN_LOG_WARN(("sqlite3_bind_int64(statement_type: %d, flags_which_not_set: %lu) failed with 0x%08X",
                        statement_type, given_serv_info_filter->flags_which_not_set, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                sqlite_status = sqlite3_step(f_pkn_statements[statement_type].sqlite_statement);
                if ( (SQLITE_OK != sqlite_status) &&
                     (SQLITE_ROW != sqlite_status) &&
                     (SQLITE_DONE != sqlite_status) )
                {
                    PKN_LOG_WARN(("sqlite3_step(statement_type: %d) failed with 0x%08X",
                        statement_type, sqlite_status));

                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    PKN_LOG_INFO1(("sqlite3_step(statement_type: %d) returned 0x%08X",
                        statement_type, sqlite_status));

                    f_pkn_statements[statement_type].sqlite_status = sqlite_status;
                    f_pkn_statements[statement_type].data.serv_info_filter = *given_serv_info_filter;
                    return_status = DP_API_STATUS_OK;
                }
            }
            break;

        case PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR:
            /* Reset current filter and sort data first */
            memset(&(f_pkn_statements[statement_type].data.locator), 0x00, sizeof(LOCATOR));

            locator = (LOCATOR *)filter_and_sort_data;
            service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                        locator->loc.evt_ref.original_network_id,
                                        locator->loc.evt_ref.transport_stream_id,
                                        locator->loc.evt_ref.service_id);

            /* All events of the given service */
            min_row_id = service_triplet << 16;
            max_row_id = min_row_id | 0xFFFF;

            /*
             * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
             * in previous query
             */
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_reset(statement_type: %d) returns 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_clear_bindings(statement_type: %d) failed with 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }

            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                        f_pkn_statements[statement_type].sqlite_statement,
                                                        1,
                                    min_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, min_row_id: %llu) failed with 0x%08X",
                        statement_type, min_row_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                        f_pkn_statements[statement_type].sqlite_statement,
                                        2,
                                        max_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, max_row_id: %llu failed with 0x%08X",
                        statement_type, max_row_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_pkn_statements[statement_type].sqlite_statement,
                                            3,
                                            (int)locator->loc.evt_ref.event_id)))
            {
                PKN_LOG_ERROR(("sqlite3_bind_int(statement_type: %d, event_id: %d) failed with 0x%08X",
                    statement_type, locator->loc.evt_ref.event_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                sqlite_status = sqlite3_step(f_pkn_statements[statement_type].sqlite_statement);
                if ( (SQLITE_OK != sqlite_status) &&
                     (SQLITE_ROW != sqlite_status) &&
                     (SQLITE_DONE != sqlite_status) )
                {
                    PKN_LOG_ERROR(("sqlite3_step(statement_type: %d) failed with 0x%08X",
                        statement_type, sqlite_status));

                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    PKN_LOG_INFO1(("sqlite3_step(statement_type: %d) returned 0x%08X",
                        statement_type, sqlite_status));

                    f_pkn_statements[statement_type].sqlite_status = sqlite_status;
                    f_pkn_statements[statement_type].data.locator = *locator;
                    return_status = DP_API_STATUS_OK;
                }
            }
            break;

        case PKN_STATEMENT_TYPE_GET_CURRENT_EVENT:
        case PKN_STATEMENT_TYPE_GET_NEXT_EVENT:
#ifdef PPVR_SERIES_SUPPORTED
        case PKN_STATEMENT_TYPE_GET_GRID_NEXT_EVENT:
#endif
            /* Reset current filter and sort data first */
            memset(&(f_pkn_statements[statement_type].data.pf_event_filter), 0x00, sizeof(PKN_PF_EVENT_FILTER));

            pf_event_filter = (PKN_PF_EVENT_FILTER *)filter_and_sort_data;
            service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    pf_event_filter->serv_ref.original_network_id,
                                    pf_event_filter->serv_ref.transport_stream_id,
                                    pf_event_filter->serv_ref.service_id);
            DBE_GetEITStartDay(&eit_start_day);
            min_row_id = (service_triplet << 16) |
                            DBE_GET_EVENT_TIME_OFFSET(pf_event_filter->current_ansi_time, eit_start_day);
            max_row_id = (service_triplet << 16) | 0xFFFF;

            /*
             * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
             * in previous query
             */
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_reset(statement_type: %d) returns 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_ERROR(("sqlite3_clear_bindings(statement_type: %d) failed with 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }

            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    1,
                                                        min_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, min_row_id: %llu failed with 0x%08X",
                        statement_type, min_row_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                        2,
                                                        max_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, min_row_id: %llu failed with 0x%08X",
                        statement_type, max_row_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                        3,
                                                        (int)pf_event_filter->number_of_events)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int(statement_type: %d, number_of_events: %d failed with 0x%08X",
                    statement_type, pf_event_filter->number_of_events, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                sqlite_status = sqlite3_step(f_pkn_statements[statement_type].sqlite_statement);
                if ( (SQLITE_OK != sqlite_status) &&
                     (SQLITE_ROW != sqlite_status) &&
                     (SQLITE_DONE != sqlite_status) )
                {
                    PKN_LOG_ERROR(("sqlite3_step(statement_type: %d) failed with 0x%08X",
                        statement_type, sqlite_status));

                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    PKN_LOG_INFO1(("sqlite3_step(statement_type: %d) returned 0x%08X",
                        statement_type, sqlite_status));

                    f_pkn_statements[statement_type].sqlite_status = sqlite_status;
                    f_pkn_statements[statement_type].data.pf_event_filter = *pf_event_filter;
                    return_status = DP_API_STATUS_OK;
                }
            }
            break;

#ifdef PPVR_SERIES_SUPPORTED
        case PKN_STATEMENT_TYPE_GET_CRID_EVENTS:
            bind_index = 1;
            /* Reset current filter and sort data first */
            memset(&(f_pkn_statements[statement_type].data.pkn_crid_events_filter), 0x00, sizeof(PKN_PF_EVENT_FILTER));

            pkn_crid_events_filter = (PKN_CRID_EVENTS_FILTER *)filter_and_sort_data;
            PKN_LOG_INFO2(("pkn_query.c: executePrepareStatement: PKN_STATEMENT_TYPE_GET_CRID_EVENTS, "
                "no_of_group_ids[%u], number_of_events[%d], offset[%d], start_ansi_time[%u], end_ansi_time[%u] \n",
                pkn_crid_events_filter->no_of_group_ids,
                pkn_crid_events_filter->number_of_events,
                pkn_crid_events_filter->offset,
                pkn_crid_events_filter->start_ansi_time,
                pkn_crid_events_filter->end_ansi_time));
            DBE_GetEITStartDay(&eit_start_day);
            min_row_id = DBE_GET_EVENT_TIME_OFFSET(pkn_crid_events_filter->start_ansi_time, eit_start_day);
            max_row_id = DBE_GET_EVENT_TIME_OFFSET(pkn_crid_events_filter->end_ansi_time, eit_start_day);

            /*
             * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
             * in previous query
             */
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_reset(statement_type: %d) returns 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_ERROR(("sqlite3_clear_bindings(statement_type: %d) failed with 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }

            for (loop_index = 0;
                 ((loop_index < PKN_QUERY_MAX_GROUP_IDS_TOGET_CRID_EVENTS) && (loop_index < pkn_crid_events_filter->no_of_group_ids));
                 loop_index++)
            {
                if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_pkn_statements[statement_type].sqlite_statement,
                                                        bind_index++,
                                                        pkn_crid_events_filter->group_ids[loop_index])))
                {
                    PKN_LOG_FATAL(("sqlite3_bind_int(statement_type: %d, group_id: %u failed with 0x%08X \n",
                            statement_type, pkn_crid_events_filter->group_ids[loop_index], sqlite_status));

                    return_status = DP_API_STATUS_NOT_OK;
                    break;
                }
            }

            /* Incremented to 6th LABEL binding */
            bind_index = (PKN_QUERY_MAX_GROUP_IDS_TOGET_CRID_EVENTS + 1);

            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    bind_index++,
                                                    min_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, min_row_id: %llu failed with 0x%08X",
                        statement_type, min_row_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    bind_index++,
                                                    max_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, min_row_id: %llu failed with 0x%08X",
                        statement_type, max_row_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    bind_index++,
                                                    (int)pkn_crid_events_filter->offset)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int(statement_type: %d, offset: %d failed with 0x%08X",
                    statement_type, pkn_crid_events_filter->offset, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    bind_index++,
                                                    (int)pkn_crid_events_filter->number_of_events)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int(statement_type: %d, number_of_events: %d failed with 0x%08X",
                    statement_type, pkn_crid_events_filter->number_of_events, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                sqlite_status = sqlite3_step(f_pkn_statements[statement_type].sqlite_statement);
                if ( (SQLITE_OK != sqlite_status) &&
                     (SQLITE_ROW != sqlite_status) &&
                     (SQLITE_DONE != sqlite_status) )
                {
                    PKN_LOG_ERROR(("sqlite3_step(statement_type: %d) failed with 0x%08X",
                        statement_type, sqlite_status));

                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    PKN_LOG_INFO1(("sqlite3_step(statement_type: %d) returned 0x%08X",
                        statement_type, sqlite_status));

                    f_pkn_statements[statement_type].sqlite_status = sqlite_status;
                    f_pkn_statements[statement_type].data.pkn_crid_events_filter = *pkn_crid_events_filter;
                    return_status = DP_API_STATUS_OK;
                }
            }

            bind_index = 1;
            break;

        case PKN_STATEMENT_TYPE_GET_PUSH_EVENTS:
            bind_index = 1;
            /* Reset current filter and sort data first */
            memset(&(f_pkn_statements[statement_type].data.pkn_crid_events_filter), 0x00, sizeof(PKN_PF_EVENT_FILTER));

            pkn_crid_events_filter = (PKN_CRID_EVENTS_FILTER *)filter_and_sort_data;
            PKN_LOG_INFO2(("pkn_query.c: executePrepareStatement: PKN_STATEMENT_TYPE_GET_PUSH_EVENTS, "
                " number_of_events[%d], offset[%d], start_ansi_time[%u], end_ansi_time[%u] \n",
                pkn_crid_events_filter->number_of_events,
                pkn_crid_events_filter->offset,
                pkn_crid_events_filter->start_ansi_time,
                pkn_crid_events_filter->end_ansi_time));
            DBE_GetEITStartDay(&eit_start_day);
            min_row_id = DBE_GET_EVENT_TIME_OFFSET(pkn_crid_events_filter->start_ansi_time, eit_start_day);
            max_row_id = DBE_GET_EVENT_TIME_OFFSET(pkn_crid_events_filter->end_ansi_time, eit_start_day);

            /*
             * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
             * in previous query
             */
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_reset(statement_type: %d) returns 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_ERROR(("sqlite3_clear_bindings(statement_type: %d) failed with 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }

            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    bind_index++,
                                                    (int)EMDE_GROUP_PUSH)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int(statement_type: %d, offset: %d failed with 0x%08X",
                    statement_type, pkn_crid_events_filter->offset, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    bind_index++,
                                                    min_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, min_row_id: %llu failed with 0x%08X",
                        statement_type, min_row_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    bind_index++,
                                                    max_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, min_row_id: %llu failed with 0x%08X",
                        statement_type, max_row_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    bind_index++,
                                                    (int)pkn_crid_events_filter->offset)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int(statement_type: %d, offset: %d failed with 0x%08X",
                    statement_type, pkn_crid_events_filter->offset, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    bind_index++,
                                                    (int)pkn_crid_events_filter->number_of_events)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int(statement_type: %d, number_of_events: %d failed with 0x%08X",
                    statement_type, pkn_crid_events_filter->number_of_events, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                sqlite_status = sqlite3_step(f_pkn_statements[statement_type].sqlite_statement);
                if ( (SQLITE_OK != sqlite_status) &&
                     (SQLITE_ROW != sqlite_status) &&
                     (SQLITE_DONE != sqlite_status) )
                {
                    PKN_LOG_ERROR(("sqlite3_step(statement_type: %d) failed with 0x%08X",
                        statement_type, sqlite_status));

                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    PKN_LOG_INFO1(("sqlite3_step(statement_type: %d) returned 0x%08X",
                        statement_type, sqlite_status));

                    f_pkn_statements[statement_type].sqlite_status = sqlite_status;
                    f_pkn_statements[statement_type].data.pkn_crid_events_filter = *pkn_crid_events_filter;
                    return_status = DP_API_STATUS_OK;
                }
            }

            bind_index = 1;
            break;

#endif

        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_ASC:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_DESC:
            /* Reset current filter and sort data first */
            memset(&(f_pkn_statements[statement_type].data.grid_event_filter), 0x00, sizeof(PKN_GRID_EVENT_FILTER));

            grid_event_filter = (PKN_GRID_EVENT_FILTER *)filter_and_sort_data;
            service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    grid_event_filter->serv_ref.original_network_id,
                                    grid_event_filter->serv_ref.transport_stream_id,
                                    grid_event_filter->serv_ref.service_id);

            DBE_GetEITStartDay(&eit_start_day);
            min_row_id = (service_triplet << 16) |
                                DBE_GET_EVENT_TIME_OFFSET(grid_event_filter->start_ansi_time, eit_start_day);
            max_row_id = (service_triplet << 16) |
                                DBE_GET_EVENT_TIME_OFFSET(grid_event_filter->end_ansi_time, eit_start_day);
            //max_row_id = (service_triplet << 16) | 0xFFFF;

            PKN_LOG_INFO1(("service_triplet: [%d.%d.%d], min_row_id: %llu, max_row_id: %llu, "
                "start_ansi_time: %d, end_ansi_time: %d, number_of_events: %d",
                grid_event_filter->serv_ref.original_network_id, grid_event_filter->serv_ref.transport_stream_id,
                grid_event_filter->serv_ref.service_id, min_row_id, max_row_id,
                grid_event_filter->start_ansi_time, grid_event_filter->end_ansi_time,
                grid_event_filter->number_of_events));

            /*
             * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
             * in previous query
             */
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_reset(statement_type: %d) returns 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_ERROR(("sqlite3_clear_bindings(statement_type: %d) failed with 0x%08X",
                    statement_type, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }

            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                    f_pkn_statements[statement_type].sqlite_statement,
                                                    1,
                                                        min_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, min_row_id: %llu failed with 0x%08X",
                        statement_type, min_row_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                        f_pkn_statements[statement_type].sqlite_statement,
                                        2,
                                                        max_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, min_row_id: %llu failed with 0x%08X",
                        statement_type, min_row_id, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                        f_pkn_statements[statement_type].sqlite_statement,
                                                        3,
                                                        (int)grid_event_filter->number_of_events)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int(statement_type: %d, number_of_events: %d failed with 0x%08X",
                    statement_type, grid_event_filter->number_of_events, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                sqlite_status = sqlite3_step(f_pkn_statements[statement_type].sqlite_statement);
                if ( (SQLITE_OK != sqlite_status) &&
                     (SQLITE_ROW != sqlite_status) &&
                     (SQLITE_DONE != sqlite_status) )
                {
                        PKN_LOG_ERROR(("sqlite3_step(statement_type: %d) failed with 0x%08X",
                            statement_type, sqlite_status));

                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                        PKN_LOG_INFO1(("sqlite3_step(statement_type: %d) returned 0x%08X",
                            statement_type, sqlite_status));

                        f_pkn_statements[statement_type].sqlite_status = sqlite_status;
                        f_pkn_statements[statement_type].data.grid_event_filter = *grid_event_filter;
                        return_status = DP_API_STATUS_OK;
                }
            }
            break;

        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SEVEN:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO_AND_DAY_ONE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE_AND_DAY_TWO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO_AND_DAY_THREE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE_AND_FOUR:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR_AND_FIVE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE_AND_SIX:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX_AND_SEVEN:
            /* Reset current filter and sort data first */
            memset(&(f_pkn_statements[statement_type].data.grid_event_filter), 0x00, sizeof(PKN_GRID_EVENT_FILTER));

            grid_event_filter = (PKN_GRID_EVENT_FILTER *)filter_and_sort_data;

            service_triplet= DP_GET_SERVICE_TRIPLET(
                    grid_event_filter->serv_ref.original_network_id,
                    grid_event_filter->serv_ref.transport_stream_id,
                    grid_event_filter->serv_ref.service_id);

            PKN_LOG_INFO1(("start_ansi_time: %d, end_ansi_time: %d, number_of_events: %d, serv_ref: (%d.%d.%d => %lld)",
                    grid_event_filter->start_ansi_time, grid_event_filter->end_ansi_time,
                    grid_event_filter->number_of_events, grid_event_filter->serv_ref.service_id,
                    grid_event_filter->serv_ref.transport_stream_id, grid_event_filter->serv_ref.original_network_id,
                    service_triplet));

            DBE_GetEITStartDay(&eit_start_day);
            param_b = (service_triplet << 16);
            param_c = param_b | DBE_GET_EVENT_TIME_OFFSET(grid_event_filter->start_ansi_time, eit_start_day);
            param_a = param_b | DBE_GET_EVENT_TIME_OFFSET(grid_event_filter->end_ansi_time, eit_start_day);

            /*
             * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
             * in previous query
             */
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_reset(statement_type: %d) returns 0x%08X", statement_type, sqlite_status));
                return_status = DP_API_STATUS_NOT_OK;
            }
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_ERROR(("sqlite3_clear_bindings(statement_type: %d) failed with 0x%08X", statement_type, sqlite_status));
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                                f_pkn_statements[statement_type].sqlite_statement,
                                                                1,
                                                                param_a)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, param_a %llu) " \
                        "failed with 0x%08X",
                        statement_type,
                        param_a ,
                        sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                                f_pkn_statements[statement_type].sqlite_statement,
                                                                2,
                                                                param_b)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, param_b %llu) " \
                        "failed with 0x%08X",
                        statement_type,
                        param_b,
                        sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                                f_pkn_statements[statement_type].sqlite_statement,
                                                                3,
                                                                param_c)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d,param_c %llu) " \
                        "failed with 0x%08X",
                        statement_type,
                        param_c ,
                        sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                            f_pkn_statements[statement_type].sqlite_statement,
                                                            4,
                                                            (int)grid_event_filter->number_of_events)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int(statement_type: %d, number_of_events: %d failed with 0x%08X",
                    statement_type, grid_event_filter->number_of_events, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                sqlite_status = sqlite3_step(f_pkn_statements[statement_type].sqlite_statement);
                if ( (SQLITE_OK != sqlite_status) &&
                     (SQLITE_ROW != sqlite_status) &&
                     (SQLITE_DONE != sqlite_status) )
                {
                    PKN_LOG_ERROR(("sqlite3_step(statement_type: %d) failed with 0x%08X", statement_type, sqlite_status));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    PKN_LOG_INFO1(("sqlite3_step(statement_type: %d) returned 0x%08X", statement_type, sqlite_status));
                    f_pkn_statements[statement_type].sqlite_status = sqlite_status;
                    f_pkn_statements[statement_type].data.grid_event_filter = *grid_event_filter;
                    return_status = DP_API_STATUS_OK;
                }
            }
            break;

        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_BY_WINDOW:
        case PKN_STATEMENT_TYPE_GET_NUM_GRID_EVENT_BY_WINDOW:
            /* Reset current filter and sort data first */
            memset(&(f_pkn_statements[statement_type].data.grid_event_filter), 0x00, sizeof(PKN_GRID_EVENT_FILTER));

            grid_event_filter = (PKN_GRID_EVENT_FILTER *)filter_and_sort_data;

            service_triplet = DP_GET_SERVICE_TRIPLET(
                    grid_event_filter->serv_ref.original_network_id,
                    grid_event_filter->serv_ref.transport_stream_id,
                    grid_event_filter->serv_ref.service_id);

            DBE_GetEITStartDay(&eit_start_day);

            if (TRUE == grid_event_filter->fetch_current_event)
            {
                /* Bind only start_time on param_a */
                param_a = (service_triplet << 16) | DBE_GET_EVENT_TIME_OFFSET(
                                grid_event_filter->start_ansi_time, eit_start_day);
            }
            else if (grid_event_filter->include_current_event)
            {
                /* Bind end_time on param_a and start_time on param_b */
                param_a = (service_triplet << 16) | DBE_GET_EVENT_TIME_OFFSET(
                                grid_event_filter->end_ansi_time, eit_start_day);
                param_b = (service_triplet << 16) | DBE_GET_EVENT_TIME_OFFSET(
                                grid_event_filter->start_ansi_time, eit_start_day);
            }
            else
            {
                /* Bind start_time on param_a and end_time on param_b */
                param_a = (service_triplet << 16) | DBE_GET_EVENT_TIME_OFFSET(
                                grid_event_filter->start_ansi_time, eit_start_day);
                param_b = (service_triplet << 16) | DBE_GET_EVENT_TIME_OFFSET(
                                grid_event_filter->end_ansi_time, eit_start_day);
            }

            PKN_LOG_INFO1(("start_ansi_time: %d, end_ansi_time: %d, offset: %d, number_of_events: %d, "
                "serv_ref: (%d.%d.%d => %lld) param_a:%llu param_b:%llu",
                    grid_event_filter->start_ansi_time, grid_event_filter->end_ansi_time,
                    grid_event_filter->start_index, grid_event_filter->number_of_events,
                    grid_event_filter->serv_ref.service_id,
                    grid_event_filter->serv_ref.transport_stream_id,
                    grid_event_filter->serv_ref.original_network_id,
                    service_triplet, param_a, param_b));

            /*
             * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
             * in previous query
             */
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_reset(statement_type: %d) returns 0x%08X", statement_type, sqlite_status));
                return_status = DP_API_STATUS_NOT_OK;
            }
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_ERROR(("sqlite3_clear_bindings(statement_type: %d) failed with 0x%08X", statement_type, sqlite_status));
                return_status = DP_API_STATUS_NOT_OK;
            }
            /* Bind param a, only if fetch_all_events is FALSE */
            else if ((FALSE == grid_event_filter->fetch_all_events) &&
                    (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                            f_pkn_statements[statement_type].sqlite_statement,
                                                            bind_index++,
                                                            param_a))))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, param_a %llu) " \
                        "failed with 0x%08X",
                        statement_type,
                        param_a ,
                        sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            /* Bind param b, if fetch_all_events is FALSE and
             * fetch_current_event FALSE */
            else if ((FALSE == grid_event_filter->fetch_all_events) &&
                    (FALSE == grid_event_filter->fetch_current_event) &&
                    (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                            f_pkn_statements[statement_type].sqlite_statement,
                                                            bind_index ++,
                                                            param_b))))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, param_b %llu) " \
                        "failed with 0x%08X",
                        statement_type,
                        param_b,
                        sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                                f_pkn_statements[statement_type].sqlite_statement,
                                                                bind_index++,
                                                                grid_event_filter->start_index)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d,offset %u) " \
                        "failed with 0x%08X",
                        statement_type,
                        grid_event_filter->start_index,
                        sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                                                f_pkn_statements[statement_type].sqlite_statement,
                                                                bind_index++,
                                                                grid_event_filter->number_of_events)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d,num_events %u) " \
                        "failed with 0x%08X",
                        statement_type,
                        grid_event_filter->number_of_events,
                        sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                sqlite_status = sqlite3_step(f_pkn_statements[statement_type].sqlite_statement);
                if ( (SQLITE_OK != sqlite_status) &&
                     (SQLITE_ROW != sqlite_status) &&
                     (SQLITE_DONE != sqlite_status) )
                {
                    PKN_LOG_ERROR(("sqlite3_step(statement_type: %d) failed with 0x%08X", statement_type, sqlite_status));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    PKN_LOG_INFO1(("sqlite3_step(statement_type: %d) returned 0x%08X", statement_type, sqlite_status));
                    f_pkn_statements[statement_type].sqlite_status = sqlite_status;
                    f_pkn_statements[statement_type].data.grid_event_filter = *grid_event_filter;
                    return_status = DP_API_STATUS_OK;
                }
            }
            break;

        case PKN_STATEMENT_TYPE_GET_EVENT_BY_ROWID:
            given_row_id = (unsigned long long *)filter_and_sort_data;

            PKN_LOG_INFO1(("row_id: %llu", *given_row_id));

            /*
             * Try to reset the statement, but any ignore the error that occurs as it might fail due to NO data
             * in previous query
             */
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_WARN(("sqlite3_reset(statement_type: %d) returns 0x%08X", statement_type, sqlite_status));
                return_status = DP_API_STATUS_NOT_OK;
            }
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(f_pkn_statements[statement_type].sqlite_statement)))
            {
                PKN_LOG_ERROR(("sqlite3_clear_bindings(statement_type: %d) failed with 0x%08X", statement_type, sqlite_status));
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                                f_pkn_statements[statement_type].sqlite_statement,
                                                                1,
                                                                *given_row_id)))
            {
                PKN_LOG_FATAL(("sqlite3_bind_int64(statement_type: %d, row_id %llu) " \
                        "failed with 0x%08X", statement_type, *given_row_id,
                        sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                sqlite_status = sqlite3_step(f_pkn_statements[statement_type].sqlite_statement);
                if ( (SQLITE_OK != sqlite_status) &&
                     (SQLITE_ROW != sqlite_status) &&
                     (SQLITE_DONE != sqlite_status) )
                {
                    PKN_LOG_ERROR(("sqlite3_step(statement_type: %d) failed with 0x%08X", statement_type, sqlite_status));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    PKN_LOG_INFO1(("sqlite3_step(statement_type: %d) returned 0x%08X", statement_type, sqlite_status));
                    f_pkn_statements[statement_type].sqlite_status = sqlite_status;
                    f_pkn_statements[statement_type].data.row_id = *given_row_id;
                    return_status = DP_API_STATUS_OK;
                }
            }
            break;

        default:
            PKN_LOG_FATAL(("statement_type: %d invalid", statement_type));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
            break;
    }

    PKN_LOG_FN_EXIT(return_status);
    return (return_status);
}

void getDBDayForGrid(ULONG start_time_in_utc, ULONG end_time_in_utc, int *start_db_day, int * end_db_day)
{
    NDS_TIME nds_time;
    unsigned long curr_day_start_utc=0;
    LONG diff=0;

    GetUtcNdsCurrentTime(&nds_time);
    curr_day_start_utc= (nds_time.mjd-40587)*86400;

    diff = start_time_in_utc - curr_day_start_utc;

    if( diff < 0 )
    {
        *start_db_day=0;
    }
    else
    {
        *start_db_day= ((diff)/86400);
    }

    *end_db_day= ((end_time_in_utc-curr_day_start_utc)/86400);
}

PKN_STATEMENT_TYPE PKN_GetStatementType(int start_db_day, int end_db_day)
{
    PKN_STATEMENT_TYPE  pst = 0;
    uint32_t            total_days_to_query = 0U;;

    if (start_db_day == end_db_day)
    {
        pst = PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO + start_db_day;
    }
    else
    {
        total_days_to_query = DBE_GetNumberOfDaysOfEI();

        pst = PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO_AND_DAY_ONE + start_db_day;

        /* if project supporting upto 7 days EIT, then data provider create data base from 0 -6.
         * Whenever, user navigate guide on 6 days END, this api will get start_db_day = 6
         * and end_db_day = 7 and data provider will return EIT info to be queried on SIX_AND_SEVEN th tables.
         * but data provider did not create SEVEN since it is supporting EIT for 7 days( 0 to 6). so
         * sqlite3_prepare_v2 will fail and also user can see the 7th day EIT like 10P.M to 12.00 PM.
         * So, just to avoid this edge case SI loss, we are changing PKN statement to SIX instead of SIX_AND_SEVEN.
         * and also it will change PKN stmt automatically based on number of EIT supported in a project for this edge cases
         */
        if( (pst - total_days_to_query) == 0U )
        {
            pst = total_days_to_query + PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SEVEN_AND_EIGHT;
        }
    }
    return pst;
}

/*
 * Prepare will happen only if service triplet changes from ALL (0LLU)
 * to valid or valid to ALL (OLLU)
 */
static bool isPrepreRequiredForServiceRef(SERVICE_REF *given_serv_ref,
                SERVICE_REF *current_serv_ref)
{
    unsigned long long  given_service_triplet = 0;
    unsigned long long  current_service_triplet = 0;
    bool is_service_ref_changed = FALSE;

    given_service_triplet = DP_GET_SERVICE_TRIPLET(
                    given_serv_ref->original_network_id,
                    given_serv_ref->transport_stream_id,
                    given_serv_ref->service_id);

    current_service_triplet = DP_GET_SERVICE_TRIPLET(
                    current_serv_ref->original_network_id,
                    current_serv_ref->transport_stream_id,
                    current_serv_ref->service_id);

    if (((0 == given_service_triplet) && (0 != current_service_triplet)) ||
        ((0 != given_service_triplet) && (0 == current_service_triplet)))
    {
        is_service_ref_changed = TRUE;
    }
    return is_service_ref_changed;
}

static void updateGridWindowStatement(
                        PKN_GRID_EVENT_FILTER * grid_event_filter, uint32_t *query_index)
{
    unsigned long long service_triplet = 0LLU;
    int32_t start_db_day = 0;
    int32_t end_db_day = 0;
    ULONG current_time_in_ansi = 0;
    NDS_TIME current_time;
    char *start_time_field = NULL;
    char *end_time_field = NULL;
    uint32_t total_days_to_query = DBE_GetNumberOfDaysOfEI();
    BOOLEAN attach_db = FALSE;

    PKN_DECLARE_FUNCTION("updateGridWindowStatement");
    PKN_LOG_FN_ENTRY();

    service_triplet = DP_GET_SERVICE_TRIPLET(
        grid_event_filter->serv_ref.original_network_id,
        grid_event_filter->serv_ref.transport_stream_id,
        grid_event_filter->serv_ref.service_id);

    /* If Service triplet is invalid then take complete row_id(service_triplet+
     * start time) else take only start time data */
    start_time_field = (0LLU != service_triplet) ? "MY_ROWID" : "(MY_ROWID&65535)";
    end_time_field = (0LLU != service_triplet) ? \
            "MY_ROWID+(e_Duration/60)" : "(MY_ROWID&65535)+(e_Duration/60)";

    GetUtcNdsCurrentTime(&current_time);
    APINdsTimeToAnsiTimeType(&current_time, &current_time_in_ansi);

    /* Override the current time as start time if start time is lesser */
    if (grid_event_filter->start_ansi_time < current_time_in_ansi)
    {
        grid_event_filter->start_ansi_time = current_time_in_ansi;
    }

    /* Override the end time to MAX value */
    if (0 == grid_event_filter->end_ansi_time)
    {
        current_time.mjd += (DBE_GetNumberOfDaysOfEI() - 1);

        /* overriding the end_time to MAX db value as getDBDayForGrid()
         * expects valid end time */
        APINdsTimeToAnsiTimeType(&current_time,
            (ULONG *)&grid_event_filter->end_ansi_time);
    }

    getDBDayForGrid(grid_event_filter->start_ansi_time,
        grid_event_filter->end_ansi_time, &start_db_day, &end_db_day);

    PKN_LOG_INFO1(("start_db_day: %d end_db_day: %d total_days_to_query: %d "
            "start_time_field[%s] end_time_field[%s] fetch_all_events[%d] "
            "fetch_current_event[%d] include_current_event[%d] include_end_time[%d]",
            start_db_day, end_db_day, total_days_to_query,
            start_time_field, end_time_field,
            grid_event_filter->fetch_all_events,
            grid_event_filter->fetch_current_event,
            grid_event_filter->include_current_event,
            grid_event_filter->include_end_time));

    /* Limiting to the MAX DB support */
    if (end_db_day >= total_days_to_query)
    {
        end_db_day = total_days_to_query - 1;
    }

    for (; start_db_day <= end_db_day; start_db_day ++)
    {
        if (TRUE == attach_db)
        {
            *query_index += snprintf(
                    (char *)&f_temp_buffer[*query_index],
                    (MAX_LOCAL_TEMP_BUFFER - *query_index), " UNION ALL ");
        }
        *query_index += snprintf((char *)&f_temp_buffer[*query_index],
                (MAX_LOCAL_TEMP_BUFFER - *query_index),
                PKN_QUERY_GET_GRID_EVENT_BY_WINDOW,
                DP_EVENT_TABLE_PREFIX_NAME,
                start_db_day);

        /* Fetch all the events */
        if (TRUE == grid_event_filter->fetch_all_events)
        {
            /* No need to add where condition */
        }
        /* Fetch all on-going events based on start time */
        else if (TRUE == grid_event_filter->fetch_current_event)
        {
            /* :A --> start_time */
            *query_index += snprintf((char *)&f_temp_buffer[*query_index],
                    (MAX_LOCAL_TEMP_BUFFER - *query_index),
                    " WHERE %s<=:A AND %s>=:A",
                    start_time_field, end_time_field);
        }
        /* Fetch all events based on start time on-going (>=) and end time (< or <=) */
        else if (grid_event_filter->include_current_event)
        {
            /* :A --> end_time; :B --> start_time */
            *query_index += snprintf((char *)&f_temp_buffer[*query_index],
                    (MAX_LOCAL_TEMP_BUFFER - *query_index),
                    " WHERE %s<:A AND %s>:B", start_time_field,
                    end_time_field);
        }
        /* Fetch all events based on start(>) and end time(< or <=) */
        else
        {
            /* :A --> start_time; :B --> end_time */
            *query_index += snprintf((char *)&f_temp_buffer[*query_index],
                    (MAX_LOCAL_TEMP_BUFFER - *query_index),
                    " WHERE %s>:A AND %s%s:B",
                    start_time_field, end_time_field,
                    (TRUE == grid_event_filter->include_end_time) ? "<=" : "<");
        }
        attach_db = TRUE;
    }

    PKN_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static BOOLEAN isEventDBstatements(PKN_STATEMENT_TYPE statement_type)
{
    BOOLEAN is_event_query = FALSE;

    PKN_DECLARE_FUNCTION("isEventDBstatements");

    switch (statement_type)
    {
        case PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR:
        case PKN_STATEMENT_TYPE_GET_CURRENT_EVENT:
        case PKN_STATEMENT_TYPE_GET_NEXT_EVENT:
#ifdef PPVR_SERIES_SUPPORTED
        case PKN_STATEMENT_TYPE_GET_GRID_NEXT_EVENT:
        case PKN_STATEMENT_TYPE_GET_CRID_EVENTS:
        case PKN_STATEMENT_TYPE_GET_PUSH_EVENTS:
#endif
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_ASC:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_DESC:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SEVEN:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO_AND_DAY_ONE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE_AND_DAY_TWO:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO_AND_DAY_THREE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE_AND_FOUR:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR_AND_FIVE:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE_AND_SIX:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX_AND_SEVEN:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SEVEN_AND_EIGHT:
        case PKN_STATEMENT_TYPE_GET_GRID_EVENT_BY_WINDOW:
        case PKN_STATEMENT_TYPE_GET_NUM_GRID_EVENT_BY_WINDOW:
        case PKN_STATEMENT_TYPE_GET_EVENT_BY_ROWID:
            is_event_query = TRUE;
            break;

        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR:
        case PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR_CONNECTED:
        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_LCN:
        case PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_EQUIVALENCE_KEY:
            is_event_query = FALSE;
            break;

        default:
            PKN_LOG_FATAL(("statement_type: %d invalid", statement_type));
            break;
    }
    return is_event_query;
}

#ifdef __cplusplus

}
#endif

