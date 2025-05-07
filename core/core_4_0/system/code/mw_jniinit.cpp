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

/* <middleWareUtil.h> is Jni header file for inializing middleware from android application */
#ifdef ENABLE_ANDROID_SUPPORT
#include <jni.h>
#include "middleWareUtil.h"
#endif /* ENABLE_ANDROID_SUPPORT */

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
#define _NLOG_TAG "MW_ANDROID_JNI"
#define NLOG_ENTRY(...) //__android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[>] %s %d> %s()", __FILE__, __LINE__, __FUNCTION__)
#define NLOG_EXIT(...) 	//__android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[<] %s %d> %s()", __FILE__, __LINE__, __FUNCTION__)
#define NLOG_PARAM(...) //__android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, "[P] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_INFO, _NLOG_TAG, __VA_ARGS__)
#define NLOG_DEBUG(...) //__android_log_print(ANDROID_LOG_DEBUG, _NLOG_TAG, "[D] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_DEBUG, _NLOG_TAG, __VA_ARGS__)
#define NLOG_ERROR(...) //__android_log_print(ANDROID_LOG_ERROR, _NLOG_TAG, "[E] %s %d> %s(): ", __FILE__, __LINE__, __FUNCTION__);__android_log_print(ANDROID_LOG_ERROR, _NLOG_TAG, __VA_ARGS__)

#else
/* aychella/15May2018 - For testing */
#if 0
#define NLOG_ENTRY(...)		/* NOP */
#define NLOG_EXIT(...) 		/* NOP */
#define NLOG_PARAM(...) 	/* NOP */
#define NLOG_DEBUG(...) 	/* NOP */
#define NLOG_ERROR(...) 	/* NOP */
#endif /* #if 0 */

#define NLOG_ENTRY(...)		/* NOP */
#define NLOG_EXIT(...) 		/* NOP */
#define NLOG_PARAM			printf
#define NLOG_DEBUG			printf
#define NLOG_ERROR			printf

#endif

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#define USBCONNECTED 1
#define USBDISCONNECTED 1

/* mount path notified by CATIS */
#ifndef INTERNALMEMORYRECORDING
char *mountpath;
#endif
#endif

#if defined(ENABLE_ANDROID_SUPPORT) && defined(FEATURE_TREBLE_SUPPORT)
typedef void (* HIDL_MW_EVENT_LISTENER_CB)(uint32_t func_id, char * buffer, uint32_t buffer_size);
HIDL_MW_EVENT_LISTENER_CB NSANDROID_SendMsgToHIDLClient = NULL;
typedef uint32_t (* HIDL_MEDIACAS_EVENT_LISTENER_CB)(uint32_t event, uint32_t eventId, char * eventData, uint32_t eventDataSize);
HIDL_MEDIACAS_EVENT_LISTENER_CB MEDIACAS_ENG_SendMsgToHIDLClient = NULL;
typedef void (* HIDL_SUBTITLE_EVENT_LISTENER_CB)(void * payload, uint32_t payloadSize, uint32_t data_type_size);
HIDL_SUBTITLE_EVENT_LISTENER_CB ANDROID_SUBT_SendMsgToHIDLClient;
#endif /* ENABLE_ANDROID_SUPPORT && FEATURE_TREBLE_SUPPORT */

static SYSTEMUTIL_CTX_Context f_dbs_cmdc_ctx = NULL;
static const char* className = "com/cisco/catis/middleware/listener/FingerPrintNotificationListener";
JavaVM* javaVM = NULL;
static jclass activityClass = NULL;

extern jclass subt_activityClass;
extern const char* subt_className;

#ifdef FEATURE_MEDIACAS_SUPPORT
extern jint MCAS_JNI_OnLoad(JavaVM* vm, void* reserved);
#endif

#ifndef ENABLE_MULTI_PROCESS_FRAMEWORK
extern jint NSANDROID_OnLoad(JavaVM* vm, void* reserved);
#endif

/* This is for backward compatibility in single process mode as CATIS module is still
 * calling this function from StartupUtil.java
 */
#if defined(ENABLE_ANDROID_SUPPORT) && !defined(ENABLE_MULTI_PROCESS_FRAMEWORK)
JNIEXPORT jint JNICALL Java_com_cisco_catis_util_StartupUtil_nativeCiscoStartupInit
  (JNIEnv *env, jobject obj) {
    return 0;
}
#endif

extern "C" {
#if defined(ENABLE_ANDROID_SUPPORT)
extern int MWInit(void);
#ifdef FEATURE_TREBLE_SUPPORT
void MWInit_HIDL( void (*middlewareCallback)(uint32_t func_id, char * buffer, uint32_t buffer_size) ,void(*subtitlecallback)(void * payload, uint32_t payloadSize, uint32_t data_type_size) ,uint32_t (*mediacasCallback)(uint32_t event, uint32_t eventId, char * eventData, uint32_t eventDataSize))
#else
JNIEXPORT jint JNICALL JNICALL Java_com_cisco_catis_middleware_service_MiddlewareService_nativeCiscoMWInit
  (JNIEnv *env, jobject obj)
#endif /* FEATURE_TREBLE_SUPPORT */
#endif /* ENABLE_ANDROID_SUPPORT */
{
#ifdef FEATURE_TREBLE_SUPPORT
   if (NULL != middlewareCallback)
   {
      NSANDROID_SendMsgToHIDLClient = middlewareCallback;
   }

   if (NULL != mediacasCallback)
   {
      MEDIACAS_ENG_SendMsgToHIDLClient = mediacasCallback;
   }

   if (NULL != subtitlecallback)
   {
      ANDROID_SUBT_SendMsgToHIDLClient = subtitlecallback;
   }
#endif /* FEATURE_TREBLE_SUPPORT */

   MWInit();
}
}
jint JNI_OnLoad(JavaVM* vm, void* reserved) {
    jint result = -1;
    JNIEnv* env = NULL;
    jclass clazz = NULL;
	jclass subt_clazz = NULL;

    NLOG_ENTRY();

    if (vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
        NLOG_ERROR("GetEnv() failed");
        goto MW_ANDROID_OnLoad;
    }
#ifdef FEATURE_MEDIACAS_SUPPORT
	MCAS_JNI_OnLoad(vm, reserved);
#endif

#ifndef ENABLE_MULTI_PROCESS_FRAMEWORK
    NSANDROID_OnLoad(vm, reserved);
#endif

    clazz = env->FindClass(className);
    if (clazz == NULL) {
        NLOG_ERROR("FindClass() failed, className[%s]", className);
        goto MW_ANDROID_OnLoad;
    }
    javaVM = vm;

    activityClass = (jclass)env->NewGlobalRef(clazz);
    result = JNI_VERSION_1_6;

    subt_clazz = env->FindClass(subt_className);
    if (subt_clazz == NULL) {
        NLOG_ERROR("FindClass() failed, subt_className[%s]", subt_className);
        goto MW_ANDROID_OnLoad;
    }
    subt_activityClass = (jclass)env->NewGlobalRef(subt_clazz);

MW_ANDROID_OnLoad:
    NLOG_DEBUG("result[0x%08X]", result);
    NLOG_EXIT();
    return result;

    NLOG_DEBUG("result[0x%08X]", result);
    NLOG_EXIT();
    return result;
}

void MW_ANDROID_SendMsgToCATIS(void* payload, unsigned int payloadSize) {
    JNIEnv *env = NULL;
    jbyteArray data = NULL;
    jmethodID method = NULL;
    void *buffer = NULL;

    NLOG_ENTRY();

	NLOG_PARAM("payloadSize[%d] payload[%s]", payloadSize, payload);

    if ((NULL == payload) || (0 >= payloadSize)) {
        NLOG_ERROR("Invalid arg(s)");
        goto MW_ANDROID_SendMsgToCATIS;
    }

    if (NULL == javaVM) {
        NLOG_ERROR("nativeInit() is not done");
        goto MW_ANDROID_SendMsgToCATIS;
    }

    javaVM->AttachCurrentThread(&env, NULL);
    if (NULL == env) {
        NLOG_ERROR("AttachCurrentThread failed");
        goto MW_ANDROID_SendMsgToCATIS;
    }
    method = env->GetStaticMethodID(activityClass, "notifyFingerPrintData", "([B)V");
    if (NULL == method) {
        NLOG_ERROR("GetStaticMethodID failed, methodName[notifyFingerPrintData]");
        goto MW_ANDROID_SendMsgToCATIS;
    }

    data = env->NewByteArray(payloadSize);
    if (NULL == data) {
        NLOG_ERROR("NewByteArray() failed, size[%d]", payloadSize);
        goto MW_ANDROID_SendMsgToCATIS;
    } else if ((unsigned int)env->GetArrayLength(data) != payloadSize) {
        NLOG_ERROR("NewByteArray() failed, expected[%d] actual[%d]", payloadSize, env->GetArrayLength(data));
        goto MW_ANDROID_SendMsgToCATIS;
    }

    buffer = env->GetPrimitiveArrayCritical((jarray)data, 0);
    if (NULL == buffer) {
        NLOG_ERROR("GetPrimitiveArrayCritical() failed");
        goto MW_ANDROID_SendMsgToCATIS;
    }
    memcpy(buffer, payload, payloadSize);

    NLOG_PARAM("payloadSize[%d] payload[%s]", payloadSize, buffer);

    env->ReleasePrimitiveArrayCritical(data, buffer, 0);
    buffer = NULL;
    env->CallStaticVoidMethod(activityClass, method,  data);

MW_ANDROID_SendMsgToCATIS:
    if (NULL != data) {
        env->DeleteLocalRef(data);
        data = NULL;
    }

    NLOG_EXIT();
    return;
}
extern "C" {
	//extern void* APIMalloc(size_t size);


void* MW_ANDROID_allocMemFunc(uint32_t size)
{
	return APIMalloc((size_t) size);
}

SYSTEM_STATUS MW_ANDROID_freeMemFunc (void *ptr)
{
	if(ptr!=NULL)
	{
		APIFree(ptr);
		return SYSTEM_STATUS_OK;
	}
	return SYSTEM_STATUS_NOT_OK;
}


void PostFPDataToAndroid(char *fp_text, int startX, int startY, int text_x_offset, int text_y_offset, int width, int height, int fg_color, int bg_color)
{
    SYSTEM_STATUS   		return_status;
    SYSTEMUTIL_JSON_Item    jsonObject;
    char                    *pbuffer        = NULL;

    NLOG_DEBUG(
		"%s %d> fp_text:%s startX:%d startY:%d width:%d height:%d fg_color:%d bg_color:%d",
		__FUNCTION__,
		__LINE__,
		fp_text,
		startX,
		startY,
		width,
		height,
		fg_color,
		bg_color);

    do
    {
        if (NULL == f_dbs_cmdc_ctx)
	    {
	    	return_status = SYSTEMUTIL_CTX_ContextCreate(
	                                                        &f_dbs_cmdc_ctx,
	                                                        MW_ANDROID_allocMemFunc,
	                                                        MW_ANDROID_freeMemFunc,
	                                                        NULL,
	                                                        NULL);
	        if (return_status!=SYSTEMUTIL_STATUS_OK)
	        {
				break;
	        }
	    }
		jsonObject = SYSTEMUTIL_JSON_Item_CreateObject(f_dbs_cmdc_ctx);

        if( jsonObject == NULL )
        {
            NLOG_ERROR("SYSTEMUTIL_JSON_Item_CreateObject -> Failed");
            break;
        }

        if(fp_text!=NULL)
		{
        	SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_TEXT",
                                    SYSTEMUTIL_JSON_Item_CreateString((const char*) fp_text,f_dbs_cmdc_ctx));
	    }
		else
		{
			SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_TEXT",
                                    SYSTEMUTIL_JSON_Item_CreateString((const char*) "",f_dbs_cmdc_ctx));
        }

		SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_START_X",
                                    SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)startX,f_dbs_cmdc_ctx));

		SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_START_Y",
                                    SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)startY,f_dbs_cmdc_ctx));

		SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_TEXT_X_OFFSET",
                                    SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)text_x_offset,f_dbs_cmdc_ctx));

		SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_TEXT_Y_OFFSET",
                                    SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)text_y_offset,f_dbs_cmdc_ctx));

		SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_WIDTH",
                                    SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)width,f_dbs_cmdc_ctx));

		SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_HEIGHT",
                                    SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)height,f_dbs_cmdc_ctx));

		SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_FG_COLOR",
                                    SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)fg_color,f_dbs_cmdc_ctx));

		SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_BG_COLOR",
                                    SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)bg_color,f_dbs_cmdc_ctx));

		SYSTEMUTIL_JSON_Object_AddItem(
                                    jsonObject,
                                    "FP_IS_SHOW",
                                    SYSTEMUTIL_JSON_Item_CreateBool(true,f_dbs_cmdc_ctx));

        if(NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(jsonObject,f_dbs_cmdc_ctx)))
        {
            NLOG_DEBUG("%s %d> Calling NSANDROID_SendMsgToCATIS msg %s", __FUNCTION__, __LINE__, pbuffer);
            MW_ANDROID_SendMsgToCATIS(pbuffer, strlen(pbuffer) + 1);
            MW_ANDROID_freeMemFunc(pbuffer);
            pbuffer = NULL;
        SYSTEMUTIL_JSON_Item_Delete(jsonObject);
        }

    } while(0);

    return;
}

#if 1
void TEST_SUBT_ANDROID_SendMsgToCATIS(void* payload, unsigned int payloadSize)
{
	MW_ANDROID_SendMsgToCATIS(payload, payloadSize);
}
#endif

}

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM

extern "C"
{
#include <xtvtypes.h>
extern    XSTATUS X48_PostDiskDetection(void);
}

extern "C" JNIEXPORT jint JNICALL Java_com_cisco_catis_middleware_service_MiddlewareService_sendMessage
    (JNIEnv *env, jobject obj, int message, jstring str)
{
    if (message == USBCONNECTED){
        const char *dirname;
        jboolean iscopy;

        dirname = env->GetStringUTFChars(str, &iscopy);

#ifndef INTERNALMEMORYRECORDING
        /* Need to free this memory when unmount is handled */

        mountpath = new char[strlen(dirname) + 1];
        memset(mountpath,'\0',strlen(mountpath));
        strcpy(mountpath, dirname);
        strcat(mountpath,"/");

        X48_PostDiskDetection();
#endif
    }
    return 0;
}
#endif

