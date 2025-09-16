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
 * @file   camm_range.h
 * @author shmor
 * @date   Wed Jul 18 16:37:07 2007
 * 
 * @brief  the state machine for a single range... 
 * 
 * 
 */



#ifndef _RANGE_H
#define _RANGE_H


#include "msm_range.h"
#include "xtvtypes.h"
#include "ms_types.h"
#include "range_mgr_server.h"


/** 
 * @brief RANGE_Create simply create semaphore and starts the
 *        thread fo the intermediate thread.
 */
PUBFUNC MS_STATUS RANGE_Init(void); 

/** 
 * @brief terminate range . destroys all semaphores and threads.
 */
PUBFUNC void RANGE_Term(void); 

/** 
 * @brief RANGE_Init zero's the data structure. 
 * 
 * @param p_this  - pointer to range manager. 
 */
PUBFUNC void RANGE_ResetAllEntries(RANGE_MGR_SERVER *p_this) ; 


/** 
 * @brief internal method to request ranges from metadata. 
 *        the method will by be synchronous. as it will be blocked
 *        by semaphore. 
 * @param p_this             - pointer to range manager
 * @param main_component_pid - pid of video (or audio, if video unavailable)
 * @param num_of_ranges_ro_request - number of ranges needed to be requested
 * @param range_start        - start range 
 * @param range_end          - end of the range .
 * @param num_requested_range- true number returned from ca_range 
 
 */
PUBFUNC MS_STATUS RANGE_RequestRanges(
                          RANGE_MGR_SERVER   	*p_this ,
			  uint16_t               main_component_pid,
			  uint16_t               index_to_start, 
			  uint16_t               num_of_ranges_ro_request,
			  MS_PACKET_NUMBER       range_start ,
			  MS_PACKET_NUMBER       range_end,
			  uint16_t 		*num_requested_range );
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
				 uint16_t             	 num_of_ranges_to_prepare);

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
		       SYSTEM_STATUS                	 sys_status) ;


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
				uint16_t            	 num_of_ranges_to_activate);
    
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
				      uint16_t           num_of_ranges_to_release) ;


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
					uint16_t		 num_of_ranges_to_refresh);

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
				      uint16_t           num_of_ranges_to_updated);



 /** 
 * @brief unactivate an already activated range. 
 * 
 * @param p_this           - pointer to range manager 
 * @param range_index      - range index . 
 * 
 * @temporal synchronous ,  immediate
 */
PUBFUNC XBOOL RANGE_DeactivateRange( RANGE_MGR_SERVER 	*p_this,
				    int		 	 range_index) ; 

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
				uint16_t            	 stream_component);

/** 
 * @brief RANGE_RangesClosed hanlde close from range manager . 
 *        here we handle from our context the response from MD of the close 
 *        request. we don't have anything to do , we immediatly notify 
 *        back to range manager of the closed session . 
 * 
 * @param p_this       - pointer to range manager. 
 * @param sys_status    - status of the close 
 */
PUBFUNC void RANGE_RangesClosed(RANGE_MGR_SERVER 	*p_this,
				SYSTEM_STATUS 	 	 sys_status);

/** 
 * @brief RANGE_OpenSession, open session against MD. 
 *        don't wait for an answer , the answer will be async.
 * 
 * @param conn_hndl  - connection handle 
 * @param p_this          - pointer to range manager. 
 */
PUBFUNC void  RANGE_OpenSession(XCONNECTION 		 conn_hndl,
				RANGE_MGR_SERVER 	*p_this);

/** 
 * @brief This method shoudl be called only once all
 *        ranges are released. 
 * @param p_this - pointer to camm range manager
 */

PUBFUNC void RANGE_CloseSession(RANGE_MGR_SERVER  	*p_this) ; 

#endif
