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
            DPA_SVC_LIST_TEST,
            DPA_CNT_LIST_TEST,
            DPA_SVC_SCH_LIST_TEST,
            DPA_PPS_LIST_TEST,
            DP_TEST_MAX
} DP_TEST_SUIT_INDEX;

typedef CU_pSuite *(*TSuiteGetter_T)(void);

typedef struct {
    DP_TEST_SUIT_INDEX     idx;
    TSuiteGetter_T          fn_getSuite;
} SUIT_BUNDLER;

extern CU_SuiteInfo * get_svc_list_tests(void);
extern CU_SuiteInfo * get_cnt_list_tests(void);
extern CU_SuiteInfo * get_svc_sch_list_tests(void);
extern CU_SuiteInfo * get_pps_list_tests(void);



SUIT_BUNDLER allSuites[] = {
    {DPA_SVC_LIST_TEST,         get_svc_list_tests},
    {DPA_CNT_LIST_TEST,         get_cnt_list_tests},
    {DPA_SVC_SCH_LIST_TEST,     get_svc_sch_list_tests},
    {DPA_PPS_LIST_TEST,         get_pps_list_tests}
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

