/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * epgengineTest.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 17-07-2026
 *
 * @brief L2 component test framework header for the epgengine component.
 *
 * Component Under Test:
 *   engine/epgengine/Native/code/com/nds/epg/hdmicec/nathdmicec.c
 *   engine/epgengine/Native/code/com/nds/epg/videoguard/natvideoguard.c
 *   engine/epgengine/Native/code/com/nds/epg/diagnostics/natdiagnostics.c
 *   engine/epgengine/Native/code/com/nds/epg/si/natsi.c
 *   engine/epgengine/Native/code/epgengver.c
 *
 * Function(s) Under Test:
 *   NATHDMICEC_nativeIsEnabled          - JNI bridge: ENGAPIHdmiCecIsEnabled
 *   NATHDMICEC_nativeSetEnabled         - JNI bridge: ENGAPIHdmiCecEnable
 *   NATHDMICEC_nativeIsOneTouchPlayEnabled - JNI bridge: ENGAPIHdmiCecIsOneTouchPlayEnabled
 *   NATHDMICEC_nativeSetOneTouchPlayEnabled - JNI bridge: ENGAPIHdmiCecOneTouchPlayEnable
 *   GetMHCoreEPGEngVersion              - returns version string
 *   GetMHCoreEPGEngineRcsId             - returns RCSID string
 *   NATVIDEOGUARD_natIsCardActivated    - JNI bridge: ENGAPIVideoguardIsCardActivated
 *   NATVIDEOGUARD_natGetSmartCardStatus - JNI bridge: ENGAPIVideoguardGetCardStatus
 *   NATVIDEOGUARD_natGetBouquetID       - JNI bridge: ENGAPIVideoguardGetBouquetID
 *   NATVIDEOGUARD_natSetBouquetID       - JNI bridge: ENGAPIVideoguardSetBouquetID
 *   NATVIDEOGUARD_natGetCurrencyID      - JNI bridge: ENGAPIVideoguardGetCurrencyID
 *   NATVIDEOGUARD_natIsXtvSupported     - JNI bridge: ENGAPIVideoguardIsXtvSupported
 *   NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled
 *                                       - JNI bridge: ENGAPIVideoguardGetTPFTASubscriptionStatus
 *   NATVIDEOGUARD_natGetCurrentCAStatus - context ID then CA status fetch
 *   NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo
 *                                       - JNI bridge: ENGAPICSGetDiagnosticsInfo
 *                                         (gated by FEATURE_CHANNEL_SEGMENTATION)
 *   NATSI_natGetPromoTextInfo           - JNI bridge: ENGAPICSGetCampaignPromoTextInfo
 *                                         (gated by FEATURE_CHANNEL_SEGMENTATION,
 *                                         see epgenginePromoTextTest.cpp and PR #1854)
 *
 * L2 Framework:
 *   nathdmicec.c, natvideoguard.c, natdiagnostics.c, and epgengver.c are
 *   compiled as real code via src.mk.
 *   External AppEngine API functions are provided through the GMock framework
 *   via AppEngineCommonMock:
 *     HDMI CEC APIs:
 *       - ENGAPIHdmiCecIsEnabled, ENGAPIHdmiCecEnable
 *       - ENGAPIHdmiCecIsOneTouchPlayEnabled, ENGAPIHdmiCecOneTouchPlayEnable
 *     VideoGuard APIs (core and extended):
 *       - ENGAPIVideoguardIsCardActivated, ENGAPIVideoguardGetCardStatus
 *       - ENGAPIVideoguardGetBouquetID, ENGAPIVideoguardSetBouquetID
 *       - ENGAPIVideoguardGetCurrencyID, ENGAPIVideoguardIsXtvSupported
 *       - ENGAPIVideoguardGetTPFTASubscriptionStatus
 *       - ENGAPIBlockedOverrideBlocking, ENGAPIGetExpirationDateFromCAServiceId
 *       - ENGAPIVideoGuardGetFutureEventLocator, and 30+ additional ENGAPI stubs
 *     Channel Segmentation APIs:
 *       - ENGAPICSGetDiagnosticsInfo
 *     Shared APIs:
 *       - ENGAPIContextGetPrimaryContextID
 *
 *   NATLOCATOR and JNI utility functions (from non-compiled epgengine sources)
 *   are provided through the GMock framework via epgengineCommonMock:
 *     - NATLOCATOR_DeSerialiseLocatorArray
 *     - NATLOCATOR_DeSerialiseLocatorToEngineLocator
 *     - NATLOCATOR_SerialiseLocatorFromEngineLocator
 *     - JavaByteArrayFromCDataArray, JavaByteArrayToCUBYTEArray
 *     - JavaIntArrayFromCShortArray
 *     - JavaStringFromCByteArray, JavaStringFromCDataArray
 *     - JavaStringToCUBYTEArray
 *
 *   Hardcopy stub headers in this test directory supply platform/build-generated
 *   definitions not present in the repository:
 *     - nat.h     : NAT macro stubs (NATEXPORT, NATCALL, _in_, _out_)
 *     - jni.h     : JNI scalar type stubs (jobject, jclass, jint …)
 *     - natvideoguard_stub.h : videoguard JNI dependency/type stubs
 *     - version.h : epgengine version constants for epgengver.c
 *
 *   NatEnv is mapped to void via typedef in jni.h so no JVM runtime is needed.
 */

#ifndef EPGENGINE_TEST_H
#define EPGENGINE_TEST_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/*
 * Include the JNI type stubs before any epgengine headers so that
 * jint, JNI_TRUE, JNI_FALSE, JNI_OK, JNI_ERROR are visible throughout
 * this C++ compilation unit (nathdmicec.h only defines macros; it does
 * not pull in jni.h itself).
 */
#include "jni.h"

#include "AppEngineCommonMock.h"
#include "epgengineCommonMock.h"
#include "epgengineSiMock.h"

/*
 * core_4_0CommonMock.h is included so that epgengineMultiMock can also
 * provide APIMalloc/APIFree via Core_4_0CommonMock (see PR #1784 review:
 * epgengineCommonMock.cpp no longer defines these itself, to avoid a
 * "multiple definition" conflict with core_4_0CommonMock.cpp in
 * Evo_AppEngine_Test; both test targets now resolve APIMalloc/APIFree to
 * core_4_0CommonMock.cpp's single definition at link time). */
#include "core_4_0CommonMock.h"

/*
 * epgengine source files use C linkage — declare all types and function
 * prototypes inside an extern "C" block to prevent C++ name mangling.
 */
#ifdef __cplusplus
extern "C" {
#endif

/*
 * nathdmicec.h maps NATHDMICEC_nativeIsEnabled etc. to the Java JNI
 * symbol names (Java_com_nds_core_epg_hdmicec_HdmiCecImpl_native*).
 * Including it here exposes those macros so the test can call the
 * bridge functions by their NATHDMICEC_* short names.
 */
#include "nathdmicec.h"

/*
 * natvideoguard.h maps NATVIDEOGUARD_natIsCardActivated etc. to the
 * full Java JNI symbol names.  Including it here provides the macros
 * and JNI_CA_STATUS_DATA/JNI_* type definitions used by the test.
 * jni.h is already included above so all JNI scalar types are visible.
 */
#include "natvideoguard.h"

/*
 * Explicit C-linkage prototype declarations for the 4 JNI bridge functions
 * defined in nathdmicec.c.  The macros NATEXPORT/NATCALL/NatEnv expand to
 * extern / (empty) / void as set in defines.mk; _in_ and _out_ expand to
 * nothing (from nat.h).  These declarations let C++ call the functions
 * by their expanded names through the NATHDMICEC_* macros.
 */
#ifdef FEATURE_HDMI_CEC_SUPPORT
NATEXPORT jint NATCALL NATHDMICEC_nativeIsEnabled(
    NatEnv *env, jclass thisClass);
NATEXPORT jint NATCALL NATHDMICEC_nativeSetEnabled(
    NatEnv *env, jclass thisClass, jboolean enable);
NATEXPORT jint NATCALL NATHDMICEC_nativeIsOneTouchPlayEnabled(
    NatEnv *env, jclass thisClass);
NATEXPORT jint NATCALL NATHDMICEC_nativeSetOneTouchPlayEnabled(
    NatEnv *env, jclass thisClass, jboolean enable);
#endif /* FEATURE_HDMI_CEC_SUPPORT */

/*
 * Prototype declarations for epgengver.c public functions.
 * These are not declared in any installed header; they are exported from
 * epgengver.c with external linkage.
 */
char *GetMHCoreEPGEngVersion(void);
char *GetMHCoreEPGEngineRcsId(void);

/*
 * Prototype declarations for natvideoguard.c public functions under test.
 * The NATVIDEOGUARD_* macros (from natvideoguard.h) expand to the full
 * Java JNI symbol names compiled into natvideoguard.c.  NatEnv = void
 * (from jni.h), NATEXPORT = extern, NATCALL = <empty> (from defines.mk).
 */
NATEXPORT jint     NATCALL NATVIDEOGUARD_natIsCardActivated(
    NatEnv *env, jclass thisClass);
NATEXPORT jint     NATCALL NATVIDEOGUARD_natGetSmartCardStatus(
    NatEnv *env, jclass thisClass);
NATEXPORT jint     NATCALL NATVIDEOGUARD_natGetBouquetID(
    NatEnv *env, jclass thisClass);
NATEXPORT jint     NATCALL NATVIDEOGUARD_natSetBouquetID(
    NatEnv *env, jclass thisClass, jint BouquetID);
NATEXPORT jint     NATCALL NATVIDEOGUARD_natGetCurrencyID(
    NatEnv *env, jclass thisClass);
NATEXPORT jboolean NATCALL NATVIDEOGUARD_natIsXtvSupported(
    NatEnv *env, jclass thisClass);
NATEXPORT jboolean NATCALL NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled(
    NatEnv *env, jclass thisClass);
NATEXPORT jint     NATCALL NATVIDEOGUARD_natGetCurrentCAStatus(
    NatEnv *env, jclass thisClass, jobject jObjCAStatusData);

#ifdef FEATURE_CHANNEL_SEGMENTATION
/*
 * natdiagnostics.h maps NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo
 * to the full Java JNI symbol name.  Declared directly here (rather than
 * including natdiagnostics.h, which would pull in many additional
 * FEATURE-gated diagnostics types not needed for this single function)
 * mirroring the epgengver.c convention above for undeclared exports.
 */
#define NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo \
        Java_com_nds_core_epg_diagnostics_ChannelSegmentationDiagnosticsInfoImpl_natGetChannelSegmentationDiagnosticsInfo

NATEXPORT jint NATCALL NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo(
    NatEnv *env, jclass thisClass, jobject jChannelSegmentationDiagnostics);
#endif /* FEATURE_CHANNEL_SEGMENTATION */

/*
 * Prototype declarations for mostvieweduserdata.c public functions under test.
 * These JNI bridge functions query the statistics engine (most-watched channels)
 * and NVRAM storage (EPG genre info).
 */
NATEXPORT jintArray NATCALL Java_com_nds_core_MostViewedUserData_natGetChannelList(
    NatEnv *env, jclass thisClass, jint jRequestType, jint jSize);
NATEXPORT jbyteArray NATCALL Java_com_nds_core_MostViewedUserData_natGetMostViewedInfo(
    NatEnv *env, jclass thisClass, jint jRequestType);

/*
 * EPG_NVRAM_BUFFER_INFO — minimal struct definition matching the real
 * production type used by CLIENT_GetEPGNvramBufferGenreIndexInfo.  Only
 * needed here so epgengineTest.cpp can cast the generic void* argument
 * passed to the mocked CLIENT_GetEPGNvramBufferGenreIndexInfo callback
 * (see natmostvieweduserdata_stub.h, which defines the same struct for
 * mostvieweduserdata.c's own compilation -- duplicated here, rather than
 * including that whole stub header, to avoid its header-blocking
 * #define guards affecting the other real headers included above).
 */
#ifndef EPGE_NV_MAX_EPG_BUFFER_SIZE
#define EPGE_NV_MAX_EPG_BUFFER_SIZE 20
#endif

#ifndef EPGE_EPG_NVRAM_BUFFER_INFO_DEFINED
#define EPGE_EPG_NVRAM_BUFFER_INFO_DEFINED
typedef struct {
    USHORT nvram_buffer_offset;
    USHORT number_of_bytes;
} EPG_NVRAM_BUFFER_INFO;
#endif /* EPGE_EPG_NVRAM_BUFFER_INFO_DEFINED */

#ifdef FEATURE_CHANNEL_SEGMENTATION
/*
 * CS_DIAGNOSTICS_INFO — duplicated here (matching natdiagnostics_stub.h's
 * definition) so epgengineDiagnosticsTest.cpp can populate the struct
 * passed by natdiagnostics.c to the mocked ENGAPICSGetDiagnosticsInfo
 * callback, for the same reason EPG_NVRAM_BUFFER_INFO is duplicated above:
 * including natdiagnostics_stub.h directly here would re-apply its
 * header-blocking #define guards to this file's other real includes.
 */
#ifndef CS_MAX_FILE_NAME_SIZE
#define CS_MAX_FILE_NAME_SIZE (50)
#endif

typedef struct {
    USHORT profile_version;
    UBYTE  profile_file_name[CS_MAX_FILE_NAME_SIZE + 1];
    USHORT campaign_version;
    UBYTE  campaign_file_name[CS_MAX_FILE_NAME_SIZE + 1];
    UBYTE  schema_version;
    UBYTE  num_profile;
    UBYTE  applicable_profiles[EPGE_NV_MAX_CS_APPLICABLE_PROFILES];
} CS_DIAGNOSTICS_INFO;

/*
 * Accessors for the NAT_SET_INT/NAT_SET_OBJECT write capture added to
 * natdiagnostics_stub.h: SerialiseChannelSegmentationDiagnosticsInfo's
 * writes are otherwise discarded by the no-op JNI stubs, so these let
 * epgengineDiagnosticsTest.cpp assert the actual serialised field
 * values instead of only the function's JNI_OK return status.
 */
long NATDIAGNOSTICS_TestGetCapturedInt(const char *field_name);
jobject NATDIAGNOSTICS_TestGetCapturedObject(const char *field_name);
void NATDIAGNOSTICS_TestResetCapturedFields(void);

/*
 * CAMPAIGN_PROMOTEXT_INFO is already defined above by the unconditional
 * "epgengineSiMock.h" include (its own ENGAPICSGetCampaignPromoTextInfo
 * MOCK_METHOD signature needs it), so epgenginePromoTextTest.cpp can
 * populate the struct passed by natsi.c's NATSI_natGetPromoTextInfo to
 * that mocked callback without a second, redundant definition here or a
 * direct include of channelsegmentation.h (and its header-blocking
 * guards) in this file.
 */

/*
 * natsi.h maps NATSI_natGetPromoTextInfo to the full Java JNI symbol
 * name.  Declared directly here (rather than including natsi.h, which
 * would pull in many additional SI/EIM types not needed for this single
 * function) mirroring the NATDIAGNOSTICS_* convention above.
 */
#define NATSI_natGetPromoTextInfo \
        Java_com_nds_core_epg_si_PromoTextInfoImpl_natGetPromoTextInfo

NATEXPORT int32_t NATCALL NATSI_natGetPromoTextInfo(
    NatEnv *env, jclass thisClass, jobject jObjPromoTextInfoImpl);
#endif /* FEATURE_CHANNEL_SEGMENTATION */

#ifdef __cplusplus
}
#endif

/*
 * epgengineMultiMock — MultiMock for the epgengine L2 test suite.
 *
 * Inherits AppEngineCommonMock so that all ENGAPIHdmiCec* and ENGAPIVideoguard*
 * bridge functions in AppEngineCommonMock.cpp resolve to this single mock
 * instance through GetInstance<AppEngineCommonMock>().
 *
 * Inherits epgengineCommonMock so that NATLOCATOR_* and Java* JNI utility
 * bridge functions in epgengineCommonMock.cpp resolve to this mock instance.
 * These functions are defined in epgengine source files NOT compiled in
 * src.mk (natlocator.c, natutil) and therefore act as external dependencies
 * of the compiled source files (nathdmicec.c, natvideoguard.c, epgengver.c).
 *
 * epgengine source files compiled via src.mk are NOT mocked here.
 */
class epgengineMultiMock : public AppEngineCommonMock,
                           public epgengineCommonMock,
                           public Core_4_0CommonMock,
                           public epgengineSiMock
{
public:
    epgengineMultiMock();
    virtual ~epgengineMultiMock();
};

/*
 * epgengineComponentTest — L2 test fixture for the epgengine component.
 *
 * EvoBaseFixture<epgengineMultiMock> creates the mock singleton before each
 * test and destroys it after, providing a clean state for every test case.
 */
class epgengineComponentTest : public EvoBaseFixture<epgengineMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

    /*
     * Returns the AppEngineCommonMock interface of the single MultiMock
     * instance for setting up EXPECT_CALL on ENGAPIHdmiCec* and
     * ENGAPIVideoguard* mock methods.
     */
    AppEngineCommonMock& GetAppEngineMock();

    /*
     * Returns the epgengineCommonMock interface of the single MultiMock
     * instance for setting up EXPECT_CALL on NATLOCATOR_* and Java*
     * mock methods.
     */
    epgengineCommonMock& GetEpgEngineMock();

    /*
     * Returns the Core_4_0CommonMock interface of the single MultiMock
     * instance for setting up EXPECT_CALL on APIMalloc/APIFree (used by
     * mostvieweduserdata.c). These resolve to core_4_0CommonMock.cpp's
     * bridge functions at link time (see PR #1784 review).
     */
    Core_4_0CommonMock& GetCoreMock();

    /*
     * Returns the epgengineSiMock interface of the single MultiMock
     * instance for setting up EXPECT_CALL on the DvbSim/DvbEim/OnSim/
     * ChannelSegmentation mock methods used by natsi.c's
     * NATSI_natGetPromoTextInfo (see epgenginePromoTextTest.cpp).
     */
    epgengineSiMock& GetSiMock();
};

#endif /* EPGENGINE_TEST_H */
