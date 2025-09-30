/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

#define DISABLE_SYSINIT_DEPENDENCIES

#include "systemconfig.h"
#include "systemutil_handle.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#ifndef DISABLE_SYSINIT_DEPENDENCIES
#include "sysinit_api.h"
#endif
/* project include files */
#include "atm_debug.h"
#include "atm_common.h"
#include "atm_internal.h"
#include "atmlib_os_wl.h"

#ifndef DISABLE_SYSINIT_DEPENDENCIES
#include "fusionsafec.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ATMLIB_MAX_THREAD_NAME			SYSTEMUTIL_THR_MAX_NAME_SIZE
#define	ATMLIB_MAX_MEMORY_SECTION_NAME	(32U)

#define ATMLIB_THREAD_NAME			("ATMLIB_THREAD")
#define DPE_THREAD_NAME				("DPE_THREAD")
#define CAMPMAN_THREAD_NAME			("CAMPMAN_THREAD")
#define CARMAN_THREAD_NAME			("CARMAN_THREAD")


#define ATMLIB_MEMORY_SECTION_NAME	("ATMLIB_MEMORY_SECTION")
#define DPE_MEMORY_SECTION_NAME		("DPE_MEMORY_SECTION")
#define CAMPMAN_MEMORY_SECTION_NAME ("CAMPMAN_MEMORY_SECTION")
#define CARMAN_MEMORY_SECTION_NAME  ("CARMAN_MEMORY_SECTION")


/** @brief Defines the maximum lenght for the pool name*/
#define ATMLIB_MEMMAN_MAX_POOL_NAME_LENGTH			64U
/** @brief Defines the name for the key of the pool name in the config file*/
#define ATMLIB_MEMMAN_MEMORY_POOL_NAME_KEY			"POOL_NAME"
/** @brief Defines the name for the key of the pool size in the config file*/
#define ATMLIB_MEMMAN_MEMORY_POOL_SIZE_KEY			"POOL_SIZE"
/** @brief Defines the name for the key of the pool chunk size in the config file*/
#define ATMLIB_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY	"POOL_CHUNK_SIZE"
/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define ATMLIB_MEMMAN_MEMORY_POOL_FLAGS_KEY			"POOL_FLAGS"

/** default valus for the memory pool */
#define ATMLIB_DEFAULT_MEMORY_POOL_NAME			"ATMLIB_MemPool"
#define DPE_DEFAULT_MEMORY_POOL_NAME			"DPE_MemPool"
#define CAMPMAN_DEFAULT_MEMORY_POOL_NAME		"CAMPMAN_MemPool"
#define CARMAN_DEFAULT_MEMORY_POOL_NAME			"CARMAN_MemPool"


#define ATMLIB_DEFAULT_MEMORY_POOL_SIZE			(80U*1024U)
#define DPE_DEFAULT_MEMORY_POOL_SIZE			(160U*1024U)
#define CARMAN_DEFAULT_MEMORY_POOL_SIZE			(288U*1024U)
#define ATMLIB_DEFAULT_MEMORY_POOL_CHUNK_SIZE	(16U*1024U)
#define ATMLIB_DEFAULT_MEMORY_POOL_FLAGS		(0U)


typedef struct ATMLIB_OS_WL_THREAD_INFO_
{
	ATMLIB_COMP_ID				comp_id;
	bool						is_created;
	char						thread_name[ATMLIB_MAX_THREAD_NAME];
	char						memory_section_name[ATMLIB_MAX_MEMORY_SECTION_NAME];

	MEMMAN_API_MemoryPoolHandle *memory_pool_handle;
	SYSTEMITC_API_QUEUE			event_queue;
	SYSTEMUTIL_CTX_Context		context_handle;
	SYSTEMUTIL_THR_Thread_t		thread_handle;

	SYSTEMUTIL_CTX_AllocMemFunc	allocMemFunc;
	SYSTEMUTIL_CTX_FreeMemFunc	freeMemFunc;
	SYSTEMUTIL_CTX_PrintMsgFunc	printMsgFunc;
	SYSTEMUTIL_CTX_PrintErrFunc	printErrFunc;
} ATMLIB_OS_WL_THREAD_INFO;

/* Contain the config params for a memory pool */
typedef struct ATMLIB_MEMMAN_MEMORY_POOL_PARAMS_
{
	char    *pool_name;
	uint32_t flags;
	uint32_t initial_size;
	uint32_t chunk_size;
} ATMLIB_MEMMAN_MEMORY_POOL_PARAMS;


/* errno_t isn't defined in the kernel */
typedef int errno_t;

/* EOK may or may not be defined in errno.h */
#ifndef EOK
#define EOK             ( 0 )
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

static bool IsInit = false;
static ATMLIB_OS_WL_THREAD_INFO ThreadsInfo[E_ATMLIB_COMP_ID_LAST];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS CreateMemoryPool(ATMLIB_OS_WL_THREAD_INFO *Thread);
static SYSTEM_STATUS ReadConfigFileMemoryParams(const char						 *section_name,
												ATMLIB_MEMMAN_MEMORY_POOL_PARAMS *actual_values);

static int				ContextPrint(char *msg);
static int				ContextPrintErr(char *msg);

static void*			AtmlibContextAlloc(uint32_t size);
static void*			DpeContextAlloc(uint32_t size);
static void*			CampmanContextAlloc(uint32_t size);
static void*			CarmanContextAlloc( uint32_t size );

static SYSTEM_STATUS	AtmlibContextFree(void *ptr);
static SYSTEM_STATUS	DpeContextFree(void *ptr);
static SYSTEM_STATUS	CampmanContextFree(void *ptr);
static SYSTEM_STATUS	CarmanContextFree(void *ptr);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void ATMLIB_OS_WL_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_OS_WL_Init)
	SYSTEMUTIL_THR_Thread_t		thr_initializer = SYSTEMUTIL_THR_INITIALIZER;
	int i;
    errno_t rc;

	ATM_LOG_LOW_REPORT_1("start, IsInit = %d", IsInit);
	if (IsInit == false)
	{
		IsInit = true;
		for (i=0; i<E_ATMLIB_COMP_ID_LAST; i++)
		{
			ThreadsInfo[i].comp_id = (ATMLIB_COMP_ID)i;
			ThreadsInfo[i].memory_pool_handle = NULL;
            rc = memcpy_s(&ThreadsInfo[i].thread_handle, sizeof(SYSTEMUTIL_THR_Thread_t), &thr_initializer, sizeof(SYSTEMUTIL_THR_Thread_t));
            ATM_XERR_GO(rc == EOK);

			ThreadsInfo[i].is_created = false;

			ThreadsInfo[i].printMsgFunc = ContextPrint;
			ThreadsInfo[i].printErrFunc = ContextPrintErr;
		}
        rc = strcpy_s(ThreadsInfo[E_ATMLIB_COMP_ID_ATMLIB].thread_name, ATMLIB_MAX_THREAD_NAME, ATMLIB_THREAD_NAME);
        ATM_XERR_GO(rc == EOK);

        rc = strcpy_s(ThreadsInfo[E_ATMLIB_COMP_ID_DPE].thread_name, ATMLIB_MAX_THREAD_NAME, DPE_THREAD_NAME);
        ATM_XERR_GO(rc == EOK);

        rc = strcpy_s(ThreadsInfo[E_ATMLIB_COMP_ID_CAMPMAN].thread_name, ATMLIB_MAX_THREAD_NAME, CAMPMAN_THREAD_NAME);
        ATM_XERR_GO(rc == EOK);

        rc = strcpy_s(ThreadsInfo[E_ATMLIB_COMP_ID_CARMAN].thread_name, ATMLIB_MAX_THREAD_NAME, CARMAN_THREAD_NAME);
        ATM_XERR_GO(rc == EOK);

        rc = strcpy_s(ThreadsInfo[E_ATMLIB_COMP_ID_ATMLIB].memory_section_name, ATMLIB_MAX_MEMORY_SECTION_NAME, ATMLIB_MEMORY_SECTION_NAME);
        ATM_XERR_GO(rc == EOK);

        rc = strcpy_s(ThreadsInfo[E_ATMLIB_COMP_ID_DPE].memory_section_name, ATMLIB_MAX_MEMORY_SECTION_NAME, DPE_MEMORY_SECTION_NAME);
        ATM_XERR_GO(rc == EOK);

        rc = strcpy_s(ThreadsInfo[E_ATMLIB_COMP_ID_CAMPMAN].memory_section_name, ATMLIB_MAX_MEMORY_SECTION_NAME, CAMPMAN_MEMORY_SECTION_NAME);
        ATM_XERR_GO(rc == EOK);

        rc = strcpy_s(ThreadsInfo[E_ATMLIB_COMP_ID_CARMAN].memory_section_name, ATMLIB_MAX_MEMORY_SECTION_NAME, CARMAN_MEMORY_SECTION_NAME);
        ATM_XERR_GO(rc == EOK);

		ThreadsInfo[E_ATMLIB_COMP_ID_ATMLIB].allocMemFunc	= AtmlibContextAlloc;
		ThreadsInfo[E_ATMLIB_COMP_ID_DPE].allocMemFunc		= DpeContextAlloc;
		ThreadsInfo[E_ATMLIB_COMP_ID_CAMPMAN].allocMemFunc	= CampmanContextAlloc;
		ThreadsInfo[E_ATMLIB_COMP_ID_CARMAN].allocMemFunc	= CarmanContextAlloc;

		ThreadsInfo[E_ATMLIB_COMP_ID_ATMLIB].freeMemFunc	= AtmlibContextFree;
		ThreadsInfo[E_ATMLIB_COMP_ID_DPE].freeMemFunc		= DpeContextFree;
		ThreadsInfo[E_ATMLIB_COMP_ID_CAMPMAN].freeMemFunc	= CampmanContextFree;
		ThreadsInfo[E_ATMLIB_COMP_ID_CARMAN].freeMemFunc	= CarmanContextFree;
	}

    ATM_EXIT_POINT
    return;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_OS_WL_CreateThread(ATMLIB_COMP_ID comp_id, void *(*start_routine) (void *arg))
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_OS_WL_CreateThread)
	SYSTEM_STATUS	sys_status = SYSTEMITC_NOT_OK;
	SYSTEM_STATUS	status = ATM_STATUS_ERROR;

	ATM_LOG_FN_ENTRY();
	ATM_XERR_CHECK_RAISE((comp_id < E_ATMLIB_COMP_ID_LAST), status, ATM_STATUS_INVALID_PARAMS);

	/* Thread can be created only ones */
	ATM_XERR_AB_P(ThreadsInfo[comp_id].is_created, false);
	ThreadsInfo[comp_id].is_created = true;

	/* Create event queue*/
	sys_status = SYSTEMITC_API_CreateEventQueue(&ThreadsInfo[comp_id].event_queue);
	ATM_XERR_GO_P(sys_status, SYSTEMITC_OK);

	/* Create memory pool */
	sys_status = CreateMemoryPool(&ThreadsInfo[comp_id]);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(sys_status));

	/* Create context */
	sys_status = SYSTEMUTIL_CTX_ContextCreate(&(ThreadsInfo[comp_id].context_handle),
											  ThreadsInfo[comp_id].allocMemFunc,
											  ThreadsInfo[comp_id].freeMemFunc,
											  ThreadsInfo[comp_id].printMsgFunc,
											  ThreadsInfo[comp_id].printErrFunc);
	ATM_XERR_GO_P(sys_status, SYSTEMUTIL_STATUS_OK);

	sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&ThreadsInfo[comp_id].thread_handle,
															  ATMLIB_CONFIG_FILE_NAME,
															  ThreadsInfo[comp_id].thread_name);
	ATM_XERR_GO_P(sys_status, SYSTEMUTIL_STATUS_OK);

	sys_status = SYSTEMUTIL_THR_SetDetachState(&ThreadsInfo[comp_id].thread_handle, SYSTEMUTIL_THR_STATE_JOINABLE);
    ATM_XERR_GO_P(sys_status, SYSTEMUTIL_STATUS_OK);

    sys_status = SYSTEMUTIL_THR_Create(&ThreadsInfo[comp_id].thread_handle,
										ThreadsInfo[comp_id].thread_name,
										start_routine,
										NULL,
										ThreadsInfo[comp_id].context_handle);
    ATM_XERR_GO_P(sys_status, SYSTEMUTIL_STATUS_OK);
	status = ATM_STATUS_OK;

	ATM_EXIT_POINT
	/* TBD - error handling */
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_OS_WL_TerminateThread(ATMLIB_COMP_ID comp_id)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_OS_WL_TerminateThread)
	SYSTEM_STATUS status = ATM_STATUS_ERROR;
	SYSTEM_STATUS sys_status;
	void		  *thread_return;
	uint32_t	  poolTotalSize = 0u;
	uint32_t      poolFreeSize = 0u;
	uint32_t      poolPeakSize = 0u;

	ATM_LOG_FN_ENTRY();
	ATM_XERR_CHECK_RAISE((comp_id < E_ATMLIB_COMP_ID_LAST), status, ATM_STATUS_INVALID_PARAMS);

	/* thread ends */
	sys_status = SYSTEMUTIL_THR_Join(&(ThreadsInfo[comp_id].thread_handle), &thread_return);
	ATM_XERR_GO_P(sys_status, SYSTEMUTIL_STATUS_OK);

	/* delete event Queue */
	sys_status = SYSTEMITC_API_DeleteEventQueue(&ThreadsInfo[comp_id].event_queue);
	ATM_XERR_GO_P(sys_status, SYSTEMITC_OK);

	/* delete Context */
	sys_status = SYSTEMUTIL_CTX_ContextDestroy(ThreadsInfo[comp_id].context_handle);

    /* ThreadsInfo[comp_id].context_handle = NULL; ???? */
	ATM_XERR_GO_P(sys_status, SYSTEMUTIL_STATUS_OK);

	/* delete Memory Pool */

	poolTotalSize = MEMMAN_API_GetMemorySizeP(ThreadsInfo[comp_id].memory_pool_handle, MEMMAN_API_MemInfoPoolTotalSize);
	poolFreeSize  = MEMMAN_API_GetMemorySizeP(ThreadsInfo[comp_id].memory_pool_handle, MEMMAN_API_MemInfoPoolFreeSize);
	poolPeakSize  = MEMMAN_API_GetMemorySizeP(ThreadsInfo[comp_id].memory_pool_handle, MEMMAN_API_MemInfoMaxAllocatedSize);

	ATM_LOG_HIGH_REPORT_2("Going to destroy mempool,handle:[%p], comp_id[%d]", (ThreadsInfo[comp_id].memory_pool_handle), comp_id);
	ATM_LOG_LOW_REPORT_3("total pool size=%u, free size=%u, max allocated size (memory usage peak)=%u",
								poolTotalSize, poolFreeSize, poolPeakSize);

	sys_status = MEMMAN_API_MemoryPoolDestroyP(ThreadsInfo[comp_id].memory_pool_handle);

	ThreadsInfo[comp_id].memory_pool_handle = NULL;

	ATM_XERR_GO_P(sys_status, MEMMAN_API_STATUS_OK);

	status = ATM_STATUS_OK;

	ATM_EXIT_POINT

	ATM_LOG_HIGH_REPORT_1("Status: %d", status);

	ThreadsInfo[comp_id].is_created = false;

	/* TBD - error handling */
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_OS_WL_SendMsg(ATMLIB_COMP_ID comp_id, const ATMLIB_MSG *msg)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_OS_WL_SendMsg)
	SYSTEM_STATUS sys_status;

	ATM_XERR_CHECK_RAISE((comp_id < E_ATMLIB_COMP_ID_LAST), sys_status, ATM_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(ThreadsInfo[comp_id].is_created, true, sys_status, ATM_STATUS_ERROR);

	sys_status = SYSTEMITC_API_PostEvent(&ThreadsInfo[comp_id].event_queue,
										 (uint32_t)msg->msg_class,
										 msg,
										 (uint32_t)sizeof(ATMLIB_MSG));
	ATM_XERR_GO_P(sys_status, SYSTEMITC_OK);

	ATM_EXIT_POINT
	return ((sys_status == SYSTEMITC_OK) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_OS_WL_GetMsg(ATMLIB_COMP_ID comp_id, ATMLIB_MSG *msg)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_OS_WL_GetMsg)
	SYSTEM_STATUS	sys_status;
	size_t		payload_size;
	uintptr_t		dummy;

	ATM_XERR_CHECK_RAISE((comp_id < E_ATMLIB_COMP_ID_LAST), sys_status, ATM_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(ThreadsInfo[comp_id].is_created, true, sys_status, ATM_STATUS_ERROR);

	sys_status = SYSTEMITC_API_PendEvent(&ThreadsInfo[comp_id].event_queue, SYSTEMITC_API_PEND_FOREVER);
	ATM_XERR_GO_P(sys_status, SYSTEMITC_OK);

	payload_size = sizeof(ATMLIB_MSG);
	sys_status = SYSTEMITC_API_ReadEvent(&ThreadsInfo[comp_id].event_queue, &dummy, msg, &payload_size);
	ATM_XERR_GO_P(sys_status, SYSTEMITC_OK);

	ATM_EXIT_POINT
	return ((sys_status == SYSTEMITC_OK) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_OS_WL_GetContext(ATMLIB_COMP_ID comp_id, SYSTEMUTIL_CTX_Context *context_handle)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_OS_WL_GetContext)
	SYSTEM_STATUS status = ATM_STATUS_OK;

	ATM_LOG_FN_ENTRY();
	ATM_XERR_CHECK_RAISE((comp_id < E_ATMLIB_COMP_ID_LAST), status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(ThreadsInfo[comp_id].is_created, true, status, ATM_STATUS_ERROR);

	*context_handle = ThreadsInfo[comp_id].context_handle;

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_OS_WL_GetMemPool(ATMLIB_COMP_ID comp_id, MEMMAN_API_MemoryPoolHandle **pMemPool)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_OS_WL_GetMemPool)
	SYSTEM_STATUS status = ATM_STATUS_OK;

	ATM_LOG_FN_ENTRY();
	ATM_XERR_CHECK_RAISE((comp_id < E_ATMLIB_COMP_ID_LAST), status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(ThreadsInfo[comp_id].is_created, true, status, ATM_STATUS_ERROR);

	*pMemPool = ThreadsInfo[comp_id].memory_pool_handle;

	ATM_EXIT_POINT
	return status;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CreateMemoryPool(ATMLIB_OS_WL_THREAD_INFO *Thread)
{
	ATM_DEBUG_DEFINE_FUNC(CreateMemoryPool)
	ATMLIB_MEMMAN_MEMORY_POOL_PARAMS pool_params;
	char							 pool_name_buffer[ATMLIB_MEMMAN_MAX_POOL_NAME_LENGTH + 1U];
	SYSTEM_STATUS					 status;

	ATM_LOG_FN_ENTRY();

	pool_params.pool_name = pool_name_buffer;
	status = ReadConfigFileMemoryParams(Thread->memory_section_name, &pool_params);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = MEMMAN_API_MemoryPoolCreateP(&Thread->memory_pool_handle,
											pool_params.pool_name,
											pool_params.flags, /* flags, reserved for future use */
											NULL, /* use the default memory space */
											pool_params.initial_size,
											pool_params.chunk_size,
											MEMMAN_API_MEMORY_POOL_NO_LIMIT);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	ATM_LOG_HIGH_REPORT_4("Memory pool created,handle:[%p], name:[%s], size:[%d], stat:[0x%x]", (Thread->memory_pool_handle), pool_params.pool_name, pool_params.initial_size, status);
	ATM_EXIT_POINT
	return (status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ReadConfigFileMemoryParams(const char						 *section_name,
												ATMLIB_MEMMAN_MEMORY_POOL_PARAMS *actual_values)
{
	ATM_DEBUG_DEFINE_FUNC(ReadConfigFileMemoryParams)
	SYSTEM_STATUS		status;
	SYSTEMCONFIG_HANDLE	file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t			pool_name_len = ATMLIB_MEMMAN_MAX_POOL_NAME_LENGTH;
    errno_t rc;

    ATM_LOG_FN_ENTRY();
	/* Open config file */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	if (!SYSTEM_STATUS_IS_OK(status))
	{	/* set the Default values */
		ATM_LOG_WARNING_2("Unable to open atm config file: %s, 0x%x. Using Default", ATMLIB_CONFIG_FILE_NAME, status);
        rc = strcpy_s(actual_values->pool_name, ATMLIB_MEMMAN_MAX_POOL_NAME_LENGTH + 1U, ATMLIB_DEFAULT_MEMORY_POOL_NAME);
        ATM_XERR_GO(rc == EOK);

		actual_values->flags = ATMLIB_DEFAULT_MEMORY_POOL_FLAGS;
		actual_values->initial_size = ATMLIB_DEFAULT_MEMORY_POOL_SIZE;
		actual_values->chunk_size = ATMLIB_DEFAULT_MEMORY_POOL_CHUNK_SIZE;
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "Unable to open atm config file", status);
	}

	/* Get pool name */
	status = SYSTEMCONFIG_GetStringValue(file_handle, section_name, ATMLIB_MEMMAN_MEMORY_POOL_NAME_KEY, &pool_name_len, actual_values->pool_name);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
        int result;

		ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
							section_name, ATMLIB_MEMMAN_MEMORY_POOL_NAME_KEY, status);

        rc = strcmp_s(section_name, ATMLIB_MAX_MEMORY_SECTION_NAME, ATMLIB_MEMORY_SECTION_NAME, &result);
        ATM_XERR_GO(rc == EOK);

        if(result == 0)
        {
            rc = strcpy_s(actual_values->pool_name, ATMLIB_MEMMAN_MAX_POOL_NAME_LENGTH + 1U, ATMLIB_DEFAULT_MEMORY_POOL_NAME);
            ATM_XERR_GO(rc == EOK);
        }

        rc = strcmp_s(section_name, ATMLIB_MAX_MEMORY_SECTION_NAME, DPE_MEMORY_SECTION_NAME, &result);
        ATM_XERR_GO(rc == EOK);

        if(result == 0)
        {
            rc = strcpy_s(actual_values->pool_name, ATMLIB_MEMMAN_MAX_POOL_NAME_LENGTH + 1U, DPE_DEFAULT_MEMORY_POOL_NAME);
            ATM_XERR_GO(rc == EOK);
        }

        rc = strcmp_s(section_name, ATMLIB_MAX_MEMORY_SECTION_NAME, CAMPMAN_MEMORY_SECTION_NAME, &result);
        ATM_XERR_GO(rc == EOK);

        if(result == 0)
        {
            rc = strcpy_s(actual_values->pool_name, ATMLIB_MEMMAN_MAX_POOL_NAME_LENGTH + 1U, CAMPMAN_DEFAULT_MEMORY_POOL_NAME);
            ATM_XERR_GO(rc == EOK);
        }
	}

	/* Get pool creation flags*/
	status = SYSTEMCONFIG_GetIntegerValue(file_handle, section_name, ATMLIB_MEMMAN_MEMORY_POOL_FLAGS_KEY, &actual_values->flags);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
							section_name, ATMLIB_MEMMAN_MEMORY_POOL_FLAGS_KEY, status);
		actual_values->flags = ATMLIB_DEFAULT_MEMORY_POOL_FLAGS;
	}

	/* Get pool size*/
	status = SYSTEMCONFIG_GetIntegerValue(file_handle, section_name, ATMLIB_MEMMAN_MEMORY_POOL_SIZE_KEY, &actual_values->initial_size);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
        int result;
		ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
							section_name, ATMLIB_MEMMAN_MEMORY_POOL_SIZE_KEY, status);


        rc = strcmp_s(section_name, ATMLIB_MAX_MEMORY_SECTION_NAME, DPE_MEMORY_SECTION_NAME, &result);
        ATM_XERR_GO(rc == EOK);

        if (result == 0)
        {
            actual_values->initial_size = DPE_DEFAULT_MEMORY_POOL_SIZE;
        }
        else
        {
            rc = strcmp_s(section_name, ATMLIB_MAX_MEMORY_SECTION_NAME, CARMAN_MEMORY_SECTION_NAME, &result);
            ATM_XERR_GO(rc == EOK);

            if(result == 0)
            {
                actual_values->initial_size = CARMAN_DEFAULT_MEMORY_POOL_SIZE;
            }
            else
            {
                actual_values->initial_size = ATMLIB_DEFAULT_MEMORY_POOL_SIZE;
            }
        }
	}

	/* Get pool chunk size*/
	status = SYSTEMCONFIG_GetIntegerValue(file_handle, section_name, ATMLIB_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY, &actual_values->chunk_size);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
							section_name, ATMLIB_MEMMAN_MEMORY_POOL_CHUNK_SIZE_KEY, status);
		actual_values->chunk_size = ATMLIB_DEFAULT_MEMORY_POOL_CHUNK_SIZE;
	}

	/* Close config file */
	status = SYSTEMCONFIG_CloseFile(file_handle);
	ATM_XDEBUG_CHECK_P(status, SYSTEMCONFIG_STATUS_OK);

	ATM_EXIT_POINT
	return (status);
}

/*---------------------------------------------------------------------------*/
static int ContextPrint(char *msg)
{
	ATM_DEBUG_DEFINE_FUNC(ContextPrint)
	ATM_LOG_LOW_REPORT_1("%s", msg);
	return(0);
}

/*---------------------------------------------------------------------------*/
static int ContextPrintErr(char *msg)
{
	ATM_DEBUG_DEFINE_FUNC(ContextPrintErr)
	ATM_LOG_ERROR_1("%s", msg);
	return(0);
}

/*---------------------------------------------------------------------------*/
static void* AtmlibContextAlloc(uint32_t size)
{
	return(MEMMAN_API_AllocStaticP(ThreadsInfo[E_ATMLIB_COMP_ID_ATMLIB].memory_pool_handle, size));
}

/*---------------------------------------------------------------------------*/
static void* DpeContextAlloc(uint32_t size)
{
	return(MEMMAN_API_AllocStaticP(ThreadsInfo[E_ATMLIB_COMP_ID_DPE].memory_pool_handle, size));
}

/*---------------------------------------------------------------------------*/
static void* CampmanContextAlloc(uint32_t size)
{
	return(MEMMAN_API_AllocStaticP(ThreadsInfo[E_ATMLIB_COMP_ID_CAMPMAN].memory_pool_handle, size));
}
/*---------------------------------------------------------------------------*/
static void *CarmanContextAlloc( uint32_t size )
{
  return MEMMAN_API_AllocStaticP(ThreadsInfo[E_ATMLIB_COMP_ID_CARMAN].memory_pool_handle, size);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AtmlibContextFree(void *ptr)
{
	return(MEMMAN_API_FreeStaticP(ThreadsInfo[E_ATMLIB_COMP_ID_ATMLIB].memory_pool_handle, ptr));
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS DpeContextFree(void *ptr)
{
	return(MEMMAN_API_FreeStaticP(ThreadsInfo[E_ATMLIB_COMP_ID_DPE].memory_pool_handle, ptr));
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CampmanContextFree(void *ptr)
{
	return(MEMMAN_API_FreeStaticP(ThreadsInfo[E_ATMLIB_COMP_ID_CAMPMAN].memory_pool_handle, ptr));
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CarmanContextFree(void *ptr)
{
	return(MEMMAN_API_FreeStaticP(ThreadsInfo[E_ATMLIB_COMP_ID_CARMAN].memory_pool_handle, ptr));
}
