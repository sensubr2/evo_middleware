/*****************************************************************************\
  Copyright (C) 2016  : Cisco Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Cisco Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: karmahar, mimurthy    $Date: 11/4/2016    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

extern "C" {
/* project include files */
#include "ms_xdebug.h"

} // extern "C"

//#define TRACK_PADDING_IN_MS 1

//#define DUMP_ENCRYPTED_DATA 1

//#define DUMP_DECRYPTED_DATA 1

#include "ms_utils.hpp"
#include "ms_common.hpp"
#include "drm_hardening_client.hpp"
#include "memory_mgr.hpp"
using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DRM_HARDENING_CLIENT_FILE_ID, "DRM_HARDENING_CLIENT");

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
MS_STATUS DRM_HARDENING_CLIENT::Init(void)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("Init");
    VGC_DRM_STATUS  drm_status;
    MS_DRM_STATUS   ms_drm_status = MS_DRM_STATUS_OK;

    XDEBUG_TRACE1_0("In");

    drm_status = VGC_DRM_HARDENING_Init();

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);

    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
        MS_ASSERT_ZERO("Failed to init VGC_DRM_HARDENING");
        XERR_RAISE(ms_drm_status, MS_DRM_STATUS_ERROR);
    }

XDEBUG_EXIT_POINT:
    return ConvertMsDrmStatusToMsStatus(ms_drm_status);
}

/*===========================================================================*/
void DRM_HARDENING_CLIENT::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Term");
    VGC_DRM_STATUS  drm_status;
    MS_DRM_STATUS ms_drm_status = MS_DRM_STATUS_OK;
    
    drm_status =VGC_DRM_HARDENING_Term();

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);

    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
        MS_ASSERT_ZERO("Failed to terminate VGC_DRM");
    }
}

/*===========================================================================*/
DRM_HARDENING_CLIENT::DRM_HARDENING_CLIENT(_in_ TRACE_ASSOCIATION *p_parent) :
    DRM_CLIENT(p_parent),
    m_drm_handle(VGC_DRM_INVALID_OBJECT_HANDLE),
    m_hardening_service_type(VGC_DRM_HRDN_SERVICE_INVALID)
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_HARDENING_CLIENT_Construct");

    XDEBUG_TRACE1_0("In");

    /* TODO: Support for parallel downloads for audio and video keys is TBD. */
    m_key_reader_object = 1;

    memset(&m_key_info, 0, sizeof(DRM_KEY_TAG_INFO));

    if ( AllocateSetDownloaderEntries() == MS_STATUS_NO_MEMORY )
    {
        MS_ASSERT_ZERO("Failed to allocate memory for downloader entries");
    }

    m_is_key_set = false;

#ifdef DUMP_ENCRYPTED_DATA 
    enc_data_fd = 0;
    enc_segment_number = 0;
#endif 
#ifdef DUMP_DECRYPTED_DATA 
    dec_data_fd = 0;
    dec_segment_number =0;
#endif 
    XDEBUG_TRACE1_0("out");
}
/*===========================================================================*/
DRM_HARDENING_CLIENT::~DRM_HARDENING_CLIENT()
{
    XDEBUG_DEFINE_FUNC_INFO("DRM_HARDENING_CLIENT_destructur");

    XDEBUG_TRACE1_0("In");

    if (m_abr_key_downloaded_entries != NULL)
    {
        for (int i = 0;i<m_key_reader_object;i++)
        {
            /*call destructor for abr_downloader object*/
            if(m_abr_key_downloaded_entries[i].abr_downloader != NULL)
            {
                m_abr_key_downloaded_entries[i].abr_downloader->~ABR_DOWNLOADER();
            }
            /* free every allocated abr_downloader_inplace buffer */
            if(m_abr_key_downloaded_entries[i].p_abr_downloader_inplace != NULL)
            {
                MEMORY_MGR::free(m_abr_key_downloaded_entries[i].p_abr_downloader_inplace);
            }
        }

        MEMORY_MGR::free(m_abr_key_downloaded_entries);
        m_abr_key_downloaded_entries = NULL;
    }
    XDEBUG_TRACE1_0("out");
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoConfigure(DRM_IDENTIFIER     drm_id,
                                       const char *       src_dev_name,
                                       uint32_t           src_base_offset,
                                       const char *       dest_dev_name,
                                       uint32_t           dest_base_offset,
                                       DRM_SESSION_MODE       drm_session_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("DoConfigure");
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_CONFIGURE;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
                        op_info);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoSetBuffers(    _in_ char * srcAddress,
                                            _in_ uint32_t srcSize,
                                            _in_ DeviceInstance src_device_instance,
                                            _in_ char * destAddress,
                                            _in_ uint32_t destSize,
                                            _in_ DeviceInstance dest_device_instance)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetBuffers");
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_SET_BUFFERS;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
                        op_info);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoConfigure(
    DRM_HARDENING_SERVICE hardening_service,
    DeviceInstance src_device_instance,
    DeviceInstance dest_device_instance)

{
    XDEBUG_DEFINE_FUNC_INFO("DoConfigure");
    DRM_REQUEST req;
    XDEBUG_TRACE1_0("In");
    req.type = E_REQ_TYPE_CONFIGURE;
    /* we trust the caller that drm_id isn't on stuck, and will be held by the caller
       so we do here shallow copy of the pointer and not the real data. */
    req.u.configure_params.hardening_service = hardening_service;
    req.u.configure_params.buffer_params.src_device_instance = src_device_instance;
    req.u.configure_params.buffer_params.dest_device_instance = dest_device_instance;
    SwitchToDrmWorkerThread(&req);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoProcessChunk(_in_ char *p_src,
                                          _in_ char *p_intermediate,
                                          _in_ char *p_dest,
                                          _in_ unsigned int num_bytes,
                                          _in_ FLUSH_INFO   *p_flush_info,
                                          _in_ uint8_t *iv)
{
    XDEBUG_DEFINE_FUNC_INFO("DoProcessChunk");
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");
    op_info.type = E_DRM_OPERATION_PROCESS_CHUNK;;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
                        op_info);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoDecryption(_in_ bool set_key_reqd)
{
    XDEBUG_DEFINE_FUNC_INFO("DoDecryption");
    DRM_REQUEST req;
    XDEBUG_TRACE1_1("hMC=0x%x In", m_xcon);

    req.type = E_REQ_TYPE_DECRYPT_DATA;
    req.u.hardening_decrypt_params.should_set_key = set_key_reqd;
    SwitchToDrmWorkerThread(&req);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoProcessChunk(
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
    _in_ int           iv_len) 
{
    XDEBUG_DEFINE_FUNC_INFO("DoProcessChunk");
    DRM_REQUEST req;
    XDEBUG_TRACE1_1("hMC=0x%x In", m_xcon);

    req.type = E_REQ_TYPE_PROCESS_CHUNK;
    req.u.process_chunk_params.p_src = (char *)p_buffer_source;
    req.u.process_chunk_params.p_intermediate = p_intermediate;
    req.u.process_chunk_params.p_dest = (char *)p_dest;
    req.u.process_chunk_params.num_bytes = data_length;
    req.u.process_chunk_params.flush_info = *p_flush_info;
    req.u.process_chunk_params.iv = (uint8_t *)iv;
    req.u.process_chunk_params.iv_len = iv_len;
    req.u.process_chunk_params.p_drm_string_array = p_drm_string_array;
    req.u.process_chunk_params.p_length_arry = p_length_arry;
    req.u.process_chunk_params.drm_string_count = drm_string_count;
    req.u.process_chunk_params.stream_id = streamId;
    req.u.process_chunk_params.part_of_chunk_bitmask = part_of_chunk_bitmask;
    req.u.process_chunk_params.p_key_uri = p_key_uri;
    req.u.process_chunk_params.key_uri_len = key_uri_len;

    SwitchToDrmWorkerThread(&req);

}       
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoCancelProcessChunk()
{
    XDEBUG_DEFINE_FUNC_INFO("DoCancelProcessChunk");
    DRM_REQUEST req;
    XDEBUG_TRACE1_1("hMC=0x%x In", m_xcon);

    req.type = E_REQ_TYPE_CANCEL_PROCESS_CHUNK;
    SwitchToDrmWorkerThread(&req);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoSetChunkProperties(_in_ uint32_t part_of_chunk_bitmask,
                                                _in_ DRM_CHUNK_POLARITY polarity)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetChunkProperties");
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_SET_CHUNK_PROPERTIES;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
                        op_info);
}

/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoSetLicenseInfoInfoByType(_in_ char **p_drm_string_array,
                                                      _in_ int  *p_length_arry,
                                                      _in_ int   drm_string_count)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetLicenseInfoInfoByType");
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_SET_LICENSEINFO_BYTYPE;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
                        op_info);

}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoUnconfigure(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DoUnconfigure");
    DRM_REQUEST req;
    XDEBUG_TRACE1_1("hMC=0x%x In",m_xcon);

    req.type = E_REQ_TYPE_UNCONFIGURE;

    SwitchToDrmWorkerThread(&req);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoGetDrmInfoByType(_in_ uint32_t      drm_info_bitmask,
                                              _in_ DRM_INFO_BUFFERS *p_drm_info_buffers)
{
    XDEBUG_DEFINE_FUNC_INFO("DoGetDrmInfoByType");
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_GET_DRM_INFO;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
                        op_info);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DoSetSublicenseIndex(_in_ uint8_t* sub_license_buffer,
                                                _in_ unsigned int sub_license_size)
{
    XDEBUG_DEFINE_FUNC_INFO("DoSetSublicenseIndex");
    OPERATION_INFO       op_info;
    MS_ASSERT_ZERO("Should not be called for this DRM client!");

    op_info.type = E_DRM_OPERATION_SET_LICENSEINFO_BYTYPE;
    NotifyOperationDone(MS_DRM_STATUS_ERROR,
                        op_info);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::SwitchToDrmWorkerThread(_in_ DRM_REQUEST *p_req)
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
void DRM_HARDENING_CLIENT::SwitchToEventMgrThread(_in_ DRM_RESPONSE *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO("SwitchToEventMgrThread");
    XDEBUG_TRACE2_0("In");

    EVENTMGR::CallNfyFunc(DrmEventMgrCallback,
                          this,
                          p_response,
                          sizeof(*p_response));
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DrmEventMgrCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DrmEventMgrCallback");
    DRM_RESPONSE    *p_response;
    DRM_HARDENING_CLIENT    *p_vgc_drm;
    XDEBUG_TRACE2_0("IN");

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size ==
              sizeof(DRM_RESPONSE));

    p_response  = (DRM_RESPONSE*)nfy_data.data.nfy_requested_data.p_arg;
    /* this functoin is static (clbk)but needs this object,
       so we're getting it in the user data*/
    p_vgc_drm = (DRM_HARDENING_CLIENT*)nfy_data.data.nfy_requested_data.p_user_data;
    MS_XERR_AB(p_vgc_drm != XNULL);

    p_vgc_drm->NotifyOperationDone(p_response->ms_drm_status,
                                   p_response->op_info);
XDEBUG_EXIT_POINT:
    return;
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::DrmThreadPoolCallback(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DrmThreadPoolCallback");
    DRM_REQUEST *p_req;
    DRM_HARDENING_CLIENT    *p_vgc_drm;
    XDEBUG_TRACE2_0("IN");

    p_vgc_drm = (DRM_HARDENING_CLIENT*)nfy_data.nfy_requested_data.p_user_data;

    /* Sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.nfy_requested_data.arg_size ==
              sizeof(DRM_REQUEST));

    p_req = (DRM_REQUEST*)nfy_data.nfy_requested_data.p_arg;

    switch (p_req->type)
    {
    case E_REQ_TYPE_CONFIGURE:
        p_vgc_drm->HandleConfigure(p_req->u.configure_params.hardening_service,
                                   p_req->u.configure_params.buffer_params);
        break;
    case E_REQ_TYPE_PROCESS_CHUNK:
        p_vgc_drm->HandleProcessChunk(p_req->u.process_chunk_params.p_src,
                                      p_req->u.process_chunk_params.p_intermediate,
                                      p_req->u.process_chunk_params.p_dest,
                                      p_req->u.process_chunk_params.num_bytes,
                                      &(p_req->u.process_chunk_params.flush_info),
                                      p_req->u.process_chunk_params.iv,
                                      p_req->u.process_chunk_params.iv_len, 
                                      p_req->u.process_chunk_params.p_drm_string_array,
                                      p_req->u.process_chunk_params.p_length_arry,
                                      p_req->u.process_chunk_params.drm_string_count,
                                      p_req->u.process_chunk_params.p_key_uri,
                                      p_req->u.process_chunk_params.key_uri_len, 
                                      p_req->u.process_chunk_params.stream_id,
                                      p_req->u.process_chunk_params.part_of_chunk_bitmask);
        break;
    case E_REQ_TYPE_UNCONFIGURE:
        p_vgc_drm->HandleUnconfigure();
        break;
    case E_REQ_TYPE_DECRYPT_DATA:
        p_vgc_drm->HandleDecryption(p_req->u.hardening_decrypt_params.should_set_key);
		break;
    case E_REQ_TYPE_CANCEL_PROCESS_CHUNK:
    case E_REQ_TYPE_DRM_PREAPRE_DONE:
    case E_REQ_TYPE_SET_CHUNK_PROPERTIES:
    case E_REQ_TYPE_SET_LICENSEINFO_BYTYPE:
    case E_REQ_TYPE_DRM_FREE_DONE:
    case E_REQ_TYPE_GET_DRM_INFO:
    case E_REQ_TYPE_SET_SUB_LICENSE:
    case E_REQ_TYPE_SET_BUFFERS:
    case E_REQ_TYPE_INVALID:
    case E_REQ_TYPE_LAST:
        MS_ASSERT("invalid request type");
        break;
    }
}
/*===========================================================================*/
MS_STATUS DRM_HARDENING_CLIENT::ParseExtKeyTag (char *metadata, DRM_KEY_TAG_INFO *key_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ParseExtKeyTag");

    MS_STATUS status = MS_STATUS_OK;
    int counter = 0;

    XDEBUG_TRACE1_0("In");

    if(0 == strncmp(metadata, KEY_STRING, strlen(KEY_STRING)))  
    {
        /* Check for colon separator */
        while(*metadata++ != COLON_SEPARATOR_STRING){}

        /* parse for method attribute */
        if(strstr(metadata, METHOD_STRING))
        {
            key_info->has_method = true;

            /* Check for equalto separator */
            while(*metadata++ != EQUALTO_SEPARATOR_STRING){}

            counter=0;
            /* Read method string until EOL or comma delimier */
            while((*metadata)&&(*metadata != COMMA_SEPARATOR_STRING))
            {
                key_info->method[counter++] = *metadata++;
            }
            key_info->method[counter] = '\0';

            /* Parse for uri attribute */
            if(*metadata++ && strstr(metadata, URI_STRING))
            {
                key_info->has_uri = true;

                /* Check for quote separator */
                while(*metadata++ != QUOTE_SEPARATOR_STRING){}

                counter=0;
                /* Read URI string until EOL or comma delimier */

                while((*metadata)&&(*metadata != QUOTE_SEPARATOR_STRING))
                {
                    key_info->uri[counter++] = *metadata++;
                }
                key_info->uri[counter] = '\0';

                while((*metadata)&&(*metadata != COMMA_SEPARATOR_STRING))
                {
                    metadata++;
                }

                /* Parse for IV attribute */
                if(*metadata++ && strstr(metadata, IV_STRING))
                {
                    key_info->has_iv = true;

                    /* Check for equalto seperator */
                    while(*metadata++ != EQUALTO_SEPARATOR_STRING){}

                    counter=0;
                    /* Read IV string until EOL or comma delimier */
                    while((*metadata)&&(*metadata != COMMA_SEPARATOR_STRING)){
                        key_info->iv[counter++] = *metadata++;
                    }
                    key_info->iv[counter] = '\0';
                }
            }
        }
    }
    else
    {
        XDEBUG_ERR1_0("no ext-x-key tag found!!");
        status = MS_STATUS_ERROR;
    }

    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_0("this is the parsed EXT-X-KEY tag:");
        if(key_info->has_method)
        {
            XDEBUG_TRACE1_1("method: %s", &key_info->method[0]);
        }
        else
        {
            XDEBUG_TRACE1_0("Method attribute not present");
        }
        if(key_info->has_uri)
        {
            XDEBUG_TRACE1_1("URI: %s", &key_info->uri[0]);
        }
        else
        {
            XDEBUG_TRACE1_0("URI attribute not present");
        }
        if(key_info->has_iv)
        {
            XDEBUG_TRACE1_1("IV as extracted from tag: %s", &key_info->iv[0]);
        }
        else
        {
            XDEBUG_TRACE1_0("IV attribute not present as part of tag");
        }
    }
    return status;
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::HandleConfigure(
    _in_ DRM_HARDENING_SERVICE hardening_service,
    _in_ BUFFER_PARAMS buffer_params)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigure");
    MS_DRM_STATUS       ms_drm_status = MS_DRM_STATUS_OK;
    VGC_DRM_STATUS      drm_status = VGC_DRM_STATUS_OK;
    MS_DRM_STATUS       ms_drm_delete_status = MS_DRM_STATUS_OK;
    DRM_RESPONSE    drm_response;
    VGC_DRM_HARDENING_CONTENT_PARAMS cdi_device_instance_params;

    cdi_device_instance_params.src_device_instance = buffer_params.src_device_instance; 
    cdi_device_instance_params.dest_device_instance = buffer_params.dest_device_instance;
    cdi_device_instance_params.version = 0;/* This is a place holder for now */

    XDEBUG_TRACE1_1("xcon=0x%x In", m_xcon);

    /* 1. Create a DRM object. The object is represented using the object handle */
    drm_status = VGC_DRM_HARDENING_CreateObject(&m_drm_handle);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
        XDEBUG_ERR1_2("xcon=0x%x Failed to create object, drm status = %d", m_xcon, drm_status);
        MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

    /* 2. Set service to clerakey  */
    m_hardening_service_type = ConvertDrmHardeningServiceTypeToVgcDrmType(hardening_service);   
    XDEBUG_TRACE1_2("successfully created hardening object, handle=%u, going to set service = %d", m_drm_handle, m_hardening_service_type);
    drm_status = VGC_DRM_HARDENING_SetService(m_drm_handle, m_hardening_service_type);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
        XDEBUG_ERR1_2("xcon=0x%x Failed to set hardening service type, drm status = %d", m_xcon, drm_status);
        MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

    /* 3. Set CDI device instance  */
    drm_status = VGC_DRM_HARDENING_SetContentProperties(m_drm_handle, &cdi_device_instance_params);
    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
        XDEBUG_ERR1_2("xcon=0x%x Failed to set device instance, drm status = %d", m_xcon, drm_status);
        MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

    /* 4. Prepare service */
    drm_status = VGC_DRM_HARDENING_PrepareService(m_drm_handle);
    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
        XDEBUG_ERR1_2("xcon=0x%x Failed to prepare hardening service, drm status = %d", m_xcon, drm_status);
        MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }

XDEBUG_EXIT_POINT:
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
        if (m_drm_handle != VGC_DRM_INVALID_OBJECT_HANDLE)
        {
            drm_status = VGC_DRM_HARDENING_DestroyObject(m_drm_handle);

            ms_drm_delete_status = ConvertDrmStatusToMsDRMStatus(drm_status);
            if (ms_drm_delete_status != MS_DRM_STATUS_OK)
            {
                XDEBUG_ERR1_2("xcon=0x%x Failed to destroy DRM hardening object, status = %d", m_xcon, drm_status);
            }
        }
    }

    drm_response.ms_drm_status = ms_drm_status;
    drm_response.op_info.type = E_DRM_OPERATION_CONFIGURE;
    /* The params returned are "hard-coded" in DRM H file. 
       If there's a requirement in the future to enhance this function then 
       DRM should give updated H file*/
    drm_response.op_info.u.configure_op_info.alignment = 1;
    drm_response.op_info.u.configure_op_info.quantum_size_bytes = VGC_DRM_HARDENING_ENCRYPTION_BLOCK_SIZE;
    drm_response.op_info.u.configure_op_info.chunk_size_min_bytes = VGC_DRM_HARDENING_ENCRYPTION_BLOCK_SIZE;
    drm_response.op_info.u.configure_op_info.inplace_supported = true;
    drm_response.op_info.u.configure_op_info.chunk_size_max_bytes = 10485760; /* 10MB*/
    drm_response.op_info.u.configure_op_info.is_polarity_needed = false;

    SwitchToEventMgrThread(&drm_response);
}

/*===========================================================================*/
void DRM_HARDENING_CLIENT::HandleUnconfigure(void)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUnconfigure");
    VGC_DRM_STATUS      drm_status;
    MS_DRM_STATUS       ms_drm_status = MS_DRM_STATUS_OK;
    DRM_RESPONSE    drm_response;

    XDEBUG_TRACE1_1("xcon=0x%x In",m_xcon);

    /* 1. Unset the keys that have been set. */
    if (m_is_key_set)
    {
        XDEBUG_TRACE1_2("unsetting clearkey for hardening handle = %u, key handle = %u", m_drm_handle, m_key_handle);
        drm_status = VGC_DRM_HARDENING_UnsetClearKey(m_drm_handle, m_key_handle);
        ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
        if (ms_drm_status != MS_DRM_STATUS_OK)
        {
            XDEBUG_ERR1_2("xcon=0x%x Failed to unset clear key, drm status = %d", m_xcon, drm_status);
        }
        else
        {
            XDEBUG_TRACE1_1("unset clearkey done, hardening handle = %u", m_drm_handle);
            m_is_key_set = false;
        }
    }

    /* 2. destroy object */
    drm_status = VGC_DRM_HARDENING_DestroyObject(m_drm_handle);
    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
        XDEBUG_ERR1_2("xcon=0x%x Failed to destroy DRM hardening object, status = %d", m_xcon, drm_status);
    }

    drm_response.ms_drm_status = ms_drm_status;
    drm_response.op_info.type = E_DRM_OPERATION_UNCONFIGURE;
    SwitchToEventMgrThread(&drm_response);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::HandleProcessChunk(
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
    _in_ uint32_t part_of_chunk_bitmask) 
{
    XDEBUG_DEFINE_FUNC_INFO("HandleProccessChunk");
    XDEBUG_TRACE1_1("xcon = 0x%x In",m_xcon);
    DRM_RESPONSE     drm_response;
    MS_STATUS status = MS_STATUS_OK;
    int download_key_uri = 0;
    DRM_KEY_TAG_INFO   key_info;
    ABR_ISSUE_HTTP_REQUEST_INFO    issue_http_request_info;


    /* here the flow is:
	   1. get the metadata strings 
       2. parse and find out the method, URI, IV 

	   3. Check method attribute. 
	   3A. if method is NONE, return with preprocessing not done 
	   3B. If method is anything other than AES-128, return with error.
	   3C. if metohd is AES-128, goto step 4.
    
	   4. Is key URL dowload and key set ? 
	   4A if yes -- decrypt as in step 5. 
	   4B. if no -- get and download URL and then set it and goto step 5.

	   5. when decrypting: 
	   5A. if first section, give IV:
	   5A1. If override is present, give that. Else take the parsed IV and give 
	   5B.  if middle or last then dont give IV
	   5C. if last give the padding type.
	*/


    XDEBUG_TRACE1_5("p_src = %x num_bytes = %d iv override len=%d streamID=%d chunk flags=%x", p_src, num_bytes, iv_len, stream_id, part_of_chunk_bitmask);

    XDEBUG_TRACE1_1("drm_string_count = %d", drm_string_count);
    for(int i=0;i<drm_string_count;i++)
    {
        XDEBUG_TRACE1_1("drm_string = %s", p_drm_string_array[i]);
    }

    XDEBUG_TRACE1_2("full URI len = %d full URI = %s", key_uri_len, p_key_uri);
    if ((drm_string_count>0 ) && (p_drm_string_array))
    {
        /*
         * Parse the EXT-X-KEY tag from the proprocessInfo
         * If EXT-X-KEY tag found then parse the key URI & METHOD,  and copy the stream ID & IV
         */
        memset(&key_info, 0, sizeof(DRM_KEY_TAG_INFO));

        status = ParseExtKeyTag((char *)p_drm_string_array[0], &key_info);


        if (status == MS_STATUS_OK )
        {
            /*
             * compare the existing key URI with new key URI and update it
             * if new key URI is different then previous then download the new key
             */
            if (m_key_info.has_uri)
            {
                if (key_info.has_uri)
                {
                    XDEBUG_TRACE1_1("present key URI set  = %s", m_key_info.uri);
                    XDEBUG_TRACE1_1("new key URI = %s", key_info.uri);

					/* TODO: Need to work out the full key URI by getting the playlist URI from ABR. 
					   for now the full key URI is retried from ABRSRC through handlekeyURIchange callback.  */

                    XDEBUG_TRACE1_0("over-riding URI with full URI");
                    memcpy(key_info.uri, p_key_uri, key_uri_len+1);
                    XDEBUG_TRACE1_1("new new key URI = %s", key_info.uri);

                    /* commpare the existing key URI with new key URI and update it  */
                    if(strcmp(m_key_info.uri,key_info.uri) != 0)
                    {
                        XDEBUG_TRACE1_0("new key URI, will download");
                        memcpy(m_key_info.uri, key_info.uri, key_uri_len+1);
                        download_key_uri = 1;
                    }
                }

                if (key_info.has_iv )
                {
                    strcpy(m_key_info.iv, key_info.iv);
                }
                if (key_info.has_method)
                {
                    /* TODO: assert that method is supported one */
                    strcpy(m_key_info.method, key_info.method);
                }
            }
            else /* first time parsing a URL, no prev information. */
            {
                if (key_info.has_uri)
                {
					/* TODO: Need to work out the full key URI by getting the playlist URI from ABR. 
					   for now the full key URI is retried from ABRSRC through handlekeyURIchange callback.  */
                    XDEBUG_TRACE1_0("over-riding URI with full URI");
                    memcpy(key_info.uri, p_key_uri, key_uri_len+1);
                    XDEBUG_TRACE1_1("new new key URI = %s", key_info.uri);
                    memcpy((DRM_KEY_TAG_INFO *)&m_key_info, (DRM_KEY_TAG_INFO *)&key_info, sizeof (key_info));
                    download_key_uri = 1;
                }
            }
        }
        else
        {
            XDEBUG_ERR1_1("status is not OK, error in parsing", status);
            MS_XERR_AB(status == MS_STATUS_OK);
        }
    }
    
    /* prepare the IV */
    if( iv_len != 0 )
    {
        XDEBUG_TRACE1_1("using override IV of length = %d", iv_len);
        MS_XERR_AB(iv_len == 16);
        memcpy(m_iv_buffer, iv_override, iv_len);
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        char                iv_title[64];
        sprintf(iv_title, "---- iv from override  ----");

        MSUTILS_PrintPacket(iv_title,
                            (char *)m_iv_buffer,
                            MAX_IV_BUFFER);
#endif 
    }
    else
    {
        /* TODO : IF IV is not there in over-ride but in the parsed tag, then we need to call MSUTILS_AsciiToHex() and store IV */
        MS_ASSERT_ZERO("parsed IV from tag is not enabled for use in this CODE yet");
    }

	/* save the decryption params */
    m_flush_info = *p_flush_info;
    m_p_src = p_src;
    m_num_bytes = num_bytes;
    m_part_of_chunk_bitmask = part_of_chunk_bitmask;


    /*
     * start key download 
     */
    if (download_key_uri) 
    {
        XDEBUG_TRACE1_0("context saved, decryption sequence will continue after key download");
        if (MSUTILS::SafeStringCopy(issue_http_request_info.url, (char *) m_key_info.uri, MAX_URI_LENGTH+1) == false)
        {
            XDEBUG_ERR1_1("Length of objectURI is greater than allowed (max  %d). Returning error", MAX_URI_LENGTH);
            /* TODO: return error from here. */
        }
        else
        {
            is_decryption_in_progress = true;

            issue_http_request_info.context = this;
            issue_http_request_info.start_position = 0;
            issue_http_request_info.request_size = 16; //? to be removed. 
            issue_http_request_info.content_encoding = (HttpCompressionRequirement)0;
            issue_http_request_info.is_pointer_file = XTRUE;
            issue_http_request_info.is_iframe_trickplay = XFALSE;
            issue_http_request_info.timeout = ABR_KEY_DOWNLOAD_TIMEOUT_IN_MILLI;
            m_abr_key_downloaded_entries[0].abr_downloader->IssueHttpRequest(&issue_http_request_info);
        }
    }
    else
    {
        is_decryption_in_progress = true;

        XDEBUG_TRACE1_0("no need to download key URL as it is already set, continueing with decrpyt");

        HandleDecryption(false);
    }


XDEBUG_EXIT_POINT:
    /* only error notification should be sent from here, in success case either key download or decrpytion will happen */
    if (status != MS_STATUS_OK )
    {
        is_decryption_in_progress = false;
        drm_response.op_info.type = E_DRM_OPERATION_PROCESS_CHUNK;
        drm_response.op_info.u.chunk_processed_info.chunk_size = 0;
        drm_response.op_info.u.chunk_processed_info.p_iv = NULL;
        drm_response.ms_drm_status = MS_DRM_STATUS_ERROR;
        /* switch back to event mgr in order to call cb to filter */
        SwitchToEventMgrThread(&drm_response);
    }
}
/*===========================================================================*/
MS_STATUS DRM_HARDENING_CLIENT::HandleDecryption(bool set_key_reqd)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDecryption");
    XDEBUG_TRACE1_1("xcon = 0x%x In",m_xcon);
    VGC_DRM_STATUS      drm_status;
    MS_DRM_STATUS       ms_drm_status = MS_DRM_STATUS_OK;
    DRM_RESPONSE     drm_response;
    uint32_t decrypted_len = 0;
    uint32_t subsample_flags = VGC_DRM_SUBSAMPLE_FLAGS_NONE;;

    uint8_t *iv_buf_to_pass = NULL;


    if (m_flush_info.should_flush == true)
    {
        /*Assigning the m_p_flush_buffer_address the buffer address which needs to be flush once process chunk returns */
        MSUTILS::FlushAllPagesContainingGivenBuffer(m_flush_info.p_buffer_address, m_flush_info.length);
    }

    /*TODO: Take the algorithm type as a configuration param*/

    if(set_key_reqd)
    {
        if (m_is_key_set)
        {
            XDEBUG_TRACE1_2("unsetting clearkey for hardening handle = %u, key handle = %u", m_drm_handle, m_key_handle);
            drm_status = VGC_DRM_HARDENING_UnsetClearKey(m_drm_handle, m_key_handle);
            ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
            if (ms_drm_status != MS_DRM_STATUS_OK)
            {
                XDEBUG_ERR1_2("xcon=0x%x Failed to unset clear key, drm status = %d", m_xcon, drm_status);
                MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
            }
            else
            {
                XDEBUG_TRACE1_1("unset clearkey done, hardening handle = %u", m_drm_handle);
                m_is_key_set = false;
            }

        }
        
        XDEBUG_TRACE1_1("setting clearkey for handle = %u, algorithm = VGC_DRM_ALGORITHM_TYPE_AES_CBC_PKCS7", m_drm_handle);
        drm_status = VGC_DRM_HARDENING_SetClearKey(m_drm_handle, VGC_DRM_ALGORITHM_TYPE_AES_CBC_PKCS7, m_key_buffer, &m_key_handle);
        ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
        if (ms_drm_status != MS_DRM_STATUS_OK)
        {
            XDEBUG_ERR1_2("xcon=0x%x Failed to set clear key, drm status = %d", m_xcon, drm_status);
            MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
        }
        else
        {
            m_is_key_set = true;
            XDEBUG_TRACE1_1("set clearkey done, key handle = %d", m_key_handle);
        }
    }
    else
    {
        XDEBUG_TRACE1_2("not setting key as it is set, key  handle = %u = 0x%x", m_key_handle, m_key_handle);
        drm_status = VGC_DRM_STATUS_OK;
    }

    /* prepare the chunk flags  */  
    if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_MIDDLE)
    {
        subsample_flags = VGC_DRM_SUBSAMPLE_FLAGS_NONE;
        XDEBUG_TRACE1_0("flag +=VGC_DRM_SUBSAMPLE_FLAGS_NONE");
    }
    if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_FIRST)
    {
        subsample_flags |= VGC_DRM_SUBSAMPLE_FLAGS_FIRST;
        XDEBUG_TRACE1_0("flag +=VGC_DRM_SUBSAMPLE_FLAGS_FIRST");
    }
    if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_LAST)
    {
        XDEBUG_TRACE1_0("flag +=VGC_DRM_SUBSAMPLE_FLAGS_LAST");
        subsample_flags |= VGC_DRM_SUBSAMPLE_FLAGS_LAST;
    }

	/* prepare the IV */
    if (subsample_flags & VGC_DRM_SUBSAMPLE_FLAGS_FIRST)
    {
        XDEBUG_TRACE1_0("passing IV to DRM");           
        iv_buf_to_pass = &m_iv_buffer[0];
    }
    else
    {
        XDEBUG_TRACE1_0("not first part of segment, not passing IV");           
    }

#ifdef TRACK_PADDING_IN_MS 
    if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_FIRST)
    {
        XDEBUG_TRACE1_0("first part, making size as equal to m_num_bytes");
        m_bytes_in_this_segment = m_num_bytes;

#ifdef DUMP_ENCRYPTED_DATA 
        enc_data_fd = 0;
        char enc_filename[100] = "";
        enc_segment_number++;
        sprintf(enc_filename, "/NDS/bin/enc_seg_%u.ts", enc_segment_number);
        enc_data_fd = open(enc_filename, O_RDWR|O_CREAT);
        // need to check status and print filename here 
        XDEBUG_TRACE1_1("DUMP_ENCRYPTED_DATA  file_fd is %d ", enc_data_fd);

        int res = 0;
        res = write(enc_data_fd, m_p_src, m_num_bytes);
        XDEBUG_TRACE1_1("DUMP_ENCRYPTED_DATA %d bytes were writen to the file from first section", res);
#endif 
    }   
    else // not first 
    {
        // see if middle 
        if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_MIDDLE)
        {
            XDEBUG_TRACE1_0("not first part, middle part adding m_num_bytes to length");
            m_bytes_in_this_segment  += m_num_bytes;

#ifdef DUMP_ENCRYPTED_DATA 
            int res = 0;
            res = write(enc_data_fd, m_p_src, m_num_bytes);
            XDEBUG_TRACE1_1("DUMP_ENCRYPTED_DATA %d bytes were writen to the file from middle section", res);
#endif 
        }   
        else if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_LAST)
        {
            XDEBUG_TRACE1_0("not first part, not middle part, but last part adding m_num_bytes to length");
            m_bytes_in_this_segment  += m_num_bytes;
        }       
    }
    XDEBUG_TRACE1_1("bytes in segment so far = %u", m_bytes_in_this_segment);

    if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_LAST)
    {
        char                title[64];
        sprintf(title, "---- encrypted data last 32 bytes ----");

        MSUTILS_PrintPacket(title,
                            (char *)m_p_src + m_num_bytes - 32,
                            32);

#ifdef DUMP_ENCRYPTED_DATA 
        int res = 0;
        res = write(enc_data_fd, m_p_src, m_num_bytes);
        XDEBUG_TRACE1_1("DUMP_ENCRYPTED_DATA %d bytes were wrriten to the file from last section", res);
        XDEBUG_TRACE1_0("DUMP_ENCRYPTED_DATA calling fsync on the dump file");
        fsync(enc_data_fd);
        XDEBUG_TRACE1_0("DUMP_ENCRYPTED_DATA calling close on the dump file");
        close(enc_data_fd);
#endif 
    }       
#endif 

    XDEBUG_TRACE1_3("going to call decrypt source = 0x%x, data length = %d subsample flags=%x", m_p_src, m_num_bytes, subsample_flags);
    drm_status = VGC_DRM_HARDENING_GenericHardwareDecrypt(m_drm_handle,
                                                          m_key_handle, 
                                                          (uint8_t *)m_p_src, 
                                                          m_num_bytes, 
                                                          iv_buf_to_pass,        
                                                          subsample_flags, 
                                                          (uint8_t *)       m_p_src, 
                                                          &decrypted_len);

    ms_drm_status = ConvertDrmStatusToMsDRMStatus(drm_status);
    if (ms_drm_status != MS_DRM_STATUS_OK)
    {
        XDEBUG_ERR1_2("xcon=0x%x Failed to decrypt data, drm status = %d", m_xcon, drm_status);
        MS_XERR_AB(ms_drm_status == MS_DRM_STATUS_OK);
    }
    else
    {
        XDEBUG_TRACE1_1("decryption done, decrypted data length = %d", decrypted_len);
    }

    if (m_flush_info.should_flush == true)
    {
        /*Assigning the m_p_flush_buffer_address the buffer address which needs to be flush once process chunk returns */
        MSUTILS::FlushAllPagesContainingGivenBuffer(m_flush_info.p_buffer_address, decrypted_len);
    }

#ifdef TRACK_PADDING_IN_MS 
    if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_LAST)
    {
        uint32_t remainder = m_bytes_in_this_segment % 188;
        XDEBUG_TRACE1_1("last part decrypted, remainder = %u", remainder);
        XDEBUG_TRACE1_1("last part decrypted, new decrypted len = %u", decrypted_len);
        char                title[64];
        sprintf(title, "---- decrypted data last 32 bytes ----");

        MSUTILS_PrintPacket(title,
                            (char *)m_p_src + m_num_bytes - 32,
                            32);
    }

#ifdef DUMP_DECRYPTED_DATA 
    if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_FIRST)
    {
        dec_data_fd = 0;
        char dec_filename[100] = "";
        dec_segment_number++;
        sprintf(dec_filename, "/NDS/bin/dec_seg_%u.ts", dec_segment_number);
        dec_data_fd = open(dec_filename, O_RDWR|O_CREAT);
        // need to check status and print filename here 
        XDEBUG_TRACE1_1("DUMP_DECRYPTED_DATA  file_fd is %d ", dec_data_fd);

        int res = 0;
        res = write(dec_data_fd, m_p_src, m_num_bytes);
        XDEBUG_TRACE1_1("DUMP_DECRYPTED_DATA  %d bytes were wrriten to the file from first section", res);
    }   
    else // not first 
    {
        // see if middle 
        if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_MIDDLE)
        {
            int res = 0;
            res = write(dec_data_fd, m_p_src, m_num_bytes);
            XDEBUG_TRACE1_1("DUMP_DECRYPTED_DATA  %d bytes were wrriten to the file from middle section", res);
        }       
        else if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_LAST)
        {
            int res = 0;
            res = write(dec_data_fd, m_p_src, m_num_bytes);
            XDEBUG_TRACE1_1("DUMP_DECRYPTED_DATA %d bytes were wrriten to the file from last section, with padding", res);
        }
    }
    if(m_part_of_chunk_bitmask & DRM_PART_OF_CHUNK_LAST)
    {
        XDEBUG_TRACE1_0("DUMP_DECRYPTED_DATA calling fsync on the dump file");
        fsync(dec_data_fd);
        XDEBUG_TRACE1_0("DUMP_DECRYPTED_DATA calling close on the dump file");
        close(dec_data_fd);
    }
#endif          
#endif 

XDEBUG_EXIT_POINT:
    is_decryption_in_progress = false;
    drm_response.op_info.type = E_DRM_OPERATION_PROCESS_CHUNK;
    drm_response.op_info.u.chunk_processed_info.chunk_size = decrypted_len;
    drm_response.op_info.u.chunk_processed_info.p_iv = NULL;
    drm_response.ms_drm_status = ms_drm_status;
    /* switch back to event mgr in order to call cb to filter */
    SwitchToEventMgrThread(&drm_response);
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::ABRDownloaderNfyInfoCallback(ABR_DOWNLOADER_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ABRDownloaderNfyInfoCallback");
    DRM_HARDENING_CLIENT *p_drm_hardening_client = (DRM_HARDENING_CLIENT *)p_info->userdata;
    NET_LAYER::NETWORK_HEADER    header;
    NET_LAYER::NETWORK_HEADER   *p_header=NULL;
    DRM_RESPONSE    drm_response;

    XDEBUG_TRACE1_2("In: Downloadhandle=%x and p_info->tag = %s",p_info->downloadHandle,AbrDownloaderNfyInfoTagToString(p_info->tag));

    switch(p_info->tag)
    {
    case E_ABR_DOWNLOADER_NFY_TYPE_SESSION_OPENED:
        XDEBUG_TRACE1_0("session opened");
        break;

    case E_ABR_DOWNLOADER_NFY_TYPE_SESSION_CLOSED:
        XDEBUG_TRACE1_0("session closed");
        break;
    case E_ABR_DOWNLOADER_NFY_TYPE_HTTP_REQUEST_DONE:
        XDEBUG_TRACE1_0("http request done");

        /* parse the header and start download the key data */
        header.m_type = NET_LAYER::E_NETWORK_HEADER_RESPONSE_CODE;
        p_header = p_drm_hardening_client->m_abr_key_downloaded_entries[0].abr_downloader->m_network_headers.Find(&header);
        if (p_header != NULL)
        {
            XDEBUG_TRACE1_1("found response code in the http response = %d",p_header->u.m_response_status_code);
            XDEBUG_TRACE1_1("p_info->u.response_received.content_length = %d",p_info->u.response_received.content_length);
            XDEBUG_TRACE1_1("p_info->u.response_received.status_code = %d",p_info->u.response_received.status_code);
            p_drm_hardening_client->m_abr_key_downloaded_entries[0].abr_downloader->StartDataDownload(0);
        }
        /* TODO: need to raise error from here, if response is not Ok. For now it times out and raises error  */
        break;
    case E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED:
        XDEBUG_TRACE1_2("key downloaded, bytes = %d is_eof = %d", 
                        p_info->u.data_received.object_data.dataByteCount, p_info->u.data_received.is_eof);

        if ( p_info->u.data_received.object_data.dataByteCount > MAX_KEY_BUFFER )
        {
            p_drm_hardening_client->m_key_buffer_length =  MAX_KEY_BUFFER;
        }
        else
        {
            p_drm_hardening_client->m_key_buffer_length = p_info->u.data_received.object_data.dataByteCount;
        }
        memcpy ((char *)p_drm_hardening_client->m_key_buffer, (char *)p_info->u.data_received.object_data.data, p_drm_hardening_client->m_key_buffer_length);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
        char                title[64];
        sprintf(title, "---- downloaded key  ----");

        MSUTILS_PrintPacket(title,
                            (char *)p_drm_hardening_client->m_key_buffer,
                            p_drm_hardening_client->m_key_buffer_length);
#endif 
        
        p_drm_hardening_client->DoDecryption(true);
        break; 
    case E_ABR_DOWNLOADER_NFY_TYPE_FREE_OBJECT_DONE:
        break;
	/* todo: decryption should happen from transfercompleted notification */
    case E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE:
        XDEBUG_TRACE1_1("E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE & p_info->status = %d", p_info->status);
        if ( p_info->status != MS_STATUS_OK )
        {
            drm_response.op_info.u.chunk_processed_info.chunk_size = p_info->u.data_received.object_data.dataByteCount;
            drm_response.ms_drm_status = MS_DRM_STATUS_ERROR;
            drm_response.op_info.type = E_DRM_OPERATION_PROCESS_CHUNK;
            p_drm_hardening_client->SwitchToEventMgrThread(&drm_response);
        }
        break;

    case E_ABR_DOWNLOADER_NFY_TYPE_LAST:
    case E_ABR_DOWNLOADER_NFY_TYPE_INVALID:
    default:
        MS_ASSERT("NOT expected");
        break;
    }

    XDEBUG_TRACE1_0("OUT ");
}
/*===========================================================================*/
void DRM_HARDENING_CLIENT::ABRDownloaderRaiseEventCallback(ABR_DOWNLOADER_EVENT_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("ABRDownloaderRaiseEventCallback");
    ITEM_EVENT          item_event;

    XDEBUG_TRACE1_0("In");

    switch(p_info->tag)
    {
		/* todo: what to do here? */	
    case E_ABR_DOWNLOADER_EVENT_IP_STREAMING_SERVICE_FAILURE:
        item_event.type = E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE;
        item_event.u.ip_streaminhg_failure.ms_status = p_info->status;
        break;
    default:
        break;
    }
}

/*===========================================================================*/
MS_STATUS DRM_HARDENING_CLIENT::DeclareMemory(int num_instances)
{
    XDEBUG_DEFINE_FUNC_INFO("DeclareMemory");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("In");

    ms_status = MEMORY_MGR::DeclareNeededMemory(sizeof(ABR_KEY_DOWNLOADER_ENTRY)*1,num_instances);
    ms_status = ABR_DOWNLOADER::DeclareMemory(num_instances,1);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS DRM_HARDENING_CLIENT::AllocateSetDownloaderEntries()
{
    XDEBUG_DEFINE_FUNC_INFO("AllocateDownloaderEntries");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("In");

    m_abr_key_downloaded_entries = (ABR_KEY_DOWNLOADER_ENTRY*)MEMORY_MGR::malloc((sizeof(ABR_KEY_DOWNLOADER_ENTRY)*m_key_reader_object));

    if(m_abr_key_downloaded_entries == XNULL)
    {
        MS_ASSERT_ZERO("Memory allocation failed for "
                       "ABR_DOWNLOAD_ENTRIES.");
        ms_status = MS_STATUS_NO_MEMORY;
    }
    else
    {
        for (int i = 0; i<m_key_reader_object; i++)
        {
            m_abr_key_downloaded_entries[i].session_type = VIDEO_KEY_SESSION ;
            m_abr_key_downloaded_entries[i].downloadHandle = ABR_INVALID_HTTP_HANDLE;
            m_abr_key_downloaded_entries[i].p_key_buffer= (char *)&m_key_buffer;
            m_abr_key_downloaded_entries[i].media_key_buffer_length = 0;
            m_abr_key_downloaded_entries[i].p_abr_downloader_inplace = (char*)MEMORY_MGR::malloc(sizeof(ABR_DOWNLOADER));

            if (m_abr_key_downloaded_entries[i].p_abr_downloader_inplace == XNULL)
            {
                MS_ASSERT_ZERO("Memory allocation failed for ABR_DOWNLOADER for key");
                ms_status = MS_STATUS_NO_MEMORY;
                break;
            }
            else
            {
                XDEBUG_TRACE1_0("creating abr downloader");

                m_abr_key_downloaded_entries[i].abr_downloader = new(m_abr_key_downloaded_entries[i].p_abr_downloader_inplace)ABR_DOWNLOADER(
                    (void *)this,
                    0,
                    m_abr_key_downloaded_entries[i].session_type,
                    NULL,
                    ABRDownloaderNfyInfoCallback,
                    ABRDownloaderRaiseEventCallback,
                    m_abr_key_downloaded_entries[i].p_key_buffer,
                    1,
                    1,
                    1,
                    XFALSE,
                    NULL,
                    NULL);
                /*assign downloader instance as download handle*/
                m_abr_key_downloaded_entries[i].downloadHandle = m_abr_key_downloaded_entries[i].abr_downloader;
            }
        }
    }
    return ms_status;
}

/*===========================================================================*/
void DRM_HARDENING_CLIENT::HandleCancelProcessChunk()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelProcessChunk");
    VGC_DRM_STATUS      drm_status;
    MS_DRM_STATUS       ms_drm_status = MS_DRM_STATUS_OK;
    DRM_RESPONSE        drm_response;
    XDEBUG_TRACE1_0("Calling VGC_DRM_CONTENT_CancelProcessChunk");


    /* TODO: MS should cancel any pending key downloads here, for now it works without timeout.  */

    drm_response.ms_drm_status = MS_DRM_STATUS_ERROR;
    drm_response.op_info.type = E_DRM_OPERATION_CANCEL_PROCESS_CHUNK;
    SwitchToEventMgrThread(&drm_response);
}
/*===========================================================================*/
DRM_CLIENT::MS_DRM_STATUS DRM_HARDENING_CLIENT::ConvertDrmStatusToMsDRMStatus(_in_ VGC_DRM_STATUS  drm_status)
{
    if(drm_status == VGC_DRM_STATUS_OK)
    {
        return MS_DRM_STATUS_OK;
    }

    return MS_DRM_STATUS_ERROR;
}
/*===========================================================================*/
VGC_DRM_HARDENING_SERVICE DRM_HARDENING_CLIENT::ConvertDrmHardeningServiceTypeToVgcDrmType(_in_ DRM_HARDENING_SERVICE  hardening_service)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertDrmHardeningServiceTypeToVgcDrmType");

    switch(hardening_service)
    {
    case DRM_HARDENING_SERVICE_INVALID:
        return VGC_DRM_HRDN_SERVICE_INVALID;
    case DRM_HARDENING_SERVICE_PLAYREADY:
        return VGC_DRM_HRDN_SERVICE_PLAYREADY;
    case DRM_HARDENING_SERVICE_NETFLIX:
        return VGC_DRM_HRDN_SERVICE_NETFLIX;
    case DRM_HARDENING_SERVICE_CLEARKEY:
        return VGC_DRM_HRDN_SERVICE_CLEARKEY;
    case DRM_HARDENING_SERVICE_DTCP:
        return VGC_DRM_HRDN_SERVICE_DTCP;
    case DRM_HARDENING_SERVICE_LAST:
        return VGC_DRM_HRDN_SERVICE_LAST;
    }

    /* in case the given value is bad, return INTERNAL by default */
    XDEBUG_WARN1_0("Invalid value of DRM_HARDENING_SERVICE, VGC eqvt not found");
    return VGC_DRM_HRDN_SERVICE_INVALID;
}
/*===========================================================================*/
int32_t DRM_HARDENING_CLIENT::ConvertDrmAlgoTypeToVgcDrmType(_in_ DRM_ALGORITHM_TYPE  algo)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertDrmAlgoTypeToVgcDrmType");

    switch(algo)
    {
    case DRM_ALGORITHM_TYPE_AES_CTR:
        return VGC_DRM_ALGORITHM_TYPE_AES_CTR;
    case DRM_ALGORITHM_TYPE_AES_CBC:
        return VGC_DRM_ALGORITHM_TYPE_AES_CBC;
    case DRM_ALGORITHM_TYPE_AES_CBC_PKCS7:
        return VGC_DRM_ALGORITHM_TYPE_AES_CBC_PKCS7;
    }

    /* in case the given value is bad, return INTERNAL by default */
    XDEBUG_WARN1_0("Invalid value of DRM_ALGORITHM_TYPE, VGC eqvt not found, using CBC");
    return VGC_DRM_ALGORITHM_TYPE_AES_CBC;
}
/*===========================================================================*/
const char* DRM_HARDENING_CLIENT::DrmRequestToString(_in_ DRM_CLIENT_REQUEST_TYPE type)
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
    case E_REQ_TYPE_DECRYPT_DATA:
        return "E_REQ_TYPE_DECRYPT_DATA";
    case E_REQ_TYPE_LAST:
        return "E_REQ_TYPE_LAST";
    }
    MS_ASSERT_ZERO("Invalid DRM_CLIENT_REQUEST_TYPE to print");
    return "Illegal DRM_CLIENT_REQUEST_TYPE";
}
const char *DRM_HARDENING_CLIENT::AbrDownloaderNfyInfoTagToString(_in_ ABR_DOWNLOADER_NFY_INFO_TYPE  tag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AbrDownloaderNfyInfoTagToString");
    switch (tag)
    {
    case E_ABR_DOWNLOADER_NFY_TYPE_INVALID:
        return "E_ABR_DOWNLOADER_NFY_TYPE_INVALID";
    case E_ABR_DOWNLOADER_NFY_TYPE_SESSION_OPENED:
        return "E_ABR_DOWNLOADER_NFY_TYPE_SESSION_OPENED";
    case E_ABR_DOWNLOADER_NFY_TYPE_HTTP_REQUEST_DONE:
        return "E_ABR_DOWNLOADER_NFY_TYPE_HTTP_REQUEST_DONE";
    case E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED:
        return "E_ABR_DOWNLOADER_NFY_TYPE_DATA_RECEIVED";
    case E_ABR_DOWNLOADER_NFY_TYPE_FREE_OBJECT_DONE:
        return "E_ABR_DOWNLOADER_NFY_TYPE_FREE_OBJECT_DONE";
    case E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE:
        return "E_ABR_DOWNLOADER_NFY_TYPE_TRANSFER_COMPLETED_DONE";
    case E_ABR_DOWNLOADER_NFY_TYPE_SESSION_CLOSED:
        return "E_ABR_DOWNLOADER_NFY_TYPE_SESSION_CLOSED";
    case E_ABR_DOWNLOADER_NFY_TYPE_LAST:
        return "E_ABR_DOWNLOADER_NFY_TYPE_LAST";
    }
    MS_ASSERT_ZERO("Invalid abr call ");
    return "Illegal ABR call!!";
}
