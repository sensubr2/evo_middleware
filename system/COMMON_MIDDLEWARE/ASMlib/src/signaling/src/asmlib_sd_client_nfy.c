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

/** @addtogroup sd_client sd_client
 * @{
 */
/**
 *
 * @file   sd_client.c
 * @author Keren Tal
 * @date   Sun Dec 14 14:48:23 2008
 *
 * @brief Client thread. Handles the callbacks to clients to raise 
 *        signaling data.
 *
 */
/*****************************************************************************\
 \Include files
 \*****************************************************************************/
/* system include files */
#include <string.h>
#include <sys/select.h>

/* project include files */
#include "asmlib_sd_client_nfy.h"
#include "asmlib_sd_os_port.h"
#include "asm_debug.h"
#include "asmlib_sd_initerm.h"
#include "asmlib_sd_common.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

typedef struct _CLIENT_RAISE_EVENT_DATA
{
    ASMLIB_SD_EVENT                *p_sd_event;
    void                    *p_user_data;
} CLIENT_RAISE_EVENT_DATA;

typedef struct _CLIENT_REGISTER_DATA
{
    ASMLIB_SD_SDNFY_SignalingCallback   func;
	ASMLIB_SD_CLIENT_ID             *p_client_handle;
} CLIENT_REGISTER_DATA;

typedef struct _CLIENT_UNREGISTER_DATA
{
    ASMLIB_SD_CLIENT_ID             client_handle;
} CLIENT_UNREGISTER_DATA;

typedef struct _CLIENT_REGISTER_RASP_DATA
{
    ASMLIB_SD_SDNFY_RaspCallback   func;
	ASMLIB_SD_CLIENT_ID             *p_client_handle;
} CLIENT_REGISTER_RASP_DATA;

typedef struct _CLIENT_UNREGISTER_RASP_DATA
{
    ASMLIB_SD_CLIENT_ID             client_handle;
} CLIENT_UNREGISTER_RASP_DATA;

typedef struct _CLIENT_RAISE_RASP_EVENT_DATA
{
    void                    *p_user_data;
} CLIENT_RAISE_RASP_EVENT_DATA;

typedef struct _CLIENT_READ_DONE_DATA
{
	ASMLIB_SD_EVENT              *p_sd_event;
} CLIENT_READ_DONE_DATA;

typedef struct _CLIENT_CONTROL_MESSAGE
{
    SD_CLIENT_CONTROL_MESSAGE_TYPE tag;
    SD_CLIENT_NFY_DONE_CB          done_callback;
    union
    {
		CLIENT_RAISE_EVENT_DATA    raise_client_event;
		CLIENT_REGISTER_DATA       register_data;
		CLIENT_UNREGISTER_DATA     unregister_data;
		CLIENT_READ_DONE_DATA	   read_done;
		CLIENT_REGISTER_RASP_DATA  register_rasp_data;
		CLIENT_UNREGISTER_RASP_DATA unregister_rasp_data;
		CLIENT_RAISE_RASP_EVENT_DATA rasp_event_data;
    } data;
} CLIENT_CONTROL_MESSAGE;

typedef struct _CLIENTS_NFY_ENTRY
{
    ASMLIB_SD_CLIENT_ID              id;
	ASMLIB_SD_SDNFY_SignalingCallback   client_func;
} CLIENTS_NFY_ENTRY;

typedef struct _CLIENTS_NFY_RASP_ENTRY
{
    ASMLIB_SD_CLIENT_ID              id;
	ASMLIB_SD_SDNFY_RaspCallback		rasp_clbk_func;
} CLIENTS_NFY_RASP_ENTRY;

typedef struct _SD_RAISED_EVENT_ENTRY
{
	CLIENT_RAISE_EVENT_DATA data;
	SD_CLIENT_NFY_DONE_CB   done_callback;
    int refrenceCount;
} SD_RAISED_EVENT_ENTRY;

/*****************************************************************************\
\Constants
\*****************************************************************************/

sem_t      SdClientQSem;
sem_t     SdClientThreadSem;
static SD_QUEUE_HANDLE           SdClientQHandle;
static SYSTEMUTIL_CTX_Context		SdClientContextHandle;
static SYSTEMUTIL_THR_Thread_t		SdClientThread;

static MEMMAN_API_MemoryPoolHandle* DsdMemoryPool = NULL;
static MEMMAN_API_Allocator* DsdClientListAllocator = NULL;
static MEMMAN_API_Allocator* DsdClientRASPListAllocator = NULL;
static MEMMAN_API_Allocator* DsdRaisedEventsAllocator = NULL;
static uint32_t sd_max_clients = 0U;
static uint32_t sd_max_raised_events = 0U;

static CLIENTS_NFY_ENTRY *SdClientsList; 
static CLIENTS_NFY_RASP_ENTRY *SdClientsRASPList; 
static SD_RAISED_EVENT_ENTRY *SdRaisedEvents; 


ASM_DEFINE_LOGGING_ID


/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
static void *SdClientNfyThread(void  *p_user_data);

static SYSTEM_STATUS HandleRegisterClient(
     ASMLIB_SD_SDNFY_SignalingCallback   func,
	 ASMLIB_SD_CLIENT_ID             *p_client_handle);

static SYSTEM_STATUS HandleUnRegisterClient(
     ASMLIB_SD_CLIENT_ID              client_handle);

static SYSTEM_STATUS HandleRegisterRaspClient(
     ASMLIB_SD_SDNFY_RaspCallback   func,
	 ASMLIB_SD_CLIENT_ID             *p_client_handle);

static SYSTEM_STATUS HandleUnRegisterRaspClient(
      ASMLIB_SD_CLIENT_ID client_handle);

static void    HandleClientTerm(
     bool                    *p_is_running);

static SYSTEM_STATUS SdClientPrintSignalingEvent(
    const ASMLIB_SD_EVENT *p_sd_event);

static SD_RAISED_EVENT_ENTRY* SdcnGetRaisedEventsFreeEntry(void);


/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS SD_CLIENT_NFY_Init()
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    uint32_t  i      = 0u;
	

	DIAG_DECLARE_FUNCTION("SD_CLIENT_NFY_Init");

	ASM_LOG_LOW_REPORT_0("SD_CLIENT_NFY_Init start.");

	DsdMemoryPool = GetDsdMemoryPoolHandle();
	sd_max_clients = SD_GetMaxSdClients();
	sd_max_raised_events = SD_GetMaxEvents();
	
	DsdClientListAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(CLIENTS_NFY_ENTRY)))/* elemSize */,
		  sd_max_clients/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);

	if(DsdClientListAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	DsdClientRASPListAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(CLIENTS_NFY_RASP_ENTRY)))/* elemSize */,
		  sd_max_clients/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);

	if(DsdClientRASPListAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	DsdRaisedEventsAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_RAISED_EVENT_ENTRY)))/* elemSize */,
		sd_max_raised_events/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
	if(DsdRaisedEventsAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	SdClientsList = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdClientListAllocator);
	if(SdClientsList == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	for (i = 0u; i < sd_max_clients; i++)
    {
		SdClientsList[i].id = ASMLIB_SD_CLIENT_ID_INVALID;
    }
	SdClientsRASPList = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdClientRASPListAllocator);
	if(SdClientsRASPList == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	for (i = 0u; i < sd_max_clients; i++)
    {
		SdClientsRASPList[i].id = ASMLIB_SD_CLIENT_ID_INVALID;
    }
	
	SdRaisedEvents = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdRaisedEventsAllocator);
	if(SdRaisedEvents == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	for (i = 0u; i < sd_max_raised_events; i++)
    {
		SdRaisedEvents[i].refrenceCount = 0;
    }    

    status=SD_OS_PORT_CreateSemaphore(&SdClientQSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* lock the semaphore so that the background thread will block until the
       BgThreadMsgQhandle is valid */
	status=SD_OS_PORT_CreateSemaphore(&SdClientThreadSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring SdClientThreadSem");
	status=SD_OS_PORT_AcquireSemaphore(&SdClientThreadSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* Create the SD Reactor's thread */
    status = SD_OS_PORT_CreateThread(
	"DSD_CLIENT_NFY_THREAD",
	SdClientNfyThread,
	E_SD_OS_PORT_THREAD_TYPE_CLIENT_NFY,
	sizeof(CLIENT_CONTROL_MESSAGE),
	&SdClientQHandle,
	&SdClientContextHandle,
	&SdClientThread);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Releasing SdClientThreadSem");
    status=SD_OS_PORT_ReleaseSemaphore(&SdClientThreadSem);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* this call will block until thread is up */
    SD_INITERM_ThreadCreated("sd_client_nfy_thread");

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CLIENT_NFY_Term()
{
    SYSTEM_STATUS         status = ASM_COMMON_STATUS_OK;
    CLIENT_CONTROL_MESSAGE msg;
	void* client_thread_return;

	DIAG_DECLARE_FUNCTION("SD_CLIENT_NFY_Term");

	ASM_LOG_LOW_REPORT_0("Start.");

    msg.tag = E_SD_CLIENT_TERM_CONTROL_MESSAGE;

    status = SD_OS_PORT_SendMessage(&SdClientQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	/*join thread will callling thread in order to release memory pool*/
	status = SYSTEMUTIL_THR_Join(&SdClientThread, &client_thread_return);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	/* delete context */
	status = SYSTEMUTIL_CTX_ContextDestroy(SdClientContextHandle);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CLIENT_NFY_ReadDone(
	ASMLIB_SD_EVENT              *p_sd_event)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    CLIENT_CONTROL_MESSAGE msg;

	DIAG_DECLARE_FUNCTION("SD_CLIENT_NFY_ReadDone");

	ASM_LOG_LOW_REPORT_0("Start.");

    msg.tag = E_SD_CLIENT_READ_DONE_CONTROL_MESSAGE;
    msg.data.read_done.p_sd_event = p_sd_event;

    status = SD_OS_PORT_SendMessage(&SdClientQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

ASM_EXIT_POINT
    return status;
}
/*===========================================================================*/
SYSTEM_STATUS SD_CLIENT_NFY_Register(
     ASMLIB_SD_SDNFY_SignalingCallback   func,
     ASMLIB_SD_CLIENT_ID             *p_client_handle,
	 SD_CLIENT_NFY_DONE_CB     done_callback)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    CLIENT_CONTROL_MESSAGE msg;

	DIAG_DECLARE_FUNCTION("SD_CLIENT_NFY_Register");

	ASM_LOG_LOW_REPORT_0("Start.");

    msg.tag = E_SD_CLIENT_REGISTER_CONTROL_MESSAGE;
    
    msg.data.register_data.func = func;
	msg.data.register_data.p_client_handle = p_client_handle;

    msg.done_callback = done_callback;

    status = SD_OS_PORT_SendMessage(&SdClientQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

ASM_EXIT_POINT
    return status;
}

SYSTEM_STATUS SD_CLIENT_NFY_RegisterRaspNFy(ASMLIB_SD_SDNFY_RaspCallback   func,
											ASMLIB_SD_CLIENT_ID             *p_client_handle,
											SD_CLIENT_NFY_DONE_CB     done_callback)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    CLIENT_CONTROL_MESSAGE msg;
	
	DIAG_DECLARE_FUNCTION("SD_CLIENT_NFY_RegisterRaspNFy");
	
	ASM_LOG_LOW_REPORT_0("Start.");
	
    msg.tag = E_SD_CLIENT_REGISTER_RASP_CONTROL_MESSAGE;
    
    msg.data.register_rasp_data.func = func;
	msg.data.register_rasp_data.p_client_handle = p_client_handle;

	msg.done_callback = done_callback;
	
    status = SD_OS_PORT_SendMessage(&SdClientQHandle,
				    (void *)&msg,
					sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	ASM_EXIT_POINT
		return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CLIENT_NFY_UnRegister(
    ASMLIB_SD_CLIENT_ID          client_handle,
    SD_CLIENT_NFY_DONE_CB done_callback)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    CLIENT_CONTROL_MESSAGE msg;

	DIAG_DECLARE_FUNCTION("SD_CLIENT_NFY_UnRegister");

	ASM_LOG_LOW_REPORT_0("Start.");

    msg.tag = E_SD_CLIENT_UNREGISTER_CONTROL_MESSAGE;
    
    msg.data.unregister_data.client_handle = client_handle;

    msg.done_callback = done_callback;

    status = SD_OS_PORT_SendMessage(&SdClientQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

ASM_EXIT_POINT
    return status;
}

SYSTEM_STATUS SD_CLIENT_NFY_UnRegisterRaspNFy(ASMLIB_SD_CLIENT_ID          client_handle,
											  SD_CLIENT_NFY_DONE_CB     done_callback)
{
	   SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	   CLIENT_CONTROL_MESSAGE msg;
	   
	   DIAG_DECLARE_FUNCTION("SD_CLIENT_NFY_UnRegisterRaspNFy");
	   
	   ASM_LOG_LOW_REPORT_0("Start.");
	   
	   msg.tag = E_SD_CLIENT_UNREGISTER_RASP_CONTROL_MESSAGE;
	   
	   msg.data.unregister_rasp_data.client_handle = client_handle;

	   msg.done_callback = done_callback;
	    
	   status = SD_OS_PORT_SendMessage(&SdClientQHandle,
		   (void *)&msg,
		   sizeof(msg));
	   ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	   
	   ASM_EXIT_POINT
		   return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CLIENT_NFY_RaiseEvent(
    ASMLIB_SD_EVENT                *p_sd_event,
    void                    *p_user_data,
    SD_CLIENT_NFY_DONE_CB    done_callback)
{
    CLIENT_CONTROL_MESSAGE msg;
    SYSTEM_STATUS         status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_CLIENT_NFY_RaiseEvent");

	ASM_LOG_LOW_REPORT_0("Start.");

    msg.tag = E_SD_CLIENT_RAISE_EVENT_CONTROL_MESSAGE;
    msg.data.raise_client_event.p_sd_event = p_sd_event;
    msg.data.raise_client_event.p_user_data = p_user_data;

    msg.done_callback = done_callback;

    status = SD_OS_PORT_SendMessage(&SdClientQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

ASM_EXIT_POINT
    return status;
}

SYSTEM_STATUS SD_CLIENT_NFY_RaiseRaspEvent(void* user_data)
{
	  CLIENT_CONTROL_MESSAGE msg;
    SYSTEM_STATUS         status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_CLIENT_NFY_RaiseRaspEvent");

	ASM_LOG_LOW_REPORT_0("Start.");

    msg.tag = E_SD_CLIENT_RASP_EVENT_CONTROL_MESSAGE;

	msg.data.rasp_event_data.p_user_data = user_data;

    status = SD_OS_PORT_SendMessage(&SdClientQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

ASM_EXIT_POINT
    return status;
}

/*****************************************************************************/
/** Private Functions                                                        */
/*****************************************************************************/

/* find free entry in raised events table */
static SD_RAISED_EVENT_ENTRY* SdcnGetRaisedEventsFreeEntry(void)
{
	uint32_t i = 0u;
	SD_RAISED_EVENT_ENTRY* ret = NULL;

	DIAG_DECLARE_FUNCTION("SdcnGetRaisedEventsFreeEntry");

	for (i = 0u; i<sd_max_raised_events; i++) {
		if (SdRaisedEvents[i].refrenceCount == 0) {
			ret = &SdRaisedEvents[i];
            break;
		}
	}

	ASM_ERR_AB(ret);

	ASM_EXIT_POINT

	return ret;
}

/* find raised event entry with a given event pointer */
static SD_RAISED_EVENT_ENTRY* SdcmFindRaisedEventsEntryByEvent(const ASMLIB_SD_EVENT *p_event)
{
	uint32_t i = 0u;
	SD_RAISED_EVENT_ENTRY* ret = NULL;

	DIAG_DECLARE_FUNCTION("SdcmFindRaisedEventsEntryByEvent");

	for (i = 0u; i<sd_max_raised_events; i++) {
		if ((SdRaisedEvents[i].refrenceCount > 0) && (SdRaisedEvents[i].data.p_sd_event == p_event)) {
			ret = &SdRaisedEvents[i];
            break;
		}
	}

	/* may return NULL - the caller must check it */
	return ret;
}

/* decrement refrence count of the event. If 0 call the Session callback */
static SYSTEM_STATUS HandleReadDone(const CLIENT_READ_DONE_DATA* p_data)
{
	SD_RAISED_EVENT_ENTRY* p_entry = NULL;
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	SD_CLIENT_OUT_PARAMS   out_params;

	DIAG_DECLARE_FUNCTION("HandleReadDone");

	p_entry = SdcmFindRaisedEventsEntryByEvent(p_data->p_sd_event);
	if (p_entry) 
	{
		ASM_LOG_LOW_REPORT_2("p_event:%p, refrences before:%d", p_data->p_sd_event, p_entry->refrenceCount);

		(p_entry->refrenceCount)--;
		ASM_ERR_CHECK_RAISE((p_entry->refrenceCount >= 0),status,ASM_COMMON_STATUS_FAILURE);

		if (p_entry->refrenceCount == 0) {
		/* eventually when all read done were called call the callback when the raise
			to all clients finished */
			if (p_entry->done_callback != NULL)
			{
				out_params.tag = E_SD_CLIENT_RAISE_EVENT_CONTROL_MESSAGE;
				out_params.params.read_done.p_sd_event   = p_data->p_sd_event; 
				
				ASM_LOG_LOW_REPORT_3("Calling done: hSharedSessionHandle=%lu, event_type=%s, status=0x%x.",
					out_params.params.read_done.p_sd_event->hSharedSessionHandle,
					ASM_SESSION_EVENT_TYPE_2_STR(out_params.params.read_done.p_sd_event->signaling_data.type_flags),
					status);
				
				p_entry->done_callback(&out_params,
					p_entry->data.p_user_data,
					status);
			}
		}
	}
	else
	{
		status=SD_EVENT_ReleaseEventBuffer(p_data->p_sd_event);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	}
	
	
	
	ASM_EXIT_POINT
		
		return status;
}

/** 
 * @brief main thread's function.
 * @pre SD_CLIENT_NFY_Init
 * 
 * @param p_user_data private data
 * 
 * @return oid
 * 
 * @temporal synchronous, long 
 * @sa SD_CLIENT_NFY_Init
 */
static void *SdClientNfyThread(void  *p_user_data)
{
    bool                  is_running = true;
    CLIENT_CONTROL_MESSAGE msg;
    SD_CLIENT_OUT_PARAMS   out_params;
	ASMLIB_SD_EVENT              *p_sd_event;
	uint32_t                 i = 0u;
    SYSTEM_STATUS                status = ASM_COMMON_STATUS_OK;
	SD_RAISED_EVENT_ENTRY* p_raised_entry = NULL;
	
	DIAG_DECLARE_FUNCTION("SdClientNfyThread");

	ASM_LOG_LOW_REPORT_0("Aquiring SdClientThreadSem");
    status=SD_OS_PORT_AcquireSemaphore(&SdClientThreadSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Releasing SdClientThreadSem");
    status=SD_OS_PORT_ReleaseSemaphore(&SdClientThreadSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    /* At this point the thread id is guaranteed to be valid */

    /* This call will release the INITERM semaphore and allow the next thread
       to be created */
    SD_INITERM_ThreadIsUp("asmlib_sd_client_nfy");
	
    /* Start running the server until a server termination request is received */
    while (is_running)
    {
        ASM_LOG_HIGH_REPORT_0("Client Nfy Reading message");
		
        /* block until a request is received */
		status = SD_OS_PORT_GetMessage(
			&SdClientQHandle,
			(void *)&msg,
			sizeof(msg));
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		
		ASM_LOG_HIGH_REPORT_1("Client Nfy got message: %d", msg.tag);
		
		switch (msg.tag)
		{
		case E_SD_CLIENT_RAISE_EVENT_CONTROL_MESSAGE:
			p_sd_event = msg.data.raise_client_event.p_sd_event;
			
			/* on debug build, print the event before sending it */
			status=SdClientPrintSignalingEvent(p_sd_event);
			if(!SYSTEM_STATUS_IS_OK(status))
			{
				/* Something wrong in the event data. */
				/* Print FATAL and notify done_callback so event buffers are freed */
				ASM_LOG_FATAL_2("SdClientPrintSignalingEvent() failed for p_sd_event %p (hSharedSessionHandle=%lu)",
						p_sd_event, ((p_sd_event)?p_sd_event->hSharedSessionHandle:0));
				if (msg.done_callback != NULL)
				{
					out_params.tag = E_SD_CLIENT_RAISE_EVENT_CONTROL_MESSAGE;
					out_params.params.read_done.p_sd_event = p_sd_event;
					msg.done_callback(&out_params,
						msg.data.raise_client_event.p_user_data,
						status);
				}
			}
			else
			{
				p_raised_entry = SdcnGetRaisedEventsFreeEntry();
				p_raised_entry->data.p_sd_event = p_sd_event;
				p_raised_entry->data.p_user_data = msg.data.raise_client_event.p_user_data;
				p_raised_entry->done_callback = msg.done_callback;
				
				for (i = 0u; i < sd_max_clients; i++)
				{
					if ((SdClientsList[i].id != ASMLIB_SD_CLIENT_ID_INVALID) &&
						(SdClientsList[i].client_func != NULL))
					{
						/* for each valid client, increment the refrence count */
						(p_raised_entry->refrenceCount)++;
						
						ASM_LOG_LOW_REPORT_5("calling client: slot=%lu, id=%lu, event_type=%s, p_event=%p, status=0x%x.",
							i,
							SdClientsList[i].id,
	                        ASM_SESSION_EVENT_TYPE_2_STR(p_sd_event->signaling_data.type_flags),
							p_sd_event,
							p_sd_event->status);
						
						/* Copy signaling data into external structure */
						p_sd_event->signaling_data_to_raise.signaling_data_ext.match_counter=p_sd_event->signaling_data.match_counter;
						p_sd_event->signaling_data_to_raise.signaling_data_ext.match_id=p_sd_event->signaling_data.match_id;
						p_sd_event->signaling_data_to_raise.signaling_data_ext.event_type_mask=p_sd_event->signaling_data.type_flags;
						/* Copy splice/rules ext. data */
						if ((uint32_t)p_sd_event->signaling_data.type_flags & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)
						{
							p_sd_event->signaling_data_to_raise.signaling_data_ext.p_rules_event.payload_length = &(p_sd_event->signaling_data.p_rules_event->payload_length);
							p_sd_event->signaling_data_to_raise.signaling_data_ext.p_rules_event.rules_payload = p_sd_event->signaling_data.p_rules_event->rules_payload;
						}
						if ((uint32_t)p_sd_event->signaling_data.type_flags & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)
						{
							p_sd_event->signaling_data_to_raise.signaling_data_ext.p_splice_event.duration = &(p_sd_event->signaling_data.p_splice_event->duration_info.duration);
							p_sd_event->signaling_data_to_raise.signaling_data_ext.p_splice_event.point_type = p_sd_event->signaling_data.p_splice_event->point_type;
							p_sd_event->signaling_data_to_raise.signaling_data_ext.p_splice_event.splice_point_pts = &(p_sd_event->signaling_data.p_splice_event->splice_point_pts);
						}
						if ((uint32_t)p_sd_event->signaling_data.type_flags & (uint32_t)ASM_SESSION_EVENT_TYPE_INDEX_EVENT)
						{
							p_sd_event->signaling_data_to_raise.signaling_data_ext.p_index_event.rap_before_splice = &(p_sd_event->signaling_data.p_index_event->rap_before_splice);
							p_sd_event->signaling_data_to_raise.signaling_data_ext.p_index_event.point_type = p_sd_event->signaling_data.p_index_event->point_type;
						}
						/* pointer to the allocated sd_event.to free later */
						p_sd_event->signaling_data_to_raise.asmlib_sd_event_buffer_handle = (uint32_t*)p_sd_event; /*lint !e740 expose general data type since ASMLIB_SD_EVENT is internal */
						p_sd_event->signaling_data_to_raise.hSharedSessionHandle = p_sd_event->hSharedSessionHandle; 
						SdClientsList[i].client_func(SdClientsList[i].id,
							&(p_sd_event->signaling_data_to_raise));
					}
				}
			}
			break;
			
		case E_SD_CLIENT_RASP_EVENT_CONTROL_MESSAGE:
			
			for (i = 0u; i < sd_max_clients; i++)
			{
				if ((SdClientsRASPList[i].id != ASMLIB_SD_CLIENT_ID_INVALID) &&
					(SdClientsRASPList[i].rasp_clbk_func != NULL))
				{
					ASM_LOG_LOW_REPORT_2("Calling RASP callback func for client i=%d id=%d",i,SdClientsRASPList[i].id);
					SdClientsRASPList[i].rasp_clbk_func(SdClientsRASPList[i].id,msg.data.rasp_event_data.p_user_data);
				}
			}
			break;
			
		case E_SD_CLIENT_REGISTER_CONTROL_MESSAGE:
			status = HandleRegisterClient(
				msg.data.register_data.func,
				msg.data.register_data.p_client_handle);
			
			if (msg.done_callback != NULL) 
			{
				out_params.tag = E_SD_CLIENT_REGISTER_CONTROL_MESSAGE;
				out_params.params.register_client.p_client_handle = 
					msg.data.register_data.p_client_handle;
				msg.done_callback(&out_params,
					NULL,
					status);
			}
			break;
		case E_SD_CLIENT_REGISTER_RASP_CONTROL_MESSAGE:
			status = HandleRegisterRaspClient(
				msg.data.register_rasp_data.func,
				msg.data.register_rasp_data.p_client_handle);

			if (msg.done_callback != NULL)
			{
				out_params.tag = E_SD_CLIENT_REGISTER_RASP_CONTROL_MESSAGE;
				out_params.params.register_client.p_client_handle = 
					msg.data.register_data.p_client_handle;
				msg.done_callback(&out_params,
					NULL,
					status);
			}

			break;
			
		case E_SD_CLIENT_READ_DONE_CONTROL_MESSAGE:
			status = HandleReadDone(&(msg.data.read_done));
			if(!SYSTEM_STATUS_IS_OK(status))
			{
				/* Something wrong if this happens so log a FATAL */
				/* Note that this does happen now which is being investigated in MID-7432 */
				ASM_LOG_FATAL_1("HandleReadDone() failed for p_event %p",
								msg.data.read_done.p_sd_event);
			}
			break;
			
		case E_SD_CLIENT_UNREGISTER_CONTROL_MESSAGE:
			status = HandleUnRegisterClient(
				msg.data.unregister_data.client_handle);
			
			if (msg.done_callback != NULL)
			{
				out_params.tag = E_SD_CLIENT_UNREGISTER_CONTROL_MESSAGE;
				msg.done_callback(&out_params,
					NULL,
					status);
			}
			break;

		case E_SD_CLIENT_UNREGISTER_RASP_CONTROL_MESSAGE:
			status = HandleUnRegisterRaspClient(
				msg.data.unregister_rasp_data.client_handle);
			
			if (msg.done_callback != NULL)
			{
				out_params.tag = E_SD_CLIENT_UNREGISTER_RASP_CONTROL_MESSAGE;
				msg.done_callback(&out_params,
					NULL,
					status);
			}
			break;
			
		case E_SD_CLIENT_TERM_CONTROL_MESSAGE:
			HandleClientTerm(&is_running);
			break;
			
		case E_SD_CLIENT_CONTROL_MESSAGE_INVALID:
		case E_SD_CLIENT_CONTROL_MESSAGE_LAST:
			ASM_LOG_ERROR_0("Invalid message to task");
			break;
		}
    } /* while (is_running) */
	
	status=SD_OS_PORT_DestroyThread(&SdClientQHandle,&SdClientThread,&SdClientContextHandle);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    SD_INITERM_ThreadIsDown("asmlib_sd_client_nfy");
	
	ASM_LOG_HIGH_REPORT_0("SD Client Nfy thread down");
	
	ASM_EXIT_POINT
    return NULL;
}

/** 
 * @brief Handle registration, on sd_client_nfy thread
 * @pre SD_CLIENT_NFY_Register
 * 
 * @param func callback function
 * @param p_client_handle returned client id
 * 
 * @return ASM_COMMON_STATUS_OK upon success
 *         ASM_COMMON_STATUS_FAILURE otherwise 
 *
 * @temporal synchronous, immediate
 * @sa SD_CLIENT_NFY_Register
 */
static SYSTEM_STATUS HandleRegisterClient(
     ASMLIB_SD_SDNFY_SignalingCallback   func,
	 ASMLIB_SD_CLIENT_ID             *p_client_handle)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    uint32_t  i      = 0u;

	DIAG_DECLARE_FUNCTION("HandleRegisterClient");

	ASM_ERR_CHECK_RAISE(p_client_handle!=NULL,status,ASM_COMMON_STATUS_FAILURE);
    
    
	for (i = 0u; i < sd_max_clients; i++)
	{
		if (SdClientsList[i].id == ASMLIB_SD_CLIENT_ID_INVALID)
		{
			SdClientsList[i].id = (ASMLIB_SD_CLIENT_ID)i;
			SdClientsList[i].client_func = func;
			*p_client_handle = SdClientsList[i].id;
			break;
		}
	}
	if (*p_client_handle == ASMLIB_SD_CLIENT_ID_INVALID)
	{
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
	}

ASM_EXIT_POINT
    return status;
}

static SYSTEM_STATUS HandleRegisterRaspClient(
     ASMLIB_SD_SDNFY_RaspCallback   func,
	 ASMLIB_SD_CLIENT_ID             *p_client_handle)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    uint32_t  i      = 0u;
	
	DIAG_DECLARE_FUNCTION("HandleRegisterRaspClient");
    
	ASM_ERR_CHECK_RAISE(p_client_handle!=NULL,status,ASM_COMMON_STATUS_FAILURE);
	
	for (i = 0u; i < sd_max_clients; i++)
	{
		if (SdClientsRASPList[i].id == ASMLIB_SD_CLIENT_ID_INVALID)
		{
			SdClientsRASPList[i].id = (ASMLIB_SD_CLIENT_ID)i;
			SdClientsRASPList[i].rasp_clbk_func = func;
			*p_client_handle = SdClientsRASPList[i].id;
			break;
		}
	}
	if (*p_client_handle == ASMLIB_SD_CLIENT_ID_INVALID)
	{
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
	}
	
	ASM_EXIT_POINT
		return status;

}
/** 
 * @brief Handle unregister
 * @pre SD_CLIENT_NFY_Unregister
 * 
 * @param client_handle the client handle to remove
 * 
 * @return ASM_COMMON_STATUS_OK upon success
 *         ASM_COMMON_STATUS_FAILURE otherwise 
 *
 * @temporal synchronous, immediate
 * @sa SD_CLIENT_NFY_unregister
 */
static SYSTEM_STATUS HandleUnRegisterClient(
     ASMLIB_SD_CLIENT_ID              client_handle)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("HandleUnRegisterClient");

    if (client_handle > sd_max_clients)
    {
	ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }

    if (SdClientsList[client_handle].id == 	ASMLIB_SD_CLIENT_ID_INVALID)
    {
		/* IMC is this really an error - that in an edge case can lock up termination!!! */
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
    
    SdClientsList[client_handle].id = ASMLIB_SD_CLIENT_ID_INVALID;
    SdClientsList[client_handle].client_func = NULL;

ASM_EXIT_POINT
    return status;
}

static SYSTEM_STATUS HandleUnRegisterRaspClient(
     ASMLIB_SD_CLIENT_ID              client_handle)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("HandleUnRegisterRaspClient");
	
    if (client_handle > sd_max_clients)
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
	
    if (SdClientsRASPList[client_handle].id == 
		ASMLIB_SD_CLIENT_ID_INVALID)
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
    
    SdClientsRASPList[client_handle].id = ASMLIB_SD_CLIENT_ID_INVALID;
    SdClientsRASPList[client_handle].rasp_clbk_func = NULL;
	
	ASM_EXIT_POINT
		return status;
}

/** 
 * @brief Terminate client_nfy thread
 * @pre SD_CLIENT_NFY_Term
 * 
 * @param p_is_running thread status to be changed
 * 
 * @temporal synchronous, immediate
 * @sa SD_CLIENT_NFY_Term
 */
static void HandleClientTerm(bool *p_is_running)
{ 
    uint32_t i = 0u;
	SYSTEM_STATUS stat;

	DIAG_DECLARE_FUNCTION("HandleClientTerm");

    /* time to stop the loop, and exit this thread */
    *p_is_running = false;
	
	/* validity check */
	if((DsdMemoryPool == NULL) || (SdClientsList == NULL) || (DsdClientListAllocator == NULL)
		|| (SdRaisedEvents == NULL) || (DsdRaisedEventsAllocator==NULL))
	{
		stat = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
		ASM_ERR_OK_GO(stat);
	}
	
	/* deallocate SdClientsList */
	for (i = 0u; i < sd_max_clients; i++)
	{
		SdClientsList[i].id = ASMLIB_SD_CLIENT_ID_INVALID;
	}  
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdClientListAllocator, SdClientsList);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	SdClientsList=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdClientListAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	DsdClientListAllocator = NULL;

	/* deallocate SdClientsRASPList */
	for (i = 0u; i < sd_max_clients; i++)
	{
		SdClientsRASPList[i].id = ASMLIB_SD_CLIENT_ID_INVALID;
	}  
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdClientRASPListAllocator, SdClientsRASPList);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	SdClientsRASPList=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdClientRASPListAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	DsdClientRASPListAllocator = NULL;
	sd_max_clients = 0U;
	
	/* deallocate SdRaisedEvents */ 
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdRaisedEventsAllocator, SdRaisedEvents);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	SdRaisedEvents=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdRaisedEventsAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	DsdRaisedEventsAllocator = NULL;
	sd_max_raised_events = 0U;
	  
	DsdMemoryPool = NULL;

ASM_EXIT_POINT

    /* deallocate all common resources */
    ASM_LOG_HIGH_REPORT_0("SD Client closes SdClientQSem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_DestroySemaphore(&SdClientQSem)));
	
    return;
}

/** 
 * @brief printing an SD event
 * @pre event allocated and parsed
 * 
 * @param p_sd_event pointer to event to print
 * 
 * @return ASM_COMMON_STATUS_OK upon success
 *         ASM_COMMON_STATUS_FAILURE otherwise 
 *
 * @temporal synchronous, immediate
 */
static SYSTEM_STATUS SdClientPrintSignalingEvent(
    const ASMLIB_SD_EVENT *p_sd_event)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	uint32_t i;

	DIAG_DECLARE_FUNCTION("SdClientPrintSignalingEvent");

    if (p_sd_event == NULL)
    {
        ASM_LOG_ERROR_0("SL_TEST_FILE_PrintEvent: signaling_data is null.");
	ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
    ASM_LOG_LOW_REPORT_2("asmlib_sd_status=0x%x, hSharedSessionHandle=%lu.", 
		    p_sd_event->status, 
		    p_sd_event->hSharedSessionHandle);
 
	/* not using the MACRO in SD_COMMON since we still want to print id's */
    ASM_LOG_LOW_REPORT_5("SIGNALING_DATA: match_id=%u, type=%s, "
		    "p_splice_event=%p, p_rules_event=%p, p_index_event=%p.",
            p_sd_event->signaling_data.match_id,
			ASM_SESSION_EVENT_TYPE_2_STR(p_sd_event->signaling_data.type_flags),
		    &(p_sd_event->signaling_data.p_splice_event),
		    &(p_sd_event->signaling_data.p_rules_event),
		    &(p_sd_event->signaling_data.p_index_event));
    
    if ((uint32_t)p_sd_event->signaling_data.type_flags & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)
    {
		ASM_ERR_CHECK_RAISE((p_sd_event->signaling_data.p_splice_event != NULL),status,ASM_COMMON_STATUS_FAILURE);
        ASM_LOG_LOW_REPORT_0("SPLICE_EVENT:");
        ASM_LOG_LOW_REPORT_2("\tsplice_point_pts=[%ld, %lu]",
			SD_XI64Hi(&p_sd_event->signaling_data.p_splice_event->splice_point_pts),
			SD_XI64Low(&p_sd_event->signaling_data.p_splice_event->splice_point_pts));
        ASM_LOG_LOW_REPORT_2("\tsplice_event_id=%lu, splice_point_type=%s",
			p_sd_event->signaling_data.p_splice_event->splice_event_id,
			ASMLIB_SD_POINT_TYPE_2_STR(p_sd_event->signaling_data.p_splice_event->point_type));
		ASM_LOG_LOW_REPORT_1("\tnum_specific_ids=%lu",
			p_sd_event->signaling_data.p_splice_event->num_specific_ids);
		for (i = 0u; i < p_sd_event->signaling_data.p_splice_event->num_specific_ids; i++)
		{
			ASM_LOG_LOW_REPORT_3("\tid %lu: type=0x%x, id=%lu",
				i,
				p_sd_event->signaling_data.p_splice_event->specific_id[i].type,
				p_sd_event->signaling_data.p_splice_event->specific_id[i].id);
		}
    }
    if ((uint32_t)p_sd_event->signaling_data.type_flags & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)
    {
		ASM_ERR_CHECK_RAISE((p_sd_event->signaling_data.p_rules_event != NULL),status,ASM_COMMON_STATUS_FAILURE);
		ASM_LOG_LOW_REPORT_3("\trules: len=%lu, avail_id=%lu, version=%lu rules=[",
			p_sd_event->signaling_data.p_rules_event->payload_length,
			p_sd_event->signaling_data.p_rules_event->rules_id.avail_id,
			p_sd_event->signaling_data.p_rules_event->rules_id.version);
		ASMLIB_SD_DEBUG_PRINT_BUFFER(p_sd_event->signaling_data.p_rules_event->rules_payload, p_sd_event->signaling_data.p_rules_event->payload_length, 1024u, HIGH_REPORT)/*lint !e946 pointer arithmetics and relations inside one buffer - is allowed */
			ASM_LOG_LOW_REPORT_0("\t]"); 
    } /* splice event */
    if ((uint32_t)p_sd_event->signaling_data.type_flags & (uint32_t)ASM_SESSION_EVENT_TYPE_INDEX_EVENT)
    {
		ASM_LOG_LOW_REPORT_0("INDEX_EVENT:");
		ASM_ERR_CHECK_RAISE((p_sd_event->signaling_data.p_index_event != NULL),status,ASM_COMMON_STATUS_FAILURE);
		
		ASM_LOG_LOW_REPORT_6("\tPTS=[%ld, %lu], packet_number=[%ld, %lu], "
			"time_offset=[%ld, %lu].",
			SD_XI64Hi(&p_sd_event->signaling_data.p_index_event->rap_before_splice.pts),
			SD_XI64Low(&p_sd_event->signaling_data.p_index_event->rap_before_splice.pts),
			SD_XI64Hi(&(p_sd_event->signaling_data.p_index_event->rap_before_splice.packet_number)),
			SD_XI64Low(&(p_sd_event->signaling_data.p_index_event->rap_before_splice.packet_number)),
			SD_XI64Hi(&(p_sd_event->signaling_data.p_index_event->rap_before_splice.time_offset)),
			SD_XI64Low(&(p_sd_event->signaling_data.p_index_event->rap_before_splice.time_offset)));
		ASM_LOG_LOW_REPORT_2("\trelated splice point: id=%lu, point_type=%s ",
			p_sd_event->signaling_data.p_index_event->related_splice_id,
			ASMLIB_SD_POINT_TYPE_2_STR(p_sd_event->signaling_data.p_index_event->point_type));
	}
	ASM_EXIT_POINT
		return status;
}

/** @} end addtogroup sd_client_nfy
 */
