#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "content_util.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* API includes */
#include "apippm.h"

#include "Basic.h"

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

typedef enum {
    /* 00 */ PPM_TEST_API,
    /* 01 */ PPM_TEST_SERIES,
    /* 02 */ PPM_TEST_TBR,
    /* 03 */ PPM_TEST_PDL,
    /* 04 */ PPM_TEST_BOOKING_CONFLICT,
    /* 05 */ PPM_TEST_SESSION_CONTROL,
    /* 06 */ PPM_TEST_BOOKMARK,

    PPM_TEST_MAX                /* always maintain last position for this enum */
} RCM_TEST_SUIT_INDEX;

typedef CU_pSuite *(*TSuiteGetter_T)(void);

typedef struct {
    RCM_TEST_SUIT_INDEX     idx;
    TSuiteGetter_T          fn_getSuite;
} SUIT_BUNDLER;


/* All externs go here */
extern CU_SuiteInfo * get_ppm_api_tests(void);
extern CU_SuiteInfo * get_rcm_internal_tests(void);
extern CU_SuiteInfo * get_rcm_reminder_conflict_tests(void);
extern CU_SuiteInfo * get_rcm_record_conflict_tests(void);
extern CU_SuiteInfo *get_ppm_series_tests(void);
extern CU_SuiteInfo *get_ppm_tbr_tests(void);
extern CU_SuiteInfo *get_ppm_booking_conflict_tests(void);
extern CU_SuiteInfo *get_ppm_pdl_tests(void);
extern CU_SuiteInfo *get_ppm_session_control_tests(void);
extern CU_SuiteInfo *get_ppm_bookmark_tests(void);

SUIT_BUNDLER allSuites[] = {
    {PPM_TEST_API,                  get_ppm_api_tests}
    ,{PPM_TEST_SERIES,               get_ppm_series_tests}
    ,{PPM_TEST_TBR,                  get_ppm_tbr_tests}
    ,{PPM_TEST_PDL,                  get_ppm_pdl_tests}
    ,{PPM_TEST_SESSION_CONTROL,      get_ppm_session_control_tests}
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    ,{PPM_TEST_BOOKING_CONFLICT,     get_ppm_booking_conflict_tests}
#endif
#ifdef ENABLE_RCE_SUPPORT
    ,{PPM_TEST_BOOKMARK,             get_ppm_bookmark_tests}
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

