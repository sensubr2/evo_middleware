/*
 * Copyright (c) Synamedia Limited 2026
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
 * appcatalogMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 18-06-2026
 *
 * @brief Mock class header for GTest L1 test cases for appcatalog.c.
 *        Provides mock methods for all external dependencies called from
 *        AppCatalog_GetDiagnosticsInfo(), which delegates to
 *        CreatePaitXMLbuffer().
 *
 *        PR delta under test (EVOLUTION-80):
 *          - ENGAPIAppBaseConvertAnsiTimeToAnsiTM() call to format
 *            last_updated_time as DDMMYYYY,HHMMSS string
 *          - CLIENT_GetTPListAppInfo() guard before transponder list query
 */

#ifndef APPCATALOG_MOCK_HEADER
#define APPCATALOG_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* MHC_ACM */
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "ixml.h"

/* AppEngine base/appbase */
#include "appbase.h"

#ifdef __cplusplus
}
#endif

/**
 * @brief Mock class for all external functions called by appcatalog.c
 *        (specifically AppCatalog_GetDiagnosticsInfo -> CreatePaitXMLbuffer).
 *
 *        Mocked functions:
 *          - GetStoredPAITVersion()
 *          - LocalDatasource_GetAppInfos()
 *          - ENGAPIClientIsStoreFailedAppInfoEnabled()
 *          - CLIENT_GetTPListAppInfo()
 *          - STORAGE_API_GetPAITTransponderListVersionInfo()
 *          - ENGAPIAppBaseConvertAnsiTimeToAnsiTM()    [PR-added call]
 *          - APIMalloc() / APIFree() / AppInfo_Destroy()
 */
class MHC_ACM_appcatalogMock
    : public virtual EvoModuleMock
{
public:
    /* Storage functions */
    MOCK_METHOD(STATUS,
        GetStoredPAITVersion,
        (UBYTE *version), ());
    MOCK_METHOD(STATUS,
        STORAGE_API_GetPAITTransponderListVersionInfo,
        (STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info), ());

    /* Local datasource */
    MOCK_METHOD(STATUS,
        LocalDatasource_GetAppInfos,
        (ApplicationInfo ***aInfolist, ULONG *napps), ());

    /* AppEngine system/client functions */
    MOCK_METHOD(BOOLEAN,
        ENGAPIClientIsStoreFailedAppInfoEnabled,
        (), ());
    MOCK_METHOD(STATUS,
        CLIENT_GetTPListAppInfo,
        (TPLIST_PAIT_APP_INFO *app_info), ());

    /* AppBase time conversion - PR-added */
    MOCK_METHOD(STATUS,
        ENGAPIAppBaseConvertAnsiTimeToAnsiTM,
        (ULONG ansi_time, ANSI_TIME *ansi_tm), ());

    /* Memory helpers */
    MOCK_METHOD(void *,
        APIMalloc,
        (unsigned int size), ());
    MOCK_METHOD(void,
        APIFree,
        (void *ptr), ());
    MOCK_METHOD(STATUS,
        AppInfo_Destroy,
        (ApplicationInfo *appInfo), ());
};

#endif /* APPCATALOG_MOCK_HEADER */
