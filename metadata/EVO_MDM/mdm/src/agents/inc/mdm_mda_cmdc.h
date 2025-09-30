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
*  File Name            : mdm_mda_cmdc.h
*  Author               : Pooja S
*  Originated           :
*
*  Description          :  Internal MDA-CMDC Defines
*
*******************************************************************************/
#ifndef __INC_MDA_CMDC_INTERNAL__
#define __INC_MDA_CMDC_INTERNAL__

/*! \file mdm_mda_cmdc.h
 *  \brief  Internal header file for MDM - MDA CMDC component. It provides all the
 *          exposed data structures and interfaces for CM - MDA CMDC inetraction.
 */

#ifdef __cplusplus
extern "C" {
#endif

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/******************************************************************************
##############################################################
#                                 Defines of MDA - CMDC.                             #
##############################################################
******************************************************************************/

#define MDM_INT_MAX_MEDIA_PER_CONTENT           (0x01)

/*!======================================================*/
/*  ==================Enums =========================*/
/*  ======================================================*/
typedef enum _MDM_CMDC_METADATA_REQUEST_TYPE_
{
    MDM_CMDC_METADATA_REQUEST_TYPE_START                    = 0X00,
    MDM_CMDC_METADATA_REQUEST_TYPE_GENERIC                  = 0X01,
    MDM_CMDC_METADATA_REQUEST_TYPE_CATALOGUE_ID_FOR_TNL     = 0X02,
    MDM_CMDC_METADATA_REQUEST_TYPE_OOB_INFO_FOR_TNL         = 0X03,
    MDM_CMDC_METADATA_REQUEST_TYPE_RMD                      = 0X04,
    MDM_CMDC_METADATA_REQUEST_TYPE_END                      = 0XFF
}MDM_CMDC_METADATA_REQUEST_TYPE;

/*!======================================================*/
/*  ==================Structures =========================*/
/*  ======================================================*/

typedef struct _MDM_CMDC_DATA_FOR_SERVICE_LIST_
{
    uint32_t              region_id;
    API_MDM_MEDIA_TYPE    reqd_media_type;
    uint32_t              mime_type_cnt;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t              *mime_type;
#else
    uint32_t              *mime_type;
#endif /* ENABLE_LP64_SUPPORT */
    uint32_t              retry_count;
}MDM_CMDC_DATA_FOR_SERVICE_LIST;

typedef struct _MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL_
{
    SYSTEMLOCATOR_Handle dvb_triplet;
    uint32_t             image_mask;
    uint32_t             activation_dateTime;
    API_MDM_MEDIA        media_info[MDM_INT_MAX_MEDIA_PER_CONTENT];
}MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL;

typedef struct _MDM_CMDC_DATA_FOR_SVC_LIST_INDX_
{
    MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL*  list_of_svc_data_ptr;
    uint32_t                                        num_of_services;
    SYSTEMSTRING_Handle                             service_locator;
    uint32_t                                        skip_index;
    uint32_t                                        num_of_retries;
    bool                                            retry_enabled;
}MDM_CMDC_DATA_FOR_SVC_LIST_INDX;


typedef struct _MDM_CMDC_METADATA_FILTER_SORT_PARAMS_
{
    uint32_t                        num_filters;
    uint32_t                        num_sort_params;
    API_MDM_FILTER_CONFIG_PARAMS*   p_filter_params;
    API_MDM_SORT_CONFIG_PARAMS*     p_sort_params;
} MDM_CMDC_METADATA_FILTER_SORT_PARAMS;

typedef struct _MDM_CMDC_DATA_FOR_METADATA_REQUEST_
{
    MDM_CMDC_METADATA_REQUEST_TYPE          metadata_req_type;
    MDM_CLIENT_METADATA_SET_INFO*           metadata_set_info;
    API_MDM_REQUEST_CONFIG_PARAMS_INFO      p_config_params;
    MDM_CMDC_METADATA_FILTER_SORT_PARAMS    p_filter_sort_params;
    uint32_t                                config_flag;            /* Flag to for Configuration in FilterParam */
} MDM_CMDC_DATA_FOR_METADATA_REQUEST;

typedef struct _MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ_
{
    MDM_MDA_ASSET_INFO_REQUEST_TYPE asset_info_request_type;
    union
    {
        MDM_CMDC_DATA_FOR_SERVICE_LIST*     svc_list_data;
        MDM_CMDC_DATA_FOR_METADATA_REQUEST* metadata_info;
    }info;
} MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ;

typedef struct _MDM_CMDC_IN_DATA_FOR_SVC_LIST_INDX_RETRIEVAL_
{
    uint32_t* num_of_assets;
}MDM_CMDC_IN_DATA_FOR_SVC_LIST_INDX_RETRIEVAL;

typedef struct _MDM_MDA_METADATA_OBJECT_INFO_RETRIEVAL_
{
    uint32_t *p_num_objects;
}MDM_CMDC_DATA_FOR_METADATA_OBJECT_RETRIEVAL;

typedef struct _MDM_CMDC_DATA_FOR_METADATA_OBJECT_HANDLE_RETRIEVAL_
{
    uint32_t*               p_num_handle_requested;
    API_MDM_Object_Handle*  p_metadata_sub_handle;
}MDM_CMDC_DATA_FOR_METADATA_OBJECT_HANDLE_RETRIEVAL;

typedef struct _MDM_CMDC_DATASET_PARAMS_FOR_INDX_RETRIEVAL_
{
    MDM_MDA_ASSET_INFO_REQUEST_TYPE   asset_info_request_type;
    union
    {
        MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL*          svc_list_info;
        MDM_CMDC_DATA_FOR_METADATA_OBJECT_RETRIEVAL*            metadata_obj_retrieval_data;
        MDM_CMDC_DATA_FOR_METADATA_OBJECT_HANDLE_RETRIEVAL*     metadata_obj_handle_retrieval_data;
        MDM_MDA_OUT_METADATA_RETRIEVAL*                         metadata_retrieval_data;
    }info;
}MDM_CMDC_DATASET_PARAMS_FOR_INDX_RETRIEVAL;


typedef struct _MDM_CMDC_INDX_FILE_REQ_INFO_
{
    API_MDM_MetadataSet_Handle              metadata_handle;
    API_MDM_Request_Handle                  request_handle;
    API_MDM_Response_Handle                 response_handle;
    MDM_MDA_ASSET_INFO_REQUEST_TYPE         asset_info_request_type;
    union
    {
        MDM_CMDC_DATA_FOR_SVC_LIST_INDX svc_list_indx_info;
    }info;
}MDM_CMDC_ASSET_INFO_REQ_INFO;

typedef struct _MDM_CMDC_ASSET_INFO_
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t                                cmdc_data_tag;
#else
    uint32_t                                cmdc_data_tag;
#endif /* ENABLE_LP64_SUPPORT */
    uint32_t                                cm_session_handle;
    MDM_ASSET_INFO_ACQ_STATUS               asset_info_acq_status;
    MDM_CM_METADATA_CALLBACK                file_status_callbk;
    MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  asset_info_req_params;
    MDM_CMDC_ASSET_INFO_REQ_INFO            asset_info_req_info;
}MDM_CMDC_ASSET_INFO;


typedef struct _MDM_CMDC_IN_PARAMS_FOR_ASSET_OBJECT_INFO_REQ_
{
    MDM_MDA_ASSET_INFO_REQUEST_TYPE asset_info_request_type;
    union
    {
        MDM_MDA_METADATA_OBJECT_INFO*        metadata_obj_info;
        MDM_MDA_METADATA_OBJECT_HANDLE_INFO* metadata_handle_info;
    }info;
}MDM_CMDC_IN_PARAMS_FOR_ASSET_OBJECT_INFO_REQ;


typedef struct _MDM_MHC_DATA_FOR_SERVICE_LIST_
{
    API_MDM_SVC_DESC_INFO service_desc;
    API_MDM_MEDIA_TYPE reqd_media_type;
    uint32_t mime_type_cnt;
    uint32_t *mime_type;
}MDM_MHC_DATA_FOR_SERVICE_LIST;

typedef struct _MDM_CMDC_DATA_FOR_SVC_LIST_INDX_RETRIEVAL_
{
    SYSTEMLOCATOR_Handle dvb_triplet;
    uint32_t activation_dateTime;
    API_MDM_MEDIA media_info[MDM_INT_MAX_MEDIA_PER_CONTENT];
}MDM_CMDC_DATA_FOR_SVC_LIST_INDX_RETRIEVAL;


/*!======================================================*/
/*  ==================Internal Functions =========================*/
/*  ======================================================*/

MDM_INT_STATUS MDM_MDA_CMDC_Init(uint32_t num_of_cmdc_clients);

MDM_INT_STATUS MDM_MDA_RegisterClientInfoToCMDC(API_MDM_CLIENT_INFO client_info);

MDM_INT_STATUS MDM_MDA_CMDC_RequestAssetInfo(
                                        uint32_t                  cm_session_handle,
                                        MDM_CM_METADATA_CALLBACK  file_status_callbk,
                                        void*                     client_src_data);

#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetInfo(
                                            uint32_t    cm_session_handle,
                                            uintptr_t    client_src_handle,
                                            uint32_t*   num_of_assets,
                                            void*       retrieval_in_params,
                                            void*       retrieval_out_params);

#else
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetInfo(
                                            uint32_t    cm_session_handle,
                                            uint32_t    client_src_handle,
                                            uint32_t*   num_of_assets,
                                            void*       retrieval_in_params,
                                            void*       retrieval_out_params);
#endif /* ENABLE_LP64_SUPPORT */


#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectCount(
                                                    uint32_t    cm_session_handle,
                                                    uintptr_t    client_src_handle,
                                                    void*       object_in_params,
                                                    uint32_t*   num_of_objects);
#else
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectCount(
                                                    uint32_t    cm_session_handle,
                                                    uint32_t    client_src_handle,
                                                    void*       object_in_params,
                                                    uint32_t*   num_of_objects);
#endif /* ENABLE_LP64_SUPPORT */

#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectHandles(
                                            uint32_t    cm_session_handle,
                                            uintptr_t                    client_src_handle,
                                            void*                      obj_handle_in_params,
                                            uint32_t                    *p_num_handle_requested,
                                            API_MDM_Object_Handle       *p_metadata_sub_handle);
#else
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectHandles(
                                            uint32_t                    cm_session_handle,
                                            uint32_t                    client_src_handle,
                                            void*                      obj_handle_in_params,
                                            uint32_t                    *p_num_handle_requested,
                                            API_MDM_Object_Handle       *p_metadata_sub_handle);
#endif /* ENABLE_LP64_SUPPORT */


#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_DestroyAssetInfoResponse(
                                                uint32_t                cm_session_handle,
                                                uintptr_t                client_src_handle,
                                                MDM_MDA_DESTROY_TYPE    destroy_type);
#else
MDM_INT_STATUS MDM_MDA_CMDC_DestroyAssetInfoResponse(
                                                uint32_t                cm_session_handle,
                                                uint32_t                client_src_handle,
                                                MDM_MDA_DESTROY_TYPE    destroy_type);
#endif /* ENABLE_LP64_SUPPORT */

MDM_INT_STATUS MDM_MDA_CMDC_ClearData(uint32_t cm_session_handle);

MDM_INT_STATUS MDM_MDA_CMDC_EventHandler(
                                        uint32_t                    event,
                                        void *                      event_payload,
                                        uint32_t                    payload_size);

MDM_INT_STATUS MDM_MDA_CreateMetadataSetForCMDC(
                                        uint32_t                     num_of_items,
                                        API_MDM_METADATA_PROPERTIES  *p_metadata_list,
                                        uint32_t                     num_strings,
                                        UBYTE                        **p_metadata_property_name,
                                        API_MDM_MetadataSet_Handle   *p_metadata_handle);

MDM_INT_STATUS MDM_MDA_CreateRequestToCMDC(API_MDM_Request_Handle *p_request_handle);

MDM_INT_STATUS MDM_MDA_ConfigureFilterParamsToCMDC(
                                    API_MDM_Request_Handle       request_handle,
                                    uint32_t                     num_filters,
                                    API_MDM_FILTER_CONFIG_PARAMS *p_filter_params);

MDM_INT_STATUS MDM_MDA_ConfigureSortParamsToCMDC(
                                    API_MDM_Request_Handle       request_handle,
                                    uint32_t                     num_sort_params,
                                    API_MDM_SORT_CONFIG_PARAMS   *p_sort_params);

MDM_INT_STATUS MDM_MDA_PerformRequestToCMDC(API_MDM_Request_Handle request_handle);

MDM_INT_STATUS MDM_MDA_CancelRequesttoCMDC(API_MDM_Request_Handle request_handle);

MDM_INT_STATUS MDM_MDA_DestroyRequesttoCMDC(API_MDM_Request_Handle request_handle);

MDM_INT_STATUS MDM_MDA_GetNumberOfPropertyObjectsFromCMDC(
                                    API_MDM_Object_Handle         generic_handle,
                                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    API_MDM_METADATA_PROPERTIES   metadata_prop_type,
                                    uint32_t                      *p_num_objects);

MDM_INT_STATUS MDM_MDA_GetDataSetSubHandlesFromCMDC(
                                    API_MDM_Object_Handle         parent_handle,
                                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    API_MDM_METADATA_PROPERTIES   metadata_sub_property,
                                    uint32_t                      start_index,
                                    uint32_t                      *p_num_handle_requested,
                                    API_MDM_Object_Handle         *p_metadata_sub_handle);

#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_RetrieveMetadataByNameFromCMDC(
                                    uint32_t                    cm_session_handle,
                                    uintptr_t                    client_src_handle,
                                    void*                       name_medata_param);
#else
MDM_INT_STATUS MDM_MDA_RetrieveMetadataByNameFromCMDC(
                                    uint32_t                    cm_session_handle,
                                    uint32_t                    client_src_handle,
                                    void*                       name_medata_param);
#endif /* ENABLE_LP64_SUPPORT */

MDM_INT_STATUS MDM_MDA_ClearResponseFromCMDC(API_MDM_Response_Handle response_handle);

MDM_INT_STATUS MDM_MDA_CMDC_RetrieveDataInfoPtrForSessionHandle(
                                          uint32_t                cm_session_handle,
                                          MDM_CMDC_ASSET_INFO**   cmdc_asset_info);

MDM_INT_STATUS MDM_MDA_CMDC_RetrieveDataPtrForSessionHandle(
                                          uint32_t                cm_session_handle,
                                          MDM_CMDC_ASSET_INFO**   cmdc_asset_info);
                                          
MDM_INT_STATUS MDM_MDA_CMDC_DestroyResponse(API_MDM_Response_Handle response_handle);

#ifdef __cplusplus
}
#endif

#endif /*! __INC_MDA_CMDC_INTERNAL__ */



