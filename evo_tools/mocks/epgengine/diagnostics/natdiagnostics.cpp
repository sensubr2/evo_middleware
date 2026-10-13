/*
 * Copyright (c) Synamedia Limited 2025
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Mock implementation for natdiagnostics.c L1 unit tests.
 * Every C-linkage stub delegates to the singleton mock instance via
 * GetInstance<epgEngine_natdiagnosticsMock>() so that Google Mock can
 * intercept, record, and verify calls made during testing.
 *
 * The test fixture wraps the mock class in NiceMock<>, which silently
 * absorbs any call that has no matching EXPECT_CALL — only the three
 * functions exercised by the targeted test cases need explicit
 * expectations.
 */

#include "natdiagnosticsMock.h"

/* ------------------------------------------------------------------ */
/* C-linkage stubs — each delegates to the mock instance              */
/* ------------------------------------------------------------------ */
extern "C" {

/* ---- Primary function under test ---- */
STATUS ENGAPIGetHDMICECDiagInfo(HDMI_CEC_DIAGS *p_diag_info)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIGetHDMICECDiagInfo(p_diag_info);
}

/* ---- NAT helper functions called inside the function under test ---- */
void *NatGetObjRef(void *env, jobject obj)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .NatGetObjRef(env, obj);
}

void NatSetLongFromCInt(void *env, void *ref,
                        const char *field, jlong value)
{
    GetInstance<epgEngine_natdiagnosticsMock>()
        .NatSetLongFromCInt(env, ref, field, value);
}

void NatSetInt(void *env, void *ref, const char *field, jint value)
{
    GetInstance<epgEngine_natdiagnosticsMock>()
        .NatSetInt(env, ref, field, value);
}

void NatSetObject(void *env, void *ref, const char *field,
                  const char *signature, jobject value)
{
    GetInstance<epgEngine_natdiagnosticsMock>()
        .NatSetObject(env, ref, field, signature, value);
}

void NatDiagnosticsSetPersistObject(void *env, jobject obj)
{
    GetInstance<epgEngine_natdiagnosticsMock>()
        .NatSetPersistObject(env, obj);
}

void NatDiagnosticsClearPersistObject(void *env, jobject obj)
{
    GetInstance<epgEngine_natdiagnosticsMock>()
        .NatClearPersistObject(env, obj);
}

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
void ENGAPISubscrMgmtGetReportNetworkStatusResult(
    REPORT_NETWORK_STATUS_RESULT *result)
{
    GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPISubscrMgmtGetReportNetworkStatusResult(result);
}
#endif

/* ---- Java array / string helpers (from natutil.h) ---- */
/*
 * NOTE: JavaByteArrayFromCDataArray, JavaStringFromCByteArray, and
 * JavaShortArrayFromCUByteArray are already provided as delegating
 * stubs in natsi.cpp (shared utility symbols used by both natsi.c and
 * natdiagnostics.c).  Defining them again here would produce
 * multiple-definition linker errors.  The MOCK_METHODs remain in the
 * mock class so future tests can set expectations if needed; at
 * runtime the natsi.cpp versions are resolved by the linker and will
 * not be called by any of the five CEC-diagnostics test cases.
 *
 * NATLOCATOR_DeSerialiseLocatorToEngineLocator and
 * NATLOCATOR_SerialiseLocatorFromEngineLocator are likewise already
 * in natsi.cpp and must not be re-defined here.
 */
jbyteArray JavaByteArrayFromCByteArray(void *env, UBYTE *arr)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .JavaByteArrayFromCByteArray(env, arr);
}

jstring JavaStringFromCDataArray(void *env,
                                 UBYTE *arr, ULONG len)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .JavaStringFromCDataArray(env, arr, len);
}

jshortArray JavaShortArrayFromCShortArray(void *env,
                                          USHORT *arr, USHORT len)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .JavaShortArrayFromCShortArray(env, arr, len);
}

/* ---- Delivery serialisation helpers ---- */
STATUS SerialiseSatelliteDelivery(void *env, jobject jobj,
                                  void *p_sat)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .SerialiseSatelliteDelivery(env, jobj, p_sat);
}

STATUS SerialiseCableDelivery(void *env, jobject jobj,
                              void *p_cab)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .SerialiseCableDelivery(env, jobj, p_cab);
}

STATUS SerialiseIPDeliveryFromIPDelObj(void *env, jobject jobj,
                                       void *p_ip)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .SerialiseIPDeliveryFromIPDelObj(env, jobj, p_ip);
}

STATUS SerialiseTerrestrialDelivery(void *env, jobject jobj,
                                    void *p_ter)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .SerialiseTerrestrialDelivery(env, jobj, p_ter);
}

STATUS SerialiseTerrestrial2Delivery(void *env, jobject jobj,
                                     void *p_t2)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .SerialiseTerrestrial2Delivery(env, jobj, p_t2);
}

/* ---- Extra engine API functions ---- */
STATUS ENGAPIAppBaseStrLen(UBYTE *str, USHORT *len)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIAppBaseStrLen(str, len);
}

STATUS ENGAPIVideoguardGetCASystemId(USHORT *ca_system_id)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIVideoguardGetCASystemId(ca_system_id);
}

STATUS ENGAPIStorageGetDisasterRecoveryItemList(LONG *list,
                                               USHORT len)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIStorageGetDisasterRecoveryItemList(list, len);
}

STATUS ENGAPIStorageGetNvramCorruptionInfo(
    NVRAM_CORRUPTION_INFO *info)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIStorageGetNvramCorruptionInfo(info);
}

STATUS ENGAPIOnSimGetLastServiceScanTime(ULONG *scan_time)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIOnSimGetLastServiceScanTime(scan_time);
}

STATUS ENGAPIEITSchScanStoreGetLastStorageTime(ULONG *scan_time)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIEITSchScanStoreGetLastStorageTime(scan_time);
}

STATUS ENGAPICSGetDiagnosticsInfo(CS_DIAGNOSTICS_INFO *diag)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPICSGetDiagnosticsInfo(diag);
}

/* ---- ENGAPIDiagnostics* functions (from diagnostics.h) ---- */
STATUS ENGAPIDiagnosticsGetCADiagnostics(void *ca)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetCADiagnostics(ca);
}

STATUS ENGAPIDiagnosticsGetDriverDiagnostics(void *d)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetDriverDiagnostics(d);
}

STATUS ENGAPIDiagnosticsGetHardwareDiagnostics(void *h)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetHardwareDiagnostics(h);
}

STATUS ENGAPIDiagnosticsGetSoftwareDiagnostics(void *s, int c)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetSoftwareDiagnostics(s, c);
}

STATUS ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics(
    void *d, UBYTE id)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics(d, id);
}

STATUS ENGAPIDiagnosticsGetTuningStatus(FRONTEND_TYPE ft,
    DEVICE_NO tid, TUNING_STATUS *ts)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetTuningStatus(ft, tid, ts);
}

STATUS ENGAPIDiagnosticsGetTunerSignalStrengthCapability(
    FRONTEND_TYPE ft, DEVICE_NO tid, RF_STRENGTH_CAPABILITY *rc)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetTunerSignalStrengthCapability(
            ft, tid, rc);
}

STATUS ENGAPIDiagnosticsGetTunerSignalQuality(
    FRONTEND_TYPE ft, DEVICE_NO tid,
    UBYTE *ss, UBYTE *sm, uint32_t *ber)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetTunerSignalQuality(
            ft, tid, ss, sm, ber);
}

STATUS ENGAPIDiagnosticsGetFrontEndSignalInfo(
    TUNER_STATUS *ts, UBYTE *ss, UBYTE *sm, USHORT *cnr)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetFrontEndSignalInfo(ts, ss, sm, cnr);
}

STATUS ENGAPIDiagnosticsGetOriginalReleaseNumber(ULONG *r)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetOriginalReleaseNumber(r);
}

STATUS ENGAPIDiagnosticsGetAMSVersion(UBYTE *v)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetAMSVersion(v);
}

STATUS ENGAPIDiagnosticsGetAMSInfo(void *i)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetAMSInfo(i);
}

STATUS ENGAPIDiagnosticsGetNwDevInfo(void *i)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetNwDevInfo(i);
}

STATUS ENGAPIDiagnosticsGetBouquetName(USHORT id,
    UBYTE *n, UBYTE max)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetBouquetName(id, n, max);
}

STATUS ENGAPIDiagnosticsGetCaStbId(UBYTE *id, ULONG *n)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetCaStbId(id, n);
}

STATUS ENGAPIDiagnosticsGetCaChipId(UBYTE *id, ULONG *n)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetCaChipId(id, n);
}

STATUS ENGAPIDiagnosticsVGVGetCallbackInfo(ULONG *l, UBYTE *i)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsVGVGetCallbackInfo(l, i);
}

STATUS ENGAPIDiagnosticsGetCallbackInfo(CALLBACK_INFO t, ULONG *i)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetCallbackInfo(t, i);
}

STATUS ENGAPIDiagnosticsGetNumberOfTSinTable(SUB_TABLE_TYPE t,
    USHORT *n)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetNumberOfTSinTable(t, n);
}

STATUS ENGAPIDiagnosticsGetTableVersion(SUB_TABLE_TYPE t,
    LOCATOR *loc, UBYTE *ver)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetTableVersion(t, loc, ver);
}

STATUS ENGAPIDiagnosticsGetModemDiagnosticsInfo(
    USHORT t, MODEM_DIAGNOSTICS_INFO *i)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetModemDiagnosticsInfo(t, i);
}

STATUS ENGAPIDiagnosticsGetSTBProperty(int p, UBYTE *d, ULONG *l)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetSTBProperty(p, d, l);
}

STATUS ENGAPIDiagnosticsGetABRStreamingDiagnostics(
    CORE_ABR_DIAGNOSTIC_INFO *a)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetABRStreamingDiagnostics(a);
}

STATUS ENGAPIDiagnosticsGetLoaderDeliveryDescriptor(
    SRC_TYPE_FOR_FDCA_INFO s, DLD_FDCA_INFO *f)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetLoaderDeliveryDescriptor(s, f);
}

STATUS ENGAPIDiagnosticsGetFrontEndSourceType(
    SOURCE_CONNECTION_TYPE t, ULONG *src)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetFrontEndSourceType(t, src);
}

STATUS ENGAPIDiagnosticsGetProximityData(void *d)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetProximityData(d);
}

STATUS ENGAPIDiagnosticsGetDRMDeviceID(UBYTE *d)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetDRMDeviceID(d);
}

STATUS ENGAPIDiagnosticsGetDRMDomainId(UBYTE *d, USHORT *l)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetDRMDomainId(d, l);
}

STATUS ENGAPIDiagnosticsGetDRMActivationStatus(int *s)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetDRMActivationStatus(s);
}

STATUS ENGAPIDiagnosticsGetDRMReceptionData(unsigned int *t,
                                            unsigned int *d)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetDRMReceptionData(t, d);
}

STATUS ENGAPIDiagnosticsGetDRMADiagnostics(void *d)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetDRMADiagnostics(d);
}

STATUS ENGAPIDiagnosticsGetCURLData(void *d)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetCURLData(d);
}

STATUS ENGAPIDiagnosticsGetFPMonitorDiagInfo(void *p_diag_info)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIDiagnosticsGetFPMonitorDiagInfo(p_diag_info);
}

BOOLEAN ENGAPIVideoguardIsHDMIServiceAuthorized(void)
{
    return GetInstance<epgEngine_natdiagnosticsMock>()
        .ENGAPIVideoguardIsHDMIServiceAuthorized();
}

} /* extern "C" */
