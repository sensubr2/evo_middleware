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
 * mhcclientTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 01-07-2026
 *
 * @brief L2 component integration tests for MHCCLIENT_EventHandler() in
 *        engine/AppEngine/code/mhcclient/mhcclient.c.
 *
 *        Functions under test:
 *          - MHCCLIENT_EventHandler() — AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED
 *            path, which invokes HandleTPListVersionChanged().
 *
 *        HandleTPListVersionChanged() performs the following when a
 *        non-NULL payload is received:
 *          1. Reads current TP list version from NVRAM via
 *             STORAGE_API_GetPAITTransponderListVersionInfo().
 *          2. Queries current UTC time via ENGAPIAppBaseGetCurrentUTCTimeAsLong()
 *             (real appbase.c implementation — not mocked in L2).
 *          3. Writes updated version info via
 *             STORAGE_API_PutPAITTransponderListVersionInfo() (only if Get succeeded).
 *          4. Resets entry points and startup entry point index via
 *             STORAGE_API_ResetSettings().
 *
 *        STORAGE_API_* functions are mocked via storage_utilCommonMock.
 *        ENGAPIAppBaseGetCurrentUTCTimeAsLong() runs as real code (appbase.c).
 */

#include "storage_utilCommonMock.h"
#include <cstring>

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "appevent.h"
#include "mhcclient.h"

#ifdef __cplusplus
}
#endif

/* -------------------------------------------------------------------------
 * Test constants
 * ------------------------------------------------------------------------- */

static constexpr UBYTE TEST_PAIT_VERSION     = 0x03U;
static constexpr UBYTE TEST_APP_MAJOR_VERSION = 0x07U;
static constexpr UBYTE TEST_APP_MINOR_VERSION = 0x02U;

/* -------------------------------------------------------------------------
 * Multi-mock and fixture classes
 * ------------------------------------------------------------------------- */

namespace {

/**
 * @brief Multi-mock class combining all CommonMocks needed for mhcclient.c
 *        component integration tests.
 *
 *        storage_utilCommonMock covers all STORAGE_API_* calls made by
 *        MHCCLIENT_EventHandler() / HandleTPListVersionChanged().
 *        ENGAPIAppBaseGetCurrentUTCTimeAsLong() runs as real code.
 */
class AppEngineMhcClientL2Mocks
    : public ::testing::NiceMock<storage_utilCommonMock>
{
public:
    AppEngineMhcClientL2Mocks()  {}
    ~AppEngineMhcClientL2Mocks() {}
};

/**
 * @brief L2 component test fixture for mhcclient.c.
 *        Real mhcclient.c source is compiled (via src.mk); external
 *        STORAGE_API_* dependencies are intercepted by storage_utilCommonMock.
 */
class AppEngineMhcClientL2Test
    : public EvoBaseFixture<AppEngineMhcClientL2Mocks>
{
public:
    void SetUp() override {}
    void TearDown() override {}
};

} /* anonymous namespace */

/*******************************************************************************
 * L2 Component Integration Test cases for MHCCLIENT_EventHandler()
 *
 * The handler dispatches to HandleTPListVersionChanged() for
 * AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED.  That function:
 *   - Returns ERROR when payload == NULL.
 *   - Calls STORAGE_API_GetPAITTransponderListVersionInfo(),
 *     ENGAPIAppBaseGetCurrentUTCTimeAsLong() (real code),
 *     STORAGE_API_PutPAITTransponderListVersionInfo(),
 *     STORAGE_API_ResetSettings() when payload != NULL.
 *******************************************************************************/

/**
* @Test Case Number: 1
* @brief: NULL payload returns ERROR; no STORAGE_API_* calls made
* @details: Verify that MHCCLIENT_EventHandler() returns ERROR when
*           AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED is dispatched with a
*           NULL payload pointer.  None of the STORAGE_API_* functions
*           should be invoked in this path.
* @param[in]    : event = AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED,
*                 payload = NULL
* @return       : ERROR
**/
TEST_F(AppEngineMhcClientL2Test,
    MHCCLIENT_EventHandler_TPListVersionChanged_NullPayloadTestNegative)
{
    STATUS ret;

    /* Arrange — no STORAGE_API_* calls expected for NULL payload */
    EXPECT_CALL(
        GetInstance<storage_utilCommonMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(0);
    EXPECT_CALL(
        GetInstance<storage_utilCommonMock>(),
        STORAGE_API_PutPAITTransponderListVersionInfo(testing::_))
        .Times(0);
    EXPECT_CALL(
        GetInstance<storage_utilCommonMock>(),
        STORAGE_API_ResetSettings(testing::_))
        .Times(0);

    /* Act */
    ret = MHCCLIENT_EventHandler(
        AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED, NULL);

    /* Assert */
    EXPECT_EQ(ret, ERROR);
}

/**
* @Test Case Number: 2
* @brief: Get version info fails → Put not called, ResetSettings called first
* @details: Verify that when STORAGE_API_GetPAITTransponderListVersionInfo()
*           returns ERROR, STORAGE_API_PutPAITTransponderListVersionInfo() is
*           NOT called while STORAGE_API_ResetSettings() is called first.
*           Overall handler returns ERROR.
* @param[in]    : valid APPENG_MHC_TPLIST_VERSION_PAYLOAD
* @return       : ERROR
**/
TEST_F(AppEngineMhcClientL2Test,
    MHCCLIENT_EventHandler_TPListVersionChanged_GetVersionFailsTestNegative)
{
    APPENG_MHC_TPLIST_VERSION_PAYLOAD payload;
    STATUS ret;

    /* Arrange */
    memset(&payload, 0, sizeof(payload));
    payload.pait_version = TEST_PAIT_VERSION;
    payload.app_major_version  = TEST_APP_MAJOR_VERSION;
    payload.app_minor_version = TEST_APP_MINOR_VERSION;

    EXPECT_CALL(
        GetInstance<storage_utilCommonMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));
    /* Put must NOT be called when Get fails */
    EXPECT_CALL(
        GetInstance<storage_utilCommonMock>(),
        STORAGE_API_PutPAITTransponderListVersionInfo(testing::_))
        .Times(0);
    /* ResetSettings is called before Get/Put flow */
    EXPECT_CALL(
        GetInstance<storage_utilCommonMock>(),
        STORAGE_API_ResetSettings(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Act */
    ret = MHCCLIENT_EventHandler(
        AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED,
        (void *)&payload);

    /* Assert — Get failure returns ERROR */
    EXPECT_EQ(ret, ERROR);
}

/**
* @Test Case Number: 3
* @brief: Unknown event returns ERROR; no STORAGE_API_* calls made
* @details: Verify that MHCCLIENT_EventHandler() returns ERROR for an
*           unrecognised event ID and that no STORAGE_API_* functions
*           are invoked.
* @param[in]    : event = 0xDEADBEEF, payload = NULL
* @return       : ERROR
**/
TEST_F(AppEngineMhcClientL2Test,
    MHCCLIENT_EventHandler_UnknownEventTestNegative)
{
    STATUS ret;

    /* Arrange — no storage calls expected for unknown event */
    EXPECT_CALL(
        GetInstance<storage_utilCommonMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(0);
    EXPECT_CALL(
        GetInstance<storage_utilCommonMock>(),
        STORAGE_API_ResetSettings(testing::_))
        .Times(0);

    /* Act */
    ret = MHCCLIENT_EventHandler(0xDEADBEEFUL, NULL);

    /* Assert */
    EXPECT_EQ(ret, ERROR);
}
