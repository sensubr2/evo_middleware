/*******************************************************************************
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
 *  Project Name         : Rich Metadata
 *  Task/Module Name     : Rich Metadata
 *  File Name            : mdm.c
 *  Author               : Abhoy Goyal
 *  Originated           : 06-09-2011
 *
 *  Description          : AppEngine source file for rich metadata module.
 *
 *******************************************************************************/
/* Std includes */
#include "type.h"

#ifdef FEATURE_RICH_METADATA
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"

/* MDM Specific includes. */
#include "apimdm.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "appevent.h"
#include "mdm.h"
#include "istorage.h"
#include "applog.h"
#ifdef FEATURE_SYSTEM_HEALTH_REPORT
#include "systemreport.h"
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_METADATA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define MDM_USER_TAG_MASK (0xFF)

/* Indicate the maximum number that to be requested from MDM. */
#define MAX_SYNC_REQUEST_COUNT      (0xFFFF)

/********************************* Local Macros *******************************/

/********************************* Local Structures ***************************/

/*************************** Static Data **************************************/
/* Function pointers registered for Metadata response call backs.*/
static MetadataResponseCallbackHandler f_notify_metadata_response[MDM_MODULE_TAG_MAX];

/****************************Static Functions Declaration *********************/
static void MdmResponseListenerClbk(_in_ API_MDM_NOTIFY_RESPONSE *response);

static BOOLEAN isValidRequestParams(API_MDM_Request_Handle request_handle, ULONG request_type);
#ifdef FEATURE_SYSTEM_HEALTH_REPORT
static ULONG GetURLRequestFlagForMDMErrorId(ULONG error_id);
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */

/***************************** EXTERNAL FUNCTIONS *******************************/
STATUS ENGAPIMDMCreateMetadataSet(_in_ API_MDM_METADATA_PROPERTIES *integer_property_array,
    _in_ USHORT integer_param_len, _in_ UBYTE **string_property_array,
    _in_ USHORT string_property_len, _out_ API_MDM_MetadataSet_Handle *dataset_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMCreateMetadataSet"));

    EPGE_DBG(("ENGAPIMDMCreateMetadataSet:\n integer_property_array: [0x%x]"
        "\n integer_param_len: [%u]"
        "\n string_property_array: [0x%x]"
        "\n string_property_len: [%u]", integer_property_array, integer_param_len,
        string_property_array, string_property_len));

    if (((0U == string_property_len) && (0U == integer_param_len)) ||
          ((0U != integer_param_len) && (NULL == integer_property_array)) ||
          ((0U != string_property_len) && (NULL == string_property_array)) ||
          (NULL == dataset_handle))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMCreateMetadataSet: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMCreateMetadataSet"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmCreateMetaDataSet(integer_param_len, integer_property_array,
        string_property_len, string_property_array, dataset_handle);

    EPGE_DBG(("ENGAPIMDMCreateMetadataSet: APIMdmCreateMetaDataSet() returned"
        " status: [0x%x] dataset handle: [0x%x]", mdm_status, *dataset_handle));

    EPGE_EXIT_DBG(("ENGAPIMDMCreateMetadataSet"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMDestroyMetaDataSet(_in_ API_MDM_MetadataSet_Handle dataset_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMDestroyMetaDataSet"));

    EPGE_DBG(("ENGAPIMDMDestroyMetaDataSet: dataset_handle: [0x%x]", dataset_handle));

    if (dataset_handle == API_MDM_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("ENGAPIMDMDestroyMetaDataSet: Invalid handle passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMDestroyMetaDataSet"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmDestroyMetaDataSet(dataset_handle);

    EPGE_DBG(("ENGAPIMDMDestroyMetaDataSet: APIMdmDestroyMetaDataSet() returned"
        " status: [0x%x]", mdm_status));

    EPGE_EXIT_DBG(("ENGAPIMDMDestroyMetaDataSet"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMCreateRequest(_in_out_ API_MDM_Request_Handle *request_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMCreateRequest"));

    EPGE_DBG(("ENGAPIMDMCreateRequest: request handle: [0x%x]", request_handle));

    if (request_handle == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIMDMCreateRequest: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMCreateRequest"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmCreateRequest(request_handle);

    EPGE_DBG(("ENGAPIMDMCreateRequest: APIMdmCreateRequest() returned"
        " status: [0x%x] request handle: [0x%x]", mdm_status, *request_handle));

    EPGE_EXIT_DBG(("ENGAPIMDMCreateRequest"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMConfigureRequest(MDM_MODULE_TAG module_tag,
    _in_ API_MDM_Request_Handle request_handle, _in_ ULONG request_type,
    _in_ API_MDM_MetadataSet_Handle dataset_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;
    API_MDM_REQUEST_CONFIG_PARAMS_INFO config_params = {0,};

    EPGE_ENTRY_DBG(("ENGAPIMDMConfigureRequest"));

    EPGE_DBG(("ENGAPIMDMConfigureRequest: Configuring request: request_handle: [0x%x]"
        " request_type: [%u] dataset_handle: [0x%x]", request_handle, request_type,
        dataset_handle));

    if (!isValidRequestParams(request_handle, request_type))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMConfigureRequest: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMConfigureRequest"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    config_params.config_type = API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_params.config_details.config_params.retrieval_type = request_type;
    config_params.config_details.config_params.retrieval_source = API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_params.config_details.config_params.metadata_handle = dataset_handle;
    config_params.config_details.config_params.p_dataset_id = NULL;
    config_params.config_details.config_params.user_tag = module_tag;
    config_params.config_details.config_params.res_callback = MdmResponseListenerClbk;

    mdm_status = APIMdmConfigureRequest(request_handle, &config_params);

    EPGE_DBG(("ENGAPIMDMConfigureRequest: APIMdmConfigureRequest() returned"
        " status: [0x%x]", mdm_status));

    EPGE_EXIT_DBG(("ENGAPIMDMConfigureRequest"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMPerformRequest(_in_ REQUEST_INFO *request_info,
    _in_ ULONG request_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMPerformRequest"));

    EPGE_DBG(("ENGAPIMDMPerformRequest: request_handle: [0x%x]"
        " request_info: [0x%x]", request_handle, request_info));

    if ((request_info == NULL) || (request_handle == API_MDM_INVALID_HANDLE))
    {
        EPGE_ERROR_DBG(("ENGAPIMetadataPerformRequest: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMPerformRequest"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIMDMPerformRequest: Configuring Filters: number of filters: [%u]",
        request_info->num_of_filters));

    /* 1. Set the filter params. */
    mdm_status = APIMdmConfigureFilterParams(request_handle, request_info->num_of_filters,
        request_info->filter_params);
    if ((request_info->sort_params != NULL) && (request_info->num_sort_params > 0))
    {
        mdm_status |= APIMdmConfigureSortParams (request_handle, request_info->num_sort_params,
            request_info->sort_params);
        EPGE_DBG(("ENGAPIMDMPerformRequest: SortCriteria Set in the Metadata request"
            " status: [0x%x]", mdm_status));
    }

    if (mdm_status == API_MDM_STATUS_OK)
    {
        mdm_status = APIMdmPerformRequest(request_handle);
        EPGE_DBG(("ENGAPIMDMPerformRequest: APIMdmPerformRequest() returned"
            " status: [0x%x]", mdm_status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIMDMPerformRequest: APIMdmConfigureFilterParams() returned"
            " status: [0x%x]", mdm_status));
    }

    EPGE_EXIT_DBG(("ENGAPIMDMPerformRequest"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMCancelRequest(_in_ ULONG request_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMCancelRequest"));

    EPGE_DBG(("ENGAPIMDMCancelRequest: request_handle: [0x%x]",
        request_handle));

    if (request_handle == API_MDM_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("ENGAPIMDMCancelRequest: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMCancelRequest"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmCancelRequest(request_handle);

    EPGE_DBG(("ENGAPIMDMCancelRequest: APIMdmCancelRequest() returned"
        " status: [0x%x]", mdm_status));

    EPGE_EXIT_DBG(("ENGAPIMDMPCancelRequest"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMDestroyRequest(_in_ ULONG request_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMDestroyRequest"));

    EPGE_DBG(("ENGAPIMDMDestroyRequest: request_handle: [0x%x]",
        request_handle));

    if (request_handle == API_MDM_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("ENGAPIMDMDestroyRequest: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMDestroyRequest"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmDestroyRequest(request_handle);

    EPGE_DBG(("ENGAPIMDMDestroyRequest: APIMdmDestroyRequest() returned"
        " status: [0x%x]", mdm_status));

    EPGE_EXIT_DBG(("ENGAPIMDMDestroyRequest"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMGetListSize(_in_ ULONG parent_handle, _in_ ULONG property_type,
    _in_ ULONG request_type, _in_out_ ULONG *list_size)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMGetListSize"));

    EPGE_DBG(("ENGAPIMDMGetListSize: parent_handle: [0x%x] request_type: [%u]"
        " property_type: [%d] list_size: [0x%x]",
        parent_handle, request_type, property_type, list_size));

    if ((list_size == NULL) || !isValidRequestParams((API_MDM_Request_Handle)parent_handle, request_type))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMGetListSize: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMGetListSize"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmGetNumDataSet(parent_handle, property_type, request_type,
        (uint32_t *)list_size);

    EPGE_DBG(("ENGAPIMDMGetListSize: APIMdmGetNumDataSet() returned"
        " status: [0x%x], list_size: [%d]", mdm_status, *list_size));

    EPGE_EXIT_DBG(("ENGAPIMDMGetListSize"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMGetDataSetHandles(_in_ API_MDM_Object_Handle parent_handle,
    _in_ ULONG requested_size, _in_ ULONG property_type, _in_ ULONG request_type,
    _in_ ULONG start_index, _in_out_ API_MDM_Object_Handle *data_handle_array)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMGetDataSetHandles"));

    EPGE_DBG(("ENGAPIMDMGetDataSetHandles: parent_handle: [0x%x] requested_size: [%d]"
        " property_type: [%d] start_index: [%d] data_handle_array: [0x%x]"
        " request_type: [%u]",
        parent_handle, requested_size, property_type, start_index, data_handle_array,
        request_type));

    if ((data_handle_array == NULL) || !isValidRequestParams(parent_handle, request_type))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMGetDataSetHandles: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMGetDataSetHandles"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmGetDataSetHandles(parent_handle, property_type, request_type,
        start_index, (uint32_t *)&requested_size, data_handle_array);

    EPGE_DBG(("ENGAPIMDMGetDataSetHandles: APIMdmGetDataSetHandles() returned"
        " status: [0x%x]", mdm_status));

    EPGE_EXIT_DBG(("ENGAPIMDMGetDataSetHandles"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMDestroyResponse(_in_ ULONG response_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMDestroyResponse"));

    EPGE_DBG(("ENGAPIMDMDestroyResponse: response_handle: [0x%x]", response_handle));

    if (response_handle == API_MDM_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("ENGAPIMDMDestroyResponse: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMDestroyResponse"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmFreeResponse(response_handle);

    EPGE_DBG(("ENGAPIMDMDestroyResponse: APIMdmFreeResponse() returned"
        " status: [0x%x]", mdm_status));

    EPGE_EXIT_DBG(("ENGAPIMDMDestroyResponse"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMRetrieveMetadata(_in_ API_MDM_Object_Handle *object_handle,
        _in_ ULONG start_index, _in_ ULONG num_of_data, _in_out_ API_MDM_DATA *req_metadata)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMRetrieveMetadata"));

    EPGE_DBG(("ENGAPIMDMRetrieveMetadata: object_handle: [0x%x] start_index: [%d]"
        " num_of_data: [%d] req_metadata: [0x%x]",
        object_handle, start_index, num_of_data, req_metadata));

    if ((object_handle == NULL) || (*object_handle == API_MDM_INVALID_HANDLE)
        || (req_metadata == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMRetrieveMetadata: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMRetrieveMetadata"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmRetrieveMetaData(object_handle, start_index,
        (uint32_t *)&num_of_data, req_metadata);

    EPGE_DBG(("ENGAPIMDMRetrieveMetadata: APIMdmRetrieveMetaData() returned"
        " status: [0x%x]", mdm_status));

    EPGE_EXIT_DBG(("ENGAPIMDMRetrieveMetadata"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMRetrieveMetadataByName(_in_ API_MDM_Object_Handle object_handle,
    _in_ UBYTE *property_name, _in_ ULONG property_data_type,
    _in_out_ API_MDM_DATA *metadata)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMRetrieveMetadataByName"));

    EPGE_DBG(("ENGAPIMDMRetrieveMetadataByName: object_handle: [0x%x] property_name: [%s]"
        " property_data_type: [%d] metadata: [0x%x]",
        object_handle, property_name, property_data_type, metadata));

    if ((object_handle == API_MDM_INVALID_HANDLE) || (metadata == NULL) ||
        (property_name == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMRetrieveMetadataByName: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMRetrieveMetadataByName"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmRetrieveMetaDataByName(object_handle, property_name,
        property_data_type, metadata->request_data_ptr.p_extended_content_data);

    EPGE_DBG(("ENGAPIMDMRetrieveMetadataByName: APIMdmRetrieveMetaDataByName() returned"
        " status: [0x%x]", mdm_status));

    EPGE_EXIT_DBG(("ENGAPIMDMRetrieveMetadataByName"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMRequestCacheInfo(_out_ API_MDM_Request_Handle* req_handle, 
    _in_out_ API_MDM_CACHE_REQUEST_INFO* req_info)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMRequestCacheInfo"));

    EPGE_DBG(("ENGAPIMDMRequestCacheInfo: req_info: [0x%x] req_handle: [0x%x]",
        req_info, req_handle));

    if ((req_handle == NULL) || (req_info == NULL) || (req_info->num_filters == 0))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMRequestCacheInfo: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMRequestCacheInfo"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    /* Indicate the maximum number that to be requested from MDM. */
    req_info->request_count = MAX_SYNC_REQUEST_COUNT;

    mdm_status = APIMdmRequestCacheInfo(req_info, req_handle);

    EPGE_DBG(("ENGAPIMDMRequestCacheInfo: APIMdmRequestCacheInfo() returned"
        " status: [0x%x] req_handle: [0x%x]", mdm_status, *req_handle));

    EPGE_EXIT_DBG(("ENGAPIMDMRequestCacheInfo"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}
#ifdef FEATURE_DEBUG_DIAGNOSTICS
STATUS ENGAPIMDMGetDiagnosticInfo(_in_ ULONG feature_id, 
                            _out_ UBYTE * diaginfo_buffer, _in_ USHORT buffer_size)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
    if ((feature_id != 0) && (diaginfo_buffer != NULL))
    {
        mdm_status = APIDBG_MDM_GetDiagnosticsInfo(
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL, diaginfo_buffer, buffer_size);
    }
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
#else
    return mdm_status;
#endif
}

#endif

STATUS ENGAPIMDMRetrieveCacheInfo(_in_ API_MDM_Request_Handle req_handle,
        _in_ ULONG start_index, _in_out_ ULONG* num_of_data, 
        _in_out_ API_MDM_DATA *req_metadata)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMRetrieveCacheInfo"));

    EPGE_DBG(("ENGAPIMDMRetrieveCacheInfo: req_handle: [0x%x] start_index: [%d]"
        " num_of_data: [0x%x] req_metadata: [0x%x]",
        req_handle, start_index, num_of_data, req_metadata));

    if ((req_handle == API_MDM_INVALID_HANDLE) || (req_metadata == NULL) ||
        (num_of_data == NULL) || (*num_of_data == 0))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMRetrieveCacheInfo: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMRetrieveCacheInfo"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status =
        APIMdmRetrieveCacheInfo(req_handle, start_index, (uint32_t *)num_of_data,
                                req_metadata);

    EPGE_DBG(("ENGAPIMDMRetrieveCacheInfo: APIMdmRetrieveMetaData() returned"
        " status: [0x%x] num_of_data: [%d]", mdm_status, *num_of_data));

    EPGE_EXIT_DBG(("ENGAPIMDMRetrieveCacheInfo"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

STATUS ENGAPIMDMDestroyCacheRequest(_in_ API_MDM_Request_Handle req_handle)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMDMDestroyCacheRequest"));

    EPGE_DBG(("ENGAPIMDMDestroyCacheRequest: req_handle: [0x%x]", req_handle));

    if (req_handle == API_MDM_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("ENGAPIMDMDestroyCacheRequest: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIMDMDestroyCacheRequest"));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    mdm_status = APIMdmDestroyCacheResponse(req_handle);

    EPGE_DBG(("ENGAPIMDMDestroyCacheRequest: APIMdmDestroyCacheResponse() returned"
        " status: [0x%x]", mdm_status));

    EPGE_EXIT_DBG(("ENGAPIMDMDestroyCacheRequest"));
    return SYSTEM_STATUS_GET_STATUS(mdm_status);
}

void ENGAPIMDMRegisterResponseListener(MDM_MODULE_TAG module_tag, _in_ MetadataResponseCallbackHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIMDMRegisterResponseListener"));

    if (module_tag < MDM_MODULE_TAG_MAX )
    {
        EPGE_DBG(("ENGAPIMDMRegisterResponseListener: registered handler [0x%x]",
        handler));
        f_notify_metadata_response[module_tag] = handler;
    }

    EPGE_EXIT_DBG(("ENGAPIMDMRegisterResponseListener"));
}

#ifdef FEATURE_SYSTEM_HEALTH_REPORT
STATUS ENGAPIMDMSystemReportCreateURL(_in_ APP_SYS_REPORT_PARAMS *params,
                                                  _out_ ULONG *request_id,
                                                  _out_ UBYTE **url)
{
    SYSTEM_REPORT_REQUEST request;
    SYS_REPORT_STATUS status = SYS_REPORT_STATUS_NOT_OK;

    if((params == NULL) || (request_id == NULL) || (url == NULL))
    {
        return MDM_STATUS_INVALID_PARAMETER;
    }
    EPGE_ENTRY_DBG(("ENGAPIMDMSystemReportCreateURL"));
    request.request_flag = GetURLRequestFlagForMDMErrorId(params->error_id);
    request.app_data = &(params->app_data);
    status = ENGAPISysReportCreateURLRequest(&request, request_id, url);
    EPGE_DBG(("ENGAPIMDMSystemReportCreateURL: status = [%x] Url = [%s]", status, *url));
    return status;
}
static ULONG GetURLRequestFlagForMDMErrorId(ULONG error_id)
{
    ULONG flag = 0;
    switch (error_id)
    {
        case API_MDM_ERROR_ID_EXT_HTTP_COULDNT_CONNECT:
             flag = SYS_REQUEST_FLAG_IP_STATUS;
             break;
        default:
            break;
    }
    EPGE_DBG(("GetURLRequestFlagForMDMErrorId: flag = [%d] ", flag));
    return flag;
}
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */
/*******************************************************************************
                  FUNCTIONS USED INTERNALLY IN APPENGINE MODULE
*******************************************************************************/
void MDM_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("MDM_InitGlobals"));

    memset(f_notify_metadata_response,0x00,
                sizeof(MetadataResponseCallbackHandler)* MDM_MODULE_TAG_MAX);
    EPGE_EXIT_DBG(("MDM_InitGlobals"));
}

void MDM_Init(void)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("MDM_Init"));

    mdm_status = APIMdmInitialize();
    EPGE_DBG(("MDM_Init: APIMdmInitialize() returned status: [0x%x]", mdm_status));

    EPGE_EXIT_DBG(("MDM_Init"));
}

STATUS MDM_Handler(_in_ ULONG event, _in_ void* payload)
{
    AP_PL_METADATA_EVENT *status_payload = (AP_PL_METADATA_EVENT *)payload;
    API_MDM_NOTIFY_RESPONSE *md_resp = NULL;
    STATUS status = OK;
    MDM_MODULE_TAG module_tag = MDM_MODULE_TAG_NATIVE;

    if (status_payload != NULL)
    {
        EPGE_DBG(("MDM_Handler: Event = [%u] ", status_payload->event));

        switch (status_payload->event)
        {
        case MDM_EV_REQUEST:
            md_resp = &status_payload->data.pl_md_resp;
            if (md_resp != NULL)
            {
                module_tag = md_resp->user_tag & MDM_USER_TAG_MASK;
                EPGE_DBG(("MDM_Handler: module_tag = [%u] ", module_tag));
                if (f_notify_metadata_response[module_tag] != NULL)
                {
                    EPGE_DBG(("MDM_Handler: request_handle: [0x%x] status: [%d]"
                        " request_type: [0x%x] error_response: [0x%x] response_handle: [0x%x]",
                        md_resp->request_handle, SYSTEM_STATUS_GET_STATUS(md_resp->status),
                        md_resp->retrieval_type, md_resp->error_response, md_resp->response_handle));
                    f_notify_metadata_response[module_tag](md_resp->request_handle,
                        SYSTEM_STATUS_GET_STATUS(md_resp->status),
                        md_resp->retrieval_type, md_resp->error_response,
                        md_resp->response_handle);
                    /* Free the momory allocated for error response. */
                    if (md_resp->error_response != NULL)
                    {
                        APIFree(md_resp->error_response->p_description);
                        APIFree(md_resp->error_response);
                        md_resp->error_response->p_description = NULL;
                        md_resp->error_response = NULL;
                    }
                }
                else
                {
                    /* Destroy the response handle as it is of no use now.*/
                    ENGAPIMDMDestroyResponse(md_resp->response_handle);
                }
            }
            break;

        default:
            EPGE_DBG(("MDM_Handler: Unknown MDM Event."));
            break;
        }
    }

    return status;
}

/********************** Static methods. *************************************/
/* This is a callback function, registered with MDM for notifying the asynchronous
   activities. Engine will self post the response to the AppTask and no other
   operation will be performed here. */
static void MdmResponseListenerClbk(_in_ API_MDM_NOTIFY_RESPONSE *response)
{
    AP_PL_METADATA_EVENT md_event = {0};
    API_MDM_ERROR_RESPONSE *error_response = NULL;
    STATUS status = ERROR;

    EPGE_DBG(("MdmResponseListenerClbk: response: [0x%x]", response));
    if (response != NULL)
    {
        EPGE_DBG(("MdmResponseListenerClbk: request_handle: [0x%x] response_handle: [0x%x]"
            " status: [0x%x] total: [%d]",
            response->request_handle, response->response_handle,
            response->status, response->total));

        md_event.event = MDM_EV_REQUEST;

        md_event.data.pl_md_resp.request_handle = response->request_handle;
        md_event.data.pl_md_resp.response_handle = response->response_handle;
        md_event.data.pl_md_resp.retrieval_type = response->retrieval_type;
        md_event.data.pl_md_resp.user_tag = response->user_tag;
        md_event.data.pl_md_resp.status = response->status;
        md_event.data.pl_md_resp.total = response->total;
        md_event.data.pl_md_resp.error_response = NULL;

        /* Copy error response. */
        if (response->error_response != NULL)
        {
            /* Create the memory for error response. This memory will be freed
               after notifying to EPG. */
            error_response = (API_MDM_ERROR_RESPONSE *)APIMalloc(sizeof(API_MDM_ERROR_RESPONSE));

            if (error_response != NULL)
            {
                error_response->error_id = response->error_response->error_id;
                error_response->error_source = response->error_response->error_source;
                error_response->num_descriptions = 0;
                error_response->p_description = NULL;

                if (response->error_response->num_descriptions > 0)
                {
                    /* Allocate memory for p_descriptions. */
                    error_response->p_description =
                        (SYSTEMSTRING_Handle *)
                            APIMalloc(sizeof(SYSTEMSTRING_Handle) * response->error_response->num_descriptions);

                    if (error_response->p_description != NULL)
                    {
                        memcpy(error_response->p_description, response->error_response->p_description,
                            (response->error_response->num_descriptions) * sizeof(SYSTEMSTRING_Handle));

                        error_response->num_descriptions = response->error_response->num_descriptions;
                    }
                }
                md_event.data.pl_md_resp.error_response = error_response;
            }
        }

        status = APISendSelfEvent(AP_EV_MISC_RICH_METADATA_EVENT, &md_event,
            sizeof(AP_PL_METADATA_EVENT));
        EPGE_DBG(("MdmResponseListenerClbk: APISendSelfEvent() returned: [0x%x]", status));
    }
    else
    {
        EPGE_ERROR_DBG(("MdmResponseListenerClbk: response NULL !"));
    }

    return;
}

static BOOLEAN isValidRequestParams(API_MDM_Request_Handle request_handle, ULONG request_type)
{
    BOOLEAN validParams = TRUE;
    
    if ((request_handle == API_MDM_INVALID_HANDLE) ||
        (request_type < API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL) ||
        (request_type > API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH))

    {
        validParams = FALSE;
    }

    return validParams;
}
#endif /* FEATURE_RICH_METADATA */

