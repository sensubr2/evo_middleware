/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This filter implements Src_Push and Dest_Push
interfaces. It functions as a tap to stall/discard read_needed requests
if a sync-condition is not fulfilled, and to pass the data on, if the condition is fulfilled

Whenever ReadNeeded is being called with a dest content header the filter will decide how to handle it:
1. If Header.sync == m_sync_number, then call ReadNeeded to the following filter.
2. If Header.sync < m_sync_number, then call DataWasRead with entire content to the previous filter.
3. If Header.sync > m_sync_number, then don't forward the data to the following filter (data is stalled), 
   and also don't forward DataWasRead to the previous filter (but just aggregate them). 
   we expect that before advancing m_sync_number, CancelReadNeeded will be called (as part of Flush operation). 
   After CancelReadNeeded, the stalled data will be re-sent by the previous filter.

Whenever SetSyncNumber is called m_sync_num is updated accordinly.
[SetSyncNumber is called by client transition controller whenever a command that change the sync number (SetSpeed, Flush, etc.) is handled] 

===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7   */

/*****************************************************************************\
\Include files
\*****************************************************************************/

extern "C" {

/* system include files */

/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
} // extern "C"

#include "ms_common.hpp"
#include "item_mgr.hpp"
#include "item.hpp"
#include "streaming_sync.hpp"

using namespace MSCPP;

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*****************************************************************************\
\Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_STREAMING_SYNC_FILE_ID, "STREAMING_SYNC");

#define DEST_COMMAND_DELAY 1000
/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<< Sync interface implementation >>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS MSCPP::STREAMING_SYNC_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("STREAMING_SYNC_Init");

    XDEBUG_TRACE2_0("");

    return MS_STATUS_OK;
}

/*===========================================================================*/
void MSCPP::STREAMING_SYNC_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("STREAMING_SYNC_Term");
    XDEBUG_TRACE1_0("STREAMING_SYNC terminates ");
}

/*===========================================================================*/
MS_STATUS MSCPP::STREAMING_SYNC_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
MSCPP::STREAMING_SYNC_FILTER::STREAMING_SYNC_FILTER(_in_ ITEM  *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("STREAMING_SYNC_Construct");

    XDEBUG_TRACE3_1("IN this= %p\n", this);

    /* initializing members */
    m_type = E_MS_FILTER_TYPE_STREAMING_SYNC;

    /* set initial state in state machine */
    m_sync_state = E_STREAMING_SYNC_STATE_PASS_THROUGH;

    /* save pointer to item */
    m_p_item = p_item;

    /* no bytes were pushed yet */
    m_pushed_bytes_in_dest = 0;
    m_unreported_read_bytes = 0;
    
    /* Sync number is invalid */
    m_sync_num = INITIAL_COMMAND_SYNC_NUMBER;

    m_stalled_cmd_from_dest.tag = E_SRC_CMD_UNDEF_TAG;
    m_stalling_finished_cmd_timer.Construct(DestFinishedCommandStalledTimerTick, this);
}

/*===========================================================================*/
void MSCPP::STREAMING_SYNC_FILTER::DestFinishedCommandStalledTimerTick (_in_ TIMER_EVENT       event,
									_in_ void              *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DestFinishedCommandStalledTimerTick");
    STREAMING_SYNC_FILTER *p_sync_filter = (STREAMING_SYNC_FILTER*)p_timer_owner;

    if (event == E_TIMER_EVENT_TICKED)
    {
	XDEBUG_TRACE1_0("Sending stalled command from dest to src");
	p_sync_filter->SendStalledCommand();
    }
}

void MSCPP::STREAMING_SYNC_FILTER::SendStalledCommand()
{
    XDEBUG_DEFINE_FUNC_INFO("SendStalledCommand");

    /* This is expected to be called only in a specific state: */
    if (m_sync_state == E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED)
    {
	SyncFsmChangeState(E_STREAMING_SYNC_STATE_DISCARD);
	m_p_attached_src->Command(this, &m_stalled_cmd_from_dest);
    }
    else
    {
	XDEBUG_ERR1_1("Timer ticked at unexpected state: %s", SyncStateToString(m_sync_state));
    }
    
    m_stalled_cmd_from_dest.tag = E_SRC_CMD_UNDEF_TAG;
}

/*===========================================================================*/
MS_STATUS MSCPP::STREAMING_SYNC_FILTER::SetSyncNumber(_in_ int  current_sync_number)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSyncNumber");

    XDEBUG_TRACE1_3("this = %p, Updating sync number from %d to %d",
		    this,
		    m_sync_num,
		    current_sync_number);

    m_sync_num = current_sync_number;

    /* If a DEST_FINISHED cmd is stalled, cancel the timer and ignore the stalled cmd. */
    if (m_sync_state == E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED)
    {
	if (m_stalling_finished_cmd_timer.IsSet() == XTRUE)
	{
	    m_stalling_finished_cmd_timer.Cancel();
	    m_stalled_cmd_from_dest.tag = E_SRC_CMD_UNDEF_TAG;
	}
    }

    /* Not expected in STALLED state, because CancelReadNeeded should always precedes advancing of sync-number */
    if (m_sync_state == E_STREAMING_SYNC_STATE_STALLED) 
    {
	MS_ASSERT_ZERO("SetSyncNumber was called at unexpected state: E_STREAMING_SYNC_STATE_STALLED");
	return MS_STATUS_ERROR;
    }

    /* any way move to discard state. on the next ReadNeededRequiredAction with correct sync num we will move to PASS_THROUGH*/	
    SyncFsmChangeState(E_STREAMING_SYNC_STATE_DISCARD);

    return MS_STATUS_OK;
}

/*===========================================================================*/
MSCPP::STREAMING_SYNC_FILTER::~STREAMING_SYNC_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("STREAMING_SYNC_Destruct");
    XDEBUG_TRACE3_1("this= %p\n", this);
    if (m_stalling_finished_cmd_timer.IsSet())
    {
	m_stalling_finished_cmd_timer.Cancel();
    }
    m_stalling_finished_cmd_timer.~TIMER();
}


/*<<<<<<<<<<<<<<<<<<<<< filter interface implementation >>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::AttachFilter(_in_ ITEM        *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void                *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachFilter");
    MSCPP::MS_FILTER *p_other_filter;
    MSCPP::MS_DEST_PUSH *p_other_dest_push;
    MSCPP::MS_SRC_PUSH *p_other_src_push;

    switch (type) 
    {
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
void MSCPP::STREAMING_SYNC_FILTER::DetachFilter(_in_ ITEM                *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("DetachFilter");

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
	    MS_ASSERT_ZERO("invalid detach filter type");
	    break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
MSCPP::MS_FILTER *MSCPP::STREAMING_SYNC_FILTER::GetSource(_in_ ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");

    XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item);

    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_FILTER *MSCPP::STREAMING_SYNC_FILTER::GetDest   (ITEM         *p_item)
{
    /* XDEBUG_DEFINE_FUNC_INFO("FilterGetDest"); */

     /* XDEBUG_TRACE3_2("IN this= %p, p_item= %p \n", this, p_item); */
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::Command(_in_ CMD       *p_cmd)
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


/*<<<<<<<<<<<<<<<<<<<< SrcPush interface implementation >>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::AttachDest(_in_ ITEM         *p_item,
			       _in_ MSCPP::MS_DEST_PUSH *p_attached_dest)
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
		    "p_attached_dest= 0x%x\n", this, p_item,
		    p_attached_dest);

    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::DetachDest(_in_ ITEM          *p_item)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    XDEBUG_TRACE3_2("IN p_src_push = 0x%x, p_item = 0x%x\n", p_src_push,
		    p_item);

    m_p_attached_dest = (MSCPP::MS_DEST_PUSH*)XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_FILTER *MSCPP::STREAMING_SYNC_FILTER::SrcPushCast2Filter()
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
void MSCPP::STREAMING_SYNC_FILTER::Command(_in_ MSCPP::MS_DEST_PUSH   *p_caller,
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
		    "p_command->tag = %d\n",
		    this, p_caller, p_command->tag);
    XBOOL should_pass_on = XTRUE;

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));

    /* if the command is FINISHED_CONSUMING_DATA and the current state is DISCARD,
       stall the command and set a timer */
    if (p_command->tag == E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG)
    {
	switch(m_sync_state)
	{
	    case E_STREAMING_SYNC_STATE_DISCARD:
		XDEBUG_TRACE1_0("Recieved DEST_FINISHED_CONSUMING_DATA while discarding data. stalling the command and setting timer");
		memcpy(&m_stalled_cmd_from_dest, p_command, sizeof(SRC_CMD));
		SyncFsmChangeState(E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED);
		m_stalling_finished_cmd_timer.Set(DEST_COMMAND_DELAY);
		should_pass_on = XFALSE;
		break;
	    case E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED:
		XDEBUG_TRACE1_0("Recieved DEST_FINISHED_CONSUMING_DATA while already stalling one. ignoring");
		should_pass_on = XFALSE;
		break;
	    case E_STREAMING_SYNC_STATE_PASS_THROUGH:
	    case E_STREAMING_SYNC_STATE_STALLED:
	    case E_STREAMING_SYNC_STATE_CANCELING:
	    case E_STREAMING_SYNC_STATE_ERROR:
	    case E_STREAMING_SYNC_STATE_INVALID:
	    case E_STREAMING_SYNC_STATE_LAST:
		should_pass_on = XTRUE;
		break;
	}
    }

    if (should_pass_on)
    {
	m_p_attached_src->Command(this, p_command);
    }
    return;
}


/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::QueryProp(_in_ MSCPP::MS_DEST_PUSH    *p_caller,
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
	    MS_ASSERT_ZERO("Invalid query in STREAMING_SYNC");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::SetThreshold(_in_ MSCPP::MS_DEST_PUSH *p_caller,
				 _in_ XULONG       num_bytes)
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
void MSCPP::STREAMING_SYNC_FILTER::DataWasRead(
    _in_ MSCPP::MS_DEST_PUSH                      *p_caller,
    _in_ MS_STATUS                          ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
/*!<  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_bytes_read :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    STREAMING_SYNC_EVENT event;
    STREAMING_SYNC_EVENT_DATA_WAS_READ data_was_read_event;

    /* setup event */
    /* NOTE: copying the data was read info as it is not const */
    data_was_read_event.info = *p_info;
    data_was_read_event.ms_status = ms_status;

    event.tag = E_STREAMING_SYNC_EVENT_TAG_DATA_WAS_READ;
    event.u.p_data_was_read = &data_was_read_event;
    /* send event to fsm */
    SyncFsm(&event);
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::EmptyBuffersDone(
    _in_ MSCPP::MS_DEST_PUSH 				*p_caller,
    _in_ MS_STATUS      			 ms_status)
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


/*<<<<<<<<<<<<<<<<<<<< DestPush interface implementation >>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::AttachSource(_in_ ITEM           *p_item,
				   _in_ MSCPP::MS_SRC_PUSH    *p_attached_src)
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
		    " p_attached_src= 0x%x\n", this, p_item,
		    p_attached_src);

    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::DetachSource(_in_ ITEM            *p_item)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    m_p_attached_src = (MSCPP::MS_SRC_PUSH*)XNULL;
    return;
}

/*---------------------------------------------------------------------------*/
MSCPP::MS_FILTER *MSCPP::STREAMING_SYNC_FILTER::DestPushCast2Filter()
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
void MSCPP::STREAMING_SYNC_FILTER::Command(_in_  MSCPP::MS_SRC_PUSH      *p_caller,
			     _in_  const DEST_CMD   *p_command)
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

    /* forwarding command to dest */
    m_p_attached_dest->Command(this, p_command);

    return;
}


/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::QueryProp(_in_ MSCPP::MS_SRC_PUSH    *p_caller,
			       _in_ DEST_QUERY     *p_query)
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
void MSCPP::STREAMING_SYNC_FILTER::ReadNeeded(
    _in_ MSCPP::MS_SRC_PUSH                     *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_info)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    STREAMING_SYNC_EVENT event;

    /* setup event */
    event.tag = E_STREAMING_SYNC_EVENT_TAG_READ_NEEDED;
    event.u.p_read_needed = p_info;
    /* send event to fsm */
    SyncFsm(&event);
    return;
}
/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::CancelReadNeeded(_in_ MSCPP::MS_SRC_PUSH      *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    STREAMING_SYNC_EVENT event;

    /* setup event */
    event.tag = E_STREAMING_SYNC_EVENT_TAG_CANCEL_READ_NEEDED;
    /* send event to fsm */
    SyncFsm(&event);
}
/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::EmptyBuffers(_in_ MSCPP::MS_SRC_PUSH   *p_caller)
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

/*<<<<<<<<<<<<<<<<<< state machine of the sync filter >>>>>>>>>>>>>>>>>>>>*/

/*------------------*/
/* FSM functions    */
/*------------------*/
/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::SyncFsmChangeState(_in_ STREAMING_SYNC_STATE  new_state)
/*!<
  \Description: Change the Sync fsm state
  \Parameters:
  \- new_state : state to change to
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SyncFsmChangeState");

    /* check if state has indeed changed */
    if (new_state != m_sync_state)
    {
	XDEBUG_TRACE1_2("from %s, to %s",
			SyncStateToString(m_sync_state),
			SyncStateToString(new_state));

	m_sync_state = new_state;
    }
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::SyncFsm(_in_ STREAMING_SYNC_EVENT 	*p_event)
/*!<
  \Description: Finite State Machine of the Sync filter
  \Parameters:
  \- p_event: event that occurred
  \Returns: void
  \*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC_INFO("SyncFsm");

    /* sanity check */
    MS_ASSERT((m_sync_state > E_STREAMING_SYNC_STATE_INVALID) &&
	      (m_sync_state < E_STREAMING_SYNC_STATE_LAST));
    MS_ASSERT((p_event->tag > E_STREAMING_SYNC_EVENT_TAG_INVALID) &&
	      (p_event->tag < E_STREAMING_SYNC_EVENT_TAG_LAST));

    XDEBUG_TRACE2_3("IN this= %#x received event %s at state %s", this,
                    SyncEventToString(p_event->tag),
		    SyncStateToString(m_sync_state));

    /* dispatch to the correct handler */
    switch (p_event->tag)
    {
	case E_STREAMING_SYNC_EVENT_TAG_DATA_WAS_READ:

	    HandleDataWasReadEvent(p_event->u.p_data_was_read);
	    break;
        case E_STREAMING_SYNC_EVENT_TAG_READ_NEEDED:
	    HandleReadNeededEvent(p_event->u.p_read_needed);
            break;
        case E_STREAMING_SYNC_EVENT_TAG_CANCEL_READ_NEEDED:
            HandleCancelReadNeededEvent();
            break;
	case E_STREAMING_SYNC_EVENT_TAG_INVALID:
	case E_STREAMING_SYNC_EVENT_TAG_LAST:
            MS_ASSERT_ZERO("Invalid event");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: Handle a ReadNeeded event
  \Parameters:
  \- p_info : pointer to the information describing the ReadNeeded.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadNeededEvent");

    switch (m_sync_state)
    {
	case E_STREAMING_SYNC_STATE_PASS_THROUGH:
	case E_STREAMING_SYNC_STATE_DISCARD:
	case E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED:
	    ReadNeededRequiredAction(p_info);
	    break;

	case E_STREAMING_SYNC_STATE_STALLED:
	case E_STREAMING_SYNC_STATE_CANCELING:
	    SyncFsmChangeState(E_STREAMING_SYNC_STATE_ERROR);
	    MS_ASSERT_ZERO("Event ReadNeeded occurred at unexpected state");	    
	    break;

	case E_STREAMING_SYNC_STATE_ERROR:
	    XDEBUG_ERR1_0("Event ReadNeeded occurred at error state. ignoring.");
	    break;

	case E_STREAMING_SYNC_STATE_INVALID:
	case E_STREAMING_SYNC_STATE_LAST:
	    MS_ASSERT_ZERO("Event ReadNeede occurred at invalid state");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::HandleDataWasReadEvent(_in_ const STREAMING_SYNC_EVENT_DATA_WAS_READ *p_data_was_read)
/*!<
  \Description: Handle a DataWasRead event
  \Parameters:
  \-p_data_was_read: pointer to data was read information
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDataWasReadEvent");

    /* Decrease the number of bytes that were pushed and DataWasRead was not reported on them */
    if(p_data_was_read->info.processing_done) 
    {
	XDEBUG_TRACE1_0("DataWasRead received with processing done.");
	m_pushed_bytes_in_dest = 0;
    }
    else 
    {
	m_pushed_bytes_in_dest -= p_data_was_read->info.bytes_read;
    }

    XDEBUG_TRACE1_2("bytes_read=%lu, m_pushed_bytes_in_dest=%lu",
		    p_data_was_read->info.bytes_read, m_pushed_bytes_in_dest);

    switch (m_sync_state)
    {
	case E_STREAMING_SYNC_STATE_PASS_THROUGH:
	case E_STREAMING_SYNC_STATE_STALLED:
	case E_STREAMING_SYNC_STATE_CANCELING:
	    DataWasReadRequiredAction(p_data_was_read->ms_status, &(p_data_was_read->info));
	    break;

	case E_STREAMING_SYNC_STATE_DISCARD:
	case E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED:
	    SyncFsmChangeState(E_STREAMING_SYNC_STATE_ERROR);
	    if (m_stalling_finished_cmd_timer.IsSet() == XTRUE)
	    {
		m_stalling_finished_cmd_timer.Cancel();
		m_stalled_cmd_from_dest.tag = E_SRC_CMD_UNDEF_TAG;
	    }
	    MS_ASSERT_ZERO("Event DataWasRead occurred at unexpected state");	    
	    break;

	case E_STREAMING_SYNC_STATE_ERROR:
	    XDEBUG_ERR1_0("Event DataWasRead occurred at error state. ignoring.");
	    break;

	case E_STREAMING_SYNC_STATE_INVALID:
	case E_STREAMING_SYNC_STATE_LAST:
	    MS_ASSERT_ZERO("Event DataWasRead occurred at invalid state");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::HandleCancelReadNeededEvent()
/*!<
  \Description: Handle an event of canceling the current read needed
  \Parameters:
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadNeededEvent");
    XBOOL send_cancel_read_needed = XFALSE;

    switch (m_sync_state)
    {
	case E_STREAMING_SYNC_STATE_PASS_THROUGH:
	    /*sanity check */
	    /* if no bytes are currently processed in dest - cancel is not expected */
	    if (m_pushed_bytes_in_dest > 0)
	    {
		send_cancel_read_needed = XTRUE;
	    }
	    else
	    {
		SyncFsmChangeState(E_STREAMING_SYNC_STATE_ERROR);
		MS_ASSERT_ZERO("Event CancelReadNeeded occurred when no data is currently processed in dest. unexpected.");	    		
	    }
	    break;

	case E_STREAMING_SYNC_STATE_STALLED:
	    /* If there is data processed in dest - forward cancel to dest. Otherwise - return [aggregated] DWR to source */
	    if (m_pushed_bytes_in_dest > 0) 
	    {
		/* Move to canceling state, in order to wait to all DWRs from dest before reporting back to source */
		SyncFsmChangeState(E_STREAMING_SYNC_STATE_CANCELING);
		send_cancel_read_needed = XTRUE;
	    }
	    else 
	    {
		/* Move to pass-through state, and send DWR [aggregated bytes / 0 bytes] to source - in order to complete cancellation.
		   The satlled data (that was not forwarded to dest due to low sync-number) will be resend by the source later (after Flush completed), 
		   because DWR is not reported for it */
		SyncFsmChangeState(E_STREAMING_SYNC_STATE_PASS_THROUGH);
		CreateAndSendDataWasRead(MS_STATUS_OK, 0);
	    }
	    break;

	case E_STREAMING_SYNC_STATE_DISCARD:
	case E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED:
	case E_STREAMING_SYNC_STATE_CANCELING:
	    SyncFsmChangeState(E_STREAMING_SYNC_STATE_ERROR);
	    if (m_stalling_finished_cmd_timer.IsSet() == XTRUE)
	    {
		m_stalling_finished_cmd_timer.Cancel();
		m_stalled_cmd_from_dest.tag = E_SRC_CMD_UNDEF_TAG;
	    }
	    MS_ASSERT_ZERO("Event CancelReadNeeded occurred at unexpected state");	    
	    break;

	case E_STREAMING_SYNC_STATE_ERROR:
	    XDEBUG_ERR1_0("Event CancelReadNeeded occurred at error state. ignoring.");
	    break;

	case E_STREAMING_SYNC_STATE_INVALID:
	case E_STREAMING_SYNC_STATE_LAST:
	    MS_ASSERT_ZERO("Event CancelReadNeeded occurred at invalid state");
	    break;
    }

    if(send_cancel_read_needed)
    {
	/* pass on CancelReadNeeded */
	m_p_attached_dest->CancelReadNeeded(this);
    }
    return;
}

/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<< other functions >>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::SendReadNeeded(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: send ReadNeeded to dest.
  \Parameters:
  \- p_info: pointer to dest_push_read_needed_info for this read needed
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendReadNeeded");

    XDEBUG_TRACE3_2("pushing ReadNeeded",
		    XI64Hi(&p_info->header.first_packet_number),
                    XI64Low(&p_info->header.first_packet_number));

    /* increasing the number of bytes pushed to dest */
    m_pushed_bytes_in_dest += DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header);

    /* pass on the read needed */
    m_p_attached_dest->ReadNeeded(this, p_info);

    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::CreateAndSendDataWasRead(_in_ MS_STATUS        ms_status,
						  _in_ XULONG 		num_bytes_to_report)
/*!<
  \Description: send the source a "fictive" data was read struct (when data should not be forwarded to dest)
  \Parameters:
  \- ms_status:  MS_STATUS_OK if all is well, MS_STATUS_ERROR if error occured
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CreateAndSendDataWasRead");
    XDEBUG_TRACE3_0("");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    /* create the data was read info */
    data_was_read_info.processing_done = XTRUE;
    data_was_read_info.bytes_read = num_bytes_to_report;
    XDEBUG_TRACE1_1("creating fictive DataWasRead on %lu bytes", num_bytes_to_report);

    DataWasReadRequiredAction(ms_status, &data_was_read_info);
}

/*---------------------------------------------------------------------------*/
void MSCPP::STREAMING_SYNC_FILTER::ReadNeededRequiredAction(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadNeededRequiredAction");

    /* There are 3 possible options to handle the new data:
       1. frwarding it to dest filter
       2. ignoring it (by replying DataWasRead to source without forwarding)
       3. Delaying it (until sync condition is fulfilled) */

    if (p_info->header.sync_number == m_sync_num)
    {
	XDEBUG_TRACE1_2("Header-sync: %d, m_sync_num = %d, Forwarding ReadNeeded to dest", 
			p_info->header.sync_number, m_sync_num);

	SyncFsmChangeState(E_STREAMING_SYNC_STATE_PASS_THROUGH);

	/* Since a valid data now arrived - cancel the timer and ignore the stalled dest command */
	if (m_stalling_finished_cmd_timer.IsSet() == XTRUE)
	{
	    m_stalling_finished_cmd_timer.Cancel();
	    m_stalled_cmd_from_dest.tag = E_SRC_CMD_UNDEF_TAG;
	}
	/* Data is synchronized with the commands. forwarding data to dest. */
	SendReadNeeded(p_info);
    }
    else if (p_info->header.sync_number < m_sync_num)
    {
	/* Data is "older" than current command. returning DataWasRead to source without forwarding. */
	XDEBUG_TRACE1_3("-MS_NETWORK_CLIENT- xcon=0x%x - Header-sync: %d, m_sync_num = %d, Return DataWasRead to source", 
	m_p_item->GetXconnection(),p_info->header.sync_number, m_sync_num);

	/* sanity check */
	if (m_pushed_bytes_in_dest == 0)
	{
	    if (m_sync_state == E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED)
	    {
		/* already stalling a command from dest. stay in same state, and reset the timer whenever more "old" data arrives */
		if (m_stalling_finished_cmd_timer.IsSet() == XTRUE)
		{
		    m_stalling_finished_cmd_timer.Cancel();
		}
		m_stalling_finished_cmd_timer.Set(DEST_COMMAND_DELAY);
	    }
	    else
	    {
		SyncFsmChangeState(E_STREAMING_SYNC_STATE_DISCARD);
		/* test!!! */
		SRC_CMD temp_cmd;
		temp_cmd.tag = E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG;
		Command(this, &temp_cmd);
	    }
	    CreateAndSendDataWasRead(MS_STATUS_OK, DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header));
	}
	else
	{
	    /* we do not expect bytes in dest (which DataWasRead was not yet received for them) in this state, 
	       because whenever the current sync number is advanced - we expect Flush. 
	       Hence, "old" data can arrive only after all buffers are flushed */
	    SyncFsmChangeState(E_STREAMING_SYNC_STATE_ERROR);
	    MS_ASSERT_ZERO("Event ReadNeeded with old data occurred while bytes are still processed in dest - unexpected!");	    		
	    
	    /* cancel the timer if set */
	    if (m_stalling_finished_cmd_timer.IsSet() == XTRUE)
	    {
		m_stalling_finished_cmd_timer.Cancel();
		m_stalled_cmd_from_dest.tag = E_SRC_CMD_UNDEF_TAG;
	    }
	}
    }
   else
    {
	/* Data is "newer" than current command */
	SyncFsmChangeState(E_STREAMING_SYNC_STATE_STALLED);
	XDEBUG_TRACE1_3("-MS_NETWORK_CLIENT- xcon=0x%x - Header-sync: %d, m_sync_num = %d, Stalling ReadNeeded", 
			m_p_item->GetXconnection(),p_info->header.sync_number, m_sync_num);

	/* Since a new data now arrived - cancel the timer and ignore the stalled dest command */
	if (m_stalling_finished_cmd_timer.IsSet() == XTRUE)
	{
	    m_stalling_finished_cmd_timer.Cancel();
	    m_stalled_cmd_from_dest.tag = E_SRC_CMD_UNDEF_TAG;
	}

	/* No need to save this ReadNeeded Data, because we expect CancelReadNeeded and Flush when the sync number will be updated. 
	   Then, this data will be resended from the source. */ 
    }
}

void MSCPP::STREAMING_SYNC_FILTER::DataWasReadRequiredAction(_in_ MS_STATUS  ms_status, 
						   _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DataWasReadRequiredAction");

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    XBOOL should_send = XTRUE;

    /* first, add current bytes to already-aggregated bytes */
    m_unreported_read_bytes += p_info->bytes_read;

    switch (m_sync_state)
    {
	case E_STREAMING_SYNC_STATE_PASS_THROUGH:
	case E_STREAMING_SYNC_STATE_DISCARD:
	case E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED:
	    /* send to source */
	    break;

	case E_STREAMING_SYNC_STATE_STALLED:
	    /* not forwarding DWR to source - as long as data is stalled */
	    XDEBUG_TRACE1_1("Data is stalled. not forwarding DataWasRead to source. m_unreported_read_bytes = %lu", 
			    m_unreported_read_bytes);
	    should_send = XFALSE;
	    break;

	case E_STREAMING_SYNC_STATE_CANCELING:
	    if (p_info->processing_done == XFALSE) 
	    {
		/* Aggragating DataWasRead until processing-done, before completing canceling operation */
		XDEBUG_TRACE1_1("Canceling ReadNeeded. waiting for processing_done from dest. m_unreported_read_bytes = %lu", 
				m_unreported_read_bytes);
		should_send = XFALSE;		
	    }
	    else 
	    {
		/* Move to pass-throught state and then send DWR to source */
		XDEBUG_TRACE1_0("Got processing-done from dest. Moving from canceling to pass-through state");
		SyncFsmChangeState(E_STREAMING_SYNC_STATE_PASS_THROUGH);
	    }
	    break;

	case E_STREAMING_SYNC_STATE_ERROR:
	    XDEBUG_ERR1_0("DataWasRead was received at error state. ignoring.");
	    should_send = XFALSE;
	    break;

	case E_STREAMING_SYNC_STATE_INVALID:
	case E_STREAMING_SYNC_STATE_LAST:
	    MS_ASSERT_ZERO("DataWasRead was received at invalid state");
	    should_send = XFALSE;
	    break;
    }

    if (should_send)
    {
	/* forward all aggregated DataWasRead to source and reset needed flags */
	XDEBUG_TRACE1_1("sending DataWasRead to source. m_unreported_read_bytes = %lu", 
			m_unreported_read_bytes);
	data_was_read_info.processing_done = p_info->processing_done;
	data_was_read_info.bytes_read = m_unreported_read_bytes;
	m_unreported_read_bytes = 0;
	
	m_p_attached_src->DataWasRead(this,
				      ms_status,
				      &data_was_read_info);
    }    
}



/*------------------*/
/* Helper Functions */
/*------------------*/
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *MSCPP::STREAMING_SYNC_FILTER::SyncStateToString(_in_ STREAMING_SYNC_STATE sync_state)
/*!<
  \Description: returns a string representation of the STREAMING_SYNC_STATE
  \Parameters:
  \- sync_state: a STREAMING_SYNC_STATE
  \Returns: a string matching the sync_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SyncStateToString");
    switch(sync_state)
    {
	case E_STREAMING_SYNC_STATE_INVALID:
	    return "E_STREAMING_SYNC_STATE_INVALID";
	case E_STREAMING_SYNC_STATE_PASS_THROUGH:
	    return "E_STREAMING_SYNC_STATE_PASS_THROUGH";
	case E_STREAMING_SYNC_STATE_STALLED:
	    return "E_STREAMING_SYNC_STATE_STALLED";
	case E_STREAMING_SYNC_STATE_DISCARD:
	    return "E_STREAMING_SYNC_STATE_DISCARD";
	case E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED:
	    return "E_STREAMING_SYNC_STATE_DISCARD_AND_DEST_FINISHED_CMD_IS_STALLED";
	case E_STREAMING_SYNC_STATE_CANCELING:
	    return "E_STREAMING_SYNC_STATE_CANCELING";
	case E_STREAMING_SYNC_STATE_ERROR:
	    return "E_STREAMING_SYNC_STATE_ERROR";
	case E_STREAMING_SYNC_STATE_LAST:
	    return "E_STREAMING_SYNC_STATE_LAST";
    }
    MS_ASSERT_ZERO("Invalid STREAMING_SYNC_STATE to print");
    return "Illegal STREAMING_SYNC_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)
const char *MSCPP::STREAMING_SYNC_FILTER::SyncEventToString(_in_ STREAMING_SYNC_EVENT_TAG sync_event_tag)
/*!<
  \Description: returns a string representation of the STREAMING_SYNC_EVENT_TAG
  \Parameters:
  \- sync_event_tag: a STREAMING_SYNC_EVENT_TAG
  \Returns: a string matching the sync_event_tag
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SyncEventToString");

    switch(sync_event_tag)
    {
	case E_STREAMING_SYNC_EVENT_TAG_INVALID:
	    return "E_STREAMING_SYNC_EVENT_TAG_INVALID";
	case E_STREAMING_SYNC_EVENT_TAG_DATA_WAS_READ:
	    return "E_STREAMING_SYNC_EVENT_TAG_DATA_WAS_READ";
	case E_STREAMING_SYNC_EVENT_TAG_READ_NEEDED:
	    return "E_STREAMING_SYNC_EVENT_TAG_READ_NEEDED";
	case E_STREAMING_SYNC_EVENT_TAG_CANCEL_READ_NEEDED:
	    return "E_STREAMING_SYNC_EVENT_TAG_CANCEL_READ_NEEDED";
	case E_STREAMING_SYNC_EVENT_TAG_LAST:
	    return "E_STREAMING_SYNC_EVENT_TAG_LAST";
    }
    MS_ASSERT_ZERO("Invalid STREAMING_SYNC_EVENT_TAG to print");
    return "Illegal STREAMING_SYNC_EVENT_TAG";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1) */


/* Handle item's jobs */


/**********************/


