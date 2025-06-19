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
 *  File Name           :  natvoicecommand.c
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/

#include "type.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apievent.h"
#include "api_voice_recog.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "vcpwsc_api.h"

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
#include "voicecommand.h"
#include "voicerecognition.h"
#include "appenglog.h"

#include "natvoicerecognition.h"
#include "natvoicecommand.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_VOICECOMMAND_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define TYPE_KEY        (0x01)
#define TYPE_COMMAND    (0x02)

static STATUS SerializeVoiceCommandActionInfo(
                        _in_ NatEnv                     *env,
                        _in_ jobject                    jVoiceCommandActionObj,
                        _out_ VOICE_COMMAND_RESPONSE    *response_info);

NATEXPORT jint NATCALL NATVOICECOMMAND_natGetNumVoiceCommandListParam(
                            _in_ NatEnv *env, _in_ jobject jVoiceToTextObj)
{
    STATUS                          status = ERROR;
    JNI_VOICE_TO_TEXT_PROVIDER_REF  jni_vtt_provider = NULLVAL;
    VOICE_COMMAND_RESPONSE          response_info = {{0}};
    jint                            num_list_params = 0;

    if ((env != NULL) && (jVoiceToTextObj != 0))
    {
        jni_vtt_provider = (JNI_VOICE_TO_TEXT_PROVIDER_REF)NAT_GET_OBJREF(env, jVoiceToTextObj);
        if (jni_vtt_provider != NULLVAL)
        {
            status = ENGAPIVRGetVoiceCommandResponseInfo(
                            NAT_GET_CINT_FROM_LONG(env, jni_vtt_provider, sessionHandle),
                            &response_info);
            EPGE_DBG(("NATVOICECOMMAND_natGetNumVoiceCommandListParam: "
                    "ENGAPIVRGetVoiceCommandResponseInfo: status[%d]", status));
            if (OK == status)
            {
                num_list_params = response_info.num_list_params;
            }
        }
    }
    EPGE_DBG(("NATVOICECOMMAND_natGetNumVoiceCommandListParam: num_list_params[%d]", num_list_params));
    return num_list_params;
}

NATEXPORT jint NATCALL NATVOICECOMMAND_natFillVoiceCommandActionInfo(
                            _in_ NatEnv     *env,
                            _in_ jobject    jVoiceToTextObj,
                            _out_ jobject   jVoiceCommandActionObj)
{
    STATUS                          status = ERROR;
    jint                            jRet = JNI_ERROR;
    JNI_VOICE_TO_TEXT_PROVIDER_REF  jni_vtt_provider = NULLVAL;
    VOICE_COMMAND_RESPONSE          response_info = {{0}};

    if ((env != NULL) && (jVoiceToTextObj != 0))
    {
        jni_vtt_provider = (JNI_VOICE_TO_TEXT_PROVIDER_REF)NAT_GET_OBJREF(env, jVoiceToTextObj);
        if (jni_vtt_provider != NULLVAL)
        {
            status = ENGAPIVRGetVoiceCommandResponseInfo(
                            NAT_GET_CINT_FROM_LONG(env, jni_vtt_provider, sessionHandle),
                            &response_info);
            EPGE_DBG(("NATVOICECOMMAND_natFillVoiceCommandActionInfo: "
                    "ENGAPIVRGetVoiceCommandResponseInfo: status[%d]", status));
            if (OK == status)
            {
                status = SerializeVoiceCommandActionInfo(env,
                                    jVoiceCommandActionObj, &response_info);
                EPGE_DBG(("NATVOICECOMMAND_natFillVoiceCommandActionInfo: "
                        "SerializeVoiceCommandActionInfo: status[%d]", status));
            }
        }
    }
    if (OK == status)
    {
        jRet = JNI_OK;
    }
    EPGE_DBG(("NATVOICECOMMAND_natFillVoiceCommandActionInfo: jRet[%d]", jRet));
    return jRet;
}

static STATUS SerializeVoiceCommandActionInfo(
                        _in_ NatEnv                     *env,
                        _in_ jobject                    jVoiceCommandActionObj,
                        _out_ VOICE_COMMAND_RESPONSE    *response_info)
{
    STATUS                          status = ERROR;
    JNI_VOICE_COMMAND_ACTION_REF    jni_voice_command_action = NULLVAL;
    JNI_VOICE_COMMAND_PARAM_REF     jni_voice_command_param = NULLVAL;
    jobjectArray                    jVoiceCommandParamArrayObj = 0;
    jobject                         jVoiceCommandParamObj = 0;
    jstring                         jActionString = 0;
    jstring                         jParameterString = 0;
    jstring                         jLanguageString = 0;
    jstring                         jNameString = 0;
    jstring                         jTypeString = 0;
    jstring                         jValueString = 0;
    USHORT                          num_param = 0;
    USHORT                          param_idx = 0;
    USHORT                          key_code_type = TYPE_COMMAND;
    UBYTE                           response_lang[VOICE_COMMAND_LANGUAGE_CODE_LEN + 1] = {0};

    jni_voice_command_action = (JNI_VOICE_COMMAND_ACTION_REF)NAT_GET_OBJREF(env, jVoiceCommandActionObj);
    if (NULLVAL != jni_voice_command_action)
    {
        status = OK;

        NAT_SET_INT(env, jni_voice_command_action, keyCode, response_info->key_code);
        if (((response_info->key_code & EV_IR_KEY_MASK) == EV_IR_KEY) ||
            ((response_info->key_code & EV_IR_KEY_PRIVATE_MASK) == EV_IR_KEY_PRIVATE))
        {
            key_code_type = TYPE_KEY;
        }
        NAT_SET_INT(env, jni_voice_command_action, type, key_code_type);
        jActionString = JavaStringFromCByteArray(env, response_info->action);
        SET_PERSISTENT_FLAG(env, jActionString);

        jParameterString = JavaStringFromCByteArray(env, response_info->parameters);
        SET_PERSISTENT_FLAG(env, jParameterString);

        memcpy_s(response_lang,
                 VOICE_COMMAND_LANGUAGE_CODE_LEN,
                 response_info->status.response_language,
                 VOICE_COMMAND_LANGUAGE_CODE_LEN);
        jLanguageString = JavaStringFromCByteArray(env, response_lang);
        SET_PERSISTENT_FLAG(env, jLanguageString);

        NAT_SET_OBJECT(env, jni_voice_command_action, language, NAT_SIG_JSTRING, jLanguageString);
        NAT_SET_OBJECT(env, jni_voice_command_action, name, NAT_SIG_JSTRING, jActionString);
        NAT_SET_OBJECT(env, jni_voice_command_action, parameter, NAT_SIG_JSTRING, jParameterString);

        jVoiceCommandParamArrayObj = NAT_GET_OBJECT(env, jni_voice_command_action, paramList, NAT_SIG_JOBJ_ARR);
        if (0 != jVoiceCommandParamArrayObj)
        {
            num_param = (USHORT)NAT_GET_ARRAY_LEN(env, jVoiceCommandParamArrayObj);
            EPGE_DBG(("SerializeVoiceCommandActionInfo: num_param[%d]", num_param));
            for (param_idx = 0; param_idx < num_param; param_idx ++)
            {
                jVoiceCommandParamObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jVoiceCommandParamArrayObj, param_idx);
                if (0 != jVoiceCommandParamObj)
                {
                    jNameString = JavaStringFromUTF8ByteArray(env, response_info->list_param[param_idx].name);
                    SET_PERSISTENT_FLAG(env, jNameString);

                    jTypeString = JavaStringFromCByteArray(env, response_info->list_param[param_idx].type);
                    SET_PERSISTENT_FLAG(env, jTypeString);

                    jValueString = JavaStringFromUTF8ByteArray(env, response_info->list_param[param_idx].value);
                    SET_PERSISTENT_FLAG(env, jValueString);

                    jni_voice_command_param = (JNI_VOICE_COMMAND_PARAM_REF)NAT_GET_OBJREF(env, jVoiceCommandParamObj);
                    if (NULLVAL != jni_voice_command_param)
                    {
                        NAT_SET_OBJECT(env, jni_voice_command_param, name, NAT_SIG_JSTRING, jNameString);
                        NAT_SET_OBJECT(env, jni_voice_command_param, type, NAT_SIG_JSTRING, jTypeString);
                        NAT_SET_OBJECT(env, jni_voice_command_param, value, NAT_SIG_JSTRING, jValueString);
                    }

                    CLEAR_PERSISTENT_FLAG(env, jNameString);
                    CLEAR_PERSISTENT_FLAG(env, jTypeString);
                    CLEAR_PERSISTENT_FLAG(env, jValueString);
                }
            }
        }
        CLEAR_PERSISTENT_FLAG(env, jActionString);
        CLEAR_PERSISTENT_FLAG(env, jParameterString);
        CLEAR_PERSISTENT_FLAG(env, jLanguageString);
    }
    EPGE_DBG(("SerializeVoiceCommandActionInfo: status[%d]", status));
    return status;
}

