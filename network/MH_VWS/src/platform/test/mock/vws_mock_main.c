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
    /* 00 */ VWS_CCS_TEST_API,
    /* 01 */ VWS_UPM_TEST_API,
    /* 02 */ VWS_JSPA_TEST_API,
    /* 03 */ VWS_DEVICE_TEST_API,
    /* 04 */ VWS_PERIPHERALS_TEST_API,
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
    /* 05 */ VWS_TMS_TEST_API,
#ifdef ENABLE_REF_API_SUPPORT
    /* 06 */ VWS_HOUSEHOLD_CREDENTIAL_TEST_API,
    /* 07 */ VWS_REF_PLANNER_NOTIFICATION_TEST_API,
    /* 08 */ VWS_REF_PLAYOUT_NOTIFICATION_TEST_API,
    /* 09 */ VWS_REF_VOLUME_NOTIFICATION_TEST_API,
#endif
#endif

#ifndef ENABLE_LEGACY_VSOAPI_SUPPORT
    /* 10 */ VWS_PPS_TEST_API,
#endif
#ifdef FEATURE_CMAF
    /* 11 */ VWS_CMAF_1_0_TEST_API,
#endif
#ifdef ENABLE_REF_API_SUPPORT
    /* 12 */ VWS_REF_DEVICES_TEST_API,
    /* 13 */ VWS_REF_LIB_TEST_API,
    /* 14 */ VWS_REF_USR_PROFILES_TEST_API,
    /* 15 */ VWS_REF_PLATFORM_TEST_API,
#ifdef ENABLE_VWS_MEMORY_PROFILING
    /* 16 */ VWS_REF_TEST_API,
#endif
#ifdef FEATURE_PRIVATE_REF_API
    /* 17 */ VWS_REF_PRIVATE_API,
#endif /* FEATURE_PRIVATE_REF_API */
    /* 18 */ VWS_REF_MIDDLEWARE_API,
#endif
    VWS_TEST_MAX                /* always maintain last position for this enum */
} VWS_TEST_SUIT_INDEX;

typedef CU_pSuite *(*TSuiteGetter_T)(void);

typedef struct {
    VWS_TEST_SUIT_INDEX     idx;
    TSuiteGetter_T          fn_getSuite;
} SUIT_BUNDLER;

extern CU_SuiteInfo * get_ccs_api_tests(void);
extern CU_SuiteInfo * get_upm_api_tests(void);
extern CU_SuiteInfo * get_jspa_api_tests(void);
extern CU_SuiteInfo * get_vwsd_api_tests(void);
extern CU_SuiteInfo * get_sp_peripherals_api_tests(void);
#ifndef ENABLE_LEGACY_VSOAPI_SUPPORT
extern CU_SuiteInfo * get_pps_api_tests(void);
#endif

#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
extern CU_SuiteInfo * get_tms_api_tests(void);
#ifdef ENABLE_REF_API_SUPPORT
extern CU_SuiteInfo * get_ref_household_api_tests(void);
extern CU_SuiteInfo * get_planner_notification_api_tests(void);
extern CU_SuiteInfo * get_playout_notification_api_tests(void);
extern CU_SuiteInfo * get_volume_notification_api_tests(void);
#endif
#endif
#ifdef FEATURE_CMAF
extern CU_SuiteInfo * get_cmaf_1_0_api_tests(void);
#endif

#ifdef ENABLE_REF_API_SUPPORT
extern CU_SuiteInfo * get_ref_devices_api_tests(void);
extern CU_SuiteInfo * get_ref_lib_api_tests(void);
extern CU_SuiteInfo * get_ref_user_profiles_api_tests(void);
extern CU_SuiteInfo * get_ref_platform_api_tests(void);
#ifdef ENABLE_VWS_MEMORY_PROFILING
extern CU_SuiteInfo * get_ref_api_tests(void);
#endif
#ifdef FEATURE_PRIVATE_REF_API
extern CU_SuiteInfo * get_ref_private_api_tests(void);
#endif /* FEATURE_PRIVATE_REF_API */
extern CU_SuiteInfo * get_ref_middleware_api_tests(void);

#endif

SUIT_BUNDLER allSuites[] = {
    {VWS_CCS_TEST_API,                  get_ccs_api_tests},
    {VWS_UPM_TEST_API,                  get_upm_api_tests},
    {VWS_JSPA_TEST_API,                 get_jspa_api_tests},
#ifdef FEATURE_VWSD_SUPPORTED
    {VWS_DEVICE_TEST_API,               get_vwsd_api_tests},
#endif
    {VWS_PERIPHERALS_TEST_API,          get_sp_peripherals_api_tests},
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
    {VWS_TMS_TEST_API,               get_tms_api_tests},
#ifdef ENABLE_REF_API_SUPPORT
    {VWS_HOUSEHOLD_CREDENTIAL_TEST_API, get_ref_household_api_tests},
    {VWS_REF_PLANNER_NOTIFICATION_TEST_API, get_planner_notification_api_tests},
    {VWS_REF_PLAYOUT_NOTIFICATION_TEST_API, get_playout_notification_api_tests},
    {VWS_REF_VOLUME_NOTIFICATION_TEST_API, get_volume_notification_api_tests},
#endif
#endif
#ifdef FEATURE_CMAF
    {VWS_CMAF_1_0_TEST_API,             get_cmaf_1_0_api_tests},
#endif
#ifndef ENABLE_LEGACY_VSOAPI_SUPPORT
    {VWS_PPS_TEST_API,                  get_pps_api_tests},
#endif

#ifdef ENABLE_REF_API_SUPPORT
    {VWS_REF_DEVICES_TEST_API,          get_ref_devices_api_tests},
    {VWS_REF_LIB_TEST_API,              get_ref_lib_api_tests},
    {VWS_REF_USR_PROFILES_TEST_API,     get_ref_user_profiles_api_tests},
    {VWS_REF_PLATFORM_TEST_API,         get_ref_platform_api_tests}
#ifdef ENABLE_VWS_MEMORY_PROFILING
    ,{VWS_REF_TEST_API,                  get_ref_api_tests}
#endif
#ifdef FEATURE_PRIVATE_REF_API
    ,{VWS_REF_PRIVATE_API,                  get_ref_private_api_tests}
#endif /* FEATURE_PRIVATE_REF_API */
     ,{VWS_REF_MIDDLEWARE_API,          get_ref_middleware_api_tests}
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
    static CU_SuiteInfo run_suites[VWS_TEST_MAX + 1] = { 0 };
    int run_select[VWS_TEST_MAX + 1] = {0};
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

    VWS_CUNIT_Init();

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

