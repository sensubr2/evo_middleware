/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IRIS-IMPL
*  Task/Module Name    :  test
*  File Name           :  iris-impl-test-main.c
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/
#include <time.h>
#include <limits.h>
#include <unistd.h> /* For getcwd() */
#include <stdint.h>
#include <stdbool.h>
#include <sys/ptrace.h> /* For ptrace() system call */

#include "iris-impl-test-suite.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define CUNIT_TEST_OUTPUT_PREFIX    "iris-impl"

#define PATH_MAX_LEN                (1000U)

typedef CU_ErrorCode (*TEST_SUITE_CONFIG) (CU_SuiteInfo *p_suite_info,
                                           const char *p_test_name_filter);

typedef struct _TEST_SUITE_INFO {
    TEST_SUITE_CONFIG p_suite_config_func;
    CU_SuiteInfo cu_suite_info;
} TEST_SUITE_INFO;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static bool f_is_debugger_attached = false;

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
// DECLARE_SAFEC_HANDLERS

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */
/* Utility function to build and add a qualifed suite name */
CU_ErrorCode IRIS_IMPL_TEST_AddSuiteWithTests(
                                CU_SuiteInfo *p_suite_info,
                                const char* pTestNameFilter,
                                CU_TestInfo *pSuiteTests, uint32_t numSuiteTests)
{
    uint32_t testIdx;
    CU_pSuite pSuite = NULL;

    /* Add suite only if we have atleast one test to add in the suite */
    for (testIdx = 0u; testIdx < numSuiteTests; testIdx++)
    {
        if ((pTestNameFilter == NULL) ||
            /* #@Skip SafeC@#: 1st param is from argv and 2nd param is string literal */
            (0 == strcmp(pTestNameFilter, pSuiteTests[testIdx].pName)))
        {
            pSuite = CU_add_suite_with_setup_and_teardown(p_suite_info->pName,
                                                p_suite_info->pInitFunc,
                                                p_suite_info->pCleanupFunc,
                                                p_suite_info->pSetUpFunc,
                                                p_suite_info->pTearDownFunc);
            if (NULL == pSuite)
            {
                TEST_LOG_ERROR("CU_add_suite_with_setup_and_teardown(%s) failed",
                                p_suite_info->pName);
                return CUE_SINIT_FAILED;
            }

            break;
        }
    }

    if (pSuite)
    {
        for (testIdx = 0u; testIdx < numSuiteTests; testIdx++)
        {
            if ((pTestNameFilter == NULL) ||
                /* #@Skip SafeC@#: 1st param is from argv and 2nd param is string literal */
                (0 == strcmp(pTestNameFilter, pSuiteTests[testIdx].pName)))
            {
                if (NULL == CU_add_test(pSuite, pSuiteTests[testIdx].pName, pSuiteTests[testIdx].pTestFunc))
                {
                    TEST_LOG_ERROR("CU_add_test(%s) failed", pSuiteTests[testIdx].pName);
                    return CUE_NOTEST;
                }
            }
        }
    }

    return CUE_SUCCESS;
}

void IRIS_IMPL_TEST_SleepMilli(uint32_t sleep_time_ms)
{
    struct timespec delay;

    delay.tv_sec = sleep_time_ms / 1000u;
    delay.tv_nsec = (sleep_time_ms % 1000u) * 1000u * 1000u;
    if (0 != nanosleep(&delay, NULL))
    {
        TEST_LOG_ERROR("nanosleep FAILED");
    }
}

bool TEST_IsDebuggerAttached(void)
{
    return f_is_debugger_attached;
}

static void Test_CheckIfDebuggerAttached(void)
{
    /* https://stackoverflow.com/questions/3596781/how-to-detect-if-the-current-process-is-being-run-by-gdb */
    if (ptrace(PTRACE_TRACEME, 0, NULL, 0) == -1)
    {
        TEST_LOG_MIL("Running under GDB/Debugger !");
        f_is_debugger_attached = true;
    }
}

/******************************************************************************
 Function:      main
 Description:   Kicks off the IRIS-IMPL CUnit tests..
 ******************************************************************************/
int main(int argc, char **argv)
{
    char curr_path[PATH_MAX_LEN];
    int test_result;
    char* pSuiteNameFilter = NULL;
    char* pTestNameFilter = NULL;
    int arg_idx;
    uint32_t suite_idx;

    TEST_SUITE_INFO suites[] = {
        /**
         * Suite 01: Validate IRIS-IMPL Init/Term use cases
         */
        {
            IRIS_IMPL_Suite01_InitTerm,                  /* Suite config function */
            {                                           /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite01_InitTerm),  /* Suite name */
                NULL,                                   /* Suite Initialize */
                NULL,                                   /* Suite Cleanup */
                NULL,                                   /* Test SetUp */
                NULL                                    /* TearDown */
            }
        },

        /**
         * Suite:2 Validate IRIS-IMPL log utils use cases
         */
        {
            IRIS_IMPL_Suite02_Logger,                    /* Suite config function */
            {                                           /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite02_Logger),    /* Suite name */
                NULL,                                   /* Suite Initialize */
                NULL,                                   /* Suite Cleanup */
                NULL,                                   /* Test SetUp */
                NULL                                    /* TearDown */
            }
        },

        /**
         * Validate iris-mpl-data-serv-disc.c module in isolation
         */
        {
            IRIS_IMPL_Suite_NITUpdate,                       /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite_NITUpdate),       /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

        /**
         * Suite 03: Validate implementation of IRIS-MPL-LIVE MPL layer EVENTS
         */
        {
            IRIS_IMPL_Suite03_LiveEvents,                /* Suite config function */
            {                                           /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite03_LiveEvents),/* Suite name */
                NULL,                                   /* Suite Initialize */
                NULL,                                   /* Suite Cleanup */
                NULL,                                   /* Test SetUp */
                NULL                                    /* TearDown */
            }
        },

        /**
         * Suite:4 Validate IRIS-IMPL log utils use cases
         */
        {
            IRIS_IMPL_Suite04_MemUtil,                   /* Suite config function */
            {                                           /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite04_MemUtil),   /* Suite name */
                NULL,                                   /* Suite Initialize */
                NULL,                                   /* Suite Cleanup */
                NULL,                                   /* Test SetUp */
                NULL                                    /* TearDown */
            }
        },

        /**
        * Suite:5 Validate IRIS-IMPL Thread utils
        */
        {
            IRIS_IMPL_Suite05_ThreadUtil,                   /* Suite config function */
            {                                              /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite05_ThreadUtil),   /* Suite name */
                NULL,                                      /* Suite Initialize */
                NULL,                                      /* Suite Cleanup */
                NULL,                                      /* Test SetUp */
                NULL                                       /* TearDown */
            }
        },

       /**
         * Suite:6 Validate implementation of IRIS-MPL-TIME MPL layer EVENTS
         */
        {
            IRIS_IMPL_Suite05_IrisMplTime,                /* Suite config function */
            {                                           /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite05_IrisMplTime),/* Suite name */
                NULL,                                   /* Suite Initialize */
                NULL,                                   /* Suite Cleanup */
                NULL,                                   /* Test SetUp */
                NULL                                    /* TearDown */
            }
        },

        /**
         * Suite:7 Validate IRIS-IMPL util module circular-buffer
         */
        {
            IRIS_IMPL_Suite_CircularBuffer,                  /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite_CircularBuffer),  /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

        /**
         * Suite:8 Validate util functions provided by iris-impl-util-pts-utils
         */
        {
            IRIS_IMPL_Suite_PtsUtils,                        /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite_PtsUtils),        /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

        /**
         * Validate util functions provided by iris-impl-util-watchdog
         */
        {
            IRIS_IMPL_Suite_Watchdog,                        /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite_Watchdog),        /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

        /**
         * Validate iris-mpl-live-swtsp-tspush.c module in isolation
         */
        {
            IRIS_IMPL_Suite_SwtspTspush,                     /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite_SwtspTspush),     /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

        /**
         * Validate iris-mpl-data-section.c module in isolation
         */
        {
            IRIS_IMPL_Suite_MplDataSection,                  /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite_MplDataSection),  /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

        /**
         * Validate iris-mpl-infra-probe.c module
         */
         {
            IRIS_IMPL_Suite_IrisMplProbe,                   /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite_IrisMplProbe),   /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },
#if defined(IRIS_DATA_FILTER_ON_SCD_XCONN)
        /**
         * Validate iris-mpl-data acquisition via SCD XCON
         */
         {
            IRIS_IMPL_Suite_ScdXcon,                        /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite_ScdXcon),        /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },
#else
         /*Validate iris-mpl-data acquistion via simple mode*/
         {
            IRIS_IMPL_Suite_ScdSimple,                      /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite_ScdSimple),      /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

#endif
        /**
         * Validate iris-mpl-infra-storage.c module
         */
         {
            IRIS_IMPL_testsuite_Storage,                   /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_testsuite_Storage),   /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

        /**
         * Validate iris-mpl-infra-sysinfo.c module
         */
         {
            IRIS_IMPL_testsuite_SysInfo,                   /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_testsuite_SysInfo),   /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

        /**
         * Validate iris-mpl-infra-ext-fs.c module
         */
#if defined (IRIS_EXTERNAL_FS_SUPPORT)
         {
            IRIS_IMPL_testsuite_ExtFS,                   /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_testsuite_ExtFS),   /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },
#endif /* IRIS_EXTERNAL_FS_SUPPORT */

#if defined (IRIS_FLASH_FS_SUPPORT)
         {
            IRIS_IMPL_testsuite_FFS,                   /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_testsuite_FFS),   /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },
#endif /* IRIS_EXTERNAL_FS_SUPPORT */

#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
        /**
         * Validate iris-mpl-nwm.c module
         */
         {
            IRIS_IMPL_testsuite_nwm,                   /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_testsuite_nwm),   /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

        /**
         * Validate iris-mpl-xml-parser.c module
         */
#ifdef ENABLE_IRIS_MPL_XML_PARSER
         {
            IRIS_IMPL_testsuite_xml_parser,                   /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_testsuite_xml_parser),   /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },
#endif /* ENABLE_IRIS_MPL_XML_PARSER */

        /**
         * Validate iris-mpl-http-wrapper.c module
         */
#ifdef ENABLE_IRIS_MPL_HTTP_WRAPPER
         {
            IRIS_IMPL_testsuite_http,                   /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_testsuite_http),   /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },
#endif /* ENABLE_IRIS_MPL_HTTP_WRAPPER */
        /**
         * Validate Tenantid Changes for IP
         */
        {
            IRIS_IMPL_Suite_TenantIdVerification,                       /* Suite config function */
            {                                               /* CU_SuiteInfo */
                STRINGIZER(IRIS_IMPL_Suite_TenantIdVerification),       /* Suite name */
                NULL,                                       /* Suite Initialize */
                NULL,                                       /* Suite Cleanup */
                NULL,                                       /* Test SetUp */
                NULL                                        /* TearDown */
            }
        },

#endif /* ENABLE_IRIS_MPL_IP_SUPPORT */
    };

    /* crash in case of SafeC violation */
    // INIT_SAFEC_HANDLERS;
    // (void)set_str_constraint_handler_s(abort_handler_s);
    // (void)set_mem_constraint_handler_s(abort_handler_s);

    Test_CheckIfDebuggerAttached();

    printf_s("\n");
    printf_s(("======================================================\n"));
    printf_s(("=============== IRIS-IMPL Test Suite =================\n"));
    printf_s(("======================================================\n"));
    printf_s("\n");

    /* parse command line arguments */
    arg_idx = 1;
    while (arg_idx < argc)
    {
        if (0 == strncmp("--suite-name", argv[arg_idx], sizeof("--suite-name")))
        {
            arg_idx++;
            if (arg_idx < argc)
            {
                TEST_LOG_INFO("Single Suite Filter with name %s", argv[arg_idx]);
                pSuiteNameFilter = argv[arg_idx];
            }
            else
            {
                TEST_LOG_ERROR("missing param for --suite-name");
                return -1;
            }
        }
        else if (0 == strncmp("--test-name", argv[arg_idx], sizeof("--test-name")))
        {
            arg_idx++;
            if (arg_idx < argc)
            {
                TEST_LOG_INFO("Single Test Filter with name %s", argv[arg_idx]);
                pTestNameFilter = argv[arg_idx];
            }
            else
            {
                TEST_LOG_ERROR("missing param for --test-name");
                return -1;
            }
        }
        else
        {
            TEST_LOG_ERROR("Unknown command line parameter %s\n", argv[arg_idx]);
            return -1;
        }

        arg_idx++;
    }


    CU_set_output_filename("./" CUNIT_TEST_OUTPUT_PREFIX);

    if (CUE_SUCCESS != CU_initialize_registry())
    {
        return (int) CU_get_error();
    }

    for (suite_idx = 0u; suite_idx < ARRAY_SIZE(suites); suite_idx++)
    {
        if ((pSuiteNameFilter == NULL) ||
            /* #@Skip SafeC@#: 1st param is from argv and 2nd param is string literal */
            (0 == strcmp(pSuiteNameFilter, suites[suite_idx].cu_suite_info.pName)))
        {
            if (CUE_SUCCESS != suites[suite_idx].p_suite_config_func(
                                            &(suites[suite_idx].cu_suite_info),
                                            pTestNameFilter))
            {
                CU_cleanup_registry();
                return (int) CU_get_error();
            }
        }
    }

    /* Run all tests using the CUnit Basic interface */
    CU_automated_run_tests();

    (void) CU_list_tests_to_file();

    printf_s("\n");
    printf_s("====== Suite Run Summary ======\n");
    printf_s("\t\t Run:    %d\n", CU_get_number_of_suites_run());
    printf_s("\t\t Failed: %d\n", CU_get_number_of_suites_failed());

    printf_s("====== Test Run Summary =======\n");
    printf_s("\t\t Run:    %d\n", CU_get_number_of_tests_run());
    printf_s("\t\t Failed: %d\n", CU_get_number_of_tests_failed());

    printf_s("====== Assertion Summary ======\n");
    printf_s("\t\t Passed: %d\n", CU_get_number_of_successes());
    printf_s("\t\t Failed: %d\n", CU_get_number_of_failures());
    printf_s("\n");

    if (CUE_SUCCESS != CU_get_error())
    {
        test_result = (int) CU_get_error();
    }
    else if ((0u != CU_get_number_of_suites_failed()) ||
             (0u != CU_get_number_of_tests_failed()) ||
             (0u != CU_get_number_of_failures()))
    {
        test_result = -1;
    }
    else
    {
        test_result = 0;
    }

    printf_s("=> CU_get_error(): %d\n", CU_get_error());
    printf_s("=> Results XML: [%s/%s-Results.xml]\n",
             getcwd(curr_path, sizeof(curr_path)),
             CUNIT_TEST_OUTPUT_PREFIX);
    printf_s("=> TestResult: %s\n", (test_result == 0) ? "SUCCESS" : "FAILURE");
    printf_s("\n");

    CU_cleanup_registry();

    return test_result;
}
/*}}} main */

