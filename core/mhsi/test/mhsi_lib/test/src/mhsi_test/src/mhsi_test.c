/*****************************************************************************
 *	File name : mhsi_test.c
 *	Purpose	  : This file contains MHSI Cunit task related functions and
 *				registering for Cunit.
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>

#include "ucos.h"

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

#define MHSI_CUNIT_THREAD_SIZE	(16384)
#define MHSI_CUNIT_THREAD_PRIO	(167)

/* BB: testing check later these below macros to be controled by cfg file or mk file */
#define MHSI_CUNIT_NUM_OF_SUITES			(0)	/* currently not used, for future use */
#define MHSI_CUNIT_SUITE_FROM				(1) /* suite start */
#define MHSI_CUNIT_SUITE_TO					(5) /* suite end */

#define CU_AUTOMATED						(1) /* for CUNIT automation for xml report */
#define MHSI_CUNIT_MAX_CONFIG_LENGTH		(25)
#define MHSI_CUNIT_MAX_PAYLOAD_SIZE			(255U)
#define MHSI_CUNIT_EV_TASK_TERMINATE		(0xFF)

#define MHSI_CUNIT_TASK_NAME                ("MHSI_CUNIT_TASK")
#define MHSI_CUNIT_KEYWORD_POOL_SIZE		("MHSI_CUNIT_POOL_SIZE")

#define MHSI_CUNIT_POOL_SIZE				(204800)
#define MHSI_CUNIT_POOL_NAME				("MHSI_CUNIT_POOL_NAME")

#define RESULT_FILE_ROOT ".//NDS//CUnitAutomated"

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
void MHSI_CUNIT_Trigger(void);
void MHSI_CUNIT_Init(void);
void MHSI_CUNIT_InitApplication(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to);

bool g_mhsi_cunit_initialized = false;
MHSI_CUNIT_TASK_CFG_PARAM g_mhsi_cunit_cfg_param;
SYSTEMUTIL_CTX_Context g_mhsi_cunit_thread_context;
SYSTEMUTIL_THR_Thread_t	g_mhsi_cunit_thread;


static MEMMAN_API_MemoryPoolHandle* f_mhsi_cunit_mem_pool_handle;
static uint32_t* f_mhsi_cunit_task_stack_addr;
static SYSTEMITC_API_QUEUE f_mhsi_cunit_event_queue;

extern 	OS_EVENT	*g_Test_App_Kill;

uint32_t g_mhsi_cunit_logging_id = INVALID_COMP_ID;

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
void MHSI_CUNIT_Init()
{
	MHSI_CUNIT_STATUS		mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;

	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Init"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	do
	{
		if(g_mhsi_cunit_initialized == true)
		{
			break;
		}

		if(SYSTEMITC_OK != (mhsi_cunit_status = SYSTEMITC_API_Init()))
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT_Init Failed, mhsi_cunit_status:[0x%X]",
									mhsi_cunit_status));
			break;
		}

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

	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);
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

		/* delete mhsi cunit memory pool */
		mhsi_cunit_status = MHSI_CUNIT_MEM_POOL_MomoryDelete();
		if(MHSI_CUNIT_STATUS_OK != mhsi_cunit_status)
		{
			MHSI_CUNIT_LOG_ERR(("MHSI_CUNIT memory pool delete Failed, mhsi_cunit_status:[0x%X]",
									mhsi_cunit_status));
			mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
		}

		if(MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
		{
			g_mhsi_cunit_initialized = false;
			mhsi_cunit_status = MHSI_CUNIT_STATUS_OK;
		}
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

	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Task_Create"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	do
	{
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

		g_mhsi_cunit_cfg_param .task_stack_size	= MHSI_CUNIT_THREAD_SIZE;
		g_mhsi_cunit_cfg_param .task_priority	= MHSI_CUNIT_THREAD_PRIO;

		f_mhsi_cunit_task_stack_addr = MHSI_CUNIT_MemMalloc( g_mhsi_cunit_cfg_param .task_stack_size );

		if(f_mhsi_cunit_task_stack_addr != NULL)
		{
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

        MHSI_CUNIT_Trigger();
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

						OSSemPost ( g_Test_App_Kill );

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
#if MHSI_CUNIT_OWN_PARTITION
	SYSTEM_STATUS				sys_status = SYSTEMCONFIG_STATUS_NOT_OK;
    uint32_t					mhsi_cunit_pool_size;
    char						mhsi_cunit_pool_buff_name[MHSI_CUNIT_MAX_CONFIG_LENGTH];
	MEMMAN_API_MemoryPoolHandle *mhsi_cunit_mem_pool = NULL;


	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_MEM_POOL_MomoryCreate"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	do
	{
		mhsi_cunit_pool_size = MHSI_CUNIT_POOL_SIZE;

		strcpy(&mhsi_cunit_pool_buff_name[0], MHSI_CUNIT_POOL_NAME );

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

	}while(false);

	MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);
#endif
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
#if MHSI_CUNIT_OWN_PARTITION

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
#endif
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
#if MHSI_CUNIT_OWN_PARTITION
	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_MEM_POOL_SetHandle"));
	MHSI_CUNIT_LOG_FN_ENTRY();


	f_mhsi_cunit_mem_pool_handle = mhsi_cunit_pool_handle;

	MHSI_CUNIT_LOG_FN_EXIT(MHSI_CUNIT_STATUS_OK);
#endif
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
#if MHSI_CUNIT_OWN_PARTITION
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
#else
	ptr = malloc( size );
#endif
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
#if MHSI_CUNIT_OWN_PARTITION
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
#else
	if ( NULL != ptr )
	{
		free( ptr );
	}
#endif

	}while(false);


    MHSI_CUNIT_LOG_FN_EXIT(mhsi_cunit_status);
    return(MHSI_CUNIT_STATUS_OK);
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


