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
 * devicemanMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for deviceman API's. It uses Unique class object to handle C to CPP call transition.
 */

#include "devicemanCommonMock.h"

extern "C" {

/* Mock Function Implementation for Module Initialization */
XSTATUS DEVICEMAN_Init(void)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_Init());
}

XSTATUS DEVICEMAN_Shut(void)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_Shut());
}

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
/* Mock Function Implementation for PVR Path Management */
char * DEVICEMAN_GetPVRPath(void)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_GetPVRPath());
}

XSTATUS DEVICEMAN_SetPVRPath(char *pvrpath)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_SetPVRPath(pvrpath));
}
#endif

/* Mock Function Implementation for Client Registration and Notification */
XSTATUS DEVICEMAN_SetDefaultNotifyCallback(DEVICEMAN_NOTIFY_CALLBACK defaultNotifyFunc)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_SetDefaultNotifyCallback(defaultNotifyFunc));
}

XSTATUS DEVICEMAN_RegisterClient(XCHAR *clientName, XULONG notifyDevices, DEVICEMAN_NOTIFY_CALLBACK notifyFunc, void *clientData, DEVICEMAN_CLIENT_HANDLE *phClient)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_RegisterClient(clientName, notifyDevices, notifyFunc, clientData, phClient));
}

XSTATUS DEVICEMAN_UnregisterClient(DEVICEMAN_CLIENT_HANDLE hClient)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_UnregisterClient(hClient));
}

/* Mock Function Implementation for Client Power Save Management */
XSTATUS DEVICEMAN_SetClientPowerSave(DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL isPowerSaving)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_SetClientPowerSave(hClient, device, isPowerSaving));
}

XSTATUS DEVICEMAN_GetClientPowerSave(DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL *pIsPowerSaving)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_GetClientPowerSave(hClient, device, pIsPowerSaving));
}

/* Mock Function Implementation for Client Power Need Management */
XSTATUS DEVICEMAN_SetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL isPowerNeeded)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_SetClientPowerNeed(hClient, device, isPowerNeeded));
}

XSTATUS DEVICEMAN_GetClientPowerNeed(DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL *pIsPowerNeeded)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_GetClientPowerNeed(hClient, device, pIsPowerNeeded));
}

XSTATUS DEVICEMAN_IsOtherClientsNeedPower(DEVICEMAN_CLIENT_HANDLE hClient, DEVICEMAN_DEVICE device, XBOOL *pIsLast)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_IsOtherClientsNeedPower(hClient, device, pIsLast));
}

/* Mock Function Implementation for Device Power Control */
XSTATUS DEVICEMAN_SetPowerControl(DEVICEMAN_DEVICE device, XBOOL isPowerControl)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_SetPowerControl(device, isPowerControl));
}

XSTATUS DEVICEMAN_GetPowerControl(DEVICEMAN_DEVICE device, XBOOL *pIsPowerControl)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_GetPowerControl(device, pIsPowerControl));
}

/* Mock Function Implementation for Device Power State Management */
XSTATUS DEVICEMAN_GetPowerSaveMode(DEVICEMAN_DEVICE device, DEVICEMAN_POWER_SAVE *pPowerSaveMode)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_GetPowerSaveMode(device, pPowerSaveMode));
}

XSTATUS DEVICEMAN_GetPowerState(DEVICEMAN_DEVICE device, DEVICEMAN_POWER_STATE *pPowerState)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_GetPowerState(device, pPowerState));
}

XSTATUS DEVICEMAN_WaitPowerState(DEVICEMAN_DEVICE device, DEVICEMAN_POWER_STATE powerState)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_WaitPowerState(device, powerState));
}

/* Mock Function Implementation for Command Status Callback */
XSTATUS DEVICEMAN_CommandStatusCallback(DEVICEMAN_CLIENT_HANDLE hClient, XUSHORT commandTag, DEVICEMAN_COMMAND_STATUS commandStatus)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_CommandStatusCallback(hClient, commandTag, commandStatus));
}

/* Mock Function Implementation for Disk Timing Information */
XSTATUS DEVICEMAN_GetLastDiskSpinDownTime(DEVICEMAN_DEVICE device, XTIME *last_disk_spin_down)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_GetLastDiskSpinDownTime(device, last_disk_spin_down));
}

XSTATUS DEVICEMAN_GetLastHDDFormatTime(DEVICEMAN_DEVICE device, XTIME *last_HDD_format_time)
{
    return (GetInstance<devicemanMock>().DEVICEMAN_GetLastHDDFormatTime(device, last_HDD_format_time));
}

}