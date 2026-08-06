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
 * HDI_CDI_SHIM_2_0CommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 08-01-2026
 *
 * @brief This file contains the Mock Class header file for GTest L2 Test cases
    for HDI_CDI_SHIM_2_0 HAL interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef HDI_CDI_SHIM_2_0_MOCK_HEADER
#define HDI_CDI_SHIM_2_0_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

#include "hditype.h"
#include "hdiaudio.h"
#include "hdidemux.h"
#include "hdivideo.h"
#include "hdishim_av.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class HDI_CDI_SHIM_2_0CommonMock : public EvoModuleMock
{
public:
    virtual ~HDI_CDI_SHIM_2_0CommonMock(){}

    /* Mock API for HDI functions */
    MOCK_METHOD(int, HDIActivateFrontPanelLED, (int type, uint8_t status), ());
    MOCK_METHOD(HDI_STATUS, HDIResetSTB, (), ());
    MOCK_METHOD(char*, GetHDI2CDI_ShimRcsId, (), ());

    /* Mock API for HDI audio/PCR functions */
    MOCK_METHOD(HDI_STATUS, HDISetDigitalAudioSourceXt, (DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output, DIGITAL_AUDIO_SOURCES source), ());
    MOCK_METHOD(HDI_STATUS, HDISetIEC958AudioSourceXt, (DEVICE_NO decoder, DIGITAL_AUDIO_SOURCES source), ());
    MOCK_METHOD(HDI_STATUS, HDIDisablePcrRecoveryXt, (DEVICE_NO demux_device), ());
    MOCK_METHOD(HDI_STATUS, HDIEnablePcrRecoveryXt, (DEVICE_NO demux_device), ());
    MOCK_METHOD(HDI_STATUS, HDISetAudioRouting, (AUDIO_ROUTING routing_mode), ());
    MOCK_METHOD(HDI_STATUS, HDIStopAudioXt, (DEVICE_NO decoder), ());
    MOCK_METHOD(HDI_STATUS, HDIStartAudioXt, (DEVICE_NO decoder), ());
    MOCK_METHOD(HDI_STATUS, HDIReleaseAudioResources, (XCONNECTION xconn, BOOLEAN ms_audio_stop_needed, BOOLEAN *is_ms_audio_stop_done), ());
    MOCK_METHOD(HDI_STATUS, HDISetDolbyDigitalOpMode, (DOLBY_OP_MODE mode), ());
    MOCK_METHOD(HDI_STATUS, HDIReaquireAudioResources, (XCONNECTION xconn, BOOLEAN ms_audio_start_needed), ());
    MOCK_METHOD(HDI_STATUS, HDISHIM_SetDigitalAudioOutputPreference, (DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output_device, DIGITAL_AUDIO_USER_PREFERNCE output_preference), ());
};

#endif // HDI_CDI_SHIM_2_0_MOCK_HEADER
