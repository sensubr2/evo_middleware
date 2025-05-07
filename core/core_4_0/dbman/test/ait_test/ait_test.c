/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :AIT CUNIT
*  Task/Module Name    :AIT CUNIT test harness Function Implementation
*  File Name           :ait_test.c
*  Author              :Tuttu Sunny
*  Originated          :29/04/2011
*
*  Description         :This file contains AIT Cunit task related functions
*                       and registering for Cunit.
*
******************************************************************************/
/* ANSI Includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#include "hdifront.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"

/* AIT Mock Includes */
#include "ait_test_internal.h"
#include "ait_mock.h"

/* C-Unit Includes */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "TestRun.h"

/* Macro definitions */
#define AIT_CUNIT_SET_RESULT_PATH          ("/NDS/bin/%s")
#define AIT_CUNIT_NUM_OF_SUITES            (0)     /* currently not used, for future use */
#define AIT_CUNIT_SUITE_FROM               (1)     /* suite start */
#define AIT_CUNIT_SUITE_TO                 (6)     /* suite end */
#define CU_AUTOMATED                        (1)     /* for CUNIT automation for xml report */
#define AIT_CUNIT_TEST_STACK_SIZE     (2048)
#define AIT_CUNIT_PRIORITY            (223)
static ULONG ait_cunit_test_stack[AIT_CUNIT_TEST_STACK_SIZE / 4];

/* Extern Declarations */
extern OS_EVENT *g_ait_start_cunit_sem;
extern UBYTE g_table_ctrl_flags;

/* Static Variables */
static BOOLEAN g_ait_cunit_initialized = FALSE;       /* used for init of ait cunit */

/* STATIC FUNCTION DECLERATIONS */
/* creates ait cunit task */
static AIT_CUNIT_STATUS AIT_CUNIT_Task_Create(void);
/* ait cunit task to trigger test suites and terminate ait cunit task */
static void AIT_CUNIT_Task(void *payload);

/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*****************************************************************************
 * Function Name :  AIT_CUNIT_Set_Result_Format
 *
 * Description   :  To ouput to the file in case of automated and in basic
 *                  to set the mode.
 *
 * Return        :  none
 *
 * Param[in]     :  * test_suite_no - suite number
 *
 *****************************************************************************/
void AIT_CUNIT_Set_Result_Format(char * test_suite_no)
{
    char    cunit_results_file[50];

#ifdef CU_AUTOMATED
    snprintf(cunit_results_file, sizeof(cunit_results_file),
                AIT_CUNIT_SET_RESULT_PATH, test_suite_no);
    CU_set_output_filename(cunit_results_file);
#endif
#ifdef  CU_BASIC
    CU_basic_set_mode( CU_BRM_VERBOSE );
#endif
}

/*****************************************************************************
 * Function Name :  AIT_CUNIT_Run_Tests
 *
 * Description   :  To run testcase and output the result in the form of file
 *                  or console for either automated or basic.
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
void AIT_CUNIT_Run_Tests(void)
{
#ifdef CU_AUTOMATED
    CU_automated_run_tests();       /* runs the registered suites and tests */
    (void) CU_list_tests_to_file(); /* generates the test list XML file */

#endif
#ifdef CU_BASIC
    CU_basic_run_tests();
#endif
}

/*****************************************************************************
 * Function Name :  AIT_CUNIT_Init
 *
 * Description   :  Initialize AIT CUNIT and
 *                  create ait cunit task.
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
void AIT_CUNIT_Init(void)
{
    AIT_CUNIT_STATUS       ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_CUNIT_Init",
                "AIT_CUNIT_Task_Create()"));
    if(g_ait_cunit_initialized != TRUE)
    {
        /* create AIT_CUNIT task */
        ait_cunit_status = AIT_CUNIT_Task_Create();
        if(AIT_CUNIT_STATUS_OK != ait_cunit_status)
        {
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }

        if(AIT_CUNIT_STATUS_OK == ait_cunit_status)
        {
            g_ait_cunit_initialized = TRUE;
        }
    }
}

/*****************************************************************************
 * Function Name :  AIT_CUNIT_InitApplication
 *
 * Description   :  This function register the cunit and intialise the suites,
 *                  its respective testcase and runs all test cases.
 *
 * Return        :  none
 *
 * Param[in]     :  n_suites - currently not used
 * Param[in]     :  suite_from - suite start
 * Param[in]     :  suite_to - suite end
 *
 *****************************************************************************/
void AIT_CUNIT_InitApplication(ULONG n_suites, ULONG suite_from, ULONG suite_to)
{
    UBYTE sem_err = 0;

    if(CUE_SUCCESS == CU_initialize_registry())
    {
        if(TRUE == AIT_CUNIT_AddTestSuite(n_suites, suite_from, suite_to))
        {
            /* Wait till the g_ait_start_cunit_sem is unlocked by the Mock Application */
            OSSemPend(g_ait_start_cunit_sem, 0, &sem_err);

            /* Now Ground the PMT */
            AIT_SET_STATUS(g_table_ctrl_flags, GROUND_PMT);

            /* Run the Test Suites */
            AIT_CUNIT_Run_Tests();

            /* Since test cases are executed, Unground the PMT */
            AIT_RESET_STATUS(g_table_ctrl_flags, GROUND_PMT);

            /* The active test registry is freed, including all stored suites and
            * associated tests. The most recent stored test results are also cleared.
            */
            CU_cleanup_registry();
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_CUNIT_InitApplication",
                        "--ERR-- Failed to initialise AIT CUnit suites"));
        }
    }
    else
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_CUNIT_InitApplication",
                    "--ERR-- Failed to initialise AIT CUnit registry"));
    }
}

/* STATIC FUNCTION IMPLEMENTATIONS */
/*****************************************************************************
 * Function Name :  AIT_CUNIT_Task_Create
 *
 * Description   :  create ait cunit task.
 *
 * Return        :  AIT_CUNIT_STATUS_OK - success
 *                  AIT_CUNIT_STATUS_NOT_OK - failure
 *
 * Param         :  none
 *
 *****************************************************************************/
static AIT_CUNIT_STATUS AIT_CUNIT_Task_Create()
{
    AIT_CUNIT_STATUS       ait_cunit_status = AIT_CUNIT_STATUS_OK;
    OS_STATUS os_status;

    if((os_status = OSAddTask(AIT_CUNIT_Task, AIT_CUNIT_PRIORITY,
                 ait_cunit_test_stack, AIT_CUNIT_TEST_STACK_SIZE)) == OS_NO_ERR)
    {
        /* Success */
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_CUNIT_Task_Create",
                    "OSAddTask() success"));
        ait_cunit_status = AIT_CUNIT_STATUS_OK;
    }
    else {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_CUNIT_Task_Create",
                    "OSAddTask() failed with %d",
                    os_status));

    }
    return (ait_cunit_status);
}

/*****************************************************************************
 * Function Name :  AIT_CUNIT_Task
 *
 * Description   :  AIT CUNIT task to trigger ait cunit.
 *
 * Return        :  none
 *
 * Param         :  *pdata
 *
 *****************************************************************************/
static void AIT_CUNIT_Task(void *pdata)
{
    pdata = pdata; /* pc lint 715 */

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_CUNIT_Task",
                "Starting...."));
    AIT_CUNIT_InitApplication( AIT_CUNIT_NUM_OF_SUITES,
                                AIT_CUNIT_SUITE_FROM,
                                AIT_CUNIT_SUITE_TO);

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_CUNIT_Task",
                "Exiting....."));
}

