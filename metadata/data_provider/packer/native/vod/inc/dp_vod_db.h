/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Global Search (internal)                            *
*  File Name           :  dputil.h                                            *
*  Author              :  Sunil Kumar R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for processing DB and DB updates         *
*                      :                                                      *
******************************************************************************/
#ifndef _DP_VOD_DB_H
#define _DP_VOD_DB_H

#define PREPARE_STATEMENT_MAX_LENGTH    (612)       //max length of prepared sqlite statements
#define DP_DB_OFS_IDENTIFIER            ("ofs://")  //ofs identifier
#define DP_DB_UNIX_IDENTIFIER           ("unix://")  //unix identifier
#define DP_DB_LINUX_IDENTIFIER          ("linuxfs:")   /*e.g. linuxfs:/NDS/bin/test.txt*/

/* NOTE :: This maximum value is configured for classif type and content_inst_id is hardcoded now. Later if we get
any requirement for different values, this need to be made as project config and we need to prepare the statement
as the new config values*/
#define MAX_CLASSIF_TYPE_SUPPORTED      (11)         // Maximum number of classification types supported by Data provider
#define MAX_CONTENT_INST_ID_SUPPORTED   (30)         // Maximum number of content ids supported by Data provider
#define CA_PRODUCT_BITS_BLOB_DATA_LENGTH (32)         //Length of BLB Data in VOD DB

/* Table Names of VOD_DB.db */
#define CLASSIF_TABLE_NAME                         "CLASSIF"
#define DP_MAP_TABLE_NAME                          "MAP"
#define DP_CONTENT_TABLE_NAME                      "CONTENT"

/* DB and table names of recommendation db*/
#define RCMD_DB_NAME                                "uXp"
#define RCMD_CLASSIF_TABLE_NAME                     RCMD_DB_NAME "." CLASSIF_TABLE_NAME
#define RCMD_DP_MAP_TABLE_NAME                      RCMD_DB_NAME "." DP_MAP_TABLE_NAME
#define RCMD_DP_CONTENT_TABLE_NAME                  RCMD_DB_NAME "." DP_CONTENT_TABLE_NAME

#define INDIVIDUAL_ASSET                           "instance"
#define GROUP_ASSET                                "group"
#define GROUP_TYPE_SERIES                          "series"
#define GROUP_TYPE_SHOW                            "show"
#define GROUP_TYPE_PRESENTATION                    "presentation"

/* Common Table Names */
#define DP_DB_SEARCH_FIELD_ROW_ID                  "ROWID"
#define DP_DB_SEARCH_FIELD_ID                      "ID"
#define DP_DB_SEARCH_FIELD_NODE_ID                 "NODE_ID"
#define DP_DB_SEARCH_FIELD_PARENT_NODE_ID          "PARENT_NODE_ID"
#define DP_DB_SEARCH_FIELD_PARENT_ID               "PARENT_ID"
#define DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID     "CONTENT_INSTANCE_ID"
#define DP_DB_SEARCH_FIELD_CONTENT_ID              "CONTENT_ID"
#define DP_DB_SEARCH_FIELD_TITLE                   "TITLE"
#define DP_DB_SEARCH_FIELD_TYPE                    "TYPE"
#define DP_DB_SEARCH_FIELD_GROUP_TYPE              "GROUP_TYPE"
#define DP_DB_SEARCH_FIELD_FLAGS                   "FLAGS"
#define DP_DB_SEARCH_FIELD_IMAGE1_URL              "MEDIA_URI"
#define DP_DB_SEARCH_FIELD_PARENTAL_RATING         "PARENTAL_RATING"
#define DP_DB_SEARCH_FIELD_PRICE                   "PRICE"
#define DP_DB_SEARCH_FIELD_CURRENCY                "CURRENCY"
#define DP_DB_SEARCH_FIELD_DURATION                "DURATION"
#define DP_DB_SEARCH_FIELD_CLASSIF_ID              "CLASSIF_ID"
#define DP_DB_SEARCH_FIELD_CLASSIF_NAME            "CLASSIF_NAME"
#define DP_DB_SEARCH_FIELD_CLASSIF_TYPE            "CLASSIF_TYPE"
#define DP_DB_SEARCH_FIELD_IS_ADULT                "IS_ADULT"
#define DP_DB_SEARCH_FIELD_IS_LEAF                 "IS_LEAF"
#define DP_DB_SEARCH_FIELD_SEASON_CONTENT_ID       "SEASON_CONTENT_ID"
#define DP_DB_SEARCH_FIELD_EPISODE_CONTENT_ID      "EPISODE_CONTENT_ID"
#define DP_DB_SEARCH_FIELD_SEASON_CONTENT_INSTANCE_ID       "SEASON_CONTENT_INSTANCE_ID"
#define DP_DB_SEARCH_FIELD_EPISODE_CONTENT_INSTANCE_ID      "EPISODE_CONTENT_INSTANCE_ID"
#define DP_DB_SEARCH_FIELD_CA_PRODUCT_BITS         "CA_PRODUCT_BITS"

/* COLUMN  MASK. */
#define  DP_DB_COLUMN_MASK_NONE                     (0x00000000)
#define  DP_DB_COLUMN_SEASON_CONTENT_INSTANCE_ID             (0x00000001)
#define  DP_DB_COLUMN_EPISODE_CONTENT_INSTANCE_ID            (0x00000002)
#define  DP_DB_COLUMN_CA_PRODUCT_BITS               (0x00000004)


/*****************Classifcation Heirarchy query statements *********************/
#define DBC_QUERY_CLASSIF_SELECT_FIELDS \
        "SELECT "DP_DB_SEARCH_FIELD_NODE_ID","DP_DB_SEARCH_FIELD_CLASSIF_ID \
        ","DP_DB_SEARCH_FIELD_PARENT_NODE_ID","DP_DB_SEARCH_FIELD_CLASSIF_NAME \
        ","DP_DB_SEARCH_FIELD_CLASSIF_TYPE","DP_DB_SEARCH_FIELD_IS_ADULT \
        ","DP_DB_SEARCH_FIELD_IS_LEAF" FROM %s "

#define DBC_QUERY_SUB_CLASSIF_WHERE_CLAUSE \
        "WHERE "DP_DB_SEARCH_FIELD_PARENT_NODE_ID"=:classif_id"

#define DBC_QUERY_ROOT_CLASSIF_WHERE_CLAUSE \
        "WHERE "DP_DB_SEARCH_FIELD_PARENT_NODE_ID" is null"

#define DBC_QUERY_ROOT_CLASSIF_CLASSIF_TYPE_WHERE_CLAUSE \
        "WHERE ("DP_DB_SEARCH_FIELD_PARENT_NODE_ID" is null) AND ("DP_DB_SEARCH_FIELD_CLASSIF_TYPE" IN (:classif_type1,:classif_type2,:classif_type3,:classif_type4,:classif_type5,:classif_type6,:classif_type7,:classif_type8,:classif_type9,:classif_type10,:classif_type11))"

#define DBC_QUERY_SUB_CLASSIF_CLASSIF_TYPE_WHERE_CLAUSE \
        "WHERE ("DP_DB_SEARCH_FIELD_PARENT_NODE_ID"=:classif_id) AND ("DP_DB_SEARCH_FIELD_CLASSIF_TYPE" IN (:classif_type1,:classif_type2,:classif_type3,:classif_type4,:classif_type5,:classif_type6,:classif_type7,:classif_type8,:classif_type9,:classif_type10,:classif_type11))"

#define DBC_QUERY_CLASSIF_COUNT_SELECT_FIELDS \
        "SELECT count(*) FROM %s "

#define DBC_QUERY_GET_SUB_CLASSIF_HEIRARCHY \
        DBC_QUERY_CLASSIF_SELECT_FIELDS \
        DBC_QUERY_SUB_CLASSIF_WHERE_CLAUSE

#define DBC_QUERY_GET_ROOT_CLASSIF_HEIRARCHY \
        DBC_QUERY_CLASSIF_SELECT_FIELDS \
        DBC_QUERY_ROOT_CLASSIF_WHERE_CLAUSE

#define DBC_QUERY_GET_SUB_CLASSIF_COUNT \
        DBC_QUERY_CLASSIF_COUNT_SELECT_FIELDS \
        DBC_QUERY_SUB_CLASSIF_WHERE_CLAUSE

#define DBC_QUERY_GET_ROOT_CLASSIF_COUNT \
        DBC_QUERY_CLASSIF_COUNT_SELECT_FIELDS \
        DBC_QUERY_ROOT_CLASSIF_WHERE_CLAUSE

#define DBC_QUERY_GET_ROOT_CLASSIF_CLASSIF_TYPE_COUNT \
        DBC_QUERY_CLASSIF_COUNT_SELECT_FIELDS \
        DBC_QUERY_ROOT_CLASSIF_CLASSIF_TYPE_WHERE_CLAUSE

#define DBC_QUERY_GET_SUB_CLASSIF_CLASSIF_TYPE_COUNT \
        DBC_QUERY_CLASSIF_COUNT_SELECT_FIELDS \
        DBC_QUERY_SUB_CLASSIF_CLASSIF_TYPE_WHERE_CLAUSE

#define DBC_QUERY_GET_ROOT_CLASSIF_CLASSIF_TYPE_HEIRARCHY \
        DBC_QUERY_CLASSIF_SELECT_FIELDS \
        DBC_QUERY_ROOT_CLASSIF_CLASSIF_TYPE_WHERE_CLAUSE

#define DBC_QUERY_GET_SUB_CLASSIF_CLASSIF_TYPE_HEIRARCHY \
        DBC_QUERY_CLASSIF_SELECT_FIELDS \
        DBC_QUERY_SUB_CLASSIF_CLASSIF_TYPE_WHERE_CLAUSE

/*****************Content Listing query statements *********************/
#define DBC_QUERY_CONTENT_LIST_COUNT_SELECT_FIELDS \
        "SELECT count(*) FROM %s "

#define DBC_QUERY_CONTENT_LIST_COUNT_SELECT_FIELDS_MULTI_DB \
        "SELECT count(*) FROM %s, %s "

#define DBC_QUERY_CONTENT_LIST_COUNT_WHERE_CLAUSE \
        "WHERE ("DP_DB_SEARCH_FIELD_NODE_ID"=:classif_id)"

#define DBC_QUERY_CONTENT_LIST_COUNT_WHERE_CLAUSE_MULTI_DB \
        "WHERE (%s."DP_DB_SEARCH_FIELD_NODE_ID"=:classif_id) AND (%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID \
        "=%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID")"

#define DBC_QUERY_ENTITLEMENT_CONTENT_LIST_COUNT_WHERE_CLAUSE_MULTI_DB \
        "WHERE (%s."DP_DB_SEARCH_FIELD_NODE_ID"=:classif_id) AND (%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID \
        "=%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID")AND is_entitled(%s."DP_DB_SEARCH_FIELD_CA_PRODUCT_BITS",:isReqd )"

#define DBC_QUERY_GROUP_CONTENT_LIST_COUNT_WHERE_CLAUSE \
        "WHERE ("DP_DB_SEARCH_FIELD_PARENT_ID"=:classif_id)"

#define DBC_QUERY_GROUP_CONTENT_LIST_COUNT_WHERE_CLAUSE_MULTI_DB \
        "WHERE (%s."DP_DB_SEARCH_FIELD_PARENT_ID"=:classif_id) AND (%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID \
        "=%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID")"

#define DBC_QUERY_ENTITLEMENT_GROUP_CONTENT_LIST_COUNT_WHERE_CLAUSE_MULTI_DB \
        "WHERE (%s."DP_DB_SEARCH_FIELD_PARENT_ID"=:classif_id) AND (%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID \
         "=%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID")AND is_entitled(%s."DP_DB_SEARCH_FIELD_CA_PRODUCT_BITS",:isReqd )"

#define DBC_QUERY_CONTENT_INSTANCE_ID_COUNT_WHERE_CLAUSE \
        "WHERE "DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID" IN (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"

#define DBC_QUERY_GET_CLASSIF_CONTENT_LIST_COUNT \
        DBC_QUERY_CONTENT_LIST_COUNT_SELECT_FIELDS \
        DBC_QUERY_CONTENT_LIST_COUNT_WHERE_CLAUSE

#define DBC_QUERY_GET_CLASSIF_CONTENT_LIST_COUNT_MULTI_DB \
        DBC_QUERY_CONTENT_LIST_COUNT_SELECT_FIELDS_MULTI_DB \
        DBC_QUERY_CONTENT_LIST_COUNT_WHERE_CLAUSE_MULTI_DB

#define DBC_QUERY_GET_GROUP_CONTENT_LIST_COUNT \
        DBC_QUERY_CONTENT_LIST_COUNT_SELECT_FIELDS \
        DBC_QUERY_GROUP_CONTENT_LIST_COUNT_WHERE_CLAUSE

#define DBC_QUERY_GET_GROUP_CONTENT_LIST_COUNT_MULTI_DB \
        DBC_QUERY_CONTENT_LIST_COUNT_SELECT_FIELDS_MULTI_DB \
        DBC_QUERY_GROUP_CONTENT_LIST_COUNT_WHERE_CLAUSE_MULTI_DB

#define DBC_QUERY_GET_CONTENT_LIST_PER_CONTENT_INST_ID_COUNT \
        DBC_QUERY_CLASSIF_COUNT_SELECT_FIELDS \
        DBC_QUERY_CONTENT_INSTANCE_ID_COUNT_WHERE_CLAUSE

#define DBC_QUERY_CONTENT_LIST_RESULT_SELECT_FIELDS \
        "SELECT %s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID","DP_DB_SEARCH_FIELD_CONTENT_ID \
        ","DP_DB_SEARCH_FIELD_TITLE","DP_DB_SEARCH_FIELD_TYPE","DP_DB_SEARCH_FIELD_GROUP_TYPE \
        ","DP_DB_SEARCH_FIELD_IMAGE1_URL","DP_DB_SEARCH_FIELD_PARENTAL_RATING \
        ","DP_DB_SEARCH_FIELD_PRICE","DP_DB_SEARCH_FIELD_CURRENCY","DP_DB_SEARCH_FIELD_DURATION \
        ",%s."DP_DB_SEARCH_FIELD_ROW_ID","DP_DB_SEARCH_FIELD_NODE_ID","DP_DB_SEARCH_FIELD_PARENT_ID \
        " FROM %s, %s "

#define DBC_QUERY_CONTENT_LIST_CONTENT_INST_ID_RESULT_SELECT_FIELDS \
        "SELECT %s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID","DP_DB_SEARCH_FIELD_CONTENT_ID \
        ","DP_DB_SEARCH_FIELD_TITLE","DP_DB_SEARCH_FIELD_TYPE","DP_DB_SEARCH_FIELD_GROUP_TYPE \
        ","DP_DB_SEARCH_FIELD_IMAGE1_URL","DP_DB_SEARCH_FIELD_PARENTAL_RATING \
        ","DP_DB_SEARCH_FIELD_PRICE","DP_DB_SEARCH_FIELD_CURRENCY","DP_DB_SEARCH_FIELD_DURATION \
        ","DP_DB_SEARCH_FIELD_ROW_ID" FROM %s "

/* NOTE: Replaced B,C and D variables to meaningful names. Later this can be used in enhancing the bind function by using the
functionality of sqlite3_bind_parameter_index */
#define DBC_QUERY_CLASSIF_CONTENT_LIST_RESULT_WHERE_CLAUSE \
        "WHERE (%s."DP_DB_SEARCH_FIELD_NODE_ID"=:classif_id) AND (%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID \
        "=%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID") AND (%s."DP_DB_SEARCH_FIELD_ROW_ID\
        ">:row_id) LIMIT :limit offset :offset "

#define DBC_QUERY_ENTITLEMENT_CLASSIF_CONTENT_LIST_RESULT_WHERE_CLAUSE \
        "WHERE (%s."DP_DB_SEARCH_FIELD_NODE_ID"=:classif_id) AND (%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID \
        "=%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID") AND (%s."DP_DB_SEARCH_FIELD_ROW_ID\
        ">:row_id)AND is_entitled(%s."DP_DB_SEARCH_FIELD_CA_PRODUCT_BITS",:isReqd)"\
        "LIMIT :limit offset :offset "

#define DBC_QUERY_GET_CLASSIF_CONTENT_LIST_RESULT \
        DBC_QUERY_CONTENT_LIST_RESULT_SELECT_FIELDS \
        DBC_QUERY_CLASSIF_CONTENT_LIST_RESULT_WHERE_CLAUSE

/* NOTE: Replaced B,C and D variables to meaningful names. Later this can be used in enhancing the bind function by using the
functionality of sqlite3_bind_parameter_index */
#define DBC_QUERY_GROUP_CONTENT_LIST_RESULT_WHERE_CLAUSE \
        "WHERE (%s."DP_DB_SEARCH_FIELD_PARENT_ID"=:classif_id) AND (%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID \
        "=%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID") AND (%s."DP_DB_SEARCH_FIELD_ROW_ID\
        ">:row_id) LIMIT :limit offset :offset "

#define DBC_QUERY_ENTITLEMENT_GROUP_CONTENT_LIST_RESULT_WHERE_CLAUSE \
        "WHERE (%s."DP_DB_SEARCH_FIELD_PARENT_ID"=:classif_id) AND (%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID \
        "=%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID") AND (%s."DP_DB_SEARCH_FIELD_ROW_ID\
        ">:row_id)AND is_entitled(%s."DP_DB_SEARCH_FIELD_CA_PRODUCT_BITS",:isReqd)"\
        "LIMIT :limit offset :offset "

#define DBC_QUERY_CONTENT_INSTANCE_ID_RESULT_WHERE_CLAUSE \
        "WHERE %s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID" IN (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)" \
        " AND (%s."DP_DB_SEARCH_FIELD_ROW_ID">:row_id) LIMIT :limit offset :offset"

#define DBC_QUERY_GET_GROUP_CONTENT_LIST_RESULT \
        DBC_QUERY_CONTENT_LIST_RESULT_SELECT_FIELDS \
        DBC_QUERY_GROUP_CONTENT_LIST_RESULT_WHERE_CLAUSE

#define DBC_QUERY_GET_CONTENT_LIST_PER_CONTENT_INST_ID_RESULT \
        DBC_QUERY_CONTENT_LIST_CONTENT_INST_ID_RESULT_SELECT_FIELDS \
        DBC_QUERY_CONTENT_INSTANCE_ID_RESULT_WHERE_CLAUSE

#define DBC_QUERY_AVAIL_FLAGS_SELECT_FIELDS \
        "SELECT distinct %s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID","DP_DB_SEARCH_FIELD_FLAGS","DP_DB_SEARCH_FIELD_CONTENT_ID \
        ","DP_DB_SEARCH_FIELD_TITLE","DP_DB_SEARCH_FIELD_PARENTAL_RATING","DP_DB_SEARCH_FIELD_DURATION \
        ","DP_DB_SEARCH_FIELD_TYPE","DP_DB_SEARCH_FIELD_GROUP_TYPE \
        ",%s."DP_DB_SEARCH_FIELD_PARENT_ID \
        " FROM %s, %s "

#define DBC_QUERY_SEASON_EPISODE_CONTENT_ID_SELECT_FIELDS \
    "SELECT distinct %s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID","DP_DB_SEARCH_FIELD_FLAGS","DP_DB_SEARCH_FIELD_CONTENT_ID \
    ","DP_DB_SEARCH_FIELD_TITLE","DP_DB_SEARCH_FIELD_PARENTAL_RATING","DP_DB_SEARCH_FIELD_DURATION \
    ","DP_DB_SEARCH_FIELD_TYPE","DP_DB_SEARCH_FIELD_GROUP_TYPE \
    ",%s."DP_DB_SEARCH_FIELD_PARENT_ID",%s."DP_DB_SEARCH_FIELD_SEASON_CONTENT_INSTANCE_ID \
    ",%s."DP_DB_SEARCH_FIELD_EPISODE_CONTENT_INSTANCE_ID \
    " FROM %s, %s "

#define DBC_QUERY_AVAIL_FLAGS_WHERE_CLAUSE \
        "WHERE (%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID"=:instance_id) AND (%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID \
            "=%s."DP_DB_SEARCH_FIELD_CONTENT_INSTANCE_ID")"

#define DBC_QUERY_SEASON_EPISODE_CONTENT_ID_WHERE_CLAUSE \
        DBC_QUERY_AVAIL_FLAGS_WHERE_CLAUSE \
        "AND (%s."DP_DB_SEARCH_FIELD_NODE_ID"=:classif_id)"

#define DBC_QUERY_GET_AVAILABILITY_FLAGS \
        DBC_QUERY_AVAIL_FLAGS_SELECT_FIELDS \
        DBC_QUERY_AVAIL_FLAGS_WHERE_CLAUSE

#define DBC_QUERY_GET_SEASON_EPISODE_CONTENT_ID \
        DBC_QUERY_SEASON_EPISODE_CONTENT_ID_SELECT_FIELDS \
        DBC_QUERY_SEASON_EPISODE_CONTENT_ID_WHERE_CLAUSE

#define DBC_QUERY_GET_ENTITLEMENT_CLASSIF_CONTENT_LIST_RESULT \
        DBC_QUERY_CONTENT_LIST_RESULT_SELECT_FIELDS \
        DBC_QUERY_ENTITLEMENT_CLASSIF_CONTENT_LIST_RESULT_WHERE_CLAUSE

#define DBC_QUERY_GET_ENTITLEMENT_GROUP_CONTENT_LIST_RESULT \
        DBC_QUERY_CONTENT_LIST_RESULT_SELECT_FIELDS \
        DBC_QUERY_ENTITLEMENT_GROUP_CONTENT_LIST_RESULT_WHERE_CLAUSE

#define DBC_QUERY_GET_ENTITLEMENT_CLASSIF_CONTENT_LIST_COUNT_MULTI_DB \
        DBC_QUERY_CONTENT_LIST_COUNT_SELECT_FIELDS_MULTI_DB \
        DBC_QUERY_ENTITLEMENT_CONTENT_LIST_COUNT_WHERE_CLAUSE_MULTI_DB

#define DBC_QUERY_GET_ENTITLEMENT_GROUP_CONTENT_LIST_COUNT_MULTI_DB \
        DBC_QUERY_CONTENT_LIST_COUNT_SELECT_FIELDS_MULTI_DB \
        DBC_QUERY_ENTITLEMENT_GROUP_CONTENT_LIST_COUNT_WHERE_CLAUSE_MULTI_DB

typedef struct VOD_DB_INFO_
{
    sqlite3           *dbe_db_handle;
    UBYTE             *db_file;
    ULONG              db_column_mask;
}VOD_DB_INFO;

typedef enum _DP_VOD_DB_STATUS
{
    DP_VOD_DB_STATUS_UPDATED    = 1,
    DP_VOD_DB_STATUS_LAST       = 2
}DP_VOD_DB_STATUS;

typedef struct _DP_VOD_DB_PAYLOAD
{
    DP_VOD_DB_STATUS status;
} DP_VOD_DB_PAYLOAD;

typedef enum _DP_STMT_TYPE
{
    DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE                     = 0,
    DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID                    = 1,
    DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE                  = 2,
    DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE                       = 3,

    DP_STMT_TYPE_COUNT_PER_CLASSIF_NODE                      = 4,
    DP_STMT_TYPE_COUNT_PER_GROUP                             = 5,
    DP_STMT_TYPE_CONTENT_LIST_RETRIEVE                       = 6,
    DP_STMT_TYPE_GROUP_CONTENT_LIST_RETRIEVE                 = 7,

    DP_STMT_TYPE_RETRIEVE_AVAIL_FLAGS                        = 8,/* available flags for the content(for PI screen)*/

    /*Classification type filters added to the classification queries*/
    DP_STMT_TYPE_COUNT_ROOT_CLASSIF_NODE_CLASSIF_TYPE        = 9,
    DP_STMT_TYPE_COUNT_PER_PARENT_NODE_ID_CLASSIF_TYPE       = 10,
    DP_STMT_TYPE_RETRIEVE_ROOT_CLASSIF_NODE_CLASSIF_TYPE     = 11,
    DP_STMT_TYPE_RETRIEVE_CLASSIF_NODE_CLASSIF_TYPE          = 12,

    /* Content instance id filters added for content queries */
    DP_STMT_TYPE_COUNT_CONTENT_PER_CONTENT_INST_ID           = 13,
    DP_STMT_TYPE_CONTENT_PER_CONTENT_INST_ID_RETRIEVE        = 14,

    /* Statement types to retrieve series season and episode locator */
    DP_STMT_TYPE_RETRIEVE_SERIES_SEASON_EPSIODE_CONTENT_ID   = 15,

    DP_STMT_TYPE_LAST                                        = 16
} DP_STMT_TYPE;


/*****************************************************************************
*
* Function Name :   DPVODDB_Init
* Description   :   Function to initialize global variable and also to
*                       register the handler with MDM to get the DB updates.
*
* Parameters    :   void
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK if handler is registered
*                                   successfully. DP_API_STATUS_NOT_OK, otherwise.
*
*****************************************************************************/
SYSTEM_STATUS DPVODDB_Init(void);

/*****************************************************************************
*
* Function Name :   DPVODDB_EventHandler
* Description   :   Function to receive the events for DB updates.
*
* Parameters    :   uint32_t event - Notification event to be handled
*                   void *payload - pointer for self-posted payload structure
*
* Returns       :   void.
*
*****************************************************************************/
void DPVODDB_EventHandler(_in_ uint32_t event, _in_ void* payload);

/*****************************************************************************
*
* Function Name :   DPVODDB_OpenDB
* Description   :   Function to open the DB and give the DB handle back.
*
* Parameters    :   sqlite3 **dbe_db_handle - handle of DB opened.
*
* Returns       :   STATUS - OK if DB open is success.
*                               ERROR.otherwise.
*
*****************************************************************************/
STATUS DPVODDB_OpenDB(_out_ sqlite3 **dbe_db_handle);

/*****************************************************************************
*
* Function Name :   DPVODDB_GetDBHandle
* Description   :   Function to get the DB handle.
*
* Parameters    :   sqlite3 **dbe_db_handle - handle of DB opened.
*
* Returns       :   STATUS - OK if DB open was already opened with valid handle.
*                               ERROR.otherwise.
*
*****************************************************************************/
STATUS DPVODDB_GetDBHandle(_out_ sqlite3 **dbe_db_handle);

/*****************************************************************************
*
* Function Name :   DPVODDB_PrepareStatements
* Description   :   Function to prepare the statements.
*
* Parameters    :   sqlite3 **dbe_db_handle - handle of DB opened.
*
* Returns       :   STATUS - OK if preparing statements is success.
*                               ERROR.otherwise.
*
*****************************************************************************/
STATUS DPVODDB_PrepareStatements(_in_ sqlite3 *dbe_db_handle);

/*****************************************************************************
*
* Function Name :   DPVODDB_GetPreparedStatements
* Description   :   Function to get the prepared statements by statement type.
*
* Parameters    :   DP_SEARCH_STMT_TYPE type - statement type
*                   boolean is_recommendation - need the statement for recommendation query
*                   sqlite3_stmt ** stmt - prepared statement of requested type.
*
* Returns       :   STATUS - OK if statement type is valid
*                               ERROR.otherwise.
*
*****************************************************************************/
STATUS DPVODDB_GetPreparedStatements(_in_ DP_STMT_TYPE type, bool is_recommendation,
                                     _out_ sqlite3_stmt ** stmt);


/*****************************************************************************
*
* Function Name :   DPVODDB_CloseDB
* Description   :   Function to close the DB for the given DB handle.
*
* Parameters    :   sqlite3 ** db_handle - db handle
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK if DB closed successfully
*                               DP_API_STATUS_NOT_OK.otherwise.
*
*****************************************************************************/
STATUS DPVODDB_CloseDB(sqlite3 ** db_handle);

/*****************************************************************************
*
* Function Name :   DPVODDB_GetDBLanguage
* Description   :   Function to get DB lang i.e. first 3 bytes of DB file.
*                   Since DB file name always las lang prefix like eng_1_1.db
*
* Parameters    :   _out_ UBYTE *lang
*
* Returns       :   Ok if DB file name is not null, otherwise ERROR.
*
*****************************************************************************/
STATUS DPVODDB_GetDBLanguage(_out_ UBYTE *lang);

/*****************************************************************************
*
* Function Name :   DPVODDB_SemLock
* Description   :   Function to lock the mutex.
*
* Parameters    :   void
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS DPVODDB_SemLock(void);

/*****************************************************************************
*
* Function Name :   DPVODDB_IsDBUpdateAvailable
* Description   :   Function to Unlock the mutex lock.
*
* Parameters    :   void
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS DPVODDB_SemUnlock(void);

#endif /* _DP_VOD_DB_H */

