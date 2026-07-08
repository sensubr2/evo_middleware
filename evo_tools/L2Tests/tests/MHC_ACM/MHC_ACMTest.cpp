/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * MHC_ACM L2 component test implementation.
 * MultiMock, fixture, linker stubs, and test cases for the MHC_ACM
 * appstore component (appcatalog, appinfo, manifest, downloadmanager,
 * dsmccdatasource, localdatasource, serviceaccesslayer, httpdatasource,
 * parsepait — including GetStoredPAITVersion, ProcessPAITXMLVersion).
 */

#include "MHC_ACMTest.h"
#include <cstring>
#include <cstdlib>

using namespace testing;

/* ============================================================ */
/* MultiMock implementation                                      */
/* ============================================================ */

MHC_ACMMultiMock::MHC_ACMMultiMock()
    : Core_4_0CommonMock(), core_4_0Client_cfgMock(), cmcf_evolutionMock(), iEngineCommonMock(),
      AppEngineCommonMock(), AppManagerCommonMock() {}

MHC_ACMMultiMock::~MHC_ACMMultiMock() {}

/* ============================================================ */
/* Fixture implementation                                        */
/* ============================================================ */

Core_4_0CommonMock& MHC_ACMComponentTest::GetCoreMock()
{
    return GetInstance<MHC_ACMMultiMock>();
}

void MHC_ACMComponentTest::SetUp()
{
    iEngineIxmlMock_Reset();
}

void MHC_ACMComponentTest::TearDown()
{
    iEngineIxmlMock_Reset();
}

/* ============================================================ */
/* Test cases                                                    */
/* ============================================================ */

/*
 * DownloadManager_SetEventHandler tests
 * The function simply stores the function-pointer and returns OK.
 * No external API calls are made, so no mock expectations are needed.
 */

TEST_F(MHC_ACMComponentTest, DownloadManager_SetEventHandler_ValidHandlerTestPositive)
{
    STATUS(*handler)(ULONG, void *) = [](ULONG, void *) -> STATUS { return OK; };

    STATUS ret = DownloadManager_SetEventHandler(handler);

    EXPECT_EQ(ret, OK);
}

TEST_F(MHC_ACMComponentTest, DownloadManager_SetEventHandler_NullHandlerTestPositive)
{
    STATUS ret = DownloadManager_SetEventHandler(NULL);

    EXPECT_EQ(ret, OK);
}

TEST_F(MHC_ACMComponentTest, DownloadManager_SetComponetHandler_ValidHandlerTestPositive)
{
    STATUS(*handler)(ULONG, void *) = [](ULONG, void *) -> STATUS { return OK; };

    STATUS ret = DownloadManager_SetComponetHandler(handler);

    EXPECT_EQ(ret, OK);
}

TEST_F(MHC_ACMComponentTest, DownloadManager_SetComponetHandler_NullHandlerTestPositive)
{
    STATUS ret = DownloadManager_SetComponetHandler(NULL);

    EXPECT_EQ(ret, OK);
}

/*
 * AppCatalog_Create tests
 * maxSources == 0 returns ERROR immediately without any API call.
 * maxSources > 0 calls APIMalloc twice (catalog struct, sources array).
 */

TEST_F(MHC_ACMComponentTest, AppCatalog_Create_ZeroSourcesTestNegative)
{
    AppCatalog *catalog = NULL;

    STATUS ret = AppCatalog_Create(&catalog, 0);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(catalog, (AppCatalog *)NULL);
}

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

TEST_F(MHC_ACMComponentTest, AppCatalog_Destroy_NullCatalogTestNegative)
{
    STATUS ret = AppCatalog_Destroy(NULL);

    EXPECT_EQ(ret, ERROR);
}

/*
 * AppCatalog_SetEventHandler test
 * Stores the handler and returns OK.  No external API calls.
 */

TEST_F(MHC_ACMComponentTest, AppCatalog_SetEventHandler_ValidHandlerTestPositive)
{
    STATUS(*handler)(ULONG, void *) = [](ULONG, void *) -> STATUS { return OK; };

    STATUS ret = AppCatalog_SetEventHandler(handler);

    EXPECT_EQ(ret, OK);
}

/*
 * GetStoredPAITVersion tests (parsepait.c)
 *
 * The function reads a stored PAIT XML file from flash and extracts the
 * version byte.  The call sequence is:
 *   1. NULL-version guard   — returns ERROR with no API calls.
 *   2. APIMalloc(filename)  — if NULL, returns ERROR.
 *   3. APIFFS_Open          — if not FFS_ERR_OK, frees filename, returns ERROR.
 *   4. APIFFS_GetFileInfo   — if not FFS_ERR_OK, closes, frees filename, returns ERROR.
 *   5. APIMalloc(data buf)  — if NULL, closes, frees filename, returns ERROR.
 *   6. APIFFS_Read + ProcessPAITXMLVersion on success path.
 */

TEST_F(MHC_ACMComponentTest, GetStoredPAITVersion_NullVersionTestNegative)
{
    /* No mocks needed — the function returns ERROR before any API call. */
    STATUS ret = GetStoredPAITVersion(NULL);

    EXPECT_EQ(ret, ERROR);
}

TEST_F(MHC_ACMComponentTest, GetStoredPAITVersion_AllocFailTestNegative)
{
    UBYTE version = 0;

    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(1)
        .WillOnce(Return(nullptr));

    STATUS ret = GetStoredPAITVersion(&version);

    EXPECT_EQ(ret, ERROR);
}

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
 * ProcessPAITXMLVersion positive test
 *
 * The iengine XML stubs are configured via g_ixmlStubs so that
 * iengine_ixmlParseBufferEx returns success, the document tree
 * presents a "PAIT" node with a "ver" attribute value of "7", and
 * the function returns OK with version set to 7.
 */

TEST_F(MHC_ACMComponentTest, ProcessPAITXMLVersion_ValidVersionTestPositive)
{
    UBYTE version = 0;
    const UBYTE xmlData[] = "<dummy_xml>"; /* content ignored by the iengine stubs */

    iEngineIxmlMock_SetParseSuccess((BOOLEAN)1);
    iEngineIxmlMock_SetPAITVersionNode("PAIT", "7");

    STATUS ret = ProcessPAITXMLVersion(const_cast<UBYTE *>(xmlData), &version);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(version, (UBYTE)7);
}

/*
 * GetStoredPAITVersion positive (full success path) test
 *
 * The Core_4_0CommonMock is used to simulate:
 *   - APIMalloc x2 (filename buffer, data buffer)
 *   - APIFFS_Open  (FFS_ERR_OK)
 *   - APIFFS_GetFileInfo (FFS_ERR_OK, sets file_size = kFileSize)
 *   - APIFFS_Read  (FFS_ERR_OK, sets length = kFileSize so the size check passes)
 *   - APIFFS_Close
 *   - APIFree x2 (data buffer, filename buffer)
 *
 * The iengine XML stubs (g_ixmlStubs) are configured to return a valid
 * "PAIT" document with version attribute "5", so ProcessPAITXMLVersion
 * sets *version = 5 and returns OK.
 */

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
