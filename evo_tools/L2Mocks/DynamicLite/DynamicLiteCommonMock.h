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
 * DynamicLiteCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 21-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
    for dynamiclite.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef DYNAMIC_LITE_MOCK_HEADER
#define DYNAMIC_LITE_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif
/* General includes */
#include "systemstring.h"
#include "system_common.h"
#include "systemconfig.h"

/* Dynamic Lite Includes */
#include "dltypes.h"
#include "dltask.h"
#include "dlevent.h"
#include "dlparser.h"
#include "dlutil.h"
#include "dlmhc.h"
#include "dynamiclite.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class DynamicLiteCommonMock
 * @brief Mock class for all public APIs in dynamiclite.h
 */
class DynamicLiteCommonMock : public EvoModuleMock
{
public:
    virtual ~DynamicLiteCommonMock(){}

    /* Mock APIs for Initialization */
    MOCK_METHOD(void, DL_Init, (), ());

    /* Mock APIs for Ad Asset Retrieval */
    MOCK_METHOD(DL_STATUS, DLAPIGetAdAsset, (USHORT zone_id, DL_AD_ASSET_INFO* asset), ());

    /* Mock APIs for Configuration */
    MOCK_METHOD(DL_STATUS, DLAPISetConfigParam, (DL_CONFIG_PARAM config_param, void* config_data), ());

    /* Mock APIs for Ad Acquisition */
    MOCK_METHOD(DL_STATUS, DLAPIStartAdAcquisition, (void *app_info), ());

    /* Mock APIs for Standby and Language Management */
    MOCK_METHOD(void, DLAPIHandleStandBy, (), ());
    MOCK_METHOD(void, DLAPISetEPGLangauge, (ISO639* language), ());

    /* Mock APIs for Resolution Management */
    MOCK_METHOD(void, DLAPIResolutionChanged, (), ());
    MOCK_METHOD(ULONG, DL_GetResolutionType, (), ());

    /* Mock APIs for State and Language Retrieval */
    MOCK_METHOD(ISO639, DL_GetCurrentLanguage, (), ());
    MOCK_METHOD(DL_STATE, DL_GetState, (), ());

    /* Mock APIs for Ad Asset Management */
    MOCK_METHOD(ULONG, DLAPIGetNumOfAdAssets, (USHORT zone_id), ());
    MOCK_METHOD(DL_STATUS, DLAPIGetAdAssetList, (USHORT zone_id, DL_AD_ASSET_LIST* asset_list), ());
    MOCK_METHOD(DL_STATUS, DLAPISetAdDisplayStatus, (DL_AD_ASSET_INFO* asset_info, DL_ASSET_DISPLAY_STATUS display_status), ());
    MOCK_METHOD(BOOLEAN, DLAPIIsCampaignAvailalbe, (USHORT zone_id), ());
};

#endif /* DYNAMIC_LITE_MOCK_HEADER */
