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
 *  File Name           :  natVoicerecognition.h
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
#ifndef _NAT_VOICE_RECOGNITION_H_
#define _NAT_VOICE_RECOGNITION_H_


typedef struct _JNI_APP_INFO
{
    jstring  appKey;
    jstring  appId;
} JNI_APP_INFO;

typedef struct _JNI_VOICE_TO_TEXT_PROVIDER
{
    jobject VRRequestInfo;
    jobject voiceResponseHandler;
    jlong   sessionHandle;
} JNI_VOICE_TO_TEXT_PROVIDER;

typedef struct _JNI_VR_REQUEST_INFO
{
    jobject appInfo;
    jstring clientId;
    jstring appName;
    jstring appVersion;
    jstring langCode;
    jlong paramMask;
    jint inputDevice;
    jint voiceCommandFlag;
    jint vodCatalogId;
}JNI_VR_REQUEST_INFO;

typedef struct _JNI_RESULT_ITEM
{
    jstring sessionId;
    jstring transcription;
    jint confidenceScore;
}JNI_RESULT_ITEM;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_VOICE_TO_TEXT_PROVIDER *JNI_VOICE_TO_TEXT_PROVIDER_REF;
    typedef JNI_VR_REQUEST_INFO *JNI_VR_REQUEST_INFO_REF;
    typedef JNI_APP_INFO *JNI_APP_INFO_REF;
    typedef JNI_RESULT_ITEM *JNI_RESULT_ITEM_REF;
#else
    typedef jobject JNI_VOICE_TO_TEXT_PROVIDER_REF;
    typedef jobject JNI_VR_REQUEST_INFO_REF;
    typedef jobject JNI_APP_INFO_REF;
    typedef jobject JNI_RESULT_ITEM_REF;
#endif /* FEATURE_STANDARD_JNI */

/* Native Methods of voice package */
#define NATVOICERECOGNITION_natStart        \
        Java_com_nds_core_voice_VoiceToTextProviderImpl_natStart

#define NATVOICERECOGNITION_natStop        \
        Java_com_nds_core_voice_VoiceToTextProviderImpl_natStop

#define NATVOICERECOGNITION_natCancel        \
        Java_com_nds_core_voice_VoiceToTextProviderImpl_natCancel

#define NATVOICERECOGNITION_natGetFinalResponseFlag \
        Java_com_nds_core_voice_VoiceToTextProviderImpl_natGetFinalResponseFlag

#define NATVOICERECOGNITION_natGetLanguage \
        Java_com_nds_core_voice_VoiceToTextProviderImpl_natGetLanguage

#define NATVOICERECOGNITION_natGetWordCount        \
        Java_com_nds_core_voice_TranscriptionListImpl_natGetWordCount

#define NATVOICERECOGNITION_natFillTranscriptionData        \
        Java_com_nds_core_voice_TranscriptionListImpl_natFillTranscriptionData

#endif /*  _NAT_VOICE_RECOGNITION_H_ */
