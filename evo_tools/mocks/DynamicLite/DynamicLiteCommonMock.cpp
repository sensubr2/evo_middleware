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
 * DynamicLiteCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 21-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for dynamiclite.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "DynamicLiteCommonMock.h"

extern "C" {

/* Mock Function Implementation - Initialization */
void DL_Init(void)
{
    GetInstance<DynamicLiteCommonMock>().DL_Init();
}

/* Mock Function Implementation - Ad Asset Retrieval */
DL_STATUS DLAPIGetAdAsset(_in_ USHORT zone_id, _out_ DL_AD_ASSET_INFO* asset)
{
    return (GetInstance<DynamicLiteCommonMock>().DLAPIGetAdAsset(zone_id, asset));
}

/* Mock Function Implementation - Configuration */
DL_STATUS DLAPISetConfigParam(_in_ DL_CONFIG_PARAM config_param, _in_ void* config_data)
{
    return (GetInstance<DynamicLiteCommonMock>().DLAPISetConfigParam(config_param, config_data));
}

/* Mock Function Implementation - Ad Acquisition */
DL_STATUS DLAPIStartAdAcquisition(_in_ void *app_info)
{
    return (GetInstance<DynamicLiteCommonMock>().DLAPIStartAdAcquisition(app_info));
}

/* Mock Function Implementation - Standby and Language Management */
void DLAPIHandleStandBy(void)
{
    GetInstance<DynamicLiteCommonMock>().DLAPIHandleStandBy();
}

void DLAPISetEPGLangauge(ISO639* language)
{
    GetInstance<DynamicLiteCommonMock>().DLAPISetEPGLangauge(language);
}

/* Mock Function Implementation - Resolution Management */
void DLAPIResolutionChanged(void)
{
    GetInstance<DynamicLiteCommonMock>().DLAPIResolutionChanged();
}

ULONG DL_GetResolutionType(void)
{
    return (GetInstance<DynamicLiteCommonMock>().DL_GetResolutionType());
}

/* Mock Function Implementation - State and Language Retrieval */
ISO639 DL_GetCurrentLanguage(void)
{
    return (GetInstance<DynamicLiteCommonMock>().DL_GetCurrentLanguage());
}

DL_STATE DL_GetState(void)
{
    return (GetInstance<DynamicLiteCommonMock>().DL_GetState());
}

/* Mock Function Implementation - Ad Asset Management */
ULONG DLAPIGetNumOfAdAssets(_in_ USHORT zone_id)
{
    return (GetInstance<DynamicLiteCommonMock>().DLAPIGetNumOfAdAssets(zone_id));
}

DL_STATUS DLAPIGetAdAssetList(_in_ USHORT zone_id, _in_out_ DL_AD_ASSET_LIST* asset_list)
{
    return (GetInstance<DynamicLiteCommonMock>().DLAPIGetAdAssetList(zone_id, asset_list));
}

DL_STATUS DLAPISetAdDisplayStatus(_in_ DL_AD_ASSET_INFO* asset_info, _in_ DL_ASSET_DISPLAY_STATUS display_status)
{
    return (GetInstance<DynamicLiteCommonMock>().DLAPISetAdDisplayStatus(asset_info, display_status));
}

BOOLEAN DLAPIIsCampaignAvailalbe(_in_ USHORT zone_id)
{
    return (GetInstance<DynamicLiteCommonMock>().DLAPIIsCampaignAvailalbe(zone_id));
}

}
