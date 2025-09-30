/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

/* CUnit headers */
#include "Automated.h"

/* If we had the basic or curses modules compiled into CUnit, we could
 * specify what we wanted to run. But we don't (at least on the
 * SYSTEM_COMPOSITE). */
#ifdef HAVE_CU_BASIC
#include "Basic.h"
#endif
#ifdef HAVE_NCURSES
#include "CUCurses.h"
#endif

#include "timeutils.h"
#include "ums_test.h"

#include "systemutil_thread.h"

#ifdef UMS_MEMWATCH

#include "memwatch.h"
#include "memwatch_memman_fake.h"
#include "systemstring.h"
#include "memwatch_sysstring_fake.h"
#include "systemlocator.h"
#include "memwatch_syslocator_fake.h"

#define MEMWATCH_START() memwatch_start()
#define MEMWATCH_STOP() memwatch_stop()

#else

#define MEMWATCH_START()
#define MEMWATCH_STOP()

#endif /* UMS_MEMWATCH */


#ifdef UMS_MEMWATCH
static void memwatch_start(void)
{
    printf("*******************************\n");
    printf("**** Running with memwatch ****\n");
    printf("*******************************\n");
    mwInit();
    mwStatistics(2); /* Gather statistics per line */
    fakeSYSTEMSTRING_InitWrapper();
    fakeSYSTEMLOCATOR_InitWrapper();
}

static void memwatch_stop(void)
{
    int memory_issues = mwTerm();
    int sysstring_leaks = fakeSYSTEMSTRING_TermWrapper();
    int syslocator_leaks = fakeSYSTEMLOCATOR_TermWrapper();

    printf("**************************************\n");
    printf("**** %8d memory leaks        ****\n", memory_issues);
    printf("**** %8d systemstring leaks  ****\n", sysstring_leaks);
    printf("**** %8d systemlocator leaks ****\n", syslocator_leaks);
    printf("**************************************\n");
}
#endif

#include "comp_suites.h"
#include "mod_suites.h"

static SYSTEM_STATUS initProcess(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_THR_Init();

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMUTIL_THR_SetProcessName("UMS_TEST", sizeof("UMS_TEST"));

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            (void)SYSTEMUTIL_THR_Term();
        }
    }

    return status;
}

static void termProcess(void)
{
    (void) SYSTEMUTIL_THR_Term();
}

static CU_pSuite add_suite(const struct CU_SuiteInfo *sinfo)
{
    int j;

    /* At this point we ought to use CU_register_nsuites, but we
     * appear to have a problem with the way it uses va_args
     */
    CU_pSuite suite = CU_add_suite(sinfo->pName,
                                   sinfo->pInitFunc,
                                   sinfo->pCleanupFunc);
    if (suite != NULL)
    {
        for (j = 0; sinfo->pTests[j].pTestFunc != NULL; j++)
        {
            CU_pTest test = CU_add_test(suite,
                                        sinfo->pTests[j].pName,
                                        sinfo->pTests[j].pTestFunc);

            if (test == NULL)
            {
                DBG(("Suite %s, failed to add test %d (%s)\n",
                     sinfo->pName, j, sinfo->pTests[j].pName));
                suite = NULL;
                break;
            }
        }
    }
    else
    {
        DBG(("Failed to add suite %s\n", sinfo->pName));
    }

    return suite;
}

int main(int argc, const char **argv)
{
    CU_pSuite *shandles = NULL;
    unsigned long execute_suite = 0u;
    unsigned int tests_failed = 0u;
    unsigned int tests_passed;
    unsigned int tests_run;
    unsigned int suites_run;
    unsigned int suites_passed;
    bool single_suite = false;
    bool do_module = true;
    bool do_component = true;
    bool execute = true;
    bool valid_args = true;
#ifdef HAVE_NCURSES
    bool interactive = true;
#endif
    const struct CU_SuiteInfo **comp_suites;
    const struct CU_SuiteInfo **mod_suites;
    size_t n_comp_suites;
    size_t n_mod_suites;
    size_t n_suites;

    SYSTEM_STATUS status;

    /* Define BRK_ON_MAIN to get a software breakpoint.
     * Handy for STBS debugging. */
#ifdef BRK_ON_MAIN
    SW_BREAKPOINT();
#endif

    NON_CONST(argv);

    MEMWATCH_START();

    status = initProcess();

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DBG(("initProcess failed (0x%08x).\n", status));
        return -1;
    }

    (void) CU_initialize_registry();

    comp_suites = get_comp_suites();
    mod_suites = get_mod_suites();

    n_comp_suites = get_n_comp_suites();
    n_mod_suites = get_n_mod_suites();

    n_suites = n_comp_suites + n_mod_suites;

    shandles = malloc(sizeof(*shandles) * n_suites);
    if (shandles != NULL)
    {
        if (argc == 2)
        {
            if (strncmp(argv[1], "--module", sizeof("--module")) == 0)
            {
                do_component   = false;
            }
            else if (strncmp(argv[1], "--component", sizeof("--component")) == 0)
            {
                do_module      = false;
            }
#ifdef HAVE_NCURSES
            else if((strncmp(argv[1], "-i", sizeof("-i")) == 0))
            {
                interactive = true;
            }
#endif
            else if (strncmp(argv[1], "--list-suites", sizeof("--list-suites")) == 0)
            {
                size_t i;
                size_t j;

                printf("Component tests\n");
                for (i = 0u; i < n_comp_suites; i++)
                {
                    printf(" [%u] - %s\n", i, comp_suites[i]->pName);
                }

                printf("\nModule tests\n");
                for (j = 0u; j < n_mod_suites; i++, j++)
                {
                    printf(" [%u] - %s\n", i, mod_suites[j]->pName);
                }
                execute = false;
            }
            else
            {
                valid_args = false;
            }
        }
        else if (argc == 3)
        {
            if (strncmp(argv[1], "--suite", sizeof("--suite")) == 0)
            {
                execute_suite = strtoul(argv[2], NULL, 0);

                if (execute_suite < n_suites)
                {
                    single_suite = true;
                }
                else
                {
                    printf("Invalid suite %lu\n", execute_suite);
                    execute = false;
                }
            }
            else
            {
                valid_args = false;
            }
        }
        else
        {
            /* Run all tests */
        }

        if (valid_args == false)
        {
            const char help[] =
                "Without arguments, all test suites will be executed. This is how\n"
                "we expect CI to run this test harness.\n\n"
                "Options:\n"
                " --list-suites List known test suites\n"
                " --suite <N>   Execute suite N. List suites to get the value of N.\n"
                " --component   Execute component tests only\n"
                " --module      Execute module tests only\n"
                " -i Run in interactive mode (requires ncurses)";

            printf("%s [--list-suites]\n", argv[0]);
            printf("%s [--suite <N>]|[--module]|[--component]\n", argv[0]);
            printf("%s [-i]\n", argv[0]);
            printf("\n%s\n", help);
            execute = false;
        }

        if (CreateTimeOffsetFile())
        {
            execute = false;
        }

        if (execute == true)
        {
            bool suite_add_failed = false;

        /* Add test suites */
#ifndef HAVE_CU_BASIC
            if (single_suite == true)
            {
                const struct CU_SuiteInfo **set;

                if (execute_suite >= n_comp_suites)
                {
                    set = mod_suites;
                    execute_suite -= n_comp_suites;
                }
                else
                {
                    set = comp_suites;
                }

                if (add_suite(set[execute_suite]) == NULL)
                {
                    suite_add_failed = true;
                }
            }
            else
#endif
            {
                size_t i = 0u;
                size_t j;

                if (do_component)
                {
                    for (; i < n_comp_suites; i++)
                    {
                        shandles[i] = add_suite(comp_suites[i]);

                        if (shandles[i] == NULL)
                        {
                            suite_add_failed = true;
                            break;
                        }
                    }
                }
                if (do_module)
                {
                    for (j = 0u; j < n_mod_suites; i++, j++)
                    {
                        shandles[i] = add_suite(mod_suites[j]);

                        if (shandles[i] == NULL)
                        {
                            suite_add_failed = true;
                            break;
                        }
                    }
                }
            }

            if (suite_add_failed == false)
            {

                (void) CU_list_tests_to_file();

#ifdef HAVE_CU_BASIC
                if (single_suite)
                {
                    CU_basic_set_mode(CU_BRM_NORMAL);
                    CU_basic_run_suite(shandles[execute_suite]);
                }
                else
#endif
#ifdef HAVE_NCURSES
                if (interactive)
                {
                    CU_curses_run_tests();
                }
                else
#endif
                {

                    CU_automated_run_tests();
                }

                tests_failed = CU_get_number_of_tests_failed();
                tests_run = CU_get_number_of_tests_run();
                tests_passed = tests_run - tests_failed;
                suites_run = CU_get_number_of_suites_run();
                suites_passed = suites_run - CU_get_number_of_suites_failed();

                free(shandles);

                CU_cleanup_registry();

                termProcess();

                printf("Test harness finished.\n");
                printf("%u/%u tests passed.\n", tests_passed, tests_run);
                printf("%u/%u suites passed.\n", suites_passed, suites_run);
                printf("%lu component suites, %lu module suites available.\n",
                       (unsigned long) n_comp_suites,
                       (unsigned long) n_mod_suites);

                MEMWATCH_STOP();

                return (int) tests_failed;
            }
        }
        free(shandles);
    }
    CU_cleanup_registry();
    termProcess();
    MEMWATCH_STOP();

    return -1;
}
