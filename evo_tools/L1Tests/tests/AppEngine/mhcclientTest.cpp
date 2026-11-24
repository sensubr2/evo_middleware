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
 * @Created date - 30-06-2026
 *
 * @brief L1 unit tests for MHCCLIENT_EventHandler() in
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
 *          2. Writes updated pait_version / app_major_version / app_minor_version
 *             and current UTC time via
 *             STORAGE_API_PutPAITTransponderListVersionInfo().
 *          3. Resets entry points and startup entry point index via
 *             STORAGE_API_ResetSettings().
 */

#include "mhcclientMock.h"
#include "periodicrebootMock.h"
#include "commercialiconMock.h"
#include "owrparserMock.h"
#include <cstring>

/* -------------------------------------------------------------------------
 * Test constants
 * ------------------------------------------------------------------------- */

static constexpr UBYTE TEST_PAIT_VERSION     = 0x02U;
static constexpr UBYTE TEST_APP_MAJOR_VERSION = 0x05U;
static constexpr UBYTE TEST_APP_MINOR_VERSION = 0x03U;
static constexpr ULONG TEST_UTC_TIME         = 1720000000UL;

/* -------------------------------------------------------------------------
 * Aggregated mock fixture
 * ------------------------------------------------------------------------- */

namespace {

/**
 * @brief Aggregated mock class that satisfies all singleton dependencies
 *        required by mhcclient.c for the tests in this file.
 */
class AppEngineMhcClientMocks
    : public ::testing::NiceMock<AppEngine_mhcclientMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_commercialiconMock>,
      public ::testing::NiceMock<AppEngine_OwrParserMock>
{
public:
    AppEngineMhcClientMocks()  {}
    ~AppEngineMhcClientMocks() {}
};

/* -------------------------------------------------------------------------
 * Test fixture
 * ------------------------------------------------------------------------- */

class AppEngineMhcClientTest
    : public EvoBaseFixture<AppEngineMhcClientMocks>
{
public:
    void SetUp() override {}
    void TearDown() override {}
};

} /* anonymous namespace */

TEST_F(AppEngineMhcClientTest, SynchronousModuleReleaseUsesCoreSyncAndReturnsItsOutcome)
{
    EXPECT_CALL(GetInstance<AppEngine_mhcclientMock>(), MHC_API_MODULE_DeleteModuleSync(0x1234))
        .WillOnce(testing::Return(MHC_API_STATUS_OK))
        .WillOnce(testing::Return(MHC_API_STATUS_NOT_OK));
    EXPECT_EQ(OK, MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234));
    EXPECT_EQ(ERROR, MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234));
}

TEST_F(AppEngineMhcClientTest, SynchronousModuleReleaseRejectsInvalidClientAndHandle)
{
    EXPECT_CALL(GetInstance<AppEngine_mhcclientMock>(), MHC_API_MODULE_DeleteModuleSync(testing::_)).Times(0);
    EXPECT_EQ(ERROR, MHCCLIENT_DeleteModuleSync(APPENG_MHC_MAX_CLIENT, 0x1234));
    EXPECT_EQ(ERROR, MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, MHC_API_INVALID_HANDLE));
}

/*******************************************************************************
 * L1 Unit Test cases for MHCCLIENT_EventHandler()
 *
 * The handler dispatches to HandleTPListVersionChanged() for
 * AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED.  That static function:
 *   - Returns ERROR when payload == NULL.
 *   - Calls STORAGE_API_GetPAITTransponderListVersionInfo(),
 *     ENGAPIAppBaseGetCurrentUTCTimeAsLong(),
 *     STORAGE_API_PutPAITTransponderListVersionInfo(),
 *     STORAGE_API_ResetSettings() when payload != NULL.
 *******************************************************************************/

/**
* @Test Case Number: 1
* @brief: TPLIST_VERSION_CHANGED event with NULL payload returns ERROR
* @details: Verify that MHCCLIENT_EventHandler() returns ERROR when
*           AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED is dispatched with a
*           NULL payload pointer.  None of the STORAGE_API_* or UTC helper
*           functions should be invoked in this path.
* @param[in]    : event = AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED,
*                 payload = NULL
* @return       : ERROR
**/
TEST_F(AppEngineMhcClientTest,
    MHCCLIENT_EventHandler_TPListVersionChanged_NullPayloadTestNegative)
{
    STATUS ret;

    /* Arrange — no STORAGE_API_* calls expected for NULL payload */
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(0);
    EXPECT_CALL(
        GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(0);
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_PutPAITTransponderListVersionInfo(testing::_))
        .Times(0);
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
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
* @brief: TPLIST_VERSION_CHANGED event with valid payload returns OK
* @details: Verify that MHCCLIENT_EventHandler() returns OK when
*           AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED is dispatched with a
*           valid non-NULL APPENG_MHC_TPLIST_VERSION_PAYLOAD.
*           STORAGE_API_GetPAITTransponderListVersionInfo() succeeds,
*           ENGAPIAppBaseGetCurrentUTCTimeAsLong() succeeds, and
*           STORAGE_API_PutPAITTransponderListVersionInfo() and
*           STORAGE_API_ResetSettings() are each called once.
* @param[in]    : valid APPENG_MHC_TPLIST_VERSION_PAYLOAD
* @return       : OK
**/
TEST_F(AppEngineMhcClientTest,
    MHCCLIENT_EventHandler_TPListVersionChanged_ValidPayloadTestPositive)
{
    APPENG_MHC_TPLIST_VERSION_PAYLOAD payload;
    STATUS ret;

    /* Arrange */
    memset(&payload, 0, sizeof(payload));
    payload.pait_version = TEST_PAIT_VERSION;
    payload.app_major_version  = TEST_APP_MAJOR_VERSION;
    payload.app_minor_version = TEST_APP_MINOR_VERSION;

    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(
        GetInstance<AppEngine_OwrParserMock>(),
        ENGAPIAppBaseGetCurrentLocalTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_UTC_TIME),
            testing::Return(OK)));
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_ResetSettings(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Act */
    ret = MHCCLIENT_EventHandler(
        AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED,
        (void *)&payload);

    /* Assert */
    EXPECT_EQ(ret, OK);
}

/**
* @Test Case Number: 3
* @brief: TPLIST_VERSION_CHANGED — GetPAITTransponderListVersionInfo fails
* @details: When STORAGE_API_GetPAITTransponderListVersionInfo() returns
*           ERROR, the Put call must not be made. ResetSettings is called first
*           (unconditionally), but Put is not called when Get fails. The handler
*           returns ERROR.
* @param[in]    : valid APPENG_MHC_TPLIST_VERSION_PAYLOAD
* @return       : ERROR
**/
TEST_F(AppEngineMhcClientTest,
    MHCCLIENT_EventHandler_TPListVersionChanged_GetVersionFailsTestNegative)
{
    APPENG_MHC_TPLIST_VERSION_PAYLOAD payload;
    STATUS ret;

    /* Arrange */
    memset(&payload, 0, sizeof(payload));
    payload.pait_version = TEST_PAIT_VERSION;
    payload.app_major_version  = TEST_APP_MAJOR_VERSION;
    payload.app_minor_version = TEST_APP_MINOR_VERSION;

    /* ResetSettings is called first */
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_ResetSettings(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));
    /* UTC and Put must NOT be called when Get fails */
    EXPECT_CALL(
        GetInstance<AppEngine_OwrParserMock>(),
        ENGAPIAppBaseGetCurrentLocalTimeAsLong(testing::_))
        .Times(0);
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_PutPAITTransponderListVersionInfo(testing::_))
        .Times(0);

    /* Act */
    ret = MHCCLIENT_EventHandler(
        AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED,
        (void *)&payload);

    /* Assert */
    EXPECT_EQ(ret, ERROR);
}

/**
* @Test Case Number: 4
* @brief: TPLIST_VERSION_CHANGED — GetCurrentLocalTimeAsLong fails
* @details: When ENGAPIAppBaseGetCurrentLocalTimeAsLong() returns ERROR,
*           the Put call is still made with the last_updated_time left at 0
*           (no update). ResetSettings is also called. The overall handler
*           returns OK.
* @param[in]    : valid APPENG_MHC_TPLIST_VERSION_PAYLOAD
* @return       : OK
**/
TEST_F(AppEngineMhcClientTest,
    MHCCLIENT_EventHandler_TPListVersionChanged_UTCTimeFailsTestNegative)
{
    APPENG_MHC_TPLIST_VERSION_PAYLOAD payload;
    STATUS ret;

    /* Arrange */
    memset(&payload, 0, sizeof(payload));
    payload.pait_version = TEST_PAIT_VERSION;
    payload.app_major_version  = TEST_APP_MAJOR_VERSION;
    payload.app_minor_version = TEST_APP_MINOR_VERSION;

    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(
        GetInstance<AppEngine_OwrParserMock>(),
        ENGAPIAppBaseGetCurrentLocalTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_PutPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_ResetSettings(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Act */
    ret = MHCCLIENT_EventHandler(
        AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED,
        (void *)&payload);

    /* Assert */
    EXPECT_EQ(ret, OK);
}

/**
* @Test Case Number: 5
* @brief: Unknown event returns ERROR
* @details: Verify that MHCCLIENT_EventHandler() returns ERROR for an
*           unrecognised event ID.  No STORAGE_API_* functions should be
*           invoked.
* @param[in]    : event = 0xDEADBEEF, payload = NULL
* @return       : ERROR
**/
TEST_F(AppEngineMhcClientTest,
    MHCCLIENT_EventHandler_UnknownEventTestNegative)
{
    STATUS ret;

    /* Arrange */
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(0);
    EXPECT_CALL(
        GetInstance<AppEngine_mhcclientMock>(),
        STORAGE_API_ResetSettings(testing::_))
        .Times(0);

    /* Act */
    ret = MHCCLIENT_EventHandler(0xDEADBEEFUL, NULL);

    /* Assert */
    EXPECT_EQ(ret, ERROR);
}
