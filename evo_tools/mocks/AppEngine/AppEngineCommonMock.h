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
 * natsiMock.h
 * ============================
 *
 * @Author -Sheetalkumar Surapur
 * @Created date - 07-04-2025
 *
 * @brief This file contains the Mock Class header file GTest L1 Test cases
    for natsi.c file. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef COMPCTRL_MOCK_HEADER
#define COMPCTRL_MOCK_HEADER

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
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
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
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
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
    /* Mocks for AppEngine onsim.h file*/
    /* Mocks for AppEngine file*/
    /* Mocks for AppEngine file*/
    /* Mocks for AppEngine file*/
    /* Mocks for AppEngine file*/
};

#endif /* NATSI_MOCK_HEADER */