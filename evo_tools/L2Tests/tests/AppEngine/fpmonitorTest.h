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
 * fpmonitorTest.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2025-07-01
 *
 * @brief Header file for L2 component test definitions for AppEngine
 *        fpmonitor module.  Contains mock class and test fixture
 *        declarations for fpmonitor.c testing.
 *        Only external component mocks are used — AppEngine-internal
 *        functions (TIMERUTIL_*, ENGAPIDvbSimGetLinkageService path
 *        through dvbsim.c, storage.c, ENGAPISystemGetSTBOpertingMode
 *        through system.c, etc.) are compiled as real code from src.mk.
 *        External APIs mocked: APISetTimerCallback, APIClearTimerCallback,
 *        APIMalloc, APIFree, APIGetSTBOperatingMode, CLIENT_GetLinkageTypePerFeature,
 *        CLIENT_GetPrimaryBroadcasterNetworkId, CLIENT_GetFPMonitorCAOSDExemptionList,
 *        STORAGE_API_*, APIGetNITLinkageDescriptor.
 */

#ifndef FPMONITOR_TEST_H
#define FPMONITOR_TEST_H

#include "core_4_0CommonMock.h"
#include "Client_CfgCommonMock.h"
#include "storage_utilCommonMock.h"
#include "AppEngineCommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "api_ffs.h"
#include <sys/stat.h>
#include <stdbool.h>
#include "apimhc.h"
#include "apicaci.h"
#include "appevent.h"
#include "apicagen.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apiprov.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apirtc.h"


#include "appbase.h"
#include "states.h"
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "transportstream.h"

#include "dvbsim.h"
#include "parental.h"
#include "videoguard.h"
#include "streamstate.h"

#include "appenglog.h"
#include "fpmonitor.h"

#ifdef __cplusplus
}
#endif

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/*
 * Multi-mock class for AppEngine FPMonitor L2 component tests.
 * Only external component dependencies are mocked; AppEngine-internal
 * functions are compiled as real code from src.mk.
 */
class AppEngineFPMonitorMocks : public Core_4_0CommonMock,
                                 public core_4_0Client_cfgMock,
                                 public storage_utilCommonMock,
                                 public AppEngineCommonMock
{
public:
    AppEngineFPMonitorMocks();
    virtual ~AppEngineFPMonitorMocks();
};

/*
 * L2 Component Test Fixture for AppEngine FPMonitor module.
 * Tests component-level integration with real fpmonitor.c source file.
 * Mocking: Core API (timer/memory), Client config, storage_util externals.
 * Supports: FPMONITOR_InitiateFPMonitor, FPMONITOR_StartTimer,
 *           FPMONITOR_StopTimer, FPMONITOR_RestartTimer,
 *           FPMONITOR_NotifyOvertFPReceived,
 *           EPGAPIRegisterFPMonitorSanctionOSDHandler.
 */
class AppEngineFPMonitorTest : public EvoBaseFixture<AppEngineFPMonitorMocks>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    /*
     * Configure ON_CALL defaults for the ENGAPIDvbSimGetLinkageService
     * internal call chain:
     *   CLIENT_GetLinkageTypePerFeature -> ERROR (NIT path taken)
     *   STORAGE_API_GetGeneralSettings  -> ERROR (fallback network-id)
     *   CLIENT_GetPrimaryBroadcasterNetworkId -> 1
     *   APIGetNITLinkageDescriptor -> fills buffer with nit_data[0..nit_size-1]
     */
    void SetUpFPMonitorMocks(const UBYTE *nit_data, size_t nit_size);

    /* Configure NIT mocks then call FPMONITOR_InitiateFPMonitor(). */
    void EnableMonitoring(const UBYTE *nit_data, size_t nit_size);

    Core_4_0CommonMock&       GetCoreMock();
    core_4_0Client_cfgMock&   GetClientCfgMock();
    storage_utilCommonMock&   GetStorageMock();
};

#endif /* FPMONITOR_TEST_H */
