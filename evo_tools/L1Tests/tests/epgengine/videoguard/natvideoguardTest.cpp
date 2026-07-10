/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the
 * terms of the licence that you have entered into with Synamedia
 * Limited. Use of this material without an express license from
 * Synamedia Limited shall be an infringement of copyright and any
 * other intellectual property rights that may be incorporated with
 * this material.
 */

/**
 * ============================
 * natvideoguardTest.cpp
 * ============================
 *
 * @brief This file contains the Test case implementation for the
 *        FEATURE_FP_MONITORING (EVOLUTION-321) additions to
 *        \epgengine\Native\code\com\nds\epg\videoguard\natvideoguard.c
 *        It has UNIT test cases for
 *        NATVIDEOGUARD_natSetFPSanctionOSDListener,
 *        NotifyJava_FPSanctionOSD, and
 *        NATVIDEOGUARD_natFPMonitorClearSanctionState.
 *
 *        Scope: ONLY the new FP monitoring timer/callback support
 *        added by this PR is tested here. All other pre-existing
 *        natvideoguard.c functionality is out of scope for this
 *        suite.
 */

#include <gtest/gtest.h>
/* The genuine stdvm NAT JNI helper functions NatGetObjClass /
 * NatGetMethodID / NatSetPersistObject / NatClearPersistObject that
 * NATVIDEOGUARD_natSetFPSanctionOSDListener calls are the SAME
 * functions already mocked (and defined once, to avoid duplicate
 * symbols) by the existing natqrcode L1 suite. Per the existing
 * framework, this suite reuses that suite's mock class for those
 * calls instead of inventing a second, conflicting definition.
 * natqrcodeMock.h is included first so natQrCode.h's type definitions
 * take precedence and natvideoguard_stub.h guards avoid any conflict. */
#include "natqrcodeMock.h"
#include "natvideoguardMock.h"

namespace {

class NatvideoguardMock
    : public ::testing::NiceMock<epgEngine_natvideoguardMock>,
      public ::testing::NiceMock<epgEngine_natqrcodeMock>
{
};
}

class Epgengine_natvideoguardTest : public EvoBaseFixture<NatvideoguardMock>
{
public:
    void SetUp() {}
    void TearDown() {}
};

/**************************************************************************************************
* Unit Test functions for the FP monitoring additions to natvideoguard.c in the epgengine
* evolution middleware component (EVOLUTION-321).
*
*           TEST ORGANIZATION BY FUNCTION:
*           - NATVIDEOGUARD_natSetFPSanctionOSDListener: Tests 1-6
*           - NotifyJava_FPSanctionOSD: Tests 7-8
*           - NATVIDEOGUARD_natFPMonitorClearSanctionState: Tests 9-10
*           Total: 10 test cases covering the new FP monitoring callback support.
**************************************************************************************************/

/**
 * ============================
 * NATVIDEOGUARD_natSetFPSanctionOSDListener Function Tests (Tests 1-6)
 * ============================
 */

/**
 * @Test Case Number: 1
 * @brief: NATVIDEOGUARD_natSetFPSanctionOSDListener function validation.
 *         Test deregistration when env is NULL.
 * @details: Verify that when env is NULL, the function deregisters the
 *           FP sanction OSD handler (passing NULL) and does NOT attempt
 *           to clear a persisted object since none has been set yet.
 * @param[in]    : NatEnv = NULL, jclass, jobject = 0x2000
 * @return       : None
 **/
TEST_F(Epgengine_natvideoguardTest,
    NATVIDEOGUARD_natSetFPSanctionOSDListener_NullEnvTestNegative) {
    jobject mockCallback = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));

    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        EPGAPIRegisterFPMonitorSanctionOSDHandler(
            static_cast<FPMonitorSanctionOSDHandler>(NULL)))
        .Times(1);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatClearPersistObject(testing::_, testing::_))
        .Times(0);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
        NULL, 0, mockCallback);
}

/**
 * @Test Case Number: 2
 * @brief: NATVIDEOGUARD_natSetFPSanctionOSDListener function validation.
 *         Test deregistration when callbackObject is 0.
 * @details: Verify that when callbackObject is 0 (with a valid env), the
 *           function deregisters the FP sanction OSD handler and does
 *           NOT attempt to clear a persisted object since none has been
 *           set yet.
 * @param[in]    : NatEnv = valid, jclass, jobject = 0
 * @return       : None
 **/
TEST_F(Epgengine_natvideoguardTest,
    NATVIDEOGUARD_natSetFPSanctionOSDListener_ZeroCallbackObjectTestNegative) {
    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        EPGAPIRegisterFPMonitorSanctionOSDHandler(
            static_cast<FPMonitorSanctionOSDHandler>(NULL)))
        .Times(1);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatClearPersistObject(testing::_, testing::_))
        .Times(0);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, 0);
}

/**
 * @Test Case Number: 3
 * @brief: NATVIDEOGUARD_natSetFPSanctionOSDListener function validation.
 *         Test deregistration clears a previously-persisted object.
 * @details: Verify that after a successful registration has persisted a
 *           callback object, a subsequent deregistration call (env or
 *           callbackObject invalid) clears the previously persisted
 *           object via NAT_CLEAR_PERSIST_OBJECT and resets the internal
 *           callback state.
 * @param[in]    : NatEnv = valid then NULL, jclass, jobject
 * @return       : None
 **/
TEST_F(Epgengine_natvideoguardTest,
    NATVIDEOGUARD_natSetFPSanctionOSDListener_DeregisterClearsPersistedObjectTestPositive) {
    jobject mockCallback = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));

    /* First, register successfully so a callback object gets persisted. */
    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatGetObjClass(testing::_, mockCallback))
        .Times(1)
        .WillOnce(Return(static_cast<jclass>(0x3000)));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatGetMethodID(testing::_, static_cast<jclass>(0x3000),
            testing::StrEq("onFPSanctionOSD"), testing::StrEq("(I)V")))
        .Times(1)
        .WillOnce(Return(reinterpret_cast<jmethodID>(0x4000)));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatSetPersistObject(testing::_, mockCallback))
        .Times(1)
        .WillOnce(Return(mockCallback));

    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        EPGAPIRegisterFPMonitorSanctionOSDHandler(testing::_))
        .Times(1);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockCallback);

    /* Now deregister; the previously persisted object must be cleared. */
    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        EPGAPIRegisterFPMonitorSanctionOSDHandler(
            static_cast<FPMonitorSanctionOSDHandler>(NULL)))
        .Times(1);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatClearPersistObject(testing::_, mockCallback))
        .Times(1);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
        NULL, 0, mockCallback);
}

/**
 * @Test Case Number: 4
 * @brief: NATVIDEOGUARD_natSetFPSanctionOSDListener function validation.
 *         Test registration aborts when NAT_GET_OBJCLASSREF returns NULL.
 * @details: Verify that when NatGetObjClass (NAT_GET_OBJCLASSREF) returns
 *           NULL for a valid env and callbackObject, the function does
 *           NOT look up the method, does NOT persist the object, and
 *           does NOT register the FP sanction OSD handler.
 * @param[in]    : NatEnv = valid, jclass, jobject = 0x2000
 * @return       : None
 **/
TEST_F(Epgengine_natvideoguardTest,
    NATVIDEOGUARD_natSetFPSanctionOSDListener_NullClassRefTestNegative) {
    jobject mockCallback = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatGetObjClass(testing::_, mockCallback))
        .Times(1)
        .WillOnce(Return(static_cast<jclass>(0)));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatGetMethodID(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatSetPersistObject(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        EPGAPIRegisterFPMonitorSanctionOSDHandler(testing::_))
        .Times(0);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockCallback);
}

/**
 * @Test Case Number: 5
 * @brief: NATVIDEOGUARD_natSetFPSanctionOSDListener function validation.
 *         Test successful registration path.
 * @details: Verify that with a valid env and non-zero callbackObject,
 *           and NAT_GET_OBJCLASSREF returning a valid class reference,
 *           the function looks up the "onFPSanctionOSD"/"(I)V" method,
 *           persists the callback object via NAT_SET_PERSIST_OBJECT,
 *           and registers NotifyJava_FPSanctionOSD via
 *           EPGAPIRegisterFPMonitorSanctionOSDHandler.
 * @param[in]    : NatEnv = valid, jclass, jobject = 0x2000
 * @return       : None
 **/
TEST_F(Epgengine_natvideoguardTest,
    NATVIDEOGUARD_natSetFPSanctionOSDListener_SuccessfulRegistrationTestPositive) {
    jobject mockCallback = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatGetObjClass(testing::_, mockCallback))
        .Times(1)
        .WillOnce(Return(static_cast<jclass>(0x3000)));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatGetMethodID(testing::_, static_cast<jclass>(0x3000),
            testing::StrEq("onFPSanctionOSD"), testing::StrEq("(I)V")))
        .Times(1)
        .WillOnce(Return(reinterpret_cast<jmethodID>(0x4000)));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatSetPersistObject(testing::_, mockCallback))
        .Times(1)
        .WillOnce(Return(mockCallback));

    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        EPGAPIRegisterFPMonitorSanctionOSDHandler(testing::_))
        .Times(1);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockCallback);
}

/**
 * @Test Case Number: 6
 * @brief: NATVIDEOGUARD_natSetFPSanctionOSDListener function validation.
 *         Test repeated successful registrations replace the previous
 *         callback state.
 * @details: Verify that calling the registration path twice with two
 *           different callback objects results in the second
 *           registration's callback object being persisted, and the
 *           handler being (re-)registered both times.
 * @param[in]    : NatEnv = valid, jclass, jobject = 0x2000 then 0x2001
 * @return       : None
 **/
TEST_F(Epgengine_natvideoguardTest,
    NATVIDEOGUARD_natSetFPSanctionOSDListener_RepeatedRegistrationTestPositive) {
    jobject mockCallback1 = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    jobject mockCallback2 = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2001));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatGetObjClass(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(Return(static_cast<jclass>(0x3000)));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatGetMethodID(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(Return(reinterpret_cast<jmethodID>(0x4000)));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatSetPersistObject(testing::_, mockCallback1))
        .Times(1)
        .WillOnce(Return(mockCallback1));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatSetPersistObject(testing::_, mockCallback2))
        .Times(1)
        .WillOnce(Return(mockCallback2));

    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        EPGAPIRegisterFPMonitorSanctionOSDHandler(testing::_))
        .Times(2);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockCallback1);
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockCallback2);
}

/**
 * ============================
 * NotifyJava_FPSanctionOSD Function Tests (Tests 7-8)
 * ============================
 */

/**
 * @Test Case Number: 7
 * @brief: NotifyJava_FPSanctionOSD function validation.
 *         Test callback invocation when a method has been registered.
 * @details: Verify that after a successful listener registration (which
 *           sets the internal method/object/gEnv state),
 *           NotifyJava_FPSanctionOSD invokes CALL_VOID_METHOD_NPARAMS
 *           with the auto_tune_time value and returns OK.
 * @param[in]    : UBYTE auto_tune_time = 30
 * @return       : OK
 **/
TEST_F(Epgengine_natvideoguardTest,
    NotifyJava_FPSanctionOSD_MethodRegisteredTestPositive) {
    jobject mockCallback = reinterpret_cast<jobject>(reinterpret_cast<void*>(0x2000));
    UBYTE autoTuneTime = 30;

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatGetObjClass(testing::_, mockCallback))
        .Times(1)
        .WillOnce(Return(static_cast<jclass>(0x3000)));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatGetMethodID(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(reinterpret_cast<jmethodID>(0x4000)));

    EXPECT_CALL(GetInstance<epgEngine_natqrcodeMock>(),
        NatSetPersistObject(testing::_, mockCallback))
        .Times(1)
        .WillOnce(Return(mockCallback));

    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        EPGAPIRegisterFPMonitorSanctionOSDHandler(testing::_))
        .Times(1);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
        reinterpret_cast<NatEnv*>(0x1234), 0, mockCallback);

    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        NatCallVoidMethodNParams(testing::_, reinterpret_cast<void*>(0x4000),
            mockCallback, 0, 1, static_cast<jint>(autoTuneTime)))
        .Times(1);

    EXPECT_EQ(OK, NotifyJava_FPSanctionOSD(autoTuneTime));
}

/**
 * @Test Case Number: 8
 * @brief: NotifyJava_FPSanctionOSD function validation.
 *         Test callback invocation when no method has been registered.
 * @details: Verify that when no FP sanction OSD listener has been
 *           registered (FPSanctionOSDCallbackMeth is NULLVAL),
 *           NotifyJava_FPSanctionOSD returns ERROR without invoking
 *           CALL_VOID_METHOD_NPARAMS.
 * @param[in]    : UBYTE auto_tune_time = 45
 * @return       : ERROR
 **/
TEST_F(Epgengine_natvideoguardTest,
    NotifyJava_FPSanctionOSD_NoMethodRegisteredTestNegative) {
    UBYTE autoTuneTime = 45;

    /* Ensure any callback state from a previous test is cleared. */
    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        EPGAPIRegisterFPMonitorSanctionOSDHandler(
            static_cast<FPMonitorSanctionOSDHandler>(NULL)))
        .Times(1);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener(
        NULL, 0, 0);

    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        NatCallVoidMethodNParams(testing::_, testing::_, testing::_,
            testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_EQ((STATUS)ERROR, NotifyJava_FPSanctionOSD(autoTuneTime));
}

/**
 * ============================
 * NATVIDEOGUARD_natFPMonitorClearSanctionState Function Tests (Tests 9-10)
 * ============================
 */

/**
 * @Test Case Number: 9
 * @brief: NATVIDEOGUARD_natFPMonitorClearSanctionState function validation.
 *         Test the function unconditionally calls
 *         ENGAPIFPMonitorClearSanctionState with a valid env.
 * @details: Verify that with a valid (non-NULL) env, the function
 *           calls ENGAPIFPMonitorClearSanctionState exactly once.
 * @param[in]    : NatEnv = valid, jclass
 * @return       : None
 **/
TEST_F(Epgengine_natvideoguardTest,
    NATVIDEOGUARD_natFPMonitorClearSanctionState_ValidEnvTestPositive) {
    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        ENGAPIFPMonitorClearSanctionState())
        .Times(1);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natFPMonitorClearSanctionState(
        reinterpret_cast<NatEnv*>(0x1234), 0);
}

/**
 * @Test Case Number: 10
 * @brief: NATVIDEOGUARD_natFPMonitorClearSanctionState function validation.
 *         Test the function unconditionally calls
 *         ENGAPIFPMonitorClearSanctionState even with a NULL env.
 * @details: Verify that the function is a simple passthrough that does
 *           not check env before calling
 *           ENGAPIFPMonitorClearSanctionState, so it is invoked exactly
 *           once even when env is NULL.
 * @param[in]    : NatEnv = NULL, jclass
 * @return       : None
 **/
TEST_F(Epgengine_natvideoguardTest,
    NATVIDEOGUARD_natFPMonitorClearSanctionState_NullEnvTestPositive) {
    EXPECT_CALL(GetInstance<epgEngine_natvideoguardMock>(),
        ENGAPIFPMonitorClearSanctionState())
        .Times(1);

    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natFPMonitorClearSanctionState(
        NULL, 0);
}
