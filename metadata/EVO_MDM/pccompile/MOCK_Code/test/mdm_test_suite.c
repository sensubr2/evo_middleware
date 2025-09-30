/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_test_suite.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file create/handles Test task for MDM Mock.
*
*******************************************************************************/
/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <nds/xstd.h>
#include <stdlib.h>

#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "memman.h"

#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "mdm_test_internal.h"

#define CU_AUTOMATED 1
#ifndef MDM_CUNIT_PRIORITY
#define MDM_CUNIT_PRIORITY (204)
#endif
#ifndef MDM_CUNIT_TASK
#define MDM_CUNIT_TASK (0x90)
#endif
#define MDM_CUNIT_QUE_SIZE         (100)
#define MDM_CUNIT_TASK_STACK_SIZE  (1024 *5)

DIAG_LOG_uiSegmentId_t          g_mdm_cuint_logging_id = DIAG_LOG_INVALID_SEGMENTID;
static SYSTEMITC_API_QUEUE      f_mdm_cunit_event_queue;
static SYSTEMUTIL_CTX_Context   f_mdm_cunit_sytemutil_ctx;
static SYSTEMUTIL_THR_Thread_t  f_mdm_cuint_thread;
static uint8_t                  f_mdm_cunit_task_stack[MDM_CUNIT_TASK_STACK_SIZE];

extern void CoreDebug(const char *msg_str, ...);

extern void MDM_MOCK_CUnitTestCompleted(void);

extern uint8_t is_chl_test_case_enalbed;

static void * MDM_CUNIT_Task(void *payload);

BOOLEAN addTestSuite_MDM_Test_Harness(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to);


/******************************************************************************
 *  Function Name : MDM_CUNIT_Init
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a buffer for postig events internally and adds the
 *                cunit mdm as new task.
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
void MDM_CUNIT_Init (void)
{
    SYSTEM_STATUS ret_system_status;

    DIAG_DECLARE_FUNCTION("MDM_CUNIT_Init");

    if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                        (const char*)MDM_CUNIT_COMP_NAME,
                                        (uint32_t)strlen((const char*)MDM_CUNIT_COMP_NAME),
                                        NULL,
                                        &g_mdm_cuint_logging_id ))
    {
        CoreDebug("Middleware Diag Registration failed");
        return;
    }

    ret_system_status = SYSTEMITC_API_CreateEventQueue(&f_mdm_cunit_event_queue);
    if (SYSTEMITC_OK != ret_system_status)
    {
        DIAG_LOG_FATAL(MDM_CUNIT_TRACE_INFO,
            ("MDM create event queue failed return status %d", ret_system_status));
        return;
    }

    ret_system_status = SYSTEMUTIL_THR_SetStack(
                            &f_mdm_cuint_thread,
                            MDM_CUNIT_TASK_STACK_SIZE,
                            &f_mdm_cunit_task_stack[0]);
    if (SYSTEMUTIL_STATUS_OK != ret_system_status)
    {
        DIAG_LOG_FATAL(MDM_CUNIT_TRACE_INFO,
            ("MDM set stack size failed return status %d", ret_system_status));
        return;
    }

    ret_system_status = SYSTEMUTIL_THR_Create (
                                &f_mdm_cuint_thread,
                                "MDM-CUNIT",
                                MDM_CUNIT_Task,
                                NULL,
                                f_mdm_cunit_sytemutil_ctx);
    if (SYSTEMUTIL_STATUS_OK != ret_system_status)
    {
         DIAG_LOG_FATAL(MDM_CUNIT_TRACE_INFO,
            ("MDM C-Unit thread create failed return status %d", ret_system_status));
        return;
    }
}


/******************************************************************************
 *  Function Name : MDM_CUNIT_Init
 *****************************************************************************/
 /*!
 *  \brief          This interface will trigger the cunit to run .. this is activated from a key press.
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
void MDM_CUNIT_Trigger(uint32_t start_suite_number, uint32_t end_suite_number)
{
    SYSTEM_STATUS           ret_system_status;
    uint8_t                 payload[5];

    DIAG_DECLARE_FUNCTION("MDM_CUNIT_Trigger");
    DIAG_LOG_FN_ENTRY(MDM_CUNIT_TRACE_INFO);
    DIAG_LOG_PARAMS(MDM_CUNIT_TRACE_INFO, ("start_suite_number: 0x%08X "
        "end_suite_number: 0x%08X",
        start_suite_number, end_suite_number));

    payload[0] = start_suite_number >> 8;
    payload[1] = start_suite_number & 0xFF;
    payload[2] = end_suite_number >> 8;
    payload[3] = end_suite_number & 0xFF;

    ret_system_status = SYSTEMITC_API_PostEvent(
                            &f_mdm_cunit_event_queue,
                            MDM_CUNIT_TRIGGER_SUITE,
                            payload,
                            4);
    if (SYSTEMITC_OK != ret_system_status)
    {
        DIAG_LOG_FATAL(MDM_CUNIT_TRACE_INFO,
            ("MDM post to event queue failed return status %d",
            ret_system_status));
    }

    DIAG_LOG_FN_EXIT(MDM_CUNIT_TRACE_INFO,ret_system_status);
}

/******************************************************************************
 *  Function Name : MDM_CUNIT_Task
 *****************************************************************************/
 /*!
 *  \brief          MDM CUNIT task to process all events
 *
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
static void * MDM_CUNIT_Task(void *payload)
{
    SYSTEM_STATUS     ret_system_status;
    uint32_t          event;
    uint8_t           event_payload[50];
    uint32_t          payload_size = 50;

    DIAG_DECLARE_FUNCTION("MDM_CUNIT_Task");

    while (TRUE)
    {
        DIAG_LOG_INFO(MDM_CUNIT_TRACE_INFO, ("MDM C-Unit Task pends on event"));

        ret_system_status = SYSTEMITC_API_PendEvent(
                                &f_mdm_cunit_event_queue,
                                SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK != ret_system_status)
        {
             DIAG_LOG_FATAL(MDM_CUNIT_TRACE_INFO,
                ("MDM C-Unit Pend on event failed return status %x",
                ret_system_status));
        }
        else
        {
            payload_size = 50;
            ret_system_status = SYSTEMITC_API_ReadEvent(
                                    &f_mdm_cunit_event_queue,
                                    &event,
                                    &event_payload[0],
                                    &payload_size);
            if (SYSTEMITC_OK ==  ret_system_status)
            {
                if (event == MDM_CUNIT_TRIGGER_SUITE)
                {
                    MDM_Test_Harness_cunit_application(
                        1, /* Not used */
                        (uint32_t)((event_payload[0]<<8) | event_payload[1]),
                        (uint32_t)((event_payload[2]<<8) | event_payload[3]) );
                }
                else
                {
                    DIAG_LOG_INFO(MDM_CUNIT_TRACE_INFO,
                                ("MDMMW_Task getting returned! Task ends"));
                    break;
                }
            }
            else
            {
                DIAG_LOG_FATAL(MDM_CUNIT_TRACE_INFO,
                    ("MDM Read event failed return status %x",
                    ret_system_status));
            }
        }
    }
    return (NULL);
}

/******************************************************************************
 *  Function Name : MDM_Test_Harness_cunit_application
 *****************************************************************************/
 /*!
 *  \brief         This would  Register the cunit and intialise the suites and internally its respective
 *                testcase.Finally makes a call for running all testcase.
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
void MDM_Test_Harness_cunit_application(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to)
{
    if (CUE_SUCCESS != CU_initialize_registry())
    {
       CoreDebug("Failed to initialise CUnit registry");

    }
    else if (TRUE != addTestSuite_MDM_Test_Harness(n_suites,suite_from,suite_to))
    {
       CoreDebug("Failed to initialise CUnit suites");
    }
    else
    {
        MDM_Run_Tests();
        if (0 == CU_get_number_of_tests_failed())
        {
             CoreDebug("CI_CHECKPOINT TEST PASSED BY CUNIT");
        }
        else
        {
               CoreDebug("CI_CHECKPOINT TEST FAILED BY CUNIT");
        }

        CoreDebug("Number of suites:%d\n", CU_get_number_of_suites_run());

        CoreDebug("Number of tests:%d\n", CU_get_number_of_tests_run());

        CoreDebug("Number of tests failed:%d\n", CU_get_number_of_tests_failed());

        CU_cleanup_registry();

        //Signal main task
        MDM_MOCK_CUnitTestCompleted();
    }

}


/******************************************************************************
 *  Function Name : addTestSuite_MDM_Test_Harness
 *****************************************************************************/
 /*!
 *  \brief         intialise the suites and internally its respective testcase.
 *
 *  \param[in]      n_suites -total suites required. Parameter not used for future use only.
 *  \param[in]     suite_from - to run suites from the suite specifed
 *  \param[in]     suite_to - to run suites till the number specified
 *  \return          BOOLEAN TRUE OR FALSE as a result of suite and testcase initilization.
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
BOOLEAN addTestSuite_MDM_Test_Harness(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to)
{
    BOOLEAN      return_status = FALSE;
    uint32_t     suite_loop;
    CU_ErrorCode error;

    for (suite_loop = suite_from; suite_loop <= suite_to; suite_loop++)
    {
        switch(suite_loop)
        {

            /****************** BASIC Test Cases *********************/
            case 1 :
                   error = CUNIT_MDM_Suite1();
                break;
            case 2 :
                   error = CUNIT_MDM_Suite2();
                break;
            case 3 :
                   error = CUNIT_MDM_Suite3();
                break;
            case 4 :
                   error = CUNIT_MDM_Suite4();
                break;
            case 5 :
                   error = CUNIT_MDM_Suite5();
                break;
            case 6 :
                   error = CUNIT_MDM_Suite6();
                break;
            case 7 :
                   error = CUNIT_MDM_Suite7();
                break;
  
            /****************** MRDVR Test Cases *********************/
            case 101 :
                   error = CUNIT_MDM_MRDVR_Suite1();
                break;
            case 102 :
                   error = CUNIT_MDM_MRDVR_Suite2();
                break;
            case 103 :
                   error = CUNIT_MDM_MRDVR_Suite3();
                break;
            case 104 :
                   error = CUNIT_MDM_MRDVR_Suite4();
                break;
            case 105 :
                   error = CUNIT_MDM_MRDVR_Suite5();
                break;
            case 106 :
                   error = CUNIT_MDM_MRDVR_Suite6();
                break;
            case 107 :
                   error = CUNIT_MDM_MRDVR_Suite7();
                break;
            case 108 :
                   error = CUNIT_MDM_MRDVR_Suite8();
                break;
            case 109 :
                   error = CUNIT_MDM_MRDVR_Suite9();
                break;
            case 110 :
                   error = CUNIT_MDM_MRDVR_Suite10();
                break;
            case 111 :
                   error = CUNIT_MDM_MRDVR_Suite11();
                break;
            case 112 :
                   error = CUNIT_MDM_MRDVR_Suite12();
                break;
            case 113 :
                   error = CUNIT_MDM_MRDVR_Suite13();
                break;
            case 114 :
                   error = CUNIT_MDM_MRDVR_Suite14();
                break;
            case 115 :
                   error = CUNIT_MDM_MRDVR_Suite15();
                break;

            /****************** PCDB Test Cases *********************/
            case 201:
                   error = CUNIT_MDM_PCDB_Suite1();
                break;
            case 202:
                   error = CUNIT_MDM_PCDB_Suite2();
                break;
            case 203:
                   error = CUNIT_MDM_PCDB_Suite3();
                break;
            case 204:
                   error = CUNIT_MDM_PCDB_Suite4();
                break;
            case 205:
                   error = CUNIT_MDM_PCDB_Suite5();
                break;
            case 206:
                   error = CUNIT_MDM_PCDB_Suite6();
                break;
            case 207:
                   error = CUNIT_MDM_PCDB_Suite7();
                break;
            case 208:
                   error = CUNIT_MDM_PCDB_Suite8();
                break;
            case 209:
                   error = CUNIT_MDM_PCDB_Suite9();
                break;
            case 210:
                   error = CUNIT_MDM_PCDB_Suite10();
                break;
            case 211:
                   error = CUNIT_MDM_PCDB_Suite11();
                break;
            case 212:
                   error = CUNIT_MDM_PCDB_Suite12();
                break;
            case 213:
                   error = CUNIT_MDM_PCDB_Suite13();
                break;
            case 214:
                   error = CUNIT_MDM_PCDB_Suite14();
                break;

            /****************** CMDC Test Cases *********************/
            case 301:
                   error = CUNIT_MDM_CMDC_Suite1();
                break;
            case 302:
                   error = CUNIT_MDM_CMDC_Suite2();
                break;
            case 303:
                   error = CUNIT_MDM_CMDC_Suite3();
                break;
            case 304:
                   error = CUNIT_MDM_CMDC_Suite4();
                break;
            case 305:
                   error = CUNIT_MDM_CMDC_Suite5();
                break;
            case 306:
                   error = CUNIT_MDM_CMDC_Suite6();
                break;
            case 307:
                   error = CUNIT_MDM_CMDC_Suite7();
                break;
            case 308:
                   error = CUNIT_MDM_CMDC_Suite8();
                break;
            case 309:
                   error = CUNIT_MDM_CMDC_Suite9();
                break;
            case 310:
                   error = CUNIT_MDM_CMDC_Suite10();
                break;
            case 311:
                   error = CUNIT_MDM_CMDC_Suite11();
                break;
            case 312:
                   error = CUNIT_MDM_CMDC_Suite12();
                break;
            case 313:
                   error = CUNIT_MDM_CMDC_Suite13();
                break;
            case 314:
                   error = CUNIT_MDM_CMDC_Suite14();
                break;
            case 315:
                   error = CUNIT_MDM_CMDC_Suite15();
                break;
            case 316:
                   error = CUNIT_MDM_CMDC_Suite16();
                break;
            case 317:
                   error = CUNIT_MDM_CMDC_Suite17();
                break;
                
            case 318:
                error = CUNIT_MDM_CMDC_Suite18();
            break;
#if 0
            /****************** CHANNEL LOGO Test Cases *********************/
            case 401:
                   is_chl_test_case_enalbed = true;
                   error = CUNIT_MDM_CHL_Suite1();
                break;
            case 402:
                   error = CUNIT_MDM_CHL_Suite2();
                break;
            case 403:
                   error = CUNIT_MDM_CHL_Suite3();
                break;
            case 404:
                   error = CUNIT_MDM_CHL_Suite4();
                break;
            case 405:
                   error = CUNIT_MDM_CHL_Suite5();
                break;
            case 406:
                   error = CUNIT_MDM_CHL_Suite6();
                break;
            case 407:
                   error = CUNIT_MDM_CHL_Suite7();
                break;
            case 408 :
                   error = CUNIT_MDM_CHL_Suite8();
                break;
#endif
            /****************** CHANNEL LOGO Test Cases *********************/
            case 501:
                   error = CUNIT_MDM_CACHE_Suite1();
                break;
            default: break;
        }

        if(error != CUE_SUCCESS)
        {
            return_status = FALSE;
        }
        else
        {
            return_status = TRUE;
        }
    }

    CoreDebug("error:%d",error);
    return return_status;
}

/******************************************************************************
 *  Function Name : test_suite_no
 *****************************************************************************/
 /*!
 *  \brief        To ouput to the file in case of automated and in basic  to set  the mode.
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
void MDM_Set_Result_Format(char * test_suite_no)
{
    char cunit_results_file[50];

#ifdef CU_AUTOMATED
    snprintf(cunit_results_file, sizeof(cunit_results_file), "./NDS/%s",test_suite_no);
    CU_set_output_filename(cunit_results_file);
#else
#if CU_BASIC
    CU_basic_set_mode( CU_BRM_VERBOSE );
#endif
#endif
}



/******************************************************************************
 *  Function Name : test_suite_no
 *****************************************************************************/
 /*!
 *  \brief         to run testcase and output the result in the form of file or console for
 *            either automated or basic
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
void MDM_Run_Tests()
{
#ifdef CU_AUTOMATED
    CU_automated_run_tests();       /* runs the registered suites and tests */
#if 0
    (void) CU_list_tests_to_file(); /* generates the test list XML file */
#endif /* #if 0 */
#else
#if CU_BASIC
    CU_basic_run_tests();
#endif
#endif
}

