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
#include <cstring>
#include <unordered_map>

using namespace testing;

constexpr size_t kTransponderCount = 4;
constexpr size_t kPropertyCount = 8;
constexpr size_t kParentNodeCount = 6;
constexpr size_t kParentAttributeCount = 5;
constexpr size_t kAttributesPerTransponder = 1 + (2 * kPropertyCount);
constexpr size_t kNodeCount =
    kParentNodeCount + kTransponderCount * (1 + kPropertyCount);
constexpr size_t kAttributeCount =
    kParentAttributeCount + kTransponderCount * kAttributesPerTransponder;

static void ConfigurePaitMocks(
    IXML_Document &document, IXML_Node (&nodes)[kNodeCount],
    IXML_Node (&attributeNodes)[kAttributeCount],
    IXML_NamedNodeMap (&attributeMaps)[kAttributeCount],
    IXML_NodeList (&transponderList)[kTransponderCount],
    IXML_NodeList (&propertyList)[kTransponderCount][kPropertyCount])
{
    const char *nodeNames[kParentNodeCount] = {
        "PAIT", "applications", "application", "signaling", "private_data",
        "transponders"
    };
    const char *attributeNames[kParentAttributeCount] = {
        "count", "type", "app_id", "type", "default_index"
    };
    const char *attributeValues[kParentAttributeCount] = {
        "1", "2", "7", "universal", "0"
    };
    const char *propertyNames[kPropertyCount] = {
        "frequency", "symbolrate", "modulation", "fecinner",
        "orbitalposition", "westeastflag", "polarisation", "transpondername"
    };
    const char *propertyValues[kTransponderCount][kPropertyCount] = {
        {"0x01147400", "0x0001D4C0", "0x03", "3", "0x0013", "1", "2",
            "TestSat"},
        {"0x01234500", "0x00020000", "0x01", "5", "0x0028", "0", "1",
            "EastSat"},
        {"0x01345600", "0x00030000", "0x02", "7", "0x0039", "1", "0",
            "WestSat"},
        {"0x01456700", "0x00040000", "0x04", "2", "0x004A", "0", "3",
            "NorthSat"}
    };
    /*
     * The caller owns DOM storage throughout the API call. Mock actions copy
     * the lookup maps, and DOM free calls leave this borrowed storage intact.
     */
    std::unordered_map<IXML_Node *, IXML_NamedNodeMap *> attributes;
    std::unordered_map<IXML_Node *, IXML_NodeList *> childLists = {
        {&nodes[5], &transponderList[0]}
    };

    for (size_t i = 0; i < kParentNodeCount; ++i)
    {
        nodes[i].nodeName = const_cast<char *>(nodeNames[i]);
    }
    document.n.firstChild = &nodes[0];
    nodes[0].firstChild = &nodes[1];
    nodes[1].firstChild = &nodes[2];
    nodes[2].firstChild = &nodes[3];
    nodes[3].firstChild = &nodes[4];
    nodes[4].firstChild = &nodes[5];
    nodes[5].firstChild = &nodes[kParentNodeCount];
    for (size_t i = 0; i < kParentAttributeCount; ++i)
    {
        attributeNodes[i].nodeName =
            const_cast<char *>(attributeNames[i]);
        attributeNodes[i].nodeValue =
            const_cast<char *>(attributeValues[i]);
        attributeMaps[i].nodeItem = &attributeNodes[i];
    }
    attributeMaps[1].next = &attributeMaps[2];
    attributeMaps[3].next = &attributeMaps[4];
    attributes = {
        {&nodes[1], &attributeMaps[0]},
        {&nodes[2], &attributeMaps[1]},
        {&nodes[5], &attributeMaps[3]}
    };
    for (size_t gp = 0; gp < kTransponderCount; ++gp)
    {
        const size_t nodeIndex =
            kParentNodeCount + gp * (1 + kPropertyCount);
        const size_t attributeIndex =
            kParentAttributeCount + gp * kAttributesPerTransponder;
        nodes[nodeIndex].nodeName = const_cast<char *>("GP");
        nodes[nodeIndex].firstChild = &nodes[nodeIndex + 1];
        nodes[nodeIndex].nextSibling = (gp + 1 < kTransponderCount) ?
            &nodes[nodeIndex + 1 + kPropertyCount] : nullptr;
        attributeNodes[attributeIndex].nodeName = const_cast<char *>("NM");
        attributeNodes[attributeIndex].nodeValue =
            const_cast<char *>("transponder");
        attributeMaps[attributeIndex].nodeItem =
            &attributeNodes[attributeIndex];
        attributes[&nodes[nodeIndex]] = &attributeMaps[attributeIndex];
        childLists[&nodes[nodeIndex]] = &propertyList[gp][0];
        transponderList[gp].nodeItem = &nodes[nodeIndex];
        transponderList[gp].next = (gp + 1 < kTransponderCount) ?
            &transponderList[gp + 1] : nullptr;

        for (size_t prop = 0; prop < kPropertyCount; ++prop)
        {
            const size_t propertyIndex = nodeIndex + 1 + prop;
            const size_t nameIndex = attributeIndex + 1 + (2 * prop);
            const size_t valueIndex = nameIndex + 1;
            nodes[propertyIndex].nodeName = const_cast<char *>("property");
            nodes[propertyIndex].nextSibling = (prop + 1 < kPropertyCount) ?
                &nodes[propertyIndex + 1] : nullptr;
            attributeNodes[nameIndex].nodeName = const_cast<char *>("NM");
            attributeNodes[nameIndex].nodeValue =
                const_cast<char *>(propertyNames[prop]);
            attributeNodes[valueIndex].nodeName = const_cast<char *>("VL");
            attributeNodes[valueIndex].nodeValue =
                const_cast<char *>(propertyValues[gp][prop]);
            attributeMaps[nameIndex].nodeItem = &attributeNodes[nameIndex];
            attributeMaps[nameIndex].next = &attributeMaps[valueIndex];
            attributeMaps[valueIndex].nodeItem = &attributeNodes[valueIndex];
            attributes[&nodes[propertyIndex]] = &attributeMaps[nameIndex];
            propertyList[gp][prop].nodeItem = &nodes[propertyIndex];
            propertyList[gp][prop].next = (prop + 1 < kPropertyCount) ?
                &propertyList[gp][prop + 1] : nullptr;
        }
    }

    auto &core = GetInstance<Core_4_0CommonMock>();
    auto &ixml = GetInstance<iEngineCommonMock>();
    static UBYTE fileBuffer[8];
    const ULONG fileId = 81;
    const ULONG fileSize = sizeof(fileBuffer) - 2;

    EXPECT_CALL(core, CLIENT_GetTPListAppInfo(_))
        .Times(1)
        .WillOnce(Invoke([](void *appInfo) {
            auto *info = static_cast<TPLIST_PAIT_APP_INFO *>(appInfo);
            info->app_type = 2;
            info->app_id = 7;
            return OK;
        }));
    EXPECT_CALL(core, APIFFS_Open(_, _, _, _, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<4>(fileId), Return(FFS_ERR_OK)));
    EXPECT_CALL(core, APIFFS_GetFileInfo(_, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(fileSize), Return(FFS_ERR_OK)));
    EXPECT_CALL(core, APIMalloc(fileSize + 2))
        .Times(1)
        .WillOnce(Return(fileBuffer));
    EXPECT_CALL(core, APIFFS_Read(fileId, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<3>(fileSize), Return(FFS_ERR_OK)));
    EXPECT_CALL(core, APIFFS_Close(fileId))
        .Times(1)
        .WillOnce(Return(FFS_ERR_OK));
    EXPECT_CALL(core, APIFree(fileBuffer)).Times(1);
    EXPECT_CALL(ixml, iengine_ixmlParseBufferEx(_, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<1>(&document), Return(0)));
    EXPECT_CALL(ixml, iengine_ixmlDocument_free(&document)).Times(1);
    ON_CALL(ixml, iengine_ixmlNode_getNodeName(_))
        .WillByDefault([](IXML_Node *node) {
            return node == nullptr ? nullptr : node->nodeName;
        });
    ON_CALL(ixml, iengine_ixmlNode_getNodeValue(_))
        .WillByDefault([](IXML_Node *node) {
            return node == nullptr ? nullptr : node->nodeValue;
        });
    ON_CALL(ixml, iengine_ixmlNode_getAttributes(_))
        .WillByDefault([attributes](IXML_Node *node) {
            const auto iter = attributes.find(node);
            return iter == attributes.end() ? nullptr : iter->second;
        });
    ON_CALL(ixml, iengine_ixmlNamedNodeMap_getNamedItem(_, _))
        .WillByDefault([](IXML_NamedNodeMap *map, const char *name) {
            for (; map != nullptr; map = map->next)
            {
                if ((map->nodeItem != nullptr) &&
                    (std::strcmp(map->nodeItem->nodeName, name) == 0))
                {
                    return map->nodeItem;
                }
            }
            return static_cast<IXML_Node *>(nullptr);
        });
    ON_CALL(ixml, iengine_ixmlNode_getFirstChild(_))
        .WillByDefault([](IXML_Node *node) {
            return node == nullptr ? nullptr : node->firstChild;
        });
    ON_CALL(ixml, iengine_ixmlNode_getNextSibling(_))
        .WillByDefault([](IXML_Node *node) {
            return node == nullptr ? nullptr : node->nextSibling;
        });
    ON_CALL(ixml, iengine_ixmlNode_getChildNodes(_))
        .WillByDefault([childLists](IXML_Node *node) {
            const auto iter = childLists.find(node);
            return iter == childLists.end() ? nullptr : iter->second;
        });
    ON_CALL(ixml, iengine_ixmlNodeList_length(_))
        .WillByDefault([](IXML_NodeList *list) {
            unsigned long length = 0;
            for (; list != nullptr; list = list->next)
            {
                ++length;
            }
            return length;
        });
    ON_CALL(ixml, iengine_ixmlNodeList_item(_, _))
        .WillByDefault([](IXML_NodeList *list, unsigned long index) {
            while ((list != nullptr) && (index > 0))
            {
                list = list->next;
                --index;
            }
            return list == nullptr ? nullptr : list->nodeItem;
        });
    ON_CALL(ixml, iengine_ixmlNamedNodeMap_free(_))
        .WillByDefault([](IXML_NamedNodeMap *) {});
    ON_CALL(ixml, iengine_ixmlNodeList_free(_))
        .WillByDefault([](IXML_NodeList *) {});
}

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

/* Test case 17: A successfully created idle catalog releases its resources. */
TEST_F(MHC_ACMComponentTest, AppCatalog_Destroy_ValidCatalogTestPositive)
{
    AppCatalog *catalog = NULL;
    static AppCatalog catalogBuffer;
    static DataSource *sourcesBuffer[1];

    EXPECT_CALL(GetCoreMock(), APIMalloc(_))
        .Times(2)
        .WillOnce(Return(&catalogBuffer))
        .WillOnce(Return(sourcesBuffer));
    EXPECT_CALL(GetCoreMock(), APIFree(sourcesBuffer)).Times(1);
    EXPECT_CALL(GetCoreMock(), APIFree(&catalogBuffer)).Times(1);

    STATUS createStatus = AppCatalog_Create(&catalog, 1);
    ASSERT_EQ(createStatus, OK);
    ASSERT_EQ(catalog, &catalogBuffer);

    STATUS destroyStatus = AppCatalog_Destroy(catalog);

    EXPECT_EQ(destroyStatus, OK);
}

/* Test case 18: Four independent PAIT entries yield fixed-width names. */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitTransponderNames_ValidDataTestPositive)
{
    IXML_Document document = {};
    IXML_Node nodes[kNodeCount] = {};
    IXML_Node attributeNodes[kAttributeCount] = {};
    IXML_NamedNodeMap attributeMaps[kAttributeCount] = {};
    IXML_NodeList transponderList[kTransponderCount] = {};
    IXML_NodeList propertyList[kTransponderCount][kPropertyCount] = {};
    ConfigurePaitMocks(document, nodes, attributeNodes, attributeMaps,
        transponderList, propertyList);
    UBYTE names[kTransponderCount * EPGE_NV_MAX_SATELLITE_NAME] = {};
    USHORT count = 4;

    STATUS ret = AppCatalog_GetPaitTransponderNames(
        (BOOLEAN)FALSE, names, EPGE_NV_MAX_SATELLITE_NAME, &count);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(count, (USHORT)4);
    EXPECT_STREQ((const char *)names, "TestSat");
    EXPECT_STREQ((const char *)&names[EPGE_NV_MAX_SATELLITE_NAME],
        "EastSat");
    EXPECT_STREQ((const char *)&names[2 * EPGE_NV_MAX_SATELLITE_NAME],
        "WestSat");
    EXPECT_STREQ((const char *)&names[3 * EPGE_NV_MAX_SATELLITE_NAME],
        "NorthSat");
}

/* Test case 19: Four independent PAIT entries populate all tuning fields. */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitDefaultTuningData_ValidDataTestPositive)
{
    IXML_Document document = {};
    IXML_Node nodes[kNodeCount] = {};
    IXML_Node attributeNodes[kAttributeCount] = {};
    IXML_NamedNodeMap attributeMaps[kAttributeCount] = {};
    IXML_NodeList transponderList[kTransponderCount] = {};
    IXML_NodeList propertyList[kTransponderCount][kPropertyCount] = {};
    ConfigurePaitMocks(document, nodes, attributeNodes, attributeMaps,
        transponderList, propertyList);
    SATELLITE_DELIVERY tuning[kTransponderCount] = {};

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        AppCatalog_GetPaitDefaultTuningData((BOOLEAN)FALSE, tuning, 4U);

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

/* Test case 20: The PAIT default_index is returned to the caller. */
TEST_F(MHC_ACMComponentTest,
    AppCatalog_GetPaitDefaultEntryPointIndex_ValidIndexTestPositive)
{
    IXML_Document document = {};
    IXML_Node nodes[kNodeCount] = {};
    IXML_Node attributeNodes[kAttributeCount] = {};
    IXML_NamedNodeMap attributeMaps[kAttributeCount] = {};
    IXML_NodeList transponderList[kTransponderCount] = {};
    IXML_NodeList propertyList[kTransponderCount][kPropertyCount] = {};
    ConfigurePaitMocks(document, nodes, attributeNodes, attributeMaps,
        transponderList, propertyList);
    USHORT index = 99;

    STATUS ret = AppCatalog_GetPaitDefaultEntryPointIndex(&index);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(index, (USHORT)0);
}
