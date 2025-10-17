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
#ifndef SHIM_SATELLITE_FE_MOCK_H
#define SHIM_SATELLITE_FE_MOCK_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Compiler flags for mock generation
#ifdef __cplusplus
extern "C" {
#endif
/* Below includes are needed as these are defined in original source files and used by 
    shim_satellite_fe.c */
#include "shim_fe_inc.h"
#include "shim_satellite_fe_inc.h"
#include "hdishim_pvr.h"
#include "hdishim_av.h"
#include "hdishim_demux.h"

// Add below declarations as these are not part of any header files.
extern HDI_STATUS SHIMRestartSatTunerDevices(void);

#ifdef __cplusplus
}
#endif
#include "EvoMockBase.h"

using namespace ::testing;

class HDI_CDI_SHIM_2_0_Shim_Satellite_feMock : public EvoModuleMock
{
public:
    virtual ~HDI_CDI_SHIM_2_0_Shim_Satellite_feMock(){}
    MOCK_METHOD(BOOLEAN, SHIM_IsDeviceInserted, (DEVICE_NO device_no, RF_FRONT_ENDS front_end), ());
    MOCK_METHOD(OS_STATUS, SHIM_TunerOSQPostToCore, (ULONG event, void *payload, USHORT payload_size), ());
    MOCK_METHOD(HDI_STATUS, SHIMAttachLNBInNormalMode, (), ());
    MOCK_METHOD(void, SHIMRestartLnbDevices, (), ());
    MOCK_METHOD(void, OSTimeDly, (USHORT ticks), ());
    MOCK_METHOD(int, TUNER_OPEN, (const char* device_path, int flags), ());
    MOCK_METHOD(int, TUNER_CLOSE, (int fd), ());
    MOCK_METHOD(int, TUNER_IOCTL, (int fd, unsigned long request, uint32_t * argp), ());
};

#endif // SHIM_SATELLITE_FE_MOCK_H
