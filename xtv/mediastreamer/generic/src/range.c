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
 * @file   range.c
 * @author shmor
 * @date   Wed Jul 18 16:37:48 2007
 * 
 * @brief  'range' intends to support a single ranges state and 
 *         be the coordinator between range_mgr_server and MDI.
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/


#include "msm_range.h"
#ifdef MSM_RANGE_SIMULATOR
#include "msm_range_sim.h" /* replaces all MSM_RANGE calls with MSM_RANGE_SIM calls */
#endif

/* project include files */
#include "xdebug.h"
#include "ms_xdebug.h"
#include "ms_port.h"
#include "ms_utils.hpp" 		/* for XI64 functions */
#include "xi64_conversion.h"
#include "initerm.hpp"
#include "range_mgr_server.h"
#include "range.h"
#include "ms_common.hpp"
 
#include <string.h> /* memset, memcpy, strlen */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#define TIME_TO_WAIT_ON_SYNC_SEMAPHORE 100000 /*!< @brief timeout to wait
						to a response from metadata on 
						request/activate/release ranges
						request.*/
#define FIXED_STREAM_COMPONENT_PID_FOR_MSM_RANGE         (1)


/*****************************************************************************\
    \Static variables  prototypes
\*****************************************************************************/

static void     *RangeSyncSemaphore  = XNULL     ; 
static uint32_t  RangeMsgQHandle     = INVALID_ID; 
static void*     RangeMiddleQueueSem = NULL      ; 


/*****************************************************************************\
    \Static structures prototypes, used for "SYNC" MSM_RANGE calls.
\*****************************************************************************/

/*
 * The below structures are used to fill the callbacks from MDI.
 */

/* requested ranges information */
static  struct{
    MSM_RANGE_SESSION_HANDLE    session_hndl; 
    MS_RANGE_DATA               ranges_array [MAX_REQUESTED_RANGES_NUM];
    uint16_t	                ranges_array_size ; 
    uint32_t                    sync_num;
    MSM_RANGE_USER_COOKIE       cookie;
    SYSTEM_STATUS	        status;
}RequestedArrayInfo; 

/* activated ranges information */
static  struct{
    MSM_RANGE_SESSION_HANDLE    session_hndl; 
    MSM_RANGE_HANDLE_AND_STATUS ranges_array [MAX_REQUESTED_RANGES_NUM];
    uint16_t	                ranges_array_size ; 
    MSM_RANGE_USER_COOKIE       cookie;
    SYSTEM_STATUS	        status;
}ActivatedArrayInfo; 

/* released ranges information */
static  struct{
    MSM_RANGE_SESSION_HANDLE    session_hndl; 
    MSM_RANGE_HANDLE_AND_STATUS ranges_array [MAX_REQUESTED_RANGES_NUM];
    uint16_t	                ranges_array_size ; 
    MSM_RANGE_USER_COOKIE       cookie;
    SYSTEM_STATUS	        status;
}ReleasedArrayInfo; 

/* activation data ranges information */
static struct {
    MSM_RANGE_SESSION_HANDLE    session_hndl; 
    MSM_RANGE_ACTIVATION_DATA   ranges_array [MAX_REQUESTED_RANGES_NUM];
    uint16_t	                ranges_array_size ; 
    MSM_RANGE_USER_COOKIE       cookie;
    SYSTEM_STATUS	        status;
}ActivationDataArrayInfo; 


/*****************************************************************************\
    \Type definitions
\*****************************************************************************/


/* prepared ranges information */
typedef struct {
    MSM_RANGE_SESSION_HANDLE    session_hndl; 
    MSM_RANGE_HANDLE_AND_STATUS ranges_array [MAX_REQUESTED_RANGES_NUM];
    uint16_t	                ranges_array_size ; 
    SYSTEM_STATUS	        status;
}PreparedArrayInfo; 

/* refreshed ranges information */
typedef struct {
    MSM_RANGE_SESSION_HANDLE    session_hndl; 
    MSM_RANGE_REFRESH_DATA      ranges_array [MAX_REQUESTED_RANGES_NUM];
    uint16_t	                ranges_array_size ; 
}RefreshedArrayInfo; 

/* updated  ranges information */
typedef struct {
    MSM_RANGE_SESSION_HANDLE    session_hndl; 
    MS_RANGE_DATA               ranges_array [MAX_REQUESTED_RANGES_NUM];
    uint16_t	                ranges_array_size ; 
}UpdatedArrayInfo; 

/* new range available information */ 
typedef struct {
    MSM_RANGE_SESSION_HANDLE    session_hndl; 
    uint16_t         	        stream_component;
    uint32_t                    sync_number;
}NewRangeInfo;

/* session closed information */
typedef struct {
    SYSTEM_STATUS	        status;
}SessionClosedInfo; 

/* corresponding enum to follow the above structures */
typedef enum {
    RESPONSE_TYPE_INVALID,
    RESPONSE_TYPE_PREPARED,
    RESPONSE_TYPE_REFRESHED,
    RESPONSE_TYPE_UPDATED,
    RESPONSE_TYPE_NEW_RANGE, 
    RESPONSE_TYPE_SESSION_CLOSED,
    RESPONSE_TYPE_TERMINATE,
    RESPONSE_TYPE_LAST
}RESPONSE_TYPE; 

/* struct to hold messages from MDI to intermidiate thread */
typedef struct _RESPONSE_MESSAGES
{  
    RESPONSE_TYPE        	 type;
    RANGE_MGR_SERVER  		*range_mgr_server; 
    union{
	UpdatedArrayInfo         updated_array_info_msg   ;  
	NewRangeInfo             new_range_info_msg;
	RefreshedArrayInfo       refreshed_array_info_msg ;
	PreparedArrayInfo        prepared_array_info_msg  ; 
	SessionClosedInfo        session_closed_info_msg  ; 
   }rangeResponse; 

}RESPONSE_MESSAGES;


/*****************************************************************************\
    \Private function prototypes
\*****************************************************************************/

#ifdef MSM_RANGE_SIMULATOR
void msm_range_init() ; 
void msm_range_term() ;  
#endif

/** 
 * @brief RangeListenersRegister registers to MDI on 
 *        request/prepare/activate etc ranges. 
 */
PRVFUNC void      RangeListenersRegister(void); 

/*****************************************************************************\
    \change FSM just before calling MDI
\*****************************************************************************/

/** 
 * @brief RangeFSM_HandleRequestRanges changes ranges state if needed,
 *        requests MDI for a range/s .
 *        
 * @param p_this                  - pointer ot range manager
 * @param pid                     - stream pid for MSM_RANGE
 * @param index_to_start          - index indicating the place in the array 
 *                                  to request a range from 
 * @param num_of_ranges_ro_request- number of ranges to request
 * @param range_start             - range start packet number
 * @param range_end               - range end packet number
 * @param direction               - playing direction 
 * 
 * @return MS_STATUS_OK if the request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandleRequestRanges(
                                 RANGE_MGR_SERVER     	*p_this, 
				 uint16_t                pid,
				 unsigned int            index_to_start,
				 uint16_t                num_of_ranges_ro_request,
				 MS_PACKET_NUMBER        range_start ,
				 MS_PACKET_NUMBER        range_end ,
				 MSM_RANGE_DIRECTION     direction,
				 uint16_t 		*num_requested_range); 

/** 
 * @brief RangeFSM_HandlePrepareRanges changes ranges state if needed , 
 *        requests MDI to prepare a range/s
 * 
 * @param p_this               - pointer to range manager
 * @param index_to_start         - index indicating the place in the array 
 *                               to prepare. 
 * @param num_of_ranges_to_prepare - number of ranges to prepare.
 * 
 * @return MS_STATUS_OK if the prepare request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandlePrepareRanges(
                                 RANGE_MGR_SERVER     	*p_this,
				 unsigned int            index_to_start , 
				 uint16_t                num_of_ranges_to_prepare); 

/** 
 * @brief RangeFSM_HandlePreparedRanges changes ranges state if needed , 
 *        requests MD to continue the logic if needed (e.g. activate ). 
 *        this function is called from our context as a result of range prepared 
 *        response from MD. 
 *        the MD is calling range prepared , we send it to our task (vie intermediate)
 * 
 * @param p_this               - pointer to range manager
 * @param index_to_start         - index indicating the prapred index in the array 
 * @param p_ranges_array          - An array of prepared array handles.
 * @param ranges_array_size      - The number of prepared ranges 
 * 
 * @return MS_STATUS_OK if the prepared succeeded .MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandlePreparedRanges(
                                 RANGE_MGR_SERVER 		*p_this,
				 unsigned int	         	 index_to_start , 
				 MSM_RANGE_HANDLE_AND_STATUS 	*p_ranges_array ,
				 int 			 	 ranges_array_size) ;

/** 
 * @brief RangeFSM_HandleActivateRanges changes ranges state if needed , 
 *        requests MDI to activate a range/s
 * 
 * @param p_this               - pointer to range manager
 * @param index_to_start         - index indicating the place in the array 
 *                               to activate. 
 * @param num_of_ranges_to_activate- number of ranges to activate 
 * 
 * @return MS_STATUS_OK if the activate request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandleActivateRanges (
                                 RANGE_MGR_SERVER     	*p_this,
				 unsigned int            index_to_start,
				 uint16_t                num_of_ranges_to_activate);


/** 
 *  @brief This callback function notifies the client that there is an update
 *         to an existing range. here we deal with only one range .
 *         NOTE: never tested this function...
 * 
 * @param p_this            - pointer to range manager.
 * @param index_to_start        - indext to update
 * @param p_range_to_update     - new range to update by.
 * 
 */
PRVFUNC void  RangeFSM_HandleUpdatedRanges(
                                   RANGE_MGR_SERVER 	*p_this, 
				   unsigned int       	 index_to_start ,
				   MS_RANGE_DATA 	*p_range_to_update);

/** 
 * @brief RangeFSM_HandleReleaseRanges changes ranges state if needed , 
 *        requests MDI to release a range/s
 * 
 * @param p_this                   - pointer to range manager
 * @param index_to_start           - index indicating the place in the array 
 *                                   to release. 
 * @param num_of_ranges_to_release - number of ranges to release
 * 
 * @return MS_STATUS_OK if the release request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandleReleaseRanges(
                                 RANGE_MGR_SERVER     	*p_this,
				 unsigned int            index_to_start,
				 uint16_t                num_of_ranges_to_release);
/** 
 * @brief callback from metadata called on our thread , 
 *        requesing us to recall the activated ranges.
 *        this call from metada is done only on an already activated ranges. 
 *        we will first request to activate the needed ranges and finally , 
 *        update the range towards security. 
 * 
 * @param p_this         - pointer to range manager
 * @param index_to_refresh - specific one index to refresh
 * 
 * @return MS_STATUS_OK if the refresh request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandleRefreshedActivatedRanges(
                                 RANGE_MGR_SERVER 	*p_this ,
				 unsigned int          	 index_to_refresh) ;

/** 
 * @brief callback from metadata reqeusting us to prepare the already
 *        prepared/activated ranges. 
 *        we'll call the metadata to prepare the ranges , and update
 *        the range_mgr_server that the active range has been changed. 
 *  
 * @param p_this         - pointer to range manager
 * @param index_to_refresh - specific one index to refresh
 * 
 * @return MS_STATUS_OK if the refresh request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandleRefreshedPreparedRanges(
                                 RANGE_MGR_SERVER 	*p_this ,
				 unsigned int          	 index_to_refresh) ;


/*****************************************************************************\
    \requests from MDI (request/prepare/release/activate etc....) 
\*****************************************************************************/

/** 
 * @brief RangesSyncRequest reqeusts ranges from MDI . the request 
 *        is blocked on semaphore. (simulates synchronous call). 
 * @param session_hndl   - A session handle for the playback
 * @param stream_component - A stream component (elementary stream pid).
 * @param range_start      - The position (in packets) to start
 *             		    looking for ranges. This position will be included 
 *                          in the first returned range. If direction is forward, 
 *                          range_start is the lowest packet number to be
 *		            included in the ranges.
 *			    If direction is backward, range_end is the highest
 *			    packet number to be included in the ranges.
 * @param range_end        - The position (in packets) till which we
 *   			    need to look for ranges. This position may be included 
 *                          in the last returned range. If direction is forward, 
 *			    range_end is the highest packet number to be
 *			    included in the ranges.
 *			    If direction is backward, range_end is the lowest
 *			    packet number to be included in the ranges.
 * @param direction       - Playing direction, either forward or backward. 
 *                          If forward, range_start must be smaller than range_end.
 *			    If backward, range_start must be bigger than range_end
 * @param num_of_ranges_ro_request - The maximal number of requested ranges.
 *			    If the maximal number of ranges is returned, they may not 
 *                          cover all the requested range.
 * @return MS_STATUS_OK if the 'request' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS RangesSyncRequest( 
                                 MSM_RANGE_SESSION_HANDLE 	session_hndl,
				 uint16_t                 	stream_component,
				 MS_PACKET_NUMBER         	range_start,
				 MS_PACKET_NUMBER         	range_end,
				 MSM_RANGE_DIRECTION      	direction,
				 uint16_t                 	num_of_ranges_ro_request);

/** 
 * @brief RangesSyncActivate reqeusts ranges from MDI . the request 
 *        is blocked on semaphore. (simulates synchronous call). 
 * 
 * @param session_hndl     - A session handle for the playback session
 * @param p_active_ranges_array- All the ranges that should be activated.
 *	                      The ranges are activated in the order of appearance. 
 *      		      It should be noted that all the given ranges may not be activated at
 *       		      once. In such a case, the first ranges are activated.
 * @param ranges_array_size   - The number of activated ranges
 * 
 * @return MS_STATUS_OK if the 'activate' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS RangesSyncActivate(
                                 MSM_RANGE_SESSION_HANDLE 	 session_hndl,
				 MSM_RANGE_HANDLE        	*p_active_ranges_array,
				 uint16_t		  	 ranges_array_size) ; 

/** 
 * @brief RangesSyncRelease reqeusts ranges from MDI . the request 
 *        is blocked on semaphore. (simulates synchronous call). 
 * 
 * @param session_hndl       - A session handle for the playback session
 * @param p_released_ranges_array - An array of range handles to release
 * @param ranges_array_size      - The number of ranges to release.
 * 
 * @return MS_STATUS_OK if the 'release' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS RangesSyncRelease (
                                 MSM_RANGE_SESSION_HANDLE 	 session_hndl,
				 MSM_RANGE_HANDLE        	*p_released_ranges_array,
				 uint16_t		  	 ranges_array_size) ; 

/** 
 * @brief RangesPrepare , requests to prepare ranges. the method is called
 *        without waiting for response. response will come asynchronously 
 *        via a callback function. 
 * 
 * @param session_hndl        - A session handle for the playback session
 * @param p_prepared_ranges_array - An array of range handles to prepare
 * @param ranges_array_size      - The number of ranges to prepare.
 * 
 * @return MS_STATUS_OK if the 'prepare' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS RangesPrepare( MSM_RANGE_SESSION_HANDLE 	 session_hndl,
				 MSM_RANGE_HANDLE        	*p_prepared_ranges_array,
				 uint16_t		  	 ranges_array_size);

/*****************************************************************************\
    \Handles Callback from MDI in our thread
\*****************************************************************************/

/** 
 * @brief HandleRangesRequestResponse is called from range_mgr_server thread 
 *        , and will handle the request response. 
 *        (change state to E_RANGE_REQUESTED etc.)
 * 
 * @param p_this             - pointer to range manager. 
 * @param index_to_start         - start index in the ranges array to address to.
 * @param p_actual_num_requested - returned requested succeeded number.
 * 
 * @return MS_STATUS_OK if the 'request' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS HandleRangesRequestResponse(
                                 RANGE_MGR_SERVER 	*p_this,
				 unsigned int            index_to_start,
				 uint16_t           	*p_actual_num_requested); 
/** 
 * @brief HandleRangesRequestResponse is called from range_mgr_server thread 
 *        , and will handle the release response. 
 *        (change state to E_RANGE_RELEASED etc.)
 * 
 * @param p_this            - pointer to range manager. 
 * @param index_to_start        - start index in the ranges array to address to.
 * @param p_actual_num_released - returned released succeeded number. 
 * 
 * @return MS_STATUS_OK if the 'release' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS HandleRangesReleaseResponse(
                                 RANGE_MGR_SERVER   	*p_this,
				 unsigned int          	 index_to_start ,
				 uint16_t             	*p_actual_num_released); 

/** 
 * @brief HandleRangesActivateResponse is called from range_mgr_server thread 
 *        , and will handle the activate range response. 
 *        (change state to E_RANGE_ACTIVATED etc.)
 * 
 * @param p_this            - pointer to range manager. 
 * @param index_to_start        - start index in the ranges array to address to.
 * @param p_actual_num_activated- returned activated succeeded number. 
 * 
 * @return MS_STATUS_OK if the 'activate' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */

PRVFUNC MS_STATUS HandleRangesActivateResponse(
                                 RANGE_MGR_SERVER     	*p_this ,
				 unsigned int            index_to_start,
				 uint16_t               *p_actual_num_activated); 

/*****************************************************************************\
    \Callback from MDI function prototypes
\*****************************************************************************/


/** 
 * @brief callback from metadata that a playback session is opened. 
 *        we'll notify the range_mgr_server so a ranges could 
 *        be reqeusted 
 * 
 * @param session_hndl  - A session handle for the playback session.
 * @param MCM_handle      - An MCM handle sent with the call to
 *                          MSM_RANGE_OpenPlaybackSession.
 * @param cookie          - The cookie sent with the call to 
 *       	            MSM_RANGE_OpenPlaybackSession
 * @param status          - MSM_RANGE_STATUS_OK If successful a session handle was
 *                          allocated.
 *
 */
PRVFUNC void MSM_PlaybackSessionOpenedClbk(
                                 MSM_RANGE_SESSION_HANDLE    	session_hndl,
				 MCM_MEDIACONN_HANDLE        	MCM_handle,
				 MSM_RANGE_USER_COOKIE       	cookie,
				 SYSTEM_STATUS	             	sys_status);

/** 
 * @brief callback from metadata that the session has been closed.
 *        send message to ourselves to handle it from our context.
 * 
 * @param session_hndl  - A session handle for the playback session.
 * @param cookie          - The cookie sent with the call to 
 *       	            MSM_RANGE_OpenPlaybackSession
 * @param status          - MSM_RANGE_STATUS_OK If successful a session handle was
 *                          allocated.
 */
PRVFUNC void MSM_PlaybackSessionClosedClbk(
                                 MSM_RANGE_SESSION_HANDLE   	session_hndl,
				 MSM_RANGE_USER_COOKIE      	cookie,
				 SYSTEM_STATUS              	status); 

/** 
 * @brief callback from metadata with the requested range . simply fill 
 *        RequestedArrayInfo struct and hanlde it from our thread
 * 
 * @param session_hndl  - A session handle for the playback session.
 * @param p_ranges_array    - An array of ranges and their data.
 *                          The ranges are in order of position, with the
 *			    closest to the packet specified first.
 *			
 * @param ranges_array_size - The number of ranges in p_ranges_array
 * @param sync_num        - A unique number used for synchronization between 
 *                          the time this listener is received and the time 
 *			    MSM_RANGE_NEW_RNG_AVAIL_LISTENER is received.
 * @param cookie          - The cookie sent with the call to MSM_RANGE_OpenPlaybackSession
 * @param status          - MSM_RANGE_STATUS_OK Ranges data was calculated successfully.
 */
PRVFUNC void MSM_RangeRequestedClbk( 
                                 MSM_RANGE_SESSION_HANDLE   	 session_hndl,
				 MSM_RANGE_DATA	            	*p_ranges_array,
				 uint16_t	            	 ranges_array_size,
				 /* SM: sync_number is for refresh race */
				 uint32_t                   	 sync_num,
				 MSM_RANGE_USER_COOKIE	    	 cookie,
				 SYSTEM_STATUS	            	 status); 

/** 
 * @brief callback from metadata with the prepared range .send a message 
 *        to handle this from our context 
 * @param session_hndl       - A session handle for the playback session.
 * @param p_ranges_array        - An array of ranges and their data.
 *                              The ranges are in order of position, with the
 *			        closest to the packet specified first.
 * @param num_of_ranges_prepared - The number of ranges in p_ranges_array
 * @param cookie              - The cookie sent with the call to MSM_RANGE_OpenPlaybackSession
 * @param status              - MSM_RANGE_STATUS_OK Ranges data was calculated successfully.
 */
PRVFUNC void MSM_RangePreparedClbk(  
                                 MSM_RANGE_SESSION_HANDLE     	 session_hndl,
				 MSM_RANGE_HANDLE_AND_STATUS 	*p_ranges_array,
				 uint16_t	             	 num_of_ranges_prepared,
				 MSM_RANGE_USER_COOKIE	     	 cookie,
				 SYSTEM_STATUS	             	 status);

/** 
 * @brief notification upon range released. 
 *        note that all simultaneity released ranges should come 
 *        in one callback . 
 * 
 * @param session_hndl      - session handle . 
 * @param p_ranges_array    - response array. 
 * @param ranges_array_size - array size. 
 * @param cookie            - range manager object. 
 * @param status            - released status. 
 */
PRVFUNC void MSM_RangeReleasedClbk (MSM_RANGE_SESSION_HANDLE     session_hndl,
			    MSM_RANGE_HANDLE_AND_STATUS *p_ranges_array,
			    uint16_t		     	 ranges_array_size,
			    MSM_RANGE_USER_COOKIE	 cookie,
			    SYSTEM_STATUS	         status);

/** 
 * @brief This callback function notifies the client that there is a new range
 *
 * @param session_hndl      - A session handle for the playback session.
 * @param stream_component    - A stream component (elementary stream pid) 
 *                             that the new range is relevant for.
 * @param sync_number        - A unique number used for synchronization between 
 *	                       the time this listener is received and the time 
 *			       MSM_RANGE_REQUESTED_LISTENER is received.
 * @param cookie             - The cookie sent with the call to 
 *                             MSM_RANGE_OpenPlaybackSession
 */
PRVFUNC void MSM_RangeNewAvailableClbk(
                               MSM_RANGE_SESSION_HANDLE session_hndl,
			       uint16_t 		stream_component,
			       uint32_t 		sync_number,
			       MSM_RANGE_USER_COOKIE 	cookie );
/** 
 * @brief  This callback function notifies the client that there is an update
 *         to an existing range
 *         SM TBD: the ranges to update should be activated/waiting to be activated
 *         already ? 
 *         in such case there could be only max of two such ranges....
 * 
 * @param session_hndl    - A session handle for the playback session.
 * @param p_ranges_array     - An array of ranges and their data.
 *                           The ranges are in order of position, with the
 *			     closest to the packet specified first.
 * @param ranges_array_size  - The number of ranges in p_ranges_array
 * @param cookie           - The cookie sent with the call to 
 *                           MSM_RANGE_OpenPlaybackSession
 */
PRVFUNC void MSM_RangeUpdatedClbk(  
                               MSM_RANGE_SESSION_HANDLE  session_hndl,
			       MSM_RANGE_DATA		*p_ranges_array,
			       uint16_t		 	 ranges_array_size,
			       MSM_RANGE_USER_COOKIE	 cookie); 

/** 
 * @brief callback from metada upon range activate request ...
 *        
 * @param session_hndl    - A session handle for the playback session.
 * @param p_ranges_array     - An array of ranges and their data.
 *                           The ranges are in order of position, with the
 *			     closest to the packet specified first.
 * @param ranges_array_size  - The number of ranges in p_ranges_array
 * @param cookie           - The cookie sent with the call to 
 *                           MSM_RANGE_OpenPlaybackSession
 * @param status           - MSM_RANGE_STATUS_OK Ranges data was calculated
 *                           successfully.
 */
PRVFUNC void MSM_RangeActivatedClbk( 
                               MSM_RANGE_SESSION_HANDLE    	 session_hndl,
			       MSM_RANGE_HANDLE_AND_STATUS 	*p_ranges_array,
			       uint16_t		    	 	 ranges_array_size,
			       MSM_RANGE_USER_COOKIE	    	 cookie,
			       SYSTEM_STATUS	  		 status); 

/** 
 * @brief This callback function notifies the client that it should 
 *        re-prepare (or only re-activate) the specified ranges.
 * 
 * @param session_hndl 
 * @param pRange_handle_array 
 * @param range_handle_array_size 
 * @param cookie 
 */
PRVFUNC void MSM_RangeRefreshedClbk  (
                        MSM_RANGE_SESSION_HANDLE  	 session_hndl,
			MSM_RANGE_REFRESH_DATA	 	*p_refresh_data_array,
			uint16_t		  	 num_of_ranges_to_refresh,
			MSM_RANGE_USER_COOKIE	  	 cookie);

/** 
 * @brief 
 * 
 * @param session_hndl 
 * @param p_ranges_array 
 * @param ranges_array_size 
 * @param cookie 
 * @param status 
 */
PRVFUNC void MSM_RangeReleasedClbk (MSM_RANGE_SESSION_HANDLE     session_hndl,
			MSM_RANGE_HANDLE_AND_STATUS *p_ranges_array,
		        uint16_t		     ranges_array_size,
			MSM_RANGE_USER_COOKIE	     cookie,
				    SYSTEM_STATUS	             status);


/*****************************************************************************\
    \helper private functions. prototype.
\*****************************************************************************/

/** 
 * @brief RANGE_ResetEntry will reset specific range entry. 
 * 
 * @param p_this        - pointer to range manager
 * @param index_to_reset- specific index to reset.
 */
PRVFUNC void   RANGE_ResetEntry( RANGE_MGR_SERVER 	*p_this,
				 int 			 index_to_reset);

 
/** 
 * @brief BlockUntilSemaphoreReleased - simply sync with semaphore...
 * 
 * @param timeoutToWaitOnSemaphoreInSec - waiting timeout. 
 * 
 * @return MS_STATUS_OK if succeeded , MS_STATUS_ERROR otherwise.
 */
PRVFUNC MS_STATUS BlockUntilSemaphoreReleased(int timeoutToWaitOnSemaphore);


/** 
 * @brief RangeMiddleQueueCreate creates an additional thread as a workaround
 *        to the following scenario: 
 *        prepareRanges ------------>
 *        requestRagnes ------------>
 *                      <-----------  rangePrepared sendTo Queue.
 *        
 *        if the sendTo Queue is blocked as the Q is full (also , can't increase 
 *        its size in STBS platform) , then the flow is in a deadlock.
 *        the deadlock is caused as requestRange is synchronous
 *        and blocked on a semaphore , thus , can't empty the messages Q. 
 *        we first want to release the rangePrapared sendTo Queue , thus, we'll 
 *        create another message Q so that Metadata won't be blocked. 
 *        having another Queue in the middle enables freeing metadata , thus enabling
 *        us also to be released from the synchronous semaphore (on the request range), 
 *        thus , enables us retrieving messages from the main message Q. 
 */
PRVFUNC MS_STATUS RangeMiddleQueueCreate(void); 

/** 
 * @brief FindIndexByHandle retrieves index in the ranges array corresponding
 *        to a given range handle. 
 *  
 * @param p_this     - pointer to range manager
 * @param index_to_start - hint to start with. (should save some time in most cases)
 * @param range_hndl  - handle to search by. 
 * 
 * @return range index if found , INDEX_NOT_FOUND otherwise.
 */
PRVFUNC unsigned int FindIndexByHandle(
                                const RANGE_MGR_SERVER 	*p_this ,
				unsigned int           	 index_to_start ,
				uint32_t            	 range_hndl);

/** 
 * @brief finds the first index to refresh. 
 * @param p_this  pointer to range manager server. 
 * @param p_refresh_data_array  - refreshed array.
 * @param num_of_ranges_to_refresh - received number to refresh.
 * @param start_index_in_refreshed_array - start index in received array
 * @param start_index_in_ranges_array -  start index in our ranges array.
 * 
 * 
 * @temporal synchronous, immediate
 */
PRVFUNC void FindStartIndexToRefresh(
    _in_ RANGE_MGR_SERVER      	*p_this, 
    _in_ MSM_RANGE_REFRESH_DATA	*p_refresh_data_array,
    _in_ uint16_t		 num_of_ranges_to_refresh, 
    _out_ unsigned int 		*start_index_in_refreshed_array,
    _out_ unsigned int 		*start_index_in_ranges_array);

/*****************************************************************************\
    \Function implementation
\*****************************************************************************/


/** 
 * @brief RangeFSM_HandleRequestRanges changes ranges state if needed,
 *        requests MDI for a range/s .
 *
 * @param p_this                   - pointer ot range manager
 * @param pid                      - stream pid for MSM_RANGE
 * @param index_to_start           - index indicating the place in the array 
 *                                   to request a range from 
 * @param num_of_ranges_ro_request - number of ranges to request
 * @param range_start              - range start packet number
 * @param range_end                - range end packet number
 * @param direction                - playing direction 
 * 
 * @return MS_STATUS_OK if the request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandleRequestRanges(
                                  RANGE_MGR_SERVER 	*p_this ,
				  uint16_t               pid,
				  unsigned int         	 index_to_start,
				  uint16_t            	 num_of_ranges_ro_request,
				  MS_PACKET_NUMBER    	 range_start ,
				  MS_PACKET_NUMBER    	 range_end ,
				  MSM_RANGE_DIRECTION 	 direction ,
				  uint16_t 		*num_requested_range )
{
    XDEBUG_DEFINE_FUNC_INFO("RangeFSM_HandleRequestRanges"); 
   
    uint16_t     numOfRangesRequesed = 0u; 
    int          counter             = 0 ; 
    unsigned int tempStartIndex      = index_to_start; 
    MS_STATUS    ms_status           = MS_STATUS_OK ; 

    XDEBUG_TRACE1_1("request %d ranges ", num_of_ranges_ro_request) ; 

    if ((index_to_start < 0) || (index_to_start >= MAX_REQUESTED_RANGES_NUM))
    {
	/* index_to_start is out of the array bounds */
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
	XERR_GO(1); /* for kw - always jump */
    }
    /*
     * first , do some sanity check. find the requested start
     * place and check whether there is enough entries 
     * to fulfil the request. 
     */
    for( counter = 0 ; 
	 counter < num_of_ranges_ro_request ; 
	 counter ++ )
    {
	/* if the range is in the correct state, count it and continue */
	if((tempStartIndex < MAX_REQUESTED_RANGES_NUM) && (p_this->ranges_data[tempStartIndex].range_state == E_RANGE_INITIAL))
	{
	    numOfRangesRequesed++;
	}
	/* wrong state */
	else  
	{   
	    XDEBUG_ERR1_1(
		"requested range not in state INITIAL but in state %s" , 
		RANGE_MGR_SERVER_RangeStateToString(p_this,  tempStartIndex)) ; 

	    MS_ASSERT_ZERO("request range in wrong state") ; 
	}
	tempStartIndex = INC_INDEX_IN_RANGES_ARRAY(tempStartIndex);
    }

    /* 
     * For now this is only print , but we can't handle (yet) a situation
     * of gaps in the requested ranges. e.g. INITIAL , PREPARED, INITIAL.
     * such case will cause problems , 
     */ 
    XDEBUG_TRACE1_2("request %d ranges , ranges in initial state %d " , 
		    num_of_ranges_ro_request,
		    numOfRangesRequesed); 
    XDEBUG_TRACE1_4("[(%#x, %#x)->(%#x, %#x)]",
		    XI64Hi(&range_start),
		    XI64Low(&range_start), 
		    XI64Hi(&range_end),
		    XI64Low(&range_end)); 

    /* Make sure the range.high and range.low are different,
       except for [infinity-infinity] which is allowed (on near-live 
       we might have a "new" range before the polarity change arrived),
       and [0-0] which might simply be the first range (it will have no PECM, really)*/
    MS_ASSERT((!XI64Equal(&range_start, &range_end)) 
	      ||
	      (XI64Equal(&range_start, &RANGE_INFINITY_LENGTH) && 
	       XI64Equal(&range_end, &RANGE_INFINITY_LENGTH)) 
	      ||
	      (XI64Equal(&range_start, &ms_zero64) && 
	       XI64Equal(&range_end, &ms_zero64)));
    
    /* 
     * Requets the ranges . 
     * Note: the number of ranges received will follow the rule: 
     *       MIN ( numOfRangesIn(range_start+length) , numOfRangesRequested)
     */
    ms_status = RangesSyncRequest(p_this->session_hndl , 
				 pid,  
				 range_start,
				 range_end,
				 direction ,
				 numOfRangesRequesed);
    
    if(ms_status == MS_STATUS_OK)
    {
        /* 
	 * request ranges has already returned , query the result and 
	 * continue from there.. 
	 */
	ms_status = HandleRangesRequestResponse(
	                         p_this ,
				 index_to_start , 
				 &numOfRangesRequesed) ; 
    }
    *num_requested_range  = numOfRangesRequesed;

XDEBUG_EXIT_POINT:    
    return ms_status  ;
}


/** 
 * @brief RangeFSM_HandlePrepareRanges changes ranges state if needed , 
 *        requests MDI to prepare a range/s
 * 
 * @param p_this               - pointer to range manager
 * @param index_to_start         - index indicating the place in the array 
 *                               to prepare. 
 * @param num_of_ranges_to_prepare - number of ranges to prepare.
 * 
 * @return MS_STATUS_OK if the prepare request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandlePrepareRanges (RANGE_MGR_SERVER  	*p_this,
						unsigned int     	 index_to_start , 
						uint16_t 		 num_of_ranges_to_prepare)
{
    XDEBUG_DEFINE_FUNC_INFO("RangeFSM_HandlePrepareRanges");    

    uint16_t 	actual_num_to_prepare = 0u ; 
    MS_STATUS 	ms_status             = MS_STATUS_OK ; 
    int 	counter ; 

    /* array to hold range's handles to prepare*/
    MSM_RANGE_HANDLE prepareRangeHandles[MAX_REQUESTED_RANGES_NUM]= {0}; 

    /*
     * loop over all ranges (up till num_of_ranges_to_prepare)  and
     * check whether they're in the correct state to be prepared.
     */
    for (counter = 0;
	 counter < num_of_ranges_to_prepare;
	 ++counter)
    {
	MS_ASSERT((p_this->ranges_data[index_to_start].range_state >
		       E_RANGE_INVALID)&&
		      (p_this->ranges_data[index_to_start].range_state < 
		       E_RANGE_LAST));

	switch( p_this->ranges_data[index_to_start].range_state)
	{
	    case E_RANGE_REQUESTED: /*!< @brief the 'normal' case in 
					   which one could request to 
					   prepare a range.... */
		XDEBUG_TRACE1_0("request to prepare range in state requested");

		/* increase the actualNumToPrepare at the end of the assignment */
		prepareRangeHandles[actual_num_to_prepare++] = 
		    p_this->ranges_data[index_to_start].range_data.range_handle ; 
		/* set the range's state  */
		p_this->ranges_data[index_to_start].range_state = 
		   E_RANGE_PREPARING ; 
		break;

	    case E_RANGE_WAITING_TO_BE_ACTIVATED:
	    case E_RANGE_INTERNAL_ERROR         :
	    case E_RANGE_INITIAL                :
	    case E_RANGE_PREPARING              :
	    case E_RANGE_PREPARED               :
	    case E_RANGE_ACTIVATED              :
	    case E_RANGE_BLOCKED                :
		/* @todo - move to ERR in the next delivery */
		XDEBUG_WARN1_1("couldn't prepare in state %s " ,
				RANGE_MGR_SERVER_RangeStateToString(
				    p_this,index_to_start));
		break;
		
	    case E_RANGE_INVALID: 
	    case E_RANGE_LAST   :
		MS_ASSERT_ZERO("Illegal range state");
		break;
	}
	index_to_start = INC_INDEX_IN_RANGES_ARRAY(index_to_start); 
    }

    if(actual_num_to_prepare > 0)
    {
	/* request MDI to prepare the ranges. */
	ms_status  =  RangesPrepare(p_this->session_hndl , 
				   prepareRangeHandles,
				   actual_num_to_prepare) ; 
    }

    /* just for debug. */
    if(num_of_ranges_to_prepare != actual_num_to_prepare)
    {
	XDEBUG_WARN1_2(
	    "request to prepare %d ranges , could only prepare %d " ,
	    num_of_ranges_to_prepare , actual_num_to_prepare) ; 
    }

    return ms_status ; 
}


/** 
 * @brief RangeFSM_HandlePreparedRanges changes ranges state if needed , 
 *        requests MD to continue the logic if needed (e.g. activate ). 
 *        this function is called from our context as a result of range prepared 
 *        response from MD. 
 *        the MD is calling range prepared , we send it to our task (vie intermediate)
 *        NOTE: this function is too long . consider spliting it.
 * 
 * @param p_this               - pointer to range manager
 * @param index_to_start         - index indicating the prapred index in the array 
 * @param p_ranges_array          - An array of prepared array handles.
 * @param ranges_array_size      - The number of prepared ranges 
 * 
 * @return MS_STATUS_OK if the prepared succeeded .MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandlePreparedRanges(
                                 RANGE_MGR_SERVER 		*p_this,
				 unsigned int		 	 index_to_start , 
				 MSM_RANGE_HANDLE_AND_STATUS 	*p_ranges_array ,
				 int 			 	 ranges_array_size) 

{
    XDEBUG_DEFINE_FUNC_INFO("RangeFSM_HandlePreparedRanges");    
    MS_STATUS   	ms_status            	 = MS_STATUS_OK;
    int         	ranges_array_counter  	 = 0 ; 
    int         	ranges_num_prepared    	 = 0u;
    uint16_t    	actual_num_to_activate   = 0u; 
    uint16_t    	actual_num_activated 	 = 0u;
    unsigned int       	range_index_to_activate  = INDEX_NOT_FOUND; 
    unsigned int 	index_to_compare_against = index_to_start ; 

    /* we should be ready if we need to activte the ranges */
    MSM_RANGE_HANDLE activate_range_handles[MAX_REQUESTED_RANGES_NUM] = {0};

    XDEBUG_TRACE1_2("range prepared start index %d  array size %d", 
		    index_to_start , 
		    ranges_array_size); 

    /* loop over all prepared ranges in the input parameter */
    for( ranges_array_counter = 0 ;
	 ranges_array_counter < ranges_array_size ; 
	 ranges_array_counter++ ) 
    {
	/* check that indeed the index_to_start has the same handle as the one in the
	 * prepared array at the correct place */

	if(p_this->ranges_data[index_to_start].range_data.range_handle !=
	   p_ranges_array[ranges_array_counter].range_handle)
	{
	    XDEBUG_TRACE1_3("index compared in range %d , hanlde %#x, diff from received "
			    "%#x, recovering..", index_to_start ,
			    p_this->ranges_data[index_to_start].range_data.range_handle,
			    p_ranges_array[ranges_array_counter].range_handle); 
	    
	    index_to_compare_against = FindIndexByHandle(
		                        p_this,
					index_to_start,
					p_ranges_array[ranges_array_counter].range_handle);

	    /* we've a problem as no index was found */
	    if( INDEX_NOT_FOUND == index_to_compare_against )
	    {
		XDEBUG_WARN1_1("request to prepare non existing (%#x)"
				" range handle ...", 
				p_ranges_array[ranges_array_counter].range_handle);
		index_to_start =  INC_INDEX_IN_RANGES_ARRAY(index_to_start) ; 

		continue; 
	    } 
	    /* save the returned index */
	    else
	    {
		index_to_start = index_to_compare_against ; 
	    }
	}

	/* check inner state if valid */
	MS_ASSERT((p_this->ranges_data[index_to_start].range_state >
		       E_RANGE_INVALID)&&
		      (p_this->ranges_data[index_to_start].range_state < 
		       E_RANGE_LAST));
	
	if(p_ranges_array[ranges_array_counter].status == MSM_RANGE_STATUS_OK)
	{
		/* if status of the input prepared range is ok,
		 * determine the next move */
	    switch(p_this->ranges_data[index_to_start].range_state)
	    {
		case E_RANGE_WAITING_TO_BE_ACTIVATED:
			/* build hanlde's array and increment the number 
			 * to activate counter */
		    activate_range_handles[actual_num_to_activate++] = 
			p_this->ranges_data[index_to_start].range_data.range_handle; 
		    
		    if(INDEX_NOT_FOUND == range_index_to_activate ) 
		    {
			/* mark the first indext activate for later use */
			range_index_to_activate = index_to_start ; 
		    }
			
		    /* though range will be activated in a minute, it's prepared,
		     * so increase the counter and later notify the range manager */
		    ++ ranges_num_prepared;
		    break;

		case E_RANGE_PREPARING         :
		    /* simply change the state and increase the prepared counter */
			p_this->ranges_data[index_to_start].range_state = E_RANGE_PREPARED;
		    ++ranges_num_prepared; 
		    break;

		case E_RANGE_INTERNAL_ERROR    :
		case E_RANGE_ACTIVATED         :
		case E_RANGE_PREPARED          :
		case E_RANGE_INITIAL           :
		case E_RANGE_REQUESTED         :
		case E_RANGE_BLOCKED           :
			/* all above cases impiles an internal bug .. what can we do in such 
			 * situation ??? */ 
		    XDEBUG_ERR1_1("range prepared in wrong state: %s ",
				  RANGE_MGR_SERVER_RangeStateToString(p_this, 
								      index_to_start)); 
		    break ;
		case E_RANGE_INVALID:
		case E_RANGE_LAST   :
		    MS_ASSERT_ZERO("Illegal range state");
		    break;
	    }
	}
	else 
	{
	    /*
	     * for some reason , the prepare returned with error. 
	     * we need to determine the exact action needed to be made 
	     * in order to handle it . 
	     * e.g. if range already prepared error code recieved , 
	     * we'll simply update the range to prepared...
	     * SM TBD: this for loop is too long. make it shorter.
	     */
	    if  (p_ranges_array[ranges_array_counter].status == 
		 MSM_RANGE_STATUS_RANGE_IS_PREPARING)
	    {
		XDEBUG_ERR2_1("range prepared  at index %d returned with "
			      "error MSM_RANGE_STATUS_RANGE_IS_PREPARING",
			      index_to_start); 
	    }
	    if  (p_ranges_array[ranges_array_counter].status == 
		 MSM_RANGE_STATUS_RANGE_IS_PREPARED )
	    {
		XDEBUG_ERR2_1("range prepared  at index %d returned with "
				"error MSM_RANGE_STATUS_RANGE_IS_PREPARED",
			      index_to_start); 
		/* update to prepared , increase counter */
		p_this->ranges_data[index_to_start].range_state = 
		    E_RANGE_PREPARED ; 
		++ranges_num_prepared; 
	    }
	    if  (p_ranges_array[ranges_array_counter].status == 
		 MSM_RANGE_STATUS_RANGE_IS_ACTIVATED)
	    {
		XDEBUG_ERR2_1("range prepared  at index %d returned with "
				"error MSM_RANGE_STATUS_RANGE_IS_ACTIVATED",
			      index_to_start); 
		/* we've a problem , it seems that this handle is already activate */
	    }
	    if  (p_ranges_array[ranges_array_counter].status == 
		 MSM_RANGE_STATUS_INVALID_RANGE_HANDLE)
	    {
		XDEBUG_ERR1_1("range prepared  at index %d returned with "
			      "error MSM_RANGE_STATUS_INVALID_RANGE_HANDL",
			      index_to_start); 
		/* 
		 * in this case , we'll reset the entry, I don't know if this
		 * is the right thing to do 
		 */ 
		RANGE_ResetEntry(p_this , index_to_start) ; 	
	    }
	    else  /* general error .*/
	    {
		XDEBUG_ERR1_2("range prepared  at index %d returned with error %#x",
				index_to_start , p_ranges_array[ranges_array_counter].status); 
		
	    }
	    ms_status = MS_STATUS_ERROR ; 

	}
	/* increment counter, go on to next prepared range */
	index_to_start =  INC_INDEX_IN_RANGES_ARRAY(index_to_start) ; 
    }

    /* pigiback the range manager to update its counters */
    RANGE_MGR_SERVER_RangesHasBeenPrepared(p_this,
					   ranges_num_prepared,
					   ms_status) ; 

    /* if we could activate some of the ranges , request it */
    if(actual_num_to_activate > 0 ) 
    {
	/* synchronous request to activate ranges */
	ms_status = RangesSyncActivate (p_this->session_hndl ,
				   activate_range_handles,
				   actual_num_to_activate) ; 

	MS_ASSERT(ms_status == MS_STATUS_OK); 
	if(ms_status == MS_STATUS_OK)
	{
	    /* handle the activate response */
	    ms_status =	HandleRangesActivateResponse(p_this , 
						     range_index_to_activate,
						     &actual_num_activated) ; 
	    if(actual_num_activated > 0 )
	    {
		/* notify the range manager that ranges has been activated. */
		RANGE_MGR_SERVER_RangesHasBeenActivated(p_this ,
							actual_num_activated,
							ms_status) ; 
	    }
	}     
	else 
	{
	    ms_status = MS_STATUS_ERROR ; 
	}
    }
    return ms_status;
}


/** 
 * @brief RangeFSM_HandleActivateRanges changes ranges state if needed , 
 *        requests MDI to activate a range/s
 * 
 * @param p_this               - pointer to range manager
 * @param index_to_start         - index indicating the place in the array 
 *                               to activate. 
 * @param num_of_ranges_to_activate- number of ranges to activate 
 * 
 * @return MS_STATUS_OK if the activate request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandleActivateRanges (
                                 RANGE_MGR_SERVER     	*p_this,
				 unsigned int            index_to_start,
				 uint16_t                num_of_ranges_to_activate)
{
    XDEBUG_DEFINE_FUNC_INFO("RangeFSM_HandleActivateRanges");    
   
    MS_STATUS   	ms_status             	= MS_STATUS_OK ;
    uint16_t    	actual_num_activated   	= 0u ; 
    int         	counter  ; 

    /* variable to indicate whether we found at least one range to activate*/
    unsigned int    	range_index_to_activate = INDEX_NOT_FOUND ; 

    /* array to hold range's handles to prepare*/
    MSM_RANGE_HANDLE activate_range_handles[MAX_REQUESTED_RANGES_NUM] = {0}; 

    XDEBUG_TRACE1_2("In activate process , num of ranges to activate %d , "
		    "index to start %d",  
		    num_of_ranges_to_activate , index_to_start);

    /* loop over all ranges (up till num_of_ranges_to_activate)  and
     * check whether they're in the correct state to be activated. */
    for( counter = 0 ; counter < num_of_ranges_to_activate  ; counter++)
    {
	/* assert if in a wrong state */
	MS_ASSERT((p_this->ranges_data[index_to_start].range_state > 
		       E_RANGE_INVALID)&&
		      (p_this->ranges_data[index_to_start].range_state <
		       E_RANGE_LAST));

	switch( p_this->ranges_data[index_to_start].range_state)
	{
	    case E_RANGE_PREPARING              :
		XDEBUG_TRACE1_0("------- don't activate , preparing...------");
		/* This case means that we didn't receive 'prepared' , mark 
		 * to be activated and attempt to activate upon 'prepared' */
		p_this->ranges_data[index_to_start].range_state = 
		    E_RANGE_WAITING_TO_BE_ACTIVATED ;   
		break ; 

	    case E_RANGE_PREPARED                :
                /* In such case , try to activate the range */
		XDEBUG_TRACE1_0("about to activate range"); 
		/* if reached here , we can activate the range , increase counter */
		activate_range_handles[actual_num_activated++] = 
		    p_this->ranges_data[index_to_start].range_data.range_handle ; 
		
		/* remember the first index to activate by range_index_to_activate flag*/
		if(INDEX_NOT_FOUND == range_index_to_activate  ) 
		{
		    range_index_to_activate = index_to_start ; 
		}
		break; 

	    case E_RANGE_WAITING_TO_BE_ACTIVATED :
		XDEBUG_TRACE1_0("redundant request to activate while WAITING_TO_BE_ACTIVATED"); 
		break;

	    case E_RANGE_BLOCKED:
		XDEBUG_TRACE1_0("redundant request to activate while already BLOCKED, do nothing"); 		
		break;

	    case E_RANGE_INTERNAL_ERROR:
	    case E_RANGE_REQUESTED: 		
	    case E_RANGE_INITIAL:
	    case E_RANGE_ACTIVATED:
		XDEBUG_ERR1_1("request to activate while state is %s",
				RANGE_MGR_SERVER_RangeStateToString(p_this, index_to_start )); 
		break; 

	    case E_RANGE_INVALID: 
	    case E_RANGE_LAST   :
		MS_ASSERT_ZERO("Illegal range state");
		break;
	}
	/* increase index to request 'activate' for */
	index_to_start = INC_INDEX_IN_RANGES_ARRAY( index_to_start) ; 
    }

    if(actual_num_activated > 0 )
    {
	XDEBUG_TRACE1_0("request to activate range/s"); 

	/* ask metadata to activate ranges . wait for synchronous answer */
	ms_status = RangesSyncActivate(p_this->session_hndl , 
		       activate_range_handles,
		       actual_num_activated) ;  

	if(ms_status == MS_STATUS_OK)
	{
	    /* answer has been received, retrieve the ActivatedArrayInfo and continue*/
	    XDEBUG_TRACE1_0("after activating the range  and receving a response"); 
	    
	    ms_status = HandleRangesActivateResponse(p_this , 
						     range_index_to_activate ,
						     &actual_num_activated) ; 
	}

	/* notify the range manager that ranges has been activated. */
	if(actual_num_activated > 0 ) 
	{
	    RANGE_MGR_SERVER_RangesHasBeenActivated(p_this ,
						    actual_num_activated ,
						    ms_status); 
	}
	else
	{
	    /* answer has been received, retrieve the ActivatedArrayInfo and continue*/
	    XDEBUG_TRACE1_0("couldn't activate range"); 
	}
    }    
    return ms_status ; 
}


/** 
 * @brief RangeFSM_HandleReleaseRanges requests MDI to release a range/s
 * 
 * @param p_this               - pointer to range manager
 * @param index_to_start       - index indicating the place in the array 
 *                               to release. 
 * @param num_of_ranges_to_release - number of ranges to release
 * 
 * @return MS_STATUS_OK if the release request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandleReleaseRanges(RANGE_MGR_SERVER *p_this,
					       unsigned int      index_to_release,
					       uint16_t          num_of_ranges_to_release) 
{
    XDEBUG_DEFINE_FUNC_INFO("RangeFSM_HandleReleaseRanges");    

    int         	counter ; 
    MS_STATUS   	ms_status             	= MS_STATUS_OK ; 
    uint16_t    	actual_num_to_release   = 0u ; 
    unsigned int    	ranges_index_to_release = INDEX_NOT_FOUND ;
    MSM_RANGE_HANDLE release_range_handles[MAX_REQUESTED_RANGES_NUM] = {0}; 

    XDEBUG_TRACE1_2("request to release %d ranges start index %d.." ,
		    num_of_ranges_to_release , index_to_release); 
 
    /* loop over the ranges array starting from index_to_release */
    for( counter = 0 ; counter < num_of_ranges_to_release ; counter++)
    { 
	MS_ASSERT((p_this->ranges_data[index_to_release].range_state >
		       E_RANGE_INVALID)&&
		      (p_this->ranges_data[index_to_release].range_state <
		       E_RANGE_LAST));

	switch( p_this->ranges_data[index_to_release].range_state)
	{
	    case E_RANGE_INTERNAL_ERROR         :
	    case E_RANGE_WAITING_TO_BE_ACTIVATED:
	    case E_RANGE_REQUESTED              :
	    case E_RANGE_PREPARED               :
	    case E_RANGE_ACTIVATED              :
	    case E_RANGE_PREPARING              :
	    case E_RANGE_BLOCKED                :
		/* fill the array and increas actual_num_to_release */
		release_range_handles[actual_num_to_release++] = 
		    p_this->ranges_data[index_to_release].range_data.range_handle; 

		if(INDEX_NOT_FOUND == ranges_index_to_release )
		{
		    /* mark the first actual point to release */
		    ranges_index_to_release = index_to_release ; 
		}	
		XDEBUG_TRACE1_1("add release range %#x ", 
				p_this->ranges_data[index_to_release].range_data.range_handle) ; 
		break;

	    case E_RANGE_INITIAL:
		/* the only case nothing to be done */
		break;

	    case E_RANGE_INVALID: 
	    case E_RANGE_LAST   :
		MS_ASSERT_ZERO("Illegal range state");
		break;
	}

	/* increment the index */
	index_to_release = INC_INDEX_IN_RANGES_ARRAY(index_to_release);
    }

    if(actual_num_to_release > 0)
    {
	XDEBUG_TRACE1_1("about to call to msm range to release %d ranges",
			actual_num_to_release);

	/* ask metadata to release ranges . wait for synchronous answer */
	ms_status  = RangesSyncRelease(p_this->session_hndl , 
				       release_range_handles,
				       actual_num_to_release) ;  

	if(ms_status == MS_STATUS_OK)
	{
	    /* answer has been received, retrieve the ReleasedArrayInfo and continue*/
	    ms_status = HandleRangesReleaseResponse(p_this , 
						    ranges_index_to_release , 
						    &actual_num_to_release); 
	}
    
	/* notify  to range manager, even if we had errors */
	RANGE_MGR_SERVER_rangesHasBeenReleased(p_this ,
					       actual_num_to_release ,
					       ms_status); 
    }
    else 
    {
	XDEBUG_TRACE1_0("nothing to release , no range is given..");
    }
    return ms_status ; 
}


/** 
 *  @brief This callback function notifies the client that there is an update
 *         to an existing range. here we deal with only one range .
 *         NOTE: never tested this function...
 * 
 * @param p_this            - pointer to range manager.
 * @param index_to_start        - indext to update
 * @param p_range_to_update     - new range to update by.
 * 
 */
PRVFUNC void RangeFSM_HandleUpdatedRanges(
                                   RANGE_MGR_SERVER 	*p_this, 
				   unsigned int        	 index_to_update ,
				   MS_RANGE_DATA 	*p_range_to_update)
{
    XDEBUG_DEFINE_FUNC_INFO("RangeFSM_HandleUpdatedRanges");    

    /* check whether we've in a valid range state.*/  
    MS_ASSERT((p_this->ranges_data[index_to_update].range_state >
		   E_RANGE_INVALID)    	&& 
		  (p_this->ranges_data[index_to_update].range_state < 
		   E_RANGE_LAST));

    /* copy the new range boundaries into that range's slot */
    memcpy(&p_this->ranges_data[index_to_update].range_data , 
	   p_range_to_update ,
	   sizeof(MS_RANGE_DATA)) ; 

    XDEBUG_TRACE2_5("UPDATE!!! copied new boundaries, hdl %#x, (%#x,%#x)->(%#x,%#x)",
		    p_this->ranges_data[index_to_update].range_data.range_handle, 
		    XI64Hi(&p_this->ranges_data[index_to_update].range_data.lowest_pkt_num),
		    XI64Low(&p_this->ranges_data[index_to_update].range_data.lowest_pkt_num),
		    XI64Hi(&p_this->ranges_data[index_to_update].range_data.highest_pkt_num),
		    XI64Low(&p_this->ranges_data[index_to_update].range_data.highest_pkt_num));

    RANGE_MGR_SERVER_RangesHasBeenUpdated(p_this, MS_STATUS_OK ) ; 
}


/** 
 * @brief callback from metadata reqeusting us to prepare the already
 *        prepared/activated ranges. 
 *        we'll call the metadata to prepare the ranges , and update
 *        the range_mgr_server that the active range has been changed. 
 *  
 * @param p_this         - pointer to range manager
 * @param index_to_refresh - specific index to refresh (only one)
 * 
 * @return MS_STATUS_OK if the refresh request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandleRefreshedPreparedRanges(
                                 RANGE_MGR_SERVER 	*p_this ,
				 unsigned int          	 index_to_refresh)
{
    XDEBUG_DEFINE_FUNC_INFO("RangeFSM_HandleRefreshedPreparedRanges");        
    
    MS_STATUS 	ms_status = MS_STATUS_OK ;

    XDEBUG_TRACE1_1(" refresh  index %d (prepare type) ",index_to_refresh); 
    
    /* check for a valid state in the given index */
    MS_ASSERT((p_this->ranges_data[index_to_refresh].range_state >
		   E_RANGE_INVALID)&&
		  (p_this->ranges_data[index_to_refresh].range_state < 
		   E_RANGE_LAST));

    switch(p_this->ranges_data[index_to_refresh].range_state)
    {
 	case E_RANGE_INTERNAL_ERROR:
	    /* mark as waiting to be activated and request to prepare */
	    p_this->ranges_data[index_to_refresh].range_state = 
		E_RANGE_WAITING_TO_BE_ACTIVATED; 
	    break; 

	case E_RANGE_PREPARED      :
	    /* Move the range into requested so it will simply prepare
	     * the range and no other action will be taken. */
	    p_this->ranges_data[index_to_refresh].range_state = 
		E_RANGE_PREPARING ; 
	    break; 

	    /* in the two following cases we need to eventually reactivate */
	case E_RANGE_BLOCKED       :
	case E_RANGE_ACTIVATED     :
	    /*
	      In case we receive a refresh on a blocked range , we will check whether this is the current 
	       played range. if it is , we will move it to waiting to be activated (first prepare and then 
	       activate ) and continue. 
	       else, we will simply move it to preparing (and request prapre). 
	    */
	    if (p_this->ranges_data[index_to_refresh].range_state == E_RANGE_ACTIVATED)
	    {
	        /*
		  Only after successfuly activating we'll increase again the counter. 
		  once this range will be activated , we'll check the number of 
		  activated range and if this number will be less then 2, we'll 
		  attemp to activate another range
		 */ 
		RANGE_MGR_SERVER_rangeHasBeenDeactivated(p_this,
							 index_to_refresh); 
	    }
	    if(p_this->current_played_range_index != index_to_refresh)
	    {
		XDEBUG_TRACE1_1("Request to refresh index %d which was blocked and NOT the current played index, only move to PREPARING",
			      p_this->current_played_range_index);
		p_this->ranges_data[index_to_refresh].range_state = 
		    E_RANGE_PREPARING ; 
	    }
	    else
	    {
		/* will prepare and reactivate */
		XDEBUG_TRACE1_1(" Request to refresh index %d which was blocked and IS the current played range. move to WAITING..",
			      p_this->current_played_range_index);
		p_this->ranges_data[index_to_refresh].range_state = 
		    E_RANGE_WAITING_TO_BE_ACTIVATED; 
		
	    }
	    break;
	case E_RANGE_INITIAL       :
	case E_RANGE_REQUESTED     :
	case E_RANGE_PREPARING:
	case E_RANGE_WAITING_TO_BE_ACTIVATED:
	    /* assuming callbacks from ca_range are called sequentially,
	       a range that is preparing is not expected to be refreshed */
	    XDEBUG_WARN1_2(
		"requested to refresh range hdl %#x in wrong state %s",
		p_this->ranges_data[index_to_refresh].range_data.range_handle,
		RANGE_MGR_SERVER_RangeStateToString(p_this, index_to_refresh));
	    ms_status = MS_STATUS_ERROR; 
	    break ;

	case E_RANGE_INVALID: 
	case E_RANGE_LAST   :
	    MS_ASSERT_ZERO("Illegal range state");
	    break;
    }
    if(ms_status == MS_STATUS_OK)
    {
	/* request to prepare the range */
	ms_status = RangesPrepare(
	    p_this->session_hndl,
			  &p_this->ranges_data[index_to_refresh].range_data.range_handle,
			  1); 
    }
    return ms_status ; 
}


/** 
 * @brief callback from metadata called on our thread , 
 *        requesing us to recall the activated ranges.
 *        this call from metada is done only on an already activated ranges. 
 *        we will first request to activate the needed ranges and finally , 
 *        update the range towards security. 
 * 
 * @param p_this         - pointer to range manager
 * @param index_to_refresh - specific one index to refresh
 * 
 * @return MS_STATUS_OK if the refresh request succeeded .
 *         MS_STATUS_ERROR otherwise
 */
PRVFUNC MS_STATUS RangeFSM_HandleRefreshedActivatedRanges(
                                 RANGE_MGR_SERVER 	*p_this ,
				 unsigned int          	 index_to_refresh)
{
    XDEBUG_DEFINE_FUNC_INFO("RangeFSM_HandleRefreshedActivatedRanges");        
    MS_STATUS 	ms_status = MS_STATUS_OK ; 

    XDEBUG_TRACE1_1("refresh callback , refresh %d index ",index_to_refresh); 

    /* check for a valid state in the given index */
    MS_ASSERT((p_this->ranges_data[index_to_refresh].range_state >
		   E_RANGE_INVALID)&&
		  (p_this->ranges_data[index_to_refresh].range_state < 
		   E_RANGE_LAST));

    /*
     * No switch case is needed here. the only value we care is whether the 
     * range is already activated. also , we simiply copy the information to 
     * it. is this the correct ?? 
     */
    if(p_this->ranges_data[index_to_refresh].range_state != E_RANGE_ACTIVATED)
    {
	XDEBUG_WARN2_2(
	    "requested to re-activate non-active range hdl %#x in wrong state %s",
	    p_this->ranges_data[index_to_refresh].range_data.range_handle,
	    RANGE_MGR_SERVER_RangeStateToString(p_this, index_to_refresh));
    } 
    else 
    {
	/* move to prepared , and re-ask to activate. don't know what is expected here... */
	p_this->ranges_data[index_to_refresh].range_state = 
	    E_RANGE_PREPARED ; 
	ms_status   = RangesSyncActivate(
	    p_this->session_hndl , 
	    &p_this->ranges_data[index_to_refresh].range_data.range_handle,
	    1); 
    }
    return ms_status ; 
}


/** 
 * @brief HandleRangesRequestResponse is called from range_mgr_server thread 
 *        , and will handle the request response. 
 *        (change state to E_RANGE_REQUESTED etc.)
 * 
 * @param p_this             - pointer to range manager. 
 * @param index_to_start         - start index in the ranges array to address to.
 * @param p_actual_num_requested - returned requested succeeded number.
 * 
 * @return MS_STATUS_OK if the 'request' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS HandleRangesRequestResponse(
                                 RANGE_MGR_SERVER *p_this,
				 unsigned int        index_to_start,
				 uint16_t           *p_actual_num_requested)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRangesRequestResponse"); 

    int 	ranges_array_counter = 0 ; 
    MS_STATUS 	ms_status 	     = MS_STATUS_OK ; 
    *p_actual_num_requested 	     = 0u; 
    
    /* I don't realy thing that in our implementation we really need the 
       cookie upon the request answer as we sync it . 
       however , first , check that the cookie received is really ours. */
    MS_ASSERT((RANGE_MGR_SERVER*)RequestedArrayInfo.cookie == p_this); 

    /* sync number, so that we can know whether to ignore
       a new_range_available notification that arrives later (but might 
       be irrelevant as we go this range on our request) */
	/* in normal playback the sync num is not handled correctly in ca_range , they've requested not to use  
		it in normal playback. as we can't diffrentiate between normal playback
		and neer live , remove the assert */

/*     MS_ASSERT(RequestedArrayInfo.sync_num > */
/* 		  p_this->last_requested_ranges_sync_num); */
    p_this->last_requested_ranges_sync_num = RequestedArrayInfo.sync_num;
    
    /* first check whether the request ended successfully */
    if((RequestedArrayInfo.status == MSM_RANGE_STATUS_OK) || 
       (RequestedArrayInfo.status == MSM_RANGE_STATUS_RETURN_PARTIAL_RANGES) ||
       (RequestedArrayInfo.status == MSM_RANGE_STATUS_NO_MORE_RANGES_AVAILABLE))
    {
	/* loop over all requested ranges */
	for(ranges_array_counter = 0 ;
	    ranges_array_counter < RequestedArrayInfo.ranges_array_size ; 
	    ranges_array_counter++) 
	{

	    if(RequestedArrayInfo.ranges_array[ranges_array_counter].status == 
	       MSM_RANGE_STATUS_OK)
	    {	
		/* change requested range states from Initial to Requested */
		p_this->ranges_data[index_to_start].range_state = E_RANGE_REQUESTED; 
		
		/* copy ranges to the correct index in our data structure */

 		memcpy(&p_this->ranges_data[index_to_start].range_data, 
 		       &RequestedArrayInfo.ranges_array[ranges_array_counter], 
 		       sizeof(MS_RANGE_DATA));  

		/* increase our counter */
		++ (*p_actual_num_requested) ; 
	    }
	    else  /* specific range returned with error  */
	    {
		XDEBUG_ERR1_2("ranges handle %#x returned with ERROR %#x) " , 
				RequestedArrayInfo.ranges_array[ranges_array_counter].range_handle,
				RequestedArrayInfo.ranges_array[ranges_array_counter].status); 
		if (RequestedArrayInfo.ranges_array[ranges_array_counter].status == 
		    MSM_RANGE_STATUS_RANGE_ALREADY_EXIST)
		{
		    XDEBUG_WARN1_1("range ALREADY_EXIST hdl %#x",
				   RequestedArrayInfo.ranges_array[ranges_array_counter].range_handle); 
		}
	    }  
	    index_to_start = INC_INDEX_IN_RANGES_ARRAY(index_to_start); 
	}
	
    } 
    else /* whole request ranges failed */ 
    {
	/* error status can be overriden by specific errors */
	ms_status = MS_STATUS_ERROR ; 
	if (RequestedArrayInfo.status == MSM_RANGE_STATUS_INVALID_SESSION_HANDLE)
	{
	    XDEBUG_ERR1_0("request range failed due to "
			    "MSM_RANGE_STATUS_INVALID_SESSION_HANDLE");
	}
	if (RequestedArrayInfo.status == MSM_RANGE_STATUS_MAX_NUM_OF_RANGES_EXCEEDED)
	{
	    XDEBUG_ERR1_0("request range failed due to "
			    "MSM_RANGE_STATUS_MAX_NUM_OF_RANGES_EXCEEDED");
	}
	if (RequestedArrayInfo.status == MSM_RANGE_STATUS_DISK_READ_ERROR)
	{
	    ms_status = MS_STATUS_FILE_READ_ERROR; 
	    XDEBUG_ERR1_0("request range failed due to "
			    "MSM_RANGE_STATUS_DISK_READ_ERROR");
	}
				 
	XDEBUG_ERR1_1("REQUEST range failed. status=%s.", 
		      MS_COMMON_StatusToString(ms_status));
    }
    return ms_status ; 
}


/** 
 * @brief HandleRangesReleaseResponse is called from range_mgr_server thread 
 *        , and will handle the release response. 
 *        (change state to E_RANGE_RELEASED etc.)
 * 
 * @param p_this            - pointer to range manager. 
 * @param index_to_start        - start index in the ranges array to address to.
 * @param p_actual_num_released - returned released succeeded number. 
 * 
 * @return MS_STATUS_OK if the 'release' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS HandleRangesReleaseResponse(
                                 RANGE_MGR_SERVER   	*p_this,
				 unsigned int            index_to_start ,
				 uint16_t             	*p_actual_num_released)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRangesReleaseResponse");    

    MS_STATUS 	ms_status  = MS_STATUS_OK; 
    int       	counter  ; 
    *p_actual_num_released = 0u ; 

    /* 
     * I don't realy thing that in our implementation we really need the 
     * cookie upon the request answer as we sync it . 
     * however , first , check that the cookie received is really ours.
     */
    MS_ASSERT((RANGE_MGR_SERVER*)ReleasedArrayInfo.cookie == p_this) ; 
    
    /* First check that the total status is OK */
    if(ReleasedArrayInfo.status == MSM_RANGE_STATUS_OK) 
    {
	for (counter = 0 ; 
	     counter <  ReleasedArrayInfo.ranges_array_size ;
	     ++ counter)
	
	{
	    /* Find the first index to by the first handle in the given array */
	    index_to_start = FindIndexByHandle(
                              p_this,
			      index_to_start,
			      ReleasedArrayInfo.ranges_array[counter].range_handle); 
	    /* we've a problem as no index was found */
	    if( INDEX_NOT_FOUND == index_to_start )
	    {
		XDEBUG_ERR1_1("request to release non existing (%#x)"
				" range handle ...", 
				ReleasedArrayInfo.ranges_array[counter].range_handle); 
		XERR_RAISE(ms_status , MS_STATUS_ERROR); 
	    }
	    /* range index was found , check thta the status of that range is OK */
	    if(ReleasedArrayInfo.ranges_array[counter].status != MSM_RANGE_STATUS_OK)
	    {
		XDEBUG_ERR1_1("request to release range (%#x) has failed  ...", 
				ReleasedArrayInfo.ranges_array[counter].range_handle); 
		XERR_RAISE(ms_status , MS_STATUS_ERROR); 
	    
	    }
	    /* increase the actual released counter and reset that entry */
	    ++ (*p_actual_num_released) ; 

	    RANGE_ResetEntry(p_this, index_to_start) ; 

	    index_to_start = INC_INDEX_IN_RANGES_ARRAY(index_to_start) ; 
	}
    }
    else /* total request ranges failed */
    {
	if(ReleasedArrayInfo.status == MSM_RANGE_STATUS_INVALID_SESSION_HANDLE)
	{
	    XDEBUG_ERR1_0("release ranges has failed due to  "
			    "MSM_RANGE_STATUS_INVALID_SESSION_HANDLE ");
	}

	XDEBUG_ERR1_0("RELEASE range failed ");
	ms_status = MS_STATUS_ERROR ; 
    }
XDEBUG_EXIT_POINT:

    return ms_status ; 
}


/** 
 * @brief HandleRangesActivateResponse is called from range_mgr_server thread 
 *        , and will handle the activate range response. 
 *        (change state to E_RANGE_ACTIVATED etc.)
 * 
 * @param p_this            - pointer to range manager. 
 * @param index_to_start        - start index in the ranges array to address to.
 * @param p_actual_num_activated- returned activated succeeded number. 
 * 
 * @return MS_STATUS_OK if the 'activate' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */

PRVFUNC MS_STATUS HandleRangesActivateResponse(
                                 RANGE_MGR_SERVER 	*p_this ,
				 unsigned int          	 index_to_start,
				 uint16_t           	*p_actual_num_activated)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRangesActivateResponse");    
   
    MS_STATUS 	ms_status = MS_STATUS_OK; 
    int 	counter ;  

    /* start counting from zero */
    *p_actual_num_activated  = 0 ; 
    
    /* 
     * I don't realy thing that in our implementation we really need the 
     * cookie upon the request answer as we sync it . 
     * however , first , check that the cookie received is really ours.
     */   
    MS_ASSERT((RANGE_MGR_SERVER*)ActivatedArrayInfo.cookie == p_this) ; 

    MS_ASSERT(ActivatedArrayInfo.ranges_array_size <= MAX_NUM_OF_ACTIVE_RANGES); 

    /* check for the general error */
    if(ActivatedArrayInfo.status != MSM_RANGE_STATUS_OK)
    {
	MS_ASSERT_ZERO("range activated returned with some error.."); 
	XERR_RAISE(ms_status , MS_STATUS_ERROR); 
    }

    /* loop over all activated range and mark them as such */
    for (counter = 0 ;
	 counter < ActivatedArrayInfo.ranges_array_size ;
	 ++counter)
    {

	/* find the correct index in our range array by handle */
	index_to_start = FindIndexByHandle(
	    p_this, 
	    index_to_start ,
	    ActivatedArrayInfo.ranges_array[counter].range_handle); 
	
	/* if no such handle was found */
	if (index_to_start == INDEX_NOT_FOUND)
	{
	    XDEBUG_TRACE1_1("couldn't find activated range handle %#x" , 
			    ActivatedArrayInfo.ranges_array[counter].range_handle); 
	}
	else 
	{
	    /*
	     * the range_handle equals , we now have to update the
	     * array . chagnes their states etc....
	     */
	    XDEBUG_TRACE1_3("range was activated at index %d , handle %#x, status %d" , 
			    index_to_start,
			    ActivatedArrayInfo.ranges_array[counter].range_handle,
			    ActivatedArrayInfo.ranges_array[counter].status); 	    
	    
	    switch (ActivatedArrayInfo.ranges_array[counter].status)
	    {
		case MSM_RANGE_STATUS_RANGE_IS_ACTIVATED:
		case MSM_RANGE_STATUS_OK:

		    if (ActivatedArrayInfo.ranges_array[counter].status == MSM_RANGE_STATUS_RANGE_IS_ACTIVATED)
		    {
			XDEBUG_TRACE1_1("range %#x returned already activated\n" ,	
					ActivatedArrayInfo.ranges_array[counter].range_handle ); 
		    }
		    /* increase the output counter */
		    ++(*p_actual_num_activated) ; 
		    
		    /* change range state */
		    p_this->ranges_data[index_to_start].range_state =
			E_RANGE_ACTIVATED ; 
		    break; 
		    
		case MSM_RANGE_STATUS_RANGE_NOT_PREPARED:
		    /* 
		     * what should we do here ?? reprepare the range , obviously 
		     * we've some problems here. in the meantime , move 
		     * to internal error.
		     */
		    XDEBUG_TRACE1_1("activaet handle %#x returned with NOT PREPARED ", 
				    ActivatedArrayInfo.ranges_array[counter].range_handle); 
		    p_this->ranges_data[index_to_start].range_state = 	
			E_RANGE_INTERNAL_ERROR; 
		    break; 
		    
		case MSM_RANGE_STATUS_ERROR              :
		    XDEBUG_TRACE1_1("activaet handle %#x returned with ERROR ", 
				    ActivatedArrayInfo.ranges_array[counter].range_handle); 
		    
		    p_this->ranges_data[index_to_start].range_state = 	
			E_RANGE_INTERNAL_ERROR; 
		    break; 
		    
		case MSM_RANGE_STATUS_INVALID_RANGE_HANDLE:
		    /*
		     * SM TBD: this is a fatal error , the handle is not found....
		     * how should we propagate the error ??? 
		     * for now , simply move the range into state Initial so we could
		     * request another range instead.....
		     */
		    XDEBUG_TRACE1_3("activated range returned with some INVALID RANGE...."
				    "%#x index %d , handle %#x" , 
				    ActivatedArrayInfo.ranges_array[counter].status,
				    index_to_start,
				    ActivatedArrayInfo.ranges_array[counter].range_handle); 
		    /* this means that our hanlde is useless , reset the entire entry. */
		    RANGE_ResetEntry(p_this , index_to_start) ; 	
		    break; 
		    
		case MSM_RANGE_STATUS_RANGE_BLOCKED:
		    /* we could have CA issue here */
		    XDEBUG_TRACE1_2("******RANGE BLOCKED***** hdl %#x index %d",
				    ActivatedArrayInfo.ranges_array[counter].range_handle,
				    index_to_start);
		    
		    p_this->ranges_data[index_to_start].range_state = 
			E_RANGE_BLOCKED ; 
		    /* Billy TBD add here the state of "warn no PECM". 
		       meanwhile added here "default". */
		    ms_status = MS_STATUS_NO_PECM ;
		    break;
		default:
		    /* upon receiving unknown status , move it to BLOCK */
		    XDEBUG_TRACE1_3("status returned = %d !!!  move range handle %#x index %d to blocked ", 
				    ActivatedArrayInfo.ranges_array[counter].status , 
				    ActivatedArrayInfo.ranges_array[counter].range_handle,
				    index_to_start); 
		    p_this->ranges_data[index_to_start].range_state = 
			E_RANGE_BLOCKED ; 
		    break; 
		    
	    } /* end of switch on range state */
	} /* end of if range index found */
	
	/* increment to the next activated range if exists */
	index_to_start = INC_INDEX_IN_RANGES_ARRAY(index_to_start) ; 
    } /* end of loop on activated array */

XDEBUG_EXIT_POINT:

    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_WARN1_1("range activated callback returned with error %s.",
		     MS_COMMON_StatusToString(ms_status));  
    }
    return ms_status; 
}


/*****************************************************************************\
    \helper private functions. implementation.
\*****************************************************************************/

/** 
 * @brief RANGE_ResetEntry will reset specific range entry. 
 * 
 * @param p_this        - pointer to range manager
 * @param index_to_reset  - specific index to reset.
 */

PRVFUNC void RANGE_ResetEntry(RANGE_MGR_SERVER 	*p_this,
			      int 		 index_to_reset)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_ResetEntry");
    XDEBUG_TRACE2_2("reset handle %#x , index in array %d", 
		    p_this->ranges_data[index_to_reset].range_data.range_handle,
		    index_to_reset);
    p_this->ranges_data[index_to_reset].range_state = E_RANGE_INITIAL ; 
    p_this->ranges_data[index_to_reset].range_data.range_handle = 
	MSM_RANGE_ILLEGAL_RANGE_HANDLE ; 
    p_this->ranges_data[index_to_reset].range_data.highest_pkt_num = ms_zero64 ; 
    p_this->ranges_data[index_to_reset].range_data.lowest_pkt_num  = ms_zero64 ; 
    
}


/** 
 * @brief FindIndexByHandle retrieves index in the ranges array corresponding
 *        to a given range handle. 
 *  
 * @param p_this     - pointer to range manager
 * @param index_to_start - hint to start with. (should save some time in most cases)
 * @param range_hndl  - handle to search by. 
 * 
 * @return range index if found , INDEX_NOT_FOUND otherwise.
 */
PRVFUNC unsigned int FindIndexByHandle(
                                const RANGE_MGR_SERVER 	*p_this ,
				unsigned int          	 index_to_start ,
				uint32_t            	 range_hndl)
{
    XDEBUG_DEFINE_FUNC_INFO("FindIndexByHandle");    
    int 		counter 	    = 0 ; 

    for (counter= 0  ;
	 counter < MAX_REQUESTED_RANGES_NUM ; 
	 counter++)  
    {
	/*
	 * the range_handle equals , we now have to update the
	 * array . chagnes their states etc....
	 */

	if( p_this->ranges_data[index_to_start].range_data.range_handle == 
	    range_hndl)
	{
	    break; 
	}
	index_to_start = INC_INDEX_IN_RANGES_ARRAY(index_to_start); 
    }
    /* not found */
    if(counter == MAX_REQUESTED_RANGES_NUM )
    {
	    XDEBUG_TRACE1_2("can't find handle %#x , received start index %d ", 
			   range_hndl,index_to_start); 
	    index_to_start = INDEX_NOT_FOUND ; 
    }
    return index_to_start ; 
}


/** 
 * @brief finds the first index to refresh. 
 * @param p_this  pointer to range manager server. 
 * @param p_refresh_data_array  - refreshed array.
 * @param num_of_ranges_to_refresh - received number to refresh.
 * @param start_index_in_refreshed_array - start index in received array
 * @param start_index_in_ranges_array -  start index in our ranges array.
 * 
 * 
 * @temporal synchronous, immediate
 */
PRVFUNC void FindStartIndexToRefresh(
    _in_ RANGE_MGR_SERVER      	*p_this, 
    _in_ MSM_RANGE_REFRESH_DATA	*p_refresh_data_array,
    _in_ uint16_t		 num_of_ranges_to_refresh, 
    _out_ unsigned int 		*start_index_in_refreshed_array,
    _out_ unsigned int 		*start_index_in_ranges_array)
{
    XDEBUG_DEFINE_FUNC_INFO("FindStartIndexToRefresh");    
    /* The algorithm is to find the first place in which needed to be 
       prepared/activated first.
       this is made by looping over the array given 'p_refresh_data_array'
       and for each member , check whether it's blocked or waiting_to_be_activated. 
       we'll break upon the first range we find.
       we still need to handle a case in which for example we receive a array 0-6
       , the first one (index 0 )is blocked or waiting_to_be_activated ,
       however ,index 6 might have also blocked range 
       which shoudl be activated before. so this requires a special hanldling.*/
    uint16_t  	index_to_start = 0u;
    uint16_t    temp_index     = 0 ; 
    int 	refresh_start_index ;

    *start_index_in_ranges_array = 0 ; 
    *start_index_in_refreshed_array = 0 ; 

    for(refresh_start_index = 0 ;
	refresh_start_index  < num_of_ranges_to_refresh ; 
	refresh_start_index++)
    {
	index_to_start = 
	    FindIndexByHandle(p_this,
			      index_to_start,
			      p_refresh_data_array[refresh_start_index].range_handle); 
	if( index_to_start == INDEX_NOT_FOUND) 
	{
	    /*
	     * something is strange . how come we don't have the range
	     * handle in our array ??? 
	     */
	    XDEBUG_WARN1_2("couldn't find range handle %#x refreshed , refresh_start_index =%d",
			   p_refresh_data_array[refresh_start_index].range_handle, refresh_start_index) ; 
	    index_to_start = 0; 
	    continue; 
	}
	if((p_this->ranges_data[index_to_start].range_state ==  E_RANGE_BLOCKED) ||
	   (p_this->ranges_data[index_to_start].range_state ==  E_RANGE_WAITING_TO_BE_ACTIVATED))
	{
	    /*now we only need to see whether we're in the first range*/
	    if ((refresh_start_index == 0) && (num_of_ranges_to_refresh != 1))
	    {
		XDEBUG_TRACE1_0("refresh at index 0 is candidate , check from the other end...");
		temp_index = FindIndexByHandle(p_this,
				  index_to_start , 
				  p_refresh_data_array[num_of_ranges_to_refresh-1].range_handle);

		if( temp_index != INDEX_NOT_FOUND) 
		{
		    if((p_this->ranges_data[temp_index].range_state ==  E_RANGE_BLOCKED) ||
		       (p_this->ranges_data[temp_index].range_state ==  E_RANGE_WAITING_TO_BE_ACTIVATED))
		    {
			XDEBUG_TRACE1_1("index %d in our array is blocked or waiting to be activated , start from it" , 
					temp_index);
			refresh_start_index = num_of_ranges_to_refresh-1;
			index_to_start = temp_index ; 
		    }
		}
	    }
	    XDEBUG_TRACE1_1("Found candidate to start refresh at index %d " , refresh_start_index );
	    break; 
	}
    }
    if((index_to_start != INDEX_NOT_FOUND) && 
       (refresh_start_index != num_of_ranges_to_refresh))
    {
	*start_index_in_refreshed_array = refresh_start_index ; 
	*start_index_in_ranges_array = index_to_start ;
    }

}

/******************************************************************************/
 

/** 
 * @brief callback from metadata that a playback session is opened. 
 *        we'll notify the range_mgr_server so a ranges could 
 *        be reqeusted. 
 *        Note: 
 *        The response is made from MD thread. simply call the 
 *        range manager to send a message to event manager. 
 * 
 * @param session_hndl  - A session handle for the playback session.
 * @param MCM_handle      - An MCM handle sent with the call to
 *                          MSM_RANGE_OpenPlaybackSession.
 * @param cookie          - The cookie sent with the call to 
 *       	            MSM_RANGE_OpenPlaybackSession
 * @param status          - MSM_RANGE_STATUS_OK If successful a session handle was
 *                          allocated.
 */
PRVFUNC void MSM_PlaybackSessionOpenedClbk(
                                 MSM_RANGE_SESSION_HANDLE    session_hndl,
				 MCM_MEDIACONN_HANDLE        MCM_handle,
				 MSM_RANGE_USER_COOKIE       cookie,
				 SYSTEM_STATUS	             sys_status)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_PlaybackSessionOpenedClbk");        
      
    MS_STATUS            ms_status = MS_STATUS_OK ; 
    RANGE_MGR_SERVER 	*range_mgr_server         ; 

    XDEBUG_TRACE1_0("inside MSM_PlaybackSessionOpenedClbk ") ; 

    /* check returned status */
    if(sys_status != MSM_RANGE_STATUS_OK)
    {
	if(sys_status == MSM_RANGE_STATUS_SESSION_ALREADY_ALLOCATED)
	{
	    XDEBUG_ERR1_0(" Failed to opend session : "
			    "MSM_RANGE_STATUS_SESSION_ALREADY_ALLOCATED " );
	    ms_status = MS_STATUS_ERROR ; 
	}
	if(sys_status == MSM_RANGE_STATUS_INVALID_MCM_HANDLE)
	{
	    XDEBUG_ERR1_1(" Failed to opend session : "
			    "MSM_RANGE_STATUS_INVALID_MCM_HANDLE conn : %d" , MCM_handle );
	    ms_status = MS_STATUS_ERROR ; 
	}
    }

    /* notify the range manager.
       Note that we do not bother to go through a message to the middle Q
       thread, as the only thing done in this call is a message to the 
       event manager thread, and this need not be synchronized with other,
       MSM_RANGE calls, as this is a job. No range requests will be done by 
       higher level till this job finishes.  */
    range_mgr_server = (RANGE_MGR_SERVER*)cookie ; 
    range_mgr_server->session_hndl = session_hndl ; 
    /* Billy TBD it seems MASRIACH to access the memory from the MDI thread,
       even though I cannot think of a bug it can cause. */
    
    RANGE_MGR_SERVER_SessionHasBeenOpened(range_mgr_server , ms_status) ; 
}


/** 
 * @brief callback from metadata that the session has been closed. 
 *        send message to ourselves to handle it from our context.
 * 
 * @param session_hndl  - A session handle for the playback session.
 * @param cookie          - The cookie sent with the call to 
 *       	            MSM_RANGE_OpenPlaybackSession
 * @param status          - MSM_RANGE_STATUS_OK If successful a session handle was
 *                          allocated.
 */
PRVFUNC void MSM_PlaybackSessionClosedClbk(
                                 MSM_RANGE_SESSION_HANDLE   session_hndl,
				 MSM_RANGE_USER_COOKIE      cookie,
				 SYSTEM_STATUS              sys_status) 
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_PlaybackSessionClosedClbk");        

    RESPONSE_MESSAGES   messageToSend ; 
    RANGE_MGR_SERVER *p_this = (RANGE_MGR_SERVER*)cookie; 

    XDEBUG_TRACE2_0("MSM_PlaybackSessionClosedClbk "); 
    
    /* Build a message and send it to 'intermediate' Q. */
    messageToSend.type = RESPONSE_TYPE_SESSION_CLOSED ; 
    messageToSend.range_mgr_server = p_this;   
    messageToSend.rangeResponse.session_closed_info_msg.status  = sys_status ; 

    XDEBUG_TRACE1_0("CLOSED -  send message....");
    MS_PORT_SendMessage (RangeMsgQHandle,
			 &messageToSend ,
			 sizeof(RESPONSE_MESSAGES));  
}


/** 
 * @brief callback from metadata with the requested range . simply fill 
 *        RequestedArrayInfo struct and hanlde it from our thread
 * 
 * @param session_hndl   - A session handle for the playback session.
 * @param p_ranges_array    - An array of ranges and their data.
 *                          The ranges are in order of position, with the
 *			    closest to the packet specified first.
 *			
 * @param ranges_array_size - The number of ranges in p_ranges_array
 * @param sync_num         - A unique number used for synchronization between 
 *                          the time this listener is received and the time 
 *			    MSM_RANGE_NEW_RNG_AVAIL_LISTENER is received.
 * @param cookie          - The cookie sent with the call to MSM_RANGE_OpenPlaybackSession
 * @param status          - MSM_RANGE_STATUS_OK Ranges data was calculated successfully.
 */
PRVFUNC void MSM_RangeRequestedClbk(MSM_RANGE_SESSION_HANDLE  session_hndl,
				MSM_RANGE_DATA	          *p_ranges_array,
				uint16_t	          ranges_array_size,
				/* SM: sync_number is for refresh race */
				uint32_t                  sync_num,
				MSM_RANGE_USER_COOKIE	  cookie,
				SYSTEM_STATUS	          status)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_RangeRequestedClbk");        

    int ranges_array_counter 	       	 = 0 ; 
    RequestedArrayInfo.ranges_array_size = ranges_array_size ; 
    RequestedArrayInfo.session_hndl      = session_hndl ; 
    RequestedArrayInfo.sync_num          = sync_num ; 
    RequestedArrayInfo.cookie          	 = cookie ; 
    RequestedArrayInfo.status          	 = status ; 

    XDEBUG_TRACE2_0("MSM_RangeRequestedClbk"); 
    /* 
     * all needed to do is copy to our RequestedArrayInfo structure. 
     * we'll handle the ranges from our context 
     */
    for(ranges_array_counter = 0 ; 
	ranges_array_counter < ranges_array_size ; 
	ranges_array_counter ++)
    {
	/*Set packet/time boundaries of requested ranges. */
	xint64_t_to_XI64(&p_ranges_array[ranges_array_counter].lowPktNum ,
			 &RequestedArrayInfo.ranges_array[ranges_array_counter].lowest_pkt_num); 
	xint64_t_to_XI64(&p_ranges_array[ranges_array_counter].highPktNum,
			 &RequestedArrayInfo.ranges_array[ranges_array_counter].highest_pkt_num) ; 
	xint64_t_to_XI64(&p_ranges_array[ranges_array_counter].lowTime ,
			 &RequestedArrayInfo.ranges_array[ranges_array_counter].lowest_time);
	xint64_t_to_XI64(&p_ranges_array[ranges_array_counter].highTime,
			 &RequestedArrayInfo.ranges_array[ranges_array_counter].highest_time) ;

	
	RequestedArrayInfo.ranges_array[ranges_array_counter].range_handle = 
	    p_ranges_array[ranges_array_counter].range_handle ; 

	
	RequestedArrayInfo.ranges_array[ranges_array_counter].status = 
	    p_ranges_array[ranges_array_counter].status ; 
	
	RequestedArrayInfo.ranges_array[ranges_array_counter].ranges_handles_size = 
	    p_ranges_array[ranges_array_counter].ranges_array_size ; 
	/*memcopy the ranges internal structure.*/
	if(p_ranges_array[ranges_array_counter].ranges_array_size != 0 )
	{
	    memcpy(RequestedArrayInfo.ranges_array[ranges_array_counter].ranges_handles,
		   p_ranges_array[ranges_array_counter].pRanges_array,
		   p_ranges_array[ranges_array_counter].ranges_array_size * sizeof(MSM_RANGE_HANDLE)); 
	}
    }
    /* release our thread to handle the request response */
    MS_PORT_ReleaseSemaphore(RangeSyncSemaphore);  
}


/** 
 * @brief This callback function notifies the client that there is a new range
 *
 * @param session_hndl   - A session handle for the playback session.
 * @param stream_component  - A stream component (elementary stream pid) 
 *                           that the new range is relevant for.
 * @param sync_num         - A unique number used for synchronization between 
 *	                     the time this listener is received and the time 
 *			     MSM_RANGE_REQUESTED_LISTENER is received.
 * @param cookie           - The cookie sent with the call to 
 *                           MSM_RANGE_OpenPlaybackSession
 */
PRVFUNC void MSM_RangeNewAvailableClbk (
    			       MSM_RANGE_SESSION_HANDLE session_hndl,
    			       uint16_t         	stream_component,
    			       uint32_t                 sync_num,
    			       MSM_RANGE_USER_COOKIE 	cookie)
    
{ 
    XDEBUG_DEFINE_FUNC_INFO("MSM_RangeNewAvailableClbk");        

    RESPONSE_MESSAGES msg; 
    
    XDEBUG_TRACE1_3("session_hdl %d, stream_component %d, sync num %d", 
		    session_hndl,
		    stream_component,
		    sync_num); 
    
    /* Build a message and send it to 'intermediate Q'.   */
    msg.type = RESPONSE_TYPE_NEW_RANGE; 
    msg.range_mgr_server = (RANGE_MGR_SERVER *)cookie;   
    msg.rangeResponse.new_range_info_msg.session_hndl = session_hndl;
    msg.rangeResponse.new_range_info_msg.stream_component = stream_component;
    msg.rangeResponse.new_range_info_msg.sync_number = sync_num; 

    XDEBUG_TRACE1_0("NEW RANGE - send message....");
    MS_PORT_SendMessage (RangeMsgQHandle,
			 &msg,
			 sizeof(RESPONSE_MESSAGES));
}


/** 
 * @brief  This callback function notifies the client that there is an update
 *         to an existing range (or adding more ranges...).
 *         SM TBD: the ranges to update should be activated/waiting to be activated
 *         already ? 
 *         in such case there could be only max of two such ranges....
 * 
 * @param session_hndl    - A session handle for the playback session.
 * @param p_ranges_array  - An array of ranges and their data.
 *                          The ranges are in order of position, with the
 *			    closest to the packet specified first.
 * @param ranges_array_size  - The number of ranges in p_ranges_array
 * @param cookie          - The cookie sent with the call to 
 *                          MSM_RANGE_OpenPlaybackSession
 */
PRVFUNC void MSM_RangeUpdatedClbk(  
                               MSM_RANGE_SESSION_HANDLE  session_hndl,
			       MSM_RANGE_DATA		*p_ranges_array,
			       uint16_t		 	 ranges_array_size,
			       MSM_RANGE_USER_COOKIE	 cookie)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_RangeUpdatedClbk");        
    
    RANGE_MGR_SERVER 	*p_this = (RANGE_MGR_SERVER *)cookie ; 
    RESPONSE_MESSAGES    messageToSend ; 
    int 		 ranges_array_counter ; 

    XDEBUG_TRACE1_1("number of range updated: ranges_array_size=%d", ranges_array_size); 
    
    
    /* Build a message and send it to 'intermediate' Q.   */
    messageToSend.type = RESPONSE_TYPE_UPDATED; 
    messageToSend.range_mgr_server = p_this;   
    messageToSend.rangeResponse.updated_array_info_msg.session_hndl 	 = 
	session_hndl ; 
    messageToSend.rangeResponse.updated_array_info_msg.ranges_array_size = 
	ranges_array_size; 

    for(ranges_array_counter = 0 ; 
	ranges_array_counter < ranges_array_size ; 
	ranges_array_counter ++)
    {
	xint64_t_to_XI64(
	    &p_ranges_array[ranges_array_counter].lowPktNum ,
	    &messageToSend.rangeResponse.updated_array_info_msg.ranges_array[ranges_array_counter].lowest_pkt_num); 

	xint64_t_to_XI64(
	    &p_ranges_array[ranges_array_counter].highPktNum,
	    &messageToSend.rangeResponse.updated_array_info_msg.ranges_array[ranges_array_counter].highest_pkt_num) ; 
	/*Copy the time boundaries of the updated ranges.*/
	xint64_t_to_XI64(&p_ranges_array[ranges_array_counter].lowTime ,
	    &messageToSend.rangeResponse.updated_array_info_msg.ranges_array[ranges_array_counter].lowest_time) ;
	xint64_t_to_XI64(&p_ranges_array[ranges_array_counter].highTime,
	    &messageToSend.rangeResponse.updated_array_info_msg.ranges_array[ranges_array_counter].highest_time) ;

	messageToSend.rangeResponse.updated_array_info_msg.ranges_array[ranges_array_counter].range_handle = 
	    p_ranges_array[ranges_array_counter].range_handle ; 
		
	messageToSend.rangeResponse.updated_array_info_msg.ranges_array[ranges_array_counter].status = 
	    p_ranges_array[ranges_array_counter].status ; 
	messageToSend.rangeResponse.updated_array_info_msg.ranges_array[ranges_array_counter].ranges_handles_size = 
	    p_ranges_array[ranges_array_counter].ranges_array_size ; 

	if(p_ranges_array[ranges_array_counter].ranges_array_size != 0 )
	{
	    memcpy(messageToSend.rangeResponse.updated_array_info_msg.ranges_array[ranges_array_counter].ranges_handles,
		   p_ranges_array[ranges_array_counter].pRanges_array,
		   p_ranges_array[ranges_array_counter].ranges_array_size * sizeof(MSM_RANGE_HANDLE)); 
	}
    }

    /*
     * send ranges to the range_manager. the API against the 
     * metadata will be made with the range_manager later. 
     */ 
    XDEBUG_TRACE1_0("UPDATED -  send message....");
    MS_PORT_SendMessage (RangeMsgQHandle,
			 &messageToSend ,
			 sizeof(RESPONSE_MESSAGES));  
}
 

/** 
 * @brief callback from metadata with the prepared range .send a message 
 *        to handle this from our context 
 * @param session_hndl       - A session handle for the playback session.
 * @param p_ranges_array        - An array of ranges and their data.
 *                              The ranges are in order of position, with the
 *			        closest to the packet specified first.
 *			
 * @param num_of_ranges_prepared - The number of ranges in p_ranges_array
 * @param cookie              - The cookie sent with the call to MSM_RANGE_OpenPlaybackSession
 * @param status              - MSM_RANGE_STATUS_OK Ranges data was calculated successfully.
 */
PRVFUNC void MSM_RangePreparedClbk (
                        MSM_RANGE_SESSION_HANDLE  session_hndl,
			MSM_RANGE_HANDLE_AND_STATUS      *p_ranges_array,
			uint16_t	                  num_of_ranges_prepared,
			MSM_RANGE_USER_COOKIE	          cookie,
			SYSTEM_STATUS        	          status)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_RangePreparedClbk");        
    RANGE_MGR_SERVER 	*p_this = (RANGE_MGR_SERVER *)cookie ; 
    RESPONSE_MESSAGES  	 messageToSend ; 

    /* Build a message and send it to intermediate Q. */

    XDEBUG_TRACE1_1("RANGE PREPARED : range array size : %d.",
		    num_of_ranges_prepared); 
    
    messageToSend.type = RESPONSE_TYPE_PREPARED ; 
    messageToSend.range_mgr_server = p_this;   
    messageToSend.rangeResponse.prepared_array_info_msg.status          = status ; 
    messageToSend.rangeResponse.prepared_array_info_msg.session_hndl =
	session_hndl; 
    messageToSend.rangeResponse.prepared_array_info_msg.ranges_array_size = 
	num_of_ranges_prepared; 

    if ((sizeof(MSM_RANGE_HANDLE_AND_STATUS) * num_of_ranges_prepared) > 
	sizeof(messageToSend.rangeResponse.prepared_array_info_msg.ranges_array))
    {
	/* This is an unexpected edge case. */
	MS_ASSERT_ZERO("The message buffer is too small and cannot hold the entire ranges");
        messageToSend.rangeResponse.prepared_array_info_msg.ranges_array_size = 
	    sizeof(messageToSend.rangeResponse.prepared_array_info_msg.ranges_array) / sizeof(MSM_RANGE_HANDLE_AND_STATUS);
  
    }
    memcpy(messageToSend.rangeResponse.prepared_array_info_msg.ranges_array,
	   p_ranges_array,
	   (messageToSend.rangeResponse.prepared_array_info_msg.ranges_array_size * sizeof(MSM_RANGE_HANDLE_AND_STATUS))); 

    XDEBUG_TRACE1_0("PREPARED -  send message....");
    MS_PORT_SendMessage (RangeMsgQHandle,
			 &messageToSend ,
			 sizeof(RESPONSE_MESSAGES));  
}


/** 
 * @brief callback from metada upon range activate request ...
 *        simply fill our ActivatedArrayInfo structure and hanlde it 
 *        from our context.
 *        
 * @param session_hndl    - A session handle for the playback session.
 * @param p_ranges_array     - An array of ranges and their data.
 *                           The ranges are in order of position, with the
 *			     closest to the packet specified first.
 * @param ranges_array_size  - The number of ranges in p_ranges_array
 * @param cookie           - The cookie sent with the call to 
 *                           MSM_RANGE_OpenPlaybackSession
 * @param status           - MSM_RANGE_STATUS_OK Ranges data was calculated
 *                           successfully.
 */
PRVFUNC void MSM_RangeActivatedClbk( 
                               MSM_RANGE_SESSION_HANDLE    	 session_hndl,
			       MSM_RANGE_HANDLE_AND_STATUS 	*p_ranges_array,
			       uint16_t		    	 	 ranges_array_size,
			       MSM_RANGE_USER_COOKIE	    	 cookie,
			       SYSTEM_STATUS	  		 status)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_RangeActivatedClbk");    


    XDEBUG_TRACE1_0("in activated range callback.."); 

    ActivatedArrayInfo.ranges_array_size = ranges_array_size ; 
    ActivatedArrayInfo.session_hndl      = session_hndl ; 
    ActivatedArrayInfo.cookie          	 = cookie ; 
    ActivatedArrayInfo.status          	 = status ;

    if (ActivatedArrayInfo.ranges_array_size <= MAX_REQUESTED_RANGES_NUM)
    {
	memcpy(ActivatedArrayInfo.ranges_array , 
	       p_ranges_array ,
	       sizeof(MSM_RANGE_HANDLE_AND_STATUS) * ActivatedArrayInfo.ranges_array_size) ; 
    }
    else
    {
	/* This is an unexpected edge case. */
	MS_ASSERT_ZERO("The message buffer is too small and cannot hold the entire ranges");
    }
    /* release our thread to handle the activate response */
    MS_PORT_ReleaseSemaphore(RangeSyncSemaphore);  
}


/** 
 * @brief This callback function notifies the client that it should 
 *        re-prepare the specified ranges.
 * 
 * @param session_hndl 
 * @param pRange_handle_array 
 * @param range_handle_array_size 
 * @param cookie 
 */
PRVFUNC void MSM_RangeRefreshedClbk  (
                        MSM_RANGE_SESSION_HANDLE  	 session_hndl,
			MSM_RANGE_REFRESH_DATA	 	*p_refresh_data_array,
			uint16_t		  	 num_of_ranges_to_refresh,
			MSM_RANGE_USER_COOKIE	  	 cookie)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_RangeRefreshedClbk");    
    RANGE_MGR_SERVER *p_range_mgr_srv = (RANGE_MGR_SERVER *)cookie ; 
    RESPONSE_MESSAGES  messageToSend ; 

    XDEBUG_TRACE2_0("MSM_RangeRefreshedClbk"); 
    XDEBUG_WARN1_1("request to refresh %d ranges" , num_of_ranges_to_refresh);
    /*sanity.*/
    if(num_of_ranges_to_refresh == 0 )
    {
	XDEBUG_WARN1_0("request to refresh with number 0 ");
	return ;
    }
    /* Build a message and send it to 'intermediate' Q.  */
    messageToSend.type = RESPONSE_TYPE_REFRESHED ; 
  
    messageToSend.range_mgr_server = p_range_mgr_srv;   
    messageToSend.rangeResponse.refreshed_array_info_msg.session_hndl = 
	session_hndl ; 

    messageToSend.rangeResponse.refreshed_array_info_msg.ranges_array_size = 
	num_of_ranges_to_refresh; 
    
    if (messageToSend.rangeResponse.refreshed_array_info_msg.ranges_array_size <= MAX_REQUESTED_RANGES_NUM) /* this is needed for resolving kw critical error */
    {
	memcpy(messageToSend.rangeResponse.refreshed_array_info_msg.ranges_array,
	       p_refresh_data_array,
	       sizeof(MSM_RANGE_REFRESH_DATA)*messageToSend.rangeResponse.refreshed_array_info_msg.ranges_array_size); 

	/*
	 * send ranges to the range_manager. the API against the 
	 * metadata will be made with the range_manager later. 
	 */ 
	MS_PORT_SendMessage (RangeMsgQHandle,
			     &messageToSend ,
			     sizeof(RESPONSE_MESSAGES));    
    }
    else
    {
	MS_ASSERT_ZERO("ranges_array_size is out of range");
    }
}


/** 
 * @brief RANGE_RangesRefreshed received from range manager , 
 *        hanlde the refresh request from our context. 
 * 
 * @param p_this               - pointer to range manager. 
 * @param p_refresh_data_array    - refreshed hanlde's array 
 * @param num_of_ranges_to_refresh - number of ranges to refresh.
 */
PUBFUNC void 	RANGE_RangesRefreshed(  RANGE_MGR_SERVER       	*p_this, 
					MSM_RANGE_REFRESH_DATA	*p_refresh_data_array,
					uint16_t		 num_of_ranges_to_refresh)
{
    XDEBUG_DEFINE_FUNC_INFO("	RANGE_RangesRefreshed");    

    MS_STATUS ms_status = MS_STATUS_OK ; 
    XBOOL refreshed_ranges = XFALSE;
    unsigned int index_to_refresh = 0u ; 
    /* 
     * This parameter is used to find the index in the received array
     * which will be refreshed. We'll assign the number to the handles which 
     * should be refreshed first.
     */ 
    unsigned int 	refresh_index_in_received_array	= 0u ; 
    int 		counter ; 

    MS_ASSERT((p_refresh_data_array != XNULL) && (num_of_ranges_to_refresh > 0)); 
    
    FindStartIndexToRefresh(p_this, 
			    p_refresh_data_array,
			    num_of_ranges_to_refresh , 
			    &refresh_index_in_received_array , 
			    &index_to_refresh);
    XDEBUG_TRACE1_1("first index in received array to start with is %d  ",
		    refresh_index_in_received_array );
    /*
     * We wish to find the first place needed to be refreshed, so that 
     * requesting the ranges will keep the previously order. 
     * this ofcourse is true only if the ranges to refresh are consecutive. 
     * for the mean time , we assume they're. 
     */
    for (counter = 0  ; 
	 counter < num_of_ranges_to_refresh ; 
	 counter ++ )
    { 
	index_to_refresh = FindIndexByHandle(
	                   p_this,
			   index_to_refresh, /*!< @brief we don't know where to start from , 
					     so we'll start from the last place found */
			   p_refresh_data_array[refresh_index_in_received_array].range_handle); 
	
	if( index_to_refresh == INDEX_NOT_FOUND) 
	{
	    XDEBUG_WARN1_2("couldn't find range handle %#x refreshed , refresh index = %d",
			   p_refresh_data_array[refresh_index_in_received_array].range_handle, 
			   refresh_index_in_received_array); 
	    /* advance index from the received array to next entry */
	    refresh_index_in_received_array =
		(refresh_index_in_received_array +1) % num_of_ranges_to_refresh ; 
	    index_to_refresh = 0 ; 
	    continue; 
	}
	refreshed_ranges = XTRUE; 
	XDEBUG_TRACE1_3("found handle %#x in received array at index %d , "
			"in our ranges array at index %#x ",
			p_refresh_data_array[refresh_index_in_received_array].range_handle , 
			refresh_index_in_received_array, 
			index_to_refresh);

	if(p_refresh_data_array[refresh_index_in_received_array].refreshAction == 
	   MSM_RANGE_REFRESH_ACTIONPrepare)
	{
	    ms_status = RangeFSM_HandleRefreshedPreparedRanges(
		               p_this ,
			       index_to_refresh);
	    
	}
	else if(p_refresh_data_array[refresh_index_in_received_array].refreshAction == 
		MSM_RANGE_REFRESH_ACTIONActivate) 
	{
	    ms_status = RangeFSM_HandleRefreshedActivatedRanges(
                               p_this ,
			       index_to_refresh);
	}
	else 
	{
	    /* comment to suppress MISRA.IF.NO_ELSE; trace/assert is out in release */
	    XDEBUG_ERR1_1("range refresh clbk. refresh type (%d) not known" ,
			       p_refresh_data_array[refresh_index_in_received_array].refreshAction);
	    MS_ASSERT_ZERO("range refresh clbk on wrong state"); 
	}

	refresh_index_in_received_array =
	    (refresh_index_in_received_array +1) % num_of_ranges_to_refresh ; 
    }
    if( refreshed_ranges == XTRUE) 
    {
	RANGE_MGR_SERVER_RangesHasBeenRefreshed(p_this,ms_status); 
    }
    else
    {
	XDEBUG_TRACE1_0("Refreshed received but non of the handles are valid");
    }
}

/** 
 * @brief unactivate an already activated range. 
 * 
 * @param p_this           - pointer to range manager 
 * @param range_index      - range index . 
 * 
 * @temporal synchronous ,  immediate
 */
PUBFUNC XBOOL RANGE_DeactivateRange( RANGE_MGR_SERVER 	*p_this,
				    int 		 range_index) 
{

    XDEBUG_DEFINE_FUNC_INFO("RANGE_DeactivateRange");    
    XBOOL deactivated = XFALSE; 
    
    if((p_this->ranges_data[range_index].range_state !=  E_RANGE_ACTIVATED ) &&
       (p_this->ranges_data[range_index].range_state !=  E_RANGE_WAITING_TO_BE_ACTIVATED) )
    {
	XDEBUG_TRACE1_1("Request to unactivate index %d , but range already unactivated " ,
			range_index); 
    }
    else /* waiting to be activated or already activated...*/
    {
        if(p_this->ranges_data[range_index].range_state ==  E_RANGE_WAITING_TO_BE_ACTIVATED)
	{
	    p_this->ranges_data[range_index].range_state =  E_RANGE_PREPARING ; 
	}
	else if(p_this->ranges_data[range_index].range_state == E_RANGE_ACTIVATED)
	{
	    p_this->ranges_data[range_index].range_state =  E_RANGE_PREPARED ; 
	    deactivated = XTRUE; 
	}
	else
	{
	    /* comment to suppress MISRA.IF.NO_ELSE; trace is out in release */
	    XDEBUG_WARN1_1("request to unactivate range in state %s " , 
			   RANGE_MGR_SERVER_RangeStateToString(p_this , range_index));
	}
    }
    return deactivated ; 

}

/** 
 * @brief MSM_RangeReleasedClbk , notification upon range released. 
 *        note that all simultaneity released ranges should come 
 *        in one callback . 
 * 
 * @param session_hndl      - session handle . 
 * @param p_ranges_array    - response array. 
 * @param ranges_array_size - array size. 
 * @param cookie            - range manager object. 
 * @param status            - released status. 
 */
PRVFUNC void MSM_RangeReleasedClbk (MSM_RANGE_SESSION_HANDLE     session_hndl,
			    MSM_RANGE_HANDLE_AND_STATUS *p_ranges_array,
			    uint16_t		     	 ranges_array_size,
			    MSM_RANGE_USER_COOKIE	 cookie,
			    SYSTEM_STATUS	         status)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_RangeReleasedClbk");    


    XDEBUG_TRACE1_0("in released range callback.."); 
    ReleasedArrayInfo.ranges_array_size = ranges_array_size ; 
    ReleasedArrayInfo.session_hndl     	= session_hndl ; 
    ReleasedArrayInfo.cookie          	= cookie ; 
    ReleasedArrayInfo.status          	= status ; 

    if (ReleasedArrayInfo.ranges_array_size <= MAX_REQUESTED_RANGES_NUM)
    {    
	memcpy(ReleasedArrayInfo.ranges_array , 
	       p_ranges_array ,
	       sizeof(MSM_RANGE_HANDLE_AND_STATUS) * ReleasedArrayInfo.ranges_array_size) ; 
    }
    else
    {
	/* This is an unexpected edge case. */
	MS_ASSERT_ZERO("The message buffer is too small and cannot hold the entire ranges");
    }

    MS_PORT_ReleaseSemaphore(RangeSyncSemaphore);  
}


/** 
 **@brief This callback function notifies the client about the activation
 *         data of the ranges of a specific stream component.
 * 
 * @param session_hndl 
 * @param pActivation_data_array 
 * @param activation_data_array_size 
 * @param cookie 
 * @param status 
 */
PRVFUNC void MSM_RangeActivationDataClbk (
                     MSM_RANGE_SESSION_HANDLE   session_hndl,
		     MSM_RANGE_ACTIVATION_DATA *p_ranges_array,
		     uint16_t            	activationArraySize,
		     MSM_RANGE_USER_COOKIE	cookie,
		     SYSTEM_STATUS		status)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_RangeActivationDataClbk");        


    XDEBUG_TRACE1_0("inside MSM_RangeActivationDataClbk .."); 
    ActivationDataArrayInfo.ranges_array_size = activationArraySize ; 
    ActivationDataArrayInfo.session_hndl     = session_hndl ; 
    ActivationDataArrayInfo.cookie          = cookie ; 
    ActivationDataArrayInfo.status          = status ; 

    if (ActivationDataArrayInfo.ranges_array_size <= MAX_REQUESTED_RANGES_NUM)
    {
	memcpy(ActivationDataArrayInfo.ranges_array , 
	       p_ranges_array ,
	       sizeof(MSM_RANGE_ACTIVATION_DATA) * ActivationDataArrayInfo.ranges_array_size) ; 
    }
    else
    {
	/* This is an unexpected edge case. */
	MS_ASSERT_ZERO("The message buffer is too small and cannot hold the entire ranges");
    }
    MS_PORT_ReleaseSemaphore(RangeSyncSemaphore);  
}


/** 
 * @brief terminate range . destroys all semaphores and threads.
 */
PUBFUNC void RANGE_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_Term");    
    RESPONSE_MESSAGES messageToSend; 

    XDEBUG_TRACE1_0("RANGE_Term"); 
    MS_PORT_DestroySemaphore(RangeSyncSemaphore);
    messageToSend.type = RESPONSE_TYPE_TERMINATE ; 
    MS_PORT_SendMessage (RangeMsgQHandle,
			 &messageToSend ,
			 sizeof(RESPONSE_MESSAGES));  
    
#ifdef MSM_RANGE_SIMULATOR
    msm_range_term() ;  
#endif

} 


/** 
 * @brief RangeListenersRegister registers to MDI on 
 *        request/prepare/activate etc ranges. 
 */
PRVFUNC void RangeListenersRegister()
{
    XDEBUG_DEFINE_FUNC_INFO("RangeListenersRegister");    
    MSM_RANGE_LISTENERS rangeListeners = {
	                   MSM_PlaybackSessionOpenedClbk,
			   MSM_PlaybackSessionClosedClbk, 
			   MSM_RangeRequestedClbk,
			   MSM_RangeNewAvailableClbk,
			   MSM_RangeUpdatedClbk,
			   MSM_RangePreparedClbk,
			   MSM_RangeActivatedClbk,
			   MSM_RangeRefreshedClbk,
			   MSM_RangeReleasedClbk,
			   MSM_RangeActivationDataClbk
    }; 
    /* register for listerns of metadata.     */
    XDEBUG_TRACE1_0("RangeListenersRegister called..."); 
    MSM_RANGE_RegisterListeners(&rangeListeners);
}

    
/** 
 * @brief RANGE_Create simply create semaphore and starts the
 *        thread fo the intermediate thread.
 */
PUBFUNC MS_STATUS RANGE_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("initialInitCammRange");    
    MS_STATUS ms_status = MS_STATUS_OK; 
    XDEBUG_TRACE1_0("RANGE_Init called..."); 
    MS_PORT_CreateSemaphore(&RangeSyncSemaphore , 0 ); /* locked */
    ms_status = RangeMiddleQueueCreate(); 

#ifdef MSM_RANGE_SIMULATOR
     msm_range_init( );  
#endif
     return ms_status ; 
}


/** 
 * @brief RANGE_Init zero's the data structure. 
 * 
 * @param p_this  - pointer to range manager. 
 */
PUBFUNC void RANGE_ResetAllEntries(RANGE_MGR_SERVER *p_this) 
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_ResetAllEntries");    

    int i = 0 ; 

    XDEBUG_TRACE2_0("RANGE_ResetAllEntries..."); 

    memset (p_this->ranges_data , 
	    0 ,
	    sizeof(RANGE_DATA) * MAX_REQUESTED_RANGES_NUM); 

    for( ; i< MAX_REQUESTED_RANGES_NUM ; i++)
    {
	p_this->ranges_data[i].range_state = E_RANGE_INITIAL ; 
    }
}


/** 
 * @brief BlockUntilSemaphoreReleased - simply sync with semaphore...
 * 
 * @param timeoutToWaitOnSemaphoreInSec - waiting timeout. 
 * 
 * @return MS_STATUS_OK if succeeded , MS_STATUS_ERROR otherwise.
 */
PRVFUNC MS_STATUS BlockUntilSemaphoreReleased(int timeoutToWaitOnSemaphore)
{
#if 0
    /*
     * SM TBD: for not IPC blocks our call , so the request could take longer
     * then 100 miliseconds. for now , simply take semaphore with no timeouts. 
     */
    struct timespec ts ; 
    
    ts.tv_sec = 0L; 
    ts.tv_nsec = timeoutToWaitOnSemaphore; 

    return MS_PORT_AcquireSemaphoreWithTimeout(RangeSyncSemaphore, &ts); 
#endif
    MS_PORT_AcquireSemaphore(RangeSyncSemaphore); 
    return MS_STATUS_OK; 
}


/** 
 * @brief internal method to request ranges from metadata. 
 *        the method will by be synchronous. as it will be blocked
 *        by semaphore. 
 * @param p_this              - pointer to range manager
 * @param num_of_ranges_ro_request- number of ranges needed to be requested
 * @param range_start         - start range 
 * @param range_end           - end of the range . 
 */
PUBFUNC MS_STATUS RANGE_RequestRanges(
                          RANGE_MGR_SERVER     *p_this ,
			  uint16_t              main_component_pid,
			  uint16_t              index_to_start, 
			  uint16_t              num_of_ranges_ro_request,
			  MS_PACKET_NUMBER      range_start ,
			  MS_PACKET_NUMBER      range_end,
			  uint16_t 	       *num_requested_range)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_RequestRanges");    
    
    MSM_RANGE_DIRECTION      direction;     
    MS_STATUS                ms_status = MS_STATUS_OK; 
    
    XDEBUG_TRACE2_0(""); 
    
    /* set direction according to MSM enum */
    if(p_this->is_forward == XTRUE)
    {
	direction = MSM_RANGE_DIRECTIONForward ; 
    }
    else
    {
	direction = MSM_RANGE_DIRECTIONBackward ; 
    }

    /* make sure we have a valid PID value */
    if (main_component_pid == ITEM_INVALID_PID)
    {
	main_component_pid = FIXED_STREAM_COMPONENT_PID_FOR_MSM_RANGE;
    }

    /* request MD for ranges. */
    ms_status = RangeFSM_HandleRequestRanges(p_this,
					     main_component_pid,					     
					     index_to_start ,
					     num_of_ranges_ro_request,
					     range_start,
					     range_end,
					     direction,
					     num_requested_range); 
    return ms_status ; 
}


/** 
 * @brief request metat data to prepare the ranges. prepartion is not blocked
 *        using semaphore. however, we should take a timeout so that we'll 
 *        be sure that there is no problem in metadata. 
 * @param p_this                 - pointer to range manager 
 * @param index_to_start             - start index 
 * @param num_of_ranges_to_prepare- num of ranges to prepared.  
 */
PUBFUNC MS_STATUS RANGE_PrepareRanges(
                                 RANGE_MGR_SERVER 	*p_this,
				 int                  	 index_to_start , 
				 uint16_t             	 num_of_ranges_to_prepare)
{
    MS_STATUS ms_status ; 

    ms_status =	RangeFSM_HandlePrepareRanges(p_this, 
					    index_to_start ,
					    num_of_ranges_to_prepare); 
    return ms_status ;
}


/** 
 * @brief RANGE_RangesPrepared , returned from MD on our context 
 * 
 * @param p_this                 - pointer to range manager . 
 * @param p_ranges_array         - range hanlde and status array . 
 * @param num_of_ranges_prepared - number of prepared ranges. 
 * @param sys_status              - prepare status . 
 * 
 * @return MS_STATUS_OK in case we've successfully ended, MS_STATUS_ERROR else.
 */
PUBFUNC MS_STATUS RANGE_RangesPrepared(
                       RANGE_MGR_SERVER          	*p_this,
		       MSM_RANGE_HANDLE_AND_STATUS 	*p_ranges_array ,
		       int                          	 num_of_ranges_prepared,
		       SYSTEM_STATUS                	 sys_status) 
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_RangesPrepared");    
    
    MS_STATUS 		ms_status      = MS_STATUS_OK ; 
    unsigned int       	index_to_start = 0u ; 
    int       		handleCounter  = 0 ; 
    XBOOL               found_prepared = XFALSE; 

    /* first , check the overall status */
    if(sys_status != MSM_RANGE_STATUS_OK)
    {
	MS_ASSERT_ZERO("prepared ranges returned with ERROR"); 
	XERR_RAISE(ms_status , MS_STATUS_ERROR); 
    }
    
    if(num_of_ranges_prepared <= 0)
    {
	XDEBUG_ERR1_0("ranges prepared event , but num_of_ranges_prepared <=0 ");
	XERR_RAISE(ms_status , MS_STATUS_ERROR) ; 
    }
    /* first search for the first place to update...  */
    for(handleCounter = 0 ; 
	handleCounter < num_of_ranges_prepared ; 
	handleCounter++)
    {
	/* we should have the correct hanlde , if not , we'll print and continue */

	index_to_start = FindIndexByHandle(p_this, 
					   index_to_start ,
					   p_ranges_array[handleCounter].range_handle); 
	if(index_to_start == INDEX_NOT_FOUND) 
	{
	    XDEBUG_TRACE1_1("range handle %#x not found , ignore.." , 
			    p_ranges_array[handleCounter].range_handle); 
	    index_to_start = 0 ; 
	    continue ; 
	}
	found_prepared = XTRUE; 
	/*
	 * the fact that we've found the first 'valid' place
	 * doesn't mean that all consecutive ranges are valid , 
	 * this should also be checked in RangeFSM_HandlePreparedRanges
	 * however ,this is a good point to start from  
	 */
	p_ranges_array = &p_ranges_array[handleCounter]; 
	num_of_ranges_prepared -= handleCounter  ; 
	break; 
    }
    /*We've found the first range handle , from now it should be consecutive... */
    if(found_prepared == XTRUE)
    {
	ms_status = RangeFSM_HandlePreparedRanges(p_this, 
						  index_to_start ,
						  p_ranges_array,
						  num_of_ranges_prepared); 
    }

XDEBUG_EXIT_POINT:
    return ms_status ;
}


/** 
 * @brief RANGE_RangesUpdated hanldes a request from range manager
 *        handle it from our context. 
 * 
 * @param p_this                  - pointer to range manager. 
 * @param range_data_array        - ranges data to be updated. 
 * @param num_of_ranges_to_updated- number of ranges to update. 
 */
PUBFUNC void RANGE_RangesUpdated(     RANGE_MGR_SERVER 	*p_this, 
				      MS_RANGE_DATA     *range_data_array,
				      uint16_t           num_of_ranges_to_updated)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_RangesUpdated"); 
 
    unsigned int 	index_to_update  = 0; 
    uint16_t 		updated_counter = 0 ; 

    XDEBUG_TRACE1_0("inside RANGE_RangesUpdated "); 

    /*
     * first search for the first place to update...
     */
    for(updated_counter = 0 ; 
	updated_counter < num_of_ranges_to_updated ; 
	updated_counter++) 
    {
	index_to_update = FindIndexByHandle(
	    p_this, 
	    0, /* we have no "hint" as to where in the array it may be located. */
	    range_data_array[updated_counter].range_handle); 
	
	if(index_to_update == INDEX_NOT_FOUND) 
	{
	    XDEBUG_TRACE1_1("range handle %#x not found , ignore.." , 
			   range_data_array[updated_counter].range_handle); 
	}
	
	/* We've found the handle to update, handle each seperately */
	else
	{
	    XDEBUG_TRACE1_2("got an update for range hdl %#x in located in slot %d",
			    range_data_array[updated_counter].range_handle, 
			    index_to_update);
	    RangeFSM_HandleUpdatedRanges(p_this, 
					 index_to_update ,
					 &range_data_array[updated_counter]); 
	}
    }
}


/** 
 * @brief RANGE_RangesClosed hanlde close from range manager . 
 *        here we handle from our context the response from MD of the close 
 *        request. we don't have anything to do , we immediatly notify 
 *        back to range manager of the closed session . 
 * 
 * @param p_this       - pointer to range manager. 
 * @param sys_status    - status of the close 
 */
PUBFUNC void RANGE_RangesClosed(
                                     RANGE_MGR_SERVER 	*p_this,
				     SYSTEM_STATUS 	 sys_status)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_RangesClosed"); 
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("inside ranges closed event . about to call "
		    "RANGE_MGR_SERVER_SessionHasBeenClosed"); 
    if(sys_status != MSM_RANGE_STATUS_OK)
    {
	XDEBUG_ERR1_1("closed playback returned with error %#x ,"
			"for now ignore ..", 	sys_status); 
	ms_status = MS_STATUS_ERROR;
    }
    /* call range manager */
    RANGE_MGR_SERVER_SessionHasBeenClosed(p_this,
					  ms_status) ; 
}


/** 
 * @brief RANGE_ActivateRanges request to activate range from MS. 
 *        do the best to activate all the requested.
 *        however, if one can't be activated, simply ignore the 
 *        request. don't try to cache it.we assume that that range
 *        will be asked to be later activated....
 * 
 * @param p_this         - pointer to range manager
 * @param index_to_start     - index to start activating from . 
 * @param numToActivate  - number of ranges to activate. 
 * 
 * @return MS_STATUS_OK in case we've successfully activated the ranges. 
 */
PUBFUNC MS_STATUS RANGE_ActivateRanges (
                                RANGE_MGR_SERVER 	*p_this , 
				int                 	 index_to_start , 
				uint16_t            	 num_of_ranges_to_activate)
{
    XDEBUG_DEFINE_FUNC_INFO(" RANGE_ActivateRanges"); 

    XDEBUG_TRACE2_0("RANGE_ActivateRanges"); 

    MS_ASSERT(num_of_ranges_to_activate <= MAX_NUM_OF_ACTIVE_RANGES) ; 

    /* call internal function */
    return RangeFSM_HandleActivateRanges (p_this,
			    index_to_start,
			    num_of_ranges_to_activate) ; 
}


/** 
 * @brief RANGE_ReleaseRanges  requests MD to release ranges. 
 * 
 * @param p_this           - pointer ot range manager 
 * @param index_to_release   - start indext to release from . 
 * @param num_of_ranges_to_release  - num of ranges to release . 
 * 
 * @return MS_STATUS_OK in case we've successfully released the ranges. 
 *         MS_STATUS_ERROR else 
 */
PUBFUNC MS_STATUS RANGE_ReleaseRanges(
                                      RANGE_MGR_SERVER 	*p_this,
				      int                index_to_release,
				      uint16_t           num_of_ranges_to_release) 
{
    /*
     * release the range if possible (if not in preparing state. 
     * in any other state simply request to release the range and move it to requested 
     * instead of what ever it used to be. 
     * in case we can't release the range , we'll simply mark it as waiting to be 
     * release and continue the flow elsewhere. 
     */
    return RangeFSM_HandleReleaseRanges(p_this,
		    index_to_release,
		    num_of_ranges_to_release) ; 
}


/** 
 * @brief RANGE_RangesActivationData notifies about the activation
 * data of the ranges of a specific stream component. we receive this 
 * from range manager to be handled from our thread. 
 * 
 * @param p_this           - pointer to range manager . 
 * @param stream_component  
 * 
 * @return MS_STATUS_OK in case we've successfully updated the ranges. 
 *         MS_STATUS_ERROR else 
 */
PUBFUNC MS_STATUS RANGE_RangesActivationData(
                                RANGE_MGR_SERVER 	*p_this , 
				uint16_t            	 stream_component)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_RangesActivationData"); 

    MS_STATUS     ms_status = MS_STATUS_OK; 
    SYSTEM_STATUS sys_status= MSM_RANGE_STATUS_OK ; 
#if 0     
    /*
     * SM TBD: Metadata doesn't support this.....
     * for the meantime , remark it...
     */
    sys_status = MSM_RANGE_ActivationData(p_this->session_hndl, stream_component); 
#endif
    
    if(sys_status != MSM_RANGE_STATUS_OK )
    {
	XDEBUG_ERR1_2("activation data for stream component %d has failed with error %#x", 
			stream_component , sys_status); 
	ms_status = MS_STATUS_ERROR ;
    }
    else 
    {
	ms_status = BlockUntilSemaphoreReleased(TIME_TO_WAIT_ON_SYNC_SEMAPHORE); 
    }

    MS_ASSERT(ms_status == MS_STATUS_OK); 
    return ms_status ;
    
}


/** 
 * @brief RangesSyncRequest reqeusts ranges from MDI . the request 
 *        is blocked on semaphore. (simulates synchronous call). 
 * @param session_hndl     - A session handle for the playback
 * @param stream_component  - A stream component (elementary stream pid).
 * @param range_start      - The position (in packets) to start
 *             		    looking for ranges. This position will be included 
 *                          in the first returned range. If direction is forward, 
 *                          range_start is the lowest packet number to be
 *		            included in the ranges.
 *			    If direction is backward, range_end is the highest
 *			    packet number to be included in the ranges.
 * @param range_end        - The position (in packets) till which we
 *   			    need to look for ranges. This position may be included 
 *                          in the last returned range. If direction is forward, 
 *			    range_end is the highest packet number to be
 *			    included in the ranges.
 *			    If direction is backward, range_end is the lowest
 *			    packet number to be included in the ranges.
 * @param range_length     - Range length.
 * @param direction       - Playing direction, either forward or backward. 
 *                          If forward, range_start must be smaller than range_end.
 *			    If backward, range_start must be bigger than range_end
 * @param num_of_ranges_ro_request - The maximal number of requested ranges.
 *			    If the maximal number of ranges is returned, they may not 
 *                          cover all the requested range.
 * @return MS_STATUS_OK if the request request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS RangesSyncRequest(
                                MSM_RANGE_SESSION_HANDLE 	session_hndl,
				uint16_t 			stream_component,
				MS_PACKET_NUMBER 		range_start,
				MS_PACKET_NUMBER 		range_end,
				MSM_RANGE_DIRECTION 		direction,
				uint16_t  			num_of_ranges_ro_request)
{
    XDEBUG_DEFINE_FUNC_INFO("RangesSyncRequest");    

    xint64_t      	xintStart ; 
    xint64_t      	xintEnd ; 
    MS_STATUS     	ms_status = MS_STATUS_OK ; 
    SYSTEM_STATUS 	sys_status ; 

    XI64_to_xint64_t(&range_start,&xintStart) ; 
    XI64_to_xint64_t(&range_end , &xintEnd ); 

    sys_status = MSM_RANGE_RequestRange(session_hndl , 
			   stream_component ,
			   xintStart, 
			   xintEnd , 
			   direction , 
			   num_of_ranges_ro_request);
    if(sys_status != MSM_RANGE_STATUS_OK )
    {
	XDEBUG_ERR1_1("request ranges has return with ERROR (%#x )", 
			sys_status); 
	ms_status = MS_STATUS_ERROR ;
    }
    else 
    {
	ms_status = BlockUntilSemaphoreReleased(TIME_TO_WAIT_ON_SYNC_SEMAPHORE); 
    }

    MS_ASSERT(ms_status == MS_STATUS_OK); 

    return ms_status ; 
    
}


/** 
 * @brief RangesPrepare , requests to prepare ranges. the method is called
 *        without waiting for response. response will come asynchronously 
 *        via a callback function. 
 * 
 * @param session_hndl        - A session handle for the playback session
 * @param p_prepared_ranges_array - An array of range handles to prepare
 * @param ranges_array_size      - The number of ranges to prepare.
 * 
 * @return MS_STATUS_OK if the 'prepare' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS RangesPrepare( MSM_RANGE_SESSION_HANDLE session_hndl,
				 MSM_RANGE_HANDLE        *p_prepared_ranges_array,
				 uint16_t		  ranges_array_size)
{
    XDEBUG_DEFINE_FUNC_INFO("RangesPrepare");    

    MS_STATUS      	ms_status = MS_STATUS_OK ;
    SYSTEM_STATUS  	sys_status ; 

    sys_status = MSM_RANGE_PrepareRange(session_hndl,
					p_prepared_ranges_array,
					ranges_array_size);
    if(sys_status != MSM_RANGE_STATUS_OK)
    {
	XDEBUG_ERR1_1("prepare ranges has return with ERROR (%#x )", 
			sys_status); 
	ms_status = MS_STATUS_ERROR; 
    }
    return  ms_status   ;
}


/** 
 * @brief RangesSyncActivate reqeusts ranges from MDI . the request 
 *        is blocked on semaphore. (simulates synchronous call). 
 * 
 * @param session_hndl    - A session handle for the playback session
 * @param p_active_ranges_array- All the ranges that should be activated.
 *	                      The ranges are activated in the order of appearance. 
 *      		      It should be noted that all the given ranges may not be activated at
 *       		      once. In such a case, the first ranges are activated.
 * @param ranges_array_size   - The number of activated ranges
 * 
 * @return MS_STATUS_OK if the 'activate' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS RangesSyncActivate(
                       MSM_RANGE_SESSION_HANDLE  session_hndl,
		       MSM_RANGE_HANDLE          *p_active_ranges_array,
		       uint16_t		          ranges_array_size)
{
    XDEBUG_DEFINE_FUNC_INFO("RangesSyncActivate");    

    SYSTEM_STATUS  	sys_status ; 
    MS_STATUS      	ms_status = MS_STATUS_OK ;

    sys_status = MSM_RANGE_ActivateRange(session_hndl , 
					p_active_ranges_array,
					ranges_array_size) ;  
    if(sys_status != MSM_RANGE_STATUS_OK )
    {
	XDEBUG_ERR1_1("activate ranges has return with ERROR (%#x )", 
			sys_status); 
	ms_status = MS_STATUS_ERROR ;
    }
    else 
    {
	ms_status = BlockUntilSemaphoreReleased(TIME_TO_WAIT_ON_SYNC_SEMAPHORE); 
    }
    return  ms_status   ;
}


/** 
 * @brief RangesSyncRelease reqeusts ranges from MDI . the request 
 *        is blocked on semaphore. (simulates synchronous call). 
 * 
 * @param session_hndl        - A session handle for the playback session
 * @param p_released_ranges_array - An array of range handles to release
 * @param ranges_array_size      - The number of ranges to release.
 * 
 * @return MS_STATUS_OK if the 'release' request succeeded .MS_STATUS_ERROR 
 *         otherwise
 */
PRVFUNC MS_STATUS RangesSyncRelease (
                                 MSM_RANGE_SESSION_HANDLE 	 session_hndl,
				 MSM_RANGE_HANDLE        	*p_released_ranges_array,
				 uint16_t		  	 ranges_array_size) 
{
    XDEBUG_DEFINE_FUNC_INFO("RangesSyncRelease");    
    
    MS_STATUS       	ms_status = MS_STATUS_OK ;
    SYSTEM_STATUS   	sys_status ;    
    
    sys_status = MSM_RANGE_ReleaseRange (session_hndl,
					 p_released_ranges_array,
					 ranges_array_size);
    if(sys_status != MSM_RANGE_STATUS_OK)
    {
	XDEBUG_ERR1_1("release ranges has return with ERROR (%#x )", 
			sys_status); 
	ms_status = MS_STATUS_ERROR; 
    }
    else 
    {
	/* block on a semaphore and wait for a response   */
	ms_status = 
	    BlockUntilSemaphoreReleased(TIME_TO_WAIT_ON_SYNC_SEMAPHORE); 
    }
    return ms_status ; 
}


/** 
 * @brief RANGE_OpenSession, open session against MD. 
 *        don't wait for an answer , the answer will be async.
 * 
 * @param conn_hndl  - connection handle 
 * @param p_this          - pointer to range manager. 
 */
PUBFUNC void  RANGE_OpenSession(XCONNECTION 		 conn_hndl,
				RANGE_MGR_SERVER 	*p_this)
{
    /* 
     * The need to register within the open request is due to a 
     * miss-handling initializations in the system. this is 
     * a patch and thus , the solution will be problematic in two playbacks. 
     * (as open will be called twich....) 
     */
    static XBOOL registerOnlyOnceStatus = XFALSE ; 
    if(registerOnlyOnceStatus == XFALSE)
    {
	RangeListenersRegister(); 
	registerOnlyOnceStatus = XTRUE; 
    }
    MSM_RANGE_OpenPlaybackSession((uint32_t)conn_hndl ,
				  (uint32_t)p_this);
} 


/** 
 * @brief This method shoudl be called only once all
 *        ranges are released. 
 * @param p_this - pointer to range manager
 */
PUBFUNC void  RANGE_CloseSession(RANGE_MGR_SERVER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_CloseSession");    

    XDEBUG_TRACE1_0("request to close playback session against metadata"); 

    
    MSM_RANGE_ClosePlaybackSession(p_this->session_hndl); 

    /* nullify the handle - from now on, no MSM_RANGE calls can be done
       (e.g. we might receive "new range" before we receive the "session closed"
       callback, and we should be able to ignore it). */
    p_this->session_hndl = MSM_RANGE_ILLEGAL_SESSION_HANDLE;
} 


/** 
 * @brief  RangeEntryFuncThread receive messages from 
 *         MD context and send the messages to range manager. 
 * 
 * @param p - dummy pointer. 
 * 
 * @return nothing. 
 */
PRVFUNC void* RangeEntryFuncThread(void *p)
{
    XDEBUG_DEFINE_FUNC_INFO("RangeEntryFuncThread");    

    XBOOL             	keep_running = XTRUE; 
    RESPONSE_MESSAGES 	msg; 

    /* Sync semaphore . don't start until the init is over. */
    MS_PORT_AcquireSemaphore(RangeMiddleQueueSem);
    MS_PORT_ReleaseSemaphore(RangeMiddleQueueSem);
    /* At this point the thread id is guaranteed to be valid */

    MS_PORT_DestroySemaphore(RangeMiddleQueueSem); 
    RangeMiddleQueueSem = NULL ; 

    /* This call will release the INITERM semaphore and allow the next thread
       to be created */
    INITERM_ThreadIsUp("range", E_MS_PORT_THREAD_TYPE_RANGE_WT);

    while(keep_running)
    {
        /* block until a request is received */
	MS_PORT_GetMessage(RangeMsgQHandle,
			   &msg,
			   sizeof(msg));
	MS_ASSERT((msg.type > RESPONSE_TYPE_INVALID )&&
		      (msg.type < RESPONSE_TYPE_LAST)); 
	switch(msg.type)
	{
	    case RESPONSE_TYPE_PREPARED:	
		RANGE_MGR_SERVER_SendRangePrepared(
		    msg.range_mgr_server,
		    msg.rangeResponse.prepared_array_info_msg.session_hndl,
		    msg.rangeResponse.prepared_array_info_msg.ranges_array,
		    msg.rangeResponse.prepared_array_info_msg.ranges_array_size,
		    msg.rangeResponse.prepared_array_info_msg.status);
		break; 

	    case RESPONSE_TYPE_SESSION_CLOSED:
		RANGE_MGR_SERVER_SendSessionClosed(
		    msg.range_mgr_server, 
		    msg.rangeResponse.session_closed_info_msg.status);
		break; 

	    case RESPONSE_TYPE_UPDATED:
		RANGE_MGR_SERVER_sendRangeUpdated(
		    msg.range_mgr_server,
		    msg.rangeResponse.updated_array_info_msg.session_hndl,
		    msg.rangeResponse.updated_array_info_msg.ranges_array,
		    msg.rangeResponse.updated_array_info_msg.ranges_array_size); 
		break; 
		
	    case RESPONSE_TYPE_NEW_RANGE:
		RANGE_MGR_SERVER_SendNewRangeAvailable(
		    msg.range_mgr_server,
		    msg.rangeResponse.new_range_info_msg.session_hndl,
		    msg.rangeResponse.new_range_info_msg.stream_component,
		    msg.rangeResponse.new_range_info_msg.sync_number);		    
		break; 

	    case RESPONSE_TYPE_REFRESHED:
		RANGE_MGR_SERVER_SendRangeRefrehsed(
		    msg.range_mgr_server,
		    msg.rangeResponse.refreshed_array_info_msg.session_hndl,
		    msg.rangeResponse.refreshed_array_info_msg.ranges_array,
		    msg.rangeResponse.refreshed_array_info_msg.ranges_array_size); 
		break; 
		
	    case RESPONSE_TYPE_TERMINATE:
		keep_running = XFALSE ; 
		break;

	    case RESPONSE_TYPE_INVALID:
	    case RESPONSE_TYPE_LAST   :
		MS_ASSERT_ZERO("illegal response type");
		break;
	}
    }

    /* release thread message queue */
    MS_PORT_DestructMsgQ(RangeMsgQHandle); 
	INITERM_ThreadIsDown("range");
    return NULL;
}


/** 
 * @brief RangeMiddleQueueCreate creates an additional thread as a workaround
 *        to the following scenario: 
 *        prepareRanges ------------>
 *        requestRagnes ------------>
 *                      <-----------  rangePrepared sendTo Queue.
 *        
 *        if the sendTo Queue is blocked as the Q is full (also , can't increase 
 *        its size in STBS platform) , then the flow is in a deadlock.
 *        the deadlock is caused as requestRange is synchronous
 *        and blocked on a semaphore , thus , can't empty the messages Q. 
 *        we first want to release the rangePrapared sendTo Queue , thus, we'll 
 *        create another message Q so that Metadata won't be blocked. 
 *        having another Queue in the middle enables freeing metadata , thus enabling
 *        us also to be released from the synchronous semaphore (on the request range), 
 *        thus , enables us retrieving messages from the main message Q. 
 */
PRVFUNC MS_STATUS RangeMiddleQueueCreate(void)
{
    XDEBUG_DEFINE_FUNC_INFO("RangeMiddleQueueCreate");    

    MS_PORT_CreateSemaphore(&RangeMiddleQueueSem, 0); /* locked */
    /* Create the range managerthread */

    MS_PORT_CreateThread(
	MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_RANGE_WT),
	RangeEntryFuncThread,
	E_MS_PORT_THREAD_TYPE_RANGE_WT, 
	XTRUE, /* create a messageQ */
	&RangeMsgQHandle
    );

    /* wait until background security server fires up */
    MS_PORT_ReleaseSemaphore(RangeMiddleQueueSem);

    /* this call will block until thread is up */
    INITERM_ThreadCreated("range");

    XDEBUG_TRACE2_0("range");

    return MS_STATUS_OK;
}
