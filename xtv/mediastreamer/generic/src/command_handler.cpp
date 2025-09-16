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

/** @addtogroup command_handler command_handler
 * @{
 */
/**
 * 
 * @file   command_handler.cpp
 * @author Adi Katz
 * @date   Sun Feb 13 17:08:56 2011
 * 
 * @brief  
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

#include "item.hpp"
#include "memory_mgr.hpp"
#include "memory_mgr.hpp"
#include "net_layer.hpp"
#include "http_net_layer.hpp"
#include "ms_common.hpp"
#include "command_handler.hpp"
#include "ms_utils.hpp"
extern "C"
{
#include "config_mgr.h"
}
using namespace MSCPP;
/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/** @} end addtogroup command_handler
 */


/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_COMMAND_HANDLER_FILE_ID, "COMMAND_HANDLER");

/* This union shall contain all types inheriting from NET_LAYER that this
   filter shal use. */

#define COMMAND_READ_TIMEOUT 2000
#define KEEP_ALIVE_FREQUENCY 2000

XULONG COMMAND_HANDLER::HttpConfigTimeout;
XULONG COMMAND_HANDLER::CommandConfigTimeout;
XULONG COMMAND_HANDLER::KeepAliveConfigTimeout;
XBOOL  COMMAND_HANDLER::EnableHighSocketConfigPriority;
union MAX_NET_LAYER_SIZE
{
    unsigned char http_net_layer[sizeof(HTTP_NET_LAYER)];
};
/*****************************************************************************\
\ function implementation								    
\*****************************************************************************/
#ifdef ENABLE_STREAM_TO_NETWORK
COMMAND_HANDLER::COMMAND_HANDLER(_in_ int    		 	 socket_fd,
					_in_ HTTPSERVER_API_Connection_t http_server_handle,
					_in_ NETWORK_LAYER_TYPE 	 network_layer_type,
					_in_ COMMAND_OPENED_CB 		 open_cb,
					_in_ COMMAND_OPENED_CB 	  	 close_cb,
					_in_ COMMAND_ERROR_CB 	  	 error_cb,
					_in_ COMMAND_RECEIVED_CB 	 cb,
					_in_ XBOOL                       block_on_recv,
					_in_ void      			*p_user_data,
				        _in_ TRACE_ASSOCIATION          *p_parent) : m_opened_cb(open_cb), m_closed_cb(close_cb), m_error_cb(error_cb), m_callback(cb), m_block_on_recv(block_on_recv), m_p_user_data(p_user_data)
{
    SetParentTraceAssociation(p_parent);

    XDEBUG_DEFINE_FUNC_INFO("COMMAND_HANDLER");
    XDEBUG_TRACE1_1("in constructor by socket %d", socket_fd);

    m_p_net_layer = NULL;
    m_p_net_layer_inplace = MEMORY_MGR::malloc(sizeof(MAX_NET_LAYER_SIZE));
    MS_XERR_AB(m_p_net_layer_inplace != NULL);
 

    switch(network_layer_type)
    {
	case E_NETWORK_LAYER_TYPE_HTTP:
	    /* construct HTTP network net layer */
	    m_p_net_layer = new(m_p_net_layer_inplace) HTTP_NET_LAYER (socket_fd,
								       http_server_handle,
								       NetworkCallback, 
								       (void*) this,
								       this);
	    XDEBUG_TRACE1_0("created the net layer");
	    break;
	case E_NETWORK_LAYER_TYPE_FLM:
	case E_NETWORK_LAYER_TYPE_UDP:
	    MS_ASSERT_ZERO("unsupport connection type");
	    break;
	case E_NETWORK_LAYER_TYPE_INVALID:
	case E_NETWORK_LAYER_TYPE_LAST:
	    MS_ASSERT_ZERO("Connection type undefined");
	    break;
    }
        
    m_p_net_layer->SetSendRecvTimeout(CommandConfigTimeout);
     
XDEBUG_EXIT_POINT:

    m_headers.Clear();
    m_send_keep_alive = XTRUE;
    m_waiting_for_recovery = XFALSE;
    m_waiting_keep_alive_response = XFALSE;
    m_monitor_server = XFALSE; /* relevant on client side only */
    m_pending_command_to_send.type = E_COMMAND_TYPE_INVALID;
    m_ongoing_network_operation = XFALSE;
    m_internal_cancelation_on_timeout = XFALSE;
    m_cancel_read = XFALSE;
    memset(&m_pending_command_to_send, 0, sizeof(COMMAND_PARAMS));            
}

MS_STATUS COMMAND_HANDLER::ResetConnection(_in_ int    		 	 socket_fd,
					   _in_ HTTPSERVER_API_Connection_t http_server_handle,
					   _in_ NETWORK_LAYER_TYPE 	 network_layer_type)
{
    XDEBUG_DEFINE_FUNC_INFO("COMMAND_HANDLER::ResetConnection");
    XDEBUG_TRACE1_1("reseting socket to %d", socket_fd);
    
    MS_STATUS ms_status = MS_STATUS_OK;

    /* reset of connection can only be done when m_p_net_layer is NULL (i.e after closing the previous connection) */
    if ((m_p_net_layer == NULL) && (m_p_net_layer_inplace != NULL))
    {
	switch(network_layer_type)
	{
	    case E_NETWORK_LAYER_TYPE_HTTP:
		/* construct HTTP network net layer */
		m_p_net_layer = new(m_p_net_layer_inplace) HTTP_NET_LAYER (socket_fd,
									   http_server_handle,
									   NetworkCallback, 
									   (void*) this,
									   this);
		XDEBUG_TRACE1_0("re-created the net layer");

		/* also cancel the recovery timer */
		if ((m_send_keep_alive) && (m_keep_alive_timer.IsSet() == XTRUE))
		{
		    XDEBUG_TRACE1_0("Canceling keep-alive (recovery) timer");
		    m_keep_alive_timer.Cancel();
		}
		break;
	    case E_NETWORK_LAYER_TYPE_FLM:
	    case E_NETWORK_LAYER_TYPE_UDP:
		MS_ASSERT_ZERO("unsupport connection type");
		break;
	    case E_NETWORK_LAYER_TYPE_INVALID:
	    case E_NETWORK_LAYER_TYPE_LAST:
		MS_ASSERT_ZERO("Connection type undefined");
		break;
	}
        
	m_p_net_layer->SetSendRecvTimeout(CommandConfigTimeout);
	m_headers.Clear();
	m_send_keep_alive = XTRUE;
	m_waiting_for_recovery = XFALSE;
	m_waiting_keep_alive_response = XFALSE;
	m_pending_command_to_send.type = E_COMMAND_TYPE_INVALID;	
	m_ongoing_network_operation = XFALSE;
	m_internal_cancelation_on_timeout = XFALSE;
    }
    else
    {
	XDEBUG_WARN1_2("Resetting a connection is not allowed! m_p_net_layer = 0x%x, m_p_net_layer_inplace = 0x%x", m_p_net_layer, m_p_net_layer_inplace);
	ms_status = MS_STATUS_NOT_ALLOWED;
    }

    MS_ASSERT(ms_status == MS_STATUS_OK);
    return ms_status;
}

#endif
/*===========================================================================*/
COMMAND_HANDLER::COMMAND_HANDLER(_in_ const char      		*url,
				 _in_ NETWORK_LAYER_TYPE 	 network_layer_type,
				 _in_ COMMAND_OPENED_CB 		 open_cb,
				 _in_ COMMAND_OPENED_CB 	  	 close_cb,
				 _in_ COMMAND_ERROR_CB 	  	 error_cb,
				 _in_ COMMAND_RECEIVED_CB   	 cb,
				 _in_ XBOOL                       block_on_recv,
				 _in_ void             			*p_user_data,
				 _in_ TRACE_ASSOCIATION         *p_parent): 
    m_opened_cb(open_cb), 
    m_closed_cb(close_cb), 
    m_error_cb(error_cb), 
    m_callback(cb), 
    m_block_on_recv(XFALSE), 
    m_p_user_data(p_user_data)
{
    SetParentTraceAssociation(p_parent);

    XDEBUG_DEFINE_FUNC_INFO("COMMAND_HANDLER");
    XDEBUG_TRACE1_1("in constructor by url %s. m_block_on_recv overridden XFALSE (hard coded)", url);
    
    m_p_net_layer = NULL;
    m_p_net_layer_inplace = MEMORY_MGR::malloc(sizeof(MAX_NET_LAYER_SIZE));
    MS_XERR_AB(m_p_net_layer_inplace != NULL);

    switch(network_layer_type)
    {
	case E_NETWORK_LAYER_TYPE_HTTP:
	    /* construct HTTP network net layer */
	    m_p_net_layer = new(m_p_net_layer_inplace) HTTP_NET_LAYER(url, 
								      NetworkCallback, 
								      this,
								      this);
	    XDEBUG_TRACE1_0("created the net layer");
	    break;
	case E_NETWORK_LAYER_TYPE_FLM:
	case E_NETWORK_LAYER_TYPE_UDP:
	    MS_ASSERT_ZERO("unsupport connection type");
	    break;
	case E_NETWORK_LAYER_TYPE_INVALID:
	case E_NETWORK_LAYER_TYPE_LAST:
	    MS_ASSERT_ZERO("Connection type undefined");
	    break;
    }

    m_p_net_layer->SetSendRecvTimeout(-1);

XDEBUG_EXIT_POINT:
            
    m_headers.Clear();
    m_send_keep_alive = XFALSE;
    m_waiting_for_recovery = XFALSE;
    m_monitor_server = XFALSE;
    m_ongoing_network_operation = XFALSE;
    m_internal_cancelation_on_timeout = XFALSE;
    m_waiting_keep_alive_response = XFALSE;
    m_cancel_read = XFALSE;
    memset(&m_pending_command_to_send, 0, sizeof(COMMAND_PARAMS));
}

/*===========================================================================*/
COMMAND_HANDLER::~COMMAND_HANDLER()
{
    XDEBUG_DEFINE_FUNC_INFO("command_handler_destruct");
    XDEBUG_TRACE1_0("In");

    if ((m_send_keep_alive) && (m_keep_alive_timer.IsSet() == XTRUE))
    {
	m_keep_alive_timer.Cancel();
    }
    if (m_send_keep_alive)
    {
	m_keep_alive_timer.~TIMER();
    }

    if ((m_monitor_server) && (m_monitor_server_timer.IsSet() == XTRUE))
    {
	m_monitor_server_timer.Cancel();
    }
    if (m_monitor_server)
    {
	m_monitor_server_timer.~TIMER();
    }

    if (m_p_net_layer != NULL)
    {
	XDEBUG_TRACE1_0("destruct net layer");
	m_p_net_layer->~NET_LAYER();
	m_p_net_layer = NULL;
    }
    if (m_p_net_layer_inplace != NULL)
    {
	XDEBUG_TRACE1_0("free it memory");
	MEMORY_MGR::free(m_p_net_layer_inplace);
    }
    return;
}

/*===========================================================================*/
MS_STATUS MSCPP::COMMAND_HANDLER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("COMMAND_HANDLER::Init");
    MS_STATUS status = MS_STATUS_OK;

    /* load config file */
    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE3_0("init complete");

XDEBUG_EXIT_POINT:
    return status;
}

/*===========================================================================*/
MS_STATUS COMMAND_HANDLER::DeclareMemory(_in_ int num_instances)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DeclareMemory");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_2("declaring memory for myself size = %d, num_instances = %d",
		    sizeof(COMMAND_HANDLER), num_instances );
    ms_status = MEMORY_MGR::DeclareNeededMemory(
    		            sizeof(COMMAND_HANDLER), num_instances);

    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_2("declaring memory for my objects size = %d, num_instances = %d",
		    sizeof(MAX_NET_LAYER_SIZE), num_instances );
    ms_status = MEMORY_MGR::DeclareNeededMemory(
    		            sizeof(MAX_NET_LAYER_SIZE), num_instances);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS COMMAND_HANDLER::Open()
{
    XDEBUG_DEFINE_FUNC_INFO("Open");
    
    XDEBUG_TRACE1_0("call open");

    m_p_net_layer->Open();

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS COMMAND_HANDLER::Close()
{
    XDEBUG_DEFINE_FUNC_INFO("Close");
    XDEBUG_TRACE1_0("call close");

    if (m_send_keep_alive)
    {
	/*if the timer is not set for recovery - set it since we just closed the network connection  */
	if(m_waiting_for_recovery == XFALSE)
	{
	    
	    if(m_keep_alive_timer.IsSet() == XTRUE)
	    {
		m_keep_alive_timer.Cancel();
	    }
	    XDEBUG_TRACE1_1("Setting the recovery timer after closing the connection for %d seconds",KeepAliveConfigTimeout);
	    m_keep_alive_timer.Set(KeepAliveConfigTimeout);
	    m_waiting_for_recovery = XTRUE;
	}
	
	MS_ASSERT(m_keep_alive_timer.IsSet() == XTRUE);
    }
    
    m_p_net_layer->Close();
    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS COMMAND_HANDLER::Send(_in_ COMMAND_PARAMS command)
{
    XDEBUG_DEFINE_FUNC_INFO("Send");
    MS_STATUS status = MS_STATUS_OK;

    /* if we are currently waiting to keep-alive response from the client - stall the command until receiving the keep-alive response */
    if (m_waiting_keep_alive_response)
    {
	XDEBUG_TRACE1_0("Waiting to keep-alive response, before sending the command");
	m_pending_command_to_send = command;
	return MS_STATUS_OK;
    }

    XDEBUG_TRACE1_2("-MS_NETWORK_COMMAND- xcon=0x%x - send command type %s", 
		    ((ITEM*)m_p_user_data)->GetXconnection(),
		    CommandTypeToString(command.type)); 
    /*condition check is added to have helpful debug under -MS_NETWORK, this is not good coding practice but did not get other good idea*/
    if (E_COMMAND_TYPE_COMMAND_COMPLETED == command.type)
    {
	XDEBUG_TRACE1_1("-MS_NETWORK_COMMAND- operation=%s",
			ConcreteCommandCompletedTypeToString(command.u.command_compleated_params.concrete_command_complete_type));
    }
    if (E_COMMAND_TYPE_ESTABLISH_CONNECTION != command.type)
    {
	m_p_net_layer->SetSendRecvTimeout(CommandConfigTimeout);
    }

    if ((m_send_keep_alive) && (m_keep_alive_timer.IsSet() == XTRUE))
    {
	XDEBUG_TRACE1_0("Canceling keep-alive timer");
	m_keep_alive_timer.Cancel();
	m_waiting_for_recovery = XFALSE;
    }

    status = BuildHeaders(&command);
    m_ongoing_network_operation = XTRUE;

    /* Whenever sending something (asynchronously) - set monitoring-timer in order to detect timeout due to network-problem.
       This is needed because the client ignores TIMED_OUT errors from the network, and just keeps trying to read 
       (because the command-channel is not constantly fluent). */
    if (m_monitor_server)
    {
	m_monitor_server_timer.Set(CommandConfigTimeout);
	XDEBUG_TRACE1_0("server-monitoring timer is set");
    }

    m_p_net_layer->SendAndRecv(&m_headers);

    return status;
}

/*===========================================================================*/
void COMMAND_HANDLER::Cancel()
{
    XDEBUG_DEFINE_FUNC_INFO("Cancel");

    /* based on m_ongoing_network_operation decide if cancel is needed or not */
    if (m_ongoing_network_operation)
    {
	XDEBUG_TRACE1_0("cancel the ongoing read");
	m_cancel_read = XTRUE;
	m_p_net_layer->Cancel();
    }
    else
    {
	XDEBUG_TRACE1_0("Cancel is not needed, since no network operation is currently ongoing. return");
	m_error_cb(m_p_user_data, MS_STATUS_OPERATION_CANCELED);
    }
}

/*===========================================================================*/
XBOOL COMMAND_HANDLER::IsActive()
{
    if (m_p_net_layer != NULL)
    {
	return XTRUE;
    }
    else
    {
	return XFALSE;
    }
}
/*===========================================================================*/
void COMMAND_HANDLER::NetworkCallback(NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetworkCallback");
    COMMAND_HANDLER 			*p_command_handler = (COMMAND_HANDLER *) (p_info->p_user_data);	
    NET_LAYER::NET_SET_OPT_ENTRY  	 set_opt_entry;

    switch(p_info->tag)
    {
	case NET_LAYER::E_NET_NFY_TYPE_OPEN_DONE:
	    XDEBUG_TRACE1_2("-MS_NETWORK- xcon=0x%x - got CommandChannel open cb with status %s", 
			((ITEM*)p_command_handler->m_p_user_data)->GetXconnection(),
			MS_COMMON::StatusToString(p_info->ms_status));

	    /* in all of the cases after calling net_layer->Open(), socket si already created and we can set the socket priority.
	       socket priority for command channel should always set the AV priority (high priority) */
	    memset(&set_opt_entry,0,sizeof(set_opt_entry));
	    
	    set_opt_entry.type 	= NET_LAYER::E_NET_SET_OPT_TYPE_SOCKET_PRIORITY;
	    
	    if(EnableHighSocketConfigPriority == XTRUE)
	    {
		set_opt_entry.value = (void*)NET_LAYER::SOCKET_PRIORITY_AV;
	    }
	    else
	    {
		set_opt_entry.value = (void*)NET_LAYER::SOCKET_PRIORITY_DEFAULT;	
	    }
	    
	    p_command_handler->m_p_net_layer->SetOpt(&set_opt_entry,1);
	    
		
	    if (p_command_handler->m_send_keep_alive)
	    {
		p_command_handler->m_keep_alive_timer.Construct(KeepAliveTimerCallback,
								p_command_handler);
	    }
	    if (p_command_handler->m_monitor_server)
	    {
		p_command_handler->m_monitor_server_timer.Construct(MonitorServerTimerCallback,
								    p_command_handler);
	    }
	    p_command_handler->m_waiting_keep_alive_response = XFALSE;
	    p_command_handler->m_pending_command_to_send.type = E_COMMAND_TYPE_INVALID;
	    p_command_handler->m_opened_cb(p_command_handler->m_p_user_data, p_info->ms_status);
	    break;
	case NET_LAYER::E_NET_NFY_TYPE_CLOSE_DONE:
	    XDEBUG_TRACE1_2("-MS_NETWORK- xcon=0x%x - got CommandChannel close cb with status %s", 
			((ITEM*)p_command_handler->m_p_user_data)->GetXconnection(),
			MS_COMMON::StatusToString(p_info->ms_status));
		
	    /* destruct the timer, if recovery is not expected */
	    if (p_command_handler->m_waiting_for_recovery == XFALSE)
	    {
		if ((p_command_handler->m_send_keep_alive) && (p_command_handler->m_keep_alive_timer.IsSet() == XTRUE))
		{
		    p_command_handler->m_keep_alive_timer.Cancel();
		}
		if (p_command_handler->m_send_keep_alive)
		{
		    p_command_handler->m_keep_alive_timer.~TIMER();
		    p_command_handler->m_send_keep_alive = XFALSE;
		}

		if ((p_command_handler->m_monitor_server) && (p_command_handler->m_monitor_server_timer.IsSet() == XTRUE))
		{
		    p_command_handler->m_monitor_server_timer.Cancel();
		}
		if (p_command_handler->m_monitor_server)
		{
		    p_command_handler->m_monitor_server_timer.~TIMER();
		}
	    }

	    /* destruct the net_layer object (memory is not freed, since it might be re-used in case
	     a new net_layer will be constructed) */
	    if (p_command_handler->m_p_net_layer != NULL)
	    {
		XDEBUG_TRACE1_0("destruct net layer");
		p_command_handler->m_p_net_layer->~NET_LAYER();
		p_command_handler->m_p_net_layer = NULL;
	    }

	    p_command_handler->m_closed_cb(p_command_handler->m_p_user_data, p_info->ms_status);
	    break;

	case NET_LAYER::E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_RECV_HEADERS_DONE:
	    XDEBUG_TRACE3_1("got recv request done cb with status %s ", 
			    MS_COMMON::MS_StatusToString(p_info->ms_status));
	    if((p_info->ms_status == MS_STATUS_NETWORK_TIMED_OUT) && (p_command_handler->m_block_on_recv) && (!p_command_handler->m_cancel_read))
	    {
		/* read again */
		/* AKATZ , assuming that if it returned due to timeout it filed to recv but send of the command was succecful */
		p_command_handler->m_p_net_layer->Recv(&p_command_handler->m_headers);
	    }
	    else if (p_info->ms_status != MS_STATUS_OK)
	    {
		/* convert timeout error to STREAMING_TIMEOUT status, as required in WP1327 */
		if (p_info->ms_status == MS_STATUS_NETWORK_TIMED_OUT) 
		{
		    p_info->ms_status = MS_STATUS_NETWORK_STREAMING_TIMEOUT;
		}

		/* if this is an internal cancelation, triggered by the server-monitoring timer, than convert the CANCELED notification
		   to TIMED_OUT error */
		if ((p_command_handler->m_internal_cancelation_on_timeout) && (p_info->ms_status == MS_STATUS_OPERATION_CANCELED)) 
		{
		    p_command_handler->m_internal_cancelation_on_timeout = XFALSE;
		    p_info->ms_status = MS_STATUS_NETWORK_STREAMING_TIMEOUT;
		}

		/* cancel the client's side monitoring-timer, whenever receiving anything from the server */
		if ((p_command_handler->m_monitor_server) && (p_command_handler->m_monitor_server_timer.IsSet() == XTRUE))
		{
		    p_command_handler->m_monitor_server_timer.Cancel();
		}

		/* cancel the keep-alive timer, only if not already waiting for recovery and this is not a canceled notification */
		if ((p_command_handler->m_send_keep_alive) && (p_command_handler->m_waiting_for_recovery == XFALSE) &&
		    (p_info->ms_status != MS_STATUS_OPERATION_CANCELED))
		{
		    if (p_command_handler->m_keep_alive_timer.IsSet() == XTRUE)
		    {		    
			p_command_handler->m_keep_alive_timer.Cancel();
		    }

		    /* Now set the keep-alive timer with the recovery-timeout. If no new connection will be established
		       during the recovery-timeout (by ResetConnection), then a fatal-error (which will fail the media-connection with no additional retries)
		       will be raised */
		    p_command_handler->m_keep_alive_timer.Set(KeepAliveConfigTimeout);
		    XDEBUG_TRACE1_1("Keep-alive timer is set to %d ms, waiting for recovery...", KeepAliveConfigTimeout);
		    p_command_handler->m_waiting_for_recovery = XTRUE;
		}
		p_command_handler->m_waiting_keep_alive_response = XFALSE;
		p_command_handler->m_pending_command_to_send.type = E_COMMAND_TYPE_INVALID;
		p_command_handler->m_ongoing_network_operation = XFALSE;
		p_command_handler->m_error_cb(p_command_handler->m_p_user_data, p_info->ms_status);
	    }
	    else 
	    {
		/* cancel the client's side monitoring-timer, whenever receiving anything from the server */
		if ((p_command_handler->m_monitor_server) && (p_command_handler->m_monitor_server_timer.IsSet() == XTRUE))
		{
		    p_command_handler->m_monitor_server_timer.Cancel();
		}

		p_command_handler->m_ongoing_network_operation = XFALSE;
		p_command_handler->ParseHeadersAndIssueCB();
	    }
	    break;
	case NET_LAYER::E_NET_NFY_TYPE_ERROR:
        XDEBUG_TRACE1_2("-MS_NETWORK- xcon=0x%x - got CommandChannel error cb with status %s", 
			((ITEM*)p_command_handler->m_p_user_data)->GetXconnection(),
			MS_COMMON::StatusToString(p_info->ms_status));
		
	    /* convert timeout error to STREAMING_TIMEOUT status, as required in WP1327 */
	    if (p_info->ms_status == MS_STATUS_NETWORK_TIMED_OUT)
	    {
		p_info->ms_status = MS_STATUS_NETWORK_STREAMING_TIMEOUT;
	    }
	    
	    /* if this is an internal cancelation, triggered by the server-monitoring timer, than convert the CANCELED notification
	       to TIMED_OUT error */
	    if ((p_command_handler->m_internal_cancelation_on_timeout) && (p_info->ms_status == MS_STATUS_OPERATION_CANCELED)) 
	    {
		p_command_handler->m_internal_cancelation_on_timeout = XFALSE;
		p_info->ms_status = MS_STATUS_NETWORK_STREAMING_TIMEOUT;
	    }

	    /* cancel the client's side monitoring-timer, whenever receiving anything from the server */
	    if ((p_command_handler->m_monitor_server) && (p_command_handler->m_monitor_server_timer.IsSet() == XTRUE))
	    {
		p_command_handler->m_monitor_server_timer.Cancel();
	    }

	    /* cancel the keep-alive timer */
	    if ((p_command_handler->m_send_keep_alive) && (p_command_handler->m_waiting_for_recovery == XFALSE) &&
		(p_info->ms_status != MS_STATUS_OPERATION_CANCELED))
	    {
		if (p_command_handler->m_keep_alive_timer.IsSet() == XTRUE)
		{
		    p_command_handler->m_keep_alive_timer.Cancel();
		}
		/* Now set the keep-alive timer with the recovery-timeout. If no new connection will be established
		   during the recovery-timeout (by ResetConnection), then a fatal-error (which will fail the media-connection with no additional retries)
		   will be raised */
		p_command_handler->m_keep_alive_timer.Set(KeepAliveConfigTimeout);
		XDEBUG_TRACE1_1("Keep-alive timer is set to %d ms, waiting for recovery...", KeepAliveConfigTimeout);
		p_command_handler->m_waiting_for_recovery = XTRUE;
	    }
	    p_command_handler->m_waiting_keep_alive_response = XFALSE;
	    p_command_handler->m_pending_command_to_send.type = E_COMMAND_TYPE_INVALID;
	    p_command_handler->m_ongoing_network_operation = XFALSE;
	    p_command_handler->m_error_cb(p_command_handler->m_p_user_data, p_info->ms_status);
            break;
	case NET_LAYER::E_NET_NFY_TYPE_CANCEL_DONE:
	    /* @tbd, should command handler have cancel state, and handel it some how?
	       for now, just ignore it, as apart from cancel the recv should return. */
        XDEBUG_TRACE1_1("got cancel done cb with status %s", MS_COMMON::StatusToString(p_info->ms_status));
            break;
	case NET_LAYER::E_NET_NFY_TYPE_SET_OPT_DONE:
	    /* do nothing */
	    break;
	case NET_LAYER::E_NET_NFY_TYPE_SEND_HEADERS_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_SEND_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_RECV_DONE:
	case NET_LAYER::E_NET_NFY_TYPE_INVALID:
	case NET_LAYER::E_NET_NFY_TYPE_LAST:
	    XDEBUG_WARN1_0("illeagl notification from net layer");
	    break;
    }
    return;
}

/*===========================================================================*/
MS_STATUS COMMAND_HANDLER::BuildHeaders(_in_ const COMMAND_PARAMS *p_command_params)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildHeaders");
    MS_STATUS 			ms_status = MS_STATUS_OK;
    NET_LAYER::NETWORK_HEADER 	header;
    XDEBUG_TRACE1_0("In");

    m_headers.Clear(); /* allways build header from scratch */
    switch(p_command_params->type)
    {
	case E_COMMAND_TYPE_SET_STREAMING_MODE:
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
	    header.u.m_response_status = MS_STATUS_OK;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_COMMAND_TYPE;
	    header.u.m_command_type = p_command_params->type;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_STREAMING_MODE;
	    header.u.m_streaming_mode = p_command_params->u.set_streaming_mode_params.streaming_mode;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    break;
	case E_COMMAND_TYPE_SET_SPEED:
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
	    header.u.m_response_status = MS_STATUS_OK;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_COMMAND_TYPE;
	    header.u.m_command_type = p_command_params->type;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_SPEED;
	    header.u.m_speed = p_command_params->u.set_speed_params.speed;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_FLUSH;
	    header.u.m_should_flush = p_command_params->u.set_speed_params.should_flush;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_IS_IFRAME;
	    header.u.m_is_key_frame = p_command_params->u.set_speed_params.is_key_frame;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_IFRAME_INTERVAL;
	    header.u.m_key_frame_display_interval = p_command_params->u.set_speed_params.key_frame_display_interval;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_SYNC_NUM;
	    header.u.m_sync_num = p_command_params->u.set_speed_params.sync_num;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    break;
	case E_COMMAND_TYPE_FLUSH:
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
	    header.u.m_response_status = MS_STATUS_OK;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_COMMAND_TYPE;
	    header.u.m_command_type = p_command_params->type;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_FLUSH;
	    header.u.m_should_flush = XTRUE;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_SYNC_NUM;
	    header.u.m_sync_num = p_command_params->u.flush_params.sync_num;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    break;
	case E_COMMAND_TYPE_GET_POSITION:
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
	    header.u.m_response_status = MS_STATUS_OK;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_COMMAND_TYPE;
	    header.u.m_command_type = p_command_params->type;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_GET_POSITION_METHOD;
	    header.u.m_get_pos_method = p_command_params->u.get_position_params.method;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    break;
	case E_COMMAND_TYPE_POSITION_RETRIVED:
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_COMMAND_TYPE;
	    header.u.m_command_type = p_command_params->type;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_POSITION_RETRIVED;
	    header.u.m_pts = p_command_params->u.pos_retrived_params.position_value;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESULT_STATUS;
	    header.u.m_result_status = p_command_params->u.pos_retrived_params.result; 
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    break; 
	case E_COMMAND_TYPE_ESTABLISH_CONNECTION:
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_COMMAND_TYPE;
	    header.u.m_command_type = p_command_params->type;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_CONNECTION_TYPE;
	    header.u.m_connection_type = E_CONNECTION_TYPE_COMMAND_CHANNEL; 
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_CM_CONNECTION;
	    header.u.m_cm_connection = p_command_params->u.establish_connection_params.cm_connection_id; 
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER;
	    header.u.m_http_callback_identifier = p_command_params->u.establish_connection_params.http_callback_identifier; 
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);			
	    break;
	case E_COMMAND_TYPE_COMMAND_COMPLETED:
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_COMMAND_TYPE;
	    header.u.m_command_type = p_command_params->type;
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_RESULT_STATUS;
	    header.u.m_result_status = p_command_params->u.command_compleated_params.result; 
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE;
	    header.u.m_concrete_command_complete_type = p_command_params->u.command_compleated_params.concrete_command_complete_type; 
	    ms_status = m_headers.Insert(&header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    /*@todo think of a better wat to do this as this is needed only when the command completted is set jitter  */
	    if(p_command_params->u.command_compleated_params.concrete_command_complete_type == E_CONCRETE_COMMAND_COMPLETED_SET_STREAMING_MODE)
	    {
		header.m_type = NET_LAYER::E_NETWORK_HEADER_CLIENT_JITTER;
		header.u.m_client_jitter = p_command_params->u.command_compleated_params.jitter_set_on_client; 
		ms_status = m_headers.Insert(&header);
		MS_XERR_AB(ms_status == MS_STATUS_OK);
		
		header.m_type = NET_LAYER::E_NETWORK_HEADER_CLIENT_BUFFER;
		header.u.m_client_buffer_size=p_command_params->u.command_compleated_params.client_buffer_size;
		ms_status = m_headers.Insert(&header);
	        MS_XERR_AB(ms_status == MS_STATUS_OK);

        header.m_type = NET_LAYER::E_NETWORK_HEADER_CLIENT_HAS_VIDEO;
        header.u.m_client_has_video = p_command_params->u.command_compleated_params.client_has_video;
        ms_status = m_headers.Insert(&header);
        MS_XERR_AB(ms_status == MS_STATUS_OK);

        header.m_type = NET_LAYER::E_NETWORK_HEADER_CLIENT_VIDEO_ENCODING_TYPE;
        header.u.m_client_video_encoding_type = p_command_params->u.command_compleated_params.client_video_encoding_type;
        ms_status = m_headers.Insert(&header);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
        
		}
	    break;

	case E_COMMAND_TYPE_INVALID:
	case E_COMMAND_TYPE_LAST:
	    ms_status = MS_STATUS_ERROR;
    }

    XDEBUG_TRACE1_1("m_header contain %d headers", m_headers.Size());
    //m_headers.Print();

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/

/* the parsing in this function is according to the order we put the headers in the build headers function
pay attenation that the the first 2 headers - [request/respones] and [command type] are parsed before the switch  */

MS_STATUS COMMAND_HANDLER::ParseHeadersAndIssueCB()
{
    XDEBUG_DEFINE_FUNC_INFO("ParseHeadersAndIssueCB");
    NET_LAYER::NETWORK_HEADER 	*p_header;
    MS_STATUS 		 	 ms_status = MS_STATUS_ERROR;
    COMMAND_PARAMS 		 command_params;
    NET_LAYER::NETWORK_HEADER 	 header;
    NET_LAYER::NETWORK_HEADER 	 key_header;

    XDEBUG_TRACE1_1("In m_headers.GetNumHeaders = %d", m_headers.Size());
    m_headers.Print();

    MS_XERR_AB(m_headers.Size() != 0);

    /* first check if this is a keep-alive request/response */
    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_KEEP_ALIVE;
    p_header = m_headers.Find(&key_header);
    if (NULL != p_header)
    {
	/* m_keep_alive is XTRUE when this is a request from the server,
	   and XFALSE when this is a response from the client */
	if (p_header->u.m_keep_alive == XTRUE)
	{
	    XDEBUG_TRACE1_1("-MS_NETWORK_COMMAND- xcon=0x%x - Got keep_alive request from server",
						((ITEM*)m_p_user_data)->GetXconnection());
	    /* Got server's keep-alive request. returning keep-alive response. */
	    m_headers.Clear(); /* allways build header from scratch */

	    header.m_type = NET_LAYER::E_NETWORK_HEADER_REQUEST;
	    m_headers.Insert(&header);
	    
	    header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_KEEP_ALIVE;
	    header.u.m_keep_alive = XFALSE;
	    m_headers.Insert(&header);
	
	    m_ongoing_network_operation = XTRUE;

	    /* Whenever sending something (asynchronously) - set monitoring-timer in order to detect timeout due to network-problem.
	       This is needed because the client ignores TIMED_OUT errors from the network, and just keeps trying to read 
	       (because the command-channel is not constantly fluent). */
	    if (m_monitor_server)
	    {
		m_monitor_server_timer.Set(CommandConfigTimeout);
		XDEBUG_TRACE1_0("server-monitoring timer is set");
	    }
		XDEBUG_TRACE1_1("-MS_NETWORK_COMMAND- xcon=0x%x - Sending keep_alive response to server",((ITEM*)m_p_user_data)->GetXconnection());
	    m_p_net_layer->SendAndRecv(&(m_headers));
	}
	else
	{
	    /* Got client's keep-alive response */
	    XDEBUG_TRACE1_1("-MS_NETWORK_COMMAND- xcon=0x%x - Got keep_alive response from client",
	    			((ITEM*)m_p_user_data)->GetXconnection());
		
	    m_waiting_keep_alive_response = XFALSE;

	    if (m_pending_command_to_send.type != E_COMMAND_TYPE_INVALID)
	    {
		XDEBUG_TRACE1_0("Sending pending command");
		Send(m_pending_command_to_send);
		m_pending_command_to_send.type = E_COMMAND_TYPE_INVALID;
	    }
	    else
	    {
		m_keep_alive_timer.Set(KEEP_ALIVE_FREQUENCY);
		XDEBUG_TRACE1_0("Timer is set");
	    }
	}

	/* no callback should be called, since keep-alive is triggered internally...*/
	return MS_STATUS_OK;
    }
    
    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_COMMAND_TYPE;
    p_header = m_headers.Find(&key_header);
    MS_XERR_AB(p_header != NULL);
    
    command_params.type = (COMMAND_TYPE) p_header->u.m_command_type;
    
    XDEBUG_TRACE1_2("-MS_NETWORK_COMMAND- xcon=0x%x - received command type %s",
		    ((ITEM*)m_p_user_data)->GetXconnection(),
		    CommandTypeToString(command_params.type));
   
    switch (command_params.type)
    {
	case E_COMMAND_TYPE_SET_SPEED:
	    /* need to add some error handling */
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_SPEED;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != NULL);
	    command_params.u.set_speed_params.speed = p_header->u.m_speed;
		
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_FLUSH;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.set_speed_params.should_flush = p_header->u.m_should_flush;

	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_IS_IFRAME;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.set_speed_params.is_key_frame = p_header->u.m_is_key_frame;

	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_IFRAME_INTERVAL;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.set_speed_params.key_frame_display_interval = 
		p_header->u.m_key_frame_display_interval;
	    
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_SYNC_NUM;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.set_speed_params.sync_num = p_header->u.m_sync_num;
	    break;
	case E_COMMAND_TYPE_FLUSH:
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_FLUSH;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    /* what the point of flush command with should flush= falsh*/
	    MS_ASSERT(p_header->u.m_should_flush == XTRUE);

	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_SYNC_NUM;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.flush_params.sync_num = p_header->u.m_sync_num;
	    break;
	case E_COMMAND_TYPE_GET_POSITION:
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_GET_POSITION_METHOD;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.get_position_params.method = p_header->u.m_get_pos_method;
	    break;
	case E_COMMAND_TYPE_POSITION_RETRIVED:
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_POSITION_RETRIVED;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.pos_retrived_params.position_value = p_header->u.m_pts;

	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_RESULT_STATUS;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.pos_retrived_params.result = p_header->u.m_result_status;
	    break; 
	case E_COMMAND_TYPE_ESTABLISH_CONNECTION:
	    MS_ASSERT_ZERO("should NOT reach here as the client can't get it,"
			   "and in server side it is being read by http server and not MS ");
	    break;
	case E_COMMAND_TYPE_COMMAND_COMPLETED:
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_RESULT_STATUS;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.command_compleated_params.result = p_header->u.m_result_status;

	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.command_compleated_params.concrete_command_complete_type = 
		(CONCRETE_COMMAND_COMPLETED_TYPE) p_header->u.m_concrete_command_complete_type;

	    if (command_params.u.command_compleated_params.result != MS_STATUS_OK)
	    {
		XDEBUG_TRACE1_1("Command completed with error %d from client, raising STREAMING_ERROR status", command_params.u.command_compleated_params.result);
		ms_status = MS_STATUS_NETWORK_STREAMING_ERROR;
		XERR_GO(command_params.u.command_compleated_params.result == MS_STATUS_OK); /* will always jump */
	    }
	    
	/*in case the compelted command is set streaming type we need to receive the jitter that was set on the client  */
	    if(command_params.u.command_compleated_params.concrete_command_complete_type == E_CONCRETE_COMMAND_COMPLETED_SET_STREAMING_MODE)
	    {
		key_header.m_type = NET_LAYER::E_NETWORK_HEADER_CLIENT_JITTER;
		p_header = m_headers.Find(&key_header);
		MS_XERR_AB(p_header != XNULL);
		command_params.u.command_compleated_params.jitter_set_on_client = 
		    p_header->u.m_client_jitter;	
		
		key_header.m_type = NET_LAYER::E_NETWORK_HEADER_CLIENT_BUFFER;
		p_header = m_headers.Find(&key_header);
		MS_XERR_AB(p_header != XNULL);
		command_params.u.command_compleated_params.client_buffer_size = 
		p_header->u.m_client_buffer_size;

		key_header.m_type = NET_LAYER::E_NETWORK_HEADER_CLIENT_HAS_VIDEO;
		p_header = m_headers.Find(&key_header);
		MS_XERR_AB(p_header != XNULL);
		command_params.u.command_compleated_params.client_has_video =
			p_header->u.m_client_has_video;

		key_header.m_type = NET_LAYER::E_NETWORK_HEADER_CLIENT_VIDEO_ENCODING_TYPE;
		p_header = m_headers.Find(&key_header);
		MS_XERR_AB(p_header != XNULL);
		command_params.u.command_compleated_params.client_video_encoding_type =
		p_header->u.m_client_video_encoding_type;
		
	    }
	    break;
	case E_COMMAND_TYPE_SET_STREAMING_MODE:
	    key_header.m_type = NET_LAYER::E_NETWORK_HEADER_STREAMING_MODE;
	    p_header = m_headers.Find(&key_header);
	    MS_XERR_AB(p_header != XNULL);
	    command_params.u.set_streaming_mode_params.streaming_mode = p_header->u.m_streaming_mode;
	    break;
	case E_COMMAND_TYPE_INVALID:
	case E_COMMAND_TYPE_LAST:
	    /* should always jump to exit point since ms_status is initialized to MS_STATUS_ERROR */
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	if ((m_send_keep_alive) && (!m_waiting_for_recovery))
	{
	    /* Set the keep-alive timer with the recovery-timeout. If no new connection will be established
	       during the recovery-timeout (by ResetConnection), then a fatal-error (which will fail the media-connection with no additional retries)
	       will be raised */
	    m_keep_alive_timer.Set(KeepAliveConfigTimeout);
	    XDEBUG_TRACE1_1("Keep-alive timer is set to %d ms, waiting for recovery...", KeepAliveConfigTimeout);
	    m_waiting_for_recovery = XTRUE;
	}
	m_waiting_keep_alive_response = XFALSE;
	m_pending_command_to_send.type = E_COMMAND_TYPE_INVALID;
	m_error_cb(m_p_user_data, ms_status);
    }
    else 
    {
	/* if keep-alive mechanism is on (server-side) - reset the keep-alive timer */
	if (m_send_keep_alive)
	{
	    m_keep_alive_timer.Set(KEEP_ALIVE_FREQUENCY);
	    XDEBUG_TRACE1_0("Keep-alive timer is set");
	}

	m_callback(m_p_user_data, command_params);
    }

    return ms_status;
}

/*---------------------------------------------------------------------------*/
MS_STATUS MSCPP::COMMAND_HANDLER::LoadConfiguration(void)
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
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("CommandTimeout",
					     &CommandConfigTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("CommandTimeout=%d",
		    CommandConfigTimeout);

    /* Load KeepAliveTimeout */
    ms_status = CONFIG_MGR_GetValueUnsignedInt32("KeepAliveTimeout",
					     &KeepAliveConfigTimeout);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("KeepAliveTimeout=%d",
		    KeepAliveConfigTimeout);


    ms_status = CONFIG_MGR_GetValueBool("EnableHighSocketPriority",
					&EnableHighSocketConfigPriority);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    
    XDEBUG_TRACE1_1("EnableHighSocketPriority = %s", (EnableHighSocketConfigPriority == XTRUE)?"XTRUE\0":"XFALSE\0");    
    
    

XDEBUG_EXIT_POINT:
    return ms_status;
}

void MSCPP::COMMAND_HANDLER::KeepAliveTimerCallback (_in_ TIMER_EVENT event,
						     _in_ void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("KeepAliveTimerCallback");
    COMMAND_HANDLER *p_this = (COMMAND_HANDLER*)p_timer_owner;
    NET_LAYER::NETWORK_HEADER 	 header;
    XDEBUG_TRACE1_1("In, p_this = %p", p_this);

    if (event == E_TIMER_EVENT_TICKED)
    {
	if (p_this->m_waiting_for_recovery)
	{
	    /* waited for recovery after error, but time has expired -
	       raising CONNECTION_LOST error */
	    XDEBUG_TRACE1_0("Recovery time has expired. reporting CONNECTION_LOST");
	    p_this->m_waiting_for_recovery = XFALSE;
	    p_this->m_error_cb(p_this->m_p_user_data, MS_STATUS_NETWORK_CONNECTION_LOST);
	}
	else
	{
	    if (p_this->m_p_net_layer != NULL) /* to be on the safe-side... */
	    {
		p_this->m_headers.Clear(); /* allways build header from scratch */
	    
		header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;
		header.u.m_response_status = MS_STATUS_OK;
		p_this->m_headers.Insert(&header);
		
		header.m_type = NET_LAYER::E_NETWORK_HEADER_MS_KEEP_ALIVE;
		header.u.m_keep_alive = XTRUE;
		p_this->m_headers.Insert(&header);
		
		p_this->m_waiting_keep_alive_response = XTRUE;
		p_this->m_ongoing_network_operation = XTRUE;
		p_this->m_p_net_layer->SendAndRecv(&(p_this->m_headers));
	    }
	}
    }
}

void MSCPP::COMMAND_HANDLER::MonitorServerTimerCallback (_in_ TIMER_EVENT event,
							 _in_ void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MonitorServerTimerCallback");
    COMMAND_HANDLER *p_this = (COMMAND_HANDLER*)p_timer_owner;
    XDEBUG_TRACE1_1("In, p_this = %p", p_this);

    if (event == E_TIMER_EVENT_TICKED)
    {
	/* This timer should be set, only when there is an ongoing network activity */
	MS_ASSERT((p_this->m_p_net_layer != NULL) && (p_this->m_ongoing_network_operation));
	
	XDEBUG_TRACE1_0("cancel the ongoing read");
	p_this->m_cancel_read = XTRUE;
	p_this->m_internal_cancelation_on_timeout = XTRUE;
	p_this->m_p_net_layer->Cancel();
    }
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/*===========================================================================*/
const char * COMMAND_HANDLER::CommandTypeToString(COMMAND_TYPE type)
{
    switch (type)
    {
	case E_COMMAND_TYPE_INVALID:
	    return "invalid";
	case E_COMMAND_TYPE_ESTABLISH_CONNECTION:
	    return "E_COMMAND_TYPE_ESTABLISH_CONNECTION";
	case E_COMMAND_TYPE_SET_SPEED:
	    return "E_COMMAND_TYPE_SET_SPEED";
	case E_COMMAND_TYPE_FLUSH:
	    return "E_COMMAND_TYPE_FLUSH";
	case E_COMMAND_TYPE_GET_POSITION:
	    return "E_COMMAND_TYPE_GET_POSITION";
	case E_COMMAND_TYPE_POSITION_RETRIVED:
	    return "E_COMMAND_TYPE_POSITION_RETRIVED";
	case E_COMMAND_TYPE_COMMAND_COMPLETED:
	    return "E_COMMAND_TYPE_COMMAND_COMPLETED";
	case E_COMMAND_TYPE_SET_STREAMING_MODE:
	    return "E_COMMAND_TYPE_SET_STREAMING_MODE";  
	case E_COMMAND_TYPE_LAST:
	    return "E_COMMAND_TYPE_LAST";	
    }
    return "invalid command type";
}

const char * COMMAND_HANDLER::ConcreteCommandCompletedTypeToString(CONCRETE_COMMAND_COMPLETED_TYPE type)	
{
    switch (type)
    {
	case E_CONCRETE_COMMAND_COMPLETED_INVALID:
	    return "invalid";
	case E_CONCRETE_COMMAND_COMPLETED_FLUSH:
	    return "E_CONCRETE_COMMAND_COMPLETED_FLUSH";
	case E_CONCRETE_COMMAND_COMPLETED_SPEED:
	    return "E_CONCRETE_COMMAND_COMPLETED_SPEED";
	case E_CONCRETE_COMMAND_COMPLETED_SET_STREAMING_MODE:
	    return "E_CONCRETE_COMMAND_COMPLETED_SET_STREAMING_MODE";
	case E_CONCRETE_COMMAND_COMPLETED_LAST:
	    return "E_COMMAND_TYPE_LAST";	
    }
    return "invalid Concrete Command Completed Type";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
