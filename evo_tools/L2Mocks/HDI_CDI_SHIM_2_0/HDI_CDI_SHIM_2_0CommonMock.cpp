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
 * HDI_CDI_SHIM_2_0CommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 08-01-2026
 *
 * @brief This file contains the Mock Class for GTest L2 Test cases
    for HDI_CDI_SHIM_2_0 HAL APIs. It uses Unique class object to handle C to CPP call transition.
 */

#include "HDI_CDI_SHIM_2_0CommonMock.h"

extern "C"
{

int HDIActivateFrontPanelLED(int type, uint8_t status)
{
    return GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIActivateFrontPanelLED(type, status);
}

HDI_STATUS HDIResetSTB()
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().HDIResetSTB());
}

char* GetHDI2CDI_ShimRcsId()
{
    return (GetInstance<HDI_CDI_SHIM_2_0CommonMock>().GetHDI2CDI_ShimRcsId());
}

} /* extern "C" */
