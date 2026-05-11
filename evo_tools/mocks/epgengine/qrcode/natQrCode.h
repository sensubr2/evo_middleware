/*
 * Copyright (c) Synamedia Limited 2025
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 * This header provides all definitions needed to compile natqrcode.c for L1 testing.
 */

#ifndef NATQRCODE_STUB_H
#define NATQRCODE_STUB_H

/* Standard includes */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Define this to prevent vm_defs.h from being included */
#define FEATURE_STANDARD_JNI

/* Define this to avoid actual headers include*/
#define TYPE_H
#define DEVICE_H_
#define _XTV1_037_H_
#define _INC_XTVTYPES
#define APITYPE_H
#define APIEVENT_H
#define APISVM_HEADER
#define APIDEV_HEADER
#define _NAT_H_
#define APIGUI_H
#define __API_DVCI_H__
#define __NATDAVINCI_H__
#define NDS_COMM_H
#define NATUTIL_H
#define _NATADATA_H_
#define _NAT_QR_CODE_H_

/*
 * Keep no-op stubs for the logging macros used by natqrcode.c.
 * The build picks up the stub applog.h from the L1 test include path.
 */
#define EPGE_ENTRY_DBG(params)  do { } while (0)
#define EPGE_EXIT_DBG(params)   do { } while (0)
#define EPGE_ERROR_DBG(params)  do { } while (0)

/* Function name mappings - map test names to actual JNI names */
#define NATQRCODE_natRequestQRCode \
    Java_com_nds_core_util_QRCodeRequestProcessor_natRequestQRCode

#define NATQRCODE_natAddQRCodeListener \
    Java_com_nds_core_util_QRCodeRequestProcessor_natAddQRCodeListener

#define NATQRCODE_natGetNativeCanvasReference \
    Java_com_nds_core_util_QRCodeRequestProcessor_natGetNativeCanvasReference

/* Generic macros definiitons*/
#define TRUE                                1
#define FALSE                               0
#ifndef NULL
#define NULL                                ((void*)0)
#endif
#define NULLVAL                             0
#define OK                                  0
#define ERROR                               (-1)

/* define these to nothing */
#define _in_
#define _out_

/* JNI specific macros - only define if not already defined by real jni.h */
#ifndef JNI_OK
#define JNI_OK                              0
#endif
#ifndef JNI_ERROR
#define JNI_ERROR                           (-1)
#endif

/* QR Code specific constants */
#define MAX_NUM_QR_CODE_TYPES               8
#define QR_CODE_REQ_TYPE_UNDEFINED          0
#define MCErrGrp_nds                        0x1000
#define NAT_EXCEPTION_ILLEGALARGS           1
#define ERR_DAVINCI_BADPARAM                0x100

/* JNI Macros - based on engine/epgengine/Native/code/dc_utils/stdvm/natdata_std.h */
#define NAT_GET_ARRAY_LEN(env, arr)                                NatGetArrayLen(env, (jarray)(arr))
#define NAT_GET_BYTEARRAY_ELEMENTS(env, arr)                       NatGetByteArrayElements(env, arr)
#define NAT_RELEASE_BYTEARRAY_ELEMENTS(env, arr, ptr)              NatReleaseByteArrayElements(env, arr, ptr)
#define NAT_GET_OBJCLASSREF(env, obj)                              NatGetObjClass(env, obj)
#define NAT_GET_METHOD(env, cls, idx, name, sig)                   NatGetMethodID(env, (jclass)(cls), name, sig)
#define NAT_SET_PERSIST_OBJECT(env, obj)                           NatSetPersistObject(env, obj)
#define NAT_CLEAR_PERSIST_OBJECT(env, obj)                         NatClearPersistObject(env, obj)
#define CALL_VOID_METHOD_NPARAMS(env, meth, obj, flags, num, ...)  \
    do { (void)(env); (void)(meth); (void)(obj); } while(0)
#define GET_JNI_CANVAS_OBJPTR(obj, varname)                        JNICanvas *varname = (JNICanvas*)obj
#define IF_JNI_CANVAS_INVALID(ref)                                 if(0)
#define GET_DAVINCI_CANVAS_REF(ref)                                (*((DavinciCanvas**)&davinciCanvas))
#define NAT_SIGNAL_EXCEPTION(env, classname, message, errorval)    NatSignalException(env, classname, message)


typedef enum {
    BTRUE = 1,
    BFALSE = 0
} BOOLEAN;

/* Basic types */
typedef unsigned char UBYTE;
typedef unsigned char u8;
typedef unsigned short USHORT;
typedef unsigned short u16;
typedef unsigned long ULONG;
typedef unsigned long u32;
typedef signed long i32;
typedef USHORT STATUS;
typedef signed short i16;

/* JNI types - define locally to avoid conflicts with real jni.h */
typedef u32 jobject;
typedef u32 jclass;
typedef u32 jstring;
typedef u32 jobjectArray;
typedef long int jint;
typedef long long jlong;
typedef u8 jbyte;
typedef u16 jchar;
typedef u32 jbyteArray;
typedef jint jsize;
typedef unsigned char jboolean;
typedef void JNIEnv;
typedef void* jarray;
typedef void* jmethodID;


/* VM Engine types */
typedef struct _globals Globals;
typedef int MCError;
struct Class {
    int first_method_index;
};

/* NDS Time Structure  for days & seconds */
typedef struct nds_time
{
    ULONG   mutc;
    USHORT  mjd;
}NDS_TIME;

typedef struct Class Class;
typedef Class* NAT_CLASSREF;
typedef void* NAT_METHOD;

/* Graphics types */
typedef struct tagDavinciCanvas DavinciCanvas;
typedef struct _tagJNICanvas JNICanvas;

typedef void (*QRCodeBMResponseHandler)(USHORT, USHORT, ULONG);

/* Buffer for JNI */
static unsigned char _nat_stub_buffer[1024] = {0};
static DavinciCanvas *davinciCanvas;

/* JNI Helper Function Declarations - implemented/mocked in tests */
#ifdef __cplusplus
extern "C" {
#endif

extern jsize NatGetArrayLen(JNIEnv *env, jarray field);
extern jbyte* NatGetByteArrayElements(JNIEnv *env, jbyteArray field);
extern void NatReleaseByteArrayElements(JNIEnv* env, jbyteArray obj, jbyte* array_elements);
extern jclass NatGetObjClass(JNIEnv *env, jobject obj);
extern jmethodID NatGetMethodID(JNIEnv *env, jclass cls, const char *methodName, const char *methodSig);
extern jobject NatSetPersistObject(JNIEnv *env, jobject obj2persist);
extern void NatClearPersistObject(JNIEnv *env, jobject persisted_obj);
extern jint NatSignalException(JNIEnv *env, const char *classname, const char *message);

#ifdef __cplusplus
}
#endif

/* External APIs */
extern STATUS ENGAPIRequestQRCode(_in_ USHORT, _in_ UBYTE*, _in_ USHORT);
extern void ENGAPIRegisterQRCodeBMResponseHandler(_in_ QRCodeBMResponseHandler, USHORT);
extern void ENGAPIdRegisterQRCodeBMResponseHandler(_in_ QRCodeBMResponseHandler, USHORT);
extern STATUS APIDavinci_DestroyCanvas(DavinciCanvas **);
extern void signal_exception(Globals *, i16, MCError);
extern void com_nds_core_QRCodeResponse_shutdown(USHORT requestType);

#endif /* NATQRCODE_STUB_H */
