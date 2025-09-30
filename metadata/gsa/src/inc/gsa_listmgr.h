/*******************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name        : Global Search Engine
*  Task/Module Name    : List Manager
*  File Name           : gsa_listmgr.h
*  Author              : Chethan Rudramuni, Akshay Ravindra
*  Originated          : 23rd Nov 2009
*
*  Description         : Interface of List Manager
*
*                      :
********************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*******************************************************************************/

#ifndef _GSA_LISTMGR_H_
#define _GSA_LISTMGR_H_

#define GSA_LISTMGR_MAX_SORT_FIELDS       (GSA_MAX_SORT_CRITERIA)
#define GSA_LISTMGR_MAX_RESULT_ELEM_TYPES (GSA_MAX_SEARCH_SOURCES)

#define GSA_LISTMGR_INSTANCE_INVALID    (0xFFFFFFFF)
#define GSA_LIST_HANDLE_INVALID         (0xFFFFFFFF)

#define GSA_CONTENT_SORT_INDEX_GROUP_SERIES   (0x00000001)

#define GSA_CONTENT_SORT_INDEX_DEFAULT        (0x00000002)

typedef enum _gsa_listmgr_data_field_type_
{
    LISTMGR_DATA_FIELD_INTEGER,
    LISTMGR_DATA_FIELD_STRING,
    LISTMGR_DATA_FIELD_AGGREGATE
}GSA_LISTMGR_DATA_FIELD_TYPE;


typedef enum _gsa_listmgr_sort_order
{
    GSA_LISTMGR_SORT_ORDER_UNSORTED,
    GSA_LISTMGR_SORT_ORDER_ASC,
    GSA_LISTMGR_SORT_ORDER_DESC
}GSA_LISTMGR_SORT_ORDER;


typedef enum GSA_LISTMGR_SORT_FIELD_
{
    GSA_LISTMGR_SORT_FIELD_NONE,
    GSA_LISTMGR_SORT_FIELD_RESULT_NAME,
    GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME,
    GSA_LISTMGR_SORT_FIELD_RESULT_ARTIST_NAME,
    GSA_LISTMGR_SORT_FIELD_RESULT_ALBUM_NAME,
    GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_TIME,
    GSA_LISTMGR_SORT_FIELD_RESULT_VIEW_TIME,
    GSA_LISTMGR_SORT_FIELD_RESULT_EXPIRATION_TIME,
    GSA_LISTMGR_SORT_FIELD_SOURCE_ORDER,
    GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE,
    GSA_LISTMGR_SORT_FIELD_RESULT_SONG_TITLE,
    GSA_LISTMGR_SORT_FIELD_RELEVANCY,
    GSA_LISTMGR_SORT_FIELD_SORT_NAME,
    GSA_LISTMGR_SORT_FIELD_STAR_RATING,
    GSA_LISTMGR_SORT_FIELD_YEAR_OF_RELEASE,
    GSA_LISTMGR_SORT_FIELD_GENRE,
    GSA_LISTMGR_SORT_FIELD_VIDEO_FORMAT,
    GSA_LISTMGR_SORT_FIELD_SPECIAL_CHRONOLOGICAL,
    GSA_LISTMGR_SORT_FIELD_DEFAULT,
    GSA_LISTMGR_SORT_FIELD_RESULT_SEASON_NUMBER,
    GSA_LISTMGR_SORT_FIELD_RESULT_EPISODE_NUMBER,
    GSA_LISTMGR_SORT_FIELD_RESULT_LCHANNEL_NUMBER,
    GSA_LISTMGR_SORT_FIELD_RESULT_POPULARITY_RATING,
    GSA_LISTMGR_SORT_FIELD_RESULT_EXHIBITION_TIME,
    GSA_LISTMGR_SORT_FIELD_RESULT_DOWNLOAD_END_TIME,
    GSA_LISTMGR_SORT_FIELD_RESULT_RECORDED_DURATION,
    GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST
    /* Add as you need */
}GSA_LISTMGR_SORT_FIELD;

typedef enum GSA_LISTMGR_SORT_SECIAL_CHRON_VALUE_  /*the higher value has better priority*/
{
    GSA_LISTMGR_SPECIAL_CHRONOLOGICAL_SI_NOW,
    GSA_LISTMGR_SPECIAL_CHRONOLOGICAL_VOD,
    GSA_LISTMGR_SPECIAL_CHRONOLOGICAL_RECORDED,
    GSA_LISTMGR_SPECIAL_CHRONOLOGICAL_SI_LATER,
    GSA_LISTMGR_SPECIAL_CHRONOLOGICAL_DEFAULT
}GSA_LISTMGR_SORT_SECIAL_CHRON_VALUE;

typedef enum GSA_LISTMGR_SORT_VIDEO_FORMAT_  /*the higher value has better priority*/
{
    GSA_LISTMGR_SORT_VIDEO_FORMAT_3D,
    GSA_LISTMGR_SORT_VIDEO_FORMAT_HD,
    GSA_LISTMGR_SORT_VIDEO_FORMAT_SD,
    GSA_LISTMGR_SORT_VIDEO_FORMAT_UHD_4K,
    GSA_LISTMGR_SORT_VIDEO_FORMAT_UHD_HDR10,
    GSA_LISTMGR_SORT_VIDEO_FORMAT_UHD_HDR10_PLUS,
    GSA_LISTMGR_SORT_VIDEO_FORMAT_UHD_HLG,
    GSA_LISTMGR_SORT_VIDEO_FORMAT_DEFAULT
}GSA_LISTMGR_SORT_VIDEO_FORMAT;

typedef enum _gsa_gen_list_order
{
    GSA_LISTMGR_GEN_LIST_ORDER_NORMAL,
    GSA_LISTMGR_GEN_LIST_ORDER_REVERSE
}GSA_LISTMGR_GEN_LIST_ORDER;

typedef struct GSA_LISTMGR_SORT_INFO_
{
    GSA_SEARCH_LANGUAGE search_lang;
    GSA_SOURCE_ORDERING_PRIORITY source_ordering_info;
    GSA_LISTMGR_GEN_LIST_ORDER list_order_type;
}GSA_LISTMGR_SORT_INFO;

/* All Structs should go here... */
typedef struct _gsa_listmgr_retrieve_info
{
    GSA_LISTMGR_INSTANCE list_instance;     /* This will be list handle */
    int                  max_allowed_index; /* This is to limit the max results taken, F&D Fix */
    /* Add more on need basis :) */
}GSA_LISTMGR_RETRIEVE_INFO;


typedef struct _gsa_listmgr_sort_criterion
{
    GSA_LISTMGR_SORT_FIELD  field;
    GSA_LISTMGR_SORT_ORDER  order;
}GSA_LISTMGR_SORT_CRITERION;
typedef struct _gsa_listmgr_sort_criteria_list
{
    GSA_LISTMGR_SORT_CRITERION sort_criteria[GSA_LISTMGR_MAX_SORT_FIELDS];
    uint32_t num_criteria;
}GSA_LISTMGR_SORT_CRITERIA_LIST;
typedef struct _gsa_listmgr_result_type_ordering_priority
{
    GSA_RESULT_ELEMENT_TYPE result_type[GSA_LISTMGR_MAX_RESULT_ELEM_TYPES];
    uint32_t num_result_types;
}GSA_LISTMGR_RESULT_TYPE_ORDERING_PRIORITY;
typedef struct _gsa_listmgr_initdata
{
    GSA_LISTMGR_SORT_CRITERIA_LIST list_sort_criteria;
    GSA_LISTMGR_RESULT_TYPE_ORDERING_PRIORITY ordering_priority;
    GSA_SOURCE_ORDERING_PRIORITY   source_ordering_info;
    GSA_SEARCH_LANGUAGE      lang;
    GSA_CAROUSEL_MODE        crousel_mode; /* (CQ01143779) */
}GSA_LISTMGR_INITDATA;

/* Configuration information related to AutoComplete-List */
typedef struct _gsa_listmgr_autocomplete_config
{
    GSA_AUTOCOMPLTE_SEARCH_TYPE search_type;
    GSA_SEARCH_LANGUAGE      search_lang;
    GEN_LIST_HANDLE  sort_list_handle;
    uint32_t max_results;
    GSA_AUTOCOMPLETE_TYPE autocomplete_type;
/* Put whatever required in the future here. I hope you will not */

}GSA_LISTMGR_AUTOCOMPLETE_CONFIG;

typedef enum _gsa_listmgr_sublist_state
{
    GSA_LISTMGR_SUBLIST_STATE_UNDEF,            /* Undef*/
    GSA_LISTMGR_SUBLIST_STATE_INCOMPLETE,        /* Search is in-progress */
    GSA_LISTMGR_SUBLIST_STATE_COMPLETE,          /* Search is complete */
    GSA_LISTMGR_SUBLIST_STATE_FAILED,             /* Search has failed */
    GSA_LISTMGR_SUBLIST_STATE_UNKNOWN             /* Number of results unknown*/

}GSA_LISTMGR_SUBLIST_STATE;

typedef struct _gsa_int_listmgr_gen_list_user_cntx_
{
    uint32_t sublist_num_rejects[GSA_MAX_NUM_OF_PLUGINS];      /* Will hold count on how many results rejected from each sublist */
}GSA_INT_LISTMGR_GEN_LIST_USER_CNTX;

GSA_BASIC_STATUS GSA_LISTMGR_CreateInstance ( GSA_LISTMGR_INSTANCE *listmgr_handle,
                                              const GSA_LISTMGR_INITDATA *init_data );

GSA_BASIC_STATUS GSA_LISTMGR_DestroyInstance(GSA_LISTMGR_INSTANCE handle);

GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResults( GSA_LISTMGR_INSTANCE listmgr_handle,
                                              GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                              int32_t skip_count,
                                              uint32_t* pNum_elems,
                                              uint32_t* pStart_index,
                                              GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                              GSA_RESULT_SYSTEM_DLIST *result_list,
                                              GSA_SEARCH_RESULT_RETRIEVAL_STATUS *p_list_status);


GSA_BASIC_STATUS GSA_LISTMGR_PrepareRetrieveResultsNotify(GSA_LISTMGR_INSTANCE listmgr_instance,
                                                   GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                   uint32_t *pStart_index,
                                                   uint32_t *pNum_elems,
                                                   GSA_RESULT_SYSTEM_DLIST *result_list,
                                                   uint32_t skip_index,
                                                   bool skip_with_multiplugin);

GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResultsAsync( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                  GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                  int32_t skip_count,
                                                  uint32_t* pNum_elems,
                                                  GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                  GSA_SEARCH_RESULT_RETRIEVAL_STATUS *retrieval_status);

GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResultsFromPluginAsync( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                  GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                  int32_t skip_count,
                                                  uint32_t* pNum_elems,
                                                  GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                  GSA_SEARCH_RESULT_RETRIEVAL_STATUS *retrieval_status);

GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResultsFromPluginAsyncWithSkip( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                  GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                  int32_t skip_count,
                                                  uint32_t* pNum_elems,
                                                  GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                  GSA_SEARCH_RESULT_RETRIEVAL_STATUS *retrieval_status);

GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResultsFromPlugin( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                  GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                  int32_t skip_count,
                                                  uint32_t* pNum_elems,
                                                  uint32_t* pStart_index,
                                                  GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                  GSA_RESULT_SYSTEM_DLIST *result_list,
                                                  GSA_SEARCH_RESULT_RETRIEVAL_STATUS *p_list_status);

GSA_BASIC_STATUS GSA_LISTMGR_RetrieveResultsWithSkipMultiplePlugin( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                                    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                                                    PLUGIN_RETRIEVAL_BEHAVIOUR retrieval_behaviour,
                                                                    int32_t skip_count,
                                                                    uint32_t *pNum_elems,
                                                                    uint32_t *pStart_index,
                                                                    GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                                                    GSA_RESULT_SYSTEM_DLIST *result_list,
                                                                    GSA_SEARCH_RESULT_RETRIEVAL_STATUS *p_list_status);

GSA_BASIC_STATUS GSA_LISTMGR_ResetResultIndex(GSA_LISTMGR_INSTANCE listmgr_instance);

GSA_BASIC_STATUS GSA_LISTMGR_ResetResultIndexToLast(GSA_LISTMGR_INSTANCE listmgr_instance,
                                                            GSA_PLUGINMGR_INSTANCE pluginmgr_hndl );


GSA_BASIC_STATUS GSA_LISTMGR_CreateAutoCompleteInstance( GSA_LISTMGR_INSTANCE *listmgr_instance,
                                                         const GSA_LISTMGR_AUTOCOMPLETE_CONFIG *config_info );

GSA_BASIC_STATUS GSA_LISTMGR_INT_CollateAutoCompleteResults( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                             GSA_RESULT_SYSTEM_DLIST main_result_list,
                                                             GSA_LISTMGR_AUTOCOMPLETE_CONFIG auto_config_info,
                                                             const uint32_t *sublist_ids,
                                                             uint32_t num_sublists,
                                                             GSA_SYSTEM_STRING *next_char_set,
                                                             uint32_t *max_results_avail,
                                                             uint32_t reqd_count );



GSA_BASIC_STATUS GSA_LISTMGR_RetriveAutoCompleteResults( GSA_LISTMGR_INSTANCE listmgr_inst,
                                                         GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                         GSA_RESULT_SYSTEM_DLIST *l_result_list,
                                                         uint32_t reqd_count,
                                                         GSA_SYSTEM_STRING *next_char_set,
                                                         uint32_t *max_reults_avail,
                                                         bool *isComplete);

GSA_BASIC_STATUS GSA_LISTMGR_DestroyAutoCompleteInstance (GSA_LISTMGR_INSTANCE handle);

void GSA_LISTMGR_InserDataForParamValue(GEN_LIST_HANDLE     list_handle,
                         SYSTEMUTIL_DLIST_ListNode_t         *pNode_to_insert,
                                        uint32_t            l_index);
GSA_BASIC_STATUS GSA_INT_ListMgr_CreateListRetrieveParam(
                                                GEN_LIST_HANDLE  *list_handle,
                                                         uint32_t max_capacity,
                                                         GSA_SORT_ORDER sort_order);
GSA_BASIC_STATUS GSA_INT_ListMgr_CheckForDuplicateInParamValues(
                                      GEN_LIST_HANDLE sorting_list,
                                      SYSTEMUTIL_DLIST_ListNode_t node_to_search,
                                      GSA_BOOLEAN *pData_exists);

GSA_BASIC_STATUS GSA_LISTMGR_INT_SetCarouselMode(
                                      GSA_LISTMGR_INSTANCE listmgr_handle,
                                      GSA_CAROUSEL_MODE    crousel_mode);
GSA_BASIC_STATUS GSA_LISTMGR_CreateTempListForSorting(GSA_LISTMGR_INSTANCE listmgr_handle, uint32_t list_length);
GSA_BASIC_STATUS GSA_LISTMGR_AggregateSearchResult(GSA_LISTMGR_INSTANCE listmgr_handle,
                                                   uint32_t l_index,
                                                   GSA_RESULT_SYSTEM_DLIST result_dlist);
void GSA_LISTMGR_SetRetrievalTimeoutState(GSA_LISTMGR_INSTANCE listmgr_handle,
                                          GSA_PLUGINMGR_INSTANCE pluginmgr_handle);
void GSA_LISTMGR_GetNumResultsAndSkipCount(GSA_LISTMGR_INSTANCE listmgr_instance,
                                                              int32_t *skip_count,
                                                              uint32_t *num_req_elems);
void GSA_LISTMGR_CalculateSkipIndex(GSA_LISTMGR_INSTANCE listmgr_instance, uint32_t l_skip_index);
void GSA_LISTMGR_DestroySkippedData ( GSA_LISTMGR_INSTANCE listmgr_instance, uint32_t skip_index );
bool GSA_LISTMGR_IsMultiplePluginWithSkip( GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                                       GSA_LISTMGR_INSTANCE listmgr_handle);
void GSA_LISTMGR_CalculateForwardDirectionSkip( GSA_LISTMGR_INSTANCE listmgr_handle,
                                                                  int32_t *abs_skip_count,
                                                                  int32_t num_results,
                                                                  int32_t *new_skip_value);
GSA_BASIC_STATUS GSA_LISTMGR_CalculateListLengthAndSkipValue( GSA_LISTMGR_INSTANCE listmgr_instance,
                                                              uint32_t num_results_reqd,
                                                              int32_t skip_count,
                                                              uint32_t *list_length,
                                                              uint32_t *skip_value);
#endif
