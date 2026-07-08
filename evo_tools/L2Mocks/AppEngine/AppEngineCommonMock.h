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
 * AppEngineCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 30-06-2026
 *
 * @brief This file contains the Mock Class declaration for GTest L2 Test cases
   for AppEngine module. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef APPENGINE_COMMON_MOCK_H
#define APPENGINE_COMMON_MOCK_H

#include <gmock/gmock.h>
#include "../EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "device.h"
#include "apitype.h"
#include "xtv1_037.h"
#include "locator.h"
#include "apicontext.h"
#include "streamstate.h"
#include "appbase.h"
#include "appdebug.h"

#ifdef __cplusplus
}
#endif

class AppEngineCommonMock : public EvoModuleMock
{
public:
    AppEngineCommonMock() {}
    ~AppEngineCommonMock() override {}

    /* Mock Method Declarations */
    MOCK_METHOD(void, EngineDebug, (const char *msg), ());
    MOCK_METHOD(STATUS, ENGAPIContextGetPrimaryContextID, (CONTEXT_ID *context_id), ());
    MOCK_METHOD(BOOLEAN, ENGAPIClientIsStoreFailedAppInfoEnabled, (), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamStateLiveTune, (LOCATOR *locator, XULONG *conflict_handle, BOOLEAN force_tune, TUNE_STATE *tune_state, BOOLEAN is_conversion_required, CONTEXT_ID context_id), ());
    MOCK_METHOD(STATUS, ENGAPISystemGetClientValidURI, (UBYTE **uri), ());
    MOCK_METHOD(STATUS, ENGAPIAppBaseConvertAnsiTimeToAnsiTM, (ULONG ansi_time, ANSI_TIME *ansi_tm), ());
    MOCK_METHOD(void, EngineDebugHeader, (ULONG severity_flags, const UBYTE comp_id, const char *file_name, const char *func_name, ULONG line_no), ());
};

#endif // APPENGINE_COMMON_MOCK_H
