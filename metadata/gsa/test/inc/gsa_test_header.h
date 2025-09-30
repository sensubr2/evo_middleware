#include "gsa_api.h"
#include "gsa.h"

#define GSA_TESTSUITE_MAX_PARAM                 (30)


#define GSA_TEST_SUITE_PARAMMGR_MAX_PARAM_BAGS  (GSA_MAX_SEARCH_SESSIONS + GSA_MAX_AUTOCOMPLETE_SESSIONS + GSA_MAX_QUERY_SESSIONS)


#define GSA_TEST_SUITE_MAX_STR_LEN              (50)

#define GSA_MAX_SRC GSA_SEARCH_SOURCE_YOUTUBE

#define __IN__
#define __OUT__

#define PRIVATE static
#define PUBLIC

#define GSA_INS_FILE_LINE __FILE__,__LINE__

#define GSA_TEST_TASK_ID                                          (0xFC)
#define GSA_TEST_EV_NEW_WORK                                      (1U)
#define GSA_TEST_EV_STOP_THREAD                                   (2U)

typedef enum _gsa_boolean
{
    GSA_TEST_FALSE,
    GSA_TEST_TRUE
}GSA_TEST_BOOLEAN;





/*Only to use in test*/
#define GSA_DBG_LOCAL(X) GSA_Debug X


#define GSA_MSG_START_SEARCH                           (0)
#define GSA_MSG_STOP_SEARCH                             (1)
#define GSA_MSG_CLOSE_SEARCH                            (2)
#define GSA_MSG_RETRIEVE_SEARCH_RESULTS      (3)

#define GSA_TEST_TRIGGER_SUITE                          (10)


typedef struct _GSA_callbacks
{
    GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN           search_start;
    GSA_SEARCH_STOP_CALLBACK_FN                           search_stop;
    GSA_SEARCH_CLOSE_CALLBACK_FN                         search_close;
    GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN      result_retrieval;
//    GSA_ResetResultIndexCallBackFn         ResetResultIndex;//my_ResetResultIndex;

 }GSA_API_CALLBACKS;



typedef struct _test_data_tbl
{
    GSA_PARAM_TYPE type;
    char str_data[GSA_TEST_SUITE_MAX_STR_LEN];
    int  int_data;
    int32_t sign_int_value;
}TEST_DATA_TBL;


typedef struct _data_tbl
{
    char **data;
    int    num_elem;
}DATA_TBL;

typedef enum GSA_BASIC_SEVERITY_LEVEL_
{
    GSA_SEVERITY_UNDEF,           /*!< @Brief Undefined Severity */
    GSA_SEVERITY_NONE,            /*!< @brief Severity None */
    GSA_SEVERITY_LEVEL_1,         /*!< @brief Severity Level 1 */
    GSA_SEVERITY_LEVEL_2,         /*!< @brief Severity Level 2 */
    GSA_SEVERITY_LAST_VALUE       /*!< @brief Last Value of Severity. */
}GSA_BASIC_SEVERITY_LEVEL;

/*! @brief Enumberation listing the various GSA Error status codes. */
typedef enum GSA_ERROR_STATUS_
{
    GSA_ERROR_STATUS_UNDEF,                /*!< @brief Undefined Error Statue */
    GSA_ERROR_STATUS_NO_ERROR,             /*!< @brief No Error */
    GSA_ERROR_STATUS_MEMORY_ERROR,         /*!< @brief Memory Error */
    GSA_ERROR_STATUS_IO_ERROR,             /*!< @brief Input/Output Error */
    GSA_ERROR_STATUS_MEMORY_OVER_FLOW,     /*!< @brief Memory Overflow Error */
    GSA_ERROR_STATUS_NO_FREE_SESSIONS,     /*!< @brief No Free Sessions */
    GSA_ERROR_STATUS_LIBRARY_MISUSE,       /*!< @brief Library misuse */
    GSA_ERROR_STATUS_INTERNAL_ERROR,       /*!< @brief Internal Error */
    GSA_ERROR_STATUS_LAST_VALUE            /*!< @brief Last Value of GSA Error Status */
}GSA_ERROR_STATUS;



void GSA_Debug ( uint16_t     severity,
                 const char* szFilename,
                 long nLine,
                 const char * fun_name,
                 const char *msg,
                 ...);


#if 0
/* Table containing test data */
static TEST_DATA_TBL g_test_data_tb2[] =
{

    //{GSA_PARAM_TYPE_SEARCH_STRING_INVLAID_LOW                                                                  },

    {GSA_PARAM_TYPE_RESULT_NAME,                "GSA_PARAM_TYPE_RESULT_NAME_str",                   1 },
    {GSA_PARAM_TYPE_RESULT_SYNOPSIS,         "GSA_PARAM_TYPE_RESULT_SYNOPSIS_str",            2 },
    {GSA_PARAM_TYPE_ALL_STRING_FIELDS,       "GSA_PARAM_TYPE_ALL_STRING_FIELDS_str",         3 },
    {GSA_PARAM_TYPE_PERSON_FAMILY_NAME,   "GSA_PARAM_TYPE_PERSON_FAMILY_NAME_str",      4 },
    {GSA_PARAM_TYPE_PERSON_GIVEN_NAME,    "GSA_PARAM_TYPE_PERSON_GIVEN_NAME_str",       5 },
    {GSA_PARAM_TYPE_PERSON_TITLE,               "GSA_PARAM_TYPE_PERSON_TITLE_str",                  6 },
    {GSA_PARAM_TYPE_CHARACTER_CREDIT,      "GSA_PARAM_TYPE_CHARACTER_CREDIT_str",        7 },
    {GSA_PARAM_TYPE_ORGANIZATION_CREDIT, "GSA_PARAM_TYPE_ORGANIZATION_CREDIT_str",   8},
    {GSA_PARAM_TYPE_KEYWORD,                      "GSA_PARAM_TYPE_KEYWORD_str",                         9},

//  {GSA_PARAM_TYPE_SEARCH_STRING_INVLAID_HIGH                                                                   },

//  {GSA_PARAM_TYPE_SEARCH_CRITERIA_LOW                                                                               },

//    {GSA_PARAM_TYPE_SEARCH_SOURCE_MASK ,                                   "",                                     1 },
    {GSA_PARAM_TYPE_RESULT_FIELD_MASK,                                         "",                                     2 },
    {GSA_PARAM_TYPE_CURRENCY_CODE,                                              "",                                     3 },
    {GSA_PARAM_TYPE_GENRE,                                                              "",                                     4 },
    {GSA_PARAM_TYPE_SUB_GENRE,                                                       "",                                     5 },
    {GSA_PARAM_TYPE_START_TIME,                                                      "",                                     6 },
    {GSA_PARAM_TYPE_END_TIME,                                                          "",                                    7 },
    {GSA_PARAM_TYPE_CONTENT,                                                           "",                                    8 },
    {GSA_PARAM_TYPE_SERIES_ID,                                                         "",                                    9 },
    {GSA_PARAM_TYPE_PARENTAL_RATING_MAX,                                     "",                                  10 },
    {GSA_PARAM_TYPE_PARENTAL_RATING_MIN,                                     "",                                    11 },
    {GSA_PARAM_TYPE_NUM_EVENTS_PER_SERIES,                                  "",                                   12 },
    {GSA_PARAM_TYPE_CATALOGUE_ID,                                                 "",                                    13 },
    {GSA_PARAM_TYPE_CLASSIFICATION_ID,                                          "",                                    14 },
    {GSA_PARAM_TYPE_CRITERIA_FLAG,                                                 "",                                    15 },
    {GSA_PARAM_TYPE_POSTER_MEDIA_CLASSIFICATION_ID,                 "",                                    16 },
    {GSA_PARAM_TYPE_THUMBNAIL_MEDIA_CLASSIFICATION_ID,            "",                                    17 },
//    {GSA_PARAM_TYPE_PROVIDER_ID_STRING,                                       "",                                    18 },
    {GSA_PARAM_TYPE_STAR_RATING_MAX,                                            "",                                    19 },
    {GSA_PARAM_TYPE_STAR_RATING_MIN,                                             "",                                    20 },
    {GSA_PARAM_TYPE_MAX_RESULTS_SOURCE,                                     "",                                     21 },
    {GSA_PARAM_TYPE_CRITERIA_FLAG,                                                 "",                                     22 },
    {GSA_PARAM_TYPE_FEED_TYPE,                                                        "",                                     23 },
    {GSA_PARAM_TYPE_VIDEO_CATEGORY_TYPE,                                    "",                                     24 },
    {GSA_PARAM_TYPE_STANDARD_CATEGORY_TYPE,                              "",                                    25 },

    //{GSA_PARAM_TYPE_SEARCH_CRITERIA_HIGH                                          }
};

#endif

/* Table containing test data */
#if 0
static TEST_DATA_TBL my_test_data_tbl[] =
{

    //{GSA_PARAM_TYPE_SEARCH_STRING_INVLAID_LOW                                                             },

    {GSA_PARAM_TYPE_RESULT_NAME,            "GSA_PARAM_TYPE_RESULT_NAME_str",                     1 },
    {GSA_PARAM_TYPE_RESULT_SYNOPSIS,     "GSA_PARAM_TYPE_RESULT_SYNOPSIS_str1",            2 },
    {GSA_PARAM_TYPE_RESULT_SYNOPSIS,     "GSA_PARAM_TYPE_RESULT_SYNOPSIS_str2",            3 },
    {GSA_PARAM_TYPE_ALL_STRING_FIELDS,   "GSA_PARAM_TYPE_ALL_STRING_FIELDS_str",           4 },
    {GSA_PARAM_TYPE_PERSON_FAMILY_NAME, "GSA_PARAM_TYPE_PERSON_FAMILY_NAME_str",      5 },
    {GSA_PARAM_TYPE_PERSON_GIVEN_NAME,  "GSA_PARAM_TYPE_PERSON_GIVEN_NAME_str",       6 },
    {GSA_PARAM_TYPE_PERSON_TITLE,            "GSA_PARAM_TYPE_PERSON_TITLE_str",                   7 },
    {GSA_PARAM_TYPE_CHARACTER_CREDIT,   "GSA_PARAM_TYPE_CHARACTER_CREDIT_str",         8 },
    {GSA_PARAM_TYPE_ORGANIZATION_CREDIT,"GSA_PARAM_TYPE_ORGANIZATION_CREDIT_str",  9 },
    {GSA_PARAM_TYPE_KEYWORD,                  "GSA_PARAM_TYPE_KEYWORD_str",                         10 },

//  {GSA_PARAM_TYPE_SEARCH_STRING_INVLAID_HIGH                                                                },

//  {GSA_PARAM_TYPE_SEARCH_CRITERIA_LOW                                                                            },

//    {GSA_PARAM_TYPE_SEARCH_SOURCE_MASK ,                                    "",                                 1 },
    {GSA_PARAM_TYPE_RESULT_FIELD_MASK,                                          "",                                 2 },
    {GSA_PARAM_TYPE_CURRENCY_CODE,                                               "",                                 3 },
    {GSA_PARAM_TYPE_GENRE,                                                               "",                                 4 },
    {GSA_PARAM_TYPE_SUB_GENRE,                                                        "",                                5 },
    {GSA_PARAM_TYPE_START_TIME,                                                       "",                                6 },
    {GSA_PARAM_TYPE_END_TIME,                                                          "",                                 7 },
    {GSA_PARAM_TYPE_END_TIME,                                                          "",                               77 },
    {GSA_PARAM_TYPE_CONTENT,                                                           "",                                 8 },
    {GSA_PARAM_TYPE_SERIES_ID,                                                         "",                                 9 },
    {GSA_PARAM_TYPE_PARENTAL_RATING_MAX,                                     "",                               10 },
    {GSA_PARAM_TYPE_PARENTAL_RATING_MIN,                                     "",                                11 },
    {GSA_PARAM_TYPE_NUM_EVENTS_PER_SERIES,                                  "",                               12 },
    {GSA_PARAM_TYPE_CATALOGUE_ID,                                                  "",                               13 },
    {GSA_PARAM_TYPE_CLASSIFICATION_ID,                                          "",                                14 },
    {GSA_PARAM_TYPE_CRITERIA_FLAG,                                                 "",                                15 },
    {GSA_PARAM_TYPE_POSTER_MEDIA_CLASSIFICATION_ID,                 "",                                16 },
    {GSA_PARAM_TYPE_THUMBNAIL_MEDIA_CLASSIFICATION_ID,            "",                                17 },
//    {GSA_PARAM_TYPE_PROVIDER_ID_STRING,                                       "",                                18 },
    {GSA_PARAM_TYPE_STAR_RATING_MAX,                                            "",                                19 },
    {GSA_PARAM_TYPE_STAR_RATING_MIN,                                             "",                               20 },
    {GSA_PARAM_TYPE_MAX_RESULTS_SOURCE,                                      "",                               21 },
    {GSA_PARAM_TYPE_CRITERIA_FLAG,                                                  "",                               22 },
    {GSA_PARAM_TYPE_FEED_TYPE,                                                         "",                               23 },
    {GSA_PARAM_TYPE_VIDEO_CATEGORY_TYPE,                                     "",                               24 },
    {GSA_PARAM_TYPE_STANDARD_CATEGORY_TYPE,                              "",                               25 },

    //{GSA_PARAM_TYPE_SEARCH_CRITERIA_HIGH                                                                        }
};
#endif

#define rep_str_data_type   GSA_PARAM_TYPE_RESULT_SYNOPSIS

#define rep_int_data_type   GSA_PARAM_TYPE_END_TIME


/****-------------------------------Please add proto types under
						respective heading only------------------------------*****/

/****-------------------------------Param MGR----------------------------------------*****/

void Test_GSA_PARAMMGR_ParameterBagCreateDestroy(void);

void Test_GSA_PARAMMGR_ParameterBagCreateDestroyEx(void);

void Test_GSA_PARAMMGR_MAX_ParameterBagCreate(void);

void Test_GSA_PARAMMGR_MAX_ParameterBagCreateEx(void);

void Test_GSA_PARAMMGR_MAX_FreeAndAllotParameterBag(void);

void Test_GSA_PARAMMGR_MAX_FreeAndAllotParameterBagEx(void);

void Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroy(void);

void Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroyEx(void);
void Test_GSA_PARAMMGR_ParameterBagSetGetParameters(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetParametersEx(void);


void Test_GSA_PARAMMGR_ParameterBagSetOverwriteGetParameters(void);

void Test_GSA_PARAMMGR_ParameterBagSetOverwriteGetParametersEx(void);


void GSA_Test_Search_Invalid_Parameters(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocatorEx(void);


void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_multiple_DVR(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_multiple_SI(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_wrong_source(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_all_sources(void);

void Test_GSA_PARAMMGR_RequetInvalidParam(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetSameTypeParameters(void);

void Test_GSA_PARAMMGR_CopyParamBag(void);

void Test_GSA_PARAMMGR_GetCreteriaCtSrcCreteriaset (void);

void Test_GSA_PARAMMGR_ParameterBagSetGetInvalidHandle(void);

void Test_GSA_PARAMMGR_RequetInvalidParam(void);

void Test_GSA_PARAMMGR_RequetInvalidParam_TYPE(void);

void Test_GSA_PARAMMGR_PARAM_TYPE_ORDER_CHANGE(void);

void Test_GSA_PARAMMGR_Request_Ivalid_Source(void);

void Test_GSA_PARAMMGR_Request_Two_Source(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetAudioOrSubtitle (void);

void Test_GSA_PARAMMGR_ParameterBagSetGetContentIdentifier(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_Keys(void);

void Test_GSA_PARAMMGR_New_Filter_param(void);

void Test_GSA_PARAMMGR_New_Filter_param_ADult_Flag(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_ID(void);

void Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_int(void);

void Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_int_req(void);

void Test_GSA_PARAMMGR_Request_same_type_same_source_same_value_str(void);

void Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str_req(void);

void Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_aggre(void);

void Test_GSA_PARAMMGR_Request_same_type_diff_sources_diff_value_str(void);

void Test_GSA_PARAMMGR_Request_same_type_diff_sources_diff_value_int_req(void);

void Test_GSA_PARAMMGR_Request_same_type_diff_source_diff_value_aggre(void);

void Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_str(void);

void Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_int_req(void);

void Test_GSA_PARAMMGR_Request_same_type_diff_two_source_diff_value_aggre(void);

void Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_same_value_str(void);

void Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_same_value_int_req(void);

void Test_GSA_PARAMMGR_Request_same_type_diff_two_source_same_value_aggre(void);

void Test_GSA_PARAMMGR_Request_same_type_diff_2_source_diff_value_aggre(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetJumpString(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType(void);
void Test_GSA_PARAMMGR_ParameterBagSetGet_WindowSize(void);

void Test_GSA_PARAMMGR_Request_same_type_same_sources_diff_value_int_req_with_plain_string(void);
void Test_GSA_PARAMMGR_Request_same_type_diff_2_source_same_value_aggre_with_plain_string(void);
void Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_str_with_plain_string(void);
void Test_GSA_PARAMMGR_Request_same_type_diff_two_source_same_value_aggre_with_plain_string(void);
void Test_GSA_PARAMMGR_DRM_Search_Criteria_Flag(void);

void Test_GSA_PARAMMGR_ParameterBagSet_VOD_Asset_locator(void);

void Test_GSA_PARAMMGR_Request_SetGetMultipleTimes(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetPDL_VOD_ASSET(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetServiceIDList(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetStringList(void);

void Test_GSA_PARAMMGR_ParameterBagSetGetUserWishlist(void);

/****-------------------------------Search----------------------------------------*****/

void Test_GSA_API_StartStopAutoComplete(void);
void Test_GSA_API_SearchStart(void);
void GSA_Test_API_SearchRetrieveResults(void);
void GSA_Test_GSA_API_SearchStart_Normal_GetResults(void);
void GSA_Test_Search_Start_Stop_Normal(void);
void GSA_Test_GSA_API_SearchStart_Normal_Retreave_Front_back(void);
void GSA_Test_GSA_API_SearchStart_BeforeRegister(void);
void GSA_Test_GSA_API_SearchStarh_InvalidParams(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins(void);
void GSA_Test_GSA_API_Retreave_Next_Previous(void);
void GSA_Test_GSA_API_Retreave_Next_Previous_Multiple_Plugins(void);
void GSA_Test_GSA_API_Retreave_Next_Previous_Multiple_Plugins(void);
void GSA_Test_GSA_API_Retreave_Reset_Index_Retreave(void);
void GSA_Test_GSA_API_Search_No_Matching_Plugins(void);
void GSA_Test_GSA_API_SearchStop_InvalidParams(void);
void GSA_Test_GSA_API_Search_Close_Invalid_Params(void);
void GSA_Test_GSA_API_Search_Get_Result_Count_Invalid_Params(void);
void GSA_Test_GSA_API_Search_Retreave_Results_Invalid_Params(void);
void GSA_Test_Search_Start_Stop_Normal_AVAILABILITY(void);
void GSA_Test_GSA_API_SearchStart_Normal_GetResults_Thumbnail_Url(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Availability(void);
void GSA_Test_Search_Start_Stop_Normal_AVAILABILITY_Multiple_Plugin(void);
void GSA_Test_GSA_API_SearchStart_Normal_GetResults_TimeOut(void);
void GSA_Test_GSA_API_SearchStart_Normal_GetResults_Two_Plugins_TimeOutSuccess();
void GSA_Test_GSA_API_SearchStart_Normal_GetResults_TimeOut_No_Alram_Expire(void);
void GSA_Test_Search_Start_Close_Normal(void);
void GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset(void);
void GSA_Test_GSA_API_SearchStart_Normal_Dlna_ResultsetEx(void);
void GSA_Test_GSA_API_SearchStart_Normal_Dlna_SI_Resultset(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Releveny_Decending(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Releveny_Ascending(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Source_Decending(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Source_Ascending(void);
void GSA_Test_GSA_API_SearchStart_Normal_GetResults_Expand_Results_OnePlugin(void);
void GSA_Test_GSA_API_SearchStart_Normal_GetResults_Expand_Results_OnePlugin_CB(void);
void GSA_Test_GSA_API_SearchStart_Normal_GetResults_Sort_name(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_SpecialChronological(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Video_Format(void);
void GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_PREV(void);
void GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_PREV_NEXT(void);
void GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_PREV_NEXT_Multiple_jump(void);
void GSA_Test_GSA_API_SearchStart_Normal_MultiPlugins_One_plugin_Partial_Resultset_PREV_NEXT(void);
void GSA_Test_GSA_API_SearchStart_Normal_MultiPlugins_One_plugin_failed_Resultset_PREV_NEXT(void);
void GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_PREV_Illegal(void);
void GSA_Test_GSA_API_SearchStart_Normal_Vod_library(void);
void GSA_Test_GSA_API_SearchStart_PDLPluginFail(void);
void GSA_Test_GSA_API_SearchStart_MultiplePlugins_OnePluginFail(void);
void GSA_Test_GSA_API_SearchStart_TwoPlugins_OnePluginFail(void);
void GSA_Test_GSA_API_SearchStart_RetreiveResultSourceInfo_InvalidHandle(void);
void GSA_Test_GSA_API_SearchStart_RetreiveResultSourceInfo_SourceNull(void);
void GSA_Test_GSA_API_SearchStart_MultiplePlugins_TwoPluginsFail(void);
void GSA_Test_GSA_API_SearchStart_Normal_TwoPlugins_Completed_Resultset_WithoutJumpToEndPREV(void);
void GSA_Test_GSA_API_SearchStart_Normal_TwoPlugins_Completed_Resultset_JumpToEnd_NEXT(void);
void GSA_Test_GSA_API_SearchStart_Normal_TwoPlugins_Completed_Resultset_ResetIndex_NEXT(void);
void GSA_Test_GSA_API_SearchStart_MultiplePlugins_Jump_to_End_prev(void);



void GSA_Test_GSA_API_SearchStart_CarouselModeON(void);
void GSA_Test_GSA_API_SearchStart_CarouselModeOFF(void);
void GSA_Test_GSA_API_SearchStart_CarouselModeON_Multiplugin(void);
void GSA_Test_GSA_API_SearchStart_NoCarouselMode_Multiplugin(void);
void GSA_Test_GSA_API_SearchStart_CharJump_Multiplugin(void);

void GSA_Test_GSA_API_SearchStart_Normal_GetResults_Default(void);
void GSA_Test_GSA_API_SearchStart_Normal_GetResults_Default_NEW(void);

void GSA_Test_GSA_API_SearchStart_prev_next_retrieval(void);
void GSA_Test_GSA_API_SearchStart_Skip_Count(void);
void GSA_Test_GSA_API_SearchStart_Skip_Count_CarouselON(void);
void GSA_Test_GSA_API_SearchStart_Three_Plugins_With_Skip_Count_Supported(void);

/*Offline Search*/
void GSA_Test_Search_Start_Close_Normal_Offline(void);
void GSA_Test_Search_Start_Close_Normal_Offline_stop(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_offline_search_Stop(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_offline_search(void);
void GSA_Test_Search_Start_Close_Normal_Offline_Retrieve_One_Plugin(void);
void GSA_Test_Search_Start_Close_Normal_Offline_Retrieve_One_Plugin_Stop(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_offline_search_retreive_Stop_multiple_plugin(void);
void GSA_Test_Search_Start_Close_Normal_Offline_Retrieve_One_Plugin_UNknown_complete(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_offline_search_Unknown_complete(void);

/* Failure test cases*/
void GSA_Test_Search_Start_Close_FailureNotReady(void);
void GSA_Test_Search_Start_Close_FailureOutOfMemory(void);
void GSA_Test_Search_Start_Close_FailureOutOfResource(void);
void GSA_Test_Search_Start_Close_FailureInvalidParam(void);
void GSA_Test_Search_Start_Close_FailureInvalidParam_All(void);
void GSA_Test_GSA_API_SearchStart_ThreePlugins_1_plugin_Supported(void);
void GSA_Test_GSA_API_SearchStart_ThreePlugins_DLNA_Home_Network(void);
void GSA_Test_GSA_API_Local_Config_Server_Flag(void);
void GSA_Test_GSA_API_Local_Config_Local_Flag(void);
void GSA_Test_GSA_API_SearchStart_ThreePlugins_1_plugin_NotSupported_ServerConfig(void);
void GSA_Test_GSA_API_SearchStart_ThreePlugins_DLNA_New_callback(void);
void GSA_Test_GSA_API_SearchStart_ThreePlugins_2plugin_SameSource(void);


void GSA_Test_Search_Start_Stop_NormalEx(void);
void GSA_Test_GSA_API_SearchStart_Multiple_PluginsEx(void);

void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_with_plain_string(void);
void GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_for_Multiple_DLNA_ResultElem_Type(void);

void GSA_Test_GSA_API_SearchStart_ThreePlugins_2plugin_SameSource_with_Aggregation_done_by_gsa(void);
void GSA_Test_GSA_API_SearchStart_MultiplePlugins_OnePluginWentOffline_WhileRetrieval(void);
void GSA_Test_GSA_API_SearchStart_ThreePlugins_1plugin_not_validated_offline_with_Aggregation_done_by_gsa(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_LogicalChNumber(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_PopularityRating(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_ExhibitionTime(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Downloadendtime(void);
void GSA_Test_GSA_API_SearchStart_Two_Plugins_With_Source_Order_Capability_Not_Supported(void);
void GSA_Test_GSA_API_SearchStart_Two_plugins_samesource_with_different_search_source(void);
void GSA_Test_GSA_API_SearchStart_Single_Plugin_Sort_Recorded_Duration(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_SetTwoSearchTargetList(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_SetOneSearchTargetList(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_SetOneInvalidSearchTargetList(void);

void GSA_Test_GSA_API_SearchStart_Normal_GetResults_From_RemoteServer(void);
void GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_SeriesFirst(void);
void GSA_Test_GSA_API_SearchStart_Fail(void);

void GSA_Test_GSA_API_SearchStart_Async_Retrieval_Skip_Count(void);
void GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin1Failure(void);
void GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin1CbFailure(void);
void GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin1CbTimeout(void);
void GSA_Test_GSA_API_SearchStart_Async_Retrieval_MultiPlugin(void);
void GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin2Failure(void);
void GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin2CbFailure(void);
void GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin2CbTimeout(void);
void GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin3_Skip_Supported(void);

/********* AUTO COMPLETE*******/

void Test_GSA_API_CreateDestroyAutoCompleteSession(void);
void Test_GSA_API_CreateDestroyInvalidAutoCompleteSession(void);
void GSA_Test_GSA_API_AutoComplete_Create_Destroy_Session(void);
void GSA_Test_GSA_API_AutoComplete_Repeated_Create_Destroy_Session(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults(void);
void GSA_Test_GSA_API_AutoCompleteCreateSession_InvalidSource(void);
void GSA_Test_GSA_API_AutoCompleteStop_Normal(void);
void GSA_Test_GSA_API_AutoCompleteStart_Stop_Start(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_NextChar(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_NextChar_not_req(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins_Complete(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_TimeOut_All_Plugin(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_OnePlugin_TimeOut(void);
void GSA_Test_GSA_API_AC_Start_Normal_GetResults_Multiple_plugins_Complete_Less_Results_OnePlugin_TimeOut();
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SearchInOnePlugIn_TimerExpiredAndResultsNotifiedASameTime(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_No_Plugin_TimeOut(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins_Complete_with_next_char(void);
void GSA_Test_GSA_API_AutoCompleteStart_InvalidString(void);
void GSA_Test_GSA_API_AutoCompleteStart_Multiple_plugins_GetParamBaghandle(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_STOP_All(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_STOP_One_failed(void);
void GSA_Test_GSA_API_AutoComplete_Repeated_Create_Destroy_Session_Parambag_Destroyed_before_destroy_session(void);
void GSA_Test_GSA_API_AutoCompleteStart_Multiple_plugins_GetParamBaghandle_with_plain_string(void);
void GSA_Test_GSA_API_AutoCompleteStart_Normal_Two_plugins_Repeated_For_5_Times_SystemString(void);


/********* Query test cases*******/
void GSA_Test_Query_Normal_Start_Retrieve_Integers(void);
void GSA_Test_Query_Normal_Start_Retrieve_IntegersEx(void);

void GSA_Test_Query_Normal_Start_Retrieve_System_String(void);
void GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins(void);
void GSA_Test_Query_Normal_Start_Retrieve_System_String_Multiple_plugins(void);

void GSA_Test_Query_Normal_Start_Retrieve_Integers_Nb_Param(void);
void GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins_Nb_Param(void);
void GSA_Test_Query_Normal_Repeated_Start_Close(void);

void GSA_Test_Query_Normal_Start_Retrieve_Integer_More_Plugins_WithSameData(void);
void GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins_one_plugin_fail(void);
void GSA_Test_Query_Normal_Start_Retrieve_Integer_FailedFromOnePlugins(void);
void GSA_Test_Query_Normal_Start_Retrieve_Integer_FailedFromMultiplePlugins(void);
void GSA_Test_Query_Normal_Start_Retrieve_IntegersForAggregateData(void);
void GSA_Test_Query_Normal_Start_Retrieve_IntegersForAggregateDataWith_Diff_SortKey(void);

void GSA_Test_Query_Normal_Start_Retrieve_Integers_for_Descending_Sorting_Order(void);
void GSA_Test_Query_Normal_Start_fail(void);


int GSA_PARAMMGR_ParameterBagCreate(int*);

int suite_dummy_init_func(void);
int suite_dummy_cleanup_func(void);

void GSA_CUNIT_Task(void *payload);

void GSA_Run_Tests(void);
void GSA_TEST_Run_Cases(void);
void GSA_Set_Result_Format(char* );


