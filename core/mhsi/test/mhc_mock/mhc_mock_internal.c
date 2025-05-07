/*****************************************************************************
 * File Name : mhc_mock_internal.c
 * Purpose   : Contains internal function implementations for MHC MOCK
 *
 *****************************************************************************/

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <pthread.h>
#include "apimhc.h"
#include "systemstring.h"
#include "apimhsi.h"
#include "mhc_mock_internal.h"
#include "mhc_mock_config.h"

#include "diag_log.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemconfig_private.h"
#include "systemutil_ctx_private.h"
#include "memman_api.h"

#include "mem_defs.h"


#ifdef MHC_FS_BFS_SUPPORTED
#include "bfs.h"		/* for Evolution */
#endif /* MHC_FS_BFS_SUPPORTED */

#ifdef MHC_FS_POSIX_SUPPORTED
#include <fcntl.h>		/* for Fusion */
#endif /* MHC_FS_POSIX_SUPPORTED */



#define MOCK_MHC_COMP_NAME					("MOCK_MHC")
#define MOCK_MHC_CONFIG_FILE				("mhc_mock.cfg")

/* For Fusion */
#ifdef MHC_FS_POSIX_SUPPORTED
#define MOCK_MHC_TASK_NAME                  ("MOCK_MHC_TASK")
#define MOCK_MHC_KEYWORD_TASK_STACK_SIZE	("MOCK_MHC_TASK_STACKSIZE")
#define MOCK_MHC_KEYWORD_TASK_PRIORITY		("MOCK_MHC_TASK_PRIO")
#endif

/* For Evolution */
#ifdef MHC_FS_BFS_SUPPORTED
#define MOCK_MHC_KEYWORD_TASK_STACK_SIZE	("MOCK_MHC_TASK_STACK_SIZE")
#define MOCK_MHC_KEYWORD_TASK_PRIORITY		("MOCK_MHC_TASK_PRIORITY")
#endif

//#define MOCK_MHC_KEYWORD_THREAD_NAME		("MOCK_MHC_THREAD_NAME")	/* BB: not used */
#define MOCK_MHC_UTIL_SECTION_MEMORY_POOL	("MOCK_MHC_MEMORY_CONFIGURATION")
#define MOCK_MHC_KEYWORD_POOL_SIZE			("MOCK_MHC_POOL_SIZE")
#define MOCK_MHC_KEYWORD_POOL_NAME			("MOCK_MHC_POOL_NAME")

/* For both Fusion & Evolution, Fusion require util section name as "SYSTEMUTIL_THREAD" */
#define MOCK_MHC_UTIL_SECTION_TASK			("SYSTEMUTIL_THREAD")

//#define MOCK_MHC_UTIL_SECTION_APPLICATION	("MOCK_MHC_APPLICATION_CONFIGURATION")	/* BB: not used */
//#define MOCK_MHC_KEYWORD_APPLICATION_PID	("MOCK_MHC_APPLICATION_PID")			/* BB: not used */
//#define MOCK_MHC_KEYWORD_APPLICATION_ID		("MOCK_MHC_APPLICATION_ID")			/* BB: not used */

#define MOCK_MHC_EV_TASK_TERMINATE			(0xFF)	/* to terminater MOCK_MHC_Task */
#define MOCK_MHC_MAX_PAYLOAD_SIZE			(255U)	/* max payload size for MHC MOCK */
#define MOCK_MHC_MAX_CONFIG_LENGTH			(25)	/* max string length that is read from cfg files */
#define MOCK_MHC_MAX_ALARM_HANDLERS			(900)	/* max alaram handle count - need to increase if we are running many test cases */


#define MHC_MOCK_INTERNAL_CANCEL_ALARM (1234U)

/* common struct contaning members to be read from cfg file */
typedef struct MOCK_MHC_TASK_CFG_PARAM
{
	uint32_t	task_priority;			/* mock mhc task priority */
	uint32_t	task_stack_size;		/* mock mhc stack size */
	uint32_t	max_payload_size;		/* mock mhc max payload size */
	uint16_t	application_pid;		/* application pid */
	uint8_t		application_id;			/* application id */
}MOCK_MHC_TASK_CFG_PARAM;


extern MOCK_MHC_API_GLOBAL_DATA g_mock_mhc_global_data;

/* Global declerations */
bool g_mock_mhc_initialized = false;
bool g_mock_mhc_suspended = false;
uint32_t g_mock_mhc_logging_id;
MOCK_MHC_TASK_CFG_PARAM g_mock_mhc_cfg_param;
SYSTEMUTIL_THR_Thread_t	g_mock_mhc_thread;
SYSTEMUTIL_CTX_Context g_mock_mhc_thread_context;
MHC_API_CLIENT_LISTENER g_mock_mhc_client_listener;
MOCK_MHC_EVENT_LIST_TO_POST g_mock_mhc_ev_list_to_post[MOCK_MHC_MAX_ALARM_HANDLERS];

/* static declerations */
static uint32_t* f_mock_mhc_task_stack_addr;
static MEMMAN_API_MemoryPoolHandle* f_mock_mhc_mem_pool_handle;
static SYSTEMITC_API_QUEUE f_mock_mhc_event_queue;

/* Declerations for MHC MOCK internal functions */
MOCK_MHC_STATUS MOCK_MHC_Init(void);
MOCK_MHC_STATUS MOCK_MHC_Term(void);
MOCK_MHC_STATUS MOCK_MHC_Task_Create(void);
MOCK_MHC_STATUS MOCK_MHC_Task_Delete(void);
MOCK_MHC_STATUS MOCK_MHC_MEM_POOL_MomoryCreate(void);
MOCK_MHC_STATUS MOCK_MHC_MEM_POOL_MomoryDelete(void);
MOCK_MHC_STATUS MOCK_MHC_MEM_POOL_SetHandle(MEMMAN_API_MemoryPoolHandle* mock_mhc_pool_handle);
MEMMAN_API_MemoryPoolHandle* MOCK_MHC_MEM_POOL_GetHandle(void);
void* MOCK_MHC_MemMalloc(uint32_t size);
void MOCK_MHC_MemFree(void * ptr);
static void MOCK_MHC_Task(void);
MOCK_MHC_STATUS MOCK_MHC_ReadCfgValue(void);
MOCK_MHC_STATUS MOCK_MHC_CopyFilesToStorage(
							MOCK_MHC_FILE_DETAILS_CFG *	in_file_details,
							MHC_API_HANDLE				mod_handle,
							uint8_t *					storage_data,
							MHC_API_MODULE_STORAGE_TYPE	storage_type);
MOCK_MHC_STATUS MOCK_MHC_GetModInfoByHandle(
								MOCK_MHC_FILE_DETAILS_CFG * in_file_details,
								MHC_API_HANDLE 	mod_handle,
								uint16_t *		mod_index,
								uint8_t *		mod_name,
								uint32_t *		mod_ver);
MOCK_MHC_STATUS MOCK_MHC_WriteToBFS(uint8_t *	storage_data,
									uint8_t *	buff,
									uint32_t	f_size);
MOCK_MHC_STATUS MOCK_MHC_WriteToPOSIX(uint8_t *	storage_data,
									uint8_t *	buff,
									uint32_t	f_size);



/*****************************************************************************
 * Function Name : MOCK_MHC_Init
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_Init()
{
	MOCK_MHC_STATUS 	mock_mhc_status = MOCK_MHC_STATUS_OK;
	SYSTEM_STATUS		sys_status = SYSTEMUTIL_STATUS_OK;

	//MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_Init"));	/* BB: fusion */
	//MOCK_MHC_LOG_FN_ENTRY();	/* BB: fusion */

	do
	{
		if(g_mock_mhc_initialized == true)
		{
			//MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC is already initialized")); /* BB: fusion */
			mock_mhc_status = MOCK_MHC_STATUS_ALREADY_INITIALIZED;
			break;
		}

		/* DIAG LOG Init - added for Fusion */
        sys_status = DIAG_LOG_Init();
        if(DIAG_LOG_STATUS_SUCCESS != sys_status)
        {
            mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
            break;
        }

		/* Diag log registration */
		sys_status = DIAG_LOG_RegisterTraceSegment((const char*)MOCK_MHC_COMP_NAME,
													strlen(MOCK_MHC_COMP_NAME),
													NULL,
													&g_mock_mhc_logging_id);
		if(DIAG_LOG_STATUS_SUCCESS != sys_status)
		{
			//MOCK_MHC_LOG_ERR(("--ERR-- Diag Registration failed for MOCK MHC, sys_status[0x%X]",
			//										sys_status)); /* BB: fusion */
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

		/* create MOCK MHC memory pool */
		mock_mhc_status = MOCK_MHC_MEM_POOL_MomoryCreate();
		if(MOCK_MHC_STATUS_OK != mock_mhc_status)
		{
			//MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC memory pool create Failed, mock_mhc_status[0x%X]", mock_mhc_status)); /* BB: fusion */
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

		/* create MOCK MHC task */
		mock_mhc_status = MOCK_MHC_Task_Create();
		if(MOCK_MHC_STATUS_OK != mock_mhc_status)
		{
			//MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC Task create failed, mock_mhc_status[0x%X]", mock_mhc_status)); /* BB: fusion */
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

    	sys_status = SYSTEMALARM_Init();
    	if(sys_status != SYSTEMALARM_STATUS_OK)
    	{
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
    	}

		if(MOCK_MHC_STATUS_OK == mock_mhc_status)
		{
			g_mock_mhc_initialized = true;
		}
	}while(false);


	//MOCK_MHC_LOG_FN_EXIT(mock_mhc_status); /* BB: fusion */

	return (mock_mhc_status);
}

/*****************************************************************************
 * Function Name : MOCK_MHC_Term
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_Term()
{
	SYSTEM_STATUS		sys_status;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_Term"));
	MOCK_MHC_LOG_FN_ENTRY();

	if(g_mock_mhc_initialized == true)
	{
		/* kill MOCK_MHC task */
		sleep(5);
		mock_mhc_status = MOCK_MHC_Task_Delete();
		if(MOCK_MHC_STATUS_OK != mock_mhc_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC Task delete Failed, mock_mhc_status:[0x%X]", mock_mhc_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
		}

		/* delete mock mhc memory pool */
		mock_mhc_status = MOCK_MHC_MEM_POOL_MomoryDelete();
		if(MOCK_MHC_STATUS_OK != mock_mhc_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC memory pool delete Failed, mock_mhc_status:[0x%X]", mock_mhc_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
		}

		/* destroy context */
		sys_status = SYSTEMUTIL_CTX_ContextDestroy(g_mock_mhc_thread_context);
		if(sys_status != SYSTEMUTIL_STATUS_OK)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC Context Deletion failed"));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
		}

		/* Diag log unregister */
		sys_status = DIAG_LOG_UnregisterTraceSegment(g_mock_mhc_logging_id);
		if(DIAG_LOG_STATUS_SUCCESS != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- Diag log Unregistered failed, sys_status:[0x%X]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
		}

		/* Diag log Term */
		sys_status = DIAG_LOG_Term();
		if(DIAG_LOG_STATUS_SUCCESS != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- Diag Log Term failed, sys_status:[0x%X]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
		}

		if(MOCK_MHC_STATUS_OK == mock_mhc_status)
		{
			g_mock_mhc_initialized = false;
			mock_mhc_status = MOCK_MHC_STATUS_OK;
		}
	}
	else
	{
		MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC not initialized"));
		mock_mhc_status = MOCK_MHC_STATUS_UNINITILIZED;
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_Task_Create
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_Task_Create()
{
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_OK;
    SYSTEM_STATUS		sys_status;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_Task_Create"));
	MOCK_MHC_LOG_FN_ENTRY();

	do
	{
		mock_mhc_status = MOCK_MHC_ReadCfgValue();
		if(MOCK_MHC_STATUS_OK != mock_mhc_status)
		{
	    	MOCK_MHC_LOG_ERR(("--ERR-- Error reading mock mhc cfg file, mock_mhc_status:[0x%x]", mock_mhc_status));
	        mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

		/* Initialse the thread - added for Fusion */
		sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&(g_mock_mhc_thread),
				                                                    MOCK_MHC_CONFIG_FILE,
				                                                    MOCK_MHC_TASK_NAME);
		if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            MOCK_MHC_LOG_ERR(("--ERR-- SYSTEMUTIL_THR_InitThreadParamFromConfigFile fails"));
            mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
            break;
        }

		/* create event queue */
	    sys_status = SYSTEMITC_API_CreateEventQueue(&f_mock_mhc_event_queue);
	    if(SYSTEMITC_OK != sys_status)
	    {
	    	MOCK_MHC_LOG_ERR(("--ERR-- create event queue failed, sys_status:[0x%x]", sys_status));
	        mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	        break;
	    }

	    /* Set the stack Size */
	    sys_status = SYSTEMUTIL_THR_SetStack(&g_mock_mhc_thread,
		                                     g_mock_mhc_cfg_param.task_stack_size,
		                                     f_mock_mhc_task_stack_addr);
		if(SYSTEMUTIL_STATUS_OK != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC set stack size failed, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}


	    /* Set the Priority */
	    sys_status = SYSTEMUTIL_THR_SetPriority(&g_mock_mhc_thread,
	                                        	g_mock_mhc_cfg_param.task_priority);
		if(SYSTEMUTIL_STATUS_OK != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC set priority Failed, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

		/* context creation */
        sys_status = SYSTEMUTIL_CTX_ContextCreate(&g_mock_mhc_thread_context,
        											MOCK_MHC_MallocCallback,
        											MOCK_MHC_FreeCallback,
        											NULL,
        											NULL);
		if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC Context creation failed sys_status:[0x%X'", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
            break;
        }

	    /* Create the Thread */
	    sys_status = SYSTEMUTIL_THR_Create(	&g_mock_mhc_thread,
											"MOCK_MHC_TASK",
											MOCK_MHC_Task,
											NULL,
											g_mock_mhc_thread_context);
		if(SYSTEMUTIL_STATUS_OK != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC thread create Failed, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}
	}while(false);


	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

    return(mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_MallocCallback
 *
 * Description	 : Alloc function callback for context creation.
 *					size - memory size requested
 *					returns the pointer to the memory block.
 *
 *****************************************************************************/
void *MOCK_MHC_MallocCallback(uint32_t size)
{
    void* ptr;

    MOCK_MHC_LOG_DECLARE_FN("MOCK_MHC_MallocCallback");
    MOCK_MHC_LOG_FN_ENTRY();

    ptr = MOCK_MHC_MemMalloc(size);

    MOCK_MHC_LOG_FN_EXIT(MOCK_MHC_STATUS_OK);

    return(ptr);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_FreeCallback
 *
 * Description	 : free function callback for context creation.
 *					ptr - memory pointer to be freed
 *					MHSI_INT_STATUS_OK - SUCCESS.
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_FreeCallback(void *ptr)
{
    MOCK_MHC_LOG_DECLARE_FN("MOCK_MHC_FreeCallback");
    MOCK_MHC_LOG_FN_ENTRY();

	MOCK_MHC_MemFree(ptr);

    MOCK_MHC_LOG_FN_EXIT(MOCK_MHC_STATUS_OK);

    return(MOCK_MHC_STATUS_OK);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_Task_Delete
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_Task_Delete()
{
	MOCK_MHC_STATUS mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_Task_Delete"));
	MOCK_MHC_LOG_FN_ENTRY();

	mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(	MOCK_MHC_EV_TASK_TERMINATE,
														NULL,
														0);
	if(MOCK_MHC_STATUS_OK != mock_mhc_status)
	{
		MOCK_MHC_LOG_ERR(("--ERR-- posting event & payload to MOCK MHC Task failed"));
	}

    (void)sleep(2);
	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_MEM_POOL_MomoryCreate
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_MEM_POOL_MomoryCreate()
{
	MOCK_MHC_STATUS				mock_mhc_status = MOCK_MHC_STATUS_OK;
	SYSTEM_STATUS				sys_status = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE			cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t					mock_mhc_pool_size;
    uint32_t					string_length;
    char						mock_mhc_pool_buff_name[MOCK_MHC_MAX_CONFIG_LENGTH];
	MEMMAN_API_MemoryPoolHandle *mock_mhc_mem_pool= NULL;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_MEM_POOL_MomoryCreate"));
	MOCK_MHC_LOG_FN_ENTRY();

	do
	{
		/* open cfg file - cfg file should be placed in path "/NDS/config/" */
		sys_status = SYSTEMCONFIG_OpenFile((char*)MOCK_MHC_CONFIG_FILE, &cfg_handle);
		if((SYSTEMCONFIG_STATUS_OK != sys_status) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
		{
			MOCK_MHC_LOG_ERR(("--ERR-- Failed to open config file, cfg_handle:[0x%x], sys_status:[0x%x]", cfg_handle, sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

		sys_status = SYSTEMCONFIG_GetIntegerValue(	cfg_handle,
													MOCK_MHC_UTIL_SECTION_MEMORY_POOL,
													MOCK_MHC_KEYWORD_POOL_SIZE,
													&mock_mhc_pool_size);
		if(SYSTEMCONFIG_STATUS_OK != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC config file read failed, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

		string_length = MOCK_MHC_MAX_CONFIG_LENGTH;
		sys_status = SYSTEMCONFIG_GetStringValue(	cfg_handle,
													MOCK_MHC_UTIL_SECTION_MEMORY_POOL,
													MOCK_MHC_KEYWORD_POOL_NAME,
													&string_length,
													&mock_mhc_pool_buff_name[0]);
		if (SYSTEMCONFIG_STATUS_OK != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC mem pool name read from config file, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

        sys_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(	&mock_mhc_mem_pool,
															&mock_mhc_pool_buff_name[0],
															NULL,
															mock_mhc_pool_size);
		if ((MEMMAN_API_STATUS_OK != sys_status) || (NULL == mock_mhc_mem_pool))
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC mem pool create failed, pool_size:[0x%x], sys_status:[0x%x]", mock_mhc_pool_size, sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}
        MOCK_MHC_MEM_POOL_SetHandle(mock_mhc_mem_pool);

        sys_status = SYSTEMCONFIG_CloseFile(cfg_handle);
        if (SYSTEMCONFIG_STATUS_OK != sys_status)
        {
			MOCK_MHC_LOG_ERR(("--ERR-- Failed to close config file, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
        }
	}while(false);

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_MEM_POOL_MomoryDelete
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_MEM_POOL_MomoryDelete()
{
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_OK;
	SYSTEM_STATUS		sys_status = MEMMAN_API_STATUS_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_MEM_POOL_MomoryDelete"));
	MOCK_MHC_LOG_FN_ENTRY();

	if(NULL != f_mock_mhc_mem_pool_handle)
	{
		sys_status = MEMMAN_API_MemoryPoolDestroyP(f_mock_mhc_mem_pool_handle);
#if 1	/* BB: MEMMAN_API_MemoryPoolDestroyP() is returninig 0 or 1 -- check solved by taking latest baseline of cmcf */
		if(MEMMAN_API_STATUS_OK != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC memory pool destroy Failed, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
		}
#else
		if(MOCK_MHC_STATUS_OK != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC memory pool destroy Failed, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
		}
#endif
		else
		{
			f_mock_mhc_mem_pool_handle = NULL;
		}
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_MEM_POOL_SetHandle
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_MEM_POOL_SetHandle(MEMMAN_API_MemoryPoolHandle* mock_mhc_pool_handle)
{
	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_MEM_POOL_SetHandle"));
	MOCK_MHC_LOG_FN_ENTRY();

	f_mock_mhc_mem_pool_handle = mock_mhc_pool_handle;

	MOCK_MHC_LOG_FN_EXIT(MOCK_MHC_STATUS_OK);

	return (MOCK_MHC_STATUS_OK);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_MEM_POOL_GetHandle
 * Description   :
 *
 *****************************************************************************/
MEMMAN_API_MemoryPoolHandle* MOCK_MHC_MEM_POOL_GetHandle()
{
	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_MEM_POOL_GetHandle"));
	MOCK_MHC_LOG_FN_ENTRY();

	MOCK_MHC_LOG_INFO(("f_mock_mhc_mem_pool_handle:[0x%x]", f_mock_mhc_mem_pool_handle));

	MOCK_MHC_LOG_FN_EXIT(0U);

	return (f_mock_mhc_mem_pool_handle);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_MemMalloc
 * Description   :
 *
 *****************************************************************************/
void* MOCK_MHC_MemMalloc(uint32_t size)
{
    void *							ptr = NULL;
	MEMMAN_API_MemoryPoolHandle *	mock_mhc_pool_handle = NULL;
	MOCK_MHC_STATUS					mock_mhc_status = MOCK_MHC_STATUS_OK;


	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_MemMalloc"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("size:[%d]", size));

	do
	{
		mock_mhc_pool_handle = MOCK_MHC_MEM_POOL_GetHandle();
		if(NULL == mock_mhc_pool_handle)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- mock_mhc_pool_handle is NULL, mock_mhc_pool_handle:[0x%x]",
									mock_mhc_pool_handle));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

	    ptr = MEMMAN_API_AllocStaticP(mock_mhc_pool_handle, size);
	    if(NULL == ptr)
	    {
	    	MOCK_MHC_LOG_ERR(("--ERR-- MEMMAN_API_AllocStaticP failed, ptr:[0x%x]", ptr));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	    }

	}while(false);

	MOCK_MHC_LOG_INFO(("ptr:[0x%x]", ptr));
	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

    return ((void *)ptr);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_MemFree
 * Description   :
 *
 *****************************************************************************/
void MOCK_MHC_MemFree(void * ptr)
{
	MEMMAN_API_MemoryPoolHandle *	mock_mhc_pool_handle = NULL;
	MOCK_MHC_STATUS					mock_mhc_status = MOCK_MHC_STATUS_OK;
	SYSTEM_STATUS	 				sys_status = MEMMAN_API_STATUS_NULL_POINTER;


    MOCK_MHC_LOG_DECLARE_FN("MOCK_MHC_MemFree");
    MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("ptr:[0x%x]", ptr));

	do
	{
		mock_mhc_pool_handle = MOCK_MHC_MEM_POOL_GetHandle();
		if(NULL == mock_mhc_pool_handle)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- mock_mhc_pool_handle is NULL, mock_mhc_pool_handle:[0x%x]",
									mock_mhc_pool_handle));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

	    sys_status = MEMMAN_API_FreeStaticP(mock_mhc_pool_handle, ptr);
	    if(MEMMAN_API_STATUS_OK != sys_status)
	    {
			MOCK_MHC_LOG_ERR(("--ERR-- MEMMAN_API_FreeStaticP failed, sys_status:[0x%x]",
									sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	    }

	}while(false);


    MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_Task
 * Description   : MHC MOCK task to process all events
 *
 *****************************************************************************/
static void MOCK_MHC_Task(void)
{
	SYSTEM_STATUS		sys_status;
	static int8_t		payload_data[MOCK_MHC_MAX_PAYLOAD_SIZE];
	uint32_t			event;
	int8_t *			payload;
	uint32_t			payload_length;
	bool				flag = true;
	bool                post_event = false;
	MHC_API_MODULE_DATA	module_pl;
	MOCK_MHC_PAYLOAD_CFG *	module_pl_cfg_info = NULL;
    uint16_t            cfg_type;
    MOCK_MHC_PAYLOAD_CFG payload_cfg;
    MHC_API_APPLICATION_INFO app_info;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_Task"));
	MOCK_MHC_LOG_FN_ENTRY();

    while (flag)
    {
        		(void)usleep(50000U);

        payload = payload_data;

        sys_status = SYSTEMITC_API_PendEvent(&f_mock_mhc_event_queue,
											SYSTEMITC_API_PEND_FOREVER);
		if(SYSTEMITC_OK == sys_status)
		{
	        payload_length = MOCK_MHC_MAX_PAYLOAD_SIZE;

            sys_status = SYSTEMITC_API_ReadEvent(&f_mock_mhc_event_queue,
                                          		&event,
                                          		payload,
                                          		&payload_length);
            if(SYSTEMITC_OK == sys_status)
            {

                switch(event)
                {
                    case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("handle:[0x%x] posting to MHSI, CC - MHC_API_EVENT_CLIENT_APPLICATION_FOUND",
												module_pl_cfg_info->module_handle));
						app_info.media_connection = module_pl_cfg_info->mediaconn_handle;

						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_CLIENT,
									module_pl_cfg_info->module_handle, /* client handle */
									event,
									&app_info);
                    }
                    break;

                    case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("handle:[0x%x] posting to MHSI, CC - MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND",
												module_pl_cfg_info->module_handle));
						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_CLIENT,
									module_pl_cfg_info->module_handle, /* client handle */
									event,
									NULL); /* currently payload is sent as NULL as MHSI is not using payload data */
					}
                    break;

                    case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("handle:[0x%x] posting to MHSI, DC - MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS",
												module_pl_cfg_info->module_handle));
						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_CLIENT,
									module_pl_cfg_info->module_handle, /* client handle */
									event,
									NULL); /* currently payload is sent as NULL as MHSI is not using payload data */
					}
                    break;

                    case MHC_API_EVENT_SESSION_AC_ACQUIRED:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("handle:[0x%x] posting to MHSI, CS - MHC_API_EVENT_SESSION_AC_ACQUIRED",
												module_pl_cfg_info->module_handle));

						if(true == g_mock_mhc_suspended)
                        {
                            MOCK_MHC_LOG_ERR(("Session SUSPENDED not posting event now"));
                        }
                        else
                        {
                            SYSTEMALARM_Cancel(module_pl_cfg_info->alarm_handle);

                            MOCK_MHC_GetEvPLInfoByAlarmHandle(module_pl_cfg_info->alarm_handle,
                            								0,
                            								&cfg_type,
                            								&payload_cfg,
                            								true);

                            /* Cancel alarm */
                            module_pl_cfg_info->alarm_handle = 0U;

    						g_mock_mhc_client_listener(
    									0,
    									MHC_API_HANDLE_TYPE_SESSION,
    									module_pl_cfg_info->module_handle, /* session handle */
    									event,
    									NULL); /* currently payload is sent as NULL as MHSI is not using payload data */

                        }
					}
                    break;

                    case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("handle:[0x%x] posting to MHSI, CS - MHC_API_EVENT_SESSION_AC_TIMED_OUT",
												module_pl_cfg_info->module_handle));
						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_SESSION,
									module_pl_cfg_info->module_handle, /* session handle */
									event,
									NULL); /* currently payload is sent as NULL as MHSI is not using payload data */
					}
                    break;

                    case MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("status:[0x%x] posting to MHSI, DS - MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS",
												module_pl_cfg_info->status));
						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_SESSION,
									0,
									event,
									(MHC_API_TAG)module_pl_cfg_info->status);
					}
                    break;

                    case MHC_API_EVENT_MODULE_OPENED:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("handle:[0x%x] posting to MHSI, M_OM - MHC_API_EVENT_MODULE_OPENED",
												module_pl_cfg_info->module_handle));

						module_pl.version = module_pl_cfg_info->version_no;

                        if(true == g_mock_mhc_suspended)
                        {
                            MOCK_MHC_LOG_INFO(("Session SUSPENDED not posting event now"));
                        }
                        else
                        {
                            MOCK_MHC_STATUS status;
                            SYSTEM_STATUS alarm_status;

                            status = MOCK_MHC_GetEvPLInfoByAlarmHandle(module_pl_cfg_info->alarm_handle,
                            								0,
                            								&cfg_type,
                            								&payload_cfg,
                            								true);

                            /* Cancel alarm */
                            alarm_status = SYSTEMALARM_Cancel(module_pl_cfg_info->alarm_handle);
                            if(SYSTEMALARM_STATUS_OK != alarm_status)
                            {
                                MOCK_MHC_LOG_INFO(("STSTEMALARM_Cancel FAILED for handle 0x%x, status 0x%x",
                                                  module_pl_cfg_info->alarm_handle,
                                                  alarm_status));
                            }
                            module_pl_cfg_info->alarm_handle = 0U;

                            if(status == MOCK_MHC_STATUS_OK)
                            {
        						g_mock_mhc_client_listener(
        									0,
        									MHC_API_HANDLE_TYPE_MODULE,
        									module_pl_cfg_info->module_handle,
        									event,
        									&module_pl);
                            }

                        }
                    }
                    break;

                    case MHC_API_EVENT_MODULE_TIMED_OUT:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("handle:[0x%x] posting to MHSI, M_TO - MHC_API_EVENT_MODULE_TIMED_OUT",
												module_pl_cfg_info->module_handle));

						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_MODULE,
									module_pl_cfg_info->module_handle,
									event,
									&(module_pl_cfg_info->module_handle));
                    }
                    break;

                    case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("handle:[0x%x] posting to MHSI, M_AF - MHC_API_EVENT_MODULE_ACQUISITION_FAILED",
												module_pl_cfg_info->module_handle));

						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_MODULE,
									module_pl_cfg_info->module_handle,
									event,
									&(module_pl_cfg_info->module_handle));
                    }
                    break;

                    case MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("handle:[0x%x] posting to MHSI, CM - MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS",
												module_pl_cfg_info->module_handle));

						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_MODULE,
									module_pl_cfg_info->module_handle,
									event,
									(MHC_API_TAG)module_pl_cfg_info->status);
					}
                    break;

                    case MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS:
                    {
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("handle:[0x%x] posting to MHSI, DM - MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS",
												module_pl_cfg_info->module_handle));
						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_MODULE,
									module_pl_cfg_info->module_handle,
									event,
									(MHC_API_TAG)module_pl_cfg_info->status);
                    }
                    break;

					case MHC_API_EVENT_MODULE_VERSION_CHANGED:
					{
					    printf("MOCK TASK: MHC_API_EVENT_MODULE_VERSION_CHANGED\n");
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
					    if(NULL != g_mock_mhc_global_data.mm_params.tc_listener)
        				{
        				    MOCK_MHC_LOG_INFO(("Calling Test Callback"));
                            g_mock_mhc_global_data.mm_params.tc_listener(&post_event,module_pl_cfg_info->module_handle);
        				}
					    else
					    {
					        post_event = true;
					    }

					    if(true == post_event)
					    {

    						MOCK_MHC_LOG_INFO(("handle:[0x%x]ver_no:[%d] posting to MHSI, M_MV - MHC_API_EVENT_MODULE_VERSION_CHANGED",
    													module_pl_cfg_info->module_handle,module_pl_cfg_info->version_no));

						module_pl.version = module_pl_cfg_info->version_no;

						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_MODULE,
    									module_pl_cfg_info->module_handle,
									event,
									&module_pl.version);

                            post_event = false;

                            MOCK_MHC_GetEvPLInfoByAlarmHandle(module_pl_cfg_info->alarm_handle,
                            								0,
                            								&cfg_type,
                            								&payload_cfg,
                            								true);

                            /* Cancel alarm */
                            SYSTEMALARM_Cancel(module_pl_cfg_info->alarm_handle);
                            module_pl_cfg_info->alarm_handle = 0U;
					    }
					    else
					    {
					        (void)sleep(1U);
					        printf("MOCK TASK: not posting event\n");
					    }
					}
					break;

					case MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS:
					{
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("status:[%d] posting to MHSI, MM_En - MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS",
													module_pl_cfg_info->status));

						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_MODULE,
									0,
									event,
									(MHC_API_TAG)module_pl_cfg_info->status);
					}
					break;

					case MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS:
					{
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("status:[%d] posting to MHSI, MM_Di - MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS",
													module_pl_cfg_info->status));

						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_MODULE,
									0,
									event,
									(MHC_API_TAG)module_pl_cfg_info->status);
					}
					break;

                    case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
                    {
                        printf(("MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS\n"));
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("status:[%d] posting to MHSI, - MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS",
													module_pl_cfg_info->status));

                        g_mock_mhc_suspended = true;
						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_SESSION,
									0,
									event,
									(MHC_API_TAG)module_pl_cfg_info->status);

                    }
                    break;

                    case MHC_API_EVENT_SESSION_SUSPENDED:
                    {
                        printf(("MHC_API_EVENT_SESSION_SUSPENDED\n"));
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("status:[%d] posting to MHSI, - MHC_API_EVENT_SESSION_SUSPENDED",
													module_pl_cfg_info->status));

                        g_mock_mhc_suspended = true;
						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_SESSION,
									0,
									event,
									(MHC_API_TAG)module_pl_cfg_info->status);

                    }
                    break;

                    case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
                    {
                        printf(("MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS\n"));
						module_pl_cfg_info = (MOCK_MHC_PAYLOAD_CFG *)payload;
						MOCK_MHC_LOG_INFO(("status:[%d] posting to MHSI, - MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS",
													module_pl_cfg_info->status));
                        g_mock_mhc_suspended = false;
						g_mock_mhc_client_listener(
									0,
									MHC_API_HANDLE_TYPE_SESSION,
									0,
									event,
									(MHC_API_TAG)module_pl_cfg_info->status);

                    }
                    break;

					case MOCK_MHC_EV_TASK_TERMINATE:
					{
						MOCK_MHC_LOG_INFO(("<<<<<<<<<<<<<<< Terminating MOCK MHC Task >>>>>>>>>>>>>>>"));
						sys_status = SYSTEMITC_API_DeleteEventQueue(&f_mock_mhc_event_queue);
						if(sys_status != SYSTEMITC_OK)
						{
							MOCK_MHC_LOG_ERR(("--ERR-- MOCK MHC queue deleting Failed, sys_status:[0x%x]", sys_status));
						}

						flag = false;
					}
					break;

                    case MHC_MOCK_INTERNAL_CANCEL_ALARM:
                    {
                        printf("Cancelling Alarm\n");
                        /* Cancel alarm */
                        SYSTEMALARM_Cancel(module_pl_cfg_info->alarm_handle);
                    }
                    break;

                    default:
                    {
						/* default case */
						MOCK_MHC_LOG_INFO(("--ERR-- -------- default case ---------, event:[0x%x]", event));
                    }
                    break;
                }
                (void)memset(module_pl_cfg_info, 0, sizeof(MOCK_MHC_PAYLOAD_CFG));
            }
			else
			{
				MOCK_MHC_LOG_ERR(("--ERR-- SYSTEMITC_API_ReadEvent, FAILED, sys_status:[0x%x]", sys_status));
			}
        }
		else
		{
			MOCK_MHC_LOG_ERR(("--ERR-- SYSTEMITC_API_PendEvent, FAILED, sys_status:[0x%x]", sys_status));
		}
    }

    MOCK_MHC_LOG_INFO(("Exited mock mhc task"));
    MOCK_MHC_LOG_FN_EXIT(0);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_ReadCfgValue
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_ReadCfgValue()
{
	MOCK_MHC_STATUS 		mock_mhc_status = MOCK_MHC_STATUS_OK;
    SYSTEM_STATUS			sys_status = MHC_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE		cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;


	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_ReadCfgValue"));
	MOCK_MHC_LOG_FN_ENTRY();

	do
	{
		/* open cfg file */
		sys_status = SYSTEMCONFIG_OpenFile((char*)MOCK_MHC_CONFIG_FILE, &cfg_handle);
		if((SYSTEMCONFIG_STATUS_OK != sys_status) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
		{
			MOCK_MHC_LOG_ERR(("--ERR-- Failed to open MOCK_MHC config file, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

		/* read mock mhc task stack size from cfg */
		sys_status = SYSTEMCONFIG_GetIntegerValue(	cfg_handle,
													MOCK_MHC_UTIL_SECTION_TASK,
													MOCK_MHC_KEYWORD_TASK_STACK_SIZE,
													&(g_mock_mhc_cfg_param.task_stack_size));
		if(SYSTEMCONFIG_STATUS_OK != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC config file read failed for task stack size, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

		/* allocate memory for mock mhc task stack */
		f_mock_mhc_task_stack_addr = MOCK_MHC_MemMalloc(g_mock_mhc_cfg_param.task_stack_size);
		if(NULL == f_mock_mhc_task_stack_addr)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_MemMalloc failed, f_mock_mhc_task_stack_addr:[0x%x]",
											f_mock_mhc_task_stack_addr));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

		/* read mock mhc task priority from cfg */
		sys_status = SYSTEMCONFIG_GetIntegerValue(	cfg_handle,
													MOCK_MHC_UTIL_SECTION_TASK,
													MOCK_MHC_KEYWORD_TASK_PRIORITY,
													&(g_mock_mhc_cfg_param.task_priority));
		if (SYSTEMCONFIG_STATUS_OK != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC config file read failed for task priority, sys_status:[0x%x]",
											sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

		/* close cfg file */
		sys_status = SYSTEMCONFIG_CloseFile(cfg_handle);
		if(SYSTEMCONFIG_STATUS_OK != sys_status)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- Failed to close MOCK_MHC config file, sys_status:[0x%x]", sys_status));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			break;
		}

	}while(false);

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_PostEventToMockMhcTask
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_PostEventToMockMhcTask(uint32_t event,
												const void* payload,
												uint32_t payload_length)
{
    SYSTEM_STATUS		sys_status = SYSTEMITC_OK;
    MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_PostEventToMockMhcTask"));
	MOCK_MHC_LOG_FN_ENTRY();

    /* Post event to MOCK MHC Task */
    sys_status = SYSTEMITC_API_PostEvent(&f_mock_mhc_event_queue,
	                                      event,
	                                      payload,
	                                      payload_length);
    if(SYSTEMITC_OK != sys_status)
    {
        MOCK_MHC_LOG_ERR(("--ERR-- Posting of event:[0x%X] to MOCK MHC task failed, sys_status:[0x%X]\n",
										event, sys_status));

        mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    }

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

    return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_UpdateClientListener
 * Description   :
 *
 *****************************************************************************/
void MOCK_MHC_UpdateClientListener(MHC_API_CLIENT_LISTENER listener)
{
	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_UpdateClientListener"));
	MOCK_MHC_LOG_FN_ENTRY();

    g_mock_mhc_client_listener = listener;

    MOCK_MHC_LOG_FN_EXIT(0U);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_GetClientListener
 * Description   :
 *
 *****************************************************************************/
MHC_API_CLIENT_LISTENER MOCK_MHC_GetClientListener()
{
	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_UpdateClientListener"));
	MOCK_MHC_LOG_FN_ENTRY();

    MOCK_MHC_LOG_FN_EXIT(0U);

    return (g_mock_mhc_client_listener);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_GetUniqueClientHandle
 * Description   :
 *
 *****************************************************************************/
MHC_API_HANDLE MOCK_MHC_GetUniqueClientHandle()
{
	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_GetUniqueClientHandle"));
	MOCK_MHC_LOG_FN_ENTRY();

    MOCK_MHC_LOG_FN_EXIT(0U);

	return(MHC_API_HANDLE_TYPE_CLIENT);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_GetUniqueSessionHandle
 * Description   :
 *
 *****************************************************************************/
MHC_API_HANDLE MOCK_MHC_GetUniqueSessionHandle()
{
	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_GetUniqueSessionHandle"));
	MOCK_MHC_LOG_FN_ENTRY();

    MOCK_MHC_LOG_FN_EXIT(0U);

	return(MHC_API_HANDLE_TYPE_SESSION);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_SetAlarmAndPayload
 * Description   :
 *
 *****************************************************************************/
SYSTEM_STATUS MOCK_MHC_SetAlarmAndPayload(
								uint16_t				cfg_type,
								uint32_t				ev_ct,
								SYSTEMALARM_Callback	alarm_callback_func_ptr,
								uint32_t				time_out_in_msecs,
								MOCK_MHC_PAYLOAD_CFG	payload_cfg,
								uint32_t				user_data)
{
	SYSTEM_STATUS				sys_status = SYSTEMALARM_STATUS_FAILED;
    SYSTEMALARM_ALARM_INFO		alarm_info;
	uint16_t					local_indx = MOCK_MHC_MAX_ALARM_HANDLERS;
	SYSTEMALARM_ALARM_HANDLE	alarm_handle;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_SetAlarmAndPayload"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("cfg_type:[%d], ev_ct:[%d], time_out:[%d]",
							cfg_type, ev_ct, time_out_in_msecs));

	{
	    alarm_info.is_absolute = false;
        if(time_out_in_msecs < 10)
        {
            time_out_in_msecs += 200;
        }
	    alarm_info.alarm_data.rel_info.timeout = time_out_in_msecs;


        if(((cfg_type == MOCK_MHC_API_MODULE_MONITORMODULE_CFG) &&
           (payload_cfg.event_id == MHC_API_EVENT_MODULE_VERSION_CHANGED)) ||
           ((cfg_type == MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG) &&
           (payload_cfg.event_id == MHC_API_EVENT_MODULE_OPENED)) ||
           ((cfg_type == MOCK_MHC_API_SESSION_CREATESESSION_CFG) &&
           (payload_cfg.event_id == MHC_API_EVENT_SESSION_AC_ACQUIRED)))
        {
            printf("IS REPEATING is true\n");
            alarm_info.alarm_data.rel_info.is_repeating = true;
        }
        else
        {
	        alarm_info.alarm_data.rel_info.is_repeating = false;
        }
	    alarm_info.alarm_data.rel_info.callback = alarm_callback_func_ptr;
		alarm_info.alarm_data.rel_info.user_data = user_data;

		sys_status = SYSTEMALARM_Set(&alarm_info, &alarm_handle);
		if(sys_status != SYSTEMALARM_STATUS_OK)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- SYSTEMALARM_Set failed, sys_status:[0x%x] RETRY", sys_status));
			(void)usleep(50000U);
			sys_status = SYSTEMALARM_Set(&alarm_info, &alarm_handle);
			if(sys_status != SYSTEMALARM_STATUS_OK)
			{
			    MOCK_MHC_LOG_ERR(("--ERR-- SYSTEMALARM_Set failed, sys_status:[0x%x] FAILED AGAIN", sys_status));
			}
		}

		if(SYSTEMALARM_STATUS_OK == sys_status)
		{
			/* setting - updating alarm_handle to global for later use(for getting - alarm callback) */
			for(local_indx = 0;
				local_indx < MOCK_MHC_MAX_ALARM_HANDLERS;
				local_indx++)
			{

				if(g_mock_mhc_ev_list_to_post[local_indx].used == false)
				{
					break;
				}
			}

			if(local_indx < MOCK_MHC_MAX_ALARM_HANDLERS)
			{
				g_mock_mhc_ev_list_to_post[local_indx].cfg_type = cfg_type;
				g_mock_mhc_ev_list_to_post[local_indx].a_handle = alarm_handle;
				g_mock_mhc_ev_list_to_post[local_indx].indx = ev_ct;
				g_mock_mhc_ev_list_to_post[local_indx].used = true;

				g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.event_id =
														payload_cfg.event_id;
				g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.version_no =
														payload_cfg.version_no;
				g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.module_handle =
														payload_cfg.module_handle;
				g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.status =
														payload_cfg.status;
				g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.mediaconn_handle=
														payload_cfg.mediaconn_handle;
                printf("Alarm handles = %d , %d\n", alarm_handle, g_mock_mhc_ev_list_to_post[local_indx].a_handle);
	    	    MOCK_MHC_LOG_INFO(("PUT indx %d used = %d, a_handle = %d, cfg = %d, eve_id = %d",
	    	               local_indx,
	                       g_mock_mhc_ev_list_to_post[local_indx].used,
	                       g_mock_mhc_ev_list_to_post[local_indx].a_handle,
	                       g_mock_mhc_ev_list_to_post[local_indx].cfg_type,
	                       g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.event_id));

			}
			else
			{
				/* reached max index */
				MOCK_MHC_LOG_INFO(("--ERR-- CHECK - local_indx reached MOCK_MHC_MAX_ALARM_HANDLERS, local_indx:[%d]",
											local_indx));
			}

			MOCK_MHC_LOG_INFO(("SET: alarm_handle:[0x%x], event_id:[0x%x], cfg_type:[%d], ev_ct:[%d], local_indx:[%d]",
										alarm_handle,
										g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.event_id,
										cfg_type,
										ev_ct,
										local_indx));
			printf("SET: alarm_handle:[0x%x], event_id:[0x%x], cfg_type:[%d], ev_ct:[%d], local_indx:[%d]",
										alarm_handle,
										g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.event_id,
										cfg_type,
										ev_ct,
										local_indx);
		}
	}
	MOCK_MHC_LOG_INFO(("alarm_handle:[0x%x]", alarm_handle));
	MOCK_MHC_LOG_FN_EXIT(sys_status);

	return (sys_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_GetModInfoByName
 *
 * Description   :
 *					[IN] 	 - uint8_t *		mod_name
 *				   	[IN/OUT] - MHC_API_HANDLE *	mod_handle
 *				   	[IN/OUT] - uint32_t *		mod_ver
 *				   	[IN/OUT] - uint16_t *		mod_index
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_GetModInfoByName(
										uint8_t *			mod_name,
										MHC_API_HANDLE *	mod_handle,
										uint32_t *			mod_ver,
										uint16_t *			mod_index,
										uint32_t *			event_id,
										uint32_t *			delay_in_ms)
{
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	uint16_t			file_ct = 0;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_GetModInfoByName"));
	MOCK_MHC_LOG_FN_ENTRY();

	for(file_ct = 0;
		file_ct < g_mock_mhc_global_data.ombn_params.file_details_cfg.file_count;
		file_ct++)
	{
		//MOCK_MHC_LOG_INFO(("file_ct:[%d], total_count:[%d], input mod_name:[%s], g_mod_name:[%s]",
			//			file_ct,
				//		g_mock_mhc_global_data.ombn_params.file_details_cfg.file_count,
					//	mod_name,
						//g_mock_mhc_global_data.ombn_params.file_details_cfg.file_info[file_ct].file_name));

		if(strcmp(	(char *)(g_mock_mhc_global_data.ombn_params.file_details_cfg.file_info[file_ct].file_name),
					(char *)mod_name) == 0)
		{
			if(mod_handle != NULL)
			{
				*mod_handle = g_mock_mhc_global_data.ombn_params.file_details_cfg.file_info[file_ct].file_handle;
				MOCK_MHC_LOG_INFO(("file_ct:[%d], *mod_handle:[0x%x], mod_name:[%s]",
									file_ct, *mod_handle, mod_name));
			}

			if(mod_ver != NULL)
			{
				*mod_ver = g_mock_mhc_global_data.ombn_params.file_details_cfg.file_info[file_ct].version;
				MOCK_MHC_LOG_INFO(("file_ct:[%d], *mod_ver:[%d], mod_name:[%s]",
									file_ct, *mod_ver, mod_name));
			}

			if(mod_index != NULL)
			{
				*mod_index = file_ct;
				MOCK_MHC_LOG_INFO(("file_ct:[%d], *mod_index:[%d], mod_name:[%s]",
									file_ct, *mod_index, mod_name));
			}

			if(event_id != NULL)
			{
				*event_id = g_mock_mhc_global_data.ombn_params.file_details_cfg.file_info[file_ct].event_id;
				MOCK_MHC_LOG_INFO(("file_ct:[%d], *event_id:[0x%x], mod_name:[%s]",
									file_ct, *event_id, mod_name));
			}

			if(delay_in_ms != NULL)
			{
				*delay_in_ms = g_mock_mhc_global_data.ombn_params.file_details_cfg.file_info[file_ct].delay_in_ms;
				MOCK_MHC_LOG_INFO(("file_ct:[%d], *delay_in_ms:[%d], mod_name:[%s]",
									file_ct, *delay_in_ms, mod_name));
			}

			mock_mhc_status = MOCK_MHC_STATUS_OK;
			break;
		}
	}

	if(	(mock_mhc_status == MOCK_MHC_STATUS_NOT_OK) &&
		(file_ct == g_mock_mhc_global_data.ombn_params.file_details_cfg.file_count)
	  )
	{
		MOCK_MHC_LOG_ERR(("--ERR-- input mod_name:[%s] - NOT FOUND", mod_name));

		MOCK_MHC_LOG_ERR(("--ERR-- mock_mhc_status:[0x%x], file_ct:[%d], g_file_ct:[%d]",
									mock_mhc_status,
									file_ct,
									g_mock_mhc_global_data.ombn_params.file_details_cfg.file_count));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_CopyFilesToStorage
 *
 * Description   :
 *					[IN] - MOCK_MHC_FILE_DETAILS_CFG *	in_file_details
 *					[IN] - MHC_API_HANDLE				mod_handle
 *					[IN] - uint8_t *					storage_path
 *					[IN] - MHC_API_MODULE_STORAGE_TYPE	storage_type
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_CopyFilesToStorage(
							MOCK_MHC_FILE_DETAILS_CFG *	in_file_details,
							MHC_API_HANDLE				mod_handle,
							uint8_t *					storage_data,
							MHC_API_MODULE_STORAGE_TYPE	storage_type)
{
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	char				f_name[MOCK_MHC_MAX_FILE_PATH_LENGTH] = {0}; /* BB: array length need to be checked */
	char				f_storage_path[MOCK_MHC_MAX_FILE_PATH_LENGTH] = {0}; /* BB: array length need to be checked */
	uint8_t *			buff = NULL;
	int      			f_desc = -1;
	int      			lseek_size_end = 0;
	int      			lseek_size_start = 0;
	size_t   			f_size = 0;
	int					close_status = -1;
#ifdef MHC_FS_POSIX_SUPPORTED
	ssize_t 			read_size = 0;
#else /* for evolution */
	uint32_t			read_size = 0;
#endif /* MHC_FS_POSIX_SUPPORTED */


	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_CopyFilesToStorage"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("mod_handle:[0x%x], storage_data:[%s], storage_type:[%d]",
							mod_handle, storage_data, storage_type));

	storage_type = storage_type; /* BB: not used currently, to avoide PC Lint */

	mock_mhc_status = MOCK_MHC_GetModInfoByHandle(
											in_file_details,
											mod_handle,
											NULL,
											(uint8_t*)(&f_name[0]),
											NULL);
	if(mock_mhc_status == MOCK_MHC_STATUS_OK)
	{
		MOCK_MHC_LOG_INFO(("g_src_storage_path:[%s], f_name:[%s]",
											in_file_details->src_storage_path,
											f_name));

		/* get the file path(configured by test case) */
		sprintf(f_storage_path, "%s%s",
				in_file_details->src_storage_path,
				f_name);

		MOCK_MHC_LOG_INFO(("full path including(f_storage_path + f_name):[%s]", f_storage_path));

		/* open the file provided by test case and get file desc */
		f_desc = open(f_storage_path, /*O_RDONLY*/0); /* BB: check for O_RDONLY */
		if(f_desc == -1)
		{
			MOCK_MHC_LOG_ERR(("--ERR-- open failed, file:[%s], f_desc:[%d]", f_storage_path, f_desc));
			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
		}
		else
		{
			/* get file size */
			lseek_size_end = lseek(f_desc, 0, SEEK_END); /* BB: check for SEEK_END */
			if(lseek_size_end == -1)
			{
				MOCK_MHC_LOG_ERR(("--ERR-- lseek failed, lseek_size_end:[%d], f_desc:[%d]",
										lseek_size_end, f_desc));
				mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			}

			lseek_size_start = lseek(f_desc, 0, SEEK_SET); /* BB: check for SEEK_SET */
			if(lseek_size_end == -1)
			{
				MOCK_MHC_LOG_ERR(("--ERR-- lseek failed, lseek_size_start:[%d], f_desc:[%d]",
										lseek_size_start, f_desc));
				mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			}

			f_size = (lseek_size_end - lseek_size_start);

			/* allocate memory to copy file data from locaion provided by test case */
			buff = MOCK_MHC_MemMalloc(f_size);
			if(NULL == buff)
			{
				MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_MemMalloc, FAILED, buff:[0x%x], f_size:[%d]",
										buff, f_size));
				mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			}
			else
			{
				/* read the file data provided by test case into allocated memory */
				MOCK_MHC_LOG_INFO(("read the file data of size:[%d]", f_size));
				read_size = read(f_desc, buff, f_size);
				if(read_size == 0)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- read failed, read_size:[%d], f_desc:[%d]",
										read_size, f_desc));
					mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
				}

#ifdef MHC_FS_BFS_SUPPORTED
				mock_mhc_status = MOCK_MHC_WriteToBFS(storage_data,
													buff,
													f_size);
				if(mock_mhc_status != MOCK_MHC_STATUS_OK)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_WriteToBFS FAILED"));
				}
#endif /* MHC_FS_BFS_SUPPORTED */

#ifdef MHC_FS_POSIX_SUPPORTED
				mock_mhc_status = MOCK_MHC_WriteToPOSIX(storage_data,
														buff,
														f_size);
				if(mock_mhc_status != MOCK_MHC_STATUS_OK)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_WriteToPOSIX FAILED"));
				}
#endif /* MHC_FS_POSIX_SUPPORTED */
			}

			MOCK_MHC_MemFree(buff);

			/* close the file provided by test case */
			close_status = close(f_desc);
			if(close_status == -1)
			{
				MOCK_MHC_LOG_ERR(("--ERR-- close failed, close_status:[%d], f_desc:[%d]",
										close_status, f_desc));
				mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
			}
		}
	}
	else
	{
		MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_GetModInfoByHandle, FAILED"));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return (mock_mhc_status);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_GetModInfoByHandle
 *
 * Description   :
 *					[IN]	 - MOCK_MHC_FILE_DETAILS_CFG * in_file_details
 *					[IN] 	 - MHC_API_HANDLE 	mod_handle
 *				   	[IN/OUT] - uint16_t *		mod_index
 *				   	[IN/OUT] - uint8_t *		mod_name
 *				   	[IN/OUT] - uint32_t *		mod_ver
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_GetModInfoByHandle(
								MOCK_MHC_FILE_DETAILS_CFG * in_file_details,
								MHC_API_HANDLE 	mod_handle,
								uint16_t *		mod_index,
								uint8_t *		mod_name,
								uint32_t *		mod_ver)
{
	uint16_t		file_ct = 0;
	bool			module_handle_match = false;
	MOCK_MHC_STATUS	mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_GetModInfoByHandle"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("mod_handle:[0x%x]", mod_handle));

		    printf("mod_handle:[0x%x]", mod_handle);

	if(in_file_details != NULL)
	{
		for(file_ct = 0;
			file_ct < in_file_details->file_count;
			file_ct++)
		{
		    printf("File handle = 0x%x\n",in_file_details->file_info[file_ct].file_handle);
			if(mod_handle == in_file_details->file_info[file_ct].file_handle)
			{
				if(mod_index != NULL)
				{
					*mod_index = file_ct;
					MOCK_MHC_LOG_INFO(("mod_handle:[0x%x], *mod_index:[%d]", mod_handle, *mod_index));
				}

				if(mod_name != NULL)
				{
					strcpy( (char *)mod_name,
							(char *)in_file_details->file_info[file_ct].file_name);
					MOCK_MHC_LOG_INFO(("mod_handle:[0x%x], mod_name:[%s]", mod_handle, mod_name));
				}

				if(mod_ver != NULL)
				{
					*mod_ver = in_file_details->file_info[file_ct].version;
					MOCK_MHC_LOG_INFO(("mod_handle:[0x%x], *mod_ver:[%d]", mod_handle, *mod_ver));
				}

				module_handle_match = true;
				mock_mhc_status = MOCK_MHC_STATUS_OK;
				break;
			}
		}
	}
	else
	{
		MOCK_MHC_LOG_ERR(("--ERR-- in_file_details:[0x%x]", in_file_details));
	}

	if((module_handle_match != true) || (mock_mhc_status != MOCK_MHC_STATUS_OK))
	{
		MOCK_MHC_LOG_ERR(("--ERR-- mod handle not matched, mock_mhc_status:[0x%x], module_handle_match:[%d]",
							mock_mhc_status, module_handle_match));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return(mock_mhc_status);
}

#ifdef MHC_FS_BFS_SUPPORTED
/*****************************************************************************
 * Function Name : MOCK_MHC_WriteToBFS
 *
 * Description   :
 *					[IN]	 - uint8_t *	storage_data
 *					[IN] 	 - uint8_t *	buff
 *				   	[IN/OUT] - uint32_t		f_size
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_WriteToBFS(uint8_t *	storage_data,
									uint8_t *	buff,
									uint32_t	f_size)
{
	BFS_FILE *			out_f_ptr = NULL;
	uint32_t			bfs_status = 0;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_OK;


	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_WriteToBFS"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("storage_data:[%s], buff:[0x%x], f_size:[%d]",
								storage_data, buff, f_size));

	/* open the file provided by MHSI */
	out_f_ptr = BFS_API_Open((char *)storage_data, READWRITE_WRITE_FROM_BEGINNING);
	if(out_f_ptr == NULL) /* success = valid file pointer, failure = NULL */
	{
		MOCK_MHC_LOG_ERR(("--ERR-- BFS_API_Open failed, out_f_ptr:[0x%x]", out_f_ptr));
		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	}

	/* write to location(BFS memory) provided by MHSI */
	bfs_status = BFS_API_Write(buff, f_size, out_f_ptr);
	if(bfs_status == 0) /* success = num bytes written, failure = 0 */
	{
		MOCK_MHC_LOG_ERR(("--ERR-- BFS_API_Write failed, bfs_status:[0x%x][%d]",
							bfs_status, bfs_status));
		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	}

	/* close the file provided by MHSI */
	bfs_status = BFS_API_Close(out_f_ptr);
	if(bfs_status == BFS_VALUE_INVALID) /* success = 0, failure = BFS_VALUE_INVALID */
	{
		MOCK_MHC_LOG_ERR(("--ERR-- BFS_API_Close failed, bfs_status:[0x%x]",
							bfs_status));
		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return(mock_mhc_status);
}
#endif /* MHC_FS_BFS_SUPPORTED */


#ifdef MHC_FS_POSIX_SUPPORTED
/*****************************************************************************
 * Function Name : MOCK_MHC_WriteToPOSIX
 *
 * Description   :
 *					[IN]	 - uint8_t *	storage_data
 *					[IN] 	 - uint8_t *	buff
 *				   	[IN/OUT] - uint32_t		f_size
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_WriteToPOSIX(uint8_t *	storage_data,
									uint8_t *	buff,
									uint32_t	f_size)
{
	int					posix_fp_handle;
	uint32_t			num_bytes_written;
	uint32_t			posix_return_status;
	MOCK_MHC_STATUS		mock_mhc_status = MOCK_MHC_STATUS_OK;


	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_WriteToPOSIX"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("storage_data:[%s], buff:[0x%x], f_size:[%d]",
								storage_data, buff, f_size));

	/* open the file provided by MHSI */
	posix_fp_handle = open((char *)storage_data,O_CREAT + O_TRUNC + O_RDWR, S_IRUSR + S_IWUSR);
	if(posix_fp_handle < 0)
	{
		MOCK_MHC_LOG_ERR(("--ERR-- POSIX open failed, posix_fp_handle:[%d]",
									posix_fp_handle));
		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	}

	/* write to location(POSIX memory) provided by MHSI */
	num_bytes_written = write(posix_fp_handle, (unsigned char *) buff, (size_t)f_size);
	if((num_bytes_written == 0) && (num_bytes_written != f_size))
	{
		MOCK_MHC_LOG_ERR(("--ERR-- POSIX write failed, num_bytes_written:[%lu]",
									num_bytes_written));
		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	}

	/* close the file provided by MHSI */
	posix_return_status = close(posix_fp_handle);
	if(posix_return_status != 0)
	{
		MOCK_MHC_LOG_ERR(("--ERR-- POSIX close failed, posix_return_status:[%d]",
									posix_return_status));
		mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return(mock_mhc_status);
}
#endif /* MHC_FS_POSIX_SUPPORTED */


/*****************************************************************************
 * Function Name : MOCK_MHC_GetModInfoByIndex
 *
 * Description   :
 *					[IN] 	 - uint16_t			mod_index
 *				   	[IN/OUT] - uint8_t *		mod_name
 *				   	[IN/OUT] - MHC_API_HANDLE *	mod_handle
 *				   	[IN/OUT] - uint32_t *		mod_ver
 *
 *****************************************************************************/
void MOCK_MHC_GetModInfoByIndex(uint16_t		mod_index,
								uint8_t *		mod_name,
								MHC_API_HANDLE *mod_handle,
								uint32_t *		mod_ver)
{
	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_GetModInfoByIndex"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("mod_index:[%d]", mod_index));


	if(mod_name != NULL)
	{
		strcpy( (char *)mod_name,
				(char *)g_mock_mhc_global_data.ombn_params.file_details_cfg.file_info[mod_index].file_name);
		MOCK_MHC_LOG_INFO(("mod_index:[%d], mod_name:[%s]", mod_index, mod_name));

	}

	if(mod_handle != NULL)
	{
		*mod_handle = g_mock_mhc_global_data.ombn_params.file_details_cfg.file_info[mod_index].file_handle;
		MOCK_MHC_LOG_INFO(("mod_index:[%d], *mod_handle:[0x%x]", mod_index, *mod_handle));

	}

	if(mod_ver != NULL)
	{
		*mod_ver = g_mock_mhc_global_data.ombn_params.file_details_cfg.file_info[mod_index].version;
		MOCK_MHC_LOG_INFO(("mod_index:[%d], *mod_ver:[%d]", mod_index, *mod_ver));

	}

    MOCK_MHC_LOG_FN_EXIT(0U);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_AlarmCallbackFunc
 * Description   :
 *
 *****************************************************************************/
void MOCK_MHC_AlarmCallbackFunc(
						SYSTEMALARM_ALARM_HANDLE	alarm_handle,
						uint32_t					user_data_handle)
{
	MOCK_MHC_STATUS			mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
	uint16_t				cfg_type = 0;
	MOCK_MHC_PAYLOAD_CFG	payload_cfg = {0};


	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_AlarmCallbackFunc"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("alarm_handle:[0x%x], user_data_handle:[%d]",
								alarm_handle, user_data_handle));

	mock_mhc_status = MOCK_MHC_GetEvPLInfoByAlarmHandle(alarm_handle,
														user_data_handle,
														&cfg_type,
														&payload_cfg,
														false);
	if(mock_mhc_status != MOCK_MHC_STATUS_OK)
	{
		MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_GetEvPLInfoByAlarmHandle, FAILED, mock_mhc_status:[0x%x] RETRY",
						mock_mhc_status));
		(void)usleep(50000U);
		mock_mhc_status = MOCK_MHC_GetEvPLInfoByAlarmHandle(alarm_handle,
														user_data_handle,
														&cfg_type,
														&payload_cfg,
														false);
		if(mock_mhc_status != MOCK_MHC_STATUS_OK)
	    {
		    MOCK_MHC_LOG_ERR(("--ERR-- MOCK_MHC_GetEvPLInfoByAlarmHandle, FAILED AGAIN, mock_mhc_status:[0x%x] ",
						       mock_mhc_status));
		    payload_cfg.alarm_handle = alarm_handle;
		    payload_cfg.event_id = MHC_MOCK_INTERNAL_CANCEL_ALARM;
		    MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
		}

	}

	if(MOCK_MHC_STATUS_OK == mock_mhc_status)
	{
		switch(cfg_type)
		{
			case MOCK_MHC_API_CLIENT_CREATECLEINT_CFG:
			{
				MOCK_MHC_LOG_INFO(("posting to MOCK_MHC_Task, CREATE_CLEINT event:[0x%x]",
									payload_cfg.event_id));
				mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- posting CREATE_CLEINT to MOCK_MHC_Task FAILED"));
				}
			}
			break;

			case MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG:
			{
				MOCK_MHC_LOG_INFO(("posting to MOCK_MHC_Task, DESTROY_CLEINT event:[0x%x]",
									payload_cfg.event_id));
				mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- posting DESTROY_CLEINT to MOCK_MHC_Task FAILED"));
				}
			}
			break;

			case MOCK_MHC_API_SESSION_CREATESESSION_CFG:
			{
				MOCK_MHC_LOG_INFO(("posting to MOCK_MHC_Task, CREATE_SESSION event:[0x%x]",
									payload_cfg.event_id));
				payload_cfg.alarm_handle = alarm_handle;
				mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- posting CREATE_SESSION to MOCK_MHC_Task FAILED"));
				}
			}
			break;

			case MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG:
			{
			    payload_cfg.alarm_handle = alarm_handle;
				MOCK_MHC_LOG_INFO(("posting to MOCK_MHC_Task, SUSPEND_SESSION event:[0x%x]",
									payload_cfg.event_id));
				mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- posting SUSPEND_SESSION to MOCK_MHC_Task FAILED"));
				}
			}
			break;

			case MOCK_MHC_API_SESSION_RESUMESESSION_CFG:
			{
			    payload_cfg.alarm_handle = alarm_handle;
				MOCK_MHC_LOG_INFO(("posting to MOCK_MHC_Task, RESUME_SESSION event:[0x%x]",
									payload_cfg.event_id));
				mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- posting RESUME_SESSION to MOCK_MHC_Task FAILED"));
				}
			}
			break;

			case MOCK_MHC_API_SESSION_DESTROYSESSION_CFG:
			{
				MOCK_MHC_LOG_INFO(("posting to MOCK_MHC_Task, DESTROY_SESSION event:[0x%x]",
									payload_cfg.event_id));
				mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- posting DESTROY_SESSION to MOCK_MHC_Task FAILED"));
				}
			}
			break;

			case MOCK_MHC_API_MODULE_CLOSEMODULE_CFG:
			{
				MOCK_MHC_LOG_INFO(("posting to MOCK_MHC_Task, CLOSE_MODULE event:[0x%x]",
									payload_cfg.event_id));
				mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- posting CLOSE_MODULE to MOCK_MHC_Task FAILED"));
				}
			}
			break;

			case MOCK_MHC_API_MODULE_MONITORMODULE_CFG:
			{
				#if 1
				payload_cfg.alarm_handle = alarm_handle;
				MOCK_MHC_LOG_INFO(("posting to MOCK_MHC_Task, MONITOR_MODULE event:[0x%x]",
									payload_cfg.event_id));
				mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- posting MONITOR_MODULE to MOCK_MHC_Task FAILED"));
				}
				#else
				if(payload_cfg.event_id == MHC_API_EVENT_MODULE_OPENED)
				{
					MOCK_MHC_LOG_INFO(("posting to MHSI, MM - MHC_API_EVENT_MODULE_OPENED, event:[0x%x], handle:[0x%x]",
											payload_cfg.event_id, payload_cfg.module_handle));

					module_pl.version = payload_cfg.version_no;

					g_mock_mhc_client_listener(
								0,
								MHC_API_HANDLE_TYPE_MODULE,
								payload_cfg.module_handle,
								payload_cfg.event_id,
								&module_pl);
				}
				else if(payload_cfg.event_id == MHC_API_EVENT_MODULE_VERSION_CHANGED)
				{
					MOCK_MHC_LOG_INFO(("posting to MHSI, MM - MHC_API_EVENT_MODULE_VERSION_CHANGED, event:[0x%x], ver_no:[%d]",
											payload_cfg.event_id, payload_cfg.version_no));

					module_pl.version = payload_cfg.version_no;

					g_mock_mhc_client_listener(
								0,
								MHC_API_HANDLE_TYPE_MODULE,
								0,
								payload_cfg.event_id,
								&module_pl);
				}
				else /* event posting for module monitor enable and disable status */
				{
					MOCK_MHC_LOG_INFO(("posting to MHSI, MM - ENABLE and DISABLE, event:[0x%x], status:[0x%x]",
											payload_cfg.event_id, payload_cfg.status));

					g_mock_mhc_client_listener(
								0,
								MHC_API_HANDLE_TYPE_MODULE,
								0,
								payload_cfg.event_id,
								(MHC_API_TAG)payload_cfg.status);
				}
				#endif
			}
			break;

			case MOCK_MHC_API_MODULE_DELETEMODULE_CFG:
			{
				#if 1
				MOCK_MHC_LOG_INFO(("posting to MOCK_MHC_Task, DELETE_MODULE event:[0x%x]",
									payload_cfg.event_id));

				mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- posting DELETE_MODULE to MOCK_MHC_Task FAILED"));
				}
				#else
				MOCK_MHC_LOG_INFO(("posting to MHSI, DELETE_MODULE event:[0x%x]",
									payload_cfg.event_id));

				g_mock_mhc_client_listener(
							0,
							MHC_API_HANDLE_TYPE_MODULE,
							payload_cfg.module_handle,
							payload_cfg.event_id,
							(MHC_API_TAG)payload_cfg.status);
				#endif
			}
			break;

			case MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG:
			{
			    payload_cfg.alarm_handle = alarm_handle;
				MOCK_MHC_LOG_INFO(("posting to MOCK_MHC_Task, OMBN_MODULE event:[0x%x]",
									payload_cfg.event_id));
				mock_mhc_status = MOCK_MHC_PostEventToMockMhcTask(
									payload_cfg.event_id,
									&payload_cfg,
									sizeof(MOCK_MHC_PAYLOAD_CFG));
				if(MOCK_MHC_STATUS_OK != mock_mhc_status)
				{
					MOCK_MHC_LOG_ERR(("--ERR-- posting OMBN_MODULE to MOCK_MHC_Task FAILED"));
				}

			}
			break;

			default:
			{
				MOCK_MHC_LOG_INFO(("--ERR-- default case, cfg_type:[%d]", cfg_type));
			}
			break;
		}

		if((cfg_type != MOCK_MHC_API_MODULE_MONITORMODULE_CFG) &&
		    (cfg_type != MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG)&&
		    ((cfg_type != MOCK_MHC_API_SESSION_CREATESESSION_CFG) &&
		      payload_cfg.event_id != MHC_API_EVENT_SESSION_AC_ACQUIRED))
		{
        	mock_mhc_status = MOCK_MHC_GetEvPLInfoByAlarmHandle(alarm_handle,
														user_data_handle,
														&cfg_type,
														&payload_cfg,
														true);
		}
	}

    MOCK_MHC_LOG_FN_EXIT(0U);
}


/*****************************************************************************
 * Function Name : MOCK_MHC_GetEvPLInfoByAlarmHandle
 * Description   :
 *
 *****************************************************************************/
MOCK_MHC_STATUS MOCK_MHC_GetEvPLInfoByAlarmHandle(
									SYSTEMALARM_ALARM_HANDLE	alarm_handle,
									uint32_t					user_data,
									uint16_t *					cfg_type,
									MOCK_MHC_PAYLOAD_CFG *		payload_cfg,
									bool                        remove_handle)
{
	uint16_t		local_indx = MOCK_MHC_MAX_ALARM_HANDLERS;
	MOCK_MHC_STATUS	mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;

	MOCK_MHC_LOG_DECLARE_FN(("MOCK_MHC_GetEvPLInfoByAlarmHandle"));
	MOCK_MHC_LOG_FN_ENTRY();
	MOCK_MHC_LOG_INFO(("alarm_handle:[0x%x], user_data:[%d]", alarm_handle, user_data));


	for(local_indx = 0;
		local_indx < MOCK_MHC_MAX_ALARM_HANDLERS;
		local_indx++)
	{
		if ((g_mock_mhc_ev_list_to_post[local_indx].used == true) &&
			(g_mock_mhc_ev_list_to_post[local_indx].a_handle == alarm_handle))
		{
		    if(true == remove_handle)
		    {
		        MOCK_MHC_LOG_INFO(("REMOVE handle 0x%x", alarm_handle));
		        g_mock_mhc_ev_list_to_post[local_indx].used = false;
		    }
			*cfg_type = g_mock_mhc_ev_list_to_post[local_indx].cfg_type;

			payload_cfg->event_id = g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.event_id;
			payload_cfg->version_no = g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.version_no;
			payload_cfg->module_handle = g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.module_handle;
			payload_cfg->status = g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.status;
            payload_cfg->mediaconn_handle = g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.mediaconn_handle;
			mock_mhc_status = MOCK_MHC_STATUS_OK;

	   /* 	    MOCK_MHC_LOG_ERR(("GET indx %d used = %d, a_handle = %d, cfg = %d, eve_id = %d",
	    	               local_indx,
	                       g_mock_mhc_ev_list_to_post[local_indx].used,
	                       g_mock_mhc_ev_list_to_post[local_indx].a_handle,
	                       g_mock_mhc_ev_list_to_post[local_indx].cfg_type,
	                       g_mock_mhc_ev_list_to_post[local_indx].payload_cfg.event_id));
        */
			break;
		}
	}

	if((local_indx == MOCK_MHC_MAX_ALARM_HANDLERS) || (mock_mhc_status == MOCK_MHC_STATUS_NOT_OK))
	{
		MOCK_MHC_LOG_INFO(("--ERR-- reached to max index, local_indx:[%d], mock_mhc_status:[0x%x]",
								local_indx, mock_mhc_status));
	}

	if(mock_mhc_status == MOCK_MHC_STATUS_OK)
	{
		MOCK_MHC_LOG_INFO(("GET: indx:[%d], alarm_handle:[0x%x], event_id:[0x%x], *cfg_type:[%d], ",
								local_indx,alarm_handle, payload_cfg->event_id, *cfg_type));
	}

	MOCK_MHC_LOG_FN_EXIT(mock_mhc_status);

	return(mock_mhc_status);
}


