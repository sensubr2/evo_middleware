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

/** @addtogroup pull_pacer pull_pacer
 * @{
 */
/**
 *
 * @file   pull_pacer.c
 * @author Amiel Fisher
 * @date   Sun Jan 31 14:35:07 2010
 *
 * @brief
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/pull_pacer.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */
#include <string.h> /* for memset */
#include <stddef.h> /* for offsetof */


extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "config_mgr.h"
#include "ms_types.h"
} // extern "C"
#include "ms_utils.hpp"
#include "item.hpp"
#include "pull_pacer.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PULL_PACER_FILE_ID, "PULL_PACER");

XULONG 	PULL_PACER_FILTER::BitPacingIntervalMilli;
XULONG 	PULL_PACER_FILTER::BitPacingAllowedBytesInInterval;

XBOOL 	PULL_PACER_FILTER::IsPacerEnabledForPDL;
XBOOL 	PULL_PACER_FILTER::IsPacerEnabledForTransferToNet;
XULONG 	PULL_PACER_FILTER::PacerMinSleepThresholdMilli;


/* all PULL_PACER_FILTER methods implementation....*/
/*===========================================================================*/
/* Ctor implementation.... 
 @todo , try to make the constructor very small. move other constructs
 to some other call as the constructor can't return value. 
 if for example BIT_PACER_Construct failed , we will not know.. ; The logic to decide if pacing if enabled for this chain can be done from a job at prepare time. */
PULL_PACER_FILTER::PULL_PACER_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_PACER_FILTER::Ctor");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);
	MS_XCON_TYPE this_xcon_type = p_item->GetXconType();
	
    /* init super classes */
    m_type = E_MS_FILTER_TYPE_PULL_PACER;

    m_num_items = 0;


    m_p_item = p_item;

    m_is_pacing_started = XFALSE ; 

    m_reading_fsm_state = E_PULL_PACER_READING_ST_IDLE;

	/* pacer is enabled if it's a PDL chain with pacing enabled in the cfg file or if it's a transfer chain with pacing enabled in the cfg file. */
	m_is_pacer_enabled = XBOOLIFY(((MS_XCON_TYPE_FILE_TRANSFER == this_xcon_type) && (IsPacerEnabledForPDL == XTRUE)) || 
								  ((MS_XCON_TYPE_TRANSFER_TO_NET == this_xcon_type) && (IsPacerEnabledForTransferToNet == XTRUE)));
	
    if(m_is_pacer_enabled == XTRUE)
    {
	/* construct the bit_pacer object */
	/* @todo: forbidden to have "BIT_PACER"  in the filter
	   as in the future we can use speed pacer object also */
	m_bit_pacer.Construct(
	    BitPacingIntervalMilli,
	    (BitPacingAllowedBytesInInterval*8), /*converting to bits*/
	    ResumeStreamingClbk,
	    (void*)this,
	    PacerMinSleepThresholdMilli);

	/*activating the pacer object*/
	m_is_pacing_started = XTRUE;
	m_bit_pacer.Start();
    }
}

/*===========================================================================*/
PULL_PACER_FILTER::~PULL_PACER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_PACER_Destruct");
    /* Set state machines to invalid states  */
    m_reading_fsm_state = E_PULL_PACER_READING_ST_INVALID;

    if(m_is_pacing_started == XTRUE)
    {
	MS_ASSERT(m_is_pacer_enabled == XTRUE);
	m_bit_pacer.Stop();
	m_is_pacing_started = XFALSE;
    }
    if (m_is_pacer_enabled == XTRUE)
    {
	m_bit_pacer.~BIT_PACER();
    }
}


/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::AttachFilter(_in_ ITEM    *p_item,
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
		(MS_DEST_PULL*)this);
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
void PULL_PACER_FILTER::DetachFilter(_in_ ITEM    *p_item,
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
MS_FILTER *PULL_PACER_FILTER::GetSource(_in_ ITEM  *p_item)
{
    return m_p_attached_src->SrcPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *PULL_PACER_FILTER::GetDest(ITEM  *p_item)
{
    return  m_p_attached_dest->DestPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::Command(_in_ CMD       *p_cmd)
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

void PULL_PACER_FILTER::AttachDest(_in_ ITEM         	*p_item,
				   _in_ MS_DEST_PULL 	*p_dest)
{
    m_p_attached_dest = p_dest;

    return;
}
/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::DetachDest(_in_ ITEM   *p_item)
{
    m_p_attached_dest = 0;

    return;
}


/*---------------------------------------------------------------------------*/
MS_FILTER* PULL_PACER_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
				_in_ const SRC_CMD       *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");

    MS_ASSERT((p_command->tag >= E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag <= E_SRC_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case E_SRC_CMD_SET_POSITION_TAG:
            /* should not reach this filter. */
            MS_ASSERT_ZERO("Set position not expected");
            break;

        case E_SRC_CMD_FRAME_PROCESSED_TAG:
	    MS_ASSERT_ZERO("PTS reached command not expected");
	    break;

	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    MS_ASSERT_ZERO("Destination finished consuming data command not expected");
	    break;
	case E_SRC_CMD_FILE_READY:
	    MS_ASSERT_ZERO("file ready command not expected");
	    break;
	case E_SRC_CMD_REMUX_RESET:
	    MS_ASSERT_ZERO("remux reset command not expected");
	    break;
	case E_SRC_CMD_HIT_ME:
	    MS_ASSERT_ZERO("hit me command not expected");
	    break;
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    MS_ASSERT_ZERO("read requeriment command not expected");
	    break;

	case E_SRC_CMD_FRAME_DECODED:
	    MS_ASSERT_ZERO("frame decoded  command not expected");
	    break;
	    
	    
	default:
	    XDEBUG_ERR1_1("Command %d is not expected in Pull_Pacer", p_command->tag);
            MS_ASSERT_ZERO("Invalid command in Pull_Pacer");
            break;

    }

    return;
}

/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::QueryProp(_in_ MS_DEST_PULL      *p_caller,
				  _in_out_ SRC_PULL_QUERY    *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PULL_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PULL_QUERY_TAG_LAST));

    switch (p_query->tag)
    {
        case E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE:
            /* pass query upstream */
            m_p_attached_src->QueryProp(this, p_query);
	    /*@todo check with amiel why the prob is passed before 
	      our updating...*/

	    /* update the granularity of pacing */
	    m_read_granularity = p_query->data.quantum_data.num_bytes;
	    XDEBUG_TRACE2_1("Afisher: granularity got from the src=%d",m_read_granularity);

            /* dest filter to ignor the quantum data, we're taking care */
	    p_query->data.quantum_data.num_bytes = 1;

            break;
	case E_SRC_PULL_QUERY_TAG_ALIGNMENT:
	    /* pass query upstream */
	    m_p_attached_src->QueryProp(this, p_query);
	    break;

	case E_SRC_PULL_QUERY_TAG_INVALID:
	case E_SRC_PULL_QUERY_TAG_LAST:
            MS_ASSERT_ZERO("Illegal Query in pull pacer");
            break;
    }

    return;
}
/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::Read(_in_ MS_DEST_PULL  *p_caller,
			     _in_ const SRC_PULL_READ_INFO *p_info)
{
	XDEBUG_DEFINE_FUNC_INFO("SrcPullRead");
    PULL_PACER_READING_FSM_EVENT event;

    /* wrap the read request and fire it the reading fsm */
    event.type = E_PULL_PACER_READING_EV_READ;
    event.data.p_read_info = p_info;
    ReadingFsm(&event);
}


/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::CancelRead(_in_ MS_DEST_PULL *p_caller)
{
    /* wrap the cancel request and fire it to fsm */
    PULL_PACER_READING_FSM_EVENT event;
    event.type = E_PULL_PACER_READING_EV_CANCEL_READ;
    ReadingFsm(&event);
}
/*****************************************************************************\
  \DestPull interface implementation
\*****************************************************************************/
void PULL_PACER_FILTER::AttachSource(_in_ ITEM     *p_item,
			       _in_ MS_SRC_PULL *p_attached_src)
{
    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::DetachSource(_in_ ITEM     *p_item)
{
    m_p_attached_src = 0;

    return;
}

/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
MS_FILTER *PULL_PACER_FILTER::DestPullCast2Filter()
{
    return this;
}


/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::Command(_in_ MS_SRC_PULL  *p_caller,
			     _in_ const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case E_DEST_CMD_SET_SPEED_TAG:
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
        case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STEP_IFRAME:
	case E_DEST_CMD_STREAMING_MODE:
        /* command not supposed to arrive to this filter */
            MS_ASSERT_ZERO("Command not expected");
	    break;
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
            MS_ASSERT_ZERO("Illegal Command in Pull_Pacer");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::QueryProp(_in_ MS_SRC_PULL       *p_caller,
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
      	case E_DEST_QUERY_TAG_INTERMEDIATE_BUFFER_PARAMS: 
			MS_ASSERT_ZERO("query not expected");	
		    break;  	
	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Illegal Query in Pull_Pacer");
            break;
    }

    return;
}



/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::ReadDone(
    _in_ MS_SRC_PULL              	*p_caller,
    _in_ MS_STATUS                 	 ms_status,
    _in_ const DEST_PULL_READ_DONE_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullReadDone");

    PULL_PACER_READING_FSM_EVENT event;

    /* Wrap the read done response and fire it to the fsm  */
    event.type = E_PULL_PACER_READING_EV_READ_DONE;
    event.ms_status = ms_status;
    event.data.p_read_done_info = p_info;

    ReadingFsm( &event);
}

/*****************************************************************************\
  \Genral public methods
\*****************************************************************************/
/*===========================================================================*/
MS_STATUS PULL_PACER_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PULL_PACER_FILTER::Init");

    MS_STATUS status = MS_STATUS_OK;

    /* load config file */
    status = LoadConfiguration();

    XDEBUG_TRACE3_0("init complete\n");

    return status;
}

/*===========================================================================*/
void PULL_PACER_FILTER::Term(void)
{
    return;
}

/*===========================================================================*/
MS_STATUS PULL_PACER_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}


MS_STATUS PULL_PACER_FILTER::SetBitRate( _in_ XULONG   pull_pacer_interval_milli,
					 _in_ XULONG   bps_bitrate,
					 _in_ XULONG   granularity_quantum,
					 _out_ XULONG *p_actual_bps_bitrate_set)
{
    XDEBUG_DEFINE_FUNC_INFO("SetBitRatet");
    MS_STATUS ms_status;
    XULONG allowed_bits_in_interval;

    if(m_is_pacer_enabled)
    {
	/* calculating the num bytes allowed in the window interval based on the given bps_bitrate */
	allowed_bits_in_interval = bps_bitrate * pull_pacer_interval_milli / 1000;
	ms_status = m_bit_pacer.SetBitRate(
	    pull_pacer_interval_milli,
	    allowed_bits_in_interval);

	/* fixing the alignment to packet size before updating the granularity */
	m_read_granularity = ((granularity_quantum) - (granularity_quantum % 188));

    }
    else
    {
		MS_ASSERT_ZERO("the pacing is not enabled in your config file for this type of x_connection IsPacerEnabledFor[PDL|TransferToNet]");
		ms_status = MS_STATUS_ERROR;
    }

    *p_actual_bps_bitrate_set = bps_bitrate;

    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS PULL_PACER_FILTER::GetBitRate( _out_ XULONG *p_actual_bps_bitrate)
{
    XDEBUG_DEFINE_FUNC_INFO("GetBitRatet");
    int actual_bps_bitrate;
    MS_STATUS ms_status = MS_STATUS_OK;

    if(m_is_pacer_enabled)
    {
	ms_status = m_bit_pacer.GetActualBitRate(
	    &actual_bps_bitrate,
	    XTRUE /* we want the bitrate per window and not per all of the streaming duration */ );
    }
    else
    {
		MS_ASSERT_ZERO("the pacing is not enabled in your config file for this type of x_connection IsPacerEnabledFor[PDL|TransferToNet]");
		ms_status = MS_STATUS_ERROR;
    }

    *p_actual_bps_bitrate = actual_bps_bitrate;
    return ms_status;
}


/*****************************************************************************\
  \Private Methods
\*****************************************************************************/
void PULL_PACER_FILTER::ReadingFsm(_in_ PULL_PACER_READING_FSM_EVENT  *p_event)
/*!<
  \Description: The fsm is reponsible of handling all events involved
  in the reading process
  \Parameters:
  \- p_this :  Pointer to this filter.
  \- p_event : Pointer to the event that occured.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadingFsm");

    /* sanity check */
    MS_ASSERT((m_reading_fsm_state > E_PULL_PACER_READING_ST_INVALID) &&
	      (m_reading_fsm_state < E_PULL_PACER_READING_ST_LAST));
    MS_ASSERT((p_event->type > E_PULL_PACER_READING_EV_INVALID) &&
	      (p_event->type < E_PULL_PACER_READING_EV_LAST));

    XDEBUG_TRACE2_3("IN p_this= %#x received event %s at state %s",
		    this,
                    PullPacerReadingFsmEventToString(p_event->type),
		    PullPacerReadingFsmStateToString(m_reading_fsm_state));

    /* dispatch to the correct handler */
    switch (p_event->type)
    {
        case E_PULL_PACER_READING_EV_READ:
            HandleReadEvent(p_event->data.p_read_info);
            break;
	case E_PULL_PACER_READING_EV_ENABLE_READ:
	    HandleEnableReadEvent();
	    break;
        case E_PULL_PACER_READING_EV_READ_DONE:
            HandleReadDoneEvent(p_event->ms_status,
				p_event->data.p_read_done_info);
            break;
        case E_PULL_PACER_READING_EV_CANCEL_READ:
            HandleCancelReadEvent();
            break;
	case E_PULL_PACER_READING_EV_INVALID:
	case E_PULL_PACER_READING_EV_LAST:
            MS_ASSERT_ZERO("Invalid event");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::ReadingFsmSetState(_in_ PULL_PACER_READING_FSM_STATE  new_state)
/*!<
  \Description: Changes state in the reading fsm.
  \Parameters:
  \- p_this : Pointer to this filter.
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadingFsmSetState");

    XDEBUG_TRACE2_2("Changing state in reading FSM from %s to %s",
                    PullPacerReadingFsmStateToString(m_reading_fsm_state),
                    PullPacerReadingFsmStateToString(new_state));

    m_reading_fsm_state = new_state;
}
/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::HandleReadEvent(
    _in_ const SRC_PULL_READ_INFO  *p_read_info)
/*!<
  \Description: prosessing the read request.
  \Parameters:
  \- p_this : Pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadEvent");

    XDEBUG_TRACE3_1("IN p_this= %#x", this);

    switch (m_reading_fsm_state)
    {
        case E_PULL_PACER_READING_ST_IDLE:
	    if(m_is_pacing_started == XTRUE)
	    {
		/* saving the read info until we'll get enable from
		   the pacer object to continue the streaming */
		m_pending_read_info = *p_read_info;
		ReadingFsmSetState(E_PULL_PACER_READING_ST_WAIT_TO_ENABLE);
	    }
	    else /* pacing is not active, we bahave like a pass-throgh */
	    {
		/* pass the read request to my src filter */
		m_pending_read_info = *p_read_info;

		ReadingFsmSetState(E_PULL_PACER_READING_ST_WAIT_READ_DONE);

		/* issue the read */
		m_p_attached_src->Read(this,&m_pending_read_info);

	    }
	    break;
	case E_PULL_PACER_READING_ST_WAIT_READ:
	    /*pass the read request to my src filter*/
	    m_pending_read_info = *p_read_info;

            /* our dest request to read more then the defined read_granularity,
	       we limit it to read_granularity num of bytes */
	    m_pending_read_info.num_bytes =
		MIN(m_read_granularity, m_pending_read_info.num_bytes);

	    ReadingFsmSetState( E_PULL_PACER_READING_ST_WAIT_READ_DONE);

	    /* issue the read */
	    m_p_attached_src->Read(this, &m_pending_read_info);

	    break;
	case E_PULL_PACER_READING_ST_WAIT_READ_DONE:
	case E_PULL_PACER_READING_ST_WAIT_TO_ENABLE:
	    XDEBUG_ERR1_1("Got read event at state=%s",
			  PullPacerReadingFsmStateToString(
			      m_reading_fsm_state));
            MS_ASSERT_ZERO("Got read event on unexpected state");
	    break;
	case E_PULL_PACER_READING_ST_INVALID:
	case E_PULL_PACER_READING_ST_LAST:
            MS_ASSERT_ZERO("Invalid  state");
            break;
    }

    return;

}

/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::HandleEnableReadEvent()
/*!<
  \Description: handel the clbk from the pacer obj to resume streaming.
  \Parameters:
  \- p_this : Pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEnableReadEvent");
    XDEBUG_TRACE3_1("IN p_this= %#x, got clbk from pacer",this);

    /* sanity check -
       we shouldn't get clbk from the pacer if it's not enabled*/
    MS_ASSERT(m_is_pacing_started == XTRUE);

    switch (m_reading_fsm_state)
    {
        case E_PULL_PACER_READING_ST_IDLE:
	    ReadingFsmSetState( E_PULL_PACER_READING_ST_WAIT_READ);
	    break;
	case E_PULL_PACER_READING_ST_WAIT_TO_ENABLE:
	    /* our dest request to read more then the defined read_granularity,
	       we limit it to read_granularity num of bytes */
	    m_pending_read_info.num_bytes =
		MIN(m_read_granularity, m_pending_read_info.num_bytes);

	    ReadingFsmSetState( E_PULL_PACER_READING_ST_WAIT_READ_DONE);

	    /* issue the read */
	    m_p_attached_src->Read(this,&m_pending_read_info);

	     break;
	case E_PULL_PACER_READING_ST_WAIT_READ_DONE:
	case E_PULL_PACER_READING_ST_WAIT_READ:
	    XDEBUG_ERR1_1("Got ENABLE RESUME event at state: %s.",
			  PullPacerReadingFsmStateToString(
			      m_reading_fsm_state));
            MS_ASSERT_ZERO("Got enable resume at unexpected status");
	    break;
	case E_PULL_PACER_READING_ST_INVALID:
	case E_PULL_PACER_READING_ST_LAST:
            MS_ASSERT_ZERO("Invalid  state");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::HandleReadDoneEvent(_in_ MS_STATUS     ms_status,
			 _in_ const DEST_PULL_READ_DONE_INFO  *p_read_done_info)
/*!<
  \Description:
  \ pass the read done downstream.
  \Parameters:
  \- p_this : Pointer to this filter.
  \- ms_status : Status of ReadDone (so far).
  \- p_read_done_info: the ReadDone info
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDoneEvent");

    /*number of bits was streamed to report to the pacer object*/
    XULONG                      bits_passed;
    DEST_PULL_READ_DONE_INFO	read_done_info;

    XDEBUG_TRACE3_2("IN p_this= %#x, ms_status = %s", this, ms_status);

    XDEBUG_TRACE2_1("Source reporting read done - %d bytes",
		    DESTINATION_HEADER_GET_TOTAL_BYTES(p_read_done_info->header));

    switch (m_reading_fsm_state)
    {
        case E_PULL_PACER_READING_ST_WAIT_READ_DONE:
	    if (m_is_pacing_started == XTRUE)
	    {
		bits_passed =
		    (DESTINATION_HEADER_GET_TOTAL_BYTES(p_read_done_info->header));
		/* converting to bits before calling to bit_pacer bytePassed */
		bits_passed *= 8;
		if(bits_passed != 0)
		{
		    ReadingFsmSetState( E_PULL_PACER_READING_ST_IDLE);
		    /* reporting the num bytes that were read to the pacer object */
		    m_bit_pacer.ReportBitsPassed(bits_passed);
		}
		else
		{
		    /* if we didn't report bytes passed, we will not get a callback
		       from the pacer object, so we need to move to read enabled.
		       Otherwise, if moving to idle, we'll never resume the streaming. */
		    ReadingFsmSetState(E_PULL_PACER_READING_ST_WAIT_READ);
		}
	    }
	    else /* pacer object is not enabled */
	    {
		ReadingFsmSetState( E_PULL_PACER_READING_ST_IDLE);
	    }

	    /* pass the read done downstream */
	    m_p_attached_dest->ReadDone(this,
					ms_status,
					p_read_done_info);
	    break;
	case E_PULL_PACER_READING_ST_IDLE:
	case E_PULL_PACER_READING_ST_WAIT_READ:
	case E_PULL_PACER_READING_ST_WAIT_TO_ENABLE:
	    XDEBUG_ERR1_1("Got READ_DONE event at state: %s.",
			  PullPacerReadingFsmStateToString(
			      m_reading_fsm_state));
            MS_ASSERT_ZERO("Got read done at unexpected status");
	    /*
	       we entered an ustable state-
	       let the dstination handle
	    */
	    memset(&read_done_info, 0, sizeof(read_done_info));
	    m_p_attached_dest->ReadDone(this,
					ms_status,
					&read_done_info);
	    break;
	case E_PULL_PACER_READING_ST_INVALID:
	case E_PULL_PACER_READING_ST_LAST:
            MS_ASSERT_ZERO("Invalid  state");
            break;
    }

    
}
/*---------------------------------------------------------------------------*/
void PULL_PACER_FILTER::HandleCancelReadEvent()
/*!<
  \Description:
  \ taking care about cancle read event from the destinaton filter.

  \Parameters:
  \- p_this : Pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadEvent");

    DEST_PULL_READ_DONE_INFO	read_done_info;
    XDEBUG_TRACE3_1("IN p_this= %#x", this);

    switch (m_reading_fsm_state)
    {
	case E_PULL_PACER_READING_ST_WAIT_READ_DONE:
	    /* passing the cancel read to our src */
	    m_p_attached_src->CancelRead(this);
	    break;
	case E_PULL_PACER_READING_ST_WAIT_TO_ENABLE:
	    MS_ASSERT(m_is_pacing_started == XTRUE);

	    ReadingFsmSetState( E_PULL_PACER_READING_ST_IDLE);

	    memset(&read_done_info, 0, sizeof(read_done_info));
	    m_p_attached_dest->ReadDone(this,
					MS_STATUS_OK,
					&read_done_info);
	    break;
	case E_PULL_PACER_READING_ST_IDLE:
	case E_PULL_PACER_READING_ST_WAIT_READ:

	    XDEBUG_ERR1_1("Got CANCEL READ event at state: %s.",
			  PullPacerReadingFsmStateToString(
			      m_reading_fsm_state));
            MS_ASSERT_ZERO("Got cancel read at unexpected status");

	    /*
	       we entered an ustable state-
	       let the dstination handle
	    */
	    memset(&read_done_info, 0, sizeof(read_done_info));
	    m_p_attached_dest->ReadDone(this,
			      MS_STATUS_ERROR,
			      &read_done_info);
	    break;

	case E_PULL_PACER_READING_ST_INVALID:
	case E_PULL_PACER_READING_ST_LAST:
	    MS_ASSERT_ZERO("Invalid  state");
	    break;
    }

}

void PULL_PACER_FILTER::ResumeStreamingClbk(_in_ XBOOL is_bit_rate_fix_needed,
					    _in_ void  *p_user_data)
    /*!<
  \Description: this clbk funtion will be called by the pacer object to notify that sreaming can continue
  \Parameters:
  \- is_bit_rate_fix_needed: boolean parameter to indicate if the pacer object
  \- needed to slepp in order to fix the bitrate or not
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    PULL_PACER_FILTER* p_this = (PULL_PACER_FILTER*)(p_user_data);
    PULL_PACER_READING_FSM_EVENT event;

    /* Wrap the read done response and fire it to the fsm  */
    event.type = E_PULL_PACER_READING_EV_ENABLE_READ;
    event.ms_status = MS_STATUS_OK;

    p_this->ReadingFsm( &event);


}

/*---------------------------------------------------------------------------*/
MS_STATUS PULL_PACER_FILTER::LoadConfiguration(void)
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Parameters: none
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* @todo move the BitPacer configuration parameters to
       the bit pacer object */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	"BitPacingIntervalMilli",
	&BitPacingIntervalMilli);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	"BitPacingAllowedBytesInInterval",
	&BitPacingAllowedBytesInInterval);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueBool(
	"IsPacerEnabledForPDL",
	&IsPacerEnabledForPDL);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueBool(
	"IsPacerEnabledForTransferToNet",
	&IsPacerEnabledForTransferToNet);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueUnsignedInt32(
	"PacerMinSleepThresholdMilli",
	&PacerMinSleepThresholdMilli);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;

}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char * PULL_PACER_FILTER::PullPacerReadingFsmEventToString(
	_in_ PULL_PACER_READING_FSM_EVENT_TYPE pull_pacer_reading_fsm_event_type)
/*!<
  \Description: returns a string representation of a
  PULL_PACER_READING_FSM_EVENT_TYPE
  \Parameters:
  \- pull_pacer_reading_fsm_event_type : a PULL_PACER_READING_FSM_EVENT_TYPE
  \Returns: a string matching the pull_pacer_reading_fsm_event_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PullPacerReadingFsmEventToString");

    switch(pull_pacer_reading_fsm_event_type)
    {
	case E_PULL_PACER_READING_EV_INVALID:
	    return "E_PULL_PACER_READING_EV_INVALID";
        case E_PULL_PACER_READING_EV_READ:
            return "E_PULL_PACER_READING_EV_READ";
        case E_PULL_PACER_READING_EV_READ_DONE:
            return "E_PULL_PACER_READING_EV_READ_DONE";
        case E_PULL_PACER_READING_EV_CANCEL_READ:
            return "E_PULL_PACER_READING_EV_CANCEL_READ";
	case E_PULL_PACER_READING_EV_ENABLE_READ:
	    return "E_PULL_PACER_READING_EV_ENABLE_READ";
        case E_PULL_PACER_READING_EV_LAST:
            return "E_PULL_PACER_READING_EV_LAST";
    }

    MS_ASSERT_ZERO("Invalid PULL_PACER_READING_FSM_EVENT_TYPE to print");
    return "Illegal PULL_PACER_READING_FSM_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *PULL_PACER_FILTER::PullPacerReadingFsmStateToString(
    _in_ PULL_PACER_READING_FSM_STATE pull_pacer_reading_fsm_state)
/*!<
  \Description: returns a string representation of a PULL_PACER_READING_FSM_STATE
  \Parameters:
  \- positioner_reading_fsm_state : a PULL_PACER_READING_FSM_STATE
  \Returns: a string matching the pull_pacer_reading_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PullPacerReadingFsmSsateToString");

    switch(pull_pacer_reading_fsm_state)
    {
        case E_PULL_PACER_READING_ST_INVALID:
            return "E_PULL_PACER_READING_ST_INVALID";
        case E_PULL_PACER_READING_ST_IDLE:
            return "E_PULL_PACER_READING_ST_IDLE";
        case E_PULL_PACER_READING_ST_WAIT_TO_ENABLE:
            return "E_PULL_PACER_READING_ST_WAIT_TO_ENABLE";
        case E_PULL_PACER_READING_ST_WAIT_READ_DONE:
            return "E_PULL_PACER_READING_ST_WAIT_READ_DONE";
        case E_PULL_PACER_READING_ST_WAIT_READ:
            return "E_PULL_PACER_READING_ST_WAIT_READ";
        case E_PULL_PACER_READING_ST_LAST:
            return "E_PULL_PACER_READING_ST_LAST";
    }

    MS_ASSERT_ZERO("Invalid PULL_PACER_READING_FSM_STATE to print");
    return "Illegal PULL_PACER_READING_FSM_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


/** @} end addtogroup pull_pacer
 */


