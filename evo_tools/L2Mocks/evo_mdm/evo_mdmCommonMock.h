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
 * evo_mdmCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 13-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
    for apimdm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef EVO_MDM_MOCK_HEADER
#define EVO_MDM_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif
/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_handle.h"
#include "systemstring.h"
#include "systemalarm.h"
#include "memman_api.h"
#include "memman.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "systemutil_xml.h"
#include "systemtime.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apiofs.h"
#include "apitype.h"

/*lint -e760 */
#include "deviceman.h"
#include "content_util.h"
#include "sam.h"
/*lint +e760 */

#include "apimdm.h"
/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_mda_interface.h"
#include "mdm_client_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_utils.h"
#include "mdm_storage.h"
#include "mdm_mda_http.h"
#include "mdm_chl_cm_client.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_log.h"
#include "mdm_api_common.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class evo_mdmCommonMock
 * @brief Mock class for all public APIs in apimdm.h
 */
class evo_mdmCommonMock : public EvoModuleMock
{
public:
    virtual ~evo_mdmCommonMock(){}

    // Mock APIs for apimdm.h public functions - General/Initialization APIs
    MOCK_METHOD(API_MDM_STATUS, API_MDM_Init, (), ());
    MOCK_METHOD(API_MDM_STATUS, API_MDM_SetSiLang, (ISO639 * lang), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmInitialize, (), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmRegisterClientInfo, (API_MDM_CLIENT_INFO client_info), ());

    // Mock APIs for Metadata Set Management
    MOCK_METHOD(API_MDM_STATUS, APIMdmCreateMetaDataSet, (uint32_t num_of_items, API_MDM_METADATA_PROPERTIES *p_metadata_list, uint32_t num_strings, uint8_t **p_metadata_property_name, API_MDM_MetadataSet_Handle *p_metadata_handle), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmDestroyMetaDataSet, (API_MDM_MetadataSet_Handle metadata_handle), ());

    // Mock APIs for Request Management
    MOCK_METHOD(API_MDM_STATUS, APIMdmCreateRequest, (API_MDM_Request_Handle *p_request_handle), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmConfigureRequest, (API_MDM_Request_Handle request_handle, API_MDM_REQUEST_CONFIG_PARAMS_INFO *p_config_params), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmConfigureFilterParams, (API_MDM_Request_Handle request_handle, uint32_t num_filters, API_MDM_FILTER_CONFIG_PARAMS *p_filter_params), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmConfigureSortParams, (API_MDM_Request_Handle request_handle, uint32_t num_sort_params, API_MDM_SORT_CONFIG_PARAMS *p_sort_params), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmPerformRequest, (API_MDM_Request_Handle request_handle), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmCancelRequest, (API_MDM_Request_Handle request_handle), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmDestroyRequest, (API_MDM_Request_Handle request_handle), ());

    // Mock APIs for Data Retrieval
    MOCK_METHOD(API_MDM_STATUS, APIMdmGetNumDataSet, (API_MDM_Object_Handle generic_handle, API_MDM_METADATA_PROPERTIES metadata_prop_type, API_MDM_RETRIEVAL_TYPE metadata_retrieval_type, uint32_t *p_num_objects), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmGetDataSetHandles, (API_MDM_Object_Handle parent_handle, API_MDM_METADATA_PROPERTIES metadata_sub_property, API_MDM_RETRIEVAL_TYPE metadata_retrieval_type, uint32_t start_index, uint32_t *p_num_handle_requested, API_MDM_Object_Handle *p_metadata_sub_handle), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmRetrieveMetaData, (API_MDM_Object_Handle *p_object_handle, uint32_t start_index, uint32_t *p_num_elements, API_MDM_DATA *p_data), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmRetrieveMetaDataByName, (API_MDM_Object_Handle object_handle, uint8_t *p_property_name, API_MDM_DATA_TYPE property_type, void *p_data), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmFreeResponse, (API_MDM_Response_Handle response_handle), ());

    // Mock APIs for Data Acquisition - Thumbnail/Channel Logo
    MOCK_METHOD(API_MDM_STATUS, APIMdmConfigureDataAcquisitionParam, (uint32_t num_localization, API_MDM_LOCALIZATION_INFO *localization_config, API_MDM_MEDIA_CONFIG_PARAMS *data_config), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmRequestMetaData, (API_MDM_ASSET_CONFIG_PARAMS *data_config, API_MDM_IMAGE_DATA_INFO *data_info, API_MDM_APP_LISTENER listener, API_MDM_HANDLE *req_handle), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmRequestMetaDataSync, (API_MDM_METADATA_CONFIG *data_config, API_MDM_METADATA_INFO *data_acq_info), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmClearDataAcquisitionParam, (API_MDM_MEDIA_CONFIG_PARAMS *data_config), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmDestroyData, (API_MDM_HANDLE req_handle, uint8_t *data_ptr), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmGetDownloadStatus, (API_MDM_ASSET_CONFIG_PARAMS asset_config, bool *status), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmGetDiagnosticsInfo, (API_MDM_ASSET_CONFIG_PARAMS asset_config, API_MDM_PROPERTY_INFO *diag_info), ());

    // Mock APIs for Cache Management
    MOCK_METHOD(API_MDM_STATUS, APIMdmGetCacheObjects, (uint32_t num_filters, API_MDM_FILTER_CONFIG_PARAMS *p_filter_params, uint32_t request_index, uint32_t request_count, API_MDM_CACHE_REQUEST_INFO *cache_req_info, API_MDM_Response_Handle *p_response_handle), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmClearCache, (API_MDM_ASSET_CONFIG_PARAMS *asset_config), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmGetCacheStatus, (API_MDM_ASSET_CONFIG_PARAMS asset_config, bool *cache_status), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmRequestCacheInfo, (API_MDM_CACHE_REQUEST_INFO *cache_request_info, API_MDM_Response_Handle *response_handle), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmRetrieveCacheInfo, (API_MDM_Response_Handle response_handle, uint32_t start_index, uint32_t *p_num_elements, API_MDM_DATA *p_data), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmDestroyCacheResponse, (API_MDM_Response_Handle response_handle), ());

    // Mock APIs for VOD Database Management
    MOCK_METHOD(API_MDM_STATUS, APIMdmVODGetDownloadStatus, (API_MDM_DOWNLOAD_STATUS_DATA *download_status), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmVODDBConfigure, (), ());

    // Mock APIs for Subscriber Management
    MOCK_METHOD(API_MDM_STATUS, APIMdmSubscriberInfoSet, (API_MDM_SUBSCRIBER_TYPE subscriber_type, ULONG subscriber_value), ());
    MOCK_METHOD(API_MDM_STATUS, APIMDMSetSubscriberInfo, (API_MDM_SUBSCRIBER_INFO *subscriber_info), ());

    // Mock APIs for Property Management
    MOCK_METHOD(API_MDM_STATUS, APIMDMSetProperty, (API_MDM_PROPERTY_TYPE prop_type, void *value), ());
    MOCK_METHOD(API_MDM_STATUS, APIMdmRetrieveProperty, (API_MDM_ASSET_CONFIG_PARAMS asset_config, API_MDM_PROPERTY_TYPE info_type, API_MDM_PROPERTY_INFO* retrieve_info), ());

    // Mock APIs for Poster Management (Conditional)
    MOCK_METHOD(API_MDM_STATUS, APIMDMSetPosterAcquisitionInfo, (API_MDM_POSTER_INFO *poster_info, uint32_t num_posters), ());
    MOCK_METHOD(API_MDM_STATUS, APIMDMDeletePoster, (API_MDM_POSTER_INFO *del_poster_info), ());
    MOCK_METHOD(API_MDM_STATUS, APIMDMGetPosterStoragePath, (API_MDM_POSTER_INFO *poster_info, API_MDM_POSTER_PATH_INFO *poster_path), ());

    // Mock APIs for Reset and Diagnostics
    MOCK_METHOD(API_MDM_STATUS, APIMDMNotifyResetInfo, (), ());
    MOCK_METHOD(API_MDM_STATUS, APIMDMGetDiagnosticsPosterAcquitionInfo, (char *diaginfo_buffer, uint16_t buffer_size), ());
};

#endif /* EVO_MDM_MOCK_HEADER */
