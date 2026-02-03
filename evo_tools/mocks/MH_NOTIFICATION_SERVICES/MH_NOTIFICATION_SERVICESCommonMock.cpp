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
 * MH_NOTIFICATION_SERVICESCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for MH_NOTIFICATION_SERVICES interfaces. It uses Unique class object to handle C to CPP call transition.
 */

#include "MH_NOTIFICATION_SERVICESCommonMock.h"

extern "C"
{

/* Mock Function Implementation - Settings Notification on Bootup */
void SETTINGS_TMS_NotifySettingsOnBootup(void)
{
    GetInstance<MH_NOTIFICATION_SERVICESCommonMock>().SETTINGS_TMS_NotifySettingsOnBootup();
}

/* Mock Function Implementation - CPE Configuration */
RNC_CFG_STAT RNC_CFG_SetCpeId(uint32_t cpe_id)
{
    return (GetInstance<MH_NOTIFICATION_SERVICESCommonMock>().RNC_CFG_SetCpeId(cpe_id));
}

} /* extern "C" */
