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
*  File Name            : mdm_mda_interface.h
*  Author               : Pooja S
*  Originated           :
*
*  Description          :  Internal MDA Defines
*
*******************************************************************************/
#ifndef __INC_MDA_INTERFACE__
#define __INC_MDA_INTERFACE__

/*! \file mdm_mda_interface.h
 *  \brief  Internal header file for MDM - MDA component. It provides all the
 *          exposed data structures and interfaces for CM - MDA inetraction.
 */

#ifdef __cplusplus
extern "C" {
#endif
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/******************************************************************************
##############################################################
#                                 Defines of MDA.                             #
##############################################################
******************************************************************************/


/*!======================================================*/
/*  ==================DEFINES =========================*/
/*  ======================================================*/


#define MDM_HTTP_LAST_CHUNK  (2) /*Last chunk Value.*/



/*!======================================================*/
/*  ==================ENUMERATIONS =========================*/
/*  ======================================================*/

/*!
  *   Acquistion Mode
  */
typedef enum _MDM_INT_DATA_ACQUISITION_MODE_
{
    MDM_INT_DATA_ACQUISITION_MODE_START             = 0U, /*!<  Undefined value      */
    MDM_INT_DATA_ACQUISITION_MODE_BY_MODULE_NAME    = 1U, /*!< Request By Module name */
    MDM_INT_DATA_ACQUISITION_MODE_BY_MODULE_ID      = 2U, /*!< Request By Module Id */
    MDM_INT_DATA_ACQUISITION_MODE_BY_SERV_LIST      = 3U, /*!< Request By Serviec List */
    MDM_INT_DATA_ACQUISITION_MODE_LAST              = 64U /*!<  Last value        */
}MDM_INT_DATA_ACQUISITION_MODE;

typedef enum _MDM_INT_ETHERNET_STATUS_
{
    MDM_INT_ETHERNET_STATUS_START           = 0U, /*!<  Undefined value      */
    MDM_INT_ETHERNET_STATUS_DISCONNECTED    = 1U, /*!<  Ethernet disconnected */
    MDM_INT_ETHERNET_STATUS_CONNECTED       = 2U, /*!<  Ethernet connected */
    MDM_INT_ETHERNET_STATUS_LAST            = 64U /*!<  Last value        */
}MDM_INT_ETHERNET_STATUS;

typedef enum _MDM_ASSET_INFO_ACQ_STATUS_
{
    MDM_ASSET_INFO_ACQ_STATUS_UNDEF                  = -1,
    MDM_ASSET_INFO_ACQ_STATUS_IDLE                   = 0U,
    MDM_ASSET_INFO_ACQ_STATUS_IN_PROGRESS            = 1U,
    MDM_ASSET_INFO_ACQ_STATUS_COMPLETED              = 2U,
    MDM_ASSET_INFO_ACQ_STATUS_LAST                   = 32U
}MDM_ASSET_INFO_ACQ_STATUS;

typedef enum _MDM_MDA_ASSET_INFO_REQUEST_TYPE_
{
    MDM_MDA_REQUEST_TYPE_UNDEF                          = -1,
    MDM_MDA_REQUEST_TYPE_CATALOGUE_ID_FOR_TNL           = 0U,
    MDM_MDA_REQUEST_TYPE_MEDIA_INFO_FOR_TNL             = 1U,
    MDM_MDA_REQUEST_TYPE_SERVICE_MEDIA_INFO             = 2U,
    MDM_MDA_REQUEST_TYPE_METADATA_OBJECT_INFO           = 3U,
    MDM_MDA_REQUEST_TYPE_METADATA_OBJECT_HANDLE_INFO    = 4U,
    MDM_MDA_REQUEST_TYPE_METADATA_INFO                  = 5U,
    MDM_MDA_REQUEST_TYPE_LAST                           = 32U
}MDM_MDA_ASSET_INFO_REQUEST_TYPE;


typedef enum _MDM_MDA_HTTP_REQ_TYPE_
{
    MDM_MDA_HTTP_REQ_TYPE_START             = 0x0,
    MDM_MDA_HTTP_REQ_TYPE_HEADER            = 0x1,
    MDM_MDA_HTTP_REQ_TYPE_CHUNK             = 0x2,
    MDM_MDA_HTTP_REQ_TYPE_DATA_HEADER       = 0x4,
    MDM_MDA_HTTP_REQ_TYPE_MEMORY_ALIGNMENT  = 0x8,
    MDM_MDA_HTTP_REQ_TYPE_END               = 0xFF
}MDM_MDA_HTTP_REQ_TYPE;

/* Enumeration for Response Handling */
typedef enum _MDM_MDA_RESPONSE_TYPE_
{
    MDM_MDA_RESPONSE_TYPE_UNDEF                 = 0U,   /* Undefied value */
    MDM_MDA_RESPONSE_TYPE_OK                    = 1U,   /* OK Status*/
    MDM_MDA_RESPONSE_TYPE_NOT_OK                = 2U,   /* Not Ok Status from CMDC */
    MDM_MDA_RESPONSE_TYPE_INVALID_REQUEST       = 3U,   /* Request Handle already Destoryed */
    MDM_MDA_RESPONSE_TYPEE_END                  = 32U
} MDM_MDA_RESPONSE_TYPE;


typedef struct _MDM_MHC_DATA_FOR_MODULE_NAME_
{
    API_MDM_SVC_DESC_INFO   service_delivery_desc;
    uint8_t*                client_name;
    uint8_t*                index_file_name;
    bool                    is_tuning_required;
}MDM_MHC_DATA_FOR_MODULE_NAME;

#ifdef ENABLE_LP64_SUPPORT
typedef struct _MDM_PL_EV_METADATA_AVAILABLE_
{
    uint32_t                    session_handle;
    uintptr_t                    client_src_handle;
    API_MDM_Request_Handle      request_handle;
    API_MDM_Response_Handle     response_handle;
    API_MDM_RETRIEVAL_TYPE      metadata_retrieval_type;
}MDM_PL_EV_METADATA_AVAILABLE;

typedef struct _MDM_PL_EV_METADATA_ERROR_
{
    uint32_t                    session_handle;
    uintptr_t                    client_src_handle;
    API_MDM_STATUS              mdm_status;
    API_MDM_Request_Handle      request_handle;
    API_MDM_Response_Handle     response_handle;
    uint32_t                    total_errors;
    API_MDM_ERROR_RESPONSE *    error_response;
}MDM_PL_EV_METADATA_ERROR;
#else
typedef struct _MDM_PL_EV_METADATA_AVAILABLE_
{
    uint32_t                    session_handle;
    uint32_t                    client_src_handle;
    API_MDM_Request_Handle      request_handle;
    API_MDM_Response_Handle     response_handle;
    API_MDM_RETRIEVAL_TYPE      metadata_retrieval_type;
}MDM_PL_EV_METADATA_AVAILABLE;

typedef struct _MDM_PL_EV_METADATA_ERROR_
{
    uint32_t                    session_handle;
    uint32_t                    client_src_handle;
    API_MDM_STATUS              mdm_status;
    API_MDM_Request_Handle      request_handle;
    API_MDM_Response_Handle     response_handle;
    uint32_t                    total_errors;
    API_MDM_ERROR_RESPONSE *    error_response;
}MDM_PL_EV_METADATA_ERROR;
#endif /* ENABLE_LP64_SUPPORT */

#ifdef ENABLE_LP64_SUPPORT
typedef struct _MDM_PL_EV_TOC_ACQUIRED_
{
    uint32_t        session_handle;
    uintptr_t        client_src_handle;
    uint32_t        total_available_assets;
} MDM_PL_EV_TOC_ACQUIRED;

typedef struct _MDM_PL_EV_TOC_RETRY_ERROR_
{
    uint32_t    session_handle;
    uint32_t    total_available_assets;
    uintptr_t    client_src_handle;
} MDM_PL_EV_TOC_RETRY_ERROR;

typedef struct _MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO_
{
    uint32_t                session_handle;
    uintptr_t                client_src_handle;
    ULONG                   size;
    UBYTE *                 data_ptr;
    UBYTE*                  unaligned_data_ptr;
} MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO;

#else
typedef struct _MDM_PL_EV_TOC_ACQUIRED_
{
    uint32_t        session_handle;
    uint32_t        client_src_handle;
    uint32_t        total_available_assets;
} MDM_PL_EV_TOC_ACQUIRED;

typedef struct _MDM_PL_EV_TOC_RETRY_ERROR_
{
    uint32_t    session_handle;
    uint32_t    total_available_assets;
    uint32_t    client_src_handle;
} MDM_PL_EV_TOC_RETRY_ERROR;

typedef struct _MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO_
{
    uint32_t                session_handle;
    uint32_t                client_src_handle;
    ULONG                   size;
    UBYTE *                 data_ptr;
    UBYTE*                  unaligned_data_ptr;
} MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO;
#endif /* ENABLE_LP64_SUPPORT */

typedef struct _MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO_
{
    OBJ_TAG                 handle;
    uint32_t                download_error_status;
} MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO;

typedef struct _MDM_PL_ETHERNET_STATUS_
{
    MDM_INT_ETHERNET_STATUS ethernet_status;
    uint32_t*               session_handles;
    uint32_t                num_of_sessions;
} MDM_PL_ETHERNET_STATUS;

#ifdef ENABLE_LP64_SUPPORT
typedef struct _MDM_PL_HTTP_HEADER_ACQUIRED_
{
    uint32_t    session_handle;
    uintptr_t    client_src_handle;
    ULONG       header_size;
    UBYTE*      header_ptr;
}MDM_PL_HTTP_HEADER_ACQUIRED;

typedef struct _MDM_PL_HTTP_HEADER_OBJECTS_
{
    uint32_t    session_handle;
    uintptr_t    client_src_handle;
    bool        is_header_acquired;
    ULONG       response_code;
    ULONG       content_length;
}MDM_PL_HTTP_HEADER_OBJECTS;

typedef struct _MDM_PL_CHUNK_ACQUIRED_
{
    uint32_t    session_handle;
    uintptr_t    client_src_handle;
    UBYTE*      chunk_start_address;    /*contains the address of the data present in the allocated chunk_unaligned_buffer*/
    UBYTE*      chunk_unaligned_buffer; /*contains the address of allocated buffer*/
    ULONG       chunk_size;
    ULONG       flag;                   /* Currently used to identify last chunk or not */
} MDM_PL_CHUNK_ACQUIRED;

typedef struct _MDM_PL_CHUNK_RESPONSE_
{
    uint32_t    session_handle;
    uintptr_t    client_src_handle;
    OBJ_TAG     handle;
} MDM_PL_CHUNK_RESPONSE;

#else
typedef struct _MDM_PL_HTTP_HEADER_ACQUIRED_
{
    uint32_t    session_handle;
    uint32_t    client_src_handle;
    ULONG       header_size;
    UBYTE*      header_ptr;
}MDM_PL_HTTP_HEADER_ACQUIRED;

typedef struct _MDM_PL_HTTP_HEADER_OBJECTS_
{
    uint32_t    session_handle;
    uint32_t    client_src_handle;
    bool        is_header_acquired;
    ULONG       response_code;
    ULONG       content_length;
}MDM_PL_HTTP_HEADER_OBJECTS;

typedef struct _MDM_PL_CHUNK_ACQUIRED_
{
    uint32_t    session_handle;
    uint32_t    client_src_handle;
    UBYTE*      chunk_start_address;    /*contains the address of the data present in the allocated chunk_unaligned_buffer*/
    UBYTE*      chunk_unaligned_buffer; /*contains the address of allocated buffer*/
    ULONG       chunk_size;
    ULONG       flag;                   /* Currently used to identify last chunk or not */
} MDM_PL_CHUNK_ACQUIRED;

typedef struct _MDM_PL_CHUNK_RESPONSE_
{
    uint32_t    session_handle;
    uint32_t    client_src_handle;
    OBJ_TAG     handle;
} MDM_PL_CHUNK_RESPONSE;
#endif /* ENABLE_LP64_SUPPORT */

typedef struct _MDM_CONTENT_DETAIL_
{
    SYSTEMLOCATOR_Handle content_id;
    SYSTEMLOCATOR_Handle content_instance_id;
    void *               other_identifier;
}MDM_CONTENT_DETAIL;

typedef struct _MDM_MDA_METADATA_OBJECT_INFO_
{
    API_MDM_Object_Handle         object_handle;
    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type;
    API_MDM_METADATA_PROPERTIES   metadata_prop_type;
    void *                        client_info;
} MDM_MDA_METADATA_OBJECT_INFO;

typedef struct _MDM_MDA_METADATA_OBJECT_HANDLE_INFO_
{
    API_MDM_Object_Handle         object_handle;
    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type;
    API_MDM_METADATA_PROPERTIES   metadata_property;
    uint32_t                      start_index;
    uint32_t                      num_handle_requested;
} MDM_MDA_METADATA_OBJECT_HANDLE_INFO;


typedef struct _MDM_MDA_IN_METADATA_RETRIEVAL_
{
    API_MDM_Object_Handle       *p_object_handle;
    uint32_t                    start_index;
    uint32_t*                   num_of_elements;
} MDM_MDA_IN_METADATA_RETRIEVAL;


typedef struct _MDM_MDA_OUT_METADATA_RETRIEVAL_
{
    uint32_t*                   num_of_assets;
    API_MDM_DATA*               p_data;
} MDM_MDA_OUT_METADATA_RETRIEVAL;

typedef struct _MDM_MDA_NAME_METADATA_RETRIEVAL_
{
    API_MDM_Object_Handle   object_handle;
    uint8_t                 *p_property_name;
    API_MDM_DATA_TYPE       property_type;
    void                    *p_data;
} MDM_MDA_NAME_METADATA_RETRIEVAL;



/* Callback registered by CM with MDA
 * This will be initiated to inform CM about the index file
 * acquisition status
 * Payload : cm_session_handle,
 */

#ifdef ENABLE_LP64_SUPPORT
typedef void (*MDM_CM_METADATA_CALLBACK)(
                                                    uint32_t    session_handle,
                                                    uintptr_t    client_src_handle,
                                                    uint32_t    file_collection_event,
                                                    void*       payload,
                                                    uint32_t    payload_size);
#else
typedef void (*MDM_CM_METADATA_CALLBACK)(
                                                    uint32_t    session_handle,
                                                    uint32_t    client_src_handle,
                                                    uint32_t    file_collection_event,
                                                    void*       payload,
                                                    uint32_t    payload_size);
#endif /* ENABLE_LP64_SUPPORT */

typedef void (*MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK)(
                                                    uint32_t    cm_session_handle,
#ifdef ENABLE_LP64_SUPPORT
                                                uintptr_t                  client_src_handle,
#else
                                                uint32_t                  client_src_handle,
#endif /* ENABLE_LP64_SUPPORT */
                                                    uint32_t    file_collection_event,
                                                    void*       payload,
                                                    uint32_t    payload_size,
                                                    API_MDM_RETRIEVAL_SOURCE retrieval_src);

typedef void (*MDM_MDA_SOURCE_STATUS_CALLBACK)(
                                               API_MDM_RETRIEVAL_SOURCE source_type,
                                               MDM_INT_SOURCE_STATUS   source_status);

typedef struct _MDM_PL_EV_TOC_ERROR_
{
    uint32_t                    cm_session_handle;
    API_MDM_RETRIEVAL_SOURCE    retrieval_source;
    MDM_TOC_RETRIEVAL_MODE      retrieval_mode;
    MDM_CM_METADATA_CALLBACK    file_status_callbk;
    void*                       client_src_data;
}  MDM_PL_EV_TOC_ERROR;

MDM_INT_STATUS MDM_MDA_Init(
                            API_MDM_RETRIEVAL_SOURCE        source_type,
                            MDM_MDA_SOURCE_STATUS_CALLBACK  source_status_callbk);

MDM_INT_STATUS MDM_MDA_Initialise(
                                API_MDM_RETRIEVAL_SOURCE    source_type,
                                uint32_t                    num_of_clients);

void MDM_MDA_MapMDMPropertiesToCMDCProperties(void);

void MDM_MDA_MapMDMFilterPropToCMDCFilterProp(void);

void MDM_MDA_MapMDMSortParamToCMDCSortParam(void);

void MDM_MDA_MapMDMSortOrderToCMDCSortDirection(void);

void MDM_MDA_MapMDMRetrievalTypeToCMDCRetrievalType(void);

MDM_INT_STATUS MDM_MDA_RequestAssetInfo(
                                        uint32_t                    cm_session_handle,
                                        API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                                        MDM_TOC_RETRIEVAL_MODE      retrieval_mode,
                                        void *                      file_status_callbk,
                                        void*                       client_src_data);

MDM_INT_STATUS MDM_MDA_RetrieveAssetInfo(
                                        uint32_t                                    cm_session_handle,
                                        API_MDM_RETRIEVAL_SOURCE                    retrieval_source,
#ifdef ENABLE_LP64_SUPPORT
                                                uintptr_t                  client_src_handle,
#else
                                                uint32_t                  client_src_handle,
#endif /* ENABLE_LP64_SUPPORT */
                                        uint32_t*                                   num_of_assets,
                                        void*                                       retrieval_in_params,
                                        void*                                       retrieval_out_params);


MDM_INT_STATUS MDM_MDA_RetrieveMetadataByName(
                                            uint32_t                    cm_session_handle,
                                            API_MDM_RETRIEVAL_SOURCE    retrieval_source,
#ifdef ENABLE_LP64_SUPPORT
                                                uintptr_t                  client_src_handle,
#else
                                                uint32_t                  client_src_handle,
#endif /* ENABLE_LP64_SUPPORT */
                                            void*                       name_medata_param);

MDM_INT_STATUS MDM_MDA_RetrieveAssetObjectCount(
                                            uint32_t                    cm_session_handle,
                                            API_MDM_RETRIEVAL_SOURCE    retrieval_source,
#ifdef ENABLE_LP64_SUPPORT
                                                uintptr_t                  client_src_handle,
#else
                                                uint32_t                  client_src_handle,
#endif /* ENABLE_LP64_SUPPORT */
                                            void*                       object_in_params,
                                            uint32_t*                   obj_retrieval_data);

#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_RetrieveAssetObjectHandles(
                                            uint32_t                    cm_session_handle,
                                            API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                                            uintptr_t                  client_src_handle,
                                            void*                       obj_handle_in_params,
                                            uint32_t                    *p_num_handle_requested,
                                            API_MDM_Object_Handle       *p_metadata_sub_handle);

#else
MDM_INT_STATUS MDM_MDA_RetrieveAssetObjectHandles(
                                            uint32_t                    cm_session_handle,
                                            API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                                            uint32_t                    client_src_handle,
                                            void*                       obj_handle_in_params,
                                            uint32_t                    *p_num_handle_requested,
                                            API_MDM_Object_Handle       *p_metadata_sub_handle);
#endif /* ENABLE_LP64_SUPPORT */


MDM_INT_STATUS MDM_MDA_DestroyAssetInfoResponse(
                                            uint32_t                  cm_session_handle,
                                            API_MDM_RETRIEVAL_SOURCE  retrieval_source,
#ifdef ENABLE_LP64_SUPPORT
                                                uintptr_t                  client_src_handle,
#else
                                                uint32_t                  client_src_handle,
#endif /* ENABLE_LP64_SUPPORT */
                                            MDM_MDA_DESTROY_TYPE      destroy_type);

MDM_INT_STATUS MDM_MDA_DestroyMetadataSet(
                                            API_MDM_MetadataSet_Handle              metadata_handle,
                                            API_MDM_RETRIEVAL_SOURCE                mdm_ret_src);

MDM_INT_STATUS MDM_MDA_CancelMetadataRequest(
                                            uint32_t                  cm_session_handle,
                                            API_MDM_RETRIEVAL_SOURCE  retrieval_source);


MDM_INT_STATUS MDM_MDA_DownloadAsset(
                                    uint32_t                                cm_session_handle,
                                    API_MDM_RETRIEVAL_SOURCE                retrieval_source,
                                    MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK  asset_download_status_callbk,
                                    int8_t*                                 image_url,
                                    void*                                   client_src_data,
                                    MDM_IMAGE_PRIORITY_TYPE                 image_priority_type);

#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CloseDownload(
                                    uint32_t                  cm_session_handle,
                                    API_MDM_RETRIEVAL_SOURCE  retrieval_source,
                                    uintptr_t                  client_src_handle);

#else
MDM_INT_STATUS MDM_MDA_CloseDownload(
                                    uint32_t                  cm_session_handle,
                                    API_MDM_RETRIEVAL_SOURCE  retrieval_source,
                                    uint32_t                  client_src_handle);
#endif /* ENABLE_LP64_SUPPORT */

MDM_INT_STATUS MDM_MDA_ClearDataFromSource(
                                    uint32_t                  cm_session_handle,
                                    API_MDM_RETRIEVAL_SOURCE  retrieval_source);

MDM_INT_STATUS MDM_MDA_DestroyMetadataSetForCMDC(
                                    API_MDM_MetadataSet_Handle metadata_handle);

MDM_INT_STATUS MDM_MDA_ProcessMsg(
                                    API_MDM_RETRIEVAL_SOURCE    src,
                                    uint32_t                    event,
                                    void *                      event_payload,
                                    uint32_t                    payload_size);

MDM_INT_STATUS MDM_MDA_CreateContentIdentifierForChannel(
                            CU_CONTENT_SOURCE     content_source,
                            SYSTEMLOCATOR_Handle  channel_handle,
                            uint8_t*              content_idenifier);

MDM_INT_STATUS MDM_MDA_HTTP_RequestAssetInfo(
                                        uint32_t                    cm_session_handle,
                                        MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK    file_status_callbk,
                                        void*                       client_src_data);

MDM_INT_STATUS MDM_MDA_HTTP_EventHandler(
                                        uint32_t    event,
                                        void*       event_payload,
                                        uint32_t    payload_size);

MDM_INT_STATUS MDM_MDA_DestroyResponse(API_MDM_RETRIEVAL_SOURCE source,
                                       API_MDM_Response_Handle response_handle);


MDM_INT_STATUS MDM_MDA_RequestAssetInfoMediaList( 
                                        uint32_t    client_src_handle,
                                        uint32_t    session_handle);

MDM_INT_STATUS MDM_MDA_HTTP_ReadData(uint32_t client_src_handle,
                                     uint32_t cm_session_handle);


/* =========================================================*/
/* =============== MDM MDA Caching Prototypes ===============*/
/* =========================================================*/

MDM_INT_STATUS MDM_MDA_RequestCacheInfo(
                    API_MDM_CACHE_REQUEST_INFO *    cache_request_info,
                    API_MDM_Response_Handle *       response_handle);

MDM_INT_STATUS MDM_MDA_RetrieveCacheInfo(
                    API_MDM_Response_Handle         response_handle,
                    uint32_t                        start_index,
                    uint32_t *                      p_num_elements,
                    API_MDM_DATA *                  p_data);

MDM_INT_STATUS MDM_MDA_DestroyCacheResponse(
                    API_MDM_Response_Handle         response_handle);

MDM_INT_STATUS  MDM_MDA_GetClientHandle(
                            uint32_t                    session_handle,
                            API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                            uint32_t **                 client_src_handle);


/* =========================================================*/
/* =============== MDM CACHE Agent Prototypes ===============*/
/* =========================================================*/

MDM_INT_STATUS MDM_MDA_CACHE_Initialize(void);

MDM_INT_STATUS MDM_MDA_CACHE_RequestResponseHandle(
                        API_MDM_CACHE_REQUEST_INFO *    cache_request_info,
                        API_MDM_Response_Handle *       response_handle);

MDM_INT_STATUS MDM_MDA_CACHE_RetrieveCacheInfo(
                        API_MDM_Response_Handle         response_handle,
                        uint32_t                        start_index,
                        uint32_t *                      p_num_elements,
                        API_MDM_DATA *                  p_data);

MDM_INT_STATUS MDM_MDA_CACHE_DestroyCacheResponse(
                    API_MDM_Response_Handle         response_handle);


/* =========================================================*/


#ifdef __cplusplus
}
#endif

#endif /*! __INC_MDA_INTERFACE__ */

