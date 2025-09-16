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
 * @file   range_limiter.cpp
 * @author Merav Tanami
 * @date   Sun Oct  6 10:13:15 2013
 * 
 * @brief  
 * 
 * When GET request arrives with TimeSeekRange.dlna.org header of close range, 
 * the client request implies only specific range from the content. 
 * In addition, on persistent connection, When the GET request is fulfilled 
 * (reaching end of the requested range or EOF in PVR content), MS on the GW shell 
 * wait for additional GET request on the same socket.
 *
 * The range limiter filter responsibilities:
 *  1.On every request, be updated with the new request range.
 *  2.Buffer only data that the client asked for (and not according to the buffer capacity). 
 *    After reading the requested data is completed, stalled additional Read() call.
 *  3.On new request on persistent connection, update positioner filter with the new position 
 *   and issue the stalled Read() call. 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/range_limiter.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/***************************************************************************** \
 \Include files								    
 \*****************************************************************************/

extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "graphs.h"
#include "config_mgr.h"

#include "systemconfig.h"   /* Fusion system config file. */
#ifdef SYSTEM_TYPE_FUSION
  #include "xi64_conversion.h"
#endif /* SYSTEM_TYPE_FUSION  */

} // extern "C"

#include "item.hpp"
//#include "ms_common.hpp"
#include "range_limiter.hpp"

using namespace MSCPP;

/***************************************************************************** \
\Definitions								    
\*****************************************************************************/
#define IS_OPEN_RANGE(p_range_info) (XI64Equal(&((p_range_info)->end_time), &ms_minus_one64))
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Globals loaded from config manager
\*****************************************************************************/


/*****************************************************************************\
  \Public Methods
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
MS_STATUS RANGE_LIMITER_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RANGE_LIMITER_FILTER::Init");

    XDEBUG_TRACE1_0("In");

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_CONFIGURE_RANGE_LIMITER,
				   E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER,
				   HandleConfigureRangeLimiterJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_PREPARE_RANGE_LIMITER,
				   E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER,
				   HandlePrepareRangeLimiterJob);
    return MS_STATUS_OK;
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");

    XDEBUG_TRACE1_0("In");
}

/*===========================================================================*/
MS_STATUS RANGE_LIMITER_FILTER::DeclareMemory(int num_instances)
{
    return MS_STATUS_OK;
}


/*===========================================================================*/
RANGE_LIMITER_FILTER::RANGE_LIMITER_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{

    XDEBUG_DEFINE_FUNC_INFO("RANGE_LIMITER_Construct");
    
    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER;
    m_p_attached_src = NULL;
    m_p_attached_dest = NULL;
    /* set start state */
    m_state = E_RANGE_LIMITER_FSM_STATE_INVALID;
    /* save pointer to item */
    m_p_item = p_item;
    m_quantum_size = 1;
    m_play_mode = E_PLAY_MODE_INVALID;
    memset(&m_stalled_read_info, 0, sizeof(SRC_PULL_READ_INFO));
    ResetRange();
}

/*===========================================================================*/
RANGE_LIMITER_FILTER::~RANGE_LIMITER_FILTER()
{

}

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::AttachFilter(_in_ ITEM    *p_item,
					_in_ ATTACH_FILTER_TYPE  type,
					_in_ void        *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER *p_other_filter;
    MS_SRC_PULL *p_other_src_pull;
    MS_DEST_PULL *p_other_dest_pull;

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(
		p_item,
		E_ATTACH_DEST_PULL,
		(MS_DEST_PULL*)this);
            break;
        case E_ATTACH_DEST_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(
		p_item,
		E_ATTACH_SOURCE_PULL,
		(MS_SRC_PULL*)this);
            break;
        case E_ATTACH_SOURCE_PULL:
            p_other_src_pull = (MS_SRC_PULL*)p_other;
            p_other_src_pull->AttachDest(
		p_item,
		this);
            break;
        case E_ATTACH_DEST_PULL:
            p_other_dest_pull = (MS_DEST_PULL*)p_other;
            p_other_dest_pull->AttachSource(
		p_item,
		this);
            break;
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
            break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::DetachFilter(_in_ ITEM    *p_item,
					_in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            DetachSource(p_item);
            break;
        case E_ATTACH_DEST_FILTER:
            DetachDest(p_item);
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
MS_FILTER *RANGE_LIMITER_FILTER::GetSource(_in_ ITEM       *p_item)
{
    return m_p_attached_src->SrcPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *RANGE_LIMITER_FILTER::GetDest(_in_ ITEM       *p_item)
{
    return m_p_attached_dest->DestPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::Command(_in_ CMD       *p_cmd)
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
	    MS_ASSERT_ZERO("invalid command type");
	    break;
    }

    return;
}

/*****************************************************************************\
  \SrcPull interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::AttachDest(_in_ ITEM     *p_item,
				      _in_ MS_DEST_PULL *p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;
    return;
}

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::DetachDest(_in_ ITEM   *p_item)
{
    m_p_attached_dest = 0;
    return;
}

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
				   _in_ const SRC_CMD       *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");
    RANGE_LIMITER_FSM_EVENT event;

    MS_ASSERT((p_command->tag >= E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag <= E_SRC_CMD_LAST_TAG));
    
    if (p_command->tag == E_SRC_CMD_RANGE_INFO)
    {
	event.type = E_RANGE_LIMITER_FSM_EVENT_TYPE_PERSISTENT_REQUEST_COMMAND;	
	event.data.command_data.p_range_info = &(p_command->data.range_info.range);
	Fsm(&event);
	/* we don't pass it to src */
    }
    else 
    {
	m_p_attached_src->Command(this, p_command);
    }
}


/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::QueryProp(_in_ MS_DEST_PULL      *p_caller,
				     _in_out_ SRC_PULL_QUERY    *p_query)
{
    /* pass query upstream */
    m_p_attached_src->QueryProp(this, p_query);
}

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::Read(_in_ MS_DEST_PULL  *p_caller,
				_in_ const SRC_PULL_READ_INFO *p_info)
{
    RANGE_LIMITER_FSM_EVENT event;

    event.type = E_RANGE_LIMITER_FSM_EVENT_TYPE_READ;
    event.data.read_data.p_read_info = p_info;
    Fsm(&event);
}


/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::CancelRead(_in_ MS_DEST_PULL *p_caller)
{
    RANGE_LIMITER_FSM_EVENT event;

    event.type = E_RANGE_LIMITER_FSM_EVENT_TYPE_CANCEL_READ;
    Fsm(&event);
}

/*---------------------------------------------------------------------------*/
MS_FILTER *RANGE_LIMITER_FILTER::SrcPullCast2Filter()
{
    return this;
}


/***************************************************************************** \
  \DestPull interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::AttachSource(_in_ ITEM     *p_item,
					_in_ MS_SRC_PULL *p_attached_src)
{
    m_p_attached_src = p_attached_src;
    return;
}

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::DetachSource(_in_ ITEM     *p_item)
{
    m_p_attached_src = 0;
    return;
}

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::Command(_in_ MS_SRC_PULL  *p_caller,
				   _in_ const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));
    
    if (E_DEST_CMD_SET_SPEED_TAG == p_command->tag)
    {	
	
	if (IS_SMOOTH(p_command->data.set_speed_data))
	{
	    m_play_mode = E_PLAY_MODE_SMOOTH;
	}
	else
	{
	    if (IS_FORWARD(p_command->data.set_speed_data))
	    {
		m_play_mode = E_PLAY_MODE_FORWARD_TRICK_MODE;
	    }
	    else
	    {
		m_play_mode = E_PLAY_MODE_BACKWARD_TRICK_MODE;
	    }
	}
	XDEBUG_TRACE1_1("receive speed command. set play mode to %s", PlayModeToString(m_play_mode));
    }
    m_p_attached_dest->Command(this, p_command);
}

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::QueryProp(_in_ MS_SRC_PULL       *p_caller,
				     _in_out_   DEST_QUERY  *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_MAX_SPEED:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_LAST_FILTER_POS:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_FILE_SIZE:
            MS_ASSERT_ZERO("query not expected");
            break;
	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Illegal Query in RANGE_LIMITER_FILTER");
            break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::ReadDone(
    _in_ MS_SRC_PULL              	*p_caller,
    _in_ MS_STATUS                 	 ms_status,
    _in_ const DEST_PULL_READ_DONE_INFO *p_info)
{
    RANGE_LIMITER_FSM_EVENT event;

    event.type = E_RANGE_LIMITER_FSM_EVENT_TYPE_READ_DONE;
    event.data.read_done_data.ms_status = ms_status;
    event.data.read_done_data.p_read_done_info = p_info;
    Fsm(&event);
}

/*---------------------------------------------------------------------------*/
MS_FILTER *RANGE_LIMITER_FILTER::DestPullCast2Filter()
{
    return this;
}



/*===========================================================================*/
void RANGE_LIMITER_FILTER::Fsm(_in_ RANGE_LIMITER_FSM_EVENT *p_event)
{
   XDEBUG_DEFINE_FUNC_INFO("Fsm");

    /* sanity check */
    MS_ASSERT((p_event->type > E_RANGE_LIMITER_FSM_EVENT_TYPE_INVALID) &&
	      (p_event->type < E_RANGE_LIMITER_FSM_EVENT_TYPE_LAST));
    MS_ASSERT((m_state > E_RANGE_LIMITER_FSM_STATE_INVALID) &&
	      (m_state < E_RANGE_LIMITER_FSM_STATE_LAST));

    XDEBUG_TRACE2_3("this= %#x received event %s at state %s",
		    this,
                    FsmEventToString(p_event->type),
		    FsmStateToString(m_state));

    switch(p_event->type)
    {
	case E_RANGE_LIMITER_FSM_EVENT_TYPE_READ:
	    HandleReadEvent(p_event->data.read_data.p_read_info);
	    break;
	case E_RANGE_LIMITER_FSM_EVENT_TYPE_READ_DONE:   
	    HandleReadDoneEvent(&(p_event->data.read_done_data));
	    break;
	case E_RANGE_LIMITER_FSM_EVENT_TYPE_CANCEL_READ:
	    HandleCancelReadEvent();
	    break;
	case E_RANGE_LIMITER_FSM_EVENT_TYPE_PERSISTENT_REQUEST_COMMAND:
	    HandlePersistentConnectionCommandEvent(p_event->data.command_data.p_range_info);
	    break;
	case E_RANGE_LIMITER_FSM_EVENT_TYPE_INVALID:	    
	case E_RANGE_LIMITER_FSM_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Unexpected event");
	    break;
    }
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::SetFsmState(_in_ RANGE_LIMITER_FSM_STATE new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("SetFsmState");

    XDEBUG_TRACE1_3("Changing state from %s to %s at time %d",
                    FsmStateToString(m_state),
                    FsmStateToString(new_state),
                    MS_PORT_GetTimeInMilli());
    m_state = new_state;
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::HandleReadEvent(_in_ const SRC_PULL_READ_INFO  *p_read_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadEvent");
    SRC_PULL_READ_INFO      fixed_read_info;

    switch(m_state)
    {
	case E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE:
	    switch(m_read_limit_strategy.strategy_type)
	    {
		case E_READ_LIMIT_STRATEGY_TYPE_NO_LIMIT:
		case E_READ_LIMIT_STRATEGY_TYPE_BY_TIME:
		    m_p_attached_src->Read(this, p_read_info);
		    break;
		case E_READ_LIMIT_STRATEGY_TYPE_BY_BYTES:
		    UpdateReadInfoAccordingToRemainingBytes(p_read_info, &fixed_read_info);
		    m_p_attached_src->Read(this, &fixed_read_info);
		    break;
		case E_READ_LIMIT_STRATEGY_TYPE_INVALID:
		case E_READ_LIMIT_STRATEGY_TYPE_LAST:
		    MS_ASSERT_ZERO("unexpected strategy");
		    break;
	    }
	    break;
	case E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED:
	    /* we want to buffer only requested data so ws stall read. */
	    XDEBUG_WARN1_0("receive Read after complete reading the requested data range. halt Read.");
	    SetFsmState(E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED_HALT_READ);
	    m_stalled_read_info = *p_read_info;		
	    break;
	case E_RANGE_LIMITER_FSM_STATE_PASS_THROUGH:
	    m_p_attached_src->Read(this, p_read_info);
	    break;
	case E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE:
	case E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED_HALT_READ:
	case E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE_CANCELING:
	case E_RANGE_LIMITER_FSM_STATE_INVALID:
	case E_RANGE_LIMITER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::HandleReadDoneEvent(_in_ READ_DONE_DATA *p_read_done_data)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDoneEvent");
    DEST_PULL_READ_DONE_INFO      fixed_read_done_info;
    bool                          is_read_range_completed;
    switch(m_state)
    {
        case E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE:
	    fixed_read_done_info = *p_read_done_data->p_read_done_info ; 
	    if (p_read_done_data->ms_status == MS_STATUS_OK)
	    {
		ReadStrategyProcessReadDone(p_read_done_data, &is_read_range_completed);
		if (is_read_range_completed == true)
		{
		    XDEBUG_TRACE1_0("complete reading the requested data range. set is_end_of_chunk flag to true");
		    fixed_read_done_info.header.is_end_of_chunk = XTRUE; 
		    SetFsmState(E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED);
		}
	    }
	    else
	    {
		XDEBUG_ERR1_1("read failed with status %s. forward it to dest",
			      MS_COMMON::StatusToString(p_read_done_data->ms_status));
	    }
	    m_p_attached_dest->ReadDone(this,
					p_read_done_data->ms_status,
					&fixed_read_done_info);
	    break;
	case E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE_CANCELING:
	    SetFsmState(E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE);
	    m_p_attached_dest->ReadDone(this,
                                        p_read_done_data->ms_status,
                                        p_read_done_data->p_read_done_info);
	    break;
	case E_RANGE_LIMITER_FSM_STATE_PASS_THROUGH:
	    m_p_attached_dest->ReadDone(this,
					p_read_done_data->ms_status,
					p_read_done_data->p_read_done_info);
	    break;
	case E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE:
	case E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED:
        case E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED_HALT_READ:
        case E_RANGE_LIMITER_FSM_STATE_INVALID:
        case E_RANGE_LIMITER_FSM_STATE_LAST:
            MS_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::HandleCancelReadEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadEvent");
    DEST_PULL_READ_DONE_INFO read_done_info;
    
    switch(m_state)
    {
        case E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE:
	    SetFsmState(E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE_CANCELING);
	    m_p_attached_src->CancelRead(this);
	    break;
        case E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED_HALT_READ:
	    XDEBUG_WARN1_0("receive CancelRead while waiting new request from client (halting Read)."
			    "issue ReadDone with OK status");
	    SetFsmState(E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE);
	    memset(&read_done_info, 0, sizeof(read_done_info));
	    m_p_attached_dest->ReadDone(this,
                                        MS_STATUS_OK, 
                                        &read_done_info); 
	    break;
        case E_RANGE_LIMITER_FSM_STATE_PASS_THROUGH:
	    m_p_attached_src->CancelRead(this);
            break;
	case E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED:
	case E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE_CANCELING:
        case E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE:
        case E_RANGE_LIMITER_FSM_STATE_INVALID:
        case E_RANGE_LIMITER_FSM_STATE_LAST:
            MS_ASSERT_ZERO("Event at unexpected state");
            break;
    }
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::HandlePersistentConnectionCommandEvent(_in_ const RANGE_INFO *p_range)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePersistentConnectionCommandEvent");
    MS_STATUS                   ms_status;
    RANGE_INFO                  old_range;
    RANGE_LIMITER_FSM_EVENT     event;

    if ((m_state == E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED_HALT_READ) ||
	(m_state == E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED))
    {
	XDEBUG_TRACE1_0("receive new range on persistent connection");
	
	old_range = m_range_info;
	ms_status = SetRangeAndCofigureStrategy(p_range); /* include update of m_range_info */
	if (ms_status == MS_STATUS_OK)
	{
	    /* configure positioner with new position */
	    UpdatePositionIfNeeded(&old_range, p_range);
	    
	    if (m_state == E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED_HALT_READ)
	    {
		SetFsmState(E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE);
		XDEBUG_WARN1_0("issue the stalled Read");
		event.type = E_RANGE_LIMITER_FSM_EVENT_TYPE_READ;
		event.data.read_data.p_read_info = &m_stalled_read_info;
		Fsm(&event);
	    }
	    else
	    {
		SetFsmState(E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE);
	    }
	}
	else
	{
	    /* the response to client will be on Stop operation, when closing the connection */
	    XDEBUG_ERR1_0("failed to updated range. note: the response will be sent to client on"
			  " Stop operation, when closing the connection");
	    
	    if (m_state == E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED_HALT_READ)
            {
		SetFsmState(E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE);
		XDEBUG_ERR1_0("issue ReadDone with ERROR status.");
		m_p_attached_dest->ReadDone(this,
					    MS_STATUS_ERROR,
					    (DEST_PULL_READ_DONE_INFO *)XNULL);
	    }
	    else
	    {
		SetFsmState(E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE);
	    }
	}
    }
    else
    {
	MS_ASSERT_ZERO("Event at unexpected state");
    }
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::ResetRange()
{
    memset(&m_range_info, 0, sizeof(RANGE_INFO));
    memset(&m_read_limit_strategy, 0, sizeof(READ_LIMIT_STRATEGY));
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::Configure()
{
    XDEBUG_DEFINE_FUNC_INFO("Configure");
    ITEM_VARIABLE               item_var;

    XDEBUG_TRACE3_0("IN");
    if (m_state == E_RANGE_LIMITER_FSM_STATE_INVALID)
    {
        m_p_item->GetVariable(
            E_ITEM_VAR_TYPE_IS_PERSISTENT_CONNECTION_ENABLED,
            &item_var);
	if (item_var.u.is_persistent_connection_enabled.value == true)
	{
	    SetFsmState(E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE);	    
	}
	else
	{
	    SetFsmState(E_RANGE_LIMITER_FSM_STATE_PASS_THROUGH);
	}
    }
    else
    {
        MS_ASSERT_ZERO("try to config filter at unexpected state. do nothing");
    }
    return;
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::Prepare()
{
    XDEBUG_DEFINE_FUNC_INFO("Prepare");
    ITEM_VARIABLE               item_var;
    MS_STATUS                   ms_status;
    SRC_PULL_QUERY              query;
    XDEBUG_TRACE3_0("IN");
    
    if (m_state == E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE)
    {
	query.tag = E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE;
	m_p_attached_src->QueryProp(this, &query);
	/* set src quantum size */
	m_quantum_size = query.data.quantum_data.num_bytes;
	XDEBUG_TRACE1_1("m_quantum_size = %d", m_quantum_size);
	/* update range */
        m_p_item->GetVariable(
            E_ITEM_VAR_TYPE_GET_REQUEST_RANGE_INFO,
            &item_var);
	ms_status = SetRangeAndCofigureStrategy(&item_var.u.get_request_range_info.range_info);
	if (ms_status == MS_STATUS_OK)
	{
	    SetFsmState(E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE);
	}
	else
	{
	    MS_ASSERT_ZERO("failed to updated range.");
	}
    }
    else
    {
        MS_ASSERT_ZERO("try to prepare filter at unexpected state.");
    }
    return;
}

/*===========================================================================*/
MS_STATUS RANGE_LIMITER_FILTER::SetRangeAndCofigureStrategy(_in_ const RANGE_INFO *p_range)
{
    XDEBUG_DEFINE_FUNC_INFO("SetRangeAndCofigureStrategy");
    MS_STATUS                  ms_status = MS_STATUS_OK;
    XI64                        xnum_bytes;

    ResetRange();

    m_range_info = *p_range;
    XDEBUG_TRACE1_8("range info: start_time = (%d, %d), end_time = (%d, %d)."
		    " start_packet = (%d, %d), end_packet = (%d, %d).",
		    MSUTILS::XI64Hi(&m_range_info.start_time), MSUTILS::XI64Low(&m_range_info.start_time),
		    MSUTILS::XI64Hi(&m_range_info.end_time), MSUTILS::XI64Low(&m_range_info.end_time),
		    MSUTILS::XI64Hi(&m_range_info.start_packet), MSUTILS::XI64Low(&m_range_info.start_packet),
		    MSUTILS::XI64Hi(&m_range_info.end_packet), MSUTILS::XI64Low(&m_range_info.end_packet));

    /* confiugre strategy */
    if (IS_OPEN_RANGE(&m_range_info))
    {
	m_read_limit_strategy.strategy_type = E_READ_LIMIT_STRATEGY_TYPE_NO_LIMIT;
	XDEBUG_TRACE1_0("close range was not requested. do read with no limitation");
    }
    else /* close range - read up to limit */
    {
	switch(m_play_mode)
	{
	    case E_PLAY_MODE_SMOOTH:
		/* calc num bytes in range (the amount byte needed to be read) */
		ms_status = MS_STATUS_ERROR;
		MS_XERR_AB(XI64GR(&m_range_info.end_packet,&m_range_info.start_packet));
		XI64Sub(&xnum_bytes, &m_range_info.end_packet, &m_range_info.start_packet);
		MS_XERR_AB(XI64Hi(&xnum_bytes) == 0);
		ms_status = MS_STATUS_OK;
		
		m_read_limit_strategy.strategy_type = E_READ_LIMIT_STRATEGY_TYPE_BY_BYTES;
		m_read_limit_strategy.u.num_bytes_left_to_read = MSUTILS::XI64Low(&xnum_bytes) * MPEG_PACKET_SIZE;
		XDEBUG_TRACE1_1("read up to %d bytes", m_read_limit_strategy.u.num_bytes_left_to_read);
		break;
	    case E_PLAY_MODE_FORWARD_TRICK_MODE:
	    case E_PLAY_MODE_BACKWARD_TRICK_MODE:
		m_read_limit_strategy.strategy_type = E_READ_LIMIT_STRATEGY_TYPE_BY_TIME;
		m_read_limit_strategy.u.end_time = m_range_info.end_time;
		XDEBUG_TRACE1_2("read till end time (%d, %d)", MSUTILS::XI64Hi(&m_range_info.end_time), 
				MSUTILS::XI64Low(&m_range_info.end_time));
		break ; 
	    case E_PLAY_MODE_INVALID:
	    case E_PLAY_MODE_LAST:
		MS_ASSERT_ZERO("unexpected play mode");
		break;
	}
    }
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::UpdatePositionIfNeeded(_in_ const RANGE_INFO *p_old_range, 
						  _in_ const RANGE_INFO *p_new_range)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdatePositionIfNeeded");
    SRC_CMD cmd;
    XI64 one_second;
    XI64 time_diff;
    bool should_set_position = false;

    /* old range is open range so the ranges can't be continuous */
    if (IS_OPEN_RANGE(p_old_range))
    {
	XDEBUG_TRACE1_0("the old range was opened, so the ranges can't be continuous");
	should_set_position = true;
    }
    else
    {
	XI64SetLong(&one_second, 0, 1000);
        XI64Sub(&time_diff, &(p_new_range->start_time), &(p_old_range->end_time));
	XDEBUG_TRACE1_2("time diff between ranges = (%d, %d)", MSUTILS::XI64Hi(&time_diff), 
			MSUTILS::XI64Low(&time_diff));
	if ((!XI64GE(&time_diff, &ms_zero64))||(!XI64GE(&one_second, &time_diff))) /* the ranges are not continuous */
        {
	    should_set_position = true;
	}
    }
    if (should_set_position == true)
    {
	XDEBUG_TRACE1_0("confiure positioner with new position");
	cmd.tag = E_SRC_CMD_CONFIG_INBAND_POSITION;
	cmd.data.position.start_time = p_new_range->start_time;
	cmd.data.position.start_packet = p_new_range->start_packet;
	m_p_attached_src->Command(this, &cmd);
    }
    /* else - no change in position is required. contiune reading from current position */
}


/*===========================================================================*/
void RANGE_LIMITER_FILTER::UpdateReadInfoAccordingToRemainingBytes(_in_ const SRC_PULL_READ_INFO  *p_read_info,
							      _out_ SRC_PULL_READ_INFO *p_fixed_read_info)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateReadInfoAccordingToRemainingBytes");
    unsigned int            remainder = 0;

    *p_fixed_read_info = *p_read_info;

    /* read up to num requested bytes */
    if (p_read_info->num_bytes > m_read_limit_strategy.u.num_bytes_left_to_read)
    {
	XDEBUG_TRACE1_2("num bytes to read (%d) is more than requested (%d bytes left)."
			"set p_read_info->num_bytes with left bytes", 
			p_read_info->num_bytes, m_read_limit_strategy.u.num_bytes_left_to_read);
	
	/* update num_bytes_left_to_read according to quantum size */
	remainder = m_read_limit_strategy.u.num_bytes_left_to_read % m_quantum_size;
	if (remainder != 0)
	{
	    XDEBUG_TRACE1_3("left bytes to read (%d) is not aligned to quantum size (%d). round up (add %d bytes)", 
			    m_read_limit_strategy.u.num_bytes_left_to_read, 
			    m_quantum_size, (m_quantum_size - remainder));
	    m_read_limit_strategy.u.num_bytes_left_to_read += (m_quantum_size - remainder); /* round up */
	}
	if (m_read_limit_strategy.u.num_bytes_left_to_read <= p_read_info->num_bytes)
	{
	    p_fixed_read_info->num_bytes = m_read_limit_strategy.u.num_bytes_left_to_read;
	}
	else
	{
	    XDEBUG_WARN1_0("keeping p_read_info->num_bytes as is. after rounding up left_bytes_to_read > num bytes to read. how come???");
	}
    }
}

bool RANGE_LIMITER_FILTER::IsFileDoneWithData(const DEST_CONTENT_HEADER *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO("IsFileDoneWithData");
    bool is_file_done_with_data = false;

    if(DESTINATION_HEADER_IS_FILE_DONE(*p_header))
    {
	if(p_header->packet_bytes_data > 0)
	{
	    is_file_done_with_data = true;
        }
	else
	{
	    XDEBUG_WARN1_0("EOF with no data. do NOT mark is_last_chunk = true");
	}
    }
    return is_file_done_with_data;
}

bool RANGE_LIMITER_FILTER::IsBOFWithData(const DEST_CONTENT_HEADER *p_header)
{
    return p_header->is_begin_of_file && (p_header->packet_bytes_data > 0);
}

bool RANGE_LIMITER_FILTER::IsEOFWithData(const DEST_CONTENT_HEADER *p_header)
{
    return p_header->is_end_of_file && (p_header->packet_bytes_data > 0);
}


/*===========================================================================*/
void RANGE_LIMITER_FILTER::ReadStrategyProcessReadDone(_in_ READ_DONE_DATA *p_read_done_data, 
						       _out_ bool *is_last_chunk)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadStrategyProcessReadDone");
    const DEST_CONTENT_HEADER  *p_header;    
    ITEM_VARIABLE               item_var;
    bool                        is_playing_live;
    bool                        is_growing_recording = false;

    p_header = &(p_read_done_data->p_read_done_info->header);
    /* init */
    *is_last_chunk = false;

    /* get content target type (live or playback) */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_RECORD_TARGET_INFO,
                          &item_var);
    is_playing_live = (item_var.u.record_target_info.record_target_type == E_ITEM_RECORD_TARGET_TYPE_RB);

#ifdef ENABLE_TRANSCODING
    if (is_playing_live == false)
    {
        /* Get the transcode record growing status */
        m_p_item->GetVariable(E_ITEM_VAR_TYPE_TRANSCODE_GROWING_STATUS,
                              &item_var);
        is_growing_recording = (item_var.u.transcode_growing_status.is_growing_source == E_TRANSCODE_GROWING_STATUS_GROWING);
    }
#endif

    switch(m_read_limit_strategy.strategy_type)
    {
	case E_READ_LIMIT_STRATEGY_TYPE_NO_LIMIT:
	    if ((IsFileDoneWithData(p_header) && (is_playing_live == false) && (is_growing_recording == false)) ||
		(IsBOFWithData(p_header) && ((is_playing_live == true) || (is_growing_recording == true))))
	    {
                   XDEBUG_TRACE1_0("reach end/begin of content. no more data to read");
		   *is_last_chunk = true;
	    }
	    break;

	case E_READ_LIMIT_STRATEGY_TYPE_BY_TIME:
	    if (m_play_mode == E_PLAY_MODE_FORWARD_TRICK_MODE)
	    {
		if (XI64GE(&p_header->first_packet_time_stamp, &m_read_limit_strategy.u.end_time))
		{
		    *is_last_chunk = true;
		}
	    }
	    else if (m_play_mode == E_PLAY_MODE_BACKWARD_TRICK_MODE)
	    {
		if (XI64GE(&m_read_limit_strategy.u.end_time, &p_header->first_packet_time_stamp))
		{
		    *is_last_chunk = true;
		}
		else
		{
		    if ((p_header->is_begin_of_file == true) && 
			(is_playing_live == true))
		    {
			XDEBUG_WARN1_0("got BOF when playing request was not completed. assuming the file was trimmed!");
		    }
		}
	    }
	    else
	    {
		MS_ASSERT_ZERO("unexpected play mode with read limit strategy");
	    }
            /* check if we reach edge before complete request */
            if ((*is_last_chunk == false) && (IsFileDoneWithData(p_header)))
            {
                XDEBUG_WARN1_5("reaching edge while request was not completed. play mode - %s , request end_time (%d, %d),"
			       " last chunk packet time (%d, %d)",
                               PlayModeToString(m_play_mode), 
			       MSUTILS::XI64Hi(&m_range_info.end_time), MSUTILS::XI64Low(&m_range_info.end_time),
			       MSUTILS::XI64Hi(&p_header->first_packet_time_stamp),
			       MSUTILS::XI64Low(&p_header->first_packet_time_stamp));

		*is_last_chunk = true;
            }
	    break;

	case E_READ_LIMIT_STRATEGY_TYPE_BY_BYTES:
	    MS_ASSERT(m_read_limit_strategy.u.num_bytes_left_to_read >=
		      p_header->packet_bytes_data);
	    /* subtract the read size. note that we don't take into account the garbage before/after */
	    m_read_limit_strategy.u.num_bytes_left_to_read -= p_header->packet_bytes_data;
	    if (m_read_limit_strategy.u.num_bytes_left_to_read == 0)
	    {
		*is_last_chunk = true;
	    }
	    /* check if we reach edge before complete request */
	    if ((*is_last_chunk == false) && (IsFileDoneWithData(p_header)))
	    {
		XDEBUG_WARN1_1("reaching edge while request was not completed. left bytes to read %d",
			       m_read_limit_strategy.u.num_bytes_left_to_read);
		*is_last_chunk = true;
	    }
	    break;
	case E_READ_LIMIT_STRATEGY_TYPE_INVALID:
	case E_READ_LIMIT_STRATEGY_TYPE_LAST:
	    MS_ASSERT_ZERO("unexpected strategy");
	    break;
    }

    /* if we got BOF */
    if (p_header->is_begin_of_file == true)
    {	
	/* if playing forward */
	if(m_play_mode != E_PLAY_MODE_BACKWARD_TRICK_MODE)
	{
	    /* if we play live contant (RB) */
	    if (is_playing_live == true)
	    {
		/* return error on header to trigger MSSI */
		MS_ASSERT_ZERO("RB content - reaching bof while playing forward. assuming the file was trimmed");
		MS_ASSERT_ZERO("Changing the status to MS_STATUS_FILE_READ_ERROR to trigger MSSI (As in disk error)");
		p_read_done_data->ms_status = MS_STATUS_FILE_READ_ERROR;
	    }
	    else
	    {
		MS_ASSERT_ZERO("PVR content - reaching bof while playing forward. unexpected!!");
	    }	    
	}	
    }    	
}

/*===========================================================================*/
void RANGE_LIMITER_FILTER::HandleConfigureRangeLimiterJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation,
    _in_ void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleConfigureRangeLimiterJob");
    RANGE_LIMITER_FILTER *p_range_limiter = (RANGE_LIMITER_FILTER*)p_user_data;
    MS_ASSERT(job_id == MS_JOB_ID_CONFIGURE_RANGE_LIMITER);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    
	    p_range_limiter->Configure();
	    p_range_limiter->m_p_item->JobDone(
		MS_JOB_ID_CONFIGURE_RANGE_LIMITER,
		MS_STATUS_OK);
	    break;

	case E_JOB_OPERATION_UNDO:
	    MS_ASSERT_ZERO("MS_JOB_ID_CONFIGURE_RANGE_LIMITER does not need to undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void RANGE_LIMITER_FILTER::HandlePrepareRangeLimiterJob(
    _in_ uint32_t        job_id,
    _in_ JOB_OPERATION   operation,
    _in_ void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareRangeLimiterJob");
    RANGE_LIMITER_FILTER *p_range_limiter = (RANGE_LIMITER_FILTER*)p_user_data;
    MS_ASSERT(job_id == MS_JOB_ID_PREPARE_RANGE_LIMITER);
    MS_ASSERT(p_range_limiter->m_state != E_RANGE_LIMITER_FSM_STATE_INVALID);
    
    switch (operation)
    {
        case E_JOB_OPERATION_DO:
	    if (p_range_limiter->m_state != E_RANGE_LIMITER_FSM_STATE_PASS_THROUGH)
            {
		p_range_limiter->Prepare();
	    }/* else - ignore */
	    
	    p_range_limiter->m_p_item->JobDone(
                MS_JOB_ID_PREPARE_RANGE_LIMITER,
                MS_STATUS_OK);
            break;

        case E_JOB_OPERATION_UNDO:
	    if (p_range_limiter->m_state != E_RANGE_LIMITER_FSM_STATE_PASS_THROUGH) 
	    {
		p_range_limiter->SetFsmState(E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE);
	    }/* else - ignore */
	    
	    p_range_limiter->m_p_item->JobUndone(MS_JOB_ID_PREPARE_RANGE_LIMITER);
	    break;
        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *RANGE_LIMITER_FILTER::FsmEventToString(
    _in_ RANGE_LIMITER_FSM_EVENT_TYPE range_limiter_fsm_event_type)
/*!<
  \Description: returns a string representation of a RANGE_LIMITER_FSM_EVENT_TYPE
  \Parameters:
  \- RANGE_LIMITER_FSM_EVENT_type : a RANGE_LIMITER_FSM_EVENT_TYPE
  \Returns: a string matching the RANGE_LIMITER_FSM_EVENT_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FsmEventToString");
    
    switch(range_limiter_fsm_event_type)
    {
	case E_RANGE_LIMITER_FSM_EVENT_TYPE_INVALID:
	    return "E_RANGE_LIMITER_FSM_EVENT_TYPE_INVALID";
	case E_RANGE_LIMITER_FSM_EVENT_TYPE_READ:
	    return "E_RANGE_LIMITER_FSM_EVENT_TYPE_READ";
	case E_RANGE_LIMITER_FSM_EVENT_TYPE_READ_DONE:
	    return "E_RANGE_LIMITER_FSM_EVENT_TYPE_READ_DONE";
        case E_RANGE_LIMITER_FSM_EVENT_TYPE_CANCEL_READ:
            return "E_RANGE_LIMITER_FSM_EVENT_TYPE_CANCEL_READ";
        case E_RANGE_LIMITER_FSM_EVENT_TYPE_PERSISTENT_REQUEST_COMMAND:
            return "E_RANGE_LIMITER_FSM_EVENT_TYPE_PERSISTENT_REQUEST_COMMAND";
        case E_RANGE_LIMITER_FSM_EVENT_TYPE_LAST:
            return "E_RANGE_LIMITER_FSM_EVENT_TYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid RANGE_LIMITER_FSM_EVENT_TYPE to print");
    return "Illegal RANGE_LIMITER_FSM_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *RANGE_LIMITER_FILTER::FsmStateToString(
    _in_ RANGE_LIMITER_FSM_STATE range_limiter_fsm_state)
/*!<
  \Description: returns a string representation of a RANGE_LIMITER_FSM_STATE
  \Parameters:
  \- range_limiter_fsm_state : a RANGE_LIMITER_FSM_STATE
  \Returns: a string matching the range_limiter_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FsmStateToString");
    switch(range_limiter_fsm_state)
    {
	case E_RANGE_LIMITER_FSM_STATE_INVALID:
	    return "E_RANGE_LIMITER_FSM_STATE_INVALID";
	case E_RANGE_LIMITER_FSM_STATE_PASS_THROUGH:
	    return "E_RANGE_LIMITER_FSM_STATE_PASS_THROUGH";
        case E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE:
            return "E_RANGE_LIMITER_FSM_STATE_WAIT_RANGE";
	case E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE:
	    return "E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE";
	case E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED:
	    return "E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED";
	case E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED_HALT_READ:
	    return "E_RANGE_LIMITER_FSM_STATE_READ_RANGE_COMPLETED_HALT_READ";
	case E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE_CANCELING:
            return "E_RANGE_LIMITER_FSM_STATE_READ_WITHIN_RANGE_CANCELING";
	case E_RANGE_LIMITER_FSM_STATE_LAST:
            return "E_RANGE_LIMITER_FSM_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid RANGE_LIMITER_FSM_STATE to print");
    return "Illegal RANGE_LIMITER_FSM_STATE";
}

const char *RANGE_LIMITER_FILTER::PlayModeToString(
    _in_ PLAY_MODE play_mode)
/*!<
  \Description: returns a string representation of a PLAY_MODE
  \Parameters:
  \- play_mode : a PLAY_MODE
  \Returns: a string matching the play_mode
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PlayModeToString");
    switch(play_mode)
    {
        case E_PLAY_MODE_INVALID:
	    return "E_PLAY_MODE_INVALID";
	case E_PLAY_MODE_SMOOTH:
	    return "E_PLAY_MODE_SMOOTH";
	case E_PLAY_MODE_FORWARD_TRICK_MODE:
            return "E_PLAY_MODE_FORWARD_TRICK_MODE";
	case E_PLAY_MODE_BACKWARD_TRICK_MODE:
	    return "E_PLAY_MODE_BACKWARD_TRICK_MODE";
	case E_PLAY_MODE_LAST:
	    return "E_PLAY_MODE_LAST";
    }

    MS_ASSERT_ZERO("Invalid PLAY_MODE to print");
    return "Illegal PLAY_MODE";
}


#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/** @} end addtogroup range_limiter
 */











