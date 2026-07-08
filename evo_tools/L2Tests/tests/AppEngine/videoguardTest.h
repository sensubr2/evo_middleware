/*
 * Copyright (c) Synamedia Limited 2025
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
 * videoguardTest.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 13-04-2026
 *
 * @brief Header file for L2 component test definitions for AppEngine videoguard
 *        module. Contains mock class and test fixture declarations for
 *        videoguard.c testing.
 *        Only external component mocks are used — AppEngine-internal functions
 *        are compiled as real code from src.mk.
 */

#ifndef VIDEOGUARD_TEST_H
#define VIDEOGUARD_TEST_H

#include "core_4_0CommonMock.h"
#include "Client_CfgCommonMock.h"
#include "storage_utilCommonMock.h"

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
#include "transportstream.h"
#include "istorage.h"
#include "system.h"
#include "appevent.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvappinit.h"
#include "streamstate.h"
#include "appenglog.h"
#include "swdownload.h"
#include "parental.h"
#include "videoguard.h"
#include "fpmonitor.h"

#ifdef __cplusplus
}
#endif

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/*
 * Mock class for AppEngine Videoguard L2 component tests.
 * Only external component dependencies are mocked; AppEngine-internal
 * functions are compiled as real code from src.mk.
 */
class AppEngineVideoguardMocks : public Core_4_0CommonMock,
                                  public core_4_0Client_cfgMock,
                                  public storage_utilCommonMock
{
public:
    AppEngineVideoguardMocks();
    virtual ~AppEngineVideoguardMocks();
};

/*
 * L2 Component Test Fixture for AppEngine Videoguard module.
 * Tests component-level integration with real videoguard.c source file.
 * Mocking: Core API and related external interfaces.
 * Supports: ENGAPIVideoguardGetCAStatus and related Videoguard APIs.
 */
class AppEngineVideoguardTest : public EvoBaseFixture<AppEngineVideoguardMocks>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    /*
     * Get the Core API mock object for setting up expectations.
     */
    Core_4_0CommonMock& GetCoreMock();
};


#endif /* VIDEOGUARD_TEST_H */
