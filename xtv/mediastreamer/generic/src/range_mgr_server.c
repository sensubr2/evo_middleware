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
 * @file   range_mgr_server.c
 * @author shmor
 * @date   Tue Jul  3 12:58:03 2007
 * 
 * @brief  range managerhas it's own thread. 
 *         the range manageris responsible for managing the ranges
 *         request against metadata. 
 *         range manageralgorithm for now is simple : prepare all possible 
 *         ranges , activate 2 ranges ,  use sliding window to advance. 
 */

/*****************************************************************************\
\Include files
\*****************************************************************************/

/* system include files */
#include <string.h>
#include <stddef.h>

/* project include files */
#include "range_mgr_server.h"
#include "range.h"

/* project include files */
#include "ms_xdebug.h"
#include "ms_port.h"
#include "initerm.hpp"
#include "watchdog.hpp"
#include "event_mgr.hpp"
#include "ms_utils.hpp" /* ms_zero64 / ms_max64 /ms_one64 */
#include "config_mgr.h"
#include "ms_common.hpp"

/*
 * SM TBD: the below exists also in security.c , move to
 *         some .h file. 
 */
#define IS_CONTAINED(p_contained, p_container) \
(XI64GE(&(p_contained)->low, &(p_container)->low)&& \
(!XI64GR(&(p_contained)->high, &(p_container)->high)))

#define REQUEST_REACHED_EOF(range) (XI64Equal( &((range).high) , &ms_max64))

#define REQUEST_REACHED_BOF(range) (XI64Equal0(&((range).low))) 

/*****************************************************************************\
\Static variables
\*****************************************************************************/

static RANGE_UPDATE_ACTIVE_BOUNDRIES_CALLBACK 	 RangeUpdateClbkFunc = NULL; 
static RANGE_ERROR_NOTIFY_CALLBACK  	      	 RangeErrorClbkFunc = NULL  ; 
static RANGE_RESETED_NOTIFY_CALLBACK             RangeResetedClbkFunc = NULL;
static uint32_t                               	 RangeMgrServerMsgQHndl = INVALID_ID; 
static void                                  	*RangeMgrServerSem      = NULL     ; 


static XLONG  ActivateTimeThresholdInMilli;
static XLONG  PrepareTimeThresholdInMilli;

/*****************************************************************************\
\Private functions
\*****************************************************************************/

/** 
 * @brief check whether the already activated range is infinite....
 *        (playing clear stream or we have only two ranges and all autorized)
 * 
 * @param p_range -pointer to range manager 
 * 
 * @return XTRUE whether the activated range is infinite 
 */
PRVFUNC XBOOL IsRangeInfinite(_in_ const RANGE_BOUNDRIES  *p_range);

/** 
 * @brief checks whether ther stream played is clear by first making sure 
 *        the played range is 0-inf and we have only one requested range.
 * 
 * @param p_this pointer to range manager server. 
 * 
 * @return XTRUE in case this is a clear stream , XFALSE otherwise. 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
PRVFUNC XBOOL IsStreamClear(_in_ const RANGE_MGR_SERVER *p_this) ; 

/** 
 * @brief this function continues the logic of IsPossibleToActivateRange
 *        function. 
 * 
 * @param active_range          - range to be checked against
 * @param range_to_be_activated - range to be activated.
 * 
 * @return XTRUE if it is possible to activate the range , XFALSE otherwise.
 */
PRVFUNC XBOOL  RangesCouldBePlayedTogether(
    _in_ const RANGE_MGR_SERVER	*p_this,
    _in_ MS_RANGE_DATA 	 	 active_range,
    _in_ MS_RANGE_DATA 	 	 range_to_be_activated,
    _in_ XI64              	*lowest_range_time,
    _in_ XI64              	*highest_range_time) ; 

/** 
 * @brief calculate active range boundries...
 * 
 * @param p_this -pointer to range manager
 */
PRVFUNC void UpdateActiveRangeBoundaries(
                                       _in_  RANGE_MGR_SERVER 	*p_this); 


/** 
 * @brief update the already requested range boundries. 
 *
 * @param p_this  - pointer to range manager
 */
PRVFUNC void UpdateRequestedRangeBoundries(
                                       _in_  RANGE_MGR_SERVER 	*p_this); 
/** 
 * @brief Checks whether a read is needed outside of the current
 *        active range. thus , request another. update the startRangeToRequest
 *        with the result if a range is indeed needed to be request
 * 
 * @param p_this                 -pointer to range manager
 * @param start_range_to_request -range to request
 * @param end_range_to_request   -end range to request. 
 * 
 * @return XTRUE if a another range should be requested , XFALSE otherwise.
 */
PRVFUNC XBOOL RangeShouldBeRequested( _in_  const RANGE_MGR_SERVER *p_this,
				      _out_ MS_PACKET_NUMBER   	*start_range_to_request ,
				      _out_ MS_PACKET_NUMBER    *end_range_to_request) ;
/** 
 * @brief SetRangeEndByDirection determins whether the end is infinite or zero. 
 * 
 * @param end_range_to_request - output parameter for the end range. 
 * @param start_range_to_request- output parameter for the start range. 
 */
PRVFUNC void SetRangeBoundriesByDirection( _in_ const RANGE_MGR_SERVER 	*p_this,
					   _in_ XULONG                   range_length,
					  _out_ MS_PACKET_NUMBER        *start_range_to_request,
					  _out_ MS_PACKET_NUMBER 	*end_range_to_request);  

/** 
 * @brief Update the number of ranges should be prepared. 
 *        this calculation is done according to the timestamp of each range. 
 * @param p_this               - pointer to range manager server.
 * @param start_index          - current active range index ??? 
 * @param num_requested_range  - just requested ranges number. 
 * @param num_of_ranges_to_prepare - out param , retrieves the number of ready
 *                                   to be prepared ranges.
 * 
 * 
 * @temporal synchronous, immediate
 */
PRVFUNC void GetNumOfRangesToPrepare( _in_  const RANGE_MGR_SERVER *p_this, 
				      _out_ uint16_t 	*start_index ,
				      _out_ uint16_t 	*num_of_ranges_to_prepare,
				      _in_  XI64         lowest_range_time); 
/** 
 * @brief update the current active range index in range manager server. 
 * 
 * @param p_this       -  pointer to range manager server.
 * @param start_range  -  initial start range received from security. 
 * 
 * @temporal synchronous immediate
 */

PRVFUNC void UpdateCurrentRangeToActivateIndex(_in_ RANGE_MGR_SERVER    *p_this ,
					       _in_ const MS_PACKET_NUMBER    *start_range);  
/** 
 * @brief reset all ranges. move their state to Initial and zero 
 *        all its counters. 
 * 
 * @param p_this  - pointer to range manager
 */
PRVFUNC void  ResetRangesArray(    _in_ RANGE_MGR_SERVER *p_this) ; 

/** 
 * @brief checks whether the requested data to be played is within
 *        the active range. 
 * 
 * @param p_this          -pointer to range manager
 * @param range_boundries -range boundries. 
 * 
 * @return XTRUE if the data requested is not within the already 
 *         active range , XFALSE otherwise.
 */
PRVFUNC XBOOL SetActiveRangeIndexIfReqDataIsOutsidePlayedRange(
                                   _in_ RANGE_MGR_SERVER 	*p_this , 
				   _in_ RANGE_BOUNDRIES 	*range_boundries , 
				   _out_ int                    *index_to_activate , 
				   _out_ XBOOL                  *has_advanced) ; 

/** 
 * @brief Find the next index to activate , for meantime , simply return
 *        the proceeding current_played_range_index's index
 * 
 * @param p_this               - pointer tow camm range manager
 * @param p_indices_array      - array's indices to be activated
 * @param p_indices_arary_size - counter for ranges to activate
 *
 * 
 * @return 
 */

PRVFUNC unsigned int FindNextRangeIndexToActivate(
    _in_ RANGE_MGR_SERVER 	*p_this,
    _in_ XI64                    *lowest_range_time,
    _in_ XI64                    *highest_range_time);

/** 
 * @brief Releases range if old enough. 
 *   
 * @param p_this                 - pointer to range mgr server . 
 * @param start_range            - start range requested now
 * @param range_end              - end range requested now
 * @param main_component_pid     - needed in case we'll request another range. 
 * 
 * @temporal synchronou, immediate 
 */
PRVFUNC void ReleaseOldestRangeAndPosiblyRequestAnother(  
                                   _in_ RANGE_MGR_SERVER        *p_this ,
                                   _in_ MS_PACKET_NUMBER        *start_range ,
                                   _in_ MS_PACKET_NUMBER        *end_range ,
                                   _in_ uint16_t                 num_ranges_to_renew  ,
                                   _in_ uint16_t                 main_component_pid);


/** 
 * @brief find empty slot to request range, if any. 
 *   
 * @param p_this                 - pointer to range mgr server . 
 * @return free slot, -1 if no free slot.
 * 
 * @temporal synchronou, immediate 
 */
PRVFUNC uint16_t FindFirstFreeRangeSlot(_in_ const RANGE_MGR_SERVER *p_this);

/** 
 * @brief entry function for range managerthread. 
 * 
 * @param arg 
 * 
 * @return none.
 */
PRVFUNC void *RANGE_MGR_SERVER_EntryFuncThread(void *arg); 



/** 
 * @brief this method checks whether a request to activate range could 
 *        be played together with an existing active range. e.g. when 
 *        we've appends. 
 * 
 * @param p_this                - pointer to range manager. 
 * @param range_to_be_activated - range to be checked against the already 
 *                                activated range.
 * @return XTRUE if it is possible to activate the range , XFALSE otherwise.
 */

PRVFUNC XBOOL IsPossibleToActivateRange(
    _in_ RANGE_MGR_SERVER  	*p_this ,
    _in_ RANGE_DATA         	 range_to_be_activated,
    _in_ XI64             	*lowest_range_time,
    _in_ XI64             	*highest_range_time) ;

/*****************************************************************************\
\Print functions 
\*****************************************************************************/

/** 
 * @brief print already activated ranges boundries. 
 * 
 * @param p_this - pointer to range managerobject.
 */
PRVFUNC void    printActivatedRange ( _in_ RANGE_MGR_SERVER *p_this); 

/** 
 * @brief print already requested range's boundries. 
 * @param p_this - pointer to range managerobject.
 */
PRVFUNC void      printRequestedRange ( _in_ RANGE_MGR_SERVER *p_this);

/** 
 * @brief print start-length of a certain range. 
 * 
 * @param start_range  - the range's start info
 * @param range_length - ranges length
 */
PRVFUNC void      printStartRangeAndLength(
                                       _in_ XI64        *start_range , 
		                       _in_ XULONG       range_length) ;

/** 
 * @brief print range boundries. 
 * 
 * @param range - range boundries to be printed
 */
PRVFUNC void    printRangeBounderies(_in_ RANGE_BOUNDRIES    *range);

/** 
 * @brief print all ranges array. 
 * 
 * @param p_this - pointer to camm range manager. 
 */

PRVFUNC void    printRangesArray(
                                   _in_ RANGE_MGR_SERVER  	*p_this) ;

PRVFUNC const char* RangeMgrServerMessageTypeToString(E_RANGE_MGR_SERVER_MSG_TYPE type);


/*****************************************************************************\
\Messages from security filter
\*****************************************************************************/


/** 
 * @brief hanldels read needed request. the algorithm is as follows: 
 *        first do sanity check and find if the range requested to be played
 *        now already exists. 
 *        if the range exists , check whether it's activated. 
 *        if the range is already activated , do nothing as the active 
 *        ranges boundries  has already been reported to the SECURITY. 
 *        else ,(the needed range is not in the current played range) , 
 *        check whether the requested range releases previously used range. 
 *        (check whether the requested range exceeded the 'current' active range)
 *        , if so , do the following: 
 *        a. Release that range. 
 *        b. Activate another one
 *        c. Request and prepare  another range to be placed in the 'released'
 *           index. 
 *        SM: TBD:
 *        1. add error check on request/prepare/activate/release. 
 *        2. currently , release only one range if needed , in the future, 
 *           we should be able to release more then one. 
 * 
 * @param p_this             - pointer to camm range manager.
 * @param main_component_pid - pid of video (or audio if unavailable) 
 * @param range_start        - start range requested
 * @param range_end          - length of the above range
 * @param lowest_range_time  - start time of the first packet requested. 
 */
PRVFUNC void   HandleRangeNeededNow(
                                   _in_ RANGE_MGR_SERVER   	*p_this,
				   _in_ uint16_t                 main_component_pid,
				   _in_ MS_PACKET_NUMBER      	 range_start  , 
				   _in_ MS_PACKET_NUMBER      	 range_end , 
				   _in_ XI64                     lowest_range_time,
				   _in_ XI64                     highest_range_time);


PRVFUNC void RequestAllRangesAndPossiablePrepareAndActive(
    _in_ RANGE_MGR_SERVER    	*p_this,
    _in_ MS_PACKET_NUMBER  	 start_range, 
    _in_ XULONG            	 needed_range_length,
    _in_ XI64                    lowest_range_time );

/** 
 * @brief returns the number of ranges to release
 * 
 * @param index_to_activate  - The current range to activate
 * @param oldest_range_index - Oldest range in the ranges array.
 * 
 * @return number of ranges to release
 * 
 * @temporal synchronous, immediate 
 */

PRVFUNC uint16_t CalculateNumberOfRangesToRelease(int 	index_to_activate,
                                                  int 	oldest_range_index) ;


/** 
 * @brief handles a request for a range. for the first request ever , we'll
 *        prepare MAX_REQUESTED_RANGES_NUM (for now 7) ,
 *        upon each KP release, we'll request for the metadata another KP. 
 *        in case the range requested (not for the first time ) exceeds the 
 *        'requested range boundries' , then release all ranges and request
 *        for another 'set' of ranges (MAX_REQUESTED_RANGES_NUM). 
 * 
 * @param p_this              - pointer to camm range manager. 
 * @param main_component_pid  - pid of video (or audio if unavailable) 
 * @param needed_range        - needed range 
 * @param needed_range_length - needed range length
 */
PRVFUNC void   HandleRangeWillBeNeeded(
                                   _in_ RANGE_MGR_SERVER    	*p_this,
				   _in_ uint16_t                 main_component_pid,
				   _in_ MS_PACKET_NUMBER      	 needed_range , 
				   _in_ XULONG                	 needed_range_length ,
				   _in_ XI64                     first_packet_number);
/** 
 * @brief This method assumes (should be changed in the future) that
 *        the ranges are consecutive. we keep only low/high of the
 *        entire ranges and return our answer accordingly. 
 *        SM : TBD: there is a case in which the ranges have holes. we should
 *                  take care of it. 
 * 
 * @param p_this            -pointer to camm range manager.
 * @param needed_range       -requested range to play
 * @param needed_range_length -requested range to play length
 * 
 * @return 
 */
PRVFUNC XBOOL  IsRequestRangeNeeded(
                                  _in_ const RANGE_MGR_SERVER  	*p_this,
				  _in_ MS_PACKET_NUMBER      	 needed_range ,
				  _in_ XULONG                	 needed_range_length); 
/** 
 * @brief function to reflect dataWasRead. 
 *        for now this is empty function . consider removing it 
 *        in the future. 
 * 
 * @param p_this    - pointer to camm range manager
 * @param bytes_read - total bytes consumed. 
 */

PRVFUNC void   HandleRangeConsumed(
                                 _in_ RANGE_MGR_SERVER  *p_this,
				 _in_ XULONG           	 bytes_read);
/** 
 * @brief Ranges are no longer needed. this might be a result of
 *        a reset/cancel read needed. release all ranges. we'll
 *        receive later on a request for a new offset.
 * @param p_this 
 */

PRVFUNC void   HandleRangesNoLongerNeeded(
                                 _in_ RANGE_MGR_SERVER   *p_this); 
/** 
 * @brief Notification of session open. initialize all cammRangeManager 
 *        members and set the callback function to return to, once the 
 *        open request ends.
 * 
 * @param p_this          - pointer to camm range manager.
 * @param connection_hndl - XCONNECTION.
 * @param p_user_data     - pointer to the SECURITY object.  
 * @param callback_func   - callback function. 
 */

PRVFUNC void   HandlePlaybackSessionOpen(
                                   RANGE_MGR_SERVER   			*p_this , 
				   XCONNECTION          		 connection_hndl,
				   void                 		*p_user_data,
				   OPEN_PLAYBACK_COMPLETE_CALLBACK 	 callback_func); 
/** 
 * @brief Notification of session close. release all ranges. 
 * @param p_this       - pointer to camm range manager. 
 * @param p_user_data     - pointer to the SECURITY object.  
 * @param callback_func - pointer to the SECURITY object.  
 */
PRVFUNC void   HandlePlaybackSessionClosed(
                                   RANGE_MGR_SERVER   			*p_this, 
				   void                 		*p_user_data,
				   CLOSE_PLAYBACK_COMPLETE_CALLBACK 	 callback_func); 
/** 
 * @brief This function migth be passed to range.c.
 * @param p_this              - pointer to range manager server object. 
 * @param session_hndl        - playback session handle
 * @param stream_component    - stream component for which there is a new range
 * @param sync_number         - timestamp to sync with ranges_requested callback.
 */
PRVFUNC void   HandleNewRangeAvailable(
    RANGE_MGR_SERVER   			*p_this,
    MSM_RANGE_SESSION_HANDLE             session_hndl,
    uint16_t                             stream_component,
    uint32_t                             sync_num);
 
/** 
 * @brief Upon a change in the playback direction, we'll release all
 *        ranges. we'll request for the ranges all over again. 
 *        This is ugly as we can use already requested range if needed. 
 *        but since the verifier does the caching , we'll count on it to 
 *        reply fast for our 'next' ranges request.
 * 
 * @param p_this     - pointer to camm range manager. 
 * @param is_forward  - specifies the playing direction 
 */
PRVFUNC void   HandleSetRangesDirection(
                                   RANGE_MGR_SERVER  	*p_this,
				   XBOOL                 is_fowrward) ; 
/** 
 * @brief terminate the thread. release the semaphore 
 *        and exit from main loop.
 */

PRVFUNC void   HandleTermination     (void); 


/** 
 * @brief active range to play boundries has changed. notify security
 * 
 * @param p_this  - pointer to range mgr server. 
 */
PRVFUNC void   NotifyActiveRangeBoudariesChange(
    RANGE_MGR_SERVER 	*p_this); 


/** 
 * @brief activate callback reset ranges completed. 
 * 
 * @param p_this  - pointer to range mgr server. 
 * 
 * @temporal synchronous, immediate 
 */

PRVFUNC void  NotifyRangesReseted(  RANGE_MGR_SERVER *p_this) ; 

/** 
 * @brief notify client (security) that error has occured 
 * @param p_this 
 * @param ms_status - the error that occurred
 */
PRVFUNC void NotifyRangeError(
    _in_ RANGE_MGR_SERVER         *p_this,
    _in_ MS_STATUS                ms_status);


				   
/** 
 * @brief callbacks to event manager of open/closed sessions and 
 *        on changes in the active range boundries. 
 * 
 * @param nfy_data 
 */

PRVFUNC void   ReponseEvMgrCallback(
                                   EVENTMGR_NFY_DATA nfy_data) ; 

/** 
 * @brief IsPlayedRangeOrNextBlocked checks whether the current range or the 
 * next is marked as blocked. 
 * 
 * @param p_this             - pointer to camm range manager.
 * 
 * @return XTRUE if range is blocked , XFALSE otherwise.
 */
PRVFUNC XBOOL IsPlayedRangeOrNextBlocked(RANGE_MGR_SERVER *p_this);


/*****************************************************************************\
\Private PRINT functions
\*****************************************************************************/
/** 
 * @brief print already activated ranges boundries. 
 * 
 * @param p_this - pointer to range managerobject.
 */

PRVFUNC void printActivatedRange(_in_ RANGE_MGR_SERVER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("printActivatedRange"); 
    MS_ASSERT(p_this != NULL) ; 
   
    XDEBUG_TRACE1_0("----------- ACTIVE RANGE------------------------");
    XDEBUG_TRACE1_4("[(%ld, %lu)->(%ld, %lu)]",
		    XI64Hi(&p_this->activated_range.low) ,
		    XI64Low(&p_this->activated_range.low ),  
		    XI64Hi(&p_this->activated_range.high ),
		    XI64Low(&p_this->activated_range.high)) ;                  
    XDEBUG_TRACE1_0("----------------------------------------------- ") ; 
}
/** 
 * @brief print already requested range's boundries. 
 * @param p_this - pointer to range managerobject.
 */

PRVFUNC void printRequestedRange(_in_ RANGE_MGR_SERVER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("printRequestedRange");    
    MS_ASSERT(p_this != NULL) ; 

    XDEBUG_TRACE1_0("----------- REQUESTED RANGE--------------------"); 
    XDEBUG_TRACE1_4("[(%ld, %lu)->(%ld, %lu)]",
		    XI64Hi(&p_this->requested_range.low),
		    XI64Low(&p_this->requested_range.low ), 
		    XI64Hi(&p_this->requested_range.high),
		    XI64Low(&p_this->requested_range.high)) ;                  
    XDEBUG_TRACE1_0("----------------------------------------------- ") ; 
}
/** 
 * @brief print start-length of a certain range. 
 * 
 * @param startRange  - the range's start info
 * @param range_length - ranges length
 */
PRVFUNC void printStartRangeAndLength(XI64            *range_start , 
				      XULONG           length) 
{
    XDEBUG_DEFINE_FUNC_INFO("printStartRangeAndLength");    

    MS_ASSERT(range_start != NULL) ; 

    XDEBUG_TRACE1_0("-------------------- RANGE --------------------"); 
    XDEBUG_TRACE1_2("START  (%ld, %lu) ", XI64Hi(range_start), XI64Low(range_start));
    XDEBUG_TRACE1_1("LENGTH (%lu) "    ,length); 

}

/** 
 * @brief print range boundries. 
 * 
 * @param range - range boundries to be printed
 */

PRVFUNC void printRangeBounderies(_in_ RANGE_BOUNDRIES *range)
{
    XDEBUG_DEFINE_FUNC_INFO("printRangeBounderies");    
    MS_ASSERT(range != NULL) ; 

    XDEBUG_TRACE1_0("-------------------- RANGE --------------------"); 
    XDEBUG_TRACE1_4("[(%ld, %#lu)->(%#ld, %#lu)]",
		    XI64Hi(&range->low) , 
		    XI64Low(&range->low ),
		    XI64Hi(&range->high ),
		    XI64Low(&range->high )) ;                  
    XDEBUG_TRACE1_0("----------------------------------------------- ") ; 
}
/** 
 * @brief print all ranges array. 
 * 
 * @param p_this - pointer to camm range manager. 
 */

PRVFUNC void printRangesArray(RANGE_MGR_SERVER *p_this) 
{
    XDEBUG_DEFINE_FUNC_INFO("printRangesArray");    
    int counter = 0  ; 
    for( ; counter  < MAX_REQUESTED_RANGES_NUM ; ++counter) 
    {
	
	XDEBUG_TRACE1_1(
	    "---------------- INDEX  %d ----------------- ", counter) ; 
	XDEBUG_TRACE1_1(
	    " HANDLE --- %#x " , 
	    p_this->ranges_data[counter].range_data.range_handle) ; 
	XDEBUG_TRACE1_1(
	    " STATE  --- %s " , 
	    RANGE_MGR_SERVER_RangeStateToString( p_this , counter));  
	XDEBUG_TRACE1_0(" RANGE Packet----");
	XDEBUG_TRACE1_4(
	    "[(%ld, %lu)->(%ld, %lu)]",
	    XI64Hi(&p_this->ranges_data[counter].range_data.lowest_pkt_num ) ,
	    XI64Low(&p_this->ranges_data[counter].range_data.lowest_pkt_num ), 
	    XI64Hi(&p_this->ranges_data[counter].range_data.highest_pkt_num ) ,
	    XI64Low(&p_this->ranges_data[counter].range_data.highest_pkt_num )) ;                  
	XDEBUG_TRACE1_0(" RANGE Time----");
	XDEBUG_TRACE1_4(
	    "[(%ld, %lu)->(%ld, %lu)]",
	    XI64Hi(&p_this->ranges_data[counter].range_data.lowest_time ) ,
	    XI64Low(&p_this->ranges_data[counter].range_data.lowest_time ),
	    XI64Hi(&p_this->ranges_data[counter].range_data.highest_time ) ,
	    XI64Low(&p_this->ranges_data[counter].range_data.highest_time )) ;
	XDEBUG_TRACE1_0(
	    "----------------------------------------------- ") ; 
    }
    XDEBUG_TRACE1_1("active index = %d " , p_this->current_played_range_index ); 
    XDEBUG_TRACE1_1("num_activated_ranges = %d " , p_this->num_of_activated_range ); 
    XDEBUG_TRACE1_1("oldest index = %d " , p_this->oldest_range_index ); 
}
/** 
 * @brief convert state to its correspondig string.
 * 
 * @param p_this      - pointer to camm range manager
 * @param state_index - index to print
 * 
 * @return range state in a string.
 */
PUBFUNC const char* RANGE_MGR_SERVER_RangeStateToString(
                                 const RANGE_MGR_SERVER *p_this , int state_index)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_RangeStateToString");    
    MS_ASSERT((p_this->ranges_data[state_index].range_state > E_RANGE_INVALID)&&
		  (p_this->ranges_data[state_index].range_state < E_RANGE_LAST));
    switch(p_this->ranges_data[state_index].range_state) 
    {
	case E_RANGE_INITIAL: 
	    return "INITIAL";
	case E_RANGE_REQUESTED:
	    return "REQUESTED"; 
	case E_RANGE_PREPARING:
	    return "PREPARING";
	case E_RANGE_PREPARED:
	    return "PREPARED"; 
	case E_RANGE_ACTIVATED:
	    return "ACTIVATED"; 
	case E_RANGE_BLOCKED:
	    return "RANGE_BLOCKED";
	case E_RANGE_WAITING_TO_BE_ACTIVATED:
	    return "WAITING_TO_BE_ACTIVATED";
	case E_RANGE_INTERNAL_ERROR: 
	    return "RANGE_INTERNAL_ERROR";
	case E_RANGE_INVALID:
	    return "E_RANGE_INVALID";
	case E_RANGE_LAST:
	    return "E_RANGE_LAST";
    }
    MS_ASSERT_ZERO("Invalid RANGE_STATE  to print");

    return "Invalid RANGE_STATE  to print";
}  

/*****************************************************************************\
\Public functions
\*****************************************************************************/

/** 
 * @brief notify the camm security that there is update the range. 
 *        the callback should be called from the event manager thread. 
 * 
 * @param fn_range_notify 
 */
PUBFUNC void RANGE_MGR_SERVER_RegPlayRangeNotify (
    _in_ RANGE_UPDATE_ACTIVE_BOUNDRIES_CALLBACK fn_range_notify)
{
    RangeUpdateClbkFunc = fn_range_notify;    
    return;
}
/** 
 * @brief notify the camm security that there is update the range. 
 *        the callback should be called from the event manager thread. 
 * 
 * @param fn_range_reset_notify
 */
PUBFUNC void RANGE_MGR_SERVER_ReqResetRangeNofity(
    _in_ RANGE_RESETED_NOTIFY_CALLBACK fn_range_reset_notify)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_ReqResetRangeNofity"); 
    XDEBUG_TRACE1_0("register on reset notification callback");
    RangeResetedClbkFunc = fn_range_reset_notify; 
    return ; 
}


/** 
 * @brief Register for a range_mgr_server callback, for any error
 * @param fn_error_notify error callback 
 */
PUBFUNC void RANGE_MGR_SERVER_RegErrorNotify(
    _in_ RANGE_ERROR_NOTIFY_CALLBACK fn_error_notify)
{
    RangeErrorClbkFunc = fn_error_notify ; 
    return ; 
}


/** 
 * @brief RANGE_MGR_SERVER_Create initialization
 *        function. initialize pipes, starts the
 *        main loop function.
 */
PUBFUNC MS_STATUS RANGE_MGR_SERVER_Init()
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_Create"); 
    
    MS_STATUS ms_status = MS_STATUS_OK;
    
    /* 
     * Create this semaphore locked so we can block at
     * the end of the init 
     */
    XDEBUG_TRACE1_0("RANGE_MGR_SERVER_Init initiated\n");
    
    /*Get the values of prepare and activate time thresholds*/

   /* Load TimeThresholdToActivateInMill */
    ms_status = CONFIG_MGR_GetValueSignedInt32("ActivateTimeThresholdInMilli", 
					       &ActivateTimeThresholdInMilli);
    MS_XERR_AB(ms_status == MS_STATUS_OK); 
    
    /* make sure it can be cast to unsigned */
    if (ActivateTimeThresholdInMilli < 0)
    {
	XDEBUG_ERR1_1("ActivateTimeThresholdInMilli %ld is negative!", 
		      ActivateTimeThresholdInMilli);
	XDEBUG_ASSERT_ZERO("ActivateTimeThresholdInMilli is negative!");
	/* do not jump, just fix the value to zero */
	ActivateTimeThresholdInMilli = 0;
    }

   /* Load  PrepareTimeThresholdInMilli*/
    ms_status = CONFIG_MGR_GetValueSignedInt32("PrepareTimeThresholdInMilli", 
					       &PrepareTimeThresholdInMilli);
    MS_XERR_AB(ms_status == MS_STATUS_OK); 
    
    /* make sure it can be cast to unsigned */
    if (PrepareTimeThresholdInMilli < 0)
    {
	XDEBUG_ERR1_1("PrepareTimeThresholdInMilli %ld is negative!", 
		      PrepareTimeThresholdInMilli);
	XDEBUG_ASSERT_ZERO("PrepareTimeThresholdInMilli is negative!");
	/* do not jump, just fix the value to zero */
	PrepareTimeThresholdInMilli = 0;
    }
    
    MS_PORT_CreateSemaphore(&RangeMgrServerSem, 0); /* locked */

    /* Create the range managerthread */

    MS_PORT_CreateThread(
	MS_PORT_GetThreadName(E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT),
	RANGE_MGR_SERVER_EntryFuncThread,
	E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT,
	XTRUE, /* create a messageQ */
	&RangeMgrServerMsgQHndl);

    /* wait until range manger server fires up */
    MS_PORT_ReleaseSemaphore(RangeMgrServerSem);

    /* this call will block until thread is up */
    INITERM_ThreadCreated("range_mgr_server");

    XDEBUG_TRACE3_0("range_mgr_server");
    
XDEBUG_EXIT_POINT:
    return ms_status;
}


/** 
 * @brief send message to destroy range managerthread
 *        and message Q
 */
PUBFUNC void RANGE_MGR_SERVER_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_Term");
    RANGE_MGR_SERVER_MESSAGES message_to_send ; 

    message_to_send.type = E_RANGE_MGR_SERVER_MSG_TYPE_TERMINATION ; 
    XDEBUG_TRACE1_0(" RANGE_MGR_SERVER_Term send message "); 
    MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			 &message_to_send,
			 sizeof(RANGE_MGR_SERVER_MESSAGES));

}


/** 
 * @brief send direction notification. note that it doesn't
 *        necessary mean that the direction has changed
 * 
 * @param p_this    - pointer to camm range manager. 
 * @param is_forward - specifies the direction. 
 */
PUBFUNC void  RANGE_MGR_SERVER_DirectionChange(RANGE_MGR_SERVER *p_this,
					       XBOOL             is_forward)
{    
    RANGE_MGR_SERVER_MESSAGES message_to_send; 
    message_to_send.type = 
	E_RANGE_MGR_SERVER_MSG_TYPE_SET_DIRECTION; 
    message_to_send.range_mgr_server = p_this; 
    message_to_send.RangeRequest.range_direction_msg.is_forward = is_forward; 

    MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			 &message_to_send,
			 sizeof(RANGE_MGR_SERVER_MESSAGES));    
}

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
                        RANGE_MGR_SERVER    	*p_this,
			uint16_t                 main_component_pid,
			MS_PACKET_NUMBER       	 range_start,
			MS_PACKET_NUMBER       	 range_end , 
			XI64                     lowest_range_time,
			XI64                     highest_range_time)
{    
    RANGE_MGR_SERVER_MESSAGES message_to_send;
    message_to_send.type = E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_NEEDED_NOW; 
    message_to_send.range_mgr_server = p_this; 
    message_to_send.RangeRequest.range_needed_now_msg.main_component_pid = 
	main_component_pid;
    message_to_send.RangeRequest.range_needed_now_msg.range_start = range_start;
    message_to_send.RangeRequest.range_needed_now_msg.range_end   = range_end; 
    message_to_send.RangeRequest.range_needed_now_msg.lowest_range_time = 
	lowest_range_time; 
    message_to_send.RangeRequest.range_needed_now_msg.highest_range_time = 
	highest_range_time; 

    MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			 &message_to_send,
			 sizeof(RANGE_MGR_SERVER_MESSAGES));
}


/** 
 * @brief RANGE_MGR_SERVER_RangeConsumed , sends a message
 *        that a certain range was consumed
 * 
 * @param p_this         - pointer to camm range manager. 
 * @param bytes_consumed  - bytes consumed. 
 */

PUBFUNC void RANGE_MGR_SERVER_RangeConsumed(
                        RANGE_MGR_SERVER   	*p_this,
			XULONG                	 bytes_consumed)
{
	/* do nothing for now */
}


/** 
 * @brief RANGE_MGR_SERVER_RangeWillBeNeeded sends a message that 
 *        a certain range will be needed soon. (result of new packet offset)
 * 
 * @param p_this             - pointer to range manager
 * @param main_component_pid - pid of video (or audio if unavailable)
 * @param range_start        - start range 
 * @param range_length       - range length
 */
PUBFUNC void RANGE_MGR_SERVER_RangeWillBeNeeded(
    RANGE_MGR_SERVER       *p_this,
    uint16_t                main_component_pid,
    MS_PACKET_NUMBER        range_start,
    XULONG                  range_length,
    XI64                    lowest_range_time)
{
    RANGE_MGR_SERVER_MESSAGES message_to_send; 

    message_to_send.type = E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_WILL_BE_NEEDED; 
    message_to_send.range_mgr_server = p_this; 
    message_to_send.RangeRequest.range_will_be_needed_msg.main_component_pid = 
	main_component_pid; 
    message_to_send.RangeRequest.range_will_be_needed_msg.range_start = range_start; 
    message_to_send.RangeRequest.range_will_be_needed_msg.range_length = range_length; 
    message_to_send.RangeRequest.range_will_be_needed_msg.range_length = range_length; 
    message_to_send.RangeRequest.range_will_be_needed_msg.lowest_range_time = lowest_range_time; 

    MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			 &message_to_send,
			 sizeof(RANGE_MGR_SERVER_MESSAGES));
}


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
                                  RANGE_MGR_SERVER             		*p_this ,
				  XCONNECTION                     	 connection_id,
				  void                           	*p_user_data,
				  OPEN_PLAYBACK_COMPLETE_CALLBACK 	 func_clbk)
{
    RANGE_MGR_SERVER_MESSAGES message_to_send ; 

    message_to_send.type = E_RANGE_MGR_SERVER_MSG_TYPE_OPEN_PLAYBACK_SESSION ; 

    message_to_send.range_mgr_server                     	  = p_this; 
    message_to_send.RangeRequest.start_playback_msg.connection_id = connection_id; 
    message_to_send.RangeRequest.start_playback_msg.p_user_data   = p_user_data ; 
    message_to_send.RangeRequest.start_playback_msg.callback_func = func_clbk ; 

    MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			 &message_to_send,
			 sizeof(RANGE_MGR_SERVER_MESSAGES));
} 


/** 
 * @brief RANGE_MGR_SERVER_ClosePlayback sends a message 
 *        to range managerof playback session close
 * 
 * @param p_this      - pointer to camm range manager. 
 * @param p_user_data - use cookie
 * @param func_clbk   - callback function to be called when the session
 *                      is closed.
 */
PUBFUNC void RANGE_MGR_SERVER_ClosePlayback(
                           RANGE_MGR_SERVER         		*p_this,
			   void                       		*p_user_data , 
			   CLOSE_PLAYBACK_COMPLETE_CALLBACK 	 func_clbk)
{
    RANGE_MGR_SERVER_MESSAGES message_to_send ; 

    p_this->is_msm_range_open          = XFALSE ;  

    message_to_send.type = E_RANGE_MGR_SERVER_MSG_TYPE_CLOSE_PLAYBACK_SESSION ; 

    message_to_send.range_mgr_server                    	 = p_this; 
    message_to_send.RangeRequest.stop_playback_msg.p_user_data   = p_user_data ; 
    message_to_send.RangeRequest.stop_playback_msg.callback_func = func_clbk ; 

    MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			 &message_to_send ,
			 sizeof(RANGE_MGR_SERVER_MESSAGES));  
}


/** 
 * @brief sends  a message that ranges should be discarded
 *        th method is called upon both reset/cancel_read_needed
 * 
 * @param p_this - pointer to range manager
 */
PUBFUNC void RANGE_MGR_SERVER_RangesNoLongerNeeded(
                                RANGE_MGR_SERVER  *p_this)
{
    
    RANGE_MGR_SERVER_MESSAGES message_to_send ; 
    
    message_to_send.type = E_RANGE_MGR_SERVER_MSG_TYPE_RANGES_NO_LONGER_NEEDED ; 
    message_to_send.range_mgr_server = p_this; 

    MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			 &message_to_send,
			 sizeof(RANGE_MGR_SERVER_MESSAGES));
}


/** 
 * @brief RANGE_MGR_SERVER_SendRangePrepared called from camm range 
 *        once a certain range is prepared. (upon prepared callback).
 *        the RANGE_MGR_SERVER_SendRangePrepared function will simply 
 *        call the camm range to handle the prepared range. 
 *        The range managergoal here is just an intermediator. 
 * @param p_this              - pointer to camm range manager. 
 * @param session_hndl         - playback session handle
 * @param p_ranges_array        - pointer to prepared array range's indecies
 * @param num_of_ranges_prepared - number of prepared arrays.
 * @param status              - status of the prepared request. 
 */
PUBFUNC void RANGE_MGR_SERVER_SendRangePrepared(
                        RANGE_MGR_SERVER           	*p_this,
                        MSM_RANGE_SESSION_HANDLE      	 session_hndl,
			const MSM_RANGE_HANDLE_AND_STATUS  	*p_ranges_array,
			uint16_t	              	 num_of_ranges_prepared,
			SYSTEM_STATUS        	      	 status)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_SendRangePrepared");    

    RANGE_MGR_SERVER_MESSAGES message_to_send ; 

    message_to_send.type = E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_PREPARED;   
    message_to_send.range_mgr_server                            	   = p_this;   
    message_to_send.RangeRequest.range_prepared_msg.status                 = status; 
    message_to_send.RangeRequest.range_prepared_msg.session_hndl           = session_hndl; 
    message_to_send.RangeRequest.range_prepared_msg.num_of_ranges_prepared = 
	num_of_ranges_prepared; 

    if (num_of_ranges_prepared <= MAX_REQUESTED_RANGES_NUM)
    {
	memcpy(message_to_send.RangeRequest.range_prepared_msg.range_handles_array,
	       p_ranges_array,
	       sizeof(MSM_RANGE_HANDLE_AND_STATUS)*num_of_ranges_prepared); 
	
	MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			     &message_to_send ,
			     sizeof(RANGE_MGR_SERVER_MESSAGES));  
	XDEBUG_TRACE1_0("PREPARED ENDED , message has been sent");
    }
    else
    {
	MS_ASSERT_ZERO("num_of_ranges_prepared is out of array's range");
    }
}


/** 
 * @brief RANGE_MGR_SERVER_SendRangeUpdated called from camm range 
 *        once a certain range is updated. (upon updated callback).
 *        the RANGE_MGR_SERVER_SendRangeUpdated function will simply 
 *        call the camm range to handle the updated range. 
 *        The range managergoal here is just an intermediator. 
 * @param p_this              - pointer to camm range manager. 
 * @param session_hndl         - playback session handle
 * @param p_ranges_array        - pointer to prepared array range's indecies
 * @param num_of_ranges_updated  - number of updated ranges.
 */
PUBFUNC void RANGE_MGR_SERVER_sendRangeUpdated(
                                        RANGE_MGR_SERVER        	*p_this,
					MSM_RANGE_SESSION_HANDLE   	 session_hndl,
					const MS_RANGE_DATA            	*p_ranges_array,
					uint16_t                   	 num_of_ranges_updated) 
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_sendRangeUpdated");
    RANGE_MGR_SERVER_MESSAGES message_to_send; 
    message_to_send.type = E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_UPDATED;  
    message_to_send.range_mgr_server                          		 = p_this;   
    message_to_send.RangeRequest.range_updated_msg.session_hndl		 = session_hndl; 
    message_to_send.RangeRequest.range_updated_msg.num_of_ranges_updated = 
	num_of_ranges_updated; 


    /* 
     * It's OK to memcpy the entire structure as it consists of inbound array
     * (and not a pointer as in case of MSM_RANGE_DATA). so this will copy
     * status and all other parameters within the MSM_RANGE_TAG
     */ 
    if (message_to_send.RangeRequest.range_updated_msg.num_of_ranges_updated <= MAX_REQUESTED_RANGES_NUM)
    {
	memcpy(message_to_send.RangeRequest.range_updated_msg.range_data_array,
	       p_ranges_array,
	       sizeof(MS_RANGE_DATA)*message_to_send.RangeRequest.range_updated_msg.num_of_ranges_updated); 

	MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			     &message_to_send ,
			     sizeof(RANGE_MGR_SERVER_MESSAGES));  
    }
    else
    {
	MS_ASSERT_ZERO("num_of_ranges_updated is out of array's range"); /* this is needed only to resolve kw critical error... */
    }
}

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
				    uint32_t	                 sync_number)
{
    RANGE_MGR_SERVER_MESSAGES msg; 

    msg.type = E_RANGE_MGR_SERVER_MSG_TYPE_NEW_RANGE_AVAIL;  
    msg.range_mgr_server = p_this;   
    msg.RangeRequest.range_new_avail_msg.session_hndl = session_hndl; 
    msg.RangeRequest.range_new_avail_msg.stream_component = stream_component; 
    msg.RangeRequest.range_new_avail_msg.sync_num = sync_number; 

    MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			 &msg,
			 sizeof(RANGE_MGR_SERVER_MESSAGES));  
}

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
                        RANGE_MGR_SERVER       		*p_this,
                        MSM_RANGE_SESSION_HANDLE  	 session_hndl,
			const MSM_RANGE_REFRESH_DATA	*p_refresh_data_array,
			uint16_t		  	 num_of_ranges_refreshed)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_SendRangeRefrehsed");
    RANGE_MGR_SERVER_MESSAGES message_to_send ; 

    message_to_send.type = E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_REFRESHED;   
    message_to_send.range_mgr_server = p_this;   
    message_to_send.RangeRequest.range_refreshed_msg.num_of_ranges_refreshed = 
	num_of_ranges_refreshed; 

    if (message_to_send.RangeRequest.range_refreshed_msg.num_of_ranges_refreshed <= MAX_REQUESTED_RANGES_NUM)
    {
	memcpy(message_to_send.RangeRequest.range_refreshed_msg.range_data_array,
	       p_refresh_data_array,
	       sizeof(MSM_RANGE_REFRESH_DATA)*message_to_send.RangeRequest.range_refreshed_msg.num_of_ranges_refreshed); 
	
	MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			     &message_to_send ,
			     sizeof(RANGE_MGR_SERVER_MESSAGES));  
    }
    else
    {
	MS_ASSERT_ZERO("num_of_ranges_refreshed is out of array's range"); /* this is needed only to resolve kw critical error... */
    }
}


/** 
 * @brief RANGE_MGR_SERVER_SendSessionClosed called from camm range . 
 *        The RANGE_MGR_SERVER_SendSessionClosed sends message 
 *        to range managerjust to call the method from 
 *        the correct thread. 
 * 
 * @param p_this    - pointer to camm range manager
 * @param sysStatus - status of the closed session
 */
PUBFUNC void RANGE_MGR_SERVER_SendSessionClosed(
                                    RANGE_MGR_SERVER 	*p_this,
				    SYSTEM_STATUS        sysStatus)
{
    RANGE_MGR_SERVER_MESSAGES message_to_send; 

    message_to_send.type = E_RANGE_MGR_SERVER_MSG_TYPE_SESSION_CLOSED; 
    message_to_send.range_mgr_server 			   = p_this; 
    message_to_send.RangeRequest.session_closed_msg.status = sysStatus; 

    MS_PORT_SendMessage (RangeMgrServerMsgQHndl,
			 &message_to_send ,
			 sizeof(RANGE_MGR_SERVER_MESSAGES));  
}

/*****************************************************************************\
\Private functions implementations.
\*****************************************************************************/


/** 
 * @brief  RANGE_MGR_SERVER_EntryFuncThread is a BG thread. This thread 
 *         can receive two types of messages:
 *         1. a request from security
 *         2. callbacks from metadata
 * 
 * @param arg - dummy param.
 */ 
PRVFUNC void *RANGE_MGR_SERVER_EntryFuncThread(void *arg)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_EntryFuncThread");    

    RANGE_MGR_SERVER_MESSAGES 	msg ;  
    XBOOL 			keep_running = XTRUE; 
    int                         watchdog_handle;

    XDEBUG_TRACE1_2("CAMM Range thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());
      
    /* thread is blocked until Thread creation */
    MS_PORT_AcquireSemaphore(RangeMgrServerSem);
    MS_PORT_ReleaseSemaphore(RangeMgrServerSem);

    XDEBUG_TRACE3_0("Destroying RangeMgrServerSem, not needed anymore");
    MS_PORT_DestroySemaphore(RangeMgrServerSem);
    RangeMgrServerSem = XNULL;    

    /* register the new thread with the watchdog, this needs to be called
       before calling INITERM_ThreadIsUp, because we are relying on the 
       INITERM semaphore to synchronize the calls to WATCHDOG_Register */
    watchdog_handle = WATCHDOG_RegisterThread(
	E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT,
	WATCHDOG_WARN_TIME_FOR_RANGE_SERVER_OP,
	WATCHDOG_ASSERT_TIME_FOR_RANGE_SERVER_OP);

    /* This call will release the INITERM semaphore and allow the next thread
       to be created */
    INITERM_ThreadIsUp("range_mgr_server", E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT);

    while(keep_running)
    {
        /* block until a request is received */
	MS_PORT_GetMessage(RangeMgrServerMsgQHndl,
			   &msg,
			   sizeof(msg));

	/* assert if the message in not in the valid boundries */
	MS_ASSERT((msg.type > E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_INVALID) &&
		      (msg.type < E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_LAST));

	/* report begin of operation to watchdog */
	WATCHDOG_BeginOp(watchdog_handle, RangeMgrServerMessageTypeToString(msg.type));

	switch(msg.type)
	{
	    /* below are messeges from security filter */
	    case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_NEEDED_NOW:
		HandleRangeNeededNow(
		    msg.range_mgr_server, 
		    msg.RangeRequest.range_needed_now_msg.main_component_pid,
		    msg.RangeRequest.range_needed_now_msg.range_start,
		    msg.RangeRequest.range_needed_now_msg.range_end , 
		    msg.RangeRequest.range_needed_now_msg.lowest_range_time ,
		    msg.RangeRequest.range_needed_now_msg.highest_range_time );  
		break; 
	    case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_WILL_BE_NEEDED:
		HandleRangeWillBeNeeded(
		    msg.range_mgr_server,
		    msg.RangeRequest.range_will_be_needed_msg.main_component_pid,
		    msg.RangeRequest.range_will_be_needed_msg.range_start,
		    msg.RangeRequest.range_will_be_needed_msg.range_length,
		    msg.RangeRequest.range_will_be_needed_msg.lowest_range_time); 
		break; 
	    case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_CONSUMED:
		HandleRangeConsumed(
		    msg.range_mgr_server,
		    msg.RangeRequest.range_consumed_msg.bytes_consumed); 
		break; 
	    case E_RANGE_MGR_SERVER_MSG_TYPE_RANGES_NO_LONGER_NEEDED: 
		HandleRangesNoLongerNeeded(
		    msg.range_mgr_server); 
		break;
	    case E_RANGE_MGR_SERVER_MSG_TYPE_OPEN_PLAYBACK_SESSION:
		HandlePlaybackSessionOpen(
		    msg.range_mgr_server,
		    msg.RangeRequest.start_playback_msg.connection_id,
		    msg.RangeRequest.start_playback_msg.p_user_data,
		    msg.RangeRequest.start_playback_msg.callback_func); 
		break;
	    case E_RANGE_MGR_SERVER_MSG_TYPE_CLOSE_PLAYBACK_SESSION:
		HandlePlaybackSessionClosed(
		    msg.range_mgr_server,
		    msg.RangeRequest.stop_playback_msg.p_user_data,
		    msg.RangeRequest.stop_playback_msg.callback_func); 
		break; 
	    case E_RANGE_MGR_SERVER_MSG_TYPE_SET_DIRECTION:
	        HandleSetRangesDirection(
		    msg.range_mgr_server,
		    msg.RangeRequest.range_direction_msg.is_forward); 
		break;

	    /* below are messages from CA RANGE. We had to context-switch from 
	       their callbacks thread to our own range_manager server thread. */
	    case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_PREPARED:		
		RANGE_RangesPrepared(
		    msg.range_mgr_server,
		    msg.RangeRequest.range_prepared_msg.range_handles_array,
		    msg.RangeRequest.range_prepared_msg.num_of_ranges_prepared,
		    msg.RangeRequest.range_prepared_msg.status); 
		break;
	    case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_UPDATED:
		if (msg.RangeRequest.range_updated_msg.num_of_ranges_updated <= MAX_REQUESTED_RANGES_NUM)
		{
		    RANGE_RangesUpdated(
			msg.range_mgr_server, 
			msg.RangeRequest.range_updated_msg.range_data_array,
			msg.RangeRequest.range_updated_msg.num_of_ranges_updated); 
		}
		else
		{
		    MS_ASSERT_ZERO("num_of_ranges_updated is out of array's range");
		}
		break; 
	    case E_RANGE_MGR_SERVER_MSG_TYPE_NEW_RANGE_AVAIL:
		/* Some handline required before we 
		   can tell range.c to request a new range */
		HandleNewRangeAvailable(
		    msg.range_mgr_server,
		    msg.RangeRequest.range_new_avail_msg.session_hndl,
		    msg.RangeRequest.range_new_avail_msg.stream_component,
		    msg.RangeRequest.range_new_avail_msg.sync_num);
		break; 
	    case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_REFRESHED:
		if (msg.RangeRequest.range_refreshed_msg.num_of_ranges_refreshed <= MAX_REQUESTED_RANGES_NUM)
		{
		    RANGE_RangesRefreshed(
			msg.range_mgr_server,
			msg.RangeRequest.range_refreshed_msg.range_data_array,
			msg.RangeRequest.range_refreshed_msg.num_of_ranges_refreshed);
		}
		else
		{
		    MS_ASSERT_ZERO("num_of_ranges_refreshed is out of array's range");
		}
		break; 
	    case E_RANGE_MGR_SERVER_MSG_TYPE_SESSION_CLOSED:
		RANGE_RangesClosed(
		    msg.range_mgr_server,
		    msg.RangeRequest.session_closed_msg.status); 
		break; 
		
	    /* General */
	    case E_RANGE_MGR_SERVER_MSG_TYPE_TERMINATION:
		keep_running = XFALSE ; 
		HandleTermination(); 
		break;
	    case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_INVALID:
	    case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_LAST:
		MS_ASSERT_ZERO("illegal range mgr message");
		break;
	}
	
	/* report end of operation to watchdog */
	WATCHDOG_EndOp(watchdog_handle);
    }
    return NULL; 
}



/** 
 * @brief this method checks whether a request to activate range could 
 *        be played together with an existing active range. e.g. when 
 *        we've appends. 
 * 
 * @param p_this                - pointer to range manager. 
 * @param range_to_be_activated - range to be checked against the already 
 *                                activated range.
 * 
 * @return XTRUE if it is possible to activate the range , XFALSE otherwise.
 */
PRVFUNC XBOOL IsPossibleToActivateRange(
                                 _in_ RANGE_MGR_SERVER  *p_this ,
				 _in_ RANGE_DATA         range_to_be_activated,
				 _in_ XI64             	*lowest_range_time,
				 _in_ XI64             	*highest_range_time)
 
{
    /* start checking with the already active range */
    int 	index_to_compare_against = p_this->current_played_range_index; 
    XBOOL 	couldRangeBeActivated 	 = XTRUE ; 

    /*
     * Only if the ranges are active or waiting to be activated the logic
     * is relevant ..
     */
    if((p_this->ranges_data[index_to_compare_against].range_state == 
	E_RANGE_ACTIVATED) ||
       (p_this->ranges_data[index_to_compare_against].range_state == 
	E_RANGE_WAITING_TO_BE_ACTIVATED)) 
    {
	/* 
	 * Check whether the requested range to be activated 
	 * could coexist with the already activated range 
	 */
	couldRangeBeActivated  = (XBOOL)(
	    couldRangeBeActivated && RangesCouldBePlayedTogether(
		p_this,
		p_this->ranges_data[index_to_compare_against].range_data ,
		range_to_be_activated.range_data,
		lowest_range_time,
		highest_range_time)) ; 
    }

    
    return couldRangeBeActivated; 
}
/** 
 * @brief this function continues the logic of 
 *        IsPossibleToActivateRange function. 
 * 
 * @param active_range        - range to be checked against
 * @param range_to_be_activated - range to be activated. , hanldes information
 *                             of what are the ranges it could be played with.
 * @param highest_range_time   - not used. for future.. 
 * 
 * @return XTRUE if it is possible to activate the range , XFALSE otherwise.
 */
PRVFUNC XBOOL RangesCouldBePlayedTogether(
    _in_ const RANGE_MGR_SERVER *p_this,
    _in_ MS_RANGE_DATA 	 	 active_range,
    _in_ MS_RANGE_DATA 	 	 range_to_be_activated,
    _in_ XI64           	*lowest_range_time,
    _in_ XI64           	*highest_range_time) 
{
    XDEBUG_DEFINE_FUNC_INFO("RangesCouldBePlayedTogether");
    XI64   max_time_diff_to_activate_in_milli; 
    int i; 
    
    /* Check whether the range_to_be_activated holds the active_range's
     * handle in its p_ranges_array array */
    XI64SetLong(&max_time_diff_to_activate_in_milli ,
		0 ,
		ActivateTimeThresholdInMilli) ; 


    if(p_this->is_forward == XTRUE)
    {
	XI64Add(lowest_range_time ,
		lowest_range_time ,
		&max_time_diff_to_activate_in_milli); 
    }
    else
    {
	/* verify that lowest is not zero..*/
	if((XI64Equal0(lowest_range_time) != XTRUE) &&
	   XI64GE(lowest_range_time , &max_time_diff_to_activate_in_milli))
	{
	    XI64Sub(lowest_range_time, 
		lowest_range_time ,
		&max_time_diff_to_activate_in_milli); 
	}
	else
	{
	    XDEBUG_TRACE1_0("lowest time is smaller then 10 sec or equals to zero");
	    *lowest_range_time = ms_zero64;
	}
    }
    if(p_this->is_forward == XTRUE)
    {
	
	if(XI64GE(&range_to_be_activated.lowest_time , lowest_range_time  ) )
	{	
	    XDEBUG_TRACE1_4("FORWARD: can not activate , time has not arrived yet. range time  "
			    "[(%ld, %lu)] - [(%ld, %lu)] ",
			    XI64Hi(&range_to_be_activated.lowest_time) ,
			    XI64Low(&range_to_be_activated.lowest_time),
			    XI64Hi(&range_to_be_activated.highest_time) ,
			    XI64Low(&range_to_be_activated.highest_time ));
	    return XFALSE; 
	}
    }
    else /*backwards*/
    {
	
	/*In case of backward , we have to compare the lowest time of given range with 
	  the highest time of the range to activate */
	if(XI64GE(&range_to_be_activated.highest_time, lowest_range_time) == XFALSE)
	{
	    XDEBUG_TRACE1_4("BACKWARD: can not activate , time has not arrived yet. range time "
			    "[(%ld, %lu)] - [(%ld, %lu)]",
			    XI64Hi(&range_to_be_activated.lowest_time),
			    XI64Low(&range_to_be_activated.lowest_time),
			    XI64Hi(&range_to_be_activated.highest_time),
			    XI64Low(&range_to_be_activated.highest_time));
	    return XFALSE;
	}
    }
    

    for (i = 0; i < range_to_be_activated.ranges_handles_size; i++) 
    {
	if (range_to_be_activated.ranges_handles[i] == active_range.range_handle)
	{
	    return XTRUE;  
	}
    }
    
    XDEBUG_TRACE1_4("check Handle #%x could be played with #%x. "
		    "ranges_handles_size: to be=%d, active=%d", 	
		    active_range.range_handle,
		    range_to_be_activated.range_handle,
		    range_to_be_activated.ranges_handles_size,
		    active_range.ranges_handles_size); 	    
    
    /* 
     * Check whether the range_to_be_activated holds the activaeRange's
     * handle in its p_ranges_array array 
     *
     * Reason: because activation data list depends on the order ranges 
     * were requested: the range requested first won't have the "younger" 
     * range in its list, as the "younger" one didn't exist then.. */

    for (i = 0; i < active_range.ranges_handles_size; i++) 
    {
	if (active_range.ranges_handles[i] == range_to_be_activated.range_handle)
	{
	    return XTRUE;  
	}
    }

    XDEBUG_TRACE1_2("RANGE %#x couldn't be played with RANGE #x",  
		    active_range.range_handle,
		    range_to_be_activated.range_handle); 
		    
    return XFALSE; 
}


/** 
 * @brief speficies whether the already activated range is infinite.  
 * 
 * @param pRange -  already activate range. 
 * 
 * @return XTRUE if the range is infinite , XFALSE otherwise.
 */

PRVFUNC XBOOL IsRangeInfinite(_in_ const RANGE_BOUNDRIES  *p_range)
{
    XI64 difference;
    XI64Sub(&difference, &p_range->high, &p_range->low);
    return XI64Equal(&difference, &ms_max64);
}

PRVFUNC XBOOL IsStreamClear(_in_ const RANGE_MGR_SERVER *p_this) 
{
    int 		counter = 0 ; 
    XBOOL 		ret_val = XTRUE ; 
    RANGE_BOUNDRIES 	range; 
    /*We first need to check whether the current played range is 0 till inf.
      this is not enough in nearlive scenario. in nearlive , we could have 
      additional range inf-inf. 
    */
    range.low  = 
	p_this->ranges_data[p_this->current_played_range_index].range_data.lowest_pkt_num ; 
    range.high = 
	p_this->ranges_data[p_this->current_played_range_index].range_data.highest_pkt_num; 
    
    if(IsRangeInfinite(&range))
    {
	/* make sure the only valid range is the one being played now and there
	   are no more 'requested' ranges.*/
	while (counter < MAX_REQUESTED_RANGES_NUM) 
	{
	    if((p_this->ranges_data[counter].range_state != E_RANGE_INITIAL) &&
	       (p_this->current_played_range_index != counter))
	    {
		ret_val = XFALSE ; 
		break; 
	    }
	    counter ++ ; 
	}
    }
    else
    {
	ret_val = XFALSE ; 
    }
    return ret_val ;
}


/*********************************************************************
 * implementation of messages from camm security
 *********************************************************************/

/** 
 * @brief Notification of session open. initialize all cammRangeManager 
 *        members and set the callback function to return to once the 
 *        open request ends.
 * 
 * @param p_this          - pointer to camm range manager
 * @param connection_hndl - connection handle 
 * @param p_user_data     - points to user cookie (the SECURITY object.)  
 * @param callback_func   - callback function to be called once session open request ends. 
 */
PRVFUNC void HandlePlaybackSessionOpen(RANGE_MGR_SERVER 		*p_this , 
				       XCONNECTION         		 connection_hndl , 
				       void               		*p_user_data,
				       OPEN_PLAYBACK_COMPLETE_CALLBACK 	 callback_func)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePlaybackSessionOpen");

    MS_STATUS ms_status = MS_STATUS_OK; 
    /* reset ranges array counter (num of active/requested ranges etc).   */
    ResetRangesArray(p_this); 

    /* initialize per range (range state etc..)  */
    RANGE_ResetAllEntries(p_this) ; 

    /* set default direction to forward          */
    p_this->is_forward = XTRUE;
    p_this->connection_hndl = connection_hndl; 

    /* update response parameter to be used when the session is opened */
    p_this->client_response.type = E_RANGE_MGR_SERVER_OPEN_PLAYBACK; 
    p_this->client_response.u.start_playback.open_clbk_func = callback_func; 
    p_this->client_response.p_user_data = p_user_data; 

    /* Call MD with an open request. params MCM handle and a cookie. */    
    RANGE_OpenSession( p_this->connection_hndl, p_this); 
 
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("error when handling range handling request ");
    }
}

/** 
 * @brief Notification of session close from camm security. 
 *        first , release all ranges, then request camm range to close
 *        the session.
 * @param p_this       - pointer to camm range manager. 
 * @param p_user_data     - pointer to the SECURITY object.  
 * @param callback_func - pointer to the SECURITY object.  
 */
PRVFUNC void HandlePlaybackSessionClosed(
                    RANGE_MGR_SERVER               	*p_this , 
		    void                             	*p_user_data,
		    CLOSE_PLAYBACK_COMPLETE_CALLBACK  	 callback_func)
{    
    XDEBUG_DEFINE_FUNC_INFO("HandlePlaybackSessionClosed");

    MS_STATUS ms_status = MS_STATUS_OK;

    p_this->client_response.type = E_RANGE_MGR_SERVER_CLOSE_PLAYBACK; 
    p_this->client_response.u.close_playback.close_clbk_func = callback_func; 
    p_this->client_response.p_user_data = p_user_data; 
    
    XDEBUG_TRACE1_0("release ranges before close session"); 

    /* call to release all ranges and only then call to close the session...  */ 
    ms_status = RANGE_ReleaseRanges(p_this,
				    p_this->current_played_range_index,
				    MAX_REQUESTED_RANGES_NUM); 
    
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("fail to release ranges when closing session. "
		      "nothing to do. status=%s",
		      MS_COMMON_StatusToString(ms_status));
	MS_ASSERT_ZERO("error releasing ranges");
    }

    /* release is synchronous , close the session as released ended            */
    RANGE_CloseSession(p_this); 
}

/** 
 * @brief Upon a change in the playback direction, we'll release all
 *        ranges. we'll zero all ranges and wait for a request for a new 
 *        range to play. once a new request is received , we'll request 
 *        all ranges again. 
 *        This is ugly as we can use already requested range if needed. 
 *        but since the verifier does the caching , we'll count on it to 
 *        reply fast for our 'next' ranges request. however , we'll optimise this 
 *        in the future ..
 * 
 * @param p_this     - pointer to camm range manager
 * @param is_forward  - specifies the direction. 
 */
PRVFUNC void HandleSetRangesDirection(RANGE_MGR_SERVER  *p_this,
				      XBOOL              is_forward)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetRangesDirection");    
    
    /* only keep the new direction. releasing the ranges we had
       was done on reset ("RangesNoLongerNeeded").
       TBD: on reset, do not release ranges in case direction and position 
       didn't change. impossible now as this param is not passed yet.*/
    if(is_forward != p_this->is_forward) 
    {
	XDEBUG_TRACE1_2("request to change direction from %d to %d",
			p_this->is_forward, is_forward); 
	/* set the direction */
	p_this->is_forward = is_forward ; 
    }
}


/** 
 * @brief This function migth be passed to range.c.
 *        Billy TBD 
 * @param p_this              - pointer to range manager server object. 
 * @param session_hndl        - playback session handle
 * @param stream_component    - stream component for which there is a new range
 * @param sync_number         - timestamp to sync with ranges_requested callback.
 */
PRVFUNC void   HandleNewRangeAvailable(
    RANGE_MGR_SERVER   			*p_this,
    MSM_RANGE_SESSION_HANDLE             session_hndl,
    uint16_t                             stream_component,
    uint32_t                             sync_num)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNewRangeAvailable");    

    MS_STATUS 		ms_status;
    MS_PACKET_NUMBER 	start_range;
    MS_PACKET_NUMBER 	end_range; 
    uint16_t 		num_requested_range = 0u; 
    uint16_t            first_free_index;
    XBOOL               range_should_be_requested = XFALSE;
    uint16_t            start_index; 
    uint16_t    	num_of_ranges_to_prepare  = 0u; 
    XI64   		lowest_range_time;

    /* verify that session is indeed open. */
    if (p_this->session_hndl == MSM_RANGE_ILLEGAL_SESSION_HANDLE ) 
    {
	XDEBUG_WARN1_0("Ignoring NEW_RANGE message, session not opened");
	return;
    }    
    /*
     * A case in which we have just reseted the ranges due to set position/speed
     * and a new range was received just before the apply new packet offset. 
     * in such case , we don't want to request ranges according to the new range available ,
     * but we rather wait for the new packet offset to arrive. 
     */
    if(RANGE_EQUAL_ZERO(&p_this->requested_range))  
    {
	XDEBUG_TRACE1_0("Ignoring NEW_RANGE message , there are no requested range");
	return ; 
    }
    /* sanity check: session and component are what we have */
    MS_ASSERT((session_hndl == p_this->session_hndl) &&
	      (p_this->main_component_pid == stream_component));
    
    /* verify there is really a new range, not already requested */
    if (p_this->last_requested_ranges_sync_num < sync_num)
    {
	/* if there's a slot to request a new range */
	first_free_index = FindFirstFreeRangeSlot(p_this);	
	if (first_free_index != MAX_REQUESTED_RANGES_NUM)
	{
	    /* This function also fills end/start entries (near live patch) */
	    range_should_be_requested = 
		RangeShouldBeRequested(p_this, &start_range, &end_range);

	    /* while on rewind, we ignore new ranges, as they are FORWARD.
	       while forward, we ignore the "should_be_requested",
	       as we request a new range even though it is (infinity->infinity) */
	    if ((range_should_be_requested == XTRUE) ||
		(p_this->is_forward == XTRUE))
	    {
		XDEBUG_TRACE2_4("we are going to request a new range "		    
				" start_packet = (%#x, %lu)"
				" end_packet = (%#x, %lu)", 
				XI64Hi(&start_range), XI64Low(&start_range),
				XI64Hi(&end_range), XI64Low(&end_range));
		
		ms_status = RANGE_RequestRanges(
		    p_this,
		    stream_component,
		    first_free_index, 
		    1, /* request 1 range only */
		    start_range,
		    end_range ,
		    &num_requested_range); 
		
		/* request failed, nothing to do, bail out */
		if(ms_status != MS_STATUS_OK)
		{
		    MS_ASSERT_ZERO("request ranges has failed , bail out..."); 
		}
		else 
		{
		    if(num_requested_range > 0) 
		    {
			/* update requested range boundries */
			UpdateRequestedRangeBoundries(p_this); 
			
			/* check if there are ranges to prepare */
			/* only at forwrd, because of the if above */
			start_index = INC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index) ;
			lowest_range_time = p_this->lowest_range_time;
			GetNumOfRangesToPrepare(p_this ,
						&start_index ,
						&num_of_ranges_to_prepare,
						lowest_range_time);

			if(num_of_ranges_to_prepare > 0)
			{
			    XDEBUG_TRACE1_2("num_of_ranges_to_prepare=%d , start_index = %d ",
					    num_of_ranges_to_prepare , start_index);
			    ms_status = RANGE_PrepareRanges(p_this,start_index , num_of_ranges_to_prepare);
			}
		    }
		}
	    }
	}
	else
	{
	    /* note: this is not the end of the world.
	     once we have a free slot AND the boundaries do not end in infinity,
	     we will request a new range.
	     In near live, the NEW_RANGE (PECM ready) and RANGES_UPDATE (polarity change)
	     are anyway likely to arrive about the same time. */
	    XDEBUG_TRACE1_0("NEW_RANGE_AVAILABLE: no slot to request a new range");
	}
    }
    /* otherwise notification ignored */
    else 
    {
	XDEBUG_TRACE1_2("ignoring NEW_RANGE_AVAILABLE message, "
			"existing sync num=%d, new sync num=%d",
			p_this->last_requested_ranges_sync_num, sync_num);
    }		
}


/** 
 * @brief UpdateActiveRangeBoundaries will calculate the active
 *        range boundries. we assume that there could only be two active 
 *        ranges and that their start index is current_played_range_index
 * 
 * @param p_this     - pointer to camm range manager
 */

PRVFUNC void UpdateActiveRangeBoundaries(_in_  RANGE_MGR_SERVER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateActiveRangeBoundaries");
    int i = 0; 	
    /* iterator for indexes in ranges array. start from current */
    int index_iterator = p_this->current_played_range_index; 
    int first_applied_range_index = INDEX_NOT_FOUND;
    int new_played_range_index = INDEX_NOT_FOUND;

    /* loop over the ranges array, starting in the current_played_range_index.
       1. If current_played_range is not activated/blocked/waiting_to_be_activated, 
       advance it to the first range that is.
       2. Look for the first applied range, in order to update the active range 
       boundaries */
    for(i = 0 ; i < MAX_REQUESTED_RANGES_NUM ; ++i)
    {
	/* check if what should be current_played_range_index - save the first range
	   which is active/blocked/waiting to be activated */
	if ((index_iterator >=0) && (index_iterator < MAX_REQUESTED_RANGES_NUM))
	{
	    if((new_played_range_index == INDEX_NOT_FOUND) &&
	       ((p_this->ranges_data[index_iterator].range_state == E_RANGE_ACTIVATED) ||
		(p_this->ranges_data[index_iterator].range_state == E_RANGE_BLOCKED) ||
		(p_this->ranges_data[index_iterator].range_state == E_RANGE_WAITING_TO_BE_ACTIVATED)))
	    {
		/* save the index that should be current_played_range_index */
		new_played_range_index = index_iterator;
	    }

  	    if((first_applied_range_index == INDEX_NOT_FOUND) &&
  	       (p_this->ranges_data[index_iterator].range_state == E_RANGE_ACTIVATED))
	    {
   	        /* save index of first applied range */
	        first_applied_range_index = index_iterator;
	    }

	}
	else
	{
	    XDEBUG_ASSERT_ZERO("index into ranges_data is not valid"); 
	}


	index_iterator = INC_INDEX_IN_RANGES_ARRAY(index_iterator); 
    }

    XDEBUG_TRACE1_2("first_applied_range_index=%d, new_played_range_index=%d.",
		    first_applied_range_index,
		    new_played_range_index);
    /* update current played range only if an applied range was found. 
       If not - don't change it */
    if(new_played_range_index != INDEX_NOT_FOUND)
    {
	p_this->current_played_range_index = new_played_range_index;
    }

    XDEBUG_TRACE3_4("before change: [(%ld, %lu)->(%ld, %lu)]",
		    XI64Hi(&p_this->activated_range.low) ,
		    XI64Low(&p_this->activated_range.low ),  
		    XI64Hi(&p_this->activated_range.high ),
		    XI64Low(&p_this->activated_range.high)) ;

    /* if no active range was found, simply zero active range boudries.*/
    if(first_applied_range_index == INDEX_NOT_FOUND)
    {
	p_this->activated_range.low = ms_zero64;    
	p_this->activated_range.high = ms_zero64; 	    
	XDEBUG_TRACE1_0("there is no active range - it is allowed."); 
    }
    else
    {
	/* calculate the active range boundries*/
	p_this->activated_range.low = 
	    p_this->ranges_data[first_applied_range_index].range_data.lowest_pkt_num; 
	
	p_this->activated_range.high = 
	    p_this->ranges_data[first_applied_range_index].range_data.highest_pkt_num;
	
	/* check if there is another active range.
	   Common case is that two are always active. */     
	index_iterator = INC_INDEX_IN_RANGES_ARRAY(first_applied_range_index);
	if((p_this->ranges_data[index_iterator].range_state) == E_RANGE_ACTIVATED)
	{
	    /*
	     * if we're in forward direction, 
	     * the active range top is the second range's highest_pkt_num. 
	     * if we're in backward direction, 
	     * the active range's bottom is the second range's lowest_pkt_num.
	     */
	    if(p_this->is_forward == XTRUE)
	    {
		p_this->activated_range.high = 
		    p_this->ranges_data[index_iterator].range_data.highest_pkt_num; 
	    }
	    else 
	    {
		p_this->activated_range.low = 
		    p_this->ranges_data[index_iterator].range_data.lowest_pkt_num; 
	    }
	}    
    }

    XDEBUG_TRACE3_4("after change: [(%ld, %lu)->(%ld, %lu)]",
		    XI64Hi(&p_this->activated_range.low) ,
		    XI64Low(&p_this->activated_range.low ),  
		    XI64Hi(&p_this->activated_range.high ),
		    XI64Low(&p_this->activated_range.high)) ;

    printActivatedRange(p_this);

    /* update security filter of the new active range */
    NotifyActiveRangeBoudariesChange(p_this);
    return;
}
/** 
 * @brief UpdateRequestedRangeBoundries , calculates the requested range
 *        boudries. start index of the requested range is pointed by
 *        p_this->current_played_range_index. 
 * 
 * @param p_this - pointer to camm range manager. 
 */
PRVFUNC void UpdateRequestedRangeBoundries(_in_  RANGE_MGR_SERVER *p_this)
{
    int start_index = p_this->current_played_range_index ; 
    int tempIndex   = start_index ; 
    int counter     = 0 ; 

    /*
     * set the requested range boudries to the first active range 
     * and continue from there 
     */
    p_this->requested_range.low = 
	p_this->ranges_data[start_index].range_data.lowest_pkt_num ; 
    
    p_this->requested_range.high = 
	p_this->ranges_data[start_index].range_data.highest_pkt_num ; 

    /*
     * Loop over the ranges array and update the requested range according to the 
     * ranges direction. 
     * in case we're in forward direction , update the high range , else , update
     * the low range 
     */

    for( counter = 1; 
	 counter < MAX_REQUESTED_RANGES_NUM;
	 ++counter) 
    {    
	tempIndex = INC_INDEX_IN_RANGES_ARRAY (start_index) ; 
	/* no more ranges to sum  */
	if(((p_this->ranges_data[tempIndex].range_state) == E_RANGE_INITIAL) ||
	  (p_this->current_played_range_index == tempIndex))
	{
	    continue; 
	}
	start_index = INC_INDEX_IN_RANGES_ARRAY(start_index) ; 
	/* update if needed the highest_pkt_num if needed.   */
	if(XI64GE(&p_this->ranges_data[start_index].range_data.highest_pkt_num ,
		  &p_this->requested_range.high))
	{
	    p_this->requested_range.high = 
		p_this->ranges_data[start_index].range_data.highest_pkt_num ;          
	}
	if(XI64GE(&p_this->requested_range.low ,
		  &p_this->ranges_data[start_index].range_data.lowest_pkt_num))
	    
	{
	    p_this->requested_range.low = 
		p_this->ranges_data[start_index].range_data.lowest_pkt_num; 
	}
    }
    printRequestedRange(p_this); 
}

    
PRVFUNC XBOOL RangeShouldBeRequested( _in_  const RANGE_MGR_SERVER *p_this,
				      _out_ MS_PACKET_NUMBER   	*p_start_range_to_request ,
				      _out_ MS_PACKET_NUMBER    *p_end_range_to_request)     
{
    XDEBUG_DEFINE_FUNC_INFO("RangeShouldBeRequested");

    XBOOL should_be_requested = XFALSE;
    
    /* forward */
    if(p_this->is_forward == XTRUE)
    {
	*p_start_range_to_request = RANGE_INFINITY_LENGTH;
	*p_end_range_to_request = RANGE_INFINITY_LENGTH; 

	/* in case we've reached EOF we can't ask for more ranges. 
	   EOF is marked by max64.
	   however, max64 might also mean we have unlimited range as we are 
	   playing near live and next scrambling polarity change didn't happen
	   yet. So the start and end might be used even when we return false. */
	if (REQUEST_REACHED_EOF(p_this->requested_range) == XTRUE)
	{
	    XDEBUG_TRACE1_0("reached EOF (or near live)"); 
	    should_be_requested = XFALSE; 
	}

	/* otherwise add one to the highest requested range so far. 
	 the result will be one new range only (minimum ranges possible) */
	else
	{
	    XI64Add(p_start_range_to_request,&p_this->requested_range.high ,&ms_one64) ;
	    should_be_requested = XTRUE;
	}
    }

    /* backward */
    else 
    {
	*p_start_range_to_request = ms_zero64;
	*p_end_range_to_request = ms_zero64; 

	/* if we're playing backwards and we reached packet 0, cannot request more. */
	if (REQUEST_REACHED_BOF(p_this->requested_range)== XTRUE)
	{
	    XDEBUG_TRACE1_0("reached BOF, don't request any more range"); 
	    should_be_requested = XFALSE; 
	}
	/* otherwise substruct one from the lowest requested range so far. 
	 * the result will be one new range only (minimum ranges possible) */
	else
	{
	    XI64Sub(p_start_range_to_request, &p_this->requested_range.low, &ms_one64); 
	    should_be_requested = XTRUE;
	}
    }
    return should_be_requested;
}


/** 
 * @brief checks whether the requested data to be played is within
 *        the active range. 
 * 
 * @param p_this          -pointer to range manager
 * @param range_boundries -range boundries. 
 * 
 * @return XTRUE if the data requested is not within the already 
 *         active range , XFALSE otherwise.
 */
PRVFUNC XBOOL SetActiveRangeIndexIfReqDataIsOutsidePlayedRange(
                                   _in_ RANGE_MGR_SERVER 	*p_this , 
				   _in_ RANGE_BOUNDRIES 	*range_boundries , 
				   _out_ int                    *index_to_activate ,
				   _out_ XBOOL                  *has_advanced ) 
{
    XDEBUG_DEFINE_FUNC_INFO("SetActiveRangeIndexIfReqDataIsOutsidePlayedRange");    

    RANGE_BOUNDRIES current_played_range; /* for print purpose */
    XBOOL 	    ret_val = XFALSE; 
    int 	    counter = 0 ;  /* will save us from entering an endless loop. 
				      endless loop is possible on cases the requested 
				      range is not in the requested ranges array */

    XDEBUG_TRACE1_0("---------------- NEEDED RANGE -----------------"); 
    printRangeBounderies(range_boundries);

    XDEBUG_TRACE1_0("----------- CURRENTLY PLAYED RANGE ------------"); 
    current_played_range.high = 
	p_this->ranges_data[p_this->current_played_range_index].range_data.highest_pkt_num;
    current_played_range.low = 
	p_this->ranges_data[p_this->current_played_range_index].range_data.lowest_pkt_num;
    printRangeBounderies(&current_played_range);
    printActivatedRange(p_this); 

    /* assume we will stay in current played index */
    *has_advanced = XFALSE;

    /* Forward: OK unless (requestedLow > alreadyActiveHigh) or (requestedHigh < alreadyActiveLow) */
    if(p_this->is_forward)
    {
	if(p_this->ranges_data[p_this->current_played_range_index].range_state == E_RANGE_ACTIVATED)
	{
	    /* this case hanldes a situation in which the requestd range to play 
	     * is beyond the active range index from RIGHT. */
	    if (XBOOLIFY(XI64GR(&(range_boundries->low),
				&p_this->ranges_data[p_this->current_played_range_index].range_data.highest_pkt_num)))		
	    {		
		*index_to_activate = 
		    INC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index); 
		XDEBUG_TRACE1_1("return true, range requested HIGHER then "
				"activated, (index %d )", *index_to_activate);

		/* handle a case in which the next range to activate is not consecutive */
		while ((XBOOLIFY(XI64GR(&(range_boundries->low),
					&p_this->ranges_data[*index_to_activate].range_data.highest_pkt_num)))
		       && (counter < MAX_REQUESTED_RANGES_NUM))
		{
		    *index_to_activate = INC_INDEX_IN_RANGES_ARRAY(*index_to_activate); 
		    counter ++ ; 
		    XDEBUG_TRACE1_1("RANGES NOT CONSECUTIVE, index changed %d",
				    *index_to_activate); 
		} 

		/* mark that we have advanced the current played index */
		*has_advanced = XTRUE; 
		ret_val = XTRUE; 
	    }

	    /* this case hanldes a situation in which the requestd range to play 
	     * is beyond the active range index from LEFT. */
	    else if (XBOOLIFY(XI64GR( &p_this->ranges_data[p_this->current_played_range_index].range_data.lowest_pkt_num,
				      &range_boundries->low )))
	    {
		*index_to_activate = 
		    DEC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index); 
		XDEBUG_TRACE1_1("return true, range requested LOWER then "
				"activated, index %d", *index_to_activate);

		/* handle a case in which the next range to activate is not consecutive */
		while ((XBOOLIFY(XI64GR(&p_this->ranges_data[*index_to_activate].range_data.lowest_pkt_num,
					&range_boundries->low)))
		       && (counter < MAX_REQUESTED_RANGES_NUM))
		{
		    *index_to_activate = DEC_INDEX_IN_RANGES_ARRAY(*index_to_activate); 
		    counter ++ ; 
		    XDEBUG_TRACE1_1("RANGES NOT CONSECUTIVE, index changed %d", *index_to_activate); 
		} 

		ret_val = XTRUE; 
	    }

	    /* happy case - we are within already active range */
	    else 
	    {
		XDEBUG_TRACE1_0("request to activate within the active range. ");
		ret_val = XFALSE;
	    }
	}
	else 
	{
	    XDEBUG_TRACE1_0("return false, range not activated yet");
	    ret_val = XFALSE;
	}
    }

    /* Backwards: OK unless (requestedLow < alreadyActiveLow) or (requestedLow > alreadyActiveHigh) */
    else 
    {
	XDEBUG_TRACE1_0("in backwards");

	if(p_this->ranges_data[p_this->current_played_range_index].range_state == E_RANGE_ACTIVATED)
	{
	    /* this case hanldes a situation in which the requestd range to play 
	     * is beyond the active range index from RIGHT (i.e. SMALLER packet numbers..) */
	    if (XBOOLIFY(XI64GR(&p_this->ranges_data[p_this->current_played_range_index].range_data.lowest_pkt_num,
				&range_boundries->low)))		
	    {		
		*index_to_activate = 
		    INC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index); 
		XDEBUG_TRACE1_1("return true, range requetsed AFTER the "
				"activated one, index %d", *index_to_activate);

		/* handle a case in which the next range to activate is not consecutive */
		while ((XBOOLIFY(XI64GR(&p_this->ranges_data[*index_to_activate].range_data.lowest_pkt_num,
					&range_boundries->low))) 
		       && (counter < MAX_REQUESTED_RANGES_NUM))
		{
		    *index_to_activate = INC_INDEX_IN_RANGES_ARRAY(*index_to_activate); 
		    counter ++ ; 
		    XDEBUG_TRACE1_1("RANGES NOT CONSECUTIVE, index changed %d", *index_to_activate); 
		} 

		/* mark that we have advanced the current played index */
		*has_advanced = XTRUE; 		
		ret_val = XTRUE; 
	    }

	    /* this case hanldes a situation in which the requestd range to play 
	     * is beyond the active range index from LEFT (i.e. BIGGER packet numbers, index goes back..). */
	    else if (XBOOLIFY(XI64GR(&(range_boundries->low),
				     &p_this->ranges_data[p_this->current_played_range_index].range_data.highest_pkt_num)))
	    {
		*index_to_activate = 
		    DEC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index); 
		XDEBUG_TRACE1_1("return true, range requested BEFOR the "
				"activated one, index %d", *index_to_activate);

		/* handle a case in which the next range to activate is not consecutive */
		while ((XBOOLIFY(XI64GR(&range_boundries->low,
					&p_this->ranges_data[*index_to_activate].range_data.highest_pkt_num)))
			&& (counter < MAX_REQUESTED_RANGES_NUM))
		{
		    *index_to_activate = DEC_INDEX_IN_RANGES_ARRAY(*index_to_activate); 
		    counter ++; 
		    XDEBUG_TRACE1_1("RANGES NOT CONSECUTIVE, index changed %d", *index_to_activate); 
		}

		ret_val = XTRUE; 
	    }

	    /* happy case - we are within already active range */
	    else 
	    {
		XDEBUG_TRACE1_0("request to activate within the active range");
		ret_val = XFALSE;
	    }
	}
	else 
	{
	    XDEBUG_TRACE1_0("return false, range not activated yet");
	    ret_val = XFALSE ; 
	}
    }

    if (ret_val == XTRUE)
    {
	XDEBUG_TRACE1_2("old activate index = %d, next index to activated  = %d",
			p_this->current_played_range_index,
			*index_to_activate ); 
    }
    return ret_val ; 
}

/** 
 * @brief Find the next index to activate , for meantime , simply return
 *        the proceeding current_played_range_index's index
 * 
 * @param p_this                - pointer to range manager server
 * @param lowest_range_time     - the lowest time ever requested for a range
 * @param highest_range_time    - the highest time ever requested for a range
 * 
 * @return  index to activate , INDEX_NOT_FOUND if not found
 * @temporal synchronous, immediate 
 */

PRVFUNC unsigned int FindNextRangeIndexToActivate(
    _in_ RANGE_MGR_SERVER 	*p_this,
    _in_ XI64                   *lowest_range_time,
    _in_ XI64                   *highest_range_time)
{ 
    XDEBUG_DEFINE_FUNC_INFO("FindNextRangeIndexToActivate");    
    unsigned int next_index_to_activate = INDEX_NOT_FOUND ; 

    if((p_this->ranges_data[p_this->current_played_range_index].range_state == E_RANGE_BLOCKED) || 
       (p_this->ranges_data[p_this->current_played_range_index].range_state == E_RANGE_WAITING_TO_BE_ACTIVATED) )
    {
	XDEBUG_TRACE1_2(
	    "current played range index is %d, state=%s. do nothing" , 
	    p_this->current_played_range_index,
	    RANGE_MGR_SERVER_RangeStateToString(p_this,	
						p_this->current_played_range_index)); 
    } 
    else if( 0 == p_this->num_of_activated_range ) 
    {
	XDEBUG_TRACE1_1("number of activated ranges is 0 , current played range index is %d" , 
	       p_this->current_played_range_index); 
	/* update the current_played_range_index to the proceeding one */
	next_index_to_activate = p_this->current_played_range_index;
    }
    else /* we've already at least one activated range. */
    {
	/* 
	 * Consider ranges A B and C . where B is already activated , but A isn't 
	 * This case handle a situation in which the new requested range 'A' to play is before what was 
	 * the 'current' range - 'B'. thus , the 'new' current range is not activated , but the range after 
	 * is already activated. 
	 * in such case , we will activated the 'next' range. 
	 */
	if (p_this->ranges_data[p_this->current_played_range_index].range_state != E_RANGE_ACTIVATED)
	{
	    XDEBUG_TRACE1_2("current_played_range_index=%d, state not activated, state=%d", 
			    p_this->current_played_range_index,
			    p_this->ranges_data[p_this->current_played_range_index].range_state);
	    next_index_to_activate = p_this->current_played_range_index;
	}
	else
	{
	    unsigned int next_index_to_play =
		INC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index); 
	    /*
	     * ranges in the below states are candidates to be activated. 
	     * search for the next procceeded index
	     */
	    
	    /* the first condition is just a sanity */
	    if((p_this->ranges_data[next_index_to_play].range_state != E_RANGE_ACTIVATED) && 
	       (p_this->ranges_data[next_index_to_play].range_state != E_RANGE_WAITING_TO_BE_ACTIVATED) &&
	       (p_this->ranges_data[next_index_to_play].range_state != E_RANGE_INITIAL)   &&    
	       (IsPossibleToActivateRange(
		   p_this,
		   p_this->ranges_data[next_index_to_play],
		   lowest_range_time,
		   highest_range_time) == XTRUE))
	    {
		next_index_to_activate = next_index_to_play;
	    }
	    
	    XDEBUG_TRACE1_1("next index to activate = %u " , next_index_to_activate);
	}
    }
    return next_index_to_activate;
}

/** 
 * @brief Releases range if old enough. 
 *   
 * @param p_this                 - pointer to range mgr server . 
 * @param start_range            - start range requested now
 * @param range_end              - end range requested now
 * @param main_component_pid     - needed in case we'll request another range. 
 *  * @temporal synchronou, immediate 
 */

PRVFUNC void ReleaseOldestRangeAndPosiblyRequestAnother(  
                                   _in_ RANGE_MGR_SERVER 	*p_this ,
                                   _in_ MS_PACKET_NUMBER  	*start_range ,
                                   _in_ MS_PACKET_NUMBER  	*end_range ,
                                   _in_ uint16_t                 num_ranges_to_renew ,
                                   _in_ uint16_t                 main_component_pid)
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseOldestRangeAndPosiblyRequestAnother");    

    RANGE_BOUNDRIES     oldest_played_range       ;	/*!< @brief current_played_range ranges boundries.*/
    int            	oldest_played_range_index ; 
    uint16_t    	num_requested_range = 0u; 
    MS_STATUS           ms_status 	    = MS_STATUS_OK; 


    oldest_played_range.low  =
	p_this->ranges_data[p_this->oldest_range_index].range_data.lowest_pkt_num ; 
    
    oldest_played_range.high = 
	p_this->ranges_data[p_this->oldest_range_index].range_data.highest_pkt_num;

    oldest_played_range_index = p_this->oldest_range_index ; 
    
    XDEBUG_TRACE1_1("releases oldest range range index %d:" ,
		    p_this->oldest_range_index);
    
    printRangeBounderies(&oldest_played_range); 
    
    /* release the previous active range , activate the next possible. */ 
    RANGE_ReleaseRanges(p_this, p_this->oldest_range_index ,num_ranges_to_renew ); 

    p_this->oldest_range_index =
	(num_ranges_to_renew  + p_this->oldest_range_index )% MAX_REQUESTED_RANGES_NUM ;
    /*
     * There could be situations in which even though the newly requested range
     * releases the previous range , there is still no need to request another instead.
     * this could be due to BOF/EOF etc.
     */
    if(RangeShouldBeRequested(p_this , start_range , end_range) == XTRUE)
    { 
	XDEBUG_TRACE1_0("Range should be requested == TRUE ");
	/* requets a range instead of the released one ...*/
	ms_status = RANGE_RequestRanges(p_this ,
					main_component_pid,
					(uint16_t)oldest_played_range_index  ,
					num_ranges_to_renew  ,
					*start_range ,
					*end_range ,
					&num_requested_range ) ;
	
	if(ms_status != MS_STATUS_OK)
	{
	    XDEBUG_TRACE1_0("request ranges has failed , bail out..."); 
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	else
	{
	    UpdateRequestedRangeBoundries(p_this) ; 
/* 	    printRangesArray(p_this);  */
	}
    }
    

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("error when handling range handling request ");
    }
    
}

/** 
 * @brief find empty slot to request range, if any. 
 *   
 * @param p_this                 - pointer to range mgr server . 
 * @return free slot, MAX_REQUESTED_RANGES_NUM if no free slot.
 * 
 * @temporal synchronou, immediate 
 */
PRVFUNC uint16_t FindFirstFreeRangeSlot(_in_ const RANGE_MGR_SERVER *p_this)
{
    int i;
    uint16_t first_free_index = MAX_REQUESTED_RANGES_NUM;

    for (i = (MAX_REQUESTED_RANGES_NUM-1); i >= 0; i--)
    {
	/* don't break, go on searching in array start direction */
	if (p_this->ranges_data[i].range_state == E_RANGE_INITIAL)
	{
	    first_free_index = i;
	}
	/* bumped into a busy slot - stop if already found the empty slot */
	if ((p_this->ranges_data[i].range_state != E_RANGE_INITIAL) &&
	    (first_free_index != MAX_REQUESTED_RANGES_NUM))
	{
	    break;
	}
    }
    return first_free_index;
}
 

/** 
 * @brief SetRangeBoundriesByDirection determins whether the end is infinite or zero. 
 * 
 * @param end_range_to_request - output parameter for the end range. 
 * @param start_range_to_request- output parameter for the start range. 
 */
PRVFUNC void SetRangeBoundriesByDirection( _in_ const RANGE_MGR_SERVER *p_this,
					   _in_ XULONG                  range_length,
					  _out_ MS_PACKET_NUMBER        *start_range_to_request,
					  _out_ MS_PACKET_NUMBER 	*end_range_to_request)
{
    XDEBUG_DEFINE_FUNC_INFO("SetRangeBoundriesByDirection");    

    XI64 length64; 

    if(p_this->is_forward == XTRUE)
    {
	/* structure copy */
	*end_range_to_request = RANGE_INFINITY_LENGTH ; 
	XDEBUG_TRACE1_0("determines range end to be INFINITE");
    }
    else 
    {
	/* structure copy */
	XI64SetLong (&length64 , 0 , range_length); 
	/*
	 * In backwards for example if the start is 150 and the length is 10 , 
	 * we have to request a range starts from 160 since if we'll request a 
	 * range starting from 150 in backwards, the ReadNeededNow will later request
	 * something out of requested_range 
	 */
	XI64Add(start_range_to_request , start_range_to_request , &length64); 
	*end_range_to_request = ms_zero64 ; 
	XDEBUG_TRACE1_0("determines range end to be ZERO");

    }
    return; 
}

/** 
 * @brief Update the number of ranges should be prepared. 
 *        this calculation is done according to the timestamp of each range. 
 * @param p_this               - pointer to range manager server.
 * @param start_index          - hint to where should we start , this is both in and out param.
 * @param num_of_ranges_to_prepare - out param , retrieves the number of ready
 *                                   to be prepared ranges.
 * @temporal synchronous, immediate
 */
PRVFUNC void GetNumOfRangesToPrepare( _in_  const RANGE_MGR_SERVER *p_this, 
				      _out_ uint16_t 		*start_index ,
				      _out_ uint16_t 	 	*num_of_ranges_to_prepare,
				      _in_  XI64                lowest_range_time)
{
    XDEBUG_DEFINE_FUNC_INFO("GetNumOfRangesToPrepare");    
    uint16_t 	index_to_start = *start_index; 
    XBOOL 	found 	       = XFALSE; 
    XI64        max_time_diff_to_prepare_in_milli ; 
    int         count;
    *num_of_ranges_to_prepare = 0 ; 

    XI64SetLong(&max_time_diff_to_prepare_in_milli ,
		0 ,
		PrepareTimeThresholdInMilli) ; 
    XDEBUG_TRACE1_2("current played requested time : [(%#d- %#d)] " , 
		    XI64Hi(&lowest_range_time) ,
		    XI64Low(&lowest_range_time));  


    if(p_this->is_forward == XTRUE)
    {
	XI64Add(&lowest_range_time ,
		&lowest_range_time ,
		&max_time_diff_to_prepare_in_milli); 
    }
    else
    {
	/* verify that lowest is not zero..*/
	XI64Sub(&lowest_range_time, 
		&lowest_range_time ,
		&max_time_diff_to_prepare_in_milli); 
    }

   /*
      the algorithm here in brief:
      1. each range has a display timestamp.  
      2. each request for read needed has also start packet time.
      3. for each range , if (range timestamp ) < (requested_range + PREPARE_TIME_THRESHOLD) OR 
      4. in backwards check if (range timestamp > (requested_range - PREPARE_TIME_THRESHOLD) THEN 
      4. increment num_of_ranges_to_prepre. 
    */

    /*Loop over the array till we find the first range in request state. 
      break from this loop at this point , update the start index . */
    
    for(count = 0  ; count  < MAX_REQUESTED_RANGES_NUM; count++) 
    {
	if(p_this->ranges_data[index_to_start].range_state ==
	   E_RANGE_REQUESTED)
	{
	    found = XTRUE; 
	    XDEBUG_TRACE1_1("found first candidata to prepare at index %d " , 
			    index_to_start);
	    break ;	
	}
	index_to_start = INC_INDEX_IN_RANGES_ARRAY(index_to_start); 
    }
    *start_index = index_to_start; 
    if(found == XTRUE)
    {
	for(count = 0  ; count  < MAX_REQUESTED_RANGES_NUM; count++) 
	{
	    /*Think of a better way to increment prepare number*/
	    if(p_this->ranges_data[index_to_start].range_state == E_RANGE_REQUESTED ) 
	    {
		XDEBUG_TRACE1_1("Found a potential at index %d in REQ STATE" , index_to_start);
		if(p_this->is_forward == XTRUE)
		{ 
		    /* if the range is inf->inf, and it is the next range that we will need
		     prepare it now (to save time in near live and to prepare it even before updateRange has arrived) */
		    if (XI64Equal(&p_this->ranges_data[index_to_start].range_data.lowest_time, &RANGE_INFINITY_LENGTH) && 
			XI64Equal(&p_this->ranges_data[index_to_start].range_data.highest_time, &RANGE_INFINITY_LENGTH))
		    {
			if (p_this->current_played_range_index == DEC_INDEX_IN_RANGES_ARRAY(index_to_start) )
			{
			    XDEBUG_TRACE1_1("found index (%d) to prepare where its time (inf->inf)"
					    " and it's the next range" , 
					    index_to_start); 
			    (*num_of_ranges_to_prepare)++; 
			} 
			else 
			{
			    XDEBUG_TRACE1_0("not going to prepare this range (inf->inf) because it's too far");
			}
		    }
		    
		    if(XI64GE(&lowest_range_time , &p_this->ranges_data[index_to_start].range_data.lowest_time) )
		    {	
			XDEBUG_TRACE1_3("found index (%d) to prepare where its time [(%ld %lu)]" , 
					index_to_start,
					XI64Hi(&p_this->ranges_data[index_to_start].range_data.lowest_time) ,
					XI64Low(&p_this->ranges_data[index_to_start].range_data.lowest_time)); 
			(*num_of_ranges_to_prepare)++; 
		    }
		    else 
		    {
			XDEBUG_TRACE1_2("No point going further as the current range is out of bound low =  "
					"[(%ld, %lu)",
					XI64Hi(&p_this->ranges_data[index_to_start].range_data.lowest_time ) ,
					XI64Low(&p_this->ranges_data[index_to_start].range_data.lowest_time ));
			break; 
		    }
		}
		else 
		{
		    XDEBUG_TRACE1_0("In backwards...");
		    
		    /*In case of backward , we have to compare our start_time with the highest time of the range.*/
		    if(XI64GE( &p_this->ranges_data[index_to_start].range_data.highest_time, &lowest_range_time ) )
		    {	
			XDEBUG_TRACE1_3("found index (%d) to prepare where its time [(%ld %lu)]" , 
					index_to_start,
					XI64Hi(&p_this->ranges_data[index_to_start].range_data.lowest_time) ,
					XI64Low(&p_this->ranges_data[index_to_start].range_data.lowest_time)); 
			(*num_of_ranges_to_prepare)++; 
		    }		
		    else
		    {
			XDEBUG_TRACE1_2("No point going further as the current range is out of bound  high=  "
					"[(%ld, %lu)",
					XI64Hi(&p_this->ranges_data[index_to_start].range_data.highest_time ) ,
					XI64Low(&p_this->ranges_data[index_to_start].range_data.highest_time ));
			break; 
		    }
		}
	    }
	    else
	    {
		XDEBUG_TRACE1_1("range at index %d NOT in REQUESTED_STATE" 
				", or time doesn't allow prepare" , index_to_start);
		break; 
	    }
	    index_to_start= INC_INDEX_IN_RANGES_ARRAY(index_to_start); 
	}
    }
    else
    {
	XDEBUG_TRACE1_0("there are no ranges to prepare.."); 
    }
}


/** 
 * @brief update the current active range index in range manager server. 
 * 
 * @param p_this       -  pointer to range manager server.
 * @param start_range  -  initial start range received from security. 
 * 
 * @temporal synchronous immediate
 */
PRVFUNC void UpdateCurrentRangeToActivateIndex(_in_ RANGE_MGR_SERVER    *p_this ,
					       _in_ const MS_PACKET_NUMBER    *start_range)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateCurrentRangeToActivateIndex");    
    if(p_this->is_forward == XFALSE)
    {
	if(XI64GR(&p_this->ranges_data[p_this->current_played_range_index].range_data.lowest_pkt_num , 
		  start_range) )
	{
	    XDEBUG_TRACE1_2("UpdateCurrentRangeToActivateIndex from index %d to index %d ",
			    p_this->current_played_range_index , 
			    INC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index)); 
	    p_this->current_played_range_index = 
		INC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index); 
	}
    }
}

/** 
 * @brief reset all ranges. move their state to Initial and zero 
 *        all its counters. called on change speed/position and at the 
 *        begining of the playback.
 * 
 * @param p_this  - pointer to camm range manager
 */
PRVFUNC void ResetRangesArray(_in_ RANGE_MGR_SERVER *p_this) 
{
    XDEBUG_DEFINE_FUNC_INFO("ResetRangesArray");    

    p_this->current_played_range_index 	  = 0;
    p_this->oldest_range_index            = 0;
/*     p_this->current_requested_range_index = 0;  */
/*     p_this->num_of_requested_range     	  = 0; */
/*     p_this->num_of_prepared_range      	  = 0; */
    p_this->num_of_activated_range     	  = 0;

    memset(&p_this->requested_range.low, 0, sizeof(XI64));     
    memset(&p_this->requested_range.high, 0, sizeof(XI64)); 
    memset(&p_this->activated_range, 0, sizeof(RANGE_BOUNDRIES));  

    XDEBUG_TRACE1_0("Zero active/requested ranges"); 
}

/** 
 * @brief IsRequestRangeNeeded checks whether a new range is needed to
 *        be requested. 
 *        the algorithm is simple , if the needed range low part is higher
 *        then the requested range's high part (in forward) , then a new 
 *        range is needed to be requested. 
 *        This method assumes (should be changed in the future) that
 *        the ranges are consecutive. we keep only low/high of the
 *        entire ranges and return our answer accordingly. 
 *        SM : TBD: there is a case in which the ranges have holes. we should
 *                  take care of it. 
 * 
 * @param p_this            pointer to camm range manager.
 * @param needed_range       requested range to play
 * @param needed_range_length requested range to play length
 * 
 * @return XTRUE if a range is needed to be requested , XFALSE otherwise.
 */
PRVFUNC XBOOL IsRequestRangeNeeded(const RANGE_MGR_SERVER *p_this,
				   MS_PACKET_NUMBER      needed_range,
				   XULONG                needed_range_length)
{
    XI64 temp_length; 

    /* handle a case in which no range has ever been requested    */
    if(RANGE_EQUAL_ZERO(&p_this->requested_range)) 
    {
	return XTRUE ; 
    }

    /* check whether needed_range > requestedHigh */
    if(p_this->is_forward == XTRUE)
    {
	return XI64GE(&needed_range ,&p_this->requested_range.high); 
    }

    /* In backwards , the actual start point is start + length.   */
    XI64SetLong(&temp_length, 0, needed_range_length); 
    XI64Add(&needed_range, &needed_range, &temp_length); 

    /* check if : needed_range  < alreadyRequested   */
    return XI64GE(&p_this->requested_range.low, &needed_range); 
}
/** 
 * @brief HandleRangeWillBeNeeded is a result of 'new packet offset'. 
 *        handles a request for a range. for the first request ever , we'll
 *        prepare MAX_REQUESTED_RANGES_NUM ranges (for now 7) ,
 *        upon each KP release, we'll request for the metadata another range. 
 *        in case the range needed to be played (not for the first time )
 *        exceeds the 'requested range boundries' , then release all ranges 
 *        and request for another 'set' of ranges 
 *       (MAX_REQUESTED_RANGES_NUM). 
 *        in case a range is requested , we'll automatically request for its
 *       preparation and activation (if possible). 
 * 
 * @param p_this              - pointer to camm range manager
 * @param main_component_pid  - pid of video (or audio if unavailable) 
 * @param start_range         - needed range 
 * @param needed_range_length - needed range length
 */
PRVFUNC void HandleRangeWillBeNeeded(
    _in_ RANGE_MGR_SERVER    	*p_this,
    _in_ uint16_t                 main_component_pid,
    _in_ MS_PACKET_NUMBER      	 start_range, 
    _in_ XULONG                	 needed_range_length,
    _in_ XI64                    lowest_range_time)

{
    XDEBUG_DEFINE_FUNC_INFO("HandleRangeWillBeNeeded");    
    
    MS_STATUS 		ms_status            	   = MS_STATUS_OK; 

    p_this->main_component_pid = main_component_pid;
    
    /*
     * check whether a range is needed to be requested. 
     * for now , we assume the request could be out of ranges if one of 
     * two happens : 
     * a. This is the first requets after initiating the playback
     * b. This request is after canceling (releasing) the previous ranges. 
     * note : for now , a situation in which a range is out of the already
     * prepared scope shouldn't happen. (as we should prepare all in advance)
     */
    if(IsRequestRangeNeeded(p_this, start_range, needed_range_length) == XTRUE)
    {
	XDEBUG_TRACE1_0("offset-length needed not in already requested range ");

	printStartRangeAndLength(&start_range, needed_range_length); 	
	
	printRequestedRange(p_this); 

	XDEBUG_TRACE1_1("request %d ranges in advance", MAX_REQUESTED_RANGES_NUM); 

	/* 
	 * This is strange , after all , for today implementation where 
	 * one can't step over KP , how can it be that we'll be more then 
	 * MAX_REQUESTED_RANGES_NUM ? for now , do nothing 
	 */
	if(RANGE_EQUAL_ZERO (&p_this->requested_range) == (int)XFALSE) /*don't know why we need cast*/
	{
	    XDEBUG_WARN1_0("requested range outside ranges array - don't release all ranges"); 
	    
	    /* 
	     * don't release all range in this case - in order to avoid the case
	     * that we will release the needed now range and request ranges from the will be needed - 
	     * which will end up in not having the needed now range
	    */
	}
	else 
	{
	    RequestAllRangesAndPossiablePrepareAndActive(p_this, 
							 start_range, 
							 needed_range_length,
							 lowest_range_time);
	}

    } 
    else /* no need to request ranges */
    {
	XDEBUG_TRACE1_0("call range " ) ; 
	printStartRangeAndLength(&start_range ,needed_range_length) ; 
	XDEBUG_TRACE1_0("already in requested  range " ) ; 
	printRequestedRange(p_this) ; 
    }   

    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("error when handling range handling request. status=%s",
		      MS_COMMON_StatusToString(ms_status));
	NotifyRangeError(p_this, ms_status);
    }
    return;
}

/** 
 * @brief IsPlayedRangeOrNextBlocked checks whether the current range or the 
 * next is marked as blocked. 
 * 
 * @param p_this             - pointer to camm range manager.
 * 
 * @return XTRUE if range is blocked , XFALSE otherwise.
 */
PRVFUNC XBOOL IsPlayedRangeOrNextBlocked(RANGE_MGR_SERVER *p_this)
{
    XBOOL               played_range_blocked         = XFALSE;
    int                 next_index_to_activate       = INDEX_NOT_FOUND;

    if((p_this->ranges_data[p_this->current_played_range_index].range_state == 
                                                               E_RANGE_BLOCKED))
    {
        played_range_blocked = XTRUE;
    }
    else
    {
        next_index_to_activate = FindNextRangeIndexToActivate(p_this,
                                             &(p_this->lowest_range_time),
                                             &(p_this->highest_range_time)); 

        if (next_index_to_activate != INDEX_NOT_FOUND)
        {
            if((p_this->ranges_data[next_index_to_activate].range_state == 
                                                               E_RANGE_BLOCKED))
            {
                played_range_blocked = XTRUE;
            }
        }
    }
    return played_range_blocked;    
}

/** 
 * @brief hanldels read needed request. the algorithm is as follows: 
 *        first do sanity check and find if the range requested to be played
 *        now already exists. 
 *        if the range exists , check whether it's activated. 
 *        if the range is already activated , do nothing as the active 
 *        ranges boundries has already been reported to the SECURITY. 
 *        else ,(the needed range is not in the current played range) , 
 *        check whether the requested range releases previously used range. 
 *        (check whether the requested range exceeded the 'current' active range)
 *        , if so , do the following: 
 *        a. Release that range. 
 *        b. Activate another one
 *        c. Request and prepare  another range to be placed in the 'released'
 *           index. 
 *        SM: TBD:
 *        1. add error check on request/prepare/activate/release. 
 *        2. currently , release only one range if needed , in the future, 
 *           we should be able to release more then one. 
 * 
 * @param p_this             - pointer to camm range manager.
 * @param main_component_pid - pid of video (or audio if unavailable) 
 * @param range_start        - start range requested
 * @param range_end          - length of the above range
 */
PRVFUNC void HandleRangeNeededNow(RANGE_MGR_SERVER   	*p_this, 
				  _in_ uint16_t          main_component_pid,
				  MS_PACKET_NUMBER       range_start,
				  MS_PACKET_NUMBER       range_end, 
				  XI64                   lowest_range_time,
				  XI64                   highest_range_time)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRangeNeededNow");    
    
    RANGE_BOUNDRIES     requested_range_boundries;	/*!< @brief range needed to be played.            */
    MS_PACKET_NUMBER    start_range_to_request; 	/*!< @brief start range to                        */
    MS_STATUS           ms_status = MS_STATUS_OK;
    uint16_t            start_index; 
    
    int         	counter                      = 0; 
    int         	index_to_activate            = 0; 
    int         	index_to_unactivate          = p_this->current_played_range_index; 
    XBOOL       	has_advanced        	     = XFALSE;
    XBOOL               has_deactivated              = XFALSE; 
    uint16_t    	release_oldest_range_counter = 0u;
    unsigned int 	next_index_to_activate       = INDEX_NOT_FOUND;
    uint16_t    	num_of_ranges_to_prepare     = 0u; 
    XBOOL               range_boundaries_update_required = XFALSE ; 
    XBOOL               req_data_outside_played_range = XFALSE;
    XBOOL               played_range_or_next_blocked = XFALSE;

    requested_range_boundries.low  = range_start; 
    requested_range_boundries.high = range_end; 
    
    XDEBUG_TRACE1_0("range needed now !!!");
    
    p_this->main_component_pid = main_component_pid;
    
    printRangeBounderies(&requested_range_boundries);

    XDEBUG_TRACE1_2("StartTime: [(%ld %lu )]", 
		    XI64Hi(&lowest_range_time), 
		    XI64Low(&lowest_range_time));

    printActivatedRange(p_this); 

    /* check that the new requested range is inside the requested ranges array,
       just in order to print a warnning.
       This case is legal in case of very small ranges (1 packet per range) 
       and should be handle by MS (CQ540828) 
       NOTE: relase all ranges and request again will cause an infinit busy loop with ca range
    */
    if (!IS_CONTAINED(&requested_range_boundries, &p_this->requested_range))
    {
	XDEBUG_WARN1_0("range needed now not in the requested range list, do nothing.");
	printRangeBounderies(&requested_range_boundries) ; 
	printRequestedRange(p_this) ; 
    }

    /*
     * check if the range requested is outside the currently played range. 
     * in such case request to release the current played range as playing request 
     * exceeded that range. 
     * we'll signal with the 'index_to_activate' the 'current' range to activate. 
     * also , in case the range needed now is outside the currently played range , 
     * signal with 'has_advanced' the change direction. 
     */    
    req_data_outside_played_range = SetActiveRangeIndexIfReqDataIsOutsidePlayedRange(
                                                p_this,
                                                &requested_range_boundries, 
                                                &index_to_activate, 
                                                &has_advanced);
    if ((index_to_activate < 0 ) || (index_to_activate >= MAX_REQUESTED_RANGES_NUM))
    {
	/* Unexpected edge case */
	XDEBUG_ERR1_1("index_to_activate=%d", index_to_activate);
	index_to_activate = 0;
    }

    if (req_data_outside_played_range == XTRUE)
    {
        /*
         * check if played range or next is blocked
         * in such case the range needs to be unblocked externally by a call to 
         * RANGE_MGR_SERVER_SendRangeRefrehsed, or the position changed to jump the
         * blockage
         */
        played_range_or_next_blocked = IsPlayedRangeOrNextBlocked(p_this);
          
        if (played_range_or_next_blocked == XTRUE)
        {
            XDEBUG_WARN1_0("current or next range is blocked, do nothing.");
        }
    }

    if ((req_data_outside_played_range == XTRUE) &&
        (played_range_or_next_blocked == XFALSE))
    {
	/* 
	 * We diffrentiate the logic in case we've forwarded the 'current' index. 
	 * we should set the oldest_range_index if we've advanced and a range 
	 * is needed to be released. 
	 */
	if(has_advanced == XTRUE)
	{
	    /* 
	     * Move the current active range to prepare. 
	     * The algorithm is simple. in case we've advanced , un-activate 
	     * the previous activated range , try to activate if possible the 
	     * 'next' logical range possible. 
	     */

	    if(index_to_activate == 
	       INC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index))
	    {
		XDEBUG_TRACE1_0("move old activate index to prepared state") ; 
		has_deactivated = 
		    RANGE_DeactivateRange(p_this, p_this->current_played_range_index) ; 
		if(has_deactivated == XTRUE)
		{
		    XDEBUG_TRACE1_2("Decrease activated ranges from %d to %d" , 
				    p_this->num_of_activated_range,
				    p_this->num_of_activated_range-1); 
		    --p_this->num_of_activated_range ; 
		    XDEBUG_ASSERT(p_this->num_of_activated_range >= 0); 
		    range_boundaries_update_required = XTRUE;
		}
	    	/* 
		 * SM TBD: need to find a better way to determine whether we should
		 * set the need_to_release_oldest_range. 
		 */ 
	    }
	    else
	    {
		/* it seems that we've advanced in more then one range 
		   consider A B and C , ranges where A and B are already activated 
		   but C is needed to be played now. 
		   we will definitely unactivate A, unactivate B and continue with C only */
		counter = p_this->current_played_range_index; 
		while(counter != index_to_activate )
		{
		    if ((counter >=0) && (counter < MAX_REQUESTED_RANGES_NUM))
		    {
			
			/* unactivate range and decrease number of activated range. */
			if (p_this->ranges_data[counter].range_state == E_RANGE_ACTIVATED)
			{
			    has_deactivated = RANGE_DeactivateRange(p_this , counter) ; 
			    if(has_deactivated == XTRUE)
			    {
				XDEBUG_TRACE1_2("Decrease activated ranges from %d to %d" , 
						p_this->num_of_activated_range,
						p_this->num_of_activated_range-1); 
				--p_this->num_of_activated_range ; 
				XDEBUG_ASSERT(p_this->num_of_activated_range >= 0); 
				range_boundaries_update_required = XTRUE; 
			    }
			    
			}
		    }
		    else
		    {
			XDEBUG_ASSERT_ZERO("illegal index into ranges_data"); 
		    }


		    /* if range is waiting to be activated, deactive it - but don't decrease the counter.
		       consider the above scenario but B is waiting to be activated and not already activated */
		    if ((counter >=0) && (counter < MAX_REQUESTED_RANGES_NUM))
		    {
			if (p_this->ranges_data[counter].range_state == E_RANGE_WAITING_TO_BE_ACTIVATED)
			{
			    has_deactivated = RANGE_DeactivateRange(p_this , counter) ; 
			    if(has_deactivated == XTRUE)
			    {
				XDEBUG_TRACE1_2("Decrease waiting to be activated at range %d to preparing, num_of_activated_range = %d" , 
						counter,
						p_this->num_of_activated_range);
				range_boundaries_update_required = XTRUE; 
			    }
			    
			}
		    }
		    else
		    {
			XDEBUG_ASSERT_ZERO("illegal index into ranges_data"); 
		    }


		    /* conitinue the loop*/
		    counter = INC_INDEX_IN_RANGES_ARRAY(counter);
		}
	    }
	    release_oldest_range_counter = 
		CalculateNumberOfRangesToRelease(index_to_activate,p_this->oldest_range_index); 
	}
	else /* index_to_activate < p_this->current_played_range_index */
	{
	    /* 
	     * Notes : 1. we send the ranges not in the usual order.
	     *         2. as we've activating 'backwards', there is no need
	     *            checking whether a range should be released.
	     *         3. in case we've ranges A ,B and C where A is the earliest, 
	     *            B and C were the active ranges , but now , we're requested to 
	     *            activte range A. in such case , we'll check whether a and b can coexist, 
	     *            if they can , unactivate only C , else , if a can't be played with B , 
	     *            unactivated both B and C. 
	     */
	    if( (index_to_activate == DEC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index)) && 
		(RangesCouldBePlayedTogether(
		    p_this,
		    p_this->ranges_data[index_to_activate].range_data,
		    p_this->ranges_data[p_this->current_played_range_index].range_data ,
		    &lowest_range_time,
		    &highest_range_time ) == XTRUE))
	    {
		index_to_unactivate =  
		    INC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index) ;
		/* 
		 * Only if that range was activated , request to unactivate it. this is
		 * a patch and not nice as the range.c does the same check 
		 */
		if((p_this->ranges_data[index_to_unactivate].range_state == E_RANGE_ACTIVATED) ||
		   (p_this->ranges_data[index_to_unactivate].range_state == E_RANGE_WAITING_TO_BE_ACTIVATED))
		{
		    has_deactivated = RANGE_DeactivateRange(p_this , index_to_unactivate) ; 
		    if(has_deactivated == XTRUE)
		    {
			XDEBUG_TRACE1_2("Decrease activated ranges from %d to %d" , 
					p_this->num_of_activated_range,
					p_this->num_of_activated_range-1); 
			--p_this->num_of_activated_range ; 
			XDEBUG_ASSERT(p_this->num_of_activated_range >= 0); 
			range_boundaries_update_required = XTRUE;
		    }
 		}
	    }
	    else
	    {
		int num_activated_ranges = p_this->num_of_activated_range;
		range_boundaries_update_required = XTRUE ; 
		index_to_unactivate= p_this->current_played_range_index ; 
		
		/* unactivte all the already activated ranges.  */
		for(counter = 0; 
		    counter < num_activated_ranges; 
		    counter++)
		{
		    if ((index_to_unactivate >= 0) && (index_to_unactivate < MAX_REQUESTED_RANGES_NUM))
		    {
			if((p_this->ranges_data[index_to_unactivate].range_state == E_RANGE_ACTIVATED) ||
			   (p_this->ranges_data[index_to_unactivate].range_state == E_RANGE_WAITING_TO_BE_ACTIVATED))
			{ 
			    has_deactivated = RANGE_DeactivateRange(p_this , index_to_unactivate); 
			    if(has_deactivated == XTRUE)
			    {
				XDEBUG_TRACE1_2("Decrease activated ranges from %d to %d" , 
						p_this->num_of_activated_range,
						p_this->num_of_activated_range-1); 
				--p_this->num_of_activated_range; 
				XDEBUG_ASSERT(p_this->num_of_activated_range >= 0);  
			    }
			    
			} 
		    }
		    else
		    {
			XDEBUG_ASSERT_ZERO("index into ranges_data is invalid"); 
		    }

		    index_to_unactivate = INC_INDEX_IN_RANGES_ARRAY(index_to_unactivate);
		}
		/* make sure no active range left */
		XDEBUG_ASSERT(p_this->num_of_activated_range == 0) ; 
		range_boundaries_update_required = XTRUE;
	    }
	}
	/* set our 'current' according to the result from the 
	   SetActiveRangeIndexIfReqDataIsOutsidePlayedRange func */
	p_this->current_played_range_index  = index_to_activate ; 
    
	/* In case the updated currrent range is already active, notify security right away
	   (will happened in rewind as range_mgr report only on one range, although it have 2 active ranges) */
	if(range_boundaries_update_required == XTRUE)
	{
	    /*  
	     * shouldn't call UpdateActiveRangeBoundaries here, as it update the current_played_range_index 
	     * and we assume here that current_played_range_index is alreay pointed to the right place
	     */
	    XDEBUG_TRACE1_0("in range needed now , needed to update active range before changing the ranges.");
	    if (p_this->ranges_data[p_this->current_played_range_index].range_state != E_RANGE_ACTIVATED)
	    {
		p_this->activated_range.low = ms_zero64;
		p_this->activated_range.high = ms_zero64;
	    }
	    else
	    {
		p_this->activated_range.low = 
		    p_this->ranges_data[p_this->current_played_range_index].range_data.lowest_pkt_num;

		p_this->activated_range.high = 
		    p_this->ranges_data[p_this->current_played_range_index].range_data.highest_pkt_num;
	    }
	    
	    /* update security filter of the new active range */
	    NotifyActiveRangeBoudariesChange(p_this); 
	    range_boundaries_update_required = XFALSE;
	}

	/* check whether we can have another range to activate together with the 
	 * one pointed by index_to_activate. */
	next_index_to_activate = 
	    FindNextRangeIndexToActivate(p_this,
					 &lowest_range_time,
					 &highest_range_time ); 
	
	/* save the lowest range time, to be used in 
	   RANGE_MGR_SERVER_RangesHasBeenActivated() callback,
	   if needed to activate another range */
	p_this->lowest_range_time = lowest_range_time;
	p_this->highest_range_time = highest_range_time;
	
	if (next_index_to_activate != INDEX_NOT_FOUND)
	{
	    /*In case we're after append point , we need to activate two ranges 
	      the below request is the first , but as we've num_of_activated ranges == 0 , 
	      then we would like to activate the second range upon the has_been_activated callback.
	      there for , we need to increase the counter before activating the range so that 
	      within the callback we can continue to activate the second range. */
	    
	    XDEBUG_TRACE1_1("going to activate range index =%d", next_index_to_activate); 

	    ms_status = RANGE_ActivateRanges( 
		p_this,
		next_index_to_activate ,
		1); 
	    if (ms_status != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_0("status returned from activate is not OK");
	    }
	    /* update boundaries will take place after this range activation anyway. */
	    range_boundaries_update_required = XFALSE;

	}
	else
	{
	    XDEBUG_TRACE1_0("no need to activate ranges ..."); 
	}
    }

    /* handle a case in which our 'oldest_range_index' should be released. */
    if (release_oldest_range_counter != 0)
    {
	ReleaseOldestRangeAndPosiblyRequestAnother(
	    p_this,
	    &start_range_to_request,
	    &range_end,
	    release_oldest_range_counter,
	    main_component_pid); 
    }
    
    start_index = INC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index) ; 
    /* @todo don't send lowest_range_time, GetNumOfRangesToPrepare can use the p_this->lowest_range_time */
    GetNumOfRangesToPrepare(p_this , 
			    &start_index ,
			    &num_of_ranges_to_prepare,
			    lowest_range_time); 
    if(num_of_ranges_to_prepare > 0)
    {
	XDEBUG_TRACE1_2("num_of_ranges_to_prepare=%d , start_index = %d ", 
			num_of_ranges_to_prepare , start_index);
	ms_status = RANGE_PrepareRanges(p_this,start_index , num_of_ranges_to_prepare);
    }
    if(	range_boundaries_update_required == XTRUE)
    {
	XDEBUG_TRACE1_0("in range needed now , needed to update active range ");
	/* update active range boudries.   */
	UpdateActiveRangeBoundaries(p_this);
    }

}


/** 
 * @brief request MAX_REQUESTED_RANGES_NUM new ranges to fill the 
 * ranges array from given start packet.
 * then check how many ranges can be prepare and prepare them.
 * then check how many range can be active and active them.
 * 
 * @param p_this - pointer to camm range manager. 
 * @param start_range - start range requested
 * @param needed_range_length - length of the above range
 * @param lowest_range_time - start time of the first packet requested. 
 * 
 */
PRVFUNC void RequestAllRangesAndPossiablePrepareAndActive(
    _in_ RANGE_MGR_SERVER    	*p_this,
    _in_ MS_PACKET_NUMBER  	 start_range, 
    _in_ XULONG            	 needed_range_length,
    _in_ XI64                    lowest_range_time )
{
    XDEBUG_DEFINE_FUNC_INFO("RequestAllRangesAndPossiablePrepareAndActive");

    MS_STATUS           ms_status = MS_STATUS_OK;
    uint16_t  		num_of_ranges_to_request   = MAX_REQUESTED_RANGES_NUM;  
    uint16_t  		start_index = 0; 
    uint16_t 		num_requested_range 	   = 0u; 
    uint16_t            num_of_ranges_to_prepare   = 0u;
    MS_PACKET_NUMBER    start_range_to_request     = start_range ;  /* This is needed as we need to request 
								     * from CA_RANGE to start from start+length
								     * in backwards, but the 'real' start is 
								     * what we've received from security */
    MS_PACKET_NUMBER    end_range;

    XDEBUG_TRACE1_3("request all ranges from start packet= (%#x, %lu) and length = %d ",
		    XI64Hi(&start_range), XI64Low(&start_range),
		    needed_range_length);

    /* the requested end_range is effectless in phase. if we start 
       skipping KPs it will be a waste to request all ranges consecutively */ 
    SetRangeBoundriesByDirection(p_this,
				 needed_range_length,
				 &start_range_to_request,  
				 &end_range) ; 
    
    ms_status = RANGE_RequestRanges(p_this,
				    p_this->main_component_pid,
				    start_index , 
				    num_of_ranges_to_request,
				    start_range_to_request,
				    end_range,
				    &num_requested_range); 
    
    /* request failed, nothing to do, bail out */
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    UpdateRequestedRangeBoundries(p_this) ; 
    printRangesArray(p_this); 
    /* 
     * In case we're in backwards , there could be a case in which 
     * the current_active_range_index is not zero...
     */ 
    UpdateCurrentRangeToActivateIndex(p_this, &start_range);  
    
    if (num_requested_range > 0) 
    {	
	/* We need to prepare only what's allowed. so we will have to update the
	   number or ranges to prepare. */
	GetNumOfRangesToPrepare(p_this, 
				&start_index,
				&num_of_ranges_to_prepare, 
				lowest_range_time); 
	if (num_of_ranges_to_prepare)
	{
	    XDEBUG_TRACE1_2("Prepare %d ranges , start at %d ", 
			    num_of_ranges_to_prepare, 
			    start_index);
	    ms_status = RANGE_PrepareRanges(p_this,
					    start_index, 
					    num_of_ranges_to_prepare);
	}

	/* prepare failed, nothing to do , bail out*/
	MS_XERR_AB(ms_status == MS_STATUS_OK);
	
	/*
	 * Increase number of activated ranges. 
	 * the number is decreased upon advancing in playing 
	 */
	if (num_of_ranges_to_prepare > 0) 
	{
	    /* save the lowest and highest range time, to be used in
	       RANGE_MGR_SERVER_RangesHasBeenActivated() callback,
	       if needed to activate another range */
	    p_this->lowest_range_time = lowest_range_time;
	    /* @hack  we do not get highest range time in 
	       RangeWillBeNeeded() API. Put same as lowest, any case, this
	       value is not in use right now */
	    p_this->highest_range_time = lowest_range_time;
	    
	    /* No need to query the timestamp as this is the first range we must 
	       activate. */
	    
	    ms_status = RANGE_ActivateRanges(p_this,
					     p_this->current_played_range_index,
					     1); 
	    if(ms_status != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_1("Activate index %d failed " , p_this->current_played_range_index);
	    }
	}
	
    } /* Num_requested_range > 0 */

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("error when handling range handling request prepare & active all ranges. status=%s",
		      MS_COMMON_StatusToString(ms_status));
	NotifyRangeError(p_this, ms_status);
    }
    return;

}

/** 
 * @brief returns the number of ranges to release
 * 
 * @param index_to_activate  - The current range to activate
 * @param oldest_range_index - Oldest range in the ranges array.
 * 
 * @return number of ranges to release
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
PRVFUNC uint16_t CalculateNumberOfRangesToRelease(int index_to_activate,
						  int oldest_range_index)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateNumberOfRangesToRelease");

    uint16_t number_of_ranges_to_release = 0; 

    /* calculate the number of ranges to release*/
    if (index_to_activate < oldest_range_index)
    {
	if (((index_to_activate + MAX_REQUESTED_RANGES_NUM)
	     - oldest_range_index) > MAX_RANGES_TO_KEEP)
	{
	    
	    /* start releasing and request instead. */ 
	    number_of_ranges_to_release = 
		((index_to_activate + MAX_REQUESTED_RANGES_NUM) - 
		 (oldest_range_index +	MAX_RANGES_TO_KEEP));
	}
    }
    else 
    {
	if ((index_to_activate - oldest_range_index) >
	    MAX_RANGES_TO_KEEP )
	{
	    number_of_ranges_to_release = 
		(index_to_activate - 
		 (oldest_range_index + MAX_RANGES_TO_KEEP));
	}
    }
   
    XDEBUG_TRACE1_1("Calculate number of ranges to release returns %d " ,
		    number_of_ranges_to_release);

    return number_of_ranges_to_release ; 
}
/** 
 * @brief HandleRangesNoLongerNeeded function might be a result of
 *        a reset/cancel read needed due to change in speed/position.
 *        release all ranges. we'll receive later on a 
 *        request for a new ragne.
 * @param p_this - pointer to camm range manager.
 */
PRVFUNC void HandleRangesNoLongerNeeded(RANGE_MGR_SERVER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRangesNoLongerNeeded");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("range no longer needed , reset all ranges\n"); 
    /* 
     * In case we've no range requested or we're playing clearstream
     * do nothing. 
     */
    if(RANGE_EQUAL_ZERO(&p_this->requested_range) ||
       IsStreamClear(p_this))
    {
	XDEBUG_TRACE1_0("request reset when not needed...");
	/*notify security reset ended. */
	NotifyRangesReseted(p_this);
	return;
    }

    /* release all ranges           */
    ms_status = RANGE_ReleaseRanges(p_this,
				    p_this->current_played_range_index,
				    MAX_REQUESTED_RANGES_NUM); 
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("fail to release no longer needed range. "
		      "status=%s.", MS_COMMON_StatusToString(ms_status));
	NotifyRangeError(p_this, ms_status);
    }

    /* reset all counters          */
    ResetRangesArray(p_this); 

    /* update internally  active range boudries.   */
    UpdateActiveRangeBoundaries(p_this);
    
    /*notify security reset ended. */
    NotifyRangesReseted(p_this);

    
}

/** 
 * @brief function to reflect dataWasRead. 
 *        for now this is empty function . consider removing it 
 *        in the future. 
 * 
 * @param p_this    pointer to camm range manager
 * @param bytes_read total bytes consumed. 
 */
PRVFUNC void HandleRangeConsumed(RANGE_MGR_SERVER *p_this , 
				 XULONG            bytes_read)
{
    return;
}

/** 
 * @brief active range to play boundries has changed. 
 *        notify the camm_securiry. 
 * 
 * @param p_this - pointer to camm range manager.
 */
PRVFUNC void NotifyActiveRangeBoudariesChange(RANGE_MGR_SERVER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyActiveRangeBoudariesChange");

    CLIENT_RESPONSE_DATA client_response; 

    if ((p_this->ranges_data[p_this->current_played_range_index].range_state == E_RANGE_ACTIVATED) &&
	(!RANGE_EQUAL_ZERO(&p_this->activated_range)))
    {
	if (p_this->is_forward == XFALSE )
	{
	    /* notify security only on the current active range (and not on both active ranges)
	       in order to avoid macro block in smooth rewind in the following scenario :
	       ranges A,B are applied - range needed now in range C so we throw range A and apply C -
	       but security mange to inject until we update him and we get macro blocks
	    */

	    /* notify on current range only */
	    XDEBUG_TRACE1_0("notify on current only active range");
	    client_response.u.update_requested_range.range_boudries.low =
		p_this->ranges_data[p_this->current_played_range_index].range_data.lowest_pkt_num;
	    
	    client_response.u.update_requested_range.range_boudries.high =
		p_this->ranges_data[p_this->current_played_range_index].range_data.highest_pkt_num;

	    XDEBUG_TRACE1_8("active range = [(%ld, %lu)->(%ld, %lu)], but notify only on range = [(%ld, %lu)->(%ld, %lu)] ",
			    XI64Hi(&p_this->activated_range.low) ,
			    XI64Low(&p_this->activated_range.low ),
			    XI64Hi(&p_this->activated_range.high ) ,
			    XI64Low(&p_this->activated_range.high ),
			    XI64Hi(&client_response.u.update_requested_range.range_boudries.low ) ,
			    XI64Low(&client_response.u.update_requested_range.range_boudries.low ),
			    XI64Hi(&client_response.u.update_requested_range.range_boudries.high ) ,
			    XI64Low(&client_response.u.update_requested_range.range_boudries.high )) ;

	}
	else
	{
	    /* notify on active range */
    client_response.u.update_requested_range.range_boudries.low =
	p_this->activated_range.low; 
    
    client_response.u.update_requested_range.range_boudries.high = 
	p_this->activated_range.high; 
	}
    }	
    else 
    {
	/* notify on zero range only */
	client_response.u.update_requested_range.range_boudries.low = ms_zero64;
	client_response.u.update_requested_range.range_boudries.high = ms_zero64;
    }
    
    client_response.type =  E_RANGE_MGR_SERVER_RANGE_UPDATED; 
    client_response.p_user_data = (void *)p_this; 
    
    /* Setup response only if the client provided a callback function */
    if (RangeUpdateClbkFunc)   
    {   
	EVENTMGR_CallNfyFunc(ReponseEvMgrCallback, 
			     XNULL, 
			     &client_response, 
			     sizeof(CLIENT_RESPONSE_DATA));
    }    
    return;
}
PRVFUNC void NotifyRangesReseted( _in_ RANGE_MGR_SERVER         *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyRangesReseted");
    CLIENT_RESPONSE_DATA client_response; 

    if (RangeResetedClbkFunc)   
    {   
	XDEBUG_TRACE1_0("Notify security ,Reset ended");
	client_response.type = E_RANGE_MGR_SERVER_RANGE_RESETED; 
	client_response.p_user_data = (void *)p_this; 

	EVENTMGR_CallNfyFunc(ReponseEvMgrCallback, 
			     XNULL, 
			     &client_response, 
			     sizeof(CLIENT_RESPONSE_DATA));
    }
    else
    {
	XDEBUG_WARN1_0("Error occurred in range_mgr_srver, no "
		       "callback has been registered. ");
    }
    return;
}

/** 
 * @brief notify client (security) that error has occured 
 * @param p_this 
 * @param ms_status - the error that occurred
 */
PRVFUNC void NotifyRangeError(
    _in_ RANGE_MGR_SERVER         *p_this,
    _in_ MS_STATUS                ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyRangeError");
    CLIENT_RESPONSE_DATA client_response; 

    if (RangeErrorClbkFunc)   
    {   
	client_response.type = E_RANGE_MGR_SERVER_RANGE_ERROR; 
	client_response.p_user_data = (void *)p_this; 
	client_response.u.range_error.ms_status = ms_status;

	EVENTMGR_CallNfyFunc(ReponseEvMgrCallback, 
			     XNULL, 
			     &client_response, 
			     sizeof(CLIENT_RESPONSE_DATA));
    }
    else
    {
	XDEBUG_WARN1_1("Error occurred in range_mgr_srver, but no "
		       "callback was registered. ms_status=%s.",
		       MS_COMMON_StatusToString(ms_status));
    }
    return;
}
/*********************************************************************
 * implementation of messages from camm range
 *********************************************************************/

/** 
 * @brief RANGE_MGR_SERVER_SessionHasBeenOpened - notification that the
 *        session has been opened  .
 * 
 * @param p_this     - pointer to camm range manager
 * @param ms_status   - request status.
 */
PUBFUNC void RANGE_MGR_SERVER_SessionHasBeenOpened(
                                  RANGE_MGR_SERVER   	*p_this,
				  MS_STATUS              ms_status)
{  
    CLIENT_RESPONSE_DATA client_response; 

    client_response.ms_status = ms_status ; 
    client_response.type = E_RANGE_MGR_SERVER_OPEN_PLAYBACK;
    /*@hack this is ugly design. we save the callback function in some 
     strange way. */
    client_response.u.start_playback.p_range_mgr_server = p_this ; 
    client_response.u.start_playback.open_clbk_func = 
	p_this->client_response.u.start_playback.open_clbk_func ; 
    client_response.p_user_data = p_this->client_response.p_user_data;
    /* Only setup response if the client provided a callback function */
    if (client_response.u.start_playback.open_clbk_func)   
    {   
	EVENTMGR_CallNfyFunc(ReponseEvMgrCallback, 
			     XNULL, 
			     &client_response, 
			     sizeof(CLIENT_RESPONSE_DATA));
    }
}
/** 
 * @brief RANGE_MGR_SERVER_SessionHasBeenClosed - notification that the
 *        session has been closed  .
 * 
 * @param p_this     - pointer to camm range manager
 * @param ms_status   - request status.
 */

PUBFUNC void RANGE_MGR_SERVER_SessionHasBeenClosed  (
                                    RANGE_MGR_SERVER   	*p_this ,
				    MS_STATUS            status) 
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_SessionHasBeenClosed");
    
    CLIENT_RESPONSE_DATA client_response; 

    /* initialize the session handle - it is no longer valid.
       BTW, it is expected to be nullified already when requesting the closure */
    MS_ASSERT(p_this->session_hndl == MSM_RANGE_ILLEGAL_SESSION_HANDLE);
    
    p_this->session_hndl = MSM_RANGE_ILLEGAL_SESSION_HANDLE;
    
    client_response.ms_status = status; 
    client_response.type = E_RANGE_MGR_SERVER_CLOSE_PLAYBACK ; 
    client_response.u.close_playback.close_clbk_func = 
	p_this->client_response.u.close_playback.close_clbk_func ; 
    client_response.p_user_data = p_this->client_response.p_user_data;
    /* Only setup response if the client provided a callback function */
    if (client_response.u.close_playback.close_clbk_func)   
    {   
	XDEBUG_TRACE1_0("call EVENTMGR_CallNfyFunc ...\n"); 
	
	EVENTMGR_CallNfyFunc(ReponseEvMgrCallback, 
			     XNULL, 
			     &client_response, 
			     sizeof(CLIENT_RESPONSE_DATA));
	
    }
}

/** 
 * @brief RANGE_MGR_SERVER_RangesHasBeenRequested called once
 *        the range has been requested. 
 * 
 * @param p_this                - pointer to camm range manager.
 * @param numOfRangesRequested  - number of ranges requested.
 * @param ms_status              - request statue
 */
PUBFUNC void RANGE_MGR_SERVER_RangesHasBeenRequested(
                                    RANGE_MGR_SERVER 	*p_this,
				    int                  numOfRangesRequested,
				    MS_STATUS            ms_status) 
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_RangesHasBeenRequested");   
    /* update the requested range boundries */
    if(ms_status == MS_STATUS_OK)
    {
	UpdateRequestedRangeBoundries(p_this) ; 
/* 	printRangesArray(p_this);  */
    }
    else /* request ranges has failed */
    {
	XDEBUG_ERR1_1("range request failed. status=%s",
			MS_COMMON_StatusToString(ms_status));
    }
}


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
				   MS_STATUS           	 ms_status) 
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_RangesHasBeenPrepared");   

    XDEBUG_TRACE2_1("RANGE_MGR_SERVER_RangesHasBeenPrepared."
		    ", returned with status %d", ms_status); 

    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("range prepare failed. status=%s",
		      MS_COMMON_StatusToString(ms_status));
    }
}

/** 
 * @brief RANGE_MGR_SERVER_RangesHasBeenActivated notifies
 *        that a range/s is/are activated. 
 * 
 * @param p_this                 - pointer to camm range manager
 * @param num_of_ranges_activated- number of activated range.
 * @param ms_status              - request status.
 */
PUBFUNC void RANGE_MGR_SERVER_RangesHasBeenActivated(
    RANGE_MGR_SERVER  *p_this,
    int                num_of_ranges_activated,
    MS_STATUS          ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_RangesHasBeenActivated");

    unsigned int       	next_index_to_activate     = INDEX_NOT_FOUND; 

    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_TRACE1_0("status returned from activate is bad , strange ..");
 	XERR_RAISE(ms_status, MS_STATUS_ERROR); 
    }
    
    /* update active range boudries.   */
    UpdateActiveRangeBoundaries(p_this);
    
    XDEBUG_TRACE1_2("Increase activated ranges from %d to %d" , 
		    p_this->num_of_activated_range,
		    (p_this->num_of_activated_range+num_of_ranges_activated)); 

    XDEBUG_ASSERT(p_this->num_of_activated_range < 2); 

    p_this->num_of_activated_range += num_of_ranges_activated; 

    printRangesArray(p_this);  

    /* If only one range is currently activated, 
       try to activate another range. 
       This is required to solve a problem at start playback when 
       the first range is dummy and has no PECM. In this case we must
       activate the second range as well in order to initiate CA object from 
       the verifier to the upper levels.
    */
    if (p_this->num_of_activated_range == 1) 
    {
	/* check whether we can have another range to activate together 
	   with the one pointed by index_to_activate */
	next_index_to_activate = 
	    FindNextRangeIndexToActivate(p_this,
					 &(p_this->lowest_range_time),
					 &(p_this->highest_range_time)); 
 
	if(next_index_to_activate != INDEX_NOT_FOUND)
	{
	    /* hard coded activate the first entry in this 
	       array. we shouldn't activate more than one range at 
	       the time */

	    XDEBUG_TRACE1_1("going to activate range index =%d",next_index_to_activate ); 
	    
	    ms_status = RANGE_ActivateRanges( 
		p_this,
		next_index_to_activate,
		1); 
	    if(ms_status != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_0("status returned from activate is not OK");
		XERR_RAISE(ms_status, MS_STATUS_ERROR); 
	    }
	}
	else
	{
	    XDEBUG_TRACE1_0("cannot activate another range"); 
	}	
    } /* num_of_activated_range == 1 */
    
XDEBUG_EXIT_POINT:
    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_TRACE1_1("range activated callback failed. status=%s",
			MS_COMMON_StatusToString(ms_status));
    }
}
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
				   int     		 deactivated_range_index)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_rangesHasBeenReleased"); 
    XDEBUG_TRACE1_2("Decrease activated ranges from %d to %d" , 
		    p_this->num_of_activated_range,
		    p_this->num_of_activated_range-1); 
    -- p_this->num_of_activated_range ; 
}

/** 
 * @brief RANGE_MGR_SERVER_rangesHasBeenReleased notifies ranges released
 * 
 * @param p_this                - pointer to range manager
 * @param num_of_ranges_released- number of released ranges. 
 * @param ms_status             - release status.
 */
PUBFUNC void RANGE_MGR_SERVER_rangesHasBeenReleased(
                                   RANGE_MGR_SERVER 	*p_this,
				   int                 	 num_of_ranges_released,
				   MS_STATUS           	 ms_status) 
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_rangesHasBeenReleased"); 
    XDEBUG_TRACE2_1("RANGE_MGR_SERVER_rangesHasBeenReleased , release %d ranges " , 
		    num_of_ranges_released);

    if(ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_1("range released callback failed. status=%s",
		      MS_COMMON_StatusToString(ms_status));
    }
    return;
}

/** 
 * @brief RANGE_MGR_SERVER_RangesHasBeenUpdated returns once update
 *        is made. we'll simply update the security filter
 *        of the new active ranges
 * 
 * @param p_this              - pointer to range manager
 * @param ms_status            - status of the update 
 */
PUBFUNC void RANGE_MGR_SERVER_RangesHasBeenUpdated(
                                    RANGE_MGR_SERVER 	*p_this,
				    MS_STATUS            ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_RangesHasBeenUpdated");  

    uint16_t            first_free_index;
    MS_PACKET_NUMBER 	start_range;
    MS_PACKET_NUMBER 	end_range; 
    uint16_t 		num_requested_range 	 = 0u; 
    uint16_t    	start_index; 
    uint16_t    	num_of_ranges_to_prepare = 0u; 
    XI64   		lowest_range_time;
    unsigned int       	next_index_to_activate     = INDEX_NOT_FOUND; 
    XBOOL               range_should_be_requested = XFALSE;

    if(ms_status == MS_STATUS_OK)
    {
	/* update requested block limits and activated block limits.
	   (ranges are much likely to affect active block limits
	   as boundaries are updated in near live sequence)*/
	UpdateRequestedRangeBoundries (p_this);
	UpdateActiveRangeBoundaries(p_this) ; 

	/* request another range in case the requested range 
	   boundaries were shortened and we have an empty slot */
	first_free_index = FindFirstFreeRangeSlot(p_this);
        range_should_be_requested = RangeShouldBeRequested(p_this, &start_range, &end_range);
	if ( (first_free_index != MAX_REQUESTED_RANGES_NUM) && (range_should_be_requested == XTRUE) )
	{	    
	    XDEBUG_TRACE1_4("we are going to request a new range "		    
			    " start_packet = (%#x, %lu)"
			    " end_packet = (%#x, %lu)", 
			    XI64Hi(&start_range), XI64Low(&start_range),
			    XI64Hi(&end_range), XI64Low(&end_range));
	    
	    ms_status = RANGE_RequestRanges(
		p_this,
		p_this->main_component_pid,
		first_free_index, 
		1, /* request 1 range only */
		start_range,
		end_range ,
		&num_requested_range); 
	    /* request failed, nothing to do, bail out */
	    if(ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("request ranges has failed , bail out..."); 
	    }
	    else 
	    {
		if(num_requested_range > 0) 
		{
		    /* update requested range boundries */
		    UpdateRequestedRangeBoundries(p_this); 
		    
		    /* check if there are new ranges to prepare 
		       in near live - if we gor new range avail (which isn't the next one) 
		       and then update, we will find a new range to prepare */
		    /* @todo the function GetNumOfRangesToPrepare can query the 2 param by itself ?*/
		    start_index = INC_INDEX_IN_RANGES_ARRAY(p_this->current_played_range_index) ;
		    lowest_range_time = p_this->lowest_range_time;
		    GetNumOfRangesToPrepare(p_this ,
					    &start_index ,
					    &num_of_ranges_to_prepare,
					    lowest_range_time);
		    
		    if(num_of_ranges_to_prepare > 0)
		    {
			XDEBUG_TRACE1_2("num_of_ranges_to_prepare=%d , start_index = %d ",
					num_of_ranges_to_prepare , start_index);
			ms_status = RANGE_PrepareRanges(p_this,start_index , num_of_ranges_to_prepare);
		    }
		}
	    }

	    
	}
	else
	{
	    /* If only one range is currently activated, 
	       try to activate another range. 
	       This is required to solve a problem at start playback when 
	       the first range is dummy and has no PECM. In this case we must
	       activate the second range as well in order to initiate CA object from 
	       the verifier to the upper levels.
	    */
	    if (p_this->num_of_activated_range == 1) 
	    {
		/* check whether we can have another range to activate together 
		   with the one pointed by index_to_activate */
		next_index_to_activate = 
		    FindNextRangeIndexToActivate(p_this,
						 &(p_this->lowest_range_time),
						 &(p_this->highest_range_time)); 
		
		if(next_index_to_activate != INDEX_NOT_FOUND)
		{
		    /* hard coded activate the first entry in this 
		       array. we shouldn't activate more than one range at 
		       the time */
		    
		    XDEBUG_TRACE1_1("at UDPATED : going to activate range index =%d",next_index_to_activate ); 
		    
		    ms_status = RANGE_ActivateRanges( 
			p_this,
			next_index_to_activate,
			1); 
		    if(ms_status != MS_STATUS_OK)
		    {
			XDEBUG_WARN1_0("status returned from activate is not OK");
		    }
		}
		else
		{
		    XDEBUG_TRACE1_0("at UDPATED: cannot activate another range"); 
		}	
	    } /* num_of_activated_range == 1 */
	    
	    XDEBUG_TRACE1_0("no need to request more ranges or no slots");
	}
	
    }
    else
    {
	XDEBUG_ERR1_1("updated ranges failed. status=%s",
		      MS_COMMON_StatusToString(ms_status));
    }
}

/** 
 * @brief RANGE_MGR_SERVER_RangesHasBeenRefreshed called once a refresh
 *        to existing ranges is made. 
 * 
 * @param p_this     - pointer to range manager
 * @param ms_status   - status of the refresh. 
 */

PUBFUNC void RANGE_MGR_SERVER_RangesHasBeenRefreshed(
                                    RANGE_MGR_SERVER 	*p_this,
				    MS_STATUS            ms_status) 
{

    XDEBUG_DEFINE_FUNC_INFO("RANGE_MGR_SERVER_RangesHasBeenRefreshed");   
    if(ms_status == MS_STATUS_OK)
    {
	UpdateActiveRangeBoundaries(p_this) ; 
    }
    else
    {
	XDEBUG_ERR1_1("refresh ranges failed. status=%s",
		      MS_COMMON_StatusToString(ms_status));
    }
}

/*---------------------------------------------------------------------------*/

/** 
 * @brief callbacks to event manager of open/closed sessions and 
 *        on changes in the active range boundries. 
 * 
 * @param nfy_data 
 */
PRVFUNC void ReponseEvMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ReponseEvMgrCallback");
    
    CLIENT_RESPONSE_DATA    *p_response;
    
    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(CLIENT_RESPONSE_DATA)); 
   
    p_response =
	(CLIENT_RESPONSE_DATA *)nfy_data.data.nfy_requested_data.p_arg;
    MS_ASSERT((p_response->type > E_RANGE_MGR_SERVER_TYPE_INVALID)  &&
	      (p_response->type < E_RANGE_MGR_SERVER_TYPE_LAST));
    
    /* make sure that a function is registered */
    switch(p_response->type)
    {
	case E_RANGE_MGR_SERVER_OPEN_PLAYBACK:
	    MS_ASSERT(p_response->u.start_playback.open_clbk_func != XNULL);
	    XDEBUG_TRACE1_0("activate the open playback response callback... ...\n"); 
	    /* after we return to event manager and callback is called, we set the open field in range mgr server*/
	    p_response->u.start_playback.p_range_mgr_server->is_msm_range_open = XTRUE ; 
	    p_response->u.start_playback.open_clbk_func(
		p_response->p_user_data,
		p_response->ms_status);
	    break; 
	case E_RANGE_MGR_SERVER_CLOSE_PLAYBACK:
	    MS_ASSERT(p_response->u.close_playback.close_clbk_func != XNULL);
	    XDEBUG_TRACE1_0("activate the close playback response callback... ...\n"); 
	    p_response->u.close_playback.close_clbk_func(
		p_response->p_user_data , 
		p_response->ms_status);
	    break;
	case E_RANGE_MGR_SERVER_RANGE_UPDATED:
	    MS_ASSERT(RangeUpdateClbkFunc != XNULL);
	    XDEBUG_TRACE1_0("activate the update range callback... ...\n"); 
	    printRangeBounderies(&p_response->u.update_requested_range.range_boudries);
	    RangeUpdateClbkFunc (
		p_response->p_user_data , 
		p_response->u.update_requested_range.range_boudries.low , 
		p_response->u.update_requested_range.range_boudries.high);
	    break; 
	case E_RANGE_MGR_SERVER_RANGE_ERROR:
	    MS_ASSERT(RangeErrorClbkFunc != NULL);
	    XDEBUG_ERR1_1(
		"Notify error from RANGE_MGR_SERVER. ms_status=%s",
		MS_COMMON_StatusToString(p_response->u.range_error.ms_status));

	    RangeErrorClbkFunc(
		p_response->p_user_data , 
		p_response->u.range_error.ms_status);
	    break;
	case E_RANGE_MGR_SERVER_RANGE_RESETED:
	    MS_ASSERT(RangeResetedClbkFunc != NULL);
	    XDEBUG_TRACE1_0("range reseted notification from RANGE_MGR_SERVER.");

	    RangeResetedClbkFunc(
		p_response->p_user_data);

	    break; 
	case E_RANGE_MGR_SERVER_TYPE_INVALID:
	case E_RANGE_MGR_SERVER_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid response type");
	break;
    }
}

/** 
 * @brief terminate the thread. release the semaphore 
 *        and exit from main loop.
 */
PRVFUNC void HandleTermination(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTermination");
     
    /* deallocate all common resources */
    XDEBUG_TRACE1_0("RANGE MANAGER server closes due to a termination...");

    /* release thread message queue */
    MS_PORT_DestructMsgQ(RangeMgrServerMsgQHndl);    
    RangeMgrServerMsgQHndl = INVALID_ID ; 

    INITERM_ThreadIsDown("range_mgr_server");
}

/** 
 * @brief return the message type string.
 */
PRVFUNC const char* RangeMgrServerMessageTypeToString(E_RANGE_MGR_SERVER_MSG_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("RangeMgrServerMessageTypeToString");

    switch (type)
    {
	case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_INVALID:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_INVALID";
	case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_NEEDED_NOW:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_NEEDED_NOW";
	case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_WILL_BE_NEEDED:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_WILL_BE_NEEDED";
	case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_CONSUMED:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_CONSUMED";
	case E_RANGE_MGR_SERVER_MSG_TYPE_RANGES_NO_LONGER_NEEDED:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_RANGES_NO_LONGER_NEEDED";
	case E_RANGE_MGR_SERVER_MSG_TYPE_OPEN_PLAYBACK_SESSION:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_OPEN_PLAYBACK_SESSION";
	case E_RANGE_MGR_SERVER_MSG_TYPE_CLOSE_PLAYBACK_SESSION:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_CLOSE_PLAYBACK_SESSION";
	case E_RANGE_MGR_SERVER_MSG_TYPE_SET_DIRECTION:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_SET_DIRECTION";
	case     E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_PREPARED:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_PREPARED";
	case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_REFRESHED:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_REFRESHED";
	case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_UPDATED:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_UPDATED";
	case E_RANGE_MGR_SERVER_MSG_TYPE_NEW_RANGE_AVAIL:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_NEW_RANGE_AVAIL";
	case E_RANGE_MGR_SERVER_MSG_TYPE_SESSION_CLOSED:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_SESSION_CLOSED";
	case E_RANGE_MGR_SERVER_MSG_TYPE_TERMINATION:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_TERMINATION";
	case E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_LAST:
	    return "E_RANGE_MGR_SERVER_MSG_TYPE_RANGE_LAST";
    }
    
    MS_ASSERT_ZERO("Invalid MESSAGE_TYPE");
    return "Unknown request";
}


