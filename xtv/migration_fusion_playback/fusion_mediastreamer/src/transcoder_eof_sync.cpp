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

/** @addtogroup transcode_eof_sync transcode_eof_sync
 * @{
 */
/**
 * 
 * @file   transcode_eof_sync.cpp
 * @author Shali Mor
 * @date   Tue Apr  9 18:27:52 2013
 * 
 * @brief   see .hpp file. 
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/transcoder_eof_sync.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

/*****************************************************************************\
\Include files
\*****************************************************************************/

/* system include files */
#include <string.h>
#include <stddef.h>

extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "ms_utils.hpp" /* for MSUTILS_HeaderToString and xi64 constants */
#include "ms_types.h"
}
#include "item.hpp"
#include "graphs.h"
extern "C" {
#include "config_mgr.h"
} // extern "C"

#include "transcoder_eof_sync.hpp"

using namespace MSCPP;
/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define TRANSCODE_EOF_DEBUG "TRANSCODE_EOF_DEBUG "
#define REMAINING_CHUNK_SIZE 188*50 /* TBD for code review...  : move to config file ? */

/*****************************************************************************\
\Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_TRANSCODER_EOF_SYNC_FILE_ID, "TRANSCODER_EOF_SYNC");

/*****************************************************************************\
\Variables
\*****************************************************************************/


/*****************************************************************************\
\Functions bodies
\*****************************************************************************/


/*===========================================================================*/
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TRANSCODER_EOF_SYNC_Init");

    XDEBUG_TRACE1_0("");


    return LoadConfiguration();
}

/*===========================================================================*/
void TRANSCODER_EOF_SYNC_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TRANSCODER_EOF_SYNC_Term");
    XDEBUG_TRACE1_0("TRANSCODER_EOF_SYNC terminates ");
}

/*===========================================================================*/
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
TRANSCODER_EOF_SYNC_FILTER::TRANSCODER_EOF_SYNC_FILTER(_in_ ITEM              	*p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("TRANSCODER_EOF_SYNC_Construct");

    XDEBUG_TRACE3_1("IN this= %p\n", this);

    m_type = E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC;
             
    /* save pointer to item */
    m_p_item = p_item;
     
    m_cached_pending_bytes 		     = 0; 
    m_read_needed_counter_after_eof_received = 0 ; 
    m_recommended_num_bytes_to_cach 	     = REMAINING_CHUNK_SIZE;
    
    m_stalled_last_chunk.is_set = false;

    /* construct the needed timer */
    m_monitor_next_read_needed_timer.Construct(
	MonitorNextReadNeededTimerTick,
	this);
    m_start_timer_tick = 0;

    m_fsm_state =  E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN;
}

  /*===========================================================================*/
TRANSCODER_EOF_SYNC_FILTER::~TRANSCODER_EOF_SYNC_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("TRANSCODER_EOF_SYNC_Destruct");

    XDEBUG_TRACE3_1("this= %p\n", this);

    /* destruct the timers (if needed, cancel them first) */
    if (m_monitor_next_read_needed_timer.IsSet())
    {
	m_monitor_next_read_needed_timer.Cancel();
    }
    m_monitor_next_read_needed_timer.~TIMER();

    m_fsm_state =  E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN;
    return;
}


/**************************   PRIVATE FUNCS       ****************************/


/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::AttachFilter(_in_ ITEM        *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void                *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_DEST_PUSH *p_other_dest_push;
    MS_SRC_PUSH *p_other_src_push;

    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
		    E_ATTACH_SOURCE_PUSH,
		    (MS_SRC_PUSH*)this);
	    break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(p_item,
		    this);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
		    E_ATTACH_DEST_PUSH,
		    (MS_DEST_PUSH*)this);
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MS_SRC_PUSH*)p_other;
	    p_other_src_push->AttachDest(p_item,
		    this);
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
	    break;
    }
    return;
}


/*===========================================================================*/
void TRANSCODER_EOF_SYNC_FILTER::DetachFilter(_in_ ITEM                *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    DetachDest(p_item);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    DetachSource(p_item);
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid detach filter type");
	    break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
MS_FILTER *TRANSCODER_EOF_SYNC_FILTER::GetSource(_in_ ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *TRANSCODER_EOF_SYNC_FILTER::GetDest   (ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetDest"); 

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item); 
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
	      (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
	case E_CMD_TYPE_SOURCE:
	    Command(NULL, &p_cmd->data.src_cmd);
	    break;
	case E_CMD_TYPE_DEST:
	    Command(NULL, &p_cmd->data.dest_cmd);
	    break;
	case E_CMD_TYPE_INVALID:
	case E_CMD_TYPE_LAST:
	    MS_ASSERT_ZERO("unknown command type");
	    break;
    }
    return;
}


/*****************************************************************************\
\SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::AttachDest(_in_ ITEM         *p_item,
				   _in_ MS_DEST_PUSH *p_attached_dest)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushAttachDest");

    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x, "
		    "p_attached_dest= 0x%x\n", this, p_item,
		    p_attached_dest);

    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::DetachDest(_in_ ITEM          *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_2("IN p_src_push = 0x%x, p_item = 0x%x\n", p_src_push,
		    p_item);

    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *TRANSCODER_EOF_SYNC_FILTER::SrcPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::Command(_in_ MS_DEST_PUSH   *p_caller,
				_in_ const SRC_CMD  *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");

    XDEBUG_TRACE3_3("IN this = 0x%x, p_caller = 0x%x, "
		    "p_command->tag = %d\n",
		    this, p_caller, p_command->tag);


    MS_ASSERT((p_command->tag >= E_SRC_CMD_UNDEF_TAG) && 
	      (p_command->tag <= E_SRC_CMD_LAST_TAG));
    
    switch (p_command->tag)
    {	    
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    
	    /* need the cashed bytes to be in quantun of dest read data 
	       as the src filter knows this size also and may send only data in this quantum also */
	    m_recommended_num_bytes_to_cach = (REMAINING_CHUNK_SIZE - 
					       (REMAINING_CHUNK_SIZE % p_command->data.read_requirements_info.quantum_size_bytes));  	
	    break;
	    
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	    XDEBUG_ERR1_1("Invalid command in Remux/Transcoder %d", p_command->tag);
	    MS_ASSERT_ZERO("Invalid command in Remux/Transcoder");
	    break;
	    
	    /*TBD: what to do with the rest commands?*/
	default:
	    break;
    }

    /* all commands are passed on to source */
    m_p_attached_src->Command(this, p_command);


    return;
}


/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::QueryProp(_in_ MS_DEST_PUSH    *p_caller,
				  _in_ SRC_PUSH_QUERY  *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
            /* passing on to source */
	    m_p_attached_src->QueryProp(this, p_query);
	    break;


	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
        /* Invalid query */
	    MS_ASSERT_ZERO("Invalid query in TRANSCODER_EOF_SYNC");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				     _in_ XULONG       num_bytes)
{
    /* pass on to source */
    m_p_attached_src->SetThreshold(this, num_bytes);
    return;
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief DataWasRead method should check whether EOF notification was sent before. 
 *        If EOF notification was already received, we set timer for monitoring next NextRead.
 *
 * @param p_caller  'next' logical filter. 
 * @param ms_status  status of the data. 
 * @param p_info  data information 
 * 
 * @temporal synchronous, immediate
 */
void TRANSCODER_EOF_SYNC_FILTER::DataWasRead(
    _in_ MS_DEST_PUSH                      *p_caller,
    _in_ MS_STATUS                          ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDataWasRead");
    TRANSCODER_EOF_SYNC_FSM_EVENT event;

    XDEBUG_TRACE3_0("");
    
    XDEBUG_TRACE2_3("IN this = %p, p_item = %p, status = %s",
		    this,
		    m_p_item,
		    MS_COMMON::StatusToString(ms_status));

    event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_WAS_READ;
    event.data.dwr_data.ms_status = ms_status;
    event.data.dwr_data.p_info = p_info;
    Fsm(event);
}


/*****************************************************************************\
\DestPush interface implementation
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::AttachSource(_in_ ITEM           *p_item,
				     _in_ MS_SRC_PUSH    *p_attached_src)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x,"
		    " p_attached_src= 0x%x\n", this, p_item,
		    p_attached_src);

    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::DetachSource(_in_ ITEM            *p_item)
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *TRANSCODER_EOF_SYNC_FILTER::DestPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::Command(_in_  MS_SRC_PUSH      *p_caller,
                                         _in_  const DEST_CMD   *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");
    
    TRANSCODER_EOF_SYNC_FILTER::TRANSCODER_EOF_SYNC_FSM_EVENT  event;
    
    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {

	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
                if (p_command->data.edge_of_file_info.eof == true)
                {
                        if (p_command->data.edge_of_file_info.reset_previous_state == false)
                        {
                                /* EOF has been seen for the first time. */
                                XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "EOF command received (eof=1, reset=0)");
                                event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD;
                        }
                        else
                        {
                                /* EOF has been seen multiple times; restart EOF detection. */
                                XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "EOF command received (eof=1, reset=1)");
                                event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_RESTART_EOF_DETECTION;
                        }
                }
                else
                {
                        if (p_command->data.edge_of_file_info.reset_previous_state == true)
                        {
                                /* Stop EOF detection. */
                                XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "EOF command received (eof=0, reset=1)");
                                event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_STOP_EOF_DETECTION;
                        }
                        else
                        {
                                /* Nothing to do. */
                                MS_ASSERT_ZERO("Unsupported EOF command received (eof=0, reset=0)"); 
                        }                
                }        
                Fsm(event);
                break;
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_SET_SPEED_TAG:
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_STEP_IFRAME:
	case E_DEST_CMD_STREAMING_MODE:
	    MS_ASSERT_ZERO("Not supported");
	    break;
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	    MS_ASSERT_ZERO("Unexpected Command");
	    break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::QueryProp(_in_ MS_SRC_PUSH    *p_caller,
			       _in_ DEST_QUERY     *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("QueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

     /* pass on to destination */
    m_p_attached_dest->QueryProp(this, p_query);
    return;
}


/*---------------------------------------------------------------------------*/
/** 
 * @brief ReadNeeded method should check whether EOF notification was sent before.
 *        If EOF notification was already received, we cancel the timer for monitoring next NextRead.
 *        in addition, there is special handling in case SRC_REACHED_EOF, see HandleReadNeededAfterSrcReachedEof.
 *
 * @param p_caller  src filter . 
 * @param p_info    read needed information. 
 * 
 * @temporal synchronous, immediate 
 */

void TRANSCODER_EOF_SYNC_FILTER::ReadNeeded(
    _in_ MS_SRC_PUSH                      *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadNeeded");

    TRANSCODER_EOF_SYNC_FSM_EVENT event;
    MS_STATUS ms_status;

    XDEBUG_TRACE2_3("IN this = %p, p_item = %p,p_info->header = %s",
		    this,
		    m_p_item,
		    MSUTILS::HeaderToString(&p_info->header));

    event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_READ_NEEDED;
    event.data.rn_data.p_info = p_info;
    ms_status = Fsm(event);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* send data was read with error status */
	m_p_attached_src->DataWasRead(this,
				      ms_status,
				      (SRC_PUSH_DATA_WAS_READ_INFO*)XNULL);
    }

}

/**
 * @brief notification from item that src injection stopped.
 *        we'll start EOF detection and eventually send EOF notification.
 *        see details in HandleSrcInjectionStoppedEvent.
 *
 * @temporal synchronous,immediate
 */
void TRANSCODER_EOF_SYNC_FILTER::DataInjectionStopped()
{
    TRANSCODER_EOF_SYNC_FSM_EVENT event;
    
    event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_SRC_INJECTION_STOPPED;
    Fsm(event);
}

/**
 * @brief notification from item that a growing source has stopped growing.
 *
 * @temporal synchronous,immediate
 */
void TRANSCODER_EOF_SYNC_FILTER::GrowingSourceStoppedGrowing()
{
    TRANSCODER_EOF_SYNC_FSM_EVENT event;
    
    event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_GROWING_SOURCE_STOPPED_GROWING;
    Fsm(event);
}

/** 
 * @brief set the new state for this object 
 * 
 * @param new_state 
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
void TRANSCODER_EOF_SYNC_FILTER::FsmSetState(_in_ TRANSCODER_EOF_SYNC_FSM_STATE new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("FsmSetState");

    XDEBUG_TRACE2_2(TRANSCODE_EOF_DEBUG  "Changing state in FSM from %s to %s",
                    FsmStateToString(m_fsm_state),
                    FsmStateToString(new_state));
    m_fsm_state = new_state;

}

/** 
 * @brief Fsm for the transcoder eof sync filter. 
 * 
 * @param event input for the fsm. 
 * 
 * @return status 
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::Fsm(_in_ TRANSCODER_EOF_SYNC_FSM_EVENT event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE2_2(TRANSCODE_EOF_DEBUG "IN this= %#x received event %s", this,
                    FsmEventToString(event.type));

    switch (event.type)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_READ_NEEDED: 
            ms_status = HandleReadNeededEvent(event.data.rn_data.p_info); 
            break; 
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_WAS_READ: 
            ms_status = HandleDataWasReadEvent(event.data.dwr_data.ms_status,
					       event.data.dwr_data.p_info); 
            break;
	case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD: 
            ms_status = HandleEOFCommandEvent(); 
            break; 
	case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_SRC_INJECTION_STOPPED:
            ms_status = HandleSrcInjectionStoppedEvent();
            break;
	case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_STOP_EOF_DETECTION:
	    ms_status = HandleStopEOFDetectionEvent();
	    break;
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_RESTART_EOF_DETECTION:
            ms_status = HandleRestartEOFDetectionEvent();
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_GROWING_SOURCE_STOPPED_GROWING:
            ms_status = HandleGrowingSourceStoppedGrowing();
            break;
	case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_INVALID: 
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_LAST: 
            MS_ASSERT_ZERO("Unknown event in FSM");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
    }; 
            

XDEBUG_EXIT_POINT:
    return ms_status;
}

/** 
 * @brief  Hanlde the read needed event 
 * 
 * @param p_read_needed_info read needed structure. 
 * 
 * @return status of operation . 
 * 
 * @temporal synchronous, immediate
 */

MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleReadNeededEvent(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededEvent");

    MS_STATUS ms_status = MS_STATUS_OK;
    switch (m_fsm_state)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN:
	    FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR);
            m_p_attached_dest->ReadNeeded(this, p_read_needed_info);
            break; 
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED:
	    /* cancel timer */
	    CancelMonitorNextReadNeededTimer();
	    m_p_attached_dest->ReadNeeded(this, p_read_needed_info);
	    break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN:
	    ms_status = HandleReadNeededAfterSrcReachedEof(p_read_needed_info);
            break; 
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST: 
            XDEBUG_ASSERT_ZERO("Received data after EOF already issued. "); 
            break; 
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR:
	    XDEBUG_ASSERT_ZERO("Received RN while waiting DWR");
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID: 
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST: 
            XDEBUG_ASSERT_ZERO("Recieved invalid state"); 
            break; 
    }
    return ms_status; 
}

/** 
 * @brief  Hanlde the data was read event 
 * 
 * @param ms_status_dwr data was read status  
 * @param p_data_was_read_info data was read structure. 
 * 
 * @return  status of operation.
 * 
 * @temporal synchronous, immediate 
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleDataWasReadEvent(
    _in_ MS_STATUS                           ms_status_dwr,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO   *p_data_was_read_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDataWasReadEvent");
    MS_STATUS ms_status = MS_STATUS_OK;

    switch (m_fsm_state)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR:
	    FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN);
	    m_p_attached_src->DataWasRead(this,
                                          ms_status_dwr,
                                          p_data_was_read_info);
	    break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED:
	    SetMonitorNextReadNeededTimer();
	    m_p_attached_src->DataWasRead(this,
                                          ms_status_dwr,
                                          p_data_was_read_info);
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR:
	    SetMonitorNextReadNeededTimer();
            FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN);
	    m_p_attached_src->DataWasRead(this,
                                          ms_status_dwr,
                                          p_data_was_read_info);
            break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST:
	    m_p_attached_src->DataWasRead(this,
                                          ms_status_dwr,
                                          p_data_was_read_info);
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN:
	    XDEBUG_ASSERT_ZERO("Recieved DWR while waiting RN");
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID: 
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST: 
            XDEBUG_ASSERT_ZERO("Recieved invalid state"); 
            break; 
    }
    return ms_status; 
}

/** 
 * @brief EOF command received from display-chunk.
 *        we assumes that at the time we got the command there is still data to read from OUTPUT_BUFFER.
 *        we'll start EOF detection and eventually send EOF notification to destination via DEST_CONTENT_HEADER.
 * 
 * @return status of the operation. 
 * 
 * @temporal synchronous, immediate 
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleEOFCommandEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEOFCommandEvent");
    MS_STATUS ms_status = MS_STATUS_OK;

    switch (m_fsm_state)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR:
	    ms_status = StartEofDetection(E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR);    
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN:
	    ms_status = StartEofDetection(E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN);    
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED:
	    XDEBUG_WARN1_0(TRANSCODE_EOF_DEBUG "DataInjectionStopped notification already arrived. Ignoring.");
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR:
	    XDEBUG_ERR1_0(TRANSCODE_EOF_DEBUG "EOF command already arrived. Ignoring.");
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST:
            XDEBUG_ERR1_0(TRANSCODE_EOF_DEBUG "EOF already sent to dest. Ignoring.");
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID: 
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST: 
            XDEBUG_ASSERT_ZERO("Recieved invalid state"); 
            break; 
    }
    return ms_status; 
}

/**
 * @brief data injection stopped notification arrived from item.
 *        there is posibility that at the time we got the notification there is no data to read from OUTPUT_BUFFER.
 *        we'll start EOF detection and eventually send EOF notification to destination via COMMAND (as we dont necessarily
 *        have data for sending it via DEST_CONTENT_HEADER), and inform dest it should send the client the next position
 *        after the last sent chunk. In addition, will send notification to item.
 * 
 * @return status of the operation. 
 * 
 * @temporal synchronous, immediate 
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleSrcInjectionStoppedEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSrcInjectionStoppedEvent");
    MS_STATUS ms_status = MS_STATUS_OK;

    switch (m_fsm_state)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR:
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN:
	    ms_status = StartEofDetection(E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED);
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED:
	    XDEBUG_ERR1_0(TRANSCODE_EOF_DEBUG "DataInjectionStopped notification already arrived. Ignoring.");
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR:
	    XDEBUG_ERR1_0(TRANSCODE_EOF_DEBUG "EOF command already arrived. move to SRC_INJECTION_STOPPED state.");
	    FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED);
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST:
            XDEBUG_ERR1_0(TRANSCODE_EOF_DEBUG "EOF already sent to dest. Ignoring.");
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID: 
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST: 
            XDEBUG_ASSERT_ZERO("Recieved invalid state"); 
            break; 
    }
    return ms_status; 
}

/** @brief A growing source has stopped growing. If EOF had been detected earlier send the last stalled chunk. */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleGrowingSourceStoppedGrowing()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGrowingSourceStoppedGrowing");
    MS_STATUS ms_status = MS_STATUS_OK;

    switch (m_fsm_state)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR:
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN:
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR:
	    /* Nothing to do */
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN:
            if (m_stalled_last_chunk.is_set == true)
            {
                XDEBUG_TRACE1_0("Growing source stopped growing when last chunk was stalled; send it to NETDEST with EOF bit set");
	        FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST);
                SendStalledLastChunk(XTRUE);
            }
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST:
            XDEBUG_ASSERT_ZERO("Growing source stopped growing after EOF sent to DEST!!!");
	    break;
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID: 
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST: 
            XDEBUG_ASSERT_ZERO("Recieved invalid state"); 
            break; 
    }
    return ms_status; 
}

/** 
 * @brief EOF command recieved from transcoder filter with RESET flag. reset state to pass-through mode. 
 * 
 * @return status of the operation. 
 * 
 * @temporal synchronous, immediate 
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleStopEOFDetectionEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStopEOFDetectionEvent");

    XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "STOP EOF DETECTION command received");
	
    /* also reset some flags */
    m_read_needed_counter_after_eof_received = 0 ; 
    m_cached_pending_bytes = 0; 

    /* check if timer is set and cancel it.  */
    if (m_monitor_next_read_needed_timer.IsSet())
    {
	m_monitor_next_read_needed_timer.Cancel();
	XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "TIMER_Cancel to m_monitor_next_read_needed_timer because RESET received");
    }

    if (m_fsm_state == E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN)
    {        
        if (m_stalled_last_chunk.is_set)
        {
                /* Is there was a stalled RN, propagate it */
                FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR);                
                SendStalledLastChunk(XFALSE);
        }
        else
        {
                FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN);
        }
    }
    else if (m_fsm_state == E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR)
    {
        FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR);
    }
    else
    {
        FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN);
    }
    
    return MS_STATUS_OK; 
}

/** 
 * @brief EOF command with RESET and EOF flags received. Should restart EOF detection and stay in the same state.
 * 
 * @return status of the operation. 
 * 
 * @temporal synchronous, immediate 
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleRestartEOFDetectionEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRestartEOFDetectionEvent");
	
	XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "RESTART EOF DETECTION received");
    
    MS_ASSERT((m_fsm_state == E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN) ||
              (m_fsm_state == E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR));
    
    /* Reset EOF detection flags. */
    m_read_needed_counter_after_eof_received = 0 ; 
    m_cached_pending_bytes = 0; 

    /* check if timer is set and cancel it.  */
    if (m_monitor_next_read_needed_timer.IsSet())
    {
	m_monitor_next_read_needed_timer.Cancel();
	XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "TIMER_Cancel to m_monitor_next_read_needed_timer because RESET received");
    }
    
    if (m_fsm_state == E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN)
    {
        if (m_stalled_last_chunk.is_set)
        {
                /* If there was a stalled RN, propagate it */
                FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR);                
                SendStalledLastChunk(XFALSE);
        }
        else
        {
                SetMonitorNextReadNeededTimer();
        }
    }      

    return MS_STATUS_OK; 
}

/**
 * @brief start EOF detection.
 *        we'll set a timer to monitor the next ReadNeed call and move to a new state.
 *
 * @param new_state - the new state to move to
 *
 * @return MS_STATUS_OK
 *
 * @temporal synchronous, immediate
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::StartEofDetection(
    _in_ TRANSCODER_EOF_SYNC_FSM_STATE new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("StartEofDetection");
    TRANSCODER_EOF_SYNC_FSM_STATE prev_state;

    /*sanity check */
    MS_ASSERT((m_fsm_state == E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR)
	      || (m_fsm_state == E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN));
    
    XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Start detecting EOF");
    prev_state = m_fsm_state;
    FsmSetState(new_state);
    m_read_needed_counter_after_eof_received = 0;
    m_cached_pending_bytes = 0;
    
    if (prev_state == E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN)
    {
	SetMonitorNextReadNeededTimer();
    }
    /* else - we'll start timer on the follow DWR */

    return MS_STATUS_OK; 
}

/**
 * @brief set m_monitor_next_read_needed_timer.
 */
void TRANSCODER_EOF_SYNC_FILTER::SetMonitorNextReadNeededTimer()
{
    XDEBUG_DEFINE_FUNC_INFO("SetMonitorNextReadNeededTimer");
        
    /* we'll start counting from this time to monitor the next time we get ReadNeeded event. */
    m_start_timer_tick = MS_PORT_GetTimeInMilli();
    
    XDEBUG_TRACE1_1(TRANSCODE_EOF_DEBUG "Setting timer to %d seconds " , EOF_DEFAULT_TIMEOUT); 
    /* set the timer */
    if (XTRUE == m_monitor_next_read_needed_timer.IsSet())
    {
	MS_ASSERT_ZERO(TRANSCODE_EOF_DEBUG "timer is not expected to be already set!");
    }
    else
    {
	/*set the timer to EOF_DEFAULT_TIMEOUT defined in .hpp file. */
	m_monitor_next_read_needed_timer.Set(EOF_DEFAULT_TIMEOUT);
    }
}

/**
 * @brief cancel m_monitor_next_read_needed_timer.
 */
void TRANSCODER_EOF_SYNC_FILTER::CancelMonitorNextReadNeededTimer()
{
    XDEBUG_DEFINE_FUNC_INFO("CancelMonitorNextReadNeededTimer");

    XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Cancel timer");
        
    if (XTRUE == m_monitor_next_read_needed_timer.IsSet())
    {
	m_monitor_next_read_needed_timer.Cancel();
    }
    else
    {
	MS_ASSERT_ZERO(TRANSCODE_EOF_DEBUG "timer is not expected to be already cancel!");
    }
}

/** 
 * @brief handle RN after EOF command arrived:
 *         1. cancel RN monitor timer.   
 *         2. In the first RN, we set the anchor for the amount of data required to be consequtive.
 *         3. on all RN, we check whether this is the last chunk so EOF notification can be issue to dest.
 *            the method to detect EOF:
 *            1. if RN size is > anchor, issue RN while subtracting the anchor size.
 *            2. if RN size = anchor, start counting and issue back DWR 0.
 *               when the counter reaches MAX_EOF_COUNTER, issue RN with set EOF flag in DEST_CONTENT_HEADER. 
 *
 * @pre SRC_REACHED_EOF notification was already issued. 
 * 
 * @param p_info Read needed information
 * 
 * @return status 
 * 
 * @temporal synchronous, immediate
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleReadNeededAfterSrcReachedEof(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededAfterSrcReachedEof");

    XDEBUG_TRACE1_2(TRANSCODE_EOF_DEBUG "header pointer = %p  header=%s",
		    &p_info->header, MSUTILS::HeaderToString(&p_info->header));
    
    /* sanity check */
    MS_ASSERT(m_fsm_state == E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN);
    
    if (m_stalled_last_chunk.is_set == true)
    {
        XDEBUG_ERR1_0("RN received after last chunk has been stalled");
    }
    else
    {
        SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
        DEST_PUSH_READ_NEEDED_INFO  read_needed_info; 
        XULONG 		        split_point;
    
        /* cancel timer */
        CancelMonitorNextReadNeededTimer();         
    
        /* on first RN after EOF command - we set the ancor for the amount of data required to be consequtive */
        if (m_cached_pending_bytes == 0)
        {
        	/* This is probably the common case. RN after EOF notification will be reduced. */
        	if( ((unsigned int) m_recommended_num_bytes_to_cach) < DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header))
        	{
        	    /*from this point , we'll compare the received RN data with this m_cached_pending_bytes */
        	    m_cached_pending_bytes = m_recommended_num_bytes_to_cach;
        	}
        	else /*good also for the case where it is equal*/
        	{
        	    XDEBUG_TRACE1_2(TRANSCODE_EOF_DEBUG "First RN after EOF command. RN size (%d) is"
        			    " smaller than recommended bytes to cach (%d)",
        			    DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header),
        			    m_recommended_num_bytes_to_cach);
        	    m_cached_pending_bytes =  DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header);
        	}
        }
    
        if(DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header) == m_cached_pending_bytes)
        {
            if(m_read_needed_counter_after_eof_received == MAX_EOF_COUNTER)
            {
                    bool is_growing_source = false;
#ifdef ENABLE_TRANSCODING
                    ITEM_VARIABLE item_var;
                    /* Get the transcode record growing status */
                    m_p_item->GetVariable(E_ITEM_VAR_TYPE_TRANSCODE_GROWING_STATUS,
                                            &item_var);
                    is_growing_source = (item_var.u.transcode_growing_status.is_growing_source == E_TRANSCODE_GROWING_STATUS_GROWING);
#endif        
                    if (is_growing_source == true)
                    {
                            /* Stall the RN until the source stops growing or new data arrives (in which case
                               a SRC_REACHED_EDGE_OF_FILE(eof=0, reset=1) command will be sent from display_chunk) */
                            XDEBUG_WARN1_0(TRANSCODE_EOF_DEBUG "EOF detected for growing source, stall RN");
                            m_stalled_last_chunk.is_set = true;
                            m_stalled_last_chunk.header = p_info->header;
                    }
                    else
                    {
                            DEST_PUSH_READ_NEEDED_INFO info; 
                            info.header = p_info->header;
                            
                            XDEBUG_WARN1_0(TRANSCODE_EOF_DEBUG "complete reading the remaining data in OUTPUT_BUFFER."
                                            " setting EOF flag in DEST_CONTENT_HEADER");
                            FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST);
                            info.header.is_end_of_file = XTRUE;	     
                            /*Since we moved to a state where data should not be received we can zero our counter. */
                            m_read_needed_counter_after_eof_received = 0 ; 
                            m_p_attached_dest->ReadNeeded(this, &info);
                    }            
            }
            else
            {
                /* it seems that amount is the same for this check. issue DWR for the entire current chunk. */
                m_read_needed_counter_after_eof_received++ ; 
                XDEBUG_TRACE1_1(TRANSCODE_EOF_DEBUG" Increase eof buffer level counter, current num : %d",
                                m_read_needed_counter_after_eof_received); 
                
                /* send DataWasRead and wait for the next ReadNeeded */
                data_was_read_info.bytes_read = 0;  
                data_was_read_info.processing_done = XTRUE;
	        
	        SetMonitorNextReadNeededTimer();
                m_p_attached_src->DataWasRead(this,
                                              MS_STATUS_OK,
                                              &data_was_read_info);
	    }
        }
        else 
        {
            /* header differs from the previous saved */
            XDEBUG_TRACE1_2(TRANSCODE_EOF_DEBUG " RN issued when EOF command recieved with length :%d , cached = %d",
                            DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header), m_cached_pending_bytes); 
            /*at this state , it must be that the RN data is bigger than the cached. */
            MS_ASSERT(m_cached_pending_bytes < DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header)); 
        
            /*reset the counter. start counting from the begining . */
            m_read_needed_counter_after_eof_received = 0 ; 
            /*This should be a bit complex. we need to split the header to the remaining of teh cache value. */
            split_point = p_info->header.packet_bytes_data - m_cached_pending_bytes; 
        
	    MSUTILS::SplitHeader(&p_info->header,
                                 188, /*GetAtomicUnitSize()*/
                                 split_point,
                                 &read_needed_info.header, 
                                 NULL);
        
            XDEBUG_TRACE1_1(TRANSCODE_EOF_DEBUG "new header generated : header=%s",
                             MSUTILS::HeaderToString(&read_needed_info. header));
        
            FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR);
	    m_p_attached_dest->ReadNeeded(this, &read_needed_info); 
            
        }    
    }
        
    return MS_STATUS_OK;
}

/**
 * @brief timer's timeout function. 
 *        if we got here it means that for EOF_DEFAULT_TIMEOUT ms, ReadNeed was not issue.
 *        this can imply one of two options:
 *        1. there is no more data in OUTPUT_BUFFER.
 *        2. there is data but something went wrong.   
 *        This case will be handled according to the current state, 
 *        which indicate whether we expect option 1 or 2. 
 * @param event event causing timer to be called
 * @param p_timer_owner pointer to transcoder_eof_sync filter.
 *
 * @temporal synchronous, immediate
 */
void TRANSCODER_EOF_SYNC_FILTER::MonitorNextReadNeededTimerTick(_in_ TIMER_EVENT event,
                                                               _in_ void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MonitorNextReadNeededTimerTick"); 
    TRANSCODER_EOF_SYNC_FILTER        *p_transcoder_eof_sync = (TRANSCODER_EOF_SYNC_FILTER*)p_timer_owner;
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    XULONG time_elapsed =
	MS_PORT_GetTimeInMilli() - p_transcoder_eof_sync->m_start_timer_tick;
#endif 
    
    if (event == E_TIMER_EVENT_TICKED)
    { 
	switch (p_transcoder_eof_sync->m_fsm_state)
	{
	    case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED:
		XDEBUG_WARN1_1(TRANSCODE_EOF_DEBUG "SRC_INJECTION_STOPPED and RN didn't arrived for %d ms."
			       " assuming we complete sending the remaining data in OUTPUT_BUFFER to dest",
			       time_elapsed);
		p_transcoder_eof_sync->SendEofCommandToDestAndNotifyItem();
		break;		
	    case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN:
		XDEBUG_ERR1_1("-MS_WATCHDOG-TRANSCODE- SRC_REACHED_EOF and RN still not arrived (time_elapsed = %d ms)."
			      " assuming there is still data in OUTPUT_BUFFER", time_elapsed);
		XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "set timer again");
		/* set the timer again, so we can identify if we got it just a bit late */
		p_transcoder_eof_sync->m_monitor_next_read_needed_timer.Set(EOF_DEFAULT_TIMEOUT);
		break;
	    case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST:
	    case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR:
	    case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN:
            case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR:
		XDEBUG_ASSERT_ZERO("Recieved unexpected state");
		break;
	    case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID: 
	    case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST: 
		XDEBUG_ASSERT_ZERO("Recieved invalid state"); 
		break; 
	}
    }
    else
    {
        MS_ASSERT("TIMER event , but not timer ticked.. ");
    }
    return;	
}

/**
 * @brief sending EOF command to destination and notify item. called in case of SRC_INJECTION_STOPPED.
 */
void TRANSCODER_EOF_SYNC_FILTER::SendEofCommandToDestAndNotifyItem()
{
    XDEBUG_DEFINE_FUNC_INFO("SendEofCommandToDestAndNotifyItem");
    DEST_CMD src_eof_cmd;
    ITEM_EVENT item_event;

    FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST);

    XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "send SRC_EDGE_OF_FILE command to dest");
    src_eof_cmd.tag = E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE;
    src_eof_cmd.data.edge_of_file_info.reset_previous_state = false; /* reset-after-eof is not relevant here */
    src_eof_cmd.data.edge_of_file_info.eof = true;
    src_eof_cmd.data.edge_of_file_info.should_dest_sent_next_position = true;
    m_p_attached_dest->Command(this, &src_eof_cmd);
    
    /* raise event to item */   
    XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "notify item");
    item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
    m_p_item->RaiseEvent(&item_event);
}

/** @brief send the last stalled chunk set when EOF has been detected for a growing source.
  *
  * @param is_eof should we set the EOF bit in the header before sending it.
  */
void TRANSCODER_EOF_SYNC_FILTER::SendStalledLastChunk(_in_ XBOOL is_eof)
{
        XDEBUG_DEFINE_FUNC_INFO("SendStalledLastChunk");
        
        XDEBUG_TRACE1_1(TRANSCODE_EOF_DEBUG "send last stalled chunk, EOF = %d", is_eof == XTRUE ? 1 : 0);
        
        DEST_PUSH_READ_NEEDED_INFO info; 
        
        MS_ASSERT(m_stalled_last_chunk.is_set);
        MS_ASSERT(m_p_attached_dest);
        
        m_stalled_last_chunk.is_set = false;
        info.header = m_stalled_last_chunk.header;
        info.header.is_end_of_file = is_eof;
        
        m_p_attached_dest->ReadNeeded(this, &info);
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("CancelReadNeeded");

    XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Cancel was called, abort all activity"); 

    /* TBD for code review : make sure it is handled correctly in 'next' filters. 
       we expect DWR to return with the total amount sent.
       Note that at this point the m_monitor_next_read_needed_timer is not set. 
    */
    
    FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR); 
    m_p_attached_dest->CancelReadNeeded(this);
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushEmptyBuffers");
    XDEBUG_TRACE3_0("");

    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}


/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<< other functions >>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::LoadConfiguration(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "no need to load config informaiton yet. "); 

    return MS_STATUS_OK;
}

/*===========================================================================*/


/*---------------------------------------------------------------------------*/
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/*---------------------------------------------------------------------------*/
/** 
 * @brief returns a string representation of TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE
 * 
 * @param fsm_event a TRANSCODER_EOF_SYNC_EVENT_TYPE
 * 
 * @return a string matching teh transcoder_eof_sync event
 * 
 * @temporal synchronous, immediate

 */
const char *TRANSCODER_EOF_SYNC_FILTER::FsmEventToString(_in_ TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE fsm_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FsmEventToString");

    switch(fsm_event)
    {

        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_INVALID : 
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_INVALID"; 
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_READ_NEEDED:
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_READ_NEEDED";
	case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_WAS_READ:
	    return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_WAS_READ";
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD:
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD";
	case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_STOP_EOF_DETECTION:
	    return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_STOP_EOF_DETECTION";
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_RESTART_EOF_DETECTION:
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_RESTART_EOF_DETECTION";
	case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_SRC_INJECTION_STOPPED:
	    return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_SRC_INJECTION_STOPPED";
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_GROWING_SOURCE_STOPPED_GROWING:
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_GROWING_SOURCE_STOPPED_GROWING";
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_LAST: 
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_LAST"; 
    }

    MS_ASSERT_ZERO("Invalid TRANSCODER_FSM_EVENT_TYPE to print");
    return "Illegal TRANSCODER_FSM_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
/** 
 * @brief returns a string representation of a TRANSCODER_EOF_SYNC_FSM_STATE
 * 
 * @param fsm_state 
 * 
 * @return a string matching the transcoder_eof_sync fsm state. 
 * 
 * @temporal synchronous, immediate
 */

const char *TRANSCODER_EOF_SYNC_FILTER::FsmStateToString(_in_ TRANSCODER_EOF_SYNC_FSM_STATE fsm_state)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FsmStateToString");

    switch(fsm_state)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID:
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID"; 
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN:
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_RN";
	case E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR:
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_WAITING_DWR";
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED:
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_INJECTION_STOPPED"; 
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN: 
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_RN";
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR: 
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_SRC_REACHED_EOF_WAITING_DWR";
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST: 
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT_TO_DEST"; 
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST: 
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST";
     }
    
    MS_ASSERT_ZERO("Invalid TRANSCODER_EOF_SYNC_FSM_STATE to print");
    return "Illegal TRANSCODER_EOF_SYNC_FSM_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
