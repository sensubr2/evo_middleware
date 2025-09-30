
/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_db_conn_pool.h
 *  \brief Interfaces for On Demand Database Manager module.
 *
 *  On Demand DB Connection Manager - This module takes care of creating
 *  temporary DBs required for temporay DBs and handles DB connections.
 *  \author Nagarjuna Emani
 *  \see dbo_db_conn_pool.c
 *
 */
#ifndef _DBO_DB_CONN_POOL_H_
#define _DBO_DB_CONN_POOL_H_

/**
 * defines and enumerations
 */
/* Invalid connection manager handle */
#define DBO_CONNMGR_INVALID_CONN_HNDL                   (0)

#define EXPAND_MAP_AS_DB_TYPE(type, name, stmts)        type
#define EXPAND_MAP_AS_DB_NAME(type, name, stmts)        name
#define EXPAND_MAP_AS_CREATE_STMTS(type, name, stmts)   stmts
#define EXPAND_MAP_AS_PREP_STMT_TYPE(type, stmt)        type
#define EXPAND_MAP_AS_PREP_SQL_STMT(type, stmt)         stmt

/* map of DB types, their names and table schemas */
#define DBO_CONNMGR_DB_NAMES_MAP(ENTRY)     \
    ENTRY(DBO_CONNMGR_DB_TYPE_UNDEF, NULL, NULL), \
    ENTRY(DBO_CONNMGR_DB_TYPE_GLOBALSEARCH, (UBYTE *)DP_DB_GLOBALSEARCH_DB_NAME, dbo_connmgr_globalsearch_table_stmts), \
    ENTRY(DBO_CONNMGR_DB_TYPE_AUTOCOMPLETE, (UBYTE *)DP_DB_AUTOCOMPLETE_DB_NAME, dbo_connmgr_autocomplete_table_stmts), \
    ENTRY(DBO_CONNMGR_DB_TYPE_MAX, NULL, NULL)

/* map of read/write prep statements and their SQL statements */
#define DBO_CONNMGR_DB_PREP_STMTS_MAP(ENTRY)    \
    ENTRY(DBO_CONNMGR_STMT_TYPE_UNDEF, NULL), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_INSERT_SEARCH_RESULTS, (UBYTE *)DP_DB_SEARCH_SQL_STMT_INSERT), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS, (UBYTE *)DP_DB_GLOBALSEARCH_RETRIEVAL_QUERY), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_DELETE_SEARCH_RESULTS, (UBYTE *)DP_DB_GLOBALSEARCH_DELETE_RESULTS), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_INSERT_SUGGESTIONS, (UBYTE *)DP_DB_AUTOCOMPLETE_SQL_STMT_INSERT), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_RETRIEVE_SUGGESTIONS, (UBYTE *)DP_DB_AUTOCOMPLETE_RETRIEVAL_QUERY), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_DELETE_SUGGESTIONS, (UBYTE *)DP_DB_AUTOCOMPLETE_DELETE_ALL_SUGGESTIONS), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_INSERT_NEXTCHARS, (UBYTE *)DP_DB_NEXT_CHAR_SQL_STMT_INSERT), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_RETRIEVE_NEXTCHARS, (UBYTE *)DP_DB_AUTOCOMPLETE_NEXT_CHAR_RETRIEVAL_QUERY), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_DELETE_NEXTCHARS, (UBYTE *)DP_DB_AUTOCOMPLETE_DELETE_ALL_NEXTCHARS), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS_BY_CRITERIA , (UBYTE *)NULL), \
    ENTRY(DBO_CONNMGR_STMT_TYPE_MAX, NULL)

/**
 * type of DB. Schema of the DB is considered here
 */
typedef enum _dbo_connmgr_db_type_
{
    DBO_CONNMGR_DB_NAMES_MAP(EXPAND_MAP_AS_DB_TYPE)
}DBO_CONNMGR_DB_TYPE;


/**
 * read/write prepare statement type
 */
typedef enum _dbo_connmgr_stmt_type_
{
    DBO_CONNMGR_DB_PREP_STMTS_MAP(EXPAND_MAP_AS_PREP_STMT_TYPE)
}DBO_CONNMGR_STMT_TYPE;

/**
 * Connection Manager clients. Module accessing connection manager services is
 * considered as a client. Initial idea was to have the taskId as the client.
 * But tasks having same priority gets the same taskId. hence introduced this enum.
 */
typedef enum _dbo_connmgr_db_client_
{
    DBO_CONNMGR_DB_CLIENT_UNDEF         = 0,
    DBO_CONNMGR_DB_CLIENT_APPTASK       = 1,
    DBO_CONNMGR_DB_CLIENT_ODMGR         = 2,
    DBO_CONNMGR_DB_CLIENT_CMDC_PLUGIN   = 3,
    DBO_CONNMGR_DB_CLIENT_PPVR_PLUGIN   = 4,
    DBO_CONNMGR_DB_CLIENT_PPSC_PLUGIN   = 5,
    DBO_CONNMGR_DB_CLIENT_HEPC_PLUGIN   = 6,
    DBO_CONNMGR_DB_CLIENT_MAX
}DBO_CONNMGR_DB_CLIENT;

typedef ULONG DBO_CONNMGR_HNDL;

/**
.* This strucutre is provided to compare the order criteria of the statment requested by application
.* against the order criteria of existing prepared statement.
.*/
typedef struct _DBO_CONNMGR_STMT_REQUEST
{
    GSA_SORT_CRITERIA_LIST  sort_criteria;
    DBO_CONNMGR_STMT_TYPE  stmt_type;
    USHORT  no_of_aggregated_plugins;
    BOOLEAN is_direction_backward;
}DBO_CONNMGR_STMT_REQUEST;

/**
 * externed function prototypes
 */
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
extern SYSTEM_STATUS DBO_CONNMGR_GetFreeDBSession(DBO_CONNMGR_DB_TYPE  db_type,
                                           DBO_CONNMGR_HNDL     *connmgr_hndl
                                          );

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
extern SYSTEM_STATUS DBO_CONNMGR_ReleaseDBSession(DBO_CONNMGR_HNDL connmgr_hndl);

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
extern SYSTEM_STATUS DBO_CONNMGR_CloseDBSession(DBO_CONNMGR_HNDL   connmgr_hndl);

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
extern SYSTEM_STATUS DBO_CONNMGR_GetWritePrepStmt(
                                DBO_CONNMGR_HNDL        connmgr_hndl,
                                DBO_CONNMGR_DB_CLIENT   requesting_client,
                                DBO_CONNMGR_STMT_TYPE   stmt_type,
                                sqlite3                 **db_context,
                                sqlite3_stmt            **write_stmt_hndl
                               );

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
extern SYSTEM_STATUS DBO_CONNMGR_ReleaseWritePrepStmt(DBO_CONNMGR_HNDL connmgr_hndl,
                                               sqlite3_stmt     *write_stmt_hndl
                                              );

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
 *                  [in]stmt_req - prepared statement request.
 *                  [out]db_connext - db_context that is used to create the
 *                       prepared statement read_stmt_hndl
 *                  [out]read_stmt_hndl - prepare statement handle
 *  Returns       : DP_API_STATUS_OK - if able to allocate one read statement
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_CONNMGR_GetReadPrepStmt(
                                    DBO_CONNMGR_HNDL        connmgr_hndl,
                                    DBO_CONNMGR_DB_CLIENT   requesting_client,
                                    DBO_CONNMGR_STMT_REQUEST     *stmt_req,
                                    sqlite3                 **db_context,
                                    sqlite3_stmt            **read_stmt_hndl
                                   );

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
extern SYSTEM_STATUS DBO_CONNMGR_ReleaseReadPrepStmt(DBO_CONNMGR_HNDL  connmgr_hndl,
                                              sqlite3_stmt      *read_stmt_hndl
                                             );

/*******************************************************************************
 *
 *  Function Name : DBO_CONNMGR_Init
 *  Description   : This function initializes the semaphore object SEM
 *  Parameters    :
 *  Returns       : DP_API_STATUS_OK -Upon Sucess
 *                      DP_API_STATUS_NOT_OK - otherwise
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_CONNMGR_Init(void);

#endif  /* _DBO_DB_CONN_POOL_H_ */

