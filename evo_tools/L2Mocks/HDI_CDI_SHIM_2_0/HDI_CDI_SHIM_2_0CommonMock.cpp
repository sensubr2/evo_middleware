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
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIResetSTB());
}

char* GetHDI2CDI_ShimRcsId()
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().GetHDI2CDI_ShimRcsId());
}

__attribute__((weak)) HDI_STATUS HDISetDigitalAudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output, DIGITAL_AUDIO_SOURCES source)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDISetDigitalAudioSourceXt(decoder, output, source));
}

__attribute__((weak)) HDI_STATUS HDISetIEC958AudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_SOURCES source)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDISetIEC958AudioSourceXt(decoder, source));
}

__attribute__((weak)) HDI_STATUS HDIDisablePcrRecoveryXt(DEVICE_NO demux_device)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIDisablePcrRecoveryXt(demux_device));
}

__attribute__((weak)) HDI_STATUS HDIEnablePcrRecoveryXt(DEVICE_NO demux_device)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIEnablePcrRecoveryXt(demux_device));
}

__attribute__((weak)) HDI_STATUS HDISetAudioRouting(AUDIO_ROUTING routing_mode)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDISetAudioRouting(routing_mode));
}

__attribute__((weak)) HDI_STATUS HDIStopAudioXt(DEVICE_NO decoder)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIStopAudioXt(decoder));
}

__attribute__((weak)) HDI_STATUS HDIStartAudioXt(DEVICE_NO decoder)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIStartAudioXt(decoder));
}

__attribute__((weak)) HDI_STATUS HDIReleaseAudioResources(XCONNECTION xconn, BOOLEAN ms_audio_stop_needed, BOOLEAN *is_ms_audio_stop_done)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIReleaseAudioResources(xconn, ms_audio_stop_needed, is_ms_audio_stop_done));
}

__attribute__((weak)) HDI_STATUS HDISetDolbyDigitalOpMode(DOLBY_OP_MODE mode)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDISetDolbyDigitalOpMode(mode));
}

__attribute__((weak)) HDI_STATUS HDIReaquireAudioResources(XCONNECTION xconn, BOOLEAN ms_audio_start_needed)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIReaquireAudioResources(xconn, ms_audio_start_needed));
}

__attribute__((weak)) HDI_STATUS HDISHIM_SetDigitalAudioOutputPreference(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output_device, DIGITAL_AUDIO_USER_PREFERNCE output_preference)
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDISHIM_SetDigitalAudioOutputPreference(decoder, output_device, output_preference));
}

} /* extern "C" */
