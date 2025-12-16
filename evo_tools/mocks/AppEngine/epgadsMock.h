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
 * epgadsMock.h
 * ============================
 *
 * @Author - AI Copilot
 * @Created date - 08-12-2024
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
 * for epgads.c file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef EPGADS_MOCK_HEADER
#define EPGADS_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"
#include "commercialiconMock.h"

/* To add the Header included in the original epgads.c file which are C headers */
#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "dltypes.h"
#include "dynamiclite.h"
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apidld.h"
#include "apigui.h"
#include "apimodem.h"
#include "api_ffs.h"
#include "apicagen.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator - wrap with macro workarounds for C++ keywords used as member names */
#define class class_name
#define operator operator_ptr
#ifdef __cplusplus
extern "C" {
#endif
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#ifdef __cplusplus
}
#endif
#undef class
#undef operator

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "appbase.h"
#include "appevent.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

#ifdef FEATURE_NGBH_SUPPORT
#include "apigfx.h"
#endif

#define TEST_ZONE_ID                    100
#define TEST_ASSET_ID                   1000
#define TEST_CAMPAIGN_ID                500
#define TEST_DURATION                   30
#define TEST_INVALID_ZONE_ID            0xFFFF
#define TEST_SCREEN_SIZE                1024
#define TEST_OBJECT_TAG                 1

#ifdef __cplusplus
}
#endif

using namespace ::testing;
/* APIMalloc and APIFree is mocked in AppEngine_commercialiconMock */
class AppEngine_epgadsMock : public AppEngine_commercialiconMock
{
public:
    virtual ~AppEngine_epgadsMock(){}

    /* Mock APIs */
    MOCK_METHOD(STATUS, CLIENT_GetAdAppInfo,
                (EPGE_ADS_APP_INFO *app_info), ());
    MOCK_METHOD(USHORT, CLIENT_GetBootUpAdIframeZoneID, (), ());
    MOCK_METHOD(DL_STATUS, DLAPIStartAdAcquisition, (void *app_info), ());
    MOCK_METHOD(DL_STATUS, DLAPIGetAdAsset,
                (USHORT zone_id, DL_AD_ASSET_INFO *asset_info), ());
    MOCK_METHOD(ULONG, DLAPIGetNumOfAdAssets, (USHORT zone_id), ());
    MOCK_METHOD(DL_STATUS, DLAPIGetAdAssetList,
                (USHORT zone_id, DL_AD_ASSET_LIST *asset_list), ());
    MOCK_METHOD(DL_STATUS, DLAPIStartAdPersistence, (), ());
    MOCK_METHOD(void, DLAPIInitializeAdManager, (), ());
    MOCK_METHOD(DL_STATUS, DLAPIGetAdAssetByAssetID,
                (ULONG asset_id, DL_AD_ASSET_INFO *asset_info), ());
    MOCK_METHOD(DL_STATUS, DLAPISetAdDisplayStatus,
                (DL_AD_ASSET_INFO *asset_info,
                 DL_ASSET_DISPLAY_STATUS display_status), ());
    MOCK_METHOD(void, DLAPIHandleStandBy, (), ());
    MOCK_METHOD(void, DLAPIResolutionChanged, (), ());
    MOCK_METHOD(STATUS, APIOfsObjectOpen,
                (const UBYTE *object_name, UBYTE *open_mode, ULONG size,
                 OBJ_TAG *object_tag), ());
    MOCK_METHOD(STATUS, APIOfsGetObjectAttributes,
                (UBYTE *file_path, OFS_OBJECT_ATTRIBUTES *attributes), ());
    MOCK_METHOD(STATUS, APIOfsObjectReadData,
                (OBJ_TAG object_tag, UBYTE *buffer, ULONG size,
                 BOOLEAN flag, ULONG *actual_size), ());
    MOCK_METHOD(STATUS, APIOfsObjectClose, (OBJ_TAG object_tag), ());
    MOCK_METHOD(STATUS, APIDrawDataToStillPlane,
                (UBYTE *i_frame, ULONG num_bytes, USHORT x, USHORT y, UBYTE event_qualifier), ());
    MOCK_METHOD(EPG_ASSET_TYPE, CLIENT_GetEPGAssetType, (), ());
};

#endif /* EPGADS_MOCK_HEADER */
