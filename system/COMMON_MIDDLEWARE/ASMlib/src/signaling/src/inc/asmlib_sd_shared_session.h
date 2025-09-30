/*
  ===========================================================================
  Copyright (c) NDS Limited 2006
  
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
*/

/** 
 * @addtogroup SD_SHARED_SESSION_DESCRIPTION
 * The following is the description of SD Session.
 *  @{
 *    This API defines the SD Session module.  
 *    The SD Session is handling the connections
 *
 * @author  Keren Tal
 * @version 1.0.0 
 * @date    9/11/2008
 *
*/
/** @}
 * End of group belonging
 */

#ifndef SHARED_SESSION_H
#define SHARED_SESSION_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* project include files */
#include "asmlib_sd_shared_session_list.h"
#include "asmlib_sd.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_event.h"
#include "asmlib_sd_conn_session.h"
#include "asmlib_sd_caps.h"
#include "asmlib_sd_reactor.h"
#include "asmlib_sd_index.h"
#include "memman_api.h"
#include "systemtime.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @addtogroup SD_INTERNAL_DATATYPES
 * The following typedefs and definitions belong to group SD internal datatypes
 *  @{
 */

typedef uint32_t                SD_CONN_SESSION_INDEX;
#define SD_CONN_SESSION_INDEX_INVALID 0xffffffffu
#define SD_SHARED_SESSION_INDEX_INVALID 0xffffffffu

/* request handler fsm state */
typedef enum _SD_SHARED_SESSION_REQ_HANDLER_FSM_STATE
{
    E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_INVALID,
    E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_IDLE,
    E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ,
    E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED,
    E_SD_SHARED_SESSION_REQ_HANDLER_FSM_ST_LAST
} SD_SHARED_SESSION_REQ_HANDLER_FSM_STATE;    

/**
 * @brief Session FSM states
 */
typedef enum _SD_SHARED_SESSION_STATE
{
    SD_SHARED_SESSION_ST_UNDEF = 0,              /*!< @brief Undef. Not legal state. */
    SD_SHARED_SESSION_ST_OPENED,
    SD_SHARED_SESSION_ST_WAITING_SIGNALING_DATA, /*!< @brief Initial. Waiting for event to arrive from the reader. */
    SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED, /*!< @brief Waiting for event to be released by the client. */
    SD_SHARED_SESSION_ST_WAITING_EVENT_RELEASED_CLOSE_PENDING, /*!< @brief Waiting for event to be released by the client. */
    SD_SHARED_SESSION_ST_CLOSED,
    SD_SHARED_SESSION_ST_LAST                    /*!< @brief Last. Not legal state. */
} SD_SHARED_SESSION_STATE;


typedef enum _SD_SHARED_SESSION_REQUEST_TYPE
{
    E_SD_SHARED_SESSION_EV_INVALID,
    E_SD_SHARED_SESSION_EV_CONN_ADD,
    E_SD_SHARED_SESSION_EV_CONN_ADDED,
    E_SD_SHARED_SESSION_EV_CONN_REMOVE,
    E_SD_SHARED_SESSION_EV_CONN_REMOVED,
    E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT,
    E_SD_SHARED_SESSION_EV_RAISE_CLIENT_EVENT_DONE,
    E_SD_SHARED_SESSION_EV_ALLOCATE_EVENT,
/*     E_SD_SHARED_SESSION_EV_RELEASE_EVENT, */
    E_SD_SHARED_SESSION_EV_CLOSE_SESSION,
    E_SD_SHARED_SESSION_EV_LAST
} SD_SHARED_SESSION_REQUEST_TYPE;

/* data of a single asm session in the shared session */
typedef struct _SD_SHARED_SESSION_CONN_DATA
{
	ASM_COMMON_SESSION_HANDLE asm_session_handle;
	ASM_TYPES_SESSION_TYPE   asm_types_session_type; 
} SD_SHARED_SESSION_CONN_DATA;

typedef struct _SD_SHARED_SESSION_CONN_DONE_DATA
{
    ASM_COMMON_SESSION_HANDLE asm_session_handle;
	SYSTEM_STATUS                result;
} SD_SHARED_SESSION_CONN_DONE_DATA;

typedef struct _SD_SHARED_SESSION_RAISE_EVENT_DATA
{
    ASMLIB_SD_EVENT        *p_sd_event;
    SYSTEM_STATUS          data_status;
} SD_SHARED_SESSION_RAISE_EVENT_DATA;

typedef struct _SD_SHARED_SESSION_ALLOCATE_EVENT_DATA
{
    ASMLIB_SD_EVENT       **pp_event_buf;
    ASM_SESSION_EVENT_TYPE    type;
    SYSTEM_STATUS         *p_status;
} SD_SHARED_SESSION_ALLOCATE_EVENT_DATA;

/* typedef struct _SD_SHARED_SESSION_RELEASE_EVENT_DATA */
/* { */
/*     ASMLIB_SD_EVENT        *p_event_buf; */
/*     ASM_SESSION_EVENT_TYPE    type; */
/*     SYSTEM_STATUS         *p_status; */
/* } SD_SHARED_SESSION_RELEASE_EVENT_DATA; */

typedef struct _SD_SHARED_SESSION_REQUEST
{
    SD_SHARED_SESSION_REQUEST_TYPE   type;
    SD_REACTOR_NFY_DONE_CB    done_callback;
    union
    {
	SD_SHARED_SESSION_CONN_DATA           conn_session_data;
	SD_SHARED_SESSION_CONN_DONE_DATA      conn_session_done_data;
	SD_SHARED_SESSION_RAISE_EVENT_DATA    raise_event_data;
	SD_SHARED_SESSION_ALLOCATE_EVENT_DATA allocate_event_data;
/* 	SD_SHARED_SESSION_RELEASE_EVENT_DATA  release_event_data; */
    } data;
} SD_SHARED_SESSION_REQUEST;

typedef struct _SD_SPLICE_EVENTS_HISTORY
{
    bool              is_valid;
    ASMLIB_SD_SPLICE_EVENT_ID id;
    ASMLIB_SD_POINT_TYPE     type; /* SD_SPLICE_TYPE */
} SD_SPLICE_EVENTS_HISTORY;

typedef struct _SD_RULES_EVENTS_HISTORY
{
    bool       is_valid;
    ASMLIB_SD_RULES_ID id;
} SD_RULES_EVENTS_HISTORY;

#define SD_MAX_REQUESTS_PER_SHARED_SESSION 5u
/* TBD - will be changed because we will store buffers of matches (will need to compute max history) */
#define SD_MAX_REPORTED_IDS_HISTORY 5u

/**
 * @brief Session object
 */
struct _SD_SHARED_SESSION
{
    bool            is_valid;               
	ASMLIB_SHARED_SESSION_HANDLE shared_session_handle; /*!< @brief shared session handle */
	ASMLIB_SD_MATCH_COUNTER raised_match_counter; /*!< @brief unique number increased on each new match id recieved. 
	Needed in order to delete oldest uncomplete matches. */

    /* sessions info */
	MEMMAN_API_Allocator* DsdSharedSessionAllocator;
	SD_CONN_SESSION *asm_session_data;/*!< @brief List of sessions associated with this shared session */
    uint32_t           num_valid_sessions;
    uint32_t           active_session_index;
    
    /* events info */
    uint32_t                    num_raised_events;
    uint32_t                    splice_history_index;
    SD_SPLICE_EVENTS_HISTORY  raised_splice_events[SD_MAX_REPORTED_IDS_HISTORY];
    uint32_t                    rules_history_index;
    SD_RULES_EVENTS_HISTORY   raised_rules_events[SD_MAX_REPORTED_IDS_HISTORY];

    /* FSM */
    SD_SHARED_SESSION_STATE state;                /*!< @brief session state. */
    SD_SHARED_SESSION_REQ_HANDLER_FSM_STATE req_handler_fsm_state;

    /* requests queue */
    SD_SHARED_SESSION_REQUEST     requests_q[SD_MAX_REQUESTS_PER_SHARED_SESSION]; 
    uint32_t                 num_in_q;
    uint32_t                 first_in_q;
    SD_REACTOR_NFY_DONE_CB done_callback;
	xint64_t last_splice_in_point_pts; 
	xint64_t last_splice_out_point_pts; /* needed to ensure we don't discard a splice point with the same OUT point as the previous */
	bool discard_next_rasp; /* ensure we discard the next RASP associated with a discarded splice point */
	SYSTEMTIME_TIMEDATE last_splice_systemtime; /* for detecting overlapping splice points that are really multiples of 26.5 hours (PTS wrap) apart */
	/* index */
	SD_INDEX			   index_generator;

};

/** @}
 * End of group belonging
 */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/** @addtogroup SD_INTERNAL_API
 * The following typedefs and definitions belong to group SD_INTERNAL_API
 *  @{
 */

/*===========================================================================*/
/** @brief Init the session module.
  
    @return #XSTATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_SHARED_SESSION_Init(void);

/*===========================================================================*/
/** @brief Terminate the session module.
  
    @return #XSTATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_SHARED_SESSION_Term(void);

/** 
 * @brief 
 * @pre 
 * 
 * @param p_this 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
SYSTEM_STATUS SD_SHARED_SESSION_InitSession(
    SD_SHARED_SESSION *p_this);
/** 
 * @brief 
 * @pre 
 * 
 * @param p_this 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
SYSTEM_STATUS SD_SHARED_SESSION_TermSession(SD_SHARED_SESSION *p_this);

/*===========================================================================*/
/** @brief Opens a signaling session.
  
    Open a new session for gathering signaling info.

    @return #XSTATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_SHARED_SESSION_OpenSession(
     SD_SHARED_SESSION      *p_this,
     ASMLIB_SHARED_SESSION_HANDLE    shared_session_handle);

/*===========================================================================*/
/** @brief Close a signaling session.
  
    @param[in]  session_id           The session id to close.

    @return #XSTATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_SHARED_SESSION_CloseSession(
     SD_SHARED_SESSION            *p_this,
     SD_REACTOR_NFY_DONE_CB done_callback);

/*===========================================================================*/
/** @brief Add session to a shared session.
  
    @param[in]  session_id           The session id to add to.
    @param[in]  xcon                 The xconnection to add.
    @param[in]  xcon_type            The xcon type.

    @return #XSTATUS_OK 	   -- The operation succeeded.
    @return #XSTATUS_ALREADY_EXIST -- The connection number already 
                                      exist in this session.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_SHARED_SESSION_AddSession(
     SD_SHARED_SESSION            *p_this,
	 ASM_COMMON_SESSION_HANDLE asm_session_handle,
	ASM_TYPES_SESSION_TYPE  session_type,
     SD_REACTOR_NFY_DONE_CB done_callback);

void SD_SHARED_SESSION_SessionAdded(
    SD_SHARED_SESSION     *p_this,
    ASM_COMMON_SESSION_HANDLE     asm_session_handle,
    SYSTEM_STATUS         result);

/*===========================================================================*/
/** @brief Remove session from a shared session
  
    @param[in]  
    @param[in]  

    @return #XSTATUS_OK 	-- The operation succeeded.
    @return #XSTATUS_NOT_EXIST  -- The xcon doesn't exist in this session.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_SHARED_SESSION_RemoveSession(
     SD_SHARED_SESSION            *p_this,
     ASM_COMMON_SESSION_HANDLE            asm_session_handle,
     SD_REACTOR_NFY_DONE_CB done_callback);

void SD_SHARED_SESSION_SessionRemoved(
    SD_SHARED_SESSION       *p_this,
    ASM_COMMON_SESSION_HANDLE       asm_session_handle,
    SYSTEM_STATUS           result);

/*===========================================================================*/
/** @brief Check if a specific session exist in the shared session.
  
    @param[in]  session_id           The session id to search.
    @param[in]  xcon                 The xcon number to search.

    @return #XTRUE 	
    @return #XFALSE 
    
    @temporal Synchronous, Short
*/
bool SD_SHARED_SESSION_IsSessionExist(
     const SD_SHARED_SESSION      *p_this,
     ASM_COMMON_SESSION_HANDLE      asm_session_handle);

/** 
 * @brief search for connection entry by xconnection 
 * @pre SD_SHARED_SESSION_ConnectionAdded
 * 
 * @param p_this pointer to this session
 * @param xcon xconnection number to look for
 *
 *  @return #XSTATUS_OK 	-- The operation succeeded.
 *          Other #SYSTEM_STATUS value if an error occured.
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
SD_CONN_SESSION *SD_SHARED_SESSION_GetSessionByConnSession(
     const SD_SHARED_SESSION      *p_this,
     ASM_COMMON_SESSION_HANDLE      asm_session_handle);

/** 
 * @brief 
 * @pre 
 * 
 * @param p_this 
 * @param p_num_xcons 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
SYSTEM_STATUS SD_SHARED_SESSION_GetNumConnSessions( const SD_SHARED_SESSION *p_this,
    uint32_t     *p_num_sessions);



/** 
 * @brief 
 * @pre 
 * 
 * @param p_this 
 * @param event_id 
 * @param splice_type 
 * @param p_is_raised 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
SYSTEM_STATUS SD_SHARED_SESSION_IsSpliceEventIdReported(
     const SD_SHARED_SESSION         *p_this,
     ASMLIB_SD_SPLICE_EVENT_ID  event_id,
     ASMLIB_SD_POINT_TYPE      splice_type,
    bool              *p_is_raised);

/** 
 * @brief 
 * @pre 
 * 
 * @param p_this 
 * @param event_id 
 * @param p_is_raised 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
SYSTEM_STATUS SD_SHARED_SESSION_IsRulesEventIdReported(
     const SD_SHARED_SESSION       *p_this,
     ASMLIB_SD_RULES_ID       event_id,
    bool            *p_is_raised);

/*===========================================================================*/
/** @brief Check if a specific xcon exist in the session.
  
    @param[in]  session_id           The session id to search.
    @param[in]  xcon                 The xcon number to search.
    @param[out] data_status          Data status

    @return #XSTATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
SYSTEM_STATUS SD_SHARED_SESSION_RaiseSignalingData(
     SD_SHARED_SESSION      *p_this,
     ASMLIB_SD_EVENT        *p_sd_event,
     SYSTEM_STATUS          data_status);


/** 
 * @brief Allocate event buffer that is associated with this session
 *        This function triggers event allocation in the session, this
 *        event will be released only after SD_SHARED_SESSION_RaiseSignalingData
 *        is called and finished.
 * @pre SD_SHARED_SESSION_Open
 * 
 * @param p_this pointer to this session
 * @param pp_event_buf pointer to returned event buffer
 * 
 * @return #XSTATUS_OK 	-- The operation succeeded.
 *          Other #SYSTEM_STATUS value if an error occured.
 * 
 * @temporal synchronous, immediate
 * @sa SD_SHARED_SESSION_RaiseSignalingData, SD_SHARED_SESSION_ReleaseEventBuffer
 */
SYSTEM_STATUS SD_SHARED_SESSION_GetEventBuffer(
     SD_SHARED_SESSION      *p_this,
     ASM_SESSION_EVENT_TYPE    event_type,
    ASMLIB_SD_EVENT       **pp_event_buf);

/** 
 * @brief Request the session to release event buffer in case
 * event buffer was not raised to the client.
 * Note that if the event was raised to the client, the session 
 * will release the event by itself, when the client is done.
 * @pre SD_SHARED_SESSION_GetEventBuffer
 * 
 * @param p_this pointer to this session
 * @param p_event_buf pointer to event buffer to release
 * 
 * @return #XSTATUS_OK 	-- The operation succeeded.
 *          Other #SYSTEM_STATUS value if an error occured.
 * 
 * @temporal synchronous, immediate
 * @sa SD_SHARED_SESSION_GetEventBuffer
 */
SYSTEM_STATUS SD_SHARED_SESSION_ReleaseEventBuffer(
     SD_SHARED_SESSION      *p_this,
     ASMLIB_SD_EVENT        *p_event_buf);


SYSTEM_STATUS SD_SHARED_SESSION_ChangeSessionState(
		SD_SHARED_SESSION *p_session,
		ASM_COMMON_SESSION_HANDLE asm_session_handle,
		ASMLIB_SD_ASM_SESSION_STATE eSessionState);

/** @}
 * End of group belonging
 */

#endif /* SESSION_H */
