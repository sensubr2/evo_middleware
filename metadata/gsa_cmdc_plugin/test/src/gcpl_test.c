/*
*    Copyright (c) NDS Limited 2010
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*    any other associated intellectual property rights are vested in
*    NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*    Use of this material without an express licence from NDS Limited
*    shall be an infringement of copyright and any other intellectual
*    property rights that may be incorporated with this material.
*/

#include <stdio.h>

#include "CUnit.h"

#include "diag_log.h"
#include "cmdc_test.h"
#include "memman_api.h"

#include "gcpl_test.h"
#include "cmdc_v2_plugin_test.h"

extern int cmdc_init_suite(void);
extern int cmdc_clean_suite(void);


/* Global variables */
MEMMAN_API_MemoryPoolHandle *f_gcpl_test_mem_pool_handle = NULL;

typedef struct GCPL_TEST_CASE_INFO_
{
    const char CMDCv2PluginTestCaseName[200];           /*!< @GCPL Test case name */
    const CU_TestFunc CMDCv2PluginTest;                 /*!< @GCPL Test case */
}GCPL_TEST_CASE_INFO;

static GCPL_TEST_CASE_INFO f_CMDCv2PluginTestInfo[] =
{
    {"1.1 CMDC V2 PLUGIN TEST MEMORY INIT", GCPL_TEST_memory_init_cunit},
    {"1.2 CMDC V2 PLUGIN INIT", GCPL_TEST_init_cunit},

    /* List of Search test cases */
    {"2.1 CMDC V2 PLUGIN-Set SEARCH Set lang config", GCPL_TEST_search_int_filter_set_lang_config_cunit},
    {"2.2 CMDC V2 PLUGIN-Set SEARCH Set lang string", GCPL_TEST_search_int_filter_set_lang_string_cunit},
    {"2.3 CMDC V2 PLUGIN-Set SEARCH Set Int Sub-Genre filter", GCPL_TEST_search_int_sub_genre_filter_cunit},
    {"2.4 CMDC V2 PLUGIN-Set SEARCH Int filter Sort Relevancy", GCPL_TEST_search_int_filter_sort_relevancy_cunit},
    {"2.5 CMDC V2 PLUGIN-Set SEARCH Int filter Sort Relevancy Library", GCPL_TEST_search_int_filter_sort_relevancy_search_origin_library_cunit},
    {"2.6 CMDC V2 PLUGIN-Set SEARCH Int filter Sort Relevancy Headend Specific", GCPL_TEST_search_int_filter_sort_relevancy_headend_specific_cunit},
    {"2.7 CMDC V2 PLUGIN-Set SEARCH Int filter Sort Start Time", GCPL_TEST_search_int_filter_sort_start_time_cunit},
    {"2.8 CMDC V2 PLUGIN-Set SEARCH Int filter Sort Result Name", GCPL_TEST_search_int_filter_sort_result_name_cunit},
    //{"2.9 CMDC V2 PLUGIN-Set SEARCH Int filter with DVR source", GCPL_TEST_search_int_filter_sort_result_name_source_dvr_cunit},
    {"2.10 CMDC V2 PLUGIN-Set SEARCH String filter Sort Result Name", GCPL_TEST_search_string_filter_result_name_cunit},
    {"2.11 CMDC V2 PLUGIN-Set SEARCH String filter keyword", GCPL_TEST_search_string_filter_keyword_sort_cunit},
    {"2.12 CMDC V2 PLUGIN-Set SEARCH String filter synopsis", GCPL_TEST_search_string_filter_synopsis_sort_cunit},
    {"2.13 CMDC V2 PLUGIN-Set SEARCH String filter title sort", GCPL_TEST_search_string_filter_title_sort_cunit},
    {"2.14 CMDC V2 PLUGIN-Set SEARCH Set Locator SI", GCPL_TEST_Set_locator_SI_SEARCH_cunit},
    {"2.15 CMDC V2 PLUGIN-Set SEARCH sources", GCPL_TEST_search_sources_cunit},
    {"2.16 CMDC V2 PLUGIN-Set SEARCH configuration only", GCPL_TEST_set_search_configuration_only_cunit},
    {"2.17 CMDC V2 PLUGIN-Set SEARCH Int and String type filter", GCPL_TEST_search_int_string_filter_cunit},
    {"2.18 CMDC V2 PLUGIN-Set SEARCH check primary relevancy sort", GCPL_TEST_search_int_filter_sort_relevancy_primary_cunit},
    {"2.19 CMDC V2 PLUGIN-Set SEARCH check invalid relevancy sort", GCPL_TEST_search_int_filter_sort_relevancy_invalid_cunit},
    {"2.20 CMDC V2 PLUGIN-Set SEARCH check results", GCPL_TEST_search_set_int_filter_check_results_cunit},
    {"2.21 CMDC V2 PLUGIN-Set SEARCH start stop normal", GCPL_TEST_Start_Stop_SEARCH_cunit},
    {"2.22 CMDC V2 PLUGIN-Set SEARCH start complete stop search", GCPL_TEST_negative_Start_complete_Stop_SEARCH_cunit},
    {"2.23 CMDC V2 PLUGIN-Set SEARCH check availability status", GCPL_TEST_search_int_filter_check_availability_status_cunit},
    {"2.24 CMDC V2 PLUGIN-Set SEARCH Sort Rel ClassId", GCPL_TEST_search_int_filter_sort_relevancy_search_origin_classid_cunit},
    {"2.25 CMDC V2 PLUGIN-Set SEARCH Canal Sort Rel ClassId", GCPL_TEST_search_int_filter_sort_relevancy_search_origin_classid_canal_cunit},
    {"2.26 CMDC V2 PLUGIN-Set  SEARCH Int filter sort undefined", GCPL_TEST_search_int_filter_sort_undef_cunit},

    /* List of Autocomplete test cases */
    {"3.1 CMDC V2 PLUGIN-Set AC create destroy normal", GCPL_TEST_Parameter_Create_Destroy_AC_cunit},
    {"3.2 CMDC V2 PLUGIN-Set AC start stop normal", GCPL_TEST_AC_start_stop_cunit},
    {"3.3 CMDC V2 PLUGIN-Set AC language support", GCPL_TEST_AC_lang_start_stop_cunit},
    {"3.4 CMDC V2 PLUGIN-Set AC string language support", GCPL_TEST_AC_string_lang_start_stop_cunit},
    {"3.5 CMDC V2 PLUGIN-Set AC configuration only", GCPL_TEST_set_AC_configuration_only_cunit},
    {"3.6 CMDC V2 PLUGIN-Set AC multiple start stop", GCPL_TEST_AC_start_stop_multiple_AC_start_cunit},
    {"3.7 CMDC V2 PLUGIN-Set AC next char input full word", GCPL_TEST_input_full_word_next_char_support_cunit},
    {"3.8 CMDC V2 PLUGIN-Set AC next char support non-empty string", GCPL_TEST_next_char_support_cunit},
    {"3.9 CMDC V2 PLUGIN-Set AC next char support empty string", GCPL_TEST_next_char_support_empty_string_cunit},
    {"3.10 CMDC V2 PLUGIN-Set SEARCH Filter ClassId", GCPL_TEST_search_int_filter_sort_classid_cunit},
    {"3.11 CMDC V2 PLUGIN-Set SEARCH Canal Filter ClassId", GCPL_TEST_search_int_filter_sort_classid_canal_cunit},

    /* List of Query test cases */
    {"4.1 CMDC V2 PLUGIN-Set Query normal", GCPL_TEST_Parameter_Query_normal_cunit},
    {"4.2 CMDC V2 PLUGIN-Set Query Audio language facet", GCPL_TEST_Parameter_Query_audio_lang_facet_cunit},
    {"4.3 CMDC V2 PLUGIN-Set Query test multiple requests", GCPL_TEST_search_filter_test_multiple_requests_cunit},
    {"4.4 CMDC V2 PLUGIN-Set Query Broadcast Date Time facet", GCPL_TEST_Parameter_Query_broadcast_date_time_facet_cunit},

    {"1.3 CMDC V2 PLUGIN TERM", GCPL_TEST_term_cunit},
    {"1.4 CMDC V2 PLUGIN TEST MEMORY TERM", GCPL_TEST_memory_term_cunit}
};


CU_ErrorCode GCPL_TEST_add_test_suite(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax = 0U;

    CMDC_TEST_DECLARE_FUNC(("GCPL_TEST_add_test_suite"));

    /* add GSA CMDC V2 Plugin suite to the registry */
    pSuite = CU_add_suite("31 GSA CMDC V2 PLUGIN TESTCASES", cmdc_init_suite, cmdc_clean_suite);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    /* Adding gcpl test cases to the suite */
    lMax = sizeof(f_CMDCv2PluginTestInfo)/sizeof(f_CMDCv2PluginTestInfo[0]);

    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, f_CMDCv2PluginTestInfo[lCount].CMDCv2PluginTestCaseName, f_CMDCv2PluginTestInfo[lCount].CMDCv2PluginTest))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

