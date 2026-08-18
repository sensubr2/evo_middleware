/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Component Under Test: HAL/HDI_CDI_SHIM_2_0/code/common/src/shim_init.c
 * Functions Under Test: HDIInit, HDISetOperatingMode
 *
 * L2 Framework:
 *   shim_init.c is compiled directly as real code. Core_4_0 and ucos_wrap
 *   dependencies are provided via GMock bridges; CDI proxy and non-Core
 *   dependencies are provided as minimal C stubs in HDI_CDI_SHIM_2_0Test.cpp.
 *
 *   Key design decisions:
 *     - SHIM_RUNTIME_DEBUG_SUPPORT is NOT defined → all SYS_DBG/VBI_DBG macros
 *       expand to empty.
 *     - SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT is NOT defined → passive standby
 *       power paths are excluded from the compiled code.
 *     - SHIM_CONFIG_POWER_HELPER_SUPPORT is NOT defined → SHIMPower_ControlOutputs
 *       is called (stubbed to return OK in the test .cpp).
 *     - SHIM_CONFIG_XSYSTEM_MODE_HELPER_SUPPORT is NOT defined →
 *       SHIMInitializeXsystemMode() simply returns OK with no system calls.
 */

#ifndef HDI_CDI_SHIM_2_0_TEST_H
#define HDI_CDI_SHIM_2_0_TEST_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "core_4_0CommonMock.h"
#include "ucos_wrapCommonMock.h"
#include "GraphicsCommonMock.h"
#include "cdi_proxy/cdi_proxyCommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "hdidemux.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "hx_vcr.h"
#include "hdidrive.h"
#include "hdinvram.h"
#include "hdimodem.h"
#include "hdiusrio.h"
#include "hdisectn.h"
#include "hdicicam.h"
#include "hdicore.h"
#include "cdi_proxy.h"
#include "xdvbci.h"
#include "hdishim_demux.h"
#include "shim_init.h"

/* Global state variables under test (defined in shim_init.c) */
extern OPERATING_MODES f_operatingMode;
extern BOOLEAN         IsBoxWakupFromPstandbySuspend;
extern BOOLEAN         bInitStatus;

/* Primary HDI interface functions under test */
HDI_STATUS HDIInit(ULONG *self_test_result_p);
HDI_STATUS HDISetOperatingMode(OPERATING_MODES mode);

#ifdef __cplusplus
}
#endif

/* One of the production headers above (e.g. via apiscrmn.h, pulled in
 * transitively) does "#define FAIL 1", clobbering gtest's
 * "#define FAIL() GTEST_FAIL()" macro. Restore it so the ASSERT and EXPECT
 * machinery and any direct FAIL() calls in this test file work correctly. */
#ifdef FAIL
#undef FAIL
#endif
#define FAIL() GTEST_FAIL()

/*
 * MultiMock — inherits core_4_0, ucos_wrap, and Graphics mocks for external
 * dependency coverage.
 * HDI_CDI_SHIM_2_0 source files are compiled directly from src.mk.
 * HDI_CDI_SHIM_2_0CommonMock is NOT included — it mocks this component's own
 * APIs, which are provided by the compiled source.
 */
class ShimInitMultiMock : public Core_4_0CommonMock,
                          public ucos_wrapCommonMock,
                          public GraphicsCommonMock,
                          public cdi_proxyCommonMock
{
public:
    ShimInitMultiMock();
    virtual ~ShimInitMultiMock();
};

/*
 * Test fixture for HDI_CDI_SHIM_2_0 shim_init component.
 * shim_init.c is compiled as real code; external sub-system init functions
 * and power-control outputs are resolved via C stubs in HDI_CDI_SHIM_2_0Test.cpp.
 */
class ShimInitComponentTest : public EvoBaseFixture<ShimInitMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    /*
     * Get the OS mock object for setting up expectations.
     */
    ucos_wrapCommonMock& GetOSMock();
    cdi_proxyCommonMock& GetCDIProxyMock();
};

#endif /* HDI_CDI_SHIM_2_0_TEST_H */
