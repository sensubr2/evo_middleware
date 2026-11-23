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
 * epgenginePromoTextTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 18-11-2026
 *
 * @brief L2 component test implementation for NATSI_natGetPromoTextInfo,
 * defined in natsi.c (gated by FEATURE_CHANNEL_SEGMENTATION, PR #1854).
 *
 * natsi.c is compiled with the REAL production jni.h/natdata_mchai.h
 * types (-DMCHAI_REAL_JNI_H, see CMakeLists.txt), because it includes
 * natdata_mchai.h directly (unlike nathdmicec.c/natvideoguard.c/
 * natdiagnostics.c, which are compiled against this directory's plain-C
 * jni.h stub). There is no real JVM available in this L2 harness, so only
 * the early-return branches of NATSI_natGetPromoTextInfo that are
 * reachable BEFORE its first NAT_GET_OBJREF() call are exercised here:
 *   - env == NULL
 *   - jObjPromoTextInfoImpl == 0
 *   - ENGAPICSGetCampaignPromoTextInfo() returns a non-OK status
 *   - promotext_info.text == NULL
 *   - promotext_info.length == 0
 *   - promotext_info.length >= MAX_MALLOC_SIZE
 * No test exercises code past the first NAT_GET_OBJREF() call: that macro
 * expands to GET_OBJPTR(), a real MChai VM macro that dereferences the
 * NatEnv/Globals pointer, which is not available in this harness.
 *
 * Test coverage:
 *   natsi.c — SI manager JNI bridge:
 *     NATSI_natGetPromoTextInfo (6 tests)
 *
 * Total: 6 test cases
 */

#include "epgengineTest.h"
#include <cstring>
#include <cstdint>

/*
 * ABI note: the declaration in epgengineTest.h uses int32_t to match
 * natsi.c's 32-bit JNI return type. The test translation unit's plain-C
 * jni.h stub defines jint as long, so the local result is widened before
 * comparison; casting it to int32_t preserves the expected JNI_ERROR.
 */

using namespace ::testing;

#ifdef FEATURE_CHANNEL_SEGMENTATION

/* ============================================================ */
/* natsi.c — NATSI_natGetPromoTextInfo                           */
/* ============================================================ */

/**
 * @Test Case Number: 1
 * @brief: env == NULL → JNI_ERROR
 * @details: NATSI_natGetPromoTextInfo must reject a NULL NatEnv pointer
 *           before calling ENGAPICSGetCampaignPromoTextInfo.
 * @param[in]  env = NULL, jObjPromoTextInfoImpl = non-zero
 * @return  JNI_ERROR
 */
TEST_F(epgengineComponentTest,
       NATSI_natGetPromoTextInfo_NullEnv_TestNegative)
{
    EXPECT_CALL(GetSiMock(), ENGAPICSGetCampaignPromoTextInfo(_))
        .Times(0);

    jint result = NATSI_natGetPromoTextInfo(NULL, 0, (jobject)1);

    EXPECT_EQ((int32_t)result, JNI_ERROR);
}

/**
 * @Test Case Number: 2
 * @brief: jObjPromoTextInfoImpl == 0 → JNI_ERROR
 * @details: NATSI_natGetPromoTextInfo must reject a 0 (null) target object
 *           reference before calling ENGAPICSGetCampaignPromoTextInfo.
 * @param[in]  env = non-NULL, jObjPromoTextInfoImpl = 0
 * @return  JNI_ERROR
 */
TEST_F(epgengineComponentTest,
       NATSI_natGetPromoTextInfo_NullOutputObject_TestNegative)
{
    EXPECT_CALL(GetSiMock(), ENGAPICSGetCampaignPromoTextInfo(_))
        .Times(0);

    jint result = NATSI_natGetPromoTextInfo((NatEnv *)1, 0, 0);

    EXPECT_EQ((int32_t)result, JNI_ERROR);
}

/**
 * @Test Case Number: 3
 * @brief: ENGAPICSGetCampaignPromoTextInfo returns ERROR → JNI_ERROR
 * @details: When the backend ENGAPICSGetCampaignPromoTextInfo call fails,
 *           the JNI bridge must return JNI_ERROR without calling
 *           NAT_GET_OBJREF. promotext_info is populated with a valid
 *           non-NULL text/length so the test isolates the status check
 *           from the subsequent null-text/zero-length guards.
 * @param[in]  env = non-NULL, jObjPromoTextInfoImpl = non-zero
 * @return  JNI_ERROR
 */
TEST_F(epgengineComponentTest,
       NATSI_natGetPromoTextInfo_GetCampaignPromoTextInfoFails_TestNegative)
{
    static UBYTE text_buf[] = "Promo";

    EXPECT_CALL(GetSiMock(), ENGAPICSGetCampaignPromoTextInfo(_))
        .Times(1)
        .WillOnce(DoAll(
            WithArg<0>(Invoke([](CAMPAIGN_PROMOTEXT_INFO *info) {
                memset(info, 0, sizeof(*info));
                info->text = text_buf;
                info->length = (USHORT)strlen((char *)text_buf);
            })),
            Return(ERROR)));

    jint result = NATSI_natGetPromoTextInfo((NatEnv *)1, 0, (jobject)1);

    EXPECT_EQ((int32_t)result, JNI_ERROR);
}

/**
 * @Test Case Number: 4
 * @brief: promotext_info.text == NULL → JNI_ERROR
 * @details: When ENGAPICSGetCampaignPromoTextInfo succeeds but leaves the
 *           text pointer NULL, the JNI bridge must return JNI_ERROR
 *           without calling NAT_GET_OBJREF.
 * @param[in]  env = non-NULL, jObjPromoTextInfoImpl = non-zero
 * @return  JNI_ERROR
 */
TEST_F(epgengineComponentTest,
       NATSI_natGetPromoTextInfo_NullPromoText_TestNegative)
{
    EXPECT_CALL(GetSiMock(), ENGAPICSGetCampaignPromoTextInfo(_))
        .Times(1)
        .WillOnce(DoAll(
            WithArg<0>(Invoke([](CAMPAIGN_PROMOTEXT_INFO *info) {
                memset(info, 0, sizeof(*info));
                info->text = NULL;
                info->length = 10;
            })),
            Return(OK)));

    jint result = NATSI_natGetPromoTextInfo((NatEnv *)1, 0, (jobject)1);

    EXPECT_EQ((int32_t)result, JNI_ERROR);
}

/**
 * @Test Case Number: 5
 * @brief: promotext_info.length == 0 → JNI_ERROR
 * @details: When ENGAPICSGetCampaignPromoTextInfo succeeds and sets a
 *           non-NULL text pointer but a zero length, the JNI bridge must
 *           return JNI_ERROR without calling NAT_GET_OBJREF.
 * @param[in]  env = non-NULL, jObjPromoTextInfoImpl = non-zero
 * @return  JNI_ERROR
 */
TEST_F(epgengineComponentTest,
       NATSI_natGetPromoTextInfo_ZeroLength_TestNegative)
{
    static UBYTE text_buf[] = "Promo";

    EXPECT_CALL(GetSiMock(), ENGAPICSGetCampaignPromoTextInfo(_))
        .Times(1)
        .WillOnce(DoAll(
            WithArg<0>(Invoke([](CAMPAIGN_PROMOTEXT_INFO *info) {
                memset(info, 0, sizeof(*info));
                info->text = text_buf;
                info->length = 0;
            })),
            Return(OK)));

    jint result = NATSI_natGetPromoTextInfo((NatEnv *)1, 0, (jobject)1);

    EXPECT_EQ((int32_t)result, JNI_ERROR);
}

/**
 * @Test Case Number: 6
 * @brief: promotext_info.length >= MAX_MALLOC_SIZE → JNI_ERROR
 * @details: When ENGAPICSGetCampaignPromoTextInfo succeeds but reports a
 *           length at/above MAX_MALLOC_SIZE (0xFFFF), the JNI bridge must
 *           reject the oversized buffer and return JNI_ERROR without
 *           calling NAT_GET_OBJREF.
 * @param[in]  env = non-NULL, jObjPromoTextInfoImpl = non-zero
 * @return  JNI_ERROR
 */
TEST_F(epgengineComponentTest,
       NATSI_natGetPromoTextInfo_LengthTooBig_TestNegative)
{
    static UBYTE text_buf[] = "Promo";

    EXPECT_CALL(GetSiMock(), ENGAPICSGetCampaignPromoTextInfo(_))
        .Times(1)
        .WillOnce(DoAll(
            WithArg<0>(Invoke([](CAMPAIGN_PROMOTEXT_INFO *info) {
                memset(info, 0, sizeof(*info));
                info->text = text_buf;
                info->length = 0xFFFF;
            })),
            Return(OK)));

    jint result = NATSI_natGetPromoTextInfo((NatEnv *)1, 0, (jobject)1);

    EXPECT_EQ((int32_t)result, JNI_ERROR);
}

#endif /* FEATURE_CHANNEL_SEGMENTATION */
