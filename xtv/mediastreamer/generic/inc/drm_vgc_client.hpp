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

        virtual void DoConfigure(DRM_IDENTIFIER     drm_id,
                                 const char *       src_dev_name,
                                 uint32_t           src_base_offset,
                                 const char *       dest_dev_name,
                                 uint32_t           dest_base_offset,
                                 DRM_SESSION_MODE       drm_session_mode);

        virtual void DoConfigure(
            DRM_HARDENING_SERVICE hardening_service,
            DeviceInstance src_device_instance,
            DeviceInstance dest_device_instance);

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
                                    _in_ uint8_t *iv = 0);

        virtual void DoProcessChunk(
            _in_ unsigned char *p_buffer_source,
            _in_ char *p_intermediate,
            _in_ unsigned char *p_dest,
            _in_ unsigned int data_length,
            _in_ char          **p_drm_string_array,
            _in_ int           *p_length_arry,
            _in_ int           drm_string_count,
            _in_ char*          p_key_uri,
            _in_ int           key_uri_len, 
            _in_ int    streamId,
            _in_ FLUSH_INFO   *p_flush_info,
            _in_ uint32_t part_of_chunk_bitmask,
            _in_ char *iv,
            _in_ int  iv_len);

        virtual void DoCancelProcessChunk();

        virtual void DoSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
                                          _in_ DRM_CHUNK_POLARITY polarity);

        virtual void DoSetLicenseInfoInfoByType(_in_ char **p_drm_metadata_string_array,
                                                _in_ int  *p_length_arry,
                                                _in_ int   drm_metadata_string_count);

        virtual void DoGetDrmInfoByType(_in_ uint32_t drm_info_bitmask,
                                        _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers);

        virtual void DoSetSublicenseIndex(_in_ uint8_t *sub_license_buffer,
                                          _in_ unsigned int sub_license_size);
        DRM_VGC_CLIENT(_in_ TRACE_ASSOCIATION *p_parent);
        virtual ~DRM_VGC_CLIENT();

    protected:
        struct PROCESS_CHUNK_PARAMS
        {
            char        *p_src;
            char        *p_intermediate;
            char        *p_dest;
            unsigned int     num_bytes;
            FLUSH_INFO           flush_info;
            uint8_t *iv;
        };

        struct SUB_LICENSE_PARAMS
        {
            uint8_t     *sub_license_buffer;
            unsigned int sub_license_size;
        };

        struct SET_CHUNK_PROPERTIES
        {
            uint32_t part_of_chunk_bitmask;
            DRM_CHUNK_POLARITY polarity;
        };

        struct SET_LICENSE_INFO_BY_TYPE
        {
            char **p_drm_string_array;
            int  *p_length_arry;
            int  drm_string_count;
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
                CONFIGURE_PARAMS    configure_params;
                BUFFER_PARAMS   set_buffer_params;
                PROCESS_CHUNK_PARAMS    process_chunk_params;
                SUB_LICENSE_PARAMS  sub_license_params;
                GET_INFO_PARAMS         get_info_params;
                SET_CHUNK_PROPERTIES    set_chunk_properties;
                SET_LICENSE_INFO_BY_TYPE set_license_info_by_type;
                PREPARE_DONE            prepare_done;
            }u;
        };

        struct DRM_RESPONSE
        {
            MS_DRM_STATUS   ms_drm_status;
            OPERATION_INFO  op_info;
        };


        static void DrmThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data);
        static void DrmEventMgrCallback(EVENTMGR_NFY_DATA nfy_data);
        static MS_DRM_STATUS ConvertDrmStatusToMsDRMStatus(_in_ VGC_DRM_STATUS  drm_status);
        static int32_t ConvertMSDrmSessionModeToDrmOperation(_in_ DRM_SESSION_MODE  drm_session_mode);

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


        void HandleSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
                                      _in_ DRM_CHUNK_POLARITY polarity);

        void HandleSetLicenseInfoByType(_in_ char **p_drm_string_array,
                                        _in_ int  *p_length_arry,
                                        _in_ int   drm_string_count);

        void HandleProcessChunk(_in_ char *p_src,
                                _in_ char *p_intermediate,
                                _in_ char *p_dest,
                                _in_ unsigned int num_bytes,
                                _in_ FLUSH_INFO  *p_flush_info,
                                _in_ uint8_t *iv);

    
        void HandleGetDrmInfoByType(_in_ uint32_t drm_info_bitmask, 
                                    _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers);

        void HandleSetSublicense(_in_ uint8_t *sub_license_buffer,
                                 _in_ unsigned int sub_license_size);

        void HandleCancelProcessChunk();

        const char* DrmRequestToString(_in_ DRM_CLIENT_REQUEST_TYPE type);


        VGC_DRM_HANDLE  m_drm_handle;
        uint8_t         m_iv_buffer[16]; /* needed for copying the IVC from VGDRM in the done CB fo process chunk */
    private:
    };
};
#endif /* __cplusplus */
#endif /* DRM_VGC_CLIENT_HPP */
