/*
 * Copyright (c) Synamedia Limited 2024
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
 * dvbsim.cpp
 * ============================
 *
 * @Author - Gemini Code Assist
 * @Created date - 2025-07-26
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for dvbsim.c file. It uses a Unique class object to handle C to CPP call transition.
 */

#include "dvbsimMock.h"

/* Mock Function Implementation */

void SDBM_API_GetNITAuthorizationStatus(UNAUTHORIZE_NIT_TABLE_STATUS *nit_authorization_status)
{
    GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetNITAuthorizationStatus(nit_authorization_status);
}

STATUS SDBM_API_SetSITableLoadStatus(ULONG table_index, BOOLEAN load_status)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_SetSITableLoadStatus(table_index, load_status));
}

STATUS APIGetDescriptor(DESC_TAG descriptor_Tag, TABLE_TYPE table_id, ULONG priv_desc_type, DESC_INPUT_DATA desc_input, UBYTE *info_byte, USHORT *info_byte_length)
{
    return (GetInstance<AppEngine_dvbsimMock>().APIGetDescriptor(descriptor_Tag, table_id, priv_desc_type, desc_input, info_byte, info_byte_length));
}

BOOLEAN ONSIM_IsOtherNetworkServicesSupported()
{
    return (GetInstance<AppEngine_dvbsimMock>().ONSIM_IsOtherNetworkServicesSupported());
}

STATUS APIGetRestartCatchupCapabilities(RESTART_CATCHUP_PROPERTY req_type, void *service_ref, void *restart_info)
{
    return (GetInstance<AppEngine_dvbsimMock>().APIGetRestartCatchupCapabilities(req_type, service_ref, restart_info));
}

STATUS SDBM_API_GetDVBServiceExtendedInfoByLocator(SDBM_CLIENT_HANDLE handle, EXTENDED_DVB_SERVICE_INFO *ext_serv_info, LOCATOR *serv_loc, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetDVBServiceExtendedInfoByLocator(handle, ext_serv_info, serv_loc, db_type));
}

BOOLEAN FAVOURITES_IsChannelNumberBelongsToFavourite(SERVICE_CHANNEL_NUM channel_num)
{
    return (GetInstance<AppEngine_dvbsimMock>().FAVOURITES_IsChannelNumberBelongsToFavourite(channel_num));
}

STATUS FAVOURITES_GetActualChannelNumber(SERVICE_CHANNEL_NUM fav_channel_num, SERVICE_CHANNEL_NUM *actual_channel_num, BOOLEAN find_nearest_serv, BOOLEAN *ch_found)
{
    return (GetInstance<AppEngine_dvbsimMock>().FAVOURITES_GetActualChannelNumber(fav_channel_num, actual_channel_num, find_nearest_serv, ch_found));
}

void CLIENT_GetNearestDCASearchInfo(NEAREST_DCA_SEARCH_INFO *client_dca_search_enable_info)
{
    GetInstance<AppEngine_dvbsimMock>().CLIENT_GetNearestDCASearchInfo(client_dca_search_enable_info);
}

STATUS SERVICEQUERY_FindNearestChannelNumber(BOOLEAN boundary_check, SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *nearest_chan_num)
{
    return (GetInstance<AppEngine_dvbsimMock>().SERVICEQUERY_FindNearestChannelNumber(boundary_check, chan_num, nearest_chan_num));
}

STATUS APIGetReplacementServiceBATLinkage(USHORT bouquet_id, UBYTE linkage_type, UBYTE *buffer, USHORT *length, SERVICE_REF *service_ref)
{
    return (GetInstance<AppEngine_dvbsimMock>().APIGetReplacementServiceBATLinkage(bouquet_id, linkage_type, buffer, length, service_ref));
}

STATUS CLIENT_GetLinkageTypePerFeature(TABLE_TYPE_LINKAGE_DESC table_type, LINKAGE_DESC_DATA linkage_desc_data_type, UBYTE *linkage_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetLinkageTypePerFeature(table_type, linkage_desc_data_type, linkage_type));
}

STATUS STORAGE_API_GetNoSignalDescData(STORAGE_NOSIGNAL_DESC_DATA *no_signal_desc_data)
{
    return (GetInstance<AppEngine_dvbsimMock>().STORAGE_API_GetNoSignalDescData(no_signal_desc_data));
}

STATUS APIGetNITLinkageDescriptor(USHORT network_id, UBYTE linkage_type, UBYTE *buffer, USHORT *length, SERVICE_REF *service_ref)
{
    return (GetInstance<AppEngine_dvbsimMock>().APIGetNITLinkageDescriptor(network_id, linkage_type, buffer, length, service_ref));
}

/* ENGAPIDvbSimGetLinkageService is defined in both dvbsim.c and dvbsim_new.c
 * (the source files under test), so no mock stub is needed here. */

STATUS ENGAPIOnSimGetServiceInfo(LOCATOR *serv_loc, DVB_SERVICE_INFO *service_info)
{
    return (GetInstance<AppEngine_dvbsimMock>().ENGAPIOnSimGetServiceInfo(serv_loc, service_info));
}

ULONG CLIENT_GetBroadcasterNetworkTuneDuration()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetBroadcasterNetworkTuneDuration());
}

STATUS ENGAPIStorageGetNetworkId(USHORT *network_id)
{
    return (GetInstance<AppEngine_dvbsimMock>().ENGAPIStorageGetNetworkId(network_id));
}

STATUS CLIENT_GetDefaultNoSignalDescData(UBYTE *default_len, UBYTE *default_desc_data)
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetDefaultNoSignalDescData(default_len, default_desc_data));
}

STATUS VIDEOGUARD_GetBouquetID(USHORT *bouquet_id)
{
    return (GetInstance<AppEngine_dvbsimMock>().VIDEOGUARD_GetBouquetID(bouquet_id));
}

STATUS APIRequestEventInfo(TAG *tag, EVENT_INFO_REQ *event_info_req, EVENT_INFO_RES *event_info_res)
{
    return (GetInstance<AppEngine_dvbsimMock>().APIRequestEventInfo(tag, event_info_req, event_info_res));
}

STATUS APICancelEventRequest(ULONG flag, TAG tag)
{
    return (GetInstance<AppEngine_dvbsimMock>().APICancelEventRequest(flag, tag));
}

BOOLEAN CLIENT_IsBATServicesSubsetOfOtherNetwork()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_IsBATServicesSubsetOfOtherNetwork());
}

BOOLEAN CLIENT_IsDynamicUpdationOfHomeTSRefEnabled()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_IsDynamicUpdationOfHomeTSRefEnabled());
}

STATUS ONSIM_GetFirstBroadcasterNetworkService(LOCATOR *serv_loc, SERVICE_TYPE svc_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().ONSIM_GetFirstBroadcasterNetworkService(serv_loc, svc_type));
}

STATUS SDBM_API_GetFirstBroadcasterNetworkService(SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc, SERVICE_TYPE svc_type, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetFirstBroadcasterNetworkService(handle, serv_loc, svc_type, db_type));
}

STATUS CLIENT_GetDefaultSiLanguagePref(ISO639* arg_default_si_lang)
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetDefaultSiLanguagePref(arg_default_si_lang));
}

STATUS APISetSiLang(ISO639 default_si_lang)
{
    return (GetInstance<AppEngine_dvbsimMock>().APISetSiLang(default_si_lang));
}

STATUS SDBM_API_GetNumServices(FRONTEND_TYPE front_end_type, USHORT *num_services)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetNumServices(front_end_type, num_services));
}

STATUS ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info)
{
    return (GetInstance<AppEngine_dvbsimMock>().ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(serv_loc, serv_info));
}

ULONG CLIENT_NumServicesWithEitSch()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_NumServicesWithEitSch());
}

BOOLEAN CLIENT_IsWaitForFastLoadCompleteOnBootUp()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_IsWaitForFastLoadCompleteOnBootUp());
}

STATUS APIInitSdtMode(TABLE_TYPE table_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().APIInitSdtMode(table_type));
}

STATUS APIInitEitServices(ULONG num_eit_sch_servie, UBYTE *num_eit_sch_days)
{
    return (GetInstance<AppEngine_dvbsimMock>().APIInitEitServices(num_eit_sch_servie, num_eit_sch_days));
}

STATUS CLIENT_GetNITSignatureInfo(USHORT *num_of_nit_signature, NIT_PASSPHRASE nit_signature_info[])
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetNITSignatureInfo(num_of_nit_signature, nit_signature_info));
}

BOOLEAN CLIENT_IsSignedNITEnable()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_IsSignedNITEnable());
}
STATUS APIRegisterNITPassphrase(UBYTE num_of_nit_signature, NIT_PASSPHRASE nit_signature_info[])
{
    return (GetInstance<AppEngine_dvbsimMock>().APIRegisterNITPassphrase(num_of_nit_signature, nit_signature_info));
}

void TRANSPORTSTREAM_HandleNewNIT()
{
    GetInstance<AppEngine_dvbsimMock>().TRANSPORTSTREAM_HandleNewNIT();
}

BOOLEAN CLIENT_DCSSLNBReprogramScanRequired()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_DCSSLNBReprogramScanRequired());
}

void SDBM_API_EnableNewTableProcessing(BOOLEAN enable)
{
    GetInstance<AppEngine_dvbsimMock>().SDBM_API_EnableNewTableProcessing(enable);
}

STATUS VIDEOGUARD_EnableBouquet(USHORT bouquet_id, BOOLEAN store_active_bouquet_id)
{
    return (GetInstance<AppEngine_dvbsimMock>().VIDEOGUARD_EnableBouquet(bouquet_id, store_active_bouquet_id));
}

ULONG CLIENT_GetTableMaskForServiceListUpdation()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetTableMaskForServiceListUpdation());
}

#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
SESTATUS SEFEEDERAPI_LogAllSDTAcquired(SEUBYTE *payload)
{
    return (GetInstance<AppEngine_dvbsimMock>().SEFEEDERAPI_LogAllSDTAcquired(payload));
}

SESTATUS SEFEEDERAPI_LogBATUpdate(SEUBYTE *payload)
{
    return (GetInstance<AppEngine_dvbsimMock>().SEFEEDERAPI_LogBATUpdate(payload));
}
#endif

STATUS FAVOURITES_Rollback()
{
    return (GetInstance<AppEngine_dvbsimMock>().FAVOURITES_Rollback());
}

BOOLEAN DVBEIM_IsValidGRIDQueryRequest(ULONG req_id)
{
    return (GetInstance<AppEngine_dvbsimMock>().DVBEIM_IsValidGRIDQueryRequest(req_id));
}

BOOLEAN DVBEIM_IsPFToScheduleMergeRequired(ULONG req_id)
{
    return (GetInstance<AppEngine_dvbsimMock>().DVBEIM_IsPFToScheduleMergeRequired(req_id));
}

STATUS TRANSPORTSTREAM_BufferThresholdHandler(ULONG event, void *payload)
{
    return (GetInstance<AppEngine_dvbsimMock>().TRANSPORTSTREAM_BufferThresholdHandler(event, payload));
}

void STORAGE_HandleNewNit()
{
    GetInstance<AppEngine_dvbsimMock>().STORAGE_HandleNewNit();
}

STATUS STREAMSTATE_GetCurrentLiveLocator(LOCATOR *current_loc)
{
    return (GetInstance<AppEngine_dvbsimMock>().STREAMSTATE_GetCurrentLiveLocator(current_loc));
}

ULONG SDBM_API_ServTypeMaskFromServType(SERVICE_TYPE service_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_ServTypeMaskFromServType(service_type));
}

BOOLEAN SDBM_API_ProcessServiceCAType(ULONG ca_type_mask, UBYTE free_ca_mode)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_ProcessServiceCAType(ca_type_mask, free_ca_mode));
}

STATUS APIDisableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    return (GetInstance<AppEngine_dvbsimMock>().APIDisableEitService(service_ref, table));
}

STATUS APIEnableEitService(const SERVICE_REF *service_ref, TABLE_TYPE table)
{
    return (GetInstance<AppEngine_dvbsimMock>().APIEnableEitService(service_ref, table));
}

STATUS SDBM_API_EnableAllEITScheduleInfo(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_EnableAllEITScheduleInfo(handle, db_type));
}

STATUS SDBM_API_DisableAllEITScheduleInfo(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_DisableAllEITScheduleInfo(handle, db_type));
}

STATUS SDBM_API_DisableEITScheduleInfo(UBYTE delivery_tag, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_DisableEITScheduleInfo(delivery_tag, db_type));
}

STATUS SDBM_API_CheckIfPseudoChIsInDb(SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, BOOLEAN *ch_found, USHORT *bat_index, BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_CheckIfPseudoChIsInDb(handle, pseudo_ch, ch_found, bat_index, find_nearest_serv, db_type));
}

STATUS SDBM_API_GetLocatorByIndex(SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc, USHORT index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetLocatorByIndex(handle, serv_loc, index, db_type));
}

STATUS SDBM_API_GetNumOfServices(SDBM_CLIENT_HANDLE handle, USHORT *num_services, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetNumOfServices(handle, num_services, db_type));
}

STATUS SDBM_API_ResetUserInfoInDb(SDBM_CLIENT_HANDLE handle, USHORT reset_bit_mask, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_ResetUserInfoInDb(handle, reset_bit_mask, db_type));
}

STATUS SDBM_API_UpdateUserInfoInDb(SDBM_CLIENT_HANDLE handle, USHORT user_mask, USHORT db_index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_UpdateUserInfoInDb(handle, user_mask, db_index, db_type));
}

BOOLEAN SDBM_API_ProcessService(SERVICE_REF *service_ref, SERVICE_TYPE service_type,SERVICE_CHANNEL_NUM pseudo_ch, 
    EPG_SERVICE_LIST_FILTER *filter,BOOLEAN *is_first_radio_service, LIST_SORT_CRITERIA *criteria, USHORT *genre_order)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_ProcessService(service_ref, service_type, pseudo_ch, 
        filter, is_first_radio_service, criteria, genre_order));
}

BOOLEAN SDBM_API_ProcessEITInfo(UBYTE filter_eit_info, SERV_INFO *serv_info)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_ProcessEITInfo(filter_eit_info, serv_info));
}

STATUS SDBM_API_GetEPGServiceInfoByIndex(SDBM_CLIENT_HANDLE handle, EPG_SERVICE_INFO *serv_info, USHORT index, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetEPGServiceInfoByIndex(handle, serv_info, index, db_type));
}

BOOLEAN SDBM_API_IsServiceAvailable(SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_IsServiceAvailable(handle, pseudo_ch, db_type));
}

STATUS APIGetXConnectionByType(XCONNECTION *xconnection, XCONNTYPE conn_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().APIGetXConnectionByType(xconnection, conn_type));
}

BOOLEAN CLIENT_PerformSGDAfterManualTune()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_PerformSGDAfterManualTune());
}

XSTATUS XTVAPPINIT_EnableMode(XINIT_MODE_BITMASK mode, BOOLEAN enable)
{
    return (GetInstance<AppEngine_dvbsimMock>().XTVAPPINIT_EnableMode(mode, enable));
}

ULONG CLIENT_MonitorSITableLoadStatusWhileScanning()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_MonitorSITableLoadStatusWhileScanning());
}

BOOLEAN NetworkSearch_IsSearchStarted()
{
    return (GetInstance<AppEngine_dvbsimMock>().NetworkSearch_IsSearchStarted());
}

STATUS SDBM_API_ResetDb(SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_ResetDb(handle, db_type));
}

BOOLEAN ONSIM_IsPCNBelongsToOtherNetworkServices(SERVICE_CHANNEL_NUM pcn)
{
    return (GetInstance<AppEngine_dvbsimMock>().ONSIM_IsPCNBelongsToOtherNetworkServices(pcn));
}

XSTATUS ENGAPIStreamStateGetCurrentDecoderInfoEx(CONTEXT_ID context_id, XCONNECTION * xconnection, STREAM_TYPE * stream_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, xconnection, stream_type));
}

STATUS STORAGE_API_PutDCSSStatusInfo(STORAGE_DCSS_LNB_INFO *dcss_info)
{
    return (GetInstance<AppEngine_dvbsimMock>().STORAGE_API_PutDCSSStatusInfo(dcss_info));
}

UBYTE CLIENT_GetVODLinkageServiceType()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetVODLinkageServiceType());
}

UBYTE CLIENT_GetVODServiceGroupIDMaskType()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetVODServiceGroupIDMaskType());
}

ULONG CLIENT_GetVODServiceGroupIDMaskValue()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetVODServiceGroupIDMaskValue());
}

UBYTE CLIENT_GetVODServiceGroupIDMask()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetVODServiceGroupIDMask());
}

ULONG CLIENT_GetServiceTypeForPFEventFiltering()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetServiceTypeForPFEventFiltering());
}

BOOLEAN CLIENT_IsPostProcessingRequiredForCableScan()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_IsPostProcessingRequiredForCableScan());
}

STATUS ONSIM_NewBatReceived()
{
    return (GetInstance<AppEngine_dvbsimMock>().ONSIM_NewBatReceived());
}

BOOLEAN TRANSPORTSTREAM_IsManualTuneCalledByEPG()
{
    return (GetInstance<AppEngine_dvbsimMock>().TRANSPORTSTREAM_IsManualTuneCalledByEPG());
}

STATUS XTVSIM_CreateReminderListToNotify()
{
    return (GetInstance<AppEngine_dvbsimMock>().XTVSIM_CreateReminderListToNotify());
}

STATUS STORAGE_SetBroadcasterNetworkID(USHORT network_id)
{
    return (GetInstance<AppEngine_dvbsimMock>().STORAGE_SetBroadcasterNetworkID(network_id));
}

BOOLEAN CLIENT_IsSIMonitoringEnabled()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_IsSIMonitoringEnabled());
}

BOOLEAN CLIENT_OverrideTimeOffsetFromTOT()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_OverrideTimeOffsetFromTOT());
}

STATUS STORAGE_SetLocalTimeOffset(SHORT local_time_offset)
{
    return (GetInstance<AppEngine_dvbsimMock>().STORAGE_SetLocalTimeOffset(local_time_offset));
}

void PROFILE_HandleTimeAvailable()
{
    GetInstance<AppEngine_dvbsimMock>().PROFILE_HandleTimeAvailable();
}

BOOLEAN VIDEOGUARD_IsSEMonitorStartRequired()
{
    return (GetInstance<AppEngine_dvbsimMock>().VIDEOGUARD_IsSEMonitorStartRequired());
}

void VIDEOGUARD_MonitorSE()
{
    GetInstance<AppEngine_dvbsimMock>().VIDEOGUARD_MonitorSE();
}

void STORAGE_HandleTDTAndTOTNotification()
{
    GetInstance<AppEngine_dvbsimMock>().STORAGE_HandleTDTAndTOTNotification();
}

BOOLEAN TRANSPORTSTREAM_IsManualTunePerformed()
{
    return (GetInstance<AppEngine_dvbsimMock>().TRANSPORTSTREAM_IsManualTunePerformed());
}

void TRANSPORTSTREAM_UpdateManualTuneCalledByEPG(BOOLEAN manual_tune_by_epg)
{
    GetInstance<AppEngine_dvbsimMock>().TRANSPORTSTREAM_UpdateManualTuneCalledByEPG(manual_tune_by_epg);
}

STATUS STORAGE_GetBroadcasterNetworkID(USHORT *network_id)
{
    return (GetInstance<AppEngine_dvbsimMock>().STORAGE_GetBroadcasterNetworkID(network_id));
}

BOOLEAN CLIENT_IsEITEnabledForThirdPartyServicesInBouquet()
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_IsEITEnabledForThirdPartyServicesInBouquet());
}

STATUS BLOCKED_RefreshBlockedOnBroadcasterUpdate()
{
    return (GetInstance<AppEngine_dvbsimMock>().BLOCKED_RefreshBlockedOnBroadcasterUpdate());
}

STATUS CLIENT_GetDbRefreshInfoOnBraodcasterUpdate(DB_REFRESH_INFO **db_refresh_info, USHORT *num_elements)
{
    return (GetInstance<AppEngine_dvbsimMock>().CLIENT_GetDbRefreshInfoOnBraodcasterUpdate(db_refresh_info, num_elements));
}

STATUS TRANSPORTSTREAM_GetTSInfoForIndex(USHORT ts_index, ULONG front_end_type, TRANSPORT_STREAM* transport_stream)
{
    return (GetInstance<AppEngine_dvbsimMock>().TRANSPORTSTREAM_GetTSInfoForIndex(ts_index, front_end_type, transport_stream));
}

STATUS TIMERUTIL_StopTimer(ULONG timer_id)
{
    return (GetInstance<AppEngine_dvbsimMock>().TIMERUTIL_StopTimer(timer_id));
}

STATUS ENGAPIStorageGetDCSSNITPID(USHORT *nit_pid)
{
    return (GetInstance<AppEngine_dvbsimMock>().ENGAPIStorageGetDCSSNITPID(nit_pid));
}

STATUS STORAGE_API_PutNoSignalDescData(STORAGE_NOSIGNAL_DESC_DATA *no_signal_desc_data)
{
    return (GetInstance<AppEngine_dvbsimMock>().STORAGE_API_PutNoSignalDescData(no_signal_desc_data));
}

BOOLEAN SDBM_API_ProcessStartChannelNumber(ULONG pseudo_ch, ULONG start_ch_num)
{
    return GetInstance<AppEngine_dvbsimMock>().SDBM_API_ProcessStartChannelNumber(pseudo_ch, start_ch_num);
}

SERVICE_DELIVERY_TYPE SDBM_API_GetServiceDeliveryType(UBYTE delivery_tag)
{
    return GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetServiceDeliveryType(delivery_tag);
}

STATUS ENGAPITransportStreamGetFrontEndTypes(ULONG* front_end_types, USHORT* num_of_front_end)
{
    return GetInstance<AppEngine_dvbsimMock>().ENGAPITransportStreamGetFrontEndTypes(front_end_types, num_of_front_end);
}

void SDBM_API_SetBATFlushInfo(BOOLEAN enable_flush)
{
    GetInstance<AppEngine_dvbsimMock>().SDBM_API_SetBATFlushInfo(enable_flush);
}

STATUS ONSIM_GetServiceWithChannelNumber(USHORT channel_num, ONS_SERVICE_INFO* ons_info, BOOLEAN find_nearest_serv)
{
    return GetInstance<AppEngine_dvbsimMock>().ONSIM_GetServiceWithChannelNumber(channel_num, ons_info, find_nearest_serv);
}

USHORT ONSIM_GetSlotIndexFromChannelNumber(USHORT channel_num, BOOLEAN find_nearest_serv)
{
    return GetInstance<AppEngine_dvbsimMock>().ONSIM_GetSlotIndexFromChannelNumber(channel_num, find_nearest_serv);
}

STATUS STORAGE_IsSuperLNBModeActive(BOOLEAN* is_active)
{
    return GetInstance<AppEngine_dvbsimMock>().STORAGE_IsSuperLNBModeActive(is_active);
}

STATUS TRANSPORTSTREAM_TuneToTransportStream(USHORT tuner_id, TRANSPORT_STREAM* ts, BOOLEAN is_background)
{
    return GetInstance<AppEngine_dvbsimMock>().TRANSPORTSTREAM_TuneToTransportStream(tuner_id, ts, is_background);
}

STATUS ENGAPIOnSimGetServiceName(LOCATOR* locator, UBYTE* service_name, USHORT* name_len)
{
    return GetInstance<AppEngine_dvbsimMock>().ENGAPIOnSimGetServiceName(locator, service_name, name_len);
}

STATUS ONSIM_ReOrderOtherNetworkServicesAccordingToBAT()
{
    return (GetInstance<AppEngine_dvbsimMock>().ONSIM_ReOrderOtherNetworkServicesAccordingToBAT());
}

STATUS VIDEOGUARD_CheckAndUpdateCSB()
{
    return (GetInstance<AppEngine_dvbsimMock>().VIDEOGUARD_CheckAndUpdateCSB());
}

STATUS ENGAPIFavouritesRefreshFavouriteServiceList(LIST_REFRESH_MODE refresh_mode, BOOLEAN defragment)
{
    return (GetInstance<AppEngine_dvbsimMock>().ENGAPIFavouritesRefreshFavouriteServiceList(refresh_mode, defragment));
}

STATUS ENGAPITransportStreamGetPrimaryFrontEndType(ULONG* front_end_type)
{
    return GetInstance<AppEngine_dvbsimMock>().ENGAPITransportStreamGetPrimaryFrontEndType(front_end_type);
}

STATUS NetworkSearch_GetLockedTSIndex(ULONG db_handle, USHORT* ts_index)
{
    return GetInstance<AppEngine_dvbsimMock>().NetworkSearch_GetLockedTSIndex(db_handle, ts_index);
}

STATUS APIGetTableVersion(TABLE_TYPE tbl_type, TABLE_PARAMS *table_params, UBYTE *version_number, XCONNECTION xconn)
{
    return GetInstance<AppEngine_dvbsimMock>().APIGetTableVersion(tbl_type, table_params, version_number, xconn);
}

UBYTE SDBM_API_GetServiceStatusByIndex(USHORT serv_index, SDBM_DB_TYPE db_type)
{
    return GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetServiceStatusByIndex(serv_index, db_type);
}

STATUS SDBM_API_GetServiceRefList(EPG_SERVICE_LIST_FILTER *epg_serv_filter, SERVICE_REF *srv_ref, ULONG *num_of_services, SDBM_DB_TYPE db_type)
{
    return GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetServiceRefList(epg_serv_filter, srv_ref, num_of_services, db_type);
}

STATUS SDBM_API_CreateLocatorList(SDBM_CLIENT_HANDLE handle, DVB_SERVICE_LIST *srv_list, DVB_SERVICE_FILTER *srv_filter, SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_CreateLocatorList(handle, srv_list, srv_filter, db_type));
}

STATUS SDBM_API_GetDvbServiceInfoByLocator(DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc, BOOLEAN *is_sdt_info_available, SDBM_DB_TYPE db_type)
{
    return GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetDvbServiceInfoByLocator(serv_info, serv_loc, is_sdt_info_available, db_type);
}

STATUS SDBM_API_GetDvbServiceInfoByByActualChannelNumber(DVB_SERVICE_INFO *serv_info, SERVICE_CHANNEL_NUM chan_num, BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type)
{
    return GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetDvbServiceInfoByByActualChannelNumber(serv_info, chan_num, find_nearest_serv, db_type);
}

STATUS SDBM_API_GetLocatorByDVBServiceId(USHORT service_id, SDBM_DB_TYPE db_type, LOCATOR *service_locator)
{
    return GetInstance<AppEngine_dvbsimMock>().SDBM_API_GetLocatorByDVBServiceId(service_id, db_type, service_locator);
}

XSTATUS ENGAPIStreamEnableStreams(XBOOL enable, XUSHORT reason, XUSHORT type)
{
    return GetInstance<AppEngine_dvbsimMock>().ENGAPIStreamEnableStreams(enable, reason, type);
}

STATUS TIMERUTIL_StartTimer(ULONG *timer_id, ULONG delay, TIMER_CALLBACK timer_callback, TAG user_data)
{
    return GetInstance<AppEngine_dvbsimMock>().TIMERUTIL_StartTimer(timer_id, delay, timer_callback, user_data);
}

STATUS APIGetLinkageDescriptorEx(LINKAGE_DESC_REQUEST_INFO *request_info, USHORT start_index, USHORT *num_linkage_desc_info, LINKAGE_DESC_INFO *linkage_services)
{
    return GetInstance<AppEngine_dvbsimMock>().APIGetLinkageDescriptorEx(request_info, start_index, num_linkage_desc_info, linkage_services);
}

STATUS APIBouquetServiceRef(SERVICE_TYPE service_type, USHORT bouquet_id, USHORT counter, SERVICE_REF *service_ref)
{
    return GetInstance<AppEngine_dvbsimMock>().APIBouquetServiceRef(service_type, bouquet_id, counter, service_ref);
}

STATUS APINetworkServiceRef(SERVICE_TYPE service_type, USHORT counter, SERVICE_REF *service_ref)
{
    return GetInstance<AppEngine_dvbsimMock>().APINetworkServiceRef(service_type, counter, service_ref);
}

STATUS APIServiceRef(SERVICE_TYPE service_type, USHORT counter, SERVICE_REF *service_ref)
{
    return GetInstance<AppEngine_dvbsimMock>().APIServiceRef(service_type, counter, service_ref);
}

STATUS DVBEIM_GetPFEvent(SERVICE_REF *service_ref, USHORT *event_id, ULONG *event_end_time)
{
    return GetInstance<AppEngine_dvbsimMock>().DVBEIM_GetPFEvent(service_ref, event_id, event_end_time);
}

STATUS ENGAPIDvbEimGetDVBEitPFInfo(LOCATOR *evt_loc, SCHEDULE_EVENT *evt_info)
{
    return GetInstance<AppEngine_dvbsimMock>().ENGAPIDvbEimGetDVBEitPFInfo(evt_loc, evt_info);
}

BOOLEAN APPBASE_CompareDVBEventInfo(void *evt_info1, void *evt_info2)
{
    return GetInstance<AppEngine_dvbsimMock>().APPBASE_CompareDVBEventInfo(evt_info1, evt_info2);
}

void DVBEIM_UpdateCurrentEventInfo(LOCATOR *serv_loc)
{
    GetInstance<AppEngine_dvbsimMock>().DVBEIM_UpdateCurrentEventInfo(serv_loc);
}

STATUS SDBM_API_UpdateSITableProcess(SDBM_CLIENT_HANDLE handle, ULONG table_id, BOOLEAN is_sync_required)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_UpdateSITableProcess(handle, table_id, is_sync_required));
}

void PROFILE_InitialiseUserInfo(BOOLEAN reset, ULONG cache_type_mask)
{
    GetInstance<AppEngine_dvbsimMock>().PROFILE_InitialiseUserInfo(reset, cache_type_mask);
}

STATUS SERVICEQUERY_CreateSortedServiceDatebase(SORT_ACTION sort_action)
{
    return (GetInstance<AppEngine_dvbsimMock>().SERVICEQUERY_CreateSortedServiceDatebase(sort_action));
}

STATUS APIRegisterSIMonitoringTS(SERVICE_REF *serv_ref, UBYTE num_of_ts, ULONG reserved)
{
    return GetInstance<AppEngine_dvbsimMock>().APIRegisterSIMonitoringTS(serv_ref, num_of_ts, reserved);
}

void STORAGE_UpdateEntryPoint(USHORT network_id)
{
    GetInstance<AppEngine_dvbsimMock>().STORAGE_UpdateEntryPoint(network_id);
}

STATUS BLOCKED_RefreshOnSDTUpdate(USHORT transport_stream_id)
{
    return (GetInstance<AppEngine_dvbsimMock>().BLOCKED_RefreshOnSDTUpdate(transport_stream_id));
}

void SERVICEQUERY_ProcessNewSDT(BOOLEAN flag)
{
    GetInstance<AppEngine_dvbsimMock>().SERVICEQUERY_ProcessNewSDT(flag);
}

STATUS LPS_API_SetConfigParams(LPS_CONFIG_PARAMS lps_config_param, void *value)
{
    return GetInstance<AppEngine_dvbsimMock>().LPS_API_SetConfigParams(lps_config_param, value);
}

STATUS SYSTEM_NotifyTimeUpdate(USHORT time_type)
{
    return GetInstance<AppEngine_dvbsimMock>().SYSTEM_NotifyTimeUpdate(time_type);
}

TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *nds_time)
{
    return GetInstance<AppEngine_dvbsimMock>().ConvertNdsTimeToTimeStamp(nds_time);
}

STATUS SDBM_API_FindNearestChannelNumber(SDBM_CLIENT_HANDLE handle, SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *bat_chan_num, BOOLEAN *ch_found, SDBM_DB_TYPE db_type)
{
    return GetInstance<AppEngine_dvbsimMock>().SDBM_API_FindNearestChannelNumber(handle, chan_num, bat_chan_num, ch_found, db_type);
}

STATUS SDBM_API_PopulateServiceDeliveryDescriptorTag(SDBM_DB_TYPE db_type)
{
    return (GetInstance<AppEngine_dvbsimMock>().SDBM_API_PopulateServiceDeliveryDescriptorTag(db_type));
}

STATUS CLIENT_GetTestNetworkId(USHORT *test_nw_id)
{
    return GetInstance<AppEngine_dvbsimMock>().CLIENT_GetTestNetworkId(test_nw_id);
}

STATUS CLIENT_GetBroadcasterNetworkIdList(USHORT **nw_ids, UBYTE *no_of_nw_ids)
{
    return GetInstance<AppEngine_dvbsimMock>().CLIENT_GetBroadcasterNetworkIdList(nw_ids, no_of_nw_ids);
}

STATUS ENGAPIProfileRefreshServiceList(LIST_REFRESH_MODE refresh_mode)
{
    return GetInstance<AppEngine_dvbsimMock>().ENGAPIProfileRefreshServiceList(refresh_mode);
}

void APPBASE_ChangeEndianShort(USHORT *value)
{
    GetInstance<AppEngine_dvbsimMock>().APPBASE_ChangeEndianShort(value);
}

void APPBASE_ChangeEndianLong(ULONG *value, UBYTE size)
{
    GetInstance<AppEngine_dvbsimMock>().APPBASE_ChangeEndianLong(value, size);
}

STATUS ENGAPIStorageGetDCSSMigrationId(UBYTE *migration_id_nvram)
{
    return GetInstance<AppEngine_dvbsimMock>().ENGAPIStorageGetDCSSMigrationId(migration_id_nvram);
}

BOOLEAN SDBM_API_ProcessEndChannelNumber(ULONG pseudo_ch, ULONG end_ch_num)
{
    return GetInstance<AppEngine_dvbsimMock>().SDBM_API_ProcessEndChannelNumber(pseudo_ch, end_ch_num);
}

BOOLEAN APPBASE_CompareDVBEventRef(DVB_EVENT_REF *first_evt_ref, DVB_EVENT_REF *second_ev_ref)
{
    return GetInstance<AppEngine_dvbsimMock>().APPBASE_CompareDVBEventRef(first_evt_ref, second_ev_ref);
}


// DBS API external functions - unique to dvbsim_new.c
SYSTEM_STATUS DBS_API_GetNITAuthorizationStatus(DBS_UNAUTHORIZE_NIT_TABLE_STATUS *auth_status)
{
    return GetInstance<AppEngine_dvbsimMock>().DBS_API_GetNITAuthorizationStatus(auth_status);
}

SYSTEM_STATUS DBS_API_SetSITableLoadStatus(uint32_t table_id, bool load_status)
{
    return GetInstance<AppEngine_dvbsimMock>().DBS_API_SetSITableLoadStatus(table_id, load_status);
}

// Additional external dependencies used by dvbsim_new.c
// Database utility functions
STATUS DBUTIL_GetServiceLocatorFromType(SERVICE_TYPE svc_type, LOCATOR *serv_locator)
{
    return GetInstance<AppEngine_dvbsimMock>().DBUTIL_GetServiceLocatorFromType(svc_type, serv_locator);
}

STATUS DBUTIL_CreateServiceList(DVB_SERVICE_FILTER *serv_list_filter, DVB_SERVICE_REF *serv_ref_list, USHORT *serv_ref_list_size)
{
    return GetInstance<AppEngine_dvbsimMock>().DBUTIL_CreateServiceList(serv_list_filter, serv_ref_list, serv_ref_list_size);
}

STATUS DBUTIL_IsLCNPresent(USHORT pseudo_ch, BOOLEAN *found)
{
    return GetInstance<AppEngine_dvbsimMock>().DBUTIL_IsLCNPresent(pseudo_ch, found);
}

// Service query functions
STATUS SERVICEQUERY_GetAlternateServiceLocator(SERVICE_QUERY_FILTER_TYPE filter_type, LOCATOR *alternate_serv_loc)
{
    return GetInstance<AppEngine_dvbsimMock>().SERVICEQUERY_GetAlternateServiceLocator(filter_type, alternate_serv_loc);
}

STATUS SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter(EPG_SERVICE_LIST_FILTER *epg_filter, DVB_SERVICE_FILTER *dvb_filter)
{
    return GetInstance<AppEngine_dvbsimMock>().SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter(epg_filter, dvb_filter);
}

STATUS SERVICEQUERY_GetEPGServiceInfo(FIND_TYPE type, LOCATOR *serv_loc, SERVICE_CHANNEL_NUM *channel_num, BOOLEAN find_nearest_serv, EPG_SERVICE_INFO *serv_info)
{
    return GetInstance<AppEngine_dvbsimMock>().SERVICEQUERY_GetEPGServiceInfo(type, serv_loc, channel_num, find_nearest_serv, serv_info);
}

// Data provider API functions
SYSTEM_STATUS DP_API_SetConfigParams(DP_API_CONFIG_PARAMS config_params, void *value)
{
    return GetInstance<AppEngine_dvbsimMock>().DP_API_SetConfigParams(config_params, value);
}

uint32_t DBS_API_GetServTypeMaskFromServType(uint32_t service_type)
{
    return GetInstance<AppEngine_dvbsimMock>().DBS_API_GetServTypeMaskFromServType(service_type);
}

SYSTEM_STATUS DBS_API_EnableAllEITScheduleInfo(void)
{
    return GetInstance<AppEngine_dvbsimMock>().DBS_API_EnableAllEITScheduleInfo();
}

SYSTEM_STATUS DBS_API_DisableAllEITScheduleInfo(void)
{
    return GetInstance<AppEngine_dvbsimMock>().DBS_API_DisableAllEITScheduleInfo();
}
#ifdef EVOC_TARGET_ENABLED
// Engine API functions
STATUS ENGAPIDvbSimGetServiceType(LOCATOR *serv_loc, SERVICE_TYPE *service_type)
{
    return GetInstance<AppEngine_dvbsimMock>().ENGAPIDvbSimGetServiceType(serv_loc, service_type);
}
#endif
STATUS APIGetSTBOperatingMode(OPERATING_MODES *mode)
{
    return GetInstance<AppEngine_dvbsimMock>().APIGetSTBOperatingMode(mode);
}

STATUS LEDFrontPanel_DisplayTimeOnBootup()
{
    return GetInstance<AppEngine_dvbsimMock>().LEDFrontPanel_DisplayTimeOnBootup();
}

STATUS ENGAPISystemIsApplicationActive(BOOLEAN *is_app_active)
{
    return GetInstance<AppEngine_dvbsimMock>().ENGAPISystemIsApplicationActive(is_app_active);
}

void ENGAPIAppStateSetLastITVExitEvent(ULONG event)
{
    GetInstance<AppEngine_dvbsimMock>().ENGAPIAppStateSetLastITVExitEvent(event);
}

STATUS ApplicationExitInteractive(void)
{
    return GetInstance<AppEngine_dvbsimMock>().ApplicationExitInteractive();
}
#ifdef ENABLE_FP_MONITORING
STATUS FPMONITOR_InitiateFPMonitor(void)
{
    return GetInstance<AppEngine_dvbsimMock>().FPMONITOR_InitiateFPMonitor();
}

STATUS FPMONITOR_HandleEvent(FP_MONITOR_EVENT event, FP_MONITOR_EVENT_PAYLOAD *payload)
{
    return GetInstance<AppEngine_dvbsimMock>().FPMONITOR_HandleEvent(event, payload);
}
#endif /* ENABLE_FP_MONITORING */
#ifdef EVOC_TARGET_ENABLED
// DVBSIM utility functions
STATUS DVBSIM_CheckIfServRefIsInTable(LOCATOR *service_loc, BOOLEAN *service_found, USHORT *service_index)
{
    return GetInstance<AppEngine_dvbsimMock>().DVBSIM_CheckIfServRefIsInTable(service_loc, service_found, service_index);
}
#endif
