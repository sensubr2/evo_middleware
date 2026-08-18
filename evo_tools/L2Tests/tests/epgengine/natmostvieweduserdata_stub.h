/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Stub header for mostvieweduserdata.c L2 component tests.
 * Blocks heavy header dependency chains and provides minimal type definitions.
 */

#ifndef NATMOSTVIEWEDUSERDATA_STUB_H
#define NATMOSTVIEWEDUSERDATA_STUB_H

/* Block heavy headers through include guards. Names below are reused
 * verbatim from the proven natvideoguard_stub.h / natdiagnostics_stub.h
 * (same header family, confirmed working guards). A few headers
 * (com_nds.h, nds_comm.h, api_ieng.h, hditype.h, api_cmm.h, navitypes.h,
 * parambagtypes.h, parambagapi.h, naviapi.h, gimtypes.h, networksearch.h,
 * system.h, remotebook.h, simonitoring.h, housekeeping.h, epgads.h,
 * dlna.h, clientdef.h, appenglog.h, statengineinit.h) are not included
 * by natvideoguard.c/natdiagnostics.c, so their guard names below are
 * best-effort guesses -- adjust if the real header's guard differs. */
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
#define _DLNA_H_
#define _APPENGLOG_H_
#define NATUTIL_H
/* lpsapi_book.h, clientdef.h, and statengineinit.h real guards were
 * confirmed while fixing the equivalent L1 stub (see
 * evo_tools/mocks/epgengine/mostvieweduserdata/natmostvieweduserdata_stub.h):
 * _LPSAPI_BOOK_H_, _CLIENT_DEF_H_, _SE_INIT_H_. The previous guesses
 * here (_CLIENTDEF_H_ / _STATENGINEINIT_H_) did NOT match the real
 * guards, so clientdef.h/statengineinit.h were being compiled for real
 * and failing with "unknown type name 'APP_FONTS'" etc. */
#define _LPSAPI_BOOK_H_
#define _CLIENT_DEF_H_
#define _SE_INIT_H_
/* apicaprv.h guard confirmed via natdiagnostics_stub.h /
 * natvideoguard_stub.h (both proven-working stubs use this exact
 * guard name to block the real header). */
#define APICAPRV_H
/* networksearch.h real guard confirmed from the actual file header
 * (previous _NETWORKSEARCH_H_ guess here did not match). */
#define _NETWORK_SEARCH_H_
/* remotebook.h real guard confirmed from the actual file header (note:
 * no trailing underscore, unlike the previous _REMOTEBOOK_H_ guess). */
#define _REMOTEBOOK_H
/* remotebookhelper.h real guard confirmed from the actual file header. */
#define _REMOTEBOOKHELPER_H
/* epgads.h real guard confirmed from the actual file header (previous
 * _EPGADS_H_ guess here did not match). */
#define _EPG_ADS_H_

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* ---- JNI type definitions ---- */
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
typedef uint32_t jstring;
typedef uint32_t jarray;
typedef uint32_t jintArray;
typedef uint32_t jbyteArray;
typedef void *jmethodID;
typedef void *jfieldID;
typedef void JNIEnv;
typedef void JavaVM;
/* NOTE: Unlike the L1 stub, this file's build config has not been
 * confirmed to define NatEnv via a global add_definitions(-DNatEnv=void)
 * command-line macro. If it does (matching L1's pattern), this typedef
 * must be removed to avoid "typedef JNIEnv void;". If it does not
 * (each L2 stub relying on its own typedef, as epgengineTest.h's
 * comment about jni.h suggests), this typedef is required and correct.
 * Verify against the real tests/epgengine/CMakeLists.txt before relying
 * on this either way. */
typedef JNIEnv NatEnv;

#ifndef JNI_OK
#define JNI_OK 0
#endif
#ifndef JNI_ERROR
#define JNI_ERROR (-1)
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

#define EPGE_NV_MAX_EPG_BUFFER_SIZE 20

typedef struct {
    USHORT nvram_buffer_offset;
    USHORT number_of_bytes;
} EPG_NVRAM_BUFFER_INFO;

/* Basic compact typedefs needed by com_nds.h / nds_comm.h (their real
 * include guards do not match _COM_NDS_H_ / _NDS_COMM_H_ above, so they
 * are processed for real and require these types to already be
 * defined -- matches the same fix applied to the L1 stub). */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned long  u32;
typedef signed   long  i32;
typedef signed   short i16;

/* TAG is used by com_nds.h (e.g. g_javaCurrentOSDArea, gMicrochaiFGArea
 * extern globals), which is physically processed for real (see note
 * above). */
typedef unsigned char TAG;

typedef struct nds_time
{
    ULONG  mutc;
    USHORT mjd;
} NDS_TIME;

/* statengineinit.h is now correctly blocked above via _SE_INIT_H_, so
 * this typedef is the sole definition of SE_CHANNEL_LIST_TYPE for this
 * translation unit (matches the L1 stub fix). */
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

#endif /* NATMOSTVIEWEDUSERDATA_STUB_H */
