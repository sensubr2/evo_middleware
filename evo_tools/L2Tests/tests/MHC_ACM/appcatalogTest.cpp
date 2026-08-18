/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Source file under test: engine/MHC_ACM/appstore/code/appcatalog.c
 *
 * L2 component integration tests for appcatalog.c.
 * Covers:
 *   - AppCatalog_Create
 *   - AppCatalog_Destroy
 *   - AppCatalog_SetEventHandler
 *   - AppCatalog_GetPaitTransponderNames
 *   - AppCatalog_GetPaitDefaultTuningData
 *   - AppCatalog_GetPaitDefaultEntryPointIndex
 *
 * All MHC_ACM appstore source files are compiled as real code (see src.mk).
 * External dependencies are mocked via MHC_ACMMultiMock (MHC_ACMTest.h).
 * No same-component functions are mocked.
 */

#include "MHC_ACMTest.h"

using namespace testing;

/*
 * AppCatalog_Create tests
 * maxSources == 0 returns ERROR immediately without any API call.
 * maxSources > 0 calls APIMalloc twice (catalog struct, sources array).
 */

/* Test case 1 */
TEST_F(MHC_ACMComponentTest, AppCatalog_Create_ZeroSourcesTestNegative)
{
    AppCatalog *catalog = NULL;

    STATUS ret = AppCatalog_Create(&catalog, 0);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(catalog, (AppCatalog *)NULL);
}

/* Test case 2 */
TEST_F(MHC_ACMComponentTest, AppCatalog_Create_AllocFailCatalogTestNegative)
{
    AppCatalog *catalog = NULL;

    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(1)
        .WillOnce(Return(nullptr));

    STATUS ret = AppCatalog_Create(&catalog, 1);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(catalog, (AppCatalog *)NULL);
}

/* Test case 3 */
TEST_F(MHC_ACMComponentTest, AppCatalog_Create_AllocFailSourcesTestNegative)
{
    AppCatalog *catalog = NULL;
    static AppCatalog catalogBuf;

    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(2)
        .WillOnce(Return(&catalogBuf))
        .WillOnce(Return(nullptr));

    EXPECT_CALL(GetCoreMock(), APIFree(_))
        .Times(1);

    STATUS ret = AppCatalog_Create(&catalog, 1);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(catalog, (AppCatalog *)NULL);
}

/* Test case 4 */
TEST_F(MHC_ACMComponentTest, AppCatalog_Create_ValidTestPositive)
{
    AppCatalog *catalog = NULL;

    static AppCatalog catalogBuf;
    static DataSource *sourcesBuf[1];

    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(2)
        .WillOnce(Return(&catalogBuf))
        .WillOnce(Return(sourcesBuf));

    STATUS ret = AppCatalog_Create(&catalog, 1);

    EXPECT_EQ(ret, OK);
    EXPECT_NE(catalog, (AppCatalog *)NULL);
}

/*
 * AppCatalog_Destroy tests
 */

/* Test case 5 */
TEST_F(MHC_ACMComponentTest, AppCatalog_Destroy_NullCatalogTestNegative)
{
    STATUS ret = AppCatalog_Destroy(NULL);

    EXPECT_EQ(ret, ERROR);
}

/*
 * AppCatalog_SetEventHandler test
 * Stores the handler and returns OK.  No external API calls.
 */

/* Test case 6 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_SetEventHandler_ValidHandlerTestPositive)
{
    STATUS(*handler)(ULONG, void *) = [](ULONG, void *) -> STATUS {
        return OK;
    };

    STATUS ret = AppCatalog_SetEventHandler(handler);

    EXPECT_EQ(ret, OK);
}

/*
 * AppCatalog_GetPaitTransponderNames tests (PR #1702)
 *
 * AppCatalog_GetPaitTransponderNames validates its parameters before calling
 * LoadPaitAppNode.  The parameter checks are:
 *   - entry_point_names != NULL
 *   - entry_point_size  != 0
 *   - entrypoint_count  != NULL
 *   - *entrypoint_count != 0
 * When any check fails the function returns ERROR immediately with
 * no API calls.
 * When all parameters are valid the function calls:
 *   1. CLIENT_GetTPListAppInfo (Core mock)
 *   2. APIFFS_Open inside ReadStoredPaitXmlData (filename is a stack buffer,
 *      no APIMalloc at this stage)
 */

/* Test case 7 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitTransponderNames_NullBufferTestNegative)
{
    USHORT count = 1;

    STATUS ret = AppCatalog_GetPaitTransponderNames(
        (BOOLEAN)FALSE, NULL, 32U, &count);

    EXPECT_EQ(ret, ERROR);
}

/* Test case 8 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitTransponderNames_ZeroSizeTestNegative)
{
    UBYTE names[32] = {0};
    USHORT count = 1;

    STATUS ret = AppCatalog_GetPaitTransponderNames(
        (BOOLEAN)FALSE, names, 0U, &count);

    EXPECT_EQ(ret, ERROR);
}

/* Test case 9 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitTransponderNames_NullCountPtrTestNegative)
{
    UBYTE names[32] = {0};

    STATUS ret = AppCatalog_GetPaitTransponderNames(
        (BOOLEAN)FALSE, names, 32U, NULL);

    EXPECT_EQ(ret, ERROR);
}

/* Test case 10 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitTransponderNames_ZeroCountTestNegative)
{
    UBYTE names[32] = {0};
    USHORT count = 0;

    STATUS ret = AppCatalog_GetPaitTransponderNames(
        (BOOLEAN)FALSE, names, 32U, &count);

    EXPECT_EQ(ret, ERROR);
}

/* Test case 11 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitTransponderNames_LoadFailTestNegative)
{
    UBYTE names[32] = {0};
    USHORT count = 1;

    /* CLIENT_GetTPListAppInfo is called first inside LoadPaitAppNode.
     * APIFFS_Open fails → ReadStoredPaitXmlData returns ERROR →
     * LoadPaitAppNode returns ERROR → function returns ERROR */
    EXPECT_CALL(GetCoreMock(), CLIENT_GetTPListAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(Return(FFS_ERR_FILE_NOT_FOUND));

    STATUS ret = AppCatalog_GetPaitTransponderNames(
        (BOOLEAN)FALSE, names, 32U, &count);

    EXPECT_EQ(ret, ERROR);
}

/*
 * AppCatalog_GetPaitDefaultTuningData tests (PR #1702)
 *
 * Parameter guards checked before LoadPaitAppNode:
 *   - default_entry_point != NULL
 *   - entrypoint_count != 0
 * On failure returns PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER.
 */

/* Test case 12 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitDefaultTuningData_NullBufferTestNegative)
{
    PAIT_TRNSPONDER_PARSE_STATUS ret =
        AppCatalog_GetPaitDefaultTuningData((BOOLEAN)FALSE, NULL, 1U);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/* Test case 13 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitDefaultTuningData_ZeroCountTestNegative)
{
    SATELLITE_DELIVERY ep = {0};

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        AppCatalog_GetPaitDefaultTuningData((BOOLEAN)FALSE, &ep, 0U);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/* Test case 14 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitDefaultTuningData_LoadFailTestNegative)
{
    SATELLITE_DELIVERY ep = {0};

    /* CLIENT_GetTPListAppInfo is called first inside LoadPaitAppNode.
     * APIFFS_Open fails → ReadStoredPaitXmlData returns ERROR →
     * LoadPaitAppNode returns ERROR → function returns ERROR_OTHER */
    EXPECT_CALL(GetCoreMock(), CLIENT_GetTPListAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(Return(FFS_ERR_FILE_NOT_FOUND));

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        AppCatalog_GetPaitDefaultTuningData((BOOLEAN)FALSE, &ep, 1U);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/*
 * AppCatalog_GetPaitDefaultEntryPointIndex tests (PR #1702)
 *
 * NULL pointer guard returns ERROR immediately.
 * When valid, LoadPaitAppNode is called:
 *   1. CLIENT_GetTPListAppInfo (Core mock)
 *   2. APIFFS_Open  — if non-OK, ReadStoredPaitXmlData returns ERROR
 */

/* Test case 15 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitDefaultEntryPointIndex_NullParamTestNegative)
{
    STATUS ret = AppCatalog_GetPaitDefaultEntryPointIndex(NULL);

    EXPECT_EQ(ret, ERROR);
}

/* Test case 16 */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitDefaultEntryPointIndex_LoadFailTestNegative)
{
    USHORT index = 0;

    /* CLIENT_GetTPListAppInfo is called first inside LoadPaitAppNode.
     * APIFFS_Open fails → ReadStoredPaitXmlData returns ERROR →
     * LoadPaitAppNode returns ERROR → function returns ERROR */
    EXPECT_CALL(GetCoreMock(), CLIENT_GetTPListAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(Return(FFS_ERR_FILE_NOT_FOUND));

    STATUS ret = AppCatalog_GetPaitDefaultEntryPointIndex(&index);

    EXPECT_EQ(ret, ERROR);
}
