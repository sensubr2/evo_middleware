/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#ifndef _JAVASOFT_JNI_H_
#define _JAVASOFT_JNI_H_

#include <stdint.h>

typedef long            jint;
typedef long long       jlong;
typedef unsigned char   jbyte;
typedef unsigned short  jchar;
typedef short           jshort;
typedef float           jfloat;
typedef double          jdouble;
typedef unsigned char   jboolean;
typedef int             jsize;

typedef uint32_t jobject;
typedef uint32_t jclass;
typedef uint32_t jthrowable;
typedef uint32_t jstring;
typedef uint32_t jarray;
typedef uint32_t jbooleanArray;
typedef uint32_t jbyteArray;
typedef uint32_t jcharArray;
typedef uint32_t jshortArray;
typedef uint32_t jintArray;
typedef uint32_t jlongArray;
typedef uint32_t jfloatArray;
typedef uint32_t jdoubleArray;
typedef uint32_t jobjectArray;
typedef void *jmethodID;
typedef void *jfieldID;
typedef void JNIEnv;
typedef void JavaVM;
typedef JNIEnv NatEnv;

#ifndef JNI_OK
#define JNI_OK    (0)
#endif
#ifndef JNI_ERROR
#define JNI_ERROR (-1)
#endif
#ifndef JNI_TRUE
#define JNI_TRUE  ((jboolean)1)
#endif
#ifndef JNI_FALSE
#define JNI_FALSE ((jboolean)0)
#endif

#endif /* _JAVASOFT_JNI_H_ */
