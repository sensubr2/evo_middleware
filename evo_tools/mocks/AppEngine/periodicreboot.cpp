/*
 * Copyright (c) Synamedia Limited 2024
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
 * periodicreboot.cpp
 * ============================
 *
 * @Author - Sajith Kumar
 * @Created date - 22-03-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for periodicreboot.c file. it uses Unique class object to handle C to CPP call transition.
 */

#include "periodicrebootMock.h"

/* Mock Function Implementation */
STATUS CLIENT_GetDefaultPeriodicRebootSettings(PERIODIC_REBOOT_SETTINGS *settings)
{
    return (GetInstance<AppEngine_periodicRebootMock>().CLIENT_GetDefaultPeriodicRebootSettings(settings));
}
void APIResetSTB()
{
    GetInstance<AppEngine_periodicRebootMock>().APIResetSTB();
}
STATUS TIMEUTIL_ClearTimer(TIMEUTIL_TIMER *timer)
{
    return (GetInstance<AppEngine_periodicRebootMock>().TIMEUTIL_ClearTimer(timer));
}
ULONG APPBASE_ConvertHoursToSeconds(USHORT hours)
{
    return (GetInstance<AppEngine_periodicRebootMock>().APPBASE_ConvertHoursToSeconds(hours));
}
STATUS STORAGE_API_GetPeriodicRebootInfo(_out_ STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    return (GetInstance<AppEngine_periodicRebootMock>().STORAGE_API_GetPeriodicRebootInfo(periodic_reboot_info));
}
STATUS STORAGE_API_PutPeriodicRebootInfo(_in_ STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    return (GetInstance<AppEngine_periodicRebootMock>().STORAGE_API_PutPeriodicRebootInfo(periodic_reboot_info));
}
USHORT CLIENT_GetInvalidPseudoChannelNumber(void)
{
    return (GetInstance<AppEngine_periodicRebootMock>().CLIENT_GetInvalidPseudoChannelNumber());
}
STATUS ENGAPIAppBaseGetCurrentUTCTimeAsLong(_out_ ULONG *ansi_time)
{
    return (GetInstance<AppEngine_periodicRebootMock>().ENGAPIAppBaseGetCurrentUTCTimeAsLong(ansi_time));
}
ULONG APPBASE_GetTimeFromBootup(void)
{
    return (GetInstance<AppEngine_periodicRebootMock>().APPBASE_GetTimeFromBootup());
}
BOOLEAN APPBASE_IsSystemTimeAvailable(void)
{
    return (GetInstance<AppEngine_periodicRebootMock>().APPBASE_IsSystemTimeAvailable());
}
STATUS ENGAPISystemGetSTBOpertingMode(OPERATING_MODES *stbMode)
{
    return (GetInstance<AppEngine_periodicRebootMock>().ENGAPISystemGetSTBOpertingMode(stbMode));
}
BOOLEAN APPBASE_IsBoxWithinOperatingPeriod(_in_ ULONG start_time, _in_ ULONG end_time)
{
    return (GetInstance<AppEngine_periodicRebootMock>().APPBASE_IsBoxWithinOperatingPeriod(start_time,end_time));
}
XSTATUS ENGAPIStreamStateGetCurrentDecoderInfo(XCONNECTION * xconnection, STREAM_TYPE * stream_type)
{
    return (GetInstance<AppEngine_periodicRebootMock>().ENGAPIStreamStateGetCurrentDecoderInfo(xconnection, stream_type));
}
XSTATUS ENGAPIStreamStateGetPlayPosition(_in_ XCONNECTION xconnection, _out_ LONG *position)
{
    return (GetInstance<AppEngine_periodicRebootMock>().ENGAPIStreamStateGetPlayPosition(xconnection, position));
}
STATUS ENGAPIStreamStateGetCurrentDecoderLocator(_out_ LOCATOR *locator)
{
    return (GetInstance<AppEngine_periodicRebootMock>().ENGAPIStreamStateGetCurrentDecoderLocator(locator));
}
XSTATUS ENGAPIXtvEimSetXTVLastPlaybackPosition (_in_ LOCATOR *event_locator,         XULONG last_playback_position)
{
    return (GetInstance<AppEngine_periodicRebootMock>().ENGAPIXtvEimSetXTVLastPlaybackPosition(event_locator, last_playback_position));
}
STATUS ENGAPISystemGetMuteState(_out_ BOOLEAN *is_mute)
{
    return (GetInstance<AppEngine_periodicRebootMock>().ENGAPISystemGetMuteState(is_mute));
}
STATUS ENGAPIStorageGetAudioVolume(_out_ USHORT *percentage_level)
{
    return (GetInstance<AppEngine_periodicRebootMock>().ENGAPIStorageGetAudioVolume(percentage_level));
}
STATUS APIGetTicksSinceLastKeyPress(ULONG *num_ticks)
{
    return (GetInstance<AppEngine_periodicRebootMock>().APIGetTicksSinceLastKeyPress(num_ticks));
}
STATUS XTVEIM_GetCurrentXTVEventInfo(XTV_EVENT_FILTER *xtv_filter, BOOLEAN *event_scheduled, _out_ ULONG *duration_to_start, ULONG *event_duration)
{
    return (GetInstance<AppEngine_periodicRebootMock>().XTVEIM_GetCurrentXTVEventInfo(xtv_filter, event_scheduled, duration_to_start, event_duration));
}
STATUS ENGAPIStorageGetBookedProgramAlertTime(  USHORT* booked_program_alert_time)
{
    return (GetInstance<AppEngine_periodicRebootMock>().ENGAPIStorageGetBookedProgramAlertTime(booked_program_alert_time));
}
void OSTimeDly(USHORT ticks)
{
    GetInstance<AppEngine_periodicRebootMock>().OSTimeDly(ticks);
}
STATUS TIMEUTIL_SetTimer(TIMEUTIL_TIMER *timer)
{
    return (GetInstance<AppEngine_periodicRebootMock>().TIMEUTIL_SetTimer(timer));
}
APPLICATION_TYPE ENGAPIStatesGetApplicationType(void)
{
    return (GetInstance<AppEngine_periodicRebootMock>().ENGAPIStatesGetApplicationType());
}
STATUS APISendSelfEvent (ULONG event, void *payload, int payload_length)
{
    return (GetInstance<AppEngine_periodicRebootMock>().APISendSelfEvent(event, payload, payload_length));
}
#ifdef FEATURE_AMS
STATUS AMSDATA_PostBootUpData(AMS_BOOTUP_DATA *bootup_data)
{
    return (GetInstance<AppEngine_periodicRebootMock>().AMSDATA_PostBootUpData(bootup_data));
}
#endif

#ifdef FEATURE_XTV_TWO_STEP_INIT
ENGINE_SYSTEM_STATE SYSTEM_GetEngineState(void)
{
    return (GetInstance<AppEngine_periodicRebootMock>().SYSTEM_GetEngineState());
}
#endif