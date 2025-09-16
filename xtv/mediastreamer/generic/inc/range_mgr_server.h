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
 * @file   range_mgr_server.h
 * @author shmor
 * @date   Sun Jul  8 15:26:36 2007
 *
 * @brief  range managermanages the camm ranges in a manner of
 *         deciding to activate/release etc them.
 *         for now , the algorithm will be creating of 7 ranges
 *         and activating two concurrently.
 */

#ifndef _RANGE_MGR_SERVER_H_
#define _RANGE_MGR_SERVER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"
#include "ms_types.h"
#include "msm_range.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_REQUESTED_RANGES_NUM     	7	/*!< @brief Allocating in advance 7 ranges     */
#define INVALID_ID                   	0xffffffff   /*!< @brief Invalid id , used for invalid message Q hndl */
#define MAX_NUM_OF_ACTIVE_RANGES     	2	/*!< @brief Concurent active ranges             */
#define INDEX_NOT_FOUND         	0x0000fffeU   /*!< @brief used for range index when not found */
#define RANGE_INFINITY_LENGTH   	ms_max64
#define MAX_RANGES_TO_KEEP              2

#define INC_INDEX_IN_RANGES_ARRAY(index)\
            ((index+1)%(MAX_REQUESTED_RANGES_NUM))

#define DEC_INDEX_IN_RANGES_ARRAY(index)\
             (((index + MAX_REQUESTED_RANGES_NUM) -1) \
             % (MAX_REQUESTED_RANGES_NUM))

#define RANGE_EQUAL_ZERO(range)\
	     ((XI64Equal0(range.low)) && (XI64Equal0(range.high)))


/*****************************************************************************\
    \Callbacks prototypes
\*****************************************************************************/

/* open sesison completed */
typedef void (*OPEN_PLAYBACK_COMPLETE_CALLBACK) (
                                   void                *p_user_data ,
				   MS_STATUS            ms_status) ;
/* close sesison completed */
typedef void (*CLOSE_PLAYBACK_COMPLETE_CALLBACK) (
                                   void                *p_user_data ,
				   MS_STATUS            ms_status) ;
/* update allowed range to play */
typedef void (*RANGE_UPDATE_ACTIVE_BOUNDRIES_CALLBACK)(
                                   void                *p_user_data,
				   MS_PACKET_NUMBER	start_pkt_num ,
				   MS_PACKET_NUMBER	end_pkt_num) ;

typedef void (*RANGE_RESETED_NOTIFY_CALLBACK)(
                                   void                *p_user_data);


/* error notification */
typedef void (*RANGE_ERROR_NOTIFY_CALLBACK)(
    void                    *p_user_data,
    MS_STATUS               ms_status);

/*****************************************************************************\
    \Enumerations prototypes
\*****************************************************************************/

typedef enum _E_RANGE_STATE
{
    E_RANGE_INVALID = 0,

    E_RANGE_INITIAL   ,  /*!< @brief Relevant at the begining and after releasing */
    E_RANGE_REQUESTED ,  /*!< @brief Upon request a  for a range                  */
    E_RANGE_PREPARING ,  /*!< @brief Upon 'prepare' request , as the answer to
			   could be async.                                        */
    E_RANGE_PREPARED  ,  /*!< @brief Upon callback from metadata that the range is
			   prepared                                               */
    E_RANGE_WAITING_TO_BE_ACTIVATED,
                         /*!< @brief A case in which  we want to activate it but
			   it's in a middle of preparing  ...                     */
    E_RANGE_ACTIVATED ,  /*!< @brief Changed upon a callback from metadata that
			   the range is activated.                                */
    E_RANGE_BLOCKED   ,  /*!< @brief for some reason , range couldn't be activated
			   it should be refreshed when it will be ready.....      */
    E_RANGE_INTERNAL_ERROR,
                         /*!< @brief moved to this state once the already requested
			   range returned with some error...,for the meantime ,
			   we're not using correct error handling as the action
			   needed to be taken are not clear (maybe during code
			   review I'll receive more points from ARIEL. (Shali TBD) */
    E_RANGE_LAST
} E_RANGE_STATE;

/*
 * Enum defines the response from range manager server.
 * answers will be send to event manager (secuirty)
 */
typedef enum _RANGE_MGR_SERVER_REQUEST_TYPE
{
    E_RANGE_MGR_SERVER_TYPE_INVALID,
    E_RANGE_MGR_SERVER_OPEN_PLAYBACK ,
    E_RANGE_MGR_SERVER_CLOSE_PLAYBACK ,
    E_RANGE_MGR_SERVER_RANGE_UPDATED ,
    E_RANGE_MGR_SERVER_RANGE_RESETED ,
    E_RANGE_MGR_SERVER_RANGE_ERROR ,
    E_RANGE_MGR_SERVER_TYPE_LAST
}RANGE_MGR_SERVER_REQUEST_TYPE ;

/* Enum defines requests from range manager server */
typedef enum _E_RANGE_MGR_SERVER_MSG_TYPE
{
    E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_INVALID ,         /*!< @brief start point  - invalid range      */
    E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_NEEDED_NOW,       /*!< @brief range is about to be played       */
    E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_WILL_BE_NEEDED ,  /*!< @brief range will be played in the future*/
    E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_CONSUMED ,        /*!< @brief range was fully consumed          */
    E_RANGE_MGR_SERVER_MSG_TYPE_RANGES_NO_LONGER_NEEDED,/*!< @brief ranges could be cleared           */
    E_RANGE_MGR_SERVER_MSG_TYPE_OPEN_PLAYBACK_SESSION , /*!< @brief open playback                     */
    E_RANGE_MGR_SERVER_MSG_TYPE_CLOSE_PLAYBACK_SESSION ,/*!< @brief close playback                    */
    E_RANGE_MGR_SERVER_MSG_TYPE_SET_DIRECTION,          /*!< @brief direction might have changed      */
    E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_PREPARED,         /*!< @brief notification of range prepared    */
    E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_REFRESHED,        /*!< @brief notification of range refreshed   */
    E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_UPDATED,          /*!< @brief notification of range is updated  */
    E_RANGE_MGR_SERVER_MSG_TYPE_NEW_RANGE_AVAIL,        /*!< @brief notification there's a new range we shall use  */
    E_RANGE_MGR_SERVER_MSG_TYPE_SESSION_CLOSED,         /*!< @brief notification of session closed    */
    E_RANGE_MGR_SERVER_MSG_TYPE_TERMINATION,            /*!< @brief termination for camm range manager*/
    E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_LAST              /*!< @brief last entry                        */

} E_RANGE_MGR_SERVER_MSG_TYPE;


/*****************************************************************************\
    \Structure prototypes
\*****************************************************************************/

/* forwared declarion of range manager server for start playback request*/
struct _RANGE_MGR_SERVER; 
/* struct to hold the range boudries                     */
typedef struct _RANGE_BOUNDRIES
{
    MS_PACKET_NUMBER     low;
    MS_PACKET_NUMBER     high;
}RANGE_BOUNDRIES;

/* struct to hold parameters on start playback request   */
typedef struct _REQUEST_START_PLAYBACK
{
    struct _RANGE_MGR_SERVER          *p_range_mgr_server;                   
    OPEN_PLAYBACK_COMPLETE_CALLBACK    open_clbk_func ;
}REQUEST_START_PLAYBACK ;

/* struct to hold parameters on close playback request   */
typedef struct _REQUEST_CLOSE_PLAYBACK
{

    CLOSE_PLAYBACK_COMPLETE_CALLBACK   close_clbk_func ;
}REQUEST_CLOSE_PLAYBACK ;

/* struct to hold parameters on update range  request   */
typedef struct _REQUEST_RANGE_UPDATE
{
    RANGE_BOUNDRIES                    range_boudries ;
}REQUEST_RANGE_UPDATE ;

/* struct to hold parameters on error that occurred   */
typedef struct _REQUEST_RANGE_ERROR
{
    MS_STATUS                  ms_status;
} REQUEST_RANGE_ERROR;

/* struct to hold response data                         */
typedef struct CLIENT_RESPONSE_DATA
{

    RANGE_MGR_SERVER_REQUEST_TYPE    	type ;	                /*!< @brief request type */
    union {
	REQUEST_START_PLAYBACK         	start_playback ;	/*!< @brief start playback parameters */
	REQUEST_CLOSE_PLAYBACK         	close_playback  ;	/*!< @brief close playback parameters */
	REQUEST_RANGE_UPDATE           	update_requested_range ;/*!< @brief update range request     */
	REQUEST_RANGE_ERROR             range_error;            /*!< @brief error encountered     */
    }u;
    MS_STATUS    ms_status ;	/*!< @brief completion status of the request */
    void        *p_user_data ;

}CLIENT_RESPONSE_DATA ;


/** @brief MSM_RANGE_DATA range data */
typedef struct MS_RANGE_DATA
{
    MSM_RANGE_HANDLE   	range_handle;	/*!< @brief A unique handle for this range */

    MS_PACKET_NUMBER   	lowest_pkt_num; /*!< @brief The lowest packet number that is
					   included in the range xoff_t*/
    MS_PACKET_NUMBER   	highest_pkt_num;/*!< @brief The highest packet number
					  that is included in the range.
					  MSM_RANGE_INFINITY_TEMP signifies that this is the last
					  currently available range */
    XI64                lowest_time;   /* lowest packet corresponding time */
    XI64                highest_time;  /* highest packet corresponding time */
    MSM_RANGE_HANDLE	ranges_handles[MAX_REQUESTED_RANGES_NUM]; /*!< @brief activation data */

    uint16_t		ranges_handles_size;/*!< @brief The number of ranges in pranges_handles */

    SYSTEM_STATUS       status;

} MS_RANGE_DATA;

/* holds the ranges data tag and range status */
typedef struct _RANGE_DATA
{
    E_RANGE_STATE  	range_state  ;
    MS_RANGE_DATA     	range_data ;

}RANGE_DATA;


typedef struct _RANGE_MGR_SERVER
{
    XCONNECTION               connection_hndl;                /*!< @brief although could be retrieved from
							       the filter itself , better to cache it here */
    MSM_RANGE_SESSION_HANDLE  session_hndl;                   /*!< @brief session handle to communicate with */

    XBOOL                     is_msm_range_open;              /*!< @brief a boolean which states if the range is open,
                                                                   will be initialized in msm_range_open */

    uint16_t                  main_component_pid;             /*!< @brief pid of video or audio (if no video) */

    int                       current_played_range_index;      /*!< @brief the index in the array specifing
								 the current played ranges (save some iteration.*/
    int                       oldest_range_index ;

    int                       num_of_activated_range ;        /*!< @brief sums the number of activated ranges */

    uint32_t                  last_requested_ranges_sync_num; /*!< @brief timestamp to sync between requested
								ranges and new_range_available notifications */


    XBOOL                     is_forward;                    /*!< @brief caches the current direction of playback */

    RANGE_DATA                ranges_data[MAX_REQUESTED_RANGES_NUM];

    RANGE_BOUNDRIES           requested_range;               /*!< @brief struct to hold min/max range requested */
    RANGE_BOUNDRIES           activated_range;               /*!< @brief active range boundries. save searches and logic. */


    CLIENT_RESPONSE_DATA      client_response;               /*!< @brief relevant for open/close/update_range */

    XI64                      lowest_range_time;             /*!< @brief save the range times from the client for the second activate */
    XI64                      highest_range_time;            /*!< @brief save the range times from the client for the second activate */

}RANGE_MGR_SERVER;



/******************************************************************************
 *                            messages from SECURTY  context             *
 ******************************************************************************/

/* start playback */
typedef struct _START_PLAYBACK_MSG
{

    XCONNECTION                     	 connection_id;
    void                           	*p_user_data ;
    OPEN_PLAYBACK_COMPLETE_CALLBACK 	 callback_func;

} START_PLAYBACK_MSG;


/* stop playback */
typedef struct _STOP_PLAYBACK_MSG
{
    void 				*p_user_data ;
    CLOSE_PLAYBACK_COMPLETE_CALLBACK 	 callback_func;

} STOP_PLAYBACK_MSG;

/* range will soon be needed , prepare it */
typedef struct _RANGE_WILL_BE_NEEDED_MSG
{
    uint16_t            main_component_pid;
    MS_PACKET_NUMBER  	range_start;
    XULONG            	range_length  ;
    XI64                lowest_range_time ;
} RANGE_WILL_BE_NEEDED_MSG;


/* need to play the range now  */
typedef struct _RANGE_NEEDED_NOW_MSG
{
    uint16_t            main_component_pid;
    MS_PACKET_NUMBER 	range_start;
    MS_PACKET_NUMBER 	range_end ;
    XI64                lowest_range_time;
    XI64                highest_range_time;
} RANGE_NEEDED_NOW_MSG;

/* range already consumed , could be freed */
typedef struct _RANGE_CONSUMED_MSG
{
    XULONG      bytes_consumed;

} RANGE_CONSUMED_MSG;

/* change in direction has been made */
typedef struct _RANGE_DIRECTION
{
    XBOOL       is_forward ;
}RANGE_DIRECTION;


/**
 * @brief This message coresponds with cancelReadNeeded.
 *        we don't need a special data members for this
 *        in a meantime.
 */
typedef struct _RANGE_NO_LONGER_NEEDED_MSG
{
    int nothing;

} RANGE_NO_LONGER_NEEDED_MSG;

/* thread terminate  */
typedef struct _TERMINATE_MSG
{
    int nothing ;

} TERMINATE_MSG;

/******************************************************************************
 *                            messages from MD context                        *
 ******************************************************************************/

typedef struct _RANGE_PREPARED_MSG
{
    MSM_RANGE_SESSION_HANDLE    session_hndl ;
    MSM_RANGE_HANDLE_AND_STATUS range_handles_array[MAX_REQUESTED_RANGES_NUM];
    uint16_t 	                num_of_ranges_prepared;
    SYSTEM_STATUS        	status;

}RANGE_PREPARED_MSG;


typedef struct _RANGE_REFRESHED_MSG
{
    MSM_RANGE_REFRESH_DATA      range_data_array[MAX_REQUESTED_RANGES_NUM];
    uint16_t                    num_of_ranges_refreshed;

}RANGE_REFRESHED_MSG;


typedef struct _RANGE_UPDATED_MSG
{
    MSM_RANGE_SESSION_HANDLE    session_hndl;
    MS_RANGE_DATA               range_data_array[MAX_REQUESTED_RANGES_NUM];
    uint16_t                    num_of_ranges_updated;

}RANGE_UPDATED_MSG;

typedef struct _RANGE_NEW_AVAIL_MSG
{
    MSM_RANGE_SESSION_HANDLE    session_hndl;
    uint16_t                    stream_component;
    uint32_t                    sync_num;

}RANGE_NEW_AVAIL_MSG;

typedef struct _SESSION_CLOSED_MSG
{
    SYSTEM_STATUS       status;

}SESSION_CLOSED_MSG ;


/* structure to hold all the above notifications */

/*
 * Think of having two unions in the below structure.
 * one will hold camm security notifications and the other
 * the range notifications (such as refresh) .
 * the plus is that we could speed things , however , we
 * will waste another variable...
 */
typedef struct _RANGE_MGR_SERVER_MESSAGES
{
    E_RANGE_MGR_SERVER_MSG_TYPE  	 type;
    RANGE_MGR_SERVER  			*range_mgr_server;
    union{
	START_PLAYBACK_MSG         	 start_playback_msg;
	STOP_PLAYBACK_MSG          	 stop_playback_msg;
	RANGE_WILL_BE_NEEDED_MSG   	 range_will_be_needed_msg;
	RANGE_NEEDED_NOW_MSG       	 range_needed_now_msg;
	RANGE_NO_LONGER_NEEDED_MSG 	 range_no_longer_needed_msg;
	RANGE_CONSUMED_MSG         	 range_consumed_msg;
	RANGE_DIRECTION            	 range_direction_msg;
	SESSION_CLOSED_MSG	   	 session_closed_msg;
	RANGE_PREPARED_MSG         	 range_prepared_msg;
	RANGE_REFRESHED_MSG        	 range_refreshed_msg;
	RANGE_UPDATED_MSG          	 range_updated_msg;
	RANGE_NEW_AVAIL_MSG          	 range_new_avail_msg;
	TERMINATE_MSG              	 terminage_msg;
   } RangeRequest;

} RANGE_MGR_SERVER_MESSAGES;


/*****************************************************************************\
    \Functions prototypes
\*****************************************************************************/

/**
 * @brief Init range manager's thread/ semaphore
 *
 * @return MS_STATUS_OK if creating thread succeeded , MS_STATUS_ERROR
 *         otherwise
 */
PUBFUNC MS_STATUS RANGE_MGR_SERVER_Init(void) ;

/**
 * @brief term thread and semphore.
 *
 */
PUBFUNC void      RANGE_MGR_SERVER_Term(void);

/**
 * @brief convert state to its correspondig string.
 *
 * @param p_this  - pointer to camm range manager
 * @param state   - index of state print
 *
 * @return range state in a string.
 */
PUBFUNC const char* RANGE_MGR_SERVER_RangeStateToString(
                                const RANGE_MGR_SERVER  *p_this ,
				int                  	 state) ;
/**
 * @brief send direction notification. note that it doesn't
 *        necessary mean that the direction has changed
 *
 * @param p_this    - pointer to camm range manager.
 * @param is_forward - specifies the direction.
 */
PUBFUNC void RANGE_MGR_SERVER_DirectionChange(
                               RANGE_MGR_SERVER *p_this,
			       XBOOL             is_forward) ;


/**
 * @brief RANGE_MGR_SERVER_RangeNeededNow sends a message of
 *        a range needed.
 *
 * @param p_this             - pointer to camm range manager
 * @param main_component_pid - pid of video (or audio if unavailable)
 * @param range_start        - start range needed
 * @param range_end          - end range needed
 */
PUBFUNC void RANGE_MGR_SERVER_RangeNeededNow(
                        RANGE_MGR_SERVER   	*p_this,
			uint16_t                 main_component_pid,
			MS_PACKET_NUMBER      	 range_start,
			MS_PACKET_NUMBER      	 range_end,
			XI64                     lowest_range_time,
			XI64                     highest_range_time);
/**
 * @brief RANGE_MGR_SERVER_RangeConsumed , sends a message
 *        that a certain range was consumed
 *
 * @param p_this          - pointer to camm range manager.
 * @param bytes_consumed  - bytes consumed.
 */

PUBFUNC void RANGE_MGR_SERVER_RangeConsumed(
                        RANGE_MGR_SERVER   	*p_this,
			XULONG                	 bytes_consumed);

/**
 * @brief RANGE_MGR_SERVER_RangeWillBeNeeded sends a message that
 *        a certain range will be needed soon. (result of new packet offset)
 *
 * @param p_this             - pointer to range manager
 * @param main_component_pid - pid of video (or audio if unavailable)
 * @param range_start        - start range
 * @param range_length       - range length
 * @param lowest_range_time  - first packet time to present
 */
PUBFUNC void RANGE_MGR_SERVER_RangeWillBeNeeded(
                        RANGE_MGR_SERVER   	*p_this,
			uint16_t                 main_component_pid,
			MS_PACKET_NUMBER      	 range_start,
			XULONG                	 range_length ,
			XI64                     lowest_range_time);


/**
 * @brief sends  a message that ranges should be discarded
 *        th method is called upon both reset/cancel_read_needed
 *
 * @param p_this - pointer to range manager
 */
PUBFUNC void RANGE_MGR_SERVER_RangesNoLongerNeeded(
                        RANGE_MGR_SERVER   	*p_this);

/**
 * @brief RANGE_MGR_SERVER_OpenPlayback sends a message
 *        to range managerof playback session open
 *
 * @param p_this         - pointer to range manager
 * @param connection_id   - Connection ID
 * @param p_user_data       - cookie
 * @param func_clbk       - callback function to return too when open ends.
 */
PUBFUNC void RANGE_MGR_SERVER_OpenPlayback(
                           RANGE_MGR_SERVER 			*p_this ,
			   XCONNECTION         			 connection_id,
			   void               			*p_user_data,
			   OPEN_PLAYBACK_COMPLETE_CALLBACK 	 func_clbk) ;
/**
 * @brief RANGE_MGR_SERVER_ClosePlayback sends a message
 *        to range managerof playback session close
 *
 * @param p_this   - pointer to camm range manager.
 * @param p_user_data - use cookie
 * @param func_clbk - callback function to be called when the session
 *                   is closed.
 */

PUBFUNC void RANGE_MGR_SERVER_ClosePlayback(
                           RANGE_MGR_SERVER 			*p_this,
			   void               			*p_user_data,
			   CLOSE_PLAYBACK_COMPLETE_CALLBACK 	 func_clbk);



/************* function to be called from the range mgr server. *******/

/**
 * @brief RANGE_MGR_SERVER_SendRangePrepared called from camm range
 *        once a certain range is prepared. (upon prepared callback).
 *        the RANGE_MGR_SERVER_SendRangePrepared function will simply
 *        call the camm range to handle the prepared range.
 *        The range managergoal here is just an intermediator.
 * @param p_this              - pointer to camm range manager.
 * @param session_hndl         - playback session handle
 * @param p_range_handle_array- pointer to prepared array range's indecies
 * @param num_of_ranges_prepared - number of prepared arrays.
 * @param status              - status of the prepared request.
 */


PUBFUNC void RANGE_MGR_SERVER_SendRangePrepared(
                                    RANGE_MGR_SERVER          	*p_this,
				    MSM_RANGE_SESSION_HANDLE     session_hndl,
				    const MSM_RANGE_HANDLE_AND_STATUS *p_range_handle_array,
				    uint16_t	                 num_of_ranges_prepared,
				    SYSTEM_STATUS        	 status);

/**
 * @brief RANGE_MGR_SERVER_SendRangeRefrehsed called from camm range
 *        once a certain range is refreshed. (upon refreshed callback).
 *        the RANGE_MGR_SERVER_SendRangeRefrehsed function will simply
 *        call the camm range to handle the refreshed range.
 *        The range managergoal here is just an intermediator.
 * @param p_this              - pointer to camm range manager.
 * @param session_hndl         - playback session handle
 * @param p_refresh_data_array   - pointer to prepared array range's indecies
 * @param num_of_ranges_updated  - number of updated ranges.
 */

PUBFUNC void RANGE_MGR_SERVER_SendRangeRefrehsed(
                                    RANGE_MGR_SERVER           	*p_this,
				    MSM_RANGE_SESSION_HANDLE     session_hndl,
				    const MSM_RANGE_REFRESH_DATA *p_refresh_data_array,
				    uint16_t		         num_of_ranges_refreshed);
/**
 * @brief RANGE_MGR_SERVER_SendRangeUpdated called from camm range
 *        once a certain range is updated. (upon updated callback).
 *        the RANGE_MGR_SERVER_SendRangeUpdated function will simply
 *        call the camm range to handle the updated range.
 *        The range managergoal here is just an intermediator.
 * @param p_this              - pointer to range manager server object.
 * @param session_hndl         - playback session handle
 * @param p_ranges_array        - pointer to prepared array range's indecies
 * @param num_of_ranges_updated  - number of updated ranges.
 */
PUBFUNC void RANGE_MGR_SERVER_sendRangeUpdated(
                                    RANGE_MGR_SERVER           	*p_this,
				    MSM_RANGE_SESSION_HANDLE     session_hndl,
				    const MS_RANGE_DATA         *p_ranges_array,
				    uint16_t	                 num_of_ranges_updated);

/**
 * @brief RRANGE_MGR_SERVER_SendNewRangeAvailable called from camm range
 *        once there is a new range available for the range we already
 *         requested previously (?? or maybe always in near live?) .
 * @param p_this              - pointer to range manager server object.
 * @param session_hndl        - playback session handle
 * @param stream_component    - stream component for which there is a new range
 * @param sync_number         - timestamp to sync with ranges_requested callback.
 */
PUBFUNC void RANGE_MGR_SERVER_SendNewRangeAvailable(
                                    RANGE_MGR_SERVER           	*p_this,
				    MSM_RANGE_SESSION_HANDLE     session_hndl,
				    uint16_t                     stream_component,
				    uint32_t	                 sync_number);


/**
 * @brief RANGE_MGR_SERVER_SendSessionClosed
 * @param p_this              - pointer to range manager server object.
 */
PUBFUNC void RANGE_MGR_SERVER_SendSessionClosed(
                                    RANGE_MGR_SERVER 	*p_this,
				    SYSTEM_STATUS        sysStatus);

/**
 * @brief RANGE_MGR_SERVER_SessionHasBeenOpened - notification that the
 *        session has been opened  .
 *
 * @param p_this     - pointer to camm range manager
 * @param ms_status   - request status.
 */

PUBFUNC void RANGE_MGR_SERVER_SessionHasBeenOpened(
                                    RANGE_MGR_SERVER   	*p_this ,
				    MS_STATUS            status) ;
/**
 * @brief RANGE_MGR_SERVER_SessionHasBeenClosed - notification that the
 *        session has been closed  .
 *
 * @param p_this     - pointer to camm range manager
 * @param ms_status   - request status.
 */

PUBFUNC void RANGE_MGR_SERVER_SessionHasBeenClosed(
                                    RANGE_MGR_SERVER   	*p_this ,
				    MS_STATUS            status) ;


/**
 * @brief RANGE_MGR_SERVER_RangesHasBeenRequested called once
 *        the range has been requested.
 *        Note : consider removing this function as all we need
 *               could be out parameter.
 *
 * @param p_this                  - pointer to camm range manager.
 * @param num_of_ranges_requested - number of ranges requested.
 * @param ms_status               - request statue
 */
PUBFUNC void RANGE_MGR_SERVER_RangesHasBeenRequested(
                                    RANGE_MGR_SERVER 	*p_this,
				    int                  num_of_ranges_requested,
				    MS_STATUS            ms_status) ;

/**
 * @brief RANGE_MGR_SERVER_RangesHasBeenPrepared - notification when a range/s
 *        is/are prepared.
 *        for the meantime , nothing to do.
 * @param p_this                 - pointer to camm range manager
 * @param num_of_ranges_prepared - number of prepared ranges.
 * @param ms_status              - request status .
 */
PUBFUNC void RANGE_MGR_SERVER_RangesHasBeenPrepared(
                                   RANGE_MGR_SERVER 	*p_this,
				   int                 	 num_of_ranges_prepared,
				   MS_STATUS           	 ms_status) ;

/**
 * @brief RANGE_MGR_SERVER_RangesHasBeenActivated notifies
 *        that a range/s is/are activated.
 *        Note : consider removing this function as all we need
 *               could be out parameter.
 *
 * @param p_this                 - pointer to camm range manager
 * @param num_of_ranges_activated- number of activated range.
 * @param ms_status              - request status.
 */
PUBFUNC void RANGE_MGR_SERVER_RangesHasBeenActivated(
                                    RANGE_MGR_SERVER 	*p_this,
				    int                  num_of_ranges_activated,
				    MS_STATUS            ms_status) ;
/**
 * @brief Range notifies manager of range was deactivated.
 * @param p_this
 * @param deactivated_range_index
 *
 * @temporal synchronous, immediate
 * @sa
 */
PUBFUNC void RANGE_MGR_SERVER_rangeHasBeenDeactivated(
                                   RANGE_MGR_SERVER 	*p_this,
				   int     		 deactivated_range_index) ;

/**
 * @brief RANGE_MGR_SERVER_rangesHasBeenReleased notifies ranges released
 *
 * @param p_this                - pointer to range manager
 * @param num_of_ranges_released- number of released ranges.
 * @param ms_status             - release status.
 */
PUBFUNC void RANGE_MGR_SERVER_rangesHasBeenReleased(
                                    RANGE_MGR_SERVER 	*p_this,
				    int                  num_of_ranges_released,
				    MS_STATUS            ms_status);
 /**
 * @brief RANGE_MGR_SERVER_RangesHasBeenRefreshed called once a refresh
 *        to existing ranges is made.
 *        Note : consider removing this function as all we need
 *               could be out parameter.
 *
 * @param p_this      - pointer to range manager
 * @param ms_status   - status of the refresh.
 */
PUBFUNC void RANGE_MGR_SERVER_RangesHasBeenRefreshed(
                                    RANGE_MGR_SERVER 	*p_this,
				    MS_STATUS            ms_status) ;
/**
 * @brief RANGE_MGR_SERVER_RangesHasBeenUpdated returns once update
 *        is made. we'll simply update the security of the new active ranges
 *
 * @param p_this              - pointer to camm range manager
 * @param ms_status           - status of the update
 */
PUBFUNC void RANGE_MGR_SERVER_RangesHasBeenUpdated(
                                    RANGE_MGR_SERVER 	*p_this,
				    MS_STATUS            ms_status);



PUBFUNC void  RANGE_MGR_SERVER_RegPlayRangeNotify (
    _in_ RANGE_UPDATE_ACTIVE_BOUNDRIES_CALLBACK fn_range_notify);

PUBFUNC void RANGE_MGR_SERVER_ReqResetRangeNofity(
    _in_ RANGE_RESETED_NOTIFY_CALLBACK fn_range_reset_notify);

/**
 * @brief Error notification , this method is not used
 */
PUBFUNC void  RANGE_MGR_SERVER_RegErrorNotify(
    _in_ RANGE_ERROR_NOTIFY_CALLBACK 	fn_range_error_notify) ;

#endif
