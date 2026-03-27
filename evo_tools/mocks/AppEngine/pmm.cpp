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
 * pmm.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 16-03-2026
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
     for pmm.c file. It uses Unique class object to handle C to CPP call transition.
 */

#include "pmmMock.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Mock Function Implementation */

STATUS STORAGE_API_GetLastTunedChannel(
    NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    return (GetInstance<AppEngine_pmmMock>().
        STORAGE_API_GetLastTunedChannel(last_tuned_channel));
}

STATUS STORAGE_API_PutLastTunedChannel(
    NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    return (GetInstance<AppEngine_pmmMock>().
        STORAGE_API_PutLastTunedChannel(last_tuned_channel));
}

STATUS ENGAPIStorageSetLastTunedChannel(
    _in_ SERVICE_CHANNEL_NUM last_tuned_channel)
{
    return (GetInstance<AppEngine_pmmMock>().
        ENGAPIStorageSetLastTunedChannel(last_tuned_channel));
}

STATUS APIGetStartupOperatingMode(OPERATING_MODES *operating_mode)
{
    return (GetInstance<AppEngine_pmmMock>().
        APIGetStartupOperatingMode(operating_mode));
}

STATUS APISetSTBOperatingMode(OPERATING_MODES mode, ULONG timer)
{
    return (GetInstance<AppEngine_pmmMock>().
        APISetSTBOperatingMode(mode, timer));
}

STATUS SWDOWNLOAD_StandbyModeHanlder(OPERATING_MODES mode)
{
    return (GetInstance<AppEngine_pmmMock>().
        SWDOWNLOAD_StandbyModeHanlder(mode));
}

STATUS SWDOWNLOAD_GetSoftwareDownloadScheduleInfo(
    _out_ ULONG *start_time, _out_ BOOLEAN *is_valid)
{
    return (GetInstance<AppEngine_pmmMock>().
        SWDOWNLOAD_GetSoftwareDownloadScheduleInfo(start_time, is_valid));
}

STATUS ENGAPISWDownloadSetSoftwareDownloadState(
    _in_ ENG_SW_DWLD_STATE download_state)
{
    return (GetInstance<AppEngine_pmmMock>().
        ENGAPISWDownloadSetSoftwareDownloadState(download_state));
}

BOOLEAN CLIENT_IsSoftwareDownloadNotificationReq(void)
{
    return (GetInstance<AppEngine_pmmMock>().
        CLIENT_IsSoftwareDownloadNotificationReq());
}

ULONG OSTimeGet(void)
{
    return (GetInstance<AppEngine_pmmMock>().OSTimeGet());
}

STATUS Client_AutoStandRebootConfig(
    AUTO_STANDBY_REBOOT_CONFIG *standby_config_info)
{
    return (GetInstance<AppEngine_pmmMock>().
        Client_AutoStandRebootConfig(standby_config_info));
}

STATUS ENGAPIAutoStandbyGetAutoStandbyControl(
    _out_ PERSISTENT_AUTO_STANDBY_CONTROL *settings)
{
    return (GetInstance<AppEngine_pmmMock>().
        ENGAPIAutoStandbyGetAutoStandbyControl(settings));
}

STATUS ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod(
    _out_ BOOLEAN *in_range)
{
    return (GetInstance<AppEngine_pmmMock>().
        ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod(in_range));
}

BOOLEAN AutoStandby_IsBoxInAutoStandby(void)
{
    return (GetInstance<AppEngine_pmmMock>().AutoStandby_IsBoxInAutoStandby());
}

ULONG AutoStandby_GetAutoStandbyTimeDiff(void)
{
    return (GetInstance<AppEngine_pmmMock>().
        AutoStandby_GetAutoStandbyTimeDiff());
}

BOOLEAN AutoStandby_IsRandomTimeWithinOperatingPeriod(
    _in_ ULONG random_wait_time)
{
    return (GetInstance<AppEngine_pmmMock>().
        AutoStandby_IsRandomTimeWithinOperatingPeriod(random_wait_time));
}

ULONG CLIENT_GetThresholdTimeInStandbyToStartActivity(void)
{
    return (GetInstance<AppEngine_pmmMock>().
        CLIENT_GetThresholdTimeInStandbyToStartActivity());
}

ULONG CLIENT_GetPassiveStandbyWindow(void)
{
    return (GetInstance<AppEngine_pmmMock>().CLIENT_GetPassiveStandbyWindow());
}

BOOLEAN CLIENT_ConsiderReminderInStandby(void)
{
    return (GetInstance<AppEngine_pmmMock>().
        CLIENT_ConsiderReminderInStandby());
}

STATUS XTVCONTROL_GetRecordGuardTime(
    _in_ XTV_GUARD_TIME_TYPE guard_time_type, _out_ XLONG *duration)
{
    return (GetInstance<AppEngine_pmmMock>().
        XTVCONTROL_GetRecordGuardTime(guard_time_type, duration));
}

STATUS XTVEIM_GetNextXTVEventInfo(
    _in_ XTV_EVENT_FILTER *xtv_filter, _out_ BOOLEAN *event_found,
    _out_ ULONG *time_to_start)
{
    return (GetInstance<AppEngine_pmmMock>().
        XTVEIM_GetNextXTVEventInfo(xtv_filter, event_found, time_to_start));
}

XSTATUS XTVAPPINIT_GetXTVSystemState(_out_ XINIT_STATE *system_state)
{
    return (GetInstance<AppEngine_pmmMock>().XTVAPPINIT_GetXTVSystemState(system_state));
}

XSTATUS XTVSIM_SetClientPowerNeed(XBOOL power_required)
{
    return (GetInstance<AppEngine_pmmMock>().
        XTVSIM_SetClientPowerNeed(power_required));
}

#ifdef __cplusplus
}
#endif
