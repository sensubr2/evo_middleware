/*
 * Copyright (c) Synamedia Limited 2025
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Stub header for natdiagnostics.c L1 testing.
 * Provides minimal type definitions and blocks all heavy headers so
 * the translation unit compiles cleanly.  Only NATDIAGNOSTICS_natGetHDMICECDiagInfo
 * is exercised by the tests; all other functions compile but are never called.
 */

#ifndef NATDIAGNOSTICS_STUB_H
#define NATDIAGNOSTICS_STUB_H

/* ------------------------------------------------------------------ */
/* Standard includes                                                   */
/* ------------------------------------------------------------------ */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Switch to standard-JNI mode so jlong is a simple scalar             */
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
#define _FPMONITOR_H_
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

/* TRUE/FALSE kept for legacy code compatibility but cast to int to avoid
 * strict type warnings. Use BTRUE/BFALSE for BOOLEAN enum values. */
#define TRUE  ((int)1)
#define FALSE ((int)0)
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
/* Basic platform types (from blocked type.h / device.h)               */
/* ------------------------------------------------------------------ */
typedef unsigned char  UBYTE;
typedef unsigned short USHORT;
typedef unsigned long  ULONG;
typedef long           LONG;
typedef USHORT         STATUS;

typedef enum { BFALSE = 0, BTRUE = 1 } BOOLEAN;

/* Needed by some unguarded code */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned long  u32;
typedef signed   long  i32;
typedef signed   short i16;

/* ------------------------------------------------------------------ */
/* JNI types (define before diagnostics.h / natdiagnostics.h)          */
/* ------------------------------------------------------------------ */
typedef u32          jobject;
typedef u32          jclass;
typedef u32          jstring;
typedef u32          jbyteArray;
typedef u32          jshortArray;
typedef u32          jobjectArray;
typedef u32          jintArray;
typedef long         jint;
typedef long long    jlong;
typedef u8           jbyte;
typedef u16          jchar;
typedef u8           jboolean;
typedef void        *jarray;
typedef void        *jmethodID;
typedef int          jsize;

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
#include "subscribermanagement.h"
#endif

/* NAT abstractions */
typedef void        *NAT_METHOD;
typedef jclass       NAT_CLASSREF;
/* With FEATURE_STANDARD_JNI, reference types collapse to jobject */
typedef jobject      NAT_INT_OBJREF;

/* ------------------------------------------------------------------ */
/* Delivery descriptor types (needed for DELIVERY_DESC / DLD_FDCA_INFO) */
/* ------------------------------------------------------------------ */

/* Minimal IP address, with enough fields for field access */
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
#define SATELLITE_DELIVERY_TAG           (0x0)
#define CABLE_DELIVERY_TAG               (0x1)
#define TERRESTRIAL_DELIVERY_TAG         (0x3)
#define IP_DELIVERY_TAG                  (0x5)
#define T2_TERRESTRIAL_DELIVERY_TAG      (0x7)

/* SRC_TYPE_FOR_FDCA_INFO enum (from apitype.h) */
typedef enum {
    FDCA_INFO_FROM_NVRAM         = 0,
    FDCA_INFO_FROM_FLASH_HEADER
} SRC_TYPE_FOR_FDCA_INFO;

/* USB_GSM_CONFIG_TYPE (from apitype.h, used in diagnostics.h) */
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

/* FRONTEND_TYPE (from apisvm.h) */
typedef enum {
    FRONTEND_TYPE_SATELLITE = 0,
    FRONTEND_TYPE_CABLE,
    FRONTEND_TYPE_TERRESTRIAL,
    FRONTEND_TYPE_IP,
    FRONTEND_TYPE_NONE
} FRONTEND_TYPE;

/* DEVICE_NO (from type.h) */
typedef unsigned long DEVICE_NO;

/* TUNING_STATUS (from transportstream.h) */
typedef enum {
    TUNING_STATUS_LOCKED                 = 0,
    TUNING_STATUS_NOT_LOCKED             = 1,
    TUNING_STATUS_SERVICE_UNAVAILABLE    = 2,
    TUNING_STATUS_SERVICE_RUNNING        = 3,
    TUNING_STATUS_NOT_AVAILABLE          = 4,
    TUNING_STATUS_TS_ID_MISMATCH         = 5,
    TUNING_STATUS_TUNING_ALT_FREQ        = 6,
    TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT = 7,
    TUNING_STATUS_PMT_PID_UNAVAILABLE    = 8,
    TUNING_STATUS_TUNER_NON_EXISTENT     = 9
} TUNING_STATUS;

/* OPERATING_MODES (from apisvm.h) */
typedef enum operating_modes
{
    NORMAL_MODE          = 0,
    STANDBY_MODE         = 1,
    SHUTDOWN_MODE        = 2,
    PASSIVE_STANDBY_MODE = 3
} OPERATING_MODES;

/* SIGNAL_LOCK_INFO (from transportstream.h) */
typedef struct _SIGNAL_LOCK_INFO
{
    TUNING_STATUS tuning_status;
    USHORT context_id;
} SIGNAL_LOCK_INFO;

/* RF_STRENGTH_CAPABILITY (from apisvm.h) */
typedef struct {
    USHORT signal_strength_min;
    USHORT signal_strength_max;
} RF_STRENGTH_CAPABILITY;

/* TUNER_STATUS - only used as pointer param in diagnostics.h decl */
typedef struct _TUNER_STATUS TUNER_STATUS;

/* CORE_ABR_DIAGNOSTIC_INFO (from apisvm.h) */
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

/* LOCATOR stub (only needs to be zero-initializable; field access is guarded) */
typedef struct {
    int loc_type;
    union { int srv_ref; int linkage_id; } loc;
} LOCATOR;

/* NVRAM_CORRUPTION_INFO (from storage_api.h) */
typedef struct {
    UBYTE  _inuse_and_checksum;
    USHORT date;
    USHORT counter;
} NVRAM_CORRUPTION_INFO;

/* struct hdmi_cec_diags must be defined BEFORE diagnostics.h */
struct hdmi_cec_diags {
    ULONG cec_opcode;
    ULONG cec_write_error_status;
};

/* Add the typedef here so C++ mock sees it; diagnostics.h repeats it
 * for the C translation unit — GCC permits same-type typedef redefinition. */
typedef struct hdmi_cec_diags HDMI_CEC_DIAGS;

/* struct _FP_MONITOR_DIAGNOSTICS_INFO for FP Monitor testing.
 * Provides the definition since fpmonitor.h is blocked.
 * Uses the same struct tag as fpmonitor.h. */
struct _FP_MONITOR_DIAGNOSTICS_INFO {
    BOOLEAN fp_monitor_control;
    USHORT  min_overt_fp_reception_time;
    USHORT  threshold_time;
    USHORT  auto_tune_time;
    ULONG   last_sanction_ansi_time;
};

typedef struct _FP_MONITOR_DIAGNOSTICS_INFO FP_MONITOR_DIAGNOSTICS_INFO;

#define DLD_MAX_ERR_COMMENT       (30)

/* CA_STB_MAX_DATA_LENGTH needed by natdiagnostics.h */
#define CA_STB_MAX_DATA_LENGTH    (128)

/* EPGE_NV_MAX_CS_APPLICABLE_PROFILES needed by JNI_CS_DIAGNOSTICS_INFO */
#ifndef EPGE_NV_MAX_CS_APPLICABLE_PROFILES
#define EPGE_NV_MAX_CS_APPLICABLE_PROFILES (10)
#endif

/* CS_DIAGNOSTICS_INFO (from channelsegmentation.h, which is blocked) */
#define CS_MAX_FILE_NAME_SIZE (50)
typedef struct {
    USHORT profile_version;
    UBYTE  profile_file_name[CS_MAX_FILE_NAME_SIZE + 1];
    USHORT campaign_version;
    UBYTE  campaign_file_name[CS_MAX_FILE_NAME_SIZE + 1];
    USHORT schema_version;
    UBYTE  num_profile;
    UBYTE  applicable_profiles[EPGE_NV_MAX_CS_APPLICABLE_PROFILES];
} CS_DIAGNOSTICS_INFO;

/* Scan type constants (from onsim.h, which is blocked) */
#define SCAN_TYPE_SERVICE (0)
#define SCAN_TYPE_EIT     (1)

/* JNI transponder constants (from nattransportstream.h, which is blocked) */
#define JNI_SATELLITE_TRANSPONDER    (0)
#define JNI_CABLE_TRANSPONDER        (1)
#define JNI_TERRESTRIAL_TRANSPONDER  (2)
#define JNI_IP_TRANSPONDER           (5)
#define JNI_TERRESTRIAL2_TRANSPONDER (7)
#define JNI_ATSC_TERRESTRIAL_TRANSPONDER (9)

/* IPV6 address length constant used by some blocked headers */
#define IPV6_ADDRESS_LENGTH (16)

/* NAT signature macros */
#define NAT_SIG_JSTRING "Ljava/lang/String;"

/* ------------------------------------------------------------------ */
/* NAT macro definitions                                               */
/* All setter/getter macros are no-ops except the two we mock.         */
/* ------------------------------------------------------------------ */
#ifdef __cplusplus
extern "C" {
#endif

/* Mockable NAT helper functions */
extern void *NatGetObjRef(void *env, jobject obj);
extern void  NatSetLongFromCInt(void *env, void *ref,
                                const char *field, jlong value);
extern void  NatSetInt(void *env, void *ref,
                       const char *field, jint value);
extern void  NatSetObject(void *env, void *ref, const char *field,
                          const char *signature, jobject value);
extern void  NatDiagnosticsSetPersistObject(void *env, jobject obj);
extern void  NatDiagnosticsClearPersistObject(void *env, jobject obj);

#ifdef __cplusplus
}
#endif

#define NAT_GET_OBJREF(env, obj) \
    NatGetObjRef((void *)(uintptr_t)(env), (jobject)(uintptr_t)(obj))

#define NAT_SET_LONG_FROM_CINT(env, ref, field, value) \
    NatSetLongFromCInt((void *)(uintptr_t)(env), \
                       (void *)(uintptr_t)(ref), \
                       #field, (jlong)(value))

/* All other NAT macros are harmless no-ops */
#define NAT_SET_BOOLEAN(e, r, f, v)         ((void)(e),(void)(r),(void)(v))
#define NAT_SET_INT(e, r, f, v)             \
    NatSetInt((void *)(uintptr_t)(e), (void *)(uintptr_t)(r), \
              #f, (jint)(v))
#define NAT_SET_LONG(e, r, f, v)            ((void)(e),(void)(r),(void)(v))
#define NAT_SET_OBJECT(e, r, f, s, v)       \
    NatSetObject((void *)(uintptr_t)(e), (void *)(uintptr_t)(r), \
                 #f, (s), (jobject)(uintptr_t)(v))
#define NAT_GET_OBJECT(e, r, f, s)          ((jobject)0)
#define NAT_GET_INT(e, r, f)                (0)
#define NAT_GET_ARRAY_LEN(e, a)             (0)
#define NAT_ALLOCATE_INTARRAY(e, n)         ((jarray)0)
#define NAT_GET_INTARRAY_ELEMENTS(e, a)     ((jint *)0)
#define NAT_RELEASE_INTARRAY_ELEMENTS(e,a,b) ((void)0)
#define NAT_GET_OBJECTARRAY_ELEMENT(e,a,b)  ((jobject)0)
#define NAT_SET_OBJECTARRAY_ELEMENT(e,a,i,v) ((void)0)
#define NAT_GET_METHOD(e,c,i,n,s)          ((jmethodID)0)
#define NAT_GET_OBJCLASSREF(e, o)           ((jclass)0)
#define NAT_SET_PERSIST_OBJECT(e, o)        \
    NatDiagnosticsSetPersistObject((void *)(uintptr_t)(e), \
                                   (jobject)(uintptr_t)(o))
#define NAT_CLEAR_PERSIST_OBJECT(e, o)      \
    NatDiagnosticsClearPersistObject((void *)(uintptr_t)(e), \
                                    (jobject)(uintptr_t)(o))
#define NAT_SET_LONG_VAL(ref, hi, lo)       ((void)0)
#define NAT_SET_LONG_HI(e, r, f, v)        ((void)0)
#define NAT_SET_LONG_LO(e, r, f, v)        ((void)0)
#define CALL_VOID_METHOD_NPARAMS(e,m,o,fl,n,...) ((void)0)

/* ------------------------------------------------------------------ */
/* External function declarations (C linkage)                          */
/* ------------------------------------------------------------------ */
#ifdef __cplusplus
extern "C" {
#endif

/* Java helper functions (from natutil.h, which is blocked) */
extern jbyteArray  JavaByteArrayFromCByteArray(void *env, UBYTE *arr);
extern jbyteArray  JavaByteArrayFromCDataArray(void *env,
                                               UBYTE *arr, ULONG len);
extern jstring     JavaStringFromCByteArray(void *env, UBYTE *arr);
extern jstring     JavaStringFromCDataArray(void *env,
                                            UBYTE *arr, ULONG len);
extern jshortArray JavaShortArrayFromCUByteArray(void *env,
                                                 UBYTE *arr, USHORT len);
extern jshortArray JavaShortArrayFromCShortArray(void *env,
                                                 USHORT *arr, USHORT len);

/* NATLOCATOR functions (from natlocator.h, which is blocked) */
extern STATUS NATLOCATOR_DeSerialiseLocatorToEngineLocator(
    void *env, jobject jobj, LOCATOR *loc);
extern STATUS NATLOCATOR_SerialiseLocatorFromEngineLocator(
    void *env, jobject jobj, LOCATOR *loc);

/* Delivery serialise functions (from nattransportstream.h, blocked) */
extern STATUS SerialiseSatelliteDelivery(void *env, jobject jobj,
                                         void *p_sat);
extern STATUS SerialiseCableDelivery(void *env, jobject jobj,
                                     void *p_cab);
extern STATUS SerialiseIPDeliveryFromIPDelObj(void *env, jobject jobj,
                                              void *p_ip);
extern STATUS SerialiseTerrestrialDelivery(void *env, jobject jobj,
                                           void *p_ter);
extern STATUS SerialiseTerrestrial2Delivery(void *env, jobject jobj,
                                            void *p_t2);

/* Extra engine API functions not declared in diagnostics.h */
extern STATUS ENGAPIAppBaseStrLen(UBYTE *str, USHORT *len);
extern STATUS ENGAPIVideoguardGetCASystemId(USHORT *ca_system_id);
#ifdef FEATURE_HDMI_ENABLER
extern BOOLEAN ENGAPIVideoguardIsHDMIServiceAuthorized(void);
#endif /* FEATURE_HDMI_ENABLER */
extern STATUS ENGAPIStorageGetDisasterRecoveryItemList(LONG *list,
                                                       USHORT len);
extern STATUS ENGAPIStorageGetNvramCorruptionInfo(
    NVRAM_CORRUPTION_INFO *info);
extern STATUS ENGAPIOnSimGetLastServiceScanTime(ULONG *scan_time);
extern STATUS ENGAPIEITSchScanStoreGetLastStorageTime(ULONG *scan_time);
extern STATUS ENGAPICSGetDiagnosticsInfo(CS_DIAGNOSTICS_INFO *diag);

/* When diagnostics.h is blocked (C++ mock compilation), provide void*
 * signatures for functions that use complex diagnostic structs.
 * When diagnostics.h is NOT blocked (C source compilation), it provides
 * the real typed declarations. */
#ifdef _DIAGNOSTICS_H_
#ifdef FEATURE_HDMI_CEC_SUPPORT
extern STATUS ENGAPIGetHDMICECDiagInfo(HDMI_CEC_DIAGS *p_diag_info);
#endif /* FEATURE_HDMI_CEC_SUPPORT */
#ifdef FEATURE_FP_MONITORING
extern STATUS ENGAPIDiagnosticsGetFPMonitorDiagInfo(void *p_diag_info);
#endif /* FEATURE_FP_MONITORING */
#endif /* _DIAGNOSTICS_H_ */

#ifdef __cplusplus
}
#endif

/* ------------------------------------------------------------------ */
/* Function-name macros for NATDIAGNOSTICS_natGetHDMICECDiagInfo       */
/* (defined in natdiagnostics.h which is allowed to be included)       */
/* ------------------------------------------------------------------ */

#endif /* NATDIAGNOSTICS_STUB_H */