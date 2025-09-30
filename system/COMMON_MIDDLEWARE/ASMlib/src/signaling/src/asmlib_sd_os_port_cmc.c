/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup sd_os_port_cmc sd_os_port_cmc
 * @{
 */
/**
 * 
 * @file   sd_os_port_cmc.c
 * @author Keren Tal
 * @date   Thu Mar 19 16:54:26 2009
 * 
 * @brief  porting layer for OS API to XOSGLUE API
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <errno.h>
#include <limits.h> /* INT_MAX */

/* project include files */
#include "asmlib_sd_os_port.h"
#include "asm_debug.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "asmlib_sd_common.h"
#include "asmlib_sd_client_nfy.h"
#include "asmlib_sd_reactor.h"
#include "asmlib_sd_initerm.h"
#include "asmlib_sd_record.h"
#include "asmlib_sd_playback.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define DSD_SECTION_MEMPOOL			"DSD_MEMPOOL"

/* default memory pool flags */
#define DSD_MEMORY_POOL_DEFAULT_FLAGS	0U
/* initial memory pool size */
#define DSD_MEMORY_POOL_SIZE			1048576U
/* grow memory pool size */
#define DSD_MEMORY_POOL_GROW_SIZE		16384U
/** @brief Defines the name for the key of the pool name in the config file*/
#define DSD_MEMORY_POOL_NAME_KEY		"DSD_POOL_NAME"
/** @brief Defines the name for the key of the pool size in the config file*/
#define DSD_MEMORY_POOL_SIZE_KEY		"DSD_POOL_SIZE"
/** @brief Defines the name for the key of the pool chunk size in the config file*/
#define DSD_MEMORY_POOL_CHUNK_SIZE_KEY	"DSD_POOL_CHUNK_SIZE"
/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define DSD_MEMORY_POOL_FLAGS_KEY		"DSD_POOL_FLAGS"

#define DSD_MEMORY_POOL_DEFAULT_NAME	"DSD_MEMORY_POOL"

#define DSD_TASK_PEND_FOREVER      (SYSTEMITC_API_PEND_FOREVER)

/* DSD_STACK_SIZE of all the threads */
/*#define DSD_MEM_POOL_MAX_SIZE	(16*1024+6*1024+6*1024+6*1024) */	


typedef struct _DUMMY_CONTROL_MESSAGE
{
    uint32_t tag;
    union
    {
        int32_t       dummy;
    } data;
} DUMMY_CONTROL_MESSAGE;

static void*			DSD_MEM_POOL_CtxAllocMem( uint32_t size);
static SYSTEM_STATUS	DSD_MEM_POOL_CtxFreeMem( void *ptr);
static int				DSD_CtxPrintLog( char *msg);
static int				DSD_CtxPrintLogErr( char *msg);

static SYSTEM_STATUS DSD_MEM_POOL_MemoryCreate(SYSTEMCONFIG_HANDLE	cfg_handle);
static SYSTEM_STATUS DSD_DestroyMemoryPool(void);


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static MEMMAN_API_MemoryPoolHandle *DsdMemoryPoolHandle;

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Implementation
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS SD_OS_PORT_Init(SYSTEMCONFIG_HANDLE	cfg_handle)
{
	SYSTEM_STATUS sys_stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_OS_PORT_Init");

	sys_stat = MEMMAN_API_Init();
	ASM_ERR_OK_GO(sys_stat);

	sys_stat =  SYSTEMITC_API_Init();
	ASM_ERR_OK_GO(sys_stat);

	sys_stat = SYSTEMUTIL_THR_Init();
	ASM_ERR_OK_GO(sys_stat);

	/* allocate memory pool */
	sys_stat = DSD_MEM_POOL_MemoryCreate(cfg_handle);
	ASM_LOG_LOW_REPORT_1("DSD_MEM_POOL_MemoryCreate returned status=%d",sys_stat);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(sys_stat));

	ASM_EXIT_POINT

	ASM_LOG_LOW_REPORT_1("CMC init completed. sys_status=%d", 
		sys_stat);

	return sys_stat;

}

MEMMAN_API_MemoryPoolHandle *GetDsdMemoryPoolHandle(void)
{
	return DsdMemoryPoolHandle;
}

static SYSTEM_STATUS DSD_MEM_POOL_MemoryCreate(SYSTEMCONFIG_HANDLE	cfg_handle)
{
	SYSTEM_STATUS			stat = ASM_COMMON_STATUS_OK;
	uint32_t				initialSize = DSD_MEMORY_POOL_SIZE;
	uint32_t				chunkSize = DSD_MEMORY_POOL_GROW_SIZE;
	uint32_t				string_length = MEMMAN_API_MAX_POOL_NAME_LEN;
	uint32_t				flags = DSD_MEMORY_POOL_DEFAULT_FLAGS;
	char					mempool_name_buffer[MEMMAN_API_MAX_POOL_NAME_LEN];

	DIAG_DECLARE_FUNCTION("DSD_MEM_POOL_MemoryCreate");

	ASM_LOG_LOW_REPORT_0("DSD_MEM_POOL_MemoryCreate start.");

	ASM_ERR_CHECK_RAISE((cfg_handle!=SYSTEMCONFIG_HANDLE_INVALID),stat,ASM_COMMON_STATUS_FAILURE);

	memset(mempool_name_buffer, 0, (size_t)MEMMAN_API_MAX_POOL_NAME_LEN); 
	(void)strncpy((char*)mempool_name_buffer, DSD_MEMORY_POOL_DEFAULT_NAME, MEMMAN_API_MAX_POOL_NAME_LEN-1U);

	stat = SYSTEMCONFIG_GetStringValue(cfg_handle, DSD_SECTION_MEMPOOL, 
		DSD_MEMORY_POOL_NAME_KEY, &string_length, mempool_name_buffer);
	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			DSD_SECTION_MEMPOOL, DSD_MEMORY_POOL_NAME_KEY, stat);
		/* In non debug version we still want to load default values */
		strcpy(mempool_name_buffer, DSD_MEMORY_POOL_DEFAULT_NAME);
	}
	ASM_LOG_LOW_REPORT_2("SYSTEMCONFIG_GetStringValue status=%d mempool=%s",stat,mempool_name_buffer);
	/* Get pool creation flags*/
	stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, DSD_SECTION_MEMPOOL, 
		DSD_MEMORY_POOL_FLAGS_KEY, &flags);
	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			DSD_SECTION_MEMPOOL, DSD_MEMORY_POOL_FLAGS_KEY, stat);

		/* In non debug version we still want to load default values */
		flags = DSD_MEMORY_POOL_DEFAULT_FLAGS;
	}
	ASM_LOG_LOW_REPORT_2("SYSTEMCONFIG_GetIntegerValue status=%d flags=%d",stat,flags);

	/* Get pool size*/
	stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, DSD_SECTION_MEMPOOL, 
		DSD_MEMORY_POOL_SIZE_KEY, &initialSize);

	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			DSD_SECTION_MEMPOOL, DSD_MEMORY_POOL_SIZE_KEY, stat);
		/* In non debug version we still want to load default values */
		initialSize = DSD_MEMORY_POOL_SIZE;
	}
	ASM_LOG_LOW_REPORT_2("SYSTEMCONFIG_GetIntegerValue status=%d initialSize=%d",stat,initialSize);

	/* Get pool chunk size*/
	stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, DSD_SECTION_MEMPOOL, 
		DSD_MEMORY_POOL_CHUNK_SIZE_KEY, &chunkSize);

	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			DSD_SECTION_MEMPOOL, DSD_MEMORY_POOL_CHUNK_SIZE_KEY, stat);

		/* In non debug version we still want to load default values */
		chunkSize = DSD_MEMORY_POOL_GROW_SIZE;
	}
	ASM_LOG_LOW_REPORT_2("SYSTEMCONFIG_GetIntegerValue status=%d chunkSize=%d",stat,chunkSize);

    stat = MEMMAN_API_MemoryPoolCreateP(&DsdMemoryPoolHandle,
                                        mempool_name_buffer,
                                        flags, NULL,
                                        initialSize,
                                        chunkSize,
                                        MEMMAN_API_MEMORY_POOL_NO_LIMIT);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
    ASM_LOG_HIGH_REPORT_4("Memory pool created,handle:[%p], name:[%s], size:[%d], stat:[0x%x]",
                                    DsdMemoryPoolHandle,
                                    mempool_name_buffer,
                                    initialSize,
                                    stat);

ASM_EXIT_POINT

    return stat;
}
/*===========================================================================*/
SYSTEM_STATUS SD_OS_PORT_Term(void)
{
	SYSTEM_STATUS	status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_OS_PORT_Term");
 
	ASM_LOG_HIGH_REPORT_0("call SD_RECORD_Term.");
    status=SD_RECORD_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	ASM_LOG_HIGH_REPORT_0("call SD_PLAYBACK_Term.");
    status=SD_PLAYBACK_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	ASM_LOG_HIGH_REPORT_0("call SD_CLIENT_NFY_Term.");
    status=SD_CLIENT_NFY_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	ASM_LOG_HIGH_REPORT_0("call SD_REACTOR_Term.");
    status=SD_REACTOR_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
 
	ASM_LOG_HIGH_REPORT_0("call SD_INITERM_Term.");
    SD_INITERM_Term(); /* this call will return after all the threads are down */

	/* destroy memory pool */
	status = DSD_DestroyMemoryPool();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	status = SYSTEMUTIL_THR_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	status = SYSTEMITC_API_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status = MEMMAN_API_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    
	ASM_EXIT_POINT

	return status;
}

static SYSTEM_STATUS DSD_DestroyMemoryPool(void)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	uint32_t poolTotalSize = 0u;
	uint32_t poolFreeSize = 0u;
	char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];

	DIAG_DECLARE_FUNCTION("DSD_DestroyMemoryPool");
  
	ASM_LOG_FN_ENTRY();

	/* get pool name */
	if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolGetNameP(DsdMemoryPoolHandle, poolName))){
		poolName[0]='\0';
	}

	poolTotalSize = MEMMAN_API_GetMemorySizeP(DsdMemoryPoolHandle, MEMMAN_API_MemInfoPoolTotalSize);
	poolFreeSize = MEMMAN_API_GetMemorySizeP(DsdMemoryPoolHandle, MEMMAN_API_MemInfoPoolFreeSize);
	
	/* print pool parameters */
	ASM_LOG_LOW_REPORT_4("Before destroying pool[%s], total pool size=%u, free size=%u, max allocated size (memory usage peak)=%u",
		poolName, poolTotalSize, poolFreeSize,
		MEMMAN_API_GetMemorySizeP(DsdMemoryPoolHandle, MEMMAN_API_MemInfoMaxAllocatedSize));
	
	/* check if there are any memory leaks */
	if (poolTotalSize!=poolFreeSize){
        ASM_LOG_ERROR_0("there is a possible memory leak in this pool (there is still allocated memory)");
	}

	/* destroy the pool */
	stat = MEMMAN_API_MemoryPoolDestroyP(DsdMemoryPoolHandle);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	ASM_LOG_FN_EXIT(stat);

	ASM_EXIT_POINT

	return stat;
	
}

SYSTEM_STATUS SD_OS_PORT_DestroyThread(const SD_QUEUE_HANDLE *p_msg_q_handle,
											   const SYSTEMUTIL_THR_Thread_t *ThreadT,
											   const SYSTEMUTIL_CTX_Context  *ContextHandle)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_OS_PORT_DestroyThread");
	
	/* destroy event queue */
	status = SYSTEMITC_API_DeleteEventQueue(p_msg_q_handle);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	ASM_EXIT_POINT
	
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_OS_PORT_CreateThread (
    const char                         *p_thread_name,
    SD_OS_PORT_THREAD_START_FUNC  thread_start_func,
    SD_OS_PORT_THREAD_TYPE        thread_type,
	uint32_t							  msgSize,
    SD_QUEUE_HANDLE               *p_msg_q_handle,
	SYSTEMUTIL_CTX_Context		*ContextHandle,
	SYSTEMUTIL_THR_Thread_t		*ThreadT)
{	
	SYSTEM_STATUS	stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_OS_PORT_CreateThread");
	
	if (p_msg_q_handle == NULL)
	{
		ASM_LOG_ERROR_1("Null queue pointer for thread %s",
			p_thread_name);
		ASM_ERR_RAISE(stat, ASM_COMMON_STATUS_FAILURE);
	}
	stat = SYSTEMITC_API_CreateEventQueue(p_msg_q_handle);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

	stat = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(ThreadT, ASMLIB_CONFIG_FILE, p_thread_name);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

	stat = SYSTEMUTIL_THR_SetDetachState(ThreadT, SYSTEMUTIL_THR_STATE_JOINABLE);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	stat = SYSTEMUTIL_CTX_ContextCreate(ContextHandle,
		(SYSTEMUTIL_CTX_AllocMemFunc) DSD_MEM_POOL_CtxAllocMem,
		(SYSTEMUTIL_CTX_FreeMemFunc)  DSD_MEM_POOL_CtxFreeMem,
		(SYSTEMUTIL_CTX_PrintMsgFunc) DSD_CtxPrintLog,
		(SYSTEMUTIL_CTX_PrintErrFunc) DSD_CtxPrintLogErr);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	ASM_LOG_LOW_REPORT_2("Created context:%s context handle:%p",
		    p_thread_name,
		    *ContextHandle);

	ASM_LOG_LOW_REPORT_4("Creating thread:thread_start_func=%p prior=%d stackbase=%p size=%d",
		thread_start_func,
		ThreadT->prio,
		ThreadT->stackbase,
		ThreadT->stacksize);
	stat = SYSTEMUTIL_THR_Create(ThreadT, p_thread_name, thread_start_func, NULL, *ContextHandle);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

	ASM_LOG_LOW_REPORT_2("Created thread:%s msgQ handle:%p",
		    p_thread_name,
		    p_msg_q_handle);

	ASM_EXIT_POINT
	return stat;

}

/*===========================================================================*/
uint32_t SD_OS_PORT_GetThreadID(void)
{
    return SYSTEMUTIL_THR_GetTid();
}

/*===========================================================================*/
SYSTEM_STATUS SD_OS_PORT_SendMessage (
        const SD_QUEUE_HANDLE  *thread_handle,
		const void     *p_msg,
		uint32_t  msg_size)
{
	SYSTEM_STATUS sys_status=ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_OS_PORT_SendMessage");

	ASM_LOG_LOW_REPORT_0("Start.");

    /* make sure that msg_size can be safely casted to a signed int */
    /*ASM_ERR_AB(msg_size <= INT_MAX);*/

	sys_status = SYSTEMITC_API_PostEvent(thread_handle,
										 ((DUMMY_CONTROL_MESSAGE*)p_msg)->tag,
										 p_msg,
										 msg_size);

	/* if we failed - raise assert and raise fatal error */
	if (!SYSTEM_STATUS_IS_OK(sys_status))
	{
		ASM_LOG_ERROR_0("Send message failed");
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(sys_status));
	}

	ASM_EXIT_POINT
	return sys_status;

}


/*===========================================================================*/
SYSTEM_STATUS SD_OS_PORT_GetMessage(
    SD_QUEUE_HANDLE  *thread_handle,
    void     *p_msg,
    uint32_t  msg_size)
{
	SYSTEM_STATUS	sys_status=ASM_COMMON_STATUS_OK;
	uint32_t		dummy;

	DIAG_DECLARE_FUNCTION("SD_OS_PORT_GetMessage");

	ASM_LOG_LOW_REPORT_1("Start.thread_handle=%p",thread_handle);

	/* make sure it's safe to cast to an int */
    /*ASM_ERR_AB(msg_size <= INT_MAX);*/
 
	sys_status = SYSTEMITC_API_PendEvent(thread_handle, SYSTEMITC_API_PEND_FOREVER);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(sys_status));

	sys_status = SYSTEMITC_API_ReadEvent(thread_handle, &dummy, p_msg, &msg_size);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(sys_status));

	ASM_EXIT_POINT
	return sys_status;
	
}


/*===========================================================================*/
SYSTEM_STATUS SD_OS_PORT_CreateSemaphore (
	sem_t *pmutex,
	uint32_t  init_val) 
{
	int stat=0;

	DIAG_DECLARE_FUNCTION("SD_OS_PORT_CreateSemaphore");
	
	stat = sem_init(pmutex, 0, (unsigned int)init_val);
	ASM_ERR_GO_P(stat, 0);

	ASM_EXIT_POINT

	return (stat==0) ? ASM_COMMON_STATUS_OK : ASM_COMMON_STATUS_FAILURE;
    
}

/*===========================================================================*/
SYSTEM_STATUS SD_OS_PORT_DestroySemaphore (sem_t *pmutex)
{
	int stat=0;

	DIAG_DECLARE_FUNCTION("SD_OS_PORT_DestroySemaphore");

	ASM_LOG_LOW_REPORT_0("Start");

	stat = sem_destroy(pmutex);
	ASM_ERR_GO_P(stat, 0);

    ASM_EXIT_POINT
	
	return ((stat == 0) ? ASM_COMMON_STATUS_OK : ASM_COMMON_STATUS_FAILURE);

    
}

/*===========================================================================*/
SYSTEM_STATUS SD_OS_PORT_AcquireSemaphore(
	sem_t *pmutex
	)
{
	int stat=0;

	DIAG_DECLARE_FUNCTION("SD_OS_PORT_AcquireSemaphore");

	ASM_LOG_LOW_REPORT_0("Start");

	stat = sem_wait (pmutex);
	ASM_ERR_GO_P(stat, 0);


    ASM_EXIT_POINT
	
	return ((stat == 0) ? ASM_COMMON_STATUS_OK : ASM_COMMON_STATUS_FAILURE);

}

/*===========================================================================*/
SYSTEM_STATUS SD_OS_PORT_ReleaseSemaphore(sem_t *pmutex)
{
	int stat;

	DIAG_DECLARE_FUNCTION("SD_OS_PORT_ReleaseSemaphore");

	ASM_LOG_LOW_REPORT_0("Start");
	
	stat=sem_post(pmutex);
	ASM_ERR_GO_P(stat, 0);


    ASM_EXIT_POINT
	return ((stat == 0) ? ASM_COMMON_STATUS_OK : ASM_COMMON_STATUS_FAILURE);
    
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*---------------------------------------------------------------------------*/
static void* DSD_MEM_POOL_CtxAllocMem( uint32_t size)
{
	return MEMMAN_API_AllocStaticP(DsdMemoryPoolHandle, size);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS DSD_MEM_POOL_CtxFreeMem(void *ptr)
{
	return(MEMMAN_API_FreeStaticP(DsdMemoryPoolHandle, (MEMMAN_API_Handle*)ptr));
}

/*---------------------------------------------------------------------------*/
static int DSD_CtxPrintLog(char *msg)
{
	DIAG_DECLARE_FUNCTION("DSD_CtxPrintLog");

	ASM_LOG_LOW_REPORT_1("%s", msg);
	return(0);
}

/*---------------------------------------------------------------------------*/
static int DSD_CtxPrintLogErr(char *msg)
{
	DIAG_DECLARE_FUNCTION("DSD_CtxPrintLogErr");
	ASM_LOG_ERROR_1("%s", msg);
	return(0);
}


/** @} end addtogroup sd_os_port_xnds
 */

