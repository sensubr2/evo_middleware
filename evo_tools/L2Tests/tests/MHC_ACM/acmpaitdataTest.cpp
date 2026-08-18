/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Source file under test: engine/MHC_ACM/appstore/code/acmpaitdata.c
 *
 * L2 component integration tests for acmpaitdata.c.
 * Covers:
 *   - MhcAcmApiPaitGetDefaultTuningData
 *   - MhcAcmApiPaitGetDefaultEntryPointName
 *   - MhcAcmApiPaitGetDefaultEntryPointIndex
 *
 * All MHC_ACM appstore source files are compiled as real code (see src.mk).
 * External dependencies are mocked via MHC_ACMMultiMock (MHC_ACMTest.h).
 * No same-component functions are mocked.
 */

#include "MHC_ACMTest.h"

using namespace testing;

/*
 * MhcAcmApiPaitGetDefaultTuningData tests (PR #1702)
 *
 * Wraps AppCatalog_GetPaitDefaultTuningData with a NULL/zero guard.
 */

/* Test case 1 */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultTuningData_NullBufferTestNegative)
{
    PAIT_TRNSPONDER_PARSE_STATUS ret =
        MhcAcmApiPaitGetDefaultTuningData((BOOLEAN)FALSE, 1U, NULL);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/* Test case 2 */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultTuningData_ZeroCountTestNegative)
{
    SATELLITE_DELIVERY ep = {0};

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        MhcAcmApiPaitGetDefaultTuningData((BOOLEAN)FALSE, 0U, &ep);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/* Test case 3 */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultTuningData_LoadFailTestNegative)
{
    SATELLITE_DELIVERY ep = {0};

    /* CLIENT_GetTPListAppInfo is called first inside LoadPaitAppNode.
     * APIFFS_Open fails → ReadStoredPaitXmlData fails →
     * LoadPaitAppNode fails → function returns ERROR_OTHER */
    EXPECT_CALL(GetCoreMock(), CLIENT_GetTPListAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(Return(FFS_ERR_FILE_NOT_FOUND));

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        MhcAcmApiPaitGetDefaultTuningData((BOOLEAN)FALSE, 1U, &ep);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/*
 * MhcAcmApiPaitGetDefaultEntryPointName tests (PR #1702)
 *
 * The wrapper first allocates a local ep_buffer via APIMalloc.
 * When parameters are NULL/zero the function returns
 * PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER with no API calls.
 * When APIMalloc for ep_buffer fails the function returns
 * PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER after one APIMalloc call.
 */

/* Test case 4 */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultEntryPointName_NullBufferTestNegative)
{
    PAIT_TRNSPONDER_PARSE_STATUS ret =
        MhcAcmApiPaitGetDefaultEntryPointName((BOOLEAN)FALSE, 1U, NULL);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/* Test case 5 */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultEntryPointName_ZeroCountTestNegative)
{
    UBYTE names[32] = {0};

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        MhcAcmApiPaitGetDefaultEntryPointName((BOOLEAN)FALSE, 0U, names);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/* Test case 6 */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultEntryPointName_AllocFailTestNegative)
{
    UBYTE names[32] = {0};

    /* APIMalloc for ep_buffer fails — AppCatalog_GetPaitTransponderNames
     * is never reached. */
    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(1)
        .WillOnce(Return(nullptr));

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        MhcAcmApiPaitGetDefaultEntryPointName((BOOLEAN)FALSE, 1U, names);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/*
 * MhcAcmApiPaitGetDefaultEntryPointIndex tests (PR #1702)
 *
 * Wraps AppCatalog_GetPaitDefaultEntryPointIndex with a NULL guard.
 */

/* Test case 7 */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultEntryPointIndex_NullParamTestNegative)
{
    STATUS ret = MhcAcmApiPaitGetDefaultEntryPointIndex(NULL);

    EXPECT_EQ(ret, ERROR);
}

/* Test case 8 */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultEntryPointIndex_LoadFailTestNegative)
{
    USHORT index = 0;

    /* CLIENT_GetTPListAppInfo is called first inside LoadPaitAppNode.
     * APIFFS_Open fails → ReadStoredPaitXmlData fails →
     * LoadPaitAppNode fails → function returns ERROR */
    EXPECT_CALL(GetCoreMock(), CLIENT_GetTPListAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(Return(FFS_ERR_FILE_NOT_FOUND));

    STATUS ret = MhcAcmApiPaitGetDefaultEntryPointIndex(&index);

    EXPECT_EQ(ret, ERROR);
}
