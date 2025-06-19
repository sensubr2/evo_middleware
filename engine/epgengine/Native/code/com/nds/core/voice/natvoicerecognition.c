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
 *  Task/Module Name    :  Engine interface for voice recognition Module
 *  File Name           :  natvoicerecognition.c
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
/* System common headers */

#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* Middleware specific headers */
#include "apitype.h"
#include "api_voice_recog.h"
#include "api_cmm.h"
#include "apiinit.h"
#ifdef FEATURE_VOICE_COMMAND
#include "vcpwsc_api.h"
#endif /* FEATURE_VOICE_COMMAND */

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
#include "natvoicerecognition.h"

/* AppEngine specific headers */
#ifdef FEATURE_VOICE_COMMAND
#include "voicecommand.h"
#endif /* FEATURE_VOICE_COMMAND */
#include "voicerecognition.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_VOICERECOGNITION_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* VoiceToTextProvider linked list */
typedef struct _VTT_PROVIDER_LIST_ENTRY
{
    ULONG session_handle;
    jobject vttObj; /*VoiceToTextProvider object */
    jobject vrResponseHandler; /* VRResponseHandler */
    NAT_METHOD notify_status_methp;
    NatEnv *cb_env;
    struct _VTT_PROVIDER_LIST_ENTRY *next;
} VTT_PROVIDER_LIST_ENTRY;


/*************************** Static Variables. ********************************/

/* This list will manage all the VR sessions. */
static VTT_PROVIDER_LIST_ENTRY *f_vtt_handlers_head = NULL;


/****************************** Static Functions ******************************/

/* Call back function to get voice recognition response */
static STATUS NotifyJava_VoiceRecognitionResponse(_in_ VOICE_RESPONSE_PAYLOAD *payload);

static STATUS SetResultNotificationCallback(_in_ NatEnv *env, _in_ jobject jVoiceToTextObj);

static STATUS PopulateJavaResultObjectArray(_in_ NatEnv *env, _in_ USHORT sentence_size,
            _in_ VR_RESPONSE_INFO *response_info, _in_out_ jobjectArray jResultItemObjArray);

static STATUS DeSerializeVRRequestInfo(_in_ NatEnv *env, _in_ jobject jVRRequestInfo,
    _in_out_ VR_REQUEST_INFO *voice_request_data);

static STATUS DeSerilizeAppInfo(_in_ NatEnv *env, _in_ jobject jAppInfo, _out_ VOICE_DATA_APP_INFO *app_info);

static void RemoveVRResponseHandlerEntry(_in_ ULONG session_id,
                    VTT_PROVIDER_LIST_ENTRY **handlers_head);

static VTT_PROVIDER_LIST_ENTRY* GetVRResponseHandlerEntry(_in_ ULONG session_handle,
    VTT_PROVIDER_LIST_ENTRY *handlers_head);

void FreeRequestResource(_in_ VR_REQUEST_INFO *vr_request_info);

static void RemoveNotificationHandlerList(void);

/*******************************************************************************/

void com_nds_core_voice_shutdown(void)
{
    RemoveNotificationHandlerList();
    ENGAPIVRRegisterResponseHandler(NULL);

    f_vtt_handlers_head = NULL;
}

NATEXPORT jint NATCALL NATVOICERECOGNITION_natStart(_in_ NatEnv *env,
    _in_out_ jobject jVoiceToTextObj)
{
    STATUS ret_status = ERROR;
    ULONG session_handle = 0;
    VR_REQUEST_INFO vr_request_info = {0};
    JNI_VOICE_TO_TEXT_PROVIDER_REF jni_vtt_provider = NULLVAL;

    if ((env != NULL) && (jVoiceToTextObj != 0))
    {
        memset(&vr_request_info, 0, sizeof(VR_REQUEST_INFO));
        jni_vtt_provider = (JNI_VOICE_TO_TEXT_PROVIDER_REF)NAT_GET_OBJREF(env, jVoiceToTextObj);

        if (jni_vtt_provider != NULLVAL)
        {
            ret_status = DeSerializeVRRequestInfo(env,
                NAT_GET_OBJECT(env, jni_vtt_provider, VRRequestInfo,
                    "Lcom/nds/core/voice/VoiceRecognitionRequestInfo;"),
                    &vr_request_info);
        }

        if (OK == ret_status)
        {
            ret_status = ENGAPIVRStartVoiceRecognition(&vr_request_info, &session_handle);
            EPGE_DBG(("NATVOICERECOGNITION_natStart: ENGAPIStartVoiceRecognition() returns status [%d] session_handle: [%x]",
                ret_status, session_handle));
            /* Update the session handle in JAVA object. */
            if (ret_status == OK)
            {
                NAT_SET_LONG_FROM_CINT(env, jni_vtt_provider, sessionHandle, session_handle);
                ret_status = SetResultNotificationCallback(env, jVoiceToTextObj);
                if (OK != ret_status)
                {
                    EPGE_ERROR_DBG(("NATVOICERECOGNITION_natStart: SetResultNotificationCallback FAILED."));
                    /* Destroy handle if unable to add it in the list. */
                    ENGAPIVRCancelVoiceRecognition(session_handle);

                    session_handle = 0;
                    /* Refresh object referance */
                    jni_vtt_provider =
                        (JNI_VOICE_TO_TEXT_PROVIDER_REF)NAT_GET_OBJREF(env, jVoiceToTextObj);
                    if (jni_vtt_provider != NULLVAL)
                    {
                        NAT_SET_LONG_FROM_CINT(env, jni_vtt_provider, sessionHandle, session_handle);
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("NATVOICERECOGNITION_natStart: error while deserializing."));
        }
         /* Free the memory allocated in DeSerialize function */
        FreeRequestResource(&vr_request_info);
    }

    return (jint)ret_status;
}

NATEXPORT jintArray NATCALL NATVOICERECOGNITION_natGetWordCount(_in_ NatEnv *env,
        _in_out_ jobject jTranscriptionListObj, _in_ jlong jSessionHandle)
{
    jintArray ret = 0;
    USHORT sentence_count = 0;
    ULONG request_id = (ULONG)NAT_GET_LONG_LO(jSessionHandle);

    if ((env != NULL) && (jTranscriptionListObj != 0))
    {
        sentence_count = ENGAPIVRGetSentenceCount(request_id);
        if (sentence_count > 0)
        {
            USHORT word_count[sentence_count];
            ENGAPIVRGetWordCount(request_id, sentence_count, word_count);

            ret = JavaIntArrayFromCShortArray(env, word_count, sentence_count);
        }
    }

    return ret;
}

NATEXPORT jint NATCALL NATVOICERECOGNITION_natFillTranscriptionData
         (_in_ NatEnv *env, _in_out_ jclass thisClass, _in_ jlong jSessionHandle,
                 _in_ jint jSize, _in_out_ jobjectArray jResultItemObjArray)
{
    STATUS status = ERROR;
    VR_RESPONSE_INFO *response_info = NULL;

    if ((env != NULL) && (thisClass != 0) && (0 != jResultItemObjArray))
    {
        if (jSize > 0)
        {
            status = ENGAPIVRGetTranscriptionData((ULONG)NAT_GET_LONG_LO(jSessionHandle), &response_info);

            if (status == OK)
            {
                status = PopulateJavaResultObjectArray(env, (USHORT)jSize,
                                        response_info, jResultItemObjArray);
            }
        }
    }

    return (jint)status;
}

NATEXPORT jint NATCALL NATVOICERECOGNITION_natStop(_in_ NatEnv *env, _in_out_ jobject jVoiceToTextObj)
{
    STATUS ret_status = ERROR;
    JNI_VOICE_TO_TEXT_PROVIDER_REF jni_vtt_provider = NULLVAL;

    if ((env != NULL) && (jVoiceToTextObj != 0))
    {
        jni_vtt_provider = (JNI_VOICE_TO_TEXT_PROVIDER_REF)NAT_GET_OBJREF(env, jVoiceToTextObj);

        if (jni_vtt_provider != NULLVAL)
        {
            ret_status = ENGAPIVRStopVoiceRecognition(NAT_GET_CINT_FROM_LONG(env, jni_vtt_provider, sessionHandle));
            EPGE_DBG(("NATVOICERECOGNITION_natStop: ENGAPIVRStopVoiceRecognition() returns status [%d]",
                ret_status));
        }
    }

    return (jint)ret_status;
}

NATEXPORT jint NATCALL NATVOICERECOGNITION_natCancel(_in_ NatEnv * env, _in_out_ jobject jVoiceToTextObj)
{
    STATUS ret_status = ERROR;
    JNI_VOICE_TO_TEXT_PROVIDER_REF jni_vtt_provider = NULLVAL;

    if ((env != NULL) && (jVoiceToTextObj != 0))
    {
        jni_vtt_provider = (JNI_VOICE_TO_TEXT_PROVIDER_REF)NAT_GET_OBJREF(env, jVoiceToTextObj);

        if (jni_vtt_provider != NULLVAL)
        {
            ret_status = ENGAPIVRCancelVoiceRecognition(NAT_GET_CINT_FROM_LONG(env, jni_vtt_provider, sessionHandle));
            RemoveVRResponseHandlerEntry(NAT_GET_CINT_FROM_LONG(env, jni_vtt_provider, sessionHandle), &f_vtt_handlers_head);
            EPGE_DBG(("NATVOICERECOGNITION_natStop: ENGAPIVRCancelVoiceRecognition() returns status [%d]",
                ret_status));
        }
    }

    return (jint)ret_status;
}

NATEXPORT jboolean NATCALL NATVOICERECOGNITION_natGetFinalResponseFlag(
            _in_ NatEnv * env, _in_out_ jobject jVoiceToTextObj)
{
    JNI_VOICE_TO_TEXT_PROVIDER_REF jni_vtt_provider = NULLVAL;
    BOOLEAN final_flag = FALSE;

    if ((env != NULL) && (jVoiceToTextObj != 0))
    {
        jni_vtt_provider = (JNI_VOICE_TO_TEXT_PROVIDER_REF)NAT_GET_OBJREF(env, jVoiceToTextObj);

        if (jni_vtt_provider != NULLVAL)
        {
            ENGAPIVRGetFinalResponseFlag(NAT_GET_CINT_FROM_LONG(env, jni_vtt_provider, sessionHandle), &final_flag);
        }
    }
    EPGE_DBG(("NATVOICERECOGNITION_natGetFinalResponseFlag: returns final_flag [%d]",
                final_flag));
    return (jboolean)final_flag;
}

NATEXPORT jstring NATCALL NATVOICERECOGNITION_natGetLanguage(
    _in_ NatEnv * env, _in_out_ jobject jVoiceToTextObj)
{
    STATUS status = ERROR;
    UBYTE response_lang[sizeof(ISO639) + 1] = {0};
    jstring jLang = 0;
    JNI_VOICE_TO_TEXT_PROVIDER_REF jni_vtt_provider = NULLVAL;

    if ((env != NULL) && (jVoiceToTextObj != 0))
    {
        jni_vtt_provider = (JNI_VOICE_TO_TEXT_PROVIDER_REF)NAT_GET_OBJREF(env, jVoiceToTextObj);
        status = ENGAPIVRGetResponseLanguage(
            NAT_GET_CINT_FROM_LONG(env, jni_vtt_provider, sessionHandle), response_lang);
        response_lang[sizeof(ISO639)] = '\0';
        if (status == OK)
        {
            jLang = JavaStringFromUTF8ByteArray(env, response_lang);
        }
    }

    return jLang;
}

void FreeRequestResource(_in_ VR_REQUEST_INFO *vr_request_info)
{
    if (vr_request_info->client_id)
    {
        APIFree(vr_request_info->client_id);
        vr_request_info->client_id = NULL;
    }

    if (vr_request_info->app_name)
    {
        APIFree(vr_request_info->app_name);
        vr_request_info->app_name = NULL;
    }

    if (vr_request_info->app_version)
    {
        APIFree(vr_request_info->app_version);
        vr_request_info->app_version = NULL;
    }

    if (vr_request_info->app_info.app_id)
    {
        APIFree(vr_request_info->app_info.app_id);
        vr_request_info->app_info.app_id = NULL;
    }

    if (vr_request_info->app_info.app_key)
    {
        APIFree(vr_request_info->app_info.app_key);
        vr_request_info->app_info.app_key = NULL;
    }
}

static STATUS PopulateJavaResultObjectArray(_in_ NatEnv *env, _in_ USHORT sentence_size,
            _in_ VR_RESPONSE_INFO *response_info, _in_out_ jobjectArray jResultItemObjArray)
{
    STATUS status = ERROR;
    USHORT count = 0;
    jobject jResultItem = 0;
    jstring jSentence = 0;
    JNI_RESULT_ITEM_REF jni_result = NULLVAL;

    if (0 != jResultItemObjArray)
    {
        for ( ;count < sentence_size; count++)
        {
            jResultItem = NAT_GET_OBJECTARRAY_ELEMENT(env, jResultItemObjArray, count);
            jni_result = (JNI_RESULT_ITEM_REF)NAT_GET_OBJREF(env, jResultItem);
            if (jni_result != NULLVAL)
            {
                jSentence = JavaStringFromUTF8ByteArray(env, response_info->st_responses.transcriptions[count].transcription);
                NAT_SET_INT(env, jni_result, confidenceScore, response_info->st_responses.confidences[count].confidence);
                NAT_SET_OBJECT(env, jni_result, transcription, NAT_SIG_JSTRING, jSentence);

                jSentence = JavaStringFromCByteArray(env, response_info->session_id);
                NAT_SET_OBJECT(env, jni_result, sessionId, NAT_SIG_JSTRING, jSentence);

                status = OK;
            }
        }
    }

    EPGE_DBG(("PopulateJavaResultObjectArray: status = %d",status));
    return status;
}

static STATUS DeSerializeVRRequestInfo(_in_ NatEnv *env, _in_ jobject jVRRequestInfo,
    _in_out_ VR_REQUEST_INFO *voice_request_data)
{
    STATUS status = OK;
    jlong jParamMask = {0};
    jstring jTempString = 0;
    jobject jAppInfo = 0;
    JNI_VR_REQUEST_INFO_REF jni_vr_request_info = NULLVAL;
    ULONG string_len = 0;

    if ((env != NULL) && (jVRRequestInfo !=0))
    {
        jni_vr_request_info = (JNI_VR_REQUEST_INFO_REF) NAT_GET_OBJREF(env,jVRRequestInfo);

        if (NULLVAL != jni_vr_request_info)
        {
            jParamMask = NAT_GET_LONG(env, jni_vr_request_info, paramMask);
            voice_request_data->param_mask_lo = NAT_GET_LONG_LO(jParamMask);
            voice_request_data->param_mask_hi = NAT_GET_LONG_HI(jParamMask);
            voice_request_data->input_device = NAT_GET_INT(env,jni_vr_request_info,inputDevice);
            voice_request_data->catalog_id = NAT_GET_INT(env,jni_vr_request_info,vodCatalogId);
            voice_request_data->action_type = NAT_GET_INT(env,jni_vr_request_info,voiceCommandFlag);

            jTempString = NAT_GET_OBJECT(env, jni_vr_request_info, langCode,NAT_SIG_JSTRING);
            if (0 != jTempString)
            {
                JavaStringToCDataArray(env, jTempString, voice_request_data->dictation_lang.lang, LANG_CODE_STR_LEN);
                jTempString = 0;
            }

            jTempString = NAT_GET_OBJECT(env, jni_vr_request_info, clientId, NAT_SIG_JSTRING);

            if (0 != jTempString)
            {
                string_len = NAT_GET_STRING_LEN(env, jTempString);
                voice_request_data->client_id = (UBYTE *)APIMalloc(string_len + 1);
                if (NULL != voice_request_data->client_id)
                {
                    JavaStringToCDataArray(env, jTempString, voice_request_data->client_id, string_len);
                }
                jTempString = 0;
            }

            jTempString = NAT_GET_OBJECT(env, jni_vr_request_info, appName, NAT_SIG_JSTRING);

            if (0 != jTempString)
            {
                string_len = NAT_GET_STRING_LEN(env, jTempString);
                voice_request_data->app_name = (UBYTE *)APIMalloc(string_len + 1);
                if (NULL != voice_request_data->app_name)
                {
                    JavaStringToCDataArray(env, jTempString, voice_request_data->app_name, string_len);
                }
                jTempString = 0;
            }

            jTempString = NAT_GET_OBJECT(env, jni_vr_request_info, appVersion, NAT_SIG_JSTRING);

            if (0 != jTempString)
            {
                string_len = NAT_GET_STRING_LEN(env, jTempString);
                voice_request_data->app_version = (UBYTE *)APIMalloc(string_len + 1);
                if (NULL != voice_request_data->app_version)
                {
                    JavaStringToCDataArray(env, jTempString, voice_request_data->app_version, string_len);
                }
                jTempString = 0;
            }

            jAppInfo = NAT_GET_OBJECT(env, jni_vr_request_info, appInfo, "Lcom/nds/core/voice/AppInfo;");

            if (0 != jAppInfo)
            {
               status = DeSerilizeAppInfo(env, jAppInfo, &(voice_request_data->app_info));
            }
            else
            {
                EPGE_DBG(("DeSerializeVRRequestInfo: AppInfo not set"));
            }
        }
    }

    return status;
}

static STATUS DeSerilizeAppInfo(_in_ NatEnv *env, _in_ jobject jAppInfo, _out_ VOICE_DATA_APP_INFO *app_info)
{
    STATUS ret_status = ERROR;
    jstring jAppId = 0;
    jstring jAppKey = 0;
    JNI_APP_INFO_REF jni_app_info = NULLVAL;
    ULONG app_id_len = 0;
    ULONG app_key_len = 0;

    jni_app_info = (JNI_APP_INFO_REF)NAT_GET_OBJREF(env,jAppInfo);

    if (NULLVAL != jni_app_info)
    {
        jAppId = NAT_GET_OBJECT(env, jni_app_info, appId, NAT_SIG_JSTRING);
        jAppKey = NAT_GET_OBJECT(env, jni_app_info, appKey, NAT_SIG_JSTRING);
        if ((0 != jAppId) && (0 != jAppKey))
        {
            app_id_len = NAT_GET_STRING_LEN(env, jAppId);
            ret_status = GetUTF8CByteArrayLengthFromJavaString(env, jAppKey, &app_key_len);
            app_info->app_id = (UBYTE *)APIMalloc(app_id_len);
            app_info->app_key = (UBYTE *)APIMalloc(app_key_len);

            if ((ret_status == OK) && (NULL != app_info->app_id) && (NULL != app_info->app_key))
            {
                JavaStringToCDataArray(env, jAppId, app_info->app_id,app_id_len);
                ret_status = JavaStringToUTF8ByteArray(env, jAppKey, app_info->app_key,app_key_len);
            }
        }
    }

    EPGE_DBG(("DeSerilizeAppInfo: ret_status = %d",ret_status));
    return ret_status;
}

static void RemoveVRResponseHandlerEntry(_in_ ULONG session_handle,
                    VTT_PROVIDER_LIST_ENTRY **handler)
{
    VTT_PROVIDER_LIST_ENTRY **head = NULL;
    VTT_PROVIDER_LIST_ENTRY *prev_handler_entry = NULL;

    EPGE_DBG(("RemoveVRResponseHandlerEntry session_handle = %d\n",session_handle));
    head = handler;
    while (NULL != *handler)
    {
        if ((*handler)->session_handle == session_handle)
        {
            if (*handler == *head)
            {
                /* reset the head of the linked-list */
                NAT_CLEAR_PERSIST_OBJECT((*handler)->cb_env,
                (*handler)->vrResponseHandler);
                *head = (*head)->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                prev_handler_entry->next = (*handler)->next;
                NAT_CLEAR_PERSIST_OBJECT((*handler)->cb_env,
                    (*handler)->vrResponseHandler);
            }

            PDfree(*handler);
            *handler = NULL;
            break;  /* from while */
        }
        prev_handler_entry = *handler;
        *handler = (*handler)->next;
    }
    if (NULL == f_vtt_handlers_head)
    {
        EPGE_DBG(("RemoveVRResponseHandlerEntry: Deregister the listener with AppEngine as handlers_head is NULL."));
        /* Deregister the handler from appengine */
        ENGAPIVRRegisterResponseHandler(NULL);
    }
}

static VTT_PROVIDER_LIST_ENTRY* GetVRResponseHandlerEntry(_in_ ULONG session_handle,
    VTT_PROVIDER_LIST_ENTRY *handler)
{
    VTT_PROVIDER_LIST_ENTRY *entry = NULL;

    while (NULL != handler)
    {
        if (handler->session_handle == session_handle)
        {
            entry = handler;
            break;
        }
        handler = handler ->next;
    }

    EPGE_DBG(("GetVRResponseHandlerEntry: notification_handler [%x]", entry));
    return entry;
}

static STATUS SetResultNotificationCallback(_in_ NatEnv *env, _in_ jobject jVoiceToTextObj)
{
    NAT_CLASSREF clsp = NULLVAL;
    i16 firstMethodIndx = 0;
    STATUS status = ERROR;
    JNI_VOICE_TO_TEXT_PROVIDER_REF jni_vtt_provider = NULLVAL;
    VTT_PROVIDER_LIST_ENTRY *handler_list_entry = NULL;
    jobject jVRResponseHandler = 0;

    if ((NULL != env) && (0 != jVoiceToTextObj))
    {
        jni_vtt_provider = (JNI_VOICE_TO_TEXT_PROVIDER_REF)NAT_GET_OBJREF(env, jVoiceToTextObj);

        if (NULLVAL != jni_vtt_provider)
        {
            handler_list_entry =
                GetVRResponseHandlerEntry(NAT_GET_CINT_FROM_LONG(env, jni_vtt_provider, sessionHandle),
                                                      f_vtt_handlers_head);
            if (NULL == handler_list_entry)
            {
                /* Entry not found, hence add a new entry in the list. */
                handler_list_entry = PDalloc (sizeof(VTT_PROVIDER_LIST_ENTRY));
                if (handler_list_entry != NULL)
                {
                    handler_list_entry->session_handle =
                        NAT_GET_CINT_FROM_LONG(env, jni_vtt_provider, sessionHandle);

                    jVRResponseHandler =
                        NAT_GET_OBJECT(env, jni_vtt_provider, voiceResponseHandler,
                                       "Lcom/nds/core/voice/VoiceToTextProviderImpl$VRResponseHandler");

                    handler_list_entry->vttObj = jVoiceToTextObj;
                    handler_list_entry->vrResponseHandler = jVRResponseHandler;
                    handler_list_entry->cb_env = env;

                    clsp = NAT_GET_OBJCLASSREF(env, jVRResponseHandler);
                    if (clsp != NULLVAL)
                    {
#ifndef FEATURE_STANDARD_JNI
                        firstMethodIndx = clsp->first_method_index;
#endif
                        handler_list_entry->notify_status_methp =
                             NAT_GET_METHOD(env, clsp, firstMethodIndx, "response",
                                           "(BLcom/nds/core/voice/VoiceToTextProvider;)V");
                         NAT_SET_PERSIST_OBJECT(env, jVRResponseHandler);
                         if (f_vtt_handlers_head == NULL)
                         {
                            EPGE_DBG(("SetResultNotificationCallback: 1st Entry in the List. Registering Listener with AppEngine."));
                            handler_list_entry->next = NULL;
                            /* Register the listener only once with appengine */
                            ENGAPIVRRegisterResponseHandler(NotifyJava_VoiceRecognitionResponse);
                         }
                         else
                         {
                            handler_list_entry->next = f_vtt_handlers_head;
                         }
                         f_vtt_handlers_head = handler_list_entry;
                         status = OK;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("SetResultNotificationCallback: NULL Handler"));
                        PDfree(handler_list_entry);
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("SetResultNotificationCallback: Failed Memory allocation"));
                }
            }
            else
            {
                /* Entry already present. */
                status = OK;
            }
        }
    }
    return status;
}

static STATUS NotifyJava_VoiceRecognitionResponse(_in_ VOICE_RESPONSE_PAYLOAD *payload)
{
    STATUS ret_status = ERROR;
    VTT_PROVIDER_LIST_ENTRY *notification_handler_entry = NULL;
    VTT_PROVIDER_LIST_ENTRY *handlers_head = f_vtt_handlers_head;

    EPGE_DBG(("NotifyJava_VoiceRecognitionResponse: response_type[%d] "
            "response_status[%d] error_id[%d] voice_event[%d] session_id[%u]",
            payload->response_type, payload->response_status, payload->error_id,
            payload->voice_response.data.voice_event, payload->session_id));

    notification_handler_entry = GetVRResponseHandlerEntry(payload->session_id, handlers_head);
    if (NULL != notification_handler_entry)
    {
        CALL_VOID_METHOD_NPARAMS(notification_handler_entry->cb_env,
                 notification_handler_entry->notify_status_methp,
                 notification_handler_entry->vrResponseHandler,
                 0x2,
                 5,
                 payload->response_type,
                 notification_handler_entry->vttObj,
                 payload->voice_response.data.voice_event,
                 payload->response_status,
                 payload->error_id);
        ret_status = OK;
    }
    else
    {
        EPGE_DBG(("NotifyJava_VoiceRecognitionResponse: no handler entry found in the list."
            " Hence not notifying application."));
    }

    return ret_status;
}

static void RemoveNotificationHandlerList(void)
{
    VTT_PROVIDER_LIST_ENTRY *notification_handler_entry = NULL;

    EPGE_DBG(("RemoveNotificationHandlerList"));
    /* Remove Search listener linked list */
    notification_handler_entry = f_vtt_handlers_head;
    while (notification_handler_entry != NULL)
    {
        /* reset the head of the linked-list */
        f_vtt_handlers_head = notification_handler_entry->next;
        /* cancel VR request */
        ENGAPIVRCancelVoiceRecognition(notification_handler_entry->session_handle);
        NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                                 notification_handler_entry->vrResponseHandler);

        PDfree(notification_handler_entry);
        notification_handler_entry = f_vtt_handlers_head;
    }
}

