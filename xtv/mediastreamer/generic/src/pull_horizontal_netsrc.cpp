/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: pull_netsrc.cpp $    $Revision: $
  VSS last change:    $Author: akatz $    $Date: 5/7/2010 $    $Modtime: $


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

/* project include files */
extern "C" {
#include "ms_types.h"
#include "ms_xdebug.h"
#include "graphs.h"
#include "config_mgr.h"
} // extern "C"

#include "memory_mgr.hpp"
#include "item.hpp"
#include "pull_horizontal_netsrc.hpp"
#include "flm_net_layer.hpp"
#include "ms_common.hpp"

using namespace MSCPP;


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PULL_HORIZONTAL_NETSRC_FILE_ID, "PULL_HORIZONTAL_NETSRC");

/* This union shall contain all types inheriting from NETWORK_LAYER that this
   filter shall use. */
typedef union
{
    unsigned char flm_net_layer[sizeof(FLM_NET_LAYER)];
} NETSRC_MAX_NETWORK_LAYER_SIZE;

/*********************************************  
functions
**********************************************/
void ItemNetResetEmptyCallback(ITEM* p_this);


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Config file params */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS PULL_HORIZONTAL_NETSRC_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PULL_HORIZONTAL_NETSRC_FILTER::Init");
    MS_STATUS status = MS_STATUS_OK;

    /* load config file */
    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_NETWORK_CONNECTION,
				   E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC,
				   HandleOpenNetworkConnectionJob);
	
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SEND_SPEED_CMD,
				   E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC,
				   HandleSendSpeedCmdJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_TEMPORARILY_CLOSE_NETWORK_CONNECTION,
				   E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC,
				   HandleTemporarilyCloseNetworkConnectionJob);


    /* initialize all classed that will be constructed from this filter */
    FLM_NET_LAYER::Init();

    XDEBUG_TRACE3_0("init complete");

XDEBUG_EXIT_POINT:
    return status;
}

/*===========================================================================*/
void PULL_HORIZONTAL_NETSRC_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS PULL_HORIZONTAL_NETSRC_FILTER::DeclareMemory(int num_instances)
{
    MS_STATUS ms_status = MS_STATUS_OK;

    ms_status = MEMORY_MGR::DeclareNeededMemory(
    		            sizeof(NETSRC_MAX_NETWORK_LAYER_SIZE), num_instances);
    return ms_status;
}

/*===========================================================================*/
PULL_HORIZONTAL_NETSRC_FILTER::PULL_HORIZONTAL_NETSRC_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_HORIZONTAL_NETSRC_FILTER::Construct");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* init super classes */
    m_type 	      = E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC;
    m_num_items       = 0;
    m_p_attached_dest = (MS_DEST_PULL*)XNULL;
    m_p_item 	      = p_item;
    m_speed           = 0;
    m_pending_bytes_read = 0;

    m_state = E_NET_SRC_STATE_CLOSED;
    m_p_net_layer = NULL;
    
    memset (m_url, 0, sizeof(m_url));
	
    m_p_net_layer_inplace = MEMORY_MGR::malloc(sizeof(NETSRC_MAX_NETWORK_LAYER_SIZE));
    if (m_p_net_layer_inplace == XNULL)
    {
	MS_ASSERT_ZERO("Network Writer allocation failed.");
	return;
    }

    m_item_nfy_net_rst = ItemNetResetEmptyCallback;
	
    return;
}

/*===========================================================================*/
PULL_HORIZONTAL_NETSRC_FILTER::~PULL_HORIZONTAL_NETSRC_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_HORIZONTAL_NETSRC_FILTER::Destruct");
    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    m_state = E_NET_SRC_STATE_INVALID;
    if (m_p_net_layer != XNULL)
    {
	m_p_net_layer->~NET_LAYER();
    }
    if (m_p_net_layer_inplace != XNULL)
    {
	MEMORY_MGR::free(m_p_net_layer_inplace);
    }
    return;
}


/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/

/*===========================================================================*/
void PULL_HORIZONTAL_NETSRC_FILTER::AttachFilter(_in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void        *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER *p_other_filter;
    MS_DEST_PULL *p_other_dest_pull;

    MS_ASSERT((type >= E_ATTACH_SOURCE_FILTER) &&
	      (type <= E_ATTACH_COPIER));

    switch (type)
    {
	case E_ATTACH_SOURCE_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("Invalid attach filter type");
	    break;

        case E_ATTACH_DEST_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(p_item,
					 E_ATTACH_SOURCE_PULL,
					 (MS_SRC_PULL*)this);
            break;

        case E_ATTACH_DEST_PULL:
            p_other_dest_pull = (MS_DEST_PULL*)p_other;
            p_other_dest_pull->AttachSource(p_item,
					    this);
            break;
    }
    return;
}

/*===========================================================================*/
void PULL_HORIZONTAL_NETSRC_FILTER::DetachFilter(_in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    MS_ASSERT((type >= E_ATTACH_SOURCE_FILTER) &&
	      (type <= E_ATTACH_COPIER));

    XDEBUG_TRACE3_0("");

    switch (type)
    {
	case E_ATTACH_SOURCE_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("Invalid detach filter type");
	    break;

        case E_ATTACH_DEST_FILTER:
            DetachDest(p_item);
            break;
    }
    return;
}

/*===========================================================================*/
MS_FILTER *PULL_HORIZONTAL_NETSRC_FILTER::GetSource(_in_ ITEM  *p_item)
{
    return (MS_FILTER*)XNULL;
}

/*===========================================================================*/
MS_FILTER *PULL_HORIZONTAL_NETSRC_FILTER::GetDest(ITEM  *p_item)
{
    return m_p_attached_dest->DestPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
void PULL_HORIZONTAL_NETSRC_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
	      (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
	case E_CMD_TYPE_INVALID:
	case E_CMD_TYPE_LAST:
	    MS_ASSERT_ZERO("unknown command type");
	    break;

	case E_CMD_TYPE_SOURCE:
	    Command(NULL,
		    &p_cmd->data.src_cmd);
	    break;

	case E_CMD_TYPE_DEST:
	    m_p_attached_dest->Command(this,
				       &p_cmd->data.dest_cmd);
	    break;
    }
    return;
}


/*****************************************************************************\
  \SrcPull interface implementation
\*****************************************************************************/

/*===========================================================================*/
void PULL_HORIZONTAL_NETSRC_FILTER::AttachDest(_in_ ITEM     	*p_item,
					   _in_ MS_DEST_PULL 	*p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;
    return;
}

/*===========================================================================*/
void PULL_HORIZONTAL_NETSRC_FILTER::DetachDest(_in_ ITEM    *p_item)
{
    m_p_attached_dest = (MS_DEST_PULL*)XNULL;
    return;
}


/*===========================================================================*/
MS_FILTER *PULL_HORIZONTAL_NETSRC_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*===========================================================================*/
void PULL_HORIZONTAL_NETSRC_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
					_in_ const SRC_CMD *command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");

    MS_ASSERT((command->tag >= E_SRC_CMD_UNDEF_TAG) &&
	      (command->tag <= E_SRC_CMD_LAST_TAG));

    switch (command->tag)
    {
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	case E_SRC_CMD_LAST_TAG:
        case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	default:
	    XDEBUG_ERR1_1("Command %d is not expected in PULL_HORIZONTAL_NETSRC", command->tag);
            MS_ASSERT_ZERO("Invalid command in PULL_HORIZONTAL_NETSRC");
            break;
    }
    return;
}

/*===========================================================================*/
void PULL_HORIZONTAL_NETSRC_FILTER::QueryProp(_in_ MS_DEST_PULL       *p_caller,
					  _in_out_ SRC_PULL_QUERY *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullQueryProp");

    XDEBUG_TRACE3_3("IN p_query= %#x, p_caller= %#x, query_tag= %d \n",
                    p_query, p_caller, p_query->tag);

    MS_ASSERT((p_query->tag >= E_SRC_PULL_QUERY_TAG_INVALID) &&
	      (p_query->tag <= E_SRC_PULL_QUERY_TAG_LAST));

    switch (p_query->tag)
    {
	case E_SRC_PULL_QUERY_TAG_INVALID:
	case E_SRC_PULL_QUERY_TAG_LAST:
	    MS_ASSERT_ZERO("Invalid query tag");
	    break;

        case E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE:
	    /* AKATZ - buffer pump can query in quantum size of 1 */
            p_query->data.quantum_data.num_bytes =1;
            XDEBUG_TRACE3_1("OUT p_query->quantum_data.num_bytes= %d \n",
                            p_query->data.quantum_data.num_bytes);
            break;

	case E_SRC_PULL_QUERY_TAG_ALIGNMENT:
	    MS_ASSERT_ZERO("Invalid query tag");
    }
    return;
}

/*===========================================================================*/
void PULL_HORIZONTAL_NETSRC_FILTER::Read(_in_ MS_DEST_PULL     		*p_caller,
						_in_ const SRC_PULL_READ_INFO 	*p_params)
{
    XDEBUG_DEFINE_FUNC_INFO("Read");
    FSM_DATA fsm_data;

    /* sanity test*/
    MS_ASSERT(m_p_net_layer != NULL);

    fsm_data.p_read_info = p_params;

    Fsm(E_FSM_EVENT_READ, &fsm_data);

    return;
}

/*===========================================================================*/
void PULL_HORIZONTAL_NETSRC_FILTER::CancelRead(_in_ MS_DEST_PULL  *p_caller)
{
	XDEBUG_DEFINE_FUNC_INFO("CancelRead");
    DEST_PULL_READ_DONE_INFO    read_done_info;
    MS_STATUS                   ms_status = MS_STATUS_OK;
    
    XDEBUG_TRACE1_0("");
    
    /*except from regular cancel read there could be a special case in which we know a n/w reset occured and we are about to open a new connection.
      in the transition graph, buffer pump is waiting for read done and thus sends cancel read request to the src filter which is in idle state then
      when we recive this cancel read we know that there is nothing to cancel and reply with empty read done so bufferpump would be able to
      continue with halt buffering.*/
    
    if( m_state ==  E_NET_SRC_STATE_WAITING_READ_DONE)
    {
	m_p_net_layer->Cancel();
    }
    else
    {
	/*Ignore and return empty ReadDone as we know there is nothing to cancel and we are in transition*/
	/* initialize read done info */
	memset(&read_done_info, 0, sizeof(read_done_info));
	/* fill in the header 0 bytes and EOF/BOF flag raised if needed */
	/*we are sure we want get cancel read [read returns to buffer pump synch.] in eof state so no need to fill the EOF/BOF headers  */
	FillDefaultHeader(&read_done_info.header, 0, XFALSE,XFALSE);
	
	XDEBUG_TRACE1_1("send read done with header %s",
			MSUTILS::HeaderToString(&read_done_info.header));
	m_p_attached_dest->ReadDone(this,ms_status,&read_done_info);
	
    }
}

/*---------------------------------------------------------------------------*/
void PULL_HORIZONTAL_NETSRC_FILTER::Fsm(_in_ FSM_EVENT        event,
					       _in_ FSM_DATA         *p_data)
/*!<
  \Description: The finite state machine
  \Parameters:
  \- event  : The event sent to the fsm
  \- p_data   : Pointer to the attached data sent with the event

  \-Notes :
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");
    
    unsigned int        rounded_size;
    NET_LAYER::NETWORK_HEADER 	 header;
    NET_LAYER::NETWORK_HEADER 	*p_header;

    XDEBUG_TRACE1_3("this 0x%x Received event %s, in state %s",
		    this,
		    NetSrcFsmEventToString(event),
		    NetSrcFsmStateToString(m_state));

    MS_ASSERT((m_state >= E_NET_SRC_STATE_INVALID) &&
	      (m_state <= E_NET_SRC_STATE_LAST));

    MS_ASSERT((event >= E_FSM_EVENT_INVALID) &&
	      (event <= E_FSM_EVENT_LAST));

    switch (m_state)
    {
	case E_NET_SRC_STATE_INVALID:
	case E_NET_SRC_STATE_LAST:
	    MS_ASSERT_ZERO("Unknown state");
	    /*ignore*/
	    break;

	case E_NET_SRC_STATE_CLOSED:
	    switch (event)
	    {
		case E_FSM_EVENT_INVALID:
		case E_FSM_EVENT_OPEN_DONE:
		case E_FSM_EVENT_CLOSE:
		case E_FSM_EVENT_CLOSE_DONE:
		case E_FSM_EVENT_TEMPORARY_OPEN:
		case E_FSM_EVENT_TEMPORARY_CLOSE:
		case E_FSM_EVENT_READ:
		case E_FSM_EVENT_READ_DONE:
		case E_FSM_EVENT_NETWORK_ERROR:
		case E_FSM_EVENT_READ_RESPONSE_DONE:
		case E_FSM_EVENT_LAST:
		    MS_ASSERT_ZERO("Unexepected event in "
				   "E_NET_SRC_STATE_CLOSED");
		    /*ignore*/
		    break;

		case E_FSM_EVENT_OPEN:
		    SetState(E_NET_SRC_STATE_OPENING_CLOSING);
		    /* use speed and last viewed byte offset */
		    HandleOpenEvent(XFALSE);
		    break;
	    }
	    break;

	case E_NET_SRC_STATE_OPENING_CLOSING:
	    switch (event)
	    {
		case E_FSM_EVENT_INVALID:
		case E_FSM_EVENT_OPEN:
		case E_FSM_EVENT_CLOSE:
		case E_FSM_EVENT_TEMPORARY_OPEN:
		case E_FSM_EVENT_TEMPORARY_CLOSE:
		case E_FSM_EVENT_READ:
		case E_FSM_EVENT_READ_DONE:
		case E_FSM_EVENT_READ_RESPONSE_DONE:
		case E_FSM_EVENT_LAST:
		    MS_ASSERT_ZERO("Unexepected event in "
				   "E_NET_SRC_STATE_CLOSED");
		    /*ignore*/
		    break;

		case E_FSM_EVENT_OPEN_DONE:
		    SetState(E_NET_SRC_STATE_IDLE);
		    m_p_item->JobDone(
			MS_JOB_ID_OPEN_NETWORK_CONNECTION,
			p_data->p_net_layer_response->ms_status);
		    break;

		case E_FSM_EVENT_CLOSE_DONE:
		    SetState(E_NET_SRC_STATE_CLOSED);
		    m_p_item->JobUndone(MS_JOB_ID_OPEN_NETWORK_CONNECTION);
		    break;

		case E_FSM_EVENT_NETWORK_ERROR:
		    /* raise error to Item */
		    m_p_item->FatalError(p_data->p_net_layer_response->ms_status);
		    break;
	    }
	    break;
	    
        case E_NET_SRC_STATE_IDLE:
        case E_NET_SRC_STATE_EOF: /* EOF is just like idle, only that reads are ignored */
            switch (event)
            {
		case E_FSM_EVENT_INVALID:
		case E_FSM_EVENT_OPEN:
		case E_FSM_EVENT_OPEN_DONE:
		case E_FSM_EVENT_CLOSE_DONE:
		case E_FSM_EVENT_TEMPORARY_OPEN:
		case E_FSM_EVENT_READ_DONE:
		case E_FSM_EVENT_READ_RESPONSE_DONE:
		case E_FSM_EVENT_LAST:
		    MS_ASSERT_ZERO("Unexepected event in "
				   "E_NET_SRC_STATE_IDLE");
		    /*ignore*/
		    break;

		case E_FSM_EVENT_CLOSE:
		    SetState(E_NET_SRC_STATE_OPENING_CLOSING);
		    /* Use the Reader object to close the connection */
		    HandleCloseEvent();
		    break;

		case E_FSM_EVENT_TEMPORARY_CLOSE:
		    SetState(E_NET_SRC_STATE_TRANSITIONING);
		    /* Use the Reader object to close the connection */
		    HandleCloseEvent();
		    break;

                case E_FSM_EVENT_READ:
		    if (m_state == E_NET_SRC_STATE_EOF)
		    {
			/* saves the panding read info for later use */
			m_pending_read_info = *p_data->p_read_info;
			HandleReadAfterEofEvent();
		    }
		    else
		    {
			SetState(E_NET_SRC_STATE_WAITING_READ_DONE);
			/* saves the panding read info for later use */
			m_pending_read_info = *p_data->p_read_info;
			HandleReadEvent();
		    }
		    break;

		case E_FSM_EVENT_NETWORK_ERROR:
		    /* raise error to Item */
		    m_p_item->FatalError(p_data->p_net_layer_response->ms_status);
		    break;
            }
	    break;

        case E_NET_SRC_STATE_WAITING_READ_DONE:
            switch (event)
            {
		case E_FSM_EVENT_INVALID:
		case E_FSM_EVENT_OPEN:
		case E_FSM_EVENT_OPEN_DONE:
		case E_FSM_EVENT_CLOSE:
		case E_FSM_EVENT_CLOSE_DONE:
		case E_FSM_EVENT_READ:
		case E_FSM_EVENT_TEMPORARY_OPEN:
		case E_FSM_EVENT_TEMPORARY_CLOSE:
		case E_FSM_EVENT_NETWORK_ERROR:
		case E_FSM_EVENT_READ_RESPONSE_DONE:
		case E_FSM_EVENT_LAST:
		    MS_ASSERT_ZERO("Unexepected event in "
				   "E_NET_SRC_STATE_WAITING_READ_DONE");
		    /*ignore*/
		    break;

        case E_FSM_EVENT_READ_DONE:
		/*after chunked encoding we do not expect to get this STATUS   */
		MS_ASSERT((p_data->p_net_layer_response->ms_status !=
					MS_STATUS_POSITION_OUT_OF_BOUNDS));
		
		/* MS_STATUS_OPERATION_CANCELED  is returned by flm in case we canceled the read and is not considered as an error */
		if(MS_STATUS_OPERATION_CANCELED == p_data->p_net_layer_response->ms_status)
		{
		    XDEBUG_TRACE1_0("got MS_STATUS_OPERATION_CANCELED from FLM net layer - changing to SM status ok");
		    p_data->p_net_layer_response->ms_status = MS_STATUS_OK;
		}
		/* @todo: should this be replaced with a query for E_DEST_QUERY_TAG_READ_REQUIREMENTS?
		   if so, are we sure that someone set hte item packet? */
		rounded_size = p_data->p_net_layer_response->actual_size - 
		    (p_data->p_net_layer_response->actual_size % MPEG_PACKET_SIZE);
		XDEBUG_TRACE1_2("read_done actual_size %u, rounded size %u",
				p_data->p_net_layer_response->actual_size,
				rounded_size);
		if (p_data->p_net_layer_response->actual_size != rounded_size)
		{
		    XDEBUG_TRACE1_0("Data was not a multiple of whole packets, rounded down");
		}
		
		/* special handling for REDIRECTION */
		if (p_data->p_net_layer_response->ms_status == MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED)
		{
		    SetState(E_NET_SRC_STATE_WAIT_READ_RESPONSE_DONE);
		    /* Get the redirected URL info from the net layer */
		    m_p_net_layer->Recv(&m_network_headers);
		}
		/* special handling for NETWORK_RESET */
		else if (p_data->p_net_layer_response->ms_status == MS_STATUS_NETWORK_RESET)
		{
		    SetState(E_NET_SRC_STATE_IDLE);
		    XDEBUG_TRACE1_0("got network reset - notifying item");
		    m_item_nfy_net_rst(m_p_item);
		}
		else
		{
		    /*important: this indicates Edge reached. it can be EOF or BOF */
		    if (p_data->p_net_layer_response->is_eof)
			
		    {
			SetState(E_NET_SRC_STATE_EOF);
		    }
		    else
		    {
			/* if there was no error and no EOF, we do not expect to receive
			   non packet-aligned data */
			XDEBUG_ASSERT(rounded_size ==
				      p_data->p_net_layer_response->actual_size);
			SetState(E_NET_SRC_STATE_IDLE);
		    }
		    HandleReadDoneEvent(p_data->p_net_layer_response->ms_status,
					rounded_size,
					p_data->p_net_layer_response->is_eof);
		    /* no more bytes are pending */
		    m_pending_bytes_read = 0;
		}
		break;
            }
            break;
	    
	case E_NET_SRC_STATE_WAIT_READ_RESPONSE_DONE:
	    switch (event)
	    {
		case E_FSM_EVENT_INVALID:
		case E_FSM_EVENT_OPEN:
		case E_FSM_EVENT_OPEN_DONE:
		case E_FSM_EVENT_CLOSE:
		case E_FSM_EVENT_CLOSE_DONE:
		case E_FSM_EVENT_READ:
		case E_FSM_EVENT_READ_DONE:
		case E_FSM_EVENT_TEMPORARY_OPEN:
		case E_FSM_EVENT_TEMPORARY_CLOSE:
		case E_FSM_EVENT_NETWORK_ERROR:
		case E_FSM_EVENT_LAST:
		    MS_ASSERT_ZERO("Unexepected event in "
				   "E_NET_SRC_STATE_WAIT_READ_RESPONSE_DONE");
		    /*ignore*/
		    break;

		case E_FSM_EVENT_READ_RESPONSE_DONE:
		    /* keep record of new url */
		    header.m_type = NET_LAYER::E_NETWORK_HEADER_REDIRECTED_URL;
		    p_header = m_network_headers.Find(&header);

		    XDEBUG_ASSERT(p_header != NULL);
		    
		    if (p_header != NULL)
		    {
		        memset (m_url, 0, sizeof(m_url));
			strncpy(m_url, p_header->u.m_p_url, sizeof(m_url));
			XDEBUG_TRACE1_1("redirected URL is %s", m_url);
		    }
			SetState(E_NET_SRC_STATE_IDLE);
		    XDEBUG_TRACE1_0("got network redirection, aquired new URL  - notifying item");
		    m_item_nfy_net_rst(m_p_item);
	    }
	    break;

	case E_NET_SRC_STATE_TRANSITIONING:
            switch (event)
            {
		case E_FSM_EVENT_INVALID:
		case E_FSM_EVENT_OPEN:
		case E_FSM_EVENT_CLOSE:
		case E_FSM_EVENT_TEMPORARY_OPEN:
		case E_FSM_EVENT_TEMPORARY_CLOSE:
		case E_FSM_EVENT_READ:
		case E_FSM_EVENT_READ_DONE:
		case E_FSM_EVENT_NETWORK_ERROR:
		case E_FSM_EVENT_READ_RESPONSE_DONE:
		case E_FSM_EVENT_LAST:
		    MS_ASSERT_ZERO("Unexepected event in "
				   "E_NET_SRC_STATE_WAITING_READ_DONE");
		    /*ignore*/
		    break;

 		case E_FSM_EVENT_CLOSE_DONE:
		    SetState(E_NET_SRC_STATE_TEMPORARILY_CLOSED);
			m_p_net_layer->~NET_LAYER();
		    /* notify that job is done */
		    m_p_item->JobDone(
			MS_JOB_ID_TEMPORARILY_CLOSE_NETWORK_CONNECTION,
			p_data->p_net_layer_response->ms_status);
		    break;

 		case E_FSM_EVENT_OPEN_DONE:
		    SetState(E_NET_SRC_STATE_IDLE);
		    m_p_item->JobDone(
			MS_JOB_ID_OPEN_NETWORK_CONNECTION,
			p_data->p_net_layer_response->ms_status);
		    break;

	    }
	    break;

	case E_NET_SRC_STATE_TEMPORARILY_CLOSED:
            switch (event)
            {
		case E_FSM_EVENT_INVALID:
		case E_FSM_EVENT_OPEN_DONE:
		case E_FSM_EVENT_CLOSE:
		case E_FSM_EVENT_CLOSE_DONE:
		case E_FSM_EVENT_TEMPORARY_OPEN:
		case E_FSM_EVENT_TEMPORARY_CLOSE:
		case E_FSM_EVENT_READ:
		case E_FSM_EVENT_READ_DONE:
		case E_FSM_EVENT_NETWORK_ERROR:
		case E_FSM_EVENT_READ_RESPONSE_DONE:
		case E_FSM_EVENT_LAST:
		    MS_ASSERT_ZERO("Unexepected event in "
				   "E_NET_SRC_STATE_WAITING_READ_DONE");
		    /*ignore*/
		    break;

 		case E_FSM_EVENT_OPEN:
		    SetState(E_NET_SRC_STATE_TRANSITIONING);
		    /* re-open the network connection */
		    /* use speed and aproximated offset */		    
		    HandleOpenEvent(XTRUE);
		    break;
	    }
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void PULL_HORIZONTAL_NETSRC_FILTER::SetState(_in_ NET_SRC_STATE state)
/*!<
  \Description: Sets the state for the finite state machine
  \Parameters:
  \- state : The new state
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetState");

    XDEBUG_TRACE2_3("this 0x%x changing from state %s to %s",
		    this,
		    NetSrcFsmStateToString(m_state),
		    NetSrcFsmStateToString(state));
    m_state = state;

    return;
}

/** 
 * @brief Handle's the Open event, when the filter is in the CLOSED state, i.e.
 * the regular open job.
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void MSCPP::PULL_HORIZONTAL_NETSRC_FILTER::HandleOpenEvent(
    _in_ XBOOL use_speed )
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpenEvent");
    ITEM_VARIABLE        item_variable;
    ITEM_VARIABLE        item_var_connetion_type;
    ITEM_VARIABLE        item_var_speed;
    ITEM_VARIABLE        item_var_timeout;
    ITEM_VARIABLE        item_var_position;
    XLONG                position = FLM_NET_LAYER_INVALID_POSITION;
    XLONG 		 speed    = FLM_NET_LAYER_INVALID_SPEED;
    int                  timeout = 0;
    memset (&item_variable, 0, sizeof(item_variable));
    
    
    /* get network connection type */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE,
	&item_var_connetion_type);

    /*get timeout*/
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_SERVER_TIMEOUT,
	&item_var_timeout);
    timeout = item_var_timeout.u.server_timeout.timeout;
    if (timeout != -1)
    {
	XDEBUG_TRACE1_1("Got timeout = %d", timeout);
    }
    else /*timeout is -1 which means it was not set */
    {
	XDEBUG_WARN1_0("Timeout was not given by client - not performing set opt on timeout ");
    }
    
    /*get path source var - for url */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_SOURCE_PATH,
			  &item_variable);
    
    /* if not URL is not already set, set it from the Item variable */
    if (strlen(m_url) == 0)
    {
	/* keep url in object for future reference */
		strncpy(m_url, item_variable.u.source_path.p_path, MS_MAX_HTTP_URL_LEN);
    }
    
    XDEBUG_TRACE1_1("got URL is %s", m_url);
    
    /* get current position */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_CURRENT_POSITION,
			&item_var_position);
    position = MSUTILS::XI64Low(&item_var_position.u.position.position_in_msec);
    MS_ASSERT(MSUTILS::XI64Hi(&item_var_position.u.position.position_in_msec) == 0);
    XDEBUG_TRACE1_2("got  position: (%ld, %lu) from item, passing low part as position to flm net layer",
                    MSUTILS::XI64Hi(&item_var_position.u.position.position_in_msec),
                    MSUTILS::XI64Low(&item_var_position.u.position.position_in_msec));

    /* construct the correct son */
    switch(item_var_connetion_type.u.network_layer_type.network_layer_type)
    {
	case E_NETWORK_LAYER_TYPE_HTTP:
	    XDEBUG_ASSERT_ZERO("HTTP Network reader not supported by this filter");
	    break;
	    
	case E_NETWORK_LAYER_TYPE_FLM:	    
	    if (use_speed)
	    {
		/* get speed */
		m_p_item->GetVariable(E_ITEM_VAR_TYPE_SPEED,
				      &item_var_speed);
		/*add dlna speed header only if the speed is not 1000 */
		if(item_var_speed.u.speed.speed != 1000)
		{
		   speed = item_var_speed.u.speed.speed;
		}
		else /*if the speed is 1000 then do not send dlna header */
		{
		    speed = FLM_NET_LAYER_INVALID_SPEED;
		}
		XDEBUG_TRACE1_1("Opening connection with speed=%d",item_var_speed.u.speed.speed);
	    }
	    
	    
	    /* construct HTTP network reader */
	    m_p_net_layer =	
		new(m_p_net_layer_inplace) FLM_NET_LAYER(m_url,
							 position,
							 timeout,/* timeout for read commands in milli */
							 speed,
							 NetLayerCallback,
							 (void*)this,
							 this);
	    break;
	    
	default:
	    MS_ASSERT_ZERO("net layer type undefined");
    }
    
    
    /* Use the Reader object to open the connection */
    m_p_net_layer->Open();
    XDEBUG_TRACE1_0("requested to open the reader");
}

/** 
 * @brief handle's the close event. Closing the network reader
 * @pre 
 * 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void PULL_HORIZONTAL_NETSRC_FILTER::HandleCloseEvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCloseEvent");
    
    /* Use the Reader object to close the connection */
    m_p_net_layer->Close();   
}

/*---------------------------------------------------------------------------*/
void PULL_HORIZONTAL_NETSRC_FILTER::HandleReadEvent()
/*!<
  \Description: Executes the read requests - accessing the file system
  \Parameters:
  \- p_params : The paramaters passed witht he pre-read
  \Returns: Success or failure of the pre-read.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadEvent");
    SRC_PULL_READ_INFO      read_info = m_pending_read_info;

    /* @todo define the size of this array in a variable */
    NET_LAYER::NETWORK_CHUNK    network_chunk;
    
    m_network_chunks.Clear();
    XDEBUG_TRACE1_5("IN p_dest= %#x p_dest_aux= %#x num_bytes=%d, "
		    "max_bytes=%d, max_byte_aux=%d",
                    read_info.p_dest,
		    read_info.p_dest_aux,
		    read_info.num_bytes,
		    read_info.max_bytes,
		    read_info.max_bytes_aux);

    if (m_pending_bytes_read > 0)
    {
	/* take into consideration pending bytes read */
	read_info.num_bytes -= m_pending_bytes_read;

	/* if read less than max_bytes, only update p_dest pointer */
	if (m_pending_bytes_read < read_info.max_bytes)
	{	
	    read_info.p_dest += m_pending_bytes_read;
	    read_info.max_bytes -= m_pending_bytes_read;
	}
	else /* bytes read spans dest and dest_aux */
	{
	    /* num = m_pending_bytes_read - max_bytes */
	    read_info.p_dest =
		read_info.p_dest_aux + (m_pending_bytes_read - read_info.max_bytes);
	    read_info.max_bytes =
		read_info.max_bytes_aux - (m_pending_bytes_read - read_info.max_bytes);
	}
    
	XDEBUG_TRACE1_6("pending_bytes_read = %u, updated:  p_dest= %#x p_dest_aux= %#x num_bytes=%d, "
			"max_bytes=%d, max_byte_aux=%d",
			m_pending_bytes_read,
			read_info.p_dest,
			read_info.p_dest_aux,
			read_info.num_bytes,
			read_info.max_bytes,
			read_info.max_bytes_aux);
    }
    
    /* sanity test */
    MS_ASSERT(read_info.num_bytes <=
	      (read_info.max_bytes + read_info.max_bytes_aux));
    /* AKATZ - is it possibale that num_bytes is smaller then max+max_aux?? shoudl I loop on it?,
       AZ - yes, I think so, but I don't see the need to loop. */
    /*
      The net source should not get a request to read zero bytes.
      if there is such a request, the filter issuing that request
      should be fixed
    */
    MS_ASSERT(read_info.num_bytes > 0);

    XDEBUG_TRACE1_0("go to read from reader");
    
    /* if need to read only into p_dest */
    if (read_info.num_bytes <= read_info.max_bytes)
    {
	network_chunk.m_p_buff      = read_info.p_dest;
	network_chunk.m_buff_length = read_info.num_bytes;
	m_network_chunks.Insert(&network_chunk);

    }
    else /* need to read into p_dest_aux also */
    {
	network_chunk.m_p_buff      = read_info.p_dest;
	network_chunk.m_buff_length = read_info.max_bytes;
	m_network_chunks.Insert(&network_chunk);
	network_chunk.m_p_buff      = read_info.p_dest_aux;
	network_chunk.m_buff_length = read_info.num_bytes - read_info.max_bytes;
	m_network_chunks.Insert(&network_chunk);
    }
    
    m_p_net_layer->Recv(&m_network_chunks);

    return;
}

/*---------------------------------------------------------------------------*/
void PULL_HORIZONTAL_NETSRC_FILTER::HandleReadAfterEofEvent()
/*!<
  \Description: Since we have alrady seen EOF, we'll simply ignore the read
  and respong with a read_done message
  \Parameters:
  \- p_params : The paramaters passed witht he pre-read
  \Returns: Success or failure of the pre-read.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadAfterEofEvent");
    DEST_PULL_READ_DONE_INFO    read_done_info;
    MS_STATUS                   ms_status = MS_STATUS_OK;
    XBOOL is_eof = XFALSE;
    XBOOL is_bof = XFALSE;
    XDEBUG_TRACE1_0("IN");

    /* initialize struct */
    memset(&read_done_info, 0, sizeof(read_done_info));
    FillEdgeInformation(&is_eof,&is_bof);
    FillDefaultHeader(&read_done_info.header, 0, is_eof, is_bof);
    XDEBUG_TRACE1_1("send read done with header %s",
		    MSUTILS::HeaderToString(&read_done_info.header));
    /* notify dest that read was done */
    m_p_attached_dest->ReadDone(this,
				ms_status,
				&read_done_info);
    return;
}

/*---------------------------------------------------------------------------*/
void MSCPP::PULL_HORIZONTAL_NETSRC_FILTER::FillEdgeInformation(XBOOL *is_eof, XBOOL *is_bof)
{
    XDEBUG_DEFINE_FUNC_INFO("FillEdgeInformation");
    
    int 		speed = 0;    
    ITEM_VARIABLE 	item_var;
    
    /*if speed is 0 - a special case in which we paused right before reaching EOF/BOF
      we need to query the last speed from item */ 
    if(m_speed == 0)
    {
	m_p_item->GetVariable(E_ITEM_VAR_TYPE_LAST_SPEED_BEFORE_PAUSE,
			      &item_var);
	speed = item_var.u.last_speed.speed_before_pause;
	XDEBUG_TRACE1_1("the current speed is 0. last speed before pause is %d. making EOF/BOF decision according to that speed. ", speed);
    }
    else
    {
	XDEBUG_TRACE1_1("the current speed is %d",m_speed);
	speed = m_speed;
    }
	MS_ASSERT(speed != 0);
    /* fill in the header 0 bytes and EOF/BOF flag raised */
    if (speed > 0)
    {
	/*speed is positive - we reached EOF  */
	XDEBUG_TRACE1_0("speed is positive - we reached EOF");
	*is_eof = XTRUE;
	*is_bof = XFALSE;
    }
    else if(speed < 0)
    {
	/*the speed is negative - we reached BOF  */
	XDEBUG_TRACE1_0("speed is negative - we reached BOF");
	*is_eof = XFALSE;
	*is_bof = XTRUE;
    }

}


/*---------------------------------------------------------------------------*/
void PULL_HORIZONTAL_NETSRC_FILTER::HandleReadDoneEvent(
    _in_ MS_STATUS 	response_status,
    _in_ unsigned int 	rounded_size,
    _in_ XBOOL     	is_edge_of_file)

/*!<
  \Description: Analyzes the response from the network reader and posts a read-done
  \Parameters:
  \- p_response: Pointer to the response struct of the network reader
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDoneEvent");

    DEST_PULL_READ_DONE_INFO    read_done_info;
    MS_STATUS                   ms_status = response_status;
    XBOOL is_eof = XFALSE;
    XBOOL is_bof = XFALSE;
    XDEBUG_TRACE3_0("IN");
    
    /* initialize struct */
    memset(&read_done_info, 0, sizeof(read_done_info));
    if(is_edge_of_file == XTRUE)
    {
	FillEdgeInformation(&is_eof,&is_bof);
    }
    /* fill in the header with the needed values */
    FillDefaultHeader(&read_done_info.header,
		      rounded_size + m_pending_bytes_read,
		      is_eof,
		      is_bof);
   
    XDEBUG_TRACE1_1("send read done with header %s",
		    MSUTILS::HeaderToString(&read_done_info.header));
    /* notify dest that read was done */
    m_p_attached_dest->ReadDone(this,
				ms_status,
				&read_done_info);
    return;
}

/*---------------------------------------------------------------------------*/
void PULL_HORIZONTAL_NETSRC_FILTER::FillDefaultHeader(
    _out_ DEST_CONTENT_HEADER 	*p_header,
    unsigned int 	 	 actual_size,
    XBOOL 			 is_eof,
    XBOOL                        is_bof)
/*!<
  \Description: fill in the header with default values.
  \Parameters:
  \- p_header: Pointer to the DEST_CONTENT_HEADER to fill
  \- actual_size: number of bytes read, to fill in the header.
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
/*     XDEBUG_DEFINE_FUNC_INFO("FillDefaultHeader"); */

    /* initialize struct */
    memset(p_header, 0, sizeof(*p_header));

    /* fill in default values for all fields */
    p_header->packet_bytes_data = actual_size;
    p_header->p_src = m_pending_read_info.p_dest;

    /* @hack: needed to have a special status for case that the network object return less then requested */
    if(actual_size <= m_pending_read_info.max_bytes)
    {
	p_header->num_bytes = actual_size;
    }
    else
    {
	p_header->num_bytes = m_pending_read_info.max_bytes;
	/* updating the aux data if there the network object read more bytes then the num bytes */
	p_header->p_src_aux = m_pending_read_info.p_dest_aux;
	p_header->num_bytes_aux = actual_size - m_pending_read_info.max_bytes;
    }
    
    /* fill eof flag */
    p_header->is_end_of_file = is_eof;
    p_header->is_begin_of_file = is_bof;

    return;
}

/*---------------------------------------------------------------------------*/
void PULL_HORIZONTAL_NETSRC_FILTER::NetLayerCallback(NET_LAYER::NET_NFY_INFO *p_info)
/*!<
  \Description: Called by the reader on event completion
  \Parameters:
  \- p_response: Pointer to the response structure
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetLayerCallback");

    PULL_HORIZONTAL_NETSRC_FILTER  	*p_pull_netsrc = (PULL_HORIZONTAL_NETSRC_FILTER *) (p_info->p_user_data);
    FSM_DATA fsm_data;       
    
    fsm_data.p_net_layer_response = p_info;

    switch(p_info->tag)
    {
	case NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE:
	    XDEBUG_TRACE1_1("got open cb with status %s", MS_COMMON::StatusToString(p_info->ms_status));
	    /* send event to fsm */
	    p_pull_netsrc->Fsm(E_FSM_EVENT_OPEN_DONE, &fsm_data);
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE:
	    XDEBUG_TRACE1_2("got read response done cb with status %s & size of %d ", 			   
			    MS_COMMON::StatusToString(p_info->ms_status),p_info->actual_size);
	    /* send event to fsm */
	    p_pull_netsrc->Fsm(E_FSM_EVENT_READ_RESPONSE_DONE,&fsm_data);
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_RECV_DONE:
	    XDEBUG_TRACE1_1("got read done cb with status %s", 
			    MS_COMMON::StatusToString(p_info->ms_status));

	    /* send event to fsm */
	    p_pull_netsrc->Fsm(E_FSM_EVENT_READ_DONE,&fsm_data);
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE:
	    XDEBUG_TRACE1_1("got close cb with status %s", MS_COMMON::StatusToString(p_info->ms_status));
	    /* send event to fsm */
	    p_pull_netsrc->Fsm(E_FSM_EVENT_CLOSE_DONE, &fsm_data);
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_ERROR:
	    XDEBUG_TRACE1_1("got error cb with status %s", MS_COMMON::StatusToString(p_info->ms_status));
	    /* send event to fsm */
	    p_pull_netsrc->Fsm(E_FSM_EVENT_NETWORK_ERROR, &fsm_data);
	    break;
	case NET_LAYER::E_NET_NFY_TYPE_CANCEL_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_SEND_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_SET_OPT_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_INVALID:
	case NET_LAYER::E_NET_NFY_TYPE_LAST:
	    XDEBUG_WARN1_0("illeagl notification from reader");
	    break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
void PULL_HORIZONTAL_NETSRC_FILTER::HandleOpenNetworkConnectionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_NETWORK_CONNECTION job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_OPEN_NETWORK_CONNECTION
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenNetworkConnectionJob");

    PULL_HORIZONTAL_NETSRC_FILTER  *p_pull_netsrc =
	(PULL_HORIZONTAL_NETSRC_FILTER*)p_user_data;

    XDEBUG_TRACE3_0("IN \n");

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_NETWORK_CONNECTION);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_pull_netsrc->Fsm(E_FSM_EVENT_OPEN, NULL);
	    break;

	case E_JOB_OPERATION_UNDO:
	    p_pull_netsrc->Fsm(E_FSM_EVENT_CLOSE, NULL);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PULL_HORIZONTAL_NETSRC_FILTER::HandleSendSpeedCmdJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_SEND_SPEED_CMD job
  \Parameters:
  \- job_id : ID of the job - MS_JOB_ID_SEND_SPEED_CMD
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSendSpeedCmdJob");


    PULL_HORIZONTAL_NETSRC_FILTER *p_pull_netsrc = (PULL_HORIZONTAL_NETSRC_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_SEND_SPEED_CMD);

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
            p_pull_netsrc->SetSpeed();

	    p_pull_netsrc->m_p_item->JobDone(MS_JOB_ID_SEND_SPEED_CMD,
					     MS_STATUS_OK);
	    break;
        case E_JOB_OPERATION_UNDO:
            MS_ASSERT_ZERO("This job does not require undo");
            break;

        case E_JOB_OPERATION_INVALID:
        case E_JOB_OPERATION_LAST:
            MS_ASSERT_ZERO("Invalid type of operation");
            break;
    }
}


void PULL_HORIZONTAL_NETSRC_FILTER::HandleTemporarilyCloseNetworkConnectionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_TEMPORARILY_CLOSE_NETWORK_CONNECTION
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_TEMPORARILY_CLOSE_NETWORK_CONNECTION
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleTemporarilyCloseNetworkConnectionJob");

    MSCPP::PULL_HORIZONTAL_NETSRC_FILTER  *p_pull_netsrc = (MSCPP::PULL_HORIZONTAL_NETSRC_FILTER*)p_user_data;
    XDEBUG_TRACE3_0("IN \n");

    MS_ASSERT(job_id == MS_JOB_ID_TEMPORARILY_CLOSE_NETWORK_CONNECTION);
    
    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_pull_netsrc->Fsm(E_FSM_EVENT_TEMPORARY_CLOSE, NULL);
	    break;

	case E_JOB_OPERATION_UNDO:
	    p_pull_netsrc->Fsm(E_FSM_EVENT_TEMPORARY_OPEN, NULL);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}




XLONG PULL_HORIZONTAL_NETSRC_FILTER::GetSpeed()
{
    return m_speed;
}


XLONG PULL_HORIZONTAL_NETSRC_FILTER::SetSpeed()
{
    XDEBUG_DEFINE_FUNC_INFO("SetSpeed");

    DEST_CMD 		command;
    ITEM_VARIABLE       item_var_speed;
    XLONG               old_speed;
    XLONG               decoder_speed_to_set = 0;

    /* get old speed */
    old_speed = m_speed;
    
    /* get new speed */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_SPEED,
	&item_var_speed);
    /* keep new speed */
    m_speed = item_var_speed.u.speed.speed;
    XDEBUG_TRACE1_2("prev speed = %d, new speed = %d", old_speed, m_speed);

    /* we only set the decoder speed to 0 or 1000 for pause and resume,
       all other speeds are handled at the Server */
    
    if (old_speed == 0 || m_speed == 0) /*in case we need to change the decoder's speed */
    {
	if(old_speed == 0)
	{
	    MS_ASSERT(m_speed != 0);
	    /*set decoder's speed to 1000   */
	    decoder_speed_to_set = 1000;
	}
	else /*old_speed != 0  */
	{
	    MS_ASSERT(m_speed == 0);
	    /*set decoder's speed to 0   */
	    decoder_speed_to_set = 0;
	}
    
	/* build the command according to the current strategy */
	command.tag = E_DEST_CMD_SET_SPEED_TAG;
	command.data.set_speed_data.p_item = m_p_item;
	command.data.set_speed_data.speed = decoder_speed_to_set;
	command.data.set_speed_data.is_reverse_blocks = XFALSE;
	command.data.set_speed_data.is_key_frame = XFALSE;
	command.data.set_speed_data.display_slave_mode = false;
	m_p_attached_dest->Command(this,
				   &command);
    }
    
    return old_speed;
}

void MSCPP::PULL_HORIZONTAL_NETSRC_FILTER::SetItemNotifyNetResetCallback(ITEM_NFY_NET_RST_CB p_func)
{
    m_item_nfy_net_rst = p_func;
}

void ItemNetResetEmptyCallback(ITEM* p_this){
    XDEBUG_DEFINE_FUNC_INFO("ItemNetResetEmptyCallback");
    XDEBUG_WARN1_0("this callback needs to be set from item - this is an empty implementation");
}
    
/*---------------------------------------------------------------------------*/
MS_STATUS PULL_HORIZONTAL_NETSRC_FILTER::LoadConfiguration(void)
/*!<
  \Description: Loads global params from the configuration manager
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
/*     XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration"); */

    MS_STATUS ms_status = MS_STATUS_OK;


// XDEBUG_EXIT_POINT:
    return ms_status;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)


/*---------------------------------------------------------------------------*/
const char *PULL_HORIZONTAL_NETSRC_FILTER::NetSrcFsmEventToString(_in_ FSM_EVENT net_src_fsm_event)
/*!<
  \Description: returns a string representation of a FSM_EVENT
  \Parameters:
  \- net_src_fsm_event: a FSM_EVENT
  \Returns: a string matching the net_src_fsm_event
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetSrcFsmEventToString");

    switch(net_src_fsm_event)
    {
	case E_FSM_EVENT_INVALID:
	    return "E_FSM_EVENT_INVALID";
        case E_FSM_EVENT_OPEN:
            return "E_FSM_EVENT_OPEN";
        case E_FSM_EVENT_OPEN_DONE:
            return "E_FSM_EVENT_OPEN_DONE";
        case E_FSM_EVENT_CLOSE:
            return "E_FSM_EVENT_CLOSE";
        case E_FSM_EVENT_CLOSE_DONE:
            return "E_FSM_EVENT_CLOSE_DONE";
        case E_FSM_EVENT_READ:
            return "E_FSM_EVENT_READ";
        case E_FSM_EVENT_READ_DONE:
            return "E_FSM_EVENT_READ_DONE";
        case E_FSM_EVENT_NETWORK_ERROR:
            return "E_FSM_EVENT_NETWORK_ERROR";
	case E_FSM_EVENT_READ_RESPONSE_DONE:
	    return "E_FSM_EVENT_READ_RESPONSE_DONE";
        case E_FSM_EVENT_LAST:
            return "E_FSM_EVENT_LAST";
	case E_FSM_EVENT_TEMPORARY_CLOSE:
            return "E_FSM_EVENT_TEMPORARY_CLOSE";
        case E_FSM_EVENT_TEMPORARY_OPEN:
            return "E_FSM_EVENT_TEMPORARY_OPEN";

    }

    MS_ASSERT_ZERO("Invalid FSM_EVENT to print");
    return "Illegal FSM_EVENT";
}

/*---------------------------------------------------------------------------*/
const char *PULL_HORIZONTAL_NETSRC_FILTER::
NetSrcFsmStateToString(_in_ NET_SRC_STATE net_src_fsm_state)
/*!<
  \Description: returns a string representation of a NET_SRC_STATE
  \Parameters:
  \- net_src_fsm_state : a NET_SRC_STATE
  \Returns: a string matching the net_src_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("NetSrcFsmStateToString");

    switch(net_src_fsm_state)
    {
	case E_NET_SRC_STATE_INVALID:
	    return "E_NET_SRC_STATE_INVALID";
	case E_NET_SRC_STATE_CLOSED:
	    return "E_NET_SRC_STATE_CLOSED";
	case E_NET_SRC_STATE_OPENING_CLOSING:
	    return "E_NET_SRC_STATE_OPENING_CLOSING";
        case E_NET_SRC_STATE_IDLE:
            return "E_NET_SRC_STATE_IDLE";
        case E_NET_SRC_STATE_EOF:
            return "E_NET_SRC_STATE_EOF";
        case E_NET_SRC_STATE_WAITING_READ_DONE:
            return "E_NET_SRC_STATE_WAITING_READ_DONE";
	case E_NET_SRC_STATE_TRANSITIONING:
	    return "E_NET_SRC_STATE_TRANSITIONING";
	case E_NET_SRC_STATE_TEMPORARILY_CLOSED:
	    return "E_NET_SRC_STATE_TEMPORARILY_CLOSED";
	case E_NET_SRC_STATE_WAIT_READ_RESPONSE_DONE:
	    return "E_NET_SRC_STATE_WAIT_READ_RESPONSE_DONE";
        case E_NET_SRC_STATE_LAST:
            return "E_NET_SRC_STATE_LAST";
    }

    MS_ASSERT_ZERO("Invalid NET_SRC_STATE to print");
    return "Illegal NET_SRC_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
