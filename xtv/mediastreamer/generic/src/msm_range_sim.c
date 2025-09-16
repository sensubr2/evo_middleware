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

/**
 * 
 * @file   msm_range.c
 * @author shmor
 * @date   Tue Jul 10 17:23:15 2007
 * 
 * @brief  stubs for msm_range.h files. 
 * 
 * 
 */

#include "xdebug.h"
#include "ms_port.h"
#include "ms_utils.h"
#include "msm_range.h"
#include "msm_range_sim.h" /* replaces all MSM_RANGE calls with MSM_RANGE_SIM calls */


#include <unistd.h>


#define MAX_ARRAY_SIZE 10
#define NUM_OPEN_RANGES 10
#define NUM_OPEN_SESSIONS 5
#define MAX_RANGES_PER_CALL 10
#define MSM_RANGE_HANDLE_INVALID -1
/* 20 mili in microseconds. */
#define PREPARE_TIME (20 * 1000) 
#define CARD_OUT_TIME ((8)*(1000)*(1000))
#define RANGE_UPDATE_TIME (7*1000)
#define RANGE_NEW_TIME (8*1000)
#define APPENDED_PLAYBACK_ENABLE

/*
// TODO
//#define MSM_RANGE_IF_ID 1
//#define MAKE_COMPONENT_STATUS 
*/

#define KP_LENGTH 5000

#define MSM_RANGE_INFINITY_TEMP 0x7fffffffffffffff

static void*     msmRangeTaskSimulatorSem      = NULL ; 
static void*     msmRangeTaskWaitSimulatorSem  = NULL ; 

int isRunning ; 

typedef struct
{
	MCM_MEDIACONN_HANDLE		MCM_handle;
	MSM_RANGE_USER_COOKIE		cookie;
} OPEN_PLAY_MSG;

typedef struct
{
	MSM_RANGE_SESSION_HANDLE   session_handle;
} CLOSE_PLAY_MSG;

typedef struct
{
	MSM_RANGE_SESSION_HANDLE	session_handle;
	uint16_t					stream_component;
	xint64_t					range_start_by_packet;
	xint64_t					range_end_by_packet;
	MSM_RANGE_DIRECTION			direction;
	uint16_t					request_num_of_ranges;
} RANGE_REQUEST_MSG;

typedef struct
{
	MSM_RANGE_SESSION_HANDLE	session_handle;
	MSM_RANGE_HANDLE			prepare_ranges_array[MAX_ARRAY_SIZE];
	uint16_t					prepare_ranges_array_size;
} RANGE_PREPARE_MSG;

typedef struct
{
    MSM_RANGE_SESSION_HANDLE	session_handle;
    MSM_RANGE_HANDLE	        prepare_range;
    int				range_index;
} RANGE_PREPARE_WAIT_MSG;

typedef struct
{
    MSM_RANGE_SESSION_HANDLE	session_handle;
    MSM_RANGE_HANDLE			active_ranges_array[MAX_ARRAY_SIZE];
    uint16_t					active_ranges_array_size;
} RANGE_ACTIVE_MSG;

typedef struct
{
    MSM_RANGE_SESSION_HANDLE	session_handle;
    MSM_RANGE_HANDLE			release_ranges_array[MAX_ARRAY_SIZE];
    uint16_t					release_ranges_array_size;
} RANGE_RELEASE_MSG;

typedef struct
{
    MSM_RANGE_SESSION_HANDLE	session_handle;
} RANGE_REFRESH_MSG;

typedef struct
{
    MSM_RANGE_SESSION_HANDLE	session_handle;
    MSM_RANGE_HANDLE		range_handle;
    int				range_index;
    xint64_t	                lowPktNum;
    xint64_t	                highPktNum;

} RANGE_UPDATE_MSG;

typedef struct
{
    MSM_RANGE_SESSION_HANDLE	session_handle;
    uint16_t                    stream_component;

} RANGE_NEW_MSG;

typedef enum
{
    MSG_OPEN_PLAY = 0x100,
    MSG_CLOSE_PLAY,
    MSG_RANGE_REQUEST,
    MSG_RANGE_PREPARE,
    MSG_RANGE_PREPARE_WAIT,
    MSG_RANGE_ACTIVE,
    MSG_RANGE_RELEASE,
    MSG_RANGE_REFRESH,
    MSG_UPDATE_WAIT,
    MSG_REFRESH_WAIT,
    MSG_NEW_RANGE_WAIT,
    MSG_TERMINATE
} MSG_ID_TYPE;

typedef struct
{
    MSG_ID_TYPE	msgId;
    union
    {
	OPEN_PLAY_MSG			openPlayMsg;
	CLOSE_PLAY_MSG			ClosePlayMsg;
	RANGE_REQUEST_MSG		rangeRequestMsg;
	RANGE_PREPARE_MSG		rangePrepareMsg;
	RANGE_PREPARE_WAIT_MSG	        rangePrepareWaitMsg;
	RANGE_ACTIVE_MSG		rangeActiveMsg;
	RANGE_RELEASE_MSG		rangeReleaseMsg;
	RANGE_REFRESH_MSG		rangeRefreshMsg;
	RANGE_UPDATE_MSG		rangeUpdateMsg;
	RANGE_NEW_MSG                   rangeNewMsg;	
    }perMsgData;
} TASK_MSG;

typedef enum {
    RANGE_STATE_INVALID,
    RANGE_STATE_UNPREPARED,
    RANGE_STATE_PREPARING,
    RANGE_STATE_PREPARED,
    RANGE_STATE_ACTIVATED,
} RANGE_STATE;

typedef enum
{
    RANGE_POLARITY_ODD,
    RANGE_POLARITY_EVEN,
    RANGE_POLARITY_CLEAR,
} RANGE_POLARITY;

typedef struct 
{
    MSM_RANGE_HANDLE	range_handle;
    RANGE_STATE 	state;
    SYSTEM_STATUS 	status ; 
    RANGE_POLARITY 	pol;
    MSM_RANGE_HANDLE	compatibleList[NUM_OPEN_RANGES];
    int			compatibleListLength;
    xint64_t           lowPktNum;
    xint64_t		highPktNum;
} RANGE_TYPE;

typedef struct {
    MSM_RANGE_SESSION_HANDLE	MSM_handle;
    MCM_MEDIACONN_HANDLE		MCM_handle;
    MSM_RANGE_USER_COOKIE		cookie;
    RANGE_TYPE					ranges[NUM_OPEN_RANGES];
} SESSION_TYPE;


/* ------------------------------------------- PROTOTYPES ---------------*/
void* 	msm_range_task	(void  *dummy) ; 
void* 	msm_range_wait_task (void  *dummy);
void 	sendMessageToWaitTask(TASK_MSG   *pTaskMsg);
void    findMatchingRanges(SESSION_TYPE *pSession,
			   RANGE_TYPE 	*pRange);
void 	msm_range_term(void);
void 	msm_range_init(void);

void processOpenPlay(MCM_MEDIACONN_HANDLE MCM_handle, 
				MSM_RANGE_USER_COOKIE cookie);
void processClosePlay(MSM_RANGE_SESSION_HANDLE session_handle);
void processRangeRequest(MSM_RANGE_SESSION_HANDLE session_handle, 
					uint16_t stream_component,
					xint64_t range_start_by_packet,
					xint64_t range_end_by_packet,
					MSM_RANGE_DIRECTION direction, 
					uint16_t request_num_of_ranges);
void processRangePrepare(MSM_RANGE_SESSION_HANDLE session_handle,
					MSM_RANGE_HANDLE *pPrepare_range_array, 
					uint16_t prepare_ranges_array_size);
void processRangeActive(MSM_RANGE_SESSION_HANDLE session_handle,
					 MSM_RANGE_HANDLE *pActive_range_array, 
					 uint16_t active_ranges_array_size);
void processRangeRelease(MSM_RANGE_SESSION_HANDLE session_handle,
					MSM_RANGE_HANDLE *pRelease_range_array,
					uint16_t release_ranges_array_size);
void processRangeRefresh(void);


void sendMessageToTask	(TASK_MSG				   *pTaskMsg);

void sendMessageToWaitTask(TASK_MSG   *pTaskMsg);

void findMatchingRanges(SESSION_TYPE *pSession, RANGE_TYPE *pRange);

void processRangeRefresh(void);

void msm_range_term(void);

void msm_range_init(void);

void LRT_MSM_RANGE_InjectUpdate(void);

void LRT_MSM_RANGE_SimCardOutIn(void);


int processAsyncOpenPlayback;
int processAsyncClosePlayback;
int processAsyncRangeRequest;
int processAsyncRangePrepare;
int processAsyncRangeActive;
int processAsyncRangeRelease;
int probabilityPrepareError; // 0 to 100
int probabilityActiveError;  // 0 to 100

bool injectUpdate;
bool simCardOutIn;

MSM_RANGE_SESSION_HANDLE MSM_handle_allocator;
uint32_t sync_number_allocator;
MSM_RANGE_HANDLE	range_handle_allocator;

MSM_RANGE_LISTENERS	myListeners;
SESSION_TYPE sessions[NUM_OPEN_SESSIONS];

int rangeAllowedAlwaysFull;

/*===========================================================================*/
/**  @brief Registers listeners

     @param[in] pListeners The client's listeners. Some of the listeners may
				be null.
	 
     @return    MSM_RANGE_STATUS_OK If successful the notification functions
				were set.

     @return    Returns an error in the following cases: 
     @return    MSM_RANGE_STATUS_LISTENER_ALREADY_REGISTERED Listeners are
			    already registered
     @return	MSM_RANGE_STATUS_ERROR Otherwise 
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_RegisterListeners(MSM_RANGE_LISTENERS	*pListeners)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_RANGE_RegisterListeners");

    XDEBUG_TRACE1_0("IN MSM_RANGE_RegisterListeners");

    MS_ASSERT(pListeners != XNULL);
    
    if (pListeners->activation_data_listener != NULL)
	myListeners.activation_data_listener = pListeners->activation_data_listener;
    if (pListeners->ranges_activated_listener != NULL)
	myListeners.ranges_activated_listener = pListeners->ranges_activated_listener;
    if (pListeners->ranges_prepared_listener != NULL)
	myListeners.ranges_prepared_listener = pListeners->ranges_prepared_listener;
    if (pListeners->ranges_released_listener != NULL)
	myListeners.ranges_released_listener = pListeners->ranges_released_listener;
    if (pListeners->ranges_requested_listener != NULL)
	myListeners.ranges_requested_listener = pListeners->ranges_requested_listener;
    if (pListeners->refresh_ranges_listener!= NULL)
	myListeners.refresh_ranges_listener = pListeners->refresh_ranges_listener;
    if (pListeners->session_closed_listener != NULL)
	myListeners.session_closed_listener = pListeners->session_closed_listener;
    if (pListeners->session_opened_listener != NULL)
	myListeners.session_opened_listener = pListeners->session_opened_listener;
    if (pListeners->update_ranges_listener != NULL)
	myListeners.update_ranges_listener = pListeners->update_ranges_listener;
    if (pListeners->new_range_available_listener != NULL)
	myListeners.new_range_available_listener = pListeners->new_range_available_listener;
    

    return MSM_RANGE_STATUS_OK;

}

/*===========================================================================*/
/**  @brief The relevant CA provider notifies that it should be called for this
     @brief MCM handle

	 This funciton should be called before MSM_RANGE_OpenPlaybackSession is
	 called so when MSM_RANGE_OpenPlaybackSession is called, the relevant CA
	 provider is already known.

     @param[in] MCM_handle An MCM handle for the playback session.
     @param[in] provId The CA provider ID to be used with this MCM handle
	 
     @return    MSM_RANGE_STATUS_OK If successful the notification was received
     @return    MSM_RANGE_STATUS_ERROR Otherwise

     @sa MSM_RANGE_OpenPlaybackSession
 */
/*===========================================================================*/
#if 0 
SYSTEM_STATUS MSM_RANGE_NotifyCA(MCM_MEDIACONN_HANDLE		MCM_handle,
				 CAMM_CAProviderId      	provId)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_RANGE_NotifyCA");

    XDEBUG_TRACE1_0("IN MSM_RANGE_NotifyCA");

    return 1; 
}
#endif

/*===========================================================================*/
/**  @brief Allocates a playback session

     @param[in] MCM_handle An MCM handle for the playback session.
     @param[in] cookie The cookie that will be sent with all listeners
	 
     @return    MSM_RANGE_STATUS_OK If successful the return status of the callback
				 function should be checked.
     @return    MSM_RANGE_STATUS_ERROR Otherwise

     @sa MSM_RANGE_NotifyCA
     @sa MSM_RANGE_SESSION_OPENED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_OpenPlaybackSession(MCM_MEDIACONN_HANDLE     MCM_handle,
					    MSM_RANGE_USER_COOKIE    cookie)
{
	TASK_MSG				taskMsg;
	OPEN_PLAY_MSG		   *pOpenPlayMsg;

    XDEBUG_DEFINE_FUNC_INFO("MSM_RANGE_OpenPlaybackSession");

    XDEBUG_TRACE1_0("IN MSM_RANGE_OpenPlaybackSession");

	if (processAsyncOpenPlayback)
	{
		taskMsg.msgId = MSG_OPEN_PLAY;
		pOpenPlayMsg = &taskMsg.perMsgData.openPlayMsg;

		pOpenPlayMsg->MCM_handle = MCM_handle;
		pOpenPlayMsg->cookie = cookie;

		sendMessageToTask(&taskMsg);
	}
	else
	{
		processOpenPlay(MCM_handle, cookie);
	}

	return 1; 
}

/*===========================================================================*/
/**  @brief Closes a playback session

     @param[in] session_handle A unique session handle for this playback
	 
     @return    MSM_RANGE_STATUS_OK If successful the return status of the callback
		 function should be checked.
     @return    MSM_RANGE_STATUS_ERROR Otherwise 

     @sa MSM_RANGE_SESSION_CLOSED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_ClosePlaybackSession(MSM_RANGE_SESSION_HANDLE   session_handle)
{
	TASK_MSG				taskMsg;
	CLOSE_PLAY_MSG		   *pClosePlayMsg;

    XDEBUG_DEFINE_FUNC_INFO("MSM_RANGE_ClosePlaybackSession");

    XDEBUG_TRACE1_0("IN MSM_RANGE_ClosePlaybackSession");

	if (processAsyncClosePlayback)
	{
		taskMsg.msgId = MSG_CLOSE_PLAY;
		pClosePlayMsg = &taskMsg.perMsgData.ClosePlayMsg;

		pClosePlayMsg->session_handle = session_handle;
		sendMessageToTask(&taskMsg);
	}
	else
	{
		processClosePlay(session_handle);
	}

	return MSM_RANGE_STATUS_OK; 
}

/*===========================================================================*/
/**   @brief Get the ranges that correspond to the given stream component from
      @brief the given start position.
			 
       Limitation: this function must be called only after the CA module was
       notified about the pids.

      @param[in] session_handle A session handle for the playback
      @param[in] stream_component A stream component (elementary stream pid).
      @param[in] range_start_by_packet The position (in packets) to start
				 looking for ranges. This position will be included in the 
				 first returned range.
      @param[in] direction Either forward or backward
      @param[in] request_num_of_ranges The number of requested ranges
	  
      @return    MSM_RANGE_STATUS_OK If successful the return status of the callback
				 function should be checked.
      @return    MSM_RANGE_STATUS_ERROR Otherwise 

      @sa MSM_RANGE_REQUESTED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_RequestRange(MSM_RANGE_SESSION_HANDLE   session_handle, 
			 uint16_t	    stream_component,
			 xint64_t		    range_start_by_packet,
			 xint64_t		    range_end_by_packet,		 
			 MSM_RANGE_DIRECTION	direction,
			 uint16_t	request_num_of_ranges)
{
	TASK_MSG				taskMsg;
	RANGE_REQUEST_MSG	   *pRangeRequestMsg;

    XDEBUG_DEFINE_FUNC_INFO("MSM_RANGE_RequestRange");

    XDEBUG_TRACE1_0("IN MSM_RANGE_RequestRange");

    if (processAsyncRangeRequest)
    {
	taskMsg.msgId = MSG_RANGE_REQUEST;
	pRangeRequestMsg = &taskMsg.perMsgData.rangeRequestMsg;
	
	pRangeRequestMsg->session_handle 	= session_handle;
	pRangeRequestMsg->stream_component 	= stream_component;
	pRangeRequestMsg->range_start_by_packet = range_start_by_packet;
	pRangeRequestMsg->range_end_by_packet 	= range_end_by_packet;
	pRangeRequestMsg->direction 		= direction;
	pRangeRequestMsg->request_num_of_ranges = request_num_of_ranges;
	
	sendMessageToTask(&taskMsg);
    }
    else
    {
	processRangeRequest(session_handle,
			    stream_component,
			    range_start_by_packet,
			    range_end_by_packet,
			    direction,
			    request_num_of_ranges);
    }
    XDEBUG_TRACE1_1("MSM_RANGE_RequestRange , return status %x",MSM_RANGE_STATUS_OK);
    
    return MSM_RANGE_STATUS_OK; 
}


/*===========================================================================*/
/**   @brief Prepare the range that includes the given offsets. 

      @param[in] session_handle A session handle for the playback session.
      @param[in] pPrepare_ranges_array An array of range handles to prepare
	  {SIZEPARAM(prepare_ranges_array_size) SIZECONST(MSM_RANGE_MAX_NUM_OF_RANGES)}
      @param[in] prepare_ranges_array_size The number of ranges to prepare
	  
      @return    MSM_RANGE_STATUS_OK If successful, the return status of the
				 callback function should be checked.
      @return    MSM_RANGE_STATUS_ERROR Otherwise  

      @sa MSM_RANGE_PREPARED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_PrepareRange(MSM_RANGE_SESSION_HANDLE   session_handle,
				     MSM_RANGE_HANDLE	   *pPrepare_ranges_array,
				     uint16_t	    prepare_ranges_array_size)
{
	TASK_MSG				taskMsg;
	RANGE_PREPARE_MSG	   *pRangePrepareMsg;

    XDEBUG_DEFINE_FUNC_INFO("MSM_RANGE_PrepareRange");

    XDEBUG_TRACE1_0("IN MSM_RANGE_PrepareRange");

	if (prepare_ranges_array_size > MAX_ARRAY_SIZE)
		MS_ASSERT(false);

	if (processAsyncRangePrepare)
	{
		taskMsg.msgId = MSG_RANGE_PREPARE;
		pRangePrepareMsg = &taskMsg.perMsgData.rangePrepareMsg;

		pRangePrepareMsg->session_handle = session_handle;
		memcpy(pRangePrepareMsg->prepare_ranges_array, pPrepare_ranges_array, prepare_ranges_array_size * sizeof(MSM_RANGE_HANDLE));
		pRangePrepareMsg->prepare_ranges_array_size = prepare_ranges_array_size;

		sendMessageToTask(&taskMsg);
	}
	else
	{
		processRangePrepare(session_handle, pPrepare_ranges_array, prepare_ranges_array_size);
	}

	return MSM_RANGE_STATUS_OK; 

}
/*===========================================================================*/
/**   @brief Activate the given range
	  
	  @param[in] session_handle A session handle for the playback session.
	  @param[in] pActive_ranges_array All the ranges that should be activated.
	             The ranges are activated in the order of appearance. It should
				 be noted that all the given ranges may not be activated at
				 once. In such a case, the first ranges are activated.
				 SHALI : why ? if I've only two ranges (different polarity ) and I 
						want to activate them at once. ?
				 {SIZEPARAM(active_ranges_array_size) SIZECONST(2)}
	  @param[in] active_ranges_array_size - the number of activated ranges

	  @return    MSM_RANGE_STATUS_OK If successful, the return status of the
				 callback function should be checked.
      @return    MSM_RANGE_STATUS_ERROR Otherwise

      @sa MSM_RANGE_ACTIVATED_LISTENER

*/
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_ActivateRange(MSM_RANGE_SESSION_HANDLE  session_handle,
				      MSM_RANGE_HANDLE		   *pActive_ranges_array,
				      uint16_t					active_ranges_array_size)
{
    TASK_MSG				taskMsg;
    RANGE_ACTIVE_MSG	   *pRangeActiveMsg;

    XDEBUG_DEFINE_FUNC_INFO("MSM_RANGE_ActivateRange");

    XDEBUG_TRACE1_0("IN MSM_RANGE_ActivateRange");

	if (active_ranges_array_size > MAX_ARRAY_SIZE)
		MS_ASSERT(false);

	if (processAsyncRangeActive)
	{
		taskMsg.msgId = MSG_RANGE_ACTIVE;
		pRangeActiveMsg = &taskMsg.perMsgData.rangeActiveMsg;

		pRangeActiveMsg->session_handle = session_handle;
		memcpy(pRangeActiveMsg->active_ranges_array,
		       pActive_ranges_array,
		       active_ranges_array_size * sizeof(MSM_RANGE_HANDLE));
		pRangeActiveMsg->active_ranges_array_size = active_ranges_array_size;

		sendMessageToTask(&taskMsg);
	}
	else
	{
		processRangeActive(session_handle, pActive_ranges_array, active_ranges_array_size);
	}

	return MSM_RANGE_STATUS_OK; 
}

/*===========================================================================*/
/**   @brief Client informs that he no longer needs the range
			 
	  This function MUST BE CALLED (not optional) for all ranges.
	  Handle is valid until this call. Handle is no longer valid after
	  this call
	  Can be called DURING ANY ASYNC OPERATION. Can be called even before
	  MSM_RANGE_PREPARED_LISTENER has returned.

	  @param[in] session_handle A session handle for the playback session.
	  @param[in] pRelease_ranges_array An array of range handles to release
	  {SIZEPARAM(release_ranges_array_size) SIZECONST(MSM_RANGE_MAX_NUM_OF_RANGES)}
	  @param[in] release_ranges_array_size The number of ranges to release
	  
	  @return    MSM_RANGE_STATUS_OK If successful, the return status of the
				 callback function should be checked.
      @return    MSM_RANGE_STATUS_ERROR Otherwise

      @sa MSM_RANGE_RELEASED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_ReleaseRange (MSM_RANGE_SESSION_HANDLE  session_handle,
				      MSM_RANGE_HANDLE		   *pRelease_ranges_array,
				      uint16_t			    release_ranges_array_size)
{
    TASK_MSG				taskMsg;
    RANGE_RELEASE_MSG	   *pRangeReleaseMsg;
    
    XDEBUG_DEFINE_FUNC_INFO("MSM_RANGE_ReleaseRange");
    
    XDEBUG_TRACE1_0("IN MSM_RANGE_ReleaseRange");
    
    if (release_ranges_array_size > MAX_ARRAY_SIZE)
	MS_ASSERT(false);
    
    if (processAsyncRangeRelease)
    {
	taskMsg.msgId = MSG_RANGE_RELEASE;
	pRangeReleaseMsg = &taskMsg.perMsgData.rangeReleaseMsg;

	pRangeReleaseMsg->session_handle = session_handle;
	memcpy(pRangeReleaseMsg->release_ranges_array,
	       pRelease_ranges_array,
	       release_ranges_array_size * sizeof(MSM_RANGE_HANDLE));
	pRangeReleaseMsg->release_ranges_array_size = release_ranges_array_size;
	
	sendMessageToTask(&taskMsg);
    }
    else
    {
	processRangeRelease(session_handle, pRelease_ranges_array, release_ranges_array_size);
    }
    
    return MSM_RANGE_STATUS_OK; 
    
}

/*===========================================================================*/
/**   @brief Get the activation data for a given stream conponent

	  @param[in] session_handle A session handle for the playback
	  @param[in] stream_component A stream component (elementary stream pid).
	  
	  @return    MSM_RANGE_STATUS_OK If successful, the return status of the
				 callback function should be checked.
      @return    MSM_RANGE_STATUS_ERROR Otherwise

      @sa MSM_RANGE_ACTIVATION_DATA_LISTENER
	  SM: TBD: 1. what is the difference between activate range 
	              and activate data ? 
		   2. the prototype differs from declaration. 
 */
/*===========================================================================*/

SYSTEM_STATUS MSM_RANGE_ActivationData (MSM_RANGE_SESSION_HANDLE    session_handle,
					uint16_t stream_component)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_RANGE_ActivationData");

    XDEBUG_TRACE1_0("IN MSM_RANGE_ActivationData");

    return MSM_RANGE_STATUS_OK; 
}



/***************************************************************************/

/*
void MSM_RANGE_Refresh(MSM_RANGE_SESSION_HANDLE session_handle)
{
	TASK_MSG				taskMsg;
	RANGE_REFRESH_MSG	   *pRangeRefreshMsg;

	XDEBUG_DEFINE_FUNC_INFO("MSM_RANGE_Refresh");
	
	XDEBUG_TRACE1_0("IN MSM_RANGE_Refresh");
	
	taskMsg.msgId = MSG_RANGE_REFRESH;
	
	pRangeRefreshMsg = &taskMsg.perMsgData.rangeRefreshMsg;
	
	pRangeRefreshMsg->session_handle = session_handle;

	sendMessageToTask(&taskMsg);

}
*/

uint32_t   thread_handle;
uint32_t   wait_thread_handle;

void sendMessageToTask	(TASK_MSG   *pTaskMsg)
{
    
    /*
      Now send the message to the Task, for it to process the request.
    */
    MS_PORT_SendMessage(thread_handle, pTaskMsg, sizeof(*pTaskMsg));
    
}

void sendMessageToWaitTask(TASK_MSG   *pTaskMsg)
{
    
    /*
      Now send the message to the Task, for it to process the request.
    */
    MS_PORT_SendMessage(wait_thread_handle, pTaskMsg, sizeof(*pTaskMsg));
}

void msm_range_term(void)
{
    TASK_MSG terminationMsg ; 

    terminationMsg.msgId = MSG_TERMINATE ; 
    
    sendMessageToTask(&terminationMsg); 
    sendMessageToWaitTask(&terminationMsg); 
}

void msm_range_init(void)
{
    int i;
    isRunning = 1; 
    /*
     *  SM TBD: remove the CAMM_RANGE and insert a true type.
     */
    MS_PORT_CreateSemaphore(&msmRangeTaskSimulatorSem, 0); /* locked */

    MS_PORT_CreateThread(MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_RANGE_WT),
			 msm_range_task, 
			 E_MS_PORT_THREAD_TYPE_RANGE_WT,
			 XTRUE,
			 &thread_handle);

    /* wait until background security server fires up */
    MS_PORT_ReleaseSemaphore(msmRangeTaskSimulatorSem);

    MS_PORT_CreateSemaphore(&msmRangeTaskWaitSimulatorSem, 0); /* locked */
    
    MS_PORT_CreateThread(MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_RANGE_WT), 
			 msm_range_wait_task, 
			 E_MS_PORT_THREAD_TYPE_RANGE_WT,
			 XTRUE,
			 &wait_thread_handle);
    
    /* wait until background security server fires up */
    MS_PORT_ReleaseSemaphore(msmRangeTaskWaitSimulatorSem);

    for (i=0; i < NUM_OPEN_SESSIONS; i++)
    {
	sessions[i].MSM_handle = MSM_RANGE_HANDLE_INVALID;
	sessions[i].MCM_handle = MSM_RANGE_HANDLE_INVALID;
	
    }
    
    MSM_handle_allocator = 0;
    sync_number_allocator = 0;
    range_handle_allocator = 0;
    
    processAsyncOpenPlayback = 1;
    processAsyncClosePlayback = 1;
    processAsyncRangeRequest = 0;
    processAsyncRangePrepare = 1;
    processAsyncRangeActive = 0;
    processAsyncRangeRelease = 0;
    /* 
     * by setting to 0 means that we're not in CLEAR state.
     */ 
    rangeAllowedAlwaysFull = 0; 
    
    probabilityPrepareError = 0; // 0 to 100
    probabilityActiveError = 0;  // 0 to 100

    injectUpdate = false;
    simCardOutIn = false;

}

void findMatchingRanges(SESSION_TYPE *pSession, RANGE_TYPE *pRange)
{
	int i;
	pRange->compatibleListLength = 0;

	for (i=0; i < NUM_OPEN_RANGES; i++)
	{
		if ((pSession->ranges[i].range_handle != MSM_RANGE_HANDLE_INVALID) &&
			(pSession->ranges[i].pol != pRange->pol))
		{
			pRange->compatibleList[pRange->compatibleListLength++] = pSession->ranges[i].range_handle;
		}
	}
}

void* msm_range_wait_task	(void				   *dummy)
{
    TASK_MSG taskMsg;
    RANGE_PREPARE_WAIT_MSG  *pRangePrepareWaitMsg;
    RANGE_UPDATE_MSG        *pRangeUpdateMsg; 
    RANGE_NEW_MSG           *pRangeNewMsg;
    SESSION_TYPE            *pSession;
    RANGE_TYPE              *pRange;
    int i;
    int found = 0;
    MSM_RANGE_HANDLE_AND_STATUS handleAndStatus;
    MSM_RANGE_DATA	        range;
    
    XDEBUG_DEFINE_FUNC_INFO("msm_range_wait_task");
    /* 
     * Sync semaphore . don't start until the init is over. 
     */
    MS_PORT_AcquireSemaphore(msmRangeTaskWaitSimulatorSem);
    MS_PORT_ReleaseSemaphore(msmRangeTaskWaitSimulatorSem);
    MS_PORT_DestroySemaphore(msmRangeTaskWaitSimulatorSem) ;
    msmRangeTaskWaitSimulatorSem = NULL ; 

    while (isRunning)
    {
	MS_PORT_GetMessage(wait_thread_handle, &taskMsg, sizeof(taskMsg));
	
	switch(taskMsg.msgId)
	{
	    case MSG_RANGE_PREPARE_WAIT:
		
		pRangePrepareWaitMsg = &taskMsg.perMsgData.rangePrepareWaitMsg;
		
		// find context for handle
		for (i=0; i <= NUM_OPEN_SESSIONS; i++)
		{
		    if (sessions[i].MSM_handle == pRangePrepareWaitMsg->session_handle)
		    {
			found = 1;
			pSession = &sessions[i];
			break;
		    }
		}
		
		if (found == 0)
		{
		    XDEBUG_ERR1_2("prepare completed but can not find the session handle %d range %d",
				  pRangePrepareWaitMsg->session_handle, pRangePrepareWaitMsg->prepare_range);
		    break;
		}

		if (pSession->ranges[pRangePrepareWaitMsg->range_index].range_handle != pRangePrepareWaitMsg->prepare_range)
		{
		    XDEBUG_ERR1_2("prepare completed but can not find the range handle session %d range %d",
				  pRangePrepareWaitMsg->session_handle, pRangePrepareWaitMsg->prepare_range);
		    break;
		}
		
		if (pSession->ranges[pRangePrepareWaitMsg->range_index].state != RANGE_STATE_PREPARING)			    
		{
		    XDEBUG_ERR1_3("prepare completed but is not in correct state. session %d range %d state %d", 
				  pRangePrepareWaitMsg->session_handle, 
				  pRangePrepareWaitMsg->prepare_range, 
				  pSession->ranges[pRangePrepareWaitMsg->range_index].state);
		    break;
		}

		if (simCardOutIn)
		{
			XDEBUG_TRACE1_3("range prepare but CARD IS OUT. session %d range %d (status:%d)", 
					pRangePrepareWaitMsg->session_handle,
					pRangePrepareWaitMsg->prepare_range, handleAndStatus.status);

			pSession->ranges[pRangePrepareWaitMsg->range_index].state = RANGE_STATE_PREPARED;
			handleAndStatus.range_handle = pRangePrepareWaitMsg->prepare_range;
			handleAndStatus.status = MSM_RANGE_STATUS_RANGE_BLOCKED;
			(*myListeners.ranges_prepared_listener) (pSession->MSM_handle,
								&handleAndStatus,
								1,
								pSession->cookie,
								MSM_RANGE_STATUS_OK);

				break;
		}

		// TODO
		usleep(PREPARE_TIME);

		if (pSession->ranges[pRangePrepareWaitMsg->range_index].range_handle !=
		    pRangePrepareWaitMsg->prepare_range)
		{
		    XDEBUG_ERR1_3("prepare completed but context has since been closed "
				  "session %d range %d (currently is range %d)",
				  pRangePrepareWaitMsg->session_handle, 
				  pRangePrepareWaitMsg->prepare_range,
				  pSession->ranges[pRangePrepareWaitMsg->range_index].range_handle);
		    break;
		}

		if (simCardOutIn)
		{
			XDEBUG_TRACE1_3("range prepare but CARD IS OUT. session %d range %d (status:%d)", 
					pRangePrepareWaitMsg->session_handle,
					pRangePrepareWaitMsg->prepare_range, handleAndStatus.status);

			pSession->ranges[pRangePrepareWaitMsg->range_index].state = RANGE_STATE_PREPARED;
			handleAndStatus.range_handle = pRangePrepareWaitMsg->prepare_range;

			handleAndStatus.status = MSM_RANGE_STATUS_RANGE_BLOCKED;
			(*myListeners.ranges_prepared_listener) (pSession->MSM_handle,
								&handleAndStatus,
								1,
								pSession->cookie,
								MSM_RANGE_STATUS_OK);

				break;
		}

		handleAndStatus.range_handle = pRangePrepareWaitMsg->prepare_range;
		
		// randomly return error sometimes
		if (rand() % 100 < probabilityPrepareError - 1)
		{
		    XDEBUG_TRACE1_0("RANGE PREPARED CLBK , RETURN RANGE_STATUS_ERROR...."); 
			    handleAndStatus.status = MSM_RANGE_STATUS_RANGE_NOT_PREPARED;
		}
		else
		    handleAndStatus.status = MSM_RANGE_STATUS_OK;
		
		pSession->ranges[pRangePrepareWaitMsg->range_index].state = RANGE_STATE_PREPARED;
		
		XDEBUG_TRACE1_3("range prepare completed session %d range %d (status:%#x)", 
				pRangePrepareWaitMsg->session_handle,
				pRangePrepareWaitMsg->prepare_range, handleAndStatus.status);
		(*myListeners.ranges_prepared_listener) (pSession->MSM_handle,
							 &handleAndStatus,
							 1,
							 pSession->cookie,
							 MSM_RANGE_STATUS_OK);
		
		break;
		
	    case MSG_UPDATE_WAIT:
		
		usleep(RANGE_UPDATE_TIME);
		
		pRangeUpdateMsg = &taskMsg.perMsgData.rangeUpdateMsg;
		
		// find context for handle
		for (i=0; i <= NUM_OPEN_SESSIONS; i++)
		{
		    if (sessions[i].MSM_handle == pRangeUpdateMsg->session_handle)
		    {
			found = 1;
			pSession = &sessions[i];
			break;
		    }
		}
		
		if (found == 0)
		{
		    XDEBUG_ERR1_2("want to send update but can not find the session handle %d range %d",
				  pRangeUpdateMsg->session_handle, pRangeUpdateMsg->range_handle); 
		    break;
		}
		
		if (pSession->ranges[pRangeUpdateMsg->range_index].range_handle != pRangeUpdateMsg->range_handle)
		{
		    XDEBUG_ERR1_2("want to send update but can not find the range handle session %d range %d",
				  pRangeUpdateMsg->session_handle, pRangeUpdateMsg->range_handle); 
		    break;
		}
		pRange = &pSession->ranges[pRangeUpdateMsg->range_index]; 

		pRange->lowPktNum = pRangeUpdateMsg->lowPktNum;
		pRange->highPktNum = pRangeUpdateMsg->highPktNum;
		
		findMatchingRanges(pSession, pRange);
		
		range.range_handle = pRange->range_handle;
		range.lowPktNum = pRange->lowPktNum; 
		range.highPktNum = pRange->highPktNum;
		
		range.ranges_array_size = pRange->compatibleListLength;
		range.pRanges_array = pRange->compatibleList;
		
		(*myListeners.update_ranges_listener) (pSession->MSM_handle, 
						       &range,
						       1,
						       pSession->cookie);
		break;

	    case MSG_NEW_RANGE_WAIT:

		usleep(RANGE_NEW_TIME);

		pRangeNewMsg = &taskMsg.perMsgData.rangeNewMsg;

		// find context for handle
		for (i=0; i <= NUM_OPEN_SESSIONS; i++)
		{
		    if (sessions[i].MSM_handle == pRangeNewMsg->session_handle)
		    {
			found = 1;
			pSession = &sessions[i];
			break;
		    }
		}
		
		if (found == 0)
		{
		    XDEBUG_ERR1_1("want to send new range but can not find the session handle %d",
				  pRangeUpdateMsg->session_handle); 
		    break;
		}
	    
		XDEBUG_TRACE1_3("sending new range session %d component %d sync %ld",
				pSession->MSM_handle,
				pRangeNewMsg->stream_component, 
				sync_number_allocator);

		(*myListeners.new_range_available_listener) (pSession->MSM_handle,
							     pRangeNewMsg->stream_component, 
							     sync_number_allocator++,
							     pSession->cookie);
		break;

	    case MSG_REFRESH_WAIT:
		XDEBUG_TRACE1_1("received refresh message , wait to wake up !!!", CARD_OUT_TIME); 
		usleep(CARD_OUT_TIME);
		XDEBUG_TRACE1_0("received refresh message , start handlig requests!!!"); 
		
		processRangeRefresh();
		
		simCardOutIn = false;
		
		break;
		
	    case MSG_TERMINATE:
		XDEBUG_TRACE1_0("task received termination");
		isRunning = 0 ; 
		
		break;
		
	    default:
		XDEBUG_ERR1_1("task received invalid msg %d", taskMsg.msgId);
		break;
	}
    }
    MS_PORT_DestructMsgQ(wait_thread_handle); 

/*     MS_PORT_TerminateThread(wait_thread_handle); */
    wait_thread_handle = -1 ; 
    return NULL; 
}


void *msm_range_task	(void				   *dummy)
{
    TASK_MSG				taskMsg;

    XDEBUG_DEFINE_FUNC_INFO("msm_range_task");
    /* 
     * Sync semaphore . don't start until the init is over. 
     */
    MS_PORT_AcquireSemaphore(msmRangeTaskSimulatorSem);
    MS_PORT_ReleaseSemaphore(msmRangeTaskSimulatorSem);
    MS_PORT_DestroySemaphore(msmRangeTaskSimulatorSem);
    msmRangeTaskSimulatorSem = NULL ; 

    while (isRunning)
    {
	MS_PORT_GetMessage(thread_handle, &taskMsg, sizeof(taskMsg));
	
	switch(taskMsg.msgId)
	{
	    case 	MSG_OPEN_PLAY:
		processOpenPlay(taskMsg.perMsgData.openPlayMsg.MCM_handle, 
				taskMsg.perMsgData.openPlayMsg.cookie);
		break;
	    case MSG_CLOSE_PLAY:
		processClosePlay(taskMsg.perMsgData.ClosePlayMsg.session_handle);
		break;
	    case MSG_RANGE_REQUEST:
		processRangeRequest(taskMsg.perMsgData.rangeRequestMsg.session_handle, 
				    taskMsg.perMsgData.rangeRequestMsg.stream_component, 
				    taskMsg.perMsgData.rangeRequestMsg.range_start_by_packet, 
				    taskMsg.perMsgData.rangeRequestMsg.range_end_by_packet,
				    taskMsg.perMsgData.rangeRequestMsg.direction, 
				    taskMsg.perMsgData.rangeRequestMsg.request_num_of_ranges);
		break;
	    case MSG_RANGE_PREPARE:
		processRangePrepare(taskMsg.perMsgData.rangePrepareMsg.session_handle, 
				    taskMsg.perMsgData.rangePrepareMsg.prepare_ranges_array, 
				    taskMsg.perMsgData.rangePrepareMsg.prepare_ranges_array_size);
		break;
	    case MSG_RANGE_ACTIVE:
		processRangeActive(taskMsg.perMsgData.rangeActiveMsg.session_handle, 
				   taskMsg.perMsgData.rangeActiveMsg.active_ranges_array, 
				   taskMsg.perMsgData.rangeActiveMsg.active_ranges_array_size);
		break;
	    case MSG_RANGE_RELEASE:
		processRangeRelease(taskMsg.perMsgData.rangeReleaseMsg.session_handle, 
				    taskMsg.perMsgData.rangeReleaseMsg.release_ranges_array, 
				    taskMsg.perMsgData.rangeReleaseMsg.release_ranges_array_size);
		break; 
/*		    case MSG_RANGE_REFRESH:
		    processRangeRefresh(taskMsg.perMsgData.rangeReleaseMsg.session_handle);
		    break;
*/
	    case MSG_TERMINATE:
		XDEBUG_TRACE1_0("task received termination");
		isRunning = 0 ; 
		
	    default:
		XDEBUG_ERR1_1("task received invalid msg %d", taskMsg.msgId);
		break;
	}
    }
    MS_PORT_DestructMsgQ(thread_handle); 
    thread_handle = -1 ; 
    return NULL; 
}

void processOpenPlay(MCM_MEDIACONN_HANDLE MCM_handle, 
		     MSM_RANGE_USER_COOKIE cookie)
{
    int i, j;
    int found = 0;
    
    XDEBUG_DEFINE_FUNC_INFO("processOpenPlay");
    
    // check that no handle already open for this MCM_handle
    for (i=0; i < NUM_OPEN_SESSIONS; i++)
    {
	if ((sessions[i].MSM_handle != MSM_RANGE_HANDLE_INVALID) &&
	    (sessions[i].MCM_handle == MCM_handle))
	{
	    found = 1;
	    break;
	}
    }
    
    if (found == 1)
    {
	XDEBUG_ERR1_1("received open play but MCM_handle %d already allocated", sessions[i].MCM_handle);
	(*myListeners.session_opened_listener) (MSM_RANGE_HANDLE_INVALID, MCM_handle, cookie, MSM_RANGE_STATUS_SESSION_ALREADY_ALLOCATED);
	return;
    }
    
    // find empty slot 
    for (i=0; i <  NUM_OPEN_SESSIONS; i++)
    {
	if (sessions[i].MSM_handle == MSM_RANGE_HANDLE_INVALID)
	{
	    // init key fields
	    sessions[i].MCM_handle = MCM_handle;
	    sessions[i].MSM_handle = MSM_handle_allocator++;
	    sessions[i].cookie = cookie;
	    
	    for (j=0; j <  NUM_OPEN_RANGES; j++)
	    {
		sessions[i].ranges[j].range_handle = MSM_RANGE_HANDLE_INVALID;
		sessions[i].ranges[j].state = RANGE_STATE_INVALID;
	    }
	    
	    XDEBUG_TRACE1_2("allocated MSM_handle %d for MCM handle %d", sessions[i].MSM_handle, MCM_handle);
	    (*myListeners.session_opened_listener) (sessions[i].MSM_handle, MCM_handle, cookie, MSM_RANGE_STATUS_OK);
	    return;
	}
    }

    // if reached here, no empty slot was found
    XDEBUG_ERR1_1("No empty MSM_handle slots for MCM_handle:%d", MCM_handle);
    
}

void processClosePlay(MSM_RANGE_SESSION_HANDLE session_handle)
{
    int i, j;
    
    XDEBUG_DEFINE_FUNC_INFO("processClosePlay");
    // find context for handle
    for (i=0; i <  NUM_OPEN_SESSIONS; i++)
    {
	if (sessions[i].MSM_handle == session_handle)
	{
	    for (j=0; j <  NUM_OPEN_RANGES; j++)
	    {
		if (sessions[i].ranges[j].state != RANGE_STATE_INVALID)
		{
		    XDEBUG_ERR1_3("close play (%d) called but some range handles remain open"
				  " (for example:%d state:%d)",
				  session_handle, sessions[i].ranges[j].range_handle,
				  sessions[i].ranges[j].state);
		    (*myListeners.session_closed_listener) (sessions[i].MSM_handle, 
							    sessions[i].cookie, 
							    MSM_RANGE_STATUS_RANGES_ARE_STILL_ALLOCATED);
		    return;
		}
	    }
	    XDEBUG_TRACE1_1("closing session handle %d", sessions[i].MSM_handle);
	    sessions[i].MSM_handle = MSM_RANGE_HANDLE_INVALID;
	    (*myListeners.session_closed_listener) (sessions[i].MSM_handle, 
						    sessions[i].cookie, 
						    MSM_RANGE_STATUS_OK);
	    return;
	}
    }
    
    XDEBUG_ERR1_1("close play (%d) called but context not found", session_handle);
    // if reached here, context not found)
    (*myListeners.session_closed_listener) (sessions[i].MSM_handle, 
					    sessions[i].cookie, 
					    MSM_RANGE_STATUS_INVALID_SESSION_HANDLE);

}

void processRangeRequest(MSM_RANGE_SESSION_HANDLE session_handle, 
			 uint16_t stream_component,
			 xint64_t range_start_by_packet,
			 xint64_t range_end_by_packet,
			 MSM_RANGE_DIRECTION direction, 
			 uint16_t request_num_of_ranges)
{
    uint16_t 		 i,j ;
    int 		 found 	  = 0 , noMore = 0 ;
    MSM_RANGE_DATA 	 ranges[MAX_RANGES_PER_CALL];
    xint64_t 		 kpLength = KP_LENGTH ; 
    SESSION_TYPE 	*pSession;
    RANGE_TYPE   	*pRange;
    TASK_MSG      	 taskMsg;
    
    XDEBUG_DEFINE_FUNC_INFO("processRangeRequest");
    
    // find context for handle
    for (i=0; i <  NUM_OPEN_SESSIONS; i++)
    {
	if (sessions[i].MSM_handle == session_handle)
	{
	    found    = 1;
	    pSession = &sessions[i];
			break;
	}
    }
    
    if (found == 0)
    {
	XDEBUG_ERR1_1("request range called but context not found %d", session_handle);
	// if reached here, context not found)
	(*myListeners.ranges_requested_listener) (session_handle, 
						  NULL,
						  0,
						  sync_number_allocator++, 
						  0, 
						  MSM_RANGE_STATUS_INVALID_SESSION_HANDLE);
	return;
    }
    
    if (rangeAllowedAlwaysFull)
    {
	// find empty range slot
	found = 0;
	for (i=0; i <  NUM_OPEN_RANGES; i++)
	{
	    if (pSession->ranges[i].state == RANGE_STATE_INVALID)
	    {
		found = 1;
		pRange = &pSession->ranges[i];
		break;
	    }
	}
	
	if (found == 0)
	{
	    XDEBUG_ERR1_1("not even 1 empty slot for full range request %d", session_handle);
	    // if reached here, context not found)
	    (*myListeners.ranges_requested_listener) (sessions[i].MSM_handle, 
						      NULL,
						      0,
						      sync_number_allocator++, 
						      pSession->cookie,
						      MSM_RANGE_STATUS_MAX_NUM_OF_RANGES_EXCEEDED);
	    return;
	}
	
	pRange->range_handle = range_handle_allocator++;
	pRange->state = RANGE_STATE_UNPREPARED;
	
	pRange->lowPktNum = i32_to_xint64_t(0 ,0);
	
	pRange->pol = RANGE_POLARITY_CLEAR;
	
	pRange->highPktNum = MSM_RANGE_INFINITY_TEMP; 
		
	ranges[0].range_handle = pRange->range_handle;
	
	ranges[0].lowPktNum = pRange->lowPktNum; 
	
	ranges[0].status = MSM_RANGE_STATUS_OK;
	
	ranges[0].highPktNum = pRange->highPktNum;
	
	ranges[0].ranges_array_size = 0u;
	(*myListeners.ranges_requested_listener) (session_handle, 
						  ranges, 
						  1, 
						  sync_number_allocator++, 
						  pSession->cookie,
						  MSM_RANGE_STATUS_OK);
    }
    else
    {
	for (i=0; i < request_num_of_ranges; i++)
	{
	    // find empty range slot
	    found = 0;
	    for (j=0; j <  NUM_OPEN_RANGES; j++)
	    {
		if (pSession->ranges[j].state == RANGE_STATE_INVALID)
		{
		    found = 1;
		    pRange = &pSession->ranges[j];
		    break;
		}
	    }
	    
	    // no more empty slots
	    if (found == 0)
	    {
		// if no empty slots at all, report error
		if (i == 0)
		{
		    XDEBUG_ERR1_1("not even 1 empty slot for new range request %d", session_handle);
		    // if reached here, context not found)
		    (*myListeners.ranges_requested_listener) (sessions[i].MSM_handle, 
							      NULL,
							      0,
							      sync_number_allocator++, 
							      pSession->cookie,
							      MSM_RANGE_STATUS_MAX_NUM_OF_RANGES_EXCEEDED);
		}
		else
		{
		    // continue to reporting the ranges that were found (may be less than requested)
		    XDEBUG_TRACE1_3("session %d no more empty range slots.  providing %d of %d",
				    session_handle, i, request_num_of_ranges);
		    break;
		}
	    }
	    else
		// have empty slot
	    {
		
		pRange->range_handle = range_handle_allocator++;
		pRange->state = RANGE_STATE_UNPREPARED;
		
		switch (direction)
		{
		    xint64_t xi64temp, xi64i, xi64kps;
		    XULONG kps0 ;
		    
		    case MSM_RANGE_DIRECTIONForward:
//			pRange->lowPktNum = ((range_start_by_packet / KP_LENGTH) + i) * KP_LENGTH;
			xi64temp = xint64_t_div(&range_start_by_packet, &kpLength);
			xi64i = i32_to_xint64_t(0, i);
			xi64kps = xint64_t_add(&xi64temp, &xi64i);
			pRange->lowPktNum = xint64_t_mult(&xi64kps, &kpLength);
			
//			pRange->highPktNum = pRange->lowPktNum + KP_LENGTH - 1;
			pRange->highPktNum = xint64_t_add(&pRange->lowPktNum, &kpLength);
			xi64temp = i32_to_xint64_t(0, 1);
			pRange->highPktNum = xint64_t_sub(&pRange->highPktNum, &xi64temp);
			kps0 = xint64_t_low(&xi64kps);
#ifdef APPENDED_PLAYBACK_ENABLE
			pRange->pol = RANGE_POLARITY_ODD;
#else 
 			if (kps0 % 2 == 0) 
			{ 
			    pRange->pol = RANGE_POLARITY_EVEN;
			}
			else
			    pRange->pol = RANGE_POLARITY_ODD;
#endif


#if 0 
			if (xint64_t_cmp(&pRange->highPktNum, &range_end_by_packet) > 0)
			{
			    noMore = 1;
			}
#endif
			break;
		    case MSM_RANGE_DIRECTIONBackward:
//			pRange->lowPktNum = ((range_start_by_packet / KP_LENGTH) - i) * KP_LENGTH;
			xi64temp = xint64_t_div(&range_start_by_packet, &kpLength);
			xi64i = i32_to_xint64_t(0, i);
			xi64kps = xint64_t_sub(&xi64temp, &xi64i);
			pRange->lowPktNum = xint64_t_mult(&xi64kps, &kpLength);
			
//			pRange->highPktNum = pRange->lowPktNum + KP_LENGTH - 1;
			pRange->highPktNum = xint64_t_add(&pRange->lowPktNum, &kpLength);
			xi64temp = i32_to_xint64_t(0, 1);
			pRange->highPktNum = xint64_t_sub(&pRange->highPktNum, &xi64temp);
			
			kps0 = xint64_t_low(&xi64kps);
#ifdef APPENDED_PLAYBACK_ENABLE
			    pRange->pol = RANGE_POLARITY_ODD;
#else
	 		if (kps0 % 2 == 0) 
 			    pRange->pol = RANGE_POLARITY_EVEN; 
 			else 
			    pRange->pol = RANGE_POLARITY_ODD;
#endif

			XDEBUG_TRACE1_0("+++++++++++++++++++++++++ returning requested range +++++++++++ ");
			XDEBUG_TRACE1_0("-------------------- RANGE --------------------"); 
			XDEBUG_TRACE1_2(" START (%ld, %lu ) " ,xint64_t_high(&pRange->lowPktNum) , 
					xint64_t_low(&pRange->lowPktNum)) ; 
			XDEBUG_TRACE1_2(" END   (%ld, %lu ) " , xint64_t_high(&pRange->highPktNum ) ,
					xint64_t_low(&pRange->highPktNum  )) ;                  
			XDEBUG_TRACE1_0("----------------------------------------------- ") ; 
			if(IS_ZERO(&pRange->lowPktNum)) 
			{
			    
			    XDEBUG_TRACE1_0("stop building ranges , range reached BOF"); 
			    XDEBUG_TRACE1_0("-------------------- RANGE --------------------"); 
			    XDEBUG_TRACE1_2(" START (%ld, %lu ) " ,xint64_t_high(&pRange->lowPktNum) , 
					    xint64_t_low(&pRange->lowPktNum)) ; 
			    XDEBUG_TRACE1_2(" END   (%ld, %lu ) " , xint64_t_high(&pRange->highPktNum ) ,
					    xint64_t_low(&pRange->highPktNum  )) ;                  
			    XDEBUG_TRACE1_0("----------------------------------------------- ") ; 
			    
			    noMore = 1; 
			}
#if 0
			if (xint64_t_cmp(&pRange->lowPktNum, &range_end_by_packet) < 0)
			{
			    noMore = 1;
			}
#endif
			break;
		    case MSM_RANGE_DIRECTIONRelativeLastValue:
		    default:
			XDEBUG_ERR1_2("session handle %d direction %d not supported", session_handle, direction);
			// if reached here, context not found)
			(*myListeners.ranges_requested_listener) (sessions[i].MSM_handle, 
								  NULL,
								  0,
								  sync_number_allocator++, 
								  pSession->cookie,
								  MSM_RANGE_STATUS_INVALID_DIRECTION);
			
			return;
			
			break;
		}
		
		findMatchingRanges(pSession, pRange);
		
		ranges[i].lowPktNum    = pRange->lowPktNum;
		ranges[i].highPktNum   = pRange->highPktNum;
		ranges[i].range_handle = pRange->range_handle;
		ranges[i].status       = MSM_RANGE_STATUS_OK;
		
		ranges[i].ranges_array_size = pRange->compatibleListLength;
		ranges[i].pRanges_array     = pRange->compatibleList;
		if(noMore == 1)  
		{ 
		    i++ ; 
		    break;  
		}
		
		if ((injectUpdate == true) && (i == 1))
		{
		    // send msg for dispatching update
		    taskMsg.msgId 				     = MSG_UPDATE_WAIT;
		    taskMsg.perMsgData.rangeUpdateMsg.session_handle = sessions[i].MSM_handle;
		    taskMsg.perMsgData.rangeUpdateMsg.range_handle   = ranges[i].range_handle;
		    taskMsg.perMsgData.rangeUpdateMsg.range_index    = i;
		    taskMsg.perMsgData.rangeUpdateMsg.highPktNum     = pRange->highPktNum;
		    sendMessageToWaitTask(&taskMsg);
		    
		    pRange->highPktNum 	 = MSM_RANGE_INFINITY_TEMP;
		    ranges[i].highPktNum = pRange->highPktNum;
		    injectUpdate 	 = false;
		    i++;

		    // send message that a new range is available. TBD: really create a new range
		    taskMsg.msgId 				     = MSG_NEW_RANGE_WAIT;
		    taskMsg.perMsgData.rangeNewMsg.session_handle    = pSession->MSM_handle;
		    taskMsg.perMsgData.rangeNewMsg.stream_component  = stream_component;
		    sendMessageToWaitTask(&taskMsg);
		    
		    
		    break;
		}
	    }
	}
	
	XDEBUG_TRACE1_2("session handle %d returning %d ranges, sync %ld", 
			pSession->MSM_handle, i);
	
	(*myListeners.ranges_requested_listener) (sessions[i].MSM_handle, 
						  ranges,
						  (uint16_t)(i),
						  sync_number_allocator++, 
						  pSession->cookie,
						  MSM_RANGE_STATUS_OK);
    }
    
}

void processRangePrepare(MSM_RANGE_SESSION_HANDLE session_handle,
					MSM_RANGE_HANDLE *pPrepare_range_array, 
					uint16_t prepare_ranges_array_size)
{
	int 				 i, j;
	int 				 found = 0;
	SESSION_TYPE 			*pSession;
	MSM_RANGE_HANDLE_AND_STATUS 	 handleAndStatus;

    XDEBUG_DEFINE_FUNC_INFO("processRangePrepare");

	// find context for handle
	for (i=0; i <  NUM_OPEN_SESSIONS; i++)
	{
		if (sessions[i].MSM_handle == session_handle)
		{
			found = 1;
			pSession = &sessions[i];
			break;
		}
	}

	if (found == 0)
	{
		XDEBUG_ERR1_1("prepare range called but context not found %d", session_handle);
		// if reached here, context not found)
//		handleAndStatus.range_handle = pPreparep_range_array[i];
//		handleAndStatus.status = 
		(*myListeners.ranges_prepared_listener) (session_handle, 
							 NULL,
							 0,
							 0, 
							 MSM_RANGE_STATUS_INVALID_SESSION_HANDLE);
		return;
	}

	for (i=0; i < prepare_ranges_array_size; i++)
	{
	    found = 0;
	    for (j=0; j < NUM_OPEN_RANGES; j++)
	    {
		if (pSession->ranges[j].range_handle == pPrepare_range_array[i])
		{
		    found = 1;
		    // check range is in correct state
		    if (pSession->ranges[j].state == RANGE_STATE_UNPREPARED)
		    {
			TASK_MSG taskMsg;
			
			XDEBUG_ERR1_2("processing prepare range context %d range %d", 
				      pSession->MSM_handle, pSession->ranges[j].range_handle);
			pSession->ranges[j].state = RANGE_STATE_PREPARING;
			
			taskMsg.msgId 					      = MSG_RANGE_PREPARE_WAIT;
			taskMsg.perMsgData.rangePrepareWaitMsg.session_handle = session_handle;
			taskMsg.perMsgData.rangePrepareWaitMsg.prepare_range  = pPrepare_range_array[i];
			taskMsg.perMsgData.rangePrepareWaitMsg.range_index    = j;
			
			sendMessageToWaitTask(&taskMsg);
		    }
		    else if (pSession->ranges[j].state == RANGE_STATE_PREPARING)
		    {
			handleAndStatus.range_handle = pSession->ranges[j].range_handle;
			handleAndStatus.status = MSM_RANGE_STATUS_RANGE_IS_PREPARING;
			
			XDEBUG_ERR1_2("range prepare requested but is already preparing context %d range %d",
				      pSession->MSM_handle, pSession->ranges[j].range_handle);
			(*myListeners.ranges_prepared_listener) (pSession->MSM_handle,
								 &handleAndStatus,
								 1,
								 pSession->cookie,
								 MSM_RANGE_STATUS_OK);
		    }
		    else
		    {
			handleAndStatus.range_handle = pSession->ranges[j].range_handle;
			handleAndStatus.status = MSM_RANGE_STATUS_ERROR;
			
			XDEBUG_ERR1_3("range prepare requested but not in correct state %d context %d range %d",
				      pSession->ranges[j].state, pSession->MSM_handle, pSession->ranges[j].range_handle);
			(*myListeners.ranges_prepared_listener) (pSession->MSM_handle,
								 &handleAndStatus,
								 1,
								 pSession->cookie,
								 MSM_RANGE_STATUS_OK);
		    }
		    break;
		}
	    }

	    if (found == 0)
	    {
		// if reached here, then range handle was not found so report it
		handleAndStatus.range_handle = pPrepare_range_array[i];
		handleAndStatus.status 	     = MSM_RANGE_STATUS_INVALID_RANGE_HANDLE;
		
		XDEBUG_ERR1_2("range prepare requested but not found. context %d range"
			      " %d", pSession->MSM_handle, pPrepare_range_array[i]);
		(*myListeners.ranges_prepared_listener) (pSession->MSM_handle,
							 &handleAndStatus,
							 1,
							 pSession->cookie,
							 MSM_RANGE_STATUS_OK);
	    }
	}
	
}
void processRangeActive(MSM_RANGE_SESSION_HANDLE session_handle,
					 MSM_RANGE_HANDLE *pActive_range_array, 
					 uint16_t active_ranges_array_size)
{
	int 				 i, j;
	int 				 found 		 = 0;
	SESSION_TYPE 			*pSession;
	MSM_RANGE_HANDLE_AND_STATUS 	 handleAndStatus[NUM_OPEN_RANGES];
	uint16_t 			 callbackCounter = 0u ; 

	XDEBUG_DEFINE_FUNC_INFO("processRangeActive");

	// find context for handle
	for (i=0; i <  NUM_OPEN_SESSIONS; i++)
	{
	    if (sessions[i].MSM_handle == session_handle)
	    {
		found = 1;
		pSession = &sessions[i];
		break;
	    }
	}
	
	if (found == 0)
	{
	    XDEBUG_ERR1_1("activate range called but context not found %d", session_handle);
	    (*myListeners.ranges_activated_listener) (session_handle, 
						      NULL,
						      0,
						      0, 
						      MSM_RANGE_STATUS_INVALID_SESSION_HANDLE);
	    return;
	}
	for (i=0; i < active_ranges_array_size; i++)
	{
	    found = 0;
	    for (j=0; j < NUM_OPEN_RANGES; j++)
	    {
		if (pSession->ranges[j].range_handle == pActive_range_array[i])
		{
		    found = 1;
		    // check range is in correct state
		    if (pSession->ranges[j].state == RANGE_STATE_PREPARED )
		    {					
			callbackCounter ++ ; 
			handleAndStatus[i].range_handle = pSession->ranges[j].range_handle;
			// randomly return error sometimes
			pSession->ranges[j].state = RANGE_STATE_ACTIVATED;
			if (simCardOutIn)
			{
			    XDEBUG_TRACE1_0("return activated with status MSM_RANGE_STATUS_RANGE_BLOCKED"); 
			    
			    handleAndStatus[i].status = MSM_RANGE_STATUS_RANGE_BLOCKED;
			    pSession->ranges[j].status = MSM_RANGE_STATUS_RANGE_BLOCKED; 
			    pSession->ranges[j].state = RANGE_STATE_PREPARED;
			}
			else if (rand() % 100 < probabilityActiveError - 1)
			{
			    XDEBUG_TRACE1_0("return activated with status MSM_RANGE_NOT_PREPARED"); 
			    handleAndStatus[i].status = MSM_RANGE_STATUS_RANGE_NOT_PREPARED;
			}
			else
			{
			    handleAndStatus[i].status = MSM_RANGE_STATUS_OK;
			}
			handleAndStatus[i].range_handle = pSession->ranges[j].range_handle;
			
			XDEBUG_ERR1_2("sending range activated context %d range %d",
				      pSession->MSM_handle, pSession->ranges[j].range_handle);
		    }
		    else if ( pSession->ranges[j].state == RANGE_STATE_ACTIVATED)
		    {
			callbackCounter ++ ; 
			handleAndStatus[i].range_handle = pSession->ranges[j].range_handle;
			handleAndStatus[i].status = MSM_RANGE_STATUS_OK;
			
		    }
		    else
		    {				
			handleAndStatus[i].range_handle = pSession->ranges[j].range_handle;
			handleAndStatus[i].status = MSM_RANGE_STATUS_ERROR;
			
			XDEBUG_ERR1_3("range activate requested but not in correct state %d context %d range %d",
				      pSession->ranges[j].state, pSession->MSM_handle, pSession->ranges[j].range_handle);
		    }
		    break;
		}
	    }
	}
	if (found == 0)
	{
	    // if reached here, then range handle was not found so report it
	    handleAndStatus[0].range_handle = pActive_range_array[i];
	    handleAndStatus[0].status = MSM_RANGE_STATUS_INVALID_RANGE_HANDLE;
	    
	    XDEBUG_ERR1_2("range activate requested but range handle not"
			  " found. context %d range %d", pSession->MSM_handle, pActive_range_array[i]);
	    (*myListeners.ranges_activated_listener) (pSession->MSM_handle,	
						      handleAndStatus,
						      1,
						      pSession->cookie,
						      MSM_RANGE_STATUS_OK);
	}
	(*myListeners.ranges_activated_listener)(pSession->MSM_handle,
						 handleAndStatus,
						 callbackCounter,
						 pSession->cookie,
						 MSM_RANGE_STATUS_OK);
	
}


void processRangeRelease(MSM_RANGE_SESSION_HANDLE session_handle,
			 MSM_RANGE_HANDLE *pRelease_range_array,
			 uint16_t release_ranges_array_size)
{
    int i, j;
    int found = 0;
    uint16_t callbackCounter = 0u ; 
    SESSION_TYPE *pSession;
    MSM_RANGE_HANDLE_AND_STATUS handleAndStatus[NUM_OPEN_RANGES];

    XDEBUG_DEFINE_FUNC_INFO("processRangeRelease");
    
    // find context for handle
    for (i=0; i <  NUM_OPEN_SESSIONS; i++)
    {
	if (sessions[i].MSM_handle == session_handle)
	{
	    found = 1;
			pSession = &sessions[i];
			break;
	}
	}
    
    if (found == 0)
    {
	XDEBUG_ERR1_1("release range called but context not found %d", session_handle);
	// if reached here, context not found)
//		handleAndStatus.range_handle = pPreparep_range_array[i];
//		handleAndStatus.status = 
	(*myListeners.ranges_released_listener) (session_handle, 
						 NULL,
						 0,
						 0, 
						 MSM_RANGE_STATUS_INVALID_SESSION_HANDLE);
	return;
    }
    
    for (i=0; i < release_ranges_array_size; i++)
    {
	found = 0;
	for (j=0; j < NUM_OPEN_RANGES; j++)
	{
	    if (pSession->ranges[j].range_handle == pRelease_range_array[i])
	    {
		found = 1;
		handleAndStatus[i].range_handle = pSession->ranges[j].range_handle;
		handleAndStatus[i].status = MSM_RANGE_STATUS_OK;
		
		XDEBUG_ERR1_2("sending range released context %d range %d",
			      pSession->MSM_handle, pSession->ranges[j].range_handle);
		pSession->ranges[j].state = RANGE_STATE_INVALID;
		pSession->ranges[j].range_handle = MSM_RANGE_HANDLE_INVALID;
		callbackCounter ++ ; 
		
		break;
	    }
	}
	
	if (found == 0)
	{
	    // if reached here, then range handle was not found so report it
	    handleAndStatus[0].range_handle = pRelease_range_array[i];
	    handleAndStatus[0].status = MSM_RANGE_STATUS_INVALID_RANGE_HANDLE;
	    
	    XDEBUG_ERR1_2("range release requested but range handle not found."
					"context %d range %d", pSession->MSM_handle, pRelease_range_array[i]);
	    (*myListeners.ranges_released_listener) (pSession->MSM_handle,
						     handleAndStatus,
						     1,
						     pSession->cookie,
						     MSM_RANGE_STATUS_OK);
	    break; 
	}
	
    }
    (*myListeners.ranges_released_listener) (pSession->MSM_handle,
					     handleAndStatus,
					     callbackCounter,
					     pSession->cookie,
					     MSM_RANGE_STATUS_OK);
    
}

void processRangeRefresh(void)
{
    XDEBUG_DEFINE_FUNC_INFO("processRangeRefresh");
    
    int i, j;
    uint16_t k; 
	

    MSM_RANGE_REFRESH_DATA pRefresh_data_array[MAX_ARRAY_SIZE]; 
    
    
    // find context for handle
    for (i=0; i <  NUM_OPEN_SESSIONS; i++)
    {
	if (sessions[i].MSM_handle == MSM_RANGE_HANDLE_INVALID)
	{
	    continue;
	}
	
	k = 0u;
	for (j=0; j < NUM_OPEN_RANGES; j++)
	{
	    if ((sessions[i].ranges[j].range_handle != MSM_RANGE_HANDLE_INVALID) &&
		((sessions[i].ranges[j].state == RANGE_STATE_PREPARED) || 
		 (sessions[i].ranges[j].state == RANGE_STATE_PREPARING)))
	    {
/* 			    if(sessions[i].ranges[j].status == MSM_RANGE_STATUS_RANGE_BLOCKED) */
/* 			    { */
/* 				XDEBUG_TRACE1_1("add range (hanlde %x) to activate-refresh", */
/* 				pRefresh_data_array[k].range_handle = sessions[i].ranges[j].range_handle );  */
/* 				pRefresh_data_array[k].range_handle = sessions[i].ranges[j].range_handle ;  */
/* 				pRefresh_data_array[k++].refreshAction = MSM_RANGE_REFRESH_ACTIONActivate ;  */
			    
/* 			    } */
/* 			    else */
/* 			    { */
		XDEBUG_TRACE1_1("add range (hanlde %x) to prepared-refresh",
				pRefresh_data_array[k].range_handle = sessions[i].ranges[j].range_handle ); 
		
		pRefresh_data_array[k].range_handle = sessions[i].ranges[j].range_handle ; 
		pRefresh_data_array[k++].refreshAction = MSM_RANGE_REFRESH_ACTIONPrepare ; 
/* 			    } */
		XDEBUG_ERR1_2("sending refresh range context %d range %d",
			      sessions[i].MSM_handle, sessions[i].ranges[j].range_handle);
		sessions[i].ranges[j].state = RANGE_STATE_UNPREPARED;
			}
	}
	if (k > 0)
	{
	    (*myListeners.refresh_ranges_listener) (sessions[i].MSM_handle,
						    pRefresh_data_array,
						    k,
						    sessions[i].cookie);
		    
	}
    }
}

void LRT_MSM_RANGE_InjectUpdate(void)
{
    injectUpdate = true;
}

void LRT_MSM_RANGE_SimCardOutIn(void)
{
    XDEBUG_DEFINE_FUNC_INFO("LRT_MSM_RANGE_SimCardOutIn");
    TASK_MSG taskMsg;
    simCardOutIn = true;
    XDEBUG_TRACE1_0("LRT_MSM_RANGE_SimCardOutIn is called. "); 
    sleep(20); 
    // send msg for dispatching update
    taskMsg.msgId = MSG_REFRESH_WAIT;
    sendMessageToWaitTask(&taskMsg);
	
}
