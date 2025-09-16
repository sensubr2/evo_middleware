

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
#include "thread_pool.h"    
} // extern "C"

#include "memory_mgr.hpp"
#include "item.hpp"
#include "pull_netsrc.hpp"
#include "net_layer.hpp"
#include "http_net_layer.hpp"
#include "udp_net_layer.hpp"

#ifdef ENABLE_IPTV_VQE
#include "vqe_net_layer.hpp"
#endif /* ENABLE_IPTV_VQE */

#ifdef MS_STREAM_IMPORT_FUSION
#include "net_manager.hpp"
#endif
#include "ms_common.hpp"
#include "event_mgr.hpp"

#ifdef SYSTEM_TYPE_FUSION

#if defined (ENABLE_UDP_CLIENT) || defined (ENABLE_IPTV_LIVE)
/* MS wil use NCM to achieve the local
    interface address for multicat network connections.
    For more info refer to WP1801 */
#include "systemutil_tbx_net.h"
#include "ncm_types.h"
#include "ncm.h"
#include "ncm_interface.h"
#include "ncm_session.h"
#include "ms_mdm_registration.hpp"

#endif /* (ENABLE_UDP_CLIENT) || (ENABLE_IPTV_LIVE) */

#endif /* SYSTEM_TYPE_FUSION */

using namespace MSCPP;

/***************************************************************************** \
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PULL_NETSRC_FILE_ID, "PULL_NETSRC");

/* This union shall contain all types inheriting from NET_LAYER that this
   filter shall use. */
typedef union
{
    unsigned char http_network_reader[sizeof(HTTP_NET_LAYER)];
    unsigned char udp_network_reader[sizeof(UDP_NET_LAYER)];

#ifdef ENABLE_IPTV_VQE
    unsigned char vqe_network_reader[sizeof(VQE_NET_LAYER)];
#endif /* ENABLE_IPTV_VQE */

} NETSRC_MAX_NETWORK_READER_SIZE;

#define READ_TIMEOUT (750)
#define UDP_READ_TIMEOUT (10000)
#define SP_KEEPALIVE_TIMEOUT (750)
#define INITAIL_BUFFERING_THRESHOLD (1)
#define DEFAULT_JITTER_FOR_UDP (150)

#define NO_BYTES_READ  (0) 
#define MAX_DECIMAL_RANGE_STRING_LENGTH (21) /* 2^64 => 20 digits in decimal (including sign). The additional char is for the NULL character*/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Config file params */
XULONG PULL_NETSRC_FILTER::HttpConfigTimeout;
XULONG PULL_NETSRC_FILTER::AvDataConfigTimeout;
XBOOL  PULL_NETSRC_FILTER::EnableHighSocketConfigPriority;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS PULL_NETSRC_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PULL_NETSRC_FILTER::Init");
    MS_STATUS status = MS_STATUS_OK;

    /* load config file */
    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_NETWORK_CONNECTION,
				   E_MS_FILTER_TYPE_PULL_NET_SRC,
				   OpenNetworkConnectionJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION,
				  E_MS_FILTER_TYPE_PULL_NET_SRC,
				   OpenExistingNetworkConnectionJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SEND_INITIAL_SPEED_CMD,
                                  E_MS_FILTER_TYPE_PULL_NET_SRC,
				   SendSpeedCmdJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_CREATE_NETWORK_READER,
				   E_MS_FILTER_TYPE_PULL_NET_SRC,
				   CreateNetworkReaderJob);

    XDEBUG_TRACE3_0("init complete");

XDEBUG_EXIT_POINT:
    return status;
}

/*===========================================================================*/
void PULL_NETSRC_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS PULL_NETSRC_FILTER::DeclareMemory(int num_instances)
{
    MS_STATUS ms_status = MS_STATUS_OK;

    ms_status = MEMORY_MGR::DeclareNeededMemory(
    		            sizeof(NETSRC_MAX_NETWORK_READER_SIZE), num_instances);
    return ms_status;
}

/*===========================================================================*/
PULL_NETSRC_FILTER::PULL_NETSRC_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::Construct");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* init super classes */
    m_type = E_MS_FILTER_TYPE_PULL_NET_SRC;
    m_num_items = 0;
    m_p_attached_dest = (MS_DEST_PULL*)XNULL;
    m_p_item = p_item;
    m_handle_net_read_complete_helper = &PULL_NETSRC_FILTER::HandleNetworkReadCompleteHelper;
    m_handle_read_event_helper = &PULL_NETSRC_FILTER::HandleReadEventHelper;

    m_state = E_NET_SRC_STATE_IDLE;
    m_use_tag_header = XFALSE;
    m_send_http_get_per_read = XFALSE;
    m_p_network_reader = NULL;
    XI64Set(&m_base_offset, &ms_minus_one64);
    m_update_multicast_cb = 0;
    m_current_job_id = MS_JOB_ID_INVALID;
    m_current_job_operation = E_JOB_OPERATION_INVALID;
    m_should_ignore_timeout = false;
    m_last_net_error = MS_STATUS_OK;

    m_socket_set_cb 	     = NULL;
    m_p_set_socket_suer_data = NULL;
    m_cashed_socket_priority = NET_LAYER::SOCKET_PRIORITY_INVALID;

    m_read_quantom_size = 0x1;

    /*members for the retry after timeout feature */
    m_consider_timeout_as_ok = false;
    m_num_bytes_read_after_timeout = 0;
    m_cancel_next_retry = false;
    
    m_pending_read_info.p_dest = NULL;
    m_pending_read_info.num_bytes = 0;
    m_pending_read_info.max_bytes = 0;
    m_pending_read_info.max_bytes_aux = 0;
    m_pending_read_info.p_dest_aux = NULL;
    
    m_update_multicast_user_data = NULL;
    m_bind_address.is_ipv6 = XFALSE;      
    m_num_bytes_read_from_tag_header = 0;          

    m_p_network_reader_inplace = MEMORY_MGR::malloc(sizeof(NETSRC_MAX_NETWORK_READER_SIZE));

    m_UDPTimeout = UDP_READ_TIMEOUT;

    if (m_p_network_reader_inplace == XNULL)
    {
	MS_ASSERT_ZERO("Network Writer allocation failed.");
	return;
    }


    return;
}

/*===========================================================================*/
PULL_NETSRC_FILTER::~PULL_NETSRC_FILTER()
{
    if (m_p_network_reader_inplace != XNULL)
    {
	MEMORY_MGR::free(m_p_network_reader_inplace);
    }
    return;
}

/*===========================================================================*/
void PULL_NETSRC_FILTER::ShouldIgnoreTimeout(bool should_ignore)
{
    XDEBUG_DEFINE_FUNC_INFO("ShouldIgnoreTimeout");
    XDEBUG_WARN1_2("In, should_ignore = %d, while m_should_ignore_timeout = %d",
		   should_ignore,
		   m_should_ignore_timeout);


    if (should_ignore == m_should_ignore_timeout)
    {
	XDEBUG_WARN1_0("Asked to remain in the same state!!!!");
    }


    m_should_ignore_timeout = should_ignore;
    /* should also re set timeout*/

}


/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/

/*===========================================================================*/
void PULL_NETSRC_FILTER::AttachFilter(_in_ ITEM    *p_item,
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
void PULL_NETSRC_FILTER::DetachFilter(_in_ ITEM    *p_item,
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
MS_FILTER *PULL_NETSRC_FILTER::GetSource(_in_ ITEM  *p_item)
{
    return (MS_FILTER*)XNULL;
}

/*===========================================================================*/
MS_FILTER *PULL_NETSRC_FILTER::GetDest(ITEM  *p_item)
{
    return m_p_attached_dest->DestPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
	      (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {

	case E_CMD_TYPE_SOURCE:
	    Command(NULL,
		    &p_cmd->data.src_cmd);
	    break;

	case E_CMD_TYPE_DEST:
	    m_p_attached_dest->Command(this,
				       &p_cmd->data.dest_cmd);
	    break;
	case E_CMD_TYPE_INVALID:
	case E_CMD_TYPE_LAST:
	    MS_ASSERT_ZERO("unknown command type");
	    break;
    }
    return;
}


/*****************************************************************************\
  \SrcPull interface implementation
\*****************************************************************************/

/*===========================================================================*/
void PULL_NETSRC_FILTER::AttachDest(_in_ ITEM     	*p_item,
				    _in_ MS_DEST_PULL 	*p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;
    return;
}

/*===========================================================================*/
void PULL_NETSRC_FILTER::DetachDest(_in_ ITEM    *p_item)
{
    m_p_attached_dest = (MS_DEST_PULL*)XNULL;
    return;
}


/*===========================================================================*/
MS_FILTER *PULL_NETSRC_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*===========================================================================*/
void PULL_NETSRC_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
				 _in_ const SRC_CMD *command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");
    ITEM_VARIABLE        item_var;

    MS_ASSERT((command->tag >= E_SRC_CMD_UNDEF_TAG) &&
	      (command->tag <= E_SRC_CMD_LAST_TAG));

    switch (command->tag)
    {
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	    break;
        case E_SRC_CMD_SET_POSITION_TAG:
	    /* first, get the base-offset of the stream-data in NFF file, if not already got it */
	    if (XI64Negative(&m_base_offset))
	    {
		/* the defualt value for this var in item is 0, 
		   unless this is a NFF_FROM_HTTP conn-type and then this value is the offset of the stream-data within the NFF file */
		m_p_item->GetVariable(
		    E_ITEM_VAR_TYPE_NFF_STREAM_OFFSET,
		    &item_var);
	    
		XDEBUG_TRACE1_1("got from item var NFF-stream_offset=%s", XI64ToChar(&(item_var.u.nff_stream_offset.stream_offset)));
		XI64Set(&m_base_offset, &(item_var.u.nff_stream_offset.stream_offset));
	    }

            /* The received offset is in packets, and relative to SHREC start (the phisical file). 
	       we need to multiply it in packet-size - in order to receive bytes-offset, and then to convert 
	       the SHREC-offset to NFF-offset 
	       [NFF_Offset = SHREC_Offset + (-Vfile_start_offset + TOC_Size), while m_base_offset = (-Vfile_start_offset + TOC_Size)] */

            XI64Mul(&m_client_offset64,
                    &command->data.set_position_data.position,
                    &m_packet_size64);
	    
	    XI64Add(&m_client_offset64, &m_client_offset64, &m_base_offset);
            XDEBUG_TRACE1_2("Set position. m_client_offset64 = (0x%x, 0x%x)\n",
			    MSUTILS::XI64Hi(&m_client_offset64),
			    MSUTILS::XI64Low(&m_client_offset64));

	    break;
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	case E_SRC_CMD_LAST_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	    MS_ASSERT_ZERO("invalid command tag");
	    break;
		default:
	    XDEBUG_TRACE1_1("ignoring command (%d)." , command->tag);
	    break; 
    }
    return;
}

/*===========================================================================*/
void PULL_NETSRC_FILTER::QueryProp(_in_ MS_DEST_PULL       *p_caller,
				   _in_out_ SRC_PULL_QUERY *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullQueryProp");

    XDEBUG_TRACE3_3("IN p_src_pull= %#x, p_caller= %#x, query_tag= %d \n",
                    p_src_pull, p_caller, p_query->tag);

    MS_ASSERT((p_query->tag >= E_SRC_PULL_QUERY_TAG_INVALID) &&
	      (p_query->tag <= E_SRC_PULL_QUERY_TAG_LAST));

    switch (p_query->tag)
    {

        case E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE:
	    /* buffer pump can query in quantum size of m_read_quantom_size */
            p_query->data.quantum_data.num_bytes = m_read_quantom_size;
            XDEBUG_TRACE3_1("OUT p_query->quantum_data.num_bytes= %d \n",
                            p_query->data.quantum_data.num_bytes);
            break;

	case E_SRC_PULL_QUERY_TAG_ALIGNMENT:
	case E_SRC_PULL_QUERY_TAG_INVALID:
	case E_SRC_PULL_QUERY_TAG_LAST:
	    MS_ASSERT_ZERO("Invalid query tag");
	    break;
    }
    return;
}

/*===========================================================================*/
void PULL_NETSRC_FILTER::Read(_in_ MS_DEST_PULL     		*p_caller,
			      _in_ const SRC_PULL_READ_INFO 	*p_params)
{
    XDEBUG_DEFINE_FUNC_INFO("Read");
    FSM_DATA fsm_data;

    /* sanity test*/
    MS_ASSERT(m_p_network_reader != NULL);

    /* saving a copy of the src_pull_read_info for letter use */
    m_pending_read_info  = *p_params; 
    fsm_data.p_read_info = &m_pending_read_info;

    Fsm(E_FSM_EVENT_READ,
	&fsm_data);

    return;
}

/*===========================================================================*/
void PULL_NETSRC_FILTER::CancelRead(_in_ MSCPP::MS_DEST_PULL  *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::CancelRead");
    FSM_DATA fsm_data;

    XDEBUG_TRACE1_0("In");
    
    
    Fsm(E_FSM_EVENT_CANCEL_READ,
	&fsm_data);
    return;
}


/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::Fsm(_in_ FSM_EVENT        event,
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
    
    XDEBUG_TRACE2_3("this 0x%x Received event %s, at state %s",
		    this,
		    NetSrcFsmEventToString(event),
		    NetSrcFsmStateToString(m_state));
    
    /* sanity check */
    MS_ASSERT((event > E_FSM_EVENT_INVALID) &&
	      (event < E_FSM_EVENT_LAST));

    switch (event)
    { 
	case E_FSM_EVENT_NETWORK_RECV_HEADERS_COMPLETE:
	    HandleNetworkRecvHeadersComplete(p_data->p_reader_response);
	    break;
	case E_FSM_EVENT_NETWORK_READ_COMPLETE:
	    HandleNetworkReadComplete(p_data->p_reader_response);
	    break;
	case E_FSM_EVENT_READ:
	    HandleReadEvent(p_data->p_read_info);
	    break;
        case E_FSM_EVENT_CANCEL_READ:
            HandleCancelReadEvent();
            break;
 	case E_FSM_EVENT_NETWORK_ERROR:
	    HandleNetworkError(p_data->p_reader_response);
	    break;
        case E_FSM_EVENT_NETWORK_KEEP_ALIVE_TIMEOUT:
            HandleNetworkKeepAliveTimeout();
	    break;            
	case E_FSM_EVENT_INVALID:		
	case E_FSM_EVENT_LAST:
	    MS_ASSERT_ZERO("invalid event");
	    /*ignore*/
	    break;
    }
    
    return;
}

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::SetState(_in_ NET_SRC_STATE state)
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

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleReadEventHelper()
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::HandleReadEventHelper");
    XDEBUG_TRACE1_0("In");
}

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleReadEventHelper_KeepAlive()
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::HandleReadEventHelper_KeepAlive");
    XDEBUG_TRACE1_0("In");
    if (m_keep_alive_timer.IsSet() == XTRUE)
    {
	XDEBUG_TRACE1_0("Canceling timer");
	m_keep_alive_timer.Cancel();
    }
}


/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleReadEvent(_in_ const SRC_PULL_READ_INFO *p_params)
/*!<
  \Description: Executes the read requests - accessing the file system
  \Parameters:
  \- p_params : The paramaters passed witht he pre-read
  \Returns: Success or failure of the pre-read.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadEvent");
    
    
    switch(m_state)
    {
	case E_NET_SRC_STATE_IDLE:
	    if (m_use_tag_header == XTRUE )
	    {

		memset(&m_dest_content_header,0, sizeof(DEST_CONTENT_HEADER));
		
		
		m_dest_content_header.packet_bytes_data = m_pending_read_info.num_bytes;
		m_dest_content_header.p_src = m_pending_read_info.p_dest;

		m_dest_content_header.p_src_aux = m_pending_read_info.p_dest_aux;

		SetState(E_NET_SRC_STATE_WAITING_TAG_HEADER);
		
		/* reset the num bytes received from the tag header.
		   This will be used in case the tag header received partially
		   from the network, and we'll have to go to read the rest of it */
		m_num_bytes_read_from_tag_header = 0;
		ReadTagHeaderFromNetwork();		
	    }
	    else
	    {
		if (m_send_http_get_per_read == XFALSE)
		{
		    /* create defualt dest content header */
		    /* AKATZ dummy for now, need to add aux, and relative to response from net layer */
		    memset(&m_dest_content_header,0, sizeof(DEST_CONTENT_HEADER));

		    /* @hack DKIDRON: ignore aux for now */
		    m_pending_read_info.max_bytes_aux = 0;
		    m_pending_read_info.num_bytes = m_pending_read_info.max_bytes;
		    
		    m_dest_content_header.packet_bytes_data = m_pending_read_info.num_bytes;
		    m_dest_content_header.p_src = m_pending_read_info.p_dest;
		    m_dest_content_header.num_bytes = m_pending_read_info.num_bytes;
		    
		    SetState(E_NET_SRC_STATE_WAITING_READ_DONE);
		    ReadDataFromNetwork(NO_BYTES_READ);
		}
		else
		{
		    SetState(E_NET_SRC_STATE_WAITING_RANGE_RESPONSE);

		    /* Send HTTP GET request and recieve the response, before reading the data.
		       This is needed in order to ask a specific byte-range from the server - in each Read operation. */
		    SendAndRecvRangeRequestHeaders();
		}
	    }
	    
	    (this->*m_handle_read_event_helper)();
	    break;
	case E_NET_SRC_STATE_TAG_HEADER_HELD:
	case E_NET_SRC_STATE_RANGE_HEADER_HELD:

	    /* needed chunk is still bigger than the num_bytes in the read request (place in the buffer)
	       so we can't read it from the network. send empty response and wait 
	       to have enough place in the buffer */ 
	    if(DESTINATION_HEADER_GET_TOTAL_BYTES(m_dest_content_header) > p_params->num_bytes)
	    {
		SendEmptyReadDoneWithWaitingMoreSpace(DESTINATION_HEADER_GET_TOTAL_BYTES(m_dest_content_header)); 
	    }
	    else
	    {		
		/* if chunk is smaller or equal to the num bytes requested to read, 
		   then going to read the data from the network */
		SetState(E_NET_SRC_STATE_WAITING_READ_DONE);
		/* updating the read info before reading it from the network up to the 
		   chunk size defined in the TagHeader */
		m_pending_read_info.num_bytes = DESTINATION_HEADER_GET_TOTAL_BYTES(m_dest_content_header);
		/* going to perform the actual read from the network */
		ReadDataFromNetwork(NO_BYTES_READ);
	    }
	    break;	    	    
	case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE:
	    /* Cache the Read request. It will later be handled, once the we recieve 
	       the keep-alive response */
	    m_pending_read_info = *p_params;
	    SetState(E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ);
	    break;
	    
	case E_NET_SRC_STATE_WAITING_READ_DONE_AFTER_TIMEOUT:
        case E_NET_SRC_STATE_WAITING_READ_DONE:
        case E_NET_SRC_STATE_WAITING_TAG_HEADER:
        case E_NET_SRC_STATE_WAITING_RANGE_RESPONSE:
        case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ:
	case E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED:
	    XDEBUG_ERR1_1("Read event is unexpected in state %s", NetSrcFsmStateToString(m_state));
	    MS_ASSERT_ZERO("Read event is unexpected in this state");
            break;
        case E_NET_SRC_STATE_INVALID:
        case E_NET_SRC_STATE_LAST:
            MS_ASSERT_ZERO("invalid state");
            break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleCancelReadEvent(void)
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::HandleCancelReadEvent");
    switch(m_state)
    {
	case E_NET_SRC_STATE_WAITING_READ_DONE:
	case E_NET_SRC_STATE_WAITING_TAG_HEADER:
	case E_NET_SRC_STATE_WAITING_RANGE_RESPONSE:
	    /* sanity test*/
	    if (m_p_network_reader == NULL)
	    {
		MS_ASSERT_ZERO("m_p_network_reader == NULL");
		SendEmptyReadDone(MS_STATUS_OK);
	    }
	    else
	    {
#ifdef MS_STREAM_IMPORT_FUSION
		XDEBUG_TRACE1_0("ignoring CancelRead");
#else
		XDEBUG_TRACE1_0("Calling net_layer to cancel");		
	        m_p_network_reader->Cancel();
		
		/*in MOR IPTV if we are doing retries after timeout
		  we need to set this flag in order to stop retries  */
		if(m_consider_timeout_as_ok)
		{
		    m_cancel_next_retry = true;
		}
#endif
	    }
	    break;
	case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ:
	    SetState(E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE);
	    SendEmptyReadDone(MS_STATUS_OK);
	    break;
	case E_NET_SRC_STATE_WAITING_READ_DONE_AFTER_TIMEOUT:
	    m_cancel_next_retry = true;
	    break;
	case E_NET_SRC_STATE_IDLE:
	case E_NET_SRC_STATE_TAG_HEADER_HELD:
	case E_NET_SRC_STATE_RANGE_HEADER_HELD:
	case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE:
	case E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED:
	    MS_ASSERT_ZERO("CancelRead event is unexpected in this state");
	    break;
	case E_NET_SRC_STATE_INVALID:
	case E_NET_SRC_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
    return;
}



/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleNetworkReadCompleteHelper(void)
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::HandleNetworkReadCompleteHelper");
    XDEBUG_TRACE3_0("In");
}

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleNetworkReadCompleteHelper_KeepAlive()
{
    XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::HandleNetworkReadCompleteHelper_KeepAlive");
    XDEBUG_TRACE1_0("Setting timer");
    /* @tbd set timer here */
    m_keep_alive_timer.Set(3000);
}


/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleNetworkReadComplete(NET_LAYER::NET_NFY_INFO *p_response)
/*!<
  \Description: Analyzes the response from net layer and posts a read-done
  \Parameters:
  \- p_response: Pointer to the response struct of the net layer
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetworkReadComplete");

    DEST_PULL_READ_DONE_INFO    read_done_info;
    bool should_send_read_done = false;
    ITEM_EVENT item_event;
    memset(&item_event,0,sizeof(item_event));

    XDEBUG_TRACE1_1(" received read done event on state %s ",NetSrcFsmStateToString(m_state));

    switch(m_state)
    {
	case E_NET_SRC_STATE_IDLE:
	    MS_ASSERT_ZERO("ReadDone event is unexepected in state E_NET_SRC_STATE_IDLE");
	    break;
	case E_NET_SRC_STATE_WAITING_READ_DONE_AFTER_TIMEOUT:

	    MS_ASSERT(m_consider_timeout_as_ok == true);
	    
	    XDEBUG_TRACE1_2("status = %s actual_size = %d" ,
			    MS_COMMON::StatusToString(p_response->ms_status),
			    p_response->actual_size);		    
	    
	    
	    /* update the byte count in order to know if we crossed the threshold  */
	    m_num_bytes_read_after_timeout += p_response->actual_size;
	    /* if we  were asked to cancel the current read - return to Buffer pump  */
	    if(m_cancel_next_retry == true)
	    {
		XDEBUG_TRACE1_0("returning read done with OK status since this read request was canceled");		    
		should_send_read_done = true;
		p_response->ms_status = MS_STATUS_OK;
	    }
	    else if(p_response->ms_status == MS_STATUS_NETWORK_STREAMING_TIMEOUT ||
		    p_response->ms_status == MS_STATUS_OK)
	    {
		if(m_num_bytes_read_after_timeout >= INITAIL_BUFFERING_THRESHOLD )
		{
		    should_send_read_done = true;
		    /* raise event to item to signal that enough data was received after the timeout  */
		    item_event.type = E_ITEM_EVENT_TYPE_NETWORK_STARVATION_RECOVERD;
		    m_p_item->RaiseEvent(&item_event);
		}
		else
		{
		    /*
		      we need to read more  
		      @todo not sure that I update all the mebers correctly, any way without proper documentation it is hard to tell
		      but it seems like we need to pass this function the amount of bytes we alrady read.
		    */
		    ReadDataFromNetwork(m_num_bytes_read_after_timeout);
		}
	    }
	    else /* we received an error  */
	    {
		should_send_read_done = true;
	    }
	    
	    if(should_send_read_done)
	    {
		/* change the state  */
		m_cancel_next_retry = false;
		SetState(E_NET_SRC_STATE_IDLE);
		m_num_bytes_read_after_timeout = 0;
		/*update the DCH  */
		m_dest_content_header.packet_bytes_data = m_num_bytes_read_after_timeout;
		m_dest_content_header.num_bytes = m_num_bytes_read_after_timeout;
		/*send read done to the dest  */
		read_done_info.header = m_dest_content_header;		
		m_p_attached_dest->ReadDone(this,
					    p_response->ms_status, 
					    &read_done_info);
	    }
	    
	    break;
	case E_NET_SRC_STATE_WAITING_READ_DONE:
	    /* check if we are in the normal flow or we should consider timeouts in a different way  */
	    if((m_consider_timeout_as_ok == false) || 
	       (m_consider_timeout_as_ok == true && p_response->ms_status != MS_STATUS_NETWORK_STREAMING_TIMEOUT)) 
	    {
		/* here if chunk received completly from network, read cycle was completed, moving to idle */
		/* DKIDRON: even if chunk was not completely received, moving to idle, and returning ReadDone */
		SetState(E_NET_SRC_STATE_IDLE);
		
		if (m_use_tag_header == XFALSE )
		{
		    /* this flag is in use in MOR IPTV. if we were asked to cancel the read we set this flag to true
		       and we need to set it to false if the read returns with OK status*/
		    m_cancel_next_retry = false;
		    
		    XDEBUG_TRACE2_1("actual_size = %d" , p_response->actual_size);		    
		    m_dest_content_header.packet_bytes_data = p_response->actual_size;
		    m_dest_content_header.num_bytes = p_response->actual_size;
		    
		    if (m_send_http_get_per_read)
		    {
			/* should update the current offset, to be ready for the next bytes-range request */
			XI64 cur_size;
			XI64SetLong(&cur_size, 0, p_response->actual_size); 
			XI64Add(&m_client_offset64, &m_client_offset64, &cur_size);
			XDEBUG_TRACE1_1("m_client_offset64 updated to %s", XI64ToChar(&m_client_offset64));
		    }

		    /* Allign the read paramaters to the quantom size by filling the garbage after field */
		    if (m_read_quantom_size > 0x1 && 
			((p_response->actual_size % m_read_quantom_size) != 0))
		    {
			int t = m_read_quantom_size - (p_response->actual_size % m_read_quantom_size);
			if ((t+p_response->actual_size) > m_pending_read_info.max_bytes)
			{
			    m_dest_content_header.garbage_bytes_after = m_pending_read_info.max_bytes - p_response->actual_size;
			}
			else
			{
			    m_dest_content_header.garbage_bytes_after = t;
			}
			m_dest_content_header.num_bytes = m_dest_content_header.garbage_bytes_after + 
			    m_dest_content_header.packet_bytes_data;
		    }
		}

		if (p_response->actual_size > m_pending_read_info.max_bytes)
		{
		    m_dest_content_header.num_bytes = m_pending_read_info.max_bytes;		    
		    m_dest_content_header.num_bytes_aux = p_response->actual_size - m_pending_read_info.max_bytes;
		    m_dest_content_header.p_src = m_pending_read_info.p_dest;
		    m_dest_content_header.p_src_aux = m_pending_read_info.p_dest_aux;
		}
		else
		{
		    m_dest_content_header.num_bytes = p_response->actual_size;
		    m_dest_content_header.p_src = m_pending_read_info.p_dest;
		    m_dest_content_header.num_bytes_aux = 0x0;
		    m_dest_content_header.p_src_aux = 0x0;
		}

		/*  do we need to copy the m_dest_content_header or can give it as is to the dest */
		read_done_info.header = m_dest_content_header;		
		
		/*  for now in case of error just returning the error to the dest,
		    in the WP of error handeling, error case should be taken care */ 
		m_p_attached_dest->ReadDone(this,
					    p_response->ms_status, 
					    &read_done_info);		
		
		/* call the m_handle_net_read_complete_helper which will set the 
		   timer according to the filter's mode (keep-alive or not).
		   The filter will change to keep-alive in the job HandleOpenExistingNetworkConnectionJob.
		   Otherwise it will no set a timer */
		(this->*m_handle_net_read_complete_helper)();
	    }
	    else /* a time out has occured and we have a special treatment for receiving a timeout */
	    {
		/* if we got timeout and we want to cancel the current read */
		if(m_cancel_next_retry == true)
		{
		    SetState(E_NET_SRC_STATE_IDLE);
		    m_cancel_next_retry = false;
		    XDEBUG_TRACE1_0("got timeout from the netlayer, but the request was canceled - returning read done with OK status");		    
		    XDEBUG_TRACE1_1("actual_size = %d" , p_response->actual_size);		    
		    m_dest_content_header.packet_bytes_data = p_response->actual_size;
		    m_dest_content_header.num_bytes = p_response->actual_size;
		    
		    read_done_info.header = m_dest_content_header;		
		    
		    m_p_attached_dest->ReadDone(this,
						MS_STATUS_OK, 
						&read_done_info);		
		}
		else /* if timeout occured and timeouts are not considered as errors then we need to try to read again */
		{
		    SetState(E_NET_SRC_STATE_WAITING_READ_DONE_AFTER_TIMEOUT);
		    m_num_bytes_read_after_timeout = p_response->actual_size;
		    /* for now this is used only in udp so getting more thean 0 bytes and timeout is impossible  */
		    MS_ASSERT(m_num_bytes_read_after_timeout == 0);
		    /* raise event to item to signal timeout occured  */
		    item_event.type = E_ITEM_EVENT_TYPE_NETWORK_STARVATION;
		    m_p_item->RaiseEvent(&item_event);
		    /* issue read request to net layer  */
		    ReadDataFromNetwork(m_num_bytes_read_after_timeout);
		}
	    }
	    break;
	    
	case E_NET_SRC_STATE_WAITING_TAG_HEADER:
	    MS_ASSERT(p_response->actual_size <= sizeof(NET_TAG_HEADER))
	    m_num_bytes_read_from_tag_header += p_response->actual_size;
	    if (m_num_bytes_read_from_tag_header == sizeof(NET_TAG_HEADER) ) 
	    {
		
		/* converting the tag header from the net to our DestContentHeader member */		
		memset(&m_dest_content_header,0, sizeof(DEST_CONTENT_HEADER));		

		m_net_tag_header.ToDestContentHeader(&m_dest_content_header);	

		XDEBUG_TRACE1_2("-MS_NETWORK_CLIENT- xcon=0x%x - received net tag header %s",m_p_item->GetXconnection(),MSUTILS::HeaderToString(&m_dest_content_header));
		
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*  		m_net_tag_header.PrintTagHeader();   */
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

		/* next network stream chunk size is smaller or equal then the requested num_bytes,
		   so we can go read it from the network, otherwise we'll report readDone  with '0' bytes and wait to the next read request
		   which probably will be bigger */
		if (DESTINATION_HEADER_GET_TOTAL_BYTES(m_dest_content_header) == 0)
		{
		    SetState(E_NET_SRC_STATE_IDLE);
		        
		    memset(&read_done_info, 0, sizeof(read_done_info));    
		    XDEBUG_TRACE1_0("Send read done without reading content, as total bytes equals zero"); 
		    read_done_info.header = m_dest_content_header; 
		    m_p_attached_dest->ReadDone(this,
						MS_STATUS_OK,
						&read_done_info);
		        
		}
		else if (DESTINATION_HEADER_GET_TOTAL_BYTES(m_dest_content_header) <= m_pending_read_info.num_bytes)
{
		    m_pending_read_info.num_bytes = DESTINATION_HEADER_GET_TOTAL_BYTES(m_dest_content_header);

		    XDEBUG_TRACE1_0("Continue to read from net"); 

		    /* we can go read data from the network, changing state to E_NET_SRC_STATE_WAITING_READ_DONE */
		    SetState(E_NET_SRC_STATE_WAITING_READ_DONE);

		    /* going to perform the actual read from the network */
		    ReadDataFromNetwork(NO_BYTES_READ);
		}
		else 
		{
		    /* chunk size is biger then the requested num_bytes to read,
		       in this case retruning ReadDone with '0' bytes 
		       and waiting to the next read request (in hope to have chunk size <= num_bytes_to_read) */ 
		    XDEBUG_TRACE1_0("return read done with 0 bytes cache tag header"); 
		    SetState(E_NET_SRC_STATE_TAG_HEADER_HELD);
		    SendEmptyReadDoneWithWaitingMoreSpace(DESTINATION_HEADER_GET_TOTAL_BYTES(m_dest_content_header));		    
		}		
	    }
	    else if (m_num_bytes_read_from_tag_header == 0 ) 
	    {
		XDEBUG_TRACE1_0("WAITING TAG , but received NO DATA , return to caller" );
		SetState(E_NET_SRC_STATE_IDLE);
		SendEmptyReadDone(MS_STATUS_OK); 

	    }
	    else /* ((m_num_bytes_read_from_tag_header < sizeof(NET_TAG_HEADER) )) */
	    {  
		/* tag header wasn't read completely, going to read the rest of it from the network */
		/* staying in the same state */
		
		XDEBUG_TRACE1_1("WAITING TAG , but received (%d) partial data" , m_num_bytes_read_from_tag_header);
		ReadTagHeaderFromNetwork();		
	    }


	    break;
	    
	case E_NET_SRC_STATE_TAG_HEADER_HELD:
        case E_NET_SRC_STATE_WAITING_RANGE_RESPONSE:
        case E_NET_SRC_STATE_RANGE_HEADER_HELD:
        case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE:
        case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ:
	case E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED:
	    XDEBUG_ERR1_1("Read done event is unexpected in state %s", NetSrcFsmStateToString(m_state));
	    MS_ASSERT_ZERO("Read done event is unexpected in this state");

            break;
	case E_NET_SRC_STATE_INVALID:
	case E_NET_SRC_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");	    
	    break;

    }
    return;    
}

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleNetworkRecvHeadersComplete(NET_LAYER::NET_NFY_INFO *p_response)
/*!<
  \Description: Analyzes the response-header from net layer 
  \Parameters:
  \- p_response: Pointer to the response struct of the net layer
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetworkRecvHeadersComplete");

    NET_LAYER::NETWORK_HEADER 	 header;
    NET_LAYER::NETWORK_HEADER 	*p_header;
    NETWORK_PROTOCOL_VERSION	 ms_protocol_version;
    ITEM_VARIABLE                item_var;
    XDEBUG_TRACE1_1(" received recv-headers-done event on state %s ",NetSrcFsmStateToString(m_state));
    switch(m_state)
    {
	case E_NET_SRC_STATE_IDLE:
	    /* If we are in IDLE state - this is a response to an initial http-GET request, which is sent
	       while opening the network-connection (job). */
	    m_network_headers.Print();
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_PROTOCOL_VERSION;
	    p_header = m_network_headers.Find(&header);
	    if (p_header == XNULL)
	    {
		XDEBUG_TRACE1_0("didn't find version number in the response");
		ms_protocol_version =E_NETWORK_PROTOCOL_VERSION_BASIC;/* default value */
	    }
	    else
	    {
		XDEBUG_TRACE1_1("find version number in the response, version = %d",p_header->u.m_protocol_version);
		ms_protocol_version = p_header->u.m_protocol_version;
	    }
	    
	    if (ms_protocol_version >= E_NETWORK_PROTOCOL_USE_NET_TAG )
	    {
		XDEBUG_TRACE1_0("using tag headers");
		m_use_tag_header = XTRUE;
	    }

	    else
	    {
		XDEBUG_TRACE1_0("NOT using tag headers");
	    }
	    
	    item_var.type = E_ITEM_VAR_TYPE_MS_PROTOCOL_VERSION;
	    item_var.u.ms_protocol_version.ms_protocol_version = ms_protocol_version;
	    m_p_item->SetVariable(&item_var);
	    
	    /*reset the timeout value to AvDataTimeout, instead of HttpTimeout, since from now on - we are going to recv data
	      and not HTTP headers */
	    if (AvDataConfigTimeout != 0)
	    {
		m_p_network_reader->SetSendRecvTimeout(AvDataConfigTimeout);
		XDEBUG_WARN1_1("reset timeout to %d (AV-data config-timeout)",AvDataConfigTimeout);
	    }
	    else
	    {
		m_p_network_reader->SetSendRecvTimeout(-1);
		XDEBUG_WARN1_1("reset timeout to -1 (AV-data config-timeout is %d)",AvDataConfigTimeout);
	    }

	    m_current_job_id = MS_JOB_ID_INVALID;
	    m_current_job_operation = E_JOB_OPERATION_INVALID;
	    
	    m_p_item->JobDone(
		MS_JOB_ID_OPEN_NETWORK_CONNECTION,
		p_response->ms_status);
	    
	    break;

	case E_NET_SRC_STATE_WAITING_RANGE_RESPONSE:
	    /* In this state - this is a response for a http-GET request with a specific bytes-range,
	       which is sent per each "Read" call. 
	       The response include the actual size of data that the server is going to send */
	    m_network_headers.Print();
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_CONTENT_LENGTH;
	    p_header = m_network_headers.Find(&header);
	    XULONG actual_content_length;
	    if (p_header == XNULL)
	    {
		XDEBUG_TRACE1_0("didn't find content-length in the range-response");
		/* num_bytes will remain the requested num-bytes (not changing m_pending_read_info.num_bytes) */
		actual_content_length = m_pending_read_info.num_bytes;
	    }
	    else
	    {
		XDEBUG_TRACE1_1("found content-length in the response, length = %d",p_header->u.m_content_length);
		actual_content_length = p_header->u.m_content_length; 
	    }
	    
	    /* create defualt dest content header. packet_bytes_data will be updated after receiving the data. 
	       Note that num_bytes, num_bytes_aux, p_src, p_src_aux 
	       in dest_content_header are [apparently] ignored by BufferPump... */
	    memset(&m_dest_content_header,0, sizeof(DEST_CONTENT_HEADER));
	    
	    XI64 shrek_offset64, first_packet_offset64, offset_into_first_packet64;
	    /* calculate first packet number in the payload */
	    /* first_packet_number = int (client_SHREK_offset64 / packet_size),
	       while client_SHREK_offset64 = m_client_offset64 - m_base_offset */
	    XI64Sub(&shrek_offset64, &m_client_offset64, &m_base_offset);
	    XI64Div(&m_dest_content_header.first_packet_number,
		    &shrek_offset64, &m_packet_size64);
	    XDEBUG_TRACE1_1("m_client_offset64=%s", XI64ToChar(&m_client_offset64));
	    XDEBUG_TRACE1_1("shrek_offset64=%s", XI64ToChar(&shrek_offset64));
	    XDEBUG_TRACE1_1("m_dest_content_header.first_packet_number=%s", XI64ToChar(&m_dest_content_header.first_packet_number));
	    /* Calculate offset into first packet */
	    /* offset_into_first_packet =
	       client_offset64 - (first_packet_num * packet_size) */
	    XI64Mul(&first_packet_offset64, &m_dest_content_header.first_packet_number,
		    &m_packet_size64);
	    XI64Sub(&offset_into_first_packet64, &shrek_offset64, &first_packet_offset64);
	    m_dest_content_header.offset_into_first_packet = MSUTILS::XI64Low(&offset_into_first_packet64);
	    XDEBUG_TRACE1_1("m_dest_content_header.offset_into_first_packet=%d", m_dest_content_header.offset_into_first_packet);
	    
	    /*m_dest_content_header.packet_bytes_data = actual_content_length;*/
	    
	    /* continue reading the data */
	    if (actual_content_length <= m_pending_read_info.num_bytes)
	    {
		m_pending_read_info.num_bytes = actual_content_length; 
	    }
	    
	    XDEBUG_TRACE1_0("Continue to read from net, based on range-response"); 
	    
	    /*reset the timeout value to AvDataTimeout, instead of HttpTimeout, since from now on - we are going to recv data
	      and not HTTP headers */
	    m_p_network_reader->SetSendRecvTimeout(AvDataConfigTimeout);
	    XDEBUG_TRACE1_1("reset timeout to %d (AV-data config-timeout)",AvDataConfigTimeout);
	    
	    /* we can go read data from the network, changing state to E_NET_SRC_STATE_WAITING_READ_DONE */
	    SetState(E_NET_SRC_STATE_WAITING_READ_DONE);
	    
	    /* going to perform the actual read from the network */
	    ReadDataFromNetwork(NO_BYTES_READ);

	    break;

	case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE:
	case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ:
	    XDEBUG_TRACE1_1("response status = %s",  
			    MS_COMMON::StatusToString(p_response->ms_status));
	    m_network_headers.Print();

            header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_KEEP_ALIVE;
            p_header = m_network_headers.Find(&header);
            if (p_header != XNULL)
            {
                /*@tbd  At the current we don't check to content of the header, since it's
		  a proprietry hedaer with one meaning */
                XDEBUG_TRACE1_0("found ms keepe_alive in the response");
            }
            else
            {
                XDEBUG_WARN1_0("didn't find ms keepe_alive in the response");
            }

            /* Set the timeout value to the http timeout */
            m_p_network_reader->SetSendRecvTimeout(HttpConfigTimeout);

            if (m_state == E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ)
            {
                /* Set the state back to idle and triger Read() */
                SetState(E_NET_SRC_STATE_IDLE);
		if (m_keep_alive_timer.IsSet() == XTRUE)
		{
		    XDEBUG_TRACE1_0("Timer cancled");
		    m_keep_alive_timer.Cancel();
		}
                this->Read(NULL, &m_pending_read_info);
            }
            else
            {
                SetState(E_NET_SRC_STATE_IDLE);
                m_keep_alive_timer.Set(3000);
                XDEBUG_TRACE1_0("Timer is set");
            }

	    break;
	case E_NET_SRC_STATE_WAITING_READ_DONE_AFTER_TIMEOUT: /* this is unexpected since this state is curently used in IPTV only, and there are no headers there  */
        case E_NET_SRC_STATE_WAITING_READ_DONE:
        case E_NET_SRC_STATE_WAITING_TAG_HEADER:
        case E_NET_SRC_STATE_TAG_HEADER_HELD:
        case E_NET_SRC_STATE_RANGE_HEADER_HELD:
	case E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED:
            XDEBUG_ERR1_1("RecvHeadersDone event is unexpected in state %s", NetSrcFsmStateToString(m_state));
            MS_ASSERT_ZERO("RecvHeadersDone event is unexpected in this state");
            break;
        case E_NET_SRC_STATE_INVALID:
        case E_NET_SRC_STATE_LAST:
            MS_ASSERT_ZERO("invalid state");
            break;

    }
    return;
}

void PULL_NETSRC_FILTER::HandleNetworkError(NET_LAYER::NET_NFY_INFO *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetworkError");

    uint32_t        current_job_id;
    JOB_OPERATION   current_job_operation;
    MS_STATUS status = MS_STATUS_OK;

#ifdef MS_STREAM_IMPORT_FUSION
    NET_MANAGER *p_net_mgr;
#endif
    XDEBUG_TRACE1_2("received error event on state %s with status %s",
		    NetSrcFsmStateToString(m_state),
		    MS_COMMON::StatusToString(p_response->ms_status));


    if (m_current_job_id != MS_JOB_ID_INVALID)
    {
        /* Copy job_id/operation to local vars, in order to clean the member-vars BEFORE calling JobDone/Undone */
        current_job_id = m_current_job_id;
        current_job_operation = m_current_job_operation;
        m_current_job_id = MS_JOB_ID_INVALID;
        m_current_job_operation = E_JOB_OPERATION_INVALID;

        if (current_job_id == MS_JOB_ID_OPEN_NETWORK_CONNECTION)
        {
	    MS_ASSERT(p_response->ms_status != MS_STATUS_OK);
            /* report JobDone / JobUndone with error status */
            if (current_job_operation == E_JOB_OPERATION_DO)
            {
                XDEBUG_TRACE1_1("Calling ITEM_JobDone with error %s", MS_COMMON::StatusToString(p_response->ms_status));
                m_p_item->JobDone(current_job_id,
			     p_response->ms_status);
            }
            else if (current_job_operation == E_JOB_OPERATION_UNDO)
            {
                XDEBUG_TRACE1_0("Calling ITEM_JobUnDone");
                m_p_item->JobUndone(current_job_id);
            }
	    else
	    {
		/* just to suppress MISRA.IF.NO_ELSE warning */
	    }
        }
        else if (current_job_id == MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION)
        {

#ifdef MS_STREAM_IMPORT_FUSION
            /* report JobDone / JobUndone with error status */
            if (current_job_operation == E_JOB_OPERATION_DO)
            {
                /* The job is not operating on the network - the error is not expected */
                MS_ASSERT_ZERO("unexpected");
            }
            else if (current_job_operation == E_JOB_OPERATION_UNDO)
            {
                MS_ASSERT(m_state == E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE);
                SetState(E_NET_SRC_STATE_IDLE);

                /* Use net_manager to reduce the referance-count of the http-net-layer object (and finally to close it internally) */
                p_net_mgr = MSCPP::NET_MANAGER::GetInstance();
                MS_ASSERT(p_net_mgr != XNULL);

                m_p_network_reader->SetSendRecvTimeout(HttpConfigTimeout);

                p_net_mgr->ReleaseNetLayerReference(m_p_item->GetXconnection());


                m_p_network_reader = NULL;

                XDEBUG_TRACE1_0("released the reader's referance");
		
                if (m_keep_alive_timer.IsSet() == XTRUE)
                {
                    m_keep_alive_timer.Cancel();
                }

                m_keep_alive_timer.~TIMER();

                XDEBUG_TRACE1_0("Calling ITEM_JobUnDone");
                m_p_item->JobUndone(current_job_id);
            }
	    else
	    {
		/* just to suppress MISRA.IF.NO_ELSE warning */
	    }

#endif
        }
	else
	{
	    /* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
	    MS_ASSERT_ZERO("Job unknown");
	}
    }
    else
    {
        switch(m_state)
        {
            case E_NET_SRC_STATE_WAITING_READ_DONE:
            case E_NET_SRC_STATE_WAITING_TAG_HEADER:
            case E_NET_SRC_STATE_WAITING_RANGE_RESPONSE:
            case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ:
	    case E_NET_SRC_STATE_WAITING_READ_DONE_AFTER_TIMEOUT:
                if (p_response->ms_status == MS_STATUS_OPERATION_CANCELED)
                {
                    /* If the operation was canceled, then override the status to MS_STATUS_OK */
                    status = MS_STATUS_OK;
                }
                else
                {
                    /* otherwise, use the original response status */
                    status = p_response->ms_status;
                }

                /* Error occurred while handling read request from source-filter, so returning the error to the source-filter */
                SetState(E_NET_SRC_STATE_IDLE);

                XDEBUG_TRACE1_1("Returning network error %s to source filter", MS_COMMON::StatusToString(p_response->ms_status));

                /* cancel the keep-alive timer */
                if (m_keep_alive_timer.IsSet() == XTRUE)
                {
                    XDEBUG_TRACE1_0("Canceling keep-alive timer");
                    m_keep_alive_timer.Cancel();
                }

                if (m_state == E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ)
                {
                    m_p_network_reader->SetSendRecvTimeout(HttpConfigTimeout);
                }
                SendEmptyReadDone(status);
                break;

            case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE:
                /* Ignore the error. It will be caught and reported during the next Read() operation */
                SetState(E_NET_SRC_STATE_IDLE);
                m_p_network_reader->SetSendRecvTimeout(HttpConfigTimeout);

                XDEBUG_TRACE1_0("Got error in state E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE, ignoring");
                break;

            case E_NET_SRC_STATE_IDLE:
            case E_NET_SRC_STATE_TAG_HEADER_HELD:
            case E_NET_SRC_STATE_RANGE_HEADER_HELD:
	    case E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED:
                XDEBUG_ERR1_1("Network error event is unexpected in state %s", NetSrcFsmStateToString(m_state));
                MS_ASSERT_ZERO("Network error event is unexpected in this state");

            case E_NET_SRC_STATE_INVALID:
            case E_NET_SRC_STATE_LAST:
                MS_ASSERT_ZERO("invalid state");
                break;
        }
    }

}

/*---------------------------------------------------------------------------*/




/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleNetworkKeepAliveTimeout(void)
{
   XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::HandleNetworkKeepAliveTimeout");
   NET_LAYER::NETWORK_HEADER 	 header;

   XDEBUG_TRACE1_0("In");
    switch(m_state)
    {
	case E_NET_SRC_STATE_IDLE:
	    SetState(E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE);
	    m_network_headers.Clear();
    
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST;
	    m_network_headers.Insert(&header);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_KEEP_ALIVE;
	    header.u.m_keep_alive = XTRUE;
	    m_network_headers.Insert(&header);

	    /* Set the timeout value to the default timeout */
	    m_p_network_reader->SetSendRecvTimeout(SP_KEEPALIVE_TIMEOUT);

	    m_p_network_reader->SendAndRecv(&(m_network_headers));
	    break;

        case E_NET_SRC_STATE_WAITING_RANGE_RESPONSE:
        case E_NET_SRC_STATE_WAITING_READ_DONE:
        case E_NET_SRC_STATE_WAITING_TAG_HEADER:
        case E_NET_SRC_STATE_TAG_HEADER_HELD:
        case E_NET_SRC_STATE_RANGE_HEADER_HELD:
        case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE:
        case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ:
	case E_NET_SRC_STATE_WAITING_READ_DONE_AFTER_TIMEOUT: /* this is unexpected since this state is curently used in IPTV only, and there is no keep alive there  */
	case E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED:
	    XDEBUG_ERR1_1("KeepAliveTimeout event is unexpected in state %s", NetSrcFsmStateToString(m_state));
	    MS_ASSERT_ZERO("KeepAliveTimeout event is unexpected in this state");
            break;
        case E_NET_SRC_STATE_INVALID:
        case E_NET_SRC_STATE_LAST:
            MS_ASSERT_ZERO("invalid state");
            break;

    }  
   return;
}


/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::ReadDataFromNetwork(unsigned int i_num_bytes_read)
{
   XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::ReadDataFromNetwork");

    /* @todo define the size of this array in a variable */
    NET_LAYER::NETWORK_CHUNK    network_chunk;
 
    if (E_NET_SRC_STATE_WAITING_READ_DONE != m_state)
    {
	XDEBUG_TRACE1_5("IN p_dest= %#x p_dest_aux= %#x num_bytes=%d, "
		    "max_bytes=%d, max_byte_aux=%d",
                    m_pending_read_info.p_dest,
		    m_pending_read_info.p_dest_aux,
		    m_pending_read_info.num_bytes,
		    m_pending_read_info.max_bytes,
		    m_pending_read_info.max_bytes_aux);
    }

    m_network_chunks.Clear();

   /*here if  chunk was partial read form the network, 
      updating the next chunk to read (decreasing the num of byte we already read),
      and going to read it from the network */
    m_pending_read_info.num_bytes -= i_num_bytes_read;
    /* update the read info before sending the read request to the network object */
    
    /* checking if the current chunk_size is is small enough in order to get into the p_dest 
       (without needing the aux buff)*/
    if((m_pending_read_info.num_bytes) <= (m_pending_read_info.max_bytes - i_num_bytes_read))
    {    
	m_pending_read_info.max_bytes  = m_pending_read_info.num_bytes;
	m_pending_read_info.p_dest    += i_num_bytes_read;
	network_chunk.m_p_buff 	       = m_pending_read_info.p_dest;
	network_chunk.m_buff_length      = m_pending_read_info.max_bytes;

	m_network_chunks.Insert(&network_chunk);
	XDEBUG_TRACE1_1("Read From Net only src , no need for aux . about to read %d bytes " ,
			m_pending_read_info.num_bytes );
    }
    else
    {   
	/* the current chunk size doesn't have enough space in the p_dest buff */
	/* check if there is space in the p_buff at all */
	if((m_pending_read_info.max_bytes > i_num_bytes_read) )
	{
	    m_pending_read_info.max_bytes -= i_num_bytes_read;
	    m_pending_read_info.p_dest    += i_num_bytes_read;
	    
	    /* no need to update the p_dest aux as there was space in the p_dest, 
	       so it says that we didn't write to there at all yet */
	    m_pending_read_info.max_bytes_aux = m_pending_read_info.num_bytes - m_pending_read_info.max_bytes;			
	    network_chunk.m_p_buff = m_pending_read_info.p_dest;
	    network_chunk.m_buff_length = m_pending_read_info.max_bytes;
	    m_network_chunks.Insert(&network_chunk);

	    network_chunk.m_p_buff      = m_pending_read_info.p_dest_aux;
	    network_chunk.m_buff_length = m_pending_read_info.num_bytes - m_pending_read_info.max_bytes;
	    m_network_chunks.Insert(&network_chunk);
	    XDEBUG_TRACE1_3("Read From Net 2 chunks (with aux) . about to read %d bytes, max=%d, aux=%d" ,
			    m_pending_read_info.num_bytes, m_pending_read_info.max_bytes, m_pending_read_info.max_bytes_aux );
	}		    		    
	else 	/* there is no space in p_dest at all, so read everything to the p_dest_aux */
	{
	    /* Zerowing the max_bytes and p_dest inorder to mark to the 
	       ReadDataFromNetwork function that the first pointer shouldn't be sent to teh NET */
	    m_pending_read_info.max_bytes_aux = m_pending_read_info.num_bytes;
			/* increasing the value of the aux pointer by the num bytes we read in the aux buffer part in the last iteration */ 
	    m_pending_read_info.p_dest_aux    += (i_num_bytes_read - m_pending_read_info.max_bytes);

	    m_pending_read_info.max_bytes = 0;
	    m_pending_read_info.p_dest    = 0;
	    
	    network_chunk.m_p_buff      = m_pending_read_info.p_dest_aux;
	    network_chunk.m_buff_length = m_pending_read_info.num_bytes - m_pending_read_info.max_bytes;
	    m_network_chunks.Insert(&network_chunk);
	    XDEBUG_TRACE1_3("Read From Net only aux. about to read %d bytes, max=%d, aux=%d" ,
			    m_pending_read_info.num_bytes, m_pending_read_info.max_bytes, m_pending_read_info.max_bytes_aux );
	}
	
    }
    m_p_network_reader->Recv(&m_network_chunks);
    
    return;
    

}
/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::ReadTagHeaderFromNetwork()
{
    XDEBUG_DEFINE_FUNC_INFO("ReadTagHeaderFromNetwork");
    
    NET_LAYER::NETWORK_CHUNK    network_chunk;
    
    MS_ASSERT((sizeof(NET_TAG_HEADER) - m_num_bytes_read_from_tag_header) > 0);    
    
    network_chunk.m_p_buff = reinterpret_cast<char*>(&m_net_tag_header) + m_num_bytes_read_from_tag_header; 
    network_chunk.m_buff_length =   sizeof(NET_TAG_HEADER) - m_num_bytes_read_from_tag_header;

    XDEBUG_TRACE1_2("going to read the tag header from the network. p_buff=%x, length=%d",
		    network_chunk.m_p_buff,
		    network_chunk.m_buff_length);
    
    m_network_chunks.Clear();
    m_network_chunks.Insert(&network_chunk);
    
    m_p_network_reader->Recv(&m_network_chunks);

    return;
}

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::SendAndRecvRangeRequestHeaders()
{
    XDEBUG_DEFINE_FUNC_INFO("SendAndRecvRangeRequestHeaders");

    NET_LAYER::NETWORK_HEADER 	 header;

    m_network_headers.Clear();
    
    header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST;
    m_network_headers.Insert(&header);

    header.m_type = NET_LAYER::E_NETWORK_HEADER_CONNECTION_TYPE;
    header.u.m_connection_type = E_CONNECTION_TYPE_DATA_CHANNEL; /* data connection */
    m_network_headers.Insert(&header);
    
    header.m_type = NET_LAYER::E_NETWORK_HEADER_RANGE;
    XI64 from_offset, to_offset;
    char  from_offset_str[MAX_DECIMAL_RANGE_STRING_LENGTH];
    char  to_offset_str[MAX_DECIMAL_RANGE_STRING_LENGTH];
    /* the to-offset is the from-offset + num-bytes requested from dest.
       Coping to local var, since MSUTILS_XI64ToDecimalStr changing the _in_ parameter as well...*/
    XI64Set(&from_offset, &m_client_offset64); 
    XI64SetLong(&to_offset, 0, m_pending_read_info.num_bytes -1);
    XI64Add(&to_offset, &to_offset, &m_client_offset64);

    memset(from_offset_str, 0, MAX_DECIMAL_RANGE_STRING_LENGTH);
    memset(to_offset_str, 0, MAX_DECIMAL_RANGE_STRING_LENGTH);
    MSUTILS::XI64ToDecimalStr(from_offset_str,
			     &from_offset,
			     MAX_DECIMAL_RANGE_STRING_LENGTH);
    MSUTILS::XI64ToDecimalStr(to_offset_str,
			     &to_offset,
			     MAX_DECIMAL_RANGE_STRING_LENGTH);
    snprintf(header.u.m_range, 
	     MAX_RANGE_HEADER_STRING_LENGTH, 
	     "bytes=%s-%s", 
	     from_offset_str, 
	     to_offset_str);
    XDEBUG_TRACE1_1("m_pending_read_info.num_bytes = %d", m_pending_read_info.num_bytes);
    XDEBUG_TRACE1_1("Sending range request: %s", header.u.m_range);
    m_network_headers.Insert(&header);

    /* timeout for http-response in milli */
    m_p_network_reader->SetSendRecvTimeout(HttpConfigTimeout);

    m_p_network_reader->SendAndRecv(&(m_network_headers));
}

/*---------------------------------------------------------------------------*/

void PULL_NETSRC_FILTER::SendEmptyReadDone(_in_ MS_STATUS status)
{
	    
    XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::SendEmptyReadDone");

    DEST_PULL_READ_DONE_INFO    read_done_info;
    
    memset(&read_done_info, 0, sizeof(read_done_info));		    
    ClearDestContentHeaderDataInfo(); 
    XDEBUG_TRACE1_0("Send empty read done"); 
    read_done_info.header = m_dest_content_header; 
    m_p_attached_dest->ReadDone(this,
				status,
				&read_done_info);
}
void PULL_NETSRC_FILTER::ClearDestContentHeaderDataInfo()
{
    m_dest_content_header.garbage_bytes_before = 0 ; 
    m_dest_content_header.first_packet_number = ms_zero64; 
    m_dest_content_header.first_packet_time_stamp = ms_zero64; 
    m_dest_content_header.offset_into_first_packet =0; 
    m_dest_content_header.packet_bytes_data =0; 
    m_dest_content_header.last_packet_time_stamp =ms_zero64 ; 
    m_dest_content_header.garbage_bytes_after =0 ; 
    m_dest_content_header.p_src = NULL; 
    m_dest_content_header.num_bytes = 0; 
    m_dest_content_header.p_src_aux = NULL;
    m_dest_content_header.num_bytes_aux = 0;
    /*
    m_dest_content_header.is_begin_of_reverse_block = XFALSE ; 
    m_dest_content_header.is_end_of_reverse_block = XFALSE; 
    m_dest_content_header.is_begin_of_key_frame = XFALSE; 
    m_dest_content_header.is_end_of_key_frame = XFALSE;  
    m_dest_content_header.is_dvb_i_frame = XFALSE; 
    m_dest_content_header.i_frame_id =0; 
    m_dest_content_header.is_additional_space_required = XFALSE;     */ 
}
/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::SendEmptyReadDoneWithWaitingMoreSpace(XULONG num_bytes_required)
{
	    
    XDEBUG_DEFINE_FUNC_INFO("PULL_NETSRC_FILTER::SendEmptyReadDoneWithWaitingMoreSpace");

    DEST_PULL_READ_DONE_INFO    read_done_info;
    memset(&read_done_info, 0, sizeof(read_done_info));		    
    
    read_done_info.header.space_required_info.total_num_bytes_required = num_bytes_required;
    read_done_info.header.space_required_info.is_additional_space_required = XTRUE; 
    XDEBUG_TRACE1_1("Send empty read done as no space in buffer total_num_bytes_required=%d",num_bytes_required);
    m_p_attached_dest->ReadDone(this,
				MS_STATUS_OK,
				&read_done_info);
}


/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::NetworkReaderCallback(NET_LAYER::NET_NFY_INFO *p_info)
/*!<
  \Description: Called by the net layer on event completion
  \Parameters:
  \- p_response: Pointer to the response structure
  \Returns: None
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetworkReaderCallback");

    PULL_NETSRC_FILTER  	*p_pull_netsrc = (PULL_NETSRC_FILTER *) (p_info->p_user_data);
    FSM_DATA 		 	 fsm_data;       
    ITEM_VARIABLE        	 item_var_cm;
    ITEM_VARIABLE        	 item_var;
    NET_LAYER::NET_SET_OPT_ENTRY  set_opt_entry;
    NET_LAYER::NETWORK_HEADER 	 header;

    switch(p_info->tag)
    {
	case NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE:
	    XDEBUG_TRACE1_2("-MS_NETWORK_CLIENT- xcon=0x%x - net_layer open done cb with status %s",p_pull_netsrc->m_p_item->GetXconnection(),MS_COMMON::StatusToString(p_info->ms_status));
	    XERR_GO(p_info->ms_status == MS_STATUS_OK);		
	    
	    /* we can handle a cashed set socket priority request only after OPEN_DONE as only in that pointc the socket is created */
	    if(p_pull_netsrc->m_cashed_socket_priority != NET_LAYER::SOCKET_PRIORITY_INVALID)
	    {
		XDEBUG_TRACE1_0("handling a cashed socket priority request");
		memset(&set_opt_entry,0,sizeof(set_opt_entry));
		
		set_opt_entry.type  = NET_LAYER::E_NET_SET_OPT_TYPE_SOCKET_PRIORITY;
		set_opt_entry.value = (void*)p_pull_netsrc->m_cashed_socket_priority; 
		
		p_pull_netsrc->m_p_network_reader->SetOpt(&set_opt_entry,1);	
	    }

#ifdef ENABLE_IPTV_LIVE
	    p_pull_netsrc->SaveRccSetting();
#endif /* ENABLE_IPTV_LIVE */

	    p_pull_netsrc->m_network_headers.Clear();

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST;
 	    p_pull_netsrc->m_network_headers.Insert(&header);

	    /* get network cm id */
	    memset(&item_var,0,sizeof(item_var));
	    p_pull_netsrc->m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_CM_CONNECTION,
		&item_var_cm);
  

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_CM_CONNECTION;
	    header.u.m_cm_connection = item_var_cm.u.cm_connection.cm_connection;
 	    p_pull_netsrc->m_network_headers.Insert(&header);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_CONNECTION_TYPE;
	    header.u.m_connection_type = E_CONNECTION_TYPE_DATA_CHANNEL; /* data connection */
 	    p_pull_netsrc->m_network_headers.Insert(&header);
	    
	    /* get network connection type */
	    memset(&item_var,0,sizeof(item_var));
	    p_pull_netsrc->m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_MS_PROTOCOL_VERSION,
		&item_var);
	    
	    XDEBUG_TRACE3_1("got from item var protocol version of %d", item_var.u.ms_protocol_version.ms_protocol_version);
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_PROTOCOL_VERSION;
	    header.u.m_protocol_version = item_var.u.ms_protocol_version.ms_protocol_version;
 	    p_pull_netsrc->m_network_headers.Insert(&header);
	    /* get the http_callback_identifier */
	    memset(&item_var,0,sizeof(item_var));
	    (p_pull_netsrc->m_p_item)->GetVariable(E_ITEM_VAR_TYPE_HTTP_CALLBACK_IDENTIFIER,
						   &item_var);
	    
	    XDEBUG_TRACE1_1("got from item var http callback identifier of %d", item_var.u.http_callback_identifier.value);
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER;
	    header.u.m_http_callback_identifier = item_var.u.http_callback_identifier.value;
 	    p_pull_netsrc->m_network_headers.Insert(&header);
	    /*send the request  */
	    p_pull_netsrc->m_p_network_reader->Send(&(p_pull_netsrc->m_network_headers));
	    break;
	case NET_LAYER::E_NET_NFY_TYPE_RECV_DONE:
	    XDEBUG_TRACE1_1("got read done cb with status %s", MS_COMMON::StatusToString(p_info->ms_status)); 

	if (p_info->ms_status == MS_STATUS_NETWORK_TIMED_OUT)
	    {
		p_info->ms_status = MS_STATUS_NETWORK_STREAMING_TIMEOUT;
	    }    
	if (p_info->ms_status == MS_STATUS_NETWORK_STREAMING_TIMEOUT) 
	    {
		if (p_pull_netsrc->m_should_ignore_timeout)
		{
		    XDEBUG_WARN1_0("got timeout while ignoring, don't report it");
		    p_info->ms_status = MS_STATUS_OK;
		}
	    }
	    
	    /*if we dont consider timeout as error then we do not wnt to jump to the exit point  */
	    if (p_pull_netsrc->m_consider_timeout_as_ok )
	    {
		if((p_info->ms_status != MS_STATUS_OK) && (p_info->ms_status != MS_STATUS_NETWORK_STREAMING_TIMEOUT)) 
		{
                    XDEBUG_WARN1_0("ms_status != MS_STATUS_OK calling MS_GOTO_EXIT_POINT");
                    /* jump to exit on error */
                    MS_GOTO_EXIT_POINT;
                }

	    }
	    else
	    {
		if(p_info->ms_status != MS_STATUS_OK) 
		{
                    XDEBUG_WARN1_0("ms_status != MS_STATUS_OK calling MS_GOTO_EXIT_POINT");
                    /* jump to exit on error */
                    MS_GOTO_EXIT_POINT;
                }

	    }
	    
	    fsm_data.p_reader_response = p_info;
	    p_pull_netsrc->Fsm(E_FSM_EVENT_NETWORK_READ_COMPLETE,&fsm_data);

	    /* even if m_consider_timeout_as_ok is true and the status is timeout - now (after the original status already passed to the FSM) 
	       change it to status ok, so that it will not be considered as error in the exit-point */
	    p_info->ms_status = MS_STATUS_OK;
	    break;
	case NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE:
	    XDEBUG_TRACE1_2("-MS_NETWORK_CLIENT- xcon=0x%x - got close net_layer cb with status %s",p_pull_netsrc->m_p_item->GetXconnection(),MS_COMMON::StatusToString(p_info->ms_status));

	    if (p_pull_netsrc->m_state == E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED)
	    {
		MS_ASSERT(p_pull_netsrc->m_last_net_error != MS_STATUS_OK);
		XDEBUG_TRACE1_1("reporting the cached error %s", MS_COMMON::StatusToString(p_pull_netsrc->m_last_net_error));		
		p_info->ms_status = p_pull_netsrc->m_last_net_error;
		p_pull_netsrc->m_last_net_error = MS_STATUS_OK;
		p_pull_netsrc->SetState(E_NET_SRC_STATE_IDLE);
		XERR_GO(p_info->ms_status == MS_STATUS_OK);
	    }
	    else
	    {
		XERR_GO(p_info->ms_status == MS_STATUS_OK);
		p_pull_netsrc->m_current_job_id = MS_JOB_ID_INVALID;
		p_pull_netsrc->m_current_job_operation = E_JOB_OPERATION_INVALID;
		p_pull_netsrc->m_p_item->JobUndone(MS_JOB_ID_OPEN_NETWORK_CONNECTION);
	    }
	    break;
	case NET_LAYER::E_NET_NFY_TYPE_ERROR:
        XDEBUG_TRACE1_2("-MS_NETWORK_CLIENT- xcon=0x%x - got error cb with status %s", p_pull_netsrc->m_p_item->GetXconnection(),MS_COMMON::StatusToString(p_info->ms_status));
	    XERR_GO(p_info->ms_status == MS_STATUS_OK);
            break;

	case NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE:
	    XDEBUG_TRACE1_1("got write request done cb with status %s", MS_COMMON::StatusToString(p_info->ms_status)); 
            XERR_GO(p_info->ms_status == MS_STATUS_OK);

	    p_pull_netsrc->m_p_network_reader->Recv(&p_pull_netsrc->m_network_headers);
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE:
	    XDEBUG_TRACE1_2("got read response done cb with status %s & size of %d ", 
			    MS_COMMON::StatusToString(p_info->ms_status),p_info->actual_size);
            if (MS_STATUS_NETWORK_PARTIAL == p_info->ms_status)
            {
                /* set the partial(http 206) to ok(http 200)*/
                XDEBUG_TRACE1_0("overriding MS_STATUS_NETWORK_PARTIAL to MS_STATUS_OK");
                p_info->ms_status = MS_STATUS_OK;
            }

	    /* even on timeout - don't retry, since timeout was set to a configurable value (HttpTimeout) which is relatively high */
	    if (p_info->ms_status == MS_STATUS_NETWORK_TIMED_OUT) 
	    {
		if (p_pull_netsrc->m_should_ignore_timeout)
		{
		    XDEBUG_WARN1_0("got timeout while ignoring, don't report it");
		    p_info->ms_status = MS_STATUS_OK;
		}
		else
		{
		    p_info->ms_status = MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT;
		}
	    }

	    if (p_info->ms_status != MS_STATUS_OK)
	    {
		if (p_pull_netsrc->m_state == E_NET_SRC_STATE_IDLE)
		{
		    /* If we are in IDLE state - this is a response to an initial http-GET request, which is sent
		       while opening the network-connection (job). */
		    /* need to close the connection before reporting the error */
		    p_pull_netsrc->m_last_net_error = p_info->ms_status;
		    p_info->ms_status = MS_STATUS_OK;
		    p_pull_netsrc->SetState(E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED);
		    XDEBUG_TRACE1_0("caching the error and closing the reader");
		    p_pull_netsrc->m_p_network_reader->Close();
		}
		else
		{
		    /* jump to end */
		    XERR_GO(p_info->ms_status == MS_STATUS_OK);
		}
	    }
	    else
	    {
		fsm_data.p_reader_response = p_info;
		p_pull_netsrc->Fsm(E_FSM_EVENT_NETWORK_RECV_HEADERS_COMPLETE,&fsm_data);
	    }
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_SET_OPT_DONE:
	    XDEBUG_TRACE1_1("got set_opt response done cb with status %s", MS_COMMON::StatusToString(p_info->ms_status));
	    if (p_pull_netsrc->m_update_multicast_cb != 0)
	    {
		/* updating multicast addresses completed. inform caller */
		MULTICAST_JOB_COMPLETE tmp_cb = p_pull_netsrc->m_update_multicast_cb;
		p_pull_netsrc->m_update_multicast_cb = 0;
		XDEBUG_TRACE1_0("updating multicast addresses is completed");
		tmp_cb(p_pull_netsrc->m_update_multicast_user_data, p_info->ms_status);
	    }

	    /* the m_socket_set_cb should be not NULL only when the last SetOpt operation was for socket priority */
	    if(p_pull_netsrc->m_socket_set_cb != NULL )
	    {
		PULL_NETSRC_SOCKET_SET_CB      temp_cb = p_pull_netsrc->m_socket_set_cb;

		/* signal that the operation is done*/
		p_pull_netsrc->m_socket_set_cb = NULL;
		
		temp_cb(p_info->ms_status,
			p_pull_netsrc->m_p_set_socket_suer_data);
		
	    }

	    break;
	case NET_LAYER::E_NET_NFY_TYPE_CANCEL_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_SEND_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_INVALID:
	case NET_LAYER::E_NET_NFY_TYPE_LAST:
	    XDEBUG_WARN1_0("illeagl notification from nreader");
	    break;
    }

XDEBUG_EXIT_POINT:
    if (MS_STATUS_OK != p_info->ms_status)
    {
        fsm_data.p_reader_response = p_info;
        p_pull_netsrc->Fsm(E_FSM_EVENT_NETWORK_ERROR, &fsm_data);
    }
}


/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::OpenNetworkConnectionJob(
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
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OpenNetworkConnectionJob");
    PULL_NETSRC_FILTER  *p_pull_netsrc = (PULL_NETSRC_FILTER*)p_user_data;

    XDEBUG_TRACE3_0("IN \n");
    p_pull_netsrc->HandleOpenNetworkConnectionJob(job_id, operation);
}





/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::CreateNetworkReaderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_CREATE_NETWORK_READER job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_CREATE_NETWORK_READER
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateNetworkReaderJob");
    PULL_NETSRC_FILTER  *p_pull_netsrc = (PULL_NETSRC_FILTER*)p_user_data;

    XDEBUG_TRACE3_0("IN \n");
    p_pull_netsrc->HandleCreateNetworkReaderJob(job_id, operation);
}




/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::OpenExistingNetworkConnectionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OpenExistingNetworkConnectionJob");

    PULL_NETSRC_FILTER  *p_pull_netsrc = (PULL_NETSRC_FILTER*)p_user_data;
    XDEBUG_TRACE2_0("In");
    p_pull_netsrc->HandleOpenExistingNetworkConnectionJob(job_id, operation);
}

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::SendSpeedCmdJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_SEND_INITIAL_SPEED_CMD job
  \Parameters:
  \- job_id : ID of the job - MS_JOB_ID_SEND_INITIAL_SPEED_CMD
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendSpeedCmdJob");
   
    PULL_NETSRC_FILTER *p_pull_netsrc = (PULL_NETSRC_FILTER*)p_user_data;
    XDEBUG_TRACE2_0("In");
    p_pull_netsrc->HandleSendSpeedCmdJob(job_id, operation);
}


/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::KeepAliveTimerCallback (_in_ TIMER_EVENT event,
						 _in_ void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("KeepAliveTimerCallback");
    FSM_DATA fsm_data;
    PULL_NETSRC_FILTER *p_this = (PULL_NETSRC_FILTER*)p_timer_owner;
    XDEBUG_TRACE1_1("In, p_this = %p", p_this);

    if (event == E_TIMER_EVENT_TICKED)
    {
	p_this->Fsm(E_FSM_EVENT_NETWORK_KEEP_ALIVE_TIMEOUT,
	    &fsm_data);
    }
}


/*---------------------------------------------------------------------------*/
MS_STATUS PULL_NETSRC_FILTER::LoadConfiguration(void)
/*!<
  \Description: Loads global params from the configuration manager
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status = MS_STATUS_OK;

    /* Load HttpTimeout */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("HttpTimeout",
						 &HttpConfigTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("HttpTimeout=%d",
		    HttpConfigTimeout);

    /* Load AvDataTimeout */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("AvDataTimeout",
						 &AvDataConfigTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("AvDataTimeout=%d",
		    AvDataConfigTimeout);

    ms_status = CONFIG_MGR_GetValueBool("EnableHighSocketPriority",
					&EnableHighSocketConfigPriority);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    XDEBUG_TRACE1_1("EnableHighSocketPriority = %s", (EnableHighSocketConfigPriority == XTRUE)?"XTRUE\0":"XFALSE\0");    
    
XDEBUG_EXIT_POINT:
    return ms_status;
}


#ifdef SYSTEM_TYPE_FUSION

#if defined (ENABLE_UDP_CLIENT) || defined (ENABLE_IPTV_LIVE)

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleQueryLocalInterface()
/*!<
  \Description: Handles the MS_JOB_ID_QUERY_LOCAL_INTERFACE job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleQueryLocalInterface");
    XDEBUG_TRACE1_0("In");

    /* call to another component - switch to thread pool context */
    THREAD_POOL_SwitchToThread(thread_pool_ctx_QueryLocalInterface,
			       E_THREAD_POOL_TYPE_NETWORK,
			       this,
			       (void*)NULL,
			       0,
			       this->PullNetSrcOperationToString(
				   E_PULL_NETSRC_OPERATION_QUERY_LOCAL_INTERFACE));
}

void PULL_NETSRC_FILTER::thread_pool_ctx_QueryLocalInterface(THREAD_POOL_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("thread_pool_ctx_QueryLocalInterface");

    MS_STATUS ms_status = MS_STATUS_OK;
    PULL_NETSRC_FILTER *p_pull_netsrc = NULL;    
    ITEM_VARIABLE item_var;

    XDEBUG_TRACE1_0("In");

    /* Sanity checks */
    MS_ASSERT(data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);

    /*get registration info  */
    p_pull_netsrc = (PULL_NETSRC_FILTER*)data.nfy_requested_data.p_user_data;

    p_pull_netsrc->m_p_item->GetVariable(E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE,
					 &item_var);
    if (E_NETWORK_LAYER_TYPE_UDP == item_var.u.network_layer_type.network_layer_type)
    {
	ms_status = GetUDPMulticastBindAddressFromNCM(
	    p_pull_netsrc->m_p_item->GetXconnection(),
	    p_pull_netsrc->m_bind_address.ip);   
    }
    
    /*notify the filter that the library was configured and pass status */
    EVENTMGR::CallNfyFunc(event_mgr_ctx_QueryLocalInterfaceCallback,
                          p_pull_netsrc,
                          (void*)&ms_status,
                          sizeof(ms_status));
}

void PULL_NETSRC_FILTER::event_mgr_ctx_QueryLocalInterfaceCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("event_mgr_ctx_QueryLocalInterfaceCallback");
    PULL_NETSRC_FILTER 	*p_pull_netsrc = NULL;
    MS_STATUS 		 ms_status     = MS_STATUS_OK;
    ITEM_VARIABLE        item_var_layer_type;
    XDEBUG_TRACE1_0("IN");

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    p_pull_netsrc = (PULL_NETSRC_FILTER*)nfy_data.data.nfy_requested_data.p_user_data;

    p_pull_netsrc->m_p_item->GetVariable(E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE, &item_var_layer_type);
    if (E_NETWORK_LAYER_TYPE_UDP == item_var_layer_type.u.network_layer_type.network_layer_type)
    {
	ms_status = *(MS_STATUS*)(nfy_data.data.nfy_requested_data.p_arg);
	if(ms_status == MS_STATUS_OK)
	{
	    ITEM_VARIABLE        item_var;
	    item_var.type = E_ITEM_VAR_TYPE_UDP_BIND_ADDRESS;
	    item_var.u.udp_info.bind_address = &(p_pull_netsrc->m_bind_address);	
	    p_pull_netsrc->m_p_item->SetVariable(&item_var);
	}
    }

    /*notify job done */
    p_pull_netsrc->m_p_item->JobDone(
        (uint32_t)MS_JOB_ID_QUERY_LOCAL_INTERFACE,
        ms_status);
}


void PULL_NETSRC_FILTER::NCMSessionListener(
    _in_ NCM_SESSION_Handle_t sHandle,
    _in_ NCM_SESSION_Event_t *sEvents,
    _in_ void *sUserContext)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NCMSessionListener");
    XDEBUG_TRACE2_0("In");
    /* Do nothing */
}
 

MS_STATUS PULL_NETSRC_FILTER::GetUDPMulticastBindAddressFromNCM(
    _in_ MCM_MEDIACONN_HANDLE h_media_connection,
    _out_ char                *interface_address)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetUDPMulticastBindAddressFromNCM");
    NCM_SESSION_Handle_t ncm_handle = NCM_SESSION_ILLEGAL_HANDLE;
    /* NCM network interface wrapper. Contains the interface name */
    NCM_Interface_t ncm_interface;
    NCM_IF_Address_t ncm_interface_address;
    SYSTEM_STATUS  status;
    MS_STATUS ms_status = MS_STATUS_OK;
    NCM_DHCPFlags_t     ncm_dhcp_options = (NCM_DHCPFlags_t)(NCM_DHCP_GATEWAY|NCM_DHCP_DNS);
    NCM_AddressString_t ncm_gateway, ncm_dns[2];

    XDEBUG_TRACE1_1("In, h_media_connection=%d", h_media_connection);

    /* Create an NCM session. Using the session handle one my
       query NCM regarding the tcp/ip stack status */
    status = NCM_SESSION_CreateSession(&ncm_handle, NCMSessionListener, (void*)h_media_connection);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ms_status = MS_STATUS_ERROR;
        ncm_handle = NCM_SESSION_ILLEGAL_HANDLE; /* Creating session failed, therefore the handle is invalid*/
        XDEBUG_WARN1_1("Failed to create NCM session. h_media_connection=%d", h_media_connection);
    }
    XERR_GO(ms_status == MS_STATUS_OK);
    
    status = NCM_IF_GetDefaultLANInterface (ncm_handle, &ncm_interface);   
    
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_WARN1_1("Failed to get LAN interface name. h_media_connection=%d", h_media_connection);
    }
    XERR_GO(ms_status == MS_STATUS_OK);

    memset(&ncm_dhcp_options, 0, sizeof(ncm_dhcp_options));
    memset(&ncm_interface_address, 0, sizeof(ncm_interface_address));
    memset(ncm_gateway, 0, sizeof(ncm_gateway));
    memset(ncm_dns, 0, sizeof(ncm_dns));
    status = NCM_IF_DHCP_GetLease(ncm_handle, 
				  ncm_interface.name, 
				  &ncm_dhcp_options,
				  &ncm_interface_address, 
				  ncm_gateway, 
				  ncm_dns);
    if ( status != NCM_STATUS_OK)
    {
	ms_status = MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR;
        XDEBUG_WARN1_1("Failed to get DHCP lease on the interface %s",ncm_interface.name);
    }
    else
    {
        XDEBUG_TRACE1_1("Getting DHCP lease on the interface %s has succeeded.",ncm_interface.name);
    }
    XERR_GO(ms_status == MS_STATUS_OK);    
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_WARN1_1("Failed to get LAN interface addresses. h_media_connection=%d", h_media_connection);
    }
    XERR_GO(ms_status == MS_STATUS_OK);

    status = SYSTEMUTIL_TBX_NET_Init();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_WARN1_1("Failed to init tbx library. h_media_connection=%d", h_media_connection);
    }
    XERR_GO(ms_status == MS_STATUS_OK);
    status = SYSTEMUTIL_TBX_NET_IPAddressToString(&ncm_interface_address.address, (uint8_t *)interface_address, IP4_ADDR_LEN);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_WARN1_1("Failed convert IP address to string. h_media_connection=%d", h_media_connection);
    }
    XERR_GO(ms_status == MS_STATUS_OK);

    status = SYSTEMUTIL_TBX_NET_Term();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_WARN1_1("Failed to term tbx library. h_media_connection=%d", h_media_connection);
    }
    XERR_GO(ms_status == MS_STATUS_OK);
    /* Clean exit */
XDEBUG_EXIT_POINT:
    if (ncm_handle != NCM_SESSION_ILLEGAL_HANDLE)
    {
	/* Close the session within NCM */
	NCM_SESSION_DestroySession(ncm_handle);
    }
    return ms_status;
}

#endif /* (ENABLE_UDP_CLIENT) || (ENABLE_IPTV_LIVE) */


#endif /* SYSTEM_TYPE_FUSION */

/*----------------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::SetSocketPriority(PULL_NETSRC_SOCKET_SET_CB           	 socket_set_cb,
					   NET_LAYER::SOCKET_PRIORITY   	 socket_priority,
					   void  				*p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("SetSocketPriority");
    
    NET_LAYER::NET_SET_OPT_ENTRY  set_opt_entry;
    NET_LAYER::SOCKET_PRIORITY    tmp_socket_priority;

    XDEBUG_TRACE1_3("user_data=0x%X, cb=0x%X, priority=%d",
		    p_user_data,
		    socket_set_cb,
		    socket_priority);

    /* verify that we didn;t get an invalid socket priority */
    MS_ASSERT(socket_priority != NET_LAYER::SOCKET_PRIORITY_INVALID);

    /* enambel high socket priority only if config file enables */
    if(EnableHighSocketConfigPriority == XTRUE)
    {
	tmp_socket_priority = socket_priority; 
    }
    else
    {
	tmp_socket_priority = NET_LAYER::SOCKET_PRIORITY_DEFAULT;	
    }    

    /* if the network object was not yet created, we'll cash the socket priority and will set it later */
    if(m_p_network_reader == NULL)
    {
	XDEBUG_TRACE1_0("got request to set the socket priority when the network object is not yet constructed, cashing the request");
	
	if(socket_set_cb != NULL )
	{			
	    /* having valid value in this member signals that there is a cashed socket priority request */ 
	    m_cashed_socket_priority = tmp_socket_priority;
	    /* signals that CB already was sent */
	    m_socket_set_cb 	     = NULL;	    
	    
	    /* not holding the called, sent the CB now */
	    socket_set_cb(MS_STATUS_OK,
			  p_user_data);	    
	}	
    }
    else
    {
	m_socket_set_cb 	 = socket_set_cb;
	m_p_set_socket_suer_data = p_user_data;
	/* signalling that we already handle the socket priority request and there is no a cashed request */
	m_cashed_socket_priority = NET_LAYER::SOCKET_PRIORITY_INVALID;	    
	
	memset(&set_opt_entry,0,sizeof(set_opt_entry));
	    
	set_opt_entry.type 	= NET_LAYER::E_NET_SET_OPT_TYPE_SOCKET_PRIORITY;
	set_opt_entry.value = (void*)tmp_socket_priority; 
	
	m_p_network_reader->SetOpt(&set_opt_entry,1);	

    }
    
    return;
}

const char* PULL_NETSRC_FILTER::PullNetSrcOperationToString(PULL_NETSRC_OPERATION operation)
{
    XDEBUG_DEFINE_FUNC_INFO("PullNetSrcOperationToString");

    switch(operation)
    {
        case E_PULL_NETSRC_OPERATION_INVALID:
            return "E_PULL_NETSRC_OPERATION_INVALID";
	case E_PULL_NETSRC_OPERATION_QUERY_LOCAL_INTERFACE:
            return "E_PULL_NETSRC_OPERATION_QUERY_LOCAL_INTERFACE";
        case E_PULL_NETSRC_OPERATION_LAST:
            return "E_PULL_NETSRC_OPERATION_LAST";
    }
    MS_ASSERT_ZERO("op name unknown");
    return "INVALID PULL_NETSRC OPERATION";
}


void PULL_NETSRC_FILTER::UpdateMulticastAddrs(_in_ void*                    user_data,
					      _in_ MULTICAST_JOB_COMPLETE   callback)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateMulticastAddrs");
    ITEM_VARIABLE        item_var_network_layer_type;
#ifdef ENABLE_UDP_CLIENT
    NET_LAYER::NET_SET_OPT_ENTRY   set_opt_entry;
    ITEM_VARIABLE        item_var_multicast_request;
#endif
    MS_STATUS   ms_status = MS_STATUS_OK;
    
    
    XDEBUG_TRACE3_0("IN");

    /* Updating multicast is allowed only after halting buffering,
       hence - only IDLE state is valid */
    MS_XERR_AB(m_state == E_NET_SRC_STATE_IDLE);

    m_update_multicast_cb = 0;

    /* get network connection type */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE,
			  &item_var_network_layer_type);

    /* assert if the connection type is not UDP */
    MS_XERR_AB(item_var_network_layer_type.u.network_layer_type.network_layer_type == E_NETWORK_LAYER_TYPE_UDP);

#ifdef ENABLE_UDP_CLIENT
    /* get multicast request's pointer from item */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MULTICAST_REQUEST,
			  &item_var_multicast_request);

    MS_XERR_AB((item_var_multicast_request.u.multicast_request.p_data != NULL) &&
	      (item_var_multicast_request.u.multicast_request.p_data->action != MS_MULTICAST_ACTION_INVALID));

    set_opt_entry.type = NET_LAYER::E_NET_SET_OPT_TYPE_MULTICAST_ADDRS;
    set_opt_entry.value = (void*)item_var_multicast_request.u.multicast_request.p_data; /* pointer to static multicast request */

    /* save the callback */
    m_update_multicast_cb = callback;
    m_update_multicast_user_data = user_data;

    /* call net_layer to set opt asynchronously */
    m_p_network_reader->SetOpt(&set_opt_entry, 1);
#endif

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	if (callback != 0)
	{
	    callback(user_data,
		     ms_status);
	}
    }
}




void MSCPP::PULL_NETSRC_FILTER::DoNotConsiderTimeoutAsError()
{
    XDEBUG_DEFINE_FUNC_INFO("DoNotConsiderTimeoutAsError");
    XDEBUG_TRACE1_0("Setting m_consider_timeout_as_ok");
    m_consider_timeout_as_ok = true;
}

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleOpenNetworkConnectionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_NETWORK_CONNECTION job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_OPEN_NETWORK_CONNECTION
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpenNetworkConnectionJob");
    
    XDEBUG_TRACE3_0("IN \n");


    MS_ASSERT(job_id == MS_JOB_ID_OPEN_NETWORK_CONNECTION);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    m_current_job_id = MS_JOB_ID_OPEN_NETWORK_CONNECTION;
	    m_current_job_operation = E_JOB_OPERATION_DO;

            /* Use the net layer to open the connection */
	    XDEBUG_TRACE1_0("opening the reader");
	    m_p_network_reader->Open();
	    	    break;

	case E_JOB_OPERATION_UNDO:
	    /* @todo in case we hit the assert, the filter should if one the state and if still read(ing -
	      call cancel read and switch to state waiting read done &closing
	      then when read done come, call close */
	    if (m_state != E_NET_SRC_STATE_IDLE)
	    {
		XDEBUG_WARN1_1("Closing connection while not in IDLE state! "
			       "Moving from state %s to IDLE", 
			       NetSrcFsmStateToString(m_state));
	    }

	    SetState(E_NET_SRC_STATE_IDLE);

	    m_current_job_id = MS_JOB_ID_OPEN_NETWORK_CONNECTION;
	    m_current_job_operation = E_JOB_OPERATION_UNDO;

            /* Use the net layer to close the connection */
	    XDEBUG_TRACE1_0("closing the reader");
	    m_p_network_reader->Close();
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleCreateNetworkReaderJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_CREATE_NETWORK_READER job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_CREATE_NETWORK_READER
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCreateNetworkReaderJob");

    const char          *p_url = (char *)XNULL;
    ITEM_VARIABLE        item_variable;
    ITEM_VARIABLE        item_var_network_layer_type;
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("IN \n");

    MS_ASSERT(job_id == MS_JOB_ID_CREATE_NETWORK_READER);

    memset (&item_variable, 0, sizeof(item_variable));
	m_current_job_id = MS_JOB_ID_CREATE_NETWORK_READER;
	m_current_job_operation = operation;

    switch (operation)
    {
	case E_JOB_OPERATION_DO:

	    /* construct the correct son */

	    /* get network connection type */
	    m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE,
		&item_var_network_layer_type);
	    switch(item_var_network_layer_type.u.network_layer_type.network_layer_type)
	    {
		case E_NETWORK_LAYER_TYPE_HTTP:
		     /* get url name */
 	    	    m_p_item->GetVariable(
			E_ITEM_VAR_TYPE_SOURCE_PATH,
			&item_variable);
	    	    p_url = item_variable.u.source_path.p_path;

	    	    /* construct HTTP network net layer */
		    m_p_network_reader = 
			new(m_p_network_reader_inplace) 
			HTTP_NET_LAYER(p_url,
				       NetworkReaderCallback,
				       (void*)this,
						this);
		    /* timeout for http-response in milli */
		    m_p_network_reader->SetSendRecvTimeout(HttpConfigTimeout);

		    XDEBUG_TRACE1_1("created the http reader, current-timeout=%d",HttpConfigTimeout);
		    break;
		case E_NETWORK_LAYER_TYPE_UDP:
			ms_status = CreateNetLayer_Udp();
		    break;
		case E_NETWORK_LAYER_TYPE_VQE:
			ms_status = CreateNetLayer_Vqe();
		    break;
		default:
		    MS_ASSERT_ZERO("Network layer type undefined");
		    ms_status = MS_STATUS_ERROR;
		    break;
	    }

	    if (ms_status == MS_STATUS_OK)
	    {
		m_read_quantom_size = m_p_network_reader->GetQuantumSize();
		XDEBUG_TRACE1_1("Created the reader, quantom size is %d", m_read_quantom_size);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("Failed to create the network reader");
	    }
	    m_p_item->JobDone(MS_JOB_ID_CREATE_NETWORK_READER,
			      ms_status);
	    

	    break;

	case E_JOB_OPERATION_UNDO:
	    /* Destruct the netwrok reader object */

	    MS_ASSERT(m_state == E_NET_SRC_STATE_IDLE);
	    MS_ASSERT(m_p_network_reader != XNULL);
	    m_p_network_reader->~NET_LAYER();
	    m_p_network_reader = NULL;
	    m_p_item->JobUndone(MS_JOB_ID_CREATE_NETWORK_READER);

	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


MS_STATUS PULL_NETSRC_FILTER::CreateNetLayer_Vqe()
{
    XDEBUG_DEFINE_FUNC_INFO("CreateNetLayer_Vqe");
    XDEBUG_TRACE3_0("IN");

#ifdef ENABLE_IPTV_VQE
    MS_STATUS ms_status = MS_STATUS_ERROR;
    XULONG tuner_id;
    ITEM_VARIABLE item_var_udp_info;

    /* get udp info */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_UDP_CONNECTION,
	&item_var_udp_info);
    
    /* get the tuner id for this current VQE input */
    ms_status = GetVqeTunerID(&tuner_id);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
	
    /* construct VQE net layer */
    m_p_network_reader = 
	new(m_p_network_reader_inplace) VQE_NET_LAYER(
	    item_var_udp_info.u.udp_info.address,
	    item_var_udp_info.u.udp_info.port,
	    tuner_id,
	    NetworkReaderCallback,
	    (void*)this,
	    this);

	if (NULL == m_p_network_reader)
	{
		ms_status = MS_STATUS_ERROR;
	}

    ApplyNetLayerSettings_Udp();

XDEBUG_EXIT_POINT:
    return ms_status;

#else
    XDEBUG_ERR1_0("VQE_NET_LAYER not supported");
	return MS_STATUS_ERROR;
#endif /* ENABLE_IPTV_VQE */
}



MS_STATUS PULL_NETSRC_FILTER::CreateNetLayer_Udp()
{
    XDEBUG_DEFINE_FUNC_INFO("CreateNetLayer_Udp");
    XDEBUG_TRACE3_0("IN");

#if defined(ENABLE_UDP_CLIENT) || defined(ENABLE_IPTV_LIVE)
    MS_STATUS            ms_status = MS_STATUS_OK;
    ITEM_VARIABLE        item_var_udp_info;
    ITEM_VARIABLE        item_var_udp_bind_address;

		/* get udp info */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_UDP_CONNECTION,
	&item_var_udp_info);
		    
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_UDP_BIND_ADDRESS,
	&item_var_udp_bind_address);

    /* construct UDP network net layer */
    m_p_network_reader = 
	new(m_p_network_reader_inplace) UDP_NET_LAYER(
	    item_var_udp_info.u.udp_info.address,
	    item_var_udp_bind_address.u.udp_info.bind_address,
	    item_var_udp_info.u.udp_info.server_address,
	    item_var_udp_info.u.udp_info.port,
	    item_var_udp_info.u.udp_info.bps_bitrate,
	    NetworkReaderCallback,
	    (void*)this,
	    this);

    if (NULL == m_p_network_reader)
    {
	ms_status = MS_STATUS_ERROR;
    }

    ApplyNetLayerSettings_Udp();

    return ms_status;
#else
    XDEBUG_ERR1_0("UDP_NET_LAYER not supported");
    return MS_STATUS_ERROR;
#endif /* ENABLE_UDP_CLIENT || ENABLE_IPTV_LIVE */
}

void PULL_NETSRC_FILTER::ApplyNetLayerSettings_Udp()
{
    ITEM_VARIABLE        item_var_jitter;
    NET_LAYER::NET_SET_OPT_ENTRY   set_opt_entry;

    XDEBUG_DEFINE_FUNC_INFO("ApplyNetLayerSettings_Udp");

    /* get network jitter */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_MAX_STREAM_JITTER,
	&item_var_jitter);

    /* timeout for read commands in milli */
    m_p_network_reader->SetSendRecvTimeout(m_UDPTimeout);
    /* set network jitter */
    set_opt_entry.type = NET_LAYER::E_NET_SET_OPT_TYPE_NET_JITTER;
    if(item_var_jitter.u.max_jitter.max_jitter != 0)
    {
	set_opt_entry.value = (void*)item_var_jitter.u.max_jitter.max_jitter;
	XDEBUG_TRACE1_1("setting jitter to %u from item var",
			item_var_jitter.u.max_jitter.max_jitter);
    }
    else
    {
	set_opt_entry.value = (void*)DEFAULT_JITTER_FOR_UDP;
	XDEBUG_TRACE1_1("item va r jitter is 0 setting default jitter for udp connection %u",DEFAULT_JITTER_FOR_UDP);
    }
    m_p_network_reader->SetOpt(&set_opt_entry, 1);

    XDEBUG_TRACE1_1("created the udp reader, read-timeout=%d", m_UDPTimeout);
}



#ifdef ENABLE_IPTV_VQE

/* Gets the VQE device name from ITEM and parses it
    to get the VQE tuner index
   This index is returned out in p_tuner_id.
   Later we pass the tuner index to VQE net layer ctor.
*/
MS_STATUS PULL_NETSRC_FILTER::GetVqeTunerID(XULONG *p_tuner_id)
{
    XDEBUG_DEFINE_FUNC_INFO("GetVqeTunerID");

    ITEM_VARIABLE dev_name;
    MS_STATUS ms_status = MS_STATUS_ERROR;

    MS_ASSERT(NULL != p_tuner_id);

    /* get tuner id */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_IPTV_INPUT_DEV_NAME,
	&dev_name);

    XDEBUG_TRACE1_1("dev_name.u.iptv_input_dev_name.iptv_input_dev_name=%s", dev_name.u.iptv_input_dev_name.iptv_input_dev_name);
    int ret= sscanf(dev_name.u.iptv_input_dev_name.iptv_input_dev_name,
		    MS_IPTV_INPUT_DEV_PATH_FORMAT,
		    (unsigned int *)p_tuner_id);

    XDEBUG_TRACE1_1("p_tuner_id=%d", *p_tuner_id);

    XERR_GO(1 == ret);

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
     return ms_status;
}

#endif /* ENABLE_IPTV_VQE */


/* we don't profile it for VQE only */
MS_STATUS PULL_NETSRC_FILTER::SaveRccSetting()
{
    XDEBUG_DEFINE_FUNC_INFO("SaveRccSetting");

    NET_LAYER::NET_GET_OPT_ENTRY get_opt;
    ITEM_VARIABLE item_var;
    MS_STATUS ms_status = MS_STATUS_ERROR;

    ms_status = m_p_network_reader->GetOpt(NET_LAYER::E_NET_GET_OPT_TYPE_RCC_SETTINGS,
					   &get_opt);
    XERR_GO(MS_STATUS_OK == ms_status);

    XDEBUG_TRACE1_2("OUT get_opt.u.rcc_settings.is_rcc_enabled = %d, get_opt.u.rcc_settings.is_fastfill_enabled = %d",
		    get_opt.u.rcc_settings.is_rcc_enabled, get_opt.u.rcc_settings.is_fastfill_enabled);

    item_var.type = E_ITEM_VAR_TYPE_RCC_SETTINGS;
    item_var.u.rcc_settings.is_rcc_enabled = XBOOLIFY(get_opt.u.rcc_settings.is_rcc_enabled);
    item_var.u.rcc_settings.is_fastfill_expected = XBOOLIFY(get_opt.u.rcc_settings.is_fastfill_enabled);
    m_p_item->SetVariable(&item_var);

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status;
}



/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleOpenExistingNetworkConnectionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION job
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpenExistingNetworkConnectionJob");

#ifdef MS_STREAM_IMPORT_FUSION
    MS_STATUS ms_status = MS_STATUS_OK;
    NET_MANAGER* p_net_mgr = (NET_MANAGER*)XNULL;
    unsigned int   packet_size;
    ITEM_VARIABLE        item_var;
#endif
    ITEM_VARIABLE  item_var_network_layer_type;
    
    XDEBUG_TRACE1_0("In");

    MS_ASSERT(job_id == MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    /* construct the correct son */

	    /* get network connection type */
	    m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE,
		&item_var_network_layer_type);

	    switch(item_var_network_layer_type.u.network_layer_type.network_layer_type)
	    {
		case E_NETWORK_LAYER_TYPE_HTTP:
#ifdef MS_STREAM_IMPORT_FUSION
		    m_current_job_id = MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION;
		    m_current_job_operation = E_JOB_OPERATION_DO;
		    
		    /* In Shared-Planner: get an existing http-net-layer object from net_manager */
		    p_net_mgr = NET_MANAGER::GetInstance();
		    MS_ASSERT(p_net_mgr != XNULL);

		    m_p_network_reader = (MSCPP::HTTP_NET_LAYER*)
			p_net_mgr->GetNetLayerReference(m_p_item->GetXconnection());

		    if (m_p_network_reader != XNULL)
		    {
			/* timeout for http-response in milli */
			m_p_network_reader->SetSendRecvTimeout(HttpConfigTimeout);
		    
			/* reset the listener callback within http object */
			m_p_network_reader->ResetCallbackFunc(NetworkReaderCallback,
							      (void*)this);
			
			/* In Shared-Planner's client - turn on this flag, for later Read calls */
			m_send_http_get_per_read = XTRUE;

			XDEBUG_TRACE1_1("got a referance to an existing http reader, read-timeout=%d",
					HttpConfigTimeout);

			/* Set default protocol-version in Item */
			item_var.type = E_ITEM_VAR_TYPE_MS_PROTOCOL_VERSION;
			item_var.u.ms_protocol_version.ms_protocol_version = E_NETWORK_PROTOCOL_VERSION_BASIC;/* default value */
			m_p_item->SetVariable(&item_var);

			/* Get packet-size from item */
			packet_size = m_p_item->GetPacketSize();
			XI64SetLong(&m_packet_size64, 0, (XULONG) packet_size);
			XDEBUG_TRACE1_1("packet-size is %s",XI64ToChar(&m_packet_size64));

			ms_status = MS_STATUS_OK;			
		    }
		    else
		    {
			ms_status = MS_STATUS_ERROR;
			XDEBUG_ERR1_0("Failed to get referance to an existing HTTP_NET_LAYER object from net_manager");
		    }
		    
		    m_handle_net_read_complete_helper = &PULL_NETSRC_FILTER::HandleNetworkReadCompleteHelper_KeepAlive;
		    m_handle_read_event_helper = &PULL_NETSRC_FILTER::HandleReadEventHelper_KeepAlive;

		    m_keep_alive_timer.Construct(
			KeepAliveTimerCallback,
			this);

		    m_p_item->JobDone(MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION,
                ms_status);


		    m_current_job_id = MS_JOB_ID_INVALID;
		    m_current_job_operation = E_JOB_OPERATION_INVALID;

#else
		    MS_ASSERT_ZERO("MS_STREAM_IMPORT_FUSION not defined cannot do the job");
#endif

		    break;
		case E_NETWORK_LAYER_TYPE_UDP:
		case E_NETWORK_LAYER_TYPE_VQE:
		    MS_ASSERT_ZERO("Job is not relevant for udp network layer type");
		    break;
		default:
		    MS_ASSERT_ZERO("Network layer type undefined");
		    break;
	    }

	    XDEBUG_TRACE1_0("re-opened the existing reader");
	    break;

	case E_JOB_OPERATION_UNDO:
#ifdef MS_STREAM_IMPORT_FUSION
	    /* @todo in case we hit the assert, the filter should if one the state and if still read(ing -
	      call cancel read and switch to state waiting read done &closing
	      then when read done come, call close */
            MS_ASSERT((m_state == E_NET_SRC_STATE_IDLE) ||
		      (m_state == E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE));

            m_current_job_id = MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION;
	    m_current_job_operation = E_JOB_OPERATION_UNDO;

            if (m_state == E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE)
            {
                m_p_network_reader->Cancel();
            }
            else
            {
	    /* Use net_manager to reduce the referance-count of the http-net-layer object (and finally to close it internally) */
	    p_net_mgr = MSCPP::NET_MANAGER::GetInstance();
	    MS_ASSERT(p_net_mgr != XNULL);
	    
	    p_net_mgr->ReleaseNetLayerReference(m_p_item->GetXconnection());
	    
	    m_p_network_reader = NULL;

	    XDEBUG_TRACE1_0("released the reader's referance");

                if (m_keep_alive_timer.IsSet() == XTRUE)
                {
                    m_keep_alive_timer.Cancel();
                }

                m_keep_alive_timer.~TIMER();

		m_p_item->JobUndone(MS_JOB_ID_OPEN_EXISTING_NETWORK_CONNECTION);
                m_current_job_id = MS_JOB_ID_INVALID;
                m_current_job_operation = E_JOB_OPERATION_INVALID;
            }
#else
		    MS_ASSERT_ZERO("MS_STREAM_IMPORT_FUSION not defined cannot undo the job");
#endif
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}


/*---------------------------------------------------------------------------*/
void PULL_NETSRC_FILTER::HandleSendSpeedCmdJob(
    uint32_t        job_id,
    JOB_OPERATION   operation)
/*!<
  \Description: Handles the MS_JOB_ID_SEND_INITIAL_SPEED_CMD job
  \Parameters:
  \- job_id : ID of the job - MS_JOB_ID_SEND_INITIAL_SPEED_CMD
  \- operation : determines whether the caller request to do or undo the job
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSendSpeedCmdJob");
    DEST_CMD            command;

    MS_ASSERT(job_id == MS_JOB_ID_SEND_INITIAL_SPEED_CMD);

   

    switch (operation)
    {
        case E_JOB_OPERATION_DO:
	    /* fill the command struct  */
	    memset(&command,0,sizeof(command));
	    command.tag = E_DEST_CMD_SET_SPEED_TAG;
	    command.data.set_speed_data.p_item = m_p_item;
	    command.data.set_speed_data.speed = 1000;
	    command.data.set_speed_data.is_reverse_blocks = XFALSE;
	    command.data.set_speed_data.is_key_frame = XFALSE;
	    /* send the speed command */
	    m_p_attached_dest->Command(this,
						      &command);
	    /* notify that the jo is done */ 
            m_p_item->JobDone(MS_JOB_ID_SEND_INITIAL_SPEED_CMD,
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

void PULL_NETSRC_FILTER::SetUDPTimeout(XULONG timeout)
{
    XDEBUG_DEFINE_FUNC_INFO("SetUDPTimeout");
    XDEBUG_TRACE1_1("Setting UDP timeout. m_UDPTimeout=%d",timeout);
    m_UDPTimeout = timeout;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/*---------------------------------------------------------------------------*/
const char *PULL_NETSRC_FILTER::NetSrcFsmEventToString(_in_ FSM_EVENT net_src_fsm_event)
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
        case E_FSM_EVENT_READ:
            return "E_FSM_EVENT_READ";
        case E_FSM_EVENT_CANCEL_READ:
            return "E_FSM_EVENT_CANCEL_READ";
        case E_FSM_EVENT_NETWORK_READ_COMPLETE:
            return "E_FSM_EVENT_NETWORK_READ_COMPLETE";
	case E_FSM_EVENT_NETWORK_RECV_HEADERS_COMPLETE:
	    return "E_FSM_EVENT_NETWORK_RECV_HEADERS_COMPLETE";
        case E_FSM_EVENT_NETWORK_ERROR:
            return "E_FSM_EVENT_NETWORK_ERROR";
	case E_FSM_EVENT_NETWORK_KEEP_ALIVE_TIMEOUT:
	    return "E_FSM_EVENT_NETWORK_KEEP_ALIVE_TIMEOUT";
        case E_FSM_EVENT_LAST:
            return "E_FSM_EVENT_LAST";
    }

    MS_ASSERT_ZERO("Invalid FSM_EVENT to print");
    return "Illegal FSM_EVENT";
}

/*---------------------------------------------------------------------------*/
const char *PULL_NETSRC_FILTER::NetSrcFsmStateToString(_in_ NET_SRC_STATE net_src_fsm_state)
/*!<
  \Description: returns a string representation of a NET_SRC_STATE
  \Parameters:
  \- net_src_fsm_state : a NET_SRC_STATE
  \Returns: a string matching the net_src_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetSrcFsmStateToString");

    switch(net_src_fsm_state)
    {
        case E_NET_SRC_STATE_WAITING_TAG_HEADER:
	    return "E_NET_SRC_STATE_WAITING_TAG_HEADER";
	case E_NET_SRC_STATE_TAG_HEADER_HELD:
	    return "E_NET_SRC_STATE_TAG_HEADER_HELD";
	case E_NET_SRC_STATE_WAITING_RANGE_RESPONSE:
	    return "E_NET_SRC_STATE_WAITING_RANGE_RESPONSE";
	case E_NET_SRC_STATE_RANGE_HEADER_HELD:
	    return "E_NET_SRC_STATE_RANGE_HEADER_HELD";
        case E_NET_SRC_STATE_WAITING_READ_DONE:
            return "E_NET_SRC_STATE_WAITING_READ_DONE";
	case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE:
	    return "E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE";
	case E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ:
	    return "E_NET_SRC_STATE_WAITING_KEEP_ALIVE_RESPONSE_WITH_CACHED_READ";
	case E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED:
	    return "E_NET_SRC_STATE_NETWORK_ERROR_IS_CACHED";
        case E_NET_SRC_STATE_LAST:
            return "E_NET_SRC_STATE_LAST";
	case E_NET_SRC_STATE_INVALID:
	    return "E_NET_SRC_STATE_INVALID";
        case E_NET_SRC_STATE_IDLE:
            return "E_NET_SRC_STATE_IDLE";
	case E_NET_SRC_STATE_WAITING_READ_DONE_AFTER_TIMEOUT:
	    return "E_NET_SRC_STATE_WAITING_READ_DONE_AFTER_TIMEOUT";
    }

    MS_ASSERT_ZERO("Invalid NET_SRC_STATE to print");
    return "Illegal NET_SRC_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
