/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "GtestHelper.h"
#include "gmock/gmock.h"

#include "SimOptions.h"

#include "AsyncNetworkFacingBase.h"
#include "AsyncNetworkFacingTestHelper.h"
#include "AsyncCallbackHelper.h"

#include "SimEvents.h"

using namespace abr;
using namespace abr::test;

/// Uses configuration loaded from ini file for session config
struct SimConfigStruct : ConfigStruct {
    SimConfigStruct(const int startupBehaviour = 0) : ConfigStruct(startupBehaviour) {
        ConfigOptions::get().setupConfig(config);
        if (ConfigOptions::get().option().bandwidthStrategy == ABR_STRATEGY_COOPERATIVE) {
            TestSetPandaSettings(PANDA_APPLY_VOD, ConfigOptions::get().option().pandaSettingsVod);
            TestSetPandaSettings(PANDA_APPLY_LIVE, ConfigOptions::get().option().pandaSettingsLive);
        }
    }
};

typedef AsyncNetworkFacingTemplate<SimConfigStruct> NetworkFacingSim;

/// function to report the passage of simulated time
extern void consoleClockTick(AbsoluteTimeValue now);

TEST_F(NetworkFacingSim, VOD) {
    ASSERT_EQ(ABR_ASSET_TYPE_VOD, ConfigOptions::get().option().testType);
    SetOnTickFunc(consoleClockTick); // wire up tick function to simulation logger
    
    LOG_MILESTONE("Starting VoD Simulation");
    SetTestTimeout(ConfigOptions::get().option().testTimeout);

    SetTestAssetType(ConfigOptions::get().option().contentType);
    
    if (ConfigOptions::get().option().stopSimulationAfter > 0) {
        Expectation() << At(ConfigOptions::get().option().stopSimulationAfter) << EndTest(this);
    }

    if(ConfigOptions::get().option().previousSessionBandwidth > 0) {
        // Restore previous session before test starts
        Expectation() << At(0) << RestoreSession(this, ConfigOptions::get().option().previousSessionBandwidth);
    }

    ConfigOptions::get().setupTest(WebServer(), Expectation(), MockTest(), MockCallback());

    runTest();
};

TEST_F(NetworkFacingSim, Live) {
    ASSERT_EQ(ABR_ASSET_TYPE_LIVE, ConfigOptions::get().option().testType);
    SetOnTickFunc(consoleClockTick); // wire up tick function to simulation logger

    LOG_MILESTONE("Starting Live Simulation");
    // Live test ends when timeout reached, without failing the test
    SetTestTimeout(999999999);
    SetTestAssetType(ConfigOptions::get().option().contentType);

    if (ConfigOptions::get().option().stopSimulationAfter > 0) {
        Expectation() << At(ConfigOptions::get().option().stopSimulationAfter) << EndTest(this);
    } else {
        Expectation() << At(ConfigOptions::get().option().testTimeout) << EndTest(this);
    }

    if(ConfigOptions::get().option().previousSessionBandwidth > 0) {
        // Restore previous session before test starts
        Expectation() << At(0) << RestoreSession(this, ConfigOptions::get().option().previousSessionBandwidth);
    }

    ConfigOptions::get().setupTest(WebServer(), Expectation(), MockTest(), MockCallback());

    runTest();
};

TEST_F(NetworkFacingSim, Event) {
    ASSERT_EQ(ABR_ASSET_TYPE_GROWING_VOD, ConfigOptions::get().option().testType);
    SetOnTickFunc(consoleClockTick); // wire up tick function to simulation logger

    LOG_MILESTONE("Starting Growing VOD Simulation");

    SetTestTimeout(ConfigOptions::get().option().testTimeout);
    SetTestAssetType(ConfigOptions::get().option().contentType);

    if (ConfigOptions::get().option().stopSimulationAfter > 0) {
        Expectation() << At(ConfigOptions::get().option().stopSimulationAfter) << EndTest(this);
    } else {
        Expectation() << At(ConfigOptions::get().option().testTimeout) << EndTest(this);
    }

    if (ConfigOptions::get().option().previousSessionBandwidth > 0) {
        // Restore previous session before test starts
        Expectation() << At(0) << RestoreSession(this, ConfigOptions::get().option().previousSessionBandwidth);
    }

    ConfigOptions::get().setupTest(WebServer(), Expectation(), MockTest(), MockCallback());

    runTest();
};
