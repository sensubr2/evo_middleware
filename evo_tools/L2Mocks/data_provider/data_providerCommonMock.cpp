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
 * data_providerCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for db_client_api.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "data_providerCommonMock.h"

extern "C" {

/* Mock Function Implementation for Database Client Initialization */
SYSTEM_STATUS DBC_Init(void)
{
    return (GetInstance<data_providerCommonMock>().DBC_Init());
}

/* Mock Function Implementation for Data Provider RMD Initialization */
void DP_RMD_Init()
{
    GetInstance<data_providerCommonMock>().DP_RMD_Init();
}

void DP_RMD_InitGlobals()
{
    GetInstance<data_providerCommonMock>().DP_RMD_InitGlobals();
}

/* Mock Function Implementation for Client Registration and Management */
SYSTEM_STATUS DBC_RegisterClient(DBC_CLIENT_INFO *client_info, DBC_CLIENT_HANDLE *client_handle)
{
    return (GetInstance<data_providerCommonMock>().DBC_RegisterClient(client_info, client_handle));
}

SYSTEM_STATUS DBC_DeRegisterClient(DBC_CLIENT_HANDLE client_handle)
{
    return (GetInstance<data_providerCommonMock>().DBC_DeRegisterClient(client_handle));
}

/* Mock Function Implementation for Database Access Management */
SYSTEM_STATUS DBC_AcquireDBAccess(DBC_CLIENT_HANDLE client_handle, DBC_SOURCE_DB source_db, DBC_DB_ACCESS_TYPE access_type, sqlite3 **db_handle)
{
    return (GetInstance<data_providerCommonMock>().DBC_AcquireDBAccess(client_handle, source_db, access_type, db_handle));
}

SYSTEM_STATUS DBC_ReleaseDBAccess(DBC_CLIENT_HANDLE client_handle, DBC_SOURCE_DB source_db, DBC_DB_ACCESS_TYPE access_type)
{
    return (GetInstance<data_providerCommonMock>().DBC_ReleaseDBAccess(client_handle, source_db, access_type));
}

/* Mock Function Implementation for PVR Client Registration */
SYSTEM_STATUS DBP_RegisterClientHandle(DBC_CLIENT_HANDLE client_handle)
{
    return (GetInstance<data_providerCommonMock>().DBP_RegisterClientHandle(client_handle));
}

/* Mock Function Implementation for Planner Client Interest Registration */
SYSTEM_STATUS DBC_PLANNER_RegisterClientInterest(DBC_CLIENT_HANDLE client_handle, uint8_t num_props, uint32_t *interested_props)
{
    return (GetInstance<data_providerCommonMock>().DBC_PLANNER_RegisterClientInterest(client_handle, num_props, interested_props));
}

/* Mock Function Implementation for PVR Client Count */
USHORT DBC_GetNumPvrClients(void)
{
    return (GetInstance<data_providerCommonMock>().DBC_GetNumPvrClients());
}

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
/* Mock Function Implementation for IBSI Database Access */
SYSTEM_STATUS DBC_IBSI_AcquireDBAccess(DBC_CLIENT_HANDLE client_handle, DBC_IBSI_SOURCE_DB_MASK src_db_mask, DBC_DB_ACCESS_TYPE access_type, sqlite3 **db_handle)
{
    return (GetInstance<data_providerCommonMock>().DBC_IBSI_AcquireDBAccess(client_handle, src_db_mask, access_type, db_handle));
}

SYSTEM_STATUS DBC_IBSI_ReleaseDBAccess(DBC_CLIENT_HANDLE client_handle, DBC_DB_ACCESS_TYPE access_type, sqlite3 **db_handle)
{
    return (GetInstance<data_providerCommonMock>().DBC_IBSI_ReleaseDBAccess(client_handle, access_type, db_handle));
}

/* Mock Function Implementation for IBSI Database Attachment */
SYSTEM_STATUS DBC_IBSI_AttachAvailableDBs(DBC_CLIENT_HANDLE client_handle, sqlite3 **db_handle)
{
    return (GetInstance<data_providerCommonMock>().DBC_IBSI_AttachAvailableDBs(client_handle, db_handle));
}

/* Mock Function Implementation for IBSI Database Acknowledgement */
SYSTEM_STATUS DBC_IBSI_DB_OpenAcknowledgement(DBC_CLIENT_HANDLE client_handle, DBC_IBSI_INFO *ibsi_info)
{
    return (GetInstance<data_providerCommonMock>().DBC_IBSI_DB_OpenAcknowledgement(client_handle, ibsi_info));
}

/* Mock Function Implementation for Database Handle Cleanup */
SYSTEM_STATUS DBC_CleanUpDBHandles(DBC_CLIENT_HANDLE client_handle, DBC_INFO *dbc_info)
{
    return (GetInstance<data_providerCommonMock>().DBC_CleanUpDBHandles(client_handle, dbc_info));
}

SYSTEM_STATUS DBC_CleanUpLangDBHandles(DBC_CLIENT_HANDLE client_handle, DBC_INFO *dbc_info)
{
    return (GetInstance<data_providerCommonMock>().DBC_CleanUpLangDBHandles(client_handle, dbc_info));
}
#endif /* ENABLE_IBSI_SUPPORT && ENABLE_REF_API_SUPPORT */

/* Mock Function Implementation for Content Management */
SYSTEM_STATUS DBP_InsertDeletedContent(DBP_CONTENT_ELEMENT *content_element)
{
    return (GetInstance<data_providerCommonMock>().DBP_InsertDeletedContent(content_element));
}

SYSTEM_STATUS DBP_InsertDVRContent(DBP_CONTENT_ELEMENT *content_element, ULONG num_of_contents, ULONG *prog_ids)
{
    return (GetInstance<data_providerCommonMock>().DBP_InsertDVRContent(content_element, num_of_contents, prog_ids));
}

SYSTEM_STATUS DBP_AddItemToLocalCatalog(DBP_CONTENT_ELEMENT *content_element, ULONG num_of_contents, ULONG *program_ids)
{
    return (GetInstance<data_providerCommonMock>().DBP_AddItemToLocalCatalog(content_element, num_of_contents, program_ids));
}

SYSTEM_STATUS DBP_AddIPItemToLocalCatalog(DBP_CONTENT_ELEMENT *content_element, ULONG program_id)
{
    return (GetInstance<data_providerCommonMock>().DBP_AddIPItemToLocalCatalog(content_element, program_id));
}

SYSTEM_STATUS DBP_AddContent(DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_programs, ULONG *xtv_prog_id)
{
    return (GetInstance<data_providerCommonMock>().DBP_AddContent(update_content_element, num_of_programs, xtv_prog_id));
}

/* Mock Function Implementation for Content Deletion */
SYSTEM_STATUS DBP_DeleteContent(ULONG program_id)
{
    return (GetInstance<data_providerCommonMock>().DBP_DeleteContent(program_id));
}

SYSTEM_STATUS DP_DB_DeleteContent(DP_DEL_CONTENT *del_content)
{
    return (GetInstance<data_providerCommonMock>().DP_DB_DeleteContent(del_content));
}

SYSTEM_STATUS DBP_DeleteDVRContent(DBP_CONTENT_ELEMENT *content_element, UBYTE *filter_str)
{
    return (GetInstance<data_providerCommonMock>().DBP_DeleteDVRContent(content_element, filter_str));
}

SYSTEM_STATUS DBP_DeleteLocalCatalog(DP_DEL_CONTENT *program_content, USHORT num_of_contents)
{
    return (GetInstance<data_providerCommonMock>().DBP_DeleteLocalCatalog(program_content, num_of_contents));
}

/* Mock Function Implementation for Content Retrieval */
SYSTEM_STATUS DBP_GetContent(DBP_CONTENT_REQUEST *content_request, DBP_CONTENT_RESULT *content_result)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetContent(content_request, content_result));
}

SYSTEM_STATUS DBP_GetContentBySqlQuery(DBP_CONTENT_REQUEST *content_request, DBP_CONTENT_RESULT *content_result)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetContentBySqlQuery(content_request, content_result));
}

/* Mock Function Implementation for Content Updates */
SYSTEM_STATUS DBP_UpdateContent(DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_programs)
{
    return (GetInstance<data_providerCommonMock>().DBP_UpdateContent(filter_content_element, update_content_element, num_of_programs));
}

SYSTEM_STATUS DBP_UpdatePVRContent(DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_contents)
{
    return (GetInstance<data_providerCommonMock>().DBP_UpdatePVRContent(filter_content_element, update_content_element, num_of_contents));
}

SYSTEM_STATUS DBP_UpdateContentToLocalCatalog(DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element)
{
    return (GetInstance<data_providerCommonMock>().DBP_UpdateContentToLocalCatalog(filter_content_element, update_content_element));
}

SYSTEM_STATUS DBP_UpdateDVRContent(DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_contents)
{
    return (GetInstance<data_providerCommonMock>().DBP_UpdateDVRContent(filter_content_element, update_content_element, num_of_contents));
}

/* Mock Function Implementation for Content Count and Query */
SYSTEM_STATUS DBP_GetContentCount(DBP_CONTENT_ELEMENT *filter_content_element, ULONG *total_count)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetContentCount(filter_content_element, total_count));
}

SYSTEM_STATUS DBP_GetContentCountByFilter(UBYTE *filter, ULONG *result_count)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetContentCountByFilter(filter, result_count));
}

SYSTEM_STATUS DBP_GetContentCountEx(DBP_CONTENT_REQUEST_RESULT *req_res)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetContentCountEx(req_res));
}

/* Mock Function Implementation for Query Formatting */
ULONG DBP_FormatContentQuery(DBP_CONTENT_ELEMENT *where_props, UBYTE *sql_query)
{
    return (GetInstance<data_providerCommonMock>().DBP_FormatContentQuery(where_props, sql_query));
}

ULONG DBP_FormatWhereQueryUsingSingleConjunction(DBP_CONTENT_ELEMENT *where_props, UBYTE *conjunction, UBYTE *sql_query)
{
    return (GetInstance<data_providerCommonMock>().DBP_FormatWhereQueryUsingSingleConjunction(where_props, conjunction, sql_query));
}

ULONG DBP_FormatContentQueryEx(DBP_DB_TYPE db_type, DBP_CONTENT_ELEMENT *where_props, UBYTE *m_operator, UBYTE *conjunction, UBYTE *sql_query)
{
    return (GetInstance<data_providerCommonMock>().DBP_FormatContentQueryEx(db_type, where_props, m_operator, conjunction, sql_query));
}

/* Mock Function Implementation for Change Process */
SYSTEM_STATUS DBP_StartChangeProcess(ULONG prog_id)
{
    return (GetInstance<data_providerCommonMock>().DBP_StartChangeProcess(prog_id));
}

SYSTEM_STATUS DBP_FinishChangeProcess(ULONG prog_id, BOOLEAN commit)
{
    return (GetInstance<data_providerCommonMock>().DBP_FinishChangeProcess(prog_id, commit));
}

/* Mock Function Implementation for Property Management */
SYSTEM_STATUS DBP_SetValueForProgID(ULONG program_id, DBP_CONTENT_PROPERTY *update_prop)
{
    return (GetInstance<data_providerCommonMock>().DBP_SetValueForProgID(program_id, update_prop));
}

SYSTEM_STATUS DBP_GetProgramIDFromEventRef(DVB_EVENT_REF *event_ref, ULONG time_val, BOOLEAN use_start_time, ULONG *program_id, BOOLEAN *is_rb)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetProgramIDFromEventRef(event_ref, time_val, use_start_time, program_id, is_rb));
}

SYSTEM_STATUS DBP_GetContentProperties(ULONG prog_id, DBP_CONTENT_ELEMENT *result)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetContentProperties(prog_id, result));
}

SYSTEM_STATUS DBP_GetCDSProperties(ULONG prog_id, void *res_hndl, DBP_CONTENT_ELEMENT *res_data)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetCDSProperties(prog_id, res_hndl, res_data));
}

#if defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) || defined (ENABLE_CDVR_CACHE_SUPPORT)
/* Mock Function Implementation for PVR Task Events */
SYSTEM_STATUS PVR_PostEventToPVRTask(uint32_t event, const void *payload, uint32_t payload_length)
{
    return (GetInstance<data_providerCommonMock>().PVR_PostEventToPVRTask(event, payload, payload_length));
}
#endif

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
/* Mock Function Implementation for Media Object Management */
SYSTEM_STATUS PVRDB_GetMediaObject(UBYTE *media, USHORT *len, LOCATOR *locator)
{
    return (GetInstance<data_providerCommonMock>().PVRDB_GetMediaObject(media, len, locator));
}

SYSTEM_STATUS PVRDB_RegisterWithDBC(void)
{
    return (GetInstance<data_providerCommonMock>().PVRDB_RegisterWithDBC());
}

#ifdef ENABLE_EXTENDED_MHSI_SUPPORT
SYSTEM_STATUS PVRDB_HandleDBNotification(uint32_t event, void *payload)
{
    return (GetInstance<data_providerCommonMock>().PVRDB_HandleDBNotification(event, payload));
}
#endif

#ifdef ENABLE_IBSI_SUPPORT
SYSTEM_STATUS PVRDB_GetMediaObjectEx(UBYTE *media, USHORT *len, ULONG content_id, ULONG evt_start_time, ULONG evt_end_time)
{
    return (GetInstance<data_providerCommonMock>().PVRDB_GetMediaObjectEx(media, len, content_id, evt_start_time, evt_end_time));
}

SYSTEM_STATUS PVRDB_GetServiceLogoEx(UBYTE *media, USHORT *len, LOCATOR *locator)
{
    return (GetInstance<data_providerCommonMock>().PVRDB_GetServiceLogoEx(media, len, locator));
}

SYSTEM_STATUS PVRDB_GetTertiaryMetadata(ULONG content_id, ULONG evt_start_time, ULONG evt_end_time, DP_TERTIARY_METADATA *tertiary_metadata)
{
    return (GetInstance<data_providerCommonMock>().PVRDB_GetTertiaryMetadata(content_id, evt_start_time, evt_end_time, tertiary_metadata));
}
#endif
#endif

/* Mock Function Implementation for Number Properties */
SYSTEM_STATUS DBP_GetNumberPropertiesByEvtRef(DVB_EVENT_REF *event_ref, ULONG time_val, EMD_PLANNER_PROP *pvr_prop_list, ULONG *int_result_list, USHORT *no_of_properties)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetNumberPropertiesByEvtRef(event_ref, time_val, pvr_prop_list, int_result_list, no_of_properties));
}

SYSTEM_STATUS DBP_GetNumberPropertiesByEvtRefForSFRB(DVB_EVENT_REF *event_ref, ULONG time_val, EMD_PLANNER_PROP *pvr_prop_list, ULONG *int_result_list, USHORT *no_of_properties)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetNumberPropertiesByEvtRefForSFRB(event_ref, time_val, pvr_prop_list, int_result_list, no_of_properties));
}

/* Mock Function Implementation for System Mode Management */
void DBP_SetCurrentSystemMode(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE new_mode)
{
    GetInstance<data_providerCommonMock>().DBP_SetCurrentSystemMode(db_type, new_mode);
}

DVR_SYSTEM_MODE DBP_GetCurrentSystemMode(void)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetCurrentSystemMode());
}

void DBP_SetSystemMode(DVR_SYSTEM_MODE new_mode)
{
    GetInstance<data_providerCommonMock>().DBP_SetSystemMode(new_mode);
}

DVR_SYSTEM_MODE DBP_GetCurrentDVRSystemMode(void)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetCurrentDVRSystemMode());
}

void DBP_SetCurrentDVRSystemMode(DVR_SYSTEM_MODE new_mode)
{
    GetInstance<data_providerCommonMock>().DBP_SetCurrentDVRSystemMode(new_mode);
}

/* Mock Function Implementation for Configuration and State Management */
uint32_t PVRDB_CFG_GetReadHandleCount(void)
{
    return (GetInstance<data_providerCommonMock>().PVRDB_CFG_GetReadHandleCount());
}

uint32_t SIGNUP_CFG_GetReadHandleCount(void)
{
    return (GetInstance<data_providerCommonMock>().SIGNUP_CFG_GetReadHandleCount());
}

void DBP_StopDeviceActivity(USHORT old_state)
{
    GetInstance<data_providerCommonMock>().DBP_StopDeviceActivity(old_state);
}

void DBP_ConfirmStopDeviceActivity(void)
{
    GetInstance<data_providerCommonMock>().DBP_ConfirmStopDeviceActivity();
}

void DBP_SetStorageState(BOOLEAN is_storage_active)
{
    GetInstance<data_providerCommonMock>().DBP_SetStorageState(is_storage_active);
}

void DBP_GetStorageState(BOOLEAN *is_storage_active)
{
    GetInstance<data_providerCommonMock>().DBP_GetStorageState(is_storage_active);
}

/* Mock Function Implementation for Content Deletion by Filter */
SYSTEM_STATUS DBP_DeleteContentByFilter(DBP_DELETE_REQUEST *delete_request, ULONG user_ctx)
{
    return (GetInstance<data_providerCommonMock>().DBP_DeleteContentByFilter(delete_request, user_ctx));
}

#ifdef ENABLE_SYNC_AND_GO
/* Mock Function Implementation for Transcode Content Management */
SYSTEM_STATUS DBP_UpdateTranscodeContent(DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_contents)
{
    return (GetInstance<data_providerCommonMock>().DBP_UpdateTranscodeContent(filter_content_element, update_content_element, num_of_contents));
}

SYSTEM_STATUS DBP_DeleteTranscodeContent(DBP_CONTENT_ELEMENT *content_element, UBYTE *filter_str)
{
    return (GetInstance<data_providerCommonMock>().DBP_DeleteTranscodeContent(content_element, filter_str));
}

SYSTEM_STATUS DBP_InsertTranscodeContent(DBP_CONTENT_ELEMENT *content_element, ULONG num_of_contents, ULONG *prog_ids)
{
    return (GetInstance<data_providerCommonMock>().DBP_InsertTranscodeContent(content_element, num_of_contents, prog_ids));
}

SYSTEM_STATUS DBP_AddTranscodeContent(DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_programs, ULONG *xtv_prog_id)
{
    return (GetInstance<data_providerCommonMock>().DBP_AddTranscodeContent(update_content_element, num_of_programs, xtv_prog_id));
}

SYSTEM_STATUS DBP_AddTranscodeContentFromXTV(DBP_CONTENT_ELEMENT *content_element, ULONG num_of_contents)
{
    return (GetInstance<data_providerCommonMock>().DBP_AddTranscodeContentFromXTV(content_element, num_of_contents));
}
#endif

/* Mock Function Implementation for Extended Content Properties */
SYSTEM_STATUS DBP_GetContentPropertiesEx(DBP_CONTENT_REQUEST_RESULT *req_res)
{
    return (GetInstance<data_providerCommonMock>().DBP_GetContentPropertiesEx(req_res));
}

SYSTEM_STATUS DBP_Util_IsEventBooked(ULONG rec_booking_status, ULONG content_status, ULONG xtv_event_status, BOOLEAN *is_event_booked)
{
    return (GetInstance<data_providerCommonMock>().DBP_Util_IsEventBooked(rec_booking_status, content_status, xtv_event_status, is_event_booked));
}

SYSTEM_STATUS DBP_DeleteContentEx(DBP_CONTENT_REQUEST *req)
{
    return (GetInstance<data_providerCommonMock>().DBP_DeleteContentEx(req));
}

/* Mock Function Implementation for Miscellaneous Actions */
SYSTEM_STATUS DBP_MiscAction(DBP_MISC_ACTION action, void *p_data)
{
    return (GetInstance<data_providerCommonMock>().DBP_MiscAction(action, p_data));
}

SYSTEM_STATUS DBP_IsValidMediaURL(UBYTE *media_string, USHORT string_length)
{
    return (GetInstance<data_providerCommonMock>().DBP_IsValidMediaURL(media_string, string_length));
}

ULONG DBP_UTIL_GetEpisodeNumberFromEventTitle(UBYTE *event_title, USHORT length)
{
    return (GetInstance<data_providerCommonMock>().DBP_UTIL_GetEpisodeNumberFromEventTitle(event_title, length));
}

SYSTEM_STATUS DBP_UpdateSeriesEpisodeItem(uint32_t series_id)
{
    return (GetInstance<data_providerCommonMock>().DBP_UpdateSeriesEpisodeItem(series_id));
}

STATUS DBSAdapter_Init(void)
{
    return (GetInstance<data_providerCommonMock>().DBSAdapter_Init());
}

STATUS DBSAdapter_SetStorageConfigParams(void)
{
    return (GetInstance<data_providerCommonMock>().DBSAdapter_SetStorageConfigParams());
}

DBC_CLIENT_HANDLE DBSAdapter_GetClientHandle(void)
{
    return (GetInstance<data_providerCommonMock>().DBSAdapter_GetClientHandle());
}

/* Mock Function Implementation for Service List Management */
SYSTEM_STATUS DBS_API_UpdateList(DBC_CLIENT_HANDLE client_handle, DBS_DB_TYPE db_type)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_UpdateList(client_handle, db_type));
}

SYSTEM_STATUS DBS_API_CommitList(DBC_CLIENT_HANDLE client_handle, void *service_list, DBS_DB_TYPE db_type)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_CommitList(client_handle, service_list, db_type));
}

/* Mock Function Implementation for NIT Authorization */
SYSTEM_STATUS DBS_API_GetNITAuthorizationStatus(DBS_UNAUTHORIZE_NIT_TABLE_STATUS *nit_status)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_GetNITAuthorizationStatus(nit_status));
}

/* Mock Function Implementation for SI Table Load Status */
SYSTEM_STATUS DBS_API_SetSITableLoadStatus(uint32_t table_id, bool load_status)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_SetSITableLoadStatus(table_id, load_status));
}

void DBS_API_GetSITableLoadStatus(uint32_t table_id, bool *load_status)
{
    GetInstance<data_providerCommonMock>().DBS_API_GetSITableLoadStatus(table_id, load_status);
}

/* Mock Function Implementation for Service Type Utilities */
uint32_t DBS_API_GetServTypeMaskFromServType(uint32_t service_type)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_GetServTypeMaskFromServType(service_type));
}

uint32_t DBS_API_GetServiceTypeFromMask(uint32_t service_type_mask)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_GetServiceTypeFromMask(service_type_mask));
}

/* Mock Function Implementation for EIT Schedule Management */
SYSTEM_STATUS DBS_API_EnableAllEITScheduleInfo(void)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_EnableAllEITScheduleInfo());
}

SYSTEM_STATUS DBS_API_DisableAllEITScheduleInfo(void)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_DisableAllEITScheduleInfo());
}

SYSTEM_STATUS DBS_API_DisableEITScheduleInfo(uint8_t delivery_tag)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_DisableEITScheduleInfo(delivery_tag));
}

/* Mock Function Implementation for EPG Service Information */
SYSTEM_STATUS DBS_API_GetEPGServiceInfoByLocator(LOCATOR *service_locator, EPG_SERVICE_INFO *serv_info, EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info, USHORT *serv_index)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_GetEPGServiceInfoByLocator(service_locator, serv_info, ex_dvb_serv_info, serv_index));
}

SYSTEM_STATUS DBS_API_GetEPGServiceInfoByLCN(USHORT pseudo_ch, EPG_SERVICE_INFO *serv_info, EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info, USHORT *serv_index)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_GetEPGServiceInfoByLCN(pseudo_ch, serv_info, ex_dvb_serv_info, serv_index));
}

SYSTEM_STATUS DBS_API_GetEPGServiceInfoForAlternateService(LOCATOR *service_locator, EPG_SERVICE_INFO *serv_info)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_GetEPGServiceInfoForAlternateService(service_locator, serv_info));
}

/* Mock Function Implementation for Service List Filtering */
SYSTEM_STATUS DBS_API_CreateFilteredList(DBS_DB_SERVICE_TYPE db_service_type, EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *sort_criteria, DBS_FILTERED_LIST *filtered_list)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_CreateFilteredList(db_service_type, filter, sort_criteria, filtered_list));
}

/* Mock Function Implementation for Database Reset */
SYSTEM_STATUS DBS_API_ResetDb(DBS_DB_SERVICE_TYPE db_service_type)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_ResetDb(db_service_type));
}

/* Mock Function Implementation for Language Update Notification */
void DBS_API_NotifyLangUpdateToClient(void)
{
    GetInstance<data_providerCommonMock>().DBS_API_NotifyLangUpdateToClient();
}

/* Mock Function Implementation for Service Profile Management */
SYSTEM_STATUS DBS_API_UpdateServiceInActiveProfile(BOOLEAN is_set_service_in_active_profile_bit)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_UpdateServiceInActiveProfile(is_set_service_in_active_profile_bit));
}

/* Mock Function Implementation for Service Logo Management */
SYSTEM_STATUS DBS_API_GetLogoFilePathUsingServiceRef(DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file)
{
    return (GetInstance<data_providerCommonMock>().DBS_API_GetLogoFilePathUsingServiceRef(logo_file));
}

/* Mock Function Implementation for Service List Management */
STATUS DBUTIL_GetServiceInfoAtIndex(UBYTE list_id, USHORT service_index, EPG_SERVICE_INFO *serv_info)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetServiceInfoAtIndex(list_id, service_index, serv_info));
}

STATUS DBUTIL_RemoveServiceList(UBYTE list_id)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_RemoveServiceList(list_id));
}

STATUS DBUTIL_AddService(UBYTE list_id, USHORT service_index, LOCATOR *locator, SERVICE_CHANNEL_NUM channel_number)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_AddService(list_id, service_index, locator, channel_number));
}

STATUS DBUTIL_SetService(UBYTE list_id, USHORT service_index, LOCATOR *loc, SERVICE_CHANNEL_NUM channel_number, EPG_SERVICE_INFO *serv_info)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_SetService(list_id, service_index, loc, channel_number, serv_info));
}

STATUS DBUTIL_RemoveServiceAtIndex(UBYTE list_id, USHORT service_index, EPG_SERVICE_INFO *serv_info)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_RemoveServiceAtIndex(list_id, service_index, serv_info));
}

STATUS DBUTIL_RemoveAllService(UBYTE list_id)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_RemoveAllService(list_id));
}

/* Mock Function Implementation for Service Marking */
STATUS DBUTIL_RemoveAllMarkedServices(UBYTE list_id)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_RemoveAllMarkedServices(list_id));
}

STATUS DBUTIL_MarkFirstNNonStoredItems(UBYTE list_id, USHORT size, USHORT *marked_services)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_MarkFirstNNonStoredItems(list_id, size, marked_services));
}

BOOLEAN DBUTIL_GetMarkedState(USHORT service_index, UBYTE list_id)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetMarkedState(service_index, list_id));
}

STATUS DBUTIL_MarkUnmarkServiceAtIndex(USHORT service_index, UBYTE list_id, UBYTE mark_id)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_MarkUnmarkServiceAtIndex(service_index, list_id, mark_id));
}

STATUS DBUTIL_MarkUnMarkAllServices(UBYTE list_id, UBYTE mark_id)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_MarkUnMarkAllServices(list_id, mark_id));
}

/* Mock Function Implementation for Service Information Retrieval */
STATUS DBUTIL_GetServiceInfoByLCN(SERVICE_CHANNEL_NUM channel_num, EPG_SERVICE_INFO *serv_info, EXTENDED_DVB_SERVICE_INFO *ext_service_info, USHORT *service_index)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetServiceInfoByLCN(channel_num, serv_info, ext_service_info, service_index));
}

STATUS DBUTIL_GetServiceInfoByLocator(LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info, EXTENDED_DVB_SERVICE_INFO *ext_service_info, USHORT *service_index)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetServiceInfoByLocator(serv_loc, serv_info, ext_service_info, service_index));
}

STATUS DBUTIL_GetAlternateServiceLocator(DP_ALTERNATE_SERVICE_FILTER_TYPE filter_type, LOCATOR *src_locator)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetAlternateServiceLocator(filter_type, src_locator));
}

/* Mock Function Implementation for EIT and Service Properties */
BOOLEAN DBUTIL_IsEITLoaded(LOCATOR *src_locator)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_IsEITLoaded(src_locator));
}

STATUS DBUTIL_GetServiceName(LOCATOR *serv_loc, UBYTE *service_name, USHORT *length)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetServiceName(serv_loc, service_name, length));
}

STATUS DBUTIL_GetServiceProviderName(LOCATOR *serv_loc, UBYTE *serv_provider, USHORT *length)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetServiceProviderName(serv_loc, serv_provider, length));
}

STATUS DBUTIL_GetServiceDescription(LOCATOR *serv_loc, UBYTE *serv_desc, USHORT *length)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetServiceDescription(serv_loc, serv_desc, length));
}

STATUS DBUTIL_GetPrivateEPGInfoBits(LOCATOR *serv_loc, int descriptor_Tag, UBYTE *epg_info, USHORT *length)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetPrivateEPGInfoBits(serv_loc, descriptor_Tag, epg_info, length));
}

STATUS DBUTIL_GetTimeshiftAvailableInfo(LOCATOR *serv_loc, BOOLEAN *timeshift_available)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetTimeshiftAvailableInfo(serv_loc, timeshift_available));
}

/* Mock Function Implementation for Service Type and Locator */
STATUS DBUTIL_GetServiceLocatorFromType(SERVICE_TYPE svc_type, LOCATOR *serv_locator)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetServiceLocatorFromType(svc_type, serv_locator));
}

STATUS DBUTIL_IsLCNPresent(USHORT pseudo_ch, BOOLEAN *found)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_IsLCNPresent(pseudo_ch, found));
}

STATUS DBUTIL_IsServicePresent(LOCATOR *service_locator, BOOLEAN *found)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_IsServicePresent(service_locator, found));
}

STATUS DBUTIL_IsServicePresentInONSStored(LOCATOR *service_locator, BOOLEAN *is_found)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_IsServicePresentInONSStored(service_locator, is_found));
}

STATUS DBUTIL_IsServicePresentInONS(LOCATOR *service_locator, BOOLEAN *is_found)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_IsServicePresentInONS(service_locator, is_found));
}

/* Mock Function Implementation for List Details and Updates */
STATUS DBUTIL_GetListDetailsFromListId(UBYTE list_id, SLM_RECORD *slm_record)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetListDetailsFromListId(list_id, slm_record));
}

STATUS DBUTIL_UpdateSLM(UBYTE *sql_query, UBYTE *filter_string, UBYTE fav_user_id, EPG_SERVICE_LIST *serv_list)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_UpdateSLM(sql_query, filter_string, fav_user_id, serv_list));
}

/* Mock Function Implementation for CMDC Service Delivery */
STATUS DBUTIL_GetCMDCService_DeliveryParams(SERVICE_REF *service_ref, IP_DELIVERY_DESC_EX *ip_delivery_params)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetCMDCService_DeliveryParams(service_ref, ip_delivery_params));
}

/* Mock Function Implementation for Service Search and Management */
BOOLEAN DBUTIL_FindService(FIND_TYPE type, LOCATOR *locator, SERVICE_CHANNEL_NUM *chan_num, UBYTE list_id, USHORT *service_index)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_FindService(type, locator, chan_num, list_id, service_index));
}

STATUS DBUTIL_RemoveUser(USHORT user_id)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_RemoveUser(user_id));
}

STATUS BLOCKED_CommitIntoDB(NVRAM_BLOCKED_CHANNEL *block_list)
{
    return (GetInstance<data_providerCommonMock>().BLOCKED_CommitIntoDB(block_list));
}

/* Mock Function Implementation for Frontend and Service Count */
STATUS DBUTIL_GetNumServiceBasedOnFrontEnd(FRONTEND_TYPE front_end_type, USHORT *num_services)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetNumServiceBasedOnFrontEnd(front_end_type, num_services));
}

STATUS DBUTIL_GetRestartWindowDepth(LOCATOR *serv_loc, ULONG *window_depth)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetRestartWindowDepth(serv_loc, window_depth));
}

/* Mock Function Implementation for Service List Operations */
SHORT DBUTIL_GetFirstFreeSlot(UBYTE list_id)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetFirstFreeSlot(list_id));
}

STATUS DBUTIL_DeFragmentServiceList(UBYTE list_id)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_DeFragmentServiceList(list_id));
}

STATUS DBUTIL_MoveService(UBYTE list_id, USHORT from_index, USHORT to_index)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_MoveService(list_id, from_index, to_index));
}

STATUS DBUTIL_SwapService(UBYTE list_id, USHORT index1, USHORT index2)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_SwapService(list_id, index1, index2));
}

STATUS DBUTIL_GetLCNAtIndex(UBYTE list_id, USHORT service_index, SERVICE_CHANNEL_NUM *channel_num)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetLCNAtIndex(list_id, service_index, channel_num));
}

/* Mock Function Implementation for Callback Functions */
int DBUTIL_FindItemCallback(FIND_ITEM_CB *cb_data, int argc, char** argv, char** azColName)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_FindItemCallback(cb_data, argc, argv, azColName));
}

STATUS DBUTIL_IsLCNPresentInONSStored(USHORT *lcn, BOOLEAN *is_found)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_IsLCNPresentInONSStored(lcn, is_found));
}

int DBUTIL_GetListSizeCallback(USHORT *size, int argc, char** argv, char** azColName)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_GetListSizeCallback(size, argc, argv, azColName));
}

/* Mock Function Implementation for Service List Creation and Copy */
STATUS DBUTIL_CreateServiceList(DVB_SERVICE_FILTER *serv_list_filter, DVB_SERVICE_REF *serv_ref_list, USHORT *serv_ref_list_size)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_CreateServiceList(serv_list_filter, serv_ref_list, serv_ref_list_size));
}

USHORT DBUTIL_CopyEPGServiceList(UBYTE dst_list_id, UBYTE src_list_id, USHORT oper_mask)
{
    return (GetInstance<data_providerCommonMock>().DBUTIL_CopyEPGServiceList(dst_list_id, src_list_id, oper_mask));
}

/* Mock Function Implementation for DP_API Configuration */
SYSTEM_STATUS DP_API_SetConfigParams(DP_API_CONFIG_PARAMS config_params, void *value)
{
    return (GetInstance<data_providerCommonMock>().DP_API_SetConfigParams(config_params, value));
}

/* Mock Function Implementation for DPPService Configuration */
SYSTEM_STATUS DPPService_API_GetLCNCount(int32_t* count)
{
    return (GetInstance<data_providerCommonMock>().DPPService_API_GetLCNCount(count));
}

SYSTEM_STATUS DPPService_API_GetLCNByServiceKey(char* service_id, USHORT *pseudo_ch)
{
    return (GetInstance<data_providerCommonMock>().DPPService_API_GetLCNByServiceKey(service_id, pseudo_ch));
}

/* Mock Function Implementation for Blocked Channel Handling */
STATUS ENGAPIBlockedHandleCurrentChannel(USHORT lcn)
{
    return (GetInstance<data_providerCommonMock>().ENGAPIBlockedHandleCurrentChannel(lcn));
}

}
