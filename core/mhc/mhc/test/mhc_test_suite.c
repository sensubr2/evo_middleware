

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

/* system includes */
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
#include "storage_LongLong.h"
#include "memman_api.h"
#include "memman.h"

/* MHC includes */
#include "apimhc.h"

/* MHC unit test includes */
#include "mhc_mock_internal.h"
#include "mhc_test_internal.h"

#define MHC_DIAG_ID     (g_mhc_cuint_logging_id)

#define CU_AUTOMATED       1
#ifndef MHC_CUNIT_PRIORITY
#define MHC_CUNIT_PRIORITY (204)
#endif
#ifndef MHC_CUNIT_TASK
#define MHC_CUNIT_TASK (0x90)
#endif
#define MHC_CUNIT_QUE_SIZE         (100)
#define MHC_CUNIT_TASK_STACK_SIZE  (1024 *5)

DIAG_LOG_uiSegmentId_t          g_mhc_cuint_logging_id = DIAG_LOG_INVALID_SEGMENTID;
static SYSTEMITC_API_QUEUE      f_mhc_cunit_event_queue;
static SYSTEMUTIL_CTX_Context   f_mhc_cunit_sytemutil_ctx;
static SYSTEMUTIL_THR_Thread_t  f_mhc_cuint_thread;
static uint8_t                  f_mhc_cunit_task_stack[MHC_CUNIT_TASK_STACK_SIZE];

static void * MHC_CUNIT_Task(void *payload);

bool addTestSuite_MHC_Test_Harness(USHORT n_suites, USHORT suite_from, USHORT suite_to);



/******************************************************************************
 *  Function Name : MHC_CUNIT_Init
 *****************************************************************************/
 /*!
 *  \brief          This interface will create a buffer for postig events internally and adds the
 *                cunit mhc as new task.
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
void MHC_CUNIT_Init (void)
{
    SYSTEM_STATUS ret_system_status;

    DIAG_DECLARE_FUNCTION("MHC_CUNIT_Init");

    if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                        (const char*)MHC_CUNIT_COMP_NAME,
                                        (uint32_t)strlen((const char*)MHC_CUNIT_COMP_NAME),
                                        NULL,
                                        &g_mhc_cuint_logging_id ))
    {
        CoreDebug("Middleware Diag Registration failed");
        return;
    }

    ret_system_status = SYSTEMITC_API_CreateEventQueue(&f_mhc_cunit_event_queue);
    if (SYSTEMITC_OK != ret_system_status)
    {
        MHC_LOG_FATAL(("MHC create event queue failed return status 0x%08X", ret_system_status));
        return;
    }

    ret_system_status = SYSTEMUTIL_THR_SetStack(
                            &f_mhc_cuint_thread,
                            MHC_CUNIT_TASK_STACK_SIZE,
                            &f_mhc_cunit_task_stack[0]);
    if (SYSTEMUTIL_STATUS_OK != ret_system_status)
    {
        MHC_LOG_FATAL(("MHC set stack size failed return status 0x%08X", ret_system_status));
        return;
    }

    ret_system_status = SYSTEMUTIL_THR_Create (
                                &f_mhc_cuint_thread,
                                "MHC-CUNIT",
                                MHC_CUNIT_Task,
                                NULL,
                                f_mhc_cunit_sytemutil_ctx);
    if (SYSTEMUTIL_STATUS_OK != ret_system_status)
    {
        MHC_LOG_FATAL(("MHC C-Unit thread create failed return status 0x%08X", ret_system_status));
        return;
    }
}


/******************************************************************************
 *  Function Name : MHC_CUNIT_Init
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
void MHC_CUNIT_Trigger(USHORT start_suite_number, USHORT end_suite_number)
{
    SYSTEM_STATUS           ret_system_status;
    uint8_t                 payload[5];

    MHC_LOG_FN_ENTRY("MHC_CUNIT_Trigger");

    MHC_LOG_PARAMS(("start_suite_number: %u end_suite_number: %u",
                    start_suite_number,
                    end_suite_number));

    payload[0] = start_suite_number >> 8;
    payload[1] = start_suite_number & 0xFF;
    payload[2] = end_suite_number >> 8;
    payload[3] = end_suite_number & 0xFF;
    ret_system_status = SYSTEMITC_API_PostEvent(
                            &f_mhc_cunit_event_queue,
                            MHC_CUNIT_TRIGGER_SUITE,
                            payload,
                            4);
    if (SYSTEMITC_OK != ret_system_status)
    {
        MHC_LOG_FATAL(("MHC post to event queue failed return status 0x%08X", ret_system_status));
    }

    MHC_LOG_FN_EXITV();
}

/******************************************************************************
 *  Function Name : MHC_CUNIT_Task
 *****************************************************************************/
 /*!
 *  \brief          MHC CUNIT task to process all events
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
static void * MHC_CUNIT_Task(void *payload)
{
    SYSTEM_STATUS     ret_system_status;
    uint32_t          event;
    char              event_payload[50];
    uint32_t          payload_size = 50;

    DIAG_DECLARE_FUNCTION("MHC_CUNIT_Task");

    MHC_TEST_UNREFERENCED_PARAMETER(payload);

    while (true)
    {
        MHC_LOG_INFO(("MHC C-Unit Task pends on event"));

        ret_system_status = SYSTEMITC_API_PendEvent(
                                &f_mhc_cunit_event_queue,
                                SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK != ret_system_status)
        {
            MHC_LOG_FATAL(("MHC C-Unit Pend on event failed return status 0x%08X", ret_system_status));
        }
        else
        {
            payload_size = 50;
            ret_system_status = SYSTEMITC_API_ReadEvent(
                                    &f_mhc_cunit_event_queue,
                                    &event,
                                    &event_payload[0],
                                    &payload_size);
            if (SYSTEMITC_OK ==  ret_system_status)
            {
                if (event == MHC_CUNIT_TRIGGER_SUITE)
                {
                    MHC_Test_Harness_cunit_application(
                        0, /* Not used */
                        (USHORT)( (event_payload[0]<<8) | event_payload[1]),
                        (USHORT)( (event_payload[2]<<8) | event_payload[3]) );
                }
                else
                {
                    MHC_LOG_INFO(("MHCMW_Task getting returned! Task ends"));
                    break;
                }
            }
            else
            {
                MHC_LOG_FATAL(("MHC Read event failed return status 0x%08X", ret_system_status));
            }
        }
    }
    return (NULL);
}

/******************************************************************************
 *  Function Name : MHC_Test_Harness_cunit_application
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
void MHC_Test_Harness_cunit_application(USHORT n_suites, USHORT suite_from, USHORT suite_to)
{
    if (CUE_SUCCESS != CU_initialize_registry())
    {
       CoreDebug("Failed to initialise CUnit registry");

    }
    else if (true != addTestSuite_MHC_Test_Harness(n_suites,suite_from,suite_to))
    {
       CoreDebug("Failed to initialise CUnit suites");
    }
    else
    {
        MHC_Run_Tests();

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

        CU_list_tests_to_file();

        CU_cleanup_registry();
#if MHC_MOCK_ENABLED
        //Signal main task
        MHC_MOCK_CUnitTestCompleted();
#endif
    }

}

/******************************************************************************
 *  Function Name : addTestSuite_MHC_Test_Harness
 *****************************************************************************/
 /*!
 *  \brief         intialise the suites and internally its respective testcase.
 *
 *  \param[in]      n_suites -total suites required. Parameter not used for future use only.
 *  \param[in]     suite_from - to run suites from the suite specifed
 *  \param[in]     suite_to - to run suites till the number specified
 *  \return          bool true OR false as a result of suite and testcase initilization.
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
bool addTestSuite_MHC_Test_Harness(USHORT n_suites, USHORT suite_from, USHORT suite_to)
{
    bool         return_status = false;
    USHORT       suite_loop;
    CU_ErrorCode error;

    MHC_TEST_UNREFERENCED_PARAMETER(n_suites);

    for (suite_loop = suite_from; suite_loop <= suite_to; suite_loop++)
    {
        switch(suite_loop)
        {
            case 1 :
                   error = CUNIT_MHC_Suite1();
                break;
            case 2 :
                   error = CUNIT_MHC_Suite2();
                break;
            case 3 :
                   error = CUNIT_MHC_Suite3();
                break;
            case 4 :
                   error = CUNIT_MHC_Suite4();
                break;
            case 5 :
                   error = CUNIT_MHC_Suite5();
                break;
            case 6 :
                   error = CUNIT_MHC_Suite6();
                break;
            case 7 :
                   error = CUNIT_MHC_Suite7();
                break;
            case 8 :
                   error = CUNIT_MHC_Suite8();
                break;
            case 9 :
                   error = CUNIT_MHC_Suite9();
                break;
            case 10 :
                   error = CUNIT_MHC_Suite10();
                break;
            case 11 :
                   error = CUNIT_MHC_Suite11();
                break;
            case 12 :
                   error = CUNIT_MHC_Suite12();
                break;
            case 13 :
                   error = CUNIT_MHC_Suite13();
                break;
            case 14 :
                   error = CUNIT_MHC_Suite14();
                break;
            case 15 :
                   error = CUNIT_MHC_Suite15();
                break;
            case 16 :
                   error = CUNIT_MHC_Suite16();
                break;
            case 17 :
                   error = CUNIT_MHC_Suite17();
                break;
            case 18 :
                   error = CUNIT_MHC_Suite18();
                break;
            case 19 :
                   error = CUNIT_MHC_Suite19();
                break;
            case 20 :
                   error = CUNIT_MHC_Suite20();
                break;
            case 21 :
                   error = CUNIT_MHC_Suite21();
                break;
            case 22 :
                   error = CUNIT_MHC_Suite22();
                break;
            case 23 :
                   error = CUNIT_MHC_Suite23();
                break;
            case 24 :
                   error = CUNIT_MHC_Suite24();
                break;
            case 25 :
                   error = CUNIT_MHC_Suite25();
                break;
            case 26 :
                   error = CUNIT_MHC_Suite26();
                break;
            case 27 :
                   error = CUNIT_MHC_Suite27();
                break;
            case 28 :
                   error = CUNIT_MHC_Suite28();
                break;
            case 29 :
                   error = CUNIT_MHC_Suite29();
                break;
            case 30 :
                   error = CUNIT_MHC_Suite30();
                break;
            case 31 :
                   error = CUNIT_MHC_Suite31();
                break;
            case 32 :
                   error = CUNIT_MHC_Suite32();
                break;
            case 33 :
                   error = CUNIT_MHC_Suite33();
                break;
            case 34 :
                   error = CUNIT_MHC_Suite34();
                break;
            case 35 :
                   error = CUNIT_MHC_Suite35();
                break;
            case 36 :
                   error = CUNIT_MHC_Suite36();
                break;
            case 37 :
                   error = CUNIT_MHC_Suite37();
                break;
            case 38 :
                   error = CUNIT_MHC_Suite38();
                break;
            case 39 :
                   error = CUNIT_MHC_Suite39();
                break;
            case 40 :
                   error = CUNIT_MHC_Suite40();
                break;
            case 41 :
                   error = CUNIT_MHC_Suite41();
                break;
            case 42 :
                   error = CUNIT_MHC_Suite42();
                break;
            case 43 :
                   error = CUNIT_MHC_Suite43();
                break;
            case 44 :
                   error = CUNIT_MHC_Suite44();
                break;
            case 45 :
                   error = CUNIT_MHC_Suite45();
                break;
            case 46 :
                   error = CUNIT_MHC_Suite46();
                break;
            case 47 :
                   error = CUNIT_MHC_Suite47();
                break;
            case 48 :
                   error = CUNIT_MHC_Suite48();
                break;
            case 49 :
                   error = CUNIT_MHC_Suite49();
                break;
            case 50 :
                   error = CUNIT_MHC_Suite50();
                break;
            case 51 :
                   error = CUNIT_MHC_Suite51();
                break;
            case 52:
                   error = CUNIT_MHC_Suite52();
                break;
            case 53:
                   error = CUNIT_MHC_Suite53();
                break;
            case 54:
                   error = CUNIT_MHC_Suite54();
                break;
            case 55:
                   error = CUNIT_MHC_Suite55();
                break;
            case 56:
                   error = CUNIT_MHC_Suite56();
                 break;
            case 57:
                   error = CUNIT_MHC_Suite57();
                break;

            case 58:
                   error = CUNIT_MHC_Suite58();
                break;

            case 59:
                   error = CUNIT_MHC_Suite59();
                break;
            case 60:
                   error = CUNIT_MHC_Suite60();
                break;
            case 61:
                   error = CUNIT_MHC_Suite61();
                break;
            case 62:
                   error = CUNIT_MHC_Suite62();
                break;
           case 63:
                   error = CUNIT_MHC_Suite63();
                break;
           case 64:
                   error = CUNIT_MHC_Suite64();
                break;

            default: break;
        }

        if(error != CUE_SUCCESS)
        {
            return_status = false;
        }
        else
        {
            return_status = true;
        }
    }

    CoreDebug("Error: %d",error);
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
void MHC_Set_Result_Format(char * test_suite_no)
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
void MHC_Run_Tests()
{
#ifdef CU_AUTOMATED
    CU_automated_run_tests();       /* runs the registered suites and tests */
#else
#if CU_BASIC
    CU_basic_run_tests();
#endif
#endif
}


