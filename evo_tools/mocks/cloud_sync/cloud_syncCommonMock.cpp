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
 * cloud_syncCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for cloudsync.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "cloudsyncMock.h"

extern "C" {

/* Mock Function Implementation */
SYSTEM_STATUS CLOUD_SYNC_Init(void)
{
    return (GetInstance<cloud_syncCommonMock>().CLOUD_SYNC_Init());
}
void CLOUD_SYNC_Term(void)
{
    GetInstance<cloud_syncCommonMock>().CLOUD_SYNC_Term();
}
void CLOUD_SYNC_PvrModeChanged(uint32_t new_mode)
{
    GetInstance<cloud_syncCommonMock>().CLOUD_SYNC_PvrModeChanged(new_mode);
}
void CLOUD_SYNC_NotifyFTIDone(void)
{
    GetInstance<cloud_syncCommonMock>().CLOUD_SYNC_NotifyFTIDone();
}
void CLOUD_SYNC_DeploymentModeSynced(void)
{
    GetInstance<cloud_sync_cloudsyncMock>().CLOUD_SYNC_DeploymentModeSynced();
}

}