/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA CMDC Plugin
*  Task/Module Name    : Internal Functions Implementation
*  File Name           :
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/time.h>

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemconfig.h"
#include "systemlang.h"
#include "diag_log.h"
#include "semaphore.h"

/* API includes */
#include "gsa.h"
#include "gsa_plugin.h"
#include "cmdc_api_pb.h"
#include "cmdc_api_util.h"

/* Internal Includes */
#include "gsa_cmdc_plugin_int.h"
#include "gsa_cmdc_plugin_cfg.h"
#include "gsa_cmdc_plugin_mem.h"
#include "gsa_cmdc_plugin_handler.h"
#include "gsa_cmdc_plugin_cu.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

#define GSA_CMDC_PLUGIN_MAX_STRING_LEN              (128U)
#define GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE    (0xFFFFFFFFU)
#define GSA_CMDC_PLUGIN_DEFAULT_SYNCSEM_WAITTIME    (3000U)
#define GSA_CMDC_PLUGIN_NUM_RETRIEVAL_FILTERS       (5U)
#define GSA_CMDC_PLUGIN_MAX_BYTES_PER_CHAR          (4U)
#define GSA_CMDC_PLUGIN_MAX_EXPAND_COUNT            (50U)

#define GSA_CMDC_PLUGIN_CHECK_BIT_SET(a,b)          ((a & b) == b)
#define GSA_CMDC_PLUGIN_GENRE_SUBGENRE_SEPARATOR     '~'
#define GSA_CMDC_PLUGIN_BASE_16                     (16U)
#define GSA_CMDC_PLUGIN_INVALID_CMDC_SOURCE         (0U)
#define GSA_CMDC_PLUGIN_ENGLISH_SYS_LANG_CODE       ("eng")

/* Defines for genre and sub-genre bit masks */
#define GSA_CMDC_PLUGIN_LSB_UPPER_NIBBLE_MASK       0x000000F0U
#define GSA_CMDC_PLUGIN_LSB_LOWER_NIBBLE_MASK       0x0000000FU

#define GSA_CMDC_PLUGIN_MAX_NUM_MATCHING_OBJECTS    (1U)

#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
#define GSA_CMDC_PLUGIN_MAX_NUM_MEDIA_LOGO_URLS    (2U)
#endif

/* Defines for broadcast date time */
#define GSA_CMDC_PLUGIN_FULL_WINDOW_DATE_SIZE       (24*3600*15)
#define GSA_CMDC_PLUGIN_MAX_SCHEDULE_DEPTH          (15U)
#define GSA_CMDC_PLUGIN_HOURS_IN_DAY                (24U)
#define GSA_CMDC_PLUGIN_MAX_BROADCAST_TIME_STR_LEN  (28U)

#define GSA_CMDC_PLUGIN_MAX_VIDEO_FORMATS           (4)         /*This has to be incremented for every addition of new video format in cmdc_api_pb.h */

CMDC_API_PropertyCollection_Handle          g_gsa_cmdc_plugin_search_prop_col_hdl = CMDC_API_INVALID_HANDLE;
CMDC_API_PropertyCollection_Handle          g_gsa_cmdc_plugin_query_prop_col_hdl = CMDC_API_INVALID_HANDLE;

extern DIAG_LOG_uiSegmentId_t g_gsa_cmdc_plugin_diagsegId;
extern SYSTEMUTIL_CTX_Context g_gsa_cmdc_plugin_context;

static SYSTEMUTIL_THR_Mutex_t f_gsa_cmdc_plugin_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static sem_t f_gsa_cmdc_plugin_sync_sem;

static CMDC_API_AvailabilityStatus_t f_availability_status = CMDC_API_AVAILABLE;

static uint32_t f_search_prop_list[] =
{
    CMDC_API_PROPERTY_CONTENT_I_TYPE,
    CMDC_API_PROPERTY_CONTENT_B_ADULT,
    CMDC_API_PROPERTY_CONTENT_I_SOURCE,
    CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
    CMDC_API_PROPERTY_CONTENT_S_TITLE,
    CMDC_API_PROPERTY_CONTENT_S_GENRE,
    CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
    CMDC_API_PROPERTY_CONTENT_I_DURATION,
    CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER,
    CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER,
    CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR,
    CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
    CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
    CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
    CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
    CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR,
    CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
    CMDC_API_PROPERTY_CONTENT_S_LOCATOR,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID,
    CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
    CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
    CMDC_API_PROPERTY_CONTENT_B_CATCH_UP,

#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
    /* Need confirmation on this */
    CMDC_API_PROPERTY_CONTENT_S_SORT_TITLE,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_RECORDING_ID,
    CMDC_API_PROPERTY_CONTENT_S_EPISODE_DISPLAY_STRING,
    CMDC_API_PROPERTY_CONTENT_S_SERIES_DISPLAY_STRING,
    CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,
#endif

    CMDC_API_PROPERTY_CONTENT_SYSTIME_EXHIBITION_DATETIME,
    CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
    CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE,
    CMDC_API_PROPERTY_CONTENT_SYSTIME_DATE_TIME_ADDED
};

static uint32_t f_autocomplete_prop_list[] =
{
    CMDC_API_PROPERTY_SUGGESTION_OBJECT_KEYWORD,
    CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS,
    CMDC_API_PROPERTY_FACET_OBJECT_TEXT_FACET_VALUE
};

static uint32_t f_param_query_prop_list[] =
{
    CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
    CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_NUM_OF_CONTENTS,
    CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL,
    CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_I_NUM_OF_CONTENTS,
    CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_S_BROADCASTER,
    CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_I_NUM_OF_CONTENTS,
    CMDC_API_PROPERTY_GENRE_FACET_VALUE_S_GENRE,
    CMDC_API_PROPERTY_GENRE_FACET_VALUE_I_NUM_OF_CONTENTS,
    CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE,
    CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_NUM_OF_CONTENTS,
    CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT,
    CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_NUM_OF_CONTENTS,
    CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_S_BROADCAST_DATETIME,
    CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_I_NUM_OF_CONTENTS,
    CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE,
    CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_I_NUM_OF_CONTENTS,
    CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_S_PROVIDER_GROUP,
    CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_I_NUM_OF_CONTENTS
};

static uint32_t f_autocomplete_multiword_prop_list[] =
{
    CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_RESPONSE_OBJECT,
    CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_S_SUGGESTIONS
};

static uint32_t f_autocomplete_labeled_suggestion_prop_list[] =
{
    CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_OBJECT,
    CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_TITLE,
    CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_CAST,
    CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_KEYWORD
};

typedef struct gsa_cmdc_plugin_facet_property_and_param_t
{
    GSA_PARAM_TYPE paramType;
    uint32_t act_child_obj_type;
}GSA_CMDC_PLUGIN_FACET_PROPERTY_AND_PARAM_TYPE;

#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
typedef struct gsa_cmdc_plugin_media_url_list
{
    uint32_t                        url_media_type;
    SYSTEMSTRING_Handle             url_string_handle;
}GSA_CMDC_PLUGIN_MEDIA_URL_LIST;
#endif

static GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION f_gsa_cmdc_plugin_autocomplete_session[GSA_CMDC_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS];
static GSA_CMDC_PLUGIN_SEARCH_SESSION f_gsa_cmdc_plugin_search_session[GSA_CMDC_PLUGIN_MAX_SEARCH_SESSIONS];
static GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION f_gsa_cmdc_plugin_query_session[GSA_CMDC_PLUGIN_MAX_QUERY_SESSIONS];

static uint32_t f_gsa_cmdc_plugin_session_handle = 0;

/* Static functions */
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_AllocMemForAggregateParams(GSA_PARAMETER_BAG_PARAMETER *aggr_param_bag);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetAggregateDataFilters(GSA_PARAMETER_BAG_PARAMETER *aggr_param_bag,
                                                                          GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria);

static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_GetGenreSubGenre(SYSTEMSTRING_Handle genre_string,
                                                          uint8_t *genre,
                                                          uint8_t *sub_genre);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_GetContentBits(SYSTEMSTRING_Handle string_handle,
                                                                 uint8_t *content_info);

static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_InsertGSASearchResultInDlist(CMDC_API_Object_Handle content_handle,
                                                                      GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                                      bool append_flag);

static void GSA_CMDC_plugin_SetCriteriaFlagFilters(CMDC_API_Request_Handle request_handle,
                                                   GSA_PARAM_TYPE param_type,
                                                   uint32_t criteria_flags);

static void GSA_CMDC_Plugin_InitComputeFilters(GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO *compute_filter_ptr);

static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_UpdateComputeFilter(GSA_PARAMETER_BAG_PARAMETER *filter_param,
                                                             GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO *compute_filter_ptr);

static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_SetCMDCRangeFilters(CMDC_API_Request_Handle request_handle,
                                                             GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO *compute_filter_ptr);

static void GSA_CMDC_Plugin_CreateGenreSubgenreSysString(GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO *compute_filters,
                                                         SYSTEMSTRING_Handle *genre_subgenre_sysstr);

static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_FormGSAVODSearchResult(CMDC_API_Object_Handle content_handle,
                                                                GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                                GSA_RESULT_ELEM *search_result);

static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_FormGSASISearchResult(CMDC_API_Object_Handle content_handle,
                                                               GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                               GSA_RESULT_ELEM *search_result);

static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_FormGSADVRSearchResult(CMDC_API_Object_Handle content_handle,
                                                                GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                                GSA_RESULT_ELEM *search_result);

static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_FormGSAGroupSearchResult(CMDC_API_Object_Handle content_handle,
                                                                  GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                                  GSA_RESULT_ELEM *search_result);

static void GSA_CMDC_Plugin_ExtractThumbnailURL(GSA_PARAMETER_BAG criteria_bag,
                                                        CMDC_API_Object_Handle content_handle,
                                                        SYSTEMSTRING_Handle *tn_url_str_handle);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_FreeAggregateParamMem(GSA_PARAMETER_BAG_PARAMETER *aggr_param_bag);


static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ProcessCMDCFacetProperty(GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session,
                                                                          CMDC_API_Object_Handle  parent_handle,
                                                                          CMDC_API_Object_Handle  *child_handle,
                                                                           GSA_CMDC_PLUGIN_FACET_PROPERTY_AND_PARAM_TYPE type,
                                                                          uint32_t num_elements,
                                                                          GSA_PARAM_TYPE  *param);

static void GSA_CMDC_Plugin_SetCMDCStringFilterParams(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria,
                                                                         GSA_SEARCH_STRING_FIELDS search_string_field,
                                                                         SYSTEMSTRING_Handle search_string);

static void GSA_CMDC_Plugin_SetTextFacetFilterParams(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria,
                                                     GSA_SEARCH_STRING_FIELDS search_string_field,
                                                     uint32_t prefix_match_type);

static void GSA_CMDC_Plugin_SetRules(GSA_SEARCH_ORIGIN search_origin,
                                                  uint8_t* classif_id,
                                                  SYSTEMSTRING_Handle *relevancy_str_handle);

static void GSA_CMDC_Plugin_SetSortRelevancy(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria,
                                                             SYSTEMSTRING_Handle *relevancy_str_handle);

static bool GSA_CMDC_Plugin_IsSortTypeCombinable(GSA_SORT_FIELD sort_field_type);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_PLUGIN_SetClassificationIDFilter(GSA_PARAMETER_BAG_PARAMETER *aggr_param_bag,
                                                                            CMDC_API_Request_Handle request_handle);

static void GSA_CMDC_Plugin_ListSort(GSA_RESULT_PARAM_VALUE *pValid_params, uint32_t nb_params );

static void GSA_CMDC_Plugin_SwapData(uint32_t *data1,uint32_t *data2);
static void GSA_CMDC_Plugin_Qsort(void *pValid_params, uint32_t start_index, uint32_t nb_param);

static CMDC_API_Retrieval_Type_t GSA_CMDC_Plugin_ConvertGSARecommendTypeToCMDCType(GSA_RECOMMENDATION_TYPE gsa_type);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetDirectionFilter(GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                                                     GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                                     CMDC_API_Request_Handle request_handle);

static void GSA_CMDC_Plugin_GetSingleTimeProperty(CMDC_API_Object_Handle object_handle,
                                                  uint32_t property_id,
                                                  SYSTEMTIME_TIMEDATE *time_value);

static void GSA_CMDC_Plugin_SetExtParambagIntProperty(GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
                                                      GSA_PARAM_TYPE param_type,
                                                      GSA_SEARCH_SOURCE_MASK source_mask,
                                                      uint32_t int_prop_value);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetClassificationKeyFilters(
                                                GSA_CLASSIFICATION_KEY_LIST *p_gsa_classification_keys,
                                                GSA_CMDC_PLUGIN_OPERATION_CRITERIA *p_operation_criteria);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetSearchStringInfoFilters(
                                                GSA_SEARCH_STRING_INFO *p_gsa_search_string_info,
                                                GSA_CMDC_PLUGIN_OPERATION_CRITERIA *p_operation_criteria);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetServiceIDFilters(
                                                    GSA_SERVICE_ID_LOCATOR_LIST *p_gsa_service_id_list,
                                                    GSA_CMDC_PLUGIN_OPERATION_CRITERIA *p_operation_criteria);

static void GSA_CMDC_Plugin_SetIsPurchasableFilter(CMDC_API_Request_Handle request_handle,
                                                uint32_t int_filter_value);

static void GSA_CMDC_Plugin_SetHasParentGroupFilter(CMDC_API_Request_Handle request_handle,
                                                        uint32_t int_filter_value);

static void GSA_CMDC_Plugin_SetExtParambagStringProperty(GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
                                                         GSA_PARAM_TYPE param_type,
                                                         GSA_SEARCH_SOURCE_MASK source_mask,
                                                         SYSTEMSTRING_Handle str_value);

static void GSA_CMDC_Plugin_SetEpisodeTitleParamBagProperty(CMDC_API_Object_Handle content_handle,
                                                            GSA_SEARCH_SOURCE_MASK source_mask,
                                                            GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag);

#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
static void GSA_CMDC_Plugin_SetEpisodeDisplayStringProperty(CMDC_API_Object_Handle content_handle,
                                                                        GSA_SEARCH_SOURCE_MASK source_mask,
                                                                        GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag);

static void GSA_CMDC_Plugin_SetSeriesDisplayStringProperty ( CMDC_API_Object_Handle content_handle,
                                                                        GSA_SEARCH_SOURCE_MASK source_mask,
                                                                        GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag);

static GSA_ASSET_MEDIA_URL_TYPE GSA_CMDC_PLUGIN_GetGSAMediaUrlType(uint32_t preferred_media_type);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_RetrieveMediaLogoUrl(CMDC_API_Object_Handle content_handle,
                                                                    uint32_t preferred_media_type,
                                                                    SYSTEMSTRING_Handle *url_string_handle);

#endif

static void GSA_CMDC_Plugin_SetSynopsisParamBagProperty( CMDC_API_Object_Handle content_handle,
                                                                        GSA_SEARCH_SOURCE_MASK source_mask,
                                                                        GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag);

static void GSA_CMDC_Plugin_SetMediaUrlInfoList(GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
                                                      CMDC_API_Object_Handle content_handle,
                                                      GSA_SEARCH_SOURCE_MASK source_mask);

static uint32_t GSA_CMDC_Plugin_CalculateRelevancyScore(CMDC_API_Object_Handle content_handle,
                                                        GSA_SEARCH_ORIGIN search_origin);

static void GSA_CMDC_Plugin_SetExtParambagPlainStringProperty(GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
                                                              GSA_PARAM_TYPE param_type,
                                                              GSA_SEARCH_SOURCE_MASK source_mask,
                                                              uint8_t *str_value,
                                                              uint32_t str_len);

#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
static void GSA_CMDC_Plugin_SetParentGroupId(CMDC_API_Object_Handle content_handle,
                                             GSA_SEARCH_SOURCE_MASK source_mask,
                                             GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag);

static void GSA_CMDC_Plugin_GetExtendedDesc(CMDC_API_Object_Handle content_handle,
                                            GSA_SEARCH_SOURCE_MASK source_mask,
                                            GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag);
#endif

static uint8_t GSA_CMDC_Plugin_HexByteToInt(uint8_t byteVal);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetBroadcastDateTimeFilters(CMDC_API_Request_Handle request_handle,
                                                                              SYSTEMTIME_TIMEDATE     start_time,
                                                                              SYSTEMTIME_TIMEDATE     end_time,
                                                                              SYSTEMTIME_TIMEDATE     range_start_time,
                                                                              SYSTEMTIME_TIMEDATE     range_end_time);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetBroadcastDateTimeFacets(CMDC_API_Request_Handle request_handle,
                                                                             GSA_PARAMETER_BAG       query_bag,
                                                                             GSA_PARAM_TYPE          param_type,
                                                                             GSA_SEARCH_SOURCE       source_mask);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_BroadcastFilterGetTime(SYSTEMTIME_TIMEDATE *event_time,
                                                                bool                start_time_flag);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_BroadcastFilterGetTimeRange(SYSTEMTIME_TIMEDATE range_time,
                                                                              SYSTEMTIME_TIMEDATE event_time,
                                                                              SYSTEMTIME_TIMEDATE *time_arrray,
                                                                              uint32_t            nb_day,
                                                                              bool                start_time_flag);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_BroadcastFacetGetTime(GSA_PARAMETER_BAG_PARAMETER *param_config,
                                                                        SYSTEMTIME_TIMEDATE         *time_arrray,
                                                                        uint32_t                    nb_day,
                                                                        bool                        start_time_flag);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_BroadcastFacetGetTimeRange(CMDC_API_Request_Handle request_handle,
                                                                             SYSTEMTIME_TIMEDATE     *time_array,
                                                                             uint32_t                nb_day,
                                                                             bool                    start_time_flag);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_ProcessFacetTime(SYSTEMSTRING_Handle string_prop_data,
                                                                   CMDC_API_Content_Filter_BroadcastDateTime_Type_t *facet_time);
static GSA_CONTENT_ENTITLEMENT_STATUS GSA_CMDC_Plugin_GetEntitlementStatus(CMDC_API_Object_Handle content_handle);

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_postCMDCResponse(CMDC_API_Notify_Response_t *response,
                                                                   GSA_CMDC_Plugin_WorkHandler handler,
                                                                   GSA_CMDC_PLUGIN_EV_TYPE     ev_type);

static bool GSA_CMDC_Plugin_IsFilterSet(GSA_PARAM_TYPE  param,GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria);

static uint32_t GSA_CMDC_Plugin_GetContentSearchFieldType(uint32_t property_id);
static GSA_ERROR_SOURCE GSA_CMDC_Plugin_ConvertCMDCErrorSourceToGSAType(CMDC_API_Error_Source_t cmdc_error_source);
static GSA_ERROR_ID GSA_CMDC_Plugin_ConvertCMDCErrorIDToGSAType(CMDC_API_Error_Id_t cmdc_error_id);
static void GetContentDrmAtributes (CMDC_API_Object_Handle content_handle , uint32_t *asset_flags);



/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_MutexInit
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MutexInit(void)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;
#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
    SYSTEM_STATUS init_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_MutexInit");

    init_status = SYSTEMUTIL_THR_MutexInit(&f_gsa_cmdc_plugin_mutex,
                                           NULL,
                                           NULL);

    status = (init_status == SYSTEMUTIL_STATUS_OK) ? GSA_CMDC_PLUGIN_STATUS_OK : GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_EXIT(status);
#endif /* EVOLUTION_GSA_CMDC_PLUGIN_CONFIG */
    return(status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SyncSemInit
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SyncSemInit(void)
{
    int32_t init_status;
    GSA_CMDC_PLUGIN_INT_STATUS status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SyncSemInit");

    init_status = (int32_t)sem_init(&f_gsa_cmdc_plugin_sync_sem,
                                    0,
                                    0U);

    status = (init_status == 0) ? GSA_CMDC_PLUGIN_STATUS_OK : GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_EXIT(status);
    return(status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_MutexLock
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MutexLock(void)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS sys_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_MutexLock");

    sys_status = SYSTEMUTIL_THR_MutexLock(&f_gsa_cmdc_plugin_mutex);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        GCPL_DBG_ERROR(("Pending on f_gsa_cmdc_plugin_mutex returned sys_status = %d", sys_status));
        status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }

    GCPL_DBG_EXIT(status);
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_MutexUnlock
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MutexUnlock(void)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS sys_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_MutexUnlock");

    sys_status = SYSTEMUTIL_THR_MutexUnlock(&f_gsa_cmdc_plugin_mutex);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        GCPL_DBG_ERROR(("posting on f_gsa_cmdc_plugin_mutex returned error  sys_status = %d \n", sys_status));
        status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }

    GCPL_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SyncSemWait
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SyncSemWait(void)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;
    int sem_status = -1;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SyncSemWait");

    sem_status = sem_wait(&f_gsa_cmdc_plugin_sync_sem);

    if(0U != (uint32_t)sem_status)
    {
        GCPL_DBG_ERROR(("sem_wait failed sem_status 0x%x\n", sem_status));
        status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }

    GCPL_DBG_EXIT(status);
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SyncSemPost
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SyncSemPost(void)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;
    int sem_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SyncSemPost");

    sem_status = sem_post(&f_gsa_cmdc_plugin_sync_sem);
    if(0 != sem_status)
    {
        GCPL_DBG_ERROR(("Sem posting failed sem_status 0x%x\n", sem_status));
        status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }

    GCPL_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_MutexDestroy
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MutexDestroy(void)
{
    SYSTEM_STATUS term_status;
    GSA_CMDC_PLUGIN_INT_STATUS status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_MutexDestroy");

    term_status = SYSTEMUTIL_THR_MutexDestroy(&f_gsa_cmdc_plugin_mutex);

    status = (term_status == SYSTEMUTIL_STATUS_OK) ? GSA_CMDC_PLUGIN_STATUS_OK : GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_EXIT(status);
    return(status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SyncSemDestroy
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SyncSemDestroy(void)
{
    int32_t term_status;
    GSA_CMDC_PLUGIN_INT_STATUS status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SyncSemDestroy");

    term_status = (int32_t)(SYSTEM_STATUS)sem_destroy(&f_gsa_cmdc_plugin_sync_sem);

    status = (term_status == 0) ? GSA_CMDC_PLUGIN_STATUS_OK : GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_EXIT(status);
    return(status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GenerateSessionHandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
uint32_t GSA_CMDC_Plugin_GenerateSessionHandle(void)
{
    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GenerateSessionHandle");

    GSA_CMDC_Plugin_MutexLock();

    ++f_gsa_cmdc_plugin_session_handle;

    if(0 == f_gsa_cmdc_plugin_session_handle)
    {
        ++f_gsa_cmdc_plugin_session_handle;
    }
    else if(0xFFFFFFFFU == f_gsa_cmdc_plugin_session_handle)
    {
        f_gsa_cmdc_plugin_session_handle += 2;
    }
    else
    {
        GCPL_DBG_INFO(("The session handle has been generated"));
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_INFO((" generated handle %d", f_gsa_cmdc_plugin_session_handle));

    GCPL_DBG_EXIT(0);
    return(f_gsa_cmdc_plugin_session_handle);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetFreeAutocompleteSession
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void GSA_CMDC_Plugin_GetFreeAutocompleteSession(GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION **p_autcomplete_session)
{
    uint8_t sess_index = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetFreeAutocompleteSession");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U; sess_index < GSA_CMDC_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS; sess_index++)
    {
        if(!f_gsa_cmdc_plugin_autocomplete_session[sess_index].in_use)
        {
            memset(&f_gsa_cmdc_plugin_autocomplete_session[sess_index], 0x0, sizeof(GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION));
            f_gsa_cmdc_plugin_autocomplete_session[sess_index].in_use = true;
            f_gsa_cmdc_plugin_autocomplete_session[sess_index].state = GSA_CMDC_PLUGIN_AC_STATE_CREATED;

            *p_autcomplete_session = &f_gsa_cmdc_plugin_autocomplete_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(*p_autcomplete_session);
    return;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetAutocompleteSessDetailsByReqHandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *GSA_CMDC_Plugin_GetAutocompleteSessDetailsByReqHandle(CMDC_API_Request_Handle request_handle)
{
    uint8_t sess_index = 0U;
    GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *p_autocomplete_session = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetAutocompleteSessDetailsByReqHandle");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U; sess_index < GSA_CMDC_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS; sess_index++)
    {
        if((f_gsa_cmdc_plugin_autocomplete_session[sess_index].cmdc_request_handle == request_handle)
            &&(f_gsa_cmdc_plugin_autocomplete_session[sess_index].in_use))
        {
            p_autocomplete_session = &f_gsa_cmdc_plugin_autocomplete_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(p_autocomplete_session);
    return(p_autocomplete_session);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetAutocompleteSessionDetails
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *GSA_CMDC_Plugin_GetAutocompleteSessionDetails(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle)
{
    uint8_t sess_index = 0U;
    GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *p_autocomplete_session = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetAutocompleteSessionDetails");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U; sess_index < GSA_CMDC_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS; sess_index++)
    {
        if((f_gsa_cmdc_plugin_autocomplete_session[sess_index].session_handle == autocomplete_handle)
            &&(f_gsa_cmdc_plugin_autocomplete_session[sess_index].in_use))
        {
            p_autocomplete_session = &f_gsa_cmdc_plugin_autocomplete_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(p_autocomplete_session);
    return(p_autocomplete_session);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetFreeSearchSession
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void GSA_CMDC_Plugin_GetFreeSearchSession(GSA_CMDC_PLUGIN_SEARCH_SESSION **p_search_session)
{
    uint8_t sess_index = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetFreeSearchSession");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U; sess_index < GSA_CMDC_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
    {
        if(!f_gsa_cmdc_plugin_search_session[sess_index].in_use)
        {
            memset(&f_gsa_cmdc_plugin_search_session[sess_index], 0x0, sizeof(GSA_CMDC_PLUGIN_SEARCH_SESSION));
            f_gsa_cmdc_plugin_search_session[sess_index].in_use = true;
            f_gsa_cmdc_plugin_search_session[sess_index].state = GSA_CMDC_PLUGIN_SEARCH_STATE_INVALID;

            *p_search_session = &f_gsa_cmdc_plugin_search_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(*p_search_session);
    return;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetFreeQuerySession
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_GetFreeQuerySession(GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION **p_query_session)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint8_t sess_index = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetFreeQuerySession");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U;sess_index < GSA_CMDC_PLUGIN_MAX_QUERY_SESSIONS; sess_index++)
    {
        if(!f_gsa_cmdc_plugin_query_session[sess_index].in_use)
        {
            *p_query_session = &f_gsa_cmdc_plugin_query_session[sess_index];
            f_gsa_cmdc_plugin_query_session[sess_index].state = GSA_CMDC_PLUGIN_QUERY_STATE_INVALID;
            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(cmdc_plugin_status);

    return(cmdc_plugin_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetQuerySessDetailsByReqHandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *GSA_CMDC_Plugin_GetQuerySessDetailsByReqHandle(CMDC_API_Request_Handle request_handle)
{
    uint8_t sess_index = 0U;
    GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *p_query_session = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetQuerySessDetailsByReqHandle");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U;sess_index < GSA_CMDC_PLUGIN_MAX_QUERY_SESSIONS; sess_index++)
    {
        if ((f_gsa_cmdc_plugin_query_session[sess_index].cmdc_request_handle == request_handle)
            &&(f_gsa_cmdc_plugin_query_session[sess_index].in_use))
        {
            p_query_session = &f_gsa_cmdc_plugin_query_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_INFO(("p_query_session %d", p_query_session));

    GCPL_DBG_EXIT(0);

    return(p_query_session);
}



/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetSearchSessDetailsByReqHandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_SEARCH_SESSION *GSA_CMDC_Plugin_GetSearchSessDetailsByReqHandle(CMDC_API_Request_Handle request_handle)
{
    uint8_t sess_index = 0U;
    GSA_CMDC_PLUGIN_SEARCH_SESSION *p_search_session = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetSearchSessDetailsByReqHandle");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U; sess_index < GSA_CMDC_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
    {
        if(((f_gsa_cmdc_plugin_search_session[sess_index].cmdc_search_req_handle == request_handle)
            ||(f_gsa_cmdc_plugin_search_session[sess_index].cmdc_expand_req_handle == request_handle))
            &&(f_gsa_cmdc_plugin_search_session[sess_index].in_use))
        {
            p_search_session = &f_gsa_cmdc_plugin_search_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(p_search_session);
    return(p_search_session);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetSearchSessionDetails
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_SEARCH_SESSION *GSA_CMDC_Plugin_GetSearchSessionDetails(GSA_PLUGIN_SEARCH_HANDLE search_handle)
{
    uint8_t sess_index = 0U;
    GSA_CMDC_PLUGIN_SEARCH_SESSION *p_search_session = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetSearchSessionDetails");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U; sess_index < GSA_CMDC_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
    {
        if((f_gsa_cmdc_plugin_search_session[sess_index].session_handle == search_handle)
            && (f_gsa_cmdc_plugin_search_session[sess_index].in_use))
        {
            p_search_session = &f_gsa_cmdc_plugin_search_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(p_search_session);
    return(p_search_session);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetQuerySessionDetails
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *GSA_CMDC_Plugin_GetQuerySessionDetails(GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle)
{
    uint8_t sess_index = 0U;
    GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *p_query_session = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetQuerySessionDetails");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U;sess_index < GSA_CMDC_PLUGIN_MAX_QUERY_SESSIONS; sess_index++)
    {
        if((f_gsa_cmdc_plugin_query_session[sess_index].session_handle == query_handle)
            &&(f_gsa_cmdc_plugin_query_session[sess_index].in_use))
        {
            p_query_session = &f_gsa_cmdc_plugin_query_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_INFO(("p_query_session 0x%x", p_query_session));
    GCPL_DBG_EXIT(0);

    return(p_query_session);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_AllocMemForAggregateParams
*
******************************************************************************/
/*!
*  \brief           This function will allocate memory for aggregate parameter
*                   data.
*
*  \param[in]       aggr_param_bag - Reference to param bag parameter structure.
*
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_AllocMemForAggregateParams(GSA_PARAMETER_BAG_PARAMETER *aggr_param_bag)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    void *p_data = NULL;
    uint32_t data_len = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_AllocMemForAggregateParams");

    if(NULL != aggr_param_bag)
    {
        switch(aggr_param_bag->type)
        {
            case GSA_PARAM_TYPE_AUDIO_LANG:
            case GSA_PARAM_TYPE_SUBTITLE_LANG:
            case GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG:
            {
                p_data = GSA_CMDC_Plugin_Malloc(sizeof(SYSTEMLANG_ISO639));
                data_len = sizeof(SYSTEMLANG_ISO639);
            }
            break;

            case GSA_PARAM_TYPE_SI_SERVICE:
            case GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR:
            {
                p_data = GSA_CMDC_Plugin_Malloc(sizeof(GSA_LOCATOR));
                data_len = sizeof(GSA_LOCATOR);
            }
            break;

            case GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST:
            {
                p_data = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CONTENT_IDENTIFIER_LIST));
                data_len = sizeof(GSA_CONTENT_IDENTIFIER_LIST);
            }
            break;

            case GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST:
            {
                p_data = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CLASSIFICATION_KEY_LIST));
                data_len = sizeof(GSA_CLASSIFICATION_KEY_LIST);
            }
            break;

            case GSA_PARAM_TYPE_SEARCH_STRING_INFO:
            {
                p_data = GSA_CMDC_Plugin_Malloc(sizeof(GSA_SEARCH_STRING_INFO));
                data_len = sizeof(GSA_SEARCH_STRING_INFO);
            }
            break;

            case GSA_PARAM_TYPE_SERVICE_ID_LIST:
            {
                p_data = GSA_CMDC_Plugin_Malloc(sizeof(GSA_SERVICE_ID_LOCATOR_LIST));
                data_len = sizeof(GSA_SERVICE_ID_LOCATOR_LIST);
            }
            break;

            case GSA_PARAM_TYPE_PURCHASE_HISTORY_DEVICE_ADDRESS:
            {
                p_data = GSA_CMDC_Plugin_Malloc(sizeof(GSA_DEVICE_ADDR));
                data_len = sizeof(GSA_DEVICE_ADDR);
            }
            break;

            default:
            {
                GCPL_DBG_ERROR(("Invalid parameter passed"));
            }
            break;
        }

        if(NULL != p_data)
        {
            aggr_param_bag->data.aggr_data.pData = p_data;
            aggr_param_bag->data.aggr_data.data_len = data_len;
            int_status = GSA_CMDC_PLUGIN_STATUS_OK;
        }
    }
    else
    {
        GCPL_DBG_ERROR(("aggr_param_bag is NULL"));
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_FreeAggregateParamMem
*
******************************************************************************/
/*!
*  \brief           This function will free allocated memory of aggregate parameter
*                   data.
*
*  \param[in]       aggr_param_bag - Reference to param bag parameter structure.
*
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_FreeAggregateParamMem(GSA_PARAMETER_BAG_PARAMETER *aggr_param_bag)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_FreeAggregateParamMem");

    if(NULL != aggr_param_bag)
    {
        switch(aggr_param_bag->type)
        {
            case GSA_PARAM_TYPE_AUDIO_LANG:
            case GSA_PARAM_TYPE_SUBTITLE_LANG:
            case GSA_PARAM_TYPE_SI_SERVICE:
            case GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG:
            case GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR:
            case GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST:
            case GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST:
            case GSA_PARAM_TYPE_SEARCH_STRING_INFO:
            case GSA_PARAM_TYPE_SERVICE_ID_LIST:
            {
                if(NULL != aggr_param_bag->data.aggr_data.pData)
                {
                    GSA_CMDC_Plugin_Free(aggr_param_bag->data.aggr_data.pData);
                    aggr_param_bag->data.aggr_data.pData = NULL;
                    int_status = GSA_CMDC_PLUGIN_STATUS_OK;
                }
                else
                {
                    GCPL_DBG_ERROR(("parameter pData is NULL"));
                }
            }
            break;

            default:
            break;
        }
    }
    else
    {
        GCPL_DBG_ERROR(("aggr_param_bag is NULL"));
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetSessionCriteria
*
******************************************************************************/
/*!
*  \brief           This function gets the session criteria from GSA and populates its own paramter bag
*
*  \param[in]       operation_criteria - Operation criteria structure
*
*  \return          GSA_PLUGIN_STATUS
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_GetSessionCriteria(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_SEARCH_SOURCE param_list[GSA_PARAM_TYPE_LAST_VALUE] = {0};
    GSA_PARAMETER_BAG_PARAMETER *param_bag_ptr = NULL;
    uint32_t param_count = 0;
    uint32_t num_criteria_found = 0;
    uint32_t my_index;
    uint32_t my_index2;
    GSA_PARAM_TYPE_AND_SOURCE *paramTypeSource = NULL;
    GSA_API_STATUS api_status;
    GSA_CMDC_PLUGIN_CFG_INFO config_info;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetSessionCriteria");

    config_info.sources_supported = 0U;
    if(GSA_CMDC_PLUGIN_STATUS_OK != GSA_CMDC_Plugin_RetrieveCfgInfoByType(
                                                                 GSA_CMDC_PLUGIN_CONFIG_TYPE_SRC_SUPPORTED,
                                                                 &config_info))
    {
        GCPL_DBG_ERROR(("Not able to retrieve config sources supported"));
        cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        GSA_PARAMMGR_API_GetCriteriaCount(operation_criteria->criteria_handle, config_info.sources_supported, &param_count);

        param_bag_ptr = (GSA_PARAMETER_BAG_PARAMETER *)GSA_CMDC_Plugin_Malloc((param_count+1)*sizeof(GSA_PARAMETER_BAG_PARAMETER));

        GCPL_DBG_INFO((" param_count %d param_bag_ptr %d", param_count, param_bag_ptr));

        if(NULL != param_bag_ptr)
        {
            memset(param_bag_ptr, 0x0, (param_count + 1) * sizeof(GSA_PARAMETER_BAG_PARAMETER));

            if(0 != param_count)
            {
                paramTypeSource = (GSA_PARAM_TYPE_AND_SOURCE *)GSA_CMDC_Plugin_Malloc(param_count*sizeof(GSA_PARAM_TYPE_AND_SOURCE));

                if(NULL != paramTypeSource)
                {
                    num_criteria_found = param_count;

                    api_status = GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet(operation_criteria->criteria_handle, config_info.sources_supported,
                                                                         paramTypeSource, &num_criteria_found);

                    if((api_status == GSA_API_STATUS_OK) &&
                       (num_criteria_found != 0))
                    {
                        for (my_index2 = 0;my_index2 < num_criteria_found;my_index2++)
                        {
                            if (paramTypeSource[my_index2].type < GSA_PARAM_TYPE_LAST_VALUE)
                            {
                                param_list[paramTypeSource[my_index2].type] |= paramTypeSource[my_index2].source_mask;
                            }
                        }
                    }

                    /* Now we can pre-populate the parameters and call GSA_PARAMMGR_API_ParameterBagGetParameter() */
                    memset(param_bag_ptr, 0x0, (param_count + 1) * sizeof(GSA_PARAMETER_BAG_PARAMETER));

                    num_criteria_found = 0;
                    operation_criteria->num_criteria = 0U;
                    operation_criteria->criteria_param_bag = NULL;
                    for (my_index = 0 ;my_index < (uint32_t)GSA_PARAM_TYPE_LAST_VALUE;my_index++)
                    {
                        if (param_list[my_index] != 0U)
                        {
                            param_bag_ptr[num_criteria_found].type = (GSA_PARAM_TYPE)my_index;
                            param_bag_ptr[num_criteria_found].sources = param_list[my_index];

                            if((my_index > (uint32_t)GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                               (my_index < (uint32_t)GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH))
                            {
                                GSA_CMDC_Plugin_AllocMemForAggregateParams(&param_bag_ptr[num_criteria_found]);
                            }
                            num_criteria_found++;
                        }

                        if (num_criteria_found >= param_count)
                        {
                            break;
                        }
                    }

                    GCPL_DBG_INFO(("  num_criteria_found %d ", num_criteria_found));

                    api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(operation_criteria->criteria_handle, param_bag_ptr, num_criteria_found);

                    if(api_status == GSA_API_STATUS_OK)
                    {
                        operation_criteria->num_criteria = num_criteria_found;
                        operation_criteria->criteria_param_bag = param_bag_ptr;
                        cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
                    }
                    else
                    {
                        num_criteria_found = 0;
                        /* If api_status is not equal to GSA_API_STATUS_OK ,free param_bag_ptr */
                        GSA_CMDC_Plugin_Free(param_bag_ptr);
                        operation_criteria->num_criteria = 0U;
                        operation_criteria->criteria_param_bag = NULL;
                    }

                    GSA_CMDC_Plugin_Free(paramTypeSource);
                }
            }
            else
            {
                /* MSCQ1274402 : The parameter param_count will be equal to zero even if only Autocomplete configuration /
                                 Search configuration is set in the param bag, and hence should be treated as a valid case */
                cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
            }

            if (cmdc_plugin_status == GSA_PLUGIN_STATUS_OK)
            {
                if((operation_criteria->operation_type == GSA_CMDC_PLUGIN_SEARCH_OPERATION) ||
                    (operation_criteria->operation_type == GSA_CMDC_PLUGIN_QUERY_OPERATION))
                {
                    operation_criteria->operation_config = (GSA_SEARCH_CONFIGURATIONS *)GSA_CMDC_Plugin_Malloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
                    param_bag_ptr[param_count].type = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
                    param_bag_ptr[param_count].data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
                }
                else if(operation_criteria->operation_type == GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION)
                {
                    operation_criteria->operation_config = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)GSA_CMDC_Plugin_Malloc(sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
                    param_bag_ptr[param_count].type = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
                    param_bag_ptr[param_count].data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
                }
                else
                {
                    operation_criteria->operation_config = NULL;
                    cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                }

                if(NULL != operation_criteria->operation_config)
                {
                    param_bag_ptr[param_count].data.aggr_data.pData = (void *)operation_criteria->operation_config;
                    param_bag_ptr[param_count].sources = config_info.sources_supported;;

                    api_status = GSA_PARAMMGR_API_ParameterBagGetParameter(operation_criteria->criteria_handle,
                                                                           &param_bag_ptr[param_count],
                                                                           1U);

                    if(GSA_API_STATUS_OK == api_status)
                    {
                        operation_criteria->num_criteria = num_criteria_found;
                        operation_criteria->criteria_param_bag = param_bag_ptr;
                        cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
                    }
                    else
                    {
                        cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                        /* Free operation_config in case of api_status not equal to GSA_API_STATUS_OK */
                        GSA_CMDC_Plugin_Free(operation_criteria->operation_config);
                        operation_criteria->operation_config =  NULL;
                    }
                }
            }
        }
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_IsFilterSet
*
******************************************************************************/
/*!
*  \brief           This function finds out if the given param type passed is present in
*                   the param bag or not and if present returns true.
*  \Note            Mainly added for catch-up reverse grid case where CMDC should be passed
*                   only Service id list param type and SI service param type should be discarded
*                   if both param types are present in the param bag.
*
*  \param[in]       param - Param bag type which is present or not.
*  \param[in]       operation_criteria - Criteria for performing operation.
*
*  \return          #true    filter needs to be discarded.
*                   #false   filter should not be discarded.
*
******************************************************************************/

static bool GSA_CMDC_Plugin_IsFilterSet(GSA_PARAM_TYPE  param,GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria)
{
    bool retval = false;
    uint32_t  l_index = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_IsFilterSet");

    for (l_index = 0U;l_index<operation_criteria.num_criteria;++l_index)
    {
        if (param == operation_criteria.criteria_param_bag[l_index].type)
        {
            retval = true;
            break;
        }
    }
    return retval;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetAggregateDataFilters
*
******************************************************************************/
/*!
*  \brief           This function will set CMDC Filters corresponding to GSA
*                   aggregate params.
*
*  \param[in]       aggr_param_bag - Reference to param bag parameter structure.
*  \param[in]       operation_criteria - Criteria for performing operation.
*
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetAggregateDataFilters(GSA_PARAMETER_BAG_PARAMETER *aggr_param_bag,
                                                                          GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    CMDC_API_Filter_Info_t filter_params;
    GSA_LOCATOR *p_gsa_loc_data = NULL;
    SYSTEMLOCATOR_Handle system_loc_value = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLANG_ISO639 *p_sys_lang_data = NULL;
    GSA_CMDC_PLUGIN_CFG_INFO config_info;
    bool discard_filter = false;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetAggregateDataFilters");

    GCPL_DBG_INFO(("aggr_param_bag->type 0x%x", aggr_param_bag->type));

    if(NULL != aggr_param_bag)
    {
        switch(aggr_param_bag->type)
        {
            case GSA_PARAM_TYPE_AUDIO_LANG:
                filter_params.filter_param_id = CMDC_API_FILTER_SYSLNG_AUDIO_LANGUAGE;
                p_sys_lang_data = (SYSTEMLANG_ISO639 *)aggr_param_bag->data.aggr_data.pData;

                if(NULL != p_sys_lang_data)
                {
                    filter_params.num_of_values = 1U;
                    filter_params.value.syslang_handle = p_sys_lang_data;
                    CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);

                    int_status = GSA_CMDC_PLUGIN_STATUS_OK;
                }
            break;

            case GSA_PARAM_TYPE_SUBTITLE_LANG:
                filter_params.filter_param_id = CMDC_API_FILTER_SYSLNG_SUBTITLE_LANGUAGE;

                p_sys_lang_data = (SYSTEMLANG_ISO639 *)aggr_param_bag->data.aggr_data.pData;

                if(NULL != p_sys_lang_data)
                {
                    filter_params.num_of_values = 1U;
                    filter_params.value.syslang_handle = p_sys_lang_data;
                    CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);

                    int_status = GSA_CMDC_PLUGIN_STATUS_OK;
                }
            break;

            case GSA_PARAM_TYPE_SI_SERVICE:
                discard_filter = GSA_CMDC_Plugin_IsFilterSet(GSA_PARAM_TYPE_SERVICE_ID_LIST,operation_criteria);

                if (!discard_filter)
                {
                    p_gsa_loc_data = (GSA_LOCATOR *)aggr_param_bag->data.aggr_data.pData;

                    if((NULL != p_gsa_loc_data) &&
                       (GSA_LOCATOR_TYPE_SERVICE_REF == p_gsa_loc_data->type) &&
                       (NULL != p_gsa_loc_data->locator.aggr_id.pData))
                    {
                        if((SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_SERVICE,
                                        &system_loc_value) == SYSTEMLOCATOR_STATUS_OK)
                           &&(SYSTEMLOCATOR_SetIntegerProperty(system_loc_value, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                ((GSA_DVB_SERVICE_REF *)(p_gsa_loc_data->locator.aggr_id.pData))->original_network_id) == SYSTEMLOCATOR_STATUS_OK)
                           &&(SYSTEMLOCATOR_SetIntegerProperty(system_loc_value, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                ((GSA_DVB_SERVICE_REF *)(p_gsa_loc_data->locator.aggr_id.pData))->transport_stream_id) == SYSTEMLOCATOR_STATUS_OK)
                           &&(SYSTEMLOCATOR_SetIntegerProperty(system_loc_value, SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                ((GSA_DVB_SERVICE_REF *)(p_gsa_loc_data->locator.aggr_id.pData))->service_id) == SYSTEMLOCATOR_STATUS_OK))
                        {
                            filter_params.filter_param_id = CMDC_API_FILTER_SYSLOC_CHANNEL;
                            filter_params.num_of_values = 1U;
                            filter_params.value.sysloc_handle = &system_loc_value;
                            CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                            int_status = GSA_CMDC_PLUGIN_STATUS_OK;
                        }
                    }
                    else if((NULL != p_gsa_loc_data) &&
                            (GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == p_gsa_loc_data->type) &&
                            (SYSTEMLOCATOR_ILLEGAL_HANDLE != p_gsa_loc_data->locator.locator_handle) &&
                            (SYSTEMLOCATOR_NULL_HANDLE != p_gsa_loc_data->locator.locator_handle))
                    {
                        filter_params.filter_param_id = CMDC_API_FILTER_SYSLOC_CHANNEL;
                        filter_params.num_of_values = 1U;
                        filter_params.value.sysloc_handle = &(p_gsa_loc_data->locator.locator_handle);
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                        int_status = GSA_CMDC_PLUGIN_STATUS_OK;
                    }
                    else
                    {
                        GCPL_DBG_ERROR(("Failed to set the locator filter in CMDC"));
                    }
                }
                else
                {
                    int_status = GSA_CMDC_PLUGIN_STATUS_OK;
                }
            break;

            case GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR:
                GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_CLASSIFICATION_ID_USAGE_TYPE,
                                                        &config_info);

                if( config_info.class_id_usage_type == GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE_TYPE_FILTER )
                {
                    p_gsa_loc_data = (GSA_LOCATOR *)aggr_param_bag->data.aggr_data.pData;
                    if((NULL != p_gsa_loc_data) &&
                        (GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == p_gsa_loc_data->type) &&
                        (SYSTEMLOCATOR_ILLEGAL_HANDLE != p_gsa_loc_data->locator.locator_handle) &&
                        (SYSTEMLOCATOR_NULL_HANDLE != p_gsa_loc_data->locator.locator_handle))
                    {
                        filter_params.filter_param_id = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;
                        filter_params.num_of_values = 1U;
                        filter_params.value.sysloc_handle = &p_gsa_loc_data->locator.locator_handle;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                        int_status = GSA_CMDC_PLUGIN_STATUS_OK;
                    }
                }
            break;

            case GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG:
                p_sys_lang_data = (SYSTEMLANG_ISO639 *)aggr_param_bag->data.aggr_data.pData;
                if(NULL != p_sys_lang_data)
                {
                    filter_params.filter_param_id = CMDC_API_FILTER_SYSLNG_AUDIO_OR_SUBTITLE_LANGUAGE;
                    filter_params.num_of_values = 1U;
                    filter_params.value.syslang_handle = p_sys_lang_data;
                    CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);

                    int_status = GSA_CMDC_PLUGIN_STATUS_OK;
                }
            break;

            case GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST:
#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
                int_status = GSA_CMDC_Plugin_SetCUContentIdentifierFilters(aggr_param_bag->data.aggr_data.pData,
                                                                           &operation_criteria);
#endif /* EVOLUTION_GSA_CMDC_PLUGIN_CONFIG */
            break;

            case GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST:
                int_status = GSA_CMDC_Plugin_SetClassificationKeyFilters(aggr_param_bag->data.aggr_data.pData,
                                                                           &operation_criteria);
            break;

            case GSA_PARAM_TYPE_SEARCH_STRING_INFO:
                int_status = GSA_CMDC_Plugin_SetSearchStringInfoFilters(aggr_param_bag->data.aggr_data.pData,
                                                                           &operation_criteria);
            break;

            case GSA_PARAM_TYPE_SERVICE_ID_LIST:
                int_status = GSA_CMDC_Plugin_SetServiceIDFilters(aggr_param_bag->data.aggr_data.pData,
                                                                           &operation_criteria);
            break;

            default:
            break;
        }
    }
    else
    {
        GCPL_DBG_ERROR(("aggr_param_bag is NULL"));
    }

    if((SYSTEMLOCATOR_NULL_HANDLE != system_loc_value) &&
       (SYSTEMLOCATOR_ILLEGAL_HANDLE != system_loc_value))
    {
        SYSTEMLOCATOR_Delete(system_loc_value);
        system_loc_value = SYSTEMLOCATOR_NULL_HANDLE;
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetSearchStringInfoFilters
*
******************************************************************************/
/*!
*  \brief           This function will set the string field and search string to CMDC.
*
*  \param[in]       p_gsa_search_string_info - Reference to the search string info.
*  \param[in]       p_operation_criteria - Criteria for performing operation.
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if failure
*                   GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM - Wrong param passed by caller
*                   GSA_CMDC_PLUGIN_STATUS_FAILED - if set operation is not successful.
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetSearchStringInfoFilters(GSA_SEARCH_STRING_INFO *p_gsa_search_string_info,
                                                                       GSA_CMDC_PLUGIN_OPERATION_CRITERIA *p_operation_criteria)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetSearchStringInfoFilters");

    if( (NULL != p_operation_criteria) &&
        (NULL != p_gsa_search_string_info) &&
        (GSA_STRING_TYPE_SYSTEM_STRING == p_gsa_search_string_info->search_string.string_type) )
    {
        GSA_CMDC_Plugin_SetCMDCStringFilterParams(p_operation_criteria,
                                                  p_gsa_search_string_info->string_fields,
                                                  p_gsa_search_string_info->search_string.string.system_string);
    }
    else
    {
        GCPL_DBG_ERROR(("Invalid parameter passed"));
        int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCMDCSourceFilter
*
******************************************************************************/
/*!
*  \brief           This function sets CMDC source filter, given the GSA search
*                   source mask and CMDC request handle
*
*  \param[in]       gsa_source_mask - GSA source mask
*  \param[in]       content_instance_flag - Content instance type mask
*  \param[out]      request_handle - CMDC request handle
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - Success
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - Otherwise
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetCMDCSourceFilter(GSA_SEARCH_SOURCE_MASK gsa_source_mask,
                                                               uint32_t content_instance_flag,
                                                               CMDC_API_Request_Handle request_handle)
{
    uint32_t source_filter[GSA_CMDC_PLUGIN_MAX_SUPPORTED_SOURCES];
    GSA_CMDC_PLUGIN_INT_STATUS cmdc_plugin_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    CMDC_API_Filter_Info_t filter_params;
    uint8_t source_index = 0U;
    GSA_CMDC_PLUGIN_CFG_INFO config_info;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetCMDCSourceFilter");

    GCPL_DBG_INFO(("gsa_source_mask 0x%x", gsa_source_mask));

    memset(&config_info,0U,sizeof(GSA_CMDC_PLUGIN_CFG_INFO));
    if(GSA_CMDC_PLUGIN_STATUS_OK != GSA_CMDC_Plugin_RetrieveCfgInfoByType(
                                                                 GSA_CMDC_PLUGIN_CONFIG_TYPE_SRC_SUPPORTED,
                                                                 &config_info))
    {
            GCPL_DBG_ERROR(("Not able to retrieve config sources supported"));
            return(cmdc_plugin_status);
    }

    gsa_source_mask = (gsa_source_mask & config_info.sources_supported);

    GCPL_DBG_INFO(("gsa_source_mask 0x%x and config_sources_supported 0x%x ", gsa_source_mask,config_info.sources_supported));

    memset(source_filter, GSA_CMDC_PLUGIN_INVALID_CMDC_SOURCE, GSA_CMDC_PLUGIN_MAX_SUPPORTED_SOURCES);

    if(GSA_SEARCH_SOURCE_INVALID != gsa_source_mask)
    {
        if(GSA_CMDC_PLUGIN_CHECK_BIT_SET(gsa_source_mask, GSA_SEARCH_SOURCE_VOD))
        {
            source_filter[source_index] = CMDC_API_PB_CONTENT_SOURCE_VOD;
            source_index++;
        }

        if(GSA_CMDC_PLUGIN_CHECK_BIT_SET(gsa_source_mask, GSA_SEARCH_SOURCE_SI))
        {
            source_filter[source_index] = CMDC_API_PB_CONTENT_SOURCE_LTV;
            source_index++;
        }

        if(GSA_CMDC_PLUGIN_CHECK_BIT_SET(gsa_source_mask, GSA_SEARCH_SOURCE_DVR))
        {
            source_filter[source_index] = CMDC_API_PB_CONTENT_SOURCE_PVR;
            source_index++;
        }
    }

    /* Include group source if Group content instance mask is set. */
    if((GSA_CMDC_PLUGIN_INVALID_CONTENT_INSTANCE_TYPE_MASK != content_instance_flag) &&
       (GSA_CMDC_PLUGIN_CHECK_BIT_SET(content_instance_flag, GSA_CONTENT_INSTANCE_TYPE_MASK_GROUP)))
    {
        /* If Non Group content instance mask is NOT set then reset Source index as only
           group contents are required */
        if(!(GSA_CMDC_PLUGIN_CHECK_BIT_SET(content_instance_flag, GSA_CONTENT_INSTANCE_TYPE_MASK_NON_GROUP)))
        {
            source_index = 0U;
        }

        source_filter[source_index] = CMDC_API_PB_CONTENT_SOURCE_GROUP;
        source_index++;
    }

    if(0U != source_index)
    {
        filter_params.filter_param_id = CMDC_API_FILTER_I_SOURCE;
        filter_params.num_of_values = source_index;
        filter_params.value.int_value = source_filter;

        if(CMDC_API_STATUS_OK == CMDC_API_Set_FilterParams(request_handle,
                                                           1U,
                                                           &filter_params))
        {
            cmdc_plugin_status = GSA_CMDC_PLUGIN_STATUS_OK;
        }
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetDirectionFilter
*
*******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
*******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetDirectionFilter(GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                                                     GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                                     CMDC_API_Request_Handle request_handle)
{
    GSA_CMDC_PLUGIN_INT_STATUS ret_status = GSA_CMDC_PLUGIN_STATUS_FAILED;
    uint32_t int_filter_value = CMDC_API_PB_FILTER_DIRECTION_FORWARD;
    GSA_CMDC_PLUGIN_RETRIEVE_INFO *retreive_info = NULL;
    CMDC_API_Filter_Info_t filter_params;

    if((NULL != search_session) && (NULL != param_bag))
    {
        int_filter_value = param_bag->data.int_value;

        /** At present there is no mapping field with CMDC-C for backward-first
         * and backward-last. Both are mapped to backward direction parameter only.
         * If application sets this filter with other than these values,
         * Plugin sets 'forward' direction filter.
         */
        if((GSA_JUMP_STRING_DIRECTION_BACKWARD_FIRST == (GSA_JUMP_STRING_DIRECTION)int_filter_value) ||
           (GSA_JUMP_STRING_DIRECTION_BACKWARD_LAST == (GSA_JUMP_STRING_DIRECTION)int_filter_value))
        {
            int_filter_value = CMDC_API_PB_FILTER_DIRECTION_BACKWARD;
        }

        retreive_info = (GSA_CMDC_PLUGIN_RETRIEVE_INFO *)(search_session->results_user_tag);
        if(NULL != retreive_info)
        {
            retreive_info->req_direction = int_filter_value;

            filter_params.filter_param_id = CMDC_API_FILTER_I_DIRECTION;
            filter_params.num_of_values = 1;
            filter_params.value.int_value = &int_filter_value;
            CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);

            ret_status = GSA_CMDC_PLUGIN_STATUS_OK;
        }
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_plugin_SetCriteriaFlagFilters
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void GSA_CMDC_plugin_SetCriteriaFlagFilters(CMDC_API_Request_Handle request_handle,
                                                   GSA_PARAM_TYPE param_type,
                                                   uint32_t criteria_flags)
{
    CMDC_API_Boolean_Type_t bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
    uint32_t int_filter_value = 0U;
    uint32_t criteria_filter_value[GSA_CMDC_PLUGIN_MAX_VIDEO_FORMATS] = {0U, 0U, 0U, 0U};
    uint32_t num_video_format_flag = 0;
    CMDC_API_Filter_Info_t filter_params;

    switch(param_type)
    {
        /* This is for old way of setting criteria */
        case GSA_PARAM_TYPE_CRITERIA_FLAG:

            /* Video format filter */
            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_HD_EVENT))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_SD_EVENT))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_3D_EVENT))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_UHD_4K_EVENT))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_4K;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_UHD_HDR10_EVENT))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_UHD_HDR10_PLUS_EVENT))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_UHD_HLG_EVENT))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HLG;
                num_video_format_flag++;
            }

            if(0U != num_video_format_flag)
            {
                filter_params.filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
                filter_params.num_of_values = num_video_format_flag;
                filter_params.value.int_value= criteria_filter_value;
                CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
                num_video_format_flag = 0U;
                memset(criteria_filter_value, 0, sizeof(criteria_filter_value));
            }

           if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_CLEAR))
           {
               int_filter_value =CMDC_API_PB_PRICE_FILTER_FREE;
               filter_params.filter_param_id = CMDC_API_FILTER_I_PRICE_TYPE_FILTER;
               filter_params.num_of_values = 1U;
               filter_params.value.int_value = &int_filter_value;
               CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
               int_filter_value = 0U;
           }

           if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_PAID_CONTENT))
           {
               int_filter_value =CMDC_API_PB_PRICE_FILTER_PAY;
               filter_params.filter_param_id = CMDC_API_FILTER_I_PRICE_TYPE_FILTER;
               filter_params.num_of_values = 1U;
               filter_params.value.int_value = &int_filter_value;
               CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
               int_filter_value = 0U;
           }
            /* CatchUp content filter */
            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_CATCHUP_TV_CONTENT))
            {
                bool_filter_value = CMDC_API_BOOLEAN_TRUE;
                filter_params.filter_param_id = CMDC_API_FILTER_B_CATCH_UP;
                filter_params.num_of_values = 1U;
                filter_params.value.bool_value = &bool_filter_value;
                CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
                bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
            }

            /* Non-CatchUp content filter */
            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_NON_CATCHUP_TV_CONTENT))
            {
                bool_filter_value = CMDC_API_BOOLEAN_FALSE;
                filter_params.filter_param_id = CMDC_API_FILTER_B_CATCH_UP;
                filter_params.num_of_values = 1U;
                filter_params.value.bool_value = &bool_filter_value;
                CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
                bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
            }

            /* Restart content filter */
            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_RESTART_TV_CONTENT))
            {
                bool_filter_value = CMDC_API_BOOLEAN_TRUE;
                filter_params.filter_param_id = CMDC_API_FILTER_B_RESTART;
                filter_params.num_of_values = 1U;
                filter_params.value.bool_value = &bool_filter_value;
                CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
                bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
            }

            /* Non-Restart content filter */
            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_NON_RESTART_TV_CONTENT))
            {
                bool_filter_value = CMDC_API_BOOLEAN_FALSE;
                filter_params.filter_param_id = CMDC_API_FILTER_B_RESTART;
                filter_params.num_of_values = 1U;
                filter_params.value.bool_value = &bool_filter_value;
                CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
                bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
            }

            /* Adult filter */
            if(GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, GSA_SEARCH_CRITERIA_FLAG_ADULT))
            {
                bool_filter_value = CMDC_API_BOOLEAN_TRUE;
                filter_params.filter_param_id = CMDC_API_FILTER_B_ADULT;
                filter_params.num_of_values = 1U;
                filter_params.value.bool_value = &bool_filter_value;
                CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
                bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
            }

        break;

        /* This is the new way of handling serach criteria */
        case GSA_PARAM_TYPE_SEARCH_CRITERIA_VIDEO_FORMAT:

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, (uint32_t)GSA_VIDEO_FORMAT_FLAG_HD))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, (uint32_t)GSA_VIDEO_FORMAT_FLAG_SD))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, (uint32_t)GSA_VIDEO_FORMAT_FLAG_3D))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, (uint32_t)GSA_VIDEO_FORMAT_FLAG_UHD_4K))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_4K;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, (uint32_t)GSA_VIDEO_FORMAT_FLAG_UHD_HDR10))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, (uint32_t)GSA_VIDEO_FORMAT_FLAG_UHD_HDR10PLUS))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS;
                num_video_format_flag++;
            }

            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, (uint32_t)GSA_VIDEO_FORMAT_FLAG_UHD_HLG))
            {
                criteria_filter_value[num_video_format_flag] = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HLG;
                num_video_format_flag++;
            }

            if(0U != num_video_format_flag)
            {
                filter_params.filter_param_id = CMDC_API_FILTER_I_VIDEO_FORMAT;
                filter_params.num_of_values = num_video_format_flag;
                filter_params.value.int_value= criteria_filter_value;
                CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
                num_video_format_flag = 0U;
                memset(criteria_filter_value, 0, sizeof(criteria_filter_value));
            }
        break;


        case GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT:

            if (criteria_flags == (uint32_t)GSA_CRITERIA_ADULT_TYPE_NON_ADULT)
            {
                bool_filter_value =CMDC_API_BOOLEAN_FALSE;
            }
            else if (criteria_flags == (uint32_t)GSA_CRITERIA_ADULT_TYPE_ONLY_ADULT)
            {
                bool_filter_value = CMDC_API_BOOLEAN_TRUE;
            }
            else
            {
                /* For GSA_CRITERIA_ADULT_TYPE_ALL it'll remain UNDEF */
            }

            if(CMDC_API_BOOLEAN_UNDEF != bool_filter_value)
            {
                filter_params.filter_param_id = CMDC_API_FILTER_B_ADULT;
                filter_params.num_of_values = 1U;
                filter_params.value.bool_value = &bool_filter_value;
                CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
                bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
            }
        break;

        /* This has been added for Fusion WP2411. The purpose is to filter out ctachup contents from the VOD source */
        case GSA_PARAM_TYPE_SEARCH_CRITERIA_GROUP_VIDEO_TYPE:
        {
            bool_filter_value = CMDC_API_BOOLEAN_FALSE;
            if(GSA_GROUP_VIDEO_TYPE_FLAG_CATCHUP == (criteria_flags & GSA_GROUP_VIDEO_TYPE_FLAG_CATCHUP))
            {
                bool_filter_value = CMDC_API_BOOLEAN_TRUE;
            }
            filter_params.filter_param_id = CMDC_API_FILTER_B_CATCH_UP;
            filter_params.num_of_values = 1U;
            filter_params.value.bool_value = &bool_filter_value;
            CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
            bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
        }
        break;

        case GSA_PARAM_TYPE_SEARCH_CRITERIA_CONTENT_DRM:
        {
            if(GSA_CMDC_PLUGIN_CHECK_BIT_SET(criteria_flags, (uint32_t)GSA_CONTENT_DRM_FLAG_SUBSCRIPTION))
            {
                bool_filter_value = CMDC_API_BOOLEAN_TRUE;
                filter_params.filter_param_id = CMDC_API_FILTER_B_IS_ENTITLED;
                filter_params.num_of_values = 1U;
                filter_params.value.bool_value = &bool_filter_value;
                CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
                bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
            }
        }
        break;

        case GSA_PARAM_TYPE_SEARCH_CRITERIA_CATCHUP:
        {
            if (criteria_flags == (uint32_t)GSA_CRITERIA_CATCHUP_TYPE_NON_CATCHUP)
            {
                bool_filter_value = CMDC_API_BOOLEAN_FALSE;
            }
            else if (criteria_flags == (uint32_t)GSA_CRITERIA_CATCHUP_TYPE_ONLY_CATCHUP)
            {
                bool_filter_value = CMDC_API_BOOLEAN_TRUE;
            }
            else
            {
                bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
            }

            if(CMDC_API_BOOLEAN_UNDEF != bool_filter_value)
            {
                filter_params.filter_param_id = CMDC_API_FILTER_B_CATCH_UP;
                filter_params.num_of_values = 1U;
                filter_params.value.bool_value = &bool_filter_value;
                CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
                bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
            }
        }
        break;

        default:
        break;
    }
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_InitComputeFilters
*
******************************************************************************/
/*!
*  \brief           This function will initialise compute plugin filters before
*                   updating them.
*
*  \param[in]       compute_filter_ptr - Reference to compute filters info.
*  \return          None
*
******************************************************************************/
static void GSA_CMDC_Plugin_InitComputeFilters(GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO *compute_filter_ptr)
{
    if(NULL != compute_filter_ptr)
    {
        memset(compute_filter_ptr->genre_str, 0x0, GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN);
        memset(compute_filter_ptr->sub_genre_str, 0x0, GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN);

        memset(compute_filter_ptr->max_results_config_arr, 0x0, GSA_CMDC_PLUGIN_MAX_SUPPORTED_SOURCES);
        compute_filter_ptr->max_results_config_count = 0U;

        compute_filter_ptr->price_min = 0U;
        compute_filter_ptr->price_max = GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE;
        compute_filter_ptr->parental_rating_min = GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE;
        compute_filter_ptr->parental_rating_max = GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE;
        compute_filter_ptr->star_rating_min = 0U;
        compute_filter_ptr->star_rating_max = 0U;

        compute_filter_ptr->start_time       = SYSTEMTIME_TIMEDATE_INVALID;
        compute_filter_ptr->end_time         = SYSTEMTIME_TIMEDATE_INVALID;
        compute_filter_ptr->range_start_time = SYSTEMTIME_TIMEDATE_INVALID;
        compute_filter_ptr->range_end_time   = SYSTEMTIME_TIMEDATE_INVALID;
    }
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_UpdateComputeFilter
*
******************************************************************************/
/*!
*  \brief           This function will update compute plugin filters before setting
*                    them to CMDC Client.
*
*  \param[in]       filter_param - Pointer to param bag parameter
*  \param[in]       compute_filter_ptr - Reference to compute filters info
*  \return          GSA_PLUGIN_STATUS
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_UpdateComputeFilter(GSA_PARAMETER_BAG_PARAMETER *filter_param,
                                                    GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO *compute_filter_ptr)
{
    GSA_PLUGIN_STATUS  cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    bool iterator_flag = false;
#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
    uint8_t genre_value = 0U,subgenre_value = 0U;
#endif

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_UpdateComputeFilter");

    do
    {
        if((NULL == filter_param) ||(NULL == compute_filter_ptr))
        {
            GCPL_DBG_ERROR((" filter_param or compute_filter_ptr is NULL"));
            break;
        }

        cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;

        switch(filter_param->type)
        {
            case GSA_PARAM_TYPE_GENRE:
            {
#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
                snprintf((char *)compute_filter_ptr->genre_str,GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN, "%X", filter_param->data.int_value);
#else
                compute_filter_ptr->genre_str[0] = 0U;
                genre_value = (uint8_t)(filter_param->data.int_value & GSA_CMDC_PLUGIN_LSB_LOWER_NIBBLE_MASK);

                if(genre_value != 0U)
                {
                    snprintf((char *)compute_filter_ptr->genre_str,GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN, "%X", genre_value);
                }
#endif
            }
            break;

            case GSA_PARAM_TYPE_SUB_GENRE:
            {
#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
                snprintf((char *)compute_filter_ptr->sub_genre_str,GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN, "%X", filter_param->data.int_value);
#else
                genre_value = 0U;
                compute_filter_ptr->genre_str[0] = 0U;
                compute_filter_ptr->sub_genre_str[0] = 0U;

                genre_value = (uint8_t)( (filter_param->data.int_value & GSA_CMDC_PLUGIN_LSB_UPPER_NIBBLE_MASK) >> 4 );
                subgenre_value = (uint8_t)(filter_param->data.int_value & GSA_CMDC_PLUGIN_LSB_LOWER_NIBBLE_MASK);

                if(genre_value != 0U)
                {
                    snprintf((char *)compute_filter_ptr->genre_str,GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN, "%X", genre_value);
                }

                if((genre_value == 0U) && (subgenre_value != 0U))
                {
                    snprintf((char *)compute_filter_ptr->genre_str,GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN, "%X", subgenre_value);
                }
                else if(subgenre_value != 0U)
                {
                    snprintf((char *)compute_filter_ptr->sub_genre_str,GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN, "%X", subgenre_value);
                }
#endif
            }
            break;

            case GSA_PARAM_TYPE_PRICE_MIN:
                compute_filter_ptr->price_min = filter_param->data.int_value;
            break;

            case GSA_PARAM_TYPE_PRICE_MAX:
                compute_filter_ptr->price_max = filter_param->data.int_value;
            break;

            case GSA_PARAM_TYPE_MAX_RESULTS_SOURCE:
                if(compute_filter_ptr->max_results_config_count < (GSA_CMDC_PLUGIN_MAX_SUPPORTED_SOURCES-1))
                {
                    compute_filter_ptr->max_results_config_arr[compute_filter_ptr->max_results_config_count] = (uint8_t)filter_param->data.int_value;
                    compute_filter_ptr->max_results_config_count++;
                }
            break;

            case GSA_PARAM_TYPE_STAR_RATING_MIN:
                compute_filter_ptr->star_rating_min = (uint8_t)filter_param->data.int_value;
            break;

            case GSA_PARAM_TYPE_STAR_RATING_MAX:
                compute_filter_ptr->star_rating_max = (uint8_t)filter_param->data.int_value;
            break;

            case GSA_PARAM_TYPE_PARENTAL_RATING_MIN:
                compute_filter_ptr->parental_rating_min = filter_param->data.int_value;
            break;

            case GSA_PARAM_TYPE_PARENTAL_RATING_MAX:
                compute_filter_ptr->parental_rating_max = filter_param->data.int_value;
            break;

            case GSA_PARAM_TYPE_START_TIME:
                compute_filter_ptr->start_time = filter_param->data.int_value;
            break;

            case GSA_PARAM_TYPE_END_TIME:
                compute_filter_ptr->end_time = filter_param->data.int_value;
            break;

            case GSA_PARAM_TYPE_TIME_RANGE_START_TIME:
                compute_filter_ptr->range_start_time = filter_param->data.int_value;
            break;

            case GSA_PARAM_TYPE_TIME_RANGE_END_TIME:
                compute_filter_ptr->range_end_time = filter_param->data.int_value;
            break;

            default:
                cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

    }while(iterator_flag);

    GCPL_DBG_EXIT(cmdc_plugin_status);

    return(cmdc_plugin_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCMDCRangeFilters
*
******************************************************************************/
/*!
*  \brief           This function will set GSA range filters with CMDC Client.
*
*  \param[in]       request_handle - Request handle of CMDC Client.
*  \param[in]       compute_filter_ptr - Reference to compute filters info
*  \return          GSA_PLUGIN_STATUS
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_SetCMDCRangeFilters(CMDC_API_Request_Handle request_handle,
                                                GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO *compute_filter_ptr)
{
    GSA_PLUGIN_STATUS  cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint32_t   int_filter_value = GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE;
    CMDC_API_Filter_Info_t   filter_params;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetCMDCRangeFilters");

    compute_filter_ptr = compute_filter_ptr;

    if(NULL != compute_filter_ptr)
    {
        /* set broadcast date time filters */
        if( GSA_CMDC_PLUGIN_STATUS_OK == GSA_CMDC_Plugin_SetBroadcastDateTimeFilters(request_handle,
                                                                                     compute_filter_ptr->start_time,
                                                                                     compute_filter_ptr->end_time,
                                                                                     compute_filter_ptr->range_start_time,
                                                                                     compute_filter_ptr->range_end_time) )
        {
            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
        }
        else
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_SetBroadcastDateTimeFilters Failed"));
            cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
        }

        /* The GSA API doesn't match with CMDC API for price filter.
         * CMDC says free/pay/all
         * GSA gives a range. (Here we assume price_max>=price_min)
         * So, if price_min>0, then CMDC filter is set to pay
         *     if price_max=0, then CMDC filter is set to free
         *     in all other cases, then CMDC filter is set to all (undef)
         */
        int_filter_value = GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE;

        if (compute_filter_ptr->price_max == 0U)
        {
            int_filter_value = CMDC_API_PB_PRICE_FILTER_FREE;
        }
        else if (compute_filter_ptr->price_min > 0U)
        {
            int_filter_value = CMDC_API_PB_PRICE_FILTER_PAY;
        }
        else
        {
            GCPL_DBG_INFO(("int_filter_value is invalid"));
        }

        if(GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE != int_filter_value)
        {
            filter_params.filter_param_id = CMDC_API_FILTER_I_PRICE_TYPE_FILTER;
            filter_params.num_of_values = 1U;
            filter_params.value.int_value = &int_filter_value;
            CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
            int_filter_value = GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE;
        }

        if((compute_filter_ptr->star_rating_max != 0)&&(compute_filter_ptr->star_rating_min != 0))
        {
            int_filter_value = (uint32_t)(compute_filter_ptr->star_rating_max + compute_filter_ptr->star_rating_min)/2;
        }
        else if(compute_filter_ptr->star_rating_min != 0)
        {
            int_filter_value = (uint32_t)compute_filter_ptr->star_rating_min;
        }
        else if(compute_filter_ptr->star_rating_max != 0)
        {
            int_filter_value = (uint32_t)compute_filter_ptr->star_rating_max;
        }
        else
        {
            GCPL_DBG_INFO(("Both star_rating_min and star_rating_max are zero"));
        }

        if(GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE != int_filter_value)
        {
            filter_params.filter_param_id = CMDC_API_FILTER_I_STAR_RATING;
            filter_params.num_of_values = 1U;
            filter_params.value.int_value = &int_filter_value;
            CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
            int_filter_value = GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE;
        }

        if((compute_filter_ptr->parental_rating_max != GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE)&&
           (compute_filter_ptr->parental_rating_min != GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE)&&
           (compute_filter_ptr->parental_rating_min > 0))
        {
            int_filter_value = (uint32_t)(compute_filter_ptr->parental_rating_max + compute_filter_ptr->parental_rating_min)/2;
        }
        else if(compute_filter_ptr->parental_rating_max != GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE)
        {
            int_filter_value = (uint32_t)compute_filter_ptr->parental_rating_max;
        }
        else if(compute_filter_ptr->parental_rating_min != GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE)
        {
            int_filter_value = (uint32_t)compute_filter_ptr->parental_rating_min;
        }
        else
        {
            GCPL_DBG_INFO(("parental_rating_min doesn't have a value greater than zero"));
        }

        if(GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE != int_filter_value)
        {
            filter_params.filter_param_id = CMDC_API_FILTER_I_PARENTAL_RATING;
            filter_params.num_of_values = 1U;
            filter_params.value.int_value = &int_filter_value;
            CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);
            int_filter_value = GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE;
        }
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCMDCFacetParams
*
******************************************************************************/
/*!
*  \brief           This function will set facets with CMDC Client.
*
*  \param[in]       query_session      - Query Session.
*  \return          GSA_PLUGIN_STATUS
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_SetCMDCFacetParams(GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session)
{
    GSA_PLUGIN_STATUS    cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
    uint32_t l_index = 0U;
    uint32_t int_facet_value = CMDC_API_PB_CONTENT_FACET_UNDEF;
    CMDC_API_Filter_Info_t   filter_params;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetCMDCFacetParams");

    if (NULL == query_session->pParam_list)
    {
        GCPL_DBG_ERROR(("pParam_list is NULL"));
        cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        for (l_index = 0U;l_index < query_session->nb_params;l_index++)
        {
            switch(query_session->pParam_list[l_index])
            {
                case GSA_PARAM_TYPE_GENRE:
                case GSA_PARAM_TYPE_SUB_GENRE:
                    int_facet_value |= CMDC_API_PB_CONTENT_FACET_GENRE;
                break;

                case GSA_PARAM_TYPE_SEARCH_CRITERIA_VIDEO_FORMAT:
                    int_facet_value |= CMDC_API_PB_CONTENT_FACET_VIDEO_FORMAT;
                break;

                case GSA_PARAM_TYPE_START_TIME:
                case GSA_PARAM_TYPE_END_TIME:
                case GSA_PARAM_TYPE_TIME_RANGE_START_TIME:
                case GSA_PARAM_TYPE_TIME_RANGE_END_TIME:
                    if(GSA_CMDC_PLUGIN_STATUS_OK == GSA_CMDC_Plugin_SetBroadcastDateTimeFacets(query_session->cmdc_request_handle,
                                                                                               query_session->query_bag,
                                                                                               query_session->pParam_list[l_index],
                                                                                               query_session->source_mask) )
                    {
                        int_facet_value   |= CMDC_API_PB_CONTENT_FACET_BROADCAST_DATETIME;
                        cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
                    }
                    else
                    {
                        GCPL_DBG_ERROR(("GSA_CMDC_Plugin_SetBroadcastDateTimeFacets Failed"));
                        cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                    }
                break;

                case GSA_PARAM_TYPE_PRICE_MIN:
                case GSA_PARAM_TYPE_PRICE_MAX:
                    int_facet_value |= CMDC_API_PB_CONTENT_FACET_TARIFF;
                break;

                case GSA_PARAM_TYPE_SI_SERVICE:
                    int_facet_value |= CMDC_API_PB_CONTENT_FACET_CHANNEL;
                break;

                case GSA_PARAM_TYPE_PARAM_QUERY_SOURCE:
                    int_facet_value |= CMDC_API_PB_CONTENT_FACET_SOURCE;
                break;

                case GSA_PARAM_TYPE_AUDIO_LANG:
                    int_facet_value |= CMDC_API_PB_CONTENT_FACET_AUDIO_LANGUAGE;
                break;

                default:
                break;
            }
        }

        if( (GSA_PLUGIN_STATUS_OK == cmdc_plugin_status) &&
            (CMDC_API_PB_CONTENT_FACET_UNDEF != int_facet_value) )
        {
            filter_params.filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
            filter_params.num_of_values = 1U;
            filter_params.value.int_value = &int_facet_value;
            (void)CMDC_API_Set_FilterParams(query_session->cmdc_request_handle, 1U, &filter_params);
        }
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCMDCStringFilterParams
*
*******************************************************************************/
/*!
*  \brief : This function sets the string related parameters in CMDC.
*
*  \param[in] operation_criteria - Criteria for performing operation.
*  \param[in] search_string_field - string field to be compared.
*  \param[in] search_string - systemstring to be set.
*  \return
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetCMDCStringFilterParams(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria,
                                                      GSA_SEARCH_STRING_FIELDS search_string_field,
                                                      SYSTEMSTRING_Handle search_string)
{
    uint32_t int_filter_value = 0U;
    CMDC_API_Filter_Info_t   filter_params;
    GSA_CMDC_PLUGIN_CFG_INFO   cfg_info;
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetCMDCStringFilterParams");

    if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(search_string_field, (uint32_t)GSA_SEARCH_STRING_FIELD_ALL))
    {
        int_filter_value = CMDC_API_PB_CONTENT_SEARCH_ALL;
    }
    else
    {
        if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(search_string_field, (uint32_t)GSA_SEARCH_STRING_FIELD_RESULT_NAME))
        {
            int_filter_value |= CMDC_API_PB_CONTENT_SEARCH_TITLE;
        }

        if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(search_string_field, (uint32_t)GSA_SEARCH_STRING_FIELD_SYNOPSIS))
        {
            int_filter_value |= CMDC_API_PB_CONTENT_SEARCH_SYNOPSIS;
        }

        if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(search_string_field, (uint32_t)GSA_SEARCH_STRING_FIELD_KEYWORD))
        {
            int_filter_value |= CMDC_API_PB_CONTENT_SEARCH_KEYWORD;
        }

        if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(search_string_field, (uint32_t)GSA_SEARCH_STRING_FIELD_CREDIT))
        {
            int_filter_value |= CMDC_API_PB_CONTENT_SEARCH_CAST;
        }
    }

    GCPL_DBG_INFO(("search_string_field %d search_string %d", search_string_field, search_string));

    if ((0 != search_string_field) && (NULL != operation_criteria))
    {
        filter_params.filter_param_id = CMDC_API_FILTER_I_SEARCH_FIELD_TYPE;
        filter_params.num_of_values = 1U;
        filter_params.value.int_value = &int_filter_value;
        CMDC_API_Set_FilterParams(operation_criteria->request_handle, 1U, &filter_params);

        /* Search prefix match filter is required only for search operation and incase of AC operation
        if retrv type is content list(text facet query) */
        if((GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION != operation_criteria->operation_type) ||
           ((NULL != operation_criteria->cmdc_retrv_type) &&
            (CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST == *(operation_criteria->cmdc_retrv_type))))
        {
            memset(&cfg_info, 0, sizeof(GSA_CMDC_PLUGIN_CFG_INFO));

            /* Search prefix match type value mappings are as described below -
               0U -> CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF           (invalid value)
               1U -> CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_ANYWORD         (prefix partial match applied to any word)
               2U -> CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_START_OF_STRING (prefix partial match applied from start of the string)
               3U -> CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_WHOLE_STRING    (prefix partial match applied to whole string)
               4U -> CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_SEARCH_BY_FIELD (prefix partial match applied to search by string field)
               5U -> CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_LAST            (invalid value) */
            status = GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_TYPE_SEARCH_PREFIX_MATCH_TYPE, &cfg_info);
            GCPL_DBG_INFO(("Configured search prefix match type is %d",cfg_info.prefix_match_type));

            if( (GSA_CMDC_PLUGIN_STATUS_OK == status) &&
                (CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF < cfg_info.prefix_match_type) &&
                (CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_LAST > cfg_info.prefix_match_type) )
            {
                /* Any word match search prefix match type will be used by default
                    and can be overrided if GSA param type is set */
                int_filter_value = cfg_info.prefix_match_type;

                filter_params.filter_param_id = CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE;
                filter_params.num_of_values = 1U;
                filter_params.value.int_value = &int_filter_value;
                CMDC_API_Set_FilterParams(operation_criteria->request_handle, 1U, &filter_params);
                if(GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION == operation_criteria->operation_type)
                {
                    /* set all required filters for incremental suggestion */
                    GSA_CMDC_Plugin_SetTextFacetFilterParams(operation_criteria,search_string_field,cfg_info.prefix_match_type);
                }
            }
            else
            {
                GCPL_DBG_ERROR(("Invalid search criterion type, cannot set the filter for prefix match type"));
            }
        }
    }

    if( (GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION == operation_criteria->operation_type) &&
        (CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION == *(operation_criteria->cmdc_retrv_type)) )
    {
        int_filter_value = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_SEARCH_BY_FIELD;

        filter_params.filter_param_id = CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE;
        filter_params.num_of_values = 1U;
        filter_params.value.int_value = &int_filter_value;
        CMDC_API_Set_FilterParams(operation_criteria->request_handle, 1U, &filter_params);

        int_filter_value = 0U;

        filter_params.filter_param_id = CMDC_API_FILTER_I_OFFSET;
        filter_params.num_of_values = 1U;
        filter_params.value.int_value = &int_filter_value;
        CMDC_API_Set_FilterParams(operation_criteria->request_handle, 1U, &filter_params);
    }

    if (CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION == *(operation_criteria->cmdc_retrv_type))
    {
        int_filter_value = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_SEARCH_BY_FIELD;

        filter_params.filter_param_id = CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE;
        filter_params.num_of_values = 1U;
        filter_params.value.int_value = &int_filter_value;
        CMDC_API_Set_FilterParams(operation_criteria->request_handle, 1U, &filter_params);
    }

    if(SYSTEMSTRING_NULL_HANDLE != search_string)
    {
        filter_params.filter_param_id = CMDC_API_FILTER_S_SEARCH_STRING;
        filter_params.num_of_values = 1U;
        filter_params.value.str_handle = &search_string;
        CMDC_API_Set_FilterParams(operation_criteria->request_handle, 1U, &filter_params);
    }

    GCPL_DBG_EXIT(0);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCMDCFilterParams
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_SetCMDCFilterParams(GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria,
                                                      void *session)
{
    GSA_SEARCH_STRING_FIELDS search_string_field = 0;
    GSA_SEARCH_CONFIGURATIONS       *search_config = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomplete_config = NULL;
    GSA_PLUGIN_STATUS                cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint32_t                         my_index;
    CMDC_API_Filter_Info_t   filter_params;
    uint32_t   int_filter_value = GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE;
    SYSTEMSTRING_Handle search_string = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle string_filter_value = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Boolean_Type_t bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
    SYSTEMLANG_ISO639   system_lang_value = SYSTEMLANG_NONE;
    SYSTEMLANG_ISO639 catalogue_lang = SYSTEMLANG_NONE;
    GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO *compute_filters = NULL;
    uint8_t *p_str_info = NULL;
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session = NULL;
    GSA_SEARCH_SOURCE_MASK operation_source_mask = GSA_SEARCH_SOURCE_INVALID;
    int32_t skip_value = 0;
    uint32_t max_results = 0U;
    uint32_t content_instance_flag = GSA_CMDC_PLUGIN_INVALID_CONTENT_INSTANCE_TYPE_MASK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetCMDCFilterParams");

    if(operation_criteria.criteria_param_bag != NULL)
    {
        GCPL_DBG_INFO((" num_criteria %d oper type %d", operation_criteria.num_criteria,
                                operation_criteria.operation_type));
        /* Allocate memory for compute filters */
        compute_filters = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO));

        GSA_CMDC_Plugin_InitComputeFilters(compute_filters);

        if(NULL != operation_criteria.operation_config)
        {
            if ((GSA_CMDC_PLUGIN_SEARCH_OPERATION == operation_criteria.operation_type) ||
                (GSA_CMDC_PLUGIN_QUERY_OPERATION == operation_criteria.operation_type))
            {
                if(GSA_CMDC_PLUGIN_SEARCH_OPERATION == operation_criteria.operation_type)
                {
                    search_session = (GSA_CMDC_PLUGIN_SEARCH_SESSION *)session;
                }
                else
                {
                    query_session = (GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *)session;
                }

                search_config = (GSA_SEARCH_CONFIGURATIONS *)operation_criteria.operation_config;

                if((SYSTEMLANG_NONE != search_config->lang_handle) &&
                   (SYSTEMLANG_ANY != search_config->lang_handle) &&
                   (0 != search_config->lang_handle))
                {
                    GCPL_DBG_INFO(("Assigning the Language set in search config lang_handle to system_lang_value"));
                    /* Precedence is given to the language set in search config lang_handle,
                       if the lang_handle holds a valid language */
                    system_lang_value = search_config->lang_handle;
                }
                else if((search_config->string_type == GSA_STRING_TYPE_SYSTEM_STRING) &&
                        (SYSTEMSTRING_NULL_HANDLE != search_config->search_string_info.search_string.string.system_string))
                {
                    GCPL_DBG_INFO(("Assigning the Language set in search config search_string_info systemstring to system_lang_value"));
                    /* If lang_handle set in search config is invalid, search_string_info system string lang should be considered */
                    (void)SYSTEMSTRING_GetLanguage(search_config->search_string_info.search_string.string.system_string, &system_lang_value);
                }
                else
                {
                    GCPL_DBG_ERROR(("system_lang_value is INVALID"));
                }
            }
            else if(GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION == operation_criteria.operation_type)
            {
                session = session; /* not using this param in this scenario */
                autocomplete_config = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)operation_criteria.operation_config;

                system_lang_value = autocomplete_config->lang_handle;
            }
            else
            {
                GCPL_DBG_INFO(("Operation type is invalid"));
            }
        }

        /* One more than number of criteria has to be handled to set filters params
           like source filter from operation configuration. */
        for (my_index = 0U; my_index <= operation_criteria.num_criteria; my_index++)
        {
            int_filter_value = GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE;
            bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
            string_filter_value = SYSTEMSTRING_NULL_HANDLE;

            switch(operation_criteria.criteria_param_bag[my_index].type)
            {
                case GSA_PARAM_TYPE_RESULT_NAME:
                case GSA_PARAM_TYPE_PERSON_FAMILY_NAME:
                case GSA_PARAM_TYPE_PERSON_GIVEN_NAME:
                case GSA_PARAM_TYPE_PERSON_TITLE:
                    search_string_field |= GSA_SEARCH_STRING_FIELD_RESULT_NAME;
                    if((operation_criteria.criteria_param_bag[my_index].data.string_data.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                       && (operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string != SYSTEMSTRING_NULL_HANDLE))
                    {
                        search_string = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;
                    }
                break;

                case GSA_PARAM_TYPE_RESULT_SYNOPSIS:
                    search_string_field |= GSA_SEARCH_STRING_FIELD_SYNOPSIS;
                    if((operation_criteria.criteria_param_bag[my_index].data.string_data.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                       && (operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string != SYSTEMSTRING_NULL_HANDLE))
                    {
                        search_string = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;
                    }
                break;

                case GSA_PARAM_TYPE_CHARACTER_CREDIT:
                case GSA_PARAM_TYPE_ORGANIZATION_CREDIT:
                    search_string_field |= GSA_SEARCH_STRING_FIELD_CREDIT;
                    if((operation_criteria.criteria_param_bag[my_index].data.string_data.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                       && (operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string != SYSTEMSTRING_NULL_HANDLE))
                    {
                        search_string = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;
                    }
                break;

                case GSA_PARAM_TYPE_KEYWORD:
                    /* In Fusion context, setting GSA_PARAM_TYPE_KEYWORD filter means a content search on title,synopsis,cast */
                    search_string_field |= (GSA_SEARCH_STRING_FIELD_RESULT_NAME | GSA_SEARCH_STRING_FIELD_SYNOPSIS | GSA_SEARCH_STRING_FIELD_CREDIT);
                    if((operation_criteria.criteria_param_bag[my_index].data.string_data.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                       && (operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string != SYSTEMSTRING_NULL_HANDLE))
                    {
                        search_string = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;
                    }
                break;

                case GSA_PARAM_TYPE_ALL_STRING_FIELDS:
                    search_string_field = GSA_SEARCH_STRING_FIELD_ALL;
                    if((operation_criteria.criteria_param_bag[my_index].data.string_data.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                       && (operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string != SYSTEMSTRING_NULL_HANDLE))
                    {
                        search_string = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;
                    }
                break;

                case GSA_PARAM_TYPE_USER_PROFILE_ID:
                    if((GSA_STRING_TYPE_SYSTEM_STRING == operation_criteria.criteria_param_bag[my_index].data.string_data.string_type)
                       && (SYSTEMSTRING_NULL_HANDLE != operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string))
                    {
                        filter_params.filter_param_id = CMDC_API_FILTER_S_PROFILE_ID;
                        filter_params.num_of_values = 1U;
                        filter_params.value.str_handle = &(operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string);
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                    }
                break;

                case GSA_PARAM_TYPE_BROADCASTER:
                    if((GSA_STRING_TYPE_SYSTEM_STRING == operation_criteria.criteria_param_bag[my_index].data.string_data.string_type)
                       && (SYSTEMSTRING_NULL_HANDLE != operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string))
                    {
                        filter_params.filter_param_id = CMDC_API_FILTER_S_BROADCASTER;
                        filter_params.num_of_values = 1U;
                        filter_params.value.str_handle = &(operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string);
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                    }
                break;

                case GSA_PARAM_TYPE_OFFER_ID:
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.int_value;
                    if(GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE != int_filter_value)
                    {
                        filter_params.filter_param_id = CMDC_API_FILTER_I_OFFER_ID;
                        filter_params.num_of_values = 1U;
                        filter_params.value.int_value = &int_filter_value;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);

                        /* Retrieval type will be set to offer content list if offer id is set */
                        *(operation_criteria.cmdc_retrv_type) = CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST;
                    }
                break;

                case GSA_PARAM_TYPE_SERVICE_ID_LIST:
                case GSA_PARAM_TYPE_AUDIO_LANG:
                case GSA_PARAM_TYPE_SUBTITLE_LANG:
                case GSA_PARAM_TYPE_SI_SERVICE:
                case GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG:
                case GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST:
                case GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR:
                case GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST:
                case GSA_PARAM_TYPE_SEARCH_STRING_INFO:
                     (void)GSA_CMDC_Plugin_SetAggregateDataFilters(&(operation_criteria.criteria_param_bag[my_index]),
                                                                  operation_criteria);
                break;

                case GSA_PARAM_TYPE_CONTENT_GROUP_ID:
#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
                    (void)GSA_CMDC_Plugin_SetCUContentGroupIDFilter(&(operation_criteria.criteria_param_bag[my_index]),
                                                                    &operation_criteria);
#endif /* EVOLUTION_GSA_CMDC_PLUGIN_CONFIG */
                break;

                case GSA_PARAM_TYPE_CLASSIFICATION_ID:
                    (void)GSA_CMDC_PLUGIN_SetClassificationIDFilter(&(operation_criteria.criteria_param_bag[my_index]),
                                                                    operation_criteria.request_handle);
                break;

                case GSA_PARAM_TYPE_CATALOGUE_ID:
                    p_str_info = (uint8_t *)GSA_CMDC_Plugin_Malloc(GSA_CMDC_PLUGIN_MAX_STRING_LEN);

                    if(NULL != p_str_info)
                    {
                        sprintf((char *)p_str_info ,"%u",
                                    operation_criteria.criteria_param_bag[my_index].data.int_value);

                        if(SYSTEMLANG_STATUS_OK == SYSTEMLANG_MapIso639((uint8_t *)"eng", &catalogue_lang))
                        {
                            if((SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_Create((const uint8_t*)p_str_info,
                                                                             (uint8_t)strlen((const char *)p_str_info),
                                                                             SYSTEMSTRING_ENCODING_UTF8,
                                                                             catalogue_lang,
                                                                             (bool)true,
                                                                             &string_filter_value)) &&
                                 (SYSTEMSTRING_NULL_HANDLE != string_filter_value))
                            {
                                filter_params.filter_param_id = CMDC_API_FILTER_S_CATALOGUE_ID;
                                filter_params.num_of_values = 1U;
                                filter_params.value.str_handle = &string_filter_value;
                                CMDC_API_Set_FilterParams(operation_criteria.request_handle,
                                                          1U,
                                                          &filter_params);
                                SYSTEMSTRING_Destroy(string_filter_value);
                                string_filter_value = SYSTEMSTRING_NULL_HANDLE;
                            }

                            GSA_CMDC_Plugin_Free((void *)p_str_info);
                            p_str_info = NULL;
                        }
                    }
                break;

                /* As criteria flag is now grouped into different filters */
                case GSA_PARAM_TYPE_CRITERIA_FLAG:
                case GSA_PARAM_TYPE_SEARCH_CRITERIA_VIDEO_FORMAT:
                case GSA_PARAM_TYPE_SEARCH_CRITERIA_ADULT:
                case GSA_PARAM_TYPE_SEARCH_CRITERIA_GROUP_VIDEO_TYPE:
                case GSA_PARAM_TYPE_SEARCH_CRITERIA_CONTENT_DRM:
                case GSA_PARAM_TYPE_SEARCH_CRITERIA_CATCHUP:
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.int_value;

                    GSA_CMDC_plugin_SetCriteriaFlagFilters(operation_criteria.request_handle,
                                                           operation_criteria.criteria_param_bag[my_index].type,
                                                           int_filter_value);
                break;

                case GSA_PARAM_TYPE_YEAR_OF_RELEASE_MIN:
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.int_value;
                    if(GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE != int_filter_value)
                    {
                        filter_params.filter_param_id = CMDC_API_FILTER_I_PRODUCTION_YEAR_START;
                        filter_params.num_of_values = 1U;
                        filter_params.value.int_value = &int_filter_value;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                    }
                break;

                case GSA_PARAM_TYPE_YEAR_OF_RELEASE_MAX:
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.int_value;
                    if(GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE != int_filter_value)
                    {
                        filter_params.filter_param_id = CMDC_API_FILTER_I_PRODUCTION_YEAR_END;
                        filter_params.num_of_values = 1U;
                        filter_params.value.int_value = &int_filter_value;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                    }
                break;

                /* Source filter has to be set for both autocomplete and search operations */
                case GSA_PARAM_TYPE_SEARCH_CONFIGURATION:
                {
                    if( (NULL != search_session) && (NULL != search_config) &&
                        (GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH != search_config->search_type) )
                    {
                        /* when sort by source is selcted we need to set search config filter for each search source separately */
                        operation_source_mask =
                        (operation_criteria.criteria_param_bag[my_index].sources & search_session->search_source);
                    }

                    if( (NULL != query_session) && (GSA_CMDC_PLUGIN_QUERY_OPERATION == operation_criteria.operation_type) )
                    {
                        query_session->source_mask = operation_criteria.criteria_param_bag[my_index].sources;
                        operation_source_mask = operation_criteria.criteria_param_bag[my_index].sources;
                    }
                }
                break;

                case GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION:
                    operation_source_mask = operation_criteria.criteria_param_bag[my_index].sources;
                break;

                case GSA_PARAM_TYPE_REGION_ID:
                    if((GSA_STRING_TYPE_SYSTEM_STRING == operation_criteria.criteria_param_bag[my_index].data.string_data.string_type)
                       && (SYSTEMSTRING_NULL_HANDLE != operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string))
                    {
                        string_filter_value = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;

                        filter_params.filter_param_id = CMDC_API_FILTER_S_REGION_ID;
                        filter_params.num_of_values = 1U;
                        filter_params.value.str_handle = &string_filter_value;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                    }
                break;

                case GSA_PARAM_TYPE_PRODUCTION_LOCATION:
                    if((GSA_STRING_TYPE_SYSTEM_STRING == operation_criteria.criteria_param_bag[my_index].data.string_data.string_type)
                       && (SYSTEMSTRING_NULL_HANDLE != operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string))
                    {
                        string_filter_value = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;

                        filter_params.filter_param_id = CMDC_API_FILTER_S_COUNTRY;
                        filter_params.num_of_values = 1U;
                        filter_params.value.str_handle = &string_filter_value;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                    }
                break;

                case GSA_PARAM_TYPE_GENRE:
                case GSA_PARAM_TYPE_SUB_GENRE:
                case GSA_PARAM_TYPE_PRICE_MIN:
                case GSA_PARAM_TYPE_PRICE_MAX:
                case GSA_PARAM_TYPE_MAX_RESULTS_SOURCE:
                case GSA_PARAM_TYPE_STAR_RATING_MIN:
                case GSA_PARAM_TYPE_STAR_RATING_MAX:
                case GSA_PARAM_TYPE_PARENTAL_RATING_MIN:
                case GSA_PARAM_TYPE_PARENTAL_RATING_MAX:
                case GSA_PARAM_TYPE_START_TIME:
                case GSA_PARAM_TYPE_END_TIME:
                case GSA_PARAM_TYPE_TIME_RANGE_START_TIME:
                case GSA_PARAM_TYPE_TIME_RANGE_END_TIME:

                    (void)GSA_CMDC_Plugin_UpdateComputeFilter(&operation_criteria.criteria_param_bag[my_index],
                                                              compute_filters);
                break;

                /* Collapsing ID */
                case GSA_PARAM_TYPE_COLLAPSED_ID:
                    if((GSA_STRING_TYPE_SYSTEM_STRING == operation_criteria.criteria_param_bag[my_index].data.string_data.string_type)
                       && (SYSTEMSTRING_NULL_HANDLE != operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string))
                    {
                        string_filter_value = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;

                        filter_params.filter_param_id = CMDC_API_FILTER_S_COLLAPSING_LOCATOR;
                        filter_params.num_of_values = 1U;
                        filter_params.value.str_handle = &string_filter_value;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                    }
                break;

                case GSA_PARAM_TYPE_JUMP_STRING:
                {
                    if((GSA_STRING_TYPE_SYSTEM_STRING == operation_criteria.criteria_param_bag[my_index].data.string_data.string_type)
                       && (SYSTEMSTRING_NULL_HANDLE != operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string))
                    {
                        filter_params.filter_param_id = CMDC_API_FILTER_S_JUMP;
                        filter_params.num_of_values = 1U;
                        filter_params.value.str_handle = &(operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string);
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle,
                                                  1U,
                                                  &filter_params);
                    }
                }
                break;

                case GSA_PARAM_TYPE_CAROUSEL_MODE:
                {
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.int_value;
                    /* set only when carousel mode is ON */
                    if((NULL != search_session) &&
                       ((uint32_t)GSA_CAROUSEL_MODE_ON == int_filter_value))
                    {
                        search_session->carousel_mode = GSA_CAROUSEL_MODE_ON;
                        bool_filter_value = CMDC_API_BOOLEAN_TRUE;
                        filter_params.filter_param_id = CMDC_API_FILTER_B_CAROUSEL;
                        filter_params.num_of_values = 1U;
                        filter_params.value.bool_value = &bool_filter_value;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle,
                                                  1U,
                                                  &filter_params);
                    }
                }
                break;

                case GSA_PARAM_TYPE_CURRENCY_CODE:
                    if((GSA_STRING_TYPE_SYSTEM_STRING == operation_criteria.criteria_param_bag[my_index].data.string_data.string_type)
                       && (SYSTEMSTRING_NULL_HANDLE != operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string))
                    {
                        string_filter_value = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;

                        filter_params.filter_param_id = CMDC_API_FILTER_S_CURRENCY;
                        filter_params.num_of_values = 1U;
                        filter_params.value.str_handle = &string_filter_value;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle,
                                                  1U,
                                                  &filter_params);
                    }
                break;

                case GSA_PARAM_TYPE_S_LOCATOR:
                {
                    if((GSA_STRING_TYPE_SYSTEM_STRING == operation_criteria.criteria_param_bag[my_index].data.string_data.string_type)
                       && (SYSTEMSTRING_NULL_HANDLE != operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string))
                    {
                        filter_params.filter_param_id = CMDC_API_FILTER_S_LOCATOR;
                        filter_params.num_of_values = 1U;
                        filter_params.value.str_handle = &(operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string);
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle,
                                                  1U,
                                                  &filter_params);
                    }
                }
                break;

                case GSA_PARAM_TYPE_SKIP_INDEX:
                {
                    skip_value =operation_criteria.criteria_param_bag[my_index].data.sign_int_value;

                    filter_params.filter_param_id = CMDC_API_FILTER_I_SKIP_INDEX;
                    filter_params.num_of_values = 1U;
                    filter_params.value.int_value = (uint32_t *)&skip_value;
                    CMDC_API_Set_FilterParams(operation_criteria.request_handle,
                                              1U,
                                              &filter_params);
                }
                break;

                case GSA_PARAM_TYPE_CLIENT_ID:
                    if((GSA_STRING_TYPE_SYSTEM_STRING == operation_criteria.criteria_param_bag[my_index].data.string_data.string_type)
                       && (SYSTEMSTRING_NULL_HANDLE != operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string))
                    {
                        string_filter_value = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;

                        filter_params.filter_param_id = CMDC_API_FILTER_S_CLIENT_ID;
                        filter_params.num_of_values = 1U;
                        filter_params.value.str_handle = &string_filter_value;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                    }
                break;

                case GSA_PARAM_TYPE_MY_ENTITLEMENTS:
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.int_value;
                    if( (GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE != int_filter_value) &&
                        ( true == (bool)int_filter_value ))
                    {
                        /* Retrieval type will be set to content list if entitlement flag is set */
                        *(operation_criteria.cmdc_retrv_type) = CMDC_API_RETRIEVAL_TYPE_ENTITLED_CONTENT_LIST;
                    }
                break;

                case GSA_PARAM_TYPE_NCID_BITS:
                    if((GSA_STRING_TYPE_SYSTEM_STRING == operation_criteria.criteria_param_bag[my_index].data.string_data.string_type)
                       && (SYSTEMSTRING_NULL_HANDLE != operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string))
                    {
                        string_filter_value = operation_criteria.criteria_param_bag[my_index].data.string_data.string.system_string;

                        filter_params.filter_param_id = CMDC_API_FILTER_S_NCID_MASK;
                        filter_params.num_of_values = 1U;
                        filter_params.value.str_handle = &string_filter_value;
                        CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                    }
                break;

                case GSA_PARAM_TYPE_RECOMMENDATION_PANEL:
                {
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.int_value;

                    filter_params.filter_param_id = CMDC_API_FILTER_I_PANEL;
                    filter_params.num_of_values = 1U;
                    filter_params.value.int_value = &int_filter_value;
                    CMDC_API_Set_FilterParams(operation_criteria.request_handle,
                                              1U,
                                              &filter_params);
                }
                break;

                case GSA_PARAM_TYPE_RECOMMENDATION_TYPE:
                {
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.int_value;

                    if((GSA_RECOMMENDATION_TYPE_UNDEF < (GSA_RECOMMENDATION_TYPE)int_filter_value) &&
                       (GSA_RECOMMENDATION_TYPE_LAST_VALUE > (GSA_RECOMMENDATION_TYPE)int_filter_value))
                    {
                        *(operation_criteria.cmdc_retrv_type) = GSA_CMDC_Plugin_ConvertGSARecommendTypeToCMDCType((GSA_RECOMMENDATION_TYPE)int_filter_value);
                    }
                }
                break;

                case GSA_PARAM_TYPE_JUMP_STRING_DIRECTION:
                {
                    (void)GSA_CMDC_Plugin_SetDirectionFilter(&(operation_criteria.criteria_param_bag[my_index]),
                                                             search_session,
                                                             operation_criteria.request_handle);
                }
                break;

                case GSA_PARAM_TYPE_ISPURCHASABLE_FLAG:
                {
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.int_value;
                    GSA_CMDC_Plugin_SetIsPurchasableFilter(operation_criteria.request_handle, int_filter_value);
                }
                break;

                case GSA_PARAM_TYPE_HAS_PARENT_GROUP_FLAG:
                {
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.int_value;
                    GSA_CMDC_Plugin_SetHasParentGroupFilter(operation_criteria.request_handle, int_filter_value);
                }
                break;

                case GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG:
                {
                    content_instance_flag = operation_criteria.criteria_param_bag[my_index].data.int_value;
                }
                break;

                case GSA_PARAM_TYPE_SEARCH_ORIGIN:
                {
                    if((NULL != search_session))
                    {
                        search_session->search_origin = (GSA_SEARCH_ORIGIN)operation_criteria.criteria_param_bag[my_index].data.int_value;
                    }
                }
                break;

                case GSA_PARAM_TYPE_EPISODE_NUMBER:
                {
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.sign_int_value;

                    filter_params.filter_param_id = CMDC_API_FILTER_I_EPISODE_NUMBER;
                    filter_params.num_of_values = 1U;
                    filter_params.value.int_value = (uint32_t *)&int_filter_value;
                    CMDC_API_Set_FilterParams(operation_criteria.request_handle,
                                              1U,
                                              &filter_params);
                }
                break;

                case GSA_PARAM_TYPE_SEASON_NUMBER:
                {
                    int_filter_value = operation_criteria.criteria_param_bag[my_index].data.sign_int_value;

                    filter_params.filter_param_id = CMDC_API_FILTER_I_SEASON_NUMBER;
                    filter_params.num_of_values = 1U;
                    filter_params.value.int_value = (uint32_t *)&int_filter_value;
                    CMDC_API_Set_FilterParams(operation_criteria.request_handle,
                                              1U,
                                              &filter_params);
                }
                break;

                default:
                break;
            }
        }

        if(GSA_SEARCH_SOURCE_INVALID != operation_source_mask)
        {
            (void)GSA_CMDC_Plugin_SetCMDCSourceFilter(operation_source_mask, content_instance_flag,
                                                   operation_criteria.request_handle);
        }

        (void)GSA_CMDC_Plugin_SetCMDCRangeFilters(operation_criteria.request_handle, compute_filters);

        int_filter_value = 0U;

        if((NULL != compute_filters) &&
           (compute_filters->max_results_config_count > 0U))
        {
            int_filter_value = compute_filters->max_results_config_arr[0];

            for(my_index = 0U; my_index < (uint32_t)(compute_filters->max_results_config_count-1U); my_index++)
            {
                if(compute_filters->max_results_config_arr[my_index] > compute_filters->max_results_config_arr[my_index+1])
                {
                    int_filter_value = compute_filters->max_results_config_arr[my_index];
                }
                else if(int_filter_value < compute_filters->max_results_config_arr[my_index+1])
                {
                    int_filter_value = compute_filters->max_results_config_arr[my_index+1];
                }
            }
        }

        if ((GSA_CMDC_PLUGIN_SEARCH_OPERATION == operation_criteria.operation_type) &&
            (NULL != search_config))
        {
            /* collapse filter */
            bool_filter_value = ((search_config->is_collapse_disabled) ? CMDC_API_BOOLEAN_FALSE : CMDC_API_BOOLEAN_TRUE);
            filter_params.filter_param_id = CMDC_API_FILTER_B_COLLAPSE;
            filter_params.num_of_values = 1U;
            filter_params.value.bool_value = &bool_filter_value;
            CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);

            if(int_filter_value < search_config->max_results_req)
            {
                int_filter_value = search_config->max_results_req;
            }

            if((search_config->search_string_info.search_string.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
               && (search_config->search_string_info.search_string.string.system_string != SYSTEMSTRING_NULL_HANDLE))
            {
                search_string = search_config->search_string_info.search_string.string.system_string ;
                search_string_field = search_config->search_string_info.string_fields;
            }

            if(GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH == search_config->search_type)
            {
                max_results = GSA_CMDC_PLUGIN_MAX_RECOMMENDATIONS;
            }
            else if( 0U == search_config->results_window_size )
            {
                max_results = GSA_CMDC_PLUGIN_MAX_REQUIRED_RESULTS;
            }
            else
            {
                max_results = search_config->results_window_size;
            }
        }
        else if(GSA_CMDC_PLUGIN_QUERY_OPERATION == operation_criteria.operation_type)
        {
            /* Set max_results to GSA_CMDC_PLUGIN_MAX_REQUIRED_RESULTS only for
            normal search, for advanced query max_results should be zero */
            int_filter_value = 0U;
        }
        else if((GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION == operation_criteria.operation_type) &&
                (NULL != autocomplete_config))
        {
            if(int_filter_value < autocomplete_config->max_results)
            {
                int_filter_value = autocomplete_config->max_results;
            }

            if (autocomplete_config->string_fields)
            {
                search_string_field = autocomplete_config->string_fields;
            }

            max_results = GSA_CMDC_PLUGIN_MAX_REQUIRED_RESULTS;
        }
        else
        {
            GCPL_DBG_INFO(("Operation type is invalid"));
        }

        if((SYSTEMLANG_NONE != system_lang_value) && (SYSTEMLANG_ANY != system_lang_value))
        {
            filter_params.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
            filter_params.num_of_values = 1U;
            filter_params.value.syslang_handle = &system_lang_value;
            CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
        }

        /* Check if int_filter_value is a non-zero value, so that a valid count is set in CMDC */
        int_filter_value = ((int_filter_value != 0U) && (int_filter_value < max_results)) ?
                                                         int_filter_value : max_results;

        /* CMDC_API_FILTER_I_COUNT is not required/supported to set for LABELED_MULTIWORD_SUGGESTION */
        if (CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION != *(operation_criteria.cmdc_retrv_type))
        {
            filter_params.filter_param_id = CMDC_API_FILTER_I_COUNT;
            filter_params.num_of_values = 1U;
            filter_params.value.int_value = &int_filter_value;
            CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
        }

        /* Set string related filters (CMDC_API_FILTER_I_SEARCH_FIELD_TYPE, CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE and
                                       CMDC_API_FILTER_S_SEARCH_STRING) in CMDC */
        GSA_CMDC_Plugin_SetCMDCStringFilterParams(&operation_criteria, search_string_field, search_string);

        string_filter_value = SYSTEMSTRING_NULL_HANDLE;

        /* genre and sub-genres shall be concatenated and written into a systemstring handle,
           only if genre is valid, because zero is not considered to be a valid genre */
        if ((compute_filters != NULL) && (compute_filters->genre_str[0] != (uint8_t)0U))
        {
            GSA_CMDC_Plugin_CreateGenreSubgenreSysString(compute_filters, &string_filter_value);

            if(SYSTEMSTRING_NULL_HANDLE != string_filter_value)
            {
                filter_params.filter_param_id = CMDC_API_FILTER_S_GENRE;
                filter_params.num_of_values = 1U;
                filter_params.value.str_handle = &string_filter_value;

                CMDC_API_Set_FilterParams(operation_criteria.request_handle, 1U, &filter_params);
                SYSTEMSTRING_Destroy(string_filter_value);
                string_filter_value = SYSTEMSTRING_NULL_HANDLE;
            }
        }

    }

    if(NULL != compute_filters)
    {
        GSA_CMDC_Plugin_Free(compute_filters);
        compute_filters = NULL;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCMDCExpandFilters
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_SetCMDCExpandFilters(GSA_CMDC_PLUGIN_SEARCH_SESSION *session_info,
                                                       GSA_GROUP_ID collapse_id)
{
    GSA_PLUGIN_STATUS       filter_status = GSA_PLUGIN_STATUS_NOT_OK;
    CMDC_API_Filter_Info_t  filter_params;
    uint32_t                int_filter_value;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetCMDCExpandFilters");

    session_info = session_info;

    if( (NULL != session_info) && (SYSTEMSTRING_NULL_HANDLE != collapse_id))
    {
        int_filter_value = GSA_CMDC_PLUGIN_MAX_EXPAND_COUNT;
        filter_params.filter_param_id = CMDC_API_FILTER_I_COUNT;
        filter_params.num_of_values = 1U;
        filter_params.value.int_value = &(int_filter_value);
        CMDC_API_Set_FilterParams(session_info->cmdc_expand_req_handle, 1U, &filter_params);

        int_filter_value = CMDC_API_PB_FILTER_DIRECTION_FORWARD;
        filter_params.filter_param_id = CMDC_API_FILTER_I_DIRECTION;
        filter_params.num_of_values = 1U;
        filter_params.value.int_value = &(int_filter_value);
        CMDC_API_Set_FilterParams(session_info->cmdc_expand_req_handle, 1U, &filter_params);

        filter_params.filter_param_id = CMDC_API_FILTER_S_COLLAPSING_LOCATOR;
        filter_params.num_of_values = 1U;
        filter_params.value.str_handle = &(collapse_id);
        CMDC_API_Set_FilterParams(session_info->cmdc_expand_req_handle, 1U, &filter_params);
        filter_status = GSA_PLUGIN_STATUS_OK;
    }

    GCPL_DBG_EXIT(filter_status);

    return(filter_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetRules
*
******************************************************************************/
/*!
*  \brief
*  This function will give the relevancy string handle based on the type of search origin.
*  \param[in]   search_origin             Search origin type.
*  \param[in]   classif_id                Classification id string.
*  \param[out]  relevancy_str_handle      Relevancy string handle.
*  \return
******************************************************************************/
static void GSA_CMDC_Plugin_SetRules(GSA_SEARCH_ORIGIN search_origin,
                                                  uint8_t* classif_id,
                                                  SYSTEMSTRING_Handle *relevancy_str_handle)
{
    uint8_t  *string_buffer = NULL;
    size_t   string_size = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetRules");

    string_buffer = (uint8_t *)GSA_CMDC_Plugin_Malloc(GSA_CMDC_PLUGIN_MAX_STRING_LEN);

    if(NULL != string_buffer)
    {
        switch(search_origin)
        {
            case GSA_SEARCH_ORIGIN_STORE:
                if(classif_id != NULL)
                {
                    (void)snprintf((char*)string_buffer,GSA_CMDC_PLUGIN_MAX_STRING_LEN,"classifid:%s~source:vod~location:titlecredits",classif_id);
                }
                break;
            case GSA_SEARCH_ORIGIN_MAIN_MENU:
                (void)snprintf((char*)string_buffer,GSA_CMDC_PLUGIN_MAX_STRING_LEN,"location:titlecredits");
                break;
            case GSA_SEARCH_ORIGIN_GUIDE:
                (void)snprintf((char*)string_buffer,GSA_CMDC_PLUGIN_MAX_STRING_LEN,"source:ltv~location:titlecredits");
                break;
            case GSA_SEARCH_ORIGIN_LIBRARY:
                (void)snprintf((char*)string_buffer,GSA_CMDC_PLUGIN_MAX_STRING_LEN,"source:pvr~location:titlecredits");
                break;
            default:
                string_buffer[0] = 0U;
                break;
        }
        string_size = strlen((char*)string_buffer);
        (void)SYSTEMSTRING_Create(string_buffer,
                                  (uint8_t)string_size,
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  SYSTEMLANG_TO_NUMBER('e','n','g'),
                                  true,
                                  relevancy_str_handle);

        GCPL_DBG_INFO(("relevancy_str_handle = 0x%X",*relevancy_str_handle));

        GSA_CMDC_Plugin_Free(string_buffer);
    }

    GCPL_DBG_EXIT(0);
    return;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetSortRelevancy
*
******************************************************************************/
/*!
*  \brief
*  This function will set the criteria for relevancy sort.
*  \param[in]   operation_criteria        Criteria for performing operation.
*  \param[out]  relevancy_str_handle      Relevancy string handle.
*  \return
******************************************************************************/
static void GSA_CMDC_Plugin_SetSortRelevancy(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria,
                                             SYSTEMSTRING_Handle *relevancy_str_handle)
{
    uint32_t               my_index;
    GSA_LOCATOR            *pLocator     = NULL;
    GSA_SEARCH_ORIGIN      search_origin = GSA_SEARCH_ORIGIN_UNDEF;
    uint8_t                *classif_id = NULL;
    SYSTEMLOCATOR_Protocol locator_protocol = SYSTEMLOCATOR_PROTOCOL_INVALID;
    uint32_t               prop_val = 0U;
    GSA_CMDC_PLUGIN_CFG_INFO config_info;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetSortRelevancy");

    operation_criteria = operation_criteria;

    /* One more than number of criteria has to be handled to set filters params
           like source filter from operation configuration. */
    for (my_index = 0U; my_index <= operation_criteria->num_criteria; my_index++)
    {
        switch(operation_criteria->criteria_param_bag[my_index].type)
        {
            /* These two param types are required to set the sort rules */
            /* Classification id */
            case GSA_PARAM_TYPE_CLASSIFICATION_ID_LOCATOR:
                GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_CLASSIFICATION_ID_USAGE_TYPE,
                                                      &config_info);

                if (NULL != operation_criteria->criteria_param_bag[my_index].data.aggr_data.pData )
                {
                    classif_id = (uint8_t *)GSA_CMDC_Plugin_Malloc(GSA_CMDC_PLUGIN_MAX_SYSLOC_STRING_SIZE);

                    pLocator = (GSA_LOCATOR*)operation_criteria->criteria_param_bag[my_index].data.aggr_data.pData;

                    if( (pLocator != NULL) && (classif_id != NULL) )
                    {
                        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetProtocol(pLocator->locator.locator_handle,&locator_protocol))
                        {
                            GCPL_DBG_ERROR(("Bad locator protocol"));
                        }
                        else
                        {
                            memset(classif_id,0,GSA_CMDC_PLUGIN_MAX_SYSLOC_STRING_SIZE);
                            if (locator_protocol == SYSTEMLOCATOR_PROTOCOL_TVA)
                            {
                                if (SYSTEMLOCATOR_GetStringProperty(pLocator->locator.locator_handle,
                                                                    SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                                    GSA_CMDC_PLUGIN_MAX_SYSLOC_STRING_SIZE,
                                                                    classif_id) != SYSTEMLOCATOR_STATUS_OK)
                                {
                                    GCPL_DBG_ERROR(("Property SYSTEMLOCATOR_PROPID_S_CRID_URI failed"));
                                }
                            }
                            else
                            {
                                if (SYSTEMLOCATOR_GetIntegerProperty(pLocator->locator.locator_handle,
                                                                    SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID,
                                                                    &prop_val) != SYSTEMLOCATOR_STATUS_OK)
                                {
                                    GCPL_DBG_ERROR(("Property SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID failed"));
                                }
                                else
                                {
                                    (void)snprintf((char*)classif_id,GSA_CMDC_PLUGIN_MAX_SYSLOC_STRING_SIZE,"%d",prop_val);
                                }
                            }
                            GCPL_DBG_INFO(("classif_id = %s",classif_id));
                        }
                    }
                }
            break;

            /* Search origin */
            case GSA_PARAM_TYPE_SEARCH_ORIGIN:
                search_origin = (GSA_SEARCH_ORIGIN)operation_criteria->criteria_param_bag[my_index].data.int_value;
            break;

            default:
            break;
        }
    }

    if( (search_origin > GSA_SEARCH_ORIGIN_UNDEF) &&
        (search_origin < GSA_SEARCH_ORIGIN_LAST_VALUE) )
    {
        GSA_CMDC_Plugin_SetRules(search_origin,
                                 classif_id,
                                 relevancy_str_handle);
    }
    if(classif_id != NULL)
    {
        GSA_CMDC_Plugin_Free(classif_id);
    }

    GCPL_DBG_EXIT(0);
    return;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_IsSortTypeCombinable
*
******************************************************************************/
/*!
*  \brief
*  This function will return true/false based on whether the input sort_field_type
*  can be used in combination with other sort fields/not.
*  \param[in]   sort_field_type        GSA sort field type to be checked.
*  \return true - if combinable, false - if not allowed to be used in combination.
******************************************************************************/
static bool GSA_CMDC_Plugin_IsSortTypeCombinable(GSA_SORT_FIELD sort_field_type)
{
    bool is_combinable = true;
    GSA_CMDC_PLUGIN_CFG_INFO config_info;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_IsSortTypeCombinable");

    switch(sort_field_type)
    {
        case GSA_RESULT_SORT_FIELD_START_TIME:
        case GSA_RESULT_SORT_FIELD_RELEVANCY:
        case GSA_RESULT_SORT_FIELD_SPECIAL_CHRONOLOGICAL:
        case GSA_RESULT_SORT_FIELD_SEQUENCE:
        case GSA_RESULT_SORT_FIELD_SORT_NAME:
            is_combinable = false;
        /*lint -fallthrough */
        break;
/*
 * Sort Criteria in case of GSA_RESULT_SORT_FIELD_RESULT_NAME will be decided based on config file.
 * Section in config file : GCPL_CONFIG and key : GCPL_SORT_CRITERIA_RESULT_NAME.
 * If GCPL_SORT_CRITERIA_RESULT_NAME is defined to 11(sort type "title") in config file,
 * GSA_RESULT_SORT_FIELD_RESULT_NAME sort criteria will be assigned to title instead of alpha and can be combined with multiple sort.
 * If GCPL_SORT_CRITERIA_RESULT_NAME is not defined/defined to 1(sort type "alpha"),
 * GSA_RESULT_SORT_FIELD_RESULT_NAME  sort criteria will be assigned to default value alpha and cannot be combine with any other sort.
*/
        case GSA_RESULT_SORT_FIELD_RESULT_NAME:
        {
            config_info.sort_type_for_result_name = 0U;
            GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_SORT_TYPE_FOR_RESULT_NAME,
                                                  &config_info);
            if(CMDC_API_PB_SORT_TYPE_ALPHA == config_info.sort_type_for_result_name)
            {
                is_combinable = false;
            }
        }
        break;

        default:
        break;
    }

    GCPL_DBG_EXIT(is_combinable);
    return is_combinable;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCMDCSortParams
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_SetCMDCSortParams(GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria)
{
    CMDC_API_Sort_Info_t *sort_info = NULL;
    GSA_SORT_CRITERIA_LIST *sort_info_list = NULL;
    uint8_t sort_index = 0U;
    uint32_t sort_count = 0U;
    GSA_PLUGIN_STATUS sort_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle relevancy_str_handle = SYSTEMSTRING_NULL_HANDLE;
    bool is_sort_combinable;
    GSA_CMDC_PLUGIN_CFG_INFO config_info;
    bool is_sort_param_required = true;
    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetCMDCSortParams");

    /* Sort info is not required for autocomplete and alphabetical sorting is
       performed by CMDC server by default. CMDC Group member request also
       doesn't require sort params */
    if((GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION == operation_criteria.operation_type) ||
       (CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER == *(operation_criteria.cmdc_retrv_type)))
    {
        sort_status = GSA_PLUGIN_STATUS_OK;
    }
    else if ((GSA_CMDC_PLUGIN_SEARCH_OPERATION == operation_criteria.operation_type) ||
        (GSA_CMDC_PLUGIN_QUERY_OPERATION == operation_criteria.operation_type))
    {
        sort_info_list = &(((GSA_SEARCH_CONFIGURATIONS *)operation_criteria.operation_config)->sort_criteria);

        /* If num_sort_criterion is zero then sort is not required */
        if(0U == sort_info_list->num_sort_criterion)
        {
            sort_status = GSA_PLUGIN_STATUS_OK;
        }
    }
    else
    {
        GCPL_DBG_INFO(("Operation type is invalid"));
    }

    if((NULL != sort_info_list) && (sort_info_list->num_sort_criterion > 0U))
    {
        GCPL_DBG_INFO((" num_sort %d", sort_info_list->num_sort_criterion));

        sort_info = (CMDC_API_Sort_Info_t *)GSA_CMDC_Plugin_Malloc(
                                (sort_info_list->num_sort_criterion)*sizeof(CMDC_API_Sort_Info_t));

        if(NULL != sort_info)
        {
            memset(sort_info, 0, (sort_info_list->num_sort_criterion)*sizeof(CMDC_API_Sort_Info_t));

            for(sort_index = 0U, sort_count = 0U; sort_index < sort_info_list->num_sort_criterion; sort_index++)
            {
                sort_status = GSA_PLUGIN_STATUS_OK;
                is_sort_param_required = true;

                switch(sort_info_list->criteria[sort_index].field_type)
                {
                    case GSA_RESULT_SORT_FIELD_RESULT_NAME:
                        {
                            config_info.sort_type_for_result_name = 0U;
                            GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_SORT_TYPE_FOR_RESULT_NAME,
                                                                  &config_info);
                            sort_info[sort_count].sort_criteria = config_info.sort_type_for_result_name;
                        }
                        break;

                    case GSA_RESULT_SORT_FIELD_START_TIME:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME;
                        break;

                    case GSA_RESULT_SORT_FIELD_RELEVANCY:

                        GSA_CMDC_Plugin_SetSortRelevancy(&operation_criteria,&relevancy_str_handle);

                        if(SYSTEMSTRING_NULL_HANDLE != relevancy_str_handle)
                        {
                            sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_RELEVANCY;
                            sort_info[sort_count].num_of_values = 1U;
                            sort_info[sort_count].value.str_handle = &relevancy_str_handle;
                        }
                        else
                        {
                            sort_status = GSA_PLUGIN_STATUS_NOT_OK;
                        }
                        break;

                    case GSA_RESULT_SORT_FIELD_STAR_RATING:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_STAR_RATING;
                        break;

                    case GSA_RESULT_SORT_FIELD_YEAR_OF_RELEASE:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_PRODUCTION_YEAR;
                        break;

                    case GSA_RESULT_SORT_FIELD_SPECIAL_CHRONOLOGICAL:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_SPECIAL_CHRONOLOGICAL;
                        break;

                    case GSA_RESULT_SORT_FIELD_SEQUENCE:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_SEQ;
                        break;

                    case GSA_RESULT_SORT_FIELD_SEASON_NUMBER:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_SEASON_NUMBER;
                        break;

                    case GSA_RESULT_SORT_FIELD_EPISODE_NUMBER:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_EPISODE_NUMBER;
                        break;

                    case GSA_RESULT_SORT_FIELD_POPULARITY_RATING:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_POPULARITY;
                        break;

                    /* Broadcaster also has liberty to populate any property  like production year as
                       exhibition time property in result. */
                    case GSA_RESULT_SORT_FIELD_EXHIBITION_TIME:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_EXHIBITION_DATETIME;
                        break;

                    case GSA_RESULT_SORT_FIELD_SORT_NAME:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_SORT_TITLE;
                        break;

                    case GSA_RESULT_SORT_FIELD_ADDED_TIME:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_DATE_TIME_ADDED;
                        break;

                    case GSA_RESULT_SORT_FIELD_GROUP_ORDER:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_GROUP_ORDER;
                        break;

                    case GSA_RESULT_SORT_FIELD_RESULT_SOURCE:
                        /* making sure function returns GSA_PLUGIN_STATUS_OK if sort by source is selcted */
                        break;

                    case GSA_RESULT_SORT_FIELD_CONTENT_ORDER_NUMBER:
                        sort_info[sort_count].sort_criteria = CMDC_API_PB_SORT_TYPE_CONTENT_ORDER_NUMBER;
                        break;

                    case GSA_RESULT_SORT_FIELD_DEFAULT:
                    {
                        /* CQ#2230699 of 2221243:
                         * Plug-in validation getting failed for recommendation search.
                         */
                        is_sort_param_required = false;
                    }
                        break;
                    default:
                        sort_status = GSA_PLUGIN_STATUS_NOT_OK;
                        break;
                }

                if((GSA_PLUGIN_STATUS_OK == sort_status)&&(true==is_sort_param_required))
                {
                    /* MSCQ1088265:[CG223.2] [GSA-CMDC-PLUGIN] Relevancy sort type shouldn't have sort order */
                    if (GSA_RESULT_SORT_FIELD_RELEVANCY == sort_info_list->criteria[sort_index].field_type)
                    {
                        GCPL_DBG_INFO(("Sort field type is RELEVANCY, sort direction need not be set"));
                    }
                    else if(sort_info_list->criteria[sort_index].order_type == GSA_SORT_ORDER_ASCENDING)
                    {
                        sort_info[sort_count].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
                    }
                    else if(sort_info_list->criteria[sort_index].order_type == GSA_SORT_ORDER_DESCENDING)
                    {
                        sort_info[sort_count].sort_direction = CMDC_API_PB_DIRECTION_BACKWARD;
                    }
                    else
                    {
                        GCPL_DBG_INFO(("Sort order type is neither Ascending nor Descending"));
                    }

                    is_sort_combinable = true;
                    is_sort_combinable = GSA_CMDC_Plugin_IsSortTypeCombinable(sort_info_list->criteria[sort_index].field_type);

                    if(GSA_RESULT_SORT_FIELD_RESULT_SOURCE == sort_info_list->criteria[sort_index].field_type)
                    {
                        GCPL_DBG_INFO(("Sort field type is SOURCE ORDER, sort count should not be incremented"));
                    }
                    else if( (false == is_sort_combinable) && (0U == sort_count) )
                    {
                        /* If the sort field can't be used in combination with other sort &
                           appears in the applicable primary position,subsequent sort fields
                           must be discarded */
                        sort_count++;
                        sort_index = sort_info_list->num_sort_criterion;
                    }
                    else if( (false == is_sort_combinable) && (0U != sort_index) )
                    {
                        /* If the sort field can't be used in combination with other sort &
                           doesn't appear in primary position(0th index),current & subsequent
                           sort fields should be discarded */
                        sort_index = sort_info_list->num_sort_criterion;
                    }
                    else
                    {
                        /* If the sort field can be used in combination with other sort,
                           increment the sort_count to check for other sort fields */
                        sort_count++;
                    }
                }

                /* Also limit the sort fields set, to a maximum of 3. If more than 3 sort
                   fields are set, subsequent sort fields must be discarded */
                if(sort_count >= 3U)
                {
                    /* Set condition to break out of the for loop */
                    sort_index = sort_info_list->num_sort_criterion;
                }
            }

            if(0U != sort_count)
            {
                cmdc_req_status = CMDC_API_Set_SortParams(operation_criteria.request_handle,
                                                          sort_count,
                                                          sort_info);

                if(CMDC_API_STATUS_OK == cmdc_req_status)
                {
                    sort_status = GSA_PLUGIN_STATUS_OK;
                }
            }

            if (relevancy_str_handle != SYSTEMSTRING_NULL_HANDLE)
            {
                /* Destroy the systemstring handle */
                (void) SYSTEMSTRING_Destroy(relevancy_str_handle);
            }
            GSA_CMDC_Plugin_Free(sort_info);
            sort_info = NULL;
        }
    }

    GCPL_DBG_EXIT(sort_status);
    return(sort_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_FrameCMDCContentRequest
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_FrameCMDCContentRequest(GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria,
                                                          void *session)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_FrameCMDCContentRequest");

    cmdc_plugin_status = GSA_CMDC_Plugin_SetCMDCFilterParams(operation_criteria,
                                                             session);

    cmdc_plugin_status = GSA_CMDC_Plugin_SetCMDCSortParams(operation_criteria);

    if(NULL != operation_criteria.criteria_param_bag)
    {
        (void)GSA_CMDC_Plugin_FreeParamDataMem(&operation_criteria);
        GSA_CMDC_Plugin_Free(operation_criteria.criteria_param_bag);
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetGenreSubGenre
*
******************************************************************************/
/*!
*  \brief           This function will extract genre and subgenre values from genre system string.
*
*  \param[in]       genre_string - Genre system string in the format "genre~subgenre".
*  \param[out]       genre - Reference to genre which has to be updated.
*  \param[out]       sub_genre - Reference to subgenre which has to be updated.
*  \return          GSA_PLUGIN_STATUS
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_GetGenreSubGenre(SYSTEMSTRING_Handle genre_string,
                                                            uint8_t *genre,uint8_t *sub_genre)
{
    SYSTEM_STATUS system_status = SYSTEMSTRING_STATUS_FAILED;
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint8_t buffer[GSA_CMDC_PLUGIN_MAX_GENRE_SUBGENRE_STR_LEN] = {0};
    uint8_t *sub_genre_buff = NULL;
    uint8_t *genre_buff = NULL;
    uint8_t genre_index = 0U;
    uint32_t actual_len = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetGenreSubGenre");

    system_status = SYSTEMSTRING_GetBytes(genre_string,
                                   SYSTEMSTRING_ENCODING_UNCHANGED,
                                   GSA_CMDC_PLUGIN_MAX_GENRE_SUBGENRE_STR_LEN,
                                   &actual_len,
                                   buffer);

    if(SYSTEMSTRING_STATUS_OK == system_status)
    {
        genre_buff = (uint8_t *)GSA_CMDC_Plugin_Malloc(GSA_CMDC_PLUGIN_MAX_GENRE_SUBGENRE_STR_LEN);

        if(NULL != genre_buff)
        {
            while((genre_index < GSA_CMDC_PLUGIN_MAX_GENRE_SUBGENRE_STR_LEN) &&
                  (buffer[genre_index] != GSA_CMDC_PLUGIN_GENRE_SUBGENRE_SEPARATOR))
            {
                genre_buff[genre_index] = buffer[genre_index];
                genre_index++;
            }
            genre_buff[genre_index] = '\0';

            sub_genre_buff = (uint8_t *)strchr((char *)buffer, (int)GSA_CMDC_PLUGIN_GENRE_SUBGENRE_SEPARATOR);

            GCPL_DBG_INFO(("Genre String [%s]", genre_buff));

            *genre = (uint8_t)strtol((char *)genre_buff, NULL, GSA_CMDC_PLUGIN_BASE_16);

            if(NULL != sub_genre_buff)
            {
                GCPL_DBG_INFO(("Sub Genre String [%s]", (sub_genre_buff+1)));

                /* Subgenre buffer will point to first occurence of '~'. So parsing should
                   start with its next char */
                *sub_genre = (uint8_t)strtol((char *)(sub_genre_buff+1), NULL, GSA_CMDC_PLUGIN_BASE_16);
            }
            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;

            GSA_CMDC_Plugin_Free(genre_buff);
        }
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);

    return cmdc_plugin_status;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_HexByteToInt
*
*******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
*******************************************************************************/
static uint8_t GSA_CMDC_Plugin_HexByteToInt(uint8_t byteVal)
{
    uint8_t intVal = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_HexByteToInt");

    if((byteVal >= (uint8_t)'0') && (byteVal <= (uint8_t)'9'))
    {
        intVal = (byteVal - (uint8_t)'0');
    }
    else if((byteVal >= (uint8_t)'A') && (byteVal <= (uint8_t)'F'))
    {
        intVal = ((byteVal + (uint8_t)0x0A) - (uint8_t)'A');
    }
    else if((byteVal >= (uint8_t)'a') && (byteVal <= (uint8_t)'f'))
    {
        intVal = ((byteVal + (uint8_t)0x0A) - (uint8_t)'a');
    }

    GCPL_DBG_EXIT(intVal);
    return intVal;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetContentBits
*
*******************************************************************************/
/*!
*  \brief       : This function interprets the user-nibbles string encoded in
*                 SYSTEMSTRING handle and populates it in content-bits of GSA_RESULT_ELEM.
*                 user-nibbles is a 2byte string where DVB user-nibbles are encoded
*                 in hexa-decimal format.
*
*  \param[in]   : string_handle - SYSTEMSTRING_Handle of user-nibbles string
*
*  \param[out]  : content_info - integer value of user-nibbles
*
*  \return      : GSA_CMDC_PLUGIN_STATUS_OK - if able to retrieve user-nibbles
*                 GSA_CMDC_PLUGIN_STATUS_NOT_OK - otherwise
*
*******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_GetContentBits(SYSTEMSTRING_Handle string_handle,
                                                                 uint8_t *content_info)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_OK;
    uint8_t user_nibbles[2] = {0, 0};
    uint32_t length = 0U;
    uint8_t higher_nibble = 0U;
    uint8_t lower_nibble = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetContentBits");

    /* Get string from SYSTEMSTRING_Handle */
    if(SYSTEMSTRING_GetBytes(string_handle,
                             SYSTEMSTRING_ENCODING_UNCHANGED,
                             2U,
                             &length,
                             user_nibbles) != SYSTEMSTRING_STATUS_OK)
    {
        GCPL_DBG_ERROR(("Unable to get string from system-string"));
        int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        /* Converting Hexa-decimal encoded value to Integer value */
        higher_nibble = GSA_CMDC_Plugin_HexByteToInt(user_nibbles[0]);
        lower_nibble = GSA_CMDC_Plugin_HexByteToInt(user_nibbles[1]);

        /* Fit both nibbles in uint8_t */
        *content_info = (uint8_t)((higher_nibble << 4) | lower_nibble);
    }

    GCPL_DBG_EXIT(int_status);
    return int_status;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetSingleTimeProperty
*
*******************************************************************************/
/*!
*  \brief       This function retrieves the value from CMDC-C for the properties
*               whose type is SYSTEMTIME_TIMEDATE. This function supports
*               retrievieng only one value i.e. first value.
*
*  \param[in]   object_handle - top level CMDC object handle
*               property_id - CMDC property Id
*  \param[out]  time_value - value of the time property
*  \return      void
*
*******************************************************************************/
static void GSA_CMDC_Plugin_GetSingleTimeProperty(CMDC_API_Object_Handle object_handle,
                                                  uint32_t property_id,
                                                  SYSTEMTIME_TIMEDATE *time_value)
{
    uint32_t num_req_elmnts = 1U;
    SYSTEM_STATUS cmdc_ret_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetSingleTimeProperty");

    *time_value = SYSTEMTIME_TIMEDATE_INVALID;
    cmdc_ret_status = CMDC_API_Create_PropertyTime(object_handle,
                                                   property_id,
                                                   0U,
                                                   &num_req_elmnts,
                                                   time_value);

    GCPL_DBG_INFO(("time value (object = 0x%X, property = 0x%X) = %u, cmdc_ret_status = 0x%X", object_handle,
                                                                    property_id, *time_value, cmdc_ret_status));
    GCPL_UNUSED_VARIABLE(cmdc_ret_status);
    GCPL_DBG_EXIT(0);
    return;
}



/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetExtParambagIntProperty
*
*******************************************************************************/
/*!
*  \brief       This function sets/updates interger property values in
*               extended param_bag.
*
*  \param[in]   param_bag - Extended param-bag handle
*               param_type - integer param whose value to be set in parambag
*               source_mask - types of sources this param is applicable to
*               int_prop_vale - value of the integer property
*  \param[out]  None
*  \return      void
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetExtParambagIntProperty(GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
                                                      GSA_PARAM_TYPE param_type,
                                                      GSA_SEARCH_SOURCE_MASK source_mask,
                                                      uint32_t int_prop_value)
{
    GSA_PARAMETER_BAG_PARAMETER ext_param;
    GSA_API_STATUS ret_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetExtParambagIntProperty");

    memset((void *)&ext_param, 0x0, sizeof(GSA_PARAMETER_BAG_PARAMETER));
    ext_param.type = param_type;
    ext_param.sources = source_mask;
    ext_param.validity = GSA_PARAMETER_VALID;
    ext_param.operator = GSA_PARAMETER_OPERATOR_NONE;
    ext_param.data.int_value = int_prop_value;

    ret_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag,
                                                           &ext_param,
                                                           1U);

    GCPL_DBG_INFO(("param = %d, value = %u, sources = 0x%X, ret_status = 0x%X", param_type, int_prop_value,
                                                                                source_mask, ret_status));
    GCPL_UNUSED_VARIABLE(ret_status);
    GCPL_DBG_EXIT(0);
    return;
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetExtParambagLocatorProperty
*
*******************************************************************************/
/*!
*  \brief       This function sets/updates locator property values in
*               extended param_bag.
*
*  \param[in]   param_bag - Extended param-bag handle
*               param_type - locator param whose value to be set in parambag
*               source_mask - types of sources this param is applicable to
*               locator_prop_value - value of the locator property
*  \param[out]  None
*  \return      void
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetExtParambagLocatorProperty(GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
                                                          GSA_PARAM_TYPE param_type,
                                                          GSA_SEARCH_SOURCE_MASK source_mask,
                                                          SYSTEMLOCATOR_Handle locator_prop_value)
{
    GSA_PARAMETER_BAG_PARAMETER ext_param;
    GSA_API_STATUS ret_status;
    GSA_LOCATOR locator;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetExtParambagLocatorProperty");

    locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
    locator.locator.locator_handle = locator_prop_value;


    memset((void *)&ext_param, 0x0, sizeof(GSA_PARAMETER_BAG_PARAMETER));
    ext_param.type = param_type;
    ext_param.sources = source_mask;
    ext_param.validity = GSA_PARAMETER_VALID;
    ext_param.operator = GSA_PARAMETER_OPERATOR_NONE;
    ext_param.data.aggr_data.pData = &locator;
    ext_param.data.aggr_data.data_len = sizeof(GSA_LOCATOR);

    ret_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag,
                                                           &ext_param,
                                                           1U);

    GCPL_DBG_INFO(("param = %d, value = %u, sources = 0x%X, ret_status = 0x%X", param_type, locator_prop_value,
                                                                                source_mask, ret_status));
    GCPL_UNUSED_VARIABLE(ret_status);
    GCPL_DBG_EXIT(0);
    return;
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetExtParambagStringProperty
*
*******************************************************************************/
/*!
*  \brief       This function sets/updates string property values in
*               extended param_bag.
*
*  \param[in]   param_bag - Extended param-bag handle
*               param_type - integer param whose value to be set in parambag
*               source_mask - types of sources this param is applicable to
*               str_value - value of the string property
*  \param[out]  None
*  \return      void
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetExtParambagStringProperty(GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
                                                         GSA_PARAM_TYPE param_type,
                                                         GSA_SEARCH_SOURCE_MASK source_mask,
                                                         SYSTEMSTRING_Handle str_value)
{
    GSA_PARAMETER_BAG_PARAMETER ext_param;
    GSA_API_STATUS ret_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetExtParambagStringProperty");

    memset((void *)&ext_param, 0x0, sizeof(GSA_PARAMETER_BAG_PARAMETER));
    ext_param.type = param_type;
    ext_param.sources = source_mask;
    ext_param.validity = GSA_PARAMETER_VALID;
    ext_param.operator = GSA_PARAMETER_OPERATOR_NONE;
    ext_param.data.string_data.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    ext_param.data.string_data.string.system_string = str_value;

    ret_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag,
                                                           &ext_param,
                                                           1U);

    GCPL_DBG_INFO(("param = %d, string handle = 0x%X, sources = 0x%X, ret_status = 0x%X", param_type, str_value,
                                                                                          source_mask, ret_status));

    GCPL_UNUSED_VARIABLE(ret_status);
    GCPL_DBG_EXIT(0);
    return;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetEpisodeTitleParamBagProperty
*
*******************************************************************************/
/*!
*  \brief       This function sets episode title of the content in GSA extended
*               results param bag using GSA_PARAM_TYPE_EPISODE_TITLE property.
*
*  \param[in]   content_handle - content handle given by CMDC-C
*               source_mask - types of sources this param is applicable to
*               param_bag - Extended param-bag handle
*  \param[out]  None
*  \return      void
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetEpisodeTitleParamBagProperty(CMDC_API_Object_Handle content_handle,
                                                            GSA_SEARCH_SOURCE_MASK source_mask,
                                                            GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag)
{
    uint32_t num_req_objects = 1U;
    SYSTEMSTRING_Handle string_prop_data = SYSTEMSTRING_NULL_HANDLE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetEpisodeTitleParamBagProperty");

    (void)CMDC_API_Create_PropertyString(content_handle,
                                         CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE,
                                         0U,
                                         &num_req_objects,
                                         &string_prop_data);

    if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
    {
        GSA_CMDC_Plugin_SetExtParambagStringProperty(param_bag,
                                                     GSA_PARAM_TYPE_EPISODE_TITLE,
                                                     source_mask,
                                                     string_prop_data);

        (void)SYSTEMSTRING_Destroy(string_prop_data);
        string_prop_data = SYSTEMSTRING_NULL_HANDLE;
    }

    GCPL_DBG_EXIT(0);
    return;
}

#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetEpisodeDisplayStringProperty
*
*******************************************************************************/
/*!
*  \brief       This function sets episode number of the content in GSA extended
*                 result param bag using GSA_PARAM_TYPE_EPISODE_DISPLAY_STRING property.
*
*  \param[in]   content_handle - content handle given by CMDC-C
*                     source_mask - types of sources this param is applicable to
*                     param_bag - Extended param-bag handle
*  \param[out]  None
*  \return      void
*
*******************************************************************************/

static void GSA_CMDC_Plugin_SetEpisodeDisplayStringProperty(CMDC_API_Object_Handle content_handle,
                                                                        GSA_SEARCH_SOURCE_MASK source_mask,
                                                                        GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag)
{
    uint32_t num_req_objects = 1U;
    SYSTEMSTRING_Handle string_prop_data = SYSTEMSTRING_NULL_HANDLE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetEpisodeDisplayStringProperty");

    (void)CMDC_API_Create_PropertyString(content_handle,
                                         CMDC_API_PROPERTY_CONTENT_S_EPISODE_DISPLAY_STRING,
                                         0U,
                                         &num_req_objects,
                                         &string_prop_data);

    if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
    {
        GSA_CMDC_Plugin_SetExtParambagStringProperty(param_bag,
                                                     GSA_PARAM_TYPE_EPISODE_DISPLAY_STRING,
                                                     source_mask,
                                                     string_prop_data);

        (void)SYSTEMSTRING_Destroy(string_prop_data);
        string_prop_data = SYSTEMSTRING_NULL_HANDLE;
    }

    GCPL_DBG_EXIT(0);
    return;
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetSeriesDisplayStringProperty
*
*******************************************************************************/
/*!
*  \brief       This function sets season number of the content in GSA extended
*                 result param bag using GSA_PARAM_TYPE_SERIES_DISPLAY_STRING property.
*
*  \param[in]   content_handle - content handle given by CMDC-C
*                     source_mask - types of sources this param is applicable to
*                     param_bag - Extended param-bag handle
*  \param[out]  None
*  \return      void
*
*******************************************************************************/

static void GSA_CMDC_Plugin_SetSeriesDisplayStringProperty ( CMDC_API_Object_Handle content_handle,
                                                                        GSA_SEARCH_SOURCE_MASK source_mask,
                                                                        GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag)
{
    uint32_t num_req_objects = 1U;
    SYSTEMSTRING_Handle string_prop_data = SYSTEMSTRING_NULL_HANDLE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetSeriesDisplayStringProperty");

    (void)CMDC_API_Create_PropertyString(content_handle,
                                         CMDC_API_PROPERTY_CONTENT_S_SERIES_DISPLAY_STRING,
                                         0U,
                                         &num_req_objects,
                                         &string_prop_data);

    if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
    {
        GSA_CMDC_Plugin_SetExtParambagStringProperty(param_bag,
                                                     GSA_PARAM_TYPE_SERIES_DISPLAY_STRING,
                                                     source_mask,
                                                     string_prop_data);

        (void)SYSTEMSTRING_Destroy(string_prop_data);
        string_prop_data = SYSTEMSTRING_NULL_HANDLE;
    }

    GCPL_DBG_EXIT(0);
    return;

}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetSynopsisParamBagProperty
*
*******************************************************************************/
/*!
*  \brief       This function sets synopsis of the content in GSA extended
*                 result param bag using GSA_PARAM_TYPE_RESULT_SYNOPSIS property.
*
*  \param[in]   content_handle - content handle given by CMDC-C
*                     source_mask - types of sources this param is applicable to
*                     param_bag - Extended param-bag handle
*  \param[out]  None
*  \return      void
*
*******************************************************************************/

static void GSA_CMDC_Plugin_SetSynopsisParamBagProperty(CMDC_API_Object_Handle content_handle,
                                                                       GSA_SEARCH_SOURCE_MASK source_mask,
                                                                       GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag)
{
    uint32_t num_req_objects = 1U;
    SYSTEMSTRING_Handle string_prop_data = SYSTEMSTRING_NULL_HANDLE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetSynopsisParamBagProperty");

    (void)CMDC_API_Create_PropertyString(content_handle,
                                         CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,
                                         0U,
                                         &num_req_objects,
                                         &string_prop_data);

    if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
    {
        GSA_CMDC_Plugin_SetExtParambagStringProperty(param_bag,
                                                     GSA_PARAM_TYPE_RESULT_SYNOPSIS,
                                                     source_mask,
                                                     string_prop_data);

        (void)SYSTEMSTRING_Destroy(string_prop_data);
        string_prop_data = SYSTEMSTRING_NULL_HANDLE;
    }

    GCPL_DBG_EXIT(0);
    return;
}

#endif

#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_RetrieveMediaLogoUrl
*
*******************************************************************************/
/*!
*  \brief       This function retrieves the logo url for the specified media type and all the retrieved logo urls
*                 and the specified media type are saved in the media url list.
*
*  \param[in]   content_handle - Content handle of CMDC content.
*  \param[in]   preferred_media_type - CMDC media type.
*  \param[in/out]  url_string_handle - The best match of logo url for the specified media type.
*  \return         GSA_CMDC_PLUGIN_INT_STATUS      GSA_CMDC_PLUGIN_STATUS_OK.
*                                                                             GSA_CMDC_PLUGIN_STATUS_NOT_OK.
*
*******************************************************************************/

static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_RetrieveMediaLogoUrl(CMDC_API_Object_Handle content_handle,
                                                                    uint32_t preferred_media_type,
                                                                    SYSTEMSTRING_Handle *url_string_handle )
{
    GSA_CMDC_PLUGIN_INT_STATUS       plugin_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    CMDC_API_Object_Handle           *media_object_handle = NULL;
    uint32_t                         num_req_objects = 0U;
    CMDC_API_Util_Criteria_Info_t    criteriaInfo;
    uint32_t                         numOfMatchingObjects = GSA_CMDC_PLUGIN_MAX_NUM_MATCHING_OBJECTS;
    uint32_t                         indx = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RetrieveMediaLogoUrl");

    if ( NULL != url_string_handle )
    {
        media_object_handle = GSA_CMDC_Plugin_Malloc(numOfMatchingObjects * sizeof(CMDC_API_Object_Handle));

        if( NULL != media_object_handle )
        {
            memset(&criteriaInfo, 0, sizeof(CMDC_API_Util_Criteria_Info_t));

            criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;

            criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 0U;
            criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 0U;
            criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = preferred_media_type;

            /* Retrieve media object of required resoultion */
            if(CMDC_API_STATUS_OK != CMDC_API_Util_SelectObjectsByCriteria(content_handle,
                                                                           &criteriaInfo,
                                                                           &numOfMatchingObjects,
                                                                           media_object_handle))
            {
                GCPL_DBG_INFO(("No matching objects found"));
            }
            else
            {
                memset(url_string_handle,0,sizeof(SYSTEMSTRING_Handle));

                for(indx = 0U; indx < GSA_CMDC_PLUGIN_MAX_NUM_MATCHING_OBJECTS; indx++)
                {
                    num_req_objects = 1U;

                    /* Get the URL where provider logo /channel logo can be downloaded from the media object handle */
                    if(CMDC_API_STATUS_OK == CMDC_API_Create_PropertyString(media_object_handle[indx],
                                                                            CMDC_API_PROPERTY_MEDIA_S_URI,
                                                                            0U,
                                                                            &num_req_objects,
                                                                            url_string_handle))
                    {
                        /*The first url retrieved is the best match available from CMDC and so dont need to query further urls as
                        EPG only wants one logo to be shown not multiple.*/
                        plugin_status = GSA_CMDC_PLUGIN_STATUS_OK;
                        break;
                    }
                    else
                    {
                        GCPL_DBG_ERROR(("Failed to get provider logo URL from CMDC for index = %d",indx));
                    }
                }
            }
            GSA_CMDC_Plugin_Free(media_object_handle);
        }
    }

    GCPL_DBG_EXIT(plugin_status);
    return(plugin_status);
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_PLUGIN_GetGSAMediaUrlType
*
*******************************************************************************/
/*!
*  \brief       This function returns the specific GSA media url type for the mentioned
*                 CMDC  media type passed.
*
*  \param[in]   preferred_media_type - CMDC media type.
*  \param[out]  GSA_ASSET_MEDIA_URL_TYPE
*  \return         GSA_ASSET_MEDIA_URL_TYPE_PROVIDER_LOGO
*                     GSA_ASSET_MEDIA_URL_TYPE_CHANNEL_LOGO
*                     GSA_ASSET_MEDIA_URL_TYPE_UNDEF
*
*******************************************************************************/

static GSA_ASSET_MEDIA_URL_TYPE GSA_CMDC_PLUGIN_GetGSAMediaUrlType(uint32_t preferred_media_type)
{
    GSA_ASSET_MEDIA_URL_TYPE media_url_type = GSA_ASSET_MEDIA_URL_TYPE_UNDEF;

    GCPL_DBG_ENTER("GSA_CMDC_PLUGIN_GetGSAMediaUrlType");

    switch(preferred_media_type)
    {
        case CMDC_API_PB_MEDIA_TYPE_PROVIDER_LOGO :
        {
            media_url_type = GSA_ASSET_MEDIA_URL_TYPE_PROVIDER_LOGO;
        }
        break;

        case CMDC_API_PB_MEDIA_TYPE_LOGO :
        {
            media_url_type = GSA_ASSET_MEDIA_URL_TYPE_CHANNEL_LOGO;
        }
        break;

        default :
            break;
    }

    GCPL_DBG_EXIT(media_url_type);
    return(media_url_type);
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetMediaUrlInfoList
*
*******************************************************************************/
/*!
*  \brief       This function gets the list of URLs used to download the provider logo and channel logo.
*
*  \param[in]   param_bag - Extended param-bag handle.
*  \param[in]   content_handle - Content handle of CMDC content.
*  \param[in]   source_mask - types of sources this param is applicable to.
*  \param[out]  None
*  \return      void.
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetMediaUrlInfoList(GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
                                                CMDC_API_Object_Handle content_handle,
                                                GSA_SEARCH_SOURCE_MASK source_mask)
{
    uint32_t                        num_logo_url = 0U;
    uint32_t                        media_indx = 0U;
    GSA_PARAMETER_BAG_PARAMETER     ext_param;
    GSA_ASSET_MEDIA_URL_INFO_LIST   *url_info = NULL;
    GSA_API_STATUS                  ret_status;
    GSA_CMDC_PLUGIN_MEDIA_URL_LIST  *url_list = NULL;
    SYSTEMSTRING_Handle             temp_string_handle = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetMediaUrlInfoList");

    url_list = GSA_CMDC_Plugin_Malloc(GSA_CMDC_PLUGIN_MAX_NUM_MEDIA_LOGO_URLS *sizeof(GSA_CMDC_PLUGIN_MEDIA_URL_LIST));

    if ( NULL != url_list )
    {
        memset(url_list,0,GSA_CMDC_PLUGIN_MAX_NUM_MEDIA_LOGO_URLS*sizeof(GSA_CMDC_PLUGIN_MEDIA_URL_LIST));

        if(GSA_CMDC_PLUGIN_STATUS_OK == GSA_CMDC_Plugin_RetrieveMediaLogoUrl(content_handle,CMDC_API_PB_MEDIA_TYPE_PROVIDER_LOGO,&temp_string_handle))
        {
            url_list[num_logo_url].url_media_type= CMDC_API_PB_MEDIA_TYPE_PROVIDER_LOGO;
            url_list[num_logo_url].url_string_handle = temp_string_handle;
            num_logo_url++;
        }

        if(GSA_CMDC_PLUGIN_STATUS_OK == GSA_CMDC_Plugin_RetrieveMediaLogoUrl(content_handle,CMDC_API_PB_MEDIA_TYPE_LOGO,&temp_string_handle))
        {
            url_list[num_logo_url].url_media_type= CMDC_API_PB_MEDIA_TYPE_LOGO;
            url_list[num_logo_url].url_string_handle = temp_string_handle;
            num_logo_url++;
        }

        if(num_logo_url != 0U)
        {
            memset((void *)&ext_param, 0, sizeof(GSA_PARAMETER_BAG_PARAMETER));

            ext_param.type = GSA_PARAM_TYPE_ASSET_MEDIA_URL_INFO_LIST;
            ext_param.sources = source_mask;
            ext_param.validity = GSA_PARAMETER_VALID;
            ext_param.operator = GSA_PARAMETER_OPERATOR_NONE;

            url_info = GSA_CMDC_Plugin_Malloc(sizeof(GSA_ASSET_MEDIA_URL_INFO_LIST));

            if(url_info != NULL)
            {
                ext_param.data.aggr_data.pData = (void *)url_info;
                ext_param.data.aggr_data.data_len = sizeof(GSA_ASSET_MEDIA_URL_INFO_LIST);

                url_info->num_urls = num_logo_url;
                url_info->asset_media_info = GSA_CMDC_Plugin_Malloc(num_logo_url * sizeof(GSA_ASSET_MEDIA_URL_INFO));

                if(url_info->asset_media_info != NULL)
                {
                    for(media_indx = 0U; media_indx < num_logo_url; media_indx++)
                    {
                        url_info->asset_media_info[media_indx].url_type = GSA_CMDC_PLUGIN_GetGSAMediaUrlType(url_list[media_indx].url_media_type);
                        url_info->asset_media_info[media_indx].url.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                        url_info->asset_media_info[media_indx].url.string.system_string = url_list[media_indx].url_string_handle;
                    }

                    ret_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag,
                                                                   &ext_param,
                                                                   1U);

                    GCPL_DBG_INFO(("num_logo_url = %u, sources = 0x%X, ret_status = 0x%X", num_logo_url,
                                                                                   source_mask, ret_status));

                    GSA_CMDC_Plugin_Free(url_info->asset_media_info);
                }
                GSA_CMDC_Plugin_Free(url_info);
            }
        }

        for(media_indx = 0U; media_indx < GSA_CMDC_PLUGIN_MAX_NUM_MEDIA_LOGO_URLS; media_indx++)
        {
            if(NULL != url_list[media_indx].url_string_handle)
            {
                /* Destroy the systemstring handles */
                (void) SYSTEMSTRING_Destroy(url_list[media_indx].url_string_handle);
            }
        }
        GSA_CMDC_Plugin_Free(url_list);
    }

    GCPL_UNUSED_VARIABLE(ret_status);
    GCPL_DBG_EXIT(0);
    return;
}
#endif

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetExtParambagPlainStringProperty
*
*******************************************************************************/
/*!
*  \brief       This function sets/updates string property values in
*               extended param_bag.
*
*  \param[in]   param_bag - Extended param-bag handle
*               param_type - integer param whose value to be set in parambag
*               source_mask - types of sources this param is applicable to
*               str_value - value of the string property
*               str_len - length of the string
*  \param[out]  None
*  \return      void
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetExtParambagPlainStringProperty(GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
                                                              GSA_PARAM_TYPE param_type,
                                                              GSA_SEARCH_SOURCE_MASK source_mask,
                                                              uint8_t *str_value,
                                                              uint32_t str_len)
{
    GSA_PARAMETER_BAG_PARAMETER ext_param;
    GSA_API_STATUS ret_status;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetExtParambagPlainStringProperty");

    memset((void *)&ext_param, 0x0, sizeof(GSA_PARAMETER_BAG_PARAMETER));
    ext_param.type = param_type;
    ext_param.sources = source_mask;
    ext_param.validity = GSA_PARAMETER_VALID;
    ext_param.operator = GSA_PARAMETER_OPERATOR_NONE;
    ext_param.data.string_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;
    ext_param.data.string_data.string.plain_string.pString = str_value;
    ext_param.data.string_data.string.plain_string.string_len = str_len;

    ret_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag,
                                                           &ext_param,
                                                           1U);

    GCPL_DBG_INFO(("param = %d, string handle = 0x%X, sources = 0x%X, ret_status = 0x%X", param_type, str_value,
                                                                                          source_mask, ret_status));

    GCPL_UNUSED_VARIABLE(ret_status);
    GCPL_DBG_EXIT(0);
    return;
}


#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetParentGroupId
*
*******************************************************************************/
/*!
*  \brief       This function sets parent-group-id of the content in GSA's
*               extended result param_bag property GSA_PARAM_TYPE_PARENT_GROUP_ID.
*
*  \param[in]   content_handle - content handle given by CMDC-C
*               source_mask - types of sources this param is applicable to
*               param_bag - parambag into which this should be set
*  \param[out]  None
*  \return      void
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetParentGroupId(CMDC_API_Object_Handle content_handle,
                                             GSA_SEARCH_SOURCE_MASK source_mask,
                                             GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag)
{
    GSA_CMDC_PLUGIN_INT_STATUS ret_status = GSA_CMDC_PLUGIN_STATUS_FAILED;
    uint8_t *group_id_cu_str = NULL;
    uint32_t group_id_cu_str_len = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetParentGroupId");

    ret_status = GSA_CMDC_Plugin_CreateParentGroupContentIdentifier(content_handle,
                                                                    &group_id_cu_str,
                                                                    &group_id_cu_str_len);

    if(GSA_CMDC_PLUGIN_STATUS_OK == ret_status)
    {
        GSA_CMDC_Plugin_SetExtParambagPlainStringProperty(param_bag,
                                                          GSA_PARAM_TYPE_PARENT_GROUP_ID,
                                                          source_mask,
                                                          group_id_cu_str,
                                                          group_id_cu_str_len);

        GSA_CMDC_Plugin_Free(group_id_cu_str);
        group_id_cu_str = NULL;
    }

    GCPL_DBG_EXIT(0);
    return;
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetClassificationKeyList
*
*******************************************************************************/
/*!
*  \brief       This function sets/updates Aggregate property values in
*               extended param_bag.
*
*  \param[in]   content_handle - content handle given by CMDC-C
*               param_type - integer param whose value to be set in parambag
*               source_mask - types of sources this param is applicable to
*  \param[out]  None
*  \return      void
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetClassificationKeyList(CMDC_API_Object_Handle content_handle,
                                                     GSA_SEARCH_SOURCE_MASK source_mask,
                                                     GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag)
{
    SYSTEMSTRING_Handle                 *stringHandle   = NULL;
    SYSTEM_STATUS                       cmdc_req_status = CMDC_API_STATUS_FAILED;
    GSA_CLASSIFICATION_KEY_LIST         key             = {0};
    GSA_PARAMETER_BAG_PARAMETER         ext_param;
    GSA_API_STATUS                      ret_status      = GSA_CMDC_PLUGIN_STATUS_FAILED;
    uint32_t                            dataset_idx     = 0;
    uint32_t                            num_of_entry_per_set = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetClassificationKeyList");

    do
    {
        cmdc_req_status = CMDC_API_Get_PropertyCount(content_handle,
                                                     CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY,
                                                     &num_of_entry_per_set);

        if((CMDC_API_STATUS_OK != cmdc_req_status) || (0 >= num_of_entry_per_set))
        {
            GCPL_DBG_ERROR((" No data CMDC status  0x%x num_of_entry_per_set %d ", cmdc_req_status, num_of_entry_per_set));
            break;
        }

        /*Allocating memory for string handles based on count*/
        if(NULL == (stringHandle = (SYSTEMSTRING_Handle*)
                                        GSA_CMDC_Plugin_Malloc(num_of_entry_per_set * sizeof(SYSTEMSTRING_Handle))))
        {
            GCPL_DBG_ERROR(("Failed to allocate memmory size :%lu", num_of_entry_per_set * sizeof(SYSTEMSTRING_Handle)));
            break;
        }

        memset(stringHandle, 0x0U, (num_of_entry_per_set * sizeof(SYSTEMSTRING_Handle)));

        if(CMDC_API_Create_PropertyString(content_handle,
                                          CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY,
                                          0U,
                                          &num_of_entry_per_set,
                                          stringHandle) != CMDC_API_STATUS_OK)
        {
            GCPL_DBG_ERROR(("Unable to retrieve handles from CMDC\n"));
            break;
        }

        memset((void *)&ext_param, 0x0, sizeof(GSA_PARAMETER_BAG_PARAMETER));
        ext_param.type      = GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST;
        ext_param.sources   = source_mask;
        ext_param.validity  = GSA_PARAMETER_VALID;
        ext_param.operator  = GSA_PARAMETER_OPERATOR_NONE;
        ext_param.data.aggr_data.pData      = (void *)&key;
        ext_param.data.aggr_data.data_len   = sizeof(GSA_CLASSIFICATION_KEY_LIST);
        key.num_of_classification_keys      = num_of_entry_per_set;

        if(NULL == (key.classification_key_list = (GSA_STRING_DATA *)
                                        GSA_CMDC_Plugin_Malloc(key.num_of_classification_keys * sizeof(GSA_STRING_DATA))))
        {
            GCPL_DBG_ERROR(("Failed to allocate memmory size :%lu",
                                        key.num_of_classification_keys * sizeof(GSA_STRING_DATA) ));
            break;
        }

        memset(key.classification_key_list, 0x0U, key.num_of_classification_keys * sizeof(GSA_STRING_DATA));

        for(dataset_idx = 0U; dataset_idx < key.num_of_classification_keys; dataset_idx++)
        {
            key.classification_key_list[dataset_idx].string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            key.classification_key_list[dataset_idx].string.system_string = stringHandle[dataset_idx];
        }

        ret_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag,
                                                               &ext_param,
                                                               1U);
    }while(FALSE);


    if(NULL != stringHandle)
    {
        /* Destroying the systemstrings and Freeing the allocated string handle memory */
        for (dataset_idx = 0U; dataset_idx < num_of_entry_per_set; dataset_idx++)
        {
            (void)SYSTEMSTRING_Destroy(stringHandle[dataset_idx]);
        }

        GSA_CMDC_Plugin_Free(stringHandle);

        if (NULL != key.classification_key_list)
        {
            GSA_CMDC_Plugin_Free(key.classification_key_list);
        }
    }

    GCPL_UNUSED_VARIABLE(ret_status);
    GCPL_DBG_EXIT(GSA_CMDC_PLUGIN_STATUS_OK);
    return;
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetMediaUrlInfoList
*
*******************************************************************************/
/*!
*  \brief       This function gets the list of URLs used to download the clickable epg banner logo.
*
*  \param[in]   param_bag - Extended param-bag handle.
*  \param[in]   content_handle - Content handle of CMDC content.
*  \param[in]   source_mask - types of sources this param is applicable to.
*  \param[out]  None
*  \return      void.
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetMediaUrlInfoList(GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag,
                                                CMDC_API_Object_Handle content_handle,
                                                GSA_SEARCH_SOURCE_MASK source_mask)
{
    GSA_PARAMETER_BAG_PARAMETER     ext_param;
    GSA_API_STATUS                  ret_status;
    SYSTEMSTRING_Handle             temp_string_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_ASSET_MEDIA_URL_INFO_LIST   url_info        = {0};
    CMDC_API_Object_Handle          *object_handle  = NULL;
    SYSTEM_STATUS                   cmdc_status     = CMDC_API_STATUS_FAILED;
    uint32_t                        num_objects     = 0U;
    uint32_t                        object_indx     = 0U;
    uint32_t                        num_req_objects = 0U;
    uint32_t                        url_indx        = 0U;
    uint32_t                        url_type        = CMDC_API_PB_MEDIA_TYPE_UNDEF;
    uint32_t                        required_url_type [] = {CMDC_API_PB_MEDIA_TYPE_BILL_BOARD};

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetMediaUrlInfoList");

    do
    {
        cmdc_status = CMDC_API_Get_PropertyCount(content_handle,
                                                 CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
                                                 &num_objects);

        if((CMDC_API_STATUS_OK != cmdc_status) || (0U == num_objects))
        {
            GCPL_DBG_ERROR(("CMDC get property count() failed/num_object zero cmdc_status 0x%x", cmdc_status));
            break;
        }

        if(NULL == (object_handle =
                        GSA_CMDC_Plugin_Malloc(num_objects * sizeof(CMDC_API_Object_Handle))))
        {
            GCPL_DBG_ERROR(("Unable to get object_handle memory"));
            break;
        }

        memset(object_handle, 0x0, num_objects * sizeof(CMDC_API_Object_Handle));

        if(CMDC_API_STATUS_OK != (cmdc_status = CMDC_API_Get_PropertyObject(content_handle,
                                                    CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
                                                    0U,
                                                    &num_objects,
                                                    object_handle)))
        {
            GCPL_DBG_ERROR(("CMDC get property object() failed cmdc_status 0x%x", cmdc_status));
            break;
        }

        memset((void *)&ext_param, 0, sizeof(GSA_PARAMETER_BAG_PARAMETER));

        ext_param.type = GSA_PARAM_TYPE_ASSET_MEDIA_URL_INFO_LIST;
        ext_param.sources = source_mask;
        ext_param.validity = GSA_PARAMETER_VALID;
        ext_param.operator = GSA_PARAMETER_OPERATOR_NONE;
        ext_param.data.aggr_data.pData = (void *)&url_info;
        ext_param.data.aggr_data.data_len = sizeof(GSA_ASSET_MEDIA_URL_INFO_LIST);

        if(NULL == (url_info.asset_media_info =
                        GSA_CMDC_Plugin_Malloc(num_objects * sizeof(GSA_ASSET_MEDIA_URL_INFO))))
        {
            GCPL_DBG_ERROR(("Unable to get GSA_ASSET_MEDIA_URL_INFO memory"));
            break;
        }

        for(object_indx = 0U; object_indx < num_objects; object_indx++)
        {
            url_type = CMDC_API_PB_MEDIA_TYPE_UNDEF;
            temp_string_handle = SYSTEMSTRING_NULL_HANDLE;
            num_req_objects = 1U;
            cmdc_status = CMDC_API_Get_PropertyInt(object_handle[object_indx],
                                                   CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
                                                   0U,
                                                   &num_req_objects,
                                                   &url_type);

            if((CMDC_API_STATUS_OK == cmdc_status) && (CMDC_API_PB_MEDIA_TYPE_UNDEF != url_type))
            {
                for(url_indx = 0U; url_indx < sizeof(required_url_type)/sizeof(uint32_t) ; url_indx++)
                {
                    if(required_url_type[url_indx] == url_type)
                    {
                        /* CMDC media url type should match with required url type */
                        num_req_objects = 1U;
                        cmdc_status = CMDC_API_Create_PropertyString(object_handle[object_indx],
                                                                     CMDC_API_PROPERTY_MEDIA_S_URI,
                                                                     0U,
                                                                     &num_req_objects,
                                                                     &temp_string_handle);

                        if((CMDC_API_STATUS_OK == cmdc_status) && (SYSTEMSTRING_NULL_HANDLE != temp_string_handle))
                        {
                            url_info.asset_media_info[url_info.num_urls].url_type = url_type;/*Evo:CMDC_API_PB_MEDIA_TYPE_LAST directly used*/
                            url_info.asset_media_info[url_info.num_urls].url.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                            url_info.asset_media_info[url_info.num_urls].url.string.system_string = temp_string_handle;
                            url_info.num_urls += 1;
                        }
                        break;
                    }
                }
            }
        }

        if (url_info.num_urls == 0)
        {
            GCPL_DBG_INFO(("No valid data"));
            break;
        }

        ret_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag,
                                                               &ext_param,
                                                               1U);

        GCPL_DBG_INFO(("sources = 0x%X, ret_status = 0x%X", source_mask, ret_status));

    }while(FALSE);

    if(url_info.num_urls > 0)
    {
        /* Destroying the systemstrings and Freeing the allocated string handle memory */
        for (url_indx = 0U; url_indx < url_info.num_urls; url_indx++)
        {
            (void)SYSTEMSTRING_Destroy(url_info.asset_media_info[url_indx].url.string.system_string);
        }
    }

    if(NULL != url_info.asset_media_info)
    {
        GSA_CMDC_Plugin_Free(url_info.asset_media_info);
    }

    if(NULL != object_handle)
    {
        GSA_CMDC_Plugin_Free(object_handle);
    }

    GCPL_UNUSED_VARIABLE(ret_status);
    GCPL_DBG_EXIT(GSA_CMDC_PLUGIN_STATUS_OK);
    GCPL_DBG_EXIT(0U);
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetSynopsisParamBagProperty
*
*******************************************************************************/
/*!
*  \brief       This function sets synopsis of the content in GSA extended
*                 result param bag using GSA_PARAM_TYPE_RESULT_SYNOPSIS property.
*
*  \param[in]   content_handle - content handle given by CMDC-C
*                     source_mask - types of sources this param is applicable to
*                     param_bag - Extended param-bag handle
*  \param[out]  None
*  \return      void
*
*******************************************************************************/

static void GSA_CMDC_Plugin_SetSynopsisParamBagProperty(CMDC_API_Object_Handle content_handle,
                                                                       GSA_SEARCH_SOURCE_MASK source_mask,
                                                                       GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag)
{
    uint32_t num_req_objects = 1U;
    SYSTEMSTRING_Handle string_prop_data = SYSTEMSTRING_NULL_HANDLE;
    GSA_CMDC_PLUGIN_CFG_INFO config_info = { 0 };

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetSynopsisParamBagProperty");

    GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_RESULT_SYNOPSIS_TYPE,
                                          &config_info);

    if (config_info.synopsis_type & GCPL_RESULT_SYNOPSIS_TYPE_LONG_SYNOPSIS)
    {
        (void)CMDC_API_Create_PropertyString(content_handle,
                                             CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS,
                                             0U,
                                             &num_req_objects,
                                             &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            GSA_CMDC_Plugin_SetExtParambagStringProperty(param_bag,
                                                         GSA_PARAM_TYPE_RESULT_LONG_SYNOPSIS,
                                                         source_mask,
                                                         string_prop_data);

            (void)SYSTEMSTRING_Destroy(string_prop_data);
            string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        }
    }

    GCPL_DBG_EXIT(0);
    return;
}

/******************************************************************************
 *  Function Name : GSA_CMDC_Plugin_GetExtendedDesc
 *****************************************************************************/
/*!
 *  \brief           Retrieving the extended description based on the content handle
 *                   for the the number of object  specified
 *                   CMDC expects the number of object_handle is equals to ONE.
 *                  KEY_VALUE always comes as a pair.
 *
 *  \param[in]   content_handle - content handle given by CMDC-C
 *                     source_mask - types of sources this param is applicable to
 *                     param_bag - Extended param-bag handle
 *  \param[out]  None
 *  \return      void
 *
 *******************************************************************************/

static void GSA_CMDC_Plugin_GetExtendedDesc(CMDC_API_Object_Handle content_handle,
                                            GSA_SEARCH_SOURCE_MASK source_mask,
                                            GSA_RESULT_EXT_FIELD_PARAMETER_BAG param_bag)
{
    GSA_PARAMETER_BAG_PARAMETER     ext_param;
    GSA_API_STATUS                  ret_status;
    SYSTEMSTRING_Handle             *string_handle_ptr = SYSTEMSTRING_NULL_HANDLE;
    GSA_EXTENDED_DESCRIPTION_LIST   ext_desc_list   = {0};
    CMDC_API_Object_Handle          *object_handle  = NULL;
    SYSTEM_STATUS                   cmdc_status     = CMDC_API_STATUS_FAILED;
    uint32_t                        num_objects     = 0U;
    uint32_t                        object_indx     = 0U, data_index = 0U;
    uint32_t                        num_req_objects = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetExtendedDesc");

    do
    {
        cmdc_status = CMDC_API_Get_PropertyCount(content_handle,
                                                 CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION,
                                                 &num_objects);

        if((CMDC_API_STATUS_OK != cmdc_status) || (0U == num_objects))
        {
            GCPL_DBG_ERROR(("CMDC get property count() failed/num_object zero cmdc_status 0x%x", cmdc_status));
            break;
        }

        if(NULL == (object_handle = GSA_CMDC_Plugin_Malloc(num_objects * sizeof(CMDC_API_Object_Handle))))
        {
            GCPL_DBG_ERROR(("Unable to get object_handle memory"));
            break;
        }

        memset(object_handle, 0x0, num_objects * sizeof(CMDC_API_Object_Handle));

        if(CMDC_API_STATUS_OK != (cmdc_status = CMDC_API_Get_PropertyObject(content_handle,
                                                               CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION,
                                                               0U,
                                                               &num_objects,
                                                               object_handle)))
        {
            GCPL_DBG_ERROR(("CMDC get property object() failed cmdc_status 0x%x", cmdc_status));
            break;
        }

        memset((void *)&ext_param, 0, sizeof(GSA_PARAMETER_BAG_PARAMETER));

        ext_param.type = GSA_PARAM_TYPE_EXTENDED_DESCRIPTION;
        ext_param.sources = source_mask;
        ext_param.validity = GSA_PARAMETER_VALID;
        ext_param.operator = GSA_PARAMETER_OPERATOR_NONE;
        ext_param.data.aggr_data.pData = (void *)&ext_desc_list;
        ext_param.data.aggr_data.data_len = sizeof(GSA_EXTENDED_DESCRIPTION_LIST);

        for(object_indx = 0U; object_indx < num_objects; object_indx++)
        {
            /* To retrive the Actual count of KEY-VALUE Pair */
            cmdc_status = CMDC_API_Get_PropertyCount(object_handle[object_indx],
                                                     CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY,
                                                     &num_req_objects);
            if((CMDC_API_STATUS_OK == cmdc_status) && (0U != num_req_objects))
            {
                /*Allocating memory for extended description key value pairs*/
                if(NULL == (ext_desc_list.ext_desc =
                             GSA_CMDC_Plugin_Malloc(num_req_objects * sizeof(GSA_EXTENDED_DESCRIPTION))))
                {
                    GCPL_DBG_ERROR(("Unable to get GSA_EXTENDED_DESCRIPTION memory"));
                    break;
                }

                /*Allocating memory for string handles based on count*/
                if(NULL == (string_handle_ptr = (SYSTEMSTRING_Handle*)
                             GSA_CMDC_Plugin_Malloc(num_req_objects * sizeof(SYSTEMSTRING_Handle))))
                {
                    GCPL_DBG_ERROR(("Failed to allocate memmory size :%lu",
                                                      num_req_objects * sizeof(SYSTEMSTRING_Handle)));
                    break;
                }

                /* memset the System String Pointer for use */
                memset((void *)string_handle_ptr, 0, (num_req_objects * sizeof(SYSTEMSTRING_Handle)));

                cmdc_status = CMDC_API_Create_PropertyString(object_handle[object_indx],
                                                       CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY,
                                                       0,
                                                       &num_req_objects,
                                                       string_handle_ptr);

                if (SYSTEMSTRING_NULL_HANDLE != string_handle_ptr)
                {
                    /* Fill the System String values in the p_data pointer of Application */
                    for(data_index = 0; data_index < num_req_objects; data_index++)
                    {
                        ext_desc_list.ext_desc[data_index].desc_key.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                        ext_desc_list.ext_desc[data_index].desc_key.string.system_string = string_handle_ptr[data_index];
                    }

                    /* memset the System String Pointer for reuse */
                    memset((void *)string_handle_ptr, 0, (num_req_objects * sizeof(SYSTEMSTRING_Handle)));

                    cmdc_status |= CMDC_API_Create_PropertyString(object_handle[object_indx],
                                                         CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_VALUE,
                                                         0,
                                                         &num_req_objects,
                                                         string_handle_ptr);

                    if (SYSTEMSTRING_NULL_HANDLE != string_handle_ptr)
                    {
                        /* Fill the System String values in the p_data pointer of Application */
                        for(data_index = 0; data_index < num_req_objects; data_index++)
                        {
                            ext_desc_list.ext_desc[data_index].desc_handle.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                            ext_desc_list.ext_desc[data_index].desc_handle.string.system_string = string_handle_ptr[data_index];
                            ext_desc_list.num_of_desc++;
                        }
                    }
                }
            }
        }

        if (0 == ext_desc_list.num_of_desc)
        {
            GCPL_DBG_INFO(("No valid data"));
            break;
        }

        ret_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag,
                                                               &ext_param,
                                                               1U);

        GCPL_DBG_INFO(("sources = 0x%X, ret_status = 0x%X", source_mask, ret_status));

    }while(FALSE);

    if (ext_desc_list.num_of_desc > 0)
    {
        /* Destroying the systemstrings and Freeing the allocated string handle memory */
        for (object_indx = 0U; object_indx < ext_desc_list.num_of_desc; object_indx++)
        {
            (void)SYSTEMSTRING_Destroy(ext_desc_list.ext_desc[object_indx].desc_key.string.system_string);
            (void)SYSTEMSTRING_Destroy(ext_desc_list.ext_desc[object_indx].desc_handle.string.system_string);
        }
    }

    if(NULL != string_handle_ptr)
    {
        GSA_CMDC_Plugin_Free(string_handle_ptr);
    }

    if(NULL != ext_desc_list.ext_desc)
    {
        GSA_CMDC_Plugin_Free(ext_desc_list.ext_desc);
    }

    if(NULL != object_handle)
    {
        GSA_CMDC_Plugin_Free(object_handle);
    }

    GCPL_UNUSED_VARIABLE(ret_status);
    GCPL_DBG_EXIT(GSA_CMDC_PLUGIN_STATUS_OK);
    GCPL_DBG_EXIT(0U);
}

#endif /*EVOLUTION_GSA_CMDC_PLUGIN_CONFIG*/


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_FormGSASISearchResult
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_FormGSASISearchResult(CMDC_API_Object_Handle content_handle,
                                                               GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                               GSA_RESULT_ELEM *search_result)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEMSTRING_Handle string_prop_data = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Boolean_Type_t bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    SYSTEMTIME_TIMEDATE time_prop_data = SYSTEMTIME_TIMEDATE_INVALID;
    SYSTEMLOCATOR_Handle loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    CMDC_API_Object_Handle *object_handle = NULL;
    GSA_CONTENT_ENTITLEMENT_STATUS content_entitlement_status;
    uint32_t int_prop_data = 0U;
    uint32_t object_indx = 0U;
    uint32_t num_objects = 0U;
    uint32_t num_req_objects = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_FormGSASISearchResult");

    search_result->is_collapsed = false;

    if(0 != content_handle)
    {
        cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;

        num_req_objects = 1;
        int_prop_data = CMDC_API_PB_CONTENT_TYPE_UNDEF;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_TYPE,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        if(CMDC_API_PB_CONTENT_TYPE_COLLAPSED_INSTANCE == int_prop_data)
        {
            num_req_objects = 1;
            search_result->is_collapsed = true;
            CMDC_API_Create_PropertyString(content_handle,
                                           CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR,
                                           0,
                                           &num_req_objects,
                                           &string_prop_data);
            if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
            {
                search_result->collapsed_info.collapse_id = string_prop_data;
                string_prop_data = SYSTEMSTRING_NULL_HANDLE;
            }
        }

        int_prop_data = 0U;
        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.si_info.series_id));

        if(0U != search_result->elem.si_info.series_id)
        {
            search_result->elem.si_info.event_flag |= GSA_RESULT_ATTRIB_SERIES;
        }

        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.si_info.season_num));

        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.si_info.episode_num));

        /* Event Flags */
        num_req_objects = 1;
        CMDC_API_Get_PropertyBool(content_handle,
                                  CMDC_API_PROPERTY_CONTENT_B_ADULT,
                                  0,
                                  &num_req_objects,
                                  &bool_prop_data);

        if(bool_prop_data == CMDC_API_BOOLEAN_TRUE)
        {
            search_result->elem.si_info.event_flag |= GSA_RESULT_ATTRIB_IS_ADULT;
        }

        /* flag high definition */
        int_prop_data = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        switch(int_prop_data)
        {
            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD:
                search_result->elem.si_info.event_flag |= GSA_RESULT_ATTRIB_SD;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD:
                search_result->elem.si_info.event_flag |= GSA_RESULT_ATTRIB_HD;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D:
                search_result->elem.si_info.event_flag |= GSA_RESULT_ATTRIB_3D;
                break;

            default:
                break;
        }

        /* Star rating */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.si_info.star_rating = (uint16_t)int_prop_data;

        /* Parental rating */
        CMDC_API_Get_PropertyCount(content_handle,
                                   CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                   &num_objects);

        /* TO DO need to check status before checking num objects */
        if(num_objects > 0U)
        {
            object_handle = GSA_CMDC_Plugin_Malloc(num_objects * sizeof(CMDC_API_Object_Handle));

            if(NULL != object_handle)
            {
                CMDC_API_Get_PropertyObject(content_handle,
                                            CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                            0U,
                                            &num_objects,
                                            object_handle);

                for(object_indx = 0U; object_indx < num_objects; object_indx++)
                {
                    int_prop_data = 0U;
                    num_req_objects = 1U;
                    CMDC_API_Get_PropertyInt(object_handle[object_indx],
                                             CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING,
                                             0U,
                                             &num_req_objects,
                                             &int_prop_data);

                    search_result->elem.si_info.parental_rating = (uint8_t)int_prop_data;
                    /* Currently only one PR value will be filled. Below statement can be removed
                       if multiple PR values are required for GSA */
                    break;
                }
                GSA_CMDC_Plugin_Free(object_handle);
                object_handle = NULL;
            }
            num_objects = 0U;
        }

        /* Production year */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.si_info.year_of_release = int_prop_data;

        /* Duration */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_DURATION,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.si_info.duration = int_prop_data;

        /* Broadcast start time */
        num_req_objects = 1;
        CMDC_API_Create_PropertyTime(content_handle,
                                     CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                     0,
                                     &num_req_objects,
                                     &time_prop_data);

        if(SYSTEMTIME_TIMEDATE_INVALID != time_prop_data)
        {
            search_result->elem.si_info.start_time = time_prop_data;
            time_prop_data = SYSTEMTIME_TIMEDATE_INVALID;
        }

        /* User Nibbles */
        num_req_objects = 1;
        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            GSA_CMDC_Plugin_GetContentBits(string_prop_data, &(search_result->elem.si_info.content));
            SYSTEMSTRING_Destroy(string_prop_data);
            string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        }

        /* Relevancy Score */
        search_result->relevancy_score = GSA_CMDC_Plugin_CalculateRelevancyScore(content_handle,
                                                                                 search_session->search_origin);

        /* Genre/Subgenre */
        num_req_objects = 0U;
        CMDC_API_Get_PropertyCount(content_handle,
                                   CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                   &num_req_objects);

        if(num_req_objects > 0U)
        {
            num_req_objects = 1U;
            CMDC_API_Create_PropertyString(content_handle,
                                           CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                           0,
                                           &num_req_objects,
                                           &string_prop_data);

            if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
            {
                GSA_CMDC_Plugin_GetGenreSubGenre(string_prop_data,
                                                                 &(search_result->elem.si_info.genre),
                                                              &(search_result->elem.si_info.sub_genre));

                SYSTEMSTRING_Destroy(string_prop_data);
                string_prop_data = SYSTEMSTRING_NULL_HANDLE;
            }
        }

        /* Item name */
        num_req_objects = 1;
        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_TITLE,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            search_result->elem.si_info.result_name.string.system_string = string_prop_data;
            search_result->elem.si_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        }

#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
        /* Need confirmation */
        /* Sort name */
        num_req_objects = 1;
        string_prop_data = SYSTEMSTRING_NULL_HANDLE;

        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_SORT_TITLE,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            search_result->elem.si_info.sort_name.string.system_string = string_prop_data;
            search_result->elem.si_info.sort_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        }
#else
        if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_Clone(string_prop_data,
                (SYSTEMSTRING_Handle *)&(search_result->elem.si_info.sort_name.string.system_string)))
        {
            search_result->elem.si_info.sort_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        }

        string_prop_data = SYSTEMSTRING_NULL_HANDLE;
#endif

        num_req_objects = 1;
        CMDC_API_Create_PropertyLocator(content_handle,
                                        CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
                                        0,
                                        &num_req_objects,
                                        &loc_prop_data);

        /* Locator */
        if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
           (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
        {
            search_result->elem.si_info.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            search_result->elem.si_info.locator.locator.locator_handle = loc_prop_data;
        }

        /* Fill-in parambag properties */
        if(GSA_API_STATUS_OK == GSA_PARAMMGR_API_ParameterBagCreateEx(&(search_result->elem.si_info.extended_info),
                                                                      GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD))
        {
            /**
             * Popularity rating value is not returned from server as of now.
             * So Plugin is hard-coding the value to some constant.
             */
            GSA_CMDC_Plugin_SetExtParambagIntProperty(search_result->elem.si_info.extended_info,
                                                      GSA_PARAM_TYPE_POPULARITY_RATING,
                                                      GSA_SEARCH_SOURCE_SI,
                                                      GSA_CMDC_PLUGIN_POPULARITY_RATING);

            /*entitlement status */
            content_entitlement_status = GSA_CMDC_Plugin_GetEntitlementStatus(content_handle);
            GSA_CMDC_Plugin_SetExtParambagIntProperty(search_result->elem.si_info.extended_info,
                                                      GSA_PARAM_TYPE_ENTITLEMENT_STATUS,
                                                      GSA_SEARCH_SOURCE_SI,
                                                      (uint32_t)content_entitlement_status);

            num_req_objects = 1;
            loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;

            CMDC_API_Create_PropertyLocator(content_handle,
                                            CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
                                            0,
                                            &num_req_objects,
                                            &loc_prop_data);

            if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
               (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
            {
                GSA_CMDC_Plugin_SetExtParambagLocatorProperty(search_result->elem.si_info.extended_info,
                                                              GSA_PARAM_TYPE_SI_SERVICE,
                                                              GSA_SEARCH_SOURCE_SI,
                                                              loc_prop_data);

                (void)SYSTEMLOCATOR_Delete(loc_prop_data);
            }

#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
            GSA_CMDC_Plugin_SetParentGroupId(content_handle,
                                             GSA_SEARCH_SOURCE_SI,
                                             search_result->elem.si_info.extended_info);

#else
            /*Synopsis*/
            GSA_CMDC_Plugin_SetSynopsisParamBagProperty(content_handle,
                                                        GSA_SEARCH_SOURCE_SI,
                                                        search_result->elem.si_info.extended_info);

#endif
        }

    /* Thumbnail URL info */
    GSA_CMDC_Plugin_ExtractThumbnailURL(search_session->criteria_bag, content_handle, &(search_result->elem.si_info.thumbnail_url));

    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_FormGSAVODSearchResult
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_FormGSAVODSearchResult(CMDC_API_Object_Handle content_handle,
                                                                GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                                GSA_RESULT_ELEM *search_result)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEMSTRING_Handle string_prop_data = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Boolean_Type_t bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    SYSTEMLOCATOR_Handle loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    uint32_t int_prop_data = 0;
    CMDC_API_Object_Handle *object_handle = NULL;
    uint32_t object_indx = 0;
    uint32_t num_objects = 0;
    uint32_t num_req_objects = 0;
    SYSTEMTIME_TIMEDATE time_prop_data = SYSTEMTIME_TIMEDATE_INVALID;
    GSA_CONTENT_ENTITLEMENT_STATUS content_entitlement_status;


    GCPL_DBG_ENTER("GSA_CMDC_Plugin_FormGSAVODSearchResult");

    if(0 != content_handle)
    {
        cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;

        num_req_objects = 1;
        int_prop_data = CMDC_API_PB_CONTENT_TYPE_UNDEF;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_TYPE,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        if(CMDC_API_PB_CONTENT_TYPE_COLLAPSED_INSTANCE == int_prop_data)
        {
            num_req_objects = 1;
            search_result->is_collapsed = true;
            CMDC_API_Create_PropertyString(content_handle,
                                           CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR,
                                           0,
                                           &num_req_objects,
                                           &string_prop_data);
            if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
            {
                search_result->collapsed_info.collapse_id = string_prop_data;
                string_prop_data = SYSTEMSTRING_NULL_HANDLE;
            }
        }
        else
        {
            search_result->is_collapsed = false;
            search_result->collapsed_info.collapse_id = SYSTEMSTRING_NULL_HANDLE;
        }

        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.vod_info.season_num));

        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.vod_info.episode_num));

        /* Event Flags */
        num_req_objects = 1;
        CMDC_API_Get_PropertyBool(content_handle,
                                  CMDC_API_PROPERTY_CONTENT_B_ADULT,
                                  0,
                                  &num_req_objects,
                                  &bool_prop_data);

        if(bool_prop_data == CMDC_API_BOOLEAN_TRUE)
        {
            search_result->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_IS_ADULT;
        }

        /* Event Flags */
        num_req_objects = 1;
        bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
        CMDC_API_Get_PropertyBool(content_handle,
                                  CMDC_API_PROPERTY_CONTENT_B_CATCH_UP,
                                  0,
                                  &num_req_objects,
                                  &bool_prop_data);

        if(bool_prop_data == CMDC_API_BOOLEAN_TRUE)
        {
            search_result->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_IS_CATCHUP;
        }

        /* flag high definition */
        int_prop_data = 0;
        num_req_objects = 1;
        bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        switch(int_prop_data)
        {
            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD:
                search_result->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_SD;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD:
                search_result->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_HD;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D:
                search_result->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_3D;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_4K:
                search_result->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_UHD_4K;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10:
                search_result->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_UHD_HDR10;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS:
                search_result->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_UHD_HDR10_PLUS;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HLG:
                search_result->elem.vod_info.asset_flags |= GSA_RESULT_ATTRIB_UHD_HLG;
                break;

            default:
                break;
        }

        /* Star rating */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.vod_info.star_rating = (uint16_t)int_prop_data;

        /* Parenatal rating */
        CMDC_API_Get_PropertyCount(content_handle,
                                   CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                   &num_objects);

        /* TO DO need to check status before checking num objects */
        if(num_objects > 0U)
        {
            object_handle = GSA_CMDC_Plugin_Malloc(num_objects * sizeof(CMDC_API_Object_Handle));

            if(NULL != object_handle)
            {
                CMDC_API_Get_PropertyObject(content_handle,
                                            CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                            0U,
                                            &num_objects,
                                            object_handle);

                for(object_indx = 0U; object_indx < num_objects; object_indx++)
                {
                    int_prop_data = 0U;
                    num_req_objects = 1U;
                    CMDC_API_Get_PropertyInt(object_handle[object_indx],
                                             CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING,
                                             0U,
                                             &num_req_objects,
                                             &int_prop_data);

                    search_result->elem.vod_info.parental_rating = (uint8_t)int_prop_data;
                    /* Currently only one PR value will be filled. Below statement can be removed
                       if multiple PR values are required for GSA */
                    break;
                }
                GSA_CMDC_Plugin_Free(object_handle);
                object_handle = NULL;
            }
            num_objects = 0U;
        }

        /* Content DRM Attributes */
        GetContentDrmAtributes(content_handle ,&(search_result->elem.vod_info.asset_flags));

        /* Production year */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.vod_info.year_of_release = int_prop_data;

        /* Duration */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_DURATION,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.vod_info.duration = int_prop_data;

        /* Broadcast start time */
        num_req_objects = 1;
        CMDC_API_Create_PropertyTime(content_handle,
                                     CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                     0,
                                     &num_req_objects,
                                     &time_prop_data);

        if(SYSTEMTIME_TIMEDATE_INVALID != time_prop_data)
        {
            search_result->elem.vod_info.date = time_prop_data;
            search_result->elem.vod_info.start_time = time_prop_data;
            time_prop_data = SYSTEMTIME_TIMEDATE_INVALID;
        }

        /* User Nibbles */
        num_req_objects = 1;
        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            GSA_CMDC_Plugin_GetContentBits(string_prop_data, &(search_result->elem.vod_info.content));
            SYSTEMSTRING_Destroy(string_prop_data);
            string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        }

        /* Relevancy Score */
        search_result->relevancy_score = GSA_CMDC_Plugin_CalculateRelevancyScore(content_handle,
                                                                                 search_session->search_origin);

        /* Genre/Subgenre */
        num_req_objects = 0U;
        CMDC_API_Get_PropertyCount(content_handle,
                                   CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                   &num_req_objects);

        if(num_req_objects > 0U)
        {
            num_req_objects = 1U;
            CMDC_API_Create_PropertyString(content_handle,
                                           CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                           0,
                                           &num_req_objects,
                                           &string_prop_data);

            if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
            {
                GSA_CMDC_Plugin_GetGenreSubGenre(string_prop_data,
                                                                      &(search_result->elem.vod_info.genre),
                                                                      &(search_result->elem.vod_info.sub_genre));
                SYSTEMSTRING_Destroy(string_prop_data);
                string_prop_data = SYSTEMSTRING_NULL_HANDLE;
            }
        }

        /* Item name */
        num_req_objects = 1;
        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_TITLE,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            search_result->elem.vod_info.result_name.string.system_string = string_prop_data;
            search_result->elem.vod_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        }

#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
        /* need confirmation */
        /* Sort name */
        num_req_objects = 1;
        string_prop_data = SYSTEMSTRING_NULL_HANDLE;

        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_SORT_TITLE,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            search_result->elem.vod_info.sort_name.string.system_string = string_prop_data;
            search_result->elem.vod_info.sort_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        }
#else
        if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_Clone(string_prop_data,
                (SYSTEMSTRING_Handle *)&(search_result->elem.vod_info.sort_name.string.system_string)))
        {
            search_result->elem.vod_info.sort_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        }

        string_prop_data = SYSTEMSTRING_NULL_HANDLE;
#endif

        num_req_objects = 1;
        CMDC_API_Create_PropertyLocator(content_handle,
                                        CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
                                        0,
                                        &num_req_objects,
                                        &loc_prop_data);

        /* Locator */
        if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
           (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
        {
            search_result->elem.vod_info.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            search_result->elem.vod_info.locator.locator.locator_handle = loc_prop_data;
        }

        /* Added time */
        GSA_CMDC_Plugin_GetSingleTimeProperty(content_handle,
                                              CMDC_API_PROPERTY_CONTENT_SYSTIME_DATE_TIME_ADDED,
                                              &time_prop_data);

        search_result->elem.vod_info.added_time = time_prop_data;
        time_prop_data = SYSTEMTIME_TIMEDATE_INVALID;

        /* Fill-in parambag properties */
        if(GSA_API_STATUS_OK == GSA_PARAMMGR_API_ParameterBagCreateEx(&(search_result->elem.vod_info.extended_info),
                                                                      GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD))
        {

            /* Broadcaster also has liberty to populate any property  like production year as
               exhibition time property in result. */
            GSA_CMDC_Plugin_GetSingleTimeProperty(content_handle,
                                                  CMDC_API_PROPERTY_CONTENT_SYSTIME_EXHIBITION_DATETIME,
                                                  &time_prop_data);

            GSA_CMDC_Plugin_SetExtParambagIntProperty(search_result->elem.vod_info.extended_info,
                                                      GSA_PARAM_TYPE_EXHIBITION_TIME,
                                                      GSA_SEARCH_SOURCE_VOD,
                                                      (uint32_t)time_prop_data);

            /**
             * Popularity rating value is not returned from server as of now.
             * So Plugin is hard-coding the value to some constant.
             */
            GSA_CMDC_Plugin_SetExtParambagIntProperty(search_result->elem.vod_info.extended_info,
                                                      GSA_PARAM_TYPE_POPULARITY_RATING,
                                                      GSA_SEARCH_SOURCE_VOD,
                                                      GSA_CMDC_PLUGIN_POPULARITY_RATING);

            /*entitlement status */
            content_entitlement_status = GSA_CMDC_Plugin_GetEntitlementStatus(content_handle);
            GSA_CMDC_Plugin_SetExtParambagIntProperty(search_result->elem.vod_info.extended_info,
                                                      GSA_PARAM_TYPE_ENTITLEMENT_STATUS,
                                                      GSA_SEARCH_SOURCE_VOD,
                                                      (uint32_t)content_entitlement_status);

            /* ULive01730881 */
            GSA_CMDC_Plugin_SetEpisodeTitleParamBagProperty(content_handle,
                                                            GSA_SEARCH_SOURCE_VOD,
                                                            search_result->elem.vod_info.extended_info);

            num_req_objects = 1;
            loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;

            CMDC_API_Create_PropertyLocator(content_handle,
                                            CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
                                            0,
                                            &num_req_objects,
                                            &loc_prop_data);

            /* Channel locator */
            /* Locator */
            if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
               (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
            {
                GSA_CMDC_Plugin_SetExtParambagLocatorProperty(search_result->elem.vod_info.extended_info,
                                                              GSA_PARAM_TYPE_SI_SERVICE,
                                                              GSA_SEARCH_SOURCE_VOD,
                                                              loc_prop_data);

                (void)SYSTEMLOCATOR_Delete(loc_prop_data);
            }

#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
            GSA_CMDC_Plugin_SetParentGroupId(content_handle,
                                             GSA_SEARCH_SOURCE_VOD,
                                             search_result->elem.vod_info.extended_info);

            GSA_CMDC_Plugin_SetClassificationKeyList(content_handle,
                                                     GSA_SEARCH_SOURCE_VOD,
                                                     search_result->elem.vod_info.extended_info);
#else
            /*Episode Display*/
            GSA_CMDC_Plugin_SetEpisodeDisplayStringProperty(content_handle,
                                                            GSA_SEARCH_SOURCE_VOD,
                                                            search_result->elem.vod_info.extended_info);

            /*Series Display*/
            GSA_CMDC_Plugin_SetSeriesDisplayStringProperty(content_handle,
                                                            GSA_SEARCH_SOURCE_VOD,
                                                            search_result->elem.vod_info.extended_info);
#endif
            /*Synopsis*/
            GSA_CMDC_Plugin_SetSynopsisParamBagProperty(content_handle,
                                                        GSA_SEARCH_SOURCE_VOD,
                                                        search_result->elem.vod_info.extended_info);

            GSA_CMDC_Plugin_SetMediaUrlInfoList(search_result->elem.vod_info.extended_info,
                                                content_handle,
                                                GSA_SEARCH_SOURCE_VOD);
        }

        /* Thumbnail URL info */
        GSA_CMDC_Plugin_ExtractThumbnailURL(search_session->criteria_bag, content_handle, &(search_result->elem.vod_info.thumbnail_url));

        /* CMDC content locator */
        search_result->elem.vod_info.cmdc_content_locator = search_session->response_info.result_locator;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_FormGSADVRSearchResult(CMDC_API_Object_Handle content_handle,
                                                                GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                                GSA_RESULT_ELEM *search_result)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEMSTRING_Handle string_prop_data = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Boolean_Type_t bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    SYSTEMTIME_TIMEDATE time_prop_data = SYSTEMTIME_TIMEDATE_INVALID;
    SYSTEMLOCATOR_Handle loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    CMDC_API_Object_Handle *object_handle = NULL;
    GSA_CONTENT_ENTITLEMENT_STATUS content_entitlement_status;
    uint32_t int_prop_data = 0U;
    uint32_t object_indx = 0U;
    uint32_t num_objects = 0U;
    uint32_t num_req_objects = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_FormGSADVRSearchResult");

    search_result->is_collapsed = false;

    if(0 != content_handle)
    {
        cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;

        num_req_objects = 1;
        int_prop_data = CMDC_API_PB_CONTENT_TYPE_UNDEF;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_TYPE,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        if(CMDC_API_PB_CONTENT_TYPE_COLLAPSED_INSTANCE == int_prop_data)
        {
            num_req_objects = 1;
            search_result->is_collapsed = true;
            CMDC_API_Create_PropertyString(content_handle,
                                           CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR,
                                           0,
                                           &num_req_objects,
                                           &string_prop_data);
            if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
            {
                search_result->collapsed_info.collapse_id = string_prop_data;
                string_prop_data = SYSTEMSTRING_NULL_HANDLE;
            }
        }

        int_prop_data = 0U;
        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.dvr_info.series_id));

        if(0U != search_result->elem.dvr_info.series_id)
        {
            search_result->elem.dvr_info.dvr_flag |= GSA_RESULT_ATTRIB_SERIES;
        }

        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.dvr_info.season_num));

        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.dvr_info.episode_num));

        /* Event Flags */
        num_req_objects = 1;
        CMDC_API_Get_PropertyBool(content_handle,
                                  CMDC_API_PROPERTY_CONTENT_B_ADULT,
                                  0,
                                  &num_req_objects,
                                  &bool_prop_data);

        if(bool_prop_data == CMDC_API_BOOLEAN_TRUE)
        {
            search_result->elem.dvr_info.dvr_flag |= GSA_RESULT_ATTRIB_IS_ADULT;
        }

        /* flag high definition */
        int_prop_data = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        switch(int_prop_data)
        {
            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD:
                search_result->elem.dvr_info.dvr_flag |= GSA_RESULT_ATTRIB_SD;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD:
                search_result->elem.dvr_info.dvr_flag |= GSA_RESULT_ATTRIB_HD;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D:
                search_result->elem.dvr_info.dvr_flag |= GSA_RESULT_ATTRIB_3D;
                break;

            default:
                break;
        }

        /* Star rating */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.dvr_info.star_rating = (uint16_t)int_prop_data;

        /* Parental rating */
        CMDC_API_Get_PropertyCount(content_handle,
                                   CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                   &num_objects);

        /* TO DO need to check status before checking num objects */
        if(num_objects > 0U)
        {
            object_handle = GSA_CMDC_Plugin_Malloc(num_objects * sizeof(CMDC_API_Object_Handle));

            if(NULL != object_handle)
            {
                CMDC_API_Get_PropertyObject(content_handle,
                                            CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                            0U,
                                            &num_objects,
                                            object_handle);

                for(object_indx = 0U; object_indx < num_objects; object_indx++)
                {
                    int_prop_data = 0U;
                    num_req_objects = 1U;
                    CMDC_API_Get_PropertyInt(object_handle[object_indx],
                                             CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING,
                                             0U,
                                             &num_req_objects,
                                             &int_prop_data);

                    search_result->elem.dvr_info.parental_rating = (uint8_t)int_prop_data;
                    /* Currently only one PR value will be filled. Below statement can be removed
                       if multiple PR values are required for GSA */
                    break;
                }

                GSA_CMDC_Plugin_Free(object_handle);
                object_handle = NULL;
            }
            num_objects = 0U;
        }

        /* Production year */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.dvr_info.year_of_release = int_prop_data;

        /* Duration */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_DURATION,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.dvr_info.duration = int_prop_data;

        /* User Nibbles */
        num_req_objects = 1;
        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            GSA_CMDC_Plugin_GetContentBits(string_prop_data, &(search_result->elem.dvr_info.content));
            SYSTEMSTRING_Destroy(string_prop_data);
            string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        }

        /* Relevancy Score */
        search_result->relevancy_score = GSA_CMDC_Plugin_CalculateRelevancyScore(content_handle,
                                                                                 search_session->search_origin);

        /* Genre/Subgenre */
        num_req_objects = 0U;
        CMDC_API_Get_PropertyCount(content_handle,
                                   CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                   &num_req_objects);

        if(num_req_objects > 0U)
        {
            num_req_objects = 1U;
            CMDC_API_Create_PropertyString(content_handle,
                                           CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                           0,
                                           &num_req_objects,
                                           &string_prop_data);

            if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
            {
                GSA_CMDC_Plugin_GetGenreSubGenre(string_prop_data,
                                                                 &(search_result->elem.dvr_info.genre),
                                                              &(search_result->elem.dvr_info.sub_genre));

                SYSTEMSTRING_Destroy(string_prop_data);
                string_prop_data = SYSTEMSTRING_NULL_HANDLE;
            }
        }

        /* Item name */
        num_req_objects = 1;
        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_TITLE,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            search_result->elem.dvr_info.result_name.string.system_string = string_prop_data;
            search_result->elem.dvr_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        }

        /* Sort name */
        num_req_objects = 1;
        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_SORT_TITLE,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            search_result->elem.dvr_info.sort_name.string.system_string = string_prop_data;
            search_result->elem.dvr_info.sort_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        }

        /* Broadcast start time */
        GSA_CMDC_Plugin_GetSingleTimeProperty(content_handle,
                                              CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                              &time_prop_data);

        if(SYSTEMTIME_TIMEDATE_INVALID != time_prop_data)
        {
            search_result->elem.dvr_info.date = time_prop_data;
            search_result->elem.dvr_info.recorded_time = time_prop_data;
            time_prop_data = SYSTEMTIME_TIMEDATE_INVALID;
        }

        num_req_objects = 1;
        CMDC_API_Create_PropertyLocator(content_handle,
                                        CMDC_API_PROPERTY_CONTENT_SYSLOC_RECORDING_ID,
                                        0,
                                        &num_req_objects,
                                        &loc_prop_data);

        /* Locator */
        if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
           (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
        {
            search_result->elem.dvr_info.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            search_result->elem.dvr_info.locator.locator.locator_handle = loc_prop_data;
        }

        /* Fill-in parambag parameters */
        if(GSA_API_STATUS_OK == GSA_PARAMMGR_API_ParameterBagCreateEx(&(search_result->elem.dvr_info.extended_info),
                                                                      GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD))
        {
            /**
             * Popularity rating value is not returned from server as of now.
             * So Plugin is hard-coding the value to some constant.
             */
            GSA_CMDC_Plugin_SetExtParambagIntProperty(search_result->elem.dvr_info.extended_info,
                                                      GSA_PARAM_TYPE_POPULARITY_RATING,
                                                      GSA_SEARCH_SOURCE_DVR,
                                                      GSA_CMDC_PLUGIN_POPULARITY_RATING);

            /* Note: For DVR content 'exhibitionDateTime' is also returned in
             * 'Date' structure field of GSA_RESULT_ELEM for fusion projects.
             */
            GSA_CMDC_Plugin_GetSingleTimeProperty(content_handle,
                                                  CMDC_API_PROPERTY_CONTENT_SYSTIME_EXHIBITION_DATETIME,
                                                  &time_prop_data);

            GSA_CMDC_Plugin_SetExtParambagIntProperty(search_result->elem.dvr_info.extended_info,
                                                      GSA_PARAM_TYPE_EXHIBITION_TIME,
                                                      GSA_SEARCH_SOURCE_DVR,
                                                      (uint32_t)time_prop_data);

            /*entitlement status */
            content_entitlement_status = GSA_CMDC_Plugin_GetEntitlementStatus(content_handle);
            GSA_CMDC_Plugin_SetExtParambagIntProperty(search_result->elem.dvr_info.extended_info,
                                                      GSA_PARAM_TYPE_ENTITLEMENT_STATUS,
                                                      GSA_SEARCH_SOURCE_DVR,
                                                      (uint32_t)content_entitlement_status);

            num_req_objects = 1;
            loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;

            CMDC_API_Create_PropertyLocator(content_handle,
                                            CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL,
                                            0,
                                            &num_req_objects,
                                            &loc_prop_data);

            if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
               (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
            {
                search_result->elem.dvr_info.channel_locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
                search_result->elem.dvr_info.channel_locator.locator.locator_handle = loc_prop_data;

                GSA_CMDC_Plugin_SetExtParambagLocatorProperty(search_result->elem.dvr_info.extended_info,
                                                              GSA_PARAM_TYPE_SI_SERVICE,
                                                              GSA_SEARCH_SOURCE_DVR,
                                                              loc_prop_data);
            }

#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
            GSA_CMDC_Plugin_SetParentGroupId(content_handle,
                                             GSA_SEARCH_SOURCE_DVR,
                                             search_result->elem.dvr_info.extended_info);
#else
            /*Synopsis*/
            GSA_CMDC_Plugin_SetSynopsisParamBagProperty(content_handle,
                                                        GSA_SEARCH_SOURCE_DVR,
                                                        search_result->elem.dvr_info.extended_info);
#endif
        }

    /* Thumbnail URL info */
    GSA_CMDC_Plugin_ExtractThumbnailURL(search_session->criteria_bag, content_handle, &(search_result->elem.dvr_info.thumbnail_url));

    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}



/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_FormGSAGroupSearchResult
*
******************************************************************************/
/*!
*  \brief           This function will extract CMDC Group content properties
*                   and fill them into GSA group result structure.
*
*  \param[in]       content_handle - content handle of CMDC Group content.
*  \param[out]      search_result - GSA result element structure to be filled.
*
*  \return          GSA_PLUGIN_STATUS
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_FormGSAGroupSearchResult(CMDC_API_Object_Handle content_handle,
                                                                  GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                                  GSA_RESULT_ELEM *search_result)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEMSTRING_Handle string_prop_data = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Boolean_Type_t bool_prop_data = CMDC_API_BOOLEAN_UNDEF;
    SYSTEMLOCATOR_Handle loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    uint32_t int_prop_data = 0;
    CMDC_API_Object_Handle *object_handle = NULL;
    uint32_t object_indx = 0;
    uint32_t num_objects = 0;
    uint32_t num_req_objects = 0;
    SYSTEMTIME_TIMEDATE time_prop_data = SYSTEMTIME_TIMEDATE_INVALID;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_FormGSAGroupSearchResult");

    search_result->is_collapsed = false;

    if(CMDC_API_INVALID_HANDLE != content_handle)
    {
        cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;

        num_req_objects = 1;
        int_prop_data = CMDC_API_PB_CONTENT_TYPE_UNDEF;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_TYPE,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        if(CMDC_API_PB_CONTENT_TYPE_COLLAPSED_INSTANCE == int_prop_data)
        {
            num_req_objects = 1;
            search_result->is_collapsed = true;
            CMDC_API_Create_PropertyString(content_handle,
                                           CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR,
                                           0,
                                           &num_req_objects,
                                           &string_prop_data);
            if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
            {
                search_result->collapsed_info.collapse_id = string_prop_data;
                string_prop_data = SYSTEMSTRING_NULL_HANDLE;
            }
        }

        num_req_objects = 1U;
        CMDC_API_Create_PropertyLocator(content_handle,
                                        CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID,
                                        0,
                                        &num_req_objects,
                                        &loc_prop_data);

        /* Parent Locator */
        if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
           (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
        {
            search_result->elem.group_info.parent_locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            search_result->elem.group_info.parent_locator.locator.locator_handle = loc_prop_data;
            loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
        }

        /* Group Type */
        int_prop_data = CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF;
        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        switch(int_prop_data)
        {
            case CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW:
                search_result->elem.group_info.group_type = GSA_GROUP_VIDEO_TYPE_FLAG_SHOW;
            break;

            case CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES:
                search_result->elem.group_info.group_type = GSA_GROUP_VIDEO_TYPE_FLAG_SERIES;
            break;

            case CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION:
                search_result->elem.group_info.group_type = GSA_GROUP_VIDEO_TYPE_FLAG_PRESENTATION;
            break;

            case CMDC_API_PB_CONTENT_GROUP_TYPE_PUSH:
                search_result->elem.group_info.group_type = GSA_GROUP_VIDEO_TYPE_FLAG_PUSH;
            break;

            default:
                search_result->elem.group_info.group_type = GSA_GROUP_VIDEO_TYPE_FLAG_UNDEF;
            break;
        }

        /* Series id */
        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.group_info.series_id));

        if(0U != search_result->elem.group_info.series_id)
        {
            search_result->elem.group_info.attrib_flags |= GSA_RESULT_ATTRIB_SERIES;
        }

        /* Seaon number */
        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.group_info.season_num));

#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
        /* member */
        num_req_objects = 1U;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS,
                                 0,
                                 &num_req_objects,
                                 &(search_result->elem.group_info.nb_members));
#endif

        /* Attributes Flags */
        num_req_objects = 1;
        CMDC_API_Get_PropertyBool(content_handle,
                                  CMDC_API_PROPERTY_CONTENT_B_ADULT,
                                  0,
                                  &num_req_objects,
                                  &bool_prop_data);

        if(bool_prop_data == CMDC_API_BOOLEAN_TRUE)
        {
            search_result->elem.group_info.attrib_flags |= GSA_RESULT_ATTRIB_IS_ADULT;
        }

        /* flag high definition */
        int_prop_data = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        switch(int_prop_data)
        {
            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD:
                search_result->elem.group_info.attrib_flags |= GSA_RESULT_ATTRIB_SD;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD:
                search_result->elem.group_info.attrib_flags |= GSA_RESULT_ATTRIB_HD;
                break;

            case CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D:
                search_result->elem.group_info.attrib_flags |= GSA_RESULT_ATTRIB_3D;
                break;

            default:
                break;
        }

        /* Star rating */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.group_info.star_rating = (uint16_t)int_prop_data;

        /* Parental rating */
        CMDC_API_Get_PropertyCount(content_handle,
                                   CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                   &num_objects);

        if(num_objects > 0U)
        {
            object_handle = GSA_CMDC_Plugin_Malloc(num_objects * sizeof(CMDC_API_Object_Handle));

            if(NULL != object_handle)
            {
                CMDC_API_Get_PropertyObject(content_handle,
                                            CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                            0U,
                                            &num_objects,
                                            object_handle);

                for(object_indx = 0U; object_indx < num_objects; object_indx++)
                {
                    int_prop_data = 0U;
                    num_req_objects = 1U;
                    CMDC_API_Get_PropertyInt(object_handle[object_indx],
                                             CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING,
                                             0U,
                                             &num_req_objects,
                                             &int_prop_data);

                    search_result->elem.group_info.parental_rating = (uint8_t)int_prop_data;
                    /* Currently only one PR value will be filled. Below statement can be removed
                       if multiple PR values are required for GSA */
                    break;
                }

                GSA_CMDC_Plugin_Free(object_handle);
                object_handle = NULL;
            }
            num_objects = 0U;
        }

        /* Content DRM Attributes */
        GetContentDrmAtributes(content_handle ,&(search_result->elem.group_info.attrib_flags));

        /* Production year */
        int_prop_data = 0;
        num_req_objects = 1;
        CMDC_API_Get_PropertyInt(content_handle,
                                 CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR,
                                 0,
                                 &num_req_objects,
                                 &int_prop_data);

        search_result->elem.group_info.year_of_release = int_prop_data;

        /* User Nibbles */
        num_req_objects = 1;
        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            GSA_CMDC_Plugin_GetContentBits(string_prop_data, &(search_result->elem.group_info.content));
            SYSTEMSTRING_Destroy(string_prop_data);
            string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        }

        /* Relevancy Score */
        search_result->relevancy_score = GSA_CMDC_Plugin_CalculateRelevancyScore(content_handle,
                                                                                 search_session->search_origin);

        /* Genre/Subgenre */
        num_req_objects = 0U;
        CMDC_API_Get_PropertyCount(content_handle,
                                   CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                   &num_req_objects);

        if(num_req_objects > 0U)
        {
            num_req_objects = 1U;
            CMDC_API_Create_PropertyString(content_handle,
                                           CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                           0,
                                           &num_req_objects,
                                           &string_prop_data);

            if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
            {
                GSA_CMDC_Plugin_GetGenreSubGenre(string_prop_data,
                                                                 &(search_result->elem.group_info.genre),
                                                              &(search_result->elem.group_info.sub_genre));

                SYSTEMSTRING_Destroy(string_prop_data);
                string_prop_data = SYSTEMSTRING_NULL_HANDLE;
            }
        }

        /* Title name */
        num_req_objects = 1;
        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_TITLE,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            search_result->elem.group_info.result_name.string.system_string = string_prop_data;
            search_result->elem.group_info.result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        }

        /* Sort name */
        num_req_objects = 1;
        string_prop_data = SYSTEMSTRING_NULL_HANDLE;

        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_SORT_TITLE,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);

        if(SYSTEMSTRING_NULL_HANDLE != string_prop_data)
        {
            search_result->elem.group_info.sort_name.string.system_string = string_prop_data;
            search_result->elem.group_info.sort_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        }

        /* Group content will contain only content id */
        num_req_objects = 1;
        CMDC_API_Create_PropertyLocator(content_handle,
                                        CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
                                        0,
                                        &num_req_objects,
                                        &loc_prop_data);

        /* Locator */
        if((SYSTEMLOCATOR_NULL_HANDLE != loc_prop_data) &&
           (SYSTEMLOCATOR_ILLEGAL_HANDLE != loc_prop_data))
        {
            search_result->elem.group_info.locator.type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
            search_result->elem.group_info.locator.locator.locator_handle = loc_prop_data;
        }

        /* Added time */
        GSA_CMDC_Plugin_GetSingleTimeProperty(content_handle,
                                              CMDC_API_PROPERTY_CONTENT_SYSTIME_DATE_TIME_ADDED,
                                              &time_prop_data);

        search_result->elem.group_info.added_time = time_prop_data;
        time_prop_data = SYSTEMTIME_TIMEDATE_INVALID;

        /* Fill-in parambag parameter */
        if(GSA_API_STATUS_OK == GSA_PARAMMGR_API_ParameterBagCreateEx(&(search_result->elem.group_info.extended_info),
                                                                      GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD))
        {

            /* Broadcaster also has liberty to populate any property  like production year as
               exhibition time property in result. */
            GSA_CMDC_Plugin_GetSingleTimeProperty(content_handle,
                                                  CMDC_API_PROPERTY_CONTENT_SYSTIME_EXHIBITION_DATETIME,
                                                  &time_prop_data);

            GSA_CMDC_Plugin_SetExtParambagIntProperty(search_result->elem.group_info.extended_info,
                                                      GSA_PARAM_TYPE_EXHIBITION_TIME,
                                                      GSA_SEARCH_SOURCE_GROUP,
                                                      (uint32_t)time_prop_data);

            /**
             * Popularity rating value is not returned from server as of now.
             * So Plugin is hard-coding the value to some constant.
             */
            GSA_CMDC_Plugin_SetExtParambagIntProperty(search_result->elem.group_info.extended_info,
                                                      GSA_PARAM_TYPE_POPULARITY_RATING,
                                                      GSA_SEARCH_SOURCE_GROUP,
                                                      GSA_CMDC_PLUGIN_POPULARITY_RATING);

#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
            GSA_CMDC_Plugin_SetParentGroupId(content_handle,
                                             GSA_SEARCH_SOURCE_GROUP,
                                             search_result->elem.group_info.extended_info);

            GSA_CMDC_Plugin_SetClassificationKeyList(content_handle,
                                                     GSA_SEARCH_SOURCE_GROUP,
                                                     search_result->elem.group_info.extended_info);

            GSA_CMDC_Plugin_GetExtendedDesc(content_handle,
                                            GSA_SEARCH_SOURCE_GROUP,
                                            search_result->elem.group_info.extended_info);
#endif
            GSA_CMDC_Plugin_SetMediaUrlInfoList(search_result->elem.group_info.extended_info,
                                                content_handle,
                                                GSA_SEARCH_SOURCE_GROUP);
        }

        /* Thumbnail URL info */
        GSA_CMDC_Plugin_ExtractThumbnailURL(search_session->criteria_bag, content_handle, &(search_result->elem.group_info.thumbnail_url));

        /* CMDC content locator */
        num_req_objects = 1U;
        string_prop_data = SYSTEMSTRING_NULL_HANDLE;
        CMDC_API_Create_PropertyString(content_handle,
                                       CMDC_API_PROPERTY_CONTENT_S_LOCATOR,
                                       0,
                                       &num_req_objects,
                                       &string_prop_data);
        search_result->elem.group_info.cmdc_content_locator = string_prop_data;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_DestroyDList
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_DestroyDList(SYSTEMUTIL_DLIST_List_t result_list,
                                                        GSA_RESULT_TYPE result_type)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_Count_t result_count = 0;
    uint32_t l_index = 0U;
    SYSTEM_STATUS sys_status;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_RESULT_ELEM *search_result = NULL;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT *autocomplete_result = NULL;
    GSA_RESULT_PARAM_VALUE *query_result  = NULL;
    bool iterator_flag = false;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_DestroyDList");

    if(result_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        do
        {
            sys_status = SYSTEMUTIL_DLIST_Count(result_list, &result_count);

            if(SYSTEMUTIL_STATUS_OK != sys_status)
            {
                GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_Count failed status = %d", sys_status));
                break;
            }

            for(l_index = 0U; l_index < result_count ; l_index++)
            {
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(result_list, &lnode );

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_RemoveFirst failed status = %d", sys_status));
                    break;
                }

                switch(result_type)
                {
                    case GSA_RESULT_TYPE_SEARCH_RESULT_ELEM:
                    {
                        search_result = (GSA_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(lnode);

                        if(search_result != NULL)
                        {
                            GSA_API_DestroyResultElement(search_result, result_type);
                            search_result = NULL;
                        }
                    }
                    break;

                    case GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM:
                    {
                        autocomplete_result = (GSA_AUTOCOMPLETE_RESULT_ELEMENT *)SYSTEMUTIL_DLIST_NodeGet(lnode);

                        if(autocomplete_result != NULL)
                        {
                            GSA_API_DestroyResultElement(autocomplete_result, result_type);
                            autocomplete_result = NULL;
                        }
                    }
                    break;

                    case GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM:
                    {
                        query_result = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet(lnode);
                        if (query_result != NULL)
                        {
                            GSA_API_DestroyResultElement(query_result, result_type);
                            query_result = NULL;
                        }
                    }
                    break;

                    default:
                    break;
                }

                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(lnode);

                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed status = %d", sys_status));
                    break;
                }

                lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            }
        }while(iterator_flag);

        sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);

        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed status = %d", sys_status));
        }
        else
        {
            status = GSA_CMDC_PLUGIN_STATUS_OK;
        }
    }

    GCPL_DBG_EXIT(status);

    return(status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ValidateSortCriteria
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ValidateSortCriteria(GSA_SORT_FIELD sort_type)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ValidateSortCriteria");

    GCPL_DBG_INFO((" sort_type = %d", sort_type));

    switch(sort_type)
    {
        case GSA_RESULT_SORT_FIELD_RESULT_NAME:
        case GSA_RESULT_SORT_FIELD_START_TIME:
        case GSA_RESULT_SORT_FIELD_RELEVANCY:
        case GSA_RESULT_SORT_FIELD_RESULT_SOURCE:
        case GSA_RESULT_SORT_FIELD_STAR_RATING:
        case GSA_RESULT_SORT_FIELD_YEAR_OF_RELEASE:
        case GSA_RESULT_SORT_FIELD_GENRE:
        case GSA_RESULT_SORT_FIELD_VIDEO_TYPE:
        case GSA_RESULT_SORT_FIELD_SPECIAL_CHRONOLOGICAL:
        case GSA_RESULT_SORT_FIELD_SEQUENCE:
        case GSA_RESULT_SORT_FIELD_SEASON_NUMBER:
        case GSA_RESULT_SORT_FIELD_EPISODE_NUMBER:
        case GSA_RESULT_SORT_FIELD_POPULARITY_RATING:
        case GSA_RESULT_SORT_FIELD_EXHIBITION_TIME:
        case GSA_RESULT_SORT_FIELD_SORT_NAME:
        case GSA_RESULT_SORT_FIELD_ADDED_TIME:
        case GSA_RESULT_SORT_FIELD_GROUP_ORDER:
        case GSA_RESULT_SORT_FIELD_CONTENT_ORDER_NUMBER:
        case GSA_RESULT_SORT_FIELD_DEFAULT:
            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
            /*lint -fallthrough */

        default:
            break;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateAutoCompletePropertyCollection
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_CreateAutoCompletePropertyCollection(GSA_CMDC_PLUGIN_OPERATION_CRITERIA oper_criteria,
                                                                       CMDC_API_PropertyCollection_Handle *prop_collection_handle)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint32_t num_prop_ids = 0U;
    uint32_t *prop_id_list = NULL;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateAutoCompletePropertyCollection");

    if(GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION == oper_criteria.operation_type)
    {
        if(CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION == *(oper_criteria.cmdc_retrv_type))
        {
            prop_id_list = f_autocomplete_multiword_prop_list;
            num_prop_ids = sizeof(f_autocomplete_multiword_prop_list)/sizeof(uint32_t);
        }
        else if (CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION == *(oper_criteria.cmdc_retrv_type))
        {
            prop_id_list = f_autocomplete_labeled_suggestion_prop_list;
            num_prop_ids = sizeof(f_autocomplete_labeled_suggestion_prop_list)/sizeof(uint32_t);
        }
        else
        {
            prop_id_list = f_autocomplete_prop_list;
            num_prop_ids = sizeof(f_autocomplete_prop_list)/sizeof(uint32_t);

            if(GSA_NEXT_CHAR_SUPPORT_REQUIRED != ((GSA_AUTOCOMPLETE_CONFIGURATIONS *)oper_criteria.operation_config)->next_char_support)
            {
                num_prop_ids--;
            }
        }

        cmdc_req_status = CMDC_API_Create_PropertyCollection(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                                num_prop_ids, prop_id_list, prop_collection_handle);

        if(CMDC_API_STATUS_OK == cmdc_req_status)
        {
            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
        }
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateGlobalPropertyCollection
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void GSA_CMDC_Plugin_CreateGlobalPropertyCollection(void)
{
    uint32_t num_prop_ids = 0U;
    uint32_t *prop_id_list = NULL;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateGlobalPropertyCollection");

    prop_id_list = f_search_prop_list;
    num_prop_ids = sizeof(f_search_prop_list)/sizeof(uint32_t);

    cmdc_req_status = CMDC_API_Create_PropertyCollection(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                                         num_prop_ids, prop_id_list,
                                                         &g_gsa_cmdc_plugin_search_prop_col_hdl);

    if(CMDC_API_STATUS_OK != cmdc_req_status)
    {
        GCPL_DBG_ERROR(("CMDC_API_Create_PropertyCollection failed for search"));
    }

    prop_id_list = f_param_query_prop_list;
    num_prop_ids = sizeof(f_param_query_prop_list)/sizeof(uint32_t);

    cmdc_req_status = CMDC_API_Create_PropertyCollection(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                                         num_prop_ids, prop_id_list,
                                                         &g_gsa_cmdc_plugin_query_prop_col_hdl);

    if(CMDC_API_STATUS_OK != cmdc_req_status)
    {
        GCPL_DBG_ERROR(("CMDC_API_Create_PropertyCollection failed for query operation"));
    }

    return;

}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_DestroyGlobalPropertyCollection
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void GSA_CMDC_Plugin_DestroyGlobalPropertyCollection(void)
{
    SYSTEM_STATUS cmdc_status = CMDC_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_DestroyGlobalPropertyCollection");
    cmdc_status = CMDC_API_Destroy_PropertyCollection(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                                      g_gsa_cmdc_plugin_search_prop_col_hdl);

    cmdc_status = CMDC_API_Destroy_PropertyCollection(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                                      g_gsa_cmdc_plugin_query_prop_col_hdl);

    GCPL_DBG_EXIT(cmdc_status);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_InsertGSASearchResultInDlist
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_InsertGSASearchResultInDlist(CMDC_API_Object_Handle content_handle,
                                                                      GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                                      bool append_flag)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t dlist_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_List_t result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    GSA_RESULT_ELEM *search_result_elem = NULL;
    SYSTEM_STATUS system_util_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEM_STATUS cmdc_rtrv_status = CMDC_API_STATUS_FAILED;
    uint32_t num_req_objects = 1U;
    uint32_t result_source = 0U;
    bool iterator_flag = false;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_InsertGSASearchResultInDlist");

    do
    {
        result_dlist = search_session->result_dlist;

        cmdc_rtrv_status = CMDC_API_Get_PropertyInt(content_handle,
                                                    CMDC_API_PROPERTY_CONTENT_I_SOURCE,
                                                    0,
                                                    &num_req_objects,
                                                    &result_source);

        if(CMDC_API_STATUS_OK != cmdc_rtrv_status)
        {
            GCPL_DBG_ERROR(("Not able to retrieve source type"));
            break;
        }

        GCPL_DBG_INFO((" result_source 0x%x", result_source));

        search_result_elem = (GSA_RESULT_ELEM *)GSA_API_GetResultElement(GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);

        if(NULL == search_result_elem)
        {
            GCPL_DBG_ERROR(("Result element is NULL"));
            break;
        }

        switch(result_source)
        {
            case CMDC_API_PB_CONTENT_SOURCE_LTV:
                search_result_elem->type = GSA_RESULT_ELEM_TYPE_SI_EVENT;
                cmdc_plugin_status = GSA_CMDC_Plugin_FormGSASISearchResult(content_handle, search_session, search_result_elem);
            break;

            case CMDC_API_PB_CONTENT_SOURCE_VOD:
                search_result_elem->type = GSA_RESULT_ELEM_TYPE_VOD_ASSET;
                cmdc_plugin_status = GSA_CMDC_Plugin_FormGSAVODSearchResult(content_handle, search_session, search_result_elem);
            break;

            case CMDC_API_PB_CONTENT_SOURCE_GROUP:
                search_result_elem->type = GSA_RESULT_ELEM_TYPE_GROUP_CONTENT;
                cmdc_plugin_status = GSA_CMDC_Plugin_FormGSAGroupSearchResult(content_handle, search_session, search_result_elem);
            break;

            case CMDC_API_PB_CONTENT_SOURCE_PVR:
                search_result_elem->type = GSA_RESULT_ELEM_TYPE_DVR_EVENT;
                cmdc_plugin_status = GSA_CMDC_Plugin_FormGSADVRSearchResult(content_handle, search_session, search_result_elem);
            break;

            default:
            break;
        }

        if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
        {
            GCPL_DBG_ERROR(("Not able to fill properties into result element"));
            break;
        }

#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
        /* Content identifier property will be updated based on result element type. */
        GSA_CMDC_Plugin_CreateContentIdentifier(content_handle, search_result_elem);
#endif /* EVOLUTION_GSA_CMDC_PLUGIN_CONFIG */

        system_util_status = SYSTEMUTIL_DLIST_NodeCreate(&dlist_node,
                                                         g_gsa_cmdc_plugin_context,
                                                         (void *)search_result_elem);

        /* Need to check whether results has to be added in the end or beginning */
        if(SYSTEMUTIL_STATUS_OK != system_util_status)
        {
            GCPL_DBG_ERROR(("Not able to create dlist node status 0x%x", system_util_status));
            cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

        if(append_flag)
        {
            system_util_status = SYSTEMUTIL_DLIST_Append(result_dlist, dlist_node);
        }
        else
        {
            system_util_status = SYSTEMUTIL_DLIST_Prepend(result_dlist, dlist_node);
        }

        if(SYSTEMUTIL_STATUS_OK != system_util_status)
        {
            GCPL_DBG_ERROR(("Not able to append node into dlist status 0x%x", system_util_status));
            system_util_status = SYSTEMUTIL_DLIST_NodeDestroy(dlist_node);
            cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
    }while(iterator_flag);

    if((GSA_PLUGIN_STATUS_OK != cmdc_plugin_status) &&
       (NULL != search_result_elem))
    {
        GSA_API_DestroyResultElement(search_result_elem,
                                     GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ExtractCMDCSearchResults
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ExtractCMDCSearchResults(CMDC_API_Object_Handle *content_handle,
                                                           GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                           uint32_t *num_required_elements,
                                                           bool append_flag)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint32_t object_index = 0;
    uint32_t num_elems_req = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ExtractCMDCSearchResults");

    if(NULL != content_handle)
    {
        num_elems_req = *num_required_elements;
        *num_required_elements = 0U;

        for(object_index = 0U; object_index < num_elems_req; object_index++)
        {
            GCPL_DBG_INFO((" content handle[%d] 0x%x", object_index, content_handle[object_index]));

            cmdc_plugin_status = GSA_CMDC_Plugin_InsertGSASearchResultInDlist(content_handle[object_index],
                                                                              search_session,
                                                                              append_flag);

            if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
            {
                break;
            }
            (*num_required_elements)++;
        }

        GCPL_DBG_INFO((" num_required_elements  %d", *num_required_elements));
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_AutocompleteNotifyResults_Cb
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void GSA_CMDC_Plugin_AutocompleteNotifyResults_Cb(CMDC_API_Notify_Response_t *response)
{
    GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *autocomplete_session_details = NULL;
    GSA_CMDC_PLUGIN_AC_RESULTS_PAYLOAD *payload = NULL;
    GSA_CMDC_PLUGIN_DESTROY_RESPONSE_PAYLOAD *destroy_resp_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_AutocompleteNotifyResults_Cb");

    if((CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle()) &&
       (NULL != response))
    {
        GCPL_DBG_INFO(("response status 0x%x", response->status));

        autocomplete_session_details = GSA_CMDC_Plugin_GetAutocompleteSessDetailsByReqHandle(response->request_handle);

        if((autocomplete_session_details != NULL) &&
           (response->user_tag == (CMDC_API_UserTag)autocomplete_session_details->user_ctxt)&&
           ((autocomplete_session_details->state == GSA_CMDC_PLUGIN_AC_STATE_STARTED) ||
           (autocomplete_session_details->state == GSA_CMDC_PLUGIN_AC_STATE_START_INIT)))
        {
            if(CMDC_API_STATUS_OK == response->status)
            {
                payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_AC_RESULTS_PAYLOAD));
                if(NULL != payload)
                {
                    payload->autocomplete_handle = autocomplete_session_details->session_handle;
                    payload->request_handle = response->request_handle;
                    payload->response_handle = response->response_handle;
                    payload->user_ctxt = response->user_tag;

                    int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_NOTIFY_AC_RESULTS,
                                                                 GSA_CMDC_Plugin_ACNotifyResultHandler,
                                                                 (void*)payload);
                    if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
                    {
                        GSA_CMDC_Plugin_Free((void *)payload);
                        payload = NULL;
                    }
                }
            }

            if((GSA_CMDC_PLUGIN_STATUS_NOT_OK == int_status) &&
               (NULL != autocomplete_session_details->autocomplete_notify_result_cb))
            {
                GCPL_DBG_ERROR(("posting GSA_PLUGIN_SEARCH_STATUS_FAILED"));

                (void)autocomplete_session_details->autocomplete_notify_result_cb(autocomplete_session_details->session_handle,
                                                                                  GSA_PLUGIN_SEARCH_STATUS_FAILED,
                                                                                  SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE,
                                                                                  0U,
                                                                                  SYSTEMSTRING_NULL_HANDLE,
                                                                                  0U,
                                                                                  autocomplete_session_details->user_ctxt);
            }
        }
    }

    if(GSA_CMDC_PLUGIN_STATUS_NOT_OK == int_status)
    {
        if((NULL != response) &&
           (CMDC_API_STATUS_OK == response->status))
        {
            destroy_resp_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_DESTROY_RESPONSE_PAYLOAD));
            if(NULL != destroy_resp_payload)
            {
                destroy_resp_payload->response_handle = response->response_handle;

                int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_DESTROY_RESPONSE,
                                                             GSA_CMDC_Plugin_DestroyCMDCRespHandler,
                                                             (void *)destroy_resp_payload);
                if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
                {
                    GSA_CMDC_Plugin_Free((void *)destroy_resp_payload);
                    destroy_resp_payload = NULL;
                }
            }
        }
    }

    GCPL_DBG_EXIT(int_status);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_NotifyQueryStatus
*
******************************************************************************/
/*!
*  \brief           This function is callback handler invoked from CMDC Client
*                   for CMDC search request. This will trigger immediate callback
*                   to GSA if response status is not ok. Otherwise search notification
*                   event is posted to plugin task.
*
*  \param[in]       response - Reference to response containing status and
*                              response handle/error info.
*  \return          None
*
******************************************************************************/
void GSA_CMDC_Plugin_NotifyQueryStatus(CMDC_API_Notify_Response_t *response)
{
    GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session_details = NULL;
    GSA_CMDC_PLUGIN_QUERY_STATUS_PAYLOAD   *query_status_payload = NULL;
    GSA_CMDC_PLUGIN_DESTROY_RESPONSE_PAYLOAD *destroy_resp_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGIN_SEARCH_STATUS search_status = GSA_PLUGIN_SEARCH_STATUS_UNDEF;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_NotifyQueryStatus");

    if((CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle()) &&
       (NULL != response))
    {
        query_session_details = GSA_CMDC_Plugin_GetQuerySessDetailsByReqHandle(response->request_handle);

        GCPL_DBG_INFO(("curr state 0x%x resp status 0x%x,total = 0x%0x",
                            query_session_details->state,
                            response->status,
                            response->total));

        if((NULL != query_session_details) &&
           (response->user_tag == (CMDC_API_UserTag)query_session_details->user_ctxt) &&
           ((GSA_CMDC_PLUGIN_QUERY_STATE_STARTED == query_session_details->state) ||
            (GSA_CMDC_PLUGIN_QUERY_STATE_START_INIT == query_session_details->state)))
        {
            /* No point in processing if total response is 0*/
            if((CMDC_API_STATUS_OK == response->status) &&
               (response->total != 0U))
            {
                query_status_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_QUERY_STATUS_PAYLOAD));
                if(NULL != query_status_payload)
                {
                    query_status_payload->query_handle = query_session_details->session_handle;
                    query_status_payload->response_handle = response->response_handle;
                    query_status_payload->total_available_results = response->total;

                    int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_NOTIFY_QUERY_STATUS,
                                                                 GSA_CMDC_Plugin_NotifyQueryStatusHandler,
                                                                 (void *)query_status_payload);
                    if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
                    {
                        GSA_CMDC_Plugin_Free((void *)query_status_payload);
                        query_status_payload = NULL;
                    }
                }
            }
            else
            {
                /* Search has to be considered as complete when server doesn't results with request criteria */
                if((NULL != response->error_response) &&
                   (CMDC_API_ERROR_ID_DATA_UNAVAILABLE == response->error_response->errorId))
                {
                    GSA_CMDC_Plugin_MutexLock();
                    query_session_details->state = GSA_CMDC_PLUGIN_QUERY_STATE_COMPLETED;
                    query_session_details->response_info.total_available_results = 0U;
                    GSA_CMDC_Plugin_MutexUnlock();
                    search_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
                }
                else
                {
                    GSA_CMDC_Plugin_MutexLock();
                    query_session_details->state = GSA_CMDC_PLUGIN_QUERY_STATE_FAILED;
                    GSA_CMDC_Plugin_MutexUnlock();
                    search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
                }

                if(NULL != query_session_details->param_query_notify_cb)
                {
                    GCPL_DBG_INFO(("search notify cb invoked with status 0x%x", search_status));
                    (void)query_session_details->param_query_notify_cb(query_session_details->session_handle,
                                                                             search_status,
                                                                             NULL,
                                                                             0U,
                                                                             query_session_details->user_ctxt);
                }

                /* Here we can safely delete the param_list  no longer required */
                if (query_session_details->pParam_list != NULL)
                {
                   GSA_CMDC_Plugin_MutexLock();
                   GSA_CMDC_Plugin_Free(query_session_details->pParam_list);
                   query_session_details->pParam_list = NULL;
                   GSA_CMDC_Plugin_MutexUnlock();
                }
            }
        }
    }

    if(GSA_CMDC_PLUGIN_STATUS_NOT_OK == int_status)
    {
        if((NULL != response) &&
           (CMDC_API_STATUS_OK == response->status))
        {
            destroy_resp_payload = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_DESTROY_RESPONSE_PAYLOAD));
            if(NULL != destroy_resp_payload)
            {
                destroy_resp_payload->response_handle = response->response_handle;

                int_status = GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_DESTROY_RESPONSE,
                                                             GSA_CMDC_Plugin_DestroyCMDCRespHandler,
                                                             (void *)query_status_payload);
                if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
                {
                    GSA_CMDC_Plugin_Free((void *)destroy_resp_payload);
                    destroy_resp_payload = NULL;
                }
            }
        }
    }

    GCPL_DBG_EXIT(int_status);
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_NotifySearchStatus
*
*******************************************************************************/
/*!
*  \brief           This function is callback handler invoked from CMDC Client
*                   for CMDC search request. This will trigger immediate callback
*                   to GSA if response status is not ok. Otherwise search notification
*                   event is posted to plugin task.
*
*  \param[in]       response - Reference to response containing status and
*                              response handle/error info.
*  \return          None
*
*******************************************************************************/
void GSA_CMDC_Plugin_NotifySearchStatus(CMDC_API_Notify_Response_t *response)
{

    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_NotifySearchStatus");

    cmdc_plugin_status = GSA_CMDC_Plugin_postCMDCResponse(response,
                                                          GSA_CMDC_Plugin_NotifySearchStatusHandler,
                                                          GSA_CMDC_PLUGIN_EV_NOTIFY_SEARCH_STATUS);

    GCPL_DBG_EXIT(cmdc_plugin_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_RetrieveSearchResults_Cb
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void GSA_CMDC_Plugin_RetrieveSearchResults_Cb(CMDC_API_Notify_Response_t *response)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RetrieveSearchResults_Cb");

    cmdc_plugin_status = GSA_CMDC_Plugin_postCMDCResponse(response,
                                                          GSA_CMDC_Plugin_RtrvSearchResultsCbHandler,
                                                          GSA_CMDC_PLUGIN_EV_PROCESS_SEARCH_RESULTS);

    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_postCMDCResponse
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_postCMDCResponse(CMDC_API_Notify_Response_t *response,
                                                                   GSA_CMDC_Plugin_WorkHandler handler,
                                                                   GSA_CMDC_PLUGIN_EV_TYPE     ev_type)
{

    GSA_CMDC_PLUGIN_SEARCH_STATUS_PAYLOAD *search_status_payload = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS            int_status;
    GSA_PLUGIN_STATUS                     cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    SYSTEM_STATUS system_string_error = SYSTEMSTRING_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_postCMDCResponse");

    if(NULL != response)
    {
        search_status_payload = (GSA_CMDC_PLUGIN_SEARCH_STATUS_PAYLOAD *)
                                 GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_SEARCH_STATUS_PAYLOAD));

        if(NULL != search_status_payload)
        {
            search_status_payload->response_handle = response->response_handle;
            search_status_payload->response_type = response->responseType;
            search_status_payload->total_available_results = response->total;
            search_status_payload->resp_user_tag = response->user_tag;
            search_status_payload->cmdc_req_hdl = response->request_handle;

            if((NULL != response->error_response) && (NULL != response->error_response->description[0]))
            {
                search_status_payload->search_status_response.search_error_source = GSA_CMDC_Plugin_ConvertCMDCErrorSourceToGSAType(response->error_response->errorSource);
                search_status_payload->search_status_response.search_error_id = GSA_CMDC_Plugin_ConvertCMDCErrorIDToGSAType(response->error_response->errorId);

                /* As EPG is not processing this data, currently posting only first index of description, by skipping rest of the indeces.   */
                system_string_error = SYSTEMSTRING_Clone(response->error_response->description[0],
                                                                                         &search_status_payload->search_status_response.search_error_description);
                        if(SYSTEMSTRING_STATUS_OK != system_string_error)
                        {
                    search_status_payload->search_status_response.search_error_description = SYSTEMSTRING_NULL_HANDLE;
                        }
                    }
                    else
                    {
                search_status_payload->search_status_response.search_error_source = GSA_ERROR_SOURCE_UNDEF;
                search_status_payload->search_status_response.search_error_id = GSA_ERROR_ID_UNDEF;
                search_status_payload->search_status_response.search_error_description = SYSTEMSTRING_NULL_HANDLE;
            }


            if(CMDC_API_STATUS_OK != response->status)
            {
                if((NULL != response->error_response) &&
                    (CMDC_API_ERROR_ID_DATA_UNAVAILABLE == response->error_response->errorId) &&
                    (CMDC_API_ERROR_SOURCE_RENG == response->error_response->errorSource))/* For RENG source type emptylist should return search failure */
                {
                    search_status_payload->search_status_response.search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
                }
                else if((NULL != response->error_response) &&
                        (CMDC_API_ERROR_ID_DATA_UNAVAILABLE == response->error_response->errorId))/* Search has to considered as complete when server doesn't results with request criteria */
                {
                    search_status_payload->search_status_response.search_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
                    search_status_payload->total_available_results = 0U;
                }
                else
                {
                    search_status_payload->search_status_response.search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
                }
            }
            else
            {
                search_status_payload->search_status_response.search_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
            }

            int_status = GSA_CMDC_Plugin_TaskPostNewWork(ev_type,
                                                         handler,
                                                         search_status_payload);

            if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
            {
                cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
            }
            else
            {
                GCPL_DBG_ERROR(("GSA_CMDC_Plugin_TaskPostNewWork failed, status = 0x%x", int_status));
                GSA_CMDC_Plugin_Free((void *)search_status_payload);
                search_status_payload = NULL;
                cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                if(NULL != search_status_payload->search_status_response.search_error_description)
                {
                    SYSTEMSTRING_Destroy(search_status_payload->search_status_response.search_error_description);
            }
        }
    }
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);

    return cmdc_plugin_status;
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_RequestSearchContents
*
*******************************************************************************/
/*!
*  \brief           This function will trigger CMDC request for Content results
*                   which are not present with CMDC Client.
*
*
*  \param[in]       search_session - holds request info used in the session.
*  \param[in]       request_skip_index -skip index from stored content locator.
*  \param[in]       num_request_elems - Number of required results from the above index.
*  \param[in]       request_direction - Direction of contents request.
*  \param[in]       append_flag - Flag to indicate whether results to be appended or prepended.
*  \param[out]      None
*  \return          GSA_PLUGIN_STATUS
*
*******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_RequestSearchContents(GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                        uint32_t locator_index,
                                                        int32_t request_skip_index,
                                                        uint32_t num_request_elems,
                                                        uint32_t request_direction)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    GSA_CMDC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;
    CMDC_API_Request_Config_Params_t configParams;
    CMDC_API_Filter_Info_t *filter_info = NULL;
    uint8_t num_filter_params = 0U;
    bool iterator_flag = false;
    uint32_t request_count = 0U;
    uint32_t last_set_count = 0U;
    uint32_t requested_indx = 0U;
    int32_t expected_rtrv_indx = 0;
    CMDC_API_Filter_Params_t reset_filter = CMDC_API_FILTER_LAST;
    uint32_t max_result_count;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RequestSearchContents");

    do
    {
        if(CMDC_API_INVALID_HANDLE == search_session->cmdc_search_req_handle)
        {
            GCPL_DBG_ERROR(("CMDC search request handle is invalid"));
            break;
        }

        filter_info = GSA_CMDC_Plugin_Malloc(GSA_CMDC_PLUGIN_NUM_RETRIEVAL_FILTERS * sizeof(CMDC_API_Filter_Info_t));
        if(NULL == filter_info)
        {
            GCPL_DBG_ERROR(("filter_info is NULL"));
            break;
        }

        retrieve_info = GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_RETRIEVE_INFO));
        if(NULL == retrieve_info)
        {
            GCPL_DBG_ERROR(("retrieve_info is NULL"));
            break;
        }

        if(CMDC_API_PB_FILTER_DIRECTION_FORWARD == request_direction)
        {
            expected_rtrv_indx = (locator_index + request_skip_index);
        }
        else
        {
            expected_rtrv_indx = (locator_index - request_skip_index);
        }

        /* Only in Carousel mode these can happen */
        if(expected_rtrv_indx < 0)
        {
            requested_indx = (search_session->response_info.total_available_results) + expected_rtrv_indx;
        }
        else if((uint32_t)expected_rtrv_indx >= search_session->response_info.total_available_results)
        {
            requested_indx = expected_rtrv_indx - search_session->response_info.total_available_results;
        }
        else
        {
            requested_indx = expected_rtrv_indx;
        }

        retrieve_info->requested_indx = requested_indx;
        retrieve_info->req_direction = request_direction;
        retrieve_info->nb_required = num_request_elems;
        retrieve_info->expand_flag = false;

        if (search_session->search_config->results_window_size != 0U)
        {
            max_result_count = search_session->search_config->results_window_size;
        }
        else
        {
            max_result_count = GSA_CMDC_PLUGIN_MAX_REQUIRED_RESULTS;
        }

        if((GSA_CAROUSEL_MODE_ON != search_session->carousel_mode) &&
           (num_request_elems < max_result_count))
        {
            last_set_count = ((CMDC_API_PB_FILTER_DIRECTION_FORWARD == request_direction) ? (search_session->response_info.total_available_results - requested_indx) : (requested_indx + 1));
            request_count = ((last_set_count < max_result_count) ? last_set_count : max_result_count);
        }
        else
        {
            request_count = num_request_elems;
        }

        GCPL_DBG_INFO(("on-demand request for contents = %u, starting indx = %u, direction = %u", num_request_elems,
                                                                                                  requested_indx,
                                                                                                  request_direction));

        if(SYSTEMSTRING_NULL_HANDLE != search_session->response_info.result_locator)
        {
            filter_info[num_filter_params].filter_param_id = CMDC_API_FILTER_S_LOCATOR;
            filter_info[num_filter_params].num_of_values = 1U;
            filter_info[num_filter_params].value.str_handle = &(search_session->response_info.result_locator);
            num_filter_params++;
        }

        filter_info[num_filter_params].filter_param_id = CMDC_API_FILTER_I_COUNT;
        filter_info[num_filter_params].num_of_values = 1;
        filter_info[num_filter_params].value.int_value = &request_count;
        num_filter_params++;

        filter_info[num_filter_params].filter_param_id = CMDC_API_FILTER_I_SKIP_INDEX;
        filter_info[num_filter_params].num_of_values = 1;
        filter_info[num_filter_params].value.int_value = (uint32_t *)&request_skip_index;
        num_filter_params++;

        filter_info[num_filter_params].filter_param_id = CMDC_API_FILTER_I_DIRECTION;
        filter_info[num_filter_params].num_of_values = 1;
        filter_info[num_filter_params].value.int_value = &request_direction;
        num_filter_params++;

        /* set only when carousel mode is ON */
        if(GSA_CAROUSEL_MODE_ON == search_session->carousel_mode)
        {
            filter_info[num_filter_params].filter_param_id = CMDC_API_FILTER_B_CAROUSEL;
            filter_info[num_filter_params].num_of_values = 1U;
            filter_info[num_filter_params].value.int_value = (uint32_t *)&(search_session->carousel_mode);
            num_filter_params++;
        }

        /* If new request is invoked before CMDC-C response for previous request
        then destroy retrieval info provided as user context of previous request. */
        /*Results_user_tag is freed here after alloc of retrieve_info to avoid */
        /*same result user tag for next retrieval*/
        if(NULL != (void *)search_session->results_user_tag)
        {
            GSA_CMDC_Plugin_Free((void *)search_session->results_user_tag);
            search_session->results_user_tag = 0U;
        }

        search_session->results_user_tag = (GSA_PLUGIN_USER_CTX)retrieve_info;

        cmdc_req_status = CMDC_API_Retrieve_Request_Params(search_session->cmdc_search_req_handle,
                                                           CMDC_API_REQUEST_CONFIG_PARAMS,
                                                           (void *)&configParams);

        if(CMDC_API_STATUS_OK != cmdc_req_status)
        {
            GCPL_DBG_ERROR(("Unable to get request params cmdc status 0x%x", cmdc_req_status));
            break;
        }

        configParams.callback = GSA_CMDC_Plugin_RetrieveSearchResults_Cb;
        configParams.user_tag = search_session->results_user_tag;
        configParams.prop_set_id = NULL;

        cmdc_req_status = CMDC_API_Configure_Request(search_session->cmdc_search_req_handle,
                                                     CMDC_API_REQUEST_CONFIG_PARAMS,
                                                     (void *)&configParams);

        if(CMDC_API_STATUS_OK != cmdc_req_status)
        {
            GCPL_DBG_ERROR(("configure request failed cmdc status 0x%x", cmdc_req_status));
            break;
        }

        /* This retreival request might have been called after Jump search request.
         * Jump filter needs to be cleared while retrieving the results using locator.
         * Even if this filter is not set in earlier search request, no problem in clearing.
         */
        reset_filter = CMDC_API_FILTER_S_JUMP;
        (void)CMDC_API_Clear_Filter(search_session->cmdc_search_req_handle,
                                    1U,
                                    &reset_filter);

        cmdc_req_status = CMDC_API_Set_FilterParams(search_session->cmdc_search_req_handle,
                                                    num_filter_params,
                                                    filter_info);

        if(CMDC_API_STATUS_OK != cmdc_req_status)
        {
            GCPL_DBG_ERROR(("Not able to set filters cmdc status 0x%x", cmdc_req_status));
            break;
        }

        cmdc_req_status = CMDC_API_Perform_Request(search_session->cmdc_search_req_handle);

        if(CMDC_API_STATUS_OK != cmdc_req_status)
        {
            GCPL_DBG_ERROR(("Not able to perform request cmdc status 0x%x", cmdc_req_status));
            break;
        }

        cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;

    }while(iterator_flag);

    if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
    {
        if(NULL != retrieve_info)
        {
            GSA_CMDC_Plugin_Free(retrieve_info);
            search_session->results_user_tag = 0U;
            retrieve_info = NULL;
        }
    }

    if(NULL != filter_info)
    {
        GSA_CMDC_Plugin_Free(filter_info);
        filter_info = NULL;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetContentObjHdlAndPropId
*
*******************************************************************************/
/*!
*  \brief           Given the retrieval type and CMDC response handle, this
*                   function gets the top-level-content object handle, and the
*                   property id to be used for querying content object.
*
*  \param[in]       response_hndl - response handle received from CMDC.
*  \param[in]       retrieval_type - type of request made.
*  \param[out]      object_hndl - top level content object handle.
*  \param[out]      property_id - poperty id to be used for querying content object.
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
*******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_GetContentObjHdlAndPropId(CMDC_API_Object_Handle response_hndl,
                                                                     CMDC_API_Retrieval_Type_t retrieval_type,
                                                                     CMDC_API_Object_Handle *object_hndl,
                                                                     uint32_t *property_id)
{
    GSA_CMDC_PLUGIN_INT_STATUS cmdc_plugin_status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEMLOCATOR_Handle key_hndl = SYSTEMLOCATOR_NULL_HANDLE;
    CMDC_API_Object_Handle top_content_obj_hndl = 0U;
    CMDC_API_Object_Handle value_hndl = 0U;
    uint32_t num_loc_objects = 0U;
    uint32_t num_key_value_pairs = 0U;

    if((CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE == retrieval_type) ||
       (CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT == retrieval_type) ||
       (CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT == retrieval_type))
    {
        /* get the handle for top-level content object */
        num_loc_objects = 1U;
        CMDC_API_Get_PropertyObject(response_hndl,
                                    CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL,
                                    0,
                                    &num_loc_objects,
                                    &top_content_obj_hndl);

        /* interested in only first key-value handle */
        num_key_value_pairs = 1;
        CMDC_API_Get_DynamicSyslocKvPairs(top_content_obj_hndl,
                                          CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY,
                                          CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS,
                                          &num_key_value_pairs,
                                          0,
                                          &key_hndl,
                                          &value_hndl);

        /* pass the array of contents handle */
        *object_hndl = value_hndl;
        *property_id = CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS;
    }
    else if((CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE == retrieval_type) ||
            (CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT == retrieval_type))
    {
        *object_hndl = response_hndl;
        *property_id = CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT_CONTENTS;
    }
    else
    {
        *object_hndl = response_hndl;
        *property_id = CMDC_API_PROPERTY_CONTENT_OBJECT;
    }

    /* free the key handle */
    if(SYSTEMLOCATOR_NULL_HANDLE != key_hndl)
    {
        SYSTEMLOCATOR_Delete(key_hndl);
        key_hndl = SYSTEMLOCATOR_NULL_HANDLE;
    }

    return cmdc_plugin_status;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CollectCMDCRespContents
*
******************************************************************************/
/*!
*  \brief           This function will fetch required Content results from
*                   skip index which are present with CMDC Client.
*
*
*  \param[in]       search_session -search session which holds response info.
*  \param[in]       resp_rtrv_index -object index of contents response from where results are required.
*  \param[in/out]   p_num_resp_elems -Number of required results from the retrieval index.
*  \return          GSA_PLUGIN_STATUS
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_CollectCMDCRespContents(GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                          uint32_t resp_rtrv_index,
                                                          uint32_t *p_num_resp_elems)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS cmdc_retrv_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle *content_handle = NULL;
    CMDC_API_Object_Handle object_handle = 0U;
    uint32_t num_objects = 0;
    uint32_t total_resp_results = 0;
    bool iterator_flag = false;
    uint32_t property_id = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CollectCMDCRespContents");
    GCPL_UNUSED_VARIABLE(search_session);

    do
    {
        num_objects = *p_num_resp_elems;

        GCPL_DBG_INFO(("number of required results is 0x%x", num_objects));

        content_handle = GSA_CMDC_Plugin_Malloc(num_objects * sizeof(CMDC_API_Object_Handle));
        if(NULL == content_handle)
        {
            GCPL_DBG_ERROR(("content_handle is NULL"));
            break;
        }

        total_resp_results = (search_session->response_info.response_high_index - search_session->response_info.response_low_index) + 1U;

        /* If results are in reverse order then retrieval index should be calculated as
           total response results - index in forward direction - Required number of results */
        if(!search_session->response_info.is_forward_order)
        {
            resp_rtrv_index = total_resp_results - (resp_rtrv_index + num_objects);
        }

        (void)GSA_CMDC_Plugin_GetContentObjHdlAndPropId(search_session->response_info.response_handle,
                                                        search_session->retrieval_type,
                                                        &object_handle,
                                                        &property_id);

        cmdc_retrv_status = CMDC_API_Get_PropertyObject(object_handle,
                                                        property_id,
                                                        resp_rtrv_index,
                                                        &num_objects,
                                                        content_handle);

        if((CMDC_API_STATUS_OK != cmdc_retrv_status) ||
           (num_objects != *p_num_resp_elems))
        {
            GCPL_DBG_ERROR(("Not able to get required objects cmdc_retrv_status 0x%x", cmdc_retrv_status));
            break;
        }

        cmdc_plugin_status = GSA_CMDC_Plugin_ExtractCMDCSearchResults(content_handle,
                                                                      search_session,
                                                                      p_num_resp_elems,
                                                                      search_session->response_info.is_forward_order);

    }while(iterator_flag);


    if(NULL != content_handle)
    {
        GSA_CMDC_Plugin_Free(content_handle);
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_InsertACResultsInDlist
*
******************************************************************************/
/*!
*  \brief           This function will insert autocomplete results into dlist by extracting them from CMDC
*                      Client using content handle.
*
*  \param[in]       content_handle -Reference handle to content.
*  \param[in]       result_dlist -Dlist hanadle where results has to be inserted.
*  \param[in]       num_results -Number of results objects required.
*  \param[in]       ac_session -Reference handle to auto complete session.
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_InsertACResultsInDlist(CMDC_API_Object_Handle content_handle,
                                                                    SYSTEMUTIL_DLIST_List_t result_dlist,
                                                                    uint32_t num_results,
                                                                    GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *ac_session)
{
    GSA_AUTOCOMPLETE_RESULT_ELEMENT *autocomplete_result = NULL;
    SYSTEMUTIL_DLIST_ListNode_t    lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS system_util_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle *keyword_handle = NULL;
    uint32_t num_loc_objects = 0U;
    uint32_t object_index = 0U;
    uint32_t property_id = 0U;
    uint32_t num_of_text_prop_id = 0U;
    uint32_t text_property_id = 0U;
    bool iterator_flag = false;
    bool config_flag = true;
    GSA_CMDC_PLUGIN_CFG_INFO config_info;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_InsertACResultsInDlist");

    do
    {
        if(NULL == ac_session)
        {
             GCPL_DBG_ERROR((" AC session is NULL"));
             break;
        }

        if(NULL == ac_session->autocomplete_config)
        {
            GCPL_DBG_ERROR(("autocomplete_config is NULL"));
            break;
        }

        if(GSA_AUTOCOMPLETE_TYPE_MULTIWORD != ac_session->autocomplete_config->autocomplete_type)
        {
            keyword_handle = (CMDC_API_Object_Handle *)GSA_CMDC_Plugin_Malloc(num_results * sizeof(CMDC_API_Object_Handle));

            if(NULL == keyword_handle)
            {
                GCPL_DBG_ERROR(("keyword_handle is NULL"));
                break;
            }

            GCPL_DBG_INFO(("required number of objects 0x%x", num_results));


            if(GSA_AUTOCOMPLETE_TYPE_INCREMENTAL == ac_session->autocomplete_config->autocomplete_type)
            {
                /* set property id for incremental suggestion*/
                property_id = CMDC_API_PROPERTY_FACET_OBJECT_TEXT_FACET_VALUE;

                 /* set the required property for content incremental search */
                num_of_text_prop_id = CMDC_API_PROPERTY_TEXT_FACET_VALUE_I_NUM_OF_TEXT;
                text_property_id = CMDC_API_PROPERTY_TEXT_FACET_VALUE_S_TEXT;
            }
            else
            {
                /* set property id for normal suggestion */
                property_id = CMDC_API_PROPERTY_SUGGESTION_OBJECT_KEYWORD;

                /*set the required property for content suggestion search */
                num_of_text_prop_id = CMDC_API_PROPERTY_KEYWORD_I_VALUE;
                text_property_id = CMDC_API_PROPERTY_KEYWORD_S_KEY;
            }

            cmdc_req_status = CMDC_API_Get_PropertyObject(content_handle,
                                                          property_id,
                                                          0U,
                                                          &num_results,
                                                          keyword_handle);

            if(CMDC_API_STATUS_OK != cmdc_req_status)
            {
                GCPL_DBG_ERROR(("Not able to get keyword objects handles cmdc_req_status 0x%x", cmdc_req_status));
                break;
            }
        }
        else
        {
            /* setting property for multiword suggestion*/
            text_property_id = CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_S_SUGGESTIONS;
        }

        for(object_index = 0U; object_index < num_results; object_index++)
        {
            autocomplete_result = (GSA_AUTOCOMPLETE_RESULT_ELEMENT *)GSA_API_GetResultElement(GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);

            if(NULL == autocomplete_result)
            {
                GCPL_DBG_ERROR(("AC result element is NULL - index %d", object_index));
                break;
            }

            memset(autocomplete_result, 0x0U, sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT));

            autocomplete_result->result_name.string.system_string = SYSTEMSTRING_NULL_HANDLE;

            config_info.sources_supported = 0U;

            if(GSA_CMDC_PLUGIN_STATUS_OK != GSA_CMDC_Plugin_RetrieveCfgInfoByType(
                                                                         GSA_CMDC_PLUGIN_CONFIG_TYPE_SRC_SUPPORTED,
                                                                         &config_info))
            {
                GCPL_DBG_ERROR(("Not able to retrieve config sources supported"));
                config_flag = false;
                break;
            }

            /* CMDC currently not supporting sourcce info from where keyword is available */
            autocomplete_result->result_source = config_info.sources_supported;

            if(0U != num_of_text_prop_id)
            {
                num_loc_objects = 1U;
                cmdc_req_status = CMDC_API_Get_PropertyInt(keyword_handle[object_index],
                                                           num_of_text_prop_id,
                                                           0U,
                                                           &num_loc_objects,
                                                           &(autocomplete_result->nb_results));

                if(CMDC_API_STATUS_OK != cmdc_req_status)
                {
                    GCPL_DBG_ERROR(("Not able to get keyword value cmdc_req_status 0x%x", cmdc_req_status));
                    break;
                }
            }

            if(GSA_AUTOCOMPLETE_TYPE_MULTIWORD != ac_session->autocomplete_config->autocomplete_type)
            {
                num_loc_objects = 1U;
                cmdc_req_status = CMDC_API_Create_PropertyString(keyword_handle[object_index],
                                                                 text_property_id,
                                                                 0U,
                                                                 &num_loc_objects,
                                                                 &(autocomplete_result->result_name.string.system_string));
            }
            else
            {
                /* For Multiword,Plugin doesn't get the number of results from CMDC-C.  */
                /* It's always going to be a single string */
                autocomplete_result->nb_results = 1U;
                num_loc_objects = 1U;
                cmdc_req_status = CMDC_API_Create_PropertyString(content_handle,
                                                                 text_property_id,
                                                                 object_index,
                                                                 &num_loc_objects,
                                                                 &(autocomplete_result->result_name.string.system_string));
            }

            if((CMDC_API_STATUS_OK != cmdc_req_status) ||
               (SYSTEMSTRING_NULL_HANDLE == autocomplete_result->result_name.string.system_string))
            {
                GCPL_DBG_ERROR(("Not able to get keyword key cmdc_req_status 0x%x", cmdc_req_status));
                break;
            }

            /* Set string type only when string retrieval succeeds */
            autocomplete_result->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

            system_util_status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, g_gsa_cmdc_plugin_context,
                                                                    (void *)autocomplete_result);

            if(SYSTEMUTIL_STATUS_OK != system_util_status)
            {
                GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed system_util_status 0x%x", system_util_status));
                break;
            }

            system_util_status = SYSTEMUTIL_DLIST_Append(result_dlist,lnode);

            if(SYSTEMUTIL_STATUS_OK != system_util_status)
            {
                GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_Append failed system_util_status 0x%x", system_util_status));
                (void)SYSTEMUTIL_DLIST_NodeDestroy(lnode);
                break;
            }

            /* Reset result element reference to NULL */
            autocomplete_result = NULL;
            lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }

        if((object_index >= num_results) && (true == config_flag))
        {
            int_status = GSA_CMDC_PLUGIN_STATUS_OK;
        }
    }while(iterator_flag);

    if(NULL != keyword_handle)
    {
        GSA_CMDC_Plugin_Free(keyword_handle);
    }

    /* Result element has to be destroyed incase of failure */
    if(NULL != autocomplete_result)
    {
        if(SYSTEMSTRING_NULL_HANDLE != autocomplete_result->result_name.string.system_string)
        {
            (void)SYSTEMSTRING_Destroy(autocomplete_result->result_name.string.system_string);
        }

        GSA_API_DestroyResultElement(autocomplete_result, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
    }

    GCPL_DBG_EXIT(int_status);

    return(int_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateGenreSubgenreSysString
*
******************************************************************************/
/*!
*  \brief           This function will create system string using genre and
*                   subgenre strings.
*
*  \param[in]       compute_filters - computation filters reference for
*                   genre and subgenre strings.
*  \param[out]      genre_subgenre_str - Genre subgenre systemstring.
*
*  \return          None
*
******************************************************************************/
static void GSA_CMDC_Plugin_CreateGenreSubgenreSysString(GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO *compute_filters,
                                                         SYSTEMSTRING_Handle *genre_subgenre_sysstr)
{
    uint8_t *genre_subgenre_str = NULL;
    bool iterator_flag = false;
    SYSTEMLANG_ISO639 system_lang = SYSTEMLANG_NONE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateGenreSubgenreSysString");

    compute_filters = compute_filters;

    do
    {
        /* String can't be created if genre string or systemstring encoding or system
           lang is not available. */

        genre_subgenre_str = (uint8_t *)GSA_CMDC_Plugin_Malloc(GSA_CMDC_PLUGIN_MAX_GENRE_SUBGENRE_STR_LEN);

        if(NULL == genre_subgenre_str)
        {
            GCPL_DBG_ERROR(("genre_subgenre_str is NULL"));
            break;
        }

        memset(genre_subgenre_str, 0x0, GSA_CMDC_PLUGIN_MAX_GENRE_SUBGENRE_STR_LEN);

        strcpy((char *)genre_subgenre_str, (char *)compute_filters->genre_str);

        /* Separator and sub genre will be set only when subgenre string is non-empty */
        if(compute_filters->sub_genre_str[0] != 0U)
        {
            genre_subgenre_str[strlen((char *)genre_subgenre_str)] = GSA_CMDC_PLUGIN_GENRE_SUBGENRE_SEPARATOR;
            strcat((char *)genre_subgenre_str, (char *)compute_filters->sub_genre_str);
        }

        /* Hexadecimal characters are of english language. */
        if(SYSTEMLANG_STATUS_OK != SYSTEMLANG_MapIso639((uint8_t *)GSA_CMDC_PLUGIN_ENGLISH_SYS_LANG_CODE,
                                                        &system_lang))
        {
            GCPL_DBG_ERROR(("SYSTEMLANG_MapIso639 failed"));
            break;
        }

        /* CMDC always expects strings in UTF8 encoding. */
        if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t*)genre_subgenre_str,
                                                (uint8_t)strlen((char *)genre_subgenre_str),
                                                SYSTEMSTRING_ENCODING_UTF8,
                                                system_lang, (bool)true,
                                                genre_subgenre_sysstr))
        {
            *genre_subgenre_sysstr = SYSTEMSTRING_NULL_HANDLE;
        }
    }while(iterator_flag);

    if(NULL != genre_subgenre_str)
    {
        GSA_CMDC_Plugin_Free((void *)genre_subgenre_str);
    }

    GCPL_DBG_EXIT(0U);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ExtractThumbnailURL
*
******************************************************************************/
/*!
*  \brief           This function will extract thumbnail url system string using
*                   handle of content object.
*
*  \param[in]       content_handle - Handle of CMDC content object.
*  \param[out]      tn_url_str_handle - Reference to thumbnail url system string.
*                   handle.
*
*  \return          None
*
******************************************************************************/
static void GSA_CMDC_Plugin_ExtractThumbnailURL(GSA_PARAMETER_BAG criteria_bag, CMDC_API_Object_Handle content_handle,
                                                SYSTEMSTRING_Handle *tn_url_str_handle)
{
    CMDC_API_Object_Handle *object_handle = NULL;
    uint32_t object_indx = 0U;
    uint32_t num_req_objects = 0U;
    GSA_CMDC_PLUGIN_CFG_INFO config_info;
    GSA_PARAMETER_BAG_PARAMETER l_parambag;
    GSA_BASIC_STATUS gs_status= GSA_STATUS_NOT_OK;
#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
    CMDC_API_Util_Criteria_Info_t criteriaInfo;
    uint32_t numOfMatchingObjects = GSA_CMDC_PLUGIN_MAX_NUM_MATCHING_OBJECTS;
#else
    SYSTEM_STATUS cmdc_status = CMDC_API_STATUS_FAILED;
    bool iterator_flag = false;
    uint32_t tn_url_type = CMDC_API_PB_MEDIA_TYPE_UNDEF;
    uint32_t num_objects = 0U;
#endif

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ExtractThumbnailURL");

    config_info.thumbnail_url_type = CMDC_API_PB_MEDIA_TYPE_UNDEF;

    l_parambag.validity                = GSA_PARAMETER_INVALID;
    l_parambag.data.int_value          = 0;
    l_parambag.type                    = GSA_PARAM_TYPE_THUMBNAIL_URL_TYPE;
    l_parambag.sources                 = GSA_SEARCH_SOURCE_ALL;

    gs_status = GSA_PARAMMGR_ParameterBagGetParameter( criteria_bag,
                                                        &l_parambag,
                                                        1U );
    if((GSA_STATUS_OK == gs_status) && (GSA_PARAMETER_VALID == l_parambag.validity))
    {
        config_info.thumbnail_url_type = l_parambag.data.int_value;
    }
    else if(GSA_CMDC_PLUGIN_STATUS_OK != GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_TYPE_TN_URL_TYPE,
                                                                                &config_info))
    {
        GCPL_DBG_ERROR(("Not able to retrieve config tn url type"));
    }

    if(CMDC_API_PB_MEDIA_TYPE_UNDEF !=  config_info.thumbnail_url_type)
    {

        GCPL_DBG_INFO(("config thumbnail url type 0x%x", config_info.thumbnail_url_type));
#ifdef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
        do
        {
            if(NULL == tn_url_str_handle)
            {
                GCPL_DBG_ERROR(("system string handle is NULL"));
                break;
            }

            *tn_url_str_handle = SYSTEMSTRING_NULL_HANDLE;

            cmdc_status = CMDC_API_Get_PropertyCount(content_handle,
                                                     CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
                                                     &num_objects);

            if((CMDC_API_STATUS_OK != cmdc_status) || (0U == num_objects))
            {
                GCPL_DBG_ERROR(("CMDC get property count() failed/num_object zero cmdc_status 0x%x", cmdc_status));
                break;
            }

            GCPL_DBG_INFO(("Num objects 0x%x", num_objects));

            object_handle = GSA_CMDC_Plugin_Malloc(num_objects * sizeof(CMDC_API_Object_Handle));
            if(NULL == object_handle)
            {
                GCPL_DBG_ERROR(("Unable to get object_handle memory"));
                break;
            }

            memset(object_handle, 0x0, num_objects * sizeof(CMDC_API_Object_Handle));

            cmdc_status = CMDC_API_Get_PropertyObject(content_handle,
                                                      CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
                                                      0U,
                                                      &num_objects,
                                                      object_handle);

            if(CMDC_API_STATUS_OK != cmdc_status)
            {
                GCPL_DBG_ERROR(("CMDC get property object() failed cmdc_status 0x%x", cmdc_status));
                break;
            }

            for(object_indx = 0U; object_indx < num_objects; object_indx++)
            {
                tn_url_type = CMDC_API_PB_MEDIA_TYPE_UNDEF;
                num_req_objects = 1U;
                cmdc_status = CMDC_API_Get_PropertyInt(object_handle[object_indx],
                                                       CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
                                                       0U,
                                                       &num_req_objects,
                                                       &tn_url_type);

                /* CMDC media url type should match with config thumbnail url type */
                if((CMDC_API_STATUS_OK == cmdc_status) &&
                   (config_info.thumbnail_url_type == tn_url_type))
                {
                    num_req_objects = 1U;
                    cmdc_status = CMDC_API_Create_PropertyString(object_handle[object_indx],
                                                                 CMDC_API_PROPERTY_MEDIA_S_URI,
                                                                 0U,
                                                                 &num_req_objects,
                                                                 tn_url_str_handle);

                    /* Break from the loop only if able to get uri string */
                    if(CMDC_API_STATUS_OK == cmdc_status)
                    {
                        break;
                    }
                }
            }
        }while(iterator_flag);

        if(NULL != object_handle)
        {
            GSA_CMDC_Plugin_Free(object_handle);
            object_handle = NULL;
        }
#else

        memset(&criteriaInfo, 0, sizeof(CMDC_API_Util_Criteria_Info_t));

        criteriaInfo.criteria_type = CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION;

        criteriaInfo.criteria_info.media_selection_criteria.preferredHeight = 0U;
        criteriaInfo.criteria_info.media_selection_criteria.preferredWidth = 0U;
        criteriaInfo.criteria_info.media_selection_criteria.preferredMediaType = config_info.thumbnail_url_type;

        object_handle = GSA_CMDC_Plugin_Malloc(numOfMatchingObjects * sizeof(CMDC_API_Object_Handle));

        if((object_handle != NULL) && (tn_url_str_handle != NULL))
        {

            *tn_url_str_handle = NULL;

            /* Retrieve media object of required resoultion */
            if(CMDC_API_STATUS_OK != CMDC_API_Util_SelectObjectsByCriteria(content_handle,
                                                                           &criteriaInfo,
                                                                           &numOfMatchingObjects,
                                                                           object_handle))
            {
                GCPL_DBG_INFO(("No matching objects found"));
            }
            else
            {
                    for(object_indx = 0U; object_indx < GSA_CMDC_PLUGIN_MAX_NUM_MATCHING_OBJECTS; object_indx++)
                    {
                        num_req_objects = 1U;

                        /* Get the URL where Poster can be downloaded from the media object handle */
                        if(CMDC_API_STATUS_OK == CMDC_API_Create_PropertyString(object_handle[object_indx],
                                                                                CMDC_API_PROPERTY_MEDIA_S_URI,
                                                                                0U,
                                                                                &num_req_objects,
                                                                                tn_url_str_handle))
                        {
                            GCPL_DBG_INFO(("Matching Media URL found"));
                        }
                        else
                        {
                            GCPL_DBG_ERROR(("Failed to get Media URL from CMDC for index = %d",object_indx));
                        }
                        break;/*As of now only one media object is required, so breaking the loop here*/
                    }
            }
            GSA_CMDC_Plugin_Free(object_handle);
        }
#endif
    }

    GCPL_DBG_EXIT(0U);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_FreeParamDataMem
*
******************************************************************************/
/*!
*  \brief           This function will free allocated GSA parameter data memory.
*
*  \param[in]       operation_criteria - Reference to operation criteria structure.
*
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_FreeParamDataMem(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_OK;
    uint32_t param_indx = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_FreeParamDataMem");

    if((NULL != operation_criteria) &&
       (0U != operation_criteria->num_criteria) &&
       (NULL != operation_criteria->criteria_param_bag))
    {
        for(param_indx = 0U; param_indx < operation_criteria->num_criteria; param_indx++)
        {
            if((operation_criteria->criteria_param_bag[param_indx].type > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
               (operation_criteria->criteria_param_bag[param_indx].type < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH))
            {
                GSA_CMDC_Plugin_FreeAggregateParamMem(&(operation_criteria->criteria_param_bag[param_indx]));
            }
        }
    }
    else
    {
        GCPL_DBG_ERROR(("Provided Invalid param"));
        int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}


/*****************************************************************************
 *
 *  Function Name : GSA_CMDC_Plugin_ProcessCMDCFacetProperty
 *
 *****************************************************************************/
/*!
 * \brief           This function processes the Facet property response
 *
 * \param[in]       query_session       the query session handle
 * \param[in]       parent_handle       CMDC Facet parent object handle
 * \param[in]       child_handle        CMDC Facet child object handle
 * \param[in]       type                facet property type
 * \param[in]       num_elements        number of elements in the param array
 * \param[in]       param               array of param type
 *
 * \return          GSA_PLUGIN_STATUS   GSA_PLUGIN_STATUS_OK - On success
 *                                      GSA_PLUGIN_STATUS_NOT_OK - On failure
 *
 *****************************************************************************/
static GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ProcessCMDCFacetProperty(GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session,
                                                                  CMDC_API_Object_Handle  parent_handle,
                                                                  CMDC_API_Object_Handle  *child_handle,
                                                                  GSA_CMDC_PLUGIN_FACET_PROPERTY_AND_PARAM_TYPE type,
                                                                  uint32_t num_elements,
                                                                  GSA_PARAM_TYPE  *param)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    uint32_t l_index =0U;
    uint32_t num_req_objects = 0U;
    uint32_t prop_value = 0U;
    uint32_t nb_results = 0U;
    uint32_t nb_params;
    SYSTEMLOCATOR_Handle loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMSTRING_Handle string_prop_data = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639 lang_prop_data = 0U;
    uint8_t     genre = 0U,sub_genre = 0U;
    uint32_t   locator_size;
    void       *pData = NULL;
    uint32_t num_req_elements = 0U;
    CMDC_API_Content_Filter_BroadcastDateTime_Type_t facet_time;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ProcessCMDCFacetProperty");

    nb_params = query_session->num_valid_params;
    (void)CMDC_API_Get_PropertyObject(parent_handle,
                                      type.act_child_obj_type,
                                      0U,
                                      &num_elements,
                                      child_handle);

    /* limit the number of requested elements if num_elements found to be more than max_results requested by client */
    num_req_elements = (num_elements > query_session->max_results) ? query_session->max_results : num_elements;

    for (l_index = 0U; l_index < num_req_elements; l_index++)
    {
        switch(type.act_child_obj_type)
        {
            case CMDC_API_PROPERTY_FACET_OBJECT_SOURCE_FACET_VALUE:
                 GCPL_DBG_INFO(("CMDC_API_PROPERTY_FACET_OBJECT_SOURCE_FACET_VALUE"));
                 num_req_objects = 1U;
                 prop_value = CMDC_API_PB_CONTENT_SOURCE_UNDEF;
                 cmdc_req_status = CMDC_API_Get_PropertyInt(child_handle[l_index],
                                                            CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
                                                            0,
                                                            &num_req_objects,
                                                            &prop_value);

                 num_req_objects = 1U;
                 nb_results = 0U;
                 cmdc_req_status |= CMDC_API_Get_PropertyInt(child_handle[l_index],
                                                             CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_NUM_OF_CONTENTS,
                                                             0,
                                                             &num_req_objects,
                                                             &nb_results);

                 switch(prop_value)
                 {
                    case CMDC_API_PB_CONTENT_SOURCE_VOD:
                    query_session->pValid_params[nb_params].data.int_value = GSA_SEARCH_SOURCE_VOD;
                    break;

                    case CMDC_API_PB_CONTENT_SOURCE_LTV:
                    query_session->pValid_params[nb_params].data.int_value = GSA_SEARCH_SOURCE_SI;
                    break;

                    case CMDC_API_PB_CONTENT_SOURCE_PVR:
                    query_session->pValid_params[nb_params].data.int_value = GSA_SEARCH_SOURCE_DVR;
                    break;

                    default:
                    query_session->pValid_params[nb_params].data.int_value = 0U;
                    break;
                 }

            break;

            case CMDC_API_PROPERTY_FACET_OBJECT_CHANNEL_FACET_VALUE:
                 GCPL_DBG_INFO(("CMDC_API_PROPERTY_FACET_OBJECT_CHANNEL_FACET_VALUE"));
                 num_req_objects = 1U;
                 loc_prop_data = SYSTEMLOCATOR_NULL_HANDLE;
                 cmdc_req_status = CMDC_API_Create_PropertyLocator(child_handle[l_index],
                                                                   CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL,
                                                                   0,
                                                                   &num_req_objects,
                                                                   &loc_prop_data);

                 num_req_objects = 1U;
                 nb_results = 0U;
                 cmdc_req_status |= CMDC_API_Get_PropertyInt(child_handle[l_index],
                                                             CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_I_NUM_OF_CONTENTS,
                                                             0,
                                                             &num_req_objects,
                                                             &nb_results);

                if (SYSTEMLOCATOR_GetSerializedSize(loc_prop_data, &locator_size) != SYSTEMLOCATOR_STATUS_OK)
                {
                    GCPL_DBG_ERROR(("SYSTEMLOCATOR_GetSerializedSize failed"));
                }
                else if ((pData = GSA_CMDC_Plugin_Malloc(locator_size)) == NULL)
                {
                    GCPL_DBG_ERROR(("pData allocation failed"));
                }
                else if (SYSTEMLOCATOR_Serialize(loc_prop_data,(uint8_t*)pData,&locator_size)!= SYSTEMLOCATOR_STATUS_OK)
                {
                    GCPL_DBG_ERROR(("SYSTEMLOCATOR_Serialize failed"));
                }
                else
                {
                    query_session->pValid_params[nb_params].data.aggr_data.data_len = locator_size;
                    query_session->pValid_params[nb_params].data.aggr_data.pData = pData;
                }

            break;

            case CMDC_API_PROPERTY_FACET_OBJECT_GENRE_FACET_VALUE:
                GCPL_DBG_INFO(("CMDC_API_PROPERTY_FACET_OBJECT_GENRE_FACET_VALUE"));
                 num_req_objects = 1U;
                 cmdc_req_status = CMDC_API_Create_PropertyString(child_handle[l_index],
                                                                  CMDC_API_PROPERTY_GENRE_FACET_VALUE_S_GENRE,
                                                                  0,
                                                                  &num_req_objects,
                                                                  &string_prop_data);

                 num_req_objects = 1U;
                 nb_results = 0U;
                 cmdc_req_status |= CMDC_API_Get_PropertyInt(child_handle[l_index],
                                                             CMDC_API_PROPERTY_GENRE_FACET_VALUE_I_NUM_OF_CONTENTS,
                                                             0,
                                                             &num_req_objects,
                                                             &nb_results);

                 if (SYSTEMSTRING_NULL_HANDLE != string_prop_data)
                 {
                    cmdc_plugin_status = GSA_CMDC_Plugin_GetGenreSubGenre(string_prop_data,
                                                                     &genre,
                                                                  &sub_genre);
                    SYSTEMSTRING_Destroy(string_prop_data);
                    string_prop_data = SYSTEMSTRING_NULL_HANDLE;
                    query_session->pValid_params[nb_params].data.int_value = (0x10U*genre) + sub_genre;
                 }

                 GCPL_DBG_INFO(("CMDC_API_PROPERTY_GENRE_FACET_VALUE_OBJECT genre 0x%x,noc 0x%x",genre,nb_results));

            break;


            case CMDC_API_PROPERTY_FACET_OBJECT_PRICE_FACET_VALUE:
                 GCPL_DBG_INFO(("CMDC_API_PROPERTY_FACET_OBJECT_PRICE_FACET_VALUE"));
                 num_req_objects = 1U;
                 prop_value = CMDC_API_PB_PRICE_FILTER_UNDEF;
                 cmdc_req_status = CMDC_API_Get_PropertyInt(child_handle[l_index],
                                                            CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE,
                                                            0,
                                                            &num_req_objects,
                                                            &prop_value);

                 num_req_objects = 1U;
                 nb_results = 0U;
                 cmdc_req_status |= CMDC_API_Get_PropertyInt(child_handle[l_index],
                                                             CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_NUM_OF_CONTENTS,
                                                             0,
                                                             &num_req_objects,
                                                             &nb_results);

                 switch(prop_value)
                 {
                    case CMDC_API_PB_PRICE_FILTER_FREE:
                    query_session->pValid_params[nb_params].data.int_value = 0U;
                    break;

                    case CMDC_API_PB_PRICE_FILTER_PAY:
                    query_session->pValid_params[nb_params].data.int_value = 1U;
                    break;

                    default:
                    query_session->pValid_params[nb_params].data.int_value = 0U;
                    break;
                 }

            break;

           case CMDC_API_PROPERTY_FACET_OBJECT_VIDEO_FORMAT_FACET_VALUE:
                GCPL_DBG_INFO(("CMDC_API_PROPERTY_FACET_OBJECT_VIDEO_FORMAT_FACET_VALUE"));
                 num_req_objects = 1U;
                 prop_value = CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF;
                 cmdc_req_status = CMDC_API_Get_PropertyInt(child_handle[l_index],
                                                            CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT,
                                                            0,
                                                            &num_req_objects,
                                                            &prop_value);

                 num_req_objects = 1U;
                 nb_results = 0U;
                 cmdc_req_status |= CMDC_API_Get_PropertyInt(child_handle[l_index],
                                                             CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_NUM_OF_CONTENTS,
                                                             0,
                                                             &num_req_objects,
                                                             &nb_results);

                 switch(prop_value)
                 {
                    case CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD:
                    query_session->pValid_params[nb_params].data.int_value = (uint32_t)GSA_VIDEO_FORMAT_FLAG_SD;
                    break;

                    case CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD:
                    query_session->pValid_params[nb_params].data.int_value = (uint32_t)GSA_VIDEO_FORMAT_FLAG_HD;
                    break;

                    case CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D:
                    query_session->pValid_params[nb_params].data.int_value = (uint32_t)GSA_VIDEO_FORMAT_FLAG_3D;
                    break;

                    default:
                    query_session->pValid_params[nb_params].data.int_value = (uint32_t)GSA_VIDEO_FORMAT_FLAG_UNDEF;
                    break;
                 }

                 GCPL_DBG_INFO(("CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_OBJECT prop_value 0x%x,noc 0x%x",prop_value,nb_results));
           break;

           case CMDC_API_PROPERTY_FACET_OBJECT_AUDIO_LANGUAGE_FACET_VALUE :
                GCPL_DBG_INFO(("CMDC_API_PROPERTY_FACET_OBJECT_AUDIO_LANGUAGE_FACET_VALUE"));
                 num_req_objects = 1U;
                 cmdc_req_status = CMDC_API_Create_PropertyLang(child_handle[l_index],
                                                                CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE,
                                                                0,
                                                                &num_req_objects,
                                                                &lang_prop_data);

                 num_req_objects = 1U;
                 nb_results = 0U;
                 cmdc_req_status |= CMDC_API_Get_PropertyInt(child_handle[l_index],
                                                             CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_I_NUM_OF_CONTENTS,
                                                             0,
                                                             &num_req_objects,
                                                             &nb_results);

                 if(( pData = GSA_PLUGINMGR_API_GetMemory(GSA_MEM_GSA_SERIALIZED_LOCATOR,
                                                                sizeof(SYSTEMLANG_ISO639)) ) == NULL)
                 {
                     GCPL_DBG_ERROR(("pData allocation failed"));
                 }
                 else
                 {
                     (void)memcpy(pData, &lang_prop_data, sizeof(SYSTEMLANG_ISO639));

                     query_session->pValid_params[nb_params].data.aggr_data.data_len = sizeof(SYSTEMLANG_ISO639);
                     query_session->pValid_params[nb_params].data.aggr_data.pData = pData;
                     /* Any unique number as sort key - Assuming CMDC server returning the audio lang in sorted order */
                     query_session->pValid_params[nb_params].sort_key = nb_params;
                 }

                 GCPL_DBG_INFO(("CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_OBJECT lang_prop_data = 0x%X",lang_prop_data));
           break;

           case CMDC_API_PROPERTY_FACET_OBJECT_BROADCAST_DATETIME_FACET_VALUE:
                GCPL_DBG_INFO(("CMDC_API_PROPERTY_FACET_OBJECT_BROADCAST_DATETIME_FACET_VALUE"));

                num_req_objects = 1U;
                cmdc_req_status = CMDC_API_Create_PropertyString(child_handle[l_index],
                                                                 CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_S_BROADCAST_DATETIME,
                                                                 0,
                                                                 &num_req_objects,
                                                                 &string_prop_data);

                num_req_objects  = 1U;
                nb_results       = 0U;
                cmdc_req_status |= CMDC_API_Get_PropertyInt(child_handle[l_index],
                                                            CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_I_NUM_OF_CONTENTS,
                                                            0,
                                                            &num_req_objects,
                                                            &nb_results);

                if (SYSTEMSTRING_NULL_HANDLE != string_prop_data)
                {
                    status = GSA_CMDC_Plugin_ProcessFacetTime(string_prop_data, &facet_time);

                    if(GSA_CMDC_PLUGIN_STATUS_OK == status)
                    {
                        query_session->pValid_params[nb_params].data.int_value = facet_time.startDateTime;
                    }
                    else
                    {
                        GCPL_DBG_ERROR(("GSA_CMDC_Plugin_ProcessFacetTime failed]"));
                    }

                    SYSTEMSTRING_Destroy(string_prop_data);
                    string_prop_data = SYSTEMSTRING_NULL_HANDLE;
                }

                GCPL_DBG_INFO(("CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_OBJECT prop_value [%u],nb_results [0x%X]",
                               facet_time.startDateTime,nb_results));
           break;

           default:
           break;
        }

        *param = type.paramType;
        GCPL_DBG_INFO(("Param : 0x%x,cmdc_req_status 0x%x",*param,cmdc_req_status));
        if (CMDC_API_STATUS_OK == cmdc_req_status)
        {
            query_session->pValid_params[nb_params].nb_results = nb_results;
            query_session->pValid_params[nb_params].param = *param;
            query_session->pValid_params[nb_params].source_mask = query_session->source_mask;
            nb_params++;
            query_session->num_valid_params = nb_params;
            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
        }
    }

    if (child_handle != NULL)
    {
        GSA_CMDC_Plugin_Free(child_handle);
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return cmdc_plugin_status;
}


/*****************************************************************************
 *
 *  Function Name : GSA_CMDC_Plugin_ProcessCMDCFacetResponse
 *
 *****************************************************************************/
/*!
 * \brief           This function prepares the processing facet response
 *
 * \param[in]       query_session         query session handle
 *
 * \return          GSA_PLUGIN_STATUS              GSA_PLUGIN_STATUS_OK - On success
 *                                          GSA_PLUGIN_STATUS_NOT_OK - On failure
 *
 *****************************************************************************/

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ProcessCMDCFacetResponse(GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session)
{
    GSA_PLUGIN_STATUS           cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS               cmdc_req_status = CMDC_API_STATUS_FAILED;
    uint32_t                    numfacets = 0U,l_index =0U,m_index = 0U;
    CMDC_API_Object_Handle      *facet_obj_hdls =  NULL;
    uint32_t                    num_elements = 0U;
    CMDC_API_Object_Handle      *facet_sub_obj_hdls = NULL;
    uint32_t                    num_of_facet_fields = 0U;
    GSA_PARAM_TYPE              param = GSA_PARAM_TYPE_UNDEF;
    GSA_PLUGIN_SEARCH_STATUS    gsa_status;
    GSA_PLUGIN_PARAM_VALUE_MAP  *pParam_value_map = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ProcessCMDCFacetResponse");

    /* No null check as this is an internal function so having a trusted caller approach */
    query_session->num_valid_params = 0U;
    query_session->pValid_params =  NULL;

    /* First get the number of object count */
    cmdc_req_status = CMDC_API_Get_PropertyCount(query_session->response_info.response_handle,
                                                 CMDC_API_PROPERTY_FACET_OBJECT,
                                                 &numfacets);
    GCPL_DBG_INFO(("numfacets 0x%x", numfacets));

    if ((CMDC_API_STATUS_OK !=cmdc_req_status) || (numfacets == 0U))
    {
        GCPL_DBG_WARN(("No facets available or CMDC client status is not OK"));
    }
    else if ((pParam_value_map =
              (GSA_PLUGIN_PARAM_VALUE_MAP *)GSA_CMDC_Plugin_Malloc
              ((numfacets * query_session->max_results) * sizeof(GSA_PLUGIN_PARAM_VALUE_MAP))) == NULL)
    {
        GCPL_DBG_ERROR(("pParam_value_map Memory allocation failed"));
        cmdc_plugin_status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
    }
    else if ((query_session->pValid_params =
              (GSA_RESULT_PARAM_VALUE *)GSA_CMDC_Plugin_Malloc
              ((query_session->max_results * query_session->nb_params * numfacets) * sizeof(GSA_RESULT_PARAM_VALUE))) == NULL)
    {
        GCPL_DBG_ERROR(("pValid_params Memory allocation failed"));
        cmdc_plugin_status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
    }
    /* Based upon the numfacets allocate that many facet_obj_hdls */
    else if ( NULL == (facet_obj_hdls = (CMDC_API_Object_Handle *)GSA_CMDC_Plugin_Malloc(numfacets * sizeof(CMDC_API_Object_Handle))))
    {
        GCPL_DBG_ERROR(("facet_obj_hdls Memory allocation failed"));
        cmdc_plugin_status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
    }
    else
    {
        /* Now based upon number of facets and the parent facet object handle retrieve each facet object */
        for (l_index = 0U; l_index < numfacets; l_index++)
        {
            /* Now get the child object handle */
            num_elements = 1U;
            cmdc_req_status = CMDC_API_Get_PropertyObject(query_session->response_info.response_handle,
                                                          CMDC_API_PROPERTY_FACET_OBJECT,
                                                          l_index,
                                                          &num_elements,
                                                          &facet_obj_hdls[l_index]);

            GCPL_DBG_INFO(("CMDC_API_PROPERTY_FACET_OBJECT hadle retrieved 0x%x  numfacets:%d",cmdc_req_status,numfacets));

            for (m_index = 0U; m_index < query_session->nb_params; m_index++)
            {
                GSA_CMDC_PLUGIN_FACET_PROPERTY_AND_PARAM_TYPE type;

                memset(&type, 0, sizeof(GSA_CMDC_PLUGIN_FACET_PROPERTY_AND_PARAM_TYPE));

                type.paramType = query_session->pParam_list[m_index];

                switch(query_session->pParam_list[m_index])
                {
                    case GSA_PARAM_TYPE_GENRE:
                    case GSA_PARAM_TYPE_SUB_GENRE:
                        type.act_child_obj_type = CMDC_API_PROPERTY_FACET_OBJECT_GENRE_FACET_VALUE;
                    break;

                    case GSA_PARAM_TYPE_SEARCH_CRITERIA_VIDEO_FORMAT:
                       type.act_child_obj_type = CMDC_API_PROPERTY_FACET_OBJECT_VIDEO_FORMAT_FACET_VALUE;
                    break;

                    case GSA_PARAM_TYPE_PRICE_MIN:
                    case GSA_PARAM_TYPE_PRICE_MAX:
                        type.act_child_obj_type = CMDC_API_PROPERTY_FACET_OBJECT_PRICE_FACET_VALUE;
                    break;

                    case GSA_PARAM_TYPE_PARAM_QUERY_SOURCE:
                         type.act_child_obj_type = CMDC_API_PROPERTY_FACET_OBJECT_SOURCE_FACET_VALUE;
                    break;

                    case GSA_PARAM_TYPE_AUDIO_LANG:
                        type.act_child_obj_type = CMDC_API_PROPERTY_FACET_OBJECT_AUDIO_LANGUAGE_FACET_VALUE;
                    break;

                    case GSA_PARAM_TYPE_START_TIME:
                    case GSA_PARAM_TYPE_END_TIME:
                    case GSA_PARAM_TYPE_TIME_RANGE_START_TIME:
                    case GSA_PARAM_TYPE_TIME_RANGE_END_TIME:
                        type.act_child_obj_type = CMDC_API_PROPERTY_FACET_OBJECT_BROADCAST_DATETIME_FACET_VALUE;
                    break;

                    default:
                         GCPL_DBG_WARN(("Not handle : unknown type : %d\n",query_session->pParam_list[m_index]));
                }

                num_elements = 0U;
                cmdc_req_status = CMDC_API_Get_PropertyCount(facet_obj_hdls[l_index],
                                                             type.act_child_obj_type,
                                                             &num_elements);

                GCPL_DBG_INFO(("num_elements 0x%x", num_elements));
                if (num_elements == 0U)
                {
                    GCPL_DBG_WARN(("No elements found for facet type 0x%x", type.act_child_obj_type));
                }
                else if ((facet_sub_obj_hdls =
                    (CMDC_API_Object_Handle *)GSA_CMDC_Plugin_Malloc(num_elements * sizeof(CMDC_API_Object_Handle))) == NULL)
                {
                    GCPL_DBG_ERROR(("facet_obj_hdls Memory allocation failed"));
                    cmdc_plugin_status = GSA_PLUGIN_STATUS_OUT_OF_MEMORY;
                    break;
                }
                else
                {
                    GCPL_DBG_INFO(("Retrieve actual facets property"));
                    (void)GSA_CMDC_Plugin_ProcessCMDCFacetProperty(query_session,
                                                                   facet_obj_hdls[l_index],
                                                                   &facet_sub_obj_hdls[0],
                                                                   type,
                                                                   num_elements,
                                                                   &param);

                    /* This does not look correct .. need to figure it out how should it work */
                    pParam_value_map[num_of_facet_fields].param = param;
                    pParam_value_map[num_of_facet_fields].nb_values = num_elements;
                    num_of_facet_fields++;

                    if (num_of_facet_fields >= query_session->max_results)
                    {
                        /* breaking out of the loops */
                        m_index = query_session->nb_params;
                        l_index = numfacets;
                    }
                    cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
                }
            }

            /* If we are out of memory then break it anyway*/
            if (cmdc_plugin_status == GSA_PLUGIN_STATUS_OUT_OF_MEMORY)
            {
                break;
            }
         }
    }

    if(GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
    {
        /* Actually speaking sorting is not required because CMDC server gives results already in sorted order */
        GSA_CMDC_Plugin_ListSort(query_session->pValid_params, query_session->num_valid_params);
        gsa_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
    }
    else
    {
        gsa_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
        if (cmdc_plugin_status == GSA_PLUGIN_STATUS_OUT_OF_MEMORY)
        {
            if (pParam_value_map != NULL)
            {
                GSA_CMDC_Plugin_Free(pParam_value_map);
                pParam_value_map =  NULL;
            }

            if (query_session->pValid_params != NULL)
            {
                GSA_CMDC_Plugin_Free(query_session->pValid_params);
                query_session->pValid_params = NULL;
            }

            if (NULL != facet_obj_hdls)
            {
                GSA_CMDC_Plugin_Free(facet_obj_hdls);
                facet_obj_hdls = NULL;
            }
        }
    }

    if(NULL != query_session->param_query_notify_cb)
    {
        GCPL_DBG_INFO(("search notify cb invoked with status 0x%x", gsa_status));
        query_session->param_query_notify_cb(query_session->session_handle,
                                             gsa_status,
                                             pParam_value_map,
                                             num_of_facet_fields,
                                             query_session->user_ctxt);
    }

    if (cmdc_plugin_status == GSA_PLUGIN_STATUS_OK)
    {
        GSA_CMDC_Plugin_Free(pParam_value_map);
        pParam_value_map =  NULL;

        GSA_CMDC_Plugin_Free(facet_obj_hdls);
        facet_obj_hdls = NULL;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
    return(cmdc_plugin_status);
}


static void GSA_CMDC_Plugin_ListSort(GSA_RESULT_PARAM_VALUE *pValid_params, uint32_t nb_params )
{
    /* Sort only if param type is integer */
    if ((pValid_params->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
        (pValid_params->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH))
    {
        GSA_CMDC_Plugin_Qsort((void*)pValid_params,0U,(nb_params-1));
    }
}

static void GSA_CMDC_Plugin_SwapData(uint32_t *data1,uint32_t *data2)
{
   uint32_t temp;
   temp = *data1;
   *data1 = *data2;
   *data2 = temp;
}
static void GSA_CMDC_Plugin_Qsort(void *pValid_params, uint32_t start_index, uint32_t nb_param)
{
    GSA_RESULT_PARAM_VALUE  *paramData = (GSA_RESULT_PARAM_VALUE*)pValid_params;
    uint32_t key= 0U,left= 0U,right =0U,pivot =0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_Qsort");

    if( start_index < nb_param)
    {
          pivot = (start_index + nb_param)/2;

          GSA_CMDC_Plugin_SwapData(&(paramData[start_index].data.int_value),&(paramData[pivot].data.int_value));

          key = paramData[start_index].data.int_value;
          left = start_index+1;
          right = nb_param;

          while(left <= right)
          {
             while((left <= nb_param) && (paramData[left].data.int_value <= key))
                    left++;
             while((right >= start_index) && (paramData[right].data.int_value > key))
                    right--;
             if( left < right)
                    GSA_CMDC_Plugin_SwapData(&(paramData[left].data.int_value),&(paramData[right].data.int_value));
          }
          /* swap two elements*/
          GSA_CMDC_Plugin_SwapData(&(paramData[start_index].data.int_value),&(paramData[right].data.int_value));

          /* recursively sort the lesser list, as long as right is greater than 0 */
          if (right > 0)
          {
            GSA_CMDC_Plugin_Qsort((void*)paramData,start_index,right-1);
          }
          GSA_CMDC_Plugin_Qsort((void*)paramData,right+1,nb_param);
    }
    GCPL_DBG_EXIT(0);
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_isRequestStartIndexInCacheRange
*
*******************************************************************************/
/*!
*  \brief : This function checks whether requested start index falls under cache
*           range. If index falls under range, this function returns response
*           retrieval index and maximum matching elements in forward direction.
*
*  \param[in] resp_info - holds information about cache response
*  \param[in] request_start_indx - start index of the request
*  \param[in] request_end_indx - end index of the request
*  \param[out] matching_resp_elements - maximum elements matched in cache starting
*              from given start index
*  \param[out] resp_retrieval_indx - relative index w.r.t to response start from
*              which results should be retrieved and given
*  \return true - when request start index falls in range
*          false - otherwise
*
*******************************************************************************/
bool GSA_CMDC_Plugin_isRequestStartIndexInCacheRange(GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO *resp_info,
                                                     uint32_t request_start_indx,
                                                     uint32_t request_end_indx,
                                                     uint32_t *matching_resp_elements,
                                                     uint32_t *resp_retrieval_indx)
{
    bool within_range = false;
    uint32_t pseudo_resp_end_indx = 0U;
    uint32_t response_start_indx = 0U;
    uint32_t response_end_indx = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_isRequestStartIndexInCacheRange");
    GCPL_UNUSED_VARIABLE(resp_info);
    GCPL_UNUSED_VARIABLE(request_end_indx);

    if(CMDC_API_INVALID_HANDLE != resp_info->response_handle)
    {

        response_start_indx = resp_info->response_low_index;
        response_end_indx = resp_info->response_high_index;

        /* when results are not carouselled */
        if(false == resp_info->is_results_carouselled)
        {
            if((response_start_indx <= request_start_indx) &&
               (request_start_indx <= response_end_indx))
            {
                within_range = true;
                *matching_resp_elements = (response_end_indx - request_start_indx) + 1U;
                *resp_retrieval_indx = (request_start_indx - response_start_indx);
            }
        }
        else
        {
            pseudo_resp_end_indx = (response_end_indx % resp_info->total_available_results);

            if((response_start_indx <= request_start_indx) &&
               (request_start_indx < resp_info->total_available_results))
            {
                within_range = true;
                *matching_resp_elements = (response_end_indx - request_start_indx) + 1U;
                *resp_retrieval_indx = (request_start_indx - response_start_indx);
            }
            else if(request_start_indx <= pseudo_resp_end_indx)
            {
                within_range = true;
                *matching_resp_elements = (pseudo_resp_end_indx - request_start_indx) + 1U;
                *resp_retrieval_indx = (resp_info->total_available_results - response_start_indx) + request_start_indx;
            }
            else
            {
                GCPL_DBG_INFO(("request start index is not falling under cache-range"));
            }
        }

        GCPL_DBG_INFO(("StartIndx within_range = %d, matching elements = %lu, retrieval index = %lu", within_range,
                                                                                                     *matching_resp_elements,
                                                                                                     *resp_retrieval_indx));
    }

    GCPL_DBG_EXIT(within_range);
    return within_range;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_isRequestEndIndexInCacheRange
*
*******************************************************************************/
/*!
*  \brief : This function checks whether request end index falls under cache
*           range. If index falls under range, this function returns response
*           retrieval index and maximum matching elements in forward direction.
*
*  \param[in] resp_info - holds information about cache response
*  \param[in] request_start_indx - start index of the request
*  \param[in] request_end_indx - end index of the request
*  \param[out] matching_resp_elements - maximum elements matched in cache starting
*              from given start index
*  \param[out] resp_retrieval_indx - relative index w.r.t to response start from
*              which results should be retrieved and given
*  \return true - when request end index falls in range
*          false - otherwise
*
*******************************************************************************/
bool GSA_CMDC_Plugin_isRequestEndIndexInCacheRange(GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO *resp_info,
                                                   uint32_t request_start_indx,
                                                   uint32_t request_end_indx,
                                                   uint32_t *matching_resp_elements,
                                                   uint32_t *resp_retrieval_indx)
{
    bool within_range = false;
    uint32_t pseudo_resp_end_indx = 0U;
    uint32_t response_start_indx = 0U;
    uint32_t response_end_indx = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_isRequestEndIndexInCacheRange");
    GCPL_UNUSED_VARIABLE(request_start_indx);

    if(CMDC_API_INVALID_HANDLE != resp_info->response_handle)
    {
        response_start_indx = resp_info->response_low_index;
        response_end_indx = resp_info->response_high_index;

        /* when request is carouselled, do a modulus so that comparision becomes easy */
        if(request_end_indx >= resp_info->total_available_results)
        {
            request_end_indx = (request_end_indx % (resp_info->total_available_results));
            GCPL_DBG_INFO(("request_end_indx is carouselled so after modulus, value = %lu", request_end_indx));
        }

        /* when results are not carouselled */
        if(false == resp_info->is_results_carouselled)
        {
            if((response_start_indx <= request_end_indx) &&
               (request_end_indx <= response_end_indx))
            {
                within_range = true;
                *matching_resp_elements = (request_end_indx - response_start_indx) + 1U;
                *resp_retrieval_indx = 0U;
            }
        }
        else
        {
            pseudo_resp_end_indx = (response_end_indx % resp_info->total_available_results);

            if((response_start_indx <= request_end_indx) &&
               (request_end_indx < resp_info->total_available_results))
            {
                within_range = true;
                *matching_resp_elements = (request_end_indx - response_start_indx) + 1U;
                *resp_retrieval_indx = 0U;
            }
            else if(request_end_indx <= pseudo_resp_end_indx)
            {
                within_range = true;
                *matching_resp_elements = (resp_info->total_available_results - response_start_indx) + request_end_indx + 1U;
                *resp_retrieval_indx = 0U;
            }
            else
            {
                GCPL_DBG_INFO(("request end index is not falling under cache-range"));
            }
        }

        GCPL_DBG_INFO(("EndIndx within_range = %d, matching elements = %lu, retrieval index = %lu", within_range,
                                                                                                    *matching_resp_elements,
                                                                                                    *resp_retrieval_indx));
    }
    GCPL_DBG_EXIT(within_range);
    return within_range;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetNearestSkipIndex
*
*******************************************************************************/
/*!
*  \brief : This function calculates best possible skipIndex value when requested
*           data doesn't fall in inband cache. As server has a limit on number
*           of elements it can skip, we should arrive at the best possible value.
*
*  \param[in] resp_info - holds information about cache response
*  \param[in] request_start_indx - start index of the request
*  \param[in] request_end_indx - end index of the request
*  \param[in] carousel_mode - false, when application wants results in linear way
*  \param[out] skipIndex - number of contents to skip from current locator.
*  \param[out] skipDirection - direction of the skip (forward/backward)
*  \return
*
*******************************************************************************/
void GSA_CMDC_Plugin_GetNearestSkipIndex(GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO *resp_info,
                                         uint32_t request_start_indx,
                                         uint32_t request_end_indx,
                                         GSA_CAROUSEL_MODE carousel_mode,
                                         int32_t *skipIndex,
                                         uint32_t *skipDirection)
{
    int32_t skip_index1 = 256; /* backward */
    uint32_t skip_direction1 = CMDC_API_PB_FILTER_DIRECTION_UNDEF;
    int32_t skip_index2 = 256; /* forward */
    uint32_t skip_direction2 = CMDC_API_PB_FILTER_DIRECTION_UNDEF;
    uint32_t locator_indx = 0U;
    uint32_t pseudo_resp_end_indx = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetNearestSkipIndex");
    locator_indx = resp_info->response_high_index;

    if(false == resp_info->is_results_carouselled)
    {
        if((locator_indx > request_start_indx) &&
           (locator_indx > request_end_indx))
        {
            GCPL_DBG_INFO(("results non-carouselled, request entirely on left to response"));
            skip_index1 = (int32_t)(locator_indx - request_end_indx);
            skip_direction1 = CMDC_API_PB_FILTER_DIRECTION_BACKWARD;

            if(GSA_CAROUSEL_MODE_ON == carousel_mode)
            {
                skip_index2 = (int32_t)((resp_info->total_available_results - locator_indx) + request_start_indx);
                skip_direction2 = CMDC_API_PB_FILTER_DIRECTION_FORWARD;
            }
        }
        else if((request_start_indx < locator_indx) &&
                (locator_indx < request_end_indx))
        {
            GCPL_DBG_INFO(("results non-carouselled, request overlaps the response"));
            skip_index1 = (int32_t)(locator_indx -request_end_indx);
            skip_direction1 = CMDC_API_PB_FILTER_DIRECTION_BACKWARD;

            skip_index2 = (int32_t)(request_start_indx - locator_indx);
            skip_direction2 = CMDC_API_PB_FILTER_DIRECTION_FORWARD;
        }
        else if((locator_indx < request_start_indx) &&
                (locator_indx < request_end_indx))
        {
            GCPL_DBG_INFO(("results non-carouselled, request entirely on right to response"));
            if(GSA_CAROUSEL_MODE_ON == carousel_mode)
            {
                skip_index1 = (int32_t)(locator_indx + (resp_info->total_available_results - request_end_indx));
                skip_direction1 = CMDC_API_PB_FILTER_DIRECTION_BACKWARD;
            }

            skip_index2 = (int32_t)(request_start_indx - locator_indx);
            skip_direction2 = CMDC_API_PB_FILTER_DIRECTION_FORWARD;
        }
    }
    else
    {
        pseudo_resp_end_indx = (locator_indx % resp_info->total_available_results);

        if((request_start_indx < locator_indx) &&
           (request_end_indx < locator_indx))
        {
            GCPL_DBG_INFO(("results carouselled, request in between the response"));
            skip_index1 = (int32_t)(locator_indx - request_end_indx);
            skip_direction1 = CMDC_API_PB_FILTER_DIRECTION_BACKWARD;

            skip_index2 = (int32_t)(request_start_indx - pseudo_resp_end_indx);
            skip_direction2 = CMDC_API_PB_FILTER_DIRECTION_FORWARD;
        }
        else if((request_start_indx < locator_indx) &&
                (locator_indx < request_end_indx))
        {
            GCPL_DBG_INFO(("results carouselled, request overlaps the response"));
            skip_index1 = (int32_t)(locator_indx - request_end_indx);
            skip_direction1 = CMDC_API_PB_FILTER_DIRECTION_BACKWARD;

            skip_index2 = (int32_t)(request_start_indx - locator_indx);
            skip_direction2 = CMDC_API_PB_FILTER_DIRECTION_FORWARD;
        }
        else
        {
            GCPL_DBG_INFO(("Error, invalid scenario caught when results are carouselled"));
        }
    }

    GCPL_DBG_INFO(("skipIndx1 = %d (backward), skipIndx2 = %d (forward)", skip_index1,
                                                                          skip_index2));

    /* preference is given to forward order as no manipulations reqd when GSA requests */
    if(!((skip_index2 < -255) || (skip_index2 > 255)))
    {
        *skipIndex = skip_index2;
        *skipDirection = skip_direction2;
    }
    else
    {
        *skipIndex = skip_index1;
        *skipDirection = skip_direction1;
        if((skip_index1 < -255) || (skip_index1 > 255))
        {
            GCPL_DBG_ERROR(("Error! Not even one proper skipIndex found"));
            *skipIndex = 256;
            *skipDirection = CMDC_API_PB_FILTER_DIRECTION_UNDEF;
        }
    }

    GCPL_DBG_INFO(("Best suitable skipIndx = %d, direction = %u", *skipIndex, *skipDirection));

    GCPL_DBG_EXIT(0);
    return;
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetTextFacetFilterParams
*
*******************************************************************************/
/*!
*  \brief : This function sets all required filters for incremental suggestion search to CMDC.
*
*  \param[in] operation_criteria  - Criteria for performing operation.
*  \param[in] search_string_field - String field to be compared.
*  \param[in] prefix_match_type   - Search prefix match type read from the config file.
*  \return
*
*******************************************************************************/
static void GSA_CMDC_Plugin_SetTextFacetFilterParams( GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria,
                                                      GSA_SEARCH_STRING_FIELDS search_string_field,
                                                      uint32_t prefix_match_type)
{
    uint32_t int_filter_value = 0U;
    uint32_t facet_filter_value = 0U;
    uint32_t facet_text_value = 0U;
    CMDC_API_Filter_Info_t   filter_params;
    bool iterator_flag = false;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetTextFacetFilterParams");

    do
    {
        if( (NULL == operation_criteria) ||
            (GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION != operation_criteria->operation_type) ||
            (NULL == operation_criteria->cmdc_retrv_type) ||
            (CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST != *(operation_criteria->cmdc_retrv_type)))
        {
            GCPL_DBG_ERROR(("Invalid Params..."));
            break;
        }

        if(0U == search_string_field)
        {
            GCPL_DBG_ERROR(("string field is invalid"));
            break;
        }

        if( (CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF < prefix_match_type) &&
                 (CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_LAST > prefix_match_type) )
        {
            /* Any word match search prefix match type will be used by default
               and can be overriden if GSA param type is set */
            int_filter_value = prefix_match_type;

            filter_params.filter_param_id = CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE;
            filter_params.num_of_values = 1U;
            filter_params.value.int_value = &int_filter_value;
            CMDC_API_Set_FilterParams(operation_criteria->request_handle, 1U, &filter_params);
        }
        else
        {
            GCPL_DBG_ERROR(("Invalid search criterion type, cannot set the filter for prefix match type"));
        }

        if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(search_string_field, (uint32_t)GSA_SEARCH_STRING_FIELD_ALL))
        {
            facet_filter_value = CMDC_API_PB_FACET_TEXT_TYPE_ALL;
        }
        else
        {
            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(search_string_field, (uint32_t)GSA_SEARCH_STRING_FIELD_RESULT_NAME))
            {
                facet_filter_value |= CMDC_API_PB_FACET_TEXT_TYPE_TITLE;
            }
            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(search_string_field, (uint32_t)GSA_SEARCH_STRING_FIELD_KEYWORD))
            {
                facet_filter_value |= CMDC_API_PB_FACET_TEXT_TYPE_KEYWORD;
            }
            if (GSA_CMDC_PLUGIN_CHECK_BIT_SET(search_string_field, (uint32_t)GSA_SEARCH_STRING_FIELD_CREDIT))
            {
                facet_filter_value |= CMDC_API_PB_FACET_TEXT_TYPE_CAST;
            }
        }

        GCPL_DBG_INFO(("facet_filter_value %d", facet_filter_value));

        if(0U != facet_filter_value)
        {
            facet_text_value = CMDC_API_PB_CONTENT_FACET_TEXT;

            filter_params.filter_param_id = CMDC_API_FILTER_I_FACET_TYPE;
            filter_params.num_of_values = 1U;
            filter_params.value.int_value = &facet_text_value;
            CMDC_API_Set_FilterParams(operation_criteria->request_handle, 1U, &filter_params);

            filter_params.filter_param_id = CMDC_API_FILTER_I_FACET_TEXT;
            filter_params.num_of_values = 1U;
            filter_params.value.int_value = &facet_filter_value;
            CMDC_API_Set_FilterParams(operation_criteria->request_handle, 1U, &filter_params);
        }
    }while(iterator_flag);

    GCPL_DBG_INFO(("search_string_field %d", search_string_field));

    GCPL_DBG_EXIT(0);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetReqIdByACType
*
******************************************************************************/
/*!
*  \brief
*  This function will give the request id based on the autocomplete type.
*  \param[in]   autocomplete_type         Autocomplete type.
*  \return    retrieval type for filling the request id.
******************************************************************************/
CMDC_API_Retrieval_Type_t GSA_CMDC_Plugin_GetReqIdByACType(GSA_AUTOCOMPLETE_TYPE autocomplete_type)
{
    CMDC_API_Retrieval_Type_t reqId;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetReqIdByACType");

    switch(autocomplete_type)
    {
        /* Set request configuration retrieval type as content list
           for content incremental search and may be updated
           while parsing filter criteria */
        case GSA_AUTOCOMPLETE_TYPE_INCREMENTAL:
            reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
        break;

        case GSA_AUTOCOMPLETE_TYPE_MULTIWORD:
            reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION;
        break;

        case GSA_AUTOCOMPLETE_TYPE_LABELED_SUGGESTION:
            reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION;
        break;

        default:
            reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION;
        break;
    }

    GCPL_DBG_EXIT(reqId);
    return(reqId);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_PLUGIN_AC_GetNextCharSetHandle
*
******************************************************************************/
/*!
*  \brief
*  This function will give the next char set string handle.
*  \param[in]   suggestion_handle         Autocomplete suggestion handle.
*  \param[in]   lang_handle               Autocomplete search string language handle.
*  \param[out]  next_char_set             Next char set string handle.
*  \param[out]  num_of_available_letters  Number of available letters for which the string handle should be returned.
*  \return    GSA_CMDC_PLUGIN_INT_STATUS
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_PLUGIN_AC_GetNextCharSetHandle(CMDC_API_Object_Handle suggestion_handle,
                                                                   GSA_SYSTEMLANG_ISO639_HANDLE lang_handle,
                                                                   GSA_SYSTEM_STRING *next_char_set,
                                                                   uint32_t *num_of_available_letters)
{
    SYSTEMSTRING_Handle                 *stringHandle         = NULL;           /*!< @brief Array of letters. */
    uint8_t                             *string_buffer        = NULL;
    uint32_t                             string_buffer_length = 0U;
    uint32_t                             l_index              = 0U;
    GSA_CMDC_PLUGIN_INT_STATUS int_status                     = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS cmdc_req_status                             = CMDC_API_STATUS_FAILED;
    uint32_t                             bytelength;

    GCPL_DBG_ENTER("GSA_CMDC_PLUGIN_AC_GetNextCharSetHandle");

    cmdc_req_status = CMDC_API_Get_PropertyCount(suggestion_handle,
                                                 CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS,
                                                 num_of_available_letters);

    GCPL_DBG_INFO(("Number of suggested available letters %d\n", *num_of_available_letters));

    if (CMDC_API_STATUS_OK == cmdc_req_status)
    {
        /* ULive01098025 : Getting a zero next possible letters is not really an error condition */
        if (0U == *num_of_available_letters)
        {
            int_status = GSA_CMDC_PLUGIN_STATUS_OK;
        }
        /*Allocating memory for string handles based on available letters*/
        else if(NULL == (stringHandle = (SYSTEMSTRING_Handle*)GSA_CMDC_Plugin_Malloc(*num_of_available_letters * sizeof(SYSTEMSTRING_Handle))) )
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_Malloc Failed, failed to allocate memory for stringHandle\n"));
        }
        else if( CMDC_API_Create_PropertyString(suggestion_handle,
                                                CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS,
                                                0U,
                                                num_of_available_letters,
                                                stringHandle) != CMDC_API_STATUS_OK )
        {
            GCPL_DBG_ERROR(("Unable to retrieve next possible char sets handles are failed from CMDC\n"));
        }
        else
        {
            int_status = GSA_CMDC_PLUGIN_STATUS_OK;

            for (l_index = 0U; l_index < *num_of_available_letters; l_index++)
            {
               bytelength = 0U;

               /* We need to extract bytelength from each of the systemstring handles,
                  so that multibyte characters are also handled correctly */
               if( SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(stringHandle[l_index],
                                                                        SYSTEMSTRING_ENCODING_UNCHANGED,
                                                                        &bytelength) )
               {
                   string_buffer_length += bytelength;
               }
               else
               {
                   GCPL_DBG_ERROR(("Unable to retrieve bytelength for the systemstring handle[%d] = 0x%X\n", l_index, stringHandle[l_index]));
                   int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                   break;
               }
            }
        }

        if((string_buffer_length == 0U) || (GSA_CMDC_PLUGIN_STATUS_OK != int_status))
        {
           GCPL_DBG_ERROR(("An error occured. Cannot go ahead with allocating memory for string_buffer"));
        }
        /* Allocating a memory for buffer based on available letters and buffer
        length which is going to fill using the system function */
        else if( NULL == (string_buffer = (uint8_t*)GSA_CMDC_Plugin_Malloc(string_buffer_length)) )
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_Malloc() Failed, failed to allocate memory for string_buffer"));
        }
        else
        {
            int_status = GSA_CMDC_PLUGIN_STATUS_OK;
            bytelength = 0U;

            for (l_index = 0U; l_index < *num_of_available_letters; l_index++)
            {
                if (SYSTEMSTRING_GetBytes(stringHandle[l_index],
                                              SYSTEMSTRING_ENCODING_UNCHANGED,
                                              GSA_CMDC_PLUGIN_MAX_BYTES_PER_CHAR,
                                              &string_buffer_length,
                                              &string_buffer[bytelength]) != SYSTEMSTRING_STATUS_OK)
                {
                    GCPL_DBG_ERROR(("SYSTEMSTRING_GetBytes() Failed"));
                    int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    bytelength += string_buffer_length;
                }
            }

            if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
            {
               if (SYSTEMSTRING_Create(string_buffer,
                                   (uint8_t)bytelength,
                                   SYSTEMSTRING_ENCODING_UTF8,
                                   lang_handle,
                                   true,
                                   next_char_set) != SYSTEMSTRING_STATUS_OK)
               {
                   GCPL_DBG_ERROR(("SYSTEMSTRING_Create() Failed"));
                   int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
               }
               else if(SYSTEMSTRING_NULL_HANDLE == *next_char_set)
               {
                   GCPL_DBG_ERROR(("Not able to get the next char set handle\n"));
                   int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
               }
               else
               {
                   GCPL_DBG_INFO(("Received the next char set handle from the systemstring: next_char_set 0x%X\n",*next_char_set));
               }
            }
        }

        /* Destroying the systemstrings and Freeing the allocated string handle memory */
        if(NULL != stringHandle)
        {
            for (l_index = 0U; l_index < *num_of_available_letters; l_index++)
            {
                (void)SYSTEMSTRING_Destroy(stringHandle[l_index]);
            }
            GSA_CMDC_Plugin_Free(stringHandle);
        }
        if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
        {
            *num_of_available_letters = 0U;
        }
        /* Freeing the allocated debug buffer memory */
        if(NULL != string_buffer)
        {
            GSA_CMDC_Plugin_Free(string_buffer);
        }
    }
    else
    {
        GCPL_DBG_ERROR((" Unable to retrieve number of letter from CMDC status  0x%x", cmdc_req_status));
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}

/*****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_DestroyArrOfSysLocators
*
******************************************************************************/
/*!
*  \brief           This function will destroy array of system locators.
*
*  \param[in]       p_locator_handles - Reference to system locator handles
*  \param[in]       nb_handles - number of system loctor handles in the reference
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM - if invalid param given
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_DestroyArrOfSysLocators(SYSTEMLOCATOR_Handle *p_locator_handles,
                                                                          uint32_t   nb_handles)
{
    GSA_CMDC_PLUGIN_INT_STATUS  int_status = GSA_CMDC_PLUGIN_STATUS_OK;
    uint32_t                    id_index = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetContentIdentifierFilters");

    if((NULL != p_locator_handles) &&
       (GSA_CMDC_PLUGIN_INVALID_NUM_INDENTIFIERS != nb_handles))
    {
        for(id_index = 0U; id_index < nb_handles; ++id_index)
        {
            if( (SYSTEMLOCATOR_ILLEGAL_HANDLE != p_locator_handles[id_index]) &&
                (SYSTEMLOCATOR_NULL_HANDLE != p_locator_handles[id_index]))
            {
                (void)SYSTEMLOCATOR_Delete(p_locator_handles[id_index]);
                p_locator_handles[id_index] = SYSTEMLOCATOR_NULL_HANDLE;
            }
        }
    }
    else
    {
        GCPL_DBG_ERROR(("Invalid param loc_hand:0x%X",p_locator_handles));
        int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}

/*****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateSysLocFromStr
*
******************************************************************************/
/*!
*  \brief           This function will create system locator using given string
*
*  \param[in]       property_id - It can be CRID,IMI,CDS_ID,PRODUCT_ID,MEDIA_URI...
*  \param[in]       loc_type - system locator type(VOD,CAROUSEL,SERVICE,URI...)
*  \param[in]       protocol_type - protcol type of System locator.
*  \param[in]       prop_str - This is the plain string and which will be encapsulated with
*                              content identifier
*  \param[Out]      p_sys_handle - system locator handle will be generated and returned.
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM - if invalid param given by user
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if failed to create system locator
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_CreateSysLocFromStr(SYSTEMLOCATOR_Propid property_id,
                                                               SYSTEMLOCATOR_Type loc_type,
                                                               SYSTEMLOCATOR_Protocol protocol_type,
                                                               uint8_t *prop_str,
                                                               SYSTEMLOCATOR_Handle *p_sys_handle)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle sys_loc_hdl = SYSTEMLOCATOR_NULL_HANDLE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateSysLocFromStr");

    if((NULL == prop_str) || (NULL == p_sys_handle))
    {
        GCPL_DBG_ERROR(("Invalid parameter passed"));
        int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
    }
    else if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(protocol_type,
                                                                 loc_type,
                                                                 &sys_loc_hdl))
    {
        GCPL_DBG_ERROR(("Failed to create system locator"));
    }
    else if((SYSTEMLOCATOR_ILLEGAL_HANDLE == sys_loc_hdl) ||
            (SYSTEMLOCATOR_NULL_HANDLE == sys_loc_hdl))
    {
        GCPL_DBG_ERROR(("Invalid system locator handle"));
    }
    else if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty(sys_loc_hdl,
                                                                       property_id,
                                                                       prop_str))
    {


        GCPL_DBG_ERROR(("Failed to set string property to locator"));
        (void)SYSTEMLOCATOR_Delete(sys_loc_hdl);
    }
    else
    {
        *p_sys_handle = sys_loc_hdl;
        int_status = GSA_CMDC_PLUGIN_STATUS_OK;
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}

/*****************************************************************************
*
*  Function Name : GSA_CMDC_PLUGIN_SetClassificationIDFilter
*
******************************************************************************/
/*!
*  \brief           This function will set CMDC Classification id filter by
*                   making use of GSA classification id param.
*
*  \param[in]       aggr_param_bag - Reference to param bag parameter structure.
*  \param[in]       request_handle - Handle of CMDC request.
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if successful
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if failure
*                   GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM - if invalid params
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_PLUGIN_SetClassificationIDFilter(GSA_PARAMETER_BAG_PARAMETER *aggr_param_bag,
                                                                            CMDC_API_Request_Handle request_handle)
{
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle system_loc_value = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t filter_params;
    uint8_t *p_str_info = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_PLUGIN_SetClassificationIDFilter");

    if(NULL == aggr_param_bag)
    {
        int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
        GCPL_DBG_ERROR(("Invalid params"));
    }
    else if(NULL == (p_str_info = (uint8_t *)GSA_CMDC_Plugin_Malloc(GSA_CMDC_PLUGIN_MAX_STRING_LEN)))
    {
        GCPL_DBG_ERROR(("Failed to allocate string memory"));
    }
    else
    {
        sprintf((char *)p_str_info ,"%u", aggr_param_bag->data.int_value);

        GCPL_DBG_INFO(("classification id  %u",aggr_param_bag->data.int_value));

        if(GSA_CMDC_PLUGIN_STATUS_OK != GSA_CMDC_Plugin_CreateSysLocFromStr(SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                                            SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                                                            SYSTEMLOCATOR_PROTOCOL_TVA,
                                                                            p_str_info,
                                                                            &system_loc_value))
        {
            GCPL_DBG_ERROR(("Failed to Create system locator"));
        }
        else
        {
            filter_params.filter_param_id = CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID;
            filter_params.num_of_values = 1U;
            filter_params.value.sysloc_handle = &system_loc_value;
            cmdc_api_status = CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params);

            if(CMDC_API_STATUS_OK != cmdc_api_status)
            {
                GCPL_DBG_ERROR(("Failed to set class id filter - status 0x%x", cmdc_api_status));
            }
            else
            {
                int_status = GSA_CMDC_PLUGIN_STATUS_OK;
            }
        }

        if((SYSTEMLOCATOR_NULL_HANDLE != system_loc_value) &&
           (SYSTEMLOCATOR_ILLEGAL_HANDLE != system_loc_value))
        {
            (void)SYSTEMLOCATOR_Delete(system_loc_value);
        }

        GSA_CMDC_Plugin_Free((void *)p_str_info);
    }

    GCPL_DBG_EXIT(int_status);
    return(int_status);
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ConvertGSARecommendTypeToCMDCType
*
*******************************************************************************/
/*!
*  \brief : This function converts GSA Recommendation type to CMDC recommendation
*           type.
*
*  \param[in] GSA_RECOMMENDATION_TYPE - GSA recommendation type enum
*  \param[out] None
*  \return CMDC_API_Retrieval_Type_t - CMDC-C recommendation type enum
*
*******************************************************************************/
static CMDC_API_Retrieval_Type_t GSA_CMDC_Plugin_ConvertGSARecommendTypeToCMDCType(GSA_RECOMMENDATION_TYPE gsa_type)
{
    CMDC_API_Retrieval_Type_t cmdc_retrv_type = CMDC_API_RETRIEVAL_TYPE_UNDEF;

    switch(gsa_type)
    {
        case GSA_RECOMMENDATION_TYPE_CONTENT_BY_PREFERENCE:
        cmdc_retrv_type = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE;
        break;

        case GSA_RECOMMENDATION_TYPE_CONTENT_BY_CONTEXT:
        cmdc_retrv_type = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT;
        break;

        case GSA_RECOMMENDATION_TYPE_KV_CONTENT_BY_CONTEXT:
        cmdc_retrv_type = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT;
        break;

        case GSA_RECOMMENDATION_TYPE_KV_CONTENT_BY_PREFERENCE:
        cmdc_retrv_type = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE;
        break;

        case GSA_RECOMMENDATION_TYPE_KV_CONTENT_BY_RELATED_CONTENT:
        cmdc_retrv_type = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT;
        break;

        default:
        cmdc_retrv_type = CMDC_API_RETRIEVAL_TYPE_UNDEF;
        break;
    }

    return cmdc_retrv_type;
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_UpdateResponseIndices
*
*******************************************************************************/
/*!
*  \brief           This function updates information about the response that
*                   currently Plugin is holding (with CMDC client). This information
*                   includes starting index of the response, end indx, total available
*                   resutls, locator string, and indx of the locator (for further navigations).
*
*  \param[in]       num_results - number of results acquired
*                   total_results_available - total results matching given search criteria
*                   locator_str - locator string handle
*                   resp_hndl - response handle given by CMDC-C
*                   retrieve_info - info about data Plugin requested to CMDC-C
*
*  \param[in-out]   resp_info - updates the response datastructures
*
*  \return          void
*
*  \TODO            This function can be enhanced to given the CMDC response
*                   handle it internally gets required content-object handle,
*                   locator-string and updates the datastructures accordingly.
*******************************************************************************/
void GSA_CMDC_Plugin_UpdateResponseIndices(uint32_t num_results,
                                           uint32_t total_results_available,
                                           SYSTEMSTRING_Handle locator_str,
                                           CMDC_API_Object_Handle resp_hndl,
                                           GSA_CMDC_PLUGIN_RETRIEVE_INFO *retrieve_info,
                                           GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO *resp_info)
{
    GCPL_DBG_ENTER("GSA_CMDC_Plugin_UpdateResponseIndices");

    resp_info->response_handle = resp_hndl;
    resp_info->total_available_results = total_results_available;

    if(CMDC_API_PB_FILTER_DIRECTION_FORWARD == retrieve_info->req_direction)
    {
        resp_info->response_low_index = retrieve_info->requested_indx;
        resp_info->response_high_index = (resp_info->response_low_index + num_results) - 1U;
        resp_info->is_forward_order = true;

        /* check if results are wrapped in forward direction */
        if(resp_info->response_high_index >= resp_info->total_available_results)
        {
            GCPL_DBG_INFO(("Results are carouselled in forward direction"));
            resp_info->is_results_carouselled = true;
        }
        else
        {
            GCPL_DBG_INFO(("Results are not carouselled in any direction"));
            resp_info->is_results_carouselled = false;
        }
    }
    else /* CMDC response results will be in reverse order */
    {
        resp_info->is_forward_order = false;

        if(retrieve_info->requested_indx + 1 < num_results)
        {
            GCPL_DBG_INFO(("Results are carouselled in backward direction"));
            resp_info->is_results_carouselled = true;
            resp_info->response_low_index = (resp_info->total_available_results + retrieve_info->requested_indx + 1) - num_results;
            resp_info->response_high_index = resp_info->response_low_index + num_results - 1;
        }
        else
        {
            GCPL_DBG_INFO(("Results are not carouselled in any direction"));
            resp_info->is_results_carouselled = false;
            resp_info->response_high_index = retrieve_info->requested_indx;
            resp_info->response_low_index = (resp_info->response_high_index - num_results) + 1;
        }
    }

    /* delete previous locator ifany */
    if(SYSTEMSTRING_NULL_HANDLE != resp_info->result_locator)
    {
        SYSTEMSTRING_Destroy(resp_info->result_locator);
        resp_info->result_locator = SYSTEMSTRING_NULL_HANDLE;
    }
    resp_info->result_locator = locator_str;

    GCPL_DBG_INFO(("response_low_index = %lu, response_high_index = %lu",
                            resp_info->response_low_index,
                            resp_info->response_high_index));

    GCPL_DBG_EXIT(0);
    return;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetAvailabilityStatus
*
******************************************************************************/
/*!
*  \brief
*  This function sets the availability status.
*
*  \return
*
******************************************************************************/
void GSA_CMDC_Plugin_SetAvailabilityStatus(CMDC_API_AvailabilityStatus_t availability_status)
{
    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetAvailabilityStatus");

    GSA_CMDC_Plugin_MutexLock();
    f_availability_status = availability_status;
    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(0);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetAvailabilityStatus
*
******************************************************************************/
/*!
*  \brief
*  This function returns the current availability status.
*
*  \return availability_status
*
******************************************************************************/
CMDC_API_AvailabilityStatus_t GSA_CMDC_Plugin_GetAvailabilityStatus(void)
{
    CMDC_API_AvailabilityStatus_t availability_status = CMDC_API_AVAILABLE;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetAvailabilityStatus");

    GSA_CMDC_Plugin_MutexLock();
    availability_status = f_availability_status;
    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(availability_status);
    return availability_status;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetClassificationKeyFilters
*
******************************************************************************/
/*!
*  \brief           This function will set the list of classification keys to CMDC.
*
*  \param[in]       p_gsa_classification_keys - Reference to the list of classification keys.
*  \param[in]       p_operation_criteria - Criteria for performing operation.
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if failure
*                   GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM - Wrong param passed by caller
*                   GSA_CMDC_PLUGIN_STATUS_FAILED - if set operation is not successful.
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetClassificationKeyFilters(
                                                GSA_CLASSIFICATION_KEY_LIST *p_gsa_classification_keys,
                                                GSA_CMDC_PLUGIN_OPERATION_CRITERIA *p_operation_criteria)
{
    CMDC_API_Filter_Info_t   filter_params;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS cmdc_api_status         = CMDC_API_STATUS_FAILED;
    uint32_t l_index = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetClassificationKeyFilters");

    if((NULL != p_operation_criteria) &&
       (NULL != p_gsa_classification_keys) &&
       (GSA_CMDC_PLUGIN_INVALID_NUM_CLASSIFICATION_KEYS != p_gsa_classification_keys->num_of_classification_keys) &&
       (NULL != p_gsa_classification_keys->classification_key_list))
    {
        filter_params.num_of_values = 0;
        filter_params.filter_param_id = CMDC_API_FILTER_S_CLASSIFICATION_KEY;

        if(NULL != (filter_params.value.str_handle = (SYSTEMSTRING_Handle *)
                GSA_CMDC_Plugin_Malloc(sizeof(GSA_SYSTEM_STRING) * p_gsa_classification_keys->num_of_classification_keys)))
        {
            for(l_index = 0U; l_index < p_gsa_classification_keys->num_of_classification_keys; ++l_index)
            {
                if(GSA_STRING_TYPE_SYSTEM_STRING == p_gsa_classification_keys->classification_key_list[l_index].string_type)
                {
                    filter_params.value.str_handle[filter_params.num_of_values] =
                            (p_gsa_classification_keys->classification_key_list[l_index].string.system_string);
                    (filter_params.num_of_values)++;
                }
                else
                {
                    GCPL_DBG_ERROR(("Invalid parameter passed for index %d !!!..", l_index));
                    int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
                    break;
                }
            }

            /* Setting list of classification keys to CMDC-C. */
            if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
            {
                cmdc_api_status = CMDC_API_Set_FilterParams(p_operation_criteria->request_handle, 1U, &filter_params);
                if(CMDC_API_STATUS_OK != cmdc_api_status)
                {
                    GCPL_DBG_ERROR(("Failed to set class key filter - status 0x%x", cmdc_api_status));
                    int_status = GSA_CMDC_PLUGIN_STATUS_FAILED;
                }
            }

            GSA_CMDC_Plugin_Free((void *)filter_params.value.str_handle);
        }
        else
        {
            GCPL_DBG_ERROR(("Failed to allocate string memory"));
        }
    }
    else
    {
        GCPL_DBG_ERROR(("Invalid parameter passed"));
        int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
    }

    GCPL_DBG_INFO(("int_status %d", int_status));

    GCPL_DBG_EXIT(int_status);
    return (int_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetIsPurchasableFilter
*
******************************************************************************/
/*!
*  \brief           This function will set the flag determining if the purchasable
*                   option is set by caller or not. If it is set, server responds
*                   with assets having valid purchase offers.
*                   If it is not set, server responds with all assets irrespective
*                   of the purchase offers are valid or expired.
*
*  \param[in]       request_handle - Client's request handle.
*  \param[in]       int_filter_value - Flag to determine if filter is set or not.
*
*  \return          void
*
******************************************************************************/
static void GSA_CMDC_Plugin_SetIsPurchasableFilter(CMDC_API_Request_Handle request_handle,
                                                        uint32_t int_filter_value)
{
    CMDC_API_Filter_Info_t   filter_params;
    CMDC_API_Boolean_Type_t bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
    SYSTEM_STATUS            cmdc_api_status  = CMDC_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetIsPurchasableFilter");

    /* set ispurchasable both when true/ false. */
    if (GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE != int_filter_value)
    {
        if ( true == (bool)int_filter_value )
        {
            bool_filter_value = CMDC_API_BOOLEAN_TRUE;
        }
        else if( false == (bool)int_filter_value )
        {
            bool_filter_value = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            GCPL_DBG_ERROR(("Invalid parameter passed"));
        }
    }

    if(CMDC_API_BOOLEAN_UNDEF != bool_filter_value)
    {
        filter_params.filter_param_id = CMDC_API_FILTER_B_IS_PURCHASABLE;
        filter_params.num_of_values = 1U;
        filter_params.value.bool_value = &bool_filter_value;
        cmdc_api_status = CMDC_API_Set_FilterParams(request_handle,
                                                      1U,
                                                      &filter_params);
        if(CMDC_API_STATUS_OK != cmdc_api_status)
        {
            GCPL_DBG_ERROR(("Failed to set ispurchasable filter - status 0x%x", cmdc_api_status));
        }
    }

    GCPL_DBG_INFO(("cmdc_api_status %d", cmdc_api_status));

    GCPL_DBG_EXIT(0);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetHasParentGroupFilter
*
******************************************************************************/
/*!
*  \brief           This function will set the flag determining if the has parent group
*                   option is set by caller or not.
*
*  \param[in]       request_handle - Client's request handle.
*  \param[in]       int_filter_value - Flag to determine if filter is set or not.
*
*  \return          void
*
******************************************************************************/
static void GSA_CMDC_Plugin_SetHasParentGroupFilter(CMDC_API_Request_Handle request_handle,
                                                        uint32_t int_filter_value)
{
    CMDC_API_Filter_Info_t   filter_params;
    CMDC_API_Boolean_Type_t bool_filter_value = CMDC_API_BOOLEAN_UNDEF;
    SYSTEM_STATUS            cmdc_api_status  = CMDC_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetHasParentGroupFilter");

    if (GSA_CMDC_PLUGIN_INVALID_INT_FILTER_VALUE != int_filter_value)
    {
        if ( true == (bool)int_filter_value )
        {
            bool_filter_value = CMDC_API_BOOLEAN_TRUE;
        }
        else if( false == (bool)int_filter_value )
        {
            bool_filter_value = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            GCPL_DBG_ERROR(("Invalid parameter passed"));
        }
    }

    if(CMDC_API_BOOLEAN_UNDEF != bool_filter_value)
    {
        filter_params.filter_param_id = CMDC_API_FILTER_B_HAS_PARENT_GROUP;
        filter_params.num_of_values = 1U;
        filter_params.value.bool_value = &bool_filter_value;
        cmdc_api_status = CMDC_API_Set_FilterParams(request_handle,
                                                      1U,
                                                      &filter_params);
        if(CMDC_API_STATUS_OK != cmdc_api_status)
        {
            GCPL_DBG_ERROR(("Failed to set hasParentGroup filter - status 0x%x", cmdc_api_status));
        }
    }

    GCPL_DBG_INFO(("cmdc_api_status %d", cmdc_api_status));

    GCPL_DBG_EXIT(0);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetServiceIDFilters
*
******************************************************************************/
/*!
*  \brief           This function will set the list of service id's of the catch up events.
*
*  \param[in]    p_gsa_service_id_list - Reference to the list of service id's.
*  \param[in]    p_operation_criteria - Criteria for performing operation.
*
*  \return        GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if failure
*                   GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM - Wrong param passed by caller
*                   GSA_CMDC_PLUGIN_STATUS_FAILED - if set operation is not successful.
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetServiceIDFilters(
                                                GSA_SERVICE_ID_LOCATOR_LIST *p_gsa_service_id_list,
                                                GSA_CMDC_PLUGIN_OPERATION_CRITERIA *p_operation_criteria)
{
    CMDC_API_Filter_Info_t   filter_params;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS cmdc_api_status         = CMDC_API_STATUS_FAILED;
    uint32_t l_index = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetServiceIDFilters");

    if((NULL != p_operation_criteria) &&
       (NULL != p_gsa_service_id_list) &&
       (GSA_CMDC_PLUGIN_INVALID_NUM_SERVICE_ID != p_gsa_service_id_list->num_service_ids) &&
       (NULL != p_gsa_service_id_list->service_id_list))
    {
        filter_params.num_of_values = 0;
        filter_params.filter_param_id = CMDC_API_FILTER_SYSLOC_SERVICE_LIST;
        filter_params.value.sysloc_handle = (SYSTEMLOCATOR_Handle *)
                            GSA_CMDC_Plugin_Malloc(sizeof(GSA_SYSTEM_LOCATOR) * p_gsa_service_id_list->num_service_ids);

        if(NULL != filter_params.value.sysloc_handle)
        {
            for(l_index = 0U; l_index < p_gsa_service_id_list->num_service_ids; ++l_index)
            {
                if(GSA_LOCATOR_TYPE_SYSTEM_LOCATOR == p_gsa_service_id_list->service_id_list[l_index].type)
                {
                    filter_params.value.sysloc_handle[filter_params.num_of_values] =
                            (p_gsa_service_id_list->service_id_list[l_index].locator.locator_handle);
                    (filter_params.num_of_values)++;
                }
                else
                {
                    GCPL_DBG_ERROR(("Invalid parameter passed for index %d !!!..", l_index));
                    int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
                    break;
                }
            }

            /* Setting list of service ID's to CMDC-C. */
            if(GSA_CMDC_PLUGIN_STATUS_OK == int_status)
            {
                cmdc_api_status = CMDC_API_Set_FilterParams(p_operation_criteria->request_handle, 1U, &filter_params);
                if(CMDC_API_STATUS_OK != cmdc_api_status)
                {
                    GCPL_DBG_ERROR(("Failed to set service locator filter - status 0x%x", cmdc_api_status));
                    int_status = GSA_CMDC_PLUGIN_STATUS_FAILED;
                }
            }

            GSA_CMDC_Plugin_Free((void *)filter_params.value.sysloc_handle);
        }
        else
        {
            GCPL_DBG_ERROR(("Failed to allocate locator memory"));
        }
    }
    else
    {
        GCPL_DBG_ERROR(("Invalid parameter passed"));
        int_status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
    }

    GCPL_DBG_INFO(("int_status %d", int_status));

    GCPL_DBG_EXIT(int_status);
    return (int_status);
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_RtrvSearchResultsNotify
*
*******************************************************************************/
/*!
*  \brief    Async retrieval behaviour : Notifies retrieval results to GSA
*            Sync retrieval behaviour  : Releases sync semaphore
*
*  \param[in]   GSA_CMDC_PLUGIN_SEARCH_SESSION search_session : search session details
*  \param[out]  None
*  \return      GSA_PLUGIN_STATUS_NOT_OK : Failure
*               GSA_PLUGIN_STATUS_OK     : Success
*
*******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_RtrvSearchResultsNotify(GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGIN_RETRIEVAL_STATUS plugin_retrieval_status = GSA_PLUGIN_RETRIEVAL_STATUS_FAILED;
    GSA_PLUGIN_RETRIEVAL_RESULT_PARAM retrieval_result_param;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RtrvSearchResultsNotify");

    if(NULL == search_session)
    {
        /* NULL input */
        GCPL_DBG_ERROR(("search_session is Null"));
    }
    else if(GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC == search_session->retrieval_behaviour)
    {
        /* Async retrieval behaviour.
         * Call the callback function with retrieval status and retrieval results
         */
        if(NULL != search_session->retrieval_notify_cb)
        {
            GCPL_DBG_INFO(("Async retrieval_status = %lu, num_results = %lu",
                                    search_session->retrieval_status,
                                    search_session->retrieved_num_results));

            if(GSA_CMDC_PLUGIN_RETRIEVAL_STATE_SUCCESS == search_session->retrieval_status)
            {
                plugin_retrieval_status = GSA_PLUGIN_RETRIEVAL_STATUS_COMPLETED;
            }
            /* Reset the session retrieval status */
            search_session->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_INVALID;

            retrieval_result_param.retrieval_status     = plugin_retrieval_status;
            retrieval_result_param.num_elems            = search_session->retrieved_num_results;
            retrieval_result_param.output_result_list   = search_session->result_dlist;

            cmdc_plugin_status = search_session->retrieval_notify_cb(search_session->session_handle,
                                                                     retrieval_result_param,
                                                                     search_session->retrieval_gsa_user_ctx);
        }
    }
    else if(GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC == search_session->retrieval_behaviour)
    {
        /* Sync retrieval behaviour.
         * GSA thread is pending on f_gsa_cmdc_plugin_sync_sem semaphore. Relase this semaphore
         */

        GCPL_DBG_INFO(("Sync retrieval_status = %lu, num_results = %lu",
                                search_session->retrieval_status,
                                search_session->retrieved_num_results));
        GSA_CMDC_Plugin_SyncSemPost();
        cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
    }
    else
    {
        /* Invalid retrieval behaviour. */
        GCPL_DBG_ERROR(("Invalid retrieval behaviour = %d", search_session->retrieval_behaviour));
        cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);

    return cmdc_plugin_status;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CalculateRelevancyScore
*
******************************************************************************/
/*!
*  \brief           This function will calculate & return the relevancy score
*
*  \param[in]       content_handle  -   Content Handle
*  \param[in]       search_origin   -   Search origin type
*
*  \return          relevancy_score
*
******************************************************************************/
static uint32_t GSA_CMDC_Plugin_CalculateRelevancyScore(CMDC_API_Object_Handle content_handle,
                                                        GSA_SEARCH_ORIGIN search_origin)
{
    uint32_t relevancy_score = 0U;
    uint32_t num_req_objects = 1U;
    uint32_t content_score   = 0U;
    uint32_t time_prop_data  = 0U;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CalculateRelevancyScore");

    if( (search_origin > GSA_SEARCH_ORIGIN_UNDEF) &&
        (search_origin < GSA_SEARCH_ORIGIN_LAST_VALUE) )
    {
        /* Content Score */
        cmdc_api_status = CMDC_API_Get_PropertyInt(content_handle,
                                                   CMDC_API_PROPERTY_CONTENT_I_SCORE,
                                                   0,
                                                   &num_req_objects,
                                                   &content_score);

        /* Broadcast Start Time */
        num_req_objects = 1U;
        cmdc_api_status |= CMDC_API_Create_PropertyTime(content_handle,
                                                        CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                                        0,
                                                        &num_req_objects,
                                                        &time_prop_data);

        if(CMDC_API_STATUS_OK != cmdc_api_status)
        {
            GCPL_DBG_ERROR(("cmdc_api_status 0x%x", cmdc_api_status));
        }
        else
        {
            GCPL_DBG_INFO(("search_origin = %d", search_origin));
            GCPL_DBG_INFO(("content_score = %d", content_score));

            switch( search_origin )
            {
                case GSA_SEARCH_ORIGIN_STORE:
                    if ( content_score >= 6 )
                    {
                        relevancy_score = (uint32_t)content_score;
                    }
                    else
                    {
                        if ( content_score <= 3 )
                        {
                            relevancy_score = (uint32_t)content_score + 2U;
                        }
                    }
                    break;

                case GSA_SEARCH_ORIGIN_MAIN_MENU:
                    if ( content_score <= 1 )
                    {
                        relevancy_score = (uint32_t)content_score + 6U;
                    }
                    break;

                case GSA_SEARCH_ORIGIN_LIBRARY:
                case GSA_SEARCH_ORIGIN_GUIDE:
                    if ( content_score <= 3 )
                    {
                        relevancy_score = (uint32_t)content_score + 4U;
                    }
                    break;

                default:
                    relevancy_score = 0U;
                    break;
            }

            GCPL_DBG_INFO(("relevancy_score = 0x%X", relevancy_score));
            relevancy_score = ( relevancy_score<<29U );

            if ( SYSTEMTIME_TIMEDATE_INVALID != time_prop_data )
            {
                GCPL_DBG_INFO(("time_prop_data = %d", time_prop_data));
                relevancy_score += ( 0x1FFFFFFFU - ( time_prop_data/60U ) ) ;
            }
        }
    }
    else
    {
        relevancy_score = GSA_CMDC_PLUGIN_RELEVANCY_SCORE;
    }

    GCPL_DBG_INFO(("relevancy_score = 0x%X", relevancy_score));

    GCPL_DBG_EXIT(relevancy_score);
    return (relevancy_score);
}
/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetBroadcastDateTimeFilters
*
******************************************************************************/
/*!
*  \brief          This function calculates the broadcast date time filter settings.
*                  The filters will be set for search request for events between
*                  a particular start date & end date or search request for events within a
*                  particular day or combination of both.
*
*  \param[in]       request_handle   - CMDC request handle
*  \param[in]       start_time       - start time
*  \param[in]       end_time         - end time
*  \param[in]       range_start_time - start time range
*  \param[in]       range_end_time   - end time range
*  \return          returnStatus     - GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetBroadcastDateTimeFilters(CMDC_API_Request_Handle request_handle,
                                                                              SYSTEMTIME_TIMEDATE     start_time,
                                                                              SYSTEMTIME_TIMEDATE     end_time,
                                                                              SYSTEMTIME_TIMEDATE     range_start_time,
                                                                              SYSTEMTIME_TIMEDATE     range_end_time)
{
    CMDC_API_Filter_Info_t      filter_params;
    SYSTEMTIME_TIMEDATE         *time_array           = NULL;
    GSA_CMDC_PLUGIN_INT_STATUS  startTimeFilterStatus = GSA_CMDC_PLUGIN_STATUS_OK;
    GSA_CMDC_PLUGIN_INT_STATUS  endTimeFilterStatus   = GSA_CMDC_PLUGIN_STATUS_OK;
    GSA_CMDC_PLUGIN_INT_STATUS  returnStatus          = GSA_CMDC_PLUGIN_STATUS_OK;
    uint32_t                    nb_day                = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetBroadcastDateTimeFilters");

    /* Filter calculation for a given range of days */
    if( ((SYSTEMTIME_TIMEDATE_INVALID != range_start_time) || (SYSTEMTIME_TIMEDATE_INVALID != range_end_time)) )
    {
        /* calculate number of days */
        if( (SYSTEMTIME_TIMEDATE_INVALID == start_time) && (SYSTEMTIME_TIMEDATE_INVALID == end_time) )
        {
            returnStatus  = GSA_CMDC_Plugin_BroadcastFilterGetTime(&start_time, true);
            returnStatus |= (SYSTEMTIME_STATUS_OK != SYSTEMTIME_UtcToLocal(&start_time))?
                             GSA_CMDC_PLUGIN_STATUS_NOT_OK : GSA_CMDC_PLUGIN_STATUS_OK;

            nb_day = 1u;
        }
        else
        {
            if(SYSTEMTIME_TIMEDATE_INVALID == start_time)
            {
                returnStatus |= GSA_CMDC_Plugin_BroadcastFilterGetTime(&start_time, true);
                returnStatus |= (SYSTEMTIME_STATUS_OK != SYSTEMTIME_UtcToLocal(&start_time))?
                                 GSA_CMDC_PLUGIN_STATUS_NOT_OK : GSA_CMDC_PLUGIN_STATUS_OK;
            }

            if(SYSTEMTIME_TIMEDATE_INVALID == end_time)
            {
                returnStatus |= GSA_CMDC_Plugin_BroadcastFilterGetTime(&end_time, false);
                returnStatus |= (SYSTEMTIME_STATUS_OK != SYSTEMTIME_UtcToLocal(&end_time))?
                                 GSA_CMDC_PLUGIN_STATUS_NOT_OK : GSA_CMDC_PLUGIN_STATUS_OK;
            }

            nb_day = ((end_time + 1U) - start_time)/ SYSTEMTIME_SECS_IN_DAY;
        }

        GCPL_DBG_INFO(("Number of Days [%u]", nb_day));

        /* allocate range time array */
        time_array = (SYSTEMTIME_TIMEDATE *)GSA_CMDC_Plugin_Malloc( nb_day * sizeof(SYSTEMTIME_TIMEDATE) );

        if( (NULL == time_array) || (GSA_CMDC_PLUGIN_STATUS_NOT_OK == returnStatus) )
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_Malloc() failed"));
            returnStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        }
        else
        {
            /* calculate start time */
            startTimeFilterStatus = GSA_CMDC_Plugin_BroadcastFilterGetTimeRange(range_start_time,
                                                                                start_time,
                                                                                time_array,
                                                                                nb_day,
                                                                                true);

            if(GSA_CMDC_PLUGIN_STATUS_OK != startTimeFilterStatus)
            {
                GCPL_DBG_ERROR(("GSA_CMDC_Plugin_BroadcastFilterGetTimeRange() failed"));
            }
            else
            {
                filter_params.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
                filter_params.num_of_values = nb_day;
                filter_params.value.time_value = time_array;

                if( CMDC_API_STATUS_OK != CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params) )
                {
                    startTimeFilterStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                    GCPL_DBG_ERROR(("CMDC_API_Set_FilterParams() failed"));
                }
            }

            /* calculate end time */
            endTimeFilterStatus |= GSA_CMDC_Plugin_BroadcastFilterGetTimeRange(range_end_time,
                                                                               start_time,
                                                                               time_array,
                                                                               nb_day,
                                                                               false);

            if(GSA_CMDC_PLUGIN_STATUS_OK != endTimeFilterStatus)
            {
                GCPL_DBG_ERROR(("GSA_CMDC_Plugin_BroadcastFilterGetTimeRange() failed"));
            }
            else
            {
                filter_params.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
                filter_params.num_of_values = nb_day;
                filter_params.value.time_value = time_array;

                if( CMDC_API_STATUS_OK != CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params) )
                {
                    endTimeFilterStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                    GCPL_DBG_ERROR(("CMDC_API_Set_FilterParams() failed"));
                }
            }

            returnStatus = startTimeFilterStatus | endTimeFilterStatus;

            /* free the pointers */
            GSA_CMDC_Plugin_Free(time_array);
            time_array = NULL;
        }
    }
    /* Filter calculation for event start time & end time */
    else if( (SYSTEMTIME_TIMEDATE_INVALID != start_time) || (SYSTEMTIME_TIMEDATE_INVALID != end_time) )
    {
#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
        /* calculate start time */
        if( GSA_CMDC_PLUGIN_STATUS_OK != GSA_CMDC_Plugin_BroadcastFilterGetTime(&start_time, true) )
        {
            startTimeFilterStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_BroadcastFilterGetTime() failed"));
        }
#endif  /* EVOLUTION_GSA_CMDC_PLUGIN_CONFIG */

        if( (GSA_CMDC_PLUGIN_STATUS_OK == startTimeFilterStatus) && (SYSTEMTIME_TIMEDATE_INVALID != start_time) )
        {
            GCPL_DBG_INFO(("Broadcast Start Time [%u]", start_time));

            filter_params.filter_param_id = CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME;
            filter_params.num_of_values = 1U;
            filter_params.value.time_value = &start_time;

            if( CMDC_API_STATUS_OK != CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params) )
            {
                startTimeFilterStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                GCPL_DBG_ERROR(("CMDC_API_Set_FilterParams() failed"));
            }
        }

#ifndef EVOLUTION_GSA_CMDC_PLUGIN_CONFIG
        /* calculate end time */
        if(GSA_CMDC_PLUGIN_STATUS_OK != GSA_CMDC_Plugin_BroadcastFilterGetTime(&end_time, false))
        {
            endTimeFilterStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_BroadcastFilterGetTime() failed"));
        }
#endif  /* EVOLUTION_GSA_CMDC_PLUGIN_CONFIG */

        if( (GSA_CMDC_PLUGIN_STATUS_OK == endTimeFilterStatus) && (SYSTEMTIME_TIMEDATE_INVALID != end_time) )
        {
            GCPL_DBG_INFO(("Broadcast End Time [%u]", end_time));

            filter_params.filter_param_id  = CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME;
            filter_params.num_of_values = 1U;
            filter_params.value.time_value = &end_time;

            if( CMDC_API_STATUS_OK != CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params) )
            {
                endTimeFilterStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                GCPL_DBG_ERROR(("CMDC_API_Set_FilterParams() failed"));
            }
        }

        returnStatus = startTimeFilterStatus | endTimeFilterStatus;
    }
    else
    {
        GCPL_DBG_INFO(("No BroadcastTime needed"));
    }

    GCPL_DBG_EXIT(returnStatus);
    return (returnStatus);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetBroadcastDateTimeFacets
*
******************************************************************************/
/*!
*  \brief          This function calculates the broadcast date time facet window for the
*                  the filters set by epg. The filters will be set for search request for events
*                  between a particular start date & end date or search request for events within a
*                  particular day or combination of both.
*
*  \param[in]      request_handle - CMDC request handle
*  \param[in]      query_bag      - handle to the parameter bag from which the value has to be read
*  \param[in]      param_type     - paramter type depending on which values need to be retrieved from parambag
*  \param[in]      source_mask    - sources on which operation is expected
*  \return         returnStatus   - GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetBroadcastDateTimeFacets(CMDC_API_Request_Handle request_handle,
                                                                             GSA_PARAMETER_BAG       query_bag,
                                                                             GSA_PARAM_TYPE          param_type,
                                                                             GSA_SEARCH_SOURCE       source_mask)
{
    CMDC_API_Filter_Info_t      filter_params;
    GSA_CMDC_PLUGIN_INT_STATUS  startTimeFacetStatus = GSA_CMDC_PLUGIN_STATUS_OK;
    GSA_CMDC_PLUGIN_INT_STATUS  endTimeFacetStatus   = GSA_CMDC_PLUGIN_STATUS_OK;
    GSA_CMDC_PLUGIN_INT_STATUS  returnStatus         = GSA_CMDC_PLUGIN_STATUS_OK;
    GSA_PARAMETER_BAG_PARAMETER *param_config        = NULL;
    SYSTEMTIME_TIMEDATE         *time_array;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetBroadcastDateTimeFacets");

    if( (GSA_PARAM_TYPE_START_TIME == param_type) || (GSA_PARAM_TYPE_END_TIME == param_type) )
    {
        param_config = (GSA_PARAMETER_BAG_PARAMETER *)GSA_CMDC_Plugin_Malloc(2*sizeof(GSA_PARAMETER_BAG_PARAMETER));
        time_array   = (SYSTEMTIME_TIMEDATE *)GSA_CMDC_Plugin_Malloc( GSA_CMDC_PLUGIN_MAX_SCHEDULE_DEPTH * sizeof(SYSTEMTIME_TIMEDATE));

        if( (NULL == param_config) || (NULL == time_array) )
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_Malloc() failed"));
            returnStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        }
        else
        {
            param_config[0].type     = GSA_PARAM_TYPE_TIME_RANGE_START_TIME;
            param_config[0].sources  = source_mask;
            param_config[0].validity = GSA_PARAMETER_INVALID;

            param_config[1].type     = GSA_PARAM_TYPE_TIME_RANGE_END_TIME;
            param_config[1].sources  = source_mask;
            param_config[1].validity = GSA_PARAMETER_INVALID;

            /* It is not mandatory that GSA_PARAM_TYPE_TIME_RANGE_START_TIME & GSA_PARAM_TYPE_TIME_RANGE_END_TIME  will be set */
            /* Hence ignoring the return value */
            (void)GSA_PARAMMGR_API_ParameterBagGetParameter(query_bag, param_config, 2U);

            /* start time */
            startTimeFacetStatus = GSA_CMDC_Plugin_BroadcastFacetGetTime(&param_config[0],
                                                                         time_array,
                                                                         GSA_CMDC_PLUGIN_MAX_SCHEDULE_DEPTH,
                                                                         true);

            if(GSA_CMDC_PLUGIN_STATUS_OK != startTimeFacetStatus)
            {
                GCPL_DBG_ERROR(("GSA_CMDC_Plugin_BroadcastFacetGetTime() failed"));
            }
            else
            {
                filter_params.filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME;
                filter_params.num_of_values = GSA_CMDC_PLUGIN_MAX_SCHEDULE_DEPTH;
                filter_params.value.time_value = time_array;

                if( CMDC_API_STATUS_OK != CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params) )
                {
                    startTimeFacetStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                    GCPL_DBG_ERROR(("CMDC_API_Set_FilterParams() failed"));
                }
            }

            /* end time */
            endTimeFacetStatus = GSA_CMDC_Plugin_BroadcastFacetGetTime(&param_config[1],
                                                                       time_array,
                                                                       GSA_CMDC_PLUGIN_MAX_SCHEDULE_DEPTH,
                                                                       false);

            if(GSA_CMDC_PLUGIN_STATUS_OK != endTimeFacetStatus)
            {
                GCPL_DBG_ERROR(("GSA_CMDC_Plugin_BroadcastFacetGetTime() failed"));
            }
            else
            {
                filter_params.filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME;
                filter_params.num_of_values = GSA_CMDC_PLUGIN_MAX_SCHEDULE_DEPTH;
                filter_params.value.time_value = time_array;

                if( CMDC_API_STATUS_OK != CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params) )
                {
                    endTimeFacetStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                    GCPL_DBG_ERROR(("CMDC_API_Set_FilterParams() failed"));
                }
            }

            returnStatus = startTimeFacetStatus | endTimeFacetStatus;

            /* free the pointers */
            GSA_CMDC_Plugin_Free(time_array);
            time_array = NULL;
            GSA_CMDC_Plugin_Free(param_config);
            param_config = NULL;
        }
    }
    else if( (GSA_PARAM_TYPE_TIME_RANGE_START_TIME == param_type) || (GSA_PARAM_TYPE_TIME_RANGE_END_TIME == param_type) )
    {
        time_array = (SYSTEMTIME_TIMEDATE *)GSA_CMDC_Plugin_Malloc( GSA_CMDC_PLUGIN_HOURS_IN_DAY * sizeof(SYSTEMTIME_TIMEDATE) );

        if( NULL == time_array )
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_Malloc() failed"));
            returnStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        }
        else
        {
            startTimeFacetStatus = GSA_CMDC_Plugin_BroadcastFacetGetTimeRange(request_handle,
                                                                              time_array,
                                                                              GSA_CMDC_PLUGIN_HOURS_IN_DAY,
                                                                              true);

            if(GSA_CMDC_PLUGIN_STATUS_OK != startTimeFacetStatus)
            {
                GCPL_DBG_ERROR(("GSA_CMDC_Plugin_BroadcastFacetGetTimeRange() failed"));
            }
            else
            {
                filter_params.filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME;
                filter_params.num_of_values = GSA_CMDC_PLUGIN_HOURS_IN_DAY;
                filter_params.value.time_value = time_array;

                if( CMDC_API_STATUS_OK != CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params) )
                {
                    startTimeFacetStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                    GCPL_DBG_ERROR(("CMDC_API_Set_FilterParams() failed"));
                }
            }

            endTimeFacetStatus = GSA_CMDC_Plugin_BroadcastFacetGetTimeRange(request_handle,
                                                                            time_array,
                                                                            GSA_CMDC_PLUGIN_HOURS_IN_DAY,
                                                                            false);

            if(GSA_CMDC_PLUGIN_STATUS_OK != endTimeFacetStatus)
            {
                GCPL_DBG_ERROR(("GSA_CMDC_Plugin_BroadcastFacetGetTimeRange() failed"));
            }
            else
            {
                filter_params.filter_param_id = CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME;
                filter_params.num_of_values = GSA_CMDC_PLUGIN_HOURS_IN_DAY;
                filter_params.value.time_value = time_array;

                if( CMDC_API_STATUS_OK != CMDC_API_Set_FilterParams(request_handle, 1U, &filter_params) )
                {
                    endTimeFacetStatus = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                    GCPL_DBG_ERROR(("CMDC_API_Set_FilterParams() failed"));
                }
            }

            returnStatus = startTimeFacetStatus | endTimeFacetStatus;

            /* free the pointers */
            GSA_CMDC_Plugin_Free(time_array);
            time_array = NULL;
        }
    }
    else
    {
        /* do nothing */
    }

    GCPL_DBG_EXIT(returnStatus);
    return (returnStatus);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_BroadcastFilterGetTime
*
******************************************************************************/
/*!
*  \brief          This function will calculate & return the filter time
*
*  \param[in]      event_time      - start time/end time
*  \param[in]      start_time_flag - flag to decide start time or end time calculation
*  \return         status          - GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_BroadcastFilterGetTime(SYSTEMTIME_TIMEDATE* event_time,
                                                                         bool start_time_flag)
{
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar   = { 0U, 0U, 0U, 0U, 0U, 0U, 0U };
    GSA_CMDC_PLUGIN_INT_STATUS  status          = GSA_CMDC_PLUGIN_STATUS_OK;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_BroadcastFilterGetTime");

    if( SYSTEMTIME_TIMEDATE_INVALID != *event_time )
    {
        /* Convert to UTC time */
        if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_LocalToUtc(event_time) )
        {
            GCPL_DBG_ERROR(("SYSTEMTIME_LocalToUtc() failed"));
            status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        }
    }
    /* Get Local Time */
    else if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_GetLocalTime(event_time) )
    {
        GCPL_DBG_ERROR(("SYSTEMTIME_GetLocalTime() failed"));
        status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        GCPL_DBG_INFO(("Local Time [%u]", *event_time));

        if( false == start_time_flag )
        {
            if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_AddSeconds(event_time, GSA_CMDC_PLUGIN_FULL_WINDOW_DATE_SIZE) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_AddSeconds() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
        }

        if( (GSA_CMDC_PLUGIN_STATUS_OK != status) ||
            (SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(*event_time, &clockcalendar)) )
        {
            GCPL_DBG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() failed"));
            status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        }
        else
        {
            if( false == start_time_flag )
            {
                /* end_time */
                clockcalendar.hour      = 23;
                clockcalendar.minute    = 59U;
                clockcalendar.second    = 59U;
            }
            else
            {
                /* start_time */
                clockcalendar.hour      = 0U;
                clockcalendar.minute    = 0U;
                clockcalendar.second    = 0U;
            }

            if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockcalendar, event_time) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_ConvertClockCalendarToTimeDate() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            /* Convert to UTC Time */
            else
            {
                if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_LocalToUtc(event_time) )
                {
                    GCPL_DBG_ERROR(("SYSTEMTIME_LocalToUtc() failed"));
                    status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                }
            }
        }
    }

    GCPL_DBG_INFO(("UTC Time Returned [%u]", *event_time));

    GCPL_DBG_EXIT(status);
    return (status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_BroadcastFilterGetTimeRange
*
******************************************************************************/
/*!
*  \brief           This function will calculate & return the filter time range
*
*  \param[in]       range_time       - time range
*  \param[in]       event_start_time - start time/end time
*  \param[in]       nb_day           - time range is calculated for these many days
*  \param[out]      time_array       - pointer to filter time range
*  \return          status           - GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
 static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_BroadcastFilterGetTimeRange(SYSTEMTIME_TIMEDATE range_time,
                                                                               SYSTEMTIME_TIMEDATE event_start_time,
                                                                               SYSTEMTIME_TIMEDATE *time_array,
                                                                               uint32_t nb_day,
                                                                               bool start_time_flag)
{
    SYSTEMTIME_CLOCK_CALENDAR   range_clockcalendar = { 0U, 0U, 0U, 0U, 0U, 0U, 0U };
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar       = { 0U, 0U, 0U, 0U, 0U, 0U, 0U };
    GSA_CMDC_PLUGIN_INT_STATUS  status              = GSA_CMDC_PLUGIN_STATUS_OK;
    uint32_t                    loop_index          = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_BroadcastFilterGetTimeRange");

    if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(range_time, &range_clockcalendar) )
    {
        GCPL_DBG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() failed"));
        status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        for( loop_index = 0U; loop_index < nb_day; loop_index++ )
        {
            if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(event_start_time, &clockcalendar) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            else
            {
                clockcalendar.hour   = range_clockcalendar.hour;
                clockcalendar.minute = range_clockcalendar.minute;
                clockcalendar.second = range_clockcalendar.second;
            }

            if( (GSA_CMDC_PLUGIN_STATUS_OK != status) ||
                (SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockcalendar, &event_start_time)) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_ConvertClockCalendarToTimeDate() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            /* convert to UTC time */
            else if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_LocalToUtc(&event_start_time) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_LocalToUtc() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            else
            {
                time_array[loop_index] = event_start_time;
            }

            /* increment time for next iteration */
            if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_UtcToLocal(&event_start_time) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_LocalToUtc() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            else
            {
                if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_AddSeconds(&event_start_time, (int32_t)SYSTEMTIME_SECS_IN_DAY) )
                {
                    GCPL_DBG_ERROR(("SYSTEMTIME_AddSeconds() failed"));
                    status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                }
            }
        }
    }

    GCPL_DBG_EXIT(status);
    return (status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_BroadcastFacetGetTime
*
******************************************************************************/
/*!
*  \brief           This function will calculate & return the facet time
*
*  \param[in]       param_config    - array of elements which have the values returned from Param Bag
*  \param[in]       nb_day          - time is calculated for these many days
*  \param[in]       start_time_flag - flag to decide start time or end time calculation
*  \param[out]      time_array      - pointer to facet time
*  \return          status          - GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_BroadcastFacetGetTime(GSA_PARAMETER_BAG_PARAMETER *param_config,
                                                                        SYSTEMTIME_TIMEDATE *time_array,
                                                                        uint32_t nb_day,
                                                                        bool start_time_flag)
{
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar       = { 0U, 0U, 0U, 0U, 0U, 0U, 0U };
    SYSTEMTIME_CLOCK_CALENDAR   local_clockcalendar = { 0U, 0U, 0U, 0U, 0U, 0U, 0U };
    GSA_CMDC_PLUGIN_INT_STATUS  status              = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEMTIME_TIMEDATE         date                = 0;
    uint32_t                    loop_index          = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_BroadcastFacetGetTime");

    if( GSA_PARAMETER_VALID == param_config->validity )
    {
        if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(param_config->data.int_value, &clockcalendar) )
        {
            GCPL_DBG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() failed"));
            status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        }
    }
    else
    {
        if( false == start_time_flag )
        {
            clockcalendar.hour   = 23;
            clockcalendar.minute = 59;
            clockcalendar.second = 59;
        }
        else
        {
            clockcalendar.hour   = 0;
            clockcalendar.minute = 0;
            clockcalendar.second = 0;
        }
    }

    if( (GSA_CMDC_PLUGIN_STATUS_OK != status) || (SYSTEMTIME_STATUS_OK != SYSTEMTIME_GetLocalTime(&date)) )
    {
        GCPL_DBG_ERROR(("SYSTEMTIME_GetLocalTime() failed"));
        status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        for( loop_index = 0U; loop_index < nb_day; loop_index++ )
        {
            if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(date, &local_clockcalendar) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            else
            {
                if( false == start_time_flag )
                {
                    local_clockcalendar.hour   = clockcalendar.hour;
                    local_clockcalendar.minute = (clockcalendar.minute - 1);
                    local_clockcalendar.second = 59;
                }
                else
                {
                    local_clockcalendar.hour   = clockcalendar.hour;
                    local_clockcalendar.minute = clockcalendar.minute;
                    local_clockcalendar.second = 0;
                }
            }

            /* update the time array in utc format after converting from calender format */
            if( (GSA_CMDC_PLUGIN_STATUS_OK != status) ||
                (SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertClockCalendarToTimeDate(&local_clockcalendar, &date)) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_ConvertClockCalendarToTimeDate() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            else if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_LocalToUtc(&date) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_LocalToUtc() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            else
            {
                time_array[loop_index] = date;
            }

            /* increment time for next iteration */
            if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_UtcToLocal(&date) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_LocalToUtc() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            else
            {
                if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_AddSeconds(&date, (int32_t)SYSTEMTIME_SECS_IN_DAY) )
                {
                    GCPL_DBG_ERROR(("SYSTEMTIME_AddSeconds() failed"));
                    status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
                }
            }
        }
    }

    GCPL_DBG_EXIT(status);
    return (status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_BroadcastFacetGetTimeRange
*
******************************************************************************/
/*!
*  \brief           This function will calculate & return the facet time range
*
*  \param[in]       request_handle  - CMDC request handle
*  \param[in]       nb_day          - time range is calculated for these many days
*  \param[in]       start_time_flag - flag to decide start time or end time calculation
*  \param[out]      time_array      - pointer to facet time range
*  \return          status          - GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_BroadcastFacetGetTimeRange(CMDC_API_Request_Handle request_handle,
                                                                             SYSTEMTIME_TIMEDATE *time_array,
                                                                             uint32_t nb_day,
                                                                             bool start_time_flag)
{
    CMDC_API_Filter_Sort_Value_t    filter_value;
    SYSTEMTIME_CLOCK_CALENDAR       clockcalendar = { 0U, 0U, 0U, 0U, 0U, 0U, 0U };
    GSA_CMDC_PLUGIN_INT_STATUS      status        = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS                   systemstatus  = CMDC_API_STATUS_OK;
    SYSTEMTIME_TIMEDATE             date          = 0;
    uint32_t                        loop_index    = 0;
    uint32_t                        num_value     = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_BroadcastFacetGetTimeRange");

    /* retrieve broadcast start date set to the filter param */
    systemstatus = CMDC_API_Get_NumberOfFilterParamValues(request_handle,
                                                          CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                                                          &num_value);

    if( CMDC_API_STATUS_OK != systemstatus )
    {
        GCPL_DBG_ERROR(("CMDC_API_Get_FilterParam failed"));
    }
    else if( 0 ==  num_value )
    {
        GCPL_DBG_INFO(("No Filter Params set"));
        systemstatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        filter_value.int_value = (uint32_t *)GSA_CMDC_Plugin_Malloc(sizeof(uint32_t));

        if( NULL == filter_value.int_value )
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_Malloc failed"));
            systemstatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            systemstatus = CMDC_API_Get_FilterParam(request_handle,
                                                    CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
                                                    0,
                                                    1,
                                                    &filter_value);

            if( CMDC_API_STATUS_OK != systemstatus )
            {
                GCPL_DBG_ERROR(("CMDC_API_Get_FilterParam failed"));
            }
            else
            {
                date = filter_value.int_value[0];
            }

            /* free the pointer */
            GSA_CMDC_Plugin_Free(filter_value.int_value);
            filter_value.int_value = NULL;
        }
    }

    /* use local date when retrieval from filter param fails */
    if( CMDC_API_STATUS_OK != systemstatus )
    {
        if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_GetLocalTime(&date) )
        {
            GCPL_DBG_ERROR(("SYSTEMTIME_GetLocalTime() failed"));
            status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        }
    }

    if( (GSA_CMDC_PLUGIN_STATUS_OK != status) ||
        (SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(date, &clockcalendar)) )
    {
        GCPL_DBG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() failed"));
        status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        for( loop_index = 0U; loop_index < nb_day; loop_index++ )
        {
            if( false == start_time_flag )
            {
                clockcalendar.hour   = loop_index;
                clockcalendar.minute = 59;
                clockcalendar.second = 59;
            }
            else
            {
                clockcalendar.hour   = loop_index;
                clockcalendar.minute = 0;
                clockcalendar.second = 0;
            }

            if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockcalendar, &date) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_ConvertClockCalendarToTimeDate() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            else if( SYSTEMTIME_STATUS_OK != SYSTEMTIME_LocalToUtc(&date) )
            {
                GCPL_DBG_ERROR(("SYSTEMTIME_LocalToUtc() failed"));
                status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
            }
            else
            {
                time_array[loop_index] = date;
            }
        }
    }

    GCPL_DBG_EXIT(status);
    return (status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ProcessFacetTime
*
******************************************************************************/
/*!
*  \brief           CMDC returns date facets in string format.
*                   This function will convert date from string fromat to utc format
*
*  \param[in]       facet_time_string - facet string in the format "startTime~endTime"
*  \param[out]      facet_time        - pointer to structure having start & end utc time
*
*  \return          status            - GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
static GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_ProcessFacetTime(SYSTEMSTRING_Handle facet_time_string,
                                                                   CMDC_API_Content_Filter_BroadcastDateTime_Type_t *facet_time)
{
    uint8_t                     sys_str[GSA_CMDC_PLUGIN_MAX_BROADCAST_TIME_STR_LEN] = {0};
    uint32_t                    sys_str_len = 0U;
    GSA_CMDC_PLUGIN_INT_STATUS  status      = GSA_CMDC_PLUGIN_STATUS_OK;
    xuint64_t                   lStartTime  = 0U;
    xuint64_t                   lEndTime    = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ProcessFacetTime");

    if( SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetBytes(facet_time_string,
                                                        SYSTEMSTRING_ENCODING_UNCHANGED,
                                                        GSA_CMDC_PLUGIN_MAX_BROADCAST_TIME_STR_LEN,
                                                        &sys_str_len,
                                                        sys_str) )
    {
        GCPL_DBG_ERROR(("SYSTEMSTRING_GetBytes() failed"));
        status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        GCPL_DBG_INFO(("facet string [%s]", sys_str));

        if( (NULL != strchr((char *)sys_str, '~')) &&
            (2 == sscanf((char *)sys_str, "%llu~%llu", &lStartTime, &lEndTime)) )
        {
            lStartTime = lStartTime + 500U;
            /* Converting miliseconds to seconds */
            lStartTime /= 1000U;
            facet_time->startDateTime = (SYSTEMTIME_TIMEDATE)lStartTime;

            lEndTime = lEndTime + 500U;
            /* Converting miliseconds to seconds */
            lEndTime /= 1000U;
            facet_time->endDateTime = (SYSTEMTIME_TIMEDATE)lEndTime;

            GCPL_DBG_INFO(("start time [%u] end time [%u]", facet_time->startDateTime, facet_time->endDateTime));
        }
        else
        {
            GCPL_DBG_ERROR(("String to Date conversion failed"));
            status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        }
    }

    GCPL_DBG_EXIT(status);
    return (status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetEntitlementStatus
*
******************************************************************************/
/*!
*  \brief           This function will read entitlement status from CMDC and return corresponding
*                    GSA_CONTENT_ENTITLEMENT_STATUS.
*
*  \param[in]       content_handle  -   Content Handle
*
*  \return
* GSA_CONTENT_ENTITLEMENT_STATUS_ENTITLED,  content entitlement status subscribed.
* GSA_CONTENT_ENTITLEMENT_STATUS_NOT_ENTITLED,  content entitlement status not subscribed.
* GSA_CONTENT_ENTITLEMENT_STATUS_ENTITLED_OFFERS_NOT_SET,  content entitlement status entitlement offer not set.
* GSA_CONTENT_ENTITLEMENT_STATUS_CONTENT_OFFERS_NOT_PRESENT,  content entitlement status content offer not present.
* GSA_CONTENT_ENTITLEMENT_STATUS_UNKNOWN,  GSA content entitlement status for error any unknown errors.
*
******************************************************************************/
static GSA_CONTENT_ENTITLEMENT_STATUS GSA_CMDC_Plugin_GetEntitlementStatus(CMDC_API_Object_Handle content_handle)
{
    GSA_CONTENT_ENTITLEMENT_STATUS content_entitlement_status = GSA_CONTENT_ENTITLEMENT_STATUS_UNKNOWN;
    SYSTEM_STATUS ret_status;
    CMDC_API_Boolean_Type_t entitlementStatus = CMDC_API_BOOLEAN_UNDEF;

    ret_status = CMDC_API_Util_GetContentEntitlementStatus(content_handle,&entitlementStatus);

    if( CMDC_API_STATUS_OK == ret_status )
    {
        /* Retrieval success and entitlement status available */
        if( CMDC_API_BOOLEAN_TRUE == entitlementStatus )
        {
            content_entitlement_status = GSA_CONTENT_ENTITLEMENT_STATUS_ENTITLED;
        }else if ( CMDC_API_BOOLEAN_FALSE == entitlementStatus )
        {
            content_entitlement_status = GSA_CONTENT_ENTITLEMENT_STATUS_NOT_ENTITLED;
        }
    }else if( CMDC_API_UTIL_STATUS_ENTITLED_OFFERS_NOT_SET == ret_status )
    {
            /* Error reading entitlement status, entitled offerID list has not been set */
        content_entitlement_status = GSA_CONTENT_ENTITLEMENT_STATUS_ENTITLED_OFFERS_NOT_SET;
    }else if( CMDC_API_UTIL_STATUS_CONTENT_OFFERS_NOT_PRESENT == ret_status )
    {
        /* Error reading entitlement status, content offer not present */
        content_entitlement_status = GSA_CONTENT_ENTITLEMENT_STATUS_CONTENT_OFFERS_NOT_PRESENT;
    }
    return content_entitlement_status;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_INT_isValidSearchCriteriaPresent
*
******************************************************************************/
/*!
*  \brief           Checks search criteria, if any user wishlist present in the criteria, it returns false,and
*                     also if service locator present is not valid it returns false and returns true otherwise.
*
*  \param[in]       operation_criteria -operation criteria to search.
*
*  \return          boolean - true/false
*
******************************************************************************/
bool GSA_CMDC_Plugin_INT_isValidSearchCriteriaPresent( GSA_CMDC_PLUGIN_OPERATION_CRITERIA* operation_criteria)
{
    uint32_t l_index = 0U;
    bool validSearchCriteria = true;
    GSA_SERVICE_ID_LOCATOR_LIST *serviceIdList = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_INT_isValidSearchCriteriaPresent");

    if( NULL != operation_criteria )
    {
        for (l_index = 0U; l_index < operation_criteria->num_criteria; ++l_index)
        {
            /*
                    Wishlist (also called watch list) is a personalized list of assets that the user wants to remember.
                    Though it is a profile attribute, the wishlist is stored in PPS rather than in UPM.
                    So, GSA_CMDC_PLUGIN shall fail for any request that includes the new wishlist filter.
                    */

            if( GSA_PARAM_TYPE_USER_WISHLIST_ID == operation_criteria->criteria_param_bag[l_index].type )
            {
                validSearchCriteria = false;
                break;
            }

            if (GSA_PARAM_TYPE_SERVICE_ID_LIST == operation_criteria->criteria_param_bag[l_index].type)
            {
                serviceIdList = (GSA_SERVICE_ID_LOCATOR_LIST *)operation_criteria->criteria_param_bag[l_index].data.aggr_data.pData;

                validSearchCriteria = GSA_CMDC_PLUGIN_isValidServiceLocatorPresent(serviceIdList);
                if(validSearchCriteria == false)
                {
                    l_index = operation_criteria->num_criteria; /* Break from loop */
                }
            }
        }
    }

    GCPL_DBG_EXIT(validSearchCriteria);
    return validSearchCriteria;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_PLUGIN_isValidServiceLocatorPresent
*
******************************************************************************/
/*!
*  \brief           This function checks if service id locator present for the search criteria is valid or not.
*
*  \param[in]       serviceIdList - Reference to service id locator  structure.
*
*  \return          boolean - true/false
*
******************************************************************************/
bool GSA_CMDC_PLUGIN_isValidServiceLocatorPresent( GSA_SERVICE_ID_LOCATOR_LIST *serviceIdList)
{
    uint32_t m_index = 0U;
    bool isvalid = true;

    if( (NULL != serviceIdList) &&
        (NULL != serviceIdList->service_id_list) &&
        (GSA_CMDC_PLUGIN_INVALID_NUM_SERVICE_ID != serviceIdList->num_service_ids ) )
    {
        for (m_index = 0U; m_index < serviceIdList->num_service_ids; ++m_index)
        {
            if ( (GSA_LOCATOR_TYPE_SYSTEM_LOCATOR != serviceIdList->service_id_list[m_index].type) ||
                 (SYSTEMLOCATOR_NULL_HANDLE == serviceIdList->service_id_list[m_index].locator.locator_handle) ||
                 (SYSTEMLOCATOR_ILLEGAL_HANDLE == serviceIdList->service_id_list[m_index].locator.locator_handle) )
            {
                /*If at least one is invalid,just berak it setting it as invalid */
                isvalid = false;
                m_index = serviceIdList->num_service_ids;
            }
        }
    }
    else
    {
        isvalid = false;
    }

    return isvalid;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetContentSearchFieldType
*
******************************************************************************/
/*!
*  \brief           This function returns the  search field type based on property id.
*
*  \param[in]       property_id - property_id, from which search field has to be returned.
*
*  \return          uint32_t - search_filed_type
*
******************************************************************************/
static uint32_t GSA_CMDC_Plugin_GetContentSearchFieldType(uint32_t property_id)
{
    uint32_t search_field_type = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetContentSearchFieldType");

    switch(property_id)
    {
        case CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_TITLE:
            search_field_type = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
            break;

        case CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_CAST:
            search_field_type = GSA_SEARCH_STRING_FIELD_CREDIT;
            break;

        case CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_KEYWORD:
            search_field_type = GSA_SEARCH_STRING_FIELD_KEYWORD;
            break;

        default:
            break;
    }

    GCPL_DBG_INFO((" property_id[%d],search_filed_type[%d] ",
        property_id, search_field_type));

    return search_field_type;
}


/****************************************************************************
*
*  Function Name : GetContentDrmAtributes
*
******************************************************************************/
/*!
*  \brief           This function will extract the values of is_ippv and is_subscription
*                   properties of the Asset.
*
*  \param[in]       content_handle    - Reference handle to content.
*  \param[out]      asset_flags       - holds the value of content drm properties .
*  \return          None
*
******************************************************************************/
static void GetContentDrmAtributes (CMDC_API_Object_Handle content_handle , uint32_t *asset_flags)
{
    uint32_t num_objects = 1;
    uint32_t num_req_props = 1U;
    CMDC_API_Object_Handle drm_object_handle = CMDC_API_INVALID_HANDLE;
    CMDC_API_Boolean_Type_t bool_prop_data = CMDC_API_BOOLEAN_UNDEF;

    GCPL_DBG_ENTER("GetContentDrmAtributes");
    CMDC_API_Get_PropertyObject(content_handle,
                                CMDC_API_PROPERTY_CONTENT_OBJECT_NDS_DRM_ATTRIBUTES,
                                0U,
                                &num_objects,
                                &drm_object_handle);

    if(CMDC_API_INVALID_HANDLE != drm_object_handle)
    {
        CMDC_API_Get_PropertyBool(drm_object_handle,
                                CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV,
                                0,
                                &num_req_props,
                                &bool_prop_data);

        if(bool_prop_data == CMDC_API_BOOLEAN_TRUE)
        {
            *asset_flags |= GSA_RESULT_ATTRIB_IPPV;
        }
        else if(bool_prop_data == CMDC_API_BOOLEAN_UNDEF)
        {
             GCPL_DBG_WARN((" GetContentDrmAtributes: Failed to get IPPV property "));
        }

        num_req_props = 1U;
        bool_prop_data = CMDC_API_BOOLEAN_UNDEF;

        CMDC_API_Get_PropertyBool(drm_object_handle,
                               CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION,
                               0,
                               &num_req_props,
                               &bool_prop_data);

        if(bool_prop_data == CMDC_API_BOOLEAN_TRUE)
        {
            *asset_flags |= GSA_RESULT_ATTRIB_SUBSCRIPTION;
        }
        else if(bool_prop_data == CMDC_API_BOOLEAN_UNDEF)
        {
            GCPL_DBG_WARN((" GetContentDrmAtributes: Failed to get SUBSCRIPTION property "));
        }
    }
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_InsertACLabelledSugessionResultsInDlist
*
******************************************************************************/
/*!
*  \brief           This function will insert labelled MW sugession AC results into dlist
*                   by extracting them from CMDC Client using content handle.
*
*  \param[in]       content_handle  - Reference handle to content.
*  \param[in]       result_dlist    - Dlist hanadle where results has to be inserted.
*  \param[in]       *prop_id_array  - array of property list.
*  \param[in]       num_results     - Number of results objects required.
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_InsertACLabelledSugessionResultsInDlist(CMDC_API_Object_Handle content_handle,
                                                                                   SYSTEMUTIL_DLIST_List_t result_dlist,
                                                                                   uint32_t *prop_id_array,
                                                                                   uint32_t num_results)
{
    uint32_t prop_index = 0U;
    uint32_t property_element_index = 0U;
    uint32_t num_loc_objects = 0U;
    uint32_t no_result_elems = 0U;
    GSA_CMDC_PLUGIN_CFG_INFO config_info;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT *autocomplete_result = NULL;
    SYSTEM_STATUS system_util_status = SYSTEMUTIL_STATUS_FAILED;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    uint32_t search_field_type = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_InsertACLabelledSugessionResultsInDlist");

    do
    {
        if (CMDC_API_STATUS_OK != CMDC_API_Get_PropertyCount(content_handle, prop_id_array[prop_index], &no_result_elems))
        {
            GCPL_DBG_ERROR(("CMDC_API_Get_PropertyCount failed"));
            break;
        }

        config_info.sources_supported = 0U;
        if(GSA_CMDC_PLUGIN_STATUS_OK != GSA_CMDC_Plugin_RetrieveCfgInfoByType(
                                                                     GSA_CMDC_PLUGIN_CONFIG_TYPE_SRC_SUPPORTED,
                                                                     &config_info))
        {
            GCPL_DBG_ERROR(("Not able to retrieve config sources supported"));
            break;
        }

        if (0 == (search_field_type = GSA_CMDC_Plugin_GetContentSearchFieldType(prop_id_array[prop_index])))
        {
            GCPL_DBG_ERROR(("Not able to retrieve search filed type search_filed_type [%d]",search_field_type));
            break;
        }

        for (property_element_index = 0U; property_element_index < no_result_elems; property_element_index++)
        {
            autocomplete_result = (GSA_AUTOCOMPLETE_RESULT_ELEMENT *)GSA_API_GetResultElement(GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);

            if(NULL == autocomplete_result)
            {
                GCPL_DBG_ERROR(("AC result element is NULL - index %d", prop_index));
                break;
            }

            autocomplete_result->result_name.string.system_string = SYSTEMSTRING_NULL_HANDLE;

            /* For Labelled Multiword, Plugin doesn't get the number of results from CMDC-C.    */
            /* It's always going to be a single string */
            num_loc_objects = 1U;
            autocomplete_result->nb_results = 1U;
            cmdc_req_status = CMDC_API_Create_PropertyString(content_handle,
                                                              prop_id_array[prop_index],
                                                              property_element_index,
                                                              &num_loc_objects,
                                                              &autocomplete_result->result_name.string.system_string);

            GCPL_DBG_INFO(("LMW CMDC_API_Create_PropertyString : cmdc_req_status [%d]", cmdc_req_status));

            if ((CMDC_API_STATUS_OK != cmdc_req_status) ||
               (SYSTEMSTRING_NULL_HANDLE == autocomplete_result->result_name.string.system_string))
            {
                GCPL_DBG_ERROR(("Not able to get keyword key cmdc_req_status 0x%x", cmdc_req_status));
                break;
            }

            autocomplete_result->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            autocomplete_result->result_source = config_info.sources_supported;
            autocomplete_result->search_field_type = search_field_type;
            GCPL_DBG_INFO(("autocomplete_result :: search_filed_type [%d],sources_supported[%d]",
                search_field_type,config_info.sources_supported));

            if (SYSTEMUTIL_STATUS_OK != (system_util_status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, g_gsa_cmdc_plugin_context,
                                                                        (void *)autocomplete_result)))
            {
                GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed system_util_status 0x%x", system_util_status));
                break;
            }
            else if (SYSTEMUTIL_STATUS_OK != (system_util_status = SYSTEMUTIL_DLIST_Append(result_dlist,lnode)))
            {
                SYSTEMUTIL_DLIST_NodeDestroy(lnode);
                GCPL_DBG_ERROR(("SYSTEMUTIL_DLIST_Append failed system_util_status 0x%x", system_util_status));
                break;
            }
            else
            {
                /* If the list is appended successfully, reset the result element*/
                autocomplete_result = NULL;
                lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                int_status = GSA_CMDC_PLUGIN_STATUS_OK;
                GCPL_DBG_INFO(("1 num_results 0x%x, property_element_index[%d]", num_results,property_element_index));
            }
         }

         /* Result element has to be destroyed incase of failure */
        if (NULL != autocomplete_result)
        {
            if(SYSTEMSTRING_NULL_HANDLE != autocomplete_result->result_name.string.system_string)
            {
                (void)SYSTEMSTRING_Destroy(autocomplete_result->result_name.string.system_string);
                GCPL_DBG_INFO(("SYSTEMSTRING_Destroy free "));
            }

            GSA_API_DestroyResultElement(autocomplete_result, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
            GCPL_DBG_INFO(("GSA_API_DestroyResultElement  "));
        }

        if (property_element_index >= no_result_elems)
        {
           int_status |= GSA_CMDC_PLUGIN_STATUS_OK;
           GCPL_DBG_INFO(("GSA_CMDC_PLUGIN_STATUS_OK num_results 0x%x", num_results));
           GCPL_DBG_INFO(("2 int_status 0x%x, property_element_index[%d]", num_results,property_element_index));
        }
        else
        {
           int_status |= GSA_CMDC_PLUGIN_STATUS_NOT_OK;
           GCPL_DBG_INFO(("GSA_CMDC_PLUGIN_STATUS_OK num_results 0x%x", num_results));
           GCPL_DBG_INFO(("3 int_status 0x%x, property_element_index[%d]", num_results,property_element_index));
        }

        prop_index++;
    }while (prop_index < GSA_CMDC_PLUGIN_MAX_LABELLED_SUGGESTIONS);

    GCPL_DBG_EXIT(int_status);
    GCPL_DBG_INFO(("int_status [%d] END ",int_status));
    return(int_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateACDListResults
*
******************************************************************************/
/*!
*  \brief           This function will create and insert AC results into dlist
*                   by extracting them from CMDC Client using content handle.
*
*  \param[in]       content_handle  -Reference handle to content.
*  \param[in]       ac_session      -Reference handle to auto complete suggestion.
*  \param[in/out]   result_dlist    -Dlist hanadle where results has to be inserted.
*  \param[in]       *prop_id_array  -array of property list.
*  \param[in]       num_results     -Number of results objects required.

*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_CreateACDListResults(CMDC_API_Object_Handle suggestion_handle,
                                                         GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *ac_session,
                                                         SYSTEMUTIL_DLIST_List_t *dlist,
                                                         uint32_t *prop_id_array,
                                                         uint32_t *num_result_elems)

{
    SYSTEM_STATUS system_status = CMDC_API_STATUS_FAILED;
    GSA_CMDC_PLUGIN_INT_STATUS plugin_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    uint32_t no_result_elems = 0;
    int16_t prop_index = 0;
    SYSTEMUTIL_DLIST_Count_t  max_count = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CreateACDListResults");

    for (prop_index = 0; ((prop_index < GSA_CMDC_PLUGIN_MAX_LABELLED_SUGGESTIONS) && (prop_id_array[prop_index] != 0)); prop_index++)
    {
        system_status = CMDC_API_Get_PropertyCount(suggestion_handle, prop_id_array[prop_index], &no_result_elems);
        max_count += no_result_elems;
        GCPL_DBG_INFO(("Fetched num results 0x%x", max_count));
    }

    *num_result_elems = max_count;
    if ( (0 == max_count) || (CMDC_API_STATUS_OK != system_status) )
    {
        GCPL_DBG_ERROR(("num_result_elems 0x%x", max_count));
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Create(dlist,g_gsa_cmdc_plugin_context,max_count))
    {
        GCPL_DBG_ERROR((" Not able to create AC results Dlist status 0x%x", system_status));
    }
    else
    {
        switch (ac_session->autocomplete_config->autocomplete_type)
        {
            case GSA_AUTOCOMPLETE_TYPE_LABELED_SUGGESTION:  /*!< @brief Autocomplete labeled suggestion.*/
            {
                plugin_status = GSA_CMDC_Plugin_InsertACLabelledSugessionResultsInDlist(suggestion_handle, *dlist, prop_id_array, max_count);
                break;
            }

            case GSA_AUTOCOMPLETE_TYPE_NORMAL:      /* No break */
            case GSA_AUTOCOMPLETE_TYPE_INCREMENTAL: /* No break */
            case GSA_AUTOCOMPLETE_TYPE_MULTIWORD:
            {
                plugin_status = GSA_CMDC_Plugin_InsertACResultsInDlist(suggestion_handle, *dlist, max_count,ac_session);
                break;
            }

            default:
                GCPL_DBG_ERROR((" In valid autocomplete_type 0x%x", ac_session->autocomplete_config->autocomplete_type));
                break;
        }
    }

    GCPL_DBG_INFO(("Num_result_elems [0x%x], plugin_status[%ld]", *num_result_elems,plugin_status));
    return plugin_status;
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetSearchFieldsCount
*
******************************************************************************/
/*!
*  \brief
*  counts the total bits set in the given search fields.
*  \param[in] search_fields This is the search fields set by application
*  \return count total fields set.
******************************************************************************/
uint32_t GSA_CMDC_Plugin_GetSearchFieldsCount(unsigned int search_fields)
{
    unsigned int count = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_GetSearchFieldsCount");

    if (search_fields & GSA_SEARCH_STRING_FIELD_RESULT_NAME)
    {
        count = count + 1;
    }
    if (search_fields & GSA_SEARCH_STRING_FIELD_SYNOPSIS)
    {
        count = count + 1;
    }
    if  (search_fields & GSA_SEARCH_STRING_FIELD_KEYWORD)
    {
        count = count + 1;
    }
    if  (search_fields & GSA_SEARCH_STRING_FIELD_CREDIT)
    {
        count = count + 1;
    }
    GCPL_DBG_INFO((" search_fields[0x%x] search_fields_count[%d] ", search_fields, count));
    return count;
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ConvertCMDCErrorSourceToGSAType
*
*******************************************************************************/
/*!
*  \brief : This function converts CMDC error source type to GSA error source type.
*
*  \param[in] CMDC_API_Error_Source_t - CMDC error source type enum
*  \param[out] None
*  \return GSA_ERROR_SOURCE - GSA error source type enum
*
*******************************************************************************/
static GSA_ERROR_SOURCE GSA_CMDC_Plugin_ConvertCMDCErrorSourceToGSAType(CMDC_API_Error_Source_t cmdc_error_source)
{
    GSA_ERROR_SOURCE gsa_error_source = GSA_ERROR_SOURCE_UNDEF;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ConvertCMDCErrorSourceToGSAType");
    switch(cmdc_error_source)
    {
        case CMDC_API_ERROR_SOURCE_CMDC:
            gsa_error_source = GSA_ERROR_SOURCE_CMDC;
            break;

        case CMDC_API_ERROR_SOURCE_TWC:
            gsa_error_source = GSA_ERROR_SOURCE_TWC;
            break;

        case CMDC_API_ERROR_SOURCE_PENG:
            gsa_error_source = GSA_ERROR_SOURCE_PENG;
            break;

        case CMDC_API_ERROR_SOURCE_RENG:
            gsa_error_source = GSA_ERROR_SOURCE_RENG;
            break;

        case CMDC_API_ERROR_SOURCE_TRAXIS_WEB:
            gsa_error_source = GSA_ERROR_SOURCE_TRAXIS_WEB;
            break;

        case CMDC_API_ERROR_SOURCE_HEP:
            gsa_error_source = GSA_ERROR_SOURCE_HEP;
            break;

        case CMDC_API_ERROR_SOURCE_UPM:
            gsa_error_source = GSA_ERROR_SOURCE_UPM;
            break;

        default:
            gsa_error_source = GSA_ERROR_SOURCE_UNDEF;
            break;
    }
    GCPL_DBG_INFO((" GSA Error Source[0x%x]", gsa_error_source));

    return gsa_error_source;
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ConvertCMDCErrorIDToGSAType
*
*******************************************************************************/
/*!
*  \brief : This function converts CMDC error id type to GSA error id type.
*
*  \param[in] CMDC_API_Error_Id_t - CMDC error id type enum
*  \param[out] None
*  \return GSA_ERROR_ID - GSA error id type enum
*
*******************************************************************************/
static GSA_ERROR_ID GSA_CMDC_Plugin_ConvertCMDCErrorIDToGSAType(CMDC_API_Error_Id_t cmdc_error_id)
{
    GSA_ERROR_ID gsa_error_id = GSA_ERROR_ID_UNDEF;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ConvertCMDCErrorIDToGSAType");
    switch(cmdc_error_id)
    {
        case CMDC_API_ERROR_ID_GENERAL:
            gsa_error_id = GSA_ERROR_ID_GENERAL;
            break;

        case CMDC_API_ERROR_ID_BAD_REQUEST:
            gsa_error_id = GSA_ERROR_ID_BAD_REQUEST;
            break;

        case CMDC_API_ERROR_ID_DATA_COMMS_ERROR:
            gsa_error_id = GSA_ERROR_ID_DATA_COMMS_ERROR;
            break;

        case CMDC_API_ERROR_ID_DATA_UNAVAILABLE:
            gsa_error_id = GSA_ERROR_ID_DATA_UNAVAILABLE;
            break;

        case CMDC_API_ERROR_ID_REDEEM_COUPON_GENERAL_ERROR:
            gsa_error_id = GSA_ERROR_ID_REDEEM_COUPON_GENERAL_ERROR;
            break;

        case CMDC_API_ERROR_ID_OFFER_EXPIRED:
            gsa_error_id = GSA_ERROR_ID_OFFER_EXPIRED;
            break;

        case CMDC_API_ERROR_ID_OFFER_ALREADY_RESERVED:
            gsa_error_id = GSA_ERROR_ID_OFFER_ALREADY_RESERVED;
            break;

        case CMDC_API_ERROR_ID_OFFER_ALREADY_ENTITLED:
            gsa_error_id = GSA_ERROR_ID_OFFER_ALREADY_ENTITLED;
            break;

        case CMDC_API_ERROR_ID_SERVER_TOO_BUSY:
            gsa_error_id = GSA_ERROR_ID_SERVER_TOO_BUSY;
            break;

        default:
            gsa_error_id = GSA_ERROR_ID_UNDEF;
            break;
    }
    GCPL_DBG_INFO((" GSA Error ID[0x%x]", gsa_error_id));

    return gsa_error_id;
}

