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
 * mhcclientMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 30-06-2026
 *
 * @brief Mock class header for GTest L1 test cases for mhcclient.c.
 *        Provides mock methods for all external dependencies called
 *        from MHCCLIENT_EventHandler() and HandleTPListVersionChanged().
 */

#ifndef MHCCLIENT_MOCK_HEADER
#define MHCCLIENT_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <string.h>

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

/* AppEngine */
#include "appevent.h"
#include "mhcclient.h"
#include "appbase.h"

#ifdef __cplusplus
}
#endif

/**
 * @brief Mock class for all external functions called by mhcclient.c.
 *        Covers STORAGE_API_*, ENGAPIAppBase*, and MHC_API_* dependencies.
 */
class AppEngine_mhcclientMock
    : public virtual EvoModuleMock
{
public:
    MOCK_METHOD(MHC_API_STATUS, MHC_API_MODULE_DeleteModuleSync,
        (MHC_API_HANDLE module_handle), ());
    MOCK_METHOD(STATUS,
        STORAGE_API_GetPAITTransponderListVersionInfo,
        (STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info), ());
    MOCK_METHOD(STATUS,
        STORAGE_API_PutPAITTransponderListVersionInfo,
        (STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info), ());
    MOCK_METHOD(STATUS,
        STORAGE_API_ResetSettings,
        (NVRAM_RESET_SETTINGS *reset_item_list), ());
};

#endif /* MHCCLIENT_MOCK_HEADER */
