/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_db_conn_pool.c
 *  \brief On Demand Database Manager module.
 *
 *  On Demand DB Connection Manager - This module takes care of creating
 *  temporary DBs required for temporay DBs and handles DB connections.
 *  \author Nagarjuna Emani
 *  \see dbo_db_conn_pool.h
 *
 */
/**
 * include files
 */
#include "type.h"
#include "system_common.h"
#include "sqlite3.h"
#include "xtvtypes.h"

/* API40 Includes */
#include "apitype.h"
#include "diag_log.h"
#include "gsa.h"
#include "dp_api.h"
#include "dbo_log.h"
#include "dp_internal.h"
#include "dp_db_autocomplete.h"
#include "dp_db_search.h"
#include "db_client_api.h"
#include "dbo_db_conn_pool.h"

/**
 * #defines
 */

/* Maximum length of the DB name including path e.g. /mnt/ram/globalsearch_1.db */
#define DBO_CONNMGR_MAX_DB_NAME_LEN                 (32)

/* Maximum DB contexts that can be opened on single database file */
#define DBO_CONNMGR_MAX_CONNS_PER_DB                (2)

/*Maximum read prepare statements that can be created on one DB context */
#define DBO_CONNMGR_MAX_READ_PREP_STMTS_PER_CONN    (2)

/*Maximum write prepare statements that can be created on one DB context */
#define DBO_CONNMGR_MAX_WRITE_PREP_STMTS_PER_CONN   (4)

/* Maximum number of DB files that can be active at any point of time */
#define DBO_CONNMGR_MAX_NUM_DB_SESSIONS             (GSA_MAX_SEARCH_SESSIONS + \
                                                     GSA_MAX_AUTOCOMPLETE_SESSIONS)

/* Signature of DB connection manager handle */
#define DBO_CONNMGR_HANDLE_SIG              (0xDBCDBC00)
#define DBO_CONNMGR_INDX_TO_HANDLE(indx)    ((DBO_CONNMGR_HANDLE_SIG | (ULONG)indx))
#define DBO_CONNMGR_HANDLE_TO_INDEX(handle) ((handle ^ DBO_CONNMGR_HANDLE_SIG))

#define DBO_CONNMGR_IS_SESSION_INDX_VALID(indx)     (indx < DBO_CONNMGR_MAX_NUM_DB_SESSIONS)

#define DBO_CONNMGR_IS_DBTYPE_VALID(db_type)    \
            ((db_type > DBO_CONNMGR_DB_TYPE_UNDEF) && \
             (db_type < DBO_CONNMGR_DB_TYPE_MAX) \
            )

#define DBO_CONNMGR_IS_STMT_TYPE_VALID(stmt_type)   \
            ((stmt_type > DBO_CONNMGR_STMT_TYPE_UNDEF) && \
             (stmt_type < DBO_CONNMGR_STMT_TYPE_MAX) \
            )

#define DBO_CONNMGR_IS_DB_CLIENT_VALID(client_type)   \
            ((client_type > DBO_CONNMGR_DB_CLIENT_UNDEF) && \
             (client_type < DBO_CONNMGR_DB_CLIENT_MAX) \
            )

#define MAX_GSA_AGGREGATION_SQL_WHERE_CLAUSE_LENGTH     (256)
#define MAX_GSA_AGGREGATION_SQL_QUERY_LENGTH                    (3072)

/**
 * typedefs
 */
typedef struct _dbo_connmgr_prep_stmt_
{
    BOOLEAN                 in_use;     /* this prep stmt in use? */
    sqlite3_stmt            *stmt_hndl; /* handle returned by sqlite3_prepare_v2() */
    BOOLEAN                 is_direction_backward;
    DBO_CONNMGR_STMT_TYPE   stmt_type;  /* read/write prep stmt type */
    GSA_SORT_CRITERIA_LIST sort_criteria;
}DBO_CONNMGR_PREP_STMT;

typedef struct _dbo_connmgr_db_conn_
{
    sqlite3                 *db_context;            /* db context returned by sqlite3_open_v2() */
    DBO_CONNMGR_DB_CLIENT   owning_client;          /* Module that is currently owning this connection */
    ULONG                   num_read_prep_stmts;    /* Number of read prep stmts that are taken by clients */
    ULONG                   num_write_prep_stmts;   /* Number of write prep stmts that are taken by clients */
    DBO_CONNMGR_PREP_STMT   read_prep_stmts[DBO_CONNMGR_MAX_READ_PREP_STMTS_PER_CONN];
    DBO_CONNMGR_PREP_STMT   write_prep_stmts[DBO_CONNMGR_MAX_WRITE_PREP_STMTS_PER_CONN];
}DBO_CONNMGR_DB_CONN;

typedef struct _dbo_connmgr_db_session_
{
    BOOLEAN             in_use;                                 /* this session in_use? */
    ULONG               db_type;                                /* type of db (search/autocomplete) */
    UBYTE               db_name[DBO_CONNMGR_MAX_DB_NAME_LEN];   /* database name */
    DBO_CONNMGR_DB_CONN db_conn_info[DBO_CONNMGR_MAX_CONNS_PER_DB]; /* db connections info */
}DBO_CONNMGR_DB_SESSION;

typedef struct _dbo_connmgr_db_sessions_info_
{
    /** start checking from this slot when new session request comes.
     * This is to ensure each slot will be used without overloading another
     */
    ULONG                   next_free_slot[DBO_CONNMGR_DB_TYPE_MAX + 1];
    DBO_CONNMGR_DB_SESSION  db_session_pool[DBO_CONNMGR_MAX_NUM_DB_SESSIONS];
}DBO_CONNMGR_DB_SESSIONS_INFO;


/*
 * Global semaphores for write access.
 */
static sem_t f_dbo_write_access_semaphore;

/**
 * static variables
 */
/* global search create table sql statements */
static UBYTE *dbo_connmgr_globalsearch_table_stmts[] =
{
    (UBYTE *)DP_DB_SEARCH_STMT_CREATE_TABLE,
    NULL
};

/* autocomplete create table statements */
static UBYTE *dbo_connmgr_autocomplete_table_stmts[] =
{
    (UBYTE *)DP_DB_AUTOCOMPLETE_STMT_CREATE_TABLE,
    (UBYTE *)DP_DB_NEXT_CHAR_STMT_CREATE_TABLE,
    NULL
};

/* db-names for each db type */
static UBYTE *dbo_connmgr_db_names[DBO_CONNMGR_DB_TYPE_MAX + 1] =
{
    DBO_CONNMGR_DB_NAMES_MAP(EXPAND_MAP_AS_DB_NAME)
};

/* array of table statements for each db type */
static UBYTE **dbo_connmgr_create_table_stmts[DBO_CONNMGR_DB_TYPE_MAX + 1] =
{
    DBO_CONNMGR_DB_NAMES_MAP(EXPAND_MAP_AS_CREATE_STMTS)
};

/* read/write prepare sql statements */
static UBYTE *dbo_connmgr_prep_stmts[DBO_CONNMGR_STMT_TYPE_MAX + 1] =
{
    DBO_CONNMGR_DB_PREP_STMTS_MAP(EXPAND_MAP_AS_PREP_SQL_STMT)
};

static DBO_CONNMGR_DB_SESSIONS_INFO dbo_connmgr_sessions_info;


/**
 * static function prototypes
 */
static SYSTEM_STATUS GetFreeDBSessionSlot(DBO_CONNMGR_DB_TYPE   db_type,
                                          ULONG                 *out_session_indx
                                         );

static SYSTEM_STATUS ApplyDBPragmas(sqlite3 *db_context);

static SYSTEM_STATUS CreateTables(sqlite3               *db_context,
                                  DBO_CONNMGR_DB_TYPE   db_type
                                 );

static SYSTEM_STATUS CreateNewDB(UBYTE      *db_name,
                                 ULONG      db_type,
                                 ULONG      db_flags,
                                 sqlite3    **db_conn
                                );

static BOOLEAN AnyDBConnActive(DBO_CONNMGR_DB_CONN  *db_conn_info);

static BOOLEAN AnyActiveWriteConns(DBO_CONNMGR_DB_CONN  *db_conn_info);

static  BOOLEAN CompareOrderCriteriaOfPreparedStatements(DBO_CONNMGR_STMT_REQUEST   *stmt_req,
                                         DBO_CONNMGR_PREP_STMT  *prep_stmt);

static void PrepareSqlQueryForAggregation(DBO_CONNMGR_STMT_REQUEST   *stmt_req,
                                         ULONG  db_type,const char *sql_query);

static void PrepareSqlDynamicQuery(DBO_CONNMGR_STMT_REQUEST   *stmt_req,
                                         ULONG  db_type,const char *sql_query);

SYSTEM_STATUS AppendSortCriteriaOnAggregation(GSA_SORT_CRITERIA_LIST  *sort_criteria,
                    ULONG *query_length, const char *sql_query,BOOLEAN is_direction_backward);

static SYSTEM_STATUS GetFreePrepStmtSlot(DBO_CONNMGR_STMT_REQUEST   *stmt_req,
                                         DBO_CONNMGR_PREP_STMT  *prep_stmt,
                                         ULONG                  max_prep_stmts,
                                         ULONG                  *out_stmt_slot_indx
                                        );

static SYSTEM_STATUS GetFreeDBConnSlot(DBO_CONNMGR_DB_CONN      *db_conn_info,
                                       DBO_CONNMGR_DB_CLIENT    requesting_client,
                                       ULONG                    *out_conn_indx
                                      );

static SYSTEM_STATUS GetDBConn(DBO_CONNMGR_DB_SESSION   *session_info,
                               DBO_CONNMGR_DB_CLIENT    requesting_client,
                               DBO_CONNMGR_DB_CONN      **out_db_conn_info
                              );

static SYSTEM_STATUS GetWritePrepStmt(DBO_CONNMGR_DB_CONN   *db_conn_info,
                                      DBO_CONNMGR_STMT_TYPE stmt_type,
                                      DBO_CONNMGR_PREP_STMT **out_write_prep_stmt
                                     );

static SYSTEM_STATUS GetReadPrepStmt(DBO_CONNMGR_DB_CONN   *db_conn_info,
                                     DBO_CONNMGR_STMT_REQUEST   *stmt_req,
                                     DBO_CONNMGR_PREP_STMT  **out_read_prep_stmt,
                                     ULONG  db_type
                                    );

static BOOLEAN FindDBConnByWritePrepStmtHndl(
                                DBO_CONNMGR_DB_SESSION  *session_info,
                                sqlite3_stmt            *write_stmt_hndl,
                                DBO_CONNMGR_DB_CONN     **out_db_conn_info,
                                DBO_CONNMGR_PREP_STMT   **out_write_prep_stmt
                               );

static BOOLEAN FindDBConnByReadPrepStmtHndl(
                                    DBO_CONNMGR_DB_SESSION  *session_info,
                                    sqlite3_stmt            *read_stmt_hndl,
                                    DBO_CONNMGR_DB_CONN     **out_db_conn_info,
                                    DBO_CONNMGR_PREP_STMT   **out_read_prep_stmt
                                   );

static SYSTEM_STATUS CloseAllPrepStmts(DBO_CONNMGR_PREP_STMT    *prep_stmt,
                                       ULONG                    max_prep_stmts
                                       );

static SYSTEM_STATUS CloseAllDBConns(DBO_CONNMGR_DB_CONN    *db_conn_info);

static SYSTEM_STATUS DBOAcquireDBAccess(DBC_DB_ACCESS_TYPE  access_type);

static SYSTEM_STATUS DBOReleaseDBAccess(DBC_DB_ACCESS_TYPE  access_type);

/**
 * function definitions
 */
/*******************************************************************************
 *
 *  Function Name : GetFreeDBSessionSlot
 *  Description   : This function iterates through alll DB sessions to allocate
 *                  one free or reusable db session. This function make sures
 *                  that reusable sessions are fairly allocated rather than
 *                  few sessions allocated very frequently.
 *  Parameters    : [in]db_type - type of db session
 *                  [out]out_session_indx - free/reusable session index
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to allocate one free session
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS GetFreeDBSessionSlot(DBO_CONNMGR_DB_TYPE   db_type,
                                          ULONG                 *out_session_indx
                                         )
{
    ULONG                   count = 0U;
    ULONG                   session_indx = 0U;
    ULONG                   free_session_indx = 0U;
    BOOLEAN                 reusable_session_found = FALSE;
    BOOLEAN                 free_session_found = FALSE;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_DB_SESSION  *db_session_info = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_indx = dbo_connmgr_sessions_info.next_free_slot[db_type];

    for(count = 0U; count < DBO_CONNMGR_MAX_NUM_DB_SESSIONS; ++count, ++session_indx)
    {
        if(DBO_CONNMGR_MAX_NUM_DB_SESSIONS <= session_indx)
        {
            session_indx = 0U;
        }

        db_session_info = &(dbo_connmgr_sessions_info.db_session_pool[session_indx]);

        DBO_LOG_INFO2(("[%u] - in_use = %u, db_type = %u",
                       session_indx, db_session_info->in_use,
                       db_session_info->db_type));

        if(FALSE == db_session_info->in_use)
        {
            if((DBO_CONNMGR_DB_TYPE_UNDEF == db_session_info->db_type) &&
               (FALSE == free_session_found)
              )
            {
                free_session_found = TRUE;
                free_session_indx = session_indx;
                DBO_LOG_INFO1(("Free db session found, indx = %u", session_indx));
            }
            else if(db_type == db_session_info->db_type)
            {
                reusable_session_found = TRUE;
                free_session_indx = session_indx;
                DBO_LOG_INFO1(("reusable db session found, db_type = %u, indx = %u",
                               db_type, session_indx));
                break;
            }
        }
    }

    if((TRUE == reusable_session_found) ||
       (TRUE == free_session_found)
      )
    {
        *out_session_indx = free_session_indx;
        ret_status = DP_API_STATUS_OK;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : ApplyDBPragmas
 *  Description   : This function applies all the necessary pragmas on database
 *                  file.
 *  Parameters    : [in]db_context - context that created database file
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to apply all pragmas
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS ApplyDBPragmas(sqlite3 *db_context)
{
    int             sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    do
    {
        sqlite_status = sqlite3_exec(db_context,
                                     "PRAGMA journal_mode=OFF;",
                                     NULL,
                                     NULL,
                                     NULL
                                    );
        if(SQLITE_OK != sqlite_status)
        {
            DBO_LOG_ERROR(("PRAGMA journal_mode=OFF setting failed, "
                           "sqlite_status = %u", sqlite_status));
            break;
        }

        sqlite_status = sqlite3_exec(db_context,
                                     "PRAGMA synchronous=OFF;",
                                     NULL,
                                     NULL,
                                     NULL
                                    );
        if(SQLITE_OK != sqlite_status)
        {
            DBO_LOG_ERROR(("PRAGMA synchronous=OFF setting failed, "
                           "sqlite_status = %u", sqlite_status));
            break;
        }

        sqlite_status = sqlite3_exec(db_context,
                                     "PRAGMA read_uncommitted=true;",
                                     NULL,
                                     NULL,
                                     NULL
                                    );
        if(SQLITE_OK != sqlite_status)
        {
            DBO_LOG_ERROR(("PRAGMA read_uncommitted=true setting failed, "
                           "sqlite_status = %u", sqlite_status));
            break;
        }

        sqlite_status = sqlite3_exec(db_context,
                                     "PRAGMA cache_size=20;",
                                     NULL,
                                     NULL,
                                     NULL
                                    );
        if(SQLITE_OK != sqlite_status)
        {
            DBO_LOG_ERROR(("PRAGMA cache_size=20 setting failed, "
                           "sqlite_status = %u", sqlite_status));
            break;
        }

        ret_status = DP_API_STATUS_OK;
    }while(FALSE);

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CreateTables
 *  Description   : This function creates the all required tables based on
 *                  database type. E.g if database file is of type autocomplete
 *                  suggestion, next-char tables will be created.
 *  Parameters    : [in]db_context - context that created database file
 *                  [in]db_type - type of database file
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to create all tables
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS CreateTables(sqlite3               *db_context,
                                  DBO_CONNMGR_DB_TYPE   db_type
                                 )
{
    int             sqlite_status = SQLITE_ERROR;
    UBYTE           **create_table_stmts = NULL;
    ULONG           stmt_indx = 0U;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    create_table_stmts = dbo_connmgr_create_table_stmts[db_type];

    while(NULL != create_table_stmts[stmt_indx])
    {
        sqlite_status = sqlite3_exec(db_context,
                                     (const char *)create_table_stmts[stmt_indx],
                                     NULL,
                                     NULL,
                                     NULL
                                    );
        if(SQLITE_OK == sqlite_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_LOG_INFO1(("%s table is created, db_context = 0x%X",
                           create_table_stmts[stmt_indx], db_context));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_LOG_ERROR(("sqlite3_exec failed, db_context = 0x%X, stmt = %s, "
                           "sqlite_status = %u", db_context,
                           create_table_stmts[stmt_indx], sqlite_status));
            break;
        }

        ++stmt_indx;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CreateNewDB
 *  Description   : This function creates the new database file of type db_type
 *                  in DP_DB_VFX_IDENTIFIER VFS. Based on the db type necessary
 *                  tables are also created up-front.
 *  Parameters    : [in]db_name - database file name
 *                  [in]db_type - type of database
 *                  [in]db_flags - flags to be used for creating file
 *                  [out]db_conn - db_context which created the database file
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to create new database file
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS CreateNewDB(UBYTE      *db_name,
                                 ULONG      db_type,
                                 ULONG      db_flags,
                                 sqlite3    **db_conn
                                )
{
    int             sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2((const char *)db_name,
                                    db_conn,
                                    db_flags,
                                    (const char *)DP_DB_VFX_IDENTIFIER
                                   );
    if(SQLITE_OK == sqlite_status)
    {
        DBO_LOG_INFO1(("%s db is created, db_context = 0x%X",
                       db_name, *db_conn));

        ret_status = ApplyDBPragmas(*db_conn);
        if(DP_API_STATUS_OK == ret_status)
        {
            ret_status = CreateTables(*db_conn, db_type);
        }

        if(DP_API_STATUS_OK != ret_status)
        {
            sqlite3_close(*db_conn);
            remove((const char *)db_name);
        }
    }
    else
    {
        DBO_LOG_ERROR(("sqlite3_open_v2 failed, db_name = %s, sqlite_status = %u",
                       db_name, sqlite_status));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : AnyDBConnActive
 *  Description   : This function checks whether any read/write statements
 *                  are in active.
 *  Parameters    : [in]db_conn_info - list of db connections on single database
 *                  file.
 *  Changes       :
 *  Returns       : TRUE - Either read/write statement is active
 *                  FALSE - otherwise
 *
 ******************************************************************************/
static BOOLEAN AnyDBConnActive(DBO_CONNMGR_DB_CONN  *db_conn_info)
{
    ULONG   conn_indx = 0U;
    BOOLEAN any_active_conn = FALSE;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    for(conn_indx = 0U; conn_indx < DBO_CONNMGR_MAX_CONNS_PER_DB; ++conn_indx)
    {
        if((DBO_CONNMGR_DB_CLIENT_UNDEF != db_conn_info[conn_indx].owning_client) &&
           ((0U < db_conn_info[conn_indx].num_read_prep_stmts) ||
            (0U < db_conn_info[conn_indx].num_write_prep_stmts))
          )
        {
            any_active_conn = TRUE;
            DBO_LOG_INFO1(("db_context = 0x%X has active connection from "
                           "client = %u", db_conn_info[conn_indx].db_context,
                           db_conn_info[conn_indx].owning_client));
            break;
        }
    }

    DBO_LOG_FN_EXIT(any_active_conn);
    return any_active_conn;
}


/*******************************************************************************
 *
 *  Function Name : AnyActiveWriteConns
 *  Description   : This function iterates through all the database connections
 *                  that are active and tries to check whether any write
 *                  statement is active.
 *  Parameters    : [in]db_conn_info - list of db connections
 *  Changes       :
 *  Returns       : TRUE - if any write prep stmt is active
 *                  FALSE - otherwise
 *
 ******************************************************************************/
static BOOLEAN AnyActiveWriteConns(DBO_CONNMGR_DB_CONN  *db_conn_info)
{
    ULONG   conn_indx = 0U;
    BOOLEAN any_active_conn = FALSE;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    for(conn_indx = 0U; conn_indx < DBO_CONNMGR_MAX_CONNS_PER_DB; ++conn_indx)
    {
        if((DBO_CONNMGR_DB_CLIENT_UNDEF != db_conn_info[conn_indx].owning_client) &&
           (0U < db_conn_info[conn_indx].num_write_prep_stmts)
          )
        {
            any_active_conn = TRUE;
            DBO_LOG_INFO1(("db_context = 0x%X has active write connection from "
                           "client = %u", db_conn_info[conn_indx].db_context,
                           db_conn_info[conn_indx].owning_client));
            break;
        }
    }

    DBO_LOG_FN_EXIT(any_active_conn);
    return any_active_conn;
}

/************************************************************************************************
 *
 *  Function Name : CompareOrderCriteriaOfPreparedStatements
 *  Description   : This function will compare the sort_criteria of the stmt_req set from the application
 *                  against the order_criteria of the read stmt_hndl which was created some time back and is not in use now.
 *  Parameters    : [in]stmt_req - set from the application
 *                      : [in]prep_stmt - Read Prepare statement handle against which the sort_criteria is
 *                         to be compared.
 *  Changes       :
 *  Returns       : TRUE - if sort_criteria_matching
 *                      FALSE - otherwise
 *
 **************************************************************************************************/
static  BOOLEAN CompareOrderCriteriaOfPreparedStatements(DBO_CONNMGR_STMT_REQUEST   *stmt_req,
                                         DBO_CONNMGR_PREP_STMT  *prep_stmt)
{
    ULONG sortcriteria_indx = 0U;
    BOOLEAN  sort_criteria_matching = TRUE;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();
    if((stmt_req->stmt_type == prep_stmt->stmt_type) &&
        (stmt_req->sort_criteria.num_sort_criterion== prep_stmt->sort_criteria.num_sort_criterion)&&
        (stmt_req ->is_direction_backward == prep_stmt->is_direction_backward))
    {
        for(sortcriteria_indx = 0; sortcriteria_indx < stmt_req->sort_criteria.num_sort_criterion; sortcriteria_indx++)
        {
            if((stmt_req->sort_criteria.criteria[sortcriteria_indx].field_type != prep_stmt->sort_criteria.criteria[sortcriteria_indx].field_type) ||
                (stmt_req->sort_criteria.criteria[sortcriteria_indx].order_type != prep_stmt->sort_criteria.criteria[sortcriteria_indx].order_type))
            {
                sort_criteria_matching = FALSE;
                break;
            }
        }
    }
    else
    {
        sort_criteria_matching = FALSE;
    }
    DBO_LOG_INFO1(("Is Sort criteria Matching [%d]",sort_criteria_matching));
    return sort_criteria_matching;
}

/*******************************************************************************
 *
 *  Function Name : AppendSortCriteriaOnAggregation
 *  Description   : This function will append the sort criteria based on the criteria requested by the
 *                  application.
 *  Parameters    : [in]sort_criteria - list of db connections
 *                       : [in]query_length - sql_query index
                          : [in|out]sql_query - String buffer to which sort criteria needs to be appended.
 *  Returns       : DP_API_STATUS_OK - if sort_criteria,query_length and sql_query is not NULL
 *                      DP_API_STATUS_NOT_OK- otherwise
 *
 ******************************************************************************/
SYSTEM_STATUS AppendSortCriteriaOnAggregation(GSA_SORT_CRITERIA_LIST  *sort_criteria,
                    ULONG *query_length, const char *sql_query, BOOLEAN is_direction_backward)
{
    SYSTEM_STATUS       status =DP_API_STATUS_OK;
    USHORT      sort_index = 0;
    BOOLEAN     is_sort_done = FALSE;

    DBO_DECLARE_FUNCTION(__FUNCTION__);

    if ((sort_criteria == NULL) || (query_length == NULL) || (sql_query == NULL))
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DBO_LOG_ERROR(("AppendSortCriteriaOnAggregation: Invalid input params"));
        return status;
    }

    for(sort_index = 0; sort_index< sort_criteria->num_sort_criterion; sort_index++)
    {
        switch (sort_criteria->criteria[sort_index].field_type)
        {
            case GSA_RESULT_SORT_FIELD_START_TIME:
            case GSA_RESULT_SORT_FIELD_RESULT_NAME:
            case GSA_RESULT_SORT_FIELD_DOWNLOAD_LIST_ORDER:
            case GSA_RESULT_SORT_FIELD_SERIES_FIRST:
            case GSA_RESULT_SORT_FIELD_EXHIBITION_TIME:
                /* append ORDER BY in sql very first time(Only Once) after checking the valid field type */
                if( FALSE == is_sort_done)
                {
                    *query_length += sprintf((char *)(sql_query + *query_length), " ORDER BY ");
                    is_sort_done = TRUE;
                }
                else
                {
                    /* insert comma since there are multiple sorting set by application */
                    *query_length += sprintf( (char *)(sql_query + *query_length), ",");
                }
                break;
            default:
                DBO_LOG_ERROR(("sort field type :%d is not handled",
                                    sort_criteria->criteria[sort_index].field_type));
                break;
        }

        DBO_LOG_INFO2(("AppendSortCriteriaOnAggregation  num_sort_criterion [%lu] index [%lu] sort_type[%lu] ",
            sort_criteria->num_sort_criterion,sort_index, sort_criteria->criteria[sort_index].field_type));
        switch (sort_criteria->criteria[sort_index].field_type)
        {
            case GSA_RESULT_SORT_FIELD_START_TIME:
                *query_length += sprintf(
                                            (char *)(sql_query + *query_length), (char *)DP_DB_SEARCH_FIELD_BROADCAST_DATE_TIME);

                /* sort type */
                if(sort_criteria->criteria[sort_index].order_type== GSA_SORT_ORDER_DESCENDING)
                {
                    *query_length += sprintf((char *)(sql_query + *query_length), SQL_DESCENDING);
                }

                /* extra filter to show recent failed asset on top */
                *query_length += sprintf( (char *)(sql_query + *query_length), ",");

                *query_length += sprintf(
                                            (char *)(sql_query + *query_length),(char *)DP_DB_SEARCH_FIELD_BOOKING_TIME);

                *query_length += sprintf((char *)(sql_query + *query_length), SQL_DESCENDING);
            break;

            case GSA_RESULT_SORT_FIELD_RESULT_NAME:
                *query_length += sprintf((char *)(sql_query + *query_length),(char *)DP_DB_SEARCH_FIELD_TITLE);

                if (is_direction_backward)
                {
                    /* sort type */
                    if(sort_criteria->criteria[sort_index].order_type== GSA_SORT_ORDER_ASCENDING)
                    {
                        *query_length += sprintf((char *)(sql_query + *query_length), SQL_DESCENDING);
                    }
                }
                else
                {
                    /* sort type */
                    if(sort_criteria->criteria[sort_index].order_type== GSA_SORT_ORDER_DESCENDING)
                    {
                        *query_length += sprintf((char *)(sql_query + *query_length), SQL_DESCENDING);
                    }
                }
            break;

            case GSA_RESULT_SORT_FIELD_EXHIBITION_TIME:
                *query_length += sprintf((char *)(sql_query + *query_length),(char *)DP_DB_SEARCH_FIELD_EXHIBITION_DATE_TIME);
                /* sort type */
                if(sort_criteria->criteria[sort_index].order_type== GSA_SORT_ORDER_DESCENDING)
                {
                    *query_length += sprintf((char *)(sql_query + *query_length), SQL_DESCENDING);
                }
                break;

            default:
                DBO_LOG_ERROR(("sort field type :%d is not handled",
                                    sort_criteria->criteria[sort_index].order_type));
            break;
        }
    }
    return status;
}

/************************************************************************************************
 *
 *  Function Name : CompareOrderCriteriaOfPreparedStatements
 *  Description   :  *This function will frame the SQL query string based on the sort_criteria set from the application.
 *  Parameters    : [in]stmt_req - set from the application
 *                      : [in]db_type - [Search/AutoComplete]
 *                      : [out]sql_query - SQL_QUERY string to be preapred.
 *  Changes       :
 **************************************************************************************************/
static void PrepareSqlQueryForAggregation(DBO_CONNMGR_STMT_REQUEST   *stmt_req,
                                         ULONG  db_type ,const char *sql_query)
{
    ULONG       query_length = 0;
    USHORT      indx = 0;
    USHORT      start_row_bind_idx = 0, end_row_bind_idx = 0;
    UBYTE       where_clause[MAX_GSA_AGGREGATION_SQL_WHERE_CLAUSE_LENGTH] = {0};
    UBYTE       where_clause_length = 0;
    UBYTE       *row_index_str  = DP_DB_SEARCH_FIELD_ROW_INDX;
    BOOLEAN     is_where_reqd = FALSE;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    /*
        *. Output :- Sample query string as below:
        *.[SELECT "DP_DB_GLOABALSEARCH_SELECT_FIELDS"  FROM search WHERE (((row_indx>=?1)AND(row_indx<=?2)) OR ((row_indx>=?3)AND(row_indx<=?4)))
        * ORDER BY title ASC LIMIT ?5]
        */
    if(DBO_CONNMGR_DB_TYPE_GLOBALSEARCH == db_type)
    {
        query_length += sprintf((sql_query + query_length), "%s", DP_DB_GLOABALSEARCH_SELECT_QUERY);
        is_where_reqd = TRUE;
    }
    /*
        *. Output :- Sample query string as below:
        *.[SELECT "DP_DB_AUTOCOMPLETE_SELECT_FIELDS"  FROM suggestions WHERE ORDER BY title ASC LIMIT ?1]
        */
    else if (DBO_CONNMGR_DB_TYPE_AUTOCOMPLETE == db_type)
    {
        query_length += sprintf((sql_query + query_length), "%s", DP_DB_AUTOCOMPLETE_SELECT_FIELDS);
        row_index_str = DP_DB_AUTOCOMPLETE_FIELD_ROW_INDX;
    }

    if (TRUE == is_where_reqd)
    {
        /* Bind index starts from 1 */
        start_row_bind_idx = 1;
        end_row_bind_idx = 2;

        where_clause_length += sprintf((where_clause + where_clause_length), "WHERE (((%s>=?%d)AND(%s<=?%d))",
                        row_index_str,start_row_bind_idx,row_index_str,end_row_bind_idx);
        start_row_bind_idx+=2;
        end_row_bind_idx+=2;
        indx++;

        while(indx < stmt_req->no_of_aggregated_plugins)
        {
            where_clause_length += sprintf((where_clause + where_clause_length), "OR ((%s>=?%d)AND(%s<=?%d))",
                        row_index_str,start_row_bind_idx,row_index_str,end_row_bind_idx);
            start_row_bind_idx+=2;
            end_row_bind_idx+=2;
            indx++;
        }

        if(0 < indx)
        {
            where_clause_length += sprintf((where_clause + where_clause_length), "%s", ")");
            end_row_bind_idx-=2;
        }
        else
        {
            end_row_bind_idx = 0;
        }
        query_length += sprintf((sql_query + query_length), "%s", where_clause);
    }

    AppendSortCriteriaOnAggregation(&(stmt_req->sort_criteria), &query_length ,sql_query,stmt_req->is_direction_backward);
    query_length += sprintf((sql_query + query_length), " LIMIT ?%d", (end_row_bind_idx + 1));
    return;
}

static void PrepareSqlDynamicQuery(DBO_CONNMGR_STMT_REQUEST   *stmt_req,
                                         ULONG  db_type,const char *sql_query)
{
    ULONG       query_length = 0;

    if(DBO_CONNMGR_DB_TYPE_GLOBALSEARCH == db_type)
    {
        if(TRUE == stmt_req ->is_direction_backward)
        {
        /*
        *. Output :- Sample Nested query string as below:
        *.[SELECT "DP_DB_GLOABALSEARCH_SELECT_FIELDS" FROM (SELECT DP_DB_GLOABALSEARCH_SELECT_FIELDS FROM search
        *  WHERE (((row_indx>=?1)AND(row_indx<=?2)) OR ((row_indx>=?3)AND(row_indx<=?4))) ORDER BY title DESC LIMIT ?5) ORDER BY title ASC]
        */
            query_length += sprintf((char *)(sql_query + query_length),"%s (", DP_DB_GLOABALSEARCH_SELECT_FIELDS);
            PrepareSqlQueryForAggregation(stmt_req,db_type,(sql_query + query_length));
            query_length = strlen(sql_query);
            query_length += sprintf((char *)(sql_query + query_length)," ) ");
            AppendSortCriteriaOnAggregation(&(stmt_req->sort_criteria), &query_length ,sql_query,FALSE);
        }
        else
        {
            PrepareSqlQueryForAggregation(stmt_req,db_type,sql_query);
        }
    }
}
/*******************************************************************************
 *
 *  Function Name : GetFreePrepStmtSlot
 *  Description   : This function allocates one free prep stmt slot.
 *                  priority is given to reusable slot where prep stmt was
 *                  created some time back and is not in use now. If no reusable
 *                  slot is found, fresh slot is allocated.
 *  Parameters    : [in]stmt_type - prep stmt type
 *                  [in]prep_stmt - list of prep stmts
 *                  [in]max_prep_stmts - maximum number of prep stmts in list
 *                  [out]out_stmt_indx - free slot that can be used
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to allocate one prep stmt slot
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS GetFreePrepStmtSlot(DBO_CONNMGR_STMT_REQUEST   *stmt_req,
                                         DBO_CONNMGR_PREP_STMT  *prep_stmt,
                                         ULONG                  max_prep_stmts,
                                         ULONG                  *out_stmt_slot_indx
                                        )
{
    ULONG           stmt_indx = 0U;
    ULONG           indx = 0U;
    ULONG           free_stmt_slot_indx = 0U;
    BOOLEAN         found_free_stmt_slot = FALSE;
    BOOLEAN         found_reusable_stmt_slot = FALSE;
    BOOLEAN         sort_criteria_matching=FALSE;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    for(stmt_indx = 0U; stmt_indx < max_prep_stmts; ++stmt_indx)
    {
        DBO_LOG_INFO2(("[%u] - in_use = %u, stmt_type = %u", stmt_indx,
                       prep_stmt[stmt_indx].in_use, prep_stmt[stmt_indx].stmt_type));

        if(FALSE == prep_stmt[stmt_indx].in_use)
        {
            if((DBO_CONNMGR_STMT_TYPE_UNDEF == prep_stmt[stmt_indx].stmt_type) &&
               (FALSE == found_free_stmt_slot))
            {
                found_free_stmt_slot = TRUE;
                free_stmt_slot_indx = stmt_indx;
                DBO_LOG_INFO1(("Free Prep stmt found, indx = %u", stmt_indx));
            }
/**
 * If stmt_type from the application is DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS_BY_CRITERIA  then
 * stmt_type and the order criteria set from the application will be compared against the existing stmt_hndl
 *  to check whether the same stmt_hndl can be reused.
 * If not stmt_hndl will be finalised
*/
            else if(stmt_req->stmt_type == prep_stmt[stmt_indx].stmt_type)
            {
                if((DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS_BY_CRITERIA  == stmt_req->stmt_type))
                {
                    sort_criteria_matching = CompareOrderCriteriaOfPreparedStatements(stmt_req,&(prep_stmt[stmt_indx]));
                    if(FALSE == sort_criteria_matching)
                    {
                        if(NULL != prep_stmt[stmt_indx].stmt_hndl)
                        {
                                DP_SQLITE3_FINALIZE(prep_stmt[stmt_indx].stmt_hndl);
                                prep_stmt[stmt_indx].stmt_hndl = NULL;
                        }
                    }
                }
               found_reusable_stmt_slot = TRUE;
                free_stmt_slot_indx = stmt_indx;
                DBO_LOG_INFO1(("Reusable Prep stmt found, indx = %u", stmt_indx));
                break;
            }
        }
    }

    if((TRUE == found_reusable_stmt_slot) ||
       (TRUE == found_free_stmt_slot)
      )
    {
        *out_stmt_slot_indx = free_stmt_slot_indx;
        ret_status = DP_API_STATUS_OK;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetFreeDBConnSlot
 *  Description   : This function allocates one free database connection slot.
 *                  If any slot can be reused meaning if a client already
 *                  acquired one connection slot we will reuse that slot.
 *  Parameters    : [in]db_conn_info - list of database connections
 *                  [in]requesting_client - client making this request
 *                  [out]out_conn_indx - free connection index
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to allocate on free conn slot
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS GetFreeDBConnSlot(DBO_CONNMGR_DB_CONN      *db_conn_info,
                                       DBO_CONNMGR_DB_CLIENT    requesting_client,
                                       ULONG                    *out_conn_indx
                                      )
{
    ULONG           conn_indx = 0U;
    ULONG           free_conn_indx = 0U;
    BOOLEAN         found_free_conn = FALSE;
    BOOLEAN         found_already_owned_conn = FALSE;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    for(conn_indx = 0U; conn_indx < DBO_CONNMGR_MAX_CONNS_PER_DB; ++conn_indx)
    {
        DBO_LOG_INFO2(("[%u] - owning_client = %u", conn_indx,
                       db_conn_info[conn_indx].owning_client));

        if((DBO_CONNMGR_DB_CLIENT_UNDEF == db_conn_info[conn_indx].owning_client) &&
           (FALSE == found_free_conn)
          )
        {
            found_free_conn = TRUE;
            free_conn_indx = conn_indx;
            DBO_LOG_INFO1(("Free DB connection found, indx = %u", conn_indx));
        }
        else if(requesting_client == db_conn_info[conn_indx].owning_client)
        {
            found_already_owned_conn = TRUE;
            free_conn_indx = conn_indx;
            DBO_LOG_INFO1(("Already owned DB connection found, "
                           "hence reusing indx = %u", conn_indx));
            break;
        }
    }

    if((TRUE == found_free_conn) ||
       (TRUE == found_already_owned_conn)
      )
    {
        *out_conn_indx = free_conn_indx;
        ret_status = DP_API_STATUS_OK;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetDBConn
 *  Description   : This function tries to get one database connection. First
 *                  we try to get the database connection is free or already
 *                  owned by this client. If no db connection that is created
 *                  before can be reused, then connection is created freshly.
 *  Parameters    :[in]session_info - database session info
 *                 [in]requesting_client - client which is making this request
 *                 [out]out_db_conn_info - database connection allotted
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to assign/allocate db conn
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS GetDBConn(DBO_CONNMGR_DB_SESSION   *session_info,
                               DBO_CONNMGR_DB_CLIENT    requesting_client,
                               DBO_CONNMGR_DB_CONN      **out_db_conn_info
                              )
{
    int                 sqlite_status = SQLITE_ERROR;
    ULONG               conn_indx = 0U;
    SYSTEM_STATUS       ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_DB_CONN *db_conn_info = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    ret_status = GetFreeDBConnSlot(session_info->db_conn_info,
                                   requesting_client,
                                   &conn_indx
                                  );
    if(DP_API_STATUS_OK == ret_status)
    {
        db_conn_info = &(session_info->db_conn_info[conn_indx]);
        DBO_LOG_INFO2(("db_conn_info->db_context = 0x%X", db_conn_info->db_context));

        if(NULL == db_conn_info->db_context)
        {
            sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2((const char *)session_info->db_name,
                                            &(db_conn_info->db_context),
                                            SQLITE_OPEN_READWRITE,
                                            (const char *)DP_DB_VFX_IDENTIFIER
                                           );
            if(SQLITE_OK != sqlite_status)
            {
                ret_status = DP_API_STATUS_NOT_OK;
                DBO_LOG_ERROR(("sqlite3_open_v2 failed, db_name = %s, sqlite_status = %u",
                               session_info->db_name, sqlite_status));
            }
        }

        if(DP_API_STATUS_OK == ret_status)
        {
            db_conn_info->owning_client = requesting_client;
            *out_db_conn_info = db_conn_info;
            DBO_LOG_INFO1(("db_context = 0x%X is assigned for client = %u",
                           db_conn_info->db_context, requesting_client));
        }
    }
    else
    {
        DBO_LOG_ERROR(("GetFreeDBConnSlot failed, status = 0x%X", ret_status));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetWritePrepStmt
 *  Description   : This function allocates one free/reusable prepare statement
 *                  of type stmt_type on a particular database connection.
 *                  We try to reuse a statement that was created earlier and not
 *                  in use now, otherwise will create it freshly.
 *  Parameters    : [in]db_conn_info - database connection to which this prep
 *                      stmt to be associated
 *                  [in]stmt_type - prep stmt type
 *                  [out]out_write_prep_stmt - allocated write prep stmt
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to allocate write prep stmt
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS GetWritePrepStmt(DBO_CONNMGR_DB_CONN   *db_conn_info,
                                      DBO_CONNMGR_STMT_TYPE stmt_type,
                                      DBO_CONNMGR_PREP_STMT **out_write_prep_stmt
                                     )
{
    int                     sqlite_status = SQLITE_ERROR;
    ULONG                   stmt_indx = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_PREP_STMT   *write_prep_stmt = NULL;
    DBO_CONNMGR_STMT_REQUEST  stmt_req = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    stmt_req.stmt_type = stmt_type;

    ret_status = GetFreePrepStmtSlot(&stmt_req,
                                     db_conn_info->write_prep_stmts,
                                     DBO_CONNMGR_MAX_WRITE_PREP_STMTS_PER_CONN,
                                     &stmt_indx
                                    );
    if(DP_API_STATUS_OK == ret_status)
    {
        write_prep_stmt = &(db_conn_info->write_prep_stmts[stmt_indx]);

        if(NULL == write_prep_stmt->stmt_hndl)
        {
            sqlite_status = DP_SQLITE3_PREPARE_V2(db_conn_info->db_context,
                                               (const char *)dbo_connmgr_prep_stmts[stmt_type],
                                               -1,
                                               &(write_prep_stmt->stmt_hndl),
                                               NULL
                                              );
            if(SQLITE_OK != sqlite_status)
            {
                ret_status = DP_API_STATUS_NOT_OK;
                DBO_LOG_ERROR(("sqlite3_prepare_v2 failed, db_context = 0x%X, "
                               "stmt = %s, sqlite_status = %u",
                               db_conn_info->db_context, dbo_connmgr_prep_stmts[stmt_type],
                               sqlite_status));
            }
        }

        if(DP_API_STATUS_OK == ret_status)
        {
            write_prep_stmt->in_use = TRUE;
            write_prep_stmt->stmt_type = stmt_type;
            *out_write_prep_stmt = write_prep_stmt;
            db_conn_info->num_write_prep_stmts++;
        }
    }
    else
    {
        DBO_LOG_ERROR(("GetFreePrepStmtSlot failed, status = 0x%X", ret_status));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : GetReadPrepStmt
 *  Description   : This function allocates one free/reusable prepare statement
 *                  of type stmt_type on a particular database connection.
 *                  We try to reuse a statement that was created earlier and not
 *                  in use now, otherwise will create it freshly.
 *  Parameters    : [in]db_conn_info - database connection to which this prep
 *                      stmt to be associated
 *                  [in]stmt_req - read stmt request details
 *                  [in]db_type - [SEARCH|AUTOCOMPLETE]
 *                  [out]out_read_prep_stmt - allocated read prep stmt
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to allocate read prep stmt
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS GetReadPrepStmt(DBO_CONNMGR_DB_CONN   *db_conn_info,
                                     DBO_CONNMGR_STMT_REQUEST   *stmt_req,
                                     DBO_CONNMGR_PREP_STMT  **out_read_prep_stmt,
                                     ULONG  db_type)
{
    int                     sqlite_status = SQLITE_ERROR;
    ULONG                   stmt_indx = 0U;
    USHORT                  indx = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_PREP_STMT   *read_prep_stmt = NULL;
    const char *sql_query = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    ret_status = GetFreePrepStmtSlot(stmt_req,
                                    db_conn_info->read_prep_stmts,
                                     DBO_CONNMGR_MAX_READ_PREP_STMTS_PER_CONN,
                                     &stmt_indx
                                    );
    if(DP_API_STATUS_OK == ret_status)
    {
        read_prep_stmt = &(db_conn_info->read_prep_stmts[stmt_indx]);

        if(NULL == read_prep_stmt->stmt_hndl)
        {
/*
 *.If stmt_type set from the application is DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS_BY_CRITERIA , SQL query
 *.will be framed dynamically based on the sort_criteria set from the application.
 *.Otherwise predefined static query defined inside dp_db_search.h will be used.
*/
            if(DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS_BY_CRITERIA  == stmt_req->stmt_type)
            {
                sql_query = DP_Malloc(MAX_GSA_AGGREGATION_SQL_QUERY_LENGTH);
                if (NULL != sql_query)
                {
                    PrepareSqlDynamicQuery(stmt_req,db_type,sql_query);
                    read_prep_stmt->sort_criteria = stmt_req->sort_criteria;
                    read_prep_stmt->is_direction_backward = stmt_req->is_direction_backward;
                    sqlite_status = DP_SQLITE3_PREPARE_V2(db_conn_info->db_context,
                                               (const char *)sql_query,
                                               -1,
                                               &(read_prep_stmt->stmt_hndl),
                                               NULL
                                              );
                    DP_Free(sql_query);
                }
                else
                {
                    DBO_LOG_ERROR(("memory allocation  failed"));
                    ret_status = DP_API_STATUS_NOT_OK;
                }
            }
            else
            {
                sqlite_status = DP_SQLITE3_PREPARE_V2(db_conn_info->db_context,
                                               (const char *)dbo_connmgr_prep_stmts[stmt_req->stmt_type],
                                               -1,
                                               &(read_prep_stmt->stmt_hndl),
                                               NULL
                                              );
            }
            if(SQLITE_OK != sqlite_status)
            {
                ret_status = DP_API_STATUS_NOT_OK;
                DBO_LOG_ERROR(("sqlite3_prepare_v2 failed, db_context = 0x%X, sqlite_status = %u",
                               db_conn_info->db_context,sqlite_status));
            }
        }

        if(DP_API_STATUS_OK == ret_status)
        {
            read_prep_stmt->in_use = TRUE;
            read_prep_stmt->stmt_type = stmt_req->stmt_type;
            *out_read_prep_stmt = read_prep_stmt;
            db_conn_info->num_read_prep_stmts++;
        }
    }
    else
    {
        DBO_LOG_ERROR(("GetFreePrepStmtSlot failed, status = 0x%X", ret_status));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : FindDBConnByWritePrepStmtHndl
 *  Description   : This function iterates through all the database connections
 *                  to find out the database connection to which given write
 *                  statement handle is assocated to.
 *  Parameters    : [in]session_info - database session info
 *                  [in]write_stmt_hndl - write prep stmt hndl to look for
 *                  [out]out_db_conn_info - db connection to which given
 *                       write_stmt_hndl associated to
 *                  [out]out_write_prep_stmt - prepared statement session
 *                       from which write_stmt_hndl allocated
 *  Changes       :
 *  Returns       : TRUE - if able to findout the database connection
 *                  FALSE - otherwise
 *
 ******************************************************************************/
static BOOLEAN FindDBConnByWritePrepStmtHndl(
                                DBO_CONNMGR_DB_SESSION  *session_info,
                                sqlite3_stmt            *write_stmt_hndl,
                                DBO_CONNMGR_DB_CONN     **out_db_conn_info,
                                DBO_CONNMGR_PREP_STMT   **out_write_prep_stmt
                               )
{
    ULONG               conn_indx = 0U;
    ULONG               stmt_indx = 0U;
    BOOLEAN             found_stmt_hndl = FALSE;
    DBO_CONNMGR_DB_CONN *db_conn_info = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    while((conn_indx < DBO_CONNMGR_MAX_CONNS_PER_DB) &&
          (FALSE == found_stmt_hndl)
         )
    {
        db_conn_info = &(session_info->db_conn_info[conn_indx]);

        if(0U != db_conn_info->num_write_prep_stmts)
        {
            for(stmt_indx = 0U; stmt_indx < DBO_CONNMGR_MAX_WRITE_PREP_STMTS_PER_CONN; ++stmt_indx)
            {
                if(write_stmt_hndl == db_conn_info->write_prep_stmts[stmt_indx].stmt_hndl)
                {
                    found_stmt_hndl = TRUE;
                    *out_db_conn_info = db_conn_info;
                    *out_write_prep_stmt = &(db_conn_info->write_prep_stmts[stmt_indx]);

                    DBO_LOG_INFO1(("Found write stmt_handle = 0x%X, db_context = 0x%X, "
                                   "stmt_indx = %u", write_stmt_hndl,
                                   db_conn_info->db_context, stmt_indx));
                    break;
                }
            }
        }

        ++conn_indx;
    }

    DBO_LOG_FN_EXIT(found_stmt_hndl);
    return found_stmt_hndl;
}


/*******************************************************************************
 *
 *  Function Name : FindDBConnByReadPrepStmtHndl
 *  Description   : This function iterates through all the database connections
 *                  to find out the database connection to which given read
 *                  statement handle is assocated to.
 *  Parameters    : [in]session_info - database session info
 *                  [in]read_stmt_hndl - read prep stmt hndl to look for
 *                  [out]out_db_conn_info - db connection to which given
 *                       read_stmt_hndl associated to
 *                  [out]out_read_prep_stmt - prepared statement session
 *                       from which read_stmt_hndl allocated
 *  Changes       :
 *  Returns       : TRUE - if able to findout the database connection
 *                  FALSE - otherwise
 *
 ******************************************************************************/
static BOOLEAN FindDBConnByReadPrepStmtHndl(
                                    DBO_CONNMGR_DB_SESSION  *session_info,
                                    sqlite3_stmt            *read_stmt_hndl,
                                    DBO_CONNMGR_DB_CONN     **out_db_conn_info,
                                    DBO_CONNMGR_PREP_STMT   **out_read_prep_stmt
                                   )
{
    ULONG               conn_indx = 0U;
    ULONG               stmt_indx = 0U;
    BOOLEAN             found_stmt_hndl = FALSE;
    DBO_CONNMGR_DB_CONN *db_conn_info = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    while((conn_indx < DBO_CONNMGR_MAX_CONNS_PER_DB) &&
          (FALSE == found_stmt_hndl)
         )
    {
        db_conn_info = &(session_info->db_conn_info[conn_indx]);

        for(stmt_indx = 0U; stmt_indx < DBO_CONNMGR_MAX_READ_PREP_STMTS_PER_CONN; ++stmt_indx)
        {
            if(read_stmt_hndl == db_conn_info->read_prep_stmts[stmt_indx].stmt_hndl)
            {
                found_stmt_hndl = TRUE;
                *out_db_conn_info = db_conn_info;
                *out_read_prep_stmt = &(db_conn_info->read_prep_stmts[stmt_indx]);

                DBO_LOG_INFO1(("Found read stmt_handle = 0x%X, db_context = 0x%X, "
                               "stmt_indx = %u", read_stmt_hndl,
                               db_conn_info->db_context, stmt_indx));
                break;
            }
        }

        ++conn_indx;
    }

    DBO_LOG_FN_EXIT(found_stmt_hndl);
    return found_stmt_hndl;
}


/*******************************************************************************
 *
 *  Function Name : CloseAllPrepStmts
 *  Description   : This function finalizes all the prepared statements associated
 *                  to a particular database connection.
 *  Parameters    : [in]prep_stmt - list of prepared statements
 *                  [in]max_prep_stmts - number of prepared statements in list
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to close all prep stmts
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS CloseAllPrepStmts(DBO_CONNMGR_PREP_STMT    *prep_stmt,
                                       ULONG                    max_prep_stmts
                                       )
{
    ULONG           stmt_indx = 0U;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    for(stmt_indx = 0U; stmt_indx < max_prep_stmts; ++stmt_indx)
    {
        if(NULL != prep_stmt[stmt_indx].stmt_hndl)
        {
            DP_SQLITE3_FINALIZE(prep_stmt[stmt_indx].stmt_hndl);
            prep_stmt[stmt_indx].stmt_hndl = NULL;
            DBO_LOG_INFO1(("Finalized the prep stmt_hndl = 0x%X",
                           prep_stmt[stmt_indx].stmt_hndl));
        }
        ret_status = DP_API_STATUS_OK;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CloseAllDBConns
 *  Description   : This function closes all the database connections opened
 *                  on particular database file and finalizes all the read/write
 *                  statements associated with the db connections.
 *  Parameters    : [in]db_conn_info - list of db connections on single database
 *                  file.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to close all database connections
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS CloseAllDBConns(DBO_CONNMGR_DB_CONN    *db_conn_info)
{
    ULONG           conn_indx = 0U;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    for(conn_indx = 0U; conn_indx < DBO_CONNMGR_MAX_CONNS_PER_DB; ++conn_indx)
    {
        CloseAllPrepStmts(db_conn_info[conn_indx].write_prep_stmts,
                          DBO_CONNMGR_MAX_WRITE_PREP_STMTS_PER_CONN
                         );

        CloseAllPrepStmts(db_conn_info[conn_indx].read_prep_stmts,
                          DBO_CONNMGR_MAX_READ_PREP_STMTS_PER_CONN
                         );

        if(NULL != db_conn_info[conn_indx].db_context)
        {
            sqlite3_close(db_conn_info[conn_indx].db_context);
            db_conn_info[conn_indx].db_context = NULL;

            DBO_LOG_INFO1(("closed the db_context = 0x%X",
                           db_conn_info[conn_indx].db_context));
        }

        memset(&(db_conn_info[conn_indx]), 0x0, sizeof(DBO_CONNMGR_DB_CONN));
        ret_status = DP_API_STATUS_OK;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS DBOAcquireDBAccess(DBC_DB_ACCESS_TYPE access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);

    if ((access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
             (access_type >= DBC_DB_ACCESS_TYPE_LAST))
    {
        DBO_LOG_ERROR(("access_type: %d is invalid",
            access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_READ:
                break;

            case DBC_DB_ACCESS_TYPE_WRITE:
                if (0 != sem_wait(&f_dbo_write_access_semaphore))
                {
                    DBO_LOG_FATAL(("sem_wait(write) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                DBO_LOG_FATAL(("Invalid access_type: %d", access_type));
                break;
        }
    }

    return (return_status);
}

static SYSTEM_STATUS DBOReleaseDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);

    if ((access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
             (access_type >= DBC_DB_ACCESS_TYPE_LAST))
    {
        DBO_LOG_ERROR(("access_type: %d is invalid", access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_READ:
                break;

            case DBC_DB_ACCESS_TYPE_WRITE:
                if (0 != sem_post(&f_dbo_write_access_semaphore))
                {
                    DBO_LOG_FATAL(("sem_post(write) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                DBO_LOG_FATAL(("Invalid access_type: %d", access_type));
                break;
        }
    }

    return (return_status);
}

SYSTEM_STATUS DBO_CONNMGR_Init(void)
{
    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    if (0 != sem_init(&f_dbo_write_access_semaphore, 0, 1))
    {
        DBO_LOG_FATAL(("sem_init(write) failed"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    return return_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_CONNMGR_GetFreeDBSession
 *  Description   : This function gets one free db session of type db_type.
 *                  First this function tries to allocate already created db
 *                  which is not assigned to anyother session. If no reusable
 *                  session is found, DB of type db_type will be freshly created
 *                  and all the tables will be created upfront.
 *  Parameters    : [in]db_type - type of database to be allocated
 *                  [out]connmgr_hndl - unique handle assigned, to be supplied
 *                  for subsquent APIs.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to allocate session.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CONNMGR_GetFreeDBSession(DBO_CONNMGR_DB_TYPE  db_type,
                                           DBO_CONNMGR_HNDL     *connmgr_hndl
                                          )
{
    ULONG                   session_indx = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_DB_SESSION  *session_info = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    if((DBO_CONNMGR_IS_DBTYPE_VALID(db_type)) &&
       (NULL != connmgr_hndl)
      )
    {
        ret_status = GetFreeDBSessionSlot(db_type,
                                          &session_indx
                                         );
        if(DP_API_STATUS_OK == ret_status)
        {
            session_info = &(dbo_connmgr_sessions_info.db_session_pool[session_indx]);

            DBO_LOG_INFO2(("session_info->db_conn_info[0].db_context = 0x%X",
                           session_info->db_conn_info[0].db_context));

            if(NULL == session_info->db_conn_info[0].db_context)
            {
                sprintf((char *)session_info->db_name, "%s%s_%lu%s",
                        DP_DB_FOLDER_PATH, dbo_connmgr_db_names[db_type],
                        session_indx, DP_DB_EXTENSION);

                ret_status = CreateNewDB(session_info->db_name,
                                         db_type,
                                         (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                                         &(session_info->db_conn_info[0].db_context)
                                        );
                if(DP_API_STATUS_OK != ret_status)
                {
                    DBO_LOG_ERROR(("CreateNewDB failed, status = 0x%X, db_type = %u",
                                   ret_status, db_type));
                }
            }

            if(DP_API_STATUS_OK == ret_status)
            {
                session_info->in_use = TRUE;
                session_info->db_type = db_type;
                dbo_connmgr_sessions_info.next_free_slot[db_type] = session_indx + 1;

                *connmgr_hndl = (DBO_CONNMGR_HNDL)(DBO_CONNMGR_INDX_TO_HANDLE(session_indx));

                /* Flush the un-used heap memory for this DB. Ignore the return status. */
                sqlite3_db_release_memory(session_info->db_conn_info[0].db_context);

                DBO_LOG_INFO1(("connmgr_hndl = 0x%X is assigned for db_type = %u",
                               *connmgr_hndl, db_type));
            }
        }
        else
        {
            DBO_LOG_ERROR(("GetFreeDBSessionSlot failed, status = 0x%X", ret_status));
        }
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CONNMGR_ReleaseDBSession
 *  Description   : This function releases the database session that is acquired
 *                  from DBO_CONNMGR_GetFreeDBSession(). Please note that this
 *                  will not delete the database file created and doesn't finalize
 *                  the database statements, contexts created. This just marks
 *                  the session as free so that if any new request for same
 *                  db_type comes this session will be reused. If any read/write
 *                  statements are open, this call will fail. So caller should
 *                  make sure to release all write/read prep statements.
 *  Parameters    : [in]connmgr_hndl - connmgr handle to release
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to release the session
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CONNMGR_ReleaseDBSession(DBO_CONNMGR_HNDL connmgr_hndl)
{
    int l_index = 0;
    int                     sqlite_status = SQLITE_ERROR;
    BOOLEAN                 any_conn_active = FALSE;
    ULONG                   session_indx = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_DB_SESSION  *session_info = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_indx = DBO_CONNMGR_HANDLE_TO_INDEX(connmgr_hndl);

    if(DBO_CONNMGR_IS_SESSION_INDX_VALID(session_indx))
    {
        session_info = &(dbo_connmgr_sessions_info.db_session_pool[session_indx]);

        any_conn_active = AnyDBConnActive(session_info->db_conn_info);
        if(FALSE == any_conn_active)
        {
            /* */
            for (l_index = 0; l_index < DBO_CONNMGR_MAX_CONNS_PER_DB; l_index++)
            {
                if (session_info->db_conn_info[l_index].db_context != NULL)
                {
                    sqlite_status = sqlite3_exec(session_info->db_conn_info[l_index].db_context,
                                                 "VACUUM;",
                                                 NULL,
                                                 NULL,
                                                 NULL);
                    if (sqlite_status != SQLITE_OK)
                    {
                        DBO_LOG_ERROR(("VACUUM; failed on , "
                                       "connmgr_hndl = 0x%X", connmgr_hndl));
                    }
                }
            }
            session_info->in_use = FALSE;
            ret_status = DP_API_STATUS_OK;
            DBO_LOG_INFO1(("Succesfully released DB session, connmgr_hndl = 0x%X",
                           connmgr_hndl));
        }
        else
        {
            DBO_LOG_ERROR(("Can't release DB session as few DB connections active, "
                           "connmgr_hndl = 0x%X", connmgr_hndl));
        }
    }
    else
    {
        DBO_LOG_ERROR(("Invalid connmgr_hndl = 0x%X passed", connmgr_hndl));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CONNMGR_CloseDBSession
 *  Description   : This function closes the database session that is acquired
 *                  from DBO_CONNMGR_GetFreeDBSession(). Please note that this
 *                  will delete the database file created and finalizes all
 *                  the database statements, contexts created. This API is exposed
 *                  for completeness, caller has no need of using this API
 *                  at present. Please also refer DBO_CONNMGR_ReleaseDBSession().
 *                  If any read/write statements are open, this call will fail.
 *                  So caller should make sure to release all write/read prep
 *                  statements.
 *  Parameters    : [in]connmgr_hndl - connmgr handle to close
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to close the session
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CONNMGR_CloseDBSession(DBO_CONNMGR_HNDL   connmgr_hndl)
{
    ULONG                   session_indx = 0U;
    BOOLEAN                 any_conn_active = FALSE;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_DB_SESSION  *session_info = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_indx = DBO_CONNMGR_HANDLE_TO_INDEX(connmgr_hndl);

    if(DBO_CONNMGR_IS_SESSION_INDX_VALID(session_indx))
    {
        session_info = &(dbo_connmgr_sessions_info.db_session_pool[session_indx]);

        any_conn_active = AnyDBConnActive(session_info->db_conn_info);
        if(FALSE == any_conn_active)
        {
            session_info->in_use = FALSE;
            CloseAllDBConns(session_info->db_conn_info);
            remove((const char *)session_info->db_name);

            memset(session_info, 0x0, sizeof(DBO_CONNMGR_DB_SESSION));
        }
        else
        {
            DBO_LOG_ERROR(("Can't release DB session as few DB connections active, "
                           "connmgr_hndl = %u", connmgr_hndl));
        }
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CONNMGR_GetWritePrepStmt
 *  Description   : This function gets the prepared sql statement of type
 *                  stmt_type. At present we are limiting the number of active
 *                  write connections to 1. Based on requesting client we try to
 *                  create new database connection or reuse the database
 *                  connection that is already owned by this client. Once the db
 *                  connection is available then we try to reuse the prepared
 *                  statement if created any on the same database connection
 *                  before or create new the prepared statement altogether.
 *  Parameters    : [in]connmgr_hndl - connmgr handle
 *  Changes       : [in]requesting_client - client making this request
 *                  [in]stmt_type - prepared statement type
 *                  [out]db_connext - db_context that is used to create the
 *                       prepared statement write_stmt_hndl
 *                  [out]write_stmt_hndl - prepare statement handle
 *  Returns       : DP_API_STATUS_OK - if able to allocate one write statement
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CONNMGR_GetWritePrepStmt(
                                DBO_CONNMGR_HNDL        connmgr_hndl,
                                DBO_CONNMGR_DB_CLIENT   requesting_client,
                                DBO_CONNMGR_STMT_TYPE   stmt_type,
                                sqlite3                 **db_context,
                                sqlite3_stmt            **write_stmt_hndl
                               )
{
    ULONG                   session_indx = 0U;
    BOOLEAN                 any_active_conn = FALSE;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_DB_CONN     *db_conn_info = NULL;
    DBO_CONNMGR_PREP_STMT   *write_prep_stmt = NULL;
    DBO_CONNMGR_DB_SESSION  *session_info = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_indx = DBO_CONNMGR_HANDLE_TO_INDEX(connmgr_hndl);

    if((DBO_CONNMGR_IS_SESSION_INDX_VALID(session_indx)) &&
       (DBO_CONNMGR_IS_STMT_TYPE_VALID(stmt_type)) &&
       (DBO_CONNMGR_IS_DB_CLIENT_VALID(requesting_client)) &&
       (NULL != write_stmt_hndl) && (NULL != db_context)
      )
    {
        /* Ondemand search DB being protected from two simultaneous writing
         *
         * It will be released in DBO_CONNMGR_ReleaseWritePrepStmt
         */
        if(DP_API_STATUS_OK != DBOAcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE))
        {
            DBO_LOG_FATAL(("sem_wait(write) failed"));
            return ret_status;
        }

        session_info = &(dbo_connmgr_sessions_info.db_session_pool[session_indx]);

        any_active_conn = AnyActiveWriteConns(session_info->db_conn_info);
        if(FALSE == any_active_conn)
        {
            ret_status = GetDBConn(session_info,
                                   requesting_client,
                                   &db_conn_info
                                  );
            if(DP_API_STATUS_OK == ret_status)
            {
                ret_status = GetWritePrepStmt(db_conn_info,
                                              stmt_type,
                                              &write_prep_stmt
                                             );
                if(DP_API_STATUS_OK == ret_status)
                {
                    *db_context = db_conn_info->db_context;
                    *write_stmt_hndl = write_prep_stmt->stmt_hndl;

                    DBO_LOG_INFO1(("stmt_type = %u, stmt_hndl = 0x%X associated with "
                                   " db_context = 0x%X, connmgr_hndl = 0x%X, client = %u",
                                   stmt_type, *write_stmt_hndl, *db_context,
                                   connmgr_hndl, requesting_client));
                }
                else
                {
                    /* TODO: relase the DB conn acquired through GetDBConn() */
                    DBO_LOG_ERROR(("GetWritePrepStmt failed, status = 0x%X, stmt_type = %u, "
                                   "connmgr_hndl = 0x%X, client = %u",
                                   ret_status, stmt_type, connmgr_hndl, requesting_client));
                }
            }
            else
            {
                DBO_LOG_ERROR(("GetDBConn failed, connmgr_hndl = 0x%X, stmt_type = %u, "
                               "requesting_client = %u, status = 0x%X",
                               connmgr_hndl, stmt_type, requesting_client, ret_status));
            }
        }
        else
        {
            /* TODO: Block on semaphore untill write connection is released */
            DBO_LOG_ERROR(("One Write connection is active so can't allocate new one, "
                           "connmgr_hndl = 0x%X, stmt_type = %u, requesting_client = %u",
                           connmgr_hndl, stmt_type, requesting_client));
        }
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_CONNMGR_ReleaseWritePrepStmt
 *  Description   : This function releases the write prepared statement that is
 *                  acquired through DBO_CONNMGR_GetWritePrepStmt(). Please note
 *                  that this statement is not finalized and will be marked as
 *                  free for reuse. If there are no read/write prep statements
 *                  active on database connection to which this prepared statement
 *                  attached, then database connection also will be marked as
 *                  free so that other modules/task can reuse the connection.
 *  Parameters    : [in]connmgr_hndl - connection manager handle
 *                  [in]write_stmt_hndl - write stmt hndl to be released
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to release the prep stmt
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CONNMGR_ReleaseWritePrepStmt(DBO_CONNMGR_HNDL connmgr_hndl,
                                               sqlite3_stmt     *write_stmt_hndl
                                              )
{
    ULONG                   session_indx = 0U;
    BOOLEAN                 found_stmt_hndl = FALSE;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_DB_CONN     *db_conn_info = NULL;
    DBO_CONNMGR_PREP_STMT   *write_prep_stmt = NULL;
    DBO_CONNMGR_DB_SESSION  *session_info = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_indx = DBO_CONNMGR_HANDLE_TO_INDEX(connmgr_hndl);

    if((DBO_CONNMGR_IS_SESSION_INDX_VALID(session_indx)) &&
       (NULL != write_stmt_hndl)
      )
    {
        session_info = &(dbo_connmgr_sessions_info.db_session_pool[session_indx]);

        found_stmt_hndl = FindDBConnByWritePrepStmtHndl(session_info,
                                                        write_stmt_hndl,
                                                        &db_conn_info,
                                                        &write_prep_stmt
                                                       );
        if(TRUE == found_stmt_hndl)
        {
            write_prep_stmt->in_use = FALSE;

            DBO_LOG_INFO2(("db_context = 0x%X, num_read_prep_stmts = %u, "
                           "num_read_prep_stmts = %u", db_conn_info->db_context,
                           db_conn_info->num_read_prep_stmts,
                           db_conn_info->num_write_prep_stmts));

            if(0 < db_conn_info->num_write_prep_stmts)
            {
                db_conn_info->num_write_prep_stmts--;
            }

            if((0U == db_conn_info->num_read_prep_stmts) &&
               (0U == db_conn_info->num_write_prep_stmts)
              )
            {
                db_conn_info->owning_client = DBO_CONNMGR_DB_CLIENT_UNDEF;
            }

            ret_status = DP_API_STATUS_OK;
            DBO_LOG_INFO1(("Prep write stmt = 0x%X released, connmgr_hndl = 0x%X",
                           write_stmt_hndl, connmgr_hndl));
        }
        else
        {
            DBO_LOG_ERROR(("FindDBConnByWritePrepStmtHndl failed, stmt_hndl = 0x%X, "
                           "connmgr_hndl = 0x%X", write_stmt_hndl, connmgr_hndl));
        }
    }

    /* Ondemand search DB is protected from two simultaneous writing.
     *
     * DB acess aquired from DBO_CONNMGR_GetWritePrepStmt will be released here.
     */
    DBOReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_CONNMGR_GetReadPrepStmt
 *  Description   : This function gets the prepared sql statement of type
 *                  stmt_type. Based on requesting client we try to create new
 *                  database connection or reuse the database connection that is
 *                  already owned by this client. Once the db connection is
 *                  available then we try to reuse the prepared statement if
 *                  created any on the same database connection before or create
 *                  new the prepared statement altogether.
 *  Parameters    : [in]connmgr_hndl - connmgr handle
 *  Changes       : [in]DBO_CONNMGR_DB_CLIENT - requesting module
 *                  [in]stmt_type - prepared statement type
 *                  [out]db_connext - db_context that is used to create the
 *                       prepared statement read_stmt_hndl
 *                  [out]read_stmt_hndl - prepare statement handle
 *  Returns       : DP_API_STATUS_OK - if able to allocate one read statement
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CONNMGR_GetReadPrepStmt(
                                    DBO_CONNMGR_HNDL        connmgr_hndl,
                                    DBO_CONNMGR_DB_CLIENT   requesting_client,
                                    DBO_CONNMGR_STMT_REQUEST     *stmt_req,
                                    sqlite3                 **db_context,
                                    sqlite3_stmt            **read_stmt_hndl
                                   )
{
    ULONG                   session_indx = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_DB_CONN     *db_conn_info = NULL;
    DBO_CONNMGR_PREP_STMT   *read_prep_stmt = NULL;
    DBO_CONNMGR_DB_SESSION  *session_info = NULL;
    ULONG                   db_type = 0U;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_indx = DBO_CONNMGR_HANDLE_TO_INDEX(connmgr_hndl);

    if((DBO_CONNMGR_IS_SESSION_INDX_VALID(session_indx)) &&
       (DBO_CONNMGR_IS_STMT_TYPE_VALID(stmt_req->stmt_type)) &&
       (DBO_CONNMGR_IS_DB_CLIENT_VALID(requesting_client)) &&
       (NULL != read_stmt_hndl)
      )
    {
        session_info = &(dbo_connmgr_sessions_info.db_session_pool[session_indx]);
        db_type = session_info->db_type;
        ret_status = GetDBConn(session_info,
                               requesting_client,
                               &db_conn_info
                              );
        if(DP_API_STATUS_OK == ret_status)
        {
            ret_status = GetReadPrepStmt(db_conn_info,
                                         stmt_req,
                                         &read_prep_stmt,
                                         db_type
                                        );
            if(DP_API_STATUS_OK == ret_status)
            {
                *db_context = db_conn_info->db_context;
                *read_stmt_hndl = read_prep_stmt->stmt_hndl;
                DBO_LOG_INFO1(("stmt_type = %u, stmt_hndl = 0x%X associated with "
                               " db_context = 0x%X, connmgr_hndl = 0x%X, client = %u",
                               stmt_req->stmt_type, *read_stmt_hndl, *db_context,
                               connmgr_hndl, requesting_client));
            }
            else
            {
                /* TODO: relase the DB conn acquired through GetDBConn() */
                DBO_LOG_ERROR(("GetReadPrepStmt failed, status = 0x%X, stmt_type = %u, "
                               "connmgr_hndl = 0x%X, client = %u",
                               ret_status, stmt_req->stmt_type, connmgr_hndl, requesting_client));
            }
        }
        else
        {
            DBO_LOG_ERROR(("GetDBConn failed, connmgr_hndl = 0x%X, stmt_type = %u, "
                           "requesting_client = %u, status = 0x%X",
                           connmgr_hndl, stmt_req->stmt_type, requesting_client, ret_status));
        }
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CONNMGR_ReleaseReadPrepStmt
 *  Description   : This function releases the read prepared statement that is
 *                  acquired through DBO_CONNMGR_GetReadPrepStmt(). Please note
 *                  that this statement is not finalized and will be marked as
 *                  free for reuse. If there are no read/write prep statements
 *                  active on database connection to which this prepared statement
 *                  attached, then database connection also will be marked as
 *                  free so that other modules/task can reuse the connection.
 *  Parameters    : [in]connmgr_hndl - connection manager handle
 *                  [in]read_stmt_hndl - read stmt hndl to be released
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to release the prep stmt
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CONNMGR_ReleaseReadPrepStmt(DBO_CONNMGR_HNDL  connmgr_hndl,
                                              sqlite3_stmt      *read_stmt_hndl
                                             )
{
    ULONG                   session_indx = 0U;
    BOOLEAN                 found_stmt_hndl = FALSE;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_DB_CONN     *db_conn_info = NULL;
    DBO_CONNMGR_PREP_STMT   *read_prep_stmt = NULL;
    DBO_CONNMGR_DB_SESSION  *session_info = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_indx = DBO_CONNMGR_HANDLE_TO_INDEX(connmgr_hndl);

    if((DBO_CONNMGR_IS_SESSION_INDX_VALID(session_indx)) &&
       (NULL != read_stmt_hndl)
      )
    {
        session_info = &(dbo_connmgr_sessions_info.db_session_pool[session_indx]);

        found_stmt_hndl = FindDBConnByReadPrepStmtHndl(session_info,
                                                       read_stmt_hndl,
                                                       &db_conn_info,
                                                       &read_prep_stmt
                                                      );
        if(TRUE == found_stmt_hndl)
        {
            read_prep_stmt->in_use = FALSE;

            DBO_LOG_INFO2(("db_context = 0x%X, num_read_prep_stmts = %u, "
                           "num_read_prep_stmts = %u", db_conn_info->db_context,
                           db_conn_info->num_read_prep_stmts,
                           db_conn_info->num_write_prep_stmts));

            if(0 < db_conn_info->num_read_prep_stmts)
            {
                db_conn_info->num_read_prep_stmts--;
            }

            if((0U == db_conn_info->num_read_prep_stmts) &&
               (0U == db_conn_info->num_write_prep_stmts)
              )
            {
                db_conn_info->owning_client = DBO_CONNMGR_DB_CLIENT_UNDEF;
            }

            ret_status = DP_API_STATUS_OK;
            DBO_LOG_INFO1(("stmt_hndl = 0x%X released, connmgr_hndl = 0x%X",
                           read_stmt_hndl, connmgr_hndl));
        }
        else
        {
            DBO_LOG_ERROR(("FindDBConnByReadPrepStmtHndl failed, stmt_hndl = 0x%X, "
                           "connmgr_hndl = 0x%X", read_stmt_hndl, connmgr_hndl));
        }
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

