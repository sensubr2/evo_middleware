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
 * EvoPlatform.cpp
 * ============================
 *
 * @Author - Sheetalkumar Surapur
 * @Created date - 21-04-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
 * for EvoPlatform.c file. It uses a unique class object to handle C to CPP call transition.
 */

#include "EvoPlatform_Mock.h"

extern "C" {

STATUS ENGAPISystemSetSTBOperatingMode(OPERATING_MODES operating_mode)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemSetSTBOperatingMode(operating_mode));
}
STATUS ENGAPISystemGetSTBOpertingMode(OPERATING_MODES *stbMode)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemGetSTBOpertingMode(stbMode));
}
void ENGAPICreateAutoHwTestFileAndReboot()
{
    (GetInstance<qt_glueEvoPlatformMock>().ENGAPICreateAutoHwTestFileAndReboot());
}
STATUS ENGAPIDiagnosticsGetFrontEndSignalInfo(TUNER_STATUS *tuner_stat,
                                              UBYTE *signal_strength, UBYTE *signal_margin, USHORT *cnr)
{
    return (GetInstance<qt_glueEvoPlatformMock>().
            ENGAPIDiagnosticsGetFrontEndSignalInfo(tuner_stat, signal_strength, signal_margin, cnr));
}
STATUS ENGAPIStorageGetLocaleControl(PERSISTENT_LOCALE_CONTROL* localeControl)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPIStorageGetLocaleControl(localeControl));
}
STATUS ENGAPIStorageSetLocaleControl(PERSISTENT_LOCALE_CONTROL* localeControl)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPIStorageSetLocaleControl(localeControl));
}
STATUS ENGAPIAutoStandbyGetAutoStandbyControl(PERSISTENT_AUTO_STANDBY_CONTROL *settings)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPIAutoStandbyGetAutoStandbyControl(settings));
}
STATUS ENGAPIAutoStandbySetAutoStandbyControl(PERSISTENT_AUTO_STANDBY_CONTROL *settings)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPIAutoStandbySetAutoStandbyControl(settings));
}
STATUS ENGAPISystemGetConnectivityState(int *connectivity_state)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemGetConnectivityState(connectivity_state));
}
STATUS ENGAPISystemGetMgwClientState(UBYTE *mgw_client_state)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemGetMgwClientState(mgw_client_state));
}
void ENGAPISystemResetSTB()
{
    (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemResetSTB());
}
void ENGAPISystemExitItvApp()
{
    (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemExitItvApp());
}
STATUS ENGAPISystemBleep(UBYTE duration)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemBleep(duration));
}
STATUS ENGAPISystemEnableGFXClients(BOOLEAN gfx_enable)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemEnableGFXClients(gfx_enable));
}
STATUS ENGAPISystemCloseAllMediaDevice()
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemCloseAllMediaDevice());
}
STATUS ENGAPISystemSwitchXSystemModeExternal()
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemSwitchXSystemModeExternal());
}
STATUS ENGAPISystemSwitchXSystemModeApp()
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemSwitchXSystemModeApp());
}
STATUS ENGAPISystemOpenAllMediaDevice()
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemOpenAllMediaDevice());
}
STATUS ENGAPISystemUIAnimSetVisible(BOOLEAN visibility)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemUIAnimSetVisible(visibility));
}
STATUS ENGAPISystemUIAnimDestroy()
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemUIAnimDestroy());
}
STATUS ENGAPISystemStartMonitoringSE()
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemStartMonitoringSE());
}
STATUS ENGAPISystemSecureNvramClear()
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemSecureNvramClear());
}
STATUS ENGAPISystemRegisterApplicationActiveStatus(BOOLEAN app_status)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemRegisterApplicationActiveStatus(app_status));
}
BOOLEAN ENGAPISystemIsTimeValid()
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemIsTimeValid());
}
STATUS ENGAPISystemRegisterBatteryStatus(BOOLEAN battery_status)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemRegisterBatteryStatus(battery_status));
}
STATUS ENGAPIMEDIAPLAYERReleaseAudioResources()
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPIMEDIAPLAYERReleaseAudioResources());
}
STATUS ENGAPIMEDIAPLAYERReacquireAudioResources()
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPIMEDIAPLAYERReacquireAudioResources());
}
STATUS ENGAPISystemRegisterVwsEventStatus(BOOLEAN vws_event_status)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemRegisterVwsEventStatus(vws_event_status));
}
STATUS ENGAPISystemSetSTBHouseholdId(const char* household_id)
{
    return (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemSetSTBHouseholdId(household_id));
}
void ENGAPISystemSetWaitingRoomIsDisplayedToUser(BOOLEAN is_displayed_to_user)
{
    (GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemSetWaitingRoomIsDisplayedToUser(is_displayed_to_user));
}
size_t strnlen_s(const char *str, size_t maxlen)
{
    return GetInstance<qt_glueEvoPlatformMock>().strnlen_s(str, maxlen);
}
errno_t strncmp_s(const char *str1, size_t len1, const char *str2, size_t len2, int *result)
{
    return GetInstance<qt_glueEvoPlatformMock>().strncmp_s(str1, len1, str2, len2, result);
}
STATUS ENGAPISystemUIAnimCreate()
{
    return GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemUIAnimCreate();
}
errno_t memset_s(void *dest, size_t destMax, int value, size_t count)
{
    return GetInstance<qt_glueEvoPlatformMock>().memset_s(dest, destMax, value, count);
}

errno_t memcpy_s(void *dest, size_t destMax, const void *src, size_t count)
{
    return GetInstance<qt_glueEvoPlatformMock>().memcpy_s(dest, destMax, src, count);
}
STATUS ENGAPISystemGetCommercialIconInfo(SYSTEM_COMMERCIAL_ICON_INFO *commercial_icon_info)
{
    return GetInstance<qt_glueEvoPlatformMock>().ENGAPISystemGetCommercialIconInfo(commercial_icon_info);
}
STATUS ENGAPIVideoguardReadCARegionBlockEx(UBYTE region_id, UBYTE *data, UBYTE region_size)
{
    return GetInstance<qt_glueEvoPlatformMock>().ENGAPIVideoguardReadCARegionBlockEx(region_id, data, region_size);
}
void ENGAPIDvbSimClearBroadcasterNetworkTuneTimer()
{
    GetInstance<qt_glueEvoPlatformMock>().ENGAPIDvbSimClearBroadcasterNetworkTuneTimer();
}
#ifdef FEATURE_AUTO_STANDBY_REBOOT
STATUS ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT reboot_action)
{
    return GetInstance<qt_glueEvoPlatformMock>().ENGAPIPMMControlCEScheduleReboot(reboot_action);
}
#endif /* FEATURE_AUTO_STANDBY_REBOOT */
}