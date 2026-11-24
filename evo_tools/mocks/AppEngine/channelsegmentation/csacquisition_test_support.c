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
 * @file csacquisition_test_support.c
 * @brief Test support translation unit for csacquisition.c L1 tests.
 *
 * The csacquisition L1 tests need to intercept the MHCCLIENT_* calls made by
 * csacquisition.c, but the real MHCCLIENT_* symbols are provided by the
 * production mhcclient.c which is linked into the same L1 executable (it is the
 * source-under-test of the mhcclient suite), so they cannot be replaced at the
 * link seam.
 *
 * Instead, this translation unit compiles the production csacquisition.c
 * directly (via #include) and, only for this TU, redirects the MHCCLIENT_*
 * function-call names to the gmock-backed CSACQUISITION_Test_MHCCLIENT_*
 * wrappers (declared in csacquisitionMock.h, defined in csacquisition.cpp).
 * Because csacquisition.c pulls in mhcclient.h while these macros are active,
 * the wrapper prototypes are provided automatically by the macro-renamed
 * declarations. This keeps the production source completely untouched while
 * still routing the acquisition path through the test mock.
 *
 * It is compiled INSTEAD OF the production csacquisition.c (see CMakeLists.txt).
 */

/* Redirect the MHC client and Profile-generation calls inside the production source
 * to the gmock-backed test wrappers (defined in csacquisition.cpp). This
 * affects only this translation unit; the production csacquisition.c is not
 * modified. */
#define MHCCLIENT_SetMHCAppInfo CSACQUISITION_Test_MHCCLIENT_SetMHCAppInfo
#define MHCCLIENT_CreateClient  CSACQUISITION_Test_MHCCLIENT_CreateClient
#define MHCCLIENT_GetModuleInfo CSACQUISITION_Test_MHCCLIENT_GetModuleInfo
#define MHCCLIENT_AcquireModule CSACQUISITION_Test_MHCCLIENT_AcquireModule
#define MHCCLIENT_DeleteModule  CSACQUISITION_Test_MHCCLIENT_DeleteModule
#define MHCCLIENT_DeleteModuleSync CSACQUISITION_Test_MHCCLIENT_DeleteModuleSync
#define CSPROFILE_GenerateProfileIdList CSACQUISITION_Test_CSPROFILE_GenerateProfileIdList
#define CSPROFILE_IsProcessing CSACQUISITION_Test_CSPROFILE_IsProcessing
#define CSPROFILE_ProcessPendingUpdates CSACQUISITION_Test_CSPROFILE_ProcessPendingUpdates

void CSACQUISITION_Test_CSPROFILE_GenerateProfileIdList(void);

#include "../../../../engine/AppEngine/code/channelsegmentation/code/csacquisition.c"  /* NOLINT */

#undef MHCCLIENT_SetMHCAppInfo
#undef MHCCLIENT_CreateClient
#undef MHCCLIENT_GetModuleInfo
#undef MHCCLIENT_AcquireModule
#undef MHCCLIENT_DeleteModule
#undef MHCCLIENT_DeleteModuleSync
#undef CSPROFILE_GenerateProfileIdList
#undef CSPROFILE_IsProcessing
#undef CSPROFILE_ProcessPendingUpdates

void CSACQUISITION_ResetForTest(void)
{
    memset(CSACQUISITION_GET_CONTEXT(), 0, sizeof(CS_ACQUISITION_CONTEXT));
}

BOOLEAN CSACQUISITION_HasPendingProfileForTest(void)
{
    return CSACQUISITION_GET_CONTEXT()->profile.pending;
}

BOOLEAN CSACQUISITION_ProfileBusyForTest(void)
{
    return CS_PROFILE_ACQUISITION_IDLE != CSACQUISITION_GET_CONTEXT()->profile.state;
}

STATUS CSACQUISITION_CompleteCampaignForTest(void)
{
    APPENG_MHC_MODULE_PAYLOAD payload = {
        APPENG_MHC_CLIENT_CS_CAMPAIGN, 0xC501, TRUE, 0, 0, NULL};
    CS_ACQUISITION_CONTEXT *acq_ctx = CSACQUISITION_GET_CONTEXT();
    CS_ACQUISITION_MODULE *module = &acq_ctx->modules[CS_MHC_CLIENT_CAMPAIGN];

    memset(module, 0, sizeof(*module));
    module->module_handle = payload.handle;
    strcpy((char *)module->module_info.module_name, CAMPAIGN_BINARY_FILE);
    return CSHandleMHCModuleAcquire(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &payload);
}

/**
 * @brief Backwards-compatible hook API retained for the existing test fixtures.
 *
 * The MHCCLIENT_* redirection is now performed at compile time (see the macros
 * above), so the acquisition path always routes through the gmock wrappers.
 * These functions are therefore no-ops kept only so the csacquisition test
 * fixtures compile and read unchanged.
 */
void CSACQUISITION_SetMHCClientHooksForTest(
    STATUS (*set_app_info_hook)(APPENG_MHC_CLIENT_ID client_id, APPENG_MHC_APP_INFO *app_info),
    STATUS (*create_client_hook)(APPENG_MHC_CLIENT_ID client_id),
    STATUS (*get_module_info_hook)(ULONG client_id, USHORT module_index, USHORT count,
        USHORT *total_count, APPENG_MHC_MODULE_INFO *module_info),
    STATUS (*acquire_module_hook)(ULONG client_id, UBYTE *module_name, ULONG *module_handle),
    STATUS (*delete_module_hook)(ULONG client_id, ULONG module_handle))
{
    (void)set_app_info_hook;
    (void)create_client_hook;
    (void)get_module_info_hook;
    (void)acquire_module_hook;
    (void)delete_module_hook;
}

void CSACQUISITION_ResetMHCClientHooksForTest(void)
{
}
