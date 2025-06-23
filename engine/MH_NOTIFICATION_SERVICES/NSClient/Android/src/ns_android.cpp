/* #define ENABLE_NATIVE_MSG_POST_SIMULATION */
/* #define BUILD_NS_ANDROID_AS_SEPARATE_SO_FILE */

#include <stdio.h>
#include <string.h>
#include <jni.h>
#include <android/log.h>

#ifdef ENABLE_NATIVE_MSG_POST_SIMULATION
#include <pthread.h>
#include <unistd.h>
#endif

#include "ns_android.h"
#include "type.h"
#include "ipcutil.h"
#include "tms_msg_target_ids.h"
#include "ns.h"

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

extern "C" void NSEventsListener_CB(void *, uint32_t,  uint32_t);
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
static const char* className = "com/cisco/catis/middleware/listener/MiddlewareNotificationListener";

#ifdef FEATURE_TREBLE_SUPPORT
typedef void (* HIDL_MW_EVENT_LISTENER_CB)(uint32_t func_id, char * buffer, uint32_t buffer_size);
extern "C" HIDL_MW_EVENT_LISTENER_CB NSANDROID_SendMsgToHIDLClient;
#endif /* FEATURE_TREBLE_SUPPORT */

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

void NSANDROID_SendMsgToCATIS(unsigned int event, void* payload, unsigned int payloadSize) {
    JNIEnv *env = NULL;
    jbyteArray data = NULL;
    jmethodID method = NULL;
    void *buffer = NULL;

    NLOG_ENTRY();
    NLOG_PARAM("event[%d] payload[%p] payloadSize[%d]", event, payload, payloadSize);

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

    if (0 < payloadSize) {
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
    }

    env->CallStaticVoidMethod(activityClass, method, (jint)event, data);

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

void NSEventsListener_CB(void *event_msg, uint32_t msg_size, uint32_t prv_data) {
    NS_EVENT_NOTIFY_PAYLOAD *event = (NS_EVENT_NOTIFY_PAYLOAD *)event_msg;

    NLOG_ENTRY();
    NLOG_PARAM("event_msg[%p] msg_size[%d] prv_data[0x%X]", event_msg, msg_size, prv_data);

    if (NULL != event) {
#ifdef FEATURE_TREBLE_SUPPORT
         NLOG_DEBUG("%s %d> event_ID[%d] size[%d]", __func__, __LINE__, event->function_id, event->buffer_size);

         if (NSANDROID_SendMsgToHIDLClient != NULL)
         {
            (*NSANDROID_SendMsgToHIDLClient)((uint32_t)event->function_id,(char *) event->buffer, event->buffer_size);
         }
         else
#endif /* FEATURE_TREBLE_SUPPORT */
         {
            NSANDROID_SendMsgToCATIS((unsigned int)event->function_id, (void *)event->buffer, (unsigned int)event->buffer_size);			
         }
    } else {
        NLOG_ERROR("Invalid arg(s)");
    }

    NLOG_EXIT();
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

