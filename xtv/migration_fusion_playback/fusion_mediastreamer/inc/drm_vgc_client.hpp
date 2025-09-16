/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: DRM vgc client object header file
  \Description:

  ===========================================================================
  file:    $Workfile: drm_vgc_client.hpp $    $Revision: 1 $
  last change:    $Author: akatz $    $Date: 02/14/12 11:00a $    $Modtime: 02/14/12 11:00a $

\*****************************************************************************/
#ifndef DRM_VGC_CLIENT_HPP
#define DRM_VGC_CLIENT_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

#ifdef MS_DRM_VIDEOGUARD_SIM
#error "Amiel"
#include "ms_vgc_drm_content.h"
#include "ms_vgc_drm.h"

#else
#include "vgc_drm_content.h"
#include "vgc_drm.h"
#endif
#include "cdi_server.h"
#include "thread_pool.h"
#ifdef __cplusplus
}
#endif /* __cplusplus */
#ifdef __cplusplus

#include "drm_client.hpp"
namespace MSCPP
{
    class DRM_VGC_CLIENT : public DRM_CLIENT, private virtual NonCopyable
    {
    public:

#define DRM_CLIENT_LICENSE_IDENTIFIER_LEN  VGC_DRM_LICENSE_IDENTIFIER_LEN
	
	static MS_STATUS Init();
	static void Term();
	
	virtual void DoConfigure(DRM_IDENTIFIER 	drm_id,
				 const char *   	src_dev_name,
				 uint32_t       	src_base_offset,
				 const char *   	dest_dev_name,
				 uint32_t       	dest_base_offset,
				 DRM_SESSION_MODE   	drm_session_mode);
	
	virtual void DoUnconfigure();
	virtual void DoSetBuffers(    _in_ char * srcAddress,
				    _in_ uint32_t srcSize,
				    _in_ DeviceInstance src_device_instance,
				    _in_ char * destAddress,
				    _in_ uint32_t destSize,
				    _in_ DeviceInstance dest_device_instance); /* does need undo? */

	virtual void DoProcessChunk(_in_ char *p_src,
				    _in_ char *p_intermediate,
				    _in_ char *p_dest,
				    _in_ unsigned int num_bytes,
				    _in_ FLUSH_INFO   *p_flush_info,
				    _in_ uint8_t *iv = 0,
				    _in_ unsigned int garbage_before = 0,
				    _in_ unsigned int garbage_after  = 0);

	virtual void DoSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
					  _in_ DRM_CHUNK_POLARITY polarity,
					  _in_ bool dtcp_flag);
	
	virtual void DoGetDrmInfoByType(_in_ uint32_t drm_info_bitmask, 
					_in_ DRM_INFO_BUFFERS  *p_drm_info_buffers);

	virtual void DoSetSublicenseIndex(_in_ uint8_t *sub_license_buffer, 
					_in_ unsigned int sub_license_size);
	DRM_VGC_CLIENT(_in_ TRACE_ASSOCIATION *p_parent);
	virtual ~DRM_VGC_CLIENT();

    protected:
	
	/*
	  enum for request type which is send to thread pool 
	*/
	enum DRM_CLIENT_REQUEST_TYPE
	{
	    E_REQ_TYPE_INVALID,
	    E_REQ_TYPE_CONFIGURE,
	    E_REQ_TYPE_DRM_PREAPRE_DONE,
	    E_REQ_TYPE_SET_BUFFERS,
	    E_REQ_TYPE_SET_CHUNK_PROPERTIES,
	    E_REQ_TYPE_PROCESS_CHUNK,
	    E_REQ_TYPE_UNCONFIGURE,
	    E_REQ_TYPE_DRM_FREE_DONE,
	    E_REQ_TYPE_GET_DRM_INFO,
	    E_REQ_TYPE_SET_SUB_LICENSE,
	    E_REQ_TYPE_LAST
	};

	struct CONFIGURE_PARAMS
	{
	    /* passing the pointer to the blob around, and not the data itself,
	       relay on item to hold the buffer  of data */
	    DRM_IDENTIFIER 	drm_identifier;
	    DRM_SESSION_MODE    drm_session_mode;
	};

	/* TBD */
	struct SET_BUFFER_PARAMS
	{
	    DeviceInstance src_device_instance;
	    DeviceInstance dest_device_instance;
	};

	struct PROCESS_CHUNK_PARAMS
	{
	    char 		*p_src;
	    char 		*p_intermediate;
	    char 		*p_dest;
	    unsigned int 	 num_bytes;
	    FLUSH_INFO           flush_info;
	    uint8_t 		*iv;
	    unsigned int 	 garbage_before;
	    unsigned int 	 garbage_after;
	};

	struct SUB_LICENSE_PARAMS
	{
	    uint8_t 	*sub_license_buffer;
	    unsigned int sub_license_size;
	};

	struct SET_CHUNK_PROPERTIES
	{
	    uint32_t 		part_of_chunk_bitmask;
	    DRM_CHUNK_POLARITY 	polarity;
	    bool 		dtcp_flag;
	};
	
	struct PREPARE_DONE
	{
	    MS_DRM_STATUS status;
	};

	struct GET_INFO_PARAMS
	{
	    uint32_t drm_info_bitmask;
	    DRM_INFO_BUFFERS  *p_drm_info_buffers;	
	};

	struct DRM_REQUEST
	{
	    DRM_CLIENT_REQUEST_TYPE type;
	    union
	    {
		CONFIGURE_PARAMS	configure_params;
		SET_BUFFER_PARAMS  	set_buffer_params;
		PROCESS_CHUNK_PARAMS 	process_chunk_params;
		SUB_LICENSE_PARAMS 	sub_license_params;
		GET_INFO_PARAMS         get_info_params;
		SET_CHUNK_PROPERTIES    set_chunk_properties;
		PREPARE_DONE            prepare_done;
	    }u;
	};

	struct DRM_RESPONSE
	{
	    MS_DRM_STATUS 	ms_drm_status;
	    OPERATION_INFO 	op_info;
	};


	static void DrmThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data);
	static void DrmEventMgrCallback(EVENTMGR_NFY_DATA nfy_data);
	static MS_DRM_STATUS ConvertDrmStatusToMsDRMStatus(_in_ VGC_DRM_STATUS  drm_status);
	static int32_t ConvertMSDrmSessionModeToDrmOperation(_in_ DRM_SESSION_MODE  drm_session_mode);
	static uint8_t ConvertDrmInfoTypeToMsInfoType(_in_ uint8_t info_type);
	static VGC_DRM_STATUS DRMErrorNotify(
	    _in_ VGC_DRM_HANDLE obj_handle);
	
	static VGC_DRM_STATUS DRMOperationNotifyCb(
	    _in_ VGC_DRM_HANDLE obj_handle, 
	    _in_ uint32_t operation_id,
	    _in_ uint32_t op_status, 
	    _in_ uint32_t cookie,
	    _in_ uint32_t dest_length,
	    _in_ uint8_t *next_iv );


	void SwitchToDrmWorkerThread(_in_ DRM_REQUEST *p_req);
	void SwitchToEventMgrThread(_in_ DRM_RESPONSE *p_response);

	
	void HandleConfigure(
	    DRM_IDENTIFIER drm_id,
	    DRM_SESSION_MODE drm_session_mode);
	
	void HandleDRMPrepareDone(MS_DRM_STATUS status);
	void HandleUnconfigure(void);
	void HandleDRMFreeDone();
	void HandleSetBuffers(
	    DeviceInstance src_device_instance,
	    DeviceInstance dest_device_instance);

	virtual VGC_DRM_STATUS DoSetOperationNotify(void);

	virtual void HandleSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
					      _in_ DRM_CHUNK_POLARITY polarity,
					      _in_ bool dtcp_flag);

	virtual void HandleProcessChunk(_in_ char *p_src,
					_in_ char *p_intermediate,
					_in_ char *p_dest,
					_in_ unsigned int num_bytes,
					_in_ FLUSH_INFO  *p_flush_info,
					_in_ uint8_t *iv,
					_in_ unsigned int garbage_before,
					_in_ unsigned int garbage_after);
	
	virtual void HandleGetDrmInfoByType(_in_ uint32_t drm_info_bitmask, 
					    _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers);
	
	void HandleSetSublicense(_in_ uint8_t *sub_license_buffer,
				 _in_ unsigned int sub_license_size);


	const char* DrmRequestToString(_in_ DRM_CLIENT_REQUEST_TYPE type);


	VGC_DRM_HANDLE  m_drm_handle;	
	uint8_t     	m_iv_buffer[16]; /* needed for copying the IVC from VGDRM in the done CB fo process chunk */ 
    private:	
    };
};
#endif /* __cplusplus */
#endif /* DRM_VGC_CLIENT_HPP */
