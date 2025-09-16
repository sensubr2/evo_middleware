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

/** @addtogroup net_layer net_layer
 * @{
 */
/**
 * 
 * @file   net_layer.cpp
 * @author Amiel Fisher
 * @date   Sun May 30 17:08:56 2010
 * 
 * @brief  
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */						    
extern "C" {
#include "ms_xdebug.h"
}
#include "net_layer.hpp"
#include "ms_common.hpp"
#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
#include "command_handler.hpp"  /*the server needs it for live and to declare item's memory*/
#endif
using namespace MSCPP;

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/** @} end addtogroup net_layer
 */


/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_NET_LAYER_FILE_ID, "NET_LAYER");


/*****************************************************************************\
\ function implementation								    
\*****************************************************************************/

/*===========================================================================*/
NET_LAYER::NETWORK_CHUNK::NETWORK_CHUNK()
{
    m_p_buff = NULL;
    m_buff_length = 0;
}

/*===========================================================================*/
NET_LAYER::NETWORK_CHUNK::NETWORK_CHUNK(const NETWORK_CHUNK &p_other)
{
    /* For now, doing shallow copy of the union as I assume it should reffer to the same buffer
       that MS works on.
       this function is being used when inserting NETWORK_CHUNK into the container 
    */

    m_p_buff = p_other.m_p_buff;
    m_buff_length = p_other.m_buff_length;
}

/*===========================================================================*/
void NET_LAYER::NETWORK_CHUNK::operator=(_in_ const NETWORK_CHUNK &p_other)
{
    /* For now, doing shallow copy of the union as I assume it should reffer to the same buffer
       that MS works on.
       this function is being used when inserting NETWORK_CHUNK into the container 
    */

    m_p_buff = p_other.m_p_buff;
    m_buff_length = p_other.m_buff_length;
}

/*===========================================================================*/
XBOOL NET_LAYER::NETWORK_CHUNK::IsEqual(_in_ const NETWORK_CHUNK *p_other) const
{
    /* for now return false, maybe can compare the point & length*/
    return XFALSE;
}

/*===========================================================================*/
const char* NET_LAYER::NETWORK_CHUNK::ToString() const
{
    return "buff_length = %d";
}	    

/*===========================================================================*/
NET_LAYER::NETWORK_CHUNK::~NETWORK_CHUNK()
{
/* do nothing */

}

/*===========================================================================*/
NET_LAYER::NETWORK_HEADER::NETWORK_HEADER()
{
    m_type = E_NETWORK_HEADER_INVALID;

    /* This decides if the header will be sent with ":" (respose) or "=" (chunk header) 
       Most of the headers as send as part of response, few are sent as part of both 
       chunk header and response.
       The default value is "response header" as it simplifies the code.  */

    send_mode = E_SEND_MODE_RESPONSE;
}

/*===========================================================================*/
NET_LAYER::NETWORK_HEADER::NETWORK_HEADER(const NETWORK_HEADER &p_other)
{
    /* For now, doing shallow copy of the union as I assume it doesn't contain string or pointers.
       in case we will add into the union one of these type we will need to implement deep copy
       as this function is being used when inserting NETWORK_HEADER into the container */

    m_type = p_other.m_type;
    send_mode = p_other.send_mode;
    u = p_other.u;

}
/*===========================================================================*/
void NET_LAYER::NETWORK_HEADER::operator=(const NETWORK_HEADER &p_other)
{
    /* For now, doing shallow copy of the union as I assume it doesn't contain string or pointers.
       in case we will add into the union one of these type we will need to implement deep copy
       as this function is being used when inserting NETWORK_HEADER into the container */
    m_type = p_other.m_type;
    send_mode = p_other.send_mode;
    u = p_other.u;

}

/*===========================================================================*/
NET_LAYER::NETWORK_HEADER::~NETWORK_HEADER()
{
/* do nothing */

}

/*===========================================================================*/
XBOOL NET_LAYER::NETWORK_HEADER::IsEqual(_in_ const NETWORK_HEADER *p_other) const
{
    if (m_type == p_other->m_type)
    {
	return XTRUE;
    }
    else
    {
	return XFALSE;
    }
}
/*===========================================================================*/
const char*  NET_LAYER::NETWORK_HEADER::ToString() const
{	
    switch (m_type)
    {
	case E_NETWORK_HEADER_INVALID:
	    return "E_NETWORK_HEADER_INVALID";
	case E_NETWORK_HEADER_RANGE:
	    return "E_NETWORK_HEADER_RANGE";
	case E_NETWORK_HEADER_CONTENT_LENGTH:
	    return "E_NETWORK_HEADER_CONTENT_LENGTH";
	case E_NETWORK_HEADER_DRM_IV:
	    return "E_NETWORK_HEADER_DRM_IV";
	case E_NETWORK_HEADER_DRM_LICENSE:
	    return "E_NETWORK_HEADER_DRM_LICENSE";
	case E_NETWORK_HEADER_DRM_SUB_LICENSE:
	    return "E_NETWORK_HEADER_DRM_SUB_LICENSE";
	case E_NETWORK_HEADER_CONNECTION_TYPE:
	    return "E_NETWORK_HEADER_CONNECTION_TYPE";
	case E_NETWORK_HEADER_MS_PROTOCOL_VERSION:
	    return "E_NETWORK_HEADER_MS_PROTOCOL_VERSION";
	case E_NETWORK_HEADER_CM_CONNECTION:
	    return "E_NETWORK_HEADER_CM_CONNECTION";
	case E_NETWORK_HEADER_SYNC_NUM:
	    return "E_NETWORK_HEADER_SYNC_NUM";
	case E_NETWORK_HEADER_SPEED:
	    return "E_NETWORK_HEADER_SPEED";
	case E_NETWORK_HEADER_IS_IFRAME:
	    return "E_NETWORK_HEADER_IS_IFRAME";
	case E_NETWORK_HEADER_IFRAME_INTERVAL:
	    return "E_NETWORK_HEADER_IFRAME_INTERVAL";
	case E_NETWORK_HEADER_FLUSH:
	    return "E_NETWORK_HEADER_FLUSH";
	case E_NETWORK_HEADER_GET_POSITION_METHOD:
	    return "E_NETWORK_HEADER_GET_POSITION_METHOD";
	case E_NETWORK_HEADER_POSITION_RETRIVED:
	    return "E_NETWORK_HEADER_POSITION_RETRIVED";
	case E_NETWORK_HEADER_RESPONSE:
	    return "E_NETWORK_HEADER_RESPONSE";
	case E_NETWORK_HEADER_RESPONSE_CODE:
	    return "E_NETWORK_HEADER_RESPONSE_CODE";
	case E_NETWORK_HEADER_REQUEST:
	    return "E_NETWORK_HEADER_REQUEST";
	case E_NETWORK_HEADER_RESULT_STATUS:
	    return "E_NETWORK_HEADER_RESULT_STATUS";
	case E_NETWORK_HEADER_COMMAND_TYPE:
	    return "E_NETWORK_HEADER_COMMAND_TYPE";
	case E_NETWORK_HEADER_REDIRECTED_URL:
	    return "E_NETWORK_HEADER_REDIRECTED_URL";
	case E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE:
	    return "E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE";
	case E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER:
	    return "E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER";
	case E_NETWORK_HEADER_STREAMING_MODE:
	    return "E_NETWORK_HEADER_STREAMING_MODE";
	case E_NETWORK_HEADER_CLIENT_JITTER:
	    return "E_NETWORK_HEADER_CLIENT_JITTER";
	case E_NETWORK_HEADER_CLIENT_HAS_VIDEO:
		return "E_NETWORK_HEADER_CLIENT_HAS_VIDEO";
	case E_NETWORK_HEADER_CLIENT_VIDEO_ENCODING_TYPE:
		return "E_NETWORK_HEADER_CLIENT_VIDEO_ENCODING_TYPE";
	case E_NETWORK_HEADER_MS_KEEP_ALIVE:
	    return "E_NETWORK_HEADER_MS_KEEP_ALIVE";
	case E_NETWORK_HEADER_TRANSCODE_APPEND_POINT:
	    return "E_NETWORK_HEADER_TRANSCODE_APPEND_POINT";
	case E_NETWORK_HEADER_REQUEST_URL:
	    return "E_NETWORK_HEADER_REQUEST_URL";
	case E_NETWORK_HEADER_CLIENT_BUFFER:
	    return "E_NETWORK_HEADER_CLIENT_BUFFER";
	case E_NETWORK_HEADER_CHUNKED_ENCODING:
	    return "E_NETWORK_HEADER_CHUNKED_ENCODING";
	case E_NETWORK_HEADER_GET_AVAILABLE_SEEK_RANGE:
	    return "E_NETWORK_HEADER_GET_AVAILABLE_SEEK_RANGE";
	case E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE:
	    return "E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE";
	case E_NETWORK_HEADER_TIME_SEEK_RANGE:
	    return "E_NETWORK_HEADER_TIME_SEEK_RANGE";
	case E_NETWORK_HEADER_CONNECTION_CLOSE:
	    return "E_NETWORK_HEADER_CONNECTION_CLOSE";
	case E_NETWORK_HEADER_CONTENT_TYPE:
	    return "E_NETWORK_HEADER_CONTENT_TYPE";
	case E_NETWORK_HEADER_GET_CONTENT_FEATURES:
	    return "E_NETWORK_HEADER_GET_CONTENT_FEATURES";
	case E_NETWORK_HEADER_CONTENT_FEATURES:
	    return "E_NETWORK_HEADER_CONTENT_FEATURES";
	case E_NETWORK_HEADER_PLAY_SPEED:
	    return "E_NETWORK_HEADER_PLAY_SPEED";
	case E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE:
	    return "E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE";
	case E_NETWORK_HEADER_HOST:
	    return "E_NETWORK_HEADER_HOST";
	case E_NETWORK_HEADER_ACCEPT:
	    return "E_NETWORK_HEADER_ACCEPT";
	case E_NETWORK_HEADER_APP_INFO:
	    return "E_NETWORK_HEADER_APP_INFO";
	case E_NETWORK_HEADER_X_HN_STATUS:
	    return "E_NETWORK_HEADER_X_HN_STATUS";
    case E_NETWORK_HEADER_TRANSCODE_GROWING:
	    return "E_NETWORK_HEADER_TRANSCODE_GROWING";
	case E_NETWORK_HEADER_LAST:
	    return "E_NETWORK_HEADER_LAST";
    }
    return "invalid network header type";
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/
void NET_LAYER::NETWORK_HEADER::PrintHeader() const
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PrintHeader");
    /* NOTE: As MAX_HEADER_LENGTH is very huge it is not placed on the stack. In the future, please change this funtion to 
       work with memory allocated by the caller. Until then it will work with static variable. It's unlikely that two threads 
       will be executing this function in parallel. */
    static char 	header_info[MAX_HEADER_LENGTH];

    /* Check to make sure that only one thread is executing this function. */
    static int entry_count = 0;
    MS_ASSERT(entry_count == 0);
    entry_count = 1;
	
    memset(header_info,0,sizeof(header_info));	
    switch (m_type)
    {
	case E_NETWORK_HEADER_INVALID:		
	    sprintf(header_info,"%s", ToString());
	    break;
	case E_NETWORK_HEADER_REQUEST_URL:
	    sprintf(header_info,"%s, value = %s",ToString(),u.m_request_info.m_p_request_url);
	    break ; 
	case E_NETWORK_HEADER_RANGE:	
	    sprintf(header_info,"%s, value = %s",ToString(),u.m_range);
	    break;
	case E_NETWORK_HEADER_CONTENT_LENGTH:
	    sprintf(header_info,"%s, value = %ld",ToString(),u.m_content_length);
	    break;
	case E_NETWORK_HEADER_DRM_IV:
	    sprintf(header_info,"%s, length = %d",ToString(),u.m_drm_iv.length);
	    break;
	case E_NETWORK_HEADER_DRM_LICENSE:
	    sprintf(header_info,"%s, length = %d",ToString(),u.m_drm_license.length);
	    break;
	case E_NETWORK_HEADER_DRM_SUB_LICENSE:
	    sprintf(header_info,"%s, length = %d",ToString(),u.m_drm_sub_license.length);
	    break;
	case E_NETWORK_HEADER_CONNECTION_TYPE:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_connection_type);
	    break;
	case E_NETWORK_HEADER_MS_PROTOCOL_VERSION:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_protocol_version);
	    break;
	case E_NETWORK_HEADER_CM_CONNECTION:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_cm_connection);
	    break;
	case E_NETWORK_HEADER_SYNC_NUM:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_sync_num);
	    break;
	case E_NETWORK_HEADER_SPEED:
	    sprintf(header_info,"%s, value = %ld",ToString(),u.m_speed);
	    break;
	case E_NETWORK_HEADER_IS_IFRAME:
	    sprintf(header_info,"%s, value = %s",ToString(),(u.m_is_key_frame == 1 ?"TRUE":"FALSE"));
	    break;
	case E_NETWORK_HEADER_IFRAME_INTERVAL:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_key_frame_display_interval);
	    break;
	case E_NETWORK_HEADER_FLUSH:
	    sprintf(header_info,"%s, value = %s",ToString(),(u.m_should_flush == 1?"TRUE":"FALSE"));
	    break;		
	case E_NETWORK_HEADER_GET_POSITION_METHOD:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_get_pos_method);
	    break;
	case E_NETWORK_HEADER_POSITION_RETRIVED:
	    sprintf(header_info,"%s, value =(%ld, %lu)",ToString(),MSUTILS::XI64Hi(&u.m_pts), MSUTILS::XI64Low(&u.m_pts));		
	    break;
	case E_NETWORK_HEADER_RESPONSE:	   
	    sprintf(header_info,"%s, value = %s",ToString(),MS_COMMON::StatusToString(u.m_response_status));
	    break;
	case E_NETWORK_HEADER_RESPONSE_CODE:
		sprintf(header_info,"%s, value = %d",ToString(),u.m_response_status_code);
		break;
	case E_NETWORK_HEADER_REQUEST:
	    sprintf(header_info,"%s",ToString());
	    break;
	case E_NETWORK_HEADER_RESULT_STATUS:
	    sprintf(header_info,"%s, value = %s",ToString(),MS_COMMON::StatusToString(u.m_result_status));
	    break;
	case E_NETWORK_HEADER_COMMAND_TYPE:
#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	    sprintf(header_info,"%s, value = %s",ToString(),COMMAND_HANDLER::CommandTypeToString(u.m_command_type));	
#endif
#else
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_command_type);
#endif
	    break;
	case E_NETWORK_HEADER_CONCRETE_COMMAND_REQ_TYPE:
#if defined(ENABLE_STREAM_FROM_NETWORK) || defined(ENABLE_STREAM_TO_NETWORK)
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	    sprintf(header_info,"%s, value = %s",ToString(),COMMAND_HANDLER::ConcreteCommandCompletedTypeToString(u.m_concrete_command_complete_type));
#endif
#else
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_concrete_command_complete_type);
#endif
	    break;		
	case E_NETWORK_HEADER_REDIRECTED_URL:
	    sprintf(header_info,"%s  value = %s",ToString(),u.m_p_url);
	    break;
	case E_NETWORK_HEADER_HTTP_CALLBACK_IDENTIFIER:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_http_callback_identifier);
	    break;
	case E_NETWORK_HEADER_STREAMING_MODE:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_streaming_mode);
	    break;
	case E_NETWORK_HEADER_CLIENT_JITTER:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_client_jitter);
	    break;
	case E_NETWORK_HEADER_CLIENT_HAS_VIDEO:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_client_has_video);
	    break;
	case E_NETWORK_HEADER_CLIENT_VIDEO_ENCODING_TYPE:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_client_video_encoding_type);
	    break;
	case E_NETWORK_HEADER_MS_KEEP_ALIVE:
	    sprintf(header_info,"%s, value = %d",ToString(),u.m_keep_alive);
	    break;	
	case E_NETWORK_HEADER_TRANSCODE_APPEND_POINT:
	    sprintf(header_info,"%s",ToString());
	    break;
	case E_NETWORK_HEADER_CLIENT_BUFFER:
	    sprintf(header_info,"%s, value = %ld",ToString(),u.m_client_buffer_size);
	    break;
	case E_NETWORK_HEADER_CHUNKED_ENCODING:
	    sprintf(header_info,"%s", ToString());
	    break;
	case E_NETWORK_HEADER_GET_AVAILABLE_SEEK_RANGE:
	    sprintf(header_info,"%s",ToString());
	    break;
	case E_NETWORK_HEADER_AVAILABLE_SEEK_RANGE:
	    sprintf(header_info,"%s, mode = %d start_second = %lu, end_second = %lu", ToString(),
		    u.m_available_range.mode, 
		    u.m_available_range.range.start_second, 
		    u.m_available_range.range.end_second);
	    break;
	case E_NETWORK_HEADER_TIME_SEEK_RANGE:
	    sprintf(header_info,"%s, is_close = %d start_second = %lu, end_second (should be ignored if is_close = false) = %lu", ToString(),
		    u.m_time_seek_range.is_close, 
		    u.m_time_seek_range.range.start_second, 
		    u.m_time_seek_range.range.end_second);
	    break;
	case E_NETWORK_HEADER_CONNECTION_CLOSE:
	    sprintf(header_info,"%s",ToString());
	    break;
	case E_NETWORK_HEADER_CONTENT_TYPE:
	    sprintf(header_info,"%s, value = %s",ToString(), u.m_content_type);
	    break;
	case E_NETWORK_HEADER_GET_CONTENT_FEATURES:
	    sprintf(header_info,"%s",ToString());
	    break;
	case E_NETWORK_HEADER_CONTENT_FEATURES:
	    sprintf(header_info,"%s, value = %s",ToString(), u.m_content_features);
	    break;
	case E_NETWORK_HEADER_PLAY_SPEED:
	    sprintf(header_info,"%s, value = %ld",ToString(), u.m_speed);
	    break;
	case E_NETWORK_HEADER_FRAME_RATE_IN_TRICK_MODE:
	    sprintf(header_info,"%s, value = %d",ToString(), u.m_iframe_rate_in_second);
	    break;
	case E_NETWORK_HEADER_APP_INFO:
	    sprintf(header_info,"%s, value = %s",ToString(), u.m_app_info.request_string);
	    break;
    case E_NETWORK_HEADER_TRANSCODE_GROWING:
	    sprintf(header_info,"%s, value = %d",ToString(), u.m_is_growing_source);
	    break;
	case E_NETWORK_HEADER_HOST:
	case E_NETWORK_HEADER_ACCEPT:
	case E_NETWORK_HEADER_LAST:
	    sprintf(header_info,"%s",ToString());
	    break;
	case E_NETWORK_HEADER_X_HN_STATUS:
	    sprintf(header_info,"%s, value = %lu",ToString(),u.m_x_hn_status);
	    break;

    }	
    XDEBUG_TRACE1_1("type = %s",header_info);
    entry_count = 0;
    return;
}
#endif
/*===========================================================================*/
NET_LAYER::NET_LAYER(_in_ NET_NFY_FUNC   	 p_clbk_func,
		     _in_ void              	*p_user_data,
		     _in_ TRACE_ASSOCIATION     *p_parent)
    : m_socket_fd(-1), m_is_valid(XFALSE),	m_in_active_setOpt(XFALSE), m_send_recv_timeout(10000), m_p_user_data(p_user_data),m_p_nfy_func(p_clbk_func)
{
    SetParentTraceAssociation(p_parent);

    XDEBUG_DEFINE_FUNC_INFO("net_layer_constructor");
    XDEBUG_TRACE1_2("p_clbk_func=%x, p_user_data=%x",
		    p_clbk_func,
		    p_user_data);

}

/*===========================================================================*/
NET_LAYER::NET_LAYER(_in_ int    		 socket_fd,
		     _in_ NET_NFY_FUNC   	 p_clbk_func,
		     _in_ void              	*p_user_data,
		     _in_ TRACE_ASSOCIATION     *p_parent)
    : m_socket_fd(socket_fd), m_is_valid(XFALSE),m_in_active_setOpt(XFALSE), m_send_recv_timeout(10000), m_p_user_data(p_user_data), m_p_nfy_func(p_clbk_func)
{
    SetParentTraceAssociation(p_parent);

    XDEBUG_DEFINE_FUNC_INFO("net_layer_constructor");
    XDEBUG_TRACE1_3("socket_fd=%d , p_clbk_func=%x, p_user_data=%x",
		    socket_fd,
		    p_clbk_func,
		    p_user_data);
    

}

/*===========================================================================*/
NET_LAYER::~NET_LAYER()
{
    XDEBUG_DEFINE_FUNC_INFO("net_layer_destructor");
    XDEBUG_TRACE1_0("In");
}    

/*===========================================================================*/


/*===========================================================================*/
void NET_LAYER::Open()
{
    XDEBUG_DEFINE_FUNC_INFO("Open");
    NETWORK_REQUEST 	req;
    XDEBUG_TRACE1_0("In");

    memset(&req,0,sizeof(req));
    req.p_func = &NET_LAYER::HandleAsyncOpen;
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_OPEN);
}

/*===========================================================================*/
void NET_LAYER::Cancel()
{
    XDEBUG_DEFINE_FUNC_INFO("Cancel");
    NETWORK_REQUEST 	req;
    XDEBUG_TRACE1_0("In");
    XDEBUG_TRACE1_0("setting m_is_valid flag to false");
    m_is_valid = XFALSE;	
    memset(&req,0,sizeof(req));
    req.p_func = &NET_LAYER::HandleAsyncCancel;
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_CANCEL);
}

/*===========================================================================*/
void NET_LAYER::SetOpt(_in_ NET_SET_OPT_ENTRY  	*p_set_opt_list,
		       _in_ int 	 	 list_num_entries)
{
    XDEBUG_DEFINE_FUNC_INFO("SetOpt");
    NETWORK_REQUEST 	req;
    int i;
    XDEBUG_TRACE1_0("In");

    memset(&req,0,sizeof(req));
    XDEBUG_TRACE1_0("setting m_in_active_setOpt flag to true");
    m_in_active_setOpt = XTRUE;
    req.p_func = &NET_LAYER::HandleAsyncSetOpt;
    req.array_size = list_num_entries;

    /* copying the content of the given chunk list into the request */
    for (i=0;i<list_num_entries;i++)
    {
        req.set_opt_entries[i] = p_set_opt_list[i];
    }
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_SET_OPT);
}

/*===========================================================================*/
void NET_LAYER::Send(_in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("Send");
    NETWORK_REQUEST 	req;
    NETWORK_HEADER 	*p_first_header;
    XDEBUG_TRACE2_0("In");

    m_is_valid = XTRUE;     
    /* sanity check */
    MS_ASSERT((p_headers->Size() <= MAX_CONTAINER_SIZE) ||
	      (p_headers->Size() > 0));

    /* verify first header in the list is either response or request header */
    p_headers->Begin();
    p_first_header = p_headers->GetNext();
    MS_ASSERT(p_first_header != XNULL);
    MS_ASSERT((p_first_header->m_type == E_NETWORK_HEADER_RESPONSE) || 
	      (p_first_header->m_type == E_NETWORK_HEADER_REQUEST));


    memset(&req,0,sizeof(req));
    req.p_func = &NET_LAYER::HandleAsyncSendHeaders;
    req.p_net_headers = p_headers;
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_SEND_HEADERS);
}

/*===========================================================================*/
void NET_LAYER::Recv(_in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("Recv");
    NETWORK_REQUEST 	req;
    XDEBUG_TRACE1_0("In");

    m_is_valid = XTRUE;

    memset(&req,0,sizeof(req));
    req.p_func = &NET_LAYER::HandleAsyncRecvHeaders;
    req.p_net_headers = p_headers;
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_RECV_HEADERS);
}
/*===========================================================================*/
void NET_LAYER::Suspend(void)
{
    XDEBUG_DEFINE_FUNC_INFO("Suspend");
    NETWORK_REQUEST 	req;
    XDEBUG_TRACE1_0("In");
    memset(&req,0,sizeof(req));
    req.p_func = &NET_LAYER::HandleAsyncSuspend;
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_SUSPEND);
}
/*===========================================================================*/

/*===========================================================================*/
void NET_LAYER::SendAndRecv(_in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("SendAndRecv");
    NETWORK_REQUEST 	req;
    NETWORK_HEADER 	*p_first_header;
    XDEBUG_TRACE2_0("In");
    m_is_valid = XTRUE;     

    /* sanity check */
    MS_ASSERT((p_headers->Size() <= MAX_CONTAINER_SIZE) ||
	      (p_headers->Size() > 0));

    /* verify first header in the list is either response or request header */
    p_headers->Begin();
    p_first_header = p_headers->GetNext();
    MS_ASSERT(p_first_header != XNULL);
    MS_ASSERT((p_first_header->m_type == E_NETWORK_HEADER_RESPONSE) || 
	      (p_first_header->m_type == E_NETWORK_HEADER_REQUEST));

    memset(&req,0,sizeof(req));
    req.p_func = &NET_LAYER::HandleAsyncSendAndRecvHeaders;
    req.p_net_headers = p_headers;
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_SEND_RECV_HEADERS);
}

/*===========================================================================*/
void NET_LAYER::Send(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks)
{
    XDEBUG_DEFINE_FUNC_INFO("Send");
    NETWORK_REQUEST 	req;
    XDEBUG_TRACE2_0("In");
    m_is_valid = XTRUE;     

    /* sanity check */
    MS_ASSERT(p_net_chunks->Size() > 0);

    memset(&req,0,sizeof(req));
    req.p_func = &NET_LAYER::HandleAsyncSendData;
    req.p_net_chunks = p_net_chunks;
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_SEND_DATA);
}

/*===========================================================================*/
void NET_LAYER::Recv(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks)
{
    XDEBUG_DEFINE_FUNC_INFO("Recv");
    NETWORK_REQUEST 	req;
    XDEBUG_TRACE2_0("In");
    
    XDEBUG_TRACE1_0("setting m_is_valid flag to true");
    /* we set the m_is_valid flag here and in the recv Headers function as there are clients that are calling
       only to the recv Chunks, but not to the recv headers (specially clients that works with FLM) */
    m_is_valid = XTRUE;
    /* sanity check */
    MS_ASSERT(p_net_chunks->Size() > 0);

    memset(&req,0,sizeof(req));
    req.p_func = &NET_LAYER::HandleAsyncRecvData;
    req.p_net_chunks = p_net_chunks;
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_RECV_DATA);
}
/*===========================================================================*/
void NET_LAYER::SendHeadersAndChunks( _in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers,
				      _in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks)
{

    XDEBUG_DEFINE_FUNC_INFO("SendHeadersAndChunks");
    NETWORK_REQUEST 	req;
    XDEBUG_TRACE2_0("In");
    
    XDEBUG_TRACE1_0("setting m_is_valid flag to true");

    m_is_valid = XTRUE;
    /* sanity check */
    MS_ASSERT(p_net_chunks->Size() > 0);
 
    memset(&req,0,sizeof(req));
    req.p_func = &NET_LAYER::HandleAsyncSendHeadersAndData;
    req.p_net_chunks = p_net_chunks;
    req.p_net_headers = p_headers;
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_SEND_HEADERS_AND_DATA);
}


/*===========================================================================*/
void NET_LAYER::Close()
{
    XDEBUG_DEFINE_FUNC_INFO("Close");
    NETWORK_REQUEST 	req;
    XDEBUG_TRACE1_0("In");

    memset(&req,0,sizeof(req));
    req.p_func = &NET_LAYER::HandleAsyncClose;
    
    SwitchToNetworkThread(&req, E_NET_OP_TYPE_CLOSE);
}

/*===========================================================================*/
char* NET_LAYER::GetRequestUrlBuffer()
{
    XDEBUG_DEFINE_FUNC_INFO("GetRequestUrlBuffer");
    XDEBUG_TRACE1_0("In");
    XDEBUG_ASSERT_ZERO("GetRequestUrlBuffer is not implemented"); 
    return NULL ;   
}



/****************   Private helper function    ************/

MS_STATUS NET_LAYER::DoOpen() 
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpen");
    XDEBUG_ASSERT_ZERO("DoOpen should have not been called"); 
    return MS_STATUS_NOT_IMPLEMENTED;
}
	
MS_STATUS NET_LAYER::DoSetOpt(_in_ NET_SET_OPT_ENTRY  	*p_set_opt_list,
			      _in_ int 	         list_num_entries) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetOpt");
    XDEBUG_ASSERT_ZERO("DoSetOpt should have not been called"); 
    return MS_STATUS_NOT_IMPLEMENTED;
}
	
MS_STATUS NET_LAYER::DoSend(_in_ NET_CONTAINER<NETWORK_HEADER> *p_headers) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoSend");
    XDEBUG_ASSERT_ZERO("DoSend should have not been called"); 
    return MS_STATUS_NOT_IMPLEMENTED;
}
	
MS_STATUS NET_LAYER::DoRecv(_out_ NET_CONTAINER<NETWORK_HEADER>  	*p_headers) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");
    XDEBUG_ASSERT_ZERO("DoRecv should have not been called"); 
    return MS_STATUS_NOT_IMPLEMENTED;
}

MS_STATUS NET_LAYER::DoSuspend(void) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoSuspend");
    XDEBUG_ASSERT_ZERO("DoSuspend should have not been called"); 
    return MS_STATUS_NOT_IMPLEMENTED;
}


MS_STATUS NET_LAYER::DoSend(_in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
			    _out_ unsigned int 			*p_actual_bytes) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoSend");
    XDEBUG_ASSERT_ZERO("DoSend should have not been called"); 
    return MS_STATUS_NOT_IMPLEMENTED;

}

MS_STATUS NET_LAYER::DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK>  	*p_net_chunks,
			    _out_ unsigned int 			*p_actual_bytes,
			    _out_ XBOOL             		*p_is_eof) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");
    XDEBUG_ASSERT_ZERO("DoRecv should have not been called"); 
    return MS_STATUS_NOT_IMPLEMENTED;
}
	
MS_STATUS NET_LAYER::DoSendHeadersAndChunks( _in_ NET_CONTAINER<NETWORK_HEADER> *p_headers,
					     _in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
					     _out_ unsigned int 		*p_actual_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSendHeadersAndChunks");
    XDEBUG_ASSERT_ZERO("DoSendHeadersAndChunks should have not been called"); 
    return MS_STATUS_NOT_IMPLEMENTED;
}
MS_STATUS NET_LAYER::DoCancel() 
{
    XDEBUG_DEFINE_FUNC_INFO("DoCancel");
    XDEBUG_ASSERT_ZERO("DoCancel should have not been called"); 
    return MS_STATUS_NOT_IMPLEMENTED;}

MS_STATUS NET_LAYER::DoClose()
{
    XDEBUG_DEFINE_FUNC_INFO("DoClose");
    XDEBUG_ASSERT_ZERO("DoClose should have not been called"); 
    return MS_STATUS_NOT_IMPLEMENTED;
}
/*===========================================================================*/
void NET_LAYER::HandleAsyncOpen(_in_ NETWORK_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncOpen");
    NET_NFY_INFO 			 net_response;
    XDEBUG_TRACE1_0("In");

    net_response.tag	= E_NET_NFY_TYPE_OPEN_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */

    net_response.ms_status = DoOpen();
    
    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}

/*===========================================================================*/
void NET_LAYER::HandleAsyncSetOpt(_in_ NETWORK_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncSetOpt");
    NET_SET_OPT_ENTRY 	*p_set_opt_list = ((NETWORK_REQUEST*)p_req)->set_opt_entries;
    int 		 array_size 	= ((NETWORK_REQUEST*)p_req)->array_size;
    NET_NFY_INFO 	 net_response;

    XDEBUG_TRACE1_0("In");

    net_response.tag	= NET_LAYER::E_NET_NFY_TYPE_SET_OPT_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */

    net_response.ms_status = DoSetOpt(p_set_opt_list, array_size);
    
    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}

/*===========================================================================*/
void NET_LAYER::HandleAsyncSendHeaders(_in_ NETWORK_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncSendHeaders");
    NET_CONTAINER<NETWORK_HEADER> 	*p_headers   = ((NETWORK_REQUEST*)p_req)->p_net_headers;
    NET_NFY_INFO 			 net_response;
    XDEBUG_TRACE2_0("In");

    net_response.tag	= E_NET_NFY_TYPE_SEND_HEADERS_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */

    net_response.ms_status = DoSend(p_headers);
    
    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}

/*===========================================================================*/
void NET_LAYER::HandleAsyncRecvHeaders(_in_ NETWORK_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncRecvHeaders");
    NET_CONTAINER<NETWORK_HEADER> 	*p_headers   = ((NETWORK_REQUEST*)p_req)->p_net_headers;
    NET_NFY_INFO 			 net_response;
    XDEBUG_TRACE2_0("In");

    net_response.tag	= E_NET_NFY_TYPE_RECV_HEADERS_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */

    net_response.ms_status = DoRecv(p_headers);
    
    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}

/*===========================================================================*/
void NET_LAYER::HandleAsyncSuspend(_in_ NETWORK_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncSuspend");
    XDEBUG_TRACE2_0("In");

    /* Suspend will trigger a recv / send done notification. */
    DoSuspend(); 
}


/*===========================================================================*/
void NET_LAYER::HandleAsyncSendAndRecvHeaders(_in_ NETWORK_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncSendAndRecvHeaders");
    NET_CONTAINER<NETWORK_HEADER> 	*p_headers = ((NETWORK_REQUEST*)p_req)->p_net_headers;
    NET_NFY_INFO 			 net_response;
    XDEBUG_TRACE2_0("In");

    net_response.tag	= E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */

    net_response.ms_status = DoSend(p_headers);
    if (net_response.ms_status == MS_STATUS_OK)
    {
        /* If the DoSend succeeded, then continue and call DoRead*/
        net_response.ms_status = DoRecv(p_headers);
    }
    else
    {
        /* Otherwise, print warn and exit. Note that DoSend != MS_STATUS_OK
         * is not necessarily an error (i.e. MS_STATUS_OPERATION_CANCELED). Moreover,
         * errors from the network should be handled by upper layers rather than the net_layer.*/
        XDEBUG_WARN1_1("DoSend failed, status=%s. Skipping DoRecv",
		       MS_COMMON::StatusToString(net_response.ms_status));
    }
   
    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}

/*===========================================================================*/
void NET_LAYER::HandleAsyncRecvData(_in_ NETWORK_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncRecvData");
    NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks = ((NETWORK_REQUEST*)p_req)->p_net_chunks;
    NET_NFY_INFO 			 net_response;
    XDEBUG_TRACE2_0("In");

    net_response.tag	= E_NET_NFY_TYPE_RECV_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */

    net_response.ms_status = DoRecv(p_net_chunks,
				    &net_response.actual_size, 
				    &net_response.is_eof);
    
    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}

/*===========================================================================*/
void NET_LAYER::HandleAsyncSendHeadersAndData(_in_ NETWORK_REQUEST *p_req)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncSendHeadersAndData");

    NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks = ((NETWORK_REQUEST*)p_req)->p_net_chunks;
    NET_CONTAINER<NETWORK_HEADER> 	*p_headers   = ((NETWORK_REQUEST*)p_req)->p_net_headers;
    NET_NFY_INFO 	 		 net_response;
    XDEBUG_TRACE1_0("In");

    XDEBUG_TRACE1_1("num of chunks to send to net is %d",(int)p_net_chunks->Size());

    net_response.tag = E_NET_NFY_TYPE_SEND_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    
    net_response.ms_status = DoSendHeadersAndChunks(p_headers,
						    p_net_chunks,
						    &net_response.actual_size);
    
    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}
/*===========================================================================*/
void NET_LAYER::HandleAsyncSendData(_in_ NETWORK_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncSendData");
    NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks = ((NETWORK_REQUEST*)p_req)->p_net_chunks;
    NET_NFY_INFO 	 		 net_response;
    XDEBUG_TRACE2_0("In");

    net_response.tag = E_NET_NFY_TYPE_SEND_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */

    net_response.ms_status = DoSend(p_net_chunks,
				    &net_response.actual_size);
    
    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}

/*===========================================================================*/
void NET_LAYER::HandleAsyncCancel(_in_ NETWORK_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncCancel");
    NET_NFY_INFO 			 net_response;
    XDEBUG_TRACE2_0("In");

    net_response.tag	= E_NET_NFY_TYPE_CANCEL_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */

    net_response.ms_status = DoCancel();
    
    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}

/*===========================================================================*/
void NET_LAYER::HandleAsyncClose(_in_ NETWORK_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsyncClose");
    NET_NFY_INFO 			 net_response;
    XDEBUG_TRACE2_0("In");

    net_response.tag	= E_NET_NFY_TYPE_CLOSE_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */

    net_response.ms_status = DoClose();
    
    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}


void NET_LAYER::HandleAsynNotifyError(MS_STATUS ms_status) 
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAsynNotifyError");
    NET_NFY_INFO 			 net_response;
    XDEBUG_TRACE2_0("In");

    net_response.tag  =  E_NET_NFY_TYPE_ERROR;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */

    SwitchToEventMgrThreadAndNotifyOperationDone(&net_response);
}

/*===========================================================================*/
void NET_LAYER::SetSendRecvTimeout(int   timeout)
{
    XDEBUG_DEFINE_FUNC_INFO("set_send_recv_timout");
    XDEBUG_TRACE1_1("setting the send_recv timeout to %d",timeout);

    m_send_recv_timeout = timeout;
}

/*===========================================================================*/
void NET_LAYER::ResetCallbackFunc(_in_ NET_NFY_FUNC  p_clbk_func,
				  _in_ void          *p_user_data) 
{
    XDEBUG_DEFINE_FUNC_INFO("ResetCallbackFunc");
    XDEBUG_TRACE1_1("setting the callback function to 0x%x", p_clbk_func);

    m_p_nfy_func = p_clbk_func;
    m_p_user_data = p_user_data;
}

/*===========================================================================*/
void NET_LAYER::SwitchToNetworkThread(_in_ NETWORK_REQUEST *p_req, _in_ NET_LAYER_OP_TYPE op_type)
{
    XDEBUG_DEFINE_FUNC_INFO("SwitchToNetworkThread");
    XDEBUG_TRACE2_0("In");

    THREAD_POOL_SwitchToThread(NetThreadPoolCallback,
			       E_THREAD_POOL_TYPE_NETWORK,
			       this,
			       p_req,
			       sizeof(*p_req),
			       NetLayerOperationToString(op_type));
}

/*===========================================================================*/
void NET_LAYER::SwitchToEventMgrThreadAndNotifyOperationDone(_in_ NET_NFY_INFO *p_net_response)
{
    XDEBUG_DEFINE_FUNC_INFO("SwitchToEventMgrThreadAndNotifyOperationDone");
    XDEBUG_TRACE2_0("In");

    EVENTMGR::CallNfyFunc(NetEventMgrCallback, 
			  this, 
			  p_net_response, 
			  sizeof(*p_net_response));	
}

/*===========================================================================*/
void NET_LAYER::NetThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetThreadPoolCallback");
    NETWORK_REQUEST  	*p_req;
    NET_LAYER 		*p_net_layer;
    NET_ASYNC_HANDLE_FUNC 	 p_func;
    XDEBUG_TRACE2_0("IN");

    p_net_layer = (NET_LAYER*)nfy_data.nfy_requested_data.p_user_data;
    
    /* Sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.nfy_requested_data.arg_size ==
	      sizeof(NETWORK_REQUEST));

    p_req = (NETWORK_REQUEST*)nfy_data.nfy_requested_data.p_arg;
    p_func = p_req->p_func;

//     MS_ASSERT((p_req->type >= E_NET_REQUEST_TYPE_INVALID) &&
// 	      (p_req->type <= E_NET_REQUEST_TYPE_LAST));

    if (p_func)
    {
	((p_net_layer)->*(p_func))(p_req);
    }
    else
    {
	XDEBUG_WARN1_0("p_func is null...");
	MS_ASSERT_ZERO("p_func is null, how can I call it?");
    }
}

/*===========================================================================*/
void NET_LAYER::NetEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("NetEventMgrCallback");
    NET_NFY_INFO 	*p_req;
    NET_LAYER 		*p_net_layer;
    XDEBUG_TRACE2_0("IN");

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(NET_NFY_INFO));
    
    p_req  = (NET_NFY_INFO*)nfy_data.data.nfy_requested_data.p_arg;    
    /* this functoin is static (clbk)but needs this object, 
       so we're getting it in the user data*/ 
    p_net_layer = (NET_LAYER*)nfy_data.data.nfy_requested_data.p_user_data;
    MS_XERR_AB(p_net_layer != XNULL);
    if(p_req->tag == E_NET_NFY_TYPE_RECV_DONE)
    {
	XDEBUG_TRACE2_0("setting m_is_valid flag to false");
	p_net_layer->m_is_valid = XFALSE;
    }
    if(p_req->tag == E_NET_NFY_TYPE_SET_OPT_DONE)
    {
	XDEBUG_TRACE2_0("setting m_in_active_setOpt flag to false");
	p_net_layer->m_in_active_setOpt = XFALSE;
    }
    MS_ASSERT((p_req->tag >= E_NET_NFY_TYPE_INVALID) &&
	      (p_req->tag <= E_NET_NFY_TYPE_LAST));
	
    MS_ASSERT((p_req->tag != E_NET_NFY_TYPE_INVALID) &&
	      (p_req->tag != E_NET_NFY_TYPE_LAST));
 
    /* calling the client callback to report the action result status */
    p_net_layer->NotifyOperationDone(p_req);
XDEBUG_EXIT_POINT:
    return;
}

/*===========================================================================*/
void NET_LAYER::NotifyOperationDone(_in_ NET_NFY_INFO 	*p_net_response)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyOperationDone");

    /* call the client cb */
    XDEBUG_TRACE2_0("Notify operation done");
    m_p_nfy_func(p_net_response);	
}


/*===========================================================================*/
const char* NET_LAYER::NetLayerOperationToString(_in_ NET_LAYER_OP_TYPE op)
{
    XDEBUG_DEFINE_FUNC_INFO("NetLayerOperationToString");

    switch (op)
    {
	case E_NET_OP_TYPE_INVALID:
	    return "E_NET_OP_TYPE_INVALID";
	case E_NET_OP_TYPE_OPEN:
	    return "E_NET_OP_TYPE_OPEN";
	case E_NET_OP_TYPE_RECV_HEADERS:
	    return "E_NET_OP_TYPE_RECV_HEADERS";
	case E_NET_OP_TYPE_SEND_HEADERS:
	    return "E_NET_OP_TYPE_SEND_HEADERS";
	case E_NET_OP_TYPE_SEND_RECV_HEADERS:
	    return "E_NET_OP_TYPE_SEND_RECV_HEADERS";
	case E_NET_OP_TYPE_RECV_DATA:
	    return "E_NET_OP_TYPE_RECV_DATA";
	case E_NET_OP_TYPE_SEND_DATA:
	    return "E_NET_OP_TYPE_SEND_DATA";
	case E_NET_OP_TYPE_SEND_HEADERS_AND_DATA:
	    return "E_NET_OP_TYPE_SEND_HEADERS_AND_DATA";
	case E_NET_OP_TYPE_SET_OPT:
	    return "E_NET_OP_TYPE_SET_OPT";
	case E_NET_OP_TYPE_CANCEL:
	    return "E_NET_OP_TYPE_CANCEL";
	case E_NET_OP_TYPE_CLOSE:
	    return "E_NET_OP_TYPE_CLOSE";
	case E_NET_OP_TYPE_SUSPEND:
	    return "E_NET_OP_TYPE_SUSPEND";
	case E_NET_OP_TYPE_LAST:
	    return "E_NET_OP_TYPE_LAST";
    }

    MS_ASSERT_ZERO("-MS_NET_LAYER- Invalid OPERATION_TYPE");
    return "Unknown operation type";
}

