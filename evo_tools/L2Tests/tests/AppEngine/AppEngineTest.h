/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * This file contains L2 component test definitions for AppEngine appurcm module.
 * Header file for AppEngineTest.cpp containing macros, class declarations,
 * and constants for appurcm component testing.
 */

#ifndef APPENGINE_TEST_H
#define APPENGINE_TEST_H

#include "core_4_0CommonMock.h"
#include "urcmCommonMock.h"

/* Include URCM types before appurcm.h */
extern "C" {
#include "type.h"
#include "xtvtypes.h"

#include "tv_core.h"
#include "device.h"

#include "apitype.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apisvm.h"
#include "locator.h"

#include "urcm.h"

#include "appevent.h"
#include "states.h"
#include "appbase.h"
#include "appcacheutil.h"
#include "appurcm.h"
}

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* 
 * Multi-mock class combining required mocks for AppEngine URCM component testing
 * This enables testing functions that require Core API and URCM subsystem mocks
 */
class AppEngineMultiMock : public Core_4_0CommonMock,
                           public urcmCommonMock
{
public:
    AppEngineMultiMock();
    virtual ~AppEngineMultiMock();
};

/* 
 * L2 Component Test Fixture for AppEngine URCM
 * Tests component-level integration with real appurcm.c source file
 * Compiling: appurcm.c and related AppEngine files
 * Mocking: Core API, Client config, OS, URCM subsystem, Storage, and IPC functions
 * Supports: ENGAPIURCMCheckConflict, ENGAPIURCMResolveConflict, and related URCM APIs
 */
class AppEngineURCMComponentTest : public EvoBaseFixture<AppEngineMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;
    
protected:
    /*
     * Get the Core API mock object for setting up expectations
     */
    Core_4_0CommonMock& GetCoreMock();
    
    /*
     * Get the URCM mock object for setting up expectations
     */
    urcmCommonMock& GetURCMMock();
};

#endif /* APPENGINE_TEST_H */
