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
 * data_providerCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for db_client_api.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef DATA_PROVIDER_MOCK_HEADER
#define DATA_PROVIDER_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include <stdbool.h>
#include "EvoMockBase.h"

/* To add the Header included in the original db_client_api.h file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

#if 1
#include "type.h"

#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"

/* CMCF Includes */
#include "system_common.h"

/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_internal.h"
#include "dp_query.h"

#include "service_internal.h"
#include "service_db_cfg.h"
#include "service_db.h"

#include "blocked.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "onsim.h"
#include "favourites.h"
#include "dvbsim.h"
#include "locator.h"
#include "storage.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "service_query.h"
#include "dbutil.h"
#else
#include "type.h"


#include "blocked.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "onsim.h"
#include "favourites.h"
#include "dvbsim.h"

#include "locator.h"
#include "dbsadapter.h"
#include "service_api.h"
#include "xtvtypes.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"
#include "apidbm.h"
#include "servicequery.h"


#include "system_common.h"
#include "dp_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "sqlite3.h"

//#include "service_query.h"
#include "dbutil.h"

#include "dp_internal.h"
#include "dp_db_planner.h"
#include "service_db_cfg.h"
#include "service_query.h"
#endif



#ifdef __cplusplus
}
#endif

using namespace ::testing;

class data_providerCommonMock : public EvoModuleMock
{
public:
    virtual ~data_providerCommonMock(){}

    /* Mock APIs for Database Client Initialization */
    MOCK_METHOD(SYSTEM_STATUS, DBC_Init, (), ());

    /* Mock APIs for Data Provider RMD Initialization */
    MOCK_METHOD(void, DP_RMD_Init, (), ());
    MOCK_METHOD(void, DP_RMD_InitGlobals, (), ());

    /* Mock APIs for Client Registration and Management */
    MOCK_METHOD(SYSTEM_STATUS, DBC_RegisterClient, (DBC_CLIENT_INFO *client_info, DBC_CLIENT_HANDLE *client_handle), ());
    MOCK_METHOD(SYSTEM_STATUS, DBC_DeRegisterClient, (DBC_CLIENT_HANDLE client_handle), ());

    /* Mock APIs for Database Access Management */
    MOCK_METHOD(SYSTEM_STATUS, DBC_AcquireDBAccess, (DBC_CLIENT_HANDLE client_handle, DBC_SOURCE_DB source_db, DBC_DB_ACCESS_TYPE access_type, sqlite3 **db_handle), ());
    MOCK_METHOD(SYSTEM_STATUS, DBC_ReleaseDBAccess, (DBC_CLIENT_HANDLE client_handle, DBC_SOURCE_DB source_db, DBC_DB_ACCESS_TYPE access_type), ());

    /* Mock APIs for PVR Client Registration */
    MOCK_METHOD(SYSTEM_STATUS, DBP_RegisterClientHandle, (DBC_CLIENT_HANDLE client_handle), ());

    /* Mock APIs for Planner Client Interest Registration */
    MOCK_METHOD(SYSTEM_STATUS, DBC_PLANNER_RegisterClientInterest, (DBC_CLIENT_HANDLE client_handle, uint8_t num_props, uint32_t *interested_props), ());

    /* Mock APIs for PVR Client Count */
    MOCK_METHOD(USHORT, DBC_GetNumPvrClients, (), ());

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    /* Mock APIs for IBSI Database Access */
    MOCK_METHOD(SYSTEM_STATUS, DBC_IBSI_AcquireDBAccess, (DBC_CLIENT_HANDLE client_handle, DBC_IBSI_SOURCE_DB_MASK src_db_mask, DBC_DB_ACCESS_TYPE access_type, sqlite3 **db_handle), ());
    MOCK_METHOD(SYSTEM_STATUS, DBC_IBSI_ReleaseDBAccess, (DBC_CLIENT_HANDLE client_handle, DBC_DB_ACCESS_TYPE access_type, sqlite3 **db_handle), ());

    /* Mock APIs for IBSI Database Attachment */
    MOCK_METHOD(SYSTEM_STATUS, DBC_IBSI_AttachAvailableDBs, (DBC_CLIENT_HANDLE client_handle, sqlite3 **db_handle), ());

    /* Mock APIs for IBSI Database Acknowledgement */
    MOCK_METHOD(SYSTEM_STATUS, DBC_IBSI_DB_OpenAcknowledgement, (DBC_CLIENT_HANDLE client_handle, DBC_IBSI_INFO *ibsi_info), ());

    /* Mock APIs for Database Handle Cleanup */
    MOCK_METHOD(SYSTEM_STATUS, DBC_CleanUpDBHandles, (DBC_CLIENT_HANDLE client_handle, DBC_INFO *dbc_info), ());
    MOCK_METHOD(SYSTEM_STATUS, DBC_CleanUpLangDBHandles, (DBC_CLIENT_HANDLE client_handle, DBC_INFO *dbc_info), ());
#endif /* ENABLE_IBSI_SUPPORT && ENABLE_REF_API_SUPPORT */

    /* Mock APIs for Content Management */
    MOCK_METHOD(SYSTEM_STATUS, DBP_InsertDeletedContent, (DBP_CONTENT_ELEMENT *content_element), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_InsertDVRContent, (DBP_CONTENT_ELEMENT *content_element, ULONG num_of_contents, ULONG *prog_ids), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_AddItemToLocalCatalog, (DBP_CONTENT_ELEMENT *content_element, ULONG num_of_contents, ULONG *program_ids), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_AddIPItemToLocalCatalog, (DBP_CONTENT_ELEMENT *content_element, ULONG program_id), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_AddContent, (DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_programs, ULONG *xtv_prog_id), ());

    /* Mock APIs for Content Deletion */
    MOCK_METHOD(SYSTEM_STATUS, DBP_DeleteContent, (ULONG program_id), ());
    MOCK_METHOD(SYSTEM_STATUS, DP_DB_DeleteContent, (DP_DEL_CONTENT *del_content), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_DeleteDVRContent, (DBP_CONTENT_ELEMENT *content_element, UBYTE *filter_str), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_DeleteLocalCatalog, (DP_DEL_CONTENT *program_content, USHORT num_of_contents), ());

    /* Mock APIs for Content Retrieval */
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetContent, (DBP_CONTENT_REQUEST *content_request, DBP_CONTENT_RESULT *content_result), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetContentBySqlQuery, (DBP_CONTENT_REQUEST *content_request, DBP_CONTENT_RESULT *content_result), ());

    /* Mock APIs for Content Updates */
    MOCK_METHOD(SYSTEM_STATUS, DBP_UpdateContent, (DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_programs), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_UpdatePVRContent, (DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_contents), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_UpdateContentToLocalCatalog, (DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_UpdateDVRContent, (DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_contents), ());

    /* Mock APIs for Content Count and Query */
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetContentCount, (DBP_CONTENT_ELEMENT *filter_content_element, ULONG *total_count), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetContentCountByFilter, (UBYTE *filter, ULONG *result_count), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetContentCountEx, (DBP_CONTENT_REQUEST_RESULT *req_res), ());

    /* Mock APIs for Query Formatting */
    MOCK_METHOD(ULONG, DBP_FormatContentQuery, (DBP_CONTENT_ELEMENT *where_props, UBYTE *sql_query), ());
    MOCK_METHOD(ULONG, DBP_FormatWhereQueryUsingSingleConjunction, (DBP_CONTENT_ELEMENT *where_props, UBYTE *conjunction, UBYTE *sql_query), ());
    MOCK_METHOD(ULONG, DBP_FormatContentQueryEx, (DBP_DB_TYPE db_type, DBP_CONTENT_ELEMENT *where_props, UBYTE *m_operator, UBYTE *conjunction, UBYTE *sql_query), ());

    /* Mock APIs for Change Process */
    MOCK_METHOD(SYSTEM_STATUS, DBP_StartChangeProcess, (ULONG prog_id), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_FinishChangeProcess, (ULONG prog_id, BOOLEAN commit), ());

    /* Mock APIs for Property Management */
    MOCK_METHOD(SYSTEM_STATUS, DBP_SetValueForProgID, (ULONG program_id, DBP_CONTENT_PROPERTY *update_prop), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetProgramIDFromEventRef, (DVB_EVENT_REF *event_ref, ULONG time_val, BOOLEAN use_start_time, ULONG *program_id, BOOLEAN *is_rb), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetContentProperties, (ULONG prog_id, DBP_CONTENT_ELEMENT *result), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetCDSProperties, (ULONG prog_id, void *res_hndl, DBP_CONTENT_ELEMENT *res_data), ());

#if defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) || defined (ENABLE_CDVR_CACHE_SUPPORT)
    /* Mock APIs for PVR Task Events */
    MOCK_METHOD(SYSTEM_STATUS, PVR_PostEventToPVRTask, (uint32_t event, const void *payload, uint32_t payload_length), ());
#endif

#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
    /* Mock APIs for Media Object Management */
    MOCK_METHOD(SYSTEM_STATUS, PVRDB_GetMediaObject, (UBYTE *media, USHORT *len, LOCATOR *locator), ());
    MOCK_METHOD(SYSTEM_STATUS, PVRDB_RegisterWithDBC, (), ());

#ifdef ENABLE_EXTENDED_MHSI_SUPPORT
    MOCK_METHOD(SYSTEM_STATUS, PVRDB_HandleDBNotification, (uint32_t event, void *payload), ());
#endif

#ifdef ENABLE_IBSI_SUPPORT
    MOCK_METHOD(SYSTEM_STATUS, PVRDB_GetMediaObjectEx, (UBYTE *media, USHORT *len, ULONG content_id, ULONG evt_start_time, ULONG evt_end_time), ());
    MOCK_METHOD(SYSTEM_STATUS, PVRDB_GetServiceLogoEx, (UBYTE *media, USHORT *len, LOCATOR *locator), ());
    MOCK_METHOD(SYSTEM_STATUS, PVRDB_GetTertiaryMetadata, (ULONG content_id, ULONG evt_start_time, ULONG evt_end_time, DP_TERTIARY_METADATA *tertiary_metadata), ());
#endif
#endif

    /* Mock APIs for Number Properties */
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetNumberPropertiesByEvtRef, (DVB_EVENT_REF *event_ref, ULONG time_val, EMD_PLANNER_PROP *pvr_prop_list, ULONG *int_result_list, USHORT *no_of_properties), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetNumberPropertiesByEvtRefForSFRB, (DVB_EVENT_REF *event_ref, ULONG time_val, EMD_PLANNER_PROP *pvr_prop_list, ULONG *int_result_list, USHORT *no_of_properties), ());

    /* Mock APIs for System Mode Management */
    MOCK_METHOD(void, DBP_SetCurrentSystemMode, (DBP_DB_TYPE db_type, DVR_SYSTEM_MODE new_mode), ());
    MOCK_METHOD(DVR_SYSTEM_MODE, DBP_GetCurrentSystemMode, (), ());
    MOCK_METHOD(void, DBP_SetSystemMode, (DVR_SYSTEM_MODE new_mode), ());
    MOCK_METHOD(DVR_SYSTEM_MODE, DBP_GetCurrentDVRSystemMode, (), ());
    MOCK_METHOD(void, DBP_SetCurrentDVRSystemMode, (DVR_SYSTEM_MODE new_mode), ());

    /* Mock APIs for Configuration and State Management */
    MOCK_METHOD(uint32_t, PVRDB_CFG_GetReadHandleCount, (), ());
    MOCK_METHOD(uint32_t, SIGNUP_CFG_GetReadHandleCount, (), ());
    MOCK_METHOD(void, DBP_StopDeviceActivity, (USHORT old_state), ());
    MOCK_METHOD(void, DBP_ConfirmStopDeviceActivity, (), ());
    MOCK_METHOD(void, DBP_SetStorageState, (BOOLEAN is_storage_active), ());
    MOCK_METHOD(void, DBP_GetStorageState, (BOOLEAN *is_storage_active), ());

    /* Mock APIs for Content Deletion by Filter */
    MOCK_METHOD(SYSTEM_STATUS, DBP_DeleteContentByFilter, (DBP_DELETE_REQUEST *delete_request, ULONG user_ctx), ());

#ifdef ENABLE_SYNC_AND_GO
    /* Mock APIs for Transcode Content Management */
    MOCK_METHOD(SYSTEM_STATUS, DBP_UpdateTranscodeContent, (DBP_CONTENT_ELEMENT *filter_content_element, DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_contents), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_DeleteTranscodeContent, (DBP_CONTENT_ELEMENT *content_element, UBYTE *filter_str), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_InsertTranscodeContent, (DBP_CONTENT_ELEMENT *content_element, ULONG num_of_contents, ULONG *prog_ids), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_AddTranscodeContent, (DBP_CONTENT_ELEMENT *update_content_element, ULONG num_of_programs, ULONG *xtv_prog_id), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_AddTranscodeContentFromXTV, (DBP_CONTENT_ELEMENT *content_element, ULONG num_of_contents), ());
#endif

    /* Mock APIs for Extended Content Properties */
    MOCK_METHOD(SYSTEM_STATUS, DBP_GetContentPropertiesEx, (DBP_CONTENT_REQUEST_RESULT *req_res), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_Util_IsEventBooked, (ULONG rec_booking_status, ULONG content_status, ULONG xtv_event_status, BOOLEAN *is_event_booked), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_DeleteContentEx, (DBP_CONTENT_REQUEST *req), ());

    /* Mock APIs for Miscellaneous Actions */
    MOCK_METHOD(SYSTEM_STATUS, DBP_MiscAction, (DBP_MISC_ACTION action, void *p_data), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_IsValidMediaURL, (UBYTE *media_string, USHORT string_length), ());
    MOCK_METHOD(ULONG, DBP_UTIL_GetEpisodeNumberFromEventTitle, (UBYTE *event_title, USHORT length), ());
    MOCK_METHOD(SYSTEM_STATUS, DBP_UpdateSeriesEpisodeItem, (uint32_t series_id), ());
	
	/* Mock APIs for DBS Adapter Initialization and Configuration */
    MOCK_METHOD(STATUS, DBSAdapter_Init, (), ());
    MOCK_METHOD(STATUS, DBSAdapter_SetStorageConfigParams, (), ());
    MOCK_METHOD(DBC_CLIENT_HANDLE, DBSAdapter_GetClientHandle, (), ());
	
	/* Mock APIs for Service List Management */
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_UpdateList, (DBC_CLIENT_HANDLE client_handle, DBS_DB_TYPE db_type), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_CommitList, (DBC_CLIENT_HANDLE client_handle, void *service_list, DBS_DB_TYPE db_type), ());

    /* Mock APIs for NIT Authorization */
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_GetNITAuthorizationStatus, (DBS_UNAUTHORIZE_NIT_TABLE_STATUS *nit_status), ());

    /* Mock APIs for SI Table Load Status */
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_SetSITableLoadStatus, (uint32_t table_id, bool load_status), ());
    MOCK_METHOD(void, DBS_API_GetSITableLoadStatus, (uint32_t table_id, bool *load_status), ());

    /* Mock APIs for Service Type Utilities */
    MOCK_METHOD(uint32_t, DBS_API_GetServTypeMaskFromServType, (uint32_t service_type), ());
    MOCK_METHOD(uint32_t, DBS_API_GetServiceTypeFromMask, (uint32_t service_type_mask), ());

    /* Mock APIs for EIT Schedule Management */
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_EnableAllEITScheduleInfo, (), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_DisableAllEITScheduleInfo, (), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_DisableEITScheduleInfo, (uint8_t delivery_tag), ());

    /* Mock APIs for EPG Service Information */
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_GetEPGServiceInfoByLocator, (LOCATOR *service_locator, EPG_SERVICE_INFO *serv_info, EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info, USHORT *serv_index), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_GetEPGServiceInfoByLCN, (USHORT pseudo_ch, EPG_SERVICE_INFO *serv_info, EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info, USHORT *serv_index), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_GetEPGServiceInfoForAlternateService, (LOCATOR *service_locator, EPG_SERVICE_INFO *serv_info), ());

    /* Mock APIs for Service List Filtering */
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_CreateFilteredList, (DBS_DB_SERVICE_TYPE db_service_type, EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *sort_criteria, DBS_FILTERED_LIST *filtered_list), ());

    /* Mock APIs for Database Reset */
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_ResetDb, (DBS_DB_SERVICE_TYPE db_service_type), ());

    /* Mock APIs for Language Update Notification */
    MOCK_METHOD(void, DBS_API_NotifyLangUpdateToClient, (), ());

    /* Mock APIs for Service Profile Management */
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_UpdateServiceInActiveProfile, (BOOLEAN is_set_service_in_active_profile_bit), ());

    /* Mock APIs for Service Logo Management */
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_GetLogoFilePathUsingServiceRef, (DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file), ());
	
	/* Mock APIs for Service List Management */
    MOCK_METHOD(STATUS, DBUTIL_GetServiceInfoAtIndex, (UBYTE list_id, USHORT service_index, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, DBUTIL_RemoveServiceList, (UBYTE list_id), ());
    MOCK_METHOD(STATUS, DBUTIL_AddService, (UBYTE list_id, USHORT service_index, LOCATOR *locator, SERVICE_CHANNEL_NUM channel_number), ());
    MOCK_METHOD(STATUS, DBUTIL_SetService, (UBYTE list_id, USHORT service_index, LOCATOR *loc, SERVICE_CHANNEL_NUM channel_number, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, DBUTIL_RemoveServiceAtIndex, (UBYTE list_id, USHORT service_index, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, DBUTIL_RemoveAllService, (UBYTE list_id), ());

    /* Mock APIs for Service Marking */
    MOCK_METHOD(STATUS, DBUTIL_RemoveAllMarkedServices, (UBYTE list_id), ());
    MOCK_METHOD(STATUS, DBUTIL_MarkFirstNNonStoredItems, (UBYTE list_id, USHORT size, USHORT *marked_services), ());
    MOCK_METHOD(BOOLEAN, DBUTIL_GetMarkedState, (USHORT service_index, UBYTE list_id), ());
    MOCK_METHOD(STATUS, DBUTIL_MarkUnmarkServiceAtIndex, (USHORT service_index, UBYTE list_id, UBYTE mark_id), ());
    MOCK_METHOD(STATUS, DBUTIL_MarkUnMarkAllServices, (UBYTE list_id, UBYTE mark_id), ());

    /* Mock APIs for Service Information Retrieval */
    MOCK_METHOD(STATUS, DBUTIL_GetServiceInfoByLCN, (SERVICE_CHANNEL_NUM channel_num, EPG_SERVICE_INFO *serv_info, EXTENDED_DVB_SERVICE_INFO *ext_service_info, USHORT *service_index), ());
    MOCK_METHOD(STATUS, DBUTIL_GetServiceInfoByLocator, (LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info, EXTENDED_DVB_SERVICE_INFO *ext_service_info, USHORT *service_index), ());
    MOCK_METHOD(STATUS, DBUTIL_GetAlternateServiceLocator, (DP_ALTERNATE_SERVICE_FILTER_TYPE filter_type, LOCATOR *src_locator), ());

    /* Mock APIs for EIT and Service Properties */
    MOCK_METHOD(BOOLEAN, DBUTIL_IsEITLoaded, (LOCATOR *src_locator), ());
    MOCK_METHOD(STATUS, DBUTIL_GetServiceName, (LOCATOR *serv_loc, UBYTE *service_name, USHORT *length), ());
    MOCK_METHOD(STATUS, DBUTIL_GetServiceProviderName, (LOCATOR *serv_loc, UBYTE *serv_provider, USHORT *length), ());
    MOCK_METHOD(STATUS, DBUTIL_GetServiceDescription, (LOCATOR *serv_loc, UBYTE *serv_desc, USHORT *length), ());
    MOCK_METHOD(STATUS, DBUTIL_GetPrivateEPGInfoBits, (LOCATOR *serv_loc, int descriptor_Tag, UBYTE *epg_info, USHORT *length), ());
    MOCK_METHOD(STATUS, DBUTIL_GetTimeshiftAvailableInfo, (LOCATOR *serv_loc, BOOLEAN *timeshift_available), ());

    /* Mock APIs for Service Type and Locator */
    MOCK_METHOD(STATUS, DBUTIL_GetServiceLocatorFromType, (SERVICE_TYPE svc_type, LOCATOR *serv_locator), ());
    MOCK_METHOD(STATUS, DBUTIL_IsLCNPresent, (USHORT pseudo_ch, BOOLEAN *found), ());
    MOCK_METHOD(STATUS, DBUTIL_IsServicePresent, (LOCATOR *service_locator, BOOLEAN *found), ());
    MOCK_METHOD(STATUS, DBUTIL_IsServicePresentInONSStored, (LOCATOR *service_locator, BOOLEAN *is_found), ());
    MOCK_METHOD(STATUS, DBUTIL_IsServicePresentInONS, (LOCATOR *service_locator, BOOLEAN *is_found), ());

    /* Mock APIs for List Details and Updates */
    MOCK_METHOD(STATUS, DBUTIL_GetListDetailsFromListId, (UBYTE list_id, SLM_RECORD *slm_record), ());
    MOCK_METHOD(STATUS, DBUTIL_UpdateSLM, (UBYTE *sql_query, UBYTE *filter_string, UBYTE fav_user_id, EPG_SERVICE_LIST *serv_list), ());

    /* Mock APIs for CMDC Service Delivery */
    MOCK_METHOD(STATUS, DBUTIL_GetCMDCService_DeliveryParams, (SERVICE_REF *service_ref, IP_DELIVERY_DESC_EX *ip_delivery_params), ());

    /* Mock APIs for Service Search and Management */
    MOCK_METHOD(BOOLEAN, DBUTIL_FindService, (FIND_TYPE type, LOCATOR *locator, SERVICE_CHANNEL_NUM *chan_num, UBYTE list_id, USHORT *service_index), ());
    MOCK_METHOD(STATUS, DBUTIL_RemoveUser, (USHORT user_id), ());
    MOCK_METHOD(STATUS, BLOCKED_CommitIntoDB, (NVRAM_BLOCKED_CHANNEL *block_list), ());

    /* Mock APIs for Frontend and Service Count */
    MOCK_METHOD(STATUS, DBUTIL_GetNumServiceBasedOnFrontEnd, (FRONTEND_TYPE front_end_type, USHORT *num_services), ());
    MOCK_METHOD(STATUS, DBUTIL_GetRestartWindowDepth, (LOCATOR *serv_loc, ULONG *window_depth), ());

    /* Mock APIs for Service List Operations */
    MOCK_METHOD(SHORT, DBUTIL_GetFirstFreeSlot, (UBYTE list_id), ());
    MOCK_METHOD(STATUS, DBUTIL_DeFragmentServiceList, (UBYTE list_id), ());
    MOCK_METHOD(STATUS, DBUTIL_MoveService, (UBYTE list_id, USHORT from_index, USHORT to_index), ());
    MOCK_METHOD(STATUS, DBUTIL_SwapService, (UBYTE list_id, USHORT index1, USHORT index2), ());
    MOCK_METHOD(STATUS, DBUTIL_GetLCNAtIndex, (UBYTE list_id, USHORT service_index, SERVICE_CHANNEL_NUM *channel_num), ());

    /* Mock APIs for Callback Functions */
    MOCK_METHOD(int, DBUTIL_FindItemCallback, (FIND_ITEM_CB *cb_data, int argc, char** argv, char** azColName), ());
    MOCK_METHOD(STATUS, DBUTIL_IsLCNPresentInONSStored, (USHORT *lcn, BOOLEAN *is_found), ());
    MOCK_METHOD(int, DBUTIL_GetListSizeCallback, (USHORT *size, int argc, char** argv, char** azColName), ());

    /* Mock APIs for Service List Creation and Copy */
    MOCK_METHOD(STATUS, DBUTIL_CreateServiceList, (DVB_SERVICE_FILTER *serv_list_filter, DVB_SERVICE_REF *serv_ref_list, USHORT *serv_ref_list_size), ());
    MOCK_METHOD(USHORT, DBUTIL_CopyEPGServiceList, (UBYTE dst_list_id, UBYTE src_list_id, USHORT oper_mask), ());
    
    /* Mock APIs for DP_API Configuration */
    MOCK_METHOD(SYSTEM_STATUS, DP_API_SetConfigParams, (DP_API_CONFIG_PARAMS config_params, void *value), ());
    
    /* Mock APIs for DPPService Configuration */
    MOCK_METHOD(SYSTEM_STATUS, DPPService_API_GetLCNCount, (int32_t* count), ());
    MOCK_METHOD(SYSTEM_STATUS, DPPService_API_GetLCNByServiceKey, (char* service_id, USHORT *pseudo_ch), ());
    
    /* Mock APIs for Blocked Channel Handling */
    MOCK_METHOD(STATUS, ENGAPIBlockedHandleCurrentChannel, (USHORT lcn), ());

};

#endif /* DATA_PROVIDER_MOCK_HEADER */