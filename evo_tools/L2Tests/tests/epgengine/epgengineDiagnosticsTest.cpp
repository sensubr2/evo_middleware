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
 * epgengineDiagnosticsTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 18-11-2026
 *
 * @brief L2 component test implementation for
 * NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo, defined in
 * natdiagnostics.c (gated by FEATURE_CHANNEL_SEGMENTATION).
 *
 * Test coverage:
 *   natdiagnostics.c — Channel Segmentation diagnostics JNI bridge:
 *     NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo (4 tests)
 *
 * Total: 4 test cases
 */

#include "epgengineTest.h"
#include <cstring>

using namespace ::testing;

#ifdef FEATURE_CHANNEL_SEGMENTATION

/* ============================================================ */
/* natdiagnostics.c — NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo */
/* ============================================================ */

/**
 * @Test Case Number: 1
 * @brief: env == NULL → JNI_ERROR
 * @details: NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo must
 *           reject a NULL NatEnv pointer before calling
 *           ENGAPICSGetDiagnosticsInfo.
 * @param[in]  env = NULL, jChannelSegmentationDiagnostics = non-zero
 * @return  JNI_ERROR
 */
TEST_F(epgengineComponentTest,
       NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_NullEnv_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPICSGetDiagnosticsInfo(_))
        .Times(0);

    jint result = NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo(
        NULL, 0, (jobject)1);

    EXPECT_EQ(result, JNI_ERROR);
}

/**
 * @Test Case Number: 2
 * @brief: jChannelSegmentationDiagnostics == 0 → JNI_ERROR
 * @details: NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo must
 *           reject a 0 (null) target object reference before calling
 *           ENGAPICSGetDiagnosticsInfo.
 * @param[in]  env = non-NULL, jChannelSegmentationDiagnostics = 0
 * @return  JNI_ERROR
 */
TEST_F(epgengineComponentTest,
       NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_NullOutputObject_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPICSGetDiagnosticsInfo(_))
        .Times(0);

    jint result = NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo(
        (NatEnv *)1, 0, 0);

    EXPECT_EQ(result, JNI_ERROR);
}

/**
 * @Test Case Number: 3
 * @brief: ENGAPICSGetDiagnosticsInfo returns ERROR → JNI_ERROR
 * @details: When the backend ENGAPICSGetDiagnosticsInfo call fails, the
 *           JNI bridge must not attempt serialisation and must return
 *           JNI_ERROR.
 * @param[in]  env = non-NULL, jChannelSegmentationDiagnostics = non-zero
 * @return  JNI_ERROR
 */
TEST_F(epgengineComponentTest,
       NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_GetDiagnosticsInfoFails_TestNegative)
{
    EXPECT_CALL(GetAppEngineMock(), ENGAPICSGetDiagnosticsInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    jint result = NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo(
        (NatEnv *)1, 0, (jobject)1);

    EXPECT_EQ(result, JNI_ERROR);
}

/**
 * @Test Case Number: 4
 * @brief: ENGAPICSGetDiagnosticsInfo succeeds → JNI_OK
 * @details: When the backend ENGAPICSGetDiagnosticsInfo call succeeds, the
 *           JNI bridge serialises the CS_DIAGNOSTICS_INFO into the target
 *           Java object (via JavaStringFromCByteArray and
 *           JavaShortArrayFromCUByteArray, both real natutil.c functions
 *           compiled in this target) and returns JNI_OK. The test asserts
 *           the actual values recorded by NAT_SET_INT (profile_version,
 *           campaign_version, schema_version) via the write-capture added
 *           to natdiagnostics_stub.h, instead of only checking the return
 *           status.
 * @param[in]  env = non-NULL, jChannelSegmentationDiagnostics = non-zero
 * @return  JNI_OK
 */
TEST_F(epgengineComponentTest,
       NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_Success_TestPositive)
{
    CS_DIAGNOSTICS_INFO cs_diagnostics;
    memset(&cs_diagnostics, 0, sizeof(cs_diagnostics));
    cs_diagnostics.profile_version = 1;
    cs_diagnostics.campaign_version = 2;
    cs_diagnostics.schema_version = 3;
    cs_diagnostics.num_profile = 1;
    cs_diagnostics.applicable_profiles[0] = 5;
    strcpy((char *)cs_diagnostics.profile_file_name, "profile.bin");
    strcpy((char *)cs_diagnostics.campaign_file_name, "campaign.bin");

    NATDIAGNOSTICS_TestResetCapturedFields();

    EXPECT_CALL(GetAppEngineMock(), ENGAPICSGetDiagnosticsInfo(_))
        .Times(1)
        .WillOnce(DoAll(
            WithArg<0>(Invoke([cs_diagnostics](void *diagnostics) {
                memcpy(diagnostics, &cs_diagnostics, sizeof(cs_diagnostics));
            })),
            Return(OK)));

    /* SerialiseChannelSegmentationDiagnosticsInfo calls the real natutil.c
     * JavaStringFromCByteArray helper twice (profile_file_name and
     * campaign_file_name) and JavaShortArrayFromCUByteArray once
     * (applicable_profiles). JavaStringFromCByteArray itself calls
     * APIStrLen (mocked here via epgengineSiMock) to determine the
     * string length. */
    EXPECT_CALL(GetCoreMock(), APIStrLen(_, _))
        .Times(2)
        .WillOnce(DoAll(SetArgPointee<1>((USHORT)strlen("profile.bin")), Return(OK)))
        .WillOnce(DoAll(SetArgPointee<1>((USHORT)strlen("campaign.bin")), Return(OK)));

    jint result = NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo(
        (NatEnv *)1, 0, (jobject)1);

    EXPECT_EQ(result, JNI_OK);
    EXPECT_EQ(NATDIAGNOSTICS_TestGetCapturedInt("profile_version"),
              (long)cs_diagnostics.profile_version);
    EXPECT_EQ(NATDIAGNOSTICS_TestGetCapturedInt("campaign_version"),
              (long)cs_diagnostics.campaign_version);
    EXPECT_EQ(NATDIAGNOSTICS_TestGetCapturedInt("schema_version"),
              (long)cs_diagnostics.schema_version);
}

#endif /* FEATURE_CHANNEL_SEGMENTATION */
