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
 * natsi.cpp
 * ============================
 *
 * @Author -Sheetalkumar Surapur
 * @Created date - 07-04-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for natsi.c file. it uses Unique class object to handle C to CPP call transition.
 */

#include "natsiMock.h"

extern "C"
{

void ENGAPIDvbSimRegisterSIChangeHandler(_in_ SITableAquiredClBk clbkFunc)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimRegisterSIChangeHandler(clbkFunc));
}
void ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler(_in_ BroadcasterNetworkTuneClBk clbkFunc)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler(clbkFunc));
}
void ENGAPIDvbSimRegisterSIQueryHandler(_in_ SIQueryClBk clbkFunc)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimRegisterSIQueryHandler(clbkFunc));
}
void ENGAPIDvbSimRegisterUnAuthorizeSITableHandler(_in_ UnAuthorizeSITableAquiredClBk clbkFunc)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimRegisterUnAuthorizeSITableHandler(clbkFunc));
}
void ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler(_in_ EITscScanStatusClBk clbkFunc)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler(clbkFunc));
}
void ENGAPIDvbSimRegisterServiceListUpdateHandler(_in_ ServiceListUpdateClBk clbkFunc)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimRegisterServiceListUpdateHandler(clbkFunc));
}
void ENGAPIDvbEimRegisterMetaDataResponseListener(_in_ MetadataEventPropertyClbkHandler clbkFunc)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimRegisterMetaDataResponseListener(clbkFunc));
}
STATUS ENGAPIDvbSimGetSITableLoadStatus(_in_ SITableID table_id, _out_ BOOLEAN *loaded)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetSITableLoadStatus(table_id, loaded));
}
STATUS NATLOCATOR_DeSerialiseLocatorToEngineLocator(_in_ NatEnv *env, _in_ jobject jLocator, _out_ LOCATOR *loc)
{
    return (GetInstance<epgEngine_natsiMock>().NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jLocator, loc));
}
STATUS ENGAPIDvbSimGetLinkageService(_in_  UBYTE table_type, _in_ UBYTE linkage_type, _out_ UBYTE* buffer, _out_ USHORT* length, _out_ LOCATOR* service_locator)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetLinkageService(table_type, linkage_type, buffer, length, service_locator));
}
/* JavaByteArrayFromCDataArray, APIMalloc, APIFree, and
 * JavaIntArrayFromCShortArray are intentionally NOT defined in this
 * file. natmostvieweduserdata.cpp (linked into the same
 * Evo_epgengine_Test executable) already defines these same 4 global
 * C functions, and natsiTest.cpp never verifies them via EXPECT_CALL
 * on epgEngine_natsiMock (it only exercises
 * ENGAPIDvbSimGetSITableLoadStatus), so this file relies on
 * natmostvieweduserdata.cpp's definitions at link time -- matching
 * the same convention natvideoguard.cpp uses for these same 4
 * functions (declared extern, never redefined, since another linked
 * TU already supplies them). The extern declarations below are the
 * exact same signatures this file used to define -- they are safe
 * re-declarations (not new/conflicting prototypes), matching whatever
 * real header already declares them via natsiMock.h's includes. */
extern jbyteArray JavaByteArrayFromCDataArray(NatEnv *env, UBYTE *in_array, ULONG len);
extern void      *APIMalloc(size_t size);
extern void       APIFree(void *ptr);
extern jintArray  JavaIntArrayFromCShortArray(NatEnv *env, USHORT *in_array, USHORT len);

STATUS NATLOCATOR_SerialiseLocatorFromEngineLocator(_in_ NatEnv *env, _in_ jobject jLocator, _in_ LOCATOR *loc)
{
    return (GetInstance<epgEngine_natsiMock>().NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jLocator, loc));
}
STATUS ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(_in_ SERVICE_CHANNEL_NUM channel_num, _in_ SOURCE_TYPE source_type, _in_ BOOLEAN find_nearest, _out_ LOCATOR *loc)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(channel_num, source_type, find_nearest, loc));
}
STATUS ENGAPIDvbSimDestroyServiceListCache(_in_ DVB_SERVICE_FILTER *srv_filter)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimDestroyServiceListCache(srv_filter));
}
STATUS ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(_in_ LOCATOR *loc, _out_ EPG_SERVICE_INFO *info)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(loc, info));
}
STATUS NATSERVICEQUERY_SerialiseEPGServiceInfo(_in_ NatEnv *env, _in_ jobject jObj, _in_ EPG_SERVICE_INFO *info, _in_ DVB_SERVICE_INFO_EXTN *extn)
{
    return (GetInstance<epgEngine_natsiMock>().NATSERVICEQUERY_SerialiseEPGServiceInfo(env, jObj, info, extn));
}
STATUS ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber(_in_ SERVICE_CHANNEL_NUM channel_num, _in_ SOURCE_TYPE source_type, _in_ BOOLEAN find_nearest, _out_ EPG_SERVICE_INFO *info)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber(channel_num, source_type, find_nearest, info));
}
STATUS ENGAPIDvbSimGetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name, _in_out_ USHORT *size)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetServiceName(serv_loc, serv_name, size));
}
STATUS ENGAPIOnSimGetServiceName(_in_ LOCATOR *locator, _out_ UBYTE *name, _in_out_ USHORT *size)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIOnSimGetServiceName(locator, name, size));
}
jstring JavaStringFromCByteArray(NatEnv *env, UBYTE *in_array)
{
    return (GetInstance<epgEngine_natsiMock>().JavaStringFromCByteArray(env, in_array));
}
UBYTE determineUnicodePageEx(UBYTE *string)
{
    return (GetInstance<epgEngine_natsiMock>().determineUnicodePageEx(string));
}
STATUS NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(_in_ NatEnv *env, _in_ jobject jObj, _in_ DVB_STRING *dvb_string)
{
    return (GetInstance<epgEngine_natsiMock>().NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env, jObj, dvb_string));
}
STATUS ENGAPIDvbSimGetServiceProviderName(_in_ LOCATOR *serv_loc, _out_ UBYTE *provider_name, _in_out_ USHORT *size)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetServiceProviderName(serv_loc, provider_name, size));
}
STATUS ENGAPIDvbSimGetServiceDescription(_in_ LOCATOR *serv_loc, _out_ UBYTE *description, _in_out_ USHORT *size)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetServiceDescription(serv_loc, description, size));
}
BOOLEAN ENGAPIBlockedIsBlocked(_in_ USHORT channel_number)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIBlockedIsBlocked(channel_number));
}
BOOLEAN ENGAPIBlockedIsServiceBlockedByServiceCategory(_in_ LOCATOR *locator)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIBlockedIsServiceBlockedByServiceCategory(locator));
}
STATUS ENGAPIExtEvtSearchGetEventInfo(_in_ LOCATOR *loc, _out_ SCHEDULE_EVENT *sch_event_info)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIExtEvtSearchGetEventInfo(loc, sch_event_info));
}
STATUS ENGAPIDvbEimGetEventInfo(_in_ LOCATOR *locator, _out_ SCHEDULE_EVENT *event_info)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimGetEventInfo(locator, event_info));
}
STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
    return (GetInstance<epgEngine_natsiMock>().APINdsTimeToAnsiTimeType(nds_time, ansi_time_t));
}
STATUS APIStrLen(const UBYTE *string, USHORT *length)
{
    return (GetInstance<epgEngine_natsiMock>().APIStrLen(string, length));
}
STATUS ENGAPIDvbEimGetEventContent(_in_ UBYTE *si_data, _out_ UBYTE *content)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimGetEventContent(si_data, content));
}
STATUS ENGAPIDvbEimGetEventSIFlags(_in_ UBYTE *si_data, _out_ UBYTE *flags)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimGetEventSIFlags(si_data, flags));
}
STATUS ENGAPIDvbEimIsSeriesEvent(_in_ LOCATOR *evt_loc, _out_ BOOLEAN *is_series)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimIsSeriesEvent(evt_loc, is_series));
}
STATUS ENGAPIDvbEimGetEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_name, _in_out_ USHORT *size)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimGetEventName(evt_loc, evt_name, size));
}
STATUS ENGAPIDvbEimGetEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_desc, _in_out_ USHORT *size)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimGetEventDescription(evt_loc, evt_desc, size));
}
STATUS ENGAPIDvbSimGetLinkageServices(_in_ UBYTE table_type, _in_  UBYTE linkage_type, _out_ LINKAGE_DESC_INFO **linkage_desc_info, _out_ USHORT *srv_list_size)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetLinkageServices(table_type, linkage_type, linkage_desc_info, srv_list_size));
}
STATUS ENGAPIDvbSimGetLinkageServicesEx(_in_  LINKAGE_DESC_REQUEST_INFO*request_info , _out_ LINKAGE_DESC_INFO **linkage_desc_info, _out_ USHORT *srv_list_size)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetLinkageServicesEx(request_info, linkage_desc_info, srv_list_size));
}
void ENGAPIDvbSimDestroyLinkageServicesCache()
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimDestroyLinkageServicesCache());
}
STATUS ENGAPIDvbSimGetGetRestartInfo(_in_ LOCATOR * serv_loc, _out_ RESTART_SERVICE_PROPERTY *restart_info)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetGetRestartInfo(serv_loc, restart_info));
}
STATUS ENGAPIDvbSimGetServiceListUpdateStatus(_out_ SERVICE_LIST_UPDATE_INFO *srv_list_update, _in_ ULONG source)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetServiceListUpdateStatus(srv_list_update, source));
}
STATUS ENGAPIDvbEimGetEPGInfoBits(_in_ LOCATOR *event_locator, _in_ UBYTE num_bytes, _out_ UBYTE* epg_info)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimGetEPGInfoBits(event_locator, num_bytes, epg_info));
}
STATUS ENGAPIDvbEimGetEventRecordReplayInfo(_in_ LOCATOR *evt_loc, _out_ UBYTE *rec_rep_info, _in_ UBYTE num_bytes)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimGetEventRecordReplayInfo(evt_loc, rec_rep_info, num_bytes));
}
STATUS ENGAPIDvbSimGetPrivateEPGInfoBits(_in_ LOCATOR *serv_locator, _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *info_buffer_length)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetPrivateEPGInfoBits(serv_locator, descriptor_Tag, epg_info, info_buffer_length));
}
jshortArray JavaShortArrayFromCUByteArray(NatEnv *env, UBYTE *in_array, USHORT len)
{
    return (GetInstance<epgEngine_natsiMock>().JavaShortArrayFromCUByteArray(env, in_array, len));
}
STATUS ENGAPIDvbSimSendSIQueryRequest(_in_ OFFER_SI_QUERY_REQUEST_FILTER *request_filter, _out_ SI_QUERY_RESPONSE* query_resp)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimSendSIQueryRequest(request_filter, query_resp));
}
STATUS ENGAPIDvbEimSendGridSIQueryRequest(_in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter, _out_ SI_QUERY_RESPONSE* query_resp)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimSendGridSIQueryRequest(request_filter, query_resp));
}
STATUS ENGAPIDvbSimGetStreamCompType(_in_ LOCATOR *serv_locator, _out_ UBYTE *stream_content,_out_ UBYTE *component_type)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetStreamCompType(serv_locator, stream_content, component_type));
}
STATUS ENGAPIDvbEimCreateGridSiDataListCache(_in_ ULONG tag, _out_ DVB_EVENT_LIST *dvb_event_list, _in_out_ USHORT *retrive_services)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimCreateGridSiDataListCache(tag, dvb_event_list, retrive_services));
}
STATUS ENGAPIDvbEimDestroyGridSiDataListCache(_in_ ULONG tag)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimDestroyGridSiDataListCache(tag));
}
STATUS ENGAPIDvbSimCancelSiQuery(_in_ SI_QUERY_TYPE siquery_type, _in_ ULONG tag)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimCancelSiQuery(siquery_type, tag));
}
STATUS ENGAPIDvbEimCancelGridSiQuery(_in_ SI_QUERY_TYPE siquery_type, _in_ ULONG req_tag)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimCancelGridSiQuery(siquery_type, req_tag));
}
void ENGAPIDvbSimGetUpdateStatus(_in_ SI_UPDATE_INDEX mode ,_out_ BOOLEAN *update_status)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetUpdateStatus(mode, update_status));
}
void ENGAPIDvbSimResetUpdateStatus(_in_ SI_UPDATE_INDEX mode)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimResetUpdateStatus(mode));
}
STATUS ENGAPIDvbSimGetFirstBroadcasterNetworkService(_out_ LOCATOR *serv_loc, _in_ SERVICE_TYPE svc_type)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetFirstBroadcasterNetworkService(serv_loc, svc_type));
}
STATUS ENGAPIDvbSimGetBroadcasterNetworkService(_out_ LOCATOR *serv_loc, _in_ SERVICE_TYPE svc_type , _in_ SITableID table_id, _in_ USHORT service_index)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetBroadcasterNetworkService(serv_loc, svc_type, table_id, service_index));
}
void uChaiSetFinalizeCallback(void *glob, jobject instance, NATIVEFINALIZERFUNC func)
{
    (GetInstance<epgEngine_natsiMock>().uChaiSetFinalizeCallback(glob, instance, func));
}
void ENGAPIDvbEimUpdateDVBEventHandleCount(ULONG evt_handle)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimUpdateDVBEventHandleCount(evt_handle));
}
STATUS ENGAPIFavouritesAddServiceToFavourite(_in_ LOCATOR *loc, _in_  ULONG fav_user_id_mask)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIFavouritesAddServiceToFavourite(loc, fav_user_id_mask));
}
BOOLEAN ENGAPIOnSimIsOtherNetworkServiceStored(_in_ LOCATOR *locator, _in_ SERVICE_TYPE service_type, _out_ USHORT *slot)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIOnSimIsOtherNetworkServiceStored(locator, service_type, slot));
}
STATUS ENGAPIEITSchScanStoreStartScan()
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIEITSchScanStoreStartScan());
}
STATUS ENGAPIEITSchScanStoreStopScan()
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIEITSchScanStoreStopScan());
}
ULONG ENGAPIDvbSimGetMaxServiceGenreListSize()
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetMaxServiceGenreListSize());
}
BOOLEAN ENGAPIDvbSimIsBroadcasterNetworkService(_in_ USHORT nw_id)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimIsBroadcasterNetworkService(nw_id));
}
STATUS ENAPIDvbEimSendMetaDataRequest(_in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request, _out_ ULONG *req_handle)
{
    return (GetInstance<epgEngine_natsiMock>().ENAPIDvbEimSendMetaDataRequest(metadata_event_request, req_handle));
}
STATUS ENGAPIDvbEimCancelMetaDataRequest(_in_ ULONG request_handle)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimCancelMetaDataRequest(request_handle));
}
STATUS ENGAPIDvbEimGetEventProperties(_in_ LOCATOR *loc, _in_out_ EVENT_PROPERTY *event_property, _in_out_ UBYTE *num_properties)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimGetEventProperties(loc, event_property, num_properties));
}
STATUS ENGAPIDvbSimGetRecordReplayInfo(_in_ LOCATOR *serv_loc, _out_ UBYTE *rec_rep_info)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetRecordReplayInfo(serv_loc, rec_rep_info));
}
STATUS ENGAPIDvbSimGetTimeshiftAvailableInfo(_in_ LOCATOR * serv_loc, _out_ BOOLEAN *timeshift_available)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetTimeshiftAvailableInfo(serv_loc, timeshift_available));
}
STATUS ENGAPIDvbSimGetNumberOfServices(_in_ FRONTEND_TYPE front_end_type)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetNumberOfServices(front_end_type));
}
STATUS ENGAPIDvbSimGetAlternateServRef(_in_ LOCATOR *serv_loc, _in_ SERVICE_DELIVERY_TYPE del_type, _out_ LOCATOR *alternate_serv_loc)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetAlternateServRef(serv_loc, del_type, alternate_serv_loc));
}
STATUS ENGAPIDvbSimGetServiceListCache(_in_ DVB_SERVICE_FILTER *srv_filter, _out_ DVB_SERVICE_LIST *srv_list)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbSimGetServiceListCache(srv_filter, srv_list));
}
jobject Mchai_GetObjArrayElement(_in_ NatEnv *env, _in_ jobjectArray array, _in_ jint index)
{
    return (GetInstance<epgEngine_natsiMock>().Mchai_GetObjArrayElement(env, array, index));
}
STATUS ENGAPIServiceQueryGetServiceInfoAtIndex(_in_ UBYTE list_id, _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIServiceQueryGetServiceInfoAtIndex(list_id, service_index, serv_info));
}
STATUS ENGAPIDvbEimGetEventListCache(_in_ LOCATOR *serv_loc, _in_ DVB_EVENT_FILTER *evt_filter, _out_ DVB_EVENT_LIST *evt_list)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimGetEventListCache(serv_loc, evt_filter, evt_list));
}
STATUS ENGAPIDvbEimGetGridQueryDataThroughGridResponse(_in_ ULONG grid_resp, _out_ GRID_QUERY **grid_query_data)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimGetGridQueryDataThroughGridResponse(grid_resp, grid_query_data));
}
STATUS ENGAPIDvbEimDestroyEventListCache(_in_ LOCATOR *srv_loc, _in_ DVB_EVENT_FILTER *evt_filter)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimDestroyEventListCache(srv_loc, evt_filter));
}
STATUS ENGAPISystemGetClientProfileData(_out_ CLIENT_PROFILE *client_profile)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPISystemGetClientProfileData(client_profile));
}
jintArray JavaIntArrayFromCLongArray(NatEnv *env, ULONG *in_array, USHORT len)
{
    return (GetInstance<epgEngine_natsiMock>().JavaIntArrayFromCLongArray(env, in_array, len));
}
STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
    return (GetInstance<epgEngine_natsiMock>().APIAnsiTimeTypeToNdsTime(ansi_time_t, nds_time));
}
USHORT ENGAPIXTVEIMGetDefaultVODAssetEncodingType()
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
}
void JavaStringToDVBCUBYTEArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len_in_bytes, USHORT encoding)
{
    (GetInstance<epgEngine_natsiMock>().JavaStringToDVBCUBYTEArray(env, javaString, cPtr, max_len_in_bytes, encoding));
}
void ENGAPIDvbEimDVBEventFinalizer(ULONG evt_handle)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPIDvbEimDVBEventFinalizer(evt_handle));
}
void ENGAPICSRegisterTunebackStatusListener(_in_ ServiceTunebackStatusListener tune_listener)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPICSRegisterTunebackStatusListener(tune_listener));
}
void clear_persistent_flag(Globals *gp, ObjRef o)
{
    (GetInstance<epgEngine_natsiMock>().clear_persistent_flag(gp, o));
}
NAT_METHOD get_method(FDHeader *header, int i)
{
    return (GetInstance<epgEngine_natsiMock>().get_method(header, i));
}
ObjRef set_persistent_flag(Globals *gp, ObjRef o)
{
    return (GetInstance<epgEngine_natsiMock>().set_persistent_flag(gp, o));
}
void ENGAPICSSetSwitchedServiceData(_in_ SWITCHED_SERVICE_INFO *switched_service_info)
{
    (GetInstance<epgEngine_natsiMock>().ENGAPICSSetSwitchedServiceData(switched_service_info));
}
STATUS ENGAPICSGetSwitchedServiceInfo(_in_ LOCATOR *serv_loc, _out_ SWITCHED_SERVICE_INFO *switched_serv_info)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPICSGetSwitchedServiceInfo(serv_loc, switched_serv_info));
}
#ifdef FEATURE_CHANNEL_SEGMENTATION
STATUS ENGAPICSGetCampaignPromoTextInfo(_out_ CAMPAIGN_PROMOTEXT_INFO *campaign_promotext_info)
{
    return (GetInstance<epgEngine_natsiMock>().ENGAPICSGetCampaignPromoTextInfo(campaign_promotext_info));
}
jstring allocateJavaStringFromUTF8ByteArray(NatEnv *env, u8 *UTF8String)
{
    return (GetInstance<epgEngine_natsiMock>().allocateJavaStringFromUTF8ByteArray(env, UTF8String));
}
#endif /* FEATURE_CHANNEL_SEGMENTATION */
i32 CallVoidMethod(FDMethod *methp, jobject o, unsigned long ref_flags, int num_params, ...)
{
    return (GetInstance<epgEngine_natsiMock>().CallVoidMethod(methp, o, ref_flags, num_params));
}
UBYTE CheckCallVoidMethodReturn(i32 retValueOfCallVoidMethod)
{
    return (GetInstance<epgEngine_natsiMock>().CheckCallVoidMethodReturn(retValueOfCallVoidMethod));
}
void JavaStringToCDataArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len)
{
    (GetInstance<epgEngine_natsiMock>().JavaStringToCDataArray(env, javaString, cPtr, max_len));
}

}
