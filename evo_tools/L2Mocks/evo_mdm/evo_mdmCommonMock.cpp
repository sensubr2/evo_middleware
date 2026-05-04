/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * evo_mdmCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 13-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for apimdm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "evo_mdmCommonMock.h"

extern "C" {

/* Mock Function Implementation - General/Initialization APIs */
API_MDM_STATUS API_MDM_Init()
{
    return (GetInstance<evo_mdmCommonMock>().API_MDM_Init());
}

API_MDM_STATUS API_MDM_SetSiLang(ISO639 * lang)
{
    return (GetInstance<evo_mdmCommonMock>().API_MDM_SetSiLang(lang));
}

API_MDM_STATUS APIMdmInitialize()
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmInitialize());
}

API_MDM_STATUS APIMdmRegisterClientInfo(API_MDM_CLIENT_INFO client_info)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmRegisterClientInfo(client_info));
}

/* Mock Function Implementation - Metadata Set Management */
API_MDM_STATUS APIMdmCreateMetaDataSet(
                                        uint32_t                     num_of_items,
                                        API_MDM_METADATA_PROPERTIES  *p_metadata_list,
                                        uint32_t                     num_strings,
                                        uint8_t                      **p_metadata_property_name,
                                        API_MDM_MetadataSet_Handle   *p_metadata_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmCreateMetaDataSet(num_of_items, p_metadata_list, num_strings, p_metadata_property_name, p_metadata_handle));
}

API_MDM_STATUS APIMdmDestroyMetaDataSet(API_MDM_MetadataSet_Handle metadata_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmDestroyMetaDataSet(metadata_handle));
}

/* Mock Function Implementation - Request Management */
API_MDM_STATUS APIMdmCreateRequest(API_MDM_Request_Handle *p_request_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmCreateRequest(p_request_handle));
}

API_MDM_STATUS APIMdmConfigureRequest(
                                 API_MDM_Request_Handle              request_handle,
                                 API_MDM_REQUEST_CONFIG_PARAMS_INFO  *p_config_params)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmConfigureRequest(request_handle, p_config_params));
}

API_MDM_STATUS APIMdmConfigureFilterParams(
                                        API_MDM_Request_Handle       request_handle,
                                        uint32_t                     num_filters,
                                        API_MDM_FILTER_CONFIG_PARAMS *p_filter_params)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmConfigureFilterParams(request_handle, num_filters, p_filter_params));
}

API_MDM_STATUS APIMdmConfigureSortParams(
                                        API_MDM_Request_Handle     request_handle,
                                        uint32_t                   num_sort_params,
                                        API_MDM_SORT_CONFIG_PARAMS *p_sort_params)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmConfigureSortParams(request_handle, num_sort_params, p_sort_params));
}

API_MDM_STATUS APIMdmPerformRequest(
                                    API_MDM_Request_Handle request_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmPerformRequest(request_handle));
}

API_MDM_STATUS APIMdmCancelRequest(
                                    API_MDM_Request_Handle request_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmCancelRequest(request_handle));
}

API_MDM_STATUS APIMdmDestroyRequest(
                                    API_MDM_Request_Handle request_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmDestroyRequest(request_handle));
}

/* Mock Function Implementation - Data Retrieval */
API_MDM_STATUS APIMdmGetNumDataSet(
                                    API_MDM_Object_Handle         generic_handle,
                                    API_MDM_METADATA_PROPERTIES   metadata_prop_type,
                                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    uint32_t                      *p_num_objects)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmGetNumDataSet(generic_handle, metadata_prop_type, metadata_retrieval_type, p_num_objects));
}

API_MDM_STATUS APIMdmGetDataSetHandles(
                                    API_MDM_Object_Handle         parent_handle,
                                    API_MDM_METADATA_PROPERTIES   metadata_sub_property,
                                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    uint32_t                      start_index,
                                    uint32_t                      *p_num_handle_requested,
                                    API_MDM_Object_Handle         *p_metadata_sub_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmGetDataSetHandles(parent_handle, metadata_sub_property, metadata_retrieval_type, start_index, p_num_handle_requested, p_metadata_sub_handle));
}

API_MDM_STATUS APIMdmRetrieveMetaData(
                                    API_MDM_Object_Handle  *p_object_handle,
                                    uint32_t                start_index,
                                    uint32_t                *p_num_elements,
                                    API_MDM_DATA            *p_data)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmRetrieveMetaData(p_object_handle, start_index, p_num_elements, p_data));
}

API_MDM_STATUS APIMdmRetrieveMetaDataByName(
                                          API_MDM_Object_Handle   object_handle,
                                          uint8_t                 *p_property_name,
                                          API_MDM_DATA_TYPE       property_type,
                                          void                    *p_data)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmRetrieveMetaDataByName(object_handle, p_property_name, property_type, p_data));
}

API_MDM_STATUS APIMdmFreeResponse(API_MDM_Response_Handle response_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmFreeResponse(response_handle));
}

/* Mock Function Implementation - Data Acquisition - Thumbnail/Channel Logo */
API_MDM_STATUS APIMdmConfigureDataAcquisitionParam(
                            uint32_t                     num_localization,
                            API_MDM_LOCALIZATION_INFO*   localization_config,
                            API_MDM_MEDIA_CONFIG_PARAMS* data_config)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmConfigureDataAcquisitionParam(num_localization, localization_config, data_config));
}

API_MDM_STATUS APIMdmRequestMetaData(
                                API_MDM_ASSET_CONFIG_PARAMS *         data_config,
                                API_MDM_IMAGE_DATA_INFO*              data_info,
                                API_MDM_APP_LISTENER                  listener,
                                API_MDM_HANDLE *                      req_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmRequestMetaData(data_config, data_info, listener, req_handle));
}

API_MDM_STATUS APIMdmRequestMetaDataSync(
                                API_MDM_METADATA_CONFIG *   data_config,
                                API_MDM_METADATA_INFO *     data_acq_info)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmRequestMetaDataSync(data_config, data_acq_info));
}

API_MDM_STATUS APIMdmClearDataAcquisitionParam(
                                          API_MDM_MEDIA_CONFIG_PARAMS * data_config)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmClearDataAcquisitionParam(data_config));
}

API_MDM_STATUS APIMdmDestroyData(
                        API_MDM_HANDLE  req_handle,
                        uint8_t*        data_ptr)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmDestroyData(req_handle, data_ptr));
}

API_MDM_STATUS APIMdmGetDownloadStatus(
                    API_MDM_ASSET_CONFIG_PARAMS    asset_config,
                    bool *                         status)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmGetDownloadStatus(asset_config, status));
}

API_MDM_STATUS APIMdmGetDiagnosticsInfo(
                    API_MDM_ASSET_CONFIG_PARAMS    asset_config,
                    API_MDM_PROPERTY_INFO *        diag_info)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmGetDiagnosticsInfo(asset_config, diag_info));
}

/* Mock Function Implementation - Cache Management */
API_MDM_STATUS APIMdmGetCacheObjects(
                                uint32_t num_filters,
                                API_MDM_FILTER_CONFIG_PARAMS *p_filter_params,
                                uint32_t request_index,
                                uint32_t request_count,
                                API_MDM_CACHE_REQUEST_INFO *cache_req_info,
                                API_MDM_Response_Handle *p_response_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmGetCacheObjects(num_filters, p_filter_params, request_index, request_count, cache_req_info, p_response_handle));
}

API_MDM_STATUS APIMdmClearCache(
                                API_MDM_ASSET_CONFIG_PARAMS *asset_config)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmClearCache(asset_config));
}

API_MDM_STATUS APIMdmGetCacheStatus(
                                    API_MDM_ASSET_CONFIG_PARAMS asset_config,
                                    bool *cache_status)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmGetCacheStatus(asset_config, cache_status));
}

API_MDM_STATUS APIMdmRequestCacheInfo(
                                    API_MDM_CACHE_REQUEST_INFO *cache_request_info,
                                    API_MDM_Response_Handle *response_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmRequestCacheInfo(cache_request_info, response_handle));
}

API_MDM_STATUS APIMdmRetrieveCacheInfo(
                                    API_MDM_Response_Handle response_handle,
                                    uint32_t start_index,
                                    uint32_t *p_num_elements,
                                    API_MDM_DATA *p_data)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmRetrieveCacheInfo(response_handle, start_index, p_num_elements, p_data));
}

API_MDM_STATUS APIMdmDestroyCacheResponse(
                                    API_MDM_Response_Handle response_handle)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmDestroyCacheResponse(response_handle));
}

/* Mock Function Implementation - VOD Database Management */
API_MDM_STATUS APIMdmVODGetDownloadStatus(
                                    API_MDM_DOWNLOAD_STATUS_DATA *download_status)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmVODGetDownloadStatus(download_status));
}

API_MDM_STATUS APIMdmVODDBConfigure()
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmVODDBConfigure());
}

/* Mock Function Implementation - Subscriber Management */
API_MDM_STATUS APIMdmSubscriberInfoSet(
                                        API_MDM_SUBSCRIBER_TYPE subscriber_type,
                                        ULONG subscriber_value)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmSubscriberInfoSet(subscriber_type, subscriber_value));
}

API_MDM_STATUS APIMDMSetSubscriberInfo(
                                        API_MDM_SUBSCRIBER_INFO *subscriber_info)
{
    return (GetInstance<evo_mdmCommonMock>().APIMDMSetSubscriberInfo(subscriber_info));
}

/* Mock Function Implementation - Property Management */
API_MDM_STATUS APIMDMSetProperty(
                                 API_MDM_PROPERTY_TYPE    prop_type,
                                 void *value)
{
    return (GetInstance<evo_mdmCommonMock>().APIMDMSetProperty(prop_type, value));
}

API_MDM_STATUS APIMdmRetrieveProperty(
                                            API_MDM_ASSET_CONFIG_PARAMS     asset_config,
                                            API_MDM_PROPERTY_TYPE           info_type,
                                            API_MDM_PROPERTY_INFO*          retrieve_info)
{
    return (GetInstance<evo_mdmCommonMock>().APIMdmRetrieveProperty(asset_config, info_type, retrieve_info));
}

/* Mock Function Implementation - Poster Management (Conditional) */
API_MDM_STATUS APIMDMSetPosterAcquisitionInfo(API_MDM_POSTER_INFO *poster_info, uint32_t num_posters)
{
    return (GetInstance<evo_mdmCommonMock>().APIMDMSetPosterAcquisitionInfo(poster_info, num_posters));
}

API_MDM_STATUS APIMDMDeletePoster(API_MDM_POSTER_INFO *del_poster_info)
{
    return (GetInstance<evo_mdmCommonMock>().APIMDMDeletePoster(del_poster_info));
}

API_MDM_STATUS APIMDMGetPosterStoragePath(API_MDM_POSTER_INFO *poster_info, API_MDM_POSTER_PATH_INFO *poster_path)
{
    return (GetInstance<evo_mdmCommonMock>().APIMDMGetPosterStoragePath(poster_info, poster_path));
}

/* Mock Function Implementation - Reset and Diagnostics */
API_MDM_STATUS APIMDMNotifyResetInfo()
{
    return (GetInstance<evo_mdmCommonMock>().APIMDMNotifyResetInfo());
}

API_MDM_STATUS APIMDMGetDiagnosticsPosterAcquitionInfo(char *diaginfo_buffer, uint16_t buffer_size)
{
    return (GetInstance<evo_mdmCommonMock>().APIMDMGetDiagnosticsPosterAcquitionInfo(diaginfo_buffer, buffer_size));
}

}

