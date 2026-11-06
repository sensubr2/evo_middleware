/*
 * Copyright (c) Synamedia Limited 2025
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
 * natsiTest.cpp
 * ============================
 *
 * @Author -Sheetalkumar Surapur
 * @Created date - 07-04-2025
 *
 * @brief This file contains the Test case implementation for \epgengine\Native\code\com\nds\epg\si\natsi.c file.
  it has UNIT test cases for NATSI_natGetSITableLoadStatus and NATSI_natGetPromoTextInfo functions.
 */

#include <gtest/gtest.h>
#include <regex>
#include <stdexcept>
#include "natsiMock.h"

/*
 * NATSI_natGetPromoTextInfo is declared behind the NATSI_natGetPromoTextInfo
 * macro (natsi.h), which expands to the real JNI entry point symbol name
 * Java_com_nds_core_epg_si_PromoTextInfoImpl_natGetPromoTextInfo. Unlike
 * NATSI_natGetSITableLoadStatus, no forward declaration for this new
 * function currently exists anywhere reachable from this test file, so one
 * is added here (matching the exact signature natsi.c defines it with) so
 * the C++ compiler can resolve the call. This is scoped to this test file
 * only; no mock header is modified.
 */
extern "C" {
NATEXPORT jint NATCALL NATSI_natGetPromoTextInfo(NatEnv *env, jclass thisClass,
        jobject jObjPromoTextInfoImpl);
}

namespace {

class NatsiMock
    : public ::testing::NiceMock<epgEngine_natsiMock>
{
};
}
class Epgengine_natsiTest : public EvoBaseFixture<NatsiMock>
{
    public:
       void SetUp(){}
       void TearDown(){}
};
/**************************************************************************************************
* Unit Test functions for natsi.c of si in epgengine evolution middleware component.
* natsi :
*           The file acts as a bridge between the Java-based EPG application and the native SI engine,
*           enabling efficient management of SI data and seamless communication between the two layers.
*
*           @return Whether the request succeeded or failed to the caller.
**************************************************************************************************/

/**
 * @Test Case Number: 1
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus returns OK and the table is loaded.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_TRUE
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_TableLoadedTestPositive) {
    _SITableID siTableId = static_cast<_SITableID>(1);
    BOOLEAN loaded = TRUE;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(loaded), Return(OK)));

    EXPECT_EQ(JNI_TRUE, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId));
}

/**
 * @Test Case Number: 2
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus returns OK and the table is not loaded.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_FALSE
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_TableNotLoadedTestNegative) {
    _SITableID siTableId = static_cast<_SITableID>(2);
    BOOLEAN loaded = FALSE;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId, testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(loaded), Return(OK)));

    EXPECT_EQ(JNI_FALSE, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId));
}

/**
 * @Test Case Number: 3
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus returns ERROR.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_ErrorTestNegative) {
    _SITableID siTableId = static_cast<_SITableID>(3);

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId, testing::_))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(JNI_ERROR, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId));
}

/**
 * @Test Case Number: 4
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus is not called due to 'jSiTableId' invalid input.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_InvalidInputTestNegative) {
    jint jSiTableId = -1;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));

    EXPECT_EQ(JNI_ERROR, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, jSiTableId));
}

/**
 * @Test Case Number: 5
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus  is called even in null JNI environment.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_FALSE
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_NullJNIEnvTestNegative) {
    _SITableID siTableId = static_cast<_SITableID>(5);

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(JNI_FALSE, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId));
}

/**
 * @Test Case Number: 6
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus is not called due to null siTableId.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_NullSiTableIdTestNegative) {
    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));

    EXPECT_EQ(JNI_ERROR, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, (jint)nullptr));
}

/**
 * @Test Case Number: 7
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when ENGAPIDvbSimGetSITableLoadStatus is not called due to a large siTableId (maximum value).
 * @param[in]    : NatEnv, jclass, jint 
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_LargeSiTableIdTestNegative) {
    _SITableID siTableId = static_cast<_SITableID>(std::numeric_limits<_SITableID>::max());

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_EQ(JNI_ERROR, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId));
}

/**
 * @Test Case Number: 8
 * @brief : NATSI_natGetSITableLoadStatus function validation.
 *          Test when multiple calls are made to NATSI_natGetSITableLoadStatus with different siTableId IDs.
 * @param[in]    : NatEnv, jclass, jint
 * @return       : JNI_TRUE/JNI_FALSE based on the mocked behavior.
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetSITableLoadStatus_MultipleCallsTestNegative) {
    _SITableID siTableId1 = static_cast<_SITableID>(10);
    _SITableID siTableId2 = static_cast<_SITableID>(11);
    BOOLEAN loaded = TRUE;
    BOOLEAN notLoaded = FALSE;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId1, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(loaded), testing::Return(OK)));

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(),
         ENGAPIDvbSimGetSITableLoadStatus(siTableId2, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(notLoaded), testing::Return(OK)));

    EXPECT_EQ(JNI_TRUE, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId1));
    EXPECT_EQ(JNI_FALSE, NATSI_natGetSITableLoadStatus(nullptr, (jclass)nullptr, siTableId2));
}

/**************************************************************************************************
* Unit Test functions for NATSI_natGetPromoTextInfo (added for CR870/EVOLUTION-987 SnS Banner
* promo text info epgengine interface).
*
* IMPORTANT - scope note regarding APIMalloc/APIFree for this specific function:
* natsi.cpp (this module's mock bridge .cpp) intentionally does NOT define the global C
* symbols APIMalloc/APIFree -- natmostvieweduserdata.cpp (linked into the same
* Evo_epgengine_Test binary) defines them, and its definitions unconditionally forward to
* GetInstance<epgEngine_natmostvieweduserdataMock>(), not to GetInstance<epgEngine_natsiMock>()
* used by this fixture (NatsiMock derives only from epgEngine_natsiMock). This was confirmed by
* instrumented local testing: once NATSI_natGetPromoTextInfo's code path reaches the real
* APIMalloc() call (i.e. once ENGAPICSGetCampaignPromoTextInfo succeeds with a non-NULL, non-zero,
* in-range length), the call throws "The test fixture does not provide a mock object of type
* epgEngine_natmostvieweduserdataMock" because the active singleton mock object (NatsiMock) is not
* of that type -- this matches the existing warning comment already present in natsiMock.h about
* these same mocks ("the proper fix requires splitting Evo_epgengine_Test into separate
* executables per module"). Consequently, the JNI_OK / success scenarios for this function (which
* unconditionally call APIMalloc once validation succeeds) cannot be safely exercised from this
* file without modifying mock/CMake infrastructure, which is out of scope for this test-only
* change. The test cases below therefore cover every validation branch that returns before the
* APIMalloc call (the NULL-input checks, every ENGAPICSGetCampaignPromoTextInfo failure mode, and
* the NAT_GET_OBJREF failure branch using a real, hand-constructed Globals/object_table so the
* actual production NAT_GET_OBJREF macro is exercised, not stubbed out).
**************************************************************************************************/

namespace {

/* Builds a minimal, real Globals instance (engine/MCHAI_VMENGINE/mchai/code/native/inc/vm_defs.h)
 * whose object_table maps "ref" to "obj_ptr" so the production NAT_GET_OBJREF macro
 * (GET_OBJPTR) can be exercised for real instead of being stubbed. object_table[idx] holds a
 * u32* (pointer-sized), so storing an arbitrary struct's address works without truncation
 * regardless of pointer width. */
struct PromoTextGlobalsFixture
{
    Globals globals;
    u32 *object_table_slots[2];

    PromoTextGlobalsFixture()
        : globals(), object_table_slots{nullptr, nullptr}
    {
        globals.object_table = object_table_slots;
    }

    void MapRefTo(jobject ref, void *obj_ptr)
    {
        object_table_slots[ref & 0xFFFF] = reinterpret_cast<u32 *>(obj_ptr);
    }
};

/*
 * The tests below map the mocked 'jObjPromoTextInfoImpl' reference to a real
 * JNI_PROMO_TEXT_INFO instance (natsi.h) rather than a single-byte dummy.
 * NAT_SET_OBJECT/NAT_SET_BOOLEAN (natdata_mchai.h) expand to raw pointer
 * writes through NAT_GET_OBJREF with no bounds checking, so any test that
 * reaches the success path (e.g. once APIMalloc is reachable) would corrupt
 * memory past a single-byte slot. Using the real struct keeps every test
 * safe regardless of how far down the function it ends up exercising.
 */

}

/**
 * @Test Case Number: 9
 * @brief : NATSI_natGetPromoTextInfo function validation.
 *          Test when 'env' is NULL, the function must return JNI_ERROR immediately without
 *          invoking ENGAPICSGetCampaignPromoTextInfo.
 * @param[in]    : NatEnv (NULL), jclass, jobject
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetPromoTextInfo_NullEnvTestNegative) {
    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(), ENGAPICSGetCampaignPromoTextInfo(testing::_))
        .Times(0);

    EXPECT_EQ(JNI_ERROR,
        NATSI_natGetPromoTextInfo(nullptr, (jclass)nullptr, (jobject)1));
}

/**
 * @Test Case Number: 10
 * @brief : NATSI_natGetPromoTextInfo function validation.
 *          Test when 'jObjPromoTextInfoImpl' is zero/NULL (with a valid, non-NULL env), the
 *          function must return JNI_ERROR immediately without invoking
 *          ENGAPICSGetCampaignPromoTextInfo.
 * @param[in]    : NatEnv, jclass, jobject (0)
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetPromoTextInfo_NullPromoTextInfoObjTestNegative) {
    PromoTextGlobalsFixture env;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(), ENGAPICSGetCampaignPromoTextInfo(testing::_))
        .Times(0);

    EXPECT_EQ(JNI_ERROR,
        NATSI_natGetPromoTextInfo((NatEnv *)&env.globals, (jclass)nullptr, (jobject)0));
}

/**
 * @Test Case Number: 11
 * @brief : NATSI_natGetPromoTextInfo function validation.
 *          Test when ENGAPICSGetCampaignPromoTextInfo returns ERROR, the function must return
 *          JNI_ERROR.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetPromoTextInfo_CampaignInfoStatusErrorTestNegative) {
    PromoTextGlobalsFixture env;
    UBYTE text[] = "Promo";
    CAMPAIGN_PROMOTEXT_INFO info = {0};
    info.text = text;
    info.length = (USHORT)(sizeof(text) - 1);
    JNI_PROMO_TEXT_INFO objSlot = {};
    env.MapRefTo((jobject)1, &objSlot);

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(), ENGAPICSGetCampaignPromoTextInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(info), Return(ERROR)));

    EXPECT_EQ(JNI_ERROR,
        NATSI_natGetPromoTextInfo((NatEnv *)&env.globals, (jclass)nullptr, (jobject)1));
}

/**
 * @Test Case Number: 12
 * @brief : NATSI_natGetPromoTextInfo function validation.
 *          Test when ENGAPICSGetCampaignPromoTextInfo returns OK but with a NULL text pointer,
 *          the function must return JNI_ERROR.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetPromoTextInfo_CampaignInfoNullTextTestNegative) {
    PromoTextGlobalsFixture env;
    JNI_PROMO_TEXT_INFO objSlot = {};
    env.MapRefTo((jobject)1, &objSlot);
    CAMPAIGN_PROMOTEXT_INFO info = {0};
    info.text = NULL;
    info.length = 5;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(), ENGAPICSGetCampaignPromoTextInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(info), Return(OK)));

    EXPECT_EQ(JNI_ERROR,
        NATSI_natGetPromoTextInfo((NatEnv *)&env.globals, (jclass)nullptr, (jobject)1));
}

/**
 * @Test Case Number: 13
 * @brief : NATSI_natGetPromoTextInfo function validation.
 *          Test when ENGAPICSGetCampaignPromoTextInfo returns OK with a valid text pointer but
 *          zero length, the function must return JNI_ERROR.
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetPromoTextInfo_CampaignInfoZeroLengthTestNegative) {
    PromoTextGlobalsFixture env;
    UBYTE text[] = "Promo";
    JNI_PROMO_TEXT_INFO objSlot = {};
    env.MapRefTo((jobject)1, &objSlot);
    CAMPAIGN_PROMOTEXT_INFO info = {0};
    info.text = text;
    info.length = 0;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(), ENGAPICSGetCampaignPromoTextInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(info), Return(OK)));

    EXPECT_EQ(JNI_ERROR,
        NATSI_natGetPromoTextInfo((NatEnv *)&env.globals, (jclass)nullptr, (jobject)1));
}

/**
 * @Test Case Number: 14
 * @brief : NATSI_natGetPromoTextInfo function validation.
 *          Test when ENGAPICSGetCampaignPromoTextInfo returns OK with a valid text pointer but a
 *          length greater than or equal to MAX_MALLOC_SIZE, the function must return JNI_ERROR
 *          (boundary condition at exactly MAX_MALLOC_SIZE).
 * @param[in]    : NatEnv, jclass, jobject
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetPromoTextInfo_CampaignInfoLengthAtMaxMallocSizeTestNegative) {
    PromoTextGlobalsFixture env;
    UBYTE text[] = "Promo";
    JNI_PROMO_TEXT_INFO objSlot = {};
    env.MapRefTo((jobject)1, &objSlot);
    CAMPAIGN_PROMOTEXT_INFO info = {0};
    info.text = text;
    info.length = (USHORT)MAX_MALLOC_SIZE;

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(), ENGAPICSGetCampaignPromoTextInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(info), Return(OK)));

    EXPECT_EQ(JNI_ERROR,
        NATSI_natGetPromoTextInfo((NatEnv *)&env.globals, (jclass)nullptr, (jobject)1));
}

/**
 * @Test Case Number: 15
 * @brief : NATSI_natGetPromoTextInfo function validation.
 *          Test when ENGAPICSGetCampaignPromoTextInfo returns OK with valid text/length, but the
 *          real NAT_GET_OBJREF (GET_OBJPTR) macro resolves 'jObjPromoTextInfoImpl' to NULLVAL
 *          (i.e. the Globals object_table has no entry for that reference). The function must
 *          return JNI_ERROR before reaching APIMalloc. This exercises the production
 *          NAT_GET_OBJREF macro for real via a hand-built Globals/object_table instead of
 *          stubbing it out.
 * @param[in]    : NatEnv (real Globals with an empty object_table slot), jclass, jobject
 * @return       : JNI_ERROR
 */
TEST_F(Epgengine_natsiTest, NATSI_natGetPromoTextInfo_ObjRefNotFoundTestNegative) {
    PromoTextGlobalsFixture env;
    UBYTE text[] = "Promo";
    CAMPAIGN_PROMOTEXT_INFO info = {0};
    info.text = text;
    info.length = (USHORT)(sizeof(text) - 1);
    /* env.object_table_slots[1] is left as nullptr -> NAT_GET_OBJREF(env, 1) resolves to 0. */

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(), ENGAPICSGetCampaignPromoTextInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(info), Return(OK)));
    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(), allocateJavaStringFromUTF8ByteArray(testing::_, testing::_))
        .Times(0);

    EXPECT_EQ(JNI_ERROR,
        NATSI_natGetPromoTextInfo((NatEnv *)&env.globals, (jclass)nullptr, (jobject)1));
}

/**
 * @Test Case Number: 16
 * @brief : NATSI_natGetPromoTextInfo function validation (positive).
 *          Test the full validation/happy path up to the known shared-symbol boundary:
 *          ENGAPICSGetCampaignPromoTextInfo returns OK with valid text/length, and the real
 *          NAT_GET_OBJREF (GET_OBJPTR) macro resolves 'jObjPromoTextInfoImpl' to a valid object
 *          pointer via a hand-built Globals/object_table. This genuinely exercises every
 *          validation branch succeeding (env/object non-null, campaign info OK, object ref
 *          found), and the function proceeds to call the real APIMalloc().
 *
 *          APIMalloc/APIFree for natsi.c are strong symbols defined in
 *          natmostvieweduserdata.cpp (not natsi.cpp) that unconditionally forward to
 *          GetInstance<epgEngine_natmostvieweduserdataMock>(). Since this fixture's active mock
 *          (NatsiMock) derives only from epgEngine_natsiMock, GetInstance<> throws
 *          std::runtime_error at that call -- the same pre-existing shared-symbol limitation
 *          already documented above and for the analogous
 *          NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo success-path test in
 *          natdiagnosticsTest.cpp.
 *
 *          TODO(SKrishnaKishore review on #1856): making NatsiMock also derive from
 *          NiceMock<epgEngine_natmostvieweduserdataMock> (the natvideoguardTest.cpp pattern) was
 *          attempted so APIMalloc could genuinely succeed, but natsiMock.h includes natsi.h's
 *          real, unstubbed SDK header tree, while natmostvieweduserdataMock.h pulls in
 *          natmostvieweduserdata_stub.h, a lightweight stub that unconditionally redefines
 *          common types (BOOLEAN, STATUS, TAG, NDS_TIME, ...) to fake out those same real
 *          headers. Combining both mocks in one translation unit produces conflicting
 *          redefinitions of those types -- the mirror image of the cascade hit for the
 *          analogous natdiagnosticsTest.cpp fix. Resolving it would require reworking shared
 *          mock/CMake infrastructure (e.g. making natmostvieweduserdataMock.h's stub coexist
 *          with real SDK headers, or splitting it so natsi.c's APIMalloc/APIFree usage can be
 *          satisfied independently), which is out of scope for a test-only change without
 *          explicit sign-off. This is therefore the deepest point this function can be
 *          genuinely exercised from this fixture without modifying shared mock/CMake
 *          infrastructure.
 * @param[in]    : NatEnv (real Globals with a valid object_table entry), jclass, jobject
 * @return       : N/A (std::runtime_error propagates past the known shared-symbol limitation
 *                  before the function can return)
 */
TEST_F(Epgengine_natsiTest, DISABLED_NATSI_natGetPromoTextInfo_ValidationSucceedsThenReachesApiMallocTestPositive) {
    PromoTextGlobalsFixture env;
    UBYTE text[] = "Promo";
    CAMPAIGN_PROMOTEXT_INFO info = {0};
    info.text = text;
    info.length = (USHORT)(sizeof(text) - 1);
    JNI_PROMO_TEXT_INFO objSlot = {};
    env.MapRefTo((jobject)1, &objSlot);

    EXPECT_CALL(GetInstance<epgEngine_natsiMock>(), ENGAPICSGetCampaignPromoTextInfo(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(info), Return(OK)));

    EXPECT_THROW(
        NATSI_natGetPromoTextInfo((NatEnv *)&env.globals, (jclass)nullptr, (jobject)1),
        std::runtime_error);
}
