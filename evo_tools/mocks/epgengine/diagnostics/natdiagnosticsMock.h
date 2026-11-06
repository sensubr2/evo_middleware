/*
 * Copyright (c) Synamedia Limited 2025
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Mock header for natdiagnostics.c L1 unit tests.
 * Declares the mock class for NATDIAGNOSTICS_natGetHDMICECDiagInfo.
 *
 * All external dependencies of natdiagnostics.c are represented as
 * MOCK_METHOD entries so the NiceMock wrapper can silently absorb
 * unexpected calls while explicit EXPECT_CALL matchers control the
 * three functions actually exercised by the test cases.
 */

#ifndef NATDIAGNOSTICS_MOCK_H
#define NATDIAGNOSTICS_MOCK_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "EvoMockBase.h"

/*
 * Block diagnostics.h from being re-processed in this C++ compilation
 * unit.  The three types it provides that appear in MOCK_METHOD
 * signatures are forward-declared directly below, which avoids
 * dragging in every concrete diagnostics struct type and the conflicts
 * that would cause with the void* stub signatures used for complex
 * struct parameters.
 */
#define _DIAGNOSTICS_H_

/*
 * All extern "C" declarations live here, NOT in the test file.
 * Include the stub to get the minimal type definitions.
 */
extern "C" {
#include "natdiagnostics_stub.h"

jint Java_com_nds_core_epg_diagnostics_HDMICecDiagnosticsInfoImpl_natGetHDMICecDiagInfo(
    void *env, jclass thisClass, jobject jHDMICecDiagImplObj);

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
jint Java_com_nds_core_epg_diagnostics_SubscriberMgmtNWStatusImpl_natGetSubscriberMgmtNWStatus(
    void *env, jclass thisClass, jobject jNetworkStatus);
#endif

#ifdef FEATURE_FP_MONITORING
jint Java_com_nds_core_epg_diagnostics_FPMonitoringDiagnosticsInfoImpl_natGetFPMonitorDiagInfo(
    void *env, jclass thisClass, jobject jFPMonitorDiagImplObj);
#endif

#ifdef FEATURE_CHANNEL_SEGMENTATION
jint Java_com_nds_core_epg_diagnostics_ChannelSegmentationDiagnosticsInfoImpl_natGetChannelSegmentationDiagnosticsInfo(
    void *env, jclass thisClass, jobject jChannelSegmentationDiagnostics);
#endif
}

/*
 * Minimal forward type definitions from diagnostics.h.
 * These three types appear directly in MOCK_METHOD parameter lists;
 * all other diagnostics struct types are abstracted as void*.
 */
typedef enum
{
    CB_INFO_TYPE_TIME   = 0,
    CB_INFO_TYPE_STATUS = 1
} CALLBACK_INFO;

typedef enum
{
    SUB_TABLE_TYPE_NIT = 0,
    SUB_TABLE_TYPE_BAT = 1
} SUB_TABLE_TYPE;

typedef union
{
    ULONG  diag_info_long;
    USHORT diag_info_int;
} MODEM_DIAGNOSTICS_INFO;

/* ------------------------------------------------------------------ */
/* Mock class                                                          */
/* ------------------------------------------------------------------ */
class epgEngine_natdiagnosticsMock : public EvoModuleMock
{
public:
    /* ---- Primary function under test ---- */
    MOCK_METHOD(STATUS, ENGAPIGetHDMICECDiagInfo,
                (HDMI_CEC_DIAGS *p_diag_info), ());

    /* ---- NAT helper functions called by the function under test ---- */
    MOCK_METHOD(void *, NatGetObjRef,
                (void *env, jobject obj), ());
    MOCK_METHOD(void, NatSetLongFromCInt,
                (void *env, void *ref,
                 const char *field, jlong value), ());
    MOCK_METHOD(void, NatSetInt,
                (void *env, void *ref,
                 const char *field, jint value), ());
    MOCK_METHOD(void, NatSetObject,
                (void *env, void *ref, const char *field,
                 const char *signature, jobject value), ());
    MOCK_METHOD(void, NatSetPersistObject,
                (void *env, jobject obj), ());
    MOCK_METHOD(void, NatClearPersistObject,
                (void *env, jobject obj), ());

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
    MOCK_METHOD(void, ENGAPISubscrMgmtGetReportNetworkStatusResult,
                (REPORT_NETWORK_STATUS_RESULT *result), ());
#endif

    /* ---- Java array / string helper functions (from natutil.h) ---- */
    MOCK_METHOD(jbyteArray, JavaByteArrayFromCByteArray,
                (void *env, UBYTE *arr), ());
    MOCK_METHOD(jbyteArray, JavaByteArrayFromCDataArray,
                (void *env, UBYTE *arr, ULONG len), ());
    MOCK_METHOD(jstring, JavaStringFromCByteArray,
                (void *env, UBYTE *arr), ());
    MOCK_METHOD(jstring, JavaStringFromCDataArray,
                (void *env, UBYTE *arr, ULONG len), ());
    MOCK_METHOD(jshortArray, JavaShortArrayFromCUByteArray,
                (void *env, UBYTE *arr, USHORT len), ());
    MOCK_METHOD(jshortArray, JavaShortArrayFromCShortArray,
                (void *env, USHORT *arr, USHORT len), ());

    /* ---- NATLOCATOR serialisation helpers ---- */
    MOCK_METHOD(STATUS, NATLOCATOR_DeSerialiseLocatorToEngineLocator,
                (void *env, jobject jobj, LOCATOR *loc), ());
    MOCK_METHOD(STATUS, NATLOCATOR_SerialiseLocatorFromEngineLocator,
                (void *env, jobject jobj, LOCATOR *loc), ());

    /* ---- Delivery serialisation helpers (from nattransportstream.h) ---- */
    MOCK_METHOD(STATUS, SerialiseSatelliteDelivery,
                (void *env, jobject jobj, void *p_sat), ());
    MOCK_METHOD(STATUS, SerialiseCableDelivery,
                (void *env, jobject jobj, void *p_cab), ());
    MOCK_METHOD(STATUS, SerialiseIPDeliveryFromIPDelObj,
                (void *env, jobject jobj, void *p_ip), ());
    MOCK_METHOD(STATUS, SerialiseTerrestrialDelivery,
                (void *env, jobject jobj, void *p_ter), ());
    MOCK_METHOD(STATUS, SerialiseTerrestrial2Delivery,
                (void *env, jobject jobj, void *p_t2), ());

    /* ---- Extra engine API functions (not in diagnostics.h) ---- */
    MOCK_METHOD(STATUS, ENGAPIAppBaseStrLen,
                (UBYTE *str, USHORT *len), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardGetCASystemId,
                (USHORT *ca_system_id), ());
    MOCK_METHOD(STATUS, ENGAPIStorageGetDisasterRecoveryItemList,
                (LONG *list, USHORT len), ());
    MOCK_METHOD(STATUS, ENGAPIStorageGetNvramCorruptionInfo,
                (NVRAM_CORRUPTION_INFO *info), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetLastServiceScanTime,
                (ULONG *scan_time), ());
    MOCK_METHOD(STATUS, ENGAPIEITSchScanStoreGetLastStorageTime,
                (ULONG *scan_time), ());
    MOCK_METHOD(STATUS, ENGAPICSGetDiagnosticsInfo,
                (CS_DIAGNOSTICS_INFO *diag), ());

    /* ---- ENGAPIDiagnostics* functions (from diagnostics.h) ---- */
    /* Complex struct pointer parameters are typed as void* to avoid   */
    /* pulling in every diagnostics struct definition.                 */
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetCADiagnostics,
                (void *ca), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetDriverDiagnostics,
                (void *d), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetHardwareDiagnostics,
                (void *h), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetSoftwareDiagnostics,
                (void *s, int c), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics,
                (void *d, UBYTE id), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetTuningStatus,
                (FRONTEND_TYPE ft, DEVICE_NO tid,
                 TUNING_STATUS *ts), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetTunerSignalStrengthCapability,
                (FRONTEND_TYPE ft, DEVICE_NO tid,
                 RF_STRENGTH_CAPABILITY *rc), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetTunerSignalQuality,
                (FRONTEND_TYPE ft, DEVICE_NO tid,
                 UBYTE *ss, UBYTE *sm, uint32_t *ber), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetFrontEndSignalInfo,
                (TUNER_STATUS *ts, UBYTE *ss,
                 UBYTE *sm, USHORT *cnr), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetOriginalReleaseNumber,
                (ULONG *r), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetAMSVersion,
                (UBYTE *v), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetAMSInfo,
                (void *i), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetNwDevInfo,
                (void *i), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetBouquetName,
                (USHORT id, UBYTE *n, UBYTE max), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetCaStbId,
                (UBYTE *id, ULONG *n), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetCaChipId,
                (UBYTE *id, ULONG *n), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsVGVGetCallbackInfo,
                (ULONG *l, UBYTE *i), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetCallbackInfo,
                (CALLBACK_INFO t, ULONG *i), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetNumberOfTSinTable,
                (SUB_TABLE_TYPE t, USHORT *n), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetTableVersion,
                (SUB_TABLE_TYPE t, LOCATOR *loc, UBYTE *ver), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetModemDiagnosticsInfo,
                (USHORT t, MODEM_DIAGNOSTICS_INFO *i), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetSTBProperty,
                (int p, UBYTE *d, ULONG *l), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetABRStreamingDiagnostics,
                (CORE_ABR_DIAGNOSTIC_INFO *a), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetLoaderDeliveryDescriptor,
                (SRC_TYPE_FOR_FDCA_INFO s, DLD_FDCA_INFO *f), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetFrontEndSourceType,
                (SOURCE_CONNECTION_TYPE t, ULONG *src), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetProximityData,
                (void *d), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetDRMDeviceID,
                (UBYTE *d), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetDRMDomainId,
                (UBYTE *d, USHORT *l), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetDRMActivationStatus,
                (int *s), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetDRMReceptionData,
                (unsigned int *t, unsigned int *d), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetDRMADiagnostics,
                (void *d), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetCURLData,
                (void *d), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetFPMonitorDiagInfo,
                (void *p_diag_info), ());
    MOCK_METHOD(BOOLEAN, ENGAPIVideoguardIsHDMIServiceAuthorized,
                (), ());
};

#endif /* NATDIAGNOSTICS_MOCK_H */