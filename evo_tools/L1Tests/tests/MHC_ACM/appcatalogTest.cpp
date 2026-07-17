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
 * appcatalogTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 18-06-2026
 *
 * @brief L1 unit tests for AppCatalog_GetDiagnosticsInfo() in
 *        engine/MHC_ACM/appstore/code/appcatalog.c.
 *
 *        Functions under test:
 *          - AppCatalog_GetDiagnosticsInfo() — public API that builds the
 *            PAIT diagnostics string and returns it in the caller-supplied
 *            buffer.
 *
 *        PR delta covered (EVOLUTION-80 / CR900_CR864):
 *          - CreatePaitXMLbuffer() now calls CLIENT_GetTPListAppInfo() as
 *            a gate before fetching transponder-list version info.
 *          - When STORAGE_API_GetPAITTransponderListVersionInfo() succeeds,
 *            the new code calls ENGAPIAppBaseConvertAnsiTimeToAnsiTM() and
 *            formats last_updated_time as DDMMYYYY,HHMMSS instead of the
 *            raw unsigned-long value.
 *
 *        Test cases:
 *          TC1  — Null buffer pointer → ERROR (negative)
 *          TC2  — Zero buffer size    → ERROR (negative)
 *          TC3  — GetStoredPAITVersion fails → ERROR (negative)
 *          TC4  — CLIENT_GetTPListAppInfo fails → no tplist block appended,
 *                 returns OK (positive)
 *          TC5  — STORAGE_API_GetPAITTransponderListVersionInfo fails →
 *                 "Not Available" appended (positive)
 *          TC6  — Full happy path: tplist OK, ConvertAnsiTime OK →
 *                 formatted date in output buffer (positive)
 *          TC7  — ConvertAnsiTime fails → string_date stays empty, snprintf
 *                 still called with empty string (positive / boundary)
 */

#include "appcatalogMock.h"
#include <cstring>

/* -------------------------------------------------------------------------
 * Test constants
 * ------------------------------------------------------------------------- */

static constexpr USHORT TEST_BUF_SIZE       = 1024U;
static constexpr UBYTE  TEST_PAIT_VERSION   = 5U;
static constexpr UBYTE  TEST_APP_MAJOR_VER  = 3U;
static constexpr UBYTE  TEST_APP_MINOR_VER  = 1U;
static constexpr UBYTE  TEST_PARSE_STATUS   = 0U;
static constexpr ULONG  TEST_ANSI_TIME      = 1700000000UL;

/* -------------------------------------------------------------------------
 * Aggregated mock fixture
 * ------------------------------------------------------------------------- */

namespace {

class MHC_ACM_AppCatalogMocks
    : public ::testing::NiceMock<MHC_ACM_appcatalogMock>
{
public:
    MHC_ACM_AppCatalogMocks()  {}
    ~MHC_ACM_AppCatalogMocks() {}
};

/* -------------------------------------------------------------------------
 * Test fixture
 * ------------------------------------------------------------------------- */

class AppCatalogDiagTest
    : public EvoBaseFixture<MHC_ACM_AppCatalogMocks>
{
public:
    void SetUp() override
    {
        memset(diag_buf_, 0, sizeof(diag_buf_));

        /* Default: memory helpers use real malloc/free */
        ON_CALL(GetInstance<MHC_ACM_appcatalogMock>(),
            APIMalloc(testing::_))
            .WillByDefault(testing::Invoke(
                [](unsigned int sz) -> void * { return malloc(sz); }));
        ON_CALL(GetInstance<MHC_ACM_appcatalogMock>(),
            APIFree(testing::_))
            .WillByDefault(testing::Invoke(
                [](void *p) { free(p); }));
        ON_CALL(GetInstance<MHC_ACM_appcatalogMock>(),
            AppInfo_Destroy(testing::_))
            .WillByDefault(testing::Return(OK));
    }

    void TearDown() override {}

    UBYTE diag_buf_[TEST_BUF_SIZE];
};

} /* anonymous namespace */

/*******************************************************************************
 * TC1
 * @Test Case Number: 1
 * @brief: NULL buffer returns ERROR
 * @details: AppCatalog_GetDiagnosticsInfo() must return ERROR immediately
 *           when diaginfo_buffer is NULL, without invoking any storage or
 *           AppEngine APIs.
 * @param[in]    : diaginfo_buffer = NULL, buffer_size = 512
 * @return       : ERROR
 ******************************************************************************/
TEST_F(AppCatalogDiagTest,
    AppCatalog_GetDiagnosticsInfo_NullBufferTestNegative)
{
    STATUS ret;

    /* Arrange: none of the external APIs should be called */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        GetStoredPAITVersion(testing::_))
        .Times(0);

    /* Act */
    ret = AppCatalog_GetDiagnosticsInfo(NULL, 512U);

    /* Assert */
    EXPECT_EQ(ret, ERROR);
}

/*******************************************************************************
 * TC2
 * @Test Case Number: 2
 * @brief: Zero buffer size returns ERROR
 * @details: AppCatalog_GetDiagnosticsInfo() must return ERROR immediately
 *           when buffer_size is 0, without invoking any storage APIs.
 * @param[in]    : diaginfo_buffer = valid ptr, buffer_size = 0
 * @return       : ERROR
 ******************************************************************************/
TEST_F(AppCatalogDiagTest,
    AppCatalog_GetDiagnosticsInfo_ZeroBufferSizeTestNegative)
{
    STATUS ret;

    /* Arrange */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        GetStoredPAITVersion(testing::_))
        .Times(0);

    /* Act */
    ret = AppCatalog_GetDiagnosticsInfo(diag_buf_, 0U);

    /* Assert */
    EXPECT_EQ(ret, ERROR);
}

/*******************************************************************************
 * TC3
 * @Test Case Number: 3
 * @brief: GetStoredPAITVersion failure — LocalDatasource not called
 * @details: When GetStoredPAITVersion() returns ERROR, the function skips
 *           LocalDatasource_GetAppInfos() but still proceeds to call
 *           ENGAPIClientIsStoreFailedAppInfoEnabled() and CreatePaitXMLbuffer()
 *           with a NULL list. The overall function returns the status from
 *           CreatePaitXMLbuffer which is OK (empty app list, tplist path
 *           also traversed).
 * @param[in]    : valid buffer, GetStoredPAITVersion returns ERROR,
 *                 CLIENT_GetTPListAppInfo returns ERROR
 * @return       : OK (CreatePaitXMLbuffer succeeds with null list)
 ******************************************************************************/
TEST_F(AppCatalogDiagTest,
    AppCatalog_GetDiagnosticsInfo_GetStoredVersionFailsTestNegative)
{
    STATUS ret;

    /* Arrange */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        GetStoredPAITVersion(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* LocalDatasource must NOT be called when GetStoredPAITVersion fails */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        LocalDatasource_GetAppInfos(testing::_, testing::_))
        .Times(0);

    /* ENGAPIClientIsStoreFailedAppInfoEnabled IS still called */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        ENGAPIClientIsStoreFailedAppInfoEnabled())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    /* CreatePaitXMLbuffer proceeds; CLIENT_GetTPListAppInfo is called */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        CLIENT_GetTPListAppInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    ret = AppCatalog_GetDiagnosticsInfo(diag_buf_, TEST_BUF_SIZE);

    /* Assert: CreatePaitXMLbuffer returns OK even with null list */
    EXPECT_EQ(ret, OK);
    /* End marker must still be present */
    EXPECT_NE(strstr((char *)diag_buf_,
        "APPSTORE FEATURE INFO END"), nullptr);
}

/*******************************************************************************
 * TC4
 * @Test Case Number: 4
 * @brief: CLIENT_GetTPListAppInfo fails — no transponder block appended
 * @details: PR delta: CreatePaitXMLbuffer gates all transponder-list output
 *           behind a CLIENT_GetTPListAppInfo() success check. When that
 *           function returns ERROR, neither STORAGE_API_GetPAITTransponder-
 *           ListVersionInfo() nor ENGAPIAppBaseConvertAnsiTimeToAnsiTM()
 *           should be called. The overall function still returns OK.
 * @param[in]    : GetStoredPAITVersion OK, LocalDatasource_GetAppInfos OK
 *                 (0 apps), ENGAPIClientIsStoreFailedAppInfoEnabled FALSE,
 *                 CLIENT_GetTPListAppInfo ERROR
 * @return       : OK
 ******************************************************************************/
TEST_F(AppCatalogDiagTest,
    AppCatalog_GetDiagnosticsInfo_TPListAppInfoFailsTestPositive)
{
    STATUS ret;

    /* Arrange */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        GetStoredPAITVersion(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_PAIT_VERSION),
            testing::Return(OK)));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        LocalDatasource_GetAppInfos(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nullptr),
            testing::SetArgPointee<1>(0UL),
            testing::Return(OK)));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        ENGAPIClientIsStoreFailedAppInfoEnabled())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        CLIENT_GetTPListAppInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* STORAGE_API and ConvertAnsiTime must NOT be reached */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(0);

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(testing::_, testing::_))
        .Times(0);

    /* Act */
    ret = AppCatalog_GetDiagnosticsInfo(diag_buf_, TEST_BUF_SIZE);

    /* Assert */
    EXPECT_EQ(ret, OK);
    /* End marker must still be present */
    EXPECT_NE(strstr((char *)diag_buf_,
        "APPSTORE FEATURE INFO END"), nullptr);
}

/*******************************************************************************
 * TC5
 * @Test Case Number: 5
 * @brief: STORAGE_API_GetPAITTransponderListVersionInfo fails → "Not Available"
 * @details: When CLIENT_GetTPListAppInfo succeeds but the storage API fails,
 *           CreatePaitXMLbuffer appends "Not Available" for the transponder
 *           list entry. ENGAPIAppBaseConvertAnsiTimeToAnsiTM must NOT be
 *           called.
 * @param[in]    : GetStoredPAITVersion OK, LocalDatasource 0 apps,
 *                 ENGAPIClientIsStoreFailedAppInfoEnabled FALSE,
 *                 CLIENT_GetTPListAppInfo OK,
 *                 STORAGE_API_GetPAITTransponderListVersionInfo ERROR
 * @return       : OK, "Not Available" in buffer
 ******************************************************************************/
TEST_F(AppCatalogDiagTest,
    AppCatalog_GetDiagnosticsInfo_StorageGetVersionFailsTestPositive)
{
    STATUS ret;

    /* Arrange */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        GetStoredPAITVersion(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_PAIT_VERSION),
            testing::Return(OK)));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        LocalDatasource_GetAppInfos(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nullptr),
            testing::SetArgPointee<1>(0UL),
            testing::Return(OK)));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        ENGAPIClientIsStoreFailedAppInfoEnabled())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        CLIENT_GetTPListAppInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* ConvertAnsiTime must NOT be reached when storage fails */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(testing::_, testing::_))
        .Times(0);

    /* Act */
    ret = AppCatalog_GetDiagnosticsInfo(diag_buf_, TEST_BUF_SIZE);

    /* Assert */
    EXPECT_EQ(ret, OK);
    EXPECT_NE(strstr((char *)diag_buf_, "Not Available"), nullptr);
    EXPECT_NE(strstr((char *)diag_buf_,
        "APPSTORE FEATURE INFO END"), nullptr);
}

/*******************************************************************************
 * TC6
 * @Test Case Number: 6
 * @brief: Happy path — ConvertAnsiTime succeeds, formatted date in buffer
 * @details: Full positive path: all APIs succeed. The PR delta formats
 *           last_updated_time via ENGAPIAppBaseConvertAnsiTimeToAnsiTM()
 *           and writes the result in DDMMYYYY,HHMMSS format. The output
 *           buffer must contain "EPG Transponder List" and the formatted
 *           major/minor version numbers. ConvertAnsiTime must be called
 *           exactly once with the last_updated_time value from the storage
 *           info struct.
 * @param[in]    : all APIs return OK, app_major_version=TEST_APP_MAJOR_VER,
 *                 app_minor_version=TEST_APP_MINOR_VER,
 *                 last_updated_time=TEST_ANSI_TIME,
 *                 ansi_tm filled with representative date
 * @return       : OK, "EPG Transponder List" in buffer
 ******************************************************************************/
TEST_F(AppCatalogDiagTest,
    AppCatalog_GetDiagnosticsInfo_FullHappyPathConvertAnsiTimeOKTestPositive)
{
    STATUS ret;
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tplist_info;
    ANSI_TIME ansi_tm_result;

    memset(&tplist_info, 0, sizeof(tplist_info));
    tplist_info.pait_version      = 1;   /* Non-zero to pass the condition check */
    tplist_info.app_major_version = TEST_APP_MAJOR_VER;
    tplist_info.app_minor_version = TEST_APP_MINOR_VER;
    tplist_info.parse_status      = TEST_PARSE_STATUS;
    tplist_info.last_updated_time = TEST_ANSI_TIME;

    memset(&ansi_tm_result, 0, sizeof(ansi_tm_result));
    /* Represent 2024-01-15 10:30:00 before year/month adjustment in source */
    ansi_tm_result.tm_mday  = 15;
    ansi_tm_result.tm_mon   = 0;   /* 0 = January before +1 adjustment */
    ansi_tm_result.tm_year  = 124; /* 2024 - 1900 before +1900 adjustment */
    ansi_tm_result.tm_hour  = 10;
    ansi_tm_result.tm_min   = 30;
    ansi_tm_result.tm_sec   = 0;

    /* Arrange */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        GetStoredPAITVersion(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_PAIT_VERSION),
            testing::Return(OK)));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        LocalDatasource_GetAppInfos(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nullptr),
            testing::SetArgPointee<1>(0UL),
            testing::Return(OK)));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        ENGAPIClientIsStoreFailedAppInfoEnabled())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        CLIENT_GetTPListAppInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(tplist_info),
            testing::Return(OK)));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(
            testing::Eq(TEST_ANSI_TIME), testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(ansi_tm_result),
            testing::Return(OK)));

    /* Act */
    ret = AppCatalog_GetDiagnosticsInfo(diag_buf_, TEST_BUF_SIZE);

    /* Assert */
    EXPECT_EQ(ret, OK);
    EXPECT_NE(strstr((char *)diag_buf_, "EPG Transponder  List"), nullptr);
    EXPECT_NE(strstr((char *)diag_buf_, "Ver:-3.1"), nullptr);
    EXPECT_NE(strstr((char *)diag_buf_, "Size:-0"), nullptr);
    EXPECT_NE(strstr((char *)diag_buf_, "Last_updated_Time:-15012024,103000"), nullptr);
    EXPECT_NE(strstr((char *)diag_buf_,
        "APPSTORE FEATURE INFO END"), nullptr);
}

/*******************************************************************************
 * TC7
 * @Test Case Number: 7
 * @brief: ConvertAnsiTime fails — empty date string used in snprintf
 * @details: Boundary case for the PR delta: when
 *           ENGAPIAppBaseConvertAnsiTimeToAnsiTM() returns ERROR, string_date
 *           stays as an empty array (zeroed).  The snprintf for the tplist
 *           block is still executed (with the empty string_date).  The
 *           function must still return OK and append the end marker.
 * @param[in]    : all APIs return OK except ConvertAnsiTime which returns ERROR
 * @return       : OK, "EPG Transponder List" in buffer (with empty date)
 ******************************************************************************/
TEST_F(AppCatalogDiagTest,
    AppCatalog_GetDiagnosticsInfo_ConvertAnsiTimeFailsTestPositive)
{
    STATUS ret;
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tplist_info;

    memset(&tplist_info, 0, sizeof(tplist_info));
    tplist_info.pait_version      = 1;   /* Non-zero to pass the condition check */
    tplist_info.app_major_version = TEST_APP_MAJOR_VER;
    tplist_info.app_minor_version = TEST_APP_MINOR_VER;
    tplist_info.parse_status      = TEST_PARSE_STATUS;
    tplist_info.last_updated_time = TEST_ANSI_TIME;

    /* Arrange */
    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        GetStoredPAITVersion(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(TEST_PAIT_VERSION),
            testing::Return(OK)));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        LocalDatasource_GetAppInfos(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nullptr),
            testing::SetArgPointee<1>(0UL),
            testing::Return(OK)));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        ENGAPIClientIsStoreFailedAppInfoEnabled())
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        CLIENT_GetTPListAppInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        STORAGE_API_GetPAITTransponderListVersionInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(tplist_info),
            testing::Return(OK)));

    EXPECT_CALL(
        GetInstance<MHC_ACM_appcatalogMock>(),
        ENGAPIAppBaseConvertAnsiTimeToAnsiTM(
            testing::Eq(TEST_ANSI_TIME), testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    ret = AppCatalog_GetDiagnosticsInfo(diag_buf_, TEST_BUF_SIZE);

    /* Assert */
    EXPECT_EQ(ret, OK);
    EXPECT_NE(strstr((char *)diag_buf_, "EPG Transponder  List"), nullptr);
    EXPECT_NE(strstr((char *)diag_buf_,
        "APPSTORE FEATURE INFO END"), nullptr);
}
