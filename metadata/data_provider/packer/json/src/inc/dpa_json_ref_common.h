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
*  File Name           : dpa_json_ref_common.h
*  Author              :
*  Originated          :
*
*  Description         : This file provides the common interfaces required
*                        to the internal module
*
******************************************************************************/

#ifndef DPA_JSON_REF_COMMON_H_
#define DPA_JSON_REF_COMMON_H_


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

#define MAX_FACET_QUERY_SIZE                40000
#define ADD_AND         1
#define ADD_OR          0

#define COMMA_DELIMITER             ','
#define BACKLASH_DELIMITER          '/'
#define TILT_DELIMITER              '~'
#define INVALID_ID                  (-1)

#define REF_DVB_HEX_FORMAT_SPECIFIER        "dvb://%hx.%hx.%hx;%hx"

#define EXTRACT_CHANNEL_URI(params) (ULONG)(params&0xFFFFL),\
                                (ULONG)((params>>16)&0xFFFFL),\
                                (ULONG)((params>>32)&0xFFFFL)

#define EXTRACT_EVENT_URI(params) (ULONG)(params&0xFFFFL),\
                                (ULONG)((params>>16)&0xFFFFL),\
                                (ULONG)((params>>32)&0xFFFFL),\
                                (ULONG)((params>>48)&0xFFFFL)

#define FORM_TRIPLET(onid, tsid, sid) (((unsigned long long)sid << 32) \
    | ((unsigned long long)tsid << 16) | ((unsigned long long)onid))

#define REF_IS_PARAM_PRESENT(src_param, in_param, src_param_len, indicator) \
    (src_param_len == strlen(in_param) \
        && ERR_IS_OK(strncmp_s((const char *)in_param, strlen(in_param), (const char *)src_param, src_param_len, &indicator)) \
        && !indicator)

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

#define JSON_FIELD_REF_OFFSET               "offset"
#define JSON_FIELD_REF_LIMIT                "limit"
#define JSON_FIELD_REF_EVENTS_LIMIT         "eventsLimit"
#define JSON_FIELD_REF_LOCATOR              "locator"
#define JSON_FIELD_REF_LOCATOR_START        "start"
#define JSON_FIELD_REF_LOCATOR_END          "end"
#define JSON_FIELD_REF_TOTAL                "total"
#define JSON_FIELD_REF_COUNT                "count"
#define JSON_FIELD_REF_DURATION             "duration"
#define JSON_FIELD_REF_START_DATE_TIME      "startDateTime"
#define JSON_FIELD_REF_SOURCE               "source"
#define JSON_FIELD_REF_SEARCH               "q"
#define JSON_FIELD_REF_GENREID              "genreId"
#define JSON_FIELD_REF_CHANNELTYPE          "channelType"
#define JSON_FIELD_REF_CHANNELID            "channelId"


/* Default limit is defined as per REF API Spec */
#define REF_MAX_LIMIT_DEFAULT_VALUE             10
#define REF_CHANNELS_MAX_LIMIT_DEFAULT_VALUE    40
#define REF_GRID_TIME_MAX_LIMIT_DEFAULT_VALUE    (4*60*60) /* In Seconds*/
#define REF_DEFAULT_GENRE_VALUE                 65535
#define REF_DEFAULT_CHANNELTYPE_VALUE           65535
#define REF_DEFAULT_SERVICE_IN_ACTIVE_PROFILE_VALUE 65535

#define REF_MAX_LIMIT_MINIMUM_VALUE             1
#define REF_MAX_PAGE_ITEMS_COUNT                255

#define NO_OF_BYTES_IN_KILO_BYTES               1024

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/

typedef USHORT SQLITE3_STATUS;

typedef enum _DPA_REF_REQUEST_TYPE_
{
    DPA_REF_REQUEST_TYPE_INVALID     = 0U, /*!< Undefined value. */

    DPA_REF_REQUEST_TYPE_PLANNER     = 1U,

    DPA_REF_REQUEST_TYPE_LAST_VALUE
} DPA_REF_REQUEST_TYPE;

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/

/******************************************************************************
###############################################################################
#                               Extern Section.                         #
###############################################################################
******************************************************************************/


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

/******************************************************************************
 *  Function Name : UnescapeString
 *****************************************************************************/
 /*!
 *  \brief          This function used to unescape the url string for the
 *                  special character handling
 *
 *  \param[IN]      url pointer and length of the url
 *
 *  \return         Updated uri
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/

UBYTE *UnescapeString(UBYTE *url, USHORT *length);

#endif /* !DPA_JSON_COMMON_H_ */

