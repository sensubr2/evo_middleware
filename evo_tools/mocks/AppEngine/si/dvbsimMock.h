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
 * dvbsimMock.h
 * ============================
 *
 * @Author - Gemini Code Assist
 * @Created date - 2024-07-26
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for dvbsim.c file. It uses a Unique class object to handle C to CPP call transition.
 */

#ifndef DVBSIM_MOCK_HEADER
#define DVBSIM_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original dvbsim.c file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <string.h>

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apirtc.h"
//#include "rtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#ifdef __cplusplus
#define class c_struct_class_member // Temporarily define 'class' to avoid keyword clash
#define operator c_struct_operator_member // Temporarily define 'class' to avoid keyword clash
#endif
#include "naviapi.h"
#ifdef __cplusplus
#undef class // Restore 'class' as a keyword for C++
#undef operator // Restore 'operator' as a keword for C++
#endif

/* Girgit */
#include "gimtypes.h"

#include "lpsapi_common.h"

/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "stream.h"
#include "corestubs.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "system.h"
#include "favourites.h"
#include "cablescan.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "girgitmanageradapter.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
/* SE Specefic */
#include "setypes.h"
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "sefeeder.h"
#include "statengineinit.h"
#endif

#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include "appmgr.h"
#include "appvod.h"
#endif

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/

#include "blocked.h"
#include "biss.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "timebasedblock.h"
#include "pmm.h"
#include "sdbm.h"
#include "sdbmadapter.h"
#include "clientdef.h"
#include "switchback.h"
#include "context.h"

#ifdef ENGINE_AIT_SUPPORT_ENABLED
#include "api_ait.h"
#include "aithandler.h"
#endif
#ifdef ENABLED_WATER_MARKING_SUPPORT
#include "system_common.h"
#include "wm_api.h"
#endif /* ENABLED_WATER_MARKING_SUPPORT */
#ifdef FEATURE_MOSAIC
#include "mosaic.h"
#endif
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "recommendations.h"
#endif
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
#include "caservicemapping.h"
#endif

#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

#ifdef FEATURE_CHANNEL_SEGMENTATION
#include "channelsegmentation.h"
#endif /*FEATURE_CHANNEL_SEGMENTATION*/
/* For Logger */
#include "appenglog.h"

#ifdef FEATURE_OPEN_APP_SUPPORT
#include "frontpanel.h"
#include "sevensegmentdisplay.h"
#include "ledfrontpanel.h"
#endif

#include "sqlite3.h"
#include "system_common.h"
#include "db_client_api.h"
#include "service_api.h"
#include "dbutil.h"
#include "commercialicon.h"
#ifdef ENABLE_FP_MONITORING
#include "fpmonitor.h"
#endif /* ENABLE_FP_MONITORING */

typedef uint32_t TIME_STAMP;
extern TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *nds_time);

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class AppEngine_dvbsimMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_dvbsimMock(){}

    /* Mock APIs */
    MOCK_METHOD(void, SDBM_API_GetNITAuthorizationStatus, (UNAUTHORIZE_NIT_TABLE_STATUS *nit_authorization_status), ());
    MOCK_METHOD(STATUS, SDBM_API_SetSITableLoadStatus, (ULONG table_index, BOOLEAN load_status), ());
    MOCK_METHOD(STATUS, APIGetDescriptor, (DESC_TAG descriptor_Tag, TABLE_TYPE table_id, ULONG priv_desc_type, DESC_INPUT_DATA desc_input, UBYTE *info_byte, USHORT *info_byte_length), ());
    MOCK_METHOD(BOOLEAN, ONSIM_IsOtherNetworkServicesSupported, (), ());
    MOCK_METHOD(STATUS, APIGetRestartCatchupCapabilities, (RESTART_CATCHUP_PROPERTY req_type, void *service_ref, void *restart_info), ());
    MOCK_METHOD(STATUS, SDBM_API_GetDVBServiceExtendedInfoByLocator, (SDBM_CLIENT_HANDLE handle, EXTENDED_DVB_SERVICE_INFO *ext_serv_info, LOCATOR *serv_loc, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(BOOLEAN, FAVOURITES_IsChannelNumberBelongsToFavourite, (SERVICE_CHANNEL_NUM channel_num), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetActualChannelNumber, (SERVICE_CHANNEL_NUM fav_channel_num, SERVICE_CHANNEL_NUM *actual_channel_num, BOOLEAN find_nearest_serv, BOOLEAN *ch_found), ());
    MOCK_METHOD(void, CLIENT_GetNearestDCASearchInfo, (NEAREST_DCA_SEARCH_INFO *client_dca_search_enable_info), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_FindNearestChannelNumber, (BOOLEAN boundary_check, SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *nearest_chan_num), ());
    MOCK_METHOD(STATUS, APIGetReplacementServiceBATLinkage, (USHORT bouquet_id, UBYTE linkage_type, UBYTE *buffer, USHORT *length, SERVICE_REF *service_ref), ());
    MOCK_METHOD(STATUS, CLIENT_GetLinkageTypePerFeature, (TABLE_TYPE_LINKAGE_DESC table_type, LINKAGE_DESC_DATA linkage_desc_data_type, UBYTE *linkage_type), ());
    MOCK_METHOD(STATUS, STORAGE_API_GetNoSignalDescData, (STORAGE_NOSIGNAL_DESC_DATA *no_signal_desc_data), ());
    MOCK_METHOD(STATUS, APIGetNITLinkageDescriptor, (USHORT network_id, UBYTE linkage_type, UBYTE *buffer, USHORT *length, SERVICE_REF *service_ref), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetLinkageService, (UBYTE table_type, UBYTE linkage_type, UBYTE *buffer, USHORT *length, LOCATOR *service_locator), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetServiceInfo, (LOCATOR *serv_loc, DVB_SERVICE_INFO *service_info), ());
    MOCK_METHOD(ULONG, CLIENT_GetBroadcasterNetworkTuneDuration, (), ());
    MOCK_METHOD(STATUS, ENGAPIStorageGetNetworkId, (USHORT *network_id), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultNoSignalDescData, (UBYTE *default_len, UBYTE *default_desc_data), ());
    MOCK_METHOD(STATUS, VIDEOGUARD_GetBouquetID, (USHORT *bouquet_id), ());
    MOCK_METHOD(STATUS, APIRequestEventInfo, (TAG *tag, EVENT_INFO_REQ *event_info_req, EVENT_INFO_RES *event_info_res), ());
    MOCK_METHOD(STATUS, APICancelEventRequest, (ULONG flag, TAG tag), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsBATServicesSubsetOfOtherNetwork, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsDynamicUpdationOfHomeTSRefEnabled, (), ());
    MOCK_METHOD(STATUS, ONSIM_GetFirstBroadcasterNetworkService, (LOCATOR *serv_loc, SERVICE_TYPE svc_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetFirstBroadcasterNetworkService, (SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc, SERVICE_TYPE svc_type, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, CLIENT_GetDefaultSiLanguagePref, (ISO639* arg_default_si_lang), ());
    MOCK_METHOD(STATUS, APISetSiLang, (ISO639 default_si_lang), ());
    MOCK_METHOD(STATUS, SDBM_API_GetNumServices, (FRONTEND_TYPE front_end_type, USHORT *num_services), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator, (LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(ULONG, CLIENT_NumServicesWithEitSch, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsWaitForFastLoadCompleteOnBootUp, (), ());
    MOCK_METHOD(STATUS, APIInitSdtMode, (TABLE_TYPE table_type), ());
    MOCK_METHOD(STATUS, APIInitEitServices, (ULONG num_eit_sch_servie, UBYTE *num_eit_sch_days), ());
    MOCK_METHOD(STATUS, CLIENT_GetNITSignatureInfo, (USHORT *num_of_nit_signature, NIT_PASSPHRASE nit_signature_info[]), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSignedNITEnable, (), ());
    MOCK_METHOD(STATUS, APIRegisterNITPassphrase, (UBYTE num_of_nit_signature, NIT_PASSPHRASE nit_signature_info[]), ());
    MOCK_METHOD(BOOLEAN, CLIENT_DCSSLNBReprogramScanRequired, (), ());
    MOCK_METHOD(void, SDBM_API_EnableNewTableProcessing, (BOOLEAN enable), ());
    MOCK_METHOD(STATUS, VIDEOGUARD_EnableBouquet, (USHORT bouquet_id, BOOLEAN store_active_bouquet_id), ());
    MOCK_METHOD(ULONG, CLIENT_GetTableMaskForServiceListUpdation, (), ());
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
    MOCK_METHOD(SESTATUS, SEFEEDERAPI_LogBATUpdate, (SEUBYTE *payload), ());
    MOCK_METHOD(SESTATUS, SEFEEDERAPI_LogAllSDTAcquired, (SEUBYTE *payload), ());
#endif
    MOCK_METHOD(STATUS, FAVOURITES_Rollback, (), ());
    MOCK_METHOD(BOOLEAN, DVBEIM_IsValidGRIDQueryRequest, (ULONG req_id), ());
    MOCK_METHOD(BOOLEAN, DVBEIM_IsPFToScheduleMergeRequired, (ULONG req_id), ());
    MOCK_METHOD(STATUS, TRANSPORTSTREAM_BufferThresholdHandler, (ULONG event, void *payload), ());
    MOCK_METHOD(void, TRANSPORTSTREAM_HandleNewNIT, (), ());
    MOCK_METHOD(void, STORAGE_HandleNewNit, (), ());
    MOCK_METHOD(STATUS, STREAMSTATE_GetCurrentLiveLocator, (LOCATOR *current_loc), ());
    MOCK_METHOD(ULONG, SDBM_API_ServTypeMaskFromServType, (SERVICE_TYPE service_type), ());
    MOCK_METHOD(BOOLEAN, SDBM_API_ProcessServiceCAType, (ULONG ca_type_mask, UBYTE free_ca_mode), ());
    MOCK_METHOD(STATUS, APIDisableEitService, (const SERVICE_REF *service_ref, TABLE_TYPE table), ());
    MOCK_METHOD(STATUS, APIEnableEitService, (const SERVICE_REF *service_ref, TABLE_TYPE table), ());
    MOCK_METHOD(STATUS, SDBM_API_DisableAllEITScheduleInfo, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_DisableEITScheduleInfo, (UBYTE delivery_tag, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_CheckIfPseudoChIsInDb, (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, BOOLEAN *ch_found, USHORT *bat_index, BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetLocatorByIndex, (SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc, USHORT index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetNumOfServices, (SDBM_CLIENT_HANDLE handle, USHORT *num_services, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_ResetUserInfoInDb, (SDBM_CLIENT_HANDLE handle, USHORT reset_bit_mask, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_UpdateUserInfoInDb, (SDBM_CLIENT_HANDLE handle, USHORT user_mask, USHORT db_index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(BOOLEAN, SDBM_API_ProcessService, (SERVICE_REF *service_ref, SERVICE_TYPE service_type,SERVICE_CHANNEL_NUM pseudo_ch,
        EPG_SERVICE_LIST_FILTER *filter,BOOLEAN *is_first_radio_service, LIST_SORT_CRITERIA *criteria, USHORT *genre_order), ());
    MOCK_METHOD(BOOLEAN, SDBM_API_ProcessEITInfo, (UBYTE filter_eit_info, SERV_INFO *serv_info), ());
    MOCK_METHOD(STATUS, SDBM_API_GetEPGServiceInfoByIndex, (SDBM_CLIENT_HANDLE handle, EPG_SERVICE_INFO *serv_info, USHORT index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(BOOLEAN, SDBM_API_IsServiceAvailable, (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, APIGetXConnectionByType, (XCONNECTION *xconnection, XCONNTYPE conn_type), ());
    MOCK_METHOD(BOOLEAN, CLIENT_PerformSGDAfterManualTune, (), ());
    MOCK_METHOD(XSTATUS, XTVAPPINIT_EnableMode, (XINIT_MODE_BITMASK mode, BOOLEAN enable), ());
    MOCK_METHOD(ULONG, CLIENT_MonitorSITableLoadStatusWhileScanning, (), ());
    MOCK_METHOD(BOOLEAN, NetworkSearch_IsSearchStarted, (), ());
    MOCK_METHOD(STATUS, SDBM_API_ResetDb, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(BOOLEAN, ONSIM_IsPCNBelongsToOtherNetworkServices, (SERVICE_CHANNEL_NUM pcn), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamStateGetCurrentDecoderInfoEx, (CONTEXT_ID context_id, XCONNECTION * xconnection, STREAM_TYPE * stream_type), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutDCSSStatusInfo, (STORAGE_DCSS_LNB_INFO *dcss_info), ());
    MOCK_METHOD(UBYTE, CLIENT_GetVODLinkageServiceType, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetVODServiceGroupIDMaskType, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetVODServiceGroupIDMaskValue, (), ());
    MOCK_METHOD(UBYTE, CLIENT_GetVODServiceGroupIDMask, (), ());
    MOCK_METHOD(ULONG, CLIENT_GetServiceTypeForPFEventFiltering, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsPostProcessingRequiredForCableScan, (), ());
    MOCK_METHOD(STATUS, ONSIM_NewBatReceived, (), ());
    MOCK_METHOD(BOOLEAN, TRANSPORTSTREAM_IsManualTuneCalledByEPG, (), ());
    MOCK_METHOD(STATUS, XTVSIM_CreateReminderListToNotify, (), ());
    MOCK_METHOD(STATUS, STORAGE_SetBroadcasterNetworkID, (USHORT network_id), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsSIMonitoringEnabled, (), ());
    MOCK_METHOD(BOOLEAN, CLIENT_OverrideTimeOffsetFromTOT, (), ());
    MOCK_METHOD(STATUS, STORAGE_SetLocalTimeOffset, (SHORT local_time_offset), ());
    MOCK_METHOD(void, PROFILE_HandleTimeAvailable, (), ());
    MOCK_METHOD(BOOLEAN, VIDEOGUARD_IsSEMonitorStartRequired, (), ());
    MOCK_METHOD(void, VIDEOGUARD_MonitorSE, (), ());
    MOCK_METHOD(void, STORAGE_HandleTDTAndTOTNotification, (), ());
    MOCK_METHOD(STATUS, PMM_HandleTDTAcquired, (), ());
    MOCK_METHOD(BOOLEAN, TRANSPORTSTREAM_IsManualTunePerformed, (), ());
    MOCK_METHOD(void, TRANSPORTSTREAM_UpdateManualTuneCalledByEPG, (BOOLEAN manual_tune_by_epg), ());
    MOCK_METHOD(STATUS, STORAGE_GetBroadcasterNetworkID, (USHORT *network_id), ());
    MOCK_METHOD(BOOLEAN, CLIENT_IsEITEnabledForThirdPartyServicesInBouquet, (), ());
    MOCK_METHOD(STATUS, BLOCKED_RefreshBlockedOnBroadcasterUpdate, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetDbRefreshInfoOnBraodcasterUpdate, (DB_REFRESH_INFO **db_refresh_info, USHORT *num_elements), ());
    MOCK_METHOD(STATUS, TRANSPORTSTREAM_GetTSInfoForIndex, (USHORT ts_index, ULONG front_end_type, TRANSPORT_STREAM* transport_stream), ());
    MOCK_METHOD(STATUS, TIMERUTIL_StopTimer, (ULONG timer_id), ());
    MOCK_METHOD(STATUS, ENGAPIStorageGetDCSSNITPID, (USHORT *nit_pid), ());
    MOCK_METHOD(STATUS, SDBM_API_EnableAllEITScheduleInfo, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, STORAGE_API_PutNoSignalDescData, (STORAGE_NOSIGNAL_DESC_DATA *no_signal_desc_data), ());

    MOCK_METHOD(BOOLEAN, SDBM_API_ProcessStartChannelNumber, (ULONG pseudo_ch, ULONG start_ch_num), ());
    MOCK_METHOD(SERVICE_DELIVERY_TYPE, SDBM_API_GetServiceDeliveryType, (UBYTE delivery_tag), ());
    MOCK_METHOD(STATUS, ENGAPITransportStreamGetFrontEndTypes, (ULONG* front_end_types, USHORT* num_of_front_end), ());
    MOCK_METHOD(void, SDBM_API_SetBATFlushInfo, (BOOLEAN enable_flush), ());
    MOCK_METHOD(STATUS, ONSIM_GetServiceWithChannelNumber, (USHORT channel_num, ONS_SERVICE_INFO* ons_info, BOOLEAN find_nearest_serv), ());
    MOCK_METHOD(USHORT, ONSIM_GetSlotIndexFromChannelNumber, (USHORT channel_num, BOOLEAN find_nearest_serv), ());
    MOCK_METHOD(STATUS, STORAGE_IsSuperLNBModeActive, (BOOLEAN* is_active), ());
    MOCK_METHOD(STATUS, TRANSPORTSTREAM_TuneToTransportStream, (USHORT tuner_id, TRANSPORT_STREAM* ts, BOOLEAN is_background), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetServiceName, (LOCATOR* locator, UBYTE* service_name, USHORT* name_len), ());
    MOCK_METHOD(STATUS, ONSIM_ReOrderOtherNetworkServicesAccordingToBAT, (), ());
    MOCK_METHOD(STATUS, VIDEOGUARD_CheckAndUpdateCSB, (), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesRefreshFavouriteServiceList, (LIST_REFRESH_MODE refresh_mode, BOOLEAN defragment), ());
    MOCK_METHOD(STATUS, ENGAPITransportStreamGetPrimaryFrontEndType, (ULONG* front_end_type), ());
    MOCK_METHOD(STATUS, NetworkSearch_GetLockedTSIndex, (ULONG db_handle, USHORT* ts_index), ());
    MOCK_METHOD(STATUS, APIGetTableVersion, (TABLE_TYPE tbl_type, TABLE_PARAMS *table_params, UBYTE *version_number, XCONNECTION xconn), ());
    MOCK_METHOD(UBYTE, SDBM_API_GetServiceStatusByIndex, (USHORT serv_index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetServiceRefList, (EPG_SERVICE_LIST_FILTER *epg_serv_filter, SERVICE_REF *srv_ref, ULONG *num_of_services, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_CreateLocatorList, (SDBM_CLIENT_HANDLE handle, DVB_SERVICE_LIST *srv_list, DVB_SERVICE_FILTER *srv_filter, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetDvbServiceInfoByLocator, (DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc, BOOLEAN *is_sdt_info_available, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetDvbServiceInfoByByActualChannelNumber, (DVB_SERVICE_INFO *serv_info, SERVICE_CHANNEL_NUM chan_num, BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetLocatorByDVBServiceId, (USHORT service_id, SDBM_DB_TYPE db_type, LOCATOR *service_locator), ());
    MOCK_METHOD(XSTATUS, ENGAPIStreamEnableStreams, (XBOOL enable, XUSHORT reason, XUSHORT type), ());
    MOCK_METHOD(STATUS, TIMERUTIL_StartTimer, (ULONG *timer_id, ULONG delay, TIMER_CALLBACK timer_callback, TAG user_data), ());
    MOCK_METHOD(STATUS, APIGetLinkageDescriptorEx, (LINKAGE_DESC_REQUEST_INFO *request_info, USHORT start_index, USHORT *num_linkage_desc_info, LINKAGE_DESC_INFO *linkage_services), ());
    MOCK_METHOD(STATUS, APIBouquetServiceRef, (SERVICE_TYPE service_type, USHORT bouquet_id, USHORT counter, SERVICE_REF *service_ref), ());
    MOCK_METHOD(STATUS, APINetworkServiceRef, (SERVICE_TYPE service_type, USHORT counter, SERVICE_REF *service_ref), ());
    MOCK_METHOD(STATUS, APIServiceRef, (SERVICE_TYPE service_type, USHORT counter, SERVICE_REF *service_ref), ());
    MOCK_METHOD(STATUS, DVBEIM_GetPFEvent, (SERVICE_REF *service_ref, USHORT *event_id, ULONG *event_end_time), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetDVBEitPFInfo, (LOCATOR *evt_loc, SCHEDULE_EVENT *evt_info), ());
    MOCK_METHOD(BOOLEAN, APPBASE_CompareDVBEventInfo, (void *evt_info1, void *evt_info2), ());
    MOCK_METHOD(void, DVBEIM_UpdateCurrentEventInfo, (LOCATOR *serv_loc), ());
    MOCK_METHOD(STATUS, SDBM_API_UpdateSITableProcess, (SDBM_CLIENT_HANDLE handle, ULONG table_id, BOOLEAN is_sync_required), ());
    MOCK_METHOD(void, PROFILE_InitialiseUserInfo, (BOOLEAN reset, ULONG cache_type_mask), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_CreateSortedServiceDatebase, (SORT_ACTION sort_action), ());
    MOCK_METHOD(STATUS, APIRegisterSIMonitoringTS, (SERVICE_REF *serv_ref, UBYTE num_of_ts, ULONG reserved), ());
    MOCK_METHOD(void, STORAGE_UpdateEntryPoint, (USHORT network_id), ());
    MOCK_METHOD(STATUS, BLOCKED_RefreshOnSDTUpdate, (USHORT transport_stream_id), ());
    MOCK_METHOD(void, SERVICEQUERY_ProcessNewSDT, (BOOLEAN flag), ());
    MOCK_METHOD(STATUS, LPS_API_SetConfigParams, (LPS_CONFIG_PARAMS lps_config_param, void *value), ());
    MOCK_METHOD(STATUS, SYSTEM_NotifyTimeUpdate, (USHORT time_type), ());
    MOCK_METHOD(TIME_STAMP, ConvertNdsTimeToTimeStamp, (const NDS_TIME *nds_time), ());
    MOCK_METHOD(STATUS, SDBM_API_FindNearestChannelNumber, (SDBM_CLIENT_HANDLE handle, SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *bat_chan_num, BOOLEAN *ch_found, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_PopulateServiceDeliveryDescriptorTag, (SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, CLIENT_GetTestNetworkId, (USHORT *test_nw_id), ());
    MOCK_METHOD(STATUS, CLIENT_GetBroadcasterNetworkIdList, (USHORT **nw_ids, UBYTE *no_of_nw_ids), ());
    MOCK_METHOD(STATUS, ENGAPIProfileRefreshServiceList, (LIST_REFRESH_MODE refresh_mode), ());
    MOCK_METHOD(void, APPBASE_ChangeEndianShort, (USHORT *value), ());
    MOCK_METHOD(void, APPBASE_ChangeEndianLong, (ULONG *value, UBYTE size), ());
    MOCK_METHOD(STATUS, ENGAPIStorageGetDCSSMigrationId, (UBYTE *migration_id_nvram), ());
    MOCK_METHOD(BOOLEAN, SDBM_API_ProcessEndChannelNumber, (ULONG pseudo_ch, ULONG end_ch_num), ());
    MOCK_METHOD(BOOLEAN, APPBASE_CompareDVBEventRef, (DVB_EVENT_REF *first_evt_ref, DVB_EVENT_REF *second_ev_ref), ());

    /* Additional mock methods moved from dvbsim_newMock.h */
    // DBS API external functions - unique to dvbsim_new.c
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_GetNITAuthorizationStatus, (DBS_UNAUTHORIZE_NIT_TABLE_STATUS *auth_status), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_SetSITableLoadStatus, (uint32_t table_id, bool load_status), ());

    // Additional external dependencies used by dvbsim_new.c
    // Database utility functions
    MOCK_METHOD(STATUS, DBUTIL_GetServiceLocatorFromType, (SERVICE_TYPE svc_type, LOCATOR *serv_locator), ());
    MOCK_METHOD(STATUS, DBUTIL_CreateServiceList, (DVB_SERVICE_FILTER *serv_list_filter, DVB_SERVICE_REF *serv_ref_list, USHORT *serv_ref_list_size), ());
    MOCK_METHOD(STATUS, DBUTIL_IsLCNPresent, (USHORT pseudo_ch, BOOLEAN *found), ());

    // Service query functions
    MOCK_METHOD(STATUS, SERVICEQUERY_GetAlternateServiceLocator, (SERVICE_QUERY_FILTER_TYPE filter_type, LOCATOR *alternate_serv_loc), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter, (EPG_SERVICE_LIST_FILTER *epg_filter, DVB_SERVICE_FILTER *dvb_filter), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetEPGServiceInfo, (FIND_TYPE type, LOCATOR *serv_loc, SERVICE_CHANNEL_NUM *channel_num, BOOLEAN find_nearest_serv, EPG_SERVICE_INFO *serv_info), ());

    // Data provider API functions
    MOCK_METHOD(SYSTEM_STATUS, DP_API_SetConfigParams, (DP_API_CONFIG_PARAMS config_params, void *value), ());
    MOCK_METHOD(uint32_t, DBS_API_GetServTypeMaskFromServType, (uint32_t service_type), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_EnableAllEITScheduleInfo, (), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_DisableAllEITScheduleInfo, (), ());

    // Engine API functions
    MOCK_METHOD(STATUS, APIGetSTBOperatingMode, (OPERATING_MODES *mode), ());
    MOCK_METHOD(STATUS, LEDFrontPanel_DisplayTimeOnBootup, (), ());
    MOCK_METHOD(STATUS, ENGAPISystemIsApplicationActive, (BOOLEAN *is_app_active), ());
    MOCK_METHOD(void, ENGAPIAppStateSetLastITVExitEvent, (ULONG event), ());
    MOCK_METHOD(STATUS, ApplicationExitInteractive, (), ());
    #ifdef ENABLE_FP_MONITORING
    MOCK_METHOD(STATUS, FPMONITOR_InitiateFPMonitor, (), ());
    MOCK_METHOD(STATUS, FPMONITOR_HandleEvent, (FP_MONITOR_EVENT event, FP_MONITOR_EVENT_PAYLOAD *payload), ());
    #endif /* ENABLE_FP_MONITORING */
    #ifdef EVOC_TARGET_ENABLED
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceType, (LOCATOR *serv_loc, SERVICE_TYPE *service_type), ());
    // DVBSIM utility functions
    MOCK_METHOD(STATUS, DVBSIM_CheckIfServRefIsInTable, (LOCATOR *service_loc, BOOLEAN *service_found, USHORT *service_index), ());
    #endif
};

#endif /* DVBSIM_MOCK_HEADER */
