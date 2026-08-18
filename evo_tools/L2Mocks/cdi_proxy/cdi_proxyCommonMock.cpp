/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */
#include "cdi_proxyCommonMock.h"

extern "C"
{

/* ============================================================
 * Device Open/Close Bridges
 * ============================================================ */

int iCDIP_open(const char* pathname, int flags)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_open(pathname, flags);
}

int iCDIP_close(int h_device)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_close(h_device);
}

/* ============================================================
 * File Descriptor Operation Bridge
 * ============================================================ */

int iCDIP_GetFD(int h_device, int* device_fd)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_GetFD(h_device, device_fd);
}

/* ============================================================
 * IOCTL Dispatch Bridges
 *
 * These bridges forward ioctl calls to the mock, which dispatches
 * by request_type. This enables tests to set per-request expectations.
 * ============================================================ */

int iCDIP_ioctl_immediate(int h_device, int request, void* data)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_ioctl_immediate(h_device, request, data);
}

int iCDIP_ioctl_wait(int h_device, int request, void* data)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_ioctl_wait(h_device, request, data);
}

/* ============================================================
 * Event Monitoring Bridges
 *
 * Real CDI proxy device monitoring API bridges matching the actual
 * interface in HAL/cdi_proxy/inc/cdi_proxy.h:232-294
 * ============================================================ */

int iCDIP_AddDeviceMonitor(int h_device, int events, void* p_user_data, uint32_t priority, void* handler)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_AddDeviceMonitor(h_device, events, p_user_data, priority, handler);
}

int iCDIP_RemoveDeviceMonitor(int h_device)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_RemoveDeviceMonitor(h_device);
}

int iCDIP_ActivateMonitor(int h_device)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_ActivateMonitor(h_device);
}

int iCDIP_DeActivateMonitor(int h_device)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_DeActivateMonitor(h_device);
}

/* ============================================================
 * Event Status Query Bridges
 * ============================================================ */

int iCDIP_GetEventStatus(int event_handle, void* status)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_GetEventStatus(event_handle, status);
}

int iCDIP_WaitForEvent(int event_handle, int timeout_ms)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_WaitForEvent(event_handle, timeout_ms);
}

int iCDIP_ResetEvent(int h_device, int event_to_reset)
{
    return GetInstance<cdi_proxyCommonMock>().iCDIP_ResetEvent(h_device, event_to_reset);
}

} /* extern "C" */
