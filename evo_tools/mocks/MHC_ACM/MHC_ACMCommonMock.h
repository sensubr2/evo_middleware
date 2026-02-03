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
 * MHC_ACMCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
 * for datasource.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef MHC_ACM_MOCK_HEADER
#define MHC_ACM_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original datasource.h file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "apitype.h"

#include "appinfo.h"
#include "datasource.h"

#include "apiofs.h"
#include "datasource.h"
#include "appcatalog.h"


#include "downloadmanager.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class MHC_ACMCommonMock
 * @brief Mock class for all public APIs in datasource.h
 */
class MHC_ACMCommonMock : public EvoModuleMock
{
public:
    virtual ~MHC_ACMCommonMock(){}

    /* Mock APIs for Local Data Source */
    MOCK_METHOD(STATUS, LocalDataSource_Open, (), ());
    MOCK_METHOD(STATUS, LocalDataSource_Close, (), ());
    MOCK_METHOD(STATUS, LocalDataSource_FindbyID, (ULONG providerID, ULONG appID, ApplicationInfo** aInfo), ());

    /* Mock APIs for PAIT Operations */
    MOCK_METHOD(STATUS, PAIT_getActiveEpgAppID, (UBYTE* activeEpgId), ());

    /* Mock APIs for AppCatalog Operations */
    MOCK_METHOD(STATUS, AppCatalog_Create, (AppCatalog** catalog, ULONG maxSources), ());
    MOCK_METHOD(STATUS, AppCatalog_Destroy, (AppCatalog* catalog), ());
    MOCK_METHOD(STATUS, AppCatalog_SetEventHandler, (CATALOGEVENTHANDLER eventhandler), ());
    MOCK_METHOD(STATUS, AppCatalog_AddSource, (AppCatalog* catalog, UBYTE* URI), ());
    MOCK_METHOD(STATUS, AppCatalog_Open, (AppCatalog* catalog, ULONG requestID), ());

    /* Mock APIs for DownloadManager Operations */
    MOCK_METHOD(STATUS, DownloadManager_SetEventHandler, (DOWLOADEVENTHANDLER eventhandler), ());
    MOCK_METHOD(STATUS, DownloadManager_Download, (ApplicationInfo* appInfo, ULONG requestID), ());
    
    /* Mock APIs for Service Access Layer (SAL) */
    MOCK_METHOD(STATUS, SAL_ComponentStatusHandler, (ULONG event, void* payload), ());
    MOCK_METHOD(STATUS, SAL_SignalStatusHandler, (ULONG event, void* payload), ());
    MOCK_METHOD(STATUS, SAL_SRGRespHandler, (ULONG event, void* payload), ());
    MOCK_METHOD(STATUS, AppStoreEventHandler, (ULONG event, void* payload), ());
    MOCK_METHOD(OBJ_TAG, SAL_GetFileObjectTag, (), ());
};

#endif /* MHC_ACM_MOCK_HEADER */
