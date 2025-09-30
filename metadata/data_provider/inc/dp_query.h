/*****************************************************************************
*  Copyright (c) 2013  : Cisco Video Technologies Pvt Ltd.,
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DP Interface
*  Task/Module Name    : Interfaces for Planner/Service/Event Properties
*
*  Description         : DP communication info for clients
*
*                      :
******************************************************************************/

#ifndef _DP_QUERY_H_
#define _DP_QUERY_H_

#define CATALOG_SOURCE_NVRAM                (0x00000001UL)
#define CATALOG_SOURCE_CATALOG              (0x00000002UL)
#define CATALOG_SOURCE_PLANNER              (0x00000004UL)

/*!
 *  Table selection
 */
typedef enum _dbp_db_type_
{
    PVRDB_DB_TYPE_PLANNER,
    PVRDB_DB_TYPE_TRANSCODE,
    PVRDB_DB_TYPE_SIGNUP,
    PVRDB_DB_TYPE_TRANS_SIGNUP,
    PVRDB_DB_TYPE_DELETED,
    PVRDB_DB_TYPE_POSTER,
    PVRDB_DB_TYPE_MAX
} DBP_DB_TYPE;


/*!
 *  Prepare statement selection. Dependent on Table selection
 *  Currently supported for Planner only.
 */
typedef enum _pvrdb_sql_prepare_stmt_idx
{
    PVRDB_SQL_PREPARE_STMT_GET_CONTENT                      = 0,    /* Prepare statement index for get content  */
    PVRDB_SQL_PREPARE_STMT_GET_CDS_PROP_BY_PROGID           = 1,    /* Prepare statement index for CDS response */
    PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID     = 2,    /* Prepare statement index for getting content only XDB props */
    PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_TEMP_FLAG             = 3,    /* Prepare statement index for getting content with temp flag */
    PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_EVENT_REF_START_TIME  = 4,    /* Prepare statement index for getting content using Event
                                                                           reference and start time. */
    PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_NO_MEDIA_INFO_STORED  = 5,    /* Prepare statement index for getting content which dont have media property set. */
    PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_STRATERGY_REMINDER    = 6,    /* Prepare statement index for getting content by stratergy reminder */
    PVRDB_SQL_PREPARE_STMT_SIZE
} DBP_PREPARE_STMT_IDX;

typedef enum _transdb_sql_prepare_stmt_idx
{
    TRANSDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID         = 0,    /* Prepare statement index for get content  */

    TRANSDB_SQL_PREPARE_STMT_SIZE
} TRANSDB_SQL_PREPARE_STMT_IDX;

typedef enum _dbp_program_strategy_
{
    DBP_PROGRAM_STRATEGY_REMIND,
    DBP_PROGRAM_STRATEGY_RECORD,
    DBP_PROGRAM_STRATEGY_MAX
}DBP_PROGRAM_STRATEGY;

/*!
 *  Struct to carry property values in/out of DP
 */
#ifdef ENABLE_LP64_SUPPORT
typedef struct _dp_xi64_
{
    int            val[2];             /* val[0] holds LSB and val[1] holds MSB */
} DP_XI64;
#else
typedef struct _dp_xi64_
{
    long            val[2];             /* val[0] holds LSB and val[1] holds MSB */
} DP_XI64;

#endif

typedef struct _char_value_
{
    unsigned long   length;
    unsigned char   *char_value;        /* name, synopsis, etc., depends on MW_MAX_ defines from the project */
} CHAR_VALUE;

typedef struct _priv_value_
{
    unsigned long   size;
    void            *priv_value;        /* private data such as structures and binary arrays */
} PRIV_VALUE;

/*!
 * DP_CONTENT_PROPERTY_VALUE to hold the value for DP_CONTENT_PROPERTY
 */
typedef union _dp_content_property_value_
{
    unsigned long   integer_value;      /* Boolean is also placed here */
    CHAR_VALUE      char_value;         /* name, synopsis, etc., depends on MW_MAX_ defines from the project */
    PRIV_VALUE      priv_value;         /* Reference of Structure or Union associated to the property */
    DP_XI64         dbp_xi64;           /* Equivalent to XI64 */
} DP_CONTENT_PROPERTY_VALUE;

/*!
 * PPVR_API_Content_Property_Value to hold the value for DP_CONTENT_PROPERTY
 */
typedef union _dp_content_res_prop_value_
{
    unsigned long   *integer_value;     /* Boolean is also placed here */
    PRIV_VALUE      priv_value;         /* Reference of Structure or Union associated to the property */
    CHAR_VALUE      char_value;         /* name, synopsis, etc., depends on MW_MAX_ defines from the project */
    DP_XI64         *dbp_xi64;          /* Equivalent to XI64 */
} DP_CONTENT_RES_PROP_VALUE;

/*!
 * DP_CONTENT_RESULT_PROPERTY to get properties for a given content
 */
typedef struct _dp_content_result_property_
{
    unsigned long   pvr_property_id;            /* EMD Property ID (E_XCATALOG_PROP_) available in x37_ctlg.h */
    DP_CONTENT_RES_PROP_VALUE *property_value;  /* Value to hold for the above pvr_property_id */
} DP_CONTENT_RESULT_PROPERTY;

/*!
 * DP_CONTENT_PROPERTY to get/set properties for a given content
 */
typedef struct _dp_content_property_
{
    unsigned long   pvr_property_id;            /* EMD Property ID */
    DP_CONTENT_PROPERTY_VALUE property_value;   /* Value to hold for the above pvr_property_id */
} DP_CONTENT_PROPERTY;

/*!
 * DP_CONTENT_ELEMENT to hold the list of properties for the content
 */
typedef struct _dp_content_element_
{
    unsigned long   num_of_properties;          /* Number of properties for the content */
    DP_CONTENT_PROPERTY *content_property;      /* Content property list with the list size of 'num_of_properties' */
} DP_CONTENT_ELEMENT;


/*!
 *  DP_CONTENT_REQUEST to
 *  request the content property by
 *  providing the list of filters, index, sort.
 *
 *  Order of the structure members are:
 *  SELECT (COLUMN_NAME_LIST) WHERE (CONDITION_LIST) ORDER_BY (COL_NAME) LIMIT (INT) OFFSET (INT);
 */

typedef struct _dp_content_req_prop_
{
  unsigned long     num_props;          /* Number of required properties */
  unsigned long     *prop_id_list;      /* List of pvr_property_ids with the list size of 'num_of_required_properties' */
} DP_CONTENT_REQ_PROP;

typedef int (*DP_SQL_EXEC_RESULTS_CALLBACK_FN) (void *user_data,
                                                   int argc,
                                                   char* argv,
                                                   char** azColName);

typedef struct _dp_content_request_
{
    DP_CONTENT_REQ_PROP content_req_prop;   /* Refer : DP_CONTENT_REQ_PROP */
    DP_CONTENT_ELEMENT filter_content;  /* Where condition in EMD_PLANNER_PROP format to filter events. Default is AND */
    unsigned char   *filter_str;        /* Where condition to filter events. Alternate to filter_content */
    unsigned char   *sql_str;           /* the complete sql query, used by DBP_GetContentBySqlQuery interface */
    DBP_DB_TYPE     db_type;            /* Table Selection */
    DBP_PREPARE_STMT_IDX prep_stmt_idx; /* Prepare statement selection */
    unsigned long   sort_type;          /* Sort type available as E_XSORT_ in x37_ctlg.h  */
    unsigned long   num_of_req_results; /* Number of required contents. To know the total_count: use DBP_GetContentCount(); */
    unsigned long   start_index;        /* Index to begin with. */
    unsigned long   source;             /* Sources to deletef from like CATALOG_SOURCE_NVRAM, CATALOG_SOURCE_CATALOG, CATALOG_SOURCE_PLANNER */
} DP_CONTENT_REQUEST;

/* DP_CONTENT_RESULT - filled by PPVR for the matching results of DP_CONTENT_RESULT */
typedef struct _dp_content_result_
{
    unsigned long   total_available_results;        /* Total Number of results avialable for the matching filters in the request */
    unsigned long   num_of_results_filled;          /* Number of results filled by PPVR */
    DP_CONTENT_RES_PROP_VALUE *content_res_props;   /* result elements */
    DP_SQL_EXEC_RESULTS_CALLBACK_FN resultCB;       /* client callback to update any virtual property*/
} DP_CONTENT_RESULT;

typedef struct _dp_content_request_result_
{
    DP_CONTENT_REQUEST    *request;
    DP_CONTENT_RESULT     *result;
} DP_CONTENT_REQUEST_RESULT;


/*!
 * DBP - Planner
 */
#define DBP_XI64                    DP_XI64
#define DBP_CONTENT_ELEMENT         DP_CONTENT_ELEMENT
#define DBP_CONTENT_RESULT          DP_CONTENT_RESULT
#define DBP_CONTENT_REQUEST         DP_CONTENT_REQUEST
#define DBP_CONTENT_RESULT_PROPERTY DP_CONTENT_RESULT_PROPERTY
#define DBP_CONTENT_PROPERTY        DP_CONTENT_PROPERTY
#define DBP_CONTENT_RES_PROP_VALUE  DP_CONTENT_RES_PROP_VALUE
#define DBP_CONTENT_REQUEST_RESULT  DP_CONTENT_REQUEST_RESULT
#define DBP_CONTENT_REQ_PROP        DP_CONTENT_REQ_PROP

/*!
 * DBP - XTV
 */
#define DBP_SIGNUP_CONTENT_REQUEST  DP_CONTENT_REQUEST
#define DBP_SIGNUP_CONTENT_ELEMENT  DP_CONTENT_ELEMENT
#define DBP_SIGNUP_CONTENT_REQ_PROP DP_CONTENT_REQ_PROP
#define DBP_SIGNUP_CONTENT_PROPERTY DP_CONTENT_PROPERTY
#define DBP_XTV_CONTENT_ELEMENT     DP_CONTENT_ELEMENT
#define DBP_XTV_CONTENT_PROP_VALUE  DP_CONTENT_PROPERTY_VALUE
#define DBP_XTV_CONTENT_PROPERTY    DP_CONTENT_PROPERTY
#define DBP_SIGNUP_CONTENT_REQUEST_RESULT DP_CONTENT_REQUEST_RESULT

/*!
 *  Below Macros are defined to simplify the initialization for the clients.
 *  Please refer lps_dp_book.c for sample code
 */

#define INVALID_EMD_PLANNER_PROP_MAX                    (0xFFFFFFFF)
#define INITIALIZE_EMD_PLANNER_PROP                     {INVALID_EMD_PLANNER_PROP_MAX}
#define INITIALIZE_DBP_CONTENT_REQUEST_RESULT           {NULL, NULL}
#define INITIALIZE_DBP_CONTENT_RESULT                   {0, 0, NULL,NULL}
#define INITIALIZE_DBP_CONTENT_REQUEST                  {{0, NULL},{0, NULL}, NULL, NULL, PVRDB_DB_TYPE_PLANNER, PVRDB_SQL_PREPARE_STMT_GET_CONTENT, 0, 0, 0}
#define INITIALIZE_DBP_CONTENT_REQ_PROP                 {0, NULL}
#define INITIALIZE_DBP_CONTENT_ELEMENT                  {0, NULL}
#define INITIALIZE_DBP_CONTENT_PROPERTY                 {INVALID_EMD_PLANNER_PROP_MAX, {0}}
#define INITIALIZE_DBP_CONTENT_RESULT_PROPERTY          {INVALID_EMD_PLANNER_PROP_MAX, NULL}
#define INITIALIZE_DBP_CONTENT_RES_PROP_VALUE           {0}
#define INITIALIZE_DBP_CONTENT_PROPERTY_VALUE           {0}
#define INITIALIZE_DBP_SIGNUP_CONTENT_REQUEST           INITIALIZE_DBP_CONTENT_REQUEST
#define INITIALIZE_DBP_DELETE_REQUEST                   {NULL, 0}

/*!
 *  Below Macros are used for assigning the values in the array elements of Content Structures.
 *  Please refer lps_dp_book.c for sample code
 */
#define DBP_UPDATE_PROP_ID(BASE,VALUE,OFFSET) BASE[OFFSET] = VALUE; \
                                                            OFFSET += 1;

#define DBP_UPDATE_INT_CONTENT_PROP(BASE,PROP_ID,PROP_ID_VALUE,OFFSET)  BASE[OFFSET].pvr_property_id = PROP_ID; \
                                                                        BASE[OFFSET].property_value.integer_value = (ULONG)PROP_ID_VALUE; \
                                                                        OFFSET += 1;

#define DBP_UPDATE_CHAR_CONTENT_PROP(BASE,PROP_ID,PROP_ID_VALUE,SIZE,OFFSET)    BASE[OFFSET].pvr_property_id = PROP_ID; \
                                                                                BASE[OFFSET].property_value.char_value.char_value = (UBYTE *)PROP_ID_VALUE; \
                                                                                BASE[OFFSET].property_value.char_value.length = SIZE; \
                                                                                OFFSET += 1;

#define DBP_UPDATE_PRIV_CONTENT_PROP(BASE,PROP_ID,PROP_ID_VALUE,SIZE,OFFSET)    BASE[OFFSET].pvr_property_id = PROP_ID; \
                                                                                BASE[OFFSET].property_value.priv_value.priv_value = (void *)PROP_ID_VALUE; \
                                                                                BASE[OFFSET].property_value.priv_value.size = SIZE; \
                                                                                OFFSET += 1;

#define DBP_UPDATE_INT_CONTENT_RES_PROP(BASE,VALUE,OFFSET)  BASE[OFFSET].integer_value = (ULONG *)VALUE; \
                                                            OFFSET += 1;

#define DBP_UPDATE_PRIV_CONTENT_RES_PROP(BASE,VALUE,SIZE,OFFSET)    BASE[OFFSET].priv_value.priv_value = (void *)VALUE; \
                                                                    BASE[OFFSET].priv_value.size = SIZE; \
                                                                    OFFSET += 1;

#define DBP_UPDATE_CHAR_CONTENT_RES_PROP(BASE,VALUE,LENGTH,OFFSET)  BASE[OFFSET].char_value.char_value = (UBYTE *)VALUE; \
                                                                    BASE[OFFSET].char_value.length = LENGTH; \
                                                                    OFFSET += 1;

/* Deprecated valued */
#define PVRDB_SQL_PREPARE_STMT_IDX DBP_PREPARE_STMT_IDX

#endif /* _DP_QUERY_H_ */

