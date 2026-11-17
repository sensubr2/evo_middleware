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
 * csprofileTest.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 13-07-2026
 *
 * @brief Header file for L2 component test definitions for AppEngine
 *        channelsegmentation/csprofile module. Contains multi-mock class and
 *        test fixture declarations for csprofile.c testing.
 *
 *        Only external component mocks are used - AppEngine-internal functions
 *        (TIMEUTIL_*, ENGAPIVideoguardGetCardStatus, ENGAPIStorage*, etc.) are
 *        compiled as real code via src.mk and are NOT mocked here.
 *
 *        External dependencies mocked:
 *          - STORAGE_API_GetChannelSegmentationInfo (storage_utilCommonMock)
 *          - STORAGE_API_PutChannelSegmentationInfo (storage_utilCommonMock)
 *          - Core_4_0 platform stubs              (Core_4_0CommonMock)
 *          - Safe-C copies                       (ciscosafecCommonMock)
 */

#ifndef CSPROFILE_TEST_H
#define CSPROFILE_TEST_H

#include "core_4_0CommonMock.h"
#include "Client_CfgCommonMock.h"
#include "storage_utilCommonMock.h"
#include "cmcf_evolutionCommonMock.h"
#include "ciscosafecCommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apidld.h"
#include "appmgr.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appbase.h"
#include "states.h"
#include "appevent.h"
#include "appenglog.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "csprofile.h"

void CSPROFILE_ResetForL2Test(void);

#ifdef __cplusplus
}
#endif

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/*
 * Multi-mock class combining all required external mocks for AppEngine
 * csprofile component testing.
 *
 * Only external component dependencies are mocked:
 *   - Core_4_0CommonMock      : provides Core API stubs for the wider binary
 *   - storage_utilCommonMock  : STORAGE_API_GetChannelSegmentationInfo,
 *                               STORAGE_API_PutChannelSegmentationInfo
 *   - core_4_0Client_cfgMock  : client configuration stubs
 *   - cmcf_evolutionMock      : SYSTEMCONFIG_* stubs used internally
 *   - ciscosafecCommonMock    : bounded memory-copy stubs
 *
 * AppEngine-internal functions (ENGAPIVideoguardGetCardStatus, APPBASE_Malloc,
 * TIMEUTIL_*, etc.) are compiled as real code from src.mk.
 */
class AppEngineCsProfileL2Mocks : public Core_4_0CommonMock,
                                   public core_4_0Client_cfgMock,
                                   public storage_utilCommonMock,
                                   public cmcf_evolutionMock,
                                   public ciscosafecCommonMock
{
public:
    AppEngineCsProfileL2Mocks();
    virtual ~AppEngineCsProfileL2Mocks();
};

/*
 * L2 Component Test Fixture for AppEngine csprofile module.
 * Tests component-level integration with real csprofile.c source file.
 * Mocking: Core API, storage_util, and client config external interfaces.
 * Supports: CSPROFILE_GenerateProfileIdList, CSPROFILE_HandleStbAttributeUpdate.
 */
class AppEngineCsProfileL2Test : public EvoBaseFixture<AppEngineCsProfileL2Mocks>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    /*
     * Get the Core API mock object for setting up expectations.
     */
    Core_4_0CommonMock& GetCoreMock();

    /*
     * Get the storage_util mock object for setting up expectations.
     */
    storage_utilCommonMock& GetStorageMock();
};

#endif /* CSPROFILE_TEST_H */
