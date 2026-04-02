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
 * autostandbyMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 01-07-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
 *        for autostandby.c file. It covers functions that are called by autostandby.c
 *        but are not already wrapped by periodicrebootMock.h, commercialiconMock.h,
 *        or csprofileMock.h.
 *        Functions covered here:
 *          - PMMSetCEScheduleRebootEnabled (pmm.h)
 *          - Client_AutoStandRebootConfig (pmm.h / client_cfg.h)
 *          - ENGAPIStorageGetAutoStandbyControl (storage.h)
 *          - CLIENT_getActionDelayDuration (client_cfg.h)
 *          - ENGAPISystemGetClientRandomizedDelayDuration (system.h)
 *          - APIGetLocalNdsCurrentTime (apirtc.h)
 *          - CLIENT_GetSoftwareDownloadStandbyWaitTime (client_cfg.h)
 */

#ifndef AUTOSTANDBY_MOCK_HEADER
#define AUTOSTANDBY_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* Pull in the mocks that already wrap functions used by autostandby.c */
#include "periodicrebootMock.h"
#include "commercialiconMock.h"
#include "channelsegmentation/csprofileMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "device.h"
#include "hditype.h"
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apidld.h"
#include "apicontext.h"
#include "ucos.h"
#include "apirtc.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "system.h"
#include "appevent.h"
#include "storage.h"
#include "autostandby.h"
#include "pmm.h"

#ifdef UNIT_TEST
void ENGAPIAutoStandbyResetForTest(void);
#endif

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class AppEngine_autostandbyMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_autostandbyMock() {}

    /* PMM functions called by autostandby.c */
    MOCK_METHOD(STATUS, Client_AutoStandRebootConfig,
        (AUTO_STANDBY_REBOOT_CONFIG *standby_config_info), ());

    /* Storage function for reading autostandby NVRAM settings */
    MOCK_METHOD(STATUS, ENGAPIStorageGetAutoStandbyControl,
        (PERSISTENT_AUTO_STANDBY_CONTROL *auto_standby_control), ());
    MOCK_METHOD(STATUS, ENGAPIStorageSetAutoStandbyControl,
        (PERSISTENT_AUTO_STANDBY_CONTROL *auto_standby_control), ());

    /* APPBASE time validation used by ENGAPIAutoStandbyValidateSettings */
    MOCK_METHOD(BOOLEAN, APPBASE_IsValidTime, (USHORT hours), ());

    /* Client config: random delay duration */
    MOCK_METHOD(STATUS, CLIENT_getActionDelayDuration,
        (CLIENT_ID_FOR_RANDOM_DELAY client_id, uint32_t *delay_duration), ());
    MOCK_METHOD(ULONG, CLIENT_GetSoftwareDownloadStandbyWaitTime, (), ());

    /* System: randomized delay for auto standby */
    MOCK_METHOD(STATUS, ENGAPISystemGetClientRandomizedDelayDuration,
        (CLIENT_ID_FOR_RANDOM_DELAY client_id, uint32_t *delay), ());

    /* RTC: current time used in wait and operating-period checks */
    MOCK_METHOD(STATUS, APIGetLocalNdsCurrentTime,
        (NDS_TIME *current_time), ());
};

#endif /* AUTOSTANDBY_MOCK_HEADER */
