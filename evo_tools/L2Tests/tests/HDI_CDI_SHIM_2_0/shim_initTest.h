/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Component Under Test: HDI_CDI_SHIM_2_0
 *
 * L2 Framework:
 *   All HDI_CDI_SHIM_2_0 source files are compiled directly.
 *   External dependencies (OS, Core API, etc.) are mocked via GMock.
 *   Device ioctl handlers are mocked via HDI_CDI_SHIM_2_0CommonMock.
 */

#ifndef SHIM_INIT_TEST_H
#define SHIM_INIT_TEST_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "HDI_CDI_SHIM_2_0/HDI_CDI_SHIM_2_0CommonMock.h"
#include "cdi_proxy/cdi_proxyCommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Component headers and prototypes */
#include "type.h"

#ifdef __cplusplus
}
#endif

using namespace testing;

/*
 * MultiMock — inherits all required external-dependency mocks.
 *
 * Composition:
 *   - HDI_CDI_SHIM_2_0CommonMock: All device IOCTLs (audio/video/tuner/display/etc.)
 *   - cdi_proxyCommonMock: CDI proxy operations (open/close/ioctl dispatch/events)
 */
class HDI_CDI_SHIM_2_0MultiMock : public HDI_CDI_SHIM_2_0CommonMock,
                                    public cdi_proxyCommonMock
{
public:
    HDI_CDI_SHIM_2_0MultiMock();
    virtual ~HDI_CDI_SHIM_2_0MultiMock();
};

/*
 * Test fixture.
 * SetUp installs ON_CALL defaults for ioctls so individual tests
 * only need to specify call-count expectations with Times(n).
 */
class HDI_CDI_SHIMComponentTest : public EvoBaseFixture<HDI_CDI_SHIM_2_0MultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

    HDI_CDI_SHIM_2_0CommonMock& GetSHIMMock();

    cdi_proxyCommonMock& GetCDIProxyMock();

    /* ============================================================
     * CDI Proxy Helper Methods
     * ============================================================ */

    void ExpectCDIPOpen(const char* pathname, int flags, int return_fd = 0);
    void ExpectCDIPClose(int h_device, int times, int returnValue = 0);
    void ExpectCDIPGetFD(int h_device, int* device_fd, int returnValue = 0);
    void ExpectCDIPIoctlImmediate(int request, int times, int returnValue = 0);
    void ExpectCDIPIoctlWait(int request, int times, int returnValue = 0);
    void ExpectCDIPAddDeviceMonitor(int h_device, int times, int returnValue = 0);
    void ExpectCDIPRemoveDeviceMonitor(int h_device, int times, int returnValue = 0);
    void ExpectCDIPActivateMonitor(int h_device, int times, int returnValue = 0);
    void ExpectCDIPDeActivateMonitor(int h_device, int times, int returnValue = 0);

};

#endif /* SHIM_INIT_TEST_H */
