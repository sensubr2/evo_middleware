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

/* 
 * This source file implements asm init sequence. This
 * covers the control of media connections for the ASM.
 */

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include <string.h>
#include "systemconfig.h"
#include "systemutil_handle.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"

/* project include files */
#include "asm.h"
#include "asm_debug.h"
#include "asm_common_internal.h"
#include "asm_memman.h"
#include "asm_itc.h"
#include "asm_event.h"
#include "asm_sysinit_event.h"
#include "sysinit_api.h"
#include "asm_deviceman.h"
#include "asm_deviceman_event.h"
#include "asm_section.h"
#include "asm_index.h"
#include "asm_mpl_session.h"
#include "asm_mpl_vgv.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/
/* Config file definitions */
/* brief Defines the name for the configuration section in the config file */
#define ASM_CONFIG_SECTION_MEMORY_POOL ("ASM_MEMORY_SECTION")

#define ASM_MEMORY_POOL_DEFAULT_NAME			("ASM_MEMORY_POOL")
#define	ASM_MEMORY_POOL_DEFAULT_FLAGS			(0U)
#define ASM_MEMORY_POOL_DEFAULT_INITIAL_SIZE	(32U*ASM_BYTES_IN_KB)
#define ASM_MEMORY_POOL_DEFAULT_CHUNK_SIZE		(16U*ASM_BYTES_IN_KB)
 
#define ASM_MAIN_THREAD_NAME "ASM_MAIN_THREAD"
/******************************************************************************\
  \Constants
\******************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Static */
static SYSTEMUTIL_CTX_Context AsmCtx;
static SYSTEMUTIL_THR_Thread_t AsmMainThreadID = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE    AsmItcQueueMain;

/* Globals */
ASM_RUN_LEVEL_REQUEST  AsmCurrentRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Undef;
ASM_RUN_LEVEL_REQUEST  AsmLastRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Undef;

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS AsmThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
                               const char *             thread_name,
                               void *(*start_routine)(void* args),
                               void                     *arg,
                               uint32_t                 detatch_state);
static void			      *AsmMalloc( uint32_t size );
static SYSTEM_STATUS	AsmFree( void *ptr );
static int				    AsmPrintMsg(char *msg );
static int				    AsmPrintError(char *msg );
static SYSINIT_STATUS AsmPostSysInitResponse(SYSINIT_ComponentHandle handle,
                                              ASM_RUN_LEVEL_REQUEST run_level);
static void* ASM_MainThread(void* args);
static SYSTEM_STATUS AsmTerminate(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSINIT_STATUS ASM_RunLevelRequest(SYSINIT_RunLevelRequest newstate,
                                   SYSINIT_ComponentHandle handle)
{
	SYSINIT_STATUS status = SYSINIT_STATUS_OK;
	char versionString[COMPONENT_MAX_VERSION_STRING_LENGTH + 1];

	DIAG_DECLARE_FUNCTION("ASM_RunLevelRequest");
	ASM_LOG_FN_ENTRY();

	/* Depending on the desired state, do something */
	switch(newstate)
	{
	/* Allocate the required memory for ASM and created the asm task */
	case SYSINIT_RunLevelRequestInitialise:
		/* Initialise logging */
		status = ASMLIB_InitDiag();
		/* check RunLevel */
		if ( !(	(	( ASM_RUN_LEVEL_REQUEST_Undef == AsmCurrentRunLevelRequest ) &&
				  ( ASM_RUN_LEVEL_REQUEST_Undef == AsmLastRunLevelRequest )) ||
			  (	( ASM_RUN_LEVEL_REQUEST_Shutdown == AsmCurrentRunLevelRequest ) &&
				  ( ASM_RUN_LEVEL_REQUEST_Shutdown == AsmLastRunLevelRequest ))))	
		{
			status = ASM_COMMON_STATUS_NOT_SUPPORTED;
		} 
		if (SYSTEM_STATUS_IS_OK(status)) 
		{
			/* Initialise the various interfaces we will need */
			status = MEMMAN_API_Init();
			ASM_ERR_OK_GO(status);

			/* init the ASM memory pool */
			status = ASM_MEMMAN_InitAsmMemoryPool(
			  ASM_CONFIG_SECTION_MEMORY_POOL,
			  ASM_MEMORY_POOL_DEFAULT_NAME,
			  ASM_MEMORY_POOL_DEFAULT_FLAGS,
			  ASM_MEMORY_POOL_DEFAULT_INITIAL_SIZE,
			  ASM_MEMORY_POOL_DEFAULT_CHUNK_SIZE);
			ASM_ERR_OK_GO(status);

			/* Let the logging know we're coming up... */
			(void)ASM_GetVersionString(versionString);
			ASM_LOG_LOW_REPORT_1 ("ASM version \"%s\"", versionString);

			status = SYSTEMITC_API_Init();
			ASM_ERR_OK_GO(status);

			status = SYSTEMUTIL_THR_Init();
			ASM_ERR_OK_GO(status);

			status = SYSTEMUTIL_CTX_ContextCreate(&AsmCtx,
											  AsmMalloc,
											  AsmFree,
											  AsmPrintMsg,
											  AsmPrintError);
			ASM_ERR_OK_GO(status);

			status = SYSTEMITC_API_CreateEventQueue(&AsmItcQueueMain);
			ASM_ERR_OK_GO(status);

			status = AsmThreadCreate (&AsmMainThreadID,
									ASM_MAIN_THREAD_NAME,
									ASM_MainThread,
									NULL,
									SYSTEMUTIL_THR_STATE_JOINABLE);
          
			if (SYSTEM_STATUS_IS_OK(status))
			{
				AsmLastRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Initialise;
			}
		}        
		break;

	case SYSINIT_RunLevelRequestPrepare:
		/* check RunLevel */
		if( !(	( ASM_RUN_LEVEL_REQUEST_Initialise == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_Initialise == AsmLastRunLevelRequest )))
		{
			status = ASM_COMMON_STATUS_NOT_SUPPORTED;
		} 			
		if (SYSTEM_STATUS_IS_OK(status)) 
		{
			AsmLastRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Prepare;
		} 
		break;
    case SYSINIT_RunLevelRequestActive:
		/* check RunLevel */
		if( !((( ASM_RUN_LEVEL_REQUEST_Prepare == AsmCurrentRunLevelRequest ) &&
			( ASM_RUN_LEVEL_REQUEST_Prepare == AsmLastRunLevelRequest )) ||
			(( ASM_RUN_LEVEL_REQUEST_Standby == AsmCurrentRunLevelRequest ) &&
			( ASM_RUN_LEVEL_REQUEST_Standby == AsmLastRunLevelRequest )) ||
			(( ASM_RUN_LEVEL_REQUEST_PVR == AsmCurrentRunLevelRequest ) &&
			( ASM_RUN_LEVEL_REQUEST_PVR == AsmLastRunLevelRequest ))))
		{
			status = ASM_COMMON_STATUS_NOT_SUPPORTED;
		} 
		if( SYSTEM_STATUS_IS_OK(status) ) 
		{
			AsmLastRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Active;
		} 
		break;

    case SYSINIT_RunLevelRequestStandby:
		/* check RunLevel */
		if( !((	( ASM_RUN_LEVEL_REQUEST_Prepare == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_Prepare == AsmLastRunLevelRequest )) ||
		(	( ASM_RUN_LEVEL_REQUEST_Active == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_Active == AsmLastRunLevelRequest )) ||
		(	( ASM_RUN_LEVEL_REQUEST_PVR == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_PVR == AsmLastRunLevelRequest ))))
		{
			status = ASM_COMMON_STATUS_NOT_SUPPORTED;
		} 
		if( SYSTEM_STATUS_IS_OK(status) ) 
		{
			AsmLastRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Standby;
		} 
		break;

    case SYSINIT_RunLevelRequestPVR:
		/* check RunLevel */
		if( !((	( ASM_RUN_LEVEL_REQUEST_Active == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_Active == AsmLastRunLevelRequest )) ||
		(	( ASM_RUN_LEVEL_REQUEST_Standby == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_Standby == AsmLastRunLevelRequest )) ||
		(	( ASM_RUN_LEVEL_REQUEST_LOWPOWER == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_LOWPOWER == AsmLastRunLevelRequest ))))
		{
			status = ASM_COMMON_STATUS_NOT_SUPPORTED;
		} 
		if( SYSTEM_STATUS_IS_OK(status) ) 
		{
			AsmLastRunLevelRequest = ASM_RUN_LEVEL_REQUEST_PVR;	
		}
		break;

    case SYSINIT_RunLevelRequestLowPower:
		/* check RunLevel */
		if( !(	( ASM_RUN_LEVEL_REQUEST_PVR == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_PVR == AsmLastRunLevelRequest )))
		{
			status = ASM_COMMON_STATUS_NOT_SUPPORTED;
		} 			
		if (SYSTEM_STATUS_IS_OK(status)) 
		{
			AsmLastRunLevelRequest = ASM_RUN_LEVEL_REQUEST_LOWPOWER;
		} 
		break;

    case SYSINIT_RunLevelRequestShutdown:
		/* check RunLevel */
		if( !((	( ASM_RUN_LEVEL_REQUEST_Active == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_Active == AsmLastRunLevelRequest )) ||
		(	( ASM_RUN_LEVEL_REQUEST_Standby == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_Standby == AsmLastRunLevelRequest )) ||
		(	( ASM_RUN_LEVEL_REQUEST_PVR == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_PVR == AsmLastRunLevelRequest )) ||
		(	( ASM_RUN_LEVEL_REQUEST_LOWPOWER == AsmCurrentRunLevelRequest ) &&
		( ASM_RUN_LEVEL_REQUEST_LOWPOWER == AsmLastRunLevelRequest ))))
		{
			status = ASM_COMMON_STATUS_NOT_SUPPORTED;
		} 
		if( SYSTEM_STATUS_IS_OK(status) ) 
		{
			AsmLastRunLevelRequest = ASM_RUN_LEVEL_REQUEST_Shutdown;
		}
		break;

    /* wrong state */
    case SYSINIT_RunLevelRequestUndef:
    case SYSINIT_RunLevelRequestLastValue:
    default:
		status = SYSINIT_STATUS_NOT_OK;
		break;
	}

	if (SYSTEM_STATUS_IS_OK(status))
	{
		status = AsmPostSysInitResponse(handle, AsmLastRunLevelRequest);
	}

	if (SYSTEM_STATUS_IS_OK(status) && 
	 (AsmLastRunLevelRequest == ASM_RUN_LEVEL_REQUEST_Shutdown))
	{
		status = AsmTerminate();
	}

ASM_EXIT_POINT
	/* convert status to SYSINIT_STATUS_OK if all is OK */
	if (SYSTEM_STATUS_IS_OK(status))
	{
		status = SYSINIT_STATUS_OK;
	}
	else
	{
		status = SYSINIT_STATUS_NOT_OK;
	}
	ASM_LOG_FN_EXIT(status);
	return(status);
}
/*===========================================================================*/
SYSTEMITC_API_QUEUE* ASM_ITC_GetMainQueueHandle(void)
{
  DIAG_DECLARE_FUNCTION("ASM_ITC_GetMainQueueHandle");
    
  return &AsmItcQueueMain;
}
/*===========================================================================*/
SYSTEMUTIL_CTX_Context ASM_ITC_GetMainCtxHandle(void)
{
  DIAG_DECLARE_FUNCTION("ASM_ITC_GetMainCtxHandle");
    
  return AsmCtx;
}
SYSTEM_STATUS ASM_GetContext(SYSTEMUTIL_CTX_Context* pContext)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	*pContext = AsmCtx;

	return status;
}


/*===========================================================================*/
/*---------------------------------------------------------------------------*/
/*   Static Functions                                                        */
/*---------------------------------------------------------------------------*/
static void* ASM_MainThread(void* args)
{
  uint32_t payload [(SYSTEMITC_API_MAX_PAYLOAD_SIZE/sizeof(uint32_t)) + 1u]; 
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
  uint32_t event;
  uint32_t payload_size;
  ASM_EVENT_DATA eventData;
  bool loop = true;

  DIAG_DECLARE_FUNCTION("ASM_MainThread");
  ASM_LOG_FN_ENTRY();

  ASM_LOG_LOW_REPORT_0("Start running ASM main...");

  while(loop)
  {
    /* wait for event */
    status = SYSTEMITC_API_PendEvent(&AsmItcQueueMain, SYSTEMITC_API_PEND_FOREVER);

    if (status == SYSTEMITC_OK)
    {
      /* read event */
      payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
      status = SYSTEMITC_API_ReadEvent(&AsmItcQueueMain, &event, &payload[0], &payload_size);

      if (status == SYSTEMITC_OK)
      {
        switch(event) 
        {
          case E_ASM_EVENT_TYPE_DEVICEMAN:
            memcpy(&eventData, payload, sizeof(ASM_ITC_PL_MEDIACONN_DEVICEMAN_EVENT));
            status = ASM_DEVICEMAN_EVENT_HandleDeviceManEvent(&(eventData.devicemanData));
            break;

          case E_ASM_EVENT_TYPE_RUN_LEVEL_CHANGED:
            memcpy(&eventData, payload, sizeof(ASM_SYSINIT_CB_PARAMS));
            status = ASM_SYSINIT_EVENT_HandleRunLevelChange(&(eventData.cbParams));
            break;
           
          case E_ASM_EVENT_TYPE_RUN_LEVEL_COMPLETE:
            memcpy(&eventData, payload, sizeof(ASM_SYSINIT_COMPLETION_PARAMS));
            status = ASM_SYSINIT_EVENT_HandleRunLevelComplete(&(eventData.completionParams));
            break;

          case E_ASM_EVENT_TYPE_SECTION_RECEIVED:
            memcpy(&eventData, payload, sizeof(ASM_SECTION_DATA));
            status = ASM_SECTION_HandleSection(&(eventData.sectionData));
            break;

          case E_ASM_EVENT_TYPE_INDEX_RECEIVED:
            memcpy(&eventData, payload, sizeof(ASM_INDEX_DATA));
            status = ASM_INDEX_HandleIndex(&(eventData.indexData));
            break;

          case E_ASM_EVENT_TYPE_STATE_CHANGE_RECEIVED:
            status = ASM_MPL_Session_ReceiveMessage((ASM_EVENT_TYPE)event, payload, payload_size);
            break;

          case   E_ASM_EVENT_TYPE_SESSION_STOPPED:
            status = ASM_DEVICEMAN_EVENT_ReceiveMessage((ASM_EVENT_TYPE)event, payload, payload_size);
            break;
          case E_ASM_EVENT_TYPE_SESSION_FSM_INPUT:
          case E_ASM_EVENT_TYPE_SESSION_RELEASE:
            status = ASM_MPL_Session_ReceiveMessage((ASM_EVENT_TYPE)event, payload, payload_size);
            break;
          case E_ASM_EVENT_TYPE_SESSION_SUSPENDED:
          case E_ASM_EVENT_TYPE_ASMLIB_SESSION_DESTROYED:
          case E_ASM_EVENT_TYPE_ASM_MPL_SESSION_DESTROYED:
            status = ASM_Session_ReceiveMessage((ASM_EVENT_TYPE)event, payload, payload_size);
            break;
          case E_ASM_EVENT_TYPE_SUBSCRIBER_INFO_UPDATE:
          case E_ASM_EVENT_TYPE_SUBSCRIBER_CONFIG_UPDATE:
            status = ASM_MPL_VGV_ReceiveMessage((ASM_EVENT_TYPE)event, payload, payload_size);
            break;
          case E_ASM_EVENT_TYPE_SUBSCRIPTION_STATUS_CHANGED:
            status = ASM_SYSINIT_HandleSubscriptionChange(*((ASMLIB_SUBSCRIPTION_STATUS*)(payload)));
            break;
          case E_ASM_EVENT_TYPE_SHUTDOWN:
            /* Delete the queue  */
            (void)SYSTEMITC_API_DeleteEventQueue(&AsmItcQueueMain);  
            loop = false;
            break;

          case E_ASM_EVENT_TYPE_NOTIFY_PROMO_AT_SUBSTITUTION_START:
             status = ASM_DEVICEMAN_EVENT_ReceiveMessage((ASM_EVENT_TYPE)event, payload, payload_size);
             break;
          default:
            ASM_LOG_ERROR_1("Unknown ASM event %d",event);
            break;
        }

        if(!SYSTEM_STATUS_IS_OK(status))
        {
          ASM_LOG_ERROR_1("Status is 0x%x", status);
        }
      }
      else
      {
        ASM_LOG_ERROR_1("ReadEvent failed 0x%x", status);
      }
    }
  }   

  SYSTEMUTIL_THR_Exit(NULL);
  
  return (NULL);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
                               const char *             thread_name,
                               void *(*start_routine)(void* args),
                               void                     *arg,
                               uint32_t                 detatch_state)

{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

  DIAG_DECLARE_FUNCTION("AsmThreadCreate");
  ASM_LOG_FN_ENTRY();

  if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(thread, ASM_CONFIG_FILENAME, thread_name))
  {
    ASM_LOG_ERROR_0("Failed to initialise thread");
  }
  else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(thread, detatch_state))
  {
    ASM_LOG_ERROR_0("Failed to initialise thread to detatched/joinable state");
  }
  else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(thread, thread_name, start_routine, arg, AsmCtx))
  {
    ASM_LOG_ERROR_0("Failed to create thread");
  }
  else
  {
    status = ASM_COMMON_STATUS_OK;
  }
  ASM_LOG_FN_EXIT(status);
  return (status);
}
/*---------------------------------------------------------------------------*/
static void *AsmMalloc( uint32_t size )
{
  return MEMMAN_API_AllocStaticP( ASM_MEMMAN_GetAsmMemoryPoolHandle(), size );
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmFree( void *ptr )
{
  return MEMMAN_API_FreeStaticP( ASM_MEMMAN_GetAsmMemoryPoolHandle(), ptr );
}
/*---------------------------------------------------------------------------*/
static int AsmPrintMsg(char *msg )
{
  DIAG_DECLARE_FUNCTION("AsmPrintMsg");
  ASM_LOG_LOW_REPORT_1("%s", msg);
  return 0;
}
/*---------------------------------------------------------------------------*/
static int AsmPrintError(char *msg)
{
  DIAG_DECLARE_FUNCTION("AsmPrintError");
  ASM_LOG_ERROR_1("%s", msg);
  return 0;
}
/*---------------------------------------------------------------------------*/
static SYSINIT_STATUS AsmPostSysInitResponse(SYSINIT_ComponentHandle handle,
                                              ASM_RUN_LEVEL_REQUEST run_level)
{
  ASM_EVENT_DATA eventData;
  SYSINIT_STATUS status = SYSINIT_STATUS_NOT_OK;

  DIAG_DECLARE_FUNCTION("AsmPostSysInitResponse");
  ASM_LOG_FN_ENTRY();

  eventData.cbParams.handle = handle;
  eventData.cbParams.new_run_level = run_level;

  if (SYSTEMITC_API_PostEvent(&AsmItcQueueMain,
							(uint32_t)E_ASM_EVENT_TYPE_RUN_LEVEL_CHANGED,
							(void*)&eventData,
							(uint32_t)sizeof(ASM_EVENT_DATA)) == SYSTEMITC_OK)
  {
	  status = SYSINIT_STATUS_OK;
  }

  ASM_LOG_FN_EXIT(status);
  return (status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AsmTerminate(void)
{
  SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
  void * pAsmMainThreadReturn;
  
  DIAG_DECLARE_FUNCTION("AsmTerminate");
  ASM_LOG_FN_ENTRY();
   
  status = SYSTEMUTIL_THR_Join(&AsmMainThreadID, &pAsmMainThreadReturn);
  if (!(SYSTEM_STATUS_IS_OK(status)))
  {
    status = ASM_COMMON_STATUS_FAILURE;
    ASM_LOG_ERROR_0("Failed to join ASM main thread");
  }   
   
  status = SYSTEMUTIL_CTX_ContextDestroy(AsmCtx); 
  if (!(SYSTEM_STATUS_IS_OK(status)))
  {
    status = ASM_COMMON_STATUS_FAILURE;
    ASM_LOG_ERROR_0("Failed to destroy asm context");
  }   
   
  status = SYSTEMOBJECT_Term();
  if (!(SYSTEM_STATUS_IS_OK(status)))
  {
    status = ASM_COMMON_STATUS_FAILURE;
    ASM_LOG_ERROR_0("SYSTEMOBJECT_Term failed");
  }

  status = SYSTEMSTRING_Term();
  if (!(SYSTEM_STATUS_IS_OK(status)))
  {
    status = ASM_COMMON_STATUS_FAILURE;
    ASM_LOG_ERROR_0("SYSTEMSTRING_Term failed");
  }

  status = SYSTEMLOCATOR_Term();
  if (!(SYSTEM_STATUS_IS_OK(status)))
  {
    status = ASM_COMMON_STATUS_FAILURE;
    ASM_LOG_ERROR_0("SYSTEMLOCATOR_Term failed");
  }

  status = SYSTEMUTIL_THR_Term();
  if (!(SYSTEM_STATUS_IS_OK(status)))
  {
    status = ASM_COMMON_STATUS_FAILURE;
    ASM_LOG_ERROR_0("SYSTEMUTIL_THR_Term failed");
  }

  status = SYSTEMITC_API_Term();
  if (!(SYSTEM_STATUS_IS_OK(status)))
  {
    status = ASM_COMMON_STATUS_FAILURE;
    ASM_LOG_ERROR_0("SYSTEMITC_API_Term failed");
  }

  status = ASM_MEMMAN_TermAsmMemoryPool();
  if (!(SYSTEM_STATUS_IS_OK(status)))
  {
    status = ASM_COMMON_STATUS_FAILURE;
    ASM_LOG_ERROR_0("Failed to free ASM memory pool");
  }

  status = MEMMAN_API_Term();
  if (!(SYSTEM_STATUS_IS_OK(status)))
  {
    status = ASM_COMMON_STATUS_FAILURE;
    ASM_LOG_ERROR_0("MEMMAN_API_Term failed");
  }

  status = ASMLIB_TermDiag();
  if (!(SYSTEM_STATUS_IS_OK(status)))
  {
    status = ASM_COMMON_STATUS_FAILURE;
    ASM_LOG_ERROR_0("ASMLIB_TermDiag failed");
  }

  ASM_LOG_FN_EXIT(status);
  return status;
}
/*---------------------------------------------------------------------------*/

SYSTEM_STATUS ASM_SendMessage(ASM_EVENT_TYPE eType,
							  const void* pData,
							  uint32_t nDataLength)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_SendMessage");
	ASM_LOG_FN_ENTRY();

	status = SYSTEMITC_API_PostEvent(ASM_ITC_GetMainQueueHandle(),
		(uint32_t)eType, pData,nDataLength);

	ASM_LOG_FN_EXIT(status);
	return status;
}

