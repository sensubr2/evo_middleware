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

class epgEngine_natsiMock :public EvoModuleMock
{
public:
    virtual ~epgEngine_natsiMock(){}

    /* Mock methods for external functions */
    MOCK_METHOD(void, ENGAPIDvbSimRegisterSIChangeHandler, (_in_ SITableAquiredClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler, (_in_ BroadcasterNetworkTuneClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterSIQueryHandler, (_in_ SIQueryClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterUnAuthorizeSITableHandler, (_in_ UnAuthorizeSITableAquiredClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler, (_in_ EITscScanStatusClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterServiceListUpdateHandler, (_in_ ServiceListUpdateClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIDvbEimRegisterMetaDataResponseListener, (_in_ MetadataEventPropertyClbkHandler clbkFunc), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetSITableLoadStatus, (_in_ SITableID table_id, _out_ BOOLEAN *loaded), ());
    MOCK_METHOD(STATUS, NATLOCATOR_DeSerialiseLocatorToEngineLocator, (_in_ NatEnv *env, _in_ jobject jLocator, _out_ LOCATOR *locator), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetLinkageService, (_in_  UBYTE table_type, _in_ UBYTE linkage_type, _out_ UBYTE* buffer, _out_ USHORT* length, _out_ LOCATOR* service_locator), ());
    /* WARNING: JavaByteArrayFromCDataArray, APIMalloc, APIFree, and
     * JavaIntArrayFromCShortArray below are declared here as
     * MOCK_METHOD, but natsi.cpp does NOT define the corresponding
     * extern "C" bridge functions for them -- natmostvieweduserdata.cpp
     * (linked together in Evo_epgengine_Test) defines these same 4
     * global C functions, and natsi.cpp intentionally relies on that
     * definition at link time instead of redefining them (same
     * convention already used by natvideoguard.cpp for these same 4
     * functions). EXPECT_CALL on these 4 functions via
     * GetInstance<epgEngine_natsiMock>() will NEVER be satisfied -- the
     * real calls always route to
     * GetInstance<epgEngine_natmostvieweduserdataMock>() instead. Do not
     * add new tests relying on these 4 mocks for natsi.c verification;
     * the proper fix requires splitting Evo_epgengine_Test into separate
     * executables per module. */
    MOCK_METHOD(jbyteArray, JavaByteArrayFromCDataArray, (NatEnv *env, UBYTE *in_array, ULONG len), ());
    MOCK_METHOD(STATUS, NATLOCATOR_SerialiseLocatorFromEngineLocator, (_in_ NatEnv *env, _in_ jobject jLocator, _in_ LOCATOR *locator), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber, (_in_ SERVICE_CHANNEL_NUM channel_num, _in_ SOURCE_TYPE source_type, _in_ BOOLEAN find_nearest, _out_ LOCATOR *locator), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimDestroyServiceListCache, (_in_ DVB_SERVICE_FILTER *srv_filter), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator, (_in_ LOCATOR *locator, _out_ EPG_SERVICE_INFO *service_info), ());
    MOCK_METHOD(STATUS, NATSERVICEQUERY_SerialiseEPGServiceInfo, (_in_ NatEnv *env, _in_ jobject jServiceInfo, _in_ EPG_SERVICE_INFO *service_info, _in_ void *extn_info), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber, (_in_ SERVICE_CHANNEL_NUM channel_num, _in_ SOURCE_TYPE source_type, _in_ BOOLEAN find_nearest, _out_ EPG_SERVICE_INFO *service_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceName, (_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name, _in_out_ USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetServiceName, (_in_ LOCATOR *locator, _out_ UBYTE *name, _in_out_ USHORT *size), ());
    MOCK_METHOD(jstring, JavaStringFromCByteArray, (NatEnv *env, UBYTE *in_array), ());
    MOCK_METHOD(UBYTE, determineUnicodePageEx, (UBYTE *string), ());
    MOCK_METHOD(STATUS, NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString, (_in_ NatEnv *env, _in_ jobject jDVBString, _in_ DVB_STRING *dvb_string), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceProviderName, (_in_ LOCATOR *locator, _out_ UBYTE *provider_name, _in_out_ USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceDescription, (_in_ LOCATOR *locator, _out_ UBYTE *description, _in_out_ USHORT *size), ());
    MOCK_METHOD(BOOLEAN, ENGAPIBlockedIsBlocked, (_in_ USHORT channel_number), ());
    MOCK_METHOD(BOOLEAN, ENGAPIBlockedIsServiceBlockedByServiceCategory, (_in_ LOCATOR *locator), ());
    MOCK_METHOD(STATUS, ENGAPIExtEvtSearchGetEventInfo, (_in_ LOCATOR *loc, _out_ SCHEDULE_EVENT *sch_event_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventInfo, (_in_ LOCATOR *locator, _out_ SCHEDULE_EVENT *event_info), ());
    MOCK_METHOD(STATUS, APINdsTimeToAnsiTimeType, (const NDS_TIME *nds_time, ULONG *ansi_time_t), ());
    MOCK_METHOD(STATUS, APIStrLen, (const UBYTE *string, USHORT *length), ());  
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventContent, (_in_ UBYTE *si_data, _out_ UBYTE *content), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventSIFlags, (_in_ UBYTE *si_data, _out_ UBYTE *flags), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimIsSeriesEvent, (_in_ LOCATOR *evt_loc, _out_ BOOLEAN *is_series), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventName, (_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_desc, _in_out_ USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventDescription, (_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_desc, _in_out_ USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetLinkageServices, (_in_ UBYTE table_type, _in_  UBYTE linkage_type, _out_ LINKAGE_DESC_INFO **linkage_desc_info, _out_ USHORT *srv_list_size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetLinkageServicesEx, (_in_  LINKAGE_DESC_REQUEST_INFO*request_info , _out_ LINKAGE_DESC_INFO **linkage_desc_info, _out_ USHORT *srv_list_size), ());
    MOCK_METHOD(void, ENGAPIDvbSimDestroyLinkageServicesCache, (), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetGetRestartInfo, (_in_ LOCATOR * serv_loc, _out_ RESTART_SERVICE_PROPERTY *restart_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceListUpdateStatus, (_out_ SERVICE_LIST_UPDATE_INFO *srv_list_update, _in_ ULONG source), ());
    MOCK_METHOD(void*, APIMalloc, (_in_ size_t size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEPGInfoBits, (_in_ LOCATOR *event_locator, _in_ UBYTE num_bytes, _out_ UBYTE* epg_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventRecordReplayInfo, (_in_ LOCATOR *evt_loc, _out_ UBYTE *rec_rep_info, _in_ UBYTE num_bytes), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetPrivateEPGInfoBits, (_in_ LOCATOR *serv_locator, _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *info_buffer_length), ());
    MOCK_METHOD(jshortArray, JavaShortArrayFromCUByteArray, (NatEnv *env, UBYTE *in_array, USHORT len), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimSendSIQueryRequest, (_in_ OFFER_SI_QUERY_REQUEST_FILTER *request_filter, _out_ SI_QUERY_RESPONSE* query_resp), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimSendGridSIQueryRequest, (_in_ GRID_SI_QUERY_REQUEST_FILTER *request_filter, _out_ SI_QUERY_RESPONSE* query_resp), ());
    MOCK_METHOD(void, APIFree, (_in_ void *ptr), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetStreamCompType, (_in_ LOCATOR *serv_locator, _out_ UBYTE *stream_content,_out_ UBYTE *component_type), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimCreateGridSiDataListCache, (_in_ ULONG tag, _out_ DVB_EVENT_LIST *dvb_event_list, _in_out_ USHORT *retrive_services), ());
    MOCK_METHOD(jintArray, JavaIntArrayFromCShortArray, (NatEnv *env, USHORT *in_array, USHORT len), ());
    MOCK_METHOD(void, ENGAPIDvbEimDestroyGridSiDataListCache, (_in_ ULONG tag), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimCancelSiQuery, (_in_ SI_QUERY_TYPE siquery_type, _in_ ULONG tag), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimCancelGridSiQuery, (_in_ SI_QUERY_TYPE siquery_type, _in_ ULONG req_tag), ());
    MOCK_METHOD(void, ENGAPIDvbSimGetUpdateStatus, (_in_ SI_UPDATE_INDEX mode ,_out_ BOOLEAN *update_status), ());
    MOCK_METHOD(void, ENGAPIDvbSimResetUpdateStatus, (_in_ SI_UPDATE_INDEX mode), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetFirstBroadcasterNetworkService, (_out_ LOCATOR *serv_loc, _in_ SERVICE_TYPE svc_type), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetBroadcasterNetworkService, (_out_ LOCATOR *serv_loc, _in_ SERVICE_TYPE svc_type , _in_ SITableID table_id, _in_ USHORT service_index), ());
    MOCK_METHOD(void, uChaiSetFinalizeCallback, (void *glob, jobject instance, NATIVEFINALIZERFUNC func), ());
    MOCK_METHOD(void, ENGAPIDvbEimUpdateDVBEventHandleCount, (ULONG evt_handle), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesAddServiceToFavourite, (_in_ LOCATOR *loc, _in_  ULONG fav_user_id_mask), ());
    MOCK_METHOD(BOOLEAN, ENGAPIOnSimIsOtherNetworkServiceStored, (_in_ LOCATOR *locator, _in_ SERVICE_TYPE service_type, _out_ USHORT *slot), ());
    MOCK_METHOD(STATUS, ENGAPIEITSchScanStoreStartScan, (), ());
    MOCK_METHOD(STATUS, ENGAPIEITSchScanStoreStopScan, (), ());
    MOCK_METHOD(ULONG, ENGAPIDvbSimGetMaxServiceGenreListSize, (), ());
    MOCK_METHOD(BOOLEAN, ENGAPIDvbSimIsBroadcasterNetworkService, (_in_ USHORT nw_id), ());
    MOCK_METHOD(STATUS, ENAPIDvbEimSendMetaDataRequest, (_in_ EVENT_METADATA_REQUEST_INFO *metadata_event_request, _out_ ULONG *req_handle), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimCancelMetaDataRequest, (_in_ ULONG request_handle), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventProperties, (_in_ LOCATOR *loc, _in_out_ EVENT_PROPERTY *event_property, _in_out_ UBYTE *num_properties), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetRecordReplayInfo, (_in_ LOCATOR *serv_loc, _out_ UBYTE *rec_rep_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetTimeshiftAvailableInfo, (_in_ LOCATOR * serv_loc, _out_ BOOLEAN *timeshift_available), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetNumberOfServices, (_in_ FRONTEND_TYPE front_end_type), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetAlternateServRef, (_in_ LOCATOR *serv_loc, _in_ SERVICE_DELIVERY_TYPE del_type, _out_ LOCATOR *alternate_serv_loc), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceListCache, (_in_ DVB_SERVICE_FILTER *srv_filter, _out_ DVB_SERVICE_LIST *srv_list), ());
    MOCK_METHOD(jobject, Mchai_GetObjArrayElement, (_in_ NatEnv *env, _in_ jobjectArray array, _in_ jint index), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetServiceInfoAtIndex, (_in_ UBYTE list_id, _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventListCache, (_in_ LOCATOR *serv_loc, _in_ DVB_EVENT_FILTER *evt_filter, _out_ DVB_EVENT_LIST *evt_list), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetGridQueryDataThroughGridResponse, (_in_ ULONG grid_resp, _out_ GRID_QUERY **grid_query_data), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimDestroyEventListCache, (_in_ LOCATOR *srv_loc, _in_ DVB_EVENT_FILTER *evt_filter), ());
    MOCK_METHOD(STATUS, ENGAPISystemGetClientProfileData, (_out_ CLIENT_PROFILE *client_profile), ());
    MOCK_METHOD(jintArray, JavaIntArrayFromCLongArray, (NatEnv *env, ULONG *in_array, USHORT len), ());
    MOCK_METHOD(STATUS, APIAnsiTimeTypeToNdsTime, (const ULONG *ansi_time_t, NDS_TIME *nds_time), ());
    MOCK_METHOD(USHORT, ENGAPIXTVEIMGetDefaultVODAssetEncodingType, (), ());
    MOCK_METHOD(void, JavaStringToDVBCUBYTEArray, (NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len_in_bytes, USHORT encoding), ());
    MOCK_METHOD(void, ENGAPIDvbEimDVBEventFinalizer, (ULONG evt_handle), ());
    MOCK_METHOD(void, ENGAPICSRegisterTunebackStatusListener, (_in_ ServiceTunebackStatusListener tune_listener), ());
    MOCK_METHOD(void, clear_persistent_flag, (Globals *gp, ObjRef o), ());
    MOCK_METHOD(NAT_METHOD, get_method, (FDHeader *header, int i), ());
    MOCK_METHOD(ObjRef, set_persistent_flag, (Globals *gp, ObjRef o), ());
    MOCK_METHOD(void, ENGAPICSSetSwitchedServiceData, (_in_ SWITCHED_SERVICE_INFO *switched_service_info), ());
    MOCK_METHOD(STATUS, ENGAPICSGetSwitchedServiceInfo, (_in_ LOCATOR *serv_loc, _out_ SWITCHED_SERVICE_INFO *switched_serv_info), ());
#ifdef FEATURE_CHANNEL_SEGMENTATION
    MOCK_METHOD(STATUS, ENGAPICSGetCampaignPromoTextInfo, (_out_ CAMPAIGN_PROMOTEXT_INFO *campaign_promotext_info), ());
    MOCK_METHOD(jstring, allocateJavaStringFromUTF8ByteArray, (NatEnv *env, u8 *UTF8String), ());
#endif /* FEATURE_CHANNEL_SEGMENTATION */
    MOCK_METHOD(i32, CallVoidMethod, (FDMethod *methp, jobject o, unsigned long ref_flags, int num_params), ());
    MOCK_METHOD(UBYTE, CheckCallVoidMethodReturn, (i32 retValueOfCallVoidMethod), ());
    MOCK_METHOD(void, JavaStringToCDataArray, (NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len), ());
    MOCK_METHOD(jint, Java_com_nds_core_epg_si_SIManagerImpl_natCreateDVBServiceListCache, (NatEnv *env, jclass cls, jobject jObjServiceFilter), ());
    MOCK_METHOD(jint, Java_com_nds_core_epg_si_SIManagerImpl_natGetDVBServiceList, (NatEnv *env, jclass cls, jobject jObjServiceFilter, jobjectArray jObjArrayServiceList, jint jStartIdx, jint jNumService), ());
};

#endif /* NATSI_MOCK_HEADER */