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
 *   - ReadStoredPaitXmlData
 *   - ProcessApplicationList
 *   - ProcessApplicationDesc
 *   - ExtractTransponderTuningData
 *   - ExtractTransponderDefaultIndex
 *   - ExtractTransponderNames
 *   - ProcessXMLData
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
#include <cstring>
#include <unordered_map>

using namespace testing;

static void ConfigureXmlNodeMocks(
    iEngineCommonMock &mock,
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributes,
    std::unordered_map<IXML_Node *, IXML_NodeList *> child_lists)
{
    ON_CALL(mock, iengine_ixmlNode_getNodeName(_))
        .WillByDefault([](IXML_Node *node) {
            return node == nullptr ? nullptr : node->nodeName;
        });
    ON_CALL(mock, iengine_ixmlNode_getNodeValue(_))
        .WillByDefault([](IXML_Node *node) {
            return node == nullptr ? nullptr : node->nodeValue;
        });
    ON_CALL(mock, iengine_ixmlNode_getAttributes(_))
        .WillByDefault([attributes](IXML_Node *node) {
            const auto iter = attributes.find(node);
            return iter == attributes.end() ? nullptr : iter->second;
        });
    ON_CALL(mock, iengine_ixmlNamedNodeMap_getNamedItem(_, _))
        .WillByDefault([](IXML_NamedNodeMap *map, const char *name) {
            for (; map != nullptr; map = map->next)
            {
                IXML_Node *item = map->nodeItem;
                if ((item != nullptr) && (item->nodeName != nullptr) &&
                    (name != nullptr) &&
                    (std::strcmp(item->nodeName, name) == 0))
                {
                    return item;
                }
            }
            return static_cast<IXML_Node *>(nullptr);
        });
    ON_CALL(mock, iengine_ixmlNode_getFirstChild(_))
        .WillByDefault([](IXML_Node *node) {
            return node == nullptr ? nullptr : node->firstChild;
        });
    ON_CALL(mock, iengine_ixmlNode_getNextSibling(_))
        .WillByDefault([](IXML_Node *node) {
            return node == nullptr ? nullptr : node->nextSibling;
        });
    ON_CALL(mock, iengine_ixmlNode_getParentNode(_))
        .WillByDefault([](IXML_Node *node) {
            return node == nullptr ? nullptr : node->parentNode;
        });
    ON_CALL(mock, iengine_ixmlNode_getChildNodes(_))
        .WillByDefault([child_lists](IXML_Node *node) {
            const auto iter = child_lists.find(node);
            return iter == child_lists.end() ? nullptr : iter->second;
        });
    ON_CALL(mock, iengine_ixmlNodeList_length(_))
        .WillByDefault([](IXML_NodeList *list) {
            unsigned long length = 0;
            for (; list != nullptr; list = list->next)
            {
                ++length;
            }
            return length;
        });
    ON_CALL(mock, iengine_ixmlNodeList_item(_, _))
        .WillByDefault([](IXML_NodeList *list, unsigned long index) {
            while ((list != nullptr) && (index > 0))
            {
                list = list->next;
                --index;
            }
            return list == nullptr ? nullptr : list->nodeItem;
        });
    ON_CALL(mock, iengine_ixmlNamedNodeMap_free(_))
        .WillByDefault([](IXML_NamedNodeMap *) {});
    ON_CALL(mock, iengine_ixmlNodeList_free(_))
        .WillByDefault([](IXML_NodeList *) {});
}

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

/*
 * ReadStoredPaitXmlData tests
 */

/* Test case 6 */
TEST_F(MHC_ACMComponentTest, ReadStoredPaitXmlData_NullXmlDataTestNegative)
{
    ULONG xmlLength = 123;

    EXPECT_CALL(GetCoreMock(), APIMalloc(_)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_GetFileInfo(_, _, _)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_Read(_, _, _, _)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_Close(_)).Times(0);

    STATUS ret = ReadStoredPaitXmlData(NULL, &xmlLength);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(xmlLength, (ULONG)123);
}

/* Test case 7 */
TEST_F(MHC_ACMComponentTest, ReadStoredPaitXmlData_NullXmlLengthTestNegative)
{
    UBYTE existingData[] = "unchanged";
    UBYTE *xmlData = existingData;

    EXPECT_CALL(GetCoreMock(), APIMalloc(_)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_GetFileInfo(_, _, _)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_Read(_, _, _, _)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_Close(_)).Times(0);

    STATUS ret = ReadStoredPaitXmlData(&xmlData, NULL);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(xmlData, existingData);
}

/* Test case 8 */
TEST_F(MHC_ACMComponentTest, ReadStoredPaitXmlData_OpenFailTestNegative)
{
    UBYTE existingData[] = "unchanged";
    UBYTE *xmlData = existingData;
    ULONG xmlLength = 123;

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(Return(FFS_ERR_FILE_NOT_FOUND));
    EXPECT_CALL(GetCoreMock(), APIFFS_GetFileInfo(_, _, _)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIMalloc(_)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_Close(_)).Times(0);

    STATUS ret = ReadStoredPaitXmlData(&xmlData, &xmlLength);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(xmlData, nullptr);
    EXPECT_EQ(xmlLength, (ULONG)0);
}

/* Test case 9 */
TEST_F(MHC_ACMComponentTest, ReadStoredPaitXmlData_FileInfoFailTestNegative)
{
    UBYTE *xmlData = NULL;
    ULONG xmlLength = 123;
    const ULONG kFileId = 42;

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<4>(kFileId), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIFFS_GetFileInfo(_, _, _))
        .Times(1)
        .WillOnce(Return(FFS_ERR_FLASH_FAILED));
    EXPECT_CALL(GetCoreMock(), APIFFS_Close(kFileId))
        .Times(1)
        .WillOnce(Return(FFS_ERR_OK));
    EXPECT_CALL(GetCoreMock(), APIMalloc(_)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_Read(_, _, _, _)).Times(0);

    STATUS ret = ReadStoredPaitXmlData(&xmlData, &xmlLength);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(xmlData, nullptr);
    EXPECT_EQ(xmlLength, (ULONG)0);
}

/* Test case 10 */
TEST_F(MHC_ACMComponentTest, ReadStoredPaitXmlData_EmptyFileTestNegative)
{
    UBYTE *xmlData = NULL;
    ULONG xmlLength = 123;
    const ULONG kFileId = 43;

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<4>(kFileId), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIFFS_GetFileInfo(_, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(0), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIFFS_Close(kFileId))
        .Times(1)
        .WillOnce(Return(FFS_ERR_OK));
    EXPECT_CALL(GetCoreMock(), APIMalloc(_)).Times(0);
    EXPECT_CALL(GetCoreMock(), APIFFS_Read(_, _, _, _)).Times(0);

    STATUS ret = ReadStoredPaitXmlData(&xmlData, &xmlLength);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(xmlData, nullptr);
    EXPECT_EQ(xmlLength, (ULONG)0);
}

/* Test case 11 */
TEST_F(MHC_ACMComponentTest, ReadStoredPaitXmlData_AllocFailTestNegative)
{
    UBYTE *xmlData = NULL;
    ULONG xmlLength = 123;
    const ULONG kFileId = 44;
    const ULONG kFileSize = 10;

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<4>(kFileId), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIFFS_GetFileInfo(_, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(kFileSize), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIMalloc(kFileSize + 2))
        .Times(1)
        .WillOnce(Return(nullptr));
    EXPECT_CALL(GetCoreMock(), APIFFS_Close(kFileId))
        .Times(1)
        .WillOnce(Return(FFS_ERR_OK));
    EXPECT_CALL(GetCoreMock(), APIFFS_Read(_, _, _, _)).Times(0);

    STATUS ret = ReadStoredPaitXmlData(&xmlData, &xmlLength);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(xmlData, nullptr);
    EXPECT_EQ(xmlLength, (ULONG)0);
}

/* Test case 12 */
TEST_F(MHC_ACMComponentTest, ReadStoredPaitXmlData_ReadFailTestNegative)
{
    UBYTE *xmlData = NULL;
    ULONG xmlLength = 123;
    const ULONG kFileId = 45;
    const ULONG kFileSize = 10;
    static UBYTE dataBuffer[kFileSize + 2];

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<4>(kFileId), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIFFS_GetFileInfo(_, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(kFileSize), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIMalloc(kFileSize + 2))
        .Times(1)
        .WillOnce(Return(dataBuffer));
    EXPECT_CALL(GetCoreMock(), APIFFS_Read(kFileId, 0, _, _))
        .Times(1)
        .WillOnce(Return(FFS_ERR_FLASH_FAILED));
    EXPECT_CALL(GetCoreMock(), APIFFS_Close(kFileId))
        .Times(1)
        .WillOnce(Return(FFS_ERR_OK));
    EXPECT_CALL(GetCoreMock(), APIFree(dataBuffer)).Times(1);

    STATUS ret = ReadStoredPaitXmlData(&xmlData, &xmlLength);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(xmlData, nullptr);
    EXPECT_EQ(xmlLength, (ULONG)0);
}

/* Test case 13 */
TEST_F(MHC_ACMComponentTest, ReadStoredPaitXmlData_ShortReadTestNegative)
{
    UBYTE *xmlData = NULL;
    ULONG xmlLength = 123;
    const ULONG kFileId = 46;
    const ULONG kFileSize = 10;
    static UBYTE dataBuffer[kFileSize + 2];

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<4>(kFileId), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIFFS_GetFileInfo(_, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(kFileSize), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIMalloc(kFileSize + 2))
        .Times(1)
        .WillOnce(Return(dataBuffer));
    EXPECT_CALL(GetCoreMock(), APIFFS_Read(kFileId, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<3>(kFileSize - 1),
            Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIFFS_Close(kFileId))
        .Times(1)
        .WillOnce(Return(FFS_ERR_OK));
    EXPECT_CALL(GetCoreMock(), APIFree(dataBuffer)).Times(1);

    STATUS ret = ReadStoredPaitXmlData(&xmlData, &xmlLength);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(xmlData, nullptr);
    EXPECT_EQ(xmlLength, (ULONG)0);
}

/* Test case 14 */
TEST_F(MHC_ACMComponentTest, ReadStoredPaitXmlData_SuccessTestPositive)
{
    UBYTE *xmlData = NULL;
    ULONG xmlLength = 123;
    const ULONG kFileId = 47;
    const UBYTE kXmlData[] = "<PAIT/>";
    const ULONG kFileSize = sizeof(kXmlData) - 1;
    static UBYTE dataBuffer[sizeof(kXmlData) + 1];

    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<4>(kFileId), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIFFS_GetFileInfo(_, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(kFileSize), Return(FFS_ERR_OK)));
    EXPECT_CALL(GetCoreMock(), APIMalloc(kFileSize + 2))
        .Times(1)
        .WillOnce(Return(dataBuffer));
    EXPECT_CALL(GetCoreMock(), APIFFS_Read(kFileId, 0, _, _))
        .Times(1)
        .WillOnce(Invoke([&](const ULONG, const ULONG, UBYTE *buffer,
            ULONG *length) {
            std::memcpy(buffer, kXmlData, kFileSize);
            *length = kFileSize;
            return FFS_ERR_OK;
        }));
    EXPECT_CALL(GetCoreMock(), APIFFS_Close(kFileId))
        .Times(1)
        .WillOnce(Return(FFS_ERR_OK));
    EXPECT_CALL(GetCoreMock(), APIFree(_)).Times(0);

    STATUS ret = ReadStoredPaitXmlData(&xmlData, &xmlLength);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(xmlData, dataBuffer);
    EXPECT_EQ(xmlLength, kFileSize);
    EXPECT_EQ(std::memcmp(xmlData, kXmlData, kFileSize), 0);
    EXPECT_EQ(xmlData[kFileSize], (UBYTE)0);
    EXPECT_EQ(xmlData[kFileSize + 1], (UBYTE)0);
}

/*
 * Test case 15: A zero-application document succeeds and returns an empty list.
 */
TEST_F(MHC_ACMComponentTest,
    ProcessApplicationList_EmptyApplicationsTestPositive)
{
    IXML_Node applications = {};
    applications.nodeName = const_cast<char *>("applications");
    IXML_Node countAttribute = {};
    countAttribute.nodeName = const_cast<char *>("count");
    countAttribute.nodeValue = const_cast<char *>("0");
    IXML_NamedNodeMap attributes = {&countAttribute, nullptr};
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributeMap = {
        {&applications, &attributes}
    };
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists;
    ConfigureXmlNodeMocks(GetInstance<iEngineCommonMock>(), attributeMap,
        childLists);
    AppInfoList listBuffer = {};
    AppInfoList *appList = NULL;
    DCSS_REPROGRAMMING_CONFIGURATION configuration = {};

    EXPECT_CALL(GetCoreMock(), APIMalloc(sizeof(AppInfoList)))
        .Times(1)
        .WillOnce(Return(&listBuffer));
    EXPECT_CALL(GetInstance<MHC_ACMMultiMock>(),
        CLIENT_GetDcssReprogrammingConfiguration(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(configuration), Return(OK)));
    EXPECT_CALL(GetCoreMock(), CLIENT_GetTPListAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetCoreMock(), APIFree(&listBuffer)).Times(1);

    STATUS ret = ProcessApplicationList(&applications, &appList);

    EXPECT_EQ(ret, OK);
    ASSERT_EQ(appList, &listBuffer);
    EXPECT_EQ(appList->listSize, (ULONG)0);
    EXPECT_EQ(AppInfoList_Destroy(&appList), LIST_OK);
    EXPECT_EQ(appList, nullptr);
}

/*
 * Test case 16: List allocation failure returns ERROR and clears the output.
 */
TEST_F(MHC_ACMComponentTest,
    ProcessApplicationList_ListAllocationFailTestNegative)
{
    IXML_Node applications = {};
    AppInfoList *appList = reinterpret_cast<AppInfoList *>(1);

    EXPECT_CALL(GetCoreMock(), APIMalloc(sizeof(AppInfoList)))
        .Times(1)
        .WillOnce(Return(nullptr));

    STATUS ret = ProcessApplicationList(&applications, &appList);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(appList, nullptr);
}

/*
 * Test case 17: Valid application attributes are parsed and strings cloned.
 */
TEST_F(MHC_ACMComponentTest,
    ProcessApplicationDesc_ValidAttributesTestPositive)
{
    IXML_Node application = {};
    IXML_Node attributeNodes[5] = {};
    IXML_NamedNodeMap attributeMaps[5] = {};
    const char *names[] = {"type", "org_id", "app_id", "version", "genre"};
    const char *values[] = {"2", "305419896", "42", "1.2", "news"};
    for (size_t i = 0; i < 5; ++i)
    {
        attributeNodes[i].nodeName = const_cast<char *>(names[i]);
        attributeNodes[i].nodeValue = const_cast<char *>(values[i]);
        attributeMaps[i].nodeItem = &attributeNodes[i];
        attributeMaps[i].next = (i < 4) ? &attributeMaps[i + 1] : nullptr;
    }
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributeMap = {
        {&application, &attributeMaps[0]}
    };
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists;
    ConfigureXmlNodeMocks(GetInstance<iEngineCommonMock>(), attributeMap,
        childLists);
    ApplicationDescriptor descriptor = {};
    static char versionBuffer[4];
    static char genreBuffer[5];

    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(2)
        .WillOnce(Return(versionBuffer))
        .WillOnce(Return(genreBuffer));
    EXPECT_CALL(GetCoreMock(), APIFree(_)).Times(2);

    STATUS ret = ProcessApplicationDesc(&application, &descriptor);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(descriptor.type, (AppType)2);
    EXPECT_EQ(descriptor.providerID, (ULONG)305419896);
    EXPECT_EQ(descriptor.appID, (ULONG)42);
    ASSERT_NE(descriptor.version, nullptr);
    EXPECT_STREQ((const char *)descriptor.version, "1.2");
    ASSERT_NE(descriptor.genre, nullptr);
    EXPECT_STREQ((const char *)descriptor.genre, "news");
    APIFree(descriptor.version);
    APIFree(descriptor.genre);
}

/*
 * Test case 18: Missing optional application attributes leave fields empty.
 */
TEST_F(MHC_ACMComponentTest,
    ProcessApplicationDesc_MissingAttributesTestNegative)
{
    IXML_Node application = {};
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributeMap;
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists;
    ConfigureXmlNodeMocks(GetInstance<iEngineCommonMock>(), attributeMap,
        childLists);
    ApplicationDescriptor descriptor = {};

    EXPECT_CALL(GetCoreMock(), APIMalloc(_)).Times(0);

    STATUS ret = ProcessApplicationDesc(&application, &descriptor);

    /* This parser has no failure return path; absent attributes are treated
     * as empty values and do not allocate version or genre strings. */
    EXPECT_EQ(ret, OK);
    EXPECT_EQ(descriptor.type, (AppType)0);
    EXPECT_EQ(descriptor.providerID, (ULONG)0);
    EXPECT_EQ(descriptor.appID, (ULONG)0);
    EXPECT_EQ(descriptor.version, nullptr);
    EXPECT_EQ(descriptor.genre, nullptr);
}

/*
 * Test case 19: Four complete transponders produce independent tuning data.
 */
TEST_F(MHC_ACMComponentTest,
    ExtractTransponderTuningData_CompleteEntryTestPositive)
{
    constexpr size_t transponderCount = 4;
    constexpr size_t propertyCount = 8;
    const char *propertyNames[propertyCount] = {
        "frequency", "symbolrate", "modulation", "fecinner",
        "orbitalposition", "westeastflag", "polarisation", "transpondername"
    };
    const char *propertyValues[transponderCount][propertyCount] = {
        {"0x01147400", "0x0001D4C0", "0x03", "3", "0x0013", "1", "2",
            "LivingRoom"},
        {"0x01234500", "0x00020000", "0x01", "5", "0x0028", "0", "1",
            "EastSat"},
        {"0x01345600", "0x00030000", "0x02", "7", "0x0039", "1", "0",
            "WestSat"},
        {"0x01456700", "0x00040000", "0x04", "2", "0x004A", "0", "3",
            "NorthSat"}
    };
    IXML_Node transponders = {};
    IXML_Node transponder[transponderCount] = {};
    IXML_Node transponderName[transponderCount] = {};
    IXML_Node propertyNodes[transponderCount][propertyCount] = {};
    IXML_Node propertyAttributes[transponderCount][2 * propertyCount] = {};
    IXML_NamedNodeMap attributeMaps[transponderCount][1 + 2 * propertyCount] = {};
    IXML_NodeList gpList[transponderCount] = {};
    IXML_NodeList propertyList[transponderCount][propertyCount] = {};
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributeMap;
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists = {
        {&transponders, &gpList[0]}
    };
    transponders.firstChild = &transponder[0];
    for (size_t gp = 0; gp < transponderCount; ++gp)
    {
        transponder[gp].nodeName = const_cast<char *>("GP");
        transponder[gp].firstChild = &propertyNodes[gp][0];
        transponder[gp].nextSibling = (gp + 1 < transponderCount) ?
            &transponder[gp + 1] : nullptr;
        transponderName[gp].nodeName = const_cast<char *>("NM");
        transponderName[gp].nodeValue = const_cast<char *>("transponder");
        attributeMaps[gp][0] = {&transponderName[gp], nullptr};
        attributeMap[&transponder[gp]] = &attributeMaps[gp][0];
        childLists[&transponder[gp]] = &propertyList[gp][0];
        gpList[gp] = {
            &transponder[gp],
            (gp + 1 < transponderCount) ? &gpList[gp + 1] : nullptr
        };
        for (size_t i = 0; i < propertyCount; ++i)
        {
            propertyNodes[gp][i].nodeName = const_cast<char *>("property");
            propertyNodes[gp][i].nextSibling = (i + 1 < propertyCount) ?
                &propertyNodes[gp][i + 1] : nullptr;
            propertyAttributes[gp][i * 2].nodeName = const_cast<char *>("NM");
            propertyAttributes[gp][i * 2].nodeValue =
                const_cast<char *>(propertyNames[i]);
            propertyAttributes[gp][i * 2 + 1].nodeName = const_cast<char *>("VL");
            propertyAttributes[gp][i * 2 + 1].nodeValue =
                const_cast<char *>(propertyValues[gp][i]);
            attributeMaps[gp][i * 2 + 1] = {
                &propertyAttributes[gp][i * 2], &attributeMaps[gp][i * 2 + 2]
            };
            attributeMaps[gp][i * 2 + 2] = {
                &propertyAttributes[gp][i * 2 + 1], nullptr
            };
            attributeMap[&propertyNodes[gp][i]] = &attributeMaps[gp][i * 2 + 1];
            propertyList[gp][i] = {
                &propertyNodes[gp][i],
                (i + 1 < propertyCount) ? &propertyList[gp][i + 1] : nullptr
            };
        }
    }
    ConfigureXmlNodeMocks(GetInstance<iEngineCommonMock>(), attributeMap,
        childLists);
    SATELLITE_DELIVERY tuning[transponderCount] = {};

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        ExtractTransponderTuningData(&transponders, tuning, transponderCount);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS);
    EXPECT_EQ(tuning[0].frequency, (uint32_t)0x01147400);
    EXPECT_EQ(tuning[0].symbol_rate, (uint32_t)0x0001D4C0);
    EXPECT_EQ(tuning[0].modulation, (UBYTE)3);
    EXPECT_EQ(tuning[0].FEC_inner, (UBYTE)3);
    EXPECT_EQ(tuning[0].orbital_position, (USHORT)0x0013);
    EXPECT_EQ(tuning[0].west_east_flag, (UBYTE)1);
    EXPECT_EQ(tuning[0].polarisation, (UBYTE)2);

    EXPECT_EQ(tuning[1].frequency, (uint32_t)0x01234500);
    EXPECT_EQ(tuning[1].symbol_rate, (uint32_t)0x00020000);
    EXPECT_EQ(tuning[1].modulation, (UBYTE)1);
    EXPECT_EQ(tuning[1].FEC_inner, (UBYTE)5);
    EXPECT_EQ(tuning[1].orbital_position, (USHORT)0x0028);
    EXPECT_EQ(tuning[1].west_east_flag, (UBYTE)0);
    EXPECT_EQ(tuning[1].polarisation, (UBYTE)1);

    EXPECT_EQ(tuning[2].frequency, (uint32_t)0x01345600);
    EXPECT_EQ(tuning[2].symbol_rate, (uint32_t)0x00030000);
    EXPECT_EQ(tuning[2].modulation, (UBYTE)2);
    EXPECT_EQ(tuning[2].FEC_inner, (UBYTE)7);
    EXPECT_EQ(tuning[2].orbital_position, (USHORT)0x0039);
    EXPECT_EQ(tuning[2].west_east_flag, (UBYTE)1);
    EXPECT_EQ(tuning[2].polarisation, (UBYTE)0);

    EXPECT_EQ(tuning[3].frequency, (uint32_t)0x01456700);
    EXPECT_EQ(tuning[3].symbol_rate, (uint32_t)0x00040000);
    EXPECT_EQ(tuning[3].modulation, (UBYTE)4);
    EXPECT_EQ(tuning[3].FEC_inner, (UBYTE)2);
    EXPECT_EQ(tuning[3].orbital_position, (USHORT)0x004A);
    EXPECT_EQ(tuning[3].west_east_flag, (UBYTE)0);
    EXPECT_EQ(tuning[3].polarisation, (UBYTE)3);
}

/*
 * Test case 20: Missing a mandatory tuning property reports missing data.
 */
TEST_F(MHC_ACMComponentTest,
    ExtractTransponderTuningData_MissingPropertyTestNegative)
{
    const char *properties[][2] = {
        {"frequency", "0x01147400"},
        {"symbolrate", "0x0001D4C0"},
        {"modulation", "0x03"},
        {"fecinner", "3"},
        {"orbitalposition", "0x0013"},
        {"westeastflag", "1"},
        {"transpondername", "LivingRoom"}
    };
    IXML_Node transponders = {};
    IXML_Node transponder = {};
    IXML_Node transponderName = {};
    IXML_Node propertyNodes[7] = {};
    IXML_Node propertyAttributes[14] = {};
    IXML_NamedNodeMap attributeMaps[15] = {};
    IXML_NodeList gpList = {&transponder, nullptr};
    IXML_NodeList propertyList[7] = {};
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributeMap;
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists = {
        {&transponders, &gpList},
        {&transponder, &propertyList[0]}
    };
    transponder.nodeName = const_cast<char *>("GP");
    transponderName.nodeName = const_cast<char *>("NM");
    transponderName.nodeValue = const_cast<char *>("transponder");
    attributeMaps[0] = {&transponderName, nullptr};
    attributeMap[&transponder] = &attributeMaps[0];
    for (size_t i = 0; i < 7; ++i)
    {
        propertyNodes[i].nodeName = const_cast<char *>("property");
        propertyAttributes[i * 2].nodeName = const_cast<char *>("NM");
        propertyAttributes[i * 2].nodeValue =
            const_cast<char *>(properties[i][0]);
        propertyAttributes[i * 2 + 1].nodeName = const_cast<char *>("VL");
        propertyAttributes[i * 2 + 1].nodeValue =
            const_cast<char *>(properties[i][1]);
        attributeMaps[i * 2 + 1] = {
            &propertyAttributes[i * 2], &attributeMaps[i * 2 + 2]
        };
        attributeMaps[i * 2 + 2] = {
            &propertyAttributes[i * 2 + 1], nullptr
        };
        attributeMap[&propertyNodes[i]] = &attributeMaps[i * 2 + 1];
        propertyList[i] = {
            &propertyNodes[i],
            (i < 6) ? &propertyList[i + 1] : nullptr
        };
    }
    ConfigureXmlNodeMocks(GetInstance<iEngineCommonMock>(), attributeMap,
        childLists);
    SATELLITE_DELIVERY tuning = {};

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        ExtractTransponderTuningData(&transponders, &tuning, 1);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_DATA);
    EXPECT_EQ(tuning.frequency, (uint32_t)0);
    EXPECT_EQ(tuning.symbol_rate, (uint32_t)0);
}

/*
 * Test case 21: A valid default_index attribute is returned to the caller.
 */
TEST_F(MHC_ACMComponentTest,
    ExtractTransponderDefaultIndex_ValidAttributeTestPositive)
{
    IXML_Node transponders = {};
    transponders.nodeName = const_cast<char *>("transponders");
    IXML_Node defaultIndexAttribute = {};
    defaultIndexAttribute.nodeName = const_cast<char *>("default_index");
    defaultIndexAttribute.nodeValue = const_cast<char *>("2");
    IXML_NamedNodeMap attributes = {&defaultIndexAttribute, nullptr};
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributeMap = {
        {&transponders, &attributes}
    };
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists;
    ConfigureXmlNodeMocks(GetInstance<iEngineCommonMock>(), attributeMap,
        childLists);
    USHORT defaultIndex = 0;

    STATUS ret = ExtractTransponderDefaultIndex(&transponders, &defaultIndex);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(defaultIndex, (USHORT)2);
}

/*
 * Test case 22: A missing default_index reports ERROR without changing output.
 */
TEST_F(MHC_ACMComponentTest,
    ExtractTransponderDefaultIndex_MissingAttributeTestNegative)
{
    IXML_Node transponders = {};
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributeMap;
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists;
    ConfigureXmlNodeMocks(GetInstance<iEngineCommonMock>(), attributeMap,
        childLists);
    USHORT defaultIndex = 77;

    STATUS ret = ExtractTransponderDefaultIndex(&transponders, &defaultIndex);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(defaultIndex, (USHORT)77);
}

/*
 * Test case 23: Four complete transponders yield independent names and count.
 */
TEST_F(MHC_ACMComponentTest,
    ExtractTransponderNames_CompleteEntryTestPositive)
{
    constexpr size_t transponderCount = 4;
    constexpr size_t propertyCount = 8;
    const char *propertyNames[propertyCount] = {
        "frequency", "symbolrate", "modulation", "fecinner",
        "orbitalposition", "westeastflag", "polarisation", "transpondername"
    };
    const char *propertyValues[transponderCount][propertyCount] = {
        {"0x01147400", "0x0001D4C0", "0x03", "3", "0x0013", "1", "2",
            "LivingRoom"},
        {"0x01234500", "0x00020000", "0x01", "5", "0x0028", "0", "1",
            "EastSat"},
        {"0x01345600", "0x00030000", "0x02", "7", "0x0039", "1", "0",
            "WestSat"},
        {"0x01456700", "0x00040000", "0x04", "2", "0x004A", "0", "3",
            "NorthSat"}
    };
    IXML_Node transponders = {};
    IXML_Node transponder[transponderCount] = {};
    IXML_Node transponderName[transponderCount] = {};
    IXML_Node propertyNodes[transponderCount][propertyCount] = {};
    IXML_Node propertyAttributes[transponderCount][2 * propertyCount] = {};
    IXML_NamedNodeMap attributeMaps[transponderCount][1 + 2 * propertyCount] = {};
    IXML_NodeList gpList[transponderCount] = {};
    IXML_NodeList propertyList[transponderCount][propertyCount] = {};
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributeMap;
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists = {
        {&transponders, &gpList[0]}
    };
    transponders.firstChild = &transponder[0];
    for (size_t gp = 0; gp < transponderCount; ++gp)
    {
        transponder[gp].nodeName = const_cast<char *>("GP");
        transponder[gp].firstChild = &propertyNodes[gp][0];
        transponder[gp].nextSibling = (gp + 1 < transponderCount) ?
            &transponder[gp + 1] : nullptr;
        transponderName[gp].nodeName = const_cast<char *>("NM");
        transponderName[gp].nodeValue = const_cast<char *>("transponder");
        attributeMaps[gp][0] = {&transponderName[gp], nullptr};
        attributeMap[&transponder[gp]] = &attributeMaps[gp][0];
        childLists[&transponder[gp]] = &propertyList[gp][0];
        gpList[gp] = {
            &transponder[gp],
            (gp + 1 < transponderCount) ? &gpList[gp + 1] : nullptr
        };
        for (size_t i = 0; i < propertyCount; ++i)
        {
            propertyNodes[gp][i].nodeName = const_cast<char *>("property");
            propertyNodes[gp][i].nextSibling = (i + 1 < propertyCount) ?
                &propertyNodes[gp][i + 1] : nullptr;
            propertyAttributes[gp][i * 2].nodeName = const_cast<char *>("NM");
            propertyAttributes[gp][i * 2].nodeValue =
                const_cast<char *>(propertyNames[i]);
            propertyAttributes[gp][i * 2 + 1].nodeName = const_cast<char *>("VL");
            propertyAttributes[gp][i * 2 + 1].nodeValue =
                const_cast<char *>(propertyValues[gp][i]);
            attributeMaps[gp][i * 2 + 1] = {
                &propertyAttributes[gp][i * 2], &attributeMaps[gp][i * 2 + 2]
            };
            attributeMaps[gp][i * 2 + 2] = {
                &propertyAttributes[gp][i * 2 + 1], nullptr
            };
            attributeMap[&propertyNodes[gp][i]] = &attributeMaps[gp][i * 2 + 1];
            propertyList[gp][i] = {
                &propertyNodes[gp][i],
                (i + 1 < propertyCount) ? &propertyList[gp][i + 1] : nullptr
            };
        }
    }
    ConfigureXmlNodeMocks(GetInstance<iEngineCommonMock>(), attributeMap,
        childLists);
    UBYTE names[transponderCount][32] = {};
    USHORT outCount = 0;

    STATUS ret = ExtractTransponderNames(&transponders, names[0],
        sizeof(names[0]), transponderCount, &outCount);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(outCount, (USHORT)4);
    EXPECT_STREQ((const char *)names[0], "LivingRoom");
    EXPECT_STREQ((const char *)names[1], "EastSat");
    EXPECT_STREQ((const char *)names[2], "WestSat");
    EXPECT_STREQ((const char *)names[3], "NorthSat");
}

/*
 * Test case 24: Incomplete transponder properties fail name extraction.
 */
TEST_F(MHC_ACMComponentTest,
    ExtractTransponderNames_MissingPropertyTestNegative)
{
    IXML_Node transponders = {};
    IXML_Node transponder = {};
    IXML_Node transponderName = {};
    IXML_Node name = {};
    IXML_Node nameNM = {};
    IXML_Node nameVL = {};
    IXML_NamedNodeMap transponderAttributes = {&transponderName, nullptr};
    IXML_NamedNodeMap nameAttributesVL = {&nameVL, nullptr};
    IXML_NamedNodeMap nameAttributesNM = {&nameNM, &nameAttributesVL};
    IXML_NodeList gpList = {&transponder, nullptr};
    IXML_NodeList propertyList = {&name, nullptr};
    transponder.nodeName = const_cast<char *>("GP");
    transponderName.nodeName = const_cast<char *>("NM");
    transponderName.nodeValue = const_cast<char *>("transponder");
    name.nodeName = const_cast<char *>("property");
    nameNM.nodeName = const_cast<char *>("NM");
    nameNM.nodeValue = const_cast<char *>("transpondername");
    nameVL.nodeName = const_cast<char *>("VL");
    nameVL.nodeValue = const_cast<char *>("LivingRoom");
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributeMap = {
        {&transponder, &transponderAttributes},
        {&name, &nameAttributesNM}
    };
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists = {
        {&transponders, &gpList},
        {&transponder, &propertyList}
    };
    ConfigureXmlNodeMocks(GetInstance<iEngineCommonMock>(), attributeMap,
        childLists);
    UBYTE names[32] = {};
    USHORT outCount = 0;

    STATUS ret = ExtractTransponderNames(&transponders, names, sizeof(names),
        1, &outCount);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(outCount, (USHORT)0);
}

/*
 * Test case 25: A valid PAIT document integrates parsing to an empty app list.
 */
TEST_F(MHC_ACMComponentTest, ProcessXMLData_ValidEmptyDocumentTestPositive)
{
    IXML_Document document = {};
    IXML_Node pait = {};
    pait.nodeName = const_cast<char *>("PAIT");
    IXML_Node applications = {};
    applications.nodeName = const_cast<char *>("applications");
    IXML_Node countAttribute = {};
    countAttribute.nodeName = const_cast<char *>("count");
    countAttribute.nodeValue = const_cast<char *>("0");
    IXML_NamedNodeMap attributes = {&countAttribute, nullptr};
    document.n.firstChild = &pait;
    pait.parentNode = &document.n;
    pait.firstChild = &applications;
    applications.parentNode = &pait;
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributeMap = {
        {&applications, &attributes}
    };
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists;
    ConfigureXmlNodeMocks(GetInstance<iEngineCommonMock>(), attributeMap,
        childLists);
    AppInfoList listBuffer = {};
    AppInfoList *appList = nullptr;
    DCSS_REPROGRAMMING_CONFIGURATION configuration = {};
    UBYTE xmlData[] = "<PAIT><applications count=\"0\"/></PAIT>";

    EXPECT_CALL(GetInstance<iEngineCommonMock>(),
        iengine_ixmlParseBufferEx(_, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&document), Return(0)));
    EXPECT_CALL(GetInstance<iEngineCommonMock>(),
        iengine_ixmlDocument_free(&document))
        .Times(1);
    EXPECT_CALL(GetCoreMock(), APIMalloc(sizeof(AppInfoList)))
        .Times(1)
        .WillOnce(Return(&listBuffer));
    EXPECT_CALL(GetInstance<MHC_ACMMultiMock>(),
        CLIENT_GetDcssReprogrammingConfiguration(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(configuration), Return(OK)));
    EXPECT_CALL(GetCoreMock(), CLIENT_GetTPListAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_CALL(GetCoreMock(), APIFree(&listBuffer)).Times(1);

    STATUS ret = ProcessXMLData(&appList, xmlData);

    EXPECT_EQ(ret, OK);
    ASSERT_EQ(appList, &listBuffer);
    EXPECT_EQ(appList->listSize, (ULONG)0);
    EXPECT_EQ(AppInfoList_Destroy(&appList), LIST_OK);
}

/*
 * Test case 26: XML parser failure returns ERROR and clears the app list.
 */
TEST_F(MHC_ACMComponentTest, ProcessXMLData_ParseFailTestNegative)
{
    AppInfoList *appList = reinterpret_cast<AppInfoList *>(1);
    UBYTE xmlData[] = "<invalid>";

    EXPECT_CALL(GetInstance<iEngineCommonMock>(),
        iengine_ixmlParseBufferEx(_, _))
        .Times(1)
        .WillOnce(Return(-1));
    EXPECT_CALL(GetInstance<iEngineCommonMock>(),
        iengine_ixmlDocument_free(nullptr))
        .Times(1);

    STATUS ret = ProcessXMLData(&appList, xmlData);

    EXPECT_EQ(ret, ERROR);
    EXPECT_EQ(appList, nullptr);
}
