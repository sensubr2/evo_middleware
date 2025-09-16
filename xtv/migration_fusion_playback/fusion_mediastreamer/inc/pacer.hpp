/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: pacer.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef PACER_H
#define PACER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

/* system include files */

/* project include files */
#include "ms_utils.hpp"
#include "ms_types.h"
#ifdef __cplusplus
}
#endif

#include "timer.hpp"
#include "destination.hpp"
#include "hfifo.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* fsm states */
typedef enum _PACER_FSM_STATE
{
    E_PACER_FSM_STATE_INVALID = 100,
    E_PACER_FSM_STATE_STOPPED,
    E_PACER_FSM_STATE_WAITING_READ_NEEDED,
    E_PACER_FSM_STATE_WAITING_DATA_WAS_READ,
    E_PACER_FSM_STATE_WAITING_PROCESSING_DONE,
    E_PACER_FSM_STATE_SLEEPING,
    E_PACER_FSM_STATE_PAUSING,
    E_PACER_FSM_STATE_PASS_THROUGH,
    E_PACER_FSM_STATE_LAST
} PACER_FSM_STATE;


namespace MSCPP
{

/* Pacer filter object */
class PACER_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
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
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         *p_item,
    					_in_ MS_DEST_PUSH *p_dest);
    virtual void DetachDest(_in_ ITEM        *p_item);
    virtual MS_FILTER *SrcPushCast2Filter();
    virtual void Command(_in_ MS_DEST_PUSH *p_caller,
    			     _in_ const SRC_CMD      *p_command);
    virtual void QueryProp(_in_ MS_DEST_PUSH       *p_caller,
    			       _in_out_  SRC_PUSH_QUERY     *p_query);
    virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
    				  _in_ XULONG       num_bytes);
    virtual void DataWasRead(
        _in_ MS_DEST_PUSH                		*p_caller,
        _in_ MS_STATUS                  		 ms_status,
        _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);
    virtual void EmptyBuffersDone(
        _in_ MS_DEST_PUSH   *p_caller,
        _in_ MS_STATUS       ms_status);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(
        _in_ ITEM         *p_item,
        _in_ MS_SRC_PUSH  *p_src);
    virtual void DetachSource(
        _in_ ITEM         *p_item);
    virtual MS_FILTER *DestPushCast2Filter();
    virtual void Command(
        _in_ MS_SRC_PUSH  *p_caller,
        _in_ const DEST_CMD     *p_command);
    virtual void QueryProp(
        _in_ MS_SRC_PUSH       *p_caller,
        _in_ DEST_QUERY        *p_query);
    virtual void ReadNeeded(
        _in_ MS_SRC_PUSH                *p_caller,
        _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
    virtual void EmptyBuffers(
        _in_ MS_SRC_PUSH   *p_caller);
    virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    PACER_FILTER(_in_ ITEM *p_item);
    ~PACER_FILTER();

protected:
    /* pointer to the item and the adjacent filters */
    ITEM                       	 *m_p_item;
    MS_SRC_PUSH     	       	 *m_p_attached_src;
    MS_DEST_PUSH    	       	 *m_p_attached_dest;

    /* fsm state */
    PACER_FSM_STATE            	 m_state;

    /* timing variables */
    XULONG                     	 m_local_start_time;
    XULONG                     	 m_stream_start_time;
    TIMER                      	 m_timer;

    /* i-frame timing variables */
    XULONG                       m_num_i_frames_processed;
    XULONG                       m_offset_in_frame;
    XULONG                       m_current_frame_length;

    /* keeps the time stamp of the last packet pushed */
    XULONG                       m_last_packet_time_stamp;

    /* max rate at which the stream can be processed. */
    XULONG                     	 m_max_Mbps;

    /* max lag in miliseconds, above which the pacer will reset */
    XULONG                     	 m_max_lag_in_miliseconds;
    XBOOL                      	 m_allow_reset;

    /*
       the size of content (not including garbage) in bytes
       that the pacer will push each time - this value is defined
       by the destination via SetThreshold
    */
    XULONG                       m_unit_size;

    DEST_PUSH_READ_NEEDED_INFO   m_current_read_needed;

    XULONG                       m_total_bytes_in_current_chunk;
    /*Just to count the remaining , (if processing_done is not accurate..*/
    XULONG                       m_bytes_left_to_read ;

    /* current speed */
    DEST_CMD_SET_SPEED_DATA      m_current_speed_cmd;
private:

    typedef enum
    {
        E_PACING_STATUS_INVALID,
        E_PACING_STATUS_AHEAD_OF_TIME,
        E_PACING_STATUS_LAGGING,
        E_PACING_STATUS_LAGGING_DROPPING_CONTENT,
        E_PACING_STATUS_LAGGING_RESETING_CLOCK,
        E_PACING_STATUS_STOPPED,
        E_PACING_STATUS_LAST
    } PACING_STATUS;

    /* fsm events */
    typedef enum _PACER_FSM_EVENT_TYPE
    {
        E_PACER_FSM_EVENT_TYPE_INVALID = 150,
        E_PACER_FSM_EVENT_TYPE_READ_NEEDED,
        E_PACER_FSM_EVENT_TYPE_DATA_WAS_READ,
        E_PACER_FSM_EVENT_TYPE_SLEEP_DONE,
        E_PACER_FSM_EVENT_TYPE_SET_SPEED,
        E_PACER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED,
        E_PACER_FSM_EVENT_TYPE_CANCEL_PACING,
        E_PACER_FSM_EVENT_TYPE_LAST
    } PACER_FSM_EVENT_TYPE;

    typedef struct _PACER_FSM_EVENT
    {
        PACER_FSM_EVENT_TYPE type;
        MS_STATUS            ms_status;
        union
        {
    		const DEST_PUSH_READ_NEEDED_INFO  *p_read_needed_info;
    		const SRC_PUSH_DATA_WAS_READ_INFO *p_data_was_read_info;
    		const DEST_CMD                    *p_set_speed_cmd;
        }data;
    } PACER_FSM_EVENT;

    /* fsm funcs */
    void Fsm(
        _in_ PACER_FSM_EVENT event);

    void SetState(
        PACER_FSM_STATE new_state);

    void HandleEventReadNeeded(
        _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);

    void HandleEventDataWasRead(
        _in_ MS_STATUS           			 ms_status,
        _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_data_was_read_info);

    void HandleEventSleepDone();

    void HandleEventSetSpeed(
        _in_ const DEST_CMD *p_set_speed_cmd);

    void HandleEventCancelReadNeeded();

    void HandleEventCalcelPacing();

    /* aux funcs */
    void ResumePacing();

    void ResetPacing(
        _in_ XBOOL keep_history);

    XULONG GetNextPacketTime();

    int GetStreamTimeDiff();

    int GetCurrentTimeDiff();

    int GetExpectedTimeDiff();

    int GetSleepTime(
        _out_ PACING_STATUS *p_status);

    void PrepareNextUnit();

    void PushUnit();

    static void TimerCallback(
        _in_ TIMER_EVENT event,
        _in_ void *p_timer_owner);

#if 0
    statc void HandleRemovePacingJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);
    void CancelPacingMechanism();
#endif

    /* Printing functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *PacerFsmEventToString(_in_ PACER_FSM_EVENT_TYPE pacer_fsm_event_type);

    static const char *PacerFsmStateToStrings(_in_ PACER_FSM_STATE pacer_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};

};
#endif /* PACER_H */

