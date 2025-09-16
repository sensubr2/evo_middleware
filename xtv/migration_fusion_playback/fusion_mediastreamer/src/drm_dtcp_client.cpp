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
  VSS last change:    $Author: iharush    $Date: 26/12/2013    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

extern "C" {
/* project include files */
#include "ms_xdebug.h"

} // extern "C"

/* #include "ms_utils.hpp" */
/* #include "ms_common.hpp" */

#include "drm_dtcp_client.hpp"
#include "ms_utils.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DRM_DTCP_CLIENT_FILE_ID, "DRM_DTCP_CLIENT");

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Globals loaded from config manager
\*****************************************************************************/


/*****************************************************************************\
  \Public Methods
\*****************************************************************************/

/*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
/*===========================================================================*/
DRM_DTCP_CLIENT::DRM_DTCP_CLIENT(_in_ TRACE_ASSOCIATION *p_parent) : 
    DRM_VGC_CLIENT(p_parent)
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_DTCP_CLIENT_Construct");
    XDEBUG_TRACE1_0("In");

    m_dtcp_header_info.is_valid = false;
}

/*===========================================================================*/
DRM_DTCP_CLIENT::~DRM_DTCP_CLIENT()
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_DTCP_CLIENT_destructur");
    
    XDEBUG_TRACE1_0("In");

}



/*===========================================================================*/
void DRM_DTCP_CLIENT::HandleGetDrmInfoByType(_in_ uint32_t drm_info_bitmask, 
					    _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetDrmInfoByType");

    VGC_DRM_STATUS      drm_status = VGC_DRM_STATUS_OK;
    MS_DRM_STATUS 	ms_drm_status;
    DRM_RESPONSE 	drm_response;

    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);
	       
    /* at least one info request should be marked as needed */
    MS_ASSERT(drm_info_bitmask != 0);
    
    if(drm_info_bitmask & E_DRM_INFO_TYPE_DTCP_HEADER)
    {
	drm_status = GetDTCPHeaderInfo();
	if(drm_status == VGC_DRM_STATUS_OK)
	{
	    memcpy(p_drm_info_buffers->p_dtcp_header_buf,
		   m_dtcp_header_info.dtcp_header_buf,
		   m_dtcp_header_info.dtcp_header_len);
	    p_drm_info_buffers->dtcp_header_buf_size = m_dtcp_header_info.dtcp_header_len;
	}
	else
	{
	    XDEBUG_WARN1_0("failed to get dtcp header");
	}
	
	ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
	drm_response.ms_drm_status = ms_drm_status;	    
	
	MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
	
	XDEBUG_TRACE1_1("dtcp_header_buf_size = %d",
			p_drm_info_buffers->dtcp_header_buf_size);
	
    }
    else
    {
	MS_ASSERT_ZERO("This function should be called only for E_DRM_INFO_TYPE_DTCP_HEADER");
    }
            
XDEBUG_EXIT_POINT:	
    drm_response.op_info.type = E_DRM_OPERATION_GET_DRM_INFO;
    SwitchToEventMgrThread(&drm_response);
}


/*===========================================================================*/
void DRM_DTCP_CLIENT::HandleSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
					      _in_ DRM_CHUNK_POLARITY polarity,
					      _in_ bool dtcp_flag)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetChunkProperties");

    VGC_DRM_STATUS      		drm_status = VGC_DRM_STATUS_OK;
    MS_DRM_STATUS 			ms_drm_status;
    DRM_RESPONSE 			drm_response;
    VGC_DRM_CONTENT_CHUNKS_PARAMS 	params;
    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);

    memset(&params,0,sizeof(VGC_DRM_CONTENT_CHUNKS_PARAMS));

    if(dtcp_flag)
    {	
	params.valid_mask = VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_DTCP_FLAGS;
	params.dtcp_flags = VGC_DRM_CONTENT_DTCP_FLAG_NEW_HTTP_GET;
	drm_status = VGC_DRM_CONTENT_SetChunksProperties(m_drm_handle, &params);
    }
    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    
    drm_response.ms_drm_status = ms_drm_status;
    drm_response.op_info.type = E_DRM_OPERATION_SET_CHUNK_PROPERTIES;
    SwitchToEventMgrThread(&drm_response);        
}

/*===========================================================================*/
 VGC_DRM_STATUS DRM_DTCP_CLIENT::DRMOperationNotifyCb(
     _in_ VGC_DRM_HANDLE 	obj_handle, 
     _in_ uint32_t 		operation_id,
     _in_ uint32_t 		op_status, 
     _in_ uint32_t 		cookie,
     _in_ uint32_t              dest_length,
     _in_ uint8_t*              next_iv)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRMOperationNotifyCb");
    DRM_DTCP_CLIENT 	*p_dtcp_drm = NULL;
    VGC_DRM_STATUS 	 drm_status = VGC_DRM_STATUS_OK;
    MS_DRM_STATUS 	 ms_drm_status;
    DRM_RESPONSE 	 drm_response;
    XDEBUG_TRACE1_0("In");

    if(operation_id != VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK)
    {
	DRM_VGC_CLIENT::DRMOperationNotifyCb(obj_handle,
					     operation_id,
					     op_status,
					     cookie,
					     dest_length,
					     next_iv);
    }
    else
    {
   
	drm_status = VGC_DRM_GetObjectClientData(obj_handle, (void**)&p_dtcp_drm);
	
	ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
	MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
	XDEBUG_TRACE1_1("get user_client_data = %x", p_dtcp_drm);
	
	drm_response.op_info.u.chunk_processed_info.p_iv = NULL;	
	drm_response.op_info.type = E_DRM_OPERATION_PROCESS_CHUNK;	
	drm_response.op_info.u.chunk_processed_info.chunk_size = dest_length;

    /* If we need to msync the response from the process chunk call, lets do it here */
    if (p_dtcp_drm->m_msync_after_process)
    {
        MSUTILS::FlushAllPagesContainingGivenBuffer(p_dtcp_drm->m_p_flush_buffer_address, dest_length);
    }

	/* convert status to MS status*/
	switch(op_status)
	{
	    case VGC_DRM_CONTENT_OPERATION_STATUS_OK:
		/* modify the return status so the filter will query the dtcp header */
		ms_drm_status = MS_DRM_STATUS_OK_NEW_INDEX;
		XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_OK");
		break;
	    case VGC_DRM_CONTENT_OPERATION_STATUS_OK_NEW_INFO:		
		p_dtcp_drm->GetDTCPHeaderInfo();
		ms_drm_status = MS_DRM_STATUS_OK_NEW_INDEX;
		XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_OK_NEW_INFO");
		break;
	    case VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR:
		ms_drm_status = MS_DRM_STATUS_AUTH_ERROR;
		XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR");
		break;
	    case VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR_NEW_INFO:
		ms_drm_status = MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX;
		XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR_NEW_INDEX");
		break;
	    case VGC_DRM_CONTENT_OPERATION_STATUS_DEVICE_ERROR:
	    case VGC_DRM_CONTENT_OPERATION_STATUS_DEVICE_ERROR_NEW_INFO:
		XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_DEVICE_ERROR");
		ms_drm_status = MS_DRM_STATUS_HW_ERROR;
		break;
	    case VGC_DRM_CONTENT_OPERATION_STATUS_FAILED:
	    case VGC_DRM_CONTENT_OPERATION_STATUS_FAILED_NEW_INFO:
		ms_drm_status = MS_DRM_STATUS_ERROR;
		XDEBUG_WARN1_0("DRM operation failed");
		break;
	    default:
		ms_drm_status = MS_DRM_STATUS_ERROR;
		MS_ASSERT_ZERO("unexpected operation status");
		break;
	}
	
	XDEBUG_TRACE2_0("VGC_DRM_CONTENT_OPERATION_STATUS_OK");
	
	drm_response.ms_drm_status = ms_drm_status;
	/* switch back to event mgr in order to call cb to filter */
	p_dtcp_drm->SwitchToEventMgrThread(&drm_response);
    }   
    
XDEBUG_EXIT_POINT:
    return drm_status;
}


/*===========================================================================*/
VGC_DRM_STATUS DRM_DTCP_CLIENT::DoSetOperationNotify(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetOperationNotify");
    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);
    return VGC_DRM_CONTENT_SetOperationNotify(m_drm_handle, DRMOperationNotifyCb);
}

/*===========================================================================*/
VGC_DRM_STATUS DRM_DTCP_CLIENT::GetDTCPHeaderInfo()
{
    XDEBUG_DEFINE_FUNC_INFO("GetDTCPHeaderInfo");
    VGC_DRM_STATUS       drm_status = VGC_DRM_STATUS_OK;
    m_dtcp_header_info.is_valid = false;
    m_dtcp_header_info.dtcp_header_len = DRM_CLIENT_DTCP_HEADER_LEN;
    drm_status = VGC_DRM_CONTENT_GetDtcpPcpHeader (m_drm_handle, 
						   (uint8_t *)m_dtcp_header_info.dtcp_header_buf, 
						   &m_dtcp_header_info.dtcp_header_len);

    if(drm_status == VGC_DRM_STATUS_OK)
    {
	m_dtcp_header_info.is_valid = true;
	XDEBUG_TRACE1_1("Got new DTCP header from VGDRM . length=%d header buffer:",m_dtcp_header_info.dtcp_header_len);
    }  
    else
    {
	MS_ASSERT_ZERO("faild on call VGC_DRM_CONTENT_GetDtcpPcpHeader");
    }      
    return drm_status;
}

/*===========================================================================*/
void DRM_DTCP_CLIENT::DoGetDrmInfoByType(_in_ uint32_t 		 drm_info_bitmask, 
					 _in_ DRM_INFO_BUFFERS  	*p_drm_info_buffers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoGetDrmInfoByType");
    OPERATION_INFO 	op_info;
    DRM_REQUEST req;

    XDEBUG_TRACE1_1("hMC=0x%x In", m_xcon);

    if(m_dtcp_header_info.is_valid)
    {
	XDEBUG_TRACE1_2("hMC=0x%x return the cached DTCP header length=%d", m_xcon,m_dtcp_header_info.dtcp_header_len);	
	memcpy(p_drm_info_buffers->p_dtcp_header_buf,
	       m_dtcp_header_info.dtcp_header_buf,
	       m_dtcp_header_info.dtcp_header_len);
	p_drm_info_buffers->dtcp_header_buf_size = m_dtcp_header_info.dtcp_header_len;

	/* directly call the callback function without switching to DrmWorkerThread */
	op_info.type = E_DRM_OPERATION_GET_DRM_INFO;
	NotifyOperationDone(MS_DRM_STATUS_OK,
			    op_info);
	
    }
    else
    {
	XDEBUG_TRACE1_0("Query new DTCP header.");	
	req.type 				 = E_REQ_TYPE_GET_DRM_INFO;
	req.u.get_info_params.drm_info_bitmask   = drm_info_bitmask;
	req.u.get_info_params.p_drm_info_buffers = p_drm_info_buffers;

	SwitchToDrmWorkerThread(&req);
    }
}

/*===========================================================================*/
void DRM_DTCP_CLIENT::HandleProcessChunk(
    _in_ char *p_src,
    _in_ char *p_intermediate,
    _in_ char *p_dest,
    _in_ unsigned int num_bytes,
    _in_ FLUSH_INFO  *p_flush_info,
    _in_ uint8_t *iv,
    _in_ unsigned int garbage_before,
    _in_ unsigned int garbage_after)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleProccessChunk");
    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);
    VGC_DRM_STATUS      drm_status;
    MS_DRM_STATUS       ms_drm_status = MS_DRM_STATUS_OK;
    
    /* set garbage to null packtes */ 
    MSUTILS::PadBufferWithNullPackets(p_src, MPEG_PACKET_SIZE, garbage_before, false);  
    MSUTILS::PadBufferWithNullPackets(p_src + (num_bytes - garbage_after), MPEG_PACKET_SIZE, garbage_after, false);
    
    if (p_flush_info->should_flush == true)
    {
        m_msync_after_process = true;
        m_p_flush_buffer_address = p_dest;
        MSUTILS::FlushAllPagesContainingGivenBuffer(p_flush_info->p_buffer_address, p_flush_info->length);
    }
    else
    {
        m_msync_after_process = false;
    }

    drm_status = VGC_DRM_CONTENT_ProcessChunk(m_drm_handle, 
					      (const uint8_t*)p_src,
					      (uint8_t*)p_intermediate,
					      (uint8_t*)p_dest,
					      num_bytes,
					      0,
					      iv);
    
    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    MS_ASSERT(ms_drm_status == MS_DRM_STATUS_OK);    
}

