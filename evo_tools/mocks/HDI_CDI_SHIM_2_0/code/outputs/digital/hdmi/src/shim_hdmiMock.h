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
 * shim_hdmiMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 17-04-2026
 *
 * @brief Mock header for HDMI CEC L1 tests.
 *        Provides mock class for external dependencies of shim_hdmi.c CEC functions:
 *        - OSQPostToCore (for SHIM_hdmiCEC_reportStandbyKeytoCore)
 *        - ioctl (for cecWriteIoctl in SHIM_hdmiCECOneTouchPlay /
 *                 SHIM_CECSendBroadcastPowerOnCommand)
 */

#ifndef SHIM_HDMI_MOCK_H
#define SHIM_HDMI_MOCK_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <stdarg.h>

/* Pull in the C types needed for the mocked functions */
#ifdef __cplusplus
extern "C" {
#endif

#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdievent.h"

#ifndef HDMI_FEATURE_CEC
#define HDMI_FEATURE_CEC (0x00000001U)
#endif

#ifndef HDMI_FEATURE_EXTENDED_CEC
#define HDMI_FEATURE_EXTENDED_CEC (0x00000800U)
#endif

/* CEC opcode constants (mirrors shim_hdmi.h defines) */
#ifndef HDMI_CEC_OPCODE_STANDBY
#define HDMI_CEC_OPCODE_STANDBY         0x36
#endif
#ifndef HDMI_CEC_OPCODE_IMAGE_VIEW_ON
#define HDMI_CEC_OPCODE_IMAGE_VIEW_ON   0x04
#endif
#ifndef HDMI_CEC_OPCODE_ACTIVE_SOURCE
#define HDMI_CEC_OPCODE_ACTIVE_SOURCE   0x82
#endif
#ifndef HDMI_CEC_OPCODE_INACTIVE_SOURCE
#define HDMI_CEC_OPCODE_INACTIVE_SOURCE 0x9D
#endif
#ifndef HDMI_CEC_OPCODE_ROUTING_CHANGE
#define HDMI_CEC_OPCODE_ROUTING_CHANGE 0x80
#endif
#ifndef HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE
#define HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE 0x85
#endif

/* Minimal SHIM_HDMI_CEC struct definition (mirrors shim_hdmi.h) */
#ifdef SHIM_HDMI_CEC_SUPPORT
typedef enum
{
    SHIM_HDMI_CEC_ENABLE,           /* Controls user policy for CEC master enable */
    SHIM_HDMI_CEC_ONE_TOUCH_ENABLE, /* Controls user policy for One Touch Play enable */
    SHIM_HDMI_CEC_UNDEFINED         /* Invalid / sentinel value */
} HDMI_CEC_CONTROL_TYPE;

typedef struct _hdmi_cec_
{
    BOOLEAN oneTouchPlay;              /* If feature one touch play is enabled */
    BOOLEAN standBy;                   /* If standby in/out scenarios are supported */
    BOOLEAN keyEvent;                  /* If key events are supported */
    BOOLEAN cecEnable;                 /* If cec feature enabled */
    BOOLEAN user_cec_enable;           /* User policy: set only by Engine via HDI */
    BOOLEAN user_one_touch_play_enable; /* User policy for One Touch Play: set only by Engine via HDI */
} SHIM_HDMI_CEC;
#endif /* SHIM_HDMI_CEC_SUPPORT */

/* Declare the public CEC functions under test */
extern HDI_STATUS SHIM_hdmiCECOneTouchPlay(BOOLEAN value);
extern HDI_STATUS SHIM_hdmiCEC_standby(BOOLEAN val);
extern HDI_STATUS SHIM_hdmiCEC_reportStandbyKeytoCore(void);
extern HDI_STATUS SHIM_CECSendBroadcastPowerOnCommand(void);
extern HDI_STATUS HDISHIM_HDMICEC_Control(HDMI_CEC_CONTROL_TYPE hdmi_cec_control_type,
                                          BOOLEAN hdmi_cec_control_state);

/* -----------------------------------------------------------------------
 * Test-only wrappers for SHIM_hdmiCEC_set_stream_path
 * (compiled only when SHIM_HDMI_L1_TEST is defined)
 * ----------------------------------------------------------------------- */
/* Set CEC fields in the internal g_Hdmi[0] device for use by
 * SHIM_hdmiCEC_set_stream_path_L1Test below. */
extern void SHIM_hdmi_TestSetupStreamPathCEC(uint8_t logical_addr,
                                              uint8_t phys_addr_byte0,
                                              uint8_t phys_addr_byte1);

/* Thin wrapper that calls SHIM_hdmiCEC_set_stream_path(&g_Hdmi[0]).
 * Allows L1 tests to exercise the function without needing the
 * full SHIM_HDMI_t type definition in the test/mock files. */
extern HDI_STATUS SHIM_hdmiCEC_set_stream_path_L1Test(void);

/* Thin wrapper that calls SHIM_hdmiCEC_request_active_source(&g_Hdmi[0]).
 * Allows L1 tests to exercise the function without needing the
 * full SHIM_HDMI_t type definition in the test/mock files. */
extern HDI_STATUS SHIM_hdmiCEC_request_active_source_L1Test(void);

/* Test-only accessor for setting HDMI device features */
extern void SHIM_hdmi_TestSetupCEC(uint32_t features);
extern void SHIM_hdmi_TestSetTvActiveSourceNotStb(BOOLEAN value);
extern void SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_L1Test(uint8_t opcode,
                                                          uint8_t message_length,
                                                          uint8_t new_path_msb,
                                                          uint8_t new_path_lsb,
                                                          uint8_t active_path_msb,
                                                          uint8_t active_path_lsb);
extern BOOLEAN SHIM_hdmi_TestGetTvActiveSourceNotStb_L1Test(void);
extern void SHIM_hdmi_TestSetRunningState(BOOLEAN running);
extern void SHIM_hdmi_TestSetConnectionState(BOOLEAN powered, BOOLEAN attached);
extern void SHIM_hdmi_TestSetReadyState(void);
extern HDI_STATUS SHIM_hdmi_TestHandleBootupStandbyCec(void);

/* Global CEC state (defined in shim_hdmi.c as a non-static global) */
extern SHIM_HDMI_CEC g_hdmicec;

#if defined(SHIM_HDMI_CEC_SUPPORT) && defined(SHIM_HDMI_CEC_DIAGNOSTICS)
typedef enum
{
    HDMI_CEC_DIAG_OPCODE_NONE,
    HDMI_CEC_DIAG_OPCODE_ACTIVE_SOURCE,
    HDMI_CEC_DIAG_OPCODE_INACTIVE_SOURCE,
    HDMI_CEC_DIAG_OPCODE_IMAGE_VIEW_ON,
    HDMI_CEC_DIAG_OPCODE_STANDBY,
    HDMI_CEC_DIAG_OPCODE_UNDEFINED
} HDMI_CEC_DIAG_OPCODE;

typedef enum
{
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS_NONE,
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT,
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS_HOST_UNREACHABLE,
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS_UNKNOWN
} HDMI_CEC_DIAG_WRITE_ERROR_STATUS;

#ifndef HDMI_CEC_DIAG_INFO_DEFINED
#define HDMI_CEC_DIAG_INFO_DEFINED
typedef struct hdmi_cec_diag_info {
    ULONG cec_opcode;
    ULONG cec_write_error_status;
} HDMI_CEC_DIAG_INFO;
#endif /* HDMI_CEC_DIAG_INFO_DEFINED */

extern HDI_STATUS HDISHIM_GetHDMICecDiagInfo(HDMI_CEC_DIAG_INFO* p_diag_info);
#endif /* defined(SHIM_HDMI_CEC_SUPPORT) && defined(SHIM_HDMI_CEC_DIAGNOSTICS) */

/* Declare __wrap_ioctl used via --wrap linker option */
extern int __wrap_ioctl(int fd, unsigned long request, void *arg);

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

/* Mock class for HDMI CEC external dependencies */
class HDI_CDI_SHIM_2_0_Shim_HdmiMock : public EvoModuleMock
{
public:
    virtual ~HDI_CDI_SHIM_2_0_Shim_HdmiMock() {}

    /* Mock for ioctl (routes via __wrap_ioctl with --wrap linker option) */
    MOCK_METHOD(int, ioctl_mock, (int fd, unsigned long request, void *arg), ());

    /* Mock for OSQPostToCore (used by SHIM_hdmiCEC_reportStandbyKeytoCore) */
    MOCK_METHOD(OS_STATUS, OSQPostToCore,
                (ULONG event, void *payload, USHORT payload_size), ());

    /* Mocks for platform functions linked by shim_hdmi.c */
    MOCK_METHOD(OS_STATUS, OSAddTask,
                (void (*task)(void *pd), UBYTE priority, ULONG *stack_start,
                 USHORT stack_size), ());
    MOCK_METHOD(HDI_STATUS, COREReceivedEEDID,
                (USHORT length, void *buffer), ());
    MOCK_METHOD(HDI_STATUS, CORERequestEEDIDBufferXt,
                (USHORT length, void **ppBuffer), ());
    MOCK_METHOD(HDI_STATUS, HDIReserveHDPortXt,
                (DEVICE_NO deviceNo, AV_PORT port, BOOLEAN reserve), ());
    MOCK_METHOD(BOOLEAN, SHIM_AV_Get_Decoder_Port_Status, (AV_PORT port), ());
    MOCK_METHOD(BOOLEAN, SHIM_AV_Get_Port_Reserve_Status, (AV_PORT port), ());
    MOCK_METHOD(HDI_STATUS, SHIM_BLENDER_GetHDBlenderID,
                (uint8_t *pHDBlenderId_p), ());
    MOCK_METHOD(void, SHIM_GetBlenderDimension,
                (uint8_t blenderId, void *dimension, void *scanParam), ());
    MOCK_METHOD(HDI_STATUS, SHIM_PostDigitalAudioDelaytoCore,
                (DIGITAL_AUDIO_OUTPUT output), ());
    MOCK_METHOD(int, proc_register_hndlr, (void *p), ());
    MOCK_METHOD(HDI_STATUS, SHIM_HDMI_GetDeviceCapability,
                (DEVICE_NO device_no, void *pCapability), ());
};

#endif /* SHIM_HDMI_MOCK_H */
