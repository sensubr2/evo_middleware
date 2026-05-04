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
 * sdbmCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 21-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
    for sdbm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef SDBM_MOCK_HEADER
#define SDBM_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apievent.h"
#include "ucos.h"
#include "api_ffs.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "memcfg.h"
#include "locator.h"
/* SDBM API Includes */
#include "sdbm_util.h"
#include "sdbm.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class sdbmCommonMock
 * @brief Mock class for all public APIs in sdbm.h
 */
class sdbmCommonMock : public EvoModuleMock
{
public:
    virtual ~sdbmCommonMock(){}

    /* Mock APIs - Client Registration/De-Registration */
    MOCK_METHOD(STATUS, SDBM_API_RegisterClient, (SDBM_CLIENT_PARAMS *client_params, SDBM_CLIENT_HANDLE *handle), ());
    MOCK_METHOD(STATUS, SDBM_API_DeRegisterClient, (SDBM_CLIENT_HANDLE handle), ());

    /* Mock APIs - Service Count and Information Retrieval */
    MOCK_METHOD(STATUS, SDBM_API_GetNumOfServices, (SDBM_CLIENT_HANDLE handle, USHORT *num_of_services, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetDvbServiceInfoByLocator, (DVB_SERVICE_INFO *service_info, LOCATOR *serv_loc, BOOLEAN *is_sdt_info_available, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetDvbServiceInfoByIndex, (DVB_SERVICE_INFO *serv_info, USHORT db_index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetDVBServiceExtendedInfoByLocator, (SDBM_CLIENT_HANDLE handle, EXTENDED_DVB_SERVICE_INFO *serv_info, LOCATOR *serv_loc, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetDvbServiceInfoByByActualChannelNumber, (DVB_SERVICE_INFO *service_info, SERVICE_CHANNEL_NUM chan_num, BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetLocatorByIndex, (SDBM_CLIENT_HANDLE handle, LOCATOR *service_locator, USHORT db_index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetEPGServiceInfoByIndex, (SDBM_CLIENT_HANDLE handle, EPG_SERVICE_INFO *serv_info, USHORT db_index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetFirstBroadcasterNetworkService, (SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc, SERVICE_TYPE svc_type, SDBM_DB_TYPE db_type), ());

    /* Mock APIs - EIT Schedule Information Management */
    MOCK_METHOD(STATUS, SDBM_API_DisableAllEITScheduleInfo, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_EnableAllEITScheduleInfo, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_DisableEITScheduleInfo, (UBYTE delivery_tag, SDBM_DB_TYPE db_type), ());

    /* Mock APIs - Service Availability Checks */
    MOCK_METHOD(BOOLEAN, SDBM_API_IsServiceAvailable, (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetServiceAvailablityBySlot, (SDBM_CLIENT_HANDLE handle, USHORT slot, BOOLEAN *is_available, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_CheckIfPseudoChIsInDb, (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, BOOLEAN *ch_found, USHORT *db_index, BOOLEAN find_nearest_serv, SDBM_DB_TYPE db_type), ());

    /* Mock APIs - Filtered and Locator Lists */
    MOCK_METHOD(STATUS, SDBM_API_CreateFilteredList, (SDBM_CLIENT_HANDLE handle, SDBM_FILTERED_LIST *filtered_list, EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *sort_criteria, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_FindNearestChannelNumber, (SDBM_CLIENT_HANDLE handle, SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *bat_chan_num, BOOLEAN *ch_found, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetSlotIndexFromChannelNumber, (SDBM_CLIENT_HANDLE handle, USHORT pseudo_channel_num, BOOLEAN find_nearest_serv, USHORT *slot, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetPseudoChannelNumberAtSlotIndex, (SDBM_CLIENT_HANDLE handle, USHORT slot, USHORT *pseudo_chanel_num, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_CreateLocatorList, (SDBM_CLIENT_HANDLE handle, DVB_SERVICE_LIST *locator_list, DVB_SERVICE_FILTER *filter, SDBM_DB_TYPE db_type), ());

    /* Mock APIs - Database Management */
    MOCK_METHOD(STATUS, SDBM_API_ResetDb, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_IsServiceRefIsInDb, (SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc, BOOLEAN *ch_found, USHORT *srv_index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(UBYTE, SDBM_API_GetServiceStatusByIndex, (USHORT db_index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetServiceInfoExtn, (DVB_SERVICE_INFO_EXTN *service_info_extn, USHORT service_id, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_UpdateServiceEnabledData, (SDBM_DB_TYPE type), ());

    /* Mock APIs - SI Table Processing */
    MOCK_METHOD(STATUS, SDBM_API_UpdateSITableProcess, (SDBM_CLIENT_HANDLE handle, ULONG table_id, BOOLEAN is_sync_required), ());
    MOCK_METHOD(STATUS, SDBM_API_SetSITableLoadStatus, (ULONG table_id, BOOLEAN load_status), ());

    /* Mock APIs - User Info Management */
    MOCK_METHOD(STATUS, SDBM_API_ResetUserInfoInDb, (SDBM_CLIENT_HANDLE handle, USHORT reset_bit_mask, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_UpdateUserInfoInDb, (SDBM_CLIENT_HANDLE handle, USHORT user_mask, USHORT db_index, SDBM_DB_TYPE db_type), ());

    /* Mock APIs - Void Functions (Network Search, SI Processing, NIT Status) */
    MOCK_METHOD(void, SDBM_API_UpdateNetworkSearchStatus, (BOOLEAN is_search_started), ());
    MOCK_METHOD(void, SDBM_API_EnableNewTableProcessing, (BOOLEAN enable), ());
    MOCK_METHOD(void, SDBM_API_GetNITAuthorizationStatus, (UNAUTHORIZE_NIT_TABLE_STATUS* nit_status), ());

    /* Mock APIs - Region Data Block Management */
    MOCK_METHOD(STATUS, SDBM_API_UpdateRegionDataBlock, (UBYTE *region_data_block), ());
    MOCK_METHOD(STATUS, SDBM_API_GetRegionDataBuffer, (UBYTE *region_data_block), ());

    /* Mock APIs - Configuration and Processing */
    MOCK_METHOD(STATUS, SDBM_API_SetConfigParams, (SDBM_COMMIT_PARAMS sdbm_commit_params, void *value), ());
    MOCK_METHOD(BOOLEAN, SDBM_API_ProcessEITInfo, (UBYTE filter_eit_info, SERV_INFO *serv_info), ());
    MOCK_METHOD(BOOLEAN, SDBM_ProcessRadioGrouping, (SERVICE_TYPE service_type, BOOLEAN *is_first_radio_service), ());
    MOCK_METHOD(BOOLEAN, SDBM_API_ProcessStartChannelNumber, (ULONG pseudo_ch, ULONG start_ch_num), ());
    MOCK_METHOD(BOOLEAN, SDBM_API_ProcessEndChannelNumber, (ULONG pseudo_ch, ULONG end_ch_num), ());

    /* Mock APIs - Service Type and Delivery Type Conversion */
    MOCK_METHOD(SERVICE_DELIVERY_TYPE, SDBM_API_GetServiceDeliveryType, (UBYTE delivery_tag), ());
    MOCK_METHOD(ULONG, SDBM_API_ServTypeMaskFromServType, (SERVICE_TYPE service_type), ());

    /* Mock APIs - Service Filtering and Processing */
    MOCK_METHOD(BOOLEAN, SDBM_API_ProcessService, (SERVICE_REF *service_ref, SERVICE_TYPE service_type, SERVICE_CHANNEL_NUM pseudo_ch, EPG_SERVICE_LIST_FILTER *filter, BOOLEAN *is_first_radio_service, LIST_SORT_CRITERIA *criteria, USHORT *genre_order), ());

    /* Mock APIs - Favourite Service Management */
    MOCK_METHOD(STATUS, SDBM_API_GetFavServiceList, (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *list, USHORT user_id, EPG_SERVICE_LIST_TYPE filter, USHORT size), ());
    MOCK_METHOD(STATUS, SDBM_API_SetFavServiceList, (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *list, USHORT user_id, USHORT size), ());
    MOCK_METHOD(BOOLEAN, SDBM_API_IsFavService, (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, USHORT user_id), ());
    MOCK_METHOD(STATUS, SDBM_API_GetUserIdOfFavChannel, (SDBM_CLIENT_HANDLE handle, USHORT *user_id, USHORT pseudo_ch), ());
    MOCK_METHOD(STATUS, SDBM_API_GetNumOfFavServicesByUser, (SDBM_CLIENT_HANDLE handle, USHORT* num_fav_ch, USHORT user_id, EPG_SERVICE_LIST_TYPE filter_type), ());

    /* Mock APIs - Blocked Service Management */
    MOCK_METHOD(STATUS, SDBM_API_GetBlkdServiceList, (SDBM_CLIENT_HANDLE handle, LONG *list, EPG_SERVICE_LIST_TYPE filter, USHORT size), ());
    MOCK_METHOD(STATUS, SDBM_API_SetBlkdServiceList, (SDBM_CLIENT_HANDLE handle, LONG *list, USHORT size), ());

    /* Mock APIs - Database Refresh Operations */
    MOCK_METHOD(STATUS, SDBM_API_RefreshDbOnBatUpdate, (SDBM_CLIENT_HANDLE handle, UBYTE version_number, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_RefreshDbOnFtaUpdate, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_RefreshListOnFtaUpdate, (SDBM_CLIENT_HANDLE handle, void *list, BOOLEAN *is_refreshed, SDBM_DB_TYPE db_type), ());

    /* Mock APIs - Favourite List Operations */
    MOCK_METHOD(STATUS, SDBM_API_CopyFavList, (SDBM_CLIENT_HANDLE handle, USHORT from_user_id, USHORT to_user_id), ());
    MOCK_METHOD(STATUS, SDBM_API_ConvertBatToOnsService, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetBatFavouriteEntries, (USHORT *fav_list, USHORT *size, USHORT user_id), ());
    MOCK_METHOD(STATUS, SDBM_API_RemoveFavouriteUser, (SDBM_CLIENT_HANDLE handle, USHORT user_id), ());
    MOCK_METHOD(STATUS, SDBM_API_MapperRetainOldFavList, (SDBM_CLIENT_HANDLE handle), ());
    MOCK_METHOD(STATUS, SDBM_API_GetFavUserList, (SDBM_CLIENT_HANDLE handle, USHORT *user_list_cache, USHORT *list_size, SERVICE_CHANNEL_NUM srv_ch_num), ());

    /* Mock APIs - ONS Database Management */
    MOCK_METHOD(STATUS, SDBM_API_InitDB, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_RollbackDB, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetONSLastStorageTime, (SDBM_CLIENT_HANDLE handle, ULONG *time_in_sec), ());
    MOCK_METHOD(STATUS, SDBM_API_RegisterNITOthersInfo, (SDBM_CLIENT_HANDLE handle, BOOLEAN flush, DELIVERY_INFO_PARAM *del_info_param), ());
    MOCK_METHOD(STATUS, SDBM_API_AppendNewServiceInDB, (SDBM_CLIENT_HANDLE handle, void*ser_info, USHORT *new_svc_index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_UpdateServiceInDB, (SDBM_CLIENT_HANDLE handle, void*ser_info, USHORT slot_num, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetStatusOfPCNBelongsToONS, (SDBM_CLIENT_HANDLE handle, SERVICE_CHANNEL_NUM pcn, BOOLEAN *belongs_to_ons), ());
    MOCK_METHOD(STATUS, SDBM_API_UpdateTableVersionInONSDB, (SDBM_CLIENT_HANDLE handle, USHORT table_type, UBYTE version), ());
    MOCK_METHOD(STATUS, SDBM_API_GetONSListIndexOfSlot, (SDBM_CLIENT_HANDLE handle, USHORT slot_num, USHORT *ret_list_index), ());
    MOCK_METHOD(STATUS, SDBM_API_UpdateExistingServicesInONS, (SDBM_CLIENT_HANDLE handle, USHORT slot, ONS_SERVICE_INFO *ons_info), ());
    MOCK_METHOD(STATUS, SDBM_API_RemoveONSServiceListByMask, (SDBM_CLIENT_HANDLE handle, USHORT mask), ());

    /* Mock APIs - ONS Service Retrieval */
    MOCK_METHOD(STATUS, SDBM_API_GetOtherNetworkServiceStoredStatus, (SDBM_CLIENT_HANDLE client_handle, LOCATOR* locator, USHORT *slot, BOOLEAN *is_stored), ());
    MOCK_METHOD(STATUS, SDBM_API_GetONSDeliveryList, (SDBM_CLIENT_HANDLE handle, USHORT *max_num_ts, DELIVERY_DESC *delivery_desc, UBYTE delivery_tag), ());
    MOCK_METHOD(STATUS, SDBM_API_CopyHideNotFoundServicesInONS, (SDBM_CLIENT_HANDLE handle), ());
    MOCK_METHOD(STATUS, SDBM_API_GetServiceNameBySlot, (SDBM_CLIENT_HANDLE handle, USHORT slot_index, UBYTE *service_name, USHORT *size), ());
    MOCK_METHOD(STATUS, SDBM_API_GetONSInfoFromLocator, (SDBM_CLIENT_HANDLE handle, LOCATOR *loc, ONS_SERVICE_INFO *ons_svc_info), ());
    MOCK_METHOD(STATUS, SDBM_API_ProcessONSGenre, (SDBM_CLIENT_HANDLE handle, DVB_SERVICE_GENRE_INFO *service_genre_info, USHORT slot, BOOLEAN *is_matches), ());
    MOCK_METHOD(STATUS, SDBM_API_GetONSDeliveryTypeMatchingStatus, (SDBM_CLIENT_HANDLE handle, ULONG delivery_type_mask, USHORT slot_num, BOOLEAN *is_match), ());
    MOCK_METHOD(STATUS, SDBM_API_ONSDeliveryIteratorInit, (SDBM_CLIENT_HANDLE handle, DELIVERY_TYPE delivery_type), ());
    MOCK_METHOD(STATUS, SDBM_API_ONSDeliveryIteratorNext, (SDBM_CLIENT_HANDLE handle, USHORT* ts_id, USHORT* network_id, DELIVERY_DESC* desc), ());
    MOCK_METHOD(STATUS, SDBM_API_GetTransportStreamStoredStatus, (SDBM_CLIENT_HANDLE handle, DELIVERY_DESC *tuning_data, BOOLEAN * is_ts_stored, USHORT *found_ts_id), ());
    MOCK_METHOD(STATUS, SDBM_API_GetTotalDeliveryCountFromONS, (SDBM_CLIENT_HANDLE handle, ULONG count_mask, USHORT *tot_delivery_count), ());
    MOCK_METHOD(STATUS, SDBM_API_GetONSInfoAtSlot, (SDBM_CLIENT_HANDLE handle, USHORT slot, ONS_SERVICE_INFO *epg_svc_info), ());
    MOCK_METHOD(STATUS, SDBM_API_GetONSStoredDeliveryType, (UBYTE delivery_tag, DELIVERY_TYPE *del_type), ());

    /* Mock APIs - ONS PCN Map Table Management */
    MOCK_METHOD(STATUS, SDBM_API_ResetONSPCNMapTable, (SDBM_CLIENT_HANDLE handle), ());
    MOCK_METHOD(STATUS, SDBM_API_MarkAllSlotsInONSPCNMapTable, (SDBM_CLIENT_HANDLE handle), ());
    MOCK_METHOD(STATUS, SDBM_API_UpdateONSPCNMapTable, (SDBM_CLIENT_HANDLE handle), ());

    /* Mock APIs - ONS Service Management */
    MOCK_METHOD(STATUS, SDBM_API_GetONSServiceDeliveryType, (SDBM_CLIENT_HANDLE handle, USHORT slot_num, DELIVERY_TYPE *delivery_type), ());
    MOCK_METHOD(STATUS, SDBM_API_RemoveChannelAtIndex, (SDBM_CLIENT_HANDLE handle, USHORT index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_CheckONSMaxStoredLimitExceeds, (SDBM_CLIENT_HANDLE handle, DELIVERY_TYPE del_type, BOOLEAN *is_limit_exceeds), ());
    MOCK_METHOD(STATUS, SDBM_API_MoveService, (SDBM_CLIENT_HANDLE client_handle, USHORT cur_index, USHORT to_index, SDBM_DB_TYPE db_type, BOOLEAN is_moving_to_last_index), ());
    MOCK_METHOD(STATUS, SDBM_API_SwapServicesAt, (SDBM_CLIENT_HANDLE client_handle, USHORT svc1_slot, USHORT svc2_slot, SDBM_DB_TYPE db_type), ());

    /* Mock APIs - List Management */
    MOCK_METHOD(STATUS, SDBM_API_RetrieveList, (void *service_list, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_CommitList, (SDBM_CLIENT_HANDLE handle, void *service_list, SDBM_DB_TYPE db_type), ());

    /* Mock APIs - ONS Void Functions */
    MOCK_METHOD(void, SDBM_API_RunONSFlashMapper, (), ());

    /* Mock APIs - ONS Delivery Type Query */
    MOCK_METHOD(USHORT, SDBM_API_GetMaxStoredONSByDeliveryType, (ULONG del_type), ());

    /* Mock APIs - Service Reference and Configuration */
    MOCK_METHOD(STATUS, SDBM_API_GetServiceRefList, (EPG_SERVICE_LIST_FILTER *filter, SERVICE_REF *srv_ref, ULONG *num_of_services, SDBM_DB_TYPE type), ());
    MOCK_METHOD(void, SDBM_API_SetBATFlushInfo, (BOOLEAN flush_info), ());
    MOCK_METHOD(STATUS, SDBM_API_GetStartAndEndIndex, (USHORT *start_index, USHORT *end_index), ());
    MOCK_METHOD(STATUS, SDBM_API_GetEPGServiceInfoFromServiceLocator, (SDBM_CLIENT_HANDLE handle, LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, SDBM_API_GetSITableLoadStatus, (ULONG table_id, BOOLEAN *load_status), ());
    MOCK_METHOD(STATUS, SDBM_API_GetNumServices, (FRONTEND_TYPE front_end_type, USHORT *num_services), ());
    MOCK_METHOD(STATUS, SDBM_API_GetAssociatedDeliveryType, (SERVICE_REF *service_ref, UBYTE *delivery_type, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetLocatorByDVBServiceId, (USHORT service_id, SDBM_DB_TYPE db_type, LOCATOR *service_locator), ());

    #ifdef FEATURE_SKIPPED_SERVICE
    /* Mock APIs - Skipped Service (Conditional) */
    MOCK_METHOD(STATUS, SDBM_API_RefreshDbOnSkippedServiceUpdate, (SDBM_CLIENT_HANDLE handle, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(BOOLEAN, SDBM_API_IsSkippedService, (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, USHORT user_id), ());
    #endif /* FEATURE_SKIPPED_SERVICE */

    #ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
    /* Mock APIs - Skip Channel by Card Bit (Conditional) */
    MOCK_METHOD(STATUS, SDBM_API_UpdateSkipChannelRegionBlock, (UBYTE *region_data_block, BOOLEAN is_check_for_updation_required), ());
    #endif /* FEATURE_SKIP_CHANNEL_BY_CARDBIT */

    #ifdef FEATURE_CHANNEL_SUBSCRIPTION
    /* Mock APIs - Channel Subscription (Conditional) */
    MOCK_METHOD(STATUS, SDBM_API_RegisterServiceCAStatusCallback, (SDBM_ServiceCAStatusCLBKFUNC clbk), ());
    #endif /* FEATURE_CHANNEL_SUBSCRIPTION */

    #ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
    /* Mock APIs - Skip Channel by Subscription Status (Conditional) */
    MOCK_METHOD(STATUS, SDBM_API_UpdateSkipChannelsBySubscriptionStatus, (SDBM_SKIP_CH_UPDATE_REASON reason), ());
    MOCK_METHOD(STATUS, SDBM_API_RegisterOWRRCValidationcallback, (SDBM_ServiceAsRCValidationCLBKFUNC clbk), ());
    #endif /* FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS */

    /* Mock APIs - PopulateServiceDeliveryDescriptorTag */
    MOCK_METHOD(STATUS, SDBM_API_PopulateServiceDeliveryDescriptorTag, (SDBM_DB_TYPE db_type), ());

    /* Mock APIs - Service CA Type Processing */
    MOCK_METHOD(BOOLEAN, SDBM_API_ProcessServiceCAType, (ULONG ca_type_mask, UBYTE free_ca_mode), ());
};

#endif /* SDBM_MOCK_HEADER */
