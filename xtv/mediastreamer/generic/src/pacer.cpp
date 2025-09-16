/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h> /* memset */
#include <stddef.h> /* for offsetof */
#include <sys/time.h> /* gettimeofday */ /* TODO: remove after the GetTime server is ready */

extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_port.h"
#include "graphs.h"
}
#include "item.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"
#include "pacer.hpp"

using namespace MSCPP;
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PACER_FILE_ID, "PACER");

#define IS_PAUSED(speed_cmd) (((speed_cmd).speed == 0) && ((speed_cmd).is_key_frame == XFALSE))

#define SYSTEM_TIME_OVERHEAD 5750

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Internal private functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS PACER_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PACER_Init");
    XDEBUG_TRACE3_0("");

/*     ITEM_RegisterFilterJobHandler(MS_JOB_ID_REMOVE_PACING, */
/* 				  E_MS_FILTER_TYPE_PACER, */
/* 				  HandleRemovePacingJob); */

    return MS_STATUS_OK;
}

/*===========================================================================*/
void PACER_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS PACER_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
PACER_FILTER::PACER_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("PACER_Construct");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* initialize fields */

    /* set pointer to item */
    m_p_item = p_item;

    /* init base filter */
    m_type = E_MS_FILTER_TYPE_PACER;
    m_num_items = 0;

    /* init members */
    m_timer.Construct(TimerCallback, this);
    m_max_Mbps = 20;  /* TODO: Get this value from the config file */
    m_allow_reset = XTRUE; /* TODO: Get this value from the config file */
    m_unit_size = 0 ;

    /* set start state */
    m_state = E_PACER_FSM_STATE_STOPPED;

    /* set initial speed */
    m_current_speed_cmd.speed = 1000;
    m_current_speed_cmd.is_key_frame = XFALSE;

    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
    m_current_read_needed.should_consume_all_data = XFALSE;
    m_stream_start_time = 0;
    m_last_packet_time_stamp = 0;
    m_total_bytes_in_current_chunk = 0;
    m_current_speed_cmd.key_frame_display_interval = 0;
    m_current_speed_cmd.p_item = NULL;
    m_current_speed_cmd.is_reverse_blocks = XFALSE;
    m_current_frame_length = 0;
    m_max_lag_in_miliseconds = 0;
    m_local_start_time = 0;
    m_offset_in_frame = 0;
    m_bytes_left_to_read = 0;
    m_num_i_frames_processed = 0;

}

/*===========================================================================*/
PACER_FILTER::~PACER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("PACER_Destruct");
    XDEBUG_TRACE3_1("this= %#x\n", this);

    /* memset(p_this, 0, sizeof(PACER_FILTER)); */
}

/**************************   PRIVATE FUNCS       ****************************/


/*---------------------------------------------------------------------------*/
void PACER_FILTER::AttachFilter(_in_ ITEM        *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void                *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_DEST_PUSH *p_other_dest_push;
    MS_SRC_PUSH *p_other_src_push;

    switch (type) 
    {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item, E_ATTACH_SOURCE_PUSH,
		    (MS_SRC_PUSH*)this);
	    break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(p_item, this);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item, E_ATTACH_DEST_PUSH,
		    (MS_DEST_PUSH*)this);
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MS_SRC_PUSH*)p_other;
	    p_other_src_push->AttachDest(p_item, this);
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::DetachFilter(_in_ ITEM                *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type) 
    {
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
	    MS_ASSERT_ZERO("asfasfasfe");
	    break;
    }
}

#if 0
void PACER_FILTER::HandleRemovePacingJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)

/*!<
  \Description: Handles the MS_JOB_ID_OPEN_AND_CONFIGURE_CHUNK_INPUT job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRemovePacingJob");
    PACER_FILTER *p_pacer = (PACER_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_REMOVE_PACING);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_pacer->CancelPacingMechanism();
	    break;
	case E_JOB_OPERATION_UNDO:
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
    ITEM_JobDone(p_pacer->m_p_item, job_id, MS_STATUS_OK);

}
#endif
/*---------------------------------------------------------------------------*/
MS_FILTER* PACER_FILTER::GetSource(_in_ ITEM         *p_item)
{
    if (m_p_attached_src == XNULL)
    {
	return (MS_FILTER*)XNULL;
    }

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER* PACER_FILTER::GetDest(ITEM         *p_item)
{
    if (m_p_attached_dest == XNULL)
    {
	return (MS_FILTER*)XNULL;
    }

    return m_p_attached_dest->DestPushCast2Filter();
}

/*****************************************************************************\
  \SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void PACER_FILTER::AttachDest(_in_ ITEM     *p_item,
			       _in_ MS_DEST_PUSH *p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::DetachDest(_in_ ITEM   *p_item)
{
    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER* PACER_FILTER::SrcPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::Command(_in_ MS_DEST_PUSH *p_caller,
			    _in_ const SRC_CMD *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
		  (p_command->tag < E_SRC_CMD_LAST_TAG));

    switch(p_command->tag)
    {
        case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    m_p_attached_src->Command(this, p_command);
            break;

        case E_SRC_CMD_SET_POSITION_TAG: /* request change of position */
            MS_ASSERT_ZERO("Set position command not expected");
            break;

/* shali @todo , why not implemented ? need to think it over. */
/* 	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG: */
/* 	    MS_ASSERT_ZERO("Destination finished consuming data command not implemented"); */
/* 	    break; */

	case E_SRC_CMD_REMUX_RESET:
	    MS_ASSERT_ZERO("Remux reset command not expected");
	    break;
	case E_SRC_CMD_HIT_ME:
	    MS_ASSERT_ZERO("Hit me command not expected");
	    break;

	case E_SRC_CMD_FILE_READY:
	    MS_ASSERT_ZERO("File ready command not expected");
	    break;

	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    MS_ASSERT_ZERO("read requeriment command not expected");
	    break;
	case E_SRC_CMD_FRAME_DECODED:
	    MS_ASSERT_ZERO("frame decoded command not expected");
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
            /* Invalid command */
            MS_ASSERT_ZERO("Invalid command");
            break;
        default:
            if (NULL != m_p_attached_src)
            {
                XDEBUG_TRACE1_1("passing command (%d) to src" , p_command->tag);
                m_p_attached_src->Command(this, p_command);
            }
            break;
    }

}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::QueryProp(_in_ MS_DEST_PUSH    *p_caller,
			      _in_ SRC_PUSH_QUERY    *p_query)
{
    m_p_attached_src->QueryProp(this, p_query);
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				 _in_ XULONG size)
{
    XDEBUG_DEFINE_FUNC_INFO("SetThreshold");

    XDEBUG_TRACE1_1("Pacer SRCPush set unit size to %d" , size);
    if (size == 0)
    {
        MS_ASSERT_ZERO("Threshold already is set");
    }
    XDEBUG_TRACE1_1("SHALI: change size to %d " , size);
    /* update the unit size according to the requested threshold */
    m_unit_size = size;

    m_p_attached_src->SetThreshold(this, size);
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::DataWasRead(
    _in_ MS_DEST_PUSH 				*p_caller,
    _in_ MS_STATUS     				 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info)
{
    PACER_FSM_EVENT event;

    /* fire a data was read event to the fsm */
    event.type = E_PACER_FSM_EVENT_TYPE_DATA_WAS_READ;
    event.ms_status = ms_status;
    event.data.p_data_was_read_info = p_info;
    Fsm(event);
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::EmptyBuffersDone(
    _in_ MS_DEST_PUSH 	*p_caller,
    _in_ MS_STATUS  	 ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffersDone");
    XDEBUG_TRACE3_0("IN");

    /* pass upstream */
    m_p_attached_src->EmptyBuffersDone(this, ms_status);
}

/*****************************************************************************\
  \DestPush interface implementation
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
void PACER_FILTER::AttachSource(ITEM  *p_item,
				    MS_SRC_PUSH    *p_src)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    XDEBUG_TRACE3_0("");

    /* make sure no filter is currently attached */
    MS_ASSERT(m_p_attached_src == 0);

    m_p_attached_src = p_src;
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::DetachSource(ITEM    *p_item)
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER* PACER_FILTER::DestPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::Command(MS_SRC_PUSH  *p_caller,
			   const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");

    PACER_FSM_EVENT event;

    XDEBUG_TRACE3_0("");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
		  (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STREAMING_MODE:
	    /* forward command */
	    m_p_attached_dest->Command(this, p_command);
	    break;

        case E_DEST_CMD_SET_SPEED_TAG:
	    /* Fire a set speed event to the fsm */
	    event.type = E_PACER_FSM_EVENT_TYPE_SET_SPEED;
	    event.data.p_set_speed_cmd = p_command;
	    Fsm(event);
            break;
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_STEP_IFRAME:
	    MS_ASSERT_ZERO("command not supported");
	    break;
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
            MS_ASSERT_ZERO("Unexpected Command");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::QueryProp(MS_SRC_PUSH     *p_caller,
				DEST_QUERY      *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");
    XDEBUG_TRACE3_0("");
    /* TODO: implement */

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
		  (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch (p_query->tag)
    {
    case E_DEST_QUERY_TAG_LAST_FILTER_POS:
	case E_DEST_QUERY_TAG_MAX_SPEED:
	case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
	case E_DEST_QUERY_TAG_INTERMEDIATE_BUFFER_PARAMS:
	    /* forward the query */
	    m_p_attached_dest->QueryProp(this, p_query);
		break;
	case E_DEST_QUERY_TAG_FILE_SIZE:
	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TYPE_LAST:
		MS_ASSERT_ZERO("Unexpected Query");
		break;
    }

}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::ReadNeeded(
    MS_SRC_PUSH  			*p_caller,
    const DEST_PUSH_READ_NEEDED_INFO 	*p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushReadNeeded");

    PACER_FSM_EVENT event;

    XDEBUG_TRACE3_7("first packet (%d,%d) start time (%d,%d) "
		    "end time (%d,%d), num bytes %d",
		    XI64Hi(&p_info->header.first_packet_number),
		    XI64Low(&p_info->header.first_packet_number),
		    XI64Hi(&p_info->header.first_packet_time_stamp),
		    XI64Low(&p_info->header.first_packet_time_stamp),
		    XI64Hi(&p_info->header.last_packet_time_stamp),
		    XI64Low(&p_info->header.last_packet_time_stamp),
		    DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header));

    /* fire the read needed event to the fsm */
    event.type = E_PACER_FSM_EVENT_TYPE_READ_NEEDED;
    event.data.p_read_needed_info = p_info;
    Fsm(event);
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
{
    PACER_FSM_EVENT event;

    /* fire the cancel read needed event to the fsm */
    event.type = E_PACER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED;
    Fsm(event);
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
{
    /* forward request to empty buffers */
    m_p_attached_dest->EmptyBuffers(this);
}

/*****************************************************************************\
  \private internal functions implementation
\*****************************************************************************/

/*===========================================================================*/
/* FSM */
/*===========================================================================*/
/*---------------------------------------------------------------------------*/
void PACER_FILTER::Fsm(
    _in_ PACER_FSM_EVENT event)
/*!<
  \Description: FSM of the pacer filter
  \Parameters:
  \- event : the event that occured
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

    XDEBUG_TRACE1_4("IN this= %#x received event %s at state %s at time %d",
		    this,
                    PacerFsmEventToString(event.type),
		    PacerFsmStateToStrings(m_state),
		    MS_PORT_GetTimeInMilli());
#endif

    MS_ASSERT((event.type >= E_PACER_FSM_EVENT_TYPE_INVALID) &&
		  (event.type <= E_PACER_FSM_EVENT_TYPE_LAST));
    switch (event.type)
    {
        case E_PACER_FSM_EVENT_TYPE_INVALID:
	case E_PACER_FSM_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event");
            /*ignore*/
	    break;
        case E_PACER_FSM_EVENT_TYPE_READ_NEEDED:
            HandleEventReadNeeded(event.data.p_read_needed_info);
            break;
	case E_PACER_FSM_EVENT_TYPE_DATA_WAS_READ:
	    HandleEventDataWasRead(event.ms_status,
				   event.data.p_data_was_read_info);
	    break;
	case E_PACER_FSM_EVENT_TYPE_SLEEP_DONE:
	    HandleEventSleepDone();
	    break;
	case E_PACER_FSM_EVENT_TYPE_SET_SPEED:
	    HandleEventSetSpeed(event.data.p_set_speed_cmd);
	    break;
	case E_PACER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED:
	    HandleEventCancelReadNeeded();
	    break;
	case E_PACER_FSM_EVENT_TYPE_CANCEL_PACING:
	    HandleEventCalcelPacing();
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::SetState(
    PACER_FSM_STATE new_state)
/*!<
  \Description: Changes state in the fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetState");

    XDEBUG_TRACE2_3("Changing state from %s to %s at time %d",
                    PacerFsmStateToStrings(m_state),
                    PacerFsmStateToStrings(new_state),
		    MS_PORT_GetTimeInMilli());
    m_state = new_state;
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::HandleEventReadNeeded(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info)
/*!<
  \Description:
  \Parameters:
  \- p_read_needed_info : info describing pushed data.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventReadNeeded");

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT((m_state >= E_PACER_FSM_STATE_INVALID) &&
		  (m_state <= E_PACER_FSM_STATE_LAST));
    switch (m_state)
    {
	case E_PACER_FSM_STATE_PASS_THROUGH:
	    m_p_attached_dest->ReadNeeded(this, p_read_needed_info);

	    break;
	case E_PACER_FSM_STATE_INVALID:
	case E_PACER_FSM_STATE_WAITING_DATA_WAS_READ:
	case E_PACER_FSM_STATE_SLEEPING:
	case E_PACER_FSM_STATE_PAUSING:
	case E_PACER_FSM_STATE_LAST:
	case E_PACER_FSM_STATE_WAITING_PROCESSING_DONE:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
	case E_PACER_FSM_STATE_STOPPED:
	case E_PACER_FSM_STATE_WAITING_READ_NEEDED:
	    /* store the new read needed */
	    m_current_read_needed = *p_read_needed_info;
	    /* prepare the new chunk */
	    PrepareNextUnit();

	    /* If this is the first chunk in the pacing - reset clocks */
	    if (m_state == E_PACER_FSM_STATE_STOPPED)
	    {
		/* if first time - reset pacing */
		ResetPacing(XFALSE);
	    }
	    /*
	       try to resume the pacing -
	       if sleep is required - will set the timer
	       otherwise - will push the unit and wait for data to be read
	    */
	    ResumePacing();
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::HandleEventDataWasRead(
    _in_ MS_STATUS          			 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_data_was_read_info)
/*!<
  \Description:
  \Parameters:
  \- ms_status : status of the data that was read.
  \- p_data_was_read_info : info describing data that was read..
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventDataWasRead");

    XBOOL 	send_data_was_read_to_src = XFALSE ;
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    XDEBUG_TRACE3_0("IN");

    /* if ms_status is bad, jump to end of function */
    XERR_GO(ms_status == MS_STATUS_OK);

    /* all unit should be fully consumed */
    /* TODO: Support situations where not all data was consumed */
    /*Shali @todo this assert occurs , think why */
/*     MS_ASSERT(p_data_was_read_info->processing_done); */

    MS_ASSERT((m_state >= E_PACER_FSM_STATE_INVALID) &&
		  (m_state <= E_PACER_FSM_STATE_LAST));
    switch (m_state)
    {
	case E_PACER_FSM_STATE_INVALID:
	case E_PACER_FSM_STATE_STOPPED:
	case E_PACER_FSM_STATE_WAITING_READ_NEEDED:
	case E_PACER_FSM_STATE_SLEEPING:
	case E_PACER_FSM_STATE_PAUSING:
	case E_PACER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
	case E_PACER_FSM_STATE_WAITING_DATA_WAS_READ:

	    XDEBUG_TRACE1_2("SHALI: data was read received on %d bytes , current header bytes = %d " ,
			    p_data_was_read_info->bytes_read,
			    m_current_read_needed.header.num_bytes);
	    /* reduce the data was read bytes from current read needed bytes */
	    m_bytes_left_to_read -=  p_data_was_read_info->bytes_read;
	    if(m_bytes_left_to_read == 0 )
	    {
		if(p_data_was_read_info->processing_done != XTRUE)
		{
		    MS_ASSERT_ZERO("SHALI: num_bytes is zero , processing_done flag is still false");
		}
		SetState(E_PACER_FSM_STATE_WAITING_READ_NEEDED);
		send_data_was_read_to_src= XTRUE;
	    }
	    else
	    {
		if(p_data_was_read_info->processing_done == XTRUE)
		{
		    XDEBUG_TRACE1_0("SHALI: RECIEVED PROCESSING DONE when still bytes left to read");
		    m_bytes_left_to_read = 0;
		    SetState(E_PACER_FSM_STATE_WAITING_READ_NEEDED);
		    send_data_was_read_to_src= XTRUE;
		}
	    }
	    break;
	case E_PACER_FSM_STATE_PASS_THROUGH:

	    m_p_attached_src->DataWasRead(this,
				ms_status,
				p_data_was_read_info);
	    break;
	case E_PACER_FSM_STATE_WAITING_PROCESSING_DONE:
	    /* reduce the data was read bytes from current read needed bytes */
	    m_bytes_left_to_read -=  p_data_was_read_info->bytes_read;
	    if(m_bytes_left_to_read == 0 )
	    {
		if(p_data_was_read_info->processing_done != XTRUE)
		{
		    MS_ASSERT_ZERO("SHALI: num_bytes is zero , processing_done flag is still false");
		}
		SetState(E_PACER_FSM_STATE_PASS_THROUGH);
		send_data_was_read_to_src= XTRUE;
	    }

	    break;
    }

XDEBUG_EXIT_POINT:
    if(send_data_was_read_to_src)
    {
	data_was_read_info.bytes_read =  m_total_bytes_in_current_chunk;
	data_was_read_info.processing_done = XTRUE;
	/* forward the data was read info to the source */
	m_p_attached_src->DataWasRead(this,
			    ms_status,
			    &data_was_read_info);
    }
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::HandleEventSleepDone()
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventSleepDone");

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT((m_state >= E_PACER_FSM_STATE_INVALID) &&
		  (m_state <= E_PACER_FSM_STATE_LAST));
    switch (m_state)
    {
	case E_PACER_FSM_STATE_INVALID:
	case E_PACER_FSM_STATE_STOPPED:
	case E_PACER_FSM_STATE_WAITING_READ_NEEDED:
	case E_PACER_FSM_STATE_WAITING_DATA_WAS_READ:
	case E_PACER_FSM_STATE_PASS_THROUGH:
	case E_PACER_FSM_STATE_WAITING_PROCESSING_DONE:
	case E_PACER_FSM_STATE_PAUSING:
	case E_PACER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
	case E_PACER_FSM_STATE_SLEEPING:
	    /* try to resume the pacing */
	    ResumePacing();
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::HandleEventSetSpeed(
    _in_ const DEST_CMD *p_set_speed_cmd)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventSetSpeed");

    XBOOL keep_history = XFALSE;

    XDEBUG_TRACE3_0("IN");

    /* if we are running - reset the pacing for the period
       in the previous speed */
    if(m_state ==  E_PACER_FSM_STATE_PASS_THROUGH)
    {
	m_p_attached_dest->Command(this,
			 p_set_speed_cmd);
    }
    else
    {
	if (m_state != E_PACER_FSM_STATE_STOPPED)
	{
	    /*
	       we want to keep the history only if the
	       current and next speed or both smooth
	    */
	    if ((m_current_speed_cmd.is_key_frame == XFALSE) &&
		(p_set_speed_cmd->data.set_speed_data.is_key_frame == XFALSE))
	    {
		keep_history = XTRUE;
	    }
	}

	/* update the speed */
	m_current_speed_cmd = p_set_speed_cmd->data.set_speed_data;
	/* KTAL do the reset regardless of state (used to reset only if
	   state was stopped - @todo we never change the state to stopped!!! */
	ResetPacing(keep_history);

	/* send the speed change command */
	m_p_attached_dest->Command(this, p_set_speed_cmd);

	/* if we were sleeping we may want to wake up and continue */
	if (m_state == E_PACER_FSM_STATE_SLEEPING)
	{
	    m_timer.Cancel();
	}

	/* try to resume */
	if ((m_state == E_PACER_FSM_STATE_SLEEPING) ||
	    (m_state == E_PACER_FSM_STATE_PAUSING))
	{
	    ResumePacing();
	}
    }
}
/*---------------------------------------------------------------------------*/
void PACER_FILTER::HandleEventCancelReadNeeded()
/*!<
  \Description:
  \Parameters:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventCancelReadNeeded");

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    XDEBUG_TRACE3_0("IN");

    MS_ASSERT((m_state >= E_PACER_FSM_STATE_INVALID) &&
		  (m_state <= E_PACER_FSM_STATE_LAST));
    switch (m_state)
    {
	case E_PACER_FSM_STATE_INVALID:
	case E_PACER_FSM_STATE_STOPPED:
	case E_PACER_FSM_STATE_WAITING_READ_NEEDED:
	case E_PACER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;

	case E_PACER_FSM_STATE_SLEEPING:
	case E_PACER_FSM_STATE_PAUSING:

	    if (m_state == E_PACER_FSM_STATE_SLEEPING)
	    {
		/* cancel the timer */
		m_timer.Cancel();
	    }

	    /* change state */
	    /* KTAL SHALI @todo do we need to move to stop state instead
	       of waiting_read_needed ? what about set_speed command ? */
	    SetState(E_PACER_FSM_STATE_WAITING_READ_NEEDED);

	    /* send data was read for zero bytes */
	    data_was_read_info.processing_done = XTRUE;
	    data_was_read_info.bytes_read = 0;
	    m_p_attached_src->DataWasRead(this,
				MS_STATUS_OK,
				&data_was_read_info);
	    break;
	case E_PACER_FSM_STATE_WAITING_PROCESSING_DONE:
	    SetState(E_PACER_FSM_STATE_WAITING_READ_NEEDED);
	case E_PACER_FSM_STATE_PASS_THROUGH:
	case E_PACER_FSM_STATE_WAITING_DATA_WAS_READ:
	    m_p_attached_dest->CancelReadNeeded(this);
	    break;
    }
}

void PACER_FILTER::HandleEventCalcelPacing()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventCalcelPacing");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    MS_ASSERT((m_state >= E_PACER_FSM_STATE_INVALID) &&
		  (m_state <= E_PACER_FSM_STATE_LAST));

    switch (m_state)
    {
	case E_PACER_FSM_STATE_INVALID:
	case E_PACER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
	case E_PACER_FSM_STATE_SLEEPING:
	    /*cancel the timer. forward the readneeded and as we've
	     splitted the header already , wait for processing done event. */
	    /* change state to sleeping */
	    m_timer.Cancel();
	    SetState(E_PACER_FSM_STATE_PASS_THROUGH);
	    data_was_read_info.bytes_read =  0 ;
	    data_was_read_info.processing_done = XTRUE;
	    /* forward the data was read info to the source */
	    m_p_attached_src->DataWasRead(this,
				MS_STATUS_OK,
				&data_was_read_info);

	    break;
	case E_PACER_FSM_STATE_WAITING_DATA_WAS_READ:
	    /*move to waiting for processing dode. */
	    /* change state to sleeping */
	    SetState(E_PACER_FSM_STATE_WAITING_PROCESSING_DONE);
	    break;
	case E_PACER_FSM_STATE_STOPPED:
	case E_PACER_FSM_STATE_PAUSING:
	case E_PACER_FSM_STATE_WAITING_READ_NEEDED:
	    SetState(E_PACER_FSM_STATE_PASS_THROUGH);
	    break;

	case E_PACER_FSM_STATE_WAITING_PROCESSING_DONE:
	    /*do nothing , still waiting for data was read with
	     processing done. */
	    break;
	case E_PACER_FSM_STATE_PASS_THROUGH:
	    /*already in the correct state . do nothing. */
	    break;
    }

}
/*---------------------------------------------------------------------------*/
void PACER_FILTER::ResumePacing()
/*!<
  \Description: Checks the current pacing status.
    If the pacer is ahead of time - will sleep until the next push.
    If the pacer is lagging - will immediately push more data.
    If the pacer is lagging and cannot catch up - will reset the clock
      and may also drop the current chunk (according to its configuration).
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ResumePacing");

    PACING_STATUS pacing_stat;
    int sleep_time;

    XDEBUG_TRACE3_0("IN");


    /* get the sleep time in milliseconds */
    sleep_time = GetSleepTime(&pacing_stat);

    XDEBUG_TRACE1_1("SHALI : sleep time = %d " , sleep_time ) ;
    /* check the current status */
    MS_ASSERT((pacing_stat >= E_PACING_STATUS_INVALID) &&
		  (pacing_stat <= E_PACING_STATUS_LAST));
    switch (pacing_stat)
    {
	case E_PACING_STATUS_INVALID:
	case E_PACING_STATUS_LAGGING_DROPPING_CONTENT:
	case E_PACING_STATUS_LAST:
	    MS_ASSERT_ZERO("Unknown pacing status");
	    /*ignore*/
	    break;

	case E_PACING_STATUS_AHEAD_OF_TIME:

	    XDEBUG_TRACE1_1("SHALI: TIME now is %d", MS_PORT_GetTimeInMilli());

	    /* if we are ahead of time we should sleep until the next push */

	    /* change state to sleeping */
	    SetState(E_PACER_FSM_STATE_SLEEPING);


	    /* set the timer */
	    XDEBUG_TRACE1_2("SHALI:Pacer is sleeping for %d time now is %d",
			    sleep_time
			    , MS_PORT_GetTimeInMilli());
	    m_timer.Set(sleep_time);
	    break;

	case E_PACING_STATUS_LAGGING:
	    /* If we are lagging - we need to push more data */
	    SetState(E_PACER_FSM_STATE_WAITING_DATA_WAS_READ);
	    PushUnit();

	    XDEBUG_TRACE1_0("SHALI: Pacer is lagging");
	    break;

	case E_PACING_STATUS_LAGGING_RESETING_CLOCK:
	    /* we are lagging to much - reset the clock and push the next unit */
	    ResetPacing(XFALSE);

	    XDEBUG_TRACE1_0("Pacer is lagging too much - resetting pacing");
	    SetState(E_PACER_FSM_STATE_WAITING_DATA_WAS_READ);
 	    PushUnit();
	    break;

	case E_PACING_STATUS_STOPPED:
	    /* change state to sleep until further notice */
	    SetState(E_PACER_FSM_STATE_PAUSING);

	    /* no need to set the clock - sleeping indifinitely */
	    XDEBUG_TRACE1_0("Pacer is stopped - sleeping indifinitely");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::PushUnit()
/*!<
  \Description: Pushes the next unit.
    If there is discontinuity and we are in smooth - will reset the timer
    If we are in i-frames only - will update the current ofsset in the i-frame.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PushUnit");

    XLONG temp;

    MS_ASSERT((m_current_read_needed.header.packet_bytes_data
		   + m_current_read_needed.header.garbage_bytes_after)
		  > 0);

    /* reset pacing if there is a discontinuity in smooth -
       this might hapeen for example after set position */
    if ((m_current_speed_cmd.is_key_frame == XFALSE) &&
	(m_current_read_needed.header.is_discontinuity))
    {
	ResetPacing(XFALSE);
    }

    /* store the time stamp of the last packet pushed */
    XI64GetLong(&m_current_read_needed.header.last_packet_time_stamp,
		&temp, &m_last_packet_time_stamp);
    MS_ASSERT(temp == 0);

    /* if i-frames mode, update the offset in the frame */
    if (m_current_speed_cmd.is_key_frame)
    {
	m_offset_in_frame +=
	    m_current_read_needed.header.packet_bytes_data;
	if (m_current_read_needed.header.is_end_of_key_frame)
	{
	    m_num_i_frames_processed++;
	}
    }

    /* push the data */
    m_p_attached_dest->ReadNeeded(this,
			&m_current_read_needed);
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::ResetPacing(
    _in_ XBOOL        keep_history)
/*!<
  \Description: Resets the pacing.
    If keep_history is true - will take into account the current status (lag
    or ahead of time). Otherwise will start restart the pacing now.
  \Parameters:
  \- keep_history : defines whether the pacer will take into account the
    previous preiod or not.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ResetPacing");

    int stream_time_diff;
    int current_time_diff;
    int expected_time_diff;

    XDEBUG_TRACE1_1("Resting PACING keep_history %d", keep_history);

    if (keep_history)
    {
	/* if we want to keep the history - adjust the stream time diff
	   to match the whole period spent in the previous speed.

	   stream_time_diff is the diff in the time stamp of the last packet
  	     pushed and the stream start time.
	   current_time_diff is the diff in time from the last reset.
	   expected_time_diff is the expected diff from the last reset.
	*/
	stream_time_diff = GetStreamTimeDiff();
	current_time_diff = GetCurrentTimeDiff();
	expected_time_diff = GetExpectedTimeDiff();

	/* update the stream start time if we advanced */
	if (stream_time_diff > 0)
	{
	    MS_ASSERT(expected_time_diff > 0);

	    XDEBUG_TRACE2_2("Keeping history. stream_time_diff = %d, current_time_diff = %d",
			    stream_time_diff, current_time_diff);

/* 	    m_stream_start_time = GetNextPacketTime() - */
/* 		stream_time_diff * (expected_time_diff - current_time_diff) / expected_time_diff; */

	    /* adnvace the start time to the end of the previous period */
	    m_stream_start_time += (current_time_diff * stream_time_diff) /
		expected_time_diff;

	}
    }
    else
    {
	/* otherwise - lose history and update the
	   stream start time to the time of the last packet sent */
	m_stream_start_time = GetNextPacketTime();
    }

    /* in any case reset the i-frames counter and set the current time to now */
    m_num_i_frames_processed = 0;
    m_local_start_time = MS_PORT_GetTimeInMilli();
}

/*---------------------------------------------------------------------------*/
XULONG PACER_FILTER::GetNextPacketTime()
/*!<
  \Description: Get the time of the next packet
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XULONG current_packet_time = 0;
    XLONG temp;

    if ((m_current_read_needed.header.num_bytes +
	m_current_read_needed.header.num_bytes_aux) == 0)
    {
	current_packet_time = m_last_packet_time_stamp+1;
    }
    else
    {

        /* TODO: Make sure the conversion to 32 bit is OK */
	XI64GetLong(
	    &m_current_read_needed.header.first_packet_time_stamp,
	    &temp,
	    &current_packet_time);
    }

    return current_packet_time;
}

/*---------------------------------------------------------------------------*/
int PACER_FILTER::GetStreamTimeDiff()
/*!<
  \Description: Get the diff in millis from the stream start time and the
    time of the last packet.
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    return m_last_packet_time_stamp - m_stream_start_time;
}

/*---------------------------------------------------------------------------*/
int PACER_FILTER::GetCurrentTimeDiff()
/*!<
  \Description: Get the actual time in milli spent since the last reset.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    return MS_PORT_GetTimeInMilli() - m_local_start_time;
}

/*---------------------------------------------------------------------------*/
int PACER_FILTER::GetExpectedTimeDiff()
/*!<
  \Description: Get the time that the stream should have advanced since
    the last reset.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetExpectedTimeDiff");

    /* in paused mode - we are always on time */
    int time_diff = 0 ;
    if (IS_PAUSED(m_current_speed_cmd))
    {
	return GetCurrentTimeDiff();
    }
    else if (m_current_speed_cmd.is_key_frame == XFALSE) /* smooth */
    {
	XDEBUG_TRACE1_4("SMOOTH : last packet time = %d, stream start time = %d, speed = %d, expected time diff = %d",
			m_last_packet_time_stamp,
			m_stream_start_time,
			m_current_speed_cmd.speed,
			((XLONG)m_last_packet_time_stamp - m_stream_start_time) *
			1000/m_current_speed_cmd.speed);

	/* return the stream time diff scaled according to the current speed */
	return (((XLONG)(m_last_packet_time_stamp - m_stream_start_time)) *
	    1000)/m_current_speed_cmd.speed;
    }
    else /* i-frames only */
    {
	/*
	   calculate expected time diff:
	   expected_time_diff =
	        (num_i_frames_processed * 1000 / key_frame_per_sec) +
  	        ((offset_in_frame * 1000) / (current_frame_length / key_frame_per_sec))
	   where key_frame_per_sec = (1000 / key_frame_display_interval)
	*/
	time_diff = ((m_num_i_frames_processed * 1000) /
		(1000 / m_current_speed_cmd.key_frame_display_interval)) +
 	    ((m_offset_in_frame * 1000) /
	     ((1000 / m_current_speed_cmd.key_frame_display_interval) * m_current_frame_length));

	XDEBUG_TRACE1_2("I-Frame, processing I-Frame [%d], return time [%d] ", m_num_i_frames_processed,
			 time_diff);

	return time_diff ;
    }
}

/*---------------------------------------------------------------------------*/
int PACER_FILTER::GetSleepTime(
    _out_ PACING_STATUS *p_status)
/*!<
  \Description: Get the sleep time (can be negative if we are ahead of time,
    and the status of the pacing.
  \Parameters:
  ]- p_status : will store the status of the pacing
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetSleepTime");

    int expected_time_diff = 0;
    int current_time_diff  = 0 ;
    int time_diff 	   = 0 ;
    static int system_overhead = SYSTEM_TIME_OVERHEAD ;
    current_time_diff = GetCurrentTimeDiff()  ;
    /* if paused return stopped status */
    if (IS_PAUSED(m_current_speed_cmd))
    {
	*p_status = E_PACING_STATUS_STOPPED;
    }
    else
    {
	/*
	   otherwise return the difference between the expected and
	   current time diff
	*/
	expected_time_diff = GetExpectedTimeDiff();
	/*@hack,  we need to give extra SYSTEM_TIME_OVERHEAD mili to handle the job*/
	time_diff = expected_time_diff - current_time_diff -system_overhead;
/* 	if(system_overhead != 0 )  */
/* 	    system_overhead -= 1000;  */

	if(time_diff <0)
	{
	    time_diff = 0 ;
	}
	XDEBUG_TRACE1_3("Shali: expected_time_diff is %d current_time_diff is %d , expected-current = %d\n",
			expected_time_diff, current_time_diff ,
			time_diff);

	if ((time_diff) > 0)
	{
	    XDEBUG_TRACE1_0("status E_PACING_STATUS_AHEAD_OF_TIME");
	    *p_status = E_PACING_STATUS_AHEAD_OF_TIME;
	}
	else
	{
	    XDEBUG_TRACE1_0("status E_PACING_STATUS_LAGGING");
	    *p_status = E_PACING_STATUS_LAGGING;
	}
	/* TODO: add support for all types of pacing statuses */

	/* sanity check - sleep should not be longer than one 100 sec */
	MS_ASSERT((time_diff) < 100000);
    }
    return time_diff;
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::TimerCallback(
    _in_ TIMER_EVENT event,
    _in_ void *p_timer_owner)
/*!<
  \Description: Callback of the timer - will fire a sleep done event to the fsm
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TimerCallback");

    PACER_FSM_EVENT fsm_event;
    PACER_FILTER  *p_pacer = (PACER_FILTER*)p_timer_owner;

    XDEBUG_TRACE3_0("IN");

    /* fire the event if ticked, otherwise ignore */
    if (event == E_TIMER_EVENT_TICKED)
    {
	fsm_event.type = E_PACER_FSM_EVENT_TYPE_SLEEP_DONE;
	p_pacer->Fsm(fsm_event);
    }
}

/*---------------------------------------------------------------------------*/
void PACER_FILTER::PrepareNextUnit()
/*!<
  \Description: Chops the current read needed to the size which will be pushed
    All other data will be repushed in next round again by the source)
    If we are starting a new i-frame - update i-frame counters.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareNextUnit");

    DEST_CONTENT_HEADER header_after_split;
    XULONG 		split_point;

    XDEBUG_TRACE1_0("SHALI: In Prepare Next Unit. ");
    /*@todo shali to understand the trick logic ...*/
    if (m_current_read_needed.header.is_begin_of_key_frame)
    {
	XDEBUG_TRACE3_1("Pacing new I-frame, frame length is %d",
			m_current_read_needed.header.packet_bytes_data);
	/* if starting a new i-frame, update the current frame params */
	m_current_frame_length =
	    m_current_read_needed.header.packet_bytes_data;
	m_offset_in_frame = 0;
    }

    /* split if required */
    if (m_current_read_needed.header.packet_bytes_data >= m_unit_size)
    {
	/* split the header to create the header for the data we intend to push */
	split_point = m_unit_size +
	    m_current_read_needed.header.garbage_bytes_before;

	XDEBUG_TRACE1_2("SHALI: In Prepare Next Unit. split point = %d packet size = %d",
			split_point ,
			m_p_item->GetPacketSize());
	MSUTILS::SplitHeader(&m_current_read_needed.header,
			    m_p_item->GetPacketSize(),
			    split_point,
			    &header_after_split,
			    (DEST_CONTENT_HEADER*)XNULL);
	XDEBUG_TRACE1_1("SHALI: 1: AFTER split_point  header after split = %s",
			MSUTILS::HeaderToString(&header_after_split));

	m_current_read_needed.header = header_after_split;

    }
    m_total_bytes_in_current_chunk = m_bytes_left_to_read =
	DESTINATION_HEADER_GET_TOTAL_BYTES(m_current_read_needed.header);
    XDEBUG_TRACE1_1("SHALI: m_total_bytes_in_current_chunk. = %d ",
			m_total_bytes_in_current_chunk);

    if(m_current_read_needed.header.num_bytes >=
       m_total_bytes_in_current_chunk)
    {

        /* update the read needed info to match the header */
	m_current_read_needed.header.num_bytes =
	    m_total_bytes_in_current_chunk;

	m_current_read_needed.header.num_bytes_aux = 0 ;
    }
    else
    {
	m_current_read_needed.header.num_bytes_aux =
	    m_total_bytes_in_current_chunk -
	    m_current_read_needed.header.num_bytes;
    }
}

/* TODO: remove GetTimeInMill after the GetTime server is ready */
/*
   design remarks:
   Reasons for the pacer to be separated from the buffer pump:
     1. Make the pacing as close as possible to the output.
     2. Shrink the buffer pump to inlucde only the necessary functionlity

   Resonse for the pacer to be a filter and not an object
     1. Avoid repeating the FSM
     2. Avoid parsing of headers and control of adresses in the output filters
     3. Pacing is closely coupled with the currently processed header.
     4. speed change or must be synced with the pumping.
     5. If pacing features are supplied as a library, all filter that require
        pacing would have to preform sectioning of the chunk to small pieces.
*/

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *PACER_FILTER::PacerFsmEventToString(_in_ PACER_FSM_EVENT_TYPE pacer_fsm_event_type)
/*!<
  \Description: returns a string representation of a PACER_FSM_EVENT_TYPE
  \Parameters:
  \- pacer_fsm_event_type : a PACER_FSM_EVENT_TYPE
  \Returns: a string matching the pacer_fsm_event_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PacerFsmEventToString");

    switch(pacer_fsm_event_type)
    {
	case E_PACER_FSM_EVENT_TYPE_INVALID:
	    return "E_PACER_FSM_EVENT_TYPE_INVALID";
        case E_PACER_FSM_EVENT_TYPE_READ_NEEDED:
            return "E_PACER_FSM_EVENT_TYPE_READ_NEEDED";
        case E_PACER_FSM_EVENT_TYPE_DATA_WAS_READ:
            return "E_PACER_FSM_EVENT_TYPE_DATA_WAS_READ";
        case E_PACER_FSM_EVENT_TYPE_SLEEP_DONE:
            return "E_PACER_FSM_EVENT_TYPE_SLEEP_DONE";
        case E_PACER_FSM_EVENT_TYPE_SET_SPEED:
            return "E_PACER_FSM_EVENT_TYPE_SET_SPEED";
        case E_PACER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED:
            return "E_PACER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED";
	case E_PACER_FSM_EVENT_TYPE_CANCEL_PACING:
	    return "E_PACER_FSM_EVENT_TYPE_CANCEL_PACING";
        case E_PACER_FSM_EVENT_TYPE_LAST:
            return "E_PACER_FSM_EVENT_TYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid PACER_FSM_EVENT_TYPE to print");
    return "Illegal PACER_FSM_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *PACER_FILTER::PacerFsmStateToStrings(_in_ PACER_FSM_STATE pacer_fsm_state)
/*!<
  \Description: returns a string representation of a PACER_FSM_STATE
  \Parameters:
  \- pacer_fsm_state : a PACER_FSM_STATE
  \Returns: a string matching the pacer_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PacerFsmStateToStrings");
    switch(pacer_fsm_state)
    {
        case E_PACER_FSM_STATE_STOPPED:
            return "E_PACER_FSM_STATE_STOPPED";
        case E_PACER_FSM_STATE_WAITING_READ_NEEDED:
            return "E_PACER_FSM_STATE_WAITING_READ_NEEDED";
        case E_PACER_FSM_STATE_WAITING_DATA_WAS_READ:
            return "E_PACER_FSM_STATE_WAITING_DATA_WAS_READ";
	case E_PACER_FSM_STATE_WAITING_PROCESSING_DONE:
	    return "E_PACER_FSM_STATE_WAITING_PROCESSING_DONE";
        case E_PACER_FSM_STATE_SLEEPING:
            return "E_PACER_FSM_STATE_SLEEPING";
        case E_PACER_FSM_STATE_PAUSING:
            return "E_PACER_FSM_STATE_PAUSING";
	case E_PACER_FSM_STATE_PASS_THROUGH:
	    return "E_PACER_FSM_STATE_PASS_THROUGH";
        case E_PACER_FSM_STATE_LAST:
            return "E_PACER_FSM_STATE_LAST";
	case E_PACER_FSM_STATE_INVALID:
	    return "E_PACER_FSM_STATE_INVALID";
    }

    MS_ASSERT_ZERO("Invalid PACER_FSM_STATE to print");
    return "Illegal PACER_FSM_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

