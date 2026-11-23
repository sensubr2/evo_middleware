/*
 * Copyright (c) Synamedia Limited 2026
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
 * epgengineSiMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 18-11-2026
 *
 * @brief This file contains the Mock class bridge function implementation
 * for GTest L2 Test cases covering natsi.c (SI manager JNI bridge) in the
 * epgengine component.  It uses a unique class object to handle C-to-C++
 * call transition.
 */

#include "epgengineSiMock.h"

extern "C"
{

void ENGAPIDvbSimRegisterSIChangeHandler(SITableAquiredClBk clbkFunc)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbSimRegisterSIChangeHandler(clbkFunc));
}
void ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler(BroadcasterNetworkTuneClBk clbkFunc)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler(clbkFunc));
}
void ENGAPIDvbSimRegisterSIQueryHandler(SIQueryClBk clbkFunc)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbSimRegisterSIQueryHandler(clbkFunc));
}
void ENGAPIDvbSimRegisterUnAuthorizeSITableHandler(UnAuthorizeSITableAquiredClBk clbkFunc)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbSimRegisterUnAuthorizeSITableHandler(clbkFunc));
}
void ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler(EITscScanStatusClBk clbkFunc)
{
    (GetInstance<epgengineSiMock>().ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler(clbkFunc));
}
void ENGAPIDvbSimRegisterServiceListUpdateHandler(ServiceListUpdateClBk clbkFunc)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbSimRegisterServiceListUpdateHandler(clbkFunc));
}
void ENGAPIDvbEimRegisterMetaDataResponseListener(MetadataEventPropertyClbkHandler clbkFunc)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbEimRegisterMetaDataResponseListener(clbkFunc));
}
STATUS ENGAPIDvbSimGetSITableLoadStatus(SITableID table_id, BOOLEAN *loaded)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetSITableLoadStatus(table_id, loaded));
}
STATUS ENGAPIDvbSimGetLinkageService(UBYTE table_type, UBYTE linkage_type, UBYTE *buffer, USHORT *length, LOCATOR *service_locator)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetLinkageService(table_type, linkage_type, buffer, length, service_locator));
}
STATUS ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(SERVICE_CHANNEL_NUM channel_num, SOURCE_TYPE source_type, BOOLEAN find_nearest, LOCATOR *locator)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(channel_num, source_type, find_nearest, locator));
}
STATUS ENGAPIDvbSimDestroyServiceListCache(DVB_SERVICE_FILTER *srv_filter)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimDestroyServiceListCache(srv_filter));
}
STATUS ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(LOCATOR *locator, EPG_SERVICE_INFO *service_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(locator, service_info));
}
STATUS ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber(SERVICE_CHANNEL_NUM channel_num, SOURCE_TYPE source_type, BOOLEAN find_nearest, EPG_SERVICE_INFO *service_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber(channel_num, source_type, find_nearest, service_info));
}
STATUS ENGAPIDvbSimGetServiceName(LOCATOR *serv_loc, UBYTE *serv_name, USHORT *size)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetServiceName(serv_loc, serv_name, size));
}
STATUS ENGAPIOnSimGetServiceName(LOCATOR *locator, UBYTE *name, USHORT *size)
{
    return (GetInstance<epgengineSiMock>().ENGAPIOnSimGetServiceName(locator, name, size));
}
STATUS ENGAPIDvbSimGetServiceProviderName(LOCATOR *locator, UBYTE *provider_name, USHORT *size)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetServiceProviderName(locator, provider_name, size));
}
STATUS ENGAPIDvbSimGetServiceDescription(LOCATOR *locator, UBYTE *description, USHORT *size)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetServiceDescription(locator, description, size));
}
BOOLEAN ENGAPIBlockedIsServiceBlockedByServiceCategory(LOCATOR *locator)
{
    return (GetInstance<epgengineSiMock>().ENGAPIBlockedIsServiceBlockedByServiceCategory(locator));
}
STATUS ENGAPIExtEvtSearchGetEventInfo(LOCATOR *loc, SCHEDULE_EVENT *sch_event_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPIExtEvtSearchGetEventInfo(loc, sch_event_info));
}
STATUS ENGAPIDvbEimGetEventInfo(LOCATOR *locator, SCHEDULE_EVENT *event_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetEventInfo(locator, event_info));
}
STATUS ENGAPIDvbEimGetEventName(LOCATOR *evt_loc, UBYTE *evt_desc, USHORT *size)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetEventName(evt_loc, evt_desc, size));
}
STATUS ENGAPIDvbEimGetEventDescription(LOCATOR *evt_loc, UBYTE *evt_desc, USHORT *size)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetEventDescription(evt_loc, evt_desc, size));
}
STATUS ENGAPIDvbSimGetLinkageServices(UBYTE table_type, UBYTE linkage_type, LINKAGE_DESC_INFO **linkage_desc_info, USHORT *srv_list_size)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetLinkageServices(table_type, linkage_type, linkage_desc_info, srv_list_size));
}
STATUS ENGAPIDvbSimGetLinkageServicesEx(LINKAGE_DESC_REQUEST_INFO *request_info, LINKAGE_DESC_INFO **linkage_desc_info, USHORT *srv_list_size)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetLinkageServicesEx(request_info, linkage_desc_info, srv_list_size));
}
void ENGAPIDvbSimDestroyLinkageServicesCache(void)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbSimDestroyLinkageServicesCache());
}
STATUS ENGAPIDvbSimGetGetRestartInfo(LOCATOR *serv_loc, RESTART_SERVICE_PROPERTY *restart_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetGetRestartInfo(serv_loc, restart_info));
}
STATUS ENGAPIDvbSimGetServiceListUpdateStatus(SERVICE_LIST_UPDATE_INFO *srv_list_update, ULONG source)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetServiceListUpdateStatus(srv_list_update, source));
}
STATUS ENGAPIDvbEimGetEPGInfoBits(LOCATOR *event_locator, UBYTE num_bytes, UBYTE *epg_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetEPGInfoBits(event_locator, num_bytes, epg_info));
}
STATUS ENGAPIDvbEimGetEventRecordReplayInfo(LOCATOR *evt_loc, UBYTE *rec_rep_info, UBYTE num_bytes)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetEventRecordReplayInfo(evt_loc, rec_rep_info, num_bytes));
}
#ifdef FEATURE_EVENT_REPEAT_INFO
STATUS ENGAPIDvbEimGetDVBEventRepeatInfo(LOCATOR *evt_loc, DVB_EVENT_REPEAT_INFO_LIST *event_repeat_info_list)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetDVBEventRepeatInfo(evt_loc, event_repeat_info_list));
}
#endif /* FEATURE_EVENT_REPEAT_INFO */
#ifdef FEATURE_EXT_EVENT_INFO
STATUS ENGAPIDvbEimGetExtendedEventDescription(LOCATOR *evt_loc, UBYTE **ext_event_desc, USHORT *size, ULONG evt_start_time)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetExtendedEventDescription(evt_loc, ext_event_desc, size, evt_start_time));
}
#endif /* FEATURE_EXT_EVENT_INFO */
STATUS ENGAPIDvbEimGetRecordReplayInfo(LOCATOR *evt_locator, UBYTE *epg_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetRecordReplayInfo(evt_locator, epg_info));
}
STATUS ENGAPIDvbSimGetPrivateEPGInfoBits(LOCATOR *serv_locator, int descriptor_Tag, UBYTE *epg_info, USHORT *info_buffer_length)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetPrivateEPGInfoBits(serv_locator, descriptor_Tag, epg_info, info_buffer_length));
}
STATUS ENGAPIDvbSimSendSIQueryRequest(OFFER_SI_QUERY_REQUEST_FILTER *request_filter, SI_QUERY_RESPONSE *query_resp)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimSendSIQueryRequest(request_filter, query_resp));
}
STATUS ENGAPIDvbEimSendGridSIQueryRequest(GRID_SI_QUERY_REQUEST_FILTER *request_filter, SI_QUERY_RESPONSE *query_resp)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimSendGridSIQueryRequest(request_filter, query_resp));
}
STATUS ENGAPIDvbSimGetStreamCompType(LOCATOR *serv_locator, UBYTE *stream_content, UBYTE *component_type)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetStreamCompType(serv_locator, stream_content, component_type));
}
STATUS ENGAPIDvbEimCreateGridSiDataListCache(ULONG tag, DVB_EVENT_LIST *dvb_event_list, USHORT *retrive_services)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimCreateGridSiDataListCache(tag, dvb_event_list, retrive_services));
}
STATUS ENGAPIDvbEimDestroyGridSiDataListCache(ULONG tag)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimDestroyGridSiDataListCache(tag));
}
STATUS ENGAPIDvbSimCancelSiQuery(SI_QUERY_TYPE siquery_type, ULONG tag)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimCancelSiQuery(siquery_type, tag));
}
STATUS ENGAPIDvbEimCancelGridSiQuery(SI_QUERY_TYPE siquery_type, ULONG req_tag)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimCancelGridSiQuery(siquery_type, req_tag));
}
void ENGAPIDvbSimGetUpdateStatus(SI_UPDATE_INDEX mode, BOOLEAN *update_status)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetUpdateStatus(mode, update_status));
}
void ENGAPIDvbSimResetUpdateStatus(SI_UPDATE_INDEX mode)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbSimResetUpdateStatus(mode));
}
STATUS ENGAPIDvbSimGetFirstBroadcasterNetworkService(LOCATOR *serv_loc, SERVICE_TYPE svc_type)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetFirstBroadcasterNetworkService(serv_loc, svc_type));
}
STATUS ENGAPIDvbSimGetBroadcasterNetworkService(LOCATOR *serv_loc, SERVICE_TYPE svc_type, SITableID table_id, USHORT service_index)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetBroadcasterNetworkService(serv_loc, svc_type, table_id, service_index));
}
void uChaiSetFinalizeCallback(void *glob, jobject instance, NATIVEFINALIZERFUNC func)
{
    (GetInstance<epgengineSiMock>().uChaiSetFinalizeCallback(glob, instance, func));
}
void ENGAPIDvbEimUpdateDVBEventHandleCount(ULONG evt_handle)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbEimUpdateDVBEventHandleCount(evt_handle));
}
STATUS ENGAPIFavouritesAddServiceToFavourite(LOCATOR *loc, ULONG fav_user_id_mask)
{
    return (GetInstance<epgengineSiMock>().ENGAPIFavouritesAddServiceToFavourite(loc, fav_user_id_mask));
}
STATUS ENGAPIEITSchScanStoreStartScan(void)
{
    return (GetInstance<epgengineSiMock>().ENGAPIEITSchScanStoreStartScan());
}
STATUS ENGAPIEITSchScanStoreStopScan(void)
{
    return (GetInstance<epgengineSiMock>().ENGAPIEITSchScanStoreStopScan());
}
ULONG ENGAPIDvbSimGetMaxServiceGenreListSize(void)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetMaxServiceGenreListSize());
}
BOOLEAN ENGAPIDvbSimIsBroadcasterNetworkService(USHORT nw_id)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimIsBroadcasterNetworkService(nw_id));
}
STATUS ENAPIDvbEimSendMetaDataRequest(EVENT_METADATA_REQUEST_INFO *metadata_event_request, ULONG *req_handle)
{
    return (GetInstance<epgengineSiMock>().ENAPIDvbEimSendMetaDataRequest(metadata_event_request, req_handle));
}
STATUS ENGAPIDvbEimCancelMetaDataRequest(ULONG request_handle)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimCancelMetaDataRequest(request_handle));
}
STATUS ENGAPIDvbEimGetEventProperties(LOCATOR *loc, EVENT_PROPERTY *event_property, UBYTE *num_properties)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetEventProperties(loc, event_property, num_properties));
}
STATUS ENGAPIDvbSimGetRecordReplayInfo(LOCATOR *serv_loc, UBYTE *rec_rep_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetRecordReplayInfo(serv_loc, rec_rep_info));
}
STATUS ENGAPIDvbSimGetTimeshiftAvailableInfo(LOCATOR *serv_loc, BOOLEAN *timeshift_available)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetTimeshiftAvailableInfo(serv_loc, timeshift_available));
}
STATUS ENGAPIDvbSimGetNumberOfServices(FRONTEND_TYPE front_end_type)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetNumberOfServices(front_end_type));
}
STATUS ENGAPIDvbSimGetAlternateServRef(LOCATOR *serv_loc, SERVICE_DELIVERY_TYPE del_type, LOCATOR *alternate_serv_loc)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetAlternateServRef(serv_loc, del_type, alternate_serv_loc));
}
STATUS ENGAPIDvbSimGetServiceListCache(DVB_SERVICE_FILTER *srv_filter, DVB_SERVICE_LIST *srv_list)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbSimGetServiceListCache(srv_filter, srv_list));
}
jobject Mchai_GetObjArrayElement(NatEnv *env, jobjectArray array, jint index)
{
    return (GetInstance<epgengineSiMock>().Mchai_GetObjArrayElement(env, array, index));
}
STATUS ENGAPIServiceQueryGetServiceInfoAtIndex(UBYTE list_id, USHORT service_index, EPG_SERVICE_INFO *serv_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPIServiceQueryGetServiceInfoAtIndex(list_id, service_index, serv_info));
}
STATUS ENGAPIDvbEimGetEventListCache(LOCATOR *serv_loc, DVB_EVENT_FILTER *evt_filter, DVB_EVENT_LIST *evt_list)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetEventListCache(serv_loc, evt_filter, evt_list));
}
STATUS ENGAPIDvbEimGetGridQueryDataThroughGridResponse(ULONG grid_resp, GRID_QUERY **grid_query_data)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimGetGridQueryDataThroughGridResponse(grid_resp, grid_query_data));
}
STATUS ENGAPIDvbEimDestroyEventListCache(LOCATOR *srv_loc, DVB_EVENT_FILTER *evt_filter)
{
    return (GetInstance<epgengineSiMock>().ENGAPIDvbEimDestroyEventListCache(srv_loc, evt_filter));
}
STATUS ENGAPISystemGetClientProfileData(CLIENT_PROFILE *client_profile)
{
    return (GetInstance<epgengineSiMock>().ENGAPISystemGetClientProfileData(client_profile));
}
USHORT ENGAPIXTVEIMGetDefaultVODAssetEncodingType(void)
{
    return (GetInstance<epgengineSiMock>().ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
}
void ENGAPIDvbEimDVBEventFinalizer(ULONG evt_handle)
{
    (GetInstance<epgengineSiMock>().ENGAPIDvbEimDVBEventFinalizer(evt_handle));
}
void ENGAPICSRegisterTunebackStatusListener(ServiceTunebackStatusListener tune_listener)
{
    (GetInstance<epgengineSiMock>().ENGAPICSRegisterTunebackStatusListener(tune_listener));
}
void clear_persistent_flag(Globals *gp, ObjRef o)
{
    (GetInstance<epgengineSiMock>().clear_persistent_flag(gp, o));
}
NAT_METHOD get_method(FDHeader *header, int i)
{
    return (GetInstance<epgengineSiMock>().get_method(header, i));
}
ObjRef set_persistent_flag(Globals *gp, ObjRef o)
{
    return (GetInstance<epgengineSiMock>().set_persistent_flag(gp, o));
}
#ifdef FEATURE_CHANNEL_SEGMENTATION
void ENGAPICSSetSwitchedServiceData(SWITCHED_SERVICE_INFO *switched_service_info)
{
    (GetInstance<epgengineSiMock>().ENGAPICSSetSwitchedServiceData(switched_service_info));
}
STATUS ENGAPICSGetSwitchedServiceInfo(LOCATOR *serv_loc, SWITCHED_SERVICE_INFO *switched_serv_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPICSGetSwitchedServiceInfo(serv_loc, switched_serv_info));
}
STATUS ENGAPICSGetCampaignPromoTextInfo(CAMPAIGN_PROMOTEXT_INFO *campaign_promotext_info)
{
    return (GetInstance<epgengineSiMock>().ENGAPICSGetCampaignPromoTextInfo(campaign_promotext_info));
}
#endif /* FEATURE_CHANNEL_SEGMENTATION */
int CallVoidMethod(FDMethod *methp, jobject o, unsigned long ref_flags, int num_params)
{
    return (GetInstance<epgengineSiMock>().CallVoidMethod(methp, o, ref_flags, num_params));
}
UBYTE CheckCallVoidMethodReturn(int retValueOfCallVoidMethod)
{
    return (GetInstance<epgengineSiMock>().CheckCallVoidMethodReturn(retValueOfCallVoidMethod));
}
jint Java_com_nds_core_epg_si_SIManagerImpl_natCreateDVBServiceListCache(NatEnv *env, jclass cls, jobject jObjServiceFilter)
{
    return (GetInstance<epgengineSiMock>().Java_com_nds_core_epg_si_SIManagerImpl_natCreateDVBServiceListCache(env, cls, jObjServiceFilter));
}
jint Java_com_nds_core_epg_si_SIManagerImpl_natGetDVBServiceList(NatEnv *env, jclass cls, jobject jObjServiceFilter, jobjectArray jObjArrayServiceList, jint jStartIdx, jint jNumService)
{
    return (GetInstance<epgengineSiMock>().Java_com_nds_core_epg_si_SIManagerImpl_natGetDVBServiceList(env, cls, jObjServiceFilter, jObjArrayServiceList, jStartIdx, jNumService));
}

} /* extern "C" */
