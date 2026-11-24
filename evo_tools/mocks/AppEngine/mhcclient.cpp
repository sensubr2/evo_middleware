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
 * mhcclient.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 30-06-2026
 *
 * @brief Mock function implementations for mhcclient.c L1 test cases.
 *        Delegates all external C function calls to AppEngine_mhcclientMock
 *        singleton via GetInstance<>.
 *
 *        Note: Common AppEngine functions (APIMalloc, APIFree, APISendSelfEvent,
 *        TIMEUTIL_SetTimer/ClearTimer, ENGAPIAppBaseGetCurrentUTCTimeAsLong)
 *        are provided by commercialicon.cpp and periodicreboot.cpp respectively
 *        and MUST NOT be redefined here.
 */

#include "mhcclientMock.h"

/* STORAGE_API mock implementations */
STATUS STORAGE_API_GetPAITTransponderListVersionInfo(
    _out_ STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info)
{
    return GetInstance<AppEngine_mhcclientMock>()
        .STORAGE_API_GetPAITTransponderListVersionInfo(info);
}

STATUS STORAGE_API_PutPAITTransponderListVersionInfo(
    _in_ STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info)
{
    return GetInstance<AppEngine_mhcclientMock>()
        .STORAGE_API_PutPAITTransponderListVersionInfo(info);
}

STATUS STORAGE_API_ResetSettings(NVRAM_RESET_SETTINGS *reset_item_list)
{
    return GetInstance<AppEngine_mhcclientMock>()
        .STORAGE_API_ResetSettings(reset_item_list);
}

/* MHC API stubs required for mhcclient.c to link */
MHC_API_STATUS MHC_API_Init(MHC_API_TAG data)
{
    (void)data;
    return MHC_API_STATUS_OK;
}

MHC_API_STATUS MHC_API_CLIENT_CreateClient(
    MHC_API_CLIENT_INFO *client_info,
    MHC_API_HANDLE *client_handle)
{
    (void)client_info;
    (void)client_handle;
    return MHC_API_STATUS_OK;
}

MHC_API_STATUS MHC_API_CLIENT_DestroyClient(MHC_API_HANDLE client_handle)
{
    (void)client_handle;
    return MHC_API_STATUS_OK;
}

MHC_API_STATUS MHC_API_SESSION_CreateSession(
    MHC_API_HANDLE client_handle,
    MHC_API_HANDLE *session_handle,
    MHC_API_SESSION_INFO *session_info)
{
    (void)client_handle;
    (void)session_handle;
    (void)session_info;
    return MHC_API_STATUS_OK;
}

MHC_API_STATUS MHC_API_SESSION_AssignConnection(
    MHC_API_HANDLE session_handle,
    MHC_API_MEDIA_CONNECTION media_connection)
{
    (void)session_handle;
    (void)media_connection;
    return MHC_API_STATUS_OK;
}

MHC_API_STATUS MHC_API_SESSION_ResumeSession(MHC_API_HANDLE session_handle)
{
    (void)session_handle;
    return MHC_API_STATUS_OK;
}

MHC_API_STATUS MHC_API_ACNM_GetModuleCount(
    MHC_API_HANDLE session_handle,
    uint16_t *module_count)
{
    (void)session_handle;
    (void)module_count;
    return MHC_API_STATUS_OK;
}

MHC_API_STATUS MHC_API_ACNM_GetModuleInfoByIndex(
    MHC_API_HANDLE session_handle,
    uint16_t module_start_index,
    uint16_t module_info_count,
    MHC_API_NM_MODULE_INFO *module_info,
    uint16_t *total_module_info)
{
    (void)session_handle;
    (void)module_start_index;
    (void)module_info_count;
    (void)module_info;
    (void)total_module_info;
    return MHC_API_STATUS_OK;
}

MHC_API_STATUS MHC_API_ACNM_OpenModuleByName(
    MHC_API_HANDLE session_handle,
    MHC_API_HANDLE *module_handle,
    uint8_t *module_name,
    MHC_API_MODULE_STORAGE_TYPE storage_type,
    MHC_API_TAG storage_data)
{
    (void)session_handle;
    (void)module_handle;
    (void)module_name;
    (void)storage_type;
    (void)storage_data;
    return MHC_API_STATUS_OK;
}

MHC_API_STATUS MHC_API_MODULE_DeleteModule(MHC_API_HANDLE module_handle)
{
    (void)module_handle;
    return MHC_API_STATUS_OK;
}

MHC_API_STATUS MHC_API_MODULE_DeleteModuleSync(MHC_API_HANDLE module_handle)
{
    return GetInstance<AppEngine_mhcclientMock>().MHC_API_MODULE_DeleteModuleSync(module_handle);
}

/* mhcclient.c-specific stubs */
STATUS APIMountStoragePartition(UBYTE *mount_path,
    STORAGE_PARTITIONS_INFO *partition_info,
    ULONG mount_flag,
    FS_MOUNT_OPTIONS_INFO *mount_data)
{
    (void)mount_path;
    (void)partition_info;
    (void)mount_flag;
    (void)mount_data;
    return OK;
}

STATUS ENGAPITransportStreamGetPrimaryFrontEndType(ULONG *type)
{
    (void)type;
    return OK;
}

STATUS APIGetCommonXconnId(XCONNECTION *xconn)
{
    (void)xconn;
    return OK;
}

extern "C" STATUS APIGetXconnByType(XCONNECTION *xconnection,
    XCONNTYPE xconn_type)
{
    (void)xconnection;
    (void)xconn_type;
    return OK;
}
