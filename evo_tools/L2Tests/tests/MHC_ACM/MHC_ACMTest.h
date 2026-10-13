/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Component Under Test: engine/MHC_ACM/appstore/code/
 * Functions Under Test: DownloadManager_SetEventHandler,
 *                       DownloadManager_SetComponetHandler,
 *                       AppCatalog_Create, AppCatalog_Destroy,
 *                       AppCatalog_SetEventHandler,
 *                       GetStoredPAITVersion,
 *                       ProcessPAITXMLVersion,
 *                       ReadStoredPaitXmlData,
 *                       ProcessApplicationList,
 *                       ProcessApplicationDesc,
 *                       ProcessXMLData,
 *                       ExtractTransponderTuningData,
 *                       ExtractTransponderDefaultIndex,
 *                       ExtractTransponderNames
 *
 * L2 Framework:
 *   All MHC_ACM appstore source files are compiled directly.
 *   External dependencies are provided through the GMock framework:
 *     - Core_4_0CommonMock    : APIAlloc, APIFree, APIMalloc,
 *                               APIFFS_*, API* functions
 *     - core_4_0Client_cfgMock: CLIENT_GetDcssReprogrammingConfiguration
 *     - cmcf_evolutionMock    : SYSTEMUTIL_JSON_* functions used by manifest.c
 *   The MHC_ACMCommonMock is NOT used — MHC_ACM is the component under test.
 */

#ifndef MHC_ACM_TEST_H
#define MHC_ACM_TEST_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "core_4_0CommonMock.h"
#include "Client_CfgCommonMock.h"
#include "cmcf_evolutionCommonMock.h"
#include "iEngine/iEngineCommonMock.h"
#include "AppEngine/AppEngineCommonMock.h"
#include "AppManager/AppManagerCommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "apitype.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "downloadmanager.h"
#include "serviceaccesslayer.h"
#include "manifest.h"

/* parsepait.c has no dedicated public header; forward-declare the functions
 * under test directly.  These declarations are inside the surrounding
 * extern "C" { } block, so C++ name mangling is suppressed correctly. */
STATUS GetStoredPAITVersion(UBYTE *version);
STATUS ProcessPAITXMLVersion(UBYTE *xmlData, UBYTE *version);
STATUS ReadStoredPaitXmlData(UBYTE **xml_data, ULONG *xml_length);
STATUS ProcessApplicationList(IXML_Node *node, AppInfoList **appList);
STATUS ProcessApplicationDesc(IXML_Node *node,
    ApplicationDescriptor *appDesc);
STATUS ProcessXMLData(AppInfoList **appList, UBYTE *xmlData);
STATUS ExtractTransponderNames(IXML_Node *transponders_node,
    UBYTE *entry_point_names, USHORT entry_point_size, USHORT capacity,
    USHORT *out_count);
PAIT_TRNSPONDER_PARSE_STATUS ExtractTransponderTuningData(
    IXML_Node *transponders_node, SATELLITE_DELIVERY *default_entry_point,
    USHORT capacity);
STATUS ExtractTransponderDefaultIndex(IXML_Node *transponders_node,
    USHORT *default_index);

#include "acmpaitdata.h"

#ifdef __cplusplus
}
#endif

/*
 * MultiMock — inherits all required external-dependency mocks.
 * MHC_ACM source files are compiled directly from src.mk.
 * MHC_ACMCommonMock is NOT included here — it mocks MHC_ACM's own APIs,
 * which are provided by the compiled sources.
 */
class MHC_ACMMultiMock : public Core_4_0CommonMock,
                          public core_4_0Client_cfgMock,
                          public cmcf_evolutionMock,
                          public iEngineCommonMock,
                          public AppEngineCommonMock,
                          public AppManagerCommonMock
{
public:
    MHC_ACMMultiMock();
    virtual ~MHC_ACMMultiMock();
};

/*
 * Test fixture for MHC_ACM component.
 * All MHC_ACM appstore source files are compiled as real code.
 * External API and CMCF functions are mocked via MultiMock.
 */
class MHC_ACMComponentTest : public EvoBaseFixture<MHC_ACMMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    Core_4_0CommonMock& GetCoreMock();
};

#endif /* MHC_ACM_TEST_H */
