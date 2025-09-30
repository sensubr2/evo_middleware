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
 
/** @addtogroup sd_session sd_session
* @{
*/
/**
* 
* @file   sd_shared_session.c
* @author Keren Tal
* @date   Wed Dec 10 21:49:07 2008
* 
* @brief  This module handles shared session. 
*         Shared Session is holding all the connections sessions that are related, as requested 
*         in the related session list in the SD_OpenConnection API. 
*         The shared session holds the information of all reported data on the related
*         sessions.
* 
* <b>Module's FSM:</b> 
* 
*  \htmlonly <a href="../../low_level_design/session.mdl"> Link to FSM diagram </a> \endhtmlonly
*/
/*****************************************************************************\
\Include files								    
\*****************************************************************************/
/* system include files */							    
#include <string.h>

/* project include files */				    
#include "asmlib_sd_shared_session.h"
#include "asmlib_sd_conn_session.h"
#include "asmlib_sd_client_nfy.h"
#include "asmlib_sd_reactor.h"
#include "asmlib_sd_matcher_port.h"
#include "asmlib_sd_inpoint_delayer.h"
#include "asmlib_session.h"
#include "asmlib_sd_os_port.h"
#include "asmlib_sd_record.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
/* session requests queue */
#define QUEUE_CAPACITY(p_this) (sizeof((p_this)->requests_q)/sizeof(SD_SHARED_SESSION_REQUEST))

/* 
Request Handler FSM events 
*/
/* User request */
typedef enum _SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT_TYPE
{
    E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_INVALID,
		E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ,
		E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE,
		E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_LAST
} SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT_TYPE;

typedef struct _SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT
{
    SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT_TYPE  type; /* type of event */
														SD_SHARED_SESSION_REQUEST                     user_request; /* user request in case
														of HANDLE_REQ event */
} SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT;

/*****************************************************************************\
\Constants
\*****************************************************************************/
static MEMMAN_API_MemoryPoolHandle* DsdMemoryPool = NULL;
static uint32_t sd_max_conn_sessions_in_shared_session=0u;

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
static SYSTEM_STATUS GetNextAvailConnSessionEntry(const SD_SHARED_SESSION     *p_this, 
											SD_CONN_SESSION **pp_conn_session, 
											uint32_t         *p_conn_session_index);

static SYSTEM_STATUS GetConnEntryByConnSession(const SD_SHARED_SESSION     *p_this, 
										 ASM_COMMON_SESSION_HANDLE asm_session_handle,
										 SD_CONN_SESSION **pp_conn_session, 
										 uint32_t         *p_conn_session_index);

static SYSTEM_STATUS GetNextConnSessionToActivate(
											const SD_SHARED_SESSION     *p_this, 
											SD_CONN_SESSION **pp_conn_session, 
											uint32_t         *p_conn_session_index);

static SYSTEM_STATUS GetNextRunningConnSession(
											const SD_SHARED_SESSION     *p_this, 
											SD_CONN_SESSION **pp_conn_session, 
											uint32_t         *p_conn_session_index);

static void ClientEventDoneCallback(
									 const SD_CLIENT_OUT_PARAMS *p_params,
									 const void                 *p_user_data,
									 SYSTEM_STATUS               status);

static void HandleRaiseEventDone(
								  SD_REACTOR_NFY_DATA nfy_data);

/* request handler fsm */
static void RequestHandlerFsm(
							   SD_SHARED_SESSION                       *p_this,
							   const SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT *p_event);

static void RequestHandlerFsm_SetState(
										SD_SHARED_SESSION                       *p_this,
										SD_SHARED_SESSION_REQ_HANDLER_FSM_STATE  new_state);

static void RequestHandlerFsm_HandleNewRequestEvent(
													 SD_SHARED_SESSION                       *p_this,
													 const SD_SHARED_SESSION_REQUEST               *p_user_request);

static void RequestHandlerFsm_HandleRequestCompletedEvent(
														   SD_SHARED_SESSION                       *p_this);

static void ExecuteRequest(
							SD_SHARED_SESSION               *p_this,
							const SD_SHARED_SESSION_REQUEST       *p_user_request);

char *SdRequestHandlerFsmEventToString(
									   SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT_TYPE event);

char *SdRequestHandlerFsmStateToString(
									   SD_SHARED_SESSION_REQ_HANDLER_FSM_STATE state);

/* FSM */
static void SessionFsm(
						SD_SHARED_SESSION           *p_this,
						const SD_SHARED_SESSION_REQUEST   *p_event);

static void SessionFsm_SetState(
								 SD_SHARED_SESSION        *p_this,
								 SD_SHARED_SESSION_STATE   new_state);

static void SessionFsm_HandleConnSessionAddEvent(
										   SD_SHARED_SESSION            *p_this,
										   const SD_SHARED_SESSION_CONN_DATA  *p_conn_session_data);

static void SessionFsm_HandleConnSessionAddedEvent(
											 SD_SHARED_SESSION                *p_this,
											 const SD_SHARED_SESSION_CONN_DONE_DATA *p_conn_session_done_data);

static void SessionFsm_HandleConnSessionRemoveEvent(
											  SD_SHARED_SESSION               *p_this,
											  const SD_SHARED_SESSION_CONN_DATA     *p_conn_session_data);

static void SessionFsm_HandleConnSessionRemovedEvent(
											   SD_SHARED_SESSION                *p_this,
											   const SD_SHARED_SESSION_CONN_DONE_DATA *p_conn_session_done_data);

static void SessionFsm_HandleRaiseClientEvent(
											   SD_SHARED_SESSION                  *p_this,
											   const SD_SHARED_SESSION_RAISE_EVENT_DATA *p_raise_event_data);

static void SessionFsm_HandleRaiseClientDoneEvent(SD_SHARED_SESSION                  *p_this,
												   const SD_SHARED_SESSION_RAISE_EVENT_DATA *p_raise_event_data);

static void SessionFsm_HandleAllocateEvent(
											SD_SHARED_SESSION                     *p_this,
											const SD_SHARED_SESSION_ALLOCATE_EVENT_DATA *p_allocate_event_data);

/* static void SessionFsm_HandleReleaseEvent( */
/*     SD_SHARED_SESSION                     *p_this, */
/*     SD_SHARED_SESSION_RELEASE_EVENT_DATA  *p_release_event_data); */

static void SessionFsm_HandleCloseSharedSession(
										   SD_SHARED_SESSION *p_this);

static SYSTEM_STATUS AllocateEventBuffer(
										   SD_SHARED_SESSION   *p_this,
										   ASM_SESSION_EVENT_TYPE event_type,
										  ASMLIB_SD_EVENT    **pp_event_buf);

static SYSTEM_STATUS ReleaseEventBuffer(
										  SD_SHARED_SESSION  *p_this,
										  const ASMLIB_SD_EVENT    *p_sd_event);

static SYSTEM_STATUS RaiseClientEvent(
									   SD_SHARED_SESSION                  *p_this,
									   const SD_SHARED_SESSION_RAISE_EVENT_DATA *p_raise_event_data);

static SYSTEM_STATUS UpdateRaisedEventsHistory(
												SD_SHARED_SESSION  *p_this,
												const ASMLIB_SD_EVENT    *p_event_buf);

char *SdSessionStateToString(
							 SD_SHARED_SESSION_STATE sd_session_state);

char *SdSessionEventTypeToString(
								 SD_SHARED_SESSION_REQUEST_TYPE sd_session_event_type);

ASM_DEFINE_LOGGING_ID

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_Init(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_Init");

	DsdMemoryPool = GetDsdMemoryPoolHandle();
	sd_max_conn_sessions_in_shared_session = SD_GetMaxAsmlibSessionsInSharedSession();
	
    /* initiate the connections list later in OpenSession()*/
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_Term(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_Term");

	DsdMemoryPool=NULL;
	sd_max_conn_sessions_in_shared_session=0u;
	
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_InitSession(
													SD_SHARED_SESSION *p_this)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_InitSession");
    
	p_this->shared_session_handle = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	p_this->DsdSharedSessionAllocator=NULL;
	p_this->DsdSharedSessionAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_CONN_SESSION)))/* elemSize */,
		  sd_max_conn_sessions_in_shared_session/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
	if(p_this->DsdSharedSessionAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	p_this->asm_session_data = MEMMAN_API_AllocElementP(DsdMemoryPool,p_this->DsdSharedSessionAllocator);
	if(p_this->asm_session_data == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
    
ASM_EXIT_POINT

	return status;
}

SYSTEM_STATUS SD_SHARED_SESSION_TermSession(SD_SHARED_SESSION *p_this)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_TermSession");
    
	p_this->shared_session_handle = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	/* validity check */
	if((DsdMemoryPool == NULL) || (p_this->asm_session_data == NULL) || (p_this->DsdSharedSessionAllocator == NULL))
	{
		stat = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
		ASM_ERR_OK_GO(stat);
	}
	/* deallocate SdEventsPool */
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool, p_this->DsdSharedSessionAllocator, p_this->asm_session_data);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	p_this->asm_session_data=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, p_this->DsdSharedSessionAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	p_this->DsdSharedSessionAllocator = NULL;
    
ASM_EXIT_POINT

	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_OpenSession(
													 SD_SHARED_SESSION      *p_this,
													 ASMLIB_SHARED_SESSION_HANDLE    shared_session_handle)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
	uint32_t i=0u;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_OpenSession");
	
    ASM_ERR_AB(shared_session_handle != ASMLIB_SHARED_SESSION_HANDLE_INVALID);
    status = ASM_COMMON_STATUS_OK;
	
    p_this->shared_session_handle = shared_session_handle;
	
    p_this->num_valid_sessions = 0u;
    p_this->active_session_index = SD_CONN_SESSION_INDEX_INVALID;
    memset(p_this->asm_session_data, 0, (size_t)(sd_max_conn_sessions_in_shared_session*sizeof(SD_CONN_SESSION))); 
	for(i=0u; i<sd_max_conn_sessions_in_shared_session; i++)
	{
		p_this->asm_session_data[i].asm_session_handle=ASM_COMMON_SESSION_HANDLE_INVALID;
	}
	
    p_this->state = SD_SHARED_SESSION_ST_OPENED;
	p_this->raised_match_counter = ASMLIB_SD_MATCH_COUNTER_INVALID;
    
    /* requests handling */
    p_this->req_handler_fsm_state = E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_IDLE;
    p_this->num_in_q = 0u;
	
	p_this->last_splice_in_point_pts = p_this->last_splice_out_point_pts = i64minus_one;
	p_this->discard_next_rasp = false;
    /* events raised */
    p_this->num_raised_events = 0u;
    p_this->splice_history_index = 0u;
    memset(p_this->raised_splice_events, 
		0, 
		(sizeof(SD_SPLICE_EVENTS_HISTORY)*SD_MAX_REPORTED_IDS_HISTORY));
    p_this->rules_history_index = 0u;
    memset(p_this->raised_rules_events, 
		0, 
		(sizeof(SD_RULES_EVENTS_HISTORY)*SD_MAX_REPORTED_IDS_HISTORY));

	status=SD_INDEX_Init(&p_this->index_generator,
		p_this);
	ASM_ERR_OK_GO(status);

    
	ASM_EXIT_POINT
    return status;
}

SYSTEM_STATUS SD_SHARED_SESSION_ChangeSessionState(
        SD_SHARED_SESSION *p_session,
        ASM_COMMON_SESSION_HANDLE asm_session_handle,
        ASMLIB_SD_ASM_SESSION_STATE eSessionState)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SD_CONN_SESSION* p_conn_session = NULL;
    SD_CONN_SESSION* p_other_conn_session = NULL;
    SD_CONN_SESSION_INDEX conn_session_index = SD_CONN_SESSION_INDEX_INVALID;
    SD_CONN_SESSION_INDEX other_conn_session_index = SD_CONN_SESSION_INDEX_INVALID;
    bool is_running=false;
    uint32_t i=0u;

    DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_ChangeSessionState");

    status = GetConnEntryByConnSession(p_session, asm_session_handle, &p_conn_session, &conn_session_index);
    if ((!SYSTEM_STATUS_IS_OK(status)) || (p_conn_session == NULL))
    {
        ASM_LOG_ERROR_1("Failed to get connection handle for asm_session_handle=%lu.",
            asm_session_handle);
        goto __ASM_EXIT_LABEL;
    }

    status = SD_CONN_SESSION_SetState(p_conn_session,eSessionState);

    /* if there is a record session and it's getting suspended, send message to record module to clean up
    current record spots */
    if (eSessionState==E_ASMLIB_SD_ASM_SESSION_STATE_SUSPENDED)
    {
        for (i=0u; i<p_session->num_valid_sessions; i++)
        {
            if ((p_session->asm_session_data[i].session_type==E_ASM_TYPES_SESSION_TYPE_RECORD) && (p_session->asm_session_data[i].asm_session_handle==asm_session_handle))
            {
                status=SD_RECORD_RecordCleanSpots(p_session->asm_session_data[i].asm_session_handle);
                ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
            }
        }
    }

    /* if we have another connection in this session,
    reconsider which one to activate */
    if (p_session->num_valid_sessions > 1u)
    {
        switch(eSessionState)
        {
            /* Running: */
            /* Find active connection. If its running status not running, deactivate it
            and activate this connection.*/
            case E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING:
                ASM_ERR_AB(p_session->active_session_index!=SD_CONN_SESSION_INDEX_INVALID);
                status=SD_CONN_SESSION_IsStateRunning(
                &(p_session->asm_session_data[p_session->active_session_index]),
                &is_running);
                ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
                if (is_running==false) 
                {
                    status=SD_CONN_SESSION_DeActivate(&(p_session->asm_session_data[p_session->active_session_index]));
                    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

                    status=SD_CONN_SESSION_Activate(p_conn_session);
                    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

                    p_session->active_session_index = conn_session_index;
                }
                break;
                /* Suspended: */
                /* Find active connection. If its running status not running, find next 
                running session. If found, deactivate active and activate running. */

            case E_ASMLIB_SD_ASM_SESSION_STATE_SUSPENDED:
                ASM_ERR_AB(p_session->active_session_index!=SD_CONN_SESSION_INDEX_INVALID);
                status=SD_CONN_SESSION_IsStateRunning(
                    &(p_session->asm_session_data[p_session->active_session_index]),
                    &is_running);
                ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
                if (is_running==false) 
                {
                    /* Find next running session */
                    status=GetNextRunningConnSession(p_session, 
                                                     &p_other_conn_session, 
                                                     &other_conn_session_index);
                    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

                    if (other_conn_session_index!=SD_CONN_SESSION_INDEX_INVALID) 
                    {
                        status=SD_CONN_SESSION_DeActivate(&(p_session->asm_session_data[p_session->active_session_index]));
                        ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

                        status=SD_CONN_SESSION_Activate(p_other_conn_session);
                        ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

                        p_session->active_session_index = other_conn_session_index;
                    }
                }
                break;
            default:
                break;
        }
    }

    ASM_EXIT_POINT

    return status;

}


/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_CloseSession(
													  SD_SHARED_SESSION            *p_this,
													  SD_REACTOR_NFY_DONE_CB done_callback)
{
    SYSTEM_STATUS                          status = ASM_COMMON_STATUS_OK;
    SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT event;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_CloseSession");
	
	status=SD_INDEX_Term(&p_this->index_generator,
		p_this);
	ASM_ERR_OK_GO(status);

    /* fire a new update params request */
    event.type = E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SD_SHARED_SESSION_EV_CLOSE_SESSION;
    event.user_request.done_callback = done_callback;
    
    RequestHandlerFsm(p_this, &event);

	ASM_EXIT_POINT

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_AddSession(
										   SD_SHARED_SESSION            *p_this,
										   ASM_COMMON_SESSION_HANDLE asm_session_handle,
										   ASM_TYPES_SESSION_TYPE  session_type,
										   SD_REACTOR_NFY_DONE_CB done_callback)
{
    SYSTEM_STATUS                          status = ASM_COMMON_STATUS_OK;
    SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT event;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_AddSession");
	
    /* validate that there is an available slot for a new 
	session */
    if (p_this->num_valid_sessions >= sd_max_conn_sessions_in_shared_session)
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
    
    /* fire a new update params request */
    event.type = E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SD_SHARED_SESSION_EV_CONN_ADD;
    event.user_request.done_callback            = done_callback;
    event.user_request.data.conn_session_data.asm_session_handle      = asm_session_handle;
    event.user_request.data.conn_session_data.asm_types_session_type = session_type;
    
    RequestHandlerFsm(p_this, &event);
	
	ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
void SD_SHARED_SESSION_SessionAdded(
											   SD_SHARED_SESSION     *p_this,
											   ASM_COMMON_SESSION_HANDLE asm_session_handle,
											   SYSTEM_STATUS         result)
{
    SD_SHARED_SESSION_REQUEST fsm_event;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_ConnectionAdded");
	
    fsm_event.type = E_SD_SHARED_SESSION_EV_CONN_ADDED;
    fsm_event.data.conn_session_done_data.asm_session_handle = asm_session_handle;
    fsm_event.data.conn_session_done_data.result = result;
	
    SessionFsm(p_this, &fsm_event);
	
    return;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_RemoveSession(
														  SD_SHARED_SESSION            *p_this,
														 ASM_COMMON_SESSION_HANDLE asm_session_handle,
														  SD_REACTOR_NFY_DONE_CB done_callback)
{
    SYSTEM_STATUS                          status = ASM_COMMON_STATUS_OK;
    SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT event;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_RemoveSession");
	
    p_this->done_callback = done_callback;
	
    /* fire a new update params request */
    event.type = E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SD_SHARED_SESSION_EV_CONN_REMOVE;
    event.user_request.done_callback        = done_callback;
    event.user_request.data.conn_session_data.asm_session_handle  = asm_session_handle;
    
    RequestHandlerFsm(p_this, &event);
	
    return status;
}

/*===========================================================================*/
void SD_SHARED_SESSION_SessionRemoved(
												 SD_SHARED_SESSION     *p_this,
												 ASM_COMMON_SESSION_HANDLE asm_session_handle,
												 SYSTEM_STATUS         result)
{
    SD_SHARED_SESSION_REQUEST fsm_event;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_SessionRemoved");
	
	if(result!=ASM_COMMON_STATUS_OK)
	{
		ASM_LOG_WARNING_1("returned result=0x%x! Setting result=0.", result);
		result = ASM_COMMON_STATUS_OK;
	}
	
    fsm_event.type = E_SD_SHARED_SESSION_EV_CONN_REMOVED;
    fsm_event.data.conn_session_done_data.asm_session_handle = asm_session_handle;
    fsm_event.data.conn_session_done_data.result = result;
	
    SessionFsm(p_this, &fsm_event);
	
    return;
}

/*===========================================================================*/
bool SD_SHARED_SESSION_IsSessionExist(
     const SD_SHARED_SESSION      *p_this,
     ASM_COMMON_SESSION_HANDLE      asm_session_handle)
{
    SD_CONN_SESSION  *p_conn_session     = NULL;
    uint32_t          conn_session_index = SD_CONN_SESSION_INDEX_INVALID;
    SYSTEM_STATUS         status     = ASM_COMMON_STATUS_FAILURE;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_IsSessionExist");
	
    ASM_JMP_GO_S(p_this->shared_session_handle != ASMLIB_SHARED_SESSION_HANDLE_INVALID);
    status = ASM_COMMON_STATUS_OK;
    
    status = GetConnEntryByConnSession(p_this, asm_session_handle, &p_conn_session, &conn_session_index);
    
    if ((SYSTEM_STATUS_IS_OK(status)) && (p_conn_session != NULL))
    {
		return true;
    }
	
	ASM_EXIT_POINT
    return false;
}

/*===========================================================================*/
SD_CONN_SESSION *SD_SHARED_SESSION_GetSessionByConnSession(
															   const SD_SHARED_SESSION      *p_this,
															   ASM_COMMON_SESSION_HANDLE asm_session_handle)
{
    SD_CONN_SESSION *p_conn_session = NULL;
    SD_CONN_SESSION_INDEX  conn_session_index;
    SYSTEM_STATUS        status     = ASM_COMMON_STATUS_FAILURE;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_GetSessionByConnSession");
	
    ASM_ERR_AB(p_this->shared_session_handle != ASMLIB_SHARED_SESSION_HANDLE_INVALID);
    status = ASM_COMMON_STATUS_OK;
	
    status = GetConnEntryByConnSession(p_this, asm_session_handle, &p_conn_session, &conn_session_index);
    if ((SYSTEM_STATUS_IS_OK(status)) && (p_conn_session == NULL))
    {
		ASM_LOG_ERROR_1("Failed to get connection handle for asm_session_handle=%lu.",
			asm_session_handle);
    }
	
	ASM_EXIT_POINT
    return p_conn_session;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_GetNumConnSessions( const SD_SHARED_SESSION *p_this,
													uint32_t     *p_num_sessions)
{
    SYSTEM_STATUS         status     = ASM_COMMON_STATUS_FAILURE;
    
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_GetNumConnSessions");
	
    *p_num_sessions = 0u;
    ASM_ERR_AB(p_this->shared_session_handle != ASMLIB_SHARED_SESSION_HANDLE_INVALID);
	
    *p_num_sessions = p_this->num_valid_sessions;
    status = ASM_COMMON_STATUS_OK;
	
	ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_IsSpliceEventIdReported(
																 const SD_SHARED_SESSION         *p_this,
																 ASMLIB_SD_SPLICE_EVENT_ID  event_id,
																 ASMLIB_SD_POINT_TYPE      splice_type,
																bool              *p_is_raised)
{
    uint32_t  i = 0u;
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_IsSpliceEventIdReported");
	
    *p_is_raised = false;
	
    ASM_ERR_AB(event_id != ASMLIB_SD_SPLICE_EVENT_ID_INVALID);
    ASM_ERR_AB((splice_type != E_ASMLIB_SD_POINT_INVALID) && 
		((splice_type != E_ASMLIB_SD_POINT_LAST)));
    status = ASM_COMMON_STATUS_OK;
		
    for (i = 0u; i < SD_MAX_REPORTED_IDS_HISTORY; i++)
    {
		if ((p_this->raised_splice_events[i].is_valid == true) && 
			(p_this->raised_splice_events[i].id == event_id) &&
			((uint32_t)p_this->raised_splice_events[i].type & (uint32_t)splice_type))
		{
			*p_is_raised = true;
			break;
		}
    }
	
    ASM_LOG_HIGH_REPORT_3("splice id=%lu, type=%s, is_raised=%d.",
		event_id,
		ASMLIB_SD_POINT_TYPE_2_STR(splice_type),
		*p_is_raised);
	ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_IsRulesEventIdReported(
															    const SD_SHARED_SESSION       *p_this,
															    ASMLIB_SD_RULES_ID       event_id,
															   bool            *p_is_raised)
{
    uint32_t  i = 0u;
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_IsRulesEventIdReported");
	
    *p_is_raised = false;
	
    for (i = 0u; i < SD_MAX_REPORTED_IDS_HISTORY; i++)
    {
		if ((p_this->raised_rules_events[i].is_valid == true) &&
			(p_this->raised_rules_events[i].id.avail_id == event_id.avail_id) &&
			(p_this->raised_rules_events[i].id.version == event_id.version))
		{
			*p_is_raised = true;
			break;
		}
    }
	
    ASM_LOG_HIGH_REPORT_3("rules id=[%lu, %lu], is_raised=%d.",
		event_id.avail_id,
		event_id.version,
		*p_is_raised);
	
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_RaiseSignalingData(
														    SD_SHARED_SESSION      *p_this,
														    ASMLIB_SD_EVENT        *p_sd_event,
														    SYSTEM_STATUS          data_status)
{
    SYSTEM_STATUS            status     = ASM_COMMON_STATUS_OK;
    SD_SHARED_SESSION_REQUEST fsm_event;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_RaiseSignalingData");
	
    /* copy the signaling data */
    fsm_event.data.raise_event_data.p_sd_event  = p_sd_event;
    fsm_event.data.raise_event_data.data_status = data_status;
	
    fsm_event.type = E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT;
    SessionFsm(p_this, &fsm_event);
	
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_GetEventBuffer(
													    SD_SHARED_SESSION      *p_this,
													    ASM_SESSION_EVENT_TYPE    event_type,
													   ASMLIB_SD_EVENT       **pp_event_buf)
{
    SYSTEM_STATUS            status     = ASM_COMMON_STATUS_OK;
    SD_SHARED_SESSION_REQUEST fsm_event;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_GetEventBuffer");
	
    fsm_event.data.allocate_event_data.pp_event_buf = pp_event_buf;
    fsm_event.data.allocate_event_data.p_status = &status;
    fsm_event.data.allocate_event_data.type = event_type;
	
    fsm_event.type = E_SD_SHARED_SESSION_EV_ALLOCATE_EVENT;
    SessionFsm(p_this, &fsm_event);
	
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_ReleaseEventBuffer(
														    SD_SHARED_SESSION      *p_this,
														    ASMLIB_SD_EVENT        *p_event_buf)
{
    SYSTEM_STATUS            status     = ASM_COMMON_STATUS_OK;
    SD_SHARED_SESSION_REQUEST fsm_event;
	
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_ReleaseEventBuffer");
	
    fsm_event.data.raise_event_data.p_sd_event  = p_event_buf;
    fsm_event.data.raise_event_data.data_status = status;
	
	/*     fsm_event.data.release_event_data.p_event_buf = p_event_buf; */
	/*     fsm_event.data.release_event_data.p_status = &status; */
	/*     fsm_event.data.release_event_data.type = event_type; */
	
    fsm_event.type = E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT_DONE;
	/*     fsm_event.type = E_SD_SHARED_SESSION_EV_RELEASE_EVENT; */
    SessionFsm(p_this, &fsm_event);
	
    return status;
}

/*****************************************************************************\
\Private Functions
\*****************************************************************************/
/** 
* @brief Callback from client thread that event raise was done
*        and the event buffer can be released
* @pre RaiseClientEvent
* 
* @param p_params callback parameters
* @param p_user_data private data
* @param status returned status
* 
* @temporal asynchronous, long
* @sa 
*/
static void ClientEventDoneCallback(
									 const SD_CLIENT_OUT_PARAMS *p_params,
									 const void                 *p_user_data,
									 SYSTEM_STATUS               status)
{
	SD_REQUEST  req;
	
	DIAG_DECLARE_FUNCTION("ClientEventDoneCallback");
	
    if (p_params->tag != E_SD_CLIENT_RAISE_EVENT_CONTROL_MESSAGE)
    {
		ASM_LOG_ERROR_0("tag unknown");
		if (SYSTEM_STATUS_IS_OK(status))
		{
			status = ASM_COMMON_STATUS_FAILURE;
		}
    }
	
    req.tag = E_SD_REQ_RAISE_EVENT_DONE;
    req.params.raise_event_done.p_sd_event = 
		p_params->params.read_done.p_sd_event;
    req.params.raise_event_done.status     = status;
    req.params.raise_event_done.p_user_data= p_user_data;
	
    /* context switch to reactor thread */
    ASM_ERR_OK_GO(SD_REACTOR_CallMeNow(HandleRaiseEventDone, NULL, &req, sizeof(req)));
	
	ASM_EXIT_POINT
	
    return;    
}

/** 
* @brief look for the next connection entry in the conns array
* 
* @param p_this pointer to current session
* @param pp_conn returned conn entry
* @param p_conn_index returened index of conn entry
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static SYSTEM_STATUS GetNextAvailConnSessionEntry(
											const SD_SHARED_SESSION     *p_this, 
											SD_CONN_SESSION **pp_conn_session, 
											uint32_t         *p_conn_session_index)
{
	SYSTEM_STATUS    status     = ASM_COMMON_STATUS_OK;
    bool      is_valid   = false;
    SD_CONN_SESSION_INDEX i = SD_CONN_SESSION_INDEX_INVALID;
	
	DIAG_DECLARE_FUNCTION("GetNextAvailConnSessionEntry");
	
    for (i = 0u; i < sd_max_conn_sessions_in_shared_session; i++)
    {
		is_valid = SD_CONN_SESSION_IsValidConn(&(p_this->asm_session_data[i]));
		
		if (is_valid == false)
		{
			*p_conn_session_index = i;
			*pp_conn_session = &(p_this->asm_session_data[i]);
			break;
		}
    }
	
    /* if not found a valid entry */
    if (is_valid == true)
    {
		status = ASM_COMMON_STATUS_FAILURE;
		*p_conn_session_index = SD_CONN_SESSION_INDEX_INVALID;
		*pp_conn_session = NULL;
    }
	
    return status;    
}

static SYSTEM_STATUS GetConnEntryByConnSession(
										 const SD_SHARED_SESSION     *p_this, 
										 ASM_COMMON_SESSION_HANDLE asm_session_handle,
										 SD_CONN_SESSION **pp_conn_session, 
										 uint32_t         *p_conn_session_index)
{
	SYSTEM_STATUS    status     = ASM_COMMON_STATUS_OK;
    bool      found      = false;
    SD_CONN_SESSION_INDEX i       = SD_CONN_SESSION_INDEX_INVALID;
	ASM_COMMON_SESSION_HANDLE curr_conn_session=ASM_COMMON_SESSION_HANDLE_INVALID;
    
	DIAG_DECLARE_FUNCTION("GetConnEntryByConnSession");
	
    for (i = 0u; i < sd_max_conn_sessions_in_shared_session; i++)
    {
		status = SD_CONN_SESSION_GetASMSessionHandle(&(p_this->asm_session_data[i]), 
			&curr_conn_session);
		if (curr_conn_session == asm_session_handle)
		{
			*p_conn_session_index = i;
			*pp_conn_session = &(p_this->asm_session_data[i]);
			found = true;
			break;
		}
    }
	
    if (found == false)
    {
		*p_conn_session_index = SD_CONN_SESSION_INDEX_INVALID;
		*pp_conn_session = NULL;
    }
	
    return status;    
}

/** 
* @brief Activates next not active session (regardless of its running status)
* @pre 
* 
* @param p_this 
* @param pp_conn 
* @param p_conn_index 
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static SYSTEM_STATUS GetNextConnSessionToActivate(
											const SD_SHARED_SESSION     *p_this, 
											SD_CONN_SESSION **pp_conn_session, 
											uint32_t         *p_conn_session_index)
{
    SYSTEM_STATUS    status     = ASM_COMMON_STATUS_OK;
    bool      is_active  = true;
	bool      is_running  = false;
    bool      is_valid  = false;
	bool	  is_found=false;
    SD_CONN_SESSION_INDEX i       = SD_CONN_SESSION_INDEX_INVALID;
	
	DIAG_DECLARE_FUNCTION("GetNextConnSessionToActivate");
	
    for (i = 0u; i < sd_max_conn_sessions_in_shared_session; i++)
    {
		status = SD_CONN_SESSION_IsActive(&(p_this->asm_session_data[i]), 
			&is_valid,
			&is_active);

		if ((SYSTEM_STATUS_IS_OK(status)) && (is_active == false) && (is_valid == true))
		{
			is_found=true;
			*p_conn_session_index = i;
			*pp_conn_session = &(p_this->asm_session_data[i]);
			/* if found running session to activate, stop here.
			otherwise continue to search in order to give higher priority
			to running sessions.*/
			status=SD_CONN_SESSION_IsStateRunning(
				&(p_this->asm_session_data[i]),
				&is_running);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			if(is_running==true)
			{
				break;
			}
		}
    }
	
	if (is_found == false)
	{
		*p_conn_session_index = SD_CONN_SESSION_INDEX_INVALID;
		*pp_conn_session = NULL;
	}
	status = ASM_COMMON_STATUS_OK;

	ASM_EXIT_POINT
    return status;    
}

static SYSTEM_STATUS GetNextRunningConnSession(
											const SD_SHARED_SESSION     *p_this, 
											SD_CONN_SESSION **pp_conn_session, 
											uint32_t         *p_conn_session_index)
{
    SYSTEM_STATUS    status     = ASM_COMMON_STATUS_OK;
	bool      is_running  = false;
    SD_CONN_SESSION_INDEX i       = SD_CONN_SESSION_INDEX_INVALID;
	
	DIAG_DECLARE_FUNCTION("GetNextRunningConnSession");
	
	*p_conn_session_index = SD_CONN_SESSION_INDEX_INVALID;
	*pp_conn_session = NULL;
    for (i = 0u; i < sd_max_conn_sessions_in_shared_session; i++)
    {
		if(p_this->asm_session_data[i].asm_session_handle != ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			status = SD_CONN_SESSION_IsStateRunning(&(p_this->asm_session_data[i]), 
				&is_running);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			if (is_running == true)
			{
				*p_conn_session_index = i;
				*pp_conn_session = &(p_this->asm_session_data[i]);
				break;
			}
		}
    }
	
	ASM_EXIT_POINT
    return status;    
}

/** 
* @brief 
* @pre 
* 
* @param p_read_device 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
void HandleRaiseEventDone(
								  SD_REACTOR_NFY_DATA nfy_data)
{
	SD_REQUEST          *p_req  = NULL;
    SD_SHARED_SESSION          *p_this = NULL;
    SD_SHARED_SESSION_REQUEST fsm_event;
	
	DIAG_DECLARE_FUNCTION("HandleRaiseEventDone");
	
    /* sanity checks */
    ASM_ERR_AB(nfy_data.type == E_SD_REACTOR_NFY_TYPE_NFY_REQUESTED);
    ASM_ERR_AB(nfy_data.data.nfy_requested_data.arg_size ==
		sizeof(SD_REQUEST));
	
    p_req = (SD_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;
    ASM_ERR_AB(p_req->tag == E_SD_REQ_RAISE_EVENT_DONE);
	
    ASM_ERR_AB(p_req->params.raise_event_done.p_sd_event->hSharedSessionHandle != 
		ASMLIB_SHARED_SESSION_HANDLE_INVALID);
	
    p_this = (SD_SHARED_SESSION *)p_req->params.raise_event_done.p_user_data;
	
    if (p_this == NULL)
    {
		ASM_LOG_HIGH_REPORT_1("Failed to get session handle. hSharedSessionHandle=%d.",
			p_req->params.raise_event_done.p_sd_event->hSharedSessionHandle);
		ASM_ERR_AB(p_this != NULL);
    }
	
    ASM_LOG_HIGH_REPORT_1("Got event done, session=%p.", p_this);
	
    fsm_event.type = E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT_DONE;
    fsm_event.data.raise_event_data.p_sd_event  = 
		p_req->params.raise_event_done.p_sd_event;
    fsm_event.data.raise_event_data.data_status = 
		p_req->params.raise_event_done.status;
    SessionFsm(p_this, &fsm_event);
	
	ASM_EXIT_POINT
    return;
}

/* User Request FSM */
static void RequestHandlerFsm(
							   SD_SHARED_SESSION                       *p_this,
							   const SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT *p_event)
{
    DIAG_DECLARE_FUNCTION("RequestHandlerFsm");
	
    /* sanity check */
    ASM_ERR_AB(
		(p_this->req_handler_fsm_state > E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_INVALID) &&
		(p_this->req_handler_fsm_state < E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_LAST));
    ASM_ERR_AB((p_event->type > E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_INVALID) &&
		(p_event->type < E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_LAST));
    
    ASM_LOG_HIGH_REPORT_2("Received event %s at state %s", 
		SdRequestHandlerFsmEventToString(p_event->type),
		SdRequestHandlerFsmStateToString(p_this->req_handler_fsm_state));
	
    /* call the event handler */
    switch (p_event->type)
    {
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ:
		RequestHandlerFsm_HandleNewRequestEvent(
			p_this,
			&p_event->user_request);
		break;
		
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE:
		RequestHandlerFsm_HandleRequestCompletedEvent(p_this);
		break;
		
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_INVALID:
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_LAST:
		ASM_LOG_ERROR_0("Invalid event type");
		break;
    }

	ASM_EXIT_POINT
	
    return;
}

static void RequestHandlerFsm_SetState(
										SD_SHARED_SESSION                       *p_this,
										SD_SHARED_SESSION_REQ_HANDLER_FSM_STATE  new_state)
{
    DIAG_DECLARE_FUNCTION("RequestHandlerFsm_SetState");
	
    ASM_LOG_HIGH_REPORT_2("Changing state from %s to %s",
		SdRequestHandlerFsmStateToString(p_this->req_handler_fsm_state),
		SdRequestHandlerFsmStateToString(new_state));
	
    p_this->req_handler_fsm_state = new_state;
    return;
}

static void RequestHandlerFsm_HandleNewRequestEvent(
													 SD_SHARED_SESSION                       *p_this,
													 const SD_SHARED_SESSION_REQUEST               *p_user_request)
{
    uint32_t next_slot_in_q;
	
	DIAG_DECLARE_FUNCTION("RequestHandlerFsm_HandleNewRequestEvent");
	
    switch (p_this->req_handler_fsm_state)
    {
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_IDLE:    
		
		/* change state */
		RequestHandlerFsm_SetState(p_this, 
			E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ);
		/* execute request */
		ExecuteRequest(p_this, p_user_request);
		break;
		
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
		if (p_this->num_in_q == QUEUE_CAPACITY(p_this))
		{
			ASM_LOG_ERROR_0("Session queue is full - dropping request");
			ASM_ERR_AB(p_this->num_in_q!=QUEUE_CAPACITY(p_this));
		}
		else
		{
			/* add request to queue */
			next_slot_in_q = 
				(p_this->first_in_q + p_this->num_in_q) % ((uint32_t)QUEUE_CAPACITY(p_this));
			p_this->requests_q[next_slot_in_q] = *p_user_request;
			++p_this->num_in_q;
		}
		
		/* Move to next queued state in case we haven't already */
		RequestHandlerFsm_SetState(p_this, 
			E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED);    
		break;
		
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_INVALID:
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_LAST:
		ASM_LOG_ERROR_0("Invalid state");
		break;
    }

	ASM_EXIT_POINT
	
    return;
}

static void RequestHandlerFsm_HandleRequestCompletedEvent(
														   SD_SHARED_SESSION                       *p_this)
{   
    SD_SHARED_SESSION_REQUEST *p_next_request;
	
	DIAG_DECLARE_FUNCTION("RequestHandlerFsm_HandleRequestCompletedEvent");
	
    switch (p_this->req_handler_fsm_state)
    {
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_IDLE:
		/* unexpected  */
		ASM_LOG_ERROR_0("This event is not exepcted at idle state");
		ASM_ERR_AB(p_this->req_handler_fsm_state!=E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_IDLE);
		break;
		
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ:
		/* move to idle */
		ASM_ERR_AB(p_this->num_in_q == 0u);
		RequestHandlerFsm_SetState(p_this, E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_IDLE);
		break;
		
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
		/* pop the next request from queue */
		ASM_ERR_AB(p_this->num_in_q > 0u);
		
		/* pop the next request */
		p_next_request = &p_this->requests_q[p_this->first_in_q];
		--p_this->num_in_q;
		++p_this->first_in_q;
		if (p_this->first_in_q == QUEUE_CAPACITY(p_this))
		{
			p_this->first_in_q = 0u;
		}
		
		/* if this was the last request in queue - change state */
		if (p_this->num_in_q == 0u)
		{
			RequestHandlerFsm_SetState(
				p_this, 
				E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ);
		}
		
		/* execute the request */
		ExecuteRequest(p_this, p_next_request);
		break;
		
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_INVALID:
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_LAST:
		ASM_LOG_ERROR_0("Invalid state");
		ASM_ERR_AB(p_this->req_handler_fsm_state!=E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_LAST);
		break;
    }    

	ASM_EXIT_POINT

    return;
}

static void ExecuteRequest(
							SD_SHARED_SESSION               *p_this,
							const SD_SHARED_SESSION_REQUEST       *p_user_request)
{
	int zero=0;

	DIAG_DECLARE_FUNCTION("ExecuteRequest");
	
    /* execute the request by sending event to the actionlist fsm */
    switch (p_user_request->type)
    {
	case E_SD_SHARED_SESSION_EV_CONN_ADD:
	case E_SD_SHARED_SESSION_EV_CONN_REMOVE:	    
	case E_SD_SHARED_SESSION_EV_CLOSE_SESSION:
		/* update the user's callback */
		p_this->done_callback = p_user_request->done_callback;
		
		/* move the request to the session FSM */
		SessionFsm(p_this, p_user_request);
		break;
		
	case E_SD_SHARED_SESSION_EV_CONN_ADDED:
	case E_SD_SHARED_SESSION_EV_CONN_REMOVED:
	case E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT:
	case E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT_DONE:
	case E_SD_SHARED_SESSION_EV_ALLOCATE_EVENT:
		/* 	case E_SD_SHARED_SESSION_EV_RELEASE_EVENT: */
		ASM_LOG_ERROR_0("Not a user request! "
			"should not be handled in this FSM");
		ASM_ERR_AB(zero);
		break;
		
	case E_SD_SHARED_SESSION_EV_INVALID:
	case E_SD_SHARED_SESSION_EV_LAST:
		ASM_LOG_ERROR_0("Invalid user request");
		ASM_ERR_AB(zero);
		break;
    }

	ASM_EXIT_POINT
	
    return;
}

char *SdRequestHandlerFsmEventToString(
									   SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT_TYPE event)
{
    switch (event)
    {
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_INVALID:
		return "E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_INVALID";
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ:
		return "E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ";
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE:
		return "E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE";
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_LAST:
		return "E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_LAST";
    }
	
    return "Event type not found";
}

char *SdRequestHandlerFsmStateToString(
									   SD_SHARED_SESSION_REQ_HANDLER_FSM_STATE state)
{
    switch (state)
    {
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_INVALID:
		return "E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_INVALID";
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_IDLE:
		return "E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_IDLE";
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ:
		return "E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ";
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
		return "E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED";
	case E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_LAST:
		return "E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_LAST";
    }
	
    return "State not found";
}

/* Session FSM */
/** 
* @brief 
* @pre 
* 
* @param p_this 
* @param p_event 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static void SessionFsm(
						SD_SHARED_SESSION           *p_this,
						const SD_SHARED_SESSION_REQUEST   *p_event)
{
   	int zero=0;

	DIAG_DECLARE_FUNCTION("SessionFsm");
	
    ASM_LOG_HIGH_REPORT_3("IN p_this=%p received event %s at state %s",
		p_this,
		SdSessionEventTypeToString(p_event->type),
		SdSessionStateToString(p_this->state));
	
    ASM_ERR_AB((p_event->type > E_SD_SHARED_SESSION_EV_INVALID) &&
		(p_event->type < E_SD_SHARED_SESSION_EV_LAST));
	
    /* dispatch the event to the event handler */
    switch (p_event->type)
    {
	case E_SD_SHARED_SESSION_EV_CONN_ADD:
		SessionFsm_HandleConnSessionAddEvent(
			p_this,
			&(p_event->data.conn_session_data));
		break;
		
	case E_SD_SHARED_SESSION_EV_CONN_ADDED:
		SessionFsm_HandleConnSessionAddedEvent(
			p_this,
			&(p_event->data.conn_session_done_data));
		break;
		
	case E_SD_SHARED_SESSION_EV_CONN_REMOVE:
		SessionFsm_HandleConnSessionRemoveEvent(
			p_this,
			&(p_event->data.conn_session_data));
		break;
		
	case E_SD_SHARED_SESSION_EV_CONN_REMOVED:
		SessionFsm_HandleConnSessionRemovedEvent(
			p_this,
			&(p_event->data.conn_session_done_data));
		break;
		
	case E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT:
		SessionFsm_HandleRaiseClientEvent(
			p_this,
			&(p_event->data.raise_event_data));
		break;
		
	case E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT_DONE:
		SessionFsm_HandleRaiseClientDoneEvent(
			p_this,
			&(p_event->data.raise_event_data));
		break;
		
	case E_SD_SHARED_SESSION_EV_ALLOCATE_EVENT:
		SessionFsm_HandleAllocateEvent(
			p_this,
			&(p_event->data.allocate_event_data));
		break;
		
		/* 	case E_SD_SHARED_SESSION_EV_RELEASE_EVENT: */
		/* 	    SessionFsm_HandleReleaseEvent( */
		/* 		p_this, */
		/* 		&(p_event->data.release_event_data)); */
		/* 	    break; */
		
	case E_SD_SHARED_SESSION_EV_CLOSE_SESSION:
		SessionFsm_HandleCloseSharedSession(p_this);
		break;
		
	case E_SD_SHARED_SESSION_EV_INVALID:
	case E_SD_SHARED_SESSION_EV_LAST:
		ASM_LOG_ERROR_0("Illegal event");
		ASM_ERR_AB(zero);
		break;
    }

	ASM_EXIT_POINT
			
    return;
}

/** 
* @brief 
* @pre 
* 
* @param p_this 
* @param new_state 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static void SessionFsm_SetState(
								 SD_SHARED_SESSION        *p_this,
								 SD_SHARED_SESSION_STATE   new_state)
{
    DIAG_DECLARE_FUNCTION("SessionFsm_SetState");
	
	ASM_LOG_HIGH_REPORT_3("p_this=%p. Changing state in session fsm from %s to %s",
		p_this,
		SdSessionStateToString(p_this->state),
		SdSessionStateToString(new_state));
	
    p_this->state = new_state;
	
    return;
}

/** 
* @brief 
* @pre 
* 
* @param p_this 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static void SessionFsm_HandleConnSessionAddEvent(
										   SD_SHARED_SESSION               *p_this,
										   const SD_SHARED_SESSION_CONN_DATA     *p_conn_session_data)
{
    SYSTEM_STATUS         status     = ASM_COMMON_STATUS_OK;
    SD_CONN_SESSION  *p_conn_session     = NULL;
    uint32_t          conn_session_index = SD_CONN_SESSION_INDEX_INVALID;
    SD_REACTOR_OUT_PARAMS            out_params;
    SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT event;

	DIAG_DECLARE_FUNCTION("SessionFsm_HandleConnSessionAddEvent");
	
    ASM_LOG_HIGH_REPORT_1("IN p_this=%p", p_this);
	ASM_LOG_LOW_REPORT_2("Start.num_valid_sessions=%d state=%d", 
		p_this->num_valid_sessions,p_this->state);
	
    ASM_ERR_AB((p_this->state > SD_SHARED_SESSION_ST_UNDEF) &&
		(p_this->state < SD_SHARED_SESSION_ST_LAST));
    
    switch (p_this->state)
    {
	case SD_SHARED_SESSION_ST_OPENED:
	case SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA:
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED:
	/* get pointer to free connection entry. 
	this call doesn't allocate it. Only the SD_CONN_SESSION_Open is
	       allocating the entry */
		status = GetNextAvailConnSessionEntry(p_this, &p_conn_session, &conn_session_index);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		
		if ((p_conn_session == NULL) || (conn_session_index == SD_CONN_SESSION_INDEX_INVALID))
		{
			ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		}
		
		ASM_LOG_LOW_REPORT_1("Calling SD_CONN_SESSION_Open conn_session_index=%d",conn_session_index);
		/* open connection: open device asynchronously */
		status = SD_CONN_SESSION_Open(p_conn_session, 
			p_this, 
			p_conn_session_data->asm_session_handle, 
			p_conn_session_data->asm_types_session_type);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		ASM_LOG_LOW_REPORT_1("After SD_CONN_SESSION_Open status=x%x",status);
		/* If succeeded to open the connection session, increase the number of sessions */
		if (SYSTEM_STATUS_IS_OK(status))
		{
			p_this->num_valid_sessions++;
			ASM_LOG_LOW_REPORT_1("Adding.num_valid_sessions=%d", p_this->num_valid_sessions);
			SD_SHARED_SESSION_SessionAdded(p_this,
				p_conn_session_data->asm_session_handle,
				status);
		}
		else
		{
			ASM_LOG_ERROR_1("FAILED!!! status=0x%x",status);
		}
		
		/* handle RECORD session: 
		open session in record and index module
		1. register with RASP for Index events
		2. register with session for file
		*/
		if (p_conn_session_data->asm_types_session_type==E_ASM_TYPES_SESSION_TYPE_RECORD) 
		{
			status=SD_RECORD_RecordStart(p_this->shared_session_handle,
				p_conn_session_data->asm_session_handle);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			status=SD_INDEX_RecordStart(&p_this->index_generator,
				p_this,
				p_conn_session_data->asm_session_handle);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		}
		break;
		
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING:
	case SD_SHARED_SESSION_ST_CLOSED:
		ASM_LOG_ERROR_0("adding connection to closing session is an illegal operation");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		
	case SD_SHARED_SESSION_ST_UNDEF:
	case SD_SHARED_SESSION_ST_LAST:
		ASM_LOG_ERROR_0("event occured at illegal state");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
	
    }
	
	ASM_EXIT_POINT
	ASM_LOG_LOW_REPORT_1("End.num_valid_sessions=%d", p_this->num_valid_sessions);
    if (status != ASM_COMMON_STATUS_OK)
    {
		out_params.tag = E_SD_REQ_OPEN_SESSION;
		out_params.p_session = p_this;
		p_this->done_callback(&out_params, status);
		
		/* send req complete event */
		event.type = E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
		RequestHandlerFsm(p_this, &event);
    }
    return;
}

/** 
* @brief 
* @pre 
* 
* @param p_this 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
										   
static void SessionFsm_HandleConnSessionAddedEvent(
											 SD_SHARED_SESSION                *p_this,
											 const SD_SHARED_SESSION_CONN_DONE_DATA *p_conn_session_done_data)
{
	SYSTEM_STATUS        status = ASM_COMMON_STATUS_OK;
	SD_CONN_SESSION *p_conn_session = NULL;
	SD_CONN_SESSION_INDEX  conn_session_index = SD_CONN_SESSION_INDEX_INVALID;
	SD_REACTOR_OUT_PARAMS            out_params;
	SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT event;

	DIAG_DECLARE_FUNCTION("SessionFsm_HandleConnSessionAddedEvent");
	
	ASM_LOG_HIGH_REPORT_1("IN p_this=%p", p_this);
	ASM_LOG_LOW_REPORT_1("Start.num_valid_sessions=%d", p_this->num_valid_sessions);
	
	ASM_ERR_AB((p_this->state > SD_SHARED_SESSION_ST_UNDEF) &&
		(p_this->state < SD_SHARED_SESSION_ST_LAST));
	
		/* set the returned status from device. If device failed 
	to open the connection, return error immediately. */
	if (p_conn_session_done_data->result != ASM_COMMON_STATUS_OK)
	{
		/* remove this connection's ref count, since it failed to open */
		p_this->num_valid_sessions--;
		ASM_LOG_LOW_REPORT_2("Removing.num_valid_sessions=%d result=0x%x", 
			p_this->num_valid_sessions,p_conn_session_done_data->result);
		/* set the status returned to the user */
		status = p_conn_session_done_data->result;
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	}
	
	switch (p_this->state)
	{
	case SD_SHARED_SESSION_ST_OPENED:
		SessionFsm_SetState(p_this,
			SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA);
		
		/* if first -> activate connection */
		if (p_this->active_session_index == SD_CONN_SESSION_INDEX_INVALID)
		{
		/* 
		@note
		if the connection failed to activate, return error
		status, but do not close the connection.
		The API level might decide if the connection should
		be removed or not. 
		(also, it will be very wired if the activation fails. 
		it indicates something very wrong in the connections 
		management in session).
			*/
			status = GetConnEntryByConnSession(p_this, 
				p_conn_session_done_data->asm_session_handle, 
				&p_conn_session, 
				&conn_session_index);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			
			status = SD_CONN_SESSION_Activate(p_conn_session);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			
			p_this->active_session_index = conn_session_index;
		}
		break;
		
	case SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA:
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED:
		/* if first -> activate connection */
		if (p_this->active_session_index == SD_CONN_SESSION_INDEX_INVALID)
		{
		/* 
		@note
		if the connection failed to activate, return error
		status, but do not close the connection.
		The API level might decide if the connection should
		be removed or not. 
		(also, it will be very wired if the activation fails. 
		it indicates something very wrong in the connections 
		management in session).
			*/
			status = GetConnEntryByConnSession(p_this, 
				p_conn_session_done_data->asm_session_handle, 
				&p_conn_session, 
				&conn_session_index);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			
			status = SD_CONN_SESSION_Activate(p_conn_session);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			
			p_this->active_session_index = conn_session_index;
		}
		break;
		
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING:
	case SD_SHARED_SESSION_ST_CLOSED:
		ASM_LOG_ERROR_0("added connection to closing session "
			"is an illegal operation");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);		
	case SD_SHARED_SESSION_ST_UNDEF:
	case SD_SHARED_SESSION_ST_LAST:
		ASM_LOG_ERROR_0("event occured at illegal state");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
	}
	
	ASM_EXIT_POINT
	ASM_LOG_LOW_REPORT_1("End.num_valid_sessions=%d", p_this->num_valid_sessions);
	/* In any case, call the client's add done callback */
	out_params.tag = E_SD_REQ_OPEN_SESSION;
	out_params.p_session = p_this;
	p_this->done_callback(&out_params,
		status);
	
	/* send req complete event */
	event.type = E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	RequestHandlerFsm(p_this, &event);
	return;
}

/** 
* @brief 
* @pre 
* 
* @param p_this 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static void SessionFsm_HandleConnSessionRemoveEvent(
											  SD_SHARED_SESSION           *p_this,
											  const SD_SHARED_SESSION_CONN_DATA *p_conn_session_data)
{	
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    SD_CONN_SESSION  *p_conn_session             = NULL;
    SD_CONN_SESSION  *p_conn_session_to_activate = NULL;
    SD_CONN_SESSION_INDEX   conn_session_index         = SD_CONN_SESSION_INDEX_INVALID;
    SD_CONN_SESSION_INDEX   conn_session_to_activeate_index = SD_CONN_SESSION_INDEX_INVALID;
    bool           is_active          = true;
    bool           is_valid           = true;
	bool			is_last_conn_session=false;
    SD_REACTOR_OUT_PARAMS out_params;
    SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT event;
	ASM_COMMON_SESSION_HANDLE temp_handle = ASM_COMMON_SESSION_HANDLE_INVALID;
	
	DIAG_DECLARE_FUNCTION("SessionFsm_HandleConnSessionRemoveEvent");
	
    ASM_LOG_HIGH_REPORT_1("IN p_this=%p", p_this);
	ASM_LOG_LOW_REPORT_1("Start.num_valid_sessions=%d", p_this->num_valid_sessions);
	
    ASM_ERR_AB((p_this->state > SD_SHARED_SESSION_ST_UNDEF) &&
		(p_this->state < SD_SHARED_SESSION_ST_LAST));
    
    switch (p_this->state)
    {
	case SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA:
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED:
		/* get the conn entry in this session */
		status = GetConnEntryByConnSession(p_this, p_conn_session_data->asm_session_handle, &p_conn_session, &conn_session_index);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		
		/* check if the connection is activated, need to deactivate it
	       before close */
		status = SD_CONN_SESSION_IsActive(p_conn_session,
			&is_valid,
			&is_active);
		if(!SYSTEM_STATUS_IS_OK(status))
		{
			ASM_LOG_ERROR_1("SD_CONN_SESSION_IsActive returned status=0x%x!",status);
		}

		is_last_conn_session = (p_this->num_valid_sessions<=1u) ? true : false;
		
		if ((p_this->state==SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED) &&
			(is_last_conn_session==true)) 
		{
			ASM_LOG_WARNING_0("Trying to remove last session from a shared session when signal buffer not released!");
		}

		/* if the connection is active - deactivate it*/
		if (is_active == true)
		{
		/* if we have another connection in this session,
			activate it */
			if (p_this->num_valid_sessions > 1u)
			{
				status = GetNextConnSessionToActivate(p_this, 
					&p_conn_session_to_activate, 
					&conn_session_to_activeate_index);
				if(!SYSTEM_STATUS_IS_OK(status))
				{
					ASM_LOG_ERROR_1("GetNextConnSessionToActivate returned status=0x%x!",status);
				}
				else
				{
					if (p_conn_session_to_activate!=NULL)
					{
						status =  SD_CONN_SESSION_Activate(p_conn_session_to_activate);
						if(!SYSTEM_STATUS_IS_OK(status))
						{
							ASM_LOG_ERROR_1("SD_CONN_SESSION_Activate returned status=0x%x!",status);
						}

						p_this->active_session_index = conn_session_to_activeate_index;
					}
					else
					{
						ASM_LOG_ERROR_1("Nothing to activate: p_conn_session_to_activate=%p!",p_conn_session_to_activate);
					}
					
				}
			}
			
			status = SD_CONN_SESSION_DeActivate(p_conn_session);
			if(!SYSTEM_STATUS_IS_OK(status))
			{
				ASM_LOG_ERROR_1("SD_CONN_SESSION_DeActivate returned status=0x%x!",status);
			}
			if (p_this->num_valid_sessions == 1u)
			{
				p_this->active_session_index = SD_CONN_SESSION_INDEX_INVALID;
			}
		}
		
		/* for RECORD connections, close SD_RECORD, and notify SD_INDEX too */
		if (p_conn_session->session_type==E_ASM_TYPES_SESSION_TYPE_RECORD) 
		{
			status=SD_RECORD_RecordEnd(p_conn_session->asm_session_handle);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			status=SD_INDEX_RecordEnd(&p_this->index_generator);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		}
		/*if (p_conn_session->session_type  == E_ASM_TYPES_SESSION_TYPE_RECORD) {*/
			/*TBD-finish session with RASP*/
		/*} */
		
		/* now close the connection. this is async call */
		temp_handle = p_conn_session->asm_session_handle;
		status = SD_CONN_SESSION_Close(p_conn_session);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		
		if(SYSTEM_STATUS_IS_OK(status))
		{
			SD_SHARED_SESSION_SessionRemoved(
				p_conn_session->p_session,
				temp_handle,
				status);
		}
		
		break;
		
	case SD_SHARED_SESSION_ST_OPENED:
		ASM_LOG_ERROR_0("remove connection to opened session - "
			"there is no connection opened yet");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);		
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING:
	case SD_SHARED_SESSION_ST_CLOSED:
		ASM_LOG_ERROR_0("remove connection to closing session "
			"is an illegal operation");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		
	case SD_SHARED_SESSION_ST_UNDEF:
	case SD_SHARED_SESSION_ST_LAST:
		ASM_LOG_ERROR_0("event occured at illegal state");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
	
    }
	
	ASM_EXIT_POINT
    if (status != ASM_COMMON_STATUS_OK)
    {
		/* call the client's done callback */
		out_params.tag = E_SD_REQ_CLOSE_SESSION;
		out_params.p_session = p_this;
		p_this->done_callback(&out_params,
			status); 
		/* send req complete event */
		event.type = E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
		RequestHandlerFsm(p_this, &event);
    }
    return;
}

/** 
* @brief 
* @pre 
* 
* @param p_this 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static void SessionFsm_HandleConnSessionRemovedEvent(
											   SD_SHARED_SESSION                *p_this,
											   const SD_SHARED_SESSION_CONN_DONE_DATA *p_conn_session_done_data)
{
	SD_REACTOR_OUT_PARAMS out_params;
    SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT event;
    SYSTEM_STATUS               status = p_conn_session_done_data->result;
	
	DIAG_DECLARE_FUNCTION("SessionFsm_HandleConnSessionRemovedEvent");

    ASM_LOG_HIGH_REPORT_1("IN p_this=%p", p_this);
	ASM_LOG_LOW_REPORT_1("Start.num_valid_sessions=%d", p_this->num_valid_sessions);
	
    ASM_ERR_AB((p_this->state > SD_SHARED_SESSION_ST_UNDEF) &&
		(p_this->state < SD_SHARED_SESSION_ST_LAST));
	
    /* reduce the number of sessions. */
    /* @note even if the close failed, we have nothing to do about it
	beside assert, and still need to release the shared session/session
	entries */
    p_this->num_valid_sessions--;
	ASM_LOG_LOW_REPORT_1("Removing.num_valid_sessions=%d", p_this->num_valid_sessions);
	
    if (status != ASM_COMMON_STATUS_OK)
    {
	/* @note even if the close failed, we have nothing to do about it
	   beside assert, and still need to release the session/xconnection
		entries */
		ASM_LOG_WARNING_1("Failed to remove conn_session=%lu!", p_conn_session_done_data->asm_session_handle);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    }
	
	ASM_EXIT_POINT
	
	ASM_LOG_LOW_REPORT_1("End.num_valid_sessions=%d", p_this->num_valid_sessions);
    /* call the client's done callback */
    out_params.tag = E_SD_REQ_CLOSE_SESSION;
    out_params.p_session = p_this;
    p_this->done_callback(&out_params,
		status); 
    /* send req complete event */
    event.type = E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(p_this, &event);
	
    return;
}

/** 
* @brief 
* @pre 
* 
* @param p_this 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static void SessionFsm_HandleRaiseClientEvent(
											   SD_SHARED_SESSION                  *p_this,
											   const SD_SHARED_SESSION_RAISE_EVENT_DATA *p_raise_event_data)
{
    SYSTEM_STATUS            status = ASM_COMMON_STATUS_OK;
	/*     SD_SHARED_SESSION_REQUEST fsm_event; */
	
	DIAG_DECLARE_FUNCTION("SessionFsm_HandleRaiseClientEvent");

    ASM_LOG_HIGH_REPORT_1("IN p_this=%p", p_this);
	
    ASM_ERR_AB((p_this->state > SD_SHARED_SESSION_ST_UNDEF) &&
		(p_this->state < SD_SHARED_SESSION_ST_LAST));
    
    switch (p_this->state)
    {
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED:
		ASM_LOG_LOW_REPORT_1("Raised Event: session %p.", p_this);
		
		status = RaiseClientEvent(p_this, p_raise_event_data);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		break;
		
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING:
		/* new event arrived when session is going to close - ignoring */
		status = ASM_COMMON_STATUS_FAILURE;
		break;
		
	case SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA:
	/* another event arrived while we're handling an existing 
	       event. ERROR case. */
		ASM_LOG_ERROR_0("Cannot raise event - event is not allocated");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		
	case SD_SHARED_SESSION_ST_OPENED:
	case SD_SHARED_SESSION_ST_CLOSED:
	case SD_SHARED_SESSION_ST_UNDEF:
	case SD_SHARED_SESSION_ST_LAST:
		ASM_LOG_ERROR_1("state illegal: %s", SdSessionStateToString(p_this->state));
		ASM_LOG_ERROR_0("event occured at illegal state");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
	
	ASM_EXIT_POINT
	/*     if (status != ASM_COMMON_STATUS_OK) */
	/*     { */
	/* 	/\* send done to FSM in order to release the  */
	/* 	   event buffer (if needed) and change the state accordingly *\/ */
	/* 	fsm_event.type = E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT_DONE; */
	/* 	fsm_event.data.raise_event_data = *p_raise_event_data; */
	/* 	SessionFsm(p_this, &fsm_event); */
	/*     } */
    return;
}

/** 
* @brief 
* @pre 
* 
* @param p_this 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static void SessionFsm_HandleRaiseClientDoneEvent(
												   SD_SHARED_SESSION        *p_this,
												   const SD_SHARED_SESSION_RAISE_EVENT_DATA *p_raise_event_data)
{
    SD_REACTOR_OUT_PARAMS            out_params;
    SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT event;
	int zero=0;

	DIAG_DECLARE_FUNCTION("SessionFsm_HandleRaiseClientDoneEvent");
	
    ASM_LOG_HIGH_REPORT_1("IN p_this=%p", p_this);
	
    ASM_ERR_AB((p_this->state > SD_SHARED_SESSION_ST_UNDEF) &&
		(p_this->state < SD_SHARED_SESSION_ST_LAST));
    
    switch (p_this->state)
    {
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED:
		ASM_LOG_LOW_REPORT_1("got client done, session=%p", p_this);
		ASM_LOG_LOW_REPORT_3("Before release: SharedSession=%d p_this->num_raised_events=%d type=%s SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED", 
			p_this->shared_session_handle, p_this->num_raised_events,ASM_SESSION_EVENT_TYPE_2_STR(p_raise_event_data->p_sd_event->signaling_data.type_flags));
		ASM_ERR_OK_GO(ReleaseEventBuffer(p_this, p_raise_event_data->p_sd_event));
		ASM_LOG_LOW_REPORT_2("After release: p_this->shared_session_handle=%d, p_this->num_raised_events=%d", p_this->shared_session_handle,p_this->num_raised_events);
		if (p_this->num_raised_events == 0u)
		{
			SessionFsm_SetState(p_this,
				SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA);
		}
		break;
		
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING:
		ASM_LOG_LOW_REPORT_2("Before release: p_this->num_raised_events=%d type=%s SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING", 
			p_this->num_raised_events,ASM_SESSION_EVENT_TYPE_2_STR(p_raise_event_data->p_sd_event->signaling_data.type_flags));
		ASM_ERR_OK_GO(ReleaseEventBuffer(p_this, p_raise_event_data->p_sd_event));
		ASM_LOG_LOW_REPORT_1("After release: p_this->num_raised_events=%d", p_this->num_raised_events);
		if (p_this->num_raised_events == 0u)
		{
			SessionFsm_SetState(p_this,
				SD_SHARED_SESSION_ST_CLOSED);
			
			out_params.tag = E_SD_REQ_CLOSE_SESSION;
			out_params.p_session = p_this;
			p_this->done_callback(&out_params, ASM_COMMON_STATUS_OK);
			
			/* send req complete event */
			event.type = E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
			RequestHandlerFsm(p_this, &event);
		}
		break;
		
	case SD_SHARED_SESSION_ST_OPENED:
	case SD_SHARED_SESSION_ST_CLOSED:
	case SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA:
		ASM_LOG_ERROR_0("Not waiting to event done! illegal state");
		ASM_ERR_AB(zero);
		break;
		
	case SD_SHARED_SESSION_ST_UNDEF:
	case SD_SHARED_SESSION_ST_LAST:
		ASM_LOG_ERROR_0("event occured at illegal state");
		ASM_ERR_AB(zero);
		break;
    }
	
	ASM_EXIT_POINT
	
    return;
}

static void SessionFsm_HandleAllocateEvent(
											SD_SHARED_SESSION                     *p_this,
											const SD_SHARED_SESSION_ALLOCATE_EVENT_DATA *p_allocate_event_data)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("SessionFsm_HandleAllocateEvent");
	
    ASM_LOG_HIGH_REPORT_1("IN p_this=%p", p_this);
    
    ASM_ERR_AB((p_this->state > SD_SHARED_SESSION_ST_UNDEF) &&
		(p_this->state < SD_SHARED_SESSION_ST_LAST));
    
    switch (p_this->state)
    {
	case SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA:
		ASM_LOG_LOW_REPORT_2("Before allocate: p_this->shared_session_handle=%d p_this->num_raised_events=%d", p_this->shared_session_handle,p_this->num_raised_events);
		status = AllocateEventBuffer(p_this,
			p_allocate_event_data->type,
			p_allocate_event_data->pp_event_buf);
		ASM_LOG_LOW_REPORT_2("After allocate: p_this->shared_session_handle=%d p_this->num_raised_events=%d", p_this->shared_session_handle,p_this->num_raised_events);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		
		SessionFsm_SetState(p_this,
			SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED);
		break;
		
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED:
		ASM_LOG_LOW_REPORT_1("Before allocate: p_this->num_raised_events=%d", p_this->num_raised_events);
		status = AllocateEventBuffer(
			p_this,
			p_allocate_event_data->type,
			p_allocate_event_data->pp_event_buf);
		ASM_LOG_LOW_REPORT_1("After allocate: p_this->num_raised_events=%d", p_this->num_raised_events);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		break;
		
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING:
	case SD_SHARED_SESSION_ST_OPENED:
	case SD_SHARED_SESSION_ST_CLOSED:
		ASM_LOG_ERROR_0("Cannot receive event when session opened "
			"/ closed / waiting close "
			"connection should not be running already");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		
	case SD_SHARED_SESSION_ST_UNDEF:
	case SD_SHARED_SESSION_ST_LAST:
		ASM_LOG_ERROR_0("event occured at illegal state");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
	
	ASM_EXIT_POINT
    *(p_allocate_event_data->p_status) = status;
    
    if (status != ASM_COMMON_STATUS_OK)
    {
		*(p_allocate_event_data->pp_event_buf) = NULL;
    }
    return;
}

static void SessionFsm_HandleCloseSharedSession(
										   SD_SHARED_SESSION *p_this)
{
    SYSTEM_STATUS               status = ASM_COMMON_STATUS_OK;
    bool                 send_closed_callback = false;
    SD_REACTOR_OUT_PARAMS out_params;
    SD_SHARED_SESSION_REQ_HANDLER_FSM_EVENT event;
	
	DIAG_DECLARE_FUNCTION("SessionFsm_HandleCloseSharedSession");

    ASM_LOG_HIGH_REPORT_1("IN p_this=%p", p_this);
    
    ASM_ERR_AB((p_this->state > SD_SHARED_SESSION_ST_UNDEF) &&
		(p_this->state < SD_SHARED_SESSION_ST_LAST));
    
    switch (p_this->state)
    {
	case SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA:
	case SD_SHARED_SESSION_ST_OPENED:
        status=SD_INPOINT_DELAYER_Cancel(p_this);
		ASM_ERR_OK_GO(status);
		SessionFsm_SetState(p_this,
			SD_SHARED_SESSION_ST_CLOSED);
		send_closed_callback = true;
		break;
		
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED:
		ASM_LOG_LOW_REPORT_1("shared_session=%d Moving to SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING!", p_this->shared_session_handle);
		SessionFsm_SetState(p_this,
			SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING);
		status=SD_INPOINT_DELAYER_Cancel(p_this);
		ASM_ERR_OK_GO(status);
		
		ASM_LOG_LOW_REPORT_0("Done!");
		break;
		
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING:
		ASM_LOG_ERROR_0("Session already closing, waiting for event to be released.");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		
	case SD_SHARED_SESSION_ST_CLOSED:
		ASM_LOG_ERROR_0("session already closed!");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		
	case SD_SHARED_SESSION_ST_UNDEF:
	case SD_SHARED_SESSION_ST_LAST:
		ASM_LOG_ERROR_0("event occured at illegal state");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		
    }
	
	ASM_EXIT_POINT
    if ((status != ASM_COMMON_STATUS_OK) || (send_closed_callback == true))
    {
		out_params.tag = E_SD_REQ_CLOSE_SESSION;
		out_params.p_session = p_this;
		p_this->done_callback(&out_params, status);
		
		/* send req complete event */
		event.type = E_SD_SHARED_SESSION_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
		RequestHandlerFsm(p_this, &event);
    }
    return;
}

/** 
* @brief 
* @pre 
* 
* @param p_this 
* @param event_type 
* @param pp_event_buf 
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static SYSTEM_STATUS AllocateEventBuffer(
										   SD_SHARED_SESSION    *p_this,
										   ASM_SESSION_EVENT_TYPE  event_type,
										  ASMLIB_SD_EVENT     **pp_event_buf)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AllocateEventBuffer");

    status = SD_EVENT_AllocateEventBuffer(event_type,
		pp_event_buf);
    ASM_ERR_AB((SYSTEM_STATUS_IS_OK(status)) && (*pp_event_buf != NULL));
	
	p_this->raised_match_counter++;
	(*pp_event_buf)->signaling_data.match_counter = p_this->raised_match_counter;
    p_this->num_raised_events++;
	
    status = ASM_COMMON_STATUS_OK;
	
	ASM_EXIT_POINT
    return status;
}

/** 
* @brief 
* @pre 
* 
* @param p_this 
* @param p_sd_event 
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static SYSTEM_STATUS ReleaseEventBuffer(
										  SD_SHARED_SESSION  *p_this,
										  const ASMLIB_SD_EVENT    *p_sd_event)
{
    SYSTEM_STATUS         status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("ReleaseEventBuffer");

    if (p_this->num_raised_events == 0u)
    {
		ASM_LOG_WARNING_1("There suppose to be no allocated event! event=%p",
			p_sd_event);
		ASM_ERR_AB(p_this->num_raised_events != 0u);
    }
	
    status = SD_EVENT_ReleaseEventBuffer(p_sd_event);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    p_this->num_raised_events--;
    status = ASM_COMMON_STATUS_OK;
	
	ASM_EXIT_POINT
    return status;
}

/** 
* @brief 
* @pre 
* 
* @param p_this 
* @param p_raise_event_data 
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
static SYSTEM_STATUS RaiseClientEvent(
									   SD_SHARED_SESSION                  *p_this,
									   const SD_SHARED_SESSION_RAISE_EVENT_DATA *p_raise_event_data)
{
    SYSTEM_STATUS         status     = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("RaiseClientEvent");

	/* create the event to client */
    p_raise_event_data->p_sd_event->hSharedSessionHandle = p_this->shared_session_handle;
    p_raise_event_data->p_sd_event->status = p_raise_event_data->data_status;
	
    /* KTAL: @todo update the last raised event id - should be before raise ? */
    status = UpdateRaisedEventsHistory(
		p_this,
		p_raise_event_data->p_sd_event);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	/* set the match id in the event structure */
	status = SD_MATCHER_SetMatch(p_raise_event_data->p_sd_event);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	/* for RECORD connections, notify Index/RASP of new splice */
	/*	if (has_record == true) {TBD}*/
	
    /* The sd_caonnection is calling this function
	on the SD_Reactor thread. 
	The session should raise this info to the Client
	thread */
    status = SD_CLIENT_NFY_RaiseEvent(
		p_raise_event_data->p_sd_event,
		p_this,
		ClientEventDoneCallback);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	ASM_EXIT_POINT
    return status;
}

static SYSTEM_STATUS UpdateRaisedEventsHistory(
												SD_SHARED_SESSION  *p_this,
												const ASMLIB_SD_EVENT    *p_event_buf)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_FAILURE;
    uint32_t  i = 0u;
    bool  splice_found = false;

	DIAG_DECLARE_FUNCTION("UpdateRaisedEventsHistory");
	
    ASM_ERR_AB((p_event_buf->signaling_data.type_flags > ASM_SESSION_EVENT_TYPE_UNDEF) &&
		(p_event_buf->signaling_data.type_flags < ASM_SESSION_EVENT_TYPE_LAST));
    status = ASM_COMMON_STATUS_OK;
	
    if ((uint32_t)p_event_buf->signaling_data.type_flags & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)
    {
		for (i = 0u; i < SD_MAX_REPORTED_IDS_HISTORY; i++)
		{
			if ((p_this->raised_splice_events[i].is_valid == true) &&
				(p_this->raised_splice_events[i].id == p_event_buf->signaling_data.p_splice_event->splice_event_id))
			{
				p_this->raised_splice_events[i].type = (ASMLIB_SD_POINT_TYPE)((uint32_t)p_this->raised_splice_events[i].type | 
					(uint32_t)p_event_buf->signaling_data.p_splice_event->point_type);
				splice_found = true;
				break;
			}
		}
		
		/* if there is no such id already, allocate new entry */
		if (splice_found == false)
		{
			p_this->splice_history_index++;
			if (p_this->splice_history_index == SD_MAX_REPORTED_IDS_HISTORY)
			{
				p_this->splice_history_index = 0u;
			}
			p_this->raised_splice_events[p_this->splice_history_index].is_valid = true;
			p_this->raised_splice_events[p_this->splice_history_index].id = p_event_buf->signaling_data.p_splice_event->splice_event_id;
			p_this->raised_splice_events[p_this->splice_history_index].type = p_event_buf->signaling_data.p_splice_event->point_type;
		}
    }
	
    if ((uint32_t)p_event_buf->signaling_data.type_flags & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)
    {
		p_this->rules_history_index++;
		if (p_this->rules_history_index == SD_MAX_REPORTED_IDS_HISTORY)
		{
			p_this->rules_history_index = 0u;
		}
		p_this->raised_rules_events[p_this->rules_history_index].is_valid = true;
		p_this->raised_rules_events[p_this->rules_history_index].id = p_event_buf->signaling_data.p_rules_event->rules_id;
    }
	
	ASM_EXIT_POINT
    return status;
}

/** 
* @brief 
* @pre 
* 
* @param sd_session_state 
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
char *SdSessionStateToString(
							 SD_SHARED_SESSION_STATE sd_session_state)
{
    DIAG_DECLARE_FUNCTION("SdSessionStateToString");
	
    switch (sd_session_state)
    {
	case SD_SHARED_SESSION_ST_UNDEF:
		return "SD_SHARED_SESSION_ST_UNDEF";
	case SD_SHARED_SESSION_ST_OPENED:
		return "SD_SHARED_SESSION_ST_OPENED";
	case SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA:
		return "SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA";
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED:
		return "SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED";
	case SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING:
		return "SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING";
	case SD_SHARED_SESSION_ST_CLOSED:
		return "SD_SHARED_SESSION_ST_CLOSED";
	case SD_SHARED_SESSION_ST_LAST:
		return "SD_SHARED_SESSION_ST_LAST";
    }
	
    ASM_LOG_ERROR_0("Invalid SD_SESISON_STATE to print");
    return "Illegal SD_SESISON_STATE";
}

/** 
* @brief 
* @pre 
* 
* @param SD_SHARED_SESSION_event_type 
* 
* @return 
* 
* @temporal synchronous/asynchronous, immediate/long 
* @sa 
*/
char *SdSessionEventTypeToString(
								 SD_SHARED_SESSION_REQUEST_TYPE sd_session_event_type)
{
    DIAG_DECLARE_FUNCTION("SdSessionEventTypeToString");
	
    switch (sd_session_event_type)
    {
	case E_SD_SHARED_SESSION_EV_INVALID:
		return "E_SD_SHARED_SESSION_EV_INVALID";
	case E_SD_SHARED_SESSION_EV_CONN_ADD:
		return "E_SD_SHARED_SESSION_EV_CONN_ADD";    
	case E_SD_SHARED_SESSION_EV_CONN_ADDED:
		return "E_SD_SHARED_SESSION_EV_CONN_ADDED";    
	case E_SD_SHARED_SESSION_EV_CONN_REMOVE:
		return "E_SD_SHARED_SESSION_EV_CONN_REMOVE";    
	case E_SD_SHARED_SESSION_EV_CONN_REMOVED:
		return "E_SD_SHARED_SESSION_EV_CONN_REMOVED";    
	case E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT:
		return "E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT";    
	case E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT_DONE:
		return "E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT_DONE";    
	case E_SD_SHARED_SESSION_EV_ALLOCATE_EVENT:
		return "E_SD_SHARED_SESSION_EV_ALLOCATE_EVENT";    
		/* 	case E_SD_SHARED_SESSION_EV_RELEASE_EVENT: */
		/* 	    return "E_SD_SHARED_SESSION_EV_RELEASE_EVENT"; */
	case E_SD_SHARED_SESSION_EV_CLOSE_SESSION:
		return "E_SD_SHARED_SESSION_EV_CLOSE_SESSION";
	case E_SD_SHARED_SESSION_EV_LAST:
		return "E_SD_SHARED_SESSION_FSM_EV_LAST";
    }
	
    ASM_LOG_ERROR_0("Invalid SD_SHARED_SESSION_REQUEST_TYPE to print");
    return "Illegal SD_SHARED_SESSION_REQUEST_TYPE";
}

/** @} end addtogroup session
*/
