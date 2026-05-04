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
 * sdbmCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 21-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
    for sdbm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "sdbmCommonMock.h"

extern "C" {

/* Mock Function Implementation - Client Registration/De-Registration */
STATUS SDBM_API_RegisterClient(SDBM_CLIENT_PARAMS *client_params, SDBM_CLIENT_HANDLE *handle)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RegisterClient(client_params, handle));
}

STATUS SDBM_API_DeRegisterClient(SDBM_CLIENT_HANDLE handle)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_DeRegisterClient(handle));
}

/* Mock Function Implementation - Service Count and Information Retrieval */
STATUS SDBM_API_GetNumOfServices(SDBM_CLIENT_HANDLE handle, USHORT *num_of_services, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetNumOfServices(handle, num_of_services, db_type));
}

STATUS SDBM_API_GetDvbServiceInfoByLocator(DVB_SERVICE_INFO *service_info, LOCATOR *serv_loc, BOOLEAN *is_sdt_info_available, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetDvbServiceInfoByLocator(service_info, serv_loc, is_sdt_info_available, db_type));
}

STATUS SDBM_API_GetDvbServiceInfoByIndex(DVB_SERVICE_INFO *serv_info, USHORT db_index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetDvbServiceInfoByIndex(serv_info, db_index, db_type));
}

STATUS SDBM_API_GetDVBServiceExtendedInfoByLocator(SDBM_CLIENT_HANDLE handle, EXTENDED_DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetDVBServiceExtendedInfoByLocator(handle, serv_info, serv_loc, db_type));
}

STATUS SDBM_API_GetDvbServiceInfoByByActualChannelNumber(DVB_SERVICE_INFO *service_info, SERVICE_CHANNEL_NUM chan_num, BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetDvbServiceInfoByByActualChannelNumber(service_info, chan_num, find_nearest_serv, db_type));
}

STATUS SDBM_API_GetLocatorByIndex(SDBM_CLIENT_HANDLE handle, LOCATOR *service_locator, USHORT db_index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetLocatorByIndex(handle, service_locator, db_index, db_type));
}

STATUS SDBM_API_GetEPGServiceInfoByIndex(SDBM_CLIENT_HANDLE handle, EPG_SERVICE_INFO *serv_info, USHORT db_index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetEPGServiceInfoByIndex(handle, serv_info, db_index, db_type));
}

STATUS SDBM_API_GetFirstBroadcasterNetworkService(SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc, SERVICE_TYPE svc_type, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetFirstBroadcasterNetworkService(handle, serv_loc, svc_type, db_type));
}

/* Mock Function Implementation - EIT Schedule Information Management */
STATUS SDBM_API_DisableAllEITScheduleInfo(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_DisableAllEITScheduleInfo(handle, db_type));
}

STATUS SDBM_API_EnableAllEITScheduleInfo(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_EnableAllEITScheduleInfo(handle, db_type));
}

STATUS SDBM_API_DisableEITScheduleInfo(UBYTE delivery_tag, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_DisableEITScheduleInfo(delivery_tag, db_type));
}

/* Mock Function Implementation - Service Availability Checks */
BOOLEAN SDBM_API_IsServiceAvailable(SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_IsServiceAvailable(handle, pseudo_ch, db_type));
}

STATUS SDBM_API_GetServiceAvailablityBySlot(SDBM_CLIENT_HANDLE handle, USHORT slot, BOOLEAN *is_available, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetServiceAvailablityBySlot(handle, slot, is_available, db_type));
}

STATUS SDBM_API_CheckIfPseudoChIsInDb(SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, BOOLEAN *ch_found, USHORT *db_index, BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_CheckIfPseudoChIsInDb(handle, pseudo_ch, ch_found, db_index, find_nearest_serv, db_type));
}

/* Mock Function Implementation - Filtered and Locator Lists */
STATUS SDBM_API_CreateFilteredList(SDBM_CLIENT_HANDLE handle, SDBM_FILTERED_LIST *filtered_list, EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *sort_criteria, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_CreateFilteredList(handle, filtered_list, filter, sort_criteria, db_type));
}

STATUS SDBM_API_FindNearestChannelNumber(SDBM_CLIENT_HANDLE handle, SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *bat_chan_num, BOOLEAN *ch_found, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_FindNearestChannelNumber(handle, chan_num, bat_chan_num, ch_found, db_type));
}

STATUS SDBM_API_GetSlotIndexFromChannelNumber(SDBM_CLIENT_HANDLE handle, USHORT pseudo_channel_num, BOOLEAN find_nearest_serv, USHORT *slot, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetSlotIndexFromChannelNumber(handle, pseudo_channel_num, find_nearest_serv, slot, db_type));
}

STATUS SDBM_API_GetPseudoChannelNumberAtSlotIndex(SDBM_CLIENT_HANDLE handle, USHORT slot, USHORT *pseudo_chanel_num, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetPseudoChannelNumberAtSlotIndex(handle, slot, pseudo_chanel_num, db_type));
}

STATUS SDBM_API_CreateLocatorList(SDBM_CLIENT_HANDLE handle, DVB_SERVICE_LIST *locator_list, DVB_SERVICE_FILTER *filter, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_CreateLocatorList(handle, locator_list, filter, db_type));
}

/* Mock Function Implementation - Database Management */
STATUS SDBM_API_ResetDb(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ResetDb(handle, db_type));
}

STATUS SDBM_API_IsServiceRefIsInDb(SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc, BOOLEAN *ch_found, USHORT *srv_index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_IsServiceRefIsInDb(handle, serv_loc, ch_found, srv_index, db_type));
}

UBYTE SDBM_API_GetServiceStatusByIndex(USHORT db_index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetServiceStatusByIndex(db_index, db_type));
}

STATUS SDBM_API_GetServiceInfoExtn(DVB_SERVICE_INFO_EXTN *service_info_extn, USHORT service_id, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetServiceInfoExtn(service_info_extn, service_id, db_type));
}

STATUS SDBM_API_UpdateServiceEnabledData(SDBM_DB_TYPE type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_UpdateServiceEnabledData(type));
}

/* Mock Function Implementation - SI Table Processing */
STATUS SDBM_API_UpdateSITableProcess(SDBM_CLIENT_HANDLE handle, ULONG table_id, BOOLEAN is_sync_required)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_UpdateSITableProcess(handle, table_id, is_sync_required));
}

STATUS SDBM_API_SetSITableLoadStatus(ULONG table_id, BOOLEAN load_status)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_SetSITableLoadStatus(table_id, load_status));
}

/* Mock Function Implementation - User Info Management */
STATUS SDBM_API_ResetUserInfoInDb(SDBM_CLIENT_HANDLE handle, USHORT reset_bit_mask, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ResetUserInfoInDb(handle, reset_bit_mask, db_type));
}

STATUS SDBM_API_UpdateUserInfoInDb(SDBM_CLIENT_HANDLE handle, USHORT user_mask, USHORT db_index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_UpdateUserInfoInDb(handle, user_mask, db_index, db_type));
}

/* Mock Function Implementation - Void Functions */
void SDBM_API_UpdateNetworkSearchStatus(BOOLEAN is_search_started)
{
    GetInstance<sdbmCommonMock>().SDBM_API_UpdateNetworkSearchStatus(is_search_started);
}

void SDBM_API_EnableNewTableProcessing(BOOLEAN enable)
{
    GetInstance<sdbmCommonMock>().SDBM_API_EnableNewTableProcessing(enable);
}

void SDBM_API_GetNITAuthorizationStatus(UNAUTHORIZE_NIT_TABLE_STATUS* nit_status)
{
    GetInstance<sdbmCommonMock>().SDBM_API_GetNITAuthorizationStatus(nit_status);
}

/* Mock Function Implementation - Region Data Block Management */
STATUS SDBM_API_UpdateRegionDataBlock(UBYTE *region_data_block)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_UpdateRegionDataBlock(region_data_block));
}

STATUS SDBM_API_GetRegionDataBuffer(UBYTE *region_data_block)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetRegionDataBuffer(region_data_block));
}

/* Mock Function Implementation - Configuration and Processing */
STATUS SDBM_API_SetConfigParams(SDBM_COMMIT_PARAMS sdbm_commit_params, void *value)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_SetConfigParams(sdbm_commit_params, value));
}

BOOLEAN SDBM_API_ProcessEITInfo(UBYTE filter_eit_info, SERV_INFO *serv_info)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ProcessEITInfo(filter_eit_info, serv_info));
}

BOOLEAN SDBM_ProcessRadioGrouping(SERVICE_TYPE service_type, BOOLEAN *is_first_radio_service)
{
    return (GetInstance<sdbmCommonMock>().SDBM_ProcessRadioGrouping(service_type, is_first_radio_service));
}

BOOLEAN SDBM_API_ProcessStartChannelNumber(ULONG pseudo_ch, ULONG start_ch_num)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ProcessStartChannelNumber(pseudo_ch, start_ch_num));
}

BOOLEAN SDBM_API_ProcessEndChannelNumber(ULONG pseudo_ch, ULONG end_ch_num)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ProcessEndChannelNumber(pseudo_ch, end_ch_num));
}

/* Mock Function Implementation - Service Type and Delivery Type Conversion */
SERVICE_DELIVERY_TYPE SDBM_API_GetServiceDeliveryType(UBYTE delivery_tag)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetServiceDeliveryType(delivery_tag));
}

ULONG SDBM_API_ServTypeMaskFromServType(SERVICE_TYPE service_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ServTypeMaskFromServType(service_type));
}

/* Mock Function Implementation - Service Filtering and Processing */
BOOLEAN SDBM_API_ProcessService(SERVICE_REF *service_ref, SERVICE_TYPE service_type, SERVICE_CHANNEL_NUM pseudo_ch, EPG_SERVICE_LIST_FILTER *filter, BOOLEAN *is_first_radio_service, LIST_SORT_CRITERIA *criteria, USHORT *genre_order)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ProcessService(service_ref, service_type, pseudo_ch, filter, is_first_radio_service, criteria, genre_order));
}

/* Mock Function Implementation - Favourite Service Management */
STATUS SDBM_API_GetFavServiceList(SDBM_CLIENT_HANDLE handle, FAV_SERVICE *list, USHORT user_id, EPG_SERVICE_LIST_TYPE filter, USHORT size)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetFavServiceList(handle, list, user_id, filter, size));
}

STATUS SDBM_API_SetFavServiceList(SDBM_CLIENT_HANDLE handle, FAV_SERVICE *list, USHORT user_id, USHORT size)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_SetFavServiceList(handle, list, user_id, size));
}

BOOLEAN SDBM_API_IsFavService(SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, USHORT user_id)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_IsFavService(handle, pseudo_ch, user_id));
}

STATUS SDBM_API_GetUserIdOfFavChannel(SDBM_CLIENT_HANDLE handle, USHORT *user_id, USHORT pseudo_ch)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetUserIdOfFavChannel(handle, user_id, pseudo_ch));
}

STATUS SDBM_API_GetNumOfFavServicesByUser(SDBM_CLIENT_HANDLE handle, USHORT* num_fav_ch, USHORT user_id, EPG_SERVICE_LIST_TYPE filter_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetNumOfFavServicesByUser(handle, num_fav_ch, user_id, filter_type));
}

/* Mock Function Implementation - Blocked Service Management */
STATUS SDBM_API_GetBlkdServiceList(SDBM_CLIENT_HANDLE handle, LONG *list, EPG_SERVICE_LIST_TYPE filter, USHORT size)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetBlkdServiceList(handle, list, filter, size));
}

STATUS SDBM_API_SetBlkdServiceList(SDBM_CLIENT_HANDLE handle, LONG *list, USHORT size)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_SetBlkdServiceList(handle, list, size));
}

/* Mock Function Implementation - Database Refresh Operations */
STATUS SDBM_API_RefreshDbOnBatUpdate(SDBM_CLIENT_HANDLE handle, UBYTE version_number, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RefreshDbOnBatUpdate(handle, version_number, db_type));
}

STATUS SDBM_API_RefreshDbOnFtaUpdate(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RefreshDbOnFtaUpdate(handle, db_type));
}

STATUS SDBM_API_RefreshListOnFtaUpdate(SDBM_CLIENT_HANDLE handle, void *list, BOOLEAN *is_refreshed, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RefreshListOnFtaUpdate(handle, list, is_refreshed, db_type));
}

/* Mock Function Implementation - Favourite List Operations */
STATUS SDBM_API_CopyFavList(SDBM_CLIENT_HANDLE handle, USHORT from_user_id, USHORT to_user_id)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_CopyFavList(handle, from_user_id, to_user_id));
}

STATUS SDBM_API_ConvertBatToOnsService(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ConvertBatToOnsService(handle, db_type));
}

/* Mock Function Implementation - Favourite List Operations (Additional) */
STATUS SDBM_API_GetBatFavouriteEntries(USHORT *fav_list, USHORT *size, USHORT user_id)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetBatFavouriteEntries(fav_list, size, user_id));
}

STATUS SDBM_API_RemoveFavouriteUser(SDBM_CLIENT_HANDLE handle, USHORT user_id)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RemoveFavouriteUser(handle, user_id));
}

STATUS SDBM_API_MapperRetainOldFavList(SDBM_CLIENT_HANDLE handle)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_MapperRetainOldFavList(handle));
}

STATUS SDBM_API_GetFavUserList(SDBM_CLIENT_HANDLE handle, USHORT *user_list_cache, USHORT *list_size, SERVICE_CHANNEL_NUM srv_ch_num)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetFavUserList(handle, user_list_cache, list_size, srv_ch_num));
}

/* Mock Function Implementation - ONS Database Management */
STATUS SDBM_API_InitDB(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_InitDB(handle, db_type));
}

STATUS SDBM_API_RollbackDB(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RollbackDB(handle, db_type));
}

STATUS SDBM_API_GetONSLastStorageTime(SDBM_CLIENT_HANDLE handle, ULONG *time_in_sec)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetONSLastStorageTime(handle, time_in_sec));
}

STATUS SDBM_API_RegisterNITOthersInfo(SDBM_CLIENT_HANDLE handle, BOOLEAN flush, DELIVERY_INFO_PARAM *del_info_param)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RegisterNITOthersInfo(handle, flush, del_info_param));
}

STATUS SDBM_API_AppendNewServiceInDB(SDBM_CLIENT_HANDLE handle, void*ser_info, USHORT *new_svc_index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_AppendNewServiceInDB(handle, ser_info, new_svc_index, db_type));
}

STATUS SDBM_API_UpdateServiceInDB(SDBM_CLIENT_HANDLE handle, void*ser_info, USHORT slot_num, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_UpdateServiceInDB(handle, ser_info, slot_num, db_type));
}

STATUS SDBM_API_GetStatusOfPCNBelongsToONS(SDBM_CLIENT_HANDLE handle, SERVICE_CHANNEL_NUM pcn, BOOLEAN *belongs_to_ons)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetStatusOfPCNBelongsToONS(handle, pcn, belongs_to_ons));
}

STATUS SDBM_API_UpdateTableVersionInONSDB(SDBM_CLIENT_HANDLE handle, USHORT table_type, UBYTE version)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_UpdateTableVersionInONSDB(handle, table_type, version));
}

STATUS SDBM_API_GetONSListIndexOfSlot(SDBM_CLIENT_HANDLE handle, USHORT slot_num, USHORT *ret_list_index)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetONSListIndexOfSlot(handle, slot_num, ret_list_index));
}

STATUS SDBM_API_UpdateExistingServicesInONS(SDBM_CLIENT_HANDLE handle, USHORT slot, ONS_SERVICE_INFO *ons_info)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_UpdateExistingServicesInONS(handle, slot, ons_info));
}

STATUS SDBM_API_RemoveONSServiceListByMask(SDBM_CLIENT_HANDLE handle, USHORT mask)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RemoveONSServiceListByMask(handle, mask));
}

/* Mock Function Implementation - ONS Service Retrieval */
STATUS SDBM_API_GetOtherNetworkServiceStoredStatus(SDBM_CLIENT_HANDLE client_handle, LOCATOR* locator, USHORT *slot, BOOLEAN *is_stored)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetOtherNetworkServiceStoredStatus(client_handle, locator, slot, is_stored));
}

STATUS SDBM_API_GetONSDeliveryList(SDBM_CLIENT_HANDLE handle, USHORT *max_num_ts, DELIVERY_DESC *delivery_desc, UBYTE delivery_tag)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetONSDeliveryList(handle, max_num_ts, delivery_desc, delivery_tag));
}

STATUS SDBM_API_CopyHideNotFoundServicesInONS(SDBM_CLIENT_HANDLE handle)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_CopyHideNotFoundServicesInONS(handle));
}

STATUS SDBM_API_GetServiceNameBySlot(SDBM_CLIENT_HANDLE handle, USHORT slot_index, UBYTE *service_name, USHORT *size)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetServiceNameBySlot(handle, slot_index, service_name, size));
}

STATUS SDBM_API_GetONSInfoFromLocator(SDBM_CLIENT_HANDLE handle, LOCATOR *loc, ONS_SERVICE_INFO *ons_svc_info)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetONSInfoFromLocator(handle, loc, ons_svc_info));
}

STATUS SDBM_API_ProcessONSGenre(SDBM_CLIENT_HANDLE handle, DVB_SERVICE_GENRE_INFO *service_genre_info, USHORT slot, BOOLEAN *is_matches)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ProcessONSGenre(handle, service_genre_info, slot, is_matches));
}

STATUS SDBM_API_GetONSDeliveryTypeMatchingStatus(SDBM_CLIENT_HANDLE handle, ULONG delivery_type_mask, USHORT slot_num, BOOLEAN *is_match)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetONSDeliveryTypeMatchingStatus(handle, delivery_type_mask, slot_num, is_match));
}

STATUS SDBM_API_ONSDeliveryIteratorInit(SDBM_CLIENT_HANDLE handle, DELIVERY_TYPE delivery_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ONSDeliveryIteratorInit(handle, delivery_type));
}

STATUS SDBM_API_ONSDeliveryIteratorNext(SDBM_CLIENT_HANDLE handle, USHORT* ts_id, USHORT* network_id, DELIVERY_DESC* desc)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ONSDeliveryIteratorNext(handle, ts_id, network_id, desc));
}

STATUS SDBM_API_GetTransportStreamStoredStatus(SDBM_CLIENT_HANDLE handle, DELIVERY_DESC *tuning_data, BOOLEAN * is_ts_stored, USHORT *found_ts_id)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetTransportStreamStoredStatus(handle, tuning_data, is_ts_stored, found_ts_id));
}

STATUS SDBM_API_GetTotalDeliveryCountFromONS(SDBM_CLIENT_HANDLE handle, ULONG count_mask, USHORT *tot_delivery_count)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetTotalDeliveryCountFromONS(handle, count_mask, tot_delivery_count));
}

STATUS SDBM_API_GetONSInfoAtSlot(SDBM_CLIENT_HANDLE handle, USHORT slot, ONS_SERVICE_INFO *epg_svc_info)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetONSInfoAtSlot(handle, slot, epg_svc_info));
}

STATUS SDBM_API_GetONSStoredDeliveryType(UBYTE delivery_tag, DELIVERY_TYPE *del_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetONSStoredDeliveryType(delivery_tag, del_type));
}

/* Mock Function Implementation - ONS PCN Map Table Management */
STATUS SDBM_API_ResetONSPCNMapTable(SDBM_CLIENT_HANDLE handle)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ResetONSPCNMapTable(handle));
}

STATUS SDBM_API_MarkAllSlotsInONSPCNMapTable(SDBM_CLIENT_HANDLE handle)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_MarkAllSlotsInONSPCNMapTable(handle));
}

STATUS SDBM_API_UpdateONSPCNMapTable(SDBM_CLIENT_HANDLE handle)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_UpdateONSPCNMapTable(handle));
}

/* Mock Function Implementation - ONS Service Management */
STATUS SDBM_API_GetONSServiceDeliveryType(SDBM_CLIENT_HANDLE handle, USHORT slot_num, DELIVERY_TYPE *delivery_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetONSServiceDeliveryType(handle, slot_num, delivery_type));
}

STATUS SDBM_API_RemoveChannelAtIndex(SDBM_CLIENT_HANDLE handle, USHORT index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RemoveChannelAtIndex(handle, index, db_type));
}

STATUS SDBM_API_CheckONSMaxStoredLimitExceeds(SDBM_CLIENT_HANDLE handle, DELIVERY_TYPE del_type, BOOLEAN *is_limit_exceeds)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_CheckONSMaxStoredLimitExceeds(handle, del_type, is_limit_exceeds));
}

STATUS SDBM_API_MoveService(SDBM_CLIENT_HANDLE client_handle, USHORT cur_index, USHORT to_index, SDBM_DB_TYPE db_type, BOOLEAN is_moving_to_last_index)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_MoveService(client_handle, cur_index, to_index, db_type, is_moving_to_last_index));
}

STATUS SDBM_API_SwapServicesAt(SDBM_CLIENT_HANDLE client_handle, USHORT svc1_slot, USHORT svc2_slot, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_SwapServicesAt(client_handle, svc1_slot, svc2_slot, db_type));
}

/* Mock Function Implementation - List Management */
STATUS SDBM_API_RetrieveList(void *service_list, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RetrieveList(service_list, db_type));
}

STATUS SDBM_API_CommitList(SDBM_CLIENT_HANDLE handle, void *service_list, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_CommitList(handle, service_list, db_type));
}

/* Mock Function Implementation - ONS Void Functions */
void SDBM_API_RunONSFlashMapper()
{
    GetInstance<sdbmCommonMock>().SDBM_API_RunONSFlashMapper();
}

/* Mock Function Implementation - ONS Delivery Type Query */
USHORT SDBM_API_GetMaxStoredONSByDeliveryType(ULONG del_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetMaxStoredONSByDeliveryType(del_type));
}

/* Mock Function Implementation - Service Reference and Configuration */
STATUS SDBM_API_GetServiceRefList(EPG_SERVICE_LIST_FILTER *filter, SERVICE_REF *srv_ref, ULONG *num_of_services, SDBM_DB_TYPE type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetServiceRefList(filter, srv_ref, num_of_services, type));
}

void SDBM_API_SetBATFlushInfo(BOOLEAN flush_info)
{
    GetInstance<sdbmCommonMock>().SDBM_API_SetBATFlushInfo(flush_info);
}

STATUS SDBM_API_GetStartAndEndIndex(USHORT *start_index, USHORT *end_index)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetStartAndEndIndex(start_index, end_index));
}

STATUS SDBM_API_GetEPGServiceInfoFromServiceLocator(SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetEPGServiceInfoFromServiceLocator(handle, serv_loc, serv_info));
}

STATUS SDBM_API_GetSITableLoadStatus(ULONG table_id, BOOLEAN *load_status)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetSITableLoadStatus(table_id, load_status));
}

STATUS SDBM_API_GetNumServices(FRONTEND_TYPE front_end_type, USHORT *num_services)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetNumServices(front_end_type, num_services));
}

STATUS SDBM_API_GetAssociatedDeliveryType(SERVICE_REF *service_ref, UBYTE *delivery_type, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetAssociatedDeliveryType(service_ref, delivery_type, db_type));
}

STATUS SDBM_API_GetLocatorByDVBServiceId(USHORT service_id, SDBM_DB_TYPE db_type, LOCATOR *service_locator)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_GetLocatorByDVBServiceId(service_id, db_type, service_locator));
}

#ifdef FEATURE_SKIPPED_SERVICE
/* Mock Function Implementation - Skipped Service (Conditional) */
STATUS SDBM_API_RefreshDbOnSkippedServiceUpdate(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RefreshDbOnSkippedServiceUpdate(handle, db_type));
}

BOOLEAN SDBM_API_IsSkippedService(SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, USHORT user_id)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_IsSkippedService(handle, pseudo_ch, user_id));
}
#endif /* FEATURE_SKIPPED_SERVICE */

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
/* Mock Function Implementation - Skip Channel by Card Bit (Conditional) */
STATUS SDBM_API_UpdateSkipChannelRegionBlock(UBYTE *region_data_block, BOOLEAN is_check_for_updation_required)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_UpdateSkipChannelRegionBlock(region_data_block, is_check_for_updation_required));
}
#endif /* FEATURE_SKIP_CHANNEL_BY_CARDBIT */

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
/* Mock Function Implementation - Channel Subscription (Conditional) */
STATUS SDBM_API_RegisterServiceCAStatusCallback(SDBM_ServiceCAStatusCLBKFUNC clbk)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RegisterServiceCAStatusCallback(clbk));
}
#endif /* FEATURE_CHANNEL_SUBSCRIPTION */

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
/* Mock Function Implementation - Skip Channel by Subscription Status (Conditional) */
STATUS SDBM_API_UpdateSkipChannelsBySubscriptionStatus(SDBM_SKIP_CH_UPDATE_REASON reason)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_UpdateSkipChannelsBySubscriptionStatus(reason));
}

STATUS SDBM_API_RegisterOWRRCValidationcallback(SDBM_ServiceAsRCValidationCLBKFUNC clbk)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_RegisterOWRRCValidationcallback(clbk));
}
#endif /* FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS */

/* Mock Function Implementation - PopulateServiceDeliveryDescriptorTag */
STATUS SDBM_API_PopulateServiceDeliveryDescriptorTag(SDBM_DB_TYPE db_type)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_PopulateServiceDeliveryDescriptorTag(db_type));
}

/* Mock Function Implementation - Service CA Type Processing */
BOOLEAN SDBM_API_ProcessServiceCAType(ULONG ca_type_mask, UBYTE free_ca_mode)
{
    return (GetInstance<sdbmCommonMock>().SDBM_API_ProcessServiceCAType(ca_type_mask, free_ca_mode));
}

}
