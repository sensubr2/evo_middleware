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

#ifndef _CMDC_V2_PLUGIN_TEST_H
#define _CMDC_V2_PLUGIN_TEST_H

#include "CUnit.h"

#include "semaphore.h"

#include "gsa.h"
#include "gsa_plugin.h"

typedef enum _mock_gsa_int_availability
{
    GSA_FREE        = 0,
    GSA_ALLOCATED   = 1
}MOCK_GSA_INT_AVAILABILITY;

typedef struct TEST_GSA_PLUGIN_REGISTRY_
{
    GSA_PLUGIN_CLASS test_register_plugin;
    MOCK_GSA_INT_AVAILABILITY state;
}TEST_GSA_PLUGIN_REGISTRY;


/* Global variable declaration */
sem_t    sync_semaphore;
sem_t    f_cmdc_plugin_v2_sem;

/*Global structure to store the Function pointers from V2 Plugin*/
TEST_GSA_PLUGIN_REGISTRY my_f_gsa_pluginmgr_plugin_reg_info;


/* Global variable for gcpl diag */
DIAG_LOG_uiSegmentId_t      g_gcpl_diag_test_id;

#define GCPL_TEST_DBG_ENTER(a)          DIAG_DECLARE_FUNCTION(a) ; do { DIAG_LOG_FN_ENTRY(g_gcpl_diag_test_id) ; } while(0)
#define GCPL_TEST_DBG_INFO(a)           DIAG_LOG_INFO(g_gcpl_diag_test_id,a)
#define GCPL_TEST_DBG_ERROR(a)          DIAG_LOG_ERROR(g_gcpl_diag_test_id,a)
#define GCPL_TEST_DBG_WARN(a)           DIAG_LOG_WARN(g_gcpl_diag_test_id,a)
#define GCPL_TEST_DBG_EXIT(a)           do { DIAG_LOG_FN_EXIT(g_gcpl_diag_test_id,a) ;}while(0)


void *GCPL_test_malloc(uint32_t size);
void GCPL_test_free(void *ptr);

CU_ErrorCode GCPL_TEST_init_cunit(void);
CU_ErrorCode GCPL_TEST_term_cunit(void);
CU_ErrorCode GCPL_TEST_memory_init_cunit(void);
CU_ErrorCode GCPL_TEST_memory_term_cunit(void);

/* Search tests */
CU_ErrorCode GCPL_TEST_search_int_filter_set_lang_config_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_set_lang_string_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_sub_genre_filter_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_search_origin_library_cunit(void);

/* Added the test cases for classification_id configurations... */
CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_search_origin_classid_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_search_origin_classid_canal_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_classid_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_classid_canal_cunit(void);


CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_headend_specific_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_start_time_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_result_name_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_result_name_source_dvr_cunit(void);
CU_ErrorCode GCPL_TEST_search_string_filter_result_name_cunit(void);
CU_ErrorCode GCPL_TEST_search_string_filter_keyword_sort_cunit(void);
CU_ErrorCode GCPL_TEST_search_string_filter_synopsis_sort_cunit(void);
CU_ErrorCode GCPL_TEST_search_string_filter_title_sort_cunit(void);
CU_ErrorCode GCPL_TEST_Set_locator_SI_SEARCH_cunit(void);
CU_ErrorCode GCPL_TEST_search_sources_cunit(void);
CU_ErrorCode GCPL_TEST_set_search_configuration_only_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_string_filter_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_primary_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_relevancy_invalid_cunit(void);
CU_ErrorCode GCPL_TEST_search_set_int_filter_check_results_cunit(void);
CU_ErrorCode GCPL_TEST_Start_Stop_SEARCH_cunit(void);
CU_ErrorCode GCPL_TEST_negative_Start_complete_Stop_SEARCH_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_check_availability_status_cunit(void);
CU_ErrorCode GCPL_TEST_search_int_filter_sort_undef_cunit(void);

/* Autocomplete tests */
CU_ErrorCode GCPL_TEST_Parameter_Create_Destroy_AC_cunit(void);
CU_ErrorCode GCPL_TEST_AC_start_stop_cunit(void);
CU_ErrorCode GCPL_TEST_AC_lang_start_stop_cunit(void);
CU_ErrorCode GCPL_TEST_AC_string_lang_start_stop_cunit(void);
CU_ErrorCode GCPL_TEST_set_AC_configuration_only_cunit(void);
CU_ErrorCode GCPL_TEST_AC_start_stop_multiple_AC_start_cunit(void);
CU_ErrorCode GCPL_TEST_input_full_word_next_char_support_cunit(void);
CU_ErrorCode GCPL_TEST_next_char_support_cunit(void);
CU_ErrorCode GCPL_TEST_next_char_support_empty_string_cunit(void);

/* Advanced search tests */
CU_ErrorCode GCPL_TEST_Parameter_Query_normal_cunit(void);
CU_ErrorCode GCPL_TEST_Parameter_Query_audio_lang_facet_cunit(void);
CU_ErrorCode GCPL_TEST_Parameter_Query_broadcast_date_time_facet_cunit(void);
CU_ErrorCode GCPL_TEST_search_filter_test_multiple_requests_cunit(void);

#endif

