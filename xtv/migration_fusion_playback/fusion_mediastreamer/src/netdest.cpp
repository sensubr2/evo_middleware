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

  prepare stages:

\*****************************************************************************/

/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

/* project include files */
extern "C" {
#include "ms_xdebug.h"
#include "ms_types.h"
#include "config_mgr.h"
#include "graphs.h"
}

#include "memory_mgr.hpp"  /* for memory allocation */
#include "item.hpp"
#include "filter.hpp"
#include "destpush.hpp"
#include "srcpush.hpp"
#include "netdest.hpp"
#include "net_layer.hpp" /*for setopt enum */
#include "httpserver_api.h"
#include "http_net_layer.hpp" /*for ConvertMsStatusToHTTPResponseString */
#include "ms_utils.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_netdest_FILE_ID, "NETDEST");

/* This union shall contain all types inheriting from NET_LAYER that this
   filter shall use. */
union NETDEST_MAX_NETWORK_WRITER_SIZE
{
    unsigned char http_network_writer[sizeof(HTTP_NET_LAYER)];
};

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Static Variables
\*****************************************************************************/
XLONG NETDEST_FILTER::NetworkMaxSpeedSmoothForward;
XLONG NETDEST_FILTER::NetworkMaxSpeedSmoothBackwards;
XLONG NETDEST_FILTER::NetworkMaxIFramesPerSec;
XLONG NETDEST_FILTER::DemuxOutputTimeoutForNet;
/* the timeout for the send command (from config file)*/
XLONG NETDEST_FILTER::SendTimeout;
XLONG NETDEST_FILTER::WaitForDisconnectionTimeout;
/* in case of PMT change in Transcoding, we sent to horizontal client the next position 
   the client should seek to after the PMT change. In order to insure the 
   position will be after the PMT change, we add safety margin. */
XLONG  NETDEST_FILTER::NextPosSafetyMarginInSec;
XULONG NETDEST_FILTER::DemuxOutputThresholdCrossedPercentageForNet;
XULONG NETDEST_FILTER::DemuxOutputThresholdCrossedTimeFactorForNet;
XBOOL  NETDEST_FILTER::EnableHighSocketConfigPriority;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS NETDEST_FILTER::Init(void)
{
    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_PUSH_THRESHOLD,
				  E_MS_FILTER_TYPE_NET_DEST,
				  HandleSetPushThresholdJob);

    ITEM::RegisterFilterJobHandler(MS_JOB_ID_SET_DEST_REQUIREMENT_INFO,
				   E_MS_FILTER_TYPE_NET_DEST,
				   HandleSetDestRequirementInfoJob);
    
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_CONFIGURE_NET_PROPERTIES,
				   E_MS_FILTER_TYPE_NET_DEST,
				   HandleConfigureNetPropertiesJob);    
    return LoadConfiguration();
}

/*===========================================================================*/
void NETDEST_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS NETDEST_FILTER::DeclareMemory(int num_instances)
{
    MS_STATUS ms_status = MS_STATUS_OK;

    ms_status = MEMORY_MGR::DeclareNeededMemory(
    		            sizeof(NETDEST_MAX_NETWORK_WRITER_SIZE), num_instances);
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS NETDEST_FILTER::LoadConfiguration(void)
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status;

    /* Load NetworkMaxSpeedSmoothForward */
    ms_status = CONFIG_MGR_GetValueSignedInt32("NetworkMaxSpeedSmoothForward",
					     &NetworkMaxSpeedSmoothForward);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load NetworkMaxSpeedSmoothBackwards */
    ms_status = CONFIG_MGR_GetValueSignedInt32("NetworkMaxSpeedSmoothBackwards",
					     &NetworkMaxSpeedSmoothBackwards);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load NetworkMaxIFramesPerSec */
    ms_status = CONFIG_MGR_GetValueSignedInt32("NetworkMaxIFramesPerSec",
					     &NetworkMaxIFramesPerSec);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    ms_status = CONFIG_MGR_GetValueSignedInt32("DemuxOutputTimeoutForNet",
					       &DemuxOutputTimeoutForNet);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    if ( DemuxOutputTimeoutForNet == 0 )
    {
        XDEBUG_TRACE1_0("Not using DemuxOutputTimeoutForNet");
        DemuxOutputTimeoutForNet = -1;
    }
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = CONFIG_MGR_GetValueSignedInt32("HttpTimeout",
					       &SendTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Currently do not use timeout in send Data. */
    SendTimeout = -1;	
    
    ms_status = CONFIG_MGR_GetValueSignedInt32("WaitForDisconnectionTimeout",
					       &WaitForDisconnectionTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("WaitForDisconnectionTimeout = %d", WaitForDisconnectionTimeout);

    ms_status = CONFIG_MGR_GetValueUnsignedInt32("DemuxOutputThresholdCrossedPercentageForNet",
					       &DemuxOutputThresholdCrossedPercentageForNet);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("DemuxOutputThresholdCrossedPercentageForNet = %lu", DemuxOutputThresholdCrossedPercentageForNet);

    if ( DemuxOutputThresholdCrossedPercentageForNet == 0 )
    {
	MS_ASSERT_ZERO("Zero is not expected value");
    }

    ms_status = CONFIG_MGR_GetValueUnsignedInt32("DemuxOutputThresholdCrossedTimeFactorForNet",
					       &DemuxOutputThresholdCrossedTimeFactorForNet);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("DemuxOutputThresholdCrossedTimeFactorForNet = %lu", DemuxOutputThresholdCrossedTimeFactorForNet);    
    
    ms_status = CONFIG_MGR_GetValueBool("EnableHighSocketPriority",
					&EnableHighSocketConfigPriority);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    XDEBUG_TRACE1_1("EnableHighSocketPriority = %s", (EnableHighSocketConfigPriority == XTRUE)?"XTRUE":"XFALSE");    


    ms_status = CONFIG_MGR_GetValueSignedInt32("NextPosSafetyMarginInSec",
					&NextPosSafetyMarginInSec);
    MS_XERR_AB(ms_status == MS_STATUS_OK);    
    XDEBUG_TRACE1_1("NextPosSafetyMarginInSec = %d", NextPosSafetyMarginInSec);    
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
/* Note: Constructor assumes we use custom "new" function that clears memory */
NETDEST_FILTER::NETDEST_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("NETDEST_FILTER::Ctor");

    /* init super classes */
    m_type = E_MS_FILTER_TYPE_NET_DEST;
    m_num_items = 0;

    /* set the initial item */
    m_p_item = p_item;
    m_fsm_state = E_NETDEST_FSM_STATE_IDLE;

    /* invalidate the last send packet number */
    m_last_sent_packet_number64 = ms_max64;

    /* allocate memory for inplace construction of network writer */
    m_p_network_writer = (NET_LAYER*)XNULL;
    m_p_network_writer_inplace = MEMORY_MGR::malloc(sizeof(NETDEST_MAX_NETWORK_WRITER_SIZE));
    if (m_p_network_writer_inplace == XNULL)
    {
	MS_ASSERT_ZERO("Network Writer allocation failed.");
    }
    m_socket_fd = -1;
    m_httpserver_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
    /*initialize item's call back function */
    m_open_connection_done_cb = NULL;
    m_close_connection_done_cb = NULL;

    m_socket_set_cb 	       = NULL;
    m_p_set_socket_suer_data = NULL;
    m_cashed_socket_priority = NET_LAYER::SOCKET_PRIORITY_INVALID;
    
    m_chunk_sync_number = INITIAL_COMMAND_SYNC_NUMBER;
	m_chunk_number = 0;
    m_remaining_bytes_to_send = 0 ;
    XI64Set(&m_last_packet_sent, &ms_zero64);
    XI64Set(&m_last_packet_going_to_be_sent, &ms_zero64);

	/*this value is updated by SetMaxChunkSize() on set deocding mode command completed for each client buffer size*/
    m_max_chunk_size = 1090400; /* lcm of 188 and 16 around 1MB */
    XDEBUG_TRACE1_1("setting m_max_chunk_size=%d", m_max_chunk_size);
    m_chunk_quantum_size = 188;

    m_src_edge_of_file_raised = false;
    m_pending_read_info.is_valid = false;
    /* default net properties (vertical client) */
    m_should_send_tag_header = true;
    m_should_respond_on_first_chunk = false;
    m_is_chunked_encoding_required = false;
    m_is_persistent_connection = false;
    m_is_fisrt_read_needed_after_response_sent = XFALSE;

    m_out_of_band_response_callback = NULL;

    m_key_frame_display_interval = 0;
    is_playing_normal_speed = true;
    memset(&m_read_needed_garbage_info, 0, sizeof(GARBAGE_INFO));
    /* persistent connection flags */
    m_was_end_of_chunk_raised = false;
    m_was_process_request_canceled = false;
    memset(&m_stalled_dwr_info, 0, sizeof(SRC_PUSH_DATA_WAS_READ_INFO));
    m_app_info_has_to_be_sent = false;
    RESET_XI64(m_last_chunk_time_stamp);
   
    m_p_attached_src = (MS_SRC_PUSH*) XNULL;
    m_content_bytes = 0;
    m_garbage_bytes = 0;

    m_app_info.rating = 0;
    m_app_info.is_public_uri_set = false;
    m_app_info.is_rating_set = false;
    m_app_info.is_cds_id_set = false;
    m_app_info.cds_id = SYSTEMSTRING_NULL_HANDLE;
    m_app_info.public_uri = SYSTEMSTRING_NULL_HANDLE;

    m_should_send_DTCP_header = XFALSE;
    m_DTCP_header_length = 0;

}

/*===========================================================================*/
NETDEST_FILTER::~NETDEST_FILTER()
{
    /* These members were set to null in placement-new */
    if (m_p_network_writer != XNULL)
    {
	m_p_network_writer->~NET_LAYER();
    }
    if (m_p_network_writer_inplace != XNULL)
    {
	MEMORY_MGR::free(m_p_network_writer_inplace);
    }
}

/*===========================================================================*/
XBOOL NETDEST_FILTER::IsConnectionOpened()
{
    if(m_p_network_writer != XNULL)
    {
	return XTRUE;
    }
    else
    {
	return XFALSE;
    }
}

/*===========================================================================*/

ITEM * NETDEST_FILTER::GetItem()
{
    return m_p_item; 
}

/*===========================================================================*/
MS_STATUS NETDEST_FILTER::OpenConnection(CONNECTION_OPENED_CB open_req_recieved_done_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("OpenConnection");
    int 			 socket_fd;
    HTTPSERVER_API_Connection_t  httpserver_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
    ITEM_VARIABLE 		 item_var;
    ITEM_VARIABLE 		 item_var_network_layer_type;
    MS_STATUS 			 ms_status = MS_STATUS_OK;
    NET_LAYER::NET_SET_OPT_ENTRY  set_opt_entry;

    m_open_connection_done_cb = open_req_recieved_done_cb;
    m_remaining_bytes_to_send = 0 ;
    XI64Set(&m_last_packet_sent, &ms_zero64);
    XI64Set(&m_last_packet_going_to_be_sent, &ms_zero64);
    RESET_XI64(m_last_chunk_time_stamp);

    /* get network connection type */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_NETWORK_LAYER_TYPE,
	&item_var_network_layer_type);
    
    if (m_fsm_state != E_NETDEST_FSM_STATE_IDLE || m_p_network_writer_inplace == XNULL)
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
    switch(item_var_network_layer_type.u.network_layer_type.network_layer_type)
    {
	case E_NETWORK_LAYER_TYPE_HTTP:
	    /* get socket descriptor */
	    m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_DATA_SOCKET_FD,
		&item_var);
	    /* @tbd need to change variable to have also command/data*/
		socket_fd = item_var.u.socket_fd.data_socket_fd;
		
	    if (socket_fd == -1)
	    {
		XDEBUG_WARN1_1("XCON=%d has no socket. skip http_network_writer creation",
				m_p_item->GetXconnection());
	    }
	    else
	    {
		/* get httpserver handle */
		m_p_item->GetVariable(E_ITEM_VAR_TYPE_HTTPSERVER_DATA_HANDLE,
				      &item_var);
		httpserver_handle = item_var.u.httpserver_handle.data_handle;
	        
		XDEBUG_TRACE1_1("got http connecttion. creating instance of http_network_writer on XCON=%d",
				m_p_item->GetXconnection());
		/* construct HTTP network writer */
		m_p_network_writer = new(m_p_network_writer_inplace) HTTP_NET_LAYER(socket_fd,
										    httpserver_handle,
										    NetworkWriterCallback,
										this,
										    this); 
		if(m_p_network_writer == XNULL)
		{
		    MS_ASSERT(m_p_network_writer != XNULL);
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		}
	    }
	    break;
	default:
	    MS_ASSERT_ZERO("network layer type undefined");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

    if (m_p_network_writer != NULL)
    {
	/* save socket and httpserver_handle in case we'll want to do operation on the socket
	   not via m_p_network_writer (e.g. sending next position to horizontal client) */
	m_socket_fd = socket_fd;
	m_httpserver_handle = httpserver_handle;

	/* timeout for send commands in milli */
	m_p_network_writer->SetSendRecvTimeout(-1);
	
	/* set the transfer encoding type inside the net_layer */
	/* Note - the job MS_JOB_ID_CONFIGURE_NET_PROPERTIES is part of an earlier prepare stage, 
	   hence, we can assume that m_is_chunked_encoding_required was already set correctly */
	if(m_is_chunked_encoding_required)
	{
	    XDEBUG_TRACE1_0("Set CHUNKED_ENCODING option inside the net-layer");
	    memset(&set_opt_entry,0,sizeof(set_opt_entry));
	    set_opt_entry.type = NET_LAYER::E_NET_SET_OPT_TYPE_CHUNKED_ENCODING;
	    /* synchronous call to SetOpt */
	    m_p_network_writer->SetOpt(&set_opt_entry,1);
	}
	
	/* open the network_writer object */
	FsmSetState(E_NETDEST_FSM_STATE_WAITING_FOR_OPEN);
	XDEBUG_TRACE1_1("opening session of http_network_writer XCON=%d", m_p_item->GetXconnection());
	m_p_network_writer->Open();

	if(m_cashed_socket_priority != NET_LAYER::SOCKET_PRIORITY_INVALID)
    {
	    XDEBUG_TRACE1_0("handling a cashed socket priority request");
	    memset(&set_opt_entry,0,sizeof(set_opt_entry));
	    
	    set_opt_entry.type  = NET_LAYER::E_NET_SET_OPT_TYPE_SOCKET_PRIORITY;
	    set_opt_entry.value = (void*)m_cashed_socket_priority; 
	    
	    m_p_network_writer->SetOpt(&set_opt_entry,1);	
	}
    }
    else
    {
	XDEBUG_WARN1_1("XCON=%d has no http_network_writer. move to state WAITING_READ_NEEDED and discard any RN.",
		       m_p_item->GetXconnection());
	FsmSetState(E_NETDEST_FSM_STATE_WAITING_READ_NEEDED);
	/*call to the callback function and assignnull to this member  */
	m_open_connection_done_cb = NULL;
	open_req_recieved_done_cb(MS_STATUS_OK, m_p_item);
    }
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*-----------------------------------------------------------------*/
void NETDEST_FILTER::SetSocketPriority(NET_DEST_SOCKET_SET_CB            socket_set_cb,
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

    if(EnableHighSocketConfigPriority == XTRUE)
    {
	tmp_socket_priority = socket_priority; 
    }
    else
    {
	tmp_socket_priority = NET_LAYER::SOCKET_PRIORITY_DEFAULT;	
    }    

    /* if the network object was not yet created, we'll cash the socket priority and will set it later */
    if(m_p_network_writer == XNULL)
    {
	XDEBUG_TRACE1_0("got request to set the socket priority when the network object is not yet constructed, cashing the request");
	
	if(socket_set_cb != NULL )
	{			
	    /* having valid value in this member signals that there is a cashed socket priority request */ 
	    m_cashed_socket_priority = tmp_socket_priority;
	    /* signals that CB already was sent */
	    m_socket_set_cb 	     = NULL;	    
	    
	    /* not holding the called, sent the CB now*/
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
	    
	set_opt_entry.type  = NET_LAYER::E_NET_SET_OPT_TYPE_SOCKET_PRIORITY;
	set_opt_entry.value = (void*)tmp_socket_priority; 
	
	m_p_network_writer->SetOpt(&set_opt_entry,1);	

    }
    
    return;
}

/*-----------------------------------------------------------------*/
MS_STATUS MSCPP::NETDEST_FILTER::CloseConnection(CONNECTION_CLOSED_CB close_done_cb)
{
    XDEBUG_DEFINE_FUNC_INFO("CloseConnection");
    NET_LAYER::NETWORK_HEADER 	header;
    MS_STATUS ms_status;
    ITEM_VARIABLE item_var;
    const char *status_line;

    if (m_p_network_writer == XNULL)
    {
	XDEBUG_WARN1_1("XCON=%d has no net connection to close. move to idle state and return status ok.",
		       m_p_item->GetXconnection());
	FsmSetState(E_NETDEST_FSM_STATE_IDLE);
	close_done_cb(MS_STATUS_OK, m_p_item);
	return MS_STATUS_OK;
    }

    m_close_connection_done_cb = close_done_cb;

    /* If currently sending data - cancel before closing, otherwise - just close */
    switch (m_fsm_state)
    {
	case E_NETDEST_FSM_STATE_WAITING_SEND_EDGE_OF_FILE_COMPLETE:
	    XDEBUG_TRACE1_0("CANCEL network-sending while sending EOF notification");    
	    FsmSetState(E_NETDEST_FSM_STATE_FINAL_CANCELING);
	    /* don't send DWR here, need to wait till the writer complete sending*/
	    m_p_network_writer->Cancel();
	    break;
	case E_NETDEST_FSM_STATE_WAITING_SEND_COMPLETE:    
	    MS_ASSERT_ZERO("received close connection while waiting Read "
			   "Needed complete. Enable pumping should have canceled all Read needed request...  ");
	    m_p_network_writer->Close();
	    break;
	case E_NETDEST_FSM_STATE_WAITING_CLIENT_DISCONNECTION:
	case E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_TO_ARRIVE:
	case E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_PROCESSING:
	case E_NETDEST_FSM_STATE_WAITING_SEND_ERROR_RESPONSE_COMPLETE:
	case E_NETDEST_FSM_STATE_CANCELING_WAIT_SEND_ERROR_RESPONSE_COMPLETE:
	    XDEBUG_WARN1_1("close in state: %s", NetDestFsmStateToString(m_fsm_state));
	    MS_ASSERT_ZERO("received close connection while communicate with horizontal client and read-needed is not yet completed."
			   "This is not expected - the internal buffer pump API should have canceled all Read needed request...  ");
	    m_p_network_writer->Close();
	    break;
	case E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED:
	    m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_HTTP_RESPONSE_ERROR_STATUS,
		&item_var);

	    XDEBUG_TRACE1_0("received close while any response was not yet sent to the client. sending error-response before closing");    
	    m_network_headers.Clear();
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
	    header.u.m_response_status = item_var.u.http_response_error_status;	    
	    HTTP_NET_LAYER::ConvertMsStatusToHTTPResponseString(header.u.m_response_status,
								&status_line);
	    XDEBUG_TRACE1_1("return http response %s",status_line);
	    ms_status = m_network_headers.Insert(&header);
	    if (ms_status == MS_STATUS_OK)
	    {
		FsmSetState(E_NETDEST_FSM_STATE_SENDING_RESPONSE_BEFORE_CLOSING);
		m_p_network_writer->Send(&m_network_headers);
	    }
	    else
	    {
		XDEBUG_ERR1_0("Failed to send error-response to the client. closing the connection anyway");
		m_p_network_writer->Close();
	    }
	    break;
	case E_NETDEST_FSM_STATE_WAITING_FOR_OPEN:
	case E_NETDEST_FSM_STATE_CANCELING:
	case E_NETDEST_FSM_STATE_FINAL_CANCELING:
	    /* WAITING_FOR_OPEN state is unexpected, as OpenConnection is part of some Item's action, 
	       and can not be interrupted by other Item's action (like new GET request or Close Api) before it is completed. 
	       Same is true for CANCELING/FINAL_CANCELING state */
	    XDEBUG_WARN1_1("received CloseConnection in unexpected state: %s. closing anyway", NetDestFsmStateToString(m_fsm_state));
	    m_p_network_writer->Close();
	    break;
	case E_NETDEST_FSM_STATE_SOCKET_IS_BEING_CLOSED_BY_OTHER_THREAD:
	    XDEBUG_WARN1_0("received CloseConnection while socket is being closed by other thread. return status OK");
	    ResetAfterClose();
	    m_close_connection_done_cb  = NULL;
	    close_done_cb(MS_STATUS_OK, m_p_item);
	    break;
	default:
	    XDEBUG_TRACE1_1("closing session of http_network_writer XCON=%d", m_p_item->GetXconnection());
	    m_p_network_writer->Close();
	    break;
    }

    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS NETDEST_FILTER::SendOutOfBandResponse(NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_headers,
						NET_CONTAINER<NET_LAYER::NETWORK_CHUNK>  *p_chunks,
						RESPONSE_SENT_CB response_sent_cb)
{
    NETDEST_FSM_EVENT event;
    event.type = E_NETDEST_FSM_EVENT_TYPE_SEND_RESPONSE_OUT_OF_BAND;
    event.data.out_of_band_data.p_headers = p_headers;
    event.data.out_of_band_data.p_chunks = p_chunks;
    event.data.out_of_band_data.callback = response_sent_cb;
    return Fsm(event);
}


/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::NETDEST_FILTER::UpdateAppInfo(MS_APP_INFO *p_app_info)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateAppInfo");
    MS_STATUS status = MS_STATUS_ERROR;

#ifndef ENABLE_TRANSCODING
    MS_ASSERT_ZERO("APP_INFO is not supported in this project");
#else
    XDEBUG_TRACE1_0("Received APP_INFO update. saving data");
		
    m_app_info_has_to_be_sent = true;
    /* bitwise-copy of the app_info data */
    m_app_info = *p_app_info;
    status = MS_STATUS_OK;
#endif 
    return status;
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::SetChunkSyncNumber(int chunk_sync_number)
{
    XDEBUG_DEFINE_FUNC_INFO("SetChunkSyncNumber");
    XDEBUG_TRACE1_2("Change sync number from %d to %d , set m_src_edge_of_file_raised to false " ,
		    m_chunk_sync_number , 
		    chunk_sync_number ); 

    m_chunk_sync_number = chunk_sync_number; 
    m_src_edge_of_file_raised = false;
}
/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::SetMaxChunkSize(XLONG client_buffer_size)
{
    XDEBUG_DEFINE_FUNC_INFO("SetMaxChunkSize");
    XULONG new_chunk_size;

    MS_ASSERT(m_max_chunk_size >= m_chunk_quantum_size);
    new_chunk_size = client_buffer_size -  (client_buffer_size % m_chunk_quantum_size);    

    XDEBUG_TRACE1_4("Old chunk size = %lu. Client buffer size = %lu. "
		    "New chunk size = %lu. Quantum size = %lu",
		    m_max_chunk_size,
		    client_buffer_size,
		    new_chunk_size,
		    m_chunk_quantum_size);
    m_max_chunk_size = new_chunk_size;
}

/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::AttachFilter(_in_ ITEM    *p_item,
				  _in_ ATTACH_FILTER_TYPE  type,
				  _in_ void        *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_SRC_PUSH *p_other_src_push;

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(p_item, E_ATTACH_DEST_PUSH, (MS_DEST_PUSH*)this);
            break;
        case E_ATTACH_SOURCE_PUSH:
            p_other_src_push = (MS_SRC_PUSH*)p_other;
            p_other_src_push->AttachDest(p_item, this);
            break;

	case E_ATTACH_DEST_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
            break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::DetachFilter(_in_ ITEM    *p_item,
				  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            DetachSource(p_item);
            break;

	case E_ATTACH_DEST_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *NETDEST_FILTER::GetSource(_in_ ITEM  *p_item)
{
    return m_p_attached_src->SrcPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *NETDEST_FILTER::GetDest(_in_ ITEM    *p_item)
{
    return (MS_FILTER*)XNULL;
}


/*****************************************************************************\
  \DestPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::AttachSource(_in_ ITEM  *p_item,
				  _in_ MS_SRC_PUSH    *p_src)
{
    m_p_attached_src = p_src;
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::DetachSource(_in_ ITEM    *p_item)
{
    m_p_attached_src = (MS_SRC_PUSH*)XNULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *NETDEST_FILTER::DestPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::Command(_in_  MS_SRC_PUSH *p_caller,
			     _in_  const DEST_CMD   *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");
    NETDEST_FSM_EVENT event;

    MS_ASSERT(p_command->tag > E_DEST_CMD_UNDEF_TAG &&
		  p_command->tag < E_DEST_CMD_LAST_TAG);

    switch (p_command->tag)
    {
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_STREAMING_MODE:
	    /* ignore */
	    break;
        case E_DEST_CMD_SET_SPEED_TAG:
	    XDEBUG_TRACE1_0("set m_src_edge_of_file_raised to false in speed command");
	    m_src_edge_of_file_raised = false;
	    /* save indition of the play speed - will use on persisrent connection */
	    if (p_command->data.set_speed_data.speed == MS_DEFAULT_SPEED)
	    {
		is_playing_normal_speed = true;
	    }
	    else
	    {
		is_playing_normal_speed = false;
	    }
	    /* keep iframe rate. will be used for horizontal client when sending response for speed request */
	    if (p_command->data.set_speed_data.is_key_frame == true)
	    {
		XDEBUG_TRACE1_1("set m_key_frame_display_interval to %d", 
				p_command->data.set_speed_data.key_frame_display_interval);
		m_key_frame_display_interval = p_command->data.set_speed_data.key_frame_display_interval;
	    }
	    else
	    {
		m_key_frame_display_interval = 0 ; /* should be ignored */
	    }
	    break;
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	    event.type = E_NETDEST_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD;
	    event.data.p_edge_of_file_data = &(p_command->data.edge_of_file_info);
	    Fsm(event);
	    break;

	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_STEP_IFRAME:
            MS_ASSERT_ZERO("not implemented");
            break;
	case E_DEST_CMD_SEND_PMT_DATA:
	    /* ignore */
            break;
		
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
            MS_ASSERT_ZERO("Unexpected Command in NetDest");
            break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::GetPosition(_in_ GET_POSITION_METHOD      		method,
				 _in_ FILTER_GET_POSITION_CALLBACK  	callback,
				 _in_ void                              *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetPosition");
    FILTER_GET_POSITION_DATA pos_data;    

    MS_ASSERT(method == E_GET_POS_METHOD_INJECTED_PACKET);
    pos_data.type = E_FILTER_GET_POSITION_DATA_TYPE_PACKET_NUMBER;
    XI64Set(&(pos_data.u.packet_number), &m_last_packet_sent);

    /* return to the caller with has_advanced=true  */

    callback(p_user_data,
	     XTRUE,
             pos_data,
             MS_STATUS_OK);

    return;
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::QueryProp(_in_ MS_SRC_PUSH    *p_caller,
			       _in_ DEST_QUERY     *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    MS_ASSERT(p_query->tag > E_DEST_QUERY_TAG_INVALID &&
		  p_query->tag < E_DEST_QUERY_TYPE_LAST);

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_LAST_FILTER_POS:
            /* this is not supported and returns dummy information */
            XDEBUG_TRACE1_0("E_DEST_QUERY_TAG_LAST_FILTER_POS not implemented");

	    p_query->data.last_filter_pos_data.has_advanced = XTRUE;
	    p_query->data.last_filter_pos_data.packet_number64 =
		m_last_sent_packet_number64;
	    p_query->data.last_filter_pos_data.packet_time64 =
		m_last_sent_packet_time64;

            break;
        case E_DEST_QUERY_TAG_MAX_SPEED:
            /* return max speed allowed. */
            if (p_query->data.max_speed_data.smooth == XTRUE)
            {
                if (p_query->data.max_speed_data.direction == XTRUE)
		{
                    p_query->data.max_speed_data.max_speed = NetworkMaxSpeedSmoothForward;
		}
                else
		{
                    p_query->data.max_speed_data.max_speed = NetworkMaxSpeedSmoothBackwards;
		}
            }
            else /* i-frames */
            {
                p_query->data.max_speed_data.max_speed = NetworkMaxIFramesPerSec;
            }

            break;
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
	    /* netdest can read bytes from any address at any size */
	    /* TODO: Check if other parameters may optimize the reads */
            p_query->data.read_requirements_data.quantum_size_bytes = 1; /*188;*/
            p_query->data.read_requirements_data.alignment_bytes = 1; /*512;*/
            p_query->data.read_requirements_data.read_timeout =
		DemuxOutputTimeoutForNet;

            XDEBUG_TRACE1_3(
		"OUT p_query->data.quantum_data.num_bytes= %d "
		"p_query->data.read_requirements_data.alignment_bytes = %d "
		"p_query->data.read_requirements_data.read_timeout = %d",
		p_query->data.read_requirements_data.quantum_size_bytes,
		p_query->data.read_requirements_data.alignment_bytes,
		p_query->data.read_requirements_data.read_timeout);

            break;

	case E_DEST_QUERY_TAG_FILE_SIZE:
	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Unexpected Query in NetDest");
            break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::ReadNeeded(_in_ MS_SRC_PUSH *p_caller,
				_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushReadNeeded");

    NETDEST_FSM_EVENT event;
    MS_STATUS ms_status;

    XDEBUG_TRACE2_4("IN this = %p, p_item = %p ,packet size = %d,  p_info->header = %s",
		    this,
		    m_p_item,
		    m_p_item->GetPacketSize(),
		    MSUTILS::HeaderToString(&p_info->header));

    event.type = E_NETDEST_FSM_EVENT_TYPE_READ_NEEDED;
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

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCancelReadNeeded");

    SRC_PUSH_DATA_WAS_READ_INFO empty_data_was_read_info;
    memset(&empty_data_was_read_info, 0, sizeof(empty_data_was_read_info));
    empty_data_was_read_info.processing_done = XTRUE;

    switch (m_fsm_state)
    {
	case E_NETDEST_FSM_STATE_WAITING_SEND_COMPLETE:
	case E_NETDEST_FSM_STATE_WAITING_CLIENT_DISCONNECTION:
	case E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_TO_ARRIVE:
	    XDEBUG_TRACE1_1("got CancelReadNeeded in the middle of network operation. in state: %s", NetDestFsmStateToString(m_fsm_state));
	    /* Note that in states WAITING_CLIENT_DISCONNECTION/NEW_REQUEST_TO_ARRIVE,
	       the operation that is canceled is Recv and not Send */
	    FsmSetState(E_NETDEST_FSM_STATE_CANCELING);
	    /* don't send DWR here, need to wait till the writer complete sending/receiving*/
	    m_p_network_writer->Cancel();
	    break;
	case E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_PROCESSING:
	    /* processing request involves async operation to item (no network operation).
	       we'll issue back DWR on the callabck function */ 
	    XDEBUG_TRACE1_0("got CancelReadNeeded while processing client request (async operation) on persistent connection."
			    "we will issue DWR on the callback fuction");
	    m_was_process_request_canceled = true;
	    break;
	case E_NETDEST_FSM_STATE_WAITING_SEND_ERROR_RESPONSE_COMPLETE:
            XDEBUG_TRACE1_0("got CancelReadNeeded while sending error response to client. wait send is completed and then issue DWR");
	    FsmSetState(E_NETDEST_FSM_STATE_CANCELING_WAIT_SEND_ERROR_RESPONSE_COMPLETE);
            break;

	case E_NETDEST_FSM_STATE_WAITING_SEND_EDGE_OF_FILE_COMPLETE:
	    if (m_pending_read_info.is_valid)/* Has pending ReadNeeded*/ 
	    {
		m_pending_read_info.is_valid = false;
		m_p_attached_src->DataWasRead(this,
					      MS_STATUS_OK,
					      &empty_data_was_read_info);
	    }
	    else  /* Never got ReadNeeded*/
	    {
		MS_ASSERT_ZERO("Got CancelReadNeeded with no outstanding ReadNeeded while waiting edge complete");
		m_p_attached_src->DataWasRead(this,
					      MS_STATUS_ERROR,
					      &empty_data_was_read_info);
	    }
	    break;
	case E_NETDEST_FSM_STATE_WAITING_READ_NEEDED:
	case E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED:
	    MS_ASSERT_ZERO("Got CancelReadNeeded with no outstanding ReadNeeded");
	    m_p_attached_src->DataWasRead(this,
			MS_STATUS_ERROR,
			&empty_data_was_read_info);
	    break;
	case E_NETDEST_FSM_STATE_ERROR:
	    MS_ASSERT_ZERO("Got CancelReadNeeded in error state");
	    m_p_attached_src->DataWasRead(this,
			MS_STATUS_ERROR,
			&empty_data_was_read_info);
	    break;
	default:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::EmptyBuffers(
    _in_ MS_SRC_PUSH       *p_caller)
{
    /* invalidate the last sent packet number */
    m_last_sent_packet_number64 = ms_max64;

    /* set return status for empty buffers call */
    m_p_attached_src->EmptyBuffersDone(this,
			     MS_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::HandleSetPushThresholdJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_SET_PUSH_THRESHOLD job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetPushThresholdJob");
    NETDEST_FILTER *p_netdest = (NETDEST_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_SET_PUSH_THRESHOLD);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    p_netdest->m_p_attached_src->SetThreshold(p_netdest,188);

	    p_netdest->m_p_item->JobDone(
		MS_JOB_ID_SET_PUSH_THRESHOLD,
		MS_STATUS_OK);
	    break;
	case E_JOB_OPERATION_UNDO:
 	    MS_ASSERT_ZERO("Set source threshold job does not need to undo");
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;
    }
}



void MSCPP::NETDEST_FILTER::HandleSetDestRequirementInfoJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_SET_DEST_REQUIERMENT_INFO
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_SET_DEST_REQUIERMENT_INFO
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetDestRequirementInfoJob");

    MSCPP::NETDEST_FILTER *p_netdest = (MSCPP::NETDEST_FILTER*)p_user_data;
    SRC_CMD cmd;
    SRC_PUSH_QUERY read_requirements_query;
    XULONG alignment = 0x1;
    MS_STATUS ms_status = MS_STATUS_OK;

    MS_ASSERT(job_id == MS_JOB_ID_SET_DEST_REQUIREMENT_INFO);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    cmd.tag = E_SRC_CMD_READ_REQUERIMENT_INFO_TAG;
	    cmd.data.read_requirements_info.quantum_size_bytes = 
		p_netdest->m_chunk_quantum_size;
	    cmd.data.read_requirements_info.alignment_bytes = alignment;
	    cmd.data.read_requirements_info.read_timeout = DemuxOutputTimeoutForNet;
	    cmd.data.read_requirements_info.should_pass_data = XTRUE;
	    /*These variable are set to raise MSSI exception on threshold crossed either becuase of buffer threshold percentage 50% or time factor 5*/
	    cmd.data.read_requirements_info.buffer_threshold_crossed_percentage = 
		DemuxOutputThresholdCrossedPercentageForNet;
	    cmd.data.read_requirements_info.buffer_threshold_crossed_time_factor = 
		DemuxOutputThresholdCrossedTimeFactorForNet;
	    /* No limitation on buffer-size from netdest's POV (limitation might be set by other filters, e.g. DRM_PUSH). */
	    cmd.data.read_requirements_info.max_buffer_size = 0; /* 0 means no limitation */
	    p_netdest->m_p_attached_src->Command(p_netdest,&cmd);
	    
	    read_requirements_query.tag = E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS;
	    read_requirements_query.data.read_requirements.alignment = 0x0;
	    read_requirements_query.data.read_requirements.quantum = 0x0;
	    
	    p_netdest->m_p_attached_src->QueryProp(p_netdest, &read_requirements_query);

	    p_netdest->m_chunk_quantum_size = read_requirements_query.data.read_requirements.quantum;

	    p_netdest->m_max_chunk_size = p_netdest->m_max_chunk_size - 
		(p_netdest->m_max_chunk_size % p_netdest->m_chunk_quantum_size);
	    
	    XDEBUG_TRACE1_2("m_max_chunk_size = %lu, m_chunk_quantum_size = %lu",
			    p_netdest->m_max_chunk_size,
			    p_netdest->m_chunk_quantum_size);
	    p_netdest->m_p_item->JobDone(job_id,
					 ms_status);
	    break;	    
	case E_JOB_OPERATION_UNDO:
	    cmd.tag = E_SRC_CMD_READ_REQUERIMENT_INFO_TAG;
	    cmd.data.read_requirements_info.quantum_size_bytes = p_netdest->m_chunk_quantum_size;
	    cmd.data.read_requirements_info.alignment_bytes = alignment;
	    cmd.data.read_requirements_info.read_timeout = DemuxOutputTimeoutForNet;
	    cmd.data.read_requirements_info.should_pass_data = XFALSE;
	    cmd.data.read_requirements_info.buffer_threshold_crossed_percentage = 
		DemuxOutputThresholdCrossedPercentageForNet;/*50*/
	    cmd.data.read_requirements_info.buffer_threshold_crossed_time_factor = 
		DemuxOutputThresholdCrossedTimeFactorForNet;/*5*/
	    cmd.data.read_requirements_info.max_buffer_size = 0; /* 0 means no limitation */
	    p_netdest->m_p_attached_src->Command(p_netdest,&cmd);
	    p_netdest->m_p_item->JobUndone(job_id);
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }
    
   XDEBUG_TRACE1_6("issue command of READ_REQUIREMENTS_INFO with value: "
		   "cmd.data.read_requirements_info.quantum_size_bytes = %d "
		   "cmd.data.read_requirements_info.alignment_bytes = %d "
		   "cmd.data.read_requirements_info.read_timeout = %d"
		   "cmd.data.read_requirements_info.should_pass_data = %d"
		   "cmd.data.read_requirements_info.buffer_threshold_crossed_percentage =%lu"
		   "cmd.data.read_requirements_info.buffer_threshold_crossed_time_factor =%lu",
		   cmd.data.read_requirements_info.quantum_size_bytes,
		   cmd.data.read_requirements_info.alignment_bytes,
		   cmd.data.read_requirements_info.read_timeout,
		   cmd.data.read_requirements_info.should_pass_data,
		   cmd.data.read_requirements_info.buffer_threshold_crossed_percentage,
		   cmd.data.read_requirements_info.buffer_threshold_crossed_time_factor);

}

void MSCPP::NETDEST_FILTER::HandleConfigureNetPropertiesJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_CONFIGURE_NET_PROPERTIES
  \Parameters:
  \- job_id : ID of the job - must be MS_JOB_ID_CONFIGURE_NET_PROPERTIES
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleConfigureNetPropertiesJob");

    MSCPP::NETDEST_FILTER *p_netdest = (MSCPP::NETDEST_FILTER*)p_user_data;
    MS_STATUS ms_status = MS_STATUS_OK;
    ITEM_VARIABLE item_var;

    MS_ASSERT(job_id == MS_JOB_ID_CONFIGURE_NET_PROPERTIES);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    
	    p_netdest->m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_IS_HORIZONTAL_CLIENT,
		&item_var);
	    /* config net properties for horizontal client */
	    if (item_var.u.is_horizontal_client.value == true)
	    {
		XDEBUG_TRACE1_0("Configured netdest according to horizontal-client's properties");
		p_netdest->m_should_respond_on_first_chunk = true;	
		p_netdest->m_is_chunked_encoding_required = true;
		p_netdest->m_should_send_tag_header = false;
		
		p_netdest->m_p_item->GetVariable(E_ITEM_VAR_TYPE_IS_PERSISTENT_CONNECTION_ENABLED,
                                                 &item_var);
		p_netdest->m_is_persistent_connection = item_var.u.is_persistent_connection_enabled.value;

		XDEBUG_TRACE1_1("m_is_persistent_connection = %d", p_netdest->m_is_persistent_connection);
		
	    } /* else - use default net properties (vertical client) */

	    p_netdest->m_p_item->JobDone(job_id,
					 ms_status);
	    break;
	    
	case E_JOB_OPERATION_UNDO:
 	    MS_ASSERT_ZERO("Configure net properties job does not need to undo");
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid operatino");
	    break;
    }    
}

/*---------------------------------------------------------------------------*/
MS_STATUS NETDEST_FILTER::Fsm(_in_ NETDEST_FSM_EVENT event)
/*!<
  \Description: FSM of the network destination filter.
  \Parameters:
  \- event : the reading event that occured.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsm");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE2_2("IN this= %#x received event %s", this,
                    NetDestFsmEventToString(event.type));

    switch (event.type)
    {
        case E_NETDEST_FSM_EVENT_TYPE_READ_NEEDED:
            ms_status = HandleFsmReadNeededEvent(event.data.p_read_needed_info);
            XERR_GO(ms_status == MS_STATUS_OK);
            break;

        case E_NETDEST_FSM_EVENT_TYPE_CONTENT_SENT:
            HandleFsmSendContentCompleteEvent(
		event.ms_status,
		event.data.bytes_sent);
            break;
	case E_NETDEST_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD:
	    HandleFsmEdgeOfFileCMDEvent(event.data.p_edge_of_file_data);
	    break;
	case E_NETDEST_FSM_EVENT_TYPE_SEND_RESPONSE_OUT_OF_BAND:
	    ms_status = HandleFsmSendResponseOutOfBand(&event.data.out_of_band_data);
            XERR_GO(ms_status == MS_STATUS_OK);
	    break;
        default:
            MS_ASSERT_ZERO("Unknown event in FSM");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::FsmSetState(_in_ NETDEST_FSM_STATE new_state)
/*!<
  \Description: Changes state in the fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsmSetState");

    XDEBUG_TRACE2_2("Changing state in FSM from %s to %s",
                    NetDestFsmStateToString(m_fsm_state),
                    NetDestFsmStateToString(new_state));
    m_fsm_state = new_state;
}

/*---------------------------------------------------------------------------*/
MS_STATUS NETDEST_FILTER::HandleFsmReadNeededEvent(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info)
/*!<
  \Description: Constructs the NET content headers and asks the NET Send
    Server to send the the given read needed as NET packets
  \Parameters:
  \- p_read_needed_info - information describing the content that should be
    sent to the network using NET.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFsmReadNeededEvent");

    MS_STATUS 			ms_status = MS_STATUS_OK;
    NET_LAYER::NETWORK_CHUNK 	network_chunk;
    NET_LAYER::NETWORK_HEADER 	header;
    ITEM_VARIABLE 		item_var;
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    DEST_CONTENT_HEADER 	header_to_send;
    XULONG                      offset_in_header_to_split; 
    /*@tbd Need to : 
     1. smaller the chunks
     2. retrieve size */
    static char garbage_chunk_buf[188*2048] ; 
    m_network_chunks.Clear();

	/* We may need to modify some of the pointers in p_read_needed_info
	 * in ClearGarbage, and the originals are const and cannot be changed.
	 * So we create a read_needed_info struct here, ClearGarbage will
	 * fill it with valid pointers.
	 * Note that even though this struct is lost after this function returns,
	 * the pointers remain valid as they point to a buffer given in
	 * p_read_needed_info.
	 */
/*     DEST_CONTENT_DATA read_needed_info; */

    header_to_send = p_read_needed_info->header;

    switch (m_fsm_state)
    {
	case E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED:			    
	    /* this case is relevant only in BASIC_PROTOCOL_VERSION (horizontal client) */
	    m_pending_read_info.cached_read_needed = *p_read_needed_info;
	    m_pending_read_info.is_valid = true;
	    
	    /* get the headers that need to be sent */
	    GetItem()->GetVariable(
		    E_ITEM_VAR_TYPE_GET_REQUEST_RESPONSE_HEADERS,
		    &item_var);

	    if (item_var.u.get_request_response_headers.p_header_list == NULL)
	    {
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	    /* copy header list */
	    m_network_headers = *item_var.u.get_request_response_headers.p_header_list;
	    
	    SetIframeRateHeaderValueIfNeeded(&m_network_headers);
	    /* mark that we don't need to send the headers again in the chunked headers of this 
	       read needed as they were sent already as part of this first response */	    
	    m_is_fisrt_read_needed_after_response_sent = XTRUE;
	    /* adding the needed headers to the m_network_headers acording to the DCH */
	    ms_status = ConvertDestContentheaderToNetHeaders(&p_read_needed_info->header,
	                                         &m_network_headers,
	                                         NET_LAYER::NETWORK_HEADER::E_SEND_MODE_RESPONSE);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);


	    XDEBUG_TRACE1_0("First chunk - sending response before sending the data");
	    m_p_network_writer->Send(&m_network_headers);
            break;
            
	case E_NETDEST_FSM_STATE_WAITING_READ_NEEDED:		
	    if (m_p_network_writer == NULL)
	    {
		XDEBUG_WARN1_1("XCON=%d has no opened net connection. discard data - issue DWR on the whole data.",
			       m_p_item->GetXconnection());
		data_was_read_info.processing_done = XTRUE;
		data_was_read_info.bytes_read = DESTINATION_HEADER_GET_TOTAL_BYTES(header_to_send);
		m_p_attached_src->DataWasRead(this,
					      MS_STATUS_OK,
					      &data_was_read_info);
	    }
	    else if(header_to_send.ignore_data == XTRUE)
	    {
		/* this case is only for DLNA error handling */
		MS_ASSERT(m_is_chunked_encoding_required);
		if(DESTINATION_HEADER_IS_FILE_DONE(header_to_send))
                {
                    XDEBUG_TRACE1_0("Ignore data case - received RN with EOF on ");
                    m_src_edge_of_file_raised = true;
                }
                if ((m_is_persistent_connection == true) && (header_to_send.is_end_of_chunk == true))
                {
                    XDEBUG_TRACE1_0("Ignore data case - received RN with end_of_chunk on (end of client request)");
                    m_was_end_of_chunk_raised = true;
                }
		MS_ASSERT(m_src_edge_of_file_raised || m_was_end_of_chunk_raised);
		/* Send the data(that needs to be ignored) to the client. since it`s EOF/EOC we assume it`s will not be a problem. */
	    }
	    else
	    {
		m_should_send_DTCP_header = header_to_send.drm_info.dtcp_header_info.is_valid;

		/* horizontal client - clear garbage and save garbage size for DWR response */
		if ((m_should_send_tag_header == false) && (m_should_send_DTCP_header == false)) 
		{
		    ClearGarbage(&header_to_send, &m_read_needed_garbage_info);
		}

	    m_src_edge_of_file_raised = false;
		m_was_end_of_chunk_raised = false;
            if(	m_is_chunked_encoding_required == true) 
            {
		/* keep chunk time stamp for later use in case next position need to be sent to client */
		m_last_chunk_time_stamp = header_to_send.first_packet_time_stamp;
                /*in chunked encoding , EOF must be carried with a valid chunk to send.*/
                if(DESTINATION_HEADER_IS_FILE_DONE(header_to_send))
                {
                    XDEBUG_TRACE1_0("In chunked encoding ,received RN with EOF on "); 
                    m_src_edge_of_file_raised = true;
                }
		if ((m_is_persistent_connection == true) && (header_to_send.is_end_of_chunk == true))
		{
		    XDEBUG_TRACE1_0("In chunked encoding ,received RN with end_of_chunk on (end of client request)");
		    m_was_end_of_chunk_raised = true;
		}			
            }

            /* incase the header is bigger then the allowed chunk size for the client, trim the chunk*/
	    if (DESTINATION_HEADER_GET_TOTAL_BYTES(header_to_send) > m_max_chunk_size)
	    {
		/* we want the split point to be before garbage after */
                offset_in_header_to_split = MIN(m_max_chunk_size,(header_to_send.garbage_bytes_before + (header_to_send.packet_bytes_data / 2)) );
		/* round down according to quantum_size */
		offset_in_header_to_split = offset_in_header_to_split - (offset_in_header_to_split % m_chunk_quantum_size);
		
		XDEBUG_WARN1_3("header to send is too big, split the header. header size = %d, m_max_chunk_size = %d, offset_in_header_to_split=%d",
			       DESTINATION_HEADER_GET_TOTAL_BYTES(header_to_send),
			       m_max_chunk_size, 
			       offset_in_header_to_split);
		/* split the header according to m_max_chunk_size*/
		MSUTILS::SplitHeader(&header_to_send,
				     MPEG_PACKET_SIZE,
				     offset_in_header_to_split,
				     &header_to_send,
				     NULL);
	    }
	    
	    m_content_bytes = header_to_send.packet_bytes_data+ 
		header_to_send.garbage_bytes_before +
		header_to_send.garbage_bytes_after;

	    /* for DLNA we need to send DTCP header with data section */	    
	    if(m_should_send_DTCP_header == XTRUE)
	    {		
		network_chunk.m_p_buff = (char*)header_to_send.drm_info.dtcp_header_info.p_buf;
                network_chunk.m_buff_length = header_to_send.drm_info.dtcp_header_info.length;
		ms_status = m_network_chunks.Insert(&network_chunk);
		MS_XERR_AB(ms_status == MS_STATUS_OK);
		m_DTCP_header_length = header_to_send.drm_info.dtcp_header_info.length;
		m_content_bytes += m_DTCP_header_length;		
		XDEBUG_TRACE1_1("adding DTCP header to data section length=%d",m_DTCP_header_length);
	    }

	    XI64Set(&m_last_packet_going_to_be_sent, &(header_to_send.first_packet_number));

	    XDEBUG_TRACE1_2("In ReadNeeded, content length = %d , packet_going_to_be_sent = %s" , 
                            m_content_bytes, 
			    XI64ToChar(&m_last_packet_going_to_be_sent));

	    /* todo: if we send a header - set net_write_content[0] to header and increment net_write_array_size */
	    if(m_should_send_tag_header)
            {
                /* send main block of data */
                header_to_send.sync_number = m_chunk_sync_number;
                /*chunk number is sent to client to map the xcon from server[MSB 2 bytes] and current chunk id[LSB 2 bytes]*/
                header_to_send.chunk_number = (m_p_item->GetXconnection()<<16)+(++m_chunk_number);
                
                m_net_tag_header.ToNetTagHeader(&header_to_send); 		
                
                XDEBUG_TRACE1_2("-MS_NETWORK_SERVER- xcon=0x%x - going to send net tag header %s", 
                                m_p_item->GetXconnection(),MSUTILS::HeaderToString(&header_to_send));
                
                
                if(m_remaining_bytes_to_send != 0 )
                {
                    XDEBUG_WARN1_1("we have leftovers (%d) from perevious call which was canceled. "
                                   "send leftovers to avoid client going out of sync",
                                   m_remaining_bytes_to_send);
                    
                    MS_ASSERT(m_remaining_bytes_to_send <= sizeof(garbage_chunk_buf));
                    network_chunk.m_p_buff = garbage_chunk_buf;
                    network_chunk.m_buff_length = m_remaining_bytes_to_send;
                    ms_status = m_network_chunks.Insert(&network_chunk);
                    MS_XERR_AB(ms_status == MS_STATUS_OK);
                    m_content_bytes += m_remaining_bytes_to_send; 
                }
                
                m_content_bytes+=sizeof(m_net_tag_header); 
                network_chunk.m_p_buff = reinterpret_cast<char*>(&m_net_tag_header);
                network_chunk.m_buff_length = sizeof(m_net_tag_header);
                ms_status = m_network_chunks.Insert(&network_chunk);
                MS_XERR_AB(ms_status == MS_STATUS_OK);
            }

	    network_chunk.m_p_buff = header_to_send.p_src;
	    network_chunk.m_buff_length = header_to_send.num_bytes;
	    ms_status = m_network_chunks.Insert(&network_chunk);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    /* send aux data if exists */
	    if (header_to_send.num_bytes_aux > 0)
	    {
		network_chunk.m_p_buff = header_to_send.p_src_aux;
		network_chunk.m_buff_length = header_to_send.num_bytes_aux;
		ms_status = m_network_chunks.Insert(&network_chunk);
		MS_XERR_AB(ms_status == MS_STATUS_OK);
	    }
	    	    
	    /* change state and write data */
	    FsmSetState(E_NETDEST_FSM_STATE_WAITING_SEND_COMPLETE);
	    
	    XDEBUG_TRACE2_1("writing data to network XCON=%d", m_p_item->GetXconnection());
	    
	    if(m_is_chunked_encoding_required == false)
	    {
		m_p_network_writer->Send(&m_network_chunks);
	    }
	    else /* in chunked encoding mode */
	    {
		m_network_headers.Clear();
		
		if(m_is_fisrt_read_needed_after_response_sent == XFALSE)
		{
		    /* building the headers to be send in the chuncked HTTP response based on the dest content headers */
		    ms_status = ConvertDestContentheaderToNetHeaders(&header_to_send,
		                    &m_network_headers,
		                    NET_LAYER::NETWORK_HEADER::E_SEND_MODE_CHUNK_EXTENSION);
	
		}
		
		m_is_fisrt_read_needed_after_response_sent = XFALSE;
		    
		if (m_app_info_has_to_be_sent)
		{		
		    SYSTEM_STATUS sys_stat = MSM_STATUS_OK;
		    /* building the app_info header */
		    header.m_type = NET_LAYER::E_NETWORK_HEADER_APP_INFO;
		    /* init header's strings to null */
		    memset(&header.u.m_app_info, 0, sizeof(NET_LAYER::NETWORK_HEADER::APP_INFO));

		    header.send_mode = NET_LAYER::NETWORK_HEADER::E_SEND_MODE_CHUNK_EXTENSION;
		    uint32_t length;
		    if (m_app_info.is_cds_id_set)
		    {
			sys_stat = SYSTEMSTRING_GetBytes(m_app_info.cds_id, SYSTEMSTRING_ENCODING_ISO_8859_1, MAX_CDS_ID_LENGTH, &length, (uint8_t*)header.u.m_app_info.cds_id);
			MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));

			/* add null terminator (maybe it is missing...). Note that the returned length must be <= MAX_CDS_ID_LENGTH */
			header.u.m_app_info.cds_id[length] = '\0';
		    }
		    if (m_app_info.is_public_uri_set)
		    {
			sys_stat = SYSTEMSTRING_GetBytes(m_app_info.public_uri, SYSTEMSTRING_ENCODING_ISO_8859_1, MAX_PUBLIC_URI_LENGTH, &length, (uint8_t*)header.u.m_app_info.public_uri);
			MS_ASSERT(SYSTEM_STATUS_IS_OK(sys_stat));

			/* add null terminator (maybe it is missing...). Note that the returned length must be <= MAX_CDS_ID_LENGTH */
			header.u.m_app_info.public_uri[length] = '\0';
		    }
		    if (m_app_info.is_rating_set)
		    {
			snprintf(header.u.m_app_info.rating, MAX_APP_INFO_RATING, "%d", m_app_info.rating);
			header.u.m_app_info.rating[MAX_APP_INFO_RATING] = '\0' ; 
		    }
		    XDEBUG_TRACE1_3("converted APP_INFO to net header. cds_id=%s, public_uri=%s, rating=%s",  
				    header.u.m_app_info.cds_id, header.u.m_app_info.public_uri, header.u.m_app_info.rating);
		    ms_status = m_network_headers.Insert(&header);
		    MS_XERR_AB(ms_status == MS_STATUS_OK);
		    m_app_info_has_to_be_sent  =  false; /*this will make it retry if Insert fails. */
		}
		
		m_p_network_writer->SendHeadersAndChunks(&m_network_headers,
							 &m_network_chunks);
	    }
    }
	    break;
	case E_NETDEST_FSM_STATE_WAITING_SEND_EDGE_OF_FILE_COMPLETE:
	    m_pending_read_info.cached_read_needed = *p_read_needed_info;
	    m_pending_read_info.is_valid = true;
	    break;
	default:
	    MS_ASSERT_ZERO("ReadNeeded at unexpected state");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS NETDEST_FILTER::HandleFsmSendResponseOutOfBand(
    _in_ OUT_OF_BAND_DATA *p_out_of_band_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFsmSendResponseOutOfBand");

    MS_STATUS ms_status = MS_STATUS_OK;
    NET_LAYER::NETWORK_HEADER *p_header;

    if (!m_is_chunked_encoding_required)
    {
	ms_status = MS_STATUS_ERROR;
	MS_ASSERT_ZERO("This event is expected only in chunked encoding mode");
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    
    m_out_of_band_response_callback = p_out_of_band_info->callback;
    
    switch (m_fsm_state)
    {
	case E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED:			    
	    
	    /* mark that we don't need to send the headers again in the chunked headers of this 
	       read needed as they were sent already
	       as part of this first response */	    
	    m_is_fisrt_read_needed_after_response_sent = XTRUE;

	    FsmSetState(E_NETDEST_FSM_STATE_WAITING_OUT_OF_BAND_SEND_COMPLETE);
	    m_p_network_writer->SendHeadersAndChunks(p_out_of_band_info->p_headers,
						     p_out_of_band_info->p_chunks);
            break;
            
	case E_NETDEST_FSM_STATE_WAITING_READ_NEEDED:		
	    /* This is not the first data that's being sent to the client. Thus, the 
	     headers should not include the HTTP response status line and the chunked 
	     encoding header */
	    m_network_headers.Clear();
	    p_out_of_band_info->p_headers->Begin();
	    p_header = p_out_of_band_info->p_headers->GetNext();
	    while(p_header != NULL)
	    {
		if ((p_header->m_type != NET_LAYER::E_NETWORK_HEADER_RESPONSE) && 
		    (p_header->m_type != NET_LAYER::E_NETWORK_HEADER_CHUNKED_ENCODING))
		{
		    m_network_headers.Insert(p_header);
		}
		p_header = p_out_of_band_info->p_headers->GetNext();
	    }

	    m_src_edge_of_file_raised = false;
	    
	    m_is_fisrt_read_needed_after_response_sent = XFALSE;
	    
	    /* change state and write data */
	    FsmSetState(E_NETDEST_FSM_STATE_WAITING_OUT_OF_BAND_SEND_COMPLETE);
	    
	    m_p_network_writer->SendHeadersAndChunks(&m_network_headers,
						     p_out_of_band_info->p_chunks);    
	    break;
	default:
	    MS_ASSERT_ZERO("E_NETDEST_FSM_EVENT_TYPE_SEND_RESPONSE_OUT_OF_BAND "
			   "at unexpected state");
	    m_out_of_band_response_callback(MS_STATUS_ERROR, this->m_p_item);
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/

void NETDEST_FILTER::HandleFsmSendContentCompleteEvent(
    _in_ MS_STATUS    		ms_status,
    _in_ const unsigned int 	bytes_sent)
/*!<
  \Description: Sends a DataWasRead info to the destination describing the
    content that was sent over the network.
  \Parameters:
  \- p_send_content_complete_info : information describing the packets that were sent
    over NET to the client.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFsmSendContentCompleteEvent");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    NETDEST_FSM_EVENT event;
    XULONG      prev_remaining_bytes = 0; 
    bool        should_stall_dwr = false;
    switch (m_fsm_state)
    {
	case E_NETDEST_FSM_STATE_WAITING_SEND_COMPLETE:

            data_was_read_info.bytes_read = bytes_sent; 
	    
	    if (ms_status == MS_STATUS_OK)
	    {
		/* prepare the DataWasRead info */
		if(bytes_sent == m_content_bytes)
		{
		    /* we need to return to the caller with the exact data sent on ReadNeeded. 
		       This means we need substrct the network header size.  */
		    if (m_should_send_tag_header)
		    {
			data_was_read_info.bytes_read -= sizeof(m_net_tag_header);
                        if(m_remaining_bytes_to_send != 0 )
                        {
                            /**/
                            XDEBUG_WARN1_2("m_remaining_bytes_to_send (%d)should be reduced from bytes sent (%d) ",
                                           m_remaining_bytes_to_send,
                                           bytes_sent);
                            
                            data_was_read_info.bytes_read -=m_remaining_bytes_to_send; 
                            m_remaining_bytes_to_send= 0 ; 
                        }
		    }
		    else  
		    {

			if(m_should_send_DTCP_header == XTRUE)
			{
			    XDEBUG_TRACE1_2("Decreasing DTCP length (%d) from bytes_read (%d)",
					    m_DTCP_header_length,
					    data_was_read_info.bytes_read);
			    data_was_read_info.bytes_read -= m_DTCP_header_length;
			    /* in DLNA we sent the garbage to the client as null packets. so no need to add it to the bytes_read */
			}
			else
			{
			    if (GARBAGE_SIZE(m_read_needed_garbage_info) > 0)
			    {
				XDEBUG_TRACE1_2("update bytes_read with the garbage (before=%d, after=%d) that weren't sent to horizontal client", 
						m_read_needed_garbage_info.bytes_before, m_read_needed_garbage_info.bytes_after);
				data_was_read_info.bytes_read += GARBAGE_SIZE(m_read_needed_garbage_info);
				memset(&m_read_needed_garbage_info, 0, sizeof(GARBAGE_INFO));
			    }			    
			}

			if(m_is_chunked_encoding_required == true)
			{
			    if(((m_src_edge_of_file_raised == true) && (IsPlayingLive() == false)) ||  /* PVR content EOF/BOF */
				(m_was_end_of_chunk_raised == true)) /* requested range completed  */
			    {
				/* stalld DWR and wait for client disconnection or new request */
				should_stall_dwr = true;
				WaitForClient(); /* includes change of the state */
			    }
			}  
                    }
		}
		else
		{
		    if (bytes_sent == 0)
		    {
			/* This is a possible race-condition:
			   1.Buffer pump filter pushed a chunk A to be sent over the network to NetDest filter. 
			   2.Upon speed transition , buffer pump tried to cancel chunk A send operation. 
			   3.Cancel command was triggered from buffer pump to NetDest. 
			   4.Netdest moved to canceling state and asynchronously sent an event to the
                             network layer (http_net_layer) . 
			   5.At the same time stage 4 was done , the original chunk A was completely
                             sent over the network and notification from http_net_layer returned to NetDest filter. 
			   6.NetDest returned to BufferPump and moved to a regular state (waiting_read_needed). 
			   7.New chunk B was sent from bufferPump filter to NetDest , 
			   8.NetDest send and event to the network layer 
			   9.On the pipe, a previous cancel operation waited to be read. 
			   10.Network layer returned Canceled without sending anything to the network. 
			      In this case - we wish to send chunk B again. hence, we return DWR with 0 
                              bytes to source, with processing_done=TRUE,
                              so that the source will resend the complete chunk B to netdest. */
			
			XDEBUG_WARN1_2("POSSIBLE RACE CONDITION: content bytes (%d) != bytes_sent (%d). "
                                       "chunk will be pushed again by the source filter",
				       m_content_bytes,
				       bytes_sent);

			data_was_read_info.bytes_read = 0; 
		    }
		    else
		    {
			XDEBUG_WARN1_2("UNEXPECTED when not in canceling state: content bytes (%d) != bytes_sent (%d)",
				       m_content_bytes,
				       bytes_sent);
			MS_ASSERT(bytes_sent == m_content_bytes);


			if(m_should_send_tag_header == true) 
			{
			    MS_ASSERT(m_remaining_bytes_to_send == 0);
			    m_remaining_bytes_to_send = m_content_bytes - bytes_sent;		
			    
			    /* we need to return to the caller with the exact data sent on ReadNeeded. 
			       This means we need substrct the network header size.  */
			    data_was_read_info.bytes_read -= sizeof(m_net_tag_header);
			}
			else
			{
			    XDEBUG_TRACE1_0("When we're working with horizontal client, no need to be synced."); 
			    if (m_read_needed_garbage_info.bytes_before > 0)
			    {
				XDEBUG_TRACE1_1("update bytes_read with the garbage before (=%d) that wan't sent to horizontal client",
						m_read_needed_garbage_info.bytes_before);
				data_was_read_info.bytes_read += m_read_needed_garbage_info.bytes_before;
				memset(&m_read_needed_garbage_info, 0, sizeof(GARBAGE_INFO));
			    }

			}
		    }
		}

		data_was_read_info.processing_done = XTRUE;
		if (should_stall_dwr == false)
		{
		    /* change state */
		    FsmSetState(E_NETDEST_FSM_STATE_WAITING_READ_NEEDED);
		    /* send DataWasRead and wait for the next ReadNeeded */
		    m_p_attached_src->DataWasRead(this,
					      ms_status,
					      &data_was_read_info);
		}
		else 
		{
		    XDEBUG_TRACE1_0("Stall DWR call");
		    /* save dwr info. we dont save ms_status as stalling is relevat only when status is ok */
		    m_stalled_dwr_info = data_was_read_info;
		}
	    }
	    else
	    {
		/* move to error state */
		FsmSetState(E_NETDEST_FSM_STATE_ERROR);

		/* send DataWasRead and wait for the next ReadNeeded */
		m_p_attached_src->DataWasRead(this,
					      ms_status,
					      (SRC_PUSH_DATA_WAS_READ_INFO*)XNULL);
	    }
	    break;
	case E_NETDEST_FSM_STATE_FINAL_CANCELING:

	    /* if in FINAL_CANCELING state - need to close the socket now. Otherwise - move to WAITING_RN state */
	    XDEBUG_TRACE1_1("After canceling - closing session of http_network_writer XCON=%d", m_p_item->GetXconnection());

	    m_p_network_writer->Close();

	    break; 
	case E_NETDEST_FSM_STATE_CANCELING:
	    /* change state */
	    if ((ms_status == MS_STATUS_OK) || (ms_status == MS_STATUS_OPERATION_CANCELED))
	    {
		XDEBUG_TRACE1_0("in CANCELING, received CONTENT_SENT event");
		/* save the remaining-byes that were added to this send-operation from a previous-send, in order to sabract them when calculating the DWR bytes */
		prev_remaining_bytes = m_remaining_bytes_to_send;

		if(bytes_sent != m_content_bytes)
		{
		    if((m_should_send_tag_header == true) && (bytes_sent != 0) ) 
		    {
			m_remaining_bytes_to_send = m_content_bytes - bytes_sent; 
			XDEBUG_WARN1_3("content bytes (%d) != bytes_sent (%d) , save remaining %d",
				       m_content_bytes,
				       bytes_sent,
				       m_remaining_bytes_to_send);
		    }
		    else
		    {
			XDEBUG_TRACE1_0("No need to keep sync as tag header are not used or no data was sent"); 
		    }
		}
		ms_status = MS_STATUS_OK;		
	    }

	    FsmSetState(E_NETDEST_FSM_STATE_WAITING_READ_NEEDED);

	    data_was_read_info.bytes_read = bytes_sent;

	    if (m_should_send_tag_header)
	    {
		/* we need to return to the caller with the exact data sent on ReadNeeded. 
		   This means we need subtract the network header size and the remaining-bytes of the previous-send.  */
		if (prev_remaining_bytes > 0)
		{
		    if (data_was_read_info.bytes_read >= prev_remaining_bytes)
		    {
			data_was_read_info.bytes_read -= prev_remaining_bytes;
		    }
		    else
		    {
			/* only part of the previous remaining bytes was sent (and nothing from the new chunk). hence, report 0 in DWR */
			data_was_read_info.bytes_read = 0;
		    }
		}

		if (data_was_read_info.bytes_read >= sizeof(m_net_tag_header))
		{
		    data_was_read_info.bytes_read -= sizeof(m_net_tag_header);
		}
		else
		{
		    /* only part of the tag-header was sent (and nothing from the new chunk). hence, report 0 in DWR */
		    data_was_read_info.bytes_read = 0;
		}
	    }

	    /* Send DataWasRead with processing done */
	    data_was_read_info.processing_done = XTRUE;
	    data_was_read_info.bytes_read =
		bytes_sent;
	    
	    m_p_attached_src->DataWasRead(this,
					  ms_status,
					  &data_was_read_info);
	    break;
	case E_NETDEST_FSM_STATE_WAITING_SEND_EDGE_OF_FILE_COMPLETE:
	    
	    FsmSetState(E_NETDEST_FSM_STATE_WAITING_READ_NEEDED);

	    if(bytes_sent == m_content_bytes)
	    {
		XDEBUG_TRACE1_0("Done sending eof notification");
		if(m_remaining_bytes_to_send != 0)
		{
		    XDEBUG_WARN1_1("complete sending m_remaining_bytes_to_send (%d)", m_remaining_bytes_to_send);
		    m_remaining_bytes_to_send = 0 ;
		}
	    }
	    else
	    {
		XDEBUG_WARN1_2("UNEXPECTED - sending eof notification was not completed: content bytes (%d) != bytes_sent (%d)",
			       m_content_bytes,
			       bytes_sent);
		MS_ASSERT(bytes_sent == m_content_bytes);
		m_remaining_bytes_to_send = m_content_bytes - bytes_sent;
		/* as eof notification wasn't sent properly */
		m_src_edge_of_file_raised = false;
	    }

	    if (m_pending_read_info.is_valid)
	    {
		XDEBUG_TRACE1_0("Has pending ReadNeeded, firing ReadNeeded event to Fsm");
		m_pending_read_info.is_valid = false;
		event.type = E_NETDEST_FSM_EVENT_TYPE_READ_NEEDED;
		event.data.p_read_needed_info = &(m_pending_read_info.cached_read_needed);
		ms_status = Fsm(event);
		if (ms_status != MS_STATUS_OK)
		{
		    XDEBUG_WARN1_0("Failed to process ReadNeeded");
		    /* send data was read with error status */
		    m_p_attached_src->DataWasRead(this,
						  ms_status,
						  (SRC_PUSH_DATA_WAS_READ_INFO*)XNULL);
		}
		
	    }
	    break;
	case E_NETDEST_FSM_STATE_WAITING_OUT_OF_BAND_SEND_COMPLETE:
	    FsmSetState(E_NETDEST_FSM_STATE_WAITING_READ_NEEDED);
	    m_out_of_band_response_callback(ms_status, this->m_p_item);
	    m_out_of_band_response_callback = NULL;
	    break;

	default:
	    MS_ASSERT_ZERO("Event at unexpected state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::HandleFsmEdgeOfFileCMDEvent(const DEST_CMD_SEND_EDGE_OF_FILE_DATA *p_edge_of_file_data)
/*!<
  \Description: Hadnles edge of file event.
  \Parameters:
  \- p_edge_of_file_data : edge of file info.
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFsmEdgeOfFileCMDEvent");

    XDEBUG_TRACE1_1("In. is_eof=%s", (p_edge_of_file_data->eof==true)? "true":"false");
    switch (m_fsm_state)
    {
	case E_NETDEST_FSM_STATE_WAITING_READ_NEEDED:
	case E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED:
	    if (m_p_network_writer == NULL)
	    {
                XDEBUG_WARN1_1("XCON=%d has no opened net connection. ignoring SRC_REACHED_EDGE_OF_FILE command",
                               m_p_item->GetXconnection());
            }
	    else
	    {
		if(m_should_send_tag_header == true)
		{
		    HandleEofSentThroughTagHeader(p_edge_of_file_data->eof); 
		}
		else if(m_is_chunked_encoding_required) 
		{
		    if (m_src_edge_of_file_raised == false)
		    {
			XDEBUG_TRACE1_0("In chunked encoding ,received SRC_REACHED_EDGE_OF_FILE command");
			m_src_edge_of_file_raised = true;
			
			if (p_edge_of_file_data->should_dest_sent_next_position == true)
			{
			    CalcNextPositionAndSendToHorizontalClient();
			}
			else
			{
			    if (IsPlayingLive() == false) /* PVR */
			    {
				MS_ASSERT_ZERO("ignoring EOF command on PVR content while communicate with horizontal client."
					       " we can wait for client disconnect/new request only when stalling DWR!!");
			}
			    else
			    {
				XDEBUG_TRACE1_0("ignoring EOF command on live content");
			    }
			}
		    }
		}
		else
		{
		    /* Ignoring. in error state */
		    XDEBUG_TRACE1_0("strange , tag header , nor chunked encoding is defined. ....");
		}
	    }
	    break;
	case E_NETDEST_FSM_STATE_WAITING_SEND_EDGE_OF_FILE_COMPLETE:
	    /* Ignoring. An edge of file notification is being sent */
	    XDEBUG_TRACE1_0("Ignoring, already sending an edge of file notification");
	    break;
	case E_NETDEST_FSM_STATE_ERROR:
	    /* Ignoring. in error state */
	    XDEBUG_TRACE1_0("Ignoring, in error state");
	    break;
	case E_NETDEST_FSM_STATE_WAITING_SEND_COMPLETE:
	case E_NETDEST_FSM_STATE_CANCELING:
	case E_NETDEST_FSM_STATE_FINAL_CANCELING:
	    /* Ignoring. Cannot execute the command */
	case E_NETDEST_FSM_STATE_INVALID:
	case E_NETDEST_FSM_STATE_IDLE:
	case E_NETDEST_FSM_STATE_WAITING_FOR_OPEN:
	case E_NETDEST_FSM_STATE_WAITING_CLIENT_DISCONNECTION:
                case E_NETDEST_FSM_STATE_WAITING_OUT_OF_BAND_SEND_COMPLETE:
	case E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_TO_ARRIVE:
	case E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_PROCESSING:
	case E_NETDEST_FSM_STATE_SENDING_RESPONSE_BEFORE_CLOSING:
	case E_NETDEST_FSM_STATE_WAITING_SEND_ERROR_RESPONSE_COMPLETE:
	case E_NETDEST_FSM_STATE_CANCELING_WAIT_SEND_ERROR_RESPONSE_COMPLETE:
	case E_NETDEST_FSM_STATE_CLIENT_REQUEST_COMPLETED:
	case E_NETDEST_FSM_STATE_SOCKET_IS_BEING_CLOSED_BY_OTHER_THREAD:
	case E_NETDEST_FSM_STATE_LAST:
	    MS_ASSERT_ZERO("unexpected state");
	    break;
    }
    return;
}

void NETDEST_FILTER::HandleEofSentThroughTagHeader(bool is_eof)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleEofSentThroughTagHeader");
    MS_STATUS ms_status;
    DEST_CONTENT_HEADER header_to_send;
    static char garbage_chunk_buf[188*2048] ; 
    NET_LAYER::NETWORK_CHUNK network_chunk;
    if ( m_src_edge_of_file_raised == false)
    {
        memset(&header_to_send,0,sizeof(header_to_send));
        m_content_bytes = 0;
        /* send main block of data */
        header_to_send.sync_number = m_chunk_sync_number;
        
        /*chunk number is sent to client to map the xcon from server[MSB 2 bytes] and current chunk id[LSB 2 bytes]*/
        header_to_send.chunk_number = (m_p_item->GetXconnection()<<16)+(++m_chunk_number);
        if (is_eof)
        {
            header_to_send.is_end_of_file = XTRUE;
            header_to_send.is_begin_of_file = XFALSE;
        }
        else
        {
            header_to_send.is_end_of_file = XFALSE;
            header_to_send.is_begin_of_file = XTRUE;
        }
        m_network_chunks.Clear();
        m_net_tag_header.ToNetTagHeader(&header_to_send); 
        
        if(m_remaining_bytes_to_send != 0 )
        {
            XDEBUG_WARN1_1("we have leftovers (%d) from perevious call which was canceled. "
                           "send leftovers to avoid client going out of sync",
                           m_remaining_bytes_to_send);
            MS_ASSERT(m_remaining_bytes_to_send <= sizeof(garbage_chunk_buf));
            network_chunk.m_p_buff = garbage_chunk_buf;
            network_chunk.m_buff_length = m_remaining_bytes_to_send;
            ms_status = m_network_chunks.Insert(&network_chunk);
            MS_XERR_AB(ms_status == MS_STATUS_OK);
            m_content_bytes += m_remaining_bytes_to_send; 
        }
        /*ilya need condition here?*/
        m_content_bytes+=sizeof(m_net_tag_header); 
        network_chunk.m_p_buff = reinterpret_cast<char*>(&m_net_tag_header);
        network_chunk.m_buff_length = sizeof(m_net_tag_header);
        ms_status = m_network_chunks.Insert(&network_chunk);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
	
        FsmSetState(E_NETDEST_FSM_STATE_WAITING_SEND_EDGE_OF_FILE_COMPLETE);
        XDEBUG_TRACE2_1("writing data to network XCON=%d", m_p_item->GetXconnection());    
        /*as we're about to send the tag header containing the edge information ,
          prevent from other command to be sent again. */
        m_src_edge_of_file_raised = true;
        m_p_network_writer->Send(&m_network_chunks);        
    }
XDEBUG_EXIT_POINT:
    return;
}

/** 
 * @brief send next position to horizontal client as result of PMT change.
 *        When calculate the next position we need to distinguish several cases:
 *        case 1: PMT change as result of seek operation (the client jump to position with
 *                different PMT than the last position). In this case the next position will
 *                be the same position the client requested for. in this case there is no data to sent.
 *        case 2: PMT change while streaming PVR content. In this case we need to calculate the
 *                next position after the PMT change.
 *        case 3: PMT change while streaming live content. In this case there is no position to
 *                calculate and the string "live" will be sent to client.
 *
 *        the sending will be done via static function of http_net_layer (and not m_p_network_writer!!),
 *        that will be responsible to close the socket. so from this point, netdest should avoid any further 
 *        operation on the socket (e.g. closing it when CloseConnection is called)
 *
 * @temporal asynchronous
 * @sa 
 */
void NETDEST_FILTER::CalcNextPositionAndSendToHorizontalClient()
{
    XDEBUG_DEFINE_FUNC_INFO("CalcNextPositionAndSendToHorizontalClient");
    NET_LAYER::NETWORK_HEADER::TUNE_TO_INFO   tune_to_info;
    ITEM_VARIABLE               item_var;
    int                          socket_fd = m_socket_fd;
    HTTPSERVER_API_Connection_t  httpserver_handle = m_httpserver_handle;
    NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_response_headers = NULL;
    
    /* init X-HN-AppInfo header */
    memset(&tune_to_info, 0, sizeof(NET_LAYER::NETWORK_HEADER::TUNE_TO_INFO));
        
    /* no data was sent to client yet. we still need to send response */
    if (m_fsm_state == E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED) /* case 1 */
    {
	/* query item for the last seek position */
	m_p_item->GetVariable(E_ITEM_VAR_TYPE_SEEK_POSITION, &item_var);

	tune_to_info.type = NET_LAYER::NETWORK_HEADER::E_TUNE_TO_TYPE_POS;
	tune_to_info.pos_in_sec = m_p_item->ConvertShrecTimeToVfile(item_var.u.seek_pos.time_pos)/1000;
	
	XDEBUG_TRACE1_1("PMT changed as result of seek operation. next position is the client's "
			"requested position. next_pos_in_sec = %lu", tune_to_info.pos_in_sec);

	/* get the response headers that need to be sent */
	GetItem()->GetVariable(
	    E_ITEM_VAR_TYPE_GET_REQUEST_RESPONSE_HEADERS,
	    &item_var);
	MS_ASSERT(item_var.u.get_request_response_headers.p_header_list != NULL);
	/* copy header list */
	m_network_headers = *item_var.u.get_request_response_headers.p_header_list;
	p_response_headers = &m_network_headers;
	
    }
    else /* we already sent data to client */
    {
	if (IsPlayingLive() == false) /* case 2 */
	{
	    MS_ASSERT(WAS_XI64_SET(m_last_chunk_time_stamp) == true);
	    
	    tune_to_info.type = NET_LAYER::NETWORK_HEADER::E_TUNE_TO_TYPE_POS;    
	    tune_to_info.pos_in_sec = (m_p_item->ConvertShrecTimeToVfile(m_last_chunk_time_stamp)/1000) +
		NextPosSafetyMarginInSec;

	    XDEBUG_TRACE1_2("PMT changed while playing PVR. next position is last sent chunk time stamp + safety margin of %d sec."
			    "next_pos_in_sec = %lu", NextPosSafetyMarginInSec, tune_to_info.pos_in_sec);
	}
	else /* case 3 */
	{
	    XDEBUG_TRACE1_0("PMT changed while playing live. next position is live position");
	    tune_to_info.type = NET_LAYER::NETWORK_HEADER::E_TUNE_TO_TYPE_LIVE;
	}
    }

    /* from this point netdest should avoid further operation on the socket.
       see comment above (on the function) */
    FsmSetState(E_NETDEST_FSM_STATE_SOCKET_IS_BEING_CLOSED_BY_OTHER_THREAD);
    m_socket_fd = -1;
    m_httpserver_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;

    /* send the header as part of zero chunk */
    HTTP_NET_LAYER::SendZeroChunkAndClose(
	httpserver_handle, 
	socket_fd,
	WaitForDisconnectionTimeout,
	p_response_headers,
	&tune_to_info);	

    return;
}
/*---------------------------------------------------------------------------*/
MS_STATUS NETDEST_FILTER::ConvertDestContentheaderToNetHeaders(_in_ const DEST_CONTENT_HEADER *p_dest_content_header,
							       _in_ NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_network_headers,
							       NET_LAYER::NETWORK_HEADER::SEND_MODE send_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertDestContentheaderToNetHedaers");
    
    MS_STATUS 			ms_status = MS_STATUS_OK;
    NET_LAYER::NETWORK_HEADER 	header;

    header.send_mode = send_mode;
    
    if(p_dest_content_header->drm_info.sub_license_info.is_valid == XTRUE)    
    {
	XDEBUG_TRACE1_0("converting sub_license to net header");

	header.m_type = NET_LAYER::E_NETWORK_HEADER_DRM_SUB_LICENSE;
	
	/* the sub license definition in the dest content header holds a buffer (rather than only poointer), 
	   so in order to be sure the data is not allocated on the stack we are copying it to a member buffer (on the heap)*/
	memcpy(m_drm_sub_licens_header_buffer,
	       p_dest_content_header->drm_info.sub_license_info.info,
	       p_dest_content_header->drm_info.sub_license_info.length);
	
	header.u.m_drm_sub_license.p_buf = m_drm_sub_licens_header_buffer;	    
	header.u.m_drm_sub_license.length = p_dest_content_header->drm_info.sub_license_info.length;
	
	ms_status = p_network_headers->Insert(&header);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
	
    }

    if(p_dest_content_header->drm_info.raw_license_info.is_valid == XTRUE)
    {
	XDEBUG_TRACE1_0("converting raw_license to net header");
	
	header.m_type = NET_LAYER::E_NETWORK_HEADER_DRM_LICENSE;
	
	header.u.m_drm_license.p_buf  = (char*)p_dest_content_header->drm_info.raw_license_info.p_buf;	    
	header.u.m_drm_license.length = p_dest_content_header->drm_info.raw_license_info.length;
	
	ms_status = p_network_headers->Insert(&header);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    if(p_dest_content_header->drm_info.iv_info.is_valid == XTRUE)
    {
	XDEBUG_TRACE1_0("converting drm iv to net header");
	
	header.m_type = NET_LAYER::E_NETWORK_HEADER_DRM_IV;
	
	header.u.m_drm_iv.p_buf  = (char*)p_dest_content_header->drm_info.iv_info.p_buf;	    
	header.u.m_drm_iv.length = p_dest_content_header->drm_info.iv_info.length;
	
	ms_status = p_network_headers->Insert(&header);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::NetworkWriterCallback(NET_LAYER::NET_NFY_INFO *p_info)
/*!<
  \Description: Callback from NET_LAYER when a request is complete.
  \Parameters:
  \- p_info
  \Returns:
    \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetworkWriterCallback");

    NETDEST_FSM_EVENT 		event;
    MS_STATUS 			ms_status = MS_STATUS_OK;
    ITEM_VARIABLE 		item_var;
    NET_LAYER::NETWORK_HEADER 	header;
    bool                        is_get_method;
    NETDEST_FILTER* 	p_netdest = (NETDEST_FILTER*)p_info->p_user_data;
    MS_ASSERT(p_netdest != XNULL);

    switch(p_info->tag)
    {
	case NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE:
	    /* assert that we are in proper state (waiting for open to complete) */
	    MS_ASSERT(p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_FOR_OPEN);
	    XDEBUG_TRACE1_1("-MS_NETWORK_SERVER- xcon=0x%x - net_layer Open done",p_netdest->m_p_item->GetXconnection());
	    
	    /* for the basic protocol version (usually - horizontal client) - don't send the response now, 
	       but only when receiving a first chunk of data (to enable some validity check on the client's requested position). */
	    if (p_netdest->m_should_respond_on_first_chunk)
	    {
		p_netdest->FsmSetState(E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED);
		CONNECTION_OPENED_CB connection_opened_cb; 
		/*call to item's callback function and assignnull to this member  */
		connection_opened_cb = p_netdest->m_open_connection_done_cb;
		p_netdest->m_open_connection_done_cb  = NULL;
		connection_opened_cb(p_info->ms_status, p_netdest->m_p_item);
	    }
	    else
	    {
		p_netdest->m_network_headers.Clear();
		header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
		header.u.m_response_status = MS_STATUS_OK;
		ms_status = p_netdest->m_network_headers.Insert(&header);
		MS_XERR_AB(ms_status == MS_STATUS_OK);
		
		p_netdest->GetItem()->GetVariable(
		    E_ITEM_VAR_TYPE_MS_PROTOCOL_VERSION,
		    &item_var);

		/* @tbd need to change variable to have also command/data*/
		header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_PROTOCOL_VERSION;	
		header.u.m_protocol_version =   item_var.u.ms_protocol_version.ms_protocol_version; 
		ms_status = p_netdest->m_network_headers.Insert(&header);
		MS_XERR_AB(ms_status == MS_STATUS_OK);

		if(p_netdest->m_is_chunked_encoding_required)
		{
		    header.m_type = NET_LAYER::E_NETWORK_HEADER_CHUNKED_ENCODING;
		    ms_status = p_netdest->m_network_headers.Insert(&header);
		    MS_XERR_AB(ms_status == MS_STATUS_OK);
		}

		p_netdest->m_p_network_writer->Send(&p_netdest->m_network_headers);
	    }
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_SEND_DONE:
	    XDEBUG_TRACE1_1("xcon=0x%x - Data send done",p_netdest->m_p_item->GetXconnection()); 
	    MS_ASSERT((p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_SEND_COMPLETE) ||
		      (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_CANCELING) || 
		      (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_FINAL_CANCELING) ||
		      (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_SEND_EDGE_OF_FILE_COMPLETE) ||
		      (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_OUT_OF_BAND_SEND_COMPLETE));

	    /* On network-error - raise error */
	    if ((p_info->ms_status != MS_STATUS_OK) && 
		(p_info->ms_status != MS_STATUS_OPERATION_CANCELED) )
	    {
		XDEBUG_TRACE1_2("-MS_NETWORK_SERVER- xcon=0x%x - Got error from network: %d", p_netdest->m_p_item->GetXconnection(),p_info->ms_status);
		event.type = E_NETDEST_FSM_EVENT_TYPE_CONTENT_SENT;
		event.ms_status = p_info->ms_status;
		event.data.bytes_sent = 0;
	    }
	    else
	    {
		XI64Set(&(p_netdest->m_last_packet_sent), &(p_netdest->m_last_packet_going_to_be_sent));
		event.type = E_NETDEST_FSM_EVENT_TYPE_CONTENT_SENT;
		event.ms_status = MS_STATUS_OK;
		event.data.bytes_sent = p_info->actual_size;
	    }
	    
	    ms_status = p_netdest->Fsm(event);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    break;

	case NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE:
	    XDEBUG_TRACE1_1("-MS_NETWORK_SERVER- xcon=0x%x - net_layer Close done",p_netdest->m_p_item->GetXconnection()); 
	    p_netdest->ResetAfterClose();
	    CONNECTION_CLOSED_CB connection_closed_cb; 
	    /*call to item's callback function and assignnull to this member  */
	    connection_closed_cb = p_netdest->m_close_connection_done_cb;
	    p_netdest->m_close_connection_done_cb  = NULL;
	    connection_closed_cb(p_info->ms_status, p_netdest->m_p_item);
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE:
	    XDEBUG_TRACE1_1("-MS_NETWORK_SERVER- xcon=0x%x - Send header done",p_netdest->m_p_item->GetXconnection()); 
	    /* assert that we are in proper state (waiting for open to complete) */
	    MS_ASSERT((p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_FOR_OPEN) ||
		      (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED) ||
		      (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_SENDING_RESPONSE_BEFORE_CLOSING) ||
		      (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_SEND_ERROR_RESPONSE_COMPLETE)||
		      (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_CANCELING_WAIT_SEND_ERROR_RESPONSE_COMPLETE));
	    
	    if (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_FOR_OPEN)
	    {
		p_netdest->FsmSetState(E_NETDEST_FSM_STATE_WAITING_READ_NEEDED);
		CONNECTION_OPENED_CB connection_opened_cb; 
		/*call to item's callback function and assignnull to this member  */
		connection_opened_cb = p_netdest->m_open_connection_done_cb;
		p_netdest->m_open_connection_done_cb  = NULL;
		connection_opened_cb(p_info->ms_status, p_netdest->m_p_item);
	    }
	    else if (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED)
	    {
		p_netdest->FsmSetState(E_NETDEST_FSM_STATE_WAITING_READ_NEEDED);
		if (p_netdest->m_pending_read_info.is_valid)
		{
		    XDEBUG_TRACE1_0("Has pending ReadNeeded, firing ReadNeeded event to Fsm");
		    p_netdest->m_pending_read_info.is_valid = false;
		    event.type = E_NETDEST_FSM_EVENT_TYPE_READ_NEEDED;
		    event.data.p_read_needed_info = &(p_netdest->m_pending_read_info.cached_read_needed);
		    ms_status = p_netdest->Fsm(event);

		    if (ms_status != MS_STATUS_OK)
		    {
			XDEBUG_WARN1_0("Failed to process ReadNeeded");
			/* send data was read with error status */
			p_netdest->m_p_attached_src->DataWasRead(p_netdest,
								 ms_status,
								 (SRC_PUSH_DATA_WAS_READ_INFO*)XNULL);
		    }		    
		}
		else
		{
		    MS_ASSERT_ZERO("No valid ReadNeeded info found. This is unexpected...");
		}
	    }
	    else if (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_SENDING_RESPONSE_BEFORE_CLOSING)
	    {
		XDEBUG_TRACE1_0("Sent a response. Now closing");
		p_netdest->m_p_network_writer->Close();
	    }
	    else if (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_CANCELING_WAIT_SEND_ERROR_RESPONSE_COMPLETE)
	    {
		XDEBUG_TRACE1_0("Canceling - done sending error response to client on persisrent connection."
				" issue DWR with the stalled data");
		/* once we sent chunk 0 to client, no additional data should be sent to client on the current socket */
		p_netdest->FsmSetState(E_NETDEST_FSM_STATE_CLIENT_REQUEST_COMPLETED);
		p_netdest->m_p_attached_src->DataWasRead(p_netdest,
							 MS_STATUS_OK,
							 &p_netdest->m_stalled_dwr_info);
	    }
	    else if (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_SEND_ERROR_RESPONSE_COMPLETE)
	    {
		XDEBUG_TRACE1_0("Done sending error response to client on persisrent connection. wait for new request");
		p_netdest->WaitForClient(); /* includes change of the state */
	    }
	    else
	    {
		/* just to suppress MISRA.IF.NO_ELSE warning */
	    }
	    break;
	case NET_LAYER::E_NET_NFY_TYPE_CANCEL_DONE:
	    XDEBUG_TRACE1_1("-MS_NETWORK_SERVER- xcon=0x%x - Operation calceled",p_netdest->m_p_item->GetXconnection()); 
            break; 
	case NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE:
	    MS_ASSERT((p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_CLIENT_DISCONNECTION) ||
		      (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_TO_ARRIVE) ||
		      (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_CANCELING));

	    XDEBUG_TRACE1_3("-MS_NETWORK_SERVER- xcon=0x%x - Waiting for client done. status %d. FSM state %s",
                            p_netdest->m_p_item->GetXconnection(),
			    MS_COMMON::StatusToString(p_info->ms_status), 
			    NetDestFsmStateToString(p_netdest->m_fsm_state));
	    
	    /* WAITING_CLIENT_DISCONNECTION or CANCELING of it */
	    if ((p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_CLIENT_DISCONNECTION) ||
		((p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_CANCELING) && 
		 (p_netdest->m_is_persistent_connection == false)))
	    {
	    /* reset the network timeout back to the origin value */
	    p_netdest->m_p_network_writer->SetSendRecvTimeout(-1);

		/* once we sent chunk 0 to client, no additional data should be sent to client on the current socket */
		p_netdest->FsmSetState(E_NETDEST_FSM_STATE_CLIENT_REQUEST_COMPLETED);
		
		if ((p_info->ms_status != MS_STATUS_NETWORK_SOCKET_ERROR) &&
		    (p_info->ms_status != MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED) &&
		    (p_info->ms_status != MS_STATUS_NETWORK_TIMED_OUT) &&
		    (p_info->ms_status != MS_STATUS_OPERATION_CANCELED))
	    {
		/* Not expected. valid data was received. How come??? */
		    XDEBUG_WARN1_0("Recevied data from client while waiting for disconnection. "
				   "ignoring as persistent connection is not supported");
		    p_info->ms_status = MS_STATUS_NETWORK_ERROR;
		}
		
		if (p_info->ms_status == MS_STATUS_OPERATION_CANCELED)
		{
		    /* issue stalled DWR ?? */
                    p_netdest->m_p_attached_src->DataWasRead(p_netdest,
                                                             MS_STATUS_OK,
                                                             &p_netdest->m_stalled_dwr_info);
		}
		else
		{
		    /* send data was read with error status */
                    p_netdest->m_p_attached_src->DataWasRead(p_netdest,
                                                             p_info->ms_status,
                                                             (SRC_PUSH_DATA_WAS_READ_INFO*)XNULL);
		}
	    }
	    else /* WAITING_NEW_REQUEST_TO_ARRIVE or CANCELING of it */
	    {
		if (p_netdest->m_fsm_state == E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_TO_ARRIVE)
		{
		    if ((p_info->ms_status != MS_STATUS_NETWORK_SOCKET_ERROR) &&
			(p_info->ms_status != MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED))
		    {
			p_netdest->FsmSetState(E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_PROCESSING);
			/* validate method type is GET */
			is_get_method = p_netdest->IsGetRequest(&p_netdest->m_network_headers);

			if ((p_info->ms_status == MS_STATUS_OK) && (is_get_method == true))
			{
			    p_netdest->HandleNewNetRequest();
			}
			else
			{
			    XDEBUG_ERR1_2("Got a bad request from client. ms_status = %s. is GET method = %d",
					  MS_COMMON::StatusToString(p_info->ms_status), is_get_method);
			    p_netdest->ProcessGetRequestDoneCallback(MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST, p_netdest);	
			}
		    }
		    else
		    {
			XDEBUG_ERR1_1("Receiving new request from client failed with status %s. issue DWR with error", 
				      MS_COMMON::StatusToString(p_info->ms_status));
			p_netdest->FsmSetState(E_NETDEST_FSM_STATE_ERROR);
			p_netdest->m_p_attached_src->DataWasRead(p_netdest,
								 p_info->ms_status,
								 (SRC_PUSH_DATA_WAS_READ_INFO*)XNULL);
		    }
		}
		else /* CANCELING */
		{
		    if ((p_info->ms_status != MS_STATUS_NETWORK_SOCKET_ERROR) &&
			(p_info->ms_status != MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED) &&
			(p_info->ms_status != MS_STATUS_OPERATION_CANCELED))
		    {
			XDEBUG_TRACE1_0("Receiving new request from client while canceling. "
					"ignore request and send IP_ERR_GONE response to the client");
			p_netdest->FsmSetState(E_NETDEST_FSM_STATE_CANCELING_WAIT_SEND_ERROR_RESPONSE_COMPLETE);
			p_netdest->PersistentConnectionSendErrorResponse(MS_STATUS_NETWORK_IP_ERR_GONE);
                    }
                    else
                    {
			/* once we sent chunk 0 to client, no additional data should be sent to client on the current socket */
			p_netdest->FsmSetState(E_NETDEST_FSM_STATE_CLIENT_REQUEST_COMPLETED);
			/* issue stalled DWR */
			p_netdest->m_p_attached_src->DataWasRead(p_netdest,
								 MS_STATUS_OK,
								 &p_netdest->m_stalled_dwr_info);
                    }	    
		}
	    }
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_SET_OPT_DONE:
	    XDEBUG_TRACE1_0("Set opt done. "); 

	    /* the m_socket_set_cb should be not NULL only when the last SetOpt operation was for socket priority */
	    if(p_netdest->m_socket_set_cb != NULL )
	    {
		NET_DEST_SOCKET_SET_CB 	temp_cb = p_netdest->m_socket_set_cb;

		/* signal that the operation is done*/
		p_netdest->m_socket_set_cb = NULL;
		
		temp_cb(p_info->ms_status,
			p_netdest->m_p_set_socket_suer_data);
		
	    }
	    break; 

	case NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_RECV_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_ERROR:
	case NET_LAYER::E_NET_NFY_TYPE_INVALID:
	case NET_LAYER::E_NET_NFY_TYPE_LAST:
	    XDEBUG_WARN1_1("-MS_NETWORK_SERVER- xcon=0x%x - illegal notification from writer",p_netdest->m_p_item->GetXconnection());
	    break;
    }
    
XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::ClearGarbage(
    _in_out_ DEST_CONTENT_HEADER *p_header,
    _out_ GARBAGE_INFO            *p_garbage_info)
/*!<
  \Description: Clears garbage before and after from the given ReadNeeded
    info and updates all pointer accordingly.
  \Parameters:
    p_header : the ReadNeeded info to remove the garbage from.
    p_garbage_info : save the garbage info
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ClearGarbage");

    uint32_t garbage_before;
    uint32_t garbage_after;

    XDEBUG_TRACE1_2("clear Garbage from header. garbage_bytes_before = %d, garbage_bytes_after = %d", 
		    p_header->garbage_bytes_before, p_header->garbage_bytes_after);

    XDEBUG_TRACE1_1("-WP2557_DEBUG-  header = %s",
		    MSUTILS::HeaderToString(p_header));

    
    MSUTILS::GetSrcGarbageBytesFromHeader(p_header,
					  &garbage_before,
					  &garbage_after);

    /* clean garbage before if needed */
    if (garbage_before > 0)     
    {
	XDEBUG_TRACE1_2("-WP2557_DEBUG- got garbage_before = %d on SRC, decreasing from num_bytes = %lu and moving p_src ",
			garbage_before,
			p_header->num_bytes);
	/* reduce the bytes of the garbage and update the start address */
	p_header->num_bytes -= garbage_before;
	p_header->p_src += garbage_before;
    }
    /* clean the garbage after if needed */
    if (garbage_after > 0)
    {		
	XDEBUG_TRACE1_2("-WP2557_DEBUG- got garbage_after = %d on SRC, decreasing from num_bytes = %lu ",
			garbage_after,
			p_header->num_bytes);   
	/* reduce the garbage bytes from the first chunk */
	p_header->num_bytes -=  garbage_after;
    }
    MSUTILS::GetAuxGarbageBytesFromHeader(p_header,
                                          &garbage_before,
                                          &garbage_after);

    /* clean garbage before if needed */
    if (garbage_before > 0)
    {
	XDEBUG_TRACE1_2("-WP2557_DEBUG- got garbage_before = %d on AUX, decreasing from num_bytes_aux = %lu and moving p_src_aux ",
			garbage_before,
			p_header->num_bytes_aux);
	    
	/* reduce the garbage bytes from the second chunk */
	p_header->num_bytes_aux -= garbage_before;
	p_header->p_src_aux     += garbage_before;
    }
    /* clean the garbage after if needed */
    if (garbage_after > 0)
    {
	XDEBUG_TRACE1_2("-WP2557_DEBUG- got garbage_after = %d on AUX, decreasing from num_bytes_aux = %lu ",
                        garbage_after,
                        p_header->num_bytes_aux);
	p_header->num_bytes_aux -= garbage_after;
    }

    p_garbage_info->bytes_before = p_header->garbage_bytes_before;
    p_garbage_info->bytes_after = p_header->garbage_bytes_after;
    p_header->garbage_bytes_before = 0;
    p_header->garbage_bytes_after = 0;
}

/** 
 * @brief tells whether we're playing live content according to item var RECORD_TARGET_INFO 
 * 
 * @return true or false 
 * 
 * @temporal immediate
 */
bool NETDEST_FILTER::IsPlayingLive()
{ 
    ITEM_VARIABLE               item_var;

    /* get content target type (live or playback) */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_RECORD_TARGET_INFO,
                          &item_var);
    return (item_var.u.record_target_info.record_target_type == E_ITEM_RECORD_TARGET_TYPE_RB);
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::WaitForClient()
/*!<
  \Description: This function should be called when communicating with horizontal client,
               after:
	       1. sending the last chunk (zero chunk, indicating EOF) to him.
	       2. receiving bad request on persisent connection and sending back error response.
	       This function triggers a read operation on the socket in order to detect disconnection 
	       or new request from the client. When the client disconnects (or timeout occurs) or new request arrives,
	       an appropraite DWR is returned to the source filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("WaitForClient");
    bool  should_wait_disconnection = true;
    /* This function should not be called only the following states */
    MS_ASSERT((m_fsm_state == E_NETDEST_FSM_STATE_WAITING_SEND_COMPLETE) ||
	      (m_fsm_state == E_NETDEST_FSM_STATE_WAITING_SEND_ERROR_RESPONSE_COMPLETE));
    
    if (m_is_persistent_connection == true)
    {
	/* at this point, request on persistent connection will be allowed only in normal speed */
	if (is_playing_normal_speed == true)
	{
	    XDEBUG_TRACE1_1("Waiting for client's new request on persistent connection. XCON=%d", m_p_item->GetXconnection());
	    FsmSetState(E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_TO_ARRIVE);
	    should_wait_disconnection = false;
	}
	else
	{
	    XDEBUG_WARN1_0("We're not playing in mormal speed. At this point request on persistent "
			   "connection will be allowed only in normal speed.");
	}
    }

    if (should_wait_disconnection == true)
    {
	XDEBUG_TRACE1_1("Waiting for client disconnection. XCON=%d", m_p_item->GetXconnection());
    /* timeout for recv commands in milli */
    m_p_network_writer->SetSendRecvTimeout(WaitForDisconnectionTimeout);
    FsmSetState(E_NETDEST_FSM_STATE_WAITING_CLIENT_DISCONNECTION);
    }
    
    /* do recv on the socket (includes sending chunk 0) 
       (using headers container, because no check is done on the input param in this case. 
       It is usedas output param only)
    */
    m_p_network_writer->Recv(&m_network_headers);
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::HandleNewNetRequest()
/*!<
  \Description: This function should be called when communicating with horizontal client,
               after receiving new request from him (on persistent connection).
	       This function call item a-sync function for processing the request.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNewNetRequest");
    REQUEST_INFO request_info;

    MS_ASSERT(m_fsm_state == E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_PROCESSING);

    XDEBUG_TRACE1_0("processing GET request on persisrent connection via item function");
    request_info.receive_type = E_REQUEST_RECEIVE_TYPE_PERSISTENT_CONNCTION;
    request_info.u.p_request_header_list = &m_network_headers;
    request_info.method_type = E_NETWORK_REQ_METHOD_TYPE_GET;
    request_info.should_support_speed_change = false;
    m_p_item->ProcessHorizontalClientRequest(&request_info, ProcessGetRequestDoneCallback, this);
}

/*---------------------------------------------------------------------------*/
bool NETDEST_FILTER::IsGetRequest(
    _in_ NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_request_header_list)
/*!<
  \Description: check whether the given request is GET or not
  \*---------------------------------------------------------------------------*/
{
    XULONG    i;
    MSCPP::NET_LAYER::NETWORK_HEADER *p_header;
    bool is_get = false;

    p_request_header_list->Begin();
    for (i=0; i < p_request_header_list->Size(); i++)
    {
        p_header = p_request_header_list->GetNext();
        if (p_header->m_type == NET_LAYER::E_NETWORK_HEADER_REQUEST_URL)
        {
	    if (p_header->u.m_request_info.type ==  NET_LAYER::E_NETWORK_HEADER_REQUEST_TYPE_GET)
	    {
		is_get = true;
	    }
	    break;
        }
    }
    return is_get;
}

#undef STAT
#define  STAT Static
/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::ProcessGetRequestDoneCallback(_in_ MS_STATUS ms_status,_in_ void * p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ProcessGetRequestDoneCallback");
    NETDEST_FILTER*     p_netdest = (NETDEST_FILTER*)p_user_data;
    ITEM_VARIABLE                item_var;
    SRC_CMD cmd;
    
    if (p_netdest->m_was_process_request_canceled == false)
    {
	if (ms_status == MS_STATUS_OK) 
	{
	    XDEBUG_TRACE1_0("Process client request completed. issue DWR with the stalled data and then"
			    " send command to rangr_limiter filter with the new range");
	
	    /* note: we first issue DWR to insure the buffering is resumed (buffer pump issue Read call),
	       so when the range info command is sent, range_limiter filrer already stalling the Read call*/

	    /* issue the stalled DWR */
	    p_netdest->FsmSetState(E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED);
	    p_netdest->m_p_attached_src->DataWasRead(p_netdest,
						     MS_STATUS_OK,
						     &p_netdest->m_stalled_dwr_info);
	    /* send command */
	    p_netdest->m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_GET_REQUEST_RANGE_INFO,
		&item_var);
	    cmd.tag = E_SRC_CMD_RANGE_INFO;
	    cmd.data.range_info.range = item_var.u.get_request_range_info.range_info;
	    p_netdest->m_p_attached_src->Command(p_netdest, &cmd);
	}
	else
	{
	    XDEBUG_ERR1_1("Process client request failed. sending error response to client with status %s",
			    MS_COMMON::StatusToString(ms_status));
	    p_netdest->FsmSetState(E_NETDEST_FSM_STATE_WAITING_SEND_ERROR_RESPONSE_COMPLETE);
	    p_netdest->PersistentConnectionSendErrorResponse(ms_status);
	}
    }
    else
    {   
	/* reset flag*/
	p_netdest->m_was_process_request_canceled = false;

	XDEBUG_TRACE1_0("operation was canceled. ignore request and send IP_ERR_GONE response to the client");
	p_netdest->FsmSetState(E_NETDEST_FSM_STATE_CANCELING_WAIT_SEND_ERROR_RESPONSE_COMPLETE);
	p_netdest->PersistentConnectionSendErrorResponse(MS_STATUS_NETWORK_IP_ERR_GONE);
    }
}
#undef STAT
#define  STAT

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::PersistentConnectionSendErrorResponse(_in_ MS_STATUS error_response)
/*!<
  \Description: This function should be called when communicating with horizontal client,
               after receiving new request from him (on persistent connection).
               This function send error response to client due to bad request or ReadNeededCancel.
	       \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PersistentConnectionSendErrorResponse");
    NET_LAYER::NETWORK_HEADER   header;
    MS_STATUS ms_status;
   
    m_network_headers.Clear();
    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
    header.u.m_response_status = error_response;
    ms_status = m_network_headers.Insert(&header);
    if (ms_status == MS_STATUS_OK)
    {
	m_p_network_writer->Send(&m_network_headers);
    }
    else
    {
	XDEBUG_ERR1_0("Failed to send error-response to the client. Issue DWR with error");
	FsmSetState(E_NETDEST_FSM_STATE_ERROR);
	m_p_attached_src->DataWasRead(this,
				      MS_STATUS_NETWORK_ERROR,
				      (SRC_PUSH_DATA_WAS_READ_INFO*)XNULL);
    }
}

/*---------------------------------------------------------------------------*/
void NETDEST_FILTER::SetIframeRateHeaderValueIfNeeded(
    _in_ NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_response_header_list)
/*!<
  \Description: This function should be called when communicating with horizontal client,
               before sending the response headers.
	       This function check if FRAME_RATE_IN_TRICK_MODE is sent in response and update its value accordingly
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SetIframeRateHeaderValueIfNeeded");
    XULONG    i;
    MSCPP::NET_LAYER::NETWORK_HEADER *p_response_header;

    p_response_header_list->Begin();
    for (i=0; i < p_response_header_list->Size(); i++)
    {
	p_response_header = p_response_header_list->GetNext();
	if (p_response_header->m_type == NET_LAYER::E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE)
	{
	    MS_ASSERT(m_key_frame_display_interval != 0);
	    p_response_header->u.m_iframe_rate_in_second = 1000 / m_key_frame_display_interval;
	    XDEBUG_TRACE1_1("update frame rate header value with %d",
			    p_response_header->u.m_iframe_rate_in_second);
	    break;
	}
    }
}

void NETDEST_FILTER::ResetAfterClose()
{
    FsmSetState(E_NETDEST_FSM_STATE_IDLE);
    /* clean net_layer pointer (but don't free the memory, since new net_layer might be recreated) */
    m_p_network_writer->~NET_LAYER();
    m_p_network_writer = (NET_LAYER*)XNULL;
    m_socket_fd = -1;
    m_httpserver_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
}

/*---------------------------------------------------------------------------*/
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *NETDEST_FILTER::NetDestFsmEventToString(_in_ NETDEST_FSM_EVENT_TYPE netdest_fsm_event)
/*!<
  \Description: returns a string representation of a NETDEST_FSM_EVENT_TYPE
  \Parameters:
  \- netdest_fsm_event : a NETDEST_FSM_EVENT_TYPE
  \Returns: a string matching the netdest_fsm_event
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetDestFsmEventToString");

    switch(netdest_fsm_event)
    {
	case E_NETDEST_FSM_EVENT_TYPE_INVALID:
	    return "E_NETDEST_FSM_EVENT_TYPE_INVALID";
	case E_NETDEST_FSM_EVENT_TYPE_READ_NEEDED:
	    return "E_NETDEST_FSM_EVENT_TYPE_READ_NEEDED";
	case E_NETDEST_FSM_EVENT_TYPE_CONTENT_SENT:
	    return "E_NETDEST_FSM_EVENT_TYPE_CONTENT_SENT";
	case E_NETDEST_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD:
	    return "E_NETDEST_FSM_EVENT_TYPE_EDGE_OF_FILE_CMD";
	case E_NETDEST_FSM_EVENT_TYPE_SEND_RESPONSE_OUT_OF_BAND:
	    return "E_NETDEST_FSM_EVENT_TYPE_SEND_RESPONSE_OUT_OF_BAND";
	case E_NETDEST_FSM_EVENT_TYPE_OUT_OF_BAND_RESPONSE_SENT:
	    return "E_NETDEST_FSM_EVENT_TYPE_OUT_OF_BAND_RESPONSE_SENT";
	case E_NETDEST_FSM_EVENT_TYPE_LAST:
	    return "E_NETDEST_FSM_EVENT_TYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid NETDEST_FSM_EVENT_TYPE to print");
    return "Illegal NETDEST_FSM_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *NETDEST_FILTER::NetDestFsmStateToString(_in_ NETDEST_FSM_STATE netdest_fsm_state)
/*!<
  \Description: returns a string representation of a NETDEST_FSM_STATE
  \Parameters:
  \- netdest_fsm_state : a NETDEST_FSM_STATE
  \Returns: a string matching the netdest_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetDestFsmStateToString");

    switch(netdest_fsm_state)
    {
	case E_NETDEST_FSM_STATE_INVALID:
	    return "E_NETDEST_FSM_STATE_INVALID";
	case E_NETDEST_FSM_STATE_IDLE:
	    return "E_NETDEST_FSM_STATE_IDLE";
	case E_NETDEST_FSM_STATE_WAITING_FOR_OPEN:
	    return "E_NETDEST_FSM_STATE_WAITING_FOR_OPEN";
	case E_NETDEST_FSM_STATE_WAITING_READ_NEEDED:
	    return "E_NETDEST_FSM_STATE_WAITING_READ_NEEDED";
	case E_NETDEST_FSM_STATE_WAITING_SEND_EDGE_OF_FILE_COMPLETE:
	    return "E_NETDEST_FSM_STATE_WAITING_SEND_EDGE_OF_FILE_COMPLETE";
	case E_NETDEST_FSM_STATE_WAITING_SEND_COMPLETE:
	    return "E_NETDEST_FSM_STATE_WAITING_SEND_COMPLETE";
	case E_NETDEST_FSM_STATE_ERROR:
	    return "E_NETDEST_FSM_STATE_ERROR";
	case E_NETDEST_FSM_STATE_CANCELING:
	    return "E_NETDEST_FSM_STATE_CANCELING";
	case E_NETDEST_FSM_STATE_FINAL_CANCELING:
	    return "E_NETDEST_FSM_STATE_FINAL_CANCELING";
	case E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED:
	    return "E_NETDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED";
	case E_NETDEST_FSM_STATE_WAITING_CLIENT_DISCONNECTION:
	    return "E_NETDEST_FSM_STATE_WAITING_CLIENT_DISCONNECTION";
	case E_NETDEST_FSM_STATE_SENDING_RESPONSE_BEFORE_CLOSING:
	    return "E_NETDEST_FSM_STATE_SENDING_RESPONSE_BEFORE_CLOSING";
	case E_NETDEST_FSM_STATE_WAITING_OUT_OF_BAND_SEND_COMPLETE:
	    return "E_NETDEST_FSM_STATE_WAITING_OUT_OF_BAND_SEND_COMPLETE";
	case E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_TO_ARRIVE:
	    return "E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_TO_ARRIVE";
	case E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_PROCESSING:
	    return "E_NETDEST_FSM_STATE_WAITING_NEW_REQUEST_PROCESSING";
	case E_NETDEST_FSM_STATE_WAITING_SEND_ERROR_RESPONSE_COMPLETE:
	    return "E_NETDEST_FSM_STATE_WAITING_SEND_ERROR_RESPONSE_COMPLETE";
	case E_NETDEST_FSM_STATE_CANCELING_WAIT_SEND_ERROR_RESPONSE_COMPLETE:
	    return "E_NETDEST_FSM_STATE_CANCELING_WAIT_SEND_ERROR_RESPONSE_COMPLETE";
	case E_NETDEST_FSM_STATE_CLIENT_REQUEST_COMPLETED:
	    return "E_NETDEST_FSM_STATE_CLIENT_REQUEST_COMPLETED";
	case E_NETDEST_FSM_STATE_SOCKET_IS_BEING_CLOSED_BY_OTHER_THREAD:
	    return "E_NETDEST_FSM_STATE_SOCKET_IS_BEING_CLOSED_BY_OTHER_THREAD";
	case E_NETDEST_FSM_STATE_LAST:
	    return "E_NETDEST_FSM_STATE_LAST";
    }
    
    MS_ASSERT_ZERO("Invalid NETDEST_FSM_STATE to print");
    return "Illegal NETDEST_FSM_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
