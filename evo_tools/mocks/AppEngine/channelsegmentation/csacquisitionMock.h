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
 * csacquisitionMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-07-2026
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for csacquisition.c file. It uses a Unique class object to handle C to CPP
    call transition. Only the external dependencies of csacquisition.c that are
    not already provided by other linked AppEngine mocks/sources are declared
    here (the MHCCLIENT_* APIs are provided by the real mhcclient.c source, the
    SafeC helpers by the ciscosafec mock, and APPBASE_Free/GetShortFromByteArray
    by the csprofile mock).
 */

#ifndef CSACQUISITION_MOCK_HEADER
#define CSACQUISITION_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* C headers used by csacquisition.c which are pure C headers */
#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "mhcclient.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "caservicemapping.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "csprofile.h"
#include "cscampaign.h"
#include "csutil.h"
#include "appenglog.h"

/* CLIENT_GetCS*MHCAppInfo are declared here (rather than via clientdef.h,
   whose transitive type dependencies are not all available in the L1 build)
   so that their mock definitions retain C linkage. */
STATUS CLIENT_GetCSProfileMHCAppInfo(void *app_info);
STATUS CLIENT_GetCSCampaignMHCAppInfo(void *app_info);
STATUS CSACQUISITION_Test_MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_ID client_id, APPENG_MHC_APP_INFO *app_info);
STATUS CSACQUISITION_Test_MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_ID client_id);
STATUS CSACQUISITION_Test_MHCCLIENT_GetModuleInfo(ULONG client_id, USHORT module_index, USHORT count,
                                USHORT *total_count, APPENG_MHC_MODULE_INFO *module_info);
STATUS CSACQUISITION_Test_MHCCLIENT_AcquireModule(ULONG client_id, UBYTE *module_name, ULONG *module_handle);
STATUS CSACQUISITION_Test_MHCCLIENT_DeleteModule(ULONG client_id, ULONG module_handle);
STATUS CSACQUISITION_Test_MHCCLIENT_DeleteModuleSync(ULONG client_id, ULONG module_handle);
void CSACQUISITION_Test_CSPROFILE_GenerateProfileIdList(void);
BOOLEAN CSACQUISITION_Test_CSPROFILE_IsProcessing(void);
STATUS CSACQUISITION_Test_CSPROFILE_ProcessPendingUpdates(void);
void CSACQUISITION_ResetForTest(void);
BOOLEAN CSACQUISITION_HasPendingProfileForTest(void);
BOOLEAN CSACQUISITION_ProfileBusyForTest(void);
void CSACQUISITION_SetMHCClientHooksForTest(
    STATUS (*set_app_info_hook)(APPENG_MHC_CLIENT_ID client_id, APPENG_MHC_APP_INFO *app_info),
    STATUS (*create_client_hook)(APPENG_MHC_CLIENT_ID client_id),
    STATUS (*get_module_info_hook)(ULONG client_id, USHORT module_index, USHORT count,
        USHORT *total_count, APPENG_MHC_MODULE_INFO *module_info),
    STATUS (*acquire_module_hook)(ULONG client_id, UBYTE *module_name, ULONG *module_handle),
    STATUS (*delete_module_hook)(ULONG client_id, ULONG module_handle));
void CSACQUISITION_ResetMHCClientHooksForTest(void);
STATUS CSACQUISITION_CompleteCampaignForTest(void);
void CSPROFILE_GenerateProfileIdList(void);

#ifdef __cplusplus
}
#endif


class AppEngine_csacquisitionMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_csacquisitionMock(){}

    /* Mock APIs - only the dependencies of csacquisition.c that are not
       already defined by other AppEngine mocks/sources linked in the same
       test executable. */
    MOCK_METHOD(STATUS, CLIENT_GetCSProfileMHCAppInfo, (void *app_info), ());
    MOCK_METHOD(STATUS, CLIENT_GetCSCampaignMHCAppInfo, (void *app_info), ());
    MOCK_METHOD(STATUS, MHCCLIENT_SetMHCAppInfo,
        (APPENG_MHC_CLIENT_ID client_id, APPENG_MHC_APP_INFO *app_info), ());
    MOCK_METHOD(STATUS, MHCCLIENT_CreateClient,
        (APPENG_MHC_CLIENT_ID client_id), ());
    MOCK_METHOD(STATUS, MHCCLIENT_GetModuleInfo,
        (ULONG client_id, USHORT module_index, USHORT count,
         USHORT *total_count, APPENG_MHC_MODULE_INFO *module_info), ());
    MOCK_METHOD(STATUS, MHCCLIENT_AcquireModule,
        (ULONG client_id, UBYTE *module_name, ULONG *module_handle), ());
    MOCK_METHOD(STATUS, MHCCLIENT_DeleteModule,
        (ULONG client_id, ULONG module_handle), ());
    MOCK_METHOD(STATUS, MHCCLIENT_DeleteModuleSync,
        (ULONG client_id, ULONG module_handle), ());
    MOCK_METHOD(void, CSPROFILE_GenerateProfileIdList, (), ());
    MOCK_METHOD(BOOLEAN, CSPROFILE_IsProcessing, (), ());
    MOCK_METHOD(STATUS, CSPROFILE_ProcessPendingUpdates, (), ());
    MOCK_METHOD(void, CSUTIL_CreateFileStoragePath,
        (STORAGE_FILE_SYSTEM_TYPE storage_type, UBYTE *file_name,
         UBYTE *src_file_path), ());
    MOCK_METHOD(STATUS, CSUTIL_GetFileData,
        (const UBYTE *file_path, UBYTE **file_data, ULONG *file_data_size), ());
    MOCK_METHOD(STATUS, CSUTIL_ReadFileHeader,
        (const UBYTE *file_path, UBYTE *header, ULONG header_capacity, ULONG *file_data_size), ());
    MOCK_METHOD(STATUS, APPBASE_OFSDelete, (const UBYTE *file_name), ());
    MOCK_METHOD(STATUS, APPBASE_OFSOpen,
        (const UBYTE *file_path, ULONG *objtag, ULONG *file_size,
         UBYTE *file_open_mode), ());
    MOCK_METHOD(STATUS, APPBASE_OFSWrite,
        (ULONG objtag, const UBYTE *file_data, ULONG file_size), ());
    MOCK_METHOD(STATUS, APPBASE_OFSClose, (ULONG objtag), ());
};

#endif /* CSACQUISITION_MOCK_HEADER */
