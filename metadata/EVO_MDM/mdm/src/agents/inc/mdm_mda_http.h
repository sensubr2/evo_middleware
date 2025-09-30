/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : Internal MDM - MDA defines
*  File Name            : mdm_mda_http.h
*  Author               : Pooja S
*  Originated           :
*
*  Description          :  Internal MDA-HTTP Defines
*
*******************************************************************************/
#ifndef __INC_MDA_HTTP_INTERNAL__
#define __INC_MDA_HTTP_INTERNAL__

/*! \file mdm_mda_http.h
 *  \brief  Internal header file for MDM - MDA HTTP component. It provides all the
 *          exposed data structures and interfaces for CM - MDA HTTP inetraction.
 */

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
##############################################################
#                                 Defines of MDA - HTTP.                             #
##############################################################
******************************************************************************/
#define MDM_MAX_HTTP_REQUEST                (30)
#define MDM_HTTP_HEADER_HOST_FIELD          "Host"
#define MDM_HTTP_HEADER_HOST_FIELD_LENGTH   (20)


/*!======================================================*/
/*  ==================Enums =========================*/
/*  ======================================================*/
typedef enum _MDM_HTTP_RESPONSE_TYPE_
{
    MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_UNDEF         = 0U,
    MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_OK            = 200U,
    MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_PARTIAL_OK    = 206U,
    MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_FORBIDDEN     = 403U,
    MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_NOT_FOUND     = 404U,
    MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_SERVER_ERROR  = 500U,
    MDM_MDA_HTTP_HEADER_OBJECT_TYPE_END             = 65535U
}MDM_HTTP_RESPONSE_TYPE;


/*!======================================================*/
/*  ==================Structures =========================*/
/*  ======================================================*/

typedef struct _MDM_ASSET_CHUNK_DATA_
{
    struct _MDM_ASSET_CHUNK_DATA_   *next;	
	uint32_t                     	length;
    uint8_t*                     	chunk_buffer;	
}MDM_ASSET_CHUNK_DATA;

typedef struct _MDM_HTTP_ASSET_DOWNLOAD_DATA_
{
    struct _MDM_HTTP_ASSET_DOWNLOAD_DATA_* next;
    MDM_MDA_HTTP_REQ_TYPE  req_type;
    MDM_ASSET_CHUNK_DATA   *chunk_data;
    uint32_t               chunk_size;  
    uint32_t               cm_session_handle;
    uint32_t               max_buffer_size;
    uint32_t               alignment_size;
    uint32_t               file_size;
    OBJ_TAG                object_tag; 
    uint8_t*               data_buffer;
    uint8_t*               aligned_buffer;
    uint8_t*               unaligned_buffer;   
    bool                   chunk_acquired;
    bool                   is_same_event_received;
    MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK http_asset_download_callbk;
}MDM_HTTP_ASSET_DOWNLOAD_DATA;

typedef struct _MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD_
{
  
    MDM_MDA_HTTP_REQ_TYPE   req_type;
    uint32_t                max_url_length;
    uint32_t                iterLoc;
    uint32_t                chunkRead;
    uint32_t                sam_quota_free_size;
    OBJ_TAG                 media_list_file_handle;
    uint32_t                chunk_read;
    uint32_t                timeout;
    uint32_t                num_auto_redirect;  
    uint32_t                max_buffer_size;
    uint32_t                alignment_size;
    uint32_t                priority;    
    uint8_t*                file_buffer;
    uint8_t*                file_buffer_4k_unaligned;
    uint8_t*                url_buffer;
    uint8_t*                file_buffer_next;    
    uint8_t*                host;
    bool                    hostavail;
    bool                    FileReadComplete;
    bool                    buffer_to_ofs;
    bool                    read_from_file;
}MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD;

typedef struct _MDM_HTTP_DATA_FOR_ASSET_REQ_
{
    int8_t*                          data_to_be_acquired;
    MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD asset_dwld_data;
}MDM_HTTP_DATA_FOR_ASSET_REQ;

typedef struct _MDM_HTTP_IN_DATA_FOR_ASSET_RETRIEVAL_
{
    uint32_t    bytes_to_read;
    uint8_t *   file_buffer;
}MDM_HTTP_IN_DATA_FOR_ASSET_RETRIEVAL;

typedef struct _MDM_HTTP_IN_PARAMS_FOR_ASSET_INFO_REQ_
{
    uint8_t*    asset_file_url;
}MDM_HTTP_IN_PARAMS_FOR_ASSET_INFO_REQ;


/*!======================================================*/
/*  ==================Internal Functions =========================*/
/*  ======================================================*/


MDM_INT_STATUS MDM_MDA_HTTP_Init(MDM_MDA_SOURCE_STATUS_CALLBACK  source_status_callbk);

MDM_INT_STATUS MDM_MDA_HTTP_DownloadAsset(
                                        uint32_t                                cm_session_handle,
                                        MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK  asset_download_status_callbk,
                                        int8_t*                                 data_to_be_acquired,
                                        void*                                   client_src_data,
                                        MDM_IMAGE_PRIORITY_TYPE                 image_priority_type);

MDM_INT_STATUS MDM_MDA_HTTP_CloseDownload(
                                        uint32_t cm_session_handle,
                                        uint32_t client_src_handle);

MDM_INT_STATUS MDM_MDA_HTTP_RetrieveMediaListChunk(  
                                        uint32_t    client_src_handle,
                                        uint32_t    session_handle);

#ifdef __cplusplus
}
#endif

#endif /*! __INC_MDA_HTTP_INTERNAL__ */




