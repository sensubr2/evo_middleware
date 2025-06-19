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
 *******************************************************************************
 *
 *  Project Name         : Rich Metadata
 *  Task/Module Name     : Rich Metadata
 *  File Name            : natmdm.c
 *  Author               : Abhoy Goyal
 *  Originated           : 28-09-2011
 *
 *  Description          : Native source file for rich metadata module.
 *
 ******************************************************************************/
/* System common headers */
#include "type.h"

#ifdef FEATURE_RICH_METADATA
/* System common headers */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apievent.h"
#include "apierror.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "api_srs.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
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

#include "appmgr.h"

/*Interactive Header Includes*/
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "applog.h"
#include "mdm.h"
#include "cmc_util.h"
#include "xtvcontrol.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "xtvpush.h"
#include "xtvmanrec.h"
#ifdef FEATURE_SYSTEM_HEALTH_REPORT
#include "systemreport.h"
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */

#ifdef ENABLE_FEATURE_VOD_PHASE3
#include "dpmdm.h"
#endif

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "jni.h"
#include "com_nds.h"
#include "natlocator.h"
#include "natutil.h"
#include "natglobalsearch.h"
#include "natmdm.h"
#include "natsi.h"
#include "natxtvsi.h"
#include "natsystemutil.h"
#ifdef FEATURE_SYSTEM_HEALTH_REPORT
#include "natgenericsysreport.h"
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_NATMDM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Enumeration for Video formats. */
typedef enum _VIDEO_FORMAT
{
    VIDEO_FORMAT_INVALID = -1,
    VIDEO_FORMAT_SD      = 0,
    VIDEO_FORMAT_HD      = 1,
    VIDEO_FORMAT_3D      = 2,
    VIDEO_FORMAT_UHD_4K  = 3,
    VIDEO_FORMAT_UHD_HDR = 4
} VIDEO_FORMAT;

/* Structure to keep request specific information. */
typedef struct _METADATA_REQUEST_LIST_ENTRY
{
    API_MDM_Request_Handle request_handle;
    jobject jRequestObj;
    NAT_METHOD notify_status_methp;
    NatEnv *cb_env;
    struct _METADATA_REQUEST_LIST_ENTRY *next;
} METADATA_REQUEST_LIST_ENTRY;

/* Structure to keep response specific information. */
typedef struct _METADATA_RESPONSE_LIST_ENTRY
{
    API_MDM_Response_Handle response_handle;
    struct _METADATA_RESPONSE_LIST_ENTRY *next;
} METADATA_RESPONSE_LIST_ENTRY;

/*************************** Static Variables. ********************************/
static METADATA_REQUEST_LIST_ENTRY *f_metadata_req_list_head = NULL;

static METADATA_RESPONSE_LIST_ENTRY *f_metadata_response_list_head = NULL;

/****************************** Static Functions ******************************/
static void NotifyJava_MetadataRequestStatus(_in_ API_MDM_Request_Handle request_handle,
    _in_ UBYTE request_status, _in_ API_MDM_RETRIEVAL_TYPE request_type, _in_ API_MDM_ERROR_RESPONSE *error_response,
    _in_ API_MDM_Response_Handle response_handle);

static METADATA_REQUEST_LIST_ENTRY* GetMetadataRequestHandlerEntry(
    _in_ API_MDM_Request_Handle request_handle,
    _in_ METADATA_REQUEST_LIST_ENTRY **handlers_head);

static void AddResponseListEntry(_in_ API_MDM_Response_Handle response_handle);

static STATUS AddToRequestList(_in_ NatEnv *env, _in_ jobject jMetadataRequestObj);

static void RemoveResponseObjectEntry(_in_ API_MDM_Response_Handle response_handle,
    _in_out_ METADATA_RESPONSE_LIST_ENTRY **response_head);

static void RemoveRequestHandlerEntry(_in_ API_MDM_Request_Handle request_handle);

static void RemoveMetadataRequestHandlerList(void);

static void RemoveMetadataResponseList(void);

static STATUS DeSerializeIntegerPropertyArray(_in_ NatEnv *env,
    _in_ jintArray jParamArray, _out_ u16 *params_len,
    _out_ API_MDM_METADATA_PROPERTIES **integer_params_array);

static STATUS DeSerializeStringPropertyArray(_in_ NatEnv *env,
    _in_ jobjectArray jParamArray, _out_ u16 *params_len,
    _out_ UBYTE ***params_array);

static void ParamBagFinalizer(_in_ NatEnv *env, _in_ jobject jParamBagObj);

static void PopulateMetadataDescriptorArray(_in_ NatEnv *env,
    _in_ jobjectArray jDescriptorArray,
    _in_ jint jSize, _in_out_ API_MDM_Object_Handle *obj_handle_array);

static STATUS DeSerializeRequestInfo(_in_ NatEnv *env,
    _in_ jobject jReqInfoObj, _in_out_ REQUEST_INFO *request_info);

static STATUS DeSerializeOtherIdentifierFilter(_in_ NatEnv *env,JNI_LOCATOR *jni_loc,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_params);

static STATUS DeSerializeRequestInfoLocFilter(_in_ NatEnv *env,
    _in_ jobject jFilterDataObj, _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_params);

static STATUS DeSerializeRequestHash(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_ jint jFilterType, _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

static STATUS DeSerializeSortCriteria(_in_ NatEnv *env, _in_ JNI_SORT_DATA_REF jni_sort_data, _in_out_ API_MDM_SORT_CONFIG_PARAMS *sort_param);

static void FreeFilterParams(_in_ REQUEST_INFO *req_info);

static STATUS DeSerializeSystemStringFilterParams(_in_ NatEnv *env, _in_ jstring jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

static STATUS DeSerializeLongFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

static STATUS DeSerializeIntArrayFilterParams(_in_ NatEnv *env, _in_ jobjectArray jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

static STATUS DeSerializeIntFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

static STATUS DeSerializeBoolFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

static STATUS DeSerializeSystemLangFilterParams(_in_ NatEnv *env, _in_ jstring jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

static STATUS SerializeMetadataObjectAtIndex(_in_ NatEnv *env, _in_ API_MDM_DATA *request_data,
    _in_ USHORT obj_index, _in_out_ jobject jDescriptorObj);

static STATUS DeSerializePlainStringFilterParams(_in_ NatEnv *env, _in_ jstring jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

static STATUS SerializeMetadataObject(_in_ NatEnv *env, _in_ API_MDM_DATA *request_data,
    _in_out_ jobject jDescriptorObj);

static STATUS SerializeNameMetadataObject(_in_ NatEnv *env, _in_ API_MDM_DATA *request_data,
    _in_ jint jDataType, _in_out_ jobject jDescriptorObj);

static CONTENT_SOURCE_TYPE GetContentSource(_in_ API_MDM_CONTENT_SOURCE mdm_content_source);

static LONG GetAspectRatio(_in_ API_MDM_ASPECT_RATIO mdm_aspect_ratio);

static LONG GetVideoFormat(_in_ API_MDM_CONTENT_VIDEO_FORMAT mdm_video_format);

static STATUS SerializeBaseContent(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_BASE_CONTENT_DATA *base_content_data);

static STATUS SerializeGroupInfo(_in_ NatEnv *env, _in_out_ jobject jGroupInfoObj,
    _in_ API_MDM_BASE_CONTENT_DATA *base_content_data);

static STATUS SerializeContentDRMDetails(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_CONTENT_DRM_FLAGS *drm_flags);

static STATUS SerializeOfferDRMDetails(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_OFFER_DRM_FLAGS *drm_flags);

static STATUS SerializeBaseOffer(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_BASE_OFFER *base_offer);

static STATUS SerializeOfferFECMPayload(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ SYSTEMSTRING_Handle *offer_fecm_payload);

static STATUS SerializeBaseClassification(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_BASE_CLASSIFICATION *base_classification);

static STATUS SerializeContentInstanceDelivery(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_CONTENT_INSTANCE_DELIVERY *content_delivery);

static STATUS SerializeClassificationIdMap(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_CLASSIFICATION_ID_MAP *content_delivery);

static STATUS SerializeCRIDInfo(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ SYSTEMSTRING_Handle crid_info);

static STATUS SerializePurchasePackets(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_PURCHASE_INFO_DETAILS *purchase_info);

static STATUS SerializeBookingType(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_BOOKING_DETAILS *booking_details);

static STATUS SerializeRecordStatus(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_RECORD_DETAILS *record_details);

static STATUS DeSerializeSystemLocFilterParams(_in_ NatEnv *env, _in_ ULONG property_id,
    _in_ jstring jFilterData, _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

static jstring GetJavaProgramIdStrFromSysLocator(_in_ NatEnv *env,
    _in_ const SYSTEMLOCATOR_Handle sys_locator);

static jstring GetJavaChannelStrFromCU(_in_ NatEnv *env,
    _in_ UBYTE* channel_identifier);

static jstring GetJavaStringFromSysLocator(_in_ NatEnv *env,
    _in_ SYSTEMLOCATOR_Handle data, _in_ ULONG prop_id);

static XTV_BOOKING_TYPE MapBookingInfoBookingType(
    _in_ API_MDM_BOOKING_DETAILS *booking_details);

static EVENT_CONTENT_TYPE MapIPContentType(
    _in_ ULONG mdm_content_type);

static XTV_EVENT_RECORD_STATUS MapRecordDetailsRecordStatus(
    _in_ API_MDM_RECORD_DETAILS *record_details);

static STATUS InitPropertyData(_in_ API_MDM_METADATA_PROPERTIES property_type,
    _in_out_ API_MDM_DATA *request_data);

static STATUS PopulateMetadataList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ jint jPropertyType,
    _in_ API_MDM_DATA *request_data, _in_out_ jobjectArray jMetadataListObj);

static STATUS SerializeCreditList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jCreditListObj);

static STATUS SerializeWebkeyList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jWebkeyListObj);

static STATUS SerializeMediaList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jMediaListObj);

static STATUS SerializeGenreList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jGenreListObj);

static STATUS SerializeRelatedMaterialList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jMaterialListObj);

static STATUS SerializeExtendedDescriptionList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jExtendedDescListObj);

static STATUS SerializeStarRatingsList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jStarRatingsListObj);

static STATUS SerializeSubtitleLangList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jSubtitleLangListObj);

static STATUS SerializeKeywordsList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jKeywordsListObj);

static STATUS SerializeAwardsInfoList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jAwardInfoListObj);

static STATUS SerializeCriticsReviewList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jCriticsReviewListObj);

static STATUS SerializeAudioLangList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jAudioLangListObj);

static void FreeMetadataResource(_in_ API_MDM_DATA *data_list,  _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ jint jPropertyType);

static STATUS SerializeStringList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jStringListObj);

static STATUS SerializeClassificationNodeList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jMediaListObj);

static SYSTEMLOCATOR_Propid GetSysLocPropId(SYSTEMLOCATOR_Handle sys_loc,
    BOOLEAN is_instance_id);

#ifdef ENABLE_FEATURE_VOD_PHASE3
static BOOLEAN IsRequestToFetchFromCache(_in_ API_MDM_RETRIEVAL_TYPE request_type);
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

#ifdef FEATURE_SYSTEM_HEALTH_REPORT
static STATUS DeserializeRequestData(_in_ NatEnv *env, _in_ jobject jRequestData,
    _out_ APP_SYS_REPORT_PARAMS *report_params);
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */

/*******************************************************************************/
/* ParamBagImpl.java */
NATEXPORT jint NATCALL NATMDM_natCreateParamBag(_in_ NatEnv *env,
    _in_ jobject jParamBagObj)
{
    STATUS status = MDM_STATUS_NOT_OK;
    JNI_PARAM_BAG_REF jni_param_bag = NULLVAL;
    u16 int_params_len = 0;
    API_MDM_METADATA_PROPERTIES *integer_params_array = NULL;
    u16 str_params_len = 0;
    UBYTE **string_params_array = NULL;
    USHORT count = 0;
    API_MDM_MetadataSet_Handle dataset_handle = 0;

    if ((env == NULL) || (jParamBagObj == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natCreateParamBag: Invalid parameters."));
        return (jint)status;
    }

    jni_param_bag = (JNI_PARAM_BAG_REF)NAT_GET_OBJREF(env, jParamBagObj);
    if (jni_param_bag != NULLVAL)
    {
        /* Deserialize the integer params array. */
        DeSerializeIntegerPropertyArray(env, NAT_GET_OBJECT(env, jni_param_bag, intParamArray, NAT_SIG_JINT_ARR),
            &int_params_len, &integer_params_array);

        /* Deserialize the string params array, if any. */
        DeSerializeStringPropertyArray(env, NAT_GET_OBJECT(env, jni_param_bag, strParamArray, NAT_SIG_JSTRING_ARR),
            &str_params_len, &string_params_array);

        /* Now pass the param array to MDM to get the data set handles. */
        status = ENGAPIMDMCreateMetadataSet(integer_params_array, int_params_len,
            string_params_array, str_params_len, &dataset_handle);

        if (status == MDM_STATUS_OK)
        {
            NAT_SET_LONG_FROM_CINT(env, jni_param_bag, datasetHandle, (jint)dataset_handle);

#ifndef FEATURE_STANDARD_JNI
            /* Set the finalizer for this dataset handle. */
            uChaiSetFinalizeCallback(env, jParamBagObj, ParamBagFinalizer);
#endif
        }

        /* Free the memory allocated for integer_params_array. */
        if (integer_params_array != NULL)
        {
            APIFree(integer_params_array);
            integer_params_array = NULL;
        }

        /* Free the memory allocated for string_params_array. */
        if (string_params_array != NULL)
        {
            for (count = 0; count < str_params_len; count++)
            {
                if (string_params_array[count] != NULL)
                {
                    APIFree(string_params_array[count]);
                    string_params_array[count] = NULL;
                }
            }
            APIFree(string_params_array);
            string_params_array = NULL;
        }
    }

    EPGE_DBG(("NATMDM_natCreateParamBag: returned status: [%d]", status));
    return (jint)status;
}

NATEXPORT void NATCALL NATMDM_natDispose(_in_ NatEnv *env , _in_ jobject jParamBag )
{
    EPGE_ENTRY_DBG(("NATMDM_natDispose "));

    ParamBagFinalizer(env, jParamBag);

    EPGE_EXIT_DBG(("NATMDM_natDispose "));

    return;
}

/* MetadataRequestImpl.java */
NATEXPORT jint NATCALL NATMDM_natCreateMetadataRequest(_in_ NatEnv *env,
    _in_ jobject jMetadataReqObj)
{
    JNI_METADATA_REQUEST_REF jni_req_obj = NULLVAL;
    API_MDM_Request_Handle request_handle = 0;
    STATUS status = MDM_STATUS_NOT_OK;

    if ((env == NULL) || (jMetadataReqObj == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natCreateMetadataRequest: Invalid parameters."));
        return (jint)status;
    }

    jni_req_obj = (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(env, jMetadataReqObj);
    if (jni_req_obj != NULLVAL)
    {
        status = ENGAPIMDMCreateRequest(&request_handle);
        if (status == MDM_STATUS_OK)
        {
            /* Update the handle in the java object. */
            NAT_SET_LONG_FROM_CINT(env, jni_req_obj, reqHndl, (jint)request_handle);

            /* Add this object in the Request Link list and set the persistent
               flag. */
            status = AddToRequestList(env, jMetadataReqObj);

            if (status != MDM_STATUS_OK)
            {
                EPGE_ERROR_DBG(("NATMDM_natCreateMetadataRequest: "
                    "AddToRequestList() failed."));
                /* Adding to the request list failed, hence destroy the request
                   handle and throw exception to application. */
                ENGAPIMDMDestroyRequest(request_handle);
            }
        }
    }

    EPGE_DBG(("NATMDM_natCreateMetadataRequest: returned status: [%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATMDM_natConfigureRequest(_in_ NatEnv *env,
    _in_ jobject jMetadataReqObj, _in_ jint jReqType)
{
    JNI_METADATA_REQUEST_REF jni_req_obj = NULLVAL;
    JNI_PARAM_BAG_REF jni_param_bag = NULLVAL;
    STATUS status = MDM_STATUS_NOT_OK;

    if ((env == NULL) || (jMetadataReqObj == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natConfigureRequest: Invalid parameters."));
        return (jint)status;
    }

    jni_req_obj =
        (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(env, jMetadataReqObj);
    if (jni_req_obj != NULLVAL)
    {
        jni_param_bag =
            (JNI_PARAM_BAG_REF)NAT_GET_OBJREF(env,
                                              NAT_GET_OBJECT(env, jni_req_obj,
                                                             paramBag,
                                                             "Lcom/nds/epg/metadata/ParamBag;"));

        if (jni_param_bag != NULLVAL)
        {
            /* Configure request. */
                status =
                    ENGAPIMDMConfigureRequest(MDM_MODULE_TAG_NATIVE, (API_MDM_Request_Handle)
                                              NAT_GET_CINT_FROM_LONG(env, jni_req_obj, reqHndl),
                                              (ULONG) jReqType,
                                              (API_MDM_MetadataSet_Handle)
                                              NAT_GET_CINT_FROM_LONG(env, jni_param_bag,
                                                               datasetHandle));
        }
    }

    EPGE_DBG(("NATMDM_natConfigureRequest: returned status: [%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATMDM_natSend(_in_ NatEnv *env,
    _in_ jobject jMetadataReqObj)
{
    JNI_METADATA_REQUEST_REF jni_req_obj = NULLVAL;
    REQUEST_INFO request_info = {0,};
    STATUS status = MDM_STATUS_NOT_OK;

    if ((env == NULL) || (jMetadataReqObj == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natSend: Invalid parameters."));
        return (jint)status;
    }

    jni_req_obj =
        (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(env, jMetadataReqObj);
    if (jni_req_obj != NULLVAL)
    {
        /* Deserialize the request info structure, required to configure the
           filter params with MDM. */
        status =
            DeSerializeRequestInfo(env,
                                   NAT_GET_OBJECT(env, jni_req_obj, reqInfo,
                                                  "Lcom/nds/epg/metadata/RequestInfo;"),
                                   &request_info);

        if (status == MDM_STATUS_OK)
        {
            status =
                ENGAPIMDMPerformRequest(&request_info,
                                        NAT_GET_CINT_FROM_LONG(env, jni_req_obj, reqHndl));
        }
        else
        {
            EPGE_ERROR_DBG(("NATMDM_natSend: DeSerializeRequestInfo() failed."));
        }

        /* Release the memory allocated for the filters, once set with the
           MDM/CMDC. */
        FreeFilterParams(&request_info);
    }

    EPGE_DBG(("NATMDM_natSend: returned status: [%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATMDM_natCancel(_in_ NatEnv *env,
    _in_ jobject jMetadataReqObj)
{
    JNI_METADATA_REQUEST_REF jni_req_obj = NULLVAL;
    STATUS status = MDM_STATUS_NOT_OK;

    if ((env == NULL) || (jMetadataReqObj == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natCancel: Invalid parameters."));
        return (jint)status;
    }

    jni_req_obj =
        (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(env, jMetadataReqObj);
    if (jni_req_obj != NULLVAL)
    {
        status = ENGAPIMDMCancelRequest(NAT_GET_CINT_FROM_LONG(env, jni_req_obj, reqHndl));
    }

    EPGE_DBG(("NATMDM_natCancel: returned status: [%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATMDM_natDestroy(_in_ NatEnv *env,
    _in_ jobject jMetadataReqObj)
{
    JNI_METADATA_REQUEST_REF jni_req_obj = NULLVAL;
    STATUS status = MDM_STATUS_NOT_OK;

    if ((env == NULL) || (jMetadataReqObj == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natDestroy: Invalid parameters."));
        return (jint)status;
    }

    jni_req_obj =
        (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(env, jMetadataReqObj);
    if (jni_req_obj != NULLVAL)
    {
        status = ENGAPIMDMDestroyRequest(NAT_GET_CINT_FROM_LONG(env, jni_req_obj, reqHndl));

        /* Remove the entry from the linked list. */
        RemoveRequestHandlerEntry(
            (API_MDM_Request_Handle)NAT_GET_CINT_FROM_LONG(env, jni_req_obj, reqHndl));
    }

    EPGE_DBG(("NATMDM_natDestroy: returned status: [%d]", status));
    return (jint)status;
}

/* MetadataDescriptorListImpl.java */
NATEXPORT jint NATCALL NATMDM_natGetDescriptorListSize(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jint jDummyHandle, _in_ jlong jRespHandle,
    _in_ jint jPropertyType, _in_ jint jRequestType)
{
    STATUS status = MDM_STATUS_NOT_OK;
    ULONG list_size = 0;

    /* Not used in legacy code, added by Evo DB to support PVR and VoD use-cases. */
    jDummyHandle = jDummyHandle;

    if (env == NULL)
    {
        EPGE_ERROR_DBG(("NATMDM_natGetDescriptorListSize: Invalid parameters."));
        return (jint)status;
    }

    /* Get the number of elements from MDM corrresponding to the
       response handle. */
    status =
        ENGAPIMDMGetListSize((ULONG)NAT_GET_LONG_LO(jRespHandle),
                             (ULONG)jPropertyType, (ULONG)jRequestType, &list_size);

    if (status != MDM_STATUS_OK)
    {
        list_size = 0;
    }

    EPGE_DBG(("NATMDM_natGetDescriptorListSize: returned size: [%d]", list_size));
    return (jint)list_size;
}

NATEXPORT jint NATCALL NATMDM_natGetDatasetHandles(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_out_ jobjectArray jDescriptorArray, _in_ jint jSize,
    _in_ jint jDummyHandle, _in_ jlong jRespHandle, _in_ jint jPropertyType,
    _in_ jint jRequestType)
{
    STATUS status = MDM_STATUS_NOT_OK;
    API_MDM_Object_Handle *obj_handle_array = NULL;

    /* Not used in legacy code, added by Evo DB to support PVR and VoD use-cases. */
    jDummyHandle = jDummyHandle;

    if ((env == NULL) || (jDescriptorArray == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetDatasetHandles: Invalid parameters."));
        return (jint)status;
    }

    if (jSize > 0)
    {
        obj_handle_array =
            (API_MDM_Object_Handle *)APIMalloc(sizeof(API_MDM_Object_Handle) * jSize);
        if (obj_handle_array != NULL)
        {
            memset(obj_handle_array, 0, (sizeof(API_MDM_Object_Handle) * jSize));
            status = ENGAPIMDMGetDataSetHandles((API_MDM_Object_Handle)NAT_GET_LONG_LO(jRespHandle),
                        (ULONG)jSize, (ULONG)jPropertyType, (ULONG)jRequestType,
                        0/* start_index */, obj_handle_array);
            if (status == MDM_STATUS_OK)
            {
                PopulateMetadataDescriptorArray(env, jDescriptorArray, jSize, obj_handle_array);
            }

            /* Free the memory allocated. */
            APIFree(obj_handle_array);
            obj_handle_array = NULL;
        }
        else
        {
            EPGE_ERROR_DBG(("NATMDM_natGetDatasetHandles: Malloc failed"));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
    }

    EPGE_DBG(("NATMDM_natGetDatasetHandles: returned status: [%d]", status));
    return (jint)status;
}

/* MetadataResponseEventImpl.java */
NATEXPORT jint NATCALL NATMDM_natDestroyResponse(_in_ NatEnv *env,
    _in_ jclass thisClass, jlong jRespHandle)
{
    STATUS status = MDM_STATUS_NOT_OK;

    if (env == NULL)
    {
        EPGE_ERROR_DBG(("NATMDM_natDestroyResponse: Invalid parameters."));
        return (jint)status;
    }

    status = ENGAPIMDMDestroyResponse((ULONG)NAT_GET_LONG_LO(jRespHandle));

    /* Remove this entry from the response handle list. */
    RemoveResponseObjectEntry((API_MDM_Response_Handle)NAT_GET_LONG_LO(jRespHandle),
        &f_metadata_response_list_head);

    EPGE_DBG(("NATMDM_natDestroyResponse: returned status: [%d]", status));
    return (jint)status;
}

/* MetadataDescriptorImpl.java */
NATEXPORT jint NATCALL NATMDM_natGetProperty(_in_ NatEnv *env,
    _in_ jobject jDescriptorObj, _in_ jint jPropertyType,_in_ jint jDummyHandle,
    _in_ jlong jObjectHandle, _in_ jint jRequestType)
{
    STATUS status = MDM_STATUS_OK;
    API_MDM_DATA request_data = {0, };
    API_MDM_Object_Handle obj_handle = API_MDM_INVALID_HANDLE;

    /* Not used in legacy code, added by Evo DB to support PVR and VoD use-cases. */
    jDummyHandle = jDummyHandle;

    if ((env == NULL) || (jDescriptorObj == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetProperty: Invalid parameters passed."));
        return (jint)MDM_STATUS_NOT_OK;
    }

    status = InitPropertyData(jPropertyType, &request_data);

    /* Fetch the object handle, if property passed is Content DRM
       Flags or Offer DRM Flags. */
    if ((status == MDM_STATUS_OK) &&
        ((jPropertyType == API_MDM_METADATA_OFFER_DRM_FLAGS) ||
        (jPropertyType == API_MDM_METADATA_DRM_FLAGS)))
    {
        /* Fetch the object handle. */
        status = ENGAPIMDMGetDataSetHandles(
            (API_MDM_Object_Handle)NAT_GET_LONG_LO(jObjectHandle),
            1 /* Size. */, (ULONG)jPropertyType, (ULONG)jRequestType,
            0/* start_index */, &obj_handle);
        EPGE_DBG(("NATMDM_natGetProperty: obj_handle: [%x]",
             obj_handle));
    }
    else
    {
        obj_handle = NAT_GET_LONG_LO(jObjectHandle);
    }

    if (status == MDM_STATUS_OK)
    {
        status = ENGAPIMDMRetrieveMetadata(&obj_handle,
            0 /* start_index */, 1 /* No of data. */, &request_data);

        /* Serialize the data. */
        if (status == MDM_STATUS_OK)
        {
            status = SerializeMetadataObject(env, &request_data, jDescriptorObj);
        }
        /* Free the memory allocated. */
        FreeMetadataResource(&request_data, 1, 1, jPropertyType);
    }

    EPGE_DBG(("NATMDM_natGetProperty: returned status: [%d]", status));
    return status;
}

NATEXPORT jint NATCALL NATMDM_natGetPropertyByName(_in_ NatEnv *env,
    _in_ jobject jDescriptorObj,_in_ jint jDummyHandle, _in_ jlong jObjHandle,
    _in_ jstring jPropertyName, _in_ jint jPropertyDataType)
{
    STATUS status = MDM_STATUS_OK;
    UBYTE property_name[API_MDM_MAX_STRING_LEN + PREFIX_AND_TER_LEN] = {0, };
    API_MDM_DATA request_data = {0, };
    API_MDM_64BIT_UINT long_req_data = {0,};
    SYSTEMSTRING_Handle string_handle = SYSTEMSTRING_NULL_HANDLE;
    ULONG integer_data = 0;
    BOOLEAN boolean_data = FALSE;

    /* Not used in legacy code, added by Evo DB to support PVR and VoD use-cases. */
    jDummyHandle = jDummyHandle;

    if ((env == NULL) || (jPropertyName == 0) || (jDescriptorObj == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetPropertyByName: Invalid parameters passed."));
        return (jint)MDM_STATUS_NOT_OK;
    }

    /* Collapse java string to C string. */
    JavaStringToUTF8ByteArray(env, jPropertyName, property_name,
        API_MDM_MAX_STRING_LEN);

    switch (jPropertyDataType)
    {
    case API_MDM_DATA_TYPE_BOOL:
        request_data.request_data_ptr.p_extended_content_data = (void *)&boolean_data;
        break;
    case API_MDM_DATA_TYPE_INT:
        request_data.request_data_ptr.p_extended_content_data = (void *)&integer_data;
        break;
    case API_MDM_DATA_TYPE_INT_64:
        request_data.request_data_ptr.p_extended_content_data = (void *)&long_req_data;
        break;
    case API_MDM_DATA_TYPE_STRING:
        request_data.request_data_ptr.p_extended_content_data = (void *)&string_handle;
        break;

    default:
        EPGE_ERROR_DBG(("NATMDM_natGetPropertyByName: Invalid property data type passed."));
        status = MDM_STATUS_INVALID_PARAMETER;
        break;
    }

    if (status == MDM_STATUS_OK)
    {
        status = ENGAPIMDMRetrieveMetadataByName((API_MDM_Object_Handle)NAT_GET_LONG_LO(jObjHandle),
            property_name, jPropertyDataType,
            &request_data);

        /* Serialize the data. */
        if (status == MDM_STATUS_OK)
        {
            status = SerializeNameMetadataObject(env, &request_data, jPropertyDataType,
                jDescriptorObj);
        }
    }

    EPGE_DBG(("NATMDM_natGetPropertyByName: returned status: [%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATMDM_natGetProperties(_in_ NatEnv *env,
    _in_ jobject jDescriptorObj, _in_ jintArray jPropertyArray,
    _in_ jint jDummyHandle,_in_ jlong jObjectHandle, _in_ jint jRequestType)
{
    STATUS status = MDM_STATUS_OK;
    API_MDM_DATA request_data = {0, };
    jsize num_of_properties = 0;
    jint *properties = NULLVAL;
    USHORT count = 0;
    JNI_METADATA_DESCRIPTOR_REF jni_md_obj = NULLVAL;
    API_MDM_Object_Handle obj_handle = API_MDM_INVALID_HANDLE;

    /* Not used in legacy code, added by Evo DB to support PVR and VoD use-cases. */
    jDummyHandle = jDummyHandle;

    if ((env == NULL) || (jDescriptorObj == 0) || (jPropertyArray == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetProperties: Invalid parameters passed."));
        return (jint)MDM_STATUS_NOT_OK;
    }

    num_of_properties = NAT_GET_ARRAY_LEN(env, jPropertyArray);
    properties = NAT_GET_INTARRAY_ELEMENTS(env, jPropertyArray);

    if ((num_of_properties > 0) && (properties != NULLVAL))
    {
        for (count = 0; count < num_of_properties; count++)
        {
            status = InitPropertyData(properties[count], &request_data);

            /* Fetch the object handle, if property passed is Content DRM
               Flags or Offer DRM Flags. */
            if ((status == MDM_STATUS_OK) &&
                ((properties[count] == API_MDM_METADATA_OFFER_DRM_FLAGS) ||
                (properties[count] == API_MDM_METADATA_DRM_FLAGS)))
            {
                /* Fetch the object handle. */
                status = ENGAPIMDMGetDataSetHandles(
                    (API_MDM_Object_Handle)NAT_GET_LONG_LO(jObjectHandle),
                    1 /* Size. */, (ULONG)properties[count], (ULONG)jRequestType,
                    0/* start_index */, &obj_handle);
                EPGE_DBG(("NATMDM_natGetProperties: obj_handle: [%x]",
                     obj_handle));
            }
            else
            {
                obj_handle = NAT_GET_LONG_LO(jObjectHandle);
            }

            if (status == MDM_STATUS_OK)
            {
                status = ENGAPIMDMRetrieveMetadata(&obj_handle,
                    0 /* start_index */, 1 /* No of data. */, &request_data);
                EPGE_DBG(("NATMDM_natGetProperties: status: [%d]",
                     status));

                /* Serialize the data. */
                if (status == MDM_STATUS_OK)
                {
                    status = SerializeMetadataObjectAtIndex(env, &request_data, count,
                        jDescriptorObj);
                }
                /* Free the memory allocated. */
                FreeMetadataResource(&request_data, 1, 1, properties[count]);
            }

            /* If something went wrong while retrieval, fill null in the java hash
               for that property. */
            if (status != MDM_STATUS_OK)
            {
                jni_md_obj =
                    (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
                if (jni_md_obj != NULLVAL)
                {
                    NAT_SET_OBJECTARRAY_ELEMENT(env, NAT_GET_OBJECT(env, jni_md_obj, metadataObj, "[Ljava/lang/Object;"),
                        count, 0);
                }
            }
            NAT_RELEASE_INTARRAY_ELEMENTS(env, jPropertyArray, properties);
       }
        status = MDM_STATUS_OK;
    }

    EPGE_DBG(("NATMDM_natGetProperties: returned status: [%d]", status));
    return status;
}

/* MetadataListImpl.java */
NATEXPORT jint NATCALL NATMDM_natGetMetadataListSize(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jint jPropertyType, _in_ jint jDummyHandle,
    _in_ jlong jParentHandle, _in_ jint jRequestType)
{
    STATUS status = MDM_STATUS_NOT_OK;
    ULONG list_size = 0;

    /* Not used in legacy code, added by Evo DB to support PVR and VoD use-cases. */
    jDummyHandle = jDummyHandle;

    if (env == NULL)
    {
        EPGE_ERROR_DBG(("NATMDM_natGetMetadataListSize: Invalid parameters passed."));
        return (jint)status;
    }

    /* Get the number of elements from MDM corrreszponding to the
       parent handle. */
    status = ENGAPIMDMGetListSize((ULONG)NAT_GET_LONG_LO(jParentHandle), (ULONG)jPropertyType,
        (ULONG)jRequestType, &list_size);
    if (status != MDM_STATUS_OK)
    {
        list_size = 0;
    }

    EPGE_DBG(("NATMDM_natGetMetadataListSize: list_size: [%d]", list_size));
    return (jint)list_size;
}

NATEXPORT jint NATCALL NATMDM_natGetMetadataPropertyList(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobjectArray jObjectArray, _in_ jint jPropertyType,
    _in_ jint jStartIndex, _in_ jint jNumOfElements, _in_ jint jDummyHandle,
    _in_ jlong jParentHandle, _in_ jint jRequestType)
{
    STATUS status = MDM_STATUS_OK;
    ULONG count = 0;
    API_MDM_DATA *data_list = NULL;
    SYSTEMSTRING_Handle *handles = NULL;
    API_MDM_Object_Handle *obj_handle_array = NULL;
    ULONG num_of_data_set = 0;
    ULONG num_of_entry_per_data_set = 0;
    BOOLEAN fetch_handle = FALSE;

    /* Not used in legacy code, added by Evo DB to support PVR and VoD use-cases. */
    jDummyHandle = jDummyHandle;

    if ((env == NULL) || (jObjectArray == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetMetadataPropertyList: Invalid parameters."));
        return (jint)MDM_STATUS_NOT_OK;
    }

    if (jNumOfElements > 0)
    {
        /* For the below property types MDM will return the list of SYSTEMSTRING's
           Hence data_list should be an array of size 1, where as
           for other properties it should be of size jNumOfElements. */
        if ((jPropertyType == API_MDM_METADATA_SUBTITLE_LANG_LIST) ||
            (jPropertyType == API_MDM_METADATA_KEYWORDS_LIST) ||
            (jPropertyType == API_MDM_METADATA_AWARDS_LIST) ||
            (jPropertyType == API_MDM_METADATA_CRITICS_REVIEW_LIST) ||
            (jPropertyType == API_MDM_METADATA_AUDIO_LANG_LIST) ||
            (jPropertyType == API_MDM_METADATA_EXTENDED_DESCRIPTION)||
            (jPropertyType == API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS) ||
            (jPropertyType == API_MDM_METADATA_STAR_RATINGS) ||
            (jPropertyType == API_MDM_METADATA_CLASSIFICATION_FILTERS))
        {
            num_of_data_set = 1;
            num_of_entry_per_data_set = (ULONG)jNumOfElements;
        }
        else
        {
            num_of_data_set = (ULONG)jNumOfElements;
            num_of_entry_per_data_set = 1;
            fetch_handle = TRUE;
        }

        /* Allocate memory for the data set. */
        data_list = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_of_data_set);
        if (data_list != NULL)
        {
            memset(data_list, 0, (sizeof(API_MDM_DATA) * num_of_data_set));
            switch (jPropertyType)
            {
            case API_MDM_METADATA_CLASSIFICATION_FILTERS:
            case API_MDM_METADATA_SUBTITLE_LANG_LIST:
            case API_MDM_METADATA_KEYWORDS_LIST:
            case API_MDM_METADATA_AWARDS_LIST:
            case API_MDM_METADATA_CRITICS_REVIEW_LIST:
            case API_MDM_METADATA_AUDIO_LANG_LIST:
            case API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS:
                /* For the above property types MDM will return the list of SYSTEMSTRING's
                   Hence num_of_data_set is 1, and  num_of_entry_per_data_set is
                   jNumOfElements. */
                handles = (SYSTEMSTRING_Handle *)
                    APIMalloc(sizeof(SYSTEMSTRING_Handle) * num_of_entry_per_data_set);
                if (handles != NULL)
                {
                    memset(handles, 0,
                        (sizeof(SYSTEMSTRING_Handle) * num_of_entry_per_data_set));
                    /* This is a single property which returns the list of
                       SYSTEMSTRING_Handles. */
                    data_list[0].metadata_property_type = jPropertyType;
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
                    data_list[count].metadata_property_type = jPropertyType;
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
                    data_list[count].metadata_property_type = jPropertyType;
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
                    data_list[count].metadata_property_type = jPropertyType;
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
                    data_list[count].metadata_property_type = jPropertyType;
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

                /* Genre List is as structures to Engine but for MDM it is an array
                   of SYSTEMSTRING's. Hence there is no requirement of fetching the
                   indivisual object handle, rather parentHandle is sufficient
                   to fetch the info. Hence update this flag. */
                fetch_handle = FALSE;
                break;
            case API_MDM_METADATA_RELATED_MATERIAL_LIST:
                /* Allocate memory for corresponding data objects also. */
                for (count = 0; count < num_of_data_set; count++)
                {
                    data_list[count].metadata_property_type = jPropertyType;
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
                data_list[0].metadata_property_type = jPropertyType;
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
                /* Extended description List is as structures to Engine but for MDM it is an array
                   of SYSTEMSTRING's. Hence there is no requirement of fetching the
                   individual object handle, rather parentHandle is sufficient
                   to fetch the info. Hence update this flag. */
                fetch_handle = FALSE;
                break;

            case API_MDM_METADATA_STAR_RATINGS:
                /* Allocate memory for corresponding data objects also. */
                data_list[0].metadata_property_type = jPropertyType;
                data_list[0].request_data_ptr.p_star_ratings_data =
                          (API_MDM_STAR_RATINGS *)
                           APIMalloc(sizeof(API_MDM_STAR_RATINGS) * num_of_entry_per_data_set);
            
                if (data_list[0].request_data_ptr.p_star_ratings_data != NULL)
                {
                    memset(data_list[0].request_data_ptr.p_star_ratings_data, 0,
                        sizeof(API_MDM_STAR_RATINGS) * num_of_entry_per_data_set);
                }
                else
                {
                    status = MDM_STATUS_MEMORY_UNAVAILABLE;
                    break;
                }
                /* Star  rating List is as structures to Engine but for MDM it is an array
                   of SYSTEMSTRING's. Hence there is no requirement of fetching the
                   individual object handle, rather parentHandle is sufficient
                   to fetch the info. Hence update this flag. */
                fetch_handle = FALSE;
                break;
            
            case API_MDM_METADATA_CLASSIFICATION_NODE:
                 /* Allocate memory for corresponding data objects also. */
                for (count = 0; count < num_of_data_set; count++)
                {
                    data_list[count].metadata_property_type = jPropertyType;
                    data_list[count].request_data_ptr.p_cnode =
                        (API_MDM_CLASSIFICATION_NODE *)APIMalloc(sizeof(API_MDM_CLASSIFICATION_NODE));

                    if (data_list[count].request_data_ptr.p_cnode != NULL)
                    {
                        memset(data_list[count].request_data_ptr.p_cnode, 0,
                            sizeof(API_MDM_CLASSIFICATION_NODE));
                    }
                    else
                    {
                        status = MDM_STATUS_MEMORY_UNAVAILABLE;
                        break;
                    }
                }
                break;
            default:
                EPGE_ERROR_DBG(("NATMDM_natGetMetadataPropertyList: Unknown property type."));
                status = MDM_STATUS_NOT_OK;
                break;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("NATMDM_natGetMetadataPropertyList: Memory allocation failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }

        if (status == MDM_STATUS_OK)
        {
            obj_handle_array =
                (API_MDM_Object_Handle *)
                    APIMalloc(sizeof(API_MDM_Object_Handle) * num_of_data_set);

            if (obj_handle_array != NULL)
            {
                memset(obj_handle_array, 0,
                    (sizeof(API_MDM_Object_Handle) * num_of_data_set));

                /* For the below property types MDM will return the list of SYSTEMSTRING's
                   Hence data set handles retrieval is not required for these property types,
                   for all other MDM returns structure instances, hence ENGAPIMDMGetDataSetHandles()
                   is required to get the structure handles. */
                if (fetch_handle == FALSE)
                {
                    obj_handle_array[0] = (API_MDM_Object_Handle)NAT_GET_LONG_LO(jParentHandle);
                    status = MDM_STATUS_OK;
                }
                else
                {
                    /* Get the dataset handles. */
                    status =
                        ENGAPIMDMGetDataSetHandles((API_MDM_Object_Handle)
                                                   NAT_GET_LONG_LO(jParentHandle),
                                                   num_of_data_set, jPropertyType,
                                                   (ULONG) jRequestType, jStartIndex,
                                                   obj_handle_array);
                }
            }
            else
                status = MDM_STATUS_MEMORY_UNAVAILABLE;

            if (status == MDM_STATUS_OK)
            {
                /* Pass the data_list to MDM for it to get filled. */
                status = ENGAPIMDMRetrieveMetadata(obj_handle_array,
                    jStartIndex, jNumOfElements, data_list);

                if (status == MDM_STATUS_OK)
                {
                    /* Serialize the data. */
                    status = PopulateMetadataList(env, num_of_data_set, num_of_entry_per_data_set,
                        jPropertyType, data_list, jObjectArray);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("NATMDM_natGetMetadataPropertyList: ENGAPIMDMGetDataSetHandles"
                    " failed."));
            }

            /* Free the memory allocated. */
            APIFree(obj_handle_array);
            obj_handle_array = NULL;
        }
        /* Free up the resources allocated. */
        FreeMetadataResource(data_list, num_of_data_set, num_of_entry_per_data_set,
            jPropertyType);
        APIFree(data_list);
        APIFree(handles);
        data_list = NULL;
        handles = NULL;
    }

    EPGE_DBG(("NATMDM_natGetMetadataPropertyList: returned status: [%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATMDM_natGetDescriptorListCount(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jReqInfo, _in_ jintArray jPropertyArray, _in_out_ jobject jResponseHandle)
{
    API_MDM_Request_Handle req_handle = API_MDM_INVALID_HANDLE;
    API_MDM_CACHE_REQUEST_INFO mdm_req_info = {0,};
    REQUEST_INFO req_info = {0};
    MDM_STATUS mdm_status = MDM_STATUS_INVALID_PARAMETER;
    NAT_LONG_OBJREF jni_long_ref = NULLVAL;
    u16 properties_len = 0;
    API_MDM_METADATA_PROPERTIES *properties_array = NULL;

    if ((env == NULLVAL) || (jResponseHandle == 0) || (jReqInfo == 0) || (jPropertyArray == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetDescriptorListCount: invalid inputs"));
        return 0;
    }

    mdm_status = DeSerializeRequestInfo(env, jReqInfo, &req_info);

    if (mdm_status == MDM_STATUS_OK)
    {
        mdm_req_info.num_filters = req_info.num_of_filters;
        mdm_req_info.p_filter_params = req_info.filter_params;
        if (API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL == req_info.request_type)
        {
            /* Deserialize the integer params array. */
            mdm_status = DeSerializeIntegerPropertyArray(env, jPropertyArray,
                                            &properties_len, &properties_array);
        }

        if (mdm_status == MDM_STATUS_OK)
        {
#ifdef ENABLE_FEATURE_VOD_PHASE3
            if (IsRequestToFetchFromCache(req_info.request_type) == TRUE)
            {
                mdm_status = DPMDM_RequestCacheInfo(&req_handle, req_info.request_type,
                    &mdm_req_info, (ULONG)properties_len, properties_array );
            }
            else
#endif
            {
                mdm_status = ENGAPIMDMRequestCacheInfo(&req_handle, &mdm_req_info);
            }
            EPGE_DBG(("NATMDM_natGetDescriptorListCount: mdm_status: [%x] req_handle: [%x]"
                " actual_count: [%d]", mdm_status, req_handle, mdm_req_info.actual_count));
        }
        else
        {
            EPGE_ERROR_DBG(("NATMDM_natGetDescriptorListCount: DeSerializePropertyInfo failed with"
                "mdm_status: [%x] req_handle: [%x]", mdm_status));
        }
    }

    /* Store the request handle in Java class obj. */
    jni_long_ref = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jResponseHandle);
    if (jni_long_ref != NULLVAL)
    {
        NAT_SET_LONG_FROM_CINT(env, jni_long_ref, value, req_handle);
    }

    /* Release the memory allocated for the filters, once set with the
       MDM/CMDC. */
    FreeFilterParams(&req_info);

    /* Free the memory allocated for integer_params_array. */
    if (properties_array != NULL)
    {
        APIFree(properties_array);
        properties_array = NULL;
    }

    return (jint)mdm_req_info.actual_count;
}

NATEXPORT jint NATCALL NATMDM_natFillDescriptors(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jlong jRespHandle, _in_ jobjectArray jMetadataDescriptors)
{
    MDM_STATUS status = MDM_STATUS_OK;
    API_MDM_DATA request_data = {0, };
    jsize num_of_entries = 0;
    USHORT count = 0;
    USHORT indx = 0;
    API_MDM_RETRIEVAL_TYPE request_type = API_MDM_RETRIEVAL_TYPE_UNDEF;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULL;
    jintArray jPropertyArray = 0;
    ULONG num_of_data_requested = 0;
    jsize num_of_properties = 0;
    jint *properties = NULLVAL;

    if ((env == NULL) || (jMetadataDescriptors == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natFillDescriptors: Invalid parameters passed."));
        return (jint)MDM_STATUS_NOT_OK;
    }

    num_of_entries = NAT_GET_ARRAY_LEN(env, jMetadataDescriptors);
    for (indx = 0; indx < num_of_entries; indx++)
    {
        /* Get each entry and extract the property array from it. */
        jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)
            NAT_GET_OBJREF(env,
                NAT_GET_OBJECTARRAY_ELEMENT(env, jMetadataDescriptors, indx));

        if (jni_md_descriptor != NULLVAL)
        {
            jPropertyArray = NAT_GET_OBJECT(env, jni_md_descriptor, propertyType, NAT_SIG_JINT_ARR);
            request_type = NAT_GET_INT(env, jni_md_descriptor, requestType);

            num_of_properties = NAT_GET_ARRAY_LEN(env, jPropertyArray);
            properties = NAT_GET_INTARRAY_ELEMENTS(env, jPropertyArray);

            if ((num_of_properties > 0) && (properties != NULLVAL))
            {
                /* Iterate for each property and fetch the data from MDM. */
                for (count = 0; count < num_of_properties; count++)
                {
                    status = InitPropertyData(properties[count], &request_data);

                    if (status == MDM_STATUS_OK)
                    {
                        num_of_data_requested = 1;

#ifdef ENABLE_FEATURE_VOD_PHASE3
                        if (IsRequestToFetchFromCache(request_type) == TRUE)
                        {
                            status = DPMDM_RetrieveCacheInfo(NAT_GET_LONG_LO(jRespHandle),
                                indx /* start_index */, &num_of_data_requested /* No of data. */, &request_data);
                        }
                        else
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
                        {
                            status = ENGAPIMDMRetrieveCacheInfo(NAT_GET_LONG_LO(jRespHandle),
                                indx /* start_index */, &num_of_data_requested /* No of data. */, &request_data);
                        }

                        EPGE_DBG(("NATMDM_natFillDescriptors: status: [%d] property: [%d] num_of_data_returned: [%d]",
                             status, properties[count], num_of_data_requested));

                        /* Serialize the data. */
                        if ((status == MDM_STATUS_OK) && (num_of_data_requested > 0))
                        {
                            status = SerializeMetadataObjectAtIndex(env, &request_data, count,
                                NAT_GET_OBJECTARRAY_ELEMENT(env, jMetadataDescriptors, indx));
                        }
                        /* Free the memory allocated. */
                        FreeMetadataResource(&request_data, 1, 1, properties[count]);
                    }

                    /* If something went wrong while retrieval, fill null in the java hash
                       for that property. */
                    if (status != MDM_STATUS_OK)
                    {
                        NAT_SET_OBJECTARRAY_ELEMENT(env, NAT_GET_OBJECT(env, jni_md_descriptor, metadataObj, NAT_SIG_JOBJ_ARR),
                            count, 0);
                    }
                } /* END for() */
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jPropertyArray, properties);

                properties = NULL;
                num_of_properties = 0;
                jPropertyArray = 0;
            }
        }
    } /* END for() */

    EPGE_DBG(("NATMDM_natFillDescriptors: returned status: [%d]", status));
    return status;
}

NATEXPORT jint NATCALL NATMDM_natDestroyRequestSync(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jlong jRespHandle)
{
    STATUS status = MDM_STATUS_NOT_OK;

    if (env == NULL)
    {
        EPGE_ERROR_DBG(("NATMDM_natDestroyRequestSync: Invalid parameters."));
        return (jint)status;
    }
#ifdef ENABLE_FEATURE_VOD_PHASE3
    status = DPMDM_DestroyCacheRequest((API_MDM_Request_Handle)NAT_GET_LONG_LO(jRespHandle));
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

    /* If the Request to destroy was not for local cache , then Dataprovider returns NOT OK */
    if (MDM_STATUS_OK != status)
    {
        status = ENGAPIMDMDestroyCacheRequest((API_MDM_Request_Handle)NAT_GET_LONG_LO(jRespHandle));
    }
    EPGE_DBG(("NATMDM_natDestroyRequestSync: returned status: [%d]", status));
    return (jint)status;
}

void com_nds_core_epg_metadata_shutdown(void)
{
    RemoveMetadataRequestHandlerList();
    RemoveMetadataResponseList();
    ENGAPIMDMRegisterResponseListener(MDM_MODULE_TAG_NATIVE, NULL);
}

/***************************** Internal Functions **********************************/
static void NotifyJava_MetadataRequestStatus(_in_ API_MDM_Request_Handle request_handle,
    _in_ UBYTE request_status, _in_ API_MDM_RETRIEVAL_TYPE request_type,
    _in_ API_MDM_ERROR_RESPONSE *error_response, _in_ API_MDM_Response_Handle response_handle)
{
    METADATA_REQUEST_LIST_ENTRY *notification_handler_entry = NULL;
    JNI_METADATA_REQUEST_REF jni_request_obj = NULLVAL;
    API_MDM_Response_Handle dummy_handle = NULLVAL;
    NatEnv *cb_environment = NULL;
    jstring jErrorString = 0;
    jlong jRespHandle = {0,};
    i32 jRespHandlLo = 0;
    i32 jRespHandlHi = 0;
    ULONG count = 0;

    EPGE_DBG(("NotifyJava_MetadataRequestStatus: request_handle: [%x] response_handle: [%x] status[%d]"
        " request_type: [%d]", request_handle, response_handle, request_status, request_type));
    notification_handler_entry = GetMetadataRequestHandlerEntry(request_handle,
        &f_metadata_req_list_head);

    if (notification_handler_entry != NULL)
    {
        cb_environment = notification_handler_entry->cb_env;
        jni_request_obj = (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(cb_environment,
            notification_handler_entry->jRequestObj);
        if (jni_request_obj != NULLVAL)
        {
            NAT_SET_LONG_VAL(jRespHandle, 0, (jint)response_handle);

#ifndef FEATURE_STANDARD_JNI
            /* From Native 7 parameters are passed to Java but in Java only 6 parameters
               are read. This is because the 6th parameter is jlong variable
               and MCHAI does not support sending 8 byte data. For that the jlong
               data has to be splitted into 2 4 byte data and passed back to
               java layer. */
            jRespHandlLo = I64_LO(jRespHandle);
            jRespHandlHi = I64_HI(jRespHandle);
#endif

            /* Add an entry to the response handler list. */
            AddResponseListEntry(response_handle);

            if (error_response != NULL)
            {
                if (error_response->num_descriptions > 0)
                {
                    /* Convert the system string to the buffer. */
                    jErrorString = JavaStringFromSystemString(cb_environment,
                        SYSTEMSTRING_ENCODING_UNCHANGED, error_response->p_description[0]);
                    SET_PERSISTENT_FLAG(cb_environment, jErrorString);
                }

                /* Get the object reference again. */
                jni_request_obj = (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(cb_environment,
                    notification_handler_entry->jRequestObj);
                if (jni_request_obj != NULLVAL)
                {
#ifndef FEATURE_STANDARD_JNI
                    CALL_VOID_METHOD_NPARAMS(cb_environment,
                                             notification_handler_entry->notify_status_methp,
                                             NAT_GET_OBJECT(env, jni_request_obj, handler,
                                                            "Lcom/nds/core/epg/metadata/MetadataRequestImpl$MetadataRequestHandler;"),
                                             0x11, 9, notification_handler_entry->jRequestObj,
                                             request_status, error_response->error_id,
                                             error_response->error_source, jErrorString,
                                             request_type, dummy_handle, jRespHandlHi, jRespHandlLo);
#else
                    CALL_VOID_METHOD_NPARAMS(cb_environment,
                                             notification_handler_entry->notify_status_methp,
                                             NAT_GET_OBJECT(cb_environment, jni_request_obj, handler,
                                                            "Lcom/nds/core/epg/metadata/MetadataRequestImpl$MetadataRequestHandler;"),
                                             0x11, 9, notification_handler_entry->jRequestObj,
                                             request_status, error_response->error_id,
                                             error_response->error_source, jErrorString,
                                             request_type, dummy_handle, jRespHandle);
#endif
                }

                if (jErrorString != 0)
                {
                    /* Clear the persistence flag for the created error string. */
                    CLEAR_PERSISTENT_FLAG(cb_environment, jErrorString);
                }

                /* Destroy the system string handles returned as part of error response. */
                for (count = 0; count < error_response->num_descriptions; count++)
                {
                    SYSTEMSTRING_Destroy(error_response->p_description[count]);
                }
            }
            else
            {
                EPGE_DBG(("NotifyJava_MetadataRequestStatus: error_response"
                    " is null."));

#ifndef FEATURE_STANDARD_JNI
                CALL_VOID_METHOD_NPARAMS(cb_environment,
                                         notification_handler_entry->notify_status_methp,
                                         NAT_GET_OBJECT(env, jni_request_obj, handler,
                                                        "Lcom/nds/core/epg/metadata/MetadataRequestImpl$MetadataRequestHandler;"),
                                         0x11, 9, notification_handler_entry->jRequestObj,
                                         request_status, API_MDM_ERROR_ID_UNDEF,
                                         API_MDM_ERROR_SOURCE_UNDEF, 0, request_type,
                                         dummy_handle, jRespHandlHi, jRespHandlLo);
#else
                CALL_VOID_METHOD_NPARAMS(cb_environment,
                                         notification_handler_entry->notify_status_methp,
                                         NAT_GET_OBJECT(cb_environment, jni_request_obj, handler,
                                                        "Lcom/nds/core/epg/metadata/MetadataRequestImpl$MetadataRequestHandler;"),
                                         0x11, 9, notification_handler_entry->jRequestObj,
                                         request_status, API_MDM_ERROR_ID_UNDEF,
                                         API_MDM_ERROR_SOURCE_UNDEF, 0, request_type,
                                         dummy_handle, jRespHandle);
#endif
            }
        }
        else
        {
            EPGE_DBG(("NotifyJava_MetadataRequestStatus: jni_request_obj"
                " is null."));
        }
    }
    else
    {
        EPGE_DBG(("NotifyJava_MetadataRequestStatus: no handler entry found in the list."
            " Hence not notifying application."));
        ENGAPIMDMDestroyResponse(response_handle);
    }

    return;
}

#ifdef FEATURE_SYSTEM_HEALTH_REPORT
NATEXPORT jint NATCALL NATMDM_natGetSystemReport(_in_ NatEnv *env, 
            _in_ jclass thisClass, _in_ jobject jRequestData, _out_ jobject jSystemReportInfo)
{
    STATUS report_status = SYS_REPORT_STATUS_NOT_OK;
    APP_SYS_REPORT_PARAMS report_params = {0};
    ULONG request_id = SYS_REPORT_INVALID_REQUEST_ID;
    UBYTE *url = NULL;

    if (jRequestData != 0 && jSystemReportInfo != 0)
    {
        if (OK == DeserializeRequestData(env, jRequestData, &report_params))
        {
            report_status = ENGAPIMDMSystemReportCreateURL(&report_params, &request_id, &url);
            if (SYS_REPORT_STATUS_OK == report_status)
            {
                NATGENERICSYSREPORT_SerializeReport(env, request_id, url, jSystemReportInfo);
            }
            if (NULL != url)
            {
                APIFree(url);
            }
        }
    }

    return (jint)report_status;
}
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */

static METADATA_REQUEST_LIST_ENTRY* GetMetadataRequestHandlerEntry(
    _in_ API_MDM_Request_Handle request_handle,
    _in_ METADATA_REQUEST_LIST_ENTRY **handlers_head)
{
    METADATA_REQUEST_LIST_ENTRY *notification_handler = NULL;

    if (handlers_head == NULL)
    {
        return NULL;
    }

    notification_handler = *handlers_head;

    /* Find the linked list entry that relates to this Search Session Handle. */
    while (notification_handler != NULL)
    {
        if (notification_handler->request_handle == request_handle)
        {
            break;
        }
        notification_handler = notification_handler->next;
    }

    return notification_handler;
}

static STATUS AddToRequestList(_in_ NatEnv *env, _in_ jobject jMetadataRequestObj)
{
    NAT_CLASSREF clsp = NULLVAL;
    i16 firstMethodIndx = 0;
    STATUS status = MDM_STATUS_OK;
    JNI_METADATA_REQUEST_REF jni_metadata_request = NULLVAL;
    METADATA_REQUEST_LIST_ENTRY *handler_list_entry = NULL;
    jobject jHandlerObj = 0;

    jni_metadata_request = (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(env, jMetadataRequestObj);

    if (jni_metadata_request != NULLVAL)
    {
        /* Check whether there is an entry for this request object in
           the list or not. */
        handler_list_entry =
            GetMetadataRequestHandlerEntry(NAT_GET_CINT_FROM_LONG(env, jni_metadata_request, reqHndl),
                &f_metadata_req_list_head);

        if (handler_list_entry == NULL)
        {
            /* Entry not found, hence add a new entry in the list. */
            handler_list_entry = APIMalloc(sizeof(METADATA_REQUEST_LIST_ENTRY));

            if (handler_list_entry != NULL)
            {
                memset(handler_list_entry, 0,
                    (sizeof(METADATA_REQUEST_LIST_ENTRY)));
                handler_list_entry->request_handle =
                    (API_MDM_Request_Handle)NAT_GET_CINT_FROM_LONG(env, jni_metadata_request, reqHndl);
                handler_list_entry->jRequestObj = jMetadataRequestObj;

                jHandlerObj =
                    NAT_GET_OBJECT(env, jni_metadata_request, handler,
                                   "Lcom/nds/core/epg/metadata/MetadataRequestImpl$MetadataRequestHandler;");

                clsp = NAT_GET_OBJCLASSREF(env, jHandlerObj);

                if (clsp != NULLVAL)
                {
#ifndef FEATURE_STANDARD_JNI
                    firstMethodIndx = clsp->first_method_index;
#endif
                    handler_list_entry->notify_status_methp =
                        NAT_GET_METHOD(env, clsp, firstMethodIndx, "requestStatus",
                                       "(Lcom/nds/epg/metadata/MetadataRequest;BIILjava/lang/String;IJ)V");

                    NAT_SET_PERSIST_OBJECT(env, jHandlerObj);
                    handler_list_entry->cb_env = env;

                    if (f_metadata_req_list_head == NULL)
                    {
                        EPGE_DBG(("AddToRequestList: 1st Entry in the List."
                            " Registering Listener with AppEngine."));
                        handler_list_entry->next = NULL;
                        /* Register the listener only once with appengine */
                        ENGAPIMDMRegisterResponseListener(MDM_MODULE_TAG_NATIVE,
                                                NotifyJava_MetadataRequestStatus);
                    }
                    else
                    {
                        handler_list_entry->next = f_metadata_req_list_head;
                    }
                    f_metadata_req_list_head = handler_list_entry;
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                    EPGE_ERROR_DBG(("AddToRequestList: Failed to Add the callback"));
                    APIFree(handler_list_entry);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("AddToRequestList: Failed Memory allocation"));
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
            }
        }
    }

    return status;
}

static void RemoveRequestHandlerEntry(_in_ API_MDM_Request_Handle request_handle)
{
    METADATA_REQUEST_LIST_ENTRY *notification_handler_entry = f_metadata_req_list_head;
    METADATA_REQUEST_LIST_ENTRY *prev_handler_entry = NULL;
    JNI_METADATA_REQUEST_REF jni_request_obj = NULLVAL;

    /* Remove this listener from the linked list */
    while (notification_handler_entry != NULL)
    {
        if (notification_handler_entry->request_handle == request_handle)
        {
            if (notification_handler_entry == f_metadata_req_list_head)
            {
                /* reset the head of the linked-list */
                f_metadata_req_list_head = notification_handler_entry->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                if (prev_handler_entry != NULL)
                {
                    prev_handler_entry->next = notification_handler_entry->next;
                }
            }

            jni_request_obj = (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(notification_handler_entry->cb_env,
                notification_handler_entry->jRequestObj);

            if (jni_request_obj != NULLVAL)
            {
                NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                                         NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_request_obj, handler,
                                                        "Lcom/nds/core/epg/metadata/MetadataRequestImpl$MetadataRequestHandler;"));
            }

            APIFree(notification_handler_entry);
            notification_handler_entry = NULL;
            break;  /* from while */
        }
        prev_handler_entry = notification_handler_entry;
        notification_handler_entry = notification_handler_entry->next;
    }
    if (f_metadata_req_list_head == NULL)
    {
        EPGE_DBG(("RemoveRequestHandlerEntry: Deregister the metadata"
            " listener with AppEngine as handlers_head is NULL."));
        /* Deregister the handler from appengine */
        ENGAPIMDMRegisterResponseListener(MDM_MODULE_TAG_NATIVE, NULL);
    }

    return;
}

static void RemoveMetadataRequestHandlerList(void)
{
    METADATA_REQUEST_LIST_ENTRY *notification_handler_entry = NULL;
    JNI_METADATA_REQUEST_REF jni_request_obj = NULLVAL;
    jobject jHandler = 0;

    notification_handler_entry = f_metadata_req_list_head;
    while (notification_handler_entry != NULL)
    {
        /* reset the head of the linked-list */
        f_metadata_req_list_head = notification_handler_entry->next;

        jni_request_obj =
            (JNI_METADATA_REQUEST_REF)
            NAT_GET_OBJREF(notification_handler_entry->cb_env,
                           notification_handler_entry->jRequestObj);

        if (jni_request_obj != NULLVAL)
        {
            ENGAPIMDMDestroyRequest(NAT_GET_CINT_FROM_LONG(notification_handler_entry->cb_env,
                                                           jni_request_obj, reqHndl));

            jHandler = NAT_GET_OBJECT(notification_handler_entry->cb_env,
                                      jni_request_obj, handler,
                                      "Lcom/nds/core/epg/metadata/MetadataRequestImpl$MetadataRequestHandler;");

            NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env, jHandler);
        }

        APIFree(notification_handler_entry);
        notification_handler_entry = f_metadata_req_list_head;
    }

    return;
}

static void AddResponseListEntry(_in_ API_MDM_Response_Handle response_handle)
{
    METADATA_RESPONSE_LIST_ENTRY *response_entry = NULL;

    if (response_handle != API_MDM_INVALID_HANDLE)
    {
        response_entry =
            (METADATA_RESPONSE_LIST_ENTRY *)APIMalloc(sizeof(METADATA_RESPONSE_LIST_ENTRY));

        if (response_entry != NULL)
        {
            memset(response_entry, 0,
                (sizeof(METADATA_RESPONSE_LIST_ENTRY)));
            response_entry->response_handle = response_handle;

            if (f_metadata_response_list_head == NULL)
            {
                response_entry->next = NULL;
            }
            else
            {
                response_entry->next = f_metadata_response_list_head;
            }
            f_metadata_response_list_head = response_entry;
        }
        else
        {
            EPGE_ERROR_DBG(("AddResponseListEntry: Failed Memory allocation"));
        }
    }

    return;
}

static void RemoveResponseObjectEntry(_in_ API_MDM_Response_Handle response_handle,
    _in_out_ METADATA_RESPONSE_LIST_ENTRY **response_head)
{
    METADATA_RESPONSE_LIST_ENTRY *response_entry = NULL;
    METADATA_RESPONSE_LIST_ENTRY *prev_response_entry = NULL;
    METADATA_RESPONSE_LIST_ENTRY **head = NULL;

    if (response_head == NULL)
    {
        return;
    }

    response_entry = *response_head;
    head = response_head;

    while (response_entry != NULL)
    {
        if (response_entry->response_handle == response_handle)
        {
            /* Match found. Remove the entry. */
            if (response_entry == *head)
            {
                /* reset the head of the linked-list */
                *head = response_entry->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                if (prev_response_entry != NULL)
                {
                    prev_response_entry->next = response_entry->next;
                }
            }

            APIFree(response_entry);
            response_entry = NULL;
            break;  /* from while */
        }
        prev_response_entry = response_entry;
        response_entry = response_entry->next;
    }

    return;
}

static void RemoveMetadataResponseList(void)
{
    METADATA_RESPONSE_LIST_ENTRY *response_entry = NULL;

    response_entry = f_metadata_response_list_head;
    while (response_entry != NULL)
    {
        /* reset the head of the linked-list */
        f_metadata_response_list_head = response_entry->next;

        ENGAPIMDMDestroyResponse(response_entry->response_handle);
        APIFree(response_entry);
        response_entry = f_metadata_response_list_head;
    }

    return;
}

static STATUS DeSerializeIntegerPropertyArray(_in_ NatEnv *env,
    _in_ jintArray jParamArray, _out_ u16 *params_len,
    _out_ API_MDM_METADATA_PROPERTIES **integer_params_array)
{
    STATUS status = MDM_STATUS_NOT_OK;
    USHORT count = 0;
    API_MDM_METADATA_PROPERTIES *param_array = NULL;
    jint *jPropTypeArray = NULL;
    u16 length = 0;

    if (jParamArray != 0)
    {
        length = (u16)NAT_GET_ARRAY_LEN(env, jParamArray);
        jPropTypeArray = (jint *)NAT_GET_INTARRAY_ELEMENTS(env, jParamArray);

        if (jPropTypeArray != NULL && length > 0)
        {
            param_array =
                (API_MDM_METADATA_PROPERTIES *)
                    APIMalloc(length * sizeof(ULONG));

            if (param_array != NULL)
            {
                memset(param_array, 0, (length * sizeof(ULONG)));
                for (count = 0; count < length; count++)
                {
                    param_array[count] = (ULONG)jPropTypeArray[count];
                }
                status = MDM_STATUS_OK;
            }
            else
            {
                EPGE_ERROR_DBG(("DeSerializeIntegerPropertyArray: Malloc failed."));
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
            }
            NAT_RELEASE_INTARRAY_ELEMENTS(env, jParamArray, jPropTypeArray);
        }
        else
        {
            EPGE_ERROR_DBG(("DeSerializeIntegerPropertyArray: Integer property array is null."));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DeSerializeIntegerPropertyArray: No integer property set by application."));
    }

    if (status == MDM_STATUS_OK)
    {
        *integer_params_array = param_array;
        *params_len = length;
    }
    else
    {
        APIFree(param_array);
        param_array = NULL;
    }

    return status;
}

static STATUS DeSerializeStringPropertyArray(_in_ NatEnv *env,
    _in_ jobjectArray jParamArray, _out_ u16 *params_len,
    _out_ UBYTE ***params_array)
{
    STATUS status = MDM_STATUS_NOT_OK;
    USHORT count = 0;
    UBYTE **param_array = NULL;
    jobject jPropName = 0;
    u16 length = 0;

    if (jParamArray == 0)
    {
        return status;
    }

    length = (u16)NAT_GET_ARRAY_LEN(env, jParamArray);

    param_array = (UBYTE **)APIMalloc(sizeof(UBYTE *) * (length));
    if (param_array != NULL)
    {
        memset(param_array, 0, (sizeof(UBYTE *) * (length)));
        for (count = 0; count < length; count++)
        {
            jPropName = NAT_GET_OBJECTARRAY_ELEMENT(env, jParamArray, count);
            if (jPropName != 0)
            {
                param_array[count] =
                    (UBYTE *)APIMalloc(sizeof(UBYTE) * API_MDM_MAX_STRING_LEN);
                if (param_array[count] != NULL)
                {
                    memset(param_array[count], 0,
                        (sizeof(UBYTE) * API_MDM_MAX_STRING_LEN));
                    JavaStringToUTF8ByteArray(env, jPropName,
                        param_array[count], API_MDM_MAX_STRING_LEN);
                    EPGE_DBG(("DeSerializeStringPropertyArray: param_array[%d]: [%s]",
                        count, param_array[count]));
                    status = MDM_STATUS_OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("DeSerializeStringPropertyArray: Malloc failed."));
                    status = MDM_STATUS_MEMORY_UNAVAILABLE;
                    break;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("DeSerializeStringPropertyArray: Null property name failed."));
                status = ERROR;
                break;
            }
        } /* end for() */
    }
    else
    {
        EPGE_ERROR_DBG(("DeSerializeStringPropertyArray: APIMalloc() failed"));
        status = MDM_STATUS_MEMORY_UNAVAILABLE;
    }

    if (status == MDM_STATUS_OK)
    {
        *params_array = param_array;
        *params_len = length;
    }
    else
    {
        if (param_array != NULL)
        {
            for (count = 0; count < length; count++)
            {
                if (param_array[count] != NULL)
                {
                    APIFree(param_array[count]);
                    param_array[count] = NULL;
                }
            }
            APIFree(param_array);
            param_array = NULL;
        }
    }

    return status;
}

static void ParamBagFinalizer(_in_ NatEnv *env, _in_ jobject jParamBagObj)
{
    JNI_PARAM_BAG_REF jni_param_bag = NULLVAL;
    API_MDM_MetadataSet_Handle dataset_handle = API_MDM_INVALID_HANDLE;

    jni_param_bag = (JNI_PARAM_BAG_REF)NAT_GET_OBJREF(env, jParamBagObj);

    if (jni_param_bag != NULLVAL)
    {
        dataset_handle =
            (API_MDM_MetadataSet_Handle)NAT_GET_CINT_FROM_LONG(env, jni_param_bag,
                                                                 datasetHandle);

        if (dataset_handle != API_MDM_INVALID_HANDLE)
        {
            EPGE_DBG(("ParamBagFinalizer: Finalizer called for: [%x] dataset_handle",
                dataset_handle));
            ENGAPIMDMDestroyMetaDataSet(dataset_handle);

            /* Update the dataset handle in the java Param Bag object. */
            NAT_SET_LONG_FROM_CINT(env, jni_param_bag, datasetHandle, (jint)API_MDM_INVALID_HANDLE);
        }
    }

    return;
}

static void PopulateMetadataDescriptorArray(_in_ NatEnv *env,
    _in_ jobjectArray jDescriptorArray,
    _in_ jint jSize, _in_out_ API_MDM_Object_Handle *obj_handle_array)
{
    ULONG count = 0;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULLVAL;

    if (jDescriptorArray == 0)
    {
        EPGE_ERROR_DBG(("PopulateMetadataDescriptorArray: Invalid parameter."));
        return;
    }

    /* Fill the output buffer. */
    for (count = 0; count < jSize; count++)
    {
        EPGE_DBG(("PopulateMetadataDescriptorArray: obj_handle_array[%d]: [%x]",
            count, obj_handle_array[count]));
        jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env,
                                NAT_GET_OBJECTARRAY_ELEMENT(env, jDescriptorArray, count));
        if (jni_md_descriptor != NULLVAL)
        {
            NAT_SET_LONG_FROM_CINT(env, jni_md_descriptor, objHandle, (jint)obj_handle_array[count]);
        }
    }

    return;
}

static STATUS DeSerializeSortCriteria(_in_ NatEnv *env, _in_ JNI_SORT_DATA_REF jni_sort_data,
    _in_out_ API_MDM_SORT_CONFIG_PARAMS *sort_param)
{

    /* Copy the sort order and sort type values to the memory allocated. */
    sort_param->sort_type = NAT_GET_INT(env, jni_sort_data, type);
    sort_param->sort_order = NAT_GET_INT(env, jni_sort_data, order);

    return MDM_STATUS_OK;
}

static STATUS DeSerializeRequestInfo(_in_ NatEnv *env,
    _in_ jobject jReqInfoObj, _in_out_ REQUEST_INFO *request_info)
{
    JNI_REQUEST_INFO_REF jni_req_info = NULLVAL;
    JNI_FILTER_DATA_REF jni_filter_data = NULLVAL;
    JNI_SORT_DATA_REF jni_sort_data = NULLVAL;
    jint *jFilterTypeArray = NULL;
    jobjectArray jFilterDataObjArray = 0;
    jobject jFilterObj = 0;
    jobjectArray jFilterTypeArrayObj = 0;
    jobject jSortDataObj = 0;
    u16 array_len = 0;
    USHORT count = 0;
    STATUS status = MDM_STATUS_NOT_OK;

    if (jReqInfoObj == 0)
    {
        EPGE_ERROR_DBG(("DeSerializeRequestInfo: Invalid parameter."));
        return status;
    }

    jni_req_info = (JNI_REQUEST_INFO_REF)NAT_GET_OBJREF(env, jReqInfoObj);
    if (jni_req_info != NULLVAL)
    {
        request_info->request_type = NAT_GET_INT(env, jni_req_info, requestType);
        jFilterObj = NAT_GET_OBJECT(env, jni_req_info, filter,
                                    "Lcom/nds/core/epg/metadata/RequestInfoImpl$FilterData;");
        if (jFilterObj != 0)
        {
            jni_filter_data = (JNI_FILTER_DATA_REF)NAT_GET_OBJREF(env, jFilterObj);
            if (jni_filter_data != NULLVAL)
            {
                jFilterTypeArrayObj =
                    NAT_GET_OBJECT(env, jni_filter_data, filterType, NAT_SIG_JINT_ARR);
                /* Get the array size of the parameters stored. */
                array_len = (u16)NAT_GET_ARRAY_LEN(env, jFilterTypeArrayObj);
                jFilterTypeArray = NAT_GET_INTARRAY_ELEMENTS(env, jFilterTypeArrayObj);

                jFilterDataObjArray = NAT_GET_OBJECT(env, jni_filter_data, filterData,
                                                     NAT_SIG_JOBJ_ARR);
            }
            else
            {
                EPGE_ERROR_DBG(("DeSerializeRequestInfo: JNI Filter data are null."));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("DeSerializeRequestInfo: Filter Object is null."));
        }
    }

    if ((jFilterTypeArray != NULL) && (jFilterDataObjArray != 0) &&
        (array_len > 0))
    {
        /* Allocate memory for the filter params. */
        request_info->filter_params =
            (API_MDM_FILTER_CONFIG_PARAMS *)
                APIMalloc(sizeof(API_MDM_FILTER_CONFIG_PARAMS) * array_len);

        if (request_info->filter_params != NULL)
        {
            memset(request_info->filter_params, 0,
                   (sizeof(API_MDM_FILTER_CONFIG_PARAMS) * array_len));
            request_info->num_of_filters = array_len;

            /* Copy the table info to the output buffer. */
            for (count = 0; count < array_len; count++)
            {
                if (jFilterTypeArray[count] == API_MDM_FILTER_TYPE_LOCATOR)
                {
                    status = DeSerializeRequestInfoLocFilter(env,
                        NAT_GET_OBJECTARRAY_ELEMENT(env, jFilterDataObjArray, count),
                        &request_info->filter_params[count]);
                }
                else
                {
                    /* Filter Data. */
                    status = DeSerializeRequestHash(env,
                                NAT_GET_OBJECTARRAY_ELEMENT(env,
                                    jFilterDataObjArray, count),
                               jFilterTypeArray[count],
                               &request_info->filter_params[count]);
                }
                if (status != MDM_STATUS_OK)
                {
                    break;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("DeSerializeRequestInfo: Malloc failed!!!!"));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }

        if (status == MDM_STATUS_OK)
        {
            jSortDataObj = NAT_GET_OBJECT(env, jni_req_info, sortCriteria,
                                    "Lcom/nds/epg/metadata/MetadataSortCriteria;");
            if (jSortDataObj != 0)
            {
                jni_sort_data = (JNI_SORT_DATA_REF)NAT_GET_OBJREF(env, jSortDataObj);
                if (jni_sort_data != NULL)
                {
                    /* Allocate memory for the filter params. */
                    request_info->sort_params =
                        (API_MDM_SORT_CONFIG_PARAMS *)
                            APIMalloc(sizeof(API_MDM_SORT_CONFIG_PARAMS));
                    if (request_info->sort_params != NULL)
                    {
                        memset(request_info->sort_params, 0, sizeof(API_MDM_SORT_CONFIG_PARAMS));
                        request_info->num_sort_params = 1;
                        status = DeSerializeSortCriteria(env, jni_sort_data, request_info->sort_params);
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("DeSerializeRequestInfo:API_MDM_SORT_CONFIG_PARAMS: Malloc failed!!!!"));
                        status = MDM_STATUS_MEMORY_UNAVAILABLE;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("DeSerializeRequestInfo: JNI sort data is null."));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("DeSerializeRequestInfo: Sort Criteria Object is null."));
            }
        }
        else
        {
            EPGE_DBG(("DeSerializeRequestInfo: DeSerializeRequestHash Failed OR Malloc of Filterdata failed."));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DeSerializeRequestInfo: Filter data are null."));
    }

    /* Release the native array */
    if (jFilterTypeArray != NULL)
    {
        NAT_RELEASE_INTARRAY_ELEMENTS(env, jFilterTypeArrayObj, jFilterTypeArray);
    }
    EPGE_DBG(("DeSerializeRequestInfo() <return status = %d>", status));

    return status;
}

static STATUS DeSerializeRequestInfoLocFilter(_in_ NatEnv *env, _in_ jobject jFilterDataObj, _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_params)
{
    JNI_LOCATOR jni_loc = {0};
    STATUS status = MDM_STATUS_INVALID_PARAMETER;

    /* Check whether both content_id and instance_id are set. */
    if (NATLOCATOR_DeSerialiseLocator(env, jFilterDataObj, &jni_loc) == OK)
    {
        /* Filter Data. */
        if (jni_loc.contentIdentifier != 0)
        {
            status = DeSerializeRequestHash(env, jni_loc.contentIdentifier,
                API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER, filter_params);
        }
        else
        {
            status = DeSerializeOtherIdentifierFilter(env, &jni_loc, filter_params);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DeSerializeRequestInfo: NATLOCATOR_DeSerialiseLocator()"
            " failed !!!"));
    }
    EPGE_DBG(("DeSerializeRequestInfoLocFilter() <return status = %d>", status));

    return status;
}

static STATUS DeSerializeOtherIdentifierFilter(_in_ NatEnv *env, JNI_LOCATOR *jni_loc, _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_params)
{
    LOCATOR loc = {0};
    UBYTE content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    STATUS status = MDM_STATUS_NOT_OK;
    USHORT str_len = 0;

    if (OK == NATLOCATOR_EngineLocatorFromJNI(env, jni_loc, &loc))
    {
        if (OK == APPBASE_GetContentIdentifierFromLocator(&loc, content_identifier))
        {
            EPGE_DBG(("DeSerializeOtherIdentifierFilter() <content_identifier = %s>", content_identifier));
            APIStrLen(content_identifier, &str_len);
            if (0 < str_len)
            {
                /* this memory will be freed in FreeFilterParams() */
                filter_params->config_info.p_config_value = APIMalloc(str_len);
                if (NULL != filter_params->config_info.p_config_value)
                {
                    memcpy(filter_params->config_info.p_config_value, content_identifier, str_len);
                    ((UBYTE *)filter_params->config_info.p_config_value)[str_len - 1] = '\0';
                    /* API_MDM_FILTER_TYPE_OTHER_IDENTIFIER is not supported from HE, so API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER is used */
                    filter_params->filter_type = API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER;

                    /* Since MDM can support a list of parameters for the same filter type
                       and as of now Engine is supporting only 1 parameter for 1 filter type
                       number of values are set as 1 with MDM. */
                    filter_params->config_info.type = API_MDM_SET_TYPE_SET;
                    filter_params->config_info.num_of_values = 1;
                    status = MDM_STATUS_OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("DeSerializePlainStringFilterParams() <malloc fail> "));
                }
            }
        }
    }
    EPGE_DBG(("DeSerializeOtherIdentifierFilter() <return status = %d>", status));

    return status;
}

static STATUS DeSerializeRequestHash(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_ jint jFilterType, _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    uint32_t num_of_values = 1;

    if (jFilterDataObject == 0)
    {
        EPGE_ERROR_DBG(("DeSerializeRequestHash: Null parameter."));
        return status;
    }

    EPGE_DBG(("DeSerializeRequestHash: Filter type: [%d]", jFilterType));

    switch (jFilterType)
    {
    case API_MDM_FILTER_TYPE_CLASSIFICATION_ID:
        /* Create system locator and set with MDM config param. */
        status = DeSerializeSystemLocFilterParams(env, jFilterType, (jstring)jFilterDataObject,
            filter_param);
        break;
    case API_MDM_FILTER_TYPE_LANGUAGE:
        /* Create Sys Lang handle and set it with MDM config params. */
        status = DeSerializeSystemLangFilterParams(env, (jstring)jFilterDataObject,
            filter_param);
        break;
    case API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER:
    case API_MDM_FILTER_TYPE_OTHER_IDENTIFIER:
        status = DeSerializePlainStringFilterParams(env, (jstring)jFilterDataObject,
                filter_param);
        break;
    case API_MDM_FILTER_TYPE_CATALOGUE_ID:
    case API_MDM_FILTER_TYPE_PROFILE_ID:
    case API_MDM_FILTER_TYPE_REGION_ID:
    case API_MDM_FILTER_TYPE_CLASSIFICATION_KEY:
    case API_MDM_FILTER_TYPE_VERSION:
    case API_MDM_FILTER_TYPE_CURRENCY:
    case API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_STRING:
        /* Create system string and set it with MDM config params. */
        status = DeSerializeSystemStringFilterParams(env, (jstring)jFilterDataObject,
            filter_param);
        break;
    case API_MDM_FILTER_TYPE_OFFER_ID:
    case API_MDM_FILTER_TYPE_CA_SYSTEMID:
        status = DeSerializeLongFilterParams(env, jFilterDataObject, filter_param);
        break;
    case API_MDM_FILTER_TYPE_SKIP_INDEX:
    case API_MDM_FILTER_TYPE_COUNT:
    case API_MDM_FILTER_TYPE_PARENTALRATING:
    case API_MDM_FILTER_TYPE_EXPAND_LEVELS:
    case API_MDM_FILTER_TYPE_METADATA_ORIGIN:
    case API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_FIELD:
    case API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_PREFIX:
        status = DeSerializeIntFilterParams(env, jFilterDataObject, filter_param);
        break;
    case API_MDM_FILTER_TYPE_CLASSIFICATION_TYPE:
        status = DeSerializeIntArrayFilterParams(env, jFilterDataObject, filter_param);
        num_of_values = NAT_GET_ARRAY_LEN(env, jFilterDataObject);
        break;
    case API_MDM_FILTER_TYPE_ADULT_FLAG:
    case API_MDM_FILTER_TYPE_IS_PURCHASABLE:
        status = DeSerializeBoolFilterParams(env, jFilterDataObject, filter_param);
        break;
    default:
        EPGE_ERROR_DBG(("DeSerializeRequestHash: Unknown Filter type."));
        break;
    }

    if (status == MDM_STATUS_OK)
    {
        /* Filter type. */
        filter_param->filter_type = (API_MDM_FILTER_TYPE)jFilterType;

        /* Since MDM can support a list of parameters for the same filter type
           and as of now Engine is supporting only 1 parameter for 1 filter type
           number of values are set as 1 with MDM. */
        filter_param->config_info.type = API_MDM_SET_TYPE_SET;
        filter_param->config_info.num_of_values = num_of_values;
        EPGE_DBG(("DeSerializeRequestHash: Num of values: [%d]",
            filter_param->config_info.num_of_values));
    }
    else
    {
        /* Set invalid Filter type. */
        filter_param->filter_type = API_MDM_FILTER_TYPE_UNDEF;
    }

    EPGE_DBG(("DeSerializeRequestHash: return status: [%d]", status));
    return status;
}

static void FreeFilterParams(_in_ REQUEST_INFO *req_info)
{
    USHORT count = 0;

    for (count = 0; count < req_info->num_of_filters; count++)
    {
        switch (req_info->filter_params[count].filter_type)
        {
        case API_MDM_FILTER_TYPE_CLASSIFICATION_ID:
            if (req_info->filter_params[count].config_info.p_config_value != NULL)
            {
                SYSTEMLOCATOR_Delete(((SYSTEMLOCATOR_Handle *)req_info->filter_params[count].config_info.p_config_value)[0]);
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
        case API_MDM_FILTER_TYPE_METADATA_ORIGIN:
        case API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_FIELD:
        case API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_PREFIX:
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
            EPGE_ERROR_DBG(("FreeFilterParams: Unknown Filter type."));
            break;
        }
    }

    /* Release the memory allocated for Filter params. */
    APIFree(req_info->filter_params);
    req_info->filter_params = NULL;
    /* Release the memory allocated for Sort params. */
    APIFree(req_info->sort_params);
    req_info->sort_params = NULL;

    return;
}

static STATUS DeSerializeSystemStringFilterParams(_in_ NatEnv *env, _in_ jstring jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    UBYTE param[API_MDM_MAX_STRING_LEN + PREFIX_AND_TER_LEN] = {0,};
    STATUS status = MDM_STATUS_NOT_OK;
    SYSTEMSTRING_Handle *string_handle = SYSTEMSTRING_NULL_HANDLE;
    USHORT str_len = 0;

    string_handle = (SYSTEMSTRING_Handle *)APIMalloc(sizeof(SYSTEMSTRING_Handle));
    if (string_handle != NULL)
    {
        memset(string_handle, 0, (sizeof(SYSTEMSTRING_Handle)));
        JavaStringToUTF8ByteArray(env, jFilterDataObject, param, API_MDM_MAX_STRING_LEN);
        EPGE_DBG(("DeSerializeSystemStringFilterParams: param: [%s]", param));

        /* Create the system string and assign it to the output. */
        APIStrLen(param, &str_len);
        status = ENGAPICmcUtilCreateSystemString(param, (UBYTE *)"eng", str_len,
            string_handle);

        if (status == MDM_STATUS_OK)
        {
            filter_param->config_info.p_config_value = (void *)string_handle;
            EPGE_DBG(("DeSerializeSystemStringFilterParams: string_handle: [%x]",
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
    else
    {
        status = MDM_STATUS_MEMORY_UNAVAILABLE;
    }

    return status;
}

static STATUS DeSerializeLongFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_LONG_OBJREF jni_long_param = NULLVAL;
    uint32_t *param = NULL;

    jni_long_param = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jFilterDataObject);
    if (jni_long_param != NULLVAL)
    {
        param = (uint32_t *)APIMalloc(sizeof(uint32_t));
        if (param != NULL)
        {
            /* Copy the value to the memory allocated. */
            *param = NAT_GET_CINT_FROM_LONG(env, jni_long_param, value);
            filter_param->config_info.p_config_value = (void *)param;
            EPGE_DBG(("DeSerializeLongFilterParams: long value: [%x]",
                *param));
            status = MDM_STATUS_OK;
        }
        else
        {
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
    }

    return status;
}

static STATUS DeSerializeIntArrayFilterParams(_in_ NatEnv *env, _in_ jobjectArray jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_int_param = NULLVAL;
    uint32_t *param = NULL;
    ULONG size = 0;
    ULONG count = 0;

    size = NAT_GET_ARRAY_LEN(env, jFilterDataObject);
    EPGE_DBG(("DeSerializeIntArrFilterParams: array size:[%d]", size));
    if ((0 != jFilterDataObject) && (size > 0))
    {
        param = (uint32_t *)APIMalloc(sizeof(uint32_t) * size);
        if (param != NULL)
        {
            for (count = 0; count < size; count++)
            {
                /* Copy the value to the memory allocated. */
                jni_int_param = (NAT_INT_OBJREF)NAT_GET_OBJREF(env,
                        NAT_GET_OBJECTARRAY_ELEMENT(env, jFilterDataObject, count));
                if (jni_int_param != NULLVAL)
                {
                    param[count] = NAT_GET_INT(env, jni_int_param, value);
                    EPGE_DBG(("DeSerializeIntArrFilterParams: long value at index[%d]: [%x]",
                        count, param[count]));
                }
            }
            filter_param->config_info.p_config_value = (void *)param;
            status = MDM_STATUS_OK;
        }
        else
        {
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
    }

    return status;
}

static STATUS DeSerializeIntFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_int_param = NULLVAL;
    uint32_t *param = NULL;

    jni_int_param = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jFilterDataObject);
    if (jni_int_param != NULLVAL)
    {
        param = (uint32_t *)APIMalloc(sizeof(uint32_t));
        if (param != NULL)
        {
            /* Copy the value to the memory allocated. */
            *param = NAT_GET_INT(env, jni_int_param, value);
            filter_param->config_info.p_config_value = (void *)param;
            EPGE_DBG(("DeSerializeIntFilterParams: long value: [%x]",
                *param));
            status = MDM_STATUS_OK;
        }
        else
        {
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
    }

    return status;
}

static STATUS DeSerializeBoolFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_BOOLEAN_OBJREF jni_bool_param = NULLVAL;
    uint32_t *param = NULL;

    jni_bool_param = (NAT_BOOLEAN_OBJREF)NAT_GET_OBJREF(env, jFilterDataObject);
    if (jni_bool_param != NULLVAL)
    {
        param = (uint32_t *)APIMalloc(sizeof(uint32_t));
        if (param != NULL)
        {
            /* Copy the value to the memory allocated. */
            *param = NAT_GET_BOOLEAN(env, jni_bool_param, value);
            filter_param->config_info.p_config_value = (void *)param;
            EPGE_DBG(("DeSerializeBoolFilterParams: bool value: [%d]",
                *param));
            status = MDM_STATUS_OK;
        }
        else
        {
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
    }

    return status;
}

static STATUS DeSerializeSystemLangFilterParams(_in_ NatEnv *env, _in_ jstring jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    UBYTE param[LANG_CODE_STR_LEN + 1] = {0,};
    SYSTEMLANG_ISO639 *sys_lang = NULL;
    SYSTEM_STATUS sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;

    sys_lang = (SYSTEMLANG_ISO639 *)APIMalloc(sizeof(SYSTEMLANG_ISO639));
    if (sys_lang != NULL)
    {
        memset(sys_lang, 0, (sizeof(SYSTEMLANG_ISO639)));
        JavaStringToCDataArray(env, jFilterDataObject, param, LANG_CODE_STR_LEN);
        EPGE_DBG(("DeSerializeSystemLangFilterParams: iso639: [%s]", param));

        /* Create the system language and assign it to the output. */
        sys_status = SYSTEMLANG_MapIso639(param, sys_lang);

        if (sys_status == SYSTEMLANG_STATUS_OK)
        {
            filter_param->config_info.p_config_value = (void *)sys_lang;
            EPGE_DBG(("DeSerializeSystemLangFilterParams: sys_lang: [%x]",
                *sys_lang));
        }
        else
        {
            /* SYSTEMLANG_Handle creation failed. Free the memory allocated for it. */
            APIFree(sys_lang);
            sys_lang = NULL;
            EPGE_ERROR_DBG(("DeSerializeSystemLangFilterParams: SYSTEMLANG_MapIso639() failed."));
        }
    }

    return ((sys_status == SYSTEMLANG_STATUS_OK) ? MDM_STATUS_OK : MDM_STATUS_NOT_OK);
}

static STATUS SerializeMetadataObjectAtIndex(_in_ NatEnv *env, _in_ API_MDM_DATA *request_data,
    _in_ USHORT obj_index, _in_out_ jobject jDescriptorObj)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_integer_metadata = NULLVAL;
    NAT_LONG_OBJREF jni_long_metadata = NULLVAL;
    NAT_BOOLEAN_OBJREF jni_boolean_metadata = NULLVAL;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULLVAL;
    jstring jTempString = 0;
    jobject jMetadata = 0;
    jobjectArray jMetadataArr = 0;
    jlong jTempLong = { 0 };
    EVENT_CONTENT_TYPE content_type = CONTENT_TYPE_NONE;
    SYSTEMLOCATOR_Propid prop_id = SYSTEMLOCATOR_PROP_ID_INVALID;

    /* Deserialize the Descriptor Object. */
    jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
    if ((jni_md_descriptor != NULLVAL) &&
        (NAT_GET_OBJECT(env, jni_md_descriptor, metadataObj, NAT_SIG_JOBJ_ARR) != 0))
    {
        jMetadataArr = NAT_GET_OBJECT(env, jni_md_descriptor, metadataObj, NAT_SIG_JOBJ_ARR);
        jMetadata = NAT_GET_OBJECTARRAY_ELEMENT(env, jMetadataArr, obj_index);

        if (jMetadata != 0)
        {
            switch (request_data->metadata_property_type)
            {
            case API_MDM_METADATA_BASE_CONTENT_DATA:
                status = SerializeBaseContent(env, jMetadata,
                    request_data->request_data_ptr.p_base_content_data);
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
            case API_MDM_METADATA_CONTENT_URI:
            case API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE:
            case API_MDM_METADATA_OFFER_NAME:
            case API_MDM_METADATA_OBJECT_ID:
            case API_MDM_METADATA_CHANNEL_NAME:
            case API_MDM_METADATA_DISK_QUOTA_NAME:
            case API_MDM_METADATA_OPPV_OPCODE:
            case API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME:
            case API_MDM_METADATA_FRIENDLY_NAME:
                jTempString = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                    *((SYSTEMSTRING_Handle *)request_data->request_data_ptr.p_extended_content_data));

                jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
                if (jni_md_descriptor != NULL)
                {
                    jMetadataArr = NAT_GET_OBJECT(env, jni_md_descriptor, metadataObj, NAT_SIG_JOBJ_ARR);
                    NAT_SET_OBJECTARRAY_ELEMENT(env, jMetadataArr, obj_index, jTempString);
                    status = MDM_STATUS_OK;
                }
                break;

            case API_MDM_METADATA_SERIES_SEASON_LOCATOR:
            case API_MDM_METADATA_SERIES_SEASON_EPISODE_LOCATOR:
                /* ContentIdentifier */
                jTempString = JavaStringFromCByteArray(env, (UBYTE *)(request_data->request_data_ptr.p_extended_content_data));
                jni_md_descriptor = (JNI_BASE_CONTENT_REF)NAT_GET_OBJREF(env, jDescriptorObj);

                if (jni_md_descriptor != NULL)
                {
                    jMetadataArr = NAT_GET_OBJECT(env, jni_md_descriptor, metadataObj, NAT_SIG_JOBJ_ARR);
                    NAT_SET_OBJECTARRAY_ELEMENT(env, jMetadataArr, obj_index, jTempString);
                    status = MDM_STATUS_OK;
                }
                break;

            /* For this property, engine will get the string from MDM and parse it
               to extract the frequency and the same is returned to EPG. */
            case API_MDM_METADATA_SIGNUP_CRID_INFO:
                status = SerializeCRIDInfo(env, jMetadata,
                    *((SYSTEMSTRING_Handle *)request_data->request_data_ptr.p_extended_content_data));
                break;
            case API_MDM_METADATA_CATALOGUE_ID:
                /* Just extracting the catalogueId from the structure. */
                jTempString = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                    request_data->request_data_ptr.p_catalogue_id->catalogue_id);

                jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
                if (jni_md_descriptor != NULL)
                {
                    jMetadataArr = NAT_GET_OBJECT(env, jni_md_descriptor, metadataObj, NAT_SIG_JOBJ_ARR);
                    NAT_SET_OBJECTARRAY_ELEMENT(env, jMetadataArr, obj_index, jTempString);
                    status = MDM_STATUS_OK;
                }
                break;
            case API_MDM_METADATA_CLASSIFICATION_ID:
            case API_MDM_METADATA_PDL_ASSET_ID:
            case API_MDM_METADATA_PDL_CATALOGUE_ID:
            case API_MDM_METADATA_PDL_GROUP_ID:
                prop_id = GetSysLocPropId(*((SYSTEMLOCATOR_Handle *)request_data->request_data_ptr.p_extended_content_data),
                    FALSE);

                jTempString = GetJavaStringFromSysLocator(env,
                    *((SYSTEMLOCATOR_Handle *)request_data->request_data_ptr.p_extended_content_data),
                    prop_id);

                jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
                if (jni_md_descriptor != NULL)
                {
                    jMetadataArr = NAT_GET_OBJECT(env, jni_md_descriptor, metadataObj, NAT_SIG_JOBJ_ARR);
                    NAT_SET_OBJECTARRAY_ELEMENT(env, jMetadataArr, obj_index, jTempString);
                    status = MDM_STATUS_OK;
                }
                RELEASE_TEMP_JAVA_STRING(env, jTempString);
                break;
            case API_MDM_METADATA_PROGRAM_ID:
                jTempString = GetJavaProgramIdStrFromSysLocator(env,
                    *((SYSTEMLOCATOR_Handle *)request_data->request_data_ptr.p_extended_content_data));

                jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
                if (jni_md_descriptor != NULL)
                {
                    jMetadataArr = NAT_GET_OBJECT(env, jni_md_descriptor, metadataObj, NAT_SIG_JOBJ_ARR);
                    NAT_SET_OBJECTARRAY_ELEMENT(env, jMetadataArr, obj_index, jTempString);
                    status = MDM_STATUS_OK;
                }
                RELEASE_TEMP_JAVA_STRING(env, jTempString);
                break;
            case API_MDM_METADATA_COPY_PROTECTION:
            case API_MDM_METADATA_CONTENT_USAGE:
            case API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
            case API_MDM_METADATA_OFFER_PRIORITY:
            case API_MDM_METADATA_CHANNEL_NUMBER:
            case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
            case API_MDM_METADATA_CONTENT_STATUS:
            case API_MDM_METADATA_REMINDER_STATUS:
            case API_MDM_METADATA_DOWNLOAD_STATUS:
            case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
            case API_MDM_METADATA_SERVICE_TYPE:
#ifdef ENABLE_FEATURE_VOD_PHASE3
            case DP_MDM_PROPERTY_CONTENT_AVAILABILITY_FLAGS:
#endif
                jni_integer_metadata = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetadata);
                if (jni_integer_metadata != NULLVAL)
                {
                    NAT_SET_INT(env, jni_integer_metadata, value,
                        *((ULONG *)(request_data->request_data_ptr.p_extended_content_data)));
                    status = MDM_STATUS_OK;
                }
                break;
            case API_MDM_METADATA_PDL_CONTENT_TYPE:
                jni_integer_metadata = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetadata);
                if (jni_integer_metadata != NULLVAL)
                {
                    content_type = MapIPContentType(
                        *((ULONG *)(request_data->request_data_ptr.p_extended_content_data)));
                    NAT_SET_INT(env, jni_integer_metadata, value, content_type);
                    status = MDM_STATUS_OK;
                }
                break;
            case API_MDM_METADATA_BOOKING_TYPE:
                status = SerializeBookingType(env, jMetadata,
                    request_data->request_data_ptr.p_booking_details);
                break;
            case API_MDM_METADATA_RECORD_STATUS:
                status = SerializeRecordStatus(env, jMetadata,
                    request_data->request_data_ptr.p_record_details);
                break;
            case API_MDM_METADATA_RECORD_SIZE:
            case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
                jni_long_metadata = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetadata);
                if (jni_long_metadata != NULLVAL)
                {
                    NAT_SET_LONG_VAL(jTempLong,
                            xuint64_t_high((xuint64_t *)(request_data->request_data_ptr.p_extended_content_data)),
                            xuint64_t_low((xuint64_t *)(request_data->request_data_ptr.p_extended_content_data)));
                    NAT_SET_LONG(env, jni_long_metadata, value, jTempLong);

                    status = MDM_STATUS_OK;
                }
                break;
            /* In Java 8 Long object is instantiated. */
            case API_MDM_METADATA_SCORE:
            case API_MDM_METADATA_ORDERNUM:
            case API_MDM_METADATA_RECORDED_START_DATE_TIME:
            case API_MDM_METADATA_BOOKING_TIME:
            case API_MDM_METADATA_RECORDED_DURATION:
            case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
            case API_MDM_METADATA_OFFER_LASTBUY_DATETIME:
                jni_long_metadata = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetadata);
                if (jni_long_metadata != NULLVAL)
                {
                    NAT_SET_LONG_FROM_CINT(env, jni_long_metadata, value,
                        *((ULONG *)(request_data->request_data_ptr.p_extended_content_data)));
                    status = MDM_STATUS_OK;
                }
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
#ifdef FEATURE_HEP_BILL_ON_VIEW
            case API_MDM_METADATA_IS_HEP_PURCHASED:
#endif
                jni_boolean_metadata = (NAT_BOOLEAN_OBJREF)NAT_GET_OBJREF(env, jMetadata);
                if (jni_boolean_metadata != NULLVAL)
                {
                    NAT_SET_BOOLEAN(env, jni_boolean_metadata, value,
                        *((BOOLEAN *)(request_data->request_data_ptr.p_extended_content_data)));
                    status = MDM_STATUS_OK;
                }
                break;
            case API_MDM_METADATA_DRM_FLAGS:
                status = SerializeContentDRMDetails(env, jMetadata,
                    request_data->request_data_ptr.p_content_drm_flags);
                break;
            case API_MDM_METADATA_OFFER_DRM_FLAGS:
                status = SerializeOfferDRMDetails(env, jMetadata,
                    request_data->request_data_ptr.p_offer_drm_flags);
                break;
            case API_MDM_METADATA_CONTENT_ID_EXPIRY:
            case API_MDM_METADATA_SERIES_ID_EXPIRY:
                jni_long_metadata = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetadata);
                if (jni_long_metadata != NULLVAL)
                {
                    NAT_SET_LONG_HI(jTempLong,
                        ((API_MDM_64BIT_UINT *)(request_data->request_data_ptr.p_extended_content_data))->msb);
                    NAT_SET_LONG_LO(jTempLong,
                        ((API_MDM_64BIT_UINT *)(request_data->request_data_ptr.p_extended_content_data))->lsb);
                    NAT_SET_LONG(env, jni_long_metadata, value, jTempLong);
                    status = MDM_STATUS_OK;
                }
                break;
            case API_MDM_METADATA_BASE_OFFER:
                status = SerializeBaseOffer(env, jMetadata,
                    request_data->request_data_ptr.p_offer_list);
                break;
            case API_MDM_METADATA_OFFER_FECM:
                status = SerializeOfferFECMPayload(env, jMetadata,
                    (SYSTEMSTRING_Handle *)(request_data->request_data_ptr.p_extended_content_data));
                break;
            case API_MDM_METADATA_PURCHASE_INFO:
                status = SerializePurchasePackets(env, jMetadata,
                    request_data->request_data_ptr.p_purchase_info);
                break;
            case API_MDM_METADATA_BASE_CLASSIFICATION:
                status = SerializeBaseClassification(env, jMetadata,
                    request_data->request_data_ptr.p_classification_details);
                break;
            case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
                status = SerializeContentInstanceDelivery(env, jMetadata,
                    request_data->request_data_ptr.p_content_instance);
                break;
            default:
                EPGE_ERROR_DBG(("SerializeMetadataObjectAtIndex: Unknown property type passed."));
                status = MDM_STATUS_NOT_OK;
                break;
            }
        }
    }

    return status;
}

static STATUS DeSerializePlainStringFilterParams(_in_ NatEnv *env, _in_ jstring jFilterDataObject,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    USHORT str_len = 0;
    STATUS status = MDM_STATUS_NOT_OK;
    UBYTE temp_str[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};

    JavaStringToCUBYTEArray(env, jFilterDataObject, temp_str, EPGE_MAX_LOCATOR_URI_LENGTH);
    EPGE_DBG(("DeSerializePlainStringFilterParams: content_identifier: [%s]", temp_str));

    APIStrLen(temp_str, &str_len);
    if (0 < str_len)
    {
        filter_param->config_info.p_config_value = APIMalloc(str_len);

        if (NULL != filter_param->config_info.p_config_value)
        {
            memcpy(filter_param->config_info.p_config_value, temp_str, str_len);
            ((UBYTE *)filter_param->config_info.p_config_value)[str_len - 1] = '\0';
            status = MDM_STATUS_OK;
        }
        else
        {
            EPGE_ERROR_DBG(("DeSerializePlainStringFilterParams() <malloc fail> "));
        }
    }

    return status;
}

#ifdef FEATURE_SYSTEM_HEALTH_REPORT
static STATUS DeserializeRequestData(_in_ NatEnv *env, _in_ jobject jRequestData,
    _out_ APP_SYS_REPORT_PARAMS *report_params)
{
    STATUS status = ERROR;
    JNI_REQUEST_DATA_REF jni_request_data = NULLVAL;
    jstring jTempString = 0;

    jni_request_data = (JNI_REQUEST_DATA_REF)NAT_GET_OBJREF(env, jRequestData);

    if (jni_request_data != NULLVAL)
    {
        report_params->error_id = NAT_GET_INT(env, jni_request_data, errorId);
        report_params->error_source= NAT_GET_INT(env, jni_request_data, errorSource);
        jTempString = NAT_GET_OBJECT(env, jni_request_data, appaData, NAT_SIG_JSTRING);

        if (jTempString != 0)
        {
            JavaStringToCDataArray(env, jTempString, report_params->app_data, APP_SYS_REPORT_MAX_APP_DATA_SIZE);
        }
        else
        {
            EPGE_DBG(("DeserializeRequestData: appadata not set"));
        }

        status = OK;
    }

    return status;
}
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */
static STATUS SerializeMetadataObject(_in_ NatEnv *env, _in_ API_MDM_DATA *request_data,
    _in_out_ jobject jDescriptorObj)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_integer_metadata = NULLVAL;
    NAT_LONG_OBJREF jni_long_metadata = NULLVAL;
    NAT_BOOLEAN_OBJREF jni_boolean_metadata = NULLVAL;
    jobject jMetaDataObj = 0;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULLVAL;
    jstring jTempString = 0;
    jlong jTempLong = { 0 };
    SYSTEMLOCATOR_Propid prop_id = SYSTEMLOCATOR_PROP_ID_INVALID;

    /* Deserialize the Descriptor Object. */
    jni_md_descriptor  = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);

    if ((jni_md_descriptor != NULLVAL) &&
        (NAT_GET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ) != 0))
    {
        jMetaDataObj = NAT_GET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ);

        switch (request_data->metadata_property_type)
        {
        case API_MDM_METADATA_BASE_CONTENT_DATA:
            status = SerializeBaseContent(env, jMetaDataObj,
                                          request_data->request_data_ptr.p_base_content_data);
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
        case API_MDM_METADATA_CONTENT_URI:
        case API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE:
        case API_MDM_METADATA_OFFER_NAME:
        case API_MDM_METADATA_OBJECT_ID:
        case API_MDM_METADATA_CHANNEL_NAME:
        case API_MDM_METADATA_DISK_QUOTA_NAME:
        case API_MDM_METADATA_OPPV_OPCODE:
        case API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME:
        case API_MDM_METADATA_FRIENDLY_NAME:
            jTempString =
                JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                                           *((SYSTEMSTRING_Handle *)
                                             request_data->request_data_ptr.p_extended_content_data));

            jni_md_descriptor =
                (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);

            if (jni_md_descriptor != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ, jTempString);
                status = MDM_STATUS_OK;
            }
            break;

        /* For this property, engine will get the string from MDM and parse it
           to extract the frequency and the same is returned to EPG. */
        case API_MDM_METADATA_SIGNUP_CRID_INFO:
            status = SerializeCRIDInfo(env, jMetaDataObj,
                *((SYSTEMSTRING_Handle *)request_data->request_data_ptr.p_extended_content_data));
            break;
        case API_MDM_METADATA_CATALOGUE_ID:
            /* Just extracting the catalogueId from the structure. */
            jTempString =
                JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                                           request_data->request_data_ptr.p_catalogue_id->catalogue_id);

            jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);

            if (jni_md_descriptor != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ, jTempString);
                status = MDM_STATUS_OK;
            }
            break;

        case API_MDM_METADATA_CLASSIFICATION_ID:
        case API_MDM_METADATA_PDL_ASSET_ID:
        case API_MDM_METADATA_PDL_CATALOGUE_ID:
        case API_MDM_METADATA_PDL_GROUP_ID:
            prop_id = GetSysLocPropId(*((SYSTEMLOCATOR_Handle *)request_data->request_data_ptr.p_extended_content_data),
                FALSE);

            jTempString =
                GetJavaStringFromSysLocator(env,
                                            *((SYSTEMLOCATOR_Handle *)
                                              request_data->request_data_ptr.p_extended_content_data),
                                            prop_id);
            jni_md_descriptor =
                (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
            if (jni_md_descriptor != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ, jTempString);
                status = MDM_STATUS_OK;
            }
            RELEASE_TEMP_JAVA_STRING(env, jTempString);
            break;

        case API_MDM_METADATA_PROGRAM_ID:
            jTempString = GetJavaProgramIdStrFromSysLocator(env,
                *((SYSTEMLOCATOR_Handle *)request_data->request_data_ptr.p_extended_content_data));

            jni_md_descriptor =
                (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
            if (jni_md_descriptor != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ, jTempString);
                status = MDM_STATUS_OK;
            }
            RELEASE_TEMP_JAVA_STRING(env, jTempString);
            break;

        case API_MDM_METADATA_COPY_PROTECTION:
        case API_MDM_METADATA_CONTENT_USAGE:
        case API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
        case API_MDM_METADATA_OFFER_PRIORITY:
        case API_MDM_METADATA_CHANNEL_NUMBER:
        case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
        case API_MDM_METADATA_CONTENT_STATUS:
        case API_MDM_METADATA_REMINDER_STATUS:
        case API_MDM_METADATA_DOWNLOAD_STATUS:
        case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
        case API_MDM_METADATA_SERVICE_TYPE:
            jni_integer_metadata = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_integer_metadata != NULLVAL)
            {
                NAT_SET_INT(env, jni_integer_metadata, value,
                            *((ULONG *) (request_data->request_data_ptr.
                                         p_extended_content_data)));
                status = MDM_STATUS_OK;
            }
            break;

        case API_MDM_METADATA_PDL_CONTENT_TYPE:
            jni_integer_metadata = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_integer_metadata != NULLVAL)
            {
                NAT_SET_INT(env, jni_integer_metadata, value,
                            MapIPContentType(*((ULONG *) (request_data->request_data_ptr.
                                         p_extended_content_data))));
                status = MDM_STATUS_OK;
            }
            break;

        case API_MDM_METADATA_BOOKING_TYPE:
            status = SerializeBookingType(env, jMetaDataObj,
                request_data->request_data_ptr.p_booking_details);
            break;

        case API_MDM_METADATA_RECORD_STATUS:
            status = SerializeRecordStatus(env, jMetaDataObj,
                request_data->request_data_ptr.p_record_details);
            break;

        case API_MDM_METADATA_RECORD_SIZE:
        case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
            jni_long_metadata = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_long_metadata != NULLVAL)
            {
                NAT_SET_LONG_VAL(jTempLong,
                        xuint64_t_high((xuint64_t *)(request_data->request_data_ptr.p_extended_content_data)),
                        xuint64_t_low((xuint64_t *)(request_data->request_data_ptr.p_extended_content_data)));
                NAT_SET_LONG(env, jni_long_metadata, value, jTempLong);

                status = MDM_STATUS_OK;
            }
            break;

        /* In Java 8 Long object is instantiated. */
        case API_MDM_METADATA_SCORE:
        case API_MDM_METADATA_ORDERNUM:
        case API_MDM_METADATA_RECORDED_START_DATE_TIME:
        case API_MDM_METADATA_BOOKING_TIME:
        case API_MDM_METADATA_RECORDED_DURATION:
        case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
        case API_MDM_METADATA_OFFER_LASTBUY_DATETIME:
            jni_long_metadata = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_long_metadata != NULLVAL)
            {
                NAT_SET_LONG_LO(jTempLong,
                                *((ULONG *) (request_data->request_data_ptr.p_extended_content_data)));
                NAT_SET_LONG_HI(jTempLong, 0);
                NAT_SET_LONG(env, jni_long_metadata, value, jTempLong);
                status = MDM_STATUS_OK;
            }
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
#ifdef FEATURE_HEP_BILL_ON_VIEW
        case API_MDM_METADATA_IS_HEP_PURCHASED:
#endif
            jni_boolean_metadata =
                (NAT_BOOLEAN_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_boolean_metadata != NULLVAL)
            {
                NAT_SET_BOOLEAN(env, jni_boolean_metadata, value,
                                *((BOOLEAN *) (request_data->request_data_ptr.p_extended_content_data)));
                status = MDM_STATUS_OK;
            }
            break;

        case API_MDM_METADATA_DRM_FLAGS:
            status =
                SerializeContentDRMDetails(env, jMetaDataObj,
                                           request_data->request_data_ptr.p_content_drm_flags);
            break;

        case API_MDM_METADATA_OFFER_DRM_FLAGS:
            status =
                SerializeOfferDRMDetails(env, jMetaDataObj,
                                         request_data->request_data_ptr.p_offer_drm_flags);
            break;

        case API_MDM_METADATA_CONTENT_ID_EXPIRY:
        case API_MDM_METADATA_SERIES_ID_EXPIRY:
            jni_long_metadata =
                (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_long_metadata != NULLVAL)
            {
                NAT_SET_LONG_LO(jTempLong,
                                ((API_MDM_64BIT_UINT *)(request_data->request_data_ptr.p_extended_content_data))->lsb);
                NAT_SET_LONG_HI(jTempLong,
                                ((API_MDM_64BIT_UINT *)(request_data->request_data_ptr.p_extended_content_data))->msb);
                NAT_SET_LONG(env, jni_long_metadata, value, jTempLong);
                status = MDM_STATUS_OK;
            }
            break;

        case API_MDM_METADATA_BASE_OFFER:
            status =
                SerializeBaseOffer(env, jMetaDataObj, request_data->request_data_ptr.p_offer_list);
            break;

        case API_MDM_METADATA_OFFER_FECM:
            status =
                SerializeOfferFECMPayload(env, jMetaDataObj,
                                          (SYSTEMSTRING_Handle*)(request_data->request_data_ptr.p_extended_content_data));
            break;

        case API_MDM_METADATA_PURCHASE_INFO:
            status = SerializePurchasePackets(env, jMetaDataObj,
                request_data->request_data_ptr.p_purchase_info);
            break;
        case API_MDM_METADATA_BASE_CLASSIFICATION:
            status =
                SerializeBaseClassification(env, jMetaDataObj,
                                            request_data->request_data_ptr.p_classification_details);
            break;

        case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
            status =
                SerializeContentInstanceDelivery(env, jMetaDataObj,
                                                 request_data->request_data_ptr.p_content_instance);
            break;

        case API_MDM_METADATA_CLASSIFICATION_ID_MAP:
            status =
                SerializeClassificationIdMap(env, jMetaDataObj,
                                                request_data->request_data_ptr.p_cid_map);
            break;

        default:
            EPGE_ERROR_DBG(("SerializeMetadataObject: Unknown property type passed."));
            status = MDM_STATUS_NOT_OK;
            break;
        }
    }

    return status;
}

static STATUS SerializeNameMetadataObject(_in_ NatEnv *env, _in_ API_MDM_DATA *request_data,
    _in_ jint jDataType, _in_out_ jobject jDescriptorObj)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_integer_metadata = NULLVAL;
    NAT_LONG_OBJREF jni_long_metadata = NULLVAL;
    NAT_BOOLEAN_OBJREF jni_boolean_metadata = NULLVAL;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULLVAL;
    jstring jTempString = 0;
    jlong jTempLong = { 0 };
    jobject jMetaDataObj = 0;

    /* Deserialize the Descriptor Object. */
    jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
    if ((jni_md_descriptor != NULLVAL) &&
        (NAT_GET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ) != 0))
    {
        jMetaDataObj = NAT_GET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ);

        switch (jDataType)
        {
        case API_MDM_DATA_TYPE_STRING:
            jTempString = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                *((SYSTEMSTRING_Handle *)request_data->request_data_ptr.p_extended_content_data));

            jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
            if (jni_md_descriptor != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_md_descriptor, metadata, "Ljava/lang/Object;", jTempString);
                status = MDM_STATUS_OK;
            }
            break;

        case API_MDM_DATA_TYPE_INT:
            jni_integer_metadata = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_integer_metadata != NULLVAL)
            {
                NAT_SET_INT(env, jni_integer_metadata, value,
                    *((ULONG *)(request_data->request_data_ptr.p_extended_content_data)));
                status = MDM_STATUS_OK;
            }
            break;

        case API_MDM_DATA_TYPE_BOOL:
            jni_boolean_metadata =
                (NAT_BOOLEAN_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_boolean_metadata != NULLVAL)
            {
                NAT_SET_BOOLEAN(env, jni_boolean_metadata, value,
                    *((BOOLEAN *)(request_data->request_data_ptr.p_extended_content_data)));
                status = MDM_STATUS_OK;
            }
            break;

        case API_MDM_DATA_TYPE_INT_64:
            jni_long_metadata =
                (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_long_metadata != NULLVAL)
            {
                NAT_SET_LONG_LO(jTempLong,
                    ((API_MDM_64BIT_UINT *)(request_data->request_data_ptr.p_extended_content_data))->lsb);
                NAT_SET_LONG_HI(jTempLong,
                    ((API_MDM_64BIT_UINT *)(request_data->request_data_ptr.p_extended_content_data))->msb);
                NAT_SET_LONG(env, jni_long_metadata, value, jTempLong);
                status = MDM_STATUS_OK;
            }
            break;

        default:
            EPGE_ERROR_DBG(("SerializeNameMetadataObject: Unknown property data type passed."));
            status = MDM_STATUS_NOT_OK;
            break;
        }
    }

    return status;
}

static CONTENT_SOURCE_TYPE GetContentSource(_in_ API_MDM_CONTENT_SOURCE mdm_content_source)
{
    CONTENT_SOURCE_TYPE result_type = CONTENT_SOURCE_TYPE_UNDEF;

    switch (mdm_content_source)
    {
    case API_MDM_CONTENT_SOURCE_TYPE_LTV:
        result_type = CONTENT_SOURCE_TYPE_BROADCAST_EVENT;
        break;

    case API_MDM_CONTENT_SOURCE_TYPE_VOD:
        result_type = CONTENT_SOURCE_TYPE_VOD_ASSET;
        break;

    case API_MDM_CONTENT_SOURCE_TYPE_PDL:
        result_type = CONTENT_SOURCE_TYPE_PDL_ASSET;
        break;

    case API_MDM_CONTENT_SOURCE_TYPE_GROUP:
        result_type = CONTENT_SOURCE_TYPE_GROUP_ASSET;
        break;

    case API_MDM_CONTENT_SOURCE_TYPE_PVR:
        result_type = CONTENT_SOURCE_TYPE_RECORDED_EVENT;
        break;

    case API_MDM_CONTENT_SOURCE_TYPE_WIDGET:
    default:
        EPGE_ERROR_DBG(("GetContentSource: Unknown MDM result source type [%d] passed",
            mdm_content_source));
    }

    return result_type;
}

static LONG GetAspectRatio(_in_ API_MDM_ASPECT_RATIO mdm_aspect_ratio)
{
    LONG aspect_ratio = TV_4_3;

    switch (mdm_aspect_ratio)
    {
    case API_MDM_ASPECT_RATIO_4_3:
        aspect_ratio = TV_4_3;
        break;

    case API_MDM_ASPECT_RATIO_16_9:
        aspect_ratio = TV_16_9;
        break;

    default:
        EPGE_ERROR_DBG(("GetAspectRatio: Unknown MDM aspect ratio [%d] passed",
            mdm_aspect_ratio));
    }

    return aspect_ratio;
}

static LONG GetVideoFormat(_in_ API_MDM_CONTENT_VIDEO_FORMAT mdm_video_format)
{
    LONG video_format = VIDEO_FORMAT_INVALID;

    switch (mdm_video_format)
    {
    case API_MDM_CONTENT_VIDEO_FORMAT_SD:
        video_format = VIDEO_FORMAT_SD;
        break;

    case API_MDM_CONTENT_VIDEO_FORMAT_HD:
        video_format = VIDEO_FORMAT_HD;
        break;

    case API_MDM_CONTENT_VIDEO_FORMAT_3D:
        video_format = VIDEO_FORMAT_3D;
        break;

    case API_MDM_CONTENT_VIDEO_FORMAT_UHD_4K:
        video_format = VIDEO_FORMAT_UHD_4K;
        break;

    /* As of now from middleware we are providing the different HDR format as HDR10, HDR10+ and HLG.
     * DBS have a requirement to display HDR icon for all these formats. So we give HDR to EPG.
     * If any requirement in future to display seperate icons then add those types in EPG also.
     */
    case API_MDM_CONTENT_VIDEO_FORMAT_UHD_HDR10:
    case API_MDM_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS:
    case API_MDM_CONTENT_VIDEO_FORMAT_UHD_HLG:
        video_format = VIDEO_FORMAT_UHD_HDR;
        break;

    default:
        EPGE_ERROR_DBG(("GetVideoFormat: Unknown MDM video format [%x] passed",
            mdm_video_format));
    }

    return video_format;
}

static STATUS SerializeBaseContent(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_BASE_CONTENT_DATA *base_content_data)
{
    STATUS status = MDM_STATUS_NOT_OK;
    JNI_BASE_CONTENT_REF jni_base_content = NULLVAL;
    jstring jChannel = 0;
    jstring jProdLoc = 0;
    jstring jTitle = 0;
    jbyteArray jTempByteArray = 0;
    jstring jContentIdentifier = 0;

    /* Production Location. */
    jProdLoc = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        base_content_data->production_location);
    SET_PERSISTENT_FLAG(env, jProdLoc);

    /* Title. */
    jTitle = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        base_content_data->title);
    SET_PERSISTENT_FLAG(env, jTitle);

    /* Channel */
    EPGE_DBG(("SerializeBaseContent: channel_identifier: [%s]",
        base_content_data->channel_identifier));
    jChannel = GetJavaChannelStrFromCU(env, base_content_data->channel_identifier);
    SET_PERSISTENT_FLAG(env, jChannel);

    /* ContentIdentifier */
    EPGE_DBG(("SerializeBaseContent: content_identifier: [%s]",
        base_content_data->content_identifier));
    jContentIdentifier = JavaStringFromCByteArray(env, base_content_data->content_identifier);
    SET_PERSISTENT_FLAG(env, jContentIdentifier);

    /* User Nibble. */
    jTempByteArray = JavaByteArrayFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        base_content_data->user_nibbles);
    SET_PERSISTENT_FLAG(env, jTempByteArray);

    jni_base_content = (JNI_BASE_CONTENT_REF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_base_content != NULLVAL)
    {
        NAT_SET_OBJECT(env, jni_base_content, productionLocation, NAT_SIG_JSTRING, jProdLoc);
        NAT_SET_OBJECT(env, jni_base_content, contentTitle, NAT_SIG_JSTRING, jTitle);
        NAT_SET_OBJECT(env, jni_base_content, serviceId, NAT_SIG_JSTRING, jChannel);
        NAT_SET_OBJECT(env, jni_base_content, contentIdentifier, NAT_SIG_JSTRING, jContentIdentifier);

        NAT_SET_OBJECT(env, jni_base_content, userNibble, NAT_SIG_JBYTE_ARR, jTempByteArray);

        NAT_SET_LONG_FROM_CINT(env, jni_base_content, contentDuration,
            (jint)base_content_data->duration);

        NAT_SET_LONG_FROM_CINT(env, jni_base_content, startTime,
            (jint)base_content_data->broadcast_date_time);

        NAT_SET_LONG_FROM_CINT(env, jni_base_content, endAvailibility,
            (jint)base_content_data->end_availability);

        NAT_SET_INT(env, jni_base_content, baseContentType,
            base_content_data->content_type);

        NAT_SET_INT(env, jni_base_content, sourceType,
            GetContentSource(base_content_data->content_source));

        /* MDM provides parental rating as a structure. At present there is no requirement
           of providing the complete structure to application. Hence only the
           interger value is extracted and returned to application. */
        NAT_SET_INT(env, jni_base_content, parentalRating,
            base_content_data->parental_rating_info.parental_rating);
        NAT_SET_INT(env, jni_base_content, starRating, base_content_data->star_rating);
        NAT_SET_INT(env, jni_base_content, audioType, base_content_data->audio_type);
        NAT_SET_INT(env, jni_base_content, aspectRatio,
            GetAspectRatio(base_content_data->aspect_ratio));
        NAT_SET_INT(env, jni_base_content, videoFormat,
            GetVideoFormat(base_content_data->video_format));
        NAT_SET_INT(env, jni_base_content, productionYear, base_content_data->production_year);
        NAT_SET_INT(env, jni_base_content, eventId, base_content_data->event_id);
        NAT_SET_BOOLEAN(env, jni_base_content, catchup, base_content_data->is_catchup);
        NAT_SET_BOOLEAN(env, jni_base_content, adult, base_content_data->is_adult_content);
        EPGE_DBG(("SerializeBaseContent: base_content_data->production_location: [%x]",
            base_content_data->production_location));
        EPGE_DBG(("SerializeBaseContent: base_content_data->title: [%x]",
            base_content_data->title));
        EPGE_DBG(("SerializeBaseContent: base_content_data->channel: [%x]",
            base_content_data->channel));
        EPGE_DBG(("SerializeBaseContent: base_content_data->user_nibbles: [%x]",
            base_content_data->user_nibbles));
        EPGE_DBG(("SerializeBaseContent: base_content_data->duration: [%x]",
            base_content_data->duration));
        EPGE_DBG(("SerializeBaseContent: base_content_data->broadcast_date_time: [%x]",
            base_content_data->broadcast_date_time));
        EPGE_DBG(("SerializeBaseContent: base_content_data->end_availability: [%x]",
            base_content_data->end_availability));
        EPGE_DBG(("SerializeBaseContent: base_content_data->content_type: [%x]",
            base_content_data->content_type));
        EPGE_DBG(("SerializeBaseContent: base_content_data->content_source: [%x]",
            base_content_data->content_source));
        EPGE_DBG(("SerializeBaseContent: base_content_data->parental_rating_info.parental_rating: [%x]",
            base_content_data->parental_rating_info.parental_rating));
        EPGE_DBG(("SerializeBaseContent: base_content_data->star_rating: [%x]",
            base_content_data->star_rating));
        EPGE_DBG(("SerializeBaseContent: base_content_data->audio_type: [%x]",
            base_content_data->audio_type));
        EPGE_DBG(("SerializeBaseContent: base_content_data->aspect_ratio: [%x]",
            base_content_data->aspect_ratio));
        EPGE_DBG(("SerializeBaseContent: base_content_data->video_format: [%x]",
            base_content_data->video_format));
        EPGE_DBG(("SerializeBaseContent: base_content_data->production_year: [%x]",
            base_content_data->production_year));
        EPGE_DBG(("SerializeBaseContent: base_content_data->event_id: [%x]",
            base_content_data->event_id));
        EPGE_DBG(("SerializeBaseContent: base_content_data->is_catchup: [%x]",
            base_content_data->is_catchup));
        EPGE_DBG(("SerializeBaseContent: base_content_data->is_adult_content: [%x]",
            base_content_data->is_adult_content));

        NAT_SET_LONG_FROM_CINT(env, jni_base_content, selfHandle,
            (jint)base_content_data->self_handle);

        SerializeGroupInfo(env, NAT_GET_OBJECT(env, jni_base_content, groupInfo,
                                               "Lcom/nds/epg/metadata/GroupInfo;"),
                           base_content_data);

        status = MDM_STATUS_OK;
    }
    CLEAR_PERSISTENT_FLAG(env, jProdLoc);
    CLEAR_PERSISTENT_FLAG(env, jTitle);
    CLEAR_PERSISTENT_FLAG(env, jChannel);
    CLEAR_PERSISTENT_FLAG(env, jContentIdentifier);
    CLEAR_PERSISTENT_FLAG(env, jTempByteArray);

    return status;
}

static STATUS SerializeGroupInfo(_in_ NatEnv *env, _in_out_ jobject jGroupInfoObj,
    _in_ API_MDM_BASE_CONTENT_DATA *base_content_data)
{
    STATUS status = MDM_STATUS_NOT_OK;
    jstring jParentGroupIdentifier = 0;
    jstring jEpisodeTitle = 0;
    JNI_GROUP_INFO_REF jni_group_info = NULLVAL;

    if (jGroupInfoObj == 0)
    {
        EPGE_ERROR_DBG(("SerializeGroupInfo: Null Parameter passed."));
        return status;
    }

    /* Episode Title. */
    jEpisodeTitle = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        base_content_data->episode_title);
    SET_PERSISTENT_FLAG(env, jEpisodeTitle);

    /* ContentIdentifier */
    EPGE_DBG(("SerializeGroupInfo: parent_group_identifier: [%s]",
        base_content_data->parent_group_identifier));
    jParentGroupIdentifier = JavaStringFromCByteArray(env, base_content_data->parent_group_identifier);

    jni_group_info = (JNI_GROUP_INFO_REF)NAT_GET_OBJREF(env, jGroupInfoObj);
    if (jni_group_info != NULLVAL)
    {
        NAT_SET_OBJECT(env, jni_group_info, episodeTitle, NAT_SIG_JSTRING, jEpisodeTitle);
        NAT_SET_LONG_FROM_CINT(env, jni_group_info, seriesId, (jint)base_content_data->series_id);
        NAT_SET_LONG_FROM_CINT(env, jni_group_info, seasonNumber, (jint)base_content_data->season_number);
        NAT_SET_LONG_FROM_CINT(env, jni_group_info, episodeNumber, (jint)base_content_data->episode_number);
        NAT_SET_LONG_FROM_CINT(env, jni_group_info, numOfMembers, (jint)base_content_data->num_of_members);
        NAT_SET_INT(env, jni_group_info, groupType, base_content_data->group_type);
        NAT_SET_OBJECT(env, jni_group_info, contentIdentifier, NAT_SIG_JSTRING, jParentGroupIdentifier);

        status = MDM_STATUS_OK;
    }
    CLEAR_PERSISTENT_FLAG(env, jEpisodeTitle);

    return status;
}

static STATUS SerializeContentDRMDetails(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_CONTENT_DRM_FLAGS *drm_flags)
{
    STATUS status = MDM_STATUS_NOT_OK;
    jstring jCurrencySymbol = 0;
    JNI_CONTENT_DRM_DETAILS_REF jni_content_drm_details = NULLVAL;
    JNI_DRM_DETAILS_REF jni_drm_details = NULLVAL;
    jobject jDRMDetails = 0;
    jlong jPrice = { 0 };

    /* Currency Symbol. */
    jCurrencySymbol = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        drm_flags->currency_symbol);

    jni_content_drm_details = (JNI_CONTENT_DRM_DETAILS_REF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_content_drm_details != NULLVAL)
    {
        jDRMDetails = NAT_GET_OBJECT(env, jni_content_drm_details, drmDetails,
                                        "Lcom/nds/epg/metadata/DRMDetails;");
        if (jDRMDetails != 0)
        {
            jni_drm_details = (JNI_DRM_DETAILS_REF)NAT_GET_OBJREF(env, jDRMDetails);
            if (jni_drm_details != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_drm_details, currencySymbol, NAT_SIG_JSTRING, jCurrencySymbol);

                NAT_SET_LONG_LO(jPrice, (jint)xuint64_t_low(&drm_flags->price));
                NAT_SET_LONG_HI(jPrice, (jint)xuint64_t_high(&drm_flags->price));
                NAT_SET_LONG(env, jni_drm_details, price, jPrice);

                NAT_SET_LONG_FROM_CINT(env, jni_drm_details, rentalDuration, (jint)drm_flags->rental_duration);

                NAT_SET_BOOLEAN(env, jni_drm_details, isIPPV, drm_flags->is_ippv);
                NAT_SET_BOOLEAN(env, jni_drm_details, isOPPV, drm_flags->is_oppv);
                NAT_SET_BOOLEAN(env, jni_drm_details, isSubscription, drm_flags->is_subscription);
                NAT_SET_BOOLEAN(env, jni_drm_details, isFree, drm_flags->is_drmFree);
                NAT_SET_BOOLEAN(env, jni_drm_details, isISU, drm_flags->isISU);

                NAT_SET_LONG_FROM_CINT(env, jni_drm_details, selfHandle, (jint)drm_flags->self_handle);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("SerializeContentDRMDetails: DRMDetail object is null."));
        }

        NAT_SET_LONG_FROM_CINT(env, jni_content_drm_details, offerEndDateTime,
            (jint)drm_flags->last_offer_enddatetime);

        status = MDM_STATUS_OK;
    }

    return status;
}

static STATUS SerializeOfferDRMDetails(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_OFFER_DRM_FLAGS *drm_flags)
{
    STATUS status = MDM_STATUS_NOT_OK;
    jstring jCurrencySymbol = 0;
    JNI_OFFER_DRM_DETAILS_REF jni_offer_drm_details = NULLVAL;
    JNI_DRM_DETAILS_REF jni_drm_details = NULLVAL;
    jobject jDRMDetails = 0;
    jlong jPrice = { 0 };

    /* Currency Symbol. */
    jCurrencySymbol = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        drm_flags->currency_symbol);

    jni_offer_drm_details = (JNI_OFFER_DRM_DETAILS_REF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_offer_drm_details != NULLVAL)
    {
        jDRMDetails = NAT_GET_OBJECT(env, jni_offer_drm_details, drmDetails,
                                        "Lcom/nds/epg/metadata/DRMDetails;");
        if (jDRMDetails != 0)
        {
            jni_drm_details = (JNI_DRM_DETAILS_REF)NAT_GET_OBJREF(env, jDRMDetails);
            if (jni_drm_details != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_drm_details, currencySymbol, NAT_SIG_JSTRING, jCurrencySymbol);

                NAT_SET_LONG_LO(jPrice, (jint)xuint64_t_low(&drm_flags->price));
                NAT_SET_LONG_HI(jPrice, (jint)xuint64_t_high(&drm_flags->price));
                NAT_SET_LONG(env, jni_drm_details, price, jPrice);

                NAT_SET_LONG_FROM_CINT(env, jni_drm_details, rentalDuration, (jint)drm_flags->rental_duration);

                NAT_SET_BOOLEAN(env, jni_drm_details, isIPPV, drm_flags->is_ippv);
                NAT_SET_BOOLEAN(env, jni_drm_details, isOPPV, drm_flags->is_oppv);
                NAT_SET_BOOLEAN(env, jni_drm_details, isSubscription, drm_flags->is_subscription);
                NAT_SET_BOOLEAN(env, jni_drm_details, isFree, drm_flags->is_drmFree);
                NAT_SET_BOOLEAN(env, jni_drm_details, isISU, drm_flags->isISU);

                NAT_SET_LONG_FROM_CINT(env, jni_drm_details, selfHandle, (jint)drm_flags->self_handle);
            }

            NAT_SET_INT(env, jni_offer_drm_details, hasFECM, drm_flags->has_fecm);
            NAT_SET_INT(env, jni_offer_drm_details, isBundle, drm_flags->is_bundle);
        }
        else
        {
            EPGE_ERROR_DBG(("SerializeOfferDRMDetails: DRMDetail object is null."));
        }

        status = MDM_STATUS_OK;
    }

    return status;
}

static STATUS SerializeBaseOffer(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_BASE_OFFER *base_offer)
{
    STATUS status = MDM_STATUS_NOT_OK;
    jstring jOfferDesc = 0;
    JNI_BASE_OFFER_REF jni_base_offer = NULLVAL;

    /* Currency Symbol. */
    jOfferDesc = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        base_offer->offer_description);

    jni_base_offer = (JNI_BASE_OFFER_REF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_base_offer != NULLVAL)
    {
        NAT_SET_OBJECT(env, jni_base_offer, offerDescription, NAT_SIG_JSTRING, jOfferDesc);

        NAT_SET_LONG_FROM_CINT(env, jni_base_offer, offerId, (jint)base_offer->offer_id);

        NAT_SET_LONG_FROM_CINT(env, jni_base_offer, startTime, (jint)base_offer->start_date_time);

        NAT_SET_LONG_FROM_CINT(env, jni_base_offer, expiryTime, (jint)base_offer->expiry_date_time);

        NAT_SET_LONG_FROM_CINT(env, jni_base_offer, plannerRetention, (jint)base_offer->planner_retention);

        NAT_SET_LONG_FROM_CINT(env, jni_base_offer, selfHandle, (jint)base_offer->self_handle);

        status = MDM_STATUS_OK;
    }

    return status;
}

static STATUS SerializeOfferFECMPayload(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ SYSTEMSTRING_Handle *offer_fecm_payload)
{
    STATUS status = MDM_STATUS_NOT_OK;
    jbyteArray jFECMPayload = 0;
    JNI_FECM_REF jni_fecm = NULLVAL;

    if (offer_fecm_payload != NULLVAL)
    {
        /* Currency Symbol. */
        jFECMPayload = JavaByteArrayFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
            *offer_fecm_payload);

        jni_fecm = (JNI_FECM_REF)NAT_GET_OBJREF(env, jMetadataObj);
        if (jni_fecm != NULLVAL)
        {
            NAT_SET_OBJECT(env, jni_fecm, fecmPayload, NAT_SIG_JBYTE_ARR, jFECMPayload);
            status = MDM_STATUS_OK;
        }
    }

    return status;
}

static STATUS SerializeBaseClassification(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_BASE_CLASSIFICATION *base_classification)
{
    STATUS status = MDM_STATUS_NOT_OK;
    jstring jClassificationKey = 0;
    jstring jClassificationName = 0;
    jstring jClassificationShortName = 0;
    jstring jRecAttributes = 0;
    JNI_CLASSIFICATION_REF jni_base_classification = NULLVAL;

    /* Classification Name. */
    jClassificationName = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        base_classification->classification_name);
    SET_PERSISTENT_FLAG(env, jClassificationName);

    /* Short Name. */
    jClassificationShortName = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        base_classification->short_name);
    SET_PERSISTENT_FLAG(env, jClassificationShortName);

    /* Classification Key. */
    jClassificationKey = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        base_classification->classification_key);
    SET_PERSISTENT_FLAG(env, jClassificationKey);

    /* Classification Rec Attributes. */
    jRecAttributes = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        base_classification->recommend_attributes);
    SET_PERSISTENT_FLAG(env, jRecAttributes);

    jni_base_classification = (JNI_CLASSIFICATION_REF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_base_classification != NULLVAL)
    {
        NAT_SET_OBJECT(env, jni_base_classification, classificationName, NAT_SIG_JSTRING, jClassificationName);
        NAT_SET_OBJECT(env, jni_base_classification, shortClassificationName, NAT_SIG_JSTRING, jClassificationShortName);
        NAT_SET_OBJECT(env, jni_base_classification, classificationKey, NAT_SIG_JSTRING, jClassificationKey);
        NAT_SET_OBJECT(env, jni_base_classification, recAttributes, NAT_SIG_JSTRING, jRecAttributes);

        NAT_SET_INT(env, jni_base_classification, classificationType,
                    (jint)base_classification->classification_type);

        /* MDM provides parental rating as a structure. At present there is no requirement
           of providing the complete structure to application. Hence only the
           interger value is extracted and returned to application. */
        NAT_SET_INT(env, jni_base_classification, parentalRating,
                        (jint)base_classification->parental_rating_info.parental_rating);

        NAT_SET_BOOLEAN(env, jni_base_classification, isAdult, base_classification->is_adult);
        NAT_SET_BOOLEAN(env, jni_base_classification, isHidden, base_classification->hidden);
        NAT_SET_BOOLEAN(env, jni_base_classification, isDefault,
                        base_classification->default_peer_classification);

        NAT_SET_LONG_FROM_CINT(env, jni_base_classification, selfHandle,
            (jint)base_classification->self_handle);

        status = MDM_STATUS_OK;
    }
    CLEAR_PERSISTENT_FLAG(env, jClassificationKey);
    CLEAR_PERSISTENT_FLAG(env, jClassificationName);
    CLEAR_PERSISTENT_FLAG(env, jClassificationShortName);
    CLEAR_PERSISTENT_FLAG(env, jRecAttributes);

    return status;
}

static STATUS SerializeContentInstanceDelivery(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_CONTENT_INSTANCE_DELIVERY *content_delivery)
{
    STATUS status = MDM_STATUS_NOT_OK;
    JNI_CONTENT_DELIVERY_REF jni_content_delivery = NULLVAL;
    jstring jContentIdentifier = 0;
    jstring jUri = 0;
    jstring jPhysicalContentId = 0;
    jstring jKeyFileUrl = 0;
    jlong   jFileSize = {0};

    /* URI. */
    jUri = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        content_delivery->uri);
    SET_PERSISTENT_FLAG(env, jUri);

    /* Physical Content Id. */
    jPhysicalContentId = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        content_delivery->physical_content_id);
    SET_PERSISTENT_FLAG(env, jPhysicalContentId);

    /* Key File URL. */
    jKeyFileUrl = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        content_delivery->keyfileurl);
    SET_PERSISTENT_FLAG(env, jKeyFileUrl);

    /* ContentIdentifier */
    EPGE_DBG(("SerializeContentInstanceDelivery: instance_identifier: [%s]",
        content_delivery->instance_identifier));
    jContentIdentifier = JavaStringFromCByteArray(env, content_delivery->instance_identifier);

    jni_content_delivery = (JNI_CONTENT_DELIVERY_REF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_content_delivery != NULLVAL)
    {
        NAT_SET_OBJECT(env, jni_content_delivery, uri, NAT_SIG_JSTRING, jUri);
        NAT_SET_OBJECT(env, jni_content_delivery, physicalContentId, NAT_SIG_JSTRING, jPhysicalContentId);
        NAT_SET_OBJECT(env, jni_content_delivery, keyFileUrl, NAT_SIG_JSTRING, jKeyFileUrl);
        NAT_SET_OBJECT(env, jni_content_delivery, contentIdentifier, NAT_SIG_JSTRING, jContentIdentifier);

        NAT_SET_INT(env, jni_content_delivery, deliveryType,
            (jint)content_delivery->deliverytype);

        NAT_SET_LONG_FROM_CINT(env, jni_content_delivery, selfHandle,
            (jint)content_delivery->self_handle);

        NAT_SET_LONG_LO(jFileSize, (jint)xuint64_t_low(&content_delivery->file_size));
        NAT_SET_LONG_HI(jFileSize, (jint)xuint64_t_high(&content_delivery->file_size));
        NAT_SET_LONG(env, jni_content_delivery, fileSize, jFileSize);

        status = MDM_STATUS_OK;
    }
    else
    {
        status = MDM_STATUS_NOT_OK;
    }
    CLEAR_PERSISTENT_FLAG(env, jUri);
    CLEAR_PERSISTENT_FLAG(env, jPhysicalContentId);
    CLEAR_PERSISTENT_FLAG(env, jKeyFileUrl);

    return status;
}

static STATUS SerializeClassificationIdMap(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_CLASSIFICATION_ID_MAP *cid_map)
{
    STATUS status = MDM_STATUS_NOT_OK;
    JNI_CLASSIFICATION_ID_MAP_REF jni_cid_map = NULLVAL;
    jstring jClassificationKey = 0;

    jClassificationKey = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
        cid_map->classification_key);
    SET_PERSISTENT_FLAG(env, jClassificationKey);
    jni_cid_map = (JNI_CONTENT_DELIVERY_REF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_cid_map != NULLVAL)
    {
        NAT_SET_OBJECT(env, jni_cid_map, clasificationKey, NAT_SIG_JSTRING, jClassificationKey);
        NAT_SET_LONG_FROM_CINT(env, jni_cid_map, selfHandle,
            (jint)cid_map->self_handle);
        status = MDM_STATUS_OK;
    }

    CLEAR_PERSISTENT_FLAG(env, jClassificationKey);

    return status;
}

static STATUS SerializeCRIDInfo(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ SYSTEMSTRING_Handle crid_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_integer = NULLVAL;
    UBYTE crid[XPUSH_CRID_BUF_SIZE] = {0};
    MANUAL_RECORD_FREQUENCY frequency = MANUAL_RECORD_FREQUENCY_ONCE;

    status = ENGAPICmcUtilGetCByteArrayFromSystemString(crid_info, crid,
        XPUSH_CRID_BUF_SIZE);
    if (status == OK)
    {
        XTVMANREC_GetManualRecordFrequency(crid, (XULONG *)&frequency);
    }

    jni_integer = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_integer != NULLVAL)
    {
        NAT_SET_INT(env, jni_integer, value, frequency);
        status = MDM_STATUS_OK;
    }
    else
    {
        status = MDM_STATUS_NOT_OK;
    }

    return status;
}

static STATUS SerializePurchasePackets(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_PURCHASE_INFO_DETAILS *purchase_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    JNI_FECM_REF jni_fecm_data = NULLVAL;
    jbyteArray jFECMPayload = 0;
    UBYTE empty_purchase_packets[2] = {0};

    if (purchase_info->is_purchase_packet_valid == TRUE)
    {
        /* Read the purchase packets and create java byte array. */
        jFECMPayload = JavaByteArrayFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
            purchase_info->purchase_packet);
    }
    else
    {
        /* Create an empty java byte array. */
        jFECMPayload = JavaByteArrayFromCByteArray(env, empty_purchase_packets);
    }

    jni_fecm_data = (JNI_FECM_REF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_fecm_data != NULLVAL)
    {
        NAT_SET_OBJECT(env, jni_fecm_data, fecmPayload, NAT_SIG_JBYTE_ARR, jFECMPayload);
        status = MDM_STATUS_OK;
    }
    else
    {
        status = MDM_STATUS_NOT_OK;
    }

    return status;
}

static STATUS SerializeBookingType(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_BOOKING_DETAILS *booking_details)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_integer = NULLVAL;
    ULONG booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    booking_type = (ULONG)MapBookingInfoBookingType(booking_details);

    jni_integer = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_integer != NULLVAL)
    {
        NAT_SET_INT(env, jni_integer, value, booking_type);
        status = MDM_STATUS_OK;
    }
    else
    {
        status = MDM_STATUS_NOT_OK;
    }

    return status;
}

static STATUS SerializeRecordStatus(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ API_MDM_RECORD_DETAILS *record_details)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_integer = NULLVAL;
    XTV_EVENT_RECORD_STATUS record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;

    record_status = MapRecordDetailsRecordStatus(record_details);

    jni_integer = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_integer != NULLVAL)
    {
        NAT_SET_INT(env, jni_integer, value, record_status);
        status = MDM_STATUS_OK;
    }
    else
    {
        status = MDM_STATUS_NOT_OK;
    }

    return status;
}

static STATUS DeSerializeSystemLocFilterParams(_in_ NatEnv *env, _in_ ULONG property_id,
    _in_ jstring jFilterData, _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = MDM_STATUS_NOT_OK;
    USHORT onid = 0;
    USHORT tsid = 0;
    USHORT svcid = 0;
    USHORT evtid = 0;
    SYSTEMLOCATOR_Handle *sys_loc_handle = SYSTEMLOCATOR_NULL_HANDLE;
    UBYTE prop_str[API_MDM_MAX_STRING_LEN + PREFIX_AND_TER_LEN] = {0,};

    JavaStringToUTF8ByteArray(env, jFilterData, prop_str, API_MDM_MAX_STRING_LEN);
    EPGE_DBG(("DeSerializeSystemLocFilterParams: prop_str: [%s]", prop_str));

    /* Allocate memory for system locator. */
    sys_loc_handle = (SYSTEMLOCATOR_Handle *)APIMalloc(sizeof(SYSTEMLOCATOR_Handle));
    if (sys_loc_handle != NULL)
    {
        memset(sys_loc_handle, 0, (sizeof(SYSTEMLOCATOR_Handle)));
        if (strstr((char *)prop_str, "dvb") != NULL)
        {
            /*contentId format is dvb://onid.tsid.svcid.evtid i.e. Broadcast content. */
            if (ENGAPIAppBaseGetDvbQuadrupletFromString(prop_str, &onid, &tsid, &svcid, &evtid) != OK)
            {
                EPGE_ERROR_DBG(("DeSerializeSystemLocFilterParams: ENGAPIAppBaseGetDvbQuadrupletFromString failed"));
            }
            else if (ENGAPICmcUtilCreateSysLocHdlFromDvbQuadruplet(SYSTEMLOCATOR_PROTOCOL_DVB,
                onid, tsid, svcid, evtid, sys_loc_handle) != OK)
            {
                EPGE_ERROR_DBG(("DeSerializeSystemLocFilterParams: CreateSysLocHdlFromDvbTriplet failed"));
            }
            else
            {
                status = MDM_STATUS_OK;
            }
        }
        else
        {
            /* Not a DVB content, hence set the string property directly. */
            if (ENGAPICmcUtilCreateSysLocFromStr(SYSTEMLOCATOR_PROPID_S_URI, prop_str,
                SYSTEMLOCATOR_TYPE_URI_RESOURCE, SYSTEMLOCATOR_PROTOCOL_URI, sys_loc_handle) == OK)
            {
                status = MDM_STATUS_OK;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DeSerializeSystemLocFilterParams: Malloc failed!!!!!"));
        status = MDM_STATUS_MEMORY_UNAVAILABLE;
    }

    if (status == MDM_STATUS_OK)
    {
        filter_param->config_info.p_config_value = (void *)sys_loc_handle;
        EPGE_DBG(("DeSerializeSystemLocFilterParams: sys_loc_handle: [%x]",
            *sys_loc_handle));
    }
    else
    {
        APIFree(sys_loc_handle);
        sys_loc_handle = NULL;
    }

    EPGE_DBG(("DeSerializeSystemLocFilterParams: return status: [%d]", status));
    return status;
}

static jstring GetJavaProgramIdStrFromSysLocator(_in_ NatEnv *env,
    _in_ const SYSTEMLOCATOR_Handle sys_locator)
{
    DVB_EVENT_REF event_ref= {0};
    UBYTE program_id[API_MDM_MAX_STRING_LEN] = {0,};
    jstring jTempString = 0;

    if (ENGAPICmcUtilGetDVBQuadrupletFromSysLocator(sys_locator, &event_ref) == OK)
    {
        EPGE_DBG(("GetJavaProgramIdStrFromSysLocator: tsId = %d onId = %d, sId = %d, evId = %d",
            event_ref.original_network_id, event_ref.transport_stream_id, event_ref.service_id,
            event_ref.event_id));
        sprintf((char *)program_id, (const char *)"dvb://%04x.%04x.%04x.%04x",
            (unsigned int)event_ref.original_network_id, (unsigned int)event_ref.transport_stream_id,
            (unsigned int)event_ref.service_id, (unsigned int)event_ref.event_id);

        /* Create the java string. */
        CREATE_TEMP_UTF8_JAVA_STRING(env, jTempString, program_id);
    }
    else
    {
        EPGE_ERROR_DBG(("GetJavaProgramIdStrFromSysLocator: ENGAPICmcUtilGetDVBQuadrupletFromSysLocator()"
            " failed."));
    }

    return jTempString;
}

static jstring GetJavaChannelStrFromCU(_in_ NatEnv *env,
    _in_ UBYTE* channel_identifier)
{
    LOCATOR locator = {0};
    SERVICE_REF serv_ref = {0};
    UBYTE service_uri[EPGE_MAX_LOCATOR_URI_LENGTH + PREFIX_AND_TER_LEN] = {0};
    jstring jSrvURI = 0;

    if (OK == APPBASE_GetLocatorFromCU(channel_identifier, &locator))
    {
        if (OK == APPBASE_GetServiceReferenceFromLocator(&locator, &serv_ref))
        {
            if (OK == ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet(&serv_ref, service_uri))
            {
                EPGE_DBG(("GetJavaChannelStrFromCU() <service_uri = [%s]>", service_uri));
                jSrvURI = JavaStringFromCByteArray(env, service_uri);
            }
            else
            {
                EPGE_ERROR_DBG(("GetJavaChannelStrFromCU: ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet() failed"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("GetJavaChannelStrFromCU: APPBASE_GetServiceReferenceFromLocator() failed"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GetJavaChannelStrFromCU: APPBASE_GetLocatorFromCU()"
            " failed."));
    }

    return jSrvURI;
}

static jstring GetJavaStringFromSysLocator(_in_ NatEnv *env,
    _in_ SYSTEMLOCATOR_Handle data, _in_ ULONG prop_id)
{
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;
    UBYTE prop_string[API_MDM_MAX_STRING_LEN] = {0,};
    jstring jTempString = 0;

    if ((data == SYSTEMLOCATOR_NULL_HANDLE) || (data == SYSTEMLOCATOR_ILLEGAL_HANDLE))
    {
        EPGE_ERROR_DBG(("GetJavaStringFromSysLocator: Invalid parameters passed."));
        return jTempString;
    }

    sys_status = SYSTEMLOCATOR_GetStringProperty(data, prop_id, API_MDM_MAX_STRING_LEN,
        prop_string);

    if (sys_status == SYSTEMLOCATOR_STATUS_OK)
    {
        EPGE_DBG(("GetJavaStringFromSysLocator: prop_string: [%s]", prop_string));
        /* Create the java string and return to the caller. */
        CREATE_TEMP_UTF8_JAVA_STRING(env, jTempString, prop_string);
    }
    else
    {
        EPGE_ERROR_DBG(("GetJavaStringFromSysLocator: SYSTEMLOCATOR_GetStringProperty() failed"
            " sys_status: [%x]", sys_status));
    }

    return jTempString;
}

static EVENT_CONTENT_TYPE MapIPContentType(_in_ ULONG mdm_content_type)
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

    EPGE_DBG(("MapIPContentType: mdm_content_type: [%x] content_type: [%x]",
        mdm_content_type, content_type));
    return content_type;
}

static XTV_BOOKING_TYPE MapBookingInfoBookingType(_in_ API_MDM_BOOKING_DETAILS *booking_details)
{
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    switch (booking_details->base_type)
    {
        case API_MDM_BASE_TYPE_TIMER:
            if ((booking_details->booking_type == API_MDM_BOOKING_TYPE_RECORD) &&
                ((booking_details->booking_source == API_MDM_BOOKING_SOURCE_USER) ||
                (booking_details->booking_source == API_MDM_BOOKING_SOURCE_TIME_BASED_SIGNUP)))
            {
                booking_type = XTV_BOOKING_TYPE_MANUAL_RECORD;
            }
            break;

        case API_MDM_BASE_TYPE_DOWNLOAD:
            if (booking_details->booking_type == API_MDM_BOOKING_TYPE_DOWNLOAD)
            {
                if (booking_details->booking_source == API_MDM_BOOKING_SOURCE_USER)
                {
                    booking_type = XTV_BOOKING_TYPE_CONTENT_DOWNLOAD;
                }
                else if (booking_details->booking_source == API_MDM_BOOKING_SOURCE_REMOTE)
                {
                    booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD;
                }
            }
            break;

        case API_MDM_BASE_TYPE_EPG:
            if (booking_details->booking_type == API_MDM_BOOKING_TYPE_RECORD)
            {
                if (booking_details->booking_source == API_MDM_BOOKING_SOURCE_USER)
                {
                    booking_type = XTV_BOOKING_TYPE_SCHEDULE_RECORD;
                }
                else if (booking_details->booking_source == API_MDM_BOOKING_SOURCE_REMOTE)
                {
                    booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD;
                }
                else if (booking_details->booking_source == API_MDM_BOOKING_SOURCE_SERIES_SIGNUP)
                {
                    booking_type = XTV_BOOKING_TYPE_SERIES;
                }
                else if (booking_details->booking_source == API_MDM_BOOKING_SOURCE_PUSH_SIGNUP)
                {
                    booking_type = XTV_BOOKING_TYPE_XPUSH;
                }
            }
            else if (booking_details->booking_type == API_MDM_BOOKING_TYPE_REMINDER)
            {
                if (booking_details->booking_source == API_MDM_BOOKING_SOURCE_USER)
                {
                    booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
                }
                else if (booking_details->booking_source == API_MDM_BOOKING_SOURCE_REMOTE)
                {
                    booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND;
                }
            }
            break;

        case API_MDM_BASE_TYPE_AUTOTUNE:
            if (booking_details->booking_type == API_MDM_BOOKING_TYPE_REMINDER)
            {
                if (booking_details->booking_source == API_MDM_BOOKING_SOURCE_USER)
                {
                    booking_type = XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND;
                }
            }
            break;

        default:
            if (booking_details->booking_type == API_MDM_BOOKING_TYPE_RECORD)
            {
                if (booking_details->booking_source == API_MDM_BOOKING_SOURCE_PUSH_SIGNUP)
                {
                    booking_type = XTV_BOOKING_TYPE_XPUSH;
                }
            }
            break;
    }

    return booking_type;
}

static XTV_EVENT_RECORD_STATUS MapRecordDetailsRecordStatus(
    _in_ API_MDM_RECORD_DETAILS *record_details)
{
    XTV_EVENT_RECORD_STATUS record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;

    switch (record_details->record_status)
    {
        case API_MDM_RECORD_STATUS_BOOKED:
        case API_MDM_RECORD_STATUS_STARTING:
            if (record_details->content_status == API_MDM_CONTENT_STATUS_NO_CONTENT)
            {
                record_status = XTV_EVENT_RECORD_STATUS_RECORD;
            }
            else if (record_details->content_status == API_MDM_CONTENT_STATUS_ALL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
            }
            else if (record_details->content_status == API_MDM_CONTENT_STATUS_PARTIAL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
            }
            break;

        case API_MDM_RECORD_STATUS_RECORDING:
        case API_MDM_RECORD_STATUS_STOPPING:
            if (record_details->content_status == API_MDM_CONTENT_STATUS_ALL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_RECORDING;
            }
            else if (record_details->content_status == API_MDM_CONTENT_STATUS_PARTIAL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDING;
            }
            break;

        case API_MDM_RECORD_STATUS_FINISHED:
            if (record_details->content_status == API_MDM_CONTENT_STATUS_ALL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
            }
            else if (record_details->content_status == API_MDM_CONTENT_STATUS_PARTIAL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
            }
            break;

        case API_MDM_RECORD_STATUS_SUSPENDED:
            if (record_details->content_status == API_MDM_CONTENT_STATUS_NO_CONTENT)
            {
                record_status = XTV_EVENT_RECORD_STATUS_FAILED;
            }
            else if (record_details->content_status == API_MDM_CONTENT_STATUS_PARTIAL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
            }
            break;

        case API_MDM_RECORD_STATUS_FAILED:
            record_status = XTV_EVENT_RECORD_STATUS_FAILED;
            break;

        default:
            break;
    }

    return record_status;
}

static STATUS InitPropertyData(_in_ API_MDM_METADATA_PROPERTIES property_type,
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

    EPGE_DBG(("InitPropertyData: property_type: [%d]", property_type));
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
            EPGE_ERROR_DBG(("InitPropertyData: Malloc failed."));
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
        request_data->request_data_ptr.p_extended_content_data = (void *)&string_handle;
        break;

    case API_MDM_METADATA_SERIES_SEASON_LOCATOR:
    case API_MDM_METADATA_SERIES_SEASON_EPISODE_LOCATOR:
        request_data->request_data_ptr.p_extended_content_data = APIMalloc(EPGE_MAX_LOCATOR_URI_LENGTH);

        if (request_data->request_data_ptr.p_extended_content_data != NULL)
        {
            memset(request_data->request_data_ptr.p_extended_content_data, 0, EPGE_MAX_LOCATOR_URI_LENGTH);
        }
        else
        {
            EPGE_ERROR_DBG(("InitPropertyData: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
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
            EPGE_ERROR_DBG(("NATMDM_natGetProperty: Malloc failed."));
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
            EPGE_ERROR_DBG(("InitPropertyData: Malloc failed."));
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
#ifdef ENABLE_FEATURE_VOD_PHASE3
    case DP_MDM_PROPERTY_CONTENT_AVAILABILITY_FLAGS:
#endif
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
            EPGE_ERROR_DBG(("NATMDM_natGetProperty: Malloc failed."));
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
            EPGE_ERROR_DBG(("NATMDM_natGetProperty: Malloc failed."));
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
#ifdef FEATURE_HEP_BILL_ON_VIEW
    case API_MDM_METADATA_IS_HEP_PURCHASED:
#endif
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
            EPGE_ERROR_DBG(("InitPropertyData: Malloc failed."));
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
            EPGE_ERROR_DBG(("InitPropertyData: Malloc failed."));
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
            EPGE_ERROR_DBG(("InitPropertyData: Malloc failed."));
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
            EPGE_ERROR_DBG(("InitPropertyData: Malloc failed."));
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
            EPGE_ERROR_DBG(("InitPropertyData: Malloc failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
    case API_MDM_METADATA_CLASSIFICATION_ID_MAP:
        request_data->request_data_ptr.p_cid_map =
            (API_MDM_CLASSIFICATION_ID_MAP *)APIMalloc(sizeof (API_MDM_CLASSIFICATION_ID_MAP));
        if (request_data->request_data_ptr.p_cid_map != NULL)
        {
            memset(request_data->request_data_ptr.p_cid_map, 0, sizeof(API_MDM_CLASSIFICATION_ID_MAP));
        }
        else
        {
            EPGE_ERROR_DBG(("InitPropertyData: Malloc failed"));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;
/*     case API_MDM_METADATA_CLASSIFICATION_NODE:
        request_data->request_data_ptr.p_cnode
            (API_MDM_CLASSIFICATION_NODE *)APIMalloc(sizeof (API_MDM_CLASSIFICATION_NODE));
        if (request_data->request_data_ptr.p_cnode != NULL)
        {
            memset(request_data->request_data_ptr.p_cnode, 0 sizeof(API_MDM_CLASSIFICATION_NODE));
        }
        else
        {
            EPGE_ERROR_DBG(("nitPropertyData: Malloc failed");
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break; */
    default:
        EPGE_ERROR_DBG(("InitPropertyData: Unknown property type passed."));
        status = MDM_STATUS_NOT_OK;
        break;
    }

    return status;
}

static STATUS PopulateMetadataList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ jint jPropertyType,
    _in_ API_MDM_DATA *request_data, _in_out_ jobjectArray jMetadataListObj)
{
    STATUS status = MDM_STATUS_OK;

    switch (jPropertyType)
    {
    case API_MDM_METADATA_SUBTITLE_LANG_LIST:
        status = SerializeSubtitleLangList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_KEYWORDS_LIST:
        status = SerializeKeywordsList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_AWARDS_LIST:
        status = SerializeAwardsInfoList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_CRITICS_REVIEW_LIST:
        status = SerializeCriticsReviewList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_AUDIO_LANG_LIST:
        status = SerializeAudioLangList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_CREDITLIST:
        status = SerializeCreditList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_WEBKEY_INFO_LIST:
        status = SerializeWebkeyList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_CREDIT_MEDIALIST:
    case API_MDM_METADATA_CLASSIFICATION_MEDIALIST:
    case API_MDM_METADATA_MEDIA_INFO_LIST:
        status = SerializeMediaList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_GENRE_LIST:
        status = SerializeGenreList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_RELATED_MATERIAL_LIST:
        status = SerializeRelatedMaterialList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_EXTENDED_DESCRIPTION:
        status = SerializeExtendedDescriptionList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
     case API_MDM_METADATA_STAR_RATINGS:
         status = SerializeStarRatingsList(env, num_of_dataset,
              num_of_entry_per_dataset, request_data, jMetadataListObj);
         break;
    case API_MDM_METADATA_CLASSIFICATION_FILTERS:
    case API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS:
        status = SerializeStringList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case API_MDM_METADATA_CLASSIFICATION_NODE:
        status = SerializeClassificationNodeList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    default:
        EPGE_ERROR_DBG(("PopulateMetadataList: Unknown property type."));
        status = MDM_STATUS_NOT_OK;
        break;
    }

    EPGE_ERROR_DBG(("PopulateMetadataList: return status: [%d]", status));
    return status;
}

static STATUS SerializeCreditList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jCreditListObj)
{
    STATUS status = MDM_STATUS_OK;
    jobject jCreditObj = 0;
    JNI_CREDIT_REF jni_credit = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jPersonName = 0;
    jstring jPersonGivenName = 0;
    jstring jPersonFamilyName = 0;
    jstring jPersonOrganisationName = 0;

    /* For credit list num_of_dataset can be greater than 1 also but
       num_of_entry_per_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        /* Get the object at the index specified by dataset_idx. */
        jCreditObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jCreditListObj, dataset_idx);

        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Person Title. */
            jPersonName = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_credit[dataentry_idx].person_title);
            SET_PERSISTENT_FLAG(env, jPersonName);

            /* Person Given Name. */
            jPersonGivenName = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_credit[dataentry_idx].person_given_name);
            SET_PERSISTENT_FLAG(env, jPersonGivenName);

            /* Person Family Name. */
            jPersonFamilyName = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_credit[dataentry_idx].person_family_name);
            SET_PERSISTENT_FLAG(env, jPersonFamilyName);

            /* Person Organisation Name. */
            jPersonOrganisationName = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_credit[dataentry_idx].organisation);
            SET_PERSISTENT_FLAG(env, jPersonOrganisationName);

            if (jCreditObj != 0)
            {
                jni_credit = (JNI_CREDIT_REF)NAT_GET_OBJREF(env, jCreditObj);
                if (jni_credit != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_credit, personTitle, NAT_SIG_JSTRING, jPersonName);
                    NAT_SET_OBJECT(env, jni_credit, personGivenName, NAT_SIG_JSTRING, jPersonGivenName);
                    NAT_SET_OBJECT(env, jni_credit, personFamilyName, NAT_SIG_JSTRING, jPersonFamilyName);
                    NAT_SET_OBJECT(env, jni_credit, organisationName, NAT_SIG_JSTRING, jPersonOrganisationName);

                    NAT_SET_LONG_FROM_CINT(env, jni_credit, selfHandle,
                        (jint)request_data[dataset_idx].request_data_ptr.p_credit[dataentry_idx].self_handle);

                    NAT_SET_INT(env, jni_credit, creditType,
                        request_data[dataset_idx].request_data_ptr.p_credit[dataentry_idx].classification);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }
            CLEAR_PERSISTENT_FLAG(env, jPersonName);
            CLEAR_PERSISTENT_FLAG(env, jPersonGivenName);
            CLEAR_PERSISTENT_FLAG(env, jPersonFamilyName);
            CLEAR_PERSISTENT_FLAG(env, jPersonOrganisationName);

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeWebkeyList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jWebkeyListObj)
{
    STATUS status = MDM_STATUS_OK;
    jobject jWebkeyObj = 0;
    JNI_WEB_KEY_REF jni_webkey = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jKey = 0;
    jstring jSourceName = 0;
    jstring jSourceLogo = 0;
    jstring jSourceHomePage = 0;
    jstring jUri = 0;

    /* For web key list num_of_dataset can be greater than 1 also but
       num_of_entry_per_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        /* Get the object at the index specified by dataset_idx. */
        jWebkeyObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jWebkeyListObj, dataset_idx);

        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Key. */
            jKey = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_web_key[dataentry_idx].key);
            SET_PERSISTENT_FLAG(env, jKey);

            /* Source Name. */
            jSourceName = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_web_key[dataentry_idx].source_name);
            SET_PERSISTENT_FLAG(env, jSourceName);

            /* Source Logo. */
            jSourceLogo = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_web_key[dataentry_idx].source_logo);
            SET_PERSISTENT_FLAG(env, jSourceLogo);

            /* Source Home page. */
            jSourceHomePage = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_web_key[dataentry_idx].source_homepage);
            SET_PERSISTENT_FLAG(env, jSourceHomePage);

            /* URI. */
            jUri = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_web_key[dataentry_idx].uri);
            SET_PERSISTENT_FLAG(env, jUri);

            if (jWebkeyObj != 0)
            {
                jni_webkey = (JNI_WEB_KEY_REF)NAT_GET_OBJREF(env, jWebkeyObj);
                if (jni_webkey != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_webkey, webKey, NAT_SIG_JSTRING, jKey);
                    NAT_SET_OBJECT(env, jni_webkey, sourceName, NAT_SIG_JSTRING, jSourceName);
                    NAT_SET_OBJECT(env, jni_webkey, sourceLogo, NAT_SIG_JSTRING, jSourceLogo);
                    NAT_SET_OBJECT(env, jni_webkey, sourceHomePage, NAT_SIG_JSTRING, jSourceHomePage);
                    NAT_SET_OBJECT(env, jni_webkey, sourceUri, NAT_SIG_JSTRING, jUri);

                    NAT_SET_LONG_FROM_CINT(env, jni_webkey, selfHandle,
                        (jint)request_data[dataset_idx].request_data_ptr.p_web_key[dataentry_idx].self_handle);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }
            CLEAR_PERSISTENT_FLAG(env, jKey);
            CLEAR_PERSISTENT_FLAG(env, jSourceName);
            CLEAR_PERSISTENT_FLAG(env, jSourceLogo);
            CLEAR_PERSISTENT_FLAG(env, jSourceHomePage);
            CLEAR_PERSISTENT_FLAG(env, jUri);

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeMediaList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jMediaListObj)
{
    STATUS status = MDM_STATUS_OK;
    jobject jMediaObj = 0;
    JNI_MEDIA_REF jni_media = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jUri = 0;

    /* For media list num_of_dataset can be greater than 1 also but
       num_of_entry_per_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        /* Get the object at the index specified by dataset_idx. */
        jMediaObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jMediaListObj, dataset_idx);

        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* URI. */
            jUri = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_media[dataentry_idx].uri);

            if (jMediaObj != 0)
            {
                jni_media = (JNI_MEDIA_REF)NAT_GET_OBJREF(env, jMediaObj);
                if (jni_media != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_media, uri, NAT_SIG_JSTRING, jUri);
                    NAT_SET_INT(env, jni_media, mediaType,
                        (jint)request_data[dataset_idx].request_data_ptr.p_media[dataentry_idx].media_type);

                    NAT_SET_LONG_FROM_CINT(env, jni_media, selfHandle,
                        (jint)request_data[dataset_idx].request_data_ptr.p_media[dataentry_idx].self_handle);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeClassificationNodeList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jMediaListObj)
{
    STATUS status = MDM_STATUS_OK;
    jobject jNodeObj = 0;
    JNI_CLASSIFICATION_NODE_REF jni_node = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jCid = 0;
    jstring jPathName = 0;
    jstring jNodeIdPath = 0;
    SYSTEMLOCATOR_Propid prop_id = SYSTEMLOCATOR_PROP_ID_INVALID;

    /* For media list num_of_dataset can be greater than 1 also but
       num_of_entry_per_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        /* Get the object at the index specified by dataset_idx. */
        jNodeObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jMediaListObj, dataset_idx);

        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Classification ID. */
            prop_id = GetSysLocPropId(((SYSTEMLOCATOR_Handle *)request_data->request_data_ptr.p_cnode->classification_id),
                FALSE);
            jCid = GetJavaStringFromSysLocator(env,
               (SYSTEMLOCATOR_Handle *)request_data->request_data_ptr.p_cnode->classification_id,
                prop_id);

            /* Node path name. */
            jPathName = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_cnode[dataentry_idx].path_name);
            SET_PERSISTENT_FLAG(env, jPathName);

            /* Node ID path name */
            jNodeIdPath = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_cnode[dataentry_idx].node_id_path);
            SET_PERSISTENT_FLAG(env, jNodeIdPath);

            if (jNodeObj != 0)
            {
                jni_node = (JNI_CLASSIFICATION_NODE_REF)NAT_GET_OBJREF(env, jNodeObj);
                if (jni_node != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_node, cid, NAT_SIG_JSTRING, jCid);
                    NAT_SET_OBJECT(env, jni_node, pathName, NAT_SIG_JSTRING, jPathName);
                    NAT_SET_OBJECT(env, jni_node, nodeIdPath, NAT_SIG_JSTRING, jNodeIdPath);
                    NAT_SET_LONG_FROM_CINT(env, jni_node, selfHandle,
                        (jint)request_data[dataset_idx].request_data_ptr.p_cnode[dataentry_idx].self_handle);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }
            CLEAR_PERSISTENT_FLAG(env, jPathName);
            CLEAR_PERSISTENT_FLAG(env, jNodeIdPath);
            RELEASE_TEMP_JAVA_STRING(env, jCid);

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeGenreList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jGenreListObj)
{
    STATUS status = MDM_STATUS_OK;
    jobject jGenreObj = 0;
    JNI_GENRE_REF jni_genre = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    UBYTE content_genre = 0;
    jstring jGenreName = 0;

    /* For genre list num_of_dataset can be greater than 1 also but
       num_of_entry_per_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        /* Get the object at the index specified by dataset_idx. */
        jGenreObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jGenreListObj, dataset_idx);

        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Genre Name. */
            jGenreName = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_content_genre[dataentry_idx].genre_name);

            if (jGenreObj != 0)
            {
                jni_genre = (JNI_GENRE_REF)NAT_GET_OBJREF(env, jGenreObj);

                if (jni_genre != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_genre, name, NAT_SIG_JSTRING, jGenreName);

                    if ((request_data[dataset_idx].request_data_ptr.p_content_genre[dataentry_idx].genre !=
                            API_MDM_INVALID_GENRE_VALUE) &&
                        (request_data[dataset_idx].request_data_ptr.p_content_genre[dataentry_idx].sub_genre !=
                            API_MDM_INVALID_SUB_GENRE_VALUE))
                    {
                        /* Because of EventCategory limitation only 1 nibble is provided to application.
                           Need to enhance this native implementation. */
                        content_genre = (((request_data[dataset_idx].request_data_ptr.p_content_genre[dataentry_idx].genre) & 0x0000000F) << 4) |
                            (request_data[dataset_idx].request_data_ptr.p_content_genre[dataentry_idx].sub_genre & 0x0000000F);
                        NATSI_SerialiseGenericEventCategoryImplObj(env,
                                                                   NAT_GET_OBJECT(env, jni_genre,
                                                                                  evtCategory,
                                                                                  "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                                   &content_genre);
                    }
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeRelatedMaterialList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jMaterialListObj)
{
    STATUS status = MDM_STATUS_OK;
    JNI_RELATED_MATERIAL_REF jni_related_material = NULLVAL;
    jstring jContentIdentifier = 0;
    jobject jMaterialObj = 0;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;

    /* For related material list num_of_dataset can be greater than 1 also but
       num_of_entry_per_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        /* Get the object at the index specified by dataset_idx. */
        jMaterialObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jMaterialListObj, dataset_idx);

        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            if (jMaterialObj != 0)
            {
                jni_related_material =
                    (JNI_RELATED_MATERIAL_REF)NAT_GET_OBJREF(env, jMaterialObj);

                /* ContentIdentifier */
                EPGE_DBG(("SerializeRelatedMaterialList: content_identifier: [%s]",
                    request_data[dataset_idx].request_data_ptr.p_material[dataentry_idx].content_identifier));
                jContentIdentifier = JavaStringFromCByteArray(env,
                    request_data[dataset_idx].request_data_ptr.p_material[dataentry_idx].content_identifier);

                if (jni_related_material != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_related_material, contentIdentifier, NAT_SIG_JSTRING, jContentIdentifier);
                    NAT_SET_INT(env, jni_related_material, materialContentType,
                        (jint)request_data[dataset_idx].request_data_ptr.p_material[dataentry_idx].content_type);

                    NAT_SET_INT(env, jni_related_material, materialClassificationType,
                        (jint)request_data[dataset_idx].request_data_ptr.p_material[dataentry_idx].classification_type);

                    NAT_SET_LONG_FROM_CINT(env, jni_related_material, selfHandle,
                        (jint)request_data[dataset_idx].request_data_ptr.p_material[dataentry_idx].self_handle);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeExtendedDescriptionList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jExtendedDescListObj)

{
    STATUS status = MDM_STATUS_OK;
    jobject jExtendedDescObj = 0;
    JNI_EXTENDED_DESCRIPTION_REF jni_extended_description = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jExtendedValue = 0;
    jstring jExtendedKey = 0;

    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Get the object at the index specified by dataentry_idx. */
            jExtendedDescObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jExtendedDescListObj, dataentry_idx);

            /* Extended Key. */
            jExtendedKey = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_key);
            SET_PERSISTENT_FLAG(env, jExtendedKey);

            /* Extended Value. */
            jExtendedValue = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_handle);

            if (jExtendedDescObj != 0)
            {
                jni_extended_description =
                    (JNI_EXTENDED_DESCRIPTION_REF)NAT_GET_OBJREF(env, jExtendedDescObj);

                if (jni_extended_description != NULLVAL)
                {

                    NAT_SET_OBJECT(env, jni_extended_description, descKey, NAT_SIG_JSTRING, jExtendedKey);
                    NAT_SET_OBJECT(env, jni_extended_description, descValue, NAT_SIG_JSTRING, jExtendedValue);

                    NAT_SET_LONG_FROM_CINT(env, jni_extended_description, selfHandle,
                        (jint)request_data[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].self_handle);

                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }
            CLEAR_PERSISTENT_FLAG(env, jExtendedKey);

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeStarRatingsList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jStarRatingsListObj)

{
    STATUS status = MDM_STATUS_OK;
    jobject jStarRatingsObj = 0;
    JNI_STAR_RATINGS_REF jni_star_ratings = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jStarRatingsKey = 0;

    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Get the object at the index specified by dataentry_idx. */
            jStarRatingsObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jStarRatingsListObj, dataentry_idx);

            /*Star Ratings Key. */
            jStarRatingsKey = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_key);

            if (jStarRatingsObj != 0)
            {
                jni_star_ratings =
                    (JNI_STAR_RATINGS_REF)NAT_GET_OBJREF(env, jStarRatingsObj);

                if (jni_star_ratings != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_star_ratings, descKey, NAT_SIG_JSTRING, jStarRatingsKey);
                    NAT_SET_INT(env,jni_star_ratings,descValue,(jint)request_data[dataset_idx].request_data_ptr.p_star_ratings_data[dataentry_idx].desc_value);

                    NAT_SET_LONG_FROM_CINT(env, jni_star_ratings, selfHandle,
                        (jint)request_data[dataset_idx].request_data_ptr.p_star_ratings_data[dataentry_idx].self_handle);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeSubtitleLangList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jSubtitleLangListObj)
{
    STATUS status = MDM_STATUS_OK;
    jobject jSubtitleLangObj = 0;
    JNI_SUBTITLE_LANG_REF jni_subtitle_lang = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jSubLang = 0;

    /* For subtitle lang list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Subtitle Lang. */
            jSubLang = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_subtitle_lang[dataentry_idx]);

            /* Get the object at the index specified by dataentry_idx. */
            jSubtitleLangObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jSubtitleLangListObj, dataentry_idx);
            if (jSubtitleLangObj != 0)
            {
                jni_subtitle_lang = (JNI_SUBTITLE_LANG_REF)NAT_GET_OBJREF(env, jSubtitleLangObj);
                if (jni_subtitle_lang != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_subtitle_lang, subLang, NAT_SIG_JSTRING, jSubLang);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeKeywordsList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jKeywordsListObj)
{
    STATUS status = MDM_STATUS_OK;
    jobject jKeywordsObj = 0;
    JNI_KEYWORD_REF jni_keywords = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jKeyword = 0;

    /* For keyword list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Keywords. */
            jKeyword = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_keywords[dataentry_idx]);

            /* Get the object at the index specified by dataentry_idx. */
            jKeywordsObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jKeywordsListObj, dataentry_idx);
            if (jKeywordsObj != 0)
            {
                jni_keywords = (JNI_KEYWORD_REF)NAT_GET_OBJREF(env, jKeywordsObj);
                if (jni_keywords != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_keywords, keyword, NAT_SIG_JSTRING, jKeyword);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeAwardsInfoList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jAwardInfoListObj)
{
    STATUS status = MDM_STATUS_OK;
    jobject jAwardInfoObj = 0;
    JNI_AWARD_INFO_REF jni_award_info = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jAwardInfo = 0;

    /* For award info list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Award Info. */
            jAwardInfo = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_awards_info[dataentry_idx]);

            /* Get the object at the index specified by dataentry_idx. */
            jAwardInfoObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jAwardInfoListObj, dataentry_idx);
            if (jAwardInfoObj != 0)
            {
                jni_award_info = (JNI_AWARD_INFO_REF)NAT_GET_OBJREF(env, jAwardInfoObj);
                if (jni_award_info != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_award_info, awardInfo, NAT_SIG_JSTRING, jAwardInfo);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeCriticsReviewList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jCriticsReviewListObj)
{
    STATUS status = MDM_STATUS_OK;
    jobject jCriticsReviewObj = 0;
    JNI_CRITICS_REVIEW_REF jni_critics_review = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jCriticsReview = 0;

    /* For critics review list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Critics Review. */
            jCriticsReview = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_critics_review[dataentry_idx]);

            /* Get the object at the index specified by dataentry_idx. */
            jCriticsReviewObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jCriticsReviewListObj, dataentry_idx);
            if (jCriticsReviewObj != 0)
            {
                jni_critics_review = (JNI_CRITICS_REVIEW_REF)NAT_GET_OBJREF(env, jCriticsReviewObj);
                if (jni_critics_review != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_critics_review, criticsReview, NAT_SIG_JSTRING, jCriticsReview);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeAudioLangList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jAudioLangListObj)
{
    STATUS status = MDM_STATUS_OK;
    jobject jAudioLangObj = 0;
    JNI_AUDIO_LANG_REF jni_audio_lang = NULLVAL;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jAudioLang = 0;

    /* For audio language list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* Audio Lang. */
            jAudioLang = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_audio_lang[dataentry_idx]);

            /* Get the object at the index specified by dataentry_idx. */
            jAudioLangObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jAudioLangListObj, dataentry_idx);
            if (jAudioLangObj != 0)
            {
                jni_audio_lang = (JNI_AUDIO_LANG_REF)NAT_GET_OBJREF(env, jAudioLangObj);
                if (jni_audio_lang != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_audio_lang, audioLang, NAT_SIG_JSTRING, jAudioLang);
                }
                else
                {
                    status = MDM_STATUS_NOT_OK;
                }
            }
            else
            {
                status = MDM_STATUS_NOT_OK;
            }

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status != MDM_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeStringList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ API_MDM_DATA *request_data,
    _in_out_ jobjectArray jStringListObj)
{
    STATUS status = MDM_STATUS_OK;
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;
    jstring jTempString = 0;

    /* For String list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
        {
            /* String.Data */
            jTempString = JavaStringFromSystemString(env, SYSTEMSTRING_ENCODING_UNCHANGED,
                request_data[dataset_idx].request_data_ptr.p_content_classfication_keys[dataentry_idx]);
            NAT_SET_OBJECTARRAY_ELEMENT(env, jStringListObj, dataentry_idx, jTempString);
        }
    }
    return status;
}

static void FreeMetadataResource(_in_ API_MDM_DATA *data_list,  _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ jint jPropertyType)
{
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;

    switch (jPropertyType)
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
    case API_MDM_METADATA_STAR_RATINGS:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
            {
                SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_star_ratings_data[dataentry_idx].desc_key);
            }
            APIFree(data_list[dataset_idx].request_data_ptr.p_star_ratings_data);
            data_list[dataset_idx].request_data_ptr.p_star_ratings_data = NULL;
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
    case API_MDM_METADATA_CLASSIFICATION_ID_MAP:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_cid_map->classification_key);
            APIFree(data_list[dataset_idx].request_data_ptr.p_cid_map);
            data_list[dataset_idx].request_data_ptr.p_cid_map = NULL;
        }
        break;

    case API_MDM_METADATA_CLASSIFICATION_NODE:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            SYSTEMLOCATOR_Delete(data_list[dataset_idx].request_data_ptr.p_cnode->classification_id);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_cnode->path_name);
            SYSTEMSTRING_Destroy(data_list[dataset_idx].request_data_ptr.p_cnode->node_id_path);
            APIFree(data_list[dataset_idx].request_data_ptr.p_cnode);
            data_list[dataset_idx].request_data_ptr.p_cnode = NULL;
        }
        break;

    case API_MDM_METADATA_SERIES_SEASON_LOCATOR:
    case API_MDM_METADATA_SERIES_SEASON_EPISODE_LOCATOR:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            if(data_list[dataset_idx].request_data_ptr.p_extended_content_data != NULL)
            {
                APIFree(data_list[dataset_idx].request_data_ptr.p_extended_content_data);
                data_list[dataset_idx].request_data_ptr.p_extended_content_data = NULL;
            }
        }
        break;

    default:
        EPGE_ERROR_DBG(("FreeMetadataResource: Unknown property type."));
        break;
    }

    return;
}

/* This method returns the Property id based on the system locator
   protocol. For CMDC case the sysloc protocol will be TVA and property
   id to be used for extracting the string will be CRID_URI or IMI_URI
   based on the input boolean flag.
   For MRDVR, it will return property id S_URI. */
static SYSTEMLOCATOR_Propid GetSysLocPropId(SYSTEMLOCATOR_Handle sys_loc,
    BOOLEAN is_instance_id)
{
    SYSTEMLOCATOR_Propid prop_id = SYSTEMLOCATOR_PROP_ID_INVALID;
    SYSTEMLOCATOR_Protocol locator_protocol = SYSTEMLOCATOR_PROTOCOL_INVALID;
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;

    if ((sys_loc == SYSTEMLOCATOR_NULL_HANDLE) ||
        (sys_loc == SYSTEMLOCATOR_ILLEGAL_HANDLE))
    {
        EPGE_ERROR_DBG(("GetSysLocPropId: Illegal Handle passed."));
        return prop_id;
    }

    sys_status = SYSTEMLOCATOR_GetProtocol(sys_loc, &locator_protocol);

    if (sys_status == SYSTEMLOCATOR_STATUS_OK)
    {
        if (locator_protocol == SYSTEMLOCATOR_PROTOCOL_TVA)
        {
            if (is_instance_id == TRUE)
            {
                prop_id = SYSTEMLOCATOR_PROPID_S_IMI_URI;
            }
            else
            {
                prop_id = SYSTEMLOCATOR_PROPID_S_CRID_URI;
            }
        }
        else if (locator_protocol == SYSTEMLOCATOR_PROTOCOL_URI)
        {
            prop_id = SYSTEMLOCATOR_PROPID_S_URI;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GetSysLocPropId: SYSTEMLOCATOR_GetProtocol() Failed: [%x] sys_locator: [%x]",
            sys_status, sys_loc));
    }

    EPGE_DBG(("GetSysLocPropId: returned prop_id: [%x]", prop_id));
    return prop_id;
}

#ifdef ENABLE_FEATURE_VOD_PHASE3
static BOOLEAN IsRequestToFetchFromCache(_in_ API_MDM_RETRIEVAL_TYPE request_type)
{
    BOOLEAN ret = FALSE;

    if ((API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == request_type) ||
        (API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL == request_type) )
    {
        ret = TRUE;
    }

    return ret;
}
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

#endif /* FEATURE_RICH_METADATA */

