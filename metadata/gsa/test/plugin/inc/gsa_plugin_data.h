/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA
*  Task/Module Name    :
*  File Name           : gsa.h
*  Author              : Sankardas K
*  Originated          :
*
*  Description         : Interface of the GSA Engine
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _GSA_PLUGIN_DATA_H
#define _GSA_PLUGIN_DATA_H


typedef uint32_t PLUGIN_STRING_TYPE_SUPPORT;

#define PLUGIN_STRING_TYPE_SUPPORT_PLAIN_STRING      (0x01)
#define PLUGIN_STRING_TYPE_SUPPORT_SYSTEM_STRING     (0x02)

#define GSA_MAX_NUM_RESULT_SET                       (10)   /* There will be max 32 plugins and no would really use
                                                               1/4th of this */


typedef enum _plugin_behaviour
{
    PLUGIN_BEHAVIOUR_UNDEF,
    PLUGIN_BEHAVIOUR_PASS_SEARCH,
    PLUGIN_BEHAVIOUR_FAIL_SEARCH,       /* Search API should fail if configurd with this value */
    PLUGIN_BEHAVIOUR_PARTIAL_SEARCH,
    PLUGIN_BEHAVIOUR_END,
    PLUGIN_BEHAVIOUR_INVALID_PARAM,
    PLUGIN_BEHAVIOUR_OUT_OF_MEMORY,
    PLUGIN_BEHAVIOUR_OUT_OF_RESOURCE,
    PLUGIN_BEHAVIOUR_NOT_READY
}PLUGIN_BEHAVIOUR;


typedef enum _plugin_partial_threshold_support
{
    PLUGIN_PARTIAL_THRESHOLD_SUPPORT_UNDEF,
    PLUGIN_PARTIAL_THRESHOLD_SUPPORT_ENABLE,
    PLUGIN_PARTIAL_THRESHOLD_SUPPORT_DISABLE,
    PLUGIN_PARTIAL_THRESHOLD_SUPPORT_NO_COMPLETE,
    PLUGIN_PARTIAL_THRESHOLD_SUPPORT_END
}PLUGIN_PARTIAL_THRESHOLD_SUPPORT;
typedef enum
{
    PLUGIN_AUTO_COMPLETE_SUPPORT_UNDEF,
    PLUGIN_AUTO_COMPLETE_SUPPORT_DISABLE,
    PLUGIN_AUTO_COMPLETE_SUPPORT_ENABLE,
    PLUGIN_AUTO_COMPLETE_SUPPORT_LAST_VALUE
}PLUGIN_AUTO_COMPLETE_SUPPORT;

typedef enum
{
    PLUGIN_AUTO_COMPLETE_API_STATUS_UNDEF,
    PLUGIN_AUTO_COMPLETE_API_START_SUCCESS,
    PLUGIN_AUTO_COMPLETE_API_START_FAILED,
    PLUGIN_AUTO_COMPLETE_API_STOP_SUCCESS,
    PLUGIN_AUTO_COMPLETE_API_STOP_FAILED,
    PLUGIN_AUTO_COMPLETE_API_START_SUCCESS_LESS_RESULTS,
    PLUGIN_AUTO_COMPLETE_API_STATUS_LAST_VALUE
}PLUGIN_AUTO_COMPLETE_API_STATUS;
/* New enum added to see if offline search needs to be enabled*/
typedef enum
{
    PLUGIN_OFFLINE_SEARCH_UNDEF,
    PLUGIN_OFFLINE_SEARCH_DISABLE,
    PLUGIN_OFFLINE_SEARCH_ENABLE,
    PLUGIN_OFFLINE_SEARCH_ENABLE_COMPLETE,
    PLUGIN_OFFLINE_SEARCH_LAST_VALUE
}PLUGIN_OFFLINE_SEARCH;

typedef enum
{
    PLUGIN_RETREIVE_STATUS_UNDEF,
    PLUGIN_RETREIVE_STATUS_PASS,
    PLUGIN_RETREIVE_STATUS_FAIL
}PLUGIN_RETREIVE_STATUS;

typedef enum
{
    PLUGIN_STRING_TYPE_SYSTEM_STRING,
    PLUGIN_STRING_TYPE_PLAIN_STRING
}PLUGIN_STRING_TYPE;

typedef enum
{
    PLUGIN_SORT_ORDER_ASCENDING,
    PLUGIN_SORT_ORDER_DESCENDING
}PLUGIN_SORT_ORDER;

typedef struct _plugin_config
{
    struct
    {
        PLUGIN_BEHAVIOUR                    api_behaviour;
        PLUGIN_PARTIAL_THRESHOLD_SUPPORT    partial_thr_support;
        PLUGIN_AUTO_COMPLETE_SUPPORT        auto_complete_support;
        uint32_t                            callback_delay_milli_sec;
        PLUGIN_STRING_TYPE_SUPPORT          string_support;
        uint32_t                            num_sessions;
        PLUGIN_AUTO_COMPLETE_API_STATUS     ac_api_behaviour;
        PLUGIN_OFFLINE_SEARCH               offline_search_mode;
        uint32_t                            notify_complete_value;
        PLUGIN_RETREIVE_STATUS              plugin_retreive_status;
        bool                                plugin_validation_fail_flag;
        bool                                plugin_start_search_pass;
    }behaviour;

    struct
    {
        GSA_SEARCH_SOURCE         search_source;

        GSA_PARAM_TYPE_AND_SOURCE *criteria_supported;
        uint32_t num_criteria_supported;

        GSA_PLUGIN_SOURCE_ORDERING_CAPABILITY sourceOrdering;
        GSA_SORT_CRITERIA_LIST sort_criteria_list;
        uint32_t num_simultaneous_sort_fields;

        GSA_SEARCH_LANGUAGE language;
        GSA_SEARCH_CHAR_ENCODING encoding;
    }capability;

    uint32_t plugin_id;

    PLUGIN_STRING_TYPE plugin_support;
    PLUGIN_SORT_ORDER plugin_sort_order;
}PLUGIN_CONFIG;





typedef struct _gsa_plugin_data
{
    char        *pName;
    uint32_t    price;
    uint32_t    startTime;
    GSA_SEARCH_SOURCE  source;
}GSA_PLUGIN_DATA;

typedef struct _gsa_plugin_query_data
{
    char *str;
    uint32_t int_value;
}GSA_PLUGIN_QUERY_DATA;


typedef struct _gsa_result_data_set
{
    GSA_PLUGIN_DATA *data_element;
    uint32_t        num_data_element;
}GSA_RESULT_DATA_SET;
typedef struct _gsa_result_data_set_query
{
    GSA_PLUGIN_QUERY_DATA *data_element;
    uint32_t        num_str_element;
    uint32_t        num_int_element;
}GSA_RESULT_DATA_SET_QUERY;
#if 0
typedef struct query_data_
{
    uint32_t        int_value;      /*!< @brief Interger Data. */
    char *string;                   /*!< @brief String defined using SYSTEM STRING Library. */
    GSA_AGGREGATE_DATA aggr_data;   /*!< @this is can be used for serialized system locator. . */
}query_data;
typedef struct _gsa_result_data_query_set
{
    GSA_PARAM_TYPE      param;
    GSA_SEARCH_SOURCE   source_mask;
    uint32_t            num_query_results;
    query_data          data;
}GSA_RESULT_DATA_QUERY_SET;
#endif
typedef struct _gsa_result_data_query_set
{
    GSA_PARAM_TYPE      param;
    GSA_SEARCH_SOURCE   source_mask;
    uint32_t            num_query_results;
    GSA_PLUGIN_QUERY_DATA *data_element_query;
}GSA_RESULT_DATA_QUERY_SET;


/*
    IMPORTANT :: Number of GSA_RESULT_DATA_SET used in any SEARCH_RESULT should
    be equal to number of plugins ussed for that session and +1 for expected
    result set.
*/
typedef struct _gsa_search_results
{
    GSA_RESULT_DATA_SET *result_set[GSA_MAX_NUM_RESULT_SET + 1];     /* +1 is for the expected rsult set that Test function gets to cross check */
    uint32_t num_result_set;
}GSA_SEARCH_RESULTS;

typedef struct _gsa_search_query_results
{
    GSA_RESULT_DATA_SET_QUERY *result_set_query[GSA_MAX_NUM_RESULT_SET + 1];     /* +1 is for the expected rsult set that Test function gets to cross check */
    uint32_t num_result_set;
}GSA_SEARCH_QUERY_RESULTS;
typedef enum
{
    GSA_TEST_SEARCH_NORAML_1_RESULT_1,
    GSA_TEST_SEARCH_NORAML_1_DATA_1,
    GSA_TEST_SEARCH_NORAML_1_AVAILABILITY_1,
    GSA_TEST_SEARCH_RELEVENCY_SOURCE_DESCENDING,
    GSA_TEST_SEARCH_RELEVENCY_SOURCE_ASCENDING,
    GSA_TEST_SEARCH_NORAML_1_EXPANSION,
    GSA_TEST_SEARCH_NORAML_1_QUERY_1,
    GSA_TEST_SEARCH_SPECIAL_CHRONOLOGICAL,
    GSA_TEST_SEARCH_VIDEO_FORMAT,
    GSA_TEST_SEARCH_CAROUSEL_MODE, /* 20 result elements are fixed */
    GSA_TEST_SEARCH_LOGICAL_CHANNEL_NUNMBER,
    GSA_TEST_SEARCH_POPULARITY_RATING,
    GSA_TEST_SEARCH_EXHIBITION_TIME,
    GSA_TEST_SEARCH_DOWNLOAD_END_TIME,
    GSA_TEST_SEARCH_RECORDED_DURATION,
    GSA_TEST_SEARCH_RETRIEVAL_PLUGIN1_FAILURE,
    GSA_TEST_SEARCH_RETRIEVAL_PLUGIN1_CB_FAILURE,
    GSA_TEST_SEARCH_RETRIEVAL_PLUGIN1_CB_TIMEOUT,
    GSA_TEST_SEARCH_RETRIEVAL_PLUGIN2_FAILURE,
    GSA_TEST_SEARCH_RETRIEVAL_PLUGIN2_CB_FAILURE,
    GSA_TEST_SEARCH_RETRIEVAL_PLUGIN2_CB_TIMEOUT,
    GSA_TEST_SEARCH_SKIP_COUNT,
    GSA_TEST_SEARCH_SERIES_FIRST,
    GSA_TEST_LAST_VALUE
}TEST_CASE_LIST;


// from pcdb_plugin.h
#define EVENT_TYPE_UNDEF					(0x00)
#define EVENT_TYPE_PDL						(0x01)
#define EVENT_TYPE_PUSH						(0x02)
#define EVENT_TYPE_REC						(0x04)

/*mask bits for gsrs (genre,sub_genre,rating,stream definition)*/
#define GENRE_MASK                           (0xFF000000)
#define SUB_GENRE_MASK                       (0x00FF0000)
#define RATING_MASK                          (0x0000FF00)
#define STREAM_DEF_TYPE_MASK                 (0x000000FF)

/*shift bits for gsrs for inserting into sqlite table */
#define GENRE_SHIFT_BITS                     (24)
#define SUB_GENRE_SHIFT_BITS                 (16)
#define RATING_SHIFT_BITS                    (8)
#define STREAM_DEF_TYPE_SHIFT_BITS           (0)

/*mask bits for exracting
genre/subgenre information from catalog */
#define GENRE_BITS							(0x000000F0)
#define SUB_GENRE_BITS						(0x0000000F)
#define GENRE_SHIFT 						(0x04) /*shift bits for exracting
													genre information from catalog */

#define MAX_URL_LENGTH					 (64)
#define MAX_SYNOPSIS_LENGTH					 (255)

#endif


