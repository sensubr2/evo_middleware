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
 * epgads.cpp
 * ============================
 *
 * @Author - AI Copilot
 * @Created date - 08-12-2024
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
 * for epgads.c file. It uses Unique class object to handle C to CPP call transition.
 */

#include "epgadsMock.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Mock Function Implementation */
STATUS CLIENT_GetAdAppInfo(EPGE_ADS_APP_INFO *app_info)
{
    return (GetInstance<AppEngine_epgadsMock>().CLIENT_GetAdAppInfo(app_info));
}

USHORT CLIENT_GetBootUpAdIframeZoneID(void)
{
    return (GetInstance<AppEngine_epgadsMock>().CLIENT_GetBootUpAdIframeZoneID());
}

DL_STATUS DLAPIStartAdAcquisition(void *app_info)
{
    return (GetInstance<AppEngine_epgadsMock>().DLAPIStartAdAcquisition(app_info));
}

DL_STATUS DLAPIGetAdAsset(USHORT zone_id, DL_AD_ASSET_INFO *asset_info)
{
    return (GetInstance<AppEngine_epgadsMock>().DLAPIGetAdAsset(zone_id,
                                                                 asset_info));
}

ULONG DLAPIGetNumOfAdAssets(USHORT zone_id)
{
    return (GetInstance<AppEngine_epgadsMock>().DLAPIGetNumOfAdAssets(zone_id));
}

DL_STATUS DLAPIGetAdAssetList(USHORT zone_id, DL_AD_ASSET_LIST *asset_list)
{
    return (GetInstance<AppEngine_epgadsMock>().DLAPIGetAdAssetList(zone_id,
                                                                     asset_list));
}

DL_STATUS DLAPIStartAdPersistence(void)
{
    return (GetInstance<AppEngine_epgadsMock>().DLAPIStartAdPersistence());
}

void DLAPIInitializeAdManager(void)
{
    GetInstance<AppEngine_epgadsMock>().DLAPIInitializeAdManager();
}

DL_STATUS DLAPIGetAdAssetByAssetID(ULONG asset_id,
                                    DL_AD_ASSET_INFO *asset_info)
{
    return (GetInstance<AppEngine_epgadsMock>().DLAPIGetAdAssetByAssetID(
                asset_id, asset_info));
}

DL_STATUS DLAPISetAdDisplayStatus(DL_AD_ASSET_INFO *asset_info,
                                   DL_ASSET_DISPLAY_STATUS display_status)
{
    return (GetInstance<AppEngine_epgadsMock>().DLAPISetAdDisplayStatus(
                asset_info, display_status));
}

void DLAPIHandleStandBy(void)
{
    GetInstance<AppEngine_epgadsMock>().DLAPIHandleStandBy();
}

void DLAPIResolutionChanged(void)
{
    GetInstance<AppEngine_epgadsMock>().DLAPIResolutionChanged();
}

STATUS APIOfsObjectOpen(const UBYTE *object_name, UBYTE *open_mode, ULONG size,
                        OBJ_TAG *object_tag)
{
    return (GetInstance<AppEngine_epgadsMock>().APIOfsObjectOpen(object_name,
                                                                  open_mode, size,
                                                                  object_tag));
}

STATUS APIOfsGetObjectAttributes(UBYTE *file_path,
                                 OFS_OBJECT_ATTRIBUTES *attributes)
{
    return (GetInstance<AppEngine_epgadsMock>().APIOfsGetObjectAttributes(
                file_path, attributes));
}

STATUS APIOfsObjectReadData(OBJ_TAG object_tag, UBYTE *buffer, ULONG size,
                            BOOLEAN flag, ULONG *actual_size)
{
    return (GetInstance<AppEngine_epgadsMock>().APIOfsObjectReadData(
                object_tag, buffer, size, flag, actual_size));
}

STATUS APIOfsObjectClose(OBJ_TAG object_tag)
{
    return (GetInstance<AppEngine_epgadsMock>().APIOfsObjectClose(object_tag));
}

STATUS APIDrawDataToStillPlane(UBYTE *i_frame, ULONG num_bytes, USHORT x, USHORT y,
                               UBYTE event_qualifier)
{
    return (GetInstance<AppEngine_epgadsMock>().APIDrawDataToStillPlane(i_frame,
                                                                         num_bytes,
                                                                         x, y,
                                                                         event_qualifier));
}

EPG_ASSET_TYPE CLIENT_GetEPGAssetType(void)
{
    return (GetInstance<AppEngine_epgadsMock>().CLIENT_GetEPGAssetType());
}

#ifdef __cplusplus
}
#endif