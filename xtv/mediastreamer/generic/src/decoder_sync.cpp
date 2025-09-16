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



/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h> /* for memset */

extern "C" {
/* project include files */
#include "ms_xdebug.h"
} /* extern "C" */

#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
#include "decoder_sync.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DECODER_SYNC_FILE_ID, "DECODER_SYNC");

using namespace MSCPP;


/***************************************************************************** \
  \Public Methods
\*****************************************************************************/


/** 
 * @brief Init function .  * 
 * 
 * @return Status OK always. 
 */

MS_STATUS DECODER_SYNC_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DECODER_SYNC_Init");
    XDEBUG_TRACE1_0(""); 
    return MS_STATUS_OK;
}

/** 
 * @brief Term the module. nothing done here. 
 * @pre Init
 * 
 */
void DECODER_SYNC_FILTER::Term(void)
{
}


/** 
 * @brief Declare the memory required. simply return OK as no memory is needed. 
 * @param num_instances number of this type instances 
 * @return Always OK. 
 */
MS_STATUS DECODER_SYNC_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/** 
 * @brief Constrocutre of DECODER_SYNC_FILTER. 
 * 
 * @param p_item releanvt to this object. 
 */

DECODER_SYNC_FILTER::DECODER_SYNC_FILTER(_in_ ITEM                     *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DECODER_SYNC_Construct");

    XDEBUG_TRACE1_1("IN this= %p\n", this);

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_DECODER_SYNC;
    
    /* save pointer to item */
    m_p_item = p_item;
    
    m_state = E_DECODER_SYNC_STATE_IDLE; 
}


/** 
 * @brief Dtor of this object. 
 * 
 */
DECODER_SYNC_FILTER::~DECODER_SYNC_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("DECODER_SYNC_Destruct");

    XDEBUG_TRACE3_0("");
}


/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/


/** 
 * @brief Attach the filter to its source and dest
 * 
 * @param p_item Item relevant to this instance. 
 * @param type attach type. srcpull, srcpush etc... 
 * @param p_other the next filter to attach. 
 * 
 */
void DECODER_SYNC_FILTER::AttachFilter(_in_ ITEM    *p_item,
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


/** 
 * @brief detach this filter from its source/dest. 
 * @pre Attach filter was called. 
 * 
 * @param p_item item it's working on this.  
 * @param type the filter type. 
 * 
 */
void DECODER_SYNC_FILTER::DetachFilter(_in_ ITEM    	*p_item,
				       _in_ ATTACH_FILTER_TYPE  	 type)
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


/** 
 * @brief Get the source of this filter. 
 * 
 * @param p_item Item relevant to this instance. 
 * 
 * @return the source filter. 
 */
MS_FILTER *DECODER_SYNC_FILTER::GetSource(_in_ ITEM       *p_item)
{
    return m_p_attached_src->SrcPullCast2Filter();
}


/** 
 * @brief Get thee destination filter. 
 * @param p_item Item relevant to this chain. 
 * 
 * @return the destination filter. 
 */

MS_FILTER *DECODER_SYNC_FILTER::GetDest(_in_ ITEM       *p_item)
{
    return m_p_attached_dest->DestPullCast2Filter();
}

/** 
 * @brief commnad relevant to this chain. 
 * 
 * @param p_cmd command inforamtion. 
 *  
 */
void DECODER_SYNC_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
	      (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
	case E_CMD_TYPE_SOURCE:
	    (m_p_attached_src->SrcPullCast2Filter())->Command(p_cmd);
	    break;
	case E_CMD_TYPE_DEST:
	    (m_p_attached_dest->DestPullCast2Filter())->Command(p_cmd);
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
/** 
 * @brief Attach destination filter. 
 * 
 * @param p_item Item holding this instance. 
 * @param p_attached_dest the destination filter . 
 * 
 */
void DECODER_SYNC_FILTER::AttachDest(_in_ ITEM     	*p_item,
				     _in_ MS_DEST_PULL 	*p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;

    return;
}

/** 
 * @brief Detach destination filter. 
 * 
 * @param p_item Item holding this instance. 
 * 
 */
void DECODER_SYNC_FILTER::DetachDest(_in_ ITEM   *p_item)
{
    m_p_attached_dest = 0;

    return;
}

/** 
 * @brief SourcePullcommand is not relevant here. 
 * 
 * @param p_caller the dest pull caller. 
 * @param p_command the command itself. 
 * 
 */
void DECODER_SYNC_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
				  _in_ const SRC_CMD       *command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");

    MS_ASSERT((command->tag >= E_SRC_CMD_UNDEF_TAG) && 
	      (command->tag <= E_SRC_CMD_LAST_TAG));
    XDEBUG_TRACE1_1("Received command %d", command->tag);
    switch (command->tag)
    {
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_LAST_TAG:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	    MS_ASSERT_ZERO("invalid command tag");
	    break;

        case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
            if (m_p_attached_src)
            {
        	m_p_attached_src->Command(this, command);
            }            
	    break;
        default:
            if (NULL != m_p_attached_src)
            {
                XDEBUG_TRACE1_1("passing command (%d) to src" , command->tag);
                m_p_attached_src->Command(this, command);
            }
            break;
    }
    return;
}

/** 
 * @brief Qeury prob. simply forward this request. 
 * 
 * @param p_caller 
 * @param p_query the query. (quantum, alignment..) 
 */

void DECODER_SYNC_FILTER::QueryProp(_in_ MS_DEST_PULL      *p_caller,
				    _in_out_ SRC_PULL_QUERY    *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PULL_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PULL_QUERY_TAG_LAST));

    m_p_attached_src->QueryProp(this, p_query);
     

    return;
}


/** 
 * @brief Read , pull filter API . simply forward the request. 
 * 
 * @param p_caller The calller filter. 
 * @param p_info  read information. 
 */
void DECODER_SYNC_FILTER::Read(_in_ MS_DEST_PULL  *p_caller,
			 _in_ const SRC_PULL_READ_INFO *p_info)
{
    m_p_attached_src->Read(this,p_info);
}


/** 
 * @brief Cancel the read request. simply pass to the source. 
 * 
 * @param p_caller the caller filter. 
 * 
 */
void DECODER_SYNC_FILTER::CancelRead(_in_ MS_DEST_PULL *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("CancelRead");
    XDEBUG_TRACE1_0("");
    
    m_p_attached_src->CancelRead(this);

}

/** 
 * @brief Cast the srcpull to filter. 
 * @return teh filter itself. 
 */

MS_FILTER *DECODER_SYNC_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*****************************************************************************\
  \DestPull interface implementation
\*****************************************************************************/

/** 
 * @brief Attach the source filter.
 * 
 * @param p_item item holding this instance. 
 * @param p_attached_src attached source. 
 */
void DECODER_SYNC_FILTER::AttachSource(_in_ ITEM     *p_item,
			       _in_ MS_SRC_PULL *p_attached_src)
{
    m_p_attached_src = p_attached_src;

    return;
}

/** 
 * @brief detach the source filter. 
 * @param p_item item of this instance. 
 * 
 */
void DECODER_SYNC_FILTER::DetachSource(_in_ ITEM     *p_item)
{
    m_p_attached_src = 0;

    return;
}

/** 
 * @brief Command handler
 * @param p_caller command caller. 
 * @param p_command the command itself. 
 */
void DECODER_SYNC_FILTER::Command(_in_ MS_SRC_PULL  *p_caller,
				  _in_ const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));
    
    if(p_command->tag == E_DEST_CMD_SET_SPEED_TAG)
    {
	DECODER_SYNC_EVENT event;
	
	XDEBUG_TRACE1_0("Recieved speed command");
	event.type = E_DECODER_SYNC_EVENT_TYPE_COMMAND; 
	event.data.p_dest_command = p_command;
	Fsm(&event); 
    }
    else
    {
	m_p_attached_dest->Command(this, p_command);
    }

    return;
}

/** 
 * @brief query prob. 
 * @param p_caller src pull caller. 
 * @param p_query request query
 */
void DECODER_SYNC_FILTER::QueryProp(_in_ MS_SRC_PULL       	*p_caller,
				    _in_out_   DEST_QUERY  	*p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    m_p_attached_dest->QueryProp(this,p_query);

    return;
}



/** 
 * @brief Read done from the source. 
 * 
 * @param p_caller the src filter. 
 * @param ms_status status of the read request
 * @param p_info read done information. 
 */
void DECODER_SYNC_FILTER::ReadDone(
    _in_ MS_SRC_PULL           	*p_caller,
    _in_ MS_STATUS                 	 ms_status,
    _in_ const DEST_PULL_READ_DONE_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ReadDone");
    XDEBUG_TRACE1_0("");
    DECODER_SYNC_EVENT event; 

    memset(&event,0,sizeof(event));

    /* if we did not receiev any content than we done want to send read done event to the FSM  */
    
    if(p_info->header.packet_bytes_data > 0)
    {
	event.type = E_DECODER_SYNC_EVENT_TYPE_READ_DONE; 
	event.status = ms_status;
	event.data.p_read_done = p_info; 
	Fsm(&event); 
    }
    else
    {
	m_p_attached_dest->ReadDone(this,
				    ms_status,
				    p_info);
    }
}

/** 
 * @brief cast to filter from destpull
 * @return filter
 */
MS_FILTER *DECODER_SYNC_FILTER::DestPullCast2Filter()
{
    return this;
}

/** 
 * @brief FSM of the filter
 * 
 * @param p_event current event. 
 */
void DECODER_SYNC_FILTER::Fsm(DECODER_SYNC_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    /* sanity check */
    MS_ASSERT((m_state > E_DECODER_SYNC_STATE_INVALID) &&
	      (m_state < E_DECODER_SYNC_STATE_LAST));
    MS_ASSERT((p_event->type > E_DECODER_SYNC_EVENT_TYPE_INVALID) &&
	      (p_event->type < E_DECODER_SYNC_EVENT_TYPE_LAST));

    /*@tbd change to trace 2 after we'll see everything is working.*/
    XDEBUG_TRACE1_3("IN this= %#x received event %s at state %s.",
		    this,
                    EventToString(p_event->type),
		    StateToString(m_state)); 
    /* dispatch to the correct handler */
    switch (p_event->type)
    {
	case E_DECODER_SYNC_EVENT_TYPE_READ_DONE: 
	    HandleReadDoneEvent(p_event->data.p_read_done,
				p_event->status);
	    break; 
	case E_DECODER_SYNC_EVENT_TYPE_COMMAND:
            HandleCommandEvent(p_event->data.p_dest_command);
	    break; 
	case E_DECODER_SYNC_EVENT_TYPE_INVALID:
	case E_DECODER_SYNC_EVENT_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("received unexpected event"); 
	    break; 
    }
}
/** 
 * @brief Saves the speed request if the state isn't passthrough. 
 * 
 * @param i_command command to cache. 
 */
void DECODER_SYNC_FILTER::CacheSpeedChangeRequest(const DEST_CMD *i_command) 
{
    XDEBUG_DEFINE_FUNC_INFO("CacheSpeedChangeRequest");
    XDEBUG_TRACE1_0("Copy command and cache it . ");
    m_dest_cmd = *i_command; 
}

/** 
 * @brief Handles the command within the state machine. (specifically set speed)
 * 
 * @param p_command needed command. 
 */
void DECODER_SYNC_FILTER::HandleCommandEvent(_in_  const DEST_CMD *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCommandEvent");
    
    XDEBUG_TRACE1_0("IN");
    if(p_command->tag != E_DEST_CMD_SET_SPEED_TAG)
    {
	m_p_attached_dest->Command(this, p_command);
    }
    else
    {
	switch(m_state)
	{
	    case E_DECODER_SYNC_STATE_PASS_THROUGH:
		/* since we're in pastthrough , this means we have received the read done reply. (and continued streaming. ) 
		   in such case , simply continue */
		m_p_attached_dest->Command(this, p_command);
		break;
	    case E_DECODER_SYNC_STATE_STALLING_SPEED:
		/* already received speed, still , cache the new one... */
		CacheSpeedChangeRequest(p_command); 
		break; 
	    case E_DECODER_SYNC_STATE_IDLE:
		CacheSpeedChangeRequest(p_command); 
		/*Normal flow on the first speed. cache it , wait for the next read done. */
		FsmChangeState(E_DECODER_SYNC_STATE_STALLING_SPEED);
		break;
	case E_DECODER_SYNC_STATE_LAST:
	case E_DECODER_SYNC_STATE_INVALID:
	    MS_ASSERT("invalid state");
	    break;
	}
    }
	
}


/*---------------------------------------------------------------------------*/

/** 
 * @brief Handles read done event. will first issue cached speed..
 * @param p_read_done read done inforamtion. 
 * @param status   status of the read request. 
 */
void DECODER_SYNC_FILTER::HandleReadDoneEvent(const DEST_PULL_READ_DONE_INFO      *p_read_done,
					   MS_STATUS                      status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDoneEvent");   

    XDEBUG_TRACE1_0("IN");

    switch(m_state)
    {
	case E_DECODER_SYNC_STATE_IDLE:
	    XDEBUG_ASSERT_ZERO("Got Read done before speed command "); 
	    break;
	case E_DECODER_SYNC_STATE_PASS_THROUGH:
	    m_p_attached_dest->ReadDone(this,status,p_read_done);
	    break;
	case E_DECODER_SYNC_STATE_STALLING_SPEED:
	    if(status != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_0("status returned not OK. "); 
	    }
	    XDEBUG_TRACE1_0("Recieved read done, while stalling speed"); 
	    m_p_attached_dest->Command(this, &m_dest_cmd);
	    
	    FsmChangeState(E_DECODER_SYNC_STATE_PASS_THROUGH);
	    
	    m_p_attached_dest->ReadDone(this,status,p_read_done);

	    break;
	case E_DECODER_SYNC_STATE_LAST:
	case E_DECODER_SYNC_STATE_INVALID:
	    MS_ASSERT("invalid state");
	    break;
    }
}
/** 
 * @brief change FSM state 
 * 
 * @param new_state 
 */ 
void DECODER_SYNC_FILTER::FsmChangeState(_in_ DECODER_SYNC_STATE  new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("FsmChangeState");
    XDEBUG_TRACE1_2("from %s, to %s",
		    StateToString(m_state),
		    StateToString(new_state));
    m_state = new_state; 
    return; 
}

/*---------------------------------------------------------------------------*/

/** 
 * @brief convert the state to string 
 * @param state request state. 
 * 
 * @return string representing the state. 
 */
const char *DECODER_SYNC_FILTER::StateToString(DECODER_SYNC_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("StateToString");
    switch(state)
    {
	case E_DECODER_SYNC_STATE_IDLE:
	    return "E_DECODER_SYNC_STATE_IDLE";
	case E_DECODER_SYNC_STATE_PASS_THROUGH:
	    return "E_DECODER_SYNC_STATE_PASS_THROUGH";
	case E_DECODER_SYNC_STATE_STALLING_SPEED:
	    return "E_DECODER_SYNC_STATE_STALLING_SPEED";
	case E_DECODER_SYNC_STATE_LAST:
	    return "E_DECODER_SYNC_STATE_LAST";
	case E_DECODER_SYNC_STATE_INVALID:
	    return "E_DECODER_SYNC_STATE_INVALID";
    }
    MS_ASSERT_ZERO("Invalid DECODER_SYNC_STATE to print");
    return "Illegal DECODER_SYNC_STATE";

}

/*---------------------------------------------------------------------------*/

/** 
 * @brief Cast events to strings for debug. 
 * 
 * @param type event type
 * 
 * @return string represent the event. 
 * 
 */
const char *DECODER_SYNC_FILTER::EventToString(DECODER_SYNC_EVENT_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("EventToString");
    switch (type)
    {
	case E_DECODER_SYNC_EVENT_TYPE_READ_DONE: 
	    return "E_DECODER_SYNC_EVENT_TYPE_READ_DONE";
	case E_DECODER_SYNC_EVENT_TYPE_COMMAND:
	    return "E_DECODER_SYNC_EVENT_TYPE_COMMAND"; 
	case E_DECODER_SYNC_EVENT_TYPE_INVALID:
	    return "E_DECODER_SYNC_EVENT_TYPE_INVALID";
	case E_DECODER_SYNC_EVENT_TYPE_LAST:
	     return "E_DECODER_SYNC_EVENT_TYPE_LAST";
    }
    MS_ASSERT_ZERO("Invalid DECODER_SYNC_EVENT_TYPE to print");
    return "Illegal DECODER_SYNC_EVENT_TYPE";

}


