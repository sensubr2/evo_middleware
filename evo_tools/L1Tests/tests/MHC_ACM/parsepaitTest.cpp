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
 * parsepaitTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 06-08-2026
 *
 * @brief L1 unit tests for public functions introduced/modified in
 *        engine/MHC_ACM/appstore/code/parsepait.c by PRs 1702, 1707, 1718.
 *
 *        Functions under test:
 *
 *          PR-1707:
 *            - PAIT_updatePaitVersionCheckStatus() — sets the internal
 *              version-check state used by PAIT_checkVersion().
 *            - PAIT_getNumberOfAppsInPAIT()        — returns the count of
 *              apps found in the last parsed PAIT.
 *
 *          PR-1702:
 *            - ReadStoredPaitXmlData()             — reads pait.xml from
 *              flash into a caller-supplied heap buffer.
 *            - PAIT_getActiveEpgAppID()            — returns the active EPG
 *              app ID (from global or stored file).
 *            - PAIT_storePAITXml()                 — persists raw PAIT XML
 *              bytes to flash storage.
 *            - FindTranspondersNode()              — locates the
 *              <transponders> element inside an <application> node.
 *            - FindFirstTranspondersNode()         — wrapper that searches
 *              for any <transponders> element using FindTranspondersNode.
 *            - FindApplicationNode()               — locates an <application>
 *              element with matching type/app_id attributes.
 *            - ExtractTransponderNames()           — extracts transponder
 *              names from a <transponders> XML node.
 *            - ExtractTransponderDefaultIndex()    — reads the default_index
 *              attribute from a <transponders> node.
 *
 *          PR-1718:
 *            - ExtractTransponderTuningData()      — parses tuning parameters
 *              from a <transponders> XML node.
 *
 *        Test coverage strategy:
 *          - Null-parameter guard tests (no mocking required) — confirm that
 *            each function returns ERROR/NULL when passed invalid inputs.
 *          - FFS-interaction tests — exercise ReadStoredPaitXmlData() and
 *            PAIT_getActiveEpgAppID() through APIMalloc / APIFFS_* mocks.
 *          - State-driven tests — exercise PAIT_updatePaitVersionCheckStatus()
 *            + PAIT_checkVersion() with CHECKSTATUS_EQUAL / NOT_EQUAL.
 *          - IXML-interaction tests — exercise ExtractTransponderDefaultIndex()
 *            with iengine_ixml mocks to verify attribute-lookup behaviour.
 */

#include "parsepaitMock.h"
#include <cstring>

/* =========================================================================
 * Test constants
 * ========================================================================= */
static constexpr UBYTE  TEST_EPG_APP_ID      = 42U;
static constexpr ULONG  TEST_FILE_ID         = 77UL;
static constexpr ULONG  TEST_FILE_SIZE       = 128UL;
static constexpr USHORT TEST_EP_CAPACITY     = 4U;
static constexpr USHORT TEST_EP_SIZE         = 64U;
static constexpr USHORT TEST_DEFAULT_INDEX   = 2U;

/* =========================================================================
 * Aggregated mock fixture
 * ========================================================================= */

namespace {

class MHC_ACM_ParsepaitMocks
    : public ::testing::NiceMock<MHC_ACM_parsepaitMock>
{
public:
    MHC_ACM_ParsepaitMocks()  {}
    ~MHC_ACM_ParsepaitMocks() {}
};

/* =========================================================================
 * Test fixture
 * ========================================================================= */

class ParsepaitTest : public EvoBaseFixture<MHC_ACM_ParsepaitMocks>
{
public:
    void SetUp() override
    {
        /* Default: memory helpers use real malloc/free so that internal
         * strdup / memset calls inside parsepait.c do not crash. */
        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            APIMalloc(testing::_))
            .WillByDefault(testing::Invoke(
                [](size_t sz) -> void * { return malloc(sz); }));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            APIFree(testing::_))
            .WillByDefault(testing::Invoke(
                [](void *p) { free(p); }));

        /* Default: FFS calls return "file not found" so that any code
         * path that opens pait.xml fails safely. */
        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            APIFFS_Open(testing::_, testing::_, testing::_,
                testing::_, testing::_, testing::_))
            .WillByDefault(testing::Return(FFS_ERR_FILE_NOT_FOUND));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            APIFFS_Close(testing::_))
            .WillByDefault(testing::Return(FFS_ERR_OK));

        /* Default: SafeC string functions delegate to standard libc. */
        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            strncpy_s(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault(testing::Invoke(
                [](char *d, size_t dm, const char *s, size_t n) -> int
                {
                    strncpy(d, s, n < dm ? n : dm - 1);
                    d[dm - 1] = '\0';
                    return 0;
                }));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            strncat_s(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault(testing::Invoke(
                [](char *d, size_t dm, const char *s, size_t slen) -> int
                {
                    size_t dlen = strlen(d);
                    size_t avail = (dm > dlen) ? (dm - dlen - 1) : 0;
                    strncat(d, s, avail < slen ? avail : slen);
                    return 0;
                }));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            memzero_s(testing::_, testing::_))
            .WillByDefault(testing::Invoke(
                [](void *p, size_t n) -> int
                {
                    memset(p, 0, n);
                    return 0;
                }));

        /* Default: IXML calls return NULL/0 (safe no-op). */
        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getChildNodes(testing::_))
            .WillByDefault(testing::Return(nullptr));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getAttributes(testing::_))
            .WillByDefault(testing::Return(nullptr));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getFirstChild(testing::_))
            .WillByDefault(testing::Return(nullptr));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getNextSibling(testing::_))
            .WillByDefault(testing::Return(nullptr));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getNodeName(testing::_))
            .WillByDefault(testing::Return(nullptr));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getNodeValue(testing::_))
            .WillByDefault(testing::Return(nullptr));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNamedNodeMap_getNamedItem(testing::_, testing::_))
            .WillByDefault(testing::Return(nullptr));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNodeList_length(testing::_))
            .WillByDefault(testing::Return(0UL));

        ON_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNodeList_item(testing::_, testing::_))
            .WillByDefault(testing::Return(nullptr));
    }

    void TearDown() override {}
};

} /* namespace */

/* =========================================================================
 * PAIT_updatePaitVersionCheckStatus + PAIT_checkVersion — PR-1707
 * ========================================================================= */

/**
 * @Test Case Number: 1
 * @brief: PAIT_updatePaitVersionCheckStatus(CHECKSTATUS_EQUAL) causes
 *         PAIT_checkVersion() to return TRUE for a non-NULL data pointer.
 * @details: When the version check status is CHECKSTATUS_EQUAL, PAIT_checkVersion
 *           returns TRUE immediately without calling any external functions.
 * @param[in]    : valid (non-NULL) data pointer
 * @return       : TRUE
 */
TEST_F(ParsepaitTest,
    PAIT_updatePaitVersionCheckStatus_Equal_CheckVersionReturnsTrue_TestPositive)
{
    UBYTE dummy_data = 0;

    PAIT_updatePaitVersionCheckStatus(CHECKSTATUS_EQUAL);

    BOOLEAN result = PAIT_checkVersion(&dummy_data);

    EXPECT_EQ(result, (BOOLEAN)TRUE);
}

/**
 * @Test Case Number: 2
 * @brief: PAIT_updatePaitVersionCheckStatus(CHECKSTATUS_NOT_EQUAL) causes
 *         PAIT_checkVersion() to return FALSE for a non-NULL data pointer.
 * @details: When the version check status is CHECKSTATUS_NOT_EQUAL,
 *           PAIT_checkVersion returns FALSE immediately.
 * @param[in]    : valid (non-NULL) data pointer
 * @return       : FALSE
 */
TEST_F(ParsepaitTest,
    PAIT_updatePaitVersionCheckStatus_NotEqual_CheckVersionReturnsFalse_TestPositive)
{
    UBYTE dummy_data = 0;

    PAIT_updatePaitVersionCheckStatus(CHECKSTATUS_NOT_EQUAL);

    BOOLEAN result = PAIT_checkVersion(&dummy_data);

    EXPECT_EQ(result, (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 3
 * @brief: PAIT_checkVersion() with NULL data pointer returns FALSE.
 * @details: Guard check — a NULL paitData pointer must result in FALSE
 *           regardless of the version check status.
 * @param[in]    : NULL
 * @return       : FALSE
 */
TEST_F(ParsepaitTest,
    PAIT_checkVersion_NullDataPointer_ReturnsFalse_TestNegative)
{
    BOOLEAN result = PAIT_checkVersion(NULL);

    EXPECT_EQ(result, (BOOLEAN)FALSE);
}

/* =========================================================================
 * PAIT_getNumberOfAppsInPAIT — PR-1707
 * ========================================================================= */

/**
 * @Test Case Number: 4
 * @brief: PAIT_getNumberOfAppsInPAIT() returns a non-negative integer.
 * @details: The internal counter f_numberOfAppsInPAIT is initialised to 0.
 *           The function must return a value >= 0 with no external calls.
 * @param[in]    : none
 * @return       : 0 (default)
 */
TEST_F(ParsepaitTest,
    PAIT_getNumberOfAppsInPAIT_ReturnsDefaultZero_TestPositive)
{
    int count = PAIT_getNumberOfAppsInPAIT();

    EXPECT_EQ(count, 0);
}

/* =========================================================================
 * ReadStoredPaitXmlData — PR-1702
 * ========================================================================= */

/**
 * @Test Case Number: 5
 * @brief: ReadStoredPaitXmlData() returns ERROR when xml_data pointer is NULL.
 * @details: Both output parameters must be valid; passing NULL for xml_data
 *           triggers the guard and returns ERROR immediately.
 * @param[in]    : xml_data = NULL, xml_length = valid pointer
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ReadStoredPaitXmlData_NullXmlDataPointer_ReturnsError_TestNegative)
{
    ULONG length = 0;
    STATUS result = ReadStoredPaitXmlData(NULL, &length);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 6
 * @brief: ReadStoredPaitXmlData() returns ERROR when xml_length pointer
 *         is NULL.
 * @details: Both output parameters must be valid; passing NULL for xml_length
 *           triggers the guard and returns ERROR immediately.
 * @param[in]    : xml_data = valid pointer, xml_length = NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ReadStoredPaitXmlData_NullXmlLengthPointer_ReturnsError_TestNegative)
{
    UBYTE *data = NULL;
    STATUS result = ReadStoredPaitXmlData(&data, NULL);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 7
 * @brief: ReadStoredPaitXmlData() returns ERROR when pait.xml is not found
 *         on flash (APIFFS_Open returns FFS_ERR_FILE_NOT_FOUND).
 * @details: When the file open fails the function must clean up and return
 *           ERROR without dereferencing any pointer.
 * @param[in]    : APIFFS_Open → FFS_ERR_FILE_NOT_FOUND
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ReadStoredPaitXmlData_FileNotFound_ReturnsError_TestNegative)
{
    UBYTE *data   = NULL;
    ULONG  length = 0;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIMalloc(testing::_))
        .Times(testing::AtLeast(0))
        .WillRepeatedly(testing::Invoke(
            [](unsigned int sz) -> void * { return malloc(sz); }));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Open(testing::_, testing::_, testing::_,
            testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_FILE_NOT_FOUND));

    STATUS result = ReadStoredPaitXmlData(&data, &length);

    EXPECT_EQ(result, (STATUS)ERROR);
    EXPECT_EQ(data, nullptr);
    EXPECT_EQ(length, 0UL);
}

/**
 * @Test Case Number: 8
 * @brief: ReadStoredPaitXmlData() returns ERROR when APIMalloc fails
 *         after successfully opening the file.
 * @details: Open succeeds but APIMalloc returns NULL → function must close
 *           the file and return ERROR.
 * @param[in]    : APIFFS_Open → FFS_ERR_OK, APIFFS_GetFileInfo → FFS_ERR_OK,
 *                 APIMalloc → NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ReadStoredPaitXmlData_MallocFails_ReturnsError_TestNegative)
{
    UBYTE *data   = NULL;
    ULONG  length = 0;
    ULONG  file_id_dummy = TEST_FILE_ID;
    ULONG  file_size     = TEST_FILE_SIZE;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Open(testing::_, testing::_, testing::_,
            testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<4>(file_id_dummy),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_GetFileInfo(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(file_size),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Return(nullptr));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Close(testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_OK));

    STATUS result = ReadStoredPaitXmlData(&data, &length);

    EXPECT_EQ(result, (STATUS)ERROR);
    EXPECT_EQ(data, nullptr);
    EXPECT_EQ(length, 0UL);
}

/**
 * @Test Case Number: 9
 * @brief: ReadStoredPaitXmlData() returns ERROR when APIFFS_GetFileInfo
 *         reports a zero file size.
 * @details: A zero-byte file is treated as an invalid/empty file; the
 *           function must return ERROR without calling APIMalloc.
 * @param[in]    : APIFFS_Open → FFS_ERR_OK, APIFFS_GetFileInfo → size = 0
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ReadStoredPaitXmlData_ZeroFileSize_ReturnsError_TestNegative)
{
    UBYTE *data        = NULL;
    ULONG  length      = 0;
    ULONG  file_id_dummy = TEST_FILE_ID;
    ULONG  zero_size   = 0UL;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Open(testing::_, testing::_, testing::_,
            testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<4>(file_id_dummy),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_GetFileInfo(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(zero_size),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Close(testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_OK));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIMalloc(testing::_))
        .Times(0);

    STATUS result = ReadStoredPaitXmlData(&data, &length);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 10
 * @brief: ReadStoredPaitXmlData() returns OK when all FFS operations succeed
 *         and the full file is read.
 * @details: Verifies the happy path: open → getinfo → malloc → read → close
 *           all succeed, out pointers are populated, and OK is returned.
 * @param[in]    : All FFS mocks succeed, file size = TEST_FILE_SIZE
 * @return       : OK, *xml_data non-NULL, *xml_length = TEST_FILE_SIZE
 */
TEST_F(ParsepaitTest,
    ReadStoredPaitXmlData_AllFfsSucceeds_ReturnsOk_TestPositive)
{
    UBYTE *data        = NULL;
    ULONG  length      = 0;
    ULONG  file_id_val = TEST_FILE_ID;
    ULONG  file_sz     = TEST_FILE_SIZE;
    ULONG  read_len    = TEST_FILE_SIZE;

    /* A small heap block that APIFFS_Read will "fill" */
    static UBYTE fake_buf[TEST_FILE_SIZE + 2];
    memset(fake_buf, 0xAB, sizeof(fake_buf));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Open(testing::_, testing::_, testing::_,
            testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<4>(file_id_val),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_GetFileInfo(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(file_sz),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIMalloc(testing::Eq(file_sz + 2)))
        .Times(1)
        .WillOnce(testing::Return(static_cast<void *>(fake_buf)));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Read(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>(read_len),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Close(testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_OK));

    STATUS result = ReadStoredPaitXmlData(&data, &length);

    EXPECT_EQ(result, (STATUS)OK);
    EXPECT_NE(data, nullptr);
    EXPECT_EQ(length, TEST_FILE_SIZE);
}

/* =========================================================================
 * PAIT_getActiveEpgAppID — PR-1702
 * ========================================================================= */

/**
 * @Test Case Number: 11
 * @brief: PAIT_getActiveEpgAppID() returns ERROR when APIFFS_Open fails
 *         (file not found on flash) and the in-memory ID is not yet set.
 * @details: When f_ActiveEpgAppID is INVALID_EPGAPP_VALUE (global default),
 *           the function falls through to file I/O. If the file is absent it
 *           returns FFS_ERR_FILE_NOT_FOUND and the function returns ERROR.
 * @param[in]    : APIFFS_Open → FFS_ERR_FILE_NOT_FOUND
 * @return       : ERROR (or FFS_ERR_FILE_NOT_FOUND)
 */
TEST_F(ParsepaitTest,
    PAIT_getActiveEpgAppID_FileNotFound_ReturnsError_TestNegative)
{
    UBYTE epg_id = 0;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](unsigned int sz) -> void * { return malloc(sz); }));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFree(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *p) { free(p); }));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Open(testing::_, testing::_, testing::_,
            testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_FILE_NOT_FOUND));

    STATUS result = PAIT_getActiveEpgAppID(&epg_id);

    /* File not found → ERROR (or FFS_ERR_FILE_NOT_FOUND cast to STATUS) */
    EXPECT_NE(result, (STATUS)OK);
}

/**
 * @Test Case Number: 12
 * @brief: PAIT_getActiveEpgAppID() returns ERROR when APIMalloc fails to
 *         allocate the filename buffer.
 * @details: APIMalloc returning NULL for the filename buffer means the
 *           function cannot construct the file path → returns ERROR.
 * @param[in]    : APIMalloc → NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    PAIT_getActiveEpgAppID_MallocForFilenameFails_ReturnsError_TestNegative)
{
    UBYTE epg_id = 0;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Return(nullptr));

    STATUS result = PAIT_getActiveEpgAppID(&epg_id);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/* =========================================================================
 * PAIT_storePAITXml — PR-1702/PR-1707
 * ========================================================================= */

/**
 * @Test Case Number: 13
 * @brief: PAIT_storePAITXml() handles APIFFS_CreateDirectory failure
 *         gracefully (directory already exists is OK; any other error
 *         aborts the write).
 * @details: When CreateDirectory returns an error other than
 *           FFS_ERR_DIR_ALREADY_EXISTS, the function must not attempt
 *           to write to flash.
 * @param[in]    : APIFFS_CreateDirectory → FFS_ERR_FLASH_FAILED (failure)
 * @return       : void (no crash)
 */
TEST_F(ParsepaitTest,
    PAIT_storePAITXml_CreateDirectoryFails_NoWrite_TestNegative)
{
    UBYTE  file_data[4] = {0x3C, 0x2F, 0x3E, 0x00};
    ULONG  file_length  = 3UL;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_CreateDirectory(testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_FLASH_FAILED));

    /* APIMalloc for fullFileName must NOT be called */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIMalloc(testing::_))
        .Times(0);

    PAIT_storePAITXml(file_data, file_length);
}

/**
 * @Test Case Number: 14
 * @brief: PAIT_storePAITXml() proceeds when directory already exists.
 * @details: FFS_ERR_DIR_ALREADY_EXISTS is a non-fatal result; the function
 *           continues to create the file.  APIMalloc will be called next for
 *           the filename buffer.
 * @param[in]    : APIFFS_CreateDirectory → FFS_ERR_DIR_ALREADY_EXISTS,
 *                 APIMalloc → NULL (simulates subsequent malloc failure)
 * @return       : void (no crash)
 */
TEST_F(ParsepaitTest,
    PAIT_storePAITXml_DirectoryAlreadyExists_AttemptsMalloc_TestPositive)
{
    UBYTE  file_data[4] = {0x3C, 0x2F, 0x3E, 0x00};
    ULONG  file_length  = 3UL;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_CreateDirectory(testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_DIR_ALREADY_EXISTS));

    /* APIMalloc IS called after directory check succeeds */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Return(nullptr)); /* malloc failure stops write */

    PAIT_storePAITXml(file_data, file_length);
}

/**
 * @Test Case Number: 15
 * @brief: PAIT_storePAITXml() writes the XML payload when storage succeeds.
 * @details: Successful directory creation, filename allocation, deletion of
 *           any previous file, and file opening must lead to a write of the
 *           supplied payload and length, followed by closing the file.
 * @param[in]    : APIFFS_CreateDirectory, APIFFS_Delete, APIFFS_Open,
 *                 APIFFS_Write, and APIFFS_Close all succeed
 * @return       : void
 */
TEST_F(ParsepaitTest,
    PAIT_storePAITXml_StorageSucceeds_WritesXmlAndClosesFile_TestPositive)
{
    UBYTE file_data[] = {0x3C, 0x78, 0x2F, 0x3E, 0x00};
    const ULONG file_length = 4UL;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_CreateDirectory(testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_OK));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](size_t size) -> void * { return malloc(size); }));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Delete(testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_FILE_NOT_FOUND));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Open(testing::_, testing::_, testing::_, testing::_,
            testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&file_length](const UBYTE *, OPEN_MODE open_mode,
                ULONG open_file_length, BOOLEAN create, ULONG *file_id,
                ULONG open_flag) -> FFS_ERROR
            {
                EXPECT_EQ(O_WRONLY, open_mode);
                EXPECT_EQ(file_length, open_file_length);
                EXPECT_EQ(TRUE, create);
                EXPECT_EQ(0UL, open_flag);
                *file_id = TEST_FILE_ID;
                return FFS_ERR_OK;
            }));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Write(TEST_FILE_ID, 0,
            testing::Truly([&file_data](const UBYTE *written_data)
            {
                return memcmp(written_data, file_data, 4) == 0;
            }),
            file_length, 0))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_OK));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        APIFFS_Close(TEST_FILE_ID))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_OK));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(), APIFree(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); }));

    PAIT_storePAITXml(file_data, file_length);
}

/* =========================================================================
 * FindTranspondersNode — PR-1702
 * ========================================================================= */

/**
 * @Test Case Number: 16
 * @brief: FindTranspondersNode() returns NULL when node pointer is NULL.
 * @details: The null guard at the start of the function must prevent any
 *           dereference and return NULL immediately.
 * @param[in]    : node = NULL, target_type = "superlnb"
 * @return       : NULL
 */
TEST_F(ParsepaitTest,
    FindTranspondersNode_NullNodePointer_ReturnsNull_TestNegative)
{
    IXML_Node *result = FindTranspondersNode(NULL, "superlnb");

    EXPECT_EQ(result, nullptr);
}

/**
 * @Test Case Number: 17
 * @brief: FindTranspondersNode() returns NULL when target_type is NULL.
 * @details: A NULL target_type cannot be matched; the function must return
 *           NULL without crashing.
 * @param[in]    : node = valid pointer, target_type = NULL
 * @return       : NULL
 */
TEST_F(ParsepaitTest,
    FindTranspondersNode_NullTargetType_ReturnsNull_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));

    /* iengine_ixmlNode_getFirstChild will be called; return NULL → loop exits */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getFirstChild(testing::_))
        .Times(testing::AtLeast(0))
        .WillRepeatedly(testing::Return(nullptr));

    IXML_Node *result = FindTranspondersNode(&dummy_node, NULL);

    EXPECT_EQ(result, nullptr);
}

/**
 * @Test Case Number: 18
 * @brief: FindTranspondersNode() returns NULL when no children exist under
 *         the provided application node.
 * @details: When iengine_ixmlNode_getFirstChild returns NULL, no traversal
 *           can occur and the function returns NULL.
 * @param[in]    : node = valid, target_type = "universal", no children
 * @return       : NULL
 */
TEST_F(ParsepaitTest,
    FindTranspondersNode_NoChildren_ReturnsNull_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getFirstChild(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Return(nullptr));

    IXML_Node *result = FindTranspondersNode(&dummy_node, "universal");

    EXPECT_EQ(result, nullptr);
}

/* =========================================================================
 * FindFirstTranspondersNode — PR-1702
 * ========================================================================= */

/**
 * @Test Case Number: 19
 * @brief: FindFirstTranspondersNode() returns NULL when node pointer is NULL.
 * @details: The function delegates to FindTranspondersNode with a NULL-check.
 *           Passing NULL should return NULL without crashing.
 * @param[in]    : node = NULL
 * @return       : NULL
 */
TEST_F(ParsepaitTest,
    FindFirstTranspondersNode_NullNodePointer_ReturnsNull_TestNegative)
{
    IXML_Node *result = FindFirstTranspondersNode(NULL);

    EXPECT_EQ(result, nullptr);
}

/**
 * @Test Case Number: 20
 * @brief: FindFirstTranspondersNode() returns NULL when no transponders
 *         child node exists.
 * @details: Iterates through child nodes looking for a <transponders> node;
 *           when none are found returns NULL.
 * @param[in]    : node = valid, no matching children
 * @return       : NULL
 */
TEST_F(ParsepaitTest,
    FindFirstTranspondersNode_NoTranspondersNode_ReturnsNull_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getFirstChild(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Return(nullptr));

    IXML_Node *result = FindFirstTranspondersNode(&dummy_node);

    EXPECT_EQ(result, nullptr);
}

/* =========================================================================
 * FindApplicationNode — PR-1702
 * ========================================================================= */

/**
 * @Test Case Number: 21
 * @brief: FindApplicationNode() returns NULL when applications_node is NULL.
 * @details: The null guard at the function entry must prevent any traversal
 *           and return NULL.
 * @param[in]    : applications_node = NULL
 * @return       : NULL
 */
TEST_F(ParsepaitTest,
    FindApplicationNode_NullApplicationsNode_ReturnsNull_TestNegative)
{
    IXML_Node *result = FindApplicationNode(NULL, 1U, 5U);

    EXPECT_EQ(result, nullptr);
}

/**
 * @Test Case Number: 22
 * @brief: FindApplicationNode() returns NULL when the child list is exhausted
 *         without finding a matching application node.
 * @details: When getNodeName returns "applications" and the count attribute is
 *           1, the function calls getFirstChild once. When getFirstChild
 *           returns NULL the loop finds no match and the function returns NULL.
 * @param[in]    : applications_node with name "applications", count attr "1",
 *                 getFirstChild → NULL
 * @return       : NULL
 */
TEST_F(ParsepaitTest,
    FindApplicationNode_NoChildNodes_ReturnsNull_TestNegative)
{
    IXML_Node         dummy_node;
    IXML_NamedNodeMap dummy_map;
    IXML_Node         count_attr_node;

    memset(&dummy_node,      0, sizeof(dummy_node));
    memset(&dummy_map,       0, sizeof(dummy_map));
    memset(&count_attr_node, 0, sizeof(count_attr_node));

    /* getNodeName must return "applications" to pass the name check */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getNodeName(&dummy_node))
        .Times(1)
        .WillOnce(testing::Return("applications"));

    /* getAttributes returns a non-NULL map so count can be read */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getAttributes(&dummy_node))
        .Times(1)
        .WillOnce(testing::Return(&dummy_map));

    /* getNamedItem returns the count attribute node */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNamedNodeMap_getNamedItem(&dummy_map, testing::_))
        .Times(1)
        .WillOnce(testing::Return(&count_attr_node));

    /* getNodeValue for the count attribute returns "1" */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getNodeValue(&count_attr_node))
        .Times(1)
        .WillOnce(testing::Return("1"));

    /* getFirstChild is called for the one expected child; returns NULL */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getFirstChild(&dummy_node))
        .Times(1)
        .WillOnce(testing::Return(nullptr));

    IXML_Node *result = FindApplicationNode(&dummy_node, 2U, 7U);

    EXPECT_EQ(result, nullptr);
}

/* =========================================================================
 * ExtractTransponderNames — PR-1702
 * ========================================================================= */

/**
 * @Test Case Number: 23
 * @brief: ExtractTransponderNames() returns ERROR when transponders_node
 *         is NULL.
 * @details: Null-parameter guard — NULL node pointer must cause immediate
 *           ERROR return.
 * @param[in]    : transponders_node = NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ExtractTransponderNames_NullTranspondersNode_ReturnsError_TestNegative)
{
    static UBYTE  names_buf[TEST_EP_SIZE * TEST_EP_CAPACITY];
    USHORT        out_count = 0;

    memset(names_buf, 0, sizeof(names_buf));

    STATUS result = ExtractTransponderNames(
        NULL, names_buf, TEST_EP_SIZE, TEST_EP_CAPACITY, &out_count);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 24
 * @brief: ExtractTransponderNames() returns ERROR when entry_point_names
 *         buffer is NULL.
 * @details: Null-parameter guard — NULL names buffer must cause ERROR.
 * @param[in]    : entry_point_names = NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ExtractTransponderNames_NullNamesBuf_ReturnsError_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));
    USHORT out_count = 0;

    STATUS result = ExtractTransponderNames(
        &dummy_node, NULL, TEST_EP_SIZE, TEST_EP_CAPACITY, &out_count);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 25
 * @brief: ExtractTransponderNames() returns ERROR when entry_point_size
 *         is zero.
 * @details: A zero entry-point size is an invalid input; the guard must
 *           return ERROR immediately.
 * @param[in]    : entry_point_size = 0
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ExtractTransponderNames_ZeroEntryPointSize_ReturnsError_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));
    static UBYTE names_buf[TEST_EP_SIZE * TEST_EP_CAPACITY];
    USHORT out_count = 0;

    STATUS result = ExtractTransponderNames(
        &dummy_node, names_buf, 0U, TEST_EP_CAPACITY, &out_count);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 26
 * @brief: ExtractTransponderNames() returns ERROR when capacity is zero.
 * @details: A zero capacity is an invalid input; the guard must return
 *           ERROR immediately.
 * @param[in]    : capacity = 0
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ExtractTransponderNames_ZeroCapacity_ReturnsError_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));
    static UBYTE names_buf[TEST_EP_SIZE];
    USHORT out_count = 0;

    STATUS result = ExtractTransponderNames(
        &dummy_node, names_buf, TEST_EP_SIZE, 0U, &out_count);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 27
 * @brief: ExtractTransponderNames() returns ERROR when out_count pointer
 *         is NULL.
 * @details: A NULL out_count pointer is an invalid input; the guard must
 *           return ERROR immediately.
 * @param[in]    : out_count = NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ExtractTransponderNames_NullOutCount_ReturnsError_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));
    static UBYTE names_buf[TEST_EP_SIZE * TEST_EP_CAPACITY];

    STATUS result = ExtractTransponderNames(
        &dummy_node, names_buf, TEST_EP_SIZE, TEST_EP_CAPACITY, NULL);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 28
 * @brief: ExtractTransponderNames() returns ERROR when the child-nodes list
 *         is NULL (empty transponders node).
 * @details: When iengine_ixmlNode_getChildNodes returns NULL there are no
 *           transponders to iterate. count remains zero, so the function
 *           takes the else-branch and returns ERROR.
 * @param[in]    : all params valid, getChildNodes → NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ExtractTransponderNames_EmptyNodeList_ReturnsError_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));
    static UBYTE names_buf[TEST_EP_SIZE * TEST_EP_CAPACITY];
    USHORT out_count = 0U;

    memset(names_buf, 0, sizeof(names_buf));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getChildNodes(testing::_))
        .Times(1)
        .WillOnce(testing::Return(nullptr));

    STATUS result = ExtractTransponderNames(
        &dummy_node, names_buf, TEST_EP_SIZE, TEST_EP_CAPACITY, &out_count);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/* =========================================================================
 * ExtractTransponderDefaultIndex — PR-1702
 * ========================================================================= */

/**
 * @Test Case Number: 29
 * @brief: ExtractTransponderDefaultIndex() returns ERROR when
 *         transponders_node is NULL.
 * @details: Null-parameter guard — a NULL node pointer must cause
 *           immediate ERROR return.
 * @param[in]    : transponders_node = NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ExtractTransponderDefaultIndex_NullNode_ReturnsError_TestNegative)
{
    USHORT index = 0xFFU;
    STATUS result = ExtractTransponderDefaultIndex(NULL, &index);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 30
 * @brief: ExtractTransponderDefaultIndex() returns ERROR when default_index
 *         output pointer is NULL.
 * @details: Null-parameter guard — a NULL output pointer must cause
 *           immediate ERROR return.
 * @param[in]    : default_index = NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ExtractTransponderDefaultIndex_NullOutputPointer_ReturnsError_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));

    STATUS result = ExtractTransponderDefaultIndex(&dummy_node, NULL);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 31
 * @brief: ExtractTransponderDefaultIndex() returns ERROR when the node has
 *         no attributes (iengine_ixmlNode_getAttributes returns NULL).
 * @details: Without an attribute map no default_index can be read;
 *           the function returns ERROR.
 * @param[in]    : iengine_ixmlNode_getAttributes → NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ExtractTransponderDefaultIndex_NoAttributes_ReturnsError_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));
    USHORT index = 0xFFU;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getAttributes(testing::_))
        .Times(1)
        .WillOnce(testing::Return(nullptr));

    STATUS result = ExtractTransponderDefaultIndex(&dummy_node, &index);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 32
 * @brief: ExtractTransponderDefaultIndex() returns ERROR when the
 *         default_index attribute is absent from the attribute map.
 * @details: If the named item is not found the function returns ERROR
 *           after freeing the attribute map.
 * @param[in]    : iengine_ixmlNode_getAttributes → non-NULL,
 *                 iengine_ixmlNamedNodeMap_getNamedItem → NULL
 * @return       : ERROR
 */
TEST_F(ParsepaitTest,
    ExtractTransponderDefaultIndex_AttributeNotFound_ReturnsError_TestNegative)
{
    IXML_Node          dummy_node;
    IXML_NamedNodeMap  dummy_map;
    memset(&dummy_node, 0, sizeof(dummy_node));
    memset(&dummy_map,  0, sizeof(dummy_map));
    USHORT index = 0xFFU;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getAttributes(testing::_))
        .Times(1)
        .WillOnce(testing::Return(&dummy_map));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNamedNodeMap_getNamedItem(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(nullptr));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNamedNodeMap_free(testing::_))
        .Times(1);

    STATUS result = ExtractTransponderDefaultIndex(&dummy_node, &index);

    EXPECT_EQ(result, (STATUS)ERROR);
}

/**
 * @Test Case Number: 33
 * @brief: ExtractTransponderDefaultIndex() returns OK and sets the output
 *         to the parsed attribute value when the attribute exists.
 * @details: Happy path — getAttributes succeeds, getNamedItem returns a
 *           node, getNodeValue returns a numeric string, and the index is
 *           parsed via atoi.
 * @param[in]    : iengine_ixmlNode_getAttributes → valid map,
 *                 getNamedItem → valid node, getNodeValue → "2"
 * @return       : OK, *default_index = 2
 */
TEST_F(ParsepaitTest,
    ExtractTransponderDefaultIndex_AttributeFound_ReturnsOk_TestPositive)
{
    IXML_Node          dummy_node;
    IXML_NamedNodeMap  dummy_map;
    IXML_Node          attr_node;
    memset(&dummy_node, 0, sizeof(dummy_node));
    memset(&dummy_map,  0, sizeof(dummy_map));
    memset(&attr_node,  0, sizeof(attr_node));
    USHORT index = 0xFFU;

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getAttributes(testing::_))
        .Times(1)
        .WillOnce(testing::Return(&dummy_map));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNamedNodeMap_getNamedItem(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(&attr_node));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getNodeValue(testing::_))
        .Times(1)
        .WillOnce(testing::Return("2"));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNamedNodeMap_free(testing::_))
        .Times(1);

    STATUS result = ExtractTransponderDefaultIndex(&dummy_node, &index);

    EXPECT_EQ(result, (STATUS)OK);
    EXPECT_EQ(index, (USHORT)2);
}

/* =========================================================================
 * ExtractTransponderTuningData — PR-1718
 * ========================================================================= */

/**
 * @Test Case Number: 34
 * @brief: ExtractTransponderTuningData() returns error status when
 *         transponders_node is NULL.
 * @details: Null-parameter guard — NULL node must return
 *           PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER immediately.
 * @param[in]    : transponders_node = NULL
 * @return       : PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER
 */
TEST_F(ParsepaitTest,
    ExtractTransponderTuningData_NullTranspondersNode_ReturnsError_TestNegative)
{
    static SATELLITE_DELIVERY ep[TEST_EP_CAPACITY];
    memset(ep, 0, sizeof(ep));

    PAIT_TRNSPONDER_PARSE_STATUS result =
        ExtractTransponderTuningData(NULL, ep, TEST_EP_CAPACITY);

    EXPECT_EQ(result, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/**
 * @Test Case Number: 35
 * @brief: ExtractTransponderTuningData() returns error status when
 *         default_entry_point is NULL.
 * @details: Null-parameter guard — NULL entry point buffer must return
 *           PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER immediately.
 * @param[in]    : default_entry_point = NULL
 * @return       : PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER
 */
TEST_F(ParsepaitTest,
    ExtractTransponderTuningData_NullEntryPoint_ReturnsError_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));

    PAIT_TRNSPONDER_PARSE_STATUS result =
        ExtractTransponderTuningData(&dummy_node, NULL, TEST_EP_CAPACITY);

    EXPECT_EQ(result, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/**
 * @Test Case Number: 36
 * @brief: ExtractTransponderTuningData() returns error status when
 *         capacity is zero.
 * @details: Null-parameter guard — zero capacity is an invalid input and
 *           must return PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER.
 * @param[in]    : capacity = 0
 * @return       : PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER
 */
TEST_F(ParsepaitTest,
    ExtractTransponderTuningData_ZeroCapacity_ReturnsError_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));
    static SATELLITE_DELIVERY ep[1];
    memset(ep, 0, sizeof(ep));

    PAIT_TRNSPONDER_PARSE_STATUS result =
        ExtractTransponderTuningData(&dummy_node, ep, 0U);

    EXPECT_EQ(result, PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER);
}

/**
 * @Test Case Number: 37
 * @brief: ExtractTransponderTuningData() returns EP count mismatch status
 *         when child-nodes list is NULL (no transponders found).
 * @details: With no children in the transponders node, count stays 0 which
 *           does not equal capacity; the function returns
 *           PAIT_TRNSPONDER_PARSE_STATUS_EP_COUNT_MISMATCH.
 * @param[in]    : all params valid, getChildNodes → NULL
 * @return       : PAIT_TRNSPONDER_PARSE_STATUS_EP_COUNT_MISMATCH
 */
TEST_F(ParsepaitTest,
    ExtractTransponderTuningData_EmptyNodeList_ReturnsCountMismatch_TestNegative)
{
    IXML_Node dummy_node;
    memset(&dummy_node, 0, sizeof(dummy_node));
    static SATELLITE_DELIVERY ep[TEST_EP_CAPACITY];
    memset(ep, 0, sizeof(ep));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getChildNodes(testing::_))
        .Times(1)
        .WillOnce(testing::Return(nullptr));

    PAIT_TRNSPONDER_PARSE_STATUS result =
        ExtractTransponderTuningData(&dummy_node, ep, TEST_EP_CAPACITY);

    EXPECT_EQ(result, PAIT_TRNSPONDER_PARSE_STATUS_EP_COUNT_MISMATCH);
}

/* =========================================================================
 * ExtractTransponderNames — Positive test (PR-1702)
 * ========================================================================= */

/**
 * @Test Case Number: 38
 * @brief: ExtractTransponderNames() returns OK and stores the transponder
 *         name when a single well-formed transponder node is parsed.
 * @details: Happy path — the transponders node has one child transponder
 *           node whose property children provide all seven required
 *           tuning-data properties (frequency, symbolrate, modulation,
 *           fecinner, orbitalposition, westeastflag, polarisation) plus the
 *           mandatory transpondername property.  The function must:
 *             - iterate gp_list (one entry)
 *             - confirm NM attribute == "transponder"
 *             - iterate prop_list (eight entries)
 *             - clear all remaining bits and set name_found = TRUE
 *             - copy transpondername into entry_point_names[0]
 *             - set *out_count = 1 and return OK
 * @param[in]    : transponders_node = valid, one transponder, eight props
 * @return       : OK, *out_count = 1
 **/
TEST_F(ParsepaitTest,
    ExtractTransponderNames_SingleTransponderAllProps_ReturnsOk_TestPositive)
{
    /* ---------------------------------------------------------------
     * Dummy XML-tree objects (no real IXML memory, just addresses)
     * --------------------------------------------------------------- */
    IXML_Node         transponders_node;
    IXML_NodeList     gp_list;          /* children of transponders_node */
    IXML_Node         gp_node;          /* one transponder child */
    IXML_NamedNodeMap gp_map;           /* attributes of gp_node */
    IXML_Node         gp_nm_item;       /* gp_map["NM"] attribute node */

    IXML_NodeList     prop_list;        /* children of gp_node */

    /* Eight property nodes + their attribute maps + NM/VL attribute nodes */
    static const int NUM_PROPS = 8;
    IXML_Node         prop_nodes[NUM_PROPS];
    IXML_NamedNodeMap prop_maps[NUM_PROPS];
    IXML_Node         nm_nodes[NUM_PROPS];
    IXML_Node         vl_nodes[NUM_PROPS];

    /* Property names and dummy values (order matches prop_table) */
    static const char *prop_names[NUM_PROPS] = {
        "frequency", "symbolrate", "modulation", "fecinner",
        "orbitalposition", "westeastflag", "polarisation",
        "transpondername"
    };
    static const char *prop_values[NUM_PROPS] = {
        "12345678", "27500", "8", "2", "192", "1", "0", "MYSAT1"
    };

    /* Output buffer */
    static UBYTE names_buf[TEST_EP_SIZE * TEST_EP_CAPACITY];
    USHORT out_count = 0U;

    /* Initialise all dummy structs */
    memset(&transponders_node, 0, sizeof(transponders_node));
    memset(&gp_list,           0, sizeof(gp_list));
    memset(&gp_node,           0, sizeof(gp_node));
    memset(&gp_map,            0, sizeof(gp_map));
    memset(&gp_nm_item,        0, sizeof(gp_nm_item));
    memset(&prop_list,         0, sizeof(prop_list));
    memset(prop_nodes,         0, sizeof(prop_nodes));
    memset(prop_maps,          0, sizeof(prop_maps));
    memset(nm_nodes,           0, sizeof(nm_nodes));
    memset(vl_nodes,           0, sizeof(vl_nodes));
    memset(names_buf,          0, sizeof(names_buf));

    /* nodeItem must be non-NULL so that the nodelist-is-not-empty guard
     * is satisfied; the value just needs to be a non-NULL pointer. */
    gp_list.nodeItem   = &gp_node;
    prop_list.nodeItem = &prop_nodes[0];

    /* --- top-level child-node list of transponders_node --- */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getChildNodes(&transponders_node))
        .Times(1)
        .WillOnce(testing::Return(&gp_list));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNodeList_length(&gp_list))
        .Times(1)
        .WillOnce(testing::Return(1UL));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNodeList_item(&gp_list, 0UL))
        .Times(1)
        .WillOnce(testing::Return(&gp_node));

    /* --- attributes of gp_node (NM == "transponder") --- */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getAttributes(&gp_node))
        .Times(1)
        .WillOnce(testing::Return(&gp_map));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNamedNodeMap_getNamedItem(&gp_map, testing::StrEq("NM")))
        .Times(1)
        .WillOnce(testing::Return(&gp_nm_item));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getNodeValue(&gp_nm_item))
        .Times(1)
        .WillOnce(testing::Return("transponder"));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNamedNodeMap_free(&gp_map))
        .Times(1);

    /* --- property children of gp_node --- */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getChildNodes(&gp_node))
        .Times(1)
        .WillOnce(testing::Return(&prop_list));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNodeList_length(&prop_list))
        .Times(1)
        .WillOnce(testing::Return((ULONG)NUM_PROPS));

    for (int i = 0; i < NUM_PROPS; ++i)
    {
        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNodeList_item(&prop_list, (ULONG)i))
            .Times(1)
            .WillOnce(testing::Return(&prop_nodes[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getAttributes(&prop_nodes[i]))
            .Times(1)
            .WillOnce(testing::Return(&prop_maps[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNamedNodeMap_getNamedItem(
                &prop_maps[i], testing::StrEq("NM")))
            .Times(1)
            .WillOnce(testing::Return(&nm_nodes[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getNodeValue(&nm_nodes[i]))
            .Times(1)
            .WillOnce(testing::Return(prop_names[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNamedNodeMap_getNamedItem(
                &prop_maps[i], testing::StrEq("VL")))
            .Times(1)
            .WillOnce(testing::Return(&vl_nodes[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getNodeValue(&vl_nodes[i]))
            .Times(1)
            .WillOnce(testing::Return(prop_values[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNamedNodeMap_free(&prop_maps[i]))
            .Times(1);
    }

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNodeList_free(&prop_list))
        .Times(1);

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNodeList_free(&gp_list))
        .Times(1);

    /* --- Act --- */
    STATUS result = ExtractTransponderNames(
        &transponders_node,
        names_buf,
        TEST_EP_SIZE,
        TEST_EP_CAPACITY,
        &out_count);

    /* --- Assert --- */
    EXPECT_EQ(result, (STATUS)OK);
    EXPECT_EQ(out_count, (USHORT)1U);
    EXPECT_STREQ(reinterpret_cast<const char *>(names_buf), "MYSAT1");
}

/* =========================================================================
 * ExtractTransponderTuningData — Positive test (PR-1718)
 * ========================================================================= */

/**
 * @Test Case Number: 39
 * @brief: ExtractTransponderTuningData() returns SUCCESS and populates the
 *         SATELLITE_DELIVERY struct when a single well-formed transponder
 *         node is parsed and capacity is 1.
 * @details: Happy path — the transponders node has one child whose property
 *           children provide all seven required tuning-data fields plus the
 *           mandatory transpondername.  The function must:
 *             - iterate gp_list (one entry, capacity = 1)
 *             - confirm NM == "transponder"
 *             - iterate all eight property children
 *             - populate ep[0] with the parsed values
 *             - return PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS
 * @param[in]    : transponders_node = valid, one transponder, eight props,
 *                 capacity = 1
 * @return       : PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS
 **/
TEST_F(ParsepaitTest,
    ExtractTransponderTuningData_SingleTransponderAllFields_ReturnsSuccess_TestPositive)
{
    /* ---------------------------------------------------------------
     * Dummy XML-tree objects
     * --------------------------------------------------------------- */
    IXML_Node         transponders_node;
    IXML_NodeList     gp_list;
    IXML_Node         gp_node;
    IXML_NamedNodeMap gp_map;
    IXML_Node         gp_nm_item;

    IXML_NodeList     prop_list;

    static const int NUM_PROPS = 8;
    IXML_Node         prop_nodes[NUM_PROPS];
    IXML_NamedNodeMap prop_maps[NUM_PROPS];
    IXML_Node         nm_nodes[NUM_PROPS];
    IXML_Node         vl_nodes[NUM_PROPS];

    static const char *prop_names[NUM_PROPS] = {
        "frequency", "symbolrate", "modulation", "fecinner",
        "orbitalposition", "westeastflag", "polarisation",
        "transpondername"
    };
    static const char *prop_values[NUM_PROPS] = {
        "12345678", "27500", "8", "2", "192", "1", "0", "MYSAT1"
    };

    static SATELLITE_DELIVERY ep[1];
    memset(ep, 0, sizeof(ep));

    memset(&transponders_node, 0, sizeof(transponders_node));
    memset(&gp_list,           0, sizeof(gp_list));
    memset(&gp_node,           0, sizeof(gp_node));
    memset(&gp_map,            0, sizeof(gp_map));
    memset(&gp_nm_item,        0, sizeof(gp_nm_item));
    memset(&prop_list,         0, sizeof(prop_list));
    memset(prop_nodes,         0, sizeof(prop_nodes));
    memset(prop_maps,          0, sizeof(prop_maps));
    memset(nm_nodes,           0, sizeof(nm_nodes));
    memset(vl_nodes,           0, sizeof(vl_nodes));

    gp_list.nodeItem   = &gp_node;
    prop_list.nodeItem = &prop_nodes[0];

    /* --- top-level list --- */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getChildNodes(&transponders_node))
        .Times(1)
        .WillOnce(testing::Return(&gp_list));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNodeList_length(&gp_list))
        .Times(1)
        .WillOnce(testing::Return(1UL));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNodeList_item(&gp_list, 0UL))
        .Times(1)
        .WillOnce(testing::Return(&gp_node));

    /* --- transponder type attribute --- */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getAttributes(&gp_node))
        .Times(1)
        .WillOnce(testing::Return(&gp_map));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNamedNodeMap_getNamedItem(&gp_map, testing::StrEq("NM")))
        .Times(1)
        .WillOnce(testing::Return(&gp_nm_item));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getNodeValue(&gp_nm_item))
        .Times(1)
        .WillOnce(testing::Return("transponder"));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNamedNodeMap_free(&gp_map))
        .Times(1);

    /* --- property children --- */
    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNode_getChildNodes(&gp_node))
        .Times(1)
        .WillOnce(testing::Return(&prop_list));

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNodeList_length(&prop_list))
        .Times(1)
        .WillOnce(testing::Return((ULONG)NUM_PROPS));

    for (int i = 0; i < NUM_PROPS; ++i)
    {
        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNodeList_item(&prop_list, (ULONG)i))
            .Times(1)
            .WillOnce(testing::Return(&prop_nodes[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getAttributes(&prop_nodes[i]))
            .Times(1)
            .WillOnce(testing::Return(&prop_maps[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNamedNodeMap_getNamedItem(
                &prop_maps[i], testing::StrEq("NM")))
            .Times(1)
            .WillOnce(testing::Return(&nm_nodes[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getNodeValue(&nm_nodes[i]))
            .Times(1)
            .WillOnce(testing::Return(prop_names[i]));

        /* VL is always read in ExtractTransponderTuningData when NM is
         * recognised (regardless of whether it is TRANSPONDERNAME or a
         * numeric field). */
        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNamedNodeMap_getNamedItem(
                &prop_maps[i], testing::StrEq("VL")))
            .Times(1)
            .WillOnce(testing::Return(&vl_nodes[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNode_getNodeValue(&vl_nodes[i]))
            .Times(1)
            .WillOnce(testing::Return(prop_values[i]));

        EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
            iengine_ixmlNamedNodeMap_free(&prop_maps[i]))
            .Times(1);
    }

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNodeList_free(&prop_list))
        .Times(1);

    EXPECT_CALL(GetInstance<MHC_ACM_parsepaitMock>(),
        iengine_ixmlNodeList_free(&gp_list))
        .Times(1);

    /* --- Act --- */
    PAIT_TRNSPONDER_PARSE_STATUS result =
        ExtractTransponderTuningData(&transponders_node, ep, 1U);

    /* --- Assert --- */
    EXPECT_EQ(result, PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS);
    EXPECT_EQ(ep[0].frequency,         12345678UL);
    EXPECT_EQ(ep[0].symbol_rate,       27500UL);
    EXPECT_EQ(ep[0].modulation,        (UBYTE)8U);
    EXPECT_EQ(ep[0].FEC_inner,         (UBYTE)2U);
    EXPECT_EQ(ep[0].orbital_position,  (USHORT)192U);
    EXPECT_EQ(ep[0].west_east_flag,    (UBYTE)1U);
    EXPECT_EQ(ep[0].polarisation,      (UBYTE)0U);
}
