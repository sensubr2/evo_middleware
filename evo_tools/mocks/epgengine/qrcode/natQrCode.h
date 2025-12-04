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
#define _JAVASOFT_JNI_H_
#define NATUTIL_H
#define _NATADATA_H_
#define _NAT_QR_CODE_H_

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

/* JNI specific macros */
#define JNI_OK                              0
#define JNI_ERROR                           (-1)
#define JNI_TRUE                            1
#define JNI_FALSE                           0

#define MCErrGrp_nds                        0x1000
#define NAT_EXCEPTION_ILLEGALARGS           1
#define ERR_DAVINCI_BADPARAM                0x100
/* QR Code */
#define MAX_NUM_QR_CODE_TYPES               8
#define QR_CODE_REQ_TYPE_UNDEFINED          0

/* JNI Macros */
#define NAT_GET_ARRAY_LEN(env, arr)                                ((jsize)100)
#define NAT_GET_BYTEARRAY_ELEMENTS(env, arr)                       (_nat_stub_buffer)
#define NAT_RELEASE_BYTEARRAY_ELEMENTS(env, arr, ptr)              ((void)0)
#define NAT_GET_OBJCLASSREF(env, obj)                              ((NAT_CLASSREF)((void*)0x1234))
#define NAT_GET_METHOD(env, cls, idx, name, sig)                   ((NAT_METHOD)0x5678)
#define NAT_SET_PERSIST_OBJECT(env, obj)                           (obj)
#define NAT_CLEAR_PERSIST_OBJECT(env, obj)                         ((void)0)
#define CALL_VOID_METHOD_NPARAMS(env, meth, obj, flags, num, ...)  ((void)0)
#define GET_JNI_CANVAS_OBJPTR(obj, varname) JNICanvas *varname   = (JNICanvas*)obj
#define IF_JNI_CANVAS_INVALID(ref)                                  if(0)
#define GET_DAVINCI_CANVAS_REF(ref)                                 (*((DavinciCanvas**)&davinciCanvas))
#define NAT_SIGNAL_EXCEPTION(env, classname, message, errorval) \
    signal_exception((Globals*)env, (i16)classname, (MCError)errorval)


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


/* JNI types */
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

/* External APIs */
extern STATUS ENGAPIRequestQRCode(_in_ USHORT, _in_ UBYTE*, _in_ USHORT);
extern void ENGAPIRegisterQRCodeBMResponseHandler(_in_ QRCodeBMResponseHandler, USHORT);
extern void ENGAPIdRegisterQRCodeBMResponseHandler(_in_ QRCodeBMResponseHandler, USHORT);
extern STATUS APIDavinci_DestroyCanvas(DavinciCanvas **);
extern void signal_exception(Globals *, i16, MCError);
extern void com_nds_core_QRCodeResponse_shutdown(USHORT requestType);

#endif /* NATQRCODE_STUB_H */
