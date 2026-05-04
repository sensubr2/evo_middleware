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
 * watermarkCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for wm_api.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef WATERMARK_MOCK_HEADER
#define WATERMARK_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "type.h"
#include "wm_api.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class watermarkCommonMock
 * @brief Mock class for all public APIs in wm_api.h
 */
class watermarkCommonMock : public EvoModuleMock
{
public:
    virtual ~watermarkCommonMock(){}

    // Mock APIs for wm_api.h public functions
    MOCK_METHOD(WM_STATUS, WaterMark_Init, (), ());
    MOCK_METHOD(WM_STATUS, WaterMark_Terminate, (), ());
    MOCK_METHOD(WM_STATUS, WaterMark_API_Trigger_Wm, (uint32_t param), ());
    MOCK_METHOD(WM_STATUS, WaterMark_API_Enable_Wm, (uint32_t param), ());
    MOCK_METHOD(WM_STATUS, WaterMark_API_Disable_Wm, (uint32_t param), ());
    MOCK_METHOD(WM_STATUS, WaterMark_API_Notify_Time_Available, (uint32_t param), ());
    MOCK_METHOD(WM_STATUS, WaterMark_API_GetPresentationID, (uint8_t* buff, uint32_t buff_length, uint32_t* bytes_copied), ());
    MOCK_METHOD(WM_STATUS, WaterMark_API_SetUniqueIdentifier, (uint32_t unique_id), ());
    MOCK_METHOD(WM_STATUS, WaterMark_API_CivolDynamicUpdate, (uint8_t wm_index), ());
    MOCK_METHOD(WM_STATUS, WaterMark_API_UpdateComponentStatus, (void *payload), ());
    MOCK_METHOD(WM_STATUS, WaterMark_API_Set_Watermarking_Model, (WM_MODEL new_wm_model), ());
};

#endif /* WATERMARK_MOCK_HEADER */