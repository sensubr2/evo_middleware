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
 * HDI_CDI_SHIM_2_0CommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 08-01-2026
 *
 * @brief This file contains the Mock Class for GTest L2 Test cases
    for HDI_CDI_SHIM_2_0 HAL APIs. It uses Unique class object to handle C to CPP call transition.
 */

#include "HDI_CDI_SHIM_2_0CommonMock.h"

extern "C"
{

int HDIActivateFrontPanelLED(int type, uint8_t status)
{
    return GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIActivateFrontPanelLED(type, status);
}

HDI_STATUS HDIResetSTB()
{
    return GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIResetSTB();
}

char* GetHDI2CDI_ShimRcsId()
{
    return GetInstance<HDI_CDI_SHIM_2_0CommonMock>().GetHDI2CDI_ShimRcsId();
}

/*
 * PUBLIC HDI C API BRIDGES (HAL/hdi4/INC/hdiaudio.h)
 *
 * These bridges allow tests to mock the public HDI audio functions.
 * The SHIM implements these and routes them to CDI proxy ioctl calls internally.
 */

HDI_STATUS HDIStartAudioXt(DEVICE_NO decoder)
{
    return GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIStartAudioXt(decoder);
}

HDI_STATUS HDIStopAudioXt(DEVICE_NO decoder)
{
    return GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIStopAudioXt(decoder);
}

HDI_STATUS HDISetAudioRouting(AUDIO_ROUTING routing_mode)
{
    return GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDISetAudioRouting(routing_mode);
}

HDI_STATUS HDISetIEC958AudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_SOURCES source)
{
    return GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDISetIEC958AudioSourceXt(decoder, source);
}

HDI_STATUS HDISetDigitalAudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output, DIGITAL_AUDIO_SOURCES source)
{
    return GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDISetDigitalAudioSourceXt(decoder, output, source);
}

HDI_STATUS HDIEnablePcrRecoveryXt(DEVICE_NO demux_device)
{
    return GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIEnablePcrRecoveryXt(demux_device);
}

} /* extern "C" */

/* ============================================================
 * ARCHITECTURAL NOTE (2026-08-17):
 *
 * Previously, this file contained 70+ bridge functions for IOCTL
 * operations, attempting to route them to MOCK_METHODs that didn't exist.
 *
 * These have been removed because:
 * 1. IOCTLs are macro constants, not function calls
 * 2. They are passed as request_type parameter to iCDIP_ioctl_wait/immediate()
 * 3. Mocks should intercept at the CDI proxy layer with request matching
 *
 * Public HDI C APIs (HDIStartAudioXt, HDIStopAudioXt, etc.) are now properly
 * mocked in the HDI_CDI_SHIM_2_0CommonMock class for shared component testing.
 *
 * See HDI_CDI_SHIM_2_0CommonMock.h and fixture helpers in shim_initTest.cpp
 * for the correct testing pattern.
 * ============================================================ */
