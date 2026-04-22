/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have ended into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * shim_hdmi.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 17-04-2026
 *
 * @brief Mock implementation for HDMI CEC L1 tests.
 *        Provides C-level stubs that delegate to the mock class for
 *        external dependencies of shim_hdmi.c, and simple stubs for
 *        platform functions not exercised by the CEC tests.
 */

#include "shim_hdmiMock.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Global variable stubs required by shim_hdmi.c but not provided
 * by other mock files in this test binary.
 */
BOOLEAN bInitStatus = FALSE;
OS_EVENT *driver_sync_sem = NULL;
OPERATING_MODES f_operatingMode = NORMAL_MODE;

/* DECODER_OUTPUT_CAPABILITY, USHORT, g_SHIM_reservedPorts */
USHORT g_SHIM_reservedPorts = 0U;

/*
 * gSPDIFDevice – extern SHIM_SPDIF_FORMATTER gSPDIFDevice[] in shim_hdmi.c.
 * Never accessed in CEC tests; oversized raw storage satisfies the linker.
 */
char gSPDIFDevice[4096];

/*
 * g_SHIM_decOpCaps – extern DECODER_OUTPUT_CAPABILITY in shim_hdmi.c.
 * Never accessed in CEC tests; oversized raw storage satisfies the linker.
 */
char g_SHIM_decOpCaps[4096];

/*
 * ioctl wrapper: called by cecWriteIoctl and SHIM_CECSendBroadcastPowerOnCommand
 * via the --wrap=ioctl linker option.
 */
int __wrap_ioctl(int fd, unsigned long request, void *arg)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().ioctl_mock(
                fd, request, arg));
}

/*
 * OSQPostToCore – used by SHIM_hdmiCEC_reportStandbyKeytoCore.
 */
OS_STATUS OSQPostToCore(ULONG event, void *payload, USHORT payload_size)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().OSQPostToCore(
                event, payload, payload_size));
}

/*
 * Platform functions called by shim_hdmi.c – delegated to mock class so
 * tests can observe or control them via EXPECT_CALL.
 */
OS_STATUS OSAddTask(void (*task)(void *pd), UBYTE priority,
                    ULONG *stack_start, USHORT stack_size)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().OSAddTask(
                task, priority, stack_start, stack_size));
}

HDI_STATUS COREReceivedEEDID(USHORT length, void *buffer)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().COREReceivedEEDID(
                length, buffer));
}

HDI_STATUS CORERequestEEDIDBufferXt(USHORT length, void **ppBuffer)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().CORERequestEEDIDBufferXt(
                length, ppBuffer));
}

HDI_STATUS HDIReserveHDPortXt(DEVICE_NO deviceNo, AV_PORT port,
                               BOOLEAN reserve)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().HDIReserveHDPortXt(
                deviceNo, port, reserve));
}

BOOLEAN SHIM_AV_Get_Decoder_Port_Status(AV_PORT port)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().SHIM_AV_Get_Decoder_Port_Status(
                port));
}

BOOLEAN SHIM_AV_Get_Port_Reserve_Status(AV_PORT port)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().SHIM_AV_Get_Port_Reserve_Status(
                port));
}

HDI_STATUS SHIM_BLENDER_GetHDBlenderID(uint8_t *pHDBlenderId_p)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().SHIM_BLENDER_GetHDBlenderID(
                pHDBlenderId_p));
}

void SHIM_GetBlenderDimension(uint8_t blenderId, void *dimension,
                               void *scanParam)
{
    GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().SHIM_GetBlenderDimension(
        blenderId, dimension, scanParam);
}

HDI_STATUS SHIM_PostDigitalAudioDelaytoCore(DIGITAL_AUDIO_OUTPUT output)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().SHIM_PostDigitalAudioDelaytoCore(
                output));
}

int proc_register_hndlr(void *p)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().proc_register_hndlr(p));
}

HDI_STATUS SHIM_HDMI_GetDeviceCapability(DEVICE_NO device_no,
                                          void *pCapability)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>().SHIM_HDMI_GetDeviceCapability(
                device_no, pCapability));
}

#ifdef __cplusplus
}
#endif
