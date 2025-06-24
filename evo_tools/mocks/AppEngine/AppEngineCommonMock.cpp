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
 * AppEngineCommonMock.cpp
 * ============================
 *
 * @Author -GitHub CoPilot
 * @Created date - 24-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for AppEngine API's. It uses Unique class object to handle C to CPP call transition.
 */

#include "AppEngineCommonMock.h"

extern "C"
{

STATUS ENGAPIDvbEimGetEventListCache(_in_ LOCATOR *serv_loc, _in_ DVB_EVENT_FILTER *evt_filter, _out_ DVB_EVENT_LIST *evt_list)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetEventListCache(serv_loc, evt_filter, evt_list));
}
STATUS ENGAPIDvbEimGetGridQueryDataThroughGridResponse(_in_ ULONG grid_resp, _out_ GRID_QUERY **grid_query_data)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetGridQueryDataThroughGridResponse(grid_resp, grid_query_data));
}
STATUS ENGAPIDvbEimDestroyEventListCache(_in_ LOCATOR *srv_loc, _in_ DVB_EVENT_FILTER *evt_filter)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimDestroyEventListCache(srv_loc, evt_filter));
}
STATUS ENGAPISystemGetClientProfileData(_out_ CLIENT_PROFILE *client_profile)
{
    return (GetInstance<appEngineCommonMock>().ENGAPISystemGetClientProfileData(client_profile));
}
jintArray JavaIntArrayFromCLongArray(NatEnv *env, ULONG *in_array, USHORT len)
{
    return (GetInstance<appEngineCommonMock>().JavaIntArrayFromCLongArray(env, in_array, len));
}
STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
    return (GetInstance<appEngineCommonMock>().APIAnsiTimeTypeToNdsTime(ansi_time_t, nds_time));
}
USHORT ENGAPIXTVEIMGetDefaultVODAssetEncodingType()
{
    return (GetInstance<appEngineCommonMock>().ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
}
void JavaStringToDVBCUBYTEArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len_in_bytes, USHORT encoding)
{
    (GetInstance<appEngineCommonMock>().JavaStringToDVBCUBYTEArray(env, javaString, cPtr, max_len_in_bytes, encoding));
}
void ENGAPIDvbEimDVBEventFinalizer(ULONG evt_handle)
{
    (GetInstance<appEngineCommonMock>().ENGAPIDvbEimDVBEventFinalizer(evt_handle));
}
void ENGAPICSRegisterTunebackStatusListener(_in_ ServiceTunebackStatusListener tune_listener)
{
    (GetInstance<appEngineCommonMock>().ENGAPICSRegisterTunebackStatusListener(tune_listener));
}
void clear_persistent_flag(Globals *gp, ObjRef o)
{
    (GetInstance<appEngineCommonMock>().clear_persistent_flag(gp, o));
}
NAT_METHOD get_method(FDHeader *header, int i)
{
    return (GetInstance<appEngineCommonMock>().get_method(header, i));
}
ObjRef set_persistent_flag(Globals *gp, ObjRef o)
{
    return (GetInstance<appEngineCommonMock>().set_persistent_flag(gp, o));
}
void ENGAPICSSetSwitchedServiceData(_in_ SWITCHED_SERVICE_INFO *switched_service_info)
{
    (GetInstance<appEngineCommonMock>().ENGAPICSSetSwitchedServiceData(switched_service_info));
}
STATUS ENGAPICSGetSwitchedServiceInfo(_in_ LOCATOR *serv_loc, _out_ SWITCHED_SERVICE_INFO *switched_serv_info)
{
    return (GetInstance<appEngineCommonMock>().ENGAPICSGetSwitchedServiceInfo(serv_loc, switched_serv_info));
}
i32 CallVoidMethod(FDMethod *methp, jobject o, unsigned long ref_flags, int num_params, ...)
{
    return (GetInstance<appEngineCommonMock>().CallVoidMethod(methp, o, ref_flags, num_params));
}
UBYTE CheckCallVoidMethodReturn(i32 retValueOfCallVoidMethod)
{
    return (GetInstance<appEngineCommonMock>().CheckCallVoidMethodReturn(retValueOfCallVoidMethod));
}
void JavaStringToCDataArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len)
{
    (GetInstance<appEngineCommonMock>().JavaStringToCDataArray(env, javaString, cPtr, max_len));
}

    /* Mocks for AppEngine dvbeim.h file*/

typedef void(*MetadataEventPropertyClbkHandler)(  UBYTE req_status,  ULONG req_handle,  void* payload)
{
    return (GetInstance<appEngineCommonMock>().void(req_status, req_handle, payload));
}

STATUS ENGAPIDvbEimGetEventListCache(LOCATOR *serv_loc,  DVB_EVENT_FILTER *evt_filter,  DVB_EVENT_LIST *evt_list)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetEventListCache(serv_loc, evt_filter, evt_list));
}

STATUS ENGAPIDvbEimDestroyEventListCache(LOCATOR *serv_loc,  DVB_EVENT_FILTER *evt_filter)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimDestroyEventListCache(serv_loc, evt_filter));
}

STATUS ENGAPIDvbEimGetEventInfo(LOCATOR *evt_loc,  SCHEDULE_EVENT *sch_event_info)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetEventInfo(evt_loc, sch_event_info));
}

STATUS ENGAPIDvbEimGetEventContent(UBYTE *si_data,  UBYTE *content)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetEventContent(si_data, content));
}

STATUS ENGAPIDvbEimGetEventSIFlags(UBYTE *si_data,  UBYTE *si_flag_mask)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetEventSIFlags(si_data, si_flag_mask));
}

STATUS ENGAPIDvbEimGetEventName(LOCATOR *evt_loc,  UBYTE *evt_name, out_ USHORT *size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetEventName(evt_loc, evt_name, size));
}

STATUS ENGAPIDvbEimGetContentID(LOCATOR *evt_loc, UBYTE *contentID, out_ USHORT *size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetContentID(evt_loc, contentID, size));
}

STATUS ENGAPIDvbEimGetInstanceID(LOCATOR *evt_loc, UBYTE *instanceID, out_ USHORT *size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetInstanceID(evt_loc, instanceID, size));
}

STATUS ENGAPIDvbEimGetEventDescription(LOCATOR *evt_loc,  UBYTE *evt_desc,    out_ USHORT *size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetEventDescription(evt_loc, evt_desc, size));
}

STATUS ENGAPIDvbEimGetEPGInfoBits(LOCATOR *evt_loc,  UBYTE num_bytes,  UBYTE* epg_info)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetEPGInfoBits(evt_loc, num_bytes, epg_info));
}

STATUS ENGAPIDvbEimGetEventRecordReplayInfo(LOCATOR *evt_loc,  UBYTE *rec_rep_info,  UBYTE num_bytes)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetEventRecordReplayInfo(evt_loc, rec_rep_info, num_bytes));
}

STATUS ENGAPIDvbEimGetCurrentEventInfo(out_ LOCATOR* locator)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetCurrentEventInfo(locator));
}

STATUS ENGAPIDvbEimIsSeriesEvent(LOCATOR *evt_loc,  BOOLEAN *is_series)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimIsSeriesEvent(evt_loc, is_series));
}

STATUS ENGAPIDvbEimGetDVBEitPFInfo(LOCATOR *evt_loc, out_ SCHEDULE_EVENT *evt_info)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetDVBEitPFInfo(evt_loc, evt_info));
}

STATUS ENGAPIDvbEimGetDVBEitPFProgramEventInfo(SERVICE_REF *srv_ref,  UBYTE present_following,  PROGRAM_EVENT_INFO *program_event_info)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetDVBEitPFProgramEventInfo(srv_ref, present_following, program_event_info));
}

STATUS ENGAPIDvbEimGetLinkedEventLocator(LOCATOR *evt_loc,  LOCATOR *linked_locator)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetLinkedEventLocator(evt_loc, linked_locator));
}

STATUS DVBEIM_GetOPPVContentIdentifier(LOCATOR *evt_loc,  UBYTE* oppv_identifier)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_GetOPPVContentIdentifier(evt_loc, oppv_identifier));
}

STATUS DVBEIM_GetExtendedEventInfo(LOCATOR *evt_loc,  EXTENDED_EVENT_INFO *sch_event_extended_info)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_GetExtendedEventInfo(evt_loc, sch_event_extended_info));
}

BOOLEAN DVBEIM_IsPrimaryComponent(LOCATOR *loc,  ULONG stream_types)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_IsPrimaryComponent(loc, stream_types));
}

void DVBEIM_UpdateCurrentEventInfo(LOCATOR *serv_loc)
{
    GetInstance<appEngineCommonMock>().DVBEIM_UpdateCurrentEventInfo(serv_loc);
}

STATUS DVBEIM_GetCRIDInfoFromEvent(LOCATOR *evt_loc,  CRID_INFO *crid_info)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_GetCRIDInfoFromEvent(evt_loc, crid_info));
}

void DVBEIM_ResetEventLocatorInfo(void)
{
    GetInstance<appEngineCommonMock>().DVBEIM_ResetEventLocatorInfo();
}

void DVBEIM_InitGlobals(void)
{
    GetInstance<appEngineCommonMock>().DVBEIM_InitGlobals();
}

STATUS DVBEIM_GetPFEvent(SERVICE_REF *srv_ref,  USHORT *event_id,  ULONG *event_end_time)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_GetPFEvent(srv_ref, event_id, event_end_time));
}

void ENGAPIDvbEimDVBEventFinalizer(ULONG evt_handle)
{
    GetInstance<appEngineCommonMock>().ENGAPIDvbEimDVBEventFinalizer(evt_handle);
}

void ENGAPIDvbEimUpdateDVBEventHandleCount(ULONG evt_handle)
{
    GetInstance<appEngineCommonMock>().ENGAPIDvbEimUpdateDVBEventHandleCount(evt_handle);
}

XSTATUS ENGAPIDvbEimIsEvtIdEqual(EVT_ID_TYPE dvb_evt_id_1,  EVT_ID_TYPE dvb_evt_id_2,  BOOLEAN *is_equal)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimIsEvtIdEqual(dvb_evt_id_1, dvb_evt_id_2, is_equal));
}

void ENGAPIDvbEimRegisterMetaDataResponseListener(MetadataEventPropertyClbkHandler request_handler)
{
    GetInstance<appEngineCommonMock>().ENGAPIDvbEimRegisterMetaDataResponseListener(request_handler);
}

STATUS ENGAPIDvbEimCancelMetaDataRequest(ULONG request_handle)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimCancelMetaDataRequest(request_handle));
}

STATUS ENAPIDvbEimSendMetaDataRequest(EVENT_METADATA_REQUEST_INFO *metadata_event_request,  ULONG *req_handle)
{
    return (GetInstance<appEngineCommonMock>().ENAPIDvbEimSendMetaDataRequest(metadata_event_request, req_handle));
}

STATUS ENGAPIDvbEimGetEventProperties(LOCATOR *loc, out_ EVENT_PROPERTY *event_property, out_ UBYTE *num_properties)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetEventProperties(loc, event_property, num_properties));
}

STATUS ENGAPIDvbEimGetRecordReplayInfo(LOCATOR *evt_locator,  UBYTE *epg_info)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetRecordReplayInfo(evt_locator, epg_info));
}

STATUS ENGAPIDvbEimGetCurrentEventLocator(LOCATOR *srv_loc,  LOCATOR *event_loc)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetCurrentEventLocator(srv_loc, event_loc));
}

STATUS DVBEIM_GetSIParentalRating(LOCATOR *loc,  UBYTE *si_parental_rating)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_GetSIParentalRating(loc, si_parental_rating));
}

STATUS DVBEIM_GetCurrentEventLocator(LOCATOR *srv_loc,  LOCATOR *event_loc)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_GetCurrentEventLocator(srv_loc, event_loc));
}

BOOLEAN DVBEIM_IsValidGRIDQueryRequest(ULONG request_tag)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_IsValidGRIDQueryRequest(request_tag));
}

STATUS DVBEIM_GetSeriesInfo(LOCATOR *evt_loc, BOOLEAN *is_series,  USHORT *series_id)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_GetSeriesInfo(evt_loc, is_series, series_id));
}

STATUS DVBEIM_GetSchGridEventInfo(LOCATOR *evt_loc,  GENRE_SCH_GRID_EVENT *evt_grid_item)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_GetSchGridEventInfo(evt_loc, evt_grid_item));
}

#ifdef FEATURE_EVENT_REPEAT_INFO
STATUS ENGAPIDvbEimGetDVBEventRepeatInfo(LOCATOR *evt_loc,  DVB_EVENT_REPEAT_INFO_LIST *event_repeat_info_list)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetDVBEventRepeatInfo(evt_loc, event_repeat_info_list));
}

#endif
#ifdef FEATURE_EXT_EVENT_INFO
STATUS ENGAPIDvbEimGetExtendedEventDescription(LOCATOR *evt_loc,  UBYTE **ext_event_desc, out_ USHORT *size, ULONG evt_start_time)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetExtendedEventDescription(evt_loc, ext_event_desc, size, evt_start_time));
}

#endif
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
STATUS ENGAPIDvbEimGetGridQueryDataThroughGridResponse(ULONG grid_resp,  GRID_QUERY **grid_query_data)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIDvbEimGetGridQueryDataThroughGridResponse(grid_resp, grid_query_data));
}

BOOLEAN DVBEIM_IsPFToScheduleMergeRequired(ULONG grid_resp)
{
    return (GetInstance<appEngineCommonMock>().DVBEIM_IsPFToScheduleMergeRequired(grid_resp));
}

#endif

    /* Mocks for AppEngine blocked.h file*/
STATUS ENGAPIBlockedSetBlockedServiceList(LONG *channelNum,  USHORT size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedSetBlockedServiceList(channelNum, size));
}

STATUS ENGAPIBlockedGetBlockedListSize(LONG* size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedGetBlockedListSize(size));
}

STATUS ENGAPIBlockedGetMaxBlockedListSize(LONG* size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedGetMaxBlockedListSize(size));
}

STATUS ENGAPIBlockedRemoveAllChannels(void)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedRemoveAllChannels());
}

STATUS ENGAPIBlockedRemoveChannelAtIndex(USHORT blocked_index)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedRemoveChannelAtIndex(blocked_index));
}

BOOLEAN ENGAPIBlockedIsBlocked(USHORT pseudo_channel)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedIsBlocked(pseudo_channel));
}

STATUS ENGAPIBlockedOverrideBlocking(BLOCKED_EVENT event)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedOverrideBlocking(event));
}

STATUS ENGAPIBlockedRefreshBlockedServiceList(UBYTE refresh_mode)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedRefreshBlockedServiceList(refresh_mode));
}

STATUS ENGAPIBlockedGetBlockedServiceCategoryList(DVB_SERVICE_GENRE_INFO *svc_genre_info,  USHORT size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedGetBlockedServiceCategoryList(svc_genre_info, size));
}

STATUS ENGAPIBlockedSetBlockedServiceCategoryList(DVB_SERVICE_GENRE_INFO *svc_genre_info,  USHORT size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedSetBlockedServiceCategoryList(svc_genre_info, size));
}

STATUS ENGAPIBlockedGetMaxServiceCategoryListSize(LONG* size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedGetMaxServiceCategoryListSize(size));
}

STATUS ENGAPIBlockedGetBlockedServiceCategoryListSize(LONG* size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedGetBlockedServiceCategoryListSize(size));
}

STATUS BLOCKED_Handler(BLOCKED_EVENT event,  PL_BLOCKED_EVENT* payload)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_Handler(event, payload));
}

void BLOCKED_ResetBlockedToDefault(void)
{
    GetInstance<appEngineCommonMock>().BLOCKED_ResetBlockedToDefault();
}

STATUS BLOCKED_CheckAndUpdateList(void)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_CheckAndUpdateList());
}

STATUS BLOCKED_RefreshBlockedOnBroadcasterUpdate(void)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_RefreshBlockedOnBroadcasterUpdate());
}

STATUS BLOCKED_RefreshOnSDTUpdate(USHORT sdt_ts_id)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_RefreshOnSDTUpdate(sdt_ts_id));
}

STATUS BLOCKED_RefreshOnFTAUpdate(void)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_RefreshOnFTAUpdate());
}

STATUS ENGAPIBlockedHandleCurrentChannel(USHORT lcn)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedHandleCurrentChannel(lcn));
}

#ifdef FEATURE_TIME_BASED_BLOCK
STATUS BLOCKED_ProcessTimeBasedBlock(void)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_ProcessTimeBasedBlock());
}

#endif

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
STATUS BLOCKED_GetFilteredBlockServiceList(EPG_SERVICE_LIST_FILTER *srv_filter,  UBYTE filter_count,  FILTERED_BLOCKED_LIST **block_serv_list)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_GetFilteredBlockServiceList(srv_filter, filter_count, block_serv_list));
}

STATUS BLOCKED_GetChannelNumberFromServiceIndex(USHORT service_index ,  SERVICE_CHANNEL_NUM *channel_num,  FILTERED_BLOCKED_LIST *block_serv_list)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_GetChannelNumberFromServiceIndex(service_index, channel_num, block_serv_list));
}

STATUS BLOCKED_AddServiceAtIndex(LOCATOR *loc,  USHORT service_index,  FILTERED_BLOCKED_LIST *block_serv_list,  SERVICE_CHANNEL_NUM channel_number)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_AddServiceAtIndex(loc, service_index, block_serv_list, channel_number));
}

STATUS BLOCKED_SetServiceAtIndex(LOCATOR *loc,  USHORT service_index,   FILTERED_BLOCKED_LIST *block_serv_list,  SERVICE_CHANNEL_NUM channel_number,   EPG_SERVICE_INFO *serv_info)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_SetServiceAtIndex(loc, service_index, block_serv_list, channel_number, serv_info));
}

STATUS BLOCKED_RemoveServiceAtIndex(EPG_SERVICE_INFO *serv_info,  USHORT service_index,  FILTERED_BLOCKED_LIST *block_serv_list)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_RemoveServiceAtIndex(serv_info, service_index, block_serv_list));
}

STATUS BLOCKED_RemoveServices(FILTERED_BLOCKED_LIST *block_serv_list,  UBYTE remove_type,  USHORT *num_removed_services)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_RemoveServices(block_serv_list, remove_type, num_removed_services));
}

STATUS BLOCKED_MoveService(FILTERED_BLOCKED_LIST *block_serv_list,  USHORT from_index,  USHORT to_index)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_MoveService(block_serv_list, from_index, to_index));
}

STATUS BLOCKED_SwapService(FILTERED_BLOCKED_LIST *block_serv_list,  USHORT index1,  USHORT index2)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_SwapService(block_serv_list, index1, index2));
}

SHORT BLOCKED_GetFirstFreeSlot(FILTERED_BLOCKED_LIST *block_serv_list)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_GetFirstFreeSlot(block_serv_list));
}

STATUS BLOCKED_Rollback(void)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_Rollback());
}

STATUS BLOCKED_Commit(void)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_Commit());
}

STATUS BLOCKED_Init(void)
{
    return (GetInstance<appEngineCommonMock>().BLOCKED_Init());
}

BOOLEAN ENGAPIBlockedIsServiceBlockedByServiceCategory(LOCATOR *locator)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIBlockedIsServiceBlockedByServiceCategory(locator));
}
#endif

    /* Mocks for AppEngine favourites.h file*/

USHORT ENGAPIFavouritesUserMaxNumOfFavServices(void)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesUserMaxNumOfFavServices());
}

USHORT ENGAPIFavouritesMaxNumOfFavServices(void)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesMaxNumOfFavServices());
}

USHORT ENGAPIFavouritesGetListSize(USHORT userID,  USHORT filter)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesGetListSize(userID, filter));
}

STATUS ENGAPIFavouritesCopyServiceList(USHORT indexFrom,  USHORT indexTo)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesCopyServiceList(indexFrom, indexTo));
}

USHORT ENGAPIFavouritesMaxNumOfUsers(void)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesMaxNumOfUsers());
}

BOOLEAN ENGAPIFavouritesIsFavourite(USHORT pseudoChannel,  USHORT favUserID)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesIsFavourite(pseudoChannel, favUserID));
}

USHORT ENGAPIFavouritesGetUserIdOfFavCh(USHORT pseudoChannel)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesGetUserIdOfFavCh(pseudoChannel));
}

STATUS ENGAPIFavouritesSetFavouriteServiceList(USHORT userID,  FAV_SERVICE *fav_service_array,  USHORT length)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesSetFavouriteServiceList(userID, fav_service_array, length));
}

STATUS ENGAPIFavouritesGetFavouriteServiceList(USHORT userID,  FAV_SERVICE *fav_service_array,  USHORT filter)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesGetFavouriteServiceList(userID, fav_service_array, filter));
}

STATUS ENGAPIFavouritesRefreshFavouriteServiceList(LIST_REFRESH_MODE refresh_mode, BOOLEAN defragment)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesRefreshFavouriteServiceList(refresh_mode, defragment));
}

STATUS ENGAPIFavouritesGetUserListCache(SERVICE_CHANNEL_NUM serviceChannelNum ,  USHORT *user_list,  USHORT *user_list_size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesGetUserListCache(serviceChannelNum, user_list, user_list_size));
}

STATUS FAVOURITES_GetNumOfFavCh(USHORT userID,  USHORT filterType, USHORT* num_fav_ch)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_GetNumOfFavCh(userID, filterType, num_fav_ch));
}

void FAVOURITES_InitGlobals(void)
{
    GetInstance<appEngineCommonMock>().FAVOURITES_InitGlobals();
}

void FAVOURITES_ResetFavouritesToDefault(void)
{
    GetInstance<appEngineCommonMock>().FAVOURITES_ResetFavouritesToDefault();
}

STATUS ENGAPIFavouritesGetServiceListCache(USHORT userID,  DVB_SERVICE_LIST *srv_list, USHORT list_size)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesGetServiceListCache(userID, srv_list, list_size));
}

STATUS FAVOURITES_GetServiceRefList(USHORT userID,  SERVICE_REF *srv_ref_list,  ULONG *num_of_services)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_GetServiceRefList(userID, srv_ref_list, num_of_services));
}
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
STATUS ENGAPIFavouritesAddServiceToFavourite(LOCATOR *loc,   ULONG fav_user_id_mask)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIFavouritesAddServiceToFavourite(loc, fav_user_id_mask));
}

STATUS FAVOURITES_GetUserIDFromFavouriteUserIDMask(ULONG fav_user_id_mask,  UBYTE *user_id)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_GetUserIDFromFavouriteUserIDMask(fav_user_id_mask, user_id));
}

STATUS FAVOURITES_GetFilteredFavouriteServiceList(EPG_SERVICE_LIST_FILTER *srv_filter,  UBYTE filter_count, FILTERED_FAVOURITE_LIST **fav_serv_list)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_GetFilteredFavouriteServiceList(srv_filter, filter_count, fav_serv_list));
}

STATUS FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(USHORT service_index ,  SERVICE_CHANNEL_NUM *channel_num,  UBYTE *user_id)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(service_index, channel_num, user_id));
}

STATUS FAVOURITES_AddServiceAtIndex(LOCATOR *loc,  USHORT service_index,  FILTERED_FAVOURITE_LIST *fav_serv_list,  SERVICE_CHANNEL_NUM channel_number)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_AddServiceAtIndex(loc, service_index, fav_serv_list, channel_number));
}

STATUS FAVOURITES_SetServiceAtIndex(LOCATOR *loc,  USHORT service_index,  FILTERED_FAVOURITE_LIST *fav_serv_list,  SERVICE_CHANNEL_NUM channel_number,  EPG_SERVICE_INFO *serv_info)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_SetServiceAtIndex(loc, service_index, fav_serv_list, channel_number, serv_info));
}

STATUS FAVOURITES_RemoveServiceAtIndex(EPG_SERVICE_INFO *serv_info,  USHORT service_index,  FILTERED_FAVOURITE_LIST *fav_serv_list)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_RemoveServiceAtIndex(serv_info, service_index, fav_serv_list));
}

STATUS FAVOURITES_RemoveServices(FILTERED_FAVOURITE_LIST *fav_serv_list,  UBYTE remove_type,  USHORT *num_removed_services)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_RemoveServices(fav_serv_list, remove_type, num_removed_services));
}

STATUS FAVOURITES_MoveService(FILTERED_FAVOURITE_LIST *fav_serv_list,  USHORT from_index,  USHORT to_index)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_MoveService(fav_serv_list, from_index, to_index));
}

STATUS FAVOURITES_DeFragmentServiceList(FILTERED_FAVOURITE_LIST *fav_serv_list)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_DeFragmentServiceList(fav_serv_list));
}

STATUS FAVOURITES_SwapService(FILTERED_FAVOURITE_LIST *fav_serv_list,  USHORT index1,  USHORT index2)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_SwapService(fav_serv_list, index1, index2));
}

SHORT FAVOURITES_GetFirstFreeSlot(FILTERED_FAVOURITE_LIST *fav_serv_list)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_GetFirstFreeSlot(fav_serv_list));
}

STATUS FAVOURITES_Rollback(void)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_Rollback());
}

STATUS FAVOURITES_Commit(void)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_Commit());
}

STATUS FAVOURITES_Init(void)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_Init());
}

STATUS FAVOURITES_GetActualChannelNumber(SERVICE_CHANNEL_NUM chan_num,  SERVICE_CHANNEL_NUM *actual_chan_num,  BOOLEAN find_nearest_serv,  BOOLEAN *ch_found)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_GetActualChannelNumber(chan_num, actual_chan_num, find_nearest_serv, ch_found));
}

STATUS FAVOURITES_FindNearestChannelNumber(SERVICE_CHANNEL_NUM chan_num,  SERVICE_CHANNEL_NUM *fav_chan_num,  BOOLEAN *ch_found)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_FindNearestChannelNumber(chan_num, fav_chan_num, ch_found));
}

BOOLEAN FAVOURITES_IsChannelNumberBelongsToFavourite(SERVICE_CHANNEL_NUM chan_num)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_IsChannelNumberBelongsToFavourite(chan_num));
}

BOOLEAN FAVOURITES_IsFavLCN(SERVICE_CHANNEL_NUM chan_num,  UBYTE user_id,  USHORT *slot_index)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_IsFavLCN(chan_num, user_id, slot_index));
}

USHORT FAVOURITES_GetUserIDMaskFromUserID(UBYTE user_id)
{
    return (GetInstance<appEngineCommonMock>().FAVOURITES_GetUserIDMaskFromUserID(user_id));
}
#endif
    /* Mocks for AppEngine onsim.h file*/
STATUS ENGAPIOnSimEnableAllEITSchedule(void)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIOnSimEnableAllEITSchedule());
}

STATUS ENGAPIOnSimDisableAllEITSchedule(void)
{
    return (GetInstance<appEngineCommonMock>().ENGAPIOnSimDisableAllEITSchedule());
}

STATUS ONSIM_HandleNewSearchTSFoundEx(PL_SEARCH_MODE_TS_FOUND_EX *new_ts_info,  NETWORK_SEARCH_PARAM *search_param)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_HandleNewSearchTSFoundEx(new_ts_info, search_param));
}

STATUS ONSIM_GetEPGServiceInfoAtIndex(USHORT serv_index,  EPG_SERVICE_INFO *serv_info,  ULONG list_cat)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_GetEPGServiceInfoAtIndex(serv_index, serv_info, list_cat));
}

STATUS ONSIM_CheckIfServiceLocatorIsInTable(LOCATOR* locator,  BOOLEAN *serv_found,  USHORT *serv_index)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_CheckIfServiceLocatorIsInTable(locator, serv_found, serv_index));
}

BOOLEAN ONSIM_IsServiceAvailable(USHORT slot)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_IsServiceAvailable(slot));
}

STATUS ONSIM_UpdateOtherNetworkServiceChannelNumberWithBouquetChannel(LOCATOR *loc,  SERVICE_CHANNEL_NUM pseudo_channel_number)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_UpdateOtherNetworkServiceChannelNumberWithBouquetChannel(loc, pseudo_channel_number));
}

void ONSIM_ReOrderScannedServicesAccordingToNIT(void)
{
    GetInstance<appEngineCommonMock>().ONSIM_ReOrderScannedServicesAccordingToNIT();
}

STATUS ONSIM_ReOrderOtherNetworkServicesAccordingToBAT(void)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_ReOrderOtherNetworkServicesAccordingToBAT());
}

STATUS ONSIM_GetFirstBroadcasterNetworkService(LOCATOR *serv_loc,  SERVICE_TYPE svc_type)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_GetFirstBroadcasterNetworkService(serv_loc, svc_type));
}

BOOLEAN ONSIM_IsPCNBelongsToOtherNetworkServices(SERVICE_CHANNEL_NUM pcn)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_IsPCNBelongsToOtherNetworkServices(pcn));
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
STATUS ONSIM_GetFilteredOtherNetworkStoredServiceList(EPG_SERVICE_LIST_FILTER *serv_filter,  FILTERED_ONS_STORED_LIST **filtered_ons_list)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_GetFilteredOtherNetworkStoredServiceList(serv_filter, filtered_ons_list));
}

STATUS ONSIM_GetFilteredOtherNetworkSearchServiceList(EPG_SERVICE_LIST_FILTER *serv_filter,  FILTERED_ONS_SEARCH_LIST **filtered_search_list)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_GetFilteredOtherNetworkSearchServiceList(serv_filter, filtered_search_list));
}

STATUS ONSIM_GetServiceLocatorAtIndex(USHORT slot,  LOCATOR *service_locator,  ULONG list_cat)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_GetServiceLocatorAtIndex(slot, service_locator, list_cat));
}

STATUS ONSIM_AddServiceAtIndex(LOCATOR *loc,  USHORT service_index,  FILTERED_ONS_STORED_LIST *filterd_list)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_AddServiceAtIndex(loc, service_index, filterd_list));
}

STATUS ONSIM_RemoveServiceAtIndex(EPG_SERVICE_INFO *serv_info,  USHORT service_index,  FILTERED_ONS_STORED_LIST *filterd_list)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_RemoveServiceAtIndex(serv_info, service_index, filterd_list));
}

STATUS ONSIM_RemoveServices(FILTERED_ONS_STORED_LIST *filterd_list,  UBYTE remove_type,  USHORT *num_removed_services)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_RemoveServices(filterd_list, remove_type, num_removed_services));
}

STATUS ONSIM_MoveService(FILTERED_ONS_STORED_LIST *filterd_list,  USHORT from_index,  USHORT to_index)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_MoveService(filterd_list, from_index, to_index));
}

STATUS ONSIM_SwapService(FILTERED_ONS_STORED_LIST *filterd_list,  USHORT index1,  USHORT index2)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_SwapService(filterd_list, index1, index2));
}

void ONSIM_InitialiseBlockedInfoInOnsChannelInfo(BOOLEAN flush)
{
    GetInstance<appEngineCommonMock>().ONSIM_InitialiseBlockedInfoInOnsChannelInfo(flush);
}

void ONSIM_InitialiseFavouriteInfoInOnsChannelInfo(BOOLEAN flush)
{
    GetInstance<appEngineCommonMock>().ONSIM_InitialiseFavouriteInfoInOnsChannelInfo(flush);
}

void ONSIM_ResetUserInfo(USHORT reset_bit_mask)
{
    GetInstance<appEngineCommonMock>().ONSIM_ResetUserInfo(reset_bit_mask);
}

void ONSIM_UpdateUserInfo(USHORT ons_slot_index,  USHORT user_mask)
{
    GetInstance<appEngineCommonMock>().ONSIM_UpdateUserInfo(ons_slot_index, user_mask);
}

BOOLEAN ONSIM_ProcessService(SERVICE_REF service_ref,  SERVICE_TYPE service_type,  SERVICE_CHANNEL_NUM pseudo_ch,  EPG_SERVICE_LIST_FILTER *filter,  SERV_INFO *serv_info)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_ProcessService(service_ref, service_type, pseudo_ch, filter, serv_info));
}

BOOLEAN ONSIM_ProcessServiceBasedOnSlot(EPG_SERVICE_LIST_FILTER *filter,  USHORT serv_index)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_ProcessServiceBasedOnSlot(filter, serv_index));
}

STATUS ONSIM_CommitSearchedList(ULONG oper_mask)
{
    return (GetInstance<appEngineCommonMock>().ONSIM_CommitSearchedList(oper_mask));
}
#endif

}
