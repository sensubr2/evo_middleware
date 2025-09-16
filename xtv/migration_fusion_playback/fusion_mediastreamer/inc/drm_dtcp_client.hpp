/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: DRM dtcp client object header file
  \Description:

  ===========================================================================
  file:    $Workfile: drm_dtcp_client.hpp $    $Revision: 1 $
  last change:    $Author: iharush $    $Date: 01/14/14 11:00a $   

\*****************************************************************************/
#ifndef DRM_DTCP_CLIENT_HPP
#define DRM_DTCP_CLIENT_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* /\* system include files *\/ */
/* #ifdef __cplusplus */
/* extern "C" */
/* { */
/* #endif /\* __cplusplus *\/ */
/* #include "drm_vgc_client.hpp" */
/* #include "vgc_drm_content.h" */
/* #include "vgc_drm.h" */
/* #include "thread_pool.h" */

/* #ifdef __cplusplus */
/* } */
/* #endif /\* __cplusplus *\/ */
/* #ifdef __cplusplus */

#include "drm_vgc_client.hpp"
#include "vgc_drm_content.h"
#include "vgc_drm.h"
#include "ms_types.h"

namespace MSCPP
{
    class DRM_DTCP_CLIENT : public DRM_VGC_CLIENT
    {
    public:       

	virtual void DoGetDrmInfoByType(_in_ uint32_t drm_info_bitmask, 
					_in_ DRM_INFO_BUFFERS  *p_drm_info_buffers);

	DRM_DTCP_CLIENT(_in_ TRACE_ASSOCIATION *p_parent);
	virtual ~DRM_DTCP_CLIENT();
	VGC_DRM_STATUS GetDTCPHeaderInfo();

    protected:
		
	static VGC_DRM_STATUS DRMOperationNotifyCb(
	    _in_ VGC_DRM_HANDLE obj_handle, 
	    _in_ uint32_t operation_id,
	    _in_ uint32_t op_status, 
	    _in_ uint32_t cookie,
	    _in_ uint32_t dest_length,
	    _in_ uint8_t *next_iv );
	
	virtual void HandleGetDrmInfoByType(_in_ uint32_t drm_info_bitmask, 
					    _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers);
	
	virtual void HandleSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
					      _in_ DRM_CHUNK_POLARITY polarity,
					      _in_ bool dtcp_flag);

	virtual VGC_DRM_STATUS DoSetOperationNotify(void);


	virtual void HandleProcessChunk(_in_ char *p_src,
					_in_ char *p_intermediate,
					_in_ char *p_dest,
					_in_ unsigned int num_bytes,
					_in_ FLUSH_INFO  *p_flush_info,
					_in_ uint8_t *iv,
					_in_ unsigned int garbage_before,
					_in_ unsigned int garbage_after);

	
	struct MS_DTCP_HEADER_INFO
	{
	    bool is_valid;
	    char dtcp_header_buf[DRM_CLIENT_DTCP_HEADER_LEN];
	    uint32_t dtcp_header_len;
	};
	
	MS_DTCP_HEADER_INFO m_dtcp_header_info;
    private:	
    };
};
/* #endif /\* __cplusplus *\/ */
#endif /* DRM_VGC_CLIENT_HPP */
