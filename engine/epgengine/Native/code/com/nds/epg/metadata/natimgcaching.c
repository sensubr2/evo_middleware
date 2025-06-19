/*******************************************************************************
 *  Copyright (c) NDS Limited 2012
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
 *  Project Name         : Image Cache
 *  Task/Module Name     : Image Cache
 *  File Name            : natimgcaching.c
 *  Author               : Ravikumara Siddappa
 *  Originated           :
 *
 *  Description          : Native source file for Image caching module.
 *
 ******************************************************************************/
#include "type.h"

#ifdef FEATURE_METADATA_IMAGE_CACHING

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif


#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiprov.h"
#include "apievent.h"
#include "apierror.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "apicaprv.h"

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

/*Interactive Header Includes*/
#include "memcfg.h"
#include "appbase.h"
#include "applog.h"
#include "imagecaching.h"
#include "cmc_util.h"

/* VMEngine specific headers */
#include "com_nds.h"
#include "nds_comm.h"
#include "jni.h"
#include "natdata.h"
#include "natlocator.h"
#include "natutil.h"
#include "natbmail.h"
#include "api_dvci.h"
#include "natdavinci.h"
#include "natsystemutil.h"
#include "natmdm.h"
#include "natimgcaching.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_NATIMGCACHING_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Structure to keep image content request specific information. */
typedef struct _IMAGE_CONTENT_REQUEST_LIST_ENTRY
{
    API_MDM_HANDLE request_handle;
    API_MDM_PL_DATA_ACQUIRED *data_payload;
    jobject jRequestObj;
    NAT_METHOD notify_status_methp;
    NatEnv *cb_env;
    struct _IMAGE_CONTENT_REQUEST_LIST_ENTRY *next;
} IMAGE_CONTENT_REQUEST_LIST_ENTRY;

#ifdef ENABLE_FEATURE_VOD_PHASE3
    /* Structure to keep request specific information. */
    typedef struct _DB_STATUS_REQUEST_INFO
    {
        jobject jDBStatusRequestObj;
        NAT_METHOD notify_db_status_methp;
        NatEnv *cb_env;
    } DB_STATUS_REQUEST_INFO;
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

/*************************** Static Variables. ********************************/
static IMAGE_CONTENT_REQUEST_LIST_ENTRY *f_image_content_req_list_head = NULL;
#ifdef ENABLE_FEATURE_VOD_PHASE3
    static DB_STATUS_REQUEST_INFO f_db_status_request_info = {0};
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

/****************************** Static Functions ******************************/
static STATUS DeSerializeImageContentRequestInfo(_in_ NatEnv *env,
        _in_ jobject jReqInfoObj, _in_out_ IMAGE_REQUEST_INFO *image_request_info);

static STATUS DeSerializeImageContentRequestHash(_in_ NatEnv *env,
    _in_ jobject jFilterDataObject, _in_ jint jFilterType,
    _in_out_ IMAGE_REQUEST_INFO * image_request_info );

static STATUS DeSerializeIntImageContentParams(_in_ NatEnv *env,
    _in_ jobject jFilterDataObject, jint jFilterType,
    _in_out_ IMAGE_REQUEST_INFO * image_request_info);

static void NotifyJava_ImageContentRequestStatus(
    _in_ API_MDM_HANDLE request_handle, _in_ UBYTE request_status,
    _in_ API_MDM_PL_DATA_ACQUIRED *data_payload);

#ifdef ENABLE_FEATURE_VOD_PHASE3
static void NotifyJava_DBDownloadStatus(
    _in_ API_MDM_DOWNLOAD_STATUS_DATA *db_download_status_data);
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

static IMAGE_CONTENT_REQUEST_LIST_ENTRY* GetImageContentRequestHandlerEntry(
    _in_ API_MDM_HANDLE request_handle,
    _in_ IMAGE_CONTENT_REQUEST_LIST_ENTRY **handlers_head);

static STATUS AddToImageContentRequestList(_in_ NatEnv *env,
    _in_ jobject jImageContentRequestObj);

static STATUS DeserialiseImageContentInput(_in_ NatEnv *env,
    _in_ jobject jFilterDataObj, _in_out_ IMAGE_REQUEST_INFO * image_request_info);

static void RemoveImageContentRequestHandlerList(void);

static void FreeImageContentLocatorParam(
    _in_ IMAGE_REQUEST_INFO *image_request_info);

static void RemoveImageContentRequestHandlerEntry(
    _in_ API_MDM_HANDLE request_handle);

void com_nds_core_epg_metadata_imagecaching_shutdown(void)
{
    RemoveImageContentRequestHandlerList();
    ENGAPIImageCachingRegisterImageContentResponseListener(NULL);

#ifdef ENABLE_FEATURE_VOD_PHASE3
    if (f_db_status_request_info.jDBStatusRequestObj != 0)
    {
        NAT_CLEAR_PERSIST_OBJECT(f_db_status_request_info.cb_env, 
            f_db_status_request_info.jDBStatusRequestObj);
    }
    ENGAPIImageCachingRegisterDBStatusHandler(NULL);
    memset(&f_db_status_request_info, 0x00, sizeof(DB_STATUS_REQUEST_INFO));
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
}

NATEXPORT jint NATCALL NATIMGCACHING_natGetDatabaseLoadStatus(
    _in_ NatEnv *env, _in_ jobject thisClass, _in_ jint jContentType,
    _in_ jint jPropertyID, _in_out_ jobject jLoadStatusObj)
{
    STATUS status = MDM_STATUS_NOT_OK;
    jint jRet = JNI_ERROR;
    DATABASE_LOAD_STATUS  load_status = DATABASE_NOT_LOADED;
    NAT_INT_OBJREF jni_load_status = NULLVAL;

    if ((env != NULL) && (jLoadStatusObj != 0))
    {
        status = ENGAPIImageCachingGetDatabaseLoadStatus((ULONG)jContentType,
            (ULONG)jPropertyID, &load_status);
        if (status == MDM_STATUS_OK)
        {
            jni_load_status = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jLoadStatusObj);
            if (jni_load_status != NULLVAL)
            {
                NAT_SET_INT(env, jni_load_status, value, (jint)load_status);
            }
            jRet = JNI_OK;
        }
        else
        {
            jRet = (jint)status;
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATIMGCACHING_natSendImageContentRequest(
    _in_ NatEnv *env, _in_ jobject jImageContentReqObj)
{
    JNI_IMAGE_CONTENT_REQUEST_OBJREF jni_content_req_obj = NULLVAL;
    IMAGE_REQUEST_INFO image_request_info = {{0}};
    API_MDM_HANDLE request_handle = API_MDM_INVALID_HANDLE;
    STATUS status = MDM_STATUS_NOT_OK;
    jobject reqInfo = 0;

    if ((env == NULL) || (jImageContentReqObj == 0))
    {
        EPGE_ERROR_DBG(("NATIMGCACHING_natSendImageContentRequest: Invalid parameters."));
        return (jint)status;
    }

    jni_content_req_obj = (JNI_IMAGE_CONTENT_REQUEST_OBJREF)NAT_GET_OBJREF(env,
        jImageContentReqObj);
    if (jni_content_req_obj != NULLVAL)
    {
        reqInfo = NAT_GET_OBJECT(env, jni_content_req_obj, reqInfo, "Lcom/nds/epg/metadata/RequestInfo;");
        status = DeSerializeImageContentRequestInfo(env, reqInfo, &image_request_info);
    }

    if (status == MDM_STATUS_OK)
    {
        status = ENGAPIImageCachingSendImageContentRequest(&image_request_info,
            &request_handle);

        if (status == MDM_STATUS_OK)
        {
            NAT_SET_LONG_FROM_CINT(env, jni_content_req_obj, reqHandle, (jint)request_handle);
            status =  AddToImageContentRequestList(env, jImageContentReqObj);

            if (status != MDM_STATUS_OK)
            {
                EPGE_ERROR_DBG(("NATIMGCACHING_natSendImageContentRequest: "
                "AddToImageContentRequestList() failed."));
                /* Adding to the request list failed, hence destroy the request handle and throw
                exception to application. */
                ENGAPIImageCachingDestroyImageContentRequest(request_handle);
            }
        }
    }
    /*Freeing allocated memory*/
    if (image_request_info.data_info != NULL)
    {
        FreeImageContentLocatorParam(&image_request_info);
        APIFree(image_request_info.data_info);
        image_request_info.data_info = NULL;
    }
    return status;
}

NATEXPORT jint NATCALL NATIMGCACHING_natCancelImageContentRequest(
    _in_ NatEnv *env, _in_ jobject jImageContentReqObj)
{
    JNI_IMAGE_CONTENT_REQUEST_OBJREF jni_req_obj = NULLVAL;
    STATUS status = MDM_STATUS_NOT_OK;

    if ((env == NULL) || (jImageContentReqObj == 0))
    {
        EPGE_ERROR_DBG(("NATIMGCACHING_natCancelImageContentRequest: Invalid parameters."));
        return (jint)status;
    }

    jni_req_obj = (JNI_IMAGE_CONTENT_REQUEST_OBJREF) NAT_GET_OBJREF(env,
        jImageContentReqObj);
    if (jni_req_obj != NULLVAL)
    {
        status = ENGAPIImageCachingDestroyImageContentRequest(
            (API_MDM_HANDLE)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_req_obj, reqHandle)));
        RemoveImageContentRequestHandlerEntry(
            (API_MDM_HANDLE)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_req_obj, reqHandle)));
    }

    EPGE_DBG(("NATIMGCACHING_natCancelImageContentRequest: returned status: [%d]", status));
    return (jint)status;

}

NATEXPORT jint NATCALL NATIMGCACHING_natGetImageContentData(
    _in_ NatEnv *env, _in_ jobject thisClass, _in_ jlong jRequestHandle, _in_ jint jIndex,
    _in_ jobject jMetaDataDesc, _in_ jobject jNativeImageData)
{
    jint jRet = JNI_ERROR;
    jstring jContentIdentifier = 0;
    IMAGE_CONTENT_REQUEST_LIST_ENTRY *request_entry = NULL;
    JNI_NATIVE_IMAGE_DATA_REF jni_image_data = NULLVAL;
    JNI_METADATA_DESCRIPTOR_REF jni_md_desc = NULLVAL;
    jlong data = {0};
    EPGE_DBG(("NATIMGCACHING_natGetImageContentData:"));

    if ((env == NULL) || (jMetaDataDesc == 0) || (jNativeImageData == 0))
    {
        EPGE_ERROR_DBG(("NATIMGCACHING_natGetImageContentData: Invalid parameters."));
        return jRet;
    }
    request_entry = GetImageContentRequestHandlerEntry(
        NAT_GET_LONG_LO(jRequestHandle), &f_image_content_req_list_head);

    if ((request_entry != NULL) && (jIndex < request_entry->data_payload->num_locators) &&
        (request_entry->data_payload->data_info != NULL))
    {
        if (API_MDM_LOC_TYPE_CONTENT_IDENTIFIER == request_entry->data_payload->data_info[jIndex].locator_details.locator_type)
        {
            jContentIdentifier = JavaStringFromCByteArray(env,
                request_entry->data_payload->data_info[jIndex].locator_details.type.content.content_id);
        }
        jni_md_desc = (JNI_METADATA_DESCRIPTOR_REF)NAT_GET_OBJREF(env, jMetaDataDesc);
        if (jni_md_desc != NULLVAL)
        {
            NAT_SET_OBJECT(env, jni_md_desc, contentIdentifier, NAT_SIG_JSTRING, jContentIdentifier);

            jni_image_data = (JNI_NATIVE_IMAGE_DATA_REF)NAT_GET_OBJREF(env, jNativeImageData);
            if ((jni_image_data != NULLVAL) && (request_entry->data_payload->data_info[jIndex].data != NULL))
            {
                NAT_SET_LONG_VAL(data, 0, request_entry->request_handle);
                NAT_SET_LONG(env, jni_image_data, requestHandle, data);

#ifdef ENABLE_LP64_SUPPORT
                NAT_SET_LONG_VAL(data, 0, (jint)((uintptr_t)request_entry->data_payload->data_info[jIndex].data - (uintptr_t)APIGetMallocBufferBase()));
#else
                NAT_SET_LONG_VAL(data, 0, (ULONG)request_entry->data_payload->data_info[jIndex].data);
#endif
                NAT_SET_LONG(env, jni_image_data, dataHandle, data);

                NAT_SET_LONG_VAL(data, 0, request_entry->data_payload->data_info[jIndex].size);
                NAT_SET_LONG(env, jni_image_data, dataLength, data);

                EPGE_DBG(("NATIMGCACHING_natGetImageContentData::data [%x] \n",
                    request_entry->data_payload->data_info[jIndex].data));
                jRet = JNI_OK;
            }
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATIMGCACHING_natGetSpaceAvailableStatusForCaching (
        _in_ NatEnv *env, _in_ jobject thisClass, _in_ jint jContentType,
        _in_ jint jPropertyID, _in_out_ jobject jStatusObj)
{
    jint jRet = JNI_ERROR;
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_quota_status = NULLVAL;
    API_MDM_PROPERTY_INFO property_info = {0};
    API_MDM_ASSET_CONFIG_PARAMS config_params = {0};

    if ((env != NULL) && (jStatusObj != 0))
    {
        config_params.asset_type = (API_MDM_ASSET_TYPE)jContentType;
        config_params.asset_property = (API_MDM_ASSET_PROP_TYPE)jPropertyID;

        status = ENGAPIImageCachingRetrievePropertyInfo(config_params, 
                       API_MDM_PROPERTY_TYPE_QUOTA_STATUS, &property_info);
        if (status == MDM_STATUS_OK)
        {
            jni_quota_status = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jStatusObj);
            if ((jni_quota_status != NULLVAL) && (property_info.type == API_MDM_PROPERTY_TYPE_QUOTA_STATUS))
            {
                NAT_SET_INT(env, jni_quota_status, value, (jint)property_info.value.quota_status);
                jRet = JNI_OK;
            }
        }
        else
        {
            jRet = (jint)status;
        }
    }
    return jRet;
}

#ifdef ENABLE_FEATURE_VOD_PHASE3
NATEXPORT void NATCALL NATIMGCACHING_natSetDBStatusHandlerCallBack (
    _in_ NatEnv *env, _in_ jobject thisClass, _in_ jobject callbackObject)
{
    i16 firstMethodIndx = 0;

    if (callbackObject == 0)
    {
        if(f_db_status_request_info.jDBStatusRequestObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_db_status_request_info.jDBStatusRequestObj);
        }

        f_db_status_request_info.notify_db_status_methp = NULLVAL;
        f_db_status_request_info.jDBStatusRequestObj = 0;
        ENGAPIImageCachingRegisterDBStatusHandler(NULL);
    }
    else
    {
        NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
        if(clsp != NULL)
        {
            f_db_status_request_info.jDBStatusRequestObj = callbackObject;
            
            #ifndef FEATURE_STANDARD_JNI
                firstMethodIndx =  clsp->first_method_index;
            #endif
            NAT_SET_PERSIST_OBJECT(env, f_db_status_request_info.jDBStatusRequestObj);

            f_db_status_request_info.notify_db_status_methp = NAT_GET_METHOD(env, clsp, firstMethodIndx, "databaseRequestStatusNotify", "(IIII)V");

            f_db_status_request_info.cb_env = env;
            ENGAPIImageCachingRegisterDBStatusHandler(NotifyJava_DBDownloadStatus);
        }
    }
}

NATEXPORT jint NATCALL NATIMGCACHING_natRequestDatabaseLoad(
    _in_ NatEnv *env, _in_ jobject thisClass, _in_ jint jContentType,
    _in_ jint jPropertyID)
{
    STATUS status = MDM_STATUS_NOT_OK;
    API_MDM_ASSET_CONFIG_PARAMS config_params = {0};

    EPGE_ENTRY_DBG(("NATIMGCACHING_natRequestDatabaseLoad"));
    
    EPGE_DBG(("NATIMGCACHING_natRequestDatabaseLoad <TYPE:0x%0X><PROP:0x%0X>",(ULONG)jContentType,(ULONG)jPropertyID));

    config_params.asset_type = (ULONG)jContentType;
    config_params.asset_property = (ULONG)jPropertyID;
    status =  ENGAPIImageCachingRequestDatabaseLoad(&config_params);

    EPGE_EXIT_DBG(("NATIMGCACHING_natRequestDatabaseLoad status[%d]",status));
    return status;
}

static void NotifyJava_DBDownloadStatus(
    _in_ API_MDM_DOWNLOAD_STATUS_DATA *db_download_status_data)
{
    EPGE_DBG(("NotifyJava_DBDownloadStatus"));

    if (NULL != db_download_status_data)
    {
        if (NULLVAL != f_db_status_request_info.notify_db_status_methp)
        {
            CALL_VOID_METHOD_NPARAMS(f_db_status_request_info.cb_env, 
                f_db_status_request_info.notify_db_status_methp, 
                f_db_status_request_info.jDBStatusRequestObj,
                0, /*num of objects*/
                5, /* number of member values */
                (jint)db_download_status_data->asset_config_params.asset_type,
                (jint)db_download_status_data->asset_config_params.asset_property, 
                (jint)db_download_status_data->data.vod_db_info.db_status,
                (jint)db_download_status_data->data.vod_db_info.failure_reason,
                (jint)db_download_status_data->data.vod_db_info.error_code);

            EPGE_DBG(("NotifyJava_DBDownloadStatus: assetType[%d] property[%d] db status[%d] failure reason[%d] error_code[%d]",
                db_download_status_data->asset_config_params.asset_type,
                db_download_status_data->asset_config_params.asset_property,
                db_download_status_data->data.vod_db_info.db_status,
                db_download_status_data->data.vod_db_info.failure_reason,
                db_download_status_data->data.vod_db_info.error_code));
        }
    }
}
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

/******************************** Static functions **********************/
STATUS DeSerializeImageContentRequestInfo(_in_ NatEnv * env,
    _in_ jobject jReqInfoObj, _in_out_ IMAGE_REQUEST_INFO * image_request_info)
{
    JNI_REQUEST_INFO_REF jni_req_info = NULLVAL;
    JNI_FILTER_DATA_REF jni_filter_data = NULLVAL;
    STATUS status = MDM_STATUS_NOT_OK;
    jint *jFilterTypeArray = NULL;
    u16 array_len = 0;
    USHORT count = 0;
    jobject filter =0;

    if (jReqInfoObj == 0)
    {
        EPGE_ERROR_DBG(("DeSerializeImageContentRequestInfo: Invalid parameter."));
        return status;
    }

    jni_req_info = (JNI_REQUEST_INFO_REF)NAT_GET_OBJREF(env, jReqInfoObj);
    if (jni_req_info != NULLVAL)
    {
        filter = NAT_GET_OBJECT(env, jni_req_info, filter,
                    "Lcom/nds/core/epg/metadata/RequestInfoImpl$FilterData;");
        if (filter != 0)
        {
            jni_filter_data = (JNI_FILTER_DATA_REF)NAT_GET_OBJREF(env, filter);
            if (jni_filter_data != NULLVAL)
            {
                /* Get the array size of the parameters stored. */
                array_len = NAT_GET_ARRAY_LEN(env, NAT_GET_OBJECT(env,
                    jni_filter_data, filterType, NAT_SIG_JINT_ARR));
                jFilterTypeArray = (jint *)NAT_GET_INTARRAY_ELEMENTS(env,
                    NAT_GET_OBJECT(env, jni_filter_data, filterType, NAT_SIG_JINT_ARR));

                if ((jFilterTypeArray != NULL) && (array_len > 0))
                {
                    image_request_info->data_info =
                        (API_MDM_IMAGE_DATA_INFO *)APIMalloc(sizeof(API_MDM_IMAGE_DATA_INFO));
                    if (image_request_info->data_info != NULL)
                    {
                        memset(image_request_info->data_info, 0, sizeof(API_MDM_IMAGE_DATA_INFO));
                        image_request_info->data_config.asset_type = API_MDM_ASSET_TYPE_IMAGE;
                        /* Copy the table info to the output buffer. */
                        for (count = 0; count < array_len; count++)
                        {
                            /* Filter Data. */
                            status = DeSerializeImageContentRequestHash(env,
                                NAT_GET_OBJECTARRAY_ELEMENT(env, NAT_GET_OBJECT(env,
                                jni_filter_data, filterData, NAT_SIG_JOBJ_ARR), count),
                                jFilterTypeArray[count], image_request_info);

                            if (status != MDM_STATUS_OK)
                            {
                                break;
                            }
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("DeSerializeImageContentRequestInfo: Malloc failed!!!!"));
                        status = MDM_STATUS_MEMORY_UNAVAILABLE;
                    }
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, NAT_GET_OBJECT(env, jni_filter_data, filterType, NAT_SIG_JINT_ARR),
                                                  jFilterTypeArray);
                }
                else
                {
                    EPGE_ERROR_DBG(("DeSerializeImageContentRequestInfo: Filter data are null."));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("DeSerializeImageContentRequestInfo: JNI Filter data are null."));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("DeSerializeImageContentRequestInfo: Filter Object is null."));
        }
    }
    return status;
}


static STATUS DeSerializeImageContentRequestHash(_in_ NatEnv *env,
    _in_ jobject jFilterDataObject, _in_ jint jFilterType,
    _in_out_ IMAGE_REQUEST_INFO * image_request_info )
{
    STATUS status = MDM_STATUS_NOT_OK;

    if ((jFilterDataObject == 0)||(env == NULL) ||(image_request_info == NULL))
    {
        EPGE_ERROR_DBG(("DeSerializeImageContentRequestHash: Null parameter."));
        return status;
    }

    EPGE_DBG(("DeSerializeImageContentRequestHash: Filter type: [%d]", jFilterType));

    switch (jFilterType)
    {
        case ACQUIRE_ON_DEMAND:
        case TO_BE_PERSIST:
        case IMAGE_MASK:
        case IMAGE_PROPERTY_ID:
            status = DeSerializeIntImageContentParams(env, jFilterDataObject, jFilterType,
                image_request_info);
            break;
        case IMAGE_CONTENT_INPUT:
            status = DeserialiseImageContentInput(env, jFilterDataObject, image_request_info);
            break;
        default:
            EPGE_ERROR_DBG(("DeSerializeImageContentRequestHash: Unknown Filter type."));
            break;
    }

    EPGE_DBG(("DeSerializeImageContentRequestHash: return status: [%d]", status));
    return status;
}

static STATUS DeSerializeIntImageContentParams(_in_ NatEnv *env,
    _in_ jobject jFilterDataObject, jint jFilterType,
    _in_out_ IMAGE_REQUEST_INFO * image_request_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_int_param = NULLVAL;
    uint32_t param = 0;

    jni_int_param = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jFilterDataObject);
    if (jni_int_param != NULLVAL)
    {
            /* Copy the value to the memory allocated. */
           param = NAT_GET_INT(env, jni_int_param, value);
            switch (jFilterType)
            {
                case TO_BE_PERSIST:
                    image_request_info->data_info->acqusition_mask |=(param <<1);
                    break;
                case ACQUIRE_ON_DEMAND:
                    image_request_info->data_info->acqusition_mask |= param;
                    break;
                case IMAGE_MASK:
                    image_request_info->data_info->image_mask = param;
                    break;
                case IMAGE_PROPERTY_ID:
                    image_request_info->data_config.asset_property = param;
                    break;
                default:
                    EPGE_ERROR_DBG(("DeSerializeIntImageContentParams: Unknown Filter type."));
                    break;
            }

            EPGE_DBG(("DeSerializeIntImageContentParams: long value: [%x]", param));
            status = MDM_STATUS_OK;
    }
    return status;
}

static STATUS AddToImageContentRequestList(
    _in_ NatEnv *env, _in_ jobject jImageContentRequestObj)
{
    NAT_CLASSREF clsp = NULL;
    STATUS status = MDM_STATUS_OK;
    JNI_IMAGE_CONTENT_REQUEST_OBJREF jni_image_content_request = NULLVAL;
    IMAGE_CONTENT_REQUEST_LIST_ENTRY *handler_list_entry = NULL;
    jobject jHandler =0;

    jni_image_content_request =
        (JNI_IMAGE_CONTENT_REQUEST_OBJREF) NAT_GET_OBJREF(env, jImageContentRequestObj);

    if ((jni_image_content_request != NULLVAL) && (env != NULL))
    {
        /* Check whether there is an entry for this request object in
           the list or not. */
        handler_list_entry =
            GetImageContentRequestHandlerEntry((ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env,
            jni_image_content_request, reqHandle)), &f_image_content_req_list_head);

        if (handler_list_entry == NULL)
        {
            /* Entry not found, hence add a new entry in the list. */
            handler_list_entry =
                (IMAGE_CONTENT_REQUEST_LIST_ENTRY *)APIMalloc(sizeof(IMAGE_CONTENT_REQUEST_LIST_ENTRY));

            if (handler_list_entry != NULL)
            {
                memset(handler_list_entry, 0, (sizeof(IMAGE_CONTENT_REQUEST_LIST_ENTRY)));
                handler_list_entry->request_handle =
                    (API_MDM_HANDLE)NAT_GET_LONG_LO(NAT_GET_LONG(env,
                    jni_image_content_request, reqHandle));
                handler_list_entry->jRequestObj = jImageContentRequestObj;

                jHandler = NAT_GET_OBJECT(env, jni_image_content_request, handler,
                    "Lcom/nds/core/epg/metadata/ImageContentRequestImpl$ImageContentRequestHandler;");
                clsp = NAT_GET_OBJCLASSREF(env, jHandler);
                handler_list_entry->notify_status_methp = NAT_GET_METHOD(env, clsp, clsp->first_method_index, "handler", "(I)V");

                NAT_SET_PERSIST_OBJECT((Globals *)env, jHandler);
                handler_list_entry->cb_env = env;

                if (f_image_content_req_list_head == NULL)
                {
                    EPGE_DBG(("AddToRequestList: 1st Entry in the List.Registering Listener with AppEngine."));
                    handler_list_entry->next = NULL;
                    /* Register the listener only once with appengine */
                    ENGAPIImageCachingRegisterImageContentResponseListener(
                        NotifyJava_ImageContentRequestStatus);
                }
                else
                {
                    handler_list_entry->next = f_image_content_req_list_head;
                }
                f_image_content_req_list_head = handler_list_entry;
            }
            else
            {
                EPGE_ERROR_DBG(("AddToImageContentRequestList: Failed Memory allocation"));
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("AddToImageContentRequestList: Params Validation Failed"));
        status = MDM_STATUS_NOT_OK;
    }
    return status;
}

static void NotifyJava_ImageContentRequestStatus(
    _in_ API_MDM_HANDLE request_handle, _in_ UBYTE request_status,
    _in_ API_MDM_PL_DATA_ACQUIRED *data_payload)
{
    STATUS status = MDM_STATUS_NOT_OK;
    IMAGE_CONTENT_REQUEST_LIST_ENTRY *notification_handler_entry = NULL;
    JNI_IMAGE_CONTENT_REQUEST_OBJREF jni_request_obj = NULLVAL;
    jobject jHandler = 0;

    notification_handler_entry = GetImageContentRequestHandlerEntry(request_handle,
        &f_image_content_req_list_head);

    if (notification_handler_entry != NULL)
    {
        if (data_payload != NULL)
        {
            EPGE_DBG(("NotifyJava_ImageContentRequestStatus: data_info: [%x] num_locators: [%d]"
                ",dara_payload[%x] ", data_payload->data_info, data_payload->num_locators,
                data_payload));
            jni_request_obj = (JNI_IMAGE_CONTENT_REQUEST_OBJREF) NAT_GET_OBJREF(
                notification_handler_entry->cb_env, notification_handler_entry->jRequestObj);

            if ((jni_request_obj != NULLVAL) && (data_payload != NULL))
            {
                notification_handler_entry->data_payload = data_payload;
                jHandler = NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_request_obj,
                    handler, "Lcom/nds/core/epg/metadata/ImageContentRequestImpl$ImageContentRequestHandler;");
                CALL_VOID_METHOD_NPARAMS(notification_handler_entry->cb_env,
                    notification_handler_entry->notify_status_methp, jHandler,
                    0x11, 7, notification_handler_entry->jRequestObj,
                    request_status, API_MDM_ERROR_ID_UNDEF, API_MDM_ERROR_SOURCE_UNDEF,
                    0, REQUEST_TYPE_IMAGE_CONTENT_QUERY,
                    notification_handler_entry->data_payload->num_locators);
            }
        }
        RemoveImageContentRequestHandlerEntry(request_handle);
    }
    else
    {
        status = ENGAPIImageCachingDestroyImageContentRequest(request_handle);
    }
    return;
}

static IMAGE_CONTENT_REQUEST_LIST_ENTRY* GetImageContentRequestHandlerEntry(
    _in_ API_MDM_HANDLE request_handle,
    _in_ IMAGE_CONTENT_REQUEST_LIST_ENTRY **handlers_head)
{
    IMAGE_CONTENT_REQUEST_LIST_ENTRY *notification_handler = NULL;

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

static STATUS DeserialiseImageContentInput(_in_ NatEnv *env,
    _in_ jobject jFilterDataObj, _in_out_ IMAGE_REQUEST_INFO * image_request_info)
{
    STATUS status = MDM_STATUS_NOT_OK;

    JNI_IMAGE_CONTENT_INPUT_OBJREF jni_image_content = NULLVAL;
    LOCATOR loc = {0};
    USHORT count = 0;
    u16 length = 0;

    EPGE_ENTRY_DBG(("DeserialiseImageContentInput"));

    length = NAT_GET_ARRAY_LEN(env, jFilterDataObj);
    if (length > 0)
    {
        image_request_info->data_info->num_locator = length;
        image_request_info->data_info->user_context = 0;
        image_request_info->data_info->locator_details = (API_MDM_ASSET_LOCATOR *)
                    APIMalloc(sizeof(API_MDM_ASSET_LOCATOR) * length);
        if (image_request_info->data_info->locator_details != NULL)
        {
            memset(image_request_info->data_info->locator_details, 0,
                (sizeof(API_MDM_ASSET_LOCATOR) * length));
            for (count = 0; count < length ;count++)
            {
                jni_image_content = (JNI_IMAGE_CONTENT_INPUT_OBJREF)NAT_GET_OBJREF(env,
                NAT_GET_OBJECTARRAY_ELEMENT(env, jFilterDataObj, count));
                if (jni_image_content != NULLVAL)
                {
                /* Here status is for Thumbnail caching where thumbnails will be get only from url)*/
                    status = JavaStringToSystemString(env, NAT_GET_OBJECT(env,
                                                                 jni_image_content,
                                                                 dataUrl,
                                                                 "Ljava/lang/String;"),
                                             &(image_request_info->data_info->locator_details[count].image_uri));

                   /*For channel logo Locator is mandatory, here status is not being checked because in case of 
                   thumbnail application will not set Locator. IF locator is set by app then status made as OK */
                        NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                                                     NAT_GET_OBJECT(env,
                                                                                    jni_image_content,
                                                                                    locator,
                                                                                    "Lcom/nds/epg/appbase/Locator;"),
                                                                     &loc);

                    if (loc.content_identifier[0] != '\0')
                    {
                        APIStrnCpy(image_request_info->data_info->locator_details[count].locator.type.content.content_id,
                                   loc.content_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);
                        image_request_info->data_info->locator_details[count].locator.locator_type =
                                   API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

                        EPGE_DBG(("DeserialiseImageContentInput: content_identifier = [%s]",
                                  image_request_info->data_info->locator_details[count].locator.type.content.content_id));
                        status = MDM_STATUS_OK;
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("DeserialiseImageContentInput :Malloc() failed!"));
        }
    }
    return status;
}

static void FreeImageContentLocatorParam(
    _in_ IMAGE_REQUEST_INFO *image_request_info)
{
    USHORT count = 0;
    if (image_request_info->data_info->locator_details != NULL)
    {
        for (count = 0; count < image_request_info->data_info->num_locator ; count++)
        {
            SYSTEMSTRING_Destroy(
                image_request_info->data_info->locator_details[count].image_uri);
        }
        APIFree(image_request_info->data_info->locator_details);
        image_request_info->data_info->locator_details = NULL;
    }
    return;
}

static void RemoveImageContentRequestHandlerEntry(
    _in_ API_MDM_HANDLE request_handle)
{
    IMAGE_CONTENT_REQUEST_LIST_ENTRY *notification_handler_entry = f_image_content_req_list_head;
    IMAGE_CONTENT_REQUEST_LIST_ENTRY *prev_handler_entry = NULL;
    JNI_IMAGE_CONTENT_REQUEST_OBJREF jni_request_obj = NULLVAL;

    /* Remove this listener from the linked list */
    while (notification_handler_entry != NULL)
    {
        if (notification_handler_entry->request_handle == request_handle)
        {
            if (notification_handler_entry == f_image_content_req_list_head)
            {
                /* reset the head of the linked-list */
                f_image_content_req_list_head = notification_handler_entry->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                if (prev_handler_entry != NULL)
                {
                    prev_handler_entry->next = notification_handler_entry->next;
                }
            }
            jni_request_obj = (JNI_IMAGE_CONTENT_REQUEST_OBJREF)NAT_GET_OBJREF(
                notification_handler_entry->cb_env, notification_handler_entry->jRequestObj);

            if (jni_request_obj != NULL)
            {
                NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_request_obj, handler,
                "Lcom/nds/core/epg/metadata/ImageContentRequestImpl$ImageContentRequestHandler;"));
            }
            APIFree(notification_handler_entry);
            notification_handler_entry = NULL;
            break;	/* from while */
        }
        prev_handler_entry = notification_handler_entry;
        notification_handler_entry = notification_handler_entry->next;
    }
    if (f_image_content_req_list_head == NULL)
    {
        EPGE_DBG(("RemoveImageContentRequestHandlerEntry: Deregister the image caching"
        " listener with AppEngine as handlers_head is NULL."));
        /* Deregister the handler from appengine */
        ENGAPIImageCachingRegisterImageContentResponseListener(NULL);
    }

    return;
}

static void RemoveImageContentRequestHandlerList(void)
{
    IMAGE_CONTENT_REQUEST_LIST_ENTRY *notification_handler_entry = NULL;
    JNI_IMAGE_CONTENT_REQUEST_OBJREF jni_request_obj = NULLVAL;

    notification_handler_entry = f_image_content_req_list_head;
    while (notification_handler_entry != NULL)
    {
        /* reset the head of the linked-list */
        f_image_content_req_list_head = notification_handler_entry->next;

        jni_request_obj = (JNI_IMAGE_CONTENT_REQUEST_OBJREF)NAT_GET_OBJREF(
            notification_handler_entry->cb_env, notification_handler_entry->jRequestObj);
        if (jni_request_obj != NULLVAL)
        {
            ENGAPIImageCachingDestroyImageContentRequest(
                NAT_GET_LONG_LO(NAT_GET_LONG(notification_handler_entry->cb_env,
                jni_request_obj, reqHandle)));
            NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_request_obj, handler,
                "Lcom/nds/core/epg/metadata/ImageContentRequestImpl$ImageContentRequestHandler;"));
        }
        APIFree(notification_handler_entry);
        notification_handler_entry = f_image_content_req_list_head;
    }
    return;
}

#endif /*FEATURE_METADATA_IMAGE_CACHING*/

