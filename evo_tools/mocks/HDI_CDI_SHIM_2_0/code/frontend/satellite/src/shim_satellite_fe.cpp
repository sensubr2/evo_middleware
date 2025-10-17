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
*
*
* @Author - CoPilot
* @Created date - 13-10-2025
*
* @brief This file contains the Mocks for shim_satellite_fe.cpp Platform API's.
It uses Unique class object to handle C to CPP call transition.
*/

#include "shim_satellite_feMock.h"

#ifdef __cplusplus
extern "C" {
#endif

BOOLEAN SHIM_IsDeviceInserted ( DEVICE_NO device_no,RF_FRONT_ENDS front_end)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>().SHIM_IsDeviceInserted(device_no, front_end));
}

OS_STATUS SHIM_TunerOSQPostToCore(ULONG event, void *payload, USHORT payload_size)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>().SHIM_TunerOSQPostToCore(event, payload, payload_size));
}

HDI_STATUS SHIMAttachLNBInNormalMode()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>().SHIMAttachLNBInNormalMode());
}

void SHIMRestartLnbDevices()
{
    GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>().SHIMRestartLnbDevices();
}

void OSTimeDly(USHORT ticks)
{
    GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>().OSTimeDly(ticks);
}

int TUNER_OPEN(const char* device_path, int flags)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>().TUNER_OPEN(device_path, flags));
}

int TUNER_CLOSE(int fd)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>().TUNER_CLOSE(fd));
}

int TUNER_IOCTL(int fd, unsigned long request, uint32_t *argp)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_Satellite_feMock>().TUNER_IOCTL(fd, request, argp));
}

#ifdef __cplusplus
}
#endif
