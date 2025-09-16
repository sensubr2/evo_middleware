/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : test_runner.c
 *       Author       : ShrinivasK,
 *       Created      : 10/20/2014 02:18:05 PM
 *       Originated   :
 *       Description  :
 *
 ******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

#include "Basic.h"

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

typedef enum {
    /* 00 */ PPM_TEST_APIS,
    /* 01 */ PPM_TEST_SCHED_BOOKING,
    PPM_TEST_MAX                /* always maintain last position for this enum */
} TEST_SUITE_ID;

typedef CU_SuiteInfo *(*TSuiteGetter_t)(void);

typedef struct {
    TEST_SUITE_ID           id;
    TSuiteGetter_t          fn_getSuite;
} TestSuites_t;


extern CU_SuiteInfo *get_ppm_schedbook_tests(void);

TestSuites_t ppm_test_suites[] =
{
    {PPM_TEST_APIS,         get_ppm_schedbook_tests}
};

static int findIdxInList(int *list, int size, int val)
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
    static CU_SuiteInfo run_suites[PPM_TEST_MAX + 1] = { 0 };
    int run_select[PPM_TEST_MAX + 1] = {0};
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

    OSInit();

    for (idx = 0; idx < NELEMENTS(ppm_test_suites); idx++)
    {
        is_select = 0;
        if (run_select_cnt == 0)
        {
            is_select = 1;
        }
        else
        {
            /* I am not much worried about performance,
               let the loop run for all indexes */
            is_select = findIdxInList(run_select, run_select_cnt, idx);
        }

        if (is_select)
        {
            memcpy(&run_suites[l_idx++], ppm_test_suites[idx].fn_getSuite(),
                   sizeof(CU_SuiteInfo));
        }
    }

    if (CU_register_suites(run_suites))
    {
        fprintf(stderr, "Register suites failed - %s ", CU_get_error_msg());
        exit(1);
    }

    CU_basic_set_mode(CU_BRM_VERBOSE);
    //CU_basic_run_tests();
    CU_automated_run_tests();

    number_tests_failed = (int) CU_get_number_of_tests_failed();
    printf("************************************************************\n");
    printf("******************** %d TEST(S) FAILED *********************\n",
           number_tests_failed);
    printf("************************************************************\n");
    CU_basic_show_failures(CU_get_failure_list());

    printf("\n\n");

    CU_cleanup_registry();

    return 0;
}

