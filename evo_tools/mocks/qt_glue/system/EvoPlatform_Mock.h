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
 * EvoPlatform_Mock.h
 * ============================
 *
 * @Author - Sheetalkumar Surapur
 * @Created date - 21-04-2025
 *
 * @brief This file contains the Mock Class header file for GTest L1 Test cases
 * for EvoPlatform.c file. It uses a unique class object to handle C to CPP call transition.
 */

#ifndef EVOPLATFORM_MOCK_HEADER
#define EVOPLATFORM_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <stdio.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"

#include "apiinit.h"
#include "apigui.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apidlddg.h"


/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* APP ENGINE INCLUDES */
#include "context.h"
#include "streamstate.h"
#include "storage.h"
#include "diagnostics.h"
#include "system.h"
#include "autostandby.h"
#include "pmm.h"
#include "locator.h"
#include "apicagen.h"
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#include "dvbsim.h"
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#include "preintottapp.h"
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */
#include "EvoPlatform.h"
#include "systemui_if.h"
#include <syslog.h>

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"

/* Define a macro for the actual file name */
#define COMMERCIAL_ICON_FILE_PATH "/mnt/flash/icon/commercialIcon.png"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class qt_glueEvoPlatformMock : public EvoModuleMock {
public:
    virtual ~qt_glueEvoPlatformMock() {}

    /* Mock methods for external functions */
    MOCK_METHOD(STATUS, ENGAPISystemSetSTBOperatingMode, (OPERATING_MODES operating_mode), ());
    MOCK_METHOD(STATUS, ENGAPISystemGetSTBOpertingMode, (OPERATING_MODES *stbMode), ());
    MOCK_METHOD(void, ENGAPICreateAutoHwTestFileAndReboot, (), ());
    MOCK_METHOD(STATUS, ENGAPIDiagnosticsGetFrontEndSignalInfo, (TUNER_STATUS *tuner_stat,
                     UBYTE *signal_strength, UBYTE *signal_margin, USHORT *cnr), ());
    MOCK_METHOD(STATUS, ENGAPIStorageGetLocaleControl, (PERSISTENT_LOCALE_CONTROL* localeControl), ());
    MOCK_METHOD(STATUS, ENGAPIStorageSetLocaleControl, (PERSISTENT_LOCALE_CONTROL* localeControl), ());
    MOCK_METHOD(STATUS, ENGAPIAutoStandbyGetAutoStandbyControl, (PERSISTENT_AUTO_STANDBY_CONTROL *settings), ());
    MOCK_METHOD(STATUS, ENGAPIAutoStandbySetAutoStandbyControl, (PERSISTENT_AUTO_STANDBY_CONTROL *settings), ());
    MOCK_METHOD(STATUS, ENGAPISystemGetConnectivityState, (int *connectivity_state), ());
    MOCK_METHOD(STATUS, ENGAPISystemGetMgwClientState, (UBYTE *mgw_client_state), ());
    MOCK_METHOD(void, ENGAPISystemResetSTB, (), ());
    MOCK_METHOD(void, ENGAPISystemExitItvApp, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemBleep, (UBYTE duration), ());
    MOCK_METHOD(STATUS, ENGAPISystemEnableGFXClients, (BOOLEAN gfx_enable), ());
    MOCK_METHOD(STATUS, ENGAPISystemCloseAllMediaDevice, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemSwitchXSystemModeExternal, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemSwitchXSystemModeApp, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemOpenAllMediaDevice, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemUIAnimSetVisible, (BOOLEAN visibility), ());
    MOCK_METHOD(STATUS, ENGAPISystemUIAnimDestroy, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemStartMonitoringSE, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemSecureNvramClear, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemRegisterApplicationActiveStatus, (BOOLEAN app_status), ());
    MOCK_METHOD(BOOLEAN, ENGAPISystemIsTimeValid, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemRegisterBatteryStatus, (BOOLEAN battery_status), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERReleaseAudioResources, (), ());
    MOCK_METHOD(STATUS, ENGAPIMEDIAPLAYERReacquireAudioResources, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemRegisterVwsEventStatus, (BOOLEAN vws_event_status), ());
    MOCK_METHOD(STATUS, ENGAPISystemSetSTBHouseholdId, (const char* household_id), ());
    MOCK_METHOD(void, ENGAPISystemSetWaitingRoomIsDisplayedToUser, (BOOLEAN is_displayed_to_user), ());
    MOCK_METHOD(size_t, strnlen_s, (const char *str, size_t maxlen), ());
    MOCK_METHOD(errno_t, strncmp_s, (const char *str1, size_t len1, const char *str2, size_t len2, int *result), ());
    MOCK_METHOD(STATUS, ENGAPISystemUIAnimCreate, (), ());
    MOCK_METHOD(errno_t, memset_s, (void *dest, size_t destMax, int value, size_t count), ());
    MOCK_METHOD(errno_t, memcpy_s, (void *dest, size_t destMax, const void *src, size_t count), ());
    MOCK_METHOD(STATUS, ENGAPISystemGetCommercialIconInfo, (SYSTEM_COMMERCIAL_ICON_INFO *commercial_icon_info), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardReadCARegionBlockEx, (UBYTE region_id, UBYTE *data, UBYTE region_size), ());
    MOCK_METHOD(void, ENGAPIDvbSimClearBroadcasterNetworkTuneTimer, (), ());
#ifdef FEATURE_AUTO_STANDBY_REBOOT
    MOCK_METHOD(STATUS, ENGAPIPMMControlCEScheduleReboot, (CE_SCHEDULE_REBOOT reboot_action), ());
#endif /* FEATURE_AUTO_STANDBY_REBOOT */
};

#endif /* EVOPLATFORM_MOCK_HEADER */