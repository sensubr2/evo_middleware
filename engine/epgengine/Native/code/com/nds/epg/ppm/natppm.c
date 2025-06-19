/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  nPVR                                                *
*  Task/Module Name    :  Native part of Unified Planner Module               *
*  File Name           :  natppm.c                                            *
*  Author              :  ShrinivasK                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with unified planner              *
*                      :                                                      *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT

/* System common headers */
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* System common headers */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers includes */
#include "apitype.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* PPM includes */
#include "apippm.h"

/* Interactive header includes */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "ppm.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "nds_comm.h"
#include "jni.h"
#include "com_nds.h"
#include "natlocator.h"
#include "natdata.h"
#include "natutil.h"
#include "nat.h"
#include "natppm.h"
#include "natsi.h"
#include "natxtvsi.h"
#include "natpurchase.h"
#include "appenglog.h"              /* For logging */

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)        EPGE_NATPPM_DBG(params)
#else
#define EPGE_DBG(params)
#endif

/* Presently there are only two PPM API String params for PPM */
/* Target Name, and title (both event and collection)         */
/* Define a new constant based on max size among the two      */

#define C_MAX_2(a, b)                         (((a) > (b)) ? (a) : (b))
#define C_MAX_3(a, b, c)                      C_MAX_2((C_MAX_2((a),(b))), (c))
#define C_MAX_4(a, b, c, d)                   C_MAX_2((C_MAX_2((a),(b))), \
                                                      (C_MAX_2((c),(d))))
#define C_MAX_8(a, b, c, d, e, f, g , h)      C_MAX_2((C_MAX_4((a),(b),(c),(d))), \
                                                      (C_MAX_4((e),(f),(g),(h))))

#define PPM_STRING_PARAM_MAX_SZ               C_MAX_8(EPGE_NV_MAX_EVENT_NAME_SIZE,              \
                                                      NAV_MAX_UDN_LEN,                          \
                                                      SYNOPSIS_MAX_SIZE,                        \
                                                      EPGE_MAX_CONTENT_URL_LEN,                 \
                                                      EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN,     \
                                                      EPGE_MAX_ASSET_ID_LENGTH,                 \
                                                      EPGE_MAX_FECM_LENGTH,                     \
                                                      EPGE_MAX_EPG_BIT_INFO_LENGTH)

#define PPM_VALIDATE_ARGS_JINT_RET(cond)                                                \
    if (cond)                                                                           \
    {                                                                                   \
        EPGE_ERROR_DBG(("%s#L%d : invalid params", __FILE__, __LINE__));                \
        return (jint) JNI_PARAM_ERROR;                                                  \
    }

#define PPM_VALIDATE_ARGS_VOID_RET(cond)                                                \
    if (cond)                                                                           \
    {                                                                                   \
        EPGE_ERROR_DBG(("%s#L%d : invalid params", __FILE__, __LINE__));                \
        return;                                                                         \
    }

#define MAX_PPM_CB_REQUEST_LIST_SZ              (10U)

#define GET_MIN_LENGTH(length_a, length_b)             \
                        ((length_a > length_b) ? length_b : length_a)

typedef struct
{
    char *name;                 /* name of the method                                       */
    char *signature;            /* signature of the listener obj (use javap tool to get it) */
} JMETHOD_PROPERTIES;           /* required in case of standard VM                          */

typedef struct _PPM_CALLBACK_DYNAMIC
{
    PPM_API_REQUEST_HANDLE request_handle;
    jobject jRequestorObj;
} PPM_CALLBACK_REQUEST_INFO;

typedef struct _PPM_CALLBACK_REQUEST_INFO
{
    PPM_CALLBACK_REQUEST_INFO info;
    BOOLEAN is_valid;
} PPM_CALLBACK_REQUEST_CACHE_ELEMENT;

typedef struct
{
    PPM_CALLBACK_REQUEST_CACHE_ELEMENT object[MAX_PPM_CB_REQUEST_LIST_SZ];
    USHORT count;
} PPM_REQUEST_OBJECT_CACHE;

/*-----------------------------S T A T I C    V A R I A B L E S----------------------------------*/
static NatEnv *gEnv = NULL;
static JNI_CALLBACK_OBJ_PROP f_planner_event_obj_prop = { 0 };

static PPM_REQUEST_OBJECT_CACHE f_planner_request_cache = { {{{0}}} };

/*--------------------------P R I V A T E    F U N C T I O N S-----------------------------------*/
static PPM_STATUS DeSerializePPMRequestInfo(_in_ NatEnv * env,
    _in_ jobject jReqInfoObj, _in_out_ PPM_REQUEST_INFO * request_info);

static PPM_STATUS DeSerializeRequestHash(_in_ NatEnv * env,
    _in_ jobject jParamDataObject, _in_ jint jParamType,
    _in_out_ PPM_API_PARAMETER * planner_param);

static PPM_STATUS DeSerialisePlannerIntegerParams(_in_ NatEnv *env,
    _in_ jobject jParamDataObject, _out_ ULONG * param);

static PPM_STATUS DeSerialisePlannerLongParams(_in_ NatEnv *env,
    _in_ jobject jParamDataObject, _out_ ULONG * param);

static PPM_STATUS DeSerialisePlannerBoolParams(_in_ NatEnv *env,
    _in_ jobject jParamDataObject, _out_ bool *param);

static PPM_STATUS DeSerialisePlannerStringParams(_in_ NatEnv * env,
    _in_ jobject jStringObject, _in_ USHORT max_len, _out_ PPM_API_STRING *param);

static PPM_STATUS DeSerialisePlannerContentLocParams(_in_ NatEnv * env,
    _in_ jobject jObjLocator, _out_ unsigned char **param);

static PPM_STATUS DeserialisePurchaseInfoParam(_in_ NatEnv *env,
    _in_ jobject jPurchaseObject, _out_ PPM_API_PURCHASE_INFO **param);

static PPM_STATUS DeserialisePurchaseAuxillaryDataParam(_in_ NatEnv *env,
    _in_ jobject jPurchaseAuxiliaryData, _out_ PPM_API_PURCHASE_AUXILIARY_DATA **param);

static PPM_STATUS DeserialisePlannerDVBEventInfoParam(_in_ NatEnv *env,
    _in_ jobject jDVBEventImplObject, _out_ PPM_API_DVB_EVENT_INFO **param);

static PPM_STATUS DeSerialiseIPEventInfoParam(_in_ NatEnv* env,
        _in_ jobject jIPEventImpl, _out_ PPM_API_IP_EVENT_INFO **param);

static PPM_STATUS  DeSerialiseSessionConfigurationParam(NatEnv* env,
        _in_ jobject jSessionConfig, _out_ PPM_API_SESSION_CONFIG **param);

static PPM_STATUS  DeSerialiseSessionControlDataParam(NatEnv* env,
    _in_ jobject jSessionControl, _out_ PPM_API_SESSION_CONTROL_DATA **param);

static PPM_STATUS DeserialiseTBRInfoParam(_in_ NatEnv *env,
    _in_ jobject jTBRInfoImplObject, _out_ PPM_API_TBR_INFO **param);

static PPM_STATUS DeserialisePlannerFolderInfoParam(_in_ NatEnv *env,
    _in_ jobject jFolderImplObject, _out_ uint32_t *param);

static PPM_STATUS JavaStringToDVBPPMAPIString(_in_ NatEnv* env,
    _in_ jstring jStringObject, _in_ USHORT max_len,
    _in_ USHORT encoding, _out_ PPM_API_STRING **ppm_api_string);

static PPM_STATUS JavaByteArrayToPPMAPIString(_in_ NatEnv* env,
    _in_ jbyteArray jByteArrayObject,
    _in_ USHORT max_len, _out_ PPM_API_STRING **ppm_api_string);

static PPM_STATUS JavaByteArrayToPPMAPIStringEx(_in_ NatEnv* env, _in_ jbyteArray jObject,
    _in_ USHORT max_len, _out_ PPM_API_STRING *ppm_api_string);

static void SetPPMNotificationCallBack(_in_ NatEnv * env,
    _in_out_ JNI_CALLBACK_OBJ_PROP *ppm, _in_ PPM_NOTIFICATION_TYPES type,
    _in_ jobject jListenerObj, _in_ void *handler, _in_ JMETHOD_PROPERTIES *prop);

static void NotifyJava_PlannerEvent(_in_ PLANNER_EVENT_DATA *planner_event_data);

static void NotifyJava_PlannerRequestResponse(_in_ ULONG request_handle,
    _in_ PPM_API_STATUS ppm_status, _in_ PLANNER_RESPONSE_EXTRA_INFO *extra_info);

static BOOLEAN FindFreeSlotInRequestInfoCache(_out_ USHORT * slot);

static PPM_STATUS AddToRequestInfoCache(_in_ USHORT slot,
    _in_ PPM_CALLBACK_REQUEST_INFO *ppm_cb_request_info);

static PPM_STATUS GetRequestInfoFromCacheByRequestHandle(
    _in_ PPM_API_REQUEST_HANDLE request_handle,
    _out_ PPM_CALLBACK_REQUEST_INFO *ppm_cb_request_info, _out_ USHORT *slot);

static PPM_STATUS RemoveFromRequestInfoCache(_in_ USHORT slot);

static PPM_STATUS RemoveFromRequestInfoCache(_in_ USHORT slot);

static void RequestObjFinalizer(_in_ NatEnv *env , _in_ jobject jRequestObj);

static PPM_STATUS CreatePPMCbRequestInfo(_in_ NatEnv *env,
    _in_ jobject jRequestObj, _out_ PPM_CALLBACK_REQUEST_INFO *ppm_cb_request_info);

static void FreePPMParams(_in_ PPM_REQUEST_INFO * ppm_req_info);

static void DestroyRequestInfoCache(void);

static void FreePurchaseInfoParam(_in_ PPM_API_PURCHASE_INFO **purchase_info);

static void FreePurchaseAuxillaryDataParam(
    _in_ PPM_API_PURCHASE_AUXILIARY_DATA **purchase_aux_data);

static void FreeIPEventInfoParam(_in_ PPM_API_IP_EVENT_INFO **ip_event_info);

static void FreeDVBEventInfoParam(_in_ PPM_API_DVB_EVENT_INFO **dvb_event_info);

static void FreeSessionConfigParam(PPM_API_SESSION_CONFIG **session_config);

static void FreeSessionControlDataParam(PPM_API_SESSION_CONTROL_DATA **session_control);

static void FreeTBRInfoParam(_in_ PPM_API_TBR_INFO **tbr_info);

static void FreeServiceInfoParam(_in_ PPM_API_SERVICE_INFO **service_info);

static void FreePPMAPIStringParam(_in_ PPM_API_STRING **ppm_string);

static void FreePPMAPIStringParamEx(_in_ PPM_API_STRING *ppm_string);

/*----------------------------------------------------------------------------*/
NATEXPORT void NATCALL NATPPM_natSetPPMNotificationCallBack(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jPPMListener)
{
    JMETHOD_PROPERTIES mprop = { "plannerEventStatus", "(Ljava/lang/String;IIIII)V"};

    PPM_VALIDATE_ARGS_VOID_RET(NULL == env);

    SetPPMNotificationCallBack(env, &f_planner_event_obj_prop,
                               PPM_PLANNER_EVENT, jPPMListener,
                               NotifyJava_PlannerEvent, &mprop);
}

/*----------------------------------------------------------------------------*/
NATEXPORT jint NATCALL NATPPM_natCreatePlannerRequest(_in_ NatEnv *env,
    _in_ jobject jPPMRequestObj, _in_ jint jReqType)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    JNI_PLANNER_REQUEST_REF jni_planner_req = NULLVAL;
    PPM_REQUEST_INFO ppm_req_info = { 0 };
    jobject jPPMReqInfo = 0;
    USHORT slot = 0;
    PPM_CALLBACK_REQUEST_INFO ppm_cb_request_info = { 0 };

    PPM_VALIDATE_ARGS_JINT_RET((NULL == env) || (0 == jPPMRequestObj));

    if (TRUE != FindFreeSlotInRequestInfoCache(&slot))
    {
        ppm_status = PPM_STATUS_MAX_REQUEST;
    }
    else
    {
        jni_planner_req =
            (JNI_PLANNER_REQUEST_REF) NAT_GET_OBJREF(env, jPPMRequestObj);
        if (NULL != jni_planner_req)
        {
            jPPMReqInfo = NAT_GET_OBJECT(env, jni_planner_req, reqInfo,
                                         "Lcom/nds/epg/ppm/PlannerRequestInfo;");
            if (0 != jPPMReqInfo)
            {
                ppm_status =
                    DeSerializePPMRequestInfo(env, jPPMReqInfo, &ppm_req_info);
            }
        }

        if (PPM_STATUS_OK == ppm_status)
        {
            ppm_status =
                ENGAPIPPMCreateRequest((PPM_API_REQUEST_OPERATION_TYPE) jReqType,
                                       &ppm_req_info, &request_handle);
        }

        if (PPM_STATUS_OK == ppm_status)
        {
            /* Update the request handle */
            jni_planner_req =
                (JNI_PLANNER_REQUEST_REF) NAT_GET_OBJREF(env, jPPMRequestObj);
            if (NULL != jni_planner_req)
            {
                NAT_SET_LONG_FROM_CINT(env, jni_planner_req, reqHandle,
                                       (ULONG) request_handle);

                ppm_status =
                    CreatePPMCbRequestInfo(env, jPPMRequestObj,
                                           &ppm_cb_request_info);

                if (PPM_STATUS_OK == ppm_status)
                {
                    gEnv = env;
                    ppm_status =
                        AddToRequestInfoCache(slot, &ppm_cb_request_info);
                    if (PPM_STATUS_OK != ppm_status)
                    {
                        /* The below code is fail safe, since
                           FindFreeSlotInRequestInfoCache is checked
                           AddToRequestInfoCache should not fail */

                        /* Failure, so destroy request */
                        NAT_CLEAR_PERSIST_OBJECT(env,
                                                 ppm_cb_request_info.jRequestorObj);
                        RemoveFromRequestInfoCache(slot);
                        ENGAPIPPMDestroyRequest(request_handle);
                    }
                }
#ifndef FEATURE_STANDARD_JNI
                if (PPM_STATUS_OK == ppm_status)
                {
                    /* Set the finalizer for this dataset handle. */
                    uChaiSetFinalizeCallback(env, jPPMRequestObj,
                                             RequestObjFinalizer);
                }
#endif
            }
            else
            {
                ppm_status = PPM_STATUS_NOT_OK;
            }
        }
        FreePPMParams(&ppm_req_info);
    }

    EPGE_DBG(("NATPPM_natCreatePlannerRequest : ppm_status = [%d]",
              ppm_status));

    return (jint) ppm_status;
}

/*----------------------------------------------------------------------------*/
NATEXPORT jint NATCALL NATPPM_natSend(_in_ NatEnv *env, jobject thisObj,
    _in_ jlong jRequestHandle)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    PPM_VALIDATE_ARGS_JINT_RET(NULL == env);

    ppm_status = ENGAPIPPMExecuteRequest(NAT_GET_LONG_LO(jRequestHandle));

    EPGE_DBG(("NATPPM_natSend : ppm_status = [%d]", ppm_status));

    return (jint) ppm_status;
}

/*----------------------------------------------------------------------------*/
NATEXPORT jint NATCALL NATPPM_natDestroy(_in_ NatEnv *env,
    _in_ jobject jPPMRequestObj)
{
    JNI_PLANNER_REQUEST_REF jni_planner_req = NULLVAL;
    PPM_API_REQUEST_HANDLE request_handle = 0;
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_CALLBACK_REQUEST_INFO ppm_cb_request_info = { 0 };
    USHORT slot = 0;

    PPM_VALIDATE_ARGS_JINT_RET((NULL == env) || (0 == jPPMRequestObj));

    jni_planner_req =
        (JNI_PLANNER_REQUEST_REF) NAT_GET_OBJREF(env, jPPMRequestObj);
    if (NULL != jni_planner_req)
    {
        request_handle =
            NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_planner_req, reqHandle));

        ppm_status = ENGAPIPPMDestroyRequest(request_handle);

        /* This request execution is in progress                            */
        /* Override status OK, and remove request entry from cache.         */
        /* If there is a response for request which does not have entry     */
        /* entry in cache, the request will have to be destroyed once again */
        if (PPM_STATUS_ILLEGAL_OPERATION == ppm_status)
        {
            ppm_status = PPM_STATUS_OK;
        }

        /* Remove entry from cache */
        if (PPM_STATUS_OK ==
            GetRequestInfoFromCacheByRequestHandle(request_handle,
                                                   &ppm_cb_request_info, &slot))
        {
            ppm_status = RemoveFromRequestInfoCache(slot);
        }
    }

    EPGE_DBG(("NATPPM_natDestroy : ppm_status = [%d]", ppm_status));

    return (jint) ppm_status;
}


/*----------------------------------------------------------------------------*/
void com_nds_core_epg_ppm_shutdown(void)
{
    EPGE_DBG(("com_nds_core_epg_ppm_shutdown : called "));

    if((NULL != gEnv) && (0 != f_planner_event_obj_prop.jCallBkObj))
    {
        NAT_CLEAR_PERSIST_OBJECT(gEnv, f_planner_event_obj_prop.jCallBkObj);
    }

    ENGAPIPPMRegisterNotificationHandler(PPM_PLANNER_EVENT, NULL);
    ENGAPIPPMRegisterNotificationHandler(PPM_PLANNER_REQUEST, NULL);
    DestroyRequestInfoCache();
}

/*----------------------------------------------------------------------------*/
NATEXPORT void NATCALL NATPPM_natDispose(_in_ NatEnv * env,
                                         _in_ jobject jRequestObj)
{
    RequestObjFinalizer(env, jRequestObj);
    return;
}

/*----------------------------------------------------------------------------*/
static PPM_STATUS DeSerializePPMRequestInfo(_in_ NatEnv * env,
    _in_ jobject jReqInfoObj, _in_out_ PPM_REQUEST_INFO * request_info)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    JNI_PLANNER_REQUEST_INFO_REF jni_ppm_request_info = NULLVAL;
    JNI_PLANNER_REQUEST_DATA_REF jni_ppm_request_data = NULLVAL;
    jobject jPPMReqData = 0;
    jobjectArray jReqDataArray = 0;
    jobjectArray jReqParamArray = 0;
    jintArray jReqParamTypeArray = 0;
    jint *jReqParamTypeArrayRef = NULL;
    u16 req_data_array_len = 0;
    u16 array_len = 0;
    USHORT size_in_bytes = 0;
    USHORT count = 0;
    USHORT array_idx = 0;
    u16 s_arr_len = 0;

    /* param validation not required as its done in caller */

    jni_ppm_request_info =
        (JNI_PLANNER_REQUEST_INFO_REF) NAT_GET_OBJREF(env, jReqInfoObj);

    if (NULLVAL != jni_ppm_request_info)
    {
        jReqDataArray =
            NAT_GET_OBJECT(env, jni_ppm_request_info, reqData,
                           "[Lcom/nds/core/epg/ppm/PlannerRequestInfoImpl$RequestData;");

        if (0 != jReqDataArray)
        {
            req_data_array_len = NAT_GET_ARRAY_LEN(env, jReqDataArray);
            for (array_idx = 0; array_idx < req_data_array_len; array_idx++)
            {
                jPPMReqData = NAT_GET_OBJECTARRAY_ELEMENT(env, jReqDataArray, array_idx);
                jni_ppm_request_data = (JNI_PLANNER_REQUEST_DATA_REF) NAT_GET_OBJREF(env, jPPMReqData);
                jReqParamTypeArray = NAT_GET_OBJECT(env, jni_ppm_request_data, reqParamType,
                                                    NAT_SIG_JINT_ARR);
                array_len += NAT_GET_ARRAY_LEN(env, jReqParamTypeArray);
            }
        }
    }

    if (0 < array_len)
    {
        size_in_bytes = sizeof(PPM_API_PARAMETER) * array_len;
        request_info->config_params = APIMalloc(size_in_bytes);
    }

    if (NULL != request_info->config_params)
    {
        memset(request_info->config_params, 0x00, size_in_bytes);
        for (array_idx = 0; array_idx < req_data_array_len; array_idx++)
        {
            jPPMReqData =
                NAT_GET_OBJECTARRAY_ELEMENT(env, jReqDataArray, array_idx);

            if (0 != jPPMReqData)
            {
                jni_ppm_request_data =
                    (JNI_PLANNER_REQUEST_DATA_REF) NAT_GET_OBJREF(env, jPPMReqData);

                jReqParamArray =
                    NAT_GET_OBJECT(env, jni_ppm_request_data, requestParamData,
                                   NAT_SIG_JOBJ_ARR);
                jReqParamTypeArray =
                    NAT_GET_OBJECT(env, jni_ppm_request_data, reqParamType,
                                   NAT_SIG_JINT_ARR);
            }

            if ((0 != jReqParamTypeArray) && (0 != jReqParamArray))
            {
                jReqParamTypeArrayRef =
                    NAT_GET_INTARRAY_ELEMENTS(env, jReqParamTypeArray);

                if (NULL != jReqParamTypeArrayRef)
                {
                    array_len = NAT_GET_ARRAY_LEN(env, jReqParamTypeArray);

                    EPGE_DBG(("DeSerializePPMRequestInfo : Total req params set by APP = %d, index = [%d]",
                              array_len, array_idx));
                    for (count = 0; count < array_len; count++)
                    {
                        /* assign item id / request id */
                        request_info->config_params[count+s_arr_len].item_indx =
                            array_idx;

                        ppm_status =
                            DeSerializeRequestHash(env,
                                                   NAT_GET_OBJECTARRAY_ELEMENT(env,
                                                                               jReqParamArray,
                                                                               count),
                                                   jReqParamTypeArrayRef[count],
                                                   &request_info->config_params[(count + s_arr_len)]);

                        if (PPM_STATUS_OK != ppm_status)
                        {
                            break;
                        }
                    }
                    s_arr_len += count;
                }

                /* Release jint native array memory */
                if (NULL != jReqParamTypeArrayRef)
                {
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, jReqParamTypeArray,
                                                  jReqParamTypeArrayRef);
                }

                /* If there was failure in deserializing, don't continue */
                if (PPM_STATUS_OK != ppm_status)
                {
                    break;
                }
            }
        }
        request_info->no_of_params = s_arr_len;
    }

    EPGE_DBG(("DeSerializePPMRequestInfo : ppm_status = [%d]", ppm_status));
    return ppm_status;
}

/*----------------------------------------------------------------------------*/
static PPM_STATUS DeSerializeRequestHash(_in_ NatEnv * env,
    _in_ jobject jParamDataObject, _in_ jint jParamType,
    _in_out_ PPM_API_PARAMETER * planner_param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    PPM_VALIDATE_ARGS_JINT_RET(0 == jParamDataObject);

    EPGE_DBG(("DeSerializeRequestHash : jParamType = [%d]", jParamType));

    switch (jParamType)
    {
    case PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER:
        /* content locator */
        ppm_status =
            DeSerialisePlannerContentLocParams(env, jParamDataObject,
                                               &planner_param->params.content_identifier);
        break;
    case PPM_API_PARAMETER_TYPE_TARGET:
        /* string */
        ppm_status =
            DeSerialisePlannerStringParams(env, jParamDataObject,
                                           NAV_MAX_UDN_LEN,
                                           &planner_param->params.target);
        break;
    /*--------------------------INTEGER--------------------------*/
    case PPM_API_PARAMETER_TYPE_TARGET_TYPE:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.target_type);
        break;
    case PPM_API_PARAMETER_TYPE_BOOKING_TYPE:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.booking_type);
        break;
    case PPM_API_PARAMETER_TYPE_BOOKING_PRIORITY:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.booking_priority);
        break;
    case PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.update_type);
        break;
    case PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.cancellation_type);
        break;
    case PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.last_viewed_position);
        break;

    case PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.booking_strategy);
        break;

    case PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.booking_recurrence);
        break;

    /*--------------------------BOOLEAN--------------------------*/
    case PPM_API_PARAMETER_TYPE_LOCK_OPTION:
        ppm_status =
            DeSerialisePlannerBoolParams(env, jParamDataObject,
                                         &planner_param->params.lock);
        break;
    case PPM_API_PARAMETER_TYPE_KEEP_OPTION:
        ppm_status =
            DeSerialisePlannerBoolParams(env, jParamDataObject,
                                         &planner_param->params.keep);
        break;
    case PPM_API_PARAMETER_TYPE_COPY_FLAG:
        ppm_status =
            DeSerialisePlannerBoolParams(env, jParamDataObject,
                                         &planner_param->params.copy_flag);
        break;
    case PPM_API_PARAMETER_TYPE_AUTO_DELETE_OPTION:
        ppm_status =
            DeSerialisePlannerBoolParams(env, jParamDataObject,
                                         &planner_param->params.auto_delete_option);
        break;
    case PPM_API_PARAMETER_TYPE_SAVE_FROM_RB_OPTION:
        ppm_status =
            DeSerialisePlannerBoolParams(env, jParamDataObject,
                                         &planner_param->params.save_from_rb_option);
        break;
    case PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT:
        ppm_status =
            DeSerialisePlannerBoolParams(env, jParamDataObject,
                                         &planner_param->params.ignore_conflict);
        break;
    case PPM_API_PARAMETER_TYPE_VIEWED_STATUS:
        ppm_status =
            DeSerialisePlannerBoolParams(env, jParamDataObject,
                                         &planner_param->params.viewed_status);
        break;
    case PPM_API_PARAMETER_TYPE_PROGRESSIVE_PLAYBACK_OPTION:
        ppm_status =
            DeSerialisePlannerBoolParams(env, jParamDataObject,
                                         &planner_param->params.progressive_playback_option);
        break;
    case PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION:
        ppm_status =
            DeSerialisePlannerBoolParams(env, jParamDataObject,
                                         &planner_param->params.is_autotune);
        break;
    case PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED:
        ppm_status =
            DeSerialisePlannerBoolParams(env, jParamDataObject,
                                         &planner_param->params.is_reminder_accepted);
        break;

    /*--------------------------LONG--------------------------*/
    case PPM_API_PARAMETER_TYPE_GROUP_ID:
        ppm_status =
            DeSerialisePlannerLongParams(env, jParamDataObject,
                                         (ULONG *)&planner_param->params.group_id);
        break;
    case PPM_API_PARAMETER_TYPE_FINAL_EXPIRY_DATE:
        ppm_status =
            DeSerialisePlannerLongParams(env, jParamDataObject,
                                         (ULONG *)&planner_param->params.final_expiration_date);
        break;

    /*-------------------------OTHERS------------------------*/
    case PPM_API_PARAMETER_TYPE_PURCHASE_INFO:
        ppm_status =
            DeserialisePurchaseInfoParam(env, jParamDataObject,
                                         &planner_param->params.purchase_info);
        break;

    case PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA:
        ppm_status =
            DeserialisePurchaseAuxillaryDataParam(env, jParamDataObject,
                                                  &planner_param->params.aux_data);
        break;

    case PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION:
        ppm_status =
            DeSerialiseSessionConfigurationParam(env, jParamDataObject,
                                                 &planner_param->params.session_config);
        break;

    case PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA:
        ppm_status =
            DeSerialiseSessionControlDataParam(env, jParamDataObject,
                                               &planner_param->params.session_control);
        break;

    case PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION:
        ppm_status =
            DeSerialiseIPEventInfoParam(env, jParamDataObject,
                                        &planner_param->params.ip_event_info);
        break;

    case PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION:
        ppm_status =
            DeserialisePlannerDVBEventInfoParam(env, jParamDataObject,
                                                &planner_param->params.dvb_event_info);
        break;

    case PPM_API_PARAMETER_TYPE_TBR_INFO:
        ppm_status =
            DeserialiseTBRInfoParam(env, jParamDataObject,
                                    &planner_param->params.tbr_info);
        break;

    case PPM_API_PARAMETER_TYPE_FOLDER_ID:
        ppm_status =
            DeserialisePlannerFolderInfoParam(env, jParamDataObject,
                                              &planner_param->params.folder_id);
        break;

    case PPM_API_PARAMETER_TYPE_COLLECTION_TITLE:
        /* string */
        ppm_status =
            DeSerialisePlannerStringParams(env, jParamDataObject,
                                           EPGE_NV_MAX_EVENT_NAME_SIZE,
                                           &(planner_param->params.collection_title));
        break;

    case PPM_API_PARAMETER_TYPE_COLLECTION_MAX_EVENTS:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.max_collection_events);
        break;

    case PPM_API_PARAMETER_TYPE_FETCH:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.fetch_type);
        break;
		
    case PPM_API_PARAMETER_TYPE_DISK_PARTITION:
        ppm_status =
            DeSerialisePlannerIntegerParams(env, jParamDataObject,
                                            (ULONG *)&planner_param->params.disk_partition_type);
        break;

    default:
        break;
    } /* switch (jParamType) */

    if (PPM_STATUS_OK == ppm_status)
    {
        planner_param->parameter_type =
            (PPM_API_PARAMETER_TYPE) jParamType;
    }

    return ppm_status;
}

/*-----------------------------------------------------------------------------------------------*/
static PPM_STATUS DeSerialisePlannerIntegerParams(_in_ NatEnv *env,
    _in_ jobject jParamDataObject, _out_ ULONG * param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    NAT_INT_OBJREF jni_int_param = NULLVAL;

    jni_int_param = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jParamDataObject);
    if (NULL != jni_int_param)
    {
        *param = NAT_GET_INT(env, jni_int_param, value);
        ppm_status = PPM_STATUS_OK;
    }

    EPGE_DBG(("DeSerialisePlannerIntegerParams : ppm_status = [%d]",
              ppm_status));

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
static PPM_STATUS DeSerialisePlannerLongParams(_in_ NatEnv *env,
    _in_ jobject jParamDataObject, _out_ ULONG * param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    NAT_LONG_OBJREF jni_long_param = NULLVAL;

    jni_long_param = (NAT_LONG_OBJREF) NAT_GET_OBJREF(env, jParamDataObject);
    if (NULL != jni_long_param)
    {
        *param = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_long_param, value));
        ppm_status = PPM_STATUS_OK;
    }

    EPGE_DBG(("DeSerialisePlannerLongParams : ppm_status = [%d]", ppm_status));

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
static PPM_STATUS DeSerialisePlannerBoolParams(_in_ NatEnv *env,
    _in_ jobject jParamDataObject, _out_ bool *param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    NAT_BOOLEAN_OBJREF jni_bool_param = NULLVAL;

    jni_bool_param = (NAT_BOOLEAN_OBJREF) NAT_GET_OBJREF(env, jParamDataObject);
    if (NULL != jni_bool_param)
    {
        *param = (bool) NAT_GET_BOOLEAN(env, jni_bool_param, value);
        ppm_status = PPM_STATUS_OK;
    }

    EPGE_DBG(("DeSerialisePlannerBoolParams : ppm_status = [%d]", ppm_status));

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java String object to, native PPM_API_STRING */
static PPM_STATUS DeSerialisePlannerDVBStringParams(_in_ NatEnv * env,
    _in_ jobject jStringObject, _in_ USHORT max_len, _out_ PPM_API_STRING **param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    if ((0 != jStringObject) && (NULL != param))
    {
        ppm_status =
            JavaStringToDVBPPMAPIString(env, jStringObject, max_len, ENGAPIXTVEIMGetDefaultVODAssetEncodingType(), param);
    }
    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java String object to, native PPM_API_STRING */
static PPM_STATUS DeSerialisePlannerStringParams(_in_ NatEnv * env,
    _in_ jobject jStringObject, _in_ USHORT max_len, _out_ PPM_API_STRING *param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    if ((0 != jStringObject) && (NULL != param))
    {
        ppm_status =
            JavaByteArrayToPPMAPIStringEx(env, jStringObject, max_len, param);
    }
    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java Locator object to, native content identifier */
static PPM_STATUS DeSerialisePlannerContentLocParams(_in_ NatEnv * env,
    _in_ jobject jObjLocator, _out_ unsigned char **param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    LOCATOR loc = {0};
    JNI_LOCATOR jni_loc = { 0 };
    UBYTE *content_identifier = NULL;
    USHORT str_len = 0;

    if (OK !=
        NATLOCATOR_DeSerialiseLocator(env, jObjLocator, &jni_loc))
    {
        EPGE_ERROR_DBG(("DeSerialisePlannerContentLocParams : "
                        "NATLOCATOR_DeSerialiseLocator FAILED"));
    }
    else if (OK !=
             NATLOCATOR_EngineLocatorFromJNI(env, &jni_loc, &loc))
    {
        EPGE_ERROR_DBG(("DeSerialisePlannerContentLocParams : "
                        "NATLOCATOR_EngineLocatorFromJNI FAILED"));
    }
    else if (OK != APPBASE_UpdateContentIdentifier(&loc))
    {
        EPGE_ERROR_DBG(("DeSerialisePlannerContentLocParams : "
                        "Unable to retrieve Content Identifier"));
    }
    else
    {
        APIStrLen(loc.content_identifier, &str_len);
        if (str_len > 0)
        {
            /* this memory should be freed later */
            content_identifier = APIMalloc(str_len);
            if (NULL != content_identifier)
            {
                APIStrnCpy(content_identifier, loc.content_identifier, str_len);
                memcpy(content_identifier, loc.content_identifier, str_len);
                content_identifier[str_len - 1] = '\0';
                *param = content_identifier;
                ppm_status = PPM_STATUS_OK;
            }
            else
            {
                EPGE_ERROR_DBG(("DeSerialisePlannerContentLocParams : " \
                                "APIMalloc FAILED"));
            }
        }
    }

    EPGE_DBG(("DeSerialisePlannerContentLocParams : status = [%d]",
              ppm_status));

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java DVB Event Info object to, native PPM_API_DVB_EVENT_INFO */
static PPM_STATUS DeserialisePlannerDVBEventInfoParam(_in_ NatEnv *env,
    _in_ jobject jDVBEventImplObject, _out_ PPM_API_DVB_EVENT_INFO **param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    JNI_DVB_EVENT_IMPL_REF jni_dvb_event_ref = NULLVAL;
    GENERIC_EVENT_CATEGORY evt_category = { 0 };
    jobject evt_objcategory = 0;
    jobject temp_object = 0;

    if ((NULL != param) && (0 != jDVBEventImplObject))
    {
        jni_dvb_event_ref =
            (JNI_DVB_EVENT_IMPL_REF) NAT_GET_OBJREF(env, jDVBEventImplObject);
    }

    if (NULLVAL != jni_dvb_event_ref)
    {
        *param = APIMalloc(sizeof(PPM_API_DVB_EVENT_INFO));
        if (NULL != *param)
        {
            memset(*param, 0x00, sizeof(PPM_API_DVB_EVENT_INFO));
            (*param)->event_start_time =
                (uint32_t) NAT_GET_INT(env, jni_dvb_event_ref, evtStratTime);
            (*param)->event_duration =
                (uint32_t) (NAT_GET_INT(env, jni_dvb_event_ref, evtDuration)) /
                1000;
            (*param)->rating =
                (uint32_t) NAT_GET_INT(env, jni_dvb_event_ref, evtRating);
            (*param)->content =
                (uint32_t) NAT_GET_INT(env, jni_dvb_event_ref, evtUserNibble);

            evt_objcategory =
                NAT_GET_OBJECT(env, jni_dvb_event_ref, evtCategory,
                               "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;");
            if (0 != evt_objcategory)
            {
                NATSI_DeSerialiseGenericEventCategoryImplObj(env,
                                                             evt_objcategory,
                                                             &evt_category);
                (*param)->genre = (uint32_t) evt_category.EventCategory;
            }

            ppm_status = PPM_STATUS_OK;

            temp_object =
                NAT_GET_OBJECT(env, jni_dvb_event_ref, evtName, NAT_SIG_JSTRING);

            JavaStringToDVBPPMAPIString(env, temp_object,
                                        EPGE_NV_MAX_EVENT_NAME_SIZE,
                                        ENGAPIXTVEIMGetDefaultVODAssetEncodingType(),
                                        &((*param)->event_name));

            temp_object =
                NAT_GET_OBJECT(env, jni_dvb_event_ref, evtDesc, NAT_SIG_JSTRING);

            /* Event description is not mandatory */
            JavaStringToDVBPPMAPIString(env, temp_object,
                                        SYNOPSIS_MAX_SIZE,
                                        ENGAPIXTVEIMGetDefaultVODAssetEncodingType(),
                                        &((*param)->ext_event_desc));
        }
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java Purchase object to, native PPM_API_PURCHASE_INFO */
static PPM_STATUS DeserialisePurchaseInfoParam(_in_ NatEnv *env,
    _in_ jobject jPurchaseObject, _out_ PPM_API_PURCHASE_INFO **param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    STATUS status = ERROR;
    PURCHASE_INFO purchase_info = { 0 };
    PPM_API_PURCHASE_INFO *p_ppm_purchase_info = NULL;

    if ((0 != jPurchaseObject) && (NULL != param))
    {
        status =
            NATPURCHASE_DeSerializePurchase(env, jPurchaseObject,
                                            &purchase_info);
    }

    if (OK == status)
    {
        if (NULL !=
            (p_ppm_purchase_info = APIMalloc(sizeof(PPM_API_PURCHASE_INFO))))
        {
            /* Values for PPM_API_PPV_TYPE and PPV_TYPE are in sync */
            p_ppm_purchase_info->ppv_type =
                (PPM_API_PPV_TYPE) purchase_info.ppv_type;
            p_ppm_purchase_info->expiration_date =
                purchase_info.purchase_id_data.expiration_date;
            p_ppm_purchase_info->viewed = purchase_info.purchase_id_data.viewed;

            p_ppm_purchase_info->purchase_slot_number =
                (uint32_t) purchase_info.purchase_slot_number;
            p_ppm_purchase_info->purchase_date =
                purchase_info.purchase_id_extra_data.purchase_date;
            p_ppm_purchase_info->final_expiration_date =
                purchase_info.final_expiration_date;

            p_ppm_purchase_info->nvram_slot_number =
                purchase_info.nvram_slot_number;
            p_ppm_purchase_info->entitlement_type =
                purchase_info.entitlement_type;
            p_ppm_purchase_info->entitlement_status =
                purchase_info.entitlement_status;
            p_ppm_purchase_info->reported =
                purchase_info.purchase_id_data.reported;
            p_ppm_purchase_info->ca_service_id =
                purchase_info.purchase_id_extra_data.ca_service_id;

            if (NULL !=
                (p_ppm_purchase_info->price_array.pString =
                 APIMalloc(EPGE_MAX_PRICE_STRING_LENGTH + 1)))
            {
                memcpy(p_ppm_purchase_info->price_array.pString,
                       purchase_info.price_array, EPGE_MAX_PRICE_STRING_LENGTH);
                p_ppm_purchase_info->price_array.
                    pString[EPGE_MAX_PRICE_STRING_LENGTH] = '\0';
                p_ppm_purchase_info->price_array.string_len =
                    EPGE_MAX_PRICE_STRING_LENGTH;
            }

            if (NULL !=
                (p_ppm_purchase_info->ex_purchase_data.pString =
                 APIMalloc(EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE + 1)))
            {
                memcpy(p_ppm_purchase_info->ex_purchase_data.pString,
                       purchase_info.ex_purchase_data,
                       EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);
                p_ppm_purchase_info->ex_purchase_data.
                    pString[EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE] = '\0';
                p_ppm_purchase_info->ex_purchase_data.string_len =
                    EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE;
            }

            *param = p_ppm_purchase_info;
            ppm_status = PPM_STATUS_OK;
        }
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java Purchase Auxillary data object to, native PPM_API_PURCHASE_AUXILIARY_DATA */
static PPM_STATUS DeserialisePurchaseAuxillaryDataParam(_in_ NatEnv *env,
    _in_ jobject jPurchaseAuxiliaryData, _out_ PPM_API_PURCHASE_AUXILIARY_DATA **param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    STATUS status = ERROR;
    PURCHASE_AUXILIARY_DATA aux_data = { 0 };
    PPM_API_PURCHASE_AUXILIARY_DATA *p_ppm_purchase_aux_data = NULL;

    if ((0 != jPurchaseAuxiliaryData) && (NULL != param))
    {
        status =
            NATPURCHASE_SerializePurchaseAuxiliaryData(env,
                                                       jPurchaseAuxiliaryData,
                                                       &aux_data);
    }

    if (OK == status)
    {
        if (NULL !=
            (p_ppm_purchase_aux_data = APIMalloc(sizeof(PPM_API_PURCHASE_AUXILIARY_DATA))))
        {
            p_ppm_purchase_aux_data->offer_id = aux_data.offer_id;
            /* Values for PPM_API_PURCHASE_ACTION_TYPE and LPS_PURCHASE_ACTION_TYPE are in sync */
            p_ppm_purchase_aux_data->action_type = aux_data.action_type;

            *param = p_ppm_purchase_aux_data;
            ppm_status = PPM_STATUS_OK;
        }
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java String object to, native PPM_API_STRING */
static PPM_STATUS JavaStringToDVBPPMAPIString(_in_ NatEnv* env, _in_ jstring jStringObject,
        _in_ USHORT max_len, _in_ USHORT encoding, _out_ PPM_API_STRING **ppm_api_string)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    UBYTE string[PPM_STRING_PARAM_MAX_SZ] = { 0 };
    USHORT length = 0;

    if ((0 != jStringObject) && (NULL != ppm_api_string))
    {
        if (PPM_STRING_PARAM_MAX_SZ >= max_len)
        {
            JavaStringToDVBCUBYTEArray(env, jStringObject, string, max_len,
                                       encoding);
            if ((OK == APIStrLen(string, &length)) && (length > 1))
            {
               ppm_status =
                    ENGAPIPPMCreateStringParameter(ppm_api_string, string,
                                                   length);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("Exceed length, Failed"));
            ppm_status = PPM_STATUS_NOT_OK;
        }
    }
    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java ByteArray object to, native PPM_API_STRING */
static PPM_STATUS JavaByteArrayToPPMAPIStringEx(_in_ NatEnv* env, _in_ jbyteArray jObject,
    _in_ USHORT max_len, _out_ PPM_API_STRING *ppm_api_string)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    USHORT length = 0;
    UBYTE byte_array[PPM_STRING_PARAM_MAX_SZ] = { 0 };

    if ((0 != jObject) && (NULL != ppm_api_string))
    {
        length = NAT_GET_ARRAY_LEN(env, jObject);
    }

    if (length > 0)
    {
        JavaByteArrayToCUBYTEArray(env, jObject, byte_array, max_len);
        length = GET_MIN_LENGTH(length, max_len);
        ppm_status =
            ENGAPIPPMCreateStringParameterEx(ppm_api_string, byte_array, length);
    }
    return (ppm_status);
}

/*----------------------------------------------------------------------------*/
/* @brief : Java ByteArray object to, native PPM_API_STRING */
static PPM_STATUS JavaByteArrayToPPMAPIString(_in_ NatEnv* env, _in_ jbyteArray jObject,
    _in_ USHORT max_len, _out_ PPM_API_STRING **ppm_api_string)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    USHORT length = 0;
    UBYTE byte_array[PPM_STRING_PARAM_MAX_SZ] = { 0 };

    if ((0 != jObject) && (NULL != ppm_api_string))
    {
        length = NAT_GET_ARRAY_LEN(env, jObject);
    }

    if (length > 0)
    {
        JavaByteArrayToCUBYTEArray(env, jObject, byte_array, max_len);
        length = GET_MIN_LENGTH(length, max_len);
        ppm_status =
            ENGAPIPPMCreateStringParameter(ppm_api_string, byte_array, length);
    }
    return (ppm_status);
}

static PPM_STATUS DeSerialiseDownloadSessionConfigurationParam(NatEnv* env,
        _in_ JNI_PLANNER_SESSION_CONFIG_REF jni_session_config_ref,
        _out_ PPM_API_DOWNLOAD_SESSION_CONFIG *download)
{
    download->start_type =
        (PPM_API_SESSION_START_TYPE) NAT_GET_INT(env, jni_session_config_ref,
                                                 sessionStartType);
    download->queue_option =
        (PPM_API_SESSION_QUEUE_OPTION) NAT_GET_INT(env, jni_session_config_ref,
                                                   sessionQueueOption);
    download->start_time =
        (uint32_t) NAT_GET_INT(env, jni_session_config_ref, startTime);
    download->config_info =
        (PPM_API_SESSION_CONFIG_INFO) NAT_GET_INT(env, jni_session_config_ref,
                                                  sessionConfigInfo);

    return PPM_STATUS_OK;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java Session Configuration object to native PPM_API_SESSION_CONFIG */
static PPM_STATUS  DeSerialiseSessionConfigurationParam(NatEnv* env,
        _in_ jobject jSessionConfig, _out_ PPM_API_SESSION_CONFIG **param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    JNI_PLANNER_SESSION_CONFIG_REF jni_session_config_ref = NULLVAL;

    if ((NULL != param) && (0 != jSessionConfig))
    {
        jni_session_config_ref =
            (JNI_PLANNER_SESSION_CONFIG_REF) NAT_GET_OBJREF(env, jSessionConfig);
    }

    if (NULLVAL != jni_session_config_ref)
    {
        *param = APIMalloc(sizeof(PPM_API_SESSION_CONFIG));
    }

    if (NULL != *param)
    {
        memset(*param, 0x00, sizeof(PPM_API_SESSION_CONFIG));
        (*param)->session_type =
            (PPM_API_SESSION_TYPE) NAT_GET_INT(env, jni_session_config_ref,
                                               sessionType);

        switch ((*param)->session_type)
        {
         case PPM_API_SESSION_TYPE_DOWNLOAD:
            ppm_status =
                DeSerialiseDownloadSessionConfigurationParam(env,
                                                             jni_session_config_ref,
                                                             &((*param)->cfg.download));
            break;
         case PPM_API_SESSION_TYPE_TRANSCODE:
         case PPM_API_SESSION_TYPE_TRANSFER:
         default:
            ppm_status = PPM_STATUS_NOT_OK;
            break;
        }
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java Session Control object to native PPM_API_SESSION_CONTROL_DATA */
static PPM_STATUS  DeSerialiseSessionControlDataParam(NatEnv* env,
    _in_ jobject jSessionControl, _out_ PPM_API_SESSION_CONTROL_DATA **param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    JNI_PLANNER_SESSION_CONTROL_DATA_REF jni_session_control_data_ref = NULLVAL;

    if ((NULL != param) && (0 != jSessionControl))
    {
        jni_session_control_data_ref =
            (JNI_PLANNER_SESSION_CONTROL_DATA_REF) NAT_GET_OBJREF(env, jSessionControl);
    }

    if (NULLVAL != jni_session_control_data_ref)
    {
        *param = APIMalloc(sizeof(PPM_API_SESSION_CONTROL_DATA));
    }

    if (NULL != *param)
    {
        memset(*param, 0x00, sizeof(PPM_API_SESSION_CONTROL_DATA));

        (*param)->operation_type =
            (PPM_API_SESSION_CONTROL_TYPE) NAT_GET_INT(env, jni_session_control_data_ref,
                                                       operationType);

        ppm_status = PPM_STATUS_OK;

        switch ((*param)->operation_type)
        {
         case PPM_API_SESSION_CONTROL_TYPE_START:
            (*param)->data.start_option =
                (PPM_API_SESSION_START_OPTION) NAT_GET_INT(env, jni_session_control_data_ref,
                                                           startOption);
            break;
         case PPM_API_SESSION_CONTROL_TYPE_SUSPEND:
             (*param)->data.suspend_reason =
                 (PPM_API_SESSION_SUSPEND_REASON) NAT_GET_INT(env, jni_session_control_data_ref,
                                                            suspendReason);
            break;
         case PPM_API_SESSION_CONTROL_TYPE_STOP:
             (*param)->data.stop_option =
                 (PPM_API_SESSION_STOP_OPTION) NAT_GET_INT(env, jni_session_control_data_ref,
                                                           stopOption);
            break;
         case PPM_API_SESSION_CONTROL_TYPE_ENABLE_ALL:
         case PPM_API_SESSION_CONTROL_TYPE_DISABLE_ALL:
            /* ENABLE ALL & DISABLE ALL does not have any extra data */
            break;
         default:
            ppm_status = PPM_STATUS_NOT_OK;
            break;
        }
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java IP Event object to, native PPM_API_IP_EVENT_INFO */
static PPM_STATUS DeSerialiseIPEventInfoParam(NatEnv* env,
        _in_ jobject jIPEventImpl, _out_ PPM_API_IP_EVENT_INFO **param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    USHORT encoding = 0;
    JNI_IP_EVENT_IMPL_OBJREF jni_ip_event_ref = NULLVAL;
    GENERIC_EVENT_CATEGORY evt_category = { 0 };
    jstring jtempString = 0;
    jobject jtempObject = 0;

    if ((NULL != param) && (0 != jIPEventImpl))
    {
        jni_ip_event_ref =
            (JNI_IP_EVENT_IMPL_OBJREF) NAT_GET_OBJREF(env, jIPEventImpl);
    }

    if (NULLVAL != jni_ip_event_ref)
    {
        *param = APIMalloc(sizeof(PPM_API_IP_EVENT_INFO));
    }

    if (NULL != *param)
    {
        memset(*param, 0x00, sizeof(PPM_API_IP_EVENT_INFO));
        (*param)->event_content =
            (uint8_t) NAT_GET_INT(env, jni_ip_event_ref, evtContent);
        (*param)->event_duration =
            (uint32_t) NAT_GET_INT(env, jni_ip_event_ref, evtDuration);
        (*param)->event_rating =
            (uint8_t) NAT_GET_INT(env, jni_ip_event_ref, evtRating);
        (*param)->event_content_type =
            (PPM_API_EVENT_CONTENT_TYPE) NAT_GET_INT(env, jni_ip_event_ref,
                                                     evtContentType);
        (*param)->event_estimated_size =
            (uint32_t) NAT_GET_INT(env, jni_ip_event_ref, evtEstimatedSize);
        (*param)->event_expected_size =
            (uint32_t) NAT_GET_INT(env, jni_ip_event_ref, evtDiskExpectedSize);
        (*param)->is_series =
            (bool) NAT_GET_INT(env, jni_ip_event_ref, evtIsSeries);
        (*param)->catalog_id =
            (uint8_t) NAT_GET_INT(env, jni_ip_event_ref, evtCatID);
        (*param)->program_id =
            (uint32_t) NAT_GET_INT(env, jni_ip_event_ref, evtProgID);
        (*param)->group_program_id =
            (uint32_t) NAT_GET_INT(env, jni_ip_event_ref, groupProgID);
        (*param)->asset_resolution_type =
            (PPM_API_STREAM_DEFINITION_TYPE) NAT_GET_INT(env, jni_ip_event_ref,
                                                         eventResolutionType);
        (*param)->catchup_evt_start_time =
            (uint32_t)NAT_GET_LONG_LO(NAT_GET_LONG(env,
                                                   jni_ip_event_ref,
                                                   catchupEventStartTime));

        NATSI_DeSerialiseGenericEventCategoryImplObj(env,
                                                     NAT_GET_OBJECT(env,
                                                                    jni_ip_event_ref,
                                                                    evtCategory,
                                                                    "Lcom/nds/epg/si/event/EventCategory;"),
                                                     &evt_category);
        (*param)->event_category = (uint8_t) evt_category.EventCategory;

        encoding = ENGAPIXTVEIMGetDefaultVODAssetEncodingType();

        ppm_status = PPM_STATUS_OK;

        jtempString =
            NAT_GET_OBJECT(env, jni_ip_event_ref, evtName, NAT_SIG_JSTRING);

        /* evtName is mandatory */
        if (0 != jtempString)
        {
            ppm_status |=
                JavaStringToDVBPPMAPIString(env,  jtempString,
                                            EPGE_NV_MAX_EVENT_NAME_SIZE, encoding,
                                            &((*param)->event_name));
        }
        else
        {
            ppm_status = PPM_STATUS_NOT_OK;
        }

        /* Not mandatory */
        jtempString =
            NAT_GET_OBJECT(env, jni_ip_event_ref, evtDescription, NAT_SIG_JSTRING);

        if (0 != jtempString)
        {
            ppm_status |=
                JavaStringToDVBPPMAPIString(env, jtempString, SYNOPSIS_MAX_SIZE,
                                            encoding, &((*param)->event_synopsis));
        }

        /* Not mandatory */
        jtempString =
            NAT_GET_OBJECT(env, jni_ip_event_ref, evtUrl, NAT_SIG_JSTRING);

        if (0 != jtempString)
        {
            ppm_status |=
                JavaStringToDVBPPMAPIString(env, jtempString,
                                            EPGE_MAX_CONTENT_URL_LEN, encoding,
                                            &((*param)->url));
        }

        /* Not mandatory */
        jtempString =
            NAT_GET_OBJECT(env, jni_ip_event_ref, oecmURL, NAT_SIG_JSTRING);

        if (0 != jtempString)
        {
            JavaStringToDVBPPMAPIString(env, jtempString,
                                        EPGE_MAX_CONTENT_URL_LEN, encoding,
                                        &((*param)->oecm_url));
        }

        /* Not mandatory */
        jtempString =
            NAT_GET_OBJECT(env, jni_ip_event_ref, extEventInfo, NAT_SIG_JSTRING);

        if (0 != jtempString)
        {
            JavaStringToDVBPPMAPIString(env, jtempString,
                                        EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN,
                                        encoding, &((*param)->ext_event_info));
        }

        /* Not mandatory */
        jtempObject =
            NAT_GET_OBJECT(env, jni_ip_event_ref, assetID, NAT_SIG_JBYTE_ARR);

        if (0 != jtempObject)
        {
            JavaByteArrayToPPMAPIString(env, jtempObject,
                                        EPGE_MAX_ASSET_ID_LENGTH,
                                        &((*param)->asset_id));
        }

        /* Not mandatory */
        jtempObject =
            NAT_GET_OBJECT(env, jni_ip_event_ref, fECM, NAT_SIG_JBYTE_ARR);

        if (0 != jtempObject)
        {
            JavaByteArrayToPPMAPIString(env, jtempObject,
                                        EPGE_MAX_FECM_LENGTH, &((*param)->fecm));
        }

        /* Not mandatory */
        if ((EPGE_MAX_EPG_BIT_INFO_LENGTH > 0) &&
             (0 != (jtempObject =
                   NAT_GET_OBJECT(env, jni_ip_event_ref, eventPrivateData,
                                  NAT_SIG_JBYTE_ARR))))
        {
            JavaByteArrayToPPMAPIString(env, jtempObject,
                                        EPGE_MAX_EPG_BIT_INFO_LENGTH,
                                        &((*param)->epg_info_data));
        }
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java TBR Info object to, native PPM_API_TBR_INFO */
static PPM_STATUS DeserialiseTBRInfoParam(_in_ NatEnv *env,
    _in_ jobject jTBRInfoImplObject, _out_ PPM_API_TBR_INFO **param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    JNI_PLANNER_TBR_INFO_REF jni_tbr_info_ref = NULLVAL;

    if ((NULL != param) && (0 != jTBRInfoImplObject))
    {
        jni_tbr_info_ref =
            (JNI_PLANNER_TBR_INFO_REF) NAT_GET_OBJREF(env, jTBRInfoImplObject);
    }

    if (NULLVAL != jni_tbr_info_ref)
    {
        *param = APIMalloc(sizeof(PPM_API_TBR_INFO));
        if (NULL != *param)
        {
            memset(*param, 0x00, sizeof(PPM_API_TBR_INFO));
            (*param)->start_date_time =
                (PPM_API_TIMEDATE) NAT_GET_INT(env, jni_tbr_info_ref,
                                               startTime);
            (*param)->expiry_date_time =
                (PPM_API_TIMEDATE) (NAT_GET_INT
                                    (env, jni_tbr_info_ref, endTime));
            (*param)->duration =
                (uint32_t) NAT_GET_INT(env, jni_tbr_info_ref, duration);
            (*param)->max_recorded_events =
                (uint32_t) NAT_GET_INT(env, jni_tbr_info_ref,
                                       numberOfRecordings);
            (*param)->time_freq_info.time_frequency_type =
                (uint32_t) NAT_GET_INT(env, jni_tbr_info_ref, frequency);
            (*param)->time_freq_info.week_days_mask =
                (uint32_t) NAT_GET_INT(env, jni_tbr_info_ref, selectDays);

            DeSerialisePlannerDVBStringParams(env,
                                           NAT_GET_OBJECT(env, jni_tbr_info_ref,
                                                          title,
                                                          NAT_SIG_JSTRING),
                                           EPGE_NV_MAX_EVENT_NAME_SIZE,
                                           &((*param)->title));

            ppm_status = PPM_STATUS_OK;
        }
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Java Folder Info object to, native uint32_t value */
static PPM_STATUS DeserialisePlannerFolderInfoParam(_in_ NatEnv *env,
    _in_ jobject jFolderImplObject, _out_ uint32_t *param)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
#ifdef FEATURE_FOLDER_SUPPORT
    jobject folderObj = 0;
    JNI_FOLDER_CONTENT_REF jni_folder_ref = NULLVAL;
#endif

#ifdef FEATURE_FOLDER_SUPPORT
    if (0 != jFolderImplObject)
    {
        jni_folder_ref =
            (JNI_FOLDER_CONTENT_REF) NAT_GET_OBJREF(env, jFolderImplObject);
        if (NULLVAL != jni_folder_ref)
        {
            (*param) = NAT_GET_INT(env, jni_folder_ref, tagId);
            ppm_status = PPM_STATUS_OK;
        }
    }
    else
#endif
    {
        *param = XTAG_TAG_HANDLE_ILLEGAL;
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Set Java PPM notification callback */
static void SetPPMNotificationCallBack(_in_ NatEnv * env,
    _in_out_ JNI_CALLBACK_OBJ_PROP *ppm, _in_ PPM_NOTIFICATION_TYPES type,
    _in_ jobject jListenerObj, _in_ void *handler, _in_ JMETHOD_PROPERTIES *prop)
{
    NAT_CLASSREF clsp = NULLVAL;
    i16 firstMethodIndex = 0;

    /* param validation not required as its done in caller */

    if (0 == jListenerObj)
    {
        /* remove handler if Callback is called with NULL object */
        (void) ENGAPIPPMRegisterNotificationHandler(type, NULL);
        if (ppm->jCallBkObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, ppm->jCallBkObj);
            ppm->jCallBkObj = 0;
        }
        ppm->cb_method = NULL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jListenerObj);

        if (NULLVAL != clsp)
        {
#ifndef FEATURE_STANDARD_JNI
            firstMethodIndex = clsp->first_method_index;
#endif
            ppm->jCallBkObj = jListenerObj;
            ppm->cb_method =
                NAT_GET_METHOD(env, clsp, firstMethodIndex, prop->name,
                               prop->signature);
            ppm->jCallBkObj = NAT_SET_PERSIST_OBJECT(env, ppm->jCallBkObj);
            gEnv = env;
            (void) ENGAPIPPMRegisterNotificationHandler(type, handler);
        }
        else
        {
            EPGE_ERROR_DBG(("SetPPMNotificationCallBack : Unknown CLASSREF "));
        }
    }
}

/*----------------------------------------------------------------------------*/
/* @brief : Notify planner event to application */
static void NotifyJava_PlannerEvent(_in_ PLANNER_EVENT_DATA *planner_event_data)
{
    jstring jContentIdentifier = 0;

    if ((NULL != gEnv) && (NULLVAL != f_planner_event_obj_prop.cb_method)
        && (0 != f_planner_event_obj_prop.jCallBkObj) && (NULL != planner_event_data))
    {
        jContentIdentifier = JavaStringFromCByteArray(gEnv,
                                                      planner_event_data->content_identifier);
        SET_PERSISTENT_FLAG(gEnv, jContentIdentifier);

/* Reference mask 0x03 - 00000011 indicates that the first two variables are jobject */
        CALL_VOID_METHOD_NPARAMS(gEnv, f_planner_event_obj_prop.cb_method,
                                 f_planner_event_obj_prop.jCallBkObj, 0x03, 3,
                                 jContentIdentifier,
                                 JavaIntArrayFromCLongArray(gEnv,
                                                            planner_event_data->extra_data,
                                                            PPM_EXTRA_DATA_SIZE),
                                 (jint)planner_event_data->event_type);

        CLEAR_PERSISTENT_FLAG(gEnv, jContentIdentifier);
    }
}

/*----------------------------------------------------------------------------*/
/* @brief : Notify planner / PPM response event to application */
static void NotifyJava_PlannerRequestResponse(_in_ ULONG request_handle,
        _in_ PPM_API_STATUS ppm_status, _in_ PLANNER_RESPONSE_EXTRA_INFO *extra_info)
{
    PPM_CALLBACK_REQUEST_INFO ppm_cb_request_info = { 0 };
    USHORT slot = 0;
    jobject jCallBkObj = 0;
    jobject jContentIdentifier = 0;
    JNI_PLANNER_REQUEST_REF jni_planner_req = NULLVAL;
    NAT_CLASSREF clsp = NULLVAL;
    jlong ext_value1 = {0};
    jlong ext_value2 = {0};
    jlong ext_value3 = {0};
    jlong ext_value4 = {0};
    i16 firstMethodIndex = 0;
    NAT_METHOD cb_method = NULLVAL;

    if (PPM_STATUS_OK !=
        GetRequestInfoFromCacheByRequestHandle(request_handle,
                                               &ppm_cb_request_info, &slot))
    {
        /* Request handle is not cached this implies request is already */
        /* destroyed by application, and it is no more interested in response */
        /* Destroy request with PPM */
        (void) ENGAPIPPMDestroyRequest(request_handle);
    }
    else
    {
        if (NULL != extra_info)
        {
            switch (extra_info->type)
            {
            case PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER :
                jContentIdentifier = JavaStringFromCByteArray(gEnv, extra_info->info.content_identifier);
                SET_PERSISTENT_FLAG(gEnv, jContentIdentifier);
                break;
            case PPM_API_RESPONSE_EXTRA_INFO_CONFLICT_MASK :
                NAT_SET_LONG_VAL(ext_value1, 0, extra_info->info.conflict_mask);
                break;
            case PPM_API_RESPONSE_EXTRA_INFO_TYPE_DISK_DETAILS:
                NAT_SET_LONG_VAL(ext_value1, xint64_t_high(&(extra_info->info.disk_details.total_duration)),
                                 xint64_t_low(&(extra_info->info.disk_details.total_duration)));
                NAT_SET_LONG_VAL(ext_value2, xint64_t_high(&(extra_info->info.disk_details.free_duration)),
                                 xint64_t_low(&(extra_info->info.disk_details.free_duration)));
                NAT_SET_LONG_VAL(ext_value3, xint64_t_high(&(extra_info->info.disk_details.booked_duration)),
                                 xint64_t_low(&(extra_info->info.disk_details.booked_duration)));
                NAT_SET_LONG_VAL(ext_value4, xint64_t_high(&(extra_info->info.disk_details.used_duration)),
                                 xint64_t_low(&(extra_info->info.disk_details.used_duration)));
                break;
            default :
                break;
            }
        }

        jni_planner_req =
            NAT_GET_OBJREF(gEnv, ppm_cb_request_info.jRequestorObj);

        if (NULLVAL != jni_planner_req)
        {
            jCallBkObj =
                NAT_GET_OBJECT(gEnv, jni_planner_req, handler,
                               "Lcom/nds/core/epg/ppm/PlannerRequestImpl$PlannerRequestNotificationHandler;");

            clsp = NAT_GET_OBJCLASSREF(gEnv, jCallBkObj);

            if (NULLVAL != clsp)
            {
#ifndef FEATURE_STANDARD_JNI
                firstMethodIndex = clsp->first_method_index;
#endif
                cb_method =
                    NAT_GET_METHOD(gEnv, clsp, firstMethodIndex,
                                   "plannerResponseStatus",
                                   "(Lcom/nds/epg/ppm/PlannerRequest;I)V");
            }
        }

        if ((NULLVAL != cb_method) && (0 != jCallBkObj))
       {
            /* Notify to Java */

#ifndef FEATURE_STANDARD_JNI

        CALL_VOID_METHOD_NPARAMS(gEnv, cb_method, jCallBkObj, 0x5, 11,
                                     ppm_cb_request_info.jRequestorObj,
                                     ppm_status,
                                     jContentIdentifier,
                                     NAT_GET_LONG_HI(ext_value1),
                                     NAT_GET_LONG_LO(ext_value1),
                                     NAT_GET_LONG_HI(ext_value2),
                                     NAT_GET_LONG_LO(ext_value2),
                                     NAT_GET_LONG_HI(ext_value3),
                                     NAT_GET_LONG_LO(ext_value3),
                                     NAT_GET_LONG_HI(ext_value4),
                                     NAT_GET_LONG_LO(ext_value4)
                                     );
#else
        CALL_VOID_METHOD_NPARAMS(gEnv, cb_method, jCallBkObj, 0x5, 7,
                                     ppm_cb_request_info.jRequestorObj,
                                     ppm_status,
                                     jContentIdentifier,
                                     ext_value1,
                                     ext_value2,
                                     ext_value3,
                                     ext_value4);
#endif
        }
        if (0 != jContentIdentifier)
        {
            CLEAR_PERSISTENT_FLAG(gEnv, jContentIdentifier);
        }
    }
}

/*-----------------------------------------------------------------------------------------------*/
static BOOLEAN FindFreeSlotInRequestInfoCache(_out_ USHORT * slot)
{
    LONG idx = 0;
    BOOLEAN found = FALSE;

    for (idx = 0; idx < MAX_PPM_CB_REQUEST_LIST_SZ; idx++)
    {
        if (f_planner_request_cache.object[idx].is_valid == FALSE)
        {
            *slot = idx;
            found = TRUE;
            break;
        }
    }

    return found;
}

/*-----------------------------------------------------------------------------*/
static PPM_STATUS AddToRequestInfoCache(_in_ USHORT slot,
    _in_ PPM_CALLBACK_REQUEST_INFO *ppm_cb_request_info)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    if ((slot < MAX_PPM_CB_REQUEST_LIST_SZ)
        && (FALSE == f_planner_request_cache.object[slot].is_valid))
    {
        if (0 == f_planner_request_cache.count)
        {
            /* first element in the list - callbk not yet regestered */
            (void) ENGAPIPPMRegisterNotificationHandler(PPM_PLANNER_REQUEST,
                                                        NotifyJava_PlannerRequestResponse);
        }
        memcpy(&f_planner_request_cache.object[slot].info, ppm_cb_request_info,
               sizeof(PPM_CALLBACK_REQUEST_INFO));
        f_planner_request_cache.object[slot].is_valid = TRUE;
        f_planner_request_cache.count++;
        ppm_status = PPM_STATUS_OK;
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
static PPM_STATUS GetRequestInfoFromCacheByRequestHandle(
    _in_ PPM_API_REQUEST_HANDLE request_handle,
    _out_ PPM_CALLBACK_REQUEST_INFO *ppm_cb_request_info, _out_ USHORT *slot)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    USHORT idx = 0;

    for (idx = 0; idx < MAX_PPM_CB_REQUEST_LIST_SZ; idx++)
    {
        if (TRUE == f_planner_request_cache.object[idx].is_valid)
        {
            if (f_planner_request_cache.object[idx].info.request_handle ==
                request_handle)
            {
                memcpy(ppm_cb_request_info,
                       &f_planner_request_cache.object[idx].info,
                       sizeof(PPM_CALLBACK_REQUEST_INFO));
                *slot = idx;
                ppm_status = PPM_STATUS_OK;
                break;
            }
        }
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
static PPM_STATUS RemoveFromRequestInfoCache(_in_ USHORT slot)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_CALLBACK_REQUEST_INFO *ppm_cb_request_info = NULL;

    if (slot < MAX_PPM_CB_REQUEST_LIST_SZ)
    {
        if (TRUE == f_planner_request_cache.object[slot].is_valid)
        {
            ppm_cb_request_info = &f_planner_request_cache.object[slot].info;
            /* clear persistance on request object */
            NAT_CLEAR_PERSIST_OBJECT(gEnv, ppm_cb_request_info->jRequestorObj);
            memset(&f_planner_request_cache.object[slot].info, 0x00,
                   sizeof(PPM_CALLBACK_REQUEST_INFO));
            f_planner_request_cache.object[slot].is_valid = FALSE;
            f_planner_request_cache.count--;
            ppm_status = PPM_STATUS_OK;

            if (0 == f_planner_request_cache.count)
            {
                /* list is empty - so remove callback */
                (void) ENGAPIPPMRegisterNotificationHandler(PPM_PLANNER_REQUEST,
                                                            NULL);
            }
        }
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
static void DestroyRequestInfoCache(void)
{
    USHORT idx = 0;
    PPM_CALLBACK_REQUEST_INFO *ppm_cb_request_info = NULL;

    for (idx = 0; idx < MAX_PPM_CB_REQUEST_LIST_SZ; idx++)
    {
        if (TRUE == f_planner_request_cache.object[idx].is_valid)
        {
            ppm_cb_request_info = &f_planner_request_cache.object[idx].info;
            /* env is same as gEnv */
            /* clear persistance on request object */
            NAT_CLEAR_PERSIST_OBJECT(gEnv, ppm_cb_request_info->jRequestorObj);
        }

        memset(&f_planner_request_cache.object[idx].info, 0x00,
               sizeof(PPM_CALLBACK_REQUEST_INFO));

        f_planner_request_cache.object[idx].is_valid = FALSE;
    }

    f_planner_request_cache.count = 0;
}

/*----------------------------------------------------------------------------*/
static void RequestObjFinalizer(_in_ NatEnv * env, _in_ jobject jPPMRequestObj)
{
    JNI_PLANNER_REQUEST_REF jni_planner_req = NULLVAL;
    PPM_API_REQUEST_HANDLE request_handle = 0;
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_CALLBACK_REQUEST_INFO ppm_cb_request_info = { 0 };
    USHORT slot = 0;

    PPM_VALIDATE_ARGS_VOID_RET((NULL == env) || (0 == jPPMRequestObj));

    jni_planner_req = NAT_GET_OBJREF(env, jPPMRequestObj);
    if (NULL != jni_planner_req)
    {
        request_handle =
            NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_planner_req, reqHandle));

        if (PPM_STATUS_OK ==
            GetRequestInfoFromCacheByRequestHandle(request_handle,
                                                   &ppm_cb_request_info, &slot))
        {
            ppm_status = ENGAPIPPMDestroyRequest(request_handle);
            ppm_status |= RemoveFromRequestInfoCache(slot);
        }
    }

    EPGE_DBG(("RequestObjFinalizer : ppm_status = [%d]", ppm_status));
}

/*----------------------------------------------------------------------------*/
/* @brief : Create PPM request info cache item */
static PPM_STATUS CreatePPMCbRequestInfo(_in_ NatEnv *env,
    _in_ jobject jRequestObj, _out_ PPM_CALLBACK_REQUEST_INFO *ppm_cb_request_info)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    JNI_PLANNER_REQUEST_REF jni_planner_req = NULLVAL;

    jni_planner_req = NAT_GET_OBJREF(env, jRequestObj);

    if (NULLVAL != jni_planner_req)
    {
        ppm_cb_request_info->request_handle =
            (PPM_API_REQUEST_HANDLE) NAT_GET_LONG_LO(NAT_GET_LONG(env,
                                                                  jni_planner_req,
                                                                  reqHandle));

        /* Persist the request object */
            ppm_cb_request_info->jRequestorObj =
                NAT_SET_PERSIST_OBJECT(env, jRequestObj);

        ppm_status = PPM_STATUS_OK;
    }

    return ppm_status;
}

/*----------------------------------------------------------------------------*/
/* @brief : Free all PPM params */
static void FreePPMParams(_in_ PPM_REQUEST_INFO *ppm_req_info)
{
    USHORT count = 0;

    for (count = 0; count < ppm_req_info->no_of_params; count++)
    {
        switch (ppm_req_info->config_params[count].parameter_type)
        {
        case PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER:
            /* content identifier */
            APIFree(ppm_req_info->config_params[count].params.content_identifier);
            break;
        case PPM_API_PARAMETER_TYPE_TARGET:
            /* string */
            FreePPMAPIStringParamEx(&(ppm_req_info->config_params[count].params.target));
            break;
        case PPM_API_PARAMETER_TYPE_COLLECTION_TITLE:
            /* string */
            FreePPMAPIStringParamEx(&(ppm_req_info->config_params[count].params.collection_title));
            break;
        /*--------------------------INTEGER-----------------------*/
        case PPM_API_PARAMETER_TYPE_TARGET_TYPE:
        case PPM_API_PARAMETER_TYPE_BOOKING_TYPE:
        case PPM_API_PARAMETER_TYPE_BOOKING_PRIORITY:
        case PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE:
        case PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE:
        case PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION:
        case PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE:
        case PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY:
        case PPM_API_PARAMETER_TYPE_DISK_PARTITION:
        case PPM_API_PARAMETER_TYPE_FETCH:
        /*--------------------------BOOLEAN-----------------------*/
        case PPM_API_PARAMETER_TYPE_LOCK_OPTION:
        case PPM_API_PARAMETER_TYPE_KEEP_OPTION:
        case PPM_API_PARAMETER_TYPE_COPY_FLAG:
        case PPM_API_PARAMETER_TYPE_AUTO_DELETE_OPTION:
        case PPM_API_PARAMETER_TYPE_SAVE_FROM_RB_OPTION:
        case PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT:
        case PPM_API_PARAMETER_TYPE_VIEWED_STATUS:
        case PPM_API_PARAMETER_TYPE_PROGRESSIVE_PLAYBACK_OPTION:
        case PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION:
        case PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED:
        /*--------------------------LONG--------------------------*/
        case PPM_API_PARAMETER_TYPE_GROUP_ID:
        case PPM_API_PARAMETER_TYPE_FINAL_EXPIRY_DATE:
        case PPM_API_PARAMETER_TYPE_FOLDER_ID:
            break;
        /*-------------------------OTHERS------------------------*/
        case PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION:
            FreeSessionConfigParam(&(ppm_req_info->config_params[count].params.session_config));
            break;

        case PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA:
            FreeSessionControlDataParam(&(ppm_req_info->config_params[count].params.session_control));
            break;

        case PPM_API_PARAMETER_TYPE_TBR_INFO:
            FreeTBRInfoParam(&(ppm_req_info->config_params[count].params.tbr_info));
            break;

        case PPM_API_PARAMETER_TYPE_PURCHASE_INFO:
            FreePurchaseInfoParam(&(ppm_req_info->config_params[count].params.purchase_info));
            break;

        case PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA:
            FreePurchaseAuxillaryDataParam(&(ppm_req_info->config_params[count].params.aux_data));
            break;

        case PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION:
            FreeIPEventInfoParam(&(ppm_req_info->config_params[count].params.ip_event_info));
            break;

        case PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION:
            FreeDVBEventInfoParam(&(ppm_req_info->config_params[count].params.dvb_event_info));
            break;

        case PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION:
            FreeServiceInfoParam(&(ppm_req_info->config_params[count].params.service_info));
            break;

        default:
            break;
        }
    }

    if (NULL != ppm_req_info->config_params)
    {
        APIFree(ppm_req_info->config_params);
        ppm_req_info->config_params = NULL;
    }
}

/* @brief : Free PPM Purchase info param */
static void FreePurchaseInfoParam(_in_ PPM_API_PURCHASE_INFO **purchase_info)
{
    if ((NULL != purchase_info) && (NULL != *purchase_info))
    {
        FreePPMAPIStringParamEx(&(*purchase_info)->price_array);
        FreePPMAPIStringParamEx(&(*purchase_info)->ex_purchase_data);
        APIFree(*purchase_info);
        *purchase_info = NULL;
    }
}

/* @brief : Free PPM Purchase info param */
static void FreePurchaseAuxillaryDataParam(
    _in_ PPM_API_PURCHASE_AUXILIARY_DATA **purchase_aux_data)
{
    if ((NULL != purchase_aux_data) && (NULL != *purchase_aux_data))
    {
        APIFree(*purchase_aux_data);
        *purchase_aux_data = NULL;
    }
}

/* @brief : Free PPM IP Event info param */
static void FreeIPEventInfoParam(_in_ PPM_API_IP_EVENT_INFO **ip_event_info)
{
    if ((NULL != ip_event_info) && (NULL != *ip_event_info))
    {
        FreePPMAPIStringParam(&(*ip_event_info)->event_synopsis);
        FreePPMAPIStringParam(&(*ip_event_info)->event_name);
        FreePPMAPIStringParam(&(*ip_event_info)->oecm_url);
        FreePPMAPIStringParam(&(*ip_event_info)->url);
        FreePPMAPIStringParam(&(*ip_event_info)->asset_id);
        FreePPMAPIStringParam(&(*ip_event_info)->fecm);
        FreePPMAPIStringParam(&(*ip_event_info)->epg_info_data);
        FreePPMAPIStringParam(&(*ip_event_info)->ext_event_info);

        APIFree(*ip_event_info);
        *ip_event_info = NULL;
    }
}

/* @brief : Free PPM DVB Event info param */
static void FreeDVBEventInfoParam(_in_ PPM_API_DVB_EVENT_INFO **dvb_event_info)
{
    if ((NULL != dvb_event_info) && (NULL != *dvb_event_info))
    {
        FreePPMAPIStringParam(&(*dvb_event_info)->event_name);
        FreePPMAPIStringParam(&(*dvb_event_info)->ext_event_desc);
        FreePPMAPIStringParam(&(*dvb_event_info)->ext_event_info);
        FreePPMAPIStringParam(&(*dvb_event_info)->epg_info_data);

        APIFree(*dvb_event_info);
        *dvb_event_info = NULL;
    }
}

/* @brief : Free session config param */
static void FreeSessionConfigParam(PPM_API_SESSION_CONFIG **session_config)
{
    if ((NULL != session_config) && (NULL != *session_config))
    {
        APIFree(*session_config);
        *session_config = NULL;
    }
}

/* @brief : Free session control data param */
static void FreeSessionControlDataParam(PPM_API_SESSION_CONTROL_DATA **session_control)
{
    if ((NULL != session_control) && (NULL != *session_control))
    {
        APIFree(*session_control);
        *session_control = NULL;
    }
}

/* @brief : Free PPM TBR info param */
static void FreeTBRInfoParam(_in_ PPM_API_TBR_INFO **tbr_info)
{
    if ((NULL != tbr_info) && (NULL != *tbr_info))
    {
        FreePPMAPIStringParam(&(*tbr_info)->title);

        APIFree(*tbr_info);
        *tbr_info = NULL;
    }
}

/* @brief : Free PPM Service info param */
static void FreeServiceInfoParam(_in_ PPM_API_SERVICE_INFO **service_info)
{
    if ((NULL != service_info) && (NULL != *service_info))
    {
        FreePPMAPIStringParam(&(*service_info)->service_name);
        APIFree(*service_info);
        *service_info = NULL;
    }
}

/* @brief : Free PPM String params */
static void FreePPMAPIStringParam(_in_ PPM_API_STRING **ppm_string)
{
    if ((NULL != ppm_string) && (NULL != *ppm_string))
    {
        if (NULL != (*ppm_string)->pString)
        {
            APIFree((*ppm_string)->pString);
            (*ppm_string)->pString = NULL;
            (*ppm_string)->string_len = 0;
        }

        APIFree(*ppm_string);
        *ppm_string = NULL;
    }
}

/* @brief : Free PPM String params */
static void FreePPMAPIStringParamEx(_in_ PPM_API_STRING *ppm_string)
{
    if ((NULL != ppm_string) && (NULL != ppm_string->pString))
    {
        APIFree(ppm_string->pString);
        ppm_string->pString = NULL;
        ppm_string->string_len = 0;
    }
}

#endif                          /* FEATURE_UNIFIED_PLANNER_SUPPORT */

