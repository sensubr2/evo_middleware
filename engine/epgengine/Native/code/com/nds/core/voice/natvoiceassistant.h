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
 *  File Name           :  natvoicecommand.h
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
#ifndef _NAT_VOICE_ASSISTANT_H_
#define _NAT_VOICE_ASSISTANT_H_

typedef struct _JNI_VOICE_ASSISTANT_PARAM
{
    jstring  name;
    jstring  type;
    jstring  value;
} JNI_VOICE_ASSISTANT_PARAM;

typedef struct _JNI_VOICE_ASSISTANT_ACTION
{
    jobjectArray    paramList;
    jstring         language;
    jstring         name;
    jstring         parameter;
    jint            actionType;
    jint            type;
    jint            keyCode;
} JNI_VOICE_ASSISTANT_ACTION;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_VOICE_ASSISTANT_PARAM *JNI_VOICE_ASSISTANT_PARAM_REF;
    typedef JNI_VOICE_ASSISTANT_ACTION *JNI_VOICE_ASSISTANT_ACTION_REF;
#else
    typedef jobject JNI_VOICE_ASSISTANT_PARAM_REF;
    typedef jobject JNI_VOICE_ASSISTANT_ACTION_REF;
#endif /* FEATURE_STANDARD_JNI */

/* Native Methods of voice package */

#define NATVOICEASSISTANT_natSetVoiceAssistantCommandCallback  \
	Java_com_nds_core_voice_VoiceAssistantManagerImpl_natSetVoiceAssistantCommandCallback

#define NATVOICEASSISTANT_natGetNumVoiceAssistantCommandListParam \
	Java_com_nds_core_voice_VoiceAssistantManagerImpl_natGetNumVoiceAssistantCommandListParam

#define NATVOICEASSISTANT_natFillVoiceAssistantCommandActionInfo \
	Java_com_nds_core_voice_VoiceAssistantManagerImpl_natFillVoiceAssistantCommandActionInfo

#endif /* _NAT_VOICE_ASSISTANT_H_ */

