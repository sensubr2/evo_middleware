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
 * epgengineSiMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 18-11-2026
 *
 * @brief This file contains the Mock class header for GTest L2 Test cases
 * covering natsi.c (SI manager JNI bridge) in the epgengine component.
 * It uses a unique class object to handle C-to-C++ call transition for all
 * external (non-same-component) functions called by natsi.c.
 *
 * natsi.c is compiled directly via src.mk (PR #1854 / channel segmentation
 * promo-text coverage).  This mock provides bridge functions for every
 * external symbol natsi.c calls that is NOT already provided by:
 *   - AppEngineCommonMock   (ENGAPI* AppEngine backend functions, including
 *     ENGAPIBlockedIsBlocked, ENGAPIDvbEimGetEventContent,
 *     ENGAPIDvbEimGetEventSIFlags, ENGAPIDvbEimIsSeriesEvent, and
 *     ENGAPIOnSimIsOtherNetworkServiceStored, which are already mocked
 *     there)
 *   - epgengineCommonMock   (NATLOCATOR_DeSerialiseLocatorToEngineLocator,
 *     NATLOCATOR_SerialiseLocatorFromEngineLocator, determineUnicodePageEx)
 *   - core_4_0CommonMock    (APIMalloc, APIFree)
 *   - natutil.c             (compiled directly via src.mk: this is the
 *     real, in-scope implementation of JavaByteArrayFromCDataArray,
 *     JavaIntArrayFromCShortArray, JavaStringFromCByteArray, and
 *     JavaShortArrayFromCUByteArray -- these must NOT be mocked here, see
 *     the L2 "no same-component mocks" rule)
 *   - epgengineTest.cpp     (allocateJavaStringFromUTF8ByteArray is
 *     defined there directly as a plain stub function, shared with the
 *     other natutil.c-called helpers already stubbed in that file)
 *
 * This header must be included AFTER the real production headers that
 * define the types used in the MOCK_METHOD signatures below (SITableID,
 * LOCATOR, EPG_SERVICE_INFO, DVB_STRING, SCHEDULE_EVENT, etc.) -- see
 * epgengineTest.h, which includes the same natsi.c include chain before
 * this header.
 */

#ifndef EPGENGINE_SI_MOCK_HEADER
#define EPGENGINE_SI_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "EvoMockBase.h"

/*
 * Include jni.h (plain-C stub, angle-bracket form to avoid the quote-form
 * "current file directory" lookup rule picking up the unrelated
 * evo_tools/L2Mocks/epgengine/jni.h left over from PR #1862) FIRST, so
 * jobject/jclass/jint/jstring/NatEnv are available for the MOCK_METHOD
 * signatures below.  When this header is included via epgengineTest.h,
 * this is a no-op (jni.h's own include guard is already set from
 * epgengineTest.h's earlier explicit include); when included from the
 * standalone epgengineSiMock.cpp translation unit, this establishes the
 * same plain-C jint/jobject typedefs natsi.c's OTHER (non-MChai-VM)
 * external dependencies already use throughout this L2 test target.
 */
#include <jni.h>

/*
 * This header is included (via epgengineTest.h) BEFORE the real production
 * header chain that natsi.c itself uses, so it must pull in enough of
 * that same chain here to make the types used in the MOCK_METHOD
 * signatures below (SITableID, LOCATOR, EPG_SERVICE_INFO, DVB_STRING,
 * SCHEDULE_EVENT, ...) visible.  All of these headers use standard
 * include guards, so re-including them later (e.g. transitively via
 * natsi.c's own include chain, compiled with -DMCHAI_REAL_JNI_H, see
 * CMakeLists.txt) is a no-op.
 *
 * natsi.c's own "VMEngine specific headers" (natdata.h, vm_defs.h, nat.h,
 * natlocator.h, natutil.h, natsi.h, natservicequery.h,
 * natdvbstringutil.h, nds_comm.h, corestubs.h, com_nds.h) are
 * deliberately NOT included here: they pull in natdata_mchai.h, whose
 * jint/jlong/jobject/... typedefs (based on vm_defs.h's i32/i64/u32
 * types) conflict with the plain-C jni.h stub's own jint/jlong typedefs
 * that this file's includer (epgengineTest.h) already established
 * earlier in the same translation unit (needed for
 * nathdmicec.h/natvideoguard.h). The handful of MChai-VM-specific types
 * actually needed for the small number of rarely-exercised natsi.c
 * external symbols that use them (FDHeader, FDMethod, Globals, ObjRef,
 * NAT_METHOD, NATIVEFINALIZERFUNC) are instead declared locally below as
 * ABI-compatible stand-ins (opaque pointers / plain integers), following
 * the same approach AppEngineCommonMock.h already uses for its own
 * "ABI-compatible simplified types" (see that file's comments).  None of
 * the tests in epgengineDiagnosticsTest.cpp/epgenginePromoTextTest.cpp
 * exercise code paths that call these functions, so their exact field
 * layouts are never dereferenced by this mock.
 */
#ifdef __cplusplus
extern "C" {
#endif

/* System common headers */
#include <time.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specific headers */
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

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers -- pure AppEngine-side C structures, none
 * of these depend on natdata.h/vm_defs.h/jni.h. */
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
/*
 * storage.h already provides a complete EPG_NVRAM_BUFFER_INFO
 * definition; set this guard so epgengineTest.h's own duplicate
 * (anonymous-struct, identical field layout, used by
 * mostvieweduserdata.c tests) is skipped instead of conflicting with
 * it.
 */
#ifndef EPGE_EPG_NVRAM_BUFFER_INFO_DEFINED
#define EPGE_EPG_NVRAM_BUFFER_INFO_DEFINED
#endif
#include "blocked.h"
#include "onsim.h"
#include "favourites.h"
#include "autofav.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
/*
 * system.h (AppEngine) is intentionally NOT included here: its
 * DEVICE_TYPE_STB (and other DEVICE_TYPE_*) object-like macros
 * textually collide with enumerator names (e.g. STB) used by
 * core_4_0's real servmon headers (svmxconn.h / res_mang.h via
 * core_4_0CommonMock.h), which is included later in the same
 * translation unit (epgengineTest.h). CLIENT_PROFILE (the only type
 * from system.h referenced below, by ENGAPISystemGetClientProfileData)
 * is only ever used here as an opaque pointer, so it is forward
 * declared instead -- see the opaque-type block below.
 */
#include "eitschscanstore.h"
#include "extevtsearch.h"
#include "cablescan.h"
#include "applog.h"
#include "stream.h"
#include "caservicemapping.h"

/*
 * CAMPAIGN_PROMOTEXT_INFO is intentionally NOT pulled in from the real
 * channelsegmentation.h here: this is now its single definition site
 * for L2 epgengine tests (previously duplicated in epgengineTest.h
 * behind an EPGE_CAMPAIGN_PROMOTEXT_INFO_DEFINED guard, but
 * epgengineTest.h unconditionally includes this header before using
 * the struct, so that copy was always redundant and has been removed).
 */
#ifdef FEATURE_CHANNEL_SEGMENTATION
typedef struct {
    ISO639 lang_code;
    USHORT length;
    UBYTE *text;
    BOOLEAN showDueDate;
    BOOLEAN showBalance;
} CAMPAIGN_PROMOTEXT_INFO;

/*
 * ServiceTunebackStatusListener and SWITCHED_SERVICE_INFO (from the real
 * channelsegmentation.h) are only ever used here as opaque
 * callback/pointer types (never dereferenced by any test), so they are
 * declared locally as ABI-compatible stand-ins instead of pulling in the
 * full header.
 */
typedef void (*ServiceTunebackStatusListener)(LOCATOR *serv_loc);
typedef struct SWITCHED_SERVICE_INFO_OPAQUE SWITCHED_SERVICE_INFO;
#endif /* FEATURE_CHANNEL_SEGMENTATION */

/*
 * MChai-VM-specific types used only as opaque pointers / plain integers
 * by the handful of rarely-exercised natsi.c external symbols below
 * (Mchai_GetObjArrayElement, uChaiSetFinalizeCallback,
 * clear_persistent_flag, get_method, set_persistent_flag,
 * CallVoidMethod, CheckCallVoidMethodReturn). See the file-level comment
 * above for why these are not pulled in from the real
 * natdata_mchai.h/vm_defs.h headers.
 */
typedef struct FDHeader_OPAQUE FDHeader;
typedef struct FDMethod_OPAQUE FDMethod;
typedef struct Globals_OPAQUE Globals;
typedef unsigned int ObjRef;              /* matches vm_defs.h: typedef u32 ObjRef; */
typedef void *NAT_METHOD;                 /* matches natdata_mchai.h: typedef FDMethod * NAT_METHOD; */
typedef void (*NATIVEFINALIZERFUNC)(void *globals, jobject obj);

/*
 * CLIENT_PROFILE (from the real system.h, intentionally NOT included
 * here -- see comment above) is only ever used as an opaque pointer by
 * ENGAPISystemGetClientProfileData below; no test dereferences it.
 */
typedef struct CLIENT_PROFILE_OPAQUE CLIENT_PROFILE;

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class epgengineSiMock
 * @brief Mock class for all external dependency APIs called by natsi.c
 * (the epgengine SI manager JNI bridge, compiled real via src.mk).
 */
class epgengineSiMock : public EvoModuleMock
{
public:
    virtual ~epgengineSiMock(){}

    /* SI table / service-list change notification registration */
    MOCK_METHOD(void, ENGAPIDvbSimRegisterSIChangeHandler, (SITableAquiredClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler, (BroadcasterNetworkTuneClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterSIQueryHandler, (SIQueryClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterUnAuthorizeSITableHandler, (UnAuthorizeSITableAquiredClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler, (EITscScanStatusClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIDvbSimRegisterServiceListUpdateHandler, (ServiceListUpdateClBk clbkFunc), ());
    MOCK_METHOD(void, ENGAPIDvbEimRegisterMetaDataResponseListener, (MetadataEventPropertyClbkHandler clbkFunc), ());

    /* SI table status / linkage / locator queries */
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetSITableLoadStatus, (SITableID table_id, BOOLEAN *loaded), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetLinkageService, (UBYTE table_type, UBYTE linkage_type, UBYTE *buffer, USHORT *length, LOCATOR *service_locator), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber, (SERVICE_CHANNEL_NUM channel_num, SOURCE_TYPE source_type, BOOLEAN find_nearest, LOCATOR *locator), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimDestroyServiceListCache, (DVB_SERVICE_FILTER *srv_filter), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator, (LOCATOR *locator, EPG_SERVICE_INFO *service_info), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber, (SERVICE_CHANNEL_NUM channel_num, SOURCE_TYPE source_type, BOOLEAN find_nearest, EPG_SERVICE_INFO *service_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceName, (LOCATOR *serv_loc, UBYTE *serv_name, USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIOnSimGetServiceName, (LOCATOR *locator, UBYTE *name, USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceProviderName, (LOCATOR *locator, UBYTE *provider_name, USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceDescription, (LOCATOR *locator, UBYTE *description, USHORT *size), ());
    MOCK_METHOD(BOOLEAN, ENGAPIBlockedIsServiceBlockedByServiceCategory, (LOCATOR *locator), ());

    /* Event info / content / properties */
    MOCK_METHOD(STATUS, ENGAPIExtEvtSearchGetEventInfo, (LOCATOR *loc, SCHEDULE_EVENT *sch_event_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventInfo, (LOCATOR *locator, SCHEDULE_EVENT *event_info), ());
    /* APIStrLen is provided by Core_4_0CommonMock (via inheritance in
     * epgengineMultiMock), not mocked here, to avoid a "multiple
     * definition" linker error (see epgengineTest.cpp, PR #1784). */
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventName, (LOCATOR *evt_loc, UBYTE *evt_desc, USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventDescription, (LOCATOR *evt_loc, UBYTE *evt_desc, USHORT *size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetLinkageServices, (UBYTE table_type, UBYTE linkage_type, LINKAGE_DESC_INFO **linkage_desc_info, USHORT *srv_list_size), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetLinkageServicesEx, (LINKAGE_DESC_REQUEST_INFO *request_info, LINKAGE_DESC_INFO **linkage_desc_info, USHORT *srv_list_size), ());
    MOCK_METHOD(void, ENGAPIDvbSimDestroyLinkageServicesCache, (), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetGetRestartInfo, (LOCATOR *serv_loc, RESTART_SERVICE_PROPERTY *restart_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceListUpdateStatus, (SERVICE_LIST_UPDATE_INFO *srv_list_update, ULONG source), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEPGInfoBits, (LOCATOR *event_locator, UBYTE num_bytes, UBYTE *epg_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventRecordReplayInfo, (LOCATOR *evt_loc, UBYTE *rec_rep_info, UBYTE num_bytes), ());
#ifdef FEATURE_EVENT_REPEAT_INFO
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetDVBEventRepeatInfo, (LOCATOR *evt_loc, DVB_EVENT_REPEAT_INFO_LIST *event_repeat_info_list), ());
#endif /* FEATURE_EVENT_REPEAT_INFO */
#ifdef FEATURE_EXT_EVENT_INFO
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetExtendedEventDescription, (LOCATOR *evt_loc, UBYTE **ext_event_desc, USHORT *size, ULONG evt_start_time), ());
#endif /* FEATURE_EXT_EVENT_INFO */
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetRecordReplayInfo, (LOCATOR *evt_locator, UBYTE *epg_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetPrivateEPGInfoBits, (LOCATOR *serv_locator, int descriptor_Tag, UBYTE *epg_info, USHORT *info_buffer_length), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimSendSIQueryRequest, (OFFER_SI_QUERY_REQUEST_FILTER *request_filter, SI_QUERY_RESPONSE *query_resp), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimSendGridSIQueryRequest, (GRID_SI_QUERY_REQUEST_FILTER *request_filter, SI_QUERY_RESPONSE *query_resp), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetStreamCompType, (LOCATOR *serv_locator, UBYTE *stream_content, UBYTE *component_type), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimCreateGridSiDataListCache, (ULONG tag, DVB_EVENT_LIST *dvb_event_list, USHORT *retrive_services), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimDestroyGridSiDataListCache, (ULONG tag), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimCancelSiQuery, (SI_QUERY_TYPE siquery_type, ULONG tag), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimCancelGridSiQuery, (SI_QUERY_TYPE siquery_type, ULONG req_tag), ());
    MOCK_METHOD(void, ENGAPIDvbSimGetUpdateStatus, (SI_UPDATE_INDEX mode, BOOLEAN *update_status), ());
    MOCK_METHOD(void, ENGAPIDvbSimResetUpdateStatus, (SI_UPDATE_INDEX mode), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetFirstBroadcasterNetworkService, (LOCATOR *serv_loc, SERVICE_TYPE svc_type), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetBroadcasterNetworkService, (LOCATOR *serv_loc, SERVICE_TYPE svc_type, SITableID table_id, USHORT service_index), ());
    MOCK_METHOD(void, uChaiSetFinalizeCallback, (void *glob, jobject instance, NATIVEFINALIZERFUNC func), ());
    MOCK_METHOD(void, ENGAPIDvbEimUpdateDVBEventHandleCount, (ULONG evt_handle), ());
    MOCK_METHOD(STATUS, ENGAPIFavouritesAddServiceToFavourite, (LOCATOR *loc, ULONG fav_user_id_mask), ());
    MOCK_METHOD(STATUS, ENGAPIEITSchScanStoreStartScan, (), ());
    MOCK_METHOD(STATUS, ENGAPIEITSchScanStoreStopScan, (), ());
    MOCK_METHOD(ULONG, ENGAPIDvbSimGetMaxServiceGenreListSize, (), ());
    MOCK_METHOD(BOOLEAN, ENGAPIDvbSimIsBroadcasterNetworkService, (USHORT nw_id), ());
    MOCK_METHOD(STATUS, ENAPIDvbEimSendMetaDataRequest, (EVENT_METADATA_REQUEST_INFO *metadata_event_request, ULONG *req_handle), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimCancelMetaDataRequest, (ULONG request_handle), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventProperties, (LOCATOR *loc, EVENT_PROPERTY *event_property, UBYTE *num_properties), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetRecordReplayInfo, (LOCATOR *serv_loc, UBYTE *rec_rep_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetTimeshiftAvailableInfo, (LOCATOR *serv_loc, BOOLEAN *timeshift_available), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetNumberOfServices, (FRONTEND_TYPE front_end_type), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetAlternateServRef, (LOCATOR *serv_loc, SERVICE_DELIVERY_TYPE del_type, LOCATOR *alternate_serv_loc), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceListCache, (DVB_SERVICE_FILTER *srv_filter, DVB_SERVICE_LIST *srv_list), ());
    MOCK_METHOD(jobject, Mchai_GetObjArrayElement, (NatEnv *env, jobjectArray array, jint index), ());
    MOCK_METHOD(STATUS, ENGAPIServiceQueryGetServiceInfoAtIndex, (UBYTE list_id, USHORT service_index, EPG_SERVICE_INFO *serv_info), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetEventListCache, (LOCATOR *serv_loc, DVB_EVENT_FILTER *evt_filter, DVB_EVENT_LIST *evt_list), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimGetGridQueryDataThroughGridResponse, (ULONG grid_resp, GRID_QUERY **grid_query_data), ());
    MOCK_METHOD(STATUS, ENGAPIDvbEimDestroyEventListCache, (LOCATOR *srv_loc, DVB_EVENT_FILTER *evt_filter), ());
    MOCK_METHOD(STATUS, ENGAPISystemGetClientProfileData, (CLIENT_PROFILE *client_profile), ());
    MOCK_METHOD(USHORT, ENGAPIXTVEIMGetDefaultVODAssetEncodingType, (), ());
    MOCK_METHOD(void, ENGAPIDvbEimDVBEventFinalizer, (ULONG evt_handle), ());
    MOCK_METHOD(void, ENGAPICSRegisterTunebackStatusListener, (ServiceTunebackStatusListener tune_listener), ());
    MOCK_METHOD(void, clear_persistent_flag, (Globals *gp, ObjRef o), ());
    MOCK_METHOD(NAT_METHOD, get_method, (FDHeader *header, int i), ());
    MOCK_METHOD(ObjRef, set_persistent_flag, (Globals *gp, ObjRef o), ());

#ifdef FEATURE_CHANNEL_SEGMENTATION
    /* ENGAPICSSetSwitchedServiceData/ENGAPICSGetSwitchedServiceInfo are only
     * referenced by natsi.c's NATSI_natSetSwitchedServiceData/
     * NATSI_natGetSwitchedServiceInfo, which are themselves compiled only
     * under FEATURE_CHANNEL_SEGMENTATION. */
    MOCK_METHOD(void, ENGAPICSSetSwitchedServiceData, (SWITCHED_SERVICE_INFO *switched_service_info), ());
    MOCK_METHOD(STATUS, ENGAPICSGetSwitchedServiceInfo, (LOCATOR *serv_loc, SWITCHED_SERVICE_INFO *switched_serv_info), ());

    /* Channel Segmentation promo-text accessor (PR #1854) -- NOT already
     * mocked by AppEngineCommonMock (only ENGAPICSGetDiagnosticsInfo is). */
    MOCK_METHOD(STATUS, ENGAPICSGetCampaignPromoTextInfo, (CAMPAIGN_PROMOTEXT_INFO *campaign_promotext_info), ());
#endif /* FEATURE_CHANNEL_SEGMENTATION */

    MOCK_METHOD(int, CallVoidMethod, (FDMethod *methp, jobject o, unsigned long ref_flags, int num_params), ());
    MOCK_METHOD(UBYTE, CheckCallVoidMethodReturn, (int retValueOfCallVoidMethod), ());
    MOCK_METHOD(jint, Java_com_nds_core_epg_si_SIManagerImpl_natCreateDVBServiceListCache, (NatEnv *env, jclass cls, jobject jObjServiceFilter), ());
    MOCK_METHOD(jint, Java_com_nds_core_epg_si_SIManagerImpl_natGetDVBServiceList, (NatEnv *env, jclass cls, jobject jObjServiceFilter, jobjectArray jObjArrayServiceList, jint jStartIdx, jint jNumService), ());
};

#endif /* EPGENGINE_SI_MOCK_HEADER */
