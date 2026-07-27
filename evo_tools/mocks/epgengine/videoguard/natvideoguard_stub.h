/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Stub header providing all definitions needed to compile natvideoguard.c
 * for L1 testing of the FEATURE_FP_MONITORING additions (EVOLUTION-321).
 */

#ifndef NATVIDEOGUARD_STUB_H
#define NATVIDEOGUARD_STUB_H

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#define FEATURE_STANDARD_JNI

/* Block heavy headers that cannot be compiled in this environment */
#define TYPE_H
#define DEVICE_H
#define _XTV1_037_H_
#define _INC_XTVTYPES
#define APITYPE_H
#define APISVM_HEADER
#define APISIENQ_H_INCLUDED
#define _APIRTC_H
#define APICAGEN_H
#define APICAPRV_H
#define MEM_MAN_API_HEADER_INC
#define APICONTEXT_H
#define APIGUI_H
#define API_INIT_INCLUDED
#define OFS_API_HEADER_INC
#define API_PROVISION_MANAGER_H
#define FFS_API_HEADER_INC
#define _LOCATOR_H_
#define _MEMCFG_H_
#define _PSCLITE_NVRAM_H_
#define _STORAGE_API
#define _CLIENT_CFG_H_
#define _APPBASE_H_
#define _DVBSIM_H_
#define _DVBEIM_H_
#define PUSCHASE_INCLUDED
#define _XTVSIM_H
#define _XTVEIM_H
#define _PARENTAL_H_
#define _VIDEOGUARD_H_
#define BLOCKED_INCLUDED
#define _CONTEXT_H_
#define _TIME_BASED_BLOCK_H_
#define STREAMSTATE_INCLUDED
#define _BILLONVIEW_H_
#define _NATADATA_H_
#define _NAT_H_
#define NATUTIL_H
#define _NAT_LOCATOR_H_
#define _CASERVICE_SQLITE_H_
#define _TRANSPORTSTREAM_H_

/* Generic macros */
#ifndef NULL
#define NULL ((void*)0)
#endif
#define TRUE  1
#define FALSE 0
#define NULLVAL 0
#define OK    0
#define ERROR (-1)
#ifndef JNI_OK
#define JNI_OK (0)
#endif
#ifndef JNI_ERROR
#define JNI_ERROR (-1)
#endif
#define _in_
#define _out_
#define _in_out_

/* Logging macros */
#define EPGE_ENTRY_DBG(params)  do { } while (0)
#define EPGE_EXIT_DBG(params)   do { } while (0)
#define EPGE_ERROR_DBG(params)  do { } while (0)

/* Basic platform types */
typedef unsigned char  UBYTE;
typedef unsigned short USHORT;
typedef unsigned long  ULONG;
typedef long           LONG;
typedef USHORT         STATUS;
/* BOOLEAN, jsize and NAT_CLASSREF are guarded: when natqrcodeMock.h
 * (which pulls in natQrCode.h) is included first in the same translation
 * unit, those types are already defined there with incompatible
 * declarations.  NATQRCODE_STUB_H is natQrCode.h's own include guard,
 * so the check is reliable for detecting prior inclusion. */
#ifndef NATQRCODE_STUB_H
typedef enum { BFALSE = 0, BTRUE = 1 } BOOLEAN;
#endif
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned long  u32;
typedef signed long    i32;
typedef signed short   i16;
#ifndef NATQRCODE_STUB_H
typedef struct nds_time
{
    ULONG   mutc;
    USHORT  mjd;
} NDS_TIME;
#endif

/* JNI types */
typedef u32   jobject;
typedef u32   jclass;
typedef u32   jstring;
typedef u32   jbyteArray;
typedef u32   jshortArray;
typedef u32   jobjectArray;
typedef u32   jintArray;
typedef long  jint;
typedef long long jlong;
typedef u8    jbyte;
typedef u16   jchar;
typedef u8    jboolean;
typedef short jshort;
typedef void *jarray;
typedef void *jmethodID;
#ifndef NATQRCODE_STUB_H
typedef int   jsize;
#endif

typedef void *NAT_METHOD;
#ifndef NATQRCODE_STUB_H
typedef jclass NAT_CLASSREF;
#endif
typedef jobject NAT_INT_OBJREF;

/* Application types required to compile natvideoguard.c function signatures
 * and local variable declarations (pre-existing, out-of-scope code). */
typedef enum { VG_STATUS_EVENT_NONE = 0 } VG_STATUS_EVENT_TYPE;

typedef struct {
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
    ULONG  event_id;
} LOC_SRV_REF;
typedef struct { u32 _d; } LOC_LINKAGE_ID;
typedef struct {
    ULONG programme_id;
    ULONG catalogue_id;
} LOC_IP_EVT_REF;
typedef struct {
    ULONG event_id;
    USHORT original_network_id;
    USHORT service_id;
    USHORT transport_stream_id;
} LOC_EVT_REF;
typedef struct {
    int loc_type;
    void *content_identifier;
    union {
        LOC_SRV_REF    srv_ref;
        LOC_LINKAGE_ID linkage_id;
        LOC_IP_EVT_REF ip_evt_loc;
        LOC_EVT_REF    evt_ref;
        ULONG          xtv_prog_id;
    } loc;
} LOCATOR;

typedef struct {
    LOCATOR locator;
    USHORT  number_of_unknown_ca_system_id;
    USHORT  *unknown_ca_system_id;
    USHORT  card_status;
    USHORT  msg_number;
    USHORT  ca_viewing_problem_stream_type;
    struct {
        int ca_current_secondary_component;
        union {
            UBYTE drm[1][8];
            UBYTE ca[1][8];
        } comp_viewing_problem;
    } ca_component_viewing_status;
    USHORT  encryption_type;
    USHORT  viewing_problem;
    BOOLEAN clear_mode_allowed;
    BOOLEAN is_purchasable;
    USHORT  entitlement_status;
    USHORT  entitlement_type;
} VIDEOGUARD_CA_STATUS;

typedef struct {
    ULONG expiration_date;
    jint  warning_threshold;
    jint  critical_threshold;
    jint  min_recharge_amount;
    jint  time_of_day;
    jint  periodicity;
    jint  feature_active;
} SUBSCRIPTION_EXPIRATION_PARAMS;

typedef struct {
    jint  threshold_type;
    jint  days_remaining;
    jint  min_recharge_amount;
    jint  notification_reason;
    jint  feature_active;
    jint  display_duration;
    jint  notification_type;
    jint  ca_service_id;
    jint  time_of_day;
    ULONG expiration_date;
} SUBSCRIPTION_EXPIRATION_INFO;

typedef u32 CONTEXT_ID;
#define CONTEXT_ID_INVALID ((CONTEXT_ID)0xFFFFFFFF)

typedef struct { UBYTE country[4]; } COUNTRY_CODE;

typedef struct {
    UBYTE  *buffer;
    USHORT  max_length;
    USHORT  data_length;
} CA_DATA;

typedef struct {
    UBYTE *price;
    ULONG *price_info_length;
} EVENT_PRICE_INFO;

typedef enum { CA_INVALID_SUBSCRIPTION = 0 } SUBSCRIPTION_STATUS;

typedef struct {
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} DVB_EVENT_REF;

typedef LONG XSTATUS;
#define XSTATUS_OK    ((XSTATUS)0)
#define XSTATUS_ERROR ((XSTATUS)-1)

typedef void *(*CAStatusHandler)(LOCATOR *locator, void *ca_status);
typedef void (*CASystemHandler)(void *param);

/* Constants used by pre-existing natvideoguard.c code paths */
#define APP_CA_MSG_CLEAR                     (0)
#define PT_VIEWING_PROBLEM                   (0)
#define PT_PURCHASE_PROBLEM                  (0)
#define APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE    (256)
#define CASM_MAX_PURCHASE_BUNDLE_SIZE        (8)
#define OPPV_CONTENT_IDENTIFIER_SIZE         (8)
#define NAT_FALSE                            (0)
#define NAT_TRUE                             (1)
#define CA_SUPER_USER_ID                     (0)
#define BLOCKED_SERVICE_MASK                 (0x01)
#define BLOCKED_EVENT_OVERRIDE_BLOCKING      (0x02)
#define PARENTAL_SPENDING_LIMIT_MASK         (0x04)
#define NUMBER_OF_MILLISECONDS_PER_SEC       (1000)
#define EPGE_MAX_PRICE_STRING_LENGTH         (32)
#define MAX_ZIPCODE_STRING_LENGTH            (16)
#define EPG_REPORTBACK_TYPE_NONE             (0)
#define NUM_WHITELIST_FTA_SERVICES           (8)
#define NOT_OK                               ((STATUS)-1)
#define INVALID_COMPONENT_TYPE               (0xFF)
#define CADRM_ENCRYPTION_TYPE_DRM            (2)
#define LOCATOR_TYPE_DVB_SERVICE             (0x01)
#define LOCATOR_TYPE_XTV_EVENT               (0x03)
#define LOCATOR_TYPE_IP_EVENT                (0x08)
#define LOCATOR_TYPE_GROUP_CONTENT           (0x0A)

/* JNI helper function declarations - only those called by the FP monitoring
 * code under test and by the other listener-registration functions that share
 * the same NAT_GET_OBJCLASSREF / NAT_GET_METHOD / NAT_SET/CLEAR_PERSIST_OBJECT
 * / CALL_VOID_METHOD_NPARAMS macros throughout natvideoguard.c */
#ifdef __cplusplus
extern "C" {
#endif

extern jclass    NatGetObjClass(void *env, jobject obj);
extern jmethodID NatGetMethodID(void *env, jclass cls, const char *name, const char *sig);
extern jobject   NatSetPersistObject(void *env, jobject obj);
extern void      NatClearPersistObject(void *env, jobject obj);
extern void      NatCallVoidMethodNParams(void *env, void *meth, jobject obj,
                     int flags, int num, ...);

#ifdef __cplusplus
}
#endif

/* NAT macro definitions */
#define NAT_GET_OBJREF(env, obj)             ((void*)NULL)
#define NAT_GET_OBJCLASSREF(env, obj) \
    NatGetObjClass((void*)(uintptr_t)(env), (jobject)(uintptr_t)(obj))
#define NAT_GET_METHOD(env, cls, idx, name, sig) \
    NatGetMethodID((void*)(uintptr_t)(env), (jclass)(uintptr_t)(cls), name, sig)
#define NAT_SET_PERSIST_OBJECT(env, obj) \
    NatSetPersistObject((void*)(uintptr_t)(env), (jobject)(uintptr_t)(obj))
#define NAT_CLEAR_PERSIST_OBJECT(env, obj) \
    NatClearPersistObject((void*)(uintptr_t)(env), (jobject)(uintptr_t)(obj))
#define CALL_VOID_METHOD_NPARAMS(env, meth, obj, flags, num, ...) \
    NatCallVoidMethodNParams((void*)(uintptr_t)(env), (void*)(uintptr_t)(meth), \
        (jobject)(uintptr_t)(obj), (int)(flags), (int)(num), ##__VA_ARGS__)
#define CALL_VOID_METHOD_0PARAM(env, meth, obj)     ((void)0)
#define SET_PERSISTENT_FLAG(env, str)               ((void)0)
#define CLEAR_PERSISTENT_FLAG(env, str)             ((void)0)

#define NAT_SET_LONG_LO(...)                        ((void)0)
#define NAT_SET_LONG_HI(...)                        ((void)0)
#define NAT_SET_LONG(env, ref, field, val)          ((void)(env),(void)(ref),(void)(val))
#define JLONG_MUL(a, b)                             ((jlong)(a) * (jlong)(b))
#define NAT_SET_INT(env, ref, field, val)           ((void)(env),(void)(ref),(void)(val))
#define NAT_SET_BOOLEAN(env, ref, field, val)       ((void)(env),(void)(ref),(void)(val))
#define NAT_SET_OBJECT(env, ref, field, sig, val)   ((void)(env),(void)(ref),(void)(val))
#define NAT_GET_OBJECT(env, ref, field, sig)        ((jobject)0)
#define NAT_GET_ARRAY_LEN(env, arr)                 ((jsize)0)
#define NAT_GET_INTARRAY_ELEMENTS(env, arr)         ((jint*)0)
#define NAT_RELEASE_INTARRAY_ELEMENTS(env, a, b)    ((void)0)
#define NAT_ALLOCATE_INTARRAY(env, n)               ((jarray)0)
#define NAT_GET_OBJECTARRAY_ELEMENT(env, a, i)      ((jobject)0)
#define NAT_SET_OBJECTARRAY_ELEMENT(env, a, i, v)   ((void)0)
#define NAT_GET_BYTEARRAY_ELEMENTS(env, arr)        ((jbyte*)NULL)
#define NAT_RELEASE_BYTEARRAY_ELEMENTS(env, arr, elems) ((void)0)

/* External function declarations for pre-existing natvideoguard.c code paths.
 * These symbols are never invoked by the FP monitoring L1 tests but are
 * required to compile natvideoguard.c without implicit-declaration errors.
 * Old-style (unprototyped) declarations are used since the real headers
 * are blocked above. */
#ifdef __cplusplus
extern "C" {
#endif

extern STATUS  ENGAPIBlockedOverrideBlocking();
extern STATUS  ENGAPIContextGetPrimaryContextID();
extern STATUS  ENGAPIGetExpirationDateFromCAServiceId();
extern STATUS  ENGAPIVideoGuardGetFutureEventLocator();
extern STATUS  ENGAPIVideoguardCancelFutureEventEnquiryFECM();
extern void    ENGAPIVideoguardFinishCaCardChain();
extern STATUS  ENGAPIVideoguardFutureEventEnquiry();
extern STATUS  ENGAPIVideoguardFutureEventEnquiryFECM();
extern STATUS  ENGAPIVideoguardGetBouquetID();
extern STATUS  ENGAPIVideoguardGetCAMessageNumberFromProblem();
extern STATUS  ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber();
extern void    ENGAPIVideoguardGetCAMsgNumber();
extern STATUS  ENGAPIVideoguardGetCARegionBlockProperty();
extern void    ENGAPIVideoguardGetCAStatus();
extern STATUS  ENGAPIVideoguardGetCASubscriptionMonitoringStatus();
extern STATUS  ENGAPIVideoguardGetCASubscriptionStatus();
extern STATUS  ENGAPIVideoguardGetCardStatus();
extern STATUS  ENGAPIVideoguardGetComponentViewingProblem();
extern STATUS  ENGAPIVideoguardGetCountryAndRegion();
extern STATUS  ENGAPIVideoguardGetCurrencyID();
extern STATUS  ENGAPIVideoguardGetImageVersionInSmartCard();
extern STATUS  ENGAPIVideoguardGetLowBalanceBmailReadStatus();
extern STATUS  ENGAPIVideoguardGetOPPVEventIdentifier();
extern STATUS  ENGAPIVideoguardGetOPPVEventPriceInfo();
extern STATUS  ENGAPIVideoguardGetOPPVTable();
extern STATUS  ENGAPIVideoguardGetPPVSeries();
extern STATUS  ENGAPIVideoguardGetPriceStringFromToken();
extern STATUS  ENGAPIVideoguardGetServiceBitmapBlock();
extern STATUS  ENGAPIVideoguardGetSmartCardPairedStatus();
extern ULONG   ENGAPIVideoguardGetSubscriptionEndDate();
extern STATUS  ENGAPIVideoguardGetSubscriptionExpirationParams();
extern STATUS  ENGAPIVideoguardGetSubscriptionExpiryInfo();
extern BOOLEAN ENGAPIVideoguardGetTPFTASubscriptionStatus();
extern STATUS  ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber();
extern STATUS  ENGAPIVideoguardGetZipCode();
extern STATUS  ENGAPIVideoguardInitiateCACallback();
extern BOOLEAN ENGAPIVideoguardIsCardActivated();
extern STATUS  ENGAPIVideoguardIsCurrentServiceComponentScrambled();
extern BOOLEAN ENGAPIVideoguardIsXtvSupported();
extern BOOLEAN ENGAPIVideoguardOverrideParentalRating();
extern STATUS  ENGAPIVideoguardReadCARegionBlock();
extern STATUS  ENGAPIVideoguardReadExtDiagData();
extern void    ENGAPIVideoguardRegisterCAStatusHandler();
extern void    ENGAPIVideoguardRegisterCASystemHandler();
extern void    ENGAPIVideoguardRegisterSEHandler();
extern void    ENGAPIVideoguardRegisterVGStatusHandler();
extern void    ENGAPIVideoguardRegisterWatermarkEvent();
extern void    ENGAPIVideoguardRegistertProximityEnforcementHandler();
extern STATUS  ENGAPIVideoguardSetBouquetID();
extern STATUS  ENGAPIVideoguardSetCountryAndRegion();
extern void    ENGAPIVideoguardSetExpirationDetailsViewed();
extern STATUS  ENGAPIVideoguardSetLowBalanceBmailAsRead();
extern STATUS  ENGAPIVideoguardSetWhitelistedFTAServices();
extern void    ENGAPIVideoguardStartCaCardChain();
extern STATUS  ENGAPIVideoguardVerifyPassword();
extern XSTATUS ENGAPIXTVEIMSetExPurchaseData();
extern STATUS  NATLOCATOR_DeSerialiseLocatorArray();
extern STATUS  NATLOCATOR_DeSerialiseLocatorToEngineLocator();
extern STATUS  NATLOCATOR_SerialiseLocatorFromEngineLocator();
extern void   *APIMalloc();
extern void    APIFree();
extern jbyteArray  JavaByteArrayFromCDataArray();
extern void        JavaByteArrayToCUBYTEArray();
extern jintArray   JavaIntArrayFromCShortArray();
extern jstring     JavaStringFromCByteArray();
extern jstring     JavaStringFromCDataArray();
extern void        JavaStringToCUBYTEArray();

#ifdef __cplusplus
}
#endif

/* Types needed by fpmonitor.h (from blocked headers) */
typedef enum
{
    NOTUNING = 0,
    TUNINGINPROGRESS,
    TUNED,
    TUNINGFAILED,
    SIGNAL_LOST,
    SIGNAL_RECOVERED,
    AUTOTUNE_TUNING,
    AUTOTUNE_TUNED,
    AUTOTUNE_TUNING_FAILED,
    NO_STREAM_PRESENT
} TUNING_STATUS;

typedef enum
{
    NORMAL_MODE = 0,
    STANDBY_MODE,
    SHUTDOWN_MODE,
    PASSIVE_STANDBY_MODE
} OPERATING_MODES;

typedef struct
{
    TUNING_STATUS tuning_status;
    ULONG         context_id;
} SIGNAL_LOCK_INFO;

/* Include fpmonitor.h for the FPMonitorSanctionOSDHandler typedef and
 * EPGAPIRegisterFPMonitorSanctionOSDHandler / ENGAPIFPMonitorClearSanctionState
 * declarations — the genuine external dependencies of the functions under test. */
#include "fpmonitor.h"

#endif /* NATVIDEOGUARD_STUB_H */
