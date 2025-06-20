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
 *  Project Name         : AppEngine
 *  Task/Module Name  : Metadata
 *  File Name               : mdm_util.c
 *  Author                   : Kartikay Singh
 *  Originated           : 08.12.2012
 *  Description          :  Contains util functionalities needed for MDM module.
 *******************************************************************************/

/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* CMCF Inc */
#include "systemtime.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"

/*MW service include*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* MDM Specific includes. */
#include "apimdm.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "mdm.h"
#include "applog.h"
#include "purchase.h"
#include "xtvsim.h"
#include "mdm_util.h"
#include "cmc_util.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_METADATA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

STATUS ENGAPIMdmUtilSetStringFilterParams(_in_ UBYTE *string_data ,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    USHORT str_len = 0;

    APIStrLen(string_data, &str_len);
    if (0 < str_len)
    {
        filter_param->config_info.p_config_value = APIMalloc(str_len);

        if (NULL != filter_param->config_info.p_config_value)
        {
            memcpy(filter_param->config_info.p_config_value, string_data, str_len);
            ((UBYTE *)filter_param->config_info.p_config_value)[str_len - 1] = '\0';
            status = MDM_STATUS_OK;
        }
        else
        {
            EPGE_ERROR_DBG(("DeSerializePlainStringFilterParams() <malloc fail> "));
        }
    }

    EPGE_DBG(("ENGAPIMdmUtilSetStringFilterParams: return status = %d",status));
    return status;
}

STATUS ENGAPIMdmUtilSetLongFilterParams(_in_ uint32_t *filter_data ,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    uint32_t * long_val = NULL;

    EPGE_DBG(("ENGAPIMdmUtilSetLongFilterParams: long val: [%d]", *filter_data));

    long_val = (uint32_t *)APIMalloc(sizeof(uint32_t));
    if (long_val != NULL)
    {
        /* Copy the value to the memory allocated. */
        *long_val = *filter_data;
        filter_param->config_info.p_config_value = (void *)long_val;
        status = MDM_STATUS_OK;
    }

    EPGE_DBG(("ENGAPIMdmUtilSetLongFilterParams: return status = %d",status));
    return status;
}

STATUS ENGAPIMdmUtilSetSystemStringFilterParams(_in_ UBYTE*string_data,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    USHORT str_len = 0;
    SYSTEMSTRING_Handle *string_handle = SYSTEMSTRING_NULL_HANDLE;

    string_handle = (SYSTEMSTRING_Handle *)APIMalloc(sizeof(SYSTEMSTRING_Handle));
    if (string_handle != NULL)
    {
        /* Create the system string and assign it to the output. */
        APIStrLen(string_data, &str_len);
        status = ENGAPICmcUtilCreateSystemString(string_data, (UBYTE *)"eng", str_len,
            string_handle);

        if (status == MDM_STATUS_OK)
        {
            filter_param->config_info.p_config_value = string_handle;
            EPGE_DBG(("ENGAPIMdmUtilSetSystemStringFilterParams: string_handle: [%x]",
                *string_handle));
        }
        else
        {
            /* SYSTEMSTRING_handle creation failed. Hence free the memory
               allocated for it. */
            APIFree(string_handle);
            string_handle = NULL;
        }
    }
    return status;
}

STATUS ENGAPIMdmUtilSetSystemLangFilterParams(_in_ UBYTE*string_data,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    SYSTEMLANG_ISO639 *sys_lang = NULL;
    SYSTEM_STATUS sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;

    sys_lang = (SYSTEMLANG_ISO639 *)APIMalloc(sizeof(SYSTEMLANG_ISO639));
    if (sys_lang != NULL)
    {
        sys_status = SYSTEMLANG_MapIso639(string_data, sys_lang);
        if (sys_status == SYSTEMLANG_STATUS_OK)
        {
            filter_param->config_info.p_config_value = (void *)sys_lang;
            EPGE_DBG(("ENGAPIMdmUtilSetSystemLangFilterParams: sys_lang: [%x]",
                *sys_lang));
            status = MDM_STATUS_OK;
        }
        else
        {
            /* SYSTEMLANG_Handle creation failed. Free the memory allocated for it. */
            APIFree(sys_lang);
            sys_lang = NULL;
            EPGE_ERROR_DBG(("ENGAPIMdmUtilSetSystemLangFilterParams: SYSTEMLANG_MapIso639() failed."));
        }
    }
    return status;
}

ULONG ENGAPIMdmUtilGetBasePropertyType(_in_ ULONG request_type)
{
    API_MDM_METADATA_PROPERTIES base_property_type = API_MDM_METADATA_UNDEF;

    switch (request_type) {
    case API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL:
    case API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY:
    case API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH:
        base_property_type = API_MDM_METADATA_BASE_CLASSIFICATION;
        break;
    case API_MDM_RETRIEVAL_TYPE_CONTENT_DELIVERY:
        base_property_type = API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY;
        break;
    case API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL:
        base_property_type = API_MDM_METADATA_BASE_CONTENT_DATA;
        break;
    case API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER:
    case API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER_LIST:
        base_property_type = API_MDM_METADATA_BASE_OFFER;
        break;
    case API_MDM_RETRIEVAL_TYPE_CATALOGUE_ID:
        base_property_type = API_MDM_METADATA_CATALOGUE_ID;
        break;
    default:
        break;
    }

    EPGE_DBG(("ENGAPIMdmUtilGetBasePropertyType:base_property_type[%d]",base_property_type));
    return (ULONG)base_property_type;
}

BOOLEAN ENGAPIMdmUtilIsListProperty(_in_ ULONG property_type)
{
    BOOLEAN is_list = FALSE;

    switch (property_type) {

        case API_MDM_METADATA_SUBTITLE_LANG_LIST:
        case API_MDM_METADATA_CREDITLIST:
        case API_MDM_METADATA_CREDIT_MEDIALIST:
        case API_MDM_METADATA_CLASSIFICATION_MEDIALIST:
        case API_MDM_METADATA_WEBKEY_INFO_LIST:
        case API_MDM_METADATA_KEYWORDS_LIST:
        case API_MDM_METADATA_AWARDS_LIST:
        case API_MDM_METADATA_CRITICS_REVIEW_LIST:
        case API_MDM_METADATA_AUDIO_LANG_LIST:
        case API_MDM_METADATA_MEDIA_INFO_LIST:
        case API_MDM_METADATA_GENRE_LIST:
        case API_MDM_METADATA_RELATED_MATERIAL_LIST:
        case API_MDM_METADATA_CLASSIFICATION_FILTERS:
        case API_MDM_METADATA_EXTENDED_DESCRIPTION:
        case API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS:
            is_list = TRUE;
            break;
        default:
            break;
    }

    return is_list;
}

API_MDM_RETRIEVAL_TYPE ENGAPIMdmUtilMapPropertyTypeToReqType(
                                      _in_ API_MDM_METADATA_PROPERTIES property)
{
    API_MDM_RETRIEVAL_TYPE retrieval_type = API_MDM_RETRIEVAL_TYPE_UNDEF;

    switch (property)
    {
    case API_MDM_METADATA_BASE_CONTENT_DATA:
    case API_MDM_METADATA_SYNOPSIS:
    case API_MDM_METADATA_SHORT_SYNOPSIS:
    case API_MDM_METADATA_LONG_SYNOPSIS:
    case API_MDM_METADATA_MARKETING_MSG:
    case API_MDM_METADATA_BROADCASTER:
    case API_MDM_METADATA_SUBTITLE_LANG_LIST:
    case API_MDM_METADATA_KEYWORDS_LIST:
    case API_MDM_METADATA_AWARDS_LIST:
    case API_MDM_METADATA_CRITICS_REVIEW_LIST:
    case API_MDM_METADATA_COPY_PROTECTION:
    case API_MDM_METADATA_HDCP:
    case API_MDM_METADATA_MACROVISION:
    case API_MDM_METADATA_AUDIO_LANG_LIST:
    case API_MDM_METADATA_DRM_FLAGS:
    case API_MDM_METADATA_AUDIO_DECRIPTION:
    case API_MDM_METADATA_CREDIT_MEDIALIST:
    case API_MDM_METADATA_SCORE:
    case API_MDM_METADATA_LOCATOR:
    case API_MDM_METADATA_CONTENT_ID_EXPIRY:
    case API_MDM_METADATA_SERIES_ID_EXPIRY:
    case API_MDM_METADATA_MIXSOURCE:
    case API_MDM_METADATA_MIXCONTENTID:
    case API_MDM_METADATA_CREDITLIST:
    case API_MDM_METADATA_WEBKEY_INFO_LIST:
    case API_MDM_METADATA_MEDIA_INFO_LIST:
    case API_MDM_METADATA_COLLAPSING_LOCATOR:
    case API_MDM_METADATA_GENRE_LIST:
    case API_MDM_METADATA_RELATED_MATERIAL_LIST:
    case API_MDM_METADATA_ORDERNUM:
    case API_MDM_METADATA_SUBTITLE_HOH:
    case API_MDM_METADATA_CONTENT_USAGE:
    case API_MDM_METADATA_EXTENDED_DESCRIPTION:
    case API_MDM_METADATA_PDL_CONTENT_TYPE:
    case API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME:
    case API_MDM_METADATA_FRIENDLY_NAME:
    case API_MDM_METADATA_IS_HEP_PURCHASED:
    case API_MDM_METADATA_REPORTED_VIEWED:
        retrieval_type = API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
        break;
    case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
    case API_MDM_METADATA_CONTENT_URI:
        retrieval_type = API_MDM_RETRIEVAL_TYPE_CONTENT_DELIVERY;
        break;
    case API_MDM_METADATA_BASE_OFFER:
    case API_MDM_METADATA_OFFER_FECM:
    case API_MDM_METADATA_OFFER_DRM_FLAGS:
    case API_MDM_METADATA_OFFER_FECM_LENGTH:
    case API_MDM_METADATA_OFFER_NAME:
    case API_MDM_METADATA_OFFER_PRIORITY:
    case API_MDM_METADATA_OFFER_LASTBUY_DATETIME:
        retrieval_type = API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER;
        break;
    case API_MDM_METADATA_BASE_CLASSIFICATION:
    case API_MDM_METADATA_CLASSIFICATION_DESCRIPTION:
    case API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
    case API_MDM_METADATA_CLASSIFICATION_FILTERS:
    case API_MDM_METADATA_CLASSIFICATION_MEDIALIST:
    case API_MDM_METADATA_CLASSIFICATION_ID:
    case API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
    case API_MDM_METADATA_CLASSIFICATION_LEAF_INFORMATION:
    case API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE:
        retrieval_type = API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL;
        break;
    case API_MDM_METADATA_CATALOGUE_ID:
        retrieval_type = API_MDM_RETRIEVAL_TYPE_CATALOGUE_ID;
        break;
    default:
        break;
    }

    return retrieval_type;
}

STATUS ENGAPIMdmUtilAllocateMetadataResource(_in_ API_MDM_METADATA_PROPERTIES property_type,
    _in_out_ API_MDM_DATA *request_data)
{
    static API_MDM_64BIT_UINT long_req_data = {0,};
    static SYSTEMSTRING_Handle string_handle = SYSTEMSTRING_NULL_HANDLE;
    static SYSTEMLOCATOR_Handle sysloc_handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    static ULONG integer_data = 0;
    static BOOLEAN boolean_data = FALSE;
    static xuint64_t double_long_data = {0, };
    STATUS status = MDM_STATUS_OK;

    /* As these are static fields, hence initialize it every time. */
    long_req_data.msb = 0;
    long_req_data.lsb = 0;

    memset(&double_long_data, 0, sizeof(xuint64_t));

    string_handle = SYSTEMSTRING_NULL_HANDLE;
    sysloc_handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    integer_data = 0;
    boolean_data = FALSE;

    EPGE_DBG(("ENGAPIMdmUtilAllocateMetadataResource: property_type: [%d]", property_type));
    request_data->metadata_property_type = property_type;

    /* Allocate memory corresponding to the property type passed. Pass
       the pointer to MDM for data to be filled. After Serializing,
       release the allocated memory. */
    switch (property_type)
    {
    case API_MDM_METADATA_BASE_CONTENT_DATA:
        request_data->request_data_ptr.p_base_content_data =
            (API_MDM_BASE_CONTENT_DATA *)APIMalloc(sizeof(API_MDM_BASE_CONTENT_DATA));
        if (request_data->request_data_ptr.p_base_content_data != NULL)
        {
            memset(request_data->request_data_ptr.p_base_content_data,
                0, (sizeof(API_MDM_BASE_CONTENT_DATA)));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    case API_MDM_METADATA_SYNOPSIS:
    case API_MDM_METADATA_SHORT_SYNOPSIS:
    case API_MDM_METADATA_LONG_SYNOPSIS:
    case API_MDM_METADATA_MARKETING_MSG:
    case API_MDM_METADATA_BROADCASTER:
    case API_MDM_METADATA_LOCATOR:
    case API_MDM_METADATA_COLLAPSING_LOCATOR:
    case API_MDM_METADATA_CLASSIFICATION_DESCRIPTION:
    case API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
    case API_MDM_METADATA_OFFER_FECM:
    case API_MDM_METADATA_CONTENT_URI:
    case API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE:
    case API_MDM_METADATA_OFFER_NAME:
    case API_MDM_METADATA_OBJECT_ID:
    case API_MDM_METADATA_CHANNEL_NAME:
    case API_MDM_METADATA_DISK_QUOTA_NAME:
    /* For this property, engine will get the string from MDM and parse it
       to extract the frequency and the same is returned to EPG. */
    case API_MDM_METADATA_SIGNUP_CRID_INFO:
    case API_MDM_METADATA_OPPV_OPCODE:
    case API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME:
    case API_MDM_METADATA_FRIENDLY_NAME:
    case API_MDM_METADATA_REPORTED_VIEWED:
        request_data->request_data_ptr.p_extended_content_data = (void *)&string_handle;
        break;
    case API_MDM_METADATA_PURCHASE_INFO:
        request_data->request_data_ptr.p_purchase_info =
            (API_MDM_PURCHASE_INFO_DETAILS *)APIMalloc(sizeof(API_MDM_PURCHASE_INFO_DETAILS));
        if (request_data->request_data_ptr.p_purchase_info != NULL)
        {
            memset(request_data->request_data_ptr.p_purchase_info,
                0, (sizeof(API_MDM_PURCHASE_INFO_DETAILS)));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    case API_MDM_METADATA_CATALOGUE_ID:
        request_data->request_data_ptr.p_catalogue_id =
            (API_MDM_CATALOGUE_ID *)APIMalloc(sizeof(API_MDM_CATALOGUE_ID));
        if (request_data->request_data_ptr.p_catalogue_id != NULL)
        {
            memset(request_data->request_data_ptr.p_catalogue_id,
                0, (sizeof(API_MDM_CATALOGUE_ID)));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    case API_MDM_METADATA_CLASSIFICATION_ID:
    case API_MDM_METADATA_PDL_ASSET_ID:
    case API_MDM_METADATA_PDL_CATALOGUE_ID:
    case API_MDM_METADATA_PDL_GROUP_ID:
    case API_MDM_METADATA_PROGRAM_ID:
        request_data->request_data_ptr.p_extended_content_data = (void *)&sysloc_handle;
        break;
    case API_MDM_METADATA_COPY_PROTECTION:
    case API_MDM_METADATA_SCORE:
    case API_MDM_METADATA_ORDERNUM:
    case API_MDM_METADATA_CONTENT_USAGE:
    case API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
    case API_MDM_METADATA_OFFER_PRIORITY:
    case API_MDM_METADATA_CHANNEL_NUMBER:
    case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
    case API_MDM_METADATA_CONTENT_STATUS:
    case API_MDM_METADATA_REMINDER_STATUS:
    case API_MDM_METADATA_DOWNLOAD_STATUS:
    case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
    case API_MDM_METADATA_RECORDED_START_DATE_TIME:
    case API_MDM_METADATA_BOOKING_TIME:
    case API_MDM_METADATA_RECORDED_DURATION:
    case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
    case API_MDM_METADATA_SERVICE_TYPE:
    case API_MDM_METADATA_PDL_CONTENT_TYPE:
    case API_MDM_METADATA_OFFER_LASTBUY_DATETIME:
        request_data->request_data_ptr.p_extended_content_data = (void *)&integer_data;
        break;
    case API_MDM_METADATA_BOOKING_TYPE:
        request_data->request_data_ptr.p_booking_details =
            (API_MDM_BOOKING_DETAILS *)APIMalloc(sizeof(API_MDM_BOOKING_DETAILS));
        if (request_data->request_data_ptr.p_booking_details != NULL)
        {
            memset(request_data->request_data_ptr.p_booking_details,
                0, (sizeof(API_MDM_BOOKING_DETAILS)));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    case API_MDM_METADATA_RECORD_STATUS:
        request_data->request_data_ptr.p_record_details =
            (API_MDM_RECORD_DETAILS *)APIMalloc(sizeof(API_MDM_RECORD_DETAILS));
        if (request_data->request_data_ptr.p_record_details != NULL)
        {
            memset(request_data->request_data_ptr.p_record_details,
                0, (sizeof(API_MDM_RECORD_DETAILS)));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    case API_MDM_METADATA_RECORD_SIZE:
    case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
        request_data->request_data_ptr.p_extended_content_data =
            (void *)&double_long_data;
        break;
    case API_MDM_METADATA_HDCP:
    case API_MDM_METADATA_MACROVISION:
    case API_MDM_METADATA_AUDIO_DECRIPTION:
    case API_MDM_METADATA_MIXSOURCE:
    case API_MDM_METADATA_MIXCONTENTID:
    case API_MDM_METADATA_SUBTITLE_HOH:
    case API_MDM_METADATA_CLASSIFICATION_LEAF_INFORMATION:
    case API_MDM_METADATA_RESTRICTED_FLAG:
    case API_MDM_METADATA_PLAYING_FLAG:
    case API_MDM_METADATA_KEEP_FLAG:
    case API_MDM_METADATA_LOCKED_FLAG:
    case API_MDM_METADATA_VIEWED_FLAG:
    case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
    case API_MDM_METADATA_IS_FULLY_VIEWED:
    case API_MDM_METADATA_IS_HEP_PURCHASED:
        request_data->request_data_ptr.p_extended_content_data = (void *)&boolean_data;
        break;
    case API_MDM_METADATA_OFFER_DRM_FLAGS:
        request_data->request_data_ptr.p_offer_drm_flags =
            (API_MDM_OFFER_DRM_FLAGS *)APIMalloc(sizeof(API_MDM_OFFER_DRM_FLAGS));
        if (request_data->request_data_ptr.p_offer_drm_flags != NULL)
        {
            memset(request_data->request_data_ptr.p_offer_drm_flags,
                0, (sizeof(API_MDM_OFFER_DRM_FLAGS)));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    case API_MDM_METADATA_DRM_FLAGS:
        request_data->request_data_ptr.p_content_drm_flags =
            (API_MDM_CONTENT_DRM_FLAGS *)APIMalloc(sizeof(API_MDM_CONTENT_DRM_FLAGS));
        if (request_data->request_data_ptr.p_content_drm_flags != NULL)
        {
            memset(request_data->request_data_ptr.p_content_drm_flags,
                0, (sizeof(API_MDM_CONTENT_DRM_FLAGS)));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    case API_MDM_METADATA_CONTENT_ID_EXPIRY:
    case API_MDM_METADATA_SERIES_ID_EXPIRY:
        request_data->request_data_ptr.p_id_expiry = (void *)&long_req_data;
        break;
    case API_MDM_METADATA_BASE_OFFER:
        request_data->request_data_ptr.p_offer_list =
            (API_MDM_BASE_OFFER *)APIMalloc(sizeof(API_MDM_BASE_OFFER));
        if (request_data->request_data_ptr.p_offer_list != NULL)
        {
            memset(request_data->request_data_ptr.p_offer_list,
                0, (sizeof(API_MDM_BASE_OFFER)));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    case API_MDM_METADATA_BASE_CLASSIFICATION:
        request_data->request_data_ptr.p_classification_details =
            (API_MDM_BASE_CLASSIFICATION *)APIMalloc(sizeof(API_MDM_BASE_CLASSIFICATION));
        if (request_data->request_data_ptr.p_classification_details != NULL)
        {
            memset(request_data->request_data_ptr.p_classification_details,
                0, (sizeof(API_MDM_BASE_CLASSIFICATION)));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
        request_data->request_data_ptr.p_content_instance =
            (API_MDM_CONTENT_INSTANCE_DELIVERY *)APIMalloc(sizeof(API_MDM_CONTENT_INSTANCE_DELIVERY));

        if (request_data->request_data_ptr.p_content_instance != NULL)
        {
            memset(request_data->request_data_ptr.p_content_instance,
                0, sizeof(API_MDM_CONTENT_INSTANCE_DELIVERY));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    default:
        EPGE_ERROR_DBG(("ENGAPIMdmUtilAllocateMetadataResource: Unknown property type passed."));
        status = MDM_STATUS_NOT_OK;
        break;
    }

    EPGE_DBG(("ENGAPIMdmUtilAllocateMetadataResource: return status = %d",status));
    return status;
}

void ENGAPIMdmUtilFreeMetadataResource(_in_ API_MDM_DATA *data_list,
    _in_ ULONG num_of_dataset, _in_ ULONG num_of_entry_per_dataset, _in_ ULONG property_type)
{
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;

    switch (property_type)
    {
    case API_MDM_METADATA_BASE_CONTENT_DATA:
        /* Destroy the SYSTEMSTRING and SYSTEMLOCATOR handles before freeing the
           memory. */
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
            {
                SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_base_content_data[dataentry_idx].production_location);
                SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_base_content_data[dataentry_idx].title);
                SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_base_content_data[dataentry_idx].episode_title);
                SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_base_content_data[dataentry_idx].user_nibbles);

                SYSTEMLOCATOR_Delete(data_list[dataset_idx].request_data_ptr.p_base_content_data[dataentry_idx].content_id);
                SYSTEMLOCATOR_Delete(data_list[dataset_idx].request_data_ptr.p_base_content_data[dataentry_idx].instance_id);
                SYSTEMLOCATOR_Delete(data_list[dataset_idx].request_data_ptr.p_base_content_data[dataentry_idx].channel);
                SYSTEMLOCATOR_Delete(data_list[dataset_idx].request_data_ptr.p_base_content_data[dataentry_idx].parent_group_id);
            }
            APIFree(data_list[dataset_idx].request_data_ptr.p_base_content_data);
            data_list[dataset_idx].request_data_ptr.p_base_content_data = NULL;
        }
        break;
    case API_MDM_METADATA_SYNOPSIS:
    case API_MDM_METADATA_SHORT_SYNOPSIS:
    case API_MDM_METADATA_LONG_SYNOPSIS:
    case API_MDM_METADATA_MARKETING_MSG:
    case API_MDM_METADATA_BROADCASTER:
    case API_MDM_METADATA_LOCATOR:
    case API_MDM_METADATA_COLLAPSING_LOCATOR:
    case API_MDM_METADATA_CLASSIFICATION_DESCRIPTION:
    case API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
    case API_MDM_METADATA_OFFER_FECM:
    case API_MDM_METADATA_CONTENT_URI:
    case API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE:
    case API_MDM_METADATA_OFFER_NAME:
    case API_MDM_METADATA_OBJECT_ID:
    case API_MDM_METADATA_CHANNEL_NAME:
    case API_MDM_METADATA_DISK_QUOTA_NAME:
    /* For this property, engine will get the string from MDM and parse it
       to extract the frequency and the same is returned to EPG. */
    case API_MDM_METADATA_SIGNUP_CRID_INFO:
    case API_MDM_METADATA_OPPV_OPCODE:
    case API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME:
    case API_MDM_METADATA_FRIENDLY_NAME:
    case API_MDM_METADATA_REPORTED_VIEWED:        
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            if (data_list[dataset_idx].request_data_ptr.p_extended_content_data != NULL)
            {
                SYSTEMSTRING_Destroy(
                    *((SYSTEMSTRING_Handle *)data_list[dataset_idx].request_data_ptr.p_extended_content_data));
                data_list[dataset_idx].request_data_ptr.p_extended_content_data = NULL;
            }
        }
        break;
    case API_MDM_METADATA_PURCHASE_INFO:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            if (data_list[dataset_idx].request_data_ptr.p_purchase_info != NULL)
            {
                SYSTEMSTRING_Destroy(
                    data_list[dataset_idx].request_data_ptr.p_purchase_info->purchase_packet);
                APIFree(data_list[dataset_idx].request_data_ptr.p_purchase_info);
                data_list[dataset_idx].request_data_ptr.p_purchase_info = NULL;
            }
        }
        break;
    case API_MDM_METADATA_CATALOGUE_ID:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            if (data_list[dataset_idx].request_data_ptr.p_catalogue_id != NULL)
            {
                SYSTEMSTRING_Destroy(
                    data_list[dataset_idx].request_data_ptr.p_catalogue_id->catalogue_id);
                APIFree(data_list[dataset_idx].request_data_ptr.p_catalogue_id);
                data_list[dataset_idx].request_data_ptr.p_catalogue_id = NULL;
            }
        }
        break;
    case API_MDM_METADATA_BOOKING_TYPE:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            if (data_list[dataset_idx].request_data_ptr.p_booking_details != NULL)
            {
                APIFree(data_list[dataset_idx].request_data_ptr.p_booking_details);
                data_list[dataset_idx].request_data_ptr.p_booking_details = NULL;
            }
        }
        break;
    case API_MDM_METADATA_RECORD_STATUS:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            if (data_list[dataset_idx].request_data_ptr.p_record_details != NULL)
            {
                APIFree(data_list[dataset_idx].request_data_ptr.p_record_details);
                data_list[dataset_idx].request_data_ptr.p_record_details = NULL;
            }
        }
        break;
    case API_MDM_METADATA_CLASSIFICATION_ID:
    case API_MDM_METADATA_PDL_ASSET_ID:
    case API_MDM_METADATA_PDL_CATALOGUE_ID:
    case API_MDM_METADATA_PDL_GROUP_ID:
    case API_MDM_METADATA_PROGRAM_ID:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            if (data_list[dataset_idx].request_data_ptr.p_extended_content_data != NULL)
            {
                SYSTEMLOCATOR_Delete(
                    *((SYSTEMLOCATOR_Handle *)data_list[dataset_idx].request_data_ptr.p_extended_content_data));
                data_list[dataset_idx].request_data_ptr.p_extended_content_data = NULL;
            }
        }
        break;
    case API_MDM_METADATA_DRM_FLAGS:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_content_drm_flags->currency_symbol);
            APIFree(data_list[dataset_idx].request_data_ptr.p_content_drm_flags);
            data_list[dataset_idx].request_data_ptr.p_content_drm_flags = NULL;
        }
        break;
    case API_MDM_METADATA_OFFER_DRM_FLAGS:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_offer_drm_flags->currency_symbol);
            APIFree(data_list[dataset_idx].request_data_ptr.p_offer_drm_flags);
            data_list[dataset_idx].request_data_ptr.p_offer_drm_flags = NULL;
        }
        break;
    case API_MDM_METADATA_BASE_OFFER:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_offer_list->offer_description);
            APIFree(data_list[dataset_idx].request_data_ptr.p_offer_list);
            data_list[dataset_idx].request_data_ptr.p_offer_list = NULL;
        }
        break;
    case API_MDM_METADATA_BASE_CLASSIFICATION:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_classification_details->classification_name);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_classification_details->short_name);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_classification_details->classification_key);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_classification_details->recommend_attributes);
            APIFree(data_list[dataset_idx].request_data_ptr.p_classification_details);
            data_list[dataset_idx].request_data_ptr.p_classification_details = NULL;
        }
        break;
    case API_MDM_METADATA_SUBTITLE_LANG_LIST:
    case API_MDM_METADATA_KEYWORDS_LIST:
    case API_MDM_METADATA_AWARDS_LIST:
    case API_MDM_METADATA_CRITICS_REVIEW_LIST:
    case API_MDM_METADATA_AUDIO_LANG_LIST:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
            {
                SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_awards_info[dataentry_idx]);
            }
            APIFree(data_list[dataset_idx].request_data_ptr.p_awards_info);
            data_list[dataset_idx].request_data_ptr.p_awards_info = NULL;
        }
        break;
    case API_MDM_METADATA_CREDITLIST:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_credit->person_family_name);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_credit->person_title);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_credit->person_given_name);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_credit->organisation);
            APIFree(data_list[dataset_idx].request_data_ptr.p_credit);
            data_list[dataset_idx].request_data_ptr.p_credit = NULL;
        }
        break;
    case API_MDM_METADATA_WEBKEY_INFO_LIST:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_web_key->key);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_web_key->source_name);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_web_key->source_logo);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_web_key->source_homepage);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_web_key->uri);
            APIFree(data_list[dataset_idx].request_data_ptr.p_web_key);
            data_list[dataset_idx].request_data_ptr.p_web_key = NULL;
        }
        break;
    case API_MDM_METADATA_CREDIT_MEDIALIST:
    case API_MDM_METADATA_CLASSIFICATION_MEDIALIST:
    case API_MDM_METADATA_MEDIA_INFO_LIST:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_media->uri);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_media->mime_type);
            APIFree(data_list[dataset_idx].request_data_ptr.p_media);
            data_list[dataset_idx].request_data_ptr.p_web_key = NULL;
        }
        break;
    case API_MDM_METADATA_GENRE_LIST:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_content_genre->genre_name);
            APIFree(data_list[dataset_idx].request_data_ptr.p_content_genre);
            data_list[dataset_idx].request_data_ptr.p_content_genre = NULL;
        }
        break;
    case API_MDM_METADATA_RELATED_MATERIAL_LIST:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMLOCATOR_Delete(data_list[dataset_idx].request_data_ptr.p_material->content_id);
            SYSTEMLOCATOR_Delete(data_list[dataset_idx].request_data_ptr.p_material->instance_id);
            APIFree(data_list[dataset_idx].request_data_ptr.p_material);
            data_list[dataset_idx].request_data_ptr.p_material = NULL;
        }
        break;
    case API_MDM_METADATA_EXTENDED_DESCRIPTION:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
            {
                SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_key);
                SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_handle);
            }
            APIFree(data_list[dataset_idx].request_data_ptr.p_extended_desc_data);
            data_list[dataset_idx].request_data_ptr.p_extended_desc_data = NULL;
        }
        break;
    case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMLOCATOR_Delete(data_list[dataset_idx].request_data_ptr.p_content_instance->instance_id);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_content_instance->uri);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_content_instance->physical_content_id);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_content_instance->keyfileurl);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_content_instance->drm_token);
            APIFree(data_list[dataset_idx].request_data_ptr.p_content_instance);
            data_list[dataset_idx].request_data_ptr.p_content_instance = NULL;
        }
        break;
    case API_MDM_METADATA_CLASSIFICATION_FILTERS:
    case API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
            {
                SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_content_classfication_keys[dataentry_idx]);
            }
        }
        break;
    default:
        EPGE_ERROR_DBG(("ENGAPIMdmUtilFreeMetadataResource: Unknown property type."));
        break;
    }
}

void ENGAPIMdmUtilFreeFilterParams(_in_ REQUEST_INFO *req_info)
{
    USHORT count = 0;

    for (count = 0; count < req_info->num_of_filters; count++)
    {
        switch (req_info->filter_params[count].filter_type)
        {
        case API_MDM_FILTER_TYPE_CLASSIFICATION_ID:
            if (req_info->filter_params[count].config_info.p_config_value != NULL)
            {
                SYSTEMLOCATOR_Delete(
                    ((SYSTEMLOCATOR_Handle *)req_info->filter_params[count].config_info.p_config_value)[0]);
                APIFree(req_info->filter_params[count].config_info.p_config_value);
                req_info->filter_params[count].config_info.p_config_value = NULL;
            }
            break;

        case API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER:
        case API_MDM_FILTER_TYPE_OTHER_IDENTIFIER:
            if (NULL != req_info->filter_params[count].config_info.p_config_value)
            {
                APIFree(req_info->filter_params[count].config_info.p_config_value);
                req_info->filter_params[count].config_info.p_config_value = NULL;
            }
            break;

        case API_MDM_FILTER_TYPE_LANGUAGE:
            if (req_info->filter_params[count].config_info.p_config_value != NULL)
            {
                APIFree(req_info->filter_params[count].config_info.p_config_value);
                req_info->filter_params[count].config_info.p_config_value = NULL;
            }
            break;
        case API_MDM_FILTER_TYPE_CATALOGUE_ID:
        case API_MDM_FILTER_TYPE_PROFILE_ID:
        case API_MDM_FILTER_TYPE_REGION_ID:
        case API_MDM_FILTER_TYPE_CLASSIFICATION_KEY:
        case API_MDM_FILTER_TYPE_VERSION:
        case API_MDM_FILTER_TYPE_CURRENCY:
        case API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_STRING:
            if (req_info->filter_params[count].config_info.p_config_value != NULL)
            {
                SYSTEMSTRING_Destroy(((SYSTEMSTRING_Handle *)req_info->filter_params[count].config_info.p_config_value)[0]);
                APIFree(req_info->filter_params[count].config_info.p_config_value);
                req_info->filter_params[count].config_info.p_config_value = NULL;
            }
            break;
        case API_MDM_FILTER_TYPE_OFFER_ID:
        case API_MDM_FILTER_TYPE_CA_SYSTEMID:
        case API_MDM_FILTER_TYPE_SKIP_INDEX:
        case API_MDM_FILTER_TYPE_COUNT:
        case API_MDM_FILTER_TYPE_PARENTALRATING:
        case API_MDM_FILTER_TYPE_EXPAND_LEVELS:
        case API_MDM_FILTER_TYPE_CLASSIFICATION_TYPE:
        case API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_FIELD:
        case API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_PREFIX:
#ifdef ENABLE_FEATURE_VOD_PHASE3
        case API_MDM_FILTER_TYPE_METADATA_ORIGIN:
#endif
            if (req_info->filter_params[count].config_info.p_config_value != NULL)
            {
                APIFree(req_info->filter_params[count].config_info.p_config_value);
                req_info->filter_params[count].config_info.p_config_value = NULL;
            }
            break;
        case API_MDM_FILTER_TYPE_ADULT_FLAG:
        case API_MDM_FILTER_TYPE_IS_PURCHASABLE:
            if (req_info->filter_params[count].config_info.p_config_value != NULL)
            {
                APIFree(req_info->filter_params[count].config_info.p_config_value);
                req_info->filter_params[count].config_info.p_config_value = NULL;
            }
            break;
        default:
            EPGE_ERROR_DBG(("ENGAPIMdmUtilFreeFilterParams: Unknown Filter type."));
            break;
        }
    }

}

EVENT_CONTENT_TYPE ENGAPIMdmUtilMapIPContentType(_in_ ULONG mdm_content_type)
{
    EVENT_CONTENT_TYPE content_type = CONTENT_TYPE_NONE;

    switch (mdm_content_type)
    {
        case API_MDM_PDL_CONTENT_TYPE_REGULAR_VIDEO:
            content_type = CONTENT_TYPE_MOVIE;
            break;
        case API_MDM_PDL_CONTENT_TYPE_HELP_VIDEO:
            content_type = CONTENT_TYPE_HELP_VIDEO;
            break;
        case API_MDM_PDL_CONTENT_TYPE_MARKETING_VIDEO:
            content_type = CONTENT_TYPE_MARKETING_VIDEO;
            break;
        case API_MDM_PDL_CONTENT_TYPE_TRAILER_VIDEO:
            content_type = CONTENT_TYPE_TRAILERS;
            break;
        default:
            break;
    }

    EPGE_DBG(("ENGAPIMdmUtilMapIPContentType: mdm_content_type: [%ld] content_type: [%d]",
        mdm_content_type, content_type));
    return content_type;
}

STATUS ENGAPIMdmUtilSetFilterData(_in_ void *filter_data , _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    EPGE_DBG(("ENGAPIMdmUtilSetFilterData: Filter type: [%d]", filter_param->filter_type));

    switch (filter_param->filter_type)
    {
    case API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER:
        status = ENGAPIMdmUtilSetStringFilterParams((UBYTE *)filter_data, filter_param);
        break;
    case API_MDM_FILTER_TYPE_OFFER_ID:
        status = ENGAPIMdmUtilSetLongFilterParams((uint32_t *)filter_data, filter_param);
        break;
    case API_MDM_FILTER_TYPE_REGION_ID:
    case API_MDM_FILTER_TYPE_CATALOGUE_ID:
        status = ENGAPIMdmUtilSetSystemStringFilterParams((UBYTE *)filter_data, filter_param);
       break;
    case API_MDM_FILTER_TYPE_LANGUAGE:
        status = ENGAPIMdmUtilSetSystemLangFilterParams((UBYTE *)filter_data, filter_param);
       break;
    default:
        EPGE_ERROR_DBG(("ENGAPIMdmUtilSetFilterData: Unknown Filter type."));
        break;
    }

    if (status == MDM_STATUS_OK)
    {
        /* Since MDM can support a list of parameters for the same filter type
           and as of now Engine is supporting only 1 parameter for 1 filter type
           number of values are set as 1 with MDM. */
        filter_param->config_info.type = API_MDM_SET_TYPE_SET;
        filter_param->config_info.num_of_values = 1;
    }
    else
    {
        /* Set invalid Filter type. */
        filter_param->filter_type = API_MDM_FILTER_TYPE_UNDEF;
    }

    EPGE_DBG(("ENGAPIMdmUtilSetFilterData: return status = %d",status));
    return status;
}

STATUS
ENGAPIMDMUtilGetResourceForListProp(_in_ API_MDM_METADATA_PROPERTIES mdm_property,
                                                 _in_ ULONG num_of_data_set,
                                                 _in_ ULONG num_of_entry_per_data_set,
                                                 _out_ API_MDM_DATA *data_list)
{
    STATUS status = MDM_STATUS_OK;
    SYSTEMSTRING_Handle *handles = NULL;
    UBYTE count = 0;

    switch(mdm_property)
    {
    case API_MDM_METADATA_SUBTITLE_LANG_LIST:
    case API_MDM_METADATA_KEYWORDS_LIST:
    case API_MDM_METADATA_AWARDS_LIST:
    case API_MDM_METADATA_CRITICS_REVIEW_LIST:
    case API_MDM_METADATA_AUDIO_LANG_LIST:
    case API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS:
    case API_MDM_METADATA_CLASSIFICATION_FILTERS:
        /* For the above property types MDM will return the list of SYSTEMSTRING's
           Hence num_of_data_set is 1, and  num_of_entry_per_data_set is
           num_of_entry_per_data_set. */
        handles = (SYSTEMSTRING_Handle *)
            APIMalloc(sizeof(SYSTEMSTRING_Handle) * num_of_entry_per_data_set);
        if (handles != NULL)
        {
            memset(handles, 0,
                (sizeof(SYSTEMSTRING_Handle) * num_of_entry_per_data_set));
            /* This is a single property which returns the list of
               SYSTEMSTRING_Handles. */
            data_list[0].metadata_property_type = mdm_property;
            data_list[0].request_data_ptr.p_awards_info =
                handles;
        }
        else
        {
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;

    case API_MDM_METADATA_CREDITLIST:
        /* Allocate memory for corresponding data objects also. */
        for (count = 0; count < num_of_data_set; count++)
        {
            data_list[count].metadata_property_type = mdm_property;
            data_list[count].request_data_ptr.p_credit =
                (API_MDM_CREDIT *)APIMalloc(sizeof(API_MDM_CREDIT));

            if (data_list[count].request_data_ptr.p_credit != NULL)
            {
                memset(data_list[count].request_data_ptr.p_credit, 0,
                    sizeof(API_MDM_CREDIT));
            }
            else
            {
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
                break;
            }
        }
        break;

    case API_MDM_METADATA_WEBKEY_INFO_LIST:
        /* Allocate memory for corresponding data objects also. */
        for (count = 0; count < num_of_data_set; count++)
        {
            data_list[count].metadata_property_type = mdm_property;
            data_list[count].request_data_ptr.p_web_key =
                (API_MDM_WEBKEY *)APIMalloc(sizeof(API_MDM_WEBKEY));

            if (data_list[count].request_data_ptr.p_web_key != NULL)
            {
                memset(data_list[count].request_data_ptr.p_web_key, 0,
                    sizeof(API_MDM_WEBKEY));
            }
            else
            {
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
                break;
            }
        }
        break;

    case API_MDM_METADATA_CREDIT_MEDIALIST:
    case API_MDM_METADATA_CLASSIFICATION_MEDIALIST:
    case API_MDM_METADATA_MEDIA_INFO_LIST:
        /* Allocate memory for corresponding data objects also. */
        for (count = 0; count < num_of_data_set; count++)
        {
            data_list[count].metadata_property_type = mdm_property;
            data_list[count].request_data_ptr.p_media =
                (API_MDM_MEDIA *)APIMalloc(sizeof(API_MDM_MEDIA));

            if (data_list[count].request_data_ptr.p_media != NULL)
            {
                memset(data_list[count].request_data_ptr.p_media, 0,
                    sizeof(API_MDM_MEDIA));
            }
            else
            {
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
                break;
            }
        }
        break;

    case API_MDM_METADATA_GENRE_LIST:
        /* Allocate memory for corresponding data objects also. */
        for (count = 0; count < num_of_data_set; count++)
        {
            data_list[count].metadata_property_type = mdm_property;
            data_list[count].request_data_ptr.p_content_genre =
                (API_MDM_CONTENT_GENRE_DETAILS *)APIMalloc(sizeof(API_MDM_CONTENT_GENRE_DETAILS));

            if (data_list[count].request_data_ptr.p_content_genre != NULL)
            {
                memset(data_list[count].request_data_ptr.p_content_genre, 0,
                    sizeof(API_MDM_CONTENT_GENRE_DETAILS));
            }
            else
            {
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
                break;
            }
        }
        break;

    case API_MDM_METADATA_RELATED_MATERIAL_LIST:
        /* Allocate memory for corresponding data objects also. */
        for (count = 0; count < num_of_data_set; count++)
        {
            data_list[count].metadata_property_type = mdm_property;
            data_list[count].request_data_ptr.p_material =
                (API_MDM_RELATED_MATERIAL_DETAILS *)
                    APIMalloc(sizeof(API_MDM_RELATED_MATERIAL_DETAILS));

            if (data_list[count].request_data_ptr.p_material != NULL)
            {
                memset(data_list[count].request_data_ptr.p_material, 0,
                    sizeof(API_MDM_RELATED_MATERIAL_DETAILS));
            }
            else
            {
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
                break;
            }
        }
        break;

    case API_MDM_METADATA_EXTENDED_DESCRIPTION:
        /* Allocate memory for corresponding data objects also. */
        data_list[0].metadata_property_type = mdm_property;
        data_list[0].request_data_ptr.p_extended_desc_data =
            (API_MDM_EXTENDED_DESCRIPTION *)
                APIMalloc(sizeof(API_MDM_EXTENDED_DESCRIPTION) * num_of_entry_per_data_set);

        if (data_list[0].request_data_ptr.p_extended_desc_data != NULL)
        {
            memset(data_list[0].request_data_ptr.p_extended_desc_data, 0,
                sizeof(API_MDM_EXTENDED_DESCRIPTION) * num_of_entry_per_data_set);
        }
        else
        {
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
            break;
        }
        break;

    default:
        EPGE_ERROR_DBG(("PopulateListProperty: Unknown property type."));
        status = MDM_STATUS_NOT_OK;
        break;
    }

    return status;
}

void ENGAPIMdmUtilGetListPropInfo( _in_ API_MDM_METADATA_PROPERTIES mdm_property,
                                            _in_ ULONG list_size,
                                            _out_ ULONG *num_of_data_set,
                                            _out_ ULONG *num_of_entry_per_data_set,
                                            _out_ BOOLEAN *is_handle_fetch_required)
{
    /* For the below property types MDM will return the list of SYSTEMSTRINGs
       Hence data_list should be an array of size 1, where as
       for other properties it should be of size list_size. */
    if ((mdm_property == API_MDM_METADATA_SUBTITLE_LANG_LIST) ||
        (mdm_property == API_MDM_METADATA_KEYWORDS_LIST) ||
        (mdm_property == API_MDM_METADATA_AWARDS_LIST) ||
        (mdm_property == API_MDM_METADATA_CRITICS_REVIEW_LIST) ||
        (mdm_property == API_MDM_METADATA_AUDIO_LANG_LIST) ||
        (mdm_property == API_MDM_METADATA_EXTENDED_DESCRIPTION) ||
        (mdm_property == API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS) ||
        (mdm_property == API_MDM_METADATA_CLASSIFICATION_FILTERS))
    {
        *num_of_data_set = 1;
        *num_of_entry_per_data_set = list_size;
        *is_handle_fetch_required = FALSE;
    }
    else
    {
        *num_of_data_set = list_size;
        *num_of_entry_per_data_set = 1;
        if (mdm_property == API_MDM_METADATA_GENRE_LIST)
        {
           /* Genre List is as structures to Engine but for MDM it is an array
                    of SYSTEMSTRING's. Hence there is no requirement of fetching the
                    indivisual object handle, rather parentHandle is sufficient
                    to fetch the info. Hence update this flag. */
            *is_handle_fetch_required = FALSE;
        }
        else
        {
            *is_handle_fetch_required = TRUE;
        }
    }
}

