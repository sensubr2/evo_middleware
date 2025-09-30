#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ucos.h>
#include <semaphore.h>

#include "Basic.h"

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

typedef enum {
    /* 00 */DPA_SVC_LIST_TEST,
            DPA_CNT_LIST_TEST,
            DPA_CNT_FACET_TEST,
            DPA_BOOK_MARK_TEST,
            DPA_PPS_API_TEST,
            DPA_RCMND_LIST_TEST,
            DPA_UPM_HH_TEST,
            DPA_UPM_USER_PROF_TESTS,
            DPA_JPU_TEST,
            DPA_REF_LIB_PLANNER_TESTS,
            DPA_REF_USER_PROFILE_TESTS,
            DPA_REF_CHANNELS_TESTS,
            DPA_REF_CONTENT_INSTANCES_TESTS,
            DPA_USB_CONTENT_LISTING_TESTS,
            DPA_RAL_TESTS,
            DPA_REF_GRID_TESTS,
            DPA_MHC_TESTS,
        DP_TEST_MAX /* always maintain last position for this enum */
} DP_TEST_SUIT_INDEX;

typedef CU_pSuite *(*TSuiteGetter_T)(void);

typedef struct {
    DP_TEST_SUIT_INDEX     idx;
    TSuiteGetter_T          fn_getSuite;
} SUIT_BUNDLER;

#ifndef ENABLE_LEGACY_VSOAPI_SUPPORT
extern CU_SuiteInfo * get_svc_list_tests(void);
extern CU_SuiteInfo * get_cnt_list_tests(void);
extern CU_SuiteInfo * get_cnt_facet_tests(void);
#ifdef ENABLE_RCE_SUPPORT
extern CU_SuiteInfo * get_book_mark_tests(void);
#endif
extern CU_SuiteInfo * get_pps_api_tests(void);
extern CU_SuiteInfo * get_rcmnd_list_tests(void);
extern CU_SuiteInfo * get_json_parser_tests(void);
extern CU_SuiteInfo * get_upm_household_tests(void);
extern CU_SuiteInfo * get_upm_userprofile_tests(void);
#endif

#ifdef ENABLE_REF_API_SUPPORT
extern CU_SuiteInfo * get_ref_lib_planner_tests(void);
extern CU_SuiteInfo * get_ref_user_profile_tests(void);
extern CU_SuiteInfo * get_ref_channels_tests(void);
extern CU_SuiteInfo * get_ref_content_instances_tests();
extern CU_SuiteInfo * get_usb_content_listing_tests();
#ifdef ENABLE_IBSI_SUPPORT
extern CU_SuiteInfo * get_ref_grid_tests(void);
#endif
#endif

#ifdef IP_REF_SI_CLIENT
extern CU_SuiteInfo * get_ral_tests();
#endif

#ifdef ENABLE_INFINITE_UX_SUPPORT
CU_SuiteInfo * get_mw_booking_info_tests(void);
#endif

SUIT_BUNDLER allSuites[] = {
#ifdef ENABLE_REF_API_SUPPORT
   {DPA_REF_LIB_PLANNER_TESTS, get_ref_lib_planner_tests},
   {DPA_REF_USER_PROFILE_TESTS, get_ref_user_profile_tests},
   {DPA_REF_CHANNELS_TESTS, get_ref_channels_tests},
   {DPA_REF_CONTENT_INSTANCES_TESTS,  get_ref_content_instances_tests},
   {DPA_USB_CONTENT_LISTING_TESTS,  get_usb_content_listing_tests},
#ifdef ENABLE_IBSI_SUPPORT
   {DPA_REF_GRID_TESTS, get_ref_grid_tests},
#endif
#endif
#ifndef ENABLE_LEGACY_VSOAPI_SUPPORT
    {DPA_SVC_LIST_TEST,         get_svc_list_tests},
    {DPA_CNT_LIST_TEST,         get_cnt_list_tests},
    {DPA_CNT_FACET_TEST,        get_cnt_facet_tests},
#ifdef ENABLE_RCE_SUPPORT
    {DPA_BOOK_MARK_TEST,        get_book_mark_tests},
    {DPA_PPS_API_TEST,          get_pps_api_tests},
    {DPA_RCMND_LIST_TEST,       get_rcmnd_list_tests},
    {DPA_UPM_HH_TEST,           get_upm_household_tests},
    {DPA_UPM_USER_PROF_TESTS,   get_upm_userprofile_tests},
    {DPA_JPU_TEST,              get_json_parser_tests},
#endif
#endif
#ifdef IP_REF_SI_CLIENT
	{DPA_RAL_TESTS,              get_ral_tests},
#endif
#ifdef ENABLE_INFINITE_UX_SUPPORT
    {DPA_MHC_TESTS, get_mw_booking_info_tests}
#endif
};

int findIdxInList(int *list, int size, int val)
{
    int idx = 0U;
    int is_present = 0U;

    for (idx = 0; idx < size; idx++)
    {
        if (list[idx] == val)
        {
            is_present = 1U;
            break;
        }
    }

    return is_present;
}

int main(int argc, char *argv[])
{
    CU_pSuite pSuite = NULL;
    int number_tests_failed = 0;
    int idx = 0; int l_idx = 0;
    static CU_SuiteInfo run_suites[DP_TEST_MAX + 1] = { 0 };
    int run_select[DP_TEST_MAX + 1] = {0};
    int run_select_cnt = 0;
    uint8_t is_select = 0;

    if (argc > 1)
    {
        for (idx = 0; idx < argc - 1; idx++)
        {
            run_select[idx] = atoi(argv[idx + 1]);
        }
        run_select_cnt = idx;
    }

    /*  initialize the CUnit test registry */
    if (CUE_SUCCESS != CU_initialize_registry())
        return CU_get_error();

    DB_CUNIT_Init();

    for (idx = 0; idx < NELEMENTS(allSuites); idx++)
    {
        is_select = 0;
        if (run_select_cnt == 0)
        {
            is_select = 1;
        }
        else
        {
            /* I am not much worried about performance, let the loop run for all indexes */
            is_select = findIdxInList(run_select, run_select_cnt, idx);
        }

        if (is_select)
        {
            memcpy(&run_suites[l_idx++], allSuites[idx].fn_getSuite(),
                   sizeof(CU_SuiteInfo));
        }
    }

    if (CU_register_suites(run_suites))
    {
        fprintf(stderr, "Register suites failed - %s ", CU_get_error_msg());
        exit(1);
    }

    //CU_basic_set_mode(CU_BRM_VERBOSE);
    //CU_basic_run_tests();
    CU_automated_run_tests();

    number_tests_failed = (int) CU_get_number_of_tests_failed();
    printf("************************************************************\n");
    printf("******************** %d TEST(S) FAILED *********************\n",
           number_tests_failed);
    printf("************************************************************\n");
    //CU_basic_show_failures(CU_get_failure_list());

    printf("\n\n");

    CU_cleanup_registry();

    return (0);
}

