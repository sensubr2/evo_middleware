/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Stub header for natutil.c L2 component tests.
 * Blocks heavy header dependency chains and provides minimal type
 * definitions/JNI array macros so natutil.c can be compiled as REAL
 * code (per PR #1784 review: JavaIntArrayFromCShortArray and the other
 * Java-prefixed JNI utility functions are in-scope epgengine component
 * code and must not be mocked for L2 tests).
 */

#ifndef NATUTIL_STUB_H
#define NATUTIL_STUB_H

/* Block heavy real headers not needed for this translation unit; guard
 * names for type.h/apitype.h/apigui.h/api_cmm.h/natdata.h/com_nds.h/
 * nds_comm.h/xtv1_037.h/appbase.h are reused verbatim from the proven
 * natvideoguard_stub.h/natmostvieweduserdata_stub.h family (confirmed
 * working guards in this same L2 test suite). nat.h is NOT blocked --
 * this directory's own hardcopy nat.h stub already supplies NATEXPORT/
 * NATCALL/_in_/_out_/_in_out_/JNI_OK/JNI_ERROR. natutil.h is NOT
 * blocked -- it is the real header declaring the functions under test. */
#define TYPE_H
#define APITYPE_H
#define APIGUI_H
#define _API_CMM_H_
#define _NATADATA_H_
#define _COM_NDS_H_
#define _NDS_COMM_H_
#define _XTV1_037_H_
#define _APPBASE_H_

/* nds_comm.h (included by com_nds.h) has NO include guard of its own,
 * so the _NDS_COMM_H_ define above does not block it -- it is always
 * processed for real. FEATURE_STANDARD_JNI makes its Globals-typed
 * declarations (g_mchai_gp, platform_shutdown) skip via nds_comm.h's
 * own #ifndef FEATURE_STANDARD_JNI guards, avoiding the need to define
 * a Globals type here (same convention already used by
 * natvideoguard_stub.h / natmostvieweduserdata_stub.h). */
#define FEATURE_STANDARD_JNI

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* JNI scalar/array types (jint, jbyteArray, jintArray, NatEnv, etc.) */
#include "jni.h"

#ifndef NATEXPORT
#define NATEXPORT extern
#endif
#ifndef NATCALL
#define NATCALL
#endif

typedef unsigned char UBYTE;
typedef unsigned short USHORT;
typedef unsigned long ULONG;
typedef long LONG;
typedef int BOOLEAN;
typedef int STATUS;

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned long  u32;
typedef signed   long  i32;
typedef signed   short i16;

typedef struct nds_time
{
    ULONG  mutc;
    USHORT mjd;
} NDS_TIME;

typedef unsigned char TAG;

#ifndef OK
#define OK 0
#endif
#ifndef ERROR
#define ERROR (-1)
#endif
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

/* DVB_STRING is normally declared via natdata.h (blocked above); minimal
 * layout matching natutil.c's actual field usage (dvb_charset,
 * dvb_string). */
typedef struct
{
    USHORT dvb_charset;
    UBYTE  dvb_string[256];
} DVB_STRING;

/* Charset constants normally provided via natdata.h (blocked above). */
#ifndef CHARSET_ANSI
#define CHARSET_ANSI    0
#endif
#ifndef CHARSET_UNICODE
#define CHARSET_UNICODE 1
#endif
#ifndef CHARSET_INVALID
#define CHARSET_INVALID 2
#endif
#ifndef CHARSET_GB2312
#define CHARSET_GB2312  3
#endif

/* applog.h debug macros: EPGE_DBG is already self-defined by natutil.c
 * itself (conditional on _DEBUG/WIN32); EPGE_ENTRY_DBG/EPGE_EXIT_DBG are
 * not, so provide harmless no-ops here (same convention already used by
 * natmostvieweduserdata_stub.h for this header family). */
#ifndef EPGE_ENTRY_DBG
#define EPGE_ENTRY_DBG(params)
#endif
#ifndef EPGE_EXIT_DBG
#define EPGE_EXIT_DBG(params)
#endif
#ifndef EPGE_ERROR_DBG
#define EPGE_ERROR_DBG(params)
#endif

/* JNI array/string helper macros: natutil.c is the only translation unit
 * using these, so no-op stubs here match the same "returns 0/NULL"
 * convention already used by natvideoguard_stub.h for equivalent JNI
 * array macros -- in this fake-JNI-env L2 environment there is no real
 * JVM to allocate real Java arrays/strings, so these always report "no
 * array"/"no string". This means the real JavaIntArrayFromCShortArray /
 * JavaByteArrayFromCDataArray / etc. functions always return 0 in this
 * test suite -- see epgengineTest.cpp's assertions. */
#define NAT_ALLOCATE_BYTEARRAY(env, len)              ((jbyteArray)0)
#define NAT_GET_BYTEARRAY_ELEMENTS(env, arr)          ((jbyte*)0)
#define NAT_RELEASE_BYTEARRAY_ELEMENTS(env, arr, e)   ((void)0)
#define NAT_ALLOCATE_SHORTARRAY(env, len)             ((jshortArray)0)
#define NAT_GET_SHORTARRAY_ELEMENTS(env, arr)         ((jshort*)0)
#define NAT_RELEASE_SHORTARRAY_ELEMENTS(env, arr, e)  ((void)0)
#define NAT_ALLOCATE_INTARRAY(env, len)               ((jintArray)0)
#define NAT_GET_INTARRAY_ELEMENTS(env, arr)           ((jint*)0)
#define NAT_RELEASE_INTARRAY_ELEMENTS(env, arr, e)    ((void)0)
#define NAT_GET_ARRAY_LEN(env, arr)                   ((jsize)0)
#define NAT_GET_STRING_LEN(env, str)                  ((jsize)0)
#define NAT_GET_STRING_CHARS(env, str)                ((jchar*)0)
#define NAT_RELEASE_STRING_CHARS(env, str, chars)     ((void)0)

#endif /* NATUTIL_STUB_H */
