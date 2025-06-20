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
 *  Project Name         : User Profile Manager
 *  Task/Module Name     : User Profile Manager
 *  File Name            : natupm.c
 *  Author               : Devendhiran Subbaiah
 *  Originated           :
 *
 *  Description          : Native source file for user profile management.
 *
 ******************************************************************************/
/* System common headers */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <nds/xstd.h>

#include "device.h"
#include "xtv1_037.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiinit.h"
#include "api_cmm.h"
#include "apiprov.h"
#include "apigui.h"

/* UPM Specific includes. */
#include "dupm_api.h"

/* Interactive Header Includes */
#include "appbase.h"
#include "appenglog.h"

/* AppEngine specific Includes */
#include "upm.h"

/* VMEngine specific headers */
#include "nat.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "nds_comm.h"
#include "jni.h"
#include "natdata.h"
#include "natlocator.h"
#include "natutil.h"

#include "natupm.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_NATUPM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/********************************* Local Macros *******************************/
#define UPM_HANDLE_INVALID      (0xFFFFFFFF)

#define NAT_SIG_JOBJ_PROPERTY_FILTER_DATA       \
    "Lcom/nds/core/epg/user/upm/UserProfilePropertyImpl$FilterData;"

#define NAT_SIG_JOBJ_UPM_HANDLER    \
    "Lcom/nds/core/epg/user/upm/UserProfileRequestImpl$UserProfileRequestHandler;"

/**************************** Local enums *************************************/
/* UPM status used with send request */
typedef enum _JNI_UPM_STATUS
{
    JNI_UPM_STATUS_SYNCH,
    JNI_UPM_STATUS_ASYNCH,
    JNI_UPM_STATUS_NOT_OK,
    JNI_UPM_STATUS_NETWORK_NOT_CONNECTED,
    JNI_UPM_STATUS_INVALID_PARAMETER,
    JNI_UPM_STATUS_SAC_FAILURE
} JNI_UPM_STATUS;

/* UPM response status mapped with UserProfileResponseStatus.java */
typedef enum _JNI_UPM_RESPONSE_STATUS
{
    JNI_UPM_RESPONSE_STATUS_OK,
    JNI_UPM_RESPONSE_STATUS_PARTIAL,
    JNI_UPM_RESPONSE_STATUS_AWAITING_RESPONSE,
    JNI_UPM_RESPONSE_STATUS_ERROR_UNAUTHORIZED,
    JNI_UPM_RESPONSE_STATUS_ERROR_FORBIDDEN,
    JNI_UPM_RESPONSE_STATUS_ERROR_INTERNAL_SERVER_ERROR,
    JNI_UPM_RESPONSE_STATUS_ERROR_SERVICE_UNAVAILABLE,
    JNI_UPM_RESPONSE_STATUS_FAILURE,
    JNI_UPM_RESPONSE_STATUS_ERROR_BAD_REQUEST,
    JNI_UPM_RESPONSE_STATUS_ERROR_NOT_FOUND,
    JNI_UPM_RESPONSE_STATUS_ERROR_COULDNT_RESOLVE_HOST,
    JNI_UPM_RESPONSE_STATUS_ERROR_COULDNT_CONNECT,
    JNI_UPM_RESPONSE_STATUS_ERROR_REQUEST_TIMED_OUT,
    JNI_UPM_RESPONSE_STATUS_ERROR_SSL_COULDNT_CONNECT,
    JNI_UPM_RESPONSE_STATUS_ERROR_SSL_CERTIFICATE_ISSUE
} JNI_UPM_RESPONSE_STATUS;

/* UPM property type mapped with UserProfilePropertyType.java */
typedef enum _JNI_UPM_PROPERTY_TYPE
{
    JNI_UPM_PROPERTY_TYPE_INVALID,
    JNI_UPM_PROPERTY_TYPE_USER_RATING,
    JNI_UPM_PROPERTY_TYPE_HOUSE_HOLD_ID,
    JNI_UPM_PROPERTY_TYPE_CMDC_SERVER_INFO,
    JNI_UPM_PROPERTY_TYPE_UPM_SERVER_INFO,
    JNI_UPM_PROPERTY_TYPE_PPS_SERVER_INFO,
    JNI_UPM_PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO,
    JNI_UPM_PROPERTY_TYPE_VOD_CATALOG_ID,
    JNI_UPM_PROPERTY_TYPE_PRM_SERVER_INFO,
    JNI_UPM_PROPERTY_TYPE_CMDC_REGION_ID,
    JNI_UPM_PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO,
    JNI_UPM_PROPERTY_TYPE_DISK_QUOTA_INFO,
    JNI_UPM_PROPERTY_TYPE_TUNER_QUOTA_INFO,
    JNI_UPM_PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO,
    JNI_UPM_PROPERTY_TYPE_USER_RATING_POST
} JNI_UPM_PROPERTY_TYPE;

/* The UPM property type mask are directly refering from
 * UserProfileProviderImpl#PropertyChangeHandler */
typedef enum _JNI_UPM_PROPERTY_TYPE_MASK
{
    JNI_UPM_PROPERTY_TYPE_MASK_INVALID,
    JNI_UPM_PROPERTY_TYPE_MASK_HOUSE_HOLD_ID             = 0x0001,
    JNI_UPM_PROPERTY_TYPE_MASK_CMDC_SERVER_INFO          = 0x0002,
    JNI_UPM_PROPERTY_TYPE_MASK_UPM_SERVER_INFO           = 0x0004,
    JNI_UPM_PROPERTY_TYPE_MASK_PPS_SERVER_INFO           = 0x0008,
    JNI_UPM_PROPERTY_TYPE_MASK_NPVR_SUBSCRIPTION_INFO    = 0x0010,
    JNI_UPM_PROPERTY_TYPE_MASK_VOD_CATALOG_ID            = 0x0020,
    JNI_UPM_PROPERTY_TYPE_MASK_PRM_SERVER_INFO           = 0x0040,
    JNI_UPM_PROPERTY_TYPE_MASK_TBR_SUBSCRIPTION_INFO     = 0x0080,
    JNI_UPM_PROPERTY_TYPE_MASK_DISK_QUOTA_INFO           = 0x0100,
    JNI_UPM_PROPERTY_TYPE_MASK_TUNER_QUOTA_INFO          = 0x0200,
    JNI_UPM_PROPERTY_TYPE_MASK_RESTART_SUBSCRIPTION_INFO = 0x0400,
    JNI_UPM_PROPERTY_TYPE_MASK_MAX
} JNI_UPM_PROPERTY_TYPE_MASK;

typedef enum _JNI_UPM_REQUEST_TYPE
{
    JNI_UPM_REQUEST_TYPE_UNDEF,
    JNI_UPM_REQUEST_TYPE_GET,
    JNI_UPM_REQUEST_TYPE_SET,
    JNI_UPM_REQUEST_TYPE_GET_RECENT_DATA
}JNI_UPM_REQUEST_TYPE;
/************************** Local Structures **********************************/
/* Structure to hold request info */
typedef struct _USER_PROFILE_REQUEST_INFO
{
    jobject jRequestObj;
    NAT_METHOD notify_meth;
    NatEnv *cb_env;
} USER_PROFILE_REQUEST_INFO;

/* List to hold list of request and responses */
typedef struct _USER_PROFILE_LIST_ENTRY
{
    DUPM_API_HANDLE request_handle;
    USER_PROFILE_REQUEST_INFO *request_info;
    DUPM_API_RESPONSE_EVENT *response_info;
    struct _USER_PROFILE_LIST_ENTRY *next;
} USER_PROFILE_LIST_ENTRY;

typedef struct _PROPERTY_CHANGE_NOTIFY_INFO
{
    jobject jHandlerObj;
    NatEnv *cb_env;
    NAT_METHOD notify_meth;
    DUPM_API_PROPERTY_INFO *property;
} PROPERTY_CHANGE_NOTIFY_INFO;

/*************************** Static Data **************************************/
static USER_PROFILE_LIST_ENTRY *f_upm_list_head = NULL;

/* Property change notify members */
static PROPERTY_CHANGE_NOTIFY_INFO f_property_change_info = {0};

/****************************Static Functions Declaration *********************/
static void NotifyJava_UserProfileRequestStatus(
        _in_ DUPM_API_RESPONSE_EVENT *response_event);

static void NotifyJava_PropertyChangeEvent(
        _in_ DUPM_API_PROPERTY_INFO *property);

/* Deserialization functions */
static STATUS DeserializeUserProfileRequest(_in_ NatEnv *env,
    _in_ jobject jUserProfileRequestObj,
    _out_ DUPM_API_PROPERTY_REQUEST *request_info);

static STATUS SerializeUserProfilePropertyDescription(_in_ NatEnv *env,
        _in_ jobject jPropertyDescriptionObj,
        _in_ DUPM_API_PROPERTY_INFO *property_info);

static STATUS DeSerializeUserProfileProperty(
        _in_ NatEnv *env, _in_ jobject jUserProfilePropertyObj,
        _out_ DUPM_API_PROPERTY_INFO *property_info);

static STATUS DeSerializeUserRating(_in_ NatEnv *env,
        _in_ jobject jUserProfilePropertyObj,
        _in_ DUPM_API_PROPERTY_INFO *property_info);

static STATUS DeSerializeFilterParams(_in_ NatEnv *env,
    _in_ jobject jUserProfilePropertyObj,
    _out_ DUPM_API_PROPERTY_INFO *property_info);

static STATUS DeSerializePostFilterParams(_in_ NatEnv *env,
    _in_ jobject jUserProfilePropertyObj,
    _out_ DUPM_API_PROPERTY_INFO *property_info);

static STATUS DeSerializeLocInfoFilter(_in_ NatEnv *env,
        _in_ jobject jFilterDataObject, _out_ JNI_LOCATOR *jni_loc);

static STATUS DeSerializeRequestHash(_in_ NatEnv *env,
        _in_ jobject jFilterDataObject, _in_ DUPM_API_FILTER_TYPE filter_type,
        _out_ DUPM_API_FILTER_CONFIG_PARAMS *filter_param);

static STATUS DeSerializeIntFilterParams(_in_ NatEnv *env,
    _in_ jobject jFilterDataObject,
    _out_ DUPM_API_FILTER_CONFIG_PARAMS *filter_param);

static STATUS DeSerializePlainStringFilterParams(_in_ NatEnv *env,
    _in_ jstring jFilterDataObject,
    _out_ DUPM_API_FILTER_CONFIG_PARAMS *filter_param);

static STATUS DeSerializeUserProfileRequestHandle(_in_ NatEnv *env,
    _in_ jobject jUserProfileRequestObj, _out_ DUPM_API_HANDLE *request_handle);

static STATUS DeSerializeProvisionInfoRequest(_in_ JNI_UPM_PROPERTY_TYPE jni_prop_type,
    _out_ DUPM_API_PROPERTY_INFO *property_info);

/* Serialization functions */
static STATUS SerializeUserProfileResponse(_in_ NatEnv *env,
    _in_out_ jobject jUserProfileResponseObj,
    _in_ DUPM_API_RESPONSE_EVENT *response_info);

static STATUS SerializeUserProfileProperty(_in_ NatEnv *env,
        _in_out_ jobject jUserProfilePropertyObj,
        _in_ DUPM_API_PROPERTY_INFO *property);

static STATUS SerializeIntPropValue(_in_ NatEnv *env,
        _in_ jobject jUserProfilePropertyObj,
        _in_ ULONG value);

static STATUS SerializeStringPropValue(_in_ NatEnv *env,
        _in_ jstring jUserProfilePropertyObj,
        _in_ UBYTE *str_value);

static STATUS SerializeServerInfo(_in_ NatEnv *env,
        _in_ jobject jUserProfilePropertyObj,
        _in_ JNI_UPM_PROPERTY_TYPE upm_property_type,
        _in_ DUPM_API_SERVER_PROV_INFO *server_info);

static STATUS SerializeSubscriptionInfo(_in_ NatEnv *env,
        _in_ jobject jUserProfilePropertyObj,
        _in_ JNI_UPM_PROPERTY_TYPE upm_property_type,
        _in_ DUPM_API_ENABLED_SERVICES_INFO *subscription_info);

/* Functions related to list cache */
static STATUS AddUserProfileListEntry(_in_ NatEnv *env,
        _in_ DUPM_API_HANDLE request_handle,
        _in_ jobject jUserProfileRequestObj);

static USER_PROFILE_LIST_ENTRY* GetUserProfileListEntry(
        _in_ DUPM_API_HANDLE request_handle);

static STATUS RemoveUserProfileListEntry(_in_ DUPM_API_HANDLE request_handle);

static void RemoveUserProfileList(void);

static STATUS UpdateUserProfileResponseInfo(_in_ DUPM_API_HANDLE request_handle,
        _in_ DUPM_API_STATUS jni_upm_status,
        _in_ DUPM_API_PROPERTY_REQUEST *request_info);

static STATUS GetUserProfileResponseInfo(_in_ DUPM_API_HANDLE request_handle,
        _out_ DUPM_API_RESPONSE_EVENT *response_event);

static void ResetPropertyChangeInfo(void);

static void GetUPMPropertyInfo(_in_ DUPM_API_PROPERTY_INFO *property_info,
        _in_ ULONG *property_mask, _out_ USHORT *num_property);

static void GetProvisionInfoDetails(
        _in_ DUPM_API_PROPERTY_INFO *property_info, _out_ ULONG *property_mask,
        _out_ USHORT *num_property);

/* Functions related to internal error mappings */
static void MapDUPMStatusToJNIUPMStatus(_in_ DUPM_API_STATUS dupm_status,
        _out_ JNI_UPM_STATUS *jni_upm_status);

static void MapResponseStatus(_in_ DUPM_API_STATUS dupm_status,
        _out_ JNI_UPM_RESPONSE_STATUS *upm_response_status);

static void MapPropertyStatus(_in_ DUPM_API_PROPERTY_STATUS prop_status,
        _out_ JNI_UPM_RESPONSE_STATUS *upm_response_status);

static void MapDUPMServerTypeToCOREServerType(
    _in_ DUPM_API_SERVER_TYPE server_type, _out_ PROV_INFO_TYPE *prov_type);

/*************************** EXTERNAL FUNCTIONS *******************************/
NATEXPORT jint NATCALL NATUPM_natSend(_in_ NatEnv *env,
            _in_ jobject jUserProfileRequestObj)
{
    STATUS status = ERROR;
    JNI_UPM_STATUS jni_upm_status = JNI_UPM_STATUS_NOT_OK;
    DUPM_API_STATUS dupm_status = DUPM_API_STATUS_NOT_OK;
    DUPM_API_HANDLE request_handle = UPM_HANDLE_INVALID;
    DUPM_API_PROPERTY_REQUEST request_info = {0};

    EPGE_ENTRY_DBG(("NATUPM_natSend"));
    if ((env == NULL) || (jUserProfileRequestObj == 0))
    {
        EPGE_ERROR_DBG(("NATUPM_natSend: Invalid parameters."));
        return (jint)jni_upm_status;
    }

    EPGE_DBG(("NATUPM_natSend"));

    status = DeserializeUserProfileRequest(env,
                    jUserProfileRequestObj, &request_info);
    EPGE_DBG(("NATUPM_natSend: DeserializeUserProfileRequest: "
                "status[%d]", status));

    if (OK == status)
    {
        dupm_status = ENGAPIUPMSendPropertyRequest(
                            &request_info, &request_handle);
        EPGE_DBG(("NATUPM_natSend: ENGAPIUPMSendPropertyRequest: status[%d] "
                    "request_handle[%d]", dupm_status, request_handle));

        MapDUPMStatusToJNIUPMStatus(dupm_status, &jni_upm_status);
        EPGE_DBG(("NATUPM_natSend: MapDUPMStatusToJNIUPMStatus: "
                "jni_upm_status[%d]", jni_upm_status));

        if ((JNI_UPM_STATUS_SYNCH == jni_upm_status)
                || (JNI_UPM_STATUS_ASYNCH == jni_upm_status))
        {
            status = AddUserProfileListEntry(env,
                        request_handle, jUserProfileRequestObj);
            EPGE_DBG(("NATUPM_natSend: AddUserProfileListEntry: status[%d]",
                        status));
            if (OK != status)
            {
                EPGE_ERROR_DBG(("NATUPM_natSend: Failed to add entry"));
                jni_upm_status = JNI_UPM_STATUS_NOT_OK;
            }
        }

        /* Update response information in Cache for Synch response */
        if (JNI_UPM_STATUS_SYNCH == jni_upm_status)
        {
            status = UpdateUserProfileResponseInfo(request_handle,
                                    dupm_status, &request_info);
            if (OK != status)
            {
                EPGE_ERROR_DBG(("NATUPM_natSend: Failed to update response"));
                jni_upm_status = JNI_UPM_STATUS_NOT_OK;
            }
        }
    }

    /* Freeing the memory allocated for request */
    if (JNI_UPM_STATUS_SYNCH != jni_upm_status)
    {
        if (NULL != request_info.property_info)
        {
            ENGAPIUPMFreePropertyInfo(request_info.property_info,
                        request_info.num_of_property);
            request_info.property_info = NULL;
        }
    }

    EPGE_DBG(("NATUPM_natSend: ENGAPIUPMSendPropertyRequest: "
                "jni_upm_status[%d]", jni_upm_status));
    EPGE_EXIT_DBG(("NATUPM_natSend"));
    return (jint)jni_upm_status;
}

NATEXPORT jint NATCALL NATUPM_natCancel(_in_ NatEnv *env,
        _in_ jobject jUserProfileRequestObj)
{
    STATUS status = ERROR;
    DUPM_API_HANDLE request_handle = UPM_HANDLE_INVALID;

    EPGE_ENTRY_DBG(("NATUPM_natCancel"));
    if ((env == NULL) || (jUserProfileRequestObj == 0))
    {
        EPGE_ERROR_DBG(("NATUPM_natCancel: Invalid parameters."));
        return status;
    }
    EPGE_DBG(("NATUPM_natCancel"));
    /* Get the request handle from request object */
    status = DeSerializeUserProfileRequestHandle(env,
                    jUserProfileRequestObj, &request_handle);

    /* Remove the entry from the linked list. */
    if (OK == status)
    {
        status = RemoveUserProfileListEntry(request_handle);
        EPGE_DBG(("NATUPM_natCancel: RemoveUserProfileListEntry: "
                        "status[%d]", status));
    }
    EPGE_EXIT_DBG(("NATUPM_natCancel"));
    return status;
}

NATEXPORT jint NATCALL NATUPM_natDestroy(_in_ NatEnv *env,
        _in_ jobject jUserProfileRequestObj)
{
    STATUS status = ERROR;
    DUPM_API_HANDLE request_handle = UPM_HANDLE_INVALID;

    EPGE_ENTRY_DBG(("NATUPM_natDestroy"));
    if ((env == NULL) || (jUserProfileRequestObj == 0))
    {
        EPGE_ERROR_DBG(("NATUPM_natDestroy: Invalid parameters."));
        return status;
    }
    EPGE_DBG(("NATUPM_natDestroy"));
    /* Get the request handle from request object */
    status = DeSerializeUserProfileRequestHandle(env,
                jUserProfileRequestObj, &request_handle);
    EPGE_DBG(("NATUPM_natDestroy: DeSerializeUserProfileRequestHandle: "
                "status[%d] request_handle[%d]", status, request_handle));

    /* Remove the entry from the linked list. */
    if (OK == status)
    {
        status = RemoveUserProfileListEntry(request_handle);
        EPGE_DBG(("NATUPM_natDestroy: RemoveUserProfileListEntry: "
                        "status[%d]", status));
    }
    EPGE_EXIT_DBG(("NATUPM_natDestroy"));
    return status;
}

NATEXPORT jint NATCALL NATUPM_natGetUserProfileResponse(_in_ NatEnv *env,
    _out_ jobject jUserProfileResponseObj, _in_ jobject jUserProfileRequestObj)
{
    STATUS status = ERROR;
    DUPM_API_HANDLE request_handle = UPM_HANDLE_INVALID;
    DUPM_API_RESPONSE_EVENT response_info = {0};

    EPGE_ENTRY_DBG(("NATUPM_natGetUserProfileResponse"));
    if ((env == NULL) || (jUserProfileResponseObj == 0)
            || (jUserProfileRequestObj == 0))
    {
        EPGE_ERROR_DBG(("NATUPM_natGetUserProfileResponse: Invalid parameters"));
        return (jint)status;
    }

    EPGE_DBG(("NATUPM_natGetUserProfileResponse"));

    status = DeSerializeUserProfileRequestHandle(env,
                jUserProfileRequestObj, &request_handle);
    EPGE_DBG(("NATUPM_natGetUserProfileResponse: "
        "DeSerializeUserProfileRequestHandle: status[%d] request_handle[%d]",
            status, request_handle));

    if (OK == status)
    {
        status = GetUserProfileResponseInfo(request_handle, &response_info);
        EPGE_DBG(("NATUPM_natGetUserProfileResponse: GetUserProfileResponseInfo:"
                    " status[%d]", status));
        if (OK == status)
        {
            status = SerializeUserProfileResponse(env,
                        jUserProfileResponseObj, &response_info);
            EPGE_DBG(("NATUPM_natGetUserProfileResponse: "
                "SerializeUserProfileResponse: status[%d]", status));
        }
        else
        {
            EPGE_ERROR_DBG(("NATUPM_natGetUserProfileResponse: Failed"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("NATUPM_natGetUserProfileResponse: Invalid request"));
    }
    EPGE_EXIT_DBG(("NATUPM_natGetUserProfileResponse"));
    return (jint)status;
}

NATEXPORT void NATCALL NATUPM_natSetPropertyChangeCallback(_in_ NatEnv *env,
    _in_ jobject jUserProfileProviderObj, _in_ jobject jPropChangeHandlerObj)
{
    NAT_CLASSREF clsp = NULLVAL;
    int meth_index = 0;

    EPGE_ENTRY_DBG(("NATUPM_natSetPropertyChangeCallback"));
    if ((NULL == env) || (0 == jPropChangeHandlerObj))
    {
        ResetPropertyChangeInfo();
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jPropChangeHandlerObj);
        if (NULLVAL != clsp)
        {
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            f_property_change_info.cb_env = env;
            f_property_change_info.jHandlerObj = jPropChangeHandlerObj;
            f_property_change_info.notify_meth = NAT_GET_METHOD(env,
                    clsp, meth_index, "propertyChangeEvent", "(II)V");
            SET_PERSISTENT_FLAG(env, f_property_change_info.jHandlerObj);

            ENGAPIUPMRegisterPropertyChangeHandler(NotifyJava_PropertyChangeEvent);
        }
        else
        {
            EPGE_DBG(("NATUPM_natSetPropertyChangeCallback: Failed"));
        }
    }
    EPGE_EXIT_DBG(("NATUPM_natSetPropertyChangeCallback"));
}

NATEXPORT void NATCALL NATUPM_natFillPropertyDescriptionInfo(_in_ NatEnv *env,
    _in_ jobject jUserProfileProviderObj, _in_ jobjectArray jPropertyDescriptionObjArray)
{
    USHORT property_desc_length = 0;
    USHORT count = 0;

    EPGE_ENTRY_DBG(("NATUPM_natFillPropertyDescriptionInfo"));
    if ((NULL == env) || (0 == jPropertyDescriptionObjArray)
            || (NULL == f_property_change_info.property))
    {
        EPGE_ERROR_DBG(("NATUPM_natFillPropertyDescriptionInfo: Null data"));
        return;
    }
    EPGE_DBG(("NATUPM_natFillPropertyDescriptionInfo"));

    property_desc_length = (USHORT)NAT_GET_ARRAY_LEN(env,
                                    jPropertyDescriptionObjArray);
    EPGE_DBG(("NATUPM_natFillPropertyDescriptionInfo: num property[%d]",
                property_desc_length));

    for (count = 0; count < property_desc_length; count ++)
    {
        SerializeUserProfilePropertyDescription(env,
            NAT_GET_OBJECTARRAY_ELEMENT(env, jPropertyDescriptionObjArray, count),
            f_property_change_info.property);
    }

    /* Free the memory area allocated */
    ENGAPIUPMFreePropertyInfo(f_property_change_info.property,
        UPM_SINGLE_PROPERTY);
    f_property_change_info.property = NULL;

    EPGE_EXIT_DBG(("NATUPM_natFillPropertyDescriptionInfo"));
}

void com_nds_core_epg_upm_shutdown(void)
{
    EPGE_ENTRY_DBG(("com_nds_core_epg_upm_shutdown"));
    EPGE_DBG(("com_nds_core_epg_upm_shutdown"));
    RemoveUserProfileList();
    ENGAPIUPMRegisterResponseListener(NULL);

    /* Reset property change event callback members */
    ResetPropertyChangeInfo();

    EPGE_EXIT_DBG(("com_nds_core_epg_upm_shutdown"));
}

/*************************** INTERNAL FUNCTIONS *******************************/
static void NotifyJava_UserProfileRequestStatus(
        _in_ DUPM_API_RESPONSE_EVENT *response_event)
{
    STATUS status = OK;
    JNI_USER_PROFILE_REQUEST_REF jni_request_obj = NULLVAL;
    USER_PROFILE_LIST_ENTRY *list_entry = NULL;

    EPGE_ENTRY_DBG(("NotifyJava_UserProfileRequestStatus"));
    if (NULL == response_event)
    {
        status = ERROR;
        EPGE_ERROR_DBG(("NotifyJava_UserProfileRequestStatus: NUll data"));
    }

    if (OK == status)
    {
        EPGE_DBG(("NotifyJava_UserProfileRequestStatus: request_handle[%d]",
                    response_event->request_handle));

        list_entry = GetUserProfileListEntry(response_event->request_handle);
        EPGE_DBG(("NotifyJava_UserProfileRequestStatus: GetUserProfileListEntry:"
                    " list_entry[0x%x]", list_entry));
        if (NULL == list_entry)
        {
            status = ERROR;
            EPGE_DBG(("NotifyJava_UserProfileRequestStatus: Request not present"));
        }
    }

    if (OK == status)
    {
        /* Update the response info in cache */
        list_entry->response_info = response_event;

        jni_request_obj = (JNI_USER_PROFILE_REQUEST_REF)NAT_GET_OBJREF(
                list_entry->request_info->cb_env,
                list_entry->request_info->jRequestObj);
        if (NULLVAL != jni_request_obj)
        {
            CALL_VOID_METHOD_NPARAMS(list_entry->request_info->cb_env,
                list_entry->request_info->notify_meth,
                NAT_GET_OBJECT(env, jni_request_obj, handler,
                    NAT_SIG_JOBJ_UPM_HANDLER), 0x1, 1,
                list_entry->request_info->jRequestObj);
            EPGE_DBG(("NotifyJava_UserProfileRequestStatus: Notified"));
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("NotifyJava_UserProfileRequestStatus: NUll data"));
        }
    }

    /* Free the allocated memory when listener is not registered */
    if ((OK != status) && (NULL != response_event))
    {
        if (NULL != response_event->property_response)
        {
            ENGAPIUPMFreePropertyInfo(response_event->property_response,
                                response_event->num_property);
            response_event->property_response = NULL;
        }
        APIFree(response_event);
        response_event = NULL;
    }
    EPGE_EXIT_DBG(("NotifyJava_UserProfileRequestStatus"));
}

static void NotifyJava_PropertyChangeEvent(
        _in_ DUPM_API_PROPERTY_INFO *property_info)
{
    ULONG property_mask = 0;
    USHORT num_property = 0;

    EPGE_ENTRY_DBG(("NotifyJava_PropertyChangeEvent"));
    if (NULL == property_info)
    {
        EPGE_ERROR_DBG(("NotifyJava_PropertyChangeEvent: Null input"));
        return;
    }

    EPGE_DBG(("NotifyJava_PropertyChangeEvent: prop type[%d]", property_info->type));

    GetUPMPropertyInfo(property_info, &property_mask, &num_property);
    EPGE_DBG(("NotifyJava_PropertyChangeEvent: GetUPMPropertyInfo: "
        "num property[%d] property_mask[%d]", num_property, property_mask));

    if ((num_property > 0) && (NULLVAL != f_property_change_info.notify_meth))
    {
        f_property_change_info.property = property_info;

        CALL_VOID_METHOD_NPARAMS(f_property_change_info.cb_env,
            f_property_change_info.notify_meth,
            f_property_change_info.jHandlerObj,
            0x00, 2, property_mask, num_property);
    }
    else
    {
        EPGE_ERROR_DBG(("NotifyJava_PropertyChangeEvent: "
                    "No valid property to be notified/listener not registered"));
        /* Free the memory area allocated */
        ENGAPIUPMFreePropertyInfo(property_info, UPM_SINGLE_PROPERTY);
    }
    EPGE_EXIT_DBG(("NotifyJava_PropertyChangeEvent"));
}

/* DeSerialization functions */
static STATUS DeserializeUserProfileRequest(_in_ NatEnv *env,
    _in_ jobject jUserProfileRequestObj,
    _out_ DUPM_API_PROPERTY_REQUEST *request_info)
{
    STATUS status = ERROR;
    JNI_USER_PROFILE_REQUEST_REF jni_req_obj = NULLVAL;
    jobjectArray jPropertyObjArray = 0;
    USHORT num_property = 0;
    USHORT count = 0;
    JNI_UPM_REQUEST_TYPE jRequestType = JNI_UPM_REQUEST_TYPE_UNDEF;

    EPGE_DBG(("DeserializeUserProfileRequest: "));
    jni_req_obj = (JNI_USER_PROFILE_REQUEST_REF)NAT_GET_OBJREF(env,
                        jUserProfileRequestObj);
    if (NULLVAL != jni_req_obj)
    {
        jRequestType = NAT_GET_INT(env,jni_req_obj, requestType);
        if (JNI_UPM_REQUEST_TYPE_GET_RECENT_DATA == jRequestType)
        {
            /*If request is for most recent data. then set request_flag */
            request_info->operation_type = DUPM_API_OPERATION_TYPE_GET;
            request_info->operation_flag = DUPM_API_OPERATION_FLAG_MOST_RECENT;
        }
        else
        {
            request_info->operation_type = jRequestType;
        }

        EPGE_DBG(("DeserializeUserProfileRequest: request type[%d], operation_flag[%d]",
                    request_info->operation_type, request_info->operation_flag));

        jPropertyObjArray = NAT_GET_OBJECT(env,
                    jni_req_obj, property, NAT_SIG_JOBJ_ARR);
        /* Get the array length */
        if (0 != jPropertyObjArray)
        {
            num_property = (USHORT)NAT_GET_ARRAY_LEN(env, jPropertyObjArray);
            EPGE_DBG(("DeserializeUserProfileRequest: num property[%d]",
                        num_property));
        }

        if (num_property > 0)
        {
            request_info->property_info = (DUPM_API_PROPERTY_INFO *)
                    APIMalloc(num_property * sizeof(DUPM_API_PROPERTY_INFO));
            if (NULL == request_info->property_info)
            {
                EPGE_ERROR_DBG(("Failed to allocate memory"));
                return status;
            }
            memset(request_info->property_info, 0x00,
                    (num_property * sizeof(DUPM_API_PROPERTY_INFO)));
            request_info->num_of_property = num_property;
        }

        for (count = 0; count < num_property; count ++)
        {
            status = DeSerializeUserProfileProperty(env,
                NAT_GET_OBJECTARRAY_ELEMENT(env, jPropertyObjArray, count),
                &request_info->property_info[count]);
            EPGE_DBG(("DeserializeUserProfileRequest: "
                    "DeSerializeUserProfileProperty: status[%d] loop[%d]",
                    status, count));
            if (OK != status)
            {
                EPGE_ERROR_DBG(("DeserializeUserProfileRequest: "
                                    "Failed to parse property"));
                break;
            }
        }
    }

    EPGE_DBG(("DeserializeUserProfileRequest: status[%d] request type[%d]",
                status, request_info->operation_type));
    return status;
}

static STATUS DeSerializeUserProfileProperty(
        _in_ NatEnv *env, _in_ jobject jUserProfilePropertyObj,
        _out_ DUPM_API_PROPERTY_INFO *property_info)
{
    STATUS status = ERROR;
    JNI_USER_PROFILE_PROPERTY_REF jni_property_obj = NULLVAL;
    JNI_UPM_PROPERTY_TYPE jni_prop_type = JNI_UPM_PROPERTY_TYPE_INVALID;

    EPGE_DBG(("DeSerializeUserProfileProperty"));

    if (0 == jUserProfilePropertyObj)
    {
        EPGE_DBG(("DeSerializeUserProfileProperty: Invalid property object"));
        return status;
    }

    jni_property_obj = (JNI_USER_PROFILE_PROPERTY_REF)NAT_GET_OBJREF(env,
                            jUserProfilePropertyObj);
    if (NULLVAL == jni_property_obj)
    {
        EPGE_DBG(("DeSerializeUserProfileProperty: Invalid property object"));
        return status;
    }

    jni_prop_type = NAT_GET_INT(env, jni_property_obj, propertyType);
    EPGE_DBG(("DeSerializeUserProfileProperty: type[%d]", jni_prop_type));

    switch (jni_prop_type)
    {
        case JNI_UPM_PROPERTY_TYPE_USER_RATING:
        {
            status = DeSerializeUserRating(env,
                            jUserProfilePropertyObj, property_info);
        }
            break;
        case JNI_UPM_PROPERTY_TYPE_USER_RATING_POST:
        {
            property_info->type = DUPM_API_PROPERTY_USER_RATING_POST;
            property_info->property_data.user_rating_post_info = (DUPM_API_USER_RATING_POST_INFO *)
                APIMalloc(sizeof(DUPM_API_USER_RATING_POST_INFO));

            if (NULL == property_info->property_data.user_rating_post_info)
            {
                EPGE_DBG(("DeSerializeUserRating: ERROR. Failed to allocate memory"));
                return status;
            }

            status = DeSerializePostFilterParams(env,
                        jUserProfilePropertyObj, property_info);
        }
            break;

        case JNI_UPM_PROPERTY_TYPE_DISK_QUOTA_INFO:
        case JNI_UPM_PROPERTY_TYPE_TUNER_QUOTA_INFO:
        case JNI_UPM_PROPERTY_TYPE_VOD_CATALOG_ID:
        case JNI_UPM_PROPERTY_TYPE_CMDC_REGION_ID:
        case JNI_UPM_PROPERTY_TYPE_HOUSE_HOLD_ID:
        case JNI_UPM_PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO:
        case JNI_UPM_PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
        case JNI_UPM_PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO:
        {
            status = DeSerializeProvisionInfoRequest(jni_prop_type,property_info);
        }
            break;
        default:
            break;
    }
    return status;
}

static STATUS DeSerializeUserRating(_in_ NatEnv *env,
        _in_ jobject jUserProfilePropertyObj,
        _in_ DUPM_API_PROPERTY_INFO *property_info)
{
    STATUS status = ERROR;
    jobject jPropertyValueObj = 0;
    NAT_INT_OBJREF jni_integer_data = NULLVAL;
    JNI_USER_PROFILE_PROPERTY_REF jni_property_obj = NULLVAL;

    EPGE_DBG(("DeSerializeUserRating"));

    property_info->type = DUPM_API_PROPERTY_USER_RATING;

    property_info->property_data.user_rating_info = (DUPM_API_USER_RATING_INFO *)
        APIMalloc(sizeof(DUPM_API_USER_RATING_INFO));
    if (NULL == property_info->property_data.user_rating_info)
    {
        EPGE_DBG(("DeSerializeUserRating: ERROR. Failed to allocate memory"));
        return status;
    }

    jni_property_obj = (JNI_USER_PROFILE_PROPERTY_REF)NAT_GET_OBJREF(env,
                                    jUserProfilePropertyObj);
    if (NULLVAL == jni_property_obj)
    {
        EPGE_DBG(("DeSerializeUserRating: Invalid property object"));
        return status;
    }

    /* Get the rating value */
    jPropertyValueObj = NAT_GET_OBJECT(env,
            jni_property_obj, propertyValue, NAT_SIG_JOBJ);
    if (0 == jPropertyValueObj)
    {
        EPGE_DBG(("DeSerializeUserRating: ERROR. Invalid Property object"));
        return status;
    }

    jni_integer_data = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jPropertyValueObj);
    if (NULLVAL == jni_integer_data)
    {
        EPGE_DBG(("DeSerializeUserRating: ERROR. Invalid object"));
        return status;
    }

    property_info->property_data.user_rating_info->rating_value =
            NAT_GET_INT(env, jni_integer_data, value);
    EPGE_DBG(("DeSerializeUserRating: rating_value[%d]",
                property_info->property_data.user_rating_info->rating_value));

    /* Deserialize filter data */
    status = DeSerializeFilterParams(env,
                jUserProfilePropertyObj, property_info);
    return status;
}

static STATUS DeSerializeFilterParams(_in_ NatEnv *env,
    _in_ jobject jUserProfilePropertyObj,
    _out_ DUPM_API_PROPERTY_INFO *property_info)
{
    STATUS status = ERROR;
    jobject jFilterObj = 0;
    jobjectArray jFilterDataObjArray = 0;
    jobjectArray jFilterTypeArrayObj = 0;
    jint *jFilterTypeArray = NULL;
    JNI_USER_PROFILE_PROPERTY_REF jni_property_obj = NULLVAL;
    JNI_FILTER_DATA_REF jni_filter_data = NULLVAL;
    DUPM_API_FILTER_CONFIG_PARAMS *filter_param = NULL;
    USHORT num_filter = 0;
    USHORT count = 0;

    jni_property_obj = (JNI_USER_PROFILE_PROPERTY_REF)NAT_GET_OBJREF(env,
                                        jUserProfilePropertyObj);
    if (NULLVAL == jni_property_obj)
    {
        EPGE_DBG(("DeSerializeFilterParams: Invalid property object"));
        return status;
    }

    jFilterObj = NAT_GET_OBJECT(env,
            jni_property_obj, filter, NAT_SIG_JOBJ_PROPERTY_FILTER_DATA);
    if (0 == jFilterObj)
    {
        EPGE_ERROR_DBG(("DeSerializeFilterParams: Filter not set"));
        return status;
    }

    jni_filter_data = (JNI_FILTER_DATA_REF)NAT_GET_OBJREF(env, jFilterObj);
    if (NULLVAL == jni_filter_data)
    {
        EPGE_ERROR_DBG(("DeSerializeFilterParams: Filter is NULL"));
        return status;
    }

    jFilterTypeArrayObj = NAT_GET_OBJECT(env,
                jni_filter_data, type, NAT_SIG_JINT_ARR);
    if (0 == jFilterTypeArrayObj)
    {
        EPGE_ERROR_DBG(("DeSerializeFilterParams: Filter type not set"));
        return status;
    }

    num_filter = (USHORT)NAT_GET_ARRAY_LEN(env, jFilterTypeArrayObj);
    EPGE_DBG(("DeSerializeFilterParams: num filter[%d]", num_filter));
    if (0 == num_filter)
    {
        EPGE_ERROR_DBG(("DeSerializeFilterParams: Filter length is zero"));
        return status;
    }

    jFilterDataObjArray = NAT_GET_OBJECT(env,
                jni_filter_data, data, NAT_SIG_JOBJ_ARR);
    if (0 == jFilterDataObjArray)
    {
        EPGE_ERROR_DBG(("DeSerializeFilterParams: Filter data not set"));
        return status;
    }

    property_info->property_data.user_rating_info->number_of_config = num_filter;
    property_info->property_data.user_rating_info->filter_params =
        (DUPM_API_FILTER_CONFIG_PARAMS *)APIMalloc(
            num_filter * sizeof(DUPM_API_FILTER_CONFIG_PARAMS));
    filter_param = property_info->property_data.user_rating_info->filter_params;
    if (NULL == filter_param)
    {
        EPGE_ERROR_DBG(("DeSerializeFilterParams: Failed to allocate"));
        return status;
    }

    jFilterTypeArray = NAT_GET_INTARRAY_ELEMENTS(env, jFilterTypeArrayObj);
    if (NULL == jFilterTypeArray)
    {
        EPGE_ERROR_DBG(("DeSerializeFilterParams: Filter type not set"));
        return status;
    }

    for (count = 0; count < num_filter; count++)
    {
        status = DeSerializeRequestHash(env,
            NAT_GET_OBJECTARRAY_ELEMENT(env, jFilterDataObjArray, count),
            jFilterTypeArray[count], &filter_param[count]);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("DeSerializeFilterParams: Failed to parse filter"));
            break;
        }
    }
    NAT_RELEASE_INTARRAY_ELEMENTS(env, jFilterTypeArrayObj, jFilterTypeArray);
    return status;
}

static STATUS DeSerializePostFilterParams(_in_ NatEnv *env,
    _in_ jobject jUserProfilePropertyObj,
    _out_ DUPM_API_PROPERTY_INFO *property_info)
{
    STATUS status = ERROR;
    jobject jFilterObj = 0;
    jobjectArray jFilterDataObjArray = 0;
    jobjectArray jFilterTypeArrayObj = 0;
    jint *jFilterTypeArray = NULL;
    JNI_USER_PROFILE_PROPERTY_REF jni_property_obj = NULLVAL;
    JNI_FILTER_DATA_REF jni_filter_data = NULLVAL;
    DUPM_API_FILTER_CONFIG_PARAMS *filter_param = NULL;
    USHORT num_filter = 0;
    USHORT count = 0;

    jni_property_obj = (JNI_USER_PROFILE_PROPERTY_REF)NAT_GET_OBJREF(env,
                                        jUserProfilePropertyObj);
    if (NULLVAL == jni_property_obj)
    {
        EPGE_DBG(("DeSerializePostFilterParams: Invalid property object"));
        return status;
    }

    jFilterObj = NAT_GET_OBJECT(env,
            jni_property_obj, filter, NAT_SIG_JOBJ_PROPERTY_FILTER_DATA);
    if (0 == jFilterObj)
    {
        EPGE_ERROR_DBG(("DeSerializePostFilterParams: Filter not set"));
        return status;
    }

    jni_filter_data = (JNI_FILTER_DATA_REF)NAT_GET_OBJREF(env, jFilterObj);
    if (NULLVAL == jni_filter_data)
    {
        EPGE_ERROR_DBG(("DeSerializePostFilterParams: Filter is NULL"));
        return status;
    }

    jFilterTypeArrayObj = NAT_GET_OBJECT(env,
                jni_filter_data, type, NAT_SIG_JINT_ARR);
    if (0 == jFilterTypeArrayObj)
    {
        EPGE_ERROR_DBG(("DeSerializePostFilterParams: Filter type not set"));
        return status;
    }

    num_filter = (USHORT)NAT_GET_ARRAY_LEN(env, jFilterTypeArrayObj);
    EPGE_DBG(("DeSerializeFilterParams: num filter[%d]", num_filter));
    if (0 == num_filter)
    {
        EPGE_ERROR_DBG(("DeSerializePostFilterParams: Filter length is zero"));
        return status;
    }

    jFilterDataObjArray = NAT_GET_OBJECT(env,
                jni_filter_data, data, NAT_SIG_JOBJ_ARR);
    if (0 == jFilterDataObjArray)
    {
        EPGE_ERROR_DBG(("DeSerializePostFilterParams: Filter data not set"));
        return status;
    }

    property_info->property_data.user_rating_post_info->number_of_config = num_filter;
    property_info->property_data.user_rating_post_info->filter_params =
        (DUPM_API_FILTER_CONFIG_PARAMS *)APIMalloc(
            num_filter * sizeof(DUPM_API_FILTER_CONFIG_PARAMS));
    filter_param = property_info->property_data.user_rating_post_info->filter_params;
    if (NULL == filter_param)
    {
        EPGE_ERROR_DBG(("DeSerializePostFilterParams: Failed to allocate"));
        return status;
    }

    jFilterTypeArray = NAT_GET_INTARRAY_ELEMENTS(env, jFilterTypeArrayObj);
    if (NULL == jFilterTypeArray)
    {
        EPGE_ERROR_DBG(("DeSerializePostFilterParams: Filter type not set"));
        return status;
    }

    for (count = 0; count < num_filter; count++)
    {
        status = DeSerializeRequestHash(env,
            NAT_GET_OBJECTARRAY_ELEMENT(env, jFilterDataObjArray, count),
            jFilterTypeArray[count], &filter_param[count]);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("DeSerializePostFilterParams: Failed to parse filter"));
            break;
        }
    }

    NAT_RELEASE_INTARRAY_ELEMENTS(env, jFilterTypeArrayObj, jFilterTypeArray);
    return status;
}

static STATUS DeSerializeLocInfoFilter(_in_ NatEnv *env,
        _in_ jobject jFilterDataObject, _out_ JNI_LOCATOR *jni_loc)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                        jFilterDataObject, &locator);
    EPGE_DBG(("DeSerializeLocInfoFilter: "
        "NATLOCATOR_DeSerialiseLocatorToEngineLocator: status[%d]", status));
    if (OK == status)
    {
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
        if (locator.content_identifier[0] == '\0')
        {
            status = APPBASE_GetContentIdentifierFromLocator(&locator,
                        locator.content_identifier);
            EPGE_DBG(("DeSerializeLocInfoFilter: "
                "APPBASE_GetContentIdentifierFromLocator: status[%d] "
                "cid[%s]", status, locator.content_identifier));
        }
        else
        {
            EPGE_DBG(("DeSerializeLocInfoFilter: cid[%s] already present",
                locator.content_identifier));
        }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
    }

    if (OK == status)
    {
        status = NATLOCATOR_JNILocatorFromEngine(env, jni_loc, &locator);
        EPGE_DBG(("DeSerializeLocInfoFilter: NATLOCATOR_JNILocatorFromEngine: "
                "status[%d]", status));
    }
    return status;
}

static STATUS DeSerializeRequestHash(_in_ NatEnv *env,
        _in_ jobject jFilterDataObject, _in_ DUPM_API_FILTER_TYPE filter_type,
        _out_ DUPM_API_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = ERROR;
    JNI_LOCATOR jni_loc = {0};
    uint32_t num_of_values = 1;

    if (0 == jFilterDataObject)
    {
        EPGE_ERROR_DBG(("DeSerializeRequestHash: Null parameter."));
        return status;
    }

    EPGE_DBG(("DeSerializeRequestHash: Filter type:[%d]", filter_type));
    switch (filter_type)
    {
        case DUPM_API_FILTER_TYPE_LOCATOR:
        {
            /* Parse the content identifier from the locator */
            status = DeSerializeLocInfoFilter(env, jFilterDataObject, &jni_loc);
            EPGE_DBG(("DeSerializeRequestHash: DeSerializeLocInfoFilter: "
                    "status[%d]", status));
            if (OK == status)
            {
                status = DeSerializePlainStringFilterParams(env,
                            jni_loc.contentIdentifier, filter_param);
                EPGE_DBG(("DeSerializeRequestHash: "
                    "DeSerializePlainStringFilterParams: status[%d]", status));
            }
            /* update the filter type */
            filter_type = DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER;
        }
            break;
        case DUPM_API_FILTER_TYPE_PROFILE_ID:
        case DUPM_API_FILTER_TYPE_PANEL_ID:
        case DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER:
        case DUPM_API_FILTER_TYPE_STAR_RATING_VALUE:
        case DUPM_API_FILTER_TYPE_LIKE_OR_DISLIKE_BOOLEAN:
        {
            status = DeSerializeIntFilterParams(env,
                        jFilterDataObject, filter_param);
        }
            break;
        default:
            EPGE_ERROR_DBG(("DeSerializeRequestHash: Unknown Filter type."));
            break;
    }

    if (OK == status)
    {
        filter_param->filter_type = filter_type;
        filter_param->config_info.num_of_values = num_of_values;

    }
    else
    {
        filter_param->filter_type = DUPM_API_FILTER_TYPE_UNDEF;
    }
    EPGE_DBG(("DeSerializeRequestHash: status:[%d]", status));
    return status;
}

static STATUS DeSerializeIntFilterParams(_in_ NatEnv *env,
    _in_ jobject jFilterDataObject,
    _out_ DUPM_API_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = ERROR;
    NAT_INT_OBJREF jni_int_param = NULLVAL;
    uint32_t *param = NULL;

    param = (uint32_t *)APIMalloc(sizeof(uint32_t));
    if (NULL != param)
    {
        jni_int_param = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jFilterDataObject);
        if (NULLVAL != jni_int_param)
        {
            /* Copy the value to the memory allocated. */
            *param = NAT_GET_INT(env, jni_int_param, value);
            filter_param->config_info.value.p_uint_value = param;
            EPGE_DBG(("DeSerializeIntFilterParams: value[%d]", *param));
            status = OK;
        }
    }
    return status;
}

static STATUS DeSerializePlainStringFilterParams(_in_ NatEnv *env,
    _in_ jstring jFilterDataObject,
    _out_ DUPM_API_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = ERROR;
    UBYTE temp_str[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};
    USHORT str_len = 0;

    JavaStringToCUBYTEArray(env, jFilterDataObject,
                temp_str, EPGE_MAX_LOCATOR_URI_LENGTH);
    EPGE_DBG(("DeSerializePlainStringFilterParams: String:[%s]", temp_str));

    APIStrLen(temp_str, &str_len);
    if (0 < str_len)
    {
        filter_param->config_info.value.p_char_value = APIMalloc(str_len + 1);
        if (NULL != filter_param->config_info.value.p_char_value)
        {
            memcpy(filter_param->config_info.value.p_char_value,
                    temp_str, str_len);
            filter_param->config_info.value.p_char_value[str_len - 1] = '\0';
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("DeSerializePlainStringFilterParams() "
                                "Failed to allocate"));
        }
    }
    return status;
}

static STATUS DeSerializeUserProfileRequestHandle(_in_ NatEnv *env,
    _in_ jobject jUserProfileRequestObj, _out_ DUPM_API_HANDLE *request_handle)
{
    STATUS status = ERROR;
    JNI_USER_PROFILE_REQUEST_REF jni_req_obj = NULLVAL;

    /* Update the request handle */
    jni_req_obj = (JNI_USER_PROFILE_REQUEST_REF)NAT_GET_OBJREF(env,
                    jUserProfileRequestObj);
    if (NULLVAL != jni_req_obj)
    {
        *request_handle = NAT_GET_LONG_LO(
                NAT_GET_LONG(env, jni_req_obj, requestHandle));
        status = OK;
    }
    return status;
}

static DUPM_API_PROVISION_INFO_TYPE MapJNIPropTypetoUPMProvInfoType(JNI_UPM_PROPERTY_TYPE jni_prop_type)
{
    DUPM_API_PROVISION_INFO_TYPE prov_info_type = DUPM_API_PROVISION_INFO_TYPE_UNDEF;

    switch(jni_prop_type)
    {
        case JNI_UPM_PROPERTY_TYPE_HOUSE_HOLD_ID:
            prov_info_type = DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID;
            break;
        case JNI_UPM_PROPERTY_TYPE_VOD_CATALOG_ID:
            prov_info_type = DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID;
            break;
        case JNI_UPM_PROPERTY_TYPE_CMDC_REGION_ID:
            prov_info_type = DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID;
            break;
        case JNI_UPM_PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
        case JNI_UPM_PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO:
        case JNI_UPM_PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO:
            prov_info_type = DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES;
            break;
        case JNI_UPM_PROPERTY_TYPE_DISK_QUOTA_INFO:
            prov_info_type = DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA;
            break;
        case JNI_UPM_PROPERTY_TYPE_TUNER_QUOTA_INFO:
            prov_info_type = DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA;
            break;
        default:
            break;
    }
    return prov_info_type;
}

static DUPM_API_SUBSCRIPTION_TYPE MapJNIPropTypetoUPMSubscInfoType(JNI_UPM_PROPERTY_TYPE jni_prop_type)
{
    DUPM_API_SUBSCRIPTION_TYPE subsc_info_type = DUPM_API_SUBSCRIPTION_UNDEF;

    switch(jni_prop_type)
    {
        case JNI_UPM_PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
            subsc_info_type = DUPM_API_SUBSCRIPTION_TYPE_CDVR;
            break;
        case JNI_UPM_PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO:
            subsc_info_type = DUPM_API_SUBSCRIPTION_TYPE_TBR;
            break;
        case JNI_UPM_PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO:
            subsc_info_type = DUPM_API_SUBSCRIPTION_TYPE_RESTART;
            break;
        default:
            break;
    }
    return subsc_info_type;
}

static STATUS DeSerializeProvisionInfoRequest(_in_ JNI_UPM_PROPERTY_TYPE jni_prop_type,_out_ DUPM_API_PROPERTY_INFO *property_info)
{
    property_info->type = DUPM_API_PROPERTY_PROVISIONING_INFO;

    property_info->property_data.provisioning_info_list =
        (DUPM_API_PROVISION_INFO_LIST *)APIMalloc(sizeof(DUPM_API_PROVISION_INFO_LIST));
    if (NULL == property_info->property_data.provisioning_info_list)
    {
        EPGE_ERROR_DBG(("DeSerializeProvisionInfoRequest: ERROR. Failed to allocate memory"));
        return ERROR;
    }

    property_info->property_data.provisioning_info_list->num_of_prov_info = 1;
    property_info->property_data.provisioning_info_list->prov_info =
            (DUPM_API_PROVISION_INFO *)APIMalloc(sizeof(DUPM_API_PROVISION_INFO));
    if (NULL == property_info->property_data.provisioning_info_list->prov_info)
    {
        EPGE_ERROR_DBG(("DeSerializeProvisionInfoRequest: ERROR. Failed to allocate memory"));
        return ERROR;
    }

    property_info->property_data.provisioning_info_list->prov_info->provision_info_type = MapJNIPropTypetoUPMProvInfoType(jni_prop_type);

    switch(jni_prop_type)
    {
        case JNI_UPM_PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
        case JNI_UPM_PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO:
        case JNI_UPM_PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO:
            {
                DUPM_API_ENABLED_SERVICES_INFO *enabled_services_info = &(property_info->property_data.provisioning_info_list->prov_info->info.enabled_services_info);

                enabled_services_info->num_of_enabled_services = 1;
                enabled_services_info->enabled_services = (DUPM_API_ENABLED_SERVICE *)APIMalloc(sizeof(DUPM_API_ENABLED_SERVICE));
                if(NULL == enabled_services_info->enabled_services)
                {
                    EPGE_ERROR_DBG(("DeSerializeProvisionInfoRequest: ERROR. Failed to allocate memory"));
                    return ERROR;
                }
                else
                {
                    enabled_services_info->enabled_services->subscription_type = MapJNIPropTypetoUPMSubscInfoType(jni_prop_type);
                    enabled_services_info->enabled_services->subscription_status = false;
                }
            }
            break;
        default:
            break;
    }

    return OK;
}

/* Serialization functions */
static STATUS SerializeUserProfileResponse(_in_ NatEnv *env,
    _in_out_ jobject jUserProfileResponseObj,
    _in_ DUPM_API_RESPONSE_EVENT *response_info)
{
    STATUS status = OK;
    JNI_UPM_RESPONSE_STATUS upm_response_status = JNI_UPM_RESPONSE_STATUS_OK;
    JNI_USER_PROFILE_RESPONSE_REF jni_response_obj = NULLVAL;
    jobjectArray jPropertyDescriptionObjArray = 0;
    USHORT property_desc_length = 0;
    USHORT count = 0;

    EPGE_DBG(("SerializeUserProfileResponse"));

    jni_response_obj = (JNI_USER_PROFILE_RESPONSE_REF)
                            NAT_GET_OBJREF(env, jUserProfileResponseObj);
    if (NULLVAL == jni_response_obj)
    {
        EPGE_ERROR_DBG(("SerializeUserProfileResponse: "
                            "Failed to get response object"));
        return ERROR;
    }

    /* Update the status value */
    MapResponseStatus(response_info->status, &upm_response_status);
    EPGE_DBG(("SerializeUserProfileResponse: MapResponseStatus: "
                "response status[%d]", upm_response_status));
    NAT_SET_INT(env, jni_response_obj, status, upm_response_status);

    jPropertyDescriptionObjArray = NAT_GET_OBJECT(env,
                    jni_response_obj, propertyDesc, NAT_SIG_JOBJ_ARR);
    if (0 == jPropertyDescriptionObjArray)
    {
        EPGE_ERROR_DBG(("SerializeUserProfileResponse: "
                            "Invalid property desc object array"));
        return ERROR;
    }

    property_desc_length = (USHORT)NAT_GET_ARRAY_LEN(env,
                                jPropertyDescriptionObjArray);
    EPGE_DBG(("SerializeUserProfilePropertyDescription: num property[%d]",
                property_desc_length));

    for (count = 0; count < property_desc_length; count ++)
    {
        status |= SerializeUserProfilePropertyDescription(env,
            NAT_GET_OBJECTARRAY_ELEMENT(env, jPropertyDescriptionObjArray, count),
            (response_info->property_response + count));
    }

    EPGE_DBG(("SerializeUserProfileResponse: status[%d]", status));
    return status;
}

static STATUS SerializeUserProfilePropertyDescription(_in_ NatEnv *env,
        _in_ jobject jPropertyDescriptionObj,
        _in_ DUPM_API_PROPERTY_INFO *property_info)
{
    STATUS status = ERROR;
    jobject jUserProfilePropertyObj = 0;
    JNI_USER_PROFILE_PROPERTY_DESCRIPTION_REF jni_property_desc_obj = NULLVAL;
    JNI_UPM_RESPONSE_STATUS upm_response_status = JNI_UPM_RESPONSE_STATUS_OK;

    if (0 == jPropertyDescriptionObj)
    {
        EPGE_ERROR_DBG(("SerializeUserProfilePropertyDescription: "
                            "Invalid property desc object"));
        return status;
    }

    jni_property_desc_obj = (JNI_USER_PROFILE_PROPERTY_DESCRIPTION_REF)
                NAT_GET_OBJREF(env, jPropertyDescriptionObj);
    if (NULL == jni_property_desc_obj)
    {
        EPGE_ERROR_DBG(("SerializeUserProfilePropertyDescription: "
                            "Failed to get property desc object"));
        return status;
    }

    MapPropertyStatus(property_info->prop_status, &upm_response_status);
    EPGE_DBG(("SerializeUserProfilePropertyDescription: MapPropertyStatus: "
            "property status[%d]", upm_response_status));

    /* updating the specific property status */
    NAT_SET_INT(env, jni_property_desc_obj, status, upm_response_status);

    jUserProfilePropertyObj = NAT_GET_OBJECT(env,
            jni_property_desc_obj, property, NAT_SIG_JOBJ);
    if (0 == jUserProfilePropertyObj)
    {
        EPGE_ERROR_DBG(("SerializeUserProfilePropertyDescription: "
                            "Invalid property object"));
        return status;
    }

    status = SerializeUserProfileProperty(env, jUserProfilePropertyObj,
                    property_info);
    EPGE_DBG(("SerializeUserProfilePropertyDescription: "
                "SerializeUserProfileProperty: status[%d]", status));
    return status;
}

static STATUS SerializeUserProfileProperty(_in_ NatEnv *env,
        _in_out_ jobject jUserProfilePropertyObj,
        _in_ DUPM_API_PROPERTY_INFO *property)
{
    STATUS status = ERROR;
    JNI_USER_PROFILE_PROPERTY_REF jni_property_obj = NULLVAL;
    JNI_UPM_PROPERTY_TYPE upm_property_type = JNI_UPM_PROPERTY_TYPE_INVALID;
    USHORT count = 0;

    jni_property_obj = (JNI_USER_PROFILE_PROPERTY_REF)NAT_GET_OBJREF(env,
                            jUserProfilePropertyObj);
    if (NULLVAL == jni_property_obj)
    {
        EPGE_ERROR_DBG(("SerializeUserProfileProperty: Invalid object"));
        return ERROR;
    }

    upm_property_type = NAT_GET_INT(env, jni_property_obj, propertyType);
    EPGE_DBG(("SerializeUserProfileProperty: upm_property_type[%d]",
            upm_property_type));
    switch (upm_property_type)
    {
        case JNI_UPM_PROPERTY_TYPE_USER_RATING:
        {
            if (NULL == property->property_data.user_rating_info)
            {
                EPGE_ERROR_DBG(("SerializeUserProfileProperty: "
                    "Invalid user rating data"));
                return status;
            }

            status = SerializeIntPropValue(env, jUserProfilePropertyObj,
                            property->property_data.user_rating_info->rating_value);
        }
            break;

        case JNI_UPM_PROPERTY_TYPE_HOUSE_HOLD_ID:
        {
            if (NULL == property->property_data.provisioning_info_list)
            {
                EPGE_ERROR_DBG(("SerializeUserProfileProperty: "
                    "Invalid provisioning info data"));
                return status;
            }
            for (count = 0;
                count < property->property_data.provisioning_info_list->num_of_prov_info;
                count ++)
            {
                if (DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID ==
                    property->property_data.provisioning_info_list->prov_info[count].provision_info_type)
                {
                    status = SerializeStringPropValue(env, jUserProfilePropertyObj,
                        property->property_data.provisioning_info_list->prov_info[count].info.household_id);
                    break;
                }
            }
        }
            break;
        case JNI_UPM_PROPERTY_TYPE_DISK_QUOTA_INFO:
        {
            if (NULL == property->property_data.provisioning_info_list)
            {
                EPGE_ERROR_DBG(("SerializeUserProfileProperty: "
                    "Invalid provisioning info data"));
                return status;
            }
            for (count = 0;
                count < property->property_data.provisioning_info_list->num_of_prov_info;
                count ++)
            {
                if (DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA ==
                    property->property_data.provisioning_info_list->prov_info[count].provision_info_type)
                {
                    status = SerializeIntPropValue(env, jUserProfilePropertyObj,
                                                   property->property_data.provisioning_info_list->prov_info[count].info.disk_quota);
                    break;
                }
            }
        }
            break;
        case JNI_UPM_PROPERTY_TYPE_TUNER_QUOTA_INFO:
        {
            if (NULL == property->property_data.provisioning_info_list)
            {
                EPGE_ERROR_DBG(("SerializeUserProfileProperty: "
                    "Invalid provisioning info data"));
                return status;
            }
            for (count = 0;
                count < property->property_data.provisioning_info_list->num_of_prov_info;
                count ++)
            {
                if (DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA ==
                    property->property_data.provisioning_info_list->prov_info[count].provision_info_type)
                {
                    status = SerializeIntPropValue(env, jUserProfilePropertyObj,
                                                   property->property_data.provisioning_info_list->prov_info[count].info.tuner_quota);
                    break;
                }
            }
        }
            break;
        case JNI_UPM_PROPERTY_TYPE_CMDC_SERVER_INFO:
        case JNI_UPM_PROPERTY_TYPE_UPM_SERVER_INFO:
        case JNI_UPM_PROPERTY_TYPE_PPS_SERVER_INFO:
        case JNI_UPM_PROPERTY_TYPE_PRM_SERVER_INFO:
        {
            if (NULL == property->property_data.provisioning_info_list)
            {
                EPGE_ERROR_DBG(("SerializeUserProfileProperty: "
                    "Invalid provisioning info data"));
                return status;
            }
            for (count = 0;
                count < property->property_data.provisioning_info_list->num_of_prov_info;
                count ++)
            {
                if (DUPM_API_PROVISION_INFO_TYPE_SERVER ==
                    property->property_data.provisioning_info_list->prov_info[count].provision_info_type)
                {
                    status = SerializeServerInfo(env,
                        jUserProfilePropertyObj, upm_property_type,
                        &(property->property_data.provisioning_info_list->prov_info[count].info.server_info));
                    break;
                }
            }
        }
            break;

        case JNI_UPM_PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO:
        case JNI_UPM_PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO:
        case JNI_UPM_PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO:
        {
            if (NULL == property->property_data.provisioning_info_list)
            {
                EPGE_ERROR_DBG(("SerializeUserProfileProperty: "
                    "Invalid subscription status info data"));
                return status;
            }

            for (count = 0;
                count < property->property_data.provisioning_info_list->num_of_prov_info;
                count ++)
            {
                if(DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES ==
                   property->property_data.provisioning_info_list->prov_info[count].provision_info_type)
                {
                    status = SerializeSubscriptionInfo(env, jUserProfilePropertyObj,
                        upm_property_type, &(property->property_data.provisioning_info_list->prov_info[count].info.enabled_services_info));
                    break;
                }
            }
        }
            break;

        case JNI_UPM_PROPERTY_TYPE_VOD_CATALOG_ID:
        {
            if (NULL == property->property_data.provisioning_info_list)
            {
                EPGE_ERROR_DBG(("SerializeUserProfileProperty: "
                    "Invalid provisioning info data"));
                return status;
            }
            for (count = 0;
                count < property->property_data.provisioning_info_list->num_of_prov_info;
                count ++)
            {
                if (DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID ==
                    property->property_data.provisioning_info_list->prov_info[count].provision_info_type)
                {
                    status = SerializeStringPropValue(env, jUserProfilePropertyObj,
                        property->property_data.provisioning_info_list->prov_info[count].info.vod_catalogue_id);
                    break;
                }
            }
        }
            break;

        case JNI_UPM_PROPERTY_TYPE_CMDC_REGION_ID:
        {
            if (NULL == property->property_data.provisioning_info_list)
            {
                EPGE_ERROR_DBG(("SerializeUserProfileProperty: "
                    "Invalid provisioning info data"));
                return status;
            }
            for (count = 0;
                count < property->property_data.provisioning_info_list->num_of_prov_info;
                count ++)
            {
                if (DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID ==
                    property->property_data.provisioning_info_list->prov_info[count].provision_info_type)
                {
                    status = SerializeStringPropValue(env, jUserProfilePropertyObj,
                        property->property_data.provisioning_info_list->prov_info[count].info.cmdc_region_id);
                    break;
                }
            }           
        }
            break;

        default:
            break;
    }
    return status;
}

static STATUS SerializeIntPropValue(_in_ NatEnv *env,
        _in_ jobject jUserProfilePropertyObj,
        _in_ ULONG value)
{
    jobject jPropertyValueObj = 0;
    JNI_USER_PROFILE_PROPERTY_REF jni_property_obj = NULLVAL;
    NAT_INT_OBJREF jni_int_param = NULLVAL;

    jni_property_obj = (JNI_USER_PROFILE_PROPERTY_REF)NAT_GET_OBJREF(env,
                            jUserProfilePropertyObj);
    if (NULLVAL == jni_property_obj)
    {
        EPGE_ERROR_DBG(("SerializeIntPropValue: Invalid object"));
        return ERROR;
    }
    EPGE_DBG(("SerializeIntPropValue: value[%d]", value));
    jPropertyValueObj = NAT_GET_OBJECT(env,
                            jni_property_obj, propertyValue, NAT_SIG_JOBJ);
    if (0 == jPropertyValueObj)
    {
        EPGE_ERROR_DBG(("SerializeIntPropValue: Integer object not set"));
        return ERROR;
    }

    jni_int_param = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jPropertyValueObj);
    if (NULLVAL == jni_int_param)
    {
        EPGE_ERROR_DBG(("SerializeIntPropValue: Failed to get Integer object"));
        return ERROR;
    }

    /* updating the integer value */
    NAT_SET_INT(env, jni_int_param, value, value);
    return OK;
}

static STATUS SerializeStringPropValue(_in_ NatEnv *env,
        _in_ jstring jUserProfilePropertyObj,
        _in_ UBYTE *str_value)
{
    STATUS status = ERROR;
    jobject jtempString = 0;
    JNI_USER_PROFILE_PROPERTY_REF jni_property_obj = NULLVAL;

    EPGE_DBG(("SerializeStringPropValue: value[%s]", str_value));
    jtempString = JavaStringFromCByteArray(env, str_value);

    jni_property_obj = (JNI_USER_PROFILE_PROPERTY_REF)NAT_GET_OBJREF(env,
                            jUserProfilePropertyObj);
    if (NULLVAL != jni_property_obj)
    {
        NAT_SET_OBJECT(env, jni_property_obj, propertyValue,
                NAT_SIG_JSTRING, jtempString);
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("SerializeStringPropValue: Invalid object"));
    }
    return status;
}

static STATUS SerializeServerInfo(_in_ NatEnv *env,
        _in_ jobject jUserProfilePropertyObj,
        _in_ JNI_UPM_PROPERTY_TYPE upm_property_type,
        _in_ DUPM_API_SERVER_PROV_INFO *server_info)
{
    jobject jPropertyValueObj = 0;
    JNI_USER_PROFILE_PROPERTY_REF jni_property_obj = NULLVAL;
    JNI_SERVER_INFO_REF jni_server_obj = NULLVAL;
    PROV_INFO_TYPE prov_type = UNKNOWN_PROV_INFO;
    USHORT count = 0;

    jni_property_obj = (JNI_USER_PROFILE_PROPERTY_REF)NAT_GET_OBJREF(env,
                            jUserProfilePropertyObj);
    if (NULLVAL == jni_property_obj)
    {
        EPGE_ERROR_DBG(("SerializeServerInfo: Invalid object"));
        return ERROR;
    }
    jPropertyValueObj = NAT_GET_OBJECT(env,
                jni_property_obj, propertyValue, NAT_SIG_JOBJ);
    if (0 == jPropertyValueObj)
    {
        EPGE_ERROR_DBG(("SerializeServerInfo: object not set"));
        return ERROR;
    }
    jni_server_obj = (JNI_SERVER_INFO_REF)
                NAT_GET_OBJREF(env, jPropertyValueObj);
    if (NULLVAL == jni_server_obj)
    {
        EPGE_ERROR_DBG(("SerializeServerInfo: Failed to get object"));
        return ERROR;
    }

    for (count = 0; count < server_info->no_of_prov_servers; count ++)
    {
        if (((JNI_UPM_PROPERTY_TYPE_CMDC_SERVER_INFO == upm_property_type) &&
            (DUPM_API_SERVER_TYPE_CMDC == server_info->server_info[count].server_type)) ||
            ((JNI_UPM_PROPERTY_TYPE_UPM_SERVER_INFO == upm_property_type) &&
            (DUPM_API_SERVER_TYPE_UPM == server_info->server_info[count].server_type)) ||
            ((JNI_UPM_PROPERTY_TYPE_PPS_SERVER_INFO == upm_property_type) &&
            (DUPM_API_SERVER_TYPE_PPS == server_info->server_info[count].server_type)) ||
            ((JNI_UPM_PROPERTY_TYPE_PRM_SERVER_INFO == upm_property_type) &&
            (DUPM_API_SERVER_TYPE_PRM == server_info->server_info[count].server_type)))
        {
            MapDUPMServerTypeToCOREServerType(
                server_info->server_info[count].server_type, &prov_type);
            if (UNKNOWN_PROV_INFO != prov_type)
            {
                NAT_SET_INT(env, jni_server_obj, type, prov_type);
                EPGE_DBG(("SerializeServerInfo: server type[%d]", prov_type));
                break;
            }
        }
    }
    return OK;
}

static STATUS SerializeSubscriptionInfo(_in_ NatEnv *env,
        _in_ jobject jUserProfilePropertyObj,
        _in_ JNI_UPM_PROPERTY_TYPE upm_property_type,
        _in_ DUPM_API_ENABLED_SERVICES_INFO *subscription_info)
{
    jobject jPropertyValueObj = 0;
    JNI_USER_PROFILE_PROPERTY_REF jni_property_obj = NULLVAL;
    JNI_SUBSCRIPTION_INFO_REF jni_sub_obj = NULLVAL;
    USHORT count = 0;

    jni_property_obj = (JNI_USER_PROFILE_PROPERTY_REF)NAT_GET_OBJREF(env,
                            jUserProfilePropertyObj);
    if (NULLVAL == jni_property_obj)
    {
        EPGE_ERROR_DBG(("SerializeSubscriptionInfo: Invalid object"));
        return ERROR;
    }
    jPropertyValueObj = NAT_GET_OBJECT(env,
                jni_property_obj, propertyValue, NAT_SIG_JOBJ);
    if (0 == jPropertyValueObj)
    {
        EPGE_ERROR_DBG(("SerializeSubscriptionInfo: object not set"));
        return ERROR;
    }
    jni_sub_obj = (JNI_SUBSCRIPTION_INFO_REF)
                NAT_GET_OBJREF(env, jPropertyValueObj);
    if (NULLVAL == jni_sub_obj)
    {
        EPGE_ERROR_DBG(("SerializeSubscriptionInfo: Failed to get object"));
        return ERROR;
    }

    for (count = 0; count < subscription_info->num_of_enabled_services; count ++)
    {
        if(((JNI_UPM_PROPERTY_TYPE_NPVR_SUBSCRIPTION_INFO == upm_property_type) &&
            (DUPM_API_SUBSCRIPTION_TYPE_CDVR == subscription_info->enabled_services[count].subscription_type)) ||
           ((JNI_UPM_PROPERTY_TYPE_TBR_SUBSCRIPTION_INFO == upm_property_type) &&
            (DUPM_API_SUBSCRIPTION_TYPE_TBR == subscription_info->enabled_services[count].subscription_type)) ||
           ((JNI_UPM_PROPERTY_TYPE_RESTART_SUBSCRIPTION_INFO == upm_property_type) &&
            (DUPM_API_SUBSCRIPTION_TYPE_RESTART == subscription_info->enabled_services[count].subscription_type)))
        {
            NAT_SET_INT(env, jni_sub_obj, status,
                subscription_info->enabled_services[count].subscription_status);
            EPGE_DBG(("SerializeSubscriptionInfo: subscription status[%d]",
                subscription_info->enabled_services[count].subscription_status));
            break;
        }
    }
    return OK;
}

/* Functions related to Request cache */
static STATUS AddUserProfileListEntry(_in_ NatEnv *env,
        _in_ DUPM_API_HANDLE request_handle,
        _in_ jobject jUserProfileRequestObj)
{
    STATUS status = ERROR;
    jobject jHandlerObj = 0;
    jlong data = {0};
    NAT_CLASSREF clsp = NULLVAL;
    USER_PROFILE_LIST_ENTRY *list_entry = NULL;
    JNI_USER_PROFILE_REQUEST_REF jni_request_obj = NULLVAL;
    i16 firstMethodIndx = 0;

    EPGE_DBG(("AddUserProfileListEntry: handle[%d]", request_handle));

    jni_request_obj = (JNI_USER_PROFILE_REQUEST_REF)
                            NAT_GET_OBJREF(env, jUserProfileRequestObj);

    if (NULLVAL == jni_request_obj)
    {
        EPGE_ERROR_DBG(("AddUserProfileListEntry: Invalid request object"));
        return status;
    }

    /* Check whether there is an entry for this request object in
       the list or not. */
    list_entry = GetUserProfileListEntry(request_handle);
    if (NULL == list_entry)
    {
        EPGE_DBG(("AddUserProfileListEntry: NEW ENTRY"));

        /* Entry not found, hence add a new entry in the list. */
        list_entry = APIMalloc(sizeof(USER_PROFILE_LIST_ENTRY));
        if (NULL != list_entry)
        {
            memset(list_entry, 0x00, sizeof(USER_PROFILE_LIST_ENTRY));
            list_entry->request_handle = request_handle;

            /* Update the request handle */
            NAT_SET_LONG_VAL(data, 0, request_handle);
            NAT_SET_LONG(env, jni_request_obj, requestHandle, data);

            list_entry->request_info = (USER_PROFILE_REQUEST_INFO *)APIMalloc(
                    sizeof(USER_PROFILE_REQUEST_INFO));
            list_entry->request_info->jRequestObj = jUserProfileRequestObj;

            jHandlerObj = NAT_GET_OBJECT(env, jni_request_obj, handler,
                               NAT_SIG_JOBJ_UPM_HANDLER);

            clsp = NAT_GET_OBJCLASSREF(env, jHandlerObj);
            if (NULLVAL != clsp)
            {
#ifndef FEATURE_STANDARD_JNI
                firstMethodIndx = clsp->first_method_index;
#endif
                list_entry->request_info->notify_meth = NAT_GET_METHOD(
                        env, clsp, firstMethodIndx, "requestStatus",
                            "(Lcom/nds/epg/user/upm/UserProfileRequest)V");

                SET_PERSISTENT_FLAG(env, jHandlerObj);
                list_entry->request_info->cb_env = env;

                if (NULL == f_upm_list_head)
                {
                    EPGE_DBG(("AddUserProfileListEntry: 1st Entry in List."
                        " Registering Listener with AppEngine."));
                    list_entry->next = NULL;

                    /* Register the listener only once with appengine */
                    ENGAPIUPMRegisterResponseListener(
                            NotifyJava_UserProfileRequestStatus);
                }
                else
                {
                    list_entry->next = f_upm_list_head;
                }
                f_upm_list_head = list_entry;
                status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("AddUserProfileListEntry: "
                        "Failed to Add the callback"));
                APIFree(list_entry);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("AddUserProfileListEntry: Failed to allocate"));
        }
    }
    EPGE_DBG(("AddUserProfileListEntry: status[%d]", status));
    return status;
}

static STATUS RemoveUserProfileListEntry(_in_ DUPM_API_HANDLE request_handle)
{
    STATUS status = ERROR;
    USER_PROFILE_LIST_ENTRY *list_entry = f_upm_list_head;
    USER_PROFILE_LIST_ENTRY *prev_list_entry = NULL;
    JNI_USER_PROFILE_REQUEST_REF jni_request_obj = NULLVAL;

    EPGE_DBG(("RemoveUserProfileListEntry: request_handle[%d]", request_handle));

    /* Remove this listener from the linked list */
    while (NULL != list_entry)
    {
        if (list_entry->request_handle == request_handle)
        {
            EPGE_DBG(("RemoveUserProfileListEntry: Item Present"));
            if (list_entry == f_upm_list_head)
            {
                /* reset the head of the linked-list */
                f_upm_list_head = list_entry->next;
            }
            else if (NULL != prev_list_entry)
            {
                /* re-link the list around the node being removed */
                prev_list_entry->next = list_entry->next;
            }

            if (NULL != list_entry->request_info)
            {
                jni_request_obj = (JNI_USER_PROFILE_REQUEST_REF)NAT_GET_OBJREF(
                        list_entry->request_info->cb_env,
                        list_entry->request_info->jRequestObj);
                if (NULLVAL != jni_request_obj)
                {
                    CLEAR_PERSISTENT_FLAG(list_entry->request_info->cb_env,
                        NAT_GET_OBJECT(list_entry->request_info->cb_env,
                            jni_request_obj, handler, NAT_SIG_JOBJ_UPM_HANDLER));
                }

                APIFree(list_entry->request_info);
                list_entry->request_info = NULL;
            }

            /* Remove the response entry */
            if (NULL != list_entry->response_info)
            {
                if (NULL != list_entry->response_info->property_response)
                {
                    EPGE_DBG(("RemoveResponseListEntry: Remove response entry"));
                    ENGAPIUPMFreePropertyInfo(
                            list_entry->response_info->property_response,
                            list_entry->response_info->num_property);
                    list_entry->response_info->property_response = NULL;
                }
                APIFree(list_entry->response_info);
                list_entry->response_info = NULL;
            }

            APIFree(list_entry);
            list_entry = NULL;
            status = OK;
            break;  /* from while */
        }
        prev_list_entry = list_entry;
        list_entry = list_entry->next;
    }
    if (f_upm_list_head == NULL)
    {
        EPGE_DBG(("RemoveUserProfileListEntry: Deregister the UPM"
            " listener with AppEngine as handlers_head is NULL."));
        /* Deregister the handler from appengine */
        ENGAPIUPMRegisterResponseListener(NULL);
    }
    return status;
}

static USER_PROFILE_LIST_ENTRY* GetUserProfileListEntry(
        _in_ DUPM_API_HANDLE request_handle)
{
    USER_PROFILE_LIST_ENTRY *list_entry = f_upm_list_head;

    /* Find the linked list entry that relates to this request handle */
    while (NULL != list_entry)
    {
        if (list_entry->request_handle == request_handle)
        {
            break;
        }
        list_entry = list_entry->next;
    }

    return list_entry;
}

static void RemoveUserProfileList(void)
{
    USER_PROFILE_LIST_ENTRY *list_entry = f_upm_list_head;
    JNI_USER_PROFILE_REQUEST_REF jni_request_obj = NULLVAL;

    EPGE_DBG(("RemoveUserProfileList"));
    while (NULL != list_entry)
    {
        /* reset the head of the linked-list */
        f_upm_list_head = list_entry->next;

        if (NULL != list_entry->request_info)
        {
            jni_request_obj = (JNI_USER_PROFILE_REQUEST_REF)NAT_GET_OBJREF(
                    list_entry->request_info->cb_env,
                    list_entry->request_info->jRequestObj);
            if (NULLVAL != jni_request_obj)
            {
                CLEAR_PERSISTENT_FLAG(list_entry->request_info->cb_env,
                    NAT_GET_OBJECT(list_entry->request_info->cb_env,
                        jni_request_obj, handler, NAT_SIG_JOBJ_UPM_HANDLER));
            }
            APIFree(list_entry->request_info);
            list_entry->request_info = NULL;
        }

        /* Remove the response entry */
        if (NULL != list_entry->response_info)
        {
            if (NULL != list_entry->response_info->property_response)
            {
                EPGE_DBG(("RemoveUserProfileList: Removing response entry"));
                ENGAPIUPMFreePropertyInfo(
                        list_entry->response_info->property_response,
                        list_entry->response_info->num_property);
                list_entry->response_info->property_response = NULL;
            }
            APIFree(list_entry->response_info);
            list_entry->response_info = NULL;
        }

        APIFree(list_entry);
        list_entry = f_upm_list_head;
    }
}

static STATUS UpdateUserProfileResponseInfo(_in_ DUPM_API_HANDLE request_handle,
        _in_ DUPM_API_STATUS dupm_status,
        _in_ DUPM_API_PROPERTY_REQUEST *request_info)
{
    USER_PROFILE_LIST_ENTRY *list_entry = NULL;
    DUPM_API_RESPONSE_EVENT *response_event = NULL;

    EPGE_DBG(("UpdateUserProfileResponseInfo: request_handle[%d]",
                request_handle));
    list_entry = GetUserProfileListEntry(request_handle);
    if (NULL == list_entry)
    {
        EPGE_ERROR_DBG(("UpdateUserProfileResponseInfo: "
                    "GetUserProfileListEntry: Failed"));
        return ERROR;
    }

    response_event = (DUPM_API_RESPONSE_EVENT *)APIMalloc(
                                    sizeof(DUPM_API_RESPONSE_EVENT));
    if (NULL == response_event)
    {
        return ERROR;
    }
    response_event->status = dupm_status;
    response_event->request_handle = request_handle;
    response_event->num_property = request_info->num_of_property;
    response_event->operation_type = request_info->operation_type;
    response_event->property_response = request_info->property_info;

    list_entry->response_info = response_event;

    return OK;
}

static STATUS GetUserProfileResponseInfo(_in_ DUPM_API_HANDLE request_handle,
        _out_ DUPM_API_RESPONSE_EVENT *response_event)
{
    STATUS status = ERROR;
    USER_PROFILE_LIST_ENTRY *list_entry = f_upm_list_head;

    EPGE_DBG(("GetUserProfileResponseInfo: request_handle[%d]", request_handle));
    while (NULL != list_entry)
    {
        if (list_entry->request_handle == request_handle)
        {
            EPGE_DBG(("GetUserProfileResponseInfo: Item present"));
            *response_event = *list_entry->response_info;
            status = OK;
            break;
        }
        list_entry = list_entry->next;
    }
    return status;
}

static void ResetPropertyChangeInfo(void)
{
    CLEAR_PERSISTENT_FLAG(f_property_change_info.cb_env,
        f_property_change_info.jHandlerObj);
    f_property_change_info.jHandlerObj = 0;
    f_property_change_info.notify_meth = NULLVAL;
    if (NULL != f_property_change_info.property)
    {
        ENGAPIUPMFreePropertyInfo(f_property_change_info.property,
            UPM_SINGLE_PROPERTY);
        f_property_change_info.property = NULL;
    }
    ENGAPIUPMRegisterPropertyChangeHandler(NULL);
}

/*
 * Function used to do internal error mapping from DUPM error status to
 * UPM status which will be used in java part
 */
static void MapDUPMStatusToJNIUPMStatus(_in_ DUPM_API_STATUS dupm_status,
        _out_ JNI_UPM_STATUS *jni_upm_status)
{
    switch (dupm_status)
    {
        case DUPM_API_STATUS_OK:
        case DUPM_API_STATUS_AWAITING_RESPONSE:
        case DUPM_API_STATUS_PARTIAL:
        {
            *jni_upm_status = JNI_UPM_STATUS_SYNCH;
        }
            break;

        case DUPM_API_STATUS_ASYNCH:
        {
            *jni_upm_status = JNI_UPM_STATUS_ASYNCH;
        }
            break;

        case DUPM_API_STATUS_NETWORK_NOT_CONNECTED:
        {
            *jni_upm_status = JNI_UPM_STATUS_NETWORK_NOT_CONNECTED;
        }
            break;

        case DUPM_API_STATUS_INVALID_PARAMETER:
        {
            *jni_upm_status = JNI_UPM_STATUS_INVALID_PARAMETER;
        }
            break;

        case DUPM_API_STATUS_NOT_OK:
        case DUPM_API_STATUS_FEATURE_NOT_SUPPORTED:
        case DUPM_API_STATUS_INVALID_HANDLE:
        case DUPM_API_STATUS_RESOURCE_CREATION_FAILED:
        case DUPM_API_STATUS_UNINTIALIZED:
        case DUPM_API_STATUS_ALREADY_INTIALIZED:
        {
            *jni_upm_status = JNI_UPM_STATUS_NOT_OK;
        }
            break;

        case DUPM_API_STATUS_SAC_FAILURE:
        {
            *jni_upm_status = JNI_UPM_STATUS_SAC_FAILURE;
            break;
        }

        default:
            break;
    }
}

/*
 * Function used to do internal error mapping from DUPM error status to
 * UPM response status which will be applicable for overall response status.
 */
static void MapResponseStatus(_in_ DUPM_API_STATUS dupm_status,
        _out_ JNI_UPM_RESPONSE_STATUS *upm_response_status)
{
    switch (dupm_status)
    {
        case DUPM_API_STATUS_OK:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_OK;
        }
            break;

        case DUPM_API_STATUS_AWAITING_RESPONSE:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_AWAITING_RESPONSE;
        }
            break;

        case DUPM_API_STATUS_PARTIAL:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_PARTIAL;
        }
            break;

        case DUPM_API_STATUS_NOT_OK:
        default:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_FAILURE;
        }
            break;
    }
}

/*
 * Function used to do internal error mapping from DUPM property status to
 * UPM response status which will be applicable for each/specific property.
 */
static void MapPropertyStatus(_in_ DUPM_API_PROPERTY_STATUS prop_status,
        _out_ JNI_UPM_RESPONSE_STATUS *upm_response_status)
{
    switch (prop_status)
    {
        case DUPM_API_PROPERTY_STATUS_AWAITING_RESPONSE:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_AWAITING_RESPONSE;
        }
            break;

        case DUPM_API_PROPERTY_STATUS_ERROR_UNAUTHORIZED:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_UNAUTHORIZED;
        }
            break;

       case DUPM_API_PROPERTY_STATUS_ERROR_BAD_REQUEST:
       {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_BAD_REQUEST;
       }
           break;

        case DUPM_API_PROPERTY_STATUS_ERROR_FORBIDDEN:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_FORBIDDEN;
        }
            break;

        case DUPM_API_PROPERTY_STATUS_ERROR_INTERNAL_SERVER_ERROR:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_INTERNAL_SERVER_ERROR;
        }
            break;

        case DUPM_API_PROPERTY_STATUS_ERROR_SERVICE_UNAVAILABLE:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_SERVICE_UNAVAILABLE;
        }
            break;

        case DUPM_API_PROPERTY_STATUS_ERROR_NOT_FOUND:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_NOT_FOUND;
        }
            break;
        case DUPM_API_PROPERTY_STATUS_ERROR_COULDNT_RESOLVE_HOST:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_COULDNT_RESOLVE_HOST;
        }
            break;
        case DUPM_API_PROPERTY_STATUS_ERROR_COULDNT_CONNECT:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_COULDNT_CONNECT;
        }
            break;
        case DUPM_API_PROPERTY_STATUS_ERROR_REQUEST_TIMED_OUT:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_REQUEST_TIMED_OUT;
        }
            break;
        case DUPM_API_PROPERTY_STATUS_ERROR_SSL_COULDNT_CONNECT:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_SSL_COULDNT_CONNECT;
        }
            break;
        case DUPM_API_PROPERTY_STATUS_ERROR_SSL_CERTIFICATE_ISSUE:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_ERROR_SSL_CERTIFICATE_ISSUE;
        }
            break;
        case DUPM_API_PROPERTY_STATUS_OK:
        default:
        {
            *upm_response_status = JNI_UPM_RESPONSE_STATUS_OK;
        }
            break;
    }
}

/*
 * Function used to do internal error mapping from DUPM server type to
 * Provision info type
 */
static void MapDUPMServerTypeToCOREServerType(
    _in_ DUPM_API_SERVER_TYPE server_type, _out_ PROV_INFO_TYPE *prov_type)
{
    switch (server_type)
    {
        case DUPM_API_SERVER_TYPE_CMDC:
        {
            *prov_type = CMDC_SERVER_INFO;
        }
            break;
        case DUPM_API_SERVER_TYPE_UPM:
        {
            *prov_type = UPM_SERVER_INFO;
        }
            break;
        case DUPM_API_SERVER_TYPE_PPS:
        {
            *prov_type = PPS_SERVER_INFO;
        }
            break;
        case DUPM_API_SERVER_TYPE_PRM:
        {
            *prov_type = PRM_SERVER_INFO;
        }
            break;
        default:
        {
            *prov_type = UNKNOWN_PROV_INFO;
        }
            break;
    }
}

static void GetUPMPropertyInfo(_in_ DUPM_API_PROPERTY_INFO *property_info,
        _out_ ULONG *property_mask, _out_ USHORT *num_property)
{
    if (DUPM_API_PROPERTY_PROVISIONING_INFO == property_info->type)
    {
        GetProvisionInfoDetails(property_info, property_mask, num_property);
    }
}

static void GetProvisionInfoDetails(
        _in_ DUPM_API_PROPERTY_INFO *property_info, _out_ ULONG *property_mask,
        _out_ USHORT *num_property)
{
    USHORT loop = 0;
    USHORT inner_loop = 0;
    DUPM_API_PROVISION_INFO_LIST *prov_list = property_info->property_data.provisioning_info_list;
    ULONG max_mask = JNI_UPM_PROPERTY_TYPE_MASK_MAX;

    if (property_info->prop_status == DUPM_API_PROPERTY_STATUS_OK)
    {
        for (loop = 0; loop < prov_list->num_of_prov_info; loop ++)
        {
            if (DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID ==
                prov_list->prov_info[loop].provision_info_type)
            {
                *property_mask |= JNI_UPM_PROPERTY_TYPE_MASK_HOUSE_HOLD_ID;
                (*num_property) ++;
            }
            else if (DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID ==
                prov_list->prov_info[loop].provision_info_type)
            {
                *property_mask |= JNI_UPM_PROPERTY_TYPE_MASK_VOD_CATALOG_ID;
                (*num_property) ++;
            }
            else if (DUPM_API_PROVISION_INFO_TYPE_SERVER ==
                prov_list->prov_info[loop].provision_info_type)
            {
                for (inner_loop = 0;
                    inner_loop < prov_list->prov_info[loop].info.server_info.no_of_prov_servers;
                    inner_loop ++)
                {
                    switch (prov_list->prov_info[loop].info.server_info.server_info[inner_loop].server_type)
                    {
                        case DUPM_API_SERVER_TYPE_CMDC:
                        {
                            *property_mask |= JNI_UPM_PROPERTY_TYPE_MASK_CMDC_SERVER_INFO;
                            (*num_property) ++;
                        }
                            break;
                        case DUPM_API_SERVER_TYPE_UPM:
                        {
                            *property_mask |= JNI_UPM_PROPERTY_TYPE_MASK_UPM_SERVER_INFO;
                            (*num_property) ++;
                        }
                            break;
                        case DUPM_API_SERVER_TYPE_PPS:
                        {
                            *property_mask |= JNI_UPM_PROPERTY_TYPE_MASK_PPS_SERVER_INFO;
                            (*num_property) ++;
                        }
                            break;
                        case DUPM_API_SERVER_TYPE_PRM:
                        {
                            *property_mask |= JNI_UPM_PROPERTY_TYPE_MASK_PRM_SERVER_INFO;
                            (*num_property) ++;
                        }
                            break;
                        default:
                            break;
                    }
                }
            }
            else if(DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES == prov_list->prov_info[loop].provision_info_type)
            {
                for (inner_loop = 0;
                    inner_loop < prov_list->prov_info[loop].info.enabled_services_info.num_of_enabled_services;
                    inner_loop ++)
                {
                    switch (prov_list->prov_info[loop].info.enabled_services_info.enabled_services[inner_loop].subscription_type)
                    {
                        case DUPM_API_SUBSCRIPTION_TYPE_CDVR:
                        {
                            *property_mask |= JNI_UPM_PROPERTY_TYPE_MASK_NPVR_SUBSCRIPTION_INFO;
                            (*num_property) ++;
                        }
                            break;
                        case DUPM_API_SUBSCRIPTION_TYPE_TBR:
                        {
                            *property_mask |= JNI_UPM_PROPERTY_TYPE_MASK_TBR_SUBSCRIPTION_INFO;
                            (*num_property) ++;
                        }
                            break;
                        case DUPM_API_SUBSCRIPTION_TYPE_RESTART:
                        {
                            *property_mask |= JNI_UPM_PROPERTY_TYPE_MASK_RESTART_SUBSCRIPTION_INFO;
                            (*num_property) ++;
                        }
                            break;
                        default:
                            break;
                    }
                }
            }
        }
    }
    else
    {
        /* Provisioning property status is not valid, invalidate the complete provisioning info list */
        for(;max_mask; max_mask >>= 1)
        {
            (*property_mask) <<= 1;
            (*property_mask)++;
            (*num_property)++;
        }
    }
}

