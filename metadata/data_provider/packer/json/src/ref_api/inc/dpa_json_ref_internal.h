/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP
*  File Name           : dpa_json_internal.h
*  Author              : Vamsi Krishna U
*  Originated          : 25-Feb-2015
*
*  Description         : This file holds the common information which is needed
*                        in this component
******************************************************************************/
#ifndef DPA_JSON_INTERNAL_H_
#define DPA_JSON_INTERNAL_H_

#include "service_db_cfg.h"
#include "dp_internal.h"

/******************************************************************************
###############################################################################
#                             Defines                                         #
###############################################################################
******************************************************************************/

#define REF_DVB_HEX_FORMAT_SPECIFIER "dvb://%hx.%hx.%hx;%hx"

#define REF_EXTRACT_EVENT_URI(params) \
            (unsigned int)(params&0xFFFFL),\
            (unsigned int)((params>>16)&0xFFFFL),\
            (unsigned int)((params>>32)&0xFFFFL),\
            (unsigned int)((params>>48)&0xFFFFL)

#define REF_EXTRACT_CHANNEL_URI(params) \
            (unsigned int)(params&0xFFFFL),\
            (unsigned int)((params>>16)&0xFFFFL),\
            (unsigned int)((params>>32)&0xFFFFL)

#define MAX_PREP_QUERY_LEN          (1028)
#define MAX_NUM_DB_DAYS             CDB_EI_MAX_NUMBER_OF_DAYS
#define INVALID_HANDLE              -1

#define IS_HANDLE_NOT_VALID(stmt_handle)  (stmt_handle == INVALID_HANDLE)
#define IS_DB_STMTS_PREPARED(stmt_handle) (stmt_handle.is_stmts_prepared == true)
#define DB_STMTS_PREPARED(stmt_handle)    (stmt_handle.is_stmts_prepared = true)
#define DB_STMTS_RELEASED(stmt_handle)    (stmt_handle.is_stmts_prepared = false)

#define IS_DB_HANDLE_USED(stmt_handle)    (stmt_handle.is_used == true)
#define LOCK_FREE_HANDLE(stmt_handle)     (stmt_handle.is_used = true)
#define RELASE_LOCKED_HANDLE(stmt_handle) (stmt_handle.is_used = false)

#ifdef OPPV_IDENTIFIER
#define DBE_OPPV_COLS               "e_oppv AS oppv,"
#else
#define DBE_OPPV_COLS
#endif

#ifdef ENABLE_IBSI_SUPPORT
#define CONTENT_FIELDS      "e_row_id AS rowID, \
                            e_event_id AS eventID, \
                            e_duration AS duration, \
                            e_flags AS flags, \
                            "DBE_OPPV_COLS" \
                            e_group_id AS groupid, \
                            e_parental_rating AS parental_rating, \
                            e_genre AS genre, \
                            e_sub_genre AS sub_genre, \
                            e_key_handle AS keyHandle, \
                            e_content_id AS contentID"
#else
#define CONTENT_FIELDS    "MY_ROWID, \
                            e_Event_ID, \
                            e_name, \
                           (e_genre || '~' || e_subgenre) as genres, \
                            e_duration, \
                            e_synopsis, \
                            e_flags, \
                            e_parentalrating, \
                            e_contentid, \
                            e_instanceid, \
                            e_media, \
                            e_group_type, \
                            e_group_id, \
                            e_group_expiry_date, \
                            e_startDay"
#endif

#define SERVICE_DB_FIELDS    "s_ServiceID AS id, \
                            Service.s_LCN AS logicalChannelNumber, \
                            s_Name AS name, \
                            s_Description AS description, \
                            s_Provider AS provider, \
                            s_ServiceTriplet AS triplet, \
                            s_SystemFlags AS flag, \
                            s_Type AS TYPE, \
                            s_Media AS media, \
                            GROUP_CONCAT(s_Genre,',') AS genres, \
                            NULL AS serviceDeliveries, \
                            s_DRMAttributes AS serviceNdsDrmAttributes, \
                            Service.s_LCN AS SORT_ORDER"

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/

/* Enum which is used to refer prepare stmts category  */
typedef enum DB_HANDLE_TYPE
{
    CONTENT_DB_HANDLE,
    SERVICE_DB_HANDLE,
    SERVICE_COMMON_DB_HANDLE,

} DB_HANDLE_TYPE;

/* Enum which is used to refer diferent cateogories in service SQL statements*/
typedef enum PREPARE_SERVICE_QUERY_CATEGORY
{
    SERVICE_QUERY_ASCENDING,
    SERVICE_QUERY_DESCENDING,
    SERVICE_QUERY_COUNT,

} PREPARE_SERVICE_QUERY_CATEGORY;

/* Enum should in sync with below defined Content Queries */
typedef enum SQL_PREPARED_STATEMENT_INDEX
{
    STMT_INDEX_VALIDATE_LOC_FOR_SINGLE_SRVID_TIME = 0,
    STMT_INDEX_GET_CONTENT_FOR_SINGLE_SRVID_TIME_ASC = (MAX_NUM_DB_DAYS *1),
    STMT_INDEX_GET_CONTENT_FOR_SINGLE_SRVID_TIME_DESC = (MAX_NUM_DB_DAYS *2),
    STMT_INDEX_VALIDATE_LOC_FOR_MULTI_SRVID_TIME = (MAX_NUM_DB_DAYS *3),
    STMT_INDEX_GET_CONTENT_FOR_MULTI_SRVID_TIME_ASC = (MAX_NUM_DB_DAYS *4),
    STMT_INDEX_GET_CONTENT_FOR_MULTI_SRVID_TIME_DESC = (MAX_NUM_DB_DAYS *5),
    STMT_INDEX_VALIDATE_LOC_FOR_MULTI_SRVID = (MAX_NUM_DB_DAYS *6),
    STMT_INDEX_GET_CONTENT_FOR_MULTI_SRVID_ASC = (MAX_NUM_DB_DAYS *7),
    STMT_INDEX_GET_CONTENT_FOR_MULTI_SRVID_DESC = (MAX_NUM_DB_DAYS *8),
    STMT_INDEX_GET_CONTENT_FOR_SCHEDULE_ASC = (MAX_NUM_DB_DAYS * 9),

/* Add new prepared statements above this line and change the below offset */
    MAX_CONTENT_SQL_QUERY = (MAX_NUM_DB_DAYS * 10)
} SQL_PREPARED_STATEMENT_INDEX;

/* Enum should in sync with below defined Content Queries */
typedef enum GET_CONTENT_LIST_QUERY
{
    VALIDATE_LOC_FOR_SINGLE_SRVID_N_TIME,
    GET_CONTENT_FOR_SINGLE_SRVID_N_TIME_ASC,
    GET_CONTENT_FOR_SINGLE_SRVID_N_TIME_DESC,
    VALIDATE_LOC_FOR_MULTI_SRVID_N_TIME,
    GET_CONTENT_FOR_MULTI_SRVID_N_TIME_ASC,
    GET_CONTENT_FOR_MULTI_SRVID_N_TIME_DESC,
    VALIDATE_LOC_FOR_MULTI_SRVID,
    GET_CONTENT_FOR_MULTI_SRVID_ASC,
    GET_CONTENT_FOR_MULTI_SRVID_DESC,
    GET_CONTENT_FOR_SCHEDULE_ASC,

    /* Add new prepared statements above this line and change the below offset */
    MAX_SQL_QUERY
} GET_CONTENT_LIST_QUERY;

/* Enum should in sync with below defined Service Queries */
typedef enum SERVICE_QUERIES
{
    GET_SERV_INFO_WITH_NO_FILTERS,
    GET_SERV_INFO_WITH_ONE_GENRE,
    GET_SERV_INFO_WITH_ONE_SERV_TYPE,
    GET_SERV_INFO_WITH_ONE_GENRE_TYPE,
    GET_SERV_INFO_WITH_THIRD_PARTY_FILTER_TYPE,
    GET_SERV_INFO_WITH_SERV_IDS,

    /* Add new Index before this */
    MAX_SERVICE_SQL_QUERY
} SERVICE_QUERIES;

/* Enum should in sync with below defined Total Count Queries */
typedef enum SERVICE_TOTAL_COUNT_QUERIES
{
    GET_TOTAL_COUNT_FROM_SERV_ID,

    /* Add new Index before this */
    MAX_TOTAL_COUNT_QUERIES
} SERVICE_TOTAL_COUNT_QUERIES;

/* Enum should in sync with below defined Common Queries */
typedef enum COMMON_QUERIES
{
    GET_SERV_TRIPLET_FROM_SERV_ID,
    GET_SERV_ID_FROM_SERV_TRIPLET,
    GET_SERV_DELIVERY_FROM_SERV_TRIPLET,
    /* Add new Index before this */
    MAX_COMMON_SQL_QUERY
} COMMON_QUERIES;


/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/

/* Structure which will hold all Content prepare statements used in DP component */
typedef struct _CONTENT_PREP_STMT_HANDLES_
{
    /* This flag will tell whether this set of stmts are in use */
    bool is_used;
    /* This flag will tell whether this set of stmts are prepared */
    bool is_stmts_prepared;
    /* Content prepare statement handles */

    sqlite3_stmt *cont_prep_stmt_list[MAX_CONTENT_SQL_QUERY];

}CONTENT_PREP_STMT_HANDLES;

/* Structure which will hold all Service statements used in DP component */
typedef struct _SERVICE_PREP_STMT_HANDLES_
{
    /* This flag will tell whether this set of stmts are in use */
    bool is_used;
    /* This flag will tell whether this set of stmts are prepared */
    bool is_stmts_prepared;
    /* Service prepare statement handles */
    sqlite3_stmt *serv_prep_stmt_asc[MAX_SERVICE_SQL_QUERY];
    sqlite3_stmt *serv_prep_stmt_desc[MAX_SERVICE_SQL_QUERY];
    /* Service total count prepare statement handles */
    sqlite3_stmt *serv_prep_stmt_cnt[MAX_TOTAL_COUNT_QUERIES];

} SERVICE_PREP_STMT_HANDLES;

/* Structure which will hold all Service common Prepare statements used in DP component */
typedef struct _SERVICE_COMMON_PREP_STMT_HANDLES_
{
    /* This flag will tell whether this set of stmts are in use */
    bool is_used;
    /* This flag will tell whether this set of stmts are prepared */
    bool is_stmts_prepared;
    /* Common prepare statement handles */
    sqlite3_stmt *comm_prep_stmt[MAX_COMMON_SQL_QUERY];

} SERVICE_COMMON_PREP_STMT_HANDLES;


/*! @} */

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/*! \ingroup DPA_functions
 * @{
 */

/******************************************************************************
*  Function Name : DPA_JSON_PrepareCommonQueries
*****************************************************************************/
/*!
*  \brief          An interface to prepare the Common SQL Queries on Service DB.
*
*  \param[IN]
*
*  \param[OUT]
*
*
*  \return         DPA_STATUS_OK - Upon success.
*                  DPA_STATUS_NOT_OK - Otherwise.
*
*  \pre            DP should be initialized.
*
*  \post           Common queries are prepared
*
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_PrepareCommonQueries(void);

 /******************************************************************************
 *  Function Name : DPA_JSON_ReleaseCommonQueries
 *****************************************************************************/
 /*!
 *  \brief          An interface is to release the Service common SQL Queries.
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           Service queries are cleared
 *
 *****************************************************************************/
 SYSTEM_STATUS DPA_JSON_ReleaseCommonQueries(void);

 /******************************************************************************
 *  Function Name : DPA_JSON_PrepareContentQueries
 *****************************************************************************/
 /*!
 *  \brief          An interface to prepare the content SQL Queries.
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           Content queries are prepared
 *
 *****************************************************************************/
 SYSTEM_STATUS DPA_JSON_PrepareContentQueries(void);

 /******************************************************************************
 *  Function Name : DPA_JSON_ReleaseContentQueries
 *****************************************************************************/
 /*!
 *  \brief          An interface to prepare the content SQL Queries.
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           Content queries are released
 *
 *****************************************************************************/
 SYSTEM_STATUS DPA_JSON_ReleaseContentQueries(void);

 /******************************************************************************
 *  Function Name : DPA_JSON_PrepareServiceQueries
 *****************************************************************************/
 /*!
 *  \brief          An interface to prepare the service SQL Queries.
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           service queries are prepared
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_PrepareServiceQueries(void);

 /******************************************************************************
 *  Function Name : DPA_JSON_ReleaseServiceQueries
 *****************************************************************************/
 /*!
 *  \brief          An interface to release the content SQL Queries.
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           service queries are release
 *
 *****************************************************************************/
 SYSTEM_STATUS DPA_JSON_ReleaseServiceQueries(void);

 /******************************************************************************
 *  Function Name : DPA_JSON_LockAndGetFreeDBHandle
 *****************************************************************************/
 /*!
 *  \brief          An interface to lock and get handle
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           Locked will be returned
 *
 *****************************************************************************/
 SYSTEM_STATUS DPA_JSON_LockAndGetFreeDBHandle(
                DB_HANDLE_TYPE type, void **stmt_handle, SHORT *handle_index);

 /******************************************************************************
 *  Function Name : DPA_JSON_ReleaseLockedDBHandle
 *****************************************************************************/
 /*!
 *  \brief          An interface to release lock
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           lock will be released
 *
 *****************************************************************************/
 SYSTEM_STATUS DPA_JSON_ReleaseLockedDBHandle(
 DB_HANDLE_TYPE type, SHORT handle_index);

 /******************************************************************************
 *  Function Name : DPA_JSON_PrepareNewServiceQuery
 *****************************************************************************/
 /*!
 *  \brief          An interface to prepare the service SQL Queries.
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post
 *
 *****************************************************************************/
 sqlite3_stmt * DPA_JSON_PrepareNewServiceQuery(
        PREPARE_SERVICE_QUERY_CATEGORY query_type, USHORT handle_index);

 /******************************************************************************
 *  Function Name : DPA_JSON_PreparePreDefineCMDCContentQuery
 *****************************************************************************/
 /*!
 *  \brief          An interface to prepare the service common SQL Queries.
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           Content queries are prepared
 *
 *****************************************************************************/
sqlite3_stmt * DPA_JSON_PrepareNewCommonQuery(USHORT handle_index);

 /******************************************************************************
 *  Function Name : DPA_JSON_PrepareNewContentQuery
 *****************************************************************************/
 /*!
 *  \brief          An interface to prepare the content SQL Queries.
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           Content queries are prepared
 *
 *****************************************************************************/
sqlite3_stmt *DPA_JSON_PrepareNewContentQuery(USHORT query_index, USHORT db_index);

 /******************************************************************************
 *  Function Name : DPA_JSON_ReleasePreparedQuery
 *****************************************************************************/
 /*!
 *  \brief          An interface to release prepared SQL query
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           Content queries are prepared
 *
 *****************************************************************************/
void DPA_JSON_ReleasePreparedQuery(sqlite3_stmt *sql_stmt);


#endif /* DPA_JSON_INTERNAL_H_ */

