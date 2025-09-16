/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: repeater.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef REPEATER_H
#define REPEATER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "timer.hpp"
#include "destination.hpp"
#include "ms_utils.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* fsm states */
typedef enum _REPEATER_FSM_STATE
{
    E_REPEATER_FSM_STATE_INVALID = 0,
    E_REPEATER_FSM_STATE_PASS_THROUGH,
    E_REPEATER_FSM_STATE_CYCLING,
    E_REPEATER_FSM_STATE_ENDING_CYCLE,
    E_REPEATER_FSM_STATE_SLEEPING,
    E_REPEATER_FSM_STATE_CANCELLING_READ,
    E_REPEATER_FSM_STATE_EMPTYING_BUFFER,
    E_REPEATER_FSM_STATE_LAST
} REPEATER_FSM_STATE;

#ifdef __cplusplus
namespace MSCPP
{

/* Repeater filter object */
class REPEATER_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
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
    REPEATER_FILTER(_in_ ITEM *p_item);
    ~REPEATER_FILTER();

protected:
    /* pointer to the item and the adjacent filters */
    ITEM                *m_p_item;
    MS_SRC_PUSH     	*m_p_attached_src;
    MS_DEST_PUSH    	*m_p_attached_dest;

    /* fsm state */
    REPEATER_FSM_STATE  m_state;

    /* timing variables */
    TIMER               m_timer;

    /* amount of bytes left for cycle */
    int                 m_num_bytes_to_cycle;

    /* is destination still processing data or not */
    XBOOL               m_processing_done;
    /* max rate at which the stream can be processed. */
/*     XULONG                     	 m_max_Mbps; */

private:

    /* fsm events */
    enum REPEATER_FSM_EVENT_TYPE
    {
        E_REPEATER_FSM_EVENT_TYPE_INVALID = 0,
        E_REPEATER_FSM_EVENT_TYPE_START_REPEATING,
        E_REPEATER_FSM_EVENT_TYPE_STOP_REPEATING,
        E_REPEATER_FSM_EVENT_TYPE_READ_NEEDED,
        E_REPEATER_FSM_EVENT_TYPE_DATA_WAS_READ,
        E_REPEATER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED,
        E_REPEATER_FSM_EVENT_TYPE_SLEEP_DONE,
        E_REPEATER_FSM_EVENT_TYPE_EMPTY_BUFFERS_DONE,
        E_REPEATER_FSM_EVENT_TYPE_LAST
    };

    struct REPEATER_FSM_EVENT
    {
        REPEATER_FSM_EVENT_TYPE type;
        MS_STATUS            ms_status;
        union
        {
	    const DEST_PUSH_READ_NEEDED_INFO  *p_read_needed_info;
	    const SRC_PUSH_DATA_WAS_READ_INFO *p_data_was_read_info;
        } data;
    };
    
    static XLONG RepeaterSleepTimeBetweenCycles;
    static XLONG RepeaterNumberOfBytesPerCycle;


    /* fsm funcs */
    void Fsm(
        _in_ REPEATER_FSM_EVENT event);

    void SetState(
        REPEATER_FSM_STATE new_state);

    void HandleEventStartRepeating(void);

    void HandleEventStopRepeating(void);

    void HandleEventReadNeeded(
        _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);

    void HandleEventDataWasRead(
        _in_ MS_STATUS           			 ms_status,
        _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_data_was_read_info);

    void HandleEventCancelReadNeeded(void);

    void HandleEventSleepDone(void);

    void HandleEventEmptyBuffersDone(MS_STATUS ms_status);

    /* static functions */
    static MS_STATUS LoadConfiguration(void);
    /* job handlers */
    static void HandleStopRepeatingJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);

    /* aux funcs */
    static void TimerCallback(
        _in_ TIMER_EVENT event,
        _in_ void *p_timer_owner);

    /* Printing functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *RepeaterFsmEventToString(_in_ REPEATER_FSM_EVENT_TYPE repeater_fsm_event_type);

    static const char *RepeaterFsmStateToStrings(_in_ REPEATER_FSM_STATE repeater_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};

};

#endif

#endif /* REPEATER_H */


/*  LocalWords:  PASSTHROUGH
 */
