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
  \Static Variables
\*****************************************************************************/

XBOOL   TRANSCODER_EOF_SYNC_FILTER::DetectEofBasedOnPts = XFALSE;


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

    /* construct the needed timer */
    m_wait_edge_notification_timer.Construct(
	WaitEdgeNotificationTimerTick,
	this);

	m_is_playing_from_rb = XFALSE;
    m_fsm_state =  E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH;
}

  /*===========================================================================*/
TRANSCODER_EOF_SYNC_FILTER::~TRANSCODER_EOF_SYNC_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("TRANSCODER_EOF_SYNC_Destruct");

    XDEBUG_TRACE3_1("this= %p\n", this);

    /* destruct the timers (if needed, cancel them first) */
    CancelNotificationTimerIfRequired();
    m_wait_edge_notification_timer.~TIMER();

    m_fsm_state =  E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH;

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

    XDEBUG_TRACE3_2("IN m_p_attached_dest = 0x%x, p_item = 0x%x\n", m_p_attached_dest,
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
	    if (REMAINING_CHUNK_SIZE > p_command->data.read_requirements_info.quantum_size_bytes)
	    {
		m_recommended_num_bytes_to_cach = (REMAINING_CHUNK_SIZE -
						   (REMAINING_CHUNK_SIZE % p_command->data.read_requirements_info.quantum_size_bytes));
	    }
	    else
	    {
		/* this calculation is for the case where REMAINING_CHUNK_SIZE <  p_command->data.read_requirements_info.quantum_size_bytes.
		   in the previous case we got 0 */
		m_recommended_num_bytes_to_cach = p_command->data.read_requirements_info.quantum_size_bytes;
	    }
	    XDEBUG_TRACE1_1("Num of bytes to cache = %d", m_recommended_num_bytes_to_cach);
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

void TRANSCODER_EOF_SYNC_FILTER::SetGrowingStatus(XBOOL new_growing_status)
{
    XDEBUG_DEFINE_FUNC_INFO("SetGrowingStatus");

    TRANSCODER_EOF_SYNC_FSM_EVENT event;

    if (new_growing_status == XTRUE)
    {
        event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_GROWING;
        XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Recieved data growing event");
    }
    else
    {
        event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_STOP_GROWING;
        XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Recieved data not growing event");
    }

    XDEBUG_TRACE1_2(TRANSCODE_EOF_DEBUG  "growing status %d from Application "
        "and event generated %d", new_growing_status, event.type);
    Fsm(event);
    return;
}
/*---------------------------------------------------------------------------*/
/**
 * @brief data was read doesn't need special treat.
 * @pre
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
    XDEBUG_TRACE3_0("");
    TRANSCODER_EOF_SYNC_FSM_EVENT event;

    event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_WAS_READ;
    event.data.p_data_was_read_info = p_info;
    event.ms_status = ms_status;
    Fsm(event);
    /* NOTE - Any error will be sent to the source filter from the handler of the data was read event, so there's no check for return status here */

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
    MS_STATUS ms_status;

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {

	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	    if (p_command->data.edge_of_file_info.reset_previous_state == false)
	    {
			event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD;
			XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Recieved EOF command");
	    }
	    else
	    {
			/* reset previous EOF state */
			event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_RESET_EDGE_OF_FILE;
			XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Reseting EOF state");
	    }
	    ms_status = Fsm(event);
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
 * @brief ReadNeeded method should check whether EOF command was sent before.
 *        If EOF command was already set, than we query for another counter which :
 *        if the counter is zero , meaning this is the first read needed after the command (can be a flag or based
 *        on a counter.)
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

    /* For debug purposes only, print the PTS-es if we are in transcoding x_connections  */
    XDEBUG_TRACE1_2("Filter received read needed request: with encoded PTS = [%ld, %lu]",
		    MSUTILS::XI64Hi(&p_info->header.encoded_PTS),
		    MSUTILS::XI64Low(&p_info->header.encoded_PTS));

    XDEBUG_TRACE1_2("Filter received read needed request: with decoded PTS = [%ld, %lu]",
	            MSUTILS::XI64Hi(&p_info->header.decoded_PTS),
	            MSUTILS::XI64Low(&p_info->header.decoded_PTS));

    event.type = E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_READ_NEEDED;
    event.data.p_read_needed_info = p_info;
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

    XDEBUG_TRACE1_2(TRANSCODE_EOF_DEBUG  "Changing state in FSM from %s to %s",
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

    XDEBUG_TRACE1_2(TRANSCODE_EOF_DEBUG "IN this= %#x received event %s", this,
                    FsmEventToString(event.type));

    switch (event.type)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_READ_NEEDED:
            ms_status = HandleReadNeededEvent(event.data.p_read_needed_info);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD:
            ms_status = HandleEOFCommandArrived();
            break;
		case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_RESET_EDGE_OF_FILE:
		    ms_status = HandleResetEOFEvent();
		    break;
		case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_WAS_READ:
		    ms_status = HandleDataWasReadEvent(event.data.p_data_was_read_info, event.ms_status);
		    break;
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_GROWING:
            ms_status = HandleContentGrowingEvent();
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_STOP_GROWING:
            ms_status = HandleContentStopGrowingEvent();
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
 * @brief  Hanlde the Growing event type
 *
 * @return status of operation .
 *
 * @temporal synchronous, immediate
 */

MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleContentGrowingEvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleContentGrowingEvent");

    switch (m_fsm_state)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING:
            FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED:
            /*Reset the state and and cancel the timer*/
            m_read_needed_counter_after_eof_received = 0 ;
            CancelNotificationTimerIfRequired();
            m_wait_edge_notification_timer.Set(EOF_DEFAULT_TIMEOUT);
            FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT:
             XDEBUG_WARN2_0("This should not come at any point");
        break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Recieved invalid state");
            break;
    }
    return MS_STATUS_OK;
}

/**
 * @brief  Hanlde the Not Growing event type
 *
 * @return status of operation .
 *
 * @temporal synchronous, immediate
 */

MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleContentStopGrowingEvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleContentStopGrowingEvent");

    switch (m_fsm_state)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING:
            FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED:
            /*Reset the state and and cancel the timer*/
            m_read_needed_counter_after_eof_received = 0 ;
            CancelNotificationTimerIfRequired();
            m_wait_edge_notification_timer.Set(EOF_DEFAULT_TIMEOUT);
            FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Recieved invalid state");
            break;
    }
    return MS_STATUS_OK;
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
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH:
            m_p_attached_dest->ReadNeeded(this, p_read_needed_info);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED:
            ms_status = HandleFirstRNAfterEOFCmdReceived(p_read_needed_info);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED:
            ms_status = HandleRNWhilePendingEOFToBeIssued(p_read_needed_info);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT:
			ms_status = HandleRNAfterEOFIsSent(p_read_needed_info);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING:
            m_p_attached_dest->ReadNeeded(this, p_read_needed_info);
            break;
		case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Recieved invalid state");
            break;
    }
    return ms_status;
}
/**
 * @brief EOF command recieved from display-chunk. we'll set a timeout and move to a new state.
 *
 * @return status of the operation.
 *
 * @temporal synchronous, immediate
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleEOFCommandArrived()
{

    XDEBUG_DEFINE_FUNC_INFO("HandleEOFCommandArrived");

    switch (m_fsm_state)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH:

            XDEBUG_TRACE1_1(TRANSCODE_EOF_DEBUG "Setting timer to %d seconds " , EOF_DEFAULT_TIMEOUT);

            FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED);

            /*we'll start counting from this time to monitor the time for the last chunk to be sent to the client. */
            m_start_timer_tick = MS_PORT_GetTimeInMilli();
            m_read_needed_counter_after_eof_received = 0 ;

            /* set the timer */
            if (XTRUE == m_wait_edge_notification_timer.IsSet())
            {
                MS_ASSERT_ZERO(TRANSCODE_EOF_DEBUG "Should be the first time timer is set ?");
            }
            else
            {
                 /*set the timer to EOF_DEFAULT_TIMEOUT defined in .hpp file. */
                 m_wait_edge_notification_timer.Set(EOF_DEFAULT_TIMEOUT);
            }
            break;

        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED:
            /* This condition is introduce to handle suprious EOF which keep coming in case of Livestreaming, so we need to cancel the timer and reset again,
                as we are not sure which is the actual EOF */
            XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Ignoring EOF in case of RB, since we are in process of Raising EOF");
            CancelNotificationTimerIfRequired();
             /* set the timer */
            m_wait_edge_notification_timer.Set(EOF_DEFAULT_TIMEOUT);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING:
            XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Ignoring EOF As content is growing status");
            CancelNotificationTimerIfRequired();
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT:
            /* This condition is introduce to handle suprious EOF which keep coming in case of Livestreaming, so we need to cancel the timer and reset again,
                as we are not sure which is the actual EOF also move back to E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED*/
                XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Ignoring EOF in case of RB, since we are in process of Raising EOF");
                CancelNotificationTimerIfRequired();
                FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED);
                m_wait_edge_notification_timer.Set(EOF_DEFAULT_TIMEOUT);
                break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Recieved invalid state");
            break;
    }
    return MS_STATUS_OK;
}

/**
 * @brief EOF command recieved from transcoder filter with RESET flag. reset state to pass-through mode.
 *
 * @return status of the operation.
 *
 * @temporal synchronous, immediate
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleResetEOFEvent()
{

    XDEBUG_DEFINE_FUNC_INFO("HandleResetEOFEvent");
    ITEM_VARIABLE item_var_record_target_info;

    switch (m_fsm_state)
    {
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING:
            XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Ignore EOF as state is growing state");
            break;

        case E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT:

            /* anyway - reset state to PASS_THROUGH state, since the stream is now restarted */
            FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH);

            /* also reset some flags */
            m_read_needed_counter_after_eof_received = 0 ;
            m_cached_pending_bytes =0;

            /* check if timer is set and cancel it.  */
            CancelNotificationTimerIfRequired();

            /* Verify if going to play from a recording or from a RB. This affect the way
                   we handle EOF */

            m_p_item->GetVariable(
            E_ITEM_VAR_TYPE_RECORD_TARGET_INFO,
            &item_var_record_target_info);

            if (item_var_record_target_info.u.record_target_info.is_rb_recording)
            {
                m_is_playing_from_rb = XTRUE;
            }
            XDEBUG_TRACE1_1("Set m_is_playing_from_rb to %d", m_is_playing_from_rb);
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Recieved invalid state");
            break;

    }
    return MS_STATUS_OK;
}

/**
 * @brief  Recieved the first RN after the EOF command.
 *         we will set a timer to mesure the amount of time passes since receiving the command till we get the
 *         stage where eof is notified to dest. the reason for modeling the first RN and all others in diferent state is
 *         to enable better seperation of the required actions.
 *         In the first RN , we take timer , set the ancor for the amount of data required to be consequtive , and start counting.
 *         on all other RN , we should simply compare the counter to MAX. .  - TBD for code review : do we  really need this state ?
 *
 * @param p_info the read needed
 *
 * @return status . success or failure.
 *
 * @temporal synchronous ,immediate
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleFirstRNAfterEOFCmdReceived(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)

{
    XDEBUG_DEFINE_FUNC_INFO("HandleFirstRNAFterEOFCmdReceived");

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    DEST_PUSH_READ_NEEDED_INFO  read_needed_info;
    XULONG 		        split_point;

    /*Set state as the first RN was seen. */
    FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED);

    XDEBUG_TRACE1_4("decoded PTS = [%ld, %lu] at packet number = [%lu, %lu] after EOF cmd - needs to be saved",
                    MSUTILS::XI64Hi(&p_info->header.decoded_PTS), MSUTILS::XI64Low(&p_info->header.decoded_PTS),
                    MSUTILS::XI64Hi(&p_info->header.first_packet_number), MSUTILS::XI64Low(&p_info->header.first_packet_number));

    /*This is probably the common case. RN after EOF command will be reduced. */
    if(m_recommended_num_bytes_to_cach < DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header))
    {
        /*from this point , we'll compare the received RN data with this m_cached_pending_bytes */
        m_cached_pending_bytes = m_recommended_num_bytes_to_cach;

        /* header differs from the previous saved */
        XDEBUG_TRACE1_2(TRANSCODE_EOF_DEBUG " RN issued when EOF command recieved with length :%d , need to cache = %d",
                        DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header), m_cached_pending_bytes);

        /*This should be a bit complex. we need to split the header to the remaining of teh cache value. */
        split_point = p_info->header.packet_bytes_data - m_cached_pending_bytes;
	MSUTILS::SplitHeader(&p_info->header,
                             188,  /*GetAtomicUnitSize()*/
                             split_point,
                             &read_needed_info.header,
                             NULL);

        XDEBUG_TRACE1_1(TRANSCODE_EOF_DEBUG "new header generated : header=%s",
                        MSUTILS::HeaderToString(&read_needed_info.header));

        /* Since next time will be requirede to start counting , we'll move to another state. */
	m_p_attached_dest->ReadNeeded(this, &read_needed_info);
    }
    else /*good also for the case where it is equal*/
    {
        XDEBUG_TRACE1_1(TRANSCODE_EOF_DEBUG "Received RN after EOF , size is small (%d )so issue DWR immeidatly",
                        DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header));

        m_cached_pending_bytes =  DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header);

        /* it seems that amount is the same for this check. issue DWR for the entire current chunk. */
        m_read_needed_counter_after_eof_received++ ;


        XDEBUG_TRACE1_1(TRANSCODE_EOF_DEBUG" Increase eof buffer level counter, current num : %d",
                        m_read_needed_counter_after_eof_received);

        /* send DataWasRead for teh eniter data recieved. the counter will be increased if the next RN will have the same amount
           of data (m_cached_pending_bytes) . */

        data_was_read_info.bytes_read = 0;
        data_was_read_info.processing_done = XTRUE;

        m_p_attached_src->DataWasRead(this,
                                      MS_STATUS_OK,
                                      &data_was_read_info);

    }
    return MS_STATUS_OK;

}

/**
 * @brief We have already handled at least one RN after EOF commnad.
 *        we still didn't reach the max counter to send it to the client.
 *        the counter increases upon consecutive RN level.
 * @pre EOF command was already issued.
 *
 * @param p_info Read needed information
 *
 * @return status
 *
 * @temporal synchronous, immediate
 */

MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleRNWhilePendingEOFToBeIssued(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRNWhilePendingEOFToBeIssued");

    XDEBUG_TRACE1_2(TRANSCODE_EOF_DEBUG "header pointer = %p  header=%s",
		    &p_info->header, MSUTILS::HeaderToString(&p_info->header));

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    DEST_PUSH_READ_NEEDED_INFO  read_needed_info;
    XULONG 		        split_point;

	memset(&read_needed_info,0x0,sizeof(DEST_PUSH_READ_NEEDED_INFO));

	/* In MS there is two way to detect EOF of TOB Data

	1.    	This is preferred way of EOF detection during transcoding . This is based upon the bytes calculation.
		In this when First RN is called Trancoder EOF filter cache some bytes of Data, and then every subsequent RN Trancoder EOF receive more bytes to be sent to Netdest,
		it just release the older bytes cache and again cache the same number of bytes, this continues untill MS receives RN with same number of bytes as cache bytes
		4 times.On receiving EOF Transcoder EOF filter send EOF to the Next Filter.

	2.	This method is used on platforms where there's a limitation from BRCM side and they keep repeating the last frame(Like 7356),
		If the current decoded PTS reported bydriver is same the last decoded PTS then MS considered it as EOF.
		This is done if DetectEofBasedOnPts is set to True in MS.CFG.

	*/


	if(DetectEofBasedOnPts == XFALSE)
	{
		if((DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header) == m_cached_pending_bytes))
		{
			m_read_needed_counter_after_eof_received++;

			if(m_read_needed_counter_after_eof_received == MAX_EOF_COUNTER)
			{
				read_needed_info.header = p_info->header;

				ShouldSendEofCmdToDest(&read_needed_info.header.is_end_of_file);

	    		FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT);

			    /*Since we moved to a state where data should not be received we can zero our counter. */
			    m_read_needed_counter_after_eof_received = 0 ;
                /*before issuing RN , it's important to cancel the timer if set. */
                CancelNotificationTimerIfRequired();

	    		m_p_attached_dest->ReadNeeded(this, &read_needed_info);
			}
			else
			{
				/* send DataWasRead and wait for the next ReadNeeded */
            	data_was_read_info.bytes_read = 0;
            	data_was_read_info.processing_done = XTRUE;

            	m_p_attached_src->DataWasRead(this,
                                          MS_STATUS_OK,
                                          &data_was_read_info);
			}

		}
		else
		{

        	/*reset the counter. start counting from the begining . */
        	m_read_needed_counter_after_eof_received = 0 ;

			 /* header differs from the previous saved */
	        XDEBUG_TRACE1_2(TRANSCODE_EOF_DEBUG "RN issued when EOF command recieved with length :%d , cached = %d",
	                        DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header), m_cached_pending_bytes);

	        /*at this state , it must be that the RN data is bigger than the cached. */
		    MS_ASSERT(m_cached_pending_bytes < DESTINATION_HEADER_GET_TOTAL_BYTES(p_info->header));

		    /*This should be a bit complex. we need to split the header to the remaining of teh cache value. */
		    split_point = p_info->header.packet_bytes_data - m_cached_pending_bytes;

		    MSUTILS::SplitHeader(&p_info->header,
					 188, /*GetAtomicUnitSize()*/
					 split_point,
					 &read_needed_info.header,
					 NULL);

		    XDEBUG_TRACE1_1(TRANSCODE_EOF_DEBUG "new header generated : header=%s",
				    MSUTILS::HeaderToString(&read_needed_info. header));

			m_p_attached_dest->ReadNeeded(this, &read_needed_info);
		}
	}
	else
	{
		read_needed_info.header = p_info->header;
		if(p_info->header.is_pts_same == XTRUE)
		{
			ShouldSendEofCmdToDest(&read_needed_info.header.is_end_of_file);
			FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT);

            /*before issuing RN , it's important to cancel the timer if set. */
            CancelNotificationTimerIfRequired();

		}
		m_p_attached_dest->ReadNeeded(this, &read_needed_info);
	}
	return MS_STATUS_OK;
}

/**
 * @brief
 *
 * @param p_info the read needed
 *
 * @return status . success or failure.
 *
 * @temporal synchronous ,immediate
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleRNAfterEOFIsSent(
   							 _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{

	XDEBUG_DEFINE_FUNC_INFO("HandleRNAfterEOFIsSent");
	MS_STATUS status = MS_STATUS_OK;
	SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
	DEST_PUSH_READ_NEEDED_INFO  read_needed_info;

	/*In case we are playing back from RB, no need to sent EOF to NetDest filter*/
	if(m_is_playing_from_rb)
	{
		/* Reset state to PASS_THROUGH state, since EOF may come again */
    	FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH);
		read_needed_info.header = p_info->header;
		m_p_attached_dest->ReadNeeded(this,&read_needed_info);
	}
	else
	{
		XDEBUG_ERR1_0("Received data after EOF was already issued. Not sending the data to the dest, returning the RN from here");
		data_was_read_info.bytes_read = p_info->header.packet_bytes_data;
		data_was_read_info.processing_done = XTRUE;
		m_p_attached_src->DataWasRead(this,
		                          MS_STATUS_OK,
		                          &data_was_read_info);
	}
	return status;

}


/**
 * @brief method to handle data was read event.
 *
 * @param p_data_was_read_info DWR info.
 * @param ms_status status of the DWR event
 */
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::HandleDataWasReadEvent(
							     _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_data_was_read_info,
							     _in_ MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDataWasReadEvent");
    MS_STATUS status = MS_STATUS_OK;
    ITEM_EVENT   	item_event;

    switch (m_fsm_state)
    {
    	case E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED:
		  /* No handling here, DWR will be sent to the src filter for all cases anyway at the end of this function */
		  break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT:

			/* WE check if we can raise EOF to item with these conditions:
			 1. We are in eof sent state
			 2. status of DWR is OK -
			 3. fi we are playing from RB and DWR returns Error
			 else in all scenario if we got error then src filter will raise error to the upper layers.
			 This means we'll  raise EOF in transcode_playback_to_net xcon type only when we are playing back from RB.
			*/
			if(ms_status == MS_STATUS_OK)
			{
				XDEBUG_TRACE1_1("Got DWR with status OK, bytes_read = %lu, raising EOF to item", p_data_was_read_info->bytes_read);
				item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
				item_event.u.edge_reached.is_end_of_file = XTRUE;
				m_p_item->RaiseEvent(&item_event);
			}
			else
			{
				XDEBUG_ERR1_1("Got NOT ok status = %s with DWR evernt, after RN was sent with EOF=true", MS_COMMON::StatusToString(ms_status));
			}
            break;
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_INVALID:
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST:
            XDEBUG_ASSERT_ZERO("Recieved invalid state");
            break;
    }
	    m_p_attached_src->DataWasRead(this,
					ms_status,
					p_data_was_read_info);

    return status;

}


/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("CancelReadNeeded");

    XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "Cancel was called, abort all activity");
    /*If cancel , we assume no need to continue monitor
    * TBD for code review : make sure it is handled correctly in 'next' filters.
    * we expect DWR to return with the total amount sent. */
    FsmSetState(E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH);

    CancelNotificationTimerIfRequired();
    m_p_attached_dest->CancelReadNeeded(this);
}

/*---------------------------------------------------------------------------*/
void TRANSCODER_EOF_SYNC_FILTER::ShouldSendEofCmdToDest(XBOOL *is_end_of_file)
{

	 XDEBUG_DEFINE_FUNC_INFO("SendEofCmdToDestIfRequired");

	 /*In case we are playing back from RB, no need to sent EOF to NetDest filter*/
	 if(m_is_playing_from_rb)
	 {
	 	*is_end_of_file = XFALSE;
		XDEBUG_WARN1_0(TRANSCODE_EOF_DEBUG "setting Eof to false" );
	 }
	 else
	 {
	 	*is_end_of_file = XTRUE;
		XDEBUG_WARN1_0(TRANSCODE_EOF_DEBUG "setting Eof to true" );
	 }
	return;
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

/*---------------------------------------------------------------------------*/

void TRANSCODER_EOF_SYNC_FILTER::CancelNotificationTimerIfRequired(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CancelNotificationTimerIfRequired");
    XDEBUG_TRACE3_0("");

    /* check if timer is set and cancel it.  */
    if (m_wait_edge_notification_timer.IsSet())
    {
        m_wait_edge_notification_timer.Cancel();
        XDEBUG_TRACE1_0(TRANSCODE_EOF_DEBUG "cancelling m_wait_edge_notification_timer");
    }
}
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<< other functions >>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/
MS_STATUS TRANSCODER_EOF_SYNC_FILTER::LoadConfiguration(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status;

    ms_status = CONFIG_MGR_GetValueBool(
	"DetectEofBasedOnPts",
	&DetectEofBasedOnPts);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("detect EOF based on pts = %s",(DetectEofBasedOnPts?"true":"false"));

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void TRANSCODER_EOF_SYNC_FILTER::WaitEdgeNotificationTimerTick(_in_ TIMER_EVENT event,
                                                               _in_ void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("WaitEdgeNotificationTimerTick");

    TRANSCODER_EOF_SYNC_FILTER        *p_transcoder_eof_sync = (TRANSCODER_EOF_SYNC_FILTER*)p_timer_owner;

    if (event == E_TIMER_EVENT_TICKED)
    {
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        XULONG time_elapsed =
            MS_PORT_GetTimeInMilli() - p_transcoder_eof_sync->m_start_timer_tick; ;

        XDEBUG_ERR1_1("-MS_WATCHDOG-TRANSCODE Timer ticked eof still not sent, time_elapsed=%d",
                      time_elapsed);
#endif
        /*It is assumed that EOF_DEFAULT_TIMEOUT is much bigger than the reading interval from teh outptu buffer
          this is why we don't event allow state E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED)
        */
        MS_ASSERT(p_transcoder_eof_sync->m_fsm_state == E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED);

        /* set the timer again, so we can identify if we got it just a bit late */
        p_transcoder_eof_sync->m_wait_edge_notification_timer.Set(EOF_DEFAULT_TIMEOUT);
    }
    else
    {
        MS_ASSERT("TIMER event , but not timer ticked.. ");
    }

    return;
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
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD:
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD";
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_RESET_EDGE_OF_FILE:
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_RESET_EDGE_OF_FILE";
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_LAST:
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_LAST";
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_GROWING:
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_GROWING";
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_STOP_GROWING:
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_STOP_GROWING";
        case E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_WAS_READ:
            return "E_TRANSCODER_EOF_SYNC_FSM_EVENT_TYPE_DATA_WAS_READ";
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
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH:
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_PASS_THROUGH";
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED:
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_CMD_RECIEVED";
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED:
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_PENDING_TO_BE_ISSUED";
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT:
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_EOF_SENT";
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING:
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_GROWING";
        case E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST:
            return "E_TRANSCODER_EOF_SYNC_FSM_STATE_LAST";
     }

    MS_ASSERT_ZERO("Invalid TRANSCODER_EOF_SYNC_FSM_STATE to print");
    return "Illegal TRANSCODER_EOF_SYNC_FSM_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

