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

/** @addtogroup udp_net_layer udp_net_layer
 * @{
 */
/**
 * 
 * @file   udp_net_layer.cpp
 * @author Dafna Kidron
 * @date   Mon May 23 10:56:21 2011
 * 
 * @brief  
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/*#define PACKET_STATISTICS*/

/* system include files */							    
#include <sys/types.h>    /* for sending the content over HTTP */
#include <sys/socket.h>   /* for sending the content over HTTP */
#include <errno.h>        /* for managing  erros in the HTTP sending */
#include <netinet/in.h>   /* for htons */
#include <stdlib.h>       /* for atoi */
#include <string.h>       /* strlen */
#include <arpa/inet.h>    /* inet_pton */

#ifdef MS_CONFIG_UDP_BIND_TO_ETHERNET
#include <net/if.h>
#endif

/* project include files */		
extern "C"{				    
#include "ms_xdebug.h"
#include "ms_port.h"
}
#include "item.hpp"
#include "event_mgr.hpp"
#include "ms_common.hpp"
#include "udp_net_layer.hpp"

#ifdef MS_ENABLE_RECVMMSG_FOR_FAST_UDP
#include <sys/socket.h>
#include <linux/sockios.h>
#include <netinet/in.h>
#include <stdio.h>
#endif

using namespace MSCPP;
/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
#define UDP_QUNATUM_SIZE_IN_BYTES 1316 
#define MAX_PORT_NUM 65535 

#ifdef MS_ENABLE_RECVMMSG_FOR_FAST_UDP
#define VLEN 150
#define BUFSIZE 1316
#endif
/*#define UDP_RECV_CALLS_PER_CYCLE  10*/

#ifdef PACKET_STATISTICS
struct TS_HEADER
{
    uint8_t m_sync_byte ;
    unsigned char 		m_PID_A:5;
    unsigned char 		m_transport_priority:1;
    unsigned char 		m_payload_start_indicator:1;
    unsigned char 		m_transport_error_indicator:1;
    unsigned char 		m_PID_B ;
    mutable unsigned char 	m_continuity_counter:4;
    unsigned char 		m_adaption_field_control:2;
    unsigned char 		m_transport_scrambling_control:2;
};
#endif

/** @} end addtogroup udp_network_reader
 */

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_UDP_NET_LAYER_FILE_ID, "UDP_NET_LAYER");


/*****************************************************************************\
\ variables
\*****************************************************************************/

/*****************************************************************************\
\ Non object's Functions definition								    
\*****************************************************************************/

/*****************************************************************************\
\ Functions bodies								    
\*****************************************************************************/

/*===========================================================================*/
UDP_NET_LAYER::UDP_NET_LAYER(_in_ const IP_ADDRESS_INFO        *address,
			     _in_ const IP_ADDRESS_INFO        *bind_address,
			     _in_ const IP_ADDRESS_INFO        *server_address,
			     _in_ uint32_t                     bind_port,
			     _in_ const XULONG          average_bitrate_bps,
			     _in_ NET_NFY_FUNC   	 p_clbk_func,
			     _in_ void              	*p_user_data,
			     _in_ TRACE_ASSOCIATION     *p_parent)
    : NET_LAYER (-1, p_clbk_func,p_user_data,p_parent)
{
    XDEBUG_DEFINE_FUNC_INFO("udp_net_layer_constructor");

    memset(&m_ipv6_ip,0,sizeof(IP_ADDRESS_INFO));
    memset(&m_ipv6_local_interface_address,0,sizeof(IP_ADDRESS_INFO));
    memset(&m_ipv6_server_address,0,sizeof(IP_ADDRESS_INFO));
    if(address != NULL)
    {
	memcpy(&m_ipv6_ip,
		    address,
	       sizeof(IP_ADDRESS_INFO));
    }
    if(bind_address != NULL)
    {
        memcpy(&m_ipv6_local_interface_address,
		    bind_address,
	       sizeof(IP_ADDRESS_INFO));
    }
    if(server_address != NULL)
    {
        memcpy(&m_ipv6_server_address,
	       server_address,
	       sizeof(IP_ADDRESS_INFO));
    }

    m_port_int = bind_port;
    MS_ASSERT(m_port_int <= MAX_PORT_NUM);
    m_bitrate = average_bitrate_bps;

    XDEBUG_TRACE1_7("m_ipv6_ip.ip=%s, m_ipv6_local_interface_address.ip=%s, m_ipv6_server_address.ip=%s, m_port_int=%d, m_bitrate=%lu, p_clbk_func=%x, p_user_data=%x",
                    m_ipv6_ip.ip,
                    m_ipv6_local_interface_address.ip,
		    m_ipv6_server_address.ip,
                    m_port_int,
                    m_bitrate,
                    p_clbk_func,
                    p_user_data);

    m_should_create_socket = XTRUE;
    m_network_jitter = 0;
    m_got_something = XFALSE;
    m_is_binded = XFALSE;
    
    m_control_pipe_read_fd = -1;
    m_control_pipe_write_fd = -1;
    
    MS_PORT_PipeCreate(&m_control_pipe_read_fd, &m_control_pipe_write_fd);

    XDEBUG_TRACE1_2("udp net layer initiated (pipes: %d, %d)",
            m_control_pipe_read_fd, m_control_pipe_write_fd);

}

/*===========================================================================*/
UDP_NET_LAYER::UDP_NET_LAYER(_in_ int    		 socket_fd,
			     _in_ NET_NFY_FUNC  	 p_clbk_func,
			     _in_ void              	*p_user_data,
			     _in_ TRACE_ASSOCIATION     *p_parent)
    : NET_LAYER (socket_fd, p_clbk_func,p_user_data,p_parent)
{
    XDEBUG_DEFINE_FUNC_INFO("udp_net_layer_constructor");
    XDEBUG_TRACE1_3("socket_fd=%d , p_clbk_func=%x, p_user_data=%x",
		    socket_fd,
		    p_clbk_func,
		    p_user_data);

    m_bitrate = 0; /*invalid*/
    m_should_create_socket = XFALSE;
    m_network_jitter = 0;
    m_got_something = XFALSE;
    m_is_binded = XFALSE;
    m_control_pipe_read_fd = -1;
    m_control_pipe_write_fd = -1;
    m_port_int = 0;
            
    memset(&m_ipv6_ip,0,sizeof(IP_ADDRESS_INFO));
    memset(&m_ipv6_local_interface_address,0,sizeof(IP_ADDRESS_INFO));
    memset(&m_ipv6_server_address,0,sizeof(IP_ADDRESS_INFO));

            
    MS_PORT_PipeCreate(&m_control_pipe_read_fd, &m_control_pipe_write_fd);
    
    XDEBUG_TRACE1_2("udp net layer initiated (pipes: %d, %d)",
            m_control_pipe_read_fd, m_control_pipe_write_fd);

}

/*===========================================================================*/
UDP_NET_LAYER::~UDP_NET_LAYER()
{

    XDEBUG_DEFINE_FUNC_INFO("udp_net_layer_destructor");
    XDEBUG_TRACE1_2("udp_net_layer_destructor closing fds (pipes: %d, %d)",
		    m_control_pipe_read_fd, m_control_pipe_write_fd);
    if( m_control_pipe_read_fd != -1)
    {
	MS_PORT_PipeClose(m_control_pipe_read_fd);
	m_control_pipe_read_fd = -1;
    }
    if( m_control_pipe_write_fd != -1)
    {
	MS_PORT_PipeClose(m_control_pipe_write_fd);
	m_control_pipe_write_fd = -1;
    }    
}    

/*===========================================================================*/
inline int  UDP_NET_LAYER::GetQuantumSize() 
{ 
    return UDP_QUNATUM_SIZE_IN_BYTES; 
}

/*===========================================================================*/
void UDP_NET_LAYER::Open()
{
    XDEBUG_DEFINE_FUNC_INFO("Open");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_0("IN");

    /* Perform open syncrous */
    net_response.tag	= E_NET_NFY_TYPE_OPEN_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= DoOpen();

    NotifyOperationDone(&net_response);
}

/*===========================================================================*/
/* void UDP_NET_LAYER::SetOpt(_in_ NET_SET_OPT_ENTRY  *p_set_opt_list, */
/* 			   _in_ int 		 list_num_entries) */
/* { */
/*     XDEBUG_DEFINE_FUNC_INFO("SetOpt");  */
/*     NET_NFY_INFO net_response; */
/*     XDEBUG_TRACE1_1("setting opt for %d num entries", list_num_entries); */

/*     net_response.tag	= E_NET_NFY_TYPE_SET_OPT_DONE; */
/*     net_response.p_user_data = m_p_user_data;	/\* user data of the client *\/ */
/*     net_response.ms_status  	= DoSetOpt(p_set_opt_list, list_num_entries); */

/*     NotifyOperationDone(&net_response);    */
/* } */


/*===========================================================================*/
void UDP_NET_LAYER::Send(_in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("Send");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_0("IN");

    /* Perform open syncrous */
    net_response.tag	= E_NET_NFY_TYPE_SEND_HEADERS_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= MS_STATUS_OK;

    NotifyOperationDone(&net_response);
}

/*===========================================================================*/
void UDP_NET_LAYER::Recv(_out_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("Recv");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_0("IN");

    net_response.tag	= E_NET_NFY_TYPE_RECV_HEADERS_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= MS_STATUS_OK;

    NotifyOperationDone(&net_response);
}

/*===========================================================================*/
void UDP_NET_LAYER::SendAndRecv(_in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("SendAndRecv");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_0("IN");

    net_response.tag	= E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= MS_STATUS_OK;

    NotifyOperationDone(&net_response);
}

/*===========================================================================*/
void UDP_NET_LAYER::Send(_out_ NET_CONTAINER<NETWORK_CHUNK> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("Send");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_0("IN");

    /* Perform open syncrous */
    net_response.tag	= E_NET_NFY_TYPE_SEND_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= MS_STATUS_NOT_IMPLEMENTED;

    NotifyOperationDone(&net_response);
}

/*===========================================================================*/
void UDP_NET_LAYER::Cancel(void)
{   
    XDEBUG_DEFINE_FUNC_INFO("Cancel");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_0("In");

    net_response.tag	= E_NET_NFY_TYPE_CANCEL_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	=  DoCancel();

    NotifyOperationDone(&net_response);
    return;
}

/*===========================================================================*/
void UDP_NET_LAYER::Close()
{
    XDEBUG_DEFINE_FUNC_INFO("Close");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_0("IN");

    net_response.tag	= E_NET_NFY_TYPE_CLOSE_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= DoClose();

    NotifyOperationDone(&net_response);
}


/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::DoCancel()
{
    XDEBUG_DEFINE_FUNC_INFO("DoCancel");
    NET_CONTROL_REQUEST request;
    XDEBUG_TRACE1_0("In");    
    
    /* fire event to the control pipe */
    /* @tbd do we want to verify that we are in the middle of read / write */
    XDEBUG_TRACE1_0("writing cancel control msg into the pipe");
    request.type = E_NET_CONTROL_TYPE_CANCEL;

    /* write to pipe */
    MS_PORT_PipeWrite(m_control_pipe_write_fd,
		      (char *)&request,
		      sizeof(request));

    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::DoOpen()
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpen");
    MS_STATUS  	ms_status = MS_STATUS_OK;
  
    struct sockaddr_in sin;
    socklen_t addrlen;

    XDEBUG_TRACE1_0("IN");
    
    m_got_something = XFALSE;
    m_is_binded = XFALSE;
    if (m_should_create_socket == XTRUE) /* reader style*/
    {
	/* creating the socket FD */
	ms_status = CreateUdpSocket();
	if(m_socket_fd == -1)
	{
	    XDEBUG_TRACE1_0("Error: failed to create socket fd");
	    ms_status = MS_STATUS_NETWORK_ERROR;
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}

	if (getsockname(m_socket_fd, (struct sockaddr *)&sin, &addrlen) == 0)
	{
	    MS_MIL_DBG_2("-MS_API- opened socket, socket fd=%d, port number=%d",m_socket_fd, sin.sin_port);
	}
	else
	{
	    XDEBUG_TRACE1_0("error getting socket's port number");
	}

    }
    else /* writer style*/
    {
	XDEBUG_TRACE1_0("doing nothing :-)");
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::DoSetOpt(_in_  NET_SET_OPT_ENTRY  *p_set_opt_list,
				  _in_  int 		list_num_entries)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetOpt");
    int 	i;    
    MS_STATUS 	ms_status = MS_STATUS_OK;

    for(i=0; i<list_num_entries; i++)
    {
	switch(p_set_opt_list[i].type)
	{
	case E_NET_SET_OPT_TYPE_INVALID:
	case E_NET_SET_OPT_TYPE_LAST:
		MS_ASSERT_ZERO("invalid type for set opt");
		break;
	case E_NET_SET_OPT_TYPE_SEND_RECV_TIMEOUT:
	case E_NET_SET_OPT_TYPE_URL:
	case E_NET_SET_OPT_TYPE_RANGE:
	case E_NET_SET_OPT_TYPE_OBJ_ACQ_TIMEOUT:
	case E_NET_SET_OPT_TYPE_CHUNKED_ENCODING:
	case E_NET_SET_OPT_TYPE_IP_TOS_VALUE:
	case E_NET_SET_OPT_TYPE_TCP_SEND_BUFFER_SIZE:	
		MS_ASSERT_ZERO("set opt is not supported!!!");
		break;
	case E_NET_SET_OPT_TYPE_NET_JITTER:
		m_network_jitter = *((uint32_t*)(&p_set_opt_list[i].value));
		XDEBUG_TRACE1_1("settting network jitter: %d", m_network_jitter);	
		break;
	case E_NET_SET_OPT_TYPE_MULTICAST_ADDRS:
		ms_status = HandleMulticastRequest((MS_MULTICAST_REQUEST*)p_set_opt_list[i].value);
		break;
	case E_NET_SET_OPT_TYPE_SOCKET_PRIORITY:
	case E_NET_SET_OPT_TYPE_CONNECTION_EST_TIMEOUT:
		/* do nothing, this opt is relevant only for HTTP */
		break;	    
	case E_NET_SET_OPT_TYPE_STREAMING_TYPE:
		/* do nothing, this opt is relevant only for FLM */
		break;
	}
    }

    return ms_status;
}


/*===========================================================================*/

/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK>  *p_net_chunks,
				_out_ unsigned int 		   *p_actual_bytes,
				_out_ XBOOL             	   *p_is_eof) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");
    
    MS_STATUS  		ms_status 	  = MS_STATUS_OK;
    int         total_recv_time = 0;

    XDEBUG_TRACE2_0("In");    
    /* if m_network_jitter > 1 we will do recv by time */
    if (m_network_jitter > 1)
    {
	total_recv_time = m_network_jitter / 2;
#ifdef MS_ENABLE_RECVMMSG_FOR_FAST_UDP
	ms_status 	= RecvMMsgByTime(p_net_chunks,
				     total_recv_time,
				     p_actual_bytes,
				     p_is_eof);
#else
	ms_status 	= RecvByTime(p_net_chunks,
				     total_recv_time,
				     p_actual_bytes,
				     p_is_eof);
#endif
	XDEBUG_TRACE1_2("RecvByTime DONE , p_actual_bytes=%d total_recv_time=%d milli-seconds", *p_actual_bytes,total_recv_time);
    }
    else
    {
	ms_status = RecvByLength(p_net_chunks,
				 p_actual_bytes,
				 p_is_eof);
    }
    return ms_status;
}
#ifdef MS_ENABLE_RECVMMSG_FOR_FAST_UDP
/*===========================================================================*/

MS_STATUS UDP_NET_LAYER::RecvMMsgByTime(_in_ NET_CONTAINER<NETWORK_CHUNK>  	*p_net_chunks,
					_in_ int                           	 total_recv_time,
					_out_ unsigned int                 	*p_actual_bytes,
					_out_ XBOOL                        	*p_is_eof)
{
    XDEBUG_DEFINE_FUNC_INFO("RecvMMsgByTime");
    
    MS_STATUS            ms_status       	      = MS_STATUS_OK;
    NET_CONTROL_REQUEST  request;
    MS_PORT_POLLFD       fds[2];
    int                  num_fds         	      = 0;
    MS_PORT_POLLFD       control_fds;
    int                  control_num_fds              = 0;
    uint32_t             start_time      	      = MS_PORT_GetTimeInMilli();
    int                  current_timeout 	      = total_recv_time; 
    int                  poll_res        	      = 0;
    int                  res                          = 0;
    NETWORK_CHUNK       *p_current_chunk;
    struct mmsghdr       msgs[VLEN];
    struct iovec         iovecs[VLEN];
    struct timespec      timeout;
    int                  bytes_recved_from_curr_chunk = 0;
    int                  total_msg_num 		      = 0;
    int                  buffer_offset 		      = 0;

    XDEBUG_TRACE2_0("In");
    
    /* init fds struct and vars */
    fds[num_fds].fd      = m_control_pipe_read_fd;
    fds[num_fds].events  = (unsigned)MS_PORT_POLLIN;
    fds[num_fds].revents = 0;
    num_fds++;
    fds[num_fds].fd      = m_socket_fd;
    fds[num_fds].events  = (unsigned)MS_PORT_POLLIN;
    fds[num_fds].revents = 0;
    num_fds++;

    control_fds.fd      = m_control_pipe_read_fd;
    control_fds.events  = (unsigned)MS_PORT_POLLIN;
    control_fds.revents = 0;
    control_num_fds++;

    *p_actual_bytes = 0;
    p_net_chunks->Begin();
    
/*     going to poll for m_send_recv_timeout.  */
/*     this poll will monitor the time out on the socket.  */    
    XDEBUG_TRACE2_1("going to poll outer poll , timeout = %d" ,
		    m_send_recv_timeout);
    poll_res = MS_PORT_Poll(fds, num_fds, m_send_recv_timeout);
    if(poll_res > 0)
    {
	/* Check if this is the control message(s) pipe */
	if ((fds[0].fd == m_control_pipe_read_fd) && (fds[0].revents & fds[0].events))
	{
	    XDEBUG_TRACE2_0("Message on Net Layer Control");
	    fds[0].revents = 0;
	    MS_PORT_PipeRead(m_control_pipe_read_fd, &request, sizeof(request));

	    /* @tbd parse the msg. for now there is only cancel msg, so no need to parse the msg.*/
	    switch(request.type)
	    {
		case E_NET_CONTROL_TYPE_INVALID:
		case E_NET_CONTROL_TYPE_LAST:
		    MS_ASSERT_ZERO("invalid type for contron request");
		    break;
		case E_NET_CONTROL_TYPE_CANCEL:
		    ms_status = MS_STATUS_OPERATION_CANCELED;		    
		    MS_GOTO_EXIT_POINT;
		    break;
	    }
	}
	else if((fds[1].fd == m_socket_fd) && (fds[1].revents & fds[1].events))
	{
	    XDEBUG_TRACE1_0("Data on socket.");
	}
    }
    else if(poll_res == 0)
    {
	XDEBUG_WARN1_0("poll returns with ZERO. timeout");
	/* there is no data or only partial data to recv on the socket fd, poll call was timed out,
	   we have to return back to the client with error*/
	ms_status = MS_STATUS_NETWORK_TIMED_OUT;       
	MS_GOTO_EXIT_POINT;
    }
    else if(poll_res < 0)
    {
	/* error occurred in the poll machanisim */
	XDEBUG_WARN1_1("FATAL ERROR poll returned err. errno = %d",errno);
	ms_status = MS_STATUS_ERROR;
	XERR_GO(ms_status == MS_STATUS_OK);
    }


    /* if we got here ms_status == MS_STATUS_OK */
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    p_current_chunk  = p_net_chunks->GetNext();	    

    while(p_current_chunk != (NETWORK_CHUNK*)XNULL)
    {	    

	/* init the msg array */
	memset(msgs, 0, sizeof(msgs));
	total_msg_num = 0;

	/* loop maximum on all the msgs */
	while (total_msg_num < VLEN)
	{	
	    buffer_offset = bytes_recved_from_curr_chunk + (BUFSIZE * total_msg_num);

	    /* if we got more room in the buffer for UDP packet*/
	    if((p_current_chunk->m_buff_length - buffer_offset) >= UDP_QUNATUM_SIZE_IN_BYTES)
	    {	    
		iovecs[total_msg_num].iov_base         = p_current_chunk->m_p_buff + buffer_offset;
		iovecs[total_msg_num].iov_len          = BUFSIZE;
		msgs[total_msg_num].msg_hdr.msg_iov    = &iovecs[total_msg_num];
		msgs[total_msg_num].msg_hdr.msg_iovlen = 1;	
		total_msg_num++;
	    }
	    else
	    {
		break;
	    }
	}
		
	/* init timeout struct */
	timeout.tv_sec  = 0;
	timeout.tv_nsec = current_timeout * 1000000; /* Milliseconds To Nanoseconds */

	XDEBUG_TRACE2_4("calling to recmmsg , total_msg_num = %d, bytes_recved_from_curr_chunk = %d, current_timeout = %d, *p_actual_bytes = %d ", 
			total_msg_num,
			bytes_recved_from_curr_chunk,
			current_timeout,
			*p_actual_bytes);
	
	res = recvmmsg(m_socket_fd, msgs, total_msg_num, 0/*MSG_WAITALL*/ , &timeout);
	if(res < 0)
	{
	    if(!((errno == EAGAIN) || (errno == EWOULDBLOCK)))
	    {
	    	XDEBUG_WARN1_1("interrupt in the network recv request occurred,trying to recv again. errno = %d",errno);
		/*XDEBUG_WARN1_0("Note that it might cause macroblocks to apear!");*/
	    }	    
	}
	else if(res == 0)
	{
	    XDEBUG_WARN1_0("PEER CLOSED THE CONNECTION !!!!!!");
	    ms_status = MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED;
	    MS_GOTO_EXIT_POINT;
	}
	else if(res > 0)
	{   
	    /* the bytes read */
	    *p_actual_bytes 	         += res * BUFSIZE;	 
	    bytes_recved_from_curr_chunk += res * BUFSIZE;
	    XDEBUG_TRACE1_3("received data , received = %d msgs, bytes_recved_from_curr_chunk = %d, p_actual_bytes = %d",
			    res,
			    bytes_recved_from_curr_chunk,
			    *p_actual_bytes);
	}	    	
	
	current_timeout = total_recv_time - (MS_PORT_GetTimeInMilli() - start_time);
	if(current_timeout <= 0)
	{
	    XDEBUG_TRACE2_1("Done rece by time , p_actual_bytes = %d", 
			    *p_actual_bytes);
	    break;
	}


	/* need to go to next chunk */
	if(p_current_chunk->m_buff_length - bytes_recved_from_curr_chunk < UDP_QUNATUM_SIZE_IN_BYTES)
	{
	    /* go to next buffer */
	    p_current_chunk = p_net_chunks->GetNext();
	    XDEBUG_TRACE1_1("total_msg_num=%d. go to next buffer (aux) or NULL",
			    total_msg_num);
	    if(p_current_chunk == (NETWORK_CHUNK*)XNULL)
            {
                /* no more chunks to reas to */
                XDEBUG_TRACE1_1("no next chunk. (p_current_chunk == XNULL) total_msg_num = %d",
                                total_msg_num);
                break;
            }
	    bytes_recved_from_curr_chunk = 0;

	}


/*     going to poll for current_timeout.  */
/*     this poll will monitor the time to recv.  */
	XDEBUG_TRACE3_2("going to poll, p_actual_bytes = %d, timeout = %d" ,
			*p_actual_bytes,
			current_timeout);	    
	poll_res = MS_PORT_Poll(&control_fds, control_num_fds, current_timeout);
	if(poll_res > 0)
	{
	    /* Check if this is the control message(s) pipe */
	    if ((control_fds.fd == m_control_pipe_read_fd) && (control_fds.revents & control_fds.events))
	    {
		XDEBUG_TRACE2_0("Message on Net Layer Control");
		control_fds.revents = 0;
		MS_PORT_PipeRead(m_control_pipe_read_fd, &request, sizeof(request));
		/* @tbd parse the msg. for now there is only cancel msg, so no need to parse the msg.*/
		switch(request.type)
		{		    
		    case E_NET_CONTROL_TYPE_INVALID:
		    case E_NET_CONTROL_TYPE_LAST:
			MS_ASSERT_ZERO("invalid type for contron request");
			break;
		    case E_NET_CONTROL_TYPE_CANCEL:
			ms_status = MS_STATUS_OPERATION_CANCELED;
			MS_GOTO_EXIT_POINT;
			break;
		} 		    
	    }
	}
	else if(poll_res == 0)
	{		
	    /* poll exit on timeout. Done recv by time */
	    XDEBUG_WARN1_0("timeout poll returned 0.");
	    MS_GOTO_EXIT_POINT;
	}
	else if(poll_res < 0)
	{
	    /* error occurred in the poll machanisim */
	    XDEBUG_WARN1_1("FATAL ERROR poll returned err. errno = %d",errno);
	    ms_status = MS_STATUS_ERROR;
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    } 
XDEBUG_EXIT_POINT:    
    return ms_status;
}

#else //#ifdef MS_ENABLE_RECVMMSG_FOR_FAST_UDP

/*===========================================================================*/

MS_STATUS UDP_NET_LAYER::RecvByTime(_in_ NET_CONTAINER<NETWORK_CHUNK>  	*p_net_chunks,
				    _in_ int                           	 total_recv_time,
				    _out_ unsigned int                 	*p_actual_bytes,
				    _out_ XBOOL                        	*p_is_eof)
{
    XDEBUG_DEFINE_FUNC_INFO("RecvByTime");
    
    MS_STATUS            ms_status       	      = MS_STATUS_ERROR;
    uint32_t             start_time      	      = MS_PORT_GetTimeInMilli();
    uint32_t             now;
    int                  waiting_for_data_timeout     = m_send_recv_timeout; 
    int                  timeout_reference            = m_send_recv_timeout;
    int 		 bytes_to_request             = 0;
    int                  res                          = 0;
    struct sockaddr_in   si_other;
    int                  slen                         = sizeof(si_other);
    int                  bytes_recved_from_curr_chunk = 0;
    NETWORK_CHUNK       *p_current_chunk;
    
    XDEBUG_TRACE2_0("In");
    
    *p_actual_bytes = 0;
    p_net_chunks->Begin();
    
    p_current_chunk = GetNextChunk(p_net_chunks, &bytes_to_request);
    /* santy check that we have at least one buffer */
    if(p_current_chunk == (NETWORK_CHUNK*)XNULL)
    {
	/* no chunks to read to */
	XDEBUG_WARN1_0("p_net_chunks is empty");	
	XERR_RAISE(ms_status,MS_STATUS_ERROR);
    }
    
    while(1)
    {
	ms_status = WaitForData(m_control_pipe_read_fd, m_socket_fd, waiting_for_data_timeout);
	if(ms_status != MS_STATUS_OK)
	{
	    if((ms_status == MS_STATUS_NETWORK_TIMED_OUT) && ((*p_actual_bytes) > 0))
	    {
		/* finished reading */
		ms_status = MS_STATUS_OK;
		break;
	    }
	    else
	    {
		XDEBUG_WARN1_1("ms_status = %s",MS_COMMON::StatusToString(ms_status));
		XERR_GO(ms_status == MS_STATUS_OK);
	    }
	}
	
	/* read from socket */
	res = recvfrom(m_socket_fd,
		       &(p_current_chunk->m_p_buff[bytes_recved_from_curr_chunk]),
		       bytes_to_request, 
		       0, 
		       (struct sockaddr *)&si_other, 
		       (socklen_t*)&slen); 		    		    
	
	
	if(res < 0)
	{
	    if(!((errno == EAGAIN) || (errno == EWOULDBLOCK)))
	    {
	    	XDEBUG_WARN1_1("interrupt in the network recv request occurred,trying to recv again. errno = %d",errno);
	    }	    
	}
	else if(res == 0)
	{
	    XDEBUG_WARN1_0("PEER CLOSED THE CONNECTION !!!!!!");
	    XERR_RAISE(ms_status,MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED);
	}
	else if(res > 0)
	{
	    if(IsDataFromCorrectSource(si_other.sin_addr) == XTRUE)
	    {
		/* need to update timeout referance */
		*p_actual_bytes 	     += res;
		bytes_recved_from_curr_chunk += res;		
		bytes_to_request 	     -= res;
		timeout_reference             = total_recv_time;
		XDEBUG_TRACE3_3("received data , received = %d, bytes_recved_from_curr_chunk = %d, p_actual_bytes = %d",
				res,
				bytes_recved_from_curr_chunk,
				*p_actual_bytes);
		
		/* no more room in this chunk  - go to next chunk*/
		if((bytes_recved_from_curr_chunk == p_current_chunk->m_buff_length) || (bytes_to_request < UDP_QUNATUM_SIZE_IN_BYTES))
		{
		    p_current_chunk = GetNextChunk(p_net_chunks, &bytes_to_request);
		    /* santy check that we have at least one buffer */
		    if(p_current_chunk == (NETWORK_CHUNK*)XNULL)
		    {
			/* no chunks to read to */
			XDEBUG_WARN1_0("p_net_chunks is null. done reading - buffer is full");	
			break;
		    }
		    bytes_recved_from_curr_chunk = 0;
		}	    	
	    }
	    else
	    {
		XDEBUG_WARN1_2("Data received from different server (%s). ignoring. expected server ip=%s",inet_ntoa(si_other.sin_addr),m_ipv6_server_address.ip);
	    }
	}
	else
	{
	    /* just to suppress MISRA.IF.NO_ELSE warning */
	}

	now = MS_PORT_GetTimeInMilli();
	/* check for wraparound */
	if(start_time > now)
	{
	    /* this is an edge case that might add to the function execution time. - we assume it`s harmless*/
	    start_time = now;
	}

	/* update timeout */	
	waiting_for_data_timeout = timeout_reference - (now - start_time);
	if(waiting_for_data_timeout <= 0)
	{
	    XDEBUG_TRACE2_1("Done rece by time , p_actual_bytes = %d", 
			    *p_actual_bytes);
	    if((*p_actual_bytes) == 0)
	    {		
		XERR_RAISE(ms_status,MS_STATUS_NETWORK_TIMED_OUT);
	    }
	    break;
	}
	
    } /* while(1) */
    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:    
    return ms_status;
}

/*===========================================================================*/

MS_STATUS UDP_NET_LAYER::WaitForData(int control_pipe_fd, int data_socket_fd, int timeout)
{
    XDEBUG_DEFINE_FUNC_INFO("WaitForData");
    MS_STATUS            ms_status                    = MS_STATUS_ERROR;
    MS_PORT_POLLFD       fds[2];
    int                  poll_res                     = 0;
    NET_CONTROL_REQUEST  request;
    XDEBUG_TRACE3_0("In");
    
    /* init fds struct and vars */
    fds[0].fd      = control_pipe_fd;
    fds[0].events  = (unsigned)MS_PORT_POLLIN;
    fds[0].revents = 0;
    fds[1].fd      = data_socket_fd;
    fds[1].events  = (unsigned)MS_PORT_POLLIN;
    fds[1].revents = 0;
    
    poll_res = MS_PORT_Poll(fds, 2, timeout);
    if(poll_res > 0)
    {
	/* Check if this is the control message(s) pipe */
	if ((fds[0].fd == control_pipe_fd) && (fds[0].revents & fds[0].events))
	{
	    XDEBUG_TRACE2_0("Message on Net Layer Control");
	    fds[0].revents = 0;
	    MS_PORT_PipeRead(control_pipe_fd, &request, sizeof(request));
	    
	    /* @tbd parse the msg. for now there is only cancel msg, so no need to parse the msg.*/
	    switch(request.type)
	    {		    
		case E_NET_CONTROL_TYPE_INVALID:
		case E_NET_CONTROL_TYPE_LAST:
		    MS_ASSERT_ZERO("invalid type for contron request");
		    ms_status = MS_STATUS_ERROR;
		    break;
		case E_NET_CONTROL_TYPE_CANCEL:
		    ms_status = MS_STATUS_OPERATION_CANCELED;
		    break;
	    } 		    
	}
	else if((fds[1].fd == data_socket_fd) && (fds[1].revents & fds[1].events))
	{
	    XDEBUG_TRACE3_0("Data on socket.");
	    ms_status = MS_STATUS_OK;
	}
	else
	{
	    /* just to suppress MISRA.IF.NO_ELSE warning */
	}
    }
    else if(poll_res == 0)
    {		
	XDEBUG_TRACE2_0("poll returns with ZERO. timeout");
	/* there is no data or only partial data to recv on the socket fd, poll call was timed out,
	   we have to return back to the client with error*/
	ms_status = MS_STATUS_NETWORK_TIMED_OUT;       
    }
    else if(poll_res < 0)
    {
	/* error occurred in the poll machanisim */
	XDEBUG_WARN1_1("FATAL ERROR poll returned err. errno = %d",errno);
	ms_status = MS_STATUS_ERROR;
    }
    else
    {
	/* just to suppress MISRA.IF.NO_ELSE warning */
    }
    return ms_status;
}

/*===========================================================================*/

NET_LAYER::NETWORK_CHUNK *UDP_NET_LAYER::GetNextChunk(NET_CONTAINER<NETWORK_CHUNK>   *p_net_chunks, int *bytes_to_request)
{
    XDEBUG_DEFINE_FUNC_INFO("GetNextChunk");
    NETWORK_CHUNK       *p_current_chunk = NULL;
    XDEBUG_TRACE2_0("In");
    
    *bytes_to_request             = 0;
    p_current_chunk  = p_net_chunks->GetNext();    
    
    while(p_current_chunk != (NETWORK_CHUNK*)XNULL)
    {
	/* Make sure thatt the chunk will with a minimal buffer size. */
	if (p_current_chunk->m_buff_length < UDP_QUNATUM_SIZE_IN_BYTES)
	{
	    XDEBUG_TRACE1_2("bytes_to_request=%d<UDP_QUNATUM_SIZE_IN_BYTES(%d). skipping the current read and moving to the next chunk", 
			    p_current_chunk->m_buff_length, UDP_QUNATUM_SIZE_IN_BYTES);
	    p_current_chunk  = p_net_chunks->GetNext();
	}
	else
	{
	    *bytes_to_request = p_current_chunk->m_buff_length;
	    break;
	}
    }
    return p_current_chunk;
}

XBOOL UDP_NET_LAYER::IsDataFromCorrectSource(struct in_addr sin_addr)
{
    XBOOL ret = XTRUE;
    struct in_addr server_sin_addr;   
    
    /* if no server address checking is needed return true*/
    if(strcmp(m_ipv6_server_address.ip,"") != 0)    
    {
	/* convert the server IP from string to binary form */
	inet_pton(AF_INET,m_ipv6_server_address.ip,&server_sin_addr);
	/* compare uint32_t`s */
	if(sin_addr.s_addr != server_sin_addr.s_addr)
	{
	    ret = XFALSE;
	}
    }
    return ret;
}


#endif //#ifdef MS_ENABLE_RECVMMSG_FOR_FAST_UDP
/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::RecvByLength(_in_ NET_CONTAINER<NETWORK_CHUNK>  *p_net_chunks,
				      _out_ unsigned int                 *p_actual_bytes,
				      _out_ XBOOL                        *p_is_eof)
{
    XDEBUG_DEFINE_FUNC_INFO("RecvByLength");
    MS_STATUS            ms_status = MS_STATUS_OK;
    int                  num_recv  = 0;
    int                  bytes_to_request;
    int                  tmpres;
    int                  recved_bytes;
    NETWORK_CHUNK       *p_current_chunk;
    XDEBUG_TRACE2_0("In");

    *p_actual_bytes =0;
    p_net_chunks->Begin();

    for(p_current_chunk = p_net_chunks->GetNext(); p_current_chunk != (NETWORK_CHUNK*)XNULL; p_current_chunk = p_net_chunks->GetNext())
    {
        /* zerowing resources before recving each chunk */
        num_recv         = 0;
        bytes_to_request = p_current_chunk->m_buff_length;
        tmpres           = 0;

        XDEBUG_TRACE2_3("start recv operation to address=%x length of %d bytes, timeout is %d",
			p_current_chunk->m_p_buff,
			bytes_to_request,
			m_send_recv_timeout);

        while(bytes_to_request > 0)
        {
            ms_status = RecvBuffer(&(p_current_chunk->m_p_buff[num_recv]), bytes_to_request, &recved_bytes);            

            /* update the last recv bytes*/
            num_recv     += recved_bytes;
		bytes_to_request  = p_current_chunk->m_buff_length - num_recv;
	    
	    if(ms_status == MS_STATUS_OPERATION_CANCELED)
		{
		XDEBUG_TRACE1_0("Operation Canceled");
		break;
	    }
	    /* go out of the function in case of non OK status, to be returned to the caller */
            XERR_GO(ms_status == MS_STATUS_OK);	    
        }
        XDEBUG_TRACE2_2("after recv %d bytes, to buff %x" , num_recv, p_current_chunk->m_p_buff);
	*p_actual_bytes += num_recv;

    }/* end of for loop */
    
    XDEBUG_TRACE2_0("ended recv from network");
XDEBUG_EXIT_POINT:
    return ms_status;
    
}
/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::RecvBuffer(_in_ char*          buffer,
				     _in_ int                 num_bytes_to_recv,
				     _out_ int               *p_recved_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("RecvBuffer");
    int 		res 	  = 0;
    MS_STATUS  		ms_status = MS_STATUS_OK;
    /* preparing data for the poll on the sokect fd */
    MS_PORT_POLLFD 	fds[2];
    int 		poll_res  = 0;
    int 		num_fds   = 0;
    NET_CONTROL_REQUEST request;


    XDEBUG_TRACE2_0("In");
    *p_recved_bytes = 0;
    /* init fds struct */
    fds[num_fds].fd 	= m_control_pipe_read_fd;
    fds[num_fds].events = (unsigned)MS_PORT_POLLIN;
    fds[num_fds].revents = 0;
    num_fds++;

    fds[num_fds].fd 	= m_socket_fd;
    fds[num_fds].events = (unsigned)MS_PORT_POLLIN;
    fds[num_fds].revents = 0;
    num_fds++;
    
    while (*p_recved_bytes < num_bytes_to_recv)
    {
        res =0;
	XDEBUG_TRACE3_3("going to poll, num_bytes_to_recv = %d, p_recved_bytes = %d, timeout = %d" ,
			num_bytes_to_recv,
			*p_recved_bytes,
			m_send_recv_timeout);
	
	poll_res = MS_PORT_Poll(fds, num_fds, m_send_recv_timeout);  /*if we didn't get data during the timeout than
								this is EOF and we should return */
        
	XDEBUG_TRACE3_2("poll returned with poll_res = %d while timeout =%d", poll_res, m_send_recv_timeout);

        if(poll_res > 0)
        {
            /* Check if this is the control message(s) pipe */
            if ((fds[0].fd == m_control_pipe_read_fd) &&  (fds[0].revents & fds[0].events))
            {
                XDEBUG_TRACE2_0("Message on Net Layer Control");
                fds[0].revents = 0;
		MS_PORT_PipeRead(m_control_pipe_read_fd, &request, sizeof(request));
		/* @tbd parse the msg. for now there is only cancel msg, so no need to parse the msg.*/
		switch(request.type)
		{
		    case E_NET_CONTROL_TYPE_INVALID:
		    case E_NET_CONTROL_TYPE_LAST:
			MS_ASSERT_ZERO("invalid type for contron request");
			break;
		    case E_NET_CONTROL_TYPE_CANCEL:
			ms_status = MS_STATUS_OPERATION_CANCELED;		    
			MS_GOTO_EXIT_POINT;
			break;
		}
            }

            if ((fds[1].fd == m_socket_fd) &&  (fds[1].revents & fds[1].events))
            {
                XDEBUG_TRACE2_0("can read from socket");
		res = recv(m_socket_fd, buffer + *p_recved_bytes, num_bytes_to_recv - *p_recved_bytes, 0);
		if(res == -1)
		{		    
		    XDEBUG_WARN1_1("interrupt in the network recv request occurred,trying to recv again. errno = %d",errno);		    
		}                
                else if(res == 0)
                {
                    XDEBUG_WARN1_0("PEER CLOSED THE CONNECTION !!!!!!");
                    ms_status = MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED;
                    break;
                }
		else
		{
		    /* just to suppress MISRA.IF.NO_ELSE warning */
		}
            }
        }
        else if(poll_res == 0)
        {
            XDEBUG_WARN1_0("poll returns with ZERO. timeout");
            /* there is no data or only partial data to recv on the socket fd, poll call was timed out,
	       we have to return back to the client with error*/
            ms_status = MS_STATUS_NETWORK_TIMED_OUT;
            break;
        }
        else if(poll_res < 0)
        {
            /* error occurred in the poll machanisim */
            XDEBUG_WARN1_1("FATAL ERROR poll returned err. errno = %d",errno);
            ms_status = MS_STATUS_ERROR;
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
	else
	{
	    /* just to suppress MISRA.IF.NO_ELSE warning */
	}

        XDEBUG_TRACE3_3("p_recved_bytes = %d, res = %d, after addtion will be %d",
			*p_recved_bytes,
			res,
			*p_recved_bytes + res);
	
        *p_recved_bytes += res;
    }
    XDEBUG_EXIT_POINT:
	XDEBUG_TRACE1_2("ms_status=%s and p_recved_bytes=%d",MS_COMMON::StatusToString(ms_status),*p_recved_bytes);
    return ms_status;

}

/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::DoClose()
{
    XDEBUG_DEFINE_FUNC_INFO("DoClose");

    MS_STATUS  	ms_status = MS_STATUS_OK;
    int res =0;
    
    XDEBUG_TRACE1_0("IN");
    
    if (m_should_create_socket == XTRUE) /* reader style*/
    {
	/* if we create the socket then also close it directly*/
	if (IsMulticast(m_ipv6_ip.ip))
	{
	    LeaveMulticastGroup(m_ipv6_ip.ip);
	}
	res = close(m_socket_fd);    
    }

    if (res == -1)
    {
	ms_status = MS_STATUS_ERROR;
    }

    return ms_status;
}
 



/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::CreateUdpSocket()
{
    XDEBUG_DEFINE_FUNC_INFO("CreateUdpSocket");
    /* generating socket_fd */
    MS_STATUS 		ms_status = MS_STATUS_OK;
    unsigned short      local_port = m_port_int; //can be 0
    int reuse = 1;
	
#ifdef MS_CONFIG_UDP_BIND_TO_ETHERNET
    struct ifreq ifr;
    int res=0;
#endif

    XDEBUG_TRACE1_0("creating UDP socket"); 

    m_socket_fd = -1;

    if((m_socket_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0)
    {
	MS_ASSERT_ZERO("failed to create socket fd");
	return MS_STATUS_NETWORK_ERROR;
    }
    XDEBUG_TRACE1_1("socket_fd=%d",m_socket_fd);

    /* Enable SO_BINDTODEVICE to bind the socket to ethernet interface */
#ifdef MS_CONFIG_UDP_BIND_TO_ETHERNET
    memset(&ifr, 0, sizeof(ifr));
    snprintf(ifr.ifr_name, sizeof("eth0"), "eth0");
    if((res=setsockopt(m_socket_fd, SOL_SOCKET, SO_BINDTODEVICE,(void *)&ifr, sizeof(ifr)))<0)
    {
        XDEBUG_ERR1_2("Failed to secksockopt:res=%d  Reason for failure: %s", res,strerror( errno ));
        MS_ASSERT_ZERO("failed to setsockopt SO_BINDTOADDR");
        return MS_STATUS_NETWORK_ERROR;
    }		
#endif

    /* Enable SO_REUSEADDR to allow multiple instances of this */
    /* application to receive copies of the multicast datagrams. */
	if(setsockopt(m_socket_fd, SOL_SOCKET, SO_REUSEADDR, (char *)&reuse, sizeof(reuse)) < 0)
    {
	MS_ASSERT_ZERO("failed to setsockopt SO_REUSEADDR");
	return MS_STATUS_NETWORK_ERROR;
    }
    XDEBUG_TRACE1_0("Setting SO_REUSEADDR...OK.\n");
    
    
   
    /* set the socket to non-block*/
    int flags = fcntl(m_socket_fd, F_GETFL);
    flags |= O_NONBLOCK;
    XDEBUG_TRACE1_1("setting 0x%X flags using fcntl after adding the NONBLOCKING bit", flags);
    fcntl(m_socket_fd, F_SETFL, flags);

    /* If we don't have an interface to bind to, will bind to any.
       note that in fusion multicast, the m_ipv6_ip.ip address is the address of the group to join and not 
       the address of an network interface on this machine */    
    ms_status = BindIfNeeded(local_port,m_ipv6_ip.ip);

    MS_XERR_AB(ms_status == MS_STATUS_OK);

    if (IsMulticast(m_ipv6_ip.ip))
    {
	ms_status = JoinMulticastGroup(m_ipv6_ip.ip);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    XDEBUG_TRACE1_0("finished to create udp socket");
XDEBUG_EXIT_POINT:    
    if (ms_status != MS_STATUS_OK && m_socket_fd != -1)
    {
	/* clean up on error if needed */
	close(m_socket_fd);
	m_socket_fd = -1;
    }
    return ms_status;
}

/*===========================================================================*/
XBOOL UDP_NET_LAYER::IsMulticast(char* p_ip_addr)
{
    /* atoi function converts the initial portion of the string to int 
       this is exactly what we need */
    int high_addr = atoi(p_ip_addr);

    /* multicast addresses range from 224.0.0.0 to 239.255.255.255 
     see http://en.wikipedia.org/wiki/Multicast_address#IPv4 */
    return XBOOLIFY(high_addr >= 224 && high_addr <= 239);	
}

/*===========================================================================*/
	

/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::HandleMulticastRequest(MS_MULTICAST_REQUEST* p_multicast_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleMulticastRequest");

    MS_STATUS ms_status = MS_STATUS_ERROR;

    MS_ASSERT(p_multicast_req != NULL);

    switch(p_multicast_req->action)
    {
	case MS_MULTICAST_ACTION_ADD:    

	    /* wiil bind to the mcast group address.  */
            /* we expact only one multicast group. */		
	    MS_ASSERT(p_multicast_req->addr_array_size == 1);
	    BindIfNeeded(p_multicast_req->port,p_multicast_req->addr_array[0].ip_address);

	    for (unsigned int i=0; i<p_multicast_req->addr_array_size; i++)
	    {
		XDEBUG_TRACE1_1("Going to join multicast address: %s", p_multicast_req->addr_array[i].ip_address);
		ms_status = JoinMulticastGroup(p_multicast_req->addr_array[i].ip_address);
		MS_XERR_AB(ms_status == MS_STATUS_OK);
	    }
	    break;
	case MS_MULTICAST_ACTION_REMOVE:
	    for (unsigned int i=0; i<p_multicast_req->addr_array_size; i++)
	    {
		XDEBUG_TRACE1_1("Going to leave multicast address: %s", p_multicast_req->addr_array[i].ip_address);
		ms_status = LeaveMulticastGroup(p_multicast_req->addr_array[i].ip_address);
		MS_XERR_AB(ms_status == MS_STATUS_OK);
	    }
	    break;
	case MS_MULTICAST_ACTION_REMOVE_ALL:
	    XDEBUG_TRACE1_0("Going to leave all multicast addresses by closing and re-opening the socket");
	    ms_status = DoClose();
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    ms_status = DoOpen();
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    break;
	case MS_MULTICAST_ACTION_INVALID:
	case MS_MULTICAST_ACTION_LAST:

	    break;
    }

XDEBUG_EXIT_POINT:    
    return ms_status;
}


MS_STATUS UDP_NET_LAYER::BindIfNeeded(_in_ unsigned short port,char *bind_ip)
{
    XDEBUG_DEFINE_FUNC_INFO("BindIfNeeded");

    MS_STATUS 		ms_status = MS_STATUS_OK;
    struct sockaddr_in 	remote_socket;
    int 		tmpres;

    XDEBUG_TRACE1_2("Call BindIfNeeded with port=%d bind_ip=%s",port,bind_ip);

    if( port == 0  || m_is_binded == XTRUE)
    {
	XDEBUG_TRACE1_2("no need to bind. port = %d m_is_binded = %s ",
			port,
			XBOOL_TO_STRING(m_is_binded));
        /* no need to do bind */
	return ms_status;
    }
        
    remote_socket.sin_family = AF_INET;

    /* If we don't have an interface to bind to, bind to any. */
    if(strcmp(bind_ip, "") == 0)
    {
	XDEBUG_TRACE1_0("bind-address was not supplied. binding the socket to ADDR_ANY"); 
	remote_socket.sin_addr.s_addr = htonl(INADDR_ANY);
    }
    else
    {
	tmpres = inet_pton(AF_INET, bind_ip, (void *)(&(remote_socket.sin_addr.s_addr)));
	if( tmpres < 0)  
	{
	    XDEBUG_TRACE1_0("Error: Can't set remote_sockest.in_addr.s_addr");
	    ms_status = MS_STATUS_NETWORK_ERROR;
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
	else
	{
	    XDEBUG_TRACE1_1("Socket will bind to address: %s", bind_ip); 
	}
    }
        
    /* set the port number and then bind the socket */
    remote_socket.sin_port = htons(port); 

    XDEBUG_TRACE1_1("call bind on local port = %d", port);
    if (bind(m_socket_fd, (struct sockaddr *)&remote_socket, sizeof(struct sockaddr)) < 0)
    {
	XDEBUG_TRACE1_0("Error: Could not bind the udp socket");
	ms_status = MS_STATUS_NETWORK_ERROR;
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    m_is_binded = XTRUE;

XDEBUG_EXIT_POINT:
    return ms_status;
}

MS_STATUS UDP_NET_LAYER::JoinMulticastGroup(char *p_group_addr)
{
    XDEBUG_DEFINE_FUNC_INFO("JoinMulticastGroup");
    MS_STATUS           ms_status = MS_STATUS_OK;    
    XDEBUG_TRACE1_0("IN");
#ifdef SYSTEM_TYPE_FUSION
    if(strcmp(m_ipv6_server_address.ip,"") != 0)
    {
	ms_status = SourceSpecificMulticastGroupAction(p_group_addr,IP_ADD_SOURCE_MEMBERSHIP);
    }
    else
    {
	ms_status = AnySourceMulticastGroupAction(p_group_addr,IP_ADD_MEMBERSHIP);
    }
#else 
    ms_status = AnySourceMulticastGroupAction(p_group_addr,IP_ADD_MEMBERSHIP);
#endif /* SYSTEM_TYPE_FUSION */
    return ms_status;
}

/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::LeaveMulticastGroup(char *p_group_addr)
{
    XDEBUG_DEFINE_FUNC_INFO("LeaveMulticastGroup");
    MS_STATUS           ms_status = MS_STATUS_OK;    
    XDEBUG_TRACE1_0("IN");
#ifdef SYSTEM_TYPE_FUSION
    if(strcmp(m_ipv6_server_address.ip,"") != 0)
    {
        ms_status = SourceSpecificMulticastGroupAction(p_group_addr,IP_DROP_SOURCE_MEMBERSHIP);
    }
    else
    {
        ms_status = AnySourceMulticastGroupAction(p_group_addr,IP_DROP_MEMBERSHIP);
    }
#else
    ms_status = AnySourceMulticastGroupAction(p_group_addr,IP_DROP_MEMBERSHIP);
#endif /* SYSTEM_TYPE_FUSION */
    return ms_status;
}

/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::AnySourceMulticastGroupAction(char *p_group_addr,int optname)
{
    XDEBUG_DEFINE_FUNC_INFO("AnySourceMulticastGroupAction");
    MS_STATUS           ms_status = MS_STATUS_OK;
    struct ip_mreq 	mreq;

    XDEBUG_TRACE1_1("IN p_group_addr=%s",p_group_addr);
    /* Clear mreq*/
    memset((void *)&mreq, 0, sizeof(struct ip_mreq));
    /* use setsockopt() to request that the kernel join a multicast group */
    mreq.imr_multiaddr.s_addr=inet_addr(p_group_addr);
    if (strcmp(m_ipv6_local_interface_address.ip, "") == 0)
    {
	/* If the bind_address is empty then use INADDR_ANY*/
	mreq.imr_interface.s_addr=htonl(INADDR_ANY);
    }
    else
    {
	mreq.imr_interface.s_addr=inet_addr(m_ipv6_local_interface_address.ip);
    }
    if (setsockopt(m_socket_fd,
		   IPPROTO_IP,
		   optname,
		   &mreq,sizeof(mreq)) < 0)
    {
	MS_ASSERT_ZERO("setsockopt for join/drop Multicast Group failed.");
	ms_status = MS_STATUS_NETWORK_ERROR;
    }    
    return ms_status;
}

#ifdef SYSTEM_TYPE_FUSION
/*===========================================================================*/
MS_STATUS UDP_NET_LAYER::SourceSpecificMulticastGroupAction(char *p_group_addr,int optname)
{
    XDEBUG_DEFINE_FUNC_INFO("SourceSpecificMulticastGroupAction");
    MS_STATUS           	 ms_status = MS_STATUS_OK;
    struct ip_mreq_source 	 mc_source_address;
    
    XDEBUG_TRACE1_1("IN p_group_addr=%s",p_group_addr);
    /* Clear group_source_req*/
    memset((void *)&mc_source_address, 0, sizeof(struct ip_mreq_source));

    if (strcmp(m_ipv6_local_interface_address.ip, "") == 0)
    {
	/* If the bind_address is empty then use INADDR_ANY*/
	mc_source_address.imr_interface.s_addr=htonl(INADDR_ANY);
    }
    else
    {
	mc_source_address.imr_interface.s_addr=inet_addr(m_ipv6_local_interface_address.ip);
    }    

    /* Group IP ADDRESS */
    mc_source_address.imr_multiaddr.s_addr = inet_addr(p_group_addr);    
    /* Source IP ADDRESS */
    mc_source_address.imr_sourceaddr.s_addr = inet_addr(m_ipv6_server_address.ip);

    /* JOIN GROUP - (S,G) */
    if(setsockopt(m_socket_fd, 
		  IPPROTO_IP, 
		  optname,
		  &mc_source_address, 
		  sizeof(struct ip_mreq_source)) < 0)
    {	
	MS_ASSERT_ZERO("setsockopt for join/drop Source Specific Multicast Group failed.");
	ms_status = MS_STATUS_NETWORK_ERROR;	
    }    
    return ms_status;
}
#endif /* SYSTEM_TYPE_FUSION */
/*===========================================================================*/
