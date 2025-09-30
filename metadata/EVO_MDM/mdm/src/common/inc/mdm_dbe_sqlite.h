/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Product Name         : MDM
*  Task/Module Name     : Database Engine
*  File Name            : mdm_dbe_sqlite.h
*  Author               : shruthi/sirajbabu S
*  Originated           : 21/11/2012
*
*  Description          : DB Engine header file defined interface required by
*                           database engine to support MDM requirements.
*                           This defined generic structures and functions that
*                           needs to be implemented by respective database
*                           like sqlite, sql, no sql etc..
*
******************************************************************************/
#ifndef __INC_MDM_DBE__
#define __INC_MDM_DBE__

/* max column count */
#define MAX_COLUMNS_PER_TABLE  (25)

/*
 * Enum to listing posible operations on ToC file
 * This enumeration should match with array of queries defined in the database
 * source file i.e., mdm_dbe_chl.c
 */
typedef enum  {
    // command for logo toc db
    MDM_DB_UNDEF                                = -1,
    MDM_DB_CREATE                               = 0,    /* create channel logo table - boot up time*/
    MDM_DB_INSERT                               = 1,    /* insert a record into table - during toc build */
    MDM_DB_UPDATE_RECORD                        = 2,    /* update image_size,download status into table - after image downloaded */
    MDM_DB_UPDATE_STATUS_FLAG_BY_HASH           = 3,    /* update the status flag as downloaded/duplicate/not downloaded - during monitor*/
    MDM_DB_SET_STATUS_FLAG                      = 4,    /* reset all records status flag as REMOVED - before going to monitor*/
    MDM_DB_RESET_STATUS_FLAG                    = 5,    /* reset all records status flag as REMOVED - before going to monitor*/
    MDM_DB_ROWCNT                               = 6,    /* get row count of entire table */
    MDM_DB_ROWCNT_BY_STATUS_FLAG                = 7,    /* get row count based on status flag like downloaded/failed row count */
    MDM_DB_GET_DATA_BY_TRIPLET                  = 8,    /* retrieve a record by triplet */
    MDM_DB_GET_DATA_STATUS_FLAG                 = 9,    /* retrieve a record by status flag */
    MDM_DB_GET_DATA_START_INDEX                 = 10,   /* retrieve a reciod by start index */
    MDM_DB_DELETE_ROW_BY_STATUS_FLAG            = 11,   /* delete row by status flag only */
    MDM_DB_GET_MAX_ROW_ID_VALUE                 = 12,   /* get max row_id value */
    MDM_DB_DELETE                               = 13,   /* delete all rows */
    MDM_DB_DROP                                 = 14,   /* delete table */
    MDM_DB_DELETE_ROW_BY_DOWNLOAD_URL           = 15,   /* delete record based on URL. Primary key had problem, hence using secondary key to do deletion of the record row */
    MDM_DB_UPDATE_RECORD_STATUS                 = 16,   /* update record status from A to B */
    MDM_DB_LAST
}MDM_DB_SERVICE_LIST_QUERY;

/*
 * Enum to listing posible operations on config file
 * This enumeration should match with array of queries defined in the database
 * source file i.e., mdm_dbe_tnl.c
 */
typedef enum  {
    // command for logo config db
    MDM_DB_CFG_UNDEF                    = -1,
    MDM_DB_CFG_CREATE                   = 0,            /* create config table */
    MDM_DB_CFG_INSERT                   = 1,            /* insert a record into config table */
    MDM_DB_CFG_UPDATE_BY_INSTANCE       = 2,            /* update a record based on instance */
    MDM_DB_CFG_UPDATE_STATUS            = 3,            /* update download status */
    MDM_DB_CFG_ROWCNT                   = 4,            /* get no of rows in config table */
    MDM_DB_CFG_GET_START_INDEX          = 5,            /* retrieve records based on start index like 0,1.. */
    MDM_DB_CFG_DELETE_BY_INSTANCE       = 6,            /* delete record based on instance */
    MDM_DB_CFG_DELETE_BY_TRIPLET        = 7,            /* delete record based on triplet */
    MDM_DB_CFG_DELETE                   = 8,            /* delete all records in config table */
    MDM_DB_CFG_DROP                     = 9,            /* drop a table */
    MDM_DB_CFG_LAST
} MDM_DB_SERVICE_LIST_CFG_QUERY;

/* Enum used to bind element with query */
typedef enum
{
    MDM_BIND_ELEMENT_UNDEF  = -1,
    MDM_BIND_ELEMENT_0      =  0,        /* bind an element at 0 position */
    MDM_BIND_ELEMENT_1      =  1,        /* bind an element at 1 position */
    MDM_BIND_ELEMENT_2      =  2,        /* bind an element at 2 position */
    MDM_BIND_ELEMENT_3      =  3,        /* bind an element at 3 position */
    MDM_BIND_ELEMENT_4      =  4,        /* bind an element at 4 position */
    MDM_BIND_ELEMENT_5      =  5,        /* bind an element at 5 position */
    MDM_BIND_ELEMENT_6      =  6,        /* bind an element at 6 position */
    MDM_BIND_ELEMENT_7      =  7,        /* bind an element at 7 position */
    MDM_BIND_ELEMENT_8      =  8,        /* bind an element at 8 position */
    MDM_BIND_ELEMENT_9      =  9,        /* bind an element at 9 position */
    MDM_BIND_ELEMENT_10     =  10,       /* bind an element at 10 position */
    MDM_BIND_ELEMENT_11     =  11,       /* bind an element at 11 position */
    MDM_BIND_ELEMENT_12     =  12,       /* bind an element at 12 position */
    MDM_BIND_ELEMENT_13     =  13,       /* bind an element at 13 position */
    MDM_BIND_ELEMENT_14     =  14,       /* bind an element at 14 position */
    MDM_BIND_ELEMENT_15     =  15,       /* bind an element at 15 position */
    MDM_BIND_ELEMENT_16     =  16,       /* bind an element at 16 position */
    MDM_BIND_ELEMENT_17     =  17,       /* bind an element at 17 position */
    MDM_BIND_ELEMENT_LAST   = 32U
}MDM_BIND_ELEMENT_VALUES;

/* Enum  used to fill the resule while getting callback from sql */
typedef enum
{
    MDM_RESULT_ELEMENT_UNDEF  = -1,
    MDM_RESULT_ELEMENT_0      =  0,     /* fill the result element at 0 position */
    MDM_RESULT_ELEMENT_1      =  1,     /* fill the result element at 1 position */
    MDM_RESULT_ELEMENT_2      =  2,     /* fill the result element at 2 position */
    MDM_RESULT_ELEMENT_3      =  3,     /* fill the result element at 3 position */
    MDM_RESULT_ELEMENT_4      =  4,     /* fill the result element at 4 position */
    MDM_RESULT_ELEMENT_5      =  5,     /* fill the result element at 5 position */
    MDM_RESULT_ELEMENT_6      =  6,     /* fill the result element at 6 position */
    MDM_RESULT_ELEMENT_7      =  7,     /* fill the result element at 7 position */
    MDM_RESULT_ELEMENT_8      =  8,     /* fill the result element at 8 position */
    MDM_RESULT_ELEMENT_9      =  9,     /* fill the result element at 9 position */
    MDM_RESULT_ELEMENT_10     = 10,     /* fill the result element at 10 position */
    MDM_RESULT_ELEMENT_11     = 11,     /* fill the result element at 11 position */
    MDM_RESULT_ELEMENT_12     = 12,     /* fill the result element at 12 position */
    MDM_RESULT_ELEMENT_13     = 13,     /* fill the result element at 13 position */
    MDM_RESULT_ELEMENT_14     = 14,     /* fill the result element at 14 position */
    MDM_RESULT_ELEMENT_15     = 15,     /* fill the result element at 15 position */
    MDM_RESULT_ELEMENT_16     = 16,     /* fill the result element at 16 position */
    MDM_RESULT_ELEMENT_17     = 17,     /* fill the result element at 17 position */
    MDM_RESULT_ELEMENT_LAST   = 32U
}MDM_RESULT_ELEMENT_VALUES;

/* Enum to list the type of clients supported by DBE */
typedef enum _MDM_DBE_CLIENT_TYPE_
{
    MDM_DBE_CLIENT_TYPE_INVALID = 0x00000000, /* Invalid start value */
    MDM_DBE_CLIENT_TYPE_TNL     = 0x00000001, /* Thumbnail client */
    MDM_DBE_CLIENT_TYPE_CHL     = 0x00000002, /* Channel logo client */
    MDM_DBE_CLIENT_TYPE_END     = 0x00000003  /* Invalid end value */
} MDM_DBE_CLIENT_TYPE;

/* Type of files like ToC / Config is defined by this enum */
typedef enum _MDM_DBE_FILE_TYPE_
{
    MDM_DBE_FILE_TYPE_START     = 0x00000000, /* Invalid start value */
    MDM_DBE_FILE_TYPE_CFG       = 0x00000001, /* Config file */
    MDM_DBE_FILE_TYPE_TOC       = 0x00000002, /* Table of Content file */
    MDM_DBE_FILE_TYPE_VOD       = 0x00000003,  /* VOD db file */
    MDM_DBE_FILE_TYPE_END       = 0x00000004  /* Invalid end value */
} MDM_DBE_FILE_TYPE;

/* Enumeration values identifying the type of value being bound.*/
typedef enum
{
    MDM_BIND_TYPE_UNDEF     =-1,
    MDM_BIND_TYPE_NULL      = 0,        /* bind null value */
    MDM_BIND_TYPE_INTEGER   = 1,        /* bind integer value */
    MDM_BIND_TYPE_STRING    = 2,        /* bind string value */
    MDM_BIND_TYPE_BLOB      = 3,        /* bind blob */
    MDM_BIND_TYPE_LAST      = 32U
} MDM_DBE_BIND_TYPE;

typedef enum  {

    MDM_DB_TNL_UNDEF                                = -1,

    // command for TNL toc db
    MDM_DB_TNL_CREATE                               = 0,    /* create tnl table - boot up time*/
    MDM_DB_TNL_INSERT                               = 1,    /* insert a record into table - during toc build */
    MDM_DB_TNL_UPDATE_RECORD                        = 2,    /* update image_size,download status into table - after image downloaded */
    MDM_DB_TNL_SET_STATUS_FLAG                      = 3,    /* set the status flag */
    MDM_DB_TNL_ROWCNT_BY_STATUS                     = 4,    /* reset all records status flag as REMOVED - before going to monitor*/
    MDM_DB_TNL_ROWCNT                               = 5,    /* get row count of entire table */
    MDM_DB_TNL_GET_DATA_BY_HASH                     = 6,    /* retrieve a record by triplet */
    MDM_DB_TNL_GET_DATA_STATUS_FLAG                 = 7,    /* retrieve a record by status flag */
    MDM_DB_TNL_GET_DATA_START_INDEX                 = 8,    /* retrieve a reciod by start index */
    MDM_DB_TNL_DELETE_ROW_BY_STATUS_FLAG            = 9,    /* delete row by status flag only */
    MDM_DB_TNL_MAX_DB                               = 10,   /* retrieve the last row, max value shall be the last row always */
    MDM_DB_TNL_DATA_BY_MAX_DOWNLOADED_TIME          = 11,   /* retrieve a record based on max downloaded time */
    MDM_DB_TNL_RESET_STATUS_FLAG                    = 12,    /* reset all records status flag as REMOVED - before going to monitor*/
    MDM_DB_TNL_UPDATE_DOWNLOAD_STATUS               = 13,    /* update the paritcul record download status*/
    MDM_DB_TNL_DELETE_ROW_BY_DOWNLOAD_URL           = 14,   /* delete record based on URL.Primary Key had issues, so using secondary key for record row deletion */
    MDM_DB_TNL_UPDATE_RECORD_STATUS                 = 15,    /* update the record status */
    MDM_DB_TNL_LAST
}MDM_DB_TNL_DATA_QUERY;

typedef enum  {
    // command for Thumbnail config db
    MDM_DB_TNL_CFG_UNDEF                    = -1,
    MDM_DB_TNL_CFG_CREATE                   = 0,    /* create cfg table */
    MDM_DB_TNL_CFG_INSERT                   = 1,    /* insert a record into cfg */
    MDM_DB_TNL_CFG_UPDATE                   = 2,    /* update a record from cfg */
    MDM_DB_TNL_CFG_ROWCNT                   = 3,    /* get row count from cfg */
    MDM_DB_TNL_CFG_GET_DATA                 = 4,    /* retrieve a record from cfg */
    MDM_DB_TNL_CFG_DELETE_DB                = 5,    /* delete all rows from cfg table */
    MDM_DB_TNL_CFG_LAST                     = 6
} MDM_DB_TNL_CONFIG_QUERY;

typedef enum  {
    // command for VOD  db
    MDM_DB_VOD_CONTENT_UNDEF                                        = -1,
    MDM_DB_VOD_CONTENT_ROWCNT                                     = 0,    /* get row count from vod db */
    MDM_DB_VOD_CONTENT_GET_MAX_MEDIAURL_LEN         = 1,    /* get the max length of media uri */
    MDM_DB_VOD_CONTENT_GET_MEDIAURL_DATA               = 2,    /* retrieve a particluar medial-url from content table in vod db */
    MDM_DB_VOD_LAST                                                           = 3
} MDM_DB_VOD_CONTENT_QUERY;

/* added for backward compatibility of (16 bit to 32 bit) Hash key generator */
typedef enum  {
    // Hash key generator type
    MDM_DB_HASH_KEY_UNDEF         = -1,
    MDM_DB_HASH_KEY_16            = 0,    /* Hash key in 16 bit format */
    MDM_DB_HASH_KEY_32            = 1,    /* Hash key in 32 bit format */
    MDM_DB_HASH_KEY_64            = 2,    /* Hash key in 64 bit format-for future */
    MDM_DB_HASH_KEY_LAST
} MDM_DB_HASH_KEY_TYPE;

/* Generic database handles */
typedef void * MDM_DBE_HANDLE;
typedef void * MDM_DB_HANDLE;

typedef MDM_INT_STATUS (*MDM_DB_PrepStmtCallBack)(
                                                void *pContext,
                                                int32_t num_line,
                                                const char** strVal,
                                                const int32_t *strLen,
                                                const int32_t *intVal,
                                                void *result);

typedef int32_t (*MDM_DBEX_SQLCallBack )(
                            void* p_arg,
                            int32_t argc,
                            const char** str_val,
                            const int32_t* str_len,
                            const int32_t* int_val,
                            void* result);

/* Structure to initialise the database engine */
typedef struct _MDM_DBE_CONFIG_
{
    uint16_t max_number_of_db_files;    /* Maximum number of database files (in parallel) to be supported */
} MDM_DBE_CONFIG;

/* The data type and its value to be bind */
typedef struct _MDM_DBE_BIND_
{
    MDM_DBE_BIND_TYPE type;     /*!< Type of value held in @a value */
    union
    {
        uint32_t        integer;    /* Integer value for binding */
        const char*     string;     /* String value for binding */
        const uint8_t*  blob;       /* Blob (binary) value for binding */
    } value;

    uint32_t length;                /* Length bind values - used only for string and blob types */
} MDM_DBE_BIND;

/* The bind information hold the number of values to be binded */
typedef struct _DBE_BIND_INFO_
{
    MDM_DBE_BIND *      binds;      /* Values with respective data type */
    uint32_t            num_binds;  /* Num of binds in reference */
} DBE_BIND_INFO;

/* Structure to hold details for each DB client like Thumbnail, channel logo etc.
 * dont change the arrangement of this structure variable as because
 * all client has the same structure with same variable arrangement.
 */
typedef struct _MDM_DBE_SQLITE_INFO_
{
    MDM_DBE_CLIENT_TYPE     client_type;        /* Client type: TNL/CHL */
    uint16_t                num_cfg_queries;
    uint16_t                num_toc_queries;
    uint16_t                num_vod_queries;
    char **                 config_file_queries;
    char **                 toc_file_queries;
    char **                 vod_queries;
    MDM_DBEX_SQLCallBack    sql_callback;
} MDM_DBE_SQLITE_INFO;

/* Structure to hold details for each DB file like Thumbnail, channel logo
 *  and its respective prepare statement handle etc. */
typedef struct _SQLITE_DB_HANDLE_
{
    MDM_DBE_CLIENT_TYPE         client_type;        /* Client type: TNL/CHL */
    MDM_DBE_FILE_TYPE           file_type;          /* File type i.e, config / ToC */
    DBENGINE_API_DbContext *    db_context;         /* DB context */
    char **                     db_queries;         /* DB queries, it points to const static array */
    uint16_t                    num_of_prep_stmts;  /* Maximum number of queries */
    DBENGINE_API_Stmt **        prep_stmt_handle;   /* Current active prepare statement handles */
} SQLITE_DB_HANDLE;

/* Structure to hold the callback of the Thumbnail, channel logo
 *  and its respective data etc. */
typedef struct _MDM_DBE_RETRIVAL_INFO_
{
    void *              output_data;    /* Record informatiion will be filled in this buffer */
    MDM_DBE_FILE_TYPE   db_file_type;   /* File type i.e, config / ToC */
} MDM_DBE_RETRIVAL_INFO;

/* structure will hold the all toc field for channel logo */
typedef struct _MDM_CHL_TOC_SCHEMA_
{
    uint16_t        onid;
    uint16_t        tsid;
    uint16_t        sid;
    uint32_t        image_type;
    uint32_t        row_id;
    uint32_t        asset_size;
    uint32_t        status_flags;
    uint32_t        activation_dateTime;
    int32_t         instance;
    uint8_t *       download_url;
} MDM_CHL_TOC_SCHEMA;

/* structure will hold all information about config table for channel logo */
typedef struct _MDM_CHL_CFG_SCHEMA_
{
    uint32_t    onid;       /* schema for Channel logo I way */
    uint32_t    tsid;
    uint32_t    sid;
    uint32_t    region_id; /* schema for Channel logo II way */
    int32_t     instance;
    uint32_t    xml_version;
    uint32_t    schema_version; /* common schema values */
    uint8_t*    mime_type;
    bool        download_status;
} MDM_CHL_CFG_SCHEMA;

typedef struct _MDM_TNL_TOC_SCHEMA_
{
    uint32_t    unique_row_id;
    uint8_t *   download_url;
    uint32_t    hash_key;
    uint32_t    asset_size;
    uint32_t    status_flags;
    uint32_t    access_time;
    uint32_t    download_time;
}MDM_TNL_TOC_SCHEMA;

typedef struct _MDM_TNL_CFG_SCHEMA_
{
    uint32_t    schema_version;
    uint8_t     region_id[32];
    uint8_t     catalogue_id[32];
    uint8_t     bouquet_id[32];
    uint8_t     version[32];
    uint32_t    download_status;
    uint32_t    toc_version;
} MDM_TNL_CFG_SCHEMA;

typedef struct _MDM_VOD_CONTROL_FILE_SCHEMA_
{
    uint32_t    file_schema_version;
    uint32_t    db_schema_version;
    uint32_t    db_version;
    uint8_t     region_id[32];
    uint8_t     catalogue_id[32];
    uint8_t     bouquet_id[32];
    uint8_t     version[32];			/* CMDC Version string */
    uint8_t     lang[4];
    uint8_t     db_file_name[15]; 		/* MDM_VOD_DB_NAME_LENGTH */
    uint32_t    next_update_time;
    uint32_t    image_download_status;
    uint32_t    db_download_status;
    uint32_t    enc_db_download_time;
    uint32_t    ctrl_file_version;
    uint32_t    toc_build_time;
    uint32_t    enc_compressedDB_file_size;
    uint32_t    enc_uncompressedDB_file_size;
    uint32_t    enc_last_update_check_time;
} MDM_VOD_CONTROL_FILE_SCHEMA;

/* structure will hold the prepare statement handle for particular query */
typedef struct {
    uint32_t id;
    DBENGINE_API_Stmt *prep_stmt_handle;
} MDM_DB_QUERY_STRUCT;

/* structure will hold file handle & query handle */
typedef struct db_file_handle
{
    DBENGINE_API_DbContext* file_handle;
    MDM_DB_QUERY_STRUCT *   query_handle_db;
} DB_FILE_HANDLE;

/* structure will hold all query & db handle for particular table (like cfg, toc) */
typedef struct _DB_FILE_INFO_
{
    uint32_t         max_files;
    DB_FILE_HANDLE * f_db_file;
} DB_FILE_INFO;

/*****************************************************************************
 *  Function Name : MDM_DBE_Init
 *****************************************************************************/
 /*!
 *  \brief          This Function allocates the data structure which is required
 *                  to manage database engine
 *
 *  \param[in]      dbe_config : reference which will hold no of data structure to
 *                               be allocated
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_Init(
                        MDM_DBE_CONFIG * dbe_config);

/*****************************************************************************
 *  Function Name : MDM_DBE_Term
 *****************************************************************************/
 /*!
 *  \brief          This function will Delete all the data structure which are used
 *                  for database engine
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - terminated successfully.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_Term(void);

/*****************************************************************************
 *  Function Name : MDM_DBE_Register
 *****************************************************************************/
 /*!
 *  \brief          This function will give the dbe handle to called based on
 *                  client type
 *
 *  \param[in]      client_type       : it could be TNL,CHL...
 *  \param[out]     dbe_handle        : database engine handle which will be returned to
 *                                      caller based on client type
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - if invalid client type is given.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_Register(
                    MDM_DBE_CLIENT_TYPE     client_type,
                    MDM_DBE_HANDLE *        dbe_handle);

MDM_INT_STATUS MDM_DBE_DeRegister(
                    MDM_DBE_HANDLE * dbe_handle);

/*****************************************************************************
 *  Function Name : MDM_DBE_OpenDB
 *****************************************************************************/
 /*!
 *  \brief          This function open the Database file
 *
 *  \param[in]      dbe_handle      : dbe handle of specific client
 *  \param[in]      db_file_name    : database file name
 *  \param[in]      db_file_type    : file type could be toc/cfg
 *  \param[out]     db_handle       : particular database file handle
 *                                     it could be toc/cfg)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_OpenDB(
                    MDM_DBE_HANDLE      dbe_handle,
                    uint8_t*            db_file_name,
                    MDM_DBE_FILE_TYPE   db_file_type,
                    MDM_DB_HANDLE *     db_handle);

/*****************************************************************************
 *  Function Name : MDM_DBE_CloseDB
 *****************************************************************************/
 /*!
 *  \brief          This Function Close the data base file based on given db handle
 *
 *  \param[in]      db_handle    : particular database file handle( it could be toc/cfg)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_CloseDB(
                    MDM_DB_HANDLE      db_handle);

/*****************************************************************************
 *  Function Name : MDM_DBE_Execute
 *****************************************************************************/
 /*!
 *  \brief          This function is used to execute the given query statement
 *
 *  \param[in]      dbe_handle        : dbe handle of specific client
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \param[out]     output_data       : record information will be filled in this
 *                                      data structure
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during bind or execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_Execute(
                    MDM_DBE_HANDLE      dbe_handle,
                    MDM_DB_HANDLE       db_file_handle,
                    uint16_t            query_statement,
                    void *              output_data);

/*****************************************************************************
 *  Function Name : MDM_DBE_GetNextRecord
 *****************************************************************************/
 /*!
 *  \brief          This function is used to fetch a next record. Some time we need
 *                  to fetch database information record by record. assume, during
 *                  image download, we need to pickup a record and go for download and
 *                  again we need to fetch another record to download. Once all the
 *                  record read is over,this api will take care of reset prepare stmt
 *
 *  \param[in]      dbe_handle        : dbe handle of specific client
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *  \param[in]      query_statement   : specific enum value of query
 *  \param[out]     output_data       : next record information will be filled in this
 *                                      data structure
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK   - a record read is successful.
 *                  MDM_INT_STATUS_DB_READ_OVER - read is over and no more record to read
 *                  MDM_INT_STATUS_NOT_OK - failed to read
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetNextRecord(
                                MDM_DBE_HANDLE      dbe_handle,
                                MDM_DB_HANDLE       db_file_handle,
                                uint16_t            query_statement,
                                void *              output_data);

/*****************************************************************************
 *  Function Name : MDM_DBE_ExecBind
 *****************************************************************************/
 /*!
 *  \brief          This function will bind required input data to the given prepare stmt
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[in]      bind_info       : which has the bind value as well no of values to be binded
 *
 *  \param[in]      query_statement : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - if all values are binded successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occurred during binding.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_ExecBind(
                        MDM_DB_HANDLE       db_file_handle,
                        DBE_BIND_INFO*      bind_info,
                        uint16_t            query_statement);

/*****************************************************************************
 *  Function Name : MDM_DBE_GetRowCount
 *****************************************************************************/
 /*!
 *  \brief          This function is used to get number of records from the db based on
 *                  query statement
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[out]     row_count         : total row count will be filled
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetRowCount(
                    MDM_DB_HANDLE       db_file_handle,
                    uint32_t*           row_count,
                    uint16_t            query_statement);

/*****************************************************************************
 *  Function Name : MDM_DBE_GetRowCountWithoutLock
 *****************************************************************************/
 /*!
 *  \brief          This function is used to get number of records from the db based on
 *                  query statement . Before calling this function for caller should have acquired mutex i.e., it can be done by binding.
 *                   Clients are only executing the SQL query and not binding any value since SQL Query is not expecting any value to be bind.
 *                       Hence we are just increasing mutex count.This will allow multiple take to access the same prepare statement handle which
 *                      will cause the sqlite crash issue.
 *..................P.S: This should be used only if it not acquired mutex prior to calling
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *
 *  \param[out]     row_count         : total row count will be filled
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetRowCountWithoutLock(
                    MDM_DB_HANDLE       db_file_handle,
                    uint32_t*           row_count,
                    uint16_t            query_statement);

/*****************************************************************************
 *  Function Name : MDM_DBE_GetMaxDataLength
 *****************************************************************************/
 /*!
 *  \brief          This function is used to get max length of a field data
 *
 *  \param[in]      db_file_handle    : particular file handle
 *
 *  \param[out]     data_length         : max data length will be filled
 *
 *  \param[in]      query_statement   : specific enum value of query
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - error occured during execution
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetMaxDataLength(
                    MDM_DB_HANDLE       db_file_handle,
                    uint32_t*           data_length,
                    uint16_t            query_statement);

/*****************************************************************************
 *  Function Name : MDM_DBE_IsFilePresent
 *****************************************************************************/
 /*!
 *  \brief          This Function check whether given index database file
 *                  present in the file system. caller has to provide
 *                  file name prefix with file system.
 *                  e.g., BFS:// , OFS:// , HDD:// etc.
 *
 *  \param[in]      file_name : database file name which we want to
 *                              check
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - if file present.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - if file is not present.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_IsFilePresent(
                    const uint8_t*   file_name);

MDM_DBE_SQLITE_INFO* MDM_DBE_CHL_GetData(void);

MDM_DBE_SQLITE_INFO* MDM_DBE_TNL_GetData(void);

MDM_INT_STATUS MDM_DBE_ResetStmt(MDM_DB_HANDLE db_file_handle,uint16_t query_statement);

MDM_DBE_CLIENT_TYPE MDM_DBE_GetClientType(MDM_DB_HANDLE db_file_handle);

MDM_INT_STATUS MDM_DBE_LockDbAccessMutex(MDM_DBE_CLIENT_TYPE mdm_dbe_client_type);

MDM_INT_STATUS MDM_DBE_UnLockDbAccessMutex(MDM_DBE_CLIENT_TYPE mdm_dbe_client_type);



/*****************************************************************************
 *  Function Name : MDM_DBE_GetChangedLinecountExecute
 *****************************************************************************/
 /*!
 *  \brief          This Function is used to check the Number of Affected Rows as part of SQLite Operation.
 *
 *  \param[in]      db_file_handle    : particular file handle( it could be toc/cfg)
 *  \param[in]      query_statement   : specific enum value of query
 *  \param[out]     line_changes       : The Number of Rows that Got affected by the SQLLite statement/operation.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *****************************************************************************/
MDM_INT_STATUS MDM_DBE_GetChangedLinecountExecute(
                                                               MDM_DB_HANDLE      db_file_handle,
                                                               uint16_t           query_statement,
                                                               uint32_t           *line_changes);

#endif /* __INC_MDM_DBE__ */

