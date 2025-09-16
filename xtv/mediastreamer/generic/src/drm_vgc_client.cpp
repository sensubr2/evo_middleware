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
  VSS last change:    $Author: akatz    $Date: 1/4/2012    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

extern "C" {
/* project include files */
#include "ms_xdebug.h"

} // extern "C"

#include "ms_utils.hpp"
#include "ms_common.hpp"
#include "drm_vgc_client.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DRM_VGC_CLIENT_FILE_ID, "DRM_VGC_CLIENT");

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
MS_STATUS DRM_VGC_CLIENT::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    VGC_DRM_STATUS	drm_status;
    MS_DRM_STATUS	ms_drm_status = MS_DRM_STATUS_OK;

    XDEBUG_TRACE1_0("In");

    drm_status = VGC_DRM_CONTENT_Init();

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);

    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	MS_ASSERT_ZERO("Failed to init VGC_DRM");
	XERR_RAISE(ms_drm_status, MS_DRM_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ConvertMsDrmStatusToMsStatus(ms_drm_status);
}

/*===========================================================================*/
void DRM_VGC_CLIENT::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");
    VGC_DRM_STATUS  drm_status;
    MS_DRM_STATUS ms_drm_status = MS_DRM_STATUS_OK;

    drm_status = VGC_DRM_CONTENT_Term();

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);

    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	MS_ASSERT_ZERO("Failed to terminate VGC_DRM");
    }
}

/*===========================================================================*/
DRM_VGC_CLIENT::DRM_VGC_CLIENT(_in_ TRACE_ASSOCIATION *p_parent) :
    DRM_CLIENT(p_parent),
    m_drm_handle(VGC_DRM_INVALID_OBJECT_HANDLE)
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_VGC_CLIENT_Construct");

    XDEBUG_TRACE1_0("In");

}

/*===========================================================================*/
DRM_VGC_CLIENT::~DRM_VGC_CLIENT()
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_VGC_CLIENT_destructur");

    XDEBUG_TRACE1_0("In");

}

/*===========================================================================*/
void DRM_VGC_CLIENT::DoConfigure(DRM_IDENTIFIER	drm_id,
				 const char *	src_dev_name,
				 uint32_t	src_base_offset,
				 const char *	dest_dev_name,
				 uint32_t	dest_base_offset,
				 DRM_SESSION_MODE	drm_session_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("DoConfigure");
    DRM_REQUEST req;
    XDEBUG_TRACE1_0("In");
    req.type = E_REQ_TYPE_CONFIGURE;
    /* we trust the caller that drm_id isn't on stack, and will be held by the caller
       so we do here shallow copy of the pointer and not the real data. */
    req.u.configure_params.drm_identifier = drm_id;
    req.u.configure_params.drm_session_mode = drm_session_mode;

    SwitchToDrmWorkerThread(&req);
}


/*===========================================================================*/
void DRM_VGC_CLIENT::DoProcessChunk(_in_ char *p_src,
				  _in_ char *p_intermediate,
				  _in_ char *p_dest,
				  _in_ unsigned int num_bytes,
				  _in_ FLUSH_INFO   *p_flush_info,
				  _in_ uint8_t *iv)
{
    XDEBUG_DEFINE_FUNC_INFO("DoProcessChunk");
    DRM_REQUEST req;
    XDEBUG_TRACE1_1("hMC=0x%x In", m_xcon);

    req.type = E_REQ_TYPE_PROCESS_CHUNK;
    req.u.process_chunk_params.p_src = p_src;
    req.u.process_chunk_params.p_intermediate = p_intermediate;
    req.u.process_chunk_params.p_dest = p_dest;
    req.u.process_chunk_params.num_bytes = num_bytes;
    req.u.process_chunk_params.flush_info = *p_flush_info;
    req.u.process_chunk_params.iv = iv;
    SwitchToDrmWorkerThread(&req);
}
/*===========================================================================*/
void DRM_VGC_CLIENT::DoProcessChunk(
	_in_ unsigned char *p_buffer_source,
	_in_ char *p_intermediate,
	_in_ unsigned char *p_dest,
	_in_ unsigned int data_length,
	_in_ char		   **p_drm_string_array,
	_in_ int 		   *p_length_arry,
	_in_ int 		   drm_string_count,
	_in_ char*          p_key_uri,
	_in_ int           key_uri_len, 
	_in_ int    streamId,
	_in_ FLUSH_INFO   *p_flush_info,
	_in_ uint32_t part_of_chunk_bitmask,
	_in_ char *iv,
	_in_ int 		   iv_len) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoProcessChunk");
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_PROCESS_CHUNK;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
			op_info);


}		
/*===========================================================================*/
void DRM_VGC_CLIENT::DoConfigure(
    DRM_HARDENING_SERVICE hardening_service,
    DeviceInstance src_device_instance,
	DeviceInstance dest_device_instance)

{
    XDEBUG_DEFINE_FUNC_INFO("DoConfigure");
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_CONFIGURE;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
			op_info);
}

/*===========================================================================*/
void DRM_VGC_CLIENT::DoCancelProcessChunk()
{
    XDEBUG_DEFINE_FUNC_INFO("DoCancelProcessChunk");
    DRM_REQUEST req;
    XDEBUG_TRACE1_1("hMC=0x%x In", m_xcon);

    req.type = E_REQ_TYPE_CANCEL_PROCESS_CHUNK;
    SwitchToDrmWorkerThread(&req);
}

/*===========================================================================*/
void DRM_VGC_CLIENT::DoSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
					_in_ DRM_CHUNK_POLARITY polarity)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetChunkProperties");
    DRM_REQUEST req;
    XDEBUG_TRACE1_1("hMC=0x%x In", m_xcon);

    req.type = E_REQ_TYPE_SET_CHUNK_PROPERTIES;
    req.u.set_chunk_properties.part_of_chunk_bitmask = part_of_chunk_bitmask;
    req.u.set_chunk_properties.polarity = polarity;
    SwitchToDrmWorkerThread(&req);
}


 void DRM_VGC_CLIENT::DoSetLicenseInfoInfoByType(_in_ char **p_drm_string_array,
			   _in_ int  *p_length_arry,
			   _in_ int   drm_string_count)
{
	XDEBUG_DEFINE_FUNC_INFO("DoSetLicenseInfoInfoByType");
    DRM_REQUEST req;
    XDEBUG_TRACE1_1("hMC=0x%x In", m_xcon);

    req.type = E_REQ_TYPE_SET_LICENSEINFO_BYTYPE;
    req.u.set_license_info_by_type.p_drm_string_array = p_drm_string_array;
    req.u.set_license_info_by_type.p_length_arry = p_length_arry;
    req.u.set_license_info_by_type.drm_string_count = drm_string_count;
    SwitchToDrmWorkerThread(&req);


}

/*===========================================================================*/
void DRM_VGC_CLIENT::DoUnconfigure(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DoUnconfigure");
    DRM_REQUEST req;
    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);

    req.type = E_REQ_TYPE_UNCONFIGURE;

    SwitchToDrmWorkerThread(&req);
}

/*===========================================================================*/
void DRM_VGC_CLIENT::DoSetBuffers(    _in_ char * srcAddress,
				    _in_ uint32_t srcSize,
				    _in_ DeviceInstance src_device_instance,
				    _in_ char * destAddress,
				    _in_ uint32_t destSize,
				    _in_ DeviceInstance dest_device_instance)
{
    DRM_REQUEST req;
    req.type = E_REQ_TYPE_SET_BUFFERS;
    req.u.set_buffer_params.src_device_instance =
	src_device_instance;
    req.u.set_buffer_params.dest_device_instance =
	dest_device_instance;
    SwitchToDrmWorkerThread(&req);
}

/*===========================================================================*/
void DRM_VGC_CLIENT::DoGetDrmInfoByType(_in_ uint32_t		 drm_info_bitmask,
					_in_ DRM_INFO_BUFFERS	*p_drm_info_buffers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoGetDrmInfoByType");

    DRM_REQUEST req;

    XDEBUG_TRACE1_1("hMC=0x%x In", m_xcon);

    req.type				     = E_REQ_TYPE_GET_DRM_INFO;
    req.u.get_info_params.drm_info_bitmask  = drm_info_bitmask;
    req.u.get_info_params.p_drm_info_buffers = p_drm_info_buffers;

    SwitchToDrmWorkerThread(&req);
}

/*===========================================================================*/
void DRM_VGC_CLIENT::DoSetSublicenseIndex(_in_ uint8_t* sub_license_buffer,
					_in_ unsigned int sub_license_size)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetSublicenseIndex");
    DRM_REQUEST req;
    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);

    req.type = E_REQ_TYPE_SET_SUB_LICENSE;
    req.u.sub_license_params.sub_license_buffer = sub_license_buffer;
    req.u.sub_license_params.sub_license_size = sub_license_size;
    SwitchToDrmWorkerThread(&req);
}

/*===========================================================================*/
void DRM_VGC_CLIENT::SwitchToDrmWorkerThread(_in_ DRM_REQUEST *p_req)
{
    XDEBUG_DEFINE_FUNC_INFO("SwitchToDrmWorkerThread");
    XDEBUG_TRACE2_1("hMC=0x%x In",m_xcon);

    THREAD_POOL_SwitchToThread(DrmThreadPoolCallback,
			       E_THREAD_POOL_TYPE_DRM_WT,
			       this,
			       p_req,
			       sizeof(*p_req),
			       DrmRequestToString(p_req->type));
}

/*===========================================================================*/
void DRM_VGC_CLIENT::SwitchToEventMgrThread(_in_ DRM_RESPONSE *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO("SwitchToEventMgrThread");
    XDEBUG_TRACE2_0("In");

    EVENTMGR::CallNfyFunc(DrmEventMgrCallback,
			  this,
			  p_response,
			  sizeof(*p_response));
}

/*===========================================================================*/
void DRM_VGC_CLIENT::DrmEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DrmEventMgrCallback");
    DRM_RESPONSE	*p_response;
    DRM_VGC_CLIENT	*p_vgc_drm;
    XDEBUG_TRACE2_0("IN");

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
	      sizeof(DRM_RESPONSE));

    p_response  = (DRM_RESPONSE*)nfy_data.data.nfy_requested_data.p_arg;
    /* this functoin is static (clbk)but needs this object,
       so we're getting it in the user data*/
    p_vgc_drm = (DRM_VGC_CLIENT*)nfy_data.data.nfy_requested_data.p_user_data;
    MS_XERR_AB(p_vgc_drm != XNULL);

    p_vgc_drm->NotifyOperationDone(p_response->ms_drm_status,
				   p_response->op_info);
XDEBUG_EXIT_POINT:
    return;
}


/*===========================================================================*/
void DRM_VGC_CLIENT::DrmThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DrmThreadPoolCallback");
    DRM_REQUEST	*p_req;
    DRM_VGC_CLIENT	*p_vgc_drm;
    XDEBUG_TRACE2_0("IN");

    p_vgc_drm = (DRM_VGC_CLIENT*)nfy_data.nfy_requested_data.p_user_data;

    /* Sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.nfy_requested_data.arg_size ==
	      sizeof(DRM_REQUEST));

    p_req = (DRM_REQUEST*)nfy_data.nfy_requested_data.p_arg;

    switch (p_req->type)
    {
	case E_REQ_TYPE_CONFIGURE:
	    p_vgc_drm->HandleConfigure(p_req->u.configure_params.drm_identifier,
				       p_req->u.configure_params.drm_session_mode);
	    break;
	case E_REQ_TYPE_DRM_PREAPRE_DONE:
	    p_vgc_drm->HandleDRMPrepareDone(p_req->u.prepare_done.status);
	    break;

	case  E_REQ_TYPE_SET_CHUNK_PROPERTIES:
	    p_vgc_drm->HandleSetChunkProperties(p_req->u.set_chunk_properties.part_of_chunk_bitmask,
						p_req->u.set_chunk_properties.polarity);
	    break;

	case E_REQ_TYPE_SET_LICENSEINFO_BYTYPE:
		p_vgc_drm->HandleSetLicenseInfoByType(p_req->u.set_license_info_by_type.p_drm_string_array,
			            p_req->u.set_license_info_by_type.p_length_arry,
			            p_req->u.set_license_info_by_type.drm_string_count);
		break;
	case E_REQ_TYPE_PROCESS_CHUNK:
	    p_vgc_drm->HandleProcessChunk(p_req->u.process_chunk_params.p_src,
					  p_req->u.process_chunk_params.p_intermediate,
					  p_req->u.process_chunk_params.p_dest,
					  p_req->u.process_chunk_params.num_bytes,
					  &(p_req->u.process_chunk_params.flush_info),
					  p_req->u.process_chunk_params.iv);
	    break;
	case E_REQ_TYPE_CANCEL_PROCESS_CHUNK:
	    p_vgc_drm->HandleCancelProcessChunk();
	    break;
	case E_REQ_TYPE_UNCONFIGURE:
	    p_vgc_drm->HandleUnconfigure();
	    break;
	case E_REQ_TYPE_DRM_FREE_DONE:
	    p_vgc_drm->HandleDRMFreeDone();
	    break;
	case E_REQ_TYPE_GET_DRM_INFO:
	    p_vgc_drm->HandleGetDrmInfoByType(p_req->u.get_info_params.drm_info_bitmask,
					      p_req->u.get_info_params.p_drm_info_buffers);
	    break;
	case E_REQ_TYPE_SET_SUB_LICENSE:
	    p_vgc_drm->HandleSetSublicense(p_req->u.sub_license_params.sub_license_buffer,
					   p_req->u.sub_license_params.sub_license_size);
	    break;
	case E_REQ_TYPE_SET_BUFFERS:
	    p_vgc_drm->HandleSetBuffers(p_req->u.set_buffer_params.src_device_instance,
					p_req->u.set_buffer_params.dest_device_instance);
	    break;
	case E_REQ_TYPE_INVALID:
	case E_REQ_TYPE_LAST:
	    MS_ASSERT("invalid request type");
	    break;
    }
}


/*===========================================================================*/
void DRM_VGC_CLIENT::HandleConfigure(
    DRM_IDENTIFIER drm_id,
    DRM_SESSION_MODE drm_session_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigure");
    MS_DRM_STATUS       ms_drm_status = MS_DRM_STATUS_OK;
    VGC_DRM_STATUS      drm_status;
    DRM_RESPONSE	drm_response;

    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);

    /* sanity */
    if(drm_id.license_identifier_len <= 0)
    {
	XDEBUG_ERR1_0("drm_id.license_identifier_len <= 0");
	XERR_RAISE(ms_drm_status, MS_DRM_STATUS_ERROR);
    }

    /* Create a DRM object. The object is represented using the object handle */

    drm_status = VGC_DRM_CONTENT_CreateObject(&m_drm_handle);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	XDEBUG_ERR1_1("hMC=0x%x Failed to create object",m_xcon);
	MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

    drm_status = VGC_DRM_SetObjectClientData(m_drm_handle, this);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	XDEBUG_ERR1_1("hMC=0x%x Failed to set client data",m_xcon);
	MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

    /* Add client notify callback function */
    drm_status = VGC_DRM_SetObjectClientNotify(m_drm_handle, DRMErrorNotify);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	XDEBUG_ERR1_1("hMC=0x%x Failed to set client notify cb",m_xcon);
	MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

    /* Add operation callback function */
    drm_status = VGC_DRM_CONTENT_SetOperationNotify(m_drm_handle, DRMOperationNotifyCb);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	XDEBUG_ERR1_1("hMC=0x%x Failed to set operation notify cb",m_xcon);
	MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

    XDEBUG_TRACE1_3("hMC=0x%x calling VGC_DRM_CONTENT_AssignLicenseByIdentifier, drm_identifier = '%s', len = %d",
		    m_xcon,
		    drm_id.license_identifier,
		    drm_id.license_identifier_len);

    uint32_t i;
    for (i=0; i< drm_id.license_identifier_len; i++)
    {
	XDEBUG_TRACE1_1("\t0x%02X",drm_id.license_identifier[i]);
    }
    XDEBUG_TRACE1_0("done printing");

    /* Assign the identifier */
    drm_status = VGC_DRM_CONTENT_AssignLicenseByIdentifier(m_drm_handle, (const uint8_t*)drm_id.license_identifier, drm_id.license_identifier_len);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	XDEBUG_ERR1_1("hMC=0x%x Failed to assign license by id",m_xcon);
	MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

    XDEBUG_TRACE1_2("hMC=0x%x setting the DRM session mode to %s",
		    m_xcon,
		    DrmSessionModeToString(drm_session_mode));

    /* set the DRM session for encryption/decryption/internal[DRM decides]
       must be callses before the prepare call */
    drm_status = VGC_DRM_CONTENT_SetOperation(m_drm_handle, ConvertMSDrmSessionModeToDrmOperation(drm_session_mode));

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	XDEBUG_ERR1_1("hMC=0x%x Failed to set the DRM session mode",m_xcon);
	MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

    XDEBUG_TRACE1_2("xcon=0x%x calling prepare (async operation) for handle %d",m_xcon,m_drm_handle);

    drm_status = VGC_DRM_CONTENT_Prepare(m_drm_handle);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	XDEBUG_ERR1_1("hMC=0x%x Failed to prepare",m_xcon);
	MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

XDEBUG_EXIT_POINT:
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	if (m_drm_handle != VGC_DRM_INVALID_OBJECT_HANDLE)
	{

	    drm_status = VGC_DRM_CONTENT_DestroyObject(m_drm_handle);

	    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
	    if (ms_drm_status != MS_DRM_STATUS_OK)
	    {
		XDEBUG_ERR1_1("hMC=0x%x Failed to destroy DRM object", m_xcon);
	    }
	}

	drm_response.ms_drm_status = ms_drm_status;
	drm_response.op_info.type = E_DRM_OPERATION_CONFIGURE;
	SwitchToEventMgrThread(&drm_response);
    }
    /* otherwise, wait for the cb from VGC_DRM */
}

/*===========================================================================*/
void DRM_VGC_CLIENT::HandleUnconfigure(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUnconfigure");
    VGC_DRM_STATUS      drm_status;
    MS_DRM_STATUS       ms_drm_status = MS_DRM_STATUS_OK;
    DRM_RESPONSE	drm_response;

    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);

    XDEBUG_TRACE1_0("calling free (async operation)");

    drm_status = VGC_DRM_CONTENT_Free(m_drm_handle);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);

XDEBUG_EXIT_POINT:
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	drm_response.ms_drm_status = ms_drm_status;
	drm_response.op_info.type = E_DRM_OPERATION_UNCONFIGURE;
	SwitchToEventMgrThread(&drm_response);
    }
    /* otherwise, wait for the cb from VGC_DRM */
}

/*===========================================================================*/
void DRM_VGC_CLIENT::HandleProcessChunk(
_in_ char *p_src,
					_in_ char *p_intermediate,
					_in_ char *p_dest,
					_in_ unsigned int num_bytes,
    				_in_ FLUSH_INFO  *p_flush_info,
					_in_ uint8_t *iv)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleProccessChunk");
    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);
    VGC_DRM_STATUS      drm_status;
	MS_DRM_STATUS       ms_drm_status = MS_DRM_STATUS_OK;

    if (p_flush_info->should_flush == true)
    {
        m_msync_after_process = true;
		/*Assigning the m_p_flush_buffer_address the buffer address which needs to be flush once process chunk returns */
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


/*===========================================================================*/
void DRM_VGC_CLIENT::HandleCancelProcessChunk()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelProcessChunk");
    VGC_DRM_STATUS      drm_status;
    MS_DRM_STATUS       ms_drm_status = MS_DRM_STATUS_OK;
    DRM_RESPONSE        drm_response;
    XDEBUG_TRACE1_0("Calling VGC_DRM_CONTENT_CancelProcessChunk");

    drm_status = VGC_DRM_CONTENT_CancelProcessChunk(m_drm_handle);
    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    XDEBUG_TRACE1_2("CancelProcessChunk return with status (%d) ms_drm_status = %d",
                   drm_status,
                   ms_drm_status);

    drm_response.ms_drm_status = ms_drm_status;
    drm_response.op_info.type = E_DRM_OPERATION_CANCEL_PROCESS_CHUNK;
    SwitchToEventMgrThread(&drm_response);
}

/*===========================================================================*/
void DRM_VGC_CLIENT::HandleGetDrmInfoByType(_in_ uint32_t drm_info_bitmask,
					    _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetDrmInfoByType");

    VGC_DRM_STATUS      drm_status;
    MS_DRM_STATUS	ms_drm_status;
    DRM_RESPONSE	drm_response;

    XDEBUG_TRACE1_2("hMC=0x%x drm_info_bitmask = 0x%x. In", m_xcon, drm_info_bitmask);

	/* at least one info request should be marked as needed */
	MS_ASSERT(drm_info_bitmask != 0);

	if(drm_info_bitmask & E_DRM_INFO_TYPE_SUB_LICENSE)
	{
	    drm_status = VGC_DRM_CONTENT_GetLicenseInfoByType(m_drm_handle,
							      VGC_DRM_CONTENT_LIC_INFO_TYPE_SUB_LICENSE,
							      (uint8_t*)p_drm_info_buffers->p_sub_license_buf,
							      (uint32_t*)&p_drm_info_buffers->sub_license_buf_size);

	    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
	    drm_response.ms_drm_status = ms_drm_status;

	    MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);

	    XDEBUG_TRACE1_1("sub_license_buf_size = %d",
			    p_drm_info_buffers->sub_license_buf_size);

	    drm_response.op_info.u.got_info.sub_license_size = p_drm_info_buffers->sub_license_buf_size;
	}

	if (drm_info_bitmask & E_DRM_INFO_TYPE_RAW_LICENSE)
	{
		if (p_drm_info_buffers->p_raw_license_buf)
		{
		    drm_status = VGC_DRM_CONTENT_GetLicenseInfoByType(m_drm_handle,
								      VGC_DRM_CONTENT_LIC_INFO_TYPE_LICENSE,
								      (uint8_t*)p_drm_info_buffers->p_raw_license_buf,
								      (uint32_t*)&p_drm_info_buffers->raw_license_buf_size);

	    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
	    drm_response.ms_drm_status = ms_drm_status;

	    MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);

	    XDEBUG_TRACE1_1("raw_license_buf_size = %d",
			    p_drm_info_buffers->raw_license_buf_size);

		    drm_response.op_info.u.got_info.raw_license_size = p_drm_info_buffers->raw_license_buf_size;
	    }
	    else
	    {
	    	drm_response.op_info.u.got_info.raw_license_size = 0;
	    }
	}

    if (drm_info_bitmask & E_DRM_INFO_TYPE_IV)
    {
        drm_status = VGC_DRM_CONTENT_GetFreshIV (m_drm_handle, (uint8_t*)p_drm_info_buffers->p_iv_buf);

        ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
        drm_response.ms_drm_status = ms_drm_status;

        MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        char                iv_title[64];
        sprintf(iv_title, "---- fresh iv from VGDRM ----");

        MSUTILS_PrintPacket(iv_title,
                            p_drm_info_buffers->p_iv_buf,
                            p_drm_info_buffers->iv_buf_size);
#endif 
	}


XDEBUG_EXIT_POINT:
    drm_response.op_info.type = E_DRM_OPERATION_GET_DRM_INFO;
    SwitchToEventMgrThread(&drm_response);
}

/*===========================================================================*/
void DRM_VGC_CLIENT::HandleSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
					      _in_ DRM_CHUNK_POLARITY polarity)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetChunkProperties");

    VGC_DRM_STATUS		drm_status;
    MS_DRM_STATUS			ms_drm_status;
    DRM_RESPONSE			drm_response;
    VGC_DRM_CONTENT_CHUNKS_PARAMS	params;
    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);

     params.valid_mask = 0x0;
     params.chunk_flags = 0x0;

	 if(part_of_chunk_bitmask == DRM_PART_OF_CHUNK_INVALID)
	 {
	     XDEBUG_TRACE1_0("flag = DRM_PART_OF_CHUNK_INVALID");
	 }
	 else
	 {
	     params.valid_mask |= VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_FLAGS;

	     if(part_of_chunk_bitmask & DRM_PART_OF_CHUNK_MIDDLE)
	     {
		 params.chunk_flags = VGC_DRM_CONTENT_CHUNK_FLAG_NONE;
		 XDEBUG_TRACE1_0("flag +=VGC_DRM_CONTENT_CHUNK_FLAG_NONE");
	     }
	     if(part_of_chunk_bitmask & DRM_PART_OF_CHUNK_FIRST)
	     {
		 params.chunk_flags |= VGC_DRM_CONTENT_CHUNK_FLAG_FIRST;
		 XDEBUG_TRACE1_0("flag +=VGC_DRM_CONTENT_CHUNK_FLAG_FIRST");
	     }
	     if(part_of_chunk_bitmask & DRM_PART_OF_CHUNK_LAST)
	     {
		 XDEBUG_TRACE1_0("flag +=DRM_PART_OF_CHUNK_LAST");
		 params.chunk_flags |= VGC_DRM_CONTENT_CHUNK_FLAG_LAST;
	     }
	 }

	 switch(polarity)
	 {
	     case DRM_CHUNK_POLARITY_INVALID:
		 /* this case is possible in case VGDRM signaled that no polarity is needen in the VGC_DRM_CONTENT_GetDrmParameters call
		  in this case we're not setting the VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_POLARITY flag */
		 break;
	     case DRM_CHUNK_POLARITY_ODD:
		 params.polarity = VGC_DRM_CONTENT_CHUNK_POLARITY_ODD;
		 params.valid_mask |= VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_POLARITY;
		 break;
	     case DRM_CHUNK_POLARITY_EVEN:
		 params.polarity = VGC_DRM_CONTENT_CHUNK_POLARITY_EVEN;
		 params.valid_mask |= VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_POLARITY;
		 break;
	 }

    drm_status = VGC_DRM_CONTENT_SetChunksProperties(m_drm_handle, &params);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);

    drm_response.ms_drm_status = ms_drm_status;
    drm_response.op_info.type = E_DRM_OPERATION_SET_CHUNK_PROPERTIES;
    SwitchToEventMgrThread(&drm_response);


}


void DRM_VGC_CLIENT::HandleSetLicenseInfoByType(_in_ char **p_drm_string_array,
				  _in_ int	*p_length_array,
				  _in_ int	 drm_string_count)
{

#ifndef ABR_INTERNAL_DRM_HANDLING

    XDEBUG_DEFINE_FUNC_INFO("HandleSetLicenseInfoByType");

    VGC_DRM_STATUS		drm_status = MS_DRM_STATUS_ERROR;
    MS_DRM_STATUS		ms_drm_status = MS_DRM_STATUS_ERROR;
    DRM_RESPONSE		drm_response;
    uint8_t 			info_type = VGC_DRM_CONTENT_LIC_INFO_TYPE_HLS_KEY_TAG;
    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	XDEBUG_TRACE1_1("drm_string_count %d",drm_string_count);

	for(int i=0;i<drm_string_count;i++)
		XDEBUG_TRACE1_3("the Key string %s, the length %d, indx %d", p_drm_string_array[i],p_length_array[i],i);
#endif

    drm_status =VGC_DRM_CONTENT_SetLicenseInfoByType(m_drm_handle,info_type,( const uint8_t **)p_drm_string_array,(const uint32_t *)p_length_array,drm_string_count);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    drm_response.ms_drm_status = ms_drm_status;
    drm_response.op_info.type = E_DRM_OPERATION_SET_LICENSEINFO_BYTYPE;
    SwitchToEventMgrThread(&drm_response);

#endif
}


/*===========================================================================*/
void DRM_VGC_CLIENT::HandleSetSublicense(_in_ uint8_t *sub_license_buffer,
					 _in_ unsigned int sub_license_size)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetSublicense");
    VGC_DRM_STATUS      drm_status;
    MS_DRM_STATUS	ms_drm_status;
    DRM_RESPONSE	drm_response;
    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);

    drm_status = VGC_DRM_CONTENT_SetLicenseInfo(m_drm_handle, (const uint8_t*)sub_license_buffer, sub_license_size);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);

    XDEBUG_TRACE1_1("SetSublicenseIndex return size = %d",
		    sub_license_size);
    drm_response.ms_drm_status = ms_drm_status;
    drm_response.op_info.type = E_DRM_OPERATION_SET_SUBLICENSE;
    SwitchToEventMgrThread(&drm_response);
}


/*===========================================================================*/
void DRM_VGC_CLIENT::HandleDRMPrepareDone(MS_DRM_STATUS status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMPrepareDone");
    VGC_DRM_STATUS      drm_status;
    MS_DRM_STATUS           ms_drm_status;
    uint32_t    status_flags = 0x0;
    uint32_t    reserved     = 0x0;
    VGC_DRM_CONTENT_DRIVERS_PARAMS  drv_params;
    VGC_DRM_CONTENT_OPERATION_PARAMS    op_params;
    VGC_DRM_CONTENT_CHUNKS_PARAMS params;
    DRM_RESPONSE            drm_response;

    memset(&params, 0, sizeof(VGC_DRM_CONTENT_CHUNKS_PARAMS));

    drm_response.op_info.type = E_DRM_OPERATION_CONFIGURE;

    /* If the prepare failed, there's no need to continue the normal flow */
    ms_drm_status = status;
    MS_XERR_AB((status == MS_DRM_STATUS_OK)
               || (status == MS_DRM_STATUS_OK_NEW_INDEX)
               || (status == MS_DRM_STATUS_AUTH_ERROR)
               || (status == MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX));
    drm_status = VGC_DRM_CONTENT_GetStatus(m_drm_handle, &status_flags, &reserved);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    /* @todo check the status_flags & reserved for there state */

    drm_status = VGC_DRM_CONTENT_GetDrmParameters(m_drm_handle, &drv_params, &op_params);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);


    XDEBUG_TRACE1_1("in place  1 = %d", drv_params.inplace_supported);

    /* parse inplace_supported */
    if (drv_params.inplace_supported == VGC_YES)
    {
        drm_response.op_info.u.configure_op_info.inplace_supported = true;
        XDEBUG_TRACE1_1("in place 2  = %d", drv_params.inplace_supported);
    }
    else if (drv_params.inplace_supported == VGC_NO)
    {
        XDEBUG_TRACE1_1("in place 3  = %d", drv_params.inplace_supported);
        drm_response.op_info.u.configure_op_info.inplace_supported = false;
        if (op_params.num_op_required != 0 )
        {
            /* currently not support, need to finish development */
            MS_ASSERT_ZERO("no-inplace not supported yet");
            XERR_RAISE(ms_drm_status, MS_DRM_STATUS_ERROR);
        }
    }
    else
    {
        XDEBUG_WARN1_0("invalid value for inplace_supported from VGC_DRM");
        XERR_RAISE(ms_drm_status, MS_DRM_STATUS_ERROR);
    }

    /* parse num_op_required*/
    if (op_params.num_op_required == 0 )
    {
        drm_response.op_info.u.configure_op_info.num_op = E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS;
        XDEBUG_TRACE1_0("setting E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS - set VGC_DRM_CONTENT_CHUNK_FLAG_NO_CONTENT_PROCESSING on VGDRM");

        params.valid_mask |= VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_FLAGS;
        params.chunk_flags |= VGC_DRM_CONTENT_CHUNK_FLAG_NO_CONTENT_PROCESSING;
        drm_status = VGC_DRM_CONTENT_SetChunksProperties(m_drm_handle, &params);

        ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
        MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }
    else if (op_params.num_op_required == 1 )
    {
        drm_response.op_info.u.configure_op_info.num_op = E_DRM_NUM_OPERATIONS_ONE_OPERATIONS;
        XDEBUG_TRACE1_0("setting E_DRM_NUM_OPERATIONS_ONE_OPERATIONS");
    }
    else if (op_params.num_op_required == 2 )
    {
        drm_response.op_info.u.configure_op_info.num_op = E_DRM_NUM_OPERATIONS_TWO_OPERATIONS;
        XDEBUG_TRACE1_0("setting E_DRM_NUM_OPERATIONS_TWO_OPERATIONS");
        /* currently not support, need to finish development */
        MS_ASSERT_ZERO("num_op =2, not supported yet");
        XERR_RAISE(ms_drm_status, MS_DRM_STATUS_ERROR);
    }
    else
    {
        XDEBUG_WARN1_0("invalid value for num_op from VGC_DRM");
        drm_response.op_info.u.configure_op_info.num_op = E_DRM_NUM_OPERATIONS_INVALID;
        XDEBUG_TRACE1_0("setting E_DRM_NUM_OPERATIONS_INVALID");
        XERR_RAISE(ms_drm_status, MS_DRM_STATUS_ERROR);
    }

    if(op_params.required_params & VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK_IV)
    {
        drm_response.op_info.u.configure_op_info.is_iv_needed = true;
        drm_response.op_info.u.configure_op_info.iv_length    = op_params.iv_length;
        /*currently the code assumes iv length 16 always!!!*/
        MS_ASSERT(op_params.iv_length == 16);
    }
    else
    {
        drm_response.op_info.u.configure_op_info.is_iv_needed = false;
    }

    if(op_params.required_params & VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK_POLARITY)
    {
        drm_response.op_info.u.configure_op_info.is_polarity_needed = true;
    }
    else
    {
        drm_response.op_info.u.configure_op_info.is_polarity_needed = false;
    }

    /* parse params from the struct */
    drm_response.op_info.u.configure_op_info.alignment = drv_params.alignment;
    drm_response.op_info.u.configure_op_info.quantum_size_bytes = drv_params.data_size_granularity;
    drm_response.op_info.u.configure_op_info.chunk_size_min_bytes = drv_params.data_size_min;
    drm_response.op_info.u.configure_op_info.chunk_size_max_bytes = drv_params.data_size_max;

    XDEBUG_TRACE1_7("hMC=0x%x got crypto parameters: alignment = %d, inplace_supported = %d, num_op_required = %s "
                    "quantum_size_bytes = %d, chunk_size_min_bytes = %d, chunk_size_max_bytes = %d",
                    m_xcon,
                    drm_response.op_info.u.configure_op_info.alignment,
                    drm_response.op_info.u.configure_op_info.inplace_supported,
                    DRM_CLIENT::DrmModeToString(drm_response.op_info.u.configure_op_info.num_op),
                    drm_response.op_info.u.configure_op_info.quantum_size_bytes,
                    drm_response.op_info.u.configure_op_info.chunk_size_min_bytes,
                    drm_response.op_info.u.configure_op_info.chunk_size_max_bytes);

    XDEBUG_TRACE1_2("xcon=0x%x got VGC_DRM_CONTENT_OPERATION_PARAMS: padding_enabled = %s",
                    m_xcon, (op_params.padding_enabled == VGC_YES)? "yes":"no"); 

    if (drm_response.op_info.u.configure_op_info.num_op == E_DRM_NUM_OPERATIONS_ZERO_OPERATIONS)
    {
        /* in this case, the drm params are invalid - as it didn't open the device to get the params
           so we protect our code and set defualt value,
           instead of querying the num_op before using them each time */
        XDEBUG_TRACE1_0("setting default values to drm params as num_op is zero");
        drm_response.op_info.u.configure_op_info.alignment = 1;
        drm_response.op_info.u.configure_op_info.quantum_size_bytes = 1;
        drm_response.op_info.u.configure_op_info.chunk_size_min_bytes = 1;
        drm_response.op_info.u.configure_op_info.inplace_supported = true;
        drm_response.op_info.u.configure_op_info.chunk_size_max_bytes = 10485760; /* 10MB*/
    }

    /* sanity check - maybe should be in the filter */
    MS_ASSERT(IS_POWER_OF_TWO(drm_response.op_info.u.configure_op_info.alignment));
    MS_ASSERT(drm_response.op_info.u.configure_op_info.chunk_size_min_bytes >= 0);
    MS_ASSERT(drm_response.op_info.u.configure_op_info.quantum_size_bytes != 0);

XDEBUG_EXIT_POINT:
    drm_response.ms_drm_status = ms_drm_status;
    drm_response.op_info.type = E_DRM_OPERATION_CONFIGURE;
    SwitchToEventMgrThread(&drm_response);

}


/*===========================================================================*/
void DRM_VGC_CLIENT::HandleDRMFreeDone()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDRMFreeDone");
    VGC_DRM_STATUS      drm_status;
    MS_DRM_STATUS	ms_drm_status;
    DRM_RESPONSE	drm_response;

    /* should get status */

    /* Destroy the DRM object. The object is represented using the object handle */
    drm_status = VGC_DRM_CONTENT_DestroyObject(m_drm_handle);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
	XDEBUG_ERR1_0("Failed to destroy DRM object");
    }

    drm_response.ms_drm_status = ms_drm_status;
    drm_response.op_info.type = E_DRM_OPERATION_UNCONFIGURE;
    SwitchToEventMgrThread(&drm_response);
}

/*===========================================================================*/
void DRM_VGC_CLIENT::HandleSetBuffers(
	    DeviceInstance src_device_instance,
	    DeviceInstance dest_device_instance)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetBuffers");
    VGC_DRM_STATUS		drm_status;
    MS_DRM_STATUS			ms_drm_status;
    DRM_RESPONSE			drm_response;
    VGC_DRM_CONTENT_CHUNKS_PARAMS	params;
    XDEBUG_TRACE1_0("In");

    params.valid_mask = (VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_SRC_DI
			 | VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_DEST_DI);
    params.src_device_instance = src_device_instance;
    params.dest_device_instance =dest_device_instance;

    XDEBUG_TRACE1_2("calling VGC_DRM_CONTENT_SetChunksProperties with src %d, dest = %d",
		    params.src_device_instance,
		    params.dest_device_instance);

    drm_status = VGC_DRM_CONTENT_SetChunksProperties(m_drm_handle, &params);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);

    drm_response.ms_drm_status = ms_drm_status;
    drm_response.op_info.type = E_DRM_OPERATION_SET_BUFFERS;
    SwitchToEventMgrThread(&drm_response);

}

/*===========================================================================*/
VGC_DRM_STATUS DRM_VGC_CLIENT::DRMErrorNotify(_in_ VGC_DRM_HANDLE obj_handle)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRMErrorNotify");
    DRM_VGC_CLIENT	*p_vgc_drm = NULL;
    VGC_DRM_STATUS	 drm_status;
    MS_DRM_STATUS	 ms_drm_status;
    DRM_RESPONSE	 drm_response;
    XDEBUG_TRACE1_0("In");

    drm_status = VGC_DRM_GetObjectClientData(obj_handle, (void**)&p_vgc_drm);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);

    drm_response.op_info.type = E_DRM_OPERATION_NOTIFICATION;
    drm_response.ms_drm_status = ms_drm_status;
    /* need also to get status  from VGC_DRM ??? */

    p_vgc_drm->SwitchToEventMgrThread(&drm_response);

XDEBUG_EXIT_POINT:
    return drm_status;
}


/*===========================================================================*/
 VGC_DRM_STATUS DRM_VGC_CLIENT::DRMOperationNotifyCb(
     _in_ VGC_DRM_HANDLE	obj_handle,
     _in_ uint32_t		operation_id,
     _in_ uint32_t		op_status,
     _in_ uint32_t		cookie,
     _in_ uint32_t              dest_length,
     _in_ uint8_t*              next_iv)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DRMOperationNotifyCb");
    DRM_VGC_CLIENT	*p_vgc_drm = NULL;
    VGC_DRM_STATUS	 drm_status;
    MS_DRM_STATUS	 ms_drm_status;
    DRM_RESPONSE	 drm_response;
    DRM_REQUEST	 req;
    XDEBUG_TRACE1_0("In");

    drm_status = VGC_DRM_GetObjectClientData(obj_handle, (void**)&p_vgc_drm);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    XDEBUG_TRACE1_2("get user_client_data = %x,handle =%d", p_vgc_drm,obj_handle);

    switch (operation_id)
    {
	case VGC_DRM_CONTENT_OPERATION_ID_PREPARE:
	    /* should I convert the status according to operation type ??
	       as it isn't valid to get in prepare case a ok_new_index status and I need to enforce it */

	    req.type = E_REQ_TYPE_DRM_PREAPRE_DONE;
	    switch (op_status)
	    {
		case VGC_DRM_CONTENT_OPERATION_STATUS_OK:
		    ms_drm_status = DRM_CLIENT::MS_DRM_STATUS_OK;
		    break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_OK_NEW_INFO:
		    ms_drm_status = DRM_CLIENT::MS_DRM_STATUS_OK_NEW_INDEX;
		    break;
			 case VGC_DRM_CONTENT_OPERATION_STATUS_NEW_LICENSE:
				 ms_drm_status = MS_DRM_STATUS_NEW_LICENSE;
			    break;
			case (VGC_DRM_CONTENT_OPERATION_STATUS_NEW_LICENSE |
				    VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO):
				ms_drm_status = MS_DRM_STATUS_NEW_INDEX_AND_LICENSE;
		   break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR:
		    XDEBUG_WARN1_0("DRM operation failed, Authorization error");
		    ms_drm_status = DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR;
		    break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR_NEW_INFO:
		    XDEBUG_WARN1_0("DRM operation failed, Authorization error");
		    ms_drm_status = DRM_CLIENT::MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX;
		    break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_DEVICE_ERROR:
		case VGC_DRM_CONTENT_OPERATION_STATUS_DEVICE_ERROR_NEW_INFO:
		    XDEBUG_WARN1_0("DRM operation failed, HW error");
		    ms_drm_status = DRM_CLIENT::MS_DRM_STATUS_HW_ERROR;
		    break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_FAILED:
		case VGC_DRM_CONTENT_OPERATION_STATUS_FAILED_NEW_INFO:
		    XDEBUG_WARN1_0("DRM operation failed");
		    ms_drm_status = DRM_CLIENT::MS_DRM_STATUS_ERROR;
		    break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_CANCELLED_PROCESS_CHUNK:
			ms_drm_status = MS_DRM_STATUS_ERROR;
			XDEBUG_WARN1_0("unexpected operation status - VGC_DRM_CONTENT_OPERATION_STATUS_CANCELLED_PROCESS_CHUNK");
			break;
		default:
		    ms_drm_status = MS_DRM_STATUS_ERROR;
			XDEBUG_ERR1_1("unexpected operation status for VGC_DRM_CONTENT_OPERATION_ID_PREPARE. op_status = %#x", op_status);
		    MS_ASSERT_ZERO("unexpected operation status in VGC_DRM_CONTENT_OPERATION_ID_PREPARE");
		    break;
	    }
	    req.u.prepare_done.status = ms_drm_status;
	    p_vgc_drm->SwitchToDrmWorkerThread(&req);
	    break;
	case VGC_DRM_CONTENT_OPERATION_ID_FREE:
	    req.type = E_REQ_TYPE_DRM_FREE_DONE;
	    /* parse the status*/
	    if (op_status == VGC_DRM_CONTENT_OPERATION_STATUS_OK)
	    {
			ms_drm_status = MS_DRM_STATUS_OK;
	    }
	    else if (op_status == VGC_DRM_CONTENT_OPERATION_STATUS_FAILED)
	    {
			ms_drm_status = MS_DRM_STATUS_ERROR;
			XDEBUG_WARN1_0("DRM operation failed");
	    }
	    else
	    {
			ms_drm_status = MS_DRM_STATUS_ERROR;
		    MS_ASSERT_ZERO("unexpected operation status");
	    }

	    p_vgc_drm->SwitchToDrmWorkerThread(&req);
	    break;
	case VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK:

	    drm_response.op_info.type = E_DRM_OPERATION_PROCESS_CHUNK;
	    drm_response.op_info.u.chunk_processed_info.chunk_size = dest_length;

        if(next_iv != NULL)
        {
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
            char iv_title[30];
            sprintf(iv_title,"---iv returned by DRM---");
            MSUTILS::PrintPacket(iv_title,
                                 (char*)next_iv,
                                 16);
#endif 
            XDEBUG_TRACE1_0("copying the next_iv from VGDRM");
            memcpy(p_vgc_drm->m_iv_buffer,
                   next_iv,
                   16);
            drm_response.op_info.u.chunk_processed_info.p_iv = p_vgc_drm->m_iv_buffer;
        }
        else
        {
            drm_response.op_info.u.chunk_processed_info.p_iv = NULL;
        }

        if (p_vgc_drm->m_msync_after_process)
        {
            MSUTILS::FlushAllPagesContainingGivenBuffer(p_vgc_drm->m_p_flush_buffer_address, dest_length);
        }
	    /* convert status to MS status*/
	    switch(op_status)
	    {
		case VGC_DRM_CONTENT_OPERATION_STATUS_OK:
		    ms_drm_status = MS_DRM_STATUS_OK;
		    XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_OK");
		    break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_OK_NEW_INFO:
		    ms_drm_status = MS_DRM_STATUS_OK_NEW_INDEX;
		    XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_OK_NEW_INFO");
		    break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_NEW_LICENSE:
		    ms_drm_status = MS_DRM_STATUS_NEW_LICENSE;
		    XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO");
		    break;
		case (VGC_DRM_CONTENT_OPERATION_STATUS_NEW_LICENSE |
		      VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO):
		    ms_drm_status = MS_DRM_STATUS_NEW_INDEX_AND_LICENSE;
		    XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_NEW_LICENSE && VGC_DRM_CONTENT_OPERATION_STATUS_OK_NEW_INFO");
		    break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR:
		    ms_drm_status = MS_DRM_STATUS_AUTH_ERROR;
		    XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR");
		    break;
		case ( VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR_NEW_INFO |
			   VGC_DRM_CONTENT_OPERATION_STATUS_NEW_LICENSE ):
			/* NOTE: Item will decide, based on the x_connection type if MS need to behave differently for this case
			   than MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX. So, there's no need to add a different MS_DRM status. */
		    ms_drm_status = MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX;
		    XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR | VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO | VGC_DRM_CONTENT_OPERATION_STATUS_NEW_LICENSE. Handling of this is same as VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR_NEW_INFO");
		    break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR_NEW_INFO :
		    ms_drm_status = MS_DRM_STATUS_AUTH_ERROR_NEW_INDEX;
		    XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR_NEW_INDEX");
		    break;
		case VGC_DRM_CONTENT_OPERATION_STATUS_CANCELLED_PROCESS_CHUNK:
		    ms_drm_status = MS_DRM_STATUS_OK;
                    XDEBUG_TRACE1_0("VGC_DRM_CONTENT_OPERATION_STATUS_CANCELLED_PROCESS_CHUNK");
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

	    drm_response.ms_drm_status = ms_drm_status;
	    /* switch back to event mgr in order to call cb to filter */
	    p_vgc_drm->SwitchToEventMgrThread(&drm_response);
	    break;
	default:
	    drm_response.op_info.type = E_DRM_OPERATION_INVALID;
	    p_vgc_drm->SwitchToEventMgrThread(&drm_response);
	    MS_ASSERT_ZERO("got invalid operation id from vgc drm");
	    break;
    }

XDEBUG_EXIT_POINT:
    return drm_status;
}

/*===========================================================================*/
DRM_CLIENT::MS_DRM_STATUS DRM_VGC_CLIENT::ConvertDrmStatusToMsDRMStatus(_in_ VGC_DRM_STATUS  drm_status)
{
    if(drm_status == VGC_DRM_STATUS_OK)
    {
	return MS_DRM_STATUS_OK;
    }

    return MS_DRM_STATUS_ERROR;
}

int32_t DRM_VGC_CLIENT::ConvertMSDrmSessionModeToDrmOperation(_in_ DRM_SESSION_MODE  drm_session_mode)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertMSDrmSessionModeToDrmOperation");

       switch(drm_session_mode)
       {
	   case E_DRM_SESSION_MODE_INVALID:
	   case E_DRM_SESSION_MODE_LAST:
	       MS_ASSERT_ZERO("unexpedt drm_seession_mode");
	       break;

	   case E_DRM_SESSION_MODE_INTERNAL:
	       return VGC_DRM_CONTENT_OPERATION_INTERNAL;

	   case E_DRM_SESSION_MODE_ENCRYPTION:
	       return VGC_DRM_CONTENT_OPERATION_ENCRYPT;

	   case E_DRM_SESSION_MODE_DECRYPTION:
	       return VGC_DRM_CONTENT_OPERATION_DECRYPT;

        case E_DRM_SESSION_MODE_DECRYPT_PASSTHROUGH:
            return VGC_DRM_CONTENT_OPERATION_DECRYPT_PASSTHROUGH;

		case E_DRM_SESSION_MODE_ENCRYPT_PASSTHROUGH:
            return VGC_DRM_CONTENT_OPERATION_ENCRYPT_PASSTHROUGH;
       }

       /* in case the given value is bad, return INTERNAL by default */
       return E_DRM_SESSION_MODE_INTERNAL;
}

/*===========================================================================*/
const char* DRM_VGC_CLIENT::DrmRequestToString(_in_ DRM_CLIENT_REQUEST_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("DrmRequestToString");
    switch (type)
    {
	case E_REQ_TYPE_INVALID:
	    return "E_REQ_TYPE_INVALID";
	case E_REQ_TYPE_CONFIGURE:
	    return "E_REQ_TYPE_CONFIGURE";
	case E_REQ_TYPE_DRM_PREAPRE_DONE:
	    return "E_REQ_TYPE_DRM_PREAPRE_DONE";
	case E_REQ_TYPE_SET_BUFFERS:
	    return "E_REQ_TYPE_SET_BUFFERS";
	case E_REQ_TYPE_SET_CHUNK_PROPERTIES:
	    return "E_REQ_TYPE_SET_CHUNK_PROPERTIES";
	case E_REQ_TYPE_SET_LICENSEINFO_BYTYPE:
	    return "E_REQ_TYPE_SET_LICENSEINFO_BYTYPE";
	case E_REQ_TYPE_PROCESS_CHUNK:
	    return "E_REQ_TYPE_PROCESS_CHUNK";
	case E_REQ_TYPE_UNCONFIGURE:
	    return "E_REQ_TYPE_UNCONFIGURE";
	case E_REQ_TYPE_DRM_FREE_DONE:
	    return "E_REQ_TYPE_DRM_FREE_DONE";
	case E_REQ_TYPE_GET_DRM_INFO:
	    return "E_REQ_TYPE_GET_DRM_INFO";
	case E_REQ_TYPE_SET_SUB_LICENSE:
	    return "E_REQ_TYPE_SET_SUB_LICENSE";
	case E_REQ_TYPE_CANCEL_PROCESS_CHUNK:
	    return "E_REQ_TYPE_CANCEL_PROCESS_CHUNK";
	case E_REQ_TYPE_LAST:
	    return "E_REQ_TYPE_LAST";
    }
    MS_ASSERT_ZERO("Invalid DRM_CLIENT_REQUEST_TYPE to print");
    return "Illegal DRM_CLIENT_REQUEST_TYPE";
}
