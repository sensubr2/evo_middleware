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
 * pmmMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 16-03-2026
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
     for pmm.c file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef PMM_MOCK_HEADER
#define PMM_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"
#include "periodicrebootMock.h"
#include "dvbsimMock.h"
#include "csprofileMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "autostandby.h"
#include "pmm.h"
#include "videoguard.h"
#include "swdownload.h"
#include "storage.h"
#include "xtvcontrol.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class AppEngine_pmmMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_pmmMock() {}

    /* Storage API mocks for pmm.c */
    MOCK_METHOD(STATUS, STORAGE_API_GetLastTunedChannel,
        (NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutLastTunedChannel,
        (NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel), ());
    MOCK_METHOD(STATUS, ENGAPIStorageSetLastTunedChannel,
        (SERVICE_CHANNEL_NUM last_tuned_channel), ());

    /* API operating mode mocks */
    MOCK_METHOD(STATUS, APIGetStartupOperatingMode,
        (OPERATING_MODES *operating_mode), ());
    MOCK_METHOD(STATUS, APISetSTBOperatingMode,
        (OPERATING_MODES mode, ULONG timer), ());

    /* Software download mocks */
    MOCK_METHOD(STATUS, SWDOWNLOAD_StandbyModeHanlder,
        (OPERATING_MODES mode), ());
    MOCK_METHOD(STATUS, SWDOWNLOAD_GetSoftwareDownloadScheduleInfo,
        (ULONG *start_time, BOOLEAN *is_valid), ());
    MOCK_METHOD(STATUS, ENGAPISWDownloadSetSoftwareDownloadState,
        (ENG_SW_DWLD_STATE download_state), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSoftwareDownloadNotificationReq, (), ());

    /* OS time mock */
    MOCK_METHOD(ULONG, OSTimeGet, (), ());

    /* Auto standby reboot config mock */
    MOCK_METHOD(STATUS, Client_AutoStandRebootConfig,
        (AUTO_STANDBY_REBOOT_CONFIG *standby_config_info), ());

    /* Auto standby mocks */
    MOCK_METHOD(STATUS, ENGAPIAutoStandbyGetAutoStandbyControl,
        (PERSISTENT_AUTO_STANDBY_CONTROL *settings), ());
    MOCK_METHOD(STATUS, ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod,
        (BOOLEAN *in_range), ());
    MOCK_METHOD(BOOLEAN, AutoStandby_IsBoxInAutoStandby, (), ());
    MOCK_METHOD(ULONG, AutoStandby_GetAutoStandbyTimeDiff, (), ());
    MOCK_METHOD(BOOLEAN, AutoStandby_IsRandomTimeWithinOperatingPeriod,
        (ULONG random_wait_time), ());

    /* Client config mocks */
    MOCK_METHOD(ULONG, CLIENT_GetThresholdTimeInStandbyToStartActivity,
        (), ());
    MOCK_METHOD(ULONG, CLIENT_GetPassiveStandbyWindow, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_ConsiderReminderInStandby, (), ());

    /* XTV control mocks */
    MOCK_METHOD(STATUS, XTVCONTROL_GetRecordGuardTime,
        (XTV_GUARD_TIME_TYPE guard_time_type, XLONG *duration), ());
    MOCK_METHOD(STATUS, XTVEIM_GetNextXTVEventInfo,
        (XTV_EVENT_FILTER *xtv_filter, BOOLEAN *event_found,
         ULONG *time_to_start), ());

    /* XTV appinit and xtvsim mocks */
    MOCK_METHOD(XSTATUS, XTVAPPINIT_GetXTVSystemState,
        (XINIT_STATE *system_state), ());
    MOCK_METHOD(XSTATUS, XTVSIM_SetClientPowerNeed,
        (XBOOL power_required), ());

};

#endif /* PMM_MOCK_HEADER */
