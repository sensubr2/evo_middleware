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
 * AppEngineCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 30-06-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
   for AppEngine module. It uses Unique class object to handle C to CPP call transition.
 */

#include "AppEngineCommonMock.h"

extern "C" {

/* Mock Function Implementation - EngineDebug
 * Note: EngineDebug is a variadic function. GMock does not support mocking
 * variadic arguments directly, so only the format string (msg) is forwarded
 * to the mock method. This is sufficient for verifying call behaviour in L2
 * tests where the formatted output content is not under test. */
void EngineDebug(const char *msg, ...)
{
    GetInstance<AppEngineCommonMock>().EngineDebug(msg);
}

/* Mock Function Implementation - ENGAPIContextGetPrimaryContextID */
STATUS ENGAPIContextGetPrimaryContextID(CONTEXT_ID *context_id)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIContextGetPrimaryContextID(context_id));
}

/* Mock Function Implementation - ENGAPIClientIsStoreFailedAppInfoEnabled */
BOOLEAN ENGAPIClientIsStoreFailedAppInfoEnabled(void)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIClientIsStoreFailedAppInfoEnabled());
}

/* Mock Function Implementation - ENGAPIStreamStateLiveTune */
XSTATUS ENGAPIStreamStateLiveTune(LOCATOR *locator, XULONG *conflict_handle, BOOLEAN force_tune,
                                  TUNE_STATE *tune_state, BOOLEAN is_conversion_required, CONTEXT_ID context_id)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIStreamStateLiveTune(locator, conflict_handle, force_tune, tune_state, is_conversion_required, context_id));
}

/* Mock Function Implementation - ENGAPISystemGetClientValidURI */
STATUS ENGAPISystemGetClientValidURI(UBYTE **uri)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPISystemGetClientValidURI(uri));
}

/* Mock Function Implementation - ENGAPIAppBaseConvertAnsiTimeToAnsiTM */
STATUS ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ULONG ansi_time, ANSI_TIME *ansi_tm)
{
    return (GetInstance<AppEngineCommonMock>().ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ansi_time, ansi_tm));
}

/* Mock Function Implementation - EngineDebugHeader */
void EngineDebugHeader(ULONG severity_flags, const UBYTE comp_id,
                       const char *file_name, const char *func_name,
                       ULONG line_no)
{
    GetInstance<AppEngineCommonMock>().EngineDebugHeader(severity_flags, comp_id, file_name, func_name, line_no);
}

}
