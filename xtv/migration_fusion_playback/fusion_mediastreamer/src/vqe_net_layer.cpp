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

/** @addtogroup vqe_net_layer vqe_net_layer
 * @{
 */
/**
 * 
 * @file   vqe_net_layer.cpp
 * @author Nir Magenheim  Itay Harush  Uri Faynberg
 * @date   Mon May 23 10:56:21 2011
 * 
 * @brief  
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/


/* project include files */		
extern "C"{				    
#include "ms_xdebug.h"
#include "vqe.h"
}

#include "vqe_net_layer.hpp"


using namespace MSCPP;
/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
#define UDP_QUNATUM_SIZE_IN_BYTES 1316 
#define MAX_PORT_NUM 65535 
#define MAX_ADDRESS_LEN 1024


/** @} end addtogroup udp_network_reader
 */

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_VQE_NET_LAYER_FILE_ID, "VQE_NET_LAYER");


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
void VQE_NET_LAYER::Send(_in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("Send");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE2_0("IN");

    /* Perform open syncrous */
    net_response.tag	= E_NET_NFY_TYPE_SEND_HEADERS_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= MS_STATUS_OK;

    NotifyOperationDone(&net_response);
}

/*===========================================================================*/
void VQE_NET_LAYER::Recv(_out_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("Recv");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE2_0("IN");

    net_response.tag	= E_NET_NFY_TYPE_RECV_HEADERS_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= MS_STATUS_OK;

    NotifyOperationDone(&net_response);
}

/*===========================================================================*/
void VQE_NET_LAYER::SendAndRecv(_in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("SendAndRecv");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE2_0("IN");

    net_response.tag	= E_NET_NFY_TYPE_SEND_RECV_HEADERS_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= MS_STATUS_OK;

    NotifyOperationDone(&net_response);
}

/*===========================================================================*/
void VQE_NET_LAYER::Send(_out_ NET_CONTAINER<NETWORK_CHUNK> 	*p_headers)
{
    XDEBUG_DEFINE_FUNC_INFO("Send");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE2_0("IN");

    /* Perform open syncrous */
    net_response.tag	= E_NET_NFY_TYPE_SEND_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= MS_STATUS_NOT_IMPLEMENTED;

    NotifyOperationDone(&net_response);
}





/*===========================================================================*/
MS_STATUS VQE_NET_LAYER::DoOpen()
{
    XDEBUG_DEFINE_FUNC_INFO("DoOpen");
    MS_STATUS  	ms_status = MS_STATUS_NETWORK_ERROR;

    char address[MAX_ADDRESS_LEN];
    VQEC_INFO vqec_info;
   
    XDEBUG_TRACE1_0("-VQE_NET_LAYER- In");

    sprintf(address,"rtp://%s:%d",m_ipv6_ip.ip,m_port_int);

    VQE_MODULE_STATUS vqe_status = VQEC_Bind(m_tuner_id, address);
    XERR_GO(VQE_MODULE_STATUS_OK == vqe_status);

    vqe_status = VQEC_GetInfo(m_tuner_id, VQEC_INFO_TYPE_IS_RCC_ENABLED, &vqec_info);
    XERR_GO(VQE_MODULE_STATUS_OK == vqe_status);
    m_rcc_settings.is_rcc_enabled = vqec_info.u.is_rcc_enabled;

    vqe_status = VQEC_GetInfo(m_tuner_id, VQEC_INFO_TYPE_IS_FASTFILL_ENABLED, &vqec_info);
    XERR_GO(VQE_MODULE_STATUS_OK == vqe_status);
    m_rcc_settings.is_fastfill_enabled = vqec_info.u.is_fastfill_enabled;

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE2_0("-VQE_NET_LAYER- Out");
    return ms_status;
}


/*===========================================================================*/
MS_STATUS VQE_NET_LAYER::DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK>  *p_net_chunks,
				_out_ unsigned int 		   *p_actual_bytes,
				_out_ XBOOL             	   *p_is_eof) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoRecv");
    
    MS_STATUS      ms_status = MS_STATUS_NETWORK_ERROR;
    NETWORK_CHUNK *p_current_chunk;
    VQE_MODULE_STATUS        vqe_status = VQE_MODULE_STATUS_OK;

    XDEBUG_TRACE2_0("-VQE_NET_LAYER- In");
    
    *p_actual_bytes = 0;
    *p_is_eof = XFALSE;

    MS_ASSERT(p_net_chunks != NULL);

    p_current_chunk = p_net_chunks->GetNext();
	

    MS_ASSERT(p_current_chunk != NULL);

    vqe_status = VQEC_Recv(m_tuner_id,
			   p_current_chunk->m_p_buff,
			   p_current_chunk->m_buff_length,
			   m_send_recv_timeout,
			   p_actual_bytes);
    

    XERR_GO(VQE_MODULE_STATUS_OK == vqe_status);

    XDEBUG_TRACE1_2("-VQE_NET_LAYER- After VQEC_Recv, m_tuner_id=%d p_actual_bytes=%d", m_tuner_id, *p_actual_bytes);

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE2_0("-VQE_NET_LAYER- Out");
    return ms_status;
}


/*===========================================================================*/
MS_STATUS VQE_NET_LAYER::DoClose()
{
    XDEBUG_DEFINE_FUNC_INFO("DoClose");
    MS_STATUS  	ms_status = MS_STATUS_NETWORK_ERROR;

    XDEBUG_TRACE2_0("-VQE_NET_LAYER- In");

    VQE_MODULE_STATUS vqe_status = VQEC_Unbind(m_tuner_id);
    XERR_GO(VQE_MODULE_STATUS_OK == vqe_status);

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:
    XDEBUG_TRACE2_0("-VQE_NET_LAYER- Out");
    return ms_status;
}

/*===========================================================================*/
MS_STATUS VQE_NET_LAYER::DoSetOpt(_in_  NET_SET_OPT_ENTRY  *p_set_opt_list,
				  _in_  int 		list_num_entries)
{
    return MS_STATUS_OK;
}

/*===========================================================================*/
MS_STATUS VQE_NET_LAYER::GetOpt(_in_  NET_GET_OPT_TYPE   type,
				_out_ NET_GET_OPT_ENTRY *p_get_opt)
{
    XDEBUG_DEFINE_FUNC_INFO("GetOpt");

    switch(type)
    {
	case E_NET_GET_OPT_TYPE_INVALID:
	case E_NET_GET_OPT_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid type for set opt");
	    break;
	    
	case E_NET_GET_OPT_TYPE_RCC_SETTINGS:
	    p_get_opt->u.rcc_settings = m_rcc_settings;
	    break;
    }

    return MS_STATUS_OK;
}


/*===========================================================================*/

MS_STATUS VQE_NET_LAYER::DoCancel()
{
    return MS_STATUS_OK;
}


/*===========================================================================*/
void VQE_NET_LAYER::Cancel(void)
{   
    XDEBUG_DEFINE_FUNC_INFO("Cancel");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE2_0("In");

    net_response.tag	= E_NET_NFY_TYPE_CANCEL_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	=  DoCancel();

    NotifyOperationDone(&net_response);
    return;
}

/*===========================================================================*/
void VQE_NET_LAYER::Close()
{
    XDEBUG_DEFINE_FUNC_INFO("Close");
    NET_NFY_INFO net_response;
    XDEBUG_TRACE2_0("IN");

    net_response.tag	= E_NET_NFY_TYPE_CLOSE_DONE;
    net_response.p_user_data = m_p_user_data;	/* user data of the client */
    net_response.ms_status  	= DoClose();

    NotifyOperationDone(&net_response);
}
/*===========================================================================*/
VQE_NET_LAYER::VQE_NET_LAYER(_in_ const IP_ADDRESS_INFO       *address,
			     _in_ uint32_t                     bind_port,			
			     _in_ XULONG                 tuner_id,
			     _in_ NET_NFY_FUNC   	 p_clbk_func,
			     _in_ void              	*p_user_data,
			     _in_ TRACE_ASSOCIATION     *p_parent)
    :NET_LAYER (-1, p_clbk_func,p_user_data,p_parent)
    ,m_tuner_id(tuner_id)
    ,m_port_int(bind_port)
{
    XDEBUG_DEFINE_FUNC_INFO("VQE_NET_LAYER::VQE_NET_LAYER");

    memset(&m_ipv6_ip, 0, sizeof(IP_ADDRESS_INFO));
    memset(&m_rcc_settings, 0, sizeof(m_rcc_settings));

    if(address != NULL)
    {
        memcpy(&m_ipv6_ip,
	       address,
               sizeof(IP_ADDRESS_INFO));
    }

    MS_ASSERT(m_port_int <= MAX_PORT_NUM);

    XDEBUG_TRACE1_5("m_ipv6_ip.ip=%s, m_tuner_id=%d, m_port_int=%d, p_clbk_func=%x, p_user_data=%x",
                    m_ipv6_ip.ip,                    
		    m_tuner_id,
                    m_port_int,
                    p_clbk_func,
                    p_user_data);

}

/*===========================================================================*/
void VQE_NET_LAYER::SwitchToNetworkThread(_in_ NETWORK_REQUEST *p_req, _in_ NET_LAYER_OP_TYPE op_type)
{
    XDEBUG_DEFINE_FUNC_INFO("SwitchToNetworkThread");
    XDEBUG_TRACE2_0("In");

    THREAD_POOL_SwitchToThread(NetThreadPoolCallback,
			       E_THREAD_POOL_TYPE_VQEC,
			       this,
			       p_req,
			       sizeof(*p_req),
			       NetLayerOperationToString(op_type));
}



/*===========================================================================*/
inline int  VQE_NET_LAYER::GetQuantumSize()
{
    return UDP_QUNATUM_SIZE_IN_BYTES;
}
/*===========================================================================*/
/*===========================================================================*/
VQE_NET_LAYER::~VQE_NET_LAYER()
{
}


