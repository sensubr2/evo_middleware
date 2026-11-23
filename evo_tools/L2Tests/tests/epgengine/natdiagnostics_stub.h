/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Dedicated force-include stub for natdiagnostics.c in the epgengine L2
 * test framework.  Provides minimal type definitions and blocks all heavy
 * platform/AppEngine headers so the translation unit compiles cleanly
 * against the GMock framework (AppEngineCommonMock + epgengineCommonMock).
 *
 * Based on the L1 stub at evo_tools/mocks/epgengine/diagnostics/natdiagnostics_stub.h.
 *
 * Usage (CMakeLists.txt):
 *   set_source_files_properties(natdiagnostics.c PROPERTIES
 *       COMPILE_FLAGS "-include ${CMAKE_CURRENT_SOURCE_DIR}/natdiagnostics_stub.h")
 */

#ifndef NATDIAGNOSTICS_L2_STUB_H
#define NATDIAGNOSTICS_L2_STUB_H

/* ------------------------------------------------------------------ */
/* Standard includes                                                   */
/* ------------------------------------------------------------------ */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* JNI types — include our L2 jni.h stub first so all JNI types       */
/* (jobject, jbyteArray, NatEnv, etc.) are available before any       */
/* production header is processed.                                     */
/* ------------------------------------------------------------------ */
#include "jni.h"

/* ------------------------------------------------------------------ */
/* Switch to standard-JNI mode so all JNI_*_REF types collapse to     */
/* jobject (uint32_t), eliminating the need for JNI struct definitions. */
/* ------------------------------------------------------------------ */
#define FEATURE_STANDARD_JNI

/* ------------------------------------------------------------------ */
/* Block all heavy headers via their include guards                    */
/* ------------------------------------------------------------------ */
#define TYPE_H
#define DEVICE_H
#define _XTV1_037_H_
#define _INC_XTVTYPES
#define APITYPE_H
#define APIEVENT_H
#define APISVM_HEADER
#define APIDEV_HEADER
#define _APIDLDDG_H
#define APIGUI_H
#define APISIENQ_H_INCLUDED
#define API_MODEM_H_
#define MEM_MAN_API_HEADER_INC
#define APICONTEXT_H
#define APICAGEN_H
#define APICAPRV_H
#define _APPMGR_H
#define API_INIT_INCLUDED
#define OFS_API_HEADER_INC
#define API_PROVISION_MANAGER_H
#define FFS_API_HEADER_INC
#define _LOCATOR_H_
#define _APIDLD_H
#define _MEMCFG_H_
#define _PSCLITE_NVRAM_H_
#define _STORAGE_API
#define _CLIENT_CFG_H_
#define _APPBASE_H_
#define _PARENTAL_H_
#define _VIDEOGUARD_H_
#define _TRANSPORTSTREAM_H_
#define _STORAGE_H_
#define _DVBSIM_H_
#define _STREAM_H_
#define STREAM_INCLUDED
#define STREAMSTATE_INCLUDED
#define FAVOURITES_INCLUDED
#define _ONSIM_H_
#define _EIT_SCH_SCAN_STORE_H_
#define _GIRGIT_H
#define _DCSSPRGM_H_
#define _NATADATA_H_
#define _NAT_H_
#define AVCODEC_JNI_H
#define _NAT_LOCATOR_H_
#define NATUTIL_H
#define _NAT_HD_H_
#define _NAT_TRANSPORTSTREAM_H_
#define _CHANNEL_SEGMENTATION_H_
#define _MEMTRACER_H_

/* ------------------------------------------------------------------ */
/* Generic helper macros                                               */
/* ------------------------------------------------------------------ */
#ifndef NULL
#define NULL ((void*)0)
#endif

#define TRUE  1
#define FALSE 0
#define NULLVAL 0
#define OK    ((STATUS)0)
#define ERROR ((STATUS)(-1))

#ifndef JNI_OK
#define JNI_OK    (0)
#endif
#ifndef JNI_ERROR
#define JNI_ERROR (-1)
#endif

#define _in_
#define _out_
#define _in_out_

/* ------------------------------------------------------------------ */
/* Basic platform types (from blocked type.h / device.h)              */
/* ------------------------------------------------------------------ */
typedef unsigned char  UBYTE;
typedef unsigned short USHORT;
typedef unsigned long  ULONG;
typedef long           LONG;
typedef unsigned int   UINT;
typedef int            INT;
typedef USHORT         STATUS;

typedef enum { BFALSE = 0, BTRUE = 1 } BOOLEAN;

typedef unsigned long  DEVICE_NO;
typedef USHORT         CONTEXT_ID;

/* Needed by unguarded code */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned long  u32;
typedef signed   long  i32;
typedef signed   short i16;

/* ------------------------------------------------------------------ */
/* NAT abstractions                                                    */
/* ------------------------------------------------------------------ */
typedef void        *NAT_METHOD;
typedef jclass       NAT_CLASSREF;
/* With FEATURE_STANDARD_JNI, reference types collapse to jobject */
typedef jobject      NAT_INT_OBJREF;

/* ------------------------------------------------------------------ */
/* Delivery descriptor types (needed for DELIVERY_DESC / DLD_FDCA_INFO) */
/* from blocked apitype.h                                              */
/* ------------------------------------------------------------------ */

#define IPV6_ADDRESS_LENGTH (16)

typedef struct {
    UBYTE type;
    union { ULONG IPv4_Address; } address;
} IPADDRESS_STUB;

typedef struct {
    UBYTE address_type;
    union {
        IPADDRESS_STUB ip_address;
    } address;
} IP_DELIVERY;

typedef struct { u32 _d; } SATELLITE_DELIVERY;
typedef struct { u32 _d; } CABLE_DELIVERY;
typedef struct { u32 _d; } TERRESTRIAL_DELIVERY;
typedef struct { u32 _d; } T2_TERRESTRIAL_DELIVERY;
typedef struct { u32 _d; } ATSC_TERRESTRIAL_DELIVERY;
typedef struct { u32 _d; } ANALOGUE_CABLE_DELIVERY;
typedef struct { u32 _d; } ISDB_TERRESTRIAL_BRAZIL_DELIVERY;

typedef struct {
    UBYTE tag;
    union {
        SATELLITE_DELIVERY              satellite;
        CABLE_DELIVERY                  cable;
        TERRESTRIAL_DELIVERY            terrestrial;
        ATSC_TERRESTRIAL_DELIVERY       atsc_terrestrial_delivery;
        ANALOGUE_CABLE_DELIVERY         analogue_cable;
        IP_DELIVERY                     ip;
        T2_TERRESTRIAL_DELIVERY         t2_terrestrial;
        ISDB_TERRESTRIAL_BRAZIL_DELIVERY isdb_tb_delivery;
    } network;
} DELIVERY_DESC;

typedef struct {
    union {
        DELIVERY_DESC delivery_desc;
    } fdca;
} DLD_FDCA_INFO;

/* Delivery tag constants (from apisvm.h) */
#define SATELLITE_DELIVERY_TAG      (0x0)
#define CABLE_DELIVERY_TAG          (0x1)
#define TERRESTRIAL_DELIVERY_TAG    (0x3)
#define IP_DELIVERY_TAG             (0x5)
#define T2_TERRESTRIAL_DELIVERY_TAG (0x7)

/* SRC_TYPE_FOR_FDCA_INFO enum (from apitype.h) */
typedef enum {
    FDCA_INFO_FROM_NVRAM         = 0,
    FDCA_INFO_FROM_FLASH_HEADER
} SRC_TYPE_FOR_FDCA_INFO;

/* USB_GSM_CONFIG_TYPE (from apimodem.h, used in diagnostics.h) */
typedef enum {
    USB_GSM_APN = 0,
    USB_GSM_USERNAME,
    USB_GSM_PASSWORD,
    USB_GSM_DIAL_STRING
} USB_GSM_CONFIG_TYPE;

/* SOURCE_CONNECTION_TYPE (from apisvm.h, used in diagnostics.h) */
typedef enum {
    SOURCE_CONNECTION_TYPE_SATELLITE = 0,
    SOURCE_CONNECTION_TYPE_CABLE,
    SOURCE_CONNECTION_TYPE_TERRESTRIAL,
    SOURCE_CONNECTION_TYPE_IP
} SOURCE_CONNECTION_TYPE;

/* FRONTEND_TYPE (from apisvm.h, used in diagnostics.h function params) */
typedef enum {
    FRONTEND_TYPE_SATELLITE = 0,
    FRONTEND_TYPE_CABLE,
    FRONTEND_TYPE_TERRESTRIAL,
    FRONTEND_TYPE_IP,
    FRONTEND_TYPE_NONE
} FRONTEND_TYPE;

/* TUNING_STATUS (from transportstream.h, used in diagnostics.h) */
typedef enum {
    TUNING_STATUS_LOCKED                    = 0,
    TUNING_STATUS_NOT_LOCKED                = 1,
    TUNING_STATUS_SERVICE_UNAVAILABLE       = 2,
    TUNING_STATUS_SERVICE_RUNNING           = 3,
    TUNING_STATUS_NOT_AVAILABLE             = 4,
    TUNING_STATUS_TS_ID_MISMATCH            = 5,
    TUNING_STATUS_TUNING_ALT_FREQ           = 6,
    TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT = 7,
    TUNING_STATUS_PMT_PID_UNAVAILABLE       = 8,
    TUNING_STATUS_TUNER_NON_EXISTENT        = 9
} TUNING_STATUS;

/* OPERATING_MODES / SIGNAL_LOCK_INFO (from transportstream.h) — required
 * before fpmonitor.h is processed: diagnostics.h -> fpmonitor.h uses these
 * types in FP_MONITOR_EVENT_PAYLOAD (union), even though this translation
 * unit does not itself set FEATURE_FP_MONITORING. */
typedef enum {
    NORMAL_MODE = 0,
    STANDBY_MODE,
    SHUTDOWN_MODE,
    PASSIVE_STANDBY_MODE
} OPERATING_MODES;

typedef struct {
    TUNING_STATUS tuning_status;
    USHORT        context_id;
} SIGNAL_LOCK_INFO;

/* RF_STRENGTH_CAPABILITY (from apisvm.h, used in diagnostics.h) */
typedef struct {
    USHORT signal_strength_min;
    USHORT signal_strength_max;
} RF_STRENGTH_CAPABILITY;

/* TUNER_STATUS — only used as pointer param in diagnostics.h declaration */
typedef struct _TUNER_STATUS TUNER_STATUS;

/* CORE_ABR_DIAGNOSTIC_INFO (from apisvm.h, used in diagnostics.h) */
#define CORE_MAX_ABR_SUB_CHANNELS (32)
typedef struct {
    ULONG buffer_level_in_bytes;
    ULONG buffer_duration_in_milli;
    ULONG observed_bitrate;
    ULONG downloaded_chunk_no;
    ULONG decoded_chunk_no;
    ULONG downloaded_chunk_size;
    ULONG decoded_chunk_size;
    ULONG downloaded_chunk_bitrate;
    ULONG decoded_chunk_bitrate;
    ULONG sub_chunnel_list_kbps[CORE_MAX_ABR_SUB_CHANNELS];
    ULONG actual_sub_channels_num;
} CORE_ABR_DIAGNOSTIC_INFO;

/* LOCATOR stub (zero-initializable; field access is guarded) */
typedef struct {
    int loc_type;
    union { int srv_ref; int linkage_id; } loc;
} LOCATOR;

/* NVRAM_CORRUPTION_INFO (from storage_api.h, used directly by natdiagnostics.c) */
typedef struct {
    UBYTE  _inuse_and_checksum;
    USHORT date;
    USHORT counter;
} NVRAM_CORRUPTION_INFO;

/* STORAGE_ODU_REPROGRAM_INFO (from storage_api.h, used by natdiagnostics.c) */
typedef struct {
    UBYTE dcss_data_version;
    UBYTE odu_vendor_type;
    UBYTE dcss_last_successful_stage_version;
} STORAGE_ODU_REPROGRAM_INFO;

/* HDMI_CEC_DIAGS — must be defined BEFORE diagnostics.h is processed    */
/* (diagnostics.h line 975: ENGAPIGetHDMICECDiagInfo uses this type)      */
struct hdmi_cec_diags {
    ULONG cec_opcode;
    ULONG cec_write_error_status;
};
typedef struct hdmi_cec_diags HDMI_CEC_DIAGS;

/* DLD_MAX_ERR_COMMENT (from apidlddg.h, used by diagnostics.h line 278) */
#define DLD_MAX_ERR_COMMENT (30)

/* CA_STB_MAX_DATA_LENGTH (from apicagen.h, used by natdiagnostics.h) */
#define CA_STB_MAX_DATA_LENGTH (128)

/* REMOTE_DEVICE_NAME_MAX_LENGTH (from apisvm.h, used by natdiagnostics.c) */
#define REMOTE_DEVICE_NAME_MAX_LENGTH (64)

/* MAX_CLIENTS_SUPPORTED (used by ENGAPIStreamGetStreamingClientList caller) */
#define MAX_CLIENTS_SUPPORTED (10)

/* CS_DIAGNOSTICS_INFO (from channelsegmentation.h, which is blocked above);
 * needed by NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo, gated
 * by FEATURE_CHANNEL_SEGMENTATION. Mirrors evo_tools/mocks/epgengine/
 * diagnostics/natdiagnostics_stub.h (already proven in L1Tests). */
#ifndef EPGE_NV_MAX_CS_APPLICABLE_PROFILES
#define EPGE_NV_MAX_CS_APPLICABLE_PROFILES (10)
#endif
#define CS_MAX_FILE_NAME_SIZE (50)
typedef struct {
    USHORT profile_version;
    UBYTE  profile_file_name[CS_MAX_FILE_NAME_SIZE + 1];
    USHORT campaign_version;
    UBYTE  campaign_file_name[CS_MAX_FILE_NAME_SIZE + 1];
    UBYTE  schema_version;
    UBYTE  num_profile;
    UBYTE  applicable_profiles[EPGE_NV_MAX_CS_APPLICABLE_PROFILES];
} CS_DIAGNOSTICS_INFO;

/* Scan type constants (from AppEngine onsim.h) */
#define SCAN_TYPE_SERVICE (0)
#define SCAN_TYPE_EIT     (1)

/* JNI transponder tag constants (from blocked nattransportstream.h) */
#define JNI_SATELLITE_TRANSPONDER        (0)
#define JNI_CABLE_TRANSPONDER            (1)
#define JNI_TERRESTRIAL_TRANSPONDER      (2)
#define JNI_IP_TRANSPONDER               (5)
#define JNI_TERRESTRIAL2_TRANSPONDER     (7)
#define JNI_ATSC_TERRESTRIAL_TRANSPONDER (9)

/* NAT signature macro */
#define NAT_SIG_JSTRING "Ljava/lang/String;"

/* ------------------------------------------------------------------ */
/* NAT_SET_INT/NAT_SET_OBJECT write capture — records every field       */
/* written through these macros (keyed by field name) so the success-  */
/* path test can assert the actual serialised values instead of only   */
/* the JNI_OK return status. Exposed to the test fixture via            */
/* NATDIAGNOSTICS_TestGetCapturedInt/NATDIAGNOSTICS_TestGetCapturedObject
 * (declared in epgengineTest.h). Scoped to this force-included header, */
/* so it only affects natdiagnostics.c's own translation unit.          */
/* ------------------------------------------------------------------ */
#define NAT_CAPTURE_MAX_FIELDS (16)

typedef struct {
    const char *field_name;
    long        int_value;
    jobject     obj_value;
} NAT_CAPTURED_FIELD;

static NAT_CAPTURED_FIELD g_natCapturedFields[NAT_CAPTURE_MAX_FIELDS];
static int g_natCapturedFieldCount = 0;

static void NAT_CaptureField(const char *field_name, long int_value, jobject obj_value)
{
    if (g_natCapturedFieldCount < NAT_CAPTURE_MAX_FIELDS)
    {
        g_natCapturedFields[g_natCapturedFieldCount].field_name = field_name;
        g_natCapturedFields[g_natCapturedFieldCount].int_value = int_value;
        g_natCapturedFields[g_natCapturedFieldCount].obj_value = obj_value;
        g_natCapturedFieldCount++;
    }
}

long NATDIAGNOSTICS_TestGetCapturedInt(const char *field_name)
{
    int i;
    for (i = g_natCapturedFieldCount - 1; i >= 0; i--)
    {
        if (strcmp(g_natCapturedFields[i].field_name, field_name) == 0)
        {
            return g_natCapturedFields[i].int_value;
        }
    }
    return -1;
}

jobject NATDIAGNOSTICS_TestGetCapturedObject(const char *field_name)
{
    int i;
    for (i = g_natCapturedFieldCount - 1; i >= 0; i--)
    {
        if (strcmp(g_natCapturedFields[i].field_name, field_name) == 0)
        {
            return g_natCapturedFields[i].obj_value;
        }
    }
    return (jobject)0;
}

void NATDIAGNOSTICS_TestResetCapturedFields(void)
{
    g_natCapturedFieldCount = 0;
}

/* ------------------------------------------------------------------ */
/* NAT macro definitions — all no-ops in L2 test context              */
/* ------------------------------------------------------------------ */
#define NAT_GET_OBJREF(env, obj) \
    ((jobject)(uintptr_t)(obj))

#define NAT_SET_LONG_FROM_CINT(env, ref, field, value) \
    ((void)(ref), (void)(value))

#define NAT_SET_BOOLEAN(e, r, f, v)            ((void)(e),(void)(r),(void)(v))
#define NAT_SET_INT(e, r, f, v) \
    ((void)(e), (void)(r), NAT_CaptureField(#f, (long)(v), (jobject)0))
#define NAT_SET_LONG(e, r, f, v)               ((void)(e),(void)(r),(void)(v))
#define NAT_SET_OBJECT(e, r, f, s, v) \
    ((void)(e), (void)(r), (void)(s), NAT_CaptureField(#f, 0L, (jobject)(uintptr_t)(v)))
#define NAT_GET_OBJECT(e, r, f, s)             ((jobject)0)
#define NAT_GET_INT(e, r, f)                   (0)
#define NAT_GET_ARRAY_LEN(e, a)                (0)
#define NAT_ALLOCATE_INTARRAY(e, n)            ((jarray)0)
#define NAT_GET_INTARRAY_ELEMENTS(e, a)        ((jint *)0)
#define NAT_RELEASE_INTARRAY_ELEMENTS(e,a,b)   ((void)0)
#define NAT_GET_OBJECTARRAY_ELEMENT(e,a,b)     ((jobject)0)
#define NAT_SET_OBJECTARRAY_ELEMENT(e,a,i,v)   ((void)0)
#define NAT_GET_METHOD(e,c,i,n,s)             ((jmethodID)0)
#define NAT_GET_OBJCLASSREF(e, o)              ((jclass)0)
#define NAT_SET_PERSIST_OBJECT(e, o)           ((void)0)
#define NAT_CLEAR_PERSIST_OBJECT(e, o)         ((void)0)
#define NAT_SET_LONG_VAL(ref, hi, lo)          ((void)0)
/* NAT_SET_LONG_HI/LO are called with 2 args in some translation units and
 * 4 args in others — use variadic macros so both call-sites compile. */
#define NAT_SET_LONG_HI(...)                  ((void)0)
#define NAT_SET_LONG_LO(...)                  ((void)0)
#define CALL_VOID_METHOD_NPARAMS(e,m,o,fl,n,...) ((void)0)

/* ------------------------------------------------------------------ */
/* External function declarations (C linkage)                          */
/* All of these are provided as GMock bridge functions in              */
/* epgengineCommonMock.cpp.                                            */
/* ------------------------------------------------------------------ */
#ifdef __cplusplus
extern "C" {
#endif

/* Java helper functions (from blocked natutil.h, bridged by epgengineCommonMock) */
extern jbyteArray  JavaByteArrayFromCByteArray(NatEnv *env, UBYTE *arr);
extern jbyteArray  JavaByteArrayFromCDataArray(NatEnv *env, UBYTE *arr, ULONG len);
extern jstring     JavaStringFromCByteArray(NatEnv *env, UBYTE *arr);
extern jstring     JavaStringFromCDataArray(NatEnv *env, UBYTE *arr, ULONG len);
extern jshortArray JavaShortArrayFromCUByteArray(NatEnv *env, UBYTE *arr, USHORT len);
extern jshortArray JavaShortArrayFromCShortArray(NatEnv *env, USHORT *arr, USHORT len);
extern void        JavaStringToCUBYTEArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len);
extern void        JavaByteArrayToCUBYTEArray(NatEnv *env, jbyteArray javaByteArray, UBYTE *cPtr, USHORT max_len);

/* NATLOCATOR functions (from blocked natlocator.h, bridged by epgengineCommonMock) */
extern STATUS NATLOCATOR_DeSerialiseLocatorToEngineLocator(
    NatEnv *env, jobject jobj, LOCATOR *loc);
extern STATUS NATLOCATOR_SerialiseLocatorFromEngineLocator(
    NatEnv *env, jobject jobj, LOCATOR *loc);

/* Delivery serialise functions (from blocked nattransportstream.h,
 * bridged by epgengineCommonMock) */
extern STATUS SerialiseSatelliteDelivery(NatEnv *env, jobject jobj,
                                         SATELLITE_DELIVERY *p_sat);
extern STATUS SerialiseCableDelivery(NatEnv *env, jobject jobj,
                                     CABLE_DELIVERY *p_cab);
extern STATUS SerialiseIPDeliveryFromIPDelObj(NatEnv *env, jobject jobj,
                                              IP_DELIVERY *p_ip);
extern STATUS SerialiseTerrestrialDelivery(NatEnv *env, jobject jobj,
                                           TERRESTRIAL_DELIVERY *p_ter);
extern STATUS SerialiseTerrestrial2Delivery(NatEnv *env, jobject jobj,
                                            T2_TERRESTRIAL_DELIVERY *p_t2);

/* NVRAM corruption info accessor (bridged by core_4_0CommonMock/epgengineCommonMock) */
extern STATUS ENGAPIStorageGetNvramCorruptionInfo(NVRAM_CORRUPTION_INFO *p_corruption_info);

/* Channel segmentation diagnostics accessor (bridged by AppEngineCommonMock,
 * which already mocks this as ENGAPICSGetDiagnosticsInfo(void *diagnostics);
 * the "void *" vs "CS_DIAGNOSTICS_INFO *" signature mismatch across TUs is
 * safe since both are pointer types and the symbol is extern "C" (no name
 * mangling)). */
extern STATUS ENGAPICSGetDiagnosticsInfo(CS_DIAGNOSTICS_INFO *diagnostics);

#ifdef __cplusplus
}
#endif

#endif /* NATDIAGNOSTICS_L2_STUB_H */
