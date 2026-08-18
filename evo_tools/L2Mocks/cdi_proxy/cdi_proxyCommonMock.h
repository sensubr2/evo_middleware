/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * CDI Proxy Mock Framework
 *
 * Provides GMock support for CDI proxy (iCDIP) functions that are
 * called by HDI_CDI_SHIM_2_0 and other components.
 *
 * The CDI proxy acts as a software layer between SHIM and actual
 * CDI hardware/drivers. Key responsibilities:
 * - Device open/close operations
 * - Request dispatch via ioctl_immediate/ioctl_wait
 * - File descriptor management
 * - Event monitoring and notification
 */

#ifndef CDI_PROXY_MOCK_HEADER
#define CDI_PROXY_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
/* CDI proxy type definitions would go here */

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class cdi_proxyCommonMock : public EvoModuleMock
{
public:
    virtual ~cdi_proxyCommonMock() {}

    /* ============================================================
     * Device Open/Close Operations
     *
     * These functions manage the lifecycle of CDI device connections.
     * The device_id parameter specifies which CDI device to operate on
     * (e.g., audio decoder 0, video decoder 1, etc.)
     * ============================================================ */

    MOCK_METHOD(int, iCDIP_open, (const char* pathname, int flags), ());
    MOCK_METHOD(int, iCDIP_close, (int h_device), ());

    /* ============================================================
     * File Descriptor Operations
     *
     * Retrieve the file descriptor associated with an opened CDI device.
     * Used internally by SHIM to maintain device handle mappings.
     * ============================================================ */

    MOCK_METHOD(int, iCDIP_GetFD, (int h_device, int* device_fd), ());

    /* ============================================================
     * Immediate IOCTL Dispatch (Synchronous)
     *
     * Sends IOCTL request and waits for immediate completion.
     * Dispatch by request_type enables per-request expectations.
     *
     * Request Types:
     *   - AUDIO_DECODER_xxx
     *   - VIDEO_DECODER_xxx
     *   - CLOCK_SYNC_xxx
     *   - REMUX_xxx
     *   - AUDIO_ENCODER_xxx
     *   - VIDEO_ENCODER_xxx
     *   - TRANSCODE_OUTPUT_xxx
     *   - MUXER_xxx
     * ============================================================ */

    MOCK_METHOD(int, iCDIP_ioctl_immediate, (int h_device, int request, void* data), ());

    /* ============================================================
     * Deferred IOCTL Dispatch (Asynchronous)
     *
     * Sends IOCTL request and provides event handle for async notification.
     * Dispatch by request_type enables per-request expectations.
     *
     * Request Types: (same as iCDIP_ioctl_immediate)
     * ============================================================ */

    MOCK_METHOD(int, iCDIP_ioctl_wait, (int h_device, int request, void* data), ());

    /* ============================================================
     * Event Monitoring and Notification
     *
     * Real CDI proxy device monitoring API (HAL/cdi_proxy/inc/cdi_proxy.h:232-294)
     * for registering event handlers, activating/deactivating monitors.
     * ============================================================ */

    MOCK_METHOD(int, iCDIP_AddDeviceMonitor, (int h_device, int events, void* p_user_data, uint32_t priority, void* handler), ());
    MOCK_METHOD(int, iCDIP_RemoveDeviceMonitor, (int h_device), ());
    MOCK_METHOD(int, iCDIP_ActivateMonitor, (int h_device), ());
    MOCK_METHOD(int, iCDIP_DeActivateMonitor, (int h_device), ());

    /* ============================================================
     * Event Status Query
     *
     * Check if an event has occurred or get event details.
     * ============================================================ */

    MOCK_METHOD(int, iCDIP_GetEventStatus, (int event_handle, void* status), ());
    MOCK_METHOD(int, iCDIP_WaitForEvent, (int event_handle, int timeout_ms), ());
    MOCK_METHOD(int, iCDIP_ResetEvent, (int h_device, int event_to_reset), ());

};

#endif /* CDI_PROXY_MOCK_HEADER */
