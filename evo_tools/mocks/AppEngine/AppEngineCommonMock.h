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
 * AppEngineCommonMock.h
 * ============================
 *
 * @Author -GitHub CoPilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock Class header file GTest L2 Test cases
    for AppEngine API's. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef APPENGINE_MOCK_HEADER
#define APPENGINE_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* System common headers */
#include <time.h>
#ifdef FEATURE_CHANNEL_LOGO
#include <nds/xstd.h>
#endif /*FEATURE_CHANNEL_LOGO*/

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "api_eve.h"
#include "apidld.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apicontext.h"
#include "appmgr.h"
#include "api_event_property.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

#ifdef FEATURE_CHANNEL_LOGO
/* CMCF Inc */
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"

/* MDM Specific includes. */
#include "apimdm.h"
#endif /*FEATURE_CHANNEL_LOGO*/

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "mosaic.h"
#include "azlisting.h"
#include "transportstream.h"
#include "storage.h"
#include "blocked.h"
#include "onsim.h"
#include "favourites.h"
#include "autofav.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "system.h"
#include "eitschscanstore.h"
#ifdef FEATURE_CHANNEL_LOGO
#include "imagecaching.h"
#endif /*FEATURE_CHANNEL_LOGO*/

/* VMEngine specific headers */
#include "natdata.h"
#include "vm_defs.h"
#include "nat.h"
#include "jni.h"
#include "natlocator.h"
#include "natutil.h"
#include "natsi.h"
#include "natservicequery.h"
#include "natdvbstringutil.h"
#include "nds_comm.h"
#include "api_eve.h"
#include "azlisting.h"
#include "extevtsearch.h"
#include "corestubs.h"
#include "cablescan.h"
#include "com_nds.h"
#include "applog.h"
#include "stream.h"
#include "caservicemapping.h"
#ifdef FEATURE_CHANNEL_SEGMENTATION
#include "channelsegmentation.h"
#endif /*FEATURE_CHANNEL_SEGMENTATION*/
#include "onsim.h"
#include "service_common.h"
#include "networksearch.h"
#include "profile.h"
#include "servicequery.h"
#include "dataretriever.h"
#include "evojvm_dbus_init.h"
#include "favourites.h"

#define NATVFN_COUNT 1553
#define NATEXPORT
#define NATCALL

/* Add NATEXPORT call for function which we write unit test cases  */
NATEXPORT jint NATCALL Java_com_nds_core_epg_si_SIManagerImpl_natGetSITableLoadStatus(NatEnv * , jclass, jint);

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class appEngineCommonMock :public EvoModuleMock
{
public:
    virtual ~appEngineCommonMock(){}

    /* Mocks for AppEngine dvbeim.h file*/
    MOCK_METHOD(typedef, void, (*MetadataEventPropertyClbkHandler)(  UBYTE req_status,  ULONG req_handle,  void* payload), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventListCache, (LOCATOR *serv_loc,  DVB_EVENT_FILTER *evt_filter,  DVB_EVENT_LIST *evt_list), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimDestroyEventListCache, (LOCATOR *serv_loc,  DVB_EVENT_FILTER *evt_filter), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventInfo, (LOCATOR *evt_loc,  SCHEDULE_EVENT *sch_event_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventContent, (UBYTE *si_data,  UBYTE *content), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventSIFlags, (UBYTE *si_data,  UBYTE *si_flag_mask), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventName, (LOCATOR *evt_loc,  UBYTE *evt_name, out_ USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetContentID, (LOCATOR *evt_loc, UBYTE *contentID, out_ USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetInstanceID, (LOCATOR *evt_loc, UBYTE *instanceID, out_ USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventDescription, (LOCATOR *evt_loc,  UBYTE *evt_desc,    out_ USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEPGInfoBits, (LOCATOR *evt_loc,  UBYTE num_bytes,  UBYTE* epg_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventRecordReplayInfo, (LOCATOR *evt_loc,  UBYTE *rec_rep_info,  UBYTE num_bytes), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetCurrentEventInfo, (out_ LOCATOR* locator), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimIsSeriesEvent, (LOCATOR *evt_loc,  BOOLEAN *is_series), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetDVBEitPFInfo, (LOCATOR *evt_loc, out_ SCHEDULE_EVENT *evt_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetDVBEitPFProgramEventInfo, (SERVICE_REF *srv_ref,  UBYTE present_following,  PROGRAM_EVENT_INFO *program_event_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetLinkedEventLocator, (LOCATOR *evt_loc,  LOCATOR *linked_locator), ());
    MOCK_METHOD(STATUS, DVBEIM_GetOPPVContentIdentifier, (LOCATOR *evt_loc,  UBYTE* oppv_identifier), ());
    MOCK_METHOD(STATUS, DVBEIM_GetExtendedEventInfo, (LOCATOR *evt_loc,  EXTENDED_EVENT_INFO *sch_event_extended_info), ());
    MOCK_METHOD(BOOLEAN, DVBEIM_IsPrimaryComponent, (LOCATOR *loc,  ULONG stream_types), ());
    MOCK_METHOD(void, DVBEIM_UpdateCurrentEventInfo, (LOCATOR *serv_loc), ());
    MOCK_METHOD(STATUS, DVBEIM_GetCRIDInfoFromEvent, (LOCATOR *evt_loc,  CRID_INFO *crid_info), ());
    MOCK_METHOD(void, DVBEIM_ResetEventLocatorInfo, (void), ());
    MOCK_METHOD(void, DVBEIM_InitGlobals, (void), ());
    MOCK_METHOD(STATUS, DVBEIM_GetPFEvent, (SERVICE_REF *srv_ref,  USHORT *event_id,  ULONG *event_end_time), ());
    MOCK_METHOD(void, ENGAPIDvbEimDVBEventFinalizer, (ULONG evt_handle), ());
    MOCK_METHOD(void, ENGAPIDvbEimUpdateDVBEventHandleCount, (ULONG evt_handle), ());
    MOCK_METHOD(XSTATUS, ENGAPIDvbEimIsEvtIdEqual, (EVT_ID_TYPE dvb_evt_id_1,  EVT_ID_TYPE dvb_evt_id_2,  BOOLEAN *is_equal), ());
    MOCK_METHOD(void, ENGAPIDvbEimRegisterMetaDataResponseListener, (MetadataEventPropertyClbkHandler request_handler), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimCancelMetaDataRequest, (ULONG request_handle), ());
    MOCK_METHOD(STATUS, ENAPIDvbEimSendMetaDataRequest, (EVENT_METADATA_REQUEST_INFO *metadata_event_request,  ULONG *req_handle), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventProperties, (LOCATOR *loc, out_ EVENT_PROPERTY *event_property, out_ UBYTE *num_properties), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetRecordReplayInfo, (LOCATOR *evt_locator,  UBYTE *epg_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetCurrentEventLocator, (LOCATOR *srv_loc,  LOCATOR *event_loc), ());
    MOCK_METHOD(STATUS, DVBEIM_GetSIParentalRating, (LOCATOR *loc,  UBYTE *si_parental_rating), ());
    MOCK_METHOD(STATUS, DVBEIM_GetCurrentEventLocator, (LOCATOR *srv_loc,  LOCATOR *event_loc), ());
    MOCK_METHOD(BOOLEAN, DVBEIM_IsValidGRIDQueryRequest, (ULONG request_tag), ());
    MOCK_METHOD(STATUS, DVBEIM_GetSeriesInfo, (LOCATOR *evt_loc, BOOLEAN *is_series,  USHORT *series_id), ());
    MOCK_METHOD(STATUS, DVBEIM_GetSchGridEventInfo, (LOCATOR *evt_loc,  GENRE_SCH_GRID_EVENT *evt_grid_item), ());
#ifdef FEATURE_EVENT_REPEAT_INFO
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetDVBEventRepeatInfo, (LOCATOR *evt_loc,  DVB_EVENT_REPEAT_INFO_LIST *event_repeat_info_list), ());
#endif
#ifdef FEATURE_EXT_EVENT_INFO
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetExtendedEventDescription, (LOCATOR *evt_loc,  UBYTE **ext_event_desc, out_ USHORT *size, ULONG evt_start_time), ());
#endif
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetGridQueryDataThroughGridResponse, (ULONG grid_resp,  GRID_QUERY **grid_query_data), ());
    MOCK_METHOD(BOOLEAN, DVBEIM_IsPFToScheduleMergeRequired, (ULONG grid_resp), ());
	MOCK_METHOD(STATUS, BLOCKED_GetFilteredBlockServiceList, (EPG_SERVICE_LIST_FILTER *srv_filter,  UBYTE filter_count,  FILTERED_BLOCKED_LIST **block_serv_list), ());
    MOCK_METHOD(STATUS, BLOCKED_GetChannelNumberFromServiceIndex, (USHORT service_index ,  SERVICE_CHANNEL_NUM *channel_num,  FILTERED_BLOCKED_LIST *block_serv_list), ());
    MOCK_METHOD(STATUS, BLOCKED_AddServiceAtIndex, (LOCATOR *loc,  USHORT service_index,  FILTERED_BLOCKED_LIST *block_serv_list,  SERVICE_CHANNEL_NUM channel_number), ());
    MOCK_METHOD(STATUS, BLOCKED_SetServiceAtIndex, (LOCATOR *loc,  USHORT service_index,   FILTERED_BLOCKED_LIST *block_serv_list,  SERVICE_CHANNEL_NUM channel_number,   EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, BLOCKED_RemoveServiceAtIndex, (EPG_SERVICE_INFO *serv_info,  USHORT service_index,  FILTERED_BLOCKED_LIST *block_serv_list), ());
    MOCK_METHOD(STATUS, BLOCKED_RemoveServices, (FILTERED_BLOCKED_LIST *block_serv_list,  UBYTE remove_type,  USHORT *num_removed_services), ());
    MOCK_METHOD(STATUS, BLOCKED_MoveService, (FILTERED_BLOCKED_LIST *block_serv_list,  USHORT from_index,  USHORT to_index), ());
    MOCK_METHOD(STATUS, BLOCKED_SwapService, (FILTERED_BLOCKED_LIST *block_serv_list,  USHORT index1,  USHORT index2), ());
    MOCK_METHOD(SHORT, BLOCKED_GetFirstFreeSlot, (FILTERED_BLOCKED_LIST *block_serv_list), ());
    MOCK_METHOD(STATUS, BLOCKED_Rollback, (void), ());
    MOCK_METHOD(STATUS, BLOCKED_Commit, (void), ());
    MOCK_METHOD(STATUS, BLOCKED_Init, (void), ());
    MOCK_METHOD(BOOLEAN, ENGAPIBlockedIsServiceBlockedByServiceCategory, (LOCATOR *locator), ());
	MOCK_METHOD(STATUS, ENGAPIFavouritesAddServiceToFavourite, (LOCATOR *loc,   ULONG fav_user_id_mask), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetUserIDFromFavouriteUserIDMask, (ULONG fav_user_id_mask,  UBYTE *user_id), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetFilteredFavouriteServiceList, (EPG_SERVICE_LIST_FILTER *srv_filter,  UBYTE filter_count, FILTERED_FAVOURITE_LIST **fav_serv_list), ());
    MOCK_METHOD(STATUS, FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex, (USHORT service_index ,  SERVICE_CHANNEL_NUM *channel_num,  UBYTE *user_id), ());
    MOCK_METHOD(STATUS, FAVOURITES_AddServiceAtIndex, (LOCATOR *loc,  USHORT service_index,  FILTERED_FAVOURITE_LIST *fav_serv_list,  SERVICE_CHANNEL_NUM channel_number), ());
    MOCK_METHOD(STATUS, FAVOURITES_SetServiceAtIndex, (LOCATOR *loc,  USHORT service_index,  FILTERED_FAVOURITE_LIST *fav_serv_list,  SERVICE_CHANNEL_NUM channel_number,  EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, FAVOURITES_RemoveServiceAtIndex, (EPG_SERVICE_INFO *serv_info,  USHORT service_index,  FILTERED_FAVOURITE_LIST *fav_serv_list), ());
    MOCK_METHOD(STATUS, FAVOURITES_RemoveServices, (FILTERED_FAVOURITE_LIST *fav_serv_list,  UBYTE remove_type,  USHORT *num_removed_services), ());
    MOCK_METHOD(STATUS, FAVOURITES_MoveService, (FILTERED_FAVOURITE_LIST *fav_serv_list,  USHORT from_index,  USHORT to_index), ());
    MOCK_METHOD(STATUS, FAVOURITES_DeFragmentServiceList, (FILTERED_FAVOURITE_LIST *fav_serv_list), ());
    MOCK_METHOD(STATUS, FAVOURITES_SwapService, (FILTERED_FAVOURITE_LIST *fav_serv_list,  USHORT index1,  USHORT index2), ());
    MOCK_METHOD(SHORT, FAVOURITES_GetFirstFreeSlot, (FILTERED_FAVOURITE_LIST *fav_serv_list), ());
    MOCK_METHOD(STATUS, FAVOURITES_Rollback, (void), ());
    MOCK_METHOD(STATUS, FAVOURITES_Commit, (void), ());
    MOCK_METHOD(STATUS, FAVOURITES_Init, (void), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetActualChannelNumber, (SERVICE_CHANNEL_NUM chan_num,  SERVICE_CHANNEL_NUM *actual_chan_num,  BOOLEAN find_nearest_serv,  BOOLEAN *ch_found), ());
    MOCK_METHOD(STATUS, FAVOURITES_FindNearestChannelNumber, (SERVICE_CHANNEL_NUM chan_num,  SERVICE_CHANNEL_NUM *fav_chan_num,  BOOLEAN *ch_found), ());
    MOCK_METHOD(BOOLEAN, FAVOURITES_IsChannelNumberBelongsToFavourite, (SERVICE_CHANNEL_NUM chan_num), ());
    MOCK_METHOD(BOOLEAN, FAVOURITES_IsFavLCN, (SERVICE_CHANNEL_NUM chan_num,  UBYTE user_id,  USHORT *slot_index), ());
    MOCK_METHOD(USHORT, FAVOURITES_GetUserIDMaskFromUserID, (UBYTE user_id), ());
#endif
    MOCK_METHOD(STATUS, ENGAPIBlockedSetBlockedServiceList, (LONG *channelNum,  USHORT size), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedGetBlockedListSize, (LONG* size), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedGetMaxBlockedListSize, (LONG* size), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedRemoveAllChannels, (void), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedRemoveChannelAtIndex, (USHORT blocked_index), ());
    MOCK_METHOD(BOOLEAN, ENGAPIBlockedIsBlocked, (USHORT pseudo_channel), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedOverrideBlocking, (BLOCKED_EVENT event), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedRefreshBlockedServiceList, (UBYTE refresh_mode), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedGetBlockedServiceCategoryList, (DVB_SERVICE_GENRE_INFO *svc_genre_info,  USHORT size), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedSetBlockedServiceCategoryList, (DVB_SERVICE_GENRE_INFO *svc_genre_info,  USHORT size), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedGetMaxServiceCategoryListSize, (LONG* size), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedGetBlockedServiceCategoryListSize, (LONG* size), ());
    MOCK_METHOD(STATUS, BLOCKED_Handler, (BLOCKED_EVENT event,  PL_BLOCKED_EVENT* payload), ());
    MOCK_METHOD(void, BLOCKED_ResetBlockedToDefault, (void), ());
    MOCK_METHOD(STATUS, BLOCKED_CheckAndUpdateList, (void), ());
    MOCK_METHOD(STATUS, BLOCKED_RefreshBlockedOnBroadcasterUpdate, (void), ());
    MOCK_METHOD(STATUS, BLOCKED_RefreshOnSDTUpdate, (USHORT sdt_ts_id), ());
    MOCK_METHOD(STATUS, BLOCKED_RefreshOnFTAUpdate, (void), ());
    MOCK_METHOD(STATUS, ENGAPIBlockedHandleCurrentChannel, (USHORT lcn), ());
#ifdef FEATURE_TIME_BASED_BLOCK
    MOCK_METHOD(STATUS, BLOCKED_ProcessTimeBasedBlock, (void), ());
#endif
    /* Mocks for AppEngine favourites.h file*/
    MOCK_METHOD(USHORT, ENGAPIFavouritesUserMaxNumOfFavServices, (void), ());
    MOCK_METHOD(USHORT, ENGAPIFavouritesMaxNumOfFavServices, (void), ());
    MOCK_METHOD(USHORT, ENGAPIFavouritesGetListSize, (USHORT userID,  USHORT filter), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesCopyServiceList, (USHORT indexFrom,  USHORT indexTo), ());
    MOCK_METHOD(USHORT, ENGAPIFavouritesMaxNumOfUsers, (void), ());
    MOCK_METHOD(BOOLEAN, ENGAPIFavouritesIsFavourite, (USHORT pseudoChannel,  USHORT favUserID), ());
    MOCK_METHOD(USHORT, ENGAPIFavouritesGetUserIdOfFavCh, (USHORT pseudoChannel), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesSetFavouriteServiceList, (USHORT userID,  FAV_SERVICE *fav_service_array,  USHORT length), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesGetFavouriteServiceList, (USHORT userID,  FAV_SERVICE *fav_service_array,  USHORT filter), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesRefreshFavouriteServiceList, (LIST_REFRESH_MODE refresh_mode, BOOLEAN defragment), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesGetUserListCache, (SERVICE_CHANNEL_NUM serviceChannelNum ,  USHORT *user_list,  USHORT *user_list_size), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetNumOfFavCh, (USHORT userID,  USHORT filterType, USHORT* num_fav_ch), ());
    MOCK_METHOD(void, FAVOURITES_InitGlobals, (void), ());
    MOCK_METHOD(void, FAVOURITES_ResetFavouritesToDefault, (void), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesGetServiceListCache, (USHORT userID,  DVB_SERVICE_LIST *srv_list, USHORT list_size), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetServiceRefList, (USHORT userID,  SERVICE_REF *srv_ref_list,  ULONG *num_of_services), ());
	MOCK_METHOD(STATUS, ENGAPIOnSimGetServiceAtIndex, (USHORT index_stored, USHORT list_type, DVB_SERVICE_FILTER *svc_filter, USHORT user_list_type, LOCATOR *locator), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimCreateServiceListCache, (USHORT list_type, DVB_SERVICE_FILTER *srv_filter, USHORT user_list_type, ULONG *list_size), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimDestroyServiceListCache, (USHORT list_type, DVB_SERVICE_FILTER *srv_filter, USHORT user_list_type), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetServiceType, (LOCATOR *serv_loc, SERVICE_TYPE *service_type), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetServiceInfo, (LOCATOR *serv_loc, DVB_SERVICE_INFO *service_info), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetServiceName, (LOCATOR *serv_loc, UBYTE *serv_name, USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetClientNetworkInfo, (USHORT netowrk_id, CLIENT_NETWORK_INFO *data), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetClientNetworkConfigByIndex, (USHORT onsim_index, NETWORK_CONFIG *net_config), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetClientNetworkConfigByCountry, (COUNTRY_CODE country, USHORT onsim_index, NETWORK_CONFIG *net_config), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimChangeNetworkDomain, (PRESENT_NETWORK_DOMAIN domain_type), ());
    MOCK_METHOD(STATUS, ENGAPIONSIMUpdateNITRegisterFromNetworkId, (USHORT network_id), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimCommitOtherNetworkServiceListAll, (DVB_SERVICE_FILTER *dvb_service_filter, OTHER_NETWORK_SERVICES_LIST_TYPE list_type, OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type, USHORT list_size), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimSetOtherNetworkServiceAtIndex, (LOCATOR* loc, USHORT svc_index, OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type, DVB_SERVICE_FILTER* svc_filter), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimCommitOtherNetworkServiceList, (), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimRemoveServiceAtIndex, (USHORT svc_index, OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type, DVB_SERVICE_FILTER* svc_filter), ());
    MOCK_METHOD(BOOLEAN, ENGAPIOnSimIsOtherNetworkServiceStored, (LOCATOR* locator, SERVICE_TYPE service_type, USHORT* slot), ());
    MOCK_METHOD(BOOLEAN, ENGAPIOnSimFindServiceInList, (LOCATOR* locator, OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type, DVB_SERVICE_FILTER* svc_filter, USHORT* list_index), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimRemoveAllServices, (OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type, DVB_SERVICE_FILTER* svc_filter), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimResetOtherNetworkServices, (), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimMoveServiceAtIndex, (USHORT svc_index, USHORT to_index, OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type, DVB_SERVICE_FILTER* svc_filter), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimSwapServicesAt, (USHORT index1, USHORT index2, OTHER_NETWORK_SERVICE_USER_LIST_TYPE user_list_type, DVB_SERVICE_FILTER* svc_filter), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimEnableAllEITSchedule, (), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimDisableAllEITSchedule, (), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimRollback, (), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetExtendedServiceInfo, (LOCATOR *serv_loc, EXTENDED_DVB_SERVICE_INFO *ext_service_info), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetLastServiceScanTime, (ULONG *scan_time), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimRegisterOtherNetworkNIT, (DELIVERY_INFO_PARAM *del_info_param), ());
	MOCK_METHOD(void, ONSIM_InitGlobals, (), ());
    MOCK_METHOD(STATUS, ONSIM_SearchInit, (NETWORK_SEARCH_PARAM *network_search_param, NETWORK_INFO *network_info, BOOLEAN flush, UBYTE tag_to_scan), ());
    MOCK_METHOD(STATUS, ONSIM_HandleNewSearchTSFound, (PL_SEARCH_MODE_TS_FOUND *new_ts_info, NETWORK_SEARCH_PARAM *search_param), ());
    MOCK_METHOD(STATUS, ONSIM_HandleNewChannelFound, (CHANNEL_INFO_EX *payload, NETWORK_SEARCH_PARAM *search_param, SCAN_RESULT *result), ());
    MOCK_METHOD(void, ONSIM_DoNITPostProcessing, (), ());
    MOCK_METHOD(USHORT, ONSIM_GetSlotIndexFromChannelNumber, (USHORT pseudo_channel_num, BOOLEAN find_nearest_serv), ());
    MOCK_METHOD(USHORT, ONSIM_GetPseudoChannelNumberAtSlotIndex, (USHORT slot_num), ());
    MOCK_METHOD(USHORT, ONSIM_GetListIndexOfSlot, (USHORT slot_num), ());
    MOCK_METHOD(STATUS, ONSIM_HandleNewSearchTSFoundEx, (PL_SEARCH_MODE_TS_FOUND_EX *new_ts_info, NETWORK_SEARCH_PARAM *search_param), ());
    MOCK_METHOD(STATUS, ONSIM_GetEPGServiceInfoAtIndex, (USHORT serv_index, EPG_SERVICE_INFO *serv_info, ULONG list_cat), ());
    MOCK_METHOD(BOOLEAN, ONSIM_IsHiddenChannel, (SERVICE_CHANNEL_NUM pseudo_ch_number), ());
    MOCK_METHOD(STATUS, ONSIM_CheckIfServiceLocatorIsInTable, (LOCATOR* locator, BOOLEAN *serv_found, USHORT *serv_index), ());
    MOCK_METHOD(BOOLEAN, ONSIM_IsServiceAvailable, (USHORT slot), ());
    MOCK_METHOD(STATUS, ONSIM_UpdateOtherNetworkServiceChannelNumberWithBouquetChannel, (LOCATOR *loc, SERVICE_CHANNEL_NUM pseudo_channel_number), ());
    MOCK_METHOD(void, ONSIM_ReOrderScannedServicesAccordingToNIT, (), ());
    MOCK_METHOD(STATUS, ONSIM_ReOrderOtherNetworkServicesAccordingToBAT, (), ());
    MOCK_METHOD(STATUS, ONSIM_GetFirstBroadcasterNetworkService, (LOCATOR *serv_loc, SERVICE_TYPE svc_type), ());
    MOCK_METHOD(BOOLEAN, ONSIM_IsPCNBelongsToOtherNetworkServices, (SERVICE_CHANNEL_NUM pcn), ());
    MOCK_METHOD(STATUS, ONSIM_Init, (), ());
    MOCK_METHOD(BOOLEAN, ONSIM_IsOtherNetworkServicesSupported, (), ());
    MOCK_METHOD(STATUS, ONSIM_GetOtherNetworkServiceLastStorageTime, (ULONG *time_in_sec), ());
    MOCK_METHOD(STATUS, ONSIM_HandleSearchStop, (NETWORK_SEARCH_PARAM *search_param, BOOLEAN is_user_stopped), ());
    MOCK_METHOD(SCAN_INFO*, ONSIM_GetScannedServiceContainer, (), ());
    MOCK_METHOD(STATUS, ONSIM_NewBatReceived, (), ());
    MOCK_METHOD(STATUS, ONSIM_GetDeliveryList, (UBYTE delivery_tag, USHORT *max_num, DELIVERY_DESC *delivery_desc), ());
    MOCK_METHOD(STATUS, ONSIM_PostManualTuneHandler, (ULONG event, void *payload), ());
    MOCK_METHOD(BOOLEAN, ONSIM_IsHomeSatelliteNetwork, (USHORT network_id), ());
    MOCK_METHOD(STATUS, ONSIM_GetServiceInfo, (LOCATOR *loc, ONS_SERVICE_INFO *ons_info), ());
    MOCK_METHOD(STATUS, ONSIM_GetStoredServiceNameBySlot, (USHORT slot_index, UBYTE *service_name, USHORT *size), ());
    MOCK_METHOD(STATUS, ONSIM_GetServiceWithChannelNumber, (USHORT channel_num, ONS_SERVICE_INFO *ons_info, BOOLEAN find_nearest_serv), ());
    MOCK_METHOD(USHORT, ONSIM_GetNumberOfStoredServices, (), ());
    MOCK_METHOD(BOOLEAN, ONSIM_IsOtherNetworkServiceStored, (LOCATOR* locator, USHORT *slot), ());
	// Mock APIs for profile.h public functions
    MOCK_METHOD(void, ENGAPIProfileRegisterViewingTimeStatusHandler, (ViewingTimeStatusClBk clbkFunc), ());
    MOCK_METHOD(STATUS, ENGAPIProfileGetViewingTimeStatus, (USHORT *viewing_status), ());
    MOCK_METHOD(STATUS, ENGAPIProfileRefreshServiceList, (LIST_REFRESH_MODE refresh_mode), ());
    MOCK_METHOD(STATUS, ENGAPIProfileUpdateAvatarImage, (USHORT user_id, UBYTE *avatar_url), ());
    MOCK_METHOD(STATUS, PROFILE_UpdateSettings, (), ());
    MOCK_METHOD(void, PROFILE_HandleTimeAvailable, (), ());
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    MOCK_METHOD(BOOLEAN, PROFILE_IsProfileModeActive, (), ());
    MOCK_METHOD(STATUS, PROFILE_GetServiceListForActiveProfile, (DVB_SERVICE_LIST *srv_list), ());
    MOCK_METHOD(BOOLEAN, PROFILE_FindServiceInActiveProfile, (LOCATOR *serv_locator), ());
    MOCK_METHOD(STATUS, PROFILE_GetFilteredProfileServiceList, (EPG_SERVICE_LIST_FILTER *srv_filter, UBYTE filter_count, FILTERED_PROFILE_SERVICE_LIST **profile_serv_list), ());
    MOCK_METHOD(STATUS, PROFILE_GetChannelNumberFromServiceIndex, (USHORT service_index, SERVICE_CHANNEL_NUM *channel_num, FILTERED_PROFILE_SERVICE_LIST *profile_serv_list), ());
    MOCK_METHOD(STATUS, PROFILE_AddServiceAtIndex, (LOCATOR *loc, USHORT service_index, FILTERED_PROFILE_SERVICE_LIST *profile_serv_list, SERVICE_CHANNEL_NUM channel_number), ());
    MOCK_METHOD(STATUS, PROFILE_RemoveServiceAtIndex, (EPG_SERVICE_INFO *serv_info, USHORT service_index, FILTERED_PROFILE_SERVICE_LIST *profile_serv_list), ());
    MOCK_METHOD(STATUS, PROFILE_RemoveAllService, (FILTERED_PROFILE_SERVICE_LIST *profile_serv_list), ());
    MOCK_METHOD(STATUS, PROFILE_MoveService, (FILTERED_PROFILE_SERVICE_LIST *profile_serv_list, USHORT from_index, USHORT to_index), ());
    MOCK_METHOD(STATUS, PROFILE_SwapService, (FILTERED_PROFILE_SERVICE_LIST *profile_serv_list, USHORT index1, USHORT index2), ());
    MOCK_METHOD(STATUS, PROFILE_Rollback, (), ());
    MOCK_METHOD(STATUS, PROFILE_Commit, (), ());
    MOCK_METHOD(STATUS, PROFILE_Init, (), ());
    MOCK_METHOD(void, PROFILE_ResetProfileServiceListToDefault, (), ());
    MOCK_METHOD(STATUS, PROFILE_RefreshProfileServiceListOnFTAUpdate, (NVRAM_PROFILE_SERVICE_LIST* profile_serv_list, BOOLEAN *is_refreshed), ());
    MOCK_METHOD(STATUS, PROFILE_RebuildONSProfileServiceListForNVRAM, (NVRAM_PROFILE_SERVICE_LIST *profile_serv_list, BOOLEAN *is_rebuilt), ());
    MOCK_METHOD(STATUS, PROFILE_PutAllServiceLists, (NVRAM_PROFILE_SERVICE_LIST *profile_serv_list), ());
    MOCK_METHOD(BOOLEAN, PROFILE_IsProfileServiceListEnabled, (), ());
    MOCK_METHOD(void, PROFILE_InitialiseUserInfo, (BOOLEAN flush, ULONG source_mask), ());
    MOCK_METHOD(STATUS, PROFILE_CheckIfPseudoChIsInProfileServiceList, (SERVICE_CHANNEL_NUM pseudo_ch, UBYTE fav_user_id, BOOLEAN *found), ());
    MOCK_METHOD(BOOLEAN, PROFILE_IsProfileServiceListSupported, (UBYTE fav_user_id), ());
#endif
    MOCK_METHOD(STATUS, PROFILE_HandleStatusChange, (ULONG event, void* payload), ());
    MOCK_METHOD(STATUS, PROFILE_EventHandler, (ULONG event, void *payload), ());
    MOCK_METHOD(STATUS, PROFILE_DeleteAvatarImage, (UBYTE *avatar_filename), ());
	// Mock APIs for servicequery.h public functions
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetEPGServiceList, (EPG_SERVICE_LIST *serv_list, EPG_SERVICE_LIST_STATUS *list_status, LIST_SORT_CRITERIA *criteria), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetServiceInfoAtIndex, (UBYTE list_id, USHORT service_index, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(BOOLEAN, ENGAPIServiceQueryFindService, (LOCATOR locator, UBYTE list_id, USHORT *service_index), ());
    MOCK_METHOD(BOOLEAN, ENGAPIServiceQueryFindServiceByChannelNumber, (SERVICE_CHANNEL_NUM chan_num, UBYTE list_id, BOOLEAN invalid_service, USHORT *service_index), ());
    MOCK_METHOD(BOOLEAN, ENGAPIServiceQueryFindServ, (EPG_SERVICE_INFO *serv_info, UBYTE list_id, USHORT *service_index), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryDestroyEPGServiceList, (UBYTE list_id), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryAddService, (UBYTE list_id, USHORT service_index, LOCATOR *loc, SERVICE_CHANNEL_NUM channel_number), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryAddAllService, (UBYTE list_id), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQuerySetService, (UBYTE list_id, USHORT service_index, LOCATOR *loc, SERVICE_CHANNEL_NUM channel_number, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryRemoveServiceAtIndex, (UBYTE list_id, USHORT service_index, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryRemoveAllService, (UBYTE list_id), ());
    MOCK_METHOD(USHORT, ENGAPIServiceQueryRemoveAllMarkedServices, (UBYTE list_id), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryCommitEPGServiceList, (UBYTE list_category, USHORT oper_mask), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryRollBackEPGServiceList, (UBYTE list_category), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryMoveService, (UBYTE list_id, USHORT from_index, USHORT to_index), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryDeFragmentServiceList, (UBYTE list_id), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQuerySwapService, (UBYTE list_id, USHORT index1, USHORT index2), ());
    MOCK_METHOD(SHORT, ENGAPIServiceQueryGetFirstFreeSlot, (UBYTE list_id), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator, (LOCATOR *serv_loc, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber, (SERVICE_CHANNEL_NUM channel_num, SOURCE_TYPE source_type, BOOLEAN find_nearest_serv, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetSIPreferredServiceInfo, (EPG_SERVICE_INFO *service_info), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetDVBServiceFilterFromEPGServiceListFilter, (EPG_SERVICE_LIST_FILTER *epg_serv_filter, DVB_SERVICE_FILTER *dvb_serv_filter), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetPseudoChannelNumberFromServLocator, (LOCATOR *serv_loc, SERVICE_CHANNEL_NUM *pseudo_ch), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetEPGServiceListFilterDetails, (EPG_SERVICE_LIST_FILTER *srv_filter, UBYTE filter_count, ULONG *network_type, EPG_SERVICE_LIST_FILTER *bat_filter, EPG_SERVICE_LIST_FILTER *ons_filter), ());
    MOCK_METHOD(BOOLEAN, SERVICEQUERY_ProcessServiceBasedOnSlot, (UBYTE belongs_to, USHORT service_slot, EPG_SERVICE_LIST_FILTER *srv_filter), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_ProcessServiceBasedOnChannelNum, (SERVICE_CHANNEL_NUM channel_num, EPG_SERVICE_LIST_FILTER *srv_filter, SERVICE_BELONGS_TO belongs_to, BOOLEAN *add_to_filtered_list), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_CreateSortedServiceDatebase, (SORT_ACTION action), ());
    MOCK_METHOD(void, SERVICEQUERY_InitGlobals, (), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_Init, (), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber, (SERVICE_CHANNEL_NUM channel_num, EPG_SERVICE_INFO *serv_info, BOOLEAN find_nearest_serv), ());
    MOCK_METHOD(BOOLEAN, SERVICEQUERY_ProcessSearchString, (UBYTE* srv_title, USHORT srv_length, UBYTE (*string)[MAX_STRING_NAME_LEN], USHORT string_search_criteria), ());
    MOCK_METHOD(void, SERVICEQUERY_ProcessNewSDT, (BOOLEAN load_status), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetServiceNameAtIndex, (SORT_DATA *data, UBYTE *service_name, USHORT *size), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_FindNearestChannelNumber, (BOOLEAN boundary_check, SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *nearest_chan_num), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetEPGServiceInfoForInvalidService, (SERVICE_CHANNEL_NUM channel_num, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(BOOLEAN, ENGAPIServiceQueryGetMarkedState, (USHORT service_index, UBYTE list_id), ());
    MOCK_METHOD(USHORT, ENGAPIServiceQueryMarkUnmarkServiceAtIndex, (USHORT service_index, UBYTE list_id, UBYTE mark_id), ());
    MOCK_METHOD(USHORT, ENGAPIServiceQueryMarkUnmarkAllServices, (UBYTE list_id, UBYTE mark_id), ());
    MOCK_METHOD(USHORT, ENGAPIServiceQueryCopyEPGServiceList, (UBYTE dst_list_id, UBYTE src_list_id, USHORT oper_mask), ());
    MOCK_METHOD(USHORT, ENGAPIServiceQueryMarkFirstNNonStoredItems, (UBYTE list_id, USHORT size), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator, (LOCATOR *serv_loc, DVB_SERVICE_INFO *dvb_service_info), ());
    MOCK_METHOD(BOOLEAN, SERVICEQUERY_IsHybridSecondaryService, (LOCATOR *locator, USHORT *primary_srv_index), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetPrimaryServiceLocatorAtIndex, (LOCATOR *locator, USHORT primary_srv_index), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetEPGServiceFilterFromDVBServiceListFilter, (DVB_SERVICE_FILTER* dvb_serv_filter, EPG_SERVICE_LIST_FILTER *epg_serv_filter), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetEPGServiceInfo, (FIND_TYPE type, LOCATOR *serv_loc, SERVICE_CHANNEL_NUM *channel_num, BOOLEAN find_nearest_serv, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetAlternateServiceLocator, (SERVICE_QUERY_FILTER_TYPE filter_type, LOCATOR *src_locator), ());
	// Mock APIs for dataretriever.h public functions
    MOCK_METHOD(void, DATARETRIEVER_Init, (), ());
    MOCK_METHOD(STATUS, DATARETRIEVER_RequestData, (DR_REQUEST *request, DR_CLIENT_TAG client_tag, DATARETRIEVER_ResponseCallbackHandler handler, DR_REQUEST_ID *request_id), ());
    MOCK_METHOD(STATUS, DATARETRIEVER_FetchData, (DR_REQUEST_ID request_id, DR_DATA *client_data), ());
    MOCK_METHOD(STATUS, DATARETRIEVER_DestroyRequest, (DR_REQUEST_ID request_id), ());
#if defined(ENABLE_EMD_SUPPORT) && defined(FEATURE_RICH_METADATA_STORAGE_IN_DISK)
    MOCK_METHOD(void, DATARETRIEVER_DestroyTertiaryResource, (DR_TERTIARY_METADATA *tertiary_data), ());
#endif
    MOCK_METHOD(STATUS, Evo_Jvm_DbusInit, (), ());
    MOCK_METHOD(void, Evo_Jvm_notifyUnhandledBackKey, (const char * keycode), ());
    MOCK_METHOD(void, Evo_Jvm_notifyStatus, (const char *reason, const char * status), ());
    MOCK_METHOD(void, Evo_Jvm_notifyLoadStatus, (const char * status), ());
    MOCK_METHOD(void, Evo_Jvm_notifyShowStatus, (const char * status), ());
    MOCK_METHOD(void, Evo_Jvm_notifyHideStatus, (const char * status), ());
    MOCK_METHOD(void, Evo_Jvm_notifyDestroyStatus, (const char * status), ());
	// Mock APIs for favourites.h public functions
    MOCK_METHOD(USHORT, ENGAPIFavouritesUserMaxNumOfFavServices, (), ());
    MOCK_METHOD(USHORT, ENGAPIFavouritesMaxNumOfFavServices, (), ());
    MOCK_METHOD(USHORT, ENGAPIFavouritesGetListSize, (USHORT userID, USHORT filter), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesCopyServiceList, (USHORT indexFrom, USHORT indexTo), ());
    MOCK_METHOD(USHORT, ENGAPIFavouritesMaxNumOfUsers, (), ());
    MOCK_METHOD(BOOLEAN, ENGAPIFavouritesIsFavourite, (USHORT pseudoChannel, USHORT favUserID), ());
    MOCK_METHOD(USHORT, ENGAPIFavouritesGetUserIdOfFavCh, (USHORT pseudoChannel), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesSetFavouriteServiceList, (USHORT userID, FAV_SERVICE *fav_service_array, USHORT length), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesGetFavouriteServiceList, (USHORT userID, FAV_SERVICE *fav_service_array, USHORT filter), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesRefreshFavouriteServiceList, (LIST_REFRESH_MODE refresh_mode, BOOLEAN defragment), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesGetUserListCache, (SERVICE_CHANNEL_NUM serviceChannelNum, USHORT *user_list, USHORT *user_list_size), ());
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    MOCK_METHOD(STATUS, ENGAPIFavouritesAddServiceToFavourite, (LOCATOR *loc, ULONG fav_user_id_mask), ());
#endif
    MOCK_METHOD(STATUS, FAVOURITES_GetNumOfFavCh, (USHORT userID, USHORT filterType, USHORT* num_fav_ch), ());
    MOCK_METHOD(void, FAVOURITES_InitGlobals, (), ());
    MOCK_METHOD(void, FAVOURITES_ResetFavouritesToDefault, (), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesGetServiceListCache, (USHORT userID, DVB_SERVICE_LIST *srv_list, USHORT list_size), ());
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    MOCK_METHOD(STATUS, FAVOURITES_GetUserIDFromFavouriteUserIDMask, (ULONG fav_user_id_mask, UBYTE *user_id), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetFilteredFavouriteServiceList, (EPG_SERVICE_LIST_FILTER *srv_filter, UBYTE filter_count, FILTERED_FAVOURITE_LIST **fav_serv_list), ());
    MOCK_METHOD(STATUS, FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex, (USHORT service_index, SERVICE_CHANNEL_NUM *channel_num, UBYTE *user_id), ());
    MOCK_METHOD(STATUS, FAVOURITES_AddServiceAtIndex, (LOCATOR *loc, USHORT service_index, FILTERED_FAVOURITE_LIST *fav_serv_list, SERVICE_CHANNEL_NUM channel_number), ());
    MOCK_METHOD(STATUS, FAVOURITES_SetServiceAtIndex, (LOCATOR *loc, USHORT service_index, FILTERED_FAVOURITE_LIST *fav_serv_list, SERVICE_CHANNEL_NUM channel_number, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, FAVOURITES_RemoveServiceAtIndex, (EPG_SERVICE_INFO *serv_info, USHORT service_index, FILTERED_FAVOURITE_LIST *fav_serv_list), ());
    MOCK_METHOD(STATUS, FAVOURITES_RemoveServices, (FILTERED_FAVOURITE_LIST *fav_serv_list, UBYTE remove_type, USHORT *num_removed_services), ());
    MOCK_METHOD(STATUS, FAVOURITES_MoveService, (FILTERED_FAVOURITE_LIST *fav_serv_list, USHORT from_index, USHORT to_index), ());
    MOCK_METHOD(STATUS, FAVOURITES_DeFragmentServiceList, (FILTERED_FAVOURITE_LIST *fav_serv_list), ());
    MOCK_METHOD(STATUS, FAVOURITES_SwapService, (FILTERED_FAVOURITE_LIST *fav_serv_list, USHORT index1, USHORT index2), ());
    MOCK_METHOD(SHORT, FAVOURITES_GetFirstFreeSlot, (FILTERED_FAVOURITE_LIST *fav_serv_list), ());
    MOCK_METHOD(STATUS, FAVOURITES_Rollback, (), ());
    MOCK_METHOD(STATUS, FAVOURITES_Commit, (), ());
    MOCK_METHOD(STATUS, FAVOURITES_Init, (), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetActualChannelNumber, (SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *actual_chan_num, BOOLEAN find_nearest_serv, BOOLEAN *ch_found), ());
    MOCK_METHOD(STATUS, FAVOURITES_FindNearestChannelNumber, (SERVICE_CHANNEL_NUM chan_num, SERVICE_CHANNEL_NUM *fav_chan_num, BOOLEAN *ch_found), ());
    MOCK_METHOD(BOOLEAN, FAVOURITES_IsChannelNumberBelongsToFavourite, (SERVICE_CHANNEL_NUM chan_num), ());
    MOCK_METHOD(BOOLEAN, FAVOURITES_IsFavLCN, (SERVICE_CHANNEL_NUM chan_num, UBYTE user_id, USHORT *slot_index), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetServiceLocatorAtIndex, (USHORT list_index, LOCATOR *serv_loc), ());
    MOCK_METHOD(BOOLEAN, FAVOURITES_IsServiceNeedToAddInFilteredFavouriteList, (EPG_SERVICE_LIST_FILTER *srv_filter, UBYTE filter_count, USHORT fav_index, USHORT *nv_fav_ch_num), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetNewFilteredFavouriteServiceList, (FILTERED_FAVOURITE_LIST **fav_serv_list), ());
    MOCK_METHOD(void, FAVOURITES_GetNumberOfFavourites, (FAVOURITE_SLOTS *fav_slots), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetFTAServiceSlotIndexFromFavouriteIndex, (USHORT favourite_Index, USHORT* slot_num), ());
    MOCK_METHOD(USHORT, FAVOURITES_GetUserIDMaskFromUserID, (UBYTE user_id), ());
#endif
    MOCK_METHOD(void, FAVOURITES_LogServiceModified, (UBYTE ams_data_type, USHORT channel_number, UBYTE user_id, UBYTE operation_type), ());
    MOCK_METHOD(void, FAVOURITE_GetBATFavouriteList, (UBYTE user_id, USHORT* fav_list, USHORT* size), ());
    MOCK_METHOD(STATUS, FAVOURITES_RemoveUser, (USHORT user_id), ());
#ifdef FEATURE_FFS
    MOCK_METHOD(STATUS, FAVOURITES_MapperRetainOldServiceList, (), ());
#endif
    MOCK_METHOD(STATUS, FAVOURITES_CheckAndUpdateList, (), ());
    MOCK_METHOD(STATUS, FAVOURITES_GetServiceRefList, (USHORT userID, SERVICE_REF *srv_ref_list, ULONG *num_of_services), ());
    
    /* STORAGE API mocks */
    MOCK_METHOD(STATUS, STORAGE_GetGeneralSettings, (NVRAM_GENERAL_SETTINGS* settings), ());
    MOCK_METHOD(STATUS, STORAGE_GetSATCRIndexbyDeviceId, (UBYTE dev_id, UBYTE* idx), ());
};

#endif /* APPENGINE_MOCK_HEADER */