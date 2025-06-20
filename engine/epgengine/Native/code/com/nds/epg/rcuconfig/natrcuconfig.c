/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for voice command Module
 *  File Name           :  natrcuconfig.c
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apihdtv.h"

#include "rqs_api.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#endif

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif

#include "nds_comm.h"
#include "jni.h"
#include "com_nds.h"
#include "natutil.h"
#include "systemstring.h"
#include "nat.h"
#include "natdata.h"

/* AppEngine specific headers */
#include "rcuconfig.h"
#include "appenglog.h"

#include "natrcuconfig.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_RCUCONFIG_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/********************************* Local Macros *******************************/
#define NAT_SIG_JOBJ_RCU_CONFIG_RESPONSE_HANDLER    \
    "Lcom/nds/core/rcuconfig/RCUConfigProviderImpl$RCUConfigResponseHandler"

#define NAT_SIG_JOBJ_RCU_CONFIG_REQUEST_INFO \
    "Lcom/nds/core/rcuconfig/RCUConfigRequestInfo;"

/************************** Local Structures **********************************/
/* RCUConfigProvider linked list */
typedef struct _RCU_CONFIG_PROVIDER_LIST_ENTRY
{
    RQS_API_HANDLE                          request_handle;
    jobject                                 jProviderObj;
    jobject                                 jResponseHandler; /* RCUConfigResponseHandler */
    NAT_METHOD                              notify_status_methp;
    NatEnv                                  *cb_env;
    RQS_API_RESPONSE                        response_info; /* callback data */
    RQS_API_DEVICE_LIST_RESPONSE            *device_list_response;
    RQS_API_BRAND_LIST_RESPONSE             *brand_list_response;
    struct _RCU_CONFIG_PROVIDER_LIST_ENTRY  *next;
} RCU_CONFIG_PROVIDER_LIST_ENTRY;

typedef struct _RCU_CONFIG_FILTER_INFO
{
    RQS_API_BRAND_LIST_TYPE brand_list_type;
    ULONG                   offset;
    ULONG                   count;
    UBYTE                   *filter_str;
} RCU_CONFIG_FILTER_INFO;

/*************************** Static Data **************************************/
/* This list will manage all the RCU config sessions. */
static RCU_CONFIG_PROVIDER_LIST_ENTRY *f_provider_handlers_head = NULL;

/****************************Static Functions Declaration *********************/
static RQS_API_STATUS GetRequestHandle(
                            _in_ NatEnv             *env,
                            _in_ jobject            jProviderObj,
                            _out_ RQS_API_HANDLE    *request_handle);

static void NotifyJava_RCUConfigResponse(
                            _in_ RQS_API_HANDLE     request_handle,
                            _in_ RQS_API_RESPONSE   *response);

static RQS_API_STATUS AddResponseHandlerEntry(
                            _in_ NatEnv         *env,
                            _in_ RQS_API_HANDLE request_handle,
                            _in_ jobject        jProviderObj,
                            _in_ jobject        jResponseHandler);

static RCU_CONFIG_PROVIDER_LIST_ENTRY *GetResponseHandlerEntry(
                            _in_ RQS_API_HANDLE request_handle);

static void RemoveResponseHandlerEntry(
                            _in_ RQS_API_HANDLE                  request_handle,
                            _out_ RCU_CONFIG_PROVIDER_LIST_ENTRY **handler);

static void RemoveAllResponseHandlerList(void);

/* Deserialization functions */
static RQS_API_STATUS DeSerializeRcuConfigRequestInfo(
                            _in_ NatEnv                 *env,
                            _in_ jobject                jRequestInfo,
                            _out_ RQS_API_START_REQUEST *request_info);

static RQS_API_STATUS DeSerializeFilterInfo(
                            _in_ NatEnv                     *env,
                            _in_ jobject                    jFilterObj,
                            _out_ RCU_CONFIG_FILTER_INFO    *filter_info);

static RQS_API_STATUS DeSerializeDeviceInfo(
                            _in_ NatEnv                 *env,
                            _in_ jobject                jDeviceInfo,
                            _out_ RQS_API_DEVICE_INFO   *device_info);

static RQS_API_STATUS DeSerializeBrandInfo(
                            _in_ NatEnv                 *env,
                            _in_ jobject                jBrandInfo,
                            _out_ RQS_API_BRAND_INFO    *brand_info);

/* Serialization functions */
static RQS_API_STATUS SerializeDeviceInfo(
                            _in_ NatEnv                 *env,
                            _in_ jobject                jDeviceObj,
                            _out_ RQS_API_DEVICE_INFO   *device_info);

static RQS_API_STATUS SerializeBrandInfo(
                            _in_ NatEnv                 *env,
                            _in_ jobject                jBrandObj,
                            _out_ RQS_API_BRAND_INFO    *resp_info);

static RQS_API_STATUS SerializeWakeupInfo(
                            _in_ NatEnv             *env,
                            _in_ jobject            jWakeupInfo,
                            _in_ RQS_API_RESPONSE   *response_info);

static RQS_API_STATUS SerializeKeyValidationInfo(
                            _in_ NatEnv             *env,
                            _in_ jobject            jValidationInfo,
                            _in_ RQS_API_RESPONSE   *response_info);

static RQS_API_STATUS SerializeConfigStatus(
                            _in_ NatEnv             *env,
                            _in_ jobject            jConfigStatus,
                            _in_ RQS_API_RESPONSE   *response_info);

static RQS_API_STATUS SerializeExtendedError(
                            _in_ NatEnv             *env,
                            _in_ RQS_API_EXTENDED_ERROR *ext_error,
                            _in_out_ jobject            jExtErrorObj);

/* shut down method */
void com_nds_core_rcuconfig_shutdown(void)
{
    RemoveAllResponseHandlerList();

    ENGAPIRCUConfigRegisterResponseHandler(NULL);

    f_provider_handlers_head = NULL;
}

/*************************** EXTERNAL FUNCTIONS *******************************/
NATEXPORT jint NATCALL NATRCUCONFIG_natStart(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _out_ jobject    jExtErrorObj)
{
    RQS_API_STATUS              status = RQS_API_STATUS_INVALID_PARAMETER;
    JNI_RCU_CONFIG_PROVIDER_REF jni_provider = NULLVAL;
    RQS_API_START_REQUEST       request_info = {0};
    RQS_API_HANDLE              request_handle = RQS_API_HANDLE_INVALID;
    RQS_API_EXTENDED_ERROR      ext_error = {0};

    if ((env == NULL) || (0 == jExtErrorObj) ||(jProviderObj == 0) || (NULL == (jni_provider =
            (JNI_RCU_CONFIG_PROVIDER_REF)NAT_GET_OBJREF(env, jProviderObj))))
    {
        EPGE_DBG(("NATRCUCONFIG_natStart: Null params"));
        return status;
    }

    status = DeSerializeRcuConfigRequestInfo(env,
                        NAT_GET_OBJECT(env, jni_provider, requestInfo,
                            NAT_SIG_JOBJ_RCU_CONFIG_REQUEST_INFO),
                        &request_info);
    EPGE_DBG(("NATRCUCONFIG_natStart: DeSerializeRcuConfigRequestInfo: "
        "status[%d] device_type[%d] edid_length[%d]", status,
        request_info.device_type, request_info.edid_length));

    if (RQS_API_STATUS_OK == status)
    {
        status = ENGAPIRCUConfigStart(&request_info, &request_handle, &ext_error);
        EPGE_DBG(("NATRCUCONFIG_natStart: ENGAPIRCUConfigStart: status[%d] "
            "request_handle[%d] error_source[%d] error_id[%d]", status,
            request_handle, ext_error.error_source, ext_error.error_id));

        if (RQS_API_STATUS_OK == status)
        {
            NAT_SET_LONG_FROM_CINT(env, jni_provider, sessionHandle, request_handle);
            status = AddResponseHandlerEntry(env, request_handle, jProviderObj,
                            NAT_GET_OBJECT(env, jni_provider, responseHandler,
                                NAT_SIG_JOBJ_RCU_CONFIG_RESPONSE_HANDLER));
            if (RQS_API_STATUS_OK != status)
            {
                ENGAPIRCUConfigStop(request_handle, &ext_error);
            }
        }
        else
        {
            (void)SerializeExtendedError(env, &ext_error, jExtErrorObj);
        }

        /* Free the memory allocated */
        if (NULL != request_info.edid)
        {
            APIFree(request_info.edid);
            request_info.edid = NULL;
        }
    }

    EPGE_DBG(("NATRCUCONFIG_natStart: status[%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natStop(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _out_ jobject    jExtErrorObj)
{
    RQS_API_STATUS          status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE          request_handle = RQS_API_HANDLE_INVALID;
    RQS_API_EXTENDED_ERROR  ext_error = {0};

    if ((NULL == env) || (0 == jExtErrorObj))
    {
        EPGE_DBG(("NATRCUCONFIG_natStop: Null params"));
        return status;
    }

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natStop: Invalid request_handle passed"));
        return status;
    }

    status = ENGAPIRCUConfigStop(request_handle, &ext_error);
    EPGE_DBG(("NATRCUCONFIG_natStop: ENGAPIRCUConfigStop: status[%d]", status));

    if (RQS_API_STATUS_OK != status)
    {
        (void)SerializeExtendedError(env, &ext_error, jExtErrorObj);
    }

    RemoveResponseHandlerEntry(request_handle, &f_provider_handlers_head);

    EPGE_DBG(("NATRCUCONFIG_natStop: status[%d]", status));
    return (jint)status;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natRestore(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj)
{
    jint            jRet = JNI_ERROR;
    RQS_API_STATUS  status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE  request_handle = RQS_API_HANDLE_INVALID;
    BOOLEAN         restore_initiated = FALSE;

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natRestore: Invalid request_handle passed"));
        return status;
    }

    status = ENGAPIRCUConfigRestore(request_handle, &restore_initiated);
    EPGE_DBG(("NATRCUCONFIG_natRestore: ENGAPIRCUConfigRestore: "
        "status[%d] restore_initiated[%d]", status, restore_initiated));

    if (RQS_API_STATUS_OK == status)
    {
        jRet = restore_initiated;
    }
    else
    {
        jRet = status;
    }
    EPGE_DBG(("NATRCUCONFIG_natRestore: jRet[%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natGetDeviceInfoCount(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _in_ jobject    jFilterObj)
{
    jint                            jRet = JNI_ERROR;
    RQS_API_STATUS                  status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE                  request_handle = RQS_API_HANDLE_INVALID;
    RQS_API_DEVICE_LIST_RESPONSE    *device_list_response = NULL;
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler_entry = NULL;
    RQS_API_DEVICE_LIST_REQUEST     req_info = {0};
    RCU_CONFIG_FILTER_INFO          filter_info = {0};

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natGetDeviceInfoCount: Invalid request_handle passed"));
        return status;
    }

    status = DeSerializeFilterInfo(env, jFilterObj, &filter_info);
    if (RQS_API_STATUS_OK == status)
    {
        req_info.offset = filter_info.offset;
        req_info.count = filter_info.count;

        device_list_response = (RQS_API_DEVICE_LIST_RESPONSE *)APIMalloc(
                                    sizeof(RQS_API_DEVICE_LIST_RESPONSE));
        if (NULL != device_list_response)
        {
            memzero_s(device_list_response, sizeof(RQS_API_DEVICE_LIST_RESPONSE));

            device_list_response->count = (req_info.count - req_info.offset);
            device_list_response->device_list = (RQS_API_DEVICE_INFO *)
                    APIMalloc(sizeof(RQS_API_DEVICE_INFO) * device_list_response->count);
            if (NULL != device_list_response->device_list)
            {
                memzero_s(device_list_response->device_list,
                    sizeof(RQS_API_DEVICE_INFO) * device_list_response->count);

                status = ENGAPIRCUConfigGetDeviceList(request_handle,
                                &req_info, device_list_response);
                EPGE_DBG(("NATRCUCONFIG_natGetDeviceInfoCount: "
                    "ENGAPIRCUConfigGetDeviceList: status[%d] req_offset[%d] "
                        "req_count[%d] count[%d]", status, req_info.offset,
                        req_info.count, device_list_response->count));
            }
        }

        if (RQS_API_STATUS_OK == status)
        {
            handler_entry = GetResponseHandlerEntry(request_handle);
            if (NULL != handler_entry)
            {
                handler_entry->device_list_response = device_list_response;
            }
            jRet = device_list_response->count;
        }
        else
        {
            if (NULL != device_list_response)
            {
                APIFree(device_list_response);
                device_list_response = NULL;
            }
        }

        /* Free the memory allocated */
        if (NULL != filter_info.filter_str)
        {
            APIFree(filter_info.filter_str);
            filter_info.filter_str = NULL;
        }
    }

    EPGE_DBG(("NATRCUCONFIG_natGetDeviceInfoCount: jRet[%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natGetDeviceInfo(
                            _in_ NatEnv         *env,
                            _in_ jobject        jProviderObj,
                            _out_ jobjectArray  jDeviceArray)
{
    jint                            jRet = JNI_ERROR;
    RQS_API_STATUS                  status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE                  request_handle = RQS_API_HANDLE_INVALID;
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler_entry = NULL;
    USHORT                          device_index = 0;

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natGetDeviceInfo: Invalid request_handle passed"));
        return status;
    }

    handler_entry = GetResponseHandlerEntry(request_handle);
    if ((NULL != handler_entry) && (NULL != handler_entry->device_list_response))
    {
        for (device_index = 0;
             device_index < handler_entry->device_list_response->count;
             device_index ++)
        {
            EPGE_DBG(("NATRCUCONFIG_natGetDeviceInfo: idx[%d] device_type[%d] "
                "identifier[%d] name[%s]", device_index,
                handler_entry->device_list_response->device_list[device_index].device_type,
                handler_entry->device_list_response->device_list[device_index].identifier,
                handler_entry->device_list_response->device_list[device_index].name));

            status = SerializeDeviceInfo(env,
                        NAT_GET_OBJECTARRAY_ELEMENT(env, jDeviceArray, device_index),
                        &(handler_entry->device_list_response->device_list[device_index]));
            if (RQS_API_STATUS_OK != status)
            {
                EPGE_DBG(("NATRCUCONFIG_natGetDeviceInfo: Failed to serialize"));
                break;
            }
        }

        APIFree(handler_entry->device_list_response->device_list);
        handler_entry->device_list_response->device_list = NULL;

        APIFree(handler_entry->device_list_response);
        handler_entry->device_list_response = NULL;
    }

    jRet = (jint)status;
    EPGE_DBG(("NATRCUCONFIG_natGetDeviceInfo: jRet[%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natSelectDevice(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _in_ jobject    jDeviceInfo)
{
    jint                jRet = JNI_ERROR;
    RQS_API_STATUS      status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE      request_handle = RQS_API_HANDLE_INVALID;
    RQS_API_DEVICE_INFO device_info = {0};

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natSelectDevice: Invalid request_handle passed"));
        return status;
    }

    status = DeSerializeDeviceInfo(env, jDeviceInfo, &device_info);
    EPGE_DBG(("NATRCUCONFIG_natSelectDevice: DeSerializeDeviceInfo: status[%d]",
        status));

    if (RQS_API_STATUS_OK == status)
    {
        status = ENGAPIRCUConfigSelectDevice(request_handle, &device_info);
        EPGE_DBG(("NATRCUCONFIG_natSelectDevice: ENGAPIRCUConfigSelectDevice: "
            "status[%d]", status));
    }

    jRet = (jint)status;

    EPGE_DBG(("NATRCUCONFIG_natSelectDevice: jRet[%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natPrepareBrandInfo(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _in_ jobject    jFilterObj,
                            _out_ jobject   jBrandCount)
{
    jint                                jRet = JNI_ERROR;
    RQS_API_STATUS                      status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE                      request_handle = RQS_API_HANDLE_INVALID;
    JNI_INTEGER                         *jni_int_param = NULL;
    RQS_API_PREPARE_BRAND_LIST          req_info = {0};
    RCU_CONFIG_FILTER_INFO              filter_info = {0};
    RQS_API_PREPARE_BRAND_LIST_RESPONSE brand_list_response = {0};

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natPrepareBrandInfo: Invalid request_handle passed"));
        return status;
    }

    status = DeSerializeFilterInfo(env, jFilterObj, &filter_info);
    if (RQS_API_STATUS_OK == status)
    {
        req_info.brand_list_type = filter_info.brand_list_type;
        req_info.filter_str = filter_info.filter_str;

        status = ENGAPIRCUConfigPrepareBrandList(request_handle,
                        &req_info, &brand_list_response);
        EPGE_DBG(("NATRCUCONFIG_natPrepareBrandInfo: "
            "ENGAPIRCUConfigPrepareBrandList: status[%d] brand_list_type[%d] "
            "filter_str[%s]", status, req_info.brand_list_type, req_info.filter_str));

        if (RQS_API_STATUS_OK == status)
        {
            jni_int_param = (JNI_INTEGER *)NAT_GET_OBJREF(env, jBrandCount);
            if (jni_int_param != NULL)
            {
                NAT_SET_INT(env, jni_int_param, jValue, brand_list_response.count);
            }
            else
            {
                status = RQS_API_STATUS_NOT_OK;
                EPGE_DBG(("NATRCUCONFIG_natPrepareBrandInfo: "
                    "Failed to get jBrandCount object"));
            }
        }

        /* Free the memory allocated */
        if (NULL != filter_info.filter_str)
        {
            APIFree(filter_info.filter_str);
            filter_info.filter_str = NULL;
        }
    }

    jRet = (jint)status;

    EPGE_DBG(("NATRCUCONFIG_natPrepareBrandInfo: jRet[%d] brand_count[%d]",
        jRet, brand_list_response.count));

    return jRet;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natGetBrandInfoCount(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _in_ jobject    jFilterObj)
{
    jint                            jRet = JNI_ERROR;
    RQS_API_STATUS                  status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE                  request_handle = RQS_API_HANDLE_INVALID;
    RQS_API_BRAND_LIST_RESPONSE     *brand_list_response = NULL;
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler_entry = NULL;
    RQS_API_BRAND_LIST_REQUEST      req_info = {0};
    RCU_CONFIG_FILTER_INFO          filter_info = {0};

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natGetBrandInfoCount: Invalid request_handle passed"));
        return status;
    }

    status = DeSerializeFilterInfo(env, jFilterObj, &filter_info);
    if (RQS_API_STATUS_OK == status)
    {
        req_info.brand_list_type = filter_info.brand_list_type;
        req_info.offset = filter_info.offset;
        req_info.count = filter_info.count;

        brand_list_response = (RQS_API_BRAND_LIST_RESPONSE *)
                                APIMalloc(sizeof(RQS_API_BRAND_LIST_RESPONSE));
        if (NULL != brand_list_response)
        {
            memzero_s(brand_list_response, sizeof(RQS_API_BRAND_LIST_RESPONSE));

            brand_list_response->count = req_info.count;
            brand_list_response->brand_list = (RQS_API_BRAND_INFO *)APIMalloc(
                        sizeof(RQS_API_BRAND_INFO) * brand_list_response->count);
            if (NULL != brand_list_response->brand_list)
            {
                memzero_s(brand_list_response->brand_list,
                          sizeof(RQS_API_BRAND_INFO) * brand_list_response->count);

                status = ENGAPIRCUConfigGetBrandList(request_handle,
                                    &req_info, brand_list_response);
                EPGE_DBG(("NATRCUCONFIG_natGetBrandInfoCount: "
                    "ENGAPIRCUConfigGetBrandList: status[%d] req_offset[%d] "
                        "req_count[%d] brand_list_type[%d] resp_count[%d]",
                        status, req_info.offset, req_info.count,
                        req_info.brand_list_type, brand_list_response->count));
            }
        }

        if (RQS_API_STATUS_OK == status)
        {
            handler_entry = GetResponseHandlerEntry(request_handle);
            if (NULL != handler_entry)
            {
                handler_entry->brand_list_response = brand_list_response;
            }
            jRet = brand_list_response->count;
        }
        else
        {
            if (NULL != brand_list_response)
            {
                APIFree(brand_list_response);
                brand_list_response = NULL;
            }
        }

        /* Free the memory allocated */
        if (NULL != filter_info.filter_str)
        {
            APIFree(filter_info.filter_str);
            filter_info.filter_str = NULL;
        }
    }
    EPGE_DBG(("NATRCUCONFIG_natGetBrandInfoCount: jRet[%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natGetBrandInfo(
                            _in_ NatEnv         *env,
                            _in_ jobject        jProviderObj,
                            _out_ jobjectArray  jBrandArray)
{
    jint                            jRet = JNI_ERROR;
    RQS_API_STATUS                  status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE                  request_handle = RQS_API_HANDLE_INVALID;
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler_entry = NULL;
    USHORT                          brand_index = 0;

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natGetBrandInfo: Invalid request_handle passed"));
        return status;
    }

    handler_entry = GetResponseHandlerEntry(request_handle);
    if ((NULL != handler_entry) && (NULL != handler_entry->brand_list_response))
    {
        for (brand_index = 0;
             brand_index < handler_entry->brand_list_response->count;
             brand_index ++)
        {
            EPGE_DBG(("NATRCUCONFIG_natGetBrandInfo: idx[%d] identifier[%d] "
                "name[%s]", brand_index,
                handler_entry->brand_list_response->brand_list[brand_index].identifier,
                handler_entry->brand_list_response->brand_list[brand_index].name));

            status = SerializeBrandInfo(env,
                        NAT_GET_OBJECTARRAY_ELEMENT(env, jBrandArray, brand_index),
                        &(handler_entry->brand_list_response->brand_list[brand_index]));
            if (RQS_API_STATUS_OK != status)
            {
                EPGE_DBG(("NATRCUCONFIG_natGetBrandInfo: Failed to serialize"));
                break;
            }
        }

        APIFree(handler_entry->brand_list_response->brand_list);
        handler_entry->brand_list_response->brand_list = NULL;

        APIFree(handler_entry->brand_list_response);
        handler_entry->brand_list_response = NULL;
    }

    jRet = (jint)status;

    EPGE_DBG(("NATRCUCONFIG_natGetBrandInfo: jRet[%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natSelectBrand(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _in_ jint       jbrandListType,
                            _in_ jobject    jBrandInfo)
{
    jint                jRet = JNI_ERROR;
    RQS_API_STATUS      status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE      request_handle = RQS_API_HANDLE_INVALID;
    RQS_API_BRAND_INFO  brand_info = {0};

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natSelectBrand: Invalid request_handle passed"));
        return status;
    }

    status = DeSerializeBrandInfo(env, jBrandInfo, &brand_info);
    EPGE_DBG(("NATRCUCONFIG_natSelectBrand: DeSerializeBrandInfo: status[%d]",
        status));

    if (RQS_API_STATUS_OK == status)
    {
        status = ENGAPIRCUConfigSelectBrand(request_handle,
                        (RQS_API_BRAND_LIST_TYPE)jbrandListType,
                        &brand_info);
        EPGE_DBG(("NATRCUCONFIG_natSelectBrand: ENGAPIRCUConfigSelectBrand: "
            "status[%d] brand_list_type[%d]", status, jbrandListType));
    }

    jRet = (jint)status;

    EPGE_DBG(("NATRCUCONFIG_natSelectBrand: jRet[%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natConfirmWakeup(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj)
{
    jint            jRet = JNI_ERROR;
    RQS_API_STATUS  status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE  request_handle = RQS_API_HANDLE_INVALID;

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natConfirmWakeup: Invalid request_handle passed"));
        return status;
    }

    status = ENGAPIRCUConfigConfirmWakeup(request_handle);
    EPGE_DBG(("NATRCUCONFIG_natConfirmWakeup: ENGAPIRCUConfigConfirmWakeup: "
        "status[%d]", status));

    jRet = (jint)status;

    return jRet;
}

NATEXPORT jint NATCALL NATRCUCONFIG_natValidationResult(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _in_ jobject    jValidationInfo)
{
    jint                                    jRet = JNI_ERROR;
    RQS_API_STATUS                          status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_HANDLE                          request_handle = RQS_API_HANDLE_INVALID;
    JNI_RCU_CONFIG_KEY_VALIDATION_INFO_REF  jni_validation_info = NULLVAL;
    RQS_API_VALIDATION_RESULT               validation_result = RQS_API_VALIDATION_RESULT_UNDEF;

    status = GetRequestHandle(env, jProviderObj, &request_handle);
    if (RQS_API_STATUS_OK != status)
    {
        EPGE_DBG(("NATRCUCONFIG_natValidationResult: Invalid request_handle passed"));
        return status;
    }

    jni_validation_info = (JNI_RCU_CONFIG_KEY_VALIDATION_INFO_REF)
                                    NAT_GET_OBJREF(env, jValidationInfo);
    if (NULLVAL != jni_validation_info)
    {
        validation_result = NAT_GET_INT(env, jni_validation_info, validationStatus);
        status = ENGAPIRCUConfigUpdateValidationResult(request_handle,
                                                validation_result);
        EPGE_DBG(("NATRCUCONFIG_natValidationResult: "
            "ENGAPIRCUConfigUpdateValidationResult: status[%d] "
            "validation_result[%d]", status, validation_result));
    }

    jRet = (jint)status;

    EPGE_DBG(("NATRCUCONFIG_natValidationResult: jRet[%d]", jRet));
    return jRet;
}

NATEXPORT void NATCALL NATRCUCONFIG_natGetWakeupInfo(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _out_ jobject   jWakeupInfo)
{
    RQS_API_HANDLE                  request_handle = RQS_API_HANDLE_INVALID;
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler_entry = NULL;

    if (RQS_API_STATUS_OK != GetRequestHandle(env, jProviderObj, &request_handle))
    {
        EPGE_DBG(("NATRCUCONFIG_natGetWakeupInfo: Invalid request_handle passed"));
        return;
    }

    handler_entry = GetResponseHandlerEntry(request_handle);
    if (NULL != handler_entry)
    {
        (void)SerializeWakeupInfo(env,
                jWakeupInfo, &handler_entry->response_info);
    }
}

NATEXPORT void NATCALL NATRCUCONFIG_natGetKeyValidationInfo(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _out_ jobject   jValidationInfo)
{
    RQS_API_HANDLE                  request_handle = RQS_API_HANDLE_INVALID;
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler_entry = NULL;

    if (RQS_API_STATUS_OK != GetRequestHandle(env, jProviderObj, &request_handle))
    {
        EPGE_DBG(("NATRCUCONFIG_natGetKeyValidationInfo: Invalid request_handle passed"));
        return;
    }

    handler_entry = GetResponseHandlerEntry(request_handle);
    if (NULL != handler_entry)
    {
        (void)SerializeKeyValidationInfo(env,
                jValidationInfo, &handler_entry->response_info);
    }
}

NATEXPORT void NATCALL NATRCUCONFIG_natGetConfigStatus(
                            _in_ NatEnv     *env,
                            _in_ jobject    jProviderObj,
                            _out_ jobject   jConfigStatus)
{
    RQS_API_HANDLE                  request_handle = RQS_API_HANDLE_INVALID;
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler_entry = NULL;

    if (RQS_API_STATUS_OK != GetRequestHandle(env, jProviderObj, &request_handle))
    {
        EPGE_DBG(("NATRCUCONFIG_natGetConfigStatus: Invalid request_handle passed"));
        return;
    }

    handler_entry = GetResponseHandlerEntry(request_handle);
    if (NULL != handler_entry)
    {
        (void)SerializeConfigStatus(env,
                jConfigStatus, &handler_entry->response_info);
    }
}

static STATUS SerialiseGetRCUproperties(_in_ NatEnv *env, _out_ jobject jrcudiagObj, RQS_API_DIAG_INFO *diag_info)
{
    JNI_RCU_CONFIG_GET_RCU_PROPERTIES_REF jni_rcu_diag_info = NULLVAL;
    jstring jvolumeLockedDevice = 0;
    jstring jtvCodesetName;
    jstring jampCodesetName;
    STATUS status = NOT_OK;

    jni_rcu_diag_info = (JNI_RCU_CONFIG_GET_RCU_PROPERTIES_REF) NAT_GET_OBJREF(env, jrcudiagObj);

    if (NULLVAL != jni_rcu_diag_info)
    {
        jvolumeLockedDevice = JavaStringFromCByteArray(env, diag_info->vol_lock_info);
        jtvCodesetName = JavaStringFromCByteArray(env, diag_info->tv_codeset);
        jampCodesetName = JavaStringFromCByteArray(env, diag_info->amp_codeset);
        if(jni_rcu_diag_info != 0)
        {
            NAT_SET_OBJECT(env,jni_rcu_diag_info, volumeLockedDevice,"Ljava/lang/String;", jvolumeLockedDevice);
            NAT_SET_OBJECT(env,jni_rcu_diag_info, tvCodesetName,"Ljava/lang/String;", jtvCodesetName);
            NAT_SET_OBJECT(env,jni_rcu_diag_info, ampCodesetName,"Ljava/lang/String;", jampCodesetName);
            status = OK;
        }
    }
    return status;
}
NATEXPORT jstring NATCALL NATRCUCONFIG_natgetVendorInfo(
                            _in_ NatEnv     *env,
                            _in_ jobject    jrcudiagObj,
                            _out_ jobject   jExceptionId,
                            _out_ jobject   jrcuConfigError)
{
    RQS_API_STATUS  status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_EXTENDED_ERROR  ext_error = {0};
    UBYTE vendor_info[RQS_API_VENDOR_INFO_LENGTH_MAX] = {0};
    jstring jRet = 0;
    NAT_INT_OBJREF jni_eid = NULL;

    status = ENGAPIRCUConfigGetVendorInfo(&vendor_info, &ext_error);
    EPGE_DBG(("NATRCUCONFIG_natgetVendorInfo: ENGAPIRCUConfigGetVendorInfo: "
        "status[%d] vendor_info[%s]", status, vendor_info));

    if (status == RQS_API_STATUS_OK)
    {
        jRet = JavaStringFromCByteArray(env, vendor_info);
    }
    else
    {
        jni_eid = (NAT_INT_OBJREF )NAT_GET_OBJREF(env, jExceptionId);
        NAT_SET_INT(env, jni_eid, value, (jint)status);
        (void)SerializeExtendedError(env, &ext_error, jrcuConfigError);
    }
    return jRet;
}
NATEXPORT jint NATCALL NATRCUCONFIG_natTriggerRCUProperties(
                            _in_ NatEnv     *env,
                            _in_ jobject     jrcudiagObj,
                            jbyteArray       jDevAddr,
                            _out_ jobject    jrcuConfigError)
{
    jint                jRet = JNI_ERROR;
    RQS_API_STATUS      status = RQS_API_STATUS_INVALID_PARAMETER;
    RQS_API_EXTENDED_ERROR  ext_error = {0};
    UBYTE remote_dev_id[RQS_API_DEVICE_ID_LENGTH_MAX] = {0};
    jbyte               *jbytes = NULL;

    if (RQS_API_DEVICE_ID_LENGTH_MAX == NAT_GET_ARRAY_LEN(env, jDevAddr))
    {
        status = RQS_API_STATUS_OK;
        jbytes = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jDevAddr);
        memcpy_s(remote_dev_id,
                 RQS_API_DEVICE_ID_LENGTH_MAX,
                 jbytes,
                 RQS_API_DEVICE_ID_LENGTH_MAX);
        NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jDevAddr, jbytes);
    }
    if (RQS_API_STATUS_OK == status)
    {
        status = ENGAPIRCUConfigTriggerDiagInfoFetch(&remote_dev_id,
                        &ext_error);
        EPGE_DBG(("NATRCUCONFIG_natTriggerRCUProperties: ENGAPIRCUConfigTriggerDiagInfoFetch: "
            "status[%d]", status));
        if(status != RQS_API_STATUS_OK)
        {
            (void)SerializeExtendedError(env, &ext_error, jrcuConfigError);
        }
     }
    jRet = (jint)status;
    EPGE_DBG(("NATRCUCONFIG_natTriggerRCUProperties: jRet[%d]", jRet));
    return jRet;
}
NATEXPORT jint NATCALL NATRCUCONFIG_natGetRCUProperties(
                            _in_ NatEnv     *env,
                            _in_ jobject    jrcudiagObj,
                            jbyteArray      jDevAddr,
                            jobject         jrcudata,
                            _out_ jobject   jrcuConfigError)
{
        jint                jRet = JNI_ERROR;
        RQS_API_STATUS      status = RQS_API_STATUS_INVALID_PARAMETER;
        RQS_API_EXTENDED_ERROR  ext_error = {0};
        UBYTE remote_dev_id[RQS_API_DEVICE_ID_LENGTH_MAX] = {0};
        RQS_API_DIAG_INFO diag_info = {{0}};
        jbyte                *jbytes = NULL;

        if (RQS_API_DEVICE_ID_LENGTH_MAX == NAT_GET_ARRAY_LEN(env, jDevAddr))
        {
            status = RQS_API_STATUS_OK;
            jbytes = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jDevAddr);
            memcpy_s(remote_dev_id,
                     RQS_API_DEVICE_ID_LENGTH_MAX,
                     jbytes,
                     RQS_API_DEVICE_ID_LENGTH_MAX);
            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jDevAddr, jbytes);
        }
        if (RQS_API_STATUS_OK == status)
        {
            status = ENGAPIRCUConfigGetDiagInfo(&remote_dev_id, &diag_info,
                            &ext_error);
            EPGE_DBG(("NATRCUCONFIG_natGetRCUProperties: ENGAPIRCUConfigGetDiagInfo: "
                "status[%d]", status));
            if (status == RQS_API_STATUS_OK)
            {
                (void)SerialiseGetRCUproperties(env, jrcudata, &diag_info);
            }
            else
            {
                (void)SerializeExtendedError(env, &ext_error, jrcuConfigError);
            }
        }
        jRet = (jint)status;
        EPGE_DBG(("NATRCUCONFIG_natGetRCUProperties: jRet[%d]", jRet));
        return jRet;
}
NATEXPORT jint NATCALL NATRCUCONFIG_natResetRCUProperties(
                            _in_ NatEnv     *env,
                            _in_ jobject        jProviderObj,
                            _out_ jobject   jrcuConfigError)
{
        jint                jRet = JNI_ERROR;
        RQS_API_STATUS      status = RQS_API_STATUS_INVALID_PARAMETER;
        RQS_API_EXTENDED_ERROR  ext_error = {0};
        jbyte                *jbytes = NULL;

        status = ENGAPIRCUConfigReset(&ext_error);
        EPGE_DBG(("NATRCUCONFIG_natResetRCUProperties: ENGAPIRCUConfigGetDiagInfo: "
            "status[%d]", status));
        if (status != RQS_API_STATUS_OK)
        {
            (void)SerializeExtendedError(env, &ext_error, jrcuConfigError);
        }

        jRet = (jint)status;
        EPGE_DBG(("NATRCUCONFIG_natResetRCUProperties: jRet[%d]", jRet));
        return jRet;
}
/*************************** STATIC FUNCTIONS *******************************/

static RQS_API_STATUS GetRequestHandle(
                            _in_ NatEnv             *env,
                            _in_ jobject            jProviderObj,
                            _out_ RQS_API_HANDLE    *request_handle)
{
    RQS_API_STATUS              status = RQS_API_STATUS_INVALID_PARAMETER;
    JNI_RCU_CONFIG_PROVIDER_REF jni_provider = NULLVAL;

    if ((env == NULL) || (jProviderObj == 0) || (NULL == (jni_provider =
            (JNI_RCU_CONFIG_PROVIDER_REF)NAT_GET_OBJREF(env, jProviderObj))))
    {
        EPGE_DBG(("GetRequestHandle: Null params"));
        return status;
    }

    *request_handle = NAT_GET_CINT_FROM_LONG(env, jni_provider, sessionHandle);
    EPGE_DBG(("GetRequestHandle: request_handle[%d]", *request_handle));

    if (RQS_API_HANDLE_INVALID == *request_handle)
    {
        EPGE_DBG(("GetRequestHandle: Invalid request_handle passed"));
        return status;
    }
    return RQS_API_STATUS_OK;
}

static void NotifyJava_RCUConfigResponse(_in_ RQS_API_HANDLE   request_handle,
                                         _in_ RQS_API_RESPONSE *response)
{
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler_entry = NULL;
    RQS_API_DEVICE_TYPE             device_type = RQS_API_DEVICE_TYPE_INVALID;
    ULONG                           extra_data = 0;

    EPGE_DBG(("NotifyJava_RCUConfigResponse: event[%d] request_handle[%u]",
            response->event, request_handle));

    if (RQS_API_EV_SELECT_DEVICE == response->event)
    {
        device_type = response->data.select_device_info.device_type;
        extra_data = response->data.select_device_info.device_count;
    }
    else if (RQS_API_EV_SELECT_BRAND == response->event)
    {
        device_type = response->data.select_brand_info.device_type;
        extra_data = response->data.select_brand_info.brand_list_types_mask;
    }
    else
    {
        device_type = RQS_API_DEVICE_TYPE_INVALID;
        extra_data = 0;
    }

    handler_entry = GetResponseHandlerEntry(request_handle);
    if (NULL != handler_entry)
    {
        /* Caching the response information */
        handler_entry->response_info = *response;

        CALL_VOID_METHOD_NPARAMS(handler_entry->cb_env,
                 handler_entry->notify_status_methp,
                 handler_entry->jResponseHandler,
                 0x2,
                 4,
                 response->event,
                 handler_entry->jProviderObj,
                 device_type,
                 extra_data);
    }
    else
    {
        EPGE_DBG(("NotifyJava_RCUConfigResponse: no handler entry found in the list."
            " Hence not notifying application."));
    }
}

static RQS_API_STATUS DeSerializeRcuConfigRequestInfo(
                            _in_ NatEnv                 *env,
                            _in_ jobject                jRequestInfo,
                            _out_ RQS_API_START_REQUEST *request_info)
{
    RQS_API_STATUS                  status = RQS_API_STATUS_INVALID_PARAMETER;
    JNI_RCU_CONFIG_REQUEST_INFO_REF jni_request_info = NULLVAL;
    jbyteArray                      jbyteArrayAddress = 0;
    jbyte                           *jbytes = NULL;

    if ((0 == jRequestInfo) || (NULLVAL == (jni_request_info =
            (JNI_RCU_CONFIG_REQUEST_INFO_REF)NAT_GET_OBJREF(env, jRequestInfo))))
    {
        EPGE_DBG(("DeSerializeRcuConfigRequestInfo: Null params"));
        return status;
    }

    request_info->device_type = NAT_GET_INT(env, jni_request_info, deviceType);

    /* Fetch remote device address */
    jbyteArrayAddress = NAT_GET_OBJECT(env, jni_request_info, remoteAddress, "[B");
    if (0 != jbyteArrayAddress)
    {
        if (RQS_API_DEVICE_ID_LENGTH_MAX == NAT_GET_ARRAY_LEN(env, jbyteArrayAddress))
        {
            status = RQS_API_STATUS_OK;
            jbytes = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jbyteArrayAddress);

            memcpy_s(request_info->remote_dev_id,
                     RQS_API_DEVICE_ID_LENGTH_MAX,
                     jbytes,
                     RQS_API_DEVICE_ID_LENGTH_MAX);

            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jbyteArrayAddress, jbytes);
        }
        else
        {
            status = RQS_API_STATUS_NOT_OK;
            EPGE_ERROR_DBG(("DeSerializeRcuConfigRequestInfo: Invalid "
                    "remote device address passed"));
        }
    }

    if (RQS_API_STATUS_OK == status)
    {
        /* Fetch EDID info if present */
        jbyteArrayAddress = NAT_GET_OBJECT(env, jni_request_info, edidInfo, "[B");
        if (0 != jbyteArrayAddress)
        {
            request_info->edid_length = NAT_GET_ARRAY_LEN(env, jbyteArrayAddress);
            if (request_info->edid_length > 0)
            {
                request_info->edid = (UBYTE *)APIMalloc(
                        sizeof(UBYTE *) * request_info->edid_length);
                if (NULL != request_info->edid)
                {
                    memzero_s(request_info->edid, request_info->edid_length);

                    jbytes = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jbyteArrayAddress);

                    memcpy_s(request_info->edid,
                             request_info->edid_length,
                             jbytes,
                             request_info->edid_length);

                    NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jbyteArrayAddress, jbytes);
                }
                else
                {
                    status = RQS_API_STATUS_NOT_OK;
                    EPGE_ERROR_DBG(("DeSerializeRcuConfigRequestInfo: Failed "
                            "to allocate memory"));
                }
            }
        }
    }

    EPGE_DBG(("DeSerializeRcuConfigRequestInfo: status[%d]", status));
    return status;
}

static RQS_API_STATUS DeSerializeFilterInfo(
                            _in_ NatEnv                     *env,
                            _in_ jobject                    jFilterObj,
                            _out_ RCU_CONFIG_FILTER_INFO    *filter_info)
{
    RQS_API_STATUS                  status = RQS_API_STATUS_INVALID_PARAMETER;
    JNI_RCU_CONFIG_FILTER_INFO_REF  jni_filter = NULLVAL;
    jstring                         jFilterStr = 0;
    ULONG                           filter_str_length = 0;

    jni_filter = (JNI_RCU_CONFIG_FILTER_INFO_REF)NAT_GET_OBJREF(env, jFilterObj);
    if (NULLVAL != jni_filter)
    {
        status = RQS_API_STATUS_OK;

        filter_info->brand_list_type = NAT_GET_INT(env, jni_filter, brandListType);
        filter_info->offset = NAT_GET_INT(env, jni_filter, startOffset);
        filter_info->count = NAT_GET_INT(env, jni_filter, count);

        jFilterStr = NAT_GET_OBJECT(env, jni_filter, filterString, NAT_SIG_JSTRING);
        if ((0 != jFilterStr) && (OK == GetUTF8CByteArrayLengthFromJavaString(
                        env, jFilterStr, &filter_str_length)))
        {
            filter_info->filter_str = (UBYTE *)APIMalloc(
                                    sizeof(UBYTE *) * filter_str_length + 1);
            if (NULL != filter_info->filter_str)
            {
                memzero_s(filter_info->filter_str, filter_str_length + 1);
                if (OK != JavaStringToUTF8ByteArray(env, jFilterStr,
                                filter_info->filter_str, filter_str_length))
                {
                    EPGE_DBG(("DeSerializeFilterInfo: Failed to get UTF8 string"));
                    status = RQS_API_STATUS_NOT_OK;
                }
                EPGE_DBG(("DeSerializeFilterInfo: filter_str[%s]", filter_info->filter_str));
            }
            else
            {
                EPGE_DBG(("DeSerializeFilterInfo: Failed to allocate memory"));
                status = RQS_API_STATUS_NOT_OK;
            }
        }
    }
    EPGE_DBG(("DeSerializeFilterInfo: status[%d]", status));
    return status;
}

static RQS_API_STATUS DeSerializeDeviceInfo(
                            _in_ NatEnv                 *env,
                            _in_ jobject                jDeviceInfo,
                            _out_ RQS_API_DEVICE_INFO   *device_info)
{
    STATUS                          status = ERROR;
    JNI_RCU_CONFIG_DEVICE_INFO_REF  jni_device_info = NULLVAL;
    jstring                         jdeviceName = 0;

    if ((NULL == env) || (0 == jDeviceInfo))
    {
        EPGE_DBG(("DeSerializeDeviceInfo: Null params passed"));
        return RQS_API_STATUS_NOT_OK;
    }

    jni_device_info = (JNI_RCU_CONFIG_DEVICE_INFO_REF)NAT_GET_OBJREF(env, jDeviceInfo);
    if (NULLVAL != jni_device_info)
    {
        device_info->device_type = NAT_GET_INT(env, jni_device_info, deviceType);
        device_info->identifier = NAT_GET_INT(env, jni_device_info, identifier);

        jdeviceName = NAT_GET_OBJECT(env, jni_device_info, deviceName, NAT_SIG_JSTRING);
        if (0 != jdeviceName)
        {
            status = JavaStringToUTF8ByteArray(env,
                jdeviceName, device_info->name, RQS_API_DEVICE_NAME_LENGTH_MAX);
        }
        EPGE_DBG(("DeSerializeDeviceInfo: status[%d] device_type[%d] name[%s]"
            "identifier[%d]", status, device_info->device_type,
            device_info->name, device_info->identifier));
    }
    EPGE_DBG(("DeSerializeDeviceInfo: status[%d]", status));
    return (OK == status) ? RQS_API_STATUS_OK : RQS_API_STATUS_NOT_OK;
}

static RQS_API_STATUS DeSerializeBrandInfo(
                            _in_ NatEnv                 *env,
                            _in_ jobject                jBrandInfo,
                            _out_ RQS_API_BRAND_INFO    *brand_info)
{
    STATUS                          status = ERROR;
    JNI_RCU_CONFIG_BRAND_INFO_REF   jni_brand_info = NULLVAL;
    jstring                         jbrandName = 0;

    if ((NULL == env) || (0 == jBrandInfo))
    {
        EPGE_DBG(("DeSerializeBrandInfo: Null params passed"));
        return RQS_API_STATUS_NOT_OK;
    }

    jni_brand_info = (JNI_RCU_CONFIG_BRAND_INFO_REF)NAT_GET_OBJREF(env, jBrandInfo);
    if (NULLVAL != jni_brand_info)
    {
        brand_info->identifier = NAT_GET_INT(env, jni_brand_info, identifier);

        jbrandName = NAT_GET_OBJECT(env, jni_brand_info, brandName, NAT_SIG_JSTRING);
        if (0 != jbrandName)
        {
            status = JavaStringToUTF8ByteArray(env,
                jbrandName, brand_info->name, RQS_API_DEVICE_BRAND_NAME_LENGTH_MAX);
        }
        EPGE_DBG(("DeSerializeBrandInfo: status[%d] identifier[%d] name[%s]",
            status, brand_info->identifier, brand_info->name));
    }
    EPGE_DBG(("DeSerializeBrandInfo: status[%d]", status));
    return (OK == status) ? RQS_API_STATUS_OK : RQS_API_STATUS_NOT_OK;
}

static RQS_API_STATUS SerializeDeviceInfo(
                            _in_ NatEnv                 *env,
                            _in_ jobject                jDeviceObj,
                            _out_ RQS_API_DEVICE_INFO   *device_info)
{
    JNI_RCU_CONFIG_DEVICE_INFO_REF  jni_device_info = NULLVAL;
    jstring                         jDeviceName = 0;

    if ((NULL == env) || (0 == jDeviceObj) || (NULL == (jni_device_info =
            (JNI_RCU_CONFIG_DEVICE_INFO_REF)NAT_GET_OBJREF(env, jDeviceObj))))
    {
        EPGE_DBG(("SerializeDeviceInfo: Null params passed"));
        return RQS_API_STATUS_NOT_OK;
    }

    NAT_SET_INT(env, jni_device_info, deviceType, device_info->device_type);
    NAT_SET_INT(env, jni_device_info, identifier, device_info->identifier);

    jDeviceName = JavaStringFromUTF8ByteArray(env, device_info->name);
    NAT_SET_OBJECT(env, jni_device_info, deviceName, NAT_SIG_JSTRING, jDeviceName);

    return RQS_API_STATUS_OK;
}

static RQS_API_STATUS SerializeBrandInfo(
                            _in_ NatEnv                 *env,
                            _in_ jobject                jBrandObj,
                            _out_ RQS_API_BRAND_INFO    *brand_info)
{
    JNI_RCU_CONFIG_BRAND_INFO_REF   jni_brand_info = NULLVAL;
    jstring                         jBrandName = 0;

    if ((NULL == env) || (0 == jBrandObj) || (NULL == (jni_brand_info =
            (JNI_RCU_CONFIG_BRAND_INFO_REF)NAT_GET_OBJREF(env, jBrandObj))))
    {
        EPGE_DBG(("SerializeBrandInfo: Null params passed"));
        return RQS_API_STATUS_NOT_OK;
    }

    NAT_SET_INT(env, jni_brand_info, identifier, brand_info->identifier);

    jBrandName = JavaStringFromUTF8ByteArray(env, brand_info->name);
    NAT_SET_OBJECT(env, jni_brand_info, brandName, NAT_SIG_JSTRING, jBrandName);

    return RQS_API_STATUS_OK;
}

static RQS_API_STATUS SerializeWakeupInfo(
                            _in_ NatEnv             *env,
                            _in_ jobject            jWakeupInfo,
                            _in_ RQS_API_RESPONSE   *response_info)
{
    RQS_API_STATUS                  status = RQS_API_STATUS_NOT_OK;
    JNI_RCU_CONFIG_WAKEUP_INFO_REF  jni_wakeup_info = NULLVAL;
    jobjectArray                    jWakeupKeys = 0;
    jstring                         jKeyInfo = 0;
    jstring                         jKeyStr = 0;
    USHORT                          num_keys = 0;
    USHORT                          key_index = 0;

    if ((NULL == env) || (0 == jWakeupInfo))
    {
        EPGE_DBG(("SerializeWakeupInfo: Null params passed"));
        return status;
    }

    if (RQS_API_EV_WAKEUP_DEVICE == response_info->event)
    {
        jni_wakeup_info = (JNI_RCU_CONFIG_WAKEUP_INFO_REF)
                                NAT_GET_OBJREF(env, jWakeupInfo);
        if (NULLVAL != jni_wakeup_info)
        {
            status = RQS_API_STATUS_OK;

            NAT_SET_INT(env, jni_wakeup_info, wakeupReason,
                response_info->data.wakeup_device_info.reason);

            if (RQS_API_DEV_WAKEUP_REASON_CODESET ==
                    response_info->data.wakeup_device_info.reason)
            {
                jKeyInfo = JavaStringFromCByteArray(env,
                            response_info->data.wakeup_device_info.data.codeset);
                NAT_SET_OBJECT(env, jni_wakeup_info, keyInfo,
                    NAT_SIG_JSTRING, jKeyInfo);
            }

            jWakeupKeys = NAT_GET_OBJECT(env, jni_wakeup_info, wakeupKey,
                                NAT_SIG_JSTRING_ARR);
            if (0 != jWakeupKeys)
            {
                num_keys = NAT_GET_ARRAY_LEN(env, jWakeupKeys);
                if (num_keys > response_info->data.wakeup_device_info.key_count)
                {
                    num_keys = response_info->data.wakeup_device_info.key_count;
                }
                for (key_index = 0; key_index < num_keys; key_index ++)
                {
                    jKeyStr = JavaStringFromCByteArray(env,
                        response_info->data.wakeup_device_info.key[key_index]);

                    NAT_SET_OBJECTARRAY_ELEMENT(env, jWakeupKeys, key_index, jKeyStr);
                }
            }
        }
    }
    EPGE_DBG(("SerializeWakeupInfo: status[%d] event[%d]", status,
            response_info->event));
    return status;
}

static RQS_API_STATUS SerializeKeyValidationInfo(
                            _in_ NatEnv             *env,
                            _in_ jobject            jValidationInfo,
                            _in_ RQS_API_RESPONSE   *response_info)
{
    RQS_API_STATUS                          status = RQS_API_STATUS_NOT_OK;
    jstring                                 jKeyStr = 0;
    JNI_RCU_CONFIG_KEY_VALIDATION_INFO_REF  jni_validation_info = NULLVAL;

    if ((NULL == env) || (0 == jValidationInfo))
    {
        EPGE_DBG(("SerializeKeyValidationInfo: Null params passed"));
        return status;
    }

    if (RQS_API_EV_PERFORM_VALIDATION == response_info->event)
    {
        jni_validation_info = (JNI_RCU_CONFIG_KEY_VALIDATION_INFO_REF)NAT_GET_OBJREF(env, jValidationInfo);
        if (NULLVAL != jni_validation_info)
        {
            status = RQS_API_STATUS_OK;

            NAT_SET_INT(env, jni_validation_info, currentCodeSet,
                response_info->data.perform_validation_info.current_codeset);

            NAT_SET_INT(env, jni_validation_info, totalCodeSet,
                response_info->data.perform_validation_info.total_codeset);

            jKeyStr = JavaStringFromCByteArray(env,
                            response_info->data.perform_validation_info.codeset);
            NAT_SET_OBJECT(env, jni_validation_info, codeSet,
                NAT_SIG_JSTRING, jKeyStr);

            jKeyStr = JavaStringFromCByteArray(env,
                            response_info->data.perform_validation_info.key);
            NAT_SET_OBJECT(env, jni_validation_info, key, NAT_SIG_JSTRING, jKeyStr);
        }
    }
    EPGE_DBG(("SerializeKeyValidationInfo: status[%d] event[%d]", status,
            response_info->event));
    return status;
}

static RQS_API_STATUS SerializeConfigStatus(
                            _in_ NatEnv             *env,
                            _in_ jobject            jConfigStatus,
                            _in_ RQS_API_RESPONSE   *response_info)
{
    RQS_API_STATUS                      status = RQS_API_STATUS_NOT_OK;
    JNI_RCU_CONFIG_CONFIG_STATUS_REF    jni_config_status = NULLVAL;

    if ((NULL == env) || (0 == jConfigStatus))
    {
        EPGE_DBG(("SerializeConfigStatus: Null params passed"));
        return status;
    }

    if (RQS_API_EV_CONFIGURATION_STATUS == response_info->event)
    {
        jni_config_status = (JNI_RCU_CONFIG_CONFIG_STATUS_REF)NAT_GET_OBJREF(env, jConfigStatus);
        if (NULLVAL != jni_config_status)
        {
            status = RQS_API_STATUS_OK;

            NAT_SET_INT(env, jni_config_status, status,
                response_info->data.status_info.status);

            NAT_SET_INT(env, jni_config_status, restoreStatus,
                response_info->data.status_info.restore_status);

            if (RQS_API_STATUS_OK != response_info->data.status_info.status)
            {
                (void)SerializeExtendedError(env,
                                            &response_info->data.status_info.ext_error,
                                            jni_config_status->rcuConfigError);
            }

            EPGE_DBG(("SerializeConfigStatus: status[0x%X]"
                        "restore_status[%d] error_source[0x%x] error_id[0x%X]",
                        response_info->data.status_info.status,
                        response_info->data.status_info.restore_status,
                        response_info->data.status_info.ext_error.error_source,
                        response_info->data.status_info.ext_error.error_id));

        }
    }
    EPGE_DBG(("SerializeConfigStatus: status[%d] event[%d]", status,
            response_info->event));
    return status;
}

static RQS_API_STATUS SerializeExtendedError(
                            _in_ NatEnv             *env,
                            _in_ RQS_API_EXTENDED_ERROR *ext_error,
                            _in_out_ jobject            jExtErrorObj)
{
    RQS_API_STATUS status = RQS_API_STATUS_NOT_OK;
    JNI_RCU_CONFIG_ERROR_REF jni_config_error =  NULLVAL;

    jni_config_error = (JNI_RCU_CONFIG_ERROR_REF)NAT_GET_OBJREF(env, jExtErrorObj);

    if (NULLVAL != jni_config_error)
    {
        NAT_SET_INT(env, jni_config_error, errorSource, ext_error->error_source);
        NAT_SET_INT(env, jni_config_error, errorId, ext_error->error_id);
        status = RQS_API_STATUS_OK;
    }

    EPGE_DBG(("SerializeExtendedError: status[%d]",status));
    return status;
}

static void RemoveResponseHandlerEntry(
                            _in_ RQS_API_HANDLE                  request_handle,
                            _out_ RCU_CONFIG_PROVIDER_LIST_ENTRY **handler)
{
    RCU_CONFIG_PROVIDER_LIST_ENTRY **head = NULL;
    RCU_CONFIG_PROVIDER_LIST_ENTRY *prev_handler_entry = NULL;

    EPGE_DBG(("RemoveResponseHandlerEntry: request_handle[%d]", request_handle));
    head = handler;
    while (NULL != *handler)
    {
        if ((*handler)->request_handle == request_handle)
        {
            if (*handler == *head)
            {
                /* reset the head of the linked-list */
                NAT_CLEAR_PERSIST_OBJECT((*handler)->cb_env,
                    (*handler)->jResponseHandler);
                *head = (*head)->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                prev_handler_entry->next = (*handler)->next;
                NAT_CLEAR_PERSIST_OBJECT((*handler)->cb_env,
                    (*handler)->jResponseHandler);
            }

            APIFree(*handler);
            *handler = NULL;
            break;  /* from while */
        }
        prev_handler_entry = *handler;
        *handler = (*handler)->next;
    }
    if (NULL == f_provider_handlers_head)
    {
        EPGE_DBG(("RemoveResponseHandlerEntry: Deregister the listener with "
            "AppEngine as handlers_head is NULL."));

        /* Deregister the handler from appengine */
        ENGAPIRCUConfigRegisterResponseHandler(NULL);
    }
}

static RCU_CONFIG_PROVIDER_LIST_ENTRY *GetResponseHandlerEntry(
                            _in_ RQS_API_HANDLE request_handle)
{
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler = f_provider_handlers_head;
    RCU_CONFIG_PROVIDER_LIST_ENTRY *entry = NULL;

    while (NULL != handler)
    {
        if (handler->request_handle == request_handle)
        {
            entry = handler;
            break;
        }
        handler = handler->next;
    }

    EPGE_DBG(("GetResponseHandlerEntry: notification_handler[%p]", entry));
    return entry;
}

static RQS_API_STATUS AddResponseHandlerEntry(
                            _in_ NatEnv         *env,
                            _in_ RQS_API_HANDLE request_handle,
                            _in_ jobject        jProviderObj,
                            _in_ jobject        jResponseHandler)
{
    RQS_API_STATUS                  status = RQS_API_STATUS_NOT_OK;
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler_list_entry = NULL;
    NAT_CLASSREF                    clsp = NULLVAL;
    i16                             firstMethodIndx = 0;

    handler_list_entry = GetResponseHandlerEntry(request_handle);
    if (NULL == handler_list_entry)
    {
        /* Entry not found, hence add a new entry in the list. */
        handler_list_entry = APIMalloc(sizeof(RCU_CONFIG_PROVIDER_LIST_ENTRY));
        if (handler_list_entry != NULL)
        {
            handler_list_entry->request_handle = request_handle;
            handler_list_entry->jProviderObj = jProviderObj;
            handler_list_entry->jResponseHandler = jResponseHandler;
            handler_list_entry->cb_env = env;

            clsp = NAT_GET_OBJCLASSREF(env, handler_list_entry->jResponseHandler);
            if (clsp != NULLVAL)
            {
#ifndef FEATURE_STANDARD_JNI
                firstMethodIndx = clsp->first_method_index;
#endif
                handler_list_entry->notify_status_methp =
                     NAT_GET_METHOD(env, clsp, firstMethodIndx, "response",
                                   "(BLcom/nds/core/rcuconfig/RCUConfigProvider;BI)V");
                 NAT_SET_PERSIST_OBJECT(env, handler_list_entry->jResponseHandler);

                 if (f_provider_handlers_head == NULL)
                 {
                    EPGE_DBG(("AddResponseHandlerEntry: 1st Entry "
                        "in the List. Registering Listener with AppEngine."));

                    handler_list_entry->next = NULL;

                    /* Register the listener only once with appengine */
                    ENGAPIRCUConfigRegisterResponseHandler(NotifyJava_RCUConfigResponse);
                 }
                 else
                 {
                    handler_list_entry->next = f_provider_handlers_head;
                 }
                 f_provider_handlers_head = handler_list_entry;
                 status = RQS_API_STATUS_OK;
            }
            else
            {
                EPGE_ERROR_DBG(("AddResponseHandlerEntry: NULL Handler"));
                APIFree(handler_list_entry);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("AddResponseHandlerEntry: Failed Memory allocation"));
        }
    }
    else
    {
        /* Entry already present. */
        status = RQS_API_STATUS_OK;
    }
    return status;
}

static void RemoveAllResponseHandlerList(void)
{
    RCU_CONFIG_PROVIDER_LIST_ENTRY  *handler_entry = NULL;
    RQS_API_EXTENDED_ERROR          ext_error = {0};

    EPGE_DBG(("RemoveAllResponseHandlerList"));

    /* Remove Search listener linked list */
    handler_entry = f_provider_handlers_head;
    while (NULL != handler_entry)
    {
        /* reset the head of the linked-list */
        f_provider_handlers_head = handler_entry->next;

        /* Stop all request */
        if (RQS_API_HANDLE_INVALID == handler_entry->request_handle)
        {
            (void)ENGAPIRCUConfigStop(
                    handler_entry->request_handle, &ext_error);
        }

        NAT_CLEAR_PERSIST_OBJECT(handler_entry->cb_env,
                                 handler_entry->jResponseHandler);

        APIFree(handler_entry);
        handler_entry = f_provider_handlers_head;
    }
}

