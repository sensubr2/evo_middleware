/*****************************************************************************
 *	File name : ssm_upnp_test.c
 *	Purpose	  : This file contains DLNA Cunit  related functions and
 *				registering for Cunit.
 *
 *****************************************************************************/

#define CU_AUTOMATED						(1) /* for CUNIT automation for xml report */
#define TEST_SSM_UPNP_NUM_SUITES			(0)	/* currently not used, for future use */
#define TEST_SSM_UPNP_SUITE_FROM			(1) /* suite start */
#define TEST_SSM_UPNP_SUITE_TO			    (1) /* suite end */

/** @brief Defines the name for the key for the pool name */
#define SSM_UPNP_TEST_UPNP_THREAD_MEMORY_POOL_SECTION_POOL_NAME_KEY    "POOL_NAME_TEST_UPNP_THREAD"

/** @brief Defines the name for the key for the pool size */
#define SSM_UPNP_TEST_UPNP_THREAD_MEMORY_POOL_SECTION_POOL_SIZE_KEY    "POOL_SIZE_TEST_UPNP_THREAD"

/** @brief Defines the name for the key for the pool flags */
#define SSM_UPNP_TEST_UPNP_THREAD_MEMORY_POOL_SECTION_POOL_FLAGS_KEY   "POOL_FLAGS_TEST_UPNP_THREAD"

/* ANSI */
#include <string.h>
#include <unistd.h>

/* C-Unit */
#include "CUnit.h"
#include "TestRun.h"
#ifdef CU_AUTOMATED
#include "Automated.h"
#ifdef CU_BASIC
#include "Basic.h"
#endif
#endif

/* SSM UPNP test */
#include "ssm_upnp_test_common.h"
#include "ssm_upnp_test_internal.h"


static SSM_UPNP_TEST_SYNC f_sync_ssm_upnp_ptr;
SSM_UPNP_TEST_SYNC * g_sync_ssm_upnp_ptr = &f_sync_ssm_upnp_ptr;
char*         g_test_ssm_upnp_cfg;

static MEMMAN_API_MemoryPoolHandle *fpSSM_UPNP_TEST_UPNP_THREAD_MemoryPoolHandle = NULL;
static SYSTEMUTIL_CTX_Context f_SSM_UPNP_TEST_Thread_ctx;

void testcases_init(void);

static void* SSM_UPNP_TEST_Client_Thread(void* arg);
static void* SSM_UPNP_TEST_Second_Client_Thread(void* arg);

/*void main()
{
    testcases_init();
}
*/

static void* SSM_UPNP_TEST_UPNP_THREAD_Alloc(uint32_t size)
{
    return MEMMAN_API_CallocStaticP(fpSSM_UPNP_TEST_UPNP_THREAD_MemoryPoolHandle, 1U, size);
}

static SYSTEM_STATUS SSM_UPNP_TEST_UPNP_THREAD_Free(void *ptr)
{
    return MEMMAN_API_FreeStaticP(fpSSM_UPNP_TEST_UPNP_THREAD_MemoryPoolHandle, ptr);
}



/******************************************************************************
 *  Function Name : SSM_UPNP_Set_Result_Format
 *****************************************************************************/
 /*!
 *  \brief        : To ouput to the file in case of automated and
 *					in basic  to set  the mode.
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
void SSM_UPNP_Set_Result_Format(uint8_t * test_suite_no)
{
    uint8_t cunit_results_file[50];

#ifdef CU_AUTOMATED
    snprintf((char*)cunit_results_file, sizeof(cunit_results_file), "/NDS/bin/%s", test_suite_no);
/*    CU_set_output_filename(cunit_results_file);*/
#else
#ifdef CU_BASIC
    CU_basic_set_mode( CU_BRM_VERBOSE );
#endif
#endif
}

/******************************************************************************
 *  Function Name : Ssm_Upnp_Run_Tests
 *****************************************************************************/
 /*!
 *  \brief        : To run testcase and output the result in the form of file
 *					or console for either automated or basic
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
void Ssm_Upnp_Run_Tests(void)
{
#ifdef CU_AUTOMATED
    CU_automated_run_tests();       /* runs the registered suites and tests */
    (void) CU_list_tests_to_file(); /* generates the test list XML file */
#else
#if CU_BASIC
    CU_basic_run_tests();
#endif
#endif
}

/* NOTE: This funtion needs to be triggered for the SSM UPNP C-Unit testing. */
void testcases_init(void)
{
    /* Run client side tests */
    SYSTEMUTIL_THR_Thread_t thread_id;
    SYSTEMUTIL_THR_Thread_t second_client_thread_id;
    uint32_t                        poolSize  = 0U;
    char                            poolName[SSM_UPNP_TEST_MEMORY_POOL_MAX_POOL_NAME_LENGTH + 1U];
    uint32_t                        poolFlags = 0U;
    void* thread_return;

    DIAG_DECLARE_FUNCTION("testcases_init");
    DIAG_LOG_FN_ENTRY(g_DiagSsmUpnpTestSegId);

    g_sync_ssm_upnp_ptr->control = SSM_UPNP_TEST_CLIENT_UNDEF;
    g_sync_ssm_upnp_ptr->flags = 0U;
    g_sync_ssm_upnp_ptr->msearch_count = 0U;
    g_sync_ssm_upnp_ptr->async_time = 100U;
    g_sync_ssm_upnp_ptr->async_steps = 0U;
    g_sync_ssm_upnp_ptr->second_client_control = SSM_UPNP_TEST_SECOND_CLIENT_UNDEF;
    strcpy(g_sync_ssm_upnp_ptr->ssm_upnp_cfg,"ssm_upnp.cfg");
    g_test_ssm_upnp_cfg = g_sync_ssm_upnp_ptr->ssm_upnp_cfg;
    if (sem_init(&g_sync_ssm_upnp_ptr->second_client_control_sem, 1, (uint32_t)0U) == -1)
    {
        SSM_UPNP_TEST_PRINTF(("Failed to create SEM, errno %d\n", errno));
    }
    else
    {
        SSM_UPNP_TEST_PRINTF(("Created SEM\n"));
    }

    if (SSM_UPNP_ReadMemoryPoolConfiguration("ssm_upnp_test.cfg", poolName,
                                        SSM_UPNP_TEST_UPNP_THREAD_MEMORY_POOL_SECTION_POOL_NAME_KEY,
                                        SSM_UPNP_TEST_UPNP_THREAD_MEMORY_POOL_SECTION_POOL_SIZE_KEY,
                                        SSM_UPNP_TEST_UPNP_THREAD_MEMORY_POOL_SECTION_POOL_FLAGS_KEY,
                                        SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH,
                                        &poolSize,
                                        &poolFlags) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_FATAL(("SSM_UPNP_ReadMemoryPoolConfiguration failed"));
    }
    else if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_FATAL(("MEMMAN_API_Init failed"));
    }
    else if (MEMMAN_API_MemoryPoolCreateP(&fpSSM_UPNP_TEST_UPNP_THREAD_MemoryPoolHandle,
                                          poolName, poolFlags, NULL, poolSize,
                                          (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                          0U) != MEMMAN_API_STATUS_OK)
    {
       SSM_UPNP_TEST_DBG_FATAL(("Failure in MEMMAN_API_MemoryPoolCreateP"));
    }
    else if (SYSTEMUTIL_CTX_ContextCreate(&f_SSM_UPNP_TEST_Thread_ctx, SSM_UPNP_TEST_UPNP_THREAD_Alloc,
                                          SSM_UPNP_TEST_UPNP_THREAD_Free, NULL, NULL) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_CTX_ContextCreate() Failure!"));
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Init())
    {
        SSM_UPNP_TEST_DBG_FATAL(("Failed to initialise SYSTEMUTIL_THR!"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParam(&thread_id))
    {
        SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_THR_InitThreadParam() failed"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParam(&second_client_thread_id))
    {
        SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_THR_InitThreadParam() failed"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&thread_id, "ssm_upnp_test.cfg", "SSM_UPNP_TEST_CLIENT"))
    {
        SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile() failed"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(&thread_id, (uint32_t)SYSTEMUTIL_THR_STATE_JOINABLE))
    {
        SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_THR_SetDetachState() failed"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(&thread_id,"SSM_THREAD", SSM_UPNP_TEST_Client_Thread, NULL, f_SSM_UPNP_TEST_Thread_ctx))
    {
       SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_THR_Create() failed"));
    }
    else
    {
        SSM_UPNP_TEST_DBG_INFO(("Created SSM_UPNP_TEST_CLIENT Thread! %p", thread_id));
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&second_client_thread_id, "ssm_upnp_test.cfg", "SSM_UPNP_TEST_SECOND_CLIENT"))
        {
            SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile() failed"));
        }
        else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(&second_client_thread_id, (uint32_t)SYSTEMUTIL_THR_STATE_JOINABLE))
        {
            SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_THR_SetDetachState() failed"));
        }
        else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(&second_client_thread_id,"SSM_SECCL", SSM_UPNP_TEST_Second_Client_Thread, NULL, f_SSM_UPNP_TEST_Thread_ctx))
        {
           SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_THR_Create() failed"));
        }
        else
        {
            SSM_UPNP_TEST_DBG_INFO(("Created SSM_UPNP_TEST_SECOND_CLIENT Thread! %p", second_client_thread_id));

            while (g_sync_ssm_upnp_ptr->control != SSM_UPNP_TEST_CLIENT_SHUTDOWN)
            {
                sleep(2);
                SSM_UPNP_TEST_PRINTF(("SCD Process: flags %x msearch_count %d async_time %d\n",
                        g_sync_ssm_upnp_ptr->flags,g_sync_ssm_upnp_ptr->msearch_count,g_sync_ssm_upnp_ptr->async_time));
            }

            SYSTEMUTIL_THR_Join(&thread_id, &thread_return);
            /* Close the second client thread */
            g_sync_ssm_upnp_ptr->second_client_control = SSM_UPNP_TEST_SECOND_CLIENT_SHUTDOWN;
            (void)sem_post(&g_sync_ssm_upnp_ptr->second_client_control_sem);
            SYSTEMUTIL_THR_Join(&second_client_thread_id, &thread_return);
        }
    }
}

static void* SSM_UPNP_TEST_Client_Thread(void* arg)
{
    SSM_UPNP_TEST_PRINTF(("Started SSM_UPNP_TEST_Client_Thread\n"));
    SSM_UPNP_CUNIT_InitApplication(3, 1, 3);
    return NULL;
}

/* A thread to allow overlapping requests */
static void* SSM_UPNP_TEST_Second_Client_Thread(void* arg)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Second_Client_Thread");
    SSM_UPNP_TEST_PRINTF(("Started SSM_UPNP_TEST_Second_Client_Thread\n"));

    arg = arg;

    /* Wait for the gsync pointer */


    do
    {
        /* Wait for a message */
        (void)sem_wait(&g_sync_ssm_upnp_ptr->second_client_control_sem);

        SSM_UPNP_TEST_DBG_INFO(("Performing %d", (uint32_t)g_sync_ssm_upnp_ptr->second_client_control));

        switch (g_sync_ssm_upnp_ptr->second_client_control)
        {
            case SSM_UPNP_TEST_SECOND_CLIENT_STOP_SSM:
                SSM_UPNP_TEST_DBG_INFO(("Stop UPNP"));
                SSM_UPNP_Stop();
                break;
            case SSM_UPNP_TEST_SECOND_CLIENT_SHUTDOWN:
                SSM_UPNP_TEST_DBG_INFO(("Shutdown"));
                break;
            default:
                SSM_UPNP_TEST_DBG_ERROR(("Unexpected value in second client thread"));
                break;
        }
    } while (g_sync_ssm_upnp_ptr->second_client_control != SSM_UPNP_TEST_SECOND_CLIENT_SHUTDOWN);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

    return NULL;
}

/** @brief Initialise diagnostics for the ssm server
  */
void SSM_UPNP_TEST_DiagInit(void)
{
    DIAG_LOG_uiSegmentId_t  testDiagSegId = 0U;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
    {
        SSM_UPNP_TEST_PRINTF(("SSM_UPNP_TEST_DiagInit: DIAG Init failed\n"));
    }
    else
    {
        status = DIAG_LOG_RegisterTraceSegment("SSM_UPNP_TEST",
                                                (uint32_t)strlen("SSM_UPNP_TEST"),
                                                    NULL,
                                                &testDiagSegId);
        if ((status == DIAG_LOG_STATUS_AEXIST_FAILURE) ||
            (status == DIAG_LOG_STATUS_VERSION_FAILURE) ||
            (status == DIAG_LOG_STATUS_ADONE_FAILURE) ||
            (status == DIAG_LOG_STATUS_SUCCESS))
        {
            SSM_UPNP_TEST_SetTestDiagSegId(testDiagSegId);
        }
    }
}


/******************************************************************************
 *  Function Name : SSM_UPNP_CUNIT_InitApplication
 *****************************************************************************/
 /*!
 *  \brief     	This would  Register the cunit and intialise the suites and
 *				internally its respective testcase.Finally makes a call for
 *				running all testcase.
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
void SSM_UPNP_CUNIT_InitApplication(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to)
{
	SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_CUNIT_InitApplication");

    if (CUE_SUCCESS != CU_initialize_registry())
    {
    	SSM_UPNP_TEST_DBG_ERROR(("Failed to initialise CUnit registry"));
    }
    else if (true!= AddSsmUpnpTestSuite(n_suites, suite_from, suite_to))
    {
    	SSM_UPNP_TEST_DBG_ERROR(("Failed to initialise CUnit suites"));
    }
    else
    {
        Ssm_Upnp_Run_Tests();

        if (false== CU_get_number_of_tests_failed())
        {
        	/*SSM_UPNP_TEST_DBG_INFO(("----------------- CI_CHECKPOINT TESTS PASSED BY CUNIT -----------------"));*/
        }
        else
        {
        	/*SSM_UPNP_TEST_DBG_INFO(("----------------- CI_CHECKPOINT TESTS FAILED BY CUNIT -----------------"));*/
        }

		SSM_UPNP_TEST_PRINTF(("\n"));
		SSM_UPNP_TEST_PRINTF(("------------------------- SSM UPNP API's CUNIT RESULTS -------------------------\n"));
		SSM_UPNP_TEST_PRINTF(("		Number of suites run:-------[ %d ]\n", CU_get_number_of_suites_run()));
		SSM_UPNP_TEST_PRINTF(("		Number of suites failed:----[ %d ]\n", CU_get_number_of_suites_failed()));
		SSM_UPNP_TEST_PRINTF(("		Number of tests run:--------[ %d ]\n", CU_get_number_of_tests_run()));
		SSM_UPNP_TEST_PRINTF(("		Number of tests failed:-----[ %d ]\n", CU_get_number_of_tests_failed()));
		SSM_UPNP_TEST_PRINTF(("		Number of Asserts:----------[ %d ]\n", CU_get_number_of_asserts()));
		SSM_UPNP_TEST_PRINTF(("		Number of AssertsFailed:----[ %d ]\n", CU_get_number_of_failures()));
		SSM_UPNP_TEST_PRINTF(("		Number of FailureRecords:---[ %d ]\n", CU_get_number_of_failure_records()));
		SSM_UPNP_TEST_PRINTF(("-------------------------------------------------------------------------------\n"));


		/* The active test registry is freed, including all stored suites and
		 * associated tests. The most recent stored test results are also cleared.
		 */
        CU_cleanup_registry();

        sleep(2U);
        g_sync_ssm_upnp_ptr->control = SSM_UPNP_TEST_CLIENT_SHUTDOWN;
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0U);
}



