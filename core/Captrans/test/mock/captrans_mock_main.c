#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
//#include <ucos.h>
#include <semaphore.h>

#include "Basic.h"
#include "captrans_common.h"

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

extern CU_SuiteInfo* get_captrans_initialisation_tests(void);
extern CU_SuiteInfo *get_captrans_decode_dvb_tests(void);
extern CU_SuiteInfo* get_captrans_util_tests(void);
extern CU_SuiteInfo* get_captrans_output_tests(void);
extern CU_SuiteInfo* get_captrans_http_tests(void);
extern CU_SuiteInfo* get_captrans_end2end_tests(void);
extern CU_SuiteInfo* get_captrans_control_tests(void);
extern CU_SuiteInfo* get_captrans_encode_tests(void);

typedef enum {
        CAPTRANS_UTIL_TEST,
        CAPTRANS_DECODE_DVB_TEST,
        CAPTRANS_HTTP_TEST,
        CAPTRANS_OUTPUT_TEST,
        CAPTRANS_CONTROL_TEST,
        CAPTRANS_ENCODE_TEST,
        CAPTRANS_END2END_TEST,
        CAPTRANS_TEST_MAX
} Captrans_TEST_SUIT_INDEX;

typedef CU_pSuite *(*TSuiteGetter_T)(void);

typedef struct {
    Captrans_TEST_SUIT_INDEX     idx;
    TSuiteGetter_T          fn_getSuite;
} SUIT_BUNDLER;

SUIT_BUNDLER allSuites[] = {
    {CAPTRANS_UTIL_TEST, get_captrans_util_tests},
    {CAPTRANS_CONTROL_TEST, get_captrans_control_tests},
    {CAPTRANS_OUTPUT_TEST, get_captrans_output_tests},
    {CAPTRANS_DECODE_DVB_TEST, get_captrans_decode_dvb_tests},
    {CAPTRANS_HTTP_TEST, get_captrans_http_tests},
    {CAPTRANS_ENCODE_TEST, get_captrans_encode_tests}
   // {CAPTRANS_END2END_TEST, get_captrans_end2end_tests}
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
    static CU_SuiteInfo run_suites[CAPTRANS_TEST_MAX + 1] = { 0 };
    int run_select[CAPTRANS_TEST_MAX + 1] = {0};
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

     if (CAPTRANS_STATUS_OK == Captrans_CUNIT_Init())
     {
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

        CU_automated_run_tests();

        number_tests_failed = (int) CU_get_number_of_tests_failed();
        printf("************************************************************\n");
        printf("******************** %d TEST(S) FAILED *********************\n",
               number_tests_failed);
        printf("************************************************************\n");
        CU_basic_show_failures(CU_get_failure_list());

        printf("\n\n");

        CU_cleanup_registry();
    }
    else
    {
        printf("\n Init Failed! Hence not starting any testcases \n");
    }

    return (0);
}

