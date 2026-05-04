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
 * mhcApiMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 26-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for MHC API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#include "mhcApiCommonMock.h"

extern "C" {

/* Mock Function Implementation */
MHC_API_STATUS MHC_GetVersionString(uint8_t * version_string)
{
    return (GetInstance<MhcApiMock>().MHC_GetVersionString(version_string));
}

MHC_API_STATUS MHC_RunLevelRequest(MHC_RUN_LEVEL new_run_level, uint32_t component_handle)
{
    return (GetInstance<MhcApiMock>().MHC_RunLevelRequest(new_run_level, component_handle));
}

MHC_API_STATUS MHC_API_Init(MHC_API_TAG data)
{
    return (GetInstance<MhcApiMock>().MHC_API_Init(data));
}

MHC_API_STATUS MHC_API_Term(MHC_API_TAG data)
{
    return (GetInstance<MhcApiMock>().MHC_API_Term(data));
}

MHC_API_STATUS MHC_API_CLIENT_CreateClient(MHC_API_CLIENT_INFO * client_info, MHC_API_HANDLE * client_handle)
{
    return (GetInstance<MhcApiMock>().MHC_API_CLIENT_CreateClient(client_info, client_handle));
}

MHC_API_STATUS MHC_API_CLIENT_AssignListener(MHC_API_HANDLE client_handle, MHC_API_CLIENT_LISTENER client_listener)
{
    return (GetInstance<MhcApiMock>().MHC_API_CLIENT_AssignListener(client_handle, client_listener));
}

MHC_API_STATUS MHC_API_CLIENT_DestroyClient(MHC_API_HANDLE client_handle)
{
    return (GetInstance<MhcApiMock>().MHC_API_CLIENT_DestroyClient(client_handle));
}

MHC_API_STATUS MHC_API_CLIENT_GetApplicationInformation(MHC_API_HANDLE client_handle,
                                                        uint16_t index_offset,
                                                        uint8_t app_info_count,
                                                        MHC_API_APPLICATION_INFO * app_info,
                                                        uint8_t * total_app_info)
{
    return (GetInstance<MhcApiMock>().MHC_API_CLIENT_GetApplicationInformation(client_handle, index_offset, app_info_count, app_info, total_app_info));
}

MHC_API_STATUS MHC_API_SESSION_CreateSession(MHC_API_HANDLE client_handle,
                                             MHC_API_HANDLE * session_handle,
                                             MHC_API_SESSION_INFO * session_info)
{
    return (GetInstance<MhcApiMock>().MHC_API_SESSION_CreateSession(client_handle, session_handle, session_info));
}

MHC_API_STATUS MHC_API_SESSION_AssignConnection(MHC_API_HANDLE session_handle,
                                                MHC_API_MEDIA_CONNECTION media_connection)
{
    return (GetInstance<MhcApiMock>().MHC_API_SESSION_AssignConnection(session_handle, media_connection));
}

MHC_API_STATUS MHC_API_SESSION_SetPid(MHC_API_HANDLE session_handle, uint16_t new_pid)
{
    return (GetInstance<MhcApiMock>().MHC_API_SESSION_SetPid(session_handle, new_pid));
}

MHC_API_STATUS MHC_API_SESSION_SetProperty(MHC_API_HANDLE session_handle,
                                           MHC_API_SESSION_PROPERTY_TYPE property_type,
                                           MHC_API_SESSION_PROPERTY_INFO * property_info)
{
    return (GetInstance<MhcApiMock>().MHC_API_SESSION_SetProperty(session_handle, property_type, property_info));
}

MHC_API_STATUS MHC_API_SESSION_SuspendSession(MHC_API_HANDLE session_handle)
{
    return (GetInstance<MhcApiMock>().MHC_API_SESSION_SuspendSession(session_handle));
}

MHC_API_STATUS MHC_API_SESSION_ResumeSession(MHC_API_HANDLE session_handle)
{
    return (GetInstance<MhcApiMock>().MHC_API_SESSION_ResumeSession(session_handle));
}

MHC_API_STATUS MHC_API_SESSION_DestroySession(MHC_API_HANDLE session_handle)
{
    return (GetInstance<MhcApiMock>().MHC_API_SESSION_DestroySession(session_handle));
}

MHC_API_STATUS MHC_API_MODULE_OpenModule(MHC_API_HANDLE session_handle,
                                         MHC_API_HANDLE * module_handle,
                                         MHC_API_MODULE_INFO * module_info)
{
    return (GetInstance<MhcApiMock>().MHC_API_MODULE_OpenModule(session_handle, module_handle, module_info));
}

MHC_API_STATUS MHC_API_MODULE_CloseModule(MHC_API_HANDLE module_handle)
{
    return (GetInstance<MhcApiMock>().MHC_API_MODULE_CloseModule(module_handle));
}

MHC_API_STATUS MHC_API_MODULE_MonitorModuleVersion(MHC_API_HANDLE session_handle,
                                                   MHC_API_HANDLE module_handle,
                                                   uint8_t * module_name,
                                                   MHC_API_MODULE_MONITOR_MODE monitor_mode,
                                                   bool using_app_container,
                                                   uint8_t * monitor_storage_location)
{
    return (GetInstance<MhcApiMock>().MHC_API_MODULE_MonitorModuleVersion(session_handle, module_handle, module_name, monitor_mode, using_app_container, monitor_storage_location));
}

MHC_API_STATUS MHC_API_MODULE_MonitorModuleEx(MHC_API_HANDLE module_handle,
                                              MHC_API_MODULE_MONITOR monitor_type,
                                              uint8_t * update_file_path)
{
    return (GetInstance<MhcApiMock>().MHC_API_MODULE_MonitorModuleEx(module_handle, monitor_type, update_file_path));
}

MHC_API_STATUS MHC_API_MODULE_MonitorModule(MHC_API_HANDLE module_handle,
                                            bool monitor_module,
                                            uint8_t * update_file_path)
{
    return (GetInstance<MhcApiMock>().MHC_API_MODULE_MonitorModule(module_handle, monitor_module, update_file_path));
}

MHC_API_STATUS MHC_API_MODULE_DeleteModule(MHC_API_HANDLE module_handle)
{
    return (GetInstance<MhcApiMock>().MHC_API_MODULE_DeleteModule(module_handle));
}

MHC_API_STATUS MHC_API_MODULE_DeleteModuleSync(MHC_API_HANDLE module_handle)
{
    return (GetInstance<MhcApiMock>().MHC_API_MODULE_DeleteModuleSync(module_handle));
}

MHC_API_STATUS MHC_API_SC_GetCount(MHC_API_HANDLE session_handle,
                                   MHC_API_SC_TYPE sc_type,
                                   uint8_t * sc_count)
{
    return (GetInstance<MhcApiMock>().MHC_API_SC_GetCount(session_handle, sc_type, sc_count));
}

MHC_API_STATUS MHC_API_SC_GetInfo(MHC_API_HANDLE session_handle,
                                  MHC_API_SC_TYPE sc_type,
                                  uint16_t sc_info_count,
                                  MHC_API_SC_INFO * sc_info,
                                  uint16_t * total_sc_info)
{
    return (GetInstance<MhcApiMock>().MHC_API_SC_GetInfo(session_handle, sc_type, sc_info_count, sc_info, total_sc_info));
}

MHC_API_STATUS MHC_API_SC_GetDataById(MHC_API_HANDLE session_handle,
                                      uint16_t sc_id,
                                      uint16_t sc_buffer_length,
                                      uint8_t * sc_buffer,
                                      uint16_t * actual_sc_length)
{
    return (GetInstance<MhcApiMock>().MHC_API_SC_GetDataById(session_handle, sc_id, sc_buffer_length, sc_buffer, actual_sc_length));
}

MHC_API_STATUS MHC_API_SC_GetDataByType(MHC_API_HANDLE session_handle,
                                        MHC_API_SC_TYPE sc_type,
                                        uint16_t sc_buffer_length,
                                        uint8_t * sc_buffer,
                                        uint16_t * actual_sc_length)
{
    return (GetInstance<MhcApiMock>().MHC_API_SC_GetDataByType(session_handle, sc_type, sc_buffer_length, sc_buffer, actual_sc_length));
}

MHC_API_STATUS MHC_API_ACBR_GetObjectLength(MHC_API_HANDLE session_handle,
                                            uint16_t offset,
                                            MHC_API_BR_OBJECT_TYPE object_type,
                                            uint16_t * object_length)
{
    return (GetInstance<MhcApiMock>().MHC_API_ACBR_GetObjectLength(session_handle, offset, object_type, object_length));
}

MHC_API_STATUS MHC_API_ACBR_GetObjectData(MHC_API_HANDLE session_handle,
                                          uint16_t offset,
                                          MHC_API_BR_OBJECT_TYPE object_type,
                                          uint16_t buffer_length,
                                          uint8_t * buffer,
                                          uint16_t * actual_object_length)
{
    return (GetInstance<MhcApiMock>().MHC_API_ACBR_GetObjectData(session_handle, offset, object_type, buffer_length, buffer, actual_object_length));
}

MHC_API_STATUS MHC_API_ACNM_GetModuleCount(MHC_API_HANDLE session_handle, uint16_t * module_count)
{
    return (GetInstance<MhcApiMock>().MHC_API_ACNM_GetModuleCount(session_handle, module_count));
}

MHC_API_STATUS MHC_API_ACNM_GetModuleInfoByIndex(MHC_API_HANDLE session_handle,
                                                 uint16_t module_start_index,
                                                 uint16_t module_info_count,
                                                 MHC_API_NM_MODULE_INFO * module_info,
                                                 uint16_t * total_module_info)
{
    return (GetInstance<MhcApiMock>().MHC_API_ACNM_GetModuleInfoByIndex(session_handle, module_start_index, module_info_count, module_info, total_module_info));
}

MHC_API_STATUS MHC_API_ACNM_OpenModuleByName(MHC_API_HANDLE session_handle,
                                             MHC_API_HANDLE * module_handle,
                                             uint8_t * module_name,
                                             MHC_API_MODULE_STORAGE_TYPE storage_type,
                                             MHC_API_TAG storage_data)
{
    return (GetInstance<MhcApiMock>().MHC_API_ACNM_OpenModuleByName(session_handle, module_handle, module_name, storage_type, storage_data));
}

MHC_API_STATUS MHC_API_ACNM_OpenModuleByIndex(MHC_API_HANDLE session_handle,
                                              MHC_API_HANDLE * module_handle,
                                              uint16_t module_index,
                                              MHC_API_MODULE_STORAGE_TYPE storage_type,
                                              MHC_API_TAG storage_data)
{
    return (GetInstance<MhcApiMock>().MHC_API_ACNM_OpenModuleByIndex(session_handle, module_handle, module_index, storage_type, storage_data));
}

MHC_API_STATUS MHC_API_ACNM_GetExtraModuleInfoByName(MHC_API_HANDLE session_handle,
                                                     MHC_API_HANDLE module_handle,
                                                     uint8_t * module_name,
                                                     MHC_API_EXTRA_MODULE_INFO_TYPE extra_module_info_type,
                                                     MHC_API_EXTRA_MODULE_INFO * extra_module_info)
{
    return (GetInstance<MhcApiMock>().MHC_API_ACNM_GetExtraModuleInfoByName(session_handle, module_handle, module_name, extra_module_info_type, extra_module_info));
}

MHC_API_STATUS MHC_API_FreeSectionMemory(MHC_API_TAG section_data)
{
    return (GetInstance<MhcApiMock>().MHC_API_FreeSectionMemory(section_data));
}

MHC_API_STATUS MHC_API_MODULE_GetDownloadProgressInfo(MHC_API_HANDLE module_handle,
                                                      MHC_API_MODULE_DOWNLOAD_PROGRESS_INFO * module_progress_info)
{
    return (GetInstance<MhcApiMock>().MHC_API_MODULE_GetDownloadProgressInfo(module_handle, module_progress_info));
}

} /* extern "C" */