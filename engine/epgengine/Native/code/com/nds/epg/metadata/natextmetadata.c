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
 *  File Name            : natextmetadata_dp.c
 *  Author               :
 *  Originated           :
 *
 *  Description          : Native source file for rich metadata module.
 *
 ******************************************************************************/
/* System common headers */
#include "type.h"

#ifdef FEATURE_RICH_METADATA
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

#include "appmgr.h"

/*Interactive Header Includes*/
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "applog.h"
#include "cmc_util.h"
#include "xtvcontrol.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "xtvpush.h"
#include "xtvmanrec.h"
#include "dp_mdm.h"

/* VWS Includes */
#include "vws_mem.h"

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
#include "dp_mem.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_NATMDM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

//#define EPGE_DBG(params) printf("natextmetadata.c: DBG %s() %d ", __FUNCTION__, __LINE__); printf params; printf ("\n");
//#define EPGE_ERROR_DBG(params) printf("natextmetadata.c: ERR %s() %d ", __FUNCTION__, __LINE__); printf params; printf ("\n");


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
    DP_RMD_Request_Handle request_handle;
    jobject jRequestObj;
    NAT_METHOD notify_status_methp;
    NatEnv *cb_env;
    struct _METADATA_REQUEST_LIST_ENTRY *next;
} METADATA_REQUEST_LIST_ENTRY;

/* Structure to keep response specific information. */
typedef struct _METADATA_RESPONSE_LIST_ENTRY
{
    DP_RMD_Response_Handle response_handle;
    struct _METADATA_RESPONSE_LIST_ENTRY *next;
} METADATA_RESPONSE_LIST_ENTRY;

/*************************** Static Variables. ********************************/
static METADATA_REQUEST_LIST_ENTRY *f_metadata_req_list_head = NULL;

static METADATA_RESPONSE_LIST_ENTRY *f_metadata_response_list_head = NULL;

/****************************** Static Functions ******************************/
static void NotifyJava_MetadataRequestStatus(_in_ DP_RMD_Request_Handle request_handle,
    _in_ UBYTE request_status, _in_ DP_RMD_RETRIEVAL_TYPE request_type,
    _in_ DP_RMD_ERROR_RESPONSE *error_response, _in_ DP_RMD_Response_Handle rmd_response_handle,
    _in_ DP_RMD_Response_Handle object_handle);

static METADATA_REQUEST_LIST_ENTRY* GetMetadataRequestHandlerEntry(
    _in_ DP_RMD_Request_Handle request_handle,
    _in_ METADATA_REQUEST_LIST_ENTRY **handlers_head);

static void AddResponseListEntry(_in_ DP_RMD_Response_Handle response_handle);

static STATUS AddToRequestList(_in_ NatEnv *env, _in_ jobject jMetadataRequestObj);

static void RemoveResponseObjectEntry(_in_ DP_RMD_Response_Handle response_handle,
    _in_out_ METADATA_RESPONSE_LIST_ENTRY **response_head);

static void RemoveRequestHandlerEntry(_in_ DP_RMD_Request_Handle request_handle);

static void RemoveMetadataRequestHandlerList(void);

static void RemoveMetadataResponseList(void);

static STATUS DeSerializeIntegerPropertyArray(_in_ NatEnv *env,
    _in_ jintArray jParamArray, _out_ u16 *params_len,
    _out_ DP_RMD_METADATA_PROPERTIES **integer_params_array);

static STATUS DeSerializeStringPropertyArray(_in_ NatEnv *env,
    _in_ jobjectArray jParamArray, _out_ u16 *params_len,
    _out_ UBYTE ***params_array);

static void ParamBagFinalizer(_in_ NatEnv *env, _in_ jobject jParamBagObj);

static DP_RMD_STATUS DeSerializeRequestInfo(_in_ NatEnv *env,
    _in_ jobject jReqInfoObj, _in_out_ DP_RMD_REQUEST_INFO *request_info);

static DP_RMD_STATUS DeSerializeOtherIdentifierFilter(_in_ NatEnv *env,JNI_LOCATOR *jni_loc,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_params);

static DP_RMD_STATUS DeSerializeRequestInfoLocFilter(_in_ NatEnv *env,
    _in_ jobject jFilterDataObj, _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_params);

static DP_RMD_STATUS DeSerializeRequestHash(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_ jint jFilterType, _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param);

static void FreeFilterParams(_in_ DP_RMD_REQUEST_INFO *req_info);

static DP_RMD_STATUS DeSerializeLongFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param);

static DP_RMD_STATUS DeSerializeIntArrayFilterParams(_in_ NatEnv *env, _in_ jobjectArray jFilterDataObject,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param);

static DP_RMD_STATUS DeSerializeIntFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param);

static DP_RMD_STATUS DeSerializeBoolFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param);

static DP_RMD_STATUS SerializeStringProperties(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobject jDescriptorObj);

static DP_RMD_STATUS SerializeStringPropertiesAtIndex(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data,
    _in_ USHORT obj_index, _in_out_ jobject jDescriptorObj);

static DP_RMD_STATUS SerializeIntegerProperties(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobject jMetadata);

static DP_RMD_STATUS SerializeLongProperties(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobject jMetadata);

static DP_RMD_STATUS SerializeBooleanProperties(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobject jMetadata);

static DP_RMD_STATUS SerializeMetadataObjectAtIndex(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data,
    _in_ USHORT obj_index, _in_out_ jobject jDescriptorObj);

static DP_RMD_STATUS DeSerializePlainStringFilterParams(_in_ NatEnv *env, _in_ jstring jFilterDataObject,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param);

static DP_RMD_STATUS SerializeMetadataObject(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobject jDescriptorObj);

static CONTENT_SOURCE_TYPE GetContentSource(_in_ DP_RMD_CONTENT_SOURCE mdm_content_source);

static LONG GetAspectRatio(_in_ DP_RMD_ASPECT_RATIO mdm_aspect_ratio);

static LONG GetVideoFormat(_in_ DP_RMD_CONTENT_VIDEO_FORMAT mdm_video_format);

static DP_RMD_STATUS SerializeBaseContent(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_BASE_CONTENT_DATA *base_content_data);

static STATUS SerializeBaseClassification(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_BASE_CLASSIFICATION *p_classification_details);

static STATUS SerializeBaseOffer(
                    _in_         NatEnv *            env,
                    _in_out_     jobject             jMetadataObj,
                    _in_         DP_RMD_BASE_OFFER *    base_offer);

static DP_RMD_STATUS SerializeOfferDRMDetails(
                            _in_         NatEnv *                    env,
                            _in_out_     jobject                     jMetadataObj,
                            _in_         DP_RMD_OFFER_DRM_FLAGS *    drm_flags);

static STATUS SerializeOfferFECMPayload(
                    _in_         NatEnv *    env,
                    _in_out_     jobject     jMetaDataObj,
                    _in_         UBYTE *        offer_fecm_payload);

static DP_RMD_STATUS SerializeGroupInfo(_in_ NatEnv *env, _in_out_ jobject jGroupInfoObj,
    _in_ DP_RMD_BASE_CONTENT_DATA *base_content_data);

static DP_RMD_STATUS SerializeContentDRMDetails(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_CONTENT_DRM_FLAGS *drm_flags);

static DP_RMD_STATUS SerializeContentInstanceDelivery(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_CONTENT_INSTANCE_DELIVERY *content_delivery);

static DP_RMD_STATUS SerializePurchasePackets(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_PURCHASE_INFO_DETAILS *purchase_info);

static DP_RMD_STATUS SerializeBookingType(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_BOOKING_DETAILS *booking_details);

static DP_RMD_STATUS SerializeRecordStatus(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_RECORD_DETAILS *record_details);

static jstring GetJavaChannelStrFromCU(_in_ NatEnv *env,
    _in_ UBYTE* channel_identifier);

static XTV_BOOKING_TYPE MapBookingInfoBookingType(
    _in_ DP_RMD_BOOKING_DETAILS *booking_details);

static EVENT_CONTENT_TYPE MapIPContentType(_in_ ULONG mdm_content_type);

static XTV_EVENT_RECORD_STATUS MapRecordDetailsRecordStatus(
    _in_ DP_RMD_RECORD_DETAILS *record_details);

static DP_RMD_STATUS PopulateMetadataList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ jint jPropertyType,
    _in_ DP_RMD_DATA *request_data, _in_out_ jobjectArray jMetadataListObj);

static DP_RMD_STATUS SerializeCreditList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jCreditListObj);

static DP_RMD_STATUS SerializeMediaList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jMediaListObj);

static DP_RMD_STATUS SerializeGenreList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jGenreListObj);

static DP_RMD_STATUS SerializeRelatedMaterialList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jMaterialListObj);

static STATUS SerializeExtendedDescriptionList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jExtendedDescListObj);

static DP_RMD_STATUS SerializeSubtitleLangList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jSubtitleLangListObj);

static DP_RMD_STATUS SerializeKeywordsList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jKeywordsListObj);

static DP_RMD_STATUS SerializeAwardsInfoList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jAwardInfoListObj);

static DP_RMD_STATUS SerializeCriticsReviewList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jCriticsReviewListObj);

static DP_RMD_STATUS SerializeAudioLangList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jAudioLangListObj);

static STATUS InitPropertyData(
                    _in_         DP_RMD_METADATA_PROPERTIES         property_type,
                    _in_out_     DP_RMD_DATA *                    request_data);

static void FreeMetadataResource(_in_ DP_RMD_DATA *data_list,
        _in_ ULONG num_of_dataset, _in_ ULONG num_of_entry_per_dataset,
        _in_ jint jPropertyType);

#ifdef ENABLE_FEATURE_VOD_PHASE3
static BOOLEAN IsRequestToFetchFromCache(_in_ DP_RMD_RETRIEVAL_TYPE request_type);
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

/*******************************************************************************/
/* ParamBagImpl.java */
NATEXPORT jint NATCALL NATMDM_natCreateParamBag(_in_ NatEnv *env,
    _in_ jobject jParamBagObj)
{
    JNI_PARAM_BAG_REF jni_param_bag = NULLVAL;
    DP_RMD_METADATA_PROPERTIES *integer_params_array = NULL;
    UBYTE **string_params_array = NULL;
    DP_RMD_MetadataSet_Handle dataset_handle = DP_RMD_INVALID_HANDLE;
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    USHORT int_params_len = 0;
    USHORT str_params_len = 0;
    USHORT count = 0;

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

        if (status == DP_RMD_STATUS_OK)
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
            DP_Free(integer_params_array);
            integer_params_array = NULL;
        }

        /* Free the memory allocated for string_params_array. */
        if (string_params_array != NULL)
        {
            for (count = 0; count < str_params_len; count++)
            {
                if (string_params_array[count] != NULL)
                {
                    DP_Free(string_params_array[count]);
                    string_params_array[count] = NULL;
                }
            }
            DP_Free(string_params_array);
            string_params_array = NULL;
        }
    }

    EPGE_DBG(("NATMDM_natCreateParamBag: returned status: [%d]", status));
    return (jint)status;
}

NATEXPORT void NATCALL NATMDM_natDispose(_in_ NatEnv *env , _in_ jobject jParamBag )
{
    EPGE_ENTRY_DBG(("NATMDM_natDispose "));

    EPGE_EXIT_DBG(("NATMDM_natDispose "));

    return;
}


/* MetadataRequestImpl.java */
NATEXPORT jint NATCALL NATMDM_natCreateMetadataRequest(_in_ NatEnv *env,
    _in_ jobject jMetadataReqObj)
{
    JNI_METADATA_REQUEST_REF jni_req_obj = NULLVAL;
    DP_RMD_Request_Handle request_handle = 0;
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("NATMDM_natCreateMetadataRequest"));

    if ((env == NULL) || (jMetadataReqObj == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natCreateMetadataRequest: Invalid parameters."));
        return (jint)status;
    }

    jni_req_obj = (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(env, jMetadataReqObj);
    if (jni_req_obj != NULLVAL)
    {
        status = ENGAPIMDMCreateRequest(&request_handle);
        if (status == DP_RMD_STATUS_OK)
        {
            /* Update the handle in the java object. */
            NAT_SET_LONG_FROM_CINT(env, jni_req_obj, reqHndl, (jint)request_handle);

            /* Add this object in the Request Link list and set the persistent
               flag. */
            status = AddToRequestList(env, jMetadataReqObj);

            if (status != DP_RMD_STATUS_OK)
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
    EPGE_EXIT_DBG(("NATMDM_natCreateMetadataRequest"));
    return (jint)status;
}


NATEXPORT jint NATCALL NATMDM_natConfigureRequest(_in_ NatEnv *env,
    _in_ jobject jMetadataReqObj, _in_ jint jReqType)
{
    JNI_METADATA_REQUEST_REF jni_req_obj = NULLVAL;
    JNI_PARAM_BAG_REF jni_param_bag = NULLVAL;
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("NATMDM_natConfigureRequest"));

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
            status = ENGAPIMDMConfigureRequest(DP_RMD_MODULE_TAG_NATIVE,
                        (DP_RMD_Request_Handle)NAT_GET_CINT_FROM_LONG(env, jni_req_obj, reqHndl),
                        (DP_RMD_RETRIEVAL_TYPE)jReqType,
                        (DP_RMD_MetadataSet_Handle)NAT_GET_CINT_FROM_LONG(env, jni_param_bag,datasetHandle));
        }
    }

    EPGE_DBG(("NATMDM_natConfigureRequest: returned status: [%d]", status));
    return (jint)status;
}


NATEXPORT jint NATCALL NATMDM_natSend(_in_ NatEnv *env,
    _in_ jobject jMetadataReqObj)
{
    JNI_METADATA_REQUEST_REF jni_req_obj = NULLVAL;
    DP_RMD_REQUEST_INFO request_info = {0,};
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("NATMDM_natSend"));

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

        if (status == DP_RMD_STATUS_OK)
        {
            status =
                ENGAPIMDMPerformRequest(NAT_GET_CINT_FROM_LONG(env, jni_req_obj, reqHndl),
                                     &request_info);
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
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;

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
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;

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
            (DP_RMD_Request_Handle)NAT_GET_CINT_FROM_LONG(env, jni_req_obj, reqHndl));
    }

    EPGE_DBG(("NATMDM_natDestroy: returned status: [%d]", status));
    return (jint)status;
}

/* MetadataDescriptorListImpl.java */
NATEXPORT jint NATCALL NATMDM_natGetDescriptorListSize(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jint jrmdResponseHandle, _in_ jlong jRespHandle,jint jPropertyType,
    _in_ jint jRequestType)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    ULONG list_size = 0;

    if (env == NULL)
    {
        EPGE_ERROR_DBG(("NATMDM_natGetDescriptorListSize: Invalid parameters."));
        return (jint)status;
    }

    /*
     * Get the number of elements from DP for the given
     * response handle.
     */
    status = ENGAPIMDMGetListSize(
                        jrmdResponseHandle,
                        (ULONG)NAT_GET_LONG_LO(jRespHandle),
                        (ULONG)(jPropertyType),
                        (ULONG)jRequestType,
                        &list_size);
    if (status != DP_RMD_STATUS_OK)
    {
        list_size = 0;
    }

    EPGE_DBG(("NATMDM_natGetDescriptorListSize: size: [%d]", list_size));
    return (jint)list_size;
}

NATEXPORT jint NATCALL NATMDM_natGetDatasetHandles(
                                        _in_ NatEnv *env,
                                        _in_ jclass thisClass,
                                        _in_out_ jobjectArray jDescriptorArray,
                                        _in_ jint jSize,
                                        _in_ jint jrmdResponseHandle,
                                        _in_ jlong jRespHandle,
                                        _in_ jint jPropertyType,
                                        _in_ jint jRequestType)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULLVAL;
    DP_RMD_Object_Handle *obj_handle_array = NULL;
    USHORT count = 0;

    if ((env == NULL) || (jDescriptorArray == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetDatasetHandles: Invalid parameters."));
        return (jint)status;
    }

    if (jSize > 0)
    {
        obj_handle_array = (DP_RMD_Object_Handle *)DP_Malloc(sizeof(DP_RMD_Object_Handle) * jSize);
        if (obj_handle_array != NULL)
        {
            memset(obj_handle_array, 0, (sizeof(DP_RMD_Object_Handle) * jSize));
            /* Get Object handles from DP for the given response handle. */
            EPGE_DBG(("jRespHandle: 0x%08X", (DP_RMD_Object_Handle)NAT_GET_LONG_LO(jRespHandle)));

            status = ENGAPIMDMGetDataSetHandles(
                                        jrmdResponseHandle,
                                        (DP_RMD_Object_Handle)NAT_GET_LONG_LO(jRespHandle),
                                        (ULONG)jSize,
                                        (ULONG)jPropertyType,
                                        (ULONG)jRequestType,
                                        0/* start_index */,
                                        obj_handle_array);

            if (status == DP_RMD_STATUS_OK)
            {
                /*
                 * Update MetaDataDescriptor with the object handles retrieved
                 * from DP.
                 */
                for (count = 0; count < jSize; count++)
                {
                    jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env,
                                            NAT_GET_OBJECTARRAY_ELEMENT(env, jDescriptorArray, count));
                    if (jni_md_descriptor != NULLVAL)
                    {
                        NAT_SET_INT(env, jni_md_descriptor, respHandle, (jint)jrmdResponseHandle);
                        NAT_SET_LONG_FROM_CINT(env, jni_md_descriptor, objHandle, (jint)obj_handle_array[count]);

                        }
                    }
                }
            /*
             * Once updated object handle array, Free allocated memory.
             */
            DP_Free(obj_handle_array);
            obj_handle_array = NULL;
            }
        }
        status = DP_RMD_STATUS_OK;

    EPGE_DBG(("NATMDM_natGetDatasetHandles: returned status: [%d]", status));
    return (jint)status;
}

/* MetadataResponseEventImpl.java */
NATEXPORT jint NATCALL NATMDM_natDestroyResponse(_in_ NatEnv *env,
    _in_ jclass thisClass, jlong jRespHandle)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;

    if (env == NULL)
    {
        EPGE_ERROR_DBG(("NATMDM_natDestroyResponse: Invalid parameters."));
        return (jint)status;
    }

    status = ENGAPIMDMDestroyResponse((ULONG)NAT_GET_LONG_LO(jRespHandle));

    /* Remove this entry from the response handle list. */
    RemoveResponseObjectEntry((DP_RMD_Response_Handle)NAT_GET_LONG_LO(jRespHandle),
        &f_metadata_response_list_head);

    EPGE_DBG(("NATMDM_natDestroyResponse: returned status: [%d]", status));
    return (jint)status;
}

/* MetadataDescriptorImpl.java */
NATEXPORT jint NATCALL NATMDM_natGetProperty(_in_ NatEnv *env,
    _in_ jobject jDescriptorObj, _in_ jint jPropertyType, _in_ jint jRmdResponseHandle,
    _in_ jlong jObjectHandle,_in_ jint jRequestType)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    DP_RMD_DATA request_data = {0, };
    DP_RMD_Object_Handle object_handle = DP_RMD_INVALID_HANDLE;

    if ((env == NULL) || (jDescriptorObj == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetProperty: Invalid parameters passed."));
        return (jint)DP_RMD_STATUS_NOT_OK;
    }

    object_handle = NAT_GET_LONG_LO(jObjectHandle);

    status = InitPropertyData(jPropertyType, &request_data);
    EPGE_DBG(("InitPropertyData(jPropertyType: %d) returns 0x%08X", jPropertyType, status));

    /* Fetch the object handle, if property passed is Content DRM Flags. */
    if ((status == DP_RMD_STATUS_OK) &&
        (jPropertyType == DP_RMD_METADATA_DRM_FLAGS))
    {
        /* Fetch the object handle. */
        status = ENGAPIMDMGetDataSetHandles(
                        (DP_RMD_Response_Handle)jRmdResponseHandle,
                        (DP_RMD_Object_Handle)NAT_GET_LONG_LO(jObjectHandle),
                        1 /* Size. */,
                        (ULONG)jPropertyType,
                        (ULONG)jRequestType,
                        0/* start_index */,
                        &object_handle);
        EPGE_DBG(("NATMDM_natGetProperty: object_handle: [%x]", object_handle));
    }
    else
    {
        object_handle = NAT_GET_LONG_LO(jObjectHandle);
    }

    if (status == DP_RMD_STATUS_OK)
    {
        status = ENGAPIMDMRetrieveMetadata((DP_RMD_Response_Handle)jRmdResponseHandle,
                        &object_handle,
                        0, 1, &request_data);

        /* Serialize the data. */
        if (status == DP_RMD_STATUS_OK)
        {
            status = SerializeMetadataObject(env, &request_data, jDescriptorObj);
        }
            /* Free the memory allocated. */
        FreeMetadataResource(&request_data, 1, 1, jPropertyType);
    }
    EPGE_DBG(("NATMDM_natGetProperty: jPropertyType[%d] status[%d]", jPropertyType, status));
    return status;
}

// Supported only In case of CMDC
NATEXPORT jint NATCALL NATMDM_natGetPropertyByName(_in_ NatEnv *env,
    _in_ jobject jDescriptorObj, _in_ jint jRmdResponseHandle,_in_ jlong jObjHandle,
    _in_ jstring jPropertyName, _in_ jint jPropertyDataType)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_SUPPORTED;

    EPGE_DBG(("NATMDM_natGetPropertyByName: NOT_SUPPORTED YET status: [%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATMDM_natGetProperties(_in_ NatEnv *env,
    _in_ jobject jDescriptorObj, _in_ jintArray jPropertyArray,
    _in_ jint jRmdResponseHandle, _in_ jlong jObjectHandle,_in_ jint jRequestType)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    DP_RMD_DATA request_data = {0, };
    jsize num_of_properties = 0;
    jint *properties = NULLVAL;
    USHORT count = 0;
    JNI_METADATA_DESCRIPTOR_REF jni_md_obj = NULLVAL;
    DP_RMD_Object_Handle object_handle = DP_RMD_INVALID_HANDLE;

    if ((env == NULL) || (jDescriptorObj == 0) || (jPropertyArray == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetProperties: Invalid parameters passed."));
        return (jint)DP_RMD_STATUS_NOT_OK;
    }

    num_of_properties = NAT_GET_ARRAY_LEN(env, jPropertyArray);
    properties = NAT_GET_INTARRAY_ELEMENTS(env, jPropertyArray);

    if ((num_of_properties > 0) && (properties != NULLVAL))
    {
        for (count = 0; count < num_of_properties; count++)
        {
            status = InitPropertyData(properties[count], &request_data);
            EPGE_DBG(("InitPropertyData(properties[%d]: %d) returns 0x%08X",
                count, properties[count], status));

            /* Fetch the object handle, if property passed is Content DRM Flags. */
            if ((status == DP_RMD_STATUS_OK) &&
                (properties[count] == DP_RMD_METADATA_DRM_FLAGS))
            {
                /* Fetch the object handle. */
                status = ENGAPIMDMGetDataSetHandles(
                    (DP_RMD_Response_Handle)jRmdResponseHandle,
                    (DP_RMD_Object_Handle)NAT_GET_LONG_LO(jObjectHandle),
                    1 /* Size. */, (ULONG)properties[count], (ULONG)jRequestType,
                    0/* start_index */, &object_handle);
                EPGE_DBG(("NATMDM_natGetProperties: object_handle: [%x]",
                     object_handle));
            }
            else
            {
                object_handle = NAT_GET_LONG_LO(jObjectHandle);
            }

            if (status == DP_RMD_STATUS_OK)
            {
                status = ENGAPIMDMRetrieveMetadata((DP_RMD_Response_Handle)jRmdResponseHandle, &object_handle,
                        0, 1, &request_data);
                EPGE_DBG(("NATMDM_natGetProperties: status: [%d]", status));

                /* Serialize the data. */
                if (status == DP_RMD_STATUS_OK)
                {
                    status = SerializeMetadataObjectAtIndex(env, &request_data, count,
                        jDescriptorObj);
                }

                /* Free the memory allocated. */
                FreeMetadataResource(&request_data, 1, 1, properties[count]);
            }

            /* If something went wrong while retrieval, fill null in the java hash for that property. */
            if (status != DP_RMD_STATUS_OK)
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

        status = DP_RMD_STATUS_OK;
    }
    EPGE_DBG(("NATMDM_natGetProperties: returned status: [%d]", status));
    return status;
}

/* MetadataListImpl.java */
NATEXPORT jint NATCALL NATMDM_natGetMetadataListSize(
                                    _in_ NatEnv *env,
                                    _in_ jclass thisClass,
                                    _in_ jint jPropertyType,
                                    _in_ jint jRmdResponseHandle,
                                    _in_ jlong jPropertyHandle,
                                    _in_ jint jRequestType)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    ULONG list_size = 0;

    if (env == NULL)
    {
        EPGE_ERROR_DBG(("NATMDM_natGetMetadataListSize: Invalid parameters passed."));
        return (jint)status;
    }

    /* Get the number of elements from MDM corrreszponding to the
       parent handle. */
    status = ENGAPIMDMGetListSize(
                                jRmdResponseHandle,
                                (ULONG)NAT_GET_LONG_LO(jPropertyHandle),
                                (ULONG)jPropertyType,
                                (ULONG)jRequestType,
                                (ULONG*) &list_size);
    if (status != DP_RMD_STATUS_OK)
    {
        list_size = 0;
    }

    EPGE_DBG(("NATMDM_natGetMetadataListSize: list_size: [%d]", list_size));
    return (jint)list_size;
}

NATEXPORT jint NATCALL NATMDM_natGetMetadataPropertyList(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobjectArray jObjectArray, _in_ jint jPropertyType,
    _in_ jint jStartIndex, _in_ jint jNumOfElements, _in_ jint jRmdResponseHandle, _in_ jlong jPropertyHandle,
    _in_ jint jRequestType)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    ULONG count = 0;
    DP_RMD_DATA *data_list = NULL;
    ULONG num_of_data_set = 0;
    ULONG num_of_entry_per_data_set = 0;
    DP_RMD_Object_Handle *obj_handle_array = DP_RMD_INVALID_HANDLE;
    BOOLEAN fetch_handle = FALSE;

    if ((env == NULL) || (jObjectArray == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetMetadataPropertyList: Invalid parameters."));
        return (jint)DP_RMD_STATUS_NOT_OK;
    }

    EPGE_DBG(("jPropertyType: %d jNumOfElements: %d", jPropertyType, jNumOfElements));

    if (jNumOfElements > 0)
    {
        /* For the below property types MDM will return the list of SYSTEMSTRING's
           Hence data_list should be an array of size 1, where as
           for other properties it should be of size jNumOfElements. */
        if ((jPropertyType == DP_RMD_METADATA_SUBTITLE_LANG_LIST) ||
            (jPropertyType == DP_RMD_METADATA_KEYWORDS_LIST) ||
            (jPropertyType == DP_RMD_METADATA_AWARDS_LIST) ||
            (jPropertyType == DP_RMD_METADATA_CRITICS_REVIEW_LIST) ||
            (jPropertyType == DP_RMD_METADATA_AUDIO_LANG_LIST) ||
            (jPropertyType == DP_RMD_METADATA_EXTENDED_DESCRIPTION)||
            (jPropertyType == DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS) ||
            (jPropertyType == DP_RMD_METADATA_CLASSIFICATION_FILTERS))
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
        data_list = (DP_RMD_DATA *)DP_Malloc(sizeof(DP_RMD_DATA) * num_of_data_set);
        if (data_list != NULL)
        {
            memset(data_list, 0, (sizeof(DP_RMD_DATA) * num_of_data_set));
            switch (jPropertyType)
            {
            case DP_RMD_METADATA_CLASSIFICATION_FILTERS:
            case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
            case DP_RMD_METADATA_KEYWORDS_LIST:
            case DP_RMD_METADATA_AWARDS_LIST:
            case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
            case DP_RMD_METADATA_AUDIO_LANG_LIST:
            case DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS:
                /* For the above property types MDM will return the list of SYSTEMSTRING's
                   Hence num_of_data_set is 1, and  num_of_entry_per_data_set is
                   jNumOfElements. */
                data_list[0].request_data_ptr.p_awards_info = (UBYTE **)
                    DP_Malloc(sizeof(UBYTE *) * num_of_entry_per_data_set);
                if (data_list[0].request_data_ptr.p_awards_info != NULL)
                {
                    memset(data_list[0].request_data_ptr.p_awards_info, 0,
                        (sizeof(UBYTE *) * num_of_entry_per_data_set));
                    /* This is a single property which returns the list of
                       SYSTEMSTRING_Handles. */
                    data_list[0].metadata_property_type = jPropertyType;
                }
                else
                {
                    status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
                }
                break;

            case DP_RMD_METADATA_EXTENDED_DESCRIPTION:
                /* Allocate memory for corresponding data objects also. */
                data_list[0].metadata_property_type = jPropertyType;
                data_list[0].request_data_ptr.p_extended_desc_data =
                    (DP_RMD_EXTENDED_DESCRIPTION *)
                        DP_Malloc(sizeof(DP_RMD_EXTENDED_DESCRIPTION) * num_of_entry_per_data_set);

                if (data_list[0].request_data_ptr.p_extended_desc_data != NULL)
                {
                    memset(data_list[0].request_data_ptr.p_extended_desc_data, 0,
                        sizeof(DP_RMD_EXTENDED_DESCRIPTION) * num_of_entry_per_data_set);
                }
                else
                {
                    status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
                    break;
                }
                /* Extended description List is as structures to Engine but for MDM it is an array
                   of SYSTEMSTRING's. Hence there is no requirement of fetching the
                   indivisual object handle, rather parentHandle is sufficient
                   to fetch the info. Hence update this flag. */
                fetch_handle = FALSE;
                break;

            case DP_RMD_METADATA_GENRE_LIST:
                /* Allocate memory for corresponding data objects also. */
                for (count = 0; count < num_of_data_set; count++)
                {
                    data_list[count].metadata_property_type = jPropertyType;
                }
                /* Genre List is as structures to Engine but for MDM it is an array
                   of SYSTEMSTRING's. Hence there is no requirement of fetching the
                   indivisual object handle, rather parentHandle is sufficient
                   to fetch the info. Hence update this flag. */
                fetch_handle = FALSE;
                break;

            case DP_RMD_METADATA_CREDITLIST:
                /* Allocate memory for corresponding data objects also. */
                for (count = 0; count < num_of_data_set; count++)
                {
                    data_list[count].metadata_property_type = jPropertyType;
                }
                break;

            case DP_RMD_METADATA_CREDIT_MEDIALIST:
            case DP_RMD_METADATA_CLASSIFICATION_MEDIALIST:
            case DP_RMD_METADATA_MEDIA_INFO_LIST:
                /* Allocate memory for corresponding data objects also. */
                for (count = 0; count < num_of_data_set; count++)
                {
                    data_list[count].metadata_property_type = jPropertyType;
                }
                break;
            case DP_RMD_METADATA_RELATED_MATERIAL_LIST:
                /* Allocate memory for corresponding data objects also. */
                for (count = 0; count < num_of_data_set; count++)
                {
                    data_list[count].metadata_property_type = jPropertyType;
                }
                break;

            default:
                EPGE_ERROR_DBG(("NATMDM_natGetMetadataPropertyList: Unknown property type."));
                status = DP_RMD_STATUS_NOT_OK;
                break;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("NATMDM_natGetMetadataPropertyList: Memory allocation failed."));
            status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
        }

        if (status == DP_RMD_STATUS_OK)
        {
            obj_handle_array = (DP_RMD_Object_Handle *)
                    DP_Malloc(sizeof(DP_RMD_Object_Handle) * num_of_data_set);
            if (NULL != obj_handle_array)
            {
                memset(obj_handle_array, 0,
                        sizeof(DP_RMD_Object_Handle) * num_of_data_set);

                /* For the below property types MDM will return the list of SYSTEMSTRING's
                   Hence data set handles retrieval is not required for these property types,
                   for all other MDM returns structure instances, hence ENGAPIMDMGetDataSetHandles()
                   is required to get the structure handles. */
                if (fetch_handle == FALSE)
                {
                    obj_handle_array[0] = (DP_RMD_Object_Handle)NAT_GET_LONG_LO(jPropertyHandle);
                    status = DP_RMD_STATUS_OK;
                }
                else
                {
                    /* Get the dataset handles. */
                    status = ENGAPIMDMGetDataSetHandles(
                                jRmdResponseHandle,
                                (DP_RMD_Object_Handle)NAT_GET_LONG_LO(jPropertyHandle),
                                num_of_data_set, jPropertyType,
                                (ULONG) jRequestType, jStartIndex,
                                obj_handle_array);
                }
            }
            else
            {
                status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
            }

            if (status == DP_RMD_STATUS_OK)
            {
                status = ENGAPIMDMRetrieveMetadata(jRmdResponseHandle,
                    obj_handle_array, jStartIndex, jNumOfElements, data_list);

                if (status == DP_RMD_STATUS_OK)
                {
                    /* Serialize the data. */
                    status = PopulateMetadataList(env, num_of_data_set,
                                num_of_entry_per_data_set, jPropertyType, data_list, jObjectArray);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("NATMDM_natGetMetadataPropertyList: ENGAPIMDMRetrieveMetadata"
                    " failed."));
            }

            /* Free the memory allocated. */
            DP_Free(obj_handle_array);
            obj_handle_array = NULL;
        }

        /* Free up the resources allocated. */
        if (NULL != data_list)
        {
            FreeMetadataResource(data_list, num_of_data_set, num_of_entry_per_data_set, jPropertyType);
            DP_Free(data_list);
            data_list = NULL;
        }
    }

    EPGE_DBG(("NATMDM_natGetMetadataPropertyList: returned status: [%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATMDM_natGetDescriptorListCount(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jReqInfo, _in_ jintArray jPropertyArray, _in_out_ jobject jResponseHandle)
{
    DP_RMD_Request_Handle req_handle = DP_RMD_INVALID_HANDLE;
    DP_MDM_CACHE_REQUEST_INFO cache_req_info = {0,};
    DP_RMD_REQUEST_INFO req_info = {0};
    DP_RMD_STATUS mdm_status = DP_RMD_STATUS_INVALID_PARAMETER;
    NAT_LONG_OBJREF jni_long_ref = NULLVAL;
    u16 properties_len = 0;
    DP_RMD_METADATA_PROPERTIES *properties_array = NULL;

    if ((env == NULLVAL) || (jResponseHandle == 0) || (jReqInfo == 0) || (jPropertyArray == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natGetDescriptorListCount: invalid inputs"));
        return 0;
    }

    mdm_status = DeSerializeRequestInfo(env, jReqInfo, &req_info);
    if (mdm_status == DP_RMD_STATUS_OK)
    {
        cache_req_info.num_filters = req_info.num_of_filters;
        cache_req_info.p_filter_params = req_info.filter_params;
        if (DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == req_info.request_type)
        {
            /* Deserialize the integer params array. */
            mdm_status = DeSerializeIntegerPropertyArray(env, jPropertyArray,
                                &properties_len,
                                &properties_array);
        }

        if (mdm_status == DP_RMD_STATUS_OK)
        {
#ifdef ENABLE_FEATURE_VOD_PHASE3
            if (IsRequestToFetchFromCache(req_info.request_type) == TRUE)
            {
                mdm_status = DPMDM_RequestCacheInfo(&req_handle, req_info.request_type,
                    &cache_req_info, (ULONG)properties_len, properties_array );
            }
            else
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
            {
                mdm_status = ENGAPIMDMRequestCacheInfo(&req_handle, &cache_req_info);
            }
            EPGE_DBG(("NATMDM_natGetDescriptorListCount: mdm_status: [%x] req_handle: [%x]"
                             " actual_count: [%d]", mdm_status, req_handle, cache_req_info.actual_count));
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

    FreeFilterParams(&req_info);

    return (jint)cache_req_info.actual_count;
}


NATEXPORT jint NATCALL NATMDM_natFillDescriptors(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jlong jRespHandle, _in_ jobjectArray jMetadataDescriptors)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    DP_RMD_DATA request_data = {0};
    jsize num_of_entries = 0;
    USHORT count = 0;
    USHORT indx = 0;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULL;
#ifdef ENABLE_FEATURE_VOD_PHASE3
    DP_RMD_RETRIEVAL_TYPE request_type = DP_RMD_RETRIEVAL_TYPE_UNDEF;
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
    jintArray jPropertyArray = 0;
    ULONG num_of_data_requested = 0;
    jsize num_of_properties = 0;
    jint *properties = NULLVAL;

    if ((env == NULL) || (jMetadataDescriptors == 0))
    {
        EPGE_ERROR_DBG(("NATMDM_natFillDescriptors: Invalid parameters passed."));
        return (jint)DP_RMD_STATUS_NOT_OK;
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
#ifdef ENABLE_FEATURE_VOD_PHASE3
            request_type = NAT_GET_INT(env, jni_md_descriptor, requestType);
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
            num_of_properties = NAT_GET_ARRAY_LEN(env, jPropertyArray);
            properties = NAT_GET_INTARRAY_ELEMENTS(env, jPropertyArray);

            if ((num_of_properties > 0) && (properties != NULLVAL))
            {
                /* Iterate for each property and fetch the data */
                for (count = 0; count < num_of_properties; count++)
                {
                    memset(&request_data, 0, sizeof(DP_RMD_DATA));
                    status = InitPropertyData(properties[count], &request_data);
                    if (status == DP_RMD_STATUS_OK)
                    {
                        request_data.metadata_property_type = properties[count];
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
                        if ((status == DP_RMD_STATUS_OK) && (num_of_data_requested > 0))
                        {
                            status = SerializeMetadataObjectAtIndex(env, &request_data, count,
                                NAT_GET_OBJECTARRAY_ELEMENT(env, jMetadataDescriptors, indx));
                        }

                        /* Free the memory allocated. */
                        FreeMetadataResource(&request_data, 1, 1, properties[count]);
                    }

                    /* If something went wrong while retrieval, fill null in the java hash
                       for that property. */
                    if (status != DP_RMD_STATUS_OK)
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
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;

    if (env == NULL)
    {
        EPGE_ERROR_DBG(("NATMDM_natDestroyRequestSync: Invalid parameters."));
        return (jint)status;
    }
#ifdef ENABLE_FEATURE_VOD_PHASE3
    status = DPMDM_DestroyCacheRequest((DP_RMD_Request_Handle)NAT_GET_LONG_LO(jRespHandle));
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

    /* If the Request to destroy was not for local cache , then Dataprovider returns NOT OK */
    if (DP_RMD_STATUS_OK != status)
    {
        status = ENGAPIMDMDestroyCacheRequest((DP_RMD_Request_Handle)NAT_GET_LONG_LO(jRespHandle));
    }

    EPGE_DBG(("NATMDM_natDestroyRequestSync: returned status: [%d]", status));
    return (jint)status;
}


void com_nds_core_epg_metadata_shutdown(void)
{
    RemoveMetadataRequestHandlerList();
    RemoveMetadataResponseList();
    ENGAPIMDMRegisterResponseListener(DP_RMD_MODULE_TAG_NATIVE, NULL);
}

/***************************** Internal Functions **********************************/
static void NotifyJava_MetadataRequestStatus(_in_ DP_RMD_Request_Handle request_handle,
    _in_ UBYTE request_status, _in_ DP_RMD_RETRIEVAL_TYPE request_type,
    _in_ DP_RMD_ERROR_RESPONSE *error_response, _in_ DP_RMD_Response_Handle rmd_response_handle,
    _in_ DP_RMD_Response_Handle object_handle)
{
    METADATA_REQUEST_LIST_ENTRY *notification_handler_entry = NULL;
    JNI_METADATA_REQUEST_REF jni_request_obj = NULLVAL;
    NatEnv *cb_environment = NULL;
    jstring jErrorString = 0;
    jlong jObjectHandle = {0,};
    i32 jRespHandlLo = 0;
    i32 jRespHandlHi = 0;

    EPGE_DBG(("NotifyJava_MetadataRequestStatus: request_handle: [%x] rmd_response_handle:[%x] "
               "object_handle:[0x%X] status[%d] request_type: [%d]",
               request_handle, rmd_response_handle, object_handle, request_status, request_type));

    notification_handler_entry = GetMetadataRequestHandlerEntry(request_handle,
        &f_metadata_req_list_head);

    if (notification_handler_entry != NULL)
    {
        cb_environment = notification_handler_entry->cb_env;
        jni_request_obj = (JNI_METADATA_REQUEST_REF)NAT_GET_OBJREF(cb_environment,
            notification_handler_entry->jRequestObj);
        if (jni_request_obj != NULLVAL)
        {
            NAT_SET_LONG_VAL(jObjectHandle, 0, (jint)object_handle);

#ifndef FEATURE_STANDARD_JNI
            /* From Native 7 parameters are passed to Java but in Java only 6 parameters
               are read. This is because the 6th parameter is jlong variable
               and MCHAI does not support sending 8 byte data. For that the jlong
               data has to be splitted into 2 4 byte data and passed back to
               java layer. */
            jRespHandlLo = I64_LO(jObjectHandle);
            jRespHandlHi = I64_HI(jObjectHandle);
#endif

            /* Add an entry to the response handler list. */
            AddResponseListEntry(rmd_response_handle);

            if (error_response != NULL)
            {
                if (error_response->num_descriptions > 0)
                {
                    /* Convert the system string to the buffer. */
                    jErrorString = JavaStringFromCByteArray(cb_environment, (UBYTE *)error_response->p_description);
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
                                             request_type, rmd_response_handle, jRespHandlHi,jRespHandlLo);
#else
                    CALL_VOID_METHOD_NPARAMS(cb_environment,
                                             notification_handler_entry->notify_status_methp,
                                             NAT_GET_OBJECT(cb_environment, jni_request_obj, handler,
                                                            "Lcom/nds/core/epg/metadata/MetadataRequestImpl$MetadataRequestHandler;"),
                                             0x11, 8, notification_handler_entry->jRequestObj,
                                             request_status, error_response->error_id,
                                             error_response->error_source, jErrorString,
                                             request_type, rmd_response_handle, object_handle);
#endif
                }

                if (jErrorString != 0)
                {
                    /* Clear the persistence flag for the created error string. */
                    CLEAR_PERSISTENT_FLAG(cb_environment, jErrorString);
                }

                /* Destroy the system string handles returned as part of error response. */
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
                                         request_status, DP_RMD_ERROR_ID_UNDEF,
                                         DP_RMD_ERROR_SOURCE_UNDEF, 0, request_type,
                                         rmd_response_handle, jRespHandlHi, jRespHandlLo);
#else
                CALL_VOID_METHOD_NPARAMS(cb_environment,
                                         notification_handler_entry->notify_status_methp,
                                         NAT_GET_OBJECT(cb_environment, jni_request_obj, handler,
                                                        "Lcom/nds/core/epg/metadata/MetadataRequestImpl$MetadataRequestHandler;"),
                                         0x11, 8, notification_handler_entry->jRequestObj,
                                         request_status, DP_RMD_ERROR_ID_UNDEF,
                                         DP_RMD_ERROR_SOURCE_UNDEF, 0, request_type,
                                         rmd_response_handle, jObjectHandle);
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
          ENGAPIMDMDestroyResponse(rmd_response_handle);
    }

    return;
}

static METADATA_REQUEST_LIST_ENTRY* GetMetadataRequestHandlerEntry(
    _in_ DP_RMD_Request_Handle request_handle,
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
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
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
            handler_list_entry = DP_Malloc(sizeof(METADATA_REQUEST_LIST_ENTRY));

            if (handler_list_entry != NULL)
            {
                memset(handler_list_entry, 0,
                    (sizeof(METADATA_REQUEST_LIST_ENTRY)));
                handler_list_entry->request_handle =
                    (DP_RMD_Request_Handle)NAT_GET_CINT_FROM_LONG(env, jni_metadata_request, reqHndl);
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
                        ENGAPIMDMRegisterResponseListener(DP_RMD_MODULE_TAG_NATIVE,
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
                    status = DP_RMD_STATUS_NOT_OK;
                    EPGE_ERROR_DBG(("AddToRequestList: Failed to Add the callback"));
                    DP_Free(handler_list_entry);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("AddToRequestList: Failed Memory allocation"));
                status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
            }
        }
    }

    return status;
}

static void RemoveRequestHandlerEntry(_in_ DP_RMD_Request_Handle request_handle)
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

            DP_Free(notification_handler_entry);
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
        ENGAPIMDMRegisterResponseListener(DP_RMD_MODULE_TAG_NATIVE, NULL);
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

        DP_Free(notification_handler_entry);
        notification_handler_entry = f_metadata_req_list_head;
    }

    return;
}

static void AddResponseListEntry(_in_ DP_RMD_Response_Handle response_handle)
{
    METADATA_RESPONSE_LIST_ENTRY *response_entry = NULL;

    if (response_handle != DP_RMD_INVALID_HANDLE)
    {
        response_entry =
            (METADATA_RESPONSE_LIST_ENTRY *)DP_Malloc(sizeof(METADATA_RESPONSE_LIST_ENTRY));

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

static void RemoveResponseObjectEntry(_in_ DP_RMD_Response_Handle response_handle,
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

            DP_Free(response_entry);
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
        DP_Free(response_entry);
        response_entry = f_metadata_response_list_head;
    }

    return;
}

static void ParamBagFinalizer(_in_ NatEnv *env, _in_ jobject jParamBagObj)
{
    JNI_PARAM_BAG_REF jni_param_bag = NULLVAL;
    DP_RMD_MetadataSet_Handle dataset_handle = DP_RMD_INVALID_HANDLE;

    jni_param_bag = (JNI_PARAM_BAG_REF)NAT_GET_OBJREF(env, jParamBagObj);

    if (jni_param_bag != NULLVAL)
    {
        dataset_handle =
            (DP_RMD_MetadataSet_Handle)NAT_GET_CINT_FROM_LONG(env, jni_param_bag,
                                                                 datasetHandle);

        if (dataset_handle != DP_RMD_INVALID_HANDLE)
        {
            EPGE_DBG(("ParamBagFinalizer: Finalizer called for: [%x] dataset_handle",
                dataset_handle));

            ENGAPIMDMDestroyMetaDataSet(dataset_handle);

            /* Update the dataset handle in the java Param Bag object. */
            NAT_SET_LONG_FROM_CINT(env, jni_param_bag, datasetHandle, (jint)DP_RMD_INVALID_HANDLE);
        }
    }

    return;
}

static DP_RMD_STATUS DeSerializeRequestInfo(_in_ NatEnv *env,
    _in_ jobject jReqInfoObj, _in_out_ DP_RMD_REQUEST_INFO *request_info)
{
    JNI_REQUEST_INFO_REF jni_req_info = NULLVAL;
    JNI_FILTER_DATA_REF jni_filter_data = NULLVAL;
    jint *jFilterTypeArray = NULL;
    jobjectArray jFilterDataObjArray = 0;
    jobject jFilterObj = 0;
    jobjectArray jFilterTypeArrayObj = 0;
    u16 array_len = 0;
    USHORT count = 0;
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;

    if (jReqInfoObj == 0)
    {
        EPGE_ERROR_DBG(("DeSerializeRequestInfo: Invalid parameter."));
        return status;
    }

    jni_req_info = (JNI_REQUEST_INFO_REF)NAT_GET_OBJREF(env, jReqInfoObj);
    if (jni_req_info != NULLVAL)
    {
#ifdef ENABLE_FEATURE_VOD_PHASE3
        request_info->request_type = NAT_GET_INT(env, jni_req_info, requestType);
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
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
            (DP_RMD_FILTER_CONFIG_PARAMS *)
                DP_Malloc(sizeof(DP_RMD_FILTER_CONFIG_PARAMS) * array_len);

        if (request_info->filter_params != NULL)
        {
            memset(request_info->filter_params, 0,
                   (sizeof(DP_RMD_FILTER_CONFIG_PARAMS) * array_len));
            request_info->num_of_filters = array_len;

            /* Copy the table info to the output buffer. */
            for (count = 0; count < array_len; count++)
            {
                if (jFilterTypeArray[count] == DP_RMD_FILTER_TYPE_LOCATOR)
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
                if (status != DP_RMD_STATUS_OK)
                {
                    break;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("DeSerializeRequestInfo: Malloc failed!!!!"));
            status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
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

static DP_RMD_STATUS DeSerializeRequestInfoLocFilter(_in_ NatEnv *env, _in_ jobject jFilterDataObj, _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_params)
{
    JNI_LOCATOR jni_loc = {0};
    DP_RMD_STATUS status = DP_RMD_STATUS_INVALID_PARAMETER;

    /* Check whether both content_id and instance_id are set. */
    if (NATLOCATOR_DeSerialiseLocator(env, jFilterDataObj, &jni_loc) == OK)
    {
        /* Filter Data. */
        if (jni_loc.contentIdentifier != 0)
        {
            status = DeSerializeRequestHash(env, jni_loc.contentIdentifier,
                DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER, filter_params);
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

static DP_RMD_STATUS DeSerializeOtherIdentifierFilter(_in_ NatEnv *env, JNI_LOCATOR *jni_loc, _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_params)
{
    LOCATOR loc = {0};
    UBYTE content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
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
                filter_params->config_info.p_config_value = DP_Malloc(str_len);
                if (NULL != filter_params->config_info.p_config_value)
                {
                    memcpy(filter_params->config_info.p_config_value, content_identifier, str_len);
                    ((UBYTE *)filter_params->config_info.p_config_value)[str_len - 1] = '\0';
                    /* DP_RMD_FILTER_TYPE_OTHER_IDENTIFIER is not supported from HE, so DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER is used */
                    filter_params->filter_type = DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER;

                    /* Since MDM can support a list of parameters for the same filter type
                       and as of now Engine is supporting only 1 parameter for 1 filter type
                       number of values are set as 1 with MDM. */
                    filter_params->config_info.type = DP_RMD_SET_TYPE_SET;
                    filter_params->config_info.num_of_values = 1;
                    status = DP_RMD_STATUS_OK;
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

static DP_RMD_STATUS DeSerializeRequestHash(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_ jint jFilterType, _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    uint32_t num_of_values = 1;

    if (jFilterDataObject == 0)
    {
        EPGE_ERROR_DBG(("DeSerializeRequestHash: Null parameter."));
        return status;
    }

    EPGE_DBG(("DeSerializeRequestHash: Filter type: [%d]", jFilterType));

    switch (jFilterType)
    {
        case DP_RMD_FILTER_TYPE_CLASSIFICATION_ID:
        case DP_RMD_FILTER_TYPE_LANGUAGE:
        case DP_RMD_FILTER_TYPE_CATALOGUE_ID:
        case DP_RMD_FILTER_TYPE_PROFILE_ID:
        case DP_RMD_FILTER_TYPE_REGION_ID:
        case DP_RMD_FILTER_TYPE_CLASSIFICATION_KEY:
        case DP_RMD_FILTER_TYPE_VERSION:
        case DP_RMD_FILTER_TYPE_CURRENCY:
        case DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER:
        case DP_RMD_FILTER_TYPE_OTHER_IDENTIFIER:
            status = DeSerializePlainStringFilterParams(env, (jstring)jFilterDataObject,
                    filter_param);
            break;

        case DP_RMD_FILTER_TYPE_OFFER_ID:
        case DP_RMD_FILTER_TYPE_CA_SYSTEMID:
            status = DeSerializeLongFilterParams(env, jFilterDataObject, filter_param);
            break;

        case DP_RMD_FILTER_TYPE_SKIP_INDEX:
        case DP_RMD_FILTER_TYPE_COUNT:
        case DP_RMD_FILTER_TYPE_PARENTALRATING:
        case DP_RMD_FILTER_TYPE_EXPAND_LEVELS:
        case DP_RMD_FILTER_TYPE_METADATA_ORIGIN:
            status = DeSerializeIntFilterParams(env, jFilterDataObject, filter_param);
            break;

        case DP_RMD_FILTER_TYPE_CLASSIFICATION_TYPE:
            status = DeSerializeIntArrayFilterParams(env, jFilterDataObject, filter_param);
            num_of_values = NAT_GET_ARRAY_LEN(env, jFilterDataObject);
            break;

        case DP_RMD_FILTER_TYPE_ADULT_FLAG:
        case DP_RMD_FILTER_TYPE_IS_PURCHASABLE:
            status = DeSerializeBoolFilterParams(env, jFilterDataObject, filter_param);
            break;

        default:
            EPGE_ERROR_DBG(("DeSerializeRequestHash: Unknown Filter type."));
            break;
    }

    if (status == DP_RMD_STATUS_OK)
    {
        /* Filter type. */
        filter_param->filter_type = (DP_RMD_FILTER_TYPE)jFilterType;

        /* Since MDM can support a list of parameters for the same filter type
           and as of now Engine is supporting only 1 parameter for 1 filter type
           number of values are set as 1 with MDM. */
        filter_param->config_info.type = DP_RMD_SET_TYPE_SET;
        filter_param->config_info.num_of_values = num_of_values;
        EPGE_DBG(("DeSerializeRequestHash: Num of values: [%d]",
            filter_param->config_info.num_of_values));
    }
    else
    {
        /* Set invalid Filter type. */
        filter_param->filter_type = DP_RMD_FILTER_TYPE_UNDEF;
    }

    EPGE_DBG(("DeSerializeRequestHash: Filter type: [%d] return status: [%d]", jFilterType, status));
    return status;
}


static void FreeFilterParams(_in_ DP_RMD_REQUEST_INFO *req_info)
{
    USHORT count = 0;

    for (count = 0; count < req_info->num_of_filters; count++)
    {
        switch (req_info->filter_params[count].filter_type)
        {
            case DP_RMD_FILTER_TYPE_CLASSIFICATION_ID:
            case DP_RMD_FILTER_TYPE_LANGUAGE:
            case DP_RMD_FILTER_TYPE_CATALOGUE_ID:
            case DP_RMD_FILTER_TYPE_PROFILE_ID:
            case DP_RMD_FILTER_TYPE_REGION_ID:
            case DP_RMD_FILTER_TYPE_CLASSIFICATION_KEY:
            case DP_RMD_FILTER_TYPE_VERSION:
            case DP_RMD_FILTER_TYPE_CURRENCY:
            case DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER:
            case DP_RMD_FILTER_TYPE_OTHER_IDENTIFIER:
                if (NULL != req_info->filter_params[count].config_info.p_config_value)
                {
                    DP_Free(req_info->filter_params[count].config_info.p_config_value);
                    req_info->filter_params[count].config_info.p_config_value = NULL;
                }
                break;

            case DP_RMD_FILTER_TYPE_OFFER_ID:
            case DP_RMD_FILTER_TYPE_CA_SYSTEMID:
            case DP_RMD_FILTER_TYPE_SKIP_INDEX:
            case DP_RMD_FILTER_TYPE_COUNT:
            case DP_RMD_FILTER_TYPE_PARENTALRATING:
            case DP_RMD_FILTER_TYPE_EXPAND_LEVELS:
            case DP_RMD_FILTER_TYPE_CLASSIFICATION_TYPE:
            case DP_RMD_FILTER_TYPE_METADATA_ORIGIN:
                if (req_info->filter_params[count].config_info.p_config_value != NULL)
                {
                    DP_Free(req_info->filter_params[count].config_info.p_config_value);
                    req_info->filter_params[count].config_info.p_config_value = NULL;
                }
                break;

            case DP_RMD_FILTER_TYPE_ADULT_FLAG:
            case DP_RMD_FILTER_TYPE_IS_PURCHASABLE:
                if (req_info->filter_params[count].config_info.p_config_value != NULL)
                {
                    DP_Free(req_info->filter_params[count].config_info.p_config_value);
                    req_info->filter_params[count].config_info.p_config_value = NULL;
                }
                break;

            default:
                EPGE_ERROR_DBG(("FreeFilterParams: Unknown Filter type."));
                break;
        }
    }

    /* Release the memory allocated for Filter params. */
    DP_Free(req_info->filter_params);
    req_info->filter_params = NULL;

    return;
}


static DP_RMD_STATUS DeSerializeLongFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    NAT_LONG_OBJREF jni_long_param = NULLVAL;
    uint32_t *param = NULL;

    jni_long_param = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jFilterDataObject);
    if (jni_long_param != NULLVAL)
    {
        param = (uint32_t *)DP_Malloc(sizeof(uint32_t));
        if (param != NULL)
        {
            /* Copy the value to the memory allocated. */
            *param = NAT_GET_CINT_FROM_LONG(env, jni_long_param, value);
            filter_param->config_info.p_config_value = (void *)param;
            EPGE_DBG(("DeSerializeLongFilterParams: long value: [%x]",
                *param));
            status = DP_RMD_STATUS_OK;
        }
        else
        {
            status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
        }
    }

    return status;
}

static DP_RMD_STATUS DeSerializeIntArrayFilterParams(_in_ NatEnv *env, _in_ jobjectArray jFilterDataObject,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_int_param = NULLVAL;
    uint32_t *param = NULL;
    ULONG size = 0;
    ULONG count = 0;

    size = NAT_GET_ARRAY_LEN(env, jFilterDataObject);
    EPGE_DBG(("DeSerializeIntArrFilterParams: array size:[%d]", size));
    if ((0 != jFilterDataObject) && (size > 0))
    {
        param = (uint32_t *)DP_Malloc(sizeof(uint32_t) * size);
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
            status = DP_RMD_STATUS_OK;
        }
        else
        {
            status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
        }
    }

    return status;
}

static DP_RMD_STATUS DeSerializeIntFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_int_param = NULLVAL;
    uint32_t *param = NULL;

    jni_int_param = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jFilterDataObject);
    if (jni_int_param != NULLVAL)
    {
        param = (uint32_t *)DP_Malloc(sizeof(uint32_t));
        if (param != NULL)
        {
            /* Copy the value to the memory allocated. */
            *param = NAT_GET_INT(env, jni_int_param, value);
            filter_param->config_info.p_config_value = (void *)param;
            EPGE_DBG(("DeSerializeIntFilterParams: long value: [%x]",
                *param));
            status = DP_RMD_STATUS_OK;
        }
        else
        {
            status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
        }
    }

    return status;
}

static DP_RMD_STATUS DeSerializeBoolFilterParams(_in_ NatEnv *env, _in_ jobject jFilterDataObject,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    NAT_BOOLEAN_OBJREF jni_bool_param = NULLVAL;
    uint32_t *param = NULL;

    jni_bool_param = (NAT_BOOLEAN_OBJREF)NAT_GET_OBJREF(env, jFilterDataObject);
    if (jni_bool_param != NULLVAL)
    {
        param = (uint32_t *)DP_Malloc(sizeof(uint32_t));
        if (param != NULL)
        {
            /* Copy the value to the memory allocated. */
            *param = NAT_GET_BOOLEAN(env, jni_bool_param, value);
            filter_param->config_info.p_config_value = (void *)param;
            EPGE_DBG(("DeSerializeBoolFilterParams: bool value: [%d]",
                *param));
            status = DP_RMD_STATUS_OK;
        }
        else
        {
            status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
        }
    }

    return status;
}


static DP_RMD_STATUS SerializeStringProperties(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data, _in_out_ jobject jDescriptorObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULLVAL;
    jstring jTempString = 0;

    switch(request_data->metadata_property_type)
    {
        case DP_RMD_METADATA_SYNOPSIS:
        case DP_RMD_METADATA_SHORT_SYNOPSIS:
        case DP_RMD_METADATA_LONG_SYNOPSIS:
        case DP_RMD_METADATA_MARKETING_MSG:
        case DP_RMD_METADATA_CONTENT_URI:
        case DP_RMD_METADATA_CHANNEL_NAME:
        case DP_RMD_METADATA_DISK_QUOTA_NAME:
        case DP_RMD_METADATA_OPPV_OPCODE:
        case DP_RMD_METADATA_PDL_ASSET_ID:
        case DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION:
        case DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
        case DP_RMD_METADATA_CLASSIFICATION_ID:// PCDB has to provide the Property
        case DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE:
        case DP_RMD_METADATA_OBJECT_ID:
        case DP_RMD_METADATA_PDL_GROUP_ID:
        case DP_RMD_METADATA_PROGRAM_ID:
        case DP_RMD_METADATA_OFFER_NAME:
            jTempString = JavaStringFromCByteArray(env, request_data->request_data_ptr.p_extended_content_data);
            break;

        case DP_RMD_METADATA_PDL_CATALOGUE_ID:
        case DP_RMD_METADATA_CATALOGUE_ID:
            jTempString = JavaStringFromCByteArray(env, request_data->request_data_ptr.catalogue_id.catalogue_id);
            break;

        case DP_RMD_METADATA_BROADCASTER:
        case DP_RMD_METADATA_LOCATOR:
        case DP_RMD_METADATA_COLLAPSING_LOCATOR:

            break;

        default:
            status = DP_RMD_STATUS_NOT_OK;
            break;
    }

    SET_PERSISTENT_FLAG(env, jTempString);

    jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
    if ((jni_md_descriptor != NULLVAL) && (status == DP_RMD_STATUS_OK))
    {
        NAT_SET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ, jTempString);
    }
    CLEAR_PERSISTENT_FLAG(env, jTempString);
    return status;
}

static DP_RMD_STATUS SerializeStringPropertiesAtIndex(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data, _in_ USHORT obj_index, _in_out_ jobject jDescriptorObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULLVAL;
    jstring jTempString = 0;
    jobjectArray jMetadataArr = 0;

    switch(request_data->metadata_property_type)
    {
        case DP_RMD_METADATA_SYNOPSIS:
        case DP_RMD_METADATA_SHORT_SYNOPSIS:
        case DP_RMD_METADATA_LONG_SYNOPSIS:
        case DP_RMD_METADATA_MARKETING_MSG:
        case DP_RMD_METADATA_CONTENT_URI:
        case DP_RMD_METADATA_CHANNEL_NAME:
        case DP_RMD_METADATA_DISK_QUOTA_NAME:
        case DP_RMD_METADATA_OPPV_OPCODE:
        case DP_RMD_METADATA_PDL_ASSET_ID:
        case DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION:
        case DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
        case DP_RMD_METADATA_CLASSIFICATION_ID:// PCDB has to provide the Property
        case DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE:
        case DP_RMD_METADATA_OBJECT_ID:
        case DP_RMD_METADATA_PROGRAM_ID:
        case DP_RMD_METADATA_OFFER_NAME:
        case DP_RMD_METADATA_PDL_GROUP_ID:
            jTempString = JavaStringFromCByteArray(env, request_data->request_data_ptr.p_extended_content_data);
            break;

        case DP_RMD_METADATA_PDL_CATALOGUE_ID:// PCDB has to provide the Property
        case DP_RMD_METADATA_CATALOGUE_ID:// PCDB has to provide the Property
            jTempString = JavaStringFromCByteArray(env, request_data->request_data_ptr.catalogue_id.catalogue_id);
            break;
        case DP_RMD_METADATA_BROADCASTER:
        case DP_RMD_METADATA_LOCATOR:
        case DP_RMD_METADATA_COLLAPSING_LOCATOR:
        case DP_RMD_METADATA_VOD_ASSET_PROVIDER_NAME:
        case DP_RMD_METADATA_FRIENDLY_NAME:
            status = DP_RMD_STATUS_NOT_SUPPORTED;
            break;
         default:
            status = DP_RMD_STATUS_NOT_OK;
            break;
    }

    jni_md_descriptor = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);
    if ((jni_md_descriptor != NULLVAL) && (status == DP_RMD_STATUS_OK))
    {
        jMetadataArr = NAT_GET_OBJECT(env, jni_md_descriptor, metadataObj, NAT_SIG_JOBJ_ARR);
        NAT_SET_OBJECTARRAY_ELEMENT(env, jMetadataArr, obj_index, jTempString);
    }
    return status;
}

static DP_RMD_STATUS SerializeIntegerProperties(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data, _in_out_ jobject jMetadata)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    NAT_INT_OBJREF jni_integer_metadata = NULLVAL;
    ULONG temp_int = 0;

    switch(request_data->metadata_property_type)
    {
        case DP_RMD_METADATA_CHANNEL_NUMBER:
        case DP_RMD_METADATA_DOWNLOAD_EXCEPTION_CODE:
        case DP_RMD_METADATA_RECORD_EXCEPTION_CODE:
        case DP_RMD_METADATA_CONTENT_STATUS:
        case DP_RMD_METADATA_REMINDER_STATUS:
        case DP_RMD_METADATA_DOWNLOAD_STATUS:
        case DP_RMD_METADATA_SERVICE_TYPE:
        case DP_RMD_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
        case DP_RMD_PROPERTY_CONTENT_AVAILABILITY_FLAGS:
            temp_int = *((ULONG *)request_data->request_data_ptr.p_extended_content_data);
            break;
        case DP_RMD_METADATA_PDL_CONTENT_TYPE:
            temp_int = MapIPContentType(
                *((ULONG *)request_data->request_data_ptr.p_extended_content_data));
            break;
        default:
            status = DP_RMD_STATUS_NOT_OK;
            break;
    }

    jni_integer_metadata = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetadata);
    if (jni_integer_metadata != NULLVAL && (status == DP_RMD_STATUS_OK))
    {
        NAT_SET_INT(env, jni_integer_metadata, value, temp_int);
        status = DP_RMD_STATUS_OK;
    }

    return status;
}

static DP_RMD_STATUS SerializeLongProperties(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data, _in_out_ jobject jMetadata)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    NAT_LONG_OBJREF jni_long_metadata = NULLVAL;
    ULONG temp_long = 0;

    switch(request_data->metadata_property_type)
    {
        case DP_RMD_METADATA_RECORDED_START_DATE_TIME:
        case DP_RMD_METADATA_BOOKING_TIME:
        case DP_RMD_METADATA_RECORDED_DURATION:
        case DP_RMD_METADATA_DISK_ESTIMATED_SIZE:
            temp_long = *((ULONG *)request_data->request_data_ptr.p_extended_content_data);
            break;
        default:
            status = DP_RMD_STATUS_NOT_OK;
            break;
    }
    jni_long_metadata = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetadata);
    if (jni_long_metadata != NULLVAL)
    {
        NAT_SET_LONG_FROM_CINT(env, jni_long_metadata, value,temp_long);
        status = DP_RMD_STATUS_OK;
    }
    return status;
}

static DP_RMD_STATUS SerializeBooleanProperties(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data, _in_out_ jobject jMetadata)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    NAT_BOOLEAN_OBJREF jni_boolean_metadata = NULLVAL;
    BOOLEAN temp_bool = 0;

    switch(request_data->metadata_property_type)
    {
        case DP_RMD_METADATA_RESTRICTED_FLAG:
        case DP_RMD_METADATA_PLAYING_FLAG:
        case DP_RMD_METADATA_KEEP_FLAG:
        case DP_RMD_METADATA_LOCKED_FLAG:
        case DP_RMD_METADATA_VIEWED_FLAG:
        case DP_RMD_METADATA_PLAYBACK_AVAILABLE_STATUS:
        case DP_RMD_METADATA_IS_FULLY_VIEWED:
#ifdef FEATURE_HEP_BILL_ON_VIEW
        case DP_RMD_METADATA_IS_HEP_PURCHASED:
#endif
        case DP_RMD_METADATA_CLASSIFICATION_LEAF_INFORMATION:
            temp_bool = *((bool *)request_data->request_data_ptr.p_extended_content_data);
            break;
        default:
            status = DP_RMD_STATUS_NOT_OK;
            break;
    }

    jni_boolean_metadata = (NAT_BOOLEAN_OBJREF)NAT_GET_OBJREF(env, jMetadata);
    if (jni_boolean_metadata != NULLVAL && (status == DP_RMD_STATUS_OK))
    {
        NAT_SET_BOOLEAN(env, jni_boolean_metadata, value, temp_bool);
        status = DP_RMD_STATUS_OK;
    }
    return status;
}

static DP_RMD_STATUS SerializeMetadataObjectAtIndex(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data,
    _in_ USHORT obj_index, _in_out_ jobject jDescriptorObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    NAT_LONG_OBJREF jni_long_metadata = NULLVAL;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULLVAL;
    jobject jMetadata = 0;
    jobjectArray jMetadataArr = 0;
    jlong jTempLong = { 0 };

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
            case DP_RMD_METADATA_BASE_CONTENT_DATA:
                status = SerializeBaseContent(env, jMetadata,
                            &request_data->request_data_ptr.base_content_data);
                break;
            case DP_RMD_METADATA_BASE_CLASSIFICATION:
                status = SerializeBaseClassification(env, jMetadata,
                            &request_data->request_data_ptr.classification_details);
                break;

            case DP_RMD_METADATA_BASE_OFFER:
                status = SerializeBaseOffer(
                            env,
                            jMetadata,
                            &request_data->request_data_ptr.offer);
                break;

            case DP_RMD_METADATA_OFFER_DRM_FLAGS:
                status = SerializeOfferDRMDetails(
                            env,
                            jMetadata,
                            &request_data->request_data_ptr.offer_drm_flags);
                break;

            case DP_RMD_METADATA_OFFER_FECM:
                status = SerializeOfferFECMPayload(
                            env,
                            jMetadata,
                            (UBYTE *)(request_data->request_data_ptr.p_extended_content_data));
                break;

            case DP_RMD_METADATA_SYNOPSIS:
            case DP_RMD_METADATA_SHORT_SYNOPSIS:
            case DP_RMD_METADATA_LONG_SYNOPSIS:
            case DP_RMD_METADATA_MARKETING_MSG:
            case DP_RMD_METADATA_BROADCASTER:
            case DP_RMD_METADATA_LOCATOR:
            case DP_RMD_METADATA_COLLAPSING_LOCATOR:
            case DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION:
            case DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
            case DP_RMD_METADATA_CONTENT_URI:
            case DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE:
            case DP_RMD_METADATA_OFFER_NAME:
            case DP_RMD_METADATA_OBJECT_ID:
            case DP_RMD_METADATA_CHANNEL_NAME:
            case DP_RMD_METADATA_DISK_QUOTA_NAME:
            case DP_RMD_METADATA_OPPV_OPCODE:
            case DP_RMD_METADATA_VOD_ASSET_PROVIDER_NAME:
            case DP_RMD_METADATA_FRIENDLY_NAME:
            case DP_RMD_METADATA_CLASSIFICATION_ID:// PCDB has to provide the Property
            case DP_RMD_METADATA_PDL_CATALOGUE_ID:// PCDB has to provide the Property
            case DP_RMD_METADATA_CATALOGUE_ID:
            case DP_RMD_METADATA_PDL_ASSET_ID:
            case DP_RMD_METADATA_PDL_GROUP_ID:
            case DP_RMD_METADATA_PROGRAM_ID:
                status = SerializeStringPropertiesAtIndex(env, request_data,
                    obj_index, jDescriptorObj);
                break;
            case DP_RMD_METADATA_CHANNEL_NUMBER:
            case DP_RMD_METADATA_DOWNLOAD_EXCEPTION_CODE:
            case DP_RMD_METADATA_RECORD_EXCEPTION_CODE:
            case DP_RMD_METADATA_CONTENT_STATUS:
            case DP_RMD_METADATA_REMINDER_STATUS:
            case DP_RMD_METADATA_DOWNLOAD_STATUS:
            case DP_RMD_METADATA_SERVICE_TYPE:
            case DP_RMD_METADATA_PDL_CONTENT_TYPE:
            case DP_RMD_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
            case DP_RMD_PROPERTY_CONTENT_AVAILABILITY_FLAGS:
                status = SerializeIntegerProperties(env,request_data, jMetadata);
                break;
            case DP_RMD_METADATA_BOOKING_TYPE:
                status = SerializeBookingType(env, jMetadata,
                    &request_data->request_data_ptr.booking_details);
                break;
            case DP_RMD_METADATA_RECORD_STATUS:
                status = SerializeRecordStatus(env, jMetadata,
                    &request_data->request_data_ptr.record_details);
                break;
            case DP_RMD_METADATA_RECORD_SIZE:
            case DP_RMD_METADATA_LAST_PLAYBACK_POSITION:
                jni_long_metadata = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetadata);
                if (jni_long_metadata != NULLVAL)
                {
                    NAT_SET_LONG_VAL(jTempLong,
                            xuint64_t_high((xuint64_t *)(request_data->request_data_ptr.p_extended_content_data)),
                            xuint64_t_low((xuint64_t *)(request_data->request_data_ptr.p_extended_content_data)));
                    NAT_SET_LONG(env, jni_long_metadata, value, jTempLong);

                    status = DP_RMD_STATUS_OK;
                }
                break;

            case DP_RMD_METADATA_RECORDED_START_DATE_TIME:
            case DP_RMD_METADATA_BOOKING_TIME:
            case DP_RMD_METADATA_RECORDED_DURATION:
            case DP_RMD_METADATA_DISK_ESTIMATED_SIZE:
                status = SerializeLongProperties(env, request_data, jMetadata);
                break;
            case DP_RMD_METADATA_RESTRICTED_FLAG:
            case DP_RMD_METADATA_PLAYING_FLAG:
            case DP_RMD_METADATA_KEEP_FLAG:
            case DP_RMD_METADATA_LOCKED_FLAG:
            case DP_RMD_METADATA_VIEWED_FLAG:
            case DP_RMD_METADATA_PLAYBACK_AVAILABLE_STATUS:
            case DP_RMD_METADATA_IS_FULLY_VIEWED:
#ifdef FEATURE_HEP_BILL_ON_VIEW
            case DP_RMD_METADATA_IS_HEP_PURCHASED:
#endif
            case DP_RMD_METADATA_CLASSIFICATION_LEAF_INFORMATION:
                status = SerializeBooleanProperties(env, request_data, jMetadata);
                break;
            case DP_RMD_METADATA_DRM_FLAGS:
                status = SerializeContentDRMDetails(env, jMetadata,
                    &request_data->request_data_ptr.content_drm_flags);
                break;
            case DP_RMD_METADATA_PURCHASE_INFO:
                status = SerializePurchasePackets(env, jMetadata,
                    &request_data->request_data_ptr.purchase_info);
                break;

            case DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY:
                status = SerializeContentInstanceDelivery(env, jMetadata,
                    &request_data->request_data_ptr.content_instance);
                break;
            case DP_RMD_METADATA_HDCP:
            case DP_RMD_METADATA_MACROVISION:
            case DP_RMD_METADATA_AUDIO_DECRIPTION:
            case DP_RMD_METADATA_MIXSOURCE:
            case DP_RMD_METADATA_MIXCONTENTID:
            case DP_RMD_METADATA_SUBTITLE_HOH:
                /* In Java 8 Long object is instantiated. */
            case DP_RMD_METADATA_SCORE:
            case DP_RMD_METADATA_ORDERNUM:
            case DP_RMD_METADATA_OFFER_LASTBUY_DATETIME:
            case DP_RMD_METADATA_COPY_PROTECTION:
            case DP_RMD_METADATA_CONTENT_USAGE:
            case DP_RMD_METADATA_OFFER_PRIORITY:
                status = DP_RMD_STATUS_NOT_SUPPORTED;
                break;

            default:
                EPGE_ERROR_DBG(("SerializeMetadataObjectAtIndex: Unknown property type passed."));
                status = DP_RMD_STATUS_NOT_OK;
                break;
            }
        }
    }
    return status;
}

static DP_RMD_STATUS DeSerializePlainStringFilterParams(_in_ NatEnv *env, _in_ jstring jFilterDataObject,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param)
{
    USHORT str_len = 0;
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    UBYTE temp_str[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};

    JavaStringToCUBYTEArray(env, jFilterDataObject, temp_str, EPGE_MAX_LOCATOR_URI_LENGTH);

    APIStrLen(temp_str, &str_len);
    EPGE_DBG(("DeSerializePlainStringFilterParams: content_identifier: [%s] str_len[%d]", temp_str,str_len));
    if (0 < str_len)
    {
        filter_param->config_info.p_config_value = DP_Malloc(str_len);

        if (NULL != filter_param->config_info.p_config_value)
        {
            memcpy(filter_param->config_info.p_config_value, temp_str, str_len);
            ((UBYTE *)filter_param->config_info.p_config_value)[str_len - 1] = '\0';
            status = DP_RMD_STATUS_OK;
        }
        else
        {
            EPGE_ERROR_DBG(("DeSerializePlainStringFilterParams() <malloc fail> "));
        }
    }

    return status;
}

static DP_RMD_STATUS  SerializeMetadataObject(_in_ NatEnv *env, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobject jDescriptorObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    NAT_LONG_OBJREF jni_long_metadata = NULLVAL;
    jobject jMetaDataObj = 0;
    JNI_METADATA_DESCRIPTOR_REF jni_md_descriptor = NULLVAL;
    jlong jTempLong = { 0 };

    /* Deserialize the Descriptor Object. */
    jni_md_descriptor  = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jDescriptorObj);

    if ((jni_md_descriptor != NULLVAL) &&
        (NAT_GET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ) != 0))
    {
        jMetaDataObj = NAT_GET_OBJECT(env, jni_md_descriptor, metadata, NAT_SIG_JOBJ);

        switch (request_data->metadata_property_type)
        {
        case DP_RMD_METADATA_BASE_CONTENT_DATA:
            status = SerializeBaseContent(env, jMetaDataObj,
                            &request_data->request_data_ptr.base_content_data);
            break;

        case DP_RMD_METADATA_BASE_CLASSIFICATION:
            status = SerializeBaseClassification(env, jMetaDataObj,
                            &request_data->request_data_ptr.classification_details);
            break;

        case DP_RMD_METADATA_BASE_OFFER:
            status = SerializeBaseOffer(
                            env,
                            jMetaDataObj,
                            &request_data->request_data_ptr.offer);
            break;

        case DP_RMD_METADATA_OFFER_DRM_FLAGS:
            status = SerializeOfferDRMDetails(
                            env,
                            jMetaDataObj,
                            &request_data->request_data_ptr.offer_drm_flags);
            break;

        case DP_RMD_METADATA_OFFER_FECM:
            status = SerializeOfferFECMPayload(
                        env,
                        jMetaDataObj,
                        (UBYTE *)(request_data->request_data_ptr.p_extended_content_data));
            break;

        case DP_RMD_METADATA_SYNOPSIS:
        case DP_RMD_METADATA_OFFER_NAME:
        case DP_RMD_METADATA_SHORT_SYNOPSIS:
        case DP_RMD_METADATA_LONG_SYNOPSIS:
        case DP_RMD_METADATA_MARKETING_MSG:
        case DP_RMD_METADATA_CONTENT_URI:
        case DP_RMD_METADATA_CHANNEL_NAME:
        case DP_RMD_METADATA_DISK_QUOTA_NAME:
        case DP_RMD_METADATA_OPPV_OPCODE:
        case DP_RMD_METADATA_PDL_ASSET_ID:
        case DP_RMD_METADATA_PDL_GROUP_ID:
        case DP_RMD_METADATA_PROGRAM_ID:
        case DP_RMD_METADATA_PDL_CATALOGUE_ID:
        case DP_RMD_METADATA_CATALOGUE_ID:
            status = SerializeStringProperties(env, request_data, jDescriptorObj);
            break;
        case DP_RMD_METADATA_CHANNEL_NUMBER:
        case DP_RMD_METADATA_CONTENT_STATUS:
        case DP_RMD_METADATA_REMINDER_STATUS:
        case DP_RMD_METADATA_DOWNLOAD_STATUS:
        case DP_RMD_METADATA_RECORD_EXCEPTION_CODE:
        case DP_RMD_METADATA_DOWNLOAD_EXCEPTION_CODE:
        case DP_RMD_METADATA_SERVICE_TYPE:
        case DP_RMD_METADATA_PDL_CONTENT_TYPE:
        case DP_RMD_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
        case DP_RMD_PROPERTY_CONTENT_AVAILABILITY_FLAGS:
            status = SerializeIntegerProperties(env, request_data, jMetaDataObj);
            break;

        case DP_RMD_METADATA_BOOKING_TYPE:
            status = SerializeBookingType(env, jMetaDataObj,
                &request_data->request_data_ptr.booking_details);
            break;

        case DP_RMD_METADATA_RECORD_STATUS:
            status = SerializeRecordStatus(env, jMetaDataObj,
                &request_data->request_data_ptr.record_details);
            break;

        case DP_RMD_METADATA_RECORD_SIZE:
        case DP_RMD_METADATA_LAST_PLAYBACK_POSITION:
            jni_long_metadata = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_long_metadata != NULLVAL)
            {
                NAT_SET_LONG_VAL(jTempLong,
                        xuint64_t_high((xuint64_t *)(request_data->request_data_ptr.p_extended_content_data)),
                        xuint64_t_low((xuint64_t *)(request_data->request_data_ptr.p_extended_content_data)));
                NAT_SET_LONG(env, jni_long_metadata, value, jTempLong);

                status = DP_RMD_STATUS_OK;
            }
            break;

        case DP_RMD_METADATA_DISK_ESTIMATED_SIZE:
        case DP_RMD_METADATA_BOOKING_TIME:
        case DP_RMD_METADATA_RECORDED_START_DATE_TIME:
        case DP_RMD_METADATA_RECORDED_DURATION:
            jni_long_metadata = (NAT_LONG_OBJREF)NAT_GET_OBJREF(env, jMetaDataObj);
            if (jni_long_metadata != NULLVAL)
            {
                NAT_SET_LONG_FROM_CINT(env, jni_long_metadata, value,
                        *((ULONG *)(request_data->request_data_ptr.p_extended_content_data)));
                status = DP_RMD_STATUS_OK;
            }
            break;

        case DP_RMD_METADATA_RESTRICTED_FLAG:
        case DP_RMD_METADATA_PLAYING_FLAG:
        case DP_RMD_METADATA_KEEP_FLAG:
        case DP_RMD_METADATA_LOCKED_FLAG:
        case DP_RMD_METADATA_VIEWED_FLAG:
        case DP_RMD_METADATA_PLAYBACK_AVAILABLE_STATUS:
        case DP_RMD_METADATA_IS_FULLY_VIEWED:
#ifdef FEATURE_HEP_BILL_ON_VIEW
        case DP_RMD_METADATA_IS_HEP_PURCHASED:
#endif
        case DP_RMD_METADATA_CLASSIFICATION_LEAF_INFORMATION:
            status = SerializeBooleanProperties(env, request_data, jMetaDataObj);
            break;

        case DP_RMD_METADATA_DRM_FLAGS:
            status = SerializeContentDRMDetails(env, jMetaDataObj,
                                           &request_data->request_data_ptr.content_drm_flags);
            break;

        case DP_RMD_METADATA_PURCHASE_INFO:
            status = SerializePurchasePackets(env, jMetaDataObj,
                &request_data->request_data_ptr.purchase_info);
            break;

        case DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY:
            status = SerializeContentInstanceDelivery(env, jMetaDataObj,
                        &request_data->request_data_ptr.content_instance);
            break;

        case DP_RMD_METADATA_BROADCASTER:
        case DP_RMD_METADATA_LOCATOR:
        case DP_RMD_METADATA_COLLAPSING_LOCATOR:
        case DP_RMD_METADATA_OBJECT_ID:
        case DP_RMD_METADATA_COPY_PROTECTION:
        case DP_RMD_METADATA_CONTENT_USAGE:
        case DP_RMD_METADATA_OFFER_PRIORITY:
        case DP_RMD_METADATA_OFFER_LASTBUY_DATETIME:
        case DP_RMD_METADATA_HDCP:
        case DP_RMD_METADATA_MACROVISION:
        case DP_RMD_METADATA_AUDIO_DECRIPTION:
        case DP_RMD_METADATA_MIXSOURCE:
        case DP_RMD_METADATA_MIXCONTENTID:
        case DP_RMD_METADATA_SUBTITLE_HOH:
        /* In Java 8 Long object is instantiated. */
        case DP_RMD_METADATA_SCORE:
        case DP_RMD_METADATA_ORDERNUM:
            status = DP_RMD_STATUS_NOT_SUPPORTED;
            EPGE_ERROR_DBG(("SerializeMetadataObject: Not supported property type %d passed.",
                request_data->metadata_property_type));
            break;

        case DP_RMD_METADATA_CLASSIFICATION_ID:
        case DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION:
        case DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
        case DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE:
            status = SerializeStringProperties(env, request_data, jDescriptorObj);
            break;

        default:
            EPGE_ERROR_DBG(("SerializeMetadataObject: Unknown property type %d passed.",
                request_data->metadata_property_type));
            status = DP_RMD_STATUS_NOT_OK;
            break;
        }
    }
    EPGE_DBG(("SerializeMetadataObject: status[%d]\n", status));

    return status;
}

static CONTENT_SOURCE_TYPE GetContentSource(_in_ DP_RMD_CONTENT_SOURCE mdm_content_source)
{
    CONTENT_SOURCE_TYPE result_type = CONTENT_SOURCE_TYPE_UNDEF;

    switch (mdm_content_source)
    {
    case DP_RMD_CONTENT_SOURCE_TYPE_LTV:
        result_type = CONTENT_SOURCE_TYPE_BROADCAST_EVENT;
        break;

    case DP_RMD_CONTENT_SOURCE_TYPE_VOD:
        result_type = CONTENT_SOURCE_TYPE_VOD_ASSET;
        break;

    case DP_RMD_CONTENT_SOURCE_TYPE_PDL:
        result_type = CONTENT_SOURCE_TYPE_PDL_ASSET;
        break;

    case DP_RMD_CONTENT_SOURCE_TYPE_GROUP:
        result_type = CONTENT_SOURCE_TYPE_GROUP_ASSET;
        break;

    case DP_RMD_CONTENT_SOURCE_TYPE_PVR:
        result_type = CONTENT_SOURCE_TYPE_RECORDED_EVENT;
        break;

    case DP_RMD_CONTENT_SOURCE_TYPE_WIDGET:
    default:
        EPGE_ERROR_DBG(("GetContentSource: Unknown MDM result source type [%d] passed",
            mdm_content_source));
    }

    return result_type;
}

static LONG GetAspectRatio(_in_ DP_RMD_ASPECT_RATIO mdm_aspect_ratio)
{
    LONG aspect_ratio = TV_4_3;

    switch (mdm_aspect_ratio)
    {
    case DP_RMD_ASPECT_RATIO_4_3:
        aspect_ratio = TV_4_3;
        break;

    case DP_RMD_ASPECT_RATIO_16_9:
        aspect_ratio = TV_16_9;
        break;

    default:
        EPGE_ERROR_DBG(("GetAspectRatio: Unknown MDM aspect ratio [%d] passed",
            mdm_aspect_ratio));
    }

    return aspect_ratio;
}

static LONG GetVideoFormat(_in_ DP_RMD_CONTENT_VIDEO_FORMAT mdm_video_format)
{
    LONG video_format = VIDEO_FORMAT_INVALID;

    switch (mdm_video_format)
    {
    case DP_RMD_CONTENT_VIDEO_FORMAT_SD:
        video_format = VIDEO_FORMAT_SD;
        break;

    case DP_RMD_CONTENT_VIDEO_FORMAT_HD:
        video_format = VIDEO_FORMAT_HD;
        break;

    case DP_RMD_CONTENT_VIDEO_FORMAT_3D:
        video_format = VIDEO_FORMAT_3D;
        break;

    case DP_RMD_CONTENT_VIDEO_FORMAT_UHD_4K:
        video_format = VIDEO_FORMAT_UHD_4K;
        break;

    /* As of now from middleware we are providing the different HDR format as HDR10, HDR10+ and HLG.
     * DBS have a requirement to display HDR icon for all these formats. So we give HDR to EPG.
     * If any requirement in future to display seperate icons then add those types in EPG also.
     */
    case DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HDR10:
    case DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS:
    case DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HLG:
        video_format = VIDEO_FORMAT_UHD_HDR;
        break;

    default:
        EPGE_ERROR_DBG(("GetVideoFormat: Unknown MDM video format [%x] passed",
            mdm_video_format));
    }

    return video_format;
}

static DP_RMD_STATUS SerializeBaseContent(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_BASE_CONTENT_DATA *base_content_data)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    JNI_BASE_CONTENT_REF jni_base_content = NULLVAL;
    jstring jChannel = 0;
    jstring jProdLoc = 0;
    jstring jTitle = 0;
    jbyteArray jTempByteArray = 0;
    jstring jContentIdentifier = 0;

    /* Production Location. */
    jProdLoc = JavaStringFromCByteArray(env, base_content_data->production_location);
    SET_PERSISTENT_FLAG(env, jProdLoc);

    /* Title. */
    jTitle = JavaStringFromCByteArray(env, base_content_data->title);
    SET_PERSISTENT_FLAG(env, jTitle);

    /* Channel */
    EPGE_DBG(("SerializeBaseContent: channel_identifier: [%s]",
        base_content_data->channel_identifier));
    // TO CHECK
    jChannel = GetJavaChannelStrFromCU(env, base_content_data->channel_identifier);
    SET_PERSISTENT_FLAG(env, jChannel);

    /* ContentIdentifier */
    EPGE_DBG(("SerializeBaseContent: content_identifier: [%s]",
        base_content_data->content_identifier));
    jContentIdentifier = JavaStringFromCByteArray(env, base_content_data->content_identifier);
    SET_PERSISTENT_FLAG(env, jContentIdentifier);

    /* User Nibble. */
    jTempByteArray = JavaByteArrayFromCByteArray(env, base_content_data->user_nibbles);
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

        SerializeGroupInfo(env, NAT_GET_OBJECT(env, jni_base_content, groupInfo,
                                               "Lcom/nds/epg/metadata/GroupInfo;"),
                           base_content_data);

        status = DP_RMD_STATUS_OK;
    }
    CLEAR_PERSISTENT_FLAG(env, jProdLoc);
    CLEAR_PERSISTENT_FLAG(env, jTitle);
    CLEAR_PERSISTENT_FLAG(env, jChannel);
    CLEAR_PERSISTENT_FLAG(env, jContentIdentifier);
    CLEAR_PERSISTENT_FLAG(env, jTempByteArray);

    return status;
}

static DP_RMD_STATUS SerializeGroupInfo(_in_ NatEnv *env, _in_out_ jobject jGroupInfoObj,
    _in_ DP_RMD_BASE_CONTENT_DATA *base_content_data)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    jstring jParentGroupIdentifier = 0;
    jstring jEpisodeTitle = 0;
    JNI_GROUP_INFO_REF jni_group_info = NULLVAL;

    if (jGroupInfoObj == 0)
    {
        EPGE_ERROR_DBG(("SerializeGroupInfo: Null Parameter passed."));
        return status;
    }

    /* Episode Title. */
    jEpisodeTitle = JavaStringFromCByteArray(env, base_content_data->episode_title);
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

        status = DP_RMD_STATUS_OK;
    }
    CLEAR_PERSISTENT_FLAG(env, jEpisodeTitle);

    return status;
}

static DP_RMD_STATUS SerializeContentDRMDetails(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_CONTENT_DRM_FLAGS *drm_flags)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    jstring jCurrencySymbol = 0;
    JNI_CONTENT_DRM_DETAILS_REF jni_content_drm_details = NULLVAL;
    JNI_DRM_DETAILS_REF jni_drm_details = NULLVAL;
    jobject jDRMDetails = 0;
    jlong jPrice = { 0 };

    EPGE_DBG(("SerializeContentDRMDetails: self_handle: %u, price: %llu "
                "currency_symbol: %s rental_duration: %u is_ippv: %d "
                "is_oppv: %d is_subscription: %d is_drmFree: %d "
                "last_offer_enddatetime: %u isISU: %d",
                drm_flags->self_handle,
                drm_flags->price,
                drm_flags->currency_symbol,
                drm_flags->rental_duration,
                drm_flags->is_ippv,
                drm_flags->is_oppv,
                drm_flags->is_subscription,
                drm_flags->is_drmFree,
                drm_flags->last_offer_enddatetime,
                drm_flags->isISU));

    /* Currency Symbol. */
    jCurrencySymbol = JavaStringFromCByteArray(env, drm_flags->currency_symbol);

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

            }
        }
        else
        {
            EPGE_ERROR_DBG(("SerializeContentDRMDetails: DRMDetail object is null."));
        }

        NAT_SET_LONG_FROM_CINT(env, jni_content_drm_details, offerEndDateTime,
            (jint)drm_flags->last_offer_enddatetime);

        status = DP_RMD_STATUS_OK;
    }

    return status;
}

static DP_RMD_STATUS SerializeContentInstanceDelivery(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_CONTENT_INSTANCE_DELIVERY *content_delivery)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    JNI_CONTENT_DELIVERY_REF jni_content_delivery = NULLVAL;
    jstring jContentIdentifier = 0;
    jstring jUri = 0;
    jstring jPhysicalContentId = 0;
    jstring jKeyFileUrl = 0;
    jlong   jFileSize = {0};

    /* URI. */
    jUri = JavaStringFromCByteArray(env, content_delivery->uri);
    SET_PERSISTENT_FLAG(env, jUri);

    /* Physical Content Id. */
    jPhysicalContentId = JavaStringFromCByteArray(env, content_delivery->physical_content_id);
    SET_PERSISTENT_FLAG(env, jPhysicalContentId);

    /* Key File URL. */
    jKeyFileUrl = JavaStringFromCByteArray(env, content_delivery->keyfileurl);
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

        NAT_SET_LONG_LO(jFileSize, (jint)xuint64_t_low(&content_delivery->file_size));
        NAT_SET_LONG_HI(jFileSize, (jint)xuint64_t_high(&content_delivery->file_size));
        NAT_SET_LONG(env, jni_content_delivery, fileSize, jFileSize);

        status = DP_RMD_STATUS_OK;
    }
    else
    {
        status = DP_RMD_STATUS_NOT_OK;
    }
    CLEAR_PERSISTENT_FLAG(env, jUri);
    CLEAR_PERSISTENT_FLAG(env, jPhysicalContentId);
    CLEAR_PERSISTENT_FLAG(env, jKeyFileUrl);

    return status;
}

static DP_RMD_STATUS SerializePurchasePackets(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_PURCHASE_INFO_DETAILS *purchase_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    JNI_FECM_REF jni_fecm_data = NULLVAL;
    jbyteArray jFECMPayload = 0;
    UBYTE empty_purchase_packets[2] = {0};

    if (purchase_info->is_purchase_packet_valid == TRUE)
    {
        /* Read the purchase packets and create java byte array. */
        jFECMPayload = JavaByteArrayFromCByteArray(env, purchase_info->purchase_packet);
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
        status = DP_RMD_STATUS_OK;
    }
    else
    {
        status = DP_RMD_STATUS_NOT_OK;
    }

    return status;
}

static DP_RMD_STATUS SerializeBookingType(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_BOOKING_DETAILS *booking_details)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_integer = NULLVAL;
    ULONG booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    booking_type = (ULONG)MapBookingInfoBookingType(booking_details);

    jni_integer = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_integer != NULLVAL)
    {
        NAT_SET_INT(env, jni_integer, value, booking_type);
        status = DP_RMD_STATUS_OK;
    }
    else
    {
        status = DP_RMD_STATUS_NOT_OK;
    }

    return status;
}

static DP_RMD_STATUS SerializeRecordStatus(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_RECORD_DETAILS *record_details)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_integer = NULLVAL;
    XTV_EVENT_RECORD_STATUS record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;

    record_status = MapRecordDetailsRecordStatus(record_details);

    jni_integer = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_integer != NULLVAL)
    {
        NAT_SET_INT(env, jni_integer, value, record_status);
        status = DP_RMD_STATUS_OK;
    }
    else
    {
        status = DP_RMD_STATUS_NOT_OK;
    }

    return status;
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

static EVENT_CONTENT_TYPE MapIPContentType(_in_ ULONG mdm_content_type)
{
    EVENT_CONTENT_TYPE content_type = CONTENT_TYPE_NONE;

    switch (mdm_content_type)
    {
        case DP_RMD_PDL_CONTENT_TYPE_REGULAR_VIDEO:
            content_type = CONTENT_TYPE_MOVIE;
            break;
        case DP_RMD_PDL_CONTENT_TYPE_HELP_VIDEO:
            content_type = CONTENT_TYPE_HELP_VIDEO;
            break;
        case DP_RMD_PDL_CONTENT_TYPE_MARKETING_VIDEO:
            content_type = CONTENT_TYPE_MARKETING_VIDEO;
            break;
        case DP_RMD_PDL_CONTENT_TYPE_TRAILER_VIDEO:
            content_type = CONTENT_TYPE_TRAILERS;
            break;
        default:
            break;
    }

    EPGE_DBG(("MapIPContentType: mdm_content_type: [%x] content_type: [%x]",
        mdm_content_type, content_type));
    return content_type;
}

static XTV_BOOKING_TYPE MapBookingInfoBookingType(_in_ DP_RMD_BOOKING_DETAILS *booking_details)
{
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    switch (booking_details->base_type)
    {
        case DP_RMD_BASE_TYPE_TIMER:
            if ((booking_details->booking_type == DP_RMD_BOOKING_TYPE_RECORD) &&
                ((booking_details->booking_source == DP_RMD_BOOKING_SOURCE_USER) ||
                (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_TIME_BASED_SIGNUP)))
            {
                booking_type = XTV_BOOKING_TYPE_MANUAL_RECORD;
            }
            break;

        case DP_RMD_BASE_TYPE_DOWNLOAD:
            if (booking_details->booking_type == DP_RMD_BOOKING_TYPE_DOWNLOAD)
            {
                if (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_USER)
                {
                    booking_type = XTV_BOOKING_TYPE_CONTENT_DOWNLOAD;
                }
                else if (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_REMOTE)
                {
                    booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD;
                }
            }
            break;

        case DP_RMD_BASE_TYPE_EPG:
            if (booking_details->booking_type == DP_RMD_BOOKING_TYPE_RECORD)
            {
                if (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_USER)
                {
                    booking_type = XTV_BOOKING_TYPE_SCHEDULE_RECORD;
                }
                else if (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_REMOTE)
                {
                    booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD;
                }
                else if (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_SERIES_SIGNUP)
                {
                    booking_type = XTV_BOOKING_TYPE_SERIES;
                }
                else if (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_PUSH_SIGNUP)
                {
                    booking_type = XTV_BOOKING_TYPE_XPUSH;
                }
            }
            else if (booking_details->booking_type == DP_RMD_BOOKING_TYPE_REMINDER)
            {
                if (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_USER)
                {
                    booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
                }
                else if (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_REMOTE)
                {
                    booking_type = XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND;
                }
            }
            break;

        case DP_RMD_BASE_TYPE_AUTOTUNE:
            if (booking_details->booking_type == DP_RMD_BOOKING_TYPE_REMINDER)
            {
                if (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_USER)
                {
                    booking_type = XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND;
                }
            }
            break;

        default:
            if (booking_details->booking_type == DP_RMD_BOOKING_TYPE_RECORD)
            {
                if (booking_details->booking_source == DP_RMD_BOOKING_SOURCE_PUSH_SIGNUP)
                {
                    booking_type = XTV_BOOKING_TYPE_XPUSH;
                }
            }
            break;
    }

    return booking_type;
}

static XTV_EVENT_RECORD_STATUS MapRecordDetailsRecordStatus(
    _in_ DP_RMD_RECORD_DETAILS *record_details)
{
    XTV_EVENT_RECORD_STATUS record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;

    switch (record_details->record_status)
    {
        case DP_RMD_RECORD_STATUS_BOOKED:
        case DP_RMD_RECORD_STATUS_STARTING:
            if (record_details->content_status == DP_RMD_CONTENT_STATUS_NO_CONTENT)
            {
                record_status = XTV_EVENT_RECORD_STATUS_RECORD;
            }
            else if (record_details->content_status == DP_RMD_CONTENT_STATUS_ALL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
            }
            else if (record_details->content_status == DP_RMD_CONTENT_STATUS_PARTIAL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
            }
            break;

        case DP_RMD_RECORD_STATUS_RECORDING:
        case DP_RMD_RECORD_STATUS_STOPPING:
            if (record_details->content_status == DP_RMD_CONTENT_STATUS_ALL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_RECORDING;
            }
            else if (record_details->content_status == DP_RMD_CONTENT_STATUS_PARTIAL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDING;
            }
            break;

        case DP_RMD_RECORD_STATUS_FINISHED:
            if (record_details->content_status == DP_RMD_CONTENT_STATUS_ALL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
            }
            else if (record_details->content_status == DP_RMD_CONTENT_STATUS_PARTIAL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
            }
            break;

        case DP_RMD_RECORD_STATUS_SUSPENDED:
            if (record_details->content_status == DP_RMD_CONTENT_STATUS_NO_CONTENT)
            {
                record_status = XTV_EVENT_RECORD_STATUS_FAILED;
            }
            else if (record_details->content_status == DP_RMD_CONTENT_STATUS_PARTIAL)
            {
                record_status = XTV_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
            }
            break;

        case DP_RMD_RECORD_STATUS_FAILED:
            record_status = XTV_EVENT_RECORD_STATUS_FAILED;
            break;

        default:
            break;
    }

    return record_status;
}

static DP_RMD_STATUS PopulateMetadataList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ jint jPropertyType,
    _in_ DP_RMD_DATA *request_data, _in_out_ jobjectArray jMetadataListObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;

    EPGE_DBG(("jPropertyType: %d num_of_dataset: %d", jPropertyType, num_of_dataset));

    switch (jPropertyType)
    {
    case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
        status = SerializeSubtitleLangList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case DP_RMD_METADATA_KEYWORDS_LIST:
        status = SerializeKeywordsList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case DP_RMD_METADATA_AWARDS_LIST:
        status = SerializeAwardsInfoList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
        status = SerializeCriticsReviewList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case DP_RMD_METADATA_AUDIO_LANG_LIST:
        status = SerializeAudioLangList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case DP_RMD_METADATA_CREDITLIST:
        status = SerializeCreditList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;

    case DP_RMD_METADATA_CREDIT_MEDIALIST:
    case DP_RMD_METADATA_CLASSIFICATION_MEDIALIST:
    case DP_RMD_METADATA_MEDIA_INFO_LIST:
        status = SerializeMediaList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case DP_RMD_METADATA_GENRE_LIST:
        status = SerializeGenreList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case DP_RMD_METADATA_RELATED_MATERIAL_LIST:
        status = SerializeRelatedMaterialList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    case DP_RMD_METADATA_EXTENDED_DESCRIPTION:
        status = SerializeExtendedDescriptionList(env, num_of_dataset,
            num_of_entry_per_dataset, request_data, jMetadataListObj);
        break;
    default:
        EPGE_ERROR_DBG(("PopulateMetadataList: Unknown property type."));
        status = DP_RMD_STATUS_NOT_OK;
        break;
    }

    EPGE_DBG(("PopulateMetadataList: return status: [%d]", status));
    return status;
}

static DP_RMD_STATUS SerializeCreditList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jCreditListObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    jobject jCreditObj = 0;
    JNI_CREDIT_REF jni_credit = NULLVAL;
    ULONG dataset_idx = 0;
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

        /* Person Title. */
        jPersonName = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.credit.person_title);
        SET_PERSISTENT_FLAG(env, jPersonName);

        /* Person Given Name. */
        jPersonGivenName = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.credit.person_given_name);
        SET_PERSISTENT_FLAG(env, jPersonGivenName);

        /* Person Family Name. */
        jPersonFamilyName = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.credit.person_family_name);
        SET_PERSISTENT_FLAG(env, jPersonFamilyName);

        /* Person Organisation Name. */
        jPersonOrganisationName = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.credit.organisation);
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
                NAT_SET_INT(env, jni_credit, creditType,
                    request_data[dataset_idx].request_data_ptr.credit.classification);
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }
        }
        else
        {
            status = DP_RMD_STATUS_NOT_OK;
        }
        CLEAR_PERSISTENT_FLAG(env, jPersonName);
        CLEAR_PERSISTENT_FLAG(env, jPersonGivenName);
        CLEAR_PERSISTENT_FLAG(env, jPersonFamilyName);
        CLEAR_PERSISTENT_FLAG(env, jPersonOrganisationName);

        if (status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static DP_RMD_STATUS SerializeMediaList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jMediaListObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    jobject jMediaObj = 0;
    JNI_MEDIA_REF jni_media = NULLVAL;
    ULONG dataset_idx = 0;
    jstring jUri = 0;

    /* For media list num_of_dataset can be greater than 1 also but
       num_of_entry_per_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        /* Get the object at the index specified by dataset_idx. */
        jMediaObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jMediaListObj, dataset_idx);

        /* URI. */
        jUri = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.media.uri);

        if (jMediaObj != 0)
        {
            jni_media = (JNI_MEDIA_REF)NAT_GET_OBJREF(env, jMediaObj);
            if (jni_media != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_media, uri, NAT_SIG_JSTRING, jUri);
                NAT_SET_INT(env, jni_media, mediaType,
                    (jint)request_data[dataset_idx].request_data_ptr.media.media_type);

                NAT_SET_LONG_FROM_CINT(env, jni_media, selfHandle,
                    (jint)request_data[dataset_idx].request_data_ptr.media.self_handle);
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }
        }
        else
        {
            status = DP_RMD_STATUS_NOT_OK;
        }

        if (status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static DP_RMD_STATUS SerializeGenreList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jGenreListObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    jobject jGenreObj = 0;
    JNI_GENRE_REF jni_genre = NULLVAL;
    ULONG dataset_idx = 0;
    UBYTE content_genre = 0;
    jstring jGenreName = 0;

    /* For genre list num_of_dataset can be greater than 1 also but
       num_of_entry_per_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        /* Get the object at the index specified by dataset_idx. */
        jGenreObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jGenreListObj, dataset_idx);

        jGenreName = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.content_genre.genre_name);
        if (jGenreObj != 0)
        {
            jni_genre = (JNI_GENRE_REF)NAT_GET_OBJREF(env, jGenreObj);

            if (jni_genre != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_genre, name, NAT_SIG_JSTRING, jGenreName);

                if ((request_data[dataset_idx].request_data_ptr.content_genre.genre !=
                        DP_RMD_INVALID_GENRE_VALUE) &&
                    (request_data[dataset_idx].request_data_ptr.content_genre.sub_genre !=
                        DP_RMD_INVALID_SUB_GENRE_VALUE))
                {
                    /* Because of EventCategory limitation only 1 nibble is provided to application.
                       Need to enhance this native implementation. */
                    content_genre = (((request_data[dataset_idx].request_data_ptr.content_genre.genre) & 0x0000000F) << 4) |
                        (request_data[dataset_idx].request_data_ptr.content_genre.sub_genre & 0x0000000F);
                    NATSI_SerialiseGenericEventCategoryImplObj(env,
                                                               NAT_GET_OBJECT(env, jni_genre,
                                                                              evtCategory,
                                                                              "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                               &content_genre);
                }
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }
        }
        else
        {
            status = DP_RMD_STATUS_NOT_OK;
        }

        if (status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static DP_RMD_STATUS SerializeRelatedMaterialList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jMaterialListObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    JNI_RELATED_MATERIAL_REF jni_related_material = NULLVAL;
    jstring jContentIdentifier = 0;
    jobject jMaterialObj = 0;
    ULONG dataset_idx = 0;

    /* For related material list num_of_dataset can be greater than 1 also but
       num_of_entry_per_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        /* Get the object at the index specified by dataset_idx. */
        jMaterialObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jMaterialListObj, dataset_idx);

        if (jMaterialObj != 0)
        {
            jni_related_material =
                (JNI_RELATED_MATERIAL_REF)NAT_GET_OBJREF(env, jMaterialObj);

            /* ContentIdentifier */
            EPGE_DBG(("SerializeRelatedMaterialList: content_identifier: [%s]",
                request_data[dataset_idx].request_data_ptr.material.content_identifier));
            jContentIdentifier = JavaStringFromCByteArray(env,
                request_data[dataset_idx].request_data_ptr.material.content_identifier);

            if (jni_related_material != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_related_material, contentIdentifier, NAT_SIG_JSTRING, jContentIdentifier);
                NAT_SET_INT(env, jni_related_material, materialContentType,
                    (jint)request_data[dataset_idx].request_data_ptr.material.content_type);

                NAT_SET_INT(env, jni_related_material, materialClassificationType,
                    (jint)request_data[dataset_idx].request_data_ptr.material.classification_type);
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }
        }
        else
        {
            status = DP_RMD_STATUS_NOT_OK;
        }

        if (status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS SerializeExtendedDescriptionList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jExtendedDescListObj)

{
    STATUS status = DP_RMD_STATUS_OK;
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
            jExtendedKey = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_key);
            SET_PERSISTENT_FLAG(env, jExtendedKey);

            /* Extended Value. */
            jExtendedValue = JavaStringFromCByteArray(env,request_data[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_handle);
            SET_PERSISTENT_FLAG(env, jExtendedValue);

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
                    status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }
            CLEAR_PERSISTENT_FLAG(env, jExtendedKey);
            CLEAR_PERSISTENT_FLAG(env, jExtendedValue);

            if (status != DP_RMD_STATUS_OK)
            {
                break;
            }
        }

        if (status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static DP_RMD_STATUS SerializeSubtitleLangList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jSubtitleLangListObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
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
            jSubLang = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.p_subtitle_lang[dataentry_idx]);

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
                    status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }

            if (status != DP_RMD_STATUS_OK)
            {
                break;
            }
        }

        if (status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static DP_RMD_STATUS SerializeKeywordsList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jKeywordsListObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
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
            jKeyword = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.p_keywords[dataentry_idx]);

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
                    status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }

            if (status != DP_RMD_STATUS_OK)
            {
                break;
            }
        }

        if (status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static DP_RMD_STATUS SerializeAwardsInfoList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jAwardInfoListObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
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
            jAwardInfo = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.p_awards_info[dataentry_idx]);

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
                    status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }

            if (status != DP_RMD_STATUS_OK)
            {
                break;
            }
        }

        if (status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static DP_RMD_STATUS SerializeCriticsReviewList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jCriticsReviewListObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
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
            jCriticsReview = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.p_critics_review[dataentry_idx]);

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
                    status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }

            if (status != DP_RMD_STATUS_OK)
            {
                break;
            }
        }

        if (status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static DP_RMD_STATUS SerializeAudioLangList(_in_ NatEnv *env, _in_ ULONG num_of_dataset,
    _in_ ULONG num_of_entry_per_dataset, _in_ DP_RMD_DATA *request_data,
    _in_out_ jobjectArray jAudioLangListObj)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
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
            jAudioLang = JavaStringFromCByteArray(env, request_data[dataset_idx].request_data_ptr.p_audio_lang[dataentry_idx]);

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
                    status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }

            if (status != DP_RMD_STATUS_OK)
            {
                break;
            }
        }

        if (status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return status;
}

static STATUS DeSerializeIntegerPropertyArray(_in_ NatEnv *env,
    _in_ jintArray jParamArray, _out_ u16 *params_len,
    _out_ DP_RMD_METADATA_PROPERTIES **integer_params_array)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_METADATA_PROPERTIES *param_array = NULL;
    jint *jPropTypeArray = NULL;
    USHORT length = 0;
    USHORT count = 0;

    if (jParamArray != 0)
    {
        length = (USHORT)NAT_GET_ARRAY_LEN(env, jParamArray);
        jPropTypeArray = (jint *)NAT_GET_INTARRAY_ELEMENTS(env, jParamArray);

        if (jPropTypeArray != NULL && length > 0)
        {
            param_array =
                (DP_RMD_METADATA_PROPERTIES *)
                    DP_Malloc(length * sizeof(DP_RMD_METADATA_PROPERTIES));

            if (param_array != NULL)
            {
                memset(param_array, 0, (length * sizeof(DP_RMD_METADATA_PROPERTIES)));
                for (count = 0; count < length; count++)
                {
                    param_array[count] = (DP_RMD_METADATA_PROPERTIES)jPropTypeArray[count];
                }
                status = DP_RMD_STATUS_OK;
            }
            else
            {
                EPGE_ERROR_DBG(("DeSerializeIntegerPropertyArray: Malloc failed."));
                status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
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

    if (status == DP_RMD_STATUS_OK)
    {
        *integer_params_array = param_array;
        *params_len = length;
    }
    else
    {
        DP_Free(param_array);
        param_array = NULL;
    }

    return status;
}

static STATUS DeSerializeStringPropertyArray(_in_ NatEnv *env,
    _in_ jobjectArray jParamArray, _out_ u16 *params_len,
    _out_ UBYTE ***params_array)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    UBYTE **param_array = NULL;
    jobject jPropName = 0;
    USHORT length = 0;
    USHORT count = 0;

    if (jParamArray == 0)
    {
        return status;
    }

    length = (u16)NAT_GET_ARRAY_LEN(env, jParamArray);

    param_array = (UBYTE **)DP_Malloc(sizeof(UBYTE *) * (length));
    if (param_array != NULL)
    {
        memset(param_array, 0, (sizeof(UBYTE *) * (length)));
        for (count = 0; count < length; count++)
        {
            jPropName = NAT_GET_OBJECTARRAY_ELEMENT(env, jParamArray, count);
            if (jPropName != 0)
            {
                param_array[count] =
                    (UBYTE *)DP_Malloc(sizeof(UBYTE) * DP_RMD_MAX_STRING_LEN);
                if (param_array[count] != NULL)
                {
                    memset(param_array[count], 0,
                        (sizeof(UBYTE) * DP_RMD_MAX_STRING_LEN));
                    JavaStringToUTF8ByteArray(env, jPropName,
                        param_array[count], DP_RMD_MAX_STRING_LEN);
                    EPGE_DBG(("DeSerializeStringPropertyArray: param_array[%d]: [%s]",
                        count, param_array[count]));
                    status = DP_RMD_STATUS_OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("DeSerializeStringPropertyArray: Malloc failed."));
                    status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
                    break;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("DeSerializeStringPropertyArray: Null property name failed."));
                status = DP_RMD_STATUS_NOT_OK;
                break;
            }
        } /* end for() */
    }
    else
    {
        EPGE_ERROR_DBG(("DeSerializeStringPropertyArray: DP_Malloc() failed"));
        status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
    }

    if (status == DP_RMD_STATUS_OK)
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
                    DP_Free(param_array[count]);
                    param_array[count] = NULL;
                }
            }
            DP_Free(param_array);
            param_array = NULL;
        }
    }

    return status;
}

static STATUS SerializeBaseClassification(_in_ NatEnv *env, _in_out_ jobject jMetadataObj,
    _in_ DP_RMD_BASE_CLASSIFICATION *p_classification_details)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    jstring jClassificationKey = 0;
    jstring jClassificationName = 0;
    jstring jClassificationShortName = 0;
    jstring jRecAttributes = 0;
    JNI_CLASSIFICATION_REF jni_base_classification = NULLVAL;

    /* Classification Name. */
    jClassificationName = JavaStringFromCByteArray(env, p_classification_details->classification_name);
    SET_PERSISTENT_FLAG(env, jClassificationName);

    /* Short Name. */
    jClassificationShortName = JavaStringFromCByteArray(env, p_classification_details->short_name);
    SET_PERSISTENT_FLAG(env, jClassificationShortName);

    /* Classification Key. */
    jClassificationKey = JavaStringFromCByteArray(env, p_classification_details->classification_key);
    SET_PERSISTENT_FLAG(env, jClassificationKey);

    /* Classification Rec Attributes. */
    jRecAttributes = JavaStringFromCByteArray(env, p_classification_details->recommend_attributes);
    SET_PERSISTENT_FLAG(env, jRecAttributes);

    jni_base_classification = (JNI_CLASSIFICATION_REF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_base_classification != NULLVAL)
    {
        NAT_SET_OBJECT(env, jni_base_classification, classificationName, NAT_SIG_JSTRING, jClassificationName);
        NAT_SET_OBJECT(env, jni_base_classification, shortClassificationName, NAT_SIG_JSTRING, jClassificationShortName);
        NAT_SET_OBJECT(env, jni_base_classification, classificationKey, NAT_SIG_JSTRING, jClassificationKey);
        NAT_SET_OBJECT(env, jni_base_classification, recAttributes, NAT_SIG_JSTRING, jRecAttributes);

        NAT_SET_INT(env, jni_base_classification, classificationType,
                    (jint)p_classification_details->classification_type);

        /* MDM provides parental rating as a structure. At present there is no requirement
           of providing the complete structure to application. Hence only the
           interger value is extracted and returned to application. */
        NAT_SET_INT(env, jni_base_classification, parentalRating,
                        (jint)p_classification_details->parental_rating_info.parental_rating);

        NAT_SET_BOOLEAN(env, jni_base_classification, isAdult, p_classification_details->is_adult);
        NAT_SET_BOOLEAN(env, jni_base_classification, isHidden, p_classification_details->hidden);
        NAT_SET_BOOLEAN(env, jni_base_classification, isDefault,
                        p_classification_details->default_peer_classification);

        NAT_SET_LONG_FROM_CINT(env, jni_base_classification, selfHandle,
            (jint)p_classification_details->self_handle);

        status = DP_RMD_STATUS_OK;
    }
    CLEAR_PERSISTENT_FLAG(env, jClassificationKey);
    CLEAR_PERSISTENT_FLAG(env, jClassificationName);
    CLEAR_PERSISTENT_FLAG(env, jClassificationShortName);
    CLEAR_PERSISTENT_FLAG(env, jRecAttributes);

    return status;
}

static STATUS InitPropertyData(
                    _in_         DP_RMD_METADATA_PROPERTIES         property_type,
                    _in_out_     DP_RMD_DATA *                    request_data)
{
    static DP_RMD_64BIT_UINT     long_req_data = {0,};
    static ULONG                 integer_data = 0;
    static BOOLEAN               boolean_data = FALSE;
    static xuint64_t             double_long_data = {0, };
    STATUS                       status = DP_RMD_STATUS_OK;

    /* As these are static fields, hence initialize it every time. */
    long_req_data.msb = 0;
    long_req_data.lsb = 0;

    memset(&double_long_data, 0, sizeof(xuint64_t));
    integer_data = 0;
    boolean_data = FALSE;

    EPGE_DBG(("InitPropertyData: property_type: [%d]", property_type));
    request_data->metadata_property_type = property_type;

    /* Allocate memory corresponding to the property type passed. Pass
       the pointer to MDM for data to be filled. After Serializing,
       release the allocated memory. */
    switch (property_type)
    {
        case DP_RMD_METADATA_SYNOPSIS:
        case DP_RMD_METADATA_SHORT_SYNOPSIS:
        case DP_RMD_METADATA_LONG_SYNOPSIS:
        case DP_RMD_METADATA_MARKETING_MSG:
        case DP_RMD_METADATA_BROADCASTER:
        case DP_RMD_METADATA_LOCATOR:
        case DP_RMD_METADATA_COLLAPSING_LOCATOR:
        case DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION:
        case DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
        case DP_RMD_METADATA_OFFER_FECM:
        case DP_RMD_METADATA_CONTENT_URI:
        case DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE:
        case DP_RMD_METADATA_OFFER_NAME:
        case DP_RMD_METADATA_OBJECT_ID:
        case DP_RMD_METADATA_CHANNEL_NAME:
        case DP_RMD_METADATA_DISK_QUOTA_NAME:
        /* For this property, engine will get the string from MDM and parse it
           to extract the frequency and the same is returned to EPG. */
        case DP_RMD_METADATA_SIGNUP_CRID_INFO:
        case DP_RMD_METADATA_OPPV_OPCODE:
        case DP_RMD_METADATA_VOD_ASSET_PROVIDER_NAME:
        case DP_RMD_METADATA_FRIENDLY_NAME:

        case DP_RMD_METADATA_PDL_ASSET_ID:
        case DP_RMD_METADATA_PDL_CATALOGUE_ID:
        case DP_RMD_METADATA_PDL_GROUP_ID:
        case DP_RMD_METADATA_PROGRAM_ID:
        case DP_RMD_METADATA_CLASSIFICATION_ID:
            /* Memory will be allocated by CMDC */
            break;

        case DP_RMD_METADATA_COPY_PROTECTION:
        case DP_RMD_METADATA_SCORE:
        case DP_RMD_METADATA_ORDERNUM:
        case DP_RMD_METADATA_CONTENT_USAGE:
        case DP_RMD_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
        case DP_RMD_METADATA_OFFER_PRIORITY:
        case DP_RMD_METADATA_CHANNEL_NUMBER:
        case DP_RMD_METADATA_RECORD_EXCEPTION_CODE:
        case DP_RMD_METADATA_CONTENT_STATUS:
        case DP_RMD_METADATA_REMINDER_STATUS:
        case DP_RMD_METADATA_DOWNLOAD_STATUS:
        case DP_RMD_METADATA_DOWNLOAD_EXCEPTION_CODE:
        case DP_RMD_METADATA_RECORDED_START_DATE_TIME:
        case DP_RMD_METADATA_BOOKING_TIME:
        case DP_RMD_METADATA_RECORDED_DURATION:
        case DP_RMD_METADATA_DISK_ESTIMATED_SIZE:
        case DP_RMD_METADATA_SERVICE_TYPE:
        case DP_RMD_METADATA_PDL_CONTENT_TYPE:
        case DP_RMD_METADATA_OFFER_LASTBUY_DATETIME:
#ifdef ENABLE_FEATURE_VOD_PHASE3
        case DP_RMD_PROPERTY_CONTENT_AVAILABILITY_FLAGS:
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
            request_data->request_data_ptr.p_extended_content_data = (void *)&integer_data;
            break;

        case DP_RMD_METADATA_RECORD_SIZE:
        case DP_RMD_METADATA_LAST_PLAYBACK_POSITION:
            request_data->request_data_ptr.p_extended_content_data =
                (void *)&double_long_data;
            break;

        case DP_RMD_METADATA_HDCP:
        case DP_RMD_METADATA_MACROVISION:
        case DP_RMD_METADATA_AUDIO_DECRIPTION:
        case DP_RMD_METADATA_MIXSOURCE:
        case DP_RMD_METADATA_MIXCONTENTID:
        case DP_RMD_METADATA_SUBTITLE_HOH:
        case DP_RMD_METADATA_CLASSIFICATION_LEAF_INFORMATION:
        case DP_RMD_METADATA_RESTRICTED_FLAG:
        case DP_RMD_METADATA_PLAYING_FLAG:
        case DP_RMD_METADATA_KEEP_FLAG:
        case DP_RMD_METADATA_LOCKED_FLAG:
        case DP_RMD_METADATA_VIEWED_FLAG:
        case DP_RMD_METADATA_PLAYBACK_AVAILABLE_STATUS:
        case DP_RMD_METADATA_IS_FULLY_VIEWED:
#ifdef FEATURE_HEP_BILL_ON_VIEW
        case DP_RMD_METADATA_IS_HEP_PURCHASED:
#endif
            request_data->request_data_ptr.p_extended_content_data = (void *)&boolean_data;
            break;

        case DP_RMD_METADATA_BASE_CONTENT_DATA:
        case DP_RMD_METADATA_PURCHASE_INFO:
        case DP_RMD_METADATA_CATALOGUE_ID:
        case DP_RMD_METADATA_BOOKING_TYPE:
        case DP_RMD_METADATA_RECORD_STATUS:
        case DP_RMD_METADATA_DRM_FLAGS:
        case DP_RMD_METADATA_CONTENT_ID_EXPIRY:
        case DP_RMD_METADATA_SERIES_ID_EXPIRY:
        case DP_RMD_METADATA_BASE_OFFER:
        case DP_RMD_METADATA_OFFER_DRM_FLAGS:
        case DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY:
            break;
        case DP_RMD_METADATA_BASE_CLASSIFICATION:
            memset(&request_data->request_data_ptr.classification_details,
                0, (sizeof(DP_RMD_BASE_CLASSIFICATION)));
        break;

        default:
            EPGE_ERROR_DBG(("InitPropertyData: Unknown property type[%d] passed.", property_type));
            status = DP_RMD_STATUS_NOT_OK;
            break;
    }
    return status;
}

static void FreeMetadataResource(
                _in_ DP_RMD_DATA *    data_list,
                _in_ ULONG             num_of_dataset,
                _in_ ULONG             num_of_entry_per_dataset,
                _in_ jint             jPropertyType)
{
    ULONG dataset_idx = 0;
    ULONG dataentry_idx = 0;

    switch (jPropertyType)
    {
        case DP_RMD_METADATA_BASE_CONTENT_DATA:
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                if (NULL != data_list[dataset_idx].request_data_ptr.base_content_data.production_location)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.production_location);
                    data_list[dataset_idx].request_data_ptr.base_content_data.production_location = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.base_content_data.title)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.title);
                    data_list[dataset_idx].request_data_ptr.base_content_data.title = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.base_content_data.episode_title)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.episode_title);
                    data_list[dataset_idx].request_data_ptr.base_content_data.episode_title = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.base_content_data.content_identifier)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.content_identifier);
                    data_list[dataset_idx].request_data_ptr.base_content_data.content_identifier = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.base_content_data.channel_identifier)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.channel_identifier);
                    data_list[dataset_idx].request_data_ptr.base_content_data.channel_identifier = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.base_content_data.parent_group_identifier)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.parent_group_identifier);
                    data_list[dataset_idx].request_data_ptr.base_content_data.parent_group_identifier = NULL;
                }
            }
            break;

        case DP_RMD_METADATA_SYNOPSIS:
        case DP_RMD_METADATA_SHORT_SYNOPSIS:
        case DP_RMD_METADATA_LONG_SYNOPSIS:
        case DP_RMD_METADATA_MARKETING_MSG:
        case DP_RMD_METADATA_BROADCASTER:
        case DP_RMD_METADATA_LOCATOR:
        case DP_RMD_METADATA_COLLAPSING_LOCATOR:
        case DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION:
        case DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
        case DP_RMD_METADATA_OFFER_FECM:
        case DP_RMD_METADATA_CONTENT_URI:
        case DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE:
        case DP_RMD_METADATA_OFFER_NAME:
        case DP_RMD_METADATA_OBJECT_ID:
        case DP_RMD_METADATA_CHANNEL_NAME:
        case DP_RMD_METADATA_DISK_QUOTA_NAME:
        /* For this property, engine will get the string from MDM and parse it
           to extract the frequency and the same is returned to EPG. */
        case DP_RMD_METADATA_SIGNUP_CRID_INFO:
        case DP_RMD_METADATA_OPPV_OPCODE:
        case DP_RMD_METADATA_VOD_ASSET_PROVIDER_NAME:
        case DP_RMD_METADATA_FRIENDLY_NAME:

        case DP_RMD_METADATA_CLASSIFICATION_ID:
        case DP_RMD_METADATA_PDL_ASSET_ID:
        case DP_RMD_METADATA_PDL_CATALOGUE_ID:
        case DP_RMD_METADATA_PDL_GROUP_ID:
        case DP_RMD_METADATA_PROGRAM_ID:
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                if (data_list[dataset_idx].request_data_ptr.p_extended_content_data != NULL)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.p_extended_content_data);
                    data_list[dataset_idx].request_data_ptr.p_extended_content_data = NULL;
                }
            }
            break;

        case DP_RMD_METADATA_PURCHASE_INFO:
            if (data_list[dataset_idx].request_data_ptr.purchase_info.purchase_packet != NULL)
            {
                DP_Free(data_list[dataset_idx].request_data_ptr.purchase_info.purchase_packet);
                data_list[dataset_idx].request_data_ptr.purchase_info.purchase_packet = NULL;
            }
            break;

        case DP_RMD_METADATA_CATALOGUE_ID:
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                if (NULL != data_list[dataset_idx].request_data_ptr.catalogue_id.catalogue_id)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.catalogue_id.catalogue_id);
                    data_list[dataset_idx].request_data_ptr.catalogue_id.catalogue_id = NULL;
                }
            }
            break;

        case DP_RMD_METADATA_OFFER_DRM_FLAGS:
        case DP_RMD_METADATA_BOOKING_TYPE:
        case DP_RMD_METADATA_RECORD_STATUS:
        case DP_RMD_METADATA_DRM_FLAGS:
            break;

        case DP_RMD_METADATA_BASE_OFFER:
            if (NULL != data_list[0].request_data_ptr.offer.offer_description)
            {
                DP_Free(data_list[0].request_data_ptr.offer.offer_description);
                data_list[0].request_data_ptr.offer.offer_description = NULL;
            }
            break;

        case DP_RMD_METADATA_BASE_CLASSIFICATION:
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                if (NULL != data_list[dataset_idx].request_data_ptr.classification_details.classification_name)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.classification_details.classification_name);
                    data_list[dataset_idx].request_data_ptr.classification_details.classification_name = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.classification_details.classification_key)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.classification_details.classification_key);
                    data_list[dataset_idx].request_data_ptr.classification_details.classification_key = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.classification_details.short_name)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.classification_details.short_name);
                    data_list[dataset_idx].request_data_ptr.classification_details.short_name = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.classification_details.recommend_attributes)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.classification_details.recommend_attributes);
                    data_list[dataset_idx].request_data_ptr.classification_details.recommend_attributes = NULL;
                }
            }
            break;

        case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
        case DP_RMD_METADATA_KEYWORDS_LIST:
        case DP_RMD_METADATA_AWARDS_LIST:
        case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
        case DP_RMD_METADATA_AUDIO_LANG_LIST:
        {
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
                {
                    if (NULL != data_list[dataset_idx].request_data_ptr.p_awards_info)
                    {
                        if (NULL != (data_list[dataset_idx].request_data_ptr.p_awards_info[dataentry_idx]))
                        {
                            DP_Free(data_list[dataset_idx].request_data_ptr.p_awards_info[dataentry_idx]);
                            data_list[dataset_idx].request_data_ptr.p_awards_info[dataentry_idx] = NULL;
                        }
                    }
                }
                DP_Free(data_list[dataset_idx].request_data_ptr.p_awards_info);
                data_list[dataset_idx].request_data_ptr.p_awards_info = NULL;
            }
        }
        break;

        case DP_RMD_METADATA_CREDITLIST:
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                if (NULL != data_list[dataset_idx].request_data_ptr.credit.person_title)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.credit.person_title);
                    data_list[dataset_idx].request_data_ptr.credit.person_title = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.credit.person_given_name)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.credit.person_given_name);
                    data_list[dataset_idx].request_data_ptr.credit.person_given_name = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.credit.person_family_name)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.credit.person_family_name);
                    data_list[dataset_idx].request_data_ptr.credit.person_family_name = NULL;
                }
                if (NULL != data_list[dataset_idx].request_data_ptr.credit.organisation)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.credit.organisation);
                    data_list[dataset_idx].request_data_ptr.credit.organisation = NULL;
                }
            }
            break;

        case DP_RMD_METADATA_CREDIT_MEDIALIST:
        case DP_RMD_METADATA_CLASSIFICATION_MEDIALIST:
        case DP_RMD_METADATA_MEDIA_INFO_LIST:
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                if (NULL != data_list[dataset_idx].request_data_ptr.media.uri)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.media.uri);
                    data_list[dataset_idx].request_data_ptr.media.uri = NULL;
                }
            }
            break;

        case DP_RMD_METADATA_GENRE_LIST:
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                if (NULL != data_list[dataset_idx].request_data_ptr.content_genre.genre_name)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.content_genre.genre_name);
                    data_list[dataset_idx].request_data_ptr.content_genre.genre_name = NULL;
                }
            }
            break;

        case DP_RMD_METADATA_RELATED_MATERIAL_LIST:
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                if (NULL != data_list[dataset_idx].request_data_ptr.material.content_identifier)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.material.content_identifier);
                    data_list[dataset_idx].request_data_ptr.material.content_identifier = NULL;
                }
            }
            break;

        case DP_RMD_METADATA_EXTENDED_DESCRIPTION:
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
                {
                    if (NULL != data_list[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_key)
                    {
                        DP_Free(data_list[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_key);
                        data_list[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_key = NULL;
                    }

                    if (NULL != data_list[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_handle)
                    {
                        DP_Free(data_list[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_handle);
                        (data_list[dataset_idx].request_data_ptr.p_extended_desc_data[dataentry_idx].desc_handle) = NULL;
                    }
                }
                DP_Free(data_list[dataset_idx].request_data_ptr.p_extended_desc_data);
                data_list[dataset_idx].request_data_ptr.p_extended_desc_data = NULL;
            }
            break;

        case DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY:
        {
            if (NULL != data_list[dataset_idx].request_data_ptr.content_instance.instance_identifier)
            {
                DP_Free(data_list[dataset_idx].request_data_ptr.content_instance.instance_identifier);
                data_list[dataset_idx].request_data_ptr.content_instance.instance_identifier = NULL;
            }
            if (NULL != data_list[dataset_idx].request_data_ptr.content_instance.uri)
            {
                DP_Free(data_list[dataset_idx].request_data_ptr.content_instance.uri);
                data_list[dataset_idx].request_data_ptr.content_instance.uri = NULL;
            }
            if (NULL != data_list[dataset_idx].request_data_ptr.content_instance.physical_content_id)
            {
                DP_Free(data_list[dataset_idx].request_data_ptr.content_instance.physical_content_id);
                data_list[dataset_idx].request_data_ptr.content_instance.physical_content_id = NULL;
            }
            if (NULL != data_list[dataset_idx].request_data_ptr.content_instance.keyfileurl)
            {
                DP_Free(data_list[dataset_idx].request_data_ptr.content_instance.keyfileurl);
                data_list[dataset_idx].request_data_ptr.content_instance.keyfileurl = NULL;
            }
            if (NULL != data_list[dataset_idx].request_data_ptr.content_instance.drm_token)
            {
                DP_Free(data_list[dataset_idx].request_data_ptr.content_instance.drm_token);
                data_list[dataset_idx].request_data_ptr.content_instance.drm_token = NULL;
            }
        }
            break;

        case DP_RMD_METADATA_CLASSIFICATION_FILTERS:
        case DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS:
            break;

        /* Boolean properties */
        case DP_RMD_METADATA_HDCP:
        case DP_RMD_METADATA_MACROVISION:
        case DP_RMD_METADATA_AUDIO_DECRIPTION:
        case DP_RMD_METADATA_MIXSOURCE:
        case DP_RMD_METADATA_MIXCONTENTID:
        case DP_RMD_METADATA_SUBTITLE_HOH:
        case DP_RMD_METADATA_CLASSIFICATION_LEAF_INFORMATION:
        case DP_RMD_METADATA_RESTRICTED_FLAG:
        case DP_RMD_METADATA_PLAYING_FLAG:
        case DP_RMD_METADATA_KEEP_FLAG:
        case DP_RMD_METADATA_LOCKED_FLAG:
        case DP_RMD_METADATA_VIEWED_FLAG:
        case DP_RMD_METADATA_PLAYBACK_AVAILABLE_STATUS:
        case DP_RMD_METADATA_IS_FULLY_VIEWED:
#ifdef FEATURE_HEP_BILL_ON_VIEW
        case DP_RMD_METADATA_IS_HEP_PURCHASED:
#endif
        /* Int properties */
        case DP_RMD_METADATA_COPY_PROTECTION:
        case DP_RMD_METADATA_SCORE:
        case DP_RMD_METADATA_ORDERNUM:
        case DP_RMD_METADATA_CONTENT_USAGE:
        case DP_RMD_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
        case DP_RMD_METADATA_OFFER_PRIORITY:
        case DP_RMD_METADATA_CHANNEL_NUMBER:
        case DP_RMD_METADATA_RECORD_EXCEPTION_CODE:
        case DP_RMD_METADATA_CONTENT_STATUS:
        case DP_RMD_METADATA_REMINDER_STATUS:
        case DP_RMD_METADATA_DOWNLOAD_STATUS:
        case DP_RMD_METADATA_DOWNLOAD_EXCEPTION_CODE:
        case DP_RMD_METADATA_RECORDED_START_DATE_TIME:
        case DP_RMD_METADATA_BOOKING_TIME:
        case DP_RMD_METADATA_RECORDED_DURATION:
        case DP_RMD_METADATA_DISK_ESTIMATED_SIZE:
        case DP_RMD_METADATA_SERVICE_TYPE:
        case DP_RMD_METADATA_PDL_CONTENT_TYPE:
        case DP_RMD_METADATA_OFFER_LASTBUY_DATETIME:
#ifdef ENABLE_FEATURE_VOD_PHASE3
        case DP_RMD_PROPERTY_CONTENT_AVAILABILITY_FLAGS:
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
        /* Long properties */
        case DP_RMD_METADATA_RECORD_SIZE:
        case DP_RMD_METADATA_LAST_PLAYBACK_POSITION:
            /* Nothing to be freed */
            break;

        default:
            EPGE_ERROR_DBG(("FreeMetadataResource: Unknown property type[%d]", jPropertyType));
            break;
    }

    return;
}

static STATUS SerializeBaseOffer(
                    _in_         NatEnv *            env,
                    _in_out_     jobject             jMetadataObj,
                    _in_         DP_RMD_BASE_OFFER *    base_offer)
{
    STATUS status = DP_RMD_STATUS_NOT_OK;
    jstring jOfferDesc = 0;
    JNI_BASE_OFFER_REF jni_base_offer = NULLVAL;

    EPGE_DBG(("SerializeBaseOffer: self_handle: %u offer_id: %d "
                "offer_description: %s planner_retention: %d "
                "start_date_time: %u expiry_date_time: %u",
                base_offer->self_handle,
                base_offer->offer_id,
                base_offer->offer_description,
                base_offer->planner_retention,
                base_offer->start_date_time,
                base_offer->expiry_date_time));

    /* Currency Symbol. */
    jOfferDesc = JavaStringFromCByteArray(env, base_offer->offer_description);

    jni_base_offer = (JNI_BASE_OFFER_REF)NAT_GET_OBJREF(env, jMetadataObj);
    if (jni_base_offer != NULLVAL)
    {
        NAT_SET_OBJECT(env, jni_base_offer, offerDescription, NAT_SIG_JSTRING, jOfferDesc);

        NAT_SET_LONG_FROM_CINT(env, jni_base_offer, offerId, (jint)base_offer->offer_id);

        NAT_SET_LONG_FROM_CINT(env, jni_base_offer, startTime, (jint)base_offer->start_date_time);

        NAT_SET_LONG_FROM_CINT(env, jni_base_offer, expiryTime, (jint)base_offer->expiry_date_time);

        NAT_SET_LONG_FROM_CINT(env, jni_base_offer, plannerRetention, (jint)base_offer->planner_retention);

        NAT_SET_LONG_FROM_CINT(env, jni_base_offer, selfHandle, (jint)base_offer->self_handle);

        status = DP_RMD_STATUS_OK;
    }

    return status;
}

static DP_RMD_STATUS SerializeOfferDRMDetails(
                            _in_         NatEnv *                    env,
                            _in_out_     jobject                     jMetadataObj,
                            _in_         DP_RMD_OFFER_DRM_FLAGS *    drm_flags)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    jstring jCurrencySymbol = 0;
    JNI_OFFER_DRM_DETAILS_REF jni_offer_drm_details = NULLVAL;
    JNI_DRM_DETAILS_REF jni_drm_details = NULLVAL;
    jobject jDRMDetails = 0;
    jlong jPrice = { 0 };

    EPGE_DBG(("SerializeOfferDRMDetails: self_handle: %u, price: %llu "
                "currency_symbol: %s rental_duration: %u is_ippv: %d "
                "is_oppv: %d is_subscription: %d is_drmFree: %d "
                "has_fecm: %d isISU: %d is_bundle: %d",
                drm_flags->self_handle,
                drm_flags->price,
                drm_flags->currency_symbol,
                drm_flags->rental_duration,
                drm_flags->is_ippv,
                drm_flags->is_oppv,
                drm_flags->is_subscription,
                drm_flags->is_drmFree,
                drm_flags->has_fecm,
                drm_flags->isISU,
                drm_flags->is_bundle));

    /* Currency Symbol. */
    jCurrencySymbol = JavaStringFromCByteArray(env, drm_flags->currency_symbol);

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

        status = DP_RMD_STATUS_OK;
    }

    return status;
}

static STATUS SerializeOfferFECMPayload(
                    _in_         NatEnv *    env,
                    _in_out_     jobject     jMetaDataObj,
                    _in_         UBYTE *        offer_fecm_payload)
{
    STATUS status = DP_RMD_STATUS_NOT_OK;
    jbyteArray jFECMPayload = 0;
    JNI_FECM_REF jni_fecm = NULLVAL;

    if (offer_fecm_payload != NULLVAL)
    {
        /* Currency Symbol. */
        jFECMPayload = JavaByteArrayFromCByteArray(env, offer_fecm_payload);

        jni_fecm = (JNI_FECM_REF)NAT_GET_OBJREF(env, jMetaDataObj);
        if (jni_fecm != NULLVAL)
        {
            NAT_SET_OBJECT(env, jni_fecm, fecmPayload, NAT_SIG_JBYTE_ARR, jFECMPayload);
            status = DP_RMD_STATUS_OK;
        }
    }

    return status;
}

#ifdef ENABLE_FEATURE_VOD_PHASE3
static BOOLEAN IsRequestToFetchFromCache(_in_ DP_RMD_RETRIEVAL_TYPE request_type)
{
    BOOLEAN ret = FALSE;

    if ((DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == request_type) ||
        (DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == request_type) )
    {
        ret = TRUE;
    }

    return ret;
}
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

#endif /* FEATURE_RICH_METADATA */
