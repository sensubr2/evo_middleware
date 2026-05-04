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
 * autostandbyTest.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2025-07-14
 *
 * @brief Header file for L2 component test definitions for AppEngine autostandby
 *        module. Contains multi-mock class and test fixture declarations for
 *        autostandby.c testing.
 *
 *        Only external component mocks are used — AppEngine-internal functions
 *        (ENGAPIVideoguardGetCardStatus, ENGAPIStorageGetAutoStandbyControl,
 *        PMMSetCEScheduleRebootEnabled, ENGAPISystemGetSTBOpertingMode, etc.)
 *        are compiled as real code via src.mk and are NOT mocked here.
 *
 *        External dependencies mocked:
 *          - Client_AutoStandRebootConfig   (core_4_0Client_cfgMock)
 *          - CLIENT_getActionDelayDuration  (core_4_0Client_cfgMock)
 *          - STORAGE_API_GetAutoStandbySettings (storage_utilCommonMock, via
 *            ENGAPIStorageGetAutoStandbyControl in the CE-residential path)
 */

#ifndef AUTOSTANDBY_TEST_H
#define AUTOSTANDBY_TEST_H

#include "core_4_0CommonMock.h"
#include "Client_CfgCommonMock.h"
#include "storage_utilCommonMock.h"
#include "cmcf_evolutionCommonMock.h"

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
#include "autostandby.h"
#include "pmm.h"

#ifdef __cplusplus
}
#endif

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/*
 * Multi-mock class combining all required external mocks for AppEngine
 * autostandby component testing.
 *
 * Only external component dependencies are mocked:
 *   - core_4_0Client_cfgMock  : Client_AutoStandRebootConfig,
 *                                CLIENT_getActionDelayDuration
 *   - storage_utilCommonMock  : STORAGE_API_GetAutoStandbySettings (via
 *                                ENGAPIStorageGetAutoStandbyControl when
 *                                CE-residential path is taken)
 *   - Core_4_0CommonMock      : provides Core API stubs for the wider binary
 *   - cmcf_evolutionMock       : provides SYSTEMCONFIG_* stubs used by
 *                                ENGAPIStorageSetLastTunedChannel internally
 *
 * AppEngine-internal functions (ENGAPIVideoguardGetCardStatus,
 * PMMSetCEScheduleRebootEnabled, APPBASE_IsBoxWithinOperatingPeriod, etc.)
 * are compiled as real code from src.mk and are NOT mocked here.
 */
class AppEngineAutoStandbyMultiMock : public Core_4_0CommonMock,
                                       public core_4_0Client_cfgMock,
                                       public storage_utilCommonMock,
                                       public cmcf_evolutionMock
{
public:
    AppEngineAutoStandbyMultiMock();
    virtual ~AppEngineAutoStandbyMultiMock();
};

/*
 * L2 Component Test Fixture for AppEngine autostandby module.
 *
 * Tests component-level integration with real autostandby.c source file.
 * Mocking: Core API, Client config, and storage_util external interfaces.
 *
 * Functions under test:
 *   - ENGAPIAutoStandbyInit   (autostandby.h)
 *   - AUTOSTANDBY_HandleCAEvents (autostandby.h, FEATURE_AUTO_STANDBY_REBOOT)
 */
class AppEngineAutoStandbyTest : public EvoBaseFixture<AppEngineAutoStandbyMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    /*
     * Get the Client config mock object for setting up expectations.
     * Used for Client_AutoStandRebootConfig and CLIENT_getActionDelayDuration.
     */
    core_4_0Client_cfgMock& GetClientCfgMock();

    /*
     * Get the Core API mock object for setting up expectations.
     */
    Core_4_0CommonMock& GetCoreMock();

    /*
     * Get the storage_util mock object for setting up expectations.
     * Used for STORAGE_API_GetAutoStandbySettings calls that go through
     * ENGAPIStorageGetAutoStandbyControl in the CE-residential path.
     */
    storage_utilCommonMock& GetStorageMock();

    /*
     * Helper: Build a valid PERSISTENT_AUTO_STANDBY_CONTROL structure with
     * AUTO_STANDBY_DISABLED mode, suitable for priming settings_updated=TRUE
     * via ENGAPIAutoStandbyUpdateSettings without triggering any state-machine
     * timer activity.
     *
     * Settings:
     *   mode            = AUTO_STANDBY_DISABLED
     *   operatingStart  = 22:00 (2200)
     *   operatingEnd    = 06:00 ( 600)
     *   inactivePeriod  = 30 minutes (> warningPeriod, satisfies validator)
     *   warningPeriod   = 5 minutes
     */
    PERSISTENT_AUTO_STANDBY_CONTROL MakeValidDisabledSettings();
};

#endif /* AUTOSTANDBY_TEST_H */
