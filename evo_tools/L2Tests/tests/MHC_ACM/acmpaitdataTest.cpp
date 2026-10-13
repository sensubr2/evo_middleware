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
    IXML_NodeList (&propertyList)[kTransponderCount][kPropertyCount],
    bool includesNameApi)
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
    static UBYTE fileBuffer[6];
    static UBYTE namesBuffer[kTransponderCount * EPGE_NV_MAX_SATELLITE_NAME];
    const ULONG fileId = 91;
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
    EXPECT_CALL(core, APIMalloc(_))
        .Times(includesNameApi ? 2 : 1)
        .WillOnce(Return(includesNameApi ? namesBuffer : fileBuffer))
        .WillRepeatedly(Return(fileBuffer));
    EXPECT_CALL(core, APIFFS_Read(fileId, 0, _, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<3>(fileSize), Return(FFS_ERR_OK)));
    EXPECT_CALL(core, APIFFS_Close(fileId))
        .Times(1)
        .WillOnce(Return(FFS_ERR_OK));
    EXPECT_CALL(core, APIFree(fileBuffer)).Times(1);
    EXPECT_CALL(core, APIFree(namesBuffer)).Times(includesNameApi ? 1 : 0);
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

/* Test case 9: Four complete GPs populate independent tuning structures. */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultTuningData_ValidDataTestPositive)
{
    IXML_Document document = {};
    IXML_Node nodes[kNodeCount] = {};
    IXML_Node attributeNodes[kAttributeCount] = {};
    IXML_NamedNodeMap attributeMaps[kAttributeCount] = {};
    IXML_NodeList transponderList[kTransponderCount] = {};
    IXML_NodeList propertyList[kTransponderCount][kPropertyCount] = {};
    ConfigurePaitMocks(document, nodes, attributeNodes, attributeMaps,
        transponderList, propertyList, false);
    SATELLITE_DELIVERY tuning[kTransponderCount] = {};

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        MhcAcmApiPaitGetDefaultTuningData(
            (BOOLEAN)FALSE, kTransponderCount, tuning);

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

/* Test case 10: Four GP names are copied into separate fixed-width slots. */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultEntryPointName_ValidDataTestPositive)
{
    IXML_Document document = {};
    IXML_Node nodes[kNodeCount] = {};
    IXML_Node attributeNodes[kAttributeCount] = {};
    IXML_NamedNodeMap attributeMaps[kAttributeCount] = {};
    IXML_NodeList transponderList[kTransponderCount] = {};
    IXML_NodeList propertyList[kTransponderCount][kPropertyCount] = {};
    ConfigurePaitMocks(document, nodes, attributeNodes, attributeMaps,
        transponderList, propertyList, true);
    UBYTE names[kTransponderCount * EPGE_NV_MAX_SATELLITE_NAME] = {};

    PAIT_TRNSPONDER_PARSE_STATUS ret =
        MhcAcmApiPaitGetDefaultEntryPointName(
            (BOOLEAN)FALSE, kTransponderCount, names);

    EXPECT_EQ(ret, PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS);
    EXPECT_STREQ((const char *)names, "TestSat");
    EXPECT_STREQ((const char *)(names + EPGE_NV_MAX_SATELLITE_NAME),
        "EastSat");
    EXPECT_STREQ((const char *)(names + 2 * EPGE_NV_MAX_SATELLITE_NAME),
        "WestSat");
    EXPECT_STREQ((const char *)(names + 3 * EPGE_NV_MAX_SATELLITE_NAME),
        "NorthSat");
}

/* Test case 11: The transponders default_index is returned through the API. */
TEST_F(MHC_ACMComponentTest,
    MhcAcmApiPaitGetDefaultEntryPointIndex_ValidIndexTestPositive)
{
    IXML_Document document = {};
    IXML_Node nodes[kNodeCount] = {};
    IXML_Node attributeNodes[kAttributeCount] = {};
    IXML_NamedNodeMap attributeMaps[kAttributeCount] = {};
    IXML_NodeList transponderList[kTransponderCount] = {};
    IXML_NodeList propertyList[kTransponderCount][kPropertyCount] = {};
    ConfigurePaitMocks(document, nodes, attributeNodes, attributeMaps,
        transponderList, propertyList, false);
    USHORT index = 99;

    STATUS ret = MhcAcmApiPaitGetDefaultEntryPointIndex(&index);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(index, (USHORT)0);
}
