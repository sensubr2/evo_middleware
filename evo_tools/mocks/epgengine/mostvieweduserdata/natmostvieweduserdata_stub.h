/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Stub header for mostvieweduserdata.c L1 unit tests.
 * Blocks heavy include chains and defines minimal test-time types.
 */

#ifndef NATMOSTVIEWEDUSERDATA_STUB_H
#define NATMOSTVIEWEDUSERDATA_STUB_H

/* Block heavy headers through include guards.
 * Names below are reused verbatim from the proven natvideoguard_stub.h /
 * natdiagnostics_stub.h (same header family, confirmed working guards).
 * A few headers (com_nds.h, nds_comm.h, api_ieng.h, hditype.h, api_cmm.h,
 * navitypes.h, parambagtypes.h, parambagapi.h, naviapi.h, gimtypes.h,
 * networksearch.h, system.h, remotebook.h, simonitoring.h, housekeeping.h,
 * epgads.h, dlna.h, clientdef.h, appenglog.h, statengineinit.h) are not
 * included by natvideoguard.c/natdiagnostics.c, so their guard names below
 * are best-effort guesses -- adjust if the real header's guard differs. */
#define FEATURE_STANDARD_JNI
#define _XTV1_037_H_
#define _INC_XTVTYPES
#define TYPE_H
#define APITYPE_H
#define APIGUI_H
#define APISIENQ_H_INCLUDED
#define DEVICE_H
#define APISVM_HEADER
#define _APPMGR_H
#define _NATADATA_H_
#define _COM_NDS_H_
#define _NDS_COMM_H_
#define _API_IENG_H_
#define _NAT_H_
#define _HDITYPE_H_
#define APIEVENT_H
#define API_INIT_INCLUDED
#define OFS_API_HEADER_INC
#define API_PROVISION_MANAGER_H
#define APICAGEN_H
#define _API_CMM_H_
#define API_MODEM_H_
#define _APIDLD_H
#define FFS_API_HEADER_INC
#define APICONTEXT_H
#define _LOCATOR_H_
#define _NAVITYPES_H_
#define _PARAMBAGTYPES_H_
#define _PARAMBAGAPI_H_
#define _NAVIAPI_H_
#define _MEMCFG_H_
#define _PSCLITE_NVRAM_H_
#define _STORAGE_API
#define _CLIENT_CFG_H_
#define _GIMTYPES_H_
#define _APPBASE_H_
#define _TRANSPORTSTREAM_H_
#define _SYSTEM_H_
#define _DVBSIM_H_
#define _ONSIM_H_
#define _PARENTAL_H_
#define _VIDEOGUARD_H_
#define _SIMONITORING_H_
#define _HOUSEKEEPING_H_
#define _STORAGE_H_
#define _EPG_ADS_H_
#define _DLNA_H_
#define _APPENGLOG_H_
#define NATUTIL_H
/* lpsapi_book.h, clientdef.h, and statengineinit.h are blocked here
 * (scoped only to mostvieweduserdata.c via the -include force in
 * CMakeLists.txt), NOT via the global EMPTY_HEADERS mechanism -
 * natsiMock.h's purchase.h needs lpsapi_book.h's real content
 * (LPS_PURCHASE_AUXILIARY_DATA, LPS_BOOKING_PURCHASE_INFO), so shadowing
 * any of these globally risks breaking other test files that may need
 * their real content. Confirmed real guards: _LPSAPI_BOOK_H_,
 * _CLIENT_DEF_H_, _SE_INIT_H_. */
#define _LPSAPI_BOOK_H_
#define _CLIENT_DEF_H_
#define _SE_INIT_H_
/* apicaprv.h guard confirmed via natdiagnostics_stub.h and
 * natvideoguard_stub.h (both already-confirmed-working stubs use this
 * exact guard name to block the real header). */
#define APICAPRV_H
/* networksearch.h real guard confirmed from the actual file header. */
#define _NETWORK_SEARCH_H_
/* remotebook.h real guard confirmed from the actual file header (note:
 * no trailing underscore, unlike the originally-guessed _REMOTEBOOK_H_).
 * remotebook.h itself #includes apicaprv.h, service_common.h,
 * lpsapi_common.h, lpsapi_book.h, lpsapi_remotebook.h - blocking it here
 * avoids pulling those in for mostvieweduserdata.c without affecting
 * other test files that don't include remotebook.h directly. */
#define _REMOTEBOOK_H
/* remotebookhelper.h real guard confirmed from the actual file header. */
#define _REMOTEBOOKHELPER_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef _JAVASOFT_JNI_H_
#define _JAVASOFT_JNI_H_
typedef long jint;
typedef long long jlong;
typedef unsigned char jbyte;
typedef unsigned short jchar;
typedef short jshort;
typedef float jfloat;
typedef double jdouble;
typedef unsigned char jboolean;
typedef int jsize;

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
/* NatEnv is already globally defined as "void" via add_definitions
 * (-DNatEnv=void) in tests/epgengine/CMakeLists.txt, so it must NOT be
 * redeclared here -- doing so would preprocess to "typedef JNIEnv void;"
 * which is invalid. NatEnv is used directly in function signatures
 * (e.g. "NatEnv *env") and resolves via that macro substitution. */

#ifndef JNI_OK
#define JNI_OK 0
#endif
#ifndef JNI_ERROR
#define JNI_ERROR (-1)
#endif
#ifndef JNI_TRUE
#define JNI_TRUE ((jboolean)1)
#endif
#ifndef JNI_FALSE
#define JNI_FALSE ((jboolean)0)
#endif
#endif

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

/* Basic compact typedefs needed by com_nds.h / nds_comm.h (which are
 * physically present and compiled -- their own include guards do not
 * match any macro name blocked above, so they are processed for real
 * and require these types to already be defined). Matches the same
 * definitions used by natvideoguard_stub.h / natdiagnostics_stub.h
 * for the same header family. */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned long  u32;
typedef signed   long  i32;
typedef signed   short i16;

/* TAG is used by com_nds.h (e.g. g_javaCurrentOSDArea, gMicrochaiFGArea
 * extern globals) - com_nds.h is physically processed for real (see
 * note above), so this type must be pre-defined here. */
typedef unsigned char TAG;

typedef struct nds_time
{
    ULONG  mutc;
    USHORT mjd;
} NDS_TIME;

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
#ifndef BTRUE
#define BTRUE 1
#endif
#ifndef BFALSE
#define BFALSE 0
#endif

#ifndef EPGE_NV_MAX_EPG_BUFFER_SIZE
#define EPGE_NV_MAX_EPG_BUFFER_SIZE 20
#endif

typedef struct {
    USHORT nvram_buffer_offset;
    USHORT number_of_bytes;
} EPG_NVRAM_BUFFER_INFO;

/* statengineinit.h is blocked above via the confirmed _SE_INIT_H_ guard
 * (scoped only to mostvieweduserdata.c), so this typedef is the sole
 * definition of SE_CHANNEL_LIST_TYPE for this translation unit. */
typedef enum
{
    SE_CHANNEL_LIST_TYPE_MOST_WATCHED = 0,
    SE_CHANNEL_LIST_TYPE_RECENT_WATCHED = 1
} SE_CHANNEL_LIST_TYPE;

void *APIMalloc(size_t size);
void APIFree(void *ptr);

#define EPGE_ENTRY_DBG(params)
#define EPGE_EXIT_DBG(params)
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#define EPGE_ONEWAY_RECOMMENDATIONS_DBG(params)

#endif /* NATMOSTVIEWEDUSERDATA_STUB_H */
