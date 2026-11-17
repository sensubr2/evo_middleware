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
 * csacquisition.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-07-2026
 *
 * @brief This file contains the Mock Functions Implementation for GTest for
    csacquisition.c file. It uses the Unique AppEngine_csacquisitionMock class
    object to handle C to CPP call transition.
 */

#include "csacquisitionMock.h"

/* Mock Function Implementation */
extern "C" STATUS CLIENT_GetCSProfileMHCAppInfo(void *app_info)
{
    return (GetInstance<AppEngine_csacquisitionMock>().CLIENT_GetCSProfileMHCAppInfo(app_info));
}

extern "C" void CSACQUISITION_Test_CSPROFILE_GenerateProfileIdList(void)
{
    GetInstance<AppEngine_csacquisitionMock>().CSPROFILE_GenerateProfileIdList();
}

extern "C" BOOLEAN CSACQUISITION_Test_CSPROFILE_IsProcessing(void)
{
    return GetInstance<AppEngine_csacquisitionMock>().CSPROFILE_IsProcessing();
}

extern "C" void CSACQUISITION_Test_CSPROFILE_RetryCleanup(void)
{
    GetInstance<AppEngine_csacquisitionMock>().CSPROFILE_RetryCleanup();
}

extern "C" STATUS CSACQUISITION_Test_MHCCLIENT_DeleteModuleSync(ULONG client_id,
    ULONG module_handle)
{
    return GetInstance<AppEngine_csacquisitionMock>().MHCCLIENT_DeleteModuleSync(
        client_id, module_handle);
}

extern "C" STATUS CLIENT_GetCSCampaignMHCAppInfo(void *app_info)
{
    return (GetInstance<AppEngine_csacquisitionMock>().CLIENT_GetCSCampaignMHCAppInfo(app_info));
}

extern "C" void CSUTIL_CreateFileStoragePath(STORAGE_FILE_SYSTEM_TYPE storage_type,
    UBYTE *file_name, UBYTE *src_file_path)
{
    GetInstance<AppEngine_csacquisitionMock>().CSUTIL_CreateFileStoragePath(
        storage_type, file_name, src_file_path);
}

extern "C" STATUS CSUTIL_GetFileData(const UBYTE *file_path, UBYTE **file_data,
    ULONG *file_data_size)
{
    return (GetInstance<AppEngine_csacquisitionMock>().CSUTIL_GetFileData(
        file_path, file_data, file_data_size));
}

extern "C" STATUS APPBASE_OFSDelete(const UBYTE *file_name)
{
    return (GetInstance<AppEngine_csacquisitionMock>().APPBASE_OFSDelete(file_name));
}

extern "C" STATUS APIOfsObjectRemove(const UBYTE *object_name)
{
    return GetInstance<AppEngine_csacquisitionMock>().APIOfsObjectRemove(object_name);
}

extern "C" STATUS CSUTIL_ReadFileHeader(const UBYTE *file_path, UBYTE *header,
    ULONG header_capacity, ULONG *file_data_size)
{
    return GetInstance<AppEngine_csacquisitionMock>().CSUTIL_ReadFileHeader(
        file_path, header, header_capacity, file_data_size);
}

extern "C" STATUS APPBASE_OFSOpen(const UBYTE *file_path, ULONG *objtag, ULONG *file_size,
    UBYTE *file_open_mode)
{
    return (GetInstance<AppEngine_csacquisitionMock>().APPBASE_OFSOpen(
        file_path, objtag, file_size, file_open_mode));
}

extern "C" STATUS APPBASE_OFSWrite(ULONG objtag, const UBYTE *file_data, ULONG file_size)
{
    return (GetInstance<AppEngine_csacquisitionMock>().APPBASE_OFSWrite(
        objtag, file_data, file_size));
}

extern "C" STATUS APPBASE_OFSClose(ULONG objtag)
{
    return (GetInstance<AppEngine_csacquisitionMock>().APPBASE_OFSClose(objtag));
}

extern "C" STATUS CSACQUISITION_Test_MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_ID client_id,
    APPENG_MHC_APP_INFO *app_info)
{
    return (GetInstance<AppEngine_csacquisitionMock>().MHCCLIENT_SetMHCAppInfo(
        client_id, app_info));
}

extern "C" STATUS CSACQUISITION_Test_MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_ID client_id)
{
    return (GetInstance<AppEngine_csacquisitionMock>().MHCCLIENT_CreateClient(
        client_id));
}

extern "C" STATUS CSACQUISITION_Test_MHCCLIENT_GetModuleInfo(ULONG client_id,
    USHORT module_index, USHORT count, USHORT *total_count, APPENG_MHC_MODULE_INFO *module_info)
{
    return (GetInstance<AppEngine_csacquisitionMock>().MHCCLIENT_GetModuleInfo(
        client_id, module_index, count, total_count, module_info));
}

extern "C" STATUS CSACQUISITION_Test_MHCCLIENT_AcquireModule(ULONG client_id,
    UBYTE *module_name, ULONG *module_handle)
{
    return (GetInstance<AppEngine_csacquisitionMock>().MHCCLIENT_AcquireModule(
        client_id, module_name, module_handle));
}

extern "C" STATUS CSACQUISITION_Test_MHCCLIENT_DeleteModule(ULONG client_id,
    ULONG module_handle)
{
    return (GetInstance<AppEngine_csacquisitionMock>().MHCCLIENT_DeleteModule(
        client_id, module_handle));
}
