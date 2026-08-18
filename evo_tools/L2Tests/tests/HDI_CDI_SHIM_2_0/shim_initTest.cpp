/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */
#include "shim_initTest.h"

using namespace testing;

/* ============================================================
 * MultiMock implementation
 * ============================================================ */

HDI_CDI_SHIM_2_0MultiMock::HDI_CDI_SHIM_2_0MultiMock()
    : HDI_CDI_SHIM_2_0CommonMock(), cdi_proxyCommonMock() {}

HDI_CDI_SHIM_2_0MultiMock::~HDI_CDI_SHIM_2_0MultiMock() {}

/* ============================================================
 * Fixture implementation
 * ============================================================ */

HDI_CDI_SHIM_2_0CommonMock& HDI_CDI_SHIMComponentTest::GetSHIMMock()
{
    return GetInstance<HDI_CDI_SHIM_2_0MultiMock>();
}

cdi_proxyCommonMock& HDI_CDI_SHIMComponentTest::GetCDIProxyMock()
{
    return GetInstance<HDI_CDI_SHIM_2_0MultiMock>();
}

void HDI_CDI_SHIMComponentTest::SetUp()
{
    /* Reset any component globals */

    /* ============================================================
     * ARCHITECTURAL NOTE (CRITICAL FIX)
     *
     * Removed all direct IOCTL EXPECT_CALL statements because
     * IOCTLs are NOT function calls in real code. They are macro
     * constants passed to iCDIP_ioctl_wait/immediate().
     *
     * Real code path (shim_debug.c:675-701):
     *   ShimDebugIoctls(...) → iCDIP_ioctl_wait(fd, IOCTL_CONST, ...)
     *
     * To set expectations, match on request_type in CDI proxy mocks.
     * ============================================================ */

    /* ============================================================
     * CDI Proxy Default Expectations
     * ============================================================ */

    EXPECT_CALL(GetCDIProxyMock(), iCDIP_open(_, _))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_close(_))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_GetFD(_, _))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_ioctl_immediate(_, _, _))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_ioctl_wait(_, _, _))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_AddDeviceMonitor(_, _, _, _, _))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_RemoveDeviceMonitor(_))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_ActivateMonitor(_))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_DeActivateMonitor(_))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_GetEventStatus(_, _))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_WaitForEvent(_, _))
        .WillRepeatedly(Return(0));
}

void HDI_CDI_SHIMComponentTest::TearDown()
{
    /* Clean up test resources if needed */
}

/* ============================================================
 * CDI Proxy Helper Implementations
 * ============================================================ */

void HDI_CDI_SHIMComponentTest::ExpectCDIPOpen(const char* pathname, int flags, int return_fd)
{
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_open(pathname, flags))
        .Times(1)
        .WillOnce(Return(return_fd));
}

void HDI_CDI_SHIMComponentTest::ExpectCDIPClose(int h_device, int times, int returnValue)
{
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_close(h_device))
        .Times(times)
        .WillRepeatedly(Return(returnValue));
}

void HDI_CDI_SHIMComponentTest::ExpectCDIPGetFD(int h_device, int* device_fd, int returnValue)
{
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_GetFD(h_device, device_fd))
        .WillRepeatedly(Return(returnValue));
}

void HDI_CDI_SHIMComponentTest::ExpectCDIPIoctlImmediate(int request, int times, int returnValue)
{
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_ioctl_immediate(_, request, _))
        .Times(times)
        .WillRepeatedly(Return(returnValue));
}

void HDI_CDI_SHIMComponentTest::ExpectCDIPIoctlWait(int request, int times, int returnValue)
{
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_ioctl_wait(_, request, _))
        .Times(times)
        .WillRepeatedly(Return(returnValue));
}

void HDI_CDI_SHIMComponentTest::ExpectCDIPAddDeviceMonitor(int h_device, int times, int returnValue)
{
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_AddDeviceMonitor(h_device, _, _, _, _))
        .Times(times)
        .WillRepeatedly(Return(returnValue));
}

void HDI_CDI_SHIMComponentTest::ExpectCDIPRemoveDeviceMonitor(int h_device, int times, int returnValue)
{
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_RemoveDeviceMonitor(h_device))
        .Times(times)
        .WillRepeatedly(Return(returnValue));
}

void HDI_CDI_SHIMComponentTest::ExpectCDIPActivateMonitor(int h_device, int times, int returnValue)
{
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_ActivateMonitor(h_device))
        .Times(times)
        .WillRepeatedly(Return(returnValue));
}

void HDI_CDI_SHIMComponentTest::ExpectCDIPDeActivateMonitor(int h_device, int times, int returnValue)
{
    EXPECT_CALL(GetCDIProxyMock(), iCDIP_DeActivateMonitor(h_device))
        .Times(times)
        .WillRepeatedly(Return(returnValue));
}

/* ============================================================
 * Request-Type-Specific IOCTL Helpers
 *
 * REMOVED (2026-08-17): Previously had 70+ unused helper functions
 * (e.g., ExpectAudioDecoderConfigureEx3, ExpectVideoDecoderStart, etc.)
 * that discarded times/returnValue parameters, allowing tests to pass
 * without actually setting ioctl expectations.
 *
 * To set IOCTL expectations, use ExpectCDIPIoctlWait/ExpectCDIPIoctlImmediate
 * with the appropriate CDI request constants from HAL/CDI/include/*.h:
 *
 *   ExpectCDIPIoctlWait(AUDIO_DECODER_CONFIGURE_EX3, 1, 0);
 *   ExpectCDIPIoctlImmediate(VIDEO_DECODER_START, 1, 0);
 *
 * This ensures tests actually verify that the correct ioctls are issued.
 * ============================================================ */