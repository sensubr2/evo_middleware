/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include "nds/xstd.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemconfig.h"

/* project include files */
#include "asmlib.h"
#include "asm_debug.h" 
#include "asmlib_internal.h"
#include "asmlib_common.h"
#include "asmlib_session_internal.h"
#include "asmlib_playlist_internal.h"
#include "asmlib_sd.h"
#include "asmlib_so.h"
#include "asmlib_fetch.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ASMLIB_MAIN_THREAD_NAME "ASMLIB_MAIN_THREAD"

#define ASMLIB_SECTION_MEMPOOL			"ASMLIB_MEMPOOL"

/* default memory pool flags */
#define ASMLIB_MEMORY_POOL_DEFAULT_FLAGS	0U
/* initial memory pool size */
#define ASMLIB_MEMORY_POOL_SIZE			147456U 
/* grow memory pool size */
#define ASMLIB_MEMORY_POOL_GROW_SIZE		16384U
/** @brief Defines the name for the key of the pool name in the config file*/
#define ASMLIB_MEMORY_POOL_NAME_KEY		"ASMLIB_POOL_NAME"
/** @brief Defines the name for the key of the pool size in the config file*/
#define ASMLIB_MEMORY_POOL_SIZE_KEY		"ASMLIB_POOL_SIZE"
/** @brief Defines the name for the key of the pool chunk size in the config file*/
#define ASMLIB_MEMORY_POOL_CHUNK_SIZE_KEY	"ASMLIB_POOL_CHUNK_SIZE"
/** @brief Defines the name for the key of the pool creation flags in the config file*/
#define ASMLIB_MEMORY_POOL_FLAGS_KEY		"ASMLIB_POOL_FLAGS"

#define ASMLIB_MEMORY_POOL_DEFAULT_NAME	"ASMLIB_MEMORY_POOL"

#define ASMLIB_TASK_PEND_FOREVER      (SYSTEMITC_API_PEND_FOREVER)

typedef SYSTEM_STATUS (*ASMLIB_RUN_LEVEL_PROCEDURE)(ASMLIB_RunLevelState eRequestedState, 
	ASMLIB_COMPLETION_CALLBACK pCallBack, uint32_t nSubcomponentID);

typedef struct _ASMLIB_SUBCOMP_STATE
{
	ASMLIB_RunLevelState m_eRunLevelState;
	ASMLIB_RUN_LEVEL_PROCEDURE m_pRunLevelProcedure;
	SYSTEM_STATUS m_nLastReturnedStatus;
}ASMLIB_SUBCOMP_STATE;
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static SYSTEMITC_API_QUEUE          AsmlibQueueHandle;
static MEMMAN_API_MemoryPoolHandle* AsmlibMemPoolHandle;
static bool ASMLIB_Initialized = false;

static ASMLIB_RunLevelState AsmlibCurrentRunLevel = ASMLIB_RunLevelStateUndef;
static ASMLIB_RunLevelState AsmlibLastRunLevelRequest = ASMLIB_RunLevelStateUndef;
static ASMLIB_SUBCOMP_STATE AsmlibSubcomponentsState[ASMLIB_SUBCOMPONENTS_LAST];

SYSTEMUTIL_CTX_Context              AsmlibSysUtilCtx;

SYSTEMUTIL_THR_Thread_t AsmlibThread; /* = SYSTEMUTIL_THR_INITIALIZER_VALUE;*/

static uint32_t DiagInitCounter = 0U;

ASMLIB_COMPLETION_CALLBACK ASMLIB_CompletionCallback = NULL;

ASM_DECLARE_LOGGING_ID

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS ASMLIB_Init(void);

static SYSTEM_STATUS ASMLIB_MEM_POOL_MemoryCreate(void);

static void* ASMLIB_Main (void *pData);

static SYSTEM_STATUS ASMLIB_Task_Create (void);

static SYSTEM_STATUS ASMLIB_EventHandler (uint32_t event, 
	const void *payload, uint32_t payloadsize);

static SYSTEM_STATUS ASMLIB_Main_ReceiveMessage(ASMLIB_MSG_TYPE_MAIN eEvent, 
	const void *pPayload,  uint32_t nPayloadSize);

static SYSTEM_STATUS ASMLIB_HandleRunLevelRequest(ASMLIB_RunLevelState eRequestedState);

static SYSTEM_STATUS ASMLIB_HandleRunLevelRequestCompletion(const ASMLIB_SUBCOMP_RUN_LEVEL_REQUEST_RESULT* pResult);

static SYSTEM_STATUS ASMLIB_RunLevelChanged(void);

static SYSTEM_STATUS ASMLIB_Main_RunLevelRequest(ASMLIB_RunLevelState eRequestedState, 
	ASMLIB_COMPLETION_CALLBACK pCallBack, uint32_t nSubcomponentID);

static void ASMLIB_SubcomponentCompletionCbck(SYSTEM_STATUS nStatus, 
	ASMLIB_RunLevelState eNewState, uint32_t nTag);

static int ASMLIB_CtxPrintError(char *msg);

static int ASMLIB_CtxPrintLog(char *msg);

static SYSTEM_STATUS ASMLIB_MEM_POOL_CtxFreeMem(void *ptr);

static void* ASMLIB_MEM_POOL_CtxAllocMem(uint32_t size);

static SYSTEM_STATUS ASMLIB_DestroyMemoryPool(void);

static SYSTEM_STATUS ASMLIB_Destroy(void);

static SYSTEM_STATUS ASMLIB_Main_InitModules(void);

static SYSTEM_STATUS ASMLIB_Main_TermModules(void);

/*****************************************************************************\
  \Functions
\*****************************************************************************/
SYSTEM_STATUS ASMLIB_RunLevelRequest(ASMLIB_RunLevelState eRequestedState, 
								  ASMLIB_COMPLETION_CALLBACK pCallback)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("ASMLIB_RunLevelRequest");

	/* preform the synchronic actions for moving to the new state requested */
	switch (eRequestedState) 
	{
			case ASMLIB_RunLevelStateInitialized:
				/* check RunLevel */
				if ( !(	(	( ASMLIB_RunLevelStateUndef == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStateUndef == AsmlibLastRunLevelRequest )
						) ||
						(	( ASMLIB_RunLevelStateShutdown == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStateShutdown == AsmlibLastRunLevelRequest )
						)
					  ) 
					)	
				{
					stat = ASM_COMMON_STATUS_NOT_SUPPORTED;
				} 
				if (SYSTEM_STATUS_IS_OK(stat)) 
				{
					AsmlibLastRunLevelRequest = ASMLIB_RunLevelStateInitialized;
					ASMLIB_CompletionCallback = pCallback;
					stat = ASMLIB_Init(); /* all is OK - we call in this context because we don't have a thread yet.*/
				} 
				if (SYSTEM_STATUS_IS_OK(stat)) 
				{
					stat = ASMLIB_SD_Init();
				}
				break;
	
	        case ASMLIB_RunLevelStatePrepared:
				/* check RunLevel */
				if( !(	( ASMLIB_RunLevelStateInitialized == AsmlibCurrentRunLevel ) &&
						( ASMLIB_RunLevelStateInitialized == AsmlibLastRunLevelRequest )
					 )
				  )
				{
					stat = ASM_COMMON_STATUS_NOT_SUPPORTED;
				} 			
				if (SYSTEM_STATUS_IS_OK(stat)) 
				{
					AsmlibLastRunLevelRequest = ASMLIB_RunLevelStatePrepared;
					ASMLIB_CompletionCallback = pCallback;
				} 
				break;
				
	        case ASMLIB_RunLevelStateActive:
				/* check RunLevel */
				if( !(	(	( ASMLIB_RunLevelStatePrepared == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStatePrepared == AsmlibLastRunLevelRequest )
						) ||
						(	( ASMLIB_RunLevelStateStandby == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStateStandby == AsmlibLastRunLevelRequest )
						) ||
						(	( ASMLIB_RunLevelStatePVR == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStatePVR == AsmlibLastRunLevelRequest )
						)
					 )
				  )
				{
					stat = ASM_COMMON_STATUS_NOT_SUPPORTED;
				} 
				if( SYSTEM_STATUS_IS_OK(stat) ) 
				{
					DIAG_PMON_Init();
					AsmlibLastRunLevelRequest = ASMLIB_RunLevelStateActive;
					ASMLIB_CompletionCallback = pCallback;
				} 
				break;
				
	        case ASMLIB_RunLevelStateStandby:
				/* check RunLevel */
				if( !(
						(	( ASMLIB_RunLevelStatePrepared == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStatePrepared == AsmlibLastRunLevelRequest )
						) ||
						(	( ASMLIB_RunLevelStateActive == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStateActive == AsmlibLastRunLevelRequest )
						) ||
						(	( ASMLIB_RunLevelStatePVR == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStatePVR == AsmlibLastRunLevelRequest )
						)
					 )				
				  )
				{
					stat = ASM_COMMON_STATUS_NOT_SUPPORTED;
				} 
				if( SYSTEM_STATUS_IS_OK(stat) ) 
				{
					AsmlibLastRunLevelRequest = ASMLIB_RunLevelStateStandby;
					ASMLIB_CompletionCallback = pCallback;
				} 
				break;
				
	        case ASMLIB_RunLevelStatePVR:
				/* check RunLevel */
				if( !(	
						(	( ASMLIB_RunLevelStateActive == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStateActive == AsmlibLastRunLevelRequest )
						) ||
						(	( ASMLIB_RunLevelStateStandby == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStateStandby == AsmlibLastRunLevelRequest )
						) ||
						(	( ASMLIB_RunLevelStateLowPower == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStateLowPower == AsmlibLastRunLevelRequest )
						)
					 )
				  )
				{
					stat = ASM_COMMON_STATUS_NOT_SUPPORTED;
				} 
				if( SYSTEM_STATUS_IS_OK(stat) ) 
				{
					AsmlibLastRunLevelRequest = ASMLIB_RunLevelStatePVR;	
					ASMLIB_CompletionCallback = pCallback;
				} 
				break;

	        case ASMLIB_RunLevelStateLowPower:
				/* check RunLevel */
				if( !(	( ASMLIB_RunLevelStatePVR == AsmlibCurrentRunLevel ) &&
						( ASMLIB_RunLevelStatePVR == AsmlibLastRunLevelRequest )
					 )
				  )
				{
					stat = ASM_COMMON_STATUS_NOT_SUPPORTED;
				} 			
				if (SYSTEM_STATUS_IS_OK(stat)) 
				{
					AsmlibLastRunLevelRequest = ASMLIB_RunLevelStateLowPower;
					ASMLIB_CompletionCallback = pCallback;
				} 
				break;
				
			case ASMLIB_RunLevelStateShutdown:
				/* check RunLevel */
				if( !(
						(	( ASMLIB_RunLevelStateActive == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStateActive == AsmlibLastRunLevelRequest )
						) ||
						(	( ASMLIB_RunLevelStateStandby == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStateStandby == AsmlibLastRunLevelRequest )
						) ||
						(	( ASMLIB_RunLevelStatePVR == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStatePVR == AsmlibLastRunLevelRequest )
						) ||
						(	( ASMLIB_RunLevelStateLowPower == AsmlibCurrentRunLevel ) &&
							( ASMLIB_RunLevelStateLowPower == AsmlibLastRunLevelRequest )
						)
					  )				
				  )
				{
					stat = ASM_COMMON_STATUS_NOT_SUPPORTED;
				} 
				if( SYSTEM_STATUS_IS_OK(stat) ) 
				{
					AsmlibLastRunLevelRequest = ASMLIB_RunLevelStateShutdown;
					ASMLIB_CompletionCallback = pCallback;
				}
				break;
				
			default:
	        	stat = ASM_COMMON_STATUS_FAILURE;
				break;
	}  /* switch */
	
	ASM_LOG_FN_ENTRY();

	/* perform the asynchronic actions for moving to the new state requested */
	if (SYSTEM_STATUS_IS_OK(stat))
	{
		stat = ASMLIB_PostMessage ( (uint32_t)E_ASMLIB_MSG_TYPE_MAIN_RUN_LEVEL_REQUEST, 
			(void*) &AsmlibLastRunLevelRequest, sizeof(AsmlibLastRunLevelRequest));
	}
	
	ASM_LOG_FN_EXIT(stat);

	return stat;

}

/*===========================================================================*/
static SYSTEM_STATUS ASMLIB_Init(void)
{ 
	ASMLIB_SUBCOMPONENTS i = ASMLIB_SUBCOMPONENTS_UNDEF;
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_Init");

	ASM_LOG_FN_ENTRY();
	if (ASMLIB_Initialized == true)
	{
		ASM_LOG_ERROR_0 ("ASMLIB already initialized");
		stat = ASM_COMMON_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(stat);
	
	stat = ASMLIB_InitDiag();
	ASM_ERR_OK_GO(stat);
	
	for(i = ASMLIB_SUBCOMPONENTS_UNDEF; i<ASMLIB_SUBCOMPONENTS_LAST; i++)
	{
		AsmlibSubcomponentsState[i].m_eRunLevelState = ASMLIB_RunLevelStateUndef;
		AsmlibSubcomponentsState[i].m_pRunLevelProcedure = NULL;
		AsmlibSubcomponentsState[i].m_nLastReturnedStatus = ASM_COMMON_STATUS_OK;
	}

	AsmlibSubcomponentsState[ASMLIB_SUBCOMPONENTS_ASMLIB].m_pRunLevelProcedure = ASMLIB_Main_RunLevelRequest;
	AsmlibSubcomponentsState[ASMLIB_SUBCOMPONENTS_DSD].m_pRunLevelProcedure = ASMLIB_SD_RunLevelRequest;
	
	stat = MEMMAN_API_Init();
	ASM_ERR_OK_GO(stat);

	stat =  SYSTEMITC_API_Init();
	ASM_ERR_OK_GO(stat);

	stat = ASMLIB_MEM_POOL_MemoryCreate();
	ASM_ERR_OK_GO(stat);

	stat = ASMLIB_Task_Create();
	ASM_ERR_OK_GO(stat);

	/* Init success - update the status */
	if(SYSTEM_STATUS_IS_OK(stat))
	{
		ASMLIB_Initialized = true;
	}

	ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(stat);
	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PostMessage(uint32_t event, 
							  const void *payload, 
							  uint32_t payloadsize)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_PostMessage");

	stat = SYSTEMITC_API_PostEvent(&AsmlibQueueHandle, event, payload, payloadsize);
	ASM_ERR_OK_GO(stat);

	ASM_EXIT_POINT
	return stat;
}

SYSTEM_STATUS  ASMLIB_GetContext(SYSTEMUTIL_CTX_Context* pContext)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	*pContext = AsmlibSysUtilCtx;

	return stat;
}
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_Terminate(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	void * pAsmlibMainThreadReturn;

	status = SYSTEMUTIL_THR_Join(&AsmlibThread, &pAsmlibMainThreadReturn);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	/* delete context */
	status = SYSTEMUTIL_CTX_ContextDestroy(AsmlibSysUtilCtx);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	status = ASMLIB_SD_Term();
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	/* destroy memory pool */
	status = ASMLIB_DestroyMemoryPool();
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	status = MEMMAN_API_Term();
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	
	/* Terminate DIAG */
	status = ASMLIB_TermDiag();
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));	

	ASMLIB_Initialized = false;

	return status;
}
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_InitDiag(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	DIAG_DECLARE_FUNCTION("ASMLIB_InitDiag");

	if(DiagInitCounter == 0U)
	{
		if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
		{
			status = ASM_REGISTER_LOGGING_ID();
			ASM_ERR_GO_P(status, DIAG_LOG_STATUS_SUCCESS);
			status = ASM_SET_TRACE_SETTINGS();
			ASM_ERR_GO_P(status, DIAG_LOG_STATUS_SUCCESS);
		}
	}
	DiagInitCounter++;

ASM_EXIT_POINT
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = ASM_COMMON_STATUS_OK;
	}
	else
	{
		status = ASM_COMMON_STATUS_FAILURE;
	}

	return status;
}
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_TermDiag (void)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	
	if(DiagInitCounter > 0U)
	{
		DiagInitCounter--;
		if(DiagInitCounter == 0U)
		{
			(void)DIAG_LOG_Term();
		}
	}
	return stat;
}

/*===========================================================================*/
/* The function should be locked if will be called from different threads. */
SYSTEM_STATUS ASMLIB_SetSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS eStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	DIAG_DECLARE_FUNCTION("ASMLIB_SetSubscriptionStatus");

	if(eStatus >= E_ASMLIB_SUBSCRIPTION_STATUS_LAST)
	{
		status = ASM_COMMON_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SESSION_SetSubscriptionStatus(eStatus);
	if(status == ASM_COMMON_SESSION_STATUS_NOT_READY)
	{
		status = ASM_COMMON_STATUS_OK;
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = ASM_COMMON_STATUS_OK;
	}
	ASM_LOG_MIL_2("Subscription Status=%d, status = 0x%x", eStatus, status);
	return status;
}

#ifdef	ASM_CONFIG_DEBUG_ON
/*===========================================================================*/
void ASMLIB_Abort_With_Arg(const char *text, char *file_name, int line_num, const char *expression)
{	
	int x = 0;

	DIAG_DECLARE_FUNCTION("ASMLIB_Abort_With_Arg");

	x=x;
	ASM_LOG_FATAL_4("%s %s %d %s\n", text, file_name, line_num, expression);

#ifdef ASM_ABORT_ALLOWED
	
	x = 5/x;  
#endif	
}
#endif	/* ASM_CONFIG_DEBUG_ON */
/*===========================================================================*/
/* PRIVATE Functions*/
/*===========================================================================*/
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASMLIB_MEM_POOL_MemoryCreate(void)
{
	SYSTEM_STATUS			stat = ASM_COMMON_STATUS_OK;
	SYSTEMCONFIG_HANDLE		cfg_handle = SYSTEMCONFIG_HANDLE_INVALID; 
	uint32_t				initialSize = ASMLIB_MEMORY_POOL_SIZE;
	uint32_t				chunkSize = ASMLIB_MEMORY_POOL_GROW_SIZE;
	uint32_t				string_length = MEMMAN_API_MAX_POOL_NAME_LEN;
	uint32_t				flags = ASMLIB_MEMORY_POOL_DEFAULT_FLAGS;
	char					mempool_name_buffer[MEMMAN_API_MAX_POOL_NAME_LEN];

	DIAG_DECLARE_FUNCTION("ASMLIB_MEM_POOL_MemoryCreate");

	memset(mempool_name_buffer, 0, (size_t)MEMMAN_API_MAX_POOL_NAME_LEN); 
	(void)strncpy((char*)mempool_name_buffer, ASMLIB_MEMORY_POOL_DEFAULT_NAME, MEMMAN_API_MAX_POOL_NAME_LEN-1U);

	stat = SYSTEMCONFIG_OpenFile(ASMLIB_CONFIG_FILE,&cfg_handle);

	if ((!SYSTEM_STATUS_IS_OK(stat)) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
	{
		ASM_LOG_FATAL_1 ("ASMLIB Open Config File failed return status 0x%x",stat);
		stat = ASM_COMMON_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(stat);

	stat = SYSTEMCONFIG_GetStringValue(cfg_handle, ASMLIB_SECTION_MEMPOOL, 
		ASMLIB_MEMORY_POOL_NAME_KEY, &string_length, mempool_name_buffer);
	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_MEMPOOL, ASMLIB_MEMORY_POOL_NAME_KEY, stat);
		/* In non debug version we still want to load default values */
		strcpy(mempool_name_buffer, ASMLIB_MEMORY_POOL_DEFAULT_NAME);
	}
	/* Get pool creation flags*/
	stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_MEMPOOL, 
		ASMLIB_MEMORY_POOL_FLAGS_KEY, &flags);
	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_MEMPOOL, ASMLIB_MEMORY_POOL_FLAGS_KEY, stat);

		/* In non debug version we still want to load default values */
		flags = ASMLIB_MEMORY_POOL_DEFAULT_FLAGS;
	}

	/* Get pool size*/
	stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_MEMPOOL, 
		ASMLIB_MEMORY_POOL_SIZE_KEY, &initialSize);

	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_MEMPOOL, ASMLIB_MEMORY_POOL_SIZE_KEY, stat);
		/* In non debug version we still want to load default values */
		initialSize = ASMLIB_MEMORY_POOL_SIZE;
	}

	/* Get pool chunk size*/
	stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_MEMPOOL, 
		ASMLIB_MEMORY_POOL_CHUNK_SIZE_KEY, &chunkSize);

	if (!SYSTEM_STATUS_IS_OK(stat))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_MEMPOOL, ASMLIB_MEMORY_POOL_CHUNK_SIZE_KEY, stat);

		/* In non debug version we still want to load default values */
		chunkSize = ASMLIB_MEMORY_POOL_GROW_SIZE;
	}

    stat = MEMMAN_API_MemoryPoolCreateP(&AsmlibMemPoolHandle,
                                        mempool_name_buffer,
                                        flags,NULL,
                                        initialSize,
                                        chunkSize,
                                        MEMMAN_API_MEMORY_POOL_NO_LIMIT);
    ASM_ERR_OK_GO(stat);
    ASM_LOG_HIGH_REPORT_4("Memory pool created,handle:[%p], name:[%s], size:[%d], stat:[0x%x]",
                                    AsmlibMemPoolHandle,
                                    mempool_name_buffer,
                                    initialSize,
                                    stat);

	ASM_EXIT_POINT

	if(cfg_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		stat = SYSTEMCONFIG_CloseFile(cfg_handle);
		cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASMLIB_Task_Create (void)
{
  SYSTEM_STATUS           stat = ASM_COMMON_STATUS_OK;

  DIAG_DECLARE_FUNCTION("ASMLIB_Task_Create");

  stat = SYSTEMITC_API_CreateEventQueue(&AsmlibQueueHandle);
  ASM_ERR_OK_GO(stat);

  stat = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&AsmlibThread, ASMLIB_CONFIG_FILE, ASMLIB_MAIN_THREAD_NAME);
  ASM_ERR_OK_GO(stat);

  stat = SYSTEMUTIL_THR_SetDetachState(&AsmlibThread, SYSTEMUTIL_THR_STATE_JOINABLE);
  ASM_ERR_OK_GO(stat);

  stat = SYSTEMUTIL_CTX_ContextCreate(&AsmlibSysUtilCtx,
                                       (SYSTEMUTIL_CTX_AllocMemFunc) ASMLIB_MEM_POOL_CtxAllocMem,
                                       (SYSTEMUTIL_CTX_FreeMemFunc)  ASMLIB_MEM_POOL_CtxFreeMem,
                                       (SYSTEMUTIL_CTX_PrintMsgFunc) ASMLIB_CtxPrintLog,
                                       (SYSTEMUTIL_CTX_PrintErrFunc) ASMLIB_CtxPrintError);
  ASM_ERR_OK_GO(stat);

  stat = SYSTEMUTIL_THR_Create (&AsmlibThread, ASMLIB_MAIN_THREAD_NAME, ASMLIB_Main, NULL, AsmlibSysUtilCtx);
  ASM_ERR_OK_GO(stat);

  ASM_LOG_LOW_REPORT_1("ASMLIB thread return status:%x", stat);

  ASM_EXIT_POINT
  return stat;
}

/*---------------------------------------------------------------------------*/
static void* ASMLIB_Main (void *pData)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uintptr_t event = 0U;
    uint32_t payload [(SYSTEMITC_API_MAX_PAYLOAD_SIZE/sizeof(uint32_t)) + 1u];  
    size_t payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    bool bShutdownRequested = false;

    DIAG_DECLARE_FUNCTION("ASMLIB_Main");

    while (bShutdownRequested == false)
    {
        stat = SYSTEMITC_API_PendEvent(&AsmlibQueueHandle, ASMLIB_TASK_PEND_FOREVER);
        ASM_ASSERT(stat == SYSTEMITC_OK);

        if (SYSTEMITC_OK != stat)
        {
            ASM_LOG_FATAL_1 ("ASMLIB Pend on event failed return status 0x%x",stat);
        }
        else
        {
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            stat = SYSTEMITC_API_ReadEvent(&AsmlibQueueHandle, &event, (void*)payload, &payload_size);
            ASM_ASSERT(stat == SYSTEMITC_OK);
            if (SYSTEMITC_OK == stat)
            {
                if((uint32_t)E_ASMLIB_MSG_TYPE_MAIN_SHUTDOWN_REQUESTED == event)
                {
                    bShutdownRequested = true;
                }
                else
                {
                    stat = ASMLIB_EventHandler(event, payload, payload_size);

                     if(!SYSTEM_STATUS_IS_OK(stat))
                     {
                         ASM_LOG_ERROR_1("Status is 0x%x", stat);
                     }
                }
            }
            else
            {
                ASM_LOG_FATAL_1 ("ASMLIB Read event failed return status 0x%x", stat);
            }
        }
    }

    stat = ASMLIB_Destroy();

    ASM_LOG_FN_EXIT (stat);
    return (NULL);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASMLIB_DestroyMemoryPool(void)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	uint32_t poolTotalSize = 0u;
	uint32_t poolFreeSize = 0u;
	char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];

	DIAG_DECLARE_FUNCTION("ASMLIB_DestroyMemoryPool");
  
	ASM_LOG_FN_ENTRY();

	/* get pool name */
	if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolGetNameP(AsmlibMemPoolHandle, poolName)))
	{
		poolName[0]='\0';
	}

	poolTotalSize = MEMMAN_API_GetMemorySizeP(AsmlibMemPoolHandle, MEMMAN_API_MemInfoPoolTotalSize);
	poolFreeSize = MEMMAN_API_GetMemorySizeP(AsmlibMemPoolHandle, MEMMAN_API_MemInfoPoolFreeSize);

	/* print pool parameters */
	ASM_LOG_LOW_REPORT_4("Before destroying pool[%s], total pool size=%u, free size=%u, max allocated size (memory usage peak)=%u",
		poolName, poolTotalSize, poolFreeSize,
		MEMMAN_API_GetMemorySizeP(AsmlibMemPoolHandle, MEMMAN_API_MemInfoMaxAllocatedSize));

	/* check if there are any memory leaks */
	if (poolTotalSize!=poolFreeSize){
        ASM_LOG_ERROR_0("there is a possible memory leak in this pool (there is still allocated memory)");
	}

	/* destroy the pool */
	stat = MEMMAN_API_MemoryPoolDestroyP(AsmlibMemPoolHandle);

  ASM_LOG_FN_EXIT(stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASMLIB_Destroy(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	/*TBD close used API interfaces*/

	/* destroy event queue */
	status = SYSTEMITC_API_DeleteEventQueue(&AsmlibQueueHandle);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	status = SYSTEMITC_API_Term();
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	/* Notify shutdown completion */
	ASMLIB_CompletionCallback(ASM_COMMON_STATUS_OK, AsmlibCurrentRunLevel, 0U);

	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASMLIB_EventHandler (uint32_t event, 
										  const void *payload, 
										  uint32_t payloadsize)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_EventHandler");

	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_1("event %d", event);

	if((event >= (uint32_t)ASMLIB_MSG_TYPE_MAIN_RANGE_START) && 
		(event <= (uint32_t)ASMLIB_MSG_TYPE_MAIN_RANGE_END))
	{
		stat = ASMLIB_Main_ReceiveMessage((ASMLIB_MSG_TYPE_MAIN)event, payload, payloadsize);
	}
	else if ((event >= (uint32_t)ASMLIB_MSG_TYPE_SESSION_RANGE_START) && 
		(event <= (uint32_t)ASMLIB_MSG_TYPE_SESSION_RANGE_END))
	{
		stat = ASMLIB_Session_ReceiveMessage((ASMLIB_MSG_TYPE_SESSION)event, payload, payloadsize);
	}
	else if ((event >= (uint32_t)ASMLIB_MSG_TYPE_PLAYLIST_RANGE_START) && 
		(event <= (uint32_t)ASMLIB_MSG_TYPE_PLAYLIST_RANGE_END))
	{
		stat = ASMLIB_PLAYLIST_INTERNAL_ReceiveMessage((ASMLIB_MSG_TYPE_PLAYLIST)event, payload, payloadsize);

        if(!SYSTEM_STATUS_IS_OK(stat))
        {
            ASM_LOG_ERROR_1("Status is 0x%x", stat);
        }

		stat = ASMLIB_FETCH_ReceiveMessage((ASMLIB_MSG_TYPE_PLAYLIST)event, payload, payloadsize);
	}
	else
	{
		/* do not remove - MISRA warning cleanup */
	}
	ASM_LOG_FN_EXIT(stat);
	return (stat);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASMLIB_Main_ReceiveMessage(ASMLIB_MSG_TYPE_MAIN eEvent, 
												const void *pPayload, 
												uint32_t nPayloadSize)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	switch (eEvent)
	{
	case E_ASMLIB_MSG_TYPE_MAIN_RUN_LEVEL_REQUEST:
		status = ASMLIB_HandleRunLevelRequest(*((ASMLIB_RunLevelState*)(pPayload)));
		break;
	case E_ASMLIB_MSG_TYPE_MAIN_RUN_LEVEL_REQUEST_COMPLETED:
		status = ASMLIB_HandleRunLevelRequestCompletion((const ASMLIB_SUBCOMP_RUN_LEVEL_REQUEST_RESULT*)(pPayload));
		break;
	default:
		break;
	}

	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASMLIB_HandleRunLevelRequest(ASMLIB_RunLevelState eRequestedState)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	uint32_t i = (uint32_t)ASMLIB_SUBCOMPONENTS_UNDEF;

	for(i=(uint32_t)ASMLIB_SUBCOMPONENTS_UNDEF+1U; (i<(uint32_t)ASMLIB_SUBCOMPONENTS_LAST) ; i++)
	{
		if(AsmlibSubcomponentsState[i].m_pRunLevelProcedure != NULL)
		{
			AsmlibSubcomponentsState[i].m_nLastReturnedStatus = ASM_COMMON_STATUS_OK;

			status = AsmlibSubcomponentsState[i].m_pRunLevelProcedure(eRequestedState, 
				ASMLIB_SubcomponentCompletionCbck, i);

			if(SYSTEM_STATUS_IS_OK(status))
			{
				AsmlibSubcomponentsState[i].m_eRunLevelState=eRequestedState;
			}
			else
			{
				AsmlibSubcomponentsState[i].m_nLastReturnedStatus = status;
			}
		}
	}

	status = ASMLIB_RunLevelChanged();

	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASMLIB_HandleRunLevelRequestCompletion(const ASMLIB_SUBCOMP_RUN_LEVEL_REQUEST_RESULT* pResult)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	DIAG_DECLARE_FUNCTION("ASMLIB_HandleRunLevelRequestCompletion");

	if(pResult == NULL)
	{
		status = ASM_COMMON_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	if((pResult->m_eSubComp==ASMLIB_SUBCOMPONENTS_UNDEF) || (pResult->m_eSubComp >= ASMLIB_SUBCOMPONENTS_LAST)) /*lint !e613 pointer is checked at the beginning of the function */
	{
		status = ASM_COMMON_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	AsmlibSubcomponentsState[pResult->m_eSubComp].m_eRunLevelState=pResult->m_eRunLevelState;/*lint !e613 pointer is checked at the beginning of the function */
	AsmlibSubcomponentsState[pResult->m_eSubComp].m_nLastReturnedStatus=pResult->m_nStatus;/*lint !e613 pointer is checked at the beginning of the function */
	
	status = ASMLIB_RunLevelChanged();
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASMLIB_RunLevelChanged(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	uint32_t i = (uint32_t)ASMLIB_SUBCOMPONENTS_UNDEF;
	bool bStateChanged = true;
	ASMLIB_RunLevelState eCurrentState = AsmlibLastRunLevelRequest;

	if(ASMLIB_CompletionCallback != NULL)
	{
		for(i=(uint32_t)ASMLIB_SUBCOMPONENTS_UNDEF+1U; (i<(uint32_t)ASMLIB_SUBCOMPONENTS_LAST) && 
			(bStateChanged==true) && SYSTEM_STATUS_IS_OK(status); i++)
		{
			/* TBD - check with Igor if it should be here or just as temp till dsd will be init */
			if(AsmlibSubcomponentsState[i].m_pRunLevelProcedure != NULL)
			{
				if(AsmlibSubcomponentsState[i].m_eRunLevelState != AsmlibLastRunLevelRequest)
				{
					bStateChanged = false;
					eCurrentState = AsmlibSubcomponentsState[i].m_eRunLevelState;
					if(AsmlibSubcomponentsState[i].m_nLastReturnedStatus != ASM_COMMON_STATUS_ASYNCHRONOUS)
					{
						status = AsmlibSubcomponentsState[i].m_nLastReturnedStatus;
					}
				}
			}
		}

		if(bStateChanged == true)
		{
			AsmlibCurrentRunLevel = AsmlibLastRunLevelRequest;
			if(AsmlibCurrentRunLevel == ASMLIB_RunLevelStateShutdown)
			{
				status = ASMLIB_PostMessage ( (uint32_t)E_ASMLIB_MSG_TYPE_MAIN_SHUTDOWN_REQUESTED, NULL, 0U);
			}
			else
			{
				ASMLIB_CompletionCallback(ASM_COMMON_STATUS_OK, AsmlibCurrentRunLevel, 0U);
			}
		}
		else
		{
			if(!SYSTEM_STATUS_IS_OK(status))
			{
				AsmlibCurrentRunLevel = AsmlibLastRunLevelRequest;
				if(AsmlibCurrentRunLevel == ASMLIB_RunLevelStateShutdown)
				{
					(void)ASMLIB_PostMessage ( (uint32_t)E_ASMLIB_MSG_TYPE_MAIN_SHUTDOWN_REQUESTED, NULL, 0U);
				}

				ASMLIB_CompletionCallback(status, eCurrentState, 0U);
			}
		}
	}

	return status;
}

/*---------------------------------------------------------------------------*/
static void ASMLIB_SubcomponentCompletionCbck(SYSTEM_STATUS nStatus, 
										   ASMLIB_RunLevelState eNewState, 
										   uint32_t nTag)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASMLIB_SUBCOMP_RUN_LEVEL_REQUEST_RESULT result;

	DIAG_DECLARE_FUNCTION("ASMLIB_SubcomponentCompletionCbck");

	result.m_eSubComp = (ASMLIB_SUBCOMPONENTS)nTag;
	result.m_nStatus = nStatus;
	result.m_eRunLevelState = eNewState;

	status = ASMLIB_Main_ReceiveMessage(E_ASMLIB_MSG_TYPE_MAIN_RUN_LEVEL_REQUEST_COMPLETED, &result,
		sizeof(ASMLIB_SUBCOMP_RUN_LEVEL_REQUEST_RESULT));

	if(SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
	}
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASMLIB_Main_RunLevelRequest(ASMLIB_RunLevelState eRequestedState,
												 ASMLIB_COMPLETION_CALLBACK pCallBack,
												 uint32_t nSubcomponentID)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	switch (eRequestedState)
	{
	case ASMLIB_RunLevelStateInitialized:
		status = ASMLIB_Main_InitModules();
		break;
	case ASMLIB_RunLevelStateShutdown:
		status = ASMLIB_Main_TermModules();
		break;
	default:
		/* just break - nothing to do */
		break;
	}

	return status;
}

static SYSTEM_STATUS ASMLIB_Main_InitModules(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	SYSTEMCONFIG_HANDLE	cfg_handle = SYSTEMCONFIG_HANDLE_INVALID; 

	DIAG_DECLARE_FUNCTION("ASMLIB_Main_InitModules");

	status = SYSTEMCONFIG_OpenFile(ASMLIB_CONFIG_FILE,&cfg_handle);

	if ((!SYSTEM_STATUS_IS_OK(status)) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
	{
		ASM_LOG_FATAL_1 ("ASMLIB Open Config File failed return status 0x%x",status);
		status = ASM_COMMON_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(status);

	status = ASMLIB_SO_Init(AsmlibMemPoolHandle, cfg_handle);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_PLAYLIST_INTERNAL_ModuleInit(AsmlibMemPoolHandle, cfg_handle);
	ASM_ERR_OK_GO(status);

	status = ASMLIB_FETCH_Init(AsmlibMemPoolHandle, cfg_handle);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	if(cfg_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		status = SYSTEMCONFIG_CloseFile(cfg_handle);
		cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
	}

	return status;

}

static SYSTEM_STATUS ASMLIB_Main_TermModules(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_Main_TermModules");

	status = ASMLIB_FETCH_Term();
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	status = ASMLIB_PLAYLIST_INTERNAL_ModuleTerm();
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	status = ASMLIB_SO_Term();
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	return status;
}

/*---------------------------------------------------------------------------*/
static int ASMLIB_CtxPrintError(char *msg)
{
  DIAG_DECLARE_FUNCTION("ASMLIB_CtxPrintError");

  ASM_LOG_ERROR_1 ("%s",msg);
  return 0;
}

/*---------------------------------------------------------------------------*/
static int ASMLIB_CtxPrintLog(char *msg)
{
  DIAG_DECLARE_FUNCTION("ASMLIB_CtxPrintLog");

  ASM_LOG_LOW_REPORT_1 ("%s",msg);
  return 0;
}

static void* ASMLIB_MEM_POOL_CtxAllocMem(uint32_t size)
{
	return MEMMAN_API_AllocStaticP(AsmlibMemPoolHandle, size);
}

static SYSTEM_STATUS ASMLIB_MEM_POOL_CtxFreeMem(void *ptr)
{
	return MEMMAN_API_FreeStaticP(AsmlibMemPoolHandle, ptr);
}


