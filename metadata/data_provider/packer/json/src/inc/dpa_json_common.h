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
*  File Name           : dpa_json_common.h
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 13-Aug-2013
*
*  Description         : This file provides the common interfaces required
*                        to the internal module
*
******************************************************************************/

#ifndef DPA_JSON_COMMON_H_
#define DPA_JSON_COMMON_H_


/******************************************************************************
###############################################################################
#                             Defines                                         #
###############################################################################
******************************************************************************/
#ifdef METADATA_SIMULATOR
#else
extern DIAG_LOG_uiSegmentId_t  g_dp_diag_segment_id;
#endif

#define CONFIG_FILE   "vwss.cfg"
#define DPA_CONFIG_FILE "dpa.cfg"
#define DP_THREADPOOL_CONFIG_FILE       "thread_pool_config.cfg"
#define DP_THREADPOOL_SECTION_NAME      "DP_SYSTEMUTIL_THREAD"


/* Common Defines for Database */
#define EVNET_DB_FILE_NAME_PREFIX           "db_event"
#define EVENT_TABLE_NAME                    "event_table_"
#define EVNET_DB_FILE_NAME_EXTN             "db"

/*This deviation is for pccompile/CUnit*/
#ifndef EVENT_DB_DB_FILE_SYSTEM_IDENTIFIER
#define EVENT_DB_DB_FILE_SYSTEM_IDENTIFIER  "/mnt/ram/"
#endif

#define SERVICE_EVENT_MAP_DB                "db_se_map.db"
#define SERVICE_EVENT_MAP_TABLE_NAME        "se_map_table"
#define MAP_DB_ALIAS_NAME                   "mapdb"
#define SERVICE_TABLE_NAME             "service"
#define SERVICE_DB                   "db_service.db"
#define PVR_DB                              "planner.db"

#define AS                                  " AS "
#define COMMA                               ","
#define TILD                                  " ~ "
#define COLON                               ":"

#define DB_FILE_SYSTEM                      "unix"
#define MAX_SELECT_FIELD_QUERY_SIZE         1024
#define MAX_QUERY_SIZE                      7000
#define MAX_CONTENT_QUERY_SIZE              14000
#define MAX_DB_FILE_NAME_SIZE               64
#define MAX_ATTACH_QUERY_LENGTH             128
#define MAX_DETACH_QUERY_LENGTH             128
#define MAX_LENGTH                          64
#define MAX_SERVICE_IDS_LENGTH              512
#define MAX_SRS_REC_DB_SELECT_FLD_BUFF_SIZE 512

#define MAX_FACET_QUERY_SIZE				40000
#define ADD_AND         1
#define ADD_OR          0

#define COMMA_DELIMITER             ','
#define BACKLASH_DELIMITER          '/'
#define TILT_DELIMITER              '~'
#define INVALID_ID					(-1)

#define EXTRACT_CHANNEL_URI(params) (ULONG)(params&0xFFFFL),\
                                (ULONG)((params>>16)&0xFFFFL),\
                                (ULONG)((params>>32)&0xFFFFL)

#define EXTRACT_EVENT_URI(params) (ULONG)(params&0xFFFFL),\
                                (ULONG)((params>>16)&0xFFFFL),\
                                (ULONG)((params>>32)&0xFFFFL),\
                                (ULONG)((params>>48)&0xFFFFL)

#define FORM_TRIPLET(onid, tsid, sid) (((unsigned long long)sid << 32) \
    | ((unsigned long long)tsid << 16) | ((unsigned long long)onid))

#define SET_ERROR_MESSAGE(status, status_msg, error, error_msg)    \
	status = status_msg; strcpy(error, error_msg);

/*Enabled for testing purpose,will be removed later */
#define DEMO_TESTING_ENABLE
#define DUMMY_REGION_VALUE              "24960"

/* HTTP Error Code for JSON */
#define HTTP_CODE_SUCCESS                        200

#if 0 /* To support Test App[also EPG sometimes] using Http code 200 instead of 204 for data unavailable */
#define HTTP_CODE_DATA_UNAVAILABLE              204
#else
#define HTTP_CODE_DATA_UNAVAILABLE              200
#endif

#define HTTP_CODE_BAD_REQUEST                    400
#define HTTP_CODE_MANDATORY_PARAM_MISSING      400
#define HTTP_CODE_INTERNAL_ERROR                500

#define METHOD_GET          "GET"
#define METHOD_SET          "SET"

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/


/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
typedef struct _DPA_CONFIG_PARAMS_
{
    /* Holds max no of prepared statemetns which read from dpa.cfg file */
    USHORT max_prepare_statement_sets;
    
} DPA_CONFIG_PARAMS;

/******************************************************************************
###############################################################################
#                               Extern Section.                         #
###############################################################################
******************************************************************************/
extern DPA_CONFIG_PARAMS dpa_config_params;


/******************************************************************************
###############################################################################
#                               Defines Section.                              #
###############################################################################
******************************************************************************/

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/******************************************************************************
 *  Function Name : DPA_JSON_Malloc
 *****************************************************************************/
 /*!
 *  \brief          This function used alloc memory from memory pool
 *
 *  \param[IN]      size of memory needed
 *
 *  \param[OUT]     None
 *
 *  \return         allocated pointer
 *
 *  \pre            None
 *
 *  \post           None
 *
 *****************************************************************************/
#ifdef ENABLE_VWS_MEMORY_PROFILING
void * DPA_JSON_Malloc_Debug(const char *file, const char *func, long line, ULONG size);
#define DPA_JSON_Malloc(size) DPA_JSON_Malloc_Debug(__FILE__, __func__, __LINE__, size)
#else
void * DPA_JSON_Malloc(ULONG size);
#endif

/******************************************************************************
 *  Function Name : DPA_JSON_Free
 *****************************************************************************/
 /*!
 *  \brief          This function used to free the allocated memory from the
 *                  memory pool
 *
 *  \param[IN]      allocated pointer
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
#ifdef ENABLE_VWS_MEMORY_PROFILING
SYSTEM_STATUS DPA_JSON_Free_Debug(const char *file, const char *func, long line, void *ptr);
#define DPA_JSON_Free(ptr) DPA_JSON_Free_Debug(__FILE__, __func__, __LINE__, ptr)
#else
SYSTEM_STATUS DPA_JSON_Free(void *pointer);
#endif


BOOLEAN IsValidRequest(DPA_JSON_REQUEST_PARAMS *request_params);

UBYTE *UnescapeString(UBYTE *url, USHORT *length);

SYSTEM_STATUS ParseGenreToQuery(const UBYTE *param_value,
                                                USHORT param_value_len,
                                                USHORT *genre,
                                                USHORT *sub_genre);

SYSTEM_STATUS ParseDateTimeToQuery(const UBYTE *param_value,
                                                        USHORT param_value_len,
                                                        ULONG *window_start_time,
                                                        ULONG *window_end_time);

SYSTEM_STATUS ParseServiceListToQuery(const UBYTE* param_value,
                                            USHORT param_value_len,
                                            UBYTE **service_list);

SYSTEM_STATUS ParseSortType( const UBYTE* param_value,
                                            USHORT param_value_len,
                                            CMDC_SORT_ORDER *sort_order);

SYSTEM_STATUS ParseDirectionParam(const UBYTE* param_value, USHORT param_value_len,
                                            CMDC_SORT_DIRECTION *direction);

SYSTEM_STATUS ParseServiceDeliveryType(const UBYTE* param_value,
                                            USHORT param_value_len,
                                            CMDC_SERVICE_DELIVERY_VALUE_TYPE *service_del_type);

SYSTEM_STATUS ParseSearchCriteriaParameter(const UBYTE *path,
                                     const UBYTE *param_value,
                                            USHORT param_value_len,
                                            CMDC_SEARCH_CRITERIA *search_criteria);

SYSTEM_STATUS ParseRequestFilterParameters(const UBYTE *param_value,
                                            USHORT param_value_len,
                                            CMDC_REQUEST *cmdc_req,
                                            CMDC_CONTENT_QUERY_TYPES *request_query_flags);

SYSTEM_STATUS ParseJumpToQuery(const UBYTE *param_value,
                                                USHORT param_value_len,
                                                UBYTE **jump_str);

SYSTEM_STATUS ParseRegionParam(const UBYTE *param_value,
                                            USHORT param_value_len,
                                            UBYTE **region);

SYSTEM_STATUS InitJSONResponse(VWS_JSON_Context_t *json_resp,
                                            DPA_JSON_REQUEST_PARAMS *request_params);

SYSTEM_STATUS TermJSONResponse(VWS_JSON_Context_t *json_resp, UBYTE *sql_stmt, UBYTE *loc_sql_stmt);

SYSTEM_STATUS DPA_JSON_CMDC_ComposeJsonError(VWS_JSON_Context_t *json_resp,
                                SYSTEM_STATUS cmdc_err_status, UBYTE *error_source);

SYSTEM_STATUS FreeAllocatedMemoryForParsing(CMDC_REQUEST *cmdc_req_params);

#endif /* !DPA_JSON_COMMON_H_ */

