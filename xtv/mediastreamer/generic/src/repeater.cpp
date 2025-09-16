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
#include "config_mgr.h"
}

#include "item.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"
#include "repeater.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_REPEATER_FILE_ID, "REPEATER");

/*****************************************************************************\
  \Static Variables
\*****************************************************************************/

XLONG REPEATER_FILTER::RepeaterSleepTimeBetweenCycles;
XLONG REPEATER_FILTER::RepeaterNumberOfBytesPerCycle;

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
MS_STATUS REPEATER_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("REPEATER_Init");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("");

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_REPEATER_STOP_REPEATING,
				  E_MS_FILTER_TYPE_REPEATER,
				  HandleStopRepeatingJob);

    ms_status = LoadConfiguration();

    return ms_status;
}

/*===========================================================================*/
void REPEATER_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS REPEATER_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
REPEATER_FILTER::REPEATER_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("REPEATER_Construct");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* initialize fields */

    /* set pointer to item */
    m_p_item = p_item;

    /* init base filter */
    m_type = E_MS_FILTER_TYPE_REPEATER;
    m_num_items = 0;

    /* init members */
    m_timer.Construct(TimerCallback, this);
    m_num_bytes_to_cycle = RepeaterNumberOfBytesPerCycle;
/*     m_max_Mbps = 20;  /\* TODO: Get this value from the config file *\/ */

    /* set start state */
/*     m_state = E_REPEATER_FSM_STATE_PASS_THROUGH; */
    m_state = E_REPEATER_FSM_STATE_CYCLING;

	/*this variable will set to false on RN*/
	m_processing_done=XTRUE;

}

/*===========================================================================*/
REPEATER_FILTER::~REPEATER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("REPEATER_Destruct");
    XDEBUG_TRACE3_1("this= %#x\n", this);

    /* memset(p_this, 0, sizeof(REPEATER_FILTER)); */
}

/**************************   PRIVATE FUNCS       ****************************/


/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::AttachFilter(_in_ ITEM        *p_item,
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
void REPEATER_FILTER::DetachFilter(_in_ ITEM                *p_item,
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
	    MS_ASSERT_ZERO("asfasfasfe");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::HandleStopRepeatingJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)

/*!<
  \Description: Handles the MS_JOB_ID_REPEATER_STOP_REPEATING job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleStopRepeatingJob");
    REPEATER_FILTER *p_repeater = (REPEATER_FILTER*)p_user_data;
    REPEATER_FSM_EVENT event;

    MS_ASSERT(job_id == MS_JOB_ID_REPEATER_STOP_REPEATING);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* fire the stop repeating event to the fsm */
	    event.type = E_REPEATER_FSM_EVENT_TYPE_STOP_REPEATING;
	    p_repeater->Fsm(event);
	    break;
	case E_JOB_OPERATION_UNDO:
	    /* fire the start repeating event to the fsm */
	    event.type = E_REPEATER_FSM_EVENT_TYPE_START_REPEATING;
	    p_repeater->Fsm(event);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
MS_FILTER* REPEATER_FILTER::GetSource(_in_ ITEM         *p_item)
{
    if (m_p_attached_src == XNULL)
    {
	return (MS_FILTER*)XNULL;
    }

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER* REPEATER_FILTER::GetDest(ITEM         *p_item)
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
void REPEATER_FILTER::AttachDest(_in_ ITEM     *p_item,
			       _in_ MS_DEST_PUSH *p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::DetachDest(_in_ ITEM   *p_item)
{
    m_p_attached_dest = (MS_DEST_PUSH*)XNULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER* REPEATER_FILTER::SrcPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::Command(_in_ MS_DEST_PUSH *p_caller,
			    _in_ const SRC_CMD *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));
    

    m_p_attached_src->Command(this, p_command);
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::QueryProp(_in_ MS_DEST_PUSH    *p_caller,
			      _in_ SRC_PUSH_QUERY    *p_query)
{
    m_p_attached_src->QueryProp(this, p_query);
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::SetThreshold(_in_ MS_DEST_PUSH 	*p_caller,
					  _in_ XULONG 		 size)
{
    m_p_attached_src->SetThreshold(this, size);
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::DataWasRead(
    _in_ MS_DEST_PUSH 				*p_caller,
    _in_ MS_STATUS     				 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info)
{
    REPEATER_FSM_EVENT event;

    /* fire a data was read event to the fsm */
    event.type = E_REPEATER_FSM_EVENT_TYPE_DATA_WAS_READ;
    event.ms_status = ms_status;
    event.data.p_data_was_read_info = p_info;
    Fsm(event);
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::EmptyBuffersDone(
    _in_ MS_DEST_PUSH 	*p_caller,
    _in_ MS_STATUS  	 ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffersDone");
    XDEBUG_TRACE3_0("IN");

    REPEATER_FSM_EVENT event;

    /* fire a data was read event to the fsm */
    event.type = E_REPEATER_FSM_EVENT_TYPE_EMPTY_BUFFERS_DONE;
    event.ms_status = ms_status;
    Fsm(event);
}

/*****************************************************************************\
  \DestPush interface implementation
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::AttachSource(ITEM  *p_item,
				    MS_SRC_PUSH    *p_src)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    XDEBUG_TRACE3_0("");

    /* make sure no filter is currently attached */
    MS_ASSERT(m_p_attached_src == 0);

    m_p_attached_src = p_src;
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::DetachSource(ITEM    *p_item)
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER* REPEATER_FILTER::DestPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::Command(MS_SRC_PUSH  *p_caller,
				     const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");

    XDEBUG_TRACE3_0("");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
		  (p_command->tag < E_DEST_CMD_LAST_TAG));

    /* forward command */
    m_p_attached_dest->Command(this, p_command);
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::QueryProp(MS_SRC_PUSH     *p_caller,
				DEST_QUERY      *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");
    XDEBUG_TRACE3_0("");
    /* TODO: implement */

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
		  (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    /* forward the query */
    m_p_attached_dest->QueryProp(this, p_query);
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::ReadNeeded(
    MS_SRC_PUSH  			*p_caller,
    const DEST_PUSH_READ_NEEDED_INFO 	*p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushReadNeeded");

    REPEATER_FSM_EVENT event;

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
    event.type = E_REPEATER_FSM_EVENT_TYPE_READ_NEEDED;
    event.data.p_read_needed_info = p_info;
    Fsm(event);
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
{
    REPEATER_FSM_EVENT event;

    /* fire the cancel read needed event to the fsm */
    event.type = E_REPEATER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED;
    Fsm(event);
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
{
    /* forward request to empty buffers */
    m_p_attached_dest->EmptyBuffers(this);
}

/*****************************************************************************\
  \private internal functions implementation
\*****************************************************************************/

/* #if 0 */
/* void REPEATER_FILTER::CancelPacingMechanism() */
/* { */
/*     REPEATER_FSM_EVENT event; */

/*     /\* fire the cancel read needed event to the fsm *\/ */
/*     event.type = E_REPEATER_FSM_EVENT_TYPE_CANCEL_PACING; */
/*     Fsm(event); */

/* } */
/* #endif */


/*===========================================================================*/
/* FSM */
/*===========================================================================*/
/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::Fsm(_in_ REPEATER_FSM_EVENT event)
/*!<
  \Description: FSM of the repeater filter
  \Parameters:
  \- event : the event that occured
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

    XDEBUG_TRACE1_4("IN this= %#x received event %s at state %s at time %d",
		    this,
                    RepeaterFsmEventToString(event.type),
		    RepeaterFsmStateToStrings(m_state),
		    MS_PORT_GetTimeInMilli());
#endif

    MS_ASSERT((event.type >= E_REPEATER_FSM_EVENT_TYPE_INVALID) &&
		  (event.type <= E_REPEATER_FSM_EVENT_TYPE_LAST));
    switch (event.type)
    {
        case E_REPEATER_FSM_EVENT_TYPE_INVALID:
	case E_REPEATER_FSM_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event");
            /*ignore*/
	    break;
	case E_REPEATER_FSM_EVENT_TYPE_START_REPEATING:
	    HandleEventStartRepeating();
	    break;
	case E_REPEATER_FSM_EVENT_TYPE_STOP_REPEATING:
	    HandleEventStopRepeating();
	    break;
        case E_REPEATER_FSM_EVENT_TYPE_READ_NEEDED:
            HandleEventReadNeeded(event.data.p_read_needed_info);
            break;
	case E_REPEATER_FSM_EVENT_TYPE_DATA_WAS_READ:
	    HandleEventDataWasRead(event.ms_status,
				   event.data.p_data_was_read_info);
	    break;
	case E_REPEATER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED:
	    HandleEventCancelReadNeeded();
	    break;
	case E_REPEATER_FSM_EVENT_TYPE_SLEEP_DONE:
	    HandleEventSleepDone();
	    break;	    
	case E_REPEATER_FSM_EVENT_TYPE_EMPTY_BUFFERS_DONE:
	    HandleEventEmptyBuffersDone(event.ms_status);
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::SetState(
    REPEATER_FSM_STATE new_state)
/*!<
  \Description: Changes state in the fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetState");

    XDEBUG_TRACE2_3("Changing state from %s to %s at time %d",
                    RepeaterFsmStateToStrings(m_state),
                    RepeaterFsmStateToStrings(new_state),
		    MS_PORT_GetTimeInMilli());
    m_state = new_state;
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::HandleEventReadNeeded(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info)
/*!<
  \Description:
  \Parameters:
  \- p_read_needed_info : info describing pushed data.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventReadNeeded");

    XDEBUG_TRACE2_0("IN");

    MS_ASSERT((m_state >= E_REPEATER_FSM_STATE_INVALID) &&
		  (m_state <= E_REPEATER_FSM_STATE_LAST));

    /* lower the processing done flag */
    m_processing_done = XFALSE;
    
    switch (m_state)
    {
	case E_REPEATER_FSM_STATE_PASS_THROUGH:
	    m_p_attached_dest->ReadNeeded(this, p_read_needed_info);
	    break;
	    
	case E_REPEATER_FSM_STATE_CYCLING:
	    m_num_bytes_to_cycle -=
		(p_read_needed_info->header.num_bytes +
		 p_read_needed_info->header.num_bytes_aux);
	    
	    XDEBUG_TRACE2_1("cycling, num bytes left to cycle %d", m_num_bytes_to_cycle);
	    /* if reached end of cycle */
	    if (m_num_bytes_to_cycle <= 0)
	    {
		SetState(E_REPEATER_FSM_STATE_ENDING_CYCLE);		
	    }
	    m_p_attached_dest->ReadNeeded(this, p_read_needed_info);
	    break;

	case E_REPEATER_FSM_STATE_INVALID:
	case E_REPEATER_FSM_STATE_ENDING_CYCLE:
	case E_REPEATER_FSM_STATE_SLEEPING:
	case E_REPEATER_FSM_STATE_CANCELLING_READ:
	case E_REPEATER_FSM_STATE_EMPTYING_BUFFER:
	case E_REPEATER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::HandleEventDataWasRead(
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

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    XDEBUG_TRACE2_2("bytes_read %d, processing_done %s",
		    p_data_was_read_info->bytes_read,
		    XBOOL_TO_STRING(p_data_was_read_info->processing_done));

    MS_ASSERT((m_state >= E_REPEATER_FSM_STATE_INVALID) &&
		  (m_state <= E_REPEATER_FSM_STATE_LAST));

    /* set the processing done flag */
    m_processing_done = p_data_was_read_info->processing_done;
    
    switch (m_state)
    {
	case E_REPEATER_FSM_STATE_PASS_THROUGH:
	    
	    m_p_attached_src->DataWasRead(this,
					  ms_status,
					  p_data_was_read_info);
	    break;

 	case E_REPEATER_FSM_STATE_CYCLING:
	    data_was_read_info.bytes_read      = 0;
	    data_was_read_info.processing_done = XFALSE;	    
	    m_p_attached_src->DataWasRead(this,
					  ms_status,
					  &data_was_read_info);
	    break;

	case E_REPEATER_FSM_STATE_ENDING_CYCLE:
	    /* if ms_status is bad, pass it on as is */
	    XDEBUG_ASSERT (ms_status == MS_STATUS_OK);
	    if (ms_status != MS_STATUS_OK)
	    {
		m_p_attached_src->DataWasRead(this,
					      ms_status,
					      p_data_was_read_info);
	    }
	    /* good status */
	    else if(m_processing_done) /* ended cycle data */
	    {
		XDEBUG_TRACE2_1("cycle ended, going to sleep for %d milli",
				RepeaterSleepTimeBetweenCycles);
		SetState(E_REPEATER_FSM_STATE_SLEEPING);
		/* set the timer */
		m_timer.Set(RepeaterSleepTimeBetweenCycles);
	    }
	    break;

	case E_REPEATER_FSM_STATE_CANCELLING_READ:
	    MS_ASSERT(m_processing_done == XTRUE);
	    SetState(E_REPEATER_FSM_STATE_CYCLING);
	    /* reset number of bytes to cycle */
	    m_num_bytes_to_cycle = RepeaterNumberOfBytesPerCycle;

	    data_was_read_info.bytes_read      = 0;
	    data_was_read_info.processing_done = XTRUE;
	    m_p_attached_src->DataWasRead(this,
					  ms_status,
					  &data_was_read_info);
	    break;

	case E_REPEATER_FSM_STATE_INVALID:
	case E_REPEATER_FSM_STATE_SLEEPING:
	case E_REPEATER_FSM_STATE_EMPTYING_BUFFER:
	case E_REPEATER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::HandleEventCancelReadNeeded()
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventCancelReadNeeded");

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    XDEBUG_TRACE2_0("");

    MS_ASSERT((m_state >= E_REPEATER_FSM_STATE_INVALID) &&
		  (m_state <= E_REPEATER_FSM_STATE_LAST));
    
    switch (m_state)
    {
	case E_REPEATER_FSM_STATE_PASS_THROUGH:	   
	    m_p_attached_dest->CancelReadNeeded(this);
	    break;

 	case E_REPEATER_FSM_STATE_CYCLING:
	case E_REPEATER_FSM_STATE_ENDING_CYCLE:
	    SetState(E_REPEATER_FSM_STATE_CANCELLING_READ);
	    if (!m_processing_done)
	    {
		XDEBUG_TRACE1_0("processing done = false. passing cancel read needed request to Display Filter");
		m_p_attached_dest->CancelReadNeeded(this);
	    }
	    else /*we got processing done - no need to pass cancel read needed to Display Chunk */
	    {
		XDEBUG_TRACE1_0("processing done = true. no need to pass cancel read needed to Display Chunk. returning DataWasRead to BufferPump ");
		SetState(E_REPEATER_FSM_STATE_CYCLING);
		data_was_read_info.bytes_read      = 0;
		data_was_read_info.processing_done = XTRUE;
		m_p_attached_src->DataWasRead(this,
					      MS_STATUS_OK,
					      &data_was_read_info);
	    }
	    break;

	case E_REPEATER_FSM_STATE_SLEEPING:
	    SetState(E_REPEATER_FSM_STATE_CYCLING);
	    /* reset number of bytes to cycle */
	    m_num_bytes_to_cycle = RepeaterNumberOfBytesPerCycle;

	    XDEBUG_TRACE2_0("cancelling timer and reporting data was read");
	    /* cancel timer */
	    m_timer.Cancel();
	    /* send data was read */
	    data_was_read_info.bytes_read      = 0;
	    data_was_read_info.processing_done = XTRUE;
	    m_p_attached_src->DataWasRead(this,
					  MS_STATUS_OK,
					  &data_was_read_info);
	    break;

	case E_REPEATER_FSM_STATE_INVALID:
	case E_REPEATER_FSM_STATE_CANCELLING_READ:
	case E_REPEATER_FSM_STATE_EMPTYING_BUFFER:
	case E_REPEATER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::HandleEventSleepDone()
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventSleepDone");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    
    XDEBUG_TRACE2_0("IN");

    MS_ASSERT((m_state >= E_REPEATER_FSM_STATE_INVALID) &&
		  (m_state <= E_REPEATER_FSM_STATE_LAST));

    switch (m_state)
    {
	case E_REPEATER_FSM_STATE_SLEEPING:
	    SetState(E_REPEATER_FSM_STATE_CYCLING);
	    /* reset number of bytes to cycle */
	    m_num_bytes_to_cycle = RepeaterNumberOfBytesPerCycle;

	    /* set flags so that source will re-start cycle */
	    data_was_read_info.bytes_read = 0;
	    data_was_read_info.processing_done = XTRUE;
	    /* send data was read info to the source */
	    m_p_attached_src->DataWasRead(this,
					  MS_STATUS_OK,
					  &data_was_read_info);	    
	    break;

	case E_REPEATER_FSM_STATE_INVALID:
	case E_REPEATER_FSM_STATE_CYCLING:
	case E_REPEATER_FSM_STATE_ENDING_CYCLE:
	case E_REPEATER_FSM_STATE_PASS_THROUGH:
	case E_REPEATER_FSM_STATE_CANCELLING_READ:
	case E_REPEATER_FSM_STATE_EMPTYING_BUFFER:
	case E_REPEATER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::HandleEventEmptyBuffersDone(MS_STATUS ms_status)
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventEmptyBuffersDone");
    
    XDEBUG_TRACE2_0("IN");

    MS_ASSERT((m_state >= E_REPEATER_FSM_STATE_INVALID) &&
		  (m_state <= E_REPEATER_FSM_STATE_LAST));

    switch (m_state)
    {
	case E_REPEATER_FSM_STATE_CYCLING:
		/*No need to check assert for m_processing_done because itss not recived as part of emptybufferdone*/
	    /*MS_ASSERT(m_processing_done == XTRUE);*/
	    m_p_attached_src->EmptyBuffersDone(this, ms_status);
	    break;

	case E_REPEATER_FSM_STATE_EMPTYING_BUFFER:
	    SetState(E_REPEATER_FSM_STATE_PASS_THROUGH);	    
	    /* notify that job has completed */
	    m_p_item->JobDone(
		MS_JOB_ID_REPEATER_STOP_REPEATING,
		MS_STATUS_OK);
	    break;
	case E_REPEATER_FSM_STATE_PASS_THROUGH:
	    m_p_attached_src->EmptyBuffersDone(this, ms_status);
	    break;
	case E_REPEATER_FSM_STATE_INVALID:
	case E_REPEATER_FSM_STATE_ENDING_CYCLE:
	case E_REPEATER_FSM_STATE_CANCELLING_READ:
	case E_REPEATER_FSM_STATE_SLEEPING:
	case E_REPEATER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::HandleEventStartRepeating()
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventStartRepeating");
    
    XDEBUG_TRACE3_0("IN");

    MS_ASSERT((m_state >= E_REPEATER_FSM_STATE_INVALID) &&
		  (m_state <= E_REPEATER_FSM_STATE_LAST));

    switch (m_state)
    {
	case E_REPEATER_FSM_STATE_INVALID:
	case E_REPEATER_FSM_STATE_CYCLING:
	case E_REPEATER_FSM_STATE_ENDING_CYCLE:
	case E_REPEATER_FSM_STATE_SLEEPING:
	case E_REPEATER_FSM_STATE_CANCELLING_READ:
	case E_REPEATER_FSM_STATE_EMPTYING_BUFFER:
	case E_REPEATER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;

	case E_REPEATER_FSM_STATE_PASS_THROUGH:
	    SetState(E_REPEATER_FSM_STATE_CYCLING);
	    /* reset number of bytes to cycle */
	    m_num_bytes_to_cycle = RepeaterNumberOfBytesPerCycle;
	    /* notify that job has been undone */
	    m_p_item->JobUndone(MS_JOB_ID_REPEATER_STOP_REPEATING);
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::HandleEventStopRepeating()
/*!<
  \Description:
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEventStopRepeating");
    
    XDEBUG_TRACE3_0("IN");

    MS_ASSERT((m_state >= E_REPEATER_FSM_STATE_INVALID) &&
		  (m_state <= E_REPEATER_FSM_STATE_LAST));

    switch (m_state)
    {
	case E_REPEATER_FSM_STATE_INVALID:
	case E_REPEATER_FSM_STATE_PASS_THROUGH:
	case E_REPEATER_FSM_STATE_ENDING_CYCLE:
	case E_REPEATER_FSM_STATE_SLEEPING:
	case E_REPEATER_FSM_STATE_CANCELLING_READ:
	case E_REPEATER_FSM_STATE_EMPTYING_BUFFER:
	case E_REPEATER_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    /*ignore*/
	    break;

	case E_REPEATER_FSM_STATE_CYCLING:
	    /* request to empty buffers */
	    m_p_attached_dest->EmptyBuffers(this);	    
	    SetState(E_REPEATER_FSM_STATE_EMPTYING_BUFFER);
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void REPEATER_FILTER::TimerCallback(
    _in_ TIMER_EVENT event,
    _in_ void *p_timer_owner)
/*!<
  \Description: Callback of the timer - will fire a sleep done event to the fsm
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TimerCallback");

    REPEATER_FSM_EVENT fsm_event;
    REPEATER_FILTER  *p_repeater = (REPEATER_FILTER*)p_timer_owner;

    XDEBUG_TRACE3_0("IN");

    /* fire the event if ticked, otherwise ignore */
    if (event == E_TIMER_EVENT_TICKED)
    {
	fsm_event.type = E_REPEATER_FSM_EVENT_TYPE_SLEEP_DONE;
	p_repeater->Fsm(fsm_event);
    }
}

/*---------------------------------------------------------------------------*/
MS_STATUS REPEATER_FILTER::LoadConfiguration(void)
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");
	
    MS_STATUS ms_status = MS_STATUS_OK;

    /* load RepeaterSleepTimeBetweenCycles */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
	"RepeaterSleepTimeBetweenCycles",
	&RepeaterSleepTimeBetweenCycles);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* load RepeaterNumberOfBytesPerCycle */
    ms_status = CONFIG_MGR_GetValueSignedInt32(
	"RepeaterNumberOfBytesPerCycle",
	&RepeaterNumberOfBytesPerCycle);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

/*     RepeaterSleepTimeBetweenCycles = 100; */
/*     RepeaterNumberOfBytesPerCycle  = 1540096; */

XDEBUG_EXIT_POINT:
    return ms_status;
}

/* TODO: remove GetTimeInMill after the GetTime server is ready */
/*
   design remarks:
   Reasons for the repeater to be separated from the buffer pump:
     1. Make the pacing as close as possible to the output.
     2. Shrink the buffer pump to inlucde only the necessary functionlity

   Resonse for the repeater to be a filter and not an object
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
const char *REPEATER_FILTER::RepeaterFsmEventToString(_in_ REPEATER_FSM_EVENT_TYPE repeater_fsm_event_type)
/*!<
  \Description: returns a string representation of a REPEATER_FSM_EVENT_TYPE
  \Parameters:
  \- repeater_fsm_event_type : a REPEATER_FSM_EVENT_TYPE
  \Returns: a string matching the repeater_fsm_event_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RepeaterFsmEventToString");

    switch(repeater_fsm_event_type)
    {
	case E_REPEATER_FSM_EVENT_TYPE_START_REPEATING:
	    return "E_REPEATER_FSM_EVENT_TYPE_START_REPEATING";
	case E_REPEATER_FSM_EVENT_TYPE_STOP_REPEATING:
	    return "E_REPEATER_FSM_EVENT_TYPE_STOP_REPEATING";
	case E_REPEATER_FSM_EVENT_TYPE_INVALID:
	    return "E_REPEATER_FSM_EVENT_TYPE_INVALID";
        case E_REPEATER_FSM_EVENT_TYPE_READ_NEEDED:
            return "E_REPEATER_FSM_EVENT_TYPE_READ_NEEDED";
        case E_REPEATER_FSM_EVENT_TYPE_DATA_WAS_READ:
            return "E_REPEATER_FSM_EVENT_TYPE_DATA_WAS_READ";
	case E_REPEATER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED:
	    return "E_REPEATER_FSM_EVENT_TYPE_CANCEL_READ_NEEDED";
        case E_REPEATER_FSM_EVENT_TYPE_SLEEP_DONE:
            return "E_REPEATER_FSM_EVENT_TYPE_SLEEP_DONE";
	case E_REPEATER_FSM_EVENT_TYPE_EMPTY_BUFFERS_DONE:
	    return "E_REPEATER_FSM_EVENT_TYPE_EMPTY_BUFFERS_DONE";
        case E_REPEATER_FSM_EVENT_TYPE_LAST:
            return "E_REPEATER_FSM_EVENT_TYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid REPEATER_FSM_EVENT_TYPE to print");
    return "Illegal REPEATER_FSM_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *REPEATER_FILTER::RepeaterFsmStateToStrings(_in_ REPEATER_FSM_STATE repeater_fsm_state)
/*!<
  \Description: returns a string representation of a REPEATER_FSM_STATE
  \Parameters:
  \- repeater_fsm_state : a REPEATER_FSM_STATE
  \Returns: a string matching the repeater_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RepeaterFsmStateToStrings");
    switch(repeater_fsm_state)
    {
	case E_REPEATER_FSM_STATE_INVALID:
	    return "E_REPEATER_FSM_STATE_INVALID";
	case E_REPEATER_FSM_STATE_PASS_THROUGH:
	    return "E_REPEATER_FSM_STATE_PASS_THROUGH";
        case E_REPEATER_FSM_STATE_CYCLING:
            return "E_REPEATER_FSM_STATE_CYCLING";
        case E_REPEATER_FSM_STATE_ENDING_CYCLE:
            return "E_REPEATER_FSM_STATE_ENDING_CYCLE";
        case E_REPEATER_FSM_STATE_SLEEPING:
            return "E_REPEATER_FSM_STATE_SLEEPING";
	case E_REPEATER_FSM_STATE_CANCELLING_READ:
	    return "E_REPEATER_FSM_STATE_CANCELLING_READ";
	case E_REPEATER_FSM_STATE_EMPTYING_BUFFER:
	    return "E_REPEATER_FSM_STATE_EMPTYING_BUFFER";
        case E_REPEATER_FSM_STATE_LAST:
            return "E_REPEATER_FSM_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid REPEATER_FSM_STATE to print");
    return "Illegal REPEATER_FSM_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
