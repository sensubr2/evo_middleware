#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ucos.h>
#include <semaphore.h>

#include "Basic.h"

#include "ns_test_internal.h"

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

typedef enum {
    /* 00 */ NS_API_TEST_API,
             NS_PPM_TEST_API,
             NS_CMAF_TEST_API,
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
             NS_TMS_TEST_API,
#endif
#ifdef ENABLE_REF_API_SUPPORT
             NS_REF_TEST_API,
#endif
             NS_TEST_MAX                /* always maintain last position for this enum */
} NS_TEST_SUIT_INDEX;

typedef CU_pSuite *(*TSuiteGetter_T)(void);

typedef struct {
    NS_TEST_SUIT_INDEX     idx;
    TSuiteGetter_T          fn_getSuite;
} SUIT_BUNDLER;

SUIT_BUNDLER allSuites[] = {
    {NS_API_TEST_API,                  get_ns_api_tests},
    {NS_PPM_TEST_API,                  get_ns_ppm_tests},
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
    {NS_TMS_TEST_API,                  get_ns_tms_tests},
#endif
#ifdef ENABLE_REF_API_SUPPORT
    {NS_REF_TEST_API,                  get_ref_api_tests},
#endif
    {NS_CMAF_TEST_API,                 get_ns_cmaf_tests}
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
    static CU_SuiteInfo run_suites[NS_TEST_MAX + 1] = { 0 };
    int run_select[NS_TEST_MAX + 1] = {0};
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

    NS_CUNIT_Init();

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

