/*****************************************************************************
 *	File name : mhsi_test.c
 *	Purpose	  : This file contains MHSI Cunit task related functions and
 *				registering for Cunit.
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "diag_log.h"
#include "systemstring.h"

#include "mem_defs.h"
#include "memman_api.h"

/* mhsi and mhc */
#include "apimhsi.h"
#include "apimhc.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "TestRun.h"

/* mhsi test */
#include "mhsi_test_internal.h"

uint32_t g_mhsi_cunit_logging_id;



/* BB: testing check later these below macros to be controled by cfg file or mk file */
#define MHSI_CUNIT_NUM_OF_SUITES			(0)	/* currently not used, for future use */
#define MHSI_CUNIT_SUITE_FROM				(1) /* suite start */
#define MHSI_CUNIT_SUITE_TO					(3) /* suite end */

#define CU_AUTOMATED						(1) /* for CUNIT automation for xml report */
#define MHSI_CUNIT_MAX_CONFIG_LENGTH		(25)
#define MHSI_CUNIT_MAX_PAYLOAD_SIZE			(255U)
#define MHSI_CUNIT_EV_TASK_TERMINATE		(0xFF)

#define MHSI_CUNIT_COMP_NAME				("MHSI_CUNIT")
#define MHSI_CUNIT_CONFIG_FILE				("mhsi_cunit.cfg")

#define MHSI_CUNIT_UTIL_SECTION_MEMORY_POOL	("MHSI_CUNIT_MEMORY_CONFIGURATION")
#define MHSI_CUNIT_TASK_NAME                ("MHSI_CUNIT_TASK")
#define MHSI_CUNIT_KEYWORD_POOL_SIZE		("MHSI_CUNIT_POOL_SIZE")
#define MHSI_CUNIT_KEYWORD_POOL_NAME		("MHSI_CUNIT_POOL_NAME")

#define MHSI_CUNIT_UTIL_SECTION_TASK		("SYSTEMUTIL_THREAD")
#define MHSI_CUNIT_KEYWORD_TASK_STACK_SIZE	("MHSI_CUNIT_TASK_STACKSIZE")
#define MHSI_CUNIT_KEYWORD_TASK_PRIORITY	("MHSI_CUNIT_TASK_PRIO")

#define RESULT_FILE_ROOT "/NDS/CUnitAutomated"


//static ULONG f_mhsi_cunit_task_stack[MHSI_CUNIT_TASK_STACK_SIZE / 4];


MHSI_CUNIT_STATUS MHSI_CUNIT_Term(void);
MHSI_CUNIT_STATUS MHSI_CUNIT_Task_Create(void);
MHSI_CUNIT_STATUS MHSI_CUNIT_Task_Delete(void);
static void * MHSI_CUNIT_Task(void *payload);
MHSI_CUNIT_STATUS MHSI_CUNIT_MEM_POOL_MomoryCreate(void);
MHSI_CUNIT_STATUS MHSI_CUNIT_MEM_POOL_MomoryDelete(void);
MHSI_CUNIT_STATUS MHSI_CUNIT_MEM_POOL_SetHandle(MEMMAN_API_MemoryPoolHandle	* mhsi_cunit_pool_handle);
MEMMAN_API_MemoryPoolHandle* MHSI_CUNIT_MEM_POOL_GetHandle(void);
void* MHSI_CUNIT_MemMalloc(uint32_t size);
SYSTEM_STATUS MHSI_CUNIT_MemFree(void * ptr);
MHSI_CUNIT_STATUS MHSI_CUNIT_ReadCfgValue(void);
void MHSI_CUNIT_Trigger(void);
void MHSI_CUNIT_Init(void);
void MHSI_CUNIT_InitApplication(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to);

//uint32_t g_mhsi_cunit_logging_id; /* BB: moved to mhsi_test_internal.h file */
bool g_mhsi_cunit_initialized = false;
MHSI_CUNIT_TASK_CFG_PARAM g_mhsi_cunit_cfg_param;
SYSTEMUTIL_CTX_Context g_mhsi_cunit_thread_context;
SYSTEMUTIL_THR_Thread_t	g_mhsi_cunit_thread;


static MEMMAN_API_MemoryPoolHandle* f_mhsi_cunit_mem_pool_handle;
static uint32_t* f_mhsi_cunit_task_stack_addr;
static SYSTEMITC_API_QUEUE f_mhsi_cunit_event_queue;


/*****************************************************************************
 * Function Name : MHSI_CUNIT_Set_Result_Format
 * Description   : To ouput to the file in case of automated and
 *				   in basic to set the mode.
 *
 *****************************************************************************/
void MHSI_CUNIT_Set_Result_Format(char * test_suite_no)
{
    char	cunit_results_file[50];

#ifdef CU_AUTOMATED
    snprintf(cunit_results_file, sizeof(cunit_results_file), "/host/%s", test_suite_no);
    CU_set_output_filename(cunit_results_file);
#endif
#ifdef  CU_BASIC
    CU_basic_set_mode( CU_BRM_VERBOSE );
#endif
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_Run_Tests
 * Description   : To run testcase and output the result in the form of file
 *				   or console for either automated or basic
 *
 *****************************************************************************/
void MHSI_CUNIT_Run_Tests()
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
 * Function Name : MHSI_CUNIT_Init
 * Description   : This interface will create a buffer for postig events
 *				   internally and adds the cunit MHSI as new task.
 *
 *****************************************************************************/
void MHSI_CUNIT_Init() /* BB: warning: no previous prototype for 'MHSI_CUNIT_Init' */
{
    SYSTEM_STATUS			sys_status = SYSTEMUTIL_STATUS_OK;
	MHSI_CUNIT_STATUS		mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;

	do
	{
		if(g_mhsi_cunit_initialized == true)
		{
			break;
		}

        sys_status = DIAG_LOG_Init();
        if(DIAG_LOG_STATUS_SUCCESS != sys_status)
        {
            break;
        }

        sys_status = DIAG_LOG_RegisterTraceSegment((const char*)MHSI_CUNIT_COMP_NAME,
                                               (uint32_t)strlen(MHSI_CUNIT_COMP_NAME),
                                               NULL,
                                               &g_mhsi_cunit_logging_id);

        if(DIAG_LOG_STATUS_SUCCESS != sys_status)
        {
            break;
        }

        sys_status = DIAG_LOG_FormatTraceSegment(g_mhsi_cunit_logging_id, "", "", "%p %t %f@%l");
        if (sys_status != DIAG_LOG_STATUS_SUCCESS)
        {
            break;
        }


		if(SYSTEMITC_OK != (sys_status = SYSTEMITC_API_Init()))
		{
			break;
		}


		/* create MHSI_CUNIT memory pool */
		mhsi_cunit_status = MHSI_CUNIT_MEM_POOL_MomoryCreate();
		if(MHSI_CUNIT_STATUS_OK != mhsi_cunit_status)
		{

			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

		/* create MHSI_CUNIT task */
		mhsi_cunit_status = MHSI_CUNIT_Task_Create();
		if(MHSI_CUNIT_STATUS_OK != mhsi_cunit_status)
		{

			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

	}while(false);

}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_Term
 * Description   :
 *
 *****************************************************************************/
MHSI_CUNIT_STATUS MHSI_CUNIT_Term()
{
	MHSI_CUNIT_STATUS		mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;


	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Term"));
	MHSI_CUNIT_LOG_FN_ENTRY();


	if(g_mhsi_cunit_initialized == true)
	{
		/* kill MHSI_CUNIT task */
		mhsi_cunit_status = MHSI_CUNIT_Task_Delete();
		if(MHSI_CUNIT_STATUS_OK != mhsi_cunit_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT Task delete Failed, mhsi_cunit_status:[0x%X]",
									mhsi_cunit_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
		}
#if 0
		/* delete mhsi cunit memory pool */
		mhsi_cunit_status = MHSI_CUNIT_MEM_POOL_MomoryDelete();
		if(MHSI_CUNIT_STATUS_OK != mhsi_cunit_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT memory pool delete Failed, mhsi_cunit_status:[0x%X]",
									mhsi_cunit_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
		}

		/* Diag log unregister */
		sys_status = DIAG_LOG_UnregisterTraceSegment(g_mhsi_cunit_logging_id);
		if(DIAG_LOG_STATUS_SUCCESS != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("Diag Unregistered failed, sys_status:[0x%X]", sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
		}

		if(MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
		{
			g_mhsi_cunit_initialized = false;
			mhsi_cunit_status = MHSI_CUNIT_STATUS_OK;
		}
#endif
	}
	else
	{
		MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT not initialized"));
		mhsi_cunit_status = MHSI_CUNIT_STATUS_UNINITILIZED;
	}

	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);

	return (mhsi_cunit_status);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_Task_Create
 * Description   :
 *
 *****************************************************************************/
MHSI_CUNIT_STATUS MHSI_CUNIT_Task_Create()
{
	MHSI_CUNIT_STATUS		mhsi_cunit_status = MHSI_CUNIT_STATUS_OK;
    SYSTEM_STATUS			sys_status;
    uint32_t mainexit_value;
    uint32_t * p_mainexit_value = &mainexit_value;


	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Task_Create"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	do
	{
		mhsi_cunit_status = MHSI_CUNIT_ReadCfgValue();
		if(MHSI_CUNIT_STATUS_OK != mhsi_cunit_status)
		{
	    	MHSI_CUNIT_LOG_ERR(("Error reading mhsi cunit cfg file, mhsi_cunit_status:[0x%x]",
										mhsi_cunit_status));
	        mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

        /* Initialse the thread */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                    &(g_mhsi_cunit_thread),
                                                    MHSI_CUNIT_CONFIG_FILE,
                                                    MHSI_CUNIT_TASK_NAME))
        {
            MHSI_CUNIT_LOG_ERR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile fails"));
            mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
            break;
        }

        /* Create the context */
        if(SYSTEMUTIL_STATUS_OK !=
                    SYSTEMUTIL_CTX_ContextCreate(&(g_mhsi_cunit_thread_context),
                                                  MHSI_CUNIT_MemMalloc,
                                                  MHSI_CUNIT_MemFree,
                                                  NULL,
                                                  NULL))
        {
            MHSI_CUNIT_LOG_ERR(("MHSI QC Context creation failed"));
             mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
            break;
        }

	    sys_status = SYSTEMITC_API_CreateEventQueue(&f_mhsi_cunit_event_queue);
	    if(SYSTEMITC_OK != sys_status)
	    {
	    	MHSI_CUNIT_LOG_ERR(("create event queue failed, sys_status:[0x%x]", sys_status));
	        mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
	        break;
	    }


	    /* Set the stack Size */
	    sys_status = SYSTEMUTIL_THR_SetStack(&g_mhsi_cunit_thread,
		                                     g_mhsi_cunit_cfg_param.task_stack_size,
		                                     f_mhsi_cunit_task_stack_addr);
		if(SYSTEMUTIL_STATUS_OK != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT set stack size failed, sys_status:[0x%x]",
											sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}


	    /* Set the Priority */
	    sys_status = SYSTEMUTIL_THR_SetPriority(&g_mhsi_cunit_thread,
	                                        	g_mhsi_cunit_cfg_param.task_priority);
		if(SYSTEMUTIL_STATUS_OK != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT set priority Failed, sys_status:[0x%x]",
											sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

		if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(&g_mhsi_cunit_thread, SYSTEMUTIL_THR_STATE_JOINABLE))
        {
            printf("MHSI_CUNIT SYSTEMUTIL_THR_SetDetachState failed\n");
            mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
        }

	    /* Create the Thread */
	    sys_status = SYSTEMUTIL_THR_Create(	&g_mhsi_cunit_thread,
											"MHSI_CUNIT_TASK",
											MHSI_CUNIT_Task,
											NULL,
											g_mhsi_cunit_thread_context);
		if(SYSTEMUTIL_STATUS_OK != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT thread create Failed, sys_status:[0x%x]",
											sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}
	}while(false);

	if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
	{
	    g_mhsi_cunit_initialized = true;

	    printf("MHSI_TEST: calling MHSI_CUNIT_Trigger\n");
        MHSI_CUNIT_Trigger();

        (void) SYSTEMUTIL_THR_Join(&g_mhsi_cunit_thread, (void **) &p_mainexit_value);
        printf("\nExiting MHSI_CUNIT_TASK...\n");

        mhsi_cunit_status = MHSI_CUNIT_MEM_POOL_MomoryDelete();
		if(MHSI_CUNIT_STATUS_OK != mhsi_cunit_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT memory pool delete Failed, mhsi_cunit_status:[0x%X]",
									mhsi_cunit_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
		}

		/* Diag log unregister */
		sys_status = DIAG_LOG_UnregisterTraceSegment(g_mhsi_cunit_logging_id);
		if(DIAG_LOG_STATUS_SUCCESS != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("Diag Unregistered failed, sys_status:[0x%X]", sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
		}

		if(MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
		{
			g_mhsi_cunit_initialized = false;
			mhsi_cunit_status = MHSI_CUNIT_STATUS_OK;
		}
	}


	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);

    return(mhsi_cunit_status);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_Task_Delete
 * Description   :
 *
 *****************************************************************************/
MHSI_CUNIT_STATUS MHSI_CUNIT_Task_Delete()
{
	MHSI_CUNIT_STATUS mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;


	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Task_Delete"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	mhsi_cunit_status = MHSI_CUNIT_PostEventToMhsiCunitTask(MHSI_CUNIT_EV_TASK_TERMINATE,
															NULL,
															0);
	if(MHSI_CUNIT_STATUS_OK != mhsi_cunit_status)
	{
		MHSI_CUNIT_LOG_ERR(("posting event & payload to MHSI_CUNIT Task failed"));
	}

	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);

	return (mhsi_cunit_status);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_Trigger
 * Description   : This interface will trigger the cunit to run...
 *				   (this is activated from a key press.)
 *
 *****************************************************************************/
void MHSI_CUNIT_Trigger() /* BB: warning: no previous prototype for 'MHSI_CUNIT_Trigger' */
{
	MHSI_CUNIT_STATUS	mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;


	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Trigger"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	/* Post the event to MHSI CUNIT Task */
	mhsi_cunit_status = MHSI_CUNIT_PostEventToMhsiCunitTask(
	 									MHSI_CUNIT_TRIGGER_SUITE_EVENT,
										NULL,
										0);
	if(MHSI_CUNIT_STATUS_OK != mhsi_cunit_status)
	{
		MHSI_CUNIT_LOG_ERR(("posting event & payload to MHSI_CUNIT Task failed"));
	}

	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_Task
 * Description   : MHSI CUNIT task to process all events
 *
 *****************************************************************************/
static void * MHSI_CUNIT_Task(void *payload)
{
    SYSTEM_STATUS       sys_status;
    static int8_t       event_payload_data[255];
    uint32_t            event;
    int8_t*             event_payload;
    uint32_t            payload_length;
    bool                flag = true;

	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Task"));
	MHSI_CUNIT_LOG_FN_ENTRY();

    while (flag)
    {
        event_payload = event_payload_data;

        sys_status = SYSTEMITC_API_PendEvent(&f_mhsi_cunit_event_queue,
											SYSTEMITC_API_PEND_FOREVER);
        if(sys_status == SYSTEMITC_OK)
        {
            payload_length = MHSI_CUNIT_MAX_PAYLOAD_SIZE;

            sys_status  = SYSTEMITC_API_ReadEvent(&f_mhsi_cunit_event_queue,
												&event,
												event_payload,
												&payload_length);
            if(sys_status == SYSTEMITC_OK)
            {
                switch(event)
                {
                    case MHSI_CUNIT_TRIGGER_SUITE_EVENT:
                    {
                        MHSI_CUNIT_InitApplication(	MHSI_CUNIT_NUM_OF_SUITES,
                        							MHSI_CUNIT_SUITE_FROM,
                        							MHSI_CUNIT_SUITE_TO);
                    }
                    break;

					case MHSI_CUNIT_EV_TASK_TERMINATE:
					{
						MHSI_CUNIT_LOG_INFO(("Terminating MHSI_CUNIT Task"));
						sys_status = SYSTEMITC_API_DeleteEventQueue(&f_mhsi_cunit_event_queue);
						if(sys_status != SYSTEMITC_OK)
						{
							MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT queue deleting Failed, sys_status:[0x%x]",
													sys_status));
						}

						flag = false;
					}
					break;

                    default:
					{
						MHSI_CUNIT_LOG_INFO(("default case"));
					}
                    break;
                }
            }
        }
    }

	MHSI_CUNIT_LOG_FN_EXIT(sys_status);
	return NULL;
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_InitApplication
 * Description   : This would  Register the cunit and intialise the suites and
 *				   internally its respective testcase.Finally makes a call for
 *				   running all testcase.
 *
 *****************************************************************************/
void MHSI_CUNIT_InitApplication(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to)
{
	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_InitApplication"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("[ n_suites:suite_from:suite_to ]=[ %d:%d:%d ]",
									n_suites, suite_from, suite_to));



    if (CUE_SUCCESS != CU_initialize_registry())
    {
    	MHSI_CUNIT_LOG_ERR(("Failed to initialise MHSI CUnit registry"));
    }
    else if (true != MHSI_CUNIT_AddTestSuite(n_suites, suite_from, suite_to))
    {
    	MHSI_CUNIT_LOG_ERR(("Failed to initialise MHSI CUnit suites"));
    }
    else
    {
        CU_set_output_filename(RESULT_FILE_ROOT);
        MHSI_CUNIT_Run_Tests();

		MHSI_CUNIT_LOG_INFO(("\n"));
		MHSI_CUNIT_LOG_INFO(("------------------------- MHSI CUNIT RESULTS -------------------------"));
		MHSI_CUNIT_LOG_INFO(("		Number of suites run:-------[ %d ]", CU_get_number_of_suites_run()));
		MHSI_CUNIT_LOG_INFO(("		Number of suites failed:----[ %d ]", CU_get_number_of_suites_failed()));
		MHSI_CUNIT_LOG_INFO(("		Number of tests run:--------[ %d ]", CU_get_number_of_tests_run()));
		MHSI_CUNIT_LOG_INFO(("		Number of tests failed:-----[ %d ]", CU_get_number_of_tests_failed()));
		MHSI_CUNIT_LOG_INFO(("		Number of Asserts:----------[ %d ]", CU_get_number_of_asserts()));
		MHSI_CUNIT_LOG_INFO(("		Number of AssertsFailed:----[ %d ]", CU_get_number_of_failures()));
		MHSI_CUNIT_LOG_INFO(("		Number of FailureRecords:---[ %d ]", CU_get_number_of_failure_records()));
		MHSI_CUNIT_LOG_INFO(("----------------------------------------------------------------------\n"));
		/* The active test registry is freed, including all stored suites and
		 * associated tests. The most recent stored test results are also cleared.
		 */
        CU_cleanup_registry();

        MHSI_CUNIT_Term();
    }

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_CUNIT_STATUS_OK);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_MEM_POOL_MomoryCreate
 * Description   :
 *
 *****************************************************************************/
MHSI_CUNIT_STATUS MHSI_CUNIT_MEM_POOL_MomoryCreate()
{
	MHSI_CUNIT_STATUS			mhsi_cunit_status = MHSI_CUNIT_STATUS_OK;
	SYSTEM_STATUS				sys_status = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE			cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t					mhsi_cunit_pool_size;
    uint32_t					string_length;
    char						mhsi_cunit_pool_buff_name[MHSI_CUNIT_MAX_CONFIG_LENGTH];
	MEMMAN_API_MemoryPoolHandle *mhsi_cunit_mem_pool = NULL;


	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_MEM_POOL_MomoryCreate"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	do
	{
		/* open cfg file  - cfg file should be placed in path "/NDS/config/" */
		sys_status = SYSTEMCONFIG_OpenFile((char*)MHSI_CUNIT_CONFIG_FILE, &cfg_handle);
		if((SYSTEMCONFIG_STATUS_OK != sys_status) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
		{
			MHSI_CUNIT_LOG_ERR(("Failed to open config file, cfg_handle:[0x%x], sys_status:[0x%x]",
													cfg_handle, sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

		sys_status = SYSTEMCONFIG_GetIntegerValue(	cfg_handle,
													MHSI_CUNIT_UTIL_SECTION_MEMORY_POOL,
													MHSI_CUNIT_KEYWORD_POOL_SIZE,
													&mhsi_cunit_pool_size);
		if(SYSTEMCONFIG_STATUS_OK != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT config file read failed, sys_status:[0x%x]",
													sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

		string_length = MHSI_CUNIT_MAX_CONFIG_LENGTH;
		sys_status = SYSTEMCONFIG_GetStringValue(	cfg_handle,
													MHSI_CUNIT_UTIL_SECTION_MEMORY_POOL,
													MHSI_CUNIT_KEYWORD_POOL_NAME,
													&string_length,
													&mhsi_cunit_pool_buff_name[0]);
		if (SYSTEMCONFIG_STATUS_OK != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT mem pool name read from config file, sys_status:[0x%x]",
													sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

        sys_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(	&mhsi_cunit_mem_pool,
															&mhsi_cunit_pool_buff_name[0],
															NULL,
															mhsi_cunit_pool_size);
		if ((MEMMAN_API_STATUS_OK != sys_status) || (NULL == mhsi_cunit_mem_pool))
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT mem pool create failed, pool_size:[0x%x], sys_status:[0x%x]",
											mhsi_cunit_pool_size, sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}
        MHSI_CUNIT_MEM_POOL_SetHandle(mhsi_cunit_mem_pool);

        sys_status = SYSTEMCONFIG_CloseFile(cfg_handle);

        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
			MHSI_CUNIT_LOG_ERR(("Failed to close config file, sys_status:[0x%x]", sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
        }
	}while(false);

	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);

	return (mhsi_cunit_status);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_MEM_POOL_MomoryDelete
 * Description   :
 *
 *****************************************************************************/
MHSI_CUNIT_STATUS MHSI_CUNIT_MEM_POOL_MomoryDelete()
{
	MHSI_CUNIT_STATUS		mhsi_cunit_status = MHSI_CUNIT_STATUS_OK;
	SYSTEM_STATUS			sys_status = MEMMAN_API_STATUS_OK;


	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_MEM_POOL_MomoryDelete"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	if(NULL != f_mhsi_cunit_mem_pool_handle)
	{
		sys_status = MEMMAN_API_MemoryPoolDestroyP(f_mhsi_cunit_mem_pool_handle);
		if(MEMMAN_API_STATUS_OK != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT memory pool destroy Failed, sys_status:[0x%x]",
												sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
		}
		else
		{
			f_mhsi_cunit_mem_pool_handle = NULL;
		}
	}

	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);

	return (mhsi_cunit_status);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_MEM_POOL_SetHandle
 * Description   :
 *
 *****************************************************************************/
MHSI_CUNIT_STATUS MHSI_CUNIT_MEM_POOL_SetHandle(
					MEMMAN_API_MemoryPoolHandle	* mhsi_cunit_pool_handle)
{
	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_MEM_POOL_SetHandle"));
	MHSI_CUNIT_LOG_FN_ENTRY();


	f_mhsi_cunit_mem_pool_handle = mhsi_cunit_pool_handle;

	MHSI_CUNIT_LOG_FN_EXIT(MHSI_CUNIT_STATUS_OK);

	return (MHSI_CUNIT_STATUS_OK);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_MEM_POOL_GetHandle
 * Description   :
 *
 *****************************************************************************/
MEMMAN_API_MemoryPoolHandle* MHSI_CUNIT_MEM_POOL_GetHandle()
{
	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_MEM_POOL_GetHandle"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	MHSI_CUNIT_LOG_FN_EXIT(0U);

	return (f_mhsi_cunit_mem_pool_handle);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_MemMalloc
 * Description   :
 *
 *****************************************************************************/
void* MHSI_CUNIT_MemMalloc(uint32_t size)
{
    void *							ptr = NULL;
	MEMMAN_API_MemoryPoolHandle *	mhsi_cunit_pool_handle = NULL;
	MHSI_CUNIT_STATUS				mhsi_cunit_status = MHSI_CUNIT_STATUS_OK;


	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_MemMalloc"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("size:[%d]", size));

	do
	{
		mhsi_cunit_pool_handle = MHSI_CUNIT_MEM_POOL_GetHandle();
		if(NULL == mhsi_cunit_pool_handle)
		{
			MHSI_CUNIT_LOG_ERR(("mhsi_cunit_pool_handle is NULL, mhsi_cunit_pool_handle:[0x%x]",
									mhsi_cunit_pool_handle));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

	    ptr = MEMMAN_API_AllocStaticP(mhsi_cunit_pool_handle, size);
	    if(NULL == ptr)
	    {
	    	MHSI_CUNIT_LOG_ERR(("MEMMAN_API_AllocStaticP failed, ptr:[0x%x]", ptr));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
	    }

	}while(false);

	MHSI_CUNIT_LOG_INFO(("ptr:[0x%x]", ptr));
	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);

    return ((void *)ptr);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_MemFree
 * Description   :
 *
 *****************************************************************************/
SYSTEM_STATUS MHSI_CUNIT_MemFree(void * ptr)
{
	MEMMAN_API_MemoryPoolHandle *	mhsi_cunit_pool_handle = NULL;
	MHSI_CUNIT_STATUS				mhsi_cunit_status = MHSI_CUNIT_STATUS_OK;
	SYSTEM_STATUS	 				sys_status = MEMMAN_API_STATUS_NULL_POINTER;


    MHSI_CUNIT_LOG_DECLARE_FN("MHSI_CUNIT_MemFree");
    MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("ptr:[0x%x]", ptr));

	do
	{
		mhsi_cunit_pool_handle = MHSI_CUNIT_MEM_POOL_GetHandle();
		if(NULL == mhsi_cunit_pool_handle)
		{
			MHSI_CUNIT_LOG_ERR(("mhsi_cunit_pool_handle is NULL, mhsi_cunit_pool_handle:[0x%x]",
									mhsi_cunit_pool_handle));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

	    sys_status = MEMMAN_API_FreeStaticP(mhsi_cunit_pool_handle, ptr);
	    if(MEMMAN_API_STATUS_OK != sys_status)
	    {
			MHSI_CUNIT_LOG_ERR(("MEMMAN_API_FreeStaticP failed, sys_status:[0x%x]",
									sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
	    }

	}while(false);


    MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);
    return(MHSI_CUNIT_STATUS_OK);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_ReadCfgValue
 * Description   :
 *
 *****************************************************************************/
MHSI_CUNIT_STATUS MHSI_CUNIT_ReadCfgValue()
{
	MHSI_CUNIT_STATUS 		mhsi_cunit_status = MHSI_CUNIT_STATUS_OK;
    SYSTEM_STATUS			sys_status = MHC_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE		cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;


	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_ReadCfgValue"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	do
	{
		/* open cfg file */
		sys_status = SYSTEMCONFIG_OpenFile((char*)MHSI_CUNIT_CONFIG_FILE, &cfg_handle);
		if((SYSTEMCONFIG_STATUS_OK != sys_status) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
		{
			MHSI_CUNIT_LOG_ERR(("Failed to open MHSI_CUNIT config file, sys_status:[0x%x]",
													sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

		/* read mhsi cunit task stack size from cfg */
		sys_status = SYSTEMCONFIG_GetIntegerValue(	cfg_handle,
													MHSI_CUNIT_UTIL_SECTION_TASK,
													MHSI_CUNIT_KEYWORD_TASK_STACK_SIZE,
													&(g_mhsi_cunit_cfg_param.task_stack_size));
		if(SYSTEMCONFIG_STATUS_OK != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT config file read failed for task stack size, sys_status:[0x%x]",
													sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

		/* allocate memory for mhsi cunit task stack */
		f_mhsi_cunit_task_stack_addr = MHSI_CUNIT_MemMalloc(g_mhsi_cunit_cfg_param.task_stack_size);
		if(NULL == f_mhsi_cunit_task_stack_addr)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT_MemMalloc failed, f_mhsi_cunit_task_stack_addr:[0x%x]",
											f_mhsi_cunit_task_stack_addr));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

		/* read mhsi cunit task priority from cfg */
		sys_status = SYSTEMCONFIG_GetIntegerValue(	cfg_handle,
													MHSI_CUNIT_UTIL_SECTION_TASK,
													MHSI_CUNIT_KEYWORD_TASK_PRIORITY,
													&(g_mhsi_cunit_cfg_param.task_priority));
		if (SYSTEMCONFIG_STATUS_OK != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT config file read failed for task priority, sys_status:[0x%x]",
											sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

		/* close cfg file */
		sys_status = SYSTEMCONFIG_CloseFile(cfg_handle);
		if(SYSTEMCONFIG_STATUS_OK != sys_status)
		{
			MHSI_CUNIT_LOG_ERR(("Failed to close MHSI_CUNIT config file, sys_status:[0x%x]",
													sys_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
			break;
		}

	}while(false);

	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);

	return (mhsi_cunit_status);
}


/*****************************************************************************
 * Function Name : MHSI_CUNIT_PostEventToMhsiCunitTask
 * Description   :
 *
 *****************************************************************************/
MHSI_CUNIT_STATUS MHSI_CUNIT_PostEventToMhsiCunitTask(	uint32_t event,
														const void* payload,
														uint32_t payload_length)
{
    SYSTEM_STATUS		sys_status = SYSTEMITC_OK;
    MHSI_CUNIT_STATUS	mhsi_cunit_status = MHSI_CUNIT_STATUS_OK;


	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_PostEventToMhsiCunitTask"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("event:[0x%x], payload:[0x%x], payload_length:[%d]",
								event, payload, payload_length));

    /* Post event to MHSI_CUNIT Task */
    sys_status = SYSTEMITC_API_PostEvent(&f_mhsi_cunit_event_queue,
	                                      event,
	                                      payload,
	                                      payload_length);
    if(SYSTEMITC_OK != sys_status)
    {
        MHSI_CUNIT_LOG_ERR(("Posting of event:[0x%X] to MHSI_CUNIT task failed, sys_status:[0x%X]\n",
										event, sys_status));

        mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    }

	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);

    return (mhsi_cunit_status);
}

