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
 *  Task/Module Name    :  Engine interface for voice assistant Module
 *  File Name           :  natvoiceassistant.c
 *  Author              :  Vishweshwara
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
#include "voiceassistant.h"
#include "appenglog.h"

#include "natvoicerecognition.h"
#include "natvoiceassistant.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_VOICEASSISTANT_DBG(params)
#else
    #define EPGE_DBG(params) 
#endif

#define TYPE_KEY        (0x01)
#define TYPE_COMMAND    (0x02)


static jobject f_voiceAssistantCallbackObj = 0;
static FDMethod *f_voiceAssistantCallbackMeth = NULL;

static void NotifyJava_VoiceAssistantCommand();

static STATUS SerializeVoiceAssistantActionInfo(
                        _in_ NatEnv                     *env,
                        _in_ jobject                    jVoiceAssistantActionObj,
                        _out_ VOICE_ASSISTANT_RESPONSE    *response_info);

NATEXPORT jint NATCALL NATVOICEASSISTANT_natGetNumVoiceAssistantCommandListParam(
                            _in_ NatEnv *env,jclass thisClass)
{
    STATUS                          status = ERROR;
    VOICE_ASSISTANT_RESPONSE          response_info = {{0}};
    jint                            num_list_params = 0;

    if (env != NULL)
    {
       
        status = ENGAPIVRGetVoiceAssistantCommandResponseInfo(&response_info);
        EPGE_DBG(("NATVOICEASSISTANT_natGetNumVoiceAssistantCommandListParam: "
                "ENGAPIVRGetVoiceAssistantCommandResponseInfo: status[%d]", status));
        if (OK == status)
        {
            num_list_params = response_info.num_list_params;
        }
    }
    EPGE_DBG(("NATVOICEASSISTANT_natGetNumVoiceAssistantCommandListParam: num_list_params[%d]", num_list_params));
    return num_list_params;
}

NATEXPORT jint NATCALL NATVOICEASSISTANT_natFillVoiceAssistantCommandActionInfo(
                            _in_ NatEnv     *env,
                            jclass thisClass,
                            _out_ jobject   jVoiceAssistantActionObj)
{
    STATUS                          status = ERROR;
    jint                            jRet = JNI_ERROR;
    VOICE_ASSISTANT_RESPONSE          response_info = {{0}};

    if (env != NULL)
    {
        
        status = ENGAPIVRGetVoiceAssistantCommandResponseInfo(&response_info);
            EPGE_DBG(("NATVOICEASSISTANT_natFillVoiceAssistantCommandActionInfo: "
                    "ENGAPIVRGetVoiceAssistantCommandResponseInfo: status[%d]", status));
        if (OK == status)
        {
            status = SerializeVoiceAssistantActionInfo(env,
                                jVoiceAssistantActionObj, &response_info);
            EPGE_DBG(("NATVOICEASSISTANT_natFillVoiceAssistantCommandActionInfo: "
                    "SerializeVoiceAssistantActionInfo: status[%d]", status));
        }
        
    }
    
    if (OK == status)
    {
        jRet = JNI_OK;
    }
    EPGE_DBG(("NATVOICEASSISTANT_natFillVoiceAssistantCommandActionInfo: jRet[%d]", jRet));
    return jRet;
}


static STATUS SerializeVoiceAssistantActionInfo(
                        _in_ NatEnv                     *env,
                        _in_ jobject                    jVoiceAssistantActionObj,
                        _out_ VOICE_ASSISTANT_RESPONSE    *response_info)
{
    STATUS                          status = ERROR;
    JNI_VOICE_ASSISTANT_ACTION_REF    jni_voice_assistant_action = NULLVAL;
    JNI_VOICE_ASSISTANT_PARAM_REF     jni_voice_assistant_param = NULLVAL;
    jobjectArray                    jVoiceAssistantParamArrayObj = 0;
    jobject                         jVoiceAssistantParamObj = 0;
    jstring                         jActionString = 0;
    jstring                         jParameterString = 0;
    jstring                         jLanguageString = 0;
    jstring                         jNameString = 0;
    jstring                         jTypeString = 0;
    jstring                         jValueString = 0;
    USHORT                          num_param = 0;
    USHORT                          param_idx = 0;
    USHORT                          key_code_type = TYPE_COMMAND;
    UBYTE                           response_lang[VOICE_ASSISTANT_LANGUAGE_CODE_LEN + 1] = {0};

    jni_voice_assistant_action = (JNI_VOICE_ASSISTANT_ACTION_REF)NAT_GET_OBJREF(env, jVoiceAssistantActionObj);
    if (NULLVAL != jni_voice_assistant_action)
    {
        status = OK;

        NAT_SET_INT(env, jni_voice_assistant_action, keyCode, response_info->key_code);
        if (((response_info->key_code & EV_IR_KEY_MASK) == EV_IR_KEY) ||
            ((response_info->key_code & EV_IR_KEY_PRIVATE_MASK) == EV_IR_KEY_PRIVATE))
        {
            key_code_type = TYPE_KEY;
        }
        NAT_SET_INT(env, jni_voice_assistant_action, type, key_code_type);
        jActionString = JavaStringFromCByteArray(env, response_info->action);
        SET_PERSISTENT_FLAG(env, jActionString);

        jParameterString = JavaStringFromCByteArray(env, response_info->parameters);
        SET_PERSISTENT_FLAG(env, jParameterString);

        memcpy_s(response_lang,
                 VOICE_ASSISTANT_LANGUAGE_CODE_LEN,
                 response_info->status.response_language,
                 VOICE_ASSISTANT_LANGUAGE_CODE_LEN);
        jLanguageString = JavaStringFromCByteArray(env, response_lang);
        SET_PERSISTENT_FLAG(env, jLanguageString);

        NAT_SET_OBJECT(env, jni_voice_assistant_action, language, NAT_SIG_JSTRING, jLanguageString);
        NAT_SET_OBJECT(env, jni_voice_assistant_action, name, NAT_SIG_JSTRING, jActionString);
        NAT_SET_OBJECT(env, jni_voice_assistant_action, parameter, NAT_SIG_JSTRING, jParameterString);

        jVoiceAssistantParamArrayObj = NAT_GET_OBJECT(env, jni_voice_assistant_action, paramList, NAT_SIG_JOBJ_ARR);
        if (0 != jVoiceAssistantParamArrayObj)
        {
            num_param = (USHORT)NAT_GET_ARRAY_LEN(env, jVoiceAssistantParamArrayObj);
            EPGE_DBG(("SerializeVoiceAssistantActionInfo: num_param[%d]", num_param));
            for (param_idx = 0; param_idx < num_param; param_idx ++)
            {
                jVoiceAssistantParamObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jVoiceAssistantParamArrayObj, param_idx);
                if (0 != jVoiceAssistantParamObj)
                {
                    jNameString = JavaStringFromUTF8ByteArray(env, response_info->list_param[param_idx].name);
                    SET_PERSISTENT_FLAG(env, jNameString);

                    jTypeString = JavaStringFromCByteArray(env, response_info->list_param[param_idx].type);
                    SET_PERSISTENT_FLAG(env, jTypeString);

                    jValueString = JavaStringFromUTF8ByteArray(env, response_info->list_param[param_idx].value);
                    SET_PERSISTENT_FLAG(env, jValueString);

                    jni_voice_assistant_param = (JNI_VOICE_ASSISTANT_PARAM_REF)NAT_GET_OBJREF(env, jVoiceAssistantParamObj);
                    if (NULLVAL != jni_voice_assistant_param)
                    {
                        NAT_SET_OBJECT(env, jni_voice_assistant_param, name, NAT_SIG_JSTRING, jNameString);
                        NAT_SET_OBJECT(env, jni_voice_assistant_param, type, NAT_SIG_JSTRING, jTypeString);
                        NAT_SET_OBJECT(env, jni_voice_assistant_param, value, NAT_SIG_JSTRING, jValueString);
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
    EPGE_DBG(("SerializeVoiceAssistantActionInfo: status[%d]", status));
    return status;
}

static void NotifyJava_VoiceAssistantCommand()
{
    i32 ret = 0;

    printf("NotifyJava_VoiceAssistantCommand \n");
    if(f_voiceAssistantCallbackMeth != NULL)
    {
        ret = CallVoidMethod(   f_voiceAssistantCallbackMeth,
                                f_voiceAssistantCallbackObj,
                                0,   /* refs mask */
                                0);   /* num params */
                                    

        CheckCallVoidMethodReturn(ret);
    }
}

    
NATEXPORT void NATCALL NATVOICEASSISTANT_natSetVoiceAssistantCommandCallback(NatEnv *env,
                                         jclass thisClass, jobject jVoiceAssistantHandlerObj)
{
    Class *clsp = NULL;

    if ((env == NULL) || (jVoiceAssistantHandlerObj == 0))
    {
        ENGAPIVoiceRegisterVoiceAssistantHandler(NULL);

        if (f_voiceAssistantCallbackObj)
        {
            clear_persistent_flag((Globals *)env, f_voiceAssistantCallbackObj);
            f_voiceAssistantCallbackObj  = 0;
        }
        f_voiceAssistantCallbackMeth = NULL;
    }
    else
    {
        clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(jVoiceAssistantHandlerObj));
        f_voiceAssistantCallbackObj = jVoiceAssistantHandlerObj;
        f_voiceAssistantCallbackMeth = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
        set_persistent_flag((Globals *)env, f_voiceAssistantCallbackObj);
        ENGAPIVoiceRegisterVoiceAssistantHandler(NotifyJava_VoiceAssistantCommand);
    }
}

