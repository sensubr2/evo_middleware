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
 * GIRGIT_MANAGERCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
    for GIRGIT_MANAGER module. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef GIRGIT_MANAGER_MOCK_HEADER
#define GIRGIT_MANAGER_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

/* GIRGIT_MANAGER API Includes */
#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class GIRGIT_MANAGERCommonMock
 * @brief Mock class for all public APIs in GIRGIT_MANAGER module
 */
class GIRGIT_MANAGERCommonMock : public EvoModuleMock
{
public:
    virtual ~GIRGIT_MANAGERCommonMock(){}

    // Mock APIs for GIRGIT_MANAGER initialization
    MOCK_METHOD(GiM_STATUS, GIRGITMANAGER_Init, (), ());

    // Mock APIs for GIRGIT_MANAGER utility functions
    MOCK_METHOD(GiM_STATUS, GiMUtil_GetCompatiableGiMResolution, (ULONG new_resolution, E_GiM_RESOLUTION* new_gim_resolution), ());
    MOCK_METHOD(GiM_TAG, GiMUtil_GenerateHandle, (), ());
    
    // Mock APIs for GIRGIT_MANAGER API functions
    MOCK_METHOD(GiM_STATUS, GiMAPIGirgitManagerGetEpgUpdateAppUrl, (UBYTE* app_url), ());
};

#endif /* GIRGIT_MANAGER_MOCK_HEADER */
