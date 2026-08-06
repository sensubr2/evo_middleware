/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * HDI_CDI_SHIM_2_0 L2 component test implementation.
 * MultiMock, fixture, linker stubs, and test cases for the shim_init
 * module (HDIInit, HDISetOperatingMode, f_operatingMode,
 * IsBoxWakupFromPstandbySuspend).
 */

#include "HDI_CDI_SHIM_2_0Test.h"
#include <cstring>

using namespace testing;

/* ============================================================ */
/* MultiMock implementation                                      */
/* ============================================================ */

ShimInitMultiMock::ShimInitMultiMock()
    : Core_4_0CommonMock(),
      ucos_wrapCommonMock() {}

ShimInitMultiMock::~ShimInitMultiMock() {}

/* ============================================================ */
/* Fixture implementation                                        */
/* ============================================================ */

ucos_wrapCommonMock& ShimInitComponentTest::GetOSMock()
{
    return GetInstance<ShimInitMultiMock>();
}

void ShimInitComponentTest::SetUp()
{
    /* Reset component state before each test */
    f_operatingMode             = NORMAL_MODE;
    IsBoxWakupFromPstandbySuspend = FALSE;
    bInitStatus                 = FALSE;

    /* Default OS semaphore expectations: OSSemPend sets err=OS_NO_ERR so that
     * ENTER_PROTECTED_REGION guards inside the SHIM code can proceed correctly.
     * OSSemPost and OSSemCreate return non-null dummy handles so init paths that
     * treat a NULL semaphore as a hard failure (e.g. SHIMInitializeAudioDecoder,
     * SHIMInitializeVideoDecoder) can proceed past creation. */
    EXPECT_CALL(GetOSMock(), OSSemPend(_, _, _))
        .WillRepeatedly(DoAll(SetArgPointee<2>(OS_NO_ERR)));
    EXPECT_CALL(GetOSMock(), OSSemPost(_))
        .WillRepeatedly(Return(OS_NO_ERR));
    EXPECT_CALL(GetOSMock(), OSSemCreate(_))
        .WillRepeatedly(Return(&g_ucosWrapDummyEvent));

    /* Default OS queue/task expectations for expanded source scope */
    EXPECT_CALL(GetOSMock(), OSQCreate(_, _))
        .WillRepeatedly(Return(&g_ucosWrapDummyEvent));
    EXPECT_CALL(GetOSMock(), OSQPend(_, _, _))
        .WillRepeatedly(Return(nullptr));
    EXPECT_CALL(GetOSMock(), OSQPost(_, _, _, _, _))
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetOSMock(), OSQPostToCore(_, _, _))
        .WillRepeatedly(Return(OS_NO_ERR));
    EXPECT_CALL(GetOSMock(), OSQPostPayload(_, _, _, _))
        .WillRepeatedly(Return(OS_NO_ERR));
    EXPECT_CALL(GetOSMock(), OSGetTaskID())
        .WillRepeatedly(Return(0));
    EXPECT_CALL(GetOSMock(), OSFreeMsgBuffer(_))
        .WillRepeatedly(Return());
    EXPECT_CALL(GetOSMock(), OSGetMsgBuffer(_, _))
        .WillRepeatedly(Return(nullptr));
    EXPECT_CALL(GetOSMock(), OSAddTask(_, _, _, _))
        .WillRepeatedly(Return(OS_NO_ERR));
    EXPECT_CALL(GetOSMock(), OSTimeDly(_))
        .WillRepeatedly(Return());
    EXPECT_CALL(GetOSMock(), OSTimeGet())
        .WillRepeatedly(Return(0));
}

void ShimInitComponentTest::TearDown() {}

/* ============================================================ */
/* Test cases                                                    */
/* ============================================================ */

/*
 * HDIInit — null self_test_result_p guard
 * The function returns PARAMETER_ERROR immediately without calling any
 * external sub-system init function.
 */
TEST_F(ShimInitComponentTest, HDIInit_NullParamTestNegative)
{
    HDI_STATUS ret = HDIInit(NULL);

    EXPECT_EQ(ret, PARAMETER_ERROR);
}

/*
 * HDIInit — valid pointer, all sub-init stubs return OK
 * Verifies that HDIInit runs to completion and sets f_operatingMode to
 * STANDBY_MODE. In the L2 environment CDI devices are not available
 * (POSIX open() on device paths fails), so sub-init functions return NOT_OK
 * and HDIInit returns NOT_OK. The SHIM still sets f_operatingMode = STANDBY_MODE.
 */
TEST_F(ShimInitComponentTest, HDIInit_ValidInitTestPositive)
{
    ULONG self_test_result = 0;

    HDI_STATUS ret = HDIInit(&self_test_result);

    EXPECT_EQ(ret, NOT_OK);
    EXPECT_EQ(f_operatingMode, STANDBY_MODE);
}

/*
 * HDISetOperatingMode — NORMAL_MODE
 * Verifies that f_operatingMode is updated to NORMAL_MODE.
 * In the L2 environment, opening CDI audio/video output devices via POSIX
 * open() fails, so SHIMPower_ControlOutputs returns NOT_OK.
 */
TEST_F(ShimInitComponentTest, HDISetOperatingMode_NormalModeTestPositive)
{
    HDI_STATUS ret = HDISetOperatingMode(NORMAL_MODE);

    EXPECT_EQ(ret, NOT_OK);
    EXPECT_EQ(f_operatingMode, NORMAL_MODE);
}

/*
 * HDISetOperatingMode — STANDBY_MODE
 * Verifies that f_operatingMode is updated to STANDBY_MODE and OK is returned.
 * The STANDBY close-device path does not require device opens (fds are already -1),
 * so SHIMPower_ControlOutputs returns OK in the L2 environment.
 */
TEST_F(ShimInitComponentTest, HDISetOperatingMode_StandbyModeTestPositive)
{
    HDI_STATUS ret = HDISetOperatingMode(STANDBY_MODE);

    EXPECT_EQ(ret, OK);
    EXPECT_EQ(f_operatingMode, STANDBY_MODE);
}

/*
 * HDISetOperatingMode — PASSIVE_STANDBY_MODE
 * Verifies that IsBoxWakupFromPstandbySuspend is set to TRUE.
 * In the L2 environment SHIMPower_ControlOutputs returns NOT_OK because
 * AOSetOpMode returns PARAMETER_ERROR for the PASSIVE_STANDBY_MODE default case.
 */
TEST_F(ShimInitComponentTest, HDISetOperatingMode_PassiveStandbyModeTestPositive)
{
    IsBoxWakupFromPstandbySuspend = FALSE;

    HDI_STATUS ret = HDISetOperatingMode(PASSIVE_STANDBY_MODE);

    EXPECT_EQ(ret, NOT_OK);
    EXPECT_EQ(IsBoxWakupFromPstandbySuspend, TRUE);
}

/*
 * HDISetOperatingMode — SHUTDOWN_MODE
 * Verifies that HDISetOperatingMode handles SHUTDOWN_MODE.
 * Without SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT, the SHUTDOWN_MODE case body
 * is empty (bare break) — f_operatingMode is NOT updated. SHIMPower_ControlOutputs
 * is called with the pre-call f_operatingMode (NORMAL_MODE from SetUp), which
 * fails in the L2 environment because CDI audio device opens fail.
 */
TEST_F(ShimInitComponentTest, HDISetOperatingMode_ShutdownModeTestPositive)
{
    HDI_STATUS ret = HDISetOperatingMode(SHUTDOWN_MODE);

    EXPECT_EQ(ret, NOT_OK);
    EXPECT_EQ(f_operatingMode, NORMAL_MODE);
}

/*
 * HDISetOperatingMode — invalid mode
 * Verifies that an unrecognised mode value returns PARAMETER_ERROR without
 * modifying f_operatingMode.
 */
TEST_F(ShimInitComponentTest, HDISetOperatingMode_InvalidModeTestNegative)
{
    OPERATING_MODES invalid_mode = (OPERATING_MODES)99;
    f_operatingMode = STANDBY_MODE;

    HDI_STATUS ret = HDISetOperatingMode(invalid_mode);

    EXPECT_EQ(ret, PARAMETER_ERROR);
    EXPECT_EQ(f_operatingMode, STANDBY_MODE);
}

/* ============================================================ */
/* Linker-resolution stubs                                       */
/*                                                               */
/* These stubs resolve EXTERNAL symbols only — symbols from      */
/* outside the component (CDI proxy, CDI device layer, Core      */
/* callbacks, DVBCI, and platform math helpers).                 */
/* All component-internal functions are compiled from src.mk —   */
/* do NOT stub them here.                                        */
/* ============================================================ */

extern "C" {

/* --- CDI proxy / CDI layer (external to component) --- */
void CDIP_Init(void) {}

/* --- CDI proxy device API (iCDIP_*) --- */
int iCDIP_open(const char *pathname, int flags) { (void)pathname; (void)flags; return 1; }
int iCDIP_close(int h_device) { (void)h_device; return 0; }
int iCDIP_ioctl_immediate(int h_device, int request, void *data) { (void)h_device; (void)request; (void)data; return 0; }
int iCDIP_ioctl_wait(int h_device, int request, void *data) { (void)h_device; (void)request; (void)data; return 0; }
int iCDIP_GetFD(int h_device, int *device_fd) { (void)h_device; if (device_fd) { *device_fd = -1; } return 0; }
int iCDIP_AddDeviceMonitor(int h_device, int events, void *p_user_data,
                            const uint32_t priority, fp_DEVICE_EVENT_HANDLER handler)
{
    (void)h_device; (void)events; (void)p_user_data; (void)priority; (void)handler; return 0;
}
int iCDIP_ActivateMonitor(int h_device) { (void)h_device; return 0; }
int iCDIP_ResetEvent(int h_device, int event_to_reset) { (void)h_device; (void)event_to_reset; return 0; }

/* --- DVBCI external library (xdvbci_*) --- */
int32_t xdvbci_initialise(const int priority) { (void)priority; return 0; }
void xdvbci_open(DeviceName device, const uint32_t slot, int32_t *slot_handle)
{
    (void)device; (void)slot; (void)slot_handle;
}
void xdvbci_bypass_controller(DeviceName device, const int32_t control)
{
    (void)device; (void)control;
}
void xdvbci_reset_command_interface(const int32_t slot_handle) { (void)slot_handle; }
void xdvbci_subscribe_events(const int32_t slot_handle, const uint32_t events)
{
    (void)slot_handle; (void)events;
}
int32_t xdvbci_poll(XDVBCIEvent *event, const int timeout)
{
    (void)event; (void)timeout; return 0;
}
int32_t xdvbci_session_accept(const int32_t slot_handle, const int32_t session_handle,
                               const uint8_t decision)
{
    (void)slot_handle; (void)session_handle; (void)decision; return 0;
}
int32_t xdvbci_apdu_send(const int32_t slot_handle, const int32_t session_handle,
                          const int32_t length, const uint8_t *data)
{
    (void)slot_handle; (void)session_handle; (void)length; (void)data; return 0;
}
int32_t xdvbci_apdu_receive(const int32_t slot_handle, int32_t *session_handle,
                             int32_t *length, uint8_t *data)
{
    (void)slot_handle; (void)session_handle; (void)length; (void)data; return 0;
}

/* --- XTV 64-bit math helpers --- */
XBOOL64 XI64GE(const XI64 *ptarget, const XI64 *porigin) { (void)ptarget; (void)porigin; return XFALSE; }
void XI64SetLong(XI64 *ptarget, XLONG high, XULONG low)
{
    (void)ptarget; (void)high; (void)low;
}

/* --- driver_sync_sem global (defined in CDI proxy / ucos_opt, not in SHIM) --- */
OS_EVENT *driver_sync_sem = NULL;

} /* extern "C" */
