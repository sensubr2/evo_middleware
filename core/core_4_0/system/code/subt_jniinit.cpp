/*******************************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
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
* Task/Module Name :
* File Name        : mw_jniinit.c
* Author           : Sasikumar D (sasdhana@cisco.com)
* Description      : Middleware JNI load functionality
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

#include "type.h"
extern "C" {
#include "apitype.h"
#include "api_cmm.h"
/* CMCF Includes */
#include "system_common.h"
#include "systemutil_json.h"
}
#define ENABLE_NS_ANDROID_DEBUG
#ifdef ENABLE_NS_ANDROID_DEBUG
#define _NLOG_TAG "ANDROID_SUBT_JNI"
#define NLOG_ENTRY(...) //__android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[>] %s %d> %s()", __FILE__, __LINE__, __FUNCTION__)
#define NLOG_EXIT(...) 	//__android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[<] %s %d> %s()", __FILE__, __LINE__, __FUNCTION__)
#define NLOG_PARAM(...) //__android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[P] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, __VA_ARGS__)
#define NLOG_DEBUG(...) //__android_log_print(ANDROID_LOG_DEBUG, _NLOG_TAG, "[D] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_DEBUG, _NLOG_TAG, __VA_ARGS__)
#define NLOG_ERROR(...) //__android_log_print(ANDROID_LOG_ERROR, _NLOG_TAG, "[E] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_ERROR, _NLOG_TAG, __VA_ARGS__)
#else
#define NLOG_ENTRY(...) /* NOP */
#define NLOG_EXIT(...)	/* NOP */
#define NLOG_PARAM(...) /* NOP */
#define NLOG_DEBUG(...) /* NOP */
#define NLOG_ERROR(...) /* NOP */
#endif

const char* subt_className = "com/cisco/catis/middleware/listener/SubtitleNotificationListener";
extern JavaVM* javaVM;
jclass subt_activityClass = NULL;

void ANDROID_SUBT_SendMsgToCATIS(void* payload, unsigned int payloadSize, int data_type_size)
{
    JNIEnv *env = NULL;
    jcharArray data_char = NULL;
    jmethodID method = NULL;
    void *buffer = NULL;
    jintArray data_int = NULL;

    NLOG_ENTRY();

    NLOG_PARAM("payload[%p] payloadSize[%d], payload[%s]", payload, payloadSize, (unsigned char *)payload);

    if((NULL == payload) || (0 >= payloadSize))
    {
        NLOG_ERROR("Invalid arg(s)");
        goto ANDROID_SUBT_SendMsgToCATIS;
    }

    if(NULL == javaVM)
    {
        NLOG_ERROR("nativeInit() is not done");
        goto ANDROID_SUBT_SendMsgToCATIS;
    }

    javaVM->AttachCurrentThread(&env, NULL);

    if (NULL == env)
    {
        NLOG_ERROR("AttachCurrentThread failed");
        goto ANDROID_SUBT_SendMsgToCATIS;
    }

	if(data_type_size == 2)
	{
		method = env->GetStaticMethodID(subt_activityClass, "onNotificationReceived", "([C)V");
	    if(NULL == method)
	    {
	        NLOG_ERROR("GetStaticMethodID failed, methodName[notifySubtitleData]");
	        goto ANDROID_SUBT_SendMsgToCATIS;
	    }

	    data_char = env->NewCharArray(payloadSize);
	    if(NULL == data_char)
	    {
	        NLOG_ERROR("NewByteArray() failed, size[%d]", payloadSize);
	        goto ANDROID_SUBT_SendMsgToCATIS;
	    }
	    else if ((unsigned int)env->GetArrayLength(data_char) != payloadSize)
	    {
	        NLOG_ERROR("NewByteArray() failed, expected[%d] actual[%d]", payloadSize, env->GetArrayLength(data_char));
	        goto ANDROID_SUBT_SendMsgToCATIS;
	    }

	    buffer = env->GetPrimitiveArrayCritical((jarray)data_char, 0);
	    if(NULL == buffer)
	    {
	        NLOG_ERROR("GetPrimitiveArrayCritical() failed");
	        goto ANDROID_SUBT_SendMsgToCATIS;
	    }

	    memcpy(buffer, payload, payloadSize);
	    env->ReleasePrimitiveArrayCritical(data_char, buffer, 0);
	    buffer = NULL;
	    env->CallStaticVoidMethod(subt_activityClass, method,  data_char);
	}
	else
	{
		method = env->GetStaticMethodID(subt_activityClass, "onNotificationReceived", "([I)V");
		if(NULL == method)
		{
			NLOG_ERROR("GetStaticMethodID failed, methodName[notifySubtitleData]");
			goto ANDROID_SUBT_SendMsgToCATIS;
		}

		data_int = env->NewIntArray(payloadSize);
		if(NULL == data_int)
		{
			NLOG_ERROR("NewByteArray() failed, size[%d]", payloadSize);
			goto ANDROID_SUBT_SendMsgToCATIS;
		}
		else if ((unsigned int)env->GetArrayLength(data_int) != payloadSize)
		{
			NLOG_ERROR("NewByteArray() failed, expected[%d] actual[%d]", payloadSize, env->GetArrayLength(data_int));
			goto ANDROID_SUBT_SendMsgToCATIS;
		}

		buffer = env->GetPrimitiveArrayCritical((jarray)data_int, 0);
		if(NULL == buffer)
		{
			NLOG_ERROR("GetPrimitiveArrayCritical() failed");
			goto ANDROID_SUBT_SendMsgToCATIS;
		}

		memcpy(buffer, payload, payloadSize * 4);
		env->ReleasePrimitiveArrayCritical(data_int, buffer, 0);
		buffer = NULL;
		env->CallStaticVoidMethod(subt_activityClass, method,  data_int);
	}

	ANDROID_SUBT_SendMsgToCATIS:
	    if(NULL != data_char)
	    {
	        env->DeleteLocalRef(data_char);
	        data_char = NULL;
	    }

		if(NULL != data_int)
		{
			env->DeleteLocalRef(data_int);
			data_int = NULL;
		}

    NLOG_EXIT();
    return;
}
extern "C" {

void ANDROID_SUBT_SendMsg(void* payload, unsigned int payloadSize, int data_type_size)
{
	ANDROID_SUBT_SendMsgToCATIS(payload, payloadSize, data_type_size);
}

}


