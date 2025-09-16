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

/** @addtogroup http_net_layer http_net_layer
 * @{
 */
/**
 * 
 * @file   http_net_layer.cpp
 * @author Amiel Fisher
 * @date   Mon May 31 10:56:21 2010
 * 
 * @brief  
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include <sys/types.h>    /* for sending the content over HTTP */
#include <sys/socket.h>   /* for sending the content over HTTP */
#include <errno.h>        /* for managing  erros in the HTTP sending */
#include <netinet/in.h>   /* for htons */
#include <stdlib.h>       /* for atoi */
#include <string.h>       /* strlen, strncmp*/
#include <ctype.h>        /* isdigit*/
#include <arpa/inet.h>    /* inet_pton */
#include <netdb.h>        /* gethostbyname */
#include <stdio.h>        /* sprintf, snprintf */

/* project include files */		
extern "C"{				    
#include "ms_xdebug.h"
#include "ms_port.h"
#if defined (SYSTEM_TYPE_FUSION) 
#include "xsockopt.h" /* for xsetsockopt */
#endif
}
#include "ms_common.hpp"


#include "ms_utils.hpp"
extern "C"{
#if defined (ENABLE_STREAM_TO_NETWORK) || defined (MS_STREAM_EXPORT_FUSION)
#include "httpserver_api.h"
#endif
}

#include "item.hpp"
#include "event_mgr.hpp"
#include "http_net_layer.hpp"
#include "http_header_buffer_mgr.hpp"

using namespace MSCPP;

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
#define HEADER_DEFUALT_VALUE 0

#define NET_READER_SEND_FILE_TO_NFS 0
#define NET_WRITER_SEND_FILE_TO_NFS 0

#define HTTP_RESONSE_STATUS_1XX_CASE '1'
#define HTTP_RESONSE_STATUS_2XX_CASE '2'
#define HTTP_RESONSE_STATUS_3XX_CASE '3'
#define HTTP_RESONSE_STATUS_4XX_CASE '4'
#define HTTP_RESONSE_STATUS_5XX_CASE '5'

#define HTTP_RESPONSE_STATUS_403_1_STR "403 Forbidden - 403.1 Content Export Restricted"
#define HTTP_RESPONSE_STATUS_403_2_STR "403 Forbidden - 403.2 Resource Conflict"
#define HTTP_RESPONSE_STATUS_403_3_STR "403 Forbidden - 403.3 Proximity"
#define HTTP_RESPONSE_STATUS_403_4_STR "403 Forbidden - 403.4 Authentication"
#define HTTP_RESPONSE_STATUS_403_5_STR "403 Forbidden - 403.5 Server Entitlement"
#define HTTP_RESPONSE_STATUS_403_6_STR "403 Forbidden - 403.6 Content Export Disabled"


/** @} end addtogroup http_network_reader
 */

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_HTTP_NET_LAYER_FILE_ID, "HTTP_NET_LAYER");


/*****************************************************************************\
\ variables
\*****************************************************************************/

#if NET_READER_SEND_FILE_TO_NFS
int SrcFileFD = 0;
char FileName[] = "/NDS/bin/walla.ts";
#endif

#define NET_WRITER_SEND_FILE_TO_NFS 0 /* If set to 1, will send the data
					  to NFS also (to "/NDS/bin/walla1.ts")  for debugging */
#if defined (MS_STREAM_EXPORT_FUSION) ||defined (ENABLE_STREAM_TO_NETWORK)

extern "C"{
/*
    void HTTPSendInfoAndClose(
	HTTPSERVER_API_Connection_t http_server_conn_handle, 
	int 			socket,
	NET_CONTAINER<MSCPP::NET_LAYER::NETWORK_HEADER> *p_headers)
    {
	MSCPP::HTTP_NET_LAYER::SendInfoAndClose(http_server_conn_handle,
						 socket,
						 p_headers);
    }

    void HTTPSendErrorAndClose(
	HTTPSERVER_API_Connection_t http_server_conn_handle, 
	int 			socket,
	MS_STATUS 			ms_error_status )
    {
	MSCPP::HTTP_NET_LAYER::SendErrorAndClose(http_server_conn_handle,
						 socket,
						 ms_error_status);
    }
*/

    
};

#endif  /*#if defined (MS_STREAM_EXPORT_FUSION) ||defined (ENABLE_STREAM_TO_NETWORK) */

#if NET_WRITER_SEND_FILE_TO_NFS
int SrcFileFD = 0;
char FileName[] = "/NDS/bin/walla1.ts";
#endif

#if NET_WRITER_SEND_FILE_TO_NFS
void open_nfs_file ();
void send_nfs_file (char *p_buf, int length);
#endif

#define MS_HEADER_PREFIX "MS_Prefix."

HTTP_NET_LAYER::MappedHeader HTTP_NET_LAYER::MappingHeaders[] =
{
    {E_NETWORK_HEADER_INVALID, "invalid"},
    {E_NETWORK_HEADER_RANGE, "Range"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_RANGE, "Content-Range"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_CONTENT_LENGTH, "Content-Length"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_DRM_IV, "X-VGConnect-IV"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_DRM_LICENSE, "X-VGConnect-License"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_DRM_SUB_LICENSE, "X-VGConnect-SubLicenseIndex"}, /* NOT allowed to change this string */	          
    {E_NETWORK_HEADER_DRM_DTCP_HEADER, ""}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_CM_CONNECTION, "scid.dlna.org"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_CHUNKED_ENCODING, "Transfer-Encoding"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_GET_AVAILABLE_SEEK_RANGE, "GetAvailableSeekRange.dlna.org"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE, "availableSeekRange.dlna.org"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_TIME_SEEK_RANGE, "TimeSeekRange.dlna.org"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_CONTENT_TYPE, "Content-Type"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_GET_CONTENT_FEATURES, "getcontentFeatures.dlna.org"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_CONTENT_FEATURES, "contentFeatures.dlna.org"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_PLAY_SPEED, "PlaySpeed.dlna.org"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE, "FrameRateInTrickMode.dlna.org"}, /* NOT allowed to change this string */
    {E_NETWORK_HEADER_CONNECTION_TYPE, MS_HEADER_PREFIX "connection_type"},
    {E_NETWORK_HEADER_MS_PROTOCOL_VERSION, MS_HEADER_PREFIX "protocol_version"},
    {E_NETWORK_HEADER_SPEED, MS_HEADER_PREFIX "speed"},
    {E_NETWORK_HEADER_IS_IFRAME, MS_HEADER_PREFIX "is_iframe"},
    {E_NETWORK_HEADER_IFRAME_INTERVAL, MS_HEADER_PREFIX "iframe_interval"},
    {E_NETWORK_HEADER_FLUSH, MS_HEADER_PREFIX "flush"},
    {E_NETWORK_HEADER_GET_POSITION_METHOD, MS_HEADER_PREFIX "get_position_method"},
    {E_NETWORK_HEADER_POSITION_RETRIVED, MS_HEADER_PREFIX "position_retrived"},
    {E_NETWORK_HEADER_SYNC_NUM, MS_HEADER_PREFIX "sync_num"},
    {E_NETWORK_HEADER_RESULT_STATUS, MS_HEADER_PREFIX "result_status"},
    {E_NETWORK_HEADER_COMMAND_TYPE, MS_HEADER_PREFIX "command_type"},
    {E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE, MS_HEADER_PREFIX "command_complete_concrete_type"},
    {E_NETWORK_HEADER_MS_KEEP_ALIVE, MS_HEADER_PREFIX "Keep-Alive"},
    {E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER,MS_HEADER_PREFIX "http_callback_id"},
    {E_NETWORK_HEADER_STREAMING_MODE,MS_HEADER_PREFIX "streaming_mode"},
    {E_NETWORK_HEADER_CLIENT_JITTER,MS_HEADER_PREFIX "client_jitter"},	  
    {E_NETWORK_HEADER_CLIENT_BUFFER,"client_buffer"},
    {E_NETWORK_HEADER_CONNECTION_CLOSE,"Connection"},
    {E_NETWORK_HEADER_APP_INFO,"X-HN-AppInfo"},
    {E_NETWORK_HEADER_REQUEST, ""},
    {E_NETWORK_HEADER_RESPONSE, ""},     
    {E_NETWORK_HEADER_HOST, "Host"},
    {E_NETWORK_HEADER_ACCEPT, "Accept"},
    {E_NETWORK_HEADER_TRANSCODE_GROWING, "X-HN-Growing"},
    {E_NETWORK_HEADER_LAST, "last"}
};


#define HEADER_DELIMIT ':'
#define HTTP_HEADERS_LINE_DELIMIT "\r\n"
#define CHUNKED_HTTP_EXTENSION_LINE_DELIMIT ";"

/*****************************************************************************\
\ Non object's Functions definition								    
\*****************************************************************************/

/*****************************************************************************\
\ Functions bodies								    
\*****************************************************************************/

/*===========================================================================*/
HTTP_NET_LAYER::HTTP_NET_LAYER(_in_ const char        	*url,
        _in_ NET_NFY_FUNC   	 p_clbk_func,
			       _in_ void              	*p_user_data,
			       _in_ TRACE_ASSOCIATION   *p_parent)
    : NET_LAYER (-1, p_clbk_func,p_user_data,p_parent)
{
    XDEBUG_DEFINE_FUNC_INFO("http_net_layer_constructor");
    XDEBUG_TRACE1_3("url=%s, p_clbk_func=%x, p_user_data=%x",
            url,
            p_clbk_func,
            p_user_data);
    /* @note: up to now the client (a filter) gets the url from item variable so the pointer is not on the stack. 
       If it will change we'll have to copy this string localy */
    m_url = url;
    m_should_create_socket = XTRUE;

    m_max_connect_timout = 750; /* Default value */

    m_control_pipe_read_fd = -1;
    m_control_pipe_write_fd = -1;
#if defined(ENABLE_STREAM_TO_NETWORK) || defined(MS_STREAM_EXPORT_FUSION) || defined (ENABLE_HTTP_SERVER_SIMULATOR)
    m_httpserver_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
#endif
    MS_PORT_PipeCreate(&m_control_pipe_read_fd, &m_control_pipe_write_fd);

    XDEBUG_TRACE1_2("http net layer initiated (pipes: %d, %d)",
            m_control_pipe_read_fd, m_control_pipe_write_fd);
    m_is_chunked_encoding_mode = false;
}

/*===========================================================================*/
HTTP_NET_LAYER::HTTP_NET_LAYER(_in_ int    		 socket_fd,
        _in_ NET_NFY_FUNC  	 p_clbk_func,
			       _in_ void              	*p_user_data,
			       _in_ TRACE_ASSOCIATION   *p_parent)
    : NET_LAYER (socket_fd, p_clbk_func,p_user_data,p_parent)
{
    XDEBUG_DEFINE_FUNC_INFO("http_net_layer_constructor");
    XDEBUG_TRACE1_3("socket_fd=%d , p_clbk_func=%x, p_user_data=%x",
            socket_fd,
            p_clbk_func,
            p_user_data);

    m_url = (const char*)XNULL;
    m_should_create_socket = XFALSE;
    m_max_connect_timout = 750; /* Default value */

    m_control_pipe_read_fd = -1;
    m_control_pipe_write_fd = -1;
#if defined(ENABLE_STREAM_TO_NETWORK) || defined(MS_STREAM_EXPORT_FUSION) || defined (ENABLE_HTTP_SERVER_SIMULATOR)
    m_httpserver_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
#endif

    MS_PORT_PipeCreate(&m_control_pipe_read_fd, &m_control_pipe_write_fd);

    XDEBUG_TRACE1_2("http net layer initiated (pipes: %d, %d)",
            m_control_pipe_read_fd, m_control_pipe_write_fd);
    m_is_chunked_encoding_mode = false;
}


/*===========================================================================*/
#if defined(ENABLE_STREAM_TO_NETWORK) || defined(MS_STREAM_EXPORT_FUSION) || defined (ENABLE_HTTP_SERVER_SIMULATOR)
HTTP_NET_LAYER::HTTP_NET_LAYER(_in_ int            socket_fd,
			       _in_ HTTPSERVER_API_Connection_t http_server_handle,
			       _in_ NET_NFY_FUNC             p_clbk_func,
			       _in_ void                   *p_user_data,
			       _in_ TRACE_ASSOCIATION      *p_parent)
    : NET_LAYER (socket_fd, p_clbk_func,p_user_data,p_parent)
{
    XDEBUG_DEFINE_FUNC_INFO("http_net_layer_constructor");
    XDEBUG_TRACE1_4("socket_fd=%d , httpserver_handle=%x, p_clbk_func=%x, p_user_data=%x",
		    socket_fd,
		    http_server_handle,
		    p_clbk_func,
		    p_user_data);

    m_httpserver_handle = http_server_handle;
    m_url = (const char*)XNULL;
    m_should_create_socket = XFALSE;
    m_max_connect_timout = 750; /* Default value */    
    m_control_pipe_read_fd = -1;
    m_control_pipe_write_fd = -1;

    MS_PORT_PipeCreate(&m_control_pipe_read_fd, &m_control_pipe_write_fd);

    XDEBUG_TRACE1_2("http net layer initiated (pipes: %d, %d)",
            m_control_pipe_read_fd, m_control_pipe_write_fd);
    m_is_chunked_encoding_mode = false;
}
#endif

/*===========================================================================*/
HTTP_NET_LAYER::~HTTP_NET_LAYER()
{
    XDEBUG_DEFINE_FUNC_INFO("http_net_layer_destructor");
    XDEBUG_TRACE1_0("In");
    MS_PORT_PipeClose(m_control_pipe_read_fd);
    MS_PORT_PipeClose(m_control_pipe_write_fd);

}    

/*===========================================================================*/
char* HTTP_NET_LAYER::GetRequestUrlBuffer()
{
    return m_request_url_buffer ; 
}
/*===========================================================================*/
inline int  HTTP_NET_LAYER::GetQuantumSize() 
{ 
    /* HTTP protocol has no limit on quantum size, so return "1" */
    return 1; 
}

void  HTTP_NET_LAYER::SetOpt(_in_ NET_SET_OPT_ENTRY  *p_set_opt_list,
        _in_ int 		 list_num_entries)
{
    XDEBUG_DEFINE_FUNC_INFO("SetOpt"); 
    NET_NFY_INFO net_response;
    XDEBUG_TRACE1_1("setting opt for %d num entries", list_num_entries);

    net_response.tag	= E_NET_NFY_TYPE_SET_OPT_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= DoSetOpt(p_set_opt_list, list_num_entries);

    NotifyOperationDone(&net_response);   
}

/*===========================================================================*/
void HTTP_NET_LAYER::Cancel(void)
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
MS_STATUS HTTP_NET_LAYER::DoOpen()
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpen");
    MS_STATUS  	ms_status = MS_STATUS_OK;

    struct sockaddr_in sin;
    socklen_t addrlen;

    XDEBUG_TRACE1_0("In");

#if NET_READER_SEND_FILE_TO_NFS
    SrcFileFD= open(FileName, O_RDWR|O_CREAT);
    XDEBUG_TRACE1_1("file_fd to send to NFS is %d", SrcFileFD);
#endif

#if NET_WRITER_SEND_FILE_TO_NFS
    open_nfs_file ();
#endif

    if (m_should_create_socket == XTRUE) /* reader style*/
    {
        /* parse needed string from the url*/
        ms_status = ParseUrl(m_url,m_ip,m_port,m_page);
        XDEBUG_TRACE1_1("port number is %s", m_port);
        /* creating the cocket FD */
        ms_status = CreateTcpSocket();
        if(MS_STATUS_OK != ms_status)
        {
            XDEBUG_TRACE1_1("Error: failed to create socket fd, ms_status = %s", MS_COMMON::StatusToString(ms_status));
            XERR_GO(ms_status == MS_STATUS_OK);
        }

	/* print socket's port number */
	if (getsockname(m_socket_fd, (struct sockaddr *)&sin, &addrlen) == 0)
	{
	    MS_MIL_DBG_2("-MS_API- opened socket, socket fd=%d, port number=%d",m_socket_fd, sin.sin_port);
	}
	else
	{
	    XDEBUG_TRACE1_0("error getting socket's port number");
	}

        int flags = fcntl(m_socket_fd, F_GETFL, 0);
        XDEBUG_TRACE1_1("socket flags equal to %d set NONBLOCKING ", flags);
        fcntl(m_socket_fd, F_SETFL, flags | (O_NONBLOCK));

    }
    else /* writer style*/
    {
        int flags;
        /*@tbd shali: seems like overload of shared planner on this.
	 shared planner had to create net layer but had no socket yet. why ? */
        flags = fcntl(m_socket_fd, F_GETFL, 0);
        XDEBUG_TRACE1_1("socket flags equal to %d set NONBLOCKING  ", flags);
        fcntl(m_socket_fd, F_SETFL, flags | (O_NONBLOCK));

    }
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::DoCancel()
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
MS_STATUS HTTP_NET_LAYER::DoSetOpt(_in_ NET_SET_OPT_ENTRY 	*p_set_opt_list,
        _in_ int 		 	 list_num_entries)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetOpt");
    int 	i;    
    MS_STATUS 	ms_status = MS_STATUS_OK;
#if defined (SYSTEM_TYPE_FUSION)
    int             sock_opt = 0;
#endif
    for(i=0; i<list_num_entries; i++)
    {
        switch(p_set_opt_list[i].type)
        {
            case E_NET_SET_OPT_TYPE_INVALID:
            case E_NET_SET_OPT_TYPE_LAST:
                MS_ASSERT_ZERO("invalid type for set opt");
                break;
            case E_NET_SET_OPT_TYPE_URL:
                strcpy((char*)m_url,(const char*)p_set_opt_list[i].value);
                XDEBUG_TRACE1_1("settting new url: %s", m_url);

                /* parse needed strings from the url*/
                ms_status = ParseUrl(m_url,m_ip,m_port,m_page);
                if(ms_status != MS_STATUS_OK)
                {
                    MS_ASSERT_ZERO("Failed to parse url");
                }
                break;
	    case E_NET_SET_OPT_TYPE_SEND_RECV_TIMEOUT:
	    case E_NET_SET_OPT_TYPE_OBJ_ACQ_TIMEOUT:
		m_send_recv_timeout = *(int*)p_set_opt_list[i].value;
		break;
            case E_NET_SET_OPT_TYPE_CONNECTION_EST_TIMEOUT:
                m_max_connect_timout = (int)p_set_opt_list[i].value;
                break;
            case E_NET_SET_OPT_TYPE_STREAMING_TYPE:
                /* do nothing, this opt is relevant only for FLM */
                break;
	    case E_NET_SET_OPT_TYPE_SOCKET_PRIORITY:		
#if defined (SYSTEM_TYPE_FUSION)
		if((int)p_set_opt_list[i].value == 
		   SOCKET_PRIORITY_AV)
		{		    
		    sock_opt = XSOCKET_SO_PRIORITY_VIDEO;		    
		}
		else if((int)p_set_opt_list[i].value ==
			SOCKET_PRIORITY_DEFAULT)
		{
		    sock_opt = XSOCKET_SO_PRIORITY_BEST_EFFORT;
		}		
		else
		{
		    MS_ASSERT_ZERO("invalid socket priority");
		    break;
		}		
		/* setting the socket priority option by calling API of the NETWORK HELPER component */
		if((xsetsockopt(m_socket_fd, SOL_SOCKET, XSOCKET_SO_PRIORITY,&sock_opt, sizeof(sock_opt)) == 0))			
		{
		    /* The IPv4/6 datagrams sent out of socket fd will now carry the value 0xA0 in the TOS field */
		}
		else
		{
		    ms_status = MS_STATUS_ERROR;
		    MS_ASSERT_ZERO("failed to set the socket priority");
		}		
#else
		MS_ASSERT_ZERO("Socket priority is not implemented in non FUSION MW");
#endif
		break;
	    case E_NET_SET_OPT_TYPE_CHUNKED_ENCODING:
		XDEBUG_TRACE1_0("Setting Chunked encoding mode in HTTP net layer!");
		m_is_chunked_encoding_mode = true;
		break;
            case E_NET_SET_OPT_TYPE_RANGE:
            case E_NET_SET_OPT_TYPE_NET_JITTER:
	    case E_NET_SET_OPT_TYPE_MULTICAST_ADDRS:
                MS_ASSERT_ZERO("set opt for range/jitter/multicast is not yet supported!!!");
                break;      
    }
}

    return ms_status;
}


/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::DoClose()
{
    XDEBUG_DEFINE_FUNC_INFO("DoClose");
    MS_STATUS  	ms_status = MS_STATUS_OK;
    int res =0;
    XDEBUG_TRACE1_0("In");

    if (m_should_create_socket == XTRUE) /* reader style*/
    {
        /* if we create the socket then also close it directly*/
        res = close(m_socket_fd);
    }
    else /* writer style*/
    {
#if defined (ENABLE_STREAM_TO_NETWORK) || defined (MS_STREAM_EXPORT_FUSION) || defined (ENABLE_HTTP_SERVER_SIMULATOR)
	/* If the handle is valid, close the connection by the HTTPSERVER */
	if (m_httpserver_handle != HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE)
	{
	    XDEBUG_TRACE1_1("Closing HTTPSERVER connection, handle=0x%x", m_httpserver_handle);
	    HTTPSERVER_API_Close_Socket(m_httpserver_handle);
	    m_httpserver_handle = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
	}
#endif
    }

    if (res == -1)
    {
        ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
    }
    return ms_status;
}

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::DoSend(_in_ NET_CONTAINER<NETWORK_HEADER> *p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSend");

    char    *get_query = m_headers_buffer;
    unsigned int header_buffer_size = sizeof(m_headers_buffer);
    /* For allocating large header memory if license header present */
    char *p_header_buffer = NULL;

    unsigned int 	i;
    MS_STATUS 		ms_status      = MS_STATUS_OK;
    int                 buf_len        = 0 ; 
    int 		num_send_bytes = 0;
    XDEBUG_TRACE2_0("In - NETWORK_HEADER");

    if(XTRUE == IsSpecificHeaderPresent(p_headers, E_NETWORK_HEADER_DRM_LICENSE))
    {
        /* Allocate tempoary buffer to hold the headers */
        ms_status = HTTP_HEADER_BUFFER_MGR::AllocBuffer(E_HTTP_HEADER_BUFFER_WITH_LICENSE,
                                            &p_header_buffer,
                                            &header_buffer_size);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
        get_query = p_header_buffer;
    }

    memset(get_query,0, header_buffer_size);

    /* as part of WP2269, MAX_HEADER_LENGTH size was extremely increased (due to DRM_CLIENT_LICENSE).
       this can cause stack overflow.
       we remove this print to avoid crash in some test (HEAD request flow). CQ1810636.
       complete fix for the stack overflow is still required.
    */
//    p_headers->Print();

    /* for on the num_headers to send*/
    p_headers->Begin();

    for (i=0; i < p_headers->Size(); i++)
    {
	    /* add header info*/
        ms_status = ConvertNetworkHeaderToLine(p_headers->GetNext(),
                                              &(get_query[strnlen(get_query, header_buffer_size)]),
                                              (header_buffer_size- strnlen(get_query, header_buffer_size)));
        MS_XERR_AB(ms_status == MS_STATUS_OK);
        if(header_buffer_size > (strnlen(get_query, header_buffer_size) + strlen(HTTP_HEADERS_LINE_DELIMIT)))
        {
        /* The get_query is big enough to contain the line-delimiter */
        strcat(get_query,HTTP_HEADERS_LINE_DELIMIT);
        }
        else
        {
        MS_ASSERT_ZERO("Get request allocted buffer is too small");
        }
    }
    
    /* add http header sufix*/
    if(header_buffer_size > (strnlen(get_query,header_buffer_size) + strlen(HTTP_HEADERS_LINE_DELIMIT)))
    {
	strcat(get_query, HTTP_HEADERS_LINE_DELIMIT);
    }
    else
    {
	MS_ASSERT_ZERO("Get request allocted buffer is too small");
    }
    XDEBUG_TRACE1_1("The Headers data is: %s", get_query);
    buf_len = strnlen(get_query, header_buffer_size); 
    ms_status = SendBuffer(get_query,
			   buf_len,
			   &num_send_bytes);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
XDEBUG_EXIT_POINT:
    if(NULL != p_header_buffer)
    {
        get_query = NULL;
        ms_status = HTTP_HEADER_BUFFER_MGR::FreeBuffer(E_HTTP_HEADER_BUFFER_WITH_LICENSE, p_header_buffer);
    }
    return ms_status;
}

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::DoRecv(_out_ NET_CONTAINER<NETWORK_HEADER>  	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");
    XBOOL  		is_end_of_headers = XFALSE;
    MS_STATUS  		ms_status         = MS_STATUS_OK;
    MS_STATUS           status_line_result = MS_STATUS_OK;
    bool 		is_needed;
    NETWORK_HEADER 	header;
    XULONG content_length = 0;

    XDEBUG_TRACE2_0("In - NETWORK_HEADER");
    p_headers->Clear();
    if(m_is_chunked_encoding_mode == true) 
    {
        XDEBUG_TRACE1_0("Recv on chunked encoding implies first sending zero byte length ");
        TerminateSendOperationForChunkEncoding(); 
    }
    /* recv status line and parse it*/
    ms_status = RecvHttpLine(m_recv_line_buffer,&is_end_of_headers);

    /* in case of other status than OK, raise bail out */
    if(ms_status != MS_STATUS_OK){
	XDEBUG_WARN1_0("ms_status != MS_STATUS_OK calling MS_GOTO_EXIT_POINT");
	/* jump to exit on error */
	MS_GOTO_EXIT_POINT;
    }


    ms_status = ParseResponseStatusLineEx(m_recv_line_buffer, &status_line_result,&header);
    if(ms_status != MS_STATUS_OK){
        XDEBUG_WARN1_0("ms_status != MS_STATUS_OK calling MS_GOTO_EXIT_POINT");
        /* jump to exit on error */
        MS_GOTO_EXIT_POINT;
    }
    
    /* if we got a GET request, add the header to the headers*/
    if (E_NETWORK_HEADER_REQUEST_URL == header.m_type)
    {
	ms_status = p_headers->Insert(&header);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    /* IMPORTANT: finishing read the HTTP GET response even if the status is not OK (in this case we'll take care in the end of this function),
     we must clean the socket buffer from this response even if the status is not ok*/
    while(!is_end_of_headers)
    {
        ms_status = RecvHttpLine(m_recv_line_buffer,&is_end_of_headers);
	XERR_GO(ms_status == MS_STATUS_OK);
        if (!is_end_of_headers)
        {
            ms_status = ConvertLineToNetworkHeader(m_recv_line_buffer, true, &header, &is_needed);
	    if(ms_status != MS_STATUS_OK){
		XDEBUG_WARN1_0("ms_status != MS_STATUS_OK calling MS_GOTO_EXIT_POINT");
		/* jump to exit on error */
		MS_GOTO_EXIT_POINT;
	    }

            if (is_needed)
            {
                if(header.m_type == E_NETWORK_HEADER_CONTENT_LENGTH)
                {
                    content_length = header.u.m_content_length;
                }
                ms_status = p_headers->Insert(&header);
		if(ms_status != MS_STATUS_OK){
		    XDEBUG_WARN1_0("ms_status != MS_STATUS_OK calling MS_GOTO_EXIT_POINT");
		    /* jump to exit on error */
		    MS_GOTO_EXIT_POINT;
		}
            }
        }
    } /* while on !is_end_of_headers */

XDEBUG_EXIT_POINT:
    /* if object not found we should stop parse this response and return this status to client (without err)*/
    if(status_line_result == MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND)
    {
        if(content_length != 0)
        {
            CleanSocket(content_length);
        }
        else
        {
            XDEBUG_TRACE2_0("content length is 0 no need to clean the buffer");
        }

        XDEBUG_TRACE2_0("returned status is MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND ");
        return status_line_result;
    }
    else
    {    
        /* if the response was a valid HTTP response then return the response status */
        if (ms_status == MS_STATUS_OK)
        {
            ms_status = status_line_result;
        }
        return ms_status;
    }

    XDEBUG_TRACE2_2("finished to recv headers with status = %d and num headers = %d", ms_status, p_headers->Size());
    return ms_status;

}

MS_STATUS HTTP_NET_LAYER::DoSendHeadersAndChunks( _in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers,
						  _in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
						  _out_ unsigned int 			*p_actual_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSendHeadersAndChunks");
    
    MS_STATUS  		 ms_status = MS_STATUS_OK;
    NETWORK_CHUNK 	*p_current_chunk;
    int                 num_send_bytes = 0;
    int                 num_sent_hcunks = 0;

    *p_actual_bytes = 0;
    
    XDEBUG_TRACE1_1("num chunks to send ot net is %d",	
		    (int)p_net_chunks->Size());
    
    /* currently this function is being used for chunked HTTP only, if was called in othe context, we'll assert */
    if(m_is_chunked_encoding_mode)
    {
	
	p_net_chunks->Begin();
	
	/* operate the http send for each member in the data list */
	for(p_current_chunk = p_net_chunks->GetNext(); p_current_chunk != XNULL; p_current_chunk = p_net_chunks->GetNext())
	{
	    XDEBUG_TRACE1_2("data pointer is %x, length is %d",
			    p_current_chunk->m_p_buff,
			    p_current_chunk->m_buff_length);
	    
#if NET_WRITER_SEND_FILE_TO_NFS
	    write_nfsXo_file(p_current_chunk->m_p_buff ,p_current_chunk->m_buff_length);
#endif
	    	    
	    /* sending the extra headers only in the first chunk, shouldn't sent for the rest */
	    if(num_sent_hcunks == 0)
	    {
		ms_status = BuildAndSendChunkedHTTPLengthAndExtentions(p_current_chunk->m_buff_length,
								       p_headers); 
	    }
	    else
	    {
		ms_status = BuildAndSendChunkedHTTPLengthAndExtentions(p_current_chunk->m_buff_length,
								       NULL); 
	    }

	    if (ms_status != MS_STATUS_OK)
	    {
		MS_ASSERT_ZERO("BuildAndSendChunkedHTTPLengthAndExtentions faild");
		break;
	    }
	    
	    ms_status = SendBuffer(p_current_chunk->m_p_buff,
				   p_current_chunk->m_buff_length,
				   &num_send_bytes);
	    *p_actual_bytes += num_send_bytes;
	    
	    num_sent_hcunks ++;

	    if (ms_status != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_1("SEND BUFFER FAILED, sent bytes so far %d" , *p_actual_bytes);
		break;
	    }
	    
	    /*  in chunked encoding mode we need to end the chunk with CRLF  */
	    ms_status = SendBuffer("\r\n",
				   strlen("\r\n"),
				   &num_send_bytes);
	    
	    if (ms_status != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_0("Error sending chunk ending CRLF");
		break;
	    }
	    
	}
    }
    else
    {
	MS_ASSERT_ZERO("currently the DoSendHeadersAndChunks function is supporte only in  chuled HTTP");
    }
    
    return ms_status;	
}


MS_STATUS HTTP_NET_LAYER::TerminateSendOperationForChunkEncoding()
{

    XDEBUG_DEFINE_FUNC_INFO("TerminateSendOperationForChunkEncoding");
    int 		num_send_bytes = 0;
    MS_STATUS ms_status = MS_STATUS_OK; 
    /*passing NULL as we dont have chunk extension headers */
    ms_status = BuildAndSendChunkedHTTPLengthAndExtentions(0, NULL); 
    if(ms_status == MS_STATUS_OK)
    {
        ms_status = SendBuffer("\r\n",
                           strlen("\r\n"),
                           &num_send_bytes);
    }
    if (ms_status != MS_STATUS_OK)
    {
        XDEBUG_WARN1_0("Error sending chunk ending CRLF");
    }
    return ms_status;
}
/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK>  	*p_net_chunks,
        _out_ unsigned int 			*p_actual_bytes,
        _out_ XBOOL             		*p_is_eof)
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");
    MS_STATUS  		 ms_status = MS_STATUS_OK;
    int 		 num_recv  = 0;
    int 		 bytes_to_request;
    int 		 tmpres;
    int 		 recved_bytes;
    NETWORK_CHUNK 	*p_current_chunk;
#if NET_READER_SEND_FILE_TO_NFS
    int 		 res; 
#endif

    *p_actual_bytes =0;
    p_net_chunks->Begin();

    for(p_current_chunk = p_net_chunks->GetNext(); 
        p_current_chunk != (NETWORK_CHUNK*)XNULL;
        p_current_chunk = p_net_chunks->GetNext())
    {  
        /* zerowing resources before recving each chunk */
        num_recv       	 = 0;
        bytes_to_request = p_current_chunk->m_buff_length;
        tmpres 	 	 = 0;

        XDEBUG_TRACE1_3("start recv operation to address=%x length of %d bytes, timeout is %d",
                p_current_chunk->m_p_buff,
                bytes_to_request,
                m_send_recv_timeout);

        while(bytes_to_request > 0)
        {
            ms_status = RecvBuffer(&(p_current_chunk->m_p_buff[num_recv]), bytes_to_request, &recved_bytes);

            /* update the last recv bytes*/
            num_recv 	 += recved_bytes;
            bytes_to_request  = p_current_chunk->m_buff_length - num_recv;

	    if(ms_status == MS_STATUS_OPERATION_CANCELED)
	    {		
		XDEBUG_TRACE1_0("Operation Canceled");
		/* we use break and not XERR_GO, as we still want to write 
		   the bytes we managed to read to file on NFS. */
		break;
	    }
	    /* go out of the function in case of non OK status, to be returned to the caller */
            XERR_GO(ms_status == MS_STATUS_OK);	    
        }
        XDEBUG_TRACE1_2("after recv %d bytes, to buff %x" , num_recv, p_current_chunk->m_p_buff);
        *p_actual_bytes += num_recv;

#if NET_READER_SEND_FILE_TO_NFS
        res = write(SrcFileFD, p_current_chunk->m_p_buff ,num_recv);
        XDEBUG_TRACE2_1("%d bytes were wrriten to the file on NFS", num_recv + tmpres);
#endif

	/* in case operation was canceled, exit the for loop */
	XERR_GO(ms_status == MS_STATUS_OK);

    }/* end of for loop */

    XDEBUG_TRACE1_0("ended recv from network");
XDEBUG_EXIT_POINT:
    return ms_status;

}

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::DoSend(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
        _out_ unsigned int 			*p_actual_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSend");
    MS_STATUS  		 ms_status = MS_STATUS_OK;
    NETWORK_CHUNK 	*p_current_chunk;
    int                 num_send_bytes = 0;
    *p_actual_bytes = 0;
    p_net_chunks->Begin();

    /* operate the http send for each member in the data list */
    for(p_current_chunk = p_net_chunks->GetNext(); p_current_chunk != XNULL; p_current_chunk = p_net_chunks->GetNext())
    {
        XDEBUG_TRACE2_2("data pointer is %x, length is %d",
                p_current_chunk->m_p_buff,
                p_current_chunk->m_buff_length);

#if NET_WRITER_SEND_FILE_TO_NFS
        write_nfsXo_file(p_current_chunk->m_p_buff ,p_current_chunk->m_buff_length);
#endif
	
	if(m_is_chunked_encoding_mode)
	{
	    /*passing NULL as we dont have chunk extension headers */
	    ms_status = BuildAndSendChunkedHTTPLengthAndExtentions(p_current_chunk->m_buff_length,
								   NULL); 
	    if (ms_status != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_0("BuildAndSendChunkedHTTPLengthAndExtentions faild");
		break;
	    }
	}

        ms_status = SendBuffer(p_current_chunk->m_p_buff,
			       p_current_chunk->m_buff_length,
			       &num_send_bytes);
        *p_actual_bytes += num_send_bytes;

        if (ms_status != MS_STATUS_OK)
	{
	    XDEBUG_WARN1_1("SEND BUFFER FAILED, sent bytes so far %d" , *p_actual_bytes);
	    break;
	}
	/*if we are in chunked encoding mode then we need to end the chunk with CRLF  */
	if(m_is_chunked_encoding_mode)
	{
	    ms_status = SendBuffer("\r\n",
				   strlen("\r\n"),
				   &num_send_bytes);
	    
	    if (ms_status != MS_STATUS_OK)
	    {
		XDEBUG_WARN1_0("Error sending chunk ending CRLF");
		break;
	    }
	}
    }

    return ms_status;
}

MS_STATUS HTTP_NET_LAYER::BuildAndSendChunkedHTTPLengthAndExtentions(_in_ unsigned int 			 length,
								     _in_ NET_CONTAINER<NETWORK_HEADER> *p_net_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildAndSendChunkedHTTPLengthAndExtentions");

    char            *length_and_extentions_buff = m_headers_buffer;
    unsigned int    header_buffer_size = sizeof(m_headers_buffer);
    /* For allocating large header memory if license header present */
    char *p_header_buffer = NULL;
    unsigned int 	i;
    MS_STATUS 		ms_status      = MS_STATUS_OK;
    int                 buf_len        = 0 ; 
    int 		num_send_bytes = 0;
    XDEBUG_TRACE1_0("In");

    if(XTRUE == IsSpecificHeaderPresent(p_net_headers, E_NETWORK_HEADER_DRM_LICENSE))
    {
        /* Allocate tempoary buffer to hold the headers */
        ms_status = HTTP_HEADER_BUFFER_MGR::AllocBuffer(E_HTTP_HEADER_BUFFER_WITH_LICENSE,
                                            &p_header_buffer,
                                            &header_buffer_size);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
        length_and_extentions_buff = p_header_buffer;
    }

    memset(length_and_extentions_buff,0, header_buffer_size);

    /*add the length */
    sprintf(length_and_extentions_buff, "%X", length);

    /* add chunk encoding extension if available */
    if(p_net_headers != NULL)
    {
	/*add chunk extenssions  */
	p_net_headers->Print();
	/* start from the first header*/
	p_net_headers->Begin();
	for (i=0; i < p_net_headers->Size(); i++)
	{
        /* Check if enough space available and add delimiter **before** the header */
        if(header_buffer_size > (strnlen(length_and_extentions_buff,header_buffer_size)+strlen(CHUNKED_HTTP_EXTENSION_LINE_DELIMIT)))
        {
            strcat(length_and_extentions_buff,CHUNKED_HTTP_EXTENSION_LINE_DELIMIT);
        }
        else
        {
            MS_ASSERT_ZERO("Get request allocted buffer is too small");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
        }

	    /* add header info*/
	    ms_status = ConvertNetworkHeaderToLine(p_net_headers->GetNext(),
            &(length_and_extentions_buff[strnlen(length_and_extentions_buff,header_buffer_size)]),
            (header_buffer_size- strnlen(length_and_extentions_buff,header_buffer_size)));
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    }
    
    /*add CRLF to end the length and extensions part, verify there is enough space for the null terminator */
    
    if ((strnlen(length_and_extentions_buff, header_buffer_size) + 3) < header_buffer_size)
    {
	strcat(length_and_extentions_buff, "\r\n");
    }
    else
    {
	MS_ASSERT_ZERO("Get request allocted buffer is too small for end of line");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    XDEBUG_TRACE1_1("The Headers data is: %s", length_and_extentions_buff);
    buf_len = strnlen(length_and_extentions_buff,header_buffer_size);
    ms_status = SendBuffer(length_and_extentions_buff,
			   buf_len,
			   &num_send_bytes);
XDEBUG_EXIT_POINT:
    if(NULL != p_header_buffer)
    {
        length_and_extentions_buff = NULL;
        ms_status = HTTP_HEADER_BUFFER_MGR::FreeBuffer(E_HTTP_HEADER_BUFFER_WITH_LICENSE, p_header_buffer);
    }
    
    XDEBUG_TRACE1_1("returning with status=%s",MS_COMMON::StatusToString(ms_status));
    return ms_status;

}

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::SendBuffer(_in_ const char* 	buffer, 
				     _in_  int 	        num_bytes_to_send,
				     _out_ int	 	*p_send_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("SendBuffer");
    int 		res =0;
    MS_STATUS  		ms_status = MS_STATUS_OK;
    /* preparing data for the poll on the sokect fd */
    MS_PORT_POLLFD 	fds[2];
    int 		poll_res  = 0;
    int 		num_fds   = 0;
    NET_CONTROL_REQUEST request;
    

    XDEBUG_TRACE2_0("In");
    *p_send_bytes = 0;
    /* init fds struct */
    fds[num_fds].fd 	= m_control_pipe_read_fd;
    fds[num_fds].events = (unsigned)MS_PORT_POLLIN;
    fds[num_fds].revents = 0;
    num_fds++;

    fds[num_fds].fd 	= m_socket_fd;
    fds[num_fds].events = (unsigned)MS_PORT_POLLOUT;
    fds[num_fds].revents = 0;
    num_fds++;

    while (*p_send_bytes < num_bytes_to_send)
    {
        res =0;

        XDEBUG_TRACE3_3("going to poll, num_bytes_to_send = %d, p_send_bytes = %d, timeout = %d" ,
                        num_bytes_to_send,
                        *p_send_bytes,
                        m_send_recv_timeout);

        poll_res = MS_PORT_Poll(fds, num_fds, m_send_recv_timeout);  /*if we didn't get data during the timeout than
								       this is EOF and we should return */
    
	XDEBUG_TRACE3_2("poll returned with poll_res = %d while timeout =%d", poll_res, m_send_recv_timeout);

        if(poll_res > 0)
        {
            /* Check if this is the control message(s) pipe */
            if ((fds[0].fd == m_control_pipe_read_fd) && fds[0].revents)
            {
		if (IsReceivedExpectedPollEvent(fds[0].revents, MS_PORT_POLLIN))
		{
		    XDEBUG_TRACE1_0("Message on Net Layer Control");
		    fds[0].revents = 0;
		    MS_PORT_PipeRead(m_control_pipe_read_fd, &request, sizeof(request));
		    /* @tbd parse the msg. for now there is only cancel msg, so no need to parse the msg.*/
		    ms_status = MS_STATUS_OPERATION_CANCELED;
		    break;
		}
		else
		{
		    /* poll returned error event */
		    XDEBUG_WARN1_1("Poll on control-pipe returned error event - poll's revevnts = %p", fds[0].revents);
		    ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
		    break;
		}
            }

            if ((fds[1].fd == m_socket_fd) && fds[1].revents)
            {
		if (IsReceivedExpectedPollEvent(fds[1].revents, MS_PORT_POLLOUT))
		{
		    XDEBUG_TRACE2_0("can send to socket");
		    res = send(m_socket_fd, buffer + *p_send_bytes, num_bytes_to_send - *p_send_bytes, 0);
		    if(res == -1)
		    {		   		    			
			if ((errno == EINTR) || (errno == EAGAIN) || (errno == EWOULDBLOCK))
			{
			    XDEBUG_WARN1_1("interrupt in the network send request occurred,trying to"
                                           "send again. errno = %d",errno);		    
			}                
			else
			{
			    XDEBUG_WARN1_1("Failed to send. errno = %d", errno);
			    ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
			    break;
			}
		    }                
		}
                else if (fds[1].revents & MS_PORT_POLLHUP)
                {
                    /* poll returned client hangup, POLLOUT and POLLHUP are mutually exclusive */
                    XDEBUG_WARN1_0("PEER CLOSED THE CONNECTION !!!!!!");
                    ms_status = MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED;
                    break;
                }
		else
		{
		    /* poll returned error event */
		    XDEBUG_WARN1_1("Poll on socket-fd returned error event  - poll's revevnts = %p", fds[1].revents);
		    ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
		    break;
		}
            }

            /* exit the function and report the specific err code in case send wasn't succeeded */
            XERR_GO(ms_status == MS_STATUS_OK);

        }
        else if(poll_res == 0)
        {
            XDEBUG_WARN1_0("poll returns with ZERO. timeout");
            /* cannot send all data on the socket fd, poll call was timed out,
	       we have to return back to the client with error*/
            ms_status = MS_STATUS_NETWORK_TIMED_OUT;
            break;
        }
        else if(poll_res < 0)
        {
            /* error occurred in the poll machanisim */
            XDEBUG_WARN1_1("FATAL ERROR poll returned err. errno = %d",errno);
            ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
	else
	{
	    /* just to suppress MISRA warning */
	}
	
        XDEBUG_TRACE3_3("p_send_bytes = %d, res = %d, after addtion will be %d",
                *p_send_bytes,
                res,
                *p_send_bytes + res);

        *p_send_bytes += res;
    }
    XDEBUG_EXIT_POINT:
	XDEBUG_TRACE1_2("ms_status=%s , p_send_bytes=%d",MS_COMMON::StatusToString(ms_status),*p_send_bytes);
    return ms_status;
}


/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::RecvBuffer(_in_ char* 	 buffer, 
				     _in_ int 		 num_bytes_to_recv,
				     _out_ int		*p_recved_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("RecvBuffer");
    int 		res =0;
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
	XDEBUG_TRACE2_3("going to poll, num_bytes_to_recv = %d, p_recved_bytes = %d, timeout = %d" ,
			num_bytes_to_recv,
			*p_recved_bytes,
			m_send_recv_timeout);

        poll_res = MS_PORT_Poll(fds, num_fds, m_send_recv_timeout);  /*if we didn't get data during the timeout than
								  this is EOF and we should return */	    	   	    	          
        
        XDEBUG_TRACE2_2("poll returned with poll_res = %d while timeout =%d", poll_res, m_send_recv_timeout);

        if(poll_res > 0)
        {
            /* Check if this is the control message(s) pipe */
            if ((fds[0].fd == m_control_pipe_read_fd) && fds[0].revents)
            {
                XDEBUG_TRACE2_0("Message on Net Layer Control");
		if (IsReceivedExpectedPollEvent(fds[0].revents, MS_PORT_POLLIN))
		{
		    fds[0].revents = 0;
		    MS_PORT_PipeRead(m_control_pipe_read_fd, &request, sizeof(request));
		    switch(request.type)
		    {
			case E_NET_CONTROL_TYPE_INVALID:
			case E_NET_CONTROL_TYPE_LAST:
			    MS_ASSERT_ZERO("invalid type for contron request");
			    break;
			case E_NET_CONTROL_TYPE_CANCEL:
			    ms_status = MS_STATUS_OPERATION_CANCELED;		    
			    break;
		    }
		}
		else
		{
		    /* poll returned error event */
		    XDEBUG_WARN1_1("Poll on control-pipe returned error event  - poll's revevnts = %p", fds[0].revents);
		    ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
		    break;
		}
            }

            if ((fds[1].fd == m_socket_fd) && fds[1].revents)
            {
		if (IsReceivedExpectedPollEvent(fds[1].revents, MS_PORT_POLLIN))
		{
		    XDEBUG_TRACE2_0("can read from socket");
		    res = recv(m_socket_fd, buffer + *p_recved_bytes, num_bytes_to_recv - *p_recved_bytes, 0);
		    if(res == -1)
		    {
			if ((errno == EINTR) || (errno == EAGAIN) || (errno == EWOULDBLOCK))
			{
			    XDEBUG_WARN1_1("interrupt in the network recv request occurred,trying to recv again. errno = %d",errno);		    
			}                
			else
			{
			    XDEBUG_WARN1_1("Failed to recv. errno = %d",errno);		    			    
			    ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
			    break;
			}
		    }                
		    else if(res == 0)
		    {
			XDEBUG_WARN1_0("PEER CLOSED THE CONNECTION !!!!!!");
			ms_status = MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED;
			break;
		    }
		    else
		    {
			/* just to suppress MISRA warning */
		    }
		}
		else
		{
		    /* poll returned error event */
		    XDEBUG_WARN1_1("Poll on socket-fd returned error event  - poll's revevnts = %p", fds[1].revents);
		    ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
		    break;
		}
            }

	    if(ms_status != MS_STATUS_OK){
		XDEBUG_WARN1_0("ms_status != MS_STATUS_OK calling MS_GOTO_EXIT_POINT");
		/* exit the function and report the specific err code in case receive wasn't succeeded */
		MS_GOTO_EXIT_POINT;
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
            XDEBUG_WARN1_1("FATAL ERROR poll returned errerrno = %d",errno);
            ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
	else
	{
	    /* just to suppress MISRA.IF.NO_ELSE warning */
	}
	
        XDEBUG_TRACE2_3("p_recved_bytes = %d, res = %d, after addtion will be %d",
                *p_recved_bytes,
                res,
                *p_recved_bytes + res);

        *p_recved_bytes += res;
    }
XDEBUG_EXIT_POINT:	
    return ms_status;

}


/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::ParseUrl(_in_ const char *url, 
        _out_ char *ip,
        _out_ char *port,
        _out_ char *page) const
{
    XDEBUG_DEFINE_FUNC_INFO("ParseUrl");
    const  char                	*p_addr_start;
    const  char                	*p_addr_end;
    const  char                	*p_port_end;

    XBOOL        has_port_in_url = XTRUE;


    MS_STATUS  	 ms_status = MS_STATUS_OK;
    /* the template of the http request up to WP 1301 is: http://<GateWay_host>:<GateWat_port>/catalog_id-CMConnectionId */
    p_addr_start = strstr(url, "http://");
    if (p_addr_start == NULL)
    {
        XDEBUG_WARN1_0("Error: URL should start with http://");
        ms_status = MS_STATUS_NETWORK_ERROR;
        MS_XERR_AB(ms_status == MS_STATUS_OK);
    }

    p_addr_end = strstr(p_addr_start+7, ":");
    if (p_addr_end == NULL)
    {
        /* if there is no ":" after the IP address, unset the flag that indicate port presence in the URL */
        has_port_in_url = XFALSE;

        p_addr_end = strstr(p_addr_start+7, "/");
        if (p_addr_end == NULL)
        {
            XDEBUG_WARN1_0("Error: URL should start with http://<ip_address>:<Port_Number> or http://<ip_address>/... ");
            ms_status = MS_STATUS_NETWORK_ERROR;
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
    }

    /* parsing the ip address  from the URL */       
    strncpy(ip, p_addr_start+7, p_addr_end - (p_addr_start + 7));
    ip[p_addr_end - (p_addr_start + 7)] = 0; /* adding null termoinator */
    XDEBUG_TRACE1_1("IP address is %s", ip);

    if(has_port_in_url == XTRUE)
    {	
        /* parsing the port number from the URL */
        p_port_end = strstr(p_addr_end + 1, "/");
        if(p_port_end == NULL)
        { /* there is NO "/" afetr the port number in the URL, so our limiter should be the null terminatore char */
            strcpy(port, p_addr_end + 1);
            p_port_end = p_addr_end + strlen(port);
        }
        else
        {
            strncpy(port, p_addr_end + 1, p_port_end - (p_addr_end + 1));
            port[p_port_end - (p_addr_end + 1)] = 0; /* adding null termoinator */
        }
        XDEBUG_TRACE1_1("Port number is %s", port);

        if(p_port_end[0] == '/')
        {
            p_port_end++;
            XDEBUG_WARN1_0("Removing leading \"/\", ");
        }

        /* parsing the page from the URL  (assuming the url string end with null terminator)*/
        strncpy(page,p_port_end, (strlen(url) - (p_port_end - p_addr_start)));
        XDEBUG_TRACE1_1("page is %s", page);
    }
    else
    {
        /* if the port is not part of the url, using the defalut port for http (80)*/
        /* 	port = "80\0"; /\* '\0' = null terminator *\/ */
        strcpy(port,"80\0");

        XDEBUG_TRACE1_1("port number is %s", port);
        /* parsing the page from the URL. if there is no port, than the page is the rest of the url (until the null terminator)*/
        strcpy(page,p_addr_end + 1);
        XDEBUG_TRACE1_1("page is %s", page);
    }

    XDEBUG_EXIT_POINT:
    return ms_status;
} 

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::CreateTcpSocket()
{
    XDEBUG_DEFINE_FUNC_INFO("CreateTcpSocket");
    /* generating socket_fd */
    struct sockaddr_in 	remote_socket;
    struct hostent * my_host_ent;
    struct in_addr **my_addr_list;  
    int tmpres = 0;
    MS_STATUS 		ms_status = MS_STATUS_OK;

    int flags;


    XDEBUG_TRACE1_0("In");
    if((m_socket_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) < 0)
    {
        MS_ASSERT_ZERO("failed to create socket fd");
        ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
        XERR_GO(ms_status == MS_STATUS_OK);
    }
    XDEBUG_TRACE1_1("socket_fd=%d",m_socket_fd);
    remote_socket.sin_family = AF_INET;
    XDEBUG_TRACE1_1("Incoming IP %s", m_ip);

    my_host_ent = gethostbyname(m_ip);

    if (my_host_ent != NULL)
    {
        my_addr_list = (struct in_addr **)my_host_ent->h_addr_list;
        if (my_addr_list[0] != NULL)
        {
            XDEBUG_TRACE1_1("Actual IP Address %s ", inet_ntoa(*my_addr_list[0]));
            tmpres = inet_pton(AF_INET, inet_ntoa(*my_addr_list[0]), (void *)(&(remote_socket.sin_addr.s_addr)));
        }
    }

    if( tmpres < 0)  
    {
        XDEBUG_WARN1_0("Error: Can't set remote_sockest.in_addr.s_addr");
        ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
        XERR_GO(ms_status == MS_STATUS_OK);
    }

    /* set the port number and connect */
    remote_socket.sin_port = htons(atoi(m_port)); 

    /* Get the socket current flags */
    flags = fcntl(m_socket_fd, F_GETFL, 0);
    if( -1 ==  flags)  
    {
        XDEBUG_WARN1_1("Error: Failed to get the socket flags. errno=%d", errno);
        ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
        XERR_GO(ms_status == MS_STATUS_OK);
    }
    else
    {
        XDEBUG_TRACE1_1("socket flags equal to %d ", flags);
    }
    /* Set the socket current flags to (current | NON_BLOCKING)*/
    tmpres = fcntl(m_socket_fd, F_SETFL, flags | (O_NONBLOCK));
    if( -1 ==  tmpres)  
    {
        XDEBUG_WARN1_1("Error: Failed to set the socket to non blocking. errno=%d", errno);
        ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
        XERR_GO(ms_status == MS_STATUS_OK);
    }
    

    /* The call is expected to fail, as the fd is set to NONBLOCK. The poll
     * call down the road will bound the connect attempts using a timeout value. */
    connect(m_socket_fd, (struct sockaddr *)&remote_socket, sizeof(struct sockaddr));

    /* Note: a failure upon connect() should not cause assert.
     *  This kind of failure should be dealt in the upper layers.
     *  http_net_layer should only expose the reason to the failure.
     *  The exception to the above is a failure on the m_control_pipe_read_fd ,which
     *  is internal, and a failure on poll().*/
    ms_status = WaitForConnect();
   
   XDEBUG_TRACE1_0("finished to connect tcp socket");
XDEBUG_EXIT_POINT:
    if ((MS_STATUS_OK != ms_status)
            && (-1 != m_socket_fd))
    {
        XDEBUG_TRACE1_0("CreateTCPSocket failed, closing the socket fd");
        close(m_socket_fd);
        m_socket_fd = -1;
    }
   return ms_status;
}

MS_STATUS HTTP_NET_LAYER::WaitForConnect()
{
    XDEBUG_DEFINE_FUNC_INFO("WaitForConnect");

    MS_STATUS       ms_status = MS_STATUS_OK;
    /* preparing data for the poll on the sokect fd */
    MS_PORT_POLLFD  fds[2];
    int         poll_res  = 0;
    int         num_fds   = 0;
    NET_CONTROL_REQUEST request;

    XDEBUG_TRACE1_0("In");

    /* initialize fds structure */
    fds[num_fds].fd     = m_control_pipe_read_fd;
    fds[num_fds].events = (unsigned)MS_PORT_POLLIN;
    fds[num_fds].revents = 0;
    num_fds++;

    /* We will be polling on write events for the socket. This way we will be able to tell when the connect succeeded */
    fds[num_fds].fd     = m_socket_fd;
    fds[num_fds].events = (unsigned)MS_PORT_POLLOUT;
    fds[num_fds].revents = 0;
    num_fds++;

   poll_res = MS_PORT_Poll(fds, num_fds, m_send_recv_timeout);

   if(poll_res > 0)
   {
       /* Check if this is the control message(s) pipe */
       if ((fds[0].fd == m_control_pipe_read_fd) && fds[0].revents)
       {
           XDEBUG_TRACE1_0("Message on Net Layer Control");
	   if (IsReceivedExpectedPollEvent(fds[0].revents, MS_PORT_POLLIN))
           {
               MS_PORT_PipeRead(m_control_pipe_read_fd, &request, sizeof(NET_CONTROL_REQUEST));
               fds[0].revents = 0;
               /* @tbd parse the msg. for now there is only cancel msg, so no need to parse the msg.*/
               ms_status = MS_STATUS_OPERATION_CANCELED;
           }
           else
           {
               XDEBUG_WARN1_1("Poll returned error event. revents = %p", fds[0].revents);
               ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
           }
       }
       else if ((fds[1].fd == m_socket_fd) && fds[1].revents)
       {
	   if (IsReceivedExpectedPollEvent(fds[1].revents, MS_PORT_POLLOUT))
           {
               XDEBUG_TRACE1_0("Can write to socket - connect() succeeded");
           }
           else
           {
               XDEBUG_WARN1_1("Failed to connect. Poll returned error. revents = %p", fds[1].revents);
               ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
           }
       }
       else
       {
	   /* just to suppress MISRA.IF.NO_ELSE warning */
       }
   }
   else if(poll_res == 0)
   {
       XDEBUG_WARN1_0("poll returns with ZERO. timeout");
       /* there is no data to recv on the socket fd, poll call was timed out,
      we have to return back to the client with error*/
       ms_status = MS_STATUS_NETWORK_TIMED_OUT;
   }
   else if(poll_res < 0)
   {
       /* error occurred in the poll machanisim */
       XDEBUG_WARN1_0("FATAL ERROR poll returned err");
       ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
       XERR_GO(ms_status == MS_STATUS_OK);
   }
   else
   {
       /* just to suppress MISRA.IF.NO_ELSE warning */
   }

   XDEBUG_TRACE1_0("finished to connect tcp socket");
XDEBUG_EXIT_POINT:
   return ms_status;
}

XBOOL HTTP_NET_LAYER::IsSpecificHeaderPresent(NET_CONTAINER<NETWORK_HEADER>* p_headers,
                                                  NETWORK_HEADER_TYPE network_header_type)
{
    XBOOL is_header_present = XFALSE;
    unsigned int index;

    if(NULL != p_headers)
    {
        p_headers->Begin();
       
        for (index=0U; index < p_headers->Size(); index++)
        {
            if((p_headers->GetNext())->m_type == network_header_type)
            {
                is_header_present = XTRUE;
                break;
            }
        }
    }

    return is_header_present;
}

#if defined (MS_STREAM_EXPORT_FUSION) ||defined (ENABLE_STREAM_TO_NETWORK)

void HTTP_NET_LAYER::SendErrorAndClose(
    HTTPSERVER_API_Connection_t http_server_conn_handle, 
    int 			socket,
    MS_STATUS 			ms_error_status )
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendErrorAndClose");
    HTTP_NET_LAYER::HTTP_ERROR_REQ_MESSAGE 	req;
    XDEBUG_TRACE1_0("In");
    
    memset(&req,0,sizeof(req));
    req.http_server_conn_handle = http_server_conn_handle; 
    req.socket = socket; 
    req.ms_error_status  = ms_error_status; 
    THREAD_POOL_SwitchToThread(HandleAsyncSendErrorAndClose,   /*can find a more generic function, but currently this is the only one needed..*/
			       E_THREAD_POOL_TYPE_NETWORK_ERRORS,
			       NULL,
			       &req,
			       sizeof(req),
			       "E_HTTP_NET_OP_TYPE_SEND_ERROR_AND_CLOSE");
}
/** 
 * @brief send information and close the socket. Notify completeness by the callback function parameter. 
 * @param socket_fd soket on which info should be sent on . 
 * @param p_headers containter of headers to send. memory of this param should be managed by the caller function 
 *                                                 and should not be freed as long as the callback is not returned.
 * 
 * @temporal asynchronous, immediate
 */
void HTTP_NET_LAYER::SendInfoAndClose(
    HTTP_OperationComplete      callback_func,
    void                        *p_user_data,
    HTTPSERVER_API_Connection_t http_server_conn_handle, 
    int 			socket_fd,
    NET_CONTAINER<MSCPP::NET_LAYER::NETWORK_HEADER> *p_headers)
{
    
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendInfoAndClose");
    HTTP_NET_LAYER::HTTP_INFO_REQ_MESSAGE 	req;
    XDEBUG_TRACE1_0("In");
    
    memset(&req,0,sizeof(req));
    req.callback_func = callback_func;
    req.p_user_data = p_user_data;
    req.http_server_conn_handle = http_server_conn_handle; 
    req.socket = socket_fd; 
    req.p_headers  = p_headers; 
    THREAD_POOL_SwitchToThread(HandleAsyncSendInfoAndClose,   
			       E_THREAD_POOL_TYPE_NETWORK, 
			       XNULL,
			       &req,
			       sizeof(req),
			       "E_HTTP_NET_OP_TYPE_SEND_INFO_AND_CLOSE"); /* to check - should we use different thread? */
        
}

/** 
 * @brief  send zero chunk (with optional headers) and wait for client 
 *         disconnection before closing (up to timeout).
 *         This function will:
 *         1.Send response header list (if was set) 
 *         2.Send zero chunk.
 *         3. Send the TuneTo info (if was set):
 *           a. If there is response headers to send, add it to the response.
 *           b. Else, add it to the chunk's extension.
 *         2.Wait for client disconnection up to timeout.
 *         3.After client disconnect/reaching timeout, close the socket/ http_server_conn_handle.
 * 
 *         When calling to network operation via HTTP_NET_LAYER static functions,
 *         we do context switch to network thread and passing relevant parameters in limited msg.
 *         Here, the given NET_CONTAINER object, is very big.
 *         In order to enable passing the given header list to the network thread,
 *         we will use lite structure, HEADERS_INFO, that will contain only part of the varied headers,
 *         (the headers the are currently needed), so:
 *         1. before context switch, we convert header list object to lite structure,
 *            via ConvertHeadersNetContainerToStructInfo.
 *         2. after the context switch, we will extract the headers from the lite structure,
 *            via GetHeaderFromHeadersStructInfo.
 *
 *        REMARK: only headers that are defined in HEADERS_INFO will be sent.
 *                if additional headers needes to be sent to client,
 *                both HEADERS_INFO and the convert functions need to be updated.
 *
 * @param http_server_conn_handle 
 * @param socket 
 * @param wait_disconnection_timeout 
 * @param p_response_headers 
 * @param p_tune_to_info 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
void HTTP_NET_LAYER::SendZeroChunkAndClose(
    HTTPSERVER_API_Connection_t   http_server_conn_handle,
    int                           net_socket,
    XLONG                         wait_disconnection_timeout,
    NET_CONTAINER<NETWORK_HEADER> *p_response_headers,
    NET_LAYER::NETWORK_HEADER::TUNE_TO_INFO  *p_tune_to_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendZeroChunkAndClose");
    HTTP_NET_LAYER::HTTP_ZERO_CHUNK_REQ_MESSAGE   req;
    XDEBUG_TRACE1_0("In");

    memset(&req,0,sizeof(req));
    req.http_server_conn_handle = http_server_conn_handle;
    req.socket = net_socket;
    req.wait_disconnection_timeout = wait_disconnection_timeout;
    
    /* save resopnse headers if was set */
    if (p_response_headers != NULL)
    {
	ConvertHeadersNetContainerToStructInfo(p_response_headers, &req.response_headers_info);
    }
    /* save chunk header if was set */
    if (p_tune_to_info != NULL)
    {
	req.tune_to_info  = *p_tune_to_info;
    }
    THREAD_POOL_SwitchToThread(HandleAsyncSendZeroChunkAndClose,
			       E_THREAD_POOL_TYPE_NETWORK,
                               XNULL,
                               &req,
                               sizeof(req),
                               "E_HTTP_NET_OP_TYPE_SEND_ZERO_CHUNK_AND_CLOSE");     
}

/*===========================================================================*/
void HTTP_NET_LAYER::HandleAsyncSendErrorAndClose(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAsyncSendErrorAndClose");

    int                 buf_len = 0 ; 
    int 		flags; 
    const char * 	status_line; 
    int 		res;

    HTTP_NET_LAYER::HTTP_ERROR_REQ_MESSAGE  	*p_req;
    
    p_req = (HTTP_NET_LAYER::HTTP_ERROR_REQ_MESSAGE*)nfy_data.nfy_requested_data.p_arg;
    
    static	char 	s_get_query[MAX_HTTP_REQUEST_LENGTH_WITHOUT_DRM_LICENSE];
    char 	*get_query = s_get_query;

    memset(get_query,0, sizeof(s_get_query));

    XDEBUG_TRACE2_0("IN");
   
    /* Sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.nfy_requested_data.arg_size ==
	      sizeof(HTTP_NET_LAYER::HTTP_ERROR_REQ_MESSAGE));


    ConvertMsStatusToHTTPResponseString(
        p_req->ms_error_status,
        &status_line) ;
    if (strlen(status_line)+strlen(HTTP_HEADERS_LINE_DELIMIT) > sizeof(s_get_query))
    {
	MS_ASSERT_ZERO("Get request allocted buffer is too small");
    }
    strcat(get_query,status_line);
    strcat(get_query,HTTP_HEADERS_LINE_DELIMIT);
    /* add http header sufix*/
    strcat(get_query, HTTP_HEADERS_LINE_DELIMIT);
    
    XDEBUG_TRACE1_0("force socket to be blocked. ");

    flags = fcntl(p_req->socket, F_GETFL, 0);
    fcntl(p_req->socket, F_SETFL, flags & (~O_NONBLOCK));
    

    XDEBUG_TRACE1_1("The Headers data is: %s", get_query);
    buf_len = strnlen(get_query, sizeof(s_get_query)); 
    
    do /* if there is EINTR err (interrupted system) try again */
    {
	res = send(p_req->socket,
		   get_query,
		   buf_len,
		   0);
    }while((res == -1) && (errno == EINTR)); 
    if(res == -1)
    {
	XDEBUG_TRACE1_0("Failed to send error response to client");
    }
    
    /*As defined in HTTP server API we have to return the socket as non-blocking  */
    XDEBUG_TRACE1_0("change the socket to non-block");

    fcntl(p_req->socket, F_SETFL, flags|O_NONBLOCK);
    
    XDEBUG_TRACE1_0("Close the http socket via http server. ");

    HTTPSERVER_API_Close_Socket(p_req->http_server_conn_handle); 
}

/*===========================================================================*/
void HTTP_NET_LAYER::HandleAsyncSendInfoAndClose(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAsyncSendInfoAndClose");

    HTTP_NET_LAYER::HTTP_INFO_REQ_MESSAGE  	*p_req;
    char 		 get_query[MAX_HTTP_REQUEST_LENGTH_WITHOUT_DRM_LICENSE];
    char *p_get_query = get_query;
    unsigned int header_buffer_size = sizeof(get_query);
    /* For allocating large header memory if license header present */
    char *p_header_buffer = NULL;

    int                 	 buf_len   = 0 ; 
    int flags; 
    int res;
    MS_STATUS  ms_status = MS_STATUS_ERROR;

    /* Sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.nfy_requested_data.arg_size ==
	      sizeof(HTTP_NET_LAYER::HTTP_INFO_REQ_MESSAGE));

    p_req = (HTTP_NET_LAYER::HTTP_INFO_REQ_MESSAGE*)nfy_data.nfy_requested_data.p_arg;

    if(XTRUE == IsSpecificHeaderPresent(p_req->p_headers, E_NETWORK_HEADER_DRM_LICENSE))
    {
        /* Allocate tempoary buffer to hold the headers */
        ms_status = HTTP_HEADER_BUFFER_MGR::AllocBuffer(E_HTTP_HEADER_BUFFER_WITH_LICENSE,
                                            &p_header_buffer,
                                            &header_buffer_size);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
        p_get_query = p_header_buffer;
    }

    memset(p_get_query,0, header_buffer_size);

    /* as part of WP2269, MAX_HEADER_LENGTH size was extremely increased (due to DRM_CLIENT_LICENSE).
       this can cause stack overflow. 
       we remove this print to avoid crash in some test (HEAD request flow). CQ1810636.
       complete fix for the stack overflow is still required.
    */
//    p_req->p_headers->Print();

    p_req->p_headers->Begin();
   
    for (unsigned int i=0; i < p_req->p_headers->Size(); i++)
    {
	    ms_status = ConvertNetworkHeaderToLineHandler(p_req->p_headers->GetNext(),
                            &(p_get_query[strnlen(p_get_query,header_buffer_size)]),
                            (header_buffer_size-strnlen(p_get_query,header_buffer_size)));
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    if (header_buffer_size > (strnlen(p_get_query,header_buffer_size) + strlen(HTTP_HEADERS_LINE_DELIMIT)))
	    {
		/* The get_query is big enough to contain the line-delimiter */
		strcat(p_get_query,HTTP_HEADERS_LINE_DELIMIT);
	    }
	    else
	    {
		MS_ASSERT_ZERO("Get request allocted buffer is too small");
		/* jump to exit point */
		MS_XERR_AB(ms_status == MS_STATUS_OK); 
	    }
    }

    /* add http header sufix*/
    if (header_buffer_size > (strnlen(p_get_query,header_buffer_size) + strlen(HTTP_HEADERS_LINE_DELIMIT)))
    {
	strcat(p_get_query, HTTP_HEADERS_LINE_DELIMIT);
    }
    else
    {
	MS_ASSERT_ZERO("Get request allocted buffer is too small");
	/* jump to exit point */
	MS_XERR_AB(ms_status == MS_STATUS_OK); 
    }
    
    XDEBUG_TRACE1_1("The Headers data is: %s", p_get_query);

    XDEBUG_TRACE1_0("force socket to be blocked. ");

    flags = fcntl(p_req->socket, F_GETFL, 0);
    fcntl(p_req->socket, F_SETFL, flags & (~O_NONBLOCK));
    
    buf_len = strnlen(p_get_query, header_buffer_size); 
    
    do /* if there is EINTR err (interrupted system) try again */
    {
	res = send(p_req->socket,
		   p_get_query,
		   buf_len,
		   0);
    }while((res == -1) && (errno == EINTR)); 
    if(res == -1)
    {
	XDEBUG_TRACE1_0("Failed to send error response to client");
    }
    
    /*As defined in HTTP server API we have to return the socket as non-blocking  */
    XDEBUG_TRACE1_0("change the socket to non-block");

    fcntl(p_req->socket, F_SETFL, flags|O_NONBLOCK);
    
    XDEBUG_TRACE1_0("Close the http socket via http server. ");

    HTTPSERVER_API_Close_Socket(p_req->http_server_conn_handle); 

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    if(NULL != p_header_buffer)
    {
        p_get_query = NULL;
        ms_status = HTTP_HEADER_BUFFER_MGR::FreeBuffer(E_HTTP_HEADER_BUFFER_WITH_LICENSE, p_header_buffer);
    }
    p_req->ms_status = ms_status;
    XDEBUG_TRACE1_0("switch to event mgr thread"); 
    EVENTMGR::CallNfyFunc(NetEventMgrCallback, 
			  NULL, 
			  p_req, 
			  sizeof(*p_req));	
}

/*===========================================================================*/
void HTTP_NET_LAYER::NetEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetEventMgrCallback");
    HTTP_NET_LAYER::HTTP_INFO_REQ_MESSAGE 	*p_req;
    XDEBUG_TRACE2_0("IN");

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(HTTP_NET_LAYER::HTTP_INFO_REQ_MESSAGE));
    
    p_req  = (HTTP_NET_LAYER::HTTP_INFO_REQ_MESSAGE*)nfy_data.data.nfy_requested_data.p_arg;    
    /* call the callback function */
    XDEBUG_TRACE1_1("Calling the callback func with status %s", MS_COMMON::StatusToString(p_req->ms_status));
    p_req->callback_func(p_req->p_user_data, p_req->ms_status);
    return;    
}


/** 
 * @brief static function that implement SendZeroChunkAndClose on the network thread.
 * @param nfy_data 
 * @return 
 * @temporal synchronous, immediate 
 */
/*===========================================================================*/
void HTTP_NET_LAYER::HandleAsyncSendZeroChunkAndClose(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleAsyncSendZeroChunkAndClose");

    HTTP_NET_LAYER::HTTP_ZERO_CHUNK_REQ_MESSAGE    *p_req;
    /* Allocate tempoary buffer to hold the headers. Currently this function
       does not seem to put license header in the header buffer so allocating
       small buffer. If a buffer holding license header is required,
       need to use HTTP_HEADER_BUFFER_MGR to allocate memory */
    char                 get_query[MAX_HTTP_REQUEST_LENGTH_WITHOUT_DRM_LICENSE];
    unsigned int header_buffer_size = sizeof(get_query);

    int                  buf_len   = 0 ;
    int                  flags = 0;
    int                  res;
    MS_STATUS            ms_status = MS_STATUS_OK;
    struct               timeval tv;
    NET_LAYER::NETWORK_HEADER   app_info_header;
    XDEBUG_TRACE1_0("In");

    /* Sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.nfy_requested_data.arg_size ==
	      sizeof(HTTP_NET_LAYER::HTTP_ZERO_CHUNK_REQ_MESSAGE));

    /* init */
    p_req = (HTTP_NET_LAYER::HTTP_ZERO_CHUNK_REQ_MESSAGE*)nfy_data.nfy_requested_data.p_arg;

    memset(get_query,0, header_buffer_size);

    app_info_header.m_type = NET_LAYER::E_NETWORK_HEADER_INVALID;

    /* build X-HN-AppInfo header with TuneTo info (if set). the send mode will be decided later */
    if (p_req->tune_to_info.type != NET_LAYER::NETWORK_HEADER::E_TUNE_TO_TYPE_INVALID) 
    {
	app_info_header.m_type = NET_LAYER::E_NETWORK_HEADER_APP_INFO;
	memset(&app_info_header.u.m_app_info, 0, sizeof(NET_LAYER::NETWORK_HEADER::APP_INFO));
	app_info_header.u.m_app_info.tune_to_info = p_req->tune_to_info;
    }
	
    /* 1. add response headers (if set) */
    if (p_req->response_headers_info.headers_bit_mask != 0)
    {
	ms_status = AddResponseHeadersInfoToString(&p_req->response_headers_info, header_buffer_size, get_query);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
	
	/* due to Cerberus problem to handle response without DRM header,
	   we will sent the X-HN-AppInfo in the response (if was set) */
	if (app_info_header.m_type == NET_LAYER::E_NETWORK_HEADER_APP_INFO) 
	{
	    AddResponseHeaderToString(&app_info_header, header_buffer_size, get_query);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	    /* reset header - no need to send it in the chunk extention */
	    app_info_header.m_type = NET_LAYER::E_NETWORK_HEADER_INVALID;
	}
	
	/* add http header sufix */
	if (strnlen(get_query, header_buffer_size) + strlen(HTTP_HEADERS_LINE_DELIMIT) + 1 >= header_buffer_size)
	{
	    MS_ASSERT_ZERO("Get request allocted buffer is too small");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);  
	}
	strcat(get_query, HTTP_HEADERS_LINE_DELIMIT);
    }

    /* 2. add zero chunk */
    XDEBUG_TRACE1_0("add zero chunk - lenght 0");
    strcat(get_query,"0");

    /* 3. add X-HN-AppInfo in the chunk extension (if was set and wasn't added to the response) */
    if (app_info_header.m_type == NET_LAYER::E_NETWORK_HEADER_APP_INFO)
    {
	app_info_header.send_mode = NET_LAYER::NETWORK_HEADER::E_SEND_MODE_CHUNK_EXTENSION;
	ms_status = AddChunkExtensionToString(&app_info_header, header_buffer_size, get_query);
	MS_XERR_AB(ms_status == MS_STATUS_OK);
    }
    
    /* 4. adde null terminator */
    if (strnlen(get_query,header_buffer_size) + 5 < header_buffer_size)
    {
	strcat(get_query, "\r\n"); /* add CRLF to end the length and extensions part */
        strcat(get_query, "\r\n"); /* add CRLF to end of the data part. (in our case we have no data)*/
    }
    else
    {
        MS_ASSERT_ZERO("Get request allocted buffer is too small for end of line");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
    /* 5. send */
    XDEBUG_TRACE1_1("going to send: %s", get_query);
    XDEBUG_TRACE1_0("force socket to be blocked. ");
    flags = fcntl(p_req->socket, F_GETFL, 0);
    fcntl(p_req->socket, F_SETFL, flags & (~O_NONBLOCK));
    
    buf_len = strnlen(get_query, header_buffer_size);     
    do /* if there is EINTR err (interrupted system) try again */
    {
	res = send(p_req->socket, get_query, buf_len, 0);
    }while((res == -1) && (errno == EINTR));
    
    if(res == -1)
    {
	MS_ASSERT_ZERO("send failed");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* 6. wait disconnection up to timeout */
    tv.tv_sec = p_req->wait_disconnection_timeout/1000;  /* secs timeout */
    tv.tv_usec = p_req->wait_disconnection_timeout%1000; /* microseconds timeout */
    res = setsockopt(p_req->socket, SOL_SOCKET, SO_RCVTIMEO, (char *)&tv,sizeof(struct timeval));
    if(res == -1)
    {
        MS_ASSERT_ZERO("set timeout failed");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    XDEBUG_TRACE1_1("Wait disconnection upto timeout of %d ms", p_req->wait_disconnection_timeout);
    res = recv(p_req->socket, get_query, 1, 0);
    
XDEBUG_EXIT_POINT:
    
    /* 7. As defined in HTTP server API we have to return the socket as non-blocking  */
    XDEBUG_TRACE1_0("change the socket to non-block");
    fcntl(p_req->socket, F_SETFL, flags|O_NONBLOCK);
    XDEBUG_TRACE1_0("Close the http socket via http server. ");
    HTTPSERVER_API_Close_Socket(p_req->http_server_conn_handle); 
    ms_status = MS_STATUS_OK;    
}

/** 
 * @brief helper function. for a given net container, builds and returns the suitable
 *        headers struct info. see more explanation in SendZeroChunkAndClose function
 * 
 * @param p_headers_list 
 * @param p_headers_info 
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
/*===========================================================================*/    
void HTTP_NET_LAYER::ConvertHeadersNetContainerToStructInfo(
    _in_  NET_CONTAINER<NETWORK_HEADER> *p_headers_list,
    _out_ HEADERS_INFO                  *p_headers_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertHeadersNetContainerToStructInfo");
    NETWORK_HEADER *p_header;
    XDEBUG_TRACE1_0("In");
    
    memset(p_headers_info, 0, sizeof(HEADERS_INFO));
    p_headers_list->Begin();
    
    for (unsigned int i=0; i < p_headers_list->Size(); i++)
    {
	
	p_header = p_headers_list->GetNext();
	switch (p_header->m_type)
        {
	    case NET_LAYER::E_NETWORK_HEADER_RESPONSE:
		p_headers_info->headers_bit_mask |= (uint32_t)E_HEADER_TYPE_RESPONSE;
		p_headers_info->ms_status = p_header->u.m_response_status;
		break;
	    case NET_LAYER::E_NETWORK_HEADER_CONNECTION_CLOSE:
		p_headers_info->headers_bit_mask |= (uint32_t)E_HEADER_TYPE_CONNECTION_CLOSE;
		break;
            case NET_LAYER::E_NETWORK_HEADER_CHUNKED_ENCODING:
                p_headers_info->headers_bit_mask |= (uint32_t)E_HEADER_TYPE_CHUNKED_ENCODING;
                break;
	    case NET_LAYER::E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE:
		p_headers_info->headers_bit_mask |= (uint32_t)E_HEADER_TYPE_AVAILABLE_SEEK_RANGE;
		p_headers_info->available_range_info = p_header->u.m_available_range;
		break;
	    case NET_LAYER::E_NETWORK_HEADER_TIME_SEEK_RANGE:
		p_headers_info->headers_bit_mask |= (uint32_t)E_HEADER_TYPE_TIME_SEEK_RANGE;
		p_headers_info->time_seek_range_info = p_header->u.m_time_seek_range;
		break;
            default:
                XDEBUG_ERR1_1("%s header will no be sent client. consider updating"
			      " this function to enable it",p_header->ToString());
                break;
	}
    }
}

/** 
 * @brief helper function. for a given headers struct info and header type, build and return 
 *        the suitable header object. see more explanation in SendZeroChunkAndClose function.
 * 
 * @param p_headers_info 
 * @param header_type 
 * @param p_header 
 * 
 * @temporal synchronous, immediate 
 */
/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::GetHeaderFromHeadersStructInfo(
    _in_  HEADERS_INFO                  *p_headers_info,
    _in_  unsigned int                  header_type,
    _out_ NETWORK_HEADER                *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetHeaderFromHeadersStructInfo");
    MS_STATUS      ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");
    
    /* init */
    p_header->m_type = E_NETWORK_HEADER_INVALID;

    switch ((HEADER_TYPE)header_type)
    {
	case E_HEADER_TYPE_RESPONSE:
	    p_header->m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE;	
	    p_header->u.m_response_status = p_headers_info->ms_status;
	    break;
	case E_HEADER_TYPE_CONNECTION_CLOSE:
	    p_header->m_type = NET_LAYER::E_NETWORK_HEADER_CONNECTION_CLOSE;
	    break;
	case E_HEADER_TYPE_CHUNKED_ENCODING:
	    p_header->m_type = NET_LAYER::E_NETWORK_HEADER_CHUNKED_ENCODING;
	    break;
	case E_HEADER_TYPE_AVAILABLE_SEEK_RANGE:
	    p_header->m_type = NET_LAYER::E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE;
	    p_header->u.m_available_range = p_headers_info->available_range_info;
	    break;
	case E_HEADER_TYPE_TIME_SEEK_RANGE:
	    p_header->m_type = NET_LAYER::E_NETWORK_HEADER_TIME_SEEK_RANGE;
	    p_header->u.m_time_seek_range = p_headers_info->time_seek_range_info;
	    break;
	default:
	    MS_ASSERT_ZERO(" header type not expected");
	    ms_status = MS_STATUS_ERROR;
	    break;
    }
    return ms_status;
}

/** 
 * @brief helper function. go over the headers in HEADERS_INFO, and add them to the given string 
 * 
 * @param p_headers_info 
 * @param string_max_length 
 * @param p_string 
 * 
 * @return ms_status
 * 
 * @temporal synchronous, immediate 
 */
/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::AddResponseHeadersInfoToString(
    _in_  HEADERS_INFO                  *p_headers_info,
    _in_  unsigned int                  string_max_length,         
    _out_ char                          *p_string)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddResponseHeadersInfoToString");
    MS_STATUS            ms_status = MS_STATUS_OK;
    NETWORK_HEADER       header;
    XDEBUG_TRACE1_0("In");

    XDEBUG_TRACE1_1(" headers_bit_mask = %d", p_headers_info->headers_bit_mask);
    /* bitwise iteration over all possible bits */
    for (unsigned int i = 1; i < (unsigned int)E_HEADER_TYPE_LAST; i = i*2)
    {
	if (p_headers_info->headers_bit_mask & i) /* header was set */
	{
	    ms_status = GetHeaderFromHeadersStructInfo(p_headers_info, i, &header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);	    
	    AddResponseHeaderToString(&header, string_max_length, p_string);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);
	}
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/** 
 * @brief helper function. convert the given response header to line and add it to the string  
 *
 * @param p_response_header 
 * @param string_max_length 
 * @param p_string 
 *
 * @return ms status
 * 
 * @temporal synchronous, immediate 
 */
/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::AddResponseHeaderToString(
    _in_  NETWORK_HEADER                *p_response_header,
    _in_  unsigned int                  string_max_length,
    _out_ char                          *p_string)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddResponseHeaderToString");
    MS_STATUS            ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");

    XDEBUG_TRACE1_0("adding response header");
    ms_status = ConvertNetworkHeaderToLineHandler(p_response_header,
                            &(p_string[strnlen(p_string,string_max_length)]),
                            (string_max_length - strnlen(p_string,string_max_length)));
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* here we check there is enough room in the buffer. we add +1 to make sure there is space for null terminator*/
    if (strnlen(p_string, string_max_length) + strlen(HTTP_HEADERS_LINE_DELIMIT) + 1 >= 
        string_max_length)
    {
	MS_ASSERT_ZERO("Get request allocted buffer is too small");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    /* add line-delimiter */
    strcat(p_string, HTTP_HEADERS_LINE_DELIMIT);

XDEBUG_EXIT_POINT:
    return ms_status;    
}

/** 
 * @brief helper function. convert the given extension header to line and add it to the string 
 * 
 * @param p_chunk_extension 
 * @param string_max_length 
 * @param p_string 
 * 
 * @return ms_status 
 * 
 * @temporal synchronous, immediate 
 */
/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::AddChunkExtensionToString(
    _in_  NETWORK_HEADER                *p_chunk_extension,
    _in_  unsigned int                  string_max_length,         
    _out_ char                          *p_string)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddChunkExtensionToString");
    MS_STATUS            ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");

    XDEBUG_TRACE1_0("adding chunk extension");
    /* here we check there is enough room in the buffer. we add +1 to make sure there is space for null terminator*/
    if (strnlen(p_string, string_max_length) + 
	strlen(CHUNKED_HTTP_EXTENSION_LINE_DELIMIT) + 1 >= string_max_length)
    {
	MS_ASSERT_ZERO("Get request allocted buffer is too small");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    /* add delimiter **before** the header */
    strcat(p_string, CHUNKED_HTTP_EXTENSION_LINE_DELIMIT);

    ms_status = ConvertNetworkHeaderToLineHandler(p_chunk_extension,
                            &(p_string[strnlen(p_string,string_max_length)]),
                            (string_max_length - strnlen(p_string,string_max_length)));
    MS_XERR_AB(ms_status == MS_STATUS_OK);
XDEBUG_EXIT_POINT:
    return ms_status;
}
    

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::GetHttpServerHeaders(
    _in_   HTTPSERVER_API_Connection_t               handle,
    _out_  NET_CONTAINER<NET_LAYER::NETWORK_HEADER> *p_header_list)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetHttpServerHeaders");
    SYSTEM_STATUS  sys_status = HTTPSERVER_API_STATUS_OK;
    MS_STATUS      ms_status = MS_STATUS_ERROR;
    char           *header_string = NULL;/* received pointer to header data */
    size_t         header_string_length = 0;        
    bool           is_header_needed = false;
    unsigned int        i;
    MSCPP::NET_LAYER::NETWORK_HEADER  header;

    /* init */
    p_header_list->Clear();

    /* go over all headers in MappingHeaders */
    for (i=0; i<sizeof(MappingHeaders)/sizeof(MappedHeader); i++)
    {
	sys_status = HTTPSERVER_API_GetHeaderValue(handle,
						   (char *)MappingHeaders[i].header_name,
						   &header_string,
						   &header_string_length);
	MS_XERR_AB(SYSTEM_STATUS_IS_OK(sys_status) ||
		   (sys_status == HTTPSERVER_API_STATUS_ITEM_NOT_FOUND));

	/* if header was found, add to header list */
	if (SYSTEM_STATUS_IS_OK(sys_status))
	{
	    XDEBUG_TRACE1_2("found header %s with value = %s", MappingHeaders[i].header_name, header_string);
	    header.m_type = MappingHeaders[i].header_type;
	    ms_status = ConvertLineToNetworkHeader(header_string, false,
							&header, &is_header_needed);
	    MS_XERR_AB((ms_status == MS_STATUS_OK) && (is_header_needed == true));
	    p_header_list->Insert(&header);
	}
    }
    
    /* if we got here, status is ok */
    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    return ms_status;
}


#endif

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::RecvHttpLine(_out_ char 	*line_buffer, 
        _out_ XBOOL 	*is_end_of_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("RecvHttpLine");
    MS_STATUS  	 ms_status      = MS_STATUS_OK;
    XBOOL 	 new_line_found = XFALSE;
    XULONG 	 index_in_line  = 0;
    int 	 recved_bytes;
    char       	*p_chr;

    /* recving the GET response byte by byte until we got  /r/n/r/n  (end of the headers section) */ 
    /* The reason to recv the http response byte by byte is to carefully look for the r/n/r/n at the end of the response,
       and to stop recv in order to not recv some stream data also */ 

    while(new_line_found == XFALSE)
    {	      	    
        ms_status = RecvBuffer(&line_buffer[index_in_line], 1, &recved_bytes);

        /* if there is any error in reading from socket, stop this function and return the proper status */
        if (ms_status == MS_STATUS_OK)
        {
        /* check if there is new line and if yes if it's the end of the heders */
        /* adding null terminator to the line buffer */
        line_buffer[index_in_line + 1] = '\0'; /* this will be override by the next recv... */
        XDEBUG_TRACE2_3("index_in_line = %d, value is %d ,  line_buffer = <%s>",
                index_in_line,
                line_buffer[index_in_line],
                line_buffer);
        p_chr = strstr(line_buffer,HTTP_HEADERS_LINE_DELIMIT);
        if (p_chr != NULL)
        {
            XDEBUG_TRACE2_1("found new line = %s <end>",line_buffer);
            new_line_found = XTRUE;
            if (index_in_line == 1) /* we're in the begining of the line
				       so those /r/n together with the ones
				       in the end of the previouse line are /r/n/r/n = end of headers */
            {
                *is_end_of_headers = XTRUE;
                XDEBUG_TRACE2_0("reached end of headers");
            }
        }
        index_in_line++;
        /*  failed this function if we reached the size of the buffer with the current line */
        if(index_in_line > MAX_HTTP_REQUEST_LENGTH_WITHOUT_DRM_LICENSE-1)
        {
            XDEBUG_WARN1_1("ERROR: HTTP line too big. <%s>" , line_buffer);
            ms_status = MS_STATUS_NETWORK_ERROR;
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
        }
        else
        {
            XDEBUG_WARN1_1("status=%s", MS_COMMON::StatusToString(ms_status));
            break;
        }
    }/* while(new_line_found == XFALSE) */

    XDEBUG_EXIT_POINT:
    return ms_status;
}


/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::CleanSocket(_in_ XULONG content_length)
{
    XDEBUG_DEFINE_FUNC_INFO("CleanSocket");
    MS_STATUS   ms_status = MS_STATUS_OK;

    XULONG num_read   = 0;
    int bytes_to_request  = 0;
    int tmpres            = 0;
    char                garbage_buffer[256];

    /* preparing data for the poll on the sokect fd */
    MS_PORT_POLLFD fds;
    int poll_res = 0;

    fds.fd = m_socket_fd;
    fds.events = (unsigned)MS_PORT_POLLIN;
    fds.revents = 0;


    while(num_read < content_length) 
    {    
        XDEBUG_TRACE2_2("start recv operation to address=%x length of %d bytes",
                garbage_buffer,
                bytes_to_request);

        if((content_length - num_read) < 256)
        {
            bytes_to_request = content_length - num_read;
        }
        else
        {
            bytes_to_request = 256;
        }

        poll_res = MS_PORT_Poll(&fds, 1, m_send_recv_timeout);  /*if we didn't get data during the timeout than
							     this is EOF and we should return */        
        if(poll_res > 0)
        {
            /* there is data to read in the socket df */

            do /* if there is EINTR err (interrupted system) try again */
            {
                tmpres = recv(m_socket_fd,
                        garbage_buffer,
                        bytes_to_request, 0);

                XDEBUG_TRACE2_1("received %d bytes",tmpres);

                if((tmpres == -1) && (errno == EINTR))
                {
                    XDEBUG_TRACE1_0("interrupt in the network occurred, tryting to read again");
                }
            }while((tmpres == -1) && (errno == EINTR));

            if(tmpres == -1)
            {
                XDEBUG_WARN1_0("FATAL ERROR network recv operation failed");
                ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
            }
            else if(tmpres == 0 )
            {
                XDEBUG_WARN1_0("server closed the connection");
                ms_status = MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED;
                break;
            }
	    else
	    {
		/* just to suppress MISRA.IF.NO_ELSE warning */
	    }

            num_read += tmpres;

            /* exit the function and report the specific err code in case receive wasn't succeeded */
            XERR_GO(ms_status == MS_STATUS_OK);
        }
        else if(poll_res == 0)
        {
            /* there is no data to read on the socket fd poll call was timed out,
	       we have to return back to the client */
            ms_status = MS_STATUS_NETWORK_TIMED_OUT;
            XDEBUG_WARN1_0("time out ocure");
            break;
        }
        else if(poll_res < 0)
        {
            /* error occurred in the poll machanisim */
            XDEBUG_WARN1_0("FATAL ERROR poll returned err");
            ms_status = MS_STATUS_NETWORK_SOCKET_ERROR;
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
	else
	{
	    /* just to suppress MISRA.IF.NO_ELSE warning */
	}
    }  

    XDEBUG_EXIT_POINT:
    return ms_status;  
}

XBOOL HTTP_NET_LAYER::IsReceivedExpectedPollEvent(_in_ short revents, 
						  _in_ short expected_event)
{
    
    XDEBUG_DEFINE_FUNC_INFO("IsReceivedExpectedPollEvent");
    XDEBUG_TRACE2_0("");
    XBOOL res;

    if (revents & (MS_PORT_POLLERR | MS_PORT_POLLHUP | MS_PORT_POLLNVAL))
    {
	res = XFALSE;
    }
    else if (revents & expected_event)
    {
	res = XTRUE;
    }
    else
    {
	/* shouldn't happen */
	res = XFALSE;
    }

    return res;
}

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::ParseStatusLine(_in_ const char *line) const
{
    XDEBUG_DEFINE_FUNC_INFO("ParseStatusLine");

    MS_STATUS   ms_status = MS_STATUS_OK;
    const char       *p_chr = NULL;

    XDEBUG_TRACE2_1("status line is %s", line);
    p_chr = strstr(line,"GET");
    if(p_chr == NULL)
    {
        /* if http status is 404 (object not found) we should inform the client this status */
        p_chr = strstr(line,"404");

        if(p_chr != NULL)
        {

            XDEBUG_TRACE2_0("HTTP 404 status, Object not found");
            ms_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
        }
        else
        {
            p_chr = strstr(line,"20");
            if (p_chr == NULL)
            {
                XDEBUG_TRACE2_0("ERROR: we didn't get an OK response on the GET request");
                ms_status = MS_STATUS_NETWORK_ERROR;
                MS_XERR_AB(ms_status == MS_STATUS_OK);
            }
            else
            {
                XDEBUG_TRACE2_0("FOUND 200 ok");
            }
        }
    }
    else
    {
        XDEBUG_TRACE2_0("FOUND GET");
    }

    XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
/* assuming that the string is null terminated */
MS_STATUS HTTP_NET_LAYER::ParseResponseStatusLineEx(
        _in_ const char * line,
        _out_ MS_STATUS *p_response_status,
	_out_ NETWORK_HEADER *p_header) 
{
    XDEBUG_DEFINE_FUNC_INFO("HTTP_NET_LAYER::ParseResponseStatusLineEx");
    MS_STATUS ms_status = MS_STATUS_ERROR;
    const char *status, *reason;

    XDEBUG_TRACE1_1("status line is %s", line);
    p_header->m_type = E_NETWORK_HEADER_INVALID; 

    /* Parse the request/response line according to the occurrence of the line tyep */
    if (strncmp("HTTP/1.1 ", line, 9) == 0)
    {
	line+=9;
 
        /* parse status string */
        status = line;
	XDEBUG_TRACE3_1("status = %s", status);
        XERR_GO(isdigit(line[0]) && isdigit(line[1]) && isdigit(line[2]));

        /* SP */
        XERR_GO(line[3] == ' ');
        line += 4;

        /* parse reason + crlf */
        reason = line;
        while (line[1])
        {
            if (line[1] == '\n')
            {
                XERR_GO(line[0] == '\r');

                ms_status = MS_STATUS_OK;
                break;

            }
            else
            {
                XERR_GO(line[0] != '\r');
            }
            line ++;
        }

        switch (status[0])
        {
            case HTTP_RESONSE_STATUS_1XX_CASE:
                /* This status codes are not handled at the current */
                *p_response_status = MS_STATUS_NETWORK_SOCKET_ERROR;
                break;
            case HTTP_RESONSE_STATUS_2XX_CASE:
                if (status[1] != '0')
                {
                    *p_response_status = MS_STATUS_NETWORK_SOCKET_ERROR;
                }
                else
                {
                    if (status[2] == '0')
		    {
                        *p_response_status = MS_STATUS_OK;
		    }
                    else if (status[2] == '6')
		    {
                        *p_response_status = MS_STATUS_NETWORK_PARTIAL;
		    }
                    else
		    {
                        *p_response_status = MS_STATUS_NETWORK_SOCKET_ERROR;
		    }
                }
                break;
            case HTTP_RESONSE_STATUS_3XX_CASE:
                /* This status codes are not handled at the current */
                *p_response_status = MS_STATUS_NETWORK_SOCKET_ERROR;
                break;
            case HTTP_RESONSE_STATUS_4XX_CASE:
                switch (status[1])
                {
                    case '0':
                        switch (status[2])
                        {
                            case '0':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;
                                break;
                            case '1':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED;
                                break;
                            case '2':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_PAYMENT_REQUIRED;
                                break;
                            case '3':
                                if (strncmp(
                                        status,
                                        HTTP_RESPONSE_STATUS_403_1_STR,
                                        strlen(HTTP_RESPONSE_STATUS_403_1_STR)) == 0)
				{
                                    *p_response_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED;
				}
                                else if (strncmp(
                                        status,
                                        HTTP_RESPONSE_STATUS_403_2_STR,
                                        strlen(HTTP_RESPONSE_STATUS_403_2_STR)) == 0)
				{
                                    *p_response_status = MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT;
				}
                                else if (strncmp(
                                        status,
                                        HTTP_RESPONSE_STATUS_403_3_STR,
                                        strlen(HTTP_RESPONSE_STATUS_403_3_STR)) == 0)
				{
                                    *p_response_status = MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED;
				}
                                else if (strncmp(
                                        status,
                                        HTTP_RESPONSE_STATUS_403_4_STR,
                                        strlen(HTTP_RESPONSE_STATUS_403_4_STR)) == 0)
				{
                                    *p_response_status = MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED;
				}
                                else if (strncmp(
                                        status,
                                        HTTP_RESPONSE_STATUS_403_5_STR,
                                        strlen(HTTP_RESPONSE_STATUS_403_5_STR)) == 0)
				{
                                    *p_response_status = MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED;
				}
                                else if (strncmp(
                                        status,
                                        HTTP_RESPONSE_STATUS_403_6_STR,
                                        strlen(HTTP_RESPONSE_STATUS_403_6_STR)) == 0)
				{
                                    *p_response_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED;
				}
                                else
				{
                                    *p_response_status = MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
				}
                                break;
                            case '4':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
                                break;
                            case '5':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED;
                                break;
                            case '6':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE;
                                break;
                            case '7':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED;
                                break;
                            case '8':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT;
                                break;
                            case '9':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_CONFLICT;
                                break;
                        }
                        break;
                    case '1':
                        switch (status[2])
                        {
                            case '0':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_GONE;
                                break;
                            case '1':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED;
                                break;
                            case '2':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED;
                                break;
                            case '3':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE;
                                break;
                            case '4':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG;
                                break;
                            case '5':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE;
                                break;
                            case '6':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE;
                                break;
                            case '7':
                                *p_response_status = MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED;
                                break;
                            case '8':
                            case '9':
                                *p_response_status = MS_STATUS_NETWORK_SOCKET_ERROR;
                                break;
                        }
                        break;
                    default:
                        *p_response_status = MS_STATUS_NETWORK_SOCKET_ERROR;
                        break;
                }
		break;
            case HTTP_RESONSE_STATUS_5XX_CASE:
                if (status[1] != 0)
                {
                    *p_response_status = MS_STATUS_NETWORK_SOCKET_ERROR;
                    break;
                }
                switch(status[2])
                {
                    case '0':
                        *p_response_status = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
                        break;
                    case '1':
                        *p_response_status = MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED;
                        break;
                    case '2':
                        *p_response_status = MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY;
                        break;
                    case '3':
                        *p_response_status = MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;
                        break;
                    case '4':
                        *p_response_status = MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT;
                        break;
                    case '5':
                        *p_response_status = MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED;
                        break;
                    case '6':
                    case '7':
                    case '8':
                    case '9':
                        *p_response_status = MS_STATUS_NETWORK_SOCKET_ERROR;
                        break;
                }
                break;
        }	
    }
    else if (strncmp("GET", line, 3) == 0)
    {
	size_t url_length  = 0; 
	/* skip over the GET and the space afterwards*/
	line = strstr(line,"GET"); 
	line += 4; 
	url_length = strcspn(line," ");
	XERR_GO(url_length <= ((size_t)MS_MAX_HTTP_URL_LEN));
	memcpy(m_request_url_buffer,line, url_length); 
	m_request_url_buffer[url_length] = '\0'; 
	p_header->m_type = E_NETWORK_HEADER_REQUEST_URL; 
	p_header->u.m_request_info.m_p_request_url = m_request_url_buffer ; 
	p_header->u.m_request_info.type = E_NETWORK_HEADER_REQUEST_TYPE_GET;
	XDEBUG_TRACE1_1("GET request. url of request is: %s",m_request_url_buffer);
	ms_status = MS_STATUS_OK;	
    }
    else if (strncmp("HEAD", line, 4) == 0)
    {
	size_t url_length  = 0; 
	/* akip over the HEAD and the space afterwards*/
	line = strstr(line,"HEAD"); 
	line += 5; 
	url_length = strcspn(line," ");
	XERR_GO(url_length <= ((size_t)MS_MAX_HTTP_URL_LEN));
	memcpy(m_request_url_buffer,line, url_length); 
	m_request_url_buffer[url_length] = '\0'; 
	p_header->m_type = E_NETWORK_HEADER_REQUEST_URL; 
	p_header->u.m_request_info.m_p_request_url = m_request_url_buffer ; 
	p_header->u.m_request_info.type = E_NETWORK_HEADER_REQUEST_TYPE_HEAD;

	XDEBUG_TRACE1_1("HEAD request. url of request is: %s",m_request_url_buffer);
        ms_status = MS_STATUS_OK;
    }
    else if (strncmp("POST", line, 4) == 0)
    {
	size_t url_length  = 0; 
	/* akip over the POST and the space afterwards*/
	line = strstr(line,"POST"); 
	line += 5; 
	url_length = strcspn(line," ");
	XERR_GO(url_length <= ((size_t)MS_MAX_HTTP_URL_LEN));
	memcpy(m_request_url_buffer,line, url_length); 
	m_request_url_buffer[url_length] = '\0'; 
	p_header->m_type = E_NETWORK_HEADER_REQUEST_URL; 
	p_header->u.m_request_info.m_p_request_url = m_request_url_buffer ; 
	p_header->u.m_request_info.type = E_NETWORK_HEADER_REQUEST_TYPE_POST;

	XDEBUG_TRACE1_1("POST request. url of request is: %s",m_request_url_buffer);
        ms_status = MS_STATUS_OK;
    }
    else if (strncmp("PUT", line, 3) == 0)
    {
	size_t url_length  = 0; 
	/* akip over the PUT and the space afterwards*/
	line = strstr(line,"PUT"); 
	line += 4; 
	url_length = strcspn(line," ");
	XERR_GO(url_length <= ((size_t)MS_MAX_HTTP_URL_LEN));
	memcpy(m_request_url_buffer,line, url_length); 
	m_request_url_buffer[url_length] = '\0'; 
	p_header->m_type = E_NETWORK_HEADER_REQUEST_URL; 
	p_header->u.m_request_info.m_p_request_url = m_request_url_buffer ; 
	p_header->u.m_request_info.type = E_NETWORK_HEADER_REQUEST_TYPE_PUT;

	XDEBUG_TRACE1_1("PUT request. url of request is: %s",m_request_url_buffer);
        ms_status = MS_STATUS_OK;
    }
    else if (strncmp("DELETE", line, 6) == 0)
    {
	size_t url_length  = 0; 
	/* akip over the DELETE and the space afterwards*/
	line = strstr(line,"DELETE"); 
	line += 7; 
	url_length = strcspn(line," ");
	XERR_GO(url_length <= ((size_t)MS_MAX_HTTP_URL_LEN));
	memcpy(m_request_url_buffer,line, url_length); 
	m_request_url_buffer[url_length] = '\0'; 
	p_header->m_type = E_NETWORK_HEADER_REQUEST_URL; 
	p_header->u.m_request_info.m_p_request_url = m_request_url_buffer ; 
	p_header->u.m_request_info.type = E_NETWORK_HEADER_REQUEST_TYPE_DELETE;

	XDEBUG_TRACE1_1("DELETE request. url of request is: %s",m_request_url_buffer);
        ms_status = MS_STATUS_OK;
    }
    else if (strncmp("TRACE", line, 5) == 0)
    {
	size_t url_length  = 0; 
	/* akip over the TRACE and the space afterwards*/
	line = strstr(line,"TRACE"); 
	line += 6; 
	url_length = strcspn(line," ");
	XERR_GO(url_length <= ((size_t)MS_MAX_HTTP_URL_LEN));
	memcpy(m_request_url_buffer,line, url_length); 
	m_request_url_buffer[url_length] = '\0'; 
	p_header->m_type = E_NETWORK_HEADER_REQUEST_URL; 
	p_header->u.m_request_info.m_p_request_url = m_request_url_buffer ; 
	p_header->u.m_request_info.type = E_NETWORK_HEADER_REQUEST_TYPE_TRACE;

	XDEBUG_TRACE1_1("TRACE request. url of request is: %s",m_request_url_buffer);
        ms_status = MS_STATUS_OK;
    }
    else if (strncmp("OPTIONS", line, 7) == 0)
    {
	size_t url_length  = 0; 
	/* akip over the OPTIONS and the space afterwards*/
	line = strstr(line,"OPTIONS"); 
	line += 8; 
	url_length = strcspn(line," ");
	XERR_GO(url_length <= ((size_t)MS_MAX_HTTP_URL_LEN));
	memcpy(m_request_url_buffer,line, url_length); 
	m_request_url_buffer[url_length] = '\0'; 
	p_header->m_type = E_NETWORK_HEADER_REQUEST_URL; 
	p_header->u.m_request_info.m_p_request_url = m_request_url_buffer ; 
	p_header->u.m_request_info.type = E_NETWORK_HEADER_REQUEST_TYPE_OPTIONS;

	XDEBUG_TRACE1_1("OPTIONS request. url of request is: %s",m_request_url_buffer);
        ms_status = MS_STATUS_OK;
    }
    else if (strncmp("CONNECT", line, 7) == 0)
    {
	size_t url_length  = 0; 
	/* akip over the CONNECT and the space afterwards*/
	line = strstr(line,"CONNECT"); 
	line += 8; 
	url_length = strcspn(line," ");
	XERR_GO(url_length <= ((size_t)MS_MAX_HTTP_URL_LEN));
	memcpy(m_request_url_buffer,line, url_length); 
	m_request_url_buffer[url_length] = '\0'; 
	p_header->m_type = E_NETWORK_HEADER_REQUEST_URL; 
	p_header->u.m_request_info.m_p_request_url = m_request_url_buffer ; 
	p_header->u.m_request_info.type = E_NETWORK_HEADER_REQUEST_TYPE_CONNECT;

	XDEBUG_TRACE1_1("CONNECT request. url of request is: %s",m_request_url_buffer);
        ms_status = MS_STATUS_OK;
    }
    else if (strncmp("PATCH", line, 5) == 0)
    {
	size_t url_length  = 0; 
	/* akip over the PATCH and the space afterwards*/
	line = strstr(line,"PATCH"); 
	line += 6; 
	url_length = strcspn(line," ");
	XERR_GO(url_length <= ((size_t)MS_MAX_HTTP_URL_LEN));
	memcpy(m_request_url_buffer,line, url_length); 
	m_request_url_buffer[url_length] = '\0'; 
	p_header->m_type = E_NETWORK_HEADER_REQUEST_URL; 
	p_header->u.m_request_info.m_p_request_url = m_request_url_buffer ; 
	p_header->u.m_request_info.type = E_NETWORK_HEADER_REQUEST_TYPE_PATCH;

	XDEBUG_TRACE1_1("PATCH request. url of request is: %s",m_request_url_buffer);
        ms_status = MS_STATUS_OK;
    }
    else
    {
	m_request_url_buffer[0] = '\0'; 
	p_header->m_type = E_NETWORK_HEADER_REQUEST_URL; 
	p_header->u.m_request_info.m_p_request_url = m_request_url_buffer ; 
	p_header->u.m_request_info.type = E_NETWORK_HEADER_REQUEST_TYPE_INVALID;

	XDEBUG_WARN1_0("INVALID request");
        ms_status = MS_STATUS_ERROR;
    }

    
    
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("parsed response status is: %s",MS_COMMON::StatusToString(*p_response_status));
    return ms_status;
}


/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::ConvertMsStatusToHTTPResponseString(
        _in_ MS_STATUS status,
        _out_ const char **          p_line) 
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HTTP_NET_LAYER::ConvertMsStatusToHTTPResponseString");
    MS_STATUS result_status = MS_STATUS_OK;
    switch(status)
    {
        case MS_STATUS_OK:
            *p_line = "HTTP/1.1 200 OK";
            break;
        case MS_STATUS_NETWORK_PARTIAL:
            *p_line = "HTTP/1.1 206 Partial Content";
            break;
        case MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
            *p_line = "HTTP/1.1 400 Bad Request";
            break;
        case MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED:
            *p_line = "HTTP/1.1 401 Unauthorized";
            break;
        case MS_STATUS_NETWORK_IP_ERR_PAYMENT_REQUIRED:
            *p_line = "HTTP/1.1 402 Payment Required";
            break;
        case MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
            *p_line = "HTTP/1.1 403 Forbidden";
            break;
        case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_RESTRICTED:
            *p_line = "HTTP/1.1 403 Forbidden - 403.1 Content Export Restricted";
            break;
        case MS_STATUS_NETWORK_IP_ERR_RESOURCE_CONFLICT:
            *p_line = "HTTP/1.1 403 Forbidden - 403.2 Resource Conflict";
            break;
        case MS_STATUS_NETWORK_IP_ERR_PROXIMITY_CHECK_FAILED:
            *p_line = "HTTP/1.1 403 Forbidden - 403.3 Proximity";
            break;
        case MS_STATUS_NETWORK_IP_ERR_AUTHENTICATION_FAILED:
            *p_line = "HTTP/1.1 403 Forbidden - 403.4 Authentication";
            break;
        case MS_STATUS_NETWORK_IP_ERR_SERVER_ENTITLEMENT_FAILED:
            *p_line = "HTTP/1.1 403 Forbidden - 403.5 Server Entitlement";
            break;
        case MS_STATUS_NETWORK_IP_ERR_CONTENT_EXPORT_DISABLED:
            *p_line = "HTTP/1.1 403 Forbidden - 403.6 Content Export Disabled";
            break;
        case MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
            *p_line = "HTTP/1.1 404 Not Found";
            break;
        case MS_STATUS_NETWORK_IP_ERR_METHOD_NOT_ALLOWED:
            *p_line = "HTTP/1.1 405 Method Not Allowed";
            break;
        case MS_STATUS_NETWORK_IP_ERR_NOT_ACCEPTABLE:
            *p_line = "HTTP/1.1 406 Not Acceptable";
            break;
        case MS_STATUS_NETWORK_IP_ERR_PROXY_AUTHENTICATION_REQUIRED:
            *p_line = "HTTP/1.1 407 Proxy Authentication Required";
            break;
        case MS_STATUS_NETWORK_IP_ERR_REQUEST_TIMEOUT:
            *p_line = "HTTP/1.1 408 Request Timeout";
            break;
        case MS_STATUS_NETWORK_IP_ERR_CONFLICT:
            *p_line = "HTTP/1.1 409 Conflict";
            break;
        case MS_STATUS_NETWORK_IP_ERR_GONE:
            *p_line = "HTTP/1.1 410 Gone";
            break;
        case MS_STATUS_NETWORK_IP_ERR_LENGTH_REQUIRED:
            *p_line = "HTTP/1.1 411 Length Required";
            break;
        case MS_STATUS_NETWORK_IP_ERR_PRECONDITION_FAILED:
            *p_line = "HTTP/1.1 412 Precondition Failed";
            break;
        case MS_STATUS_NETWORK_IP_ERR_REQUEST_ENTITY_TOO_LARGE:
            *p_line = "HTTP/1.1 413 Request Entity Too Long";
            break;
        case MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG:
            *p_line = "HTTP/1.1 414 Request Uri Too Long";
            break;
        case MS_STATUS_NETWORK_IP_ERR_UNSUPPORTED_MEDIA_TYPE:
            *p_line = "HTTP/1.1 415 Unsupported Media Type";
            break;
        case MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE:
            *p_line = "HTTP/1.1 416 Requested Range Not Satisfiable";
            break;
        case MS_STATUS_NETWORK_IP_ERR_EXPECTATION_FAILED:
            *p_line = "HTTP/1.1 417 Expectation Failed";
            break;
        case MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
            *p_line = "HTTP/1.1 500 Internal Server Error";
            break;
        case MS_STATUS_NETWORK_IP_ERR_NOT_IMPLEMENTED:
            *p_line = "HTTP/1.1 501 Not Implemented";
            break;
        case MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY:
            *p_line = "HTTP/1.1 502 Bad Gateway";
            break;
        case MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE:
            *p_line = "HTTP/1.1 503 Service Unavailable";
            break;
        case MS_STATUS_NETWORK_IP_ERR_GATEWAY_TIMEOUT:
            *p_line = "HTTP/1.1 504 Gateway Timeout";
            break;
        case MS_STATUS_NETWORK_IP_ERR_VERSION_NOT_SUPPORTED:
            *p_line = "HTTP/1.1 505 Version Not Supported";
            break;
        default:
            XDEBUG_WARN1_1("Cannot convert %s to http status, issuing 500 http status as default", MS_COMMON::StatusToString(status));
            result_status = MS_STATUS_ERROR;
            *p_line = "HTTP/1.1 500 Internal Server Error";
            break;
    }
    return result_status;
}

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::CheckBytesWritten(_in_ const int bytes_written,
                                                 _in_ const unsigned int buffer_length)
{
    MS_STATUS   ms_status = MS_STATUS_OK;

    /* snprintf returns length of bytes that would be written
     *          - if return < 0, an error occured
     *          - if return >= length output truncated
     */
    if((bytes_written < 0) || ((unsigned int)bytes_written >= buffer_length))
    {
        ms_status = MS_STATUS_ERROR;
    }

    return ms_status;
}

/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::ConvertNetworkHeaderToLine( _in_ const NETWORK_HEADER 	*p_header,
        _out_ char* 	 	 line,
        _in_ unsigned int	 line_length) const
{
    NETWORK_HEADER header;
    
    /* set params before calling static function where we can't use class members */
    if (p_header->m_type == E_NETWORK_HEADER_REQUEST)
    {
	header.m_type = E_NETWORK_HEADER_REQUEST;
	header.u.m_request.page = m_page;
	header.u.m_request.ip = m_ip;
	header.u.m_request.port = m_port;
	return ConvertNetworkHeaderToLineHandler(&header, line, line_length);
    }
    else
    {
	return ConvertNetworkHeaderToLineHandler(p_header, line, line_length);
    }	
}
/*===========================================================================*/
MS_STATUS HTTP_NET_LAYER::ConvertNetworkHeaderToLineHandler( _in_ const NETWORK_HEADER 	*p_header,
        _out_ char* 	 	 line,
        _in_ unsigned int	 line_length)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertNetworkHeaderToLineHandler");
    MS_STATUS 		ms_status = MS_STATUS_OK;
    unsigned int 	i;
    XBOOL 		found 	  = XFALSE;
    char 		xi64_str[50];
    const char *status_line;
    uint32_t  offset_in_line = 0;
    int bytes_written = 0;
    char *end = line + line_length;
    char *pos = line;

    /* find the location in the mapping table*/
    for (i=0; i<sizeof(MappingHeaders)/sizeof(MappedHeader); i++)
    {
        if (p_header->m_type == MappingHeaders[i].header_type )
        {
            found = XTRUE;
            break;
        }
    }
    /* verify we found it.*/
    MS_XERR_AB(found==XTRUE);
    XERR_GO(found==XTRUE); /* for kw - always jump */

    /* snprintf returns length of bytes that would be written
     *          - if return < 0, an error occured
     *          - if return >= length output truncated
     */
    switch (p_header->m_type)
    {
        case E_NETWORK_HEADER_RANGE:
            ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %s",
                                            MappingHeaders[i].header_name, p_header->u.m_range),
                                          line_length);
            MS_ASSERT(ms_status == MS_STATUS_OK);
            break;
        case E_NETWORK_HEADER_CONTENT_LENGTH:
            ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %lu",
                                            MappingHeaders[i].header_name, p_header->u.m_content_length),
                                          line_length);
            MS_ASSERT(ms_status == MS_STATUS_OK);
            break;
	case E_NETWORK_HEADER_DRM_IV:
	    /* generating the header name and then adding the string buffer itself */
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: ",MappingHeaders[i].header_name),
                                      line_length);
        if(MS_STATUS_OK != ms_status)
        {
            MS_ASSERT_ZERO("Error occurred or Buffer too small");
        }
        else
        {
    	    offset_in_line = strnlen(line, line_length);
    	    
    	    XDEBUG_TRACE1_4("header type is E_NETWORK_HEADER_DRM_IV, header name='%s',offset_in_line=%lu, size of IV buffer = %lu, size of line = %lu",
    			    line, 
    			    offset_in_line,
    			    p_header->u.m_drm_iv.length,
    			    (line_length - offset_in_line));		    
    	    
    	    /* this call will convert the hex IV buffer into straing ascii hex and copy it to our 'line' */
            bytes_written = MSUTILS_HexToAscii((uint8_t*)p_header->u.m_drm_iv.p_buf,
                                                p_header->u.m_drm_iv.length,
                                                line + offset_in_line, 
                                                (line_length - offset_in_line));
            MS_ASSERT(bytes_written != -1);
        }
	    break;
	case E_NETWORK_HEADER_DRM_LICENSE:	   
	    bytes_written = snprintf(pos, (end - pos), "%s", MappingHeaders[i].header_name);
            /* snprintf returns length of bytes that would be written
             *          - if return < 0, an error occured
             *          - if return >= length output truncated
             */
            if ((bytes_written > 0) && (bytes_written < (end - pos)))                
            {
                pos += bytes_written;
                if (p_header->send_mode == NET_LAYER::NETWORK_HEADER::E_SEND_MODE_CHUNK_EXTENSION)
                {
                    bytes_written = snprintf(pos, (end - pos), "=");
                }
                else
                {
                    bytes_written = snprintf(pos, (end - pos), ": ");
                }
            }    
            MS_ASSERT((bytes_written > 0) && (bytes_written < (end - pos)));

            if ((bytes_written > 0) && (bytes_written < (end - pos)))                
            {
                pos += bytes_written;
      	        XDEBUG_TRACE1_3("header type is E_NETWORK_HEADER_DRM_LICENSE, header name='%s', size of license buffer = %lu, remaining of line = %lu",
        			    line, 
        			    p_header->u.m_drm_license.length,
        			    (end - pos));		    

                /* this call will convert the hex IV buffer into straing ascii hex and copy it to our 'line' */
                bytes_written = MSUTILS_HexToAscii((uint8_t*)p_header->u.m_drm_license.p_buf,
                                               p_header->u.m_drm_license.length,
                                               pos, 
                                               (end - pos));
                MS_ASSERT(bytes_written != -1);
            }
	    break;
	case E_NETWORK_HEADER_DRM_SUB_LICENSE:
	    bytes_written = snprintf(pos, (end - pos), "%s", MappingHeaders[i].header_name);
            /* snprintf returns length of bytes that would be written
             *          - if return < 0, an error occured
             *          - if return >= length output truncated
             */
            if ((bytes_written > 0) && (bytes_written < (end - pos)))                
            {
                pos += bytes_written;
                if (p_header->send_mode == NET_LAYER::NETWORK_HEADER::E_SEND_MODE_CHUNK_EXTENSION)
                {
                    bytes_written = snprintf(pos, (end - pos), "=");
                }
                else
                {
                    bytes_written = snprintf(pos, (end - pos), ": ");
                }
            }    
            MS_ASSERT((bytes_written > 0) && (bytes_written < (end - pos)));

            if ((bytes_written > 0) && (bytes_written < (end - pos)))                
            {
                pos += bytes_written;
      	        XDEBUG_TRACE1_3("header type is E_NETWORK_HEADER_DRM_SUB_LICENSE, header name='%s', size of sub license buffer = %lu, remaining of line = %lu",
        			    line, 
        			    p_header->u.m_drm_sub_license.length,
        			    (end - pos));		    

                /* this call will convert the hex IV buffer into straing ascii hex and copy it to our 'line' */
                bytes_written = MSUTILS_HexToAscii((uint8_t*)p_header->u.m_drm_sub_license.p_buf,
                                                    p_header->u.m_drm_sub_license.length,
                                                    pos,
                                                    (end - pos));
                MS_ASSERT(bytes_written != -1);
            }
	    break;
	case E_NETWORK_HEADER_DRM_DTCP_HEADER:
            /* generating the header name and then adding the string buffer itself */
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: ",MappingHeaders[i].header_name),
                                      line_length);
        if(MS_STATUS_OK != ms_status)
        {
            MS_ASSERT_ZERO("Error occurred or Buffer too small");
        }
        else
        {
            offset_in_line = strnlen(line, line_length);

            XDEBUG_TRACE1_4("header type is E_NETWORK_HEADER_DRM_DTCP_HEADER, header name='%s',offset_in_line=%lu, size of dtcp header = %lu, size of line = %lu",
                            line,
                            offset_in_line,
                            p_header->u.m_drm_dtcp_header.length,
                            (line_length - offset_in_line));
            /* this call will convert the hex IV buffer into straing ascii hex and copy it to our 'line' */
            bytes_written = MSUTILS_HexToAscii((uint8_t*)p_header->u.m_drm_dtcp_header.p_buf,
                                                p_header->u.m_drm_dtcp_header.length,
                                                line + offset_in_line,
                                                (line_length - offset_in_line));
            MS_ASSERT(bytes_written != -1);
        }
        break;
	case E_NETWORK_HEADER_STREAMING_MODE:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_streaming_mode),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
	    break;   
	case E_NETWORK_HEADER_CLIENT_JITTER:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_client_jitter),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
	    break;
    case E_NETWORK_HEADER_CM_CONNECTION:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_cm_connection),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
	    break;
	case E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_http_callback_identifier),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
	case E_NETWORK_HEADER_CLIENT_BUFFER:
        ms_status = CheckBytesWritten(snprintf(line, line_length,"%s: %ld",
                                        MappingHeaders[i].header_name, p_header->u.m_client_buffer_size),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
	    break;
	case E_NETWORK_HEADER_CHUNKED_ENCODING:
	    /* no data to send with this header */
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %s",MappingHeaders[i].header_name, "chunked"),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
	    break;
	case E_NETWORK_HEADER_GET_AVAILABLE_SEEK_RANGE:
	case E_NETWORK_HEADER_GET_CONTENT_FEATURES:
	    /* no data to send with this header */
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %s",MappingHeaders[i].header_name, "1"),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
	    break;
	case E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE:
	    /* in playback mode, start time should alway be 0 */
	    if (p_header->u.m_available_range.mode == 1) 
	    {
		XDEBUG_ASSERT(p_header->u.m_available_range.range.start_time_milli == 0);
	    }
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d npt=%lu.%lu-%lu.%lu",MappingHeaders[i].header_name, 
                                            p_header->u.m_available_range.mode,
                                            p_header->u.m_available_range.range.start_time_milli/1000,
                                            p_header->u.m_available_range.range.start_time_milli%1000,
                                            p_header->u.m_available_range.range.end_time_milli/1000,
                                            p_header->u.m_available_range.range.end_time_milli%1000),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
  	    break;
	case E_NETWORK_HEADER_TIME_SEEK_RANGE:
	    if (p_header->u.m_time_seek_range.is_close == true)
	    {
		bytes_written = snprintf(line, line_length, "%s:npt=%lu.%lu-%lu.%lu/*",MappingHeaders[i].header_name, 
			 p_header->u.m_time_seek_range.range.start_time_milli/1000,
			 p_header->u.m_time_seek_range.range.start_time_milli%1000,
			 p_header->u.m_time_seek_range.range.end_time_milli/1000,
			 p_header->u.m_time_seek_range.range.end_time_milli%1000);
	    }
	    else /* open range */
	    {
		bytes_written = snprintf(line, line_length, "%s:npt=%lu.%lu-/*",MappingHeaders[i].header_name, 
			p_header->u.m_time_seek_range.range.start_time_milli/1000,
			p_header->u.m_time_seek_range.range.start_time_milli%1000);
	    }
        ms_status = CheckBytesWritten(bytes_written, line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
	    break;
	case E_NETWORK_HEADER_CONTENT_TYPE:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %s",
                                        MappingHeaders[i].header_name, p_header->u.m_content_type),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
	case E_NETWORK_HEADER_CONTENT_FEATURES:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %s",
                                        MappingHeaders[i].header_name, p_header->u.m_content_features),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
	case E_NETWORK_HEADER_PLAY_SPEED:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: speed=%ld",
                                        MappingHeaders[i].header_name, p_header->u.m_speed),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
	case E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: rate=%d",
                                        MappingHeaders[i].header_name, p_header->u.m_iframe_rate_in_second),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
	case E_NETWORK_HEADER_CONNECTION_TYPE:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_connection_type),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_MS_PROTOCOL_VERSION:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_protocol_version),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_SPEED:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %ld",
                                        MappingHeaders[i].header_name, p_header->u.m_speed),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_IS_IFRAME:
        /* @todo need to improve this, do I really want to to write XTRUE/XFALSE??? */
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %s",
                                        MappingHeaders[i].header_name, XBOOL_TO_STRING(p_header->u.m_is_key_frame)),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_IFRAME_INTERVAL:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_key_frame_display_interval),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_FLUSH:
        /* @todo need to improve this, do I really want to to write XTRUE/XFALSE??? */
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %s",
                                        MappingHeaders[i].header_name, XBOOL_TO_STRING(p_header->u.m_should_flush)),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_GET_POSITION_METHOD:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_get_pos_method),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_POSITION_RETRIVED:
        /* pass XI64 numbers as "high, low" */
        XDEBUG_TRACE1_2("about to send position retrieved with pts=(%ld, %lu)",
		    MSUTILS::XI64Hi(&p_header->u.m_pts),
		    MSUTILS::XI64Low(&p_header->u.m_pts));
        ms_status = MSUTILS::XI64ToChar(xi64_str, &p_header->u.m_pts, 50);
        MS_XERR_AB(ms_status == MS_STATUS_OK);
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %s",MappingHeaders[i].header_name, xi64_str),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_SYNC_NUM:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_sync_num),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_REQUEST:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "GET /%s HTTP/1.1" HTTP_HEADERS_LINE_DELIMIT "Host: %s:%s" HTTP_HEADERS_LINE_DELIMIT "Accept: */*",
                                               p_header->u.m_request.page,
                                               p_header->u.m_request.ip,
                                               p_header->u.m_request.port),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_RESULT_STATUS:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_result_status),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_COMMAND_TYPE:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_command_type),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %d",
                                        MappingHeaders[i].header_name, p_header->u.m_concrete_command_complete_type),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
        break;
    case E_NETWORK_HEADER_REDIRECTED_URL:
        MS_ASSERT_ZERO("HEADER NOT SUPPORTED");
        break;
	case E_NETWORK_HEADER_MS_KEEP_ALIVE:
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %s",
                                        MappingHeaders[i].header_name, XBOOL_TO_STRING(p_header->u.m_keep_alive)),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
    break;
	case E_NETWORK_HEADER_CONNECTION_CLOSE:
	    /* no data to send with this header */
        ms_status = CheckBytesWritten(snprintf(line, line_length, "%s: %s",MappingHeaders[i].header_name, "close"),
                                      line_length);
        MS_ASSERT(ms_status == MS_STATUS_OK);
	    break;
	case E_NETWORK_HEADER_HOST:
	case E_NETWORK_HEADER_ACCEPT:
	    /* by now we only recognize these headers, doing nothing */
	    break;

	case E_NETWORK_HEADER_APP_INFO:
	    bytes_written = snprintf(pos, (end - pos), "%s", MappingHeaders[i].header_name);

            /* snprintf returns length of bytes that would be written
             *          - if return < 0, an error occured
             *          - if return >= length output truncated
             */
            if ((bytes_written > 0) && (bytes_written < (end - pos)))                
            {
                pos += bytes_written;
                if (p_header->send_mode == NET_LAYER::NETWORK_HEADER::E_SEND_MODE_CHUNK_EXTENSION)
                {
                    bytes_written = snprintf(pos, (end - pos), "=\"");
                }
                else
                {
                    bytes_written = snprintf(pos, (end - pos), ": \"");
                }
            }    

            if (((bytes_written > 0) && (bytes_written < (end - pos))) &&
                (p_header->u.m_app_info.cds_id[0] != '\0'))
            {
                pos += bytes_written;
                bytes_written = snprintf(pos, (end - pos), "CDS_ID=%s ", p_header->u.m_app_info.cds_id);
            }    

            if (((bytes_written > 0) && (bytes_written < (end - pos))) &&
                (p_header->u.m_app_info.public_uri[0] != '\0'))
            {
                pos += bytes_written;
                bytes_written = snprintf(pos, (end - pos), "Public_URI=%s ", p_header->u.m_app_info.public_uri);
            }    

            if (((bytes_written > 0) && (bytes_written < (end - pos))) &&
                (p_header->u.m_app_info.rating[0] != '\0'))
            {
                pos += bytes_written;
                bytes_written = snprintf(pos, (end - pos), "Rating=%s ", p_header->u.m_app_info.rating);
            }    

            if ((bytes_written > 0) && (bytes_written < (end - pos))) 
            {
                /* add TuneTo info if needed */
                if (p_header->u.m_app_info.tune_to_info.type == NET_LAYER::NETWORK_HEADER::E_TUNE_TO_TYPE_LIVE)
                {
                    pos += bytes_written;
                    bytes_written = snprintf(pos, (end - pos), "TuneTo=Live ");
                }
                else if (p_header->u.m_app_info.tune_to_info.type == NET_LAYER::NETWORK_HEADER::E_TUNE_TO_TYPE_POS)
                {
                    pos += bytes_written;
                    bytes_written = snprintf(pos, (end - pos), "TuneTo=%lu ", p_header->u.m_app_info.tune_to_info.pos_in_sec);
                }
                else
                {
                    /* ignore */
                }
            }    

            if ((bytes_written > 0) && (bytes_written < (end - pos)))                
            {
                /* Remove trailing space */
                if (*(pos + bytes_written - 1) == ' ')
                {
                    pos += bytes_written - 1;
                }
                else
                {
                    pos += bytes_written;
                }                
                bytes_written = snprintf(pos, (end - pos), "\"");
            }    
            MS_ASSERT((bytes_written > 0) && (bytes_written < (end - pos)));
	    break;
        case E_NETWORK_HEADER_TRANSCODE_GROWING:
            ms_status = CheckBytesWritten(snprintf(line, line_length, "%s:%d",
                                            MappingHeaders[i].header_name, p_header->u.m_is_growing_source),
                                          line_length);
            MS_ASSERT(ms_status == MS_STATUS_OK);
            break;
	case E_NETWORK_HEADER_REQUEST_URL:
        case E_NETWORK_HEADER_INVALID:
        case E_NETWORK_HEADER_LAST:
            MS_ASSERT_ZERO("invalid header type");
            break;
        case E_NETWORK_HEADER_RESPONSE:
            ConvertMsStatusToHTTPResponseString(
                    p_header->u.m_response_status,
                    &status_line);
            ms_status = CheckBytesWritten(snprintf(line, line_length, status_line),
                                          line_length);
            MS_ASSERT(ms_status == MS_STATUS_OK);
            break;
    }	

    /*     /\* +2 because of ': '*\/ */
    /*     if (output_header_length < (strlen(p_header_name) + strlen(p_header->u.p_data) +2 )) */
    /*     { */
    /* 	MS_ASSERT_ZERO("buffer alloacetd for output header is too small"); */
    /* 	ms_status = MS_STATUS_ERROR; */
    /*     } */
    /*     else */
    /*     { */
    /* 	sprintf (p_output_header, "%s: %s",p_header_name, p_header->u.p_data); */
    /*     } */
    XDEBUG_EXIT_POINT:
    return ms_status;    
}

/*===========================================================================*/
/* line is a http header in format "header:data"*/
MS_STATUS HTTP_NET_LAYER::ConvertLineToNetworkHeader(_in_ const char *line, 
        _in_ bool does_line_include_header_type,
        _out_ NETWORK_HEADER *p_header,
        _out_ bool *is_needed)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertLineToNetworkHeader");
    char 		 header_type[MAX_HEADER_LENGTH_WITHOUT_DRM_LICENSE+ 1];
    char 		 header_data[MAX_HEADER_LENGTH_WITHOUT_DRM_LICENSE + 1];
    MS_STATUS  	 	 ms_status = MS_STATUS_OK;
    unsigned int         header_length = 0; 
    unsigned int         data_length   = 0;
    unsigned int 	 i;
    int 		line_length;
    int 		res;
    const char 		*p_chr;
    
    line_length = strnlen(line, MAX_HEADER_LENGTH_WITHOUT_DRM_LICENSE + 1);
    if (line_length > (int)MAX_HEADER_LENGTH_WITHOUT_DRM_LICENSE)
    {
	XDEBUG_ERR1_1("HTTP header string is longer than expected (>%d). Return error",
	    MAX_HEADER_LENGTH_WITHOUT_DRM_LICENSE);
	ms_status = MS_STATUS_NETWORK_ERROR;
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
*is_needed = false;    
XDEBUG_TRACE3_2("Parsing line %s, in size of %d", line, line_length);
    /* need to add some protective code before strncpy */
   
    if (does_line_include_header_type)
    {
	/* parse header_type & data from line */
	p_chr = strchr(line,HEADER_DELIMIT);
	if (p_chr != XNULL)
	{
	    XDEBUG_TRACE2_2("found : , p_chr-line = %d, line_length - (p_chr-line) = %d", p_chr-line, line_length - (p_chr-line));
            header_length = ((unsigned int) (p_chr - line));
            if (header_length < MAX_HEADER_LENGTH_WITHOUT_DRM_LICENSE)
            {
                strncpy(header_type, line, header_length);
            }
            else
            {
                XERR_RAISE(ms_status,MS_STATUS_ERROR); 
            }
            header_type[header_length] = '\0'; /* set null termination  */
	    
            data_length = (unsigned int) (strlen(line) - (p_chr-line));
            if (data_length < MAX_HEADER_LENGTH_WITHOUT_DRM_LICENSE)
            {
                strncpy(header_data, p_chr+1, data_length);
            }
            else
            {
                XERR_RAISE(ms_status,MS_STATUS_ERROR); 
            }
            header_data[data_length] = '\0'; /* set null termination  */
	    XDEBUG_TRACE2_2("header_type = %s, header_data = %s",header_type, header_data);
	}
	else
	{
	    XDEBUG_WARN1_0("didn't find ':' in header line");
	    XERR_RAISE(ms_status, MS_STATUS_NETWORK_ERROR);
	}
	
	/* convert the header type to enum */
	p_header->m_type = E_NETWORK_HEADER_INVALID;
	for (i=0; i<sizeof(MappingHeaders)/sizeof(MappedHeader); i++)
	{
	    if (strcmp(header_type, MappingHeaders[i].header_name) == 0 )
	    {
		XDEBUG_TRACE2_1("found a match to header_type %s", header_type);
		p_header->m_type = MappingHeaders[i].header_type;
		*is_needed = true;
		break;
	    }
	}
    }
    else /* refer to the header type in p_header (given by the caller) */
    {
	if (p_header == NULL)
	{
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	strncpy(header_data, line, line_length);
	header_data[line_length] = '\0'; /* set null termination  */
	XDEBUG_TRACE2_2("header type = %s, header_data = %s",p_header->ToString(), header_data);
	*is_needed = true;
    }
    
    /* convert data from string to correct type */
    switch (p_header->m_type)
    {
        case E_NETWORK_HEADER_RANGE:
	    /* p_header->u.m_range array is 64 bytes length, while header_data is up to 255 bytes, hence - using strncpy
	       to copy only 64 bytes (while assuming that header_data already contains null-terminator in these bytes) */
            strncpy(p_header->u.m_range, header_data, 64);
            break;
        case E_NETWORK_HEADER_CONTENT_LENGTH:
            p_header->u.m_content_length = strtol(header_data,NULL,0);
            break;
	case E_NETWORK_HEADER_CM_CONNECTION:
	    p_header->u.m_cm_connection = atoi(header_data);
	    break;
	case E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER:
	    p_header->u.m_http_callback_identifier = atoi(header_data);
	    break;						
	case E_NETWORK_HEADER_STREAMING_MODE:
	    p_header->u.m_streaming_mode = (STREAMING_MODE)atoi(header_data);
	    break;
	case E_NETWORK_HEADER_CLIENT_JITTER:
	    p_header->u.m_client_jitter = atoi(header_data);
	    break;
	case E_NETWORK_HEADER_CLIENT_BUFFER:
	    p_header->u.m_client_buffer_size = strtol(header_data,NULL,0);
	    break;
	case E_NETWORK_HEADER_CHUNKED_ENCODING:
	    /* no data to receive from this header */
	    break;
        case E_NETWORK_HEADER_SPEED:
            p_header->u.m_speed =  strtol(header_data,NULL,0);
            break;
        case E_NETWORK_HEADER_IS_IFRAME:
            /* @todo need to improve this */
            if (strncmp(header_data, " XTRUE",strlen(" XTRUE")) == 0)
            {
                p_header->u.m_is_key_frame = XTRUE;
            }
            else if (strncmp(header_data, " XFALSE",strlen(" XFALSE")) == 0)
            {
                p_header->u.m_is_key_frame = XFALSE;
            }
            else
            {
                MS_ASSERT_ZERO("invalid bool value");
                *is_needed = false;
            }
            break;
        case E_NETWORK_HEADER_IFRAME_INTERVAL:
            p_header->u.m_key_frame_display_interval = atoi(header_data);
            break;
        case E_NETWORK_HEADER_CONNECTION_TYPE:
            p_header->u.m_connection_type = (NETWORK_CONNECTION_CHANNEL_TYPE) atoi(header_data);
            break;
        case E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE:
            p_header->u.m_concrete_command_complete_type =(CONCRETE_COMMAND_COMPLETED_TYPE) atoi(header_data);
            break;
        case E_NETWORK_HEADER_MS_PROTOCOL_VERSION:
            p_header->u.m_protocol_version = (NETWORK_PROTOCOL_VERSION) atoi(header_data);
            break;
        case E_NETWORK_HEADER_FLUSH:
            /* @todo need to improve this */
            if (strncmp(header_data, " XTRUE", strlen(" XTRUE")) == 0)
            {
                p_header->u.m_should_flush = XTRUE;
            }
            else if (strncmp(header_data, " XFALSE",strlen(" XFALSE")) == 0)
            {
                p_header->u.m_should_flush = XFALSE;
            }
            else
            {
                XDEBUG_WARN1_1("header_data = <%s>", header_data);
                MS_ASSERT_ZERO("invalid bool value");
                *is_needed = false;
            }
            break;
        case E_NETWORK_HEADER_GET_POSITION_METHOD:
            p_header->u.m_get_pos_method = (GET_POSITION_METHOD) atoi(header_data);
            break;
        case E_NETWORK_HEADER_POSITION_RETRIVED:
            ms_status = MSUTILS::CharToXI64(header_data, &p_header->u.m_pts);
            MS_XERR_AB(ms_status == MS_STATUS_OK);
            XDEBUG_TRACE1_3("position retrieved with pts=(%ld, %lu), was build from %s",
			    MSUTILS::XI64Hi(&p_header->u.m_pts),
			    MSUTILS::XI64Low(&p_header->u.m_pts),
			    header_data);
            break;
        case E_NETWORK_HEADER_SYNC_NUM:
            p_header->u.m_sync_num = atoi(header_data);
            break;
        case E_NETWORK_HEADER_RESULT_STATUS:
            p_header->u.m_result_status = (MS_STATUS) atoi(header_data);
            break;
        case E_NETWORK_HEADER_COMMAND_TYPE:
            p_header->u.m_command_type =(COMMAND_TYPE) atoi(header_data);
            break;
	case E_NETWORK_HEADER_MS_KEEP_ALIVE:
            if (strncmp(header_data, " XTRUE", strlen(" XTRUE")) == 0)
            {
                p_header->u.m_keep_alive = XTRUE;
            }
            else if (strncmp(header_data, " XFALSE",strlen(" XFALSE")) == 0)
            {
                p_header->u.m_keep_alive = XFALSE;
            }
            else
            {
                XDEBUG_WARN1_1("header_data = <%s>", header_data);
                MS_ASSERT_ZERO("invalid bool value");
                *is_needed = false;
            }
            break;
        case E_NETWORK_HEADER_TIME_SEEK_RANGE:
	    ms_status = ParseTimeSeekRangeHeader(header_data,p_header);
	    MS_XERR_AB(ms_status == MS_STATUS_OK);	    
	    break;
	
	case E_NETWORK_HEADER_GET_AVAILABLE_SEEK_RANGE:
	case E_NETWORK_HEADER_GET_CONTENT_FEATURES:
	    if (1 != atoi(header_data))
	    {
		XDEBUG_ERR1_2(" %s header has bad value (%s). the expected value is 1.",p_header->ToString(), header_data);
		XERR_RAISE(ms_status, MS_STATUS_ERROR);		
	    }
	    break;
	case E_NETWORK_HEADER_PLAY_SPEED:
	    res = sscanf(header_data," speed = %ld ", &(p_header->u.m_speed));
	    if (1 != res)
	    {
		XDEBUG_ERR1_2("failed to parse header type = %s, header_data = %s",p_header->ToString(), header_data);
		XERR_RAISE(ms_status, MS_STATUS_ERROR);		
	    }

	    break;
	    
	case E_NETWORK_HEADER_DRM_IV:
	case E_NETWORK_HEADER_DRM_LICENSE:
	/* If you are implementing DRM_LICENSE, then be sure to use MAX_HEADER_LENGTH and not 
	MAX_HEADER_LENGTH_WITHOUT_DRM_LICENSE in this function. You might also want to consider
	stack sizes of all the relevant threads */
	case E_NETWORK_HEADER_DRM_SUB_LICENSE:
	case E_NETWORK_HEADER_DRM_DTCP_HEADER:
	    MS_ASSERT_ZERO("NOT IMPLEMENTED");
	    break;

        case E_NETWORK_HEADER_RESPONSE:
        case E_NETWORK_HEADER_REQUEST:
            MS_ASSERT_ZERO("invalid header type");
            break;
        case E_NETWORK_HEADER_REDIRECTED_URL:
            XDEBUG_WARN1_0("REDIRECT Not supported yet...");
            break;
        case E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE:
		XDEBUG_WARN1_0("AVAILABLE_SEEK_RANGE Not supported");
		break;
	case E_NETWORK_HEADER_CONNECTION_CLOSE:
	    /* no data to receive from this header */
	    break;
	case E_NETWORK_HEADER_APP_INFO:
		XDEBUG_WARN1_0("APP_INFO Not supported");
		break;

	case E_NETWORK_HEADER_REQUEST_URL:
	case E_NETWORK_HEADER_CONTENT_TYPE:
	case E_NETWORK_HEADER_CONTENT_FEATURES:
	case E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE:
	case E_NETWORK_HEADER_TRANSCODE_GROWING:
            XDEBUG_WARN1_0("header type is not supported. ignoring");
            break;

	case E_NETWORK_HEADER_HOST:
	case E_NETWORK_HEADER_ACCEPT:
	    /* by now we only recognize these headers, doing nothing */
	    break;

        case E_NETWORK_HEADER_INVALID:
        case E_NETWORK_HEADER_LAST:
	    XDEBUG_WARN1_1("invalid header type: %s", line);
            break;
    }
    ms_status = MS_STATUS_OK;
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/** 
 * @brief pase the header line according to the format: "npt" "=" npt_start_time "-" [npt_end_time]  
 *        examples:
 *            npt=10-20
 *            npt=10-
 *            npt=10 -20
 *            npt=10- 20
 *            npt= 20.3 - 20.678
 * 
 * @param header_data - header string 
 * @param p_header - header object 
 * 
 * @return  ms_status. if the string is not according to the expected format, return error
 * 
 * @temporal synchronous, immediate
 */
MS_STATUS HTTP_NET_LAYER::ParseTimeSeekRangeHeader(
    _in_   char          *header_data,
    _out_ NETWORK_HEADER *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ParseTimeSeekRangeHeader");

    char         s_npt_time[10];

    MS_STATUS    ms_status      = MS_STATUS_ERROR;
    MS_STATUS    convert_status = MS_STATUS_ERROR;
    char        *p_sub_string   = NULL;
    int          res            = 0;
    
    /* split npt_start_time and npt_end_time */
    p_sub_string = strtok(header_data,"-");
    XERR_GO(p_sub_string != NULL);
    
    /* parse "npt" "=" npt_start_time */
    res = sscanf(p_sub_string, " npt = %9s ", s_npt_time);
    XERR_GO(res = 1);
    /* convert strings to time  */
    convert_status = ConvertNptStringToTimeInMilli(s_npt_time, 
						&(p_header->u.m_time_seek_range.range.start_time_milli));
    MS_XERR_AB(convert_status == MS_STATUS_OK);
	    
    /* check if there is also npt_end_time */
    p_sub_string = strtok(NULL, "- ");
    if (p_sub_string != NULL)
    {
	/* parse npt_end_time */
	res = sscanf(p_sub_string, " %9s ", s_npt_time);
	XERR_GO(res = 1);
	/* convert strings to time  */
	convert_status = ConvertNptStringToTimeInMilli(s_npt_time, 
						    &(p_header->u.m_time_seek_range.range.end_time_milli));
	MS_XERR_AB(convert_status == MS_STATUS_OK);
	
	p_header->u.m_time_seek_range.is_close = true;
	XDEBUG_TRACE1_2("this is close range. range in milli = %lu - %lu",
                        p_header->u.m_time_seek_range.range.start_time_milli,
			p_header->u.m_time_seek_range.range.end_time_milli);
	    
    }
    else
    {
	p_header->u.m_time_seek_range.is_close = false;
	XDEBUG_TRACE1_1("this is open range. seek position in milli = %lu", 
			p_header->u.m_time_seek_range.range.start_time_milli);
    }

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status;
}


/**
 * @brief convert npt string to xulong value of time in milli seconds.
 *        the expected string format is: 1*DIGIT [ "." 1*3DIGIT ]
 *        example: 12.67 will be convert to 12670 milli.
 *
 * @param p_string 
 * @param p_time_in_milli 
 *
 * @return  ms_status. if the string is not according to the expected format, return error
 *
 * @temporal synchronous, immediate
 */
MS_STATUS HTTP_NET_LAYER::ConvertNptStringToTimeInMilli(
    _in_  char     *p_string, 
    _out_ XULONG        *p_time_in_milli)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertNptStringToTimeInMilli");

    char         s_upper_number_part[10];
    char         s_lower_number_part[5];

    MS_STATUS    ms_status                      = MS_STATUS_ERROR;
    char         *p_decimal_point               = NULL;
    unsigned int low_num_length                 = 0;
    unsigned int upper_num_length               = 0;

    /* initialization stage */
    upper_num_length = strlen(p_string);
    strcpy(s_lower_number_part, "0");

    /* split upper and lower parts of the number */
    p_decimal_point = strchr(p_string, '.');

    /* build lower number string */
    if (p_decimal_point != NULL)
    {
        strncpy(s_lower_number_part, &p_decimal_point[1], sizeof(s_lower_number_part) - 1);
        /* update upper number lenght */
        upper_num_length -= strlen(p_decimal_point);
    }

    low_num_length = strlen(s_lower_number_part);
    /* expecting up to 3 digits after the decimal point */
    XERR_GO((low_num_length >= 1) && (low_num_length <= 3));
  
    /* build upper number string */
    XERR_GO(upper_num_length < sizeof(s_upper_number_part)); 
    strncpy(s_upper_number_part, p_string, upper_num_length);
    s_upper_number_part[upper_num_length] = '\0';
    
    /*sum upper and lower values */
    *p_time_in_milli = (atoi(s_upper_number_part) * 1000) +
	(atoi(s_lower_number_part) * MSUTILS::Pow(10, (3 - low_num_length)));

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status;
}

#if NET_WRITER_SEND_FILE_TO_NFS /* just for testing */
void open_nfs_file ()
{    
    SrcFileFD= open(FileName, O_RDWR|O_CREAT);
    XDEBUG_TRACE1_1("file_fd to send to NFS is %d", SrcFileFD);
}

void write_nfs_file (char *p_buf, int length)
{
    int res;

    /* writing the data to file on NFS just for debugging */
    res = write(SrcFileFD,p_buf, length);
    XDEBUG_TRACE1_1("%d bytes werwe wrriten to the file on NFS", length);
}
#endif

/*  LocalWords:  req
 */
