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
* File Name        : st_process_jni.cpp
* Author           : Aniruddh Yarazarvi (aanirudd@cisco.com)
* Description      : To send Startup  process init Complete to CATIS 
*
********************************************************************************
*
* Modification History
* --------------------
*
*
*******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <jni.h>
#include <android/log.h>
#include "st_process_jni.h"

#ifdef __cplusplus
extern "C" {
#endif

void JNI_SendMsgToStartupUtil(JNIEnv *env, jobject obj,void* payload, unsigned int payloadSize)
{
    jbyteArray data = NULL;
    void *buffer = NULL;
    NLOG_ENTRY();
    NLOG_PARAM("payload[%p] payloadSize[%d]", payload, payloadSize);
    if ((NULL == payload) || (0 >= payloadSize)) {
        NLOG_ERROR("Invalid arg(s)");
        return;
    }
    
    jclass clazz = env->FindClass("com/cisco/catis/util/StartupUtil");
    if (clazz == NULL) {
        NLOG_ERROR("FindClass() failed, className[%s]", "com/cisco/catis/util/StartupUtil");
    }
    
    jmethodID sendBroadcastMsg = env->GetMethodID(clazz, "SendMsgToStartupUtil", "([B)V");
    if (NULL == sendBroadcastMsg) {
        NLOG_ERROR("GetMethodID failed, methodName[SendMsgToStartupUtil]");
    }
    
    data = env->NewByteArray(payloadSize);
    if (NULL == data) {
        NLOG_ERROR("NewByteArray() failed, size[%d]", payloadSize);
        goto SendMsgToStartupUtil;
    } else if ((unsigned int)env->GetArrayLength(data) != payloadSize) {
        NLOG_ERROR("NewByteArray() failed, expected[%d] actual[%d]", payloadSize, env->GetArrayLength(data));
        goto SendMsgToStartupUtil;
    }
    
    buffer = env->GetPrimitiveArrayCritical((jarray)data, 0);
    if (NULL == buffer) {
        NLOG_ERROR("GetPrimitiveArrayCritical() failed");
        goto SendMsgToStartupUtil;
    }

	memcpy(buffer, payload, payloadSize);
    env->ReleasePrimitiveArrayCritical(data, buffer, 0);
    buffer = NULL;	   
    env->CallVoidMethod(obj, sendBroadcastMsg, data);
    
    SendMsgToStartupUtil:
    if (NULL != data) {
        env->DeleteLocalRef(data);
        data = NULL;
    }
    NLOG_EXIT();
    return;
}

#ifdef __cplusplus
}
#endif

