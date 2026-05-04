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
 * devicemanMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for deviceman API's. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef DEVICEMAN_MOCK_HEADER
#define DEVICEMAN_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original deviceman.h file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

#include "deviceman.h"
#include "xtv1_037.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class devicemanMock : public EvoModuleMock
{
public:
    virtual ~devicemanMock(){}

    /* Mock APIs for Module Initialization */
    MOCK_METHOD(XSTATUS, DEVICEMAN_Init, (), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_Shut, (), ());

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
    /* Mock APIs for PVR Path Management */
    MOCK_METHOD(char *, DEVICEMAN_GetPVRPath, (), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_SetPVRPath, (char *pvrpath), ());
#endif

    /* Mock APIs for Client Registration and Notification */
    MOCK_METHOD(XSTATUS, DEVICEMAN_SetDefaultNotifyCallback, (DEVICEMAN_NOTIFY_CALLBACK defaultNotifyFunc), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_RegisterClient, (XCHAR *clientName, XULONG notifyDevices, DEVICEMAN_NOTIFY_CALLBACK notifyFunc, void *clientData, DEVICEMAN_CLIENT_HANDLE *phClient), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_UnregisterClient, (DEVICEMAN_CLIENT_HANDLE hClient), ());

    /* Mock APIs for Client Power Save Management */
    MOCK_METHOD(XSTATUS, DEVICEMAN_SetClientPowerSave, (DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL isPowerSaving), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_GetClientPowerSave, (DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL *pIsPowerSaving), ());

    /* Mock APIs for Client Power Need Management */
    MOCK_METHOD(XSTATUS, DEVICEMAN_SetClientPowerNeed, (DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL isPowerNeeded), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_GetClientPowerNeed, (DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL *pIsPowerNeeded), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_IsOtherClientsNeedPower, (DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL *pIsLast), ());

    /* Mock APIs for Device Power Control */
    MOCK_METHOD(XSTATUS, DEVICEMAN_SetPowerControl, (DEVICEMAN_DEVICE device, XBOOL isPowerControl), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_GetPowerControl, (DEVICEMAN_DEVICE device, XBOOL *pIsPowerControl), ());

    /* Mock APIs for Device Power State Management */
    MOCK_METHOD(XSTATUS, DEVICEMAN_GetPowerSaveMode, (DEVICEMAN_DEVICE device, DEVICEMAN_POWER_SAVE *pPowerSaveMode), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_GetPowerState, (DEVICEMAN_DEVICE device, DEVICEMAN_POWER_STATE *pPowerState), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_WaitPowerState, (DEVICEMAN_DEVICE device, DEVICEMAN_POWER_STATE powerState), ());

    /* Mock APIs for Command Status Callback */
    MOCK_METHOD(XSTATUS, DEVICEMAN_CommandStatusCallback, (DEVICEMAN_CLIENT_HANDLE hClient, XUSHORT commandTag, DEVICEMAN_COMMAND_STATUS commandStatus), ());

    /* Mock APIs for Disk Timing Information */
    MOCK_METHOD(XSTATUS, DEVICEMAN_GetLastDiskSpinDownTime, (DEVICEMAN_DEVICE device, XTIME *last_disk_spin_down), ());
    MOCK_METHOD(XSTATUS, DEVICEMAN_GetLastHDDFormatTime, (DEVICEMAN_DEVICE device, XTIME *last_HDD_format_time), ());
};

#endif /* DEVICEMAN_MOCK_HEADER */