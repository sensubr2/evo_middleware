/*****************************************************************************\
  Copyright (C) 2016  : Cisco Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Cisco Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: DRM hardening client object header file
  \Description:

  ===========================================================================
  file:    $Workfile: drm_hardening_client .hpp $    $Revision: 1 $
  last change:    $Author: karmahar, mimurthy $    $Date: 11/03/16 11:00a $    $Modtime: 11/04/12 11:00a $

\*****************************************************************************/
#ifndef DRM_HARDENING_CLIENT_HPP
#define DRM_HARDENING_CLIENT_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

#include "vgc_drm_hardening.h"
#include "thread_pool.h"

#ifdef __cplusplus
}
#endif /* __cplusplus */
#ifdef __cplusplus

#include "drm_client.hpp"
#include "abrdownloader.hpp"

namespace MSCPP
{
#define MAX_URI_LENGTH     (4096)
#define MAX_METHOD_STRING  (12)
#define MAX_IV_BUFFER      (16)
#define MAX_IV_ASCII_BUFFER      (16 * 2 + 2) /* 16 bytes represented as ASCII is 16 * 2 bytes + 2 bytes for "0x" */
#define MAX_KEY_BUFFER     (16)

#define KEY_STRING    "#EXT-X-KEY"
#define METHOD_STRING "METHOD"
#define URI_STRING    "URI"
#define IV_STRING     "IV"

#define COMMA_SEPARATOR_STRING    ','
#define EQUALTO_SEPARATOR_STRING  '='
#define COLON_SEPARATOR_STRING    ':'
#define QUOTE_SEPARATOR_STRING    '"'

#define ABR_KEY_DOWNLOAD_TIMEOUT_IN_MILLI 10000
    
    typedef struct{
        char uri[MAX_URI_LENGTH+1];
        char method[MAX_METHOD_STRING+1];
        char iv[MAX_IV_ASCII_BUFFER+1];
        bool has_uri;
        bool has_method;
        bool has_iv;
    }DRM_KEY_TAG_INFO;

    class DRM_HARDENING_CLIENT : public DRM_CLIENT, private virtual NonCopyable
    {
    public:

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

        virtual void DoProcessChunk(_in_ char *p_src,
                                    _in_ char *p_intermediate,
                                    _in_ char *p_dest,
                                    _in_ unsigned int num_bytes,
                                    _in_ FLUSH_INFO   *p_flush_info,
                                    _in_ uint8_t *iv = 0);

        virtual void  DoProcessChunk(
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
            _in_ int           iv_len) ;

        virtual void DoCancelProcessChunk();

        virtual void DoSetBuffers(    _in_ char * srcAddress,
                                      _in_ uint32_t srcSize,
                                      _in_ DeviceInstance src_device_instance,
                                      _in_ char * destAddress,
                                      _in_ uint32_t destSize,
                                      _in_ DeviceInstance dest_device_instance); /* does need undo? */


        virtual void DoSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
                                          _in_ DRM_CHUNK_POLARITY polarity);

        virtual void DoSetLicenseInfoInfoByType(_in_ char **p_drm_string_array,
                                                _in_ int  *p_length_arry,
                                                _in_ int   drm_string_count);

        virtual void DoGetDrmInfoByType(_in_ uint32_t        drm_info_bitmask,
                                        _in_ DRM_INFO_BUFFERS   *p_drm_info_buffers);


        virtual void DoSetSublicenseIndex(_in_ uint8_t* sub_license_buffer,
                                          _in_ unsigned int sub_license_size);

        DRM_HARDENING_CLIENT(_in_ TRACE_ASSOCIATION *p_parent);
        virtual ~DRM_HARDENING_CLIENT();

        static MS_STATUS DeclareMemory(int num_instances);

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
            E_REQ_TYPE_SET_LICENSEINFO_BYTYPE ,
            E_REQ_TYPE_PROCESS_CHUNK,
            E_REQ_TYPE_UNCONFIGURE,
            E_REQ_TYPE_DRM_FREE_DONE,
            E_REQ_TYPE_GET_DRM_INFO,
            E_REQ_TYPE_SET_SUB_LICENSE,
            E_REQ_TYPE_CANCEL_PROCESS_CHUNK,
            E_REQ_TYPE_DECRYPT_DATA,
            E_REQ_TYPE_LAST
        };

        /*
          enum for ENC method
        */
        enum DRM_KEY_ENC_METHOD_TYPE
        {
            METHOD_AES_128,
            METHOD_LAST
        };



        struct HARDENING_DECRYPT_PARAMS
        {
            bool should_set_key;
        };
        

        struct DRM_REQUEST
        {
            DRM_CLIENT_REQUEST_TYPE type;
            union
            {
                CONFIGURE_PARAMS    configure_params;
                PROCESS_CHUNK_PARAMS    process_chunk_params;
                HARDENING_DECRYPT_PARAMS hardening_decrypt_params;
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

        static VGC_DRM_HARDENING_SERVICE ConvertDrmHardeningServiceTypeToVgcDrmType(_in_ DRM_HARDENING_SERVICE  hardening_service);

        static int32_t ConvertDrmAlgoTypeToVgcDrmType(_in_ DRM_ALGORITHM_TYPE  algo);


        void SwitchToDrmWorkerThread(_in_ DRM_REQUEST *p_req);
        void SwitchToEventMgrThread(_in_ DRM_RESPONSE *p_response);

        void HandleConfigure(
            _in_ DRM_HARDENING_SERVICE hardening_service,
            _in_ BUFFER_PARAMS buffer_params);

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

        void HandleProcessChunk(
            _in_ char *p_src,
            _in_ char *p_intermediate,
            _in_ char *p_dest,
            _in_ unsigned int num_bytes,
            _in_ FLUSH_INFO  *p_flush_info,
            _in_ uint8_t *iv_override,
            _in_ int           iv_len,
            _in_ char          **p_drm_string_array,
            _in_ int           *p_length_arry,
            _in_ int           drm_string_count,
            _in_ char*          p_key_uri,
            _in_ int           key_uri_len, 
            _in_ int    stream_id,
            _in_ uint32_t part_of_chunk_bitmask) ;

    
        void HandleGetDrmInfoByType(_in_ uint32_t drm_info_bitmask, 
                                    _in_ DRM_INFO_BUFFERS  *p_drm_info_buffers);

        void HandleSetSublicense(_in_ uint8_t *sub_license_buffer,
                                 _in_ unsigned int sub_license_size);

        void HandleCancelProcessChunk();

        const char* DrmRequestToString(_in_ DRM_CLIENT_REQUEST_TYPE type);

        static const char *AbrDownloaderNfyInfoTagToString(_in_ ABR_DOWNLOADER_NFY_INFO_TYPE    tag);

        typedef struct _ABR_KEY_DOWNLOADER_ENTRY{
            ABR_DOWNLOADER      *abr_downloader;
            void                *p_abr_downloader_inplace;
            ABR_DOWNLOAD_SESSION_TYPE   session_type;
            ABR_HTTP_HANDLE downloadHandle;
            char                *p_key_buffer;
            XULONG              media_key_buffer_length;
        }ABR_KEY_DOWNLOADER_ENTRY;

        /* TODO: For handling alternate audio case, probably we'll need parallel audio and video key sessions. 
		   Then we can create clearkey decrpytion context.
          clear key context will have: 
          1. session type ( audio or video) OR stream ID 
          2. stream ID 
          3. Any over-riden IV 
          4. m2m handle 
          5. URI that is set 
          7. Handle to key that is set.
          6, m2m handle 
          Assumption - stream ID 0 will have video... Others audios. Stream ID 0 is always selected. 
          If this assumption is changing then we need some logic to update stream IDs on video context also.
        */

        ABR_KEY_DOWNLOADER_ENTRY *m_abr_key_downloaded_entries;/*video & audio*/
        uint8_t         m_key_reader_object ; /* video & audio keys */
        VGC_DRM_HANDLE  m_drm_handle;
        VGC_DRM_HARDENING_SERVICE m_hardening_service_type;
        uint32_t m_key_handle; 

    private:

        DRM_KEY_TAG_INFO    m_key_info;
        uint8_t             m_iv_buffer[MAX_IV_BUFFER]; /* store the IV that should be passed to VGDRM after key download  */
        uint8_t             m_key_buffer[MAX_KEY_BUFFER];
        uint8_t             m_key_buffer_length;
        DRM_KEY_ENC_METHOD_TYPE         m_enc_method;
        uint8_t             m_stream_id;
        FLUSH_INFO  m_flush_info;
        
        char *m_p_src;
        unsigned int m_num_bytes;
        uint32_t m_part_of_chunk_bitmask;
        bool is_decryption_in_progress;
        bool m_is_key_set;

#ifdef TRACK_PADDING_IN_MS 
        uint32_t m_bytes_in_this_segment;
#endif 

        void       DoDecryption(bool set_key_reqd);

        MS_STATUS      HandleDecryption(bool set_key_reqd);

        MS_STATUS AllocateSetDownloaderEntries();

        static void ABRDownloaderNfyInfoCallback(ABR_DOWNLOADER_NFY_INFO *p_info);
        static void ABRDownloaderRaiseEventCallback(ABR_DOWNLOADER_EVENT_INFO *p_info);
        static MS_STATUS ParseExtKeyTag (char *metadata, DRM_KEY_TAG_INFO *key_info);

#ifdef DUMP_ENCRYPTED_DATA
        int enc_data_fd;
        unsigned int dec_segment_number;
#endif 
#ifdef DUMP_DECRYPTED_DATA 
        int dec_data_fd;
        unsigned int enc_segment_number;
#endif 
    };
};
#endif /* __cplusplus */
#endif /* DRM_HARDENING_CLIENT_HPP */
