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
 
/** @addtogroup sd_reactor sd_reactor
 * @{
 */
/**
 * 
 * @file   sd_reactor.c
 * @author Keren Tal
 * @date   Wed Dec 10 11:49:58 2008
 * 
 * @brief  SD_REACTOR thread's main function
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    
#include <string.h>

/* project include files */						    
#include "asmlib_sd_common.h"
#include "asmlib_sd_reactor.h"
#include "asmlib_sd_os_port.h"
#include "asm_debug.h"
#include "asmlib_sd_initerm.h"


/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
typedef enum _SD_REACTOR_CONTROL_MESSAGE_TYPE
{ 
    E_SD_REACTOR_CONTROL_MESSAGE_INVALID,
    E_SD_REACTOR_CALL_NOW_CONTROL_MESSAGE,
    E_SD_REACTOR_TERM_CONTROL_MESSAGE,
    E_SD_REACTOR_CONTROL_MESSAGE_LAST
} SD_REACTOR_CONTROL_MESSAGE_TYPE;

#define SD_REACTOR_MAX_ARG_SIZE 64u

typedef struct _REACTOR_CALL_NOW_DATA
{
    SD_REACTOR_NFY_FUNC   notify_func;
    void                 *p_user_data;
    char                  p_arg[SD_REACTOR_MAX_ARG_SIZE];
    uint32_t          arg_size;
} REACTOR_CALL_NOW_DATA;

typedef struct _REACTOR_CONTROL_MESSAGE
{
    SD_REACTOR_CONTROL_MESSAGE_TYPE tag;
    union
    {
        REACTOR_CALL_NOW_DATA       call_now_data;
    } data;
} REACTOR_CONTROL_MESSAGE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* background thread handle */
static uint32_t    BackgroundThreadID = SD_OS_PORT_ILLEGAL_THREAD_HANDLE;

/* semaphore used to protect the writings to pipes */
sem_t      SdReactorThreadSem;
sem_t     SdReactorQSem;

static SD_QUEUE_HANDLE    SdReactorQHandle;
static SYSTEMUTIL_CTX_Context		SdReactorContextHandle;
static SYSTEMUTIL_THR_Thread_t		SdReactorThreadT;

ASM_DEFINE_LOGGING_ID

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
static void *SdReactorThread( void  *p_user_data);
static void  HandleTerm( bool *p_is_running);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS SD_REACTOR_Init()
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_REACTOR_Init");

    status = SD_OS_PORT_CreateSemaphore(&SdReactorQSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* lock the semaphore so that the background thread will block until the
       BgThreadMsgQhandle is valid */
	status = SD_OS_PORT_CreateSemaphore(&SdReactorThreadSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring SdReactorThreadSem");
	status = SD_OS_PORT_AcquireSemaphore(&SdReactorThreadSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* Create the SD Reactor's thread */
    status = SD_OS_PORT_CreateThread(
	"DSD_REACTOR_THREAD",
	SdReactorThread,
	E_SD_OS_PORT_THREAD_TYPE_REACTOR,
	sizeof(REACTOR_CONTROL_MESSAGE),
	&SdReactorQHandle,
	&SdReactorContextHandle,
	&SdReactorThreadT);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	ASM_LOG_LOW_REPORT_0("Releasing SdReactorThreadSem");
    status = SD_OS_PORT_ReleaseSemaphore(&SdReactorThreadSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* this call will block until thread is up */
    SD_INITERM_ThreadCreated("sd_reactor_thread");

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_REACTOR_Term()
{
	SYSTEM_STATUS         status = ASM_COMMON_STATUS_OK;
    REACTOR_CONTROL_MESSAGE msg;
	void* reactor_thread_return;

	DIAG_DECLARE_FUNCTION("SD_REACTOR_Term");

    /* we should not be calling this function from the event manager context 
       in order to avoid deadlock problems */
    if (SD_OS_PORT_GetThreadID() == BackgroundThreadID)
    {
		ASM_LOG_ERROR_0("cannot call term from sd reactor thread context");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }

    msg.tag = E_SD_REACTOR_TERM_CONTROL_MESSAGE;
    
    status = SD_OS_PORT_SendMessage(&SdReactorQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	status = SYSTEMUTIL_THR_Join(&SdReactorThreadT, &reactor_thread_return);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	/* delete context */
	status = SYSTEMUTIL_CTX_ContextDestroy(SdReactorContextHandle);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));


 
ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_REACTOR_CallMeNow(
      SD_REACTOR_NFY_FUNC nfy_func,
      void               *p_user_data,
      const SD_REQUEST               *p_arg,
      uint32_t        arg_size)
{
	REACTOR_CONTROL_MESSAGE msg;
    SYSTEM_STATUS         status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_REACTOR_CallMeNow");

    ASM_LOG_HIGH_REPORT_2("thread_id=%d, arg_size=%u\n",
		    SD_OS_PORT_GetThreadID(), arg_size);

    /* we should not be calling this function from the event manager */
    if (SD_OS_PORT_GetThreadID() == BackgroundThreadID)
    {
		ASM_LOG_WARNING_0( "this should not be called from "
			   "the sd reactor thread!");
    }

    msg.tag = E_SD_REACTOR_CALL_NOW_CONTROL_MESSAGE;
    msg.data.call_now_data.notify_func = nfy_func;
    msg.data.call_now_data.p_user_data = p_user_data;
    if (arg_size > 0u)
    {
		if (arg_size > SD_REACTOR_MAX_ARG_SIZE)
		{
			ASM_LOG_ERROR_0("too big args size");
			ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		}
		memcpy(msg.data.call_now_data.p_arg, p_arg, (size_t)arg_size);
    }
    msg.data.call_now_data.arg_size    = arg_size;
    
    status = SD_OS_PORT_SendMessage(&SdReactorQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    
ASM_EXIT_POINT    
    return status;
}

/*===========================================================================*/
void SD_REACTOR_AmIReactor(
     bool *p_is_reactor)
{
	*p_is_reactor = (SD_OS_PORT_GetThreadID() == BackgroundThreadID) ? true : false;
}


/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
/** 
 * @brief SD_REACTOR main function
 * @pre SD_REACTOR_Init
 * 
 * @param p_user_data private data
 * 
 * @return void
 * 
 * @temporal synchronous, long 
 * @sa SD_REACTOR_CallMeNow
 */
static void *SdReactorThread( void  *p_user_data)
{
    bool               is_running = true;
    SYSTEM_STATUS             status = ASM_COMMON_STATUS_OK;
    REACTOR_CONTROL_MESSAGE     msg;
    SD_REACTOR_NFY_DATA data;

	DIAG_DECLARE_FUNCTION("SdReactorThread");
	
	ASM_LOG_LOW_REPORT_0("Aquiring SdReactorThreadSem");
    status=SD_OS_PORT_AcquireSemaphore(&SdReactorThreadSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Releasing SdReactorThreadSem");
    status=SD_OS_PORT_ReleaseSemaphore(&SdReactorThreadSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    /* At this point the thread id is guaranteed to be valid */
	
    BackgroundThreadID = SD_OS_PORT_GetThreadID();
	
    ASM_LOG_LOW_REPORT_1("thread id=%d", 
		BackgroundThreadID);
	
		/* This call will release the INITERM semaphore and allow the next thread
	to be created */
    SD_INITERM_ThreadIsUp("asmlib_sd_reactor");
    
    /* Start running the server until a server termination request is received */
    while (is_running)
    {
        ASM_LOG_HIGH_REPORT_0("Reactor Reading message");
		
        /* block until a request is received */
		status = SD_OS_PORT_GetMessage(
			&SdReactorQHandle,
			(void *)&msg,
			sizeof(msg));
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		
        ASM_LOG_HIGH_REPORT_1("Reactor got message: %d", msg.tag);
		
		switch (msg.tag)
		{
		case E_SD_REACTOR_CALL_NOW_CONTROL_MESSAGE:
			
			data.type = E_SD_REACTOR_NFY_TYPE_NFY_REQUESTED;
			data.data.nfy_requested_data.p_user_data = 
				msg.data.call_now_data.p_user_data;
			data.data.nfy_requested_data.p_arg = 
				msg.data.call_now_data.p_arg;
			data.data.nfy_requested_data.arg_size = 
				msg.data.call_now_data.arg_size;
			
			/* Call the client */
			msg.data.call_now_data.notify_func(data);
			break;
			
		case E_SD_REACTOR_TERM_CONTROL_MESSAGE:
			HandleTerm(&is_running);
			break;
			
		case E_SD_REACTOR_CONTROL_MESSAGE_INVALID:
		case E_SD_REACTOR_CONTROL_MESSAGE_LAST:
			ASM_LOG_ERROR_0("Invalid message to task");
			ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		}
    } /* while (is_running) */
	status=SD_OS_PORT_DestroyThread(&SdReactorQHandle,
		&SdReactorThreadT,
		&SdReactorContextHandle);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    SD_INITERM_ThreadIsDown("asmlib_sd_reactor");
	
	ASM_EXIT_POINT
	
    ASM_LOG_HIGH_REPORT_0("SD Reactor thread down");
	
    return NULL;
}

/** 
 * @brief Terminate the thread
 * @pre SD_REACTOR_Term
 * 
 * @param p_is_running status of the thread to be changed
 * 
 * @temporal synchronous, immediate
 * @sa SD_INITERM, SD_REACTOR_Term
 */
static void HandleTerm(bool *p_is_running)
{
    DIAG_DECLARE_FUNCTION("HandleTerm");

    /* time to stop the loop, and exit this thread */
    *p_is_running = false;

    /* deallocate all common resources */
    ASM_LOG_HIGH_REPORT_0("SD Reactor closes SdReactorQSem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_DestroySemaphore(&SdReactorQSem)));

	ASM_EXIT_POINT
	
    return;
}

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/** @} end addtogroup sd_reactor
 */












