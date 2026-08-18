/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Source file under test: engine/MHC_ACM/appstore/code/parsepait.c
 *
 * L2 component integration tests for parsepait.c.
 * Covers:
 *   - GetStoredPAITVersion
 *   - ProcessPAITXMLVersion
 *
 * All MHC_ACM appstore source files are compiled as real code (see src.mk).
 * External dependencies are mocked via MHC_ACMMultiMock (MHC_ACMTest.h).
 * No same-component functions are mocked.
 *
 * GetStoredPAITVersion call sequence:
 *   1. NULL-version guard   — returns ERROR with no API calls.
 *   2. APIMalloc(filename)  — if NULL, returns ERROR.
 *   3. APIFFS_Open          — if not FFS_ERR_OK, frees filename, returns ERROR.
 *   4. APIFFS_GetFileInfo   — if not FFS_ERR_OK, closes, frees filename,
 *                             returns ERROR.
 *   5. APIMalloc(data buf)  — if NULL, closes, frees filename, returns ERROR.
 *   6. APIFFS_Read + ProcessPAITXMLVersion on success path.
 */

#include "MHC_ACMTest.h"

using namespace testing;

/*
 * GetStoredPAITVersion tests
 */

/* Test case 1 */
TEST_F(MHC_ACMComponentTest, GetStoredPAITVersion_NullVersionTestNegative)
{
    /* No mocks needed — the function returns ERROR before any API call. */
    STATUS ret = GetStoredPAITVersion(NULL);

    EXPECT_EQ(ret, ERROR);
}

/* Test case 2 */
TEST_F(MHC_ACMComponentTest, GetStoredPAITVersion_AllocFailTestNegative)
{
    UBYTE version = 0;

    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(1)
        .WillOnce(Return(nullptr));

    STATUS ret = GetStoredPAITVersion(&version);

    EXPECT_EQ(ret, ERROR);
}

/* Test case 3 */
TEST_F(MHC_ACMComponentTest, GetStoredPAITVersion_FileOpenFailTestNegative)
{
    UBYTE version = 0;
    /* MAX_FILENAME is the same constant used by GetStoredPAITVersion internally
     * (defined as MAX_OBJ_NAME_LENGTH in interactiveheaders/appinfo.h). */
    static char fileNameBuf[MAX_FILENAME];

    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(1)
        .WillOnce(Return(fileNameBuf));

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(Return(FFS_ERR_FILE_NOT_FOUND));

    EXPECT_CALL(GetCoreMock(), APIFree(_))
        .Times(1);

    STATUS ret = GetStoredPAITVersion(&version);

    EXPECT_EQ(ret, ERROR);
}

/*
 * GetStoredPAITVersion positive (full success path) test
 *
 * The Core_4_0CommonMock is used to simulate:
 *   - APIMalloc x2 (filename buffer, data buffer)
 *   - APIFFS_Open  (FFS_ERR_OK)
 *   - APIFFS_GetFileInfo (FFS_ERR_OK, sets file_size = kFileSize)
 *   - APIFFS_Read  (FFS_ERR_OK, sets length = kFileSize so the size
 *                  check passes)
 *   - APIFFS_Close
 *   - APIFree x2 (data buffer, filename buffer)
 *
 * The iengine XML stubs (g_ixmlStubs) are configured to return a valid
 * "PAIT" document with version attribute "5", so ProcessPAITXMLVersion
 * sets *version = 5 and returns OK.
 */

/* Test case 4 */
TEST_F(MHC_ACMComponentTest, GetStoredPAITVersion_SuccessTestPositive)
{
    UBYTE version = 0;
    static char fileNameBuf[MAX_FILENAME];
    static char dataBuf[12]; /* kFileSize(10) + 2 = 12 */
    const ULONG kFileSize = 10;

    iEngineIxmlMock_SetParseSuccess((BOOLEAN)1);
    iEngineIxmlMock_SetPAITVersionNode("PAIT", "5");

    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(2)
        .WillOnce(Return(fileNameBuf))
        .WillOnce(Return(dataBuf));

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(Return(FFS_ERR_OK));

    EXPECT_CALL(GetCoreMock(), APIFFS_GetFileInfo(_, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(kFileSize), Return(FFS_ERR_OK)));

    EXPECT_CALL(GetCoreMock(), APIFFS_Read(_, _, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<3>(kFileSize), Return(FFS_ERR_OK)));

    EXPECT_CALL(GetCoreMock(), APIFFS_Close(_))
        .Times(1)
        .WillOnce(Return(FFS_ERR_OK));

    EXPECT_CALL(GetCoreMock(), APIFree(_))
        .Times(2);

    STATUS ret = GetStoredPAITVersion(&version);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(version, (UBYTE)5);
}

/*
 * ProcessPAITXMLVersion positive test
 *
 * The iengine XML stubs are configured via g_ixmlStubs so that
 * iengine_ixmlParseBufferEx returns success, the document tree
 * presents a "PAIT" node with a "ver" attribute value of "7", and
 * the function returns OK with version set to 7.
 */

/* Test case 5 */
TEST_F(MHC_ACMComponentTest, ProcessPAITXMLVersion_ValidVersionTestPositive)
{
    UBYTE version = 0;
    /* content ignored by the iengine stubs — non-const because
     * ProcessPAITXMLVersion takes UBYTE * (read-only in practice) */
    UBYTE xmlData[] = "<dummy_xml>";

    iEngineIxmlMock_SetParseSuccess((BOOLEAN)1);
    iEngineIxmlMock_SetPAITVersionNode("PAIT", "7");

    STATUS ret = ProcessPAITXMLVersion(xmlData, &version);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(version, (UBYTE)7);
}
