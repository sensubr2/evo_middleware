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

/** @addtogroup injection_limiter injection_limiter
 * @{
 */
/**
 * 
 * @file   injection_limiter.cpp
 * @author Amiel Fisher
 * @date   Wed Aug 10 17:34:30 2011
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/injection_limiter.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "config_mgr.h"
} // extern "C"

/* external include files */
#include "ms_utils.hpp" /* for MSUTILS_SplitHeader and xi64 constants */
#include "ms_common.hpp"
#include "item.hpp"

#include "srcpush.hpp"
#include "destpush.hpp"
#include "injection_limiter.hpp"

using namespace MSCPP;
/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* config vlaue. holds the max rate buffer threashold in percents */ 
XLONG MaxRateBufferThreshold;
XULONG TypicalAudioBitrate;


/*****************************************************************************\
\Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_INJECTION_LIMITER_FILE_ID, "INJECTION_LIMITER");


/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS MSCPP::INJECTION_LIMITER_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("INJECTION_LIMITER_Init");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE2_0("");
    
    ms_status = LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void MSCPP::INJECTION_LIMITER_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("INJECTION_LIMITER_Term");
    XDEBUG_TRACE1_0("INJECTION_LIMITER terminates");
}

/*===========================================================================*/
MS_STATUS MSCPP::INJECTION_LIMITER_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
MSCPP::INJECTION_LIMITER_FILTER::INJECTION_LIMITER_FILTER(_in_ ITEM  *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("INJECTION_LIMITER_Construct");

    XDEBUG_TRACE3_1("IN this= %x", this);

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_INJECTION_LIMITER;

    /* save pointer to item */
    m_p_item = p_item;
    
    m_p_attached_src = NULL;
    m_p_attached_dest = NULL;
    
    /* set initial state of the state machine.
       Currently we want this filter to limit the injection only in case of working in live connections.
       @todo should find more elegant way then querying the connection type from a filter!! */
    if(m_p_item->GetXconType()== MS_XCON_TYPE_LOCAL_LIVE)
    {
	XDEBUG_TRACE1_0("working in limiting mode");
	m_limiter_state = E_LIMITER_STATE_IDLE;     
    }
    else
    {
	XDEBUG_TRACE1_0("working in pass through mode");
	/* set this filter to work in pass throgh mode*/
	m_limiter_state = E_LIMITER_STATE_PASS_THROUGH; 	
    }

    /* consructing the timer.
     used for sleeping between rate buffer queries in case the rate buffers levels is too high */
    m_rate_bufer_query_timer.Construct(QueryRateBufferTimerCallback, (void*)this);
    
    m_video_decoder_fd = -1;    
    m_audio_decoder_fd = -1;    
    
    m_bytes_wait_data_was_read = 0;
    m_bytes_consumed = 0;

    m_were_chunk_limits_calculated = XFALSE;
    m_max_chunk_limit_in_milli = 0;
    m_max_chunk_limit_in_bytes = 0;
}

/*===========================================================================*/
MSCPP::INJECTION_LIMITER_FILTER::~INJECTION_LIMITER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("INJECTION_LIMITER_Destruct");
    XDEBUG_TRACE3_1("this= %x", this);

    if (m_rate_bufer_query_timer.IsSet() == XTRUE)
    {
        m_rate_bufer_query_timer.Cancel();
    }

    m_rate_bufer_query_timer.~TIMER();
}

/**************************   PRIVATE FUNCS       ****************************/
/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::AttachFilter(_in_ ITEM        		*p_item,
						   _in_ ATTACH_FILTER_TYPE  	 type,
						   _in_ void                	*p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MSCPP::MS_FILTER *p_other_filter;
    MSCPP::MS_DEST_PUSH *p_other_dest_push;
    MSCPP::MS_SRC_PUSH *p_other_src_push;

    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MSCPP::MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
		    E_ATTACH_SOURCE_PUSH,
		    (MSCPP::MS_SRC_PUSH*)this);
	    break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MSCPP::MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(p_item,
					    this);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MSCPP::MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
					 E_ATTACH_DEST_PUSH,
					 (MSCPP::MS_DEST_PUSH*)this);
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MSCPP::MS_SRC_PUSH*)p_other;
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
void MSCPP::INJECTION_LIMITER_FILTER::DetachFilter(_in_ ITEM                	*p_item,
						   _in_ ATTACH_FILTER_TYPE  	 type)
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
MSCPP::MS_FILTER *MSCPP::INJECTION_LIMITER_FILTER::GetSource(_in_ ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");

    XDEBUG_TRACE3_2("IN this= %x, p_item= %x", this, p_item);

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_FILTER *MSCPP::INJECTION_LIMITER_FILTER::GetDest   (ITEM         *p_item)
{      
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::Command(_in_ CMD       *p_cmd)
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
void MSCPP::INJECTION_LIMITER_FILTER::AttachDest(_in_ ITEM      		*p_item,
						 _in_ MSCPP::MS_DEST_PUSH 	*p_attached_dest)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \- p_attached_dest :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushAttachDest");

    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x, "
		    "p_attached_dest= 0x%x", this, p_item,
		    p_attached_dest);
    
    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::DetachDest(_in_ ITEM          *p_item)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_2("IN p_src_push = 0x%x, p_item = 0x%x", p_src_push,
		    p_item);

    if (m_num_items == 0)
    {
	m_p_attached_dest = (MSCPP::MS_DEST_PUSH*)NULL;
    }
    else
    {
	XDEBUG_TRACE1_2("Injection Limiter detach dest 0x%x, num_items=%d, do nothing... ",
			m_p_attached_dest, 
			m_num_items);
    }

    return;
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_FILTER *MSCPP::INJECTION_LIMITER_FILTER::SrcPushCast2Filter()
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return this;
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_SRC_PUSH *MSCPP::INJECTION_LIMITER_FILTER::SrcPushCast2SrcPush()
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return (MSCPP::MS_SRC_PUSH *)this;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::Command(_in_ MSCPP::MS_DEST_PUSH   *p_caller,
			    _in_ const SRC_CMD  *p_command)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- command :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");
    XDEBUG_TRACE3_3("IN this = 0x%x, p_caller = 0x%x, "
		    "p_command->tag = %d",
		    this, p_caller, p_command->tag);

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));

    switch(p_command->tag)
    {
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    /* nothing to be done besides passing them on */
	    break;

	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_FRAME_DECODED:
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
        default:
	    /* all the rest should not occur */
	    MS_ASSERT_ZERO("unexpected command");
	    break;
    }

    /* all commands are passed on to source */
    m_p_attached_src->Command(this, p_command);

    return;
}


/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::QueryProp(_in_ MSCPP::MS_DEST_PUSH    *p_caller,
						_in_ SRC_PUSH_QUERY  *p_query)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_query :
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
/* passing on to source */
	    m_p_attached_src->QueryProp(this, p_query);
	    break;

	case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
/*
 * Invalid query
 */
	    MS_ASSERT_ZERO("Invalid query in INJECTION_LIMITER");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::SetThreshold(_in_ MSCPP::MS_DEST_PUSH 	*p_caller,
						   _in_ XULONG       		 num_bytes)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_num_packets :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
/* pass on to source */
    m_p_attached_src->SetThreshold(this, num_bytes);
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::DataWasRead(
    _in_ MSCPP::MS_DEST_PUSH                    *p_caller,
    _in_ MS_STATUS                          	 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_bytes_read :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDataWasRead");
    LIMITER_EVENT event;
    LIMITER_EVENT_DATA_WAS_READ data_was_read_event;

    XDEBUG_TRACE3_0("");
    /* setup event */
    /* NOTE: copying the data was read info as it is not const */
    data_was_read_event.info = *p_info;
    data_was_read_event.ms_status = ms_status;

    event.type = E_LIMITER_EVENT_TYPE_DATA_WAS_READ;
    event.u.p_data_was_read = &data_was_read_event;
    /* send event to fsm */
    LimiterFsm(&event);
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::EmptyBuffersDone(
    _in_ MSCPP::MS_DEST_PUSH 	*p_caller,
    _in_ MS_STATUS      	 ms_status)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_bytes_read :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushEmptyBuffersDone");
    XDEBUG_TRACE3_0("");

/* send event up stream */
    m_p_attached_src->EmptyBuffersDone(this, ms_status);
}

/*****************************************************************************\
\DestPush interface implementation
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::AttachSource(_in_ ITEM    		*p_item,
						   _in_ MSCPP::MS_SRC_PUSH    	*p_attached_src)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \- p_attached_src
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    XDEBUG_TRACE3_3("IN this = 0x%x, p_item = 0x%x,"
		    " p_attached_src= 0x%x", this, p_item,
		    p_attached_src);

    m_p_attached_src = p_attached_src;
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::DetachSource(_in_ ITEM            *p_item)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushDetachSource");

    XDEBUG_TRACE1_1("-MS_SPLICE- Detaching Injection Limiter source! current=0x%x.",
		    m_p_attached_src == NULL);

    if (m_num_items == 0)
    {
	m_p_attached_src = (MSCPP::MS_SRC_PUSH*)NULL;
    }
    else
    {
	XDEBUG_TRACE1_2("Injection Limiter detach source 0x%x, num_items=%d, do nothing... ",
			m_p_attached_src, 
			m_num_items);
    }

    return;
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_FILTER *MSCPP::INJECTION_LIMITER_FILTER::DestPushCast2Filter()
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    return this;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::Command(_in_  MSCPP::MS_SRC_PUSH  *p_caller,
					      _in_  const DEST_CMD   	*p_command)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_caller :
  \- command :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));
  
    m_p_attached_dest->Command(this, p_command);

    switch (p_command->tag)
    {
	case E_DEST_CMD_SET_SPEED_TAG:
	    break;
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STREAMING_MODE:
	    XDEBUG_TRACE1_0("Do nothing");
	    break;

	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_STEP_IFRAME:
	    MS_ASSERT_ZERO("Not supported");
	    break;
	case E_DEST_CMD_SEND_PMT_DATA:
	    break;
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	    MS_ASSERT_ZERO("Unexpected Command");
	    break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::QueryProp(_in_ MSCPP::MS_SRC_PUSH *p_caller,
						_in_ DEST_QUERY     	*p_query)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_caller :
  \- p_query :
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

/* pass on to destination */
    m_p_attached_dest->QueryProp(this, p_query);
    return;
}


/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::ReadNeeded( _in_ MSCPP::MS_SRC_PUSH       	*p_caller,
						  _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    LIMITER_EVENT event;

    /* setup event */
    event.type = E_LIMITER_EVENT_TYPE_READ_NEEDED;
    event.u.p_read_needed = p_info;
    /* send event to fsm */
    LimiterFsm(&event);
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::CancelReadNeeded(_in_ MSCPP::MS_SRC_PUSH      *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    LIMITER_EVENT event;

    /* setup event */
    event.type = E_LIMITER_EVENT_TYPE_CANCEL_READ_NEEDED;
    /* send event to fsm */
    LimiterFsm(&event);
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::EmptyBuffers(_in_ MSCPP::MS_SRC_PUSH   *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushEmptyBuffers");
    XDEBUG_TRACE3_0("");

    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::LimiterFsmSetState(_in_ LIMITER_STATE  new_state)
/*!<
  \Description: Change the Limiter fsm state
  \Parameters:
  \- new_state : state to change to
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("LimiterFsmSetState");
    
    /* leave in TRACE1, since this doesn't happen too often */
    XDEBUG_TRACE1_2("from %s, to %s",
		    LimiterStateToString(m_limiter_state),
		    LimiterStateToString(new_state));
    
    m_limiter_state = new_state;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::LimiterFsm(_in_ LIMITER_EVENT 	*p_event)
/*!<
  \Description: Finite State Machine of the injection_limiter filter
  \Parameters:
  \- p_event: event that occurred
  \Returns: void
  \*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC_INFO("LimiterFsm");

    /* sanity check */
    MS_ASSERT((m_limiter_state > E_LIMITER_STATE_INVALID) &&
	      (m_limiter_state < E_LIMITER_STATE_LAST));
    MS_ASSERT((p_event->type > E_LIMITER_EVENT_TYPE_INVALID) &&
	      (p_event->type < E_LIMITER_EVENT_TYPE_LAST));

    XDEBUG_TRACE2_3("IN this= %#x received event %s at state %s",
		    this,
                    LimiterEventToString(p_event->type),
		    LimiterStateToString(m_limiter_state));
    
    /* dispatch to the correct handler */
    switch (p_event->type)
    {
	case E_LIMITER_EVENT_TYPE_DATA_WAS_READ:
	    HandleDataWasReadEvent(p_event->u.p_data_was_read);
	    break;
        case E_LIMITER_EVENT_TYPE_READ_NEEDED:
	    HandleReadNeededEvent(p_event->u.p_read_needed);
            break;
        case E_LIMITER_EVENT_TYPE_CANCEL_READ_NEEDED:
            HandleCancelReadNeededEvent();
            break;
	case E_LIMITER_EVENT_TYPE_RATE_BUFFER_QUERY_DONE:
	    HandleRateBufferSizeEvent(&p_event->u.rate_buffer_info);
	    break;
	case E_LIMITER_EVENT_TYPE_INVALID:
	case E_LIMITER_EVENT_TYPE_LAST:
            MS_ASSERT_ZERO("Invalid event");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: Handle a ReadNeeded event
  \Parameters:
  \- p_info : pointer to the information describing the ReadNeeded.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededEvent");

    ITEM_VARIABLE 	 item_var;
    
    switch (m_limiter_state)
    {
	case E_LIMITER_STATE_PASS_THROUGH:
	    /* in pass throug mode always stay in the same state */
	    
	    /* just pass the readNeeded request to our dest */
	    m_p_attached_dest->ReadNeeded(this, p_info);
	    break;
	case E_LIMITER_STATE_IDLE:
	    
	    /* clean our header member before populating it with new values */
	    memset(&m_header_to_push, 0, sizeof(m_header_to_push));
	    /* saving the dest content header for futurte use */
	    m_header_to_push = p_info->header;
	    
	    LimiterFsmSetState(E_LIMITER_STATE_WAIT_RATE_BUFFER_SIZE);
	    
	    /* reteiving the decoders DFs from Item. 
	       Should hapens one time in the life of this object */
	    if((m_video_decoder_fd == -1) || (m_audio_decoder_fd == -1))
	    {
		m_p_item->GetVariable(E_ITEM_VAR_TYPE_DECODERS_FDS, &item_var);	    	    
		
		m_video_decoder_fd = item_var.u.decoders_fds.video_decoder_fd;
		m_audio_decoder_fd = item_var.u.decoders_fds.audio_decoder_fd;
		
		XDEBUG_TRACE1_2("decoders DFs were retrieved, v.decoder_fd=%d, a.decoder_fd=%d", 
				m_video_decoder_fd, 
				m_audio_decoder_fd);
	    }    
	    
	   MS_ASSERT((m_video_decoder_fd != -1) && (m_audio_decoder_fd != -1));
	   
	   XDEBUG_TRACE1_0("going to query rate buffers levels");	   
	    /* uqerying the rate buffers level */
	    CDISERVER_QueryRateBuffersLevel(
		m_p_item->GetXconnection(),
		m_video_decoder_fd,
		m_audio_decoder_fd,
		QueryRateBuffersCallback,
		this);	    
	    break;
	case E_LIMITER_STATE_WAIT_RATE_BUFFER_SIZE:
	case E_LIMITER_STATE_WAIT_DATA_WAS_READ:
	case E_LIMITER_STATE_CANCELING_READ:
	    XDEBUG_ERR1_1("Event ReadNeeded occurred at unexpected state: %s",
			  LimiterStateToString(m_limiter_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");
	    break;

	case E_LIMITER_STATE_INVALID:
	case E_LIMITER_STATE_LAST:
	    XDEBUG_ERR1_1("Event ReadNeeded occurred at invalid state: %s",
			  LimiterStateToString(m_limiter_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::HandleDataWasReadEvent(_in_ LIMITER_EVENT_DATA_WAS_READ *p_data_was_read)
/*!<
  \Description: Handle a ReadNeeded event
  \Parameters:
  \-p_data_was_read: pointer to data was read information
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDataWasReadEvent");

    MS_ASSERT((m_limiter_state > E_LIMITER_STATE_INVALID) &&
	      (m_limiter_state < E_LIMITER_STATE_LAST));

    if(p_data_was_read->info.processing_done == XTRUE)
    {
	XDEBUG_TRACE1_0("DataWasRead received with processing done.");
    }

    switch (m_limiter_state)
    {
	case E_LIMITER_STATE_PASS_THROUGH:
	    /* in pass throug mode always stay in the same state */
	    
	    /* just pass the DataWasRead to our source */
	    m_p_attached_src->DataWasRead(this,
					  p_data_was_read->ms_status,
					  &p_data_was_read->info);		
	    break;
	case E_LIMITER_STATE_WAIT_DATA_WAS_READ:
	    
	    XDEBUG_TRACE1_1("num bytes consumed in data was read is %lu",
			    p_data_was_read->info.bytes_read);
	    
	    m_bytes_consumed += p_data_was_read->info.bytes_read;	    
	    	    
	    /* if destination consumed all of the rrequested bytes, or completed to process the last chunk
	       , we can send the DataWasRead backward to our sourc. Otherwise we have to wait in this state until the rest of the dat will be consumed */
	    if ((m_bytes_wait_data_was_read == m_bytes_consumed) && 
		(XTRUE == p_data_was_read->info.processing_done))
	    { 
		XDEBUG_TRACE1_0("injection is done");
		LimiterFsmSetState(E_LIMITER_STATE_IDLE);		

		p_data_was_read->info.bytes_read = m_bytes_wait_data_was_read;
		/* processing_done should be true because if we splited the data we want the rest to be pushed again */
		p_data_was_read->info.processing_done = XTRUE;
		
		m_p_attached_src->DataWasRead(this,
					      p_data_was_read->ms_status,
					      &p_data_was_read->info);		
	    }
	    	    
	    break;
	case E_LIMITER_STATE_CANCELING_READ:
	    LimiterFsmSetState(E_LIMITER_STATE_IDLE);				
	    /* pass the DataWasRead as it is from the dest to src */
	    m_p_attached_src->DataWasRead(this,
					  p_data_was_read->ms_status,
					  &p_data_was_read->info);		
	    break;
	case E_LIMITER_STATE_WAIT_RATE_BUFFER_SIZE:
	    XDEBUG_ERR1_1("Event DataWasRead occurred at unexpected state: %s",
			  LimiterStateToString(m_limiter_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");
	    break ; 
	case E_LIMITER_STATE_IDLE:
	    XDEBUG_ERR1_1("Event DataWasRead occurred at unexpected state: %s",
			  LimiterStateToString(m_limiter_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");
	    break;
	case E_LIMITER_STATE_INVALID:
	case E_LIMITER_STATE_LAST:
	    XDEBUG_ERR1_1("Event ReadNeeded occurred at invalid state: %s",
			  LimiterStateToString(m_limiter_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::HandleCancelReadNeededEvent()
/*!<
  \Description: Handle an event of canceling the current read needed
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadNeededEvent");

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    switch (m_limiter_state)
    {
	case E_LIMITER_STATE_PASS_THROUGH:
	    /* staying in the same state,
	       just passing the cancel request forward */	    
	    m_p_attached_dest->CancelReadNeeded(this);	    	    
	    break;
	case E_LIMITER_STATE_WAIT_DATA_WAS_READ:	    
	    LimiterFsmSetState(E_LIMITER_STATE_CANCELING_READ);
	    /* pass on CancelReadNeeded */
	    m_p_attached_dest->CancelReadNeeded(this);	    	    
	    break;
	case E_LIMITER_STATE_WAIT_RATE_BUFFER_SIZE:
	    /*@iarosov it's an ambigous state as we might 
	      wait either for rate buffer responce or for "sleep" timer *after*
	      such responce. In the latter case we'd never get out of 
	      the canceling state, if set now.
	      So we split the behaviour: if there is a timer, we stop it
	      and move to idle instead of canceling.
	     */
	    if (m_rate_bufer_query_timer.IsSet() == XTRUE)
	    {
		m_rate_bufer_query_timer.Cancel();
		LimiterFsmSetState(E_LIMITER_STATE_IDLE);
	    }
	    else
	    {
		LimiterFsmSetState(E_LIMITER_STATE_CANCELING_READ);
	    }
	    
	    memset(&data_was_read_info, 0, sizeof(data_was_read_info));
	    /* sending data was read(0), to signal that we got the cancel command */
	    data_was_read_info.processing_done = XTRUE;
	    m_p_attached_src->DataWasRead(this,
					  MS_STATUS_OK,
					  &data_was_read_info);
	    break;	    
	case E_LIMITER_STATE_CANCELING_READ:
	case E_LIMITER_STATE_IDLE:
	    XDEBUG_ERR1_1("Event Cancel ReadNeeded occurred at unexpected state: %s",
			  LimiterStateToString(m_limiter_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");
	    break;
	case E_LIMITER_STATE_INVALID:
	case E_LIMITER_STATE_LAST:
	    XDEBUG_ERR1_1("Event ReadNeeded occurred at invalid state: %s",
			  LimiterStateToString(m_limiter_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::HandleRateBufferSizeEvent(_in_ const LIMITER_EVENT_RATE_BUFFER_INFO *p_rate_buffer_event)
/*!<
  \Description: Handle an event of rate bffer level
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRateBufferSizeEvent");

    XULONG 			time_limit_in_byts = 0;
    DEST_PUSH_READ_NEEDED_INFO 	read_needed_info;
    XULONG                      final_max_chunk_size; /* in bytes */
     
    XDEBUG_TRACE2_1("Event E_LIMITER_EVENT_TYPE_RATE_BUFFER_QUERY_DONE occurred at state: %s",
		    LimiterStateToString(m_limiter_state));
            
    switch (m_limiter_state)
    {
	case E_LIMITER_STATE_WAIT_RATE_BUFFER_SIZE:	    		
	
	    if(p_rate_buffer_event->ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("qyery rate buffer operation was failed");
		/* afisher: @todo: send DataWasRead with error and move to idle state */
	    }

	    if(m_were_chunk_limits_calculated == XFALSE)
	    {
		/* mark that this calc shouldn't be done again */
		m_were_chunk_limits_calculated = XTRUE;
		CalcMaxChunkLimits(&p_rate_buffer_event->video_capacity,
				   &p_rate_buffer_event->audio_capacity);
	    }
	    
	    /* if one of the rate buffers levels is higher than the defined theshold (MaxRateBufferThreshold percents of the rate buffer capacity),
	       we'll sleep a bit and query the rate buffer again later.
               We also check that we are actually injecting something which is not solely chunk discotinuity.
            */ 
	    if (((p_rate_buffer_event->video_num_bytes > ((MaxRateBufferThreshold * p_rate_buffer_event->video_capacity) / 100)) ||
	       (p_rate_buffer_event->audio_num_bytes > ((MaxRateBufferThreshold * p_rate_buffer_event->audio_capacity) / 100))) &&
               (m_header_to_push.num_bytes + m_header_to_push.num_bytes_aux > 0 ))
	    {
		XDEBUG_TRACE1_1("buffer level is too high, sleeping %lu milii seconds before pushing this chunk", m_max_chunk_limit_in_milli/8);
		m_rate_bufer_query_timer.Set((m_max_chunk_limit_in_milli/8));
	    }
	    else
	    {
		/* cleaning the read_needed_info before populating it with new values */
		memset(&read_needed_info, 0, sizeof(read_needed_info));
		
		/* here if level of the rate buffers is lower then the threashold.
		   we have to issue a read needed with chunk size of MIN(max_chunk_limit_in_size, max_chunk_limit_in_time) */
		
		/* getting the num of bytes in the m_max_chunk_limit_in_milli for the currennt m_header_to_push 
		   (can be different between chunks due to variance in the stream 
		NOTE - if the m_max_chunk_limit_in_milli is bigger then the current chunk duration, the next call will return 0 */  
		time_limit_in_byts = GetNumBytesFromChunkTimeLimit();
		
		XDEBUG_TRACE1_3("num bytes in original headers are %lu, time_limit_in_byts=%lu, m_max_chunk_limit_in_bytes=%lu",
				(m_header_to_push.num_bytes + m_header_to_push.num_bytes_aux),
				time_limit_in_byts, 
				m_max_chunk_limit_in_bytes);
		
		if(time_limit_in_byts != 0)
		{
		    final_max_chunk_size = MIN(time_limit_in_byts, m_max_chunk_limit_in_bytes);
		}
		else
		{
		    final_max_chunk_size = m_max_chunk_limit_in_bytes;
		}
		
		if(final_max_chunk_size > (m_header_to_push.num_bytes + m_header_to_push.num_bytes_aux))
		{
		    XDEBUG_TRACE1_0("chunk to push is small enough no need to split");
		    read_needed_info.header = m_header_to_push;
		}
		else
		{
		    XDEBUG_TRACE1_1("chunk is too big spliting it to %lu bytes", final_max_chunk_size);
		    /* spliting the header to the time limit */
		    MSUTILS::SplitHeader(
			&m_header_to_push,
			188,
			final_max_chunk_size,
			&read_needed_info.header,
			(DEST_CONTENT_HEADER*)XNULL);
		}		
		
		LimiterFsmSetState(E_LIMITER_STATE_WAIT_DATA_WAS_READ);
		
		/* issue read needed command to our dest filter */
		m_bytes_wait_data_was_read = read_needed_info.header.num_bytes + read_needed_info.header.num_bytes_aux;
		m_bytes_consumed = 0;

		XDEBUG_TRACE1_1("m_bytes_wait_data_was_read=%lu",
				m_bytes_wait_data_was_read);
		
		read_needed_info.should_consume_all_data = XTRUE;
		m_p_attached_dest->ReadNeeded(this, &read_needed_info);		
	    }
	    
	    break;		
	case E_LIMITER_STATE_CANCELING_READ:
	    /* current ReadNeaded was canceled, rate buffer info is not needed any nore, move to idle */
	    LimiterFsmSetState(E_LIMITER_STATE_IDLE);
	    break;
	case E_LIMITER_STATE_PASS_THROUGH:
	    MS_ASSERT_ZERO("rate buffer should not be queried in pass-through mode!")
	    break;
	case E_LIMITER_STATE_IDLE:
	case E_LIMITER_STATE_WAIT_DATA_WAS_READ:
	    XDEBUG_ERR1_1("Event Rate Buffer Callback occurred at unexpected state: %s",
			  LimiterStateToString(m_limiter_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");
	    break;
	case E_LIMITER_STATE_INVALID:
	case E_LIMITER_STATE_LAST:
	    XDEBUG_ERR1_1("Event ReadNeeded occurred at invalid state: %s",
			  LimiterStateToString(m_limiter_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

    return;
}


/*------------------*/
/* Helper Functions */
/*------------------*/

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::QueryRateBuffersCallback(CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("QueryRateBuffersCallback");

    LIMITER_EVENT 		 event;
    INJECTION_LIMITER_FILTER   	*p_limiter = (INJECTION_LIMITER_FILTER*)p_data->p_user_data;
    
    /* sanity test */
    MS_ASSERT(p_data->type == E_CDISERVER_NFY_TYPE_RATE_BUFFER_QUERIED);
    
    event.type 				     = E_LIMITER_EVENT_TYPE_RATE_BUFFER_QUERY_DONE;
    event.u.rate_buffer_info.ms_status 	     = p_data->ms_status;    
    event.u.rate_buffer_info.video_num_bytes = p_data->data.rate_buffers_level_data.video_num_bytes;
    event.u.rate_buffer_info.video_capacity  = p_data->data.rate_buffers_level_data.video_capacity;
    event.u.rate_buffer_info.audio_num_bytes = p_data->data.rate_buffers_level_data.audio_num_bytes;
    event.u.rate_buffer_info.audio_capacity  = p_data->data.rate_buffers_level_data.audio_capacity;
    
    XDEBUG_TRACE1_4("Rate buffer info: video_num_bytes=%lu, video_capacity=%lu, audio_num_bytes=%lu, audio_capacity=%lu",
		    p_data->data.rate_buffers_level_data.video_num_bytes,
		    p_data->data.rate_buffers_level_data.video_capacity,
		    p_data->data.rate_buffers_level_data.audio_num_bytes,
		    p_data->data.rate_buffers_level_data.audio_capacity);

    XDEBUG_TRACE1_2("v.rate_buffer_level=%d percents, a.rate_buffer_level=%d percents",
		    (event.u.rate_buffer_info.video_num_bytes * 100)/event.u.rate_buffer_info.video_capacity,
		    (event.u.rate_buffer_info.audio_num_bytes * 100)/event.u.rate_buffer_info.audio_capacity);

    p_limiter->LimiterFsm(&event);
}

/*---------------------------------------------------------------------------*/
XULONG MSCPP::INJECTION_LIMITER_FILTER::GetNumBytesFromChunkTimeLimit()
{
    /* NOTE: this function will retunrn 0 if the time limit is bigger then the duration of the current header to push */
    XDEBUG_DEFINE_FUNC_INFO("GetNumBytesFromChunkTimeLimit");

    XI64 	header_duration64;
    XULONG 	num_packets_in_header_to_push = 0;
    XULONG 	num_packets_in_time_limit     = 0;
    XULONG 	result 			      = 0;

    /* chunk duration = end_time_stamp - start_time_stamp */
    XI64Sub(&header_duration64, 
	    &m_header_to_push.last_packet_time_stamp, 
	    &m_header_to_push.first_packet_time_stamp);
    
    XDEBUG_TRACE1_6("last_packet_time_stamp=(%ld, %lu), first_packet_time_stamp=(%ld, %lu), header_duration64=(%ld, %lu)",
		    MSUTILS::XI64Hi(&m_header_to_push.last_packet_time_stamp),
		    MSUTILS::XI64Low(&m_header_to_push.last_packet_time_stamp),
		    MSUTILS::XI64Hi(&m_header_to_push.first_packet_time_stamp),
		    MSUTILS::XI64Low(&m_header_to_push.first_packet_time_stamp),
		    MSUTILS::XI64Hi(&header_duration64),
		    MSUTILS::XI64Low(&header_duration64));

    /* verify that the duration is reasonable time */
    MS_ASSERT(MSUTILS::XI64Hi(&header_duration64) == 0);

    if(MSUTILS::XI64Low(&header_duration64) < m_max_chunk_limit_in_milli)
    {
	result = 0;
    }
    else
    { 
	/* num packets in the original saved header */
	num_packets_in_header_to_push = (m_header_to_push.packet_bytes_data / 188);
	
	num_packets_in_time_limit = ((num_packets_in_header_to_push * m_max_chunk_limit_in_milli) / MSUTILS::XI64Low(&header_duration64));
	
	XDEBUG_TRACE1_1("num bytes in time_limit for current chunk is %lu", num_packets_in_time_limit*188 );
	
	result = num_packets_in_time_limit*188;
    } 

    return result; /*converting back to bytes*/
    
}

/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::CalcMaxChunkLimits(const XLONG *p_video_rate_buffer_capacity,
							 const XLONG *p_audio_rate_buffer_capacity)
{    
    
    XDEBUG_DEFINE_FUNC_INFO("CalcMaxChunkLimits");
    
    XULONG                      typical_audio_bitrate_bytes_milli = 0;
    XULONG                      audio_rate_buffer_capacity_milli = 0;
    
    XDEBUG_TRACE1_2("video_rate_buffer_capacity=%lu, audio_rate_buffer_capacity=%lu",
		    *p_video_rate_buffer_capacity,
		    *p_audio_rate_buffer_capacity);    
    
    typical_audio_bitrate_bytes_milli =  (TypicalAudioBitrate/1000)/8; 	    
    XDEBUG_TRACE1_1("typical_audio_bitrate_bytes_milli=%lu", typical_audio_bitrate_bytes_milli);
    
    audio_rate_buffer_capacity_milli = (*p_audio_rate_buffer_capacity / typical_audio_bitrate_bytes_milli);	    
    XDEBUG_TRACE1_1("audio_rate_buffer_capacity_milli=%lu", audio_rate_buffer_capacity_milli);
    
    m_max_chunk_limit_in_milli = (audio_rate_buffer_capacity_milli - ((MaxRateBufferThreshold * audio_rate_buffer_capacity_milli)/100))/2;
    XDEBUG_TRACE1_1("m_max_chunk_limit_in_milli=%lu", m_max_chunk_limit_in_milli);		
    
    m_max_chunk_limit_in_bytes = (*p_video_rate_buffer_capacity - ((MaxRateBufferThreshold * (*p_video_rate_buffer_capacity))/100))/2;
    /* making sure the chunk limit in bytes is in multiples of packet size */ 
    m_max_chunk_limit_in_bytes -= (m_max_chunk_limit_in_bytes%188);
    XDEBUG_TRACE1_1("m_max_chunk_limit_in_bytes=%lu", m_max_chunk_limit_in_bytes);			    
    
}
/*---------------------------------------------------------------------------*/
void MSCPP::INJECTION_LIMITER_FILTER::QueryRateBufferTimerCallback(_in_ TIMER_EVENT  event,
								   _in_ void         *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("QueryRateBufferTimerCallback");
    
    INJECTION_LIMITER_FILTER   	*p_limiter = (INJECTION_LIMITER_FILTER*)p_timer_owner;
    
    if ( E_LIMITER_STATE_WAIT_RATE_BUFFER_SIZE == p_limiter->m_limiter_state )
    {
    XDEBUG_TRACE1_0("going to query rate buffers levels");
    MS_ASSERT((p_limiter->m_video_decoder_fd != -1) && (p_limiter->m_audio_decoder_fd != -1));
    /* uqerying the rate buffers level */
    CDISERVER_QueryRateBuffersLevel(
	p_limiter->m_p_item->GetXconnection(),
	p_limiter->m_video_decoder_fd,
	p_limiter->m_audio_decoder_fd,
	p_limiter->QueryRateBuffersCallback,
	p_limiter);
    } else {
	XDEBUG_WARN1_1("state=%s",LimiterStateToString(p_limiter->m_limiter_state));
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::INJECTION_LIMITER_FILTER::LoadConfiguration(void)
/*!<
  \Description: Loads global params from the configuration manager and perform
  sanity checks
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status = MS_STATUS_OK;
    
    XDEBUG_TRACE1_0("in");       
    
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxRateBufferThreshold",
					       &MaxRateBufferThreshold);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    XDEBUG_TRACE1_1("MaxRateBufferThreshold=%d",
		    MaxRateBufferThreshold);    
    
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("TypicalAudioBitrate",
						 &TypicalAudioBitrate);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    XDEBUG_TRACE1_1("TypicalAudioBitrate=%d",
		    TypicalAudioBitrate);

    XDEBUG_EXIT_POINT:
    return ms_status;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *MSCPP::INJECTION_LIMITER_FILTER::LimiterStateToString(_in_ LIMITER_STATE limiter_state)
/*!<
  \Description: returns a string representation of the INJECTION_LIMITER_STATE
  \Parameters:
  \- limiter_state: a INJECTION_LIMITER_STATE
  \Returns: a string matching the limiter_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LimiterStateToString");
    switch(limiter_state)
    {       
	case E_LIMITER_STATE_INVALID:
	    return "E_LIMITER_STATE_INVALID";
	case E_LIMITER_STATE_PASS_THROUGH:
	    return "E_LIMITER_STATE_PASS_THROUGH";
	case E_LIMITER_STATE_IDLE:
	    return "E_LIMITER_STATE_IDLE";
	case E_LIMITER_STATE_WAIT_DATA_WAS_READ:
	    return "E_LIMITER_STATE_WAIT_DATA_WAS_READ";
 	case E_LIMITER_STATE_WAIT_RATE_BUFFER_SIZE:
	    return "E_LIMITER_STATE_WAIT_RATE_BUFFER_SIZE";
	case E_LIMITER_STATE_CANCELING_READ:
	    return "E_LIMITER_STATE_CANCELING_READ";
	case E_LIMITER_STATE_LAST:
	    return "E_LIMITER_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid LIMITER_STATE to print");
    return "Illegal LIMITER_STATE";
}


const char *MSCPP::INJECTION_LIMITER_FILTER::LimiterEventToString(_in_ LIMITER_EVENT_TYPE limiter_event_type)
/*!<
  \Description: returns a string representation of the LIMITER_EVENT_TYPE
  \Parameters:
  \- limiter_event_type: a LIMITER_EVENT_TYPE
  \Returns: a string matching the limiter_event_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LimiterEventToString");

    switch(limiter_event_type)
    {
	case E_LIMITER_EVENT_TYPE_DATA_WAS_READ:
	    return "E_LIMITER_EVENT_TYPE_DATA_WAS_READ";
        case E_LIMITER_EVENT_TYPE_READ_NEEDED:
	    return "E_LIMITER_EVENT_TYPE_READ_NEEDED";
        case E_LIMITER_EVENT_TYPE_CANCEL_READ_NEEDED:
	    return "E_LIMITER_EVENT_TYPE_CANCEL_READ_NEEDED";        
	case E_LIMITER_EVENT_TYPE_RATE_BUFFER_QUERY_DONE:
	    return "E_LIMITER_EVENT_TYPE_RATE_BUFFER_QUERY_DONE";

	case E_LIMITER_EVENT_TYPE_INVALID:
	case E_LIMITER_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid LIMITER_EVENT_TYPE to print");
	    break;
    }

    return "Illegal LIMITER_EVENT_TYPE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */


