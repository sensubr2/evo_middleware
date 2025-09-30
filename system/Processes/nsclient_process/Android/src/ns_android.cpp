/*******************************************************************************
*
* Copyright (c) Cisco Systems Inc. 2017
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
********************************************************************************
*
* Project Name     : Android
* Task/Module Name : Android Messenger
* File Name        : ns_android.cpp
* Author           : Sasikumar D (sasdhana@cisco.com)
* Description      : To send middleware events to CATIS module
*
********************************************************************************
*
* Modification History
* --------------------
*
*
*******************************************************************************/

/* #define ENABLE_NATIVE_MSG_POST_SIMULATION */
#define BUILD_NS_ANDROID_AS_SEPARATE_SO_FILE

#include <stdio.h>
#include <string.h>
#include <jni.h>
#include <android/log.h>

#ifdef ENABLE_NATIVE_MSG_POST_SIMULATION
#include <pthread.h>
#include <unistd.h>
#endif

#include "ns_android.h"

#ifdef ENABLE_NS_ANDROID_DEBUG
#define _NLOG_TAG "Messenger-JNI"
#define NLOG_ENTRY(...) __android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[>] %s %d> %s()", __FILE__, __LINE__, __FUNCTION__)
#define NLOG_EXIT(...) __android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[<] %s %d> %s()", __FILE__, __LINE__, __FUNCTION__)
#define NLOG_PARAM(...) __android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[P] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, __VA_ARGS__)
#define NLOG_DEBUG(...) __android_log_print(ANDROID_LOG_DEBUG, _NLOG_TAG, "[D] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_DEBUG, _NLOG_TAG, __VA_ARGS__)
#define NLOG_ERROR(...) __android_log_print(ANDROID_LOG_ERROR, _NLOG_TAG, "[E] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_ERROR, _NLOG_TAG, __VA_ARGS__)

#else
#define NLOG_ENTRY(...) /* NOP */
#define NLOG_EXIT(...) /* NOP */
#define NLOG_PARAM(...) /* NOP */
#define NLOG_DEBUG(...) /* NOP */
#define NLOG_ERROR(...) /* NOP */
#endif

#ifdef BUILD_NS_ANDROID_AS_SEPARATE_SO_FILE
#define NSANDROID_OnLoad JNI_OnLoad
#else
jint NSANDROID_OnLoad(JavaVM* vm, void* reserved);
#endif

/*{{{ Native methods */
static void NAT_MSNGR_OnServiceConnected(JNIEnv* env, jobject thiz);

static void NAT_MSNGR_OnServiceDisconnected(JNIEnv* env, jobject thiz);
/*}}}*/

/*{{{ Internal functions */
#ifdef ENABLE_NATIVE_MSG_POST_SIMULATION
static void* msgThreadHandler(void* arg);
#endif
/*}}}*/

static JNINativeMethod methods[] = {
      {"NAT_MSNGR_OnServiceConnected", "()V", (void*)NAT_MSNGR_OnServiceConnected}
    , {"NAT_MSNGR_OnServiceDisconnected", "()V", (void*)NAT_MSNGR_OnServiceDisconnected}
};

static JavaVM* javaVM = NULL;
static jclass activityClass = NULL;
static const char* className = "com/cisco/catis/util/MiddlewareNotificationListener";

jint NSANDROID_OnLoad(JavaVM* vm, void* reserved) {
    JNIEnv* env = NULL;
    jclass clazz = NULL;
    jint result = -1;

    NLOG_ENTRY();
    if (vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
        NLOG_ERROR("GetEnv() failed");
        goto NSANDROID_OnLoad;
    }

    clazz = env->FindClass(className);
    if (clazz == NULL) {
        NLOG_ERROR("FindClass() failed, className[%s]", className);
        goto NSANDROID_OnLoad;
    }

    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) < 0) {
        NLOG_ERROR("RegisterNatives() failed, className[%s]", className);
        goto NSANDROID_OnLoad;
    }

    javaVM = vm;
    activityClass = (jclass)env->NewGlobalRef(clazz);
    result = JNI_VERSION_1_6;

NSANDROID_OnLoad:
    NLOG_DEBUG("result[0x%08X]", result);
    NLOG_EXIT();
    return result;
}

void NSANDROID_SendMsgToCATIS(unsigned int event,void* payload, unsigned int payloadSize) {
    JNIEnv *env = NULL;
    jbyteArray data = NULL;
    jmethodID method = NULL;
    void *buffer = NULL;

    NLOG_ENTRY();
    NLOG_PARAM("payload[%p] payloadSize[%d]", payload, payloadSize);
    if ((NULL == payload) || (0 >= payloadSize)) {
        NLOG_ERROR("Invalid arg(s)");
        goto NSANDROID_SendMsgToCATIS;
    }

    if (NULL == javaVM) {
        NLOG_ERROR("nativeInit() is not done");
        goto NSANDROID_SendMsgToCATIS;
    }

    javaVM->AttachCurrentThread(&env, NULL);
    if (NULL == env) {
        NLOG_ERROR("AttachCurrentThread failed");
        goto NSANDROID_SendMsgToCATIS;
    }

    method = env->GetStaticMethodID(activityClass, "onNotificationReceived", "(I[B)V");
    if (NULL == method) {
        NLOG_ERROR("GetStaticMethodID failed, methodName[onNotificationReceived]");
        goto NSANDROID_SendMsgToCATIS;
    }

    data = env->NewByteArray(payloadSize);
    if (NULL == data) {
        NLOG_ERROR("NewByteArray() failed, size[%d]", payloadSize);
        goto NSANDROID_SendMsgToCATIS;
    } else if ((unsigned int)env->GetArrayLength(data) != payloadSize) {
        NLOG_ERROR("NewByteArray() failed, expected[%d] actual[%d]", payloadSize, env->GetArrayLength(data));
        goto NSANDROID_SendMsgToCATIS;
    }

    buffer = env->GetPrimitiveArrayCritical((jarray)data, 0);
    if (NULL == buffer) {
        NLOG_ERROR("GetPrimitiveArrayCritical() failed");
        goto NSANDROID_SendMsgToCATIS;
    }

    memcpy(buffer, payload, payloadSize);
    env->ReleasePrimitiveArrayCritical(data, buffer, 0);
    buffer = NULL;
    env->CallStaticVoidMethod(activityClass, method, (jint)event,data);

NSANDROID_SendMsgToCATIS:
    if (NULL != data) {
        env->DeleteLocalRef(data);
        data = NULL;
    }

    if (NULL != env) {
        javaVM->DetachCurrentThread();
        env = NULL;
    }

    NLOG_EXIT();
    return;
}

/***************************************************************************************************
                                        Native methods
***************************************************************************************************/

static void NAT_MSNGR_OnServiceConnected(JNIEnv* env, jobject thiz) {
    NLOG_ENTRY();

#ifdef ENABLE_NATIVE_MSG_POST_SIMULATION
    static pthread_t threadId = NULL;
    if (NULL == threadId) {
        if (0 != pthread_create(&threadId, NULL, &msgThreadHandler, NULL)) {
            NLOG_ERROR("pthread_create() failed");
        }
    }
#endif

    NLOG_EXIT();
}

static void NAT_MSNGR_OnServiceDisconnected(JNIEnv* env, jobject thiz) {
    NLOG_ENTRY();
    NLOG_EXIT();
}

/***************************************************************************************************
                                    Internal functions
***************************************************************************************************/

#ifdef ENABLE_NATIVE_MSG_POST_SIMULATION
static void* msgThreadHandler(void* arg) {
    char *payload = { "{\"key_01\":\"value_01\", \"key_02\":2, \"key_03\":\"value_03\"}" };
    unsigned int payloadSize = strlen(payload);

    NLOG_ENTRY();
    while (1) {
        NSANDROID_SendMsgToCATIS(payload, payloadSize);
        sleep(5);
    }

    NLOG_EXIT();
    return NULL;
}
#endif

