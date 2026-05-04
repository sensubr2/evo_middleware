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
 * GIRGIT_MANAGERCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for GIRGIT_MANAGER module. It uses Unique class object to handle C to CPP call transition.
 */

#include "GIRGIT_MANAGERCommonMock.h"

extern "C" {

/* Mock Function Implementation - Initialization */
GiM_STATUS GIRGITMANAGER_Init()
{
    return (GetInstance<GIRGIT_MANAGERCommonMock>().GIRGITMANAGER_Init());
}

/* Mock Function Implementation - Utility Functions */
GiM_STATUS GiMUtil_GetCompatiableGiMResolution(ULONG new_resolution, E_GiM_RESOLUTION* new_gim_resolution)
{
    return (GetInstance<GIRGIT_MANAGERCommonMock>().GiMUtil_GetCompatiableGiMResolution(new_resolution, new_gim_resolution));
}

GiM_TAG GiMUtil_GenerateHandle()
{
    return (GetInstance<GIRGIT_MANAGERCommonMock>().GiMUtil_GenerateHandle());
}

/* Mock Function Implementation - GiMAPIGirgitManagerGetEpgUpdateAppUrl */
GiM_STATUS GiMAPIGirgitManagerGetEpgUpdateAppUrl(UBYTE* app_url)
{
    return (GetInstance<GIRGIT_MANAGERCommonMock>().GiMAPIGirgitManagerGetEpgUpdateAppUrl(app_url));
}

}
