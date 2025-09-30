#include "db_test_internal.h"

#define CU_AUTOMATED            (1)

#define DB_CUNIT_COMP_NAME     ("DB")
#ifndef DB_CUNIT_PRIORITY
#define DB_CUNIT_PRIORITY (204)
#endif

#define DB_CUNIT_QUE_SIZE         (100)
#define DB_CUNIT_Task_STACK_SIZE  (1024 * 5)

DIAG_LOG_uiSegmentId_t          g_db_cuint_logging_id = DIAG_LOG_INVALID_SEGMENTID;
static SYSTEMITC_API_QUEUE      f_db_cunit_event_queue;
static SYSTEMUTIL_CTX_Context   f_db_cunit_sytemutil_ctx;
static SYSTEMUTIL_THR_Thread_t  f_db_cuint_thread;
static uint8_t                  f_db_cunit_task_stack[DB_CUNIT_Task_STACK_SIZE];


/******************************************************************************
 * This function intilaizes all the system dependant components
 *****************************************************************************/
static SYSTEM_STATUS initializeDependentComponents()
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("initializeDependentComponents");
    DIAG_LOG_FN_ENTRY(g_db_cuint_logging_id);

    if(!SYSTEM_STATUS_IS_OK(return_status = DIAG_LOG_Init()))
    {
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                            (const char*)DB_CUNIT_COMP_NAME,
                                            (uint32_t)strlen((const char*)DB_CUNIT_COMP_NAME),
                                            NULL,
                                            &g_db_cuint_logging_id))
    {
        CoreDebug("Middleware Diag Registration failed");
        return;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = MEMMAN_API_Init()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("MEMMAN_API_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMCONFIG_Init()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("SYSTEMCONFIG_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMTIME_Init()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("SYSTEMTIME_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMALARM_Init()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("SYSTEMALARM_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = DBENGINE_API_Init()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("DBENGINE_API_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_JSON_Init()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("SYSTEMUTIL_JSON_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_DLIST_Init()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("SYSTEMUTIL_DLIST_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMITC_API_Init()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("SYSTEMITC_API_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_THR_Init()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("SYSTEMUTIL_THR_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
#ifdef DPA_PCCOMPILE_TEST
    else if (DP_API_STATUS_OK != (return_status = DPA_JSON_Init()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("DPA_JSON_Init() failed with status: 0x%08X", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_db_cuint_logging_id, return_status);
    return return_status;
}


/******************************************************************************
 * This interface will create a buffer for postig events internally and adds the
 * cunit dsa as new task.
/******************************************************************************/
void DB_CUNIT_Init(void)
{
    SYSTEM_STATUS ret_system_status;

    DIAG_DECLARE_FUNCTION("DB_CUNIT_Init");

    if (!SYSTEM_STATUS_IS_OK(ret_system_status = initializeDependentComponents()))
    {
        DIAG_LOG_ERROR(g_db_cuint_logging_id,
            ("initializeDependentComponents() failed with status: 0x%08X", ret_system_status));
        ret_system_status = DP_API_STATUS_NOT_OK;
    }

    DIAG_LOG_INFO(g_db_cuint_logging_id, ("TEST"));

    ret_system_status = SYSTEMITC_API_CreateEventQueue(&f_db_cunit_event_queue);
    if (SYSTEMITC_OK != ret_system_status)
    {
        DIAG_LOG_FATAL(g_db_cuint_logging_id,
            ("DSA create event queue failed return status %d", ret_system_status));
        return;
    }
#if 0
    ret_system_status = SYSTEMUTIL_THR_SetStack(
                            &f_db_cuint_thread,
                            DB_CUNIT_Task_STACK_SIZE,
                            &f_db_cunit_task_stack[0]);
    if (SYSTEMUTIL_STATUS_OK != ret_system_status)
    {
        DIAG_LOG_FATAL(g_db_cuint_logging_id,
            ("DSA set stack size failed return status %d", ret_system_status));
        return;
    }
    ret_system_status = SYSTEMUTIL_THR_Create (
                                &f_db_cuint_thread,
                                "DSA-CUNIT",
                                DB_CUNIT_Task,
                                NULL,
                                f_db_cunit_sytemutil_ctx);
    if (SYSTEMUTIL_STATUS_OK != ret_system_status)
    {
         DIAG_LOG_FATAL(g_db_cuint_logging_id,
            ("DSA C-Unit thread create failed return status %d", ret_system_status));
        return;
    }
#endif
}

/******************************************************************************
 * This interface will trigger the cunit to run .. this is activated from a
 * key press.
 *****************************************************************************/
void DB_CUNIT_Trigger(
            USHORT start_suite_number,
            USHORT end_suite_number)
{
    SYSTEM_STATUS           ret_system_status;
    uint8_t                 payload[5];

    DIAG_DECLARE_FUNCTION("DB_CUNIT_Trigger");
    DIAG_LOG_FN_ENTRY(g_db_cuint_logging_id);
    DIAG_LOG_PARAMS(g_db_cuint_logging_id, ("start_suite_number: 0x%08X "
        "end_suite_number: 0x%08X",
        start_suite_number, end_suite_number));

    payload[0] = start_suite_number >> 8;
    payload[1] = start_suite_number & 0xFF;
    payload[2] = end_suite_number >> 8;
    payload[3] = end_suite_number & 0xFF;
    ret_system_status = SYSTEMITC_API_PostEvent(
                            &f_db_cunit_event_queue,
                            DB_CUNIT_Trigger_SUITE,
                            payload,
                            4);
    if (SYSTEMITC_OK != ret_system_status)
    {
        DIAG_LOG_FATAL(g_db_cuint_logging_id,
            ("DSA post to event queue failed return status %d",
            ret_system_status));
    }

    DIAG_LOG_FN_EXIT(g_db_cuint_logging_id,ret_system_status);
}

/******************************************************************************
 * DSA CUNIT task to process all events
 *****************************************************************************/
void * DB_CUNIT_Task(void * payload)
{
    SYSTEM_STATUS     ret_system_status;
    uint32_t          event;
    char              event_payload[50];
    uint32_t          payload_size = 50;

    DIAG_DECLARE_FUNCTION("DB_CUNIT_Task");

    while (TRUE)
    {
        DIAG_LOG_INFO(g_db_cuint_logging_id, ("DSA C-Unit Task pends on event"));

        ret_system_status = SYSTEMITC_API_PendEvent(
                                &f_db_cunit_event_queue,
                                SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK != ret_system_status)
        {
             DIAG_LOG_FATAL(g_db_cuint_logging_id,
                ("DSA C-Unit Pend on event failed return status %x",
                ret_system_status));
        }
        else
        {
            payload_size = 50;
            ret_system_status = SYSTEMITC_API_ReadEvent(
                                    &f_db_cunit_event_queue,
                                    &event,
                                    &event_payload[0],
                                    &payload_size);
            if (SYSTEMITC_OK ==  ret_system_status)
            {
                if (event == DB_CUNIT_Trigger_SUITE)
                {
                    DB_Test_Harness_cunit_application(
                        0, /* Not used */
                        (USHORT)( (event_payload[0]<<8) | event_payload[1]),
                        (USHORT)( (event_payload[2]<<8) | event_payload[3]) );

                    break;
                }
                else
                {
                    DIAG_LOG_FATAL(g_db_cuint_logging_id,
                                ("DSAMW_Task getting returned! Task ends"));
                    break;
                }
            }
            else
            {
                DIAG_LOG_FATAL(g_db_cuint_logging_id,
                    ("DSA Read event failed return status %x",
                    ret_system_status));
            }
        }
    }
    return (NULL);
}

/******************************************************************************
 * This would  Register the cunit and intialise the suites and internally
 * its respective testcase.Finally makes a call for running all testcase.
 *****************************************************************************/
void DB_Test_Harness_cunit_application(
                    USHORT n_suites,
                    USHORT suite_from,
                    USHORT suite_to)
{
    if (CUE_SUCCESS != CU_initialize_registry())
    {
       CoreDebug("Failed to initialise CUnit registry");
    }
    else if (TRUE != addTestSuite_DSA_Test_Harness(n_suites,suite_from,suite_to))
    {
       CoreDebug("Failed to initialise CUnit suites");
    }
    else
    {
        DSA_Run_Tests();
        if (0 == CU_get_number_of_tests_failed())
        {
            CoreDebug("CI_CHECKPOINT TEST PASSED BY CUNIT");
        }
        else
        {
            CoreDebug("CI_CHECKPOINT TEST FAILED BY CUNIT");
        }

        CoreDebug("Number of suites:%d", CU_get_number_of_suites_run());
        CoreDebug("Number of tests:%d", CU_get_number_of_tests_run());
        CoreDebug("Number of tests failed:%d", CU_get_number_of_tests_failed());

        CU_cleanup_registry();
    }

}

/******************************************************************************
 * Intialise the suites and internally its respective testcase.
 *****************************************************************************/
BOOLEAN addTestSuite_DSA_Test_Harness(
                USHORT n_suites,
                USHORT suite_from,
                USHORT suite_to)
{
    BOOLEAN      return_status = FALSE;
    USHORT       suite_loop;
    CU_ErrorCode error = {0};

    for (suite_loop = suite_from; suite_loop <= suite_to; suite_loop++)
    {
        switch(suite_loop)
        {
#ifndef DPA_PCCOMPILE_TEST
#ifndef BOOKMARK_DB_TEST
            case 1:
                error = DB_CUNIT_Suite1();
                break;

            case 2:
                error = DB_CUNIT_Suite2();
                break;

            case 3:
                error = DB_CUNIT_Suite3();
                break;

            case 4:
                error = DB_CUNIT_Suite4();
                break;
                
           default:
                break;
#else
           case 1:
                error = DB_CUNIT_Suite5();
                break;
                
            case 2 :
                error = PKNB_CUNIT_Suite();
                break;
                
            default:
                break;
#endif
#else
            case 1:
                error = DPA_CUNIT_Suite1();
                break;
            case 2:
                error = DPA_CUNIT_Suite2();
                break;
            case 3:
                error = DPA_CUNIT_Suite3();
                break;
            case 4:
                error = DPA_CUNIT_Suite4();
                break;
            case 5:
                error = DPA_CUNIT_Suite5();
                break;
            case 6:
                error = DPA_CUNIT_Suite6();
                break;

            default:
                break;
#endif
        }

        if(error != CUE_SUCCESS)
        {
            return_status = FALSE;
        }
        else
        {
            return_status = TRUE;
        }
        CoreDebug("Suite %d registered with error:%d", suite_loop, error);        
    }

    CoreDebug("error:%d",error);
    return return_status;
}

/******************************************************************************
 * To ouput to the file in case of automated and in basic  to set  the mode.
 *****************************************************************************/
void DSA_Set_Result_Format(char * test_suite_no)
{
    char cunit_results_file[50];

#ifdef CU_AUTOMATED
    snprintf(cunit_results_file, sizeof(cunit_results_file), "./objects/test_reports/%s",test_suite_no);
    CU_set_output_filename(cunit_results_file);
#else
#if CU_BASIC
    CU_basic_set_mode( CU_BRM_VERBOSE );
#endif
#endif
}

/******************************************************************************
 * To run testcase and output the result in the form of file or console for
 * either automated or basic
 *****************************************************************************/
void DSA_Run_Tests()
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

