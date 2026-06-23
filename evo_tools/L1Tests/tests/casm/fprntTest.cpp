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
 * @file fprntTest.cpp
 * @brief L1 Unit tests for ActionCasm_FP_OvertFingerprint()
 *
 * Tests cover the ENABLE_FP_MONITORING code path that calls
 * CORE_PostApplicationEvent() with EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS
 * before OvertGenerateDisplay() in ActionCasm_FP_OvertFingerprint().
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string.h>
#include "fprntMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "gca_int.h"
#include "apicagen.h"

/* Globals defined in fprnt.c and accessible for test state verification */
extern USHORT f_fingerprint_status;
extern FP_PARAMS f_fp_params;

/* Function under test */
void ActionCasm_FP_OvertFingerprint(FP_PARAMS *fp_params);

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/* Local constants matching fprnt.c internal defines */
#define NO_FINGERPRINT          (0)
#define FINGERPRINT_DISPLAYED   (1)
#define FINGERPRINT_PREEMPTED   (2)

namespace {

/*
 * Concrete NiceMock wrapper that can be instantiated by EvoBaseFixture<T>.
 * NiceMock suppresses warnings for uninteresting mock calls.
 */
class SecurityCasm_FprntMocks
    : public ::testing::NiceMock<SecurityCasm_FprntMock>
{
public:
    SecurityCasm_FprntMocks() {}
    ~SecurityCasm_FprntMocks() {}
};

/* Helper: build an all-zero FP_PARAMS for use in tests */
static FP_PARAMS make_fp_params(void)
{
    FP_PARAMS params;
    memset(&params, 0, sizeof(params));
    return params;
}

/* Test fixture for ActionCasm_FP_OvertFingerprint */
class ActionCasm_FP_OvertFingerprintTest
    : public EvoBaseFixture<SecurityCasm_FprntMocks>
{
protected:
    void SetUp() override
    {
        /* Reset global state before each test */
        f_fingerprint_status = NO_FINGERPRINT;
        memset(&f_fp_params, 0, sizeof(f_fp_params));
    }

    void TearDown() override
    {
        /* Restore global state after each test */
        f_fingerprint_status = NO_FINGERPRINT;
        memset(&f_fp_params, 0, sizeof(f_fp_params));
    }
};

/**
* @Test Case Number: 1
* @brief: CORE_PostApplicationEvent is NOT called when fingerprint
*         is already displayed
* @details: When f_fingerprint_status equals FINGERPRINT_DISPLAYED the
*           function returns without entering the processing block, so
*           CORE_PostApplicationEvent must not be invoked.
* @param[in]    :  fp_params with zeroed region_data
* @return       :  f_fingerprint_status remains FINGERPRINT_DISPLAYED
**/
TEST_F(ActionCasm_FP_OvertFingerprintTest,
       ActionCasm_FP_OvertFingerprint_AlreadyDisplayedTestNegative)
{
    FP_PARAMS params = make_fp_params();

    /* Set fingerprint status to already displayed */
    f_fingerprint_status = FINGERPRINT_DISPLAYED;

    /* CORE_PostApplicationEvent must NOT be called */
    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_PostApplicationEvent(_, _, _))
        .Times(0);

    /* Call the function under test */
    ActionCasm_FP_OvertFingerprint(&params);

    /* Status must remain unchanged */
    EXPECT_EQ(f_fingerprint_status, (USHORT)FINGERPRINT_DISPLAYED);
}

/**
* @Test Case Number: 2
* @brief: CORE_PostApplicationEvent is NOT called when fingerprint
*         has already been preempted
* @details: When f_fingerprint_status equals FINGERPRINT_PREEMPTED the
*           function returns without entering the processing block, so
*           CORE_PostApplicationEvent must not be invoked.
* @param[in]    :  fp_params with zeroed region_data
* @return       :  f_fingerprint_status remains FINGERPRINT_PREEMPTED
**/
TEST_F(ActionCasm_FP_OvertFingerprintTest,
       ActionCasm_FP_OvertFingerprint_AlreadyPreemptedTestNegative)
{
    FP_PARAMS params = make_fp_params();

    /* Set fingerprint status to preempted */
    f_fingerprint_status = FINGERPRINT_PREEMPTED;

    /* CORE_PostApplicationEvent must NOT be called */
    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_PostApplicationEvent(_, _, _))
        .Times(0);

    /* Call the function under test */
    ActionCasm_FP_OvertFingerprint(&params);

    /* Status must remain unchanged */
    EXPECT_EQ(f_fingerprint_status, (USHORT)FINGERPRINT_PREEMPTED);
}

/**
* @Test Case Number: 3
* @brief: CORE_PostApplicationEvent is called with correct event ID and
*         f_fingerprint_status becomes FINGERPRINT_PREEMPTED when
*         CORE_IsFullScreenOSD returns TRUE
* @details: When f_fingerprint_status is NO_FINGERPRINT and ENABLE_FP_MONITORING
*           is active, CORE_PostApplicationEvent must be called once with
*           EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS before OvertGenerateDisplay.
*           When CORE_IsFullScreenOSD() returns TRUE, OvertGenerateDisplay
*           returns FINGERPRINT_PREEMPTED so the status is updated accordingly.
* @param[in]    :  fp_params with zeroed region_data
* @return       :  f_fingerprint_status set to FINGERPRINT_PREEMPTED
**/
TEST_F(ActionCasm_FP_OvertFingerprintTest,
       ActionCasm_FP_OvertFingerprint_EventPostedOsdPreemptedTestPositive)
{
    FP_PARAMS params = make_fp_params();

    /* CORE_IsFullScreenOSD returns TRUE — OvertGenerateDisplay returns
     * FINGERPRINT_PREEMPTED (2) */
    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_IsFullScreenOSD())
        .Times(1)
        .WillOnce(Return(TRUE));

    /* CORE_PostApplicationEvent must be called exactly once with the
     * overt fingerprint display status event */
    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_PostApplicationEvent(
                    Eq((ULONG)EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS), _, _))
        .Times(1)
        .WillOnce(Return(0));

    /* Call the function under test */
    ActionCasm_FP_OvertFingerprint(&params);

    /* OvertGenerateDisplay returned FINGERPRINT_PREEMPTED */
    EXPECT_EQ(f_fingerprint_status, (USHORT)FINGERPRINT_PREEMPTED);

    /* f_fp_params must be updated with supplied params */
    EXPECT_EQ(memcmp(&f_fp_params, &params, sizeof(FP_PARAMS)), 0);
}

/**
* @Test Case Number: 6
* @brief: CORE_PostApplicationEvent payload carries FP_RECEIVED as the
*         display status
* @details: When f_fingerprint_status is NO_FINGERPRINT and ENABLE_FP_MONITORING
*           is active, the PL_CA_FP_MSG payload passed to
*           CORE_PostApplicationEvent must have fp_display_status set to
*           FP_RECEIVED (event is posted before OvertGenerateDisplay renders
*           the fingerprint).  Invoke is used to copy the
*           payload struct while the pointer is still valid (stack-local in
*           the function under test), and the copy is inspected after return.
* @param[in]    :  fp_params with zeroed region_data
* @return       :  payload fp_display_status equals FP_RECEIVED
**/
TEST_F(ActionCasm_FP_OvertFingerprintTest,
       ActionCasm_FP_OvertFingerprint_PayloadStatusFpReceivedTestPositive)
{
    FP_PARAMS params = make_fp_params();
    PL_CA_FP_MSG captured_msg;
    memset(&captured_msg, 0, sizeof(captured_msg));

    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_IsFullScreenOSD())
        .Times(1)
        .WillOnce(Return(TRUE));

    /* Copy the payload while the pointer is still valid, then return 0 */
    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_PostApplicationEvent(
                    Eq((ULONG)EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS), _, _))
        .Times(1)
        .WillOnce(Invoke([&captured_msg](ULONG /*event*/, void *payload,
                                         int /*len*/) -> int {
            memcpy(&captured_msg, payload, sizeof(PL_CA_FP_MSG));
            return 0;
        }));

    /* Call the function under test */
    ActionCasm_FP_OvertFingerprint(&params);

    /* Verify fp_display_status in the captured payload is FP_RECEIVED */
    EXPECT_EQ(captured_msg.fp_display_status, (UBYTE)FP_RECEIVED);
}

/**
* @Test Case Number: 4
* @brief: CORE_PostApplicationEvent is called and f_fingerprint_status
*         stays NO_FINGERPRINT when OvertGenerateDisplay returns NOT_OK
* @details: When f_fingerprint_status is NO_FINGERPRINT and ENABLE_FP_MONITORING
*           is active, CORE_PostApplicationEvent is called once.  With
*           CORE_IsFullScreenOSD FALSE, CORE_IsInteractiveAppRunning FALSE
*           and CORE_MAlloc returning NULL, OvertGenerateDisplay returns
*           NOT_OK so f_fingerprint_status is not updated.
* @param[in]    :  fp_params with zeroed region_data
* @return       :  f_fingerprint_status remains NO_FINGERPRINT
**/
TEST_F(ActionCasm_FP_OvertFingerprintTest,
       ActionCasm_FP_OvertFingerprint_EventPostedMallocFailTestNegative)
{
    FP_PARAMS params = make_fp_params();

    /* Full-screen OSD is not active */
    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_IsFullScreenOSD())
        .Times(AtLeast(1))
        .WillRepeatedly(Return(FALSE));

    /* No interactive app running */
    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_IsInteractiveAppRunning())
        .Times(AtLeast(1))
        .WillRepeatedly(Return(FALSE));

    /* Memory allocation fails — OvertGenerateDisplay returns NOT_OK */
    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_MAlloc(_))
        .Times(AtLeast(1))
        .WillRepeatedly(Return((HANDLE)NULL));

    /* CORE_PostApplicationEvent must still be called exactly once */
    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_PostApplicationEvent(
                    Eq((ULONG)EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS), _, _))
        .Times(1)
        .WillOnce(Return(0));

    /* Call the function under test */
    ActionCasm_FP_OvertFingerprint(&params);

    /* Status must remain NO_FINGERPRINT because OvertGenerateDisplay failed */
    EXPECT_EQ(f_fingerprint_status, (USHORT)NO_FINGERPRINT);

    /* f_fp_params must still be updated */
    EXPECT_EQ(memcmp(&f_fp_params, &params, sizeof(FP_PARAMS)), 0);
}

/**
* @Test Case Number: 5
* @brief: f_fp_params is copied from the supplied fp_params argument
*         whenever the function processes a new fingerprint request
* @details: Verifies that f_fp_params = *fp_params is executed for any
*           call where f_fingerprint_status starts as NO_FINGERPRINT.
*           A distinct region_data pattern is used to confirm the copy.
* @param[in]    :  fp_params with a non-zero region_data byte pattern
* @return       :  f_fp_params equals supplied fp_params after the call
**/
TEST_F(ActionCasm_FP_OvertFingerprintTest,
       ActionCasm_FP_OvertFingerprint_FpParamsCopiedTestPositive)
{
    FP_PARAMS params = make_fp_params();

    /* Set a recognisable pattern in region_data */
    params.region_data[0] = 0xAB;
    params.region_data[1] = 0xCD;

    /* Use full-screen OSD to keep OvertGenerateDisplay simple */
    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_IsFullScreenOSD())
        .Times(1)
        .WillOnce(Return(TRUE));

    EXPECT_CALL(GetInstance<SecurityCasm_FprntMock>(),
                CORE_PostApplicationEvent(
                    Eq((ULONG)EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS), _, _))
        .Times(1)
        .WillOnce(Return(0));

    /* Call the function under test */
    ActionCasm_FP_OvertFingerprint(&params);

    /* Verify f_fp_params was updated with the supplied params */
    EXPECT_EQ(f_fp_params.region_data[0], (UBYTE)0xAB);
    EXPECT_EQ(f_fp_params.region_data[1], (UBYTE)0xCD);
    EXPECT_EQ(memcmp(&f_fp_params, &params, sizeof(FP_PARAMS)), 0);
}

} /* namespace */
