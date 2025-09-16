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

/** @addtogroup range_limiter range_limiter
 * @{
 */
/**
 * 
 * @file   range_limiter.hpp
 * @author Merav Tanami
 * @date   Sun Oct  6 11:17:30 2013
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/range_limiter.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

#ifndef RANGE_LIMITER_FILTER_HPP
#define RANGE_LIMITER_FILTER_HPP

/***************************************************************************** \
 \Include files								    
 \*****************************************************************************/

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

#include "mdi_server.h"
#ifdef __cplusplus
}
#endif /* __cplusplus */

/* project include files */
#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"

/***************************************************************************** \
\Definitions								    
\*****************************************************************************/


/***************************************************************************** \
\ range_limiter filter object
\*****************************************************************************/
#ifdef __cplusplus

namespace MSCPP
{

class RANGE_LIMITER_FILTER : public MS_FILTER, public MS_SRC_PULL, public MS_DEST_PULL
{
public:
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type,
			      _in_ void                 *p_other);
    virtual void DetachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type);
    virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);
    virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);
    virtual void Command(_in_ CMD          *p_cmd);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PULL >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         *p_item,
			    _in_ MS_DEST_PULL *p_dest);
    
    virtual void DetachDest(_in_ ITEM        *p_item);

    virtual void Command(_in_ MS_DEST_PULL   *p_caller,
			 _in_ const SRC_CMD        *p_command);
    
    virtual void QueryProp(
        _in_     MS_DEST_PULL       *p_caller,
        _in_out_ SRC_PULL_QUERY     *p_query);
    
    virtual void Read(_in_ MS_DEST_PULL             *p_caller,
		      _in_ const SRC_PULL_READ_INFO *p_info);
    
    virtual void CancelRead(
        _in_ MS_DEST_PULL *p_caller);
    
    virtual MS_FILTER *SrcPullCast2Filter();
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PULL >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(
        _in_ ITEM           *p_item,
        _in_ MS_SRC_PULL    *p_src);
    
    virtual void DetachSource(
        _in_ ITEM           *p_item);
    
    virtual void Command(
        _in_ MS_SRC_PULL    *p_caller,
        _in_ const DEST_CMD *p_command);
    
    virtual void ReadDone (
        _in_ MS_SRC_PULL                    *p_caller,
        _in_ MS_STATUS                       ms_status,
        _in_ const DEST_PULL_READ_DONE_INFO *p_info);
    
    virtual void QueryProp(   _in_ MS_SRC_PULL              *p_caller,
			      _in_out_   DEST_QUERY        *p_query);
    
    virtual MS_FILTER *DestPullCast2Filter(); 
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    
    RANGE_LIMITER_FILTER(_in_ ITEM          *p_item);
    virtual ~RANGE_LIMITER_FILTER();

protected:

    /* range_limiter state machine states */
    enum RANGE_LIMITER_FSM_STATE
    {
 	E_RANGE_LIMITER_FSM_STATE_INVALID = 0,
	E_RANGE_LIMITER_FSM_STATE_PASS_THROUGH,
	E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE,
	E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE,
	E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE_HALT_READ,
	E_RANGE_LIMITER_FSM_STATE_CANCELING_READ_WITHIN_RANGE,
	E_RANGE_LIMITER_FSM_STATE_LAST
    };
    
    /* range_limiter events */
    enum RANGE_LIMITER_FSM_EVENT_TYPE
    {
	E_RANGE_LIMITER_FSM_EVENT_TYPE_INVALID = 0,
	E_RANGE_LIMITER_FSM_EVENT_TYPE_READ,
	E_RANGE_LIMITER_FSM_EVENT_TYPE_READ_DONE,
	E_RANGE_LIMITER_FSM_EVENT_TYPE_CANCEL_READ,
	E_RANGE_LIMITER_FSM_EVENT_TYPE_PERSISTENT_REQUEST_COMMAND,
	E_RANGE_LIMITER_FSM_EVENT_TYPE_LAST
    };

    enum PLAY_MODE
    {
	E_PLAY_MODE_INVALID = 0,
	E_PLAY_MODE_SMOOTH,
	E_PLAY_MODE_FORWARD_TRICK_MODE,
	E_PLAY_MODE_BACKWARD_TRICK_MODE,
	E_PLAY_MODE_LAST
    };

    enum READ_LIMIT_STRATEGY_TYPE
    {
	E_READ_LIMIT_STRATEGY_TYPE_INVALID = 0,
	E_READ_LIMIT_STRATEGY_TYPE_BY_BYTES,
	E_READ_LIMIT_STRATEGY_TYPE_BY_TIME,
	E_READ_LIMIT_STRATEGY_TYPE_NO_LIMIT,
	E_READ_LIMIT_STRATEGY_TYPE_LAST
    };

    struct READ_LIMIT_STRATEGY
    {
	READ_LIMIT_STRATEGY_TYPE strategy_type;
	union
	{
	    /* 
	       the amount bytes that still need to be read and send. 
	       This will be used to limit the amount of bytes we read up to requested range. 
	       For example, if BufferPump issued a call for 100 bytes, but we need only 30 bytes 
	       to complete the range request, we will issue a call for only 30.
	       in case close range was not requested - this var will be set with infinity.
	    */
	    XULONG                      num_bytes_left_to_read; /* for STRATEGY_TYPE_BY_BYTES */
	    XI64                        end_time; /* for STRATEGY_TYPE_BY_TIME */
	}u;
    };
    
    struct READ_DATA
    {
	const SRC_PULL_READ_INFO  *p_read_info;
    };

    struct READ_DONE_DATA
    {
        MS_STATUS                            ms_status;
        const DEST_PULL_READ_DONE_INFO      *p_read_done_info;
    };

    struct PERSISTENT_REQUEST_COMMAND_DATA
    {
	const RANGE_INFO      *p_range_info;
    };

    struct RANGE_LIMITER_FSM_EVENT
    {
	RANGE_LIMITER_FSM_EVENT_TYPE type;
	union {
	    READ_DATA 			read_data;
	    READ_DONE_DATA 		read_done_data;
	    PERSISTENT_REQUEST_COMMAND_DATA  command_data;
	}data;
    } ;

    /* state machine functions */
    void Fsm(_in_ RANGE_LIMITER_FSM_EVENT *p_event);
    void SetFsmState(_in_ RANGE_LIMITER_FSM_STATE state);

    /* state machine handlers */

    /** 
     * @brief insure we read up to m_num_bytes_left_to_read.
     * @pre 
     * @param p_read_info 
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    void HandleReadEvent(_in_ const SRC_PULL_READ_INFO  *p_read_info);
    /** 
     * @brief subtract read size from m_num_bytes_left_to_read. 
     *        if we complete reading the requested data, set is_end_of_chunk flag to true.
     * @pre 
     * @param p_read_done_data 
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    void HandleReadDoneEvent(_in_ READ_DONE_DATA *p_read_done_data);
    /** 
     * @brief if we're halting Read, issue ReadDone. else, pass CancelRead to src. 
     * @pre 
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    void HandleCancelReadEvent();
    /** 
     * @brief handle new request that arrives on persistent connection:
     *        1. update range_limiter members according to the new range.
     *        2. if the new and the old ranges are not continuous, configure positioner
     *        with new position.
     * @pre 
     * @param p_range 
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    void HandlePersistentConnectionCommandEvent(_in_ const RANGE_INFO *p_range);	    
    
    /** 
     * @brief set range_limiter members according to the new requested range.
     *        and decide on the read strategy.
     * @pre 
     * @param p_range 
     * @return 
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    MS_STATUS SetRangeAndCofigureStrategy(_in_ const RANGE_INFO *p_range);
    /** 
     * @brief when new request arrives on persistent connection, check whether the 
     *        new and the old ranges are continuous.
     *        if the ranges are continuous, no position change is required.
     *        if not, configure positioner with new position via command.
     * @pre 
     * @param p_old_range 
     * @param p_new_range 
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    void UpdatePositionIfNeeded(_in_ const RANGE_INFO *p_old_range,
				_in_ const RANGE_INFO *p_new_range);
    /** 
     * @brief if left bytes to read is less than what Requsted in read operation,
     *        update read info with left bytes
     * @pre 
     * 
     * @param p_read_info 
     * @param p_fixed_read_info 
     * 
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    void UpdateReadInfoAccordingToLeftBytes(_in_ const SRC_PULL_READ_INFO  *p_read_info,
					    _out_ SRC_PULL_READ_INFO *p_fixed_read_info);

    void ReadStrategyProcessReadDone(_in_ READ_DONE_DATA *p_read_done_data, 
				     _out_ bool *is_last_chunk);

    bool IsFileDoneWithData(const DEST_CONTENT_HEADER *p_header);
   
    void ResetRange();
    void Configure();
    void Prepare();

    /* static function */

    /** 
     * @brief if persistent connection supported, wait for new range (DLNA project). 
     *        else, set range_limiter to pass through mode (UPC/Cogeco project).
     * @pre 
     * @param job_id 
     * @param operation 
     * @param p_user_data 
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    static void HandleConfigureRangeLimiterJob(
	_in_ uint32_t        job_id,
	_in_ JOB_OPERATION   operation,
	_in_ void           *p_user_data);

    /** 
     * @brief update range_limiter members according to the new requested range
     * @pre 
     * @param job_id 
     * @param operation 
     * @param p_user_data 
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    static void HandlePrepareRangeLimiterJob(
        _in_ uint32_t        job_id,
        _in_ JOB_OPERATION   operation,
        _in_ void           *p_user_data);
    
    /* Printing functions */
    /* printing functions are not compiled in non_debug version */
    static const char *FsmEventToString(_in_ RANGE_LIMITER_FSM_EVENT_TYPE range_limiter_fsm_event_type);
    static const char *FsmStateToString(_in_ RANGE_LIMITER_FSM_STATE range_limiter_fsm_state);
    static const char *PlayModeToString(_in_ PLAY_MODE play_mode);

    /* Pointers to item, source and destination */
    ITEM                        *m_p_item;
    MS_SRC_PULL                 *m_p_attached_src;
    MS_DEST_PULL                *m_p_attached_dest;
    RANGE_LIMITER_FSM_STATE     m_state;
    bool                        m_is_playing_from_rb;
    unsigned int                m_quantum_size;
    PLAY_MODE                   m_play_mode;
    READ_LIMIT_STRATEGY         m_read_limit_strategy; 
    bool                        m_is_read_range_completed;
    /* holds the requested range time and packet */
    RANGE_INFO                  m_range_info; 
    /* 
       the amount bytes that still need to be read and send. 
       This will be used to limit the amount of bytes we read up to requested range. 
       For example, if BufferPump issued a call for 100 bytes, but we need only 30 bytes 
       to complete the range request, we will issue a call for only 30.
       in case close range was not requested - this var will be set with infinity.
   */
    XULONG                      m_num_bytes_left_to_read; 
    /* 
       holds the stalled Read() operation. 
       After streaming the requested data is completed, we stall additional Read(). 
       After new request on persistent connection arrives and new range is set, 
       we'll issue the stalled Read(). 
    */
    SRC_PULL_READ_INFO          m_stalled_read_info;
private:

};
};
#endif /* __cplusplus */
#endif /* RANGE_LIMITER_FILTER_HPP */


/** @} end addtogroup range_limiter
 */


